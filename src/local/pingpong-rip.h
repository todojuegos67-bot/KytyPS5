#pragma once
// (pingpong-rip) Que instrucciones del juego provocan el ping-pong de proteccion: el juego escribe una pagina vigilada
// -> fallo de escritura -> se libera -> se sube -> ApplyDeferredProtection (origen subida_epoca de [prot-crece]) la
// vuelve a proteger -> el fotograma siguiente vuelve a fallar. Log 20261206: 20-29K reapply/s, VirtualProtect 85-110K/s.
// Para cubrir esas funciones con ganchos de anuncio ([write-policy]) hay que saber su RIP en el eboot.
//  - NoteWriteFault (runtimeLinker, fallo de ESCRITURA con RIP dentro del eboot): cuenta el fallo por RIP, guarda el
//    rango de direcciones (min/max) y marca la pagina con ese RIP (tabla de paginas directa, con perdidas aceptadas).
//  - NoteReapplySubida (RegionManager::ApplyDeferredProtection): cada pagina marcada que se vuelve a proteger cuenta
//    como 'ping-pong' del ultimo RIP que la hizo fallar; la marca se borra.
//  - Tick (hilo de render, por fotograma): "[pingpong-rip]" cada 5 s con el top 12, "[pingpong-rip] total" cada 60 s
//    con el top 20 acumulado.
// Encendido; KYTY_PINGPONG_RIP=0 lo apaga. Sin cerrojos: CAS en la clave del RIP y contadores relajados.
// Solo medida: no cambia ninguna proteccion.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace Loader::DemonsSoulsWriteAudit {
// Nombre del gancho instalado que cubre (o esta en la misma funcion, a menos de 0x800 antes de) eboot+rva; nullptr si
// ninguno. (demonsSoulsWriteAudit.cpp)
const char* CoveringHook(uint64_t rva) noexcept;
} // namespace Loader::DemonsSoulsWriteAudit

namespace PingpongRip {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PINGPONG_RIP");
		return v != nullptr && v[0] == '1'; // (12-07) apagada por defecto: ya cumplio; =1 la enciende
	}();
	return on;
}

inline constexpr uint64_t kEboot = 0x900000000ull, kEbootSize = 0x3000000ull; // (como memory.cpp)
inline constexpr uint32_t kRipSlots = 2048, kPageSlots = 1u << 18;            // 256K paginas: 2 MiB

struct RipSlot {
	std::atomic<uint64_t> rva {0}; // 0: libre (rva + 1 guardado)
	std::atomic<uint64_t> faults {0}, pingpong {0}, pp_bytes {0};
	std::atomic<uint64_t> min_addr {~uint64_t {0}}, max_addr {0};
};
inline RipSlot               g_rips[kRipSlots];
inline std::atomic<uint64_t> g_pages[kPageSlots]; // (pagina << 12) | (indice de RIP + 1); 0 libre
inline std::atomic<uint64_t> g_lost {0};          // RIPs que no cupieron

inline uint32_t RipIndex(uint64_t rva) noexcept {
	const uint64_t key = rva + 1;
	uint32_t       h   = static_cast<uint32_t>((rva * 0x9E3779B97F4A7C15ull) >> 53) & (kRipSlots - 1);
	for (uint32_t i = 0; i < 32; ++i, h = (h + 1) & (kRipSlots - 1)) {
		uint64_t cur = g_rips[h].rva.load(std::memory_order_relaxed);
		if (cur == key) return h;
		if (cur == 0) {
			if (g_rips[h].rva.compare_exchange_strong(cur, key, std::memory_order_relaxed) || cur == key) return h;
		}
	}
	return kRipSlots;
}

inline void NoteWriteFault(uint64_t rip, uint64_t vaddr) noexcept {
	if (!On() || rip < kEboot || rip >= kEboot + kEbootSize) return;
	const uint32_t i = RipIndex(rip - kEboot);
	if (i == kRipSlots) {
		g_lost.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	RipSlot& s = g_rips[i];
	s.faults.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = s.min_addr.load(std::memory_order_relaxed);
	while (vaddr < m && !s.min_addr.compare_exchange_weak(m, vaddr, std::memory_order_relaxed)) {}
	m = s.max_addr.load(std::memory_order_relaxed);
	while (vaddr > m && !s.max_addr.compare_exchange_weak(m, vaddr, std::memory_order_relaxed)) {}
	const uint64_t page = vaddr >> 14;
	g_pages[page & (kPageSlots - 1)].store((page << 12) | (i + 1), std::memory_order_relaxed);
}

inline void NoteReapplySubida(uint64_t vaddr, uint64_t size) noexcept {
	if (!On() || size == 0) return;
	const uint64_t first = vaddr >> 14, last = (vaddr + size - 1) >> 14;
	const uint64_t n     = std::min<uint64_t>(last - first + 1, kPageSlots);
	for (uint64_t p = first; p < first + n; ++p) {
		auto&    e = g_pages[p & (kPageSlots - 1)];
		uint64_t v = e.load(std::memory_order_relaxed);
		if (v == 0 || (v >> 12) != p) continue;
		if (!e.compare_exchange_strong(v, 0, std::memory_order_relaxed)) continue;
		const uint32_t i = static_cast<uint32_t>(v & 0xfff) - 1;
		if (i >= kRipSlots) continue;
		g_rips[i].pingpong.fetch_add(1, std::memory_order_relaxed);
		g_rips[i].pp_bytes.fetch_add(size, std::memory_order_relaxed);
	}
}

struct Row {
	uint64_t rva, faults, pp, pp_bytes, lo, hi;
};

inline void PrintTop(const char* tag, Row* rows, uint32_t n, uint32_t top, double secs, bool rates) {
	std::sort(rows, rows + n, [](const Row& a, const Row& b) { return a.pp != b.pp ? a.pp > b.pp : a.faults > b.faults; });
	uint64_t tf = 0, tp = 0;
	for (uint32_t k = 0; k < n; ++k) {
		tf += rows[k].faults;
		tp += rows[k].pp;
	}
	const double d = rates ? secs : 1.0;
	std::printf("[pingpong-rip]%s %.1f s: fallos de escritura desde el eboot %.0f%s, paginas ping-pong (re-protegidas por "
	            "subida_epoca) %.0f%s, RIPs %u, perdidos %llu; top por ping-pong:",
	            tag, secs, static_cast<double>(tf) / d, rates ? "/s" : "", static_cast<double>(tp) / d, rates ? "/s" : "", n,
	            static_cast<unsigned long long>(g_lost.load(std::memory_order_relaxed)));
	for (uint32_t k = 0; k < n && k < top; ++k) {
		const Row&  r    = rows[k];
		const char* hook = Loader::DemonsSoulsWriteAudit::CoveringHook(r.rva);
		std::printf("\n[pingpong-rip]%s   eboot+0x%llx fallos %.0f%s ping-pong %.0f%s rango 0x%llx..0x%llx (%.0f KiB) "
		            "tam.tipico reprotegido %.0f KiB gancho %s",
		            tag, static_cast<unsigned long long>(r.rva), static_cast<double>(r.faults) / d, rates ? "/s" : "",
		            static_cast<double>(r.pp) / d, rates ? "/s" : "", static_cast<unsigned long long>(r.lo),
		            static_cast<unsigned long long>(r.hi), r.hi >= r.lo ? static_cast<double>(r.hi - r.lo) / 1024.0 : 0.0,
		            r.pp == 0 ? 0.0 : static_cast<double>(r.pp_bytes) / static_cast<double>(r.pp) / 1024.0,
		            hook != nullptr ? hook : "NO");
	}
	std::printf("\n");
	std::fflush(stdout);
}

// Hilo de render, una vez por fotograma.
inline void Tick(std::chrono::steady_clock::time_point now) {
	if (!On()) return;
	static std::chrono::steady_clock::time_point start {}, start_total {}, t0 {};
	static uint64_t last_f[kRipSlots] {}, last_p[kRipSlots] {}, last_b[kRipSlots] {};
	static Row      rows[kRipSlots];
	if (start == std::chrono::steady_clock::time_point {}) {
		start = start_total = t0 = now;
		return;
	}
	if (now - start < std::chrono::seconds(5)) return;
	const double secs = std::chrono::duration<double>(now - start).count();
	uint32_t     n    = 0;
	for (uint32_t i = 0; i < kRipSlots; ++i) {
		const uint64_t key = g_rips[i].rva.load(std::memory_order_relaxed);
		if (key == 0) continue;
		const uint64_t f = g_rips[i].faults.load(std::memory_order_relaxed), p = g_rips[i].pingpong.load(std::memory_order_relaxed),
		               b = g_rips[i].pp_bytes.load(std::memory_order_relaxed);
		if (f != last_f[i] || p != last_p[i])
			rows[n++] = {key - 1, f - last_f[i], p - last_p[i], b - last_b[i], g_rips[i].min_addr.load(std::memory_order_relaxed),
			             g_rips[i].max_addr.load(std::memory_order_relaxed)};
		last_f[i] = f;
		last_p[i] = p;
		last_b[i] = b;
	}
	PrintTop("", rows, n, 12, secs, true);
	start = now;
	if (now - start_total >= std::chrono::seconds(60)) {
		n = 0;
		for (uint32_t i = 0; i < kRipSlots; ++i) {
			const uint64_t key = g_rips[i].rva.load(std::memory_order_relaxed);
			if (key == 0) continue;
			rows[n++] = {key - 1, g_rips[i].faults.load(std::memory_order_relaxed), g_rips[i].pingpong.load(std::memory_order_relaxed),
			             g_rips[i].pp_bytes.load(std::memory_order_relaxed), g_rips[i].min_addr.load(std::memory_order_relaxed),
			             g_rips[i].max_addr.load(std::memory_order_relaxed)};
		}
		PrintTop(" total", rows, n, 20, std::chrono::duration<double>(now - t0).count(), false);
		start_total = now;
	}
}

} // namespace PingpongRip
