#pragma once
// (mascara-cull, KYTY_MASCARA_CULL: ENCENDIDO por defecto, =0 lo apaga) La mascara de bits del cull de los decales
// proyectados ("XPR_ProjectedDecalCull") llega a la memoria del juego ANTES de la etiqueta que el juego espera, como en la
// PS5 (el CP escribe la etiqueta cuando la GPU ha terminado el dispatch): la lectura en eboot+0xadac62 ya no falla.
//
// GHIDRA (eboot 01.007.000):
//   - 0xa08930 (por vista, si la lista *(vista+0x80)+0x100..0x108 no esta vacia): pone *(*(vista+0x120)+0x200) = 0 y
//     encola el trabajo "XPR_ProjectedDecalCull" (0xa04ed0 flags 2 = submitGraphics) con la funcion 0xa08830.
//   - 0xa08830: por cada grupo de la lista llama a 0xa20ce0 y al final 0x912960(dcb, *(vista+0x120)+0x200) =
//     0x1d18830(dcb, 0, 0x53, 2, etiqueta, 1) -> WRITE_DATA de un 1 de 64 bits (DcbWriteData(cb, 4, 0, etiqueta, &1, 2)).
//   - 0xa20ce0: pide al arena de fotograma 0x2f64408 (0x7f9cf0) ((n+31)>>5)*4 bytes, V# 0x909460(stride 4, flags 0x805 =
//     RW), graba el dispatch (0x1d0a900) y guarda el puntero en tabla(*(vista+0x58)) + seccion*0x2d0 + 0x160 (ranura 0x2c).
//   - 0xa26d30 (4 pasadas) -> 0xab6d00: si la lista no esta vacia espera *(*(vista+0x120)+0x200) == 1 con
//     0x8351b0(mgr, etiqueta, 1, 0, 1) (r8b=1: un trabajador AYUDA con trabajos mientras espera) y llama a 0xa20ca0 por
//     grupo -> 0xadabb0(obj, *(tabla + 0x160 + seccion*0x2d0), pasada, vista): recorre la mascara en qwords (0xadac62) y
//     llama a 0xadad90 por cada bit.
// CAUSA: el emulador escribe la etiqueta del WRITE_DATA al TRADUCIRLO, cuando la GPU aun no ha corrido el dispatch: el
// juego ve 1, lee la mascara, la pagina es de la GPU (protegida) -> fallo -> BufferCache::ReadMemory -> SendCommandSync al
// hilo de render + espera a la GPU (detras de la cola grafica si el escritor esta en el CB abierto). Cada fotograma.
// ARREGLO (nativo, sin tocar el juego): el hilo de render anota lo que escribe el shader de ese cull (aprendido del primer
// fallo en 0xadabb0: el ultimo escritor de la direccion leida). En el WRITE_DATA (1 de 64 bits) que le sigue:
//   1) descarga asincrona de esas mascaras justo detras del cull (GpuResourceManager::PrefetchGuestReads, el ayudante
//      Kyty.P7Readback copia los bytes a la memoria del juego cuando la GPU acaba; el render nunca espera);
//   2) la etiqueta se aplaza (E1: la escribe el hilo de render cuando la GPU acabo Y los bytes estan dentro; sombra para
//      los WAIT_REG_MEM del traductor; salvaguarda 50 ms = como hoy). El juego espera en 0x8351b0 ayudando con trabajos
//      en vez de quedarse bloqueado en un fallo.
// Linea "[mascara-cull]" cada 5 s.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace MascaraCull {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MASCARA_CULL");
		const bool  r = !(v != nullptr && v[0] == '0' && v[1] == '\0');
		std::printf("[mascara-cull] %s\n",
		            r ? "encendido por defecto (KYTY_MASCARA_CULL=0 lo apaga): la mascara del cull de decales (0xa20ce0) se "
		                "descarga detras del cull y su etiqueta (+0x200, 0xa08830) se escribe cuando los bytes estan; linea "
		                "[mascara-cull] cada 5 s"
		              : "apagado (KYTY_MASCARA_CULL=0): la etiqueta de la mascara se escribe al traducir, como antes");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Las tres lecturas de la mascara en 0xadabb0 (Ghidra): 0xadac62 SHRX r15,[rsi+r12*8] (primer qword con bits),
// 0xadad3d ANDN rdx,rdx,[r15+rax*8] (resto del qword), 0xadad69 BLSI rdx,[rsi+rax*8] (qwords siguientes). Las demas
// lecturas de la funcion (0xadabc4/0xadabc8/0xadabdb/0xadad0a) son del objeto, no de la mascara.
constexpr uint64_t kEboot = 0x900000000ull;
[[nodiscard]] inline bool EsLecturaMascara(uint64_t rip) noexcept {
	return rip == kEboot + 0xadac62 || rip == kEboot + 0xadad3d || rip == kEboot + 0xadad69;
}
// Hilo del juego: el fallo en curso es una lectura de la mascara (lo pone MaskFlush::FaultScope).
inline thread_local bool t_mascara = false;

// El shader de computo cuyo dispatch traduce este hilo (0 fuera de RenderExecutor::DispatchDirect).
inline thread_local uint64_t t_cs = 0;
class DispatchScope {
public:
	explicit DispatchScope(uint64_t cs) noexcept: m_prev(t_cs) { t_cs = cs; }
	~DispatchScope() { t_cs = m_prev; }
	DispatchScope(const DispatchScope&)            = delete;
	DispatchScope& operator=(const DispatchScope&) = delete;

private:
	uint64_t m_prev;
};

// ---- hilo de render solo (NoteGpuWrite sin especulacion, ReadMemory en el hilo de render, WriteData) ----
struct Escritura {
	uint64_t shader = 0, begin = 0, end = 0;
};
inline std::array<Escritura, 2048> g_anillo {};
inline uint64_t                    g_anillo_n = 0;
inline std::array<uint64_t, 8>     g_aprendidos {};
inline uint32_t                    g_aprendidos_n = 0, g_aprendidos_sig = 0;
inline std::vector<std::pair<uint64_t, uint64_t>> g_pendientes;

[[nodiscard]] inline bool Aprendido(uint64_t s) noexcept {
	for (uint32_t i = 0; i < g_aprendidos_n; ++i)
		if (g_aprendidos[i] == s) return true;
	return false;
}

// Contadores (cualquier hilo).
inline std::atomic<uint64_t> g_etiquetas {0}, g_rangos {0}, g_bytes {0}, g_inmediatas {0}, g_salvaguardas {0},
    g_escritas {0}, g_lat_ns {0}, g_lat_max_ns {0}, g_spin_ns {0}, g_fallos {0}, g_fallo_ns {0}, g_fallo_max_ns {0},
    g_aprendidos_tot {0};
inline void Max(std::atomic<uint64_t>& m, uint64_t v) noexcept {
	uint64_t cur = m.load(std::memory_order_relaxed);
	while (v > cur && !m.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {}
}
// (E2/mascara) La ultima marca cuyo PrefetchMarca ya se lanzo en el hilo de render (E1Land solo espera esa copia si ya va).
inline std::atomic<uint64_t> g_lanzada {0};
inline void Lanzada(uint64_t marca) noexcept { Max(g_lanzada, marca); }

// BufferCache::NoteGpuWrite (hilo de render, sin especulacion): un rango que escribe el dispatch en curso.
inline void NoteWrite(uint64_t vaddr, uint64_t size) noexcept {
	const uint64_t s = t_cs;
	if (s == 0 || size == 0 || !On()) return;
	auto& e = g_anillo[g_anillo_n++ % g_anillo.size()];
	e       = {s, vaddr, vaddr + size};
	if (!Aprendido(s)) return;
	try {
		if (g_pendientes.size() >= 256) g_pendientes.erase(g_pendientes.begin());
		g_pendientes.emplace_back(vaddr, size);
	} catch (...) {
	}
}

// BufferCache::ReadMemory de un fallo de lectura en 0xadabb0 (hilo de render, dentro del SendCommandSync): el shader que
// escribio por ultimo esa direccion pasa a ser "escritor de la mascara" (hasta 8; el mas viejo se sustituye).
inline void Aprender(uint64_t vaddr) noexcept {
	if (!On()) return;
	const uint64_t n = std::min<uint64_t>(g_anillo_n, g_anillo.size());
	for (uint64_t k = 0; k < n; ++k) {
		const auto& e = g_anillo[(g_anillo_n - 1 - k) % g_anillo.size()];
		if (vaddr < e.begin || vaddr >= e.end) continue;
		if (Aprendido(e.shader)) return;
		if (g_aprendidos_n < g_aprendidos.size()) g_aprendidos[g_aprendidos_n++] = e.shader;
		else g_aprendidos[g_aprendidos_sig++ % g_aprendidos.size()] = e.shader;
		g_aprendidos_tot.fetch_add(1, std::memory_order_relaxed);
		std::printf("[mascara-cull] aprendido el shader de la mascara 0x%llx (escribio 0x%llx+0x%llx, leida en 0xadabb0)\n",
		            static_cast<unsigned long long>(e.shader), static_cast<unsigned long long>(e.begin),
		            static_cast<unsigned long long>(e.end - e.begin));
		std::fflush(stdout);
		return;
	}
}

// WriteData (hilo de render): lo anotado desde la ultima etiqueta.
[[nodiscard]] inline bool TakePending(std::vector<std::pair<uint64_t, uint64_t>>& out) noexcept {
	out.clear();
	if (g_pendientes.empty()) return false;
	out.swap(g_pendientes);
	return true;
}

// ---- la linea ----
inline std::atomic<int64_t> g_ultimo {0};
inline void Informe() noexcept {
	const int64_t now  = NowNs();
	int64_t       last = g_ultimo.load(std::memory_order_relaxed);
	if (last == 0) {
		g_ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5'000'000'000ll || !g_ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	const auto t = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const uint64_t et = t(g_etiquetas), rg = t(g_rangos), by = t(g_bytes), inm = t(g_inmediatas), sv = t(g_salvaguardas),
	               es = t(g_escritas), lat = t(g_lat_ns), latm = t(g_lat_max_ns), spin = t(g_spin_ns), fa = t(g_fallos),
	               fans = t(g_fallo_ns), famx = t(g_fallo_max_ns);
	const double s = static_cast<double>(now - last) / 1e9;
	std::printf("[mascara-cull] %.1f s (%s): etiquetas de la mascara aplazadas %llu (inmediatas por no poder %llu) | mascaras "
	            "descargadas antes de la etiqueta %llu (%.1f KiB) | etiquetas escritas %llu, etiqueta->escrita media %.2f ms max "
	            "%.2f ms, escritas por la salvaguarda sin bytes %llu | FALLOS en la lectura de la mascara (0xadac62/0xadad3d/0xadad69) %llu, %.2f ms en total "
	            "(%.2f ms/s), el mayor %.2f ms | render esperando la copia %.3f ms (%.3f ms/s) | shaders aprendidos %u\n",
	            s, On() ? "encendido" : "apagado", static_cast<unsigned long long>(et), static_cast<unsigned long long>(inm),
	            static_cast<unsigned long long>(rg), static_cast<double>(by) / 1024.0, static_cast<unsigned long long>(es),
	            es != 0 ? static_cast<double>(lat) / static_cast<double>(es) / 1e6 : 0.0, static_cast<double>(latm) / 1e6,
	            static_cast<unsigned long long>(sv), static_cast<unsigned long long>(fa), static_cast<double>(fans) / 1e6,
	            s > 0 ? static_cast<double>(fans) / 1e6 / s : 0.0, static_cast<double>(famx) / 1e6,
	            static_cast<double>(spin) / 1e6, s > 0 ? static_cast<double>(spin) / 1e6 / s : 0.0,
	            static_cast<unsigned>(g_aprendidos_tot.load(std::memory_order_relaxed)));
	std::fflush(stdout);
}

// MaskFlush::FaultScope (hilo del juego): un fallo en una de las lecturas de la mascara, su tiempo entero.
inline void NotaFallo(uint64_t ns) noexcept {
	g_fallos.fetch_add(1, std::memory_order_relaxed);
	g_fallo_ns.fetch_add(ns, std::memory_order_relaxed);
	Max(g_fallo_max_ns, ns);
	Informe();
}
// E1WriteFront (hilo de render): una etiqueta de la mascara escrita; `sin_bytes` = por la salvaguarda / orden.
inline void NotaEscrita(int64_t lat_ns, bool sin_bytes) noexcept {
	g_escritas.fetch_add(1, std::memory_order_relaxed);
	if (lat_ns > 0) {
		g_lat_ns.fetch_add(static_cast<uint64_t>(lat_ns), std::memory_order_relaxed);
		Max(g_lat_max_ns, static_cast<uint64_t>(lat_ns));
	}
	if (sin_bytes) g_salvaguardas.fetch_add(1, std::memory_order_relaxed);
}

} // namespace MascaraCull
