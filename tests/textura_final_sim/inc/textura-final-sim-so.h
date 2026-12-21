#pragma once
// (textura-final) Simulador: el "sistema" (descartes) y el reloj, en sim.cpp.
#include <chrono>
#include <cstdint>
namespace TexturaFinal::So {
bool                      DescartarJuego(uint64_t a, uint64_t n);
bool                      Reset(uint64_t a, uint64_t n);
bool                      DescartarRespaldo(const uint8_t* p, uint64_t n);
void                      RecortarRespaldo(const uint8_t* p, uint64_t n);
inline void               BajaPrioridad() {}
inline std::chrono::milliseconds Vuelta() { return std::chrono::milliseconds(1); }
int64_t                   Ahora();
} // namespace TexturaFinal::So
