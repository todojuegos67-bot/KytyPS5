#pragma once
// (sombras27) Rasterizado heredado por una cascada de sombras, leido de la propia DCB del juego antes del ambito
// (RenderNativo::PreEscanear, render-nativo.h) y usado como base por rn-sombras (OnClose). Lo incluyen render-nativo.h y
// rn-sombras.h (dsSombrasNativas.inc imprime los contadores).
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace RnPreDcb {
// KYTY_RN_SOMBRAS_PRE_DCB (ENCENDIDO; =0 lo apaga)
[[nodiscard]] inline bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_PRE_DCB"); return v == nullptr || v[0] != '0'; }();
	return on;
}
inline std::atomic<uint64_t> g_listas {0}, g_rotas {0}, g_ciclos {0};
inline std::atomic<uint64_t> g_conocidos[7] {};
} // namespace RnPreDcb
