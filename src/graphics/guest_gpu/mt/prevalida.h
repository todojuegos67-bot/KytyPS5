#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PREVALIDA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PREVALIDA_H_
// (kyty-base-multihilo, PROHIBIDO GRABAR, pg6, docs §27) El NUCLEO de la prevalidacion de una draw, sin tipos de Kyty: lo
// usan el backend Kyty (mt/prevalidaKyty.h, con la fuente real) y la prueba de enlace (con su fuente). Una consulta, NUNCA
// MaterializaDraw. Llamar dentro de un Mt::Prohibido::Ambito; cada punto que grabaria llama a Prohibido::Necesita en la
// fuente y devuelve true: aqui se sale sin mas (el backend lee Ambito::necesita()).
//
// Reglas de `asegurado` (la regla de recursos repetidos de backendMt.h no deja dos draws del segmento con el mismo recurso
// si alguno no esta asegurado):
//   - bufer: asegurado si solo se lee (ObtainBuffer de lectura sin subida); escrito: no;
//   - ADJUNTO: NUNCA asegurado (I-1: AcquireRenderTargets de la draw deja image.binding (is_target, attachment_*) y las
//     escrituras del pase; otra draw del segmento que la use como TEXTURA depende de ello; cubierto aqui sin depender del
//     Peligro de T). Marcado `adjunto`: la regla deja repetirlo SOLO como adjunto en todas sus draws (el mismo pase
//     seguido, lo normal; layout y acceso ya consultados sin barrera en cada una);
//   - textura: asegurado si solo se lee; Storage o shader_write: NO (I-2: el Transit con lectura tras escritura de la
//     siguiente draw depende de esta escritura);
//   - textura que es adjunto de esta draw o con binding.is_target: Necesita(Otro) (su Transit depende de lo que deja
//     AcquireRenderTargets de ESTA draw).
//
// Fuente F (todo sin efectos):
//   bool   TerminaPrevisto();              // la serie la saltaria (pipeline asincrono sin terminar): sin esperar
//   bool   Eventos();                      // otros puntos de la materializacion (planificador...): true = pidio
//   size_t NumBuferes();  bool Bufer(size_t, uint64_t& id) /*true = pidio*/;  bool BuferEscribe(size_t);
//   size_t NumAdjuntos(); bool AdjuntoPide(size_t);  uint64_t AdjuntoId(size_t);
//   size_t NumTexturas(); bool TexturaPide(size_t) /*subida/limpieza pendientes o desconocida*/;  uint64_t TexturaId(size_t);
//   bool   TexturaEsAdjunto(size_t);  bool TexturaEscribe(size_t);
//   bool   TransitsTexturas();             // los Transit de texturas de CommitBindings con el modo activo: true = pidio
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Libs::Graphics::Mt::BackendMt {

// Lo que la prevalidacion de una draw devuelve: si termina (m.termina: la serie no la grabaria) y los recursos (imagenes y
// buferes, con un id unico entre los dos) que su materializacion toca, con `asegurado` (ver arriba).
struct UsoRecurso {
	uint64_t id        = 0;
	bool     asegurado = false;
	bool     adjunto   = false; // (no asegurado, pero repetible entre adjuntos: ver la regla de backendMt.h)
};
struct Prevalidacion {
	bool                    termina = false;
	std::vector<UsoRecurso> usos;
	void                    Limpia() {
                           termina = false;
                           usos.clear();
	}
};

} // namespace Libs::Graphics::Mt::BackendMt

namespace Libs::Graphics::Mt::PrevalidaNucleo {

// (SOLO controles de la prueba; en el emulador todo false)
struct Controles {
	bool adjunto_asegurado   = false; // I-1 roto
	bool escritura_asegurada = false; // I-2 roto
};

template <class F>
void Prevalida(F& f, BackendMt::Prevalidacion& out, const Controles& ctl = {}) {
	if (f.TerminaPrevisto()) {
		out.termina = true;
		return;
	}
	if (f.Eventos()) return;
	for (size_t i = 0; i < f.NumBuferes(); ++i) {
		uint64_t id = 0;
		if (f.Bufer(i, id)) return;
		out.usos.push_back({id, !f.BuferEscribe(i), false});
	}
	for (size_t i = 0; i < f.NumAdjuntos(); ++i) {
		if (f.AdjuntoPide(i)) return;
		out.usos.push_back({f.AdjuntoId(i), ctl.adjunto_asegurado, !ctl.adjunto_asegurado});
	}
	for (size_t i = 0; i < f.NumTexturas(); ++i) {
		if (f.TexturaEsAdjunto(i)) {
			(void)Prohibido::Necesita(Prohibido::Punto::Otro);
			return;
		}
		if (f.TexturaPide(i)) return;
		out.usos.push_back({f.TexturaId(i), ctl.escritura_asegurada || !f.TexturaEscribe(i), false});
	}
	(void)f.TransitsTexturas();
}

} // namespace Libs::Graphics::Mt::PrevalidaNucleo

#endif
