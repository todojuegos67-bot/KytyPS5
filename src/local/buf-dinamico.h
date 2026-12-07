#pragma once
// (buf-dinamico, 12-07) KYTY_BUF_DINAMICO (encendido por defecto; =0 lo apaga): las paginas que el juego reescribe casi
// cada fotograma pasan a modo DINAMICO: sin proteccion de escritura y, en cada uso por la GPU, se comparan con la copia
// de lo ultimo que se subio (sombra de 4 KiB por pagina); solo las que cambiaron se marcan sucias y se suben.
//
// Por que (log 20261207-043701-360, [pingpong-rip]): 40-46K fallos de escritura/s desde el eboot y 30-40K paginas/s
// re-protegidas por ApplyDeferredProtection (regionManager.h, origen subida_epoca) tras cada subida de
// BufferCache::SynchronizeBuffer (bufferCache.cpp ForEachUploadRange -> UploadCopies -> TakeDeferredProtects). Todas las
// subidas de bufer (V# de vertices/constantes, tablas por instancia, BDA) pasan por ahi. Ghidra: FUN_00ab4882 (0xab4939,
// LOD/fundido obj+0x174..0x188), FUN_00ab4c40 (0xab4c98, tabla por instancia 0x20 B), FUN_0090d620/0090d7a0 (vertices
// inmediatos), FUN_00909890 (0x910cf4, matrices 3x4 de constantes): escriben cada fotograma lo que la GPU lee.
// Ciclo por pagina y fotograma: fallo -> VirtualProtect(abrir) -> subir -> VirtualProtect(cerrar). VirtualProtect
// 100-128K/s, 530-650 ms/s en todos los hilos.
//
// Diseno (reutiliza las paginas calientes de PROT-MENOS: promocion por 2 fallos en 500 ms, consulta perezosa por envio,
// degradacion; SIN GetWriteWatch, que fracaso: 5-12 ms/frame):
//  - Sombra exacta: lo que se copia a la GPU de una pagina dinamica se copia antes a su sombra (UploadCopies, en el
//    mismo hilo, BufDinamico::Store); la GPU tiene exactamente la sombra. Sin carreras ABA (un valor A->0->A no engana).
//  - En cada envio, la primera consulta que toca una pagina dinamica limpia la compara (memcmp 4 KiB) con su sombra: si
//    difiere (o la sombra no esta completa) se marca sucia y la subida de ese mismo uso la copia. Una vez por pagina y envio.
//  - La GPU escribe la pagina -> la sombra deja de valer (Invalidate).
//  - Tope de bytes comparados por fotograma (KYTY_BUF_DINAMICO_MB, 8 MB) y de comparaciones por pagina y fotograma
//    (kMaxCmp): pasado el tope la pagina vuelve a la vigilancia normal (sucia: se sube y se re-protege, como hoy) y no
//    vuelve a entrar en 10 s. El coste queda acotado: en el peor caso, el de hoy + el tope. Tope de paginas dinamicas:
//    las sombras (kSlots x 4 KiB, reservadas por trozos de 1 MiB).
//  - Salida: 10 s sin escrituras halladas -> vuelve a la vigilancia normal (re-protegida y comparada una vez: lo escrito
//    entre medias se sube). Una pagina cuya sombra nunca se completa (bufer que solo cubre parte) se devuelve tambien.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>

namespace BufDinamico {

constexpr uint32_t kSlots     = 4096; // 16 MiB de sombras como mucho (reservadas en trozos de 1 MiB segun se usan)
constexpr uint32_t kChunk     = 256;
constexpr uint32_t kTable     = 16384; // tabla abierta pagina -> sombra (potencia de 2, >= 2 x kSlots)
constexpr uint64_t kPage      = 4096;
constexpr uint64_t kFull      = ~0ull; // 64 trozos de 64 B
constexpr uint32_t kNone      = 0xffffffffu;
constexpr uint32_t kMaxCmp    = 24;     // comparaciones por pagina y fotograma como mucho
constexpr uint64_t kBanMs     = 10000;  // una pagina devuelta no vuelve a ser dinamica en 10 s (sin vaiven)

} // namespace BufDinamico
namespace Libs::LibKernel::Memory {
bool NativeMemoryEnabled();
} // namespace Libs::LibKernel::Memory
namespace BufDinamico {
// (memoria nativa: la sombra se compara leyendo la direccion del juego, que es la del anfitrion)
[[nodiscard]] inline bool NativeOn() noexcept { return ::Libs::LibKernel::Memory::NativeMemoryEnabled(); }
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BUF_DINAMICO");
		const bool  r = !(v != nullptr && v[0] == '0') && NativeOn();
		std::printf("[buf-dinamico] KYTY_BUF_DINAMICO=%d: %s\n", r ? 1 : 0,
		            r ? "paginas reescritas cada fotograma sin proteccion; comparadas con su sombra en cada uso"
		              : "apagado (KYTY_BUF_DINAMICO=0 o sin memoria nativa; ping-pong de proteccion como antes)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
[[nodiscard]] inline uint64_t BudgetBytes() noexcept {
	static const uint64_t b = [] {
		const char* v = std::getenv("KYTY_BUF_DINAMICO_MB");
		if (v != nullptr && v[0] >= '0' && v[0] <= '9') return static_cast<uint64_t>(std::strtoull(v, nullptr, 10)) << 20u;
		return uint64_t {8} << 20u;
	}();
	return b;
}

struct Slot {
	uint64_t page    = 0;   // direccion de la pagina (0: libre)
	uint64_t mask    = 0;   // trozos de 64 B de la sombra que son lo subido
	uint32_t stores  = 0;   // subidas guardadas desde que entro
	uint32_t next    = kNone;
	uint64_t cmp_frame = 0; // fotograma de cmp_n
	uint32_t cmp_n     = 0; // comparaciones en ese fotograma
};

struct State {
	std::mutex                       mutex;
	std::unique_ptr<uint8_t[]>       chunks[kSlots / kChunk];
	Slot                             slots[kSlots];
	uint32_t                         table[kTable];
	uint32_t                         free_head = kNone;
	uint32_t                         used_top  = 0;
	uint32_t                         tombs     = 0; // lapidas en la tabla (se reconstruye con muchas)
	State() {
		for (auto& t: table) t = kNone;
	}
};
inline State& S() {
	static State s;
	return s;
}
inline std::atomic<uint32_t> g_count {0}; // paginas dinamicas ahora

// Contadores para [buf-dinamico].
inline std::atomic<uint64_t> g_in {0}, g_out {0}, g_cmp_bytes {0}, g_changed {0}, g_store_bytes {0}, g_over {0},
    g_partial_out {0}, g_ns {0}, g_refused {0};
// Presupuesto por fotograma (ProtMenos::g_frames).
inline std::atomic<uint64_t> g_frame_seen {~0ull};
inline std::atomic<uint64_t> g_frame_bytes {0};

inline uint32_t Hash(uint64_t page) noexcept { return static_cast<uint32_t>((page >> 12u) * 0x9E3779B1u) & (kTable - 1); }
inline uint8_t* Data(State& s, uint32_t i) noexcept { return s.chunks[i / kChunk].get() + static_cast<uint64_t>(i % kChunk) * kPage; }

// (mutex tomado) Indice de tabla de la pagina o kNone.
inline uint32_t FindLocked(State& s, uint64_t page) noexcept {
	for (uint32_t h = Hash(page), n = 0; n < kTable; h = (h + 1) & (kTable - 1), n++) {
		const uint32_t i = s.table[h];
		if (i == kNone) return kNone;
		if (i != kNone - 1 && s.slots[i].page == page) return i;
	}
	return kNone;
}

// Alta de una pagina (sombra vacia: la primera comparacion la da por cambiada). false: sin sitio.
inline bool Add(uint64_t page) {
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	if (FindLocked(s, page) != kNone) return true;
	uint32_t i = s.free_head;
	if (i != kNone) {
		s.free_head = s.slots[i].next;
	} else {
		if (s.used_top >= kSlots) {
			g_refused.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		i = s.used_top++;
		if (!s.chunks[i / kChunk]) s.chunks[i / kChunk].reset(new uint8_t[kChunk * kPage]); // (sin poner a cero)
	}
	s.slots[i] = Slot {page, 0, 0, kNone};
	for (uint32_t h = Hash(page);; h = (h + 1) & (kTable - 1)) {
		if (s.table[h] == kNone || s.table[h] == kNone - 1) {
			if (s.table[h] == kNone - 1) s.tombs--;
			s.table[h] = i;
			break;
		}
	}
	g_count.fetch_add(1, std::memory_order_relaxed);
	g_in.fetch_add(1, std::memory_order_relaxed);
	return true;
}
inline void Drop(uint64_t page) {
	if (g_count.load(std::memory_order_relaxed) == 0) return;
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	for (uint32_t h = Hash(page), n = 0; n < kTable; h = (h + 1) & (kTable - 1), n++) {
		const uint32_t i = s.table[h];
		if (i == kNone) return;
		if (i != kNone - 1 && s.slots[i].page == page) {
			s.table[h]       = kNone - 1; // (lapida)
			if (++s.tombs > kTable / 4) { // reconstruir sin lapidas
				for (auto& t: s.table) t = kNone;
				s.tombs = 0;
				for (uint32_t k = 0; k < s.used_top; k++) {
					if (s.slots[k].page == 0 || k == i) continue;
					for (uint32_t q = Hash(s.slots[k].page);; q = (q + 1) & (kTable - 1))
						if (s.table[q] == kNone) {
							s.table[q] = k;
							break;
						}
				}
			}
			s.slots[i]       = Slot {};
			s.slots[i].next  = s.free_head;
			s.free_head      = i;
			g_count.fetch_sub(1, std::memory_order_relaxed);
			g_out.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
}
// La GPU escribe la pagina: su sombra ya no es lo que tiene la GPU.
inline void Invalidate(uint64_t page) {
	if (g_count.load(std::memory_order_relaxed) == 0) return;
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	if (const uint32_t i = FindLocked(s, page); i != kNone) s.slots[i].mask = 0;
}
[[nodiscard]] inline bool Any() noexcept { return g_count.load(std::memory_order_relaxed) != 0; }
[[nodiscard]] inline bool Has(uint64_t page) {
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	return FindLocked(s, page) != kNone;
}

// Lo que se sube de [addr, addr+size) (dentro de UNA pagina dinamica) es `bytes`: pasa a la sombra.
inline void Store(uint64_t addr, const uint8_t* bytes, uint64_t size) {
	const uint64_t page = addr & ~(kPage - 1);
	const uint64_t off  = addr - page;
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	const uint32_t   i = FindLocked(s, page);
	if (i == kNone) return;
	std::memcpy(Data(s, i) + off, bytes, size);
	const uint64_t c0 = (off + 63) / 64, c1 = (off + size) / 64; // trozos enteros cubiertos
	for (uint64_t c = c0; c < c1; c++) s.slots[i].mask |= uint64_t {1} << c;
	s.slots[i].stores++;
	g_store_bytes.fetch_add(size, std::memory_order_relaxed);
}

enum class Verdict { Same, Changed, GiveBack };

// Compara la pagina (su contenido actual en `current`, legible) con su sombra. Changed: la sombra no vale o difiere
// (se marcara sucia y se subira); GiveBack: su sombra no se completa nunca (bufer parcial): vuelve a la vigilancia normal.
// `frame`: el fotograma (presupuesto de bytes comparados).
// `read()`: el contenido actual (4 KiB legibles) o nullptr (ilegible: cambiada). frame ~0: sin presupuesto (salida).
template <typename Read>
inline Verdict Compare(uint64_t page, Read&& read, uint64_t frame) {
	if (frame != ~0ull && g_frame_seen.load(std::memory_order_relaxed) != frame) {
		g_frame_seen.store(frame, std::memory_order_relaxed);
		g_frame_bytes.store(0, std::memory_order_relaxed);
	}
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	const uint32_t   i = FindLocked(s, page);
	if (i == kNone) return Verdict::Changed;
	auto& slot = s.slots[i];
	if (frame != ~0ull) {
		if (slot.cmp_frame != frame) slot.cmp_frame = frame, slot.cmp_n = 0;
		// Una pagina comparada mas de kMaxCmp veces en un fotograma cuesta mas que su ping-pong (fallo + 2 VirtualProtect,
		// ~12-15 us, frente a ~0.2-0.3 us por comparacion): vuelve a la vigilancia normal.
		if (++slot.cmp_n > kMaxCmp) {
			g_over.fetch_add(1, std::memory_order_relaxed);
			return Verdict::GiveBack;
		}
	}
	if (slot.mask != kFull) {
		if (slot.stores >= 3) return Verdict::GiveBack;
		g_changed.fetch_add(1, std::memory_order_relaxed);
		return Verdict::Changed;
	}
	if (frame != ~0ull && g_frame_bytes.fetch_add(kPage, std::memory_order_relaxed) >= BudgetBytes()) {
		g_over.fetch_add(1, std::memory_order_relaxed);
		return Verdict::GiveBack; // (pasado el tope: vuelve a la vigilancia normal, el conjunto se ajusta al tope)
	}
	const uint8_t* current = read();
	if (current == nullptr) return Verdict::Changed;
	g_cmp_bytes.fetch_add(kPage, std::memory_order_relaxed);
	if (std::memcmp(Data(s, i), current, kPage) == 0) return Verdict::Same;
	g_changed.fetch_add(1, std::memory_order_relaxed);
	return Verdict::Changed;
}

// [buf-dinamico] cada 5 s (lo llama ProtMenos::Report, hilo GPU).
inline void Report(double secs, double frames, uint64_t avoided_pages, uint64_t vp_calls) {
	static uint64_t l_in = 0, l_out = 0, l_cmp = 0, l_chg = 0, l_st = 0, l_over = 0, l_pout = 0, l_ns = 0, l_av = 0, l_vp = 0;
	const auto      ld = [](const std::atomic<uint64_t>& a) { return a.load(std::memory_order_relaxed); };
	const uint64_t  in = ld(g_in), out = ld(g_out), cmp = ld(g_cmp_bytes), chg = ld(g_changed), st = ld(g_store_bytes),
	               over = ld(g_over), pout = ld(g_partial_out), ns = ld(g_ns);
	if (frames < 1.0) frames = 1.0;
	std::printf("[buf-dinamico] %.1f s: paginas dinamicas %u (%.1f MiB de sombra), comparado %.2f MB/fot, subido por "
	            "sombra %.2f MB/fot, cambiadas %.0f pag/fot, %.0f us/fot (comparar), sobre tope %.0f pag/fot (tope %llu MB), "
	            "entradas %.0f/s, salidas %.0f/s (bufer parcial %llu), sin sitio %llu, re-protecciones evitadas %.0f pag/s, "
	            "VirtualProtect todos los hilos %.0f/s\n",
	            secs, g_count.load(std::memory_order_relaxed),
	            static_cast<double>(g_count.load(std::memory_order_relaxed)) * 4096.0 / (1024.0 * 1024.0),
	            static_cast<double>(cmp - l_cmp) / 1e6 / frames, static_cast<double>(st - l_st) / 1e6 / frames,
	            static_cast<double>(chg - l_chg) / frames, static_cast<double>(ns - l_ns) / 1000.0 / frames,
	            static_cast<double>(over - l_over) / frames, static_cast<unsigned long long>(BudgetBytes() >> 20u),
	            static_cast<double>(in - l_in) / secs, static_cast<double>(out - l_out) / secs,
	            static_cast<unsigned long long>(pout - l_pout), static_cast<unsigned long long>(ld(g_refused)),
	            static_cast<double>(avoided_pages - l_av) / secs, static_cast<double>(vp_calls - l_vp) / secs);
	std::fflush(stdout);
	l_in = in, l_out = out, l_cmp = cmp, l_chg = chg, l_st = st, l_over = over, l_pout = pout, l_ns = ns, l_av = avoided_pages,
	l_vp = vp_calls;
}

} // namespace BufDinamico
