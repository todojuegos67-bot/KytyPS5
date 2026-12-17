#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port, sobre el colector de texturas de DevList1454/KytyPS5.
// (vram-prop) KYTY_VRAM_PROPORCIONAL: nuestra VRAM proporcional (como un juego de PC) sobre TextureCache::RunGarbageCollector.
//  - Por encima del tope (KYTY_GC_BUDGET_CAP_MB / presupuesto de Windows), cuanto más se pasa, antes salen las texturas
//    LEJANAS (sin uso hace tiempo) y más por fotograma: su calidad baja (se vuelven a crear de los bytes del juego si
//    vuelven a verse). Las CERCANAS (usadas en los últimos NearTicks fotogramas) no se tocan nunca, tampoco cuando la GPU
//    no pudo crear una imagen (el colector del fork bajaba ahí a 30 fotogramas).
//  - Cambio de mundo (CullNativoReiniciarMundo o SceneTags): pasada la gracia, lo que el mundo anterior dejó y el nuevo no
//    usó sale poco a poco aunque no se pase del tope: la VRAM no se vuelve a llenar.
//  - Nada se borra aquí: todo va por TextureCache::DeleteImage -> RetireImage -> EraseRetired, que guarda la imagen
//    mientras una parcela del weave la tenga en vuelo (Weave::HoldsSlot) o un paquete especulado la lea.
// Política pura (sin Vulkan) para poder simularla: tests/VramPropTests.cpp.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VramProp {

inline bool Enabled() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_VRAM_PROPORCIONAL");
		const bool  en = !(v != nullptr && v[0] == '0'); // encendido por defecto; =0 lo apaga
		std::printf("[vram-prop] KYTY_VRAM_PROPORCIONAL=%d: %s\n", en ? 1 : 0,
		            en ? "encendido: sobre el tope bajan las lejanas en proporcion, las cercanas nunca; al cambiar de mundo se "
		                 "suelta lo del anterior"
		               : "apagado (colector del fork tal cual)");
		std::fflush(stdout);
		return en;
	}();
	return on;
}

constexpr uint64_t NearTicks        = 120; // usadas en los ultimos ~2 s: cercanas, intocables
constexpr uint64_t BaseDeletions    = 40;  // las del fork por fotograma
constexpr uint64_t MaxDeletions     = 160;
constexpr uint64_t WorldGraceTicks  = 600; // tras el cambio de mundo (carga y llegada)
constexpr uint64_t WorldPerFlip     = 32;

struct Plan {
	uint64_t below     = 0; // solo imagenes con ultimo uso < below
	uint64_t deletions = 0;
};

// tick: fotograma actual; fork_below: el umbral que daria el fork (0 = no colecta); used / above: uso y tope.
inline Plan Proportional(uint64_t tick, uint64_t fork_below, uint64_t used, uint64_t above) {
	Plan p;
	if (fork_below == 0 || used < above || above == 0 || tick <= NearTicks) return p;
	const uint64_t near_floor = tick - NearTicks;
	// Exceso en milesimas del tope: 0 -> umbral del fork; 25 % o mas -> justo el borde de las cercanas.
	const uint64_t excess = std::min<uint64_t>(1000, (used - above) * 1000 / above);
	const uint64_t k      = std::min<uint64_t>(1000, excess * 4);
	const uint64_t base   = std::min(fork_below, near_floor);
	p.below               = base + (near_floor - base) * k / 1000;
	p.below               = std::min(p.below, near_floor); // nunca una cercana
	p.deletions           = std::min<uint64_t>(MaxDeletions, BaseDeletions + (MaxDeletions - BaseDeletions) * k / 1000);
	return p;
}

// Ultimo uso permitido para retirar algo: estrictamente por debajo de below y nunca de los ultimos NearTicks.
inline bool MayTake(uint64_t tick, uint64_t last_use, uint64_t below) {
	return last_use < below && last_use + NearTicks < tick;
}

// Mundo: contador que sube en cada cambio (CullNativoReiniciarMundo, hilo del juego) y se lee en el hilo de la GPU.
inline std::atomic<uint32_t>& WorldCounter() {
	static std::atomic<uint32_t> c {0};
	return c;
}

struct Stats {
	uint64_t taken_far    = 0; // lejanas bajadas por presupuesto
	uint64_t taken_world  = 0; // del mundo anterior
	uint64_t near_skipped = 0; // cercanas que el fork habria cogido y se quedan
};

} // namespace VramProp
