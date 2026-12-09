// (piel-sombras) Contrato entre el skinning nativo (rn-piel-pura / pielPura.inc) y las sombras nativas (rn-sombras-puras).
//
// [Ghidra] 0xabe120 (cola de 0x2f662a8+0x228ef8, llamada en 0xa16a68 desde 0xa16a20) corre en el hilo del juego ANTES de
// los jobs de las cascadas (0xa14cd0 -> 0xa16a20 frente a 0xa14d98 -> ... -> 0xa13e60). El compute de skinning del juego
// (0x9f8930 / 0x9f8b30, desde 0xabe910 / 0xabebf0) escribe la copia de vertices por fotograma de la submalla
// (sub+0x30 + k*0x60, tabla de V# en +0x58, posicion en +0x10) y queda en la DCB ANTES del ancla de la cascada.
//
// ORDEN: las sombras graban su lista en el hilo del juego (al volver de 0xa13e60) y la ejecutan en el ancla de la DCB; el
// skinning nativo se ejecuta cuando el emulador procesa esa DCB, es decir DESPUES de grabar las sombras pero ANTES del
// ancla en la GPU (mismo orden de la DCB). Por eso la sombra no puede esperar a "skinning hecho este fotograma" en la CPU:
// enlaza el DESTINO FIJO que el skinning nativo escribira para esa (submalla, copia k). Contrato para el skinning:
//  1) Por cada (submalla, k) que haga en nativo, un VkBuffer propio ESTABLE (vive mientras viva la submalla; si cambia, se
//     da de baja con Baja() y se espera a que no quede ninguna lista en vuelo: fijas == 0) con la posicion en float3
//     (stride 12, mismo orden de vertices que el V# del juego).
//  2) Alta(sub, k, ...) en el hilo del juego, al encolar su dispatch nativo de ESE fotograma (antes que 0xa13e60), con
//     `fot` = *(rc[2]+0x78) del fotograma (el mismo sello que 0x9f8930 deja en anim+0x1c/+0x20).
//  3) El dispatch nativo termina con una barrera COMPUTE_SHADER write -> VERTEX_ATTRIBUTE_INPUT read (las sombras la
//     ponen tambien al abrir su lista).
//  4) Si ese fotograma el skinning de la submalla vuelve al emulador, NO se llama Alta: la sombra va al juego (sin pose
//     vieja, sin parpadeo).
// Sombras: Buscar(sub, k, fot, bytes) -> solo si hubo Alta en ESE fotograma; fija la entrada hasta Soltar (AlReciclar).
#pragma once

#include <cstdint>
#include <mutex>
#include <unordered_map>

#if !defined(VK_NULL_HANDLE)
#include <vulkan/vulkan.h>
#endif

namespace PielSombras {

struct Salida {
	VkBuffer     buf    = VK_NULL_HANDLE;
	VkDeviceSize offset = 0;
	uint64_t     bytes  = 0;
	uint32_t     stride = 12;
	uint32_t     fot    = 0; // fotograma del ultimo dispatch nativo encolado
	uint32_t     fijas  = 0;
};

struct Tabla {
	std::mutex                         mx;
	std::unordered_map<uint64_t, Salida> t; // clave = sub ^ (k << 60)
};
inline Tabla& G() {
	static Tabla g;
	return g;
}
inline uint64_t Clave(uint64_t sub, uint32_t k) { return (sub & 0x0fffffffffffffffull) | (uint64_t {k & 3u} << 60u); }

// (skinning nativo) dispatch encolado este fotograma para (sub, k) con salida en buf+offset.
inline void Alta(uint64_t sub, uint32_t k, uint32_t fot, VkBuffer buf, VkDeviceSize offset, uint64_t bytes, uint32_t stride = 12) {
	std::lock_guard lk(G().mx);
	Salida& s = G().t[Clave(sub, k)];
	s.buf = buf, s.offset = offset, s.bytes = bytes, s.stride = stride, s.fot = fot;
}
// (skinning nativo) la salida deja de existir. false: aun fijada por listas en vuelo (reintentar al reciclar).
inline bool Baja(uint64_t sub, uint32_t k) {
	std::lock_guard lk(G().mx);
	auto it = G().t.find(Clave(sub, k));
	if (it == G().t.end()) return true;
	if (it->second.fijas != 0) {
		it->second.fot = 0; // (ya no se entrega a nadie)
		return false;
	}
	G().t.erase(it);
	return true;
}
// (sombras) la salida nativa de (sub, k) de ESTE fotograma, fijada. Soltar con Soltar(clave).
inline bool Buscar(uint64_t sub, uint32_t k, uint32_t fot, uint64_t bytes, VkBuffer& b, VkDeviceSize& o, uint64_t& clave) {
	std::lock_guard lk(G().mx);
	clave   = Clave(sub, k);
	auto it = G().t.find(clave);
	if (it == G().t.end() || fot == 0 || it->second.fot != fot || it->second.stride != 12 || it->second.bytes < bytes ||
	    it->second.buf == VK_NULL_HANDLE)
		return false;
	++it->second.fijas;
	b = it->second.buf, o = it->second.offset;
	return true;
}
inline void Soltar(uint64_t clave) {
	std::lock_guard lk(G().mx);
	if (auto it = G().t.find(clave); it != G().t.end() && it->second.fijas != 0) --it->second.fijas;
}

} // namespace PielSombras
