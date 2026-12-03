#pragma once
// (veto-carga, 12-03) KYTY_VETO_CARGA=1 (APAGADO por defecto): en cada pantalla de carga (sin vista 3D 1 s o mas) se
// sueltan los vetos de "sin vigilancia" de la partida anterior: las paginas vuelven a estar como al arrancar el juego.
//
// Por que (log 20261203-062444-640, carpeta B, Boss Rush): [vigilancia] total 44-68 K protecciones/s antes del primer viaje
// y 90-120 K despues de cada vuelta, sin bajar; cpuheap 19-24 K/s -> 29-44 K/s y subiendo dentro de cada tramo. [anuncio]
// "no frame, VETADA antes" (escrituras de la CPU que el tracker rechaza porque la pagina se veto antes) 35 K/5 s antes ->
// 56-82 K/5 s tras la 1a vuelta -> 66-86 K/5 s tras la 2a, todas en cpuheap/cpubkt; y tras la vuelta aparecen escritores
// nuevos sobre paginas vetadas: eboot+0x34b9b3 (FUN_0034b7a0) 24 K -> 91 K, 0x325428 (FUN_00325410: estado en +0x10 de un
// objeto pequeno), 0x34dbc8, 0x85b2e8. Cada rechazo es un fallo de escritura + desproteger + volver a proteger.
//
// Causa (codigo): RegionManager::ClearNoWatch(block) pone el veto (m_nosplit) cuando la GPU lee una pagina sin vigilancia que
// ningun gancho cubre; el veto solo se quita al desmapear (ForgetNoWatch) o, con KYTY_RAIZ_ANNOUNCE, en paginas de frame
// (apagado en su configuracion). El monton del juego (HeapAllocator 0x2ee4880, bloque de 1 GiB = cpuheap) NO se desmapea
// al recargar: Ghidra FUN_002ed6f0 = "+cp11_loadLevel %d %d forceReload=true" (el cp11_gameLoad del Boss Rush) destruye y
// vuelve a crear los objetos del nivel en el mismo monton (Free 0x802f90 / Alloc 0x7f9cf0), con otra disposicion. Los
// vetos de las paginas donde ANTES habia datos que leia la GPU se quedan, y ahora caen sobre objetos que la CPU escribe
// cada fotograma: cada carga suma vetos viejos y nada los suelta ("algo se queda latente").
//
// Ahora: al ver una pantalla de carga se pide al hilo de la GPU (GpuResourceManager::SweepCpuWrites, antes de un envio,
// bajo el cerrojo de cada region) que borre todos los vetos (m_nosplit). Es el estado del arranque: una pagina sin veto que
// la CPU escribe queda sin vigilancia (un fallo); si una lectura de la GPU sin gancho la vuelve a usar, ClearNoWatch la
// vigila otra vez, la marca escrita por la CPU (se sube entera) y la veta de nuevo: siempre correcto, lo mismo que en la
// primera carga. Nada del juego se toca.
//
// Medida: "[veto-carga]" en cada carga (vetos soltados, ms en el hilo de la GPU, rechazos "VETADA antes"/s en los 60 s
// anteriores) y 60 s despues (rechazos/s tras la carga). Sin el interruptor no corre nada (una carga relajada).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VetoCarga {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v   = std::getenv("KYTY_VETO_CARGA");
		const bool  yes = v != nullptr && v[0] == '1';
		std::printf("[veto-carga] KYTY_VETO_CARGA=%d: %s\n", yes ? 1 : 0,
		            yes ? "ENCENDIDO: en cada pantalla de carga se sueltan los vetos de sin-vigilancia de la partida anterior"
		                : "apagado (como antes)");
		std::fflush(stdout);
		return yes;
	}();
	return on;
}

inline std::atomic<bool>     g_pedido {false};
inline std::atomic<uint32_t> g_mapa {0};   // (veto-carga2) el mapa cuya carga pidio soltar (m02_00_00_00 -> 0x02000000)
inline std::atomic<int>      g_motivo {0}; // 1 pantalla sin 3D 1 s, 2 el juego lee la lista de carga de un mapa
inline std::atomic<uint64_t> g_rechazos {0}; // escrituras rechazadas por "VETADA antes" (why 3), desde el arranque

inline uint64_t AhoraMs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// GpuResourceManager::HandleFault: una escritura rechazada por veto.
inline void NotaRechazo() {
	if (On()) g_rechazos.fetch_add(1, std::memory_order_relaxed);
}

// (veto-carga2) Cada carga de mapa del juego: libAmpr NoteSceneRead, cuando el juego lee la .arealoadlist del mapa
// (/map/mXX_XX_XX_XX/mXX_XX_XX_XX.arealoadlist) al empezar a cargarlo: la misma lectura en el Boss Rush (WarpNextStage al
// jefe, cp11_gameLoad de vuelta), la archipiedra y la muerte (WarpNextStageKick recarga el mapa). Log 20261203-071038:
// la senal de la caja negra (sin vista 3D 1 s) no llego NUNCA (fr=3d en las 378 lineas de la caja negra, tambien en las
// cargas: la niebla de la pantalla de carga del juego es una escena 3D), y no salio ninguna linea [veto-carga] de carga en
// los 3 viajes y 3 vueltas; las 6 lecturas de .arealoadlist (Scene: m04/m02/m05/m02/m01/m02) si.
inline void AlCargar(uint32_t mapa) {
	if (!On()) return;
	g_mapa.store(mapa, std::memory_order_relaxed);
	g_motivo.store(2, std::memory_order_relaxed);
	g_pedido.store(true, std::memory_order_release);
}

// Hilo de la caja negra, una vez por segundo: frame_kind 1 = vista 3D, 2 = sin 3D (carga / niebla / menu), desde hace
// frame_seconds. Una peticion por pantalla de carga.
inline void AtSecond(uint32_t frame_kind, int64_t frame_seconds) {
	if (!On()) return;
	static bool hecho = false;
	if (frame_kind != 2) {
		hecho = false;
		return;
	}
	if (hecho || frame_seconds < 1) return;
	hecho = true;
	g_motivo.store(1, std::memory_order_relaxed);
	g_pedido.store(true, std::memory_order_release);
}

// Historial de rechazos para la linea (hilo de la GPU).
struct Estado {
	uint64_t cargas = 0, carga_ms = 0, rech_carga = 0;
	double   antes_s = 0; // rechazos/s en los 60 s antes de la carga
	bool     pendiente_60 = false;
	uint64_t muestras_ms[16] {}, muestras_r[16] {};
	int      n = 0;
};
inline Estado g_e;

// Hilo de la GPU, en SweepCpuWrites: muestras cada ~5 s; true si hay que soltar los vetos ahora.
[[nodiscard]] inline bool Tomar(uint64_t now_ms) {
	auto&          e = g_e;
	const uint64_t r = g_rechazos.load(std::memory_order_relaxed);
	const int      last = (e.n + 15) % 16;
	if (e.muestras_ms[last] == 0 || now_ms - e.muestras_ms[last] >= 5000) {
		e.muestras_ms[e.n] = now_ms;
		e.muestras_r[e.n]  = r;
		e.n                = (e.n + 1) % 16;
	}
	if (e.pendiente_60 && now_ms - e.carga_ms >= 60000) {
		e.pendiente_60 = false;
		const double s = static_cast<double>(now_ms - e.carga_ms) / 1000.0;
		std::printf("[veto-carga] carga %llu +%.0f s: escrituras rechazadas por veto (VETADA antes) %.0f/s ahora, %.0f/s en los 60 s "
		            "antes de la carga\n",
		            static_cast<unsigned long long>(e.cargas), s, static_cast<double>(r - e.rech_carga) / s, e.antes_s);
		std::fflush(stdout);
	}
	return g_pedido.exchange(false, std::memory_order_acq_rel);
}

inline void Informe(uint64_t now_ms, uint64_t paginas, double ms) {
	auto&          e = g_e;
	const uint64_t r = g_rechazos.load(std::memory_order_relaxed);
	// La muestra mas antigua dentro de los ultimos ~60 s.
	uint64_t t0 = now_ms, r0 = r;
	for (int i = 0; i < 16; ++i)
		if (e.muestras_ms[i] != 0 && now_ms - e.muestras_ms[i] <= 65000 && e.muestras_ms[i] < t0) {
			t0 = e.muestras_ms[i];
			r0 = e.muestras_r[i];
		}
	e.antes_s      = now_ms > t0 ? static_cast<double>(r - r0) * 1000.0 / static_cast<double>(now_ms - t0) : 0.0;
	e.cargas++;
	e.carga_ms     = now_ms;
	e.rech_carga   = r;
	e.pendiente_60 = true;
	const uint32_t mapa = g_mapa.load(std::memory_order_relaxed);
	char           por[64];
	if (g_motivo.load(std::memory_order_relaxed) == 2)
		std::snprintf(por, sizeof(por), "el juego carga el mapa m%02x_%02x_%02x_%02x", mapa >> 24u, (mapa >> 16u) & 0xffu, (mapa >> 8u) & 0xffu, mapa & 0xffu);
	else std::snprintf(por, sizeof(por), "pantalla sin 3D");
	std::printf("[veto-carga] carga %llu (%s): vetos soltados %llu paginas (%.1f MiB) en %.2f ms en el hilo de la GPU; "
	            "escrituras rechazadas por veto %.0f/s en los 60 s antes; en 60 s otra linea con el despues\n",
	            static_cast<unsigned long long>(e.cargas), por, static_cast<unsigned long long>(paginas),
	            static_cast<double>(paginas) * 4096.0 / 1048576.0, ms, e.antes_s);
	std::fflush(stdout);
}

} // namespace VetoCarga
