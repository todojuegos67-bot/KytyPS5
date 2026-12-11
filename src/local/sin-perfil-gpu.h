#pragma once
// (sin-perfil-gpu, 12-12) KYTY_SIN_PERFIL_GPU (APAGADO por defecto; =1 encendido; "KYTY_SIN_PERFIL_GPU_AB=1" en una
// ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana, en vivo en la misma partida): el juego deja de mandar a la
// GPU las marcas de reloj de su PERFILADOR de GPU (ambitos "GBuffer", "PostProcessing", "RenderShadowCascade"...).
//
// Ghidra (eboot 01.007.000, proyecto /tmp/pj, base 0 = eboot VA):
//  - 0x999220 ScopeBegin(ambito, ctx, categoria, nombre): toma un registro de 0x50 B del anillo del perfilador
//    q[0x2f35358], pone +0 = 0 y +0x20 = 0, categoria en +0x40, nombre en +0x48, y llama a 0x99a080, que hace
//    0x1d0a920(cb, 0x28 BOTTOM_OF_PIPE_TS, 0, 0, registro+0, data_sel 3 = reloj de 64 bits, 0, 0, 0) ->
//    sceAgcCbReleaseMem (wr23dPKyWc0) = un RELEASE_MEM de 8 palabras en la DCB/ACB. 117 sitios llaman a ScopeBegin.
//  - 0x999420 ScopeEnd(ambito, ctx): `jne 0x99a0d0` -> lo mismo con registro+0x20. Tambien 0xa92640 llama a 0x99a0d0.
//  - Quien lee esos relojes: solo 0x999730 (fin de fotograma: ordena los registros con begin-1 < end dentro del
//    registro del fotograma y suma ms por categoria en q[0x2f35358]+0x110..; si el registro del fotograma tiene
//    begin 0 no suma nada; con el convar +0xc94 imprime "%-32s: %6.3f ms" = pantalla de depuracion) y 0xb2d1e0 (copia
//    esas sumas a historicos de estadisticas de GameCoreLoop con 0xb26370 = anillo de muestras). Nada de eso toca la
//    imagen: el dibujo, los destinos y las etiquetas de sincronizacion son otros paquetes (0x1d18830/0x1d18c80/
//    0x1d18e30 tambien llaman a 0x1d0a920 y NO se tocan).
//  - Sin los relojes el registro se queda con 0 (lo puso ScopeBegin) y 0x999730 lo descarta (0-1 sin signo no es <
//    end): las estadisticas de GPU del juego dicen 0 ms. En el emulador ya eran relojes de la CPU al grabar, no de la GPU.
// Parche (por firma, los 2 unicos sitios del eboot): el `call 0x1d0a920` de 0x99a0b6 y 0x99a10a va a una cueva que
// pregunta a SinPerfilGpu::Decidir y, si toca saltar, devuelve 0 sin emitir nada (el valor de vuelta no se usa: `ret`).
// En el hilo de render del emulador cada uno era un RELEASE_MEM (NativeFlushGpuWrites + escritura al final del pipe).
// No se pone si KYTY_NATIVE_RENDER o KYTY_RENDER_NATIVO estan puestos (esos siguen los ambitos por estos paquetes).
//
// Medida: linea "[sin-perfil-gpu]" cada 5 s: marcas del perfilador por fotograma vistas y quitadas, por ventana A/B.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common/abi.h"
#include "local/ab-interruptores.h"

namespace SinPerfilGpu {

// 0 apagado (por defecto), 1 encendido, 2 lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_SIN_PERFIL_GPU_AB).
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const char* v  = std::getenv("KYTY_SIN_PERFIL_GPU");
		const bool  on = v != nullptr && v[0] == '1';
		const int   m  = (ab != nullptr && std::strstr(ab, "KYTY_SIN_PERFIL_GPU_AB") != nullptr) ? 2 : on ? 1 : 0;
		std::printf("[sin-perfil-gpu] KYTY_SIN_PERFIL_GPU=%s: %s\n", v != nullptr ? v : "(sin poner, 0 por defecto)",
		            m == 2   ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_SIN_PERFIL_GPU_AB=1)"
		            : m == 1 ? "el juego no manda las marcas de reloj de su perfilador de GPU"
		                     : "apagado (el juego manda sus marcas de perfilador como siempre)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_SIN_PERFIL_GPU_AB") != 0;
}

// [ventana 0 = apagado, 1 = encendido]: marcas vistas y quitadas.
inline std::atomic<uint64_t> g_vistas[2], g_quitadas[2];

inline void Informe() noexcept {
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> ultimo {0};
	const int64_t               ahora = Clock::now().time_since_epoch().count();
	int64_t                     antes = ultimo.load(std::memory_order_relaxed);
	if (antes == 0) {
		ultimo.compare_exchange_strong(antes, ahora);
		return;
	}
	if (ahora - antes < std::chrono::duration_cast<Clock::duration>(std::chrono::seconds(5)).count() ||
	    !ultimo.compare_exchange_strong(antes, ahora))
		return;
	const double seg = std::chrono::duration<double>(Clock::duration(ahora - antes)).count();
	double       v[2], q[2];
	for (int m = 0; m < 2; ++m) {
		v[m] = static_cast<double>(g_vistas[m].exchange(0, std::memory_order_relaxed)) / seg;
		q[m] = static_cast<double>(g_quitadas[m].exchange(0, std::memory_order_relaxed)) / seg;
	}
	std::printf("[sin-perfil-gpu] %.1f s, ahora %s | A (apagado) marcas %.0f/s | B (encendido) marcas %.0f/s, quitadas %.0f/s "
	            "(RELEASE_MEM que el hilo de render ya no procesa)\n",
	            seg, On() ? "B" : "A", v[0], v[1], q[1]);
	std::fflush(stdout);
}

// Desde la cueva (en lugar de `call 0x1d0a920` en ScopeBegin/ScopeEnd): 1 = saltar (no emitir), 0 = como siempre.
// Corre en los hilos/fibras de render del juego: nada pesado (el printf solo cada 5 s, como particulas-dormidas).
inline int KYTY_SYSV_ABI Decidir() noexcept {
	const bool on = On();
	const int  w  = on ? 1 : 0;
	g_vistas[w].fetch_add(1, std::memory_order_relaxed);
	if (on) g_quitadas[w].fetch_add(1, std::memory_order_relaxed);
	Informe();
	return on ? 1 : 0;
}

} // namespace SinPerfilGpu
