// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (brcuenta) The Boss Rush countdown's soulslike strike: a deep bell / gong, synthesised once (no recorded samples:
// inharmonic partials of a struck bell, each with its own decay, a soft mallet thump and a simple stereo reverb), mixed
// into the game's own main audio port (libs/audio.cpp, before the launcher's "Volumen general": it follows that
// volume and its limiter, no stream of its own, no extra latency). Nothing runs while it is silent: the audio thread
// only reads one atomic.
//   Strike(final): queue one strike (3 · 2 · 1: final = false; the zero: final = true, lower, louder, longer).
//   Prepare():     synthesise both now (a worker thread: ~20 ms), so the first strike is not late.
//   Mix(...):      the audio port's hook (float or s16 interleaved, the prepared channels): adds the voices.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <vector>

namespace DsGong {

constexpr int kRate = 48000;

struct Bank {
	std::vector<float> l[2], r[2]; // [0] the countdown's strike, [1] the zero's
};

// One strike: partial ratios of a deep church bell / temple gong (hum, prime, tierce, quint, nominal and above).
inline void Synth(std::vector<float>* ol, std::vector<float>* orr, float f0, float secs, float peak, bool final) {
	const int          n = static_cast<int>(secs * kRate);
	std::vector<float> dry(n, 0.0f);
	struct P {
		float ratio, amp, decay; // decay: seconds to -60 dB
	};
	const P parts[] = {{0.50f, 0.55f, 7.0f}, {1.00f, 1.00f, 5.0f}, {1.19f, 0.45f, 3.6f}, {1.51f, 0.30f, 2.8f}, {2.00f, 0.42f, 2.6f},
	                   {2.52f, 0.20f, 1.7f}, {2.66f, 0.16f, 1.5f}, {3.01f, 0.13f, 1.2f}, {4.17f, 0.08f, 0.8f}, {5.43f, 0.05f, 0.5f}};
	const double two_pi = 6.283185307179586;
	for (const auto& p: parts) {
		const double w = two_pi * f0 * p.ratio / kRate, k = std::exp(-6.9077 / (p.decay * (secs / 5.0) * kRate)); // (longer buffers ring longer)
		// a slow beat (the bell's two close modes): a second oscillator 0.4 Hz away
		const double w2 = two_pi * (f0 * p.ratio + 0.4) / kRate;
		double       env = p.amp, ph = 0.0, ph2 = 0.0;
		for (int i = 0; i < n; i++) {
			dry[i] += static_cast<float>(env * (0.7 * std::sin(ph) + 0.3 * std::sin(ph2)));
			ph += w, ph2 += w2, env *= k;
			if (ph > two_pi) ph -= two_pi;
			if (ph2 > two_pi) ph2 -= two_pi;
		}
	}
	// the mallet: a short low thump (and, for the zero, a deeper boom under it)
	{
		const double wt = two_pi * f0 * 0.35 / kRate, wb = two_pi * f0 * 0.25 / kRate;
		for (int i = 0; i < n && i < kRate; i++) {
			const double t = static_cast<double>(i) / kRate;
			dry[i] += static_cast<float>(0.9 * std::exp(-t * 18.0) * std::sin(wt * i));
			if (final) dry[i] += static_cast<float>(0.8 * std::exp(-t * 2.2) * std::sin(wb * i) * std::min(1.0, t * 200.0));
		}
	}
	// the attack: 2 ms in (no click)
	for (int i = 0; i < n && i < kRate / 500; i++) dry[i] *= static_cast<float>(i) / (kRate / 500);
	// a simple stereo reverb (a cathedral's tail): 4 combs per side + 2 allpasses, mixed under the dry strike
	auto reverb = [&](const int* comb, const int* ap, std::vector<float>* out) {
		out->assign(n, 0.0f);
		for (int c = 0; c < 4; c++) {
			std::vector<float> buf(comb[c], 0.0f);
			float              lp = 0.0f;
			for (int i = 0, j = 0; i < n; i++, j = (j + 1) % comb[c]) {
				const float y = buf[j];
				lp            = y * 0.62f + lp * 0.38f; // damping
				buf[j]        = dry[i] + lp * 0.86f;
				(*out)[i] += y * 0.25f;
			}
		}
		for (int a = 0; a < 2; a++) {
			std::vector<float> buf(ap[a], 0.0f);
			for (int i = 0, j = 0; i < n; i++, j = (j + 1) % ap[a]) {
				const float b = buf[j], x = (*out)[i];
				buf[j]        = x + b * 0.5f;
				(*out)[i]     = b - x * 0.5f;
			}
		}
	};
	const int cl[4] = {1557 * 2, 1617 * 2, 1491 * 2, 1422 * 2}, cr[4] = {1580 * 2, 1640 * 2, 1514 * 2, 1445 * 2};
	const int al[2] = {556, 441}, ar[2] = {579, 464};
	reverb(cl, al, ol);
	reverb(cr, ar, orr);
	float m = 1e-6f;
	for (int i = 0; i < n; i++) {
		// the tail fades to nothing at the end of the buffer
		const float fade = i > n - kRate / 4 ? static_cast<float>(n - i) / (kRate / 4) : 1.0f;
		(*ol)[i]         = (dry[i] * 0.75f + (*ol)[i] * 0.55f) * fade;
		(*orr)[i]        = (dry[i] * 0.75f + (*orr)[i] * 0.55f) * fade;
		m                = std::max({m, std::fabs((*ol)[i]), std::fabs((*orr)[i])});
	}
	for (int i = 0; i < n; i++) (*ol)[i] *= peak / m, (*orr)[i] *= peak / m;
}

struct Voice {
	int    kind = 0;
	double pos  = 0.0; // in bank samples
};
struct State {
	std::mutex         m, prep; // m: the voices (the audio thread); prep: the synthesis (never under m)
	Bank               bank;
	std::atomic<bool>  ready {false};
	std::atomic<int>   active {0}; // voices playing (the audio thread's only read when silent)
	std::vector<Voice> voices;
	std::atomic<const void*> owner {nullptr}; // the main audio port that plays them (the first one to ask)
};
inline State& S() {
	static State s;
	return s;
}

inline void Prepare() {
	State& s = S();
	if (s.ready.load()) return;
	std::lock_guard lock(s.prep);
	if (s.ready.load()) return;
	// (peaks before the launcher's "Volumen general", which multiplies the whole game's mix: the game mixes at
	// -19..-30 dBFS, so these sit a little above its loudest sounds)
	Bank b;
	Synth(&b.l[0], &b.r[0], 98.0f, 4.0f, 0.16f, false); // G2
	Synth(&b.l[1], &b.r[1], 73.4f, 6.0f, 0.24f, true);  // D2, lower and louder
	{
		std::lock_guard lock2(s.m);
		s.bank = std::move(b);
	}
	s.ready = true;
}

// false: not synthesised yet (Prepare not run: nothing is synthesised on the caller's thread).
inline bool Strike(bool final) {
	State& s = S();
	if (!s.ready.load()) return false;
	std::lock_guard lock(s.m);
	if (s.voices.size() >= 4) s.voices.erase(s.voices.begin());
	s.voices.push_back({final ? 1 : 0, 0.0});
	s.active = static_cast<int>(s.voices.size());
	return true;
}

// The audio port's hook. port: its identity (the first main port to call owns the strikes). frames x ch interleaved.
inline void Mix(const void* port, void* data, uint32_t frames, uint32_t ch, uint32_t freq, bool is_float) {
	State& s = S();
	if (s.active.load(std::memory_order_relaxed) == 0 || data == nullptr || ch == 0 || freq == 0) return;
	const void* expected = nullptr;
	if (!s.owner.compare_exchange_strong(expected, port) && expected != port) return;
	std::lock_guard lock(s.m);
	const double step = static_cast<double>(kRate) / freq;
	for (auto& v: s.voices) {
		const auto& L = s.bank.l[v.kind];
		const auto& R = s.bank.r[v.kind];
		for (uint32_t f = 0; f < frames; f++) {
			const auto i = static_cast<size_t>(v.pos);
			if (i >= L.size()) break;
			const float l = L[i], r = R[i];
			if (is_float) {
				float* d = static_cast<float*>(data) + static_cast<size_t>(f) * ch;
				d[0] += l;
				if (ch > 1) d[1] += r;
			} else {
				int16_t* d = static_cast<int16_t*>(data) + static_cast<size_t>(f) * ch;
				d[0]       = static_cast<int16_t>(std::clamp(d[0] + l * 32767.0f, -32768.0f, 32767.0f));
				if (ch > 1) d[1] = static_cast<int16_t>(std::clamp(d[1] + r * 32767.0f, -32768.0f, 32767.0f));
			}
			v.pos += step;
		}
	}
	s.voices.erase(std::remove_if(s.voices.begin(), s.voices.end(), [&](const Voice& v) { return static_cast<size_t>(v.pos) >= s.bank.l[v.kind].size(); }),
	               s.voices.end());
	s.active = static_cast<int>(s.voices.size());
}

} // namespace DsGong
