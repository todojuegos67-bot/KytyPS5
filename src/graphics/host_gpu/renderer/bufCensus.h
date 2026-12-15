#pragma once
// [buf-censo] (KYTY_BUF_CENSUS=1, apagado por defecto): censo por pagina de 64 KB de los buferes
// espejo (copia del invitado en RAM + copia en VRAM). Para cada pagina cuenta, por ventana de 5 s:
//   - escrituras de la CPU (fallos de escritura en paginas vigiladas) y bytes subidos a VRAM;
//   - lecturas de la CPU (fallos de lectura) y bytes bajados de VRAM (readbacks);
//   - escrituras de la GPU (rangos marcados como escritos por draws/dispatches/copias);
//   - bytes leidos por la GPU (tamano del rango de cada bind de lectura).
// Con eso clasifica cada bufer en MB: solo GPU (iria solo a VRAM, fuera de RAM), escrito por la CPU
// y leido poco por la GPU (iria solo a RAM del host, importada), mixto caliente y sin tocar.
// Todo con atomicos relajados; los rangos grandes (>1 MB) van a un mapa con candado aparte para no
// recorrer miles de paginas en cada bind.

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace Libs::Graphics::BufCensus {

inline constexpr uint64_t kPageShift = 16u; // 64 KB
inline constexpr uint64_t kBase      = 0x1000000000ull;
inline constexpr uint64_t kSpan      = 64ull << 30u; // 0x10'0000'0000 .. 0x20'0000'0000
inline constexpr uint64_t kPages     = kSpan >> kPageShift;
inline constexpr uint64_t kBigRange  = 1ull << 20u;

struct Page {
	std::atomic<uint32_t> cpu_w {0};      // fallos de escritura
	std::atomic<uint32_t> cpu_r {0};      // fallos de lectura
	std::atomic<uint32_t> gpu_w {0};      // marcas de escritura de la GPU
	std::atomic<uint32_t> up_kb {0};      // KB subidos CPU->VRAM
	std::atomic<uint32_t> down_kb {0};    // KB bajados VRAM->CPU
	std::atomic<uint64_t> gpu_r_b {0};    // bytes leidos por la GPU (binds pequenos)
};

struct State {
	std::unique_ptr<Page[]> pages;
	std::mutex              big_mutex;
	// clave = (vaddr << 1) | written; valor = veces x tamano
	std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>> big; // vaddr -> {size, binds}
	std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>> big_w;
	std::atomic<uint64_t>   frames {0};
	std::atomic<uint64_t>   outside {0};
};

inline bool Enabled() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BUF_CENSUS");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

inline State& Get() noexcept {
	static State* s = [] {
		auto* st  = new State;
		st->pages = std::make_unique<Page[]>(kPages);
		return st;
	}();
	return *s;
}

inline Page* PageOf(uint64_t vaddr) noexcept {
	if (vaddr < kBase || vaddr >= kBase + kSpan) {
		Get().outside.fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	return &Get().pages[(vaddr - kBase) >> kPageShift];
}

template <typename F>
inline void ForPages(uint64_t vaddr, uint64_t size, F&& fn) noexcept {
	if (size == 0) {
		return;
	}
	uint64_t a = vaddr;
	const uint64_t end = vaddr + size;
	while (a < end) {
		const uint64_t next = ((a >> kPageShift) + 1u) << kPageShift;
		const uint64_t stop = next < end ? next : end;
		if (auto* p = PageOf(a); p != nullptr) {
			fn(*p, stop - a);
		} else {
			return;
		}
		a = stop;
	}
}

inline void NoteFault(uint64_t vaddr, bool write) noexcept {
	if (!Enabled()) {
		return;
	}
	if (auto* p = PageOf(vaddr); p != nullptr) {
		(write ? p->cpu_w : p->cpu_r).fetch_add(1, std::memory_order_relaxed);
	}
}

inline void NoteUpload(uint64_t vaddr, uint64_t size) noexcept {
	if (!Enabled()) {
		return;
	}
	ForPages(vaddr, size, [](Page& p, uint64_t b) { p.up_kb.fetch_add(static_cast<uint32_t>((b + 1023u) >> 10u), std::memory_order_relaxed); });
}

inline void NoteDownload(uint64_t vaddr, uint64_t size) noexcept {
	if (!Enabled()) {
		return;
	}
	ForPages(vaddr, size, [](Page& p, uint64_t b) { p.down_kb.fetch_add(static_cast<uint32_t>((b + 1023u) >> 10u), std::memory_order_relaxed); });
}

inline void NoteBig(std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>>& map, uint64_t vaddr, uint64_t size) {
	auto& s = Get();
	std::lock_guard lock(s.big_mutex);
	auto& e = map[vaddr];
	if (size > e.first) {
		e.first = size;
	}
	e.second++;
}

inline void NoteGpuRead(uint64_t vaddr, uint64_t size) noexcept {
	if (!Enabled()) {
		return;
	}
	if (size > kBigRange) {
		NoteBig(Get().big, vaddr, size);
		return;
	}
	ForPages(vaddr, size, [](Page& p, uint64_t b) { p.gpu_r_b.fetch_add(b, std::memory_order_relaxed); });
}

inline void NoteGpuWrite(uint64_t vaddr, uint64_t size) noexcept {
	if (!Enabled()) {
		return;
	}
	if (size > kBigRange) {
		NoteBig(Get().big_w, vaddr, size);
		return;
	}
	ForPages(vaddr, size, [](Page& p, uint64_t) { p.gpu_w.fetch_add(1, std::memory_order_relaxed); });
}

inline void FrameTick() noexcept {
	if (Enabled()) {
		Get().frames.fetch_add(1, std::memory_order_relaxed);
	}
}

} // namespace Libs::Graphics::BufCensus
