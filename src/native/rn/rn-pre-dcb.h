#pragma once
// (sombras27) Rasterizado heredado por una cascada de sombras, leido de la propia DCB del juego antes del ambito
// (RenderNativo::PreEscanear, render-nativo.h) y usado como base por rn-sombras (OnClose). Lo incluyen render-nativo.h y
// rn-sombras.h (dsSombrasNativas.inc imprime los contadores).
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace RnPreDcb {
// KYTY_RN_SOMBRAS_PRE_DCB=1 (APAGADO desde sombras28: log 20261209-035252-160, la DCB antes del ambito no pone nunca el
// sesgo ni el modo -conocidos 5982/0/0/0/0/0/0-; la base buena es el contexto en el punto, RnSombras::g_her)
[[nodiscard]] inline bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_PRE_DCB"); return v != nullptr && v[0] == '1'; }();
	return on;
}
inline std::atomic<uint64_t> g_listas {0}, g_rotas {0}, g_ciclos {0};
inline std::atomic<uint64_t> g_conocidos[7] {};
} // namespace RnPreDcb
