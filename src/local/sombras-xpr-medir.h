#pragma once
// (sombras-xpr-args) KYTY_SOMBRAS_XPR_MEDIR=1 (apagado por defecto; apagado: una carga de un bool estatico por paquete
// DRAW_INDEX_INDIRECT). Solo mide: los argumentos que la GPU escribio para los XPR de las cascadas del sol.
//
// Ghidra (eboot): 0xad92f0 emite, por cada trozo visible, DrawIndexIndirect por el envoltorio 0x1d0b110(cmd, ranura*20):
// los 20 bytes de argumentos (index_count, instance_count, first_index, base_vertex, first_instance) los escribe la GPU
// (IndexBufferCullShadowCascade) en la misma DCB, antes del pase. Aqui, para una muestra (los 64 primeros
// DRAW_INDEX_INDIRECT de cada cascada 0..3, una ronda cada 5 s, como mucho 3 rondas), en el recorrido (hilo de render):
// base SET_BASE, ranura (= desplazamiento / 20, el slot*20 de 0x1d0b110), el IB (direccion, tamano, tipo) y si esa
// region la escribio la GPU (cache de buferes), USER_DATA_GS s2 y s10 y el programa del VS (ES/GS). Los 20 bytes se leen
// de vuelta SIN esperar: al cerrar el render pass (CommandScheduler::EndRendering, fuera del pase) una copia del bufer
// de argumentos a un bufer de staging propio (memoria del host) con su barrera; una operacion diferida
// (DeferOperation, cuando la GPU termino ese envio, fotogramas despues) los lee e imprime. Una muestra cuyo envio ya
// se cerro (otro tick) o cuyo bufer se reorganizo (UnregisterEpoch) se descarta, sin copiar.
// Deteccion de la cascada: la de [sombras-cascadas] (local/sombras-cascadas.h; esta variable la enciende tambien, con
// las marcas CENS de 0xab57d0).

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace SombrasXprMedir {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_SOMBRAS_XPR_MEDIR");
		const bool  is = v != nullptr && v[0] == '1' && v[1] == '\0';
		if (is) {
			std::printf("[sombras-xpr-args] KYTY_SOMBRAS_XPR_MEDIR=1: args de DRAW_INDEX_INDIRECT de las cascadas 0-3 leidos "
			            "de vuelta de la GPU (64 por cascada, cada 5 s, 3 rondas; sin esperas). Solo mide.\n");
			std::fflush(stdout);
		}
		return is;
	}();
	return on;
}

constexpr uint32_t PorCascada = 64, Rondas = 3, Cascadas = 4;

struct Sample {
	uint32_t ronda = 0, cascada = 0, n = 0;
	uint64_t base = 0, args = 0; // SET_BASE y la direccion de los args (base + desplazamiento)
	uint32_t offset = 0;
	uint64_t ib = 0;             // INDEX_BASE
	uint32_t ib_count = 0, ib_type = 0; // INDEX_BUFFER_SIZE (indices) y tipo (0 = 16 bits, 1 = 32)
	bool     ib_gpu = false, args_gpu = false;
	uint32_t s2 = 0, s10 = 0;    // USER_DATA_GS 2 y 10
	uint64_t es = 0, gs = 0;     // programa del VS (ES) y GS
	uint64_t vk_buffer = 0, vk_offset = 0; // el VkBuffer (handle) con los args y su desplazamiento
	uint64_t tick = 0, epoch = 0;
};

// Muestras de este hilo aun sin copiar (se copian al cerrar el render pass, en el mismo envio).
inline thread_local std::vector<Sample> t_pendientes;

struct Ronda {
	std::chrono::steady_clock::time_point t0 {};
	uint32_t                              ronda = 0; // 0: ninguna aun
	uint32_t                              n[Cascadas] {};
};
inline Ronda g_ronda; // (solo el hilo de render)

// Hilo de render, por cada DRAW_INDEX_INDIRECT de la cascada `c` (0..3): si toca muestrearlo; `n` su numero.
[[nodiscard]] inline bool Toca(uint32_t c, uint32_t& ronda, uint32_t& n) {
	if (c >= Cascadas) return false;
	Ronda&     r   = g_ronda;
	const auto now = std::chrono::steady_clock::now();
	if (r.ronda == 0 || now - r.t0 >= std::chrono::seconds(5)) {
		if (r.ronda >= Rondas) return false;
		if (r.ronda != 0) {
			bool lleno = false;
			for (uint32_t i = 0; i < Cascadas; ++i) lleno |= r.n[i] != 0;
			if (!lleno) r.t0 = now; // (no hubo nada: la ronda sigue)
		}
		if (r.ronda == 0 || now - r.t0 >= std::chrono::seconds(5)) {
			++r.ronda;
			r.t0 = now;
			for (auto& x: r.n) x = 0;
		}
	}
	if (r.n[c] >= PorCascada) return false;
	ronda = r.ronda;
	n     = r.n[c]++;
	return true;
}

inline std::atomic<uint64_t> g_descartadas {0}, g_copiadas {0};

} // namespace SombrasXprMedir
