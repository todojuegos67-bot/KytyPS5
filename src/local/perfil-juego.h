#pragma once
// (perfil-juego) KYTY_PERFIL_JUEGO=1 (apagado por defecto; apagado = un bool estatico leido una vez en cada gancho): un
// muestreador de los HILOS DEL JUEGO (los pthreads del juego y el hilo que llama a sceAgcSuspendPoint), como KYTY_PERFIL
// lo es del hilo de render, para saber en que gastan la CPU y donde esperan en la ruta critica del fotograma.
//
// Por que: con 12 hilos (log 20261202-065711-495, build e76932354) "juego y resto" gasta 2.700-3.500 ms de CPU por
// segundo y el render espera al juego ~2 ms por fotograma ([cadena]: primer envio del juego ~5,8 ms despues del flip, la
// espera mas larga del render ~4,2 -> 5,1 ms); el hilo que envia solo espera ~0,25 ms/fot en mutex (cadena 2) y juego3
// mira solo ese hilo y solo fuera de CPU. Nada dice que parte de esos ~3.000 ms/s es codigo del juego, cual es del
// emulador (fallos de pagina, protecciones, asentados 0xa1f290, readbacks, HLE) y cual es nucleo de Windows.
//
// Que hace (un hilo "Kyty.PerfilJuego", cada KYTY_PERFIL_JUEGO_US, 1000 por defecto):
//   - registro: cada pthread del juego al arrancar (kernel/pthread.cpp RunThread, con su nombre) y el hilo de
//     sceAgcSuspendPoint (libs/agc.cpp), marcado "fotograma";
//   - CPU: QueryThreadCycleTime de cada hilo registrado en cada vuelta -> ms de CPU por segundo por grupo (nombre del
//     hilo sin numeros finales);
//   - muestras de CPU: de los hilos que corrieron en la vuelta, hasta KYTY_PERFIL_JUEGO_K (3) por vuelta en turno
//     rotatorio (SuspendThread + pila + ResumeThread: LocalPlatform::SampleThread), cada muestra PESADA con la CPU de su
//     hilo en la vuelta (us) x corriendo/muestreados: las tablas suman us de CPU, no cuentas;
//   - el hilo del fotograma ademas por RELOJ cada 2 vueltas (corra o espere), en dos grupos si KYTY_CADENA=1: antes del
//     primer envio del juego de este fotograma (la parte que hace esperar al render) y despues;
//   - con KYTY_CONVAR_AB solo cuentan las ventanas medidas (como KYTY_PERFIL).
// Salida cada 30 s y al salir: logs/perfil-juego-<sello>-<grupo>.txt (mismo formato que perfil-<sello>.txt: se
// simboliza con tools/perfil-simbolos.py y el .map de la build; "eboot+0x..." son direcciones del eboot 01.007.000 para
// Ghidra) y una linea [perfil-juego] por grupo: ms de CPU/s, % en codigo del juego / emulador / nucleo, las 3 funciones
// del emulador con mas tiempo (inclusivo) y la direccion del juego mas caliente.
// Coste encendido: hasta 3 suspensiones por ms repartidas entre los hilos que corren (~10-40 us cada una) y ~1/2 ms del
// hilo del fotograma; tablas ~1 MB por grupo (como mucho 10 grupos). Es diagnostico: no medir fps con el encendido.

#include <cstdint>
#include <cstdlib>

namespace PerfilJuego {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PERFIL_JUEGO");
		return v != nullptr && v[0] != '\0' && v[0] != '0';
	}();
	return on;
}

// kernel/pthread.cpp RunThread (el hilo nuevo, antes del codigo del juego) / CleanupThread (al acabar).
void RegisterSlow(const char* name) noexcept;
void UnregisterSlow() noexcept;
inline void Register(const char* name) noexcept {
	if (On()) RegisterSlow(name);
}
inline void Unregister() noexcept {
	if (On()) UnregisterSlow();
}
// libs/agc.cpp AgcSuspendPoint (cada fotograma): el hilo del fotograma (una vez por hilo).
void FrameThreadSlow() noexcept;
inline void FrameThread() noexcept {
	if (!On()) return;
	thread_local bool done = false;
	if (done) return;
	done = true;
	FrameThreadSlow();
}

} // namespace PerfilJuego
