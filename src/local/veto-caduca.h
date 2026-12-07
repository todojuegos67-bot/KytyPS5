#pragma once
// (veto-caduca) KYTY_VETO_CADUCA=1 (APAGADO por defecto). KYTY_VETO_CADUCA_S = segundos entre caducidades (defecto 5).
// Causa (log 20261207-100132-881, tramos de 20 s): VETADA 8K -> 3.4K/s hasta 280 s y, al volver a Boletaria, 24K/17K/21K/s;
// VirtualProtect 77K -> 128K/s; fps 100-112 -> 56-78 con picos de 50-70 ms.
// Codigo: el veto es RegionManager::m_nosplit (ClearNoWatch con block). Solo se quita en: UnblockNoWatch (paginas de frame con
// KYTY_RAIZ_ANNOUNCE), ForgetBlocks (KYTY_VETO_CARGA, apagado) y ForgetNoWatch (UntrackMemory: desmapear). El cpuheap/cpubkt
// no se desmapea nunca, asi que hoy un veto alli es para siempre; el juego reutiliza esas direcciones para otros objetos
// que la CPU escribe cada fotograma -> cada zona visitada suma vetos que nadie quita.
// Arreglo: cada N s, en el hilo de la GPU antes de un envio (mismo sitio y mismo mecanismo que veto-carga), se borran los
// vetos (ForgetAllBlocks). Correcto: es el estado del arranque. La pagina sigue vigilada hasta que la CPU la escribe; entonces
// queda sin vigilancia (un fallo); si una lectura de la GPU sin gancho la vuelve a usar, ClearNoWatch la vigila, la marca
// escrita por la CPU (se sube entera) y la veta otra vez. Lo que la GPU sigue leyendo se re-veta solo; lo muerto se libera.
// CORREGIDO (log 20261207-101554-624, fallos graficos sueltos): soltar TODOS los vetos era incorrecto. La sincronia de
// region de los buffers no-BDA (bufferCache.cpp SynchronizeBuffersInRange: m_memory_tracker.CpuModificationEpoch directo,
// sin PolicyBeforeUse; stamp->epoch == epoch -> continue) no ve las escrituras de una pagina sin vigilancia: una pagina
// que la GPU sigue leyendo, sin veto, pasa a sin vigilancia en la primera escritura (SetNoWatch, un solo salto de epoca)
// y las siguientes escrituras no se suben -> datos viejos. Ahora solo caducan los vetos de paginas que NINGUNA consulta
// del lado de la GPU (CpuModificationEpoch, IsRegionCpuModified, ForEachUploadRange: los sitios de HotLazy) miro en las
// dos ultimas ventanas (RegionManager::MarkVetoUsed / ForgetUnusedBlocks). Una pagina en uso conserva su veto.
// Linea "[veto-caduca]" en cada caducidad: vetos vivos soltados, caducados/s, ms.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VetoCaduca {

inline uint64_t PeriodoMs() noexcept {
	static const uint64_t ms = [] {
		const char* v = std::getenv("KYTY_VETO_CADUCA_S");
		const long  s = v != nullptr ? std::atol(v) : 5;
		return static_cast<uint64_t>(s < 1 ? 1 : s) * 1000u;
	}();
	return ms;
}

inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VETO_CADUCA");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[veto-caduca] KYTY_VETO_CADUCA=%d: %s (cada %llu s)\n", r ? 1 : 0,
		            r ? "ACTIVO: caducan los vetos de paginas que la GPU no consulta en 2 ventanas" : "apagado (como antes)",
		            static_cast<unsigned long long>(PeriodoMs() / 1000u));
		return r;
	}();
	return on;
}

inline uint64_t AhoraMs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

inline uint64_t g_ultima = 0; // solo el hilo de la GPU
inline uint64_t g_total  = 0;

inline bool Toca(uint64_t now_ms) noexcept {
	if (g_ultima == 0) {
		g_ultima = now_ms;
		return false;
	}
	return now_ms - g_ultima >= PeriodoMs();
}

inline void Informe(uint64_t now_ms, uint64_t pages, double ms) noexcept {
	const double s = static_cast<double>(now_ms - g_ultima) / 1000.0;
	g_ultima       = now_ms;
	g_total += pages;
	std::printf("[veto-caduca] vetos vivos soltados %llu (caducados %.0f/s, total %llu), %.2f ms en el hilo de la GPU\n",
	            static_cast<unsigned long long>(pages), s > 0 ? static_cast<double>(pages) / s : 0.0,
	            static_cast<unsigned long long>(g_total), ms);
}

} // namespace VetoCaduca
