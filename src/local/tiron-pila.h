#pragma once
// (tiron-pila, 12-08) KYTY_MUESTREO_TIRON=1 (apagado por defecto; apagado = un bool estatico leido una vez en cada gancho):
// muestreador de pila SOLO durante los tirones del fotograma del juego.
//
// Por que: log 20261208-092304-778, ~54 fotogramas por partida de 40-326 ms en Boletaria y [pico-causa] dice para ellos
// esperas de los hilos del juego "ninguna", pocos fallos de acceso y "cierra: CPU sin desglose": no se sabe en que esta
// la CPU. Este muestreador lo dice.
//
// Que hace:
//   - fotograma del juego = el mismo que [pico-causa]: de que un hilo SALE de sceAgcSuspendPoint (lo abre) a que un
//     hilo (el mismo u otro, rotan) ENTRA (lo cierra). Gancho en libs/agc.cpp AgcSuspendPoint.
//   - hilos muestreados: BPE JobWorkerThread*, MainThread (kernel/pthread.cpp), todo hilo que llama a
//     sceAgcSuspendPoint (el que abre / cierra) y el hilo de render (LiveControl::Start).
//   - un hilo "Kyty.TironPila" mira cada ~1 ms (temporizador de alta resolucion) si el fotograma en curso pasa de 25 ms
//     (KYTY_MUESTREO_TIRON=<N> con N > 1: N ms); si pasa, cada ~1 ms muestrea esos hilos con LocalPlatform::SampleThread
//     (SuspendThread + GetThreadContext + desenrollado con las tablas .pdata ya leidas y lecturas solo dentro de la
//     pila; el codigo del juego, sin tablas, por la cadena de RBP), como KYTY_PERFIL / KYTY_TIRON3. Nada se reserva ni se
//     bloquea con un hilo suspendido.
//   - al cerrarse ese fotograma: una linea [tiron-pila] con la duracion y, por hilo, las 5 claves mas frecuentes
//     (RIP en bloques de 64 bytes <- 3 marcos de llamada fuera de ntdll/KernelBase/kernel32), cada direccion como
//     eboot+0x... (Ghidra), kyty_emulator+0x... (el .map de esa build) o modulo.dll+0x...; y que parte de las muestras
//     del hilo estaba en el juego / el emulador / el sistema y dormida en una espera del nucleo.
//   - tope: 20 tirones con detalle por partida; despues solo cuentan. Cada 60 s una linea resumen.
// Coste: apagado, nada (un bool). Encendido: fuera de los tirones, un hilo que se despierta cada ~1 ms y lee dos
// atomicos; dentro, ~15 suspensiones de ~10-40 us por ms (solo durante el tiron). Es diagnostico, no cambia nada del juego.

#include <cstdint>
#include <cstdlib>

namespace TironPila {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MUESTREO_TIRON");
		return v != nullptr && v[0] != '\0' && v[0] != '0';
	}();
	return on;
}

// Un hilo a muestrear (tid del sistema). stack_high 0: pila desconocida (hilo del juego), SampleThread se queda dentro de
// la region comprometida que contiene rsp. Los hilos del juego se filtran por nombre (JobWorker / MainThread); "render"
// y los que llaman a sceAgcSuspendPoint siempre entran.
void RegistraSlow(const char* name, uint64_t tid, uint64_t stack_low, uint64_t stack_high) noexcept;
inline void RegistraHilo(const char* name, uint64_t tid, uint64_t stack_low = 0, uint64_t stack_high = 0) noexcept {
	if (On()) RegistraSlow(name, tid, stack_low, stack_high);
}

// libs/agc.cpp AgcSuspendPoint: entering = el hilo entra (cierra el fotograma del juego); !entering = sale (lo abre).
void SuspendSlow(bool entering) noexcept;
inline void Suspend(bool entering) noexcept {
	if (On()) SuspendSlow(entering);
}

} // namespace TironPila
