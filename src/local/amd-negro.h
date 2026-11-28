#pragma once
// (amd-negro) Black face at the character selection on AMD only. Saturate / clamp modifier translated as NClamp
// (NaN -> 0, the guest GPU's DX10 clamp) where Frontend::TranslatorFeatureSaturateNanZero is on (default on non-NVIDIA
// GPUs; KYTY_SATURATE_NAN0=0 off, =1 on any GPU). One "[amd-negro]" line at start (vendor, driver, state) and one each
// time the count of translated saturates doubles (which shaders got it: a store made without it recompiles them).
#include <atomic>
#include <cstdint>
#include <cstdio>

inline std::atomic<uint64_t> g_amd_negro_saturates {0};

inline void AmdNegroCountSaturate() {
	const auto n = g_amd_negro_saturates.fetch_add(1, std::memory_order_relaxed) + 1;
	if ((n & (n - 1)) == 0 && n >= 64) {
		std::printf("[amd-negro] saturates NaN->0 translated: %llu\n", static_cast<unsigned long long>(n));
		std::fflush(stdout);
	}
}

inline void AmdNegroStartLog(uint32_t vendor, uint32_t device, uint32_t driver_version, const char* name,
                             const char* driver_name, const char* driver_info, bool on) {
	std::printf("[amd-negro] GPU %s vendor=0x%04x device=0x%04x driver=%s %s (0x%08x) saturate_nan0=%s "
	            "(KYTY_SATURATE_NAN0=0/1)\n",
	            name, vendor, device, driver_name, driver_info, driver_version, on ? "on" : "off");
	std::fflush(stdout);
}
