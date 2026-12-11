#pragma once
// (rend-peq) KYTY_REND_PEQ=1 (apagado por defecto): pequenos recortes de CPU del hilo de render, refactor puro (mismos
// comandos Vulkan, mismo orden, misma imagen). KYTY_REND_PEQ_AB=1: A/B en el mismo proceso por KYTY_CONVAR_AB (ventanas de
// 5 s "base|KYTY_REND_PEQ=1", linea [convar-ab] con cpu / ocupado medio, p99 y max por ventana).
// Recortes:
//  1. Pm4ClassOf (perfil 20261211-092041: 546 muestras propias = ~0.07 ms/fot): un switch fuera de linea llamado hasta 3
//     veces por paquete PM4 -> tabla constexpr de 256 bytes. VERIFY: al arrancar se compara la tabla con el switch para
//     los 256 opcodes; distinta -> el recorte no se enciende (linea [rend-peq] con el numero de diferencias, debe ser 0).
#include <atomic>
#include <cstdio>
#include <cstdlib>

#include "local/ab-interruptores.h"

namespace RendPeq {

inline std::atomic<bool> g_verify_ok {false};

[[nodiscard]] inline bool AbPedido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_REND_PEQ_AB");
		return v != nullptr && *v == '1';
	}();
	return on;
}
[[nodiscard]] inline bool EnvOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_REND_PEQ");
		return v != nullptr && *v == '1';
	}();
	return on;
}
// Una carga estatica (+ una relajada con el A/B).
[[nodiscard]] inline bool On() {
	if (!g_verify_ok.load(std::memory_order_relaxed)) return false;
	if (EnvOn()) return true;
	if (!AbPedido()) return false;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_REND_PEQ") != 0;
}

} // namespace RendPeq
