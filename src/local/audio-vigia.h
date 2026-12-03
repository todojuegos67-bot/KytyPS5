#pragma once
// (audio-vigia) KYTY_AUDIO_VIGIA (APAGADO por defecto hasta probarlo; =1 lo enciende): que tiene parado el sonido en cada corte.
//
// Ghidra (eboot 01.007.000): el juego NO saca el audio desde un hilo propio. ncaPumpThread (0x1ddd500 lo crea,
// bucle 0x1ddbc00) solo mira la cola (sceAudioOut2ContextGetQueueLevel) y pide un grano (0x1de02c0 -> llamada en
// sistema+0x130); el grano se mezcla como TRABAJO del sistema de trabajos del juego ("NCATaskQueue::QueueJob" 0x8c3c40 ->
// FUN_00834c40 con la prioridad por defecto; "NCATaskQueue::ProcessJobArray" 0x8ce740; tabla de trabajos 0x278a020:
// 0x1ddfd70, 0x1de41f0 voces, 0x1ddffa0 grano hecho) y el grano hecho (0x1ddffa0 -> 0x1ddbe30 -> 0x1dda120) llama a
// sceAudioOut2ContextAdvance + Push desde el hilo trabajador que lo termino. Un hueco entre salidas es, por tanto, un
// grano cuyo trabajo no corrio: trabajadores ocupados o parados (lecturas, faltas de pagina, cerrojos...), no el hilo
// de la bomba.
//
// Que hace: cada hilo del juego se apunta al arrancar (kernel/pthread.cpp RunThread). Un hilo "Kyty.AudioVigia" mira cada
// 10 ms la ultima salida de un puerto principal; si pasan >= 40 ms sin salida, muestrea TODOS los hilos del juego
// (SuspendThread + pila, LocalPlatform::SampleThread) a los 40, 100, 250, 600, 1200 y 2000 ms del hueco, y al volver el
// sonido escribe UNA linea [audio-hueco] con la duracion, las lecturas de fichero del juego durante el hueco (APR:
// cuantas, MB, ms, cuantas pequenas <= 64 KiB, cuantas a la vez como mucho) y, agrupado por hilo y pila, donde estaban
// (eboot+0x... para Ghidra; ntdll/KERNELBASE con el nombre de la funcion; exe+RVA con el .map de la build).
// Coste: apuntar cada hilo una vez; el vigia duerme 10 ms; solo muestrea durante un hueco (como mucho 6 veces y 12
// informes por partida). Nada en la ruta del audio salvo un store atomico por salida.

#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace AudioVigia {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_AUDIO_VIGIA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// kernel/pthread.cpp: cada hilo del juego al arrancar (en el propio hilo) y al acabar.
void RegisterSlow(const char* name) noexcept;
void UnregisterSlow() noexcept;
inline void Register(const char* name) noexcept {
	if (On()) RegisterSlow(name);
}
inline void Unregister() noexcept {
	if (On()) UnregisterSlow();
}

// (estado, KYTY_AUDIO_VIGIA) kernel/pthread.cpp: el argumento de "ncaPumpThread" (su objeto: +0x58 el sistema de
// mezcla, Ghidra 0x1ddbc00) y como saber el hilo del SO que tiene un mutex del juego (el cerrojo global de Scream).
inline std::atomic<uint64_t> g_pump_arg {0};
inline uint64_t (*g_mutex_owner_tid)(uint64_t mutex_handle) noexcept = nullptr;

// libs/audio.cpp: cada salida de un puerto principal con dispositivo.
void NoteOutputSlow() noexcept;
inline void NoteOutput() noexcept {
	if (On()) NoteOutputSlow();
}

// libs/libAmpr.cpp ReadHostFileToGuestRaw: una lectura del juego (para contar las del hueco).
inline std::atomic<uint32_t> g_reads_in_flight {0}, g_reads_in_flight_max {0};
inline std::atomic<uint64_t> g_reads {0}, g_read_bytes {0}, g_read_us {0}, g_reads_small {0};
struct ReadScope {
	ReadScope() noexcept {
		if (!On()) return;
		const uint32_t n = g_reads_in_flight.fetch_add(1, std::memory_order_relaxed) + 1;
		uint32_t       m = g_reads_in_flight_max.load(std::memory_order_relaxed);
		while (n > m && !g_reads_in_flight_max.compare_exchange_weak(m, n, std::memory_order_relaxed)) {
		}
	}
	~ReadScope() {
		if (On()) g_reads_in_flight.fetch_sub(1, std::memory_order_relaxed);
	}
	ReadScope(const ReadScope&)            = delete;
	ReadScope& operator=(const ReadScope&) = delete;
};
inline void NoteRead(uint64_t bytes, uint64_t us) noexcept {
	if (!On()) return;
	g_reads.fetch_add(1, std::memory_order_relaxed);
	g_read_bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_read_us.fetch_add(us, std::memory_order_relaxed);
	if (bytes <= 64u * 1024u) g_reads_small.fetch_add(1, std::memory_order_relaxed);
}

} // namespace AudioVigia
