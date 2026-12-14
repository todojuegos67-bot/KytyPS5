#pragma once
// (gpu-pm4, paso A; KYTY_GPU_PM4=1) Etiquetas escritas por la GPU. La etiqueta de datos de RELEASE_MEM / EOP / WRITE_DATA
// que hoy la CPU escribe en la memoria del juego cuando la GPU acaba (DeferLabelWrite, operacion de prioridad en la
// compleción del envio) la escribe la propia GPU con vkCmdUpdateBuffer al final de su trabajo, en la pagina del juego
// importada (VK_EXT_external_memory_host, 64 KiB alineados). El orden es el mismo: barrera completa antes (todo lo
// anterior del envio termina antes de la escritura) y barrera escritura->HOST despues (visible para la CPU coherente).
// La contabilidad (pendientes por direccion, WaitRegMem, ParRender, etiquetas del procesador) sigue igual: la operacion
// de compleción la quita sin escribir los bytes (ya estan). Solo NVIDIA (0x10de) y AMD (0x1002) con la extension; si la
// importacion falla (alineacion, paginas protegidas, tipo de memoria) esa granula queda marcada y va por el camino de
// la CPU para siempre: nada cambia. Sin la variable: identico (ni se pide la extension por esto).

#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace GpuPm4 {

[[nodiscard]] inline bool Wanted() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_GPU_PM4");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// Puesto al crear el dispositivo (vulkanWindow): la extension activada y el fabricante es NVIDIA o AMD.
inline std::atomic<bool> g_ready {false};

[[nodiscard]] inline bool On() { return Wanted() && g_ready.load(std::memory_order_relaxed); }

enum Counter : int { Gpu, CpuFallback, ImportOk, ImportFail, Refused, CounterCount };
inline std::atomic<uint64_t> g_c[CounterCount] {};
inline void Add(Counter c) { g_c[c].fetch_add(1, std::memory_order_relaxed); }

} // namespace GpuPm4

namespace Libs::Graphics {
class CommandScheduler;
class CommandBuffer;
// Graba la escritura de la etiqueta (size 4 u 8) en el bufer actual. false: no se pudo (importacion), usar la CPU.
bool GpuPm4RecordLabel(CommandScheduler& scheduler, CommandBuffer& buffer, uint64_t at, uint64_t value, uint32_t size);
// Linea [gpu-pm4] cada 5 s (hilo de render).
void GpuPm4Report();
} // namespace Libs::Graphics
