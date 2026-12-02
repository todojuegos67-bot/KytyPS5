#pragma once
// (memo-nowatch, 12-02) KYTY_MEMO_NOWATCH=1 (apagado por defecto; KYTY_MEMO_NOWATCH_AB=1 en una ventana de KYTY_CONVAR_AB
// lo enciende solo en ella): MemoryTracker::AnyNoWatch responde desde una copia por hilo de los bits "sin vigilancia" de
// la region de 4 MiB, valida mientras la generacion de la region (RegionManager::NoWatchGen, sube en SetNoWatch /
// ClearNoWatch / ForgetNoWatch, bajo su cerrojo, ANTES de tocar los bits) no cambie.
// Por que: perfil 20261202-122939-017 + mapa 5498d4f2a: AnyNoWatch (Iterate + ReadShared) 4,07 % inclusivo del hilo de
// render (PolicyBeforeUseSlow 5,42 %), ~35.400 consultas/fot ([censo-coh] "consultas"); el seqlock de la region (m_seq)
// lo escribe cada fallo/subida/proteccion de esa region en otros hilos (4.500 paginas CPU-sucias/fot, 3.300 subidas/fot):
// su linea llega casi siempre de otro nucleo. Los bits sin vigilancia casi no cambian: [write-policy] 4 paginas nuevas en
// 5 s, 0 devueltas. Con la copia: una carga de la generacion (linea propia, casi nunca escrita) + bits locales.
// Misma respuesta: la copia se toma dentro de ReadShared junto con la generacion; un escritor sube la generacion antes de
// cambiar los bits (bajo el cerrojo), asi que una copia vieja nunca vuelve a coincidir.
// Apagado (=0): como antes (Iterate + HasNoWatch + ReadShared).
#include "local/ab-interruptores.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace MemoNoWatch {

inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline, gnu::cold]] inline int Leer() {
	const char* v    = std::getenv("KYTY_MEMO_NOWATCH");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0;
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (ab != nullptr && std::strstr(ab, "KYTY_MEMO_NOWATCH_AB") != nullptr) modo = 2;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[memo-nowatch] KYTY_MEMO_NOWATCH: %s\n",
		            modo == 1   ? "encendido (AnyNoWatch desde copia por hilo de los bits, por generacion de region)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_MEMO_NOWATCH_AB=1)"
		                        : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}

[[nodiscard, gnu::always_inline]] inline bool On() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) [[unlikely]]
		modo = Leer();
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_MEMO_NOWATCH_AB") != 0;
}

} // namespace MemoNoWatch
