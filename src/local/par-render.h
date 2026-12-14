#pragma once
// (par-render) KYTY_PAR_RENDER=N (apagado por defecto): la cola grafica (DCB, cola 0) se traduce en N hilos, una DCB (o un
// trozo de una DCB grande) por hilo, cada hilo con su VkCommandPool y sus command buffers, y el hilo de render las envia en
// el orden del juego. Es el traductor por DCB que ya existe (KYTY_SPECULATE=4, speculation.h, docs/PARALLEL-TRANSLATION.md
// §8-10): pasada de estado en orden (el estado de registros con el que empieza cada DCB es EXACTO, no adivinado),
// trabajadores con sus propios ejecutores y grabadores, envio en orden con sus subidas / BDA / estado de imagenes delante
// (Speculation::Before) y sus efectos detras (After). Lo que un trabajador no puede hacer lo hace el hilo de render en su
// orden. Este interruptor lo hace usable y MEDIBLE sobre la compilacion de hoy:
//   - KYTY_PAR_RENDER=N  -> KYTY_SPECULATE=4 con N trabajadores (1..8).
//   - KYTY_PAR_RENDER_AB=1 dentro de una ventana de KYTY_CONVAR_AB: solo las DCB que el juego envia en esas ventanas van a
//     los trabajadores. En las demas, con ninguna DCB en vuelo, el hilo de render traduce como sin KYTY_PAR_RENDER: los
//     atajos que el modo 4 apaga para todo el proceso (etiquetas aplazadas, etiq-lote, marcadores Port2, limpiezas
//     nativas y copias lineales de Demon's Souls) y el registro de efectos vuelven a ir (Armed() falso).
// Seguridad del cambio de ventana: la ventana echada (B = se empuja) y si el trozo que se traduce va armado se deciden
// JUNTAS bajo el m_queue_mutex de GuestGpu al sacar cada trozo de la cola (Latch), y Enqueue empuja bajo ese mismo
// cerrojo solo con la ventana echada en B. Un trozo sin armar empieza solo con la ventana en A y nada en vuelo, y durante
// el no se puede empujar nada: ningun trabajador traduce a la vez que un trozo sin armar. Con algo en vuelo, todo va
// armado (como en el modo 4 de siempre) hasta su Done.
// Sin KYTY_PAR_RENDER ni KYTY_SPECULATE: una carga de un static por gancho, como antes.
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>

#include "local/ab-interruptores.h"
#include "local/corte.h" // (corte-par, KYTY_CORTE_PAR)

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // (misma linkage C que speculation.h)
}

namespace ParRender {

// (sombras-hilo, 12-12) KYTY_SOMBRAS_HILO=3 (apagado por defecto; =1 sigue siendo la medida de 12-11k, =2 retirado):
// la traduccion paralela de siempre (modo 4) SOLO para los tramos de draws de profundidad sin color (las cascadas del
// sol, RenderShadowCascade 0xa13650 -> 0xa13e60, XPR 0xab6080): la pasada de estado corta la DCB donde cambia "solo
// profundidad" (CB_TARGET_MASK 0 + Z de escritura) y los trabajadores solo traducen esos tramos, cada uno en su
// VkCommandBuffer; el resto lo traduce el hilo de render como siempre, y el envio va en el orden del juego (Commit).
// Sin KYTY_PAR_RENDER pone 2 trabajadores. A/B en una partida: KYTY_CONVAR_AB con KYTY_PAR_RENDER_AB=1 en las ventanas.
[[nodiscard]] inline bool ShadowOnly() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SOMBRAS_HILO");
		return v != nullptr && v[0] == '3' && v[1] == '\0';
	}();
	return on;
}
// Draws por tramo de sombras como mucho (un tramo mas largo se parte: dos trabajadores a la vez sobre una cascada).
inline constexpr uint32_t ShadowChunkMax = 256;
// (sombras-hilo) Tramos que la pasada de estado dio: de sombras (a los trabajadores) y los demas (hilo de render).
inline std::atomic<uint64_t> g_tramos_sombra {0};
inline std::atomic<uint64_t> g_tramos_otros {0};

// (par-expo, 12-13) Destellos blancos en las ventanas paralelas (log 20261213-184729-429, modo 4 con 6 hilos): la DCB
// del final del fotograma lleva toda la cadena de la exposicion del juego (Ghidra 01.007.000: 0x9e8630 -> TAA 0x9e7b80,
// ComputeExposure 0x9e5570 = un dispatch 1x1x1 que escribe la exposicion en el anillo de 4 (param_1+0x2e0/0x308,
// indice *(lVar5+0xd4)&3), SuperResolution 0xa52eb0 (paquete R_SUPER_RESOLUTION) y el postproceso que la lee
// 0x9eecc0/0x9ef900/0x9e8cd0/0x9eb1d0/0x9e6520). Con KYTY_PAR_RENDER esa DCB entera la traduce el hilo de render en su
// orden (como sin la traduccion paralela): ningun trozo de la cadena escritor -> lectores de la exposicion va a un
// trabajador. APAGADO por defecto (12-13: el video mostro que no es la exposicion sino la capa de efectos); KYTY_PAR_EXPO=1 lo enciende para descartar. Solo en el modo 4; sin KYTY_PAR_RENDER no cambia nada.
[[nodiscard]] inline bool ExposureMain() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_EXPO");
		return v != nullptr && v[0] == '1' && v[1] == '\0';
	}();
	return on;
}
// DCB con la cadena de la exposicion dadas al hilo de render, y sus trozos (para el informe).
inline std::atomic<uint64_t> g_expo_dcb {0};
inline std::atomic<uint64_t> g_expo_trozos {0};

// (par-efectos, 12-13) Video del usuario (ventana B, 60 fps): ~2 s sin la capa de efectos (fuego de antorchas, brillo del
// alma, manchas de sangre, chispas), un fotograma suelto con ellos. Ghidra 01.007.000 (particulas): por pool, 0xa9dee0
// borra sus contadores con un dispatch (0x1d0a900) y despues spawn/update (0x1d0ab80 = dispatch indirecto, 0x1d0a900),
// 0xa93768/0xa965b6 ponen la base de argumentos (0x1d0b1b0) y dibujan con DRAW_INDIRECT (0x1d0b040): los argumentos los
// escribe un dispatch de la MISMA DCB, antes del draw. Un trabajador que traduce ese draw con argumentos que la GPU aun no
// tiene por escritos (el dispatch es un hueco, o va en un trozo anterior sin entregar) los toma de la memoria del juego
// o del bufer viejo. KYTY_PAR_EFECTOS (encendido con KYTY_PAR_RENDER; =0 lo apaga): en un trabajador, un draw indirecto
// despues de un dispatch de su DCB cuyos argumentos no estan escritos por la GPU es un hueco (el hilo de render lo
// traduce en su orden, ya con el dispatch hecho). Solo en el modo 4.
[[nodiscard]] inline bool EfectosFix() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_EFECTOS");
		return !(v != nullptr && v[0] == '0' && v[1] == '\0');
	}();
	return on;
}
// El primer dispatch de la DCB que traduce este trabajador y el final de la DCB (Speculation::Translate).
inline thread_local const uint32_t* t_primer_dispatch = nullptr;
inline thread_local const uint32_t* t_dcb_fin         = nullptr;
// Draws indirectos de trabajador vistos tras un dispatch de su DCB, y los hechos hueco por argumentos sin escribir.
inline std::atomic<uint64_t> g_efectos_vistos {0};
inline std::atomic<uint64_t> g_efectos_huecos {0};

// (par-efectos 3, 12-13) Destellos LEVES que quedan con el modo 4 (log 20261213-195854-823: 1400-1500 draws indirectos de
// los hilos tras un dispatch/fot, 0.0 hechos hueco: la regla 2 nunca salta). CAUSA: TryGpuIndirectDraw (graphicsRun.cpp)
// solo dibuja con los argumentos en la GPU si HasGpuDirtyBytes(args); si no, el camino normal LEE los argumentos en la
// CPU. En un hilo, el dispatch que los escribe (Ghidra 01.007.000: spawn/update 0x1d0ab80 / 0x1d0a900 de los pools
// 0xa92710 / 0xa954d0, draw 0x1d0b1b0 + 0x1d0b040 = DRAW_INDIRECT en la MISMA DCB) aun no esta entregado: la cache no lo
// ve escrito por la GPU, y si la GPU no los escribio nunca antes (pool nuevo: antorcha que entra en vista, mancha nueva)
// la regla 2 (EscritoGpu) tampoco: se leen los bytes viejos de la memoria del juego -> un fotograma sin/con mal efecto.
//   T (KYTY_PAR_EFECTOS_TODOS=1): TODO draw indirecto NO indexado (DRAW_INDIRECT / DRAW_INDIRECT_MULTI, el de las
//     particulas) de un hilo tras un dispatch de su DCB es un hueco: el hilo de render lo traduce en su orden, con el
//     dispatch ya hecho. Conservadora: no depende de saber que escribe el dispatch.
//   C (KYTY_PAR_EFECTOS_CADENA=1): un draw indirecto INDEXADO tras un dispatch cuyos argumentos escribe trabajo de la GPU
//     aun sin entregar de este hilo o de los trozos anteriores en cadena (Spec::State::WrittenIntersects) y que la cache
//     no ve escritos por la GPU: hueco.
// Ambas apagadas por defecto, en ventanas de KYTY_CONVAR_AB; contadores en la linea [par-efectos].
[[nodiscard]] inline bool InterruptorAb(std::atomic<int>& modo, std::atomic<int>*& slot, const char* name) {
	int m = modo.load(std::memory_order_relaxed);
	if (m < 0) {
		const char* v  = std::getenv(name);
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		m              = ab != nullptr && std::strstr(ab, name) != nullptr ? 3 : v != nullptr && v[0] == '1' ? 1 : 0;
		modo.store(m, std::memory_order_relaxed);
	}
	if (m != 3) return m == 1;
	return AbInterruptores::Cached(slot, name) != 0;
}
inline std::atomic<int>  g_ef_todos_modo {-1}, g_ef_cadena_modo {-1};
inline std::atomic<int>* g_ef_todos_slot  = nullptr;
inline std::atomic<int>* g_ef_cadena_slot = nullptr;
// (corte-par: both on with KYTY_CORTE_PAR: indirect draws after a dispatch of their DCB are translated in order.)
[[nodiscard]] inline bool EfectosTodos() {
	return Corte::ParOn() || InterruptorAb(g_ef_todos_modo, g_ef_todos_slot, "KYTY_PAR_EFECTOS_TODOS");
}
[[nodiscard]] inline bool EfectosCadena() {
	return Corte::ParOn() || InterruptorAb(g_ef_cadena_modo, g_ef_cadena_slot, "KYTY_PAR_EFECTOS_CADENA");
}
// Vistos no indexados / indexados; huecos T / C; RIESGO: indexados cuyos argumentos no ve la cache escritos por la GPU
// y que ninguna regla cubre (si sale 0 con T+C, no queda ningun draw que lea en la CPU argumentos de la GPU sin entregar
// de su cadena).
inline std::atomic<uint64_t> g_ef_vistos_noidx {0}, g_ef_vistos_idx {0}, g_ef_huecos_t {0}, g_ef_huecos_c {0},
    g_ef_riesgo {0}, g_ef_cadena_vistos {0};

// (par-efectos 2) Lo que la GPU ha escrito alguna vez (granulos de 256 B), anotado por el hilo de render en cada
// ObtainBuffer de escritura (dispatches de los huecos y del camino normal, y lo que escriben los trozos de los
// trabajadores al entregarse) solo con el modo 4. Log 20261213-193115-462: con la sola condicion "no escrito por la GPU
// ahora" se hacian hueco 4155 draws/fot (los del XPR tienen argumentos que escribe la CPU, 96.5 %): ahora solo los que
// la GPU escribio antes (las particulas: la CPU los rellena y el dispatch de la DCB los reescribe).
inline constexpr uint32_t EscritoSlots = 1u << 18;
inline std::array<std::atomic<uint64_t>, EscritoSlots> g_escrito_gpu {};
[[nodiscard]] inline uint32_t EscritoSlot(uint64_t g) noexcept {
	return static_cast<uint32_t>((g * 0x9e3779b97f4a7c15ull) >> 46u) & (EscritoSlots - 1u);
}
inline void NotaEscritoGpu(uint64_t vaddr, uint64_t size) noexcept {
	if (size == 0 || size > (uint64_t {4} << 20)) return;
	for (uint64_t g = vaddr >> 8u, last = (vaddr + size - 1) >> 8u; g <= last; ++g)
		g_escrito_gpu[EscritoSlot(g)].store(g + 1, std::memory_order_relaxed);
}
[[nodiscard]] inline bool EscritoGpu(uint64_t vaddr, uint64_t size) noexcept {
	for (uint64_t g = vaddr >> 8u, last = (vaddr + size - 1) >> 8u; g <= last; ++g)
		if (g_escrito_gpu[EscritoSlot(g)].load(std::memory_order_relaxed) == g + 1) return true;
	return false;
}

// (par-verifica, 12-13) KYTY_PAR_VERIFICA=1 (SOLO MEDIDA, apagado por defecto, solo con el modo 4): antes de entregar cada
// segmento de un trabajador, el hilo de render lo traduce OTRA VEZ (un traductor de verificacion propio, como una
// especulacion que se tira: Speculation::Finish sin entregar nada) desde el mismo estado del procesador y la misma posicion,
// y compara draw a draw y dispatch a dispatch (por la clave PM4 estable: posicion en la DCB raiz y en el bufer actual) el
// estado que cada uno ve (tej-repro.h Acc: pipeline, sets/push descriptors, push constants por CONTENIDO, VB/IB, estado
// dinamico, argumentos; compute con t_acc_cs). La diferencia = algo que cambio entre la traduccion del trabajador y la
// entrega (huecos, entregas anteriores, la CPU) y que la entrega no comprobo. Ademas, por segmento, dos pruebas directas:
//   H1: rangos que el trabajo lee en la GPU que la CPU ensucio despues de traducir (sucios ahora, no anotados "current":
//       la entrega no los sube) -> la GPU leeria bytes viejos.
//   H2: memoria que la traduccion leyo en la CPU como limpia que ahora es de la GPU (escrita por trabajo GPU sin que el
//       registro de efectos lo viera).
//   H3: bytes que la traduccion leyo en la CPU (descriptores, datos de usuario, tablas: Spec::t_clean_value_hook) que ya
//       no son esos al entregar (los escribio alguien que el registro de efectos no ve: la CPU del juego, una vuelta
//       GPU->CPU de WriteBackCompletedFeedback...).
// Lineas [par-verifica] (resumen en el informe) y [par-verifica] DIF (las primeras KYTY_PAR_VERIFICA_N, 24 por defecto).
// Nada de lo que se entrega cambia (lo traducido se tira); el hilo de render traduce el doble: no medir rendimiento con el.
// (12-13c) Antes solo se leia KYTY_PAR_VERIFICA del entorno al arrancar: puesto dentro de una ventana de KYTY_CONVAR_AB
// (log 20261213-211515-614, ventana 2) nunca se encendia y no salio ninguna linea [par-verifica]. Ahora:
//   VerificaPedida(): el entorno o cualquier ventana de KYTY_CONVAR_AB lo nombra (se crea el traductor de verificacion);
//   Verifica(): encendido AHORA (entorno, o la ventana actual lo pone; leido en vivo por traduccion).
[[nodiscard]] inline bool VerificaEntorno() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_VERIFICA");
		const char* m = std::getenv("KYTY_MODO4_VERIFICA"); // (modo4-verifica: el mismo verificador, con muestreo y causa)
		return (v != nullptr && v[0] == '1' && v[1] == '\0') || (m != nullptr && m[0] == '1' && m[1] == '\0');
	}();
	return on;
}
// (modo4-verifica, 12-14) KYTY_MODO4_VERIFICA=1: muestreo, 1 de cada KYTY_MODO4_VERIFICA_CADA segmentos (4 por defecto;
// 1 = todos). Con KYTY_PAR_VERIFICA=1 sola: todos, como antes. Apagado: no se llama (coste cero).
[[nodiscard]] inline uint32_t VerificaCada() {
	static const uint32_t n = [] {
		const char* m = std::getenv("KYTY_MODO4_VERIFICA");
		if (m == nullptr || m[0] != '1') return 1u;
		const char* v = std::getenv("KYTY_MODO4_VERIFICA_CADA");
		const long  k = v != nullptr ? std::strtol(v, nullptr, 10) : 4;
		return k < 1 ? 1u : k > 1000 ? 1000u : static_cast<uint32_t>(k);
	}();
	return n;
}
inline std::atomic<uint64_t> g_vf_muestra {0};
// (modo4-verifica 2) H1 medida DESPUES de Before (lo que de verdad llega viejo a la GPU): rangos y segmentos.
inline std::atomic<uint64_t> g_vf_h1_post {0}, g_vf_h1_post_segs {0};
[[nodiscard]] inline bool VerificaMuestra() {
	const uint32_t n = VerificaCada();
	return n <= 1 || g_vf_muestra.fetch_add(1, std::memory_order_relaxed) % n == 0;
}
[[nodiscard]] inline bool VerificaPedida() {
	static const bool on = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const bool  r  = VerificaEntorno() || (ab != nullptr && std::strstr(ab, "KYTY_PAR_VERIFICA=1") != nullptr);
		if (r) {
			std::printf("[par-verifica] KYTY_PAR_VERIFICA=1 (%s; solo medida, modo 4): cada segmento de un trabajador se "
			            "traduce otra vez en el hilo de render antes de entregarlo y se compara draw a draw / dispatch a "
			            "dispatch\n",
			            VerificaEntorno() ? "siempre" : "solo en las ventanas de KYTY_CONVAR_AB que lo ponen");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}
[[nodiscard]] inline bool Verifica() {
	if (VerificaEntorno() || Corte::VerificaEnv()) return true; // (corte-par: KYTY_CORTE_VERIFICA=1)
	if (Corte::VerificaAb()) {
		static std::atomic<int>* cslot = nullptr;
		if (AbInterruptores::Cached(cslot, "KYTY_CORTE_VERIFICA") != 0) return true;
	}
	if (!VerificaPedida()) return false;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_PAR_VERIFICA") != 0;
}
[[nodiscard]] inline uint32_t VerificaN() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_PAR_VERIFICA_N");
		const long  k = v != nullptr ? std::strtol(v, nullptr, 10) : 24;
		return k < 0 ? 0u : k > 10000 ? 10000u : static_cast<uint32_t>(k);
	}();
	return n;
}
// Categorias de diferencia: 0 pipeline, 1 sets/descriptores, 2 push constants, 3 VB/IB, 4 estado dinamico, 5 argumentos.
inline constexpr const char* VfCat[6] = {"pipeline", "descriptores", "push", "vb/ib", "dinamico", "argumentos"};
inline std::atomic<uint64_t> g_vf_segs {0}, g_vf_segs_dif {0}, g_vf_saltados {0}, g_vf_draws {0}, g_vf_disp {0},
    g_vf_iguales {0}, g_vf_faltan {0}, g_vf_dif_draw {0}, g_vf_dif_disp {0}, g_vf_h1 {0}, g_vf_h2 {0}, g_vf_h1_segs {0},
    g_vf_h2_segs {0}, g_vf_dif_con_h {0}, g_vf_dif_efecto {0}, g_vf_h3 {0}, g_vf_h3_segs {0},
    g_vf_un_lado {0}; // (pipe0) DISTINTOS con pipeline 0 en un solo lado (dispatch/draw sin grabar en ese lado)
inline std::array<std::atomic<uint64_t>, 6> g_vf_cat {};
// (par-h1, 12-13) KYTY_PAR_H1_SUBIR (encendido por defecto; =0 lo apaga): en la entrega del modo 4, los rangos que el
// segmento lee en la GPU y la CPU ensucio tras la traduccion del trabajador se suben antes del segmento
// (Speculation::Before). Sin el modo 4 / sin trabajadores: nada. Contadores para la linea [par-h1].
[[nodiscard]] inline bool H1SubirEntorno() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_H1_SUBIR");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}
inline std::atomic<uint64_t> g_h1_checked {0}, g_h1_up {0}, g_h1_bytes {0}, g_h1_segs {0}, g_h1_ns {0};
inline std::atomic<uint32_t>                g_vf_logs {0};

// Trabajadores pedidos (0: apagado). Leido una vez.
[[nodiscard]] inline uint32_t Workers() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_PAR_RENDER");
		if ((v == nullptr || *v == '\0') && ShadowOnly()) return 2u;
		if ((v == nullptr || *v == '\0') && Corte::ParOn()) return Corte::Hilos(); // (corte-par)
		if (v == nullptr || *v == '\0') return 0u;
		const long k = std::strtol(v, nullptr, 10);
		return k <= 0 ? 0u : k > 8 ? 8u : static_cast<uint32_t>(k);
	}();
	return n;
}

// KYTY_CONVAR_AB nombra KYTY_PAR_RENDER_AB: el A/B por ventanas esta puesto.
[[nodiscard]] inline bool AbConfigured() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		// (corte-par) KYTY_CORTE_PAR always uses the latch: unarmed slices (all base shortcuts) with nothing in flight.
		return (v != nullptr && std::strstr(v, "KYTY_PAR_RENDER_AB") != nullptr) || Corte::ParOn();
	}();
	return on;
}

// DCB empujadas a los trabajadores y aun sin Done del hilo de render (Speculation::Push / Done, bajo su m_mutex).
inline std::atomic<int64_t> g_inflight {0};
// Para el informe: DCB graficas de la cola 0 que el juego envio, y cuantas fueron a los trabajadores.
inline std::atomic<uint64_t> g_enq_graphics {0};
inline std::atomic<uint64_t> g_push_graphics {0};
// (par-ligero) KYTY_PAR_LIGERO=N (64 por defecto; 0 = todas como antes): en el modo 4, una DCB grafica de la cola 0 con
// menos de N draws+dispatches (contados en Enqueue sobre sus cabeceras PM4; una con INDIRECT_BUFFER o un paquete
// desconocido cuenta como grande) no va a los trabajadores: la pasada de estado la recorre entera de una vez (su
// registro, para que las DCB de detras lean sus escrituras pendientes), sin trozos para los hilos, y el hilo de render
// la traduce por el camino normal, sin preparar/commit/after/huecos ni esperas al primer trozo. Decidido por DCB al
// empujarla: reacciona en el mismo fotograma. Contadores para la linea [par-ligero].
[[nodiscard]] inline uint32_t LigeroUmbral() {
	static const uint32_t u = [] {
		const char* v = std::getenv("KYTY_PAR_LIGERO");
		const long  k = v != nullptr ? std::strtol(v, nullptr, 10) : 64;
		return k > 0 ? static_cast<uint32_t>(std::min<long>(k, 100000)) : 0u;
	}();
	return u;
}
inline std::atomic<uint64_t> g_lig_dcb {0};    // DCB ligeras (al hilo de render, camino normal)
inline std::atomic<uint64_t> g_lig_draws {0};  // sus draws+dispatches
inline std::atomic<uint64_t> g_lig_ns {0};     // tiempo del hilo de render en ellas
inline std::atomic<uint64_t> g_spec_dcb {0};   // DCB graficas empujadas a los trabajadores
inline std::atomic<uint64_t> g_spec_draws {0}; // sus draws+dispatches (las grandes sin contar: INDIRECT_BUFFER)
// (A/B) La ventana echada por el hilo de render (B = se empuja) y si su trozo actual va armado (ver arriba).
inline std::atomic<bool> g_latch_b {false};
inline std::atomic<bool> g_armed {true}; // (antes del primer Latch: armado, lo prudente)

[[nodiscard]] inline bool ModeOn() { return kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0; }
[[nodiscard]] inline bool H1Subir() { return H1SubirEntorno() && Workers() != 0 && ModeOn(); }

// Los atajos y el registro de efectos que el modo 4 apaga van apagados (true) solo en los trozos armados. Sin el A/B,
// igual que antes: con KYTY_SPECULATE encendido, siempre.
[[nodiscard]] inline bool Armed() {
	if (!ModeOn()) return false;
	if (!AbConfigured()) return true;
	return g_armed.load(std::memory_order_relaxed);
}

// (par-ligero 2, 12-13) KYTY_PAR_LIGERO_TOTAL (encendido por defecto con el A/B; =0 lo apaga): en una ventana B, una DCB
// ligera, un flip u otro envio de la cola 0 que llega con NADA de la traduccion paralela en vuelo (g_inflight == 0) y
// nada aplazado NO se empuja: ni pasada de estado ni registro, y su trozo va SIN ARMAR (todos los atajos de la base:
// etiquetas aplazadas, etiq-lote, Port2, limpiezas nativas, copias lineales; sin registro de efectos). Un fotograma solo
// de DCB ligeras (zona ligera) es entonces EXACTAMENTE la base: coste fijo del modo 4 = 0.
// Una DCB grande que llega mientras el hilo de render traduce un trozo sin armar NO se empuja aun (aplazada,
// GuestGpu::m_par_deferred): se empuja, en el orden del juego, en el siguiente Latch (el hilo de render saca su siguiente
// trozo, bajo m_queue_mutex), y ese trozo va armado. No se pierde paralelismo: la pasada de estado exige serie
// consecutiva (EntryOf(m_state_serial + 1)) y solo se resincroniza con el estado de Done de la DCB sin empujar, asi que
// no podia empezar antes de que el trozo sin armar acabara.
// INVARIANTES (todo bajo GuestGpu::m_queue_mutex, que ordena Enqueue, Latch y el fin de cada trozo -> happens-before):
//   I1 ningun Push mientras g_slice_unarmed (trozo sin armar en curso): Enqueue aplaza; Latch empuja los aplazados ANTES
//      de calcular g_armed, y g_slice_unarmed solo se pone desde Latch y se quita al acabar el trozo.
//   I2 orden de Push = orden de serie de la cola 0: con algo aplazado todo lo siguiente se aplaza (m_par_deferred > 0), y
//      Latch los empuja en el orden de la cola (el trozo recien sacado primero).
//   I3 una DCB sin empujar entre dos empujadas: la pasada de estado se para en el hueco de serie hasta su Done
//      (ResyncStatePass copia m_done_state): nunca encadena estado saltandosela. g_inflight leido "viejo" (> 0 cuando ya
//      es 0) solo hace empujar, como antes: seguro en los dos sentidos.
[[nodiscard]] inline bool LigeroTotal() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_LIGERO_TOTAL");
		return !(v != nullptr && v[0] == '0');
	}();
	return on && AbConfigured() && LigeroUmbral() != 0;
}
inline bool                  g_slice_unarmed = false; // (bajo m_queue_mutex)
inline std::atomic<uint64_t> g_lig_total {0};         // envios de la cola 0 no empujados por par-ligero 2
inline std::atomic<uint64_t> g_aplazados {0};         // empujados tarde (en Latch) por I1
inline std::atomic<uint64_t> g_slices {0}, g_slices_unarmed_b {0};

// Hilo de render, bajo m_queue_mutex, al sacar el trozo que va a traducir (`pushed`: ese trozo fue empujado).
inline void Latch(bool pushed = true) {
	if (!ModeOn() || !AbConfigured()) return;
	static std::atomic<int>* slot = nullptr;
	// (corte-par) Window: KYTY_CORTE_PAR_AB in KYTY_CONVAR_AB windows; KYTY_CORTE_PAR without it: always B. A slice is armed
	// only while something is in flight or it was pushed itself (decided per DCB in Enqueue by Corte::HasBig).
	const bool corte = Corte::ParOn();
	const bool b     = corte ? (!Corte::ParAbConfigured() || AbInterruptores::Cached(slot, "KYTY_CORTE_PAR_AB") != 0)
	                         : AbInterruptores::Cached(slot, "KYTY_PAR_RENDER_AB") != 0;
	g_latch_b.store(b, std::memory_order_relaxed);
	const bool armed = g_inflight.load(std::memory_order_acquire) > 0 || (b && (pushed || (!corte && !LigeroTotal())));
	g_armed.store(armed, std::memory_order_relaxed);
	g_slice_unarmed = !armed;
	g_slices.fetch_add(1, std::memory_order_relaxed);
	if (!armed && b) g_slices_unarmed_b.fetch_add(1, std::memory_order_relaxed);
}
// (par-ligero 2) Linea [par-ligero2] cada 300 fotogramas (hilo de render, en el FrameBoundary), con o sin empujes: en una
// zona ligera en ventana B debe salir "trozos sin armar en B" ~= todos y "a los trabajadores" 0 (= base).
inline void LigeroTotalFrame() {
	if (!LigeroTotal()) return;
	static uint32_t frames = 0;
	if (++frames < 300) return;
	const double f = frames;
	frames         = 0;
	std::printf("[par-ligero2] por fotograma (300): envios de la cola 0 sin empujar (nada en vuelo) %.1f, empujados tarde "
	            "(aplazados por un trozo sin armar) %.2f, trozos %.1f de ellos sin armar en ventana B %.1f\n",
	            static_cast<double>(g_lig_total.exchange(0, std::memory_order_relaxed)) / f,
	            static_cast<double>(g_aplazados.exchange(0, std::memory_order_relaxed)) / f,
	            static_cast<double>(g_slices.exchange(0, std::memory_order_relaxed)) / f,
	            static_cast<double>(g_slices_unarmed_b.exchange(0, std::memory_order_relaxed)) / f);
	std::fflush(stdout);
}

// (par-transicion, 12-13) KYTY_PAR_TRANSICION=1 (apagado por defecto; tambien en ventanas de KYTY_CONVAR_AB): los cambios
// sin armar -> armado (par-ligero 2 los hace cada fotograma) con los atajos de etiquetas de la base en orden:
//   E1/C5 (etiquetas aplazadas a cuando la GPU acaba, DeferLabelWrite): solo se crean en trozos sin armar (con nada en
//     vuelo). Antes, al armar, E1Land las escribia TODAS ya (E1WriteFront forzado): la etiqueta llegaba al juego antes de
//     que la GPU acabara (carrera con el juego = posible destello), y las C5 (memcpy en el hilo de prioridad, sin
//     NoteLabel) un trabajador las podia leer viejas sin que el commit lo viera. Ahora cada etiqueta aplazada marca sus
//     granulos de 8 B (g_etiq_pend, contador) hasta que se escribe; un trabajador que lee ahi es un hueco (el hilo de
//     render lee la sombra E1, como la base) y E1Land armado sigue escribiendolas cuando la GPU acaba (no forzadas).
//   etiq-lote (etiquetas detras del trabajador PROT-LOTE): antes del primer empuje tras un trozo sin armar, el hilo de
//     render vacia PROT-LOTE (FlushDeferredProtection: todos los lotes y sus etiquetas en memoria): ningun trabajador
//     lee una etiqueta aun sin guardar. Mientras tanto Enqueue aplaza (I1 ampliado con g_need_drain).
//   Port2 / limpiezas nativas / copias lineales: solo en trozos sin armar, que acaban (en orden, en el hilo de render)
//     antes de cualquier empuje; su estado final pasa a la pasada de estado por el Done (I3): ya en orden, sin cambios.
// Sin el interruptor nada cambia (los contadores de g_etiq_pend se llevan siempre con el modo 4, para poder encenderlo
// en vivo; sin modo 4 ni eso).
inline std::atomic<int>  g_tr_modo {-1};
inline std::atomic<int>* g_tr_slot = nullptr;
// (corte-par: always on with KYTY_CORTE_PAR, which switches unarmed <-> armed every heavy frame.)
[[nodiscard]] inline bool Transicion() {
	return ModeOn() && (Corte::ParOn() || InterruptorAb(g_tr_modo, g_tr_slot, "KYTY_PAR_TRANSICION"));
}
inline constexpr uint32_t EtiqPendSlots = 1u << 14;
inline std::array<std::atomic<uint32_t>, EtiqPendSlots> g_etiq_pend {};
[[nodiscard]] inline uint32_t EtiqPendSlot(uint64_t g) noexcept {
	return static_cast<uint32_t>((g * 0x9e3779b97f4a7c15ull) >> 50u) & (EtiqPendSlots - 1u);
}
inline void EtiqPendAdd(uint64_t at, uint32_t size) noexcept {
	if (!ModeOn() || size == 0) return;
	for (uint64_t g = at >> 3u, last = (at + size - 1) >> 3u; g <= last; ++g)
		g_etiq_pend[EtiqPendSlot(g)].fetch_add(1, std::memory_order_acq_rel);
}
// Despues de guardar los bytes (release: quien vea el contador a 0 ve la etiqueta escrita).
inline void EtiqPendSub(uint64_t at, uint32_t size) noexcept {
	if (!ModeOn() || size == 0) return;
	for (uint64_t g = at >> 3u, last = (at + size - 1) >> 3u; g <= last; ++g) {
		auto& c = g_etiq_pend[EtiqPendSlot(g)];
		uint32_t v = c.load(std::memory_order_relaxed);
		while (v != 0 && !c.compare_exchange_weak(v, v - 1, std::memory_order_acq_rel, std::memory_order_relaxed)) {
		}
	}
}
[[nodiscard]] inline bool EtiqPendHit(uint64_t at, uint32_t size) noexcept {
	for (uint64_t g = at >> 3u, last = (at + size - 1) >> 3u; g <= last; ++g)
		if (g_etiq_pend[EtiqPendSlot(g)].load(std::memory_order_acquire) != 0) return true;
	return false;
}
inline bool g_need_drain = false; // (bajo m_queue_mutex) trozo sin armar acabado, PROT-LOTE aun sin vaciar
inline std::atomic<uint64_t> g_tr_drains {0}, g_tr_drain_ns {0}, g_tr_hits {0}, g_tr_e1_kept {0};
inline std::atomic<uint64_t> g_tr_frame_push {0};
inline uint64_t              g_tr_fr_light = 0, g_tr_fr_heavy = 0; // (hilo de render)
inline uint64_t              g_tr_acc[2][3] {};                    // [ligero/pesado][drains, ns, hits]
// (hilo de render, cada fotograma) Linea [par-transicion] cada 300 fotogramas, separada en fotogramas ligeros (sin
// ningun empuje) y pesados.
inline void TransicionFrame() {
	if (!Transicion()) return;
	const bool heavy = g_tr_frame_push.exchange(0, std::memory_order_relaxed) != 0;
	auto&      a     = g_tr_acc[heavy ? 1 : 0];
	a[0] += g_tr_drains.exchange(0, std::memory_order_relaxed);
	a[1] += g_tr_drain_ns.exchange(0, std::memory_order_relaxed);
	a[2] += g_tr_hits.exchange(0, std::memory_order_relaxed);
	++(heavy ? g_tr_fr_heavy : g_tr_fr_light);
	if (g_tr_fr_heavy + g_tr_fr_light < 300) return;
	auto per = [](uint64_t v, uint64_t f) { return f != 0 ? static_cast<double>(v) / static_cast<double>(f) : 0.0; };
	std::printf("[par-transicion] KYTY_PAR_TRANSICION puesto, por fotograma ligero (%llu) / pesado (%llu): vaciados de "
	            "PROT-LOTE al armar %.2f / %.2f (%.3f / %.3f ms), lecturas de trabajador sobre etiqueta aplazada -> hueco "
	            "%.2f / %.2f; etiquetas E1 que antes se forzaban al armar y ahora esperan a la GPU %llu en total\n",
	            static_cast<unsigned long long>(g_tr_fr_light), static_cast<unsigned long long>(g_tr_fr_heavy),
	            per(g_tr_acc[0][0], g_tr_fr_light), per(g_tr_acc[1][0], g_tr_fr_heavy),
	            per(g_tr_acc[0][1], g_tr_fr_light) / 1e6, per(g_tr_acc[1][1], g_tr_fr_heavy) / 1e6,
	            per(g_tr_acc[0][2], g_tr_fr_light), per(g_tr_acc[1][2], g_tr_fr_heavy),
	            static_cast<unsigned long long>(g_tr_e1_kept.exchange(0, std::memory_order_relaxed)));
	std::fflush(stdout);
	g_tr_fr_heavy = g_tr_fr_light = 0;
	std::memset(g_tr_acc, 0, sizeof(g_tr_acc));
}
// (par-entera, idea 3, 12-13) KYTY_PAR_ENTERA=N (16-4096; 0/sin poner = apagado, como antes), por entorno o dentro de
// una ventana de KYTY_CONVAR_AB (en vivo): en el modo 4, una DCB grafica de la cola 0 con menos de N draws+dispatches
// (CountChunkWork) va ENTERA a un trabajador como UN solo trozo (sin cortes internos ni rampa), en vez de ir por
// par-ligero al hilo de render: muchas DCB pequenas se traducen a la vez en los trabajadores y el hilo de render solo
// las compromete en orden. Tiene prioridad sobre KYTY_PAR_LIGERO, y con ella par-ligero 2 no se salta esas DCB (se
// empujan). Lo que se traduce no cambia: un trozo sin cortes es el mismo camino que el ultimo trozo de una DCB grande
// (chunk.last, sin `stop`). Leido en Enqueue/ParPush (hilo del juego) y por eso el puntero va en un atomico.
[[nodiscard]] inline uint32_t EnteraUmbral() {
	static const int env = [] {
		const char* v = std::getenv("KYTY_PAR_ENTERA");
		return v != nullptr ? static_cast<int>(std::strtol(v, nullptr, 10)) : 0;
	}();
	static std::atomic<std::atomic<int>*> slot {nullptr};
	int k = env;
	if (AbInterruptores::g_ready.load(std::memory_order_acquire)) {
		auto* s = slot.load(std::memory_order_acquire);
		if (s == nullptr) slot.store(s = AbInterruptores::Slot("KYTY_PAR_ENTERA"), std::memory_order_release);
		if (const int w = s->load(std::memory_order_relaxed); w > 0) k = w;
	}
	return k > 0 ? static_cast<uint32_t>(std::clamp(k, 16, 4096)) : 0u;
}
inline std::atomic<uint64_t> g_ent_dcb {0};   // DCB enteras (un trozo, a los trabajadores)
inline std::atomic<uint64_t> g_ent_draws {0}; // sus draws+dispatches

// GuestGpu::Enqueue (hilo del juego, bajo m_queue_mutex): esta DCB va a los trabajadores. Sin el A/B: siempre (como el
// modo 4 de siempre).
[[nodiscard]] inline bool PushNow() {
	if (!AbConfigured()) return true;
	return g_latch_b.load(std::memory_order_relaxed);
}

// Al arrancar el hilo de render, antes de crear la traduccion paralela: KYTY_PAR_RENDER=N pone el modo 4 con N hilos.
// `blocked`: algo que no puede ir con ella (KYTY_PAR_QUEUES, KYTY_TEJ, KYTY_ENVIO2/3): se queda apagado y lo dice.
inline void Apply(volatile std::atomic_uint32_t& mode, volatile std::atomic_uint32_t& threads, const char* blocked) {
	const uint32_t n = Workers();
	if (n == 0) return;
	if (blocked != nullptr) {
		std::printf("[par-render] KYTY_PAR_RENDER=%u APAGADO: no va con %s\n", n, blocked);
		std::fflush(stdout);
		return;
	}
	mode.store(4, std::memory_order_relaxed);
	threads.store(n, std::memory_order_relaxed);
	if (Corte::ParOn())
		std::printf("[corte-par] KYTY_CORTE_PAR=1: cortes seguros, segmentos >= %u draws+dispatches a %u trabajadores, el resto "
		            "en el render por el camino normal; %s; verificacion %s\n",
		            Corte::MinWork(), n, Corte::ParAbConfigured() ? "en vivo en las ventanas KYTY_CORTE_PAR_AB=1" : "siempre",
		            Corte::VerificaEnv() ? "KYTY_CORTE_VERIFICA=1 siempre" : Corte::VerificaAb() ? "en ventanas" : "apagada");
	if (ShadowOnly())
		std::printf("[sombras-hilo] KYTY_SOMBRAS_HILO=3: los tramos de draws solo-profundidad (cascadas de sombra) se "
		            "traducen en %u hilos; el resto, en el hilo de render como siempre\n", n);
	std::printf("[par-render] KYTY_PAR_RENDER=%u: la cola grafica se traduce en %u hilos (una DCB o trozo por hilo, cada "
	            "uno con su VkCommandPool) y el render la envia en el orden del juego%s\n",
	            n, n,
	            AbConfigured() ? "; A/B: solo en las ventanas de KYTY_CONVAR_AB con KYTY_PAR_RENDER_AB=1 (las demas: "
	                             "traduccion normal, con todos sus atajos)"
	                           : " (siempre)");
	std::fflush(stdout);
}

// Para el informe de la traduccion paralela: parte de las DCB graficas que fueron a los trabajadores desde la ultima vez
// (1 sin A/B). Las cifras "por fotograma" del informe se dividen por ella: por fotograma de ventana B.
// (corte-lote, medida) Con KYTY_CORTE_PAR no se empujan todas las DCB de una ventana B (las que no tienen segmento grande
// van sin armar), asi que la parte empujada no es la parte de fotogramas B: el informe dividia por menos fotogramas de los
// que hubo (log 20261214-014811-513: [fuera-region] 15.9 ms/fot con la CPU del render a 8.6). Se cuentan los fotogramas B.
inline std::atomic<uint64_t> g_fr_all {0}, g_fr_b {0};
inline void NoteFrameWindow() { // (hilo de render, FrameBoundary)
	if (!Corte::ParOn() || !ModeOn()) return;
	g_fr_all.fetch_add(1, std::memory_order_relaxed);
	if (g_latch_b.load(std::memory_order_relaxed)) g_fr_b.fetch_add(1, std::memory_order_relaxed);
}
[[nodiscard]] inline double TakePushedShare() {
	const double e = static_cast<double>(g_enq_graphics.exchange(0, std::memory_order_relaxed));
	const double p = static_cast<double>(g_push_graphics.exchange(0, std::memory_order_relaxed));
	if (Corte::ParOn()) {
		const double all = static_cast<double>(g_fr_all.exchange(0, std::memory_order_relaxed));
		const double b   = static_cast<double>(g_fr_b.exchange(0, std::memory_order_relaxed));
		if (!AbConfigured()) return 1.0;
		return all > 0 ? b / all : 0.0;
	}
	if (!AbConfigured()) return 1.0;
	return e > 0 ? p / e : 0.0;
}

} // namespace ParRender
