#pragma once
// (rb-unica) KYTY_RB_UNICA (encendido por defecto; =0 como antes). Una sola lectura de vuelta en vuelo por rango.
//
// Causa (log 20261204-121256-877, [parpadeo6]/[rb-compartida]/[readback-hook]): los hilos del juego leen los bits XPR
// de 0xa1f290 (RaizSettleRange -> BufferCache::ReadMemory). Cada hilo hace SU turno en el hilo de la GPU
// (SendCommandSync: BeginGuestReadback graba copia + Flush), espera la copia y hace OTRO SendCommandSync para retirarla.
// Con el hilo de la GPU ocupado en un fotograma pesado esos turnos no se atienden: 134-180 ms (hasta 520) por hilo.
// Arreglo: si otro hilo ya esta leyendo de vuelta un rango que contiene el pedido, este hilo espera a ESE (sin ningun
// turno en el hilo de la GPU) y luego comprueba que no queda ningun byte del rango solo en la GPU (HasGpuDirtyBytes);
// si queda alguno, hace la lectura de siempre. Solo se une si desde que el otro preparo su copia no se grabo ninguna
// escritura de GPU nueva (generacion de NoteGpuWrite): mismos bytes que habria leido el mismo.
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <vector>

namespace RbUnica {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RB_UNICA");
		const bool  r = v == nullptr || v[0] != '0';
		std::printf("[rb-unica] KYTY_RB_UNICA=%d: %s\n", r ? 1 : 0,
		            r ? "una lectura de vuelta por rango; los demas hilos esperan esa (sin turno en el hilo de la GPU)"
		              : "como antes (cada hilo su lectura de vuelta)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Escrituras de GPU grabadas (BufferCache::NoteGpuWrite, hilo de la GPU).
inline std::atomic<uint64_t> g_gen {0};
inline std::atomic<uint64_t> g_unidas {0};

struct Entry {
	uint64_t begin = 0, end = 0;
	uint64_t gen   = 0;
	bool     setup = false; // el lider ya preparo su copia (gen valido)
	bool     done  = false;
};

struct State {
	std::mutex                          mutex;
	std::condition_variable             cv;
	std::vector<std::shared_ptr<Entry>> list;
};
inline State& S() {
	static State* s = new State; // (nunca destruido: hilos vivos al salir)
	return *s;
}

// Devuelve true si este hilo esperó a la lectura de otro que contiene [b, e). Si no, nullptr en *lead si no lidera.
inline thread_local bool t_leading = false; // (no join of a nested read on the leader's own thread: it would wait itself)
inline bool JoinOrLead(uint64_t b, uint64_t e, std::shared_ptr<Entry>* lead) {
	if (t_leading) return false;
	auto&            s = S();
	std::unique_lock lock(s.mutex);
	for (const auto& en: s.list) {
		if (en->done || en->begin > b || e > en->end) continue;
		if (en->setup && en->gen != g_gen.load(std::memory_order_acquire)) continue;
		auto keep = en;
		s.cv.wait(lock, [&] { return keep->done; });
		g_unidas.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	auto en   = std::make_shared<Entry>();
	en->begin = b;
	en->end   = e;
	s.list.push_back(en);
	t_leading = true;
	*lead = std::move(en);
	return false;
}

inline void Setup(const std::shared_ptr<Entry>& en) { // hilo de la GPU, al empezar el turno del lider
	if (!en) return;
	std::lock_guard lock(S().mutex);
	en->gen   = g_gen.load(std::memory_order_acquire);
	en->setup = true;
}

struct Lead {
	std::shared_ptr<Entry> en;
	~Lead() {
		if (!en) return;
		t_leading = false;
		auto& s = S();
		{
			std::lock_guard lock(s.mutex);
			en->done = true;
			std::erase(s.list, en);
		}
		s.cv.notify_all();
	}
};

} // namespace RbUnica
