#pragma once
// (censo-coh) KYTY_CENSO_COH=1 (apagado por defecto; DIAGNOSTICO, no cambia nada del juego ni del emulador). Necesita el
// mapa de memoria del juego: KYTY_MEMMAP=1 (con <=16 CPUs pocas-cpus.h lo pone a 0 si no se pide).
//
// Fase 1 de "coherencia de memoria a nativo": que memoria del juego toca la GPU, por ASIGNADOR del juego (las etiquetas
// del mapa de memoria: dcb, ctx, cpuheap, gpuheap, pool, ring y cada asignador registrado por su nombre: DefaultTagg,
// cpupage/gpupage, cpubkt/gpubkt, RTShared..., ver loader/demonsSoulsMemMap.h), cuantas paginas por fotograma entran en
// el ciclo proteccion -> fallo/anuncio -> CPU-sucia -> subida, cuanto cuesta cada clase y - lo que decide si una clase
// puede leerse EN VIVO por la GPU (memoria del juego importada, sin vigilar ni subir) - a que distancia en fotogramas
// reescribe la CPU una pagina despues de que su contenido se subiera para la GPU, y si la reescribe con esa subida aun
// en vuelo en la GPU de Vulkan (tick no completado). Las etiquetas del juego (EOP/RELEASE_MEM) se escriben AL TRADUCIR,
// no al completar la GPU: una lectura en vivo de una pagina reescrita "en vuelo" veria bytes del fotograma siguiente.
//
// Linea "[censo-coh]" cada 5 s (hilo del write audit), una por etiqueta con actividad, cifras POR FOTOGRAMA traducido:
//   escritas CPU (paginas que pasan a CPU-sucias): por fallo/invalidacion | por anuncio de gancho | otras (volatil,
//     nativo, reentrada en vigilancia...);
//   subidas: paginas, MB y ms del hilo que sube (UploadDirtyRanges; ms solo del hilo de render), llamadas;
//   reescritura tras subida: de las paginas subidas, la PRIMERA escritura de la CPU despues de la subida, por distancia
//     en fotogramas traducidos (0 = el mismo, 1, 2, >=3), y cuantas de ellas con la subida aun EN VUELO en la GPU;
//   GPU: paginas que la GPU pasa a escribir (GPU-sucias) y que devuelve a la CPU (lectura de vuelta / descarga);
//   protecciones: llamadas, paginas y ms (todos los hilos; aparte las del hilo de render);
//   epoca CPU: subidas de la epoca de su region de 4 MiB (cada una invalida las pruebas de cache de toda la region) y
//     consultas de la epoca (BufferCache::CpuModificationEpoch);
//   usos: V# resueltos por la cache de buffers (ObtainBuffer) y rangos BDA preparados (EnsureBdaReadable).
// Apagado: una carga relajada de una linea de cache propia por sitio (On()). Encendido: cuesta (bucles por pagina bajo los
// cerrojos de region): medir el render en otra ejecucion, no con el censo puesto.
#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace CensoCoh {

struct alignas(64) Flag {
	std::atomic<int> state {0}; // 0 sin leer, 1 apagado, 2 encendido
};
inline Flag g_flag;

[[nodiscard]] inline int ReadFlag() noexcept {
	const char* v  = std::getenv("KYTY_CENSO_COH");
	const int   st = (v != nullptr && v[0] == '1') ? 2 : 1;
	int         expected = 0;
	// (Sin printf aqui: la primera llamada puede venir del manejador de fallos, en la pila de una fibra del juego.)
	return g_flag.state.compare_exchange_strong(expected, st, std::memory_order_acq_rel) ? st : expected;
}
[[nodiscard]] inline bool On() noexcept {
	const int s = g_flag.state.load(std::memory_order_relaxed);
	if (s != 0) [[likely]]
		return s == 2;
	return ReadFlag() == 2;
}
// Al arrancar (emulator.cpp, tras pocas-cpus): lee el interruptor una vez fuera de cualquier ruta caliente y lo dice.
inline void Init() noexcept {
	const bool on = On();
	std::printf("[censo-coh] KYTY_CENSO_COH=%d: %s\n", on ? 1 : 0,
	            on ? "ENCENDIDO (diagnostico; con KYTY_MEMMAP=1 para las etiquetas del juego): linea [censo-coh] cada 5 s"
	               : "apagado (=1 lo enciende; coste apagado: una carga relajada por sitio)");
	std::fflush(stdout);
}

enum Ev : uint32_t {
	DirtyFault = 0, // paginas CPU-sucias por fallo de escritura / invalidacion (ChangeState)
	DirtyAnuncio,   // ... por anuncio de un gancho del juego (MarkNoWatchDirty)
	DirtyOtra,      // ... otras (volatil, nativo, reentrada en vigilancia, hot, escritura del emulador)
	Subida,         // paginas subidas (rango CPU-sucio copiado a un buffer de la GPU)
	SubidaBytes,
	SubidaNsRender, // ns de UploadDirtyRanges en el hilo de render
	SubidaLlamadas,
	Reesc0, Reesc1, Reesc2, Reesc3, // primera escritura de la CPU tras la subida, a 0/1/2/>=3 fotogramas traducidos
	EnVuelo,        // ... con el tick de la subida aun sin completar en la GPU de Vulkan
	GpuEscribe,     // paginas que pasan a GPU-sucias
	GpuDevuelve,    // paginas GPU-sucias devueltas a la CPU (lectura de vuelta / descarga)
	Prot, ProtPag, ProtNs, ProtRender, ProtNsRender,
	EpocaSube,      // subidas de la epoca CPU de una region de 4 MiB
	EpocaConsulta,  // BufferCache::CpuModificationEpoch
	UsoVs,          // ObtainBuffer
	UsoBda,         // rangos de EnsureBdaReadable
	EvCount
};

constexpr uint32_t kLabels = 49; // 0 = sin etiqueta; 1..48 = etiquetas del mapa (indice + 1)
constexpr uint64_t kLimit  = uint64_t {1} << 37u; // 128 GiB de VA del juego
constexpr uint64_t kGranShift = 16u;             // 64 KiB
constexpr size_t   kGranules  = static_cast<size_t>(kLimit >> kGranShift);

inline std::atomic<std::atomic<uint8_t>*> g_map {nullptr};
inline char                               g_names[kLabels][17] {};
inline std::atomic<uint32_t>              g_name_count {0};
inline std::atomic<uint64_t>              g_c[kLabels][EvCount] {};
inline std::atomic<uint64_t>              g_frame {0};      // fotogramas traducidos (graphicsRun.cpp, solo encendido)
inline std::atomic<uint64_t>              g_tick_known {0}; // ultimo tick completado conocido (hilo de render, al subir)

[[nodiscard]] inline uint32_t Label(uint64_t vaddr) noexcept {
	auto* map = g_map.load(std::memory_order_acquire);
	if (map == nullptr || vaddr >= kLimit) return 0;
	const uint32_t l = map[vaddr >> kGranShift].load(std::memory_order_relaxed);
	return l < kLabels ? l : 0;
}
inline void Add(uint64_t vaddr, Ev e, uint64_t n) noexcept { g_c[Label(vaddr)][e].fetch_add(n, std::memory_order_relaxed); }

// ---- Registro por pagina de la ultima subida: fotograma traducido + 1 y tick de Vulkan (trozos de 64 Ki paginas). ----
constexpr uint64_t kPages      = kLimit >> 12u;
constexpr uint64_t kChunkShift = 16u;
constexpr uint64_t kChunkMask  = (uint64_t {1} << kChunkShift) - 1u;
constexpr uint64_t kChunks     = kPages >> kChunkShift;
struct Chunk {
	std::atomic<uint32_t> frame[kChunkMask + 1u]; // 0 = sin subida pendiente de reescritura
	std::atomic<uint32_t> tick[kChunkMask + 1u];  // bits bajos del tick de la subida
};
inline std::atomic<Chunk*> g_chunks[kChunks] {};

[[nodiscard]] inline Chunk* ChunkOf(uint64_t page, bool create) noexcept {
	auto& slot = g_chunks[page >> kChunkShift];
	auto* c    = slot.load(std::memory_order_acquire);
	if (c != nullptr || !create) return c;
	auto* n = new (std::nothrow) Chunk;
	if (n == nullptr) return nullptr;
	for (uint64_t i = 0; i <= kChunkMask; ++i) {
		n->frame[i].store(0, std::memory_order_relaxed);
		n->tick[i].store(0, std::memory_order_relaxed);
	}
	Chunk* expected = nullptr;
	if (!slot.compare_exchange_strong(expected, n, std::memory_order_acq_rel)) {
		delete n;
		return expected;
	}
	return n;
}

// El hilo que sube (UploadDirtyRanges): las paginas de [addr, addr + bytes), subidas en el tick `tick`.
inline void Upload(uint64_t addr, uint64_t bytes, uint64_t tick) noexcept {
	if (bytes == 0 || addr >= kLimit) return;
	const uint64_t first = addr >> 12u, last = (addr + bytes - 1) >> 12u;
	const uint32_t f     = static_cast<uint32_t>(g_frame.load(std::memory_order_relaxed)) + 1u;
	Add(addr, Subida, last - first + 1);
	Add(addr, SubidaBytes, bytes);
	for (uint64_t p = first; p <= last && p < kPages; ++p) {
		auto* c = ChunkOf(p, true);
		if (c == nullptr) return;
		c->frame[p & kChunkMask].store(f, std::memory_order_relaxed);
		c->tick[p & kChunkMask].store(static_cast<uint32_t>(tick), std::memory_order_relaxed);
	}
}
inline void SetKnownTick(uint64_t known) noexcept { g_tick_known.store(known, std::memory_order_relaxed); }

// Paginas [first, last) de la region que empieza en `base` pasan a CPU-sucias (`kind`: DirtyFault/DirtyAnuncio/DirtyOtra).
inline void CpuDirtyRun(uint64_t base, size_t first, size_t last, Ev kind) noexcept {
	if (last <= first) return;
	const uint64_t a0 = base + (uint64_t {first} << 12u);
	if (a0 >= kLimit) return;
	const uint32_t now   = static_cast<uint32_t>(g_frame.load(std::memory_order_relaxed));
	const uint32_t known = static_cast<uint32_t>(g_tick_known.load(std::memory_order_relaxed));
	uint32_t       cur_label = Label(a0);
	uint64_t       counts[6] = {}; // dirty, r0, r1, r2, r3, en vuelo (de cur_label)
	const auto     flush = [&](uint32_t l) {
		auto* c = g_c[l];
		if (counts[0] != 0) c[kind].fetch_add(counts[0], std::memory_order_relaxed);
		for (int i = 0; i < 4; ++i)
			if (counts[1 + i] != 0) c[Reesc0 + i].fetch_add(counts[1 + i], std::memory_order_relaxed);
		if (counts[5] != 0) c[EnVuelo].fetch_add(counts[5], std::memory_order_relaxed);
		std::memset(counts, 0, sizeof(counts));
	};
	for (size_t i = first; i < last; ++i) {
		const uint64_t addr = base + (uint64_t {i} << 12u);
		if ((addr & ((uint64_t {1} << kGranShift) - 1u)) == 0 || i == first) {
			const uint32_t l = Label(addr);
			if (l != cur_label) {
				flush(cur_label);
				cur_label = l;
			}
		}
		++counts[0];
		const uint64_t p = addr >> 12u;
		auto*          c = ChunkOf(p, false);
		if (c == nullptr) continue;
		const uint32_t f = c->frame[p & kChunkMask].exchange(0, std::memory_order_relaxed);
		if (f == 0) continue;
		const uint32_t d = now - (f - 1u);
		++counts[1 + (d >= 3u ? 3u : d)];
		// Tick de la subida todavia no completado (comparacion modular de 32 bits).
		if (static_cast<int32_t>(c->tick[p & kChunkMask].load(std::memory_order_relaxed) - known) > 0) ++counts[5];
	}
	flush(cur_label);
	g_c[Label(a0)][EpocaSube].fetch_add(1, std::memory_order_relaxed);
}
template <typename Bits>
inline void CpuDirtyBits(uint64_t base, const Bits& bits, Ev kind) noexcept {
	for (const auto [first, last]: bits) CpuDirtyRun(base, first, last, kind);
}
inline void GpuRun(uint64_t base, size_t first, size_t last, Ev e) noexcept {
	if (last <= first) return;
	const uint64_t a0 = base + (uint64_t {first} << 12u);
	if (a0 >= kLimit) return;
	Add(a0, e, last - first);
}
template <typename Bits>
inline void GpuBits(uint64_t base, const Bits& bits, Ev e) noexcept {
	for (const auto [first, last]: bits) GpuRun(base, first, last, e);
}

// Cualquier hilo, al cambiar una proteccion (memoryAddressSpace.inc).
inline void NoteProtect(uint64_t vaddr, uint64_t size, uint64_t ns, bool render) noexcept {
	auto* c = g_c[Label(vaddr)];
	c[Prot].fetch_add(1, std::memory_order_relaxed);
	c[ProtPag].fetch_add((size + 0xfffu) >> 12u, std::memory_order_relaxed);
	c[ProtNs].fetch_add(ns, std::memory_order_relaxed);
	if (render) {
		c[ProtRender].fetch_add(1, std::memory_order_relaxed);
		c[ProtNsRender].fetch_add(ns, std::memory_order_relaxed);
	}
}

// Medidor de ns (solo encendido).
struct Timer {
	uint64_t                              vaddr = 0;
	bool                                  on    = false;
	std::chrono::steady_clock::time_point t0 {};
	explicit Timer(uint64_t addr, bool render) noexcept: vaddr(addr), on(render && On()) {
		if (on) t0 = std::chrono::steady_clock::now();
	}
	~Timer() {
		if (!on) return;
		const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
		auto*      c  = g_c[Label(vaddr)];
		c[SubidaNsRender].fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
	}
};

// ---- Mapa de etiquetas (hilo del write audit, cada 5 s). `all_ranges` = DemonsSoulsMemMap::AllRanges. -----------------
template <typename F>
void Refresh(F all_ranges) noexcept {
	if (!On()) return;
	static uint64_t begins[32768], ends[32768];
	static char     names[48][17];
	size_t          nn = 0;
	const size_t    n  = all_ranges(begins, ends, 32768, names, 48, &nn);
	if (n == SIZE_MAX) return;
	// Dos mapas alternos (nunca liberados): el que se publica no se toca mientras otro hilo lo lee.
	static std::atomic<uint8_t>* maps[2] = {nullptr, nullptr};
	static int                   next    = 0;
	auto*&                       map     = maps[next];
	if (map == nullptr) {
		map = new (std::nothrow) std::atomic<uint8_t>[kGranules];
		if (map == nullptr) return;
	}
	for (size_t i = 0; i < kGranules; ++i) map[i].store(0, std::memory_order_relaxed);
	next ^= 1;
	// Nombres: los mismos indices que el mapa (+1). (Un cambio de indices entre dos refrescos cuenta unos us en otra.)
	for (size_t i = 0; i < nn && i + 1 < kLabels; ++i) std::memcpy(g_names[i + 1], names[i], 17);
	g_name_count.store(static_cast<uint32_t>(nn), std::memory_order_relaxed);
	// Los rangos mas grandes primero; un granulo de 64 KiB compartido se queda con la etiqueta del rango mas pequeno
	// (pasada en orden de tamano decreciente: simple, n <= 32768 y cada 5 s).
	const auto size_of = [&](uint32_t i) { return ends[i] - (begins[i] & ((uint64_t {1} << 56u) - 1)); };
	// insercion por cubos de potencia de dos (orden aproximado, suficiente para "el mas pequeno gana")
	static uint32_t bucket_of[32768];
	size_t          w = 0;
	for (int b = 63; b >= 0; --b)
		for (size_t i = 0; i < n; ++i) {
			const uint64_t s  = size_of(static_cast<uint32_t>(i));
			const int      hb = s == 0 ? 0 : static_cast<int>(std::bit_width(s)) - 1;
			if (hb == b) bucket_of[w++] = static_cast<uint32_t>(i);
		}
	for (size_t k = 0; k < w; ++k) {
		const uint32_t i     = bucket_of[k];
		const uint64_t label = (begins[i] >> 56u) + 1u;
		const uint64_t b     = begins[i] & ((uint64_t {1} << 56u) - 1);
		const uint64_t e     = ends[i];
		if (e <= b || b >= kLimit || label >= kLabels) continue;
		const uint64_t last = ((e < kLimit ? e : kLimit) - 1) >> kGranShift;
		for (uint64_t g = b >> kGranShift; g <= last; ++g) map[g].store(static_cast<uint8_t>(label), std::memory_order_relaxed);
	}
	g_map.store(map, std::memory_order_release);
}

// ---- Linea [censo-coh] (hilo del write audit, cada 5 s). ----------------------------------------------------------------
inline void Report(double secs) noexcept {
	if (!On() || secs <= 0.0) return;
	static uint64_t prev[kLabels][EvCount] {};
	static uint64_t prev_frame = 0;
	const uint64_t  fr         = g_frame.load(std::memory_order_relaxed);
	const double    frames     = static_cast<double>(fr - prev_frame);
	prev_frame                 = fr;
	if (frames <= 0.0) return;
	const double pf = 1.0 / frames;
	double       tot[EvCount] {};
	uint64_t     d[kLabels][EvCount];
	for (uint32_t l = 0; l < kLabels; ++l)
		for (uint32_t e = 0; e < EvCount; ++e) {
			const uint64_t v = g_c[l][e].load(std::memory_order_relaxed);
			d[l][e]          = v - prev[l][e];
			prev[l][e]       = v;
			tot[e] += static_cast<double>(d[l][e]);
		}
	std::printf("[censo-coh] %.1f s, %.0f fotogramas (%.1f fps); mapa del juego %s; POR FOTOGRAMA, total: CPU-sucias %.1f pag "
	            "(fallo %.1f, anuncio %.1f, otras %.1f), subidas %.1f pag %.2f MB %.3f ms render, reescritas tras subida "
	            "0/1/2/>=3 fot %.1f/%.1f/%.1f/%.1f (en vuelo %.1f), GPU escribe %.1f devuelve %.1f pag, protecciones %.1f "
	            "(%.1f pag, %.3f ms; render %.1f, %.3f ms), epoca sube %.1f consultas %.1f, usos V# %.1f BDA %.1f\n",
	            secs, frames, frames / secs, g_map.load(std::memory_order_relaxed) != nullptr ? "si" : "NO (KYTY_MEMMAP=1)",
	            (tot[DirtyFault] + tot[DirtyAnuncio] + tot[DirtyOtra]) * pf, tot[DirtyFault] * pf, tot[DirtyAnuncio] * pf,
	            tot[DirtyOtra] * pf, tot[Subida] * pf, tot[SubidaBytes] * pf / 1e6, tot[SubidaNsRender] * pf / 1e6,
	            tot[Reesc0] * pf, tot[Reesc1] * pf, tot[Reesc2] * pf, tot[Reesc3] * pf, tot[EnVuelo] * pf, tot[GpuEscribe] * pf,
	            tot[GpuDevuelve] * pf, tot[Prot] * pf, tot[ProtPag] * pf, tot[ProtNs] * pf / 1e6, tot[ProtRender] * pf,
	            tot[ProtNsRender] * pf / 1e6, tot[EpocaSube] * pf, tot[EpocaConsulta] * pf, tot[UsoVs] * pf, tot[UsoBda] * pf);
	for (uint32_t l = 0; l < kLabels; ++l) {
		uint64_t any = 0;
		for (uint32_t e = 0; e < EvCount; ++e) any |= d[l][e];
		if (any == 0) continue;
		const auto  v    = [&](Ev e) { return static_cast<double>(d[l][e]) * pf; };
		const char* name = l == 0 ? "sin-etiqueta" : g_names[l];
		std::printf("[censo-coh]   %-16s CPU-sucias %.1f (fallo %.1f anuncio %.1f otras %.1f) | subidas %.1f pag %.3f MB %.3f ms "
		            "render (%.1f llamadas) | reescritas 0/1/2/>=3 fot %.1f/%.1f/%.1f/%.1f en vuelo %.1f | GPU escribe %.1f "
		            "devuelve %.1f | prot %.1f (%.1f pag) %.3f ms, render %.1f %.3f ms | epoca sube %.1f consultas %.1f | V# %.1f "
		            "BDA %.1f\n",
		            name, v(DirtyFault) + v(DirtyAnuncio) + v(DirtyOtra), v(DirtyFault), v(DirtyAnuncio), v(DirtyOtra), v(Subida),
		            v(SubidaBytes) / 1e6, v(SubidaNsRender) / 1e6, v(SubidaLlamadas), v(Reesc0), v(Reesc1), v(Reesc2), v(Reesc3),
		            v(EnVuelo), v(GpuEscribe), v(GpuDevuelve), v(Prot), v(ProtPag), v(ProtNs) / 1e6, v(ProtRender),
		            v(ProtNsRender) / 1e6, v(EpocaSube), v(EpocaConsulta), v(UsoVs), v(UsoBda));
	}
	std::fflush(stdout);
}

} // namespace CensoCoh
