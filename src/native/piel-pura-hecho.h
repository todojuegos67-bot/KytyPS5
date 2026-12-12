// (piel-pura, 12-09) API "skinning nativo hecho" para las sombras (rn-sombras-puras.cpp y quien lo necesite).
// La implementa src/graphics/host_gpu/renderer/pielPura.inc (KYTY_PIEL_PURA=2).
//
// Que es: cada dispatch de skinning del juego (cs_4c68b8a405db2693, 7 V#, y cs_abf2e4efdcec565c, 10 V# con mezcla de
// formas) que el renderer hace con su compute PROPIO (no el emulador) se apunta aqui con la base de su salida de
// POSICION, que es la base48 del V# en const+0x50 = *(submalla+0x38)+0x30 (+k*0x60), es decir, el bufer de vertices
// ya deformado que leen los draws de esa submalla. La del marco tangente es const+0x70 (*(sub+0x38)+0x68).
//
// Uso desde las sombras:
//   PielPuraHechoInfo i;
//   if (PielPuraHecho(base_pos, &i) && i.fotograma == PielPuraFotogramaRender()) -> esta submalla ya tiene su skinning
//   nativo del fotograma en curso del render: la sombra puede leer esa salida sin pedir nada al juego.
// Los dispatches que siguen yendo al emulador (o el 1/64 muestreado con KYTY_PIEL_PURA_VERIFICAR=1) NO se apuntan.
// Sin candados: escribe solo el hilo de render (atomicos); se puede leer desde cualquier hilo. fotograma = numero de
// fotograma del render + 1 (0 = nunca). Tabla de 8192 entradas, las de hace > 8 fotogramas se reutilizan.
#pragma once
#include <cstdint>

struct PielPuraHechoInfo {
	uint64_t fotograma = 0; // (FrameNumber() del render + 1 en que se hizo el ultimo dispatch nativo)
	uint64_t base_tan  = 0; // (base48 de la salida del marco tangente, const+0x70)
	uint32_t nverts    = 0;
};

// (enlace) Definidas en pielPura.inc, que se incluye dentro de namespace Libs::Graphics (renderCompute.cpp): se
// declaran ahi y se traen al ambito global para quien las usa sin calificar.
namespace Libs::Graphics {
// true si la submalla cuya salida de posicion empieza en base_pos_salida tuvo skinning nativo (alguna vez reciente).
bool PielPuraHecho(uint64_t base_pos_salida, PielPuraHechoInfo* out);
// Fotograma actual del render (+1), el mismo reloj que PielPuraHechoInfo::fotograma.
uint64_t PielPuraFotogramaRender();
// (12-10zb, hilo del juego) publica YA en piel-sombras la salida de skinning [base, base+bytes) con el bufer REGISTRADO
// de la cache que la cubre (ObtainBuffer como el draw del juego si murio), lo mismo que ResolverPedidas kObtener pero
// en este fotograma. Cerrojo del render acotado a max_ns. true: publicada.
bool PielPuraObtenerSalida(uint64_t base, uint64_t bytes, uint64_t max_ns);
// (12-10zd) true si ya hay hilo de render conocido (PielPuraResolverEnRender puede servir).
bool PielPuraRenderListo();
// (12-10zd, SOLO HILO DE RENDER, al ejecutar la lista de sombras en su ancla de la DCB) lo que leeria AHI el draw del juego:
// ObtainBuffer(base, bytes) (sube lo que la CPU tenga modificado, como el draw) y el bufer REGISTRADO de la cache que cubre
// el rango, donde el compute de skinning de ESTE fotograma (antes en la DCB) ya escribio la pose. Lo publica en
// piel-sombras (Alta: los fotogramas siguientes lo encuentra el hilo del juego) y lo FIJA (ficha = handle; Soltar al
// reciclar la lista). true: buf/off listos. Sin cerrojo de otro hilo: lo toma el dueno (este hilo) de forma recursiva.
bool PielPuraResolverEnRender(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off);
// (12-10zf) contadores de PielPuraResolverEnRender: 0 sin contexto, 1 sin bufer, 2 no cubre, 3 sin alinear, 4 (ok) bufer de
// ObtainBuffer no registrado, 5 (ok) rango con bytes de la CPU.
uint64_t PielPuraResolverMotivo(int i);
// (12-11f, SOLO HILO DE RENDER) como PielPuraResolverEnRender pero SIN Alta en piel-sombras (mallas estaticas: vertices o
// indices): el VkBuffer de la cache que leeria ahi el draw del juego (ObtainBuffer), fijado. true: buf/off listos.
bool PielPuraResolverCache(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off);
// (12-12 F1 GPU-driven) igual + direccion de dispositivo del rango (0: el bufer no la tiene).
bool PielPuraResolverCacheBda(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off, uint64_t* bda, bool sello = false);
// (12-12 F3) contadores del sello: 0 acierto, 1 nuevo, 2 epoca, 3 CPU escribio, 4 id muerto/distinto, 5 no registrado,
// 6 epoca de CPU no probable, 7 CPU sucia.
uint64_t PielPuraSelloMotivo(int i);
} // namespace Libs::Graphics
using Libs::Graphics::PielPuraFotogramaRender;
using Libs::Graphics::PielPuraHecho;
using Libs::Graphics::PielPuraObtenerSalida;
using Libs::Graphics::PielPuraResolverCache;
using Libs::Graphics::PielPuraResolverCacheBda;
using Libs::Graphics::PielPuraSelloMotivo;
using Libs::Graphics::PielPuraRenderListo;
using Libs::Graphics::PielPuraResolverEnRender;
using Libs::Graphics::PielPuraResolverMotivo;
