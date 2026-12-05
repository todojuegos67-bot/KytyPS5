#ifndef KYTY_LOCAL_COPIA_PARALELA_H_
#define KYTY_LOCAL_COPIA_PARALELA_H_

// (copia-paralela, KYTY_COPIA_PARALELA; encendido por defecto, =0 como antes) Logs 20261204-104941-540 / -121256-877: el
// fotograma de entrada a zona (850-1040 ms) lleva en el hilo de render buffer_sync 339 ms + backing_read 301 ms +
// image_init 200 ms, todo copias grandes de la vista de respaldo a staging (TryReadBacking: ~867 MB a ~2.9 GB/s, un solo
// hilo). Arreglo: en TryReadBacking (memoryAddressSpace.inc), una copia >= 4 MiB se parte en trozos (>= 1 MiB, hasta 4)
// copiados a la vez: el primero en el propio hilo, el resto en hilos de ayuda, y se espera a todos ANTES de volver (las
// mismas cerraduras/ventanas del que llama siguen cogidas: mismos bytes, mismo orden respecto a la GPU). Los ayudantes
// copian con Common::GuardedCopy: una pagina sin acceso no salta el manejador de faltas en otro hilo (el hilo de render
// esperando = bloqueo); lo que no copien lo copia luego el que llama con memcpy, como antes. Copias pequenas: igual que antes.

#include "common/guardedCopy.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

namespace CopiaParalela {

constexpr uint64_t Umbral    = uint64_t {4} << 20u; // copias menores: como antes
constexpr uint64_t TrozoMin  = uint64_t {1} << 20u;
constexpr unsigned Ayudantes = 3;                    // + el que llama = 4 hilos copiando

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COPIA_PARALELA");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[copia-paralela] KYTY_COPIA_PARALELA=%d: %s\n", r ? 1 : 0,
		            r ? "copias de respaldo >= 4 MiB repartidas en hasta 4 hilos (se espera a todos antes de volver)"
		              : "apagado (copias en un solo hilo, como antes)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

struct Tarea {
	uint8_t*       dst    = nullptr;
	const uint8_t* src    = nullptr;
	uint64_t       size   = 0;
	uint64_t       missed = 0; // bytes del final sin copiar (pagina sin acceso)
};

class Pool {
public:
	static Pool& Get() {
		static Pool* pool = new Pool(); // (nunca se destruye: hilos vivos hasta el final del proceso)
		return *pool;
	}

	// Copia [src, src + size) a dst. Vuelve con todo copiado.
	void Copy(uint8_t* dst, const uint8_t* src, uint64_t size) {
		// Una copia repartida a la vez; otra (u otra anidada, desde una falta del que llama) copia ella sola, como antes.
		std::unique_lock serie(m_serie, std::try_to_lock);
		if (!serie.owns_lock()) {
			std::memcpy(dst, src, size);
			return;
		}
		const unsigned partes = static_cast<unsigned>(std::min<uint64_t>(Ayudantes + 1, std::max<uint64_t>(1, size / TrozoMin)));
		if (partes <= 1) {
			std::memcpy(dst, src, size);
			return;
		}
		const uint64_t trozo = ((size / partes) + 4095u) & ~uint64_t {4095};
		std::vector<Tarea> tareas;
		uint64_t           at = trozo; // el trozo 0 lo copia el que llama
		while (at < size) {
			const uint64_t n = std::min(trozo, size - at);
			tareas.push_back({dst + at, src + at, n, 0});
			at += n;
		}
		{
			std::lock_guard lock(m_mutex);
			m_tareas    = tareas.data();
			m_total     = static_cast<unsigned>(tareas.size());
			m_siguiente = 0;
			m_hechas    = 0;
			++m_ronda;
		}
		m_cv.notify_all();
		std::memcpy(dst, src, std::min(trozo, size));
		// El que llama tambien coge trozos que ningun ayudante haya empezado.
		for (;;) {
			unsigned i;
			{
				std::lock_guard lock(m_mutex);
				if (m_siguiente >= m_total) break;
				i = m_siguiente++;
			}
			auto& t  = tareas[i];
			t.missed = Common::GuardedCopy(t.dst, t.src, t.size);
			{
				std::lock_guard lock(m_mutex);
				++m_hechas;
			}
		}
		{
			std::unique_lock lock(m_mutex);
			m_hecho_cv.wait(lock, [&] { return m_hechas == m_total; });
			m_tareas = nullptr;
			m_total  = 0;
		}
		// Lo que un ayudante no pudo leer: aqui, en el hilo que llama, como antes (su falta la atiende el manejador).
		for (const auto& t: tareas)
			if (t.missed != 0) std::memcpy(t.dst + (t.size - t.missed), t.src + (t.size - t.missed), t.missed);
	}

private:
	Pool() {
		for (unsigned i = 0; i < Ayudantes; ++i) std::thread([this] { Bucle(); }).detach();
	}
	void Bucle() {
		uint64_t vista = 0;
		std::unique_lock lock(m_mutex);
		for (;;) {
			m_cv.wait(lock, [&] { return m_ronda != vista && m_siguiente < m_total; });
			while (m_siguiente < m_total) {
				const unsigned i = m_siguiente++;
				Tarea&         t = m_tareas[i];
				lock.unlock();
				t.missed = Common::GuardedCopy(t.dst, t.src, t.size);
				lock.lock();
				if (++m_hechas == m_total) m_hecho_cv.notify_all();
			}
			vista = m_ronda;
		}
	}

	std::mutex              m_serie;
	std::mutex              m_mutex;
	std::condition_variable m_cv, m_hecho_cv;
	Tarea*                  m_tareas    = nullptr;
	unsigned                m_total     = 0;
	unsigned                m_siguiente = 0;
	unsigned                m_hechas    = 0;
	uint64_t                m_ronda     = 0;
};

// memcpy, repartida si es grande.
inline void Copiar(void* dst, const void* src, uint64_t size) {
	if (size < Umbral || !On()) {
		std::memcpy(dst, src, size);
		return;
	}
	Pool::Get().Copy(static_cast<uint8_t*>(dst), static_cast<const uint8_t*>(src), size);
}

} // namespace CopiaParalela

#endif /* KYTY_LOCAL_COPIA_PARALELA_H_ */
