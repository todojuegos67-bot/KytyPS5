#pragma once
// (MALLAS-PURAS, 12-09) API para las vias nativas (sombras nativas puras, escena): el VkBuffer propio de una malla del
// juego por direccion (V# base) o por identidad (CMesh + ranura), sin BufferCache. Ver docs/mallas-nativas.md.
// Con KYTY_MALLAS_PURAS=1 (y KYTY_MALLA_NATIVA=1) los bloques se suben al crear la malla (0xaa06a0); sin el, la misma API
// solo encuentra los bloques que algun draw ya pidio (MALLA-NATIVA de siempre).
#include <cstdint>

#include "local/malla-nativa.h"

namespace MallasPuras {

struct Vista {
	void*    buffer = nullptr; // (Libs::Graphics::Buffer*; Handle() = VkBuffer) FIJADO: soltar con Soltar(buffer)
	uint64_t offset = 0;       // (bytes desde el inicio del VkBuffer hasta vaddr)
	explicit operator bool() const { return buffer != nullptr; }
};

// Cualquier hilo. [vaddr, vaddr + size) dentro de una malla estatica ya subida: su VkBuffer fijado y el desplazamiento.
// Vacia si no la hay (malla con skinning / escrita por la GPU, aun subiendose, fallida, liberada): camino propio.
[[nodiscard]] inline Vista Buscar(uint64_t vaddr, uint64_t size) {
	uint64_t lo = 0;
	void*    g  = MallaNativa::LeerListo(vaddr, size, &lo);
	return g != nullptr ? Vista {g, vaddr - lo} : Vista {};
}

// Por identidad: ranura `slot` (0..13) de la CMesh `mesh` (malla+8+slot*0x28; Ghidra 0xaa06a0). Lee el V# y sus bytes
// (+0x20) de la RAM del juego; solo ranuras con datos externos (flags 0x800) dentro de los bloques de la malla.
[[nodiscard]] inline Vista BuscarRanura(uint64_t mesh, uint32_t slot, uint64_t* bytes = nullptr) {
	if (mesh == 0 || slot >= MallaNativa::SlotCount) return {};
	const uint64_t s     = mesh + MallaNativa::SlotFirst + slot * MallaNativa::SlotStride;
	const uint32_t flags = *reinterpret_cast<const uint32_t*>(s + 0x18);
	const uint32_t n     = *reinterpret_cast<const uint32_t*>(s + 0x20);
	if ((flags & MallaNativa::ExternFlag) == 0 || n == 0) return {};
	if (bytes != nullptr) *bytes = n;
	return Buscar(MallaNativa::VsharpBase(s), n);
}

// (12-09e) Cualquier hilo, sin esperar: si [vaddr, vaddr+size) es de un bloque registrado aun sin VkBuffer ni en cola, lo
// manda al Preparer (lee la RAM del juego a su VkBuffer propio; luego Adoptar lo envuelve y se reutiliza).
inline void Pedir(uint64_t vaddr, uint64_t size) { MallaNativa::Pedir(vaddr, size); }
inline void PedirRanura(uint64_t mesh, uint32_t slot) {
	if (mesh == 0 || slot >= MallaNativa::SlotCount) return;
	const uint64_t s     = mesh + MallaNativa::SlotFirst + slot * MallaNativa::SlotStride;
	const uint32_t flags = *reinterpret_cast<const uint32_t*>(s + 0x18);
	const uint32_t n     = *reinterpret_cast<const uint32_t*>(s + 0x20);
	if ((flags & MallaNativa::ExternFlag) != 0 && n != 0) Pedir(MallaNativa::VsharpBase(s), n);
}

// Suelta la fijacion cuando la GPU ya no puede usarlo por esa lista (p. ej. RnEnvio::AlReciclar(l, &MallasPuras::SoltarCb, v.buffer)).
inline void Soltar(void* buffer) { MallaNativa::Soltar(buffer); }
inline void SoltarCb(void* buffer) { MallaNativa::Soltar(buffer); }

[[nodiscard]] inline bool On() { return MallaNativa::PurasOn(); }

} // namespace MallasPuras
