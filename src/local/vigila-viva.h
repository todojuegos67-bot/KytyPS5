#pragma once
// (vigilancia-viva, 12-03) KYTY_VIGILA_VIVA=1 (APAGADO por defecto; DIAGNOSTICO: no cambia nada del juego ni de la
// emulacion). Para decidir con datos el arreglo de la vigilancia que crece durante el juego (subidas 13-16 -> 21-38 ->
// 39-74 MB/fotograma en Boletaria, log 20261203-075854-162; fallos en paginas vetadas 3.000 -> 146.000 cada 5 s
// quieto, log 20261203-074434-701 tras la carga 11).
//
// Lo que dice el codigo (no el log):
//  - Un bufer leido por puntero (Buffer::bda_read) no se quita nunca: RetireStaleBuffers lo pone en "kept" y le hace
//    TouchBuffer (que ademas le pone el sello de "uso real" bda_use_ms: por eso [bda-retiro] da siempre "sin uso real
//    >120 s 0 MiB" con KYTY_BDA_RETIRO=0). Al fusionarse con otro (JoinOverlap) la marca pasa al bufer nuevo entero.
//    En el log 074434 suben de 291 a 676 MiB; en el 075854 de 296 a 770 MiB.
//  - Cada preparacion BDA con una region de 4 MiB marcada sube las paginas sucias de TODOS los bufferes registrados de
//    esa region (GpuResourceManager::SynchronizeDirtyBdaRegions -> SynchronizeBuffersInRange), no solo lo que lee, y
//    a cada pieza bda_read le pasa PolicyBdaRead: vuelve a vetar todas sus paginas (ClearNoWatch con veto). Por eso
//    KYTY_VETO_CARGA las suelta y a los 10 s hay 20.700 paginas vetadas otra vez (log 074434, carga 11).
//  - Una pagina vetada que ningun uso de la GPU sube cuesta como mucho UN fallo (queda sucia y escribible): soltar el
//    veto al liberar el bloque o por edad no quita los fallos que se repiten; los que se repiten son de paginas que la
//    sincronia de region sube cada fotograma.
// Esta linea mide lo que falta para el arreglo: cuanto de lo subido viene de la sincronia de region (bufferes bda_read /
// otros) y cuanto de usos directos, cuantas paginas re-veta esa sincronia, el total de paginas vetadas y sin vigilancia,
// y la edad REAL de los bda_read (el toque del recolector deja de contar como uso con esta linea encendida).
// Coste encendido: unas sumas atomicas por subida y un recorrido de bufferes y regiones cada 5 s en el hilo de la GPU.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VigilaViva {

inline bool On() {
	static const bool on = [] {
		const char* v   = std::getenv("KYTY_VIGILA_VIVA");
		const bool  yes = v != nullptr && v[0] == '1';
		std::printf("[vigilancia-viva] KYTY_VIGILA_VIVA=%d: %s\n", yes ? 1 : 0,
		            yes ? "ENCENDIDO (diagnostico): cada 5 s paginas vetadas y sin vigilancia, bufferes bda_read y su edad "
		                  "real, MB/fotograma subidos por causa y paginas re-vetadas por la sincronia de region"
		                : "apagado (=1 lo enciende)");
		std::fflush(stdout);
		return yes;
	}();
	return on;
}

// Causa de la subida en curso en este hilo: 0 uso directo, 1 sincronia de region de un bufer bda_read, 2 sincronia de
// region de otro bufer.
enum Cause : uint32_t { Direct = 0, RegionBda = 1, RegionOther = 2, Causes = 3 };
inline thread_local uint32_t t_cause = Direct;

inline std::atomic<uint64_t> g_upload_bytes[Causes] {};
inline std::atomic<uint64_t> g_reveto_pages[Causes] {}; // paginas re-vetadas por PolicyBdaRead, por causa

struct ScopedCause {
	uint32_t old;
	explicit ScopedCause(uint32_t c) noexcept: old(t_cause) { t_cause = c; }
	~ScopedCause() { t_cause = old; }
	ScopedCause(const ScopedCause&)            = delete;
	ScopedCause& operator=(const ScopedCause&) = delete;
};

inline void NoteUpload(uint64_t bytes) noexcept {
	if (bytes != 0) g_upload_bytes[t_cause < Causes ? t_cause : Direct].fetch_add(bytes, std::memory_order_relaxed);
}
inline void NoteReveto(uint64_t pages) noexcept {
	if (pages != 0) g_reveto_pages[t_cause < Causes ? t_cause : Direct].fetch_add(pages, std::memory_order_relaxed);
}

} // namespace VigilaViva
