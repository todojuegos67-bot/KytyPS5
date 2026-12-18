#pragma once
// wolv-weave-c (paso 3 de la opcion B): las escrituras de bufer de una parcela como deuda en orden.
// Sin Vulkan ni emulador: la simulacion (tools/weave-c/sim-escrituras) compila este texto tal cual.
//
// En un solo hilo, ObtainBufferWritten (un dispatch o draw que escribe un bufer) hace, en su sitio: sincroniza el enlace
// entero, sincroniza la parte escrita como escrita, MarkGpuWritten y NoteShaderBufferWrite. El worker no puede: apunta
// aqui (op, enlace, parte escrita) y el hilo GPU lo paga al empalmar, en el mismo orden, DESPUES de las deudas de subida.
//
// Por que pagarlo al empalmar da lo mismo que en su sitio (se rechaza la parcela si no se cumple):
// - Ninguna deuda de subida (region modificada que el hilo GPU sincroniza al principio) solapa una escritura: si no, en
//   un solo hilo esa subida iria antes o despues de la escritura segun su op ("escritura-solapa-subida").
// - Dos ops distintas que tocan bytes que se solapan, al menos una escribiendo, tienen una barrera grabada por el worker
//   entre medias (la que el hilo GPU grabaria en su sitio: WeaveFlushBarrier / barrera del dispatch). Si no:
//   "escritura-sin-barrera". Dentro de la misma op, leer y escribir el mismo bufer es del propio shader (como sin weave).
// - Dos ops que escriben bytes solapados: "bufer-escrito-dos-veces" (la segunda sincronizacion veria lo marcado por la
//   primera; no se paga en orden fuera de su sitio).
// - Lo escrito no lo leen los programas de la parcela por memoria (SRT, listas): ReadOverlap lo comprueba el empalme con
//   sus lecturas ("escritura-solapa-lectura"); tampoco imagenes ni los comandos ("escritura-solapa-imagen/comandos").
// Sin escrituras (todo lo de hoy: nadie pone Allow), Check no rechaza nada y Pay no hace nada.

#include <cstdint>
#include <vector>

namespace Weave::BufferWrites {

struct Access {
	uint32_t op      = 0; // la op (draw o dispatch) de la parcela, en orden
	uint32_t barrier = 0; // barreras grabadas por el worker antes de esta op
	uint64_t vaddr = 0, size = 0;
	bool     write = false;
};

struct Write {
	uint32_t op = 0;
	uint64_t id = 0;                      // BufferId (como entero)
	uint64_t vaddr = 0, size = 0;         // el enlace (se sincroniza entero)
	uint64_t written_vaddr = 0, written_size = 0;
};

[[nodiscard]] constexpr bool Overlap(uint64_t a, uint64_t as, uint64_t b, uint64_t bs) noexcept {
	return as != 0 && bs != 0 && a < b + bs && b < a + as;
}

class Ledger {
public:
	void Clear() noexcept {
		m_accesses.clear();
		m_writes.clear();
		m_op      = 0;
		m_barrier = 0;
	}
	void NextOp() noexcept { m_op++; }
	void Barrier() noexcept { m_barrier++; }
	[[nodiscard]] uint32_t Op() const noexcept { return m_op; }

	// Un enlace leido por la op actual.
	void NoteRead(uint64_t vaddr, uint64_t size) {
		if (size != 0) m_accesses.push_back(Access {m_op, m_barrier, vaddr, size, false});
	}
	// Un enlace escrito por la op actual (se lee entero, se escribe su parte).
	void NoteWrite(uint64_t id, uint64_t vaddr, uint64_t size, uint64_t written_vaddr, uint64_t written_size) {
		m_writes.push_back(Write {m_op, id, vaddr, size, written_vaddr, written_size});
		if (size != 0) m_accesses.push_back(Access {m_op, m_barrier, vaddr, size, false});
		if (written_size != 0) m_accesses.push_back(Access {m_op, m_barrier, written_vaddr, written_size, true});
	}

	// La op actual se corta (el recorte la deja fuera del tramo): sus escrituras y accesos no cuentan.
	void DropOp() {
		while (!m_writes.empty() && m_writes.back().op == m_op) m_writes.pop_back();
		while (!m_accesses.empty() && m_accesses.back().op == m_op) m_accesses.pop_back();
	}

	[[nodiscard]] bool                      Empty() const noexcept { return m_writes.empty(); }
	[[nodiscard]] const std::vector<Write>& Writes() const noexcept { return m_writes; }

	// Al empalmar: null si las escrituras se pueden pagar al principio; si no, el motivo. `uploads`: (vaddr, size) de las
	// deudas de subida (pares en un vector plano: v0, s0, v1, s1...).
	[[nodiscard]] const char* Check(const std::vector<uint64_t>& uploads) const {
		if (m_writes.empty()) return nullptr;
		for (size_t i = 0; i < m_accesses.size(); i++) {
			const auto& w = m_accesses[i];
			if (!w.write) continue;
			for (size_t u = 0; u + 1 < uploads.size(); u += 2)
				if (Overlap(w.vaddr, w.size, uploads[u], uploads[u + 1])) return "escritura-solapa-subida";
			for (size_t j = 0; j < m_accesses.size(); j++) {
				const auto& o = m_accesses[j];
				if (j == i || o.op == w.op || !Overlap(w.vaddr, w.size, o.vaddr, o.size)) continue;
				if (o.write) return "bufer-escrito-dos-veces";
				const auto& first  = o.op < w.op ? o : w;
				const auto& second = o.op < w.op ? w : o;
				if (second.barrier == first.barrier) return "escritura-sin-barrera";
			}
		}
		return nullptr;
	}
	// Lo escrito contra un rango de la parcela (lecturas de programa, imagen, comandos): true si lo solapa.
	[[nodiscard]] bool WriteOverlaps(uint64_t vaddr, uint64_t size) const noexcept {
		for (const auto& w: m_writes)
			if (Overlap(w.written_vaddr, w.written_size, vaddr, size)) return true;
		return false;
	}
	// El pago, en orden de op (el de NoteWrite ya lo es).
	template <typename Fn>
	void Pay(Fn&& fn) const {
		for (const auto& w: m_writes) fn(w);
	}

private:
	std::vector<Access> m_accesses;
	std::vector<Write>  m_writes;
	uint32_t            m_op      = 0;
	uint32_t            m_barrier = 0;
};

// El hilo del worker: si su op actual puede apuntar escrituras (lo pone el paso 5 solo para dispatches limpios). Sin
// esto, ObtainBufferWritten en un worker sigue cortando como siempre.
inline thread_local bool t_allow = false;
struct Allow {
	bool prev;
	explicit Allow(bool on) noexcept: prev(t_allow) { t_allow = on; }
	~Allow() { t_allow = prev; }
	Allow(const Allow&)            = delete;
	Allow& operator=(const Allow&) = delete;
};
[[nodiscard]] inline bool Allowed() noexcept { return t_allow; }

} // namespace Weave::BufferWrites
