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
//   - registro: cada pthread del juego al arrancar (kernel/pthread.cpp RunThread, con su nombre) y los hilos de
//     sceAgcSuspendPoint (libs/agc.cpp) y del envio grafico (GuestGpu::Submit) si no lo estaban;
//   - (perfil-juego2) el HILO DEL FOTOGRAMA es, en cada fotograma, el que hace el PRIMER envio grafico tras el flip del
//     render (GuestGpu::Submit -> OnSubmit; OnFlip desde LiveControl::Flip); los trabajadores del juego (fibras) cambian
//     de hilo, asi que ya no queda marcado para siempre: el grupo "fotograma-cpu" suma solo la CPU de ese hilo mientras lo
//     es (hasta su primer envio, el del fotograma anterior);
//   - CPU: QueryThreadCycleTime de cada hilo registrado en cada vuelta -> ms de CPU por segundo por grupo (nombre del
//     hilo sin numeros finales);
//   - muestras de CPU: de los hilos que corrieron en la vuelta, hasta KYTY_PERFIL_JUEGO_K (3) por vuelta en turno
//     rotatorio (SuspendThread + pila + ResumeThread: LocalPlatform::SampleThread), cada muestra PESADA con la CPU de su
//     hilo en la vuelta (us) x corriendo/muestreados: las tablas suman us de CPU, no cuentas;
//   - (perfil-juego2) si al muestrear el hilo esta DENTRO de una espera del nucleo (NtWaitFor*, NtDelayExecution,
//     NtRemoveIoCompletion*, NtWaitForAlertByThreadId, esperas de win32u...), su CPU de la vuelta la gasto ANTES de dormir
//     y la pila no dice donde: va al grupo "cpu-acabo-durmiendo" (con la pila de la espera, para saber quien se duerme) y
//     no al de su hilo; cada linea dice que parte de su CPU salio asi;
//   - el hilo del fotograma ademas por RELOJ cada 2 vueltas (corra o espere), en dos grupos: antes de su primer envio del
//     fotograma (la parte que hace esperar al render) y despues. Antes del envio aun no se sabe que hilo lo hara: se
//     muestrea el del fotograma anterior y la muestra solo cuenta si el envio lo hace ese mismo hilo (la linea dice el
//     acierto);
//   - con KYTY_CONVAR_AB solo cuentan las ventanas medidas (como KYTY_PERFIL).
// Salida cada 5 s y al salir: logs/perfil-juego-<sello>-<grupo>.txt (mismo formato que perfil-<sello>.txt: se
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
// libs/agc.cpp AgcSuspendPoint (cada fotograma): registra el hilo si no lo estaba (una vez por hilo).
void FrameThreadSlow() noexcept;
inline void FrameThread() noexcept {
	if (!On()) return;
	thread_local bool done = false;
	if (done) return;
	done = true;
	FrameThreadSlow();
}
// (perfil-juego2) GuestGpu::Submit (envio grafico, hilo del juego): el primero tras cada flip marca el hilo del fotograma.
void OnSubmitSlow() noexcept;
inline void OnSubmit() noexcept {
	if (On()) OnSubmitSlow();
}
// (perfil-juego2) LiveControl::Flip (hilo de render, cada flip).
void OnFlipSlow() noexcept;
inline void OnFlip() noexcept {
	if (On()) OnFlipSlow();
}

} // namespace PerfilJuego

// (fork-weave-perfil) KYTY_PERFIL (local/perfil.h, muestreador del hilo de render) arrancado desde LiveControl::Flip (hilo
// de render) sin meter <windows.h> en live-control.h: apagado = un bool estatico leido una vez.
namespace PerfilRender {
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PERFIL");
		return v != nullptr && v[0] != '\0' && v[0] != '0';
	}();
	return on;
}
void StartSlow() noexcept; // (perfil-juego.cpp -> Perfil::Start, una vez)
// (tirones) Un SLOW Frame de al menos 60 ms (TSC del flip anterior a este): el muestreador escribe [tiron-pila] con las
// pilas del hilo de render en ese fotograma. Apagado: el mismo bool.
void NoteTironSlow(uint64_t begin_tsc, uint64_t end_tsc, double ms) noexcept;
// (bloques) KYTY_TIRON_MS: desde cuantos ms (20-1000; por defecto 40; 60 = como antes). Los tirones de streaming que
// quedan son de 51-60 ms (log 20261221-014852-678: 51,1 / 52,4 / 59,2 ms sin [tiron-pila]; solo el de 60,6 la tuvo).
[[nodiscard]] inline double TironMs() noexcept {
	static const double ms = [] {
		const char*  v     = std::getenv("KYTY_TIRON_MS");
		const double asked = v != nullptr && v[0] != '\0' ? std::atof(v) : 40.0;
		return asked >= 20.0 && asked <= 1000.0 ? asked : 40.0;
	}();
	return ms;
}
// (bloques) KYTY_TIRON_PILAS: cuantas pilas distintas escribe [tiron-pila] (1-32; por defecto 12; 4 = como antes; con mas
// de 4, tambien las funciones mas repetidas en cualquier nivel de la pila). Con 4, las 9 de 40 muestras del de 60,6 ms.
[[nodiscard]] inline uint32_t TironPilas() noexcept {
	static const uint32_t n = [] {
		const char* v     = std::getenv("KYTY_TIRON_PILAS");
		const long  asked = v != nullptr && v[0] != '\0' ? std::strtol(v, nullptr, 10) : 12;
		return asked >= 1 && asked <= 32 ? static_cast<uint32_t>(asked) : 12u;
	}();
	return n;
}
inline void NoteTiron(uint64_t begin_tsc, uint64_t end_tsc, double ms) noexcept {
	if (On() && ms >= TironMs()) NoteTironSlow(begin_tsc, end_tsc, ms);
}
inline void Start() noexcept {
	if (!On()) return;
	static thread_local bool done = false;
	if (done) return;
	done = true;
	StartSlow();
}
} // namespace PerfilRender
