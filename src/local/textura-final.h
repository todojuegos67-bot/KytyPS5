#pragma once
// (textura-final, 12-21) UNA SOLA COPIA de las texturas del streaming (idea de VODKA: skuza-oss/vodka, crates/larp-gpu/src/
// streamed.rs placed/give_up, finals.rs y LARP_STREAMED_FINAL_CHECK, GPL-3; adaptado a Kyty).
//
// QUE HACE. El streamer de texturas del juego (CTexture::SetCurrentStreamingChunk, 01.007.000 eboot+0x901330, Ghidra)
// copia cada parte de una textura en su memoria (memcpy en eboot+0x901459: destino [textura+0x98] + [parte+8], bytes
// [parte+4]) y la GPU la sube a su imagen. Desde entonces el juego no vuelve a leer ni escribir esos bytes por la CPU
// (solo la GPU los muestrea, por el T#) hasta que suelta esa parte: al bajar de detalle (el mismo SetCurrentStreamingChunk
// con una parte menor, que la descompromete por FUN_008f9f70 modo 2), al liberar el bloque o al desmapear. En la PS5 esa
// memoria ES la de video; aqui son dos copias: la RAM del juego y la imagen de la GPU. Con KYTY_TEXTURA_FINAL=1 las
// paginas enteras de 4 KiB de cada parte ya subida pasan a ser "finales": su contenido se devuelve a Windows
// (DiscardVirtualMemory; si lo rechaza, MEM_RESET; si no, el descarte por la vista de respaldo) y se quedan
// comprometidas, con la misma vigilancia de escritura del emulador. Lo que quede en la GPU es la unica copia.
//
// POR QUE NO REPITE LAS TEXTURAS NEGRAS DE texture-offload.h (#5, #157, #159). Aquella soltaba texturas cualesquiera y
// las DEVOLVIA al tocarlas (descarga de la GPU en el hilo de render). Lo que fallaba no lo veian sus contadores:
//  - las paginas guard son de un solo disparo: el primer hilo que tocaba una pagina soltada quitaba la guarda y los
//    demas hilos del juego leian los ceros antes de que volviera (f2ecf299, 8de5e402, d8f99391: "a texture-offloaded
//    page's zeros"; los PCs de 16 GB llevaban guardas por defecto);
//  - un toque desde un hilo que no podia esperar al de render (trabajador de subidas, trabajo diferido, grabador) era un
//    fallo: leia ceros y se restauraba despues (texture-offload.h, cabecera);
//  - la GPU no falla al leer: un bufer creado despues encima (lecturas BDA, fallos de la tabla de paginas de la GPU) o una
//    imagen nueva encima subian ceros sin ningun fallo de pagina que avisara;
//  - el recolector retiraba la imagen (20 s sin uso) y la siguiente vista la rehacia desde la RAM.
// Aqui no se devuelve nada nunca, y por eso nada puede necesitar esos bytes: 1) solo partes que el juego copio por el
// streamer, nunca otra memoria; 2) solo si hay UNA imagen encima, de muestreo (sin escritura de GPU, objetivo, ni
// alias), limpia en ese rango, vigilada, sin bufer encima y sin alias de memoria directa; 3) la imagen queda fijada: el
// recolector no la retira (la memoria del juego ya acota cuanta hay: su pool de streaming); 4) el redondeo de una
// escritura vecina (granulos de 1 MiB) no puede marcar sucio un rango final (TryInvalidatePartial lo resta); 5) cualquier
// evento que cambie esa memoria lo termina antes de que ocurra (liberar, desmapear, bajar de detalle, reaplicar, escribir
// la CPU o el emulador); 6) antes de descartar se espera a que la GPU haya ejecutado la subida y a que las subidas
// asincronas del rango acaben, y una segunda suma de verificacion tiene que coincidir con la primera; 7) cualquier camino
// que llegara a leer un rango ya descartado (imagen retirada o deja de vigilarse, imagen nueva encima, lectura del
// emulador) se CUENTA como perdida y PARA el modo para el resto de la sesion (linea [textura-final], debe ser 0).
//
// KYTY_TEXTURA_FINAL: 0 / sin poner = apagado (identico a antes: ni ganchos nuevos). 1 = descarta. 2 = comprobar: todo
// igual que 1 pero sin descartar ni fijar nada (solo cuenta lo que habria pasado: perdidas, lecturas, comprobaciones).
// Linea [textura-final] cada 30 s.

#include "textura-final-registro.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

namespace TexturaFinal {

enum class Modo : uint8_t { Apagado = 0, Descartar = 1, Comprobar = 2 };

Modo GetModo();
inline bool Activo() {
	return GetModo() != Modo::Apagado;
}

// Cotas de los rangos finales vivos (nunca se quedan cortas): el rechazo rapido de los ganchos sin mutex.
extern std::atomic<uint64_t> g_lo, g_hi;
// Parado tras una perdida (no se marcan rangos nuevos).
extern std::atomic<bool> g_parado;

inline bool PuedeSolapar(uint64_t addr, uint64_t size) {
	if (size == 0 || GetModo() == Modo::Apagado) return false;
	return addr < g_hi.load(std::memory_order_acquire) && addr + size > g_lo.load(std::memory_order_acquire);
}

// --- Ganchos del juego (hilos del juego) ---
// El apply del streamer copio `bytes` en `destino` (la parte `parte` de la textura `textura`).
void NotaApply(uint64_t destino, uint64_t bytes, uint64_t textura, int32_t parte);
// El streamer bajo la textura a la parte `parte` (las mayores se descomprometen).
void NotaBajada(uint64_t textura, int32_t parte);

// --- Terminar (cualquier hilo; sincrono: al volver, el trabajador ya no tocara ese rango) ---
void TerminarLento(uint64_t addr, uint64_t size, Causa causa);
inline void Terminar(uint64_t addr, uint64_t size, Causa causa) {
	if (PuedeSolapar(addr, size)) TerminarLento(addr, size, causa);
}

// --- Cache de texturas (bajo su m_lock) ---
// [b, e) menos los rangos finales (para marcar sucio). Los que tocan [escrito_b, escrito_e) (la escritura de verdad) se
// terminan antes (Causa::Escrito) y no se restan. False: nada que restar (`fuera` sin tocar: usar [b, e) entero).
bool RestarExcepto(uint64_t b, uint64_t e, uint64_t escrito_b, uint64_t escrito_e, Causa causa,
                   std::vector<std::pair<uint64_t, uint64_t>>& fuera);
// [addr, addr + size) toca rangos finales (modos 1 y 2): nada debe subirlo entero desde la RAM ni retirarlo.
bool TieneLento(uint64_t addr, uint64_t size);
inline bool Tiene(uint64_t addr, uint64_t size) {
	return PuedeSolapar(addr, size) && TieneLento(addr, size);
}
// La imagen `serial` sobre [addr, addr + size) se va (`colector`: por el recolector) o deja de vigilarse entera: sus
// rangos finales se terminan; si alguno estaba descartado es una perdida.
void ImagenSeVa(uint64_t addr, uint64_t size, uint64_t serial, const char* donde);
// Se registra la imagen `serial` sobre [addr, addr + size): si toca rangos finales de otra es un alias (perdida si
// estaban descartados: subira ceros).
void ImagenNueva(uint64_t addr, uint64_t size, uint64_t serial);
// Una lectura del emulador de [addr, addr + size) (subida de bufer, descarga...): sobre algo descartado es una perdida.
void LecturaLenta(uint64_t addr, uint64_t size, const char* quien);
inline void Lectura(uint64_t addr, uint64_t size, const char* quien) {
	if (PuedeSolapar(addr, size)) LecturaLenta(addr, size, quien);
}

// --- Hilo de la GPU, una vez por fotograma (GpuResourceManager::RunCollectors) ---
struct Candidato {
	uint64_t begin = 0, end = 0, textura = 0;
	int32_t  parte = 0;
	int64_t  ns    = 0;
};
// Las partes copiadas hace mas de lo que pide la espera (paginas enteras ya), hasta `max`.
void SacarPendientes(std::vector<Candidato>& fuera, size_t max);
// Un candidato descartado y por que (contadores de la linea: veces y bytes por motivo).
void Rechazar(const char* motivo, uint64_t bytes = 0);
// (12-21, ram-16gb) KYTY_TEXTURE_PREFIX (descriptors.cpp TexturePrefixEnabled: encendido salvo =0, con cualquier tarjeta
// desde 60cdfcaa4; antes, con menos de 12 GiB de video). Con el, la imagen de una textura del streaming es la de sus
// niveles DESDE el nivel base del T# (TextureFromLevel): cada parte que el juego sube hace una imagen NUEVA mayor sobre
// la misma memoria (ResolveOverlap "same-address-extent" no reutiliza la anterior), que se sube ENTERA desde la RAM, y
// cada bajada desmapea el final de la imagen (las de menos de 2 MiB se borran y se rehacen desde la RAM). O sea: con el
// prefijo la RAM de una parte ya subida SI se vuelve a leer (por el emulador, no por el juego), y descartarla dejaria
// ceros en la imagen siguiente (mips negros hasta que el juego vuelva a cargar la textura). Mientras no exista la
// sucesion entre imagenes (copia de GPU a GPU de los niveles comunes) o una imagen unica por textura (tex-nativa del fork
// antiguo), con el prefijo NO se marca ningun rango: se cuenta lo que seria apto ("apta-con-prefijo") y nada mas.
inline bool PrefijoEncendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TEXTURE_PREFIX");
		return v == nullptr || v[0] == '\0' || v[0] != '0';
	}();
	return on;
}
// (Bajo el m_lock de la cache de texturas, con la imagen comprobada) el candidato pasa a final.
bool Marcar(const Candidato& candidato, uint64_t serial, uint64_t imagen, uint64_t tick);
// El candidato no vale (se quita de los pendientes).
void Soltar(const Candidato& candidato);
// Las imagenes con rangos finales (id empaquetado, serial), sin repetir.
void Imagenes(std::vector<std::pair<uint64_t, uint64_t>>& fuera);
// Los rangos cuyo tick ya paso en la GPU (`libre(ctx, tick)`).
void GpuListos(bool (*libre)(void* ctx, uint64_t tick), void* ctx);
// La linea [textura-final] (cada 30 s) y el arranque del trabajador.
void Linea();

// Hora monotona en ns (para los candidatos).
int64_t AhoraNs();
// Perdidas contadas desde el arranque (la linea; el simulador).
uint64_t Perdidas();

} // namespace TexturaFinal
