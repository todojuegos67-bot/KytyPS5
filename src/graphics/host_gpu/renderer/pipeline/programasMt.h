#pragma once
// (kyty-base-multihilo, paso 5b.1) Indice de programas de shader para los hilos de traduccion (docs/DISENO-MULTIHILO.md
// §17). Lectura sin cerrojo; un escritor (el hilo de render, bajo PipelineCache::m_mutex).
//
// Por que una copia y no la entrada de ProgramCache: la entrada cambia en cada acierto (guard, guarded_permutation,
// spec_hash, plan descargado y recargado, borrado si cambia el codigo). Aqui se publica, una vez por clave y por
// permutacion, lo INMUTABLE que necesita un traductor: la clave, una copia del ResourcePlan, y por permutacion su
// especializacion, su hash, table_mode, push_data_start, el handle (solo su id se usa desde T) y una copia de su
// CompiledShaderInfo. El camino de hoy (Get) no cambia: solo, con el indice encendido, publica al final.
//
// Plan (en Kyty, decision B del 15/12): NO una copia (77 KB por programa), sino un weak_ptr del ResourcePlan de la
// entrada, que pasa a shared_ptr. Si el plan se descarga, el weak_ptr caduca y el traductor corta. Un plan nunca se
// destruye en un traductor: su deleter lo encola para el hilo de render (pipelineCache.cpp, BorraPlanMt).
// Vida: lo publicado no se cambia nunca (el soporte del plan se sustituye entero, CambiarPlan). Al borrar una entrada (codigo cambiado), su nodo sale de la lista y se retira con
// la EBR de TexMt::Seccion (la misma seccion del trozo que ya protege las vistas): no se libera mientras una seccion
// abierta antes de la retirada siga abierta. Con el indice apagado (KYTY_MT=0) no se crea nada: ni nodos, ni marcas, ni
// esperas; ninguna destruccion de modulos ni entradas se aplaza (los modulos no dependen de esto en ningun caso).
// Generico (sin Vulkan): la simulacion tests/ProgramasMtSim.cpp usa este mismo codigo.
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace ProgMt {

// Perm: lo que da una permutacion (copia). Spec: la especializacion (operator==). Plan: copia del plan de recursos.
template <class Key, class KeyHash, class Plan, class Spec, class Perm>
class Indice {
public:
	struct NodoPerm {
		Spec            spec;
		uint64_t        spec_hash = 0;
		bool            table_mode = false;
		Perm            perm;
		const NodoPerm* sig = nullptr; // (inmutable tras publicar)
	};
	struct NodoClave {
		Key                    key;
		std::atomic<const Plan*> plan {nullptr}; // (se cambia entero con CambiarPlan; el viejo se retira con EBR)
		size_t                 h = 0;
		std::atomic<NodoPerm*> perms {nullptr};
		std::atomic<NodoClave*> sig {nullptr};
		uint64_t               marca = 0; // (escritor) marca EBR de la retirada
		NodoClave(const Key& k, const Plan& p, size_t hh): key(k), plan(new Plan(p)), h(hh) {}
	};
	static constexpr uint32_t kCubos = 4096;

	Indice(): m_cubos(std::make_unique<std::atomic<NodoClave*>[]>(kCubos)) {}
	Indice(const Indice&)            = delete;
	Indice& operator=(const Indice&) = delete;
	~Indice() {
		for (uint32_t i = 0; i < kCubos; ++i) {
			NodoClave* n = m_cubos[i].load(std::memory_order_relaxed);
			while (n != nullptr) {
				NodoClave* s = n->sig.load(std::memory_order_relaxed);
				Borra(n);
				n = s;
			}
		}
		for (auto& r: m_retirados) Borra(r);
		for (auto& v: m_planes_viejos) delete v.first;
	}

	// ---------------------------------------------------------------------------------------- lectores (T)
	// Dentro de una TexMt::Seccion abierta: lo devuelto vive hasta cerrarla.
	[[nodiscard]] const NodoClave* Buscar(const Key& k) const {
		const size_t h = KeyHash {}(k);
		for (const NodoClave* n = m_cubos[h % kCubos].load(std::memory_order_acquire); n != nullptr;
		     n = n->sig.load(std::memory_order_acquire))
			if (n->h == h && n->key == k) return n;
		return nullptr;
	}
	// El plan publicado de la clave (en Kyty: un weak_ptr del ResourcePlan; caducado = plan descargado: corte).
	[[nodiscard]] static const Plan& PlanDe(const NodoClave& c) { return *c.plan.load(std::memory_order_acquire); }
	// La permutacion que Get eligiria (la primera publicada que cumple): mismo table_mode, especializacion igual y
	// `compatible(perm)` (en Kyty: push_data_start_dword == PushData::StartFor(cursor, ShaderDataDwords())).
	template <class F>
	[[nodiscard]] static const NodoPerm* BuscarPerm(const NodoClave& c, const Spec& s, uint64_t spec_hash, bool table_mode,
	                                               F&& compatible) {
		for (const NodoPerm* p = c.perms.load(std::memory_order_acquire); p != nullptr; p = p->sig)
			if (p->table_mode == table_mode && p->spec_hash == spec_hash && p->spec == s && compatible(p->perm)) return p;
		return nullptr;
	}

	// ---------------------------------------------------------------------------------------- escritor (M)
	// La clave (copia el plan la primera vez). Solo el hilo de render, bajo el cerrojo de la cache de programas.
	NodoClave* Clave(const Key& k, const Plan& plan) {
		if (auto* n = const_cast<NodoClave*>(Buscar(k)); n != nullptr) return n;
		const size_t h = KeyHash {}(k);
		auto*        n = new NodoClave(k, plan, h);
		auto&        c = m_cubos[h % kCubos];
		n->sig.store(c.load(std::memory_order_relaxed), std::memory_order_relaxed);
		c.store(n, std::memory_order_release);
		++m_claves;
		return n;
	}
	// Otro plan para la clave (en Kyty: el plan se descargo y se volvio a cargar en otro objeto). El soporte viejo se
	// retira con EBR (un lector puede tenerlo en la mano).
	void CambiarPlan(NodoClave& c, const Plan& p) {
		const Plan* viejo = c.plan.exchange(new Plan(p), std::memory_order_acq_rel);
		m_planes_viejos.push_back({viejo, TexMt::Retirar()});
	}
	// Publica una permutacion si no estaba (`mismo(perm)`: la misma permutacion de Get, p. ej. el mismo id de programa).
	template <class F>
	void Publicar(NodoClave& c, const Spec& s, uint64_t spec_hash, bool table_mode, const Perm& perm, F&& mismo) {
		for (const NodoPerm* p = c.perms.load(std::memory_order_relaxed); p != nullptr; p = p->sig)
			if (mismo(p->perm)) return;
		auto* p = new NodoPerm {s, spec_hash, table_mode, perm, c.perms.load(std::memory_order_relaxed)};
		c.perms.store(p, std::memory_order_release);
		++m_perms;
	}
	// La entrada se borro (codigo cambiado): fuera de la lista, y se libera cuando ninguna seccion anterior siga abierta.
	void Retirar(const Key& k) {
		const size_t h = KeyHash {}(k);
		auto&        c = m_cubos[h % kCubos];
		NodoClave*   prev = nullptr;
		for (NodoClave* n = c.load(std::memory_order_relaxed); n != nullptr; n = n->sig.load(std::memory_order_relaxed)) {
			if (n->h == h && n->key == k) {
				NodoClave* s = n->sig.load(std::memory_order_relaxed);
				if (prev == nullptr) c.store(s, std::memory_order_release);
				else prev->sig.store(s, std::memory_order_release);
				// (n->sig se queda: un lector que estaba en n sigue la cadena.)
				n->marca = TexMt::Retirar();
				m_retirados.push_back(n);
				return;
			}
			prev = n;
		}
	}
	// Libera lo retirado que ya no puede verse (una vez por fotograma o al publicar). Sin retirados: nada.
	void Recoger() {
		if (m_retirados.empty() && m_planes_viejos.empty()) return;
		const uint64_t minimo = TexMt::MinimoAbierto();
		std::erase_if(m_planes_viejos, [&](const std::pair<const Plan*, uint64_t>& v) {
			if (!TexMt::Liberable(v.second, minimo)) return ++m_aplazados, false;
			delete v.first;
			return true;
		});
		std::erase_if(m_retirados, [&](NodoClave* n) {
			if (!TexMt::Liberable(n->marca, minimo)) return ++m_aplazados, false;
			Borra(n);
			return true;
		});
	}
	[[nodiscard]] size_t   Retirados() const noexcept { return m_retirados.size() + m_planes_viejos.size(); }
	[[nodiscard]] uint64_t Aplazados() const noexcept { return m_aplazados; }
	[[nodiscard]] uint64_t Claves() const noexcept { return m_claves; }
	[[nodiscard]] uint64_t Perms() const noexcept { return m_perms; }

private:
	static void Borra(NodoClave* n) {
		const NodoPerm* p = n->perms.load(std::memory_order_relaxed);
		while (p != nullptr) {
			const NodoPerm* s = p->sig;
			delete p;
			p = s;
		}
		delete n->plan.load(std::memory_order_relaxed);
		delete n;
	}
	std::vector<std::pair<const Plan*, uint64_t>> m_planes_viejos; // (escritor) soportes de plan cambiados, con su marca
	std::unique_ptr<std::atomic<NodoClave*>[]> m_cubos;
	std::vector<NodoClave*>                    m_retirados;
	uint64_t                                   m_aplazados = 0, m_claves = 0, m_perms = 0;
};

} // namespace ProgMt
