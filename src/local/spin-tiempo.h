#pragma once
// (spin-tiempo) Spins counted in _mm_pause iterations were tuned on the user's Ryzen (Zen 5). PAUSE costs ~2x more on
// Intel (Skylake and later P-cores ~140 cycles vs ~64 on Zen 3-5), so the same count spins ~2x longer there: on 4-6 core
// Intel CPUs that spinning takes CPU from the render and game threads. KYTY_SPIN_TIEMPO=1 measures one PAUSE once
// (steady_clock over 20000) and shortens the counts to last KYTY_SPIN_REF_NS (default 12 ns, Zen 5 ~64 cycles at
// ~5.2 GHz) per iteration: factor = ref / measured, clamped to [0.2, 1] (never longer than before). AMD CPUs (cpuid
// vendor): factor 1 always. Off by default (no Intel log yet): KYTY_SPIN_TIEMPO unset or 0 = counts as before.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#include <x86intrin.h>
#endif

namespace SpinTiempo {
[[nodiscard]] inline bool IsAmd() {
	unsigned r[4] {};
#ifdef _MSC_VER
	int v[4] {};
	__cpuid(v, 0);
	r[1] = static_cast<unsigned>(v[1]), r[2] = static_cast<unsigned>(v[2]), r[3] = static_cast<unsigned>(v[3]);
#else
	__get_cpuid(0, &r[0], &r[1], &r[2], &r[3]);
#endif
	char vendor[13] {};
	std::memcpy(vendor, &r[1], 4), std::memcpy(vendor + 4, &r[3], 4), std::memcpy(vendor + 8, &r[2], 4);
	return std::strcmp(vendor, "AuthenticAMD") == 0;
}
// Pure part (the bench tests it): the factor from the measured and reference ns per PAUSE.
[[nodiscard]] inline double FactorFrom(bool amd, double measured_ns, double ref_ns) {
	if (amd || measured_ns <= 0 || ref_ns <= 0) return 1.0;
	return std::clamp(ref_ns / measured_ns, 0.2, 1.0);
}
[[nodiscard]] inline double Factor() {
	static const double f = [] {
		const char* sw = std::getenv("KYTY_SPIN_TIEMPO");
		if (sw == nullptr || sw[0] != '1') return 1.0;
		const bool amd = IsAmd();
		double     ref = 12.0;
		if (const char* r = std::getenv("KYTY_SPIN_REF_NS"); r != nullptr && *r != '\0') ref = std::atof(r);
		double ns = 0;
		if (!amd) {
			const auto t0 = std::chrono::steady_clock::now();
			for (int i = 0; i < 20000; ++i) _mm_pause();
			ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / 20000.0;
		}
		const double v = FactorFrom(amd, ns, ref);
		std::printf("[spin-tiempo] %s: PAUSE %.1f ns (ref %.1f): esperas activas x%.2f\n", amd ? "AMD" : "no AMD", ns, ref, v);
		std::fflush(stdout);
		return v;
	}();
	return f;
}
// A spin count in PAUSE iterations, scaled (at least 1 when it was nonzero).
[[nodiscard]] inline uint32_t N(uint32_t count) {
	const double f = Factor();
	if (f >= 1.0 || count == 0) return count;
	return std::max<uint32_t>(1, static_cast<uint32_t>(count * f));
}
} // namespace SpinTiempo
