#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEWORKER_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEWORKER_H_
// (int-weave2-b2, docs §44) Parte B2 del weave: los hilos worker y su bucle de parcelas.
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): src/local/weave.cpp (WorkerMain: un ticket por parcela en orden
// de serie, CAS Cut -> Taken, Done y suelta del ultimo; AutoWorkers). Distinto de su AutoWorkers (CPUs - 8): aqui 2-4
// segun nucleos, sin reservar ninguno (KYTY_MT_WEAVE_WORKERS lo fija).
//
// Protocolo (el de mt/weaveParcela.h, el mismo que tests/WeaveParcelaSim.cpp):
//   lector (A)  : Reparte(parcela Cortada, refs 2) -> publicadas++ (release)
//   worker (B2) : ticket = siguiente++ ; espera publicadas > ticket ; CAS Cortada -> Tomada ; Ej::Hace(parcela, Constructor)
//                 ; r.acabado = true ; refs-- . Si el render ya la paso (`pasada`), el ejecutor deja de trabajar en la
//                 siguiente llamada (lo que publico sigue valiendo: la prueba de C lo decide).
//   render (C)  : lee r.listos / tramos, empalma o hace la parte, refs-- .
// El ejecutor (Ej) es el "RenderExecutor worker" (emulador) o el de la simulacion: `Hace(Parcela&, Constructor&, Mide&)`.
#include "graphics/guest_gpu/mt/tablaPolitica.h"
#include "graphics/guest_gpu/mt/weaveParcela.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <thread>
#include <vector>

namespace Libs::Graphics::Mt::Weave {

inline constexpr uint32_t WorkersMin = 2, WorkersMax = 4;
// 2-4 segun nucleos logicos, sin reservar ninguno: 1 por cada 4 (<= 11: 2, 12-15: 3, >= 16: 4). `pedido` != 0 manda.
[[nodiscard]] constexpr uint32_t NumWorkers(uint32_t cpus, uint32_t pedido = 0) noexcept {
	if (pedido != 0) return std::clamp(pedido, 1u, WorkersMax);
	return std::clamp(cpus / 4u, WorkersMin, WorkersMax);
}

// Medidas de un worker (las suma la linea [mt-weave] de B2).
struct MideWorker {
	std::atomic<uint64_t> parcelas {0}, llamadas {0}, draws {0}, draws_resueltas {0}, ns_llamada {0}, perdidas {0};
};
struct Medidas {
	std::array<MideWorker, WorkersMax> w;
	// Una linea [mt-weave] de B2: parcelas, draws resueltas por worker %, huecos por motivo, ns por llamada.
	int Linea(char* s, size_t n) const {
		uint64_t par = 0, ll = 0, dr = 0, res = 0, ns = 0, per = 0;
		for (const auto& m: w) {
			par += m.parcelas.load(std::memory_order_relaxed), ll += m.llamadas.load(std::memory_order_relaxed);
			dr += m.draws.load(std::memory_order_relaxed), res += m.draws_resueltas.load(std::memory_order_relaxed);
			ns += m.ns_llamada.load(std::memory_order_relaxed), per += m.perdidas.load(std::memory_order_relaxed);
		}
		int k = std::snprintf(s, n,
		                      "[mt-weave] B2 parcelas %llu (perdidas %llu) | draws resueltas por worker %.1f %% (%llu de %llu) |"
		                      " ns por llamada en el worker %.0f | huecos:",
		                      (unsigned long long)par, (unsigned long long)per, dr ? 100.0 * double(res) / double(dr) : 0.0,
		                      (unsigned long long)res, (unsigned long long)dr, ll ? double(ns) / double(ll) : 0.0);
		for (uint32_t i = 1; i < TablaPol::NumMotivos && k > 0 && size_t(k) < n; ++i)
			k += std::snprintf(s + k, n - k, " %s %llu", TablaPol::Nombre(i),
			                   (unsigned long long)TablaPol::g_huecos[i].load(std::memory_order_relaxed));
		return k;
	}
};

// Las parcelas que reparte el lector (A): `Ranuras` en anillo, en orden de serie.
template <uint32_t BI, uint32_t Ranuras = 64>
class Reparto {
public:
	using P = Parcela<BI>;
	// Lector: la ranura de la parcela k (espera a que la suelten render y worker).
	[[nodiscard]] P& Ranura(uint64_t k) noexcept { return m_p[k % Ranuras]; }
	[[nodiscard]] bool Libre(uint64_t k) const noexcept { return m_p[k % Ranuras].refs.load(std::memory_order_acquire) == 0; }
	// Lector: la parcela k rellenada (estado Cortada, refs 2) queda a la vista de los workers.
	void Publica(uint64_t k) noexcept {
		m_p[k % Ranuras].estado.store(P::Cortada, std::memory_order_release);
		m_pub.store(k + 1, std::memory_order_release);
	}
	void Termina() noexcept { m_fin.store(true, std::memory_order_release); }
	[[nodiscard]] uint64_t Publicadas() const noexcept { return m_pub.load(std::memory_order_acquire); }
	[[nodiscard]] bool     Terminado() const noexcept { return m_fin.load(std::memory_order_acquire); }
	// Worker: el ticket siguiente; false = terminado.
	[[nodiscard]] bool Espera(uint64_t& ticket) {
		ticket = m_sig.fetch_add(1, std::memory_order_relaxed);
		for (uint32_t vueltas = 0;; ++vueltas) {
			if (m_pub.load(std::memory_order_acquire) > ticket) return true;
			if (m_fin.load(std::memory_order_acquire)) return false;
			if (vueltas < 64) std::this_thread::yield();
			else std::this_thread::sleep_for(std::chrono::microseconds(50));
		}
	}

private:
	std::array<P, Ranuras>  m_p;
	std::atomic<uint64_t>   m_pub {0}, m_sig {0};
	std::atomic<bool>       m_fin {false};
};

// Los workers. Ej: `void Hace(Parcela<BI>&, Constructor<BI>&, MideWorker&)`; uno por hilo (el suyo: su anillo, su pool).
template <class Ej, uint32_t BI, uint32_t Ranuras = 64>
class Workers {
public:
	using R = Reparto<BI, Ranuras>;
	Workers(R& reparto, std::vector<Ej*> ejecutores, Medidas& medidas): m_r(reparto), m_ej(std::move(ejecutores)), m_m(medidas) {}
	~Workers() { Para(); }
	void Arranca() {
		for (uint32_t w = 0; w < m_ej.size(); ++w) m_h.emplace_back([this, w] { Bucle(w); });
	}
	void Para() {
		m_r.Termina();
		for (auto& h: m_h)
			if (h.joinable()) h.join();
		m_h.clear();
	}
	[[nodiscard]] uint32_t Num() const noexcept { return static_cast<uint32_t>(m_ej.size()); }

private:
	void Bucle(uint32_t w) {
		auto& m = m_m.w[w % WorkersMax];
		for (uint64_t ticket = 0; m_r.Espera(ticket);) {
			auto&    p = m_r.Ranura(ticket);
			uint32_t e = R::P::Cortada;
			// (Pasada y su ranura dada a una parcela posterior mientras el worker no estaba: esa es de otro ticket.)
			if (p.serie != ticket || !p.estado.compare_exchange_strong(e, R::P::Tomada, std::memory_order_acq_rel)) {
				m.perdidas.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			Constructor<BI> c(p.r);
			m_ej[w]->Hace(p, c, m);
			if (c.Abierto()) (void)c.CierraTramo(Motivo::Fin);
			m.parcelas.fetch_add(1, std::memory_order_relaxed);
			p.estado.store(R::P::Hecha, std::memory_order_release);
			p.r.acabado.store(true, std::memory_order_release);
			p.refs.fetch_sub(1, std::memory_order_acq_rel);
		}
	}
	R&                       m_r;
	std::vector<Ej*>         m_ej;
	Medidas&                 m_m;
	std::vector<std::thread> m_h;
};

} // namespace Libs::Graphics::Mt::Weave

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEWORKER_H_
