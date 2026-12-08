#pragma once
// (etiq-lote, 12-03) KYTY_ETIQ_LOTE=1 (APAGADO por defecto; "KYTY_ETIQ_LOTE_AB=1" en una ventana de KYTY_CONVAR_AB lo
// enciende solo en esa ventana): la etiqueta de un WRITE_DATA (1-2 palabras) la escribe el hilo de PROT-LOTE detras de
// las protecciones sin-acceso que tiene en vuelo, en vez de que el hilo de render espere a ese hilo antes de escribirla.
//
// Por que (perfil 20261203-003615-728, mapa 02b33ed03, hilo de render): FlushDeferredProtection -> LoteSyncFlush ->
// WaitOnAddress 2,3 % de las muestras (~0,4 ms/fot); [prot-lote]: ~950-1000 esperas/s en pm4 0x37 (WRITE_DATA), ~25 ms/s,
// casi una por lote entregado (1027 lotes/s). Ghidra (eboot 01.007.000): FUN_01d18830(cb, sel, cache, 2, etiqueta, valor)
// emite ACQUIRE_MEM (_7labkp_rSQ: vaciado de caches; aqui el lote se entrega al hilo aparte, sin esperar) y justo despues
// WRITE_DATA (i1jyy49AjXU(cb, 4, 0, etiqueta, &valor, 2 palabras)), que es punto de sincronia: el render espera ~25 us a
// que el hilo aparte aplique el lote. Los llamadores: la barrera de GPU del motor 0x912a00/0x912ae0/0x912bc0/0x912ca0/
// 0x912d80 (etiqueta en los datos embebidos de la propia DCB, *etiqueta = 0, escribir 1, y WAIT_REG_MEM sobre ella justo
// detras: VmW0Tdpy420(cb, 0, 3|5, 1, 0, etiqueta, 1, mascara, 400)), 0x912890 (devuelve la etiqueta; 69 llamadores, casi
// todos con su WAIT_REG_MEM justo despues), 0x912960/0x9129b0 (etiquetas del XPR, que la CPU del juego si lee) y 0x904030
// (valla por fotograma).
//
// Correccion: lo que el juego puede observar no cambia. La etiqueta se hace visible SOLO despues de que esten aplicadas
// todas las protecciones que antes se aplicaban antes de escribirla (mismo hilo aparte, en orden FIFO): un hilo del juego
// que la lea y luego lea paginas que escribe la GPU sigue fallando y leyendo de vuelta, como antes. La etiqueta solo llega
// unos microsegundos mas tarde (como en la consola, donde la escribe la GPU al llegar). En el emulador:
//   - el WAIT_REG_MEM que la sigue (misma direccion, la condicion se cumple con el valor aplazado) se da por cumplido con
//     ese valor sin leer la memoria ni esperar (no bloquea: nada cambia para el juego);
//   - cualquier otro punto de sincronia (etiqueta, escritura de memoria, espera, comando) espera al hilo aparte como antes,
//     y con el la etiqueta ya escrita;
//   - no se aplaza si: no hay nada en vuelo ni pendiente (no habria espera), especulacion / grabador / KYTY_PAR_QUEUES /
//     memoria nativa, la etiqueta solapa una etiqueta C5 pendiente, un rango sin-acceso pendiente o en vuelo, o una pagina
//     vigilada (su escritura podria fallar en el hilo aparte).
// Medida: linea "[etiq-lote]" cada 5 s (con el interruptor a 1 o en A/B): etiquetas aplazadas, esperas cumplidas sin
// esperar, rechazos por motivo; y [convar-ab] RESUMEN da el veredicto (ms del render, p99, max).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace EtiqLote {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 lo deciden las ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_ETIQ_LOTE");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0; // (apagado por defecto hasta medirlo)
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (ab != nullptr && std::strstr(ab, "KYTY_ETIQ_LOTE_AB") != nullptr) modo = 2;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[etiq-lote] KYTY_ETIQ_LOTE: %s (la etiqueta de WRITE_DATA la escribe el hilo de PROT-LOTE detras de sus "
		            "protecciones; el render no le espera)\n",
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
	return AbInterruptores::Cached(g_slot, "KYTY_ETIQ_LOTE_AB") != 0;
}

// ---- medida (solo con modo != 0) ----
enum Cuenta : uint32_t {
	Aplazadas,       // etiquetas escritas por el hilo aparte
	EsperasSabidas,  // WAIT_REG_MEM cumplidos con el valor aplazado (sin flush ni espera)
	SinNada,         // nada en vuelo ni pendiente: escrita al momento (no habia espera)
	RechSolape,      // solapa un rango sin-acceso pendiente / en vuelo o una pagina vigilada: espera como antes
	RechOtro,        // (sin uso desde etiq-otros: desglosado abajo)
	RechEspec,       // especulacion / pase de estado / registro
	RechParQ,        // KYTY_PAR_QUEUES
	RechHilo,        // no es el hilo de la GPU o graba en otro hilo
	RechNativa,      // memoria nativa con KYTY_WRITE_WATCH_MODE poll/sweep (en protect si se aplaza)
	RechC5,          // solapa una etiqueta C5 pendiente
	RechOff,         // DeferLabelBehindProtection: sin PROT-LOTE / sin dueno de paginas / tamano
	Cuentas
};
// [lado][cuenta]: lado 1 = encendido en ese momento (ventana B del A/B o KYTY_ETIQ_LOTE=1), 0 = apagado.
inline std::atomic<uint64_t> g_c[2][Cuentas] {};
// Esperas del hilo de render al hilo de PROT-LOTE en puntos de sincronia (LoteSyncFlush), por lado: cuantas y ns; y
// WRITE_DATA de 1-2 palabras vistos (el denominador: espera por etiqueta).
inline std::atomic<uint64_t> g_espera_n[2] {}, g_espera_ns[2] {}, g_etiquetas[2] {};
inline void Nota(Cuenta c) {
	if (Modo() != 0) g_c[On() ? 1 : 0][c].fetch_add(1, std::memory_order_relaxed);
}
inline void NotaEspera(uint64_t ns) {
	if (Modo() == 0) return;
	const int l = On() ? 1 : 0;
	g_espera_n[l].fetch_add(1, std::memory_order_relaxed);
	g_espera_ns[l].fetch_add(ns, std::memory_order_relaxed);
}
inline void NotaEtiqueta() {
	if (Modo() != 0) g_etiquetas[On() ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
}
// (pageManager.cpp, LoteReport: cada 5 s) Totales acumulados por lado.
inline void Informe() {
	if (Modo() == 0) return;
	std::printf("[etiq-lote] acumulado por lado (A = apagado, B = encendido):");
	for (int l = 0; l < 2; ++l) {
		const auto   n  = g_espera_n[l].load(std::memory_order_relaxed);
		const double ms = static_cast<double>(g_espera_ns[l].load(std::memory_order_relaxed)) / 1e6;
		const auto   e  = g_etiquetas[l].load(std::memory_order_relaxed);
		std::printf(" %s: etiquetas WRITE_DATA %llu, esperas al hilo aparte en sincronia %llu (%.1f ms, %.1f us por espera, %.2f us por etiqueta), "
		            "aplazadas %llu, esperas cumplidas sin esperar %llu, sin nada pendiente %llu, rechazos solape %llu otros %llu "
		            "(especulacion %llu, par_queues %llu, hilo %llu, nativa %llu, C5 %llu, sin prot-lote %llu);",
		            l == 0 ? "A" : "B", static_cast<unsigned long long>(e), static_cast<unsigned long long>(n), ms,
		            n != 0 ? ms * 1000.0 / static_cast<double>(n) : 0.0, e != 0 ? ms * 1000.0 / static_cast<double>(e) : 0.0,
		            static_cast<unsigned long long>(g_c[l][Aplazadas].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][EsperasSabidas].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][SinNada].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechSolape].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechOtro].load(std::memory_order_relaxed) +
		                                            g_c[l][RechEspec].load(std::memory_order_relaxed) +
		                                            g_c[l][RechParQ].load(std::memory_order_relaxed) +
		                                            g_c[l][RechHilo].load(std::memory_order_relaxed) +
		                                            g_c[l][RechNativa].load(std::memory_order_relaxed) +
		                                            g_c[l][RechC5].load(std::memory_order_relaxed) +
		                                            g_c[l][RechOff].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechEspec].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechParQ].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechHilo].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechNativa].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechC5].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_c[l][RechOff].load(std::memory_order_relaxed)));
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace EtiqLote

// (etiq-propia, 12-08) KYTY_ETIQ_PROPIA (ENCENDIDO por defecto; =0 lo apaga): el mecanismo de etiq-lote SOLO para la
// barrera propia de la GPU del motor, aunque KYTY_ETIQ_LOTE este apagado. Ghidra (eboot 01.007.000, vaddr = offset del
// fichero - 0x4000): 0x912a00 saca la etiqueta del FINAL del trozo de la propia DCB (cb->fin -= 0x20, alineado a 8;
// 0x912a32..0x912a3d), *etiqueta = 0 (0x912a82), etiqueta valor 1 (0x1d18830(cb, 0, 0, 2, etiqueta, 1), 0x912a9e:
// con sel 0 / flags 0 es RELEASE_MEM 0x28 via 0x1d0a920, no WRITE_DATA; las de WRITE_DATA 2 palabras son las gemelas
// 0x912890 / 0x912bc0, 0x1d18830(cb, 3, 0x13, 2, ...)) y, JUSTO DETRAS, WAIT_REG_MEM sobre ella (0x1d0b230(cb, 0, 5, 1, 0, etiqueta, 1, ~0, 0x190), 0x912ac5).
// Nadie en la CPU del juego lee esa etiqueta (memoria de la DCB, solo la lee la espera de detras): que el hilo de
// PROT-LOTE la escriba detras de sus protecciones no lo puede observar nadie; la espera se cumple con su valor.
// Condiciones (todas): WRITE_DATA de 1-2 palabras; el siguiente paquete (saltando NOP) es un WAIT_REG_MEM sobre esa
// misma direccion que el valor escrito cumple; la etiqueta esta a menos de 4 MB del propio paquete (memoria de la DCB);
// y las de etiq-lote (sin especulacion, hilo de la GPU, sin solape con rangos pendientes / paginas vigiladas...). Si no,
// como antes (vaciado sincrono). Linea [etiq-propia] cada 5 s.
namespace EtiqPropia {
inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_ETIQ_PROPIA");
		const bool  is = !(v != nullptr && v[0] == '0'); // encendido por defecto (=0 lo apaga)
		std::printf("[etiq-propia] KYTY_ETIQ_PROPIA=%d: %s\n", is ? 1 : 0,
		            is ? "la etiqueta de la barrera propia de la DCB (WRITE_DATA + WAIT_REG_MEM sobre ella, 0x912a00) va al "
		                 "hilo de PROT-LOTE; el render no espera ahi"
		               : "apagado (vaciado sincrono en cada WRITE_DATA, como antes)");
		std::fflush(stdout);
		return is;
	}();
	return on;
}
inline std::atomic<uint64_t> g_patron {0}, g_aplazadas {0}, g_otras {0};
// (etiq-propia 2) Por que una etiqueta de 1-2 palabras no es el patron: lejos de su paquete (no es memoria de la DCB),
// detras viene otro paquete (no la espera), o la espera no es sobre ella / su valor no la cumple.
enum Motivo : uint32_t { RLejos, ROtroPaquete, REspera, Motivos };
inline std::atomic<uint64_t> g_motivo[Motivos] {};
inline void Nota(Motivo m) { g_motivo[m].fetch_add(1, std::memory_order_relaxed); }
inline void Line() {
	static std::atomic<int64_t> last {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const double sec = static_cast<double>(now - prev) / 1000.0;
	std::printf("[etiq-propia] 5 s: WRITE_DATA con su espera detras %.0f/s, aplazadas al hilo aparte (sin espera del render) "
	            "%.0f/s; otras etiquetas (vaciado como antes) %.0f/s (de 1-2 palabras: lejos de la DCB %.0f/s, otro paquete "
	            "detras %.0f/s, espera que no es suya %.0f/s)\n",
	            static_cast<double>(g_patron.exchange(0)) / sec, static_cast<double>(g_aplazadas.exchange(0)) / sec,
	            static_cast<double>(g_otras.exchange(0)) / sec, static_cast<double>(g_motivo[RLejos].exchange(0)) / sec,
	            static_cast<double>(g_motivo[ROtroPaquete].exchange(0)) / sec,
	            static_cast<double>(g_motivo[REspera].exchange(0)) / sec);
	std::fflush(stdout);
}
} // namespace EtiqPropia

