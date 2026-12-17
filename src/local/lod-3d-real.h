// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (lod-3d) KYTY_LOD_3D_REAL (encendido por defecto; =0 lo apaga): el detalle de los modelos (LOD) se elige por los pixeles
// que el port DIBUJA de verdad, no por el fotograma que el juego cree hacer.
// [Ghidra projelf_par1] FUN_00ab46f0 (LOD y fundido de cada objeto): tamano en pantalla = escala x radio / distancia, con la
// escala de FUN_00a11940 = 1 / tan(FOV/2) x r_forceViewportHeightForPixelSizeCalc (slot +0xc54 del objeto de ajustes
// q[eboot+0x26d22f0], registrado en FUN_00973c70; -1 = la altura del fotograma del juego). Con reescalado el juego hace su
// fotograma a la salida (p. ej. 1920x1080) pero el 3D se dibuja a menos (1280x720): pedia el detalle de 1080 lineas para
// 720 dibujadas. Aqui cada nivel de Distancia se escala por 3D / fotograma del juego (1080 -> 720 con 1080 de salida y
// FSR Calidad): el mismo nivel significa lo mismo en pixeles reales; sin reescalado (3D = fotograma) no cambia nada.
// Medido (logs PC 2 20261130-201652 y 202658, mismo sitio, ventanas alternas): 720 frente a 1080 = 5.913 -> ~5.150 draws/fot,
// -0,9..-1,4 ms de cpu del hilo de render, sin picos nuevos.
// Como: cada 0,5 s (hilo de render) lee el slot; el nivel pedido (R) es el primero que ve (el del lanzador), el que ponga
// cualquier otro (consola, pruebas) o el que pida el menu nativo (SetRequested: su CvApply ya no escribe este slot); escribe
// el escalado con "+r_forceViewportHeightForPixelSizeCalc N" en el hilo del juego (QueueCommand, el setter del propio juego).
// Sigue el reescalado en vivo (RenderHeightNow). -1 (Maximo, el del juego) no se toca. Ventana de KYTY_CONVAR_AB con
// KYTY_LOD_3D_REAL_AB=1: apagado en esa ventana (vuelve el nivel pedido).
#include <atomic>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "kernel/memory.h"
#include "loader/demonsSoulsRenderSize.h"
#include "loader/demonsSoulsSuperResolution.h"
#include "loader/demonsSoulsWarp.h"
#include "local/ab-interruptores.h"

namespace Lod3dReal {

constexpr uint64_t ConfigPointer = 0x900000000ull + 0x26d22f0ull; // eboot 01.007.000 [G]
constexpr uint32_t OffHeight     = 0xc54;

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_LOD_3D_REAL");
		const bool  is = !(v != nullptr && v[0] == '0');
		std::printf("[lod-3d] KYTY_LOD_3D_REAL=%d: detalle de los modelos por la altura 3D real%s\n", is ? 1 : 0,
		            is ? " (encendido por defecto)" : " (apagado)");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

inline std::atomic<int> g_menu_request {INT_MIN}; // (menu nativo: el nivel de Distancia pedido en vivo)
// Menu nativo (CvApply): el nivel pedido; este modulo lo escala y lo escribe.
inline void SetRequested(int level) { g_menu_request.store(level, std::memory_order_relaxed); }

// La altura del LOD para el nivel `level` con el 3D de ahora.
[[nodiscard]] inline int Scale(int level) {
	if (level <= 0) return level;
	namespace R          = Loader::DemonsSoulsRenderSize;
	// (reescalado-vivo 10, el usuario: "aparecen las cosas de golpe" tras APLICAR) La altura 3D del ARRANQUE, no la de
	// ahora: cambiar el reescalado en vivo no debe tocar la distancia de detalle de los modelos (popping). Al reiniciar
	// se toma la 3D nueva, como el lanzador.
	static std::atomic<uint32_t> boot_h3d {0};
	uint32_t h3d = boot_h3d.load(std::memory_order_relaxed);
	if (h3d == 0) {
		h3d = R::RenderHeightNow();
		boot_h3d.store(h3d, std::memory_order_relaxed);
	}
	uint32_t       frame = R::GameOutputHeight();
	if (frame == 0) frame = Loader::DemonsSoulsSuperResolution::Active() ? R::OutputHeight : h3d;
	if (h3d == 0 || frame == 0 || h3d >= frame) return level;
	const long v = std::lround(static_cast<double>(level) * h3d / frame);
	return static_cast<int>(v < 240 ? 240 : v);
}

// Cada flip, hilo de render (LiveControl::Flip). Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	static bool                                  dead = false;
	static int                                   req = INT_MIN, written = INT_MIN, last_target = INT_MIN;
	static std::chrono::steady_clock::time_point next {};
	static std::atomic<int>*                     ab = nullptr;
	if (dead) return;
	const auto now = std::chrono::steady_clock::now();
	if (now < next) return;
	next = now + std::chrono::milliseconds(500);
	uint64_t cfg = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&cfg, reinterpret_cast<const void*>(ConfigPointer), sizeof(cfg)) ||
	    cfg < 0x100000000ull || cfg > 0xff00000000ull)
		return; // (aun no hecho: el juego arranca)
	int32_t v = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(cfg + OffHeight), sizeof(v))) return;
	if (v < -1 || v > 8640) return; // (no es el objeto de ajustes de esta version)
	if (ab == nullptr) ab = AbInterruptores::Slot("KYTY_LOD_3D_REAL_AB");
	if (const int m = g_menu_request.exchange(INT_MIN, std::memory_order_relaxed); m != INT_MIN) req = m;
	else if (req == INT_MIN || (v != written && v != req)) req = v; // (el del lanzador, o lo puso otro)
	const bool off    = ab->load(std::memory_order_relaxed) != 0;
	const int  target = off ? req : Scale(req);
	if (target <= 0 || v == target) {
		if (target != last_target && target > 0) last_target = target;
		return;
	}
	char cmd[96];
	std::snprintf(cmd, sizeof(cmd), "+r_forceViewportHeightForPixelSizeCalc %d", target);
	if (!Loader::DemonsSoulsWarp::QueueCommand(cmd)) {
		dead = true; // (otra version del juego: nada)
		return;
	}
	written = target;
	if (target != last_target) {
		last_target = target;
		std::printf("[lod-3d] detalle de modelos: nivel %d -> %d (3D %u lineas de un fotograma de %u)%s\n", req, target,
		            Loader::DemonsSoulsRenderSize::RenderHeightNow(), Loader::DemonsSoulsRenderSize::GameOutputHeight(),
		            off ? " [APAGADO en esta ventana]" : "");
		std::fflush(stdout);
	}
}

} // namespace Lod3dReal
