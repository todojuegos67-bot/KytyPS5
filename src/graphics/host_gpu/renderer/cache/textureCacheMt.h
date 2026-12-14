#pragma once
// (mh-texturas) Interfaz multihilo de la cache de texturas para el Kyty base multihilo (rama kyty-base-multihilo):
// varios hilos de traduccion consultan la cache a la vez; todo lo que crea recursos Vulkan, sube datos, cambia layouts,
// liga memoria dispersa o toca el LRU va a la fase serial de materializacion (hilo de render, en orden). Ver
// docs/MH-TEXTURAS.md.
//
// Regla que hace imposible usar una referencia de imagen vieja: un hilo de traduccion NUNCA recibe un ImageId ni un
// Image&; recibe un ImageTicket opaco (la peticion + las epocas que vio). Solo TextureCache::MaterializeImage (hilo de
// render, fuera de un traductor) lo convierte en ImageId, y solo usa el atajo si la epoca de imagenes
// (ImageMtEpoch), la del mapeo (GpuResourceManager::MappingEpoch) y la de metadatos (MetaEpoch) siguen igual y el
// acierto sigue valido bajo m_lock; si cualquiera cambio, se resuelve de cero con FindImage (lo mismo que un solo hilo).
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace TexMt {

// Hilo de traduccion: lo marca el orquestador al arrancar cada traductor (ScopedTranslator). El hilo de render que
// materializa no lo lleva.
inline thread_local bool t_translator = false;

[[nodiscard]] inline bool IsTranslator() noexcept { return t_translator; }

struct ScopedTranslator {
	bool prev;
	ScopedTranslator() noexcept: prev(t_translator) { t_translator = true; }
	~ScopedTranslator() { t_translator = prev; }
	ScopedTranslator(const ScopedTranslator&)            = delete;
	ScopedTranslator& operator=(const ScopedTranslator&) = delete;
};

// Un traductor que llega a un camino que modifica la cache es un error de diseno, no un caso a tolerar: se para ahi
// (en vez de saltarse el trabajo en silencio, que es lo que haria un "if (IsGpuThread())" y daria texturas negras).
inline void ForbidOnTranslator(const char* where) {
	if (!t_translator) return;
	std::printf("[mh-texturas] FATAL: %s desde un hilo de traduccion (solo en la materializacion)\n", where);
	std::fflush(stdout);
	std::abort();
}

} // namespace TexMt
