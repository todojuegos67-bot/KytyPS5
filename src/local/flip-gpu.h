#pragma once
// (flip-gpu, 12-03) KYTY_FLIP_GPU=1 (APAGADO por defecto; "KYTY_FLIP_GPU_AB=1" en una ventana de KYTY_CONVAR_AB lo enciende
// solo en esa ventana): el WAIT_FLIP_DONE del juego (sceAgcDcbWaitUntilSafeForRendering) deja de BLOQUEAR el hilo de render
// cuando lo que protege ya esta ordenado en la cola de la GPU.
//
// Por que (perfil 20261203-003615-728, mapa 02b33ed03, hilo de render): CpOpWaitFlipDone -> FlipQueue::Wait ->
// CondVar::Wait 4,2 % de las muestras (~0,7 ms por fotograma) con el render parado.
// Ghidra (eboot 01.007.000): FUN_00aada00 (el ultimo pase: composicion al buffer de pantalla, UI) empieza con
// FUN_00911c60 = CRenderContext::WaitUntilSafeForRendering(dcb, handle *(0x2f0a988)+0x98, buffer *(0x2f65f58)+0x918)
// (puntero 0x26d40b0 -> MWiElSNE8j8 = sceAgcDcbWaitUntilSafeForRendering); y CRenderContext::SubmitAndFlip 0x911d60
// (llamado por 0xa18840) pone el flip del MISMO buffer (YUeqkyT7mEQ, indice +0x918) y envia la DCB. Es decir: antes de
// pintar el buffer de pantalla del fotograma N, la GPU de la consola espera a que el flip anterior de ese buffer (N-2,
// 2 buffers) haya salido. Es una espera de la GPU (el CP), no de la CPU.
//
// En el emulador el flip copia el buffer de pantalla en la GPU al preparar el flip (FlipQueue::Prepare ->
// Presenter::PrepareFrame -> Frame::CopyFrom: copyImage grabado en la misma cola grafica, con la transicion del
// buffer a TransferSrc). Todo lo que el fotograma N pinte despues en ese buffer va en la misma cola, DETRAS de esa copia,
// y la transicion de vuelta a destino de color lleva su barrera (TransferRead -> escritura): la GPU ya respeta el orden
// sin que la CPU espere. El presentador muestra su copia, nunca el buffer del juego.
//
// Con el interruptor: si TODOS los flips pendientes de ese buffer ya tienen su copia grabada (Prepare terminado:
// frame != nullptr), el flip no esta retenido por el ritmo (estado Recording = GPU aun trabajando; o Ready/Presenting
// sin tope de fps) y hay como mucho 2 flips en la cola del puerto (la misma profundidad que los 2 buffers de la
// consola: la latencia no crece), el render NO se bloquea. En cualquier otro caso (tope de fps / pacing / FG, flip aun
// sin preparar, KYTY_DISPLAYED_WAIT, mas de 2 en cola) espera como siempre. No cambia los flips, su ritmo ni el estado
// de flip que ve el juego.
//
// Medida: linea "[flip-gpu]" cada 5 s, por lado (A = apagado, B = encendido): WAIT_FLIP_DONE, con flip pendiente,
// bloqueos y ms bloqueados, saltados y "ms ahorrados" = lo que habria esperado (desde el salto hasta que el flip sale de
// la cola, medido de verdad en FlipQueue::Flip). [convar-ab] RESUMEN da el veredicto del render (ms, p99, max).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace FlipGpu {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 lo deciden las ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_FLIP_GPU");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0; // (apagado por defecto hasta medirlo)
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (ab != nullptr && std::strstr(ab, "KYTY_FLIP_GPU_AB") != nullptr) modo = 2;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[flip-gpu] KYTY_FLIP_GPU: %s (WAIT_FLIP_DONE sin bloquear el render cuando la copia del flip ya esta en "
		            "la cola de la GPU)\n",
		            modo == 1 ? "encendido" : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB" : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? Leer() : m;
}
[[nodiscard]] inline bool On() {
	const int m = Modo();
	if (m != 2) return m == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_FLIP_GPU_AB") != 0;
}

// ---- medida (bajo el mutex de FlipQueue; solo con modo != 0) ----
struct Lado {
	uint64_t llamadas = 0, pendientes = 0, bloqueos = 0, bloq_ns = 0, saltados = 0, ahorro_ns = 0, ahorro_n = 0;
	uint64_t no_preparado = 0, con_tope = 0, cola_larga = 0;
};
inline Lado g_lado[2];
// Saltos en vuelo: flip (id) que el render no espero y cuando; FlipQueue::Flip suma el tiempo hasta que sale.
struct Salto {
	uint64_t                              id = 0;
	int                                   lado = 0;
	std::chrono::steady_clock::time_point t0 {};
};
inline Salto g_saltos[8];
inline void NotaSalto(uint64_t id, int lado, std::chrono::steady_clock::time_point t0) {
	for (auto& s: g_saltos)
		if (s.id == 0 || t0 - s.t0 > std::chrono::seconds(1)) {
			s = {id, lado, t0};
			return;
		}
}
inline void NotaSalida(uint64_t id, std::chrono::steady_clock::time_point now) {
	for (auto& s: g_saltos)
		if (s.id == id) {
			g_lado[s.lado].ahorro_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now - s.t0).count());
			g_lado[s.lado].ahorro_n++;
			s.id = 0;
		}
}
inline std::chrono::steady_clock::time_point g_ultimo {};
inline void Informe(std::chrono::steady_clock::time_point now) {
	if (g_ultimo == std::chrono::steady_clock::time_point {}) g_ultimo = now;
	if (now - g_ultimo < std::chrono::seconds(5)) return;
	g_ultimo = now;
	std::printf("[flip-gpu] acumulado por lado (A = apagado, B = encendido):");
	for (int l = 0; l < 2; ++l) {
		const auto& d = g_lado[l];
		std::printf(" %s: WAIT_FLIP_DONE %llu, con flip pendiente %llu, bloqueos %llu (%.1f ms, %.3f ms por WAIT), saltados sin "
		            "bloquear %llu (ms ahorrados %.1f en %llu, %.3f ms por WAIT); siguen esperando: flip sin preparar %llu, tope de "
		            "fps/pacing %llu, mas de 2 en cola %llu;",
		            l == 0 ? "A" : "B", static_cast<unsigned long long>(d.llamadas), static_cast<unsigned long long>(d.pendientes),
		            static_cast<unsigned long long>(d.bloqueos), static_cast<double>(d.bloq_ns) / 1e6,
		            d.llamadas != 0 ? static_cast<double>(d.bloq_ns) / 1e6 / static_cast<double>(d.llamadas) : 0.0,
		            static_cast<unsigned long long>(d.saltados), static_cast<double>(d.ahorro_ns) / 1e6,
		            static_cast<unsigned long long>(d.ahorro_n),
		            d.llamadas != 0 ? static_cast<double>(d.ahorro_ns) / 1e6 / static_cast<double>(d.llamadas) : 0.0,
		            static_cast<unsigned long long>(d.no_preparado), static_cast<unsigned long long>(d.con_tope),
		            static_cast<unsigned long long>(d.cola_larga));
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace FlipGpu
