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

constexpr uint32_t kSlots     = 8192; // (buf-dinamico2: 4096 -> 8192) 32 MiB de sombras como mucho (reservadas en trozos de 1 MiB segun se usan)
constexpr uint32_t kChunk     = 256;
constexpr uint32_t kTable     = 16384; // tabla abierta pagina -> sombra (potencia de 2, >= 2 x kSlots)
constexpr uint64_t kPage      = 4096;
constexpr uint64_t kFull      = ~0ull; // 64 trozos de 64 B
constexpr uint32_t kNone      = 0xffffffffu;
constexpr uint32_t kMaxCmp    = 48;     // comparaciones por pagina y fotograma como mucho
constexpr uint64_t kBanMs     = 10000;  // una pagina devuelta no vuelve a ser dinamica en 10 s (sin vaiven)
constexpr uint64_t kBanLongMs = 60000;  // (buf-dinamico2) devuelta por cara (kMaxCmp): 60 s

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
		// (07/12) APAGADO por defecto: log 20261207-051357-886 (af3d1d5): 28 fps, 86 MB/fot subidos por sombra, 1.1 ms
		// comparando, todos los fotogramas > 25 ms. =1 lo enciende para pruebas.
		const bool  r = v != nullptr && v[0] == '1' && NativeOn();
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
    g_partial_out {0}, g_ns {0}, g_refused {0}, g_budget {0};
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

// (buf-dinamico2) Lo que se sube de [addr, addr+size) (dentro de UNA pagina dinamica). `span` son los bytes de la
// pagina desde el trozo de 64 B que contiene addr hasta el trozo que contiene el final (leidos del juego en ese momento,
// incluidos los bytes de borde que este bufer no sube): todo pasa a la sombra y esos trozos se marcan validos. Comparar
// los bytes de borde de mas es conservador (como mucho, una subida de mas); nunca deja de comparar un byte subido.
inline void Store(uint64_t addr, const uint8_t* span, uint64_t size) {
	const uint64_t page = addr & ~(kPage - 1);
	const uint64_t c0   = (addr - page) / 64, c1 = (addr - page + size + 63) / 64;
	auto&            s = S();
	std::scoped_lock g(s.mutex);
	const uint32_t   i = FindLocked(s, page);
	if (i == kNone) return;
	std::memcpy(Data(s, i) + c0 * 64, span, (c1 - c0) * 64);
	for (uint64_t c = c0; c < c1; c++) s.slots[i].mask |= uint64_t {1} << c;
	s.slots[i].stores++;
	g_store_bytes.fetch_add(size, std::memory_order_relaxed);
}

enum class Verdict { Same, Changed, GiveBack };

// (buf-dinamico2) Compara SOLO los trozos validos de la sombra (los que algun bufer subio; lo que ningun bufer cubre no
// lo tiene la GPU y no importa). Changed: sin trozos validos (nada subido aun) o difiere -> sucia, se sube. GiveBack:
// comparada mas de kMaxCmp veces en un fotograma (mas cara que su ping-pong): vuelve a la vigilancia normal con veto
// largo (kBanLongMs, sin vaiven). Pasado el tope de bytes por fotograma: Changed (subida directa, sin salir).
// `read(off, len)`: los bytes actuales de [off, off+len) de la pagina o nullptr (ilegible: cambiada). frame ~0: salida.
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
		if (++slot.cmp_n > kMaxCmp) {
			g_over.fetch_add(1, std::memory_order_relaxed);
			return Verdict::GiveBack;
		}
	}
	if (slot.mask == 0) {
		g_changed.fetch_add(1, std::memory_order_relaxed);
		return Verdict::Changed;
	}
	const uint64_t bytes = static_cast<uint64_t>(__builtin_popcountll(slot.mask)) * 64;
	if (frame != ~0ull && g_frame_bytes.fetch_add(bytes, std::memory_order_relaxed) >= BudgetBytes()) {
		g_budget.fetch_add(1, std::memory_order_relaxed);
		return Verdict::Changed;
	}
	g_cmp_bytes.fetch_add(bytes, std::memory_order_relaxed);
	const uint8_t* shadow = Data(s, i);
	for (uint64_t m = slot.mask; m != 0;) { // tramos contiguos de trozos validos
		const uint64_t c0 = static_cast<uint64_t>(__builtin_ctzll(m));
		const uint64_t r  = ~(m >> c0);
		const uint64_t n  = r == 0 ? 64 - c0 : static_cast<uint64_t>(__builtin_ctzll(r));
		const uint8_t* cur = read(c0 * 64, n * 64);
		if (cur == nullptr || std::memcmp(shadow + c0 * 64, cur, n * 64) != 0) {
			g_changed.fetch_add(1, std::memory_order_relaxed);
			return Verdict::Changed;
		}
		m = (c0 + n >= 64) ? 0 : (m & ~((uint64_t {1} << (c0 + n)) - 1));
	}
	return Verdict::Same;
}

// [buf-dinamico] cada 5 s (lo llama ProtMenos::Report, hilo GPU).
inline void Report(double secs, double frames, uint64_t avoided_pages, uint64_t vp_calls) {
	static uint64_t l_in = 0, l_out = 0, l_cmp = 0, l_chg = 0, l_st = 0, l_over = 0, l_pout = 0, l_ns = 0, l_av = 0, l_vp = 0;
	const auto      ld = [](const std::atomic<uint64_t>& a) { return a.load(std::memory_order_relaxed); };
	const uint64_t  in = ld(g_in), out = ld(g_out), cmp = ld(g_cmp_bytes), chg = ld(g_changed), st = ld(g_store_bytes),
	               over = ld(g_over), pout = ld(g_budget), ns = ld(g_ns);
	if (frames < 1.0) frames = 1.0;
	std::printf("[buf-dinamico] %.1f s: paginas dinamicas %u (%.1f MiB de sombra), comparado %.2f MB/fot, subido por "
	            "sombra %.2f MB/fot, cambiadas %.0f pag/fot, %.0f us/fot (comparar), salidas por caras (>%u comparaciones/fot) %.0f pag/fot, tope %llu MB/fot, "
	            "entradas %.0f/s, salidas %.0f/s (sobre tope de bytes, subidas sin comparar %llu), sin sitio %llu, re-protecciones evitadas %.0f pag/s, "
	            "VirtualProtect todos los hilos %.0f/s\n",
	            secs, g_count.load(std::memory_order_relaxed),
	            static_cast<double>(g_count.load(std::memory_order_relaxed)) * 4096.0 / (1024.0 * 1024.0),
	            static_cast<double>(cmp - l_cmp) / 1e6 / frames, static_cast<double>(st - l_st) / 1e6 / frames,
	            static_cast<double>(chg - l_chg) / frames, static_cast<double>(ns - l_ns) / 1000.0 / frames,
	            kMaxCmp, static_cast<double>(over - l_over) / frames, static_cast<unsigned long long>(BudgetBytes() >> 20u),
	            static_cast<double>(in - l_in) / secs, static_cast<double>(out - l_out) / secs,
	            static_cast<unsigned long long>(pout - l_pout), static_cast<unsigned long long>(ld(g_refused)),
	            static_cast<double>(avoided_pages - l_av) / secs, static_cast<double>(vp_calls - l_vp) / secs);
	std::fflush(stdout);
	l_in = in, l_out = out, l_cmp = cmp, l_chg = chg, l_st = st, l_over = over, l_pout = pout, l_ns = ns, l_av = avoided_pages,
	l_vp = vp_calls;
}

} // namespace BufDinamico
