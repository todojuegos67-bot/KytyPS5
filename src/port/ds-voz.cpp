// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (voz1) "Demon's Souls" PC port: voice chat between the players of the same game session (ds-voz.h).
//
// Why the port's own: the game has none. Its eboot (PPSA01341 01.007.000) imports 53 libraries and none is for voice:
// no libSceVoice, libSceVoiceQoS, libSceAudioIn, libSceNpVoice or libScePartyService (its import NIDs have none of
// sceVoiceInit 9TrhuGzberQ, sceAudioInOpen 5NE8Sjc7VC8, sceAudioInInput LozEOU8+anM, sceVoiceQoSInit U8IfNl6-Css).
// Every "voice" string of the eboot is Scream's (the sound engine's voices / channels). On PS5 the players talked
// through the system's party chat, outside the game.
//
// Threads (both below normal priority; none of the game's or the render thread is touched):
//  net:   one UDP socket of its own to the server's relay (3758). Voice hello every 2 s (only with the voice on): the
//         server answers who shares a game session with me (JOINED both) and has the voice on. Voice frames come in
//         here, are decoded (IMA ADPCM, a few microseconds) and queued per player.
//  audio: only while there is somebody to talk to. The speakers (WASAPI, default device, its own stream) at 16 kHz
//         mono: the players' queues mixed (a 60 ms jitter buffer each). The microphone (default capture device): (voz2)
//         open mic, opened only while it is not silenced and there is someone to talk to (a noise gate decides what is
//         sent); silenced (the default) it is closed: nothing is captured.
// Packet (after "DSR\x03" [+ u64 src account from the server]): u16 seq, u8 codec (1), u8 flags (1: last of a talk),
// u8 level (peak, 0-255), then the IMA ADPCM block: s16 predictor, u8 step index, u8 0, 160 bytes (320 samples).
#include "port/ds-voz.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmreg.h>
#include <objbase.h>
#include <propidl.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <iterator>
#include <string>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>

namespace Port::Voz {

namespace {

#if defined(_WIN32)
using sock_t                  = SOCKET;
constexpr sock_t kBadSock     = INVALID_SOCKET;
[[maybe_unused]] void CloseSock(sock_t s) { closesocket(s); }
#else
using sock_t                  = int;
constexpr sock_t kBadSock     = -1;
[[maybe_unused]] void CloseSock(sock_t s) { close(s); }
#endif

[[maybe_unused]] constexpr int kRate = 16000;
constexpr int      kFrame        = 320;  // 20 ms
constexpr int      kAdpcmBytes   = 4 + kFrame / 2;
constexpr int      kHead         = 5;    // seq, codec, flags, level
constexpr uint8_t  kCodecAdpcm   = 1;
constexpr int      kJitterStart  = 3;    // frames queued before a player is heard (60 ms)
constexpr int      kJitterMax    = 12;   // more than this (240 ms): the oldest are dropped down to kJitterStart + 1
constexpr int      kRelayPort    = 3758;

// ---- IMA ADPCM (the standard tables), one self-contained block per 20 ms frame: a lost packet loses only its own 20 ms.
constexpr int16_t kStep[89] = {7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
                               31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
                               130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
                               544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
                               2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
                               9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
constexpr int8_t  kIndex[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

struct Adpcm {
	int pred  = 0;
	int index = 0;
	int Step(int code) {
		const int step = kStep[index];
		int       diff = step >> 3;
		if (code & 4) diff += step;
		if (code & 2) diff += step >> 1;
		if (code & 1) diff += step >> 2;
		pred  = std::clamp(code & 8 ? pred - diff : pred + diff, -32768, 32767);
		index = std::clamp(index + kIndex[code], 0, 88);
		return pred;
	}
	int Encode(int sample) {
		const int step = kStep[index];
		int       diff = sample - pred;
		int       code = 0;
		if (diff < 0) code = 8, diff = -diff;
		if (diff >= step) code |= 4, diff -= step;
		if (diff >= step >> 1) code |= 2, diff -= step >> 1;
		if (diff >= step >> 2) code |= 1;
		Step(code);
		return code;
	}
};

void EncodeFrame(const int16_t* pcm, Adpcm* st, uint8_t* out) { // kAdpcmBytes
	const int16_t p = static_cast<int16_t>(st->pred);
	std::memcpy(out, &p, 2);
	out[2] = static_cast<uint8_t>(st->index);
	out[3] = 0;
	for (int i = 0; i < kFrame; i += 2) {
		const int lo = st->Encode(pcm[i]), hi = st->Encode(pcm[i + 1]);
		out[4 + i / 2] = static_cast<uint8_t>(lo | (hi << 4));
	}
}
bool DecodeFrame(const uint8_t* in, int16_t* pcm) {
	Adpcm   st;
	int16_t p = 0;
	std::memcpy(&p, in, 2);
	st.pred  = p;
	st.index = in[2];
	if (st.index > 88) return false;
	for (int i = 0; i < kFrame; i += 2) {
		pcm[i]     = static_cast<int16_t>(st.Step(in[4 + i / 2] & 15));
		pcm[i + 1] = static_cast<int16_t>(st.Step(in[4 + i / 2] >> 4));
	}
	return true;
}

using Clock = std::chrono::steady_clock;
double NowS() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }
uint32_t NowMs() { return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count()); }

// ---- State.
struct Speaker {
	std::string                              name;
	std::deque<std::array<int16_t, kFrame>>  q;
	size_t                                   pos      = 0;     // in q.front()
	bool                                     playing  = false;
	bool                                     have_seq = false;
	uint16_t                                 next_seq = 0;
	double                                   heard    = 0;     // last sample played (indicator)
	float                                    level    = 0;
};

std::mutex                    g_m; // all below
std::map<uint64_t, Speaker>   g_speakers;
std::map<uint64_t, std::string> g_peers; // account -> name (the server's last answer)
double                        g_peers_t = 0;
std::set<std::string>         g_muted;
std::string                   g_dev_in, g_dev_out;
bool                          g_server_voice = true;
long long                     g_sent_bytes = 0;
long long                     g_sent = 0, g_recv = 0, g_lost = 0, g_late = 0, g_under = 0;
int                           g_rtt_ms = -1;
double                        g_buf_ms_sum = 0;
long long                     g_buf_ms_n = 0;
float                         g_my_level = 0;
double                        g_my_talk = 0; // last frame sent

std::atomic<int>              g_mode {kOn};
std::atomic<int>              g_volume {100};
std::atomic<bool>             g_mic_on {false}; // (voz2) false: my microphone silenced (closed)
std::atomic<bool>             g_started {false}, g_indicator {false}, g_mic_open {false}, g_active {false};
void (*g_bump)()                                = nullptr;
std::string (*g_token)()                        = nullptr;
std::string (*g_host_fn)()                      = nullptr;
std::string                   g_host;
std::condition_variable       g_cv;

std::mutex                    g_sock_m;
sock_t                        g_sock = kBadSock;
sockaddr_in                   g_addr {};
bool                          g_addr_ok = false;

void SendRaw(const void* data, size_t len) {
	std::lock_guard lock(g_sock_m);
	if (g_sock == kBadSock || !g_addr_ok) return;
	sendto(g_sock, static_cast<const char*>(data), static_cast<int>(len), 0, reinterpret_cast<const sockaddr*>(&g_addr), sizeof(g_addr));
}

std::string Lower(std::string s) {
	for (char& c: s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

// ---- The net thread.
void HandleVoice(const uint8_t* p, int n) { // "DSR\x03" + u64 src + frame
	if (n < 4 + 8 + kHead + kAdpcmBytes) return;
	uint64_t src = 0;
	std::memcpy(&src, p + 4, 8);
	const uint8_t* f = p + 12;
	uint16_t       seq = 0;
	std::memcpy(&seq, f, 2);
	if (f[2] != kCodecAdpcm) return; // a codec this build does not know: skipped
	std::array<int16_t, kFrame> pcm {};
	if (!DecodeFrame(f + kHead, pcm.data())) return;
	if (g_mode.load(std::memory_order_relaxed) == kOff) return;
	std::lock_guard lock(g_m);
	auto pn = g_peers.find(src);
	if (pn == g_peers.end()) return; // not (or no longer) in my session
	if (g_muted.count(Lower(pn->second)) != 0) return;
	g_recv++;
	Speaker& sp = g_speakers[src];
	sp.name     = pn->second;
	sp.level    = f[4] / 255.0f;
	if (sp.have_seq) {
		const int16_t gap = static_cast<int16_t>(seq - sp.next_seq);
		if (gap < 0) { g_late++; return; } // late or repeated: dropped
		if (gap > 0) {
			g_lost += gap;
			for (int k = 0; k < std::min<int>(gap, 3) && sp.playing; k++) sp.q.push_back({}); // the lost 20 ms as silence (keeps time)
		}
	}
	sp.have_seq = true;
	sp.next_seq = static_cast<uint16_t>(seq + 1);
	sp.q.push_back(pcm);
	if (static_cast<int>(sp.q.size()) > kJitterMax) { // a burst (or a stall here): back to a short delay
		while (static_cast<int>(sp.q.size()) > kJitterStart + 1) sp.q.pop_front();
		sp.pos = 0;
	}
	if (f[3] & 1) sp.have_seq = false; // the talk ended: the next one starts its own count
	g_cv.notify_all();
}

void HandlePeers(const uint8_t* p, int n) { // "DSR\x04" + u32 echo + u8 count + entries
	if (n < 9) return;
	uint32_t echo = 0;
	std::memcpy(&echo, p + 4, 4);
	std::map<uint64_t, std::string> peers;
	int at = 9;
	for (int k = 0; k < p[8] && at + 9 <= n; k++) {
		uint64_t a = 0;
		std::memcpy(&a, p + at, 8);
		const int len = p[at + 8];
		if (at + 9 + len > n) break;
		peers[a] = std::string(reinterpret_cast<const char*>(p + at + 9), static_cast<size_t>(len));
		at += 9 + len;
	}
	bool changed = false;
	{
		std::lock_guard lock(g_m);
		g_rtt_ms       = static_cast<int>(NowMs() - echo);
		g_server_voice = true;
		changed        = peers != g_peers;
		g_peers        = peers;
		g_peers_t      = NowS();
		for (auto it = g_speakers.begin(); it != g_speakers.end();)
			it = g_peers.count(it->first) == 0 ? g_speakers.erase(it) : std::next(it);
	}
	if (changed) {
		std::string names;
		for (const auto& [a, nm]: peers) names += (names.empty() ? "" : ", ") + nm;
		std::printf("[voz] jugadores de tu sesion con voz: %zu (%s)\n", peers.size(), names.c_str());
		std::fflush(stdout);
	}
	g_active = !peers.empty() && g_mode.load() != kOff;
	g_cv.notify_all();
}

bool Resolve() {
	addrinfo hints {};
	hints.ai_family   = AF_INET;
	hints.ai_socktype = SOCK_DGRAM;
	addrinfo* res     = nullptr;
	if (getaddrinfo(g_host.c_str(), std::to_string(kRelayPort).c_str(), &hints, &res) != 0 || res == nullptr) return false;
	std::lock_guard lock(g_sock_m);
	std::memcpy(&g_addr, res->ai_addr, sizeof(g_addr));
	g_addr_ok = true;
	freeaddrinfo(res);
	return true;
}

void NetLoop() {
#if defined(_WIN32)
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	{ WSADATA wsa {}; WSAStartup(MAKEWORD(2, 2), &wsa); }
#endif
	g_host = g_host_fn != nullptr ? g_host_fn() : std::string("127.0.0.1");
	std::printf("[voz] chat de voz listo (%s): servidor %s:%d, codec IMA-ADPCM 16 kHz mono (64 kbps)\n",
	            g_mode.load() == kOff ? "apagado" : g_mic_on.load() ? "activado, micro activo" : "activado, micro silenciado", g_host.c_str(), kRelayPort);
	std::fflush(stdout);
	sock_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == kBadSock) {
		std::printf("[voz] no se pudo abrir el socket UDP: sin chat de voz\n");
		std::fflush(stdout);
		return;
	}
	{
		std::lock_guard lock(g_sock_m);
		g_sock = s;
	}
	std::vector<uint8_t> buf(2048);
	double last_hello = 0, last_resolve = -100, first_unanswered = 0;
	int    was_mode = -1;
	bool   said_old = false;
	for (;;) {
		const double t    = NowS();
		const int    mode = g_mode.load();
		if (!g_addr_ok && t - last_resolve > 10) {
			last_resolve = t;
			if (!Resolve()) {
				std::printf("[voz] no se encuentra el servidor %s (reintento en 10 s)\n", g_host.c_str());
				std::fflush(stdout);
			}
		}
		if (mode == kOff && was_mode != kOff && was_mode != -1) { // off: the server forgets this endpoint now
			const char bye[4] = {'D', 'S', 'R', 5};
			SendRaw(bye, 4);
			std::lock_guard lock(g_m);
			g_peers.clear();
			g_speakers.clear();
			g_active = false;
		}
		was_mode = mode;
		if (mode != kOff && t - last_hello > 2.0) {
			last_hello = t;
			const std::string token = g_token != nullptr ? g_token() : std::string();
			if (!token.empty()) {
				std::string hello("DSR\x04", 4);
				const uint32_t ms = NowMs();
				hello.append(reinterpret_cast<const char*>(&ms), 4);
				hello += token;
				SendRaw(hello.data(), hello.size());
				double since = 0;
				{
					std::lock_guard lock(g_m);
					since = g_peers_t;
				}
				if (t - since > 7) { // no answer for 7 s: nobody to talk to (an old server never answers)
					if (first_unanswered == 0) first_unanswered = t;
					bool had = false;
					{
						std::lock_guard lock(g_m);
						had = !g_peers.empty();
						g_peers.clear();
						g_speakers.clear();
						if (t - first_unanswered > 12 && since == 0) g_server_voice = false;
					}
					g_active = false;
					if (had) std::printf("[voz] sin respuesta del servidor: chat de voz en pausa\n");
					if (!said_old && t - first_unanswered > 12 && since == 0) {
						said_old = true;
						std::printf("[voz] el servidor no contesta al saludo de voz (servidor sin chat de voz): no hay voz\n");
					}
					std::fflush(stdout);
				} else {
					first_unanswered = 0;
				}
			}
		}
		fd_set rs;
		FD_ZERO(&rs);
		FD_SET(s, &rs);
		timeval wait {0, 100000};
		if (select(static_cast<int>(s + 1), &rs, nullptr, nullptr, &wait) <= 0) continue;
		const int n = static_cast<int>(recv(s, reinterpret_cast<char*>(buf.data()), static_cast<int>(buf.size()), 0));
		if (n < 4 || std::memcmp(buf.data(), "DSR", 3) != 0) continue;
		if (buf[3] == 3) HandleVoice(buf.data(), n);
		else if (buf[3] == 4) HandlePeers(buf.data(), n);
	}
}

// ---- The audio thread.
// Rate / channel conversion for devices that do not take 16 kHz mono (when the shared-mode converter is refused).
struct Resampler {
	double frac = 0, lp = 0;
	float  last = 0;
	// in: mono float at `from`; out appended at `to`.
	void Run(const float* in, size_t n, int from, int to, std::vector<float>* out) {
		if (from == to) {
			out->insert(out->end(), in, in + n);
			return;
		}
		const double step = static_cast<double>(from) / to;
		const double a    = from > to ? std::min(1.0, 2.0 * 3.14159265 * 0.45 * to / from) : 1.0; // one pole below the new Nyquist
		for (size_t i = 0; i < n; i++) {
			lp = lp + a * (in[i] - lp);
			const float cur = static_cast<float>(lp);
			while (frac < 1.0) {
				out->push_back(last + static_cast<float>(frac) * (cur - last));
				frac += step;
			}
			frac -= 1.0;
			last = cur;
		}
	}
};

struct Frames { // the speakers' mix, one 20 ms frame at a time
	std::array<int16_t, kFrame> mix {};
	void Make() {
		const float vol = g_volume.load(std::memory_order_relaxed) / 100.0f;
		std::array<float, kFrame> acc {};
		const double now = NowS();
		{
			std::lock_guard lock(g_m);
			int    depth = 0;
			for (auto& [a, sp]: g_speakers) {
				if (!sp.playing && static_cast<int>(sp.q.size()) >= kJitterStart) sp.playing = true;
				if (!sp.playing) continue;
				depth = std::max(depth, static_cast<int>(sp.q.size()));
				for (int i = 0; i < kFrame; i++) {
					if (sp.q.empty()) { // ran dry: silence until kJitterStart frames again
						sp.playing = false;
						sp.pos     = 0;
						g_under++;
						break;
					}
					acc[i] += sp.q.front()[sp.pos];
					if (++sp.pos == kFrame) sp.q.pop_front(), sp.pos = 0;
				}
				sp.heard = now;
			}
			g_buf_ms_sum += depth * 20.0;
			g_buf_ms_n++;
		}
		for (int i = 0; i < kFrame; i++) {
			float v = acc[i] * vol;
			// soft limit; (voz-vol) a tanh knee above 24000 (up to 300 % now): it never reaches full scale, so never clips hard
			if (std::fabs(v) > 24000.0f) v = std::copysign(24000.0f + 8767.0f * std::tanh((std::fabs(v) - 24000.0f) / 8767.0f), v);
			mix[i] = static_cast<int16_t>(std::clamp(v, -32767.0f, 32767.0f));
		}
	}
};

#if defined(_WIN32)
// PKEY_Device_FriendlyName (functiondiscoverykeys_devpkey.h), defined here so no INITGUID is needed.
constexpr PROPERTYKEY kFriendlyName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};

std::string DeviceName(IMMDevice* dev) {
	std::string     out = "?";
	IPropertyStore* ps  = nullptr;
	if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &ps)) && ps != nullptr) {
		PROPVARIANT v;
		PropVariantInit(&v);
		if (SUCCEEDED(ps->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR && v.pwszVal != nullptr) {
			char u8[256] {};
			WideCharToMultiByte(CP_UTF8, 0, v.pwszVal, -1, u8, sizeof(u8) - 1, nullptr, nullptr);
			out = u8;
		}
		PropVariantClear(&v);
		ps->Release();
	}
	return out;
}

struct Stream {
	IAudioClient*        client  = nullptr;
	IAudioRenderClient*  render  = nullptr;
	IAudioCaptureClient* capture = nullptr;
	UINT32               frames  = 0;    // the buffer
	int                  rate    = kRate;
	int                  chans   = 1;
	bool                 is_float = false;
	bool                 native  = false; // 16 kHz mono s16: no conversion here
	Resampler            rs;
	std::string          name;
	bool Open(bool is_capture) {
		IMMDeviceEnumerator* en  = nullptr;
		IMMDevice*           dev = nullptr;
		if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) || en == nullptr)
			return false;
		const HRESULT hr = en->GetDefaultAudioEndpoint(is_capture ? eCapture : eRender, eConsole, &dev);
		en->Release();
		if (FAILED(hr) || dev == nullptr) return false;
		name = DeviceName(dev);
		bool ok = SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) && client != nullptr;
		dev->Release();
		if (!ok) return false;
		// First 16 kHz mono 16-bit with Windows' own converter (AUTOCONVERTPCM | SRC_DEFAULT_QUALITY, Windows 8.1+).
		WAVEFORMATEX want {};
		want.wFormatTag      = WAVE_FORMAT_PCM;
		want.nChannels       = 1;
		want.nSamplesPerSec  = kRate;
		want.wBitsPerSample  = 16;
		want.nBlockAlign     = 2;
		want.nAvgBytesPerSec = kRate * 2;
		const DWORD flags    = 0x80000000u /*AUTOCONVERTPCM*/ | 0x08000000u /*SRC_DEFAULT_QUALITY*/;
		const REFERENCE_TIME dur = is_capture ? 2000000 : 1000000; // 200 ms in, 100 ms out
		if (SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, dur, 0, &want, nullptr))) {
			native = true;
		} else { // the device's own format, converted here
			client->Release();
			client = nullptr;
			IMMDeviceEnumerator* en2  = nullptr;
			IMMDevice*           dev2 = nullptr;
			if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en2))) || en2 == nullptr)
				return false;
			const HRESULT hr2 = en2->GetDefaultAudioEndpoint(is_capture ? eCapture : eRender, eConsole, &dev2);
			en2->Release();
			if (FAILED(hr2) || dev2 == nullptr) return false;
			ok = SUCCEEDED(dev2->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) && client != nullptr;
			dev2->Release();
			if (!ok) return false;
			WAVEFORMATEX* mix = nullptr;
			if (FAILED(client->GetMixFormat(&mix)) || mix == nullptr) return false;
			rate     = static_cast<int>(mix->nSamplesPerSec);
			chans    = mix->nChannels;
			is_float = mix->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
			           (mix->wFormatTag == WAVE_FORMAT_EXTENSIBLE && mix->wBitsPerSample == 32 &&
			            reinterpret_cast<WAVEFORMATEXTENSIBLE*>(mix)->SubFormat.Data1 == 3 /*IEEE float*/);
			const bool s16 = !is_float && mix->wBitsPerSample == 16;
			ok             = (is_float || s16) && SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, dur, 0, mix, nullptr));
			CoTaskMemFree(mix);
			if (!ok) return false;
		}
		if (FAILED(client->GetBufferSize(&frames))) return false;
		ok = is_capture ? SUCCEEDED(client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&capture))) && capture != nullptr
		                : SUCCEEDED(client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&render))) && render != nullptr;
		return ok && SUCCEEDED(client->Start());
	}
	void Close() {
		if (client != nullptr) client->Stop();
		if (render != nullptr) render->Release();
		if (capture != nullptr) capture->Release();
		if (client != nullptr) client->Release();
		client  = nullptr;
		render  = nullptr;
		capture = nullptr;
		native  = false;
		rs      = {};
	}
	bool Ok() const { return client != nullptr; }
};
#endif

// The microphone's side: 20 ms frames, the noise gate (open mic), (voz-vol) the automatic gain, encoded and sent.
// (voz-vol) Automatic gain control (AGC), here in the sender before encoding (the others hear it; nothing of theirs
// changes): many microphones give speech at -30..-40 dBFS RMS (heard low even at 200 %). Only the frames that open the
// gate (speech: rms over the gate's threshold) move it: towards an RMS of -18 dBFS (kAgcTarget), x0.5..x6 (kAgcMax);
// down fast (~60 ms) when the voice is louder, up slowly (~2 s) when it is quieter. While the gate is closed nothing is
// sent and the gain holds; in the gate's 400 ms tail (the pauses between words) at most x2, so the room's noise is not
// raised with the voice. Then a peak limiter at -1 dBFS (the whole frame is known before it is sent: no overshoot,
// release ~150 ms) and a soft clip for safety. The gate decides on the raw level (the gain never opens it).
// KYTY_VOZ_AGC=0 turns it off. Log: "[voz] micro (30 s): ..." every 30 s with the mean level and the gain applied.
constexpr float kAgcTarget = 4125.0f;  // -18 dBFS RMS (32767 * 10^(-18/20))
constexpr float kAgcMax    = 6.0f;     // +15.6 dB
constexpr float kAgcMin    = 0.5f;     // -6 dB
constexpr float kAgcTail   = 2.0f;     // gate tail (no speech in the frame): at most x2
constexpr float kAgcCeil   = 29205.0f; // -1 dBFS

bool AgcOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VOZ_AGC");
		return v == nullptr || *v == '\0' || *v != '0';
	}();
	return on;
}

struct Sender {
	std::vector<float> pending; // 16 kHz mono, float in s16 range
	Adpcm              enc;
	uint16_t           seq   = 0;
	bool               talking = false;
	float              floor = 300.0f; // the noise floor (open mic)
	double             gate_until = 0;
	float              agc     = 2.0f; // (voz-vol) the AGC's gain (kept between talks; a first guess of +6 dB)
	float              applied = 1.0f; // the gain of the last frame sent (ramped to the next one: no clicks)
	float              lim     = 1.0f; // the limiter's gain reduction (1 = none)
	double             log_t   = 0;    // the 30 s log
	double             log_rms_db = 0, log_gain_db = 0;
	long long          log_speech = 0, log_sent = 0, log_limited = 0;
	void Push(const float* p, size_t n) { pending.insert(pending.end(), p, p + n); }
	void Stop() { // (voz2) the microphone closes: the end of a talk is told (flag 1), nothing is left queued
		pending.clear();
		gate_until = 0;
		if (talking) {
			std::array<int16_t, kFrame> z {};
			Out(z.data(), 0, true);
		}
		talking = false;
	}
	void Run() {
		while (pending.size() >= kFrame) {
			std::array<int16_t, kFrame> pcm {};
			float peak = 0, energy = 0;
			for (int i = 0; i < kFrame; i++) {
				const float v = std::clamp(pending[static_cast<size_t>(i)], -32767.0f, 32767.0f);
				pcm[static_cast<size_t>(i)] = static_cast<int16_t>(v);
				peak = std::max(peak, std::fabs(v));
				energy += v * v;
			}
			pending.erase(pending.begin(), pending.begin() + kFrame);
			const float  rms  = std::sqrt(energy / kFrame);
			bool         send = false;
			const double now  = NowS();
			if (g_mode.load(std::memory_order_relaxed) != kOff && g_mic_on.load(std::memory_order_relaxed)) {
				floor = rms < floor ? floor * 0.9f + rms * 0.1f : floor * 0.999f + rms * 0.001f; // falls fast, rises slowly
				floor = std::clamp(floor, 60.0f, 3000.0f);
				if (rms > std::max(450.0f, floor * 3.0f)) gate_until = now + 0.4; // speech: open (and 400 ms after)
				send = now < gate_until;
			}
			if (!send) {
				if (talking) { // the last frame was sent: tell the end (flag 1) with a silent frame
					std::array<int16_t, kFrame> z {};
					Out(z.data(), 0, true);
				}
				talking = false;
				continue;
			}
			if (!talking) enc = {};
			talking = true;
			if (AgcOn()) peak = Agc(pcm.data(), rms, peak, floor);
			Out(pcm.data(), static_cast<uint8_t>(std::min(255.0f, peak / 128.0f)), false);
			std::lock_guard lock(g_m);
			g_my_talk  = now;
			g_my_level = peak / 32767.0f;
		}
		AgcLog(NowS());
	}
	// (voz-vol) One 20 ms frame through the AGC and the limiter, in place; the peak after them.
	float Agc(int16_t* pcm, float rms, float peak, float noise) {
		const bool speech = rms > std::max(450.0f, noise * 3.0f); // the gate's own test: this frame opened it
		if (speech) {
			const float want = std::clamp(kAgcTarget / std::max(rms, 1.0f), kAgcMin, kAgcMax);
			const float k    = want < agc ? 0.28f : 0.01f; // per 20 ms: down ~60 ms, up ~2 s
			agc = std::exp(std::log(agc) + (std::log(want) - std::log(agc)) * k);
			log_rms_db += 20.0 * std::log10(std::max(rms, 1.0f) / 32767.0);
			log_speech++;
		}
		const float g    = speech ? agc : std::min(agc, kAgcTail);
		const float post = peak * g;
		const float need = post > kAgcCeil ? kAgcCeil / post : 1.0f;
		if (need < lim) lim = need, log_limited++;
		else lim += (std::min(need, 1.0f) - lim) * 0.125f; // release ~150 ms
		const float to   = g * lim;
		const float from = applied;
		float       out  = 0;
		for (int i = 0; i < kFrame; i++) {
			const float gi = from + (to - from) * static_cast<float>(i + 1) / kFrame;
			float       v  = pcm[i] * gi;
			const float a  = std::fabs(v);
			if (a > kAgcCeil) v = std::copysign(kAgcCeil + (32767.0f - kAgcCeil) * std::tanh((a - kAgcCeil) / (32767.0f - kAgcCeil)), v);
			pcm[i] = static_cast<int16_t>(std::clamp(v, -32767.0f, 32767.0f));
			out    = std::max(out, std::fabs(v));
		}
		applied = to;
		log_gain_db += 20.0 * std::log10(std::max(to, 1e-3f));
		log_sent++;
		return out;
	}
	void AgcLog(double now) {
		if (log_t == 0) log_t = now;
		if (now - log_t < 30.0) return;
		log_t = now;
		if (!AgcOn()) {
			std::printf("[voz] micro (30 s): ganancia automatica apagada (KYTY_VOZ_AGC=0)\n");
		} else if (log_speech == 0) {
			std::printf("[voz] micro (30 s): sin voz (puerta cerrada); ganancia automatica en x%.1f (%+.1f dB), objetivo -18 dBFS\n", agc, 20.0 * std::log10(agc));
		} else {
			const double in_db = log_rms_db / log_speech, g_db = log_sent > 0 ? log_gain_db / log_sent : 0.0;
			std::printf("[voz] micro (30 s): nivel medio de la voz %.1f dBFS RMS (%lld tramas de voz) | ganancia automatica media %+.1f dB (x%.1f, ahora x%.1f, max x%.0f) | "
			            "salida ~%.1f dBFS (objetivo -18) | limitador en %lld tramas\n",
			            in_db, log_speech, g_db, std::pow(10.0, g_db / 20.0), agc, kAgcMax, in_db + g_db, log_limited);
		}
		std::fflush(stdout);
		log_rms_db = log_gain_db = 0;
		log_speech = log_sent = log_limited = 0;
	}
	void Out(const int16_t* pcm, uint8_t level, bool last) {
		std::array<uint8_t, 4 + kHead + kAdpcmBytes> pk {};
		pk[0] = 'D', pk[1] = 'S', pk[2] = 'R', pk[3] = 3;
		std::memcpy(&pk[4], &seq, 2);
		seq++;
		pk[6] = kCodecAdpcm;
		pk[7] = last ? 1 : 0;
		pk[8] = level;
		EncodeFrame(pcm, &enc, &pk[4 + kHead]);
		SendRaw(pk.data(), pk.size());
		std::lock_guard lock(g_m);
		g_sent++;
		g_sent_bytes += static_cast<long long>(pk.size()) + 28; // + IPv4 / UDP headers
	}
};

void Indicator() {
	const double now = NowS();
	bool         on  = false;
	{
		std::lock_guard lock(g_m);
		on = now - g_my_talk < 0.3;
		for (const auto& [a, sp]: g_speakers) on = on || now - sp.heard < 0.3;
	}
	static bool was_active = false, was_mic = false; // (voz2) the mic icon (shown while there is a session with voice)
	const bool  active = g_active.load(), mic = g_mic_on.load();
	const bool  icon   = active != was_active || (active && mic != was_mic);
	was_active = active, was_mic = mic;
	if ((g_indicator.exchange(on) != on || icon) && g_bump != nullptr) g_bump();
}

void StatsLine(double* last) {
	const double now = NowS();
	if (now - *last < 10.0) return;
	*last = now;
	std::lock_guard lock(g_m);
	std::string names;
	for (const auto& [a, nm]: g_peers) names += (names.empty() ? "" : ", ") + nm;
	static long long last_bytes = 0;
	const double     kbps       = (g_sent_bytes - last_bytes) * 8.0 / 10.0 / 1000.0;
	last_bytes                  = g_sent_bytes;
	std::printf("[voz] chat de voz activado, micro %s | dispositivo: %s%s | altavoz: %s | codec IMA-ADPCM 16 kHz mono 64 kbps (%.0f kbps en la red ahora) | enviados %lld, recibidos %lld, perdidos %lld, "
	            "tarde %lld, cortes %lld | latencia: ida y vuelta al servidor %d ms + bufer %.0f ms + dispositivo ~30 ms | con: %s\n",
	            g_mic_on.load() ? "activo (abierto)" : "silenciado (cerrado, no se captura nada)", g_dev_in.empty() ? "(cerrado)" : g_dev_in.c_str(),
	            g_mic_open.load() ? "" : " (cerrado)", g_dev_out.empty() ? "(ninguno)" : g_dev_out.c_str(), kbps, g_sent, g_recv, g_lost, g_late, g_under,
	            g_rtt_ms, g_buf_ms_n > 0 ? g_buf_ms_sum / g_buf_ms_n : 0.0, names.c_str());
	std::fflush(stdout);
	g_buf_ms_sum = 0;
	g_buf_ms_n   = 0;
}

void AudioLoop() {
#if defined(_WIN32)
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	Stream out, in;
	double out_retry = 0, in_retry = 0;
#endif
	Frames             frames;
	size_t             frame_pos = kFrame; // in frames.mix: all used
	Sender             sender;
	double             last_stats = NowS();
	std::vector<float> tmp, conv;
	for (;;) {
		const bool active = g_active.load();
		if (!active) {
#if defined(_WIN32)
			if (out.Ok() || in.Ok()) {
				out.Close();
				in.Close();
				g_mic_open = false;
				std::printf("[voz] nadie con quien hablar: micro y altavoz de voz cerrados\n");
				std::fflush(stdout);
			}
#endif
			sender.Stop();
			Indicator();
			std::unique_lock lock(g_m);
			g_cv.wait_for(lock, std::chrono::milliseconds(500));
			continue;
		}
		const double now = NowS();
		// (voz2) the microphone: open while not silenced (and there is someone); silenced, the device is closed
		const bool want_mic = g_mic_on.load();
#if defined(_WIN32)
		if (!out.Ok() && now > out_retry) {
			if (out.Open(false)) {
				std::lock_guard lock(g_m);
				g_dev_out = out.name;
				std::printf("[voz] altavoz: %s (%s)\n", out.name.c_str(), out.native ? "16 kHz mono" : "formato del dispositivo, convertido");
			} else {
				out.Close();
				out_retry = now + 5;
				std::printf("[voz] no se pudo abrir el altavoz por defecto (reintento en 5 s)\n");
			}
			std::fflush(stdout);
		}
		if (want_mic && !in.Ok() && now > in_retry) {
			if (in.Open(true)) {
				g_mic_open = true;
				std::lock_guard lock(g_m);
				g_dev_in = in.name;
				std::printf("[voz] micro abierto: %s (%s)\n", in.name.c_str(), in.native ? "16 kHz mono" : "formato del dispositivo, convertido");
			} else {
				in.Close();
				in_retry = now + 5;
				std::printf("[voz] no se pudo abrir el micro por defecto (reintento en 5 s)\n");
			}
			std::fflush(stdout);
		} else if (!want_mic && in.Ok()) {
			sender.Stop();
			in.Close();
			g_mic_open = false;
			{
				std::lock_guard lock(g_m);
				g_dev_in.clear();
			}
			std::printf("[voz] micro silenciado: dispositivo de captura cerrado\n");
			std::fflush(stdout);
		}
		// capture: everything there, to 16 kHz mono
		if (in.Ok()) {
			UINT32 next = 0;
			while (SUCCEEDED(in.capture->GetNextPacketSize(&next)) && next > 0) {
				BYTE*  data = nullptr;
				UINT32 n    = 0;
				DWORD  fl   = 0;
				const HRESULT hr = in.capture->GetBuffer(&data, &n, &fl, nullptr, nullptr);
				if (FAILED(hr)) break;
				tmp.assign(n, 0.0f);
				if ((fl & AUDCLNT_BUFFERFLAGS_SILENT) == 0 && data != nullptr) {
					for (UINT32 i = 0; i < n; i++) {
						float v = 0;
						for (int c = 0; c < in.chans; c++) {
							const size_t at = static_cast<size_t>(i) * in.chans + c;
							v += in.native || !in.is_float ? reinterpret_cast<const int16_t*>(data)[at] : reinterpret_cast<const float*>(data)[at] * 32767.0f;
						}
						tmp[i] = v / static_cast<float>(in.chans);
					}
				}
				in.capture->ReleaseBuffer(n);
				conv.clear();
				in.rs.Run(tmp.data(), tmp.size(), in.native ? kRate : in.rate, kRate, &conv);
				sender.Push(conv.data(), conv.size());
			}
			if (next == 0 && FAILED(in.capture->GetNextPacketSize(&next))) { // the device went (unplugged): opened again later
				in.Close();
				g_mic_open = false;
				in_retry   = now + 1;
			}
			sender.Run();
		}
		// playback: keep ~40 ms queued in the device
		if (out.Ok()) {
			UINT32 padding = 0;
			if (FAILED(out.client->GetCurrentPadding(&padding))) {
				out.Close();
				out_retry = now + 1;
			} else {
				const UINT32 rate   = static_cast<UINT32>(out.native ? kRate : out.rate);
				const UINT32 target = std::min<UINT32>(out.frames, rate * 40 / 1000);
				while (padding < target) {
					// 10 ms of the mix at 16 kHz, converted to the device's rate
					tmp.resize(160);
					for (size_t i = 0; i < 160; i++) {
						if (frame_pos >= kFrame) frames.Make(), frame_pos = 0;
						tmp[i] = frames.mix[frame_pos++];
					}
					conv.clear();
					out.rs.Run(tmp.data(), tmp.size(), kRate, static_cast<int>(rate), &conv);
					const UINT32 n = std::min<UINT32>(static_cast<UINT32>(conv.size()), out.frames - padding);
					BYTE*        data = nullptr;
					if (n == 0 || FAILED(out.render->GetBuffer(n, &data)) || data == nullptr) break;
					for (UINT32 i = 0; i < n; i++)
						for (int c = 0; c < (out.native ? 1 : out.chans); c++) {
							const size_t at = static_cast<size_t>(i) * (out.native ? 1 : out.chans) + c;
							if (out.native || !out.is_float) reinterpret_cast<int16_t*>(data)[at] = static_cast<int16_t>(conv[i]);
							else reinterpret_cast<float*>(data)[at] = conv[i] / 32768.0f;
						}
					out.render->ReleaseBuffer(n, 0);
					padding += n;
				}
			}
		}
#else
		if (!want_mic) sender.Stop();
		(void)frame_pos;
		(void)now;
		static int tick = 0;
		if (++tick % 2 == 0) frames.Make(); // no device here (Linux tests): the queues are still consumed, in real time
#endif
		Indicator();
		StatsLine(&last_stats);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
}

} // namespace

void Start(std::string (*host)(), std::string (*token)()) {
	if (g_started.exchange(true)) return;
	g_host_fn = host;
	g_token   = token;
	std::thread(NetLoop).detach();
	std::thread(AudioLoop).detach();
}
void SetBump(void (*bump)()) { g_bump = bump; }

void SetMode(int mode) {
	mode = mode == kOff ? kOff : kOn;
	if (g_mode.exchange(mode) != mode) {
		std::printf("[voz] chat de voz: %s\n", mode == kOff ? "desactivado (ni se oye ni se habla)" : "activado");
		std::fflush(stdout);
	}
	if (mode == kOff) g_active = false;
	else {
		std::lock_guard lock(g_m);
		g_active = !g_peers.empty();
	}
	g_cv.notify_all();
}
int  GetMode() { return g_mode.load(); }
void SetVolume(int percent) { g_volume = std::clamp(percent, 0, 300); } // (voz-vol) 0-300 %
int  GetVolume() { return g_volume.load(std::memory_order_relaxed); }

void SetMuted(const std::string& csv) {
	std::lock_guard lock(g_m);
	g_muted.clear();
	size_t at = 0;
	while (at <= csv.size()) {
		size_t end = csv.find(',', at);
		if (end == std::string::npos) end = csv.size();
		std::string n = csv.substr(at, end - at);
		while (!n.empty() && n.front() == ' ') n.erase(n.begin());
		while (!n.empty() && n.back() == ' ') n.pop_back();
		if (!n.empty()) g_muted.insert(Lower(n));
		at = end + 1;
	}
}
bool ToggleMuted(const std::string& name) {
	std::lock_guard lock(g_m);
	const std::string k = Lower(name);
	if (g_muted.erase(k) != 0) return false;
	g_muted.insert(k);
	for (auto& [a, sp]: g_speakers)
		if (Lower(sp.name) == k) sp.q.clear(), sp.playing = false;
	return true;
}
bool IsMuted(const std::string& name) {
	std::lock_guard lock(g_m);
	return g_muted.count(Lower(name)) != 0;
}
std::string MutedCsv() {
	std::lock_guard lock(g_m);
	std::string out;
	for (const auto& n: g_muted) out += (out.empty() ? "" : ",") + n;
	return out;
}
void SetMicOn(bool on) {
	if (g_mic_on.exchange(on) != on) {
		std::printf("[voz] micro: %s\n", on ? "activo (micro abierto con puerta de ruido)" : "silenciado (cerrado, no se captura nada)");
		std::fflush(stdout);
	}
	g_cv.notify_all();
}
bool MicOn() { return g_mic_on.load(std::memory_order_relaxed); }

bool IndicatorWanted() { return g_indicator.load(std::memory_order_relaxed); }
bool Active() { return g_active.load(std::memory_order_relaxed); }
std::vector<Talker> Talkers() {
	std::vector<Talker> out;
	const double        now = NowS();
	std::lock_guard     lock(g_m);
	if (now - g_my_talk < 0.3) out.push_back({std::string(), true, g_my_level});
	for (const auto& [a, sp]: g_speakers)
		if (now - sp.heard < 0.3) out.push_back({sp.name, false, sp.level});
	return out;
}
std::vector<std::string> Peers() {
	std::lock_guard          lock(g_m);
	std::vector<std::string> out;
	for (const auto& [a, n]: g_peers) out.push_back(n);
	return out;
}
bool ServerHasVoice() {
	std::lock_guard lock(g_m);
	return g_server_voice;
}
bool MicOpen() { return g_mic_open.load(); }

} // namespace Port::Voz
