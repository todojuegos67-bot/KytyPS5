// Traído de todojuegos67-bot/kytyps5 (GPL-2) (rama kyty-base-multihilo: ram-guard.h, ram-monton.h, soft-release.h),
// adaptado al weave del fork.
#ifndef EMULATOR_SRC_LOCAL_MEM_NATIVA_H_
#define EMULATOR_SRC_LOCAL_MEM_NATIVA_H_
// Memoria nativa: que el emulador no se cierre por falta de memoria y use menos RAM, SIN tocar la memoria del juego.
//
// Weave: el lector (Scout), los workers y el hilo de la GPU leen la memoria del juego por la vista de respaldo
// (TryGetBackingPointer / TryWriteCpuBacking / BackingPieces), con punteros que guardan mientras el reloj de liberados y
// EBR no los dan por libres. Por eso aquí NADA libera, descompromete, resetea, descarta, recompromete ni reproyecta una
// página de la memoria del juego ni de su vista de respaldo: así no hay nada que anunciar con NoteFreed/FreedClock y la
// vista sigue siendo coherente por construcción. Lo que se trae solo actúa sobre memoria del propio emulador que no
// contiene datos vivos:
//  - vigía de presión (ram-guard): cada segundo la RAM disponible, la holgura de compromiso (límite - cargo) y la señal
//    de memoria baja de Windows. Bajo: MemGuard::OnPressure (los liberadores registrados + HeapCompact, sin esperar).
//    Crítico: MemGuard::ReleaseNow (lo mismo, esperando) y el montón optimizado. Se adelanta al fallo de una reserva
//    (que MemGuard ya reintenta) para que no se llegue al cierre por falta de memoria.
//  - montón (ram-monton, KYTY_RAM_MONTON=1): HeapSetInformation(HeapOptimizeResources) en todos los montones del
//    proceso (sus bloques libres descomprometidos: nada al archivo de paginación, nada leído de vuelta) y mimalloc
//    recogido, como mucho cada KYTY_RAM_MONTON_S (60 por defecto, mínimo 30), y siempre en presión crítica.
//  - auditoría de coherencia (solo lectura): granulos que el comprometedor de la memoria nativa (native-memory.h) da por
//    comprometidos deben seguir comprometidos (VirtualQuery); uno que no lo esté rompería los punteros del weave y sale
//    como "AVISO incoherencia" en la línea [mem-nativa].
// Línea "[mem-nativa]" cada 30 s y en cada pase: nivel, RAM disponible, holgura de compromiso, privado del proceso, RAM
// liberada (total y del pase), memoria del juego comprometida, fallos de compromiso y avisos de incoherencia.
//
// (17/12) Las 3 partidas con el vigía encendido desde main se quedaron en negro sin ningún flip (el vigía tampoco volvió
// a escribir tras "encendida"): ahora no hace nada hasta que el juego lleva GateFlips flips; sin prioridad de memoria
// baja, sin K32GetPerformanceInfo (el compromiso sale de GlobalMemoryStatusEx), sin ReleaseNow (que espera): solo
// OnPressure (no espera), y la auditoría (VirtualQuery, solo lectura, solo granulos ya comprometidos) a 64 por segundo.
// KYTY_MEM_NATIVA=1 lo enciende (el port lo pone por defecto en ds-settings.cpp: Start() lee la variable una vez al arrancar y vuelve; ningún
// camino caliente la consulta). KYTY_RAM_MONTON=1 añade el montón periódico. Umbrales: KYTY_RAM_LOW_AVAIL_MB (1/16 de
// la RAM, mínimo 1024), KYTY_RAM_LOW_COMMIT_MB (2048); crítico, la mitad de cualquiera.
#include "native-memory.h"

#include <cstdint>

namespace MemNativa {

enum Level : int { None = 0, Low = 1, Critical = 2 };

struct Sample {
	uint64_t ram_total    = 0;
	uint64_t ram_avail    = 0;
	uint64_t commit_limit = 0;
	uint64_t commit_total = 0;
	bool     os_low       = false; // Windows' low-memory signal
};
struct Thresholds {
	uint64_t low_avail    = 0;
	uint64_t low_headroom = 0;
};

inline Thresholds DefaultThresholds(uint64_t ram_total, uint64_t avail_mb_env, uint64_t commit_mb_env) {
	Thresholds t;
	const uint64_t mib = uint64_t {1} << 20u;
	const uint64_t sixteenth = ram_total / 16;
	t.low_avail    = avail_mb_env != 0 ? avail_mb_env * mib : (sixteenth > 1024 * mib ? sixteenth : 1024 * mib);
	t.low_headroom = (commit_mb_env != 0 ? commit_mb_env : 2048) * mib;
	return t;
}

inline uint64_t Headroom(const Sample& s) { return s.commit_limit > s.commit_total ? s.commit_limit - s.commit_total : 0; }

// Unknown figures (a zero total or limit) count as no pressure from them.
inline int Classify(const Sample& s, const Thresholds& t) {
	const bool ram_known    = s.ram_total != 0;
	const bool commit_known = s.commit_limit != 0;
	const uint64_t head     = Headroom(s);
	if ((ram_known && s.ram_avail < t.low_avail / 2) || (commit_known && head < t.low_headroom / 2)) return Critical;
	if ((ram_known && s.ram_avail < t.low_avail) || (commit_known && head < t.low_headroom) || s.os_low) return Low;
	return None;
}

struct AuditResult {
	uint64_t checked    = 0; // granules the committer had committed, looked at
	uint64_t incoherent = 0; // of them, not committed in the OS
	uint64_t first_bad  = 0; // offset of the first incoherent granule (valid when incoherent != 0)
	uint64_t next       = 0; // granule to start the next audit at
};

// Looks at granules [start, start + count) of `c` (wrapping), each one whose bit is set: `committed(address)` must say
// the OS has it committed. Read only; safe while other threads commit (a bit is set only after its commit succeeded).
template <typename Query>
AuditResult Audit(const NativeMemory::Committer& c, uint64_t start, uint64_t count, Query&& committed) {
	AuditResult r;
	const uint64_t granules = (c.Size() + NativeMemory::Committer::Granule - 1) / NativeMemory::Committer::Granule;
	if (!c.Active() || granules == 0) return r;
	if (count > granules) count = granules;
	uint64_t g = start % granules;
	for (uint64_t i = 0; i < count; i++, g = (g + 1 == granules ? 0 : g + 1)) {
		if (!c.IsSet(g)) continue;
		r.checked++;
		if (!committed(c.Base() + g * NativeMemory::Committer::Granule)) {
			if (r.incoherent++ == 0) r.first_bad = g * NativeMemory::Committer::Granule;
		}
	}
	r.next = g;
	return r;
}

// (fork-weave-vigia, 17/12) The watcher does nothing until the game is playing: its first pass only once the game made
// GateFlips of its own flips (about 10 s of play past the title) and GateMinSeconds passed; with no flip counter, after
// GateNoProbeSeconds. Before that it only sleeps (no query of any kind): it cannot be in the way of the start-up.
constexpr uint64_t GateFlips          = 600;
constexpr uint64_t GateMinSeconds     = 30;
constexpr uint64_t GateNoProbeSeconds = 180;
inline bool Ready(bool has_probe, uint64_t flips, uint64_t seconds) {
	if (!has_probe) return seconds >= GateNoProbeSeconds;
	return seconds >= GateMinSeconds && flips >= GateFlips;
}

// main, after MemGuard::Start(): the watcher thread when KYTY_MEM_NATIVA=1 (true); nothing otherwise (false).
// `game_flips`: the game's own flips so far (FrameGen::GuestFlips), read once a second while it waits.
bool Start(uint64_t (*game_flips)() = nullptr);
// mimalloc's collection (main.cpp sets it when mimalloc is the heap); run with the heap optimization.
void SetHeapCollector(void (*collect)());

} // namespace MemNativa

#endif // EMULATOR_SRC_LOCAL_MEM_NATIVA_H_
