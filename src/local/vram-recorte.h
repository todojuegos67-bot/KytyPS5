#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (vram-recorte) KYTY_VRAM_RECORTE (encendido por defecto; =0 identico a antes): IMAGENES RECORTADAS. Una textura que el
// juego solo muestrea desde un BASE_LEVEL > 0 se crea en Vulkan solo con los niveles [base .. ultimo]: el nivel 0 de la
// imagen de Vulkan es el nivel `recorte` del juego. Los mips grandes que el juego no tiene (aun no cargados, o soltados por
// su streamer) no ocupan memoria de video.
//
// CAUSA (log 20261221-125542-559, 4K DLSS calidad, 16 min, build 88eeae58b): el pool de streaming del juego usaba 2,8-3,07
// GB y las texturas comprimidas del emulador 2,3-5,4 GB. textureCache creaba cada imagen de muestreo con TODA la cadena de
// mips desde el nivel 0 ("sampled from level 3, which of a 4096x4096 BC texture is 0.4 of its 21 MiB").
// GHIDRA (Ghidra = eboot + 0x100000):
//  - CTexture::SetCurrentStreamingChunk (Ghidra 0xa01330, eboot+0x901330; cadena "void CTexture::SetCurrentStreamingChunk
//    (int)" de PS5CTexture.cpp): las partes de una textura estan en [tex+0x70] (0x48 bytes cada una: +4 tamano, +8
//    desplazamiento), la actual en [tex+0xb8], la memoria en [tex+0x98] (la misma direccion siempre: el T# no cambia de
//    direccion). Subir de parte compromete (FUN_008f9f70 modo 0) y copia (memcpy FUN_01f73d00) los bytes de la parte
//    nueva; bajar descompromete (modo 2) desde el final de la parte nueva hasta el final de la vieja: los mips grandes
//    estan AL FINAL de la memoria de la textura y son lo que se suelta.
//  - La pasada de presupuesto del streamer (Ghidra FUN_00bc9d80 = eboot+0xac9d80) compara el tamano actual de cada textura
//    (FUN_00a01200: [tex+0x27c]) con el de la parte pedida (FUN_00a015e0: desplazamiento + tamano de la parte, redondeado
//    a 64 KiB) y marca en dos mapas de bits las que bajan (0x284028) y las que suben (0x282028).
//  => la textura sigue viva con la misma direccion y el juego sube el BASE_LEVEL de su T#; los bytes de un nivel que vuelve
//     a pedir los acaba de copiar el streamer en su memoria (una escritura de la CPU que el emulador ve).
//
// REGLAS (todo bajo el m_lock de la cache, hilo de la GPU):
//  - Al crear (FindImage, solo muestreo): recorte = BASE_LEVEL de la vista (o el mas bajo pedido en los ultimos 30 s para
//    esa direccion, el que sea menor), si deja fuera al menos MinSave bytes. Solo texturas 2D de una capa, varios niveles,
//    una muestra, sin profundidad, metadatos ni estencil, sin bufer de la GPU encima, sin textura-final ni offload.
//  - Una vista que pide un nivel por debajo del recorte (el juego bajo el BASE_LEVEL: el streamer acaba de copiar ese
//    nivel) o cualquier uso que no sea muestreo (objetivo, storage, copia, solape con otra imagen) suelta la imagen
//    recortada y la busqueda la rehace en el acto desde la memoria del juego (la misma subida que hoy hace el emulador al
//    llegar el nivel nuevo, mas los niveles pequenos: como mucho 1/3 de lo que ya sube). Nunca se muestrea un nivel que
//    no tiene (0 muestras de nivel equivocado) ni se ve negro: la subida va en el mismo comando, antes del dibujo.
//  - Bajar el recorte (el juego subio el BASE_LEVEL y lo mantiene): cada 10 s, si en las DOS ventanas de 10 s anteriores
//    ninguna vista pidio un nivel por debajo de m > recorte, la imagen se suelta y se rehace con recorte m. Histeresis:
//    nunca a los 20 s de crearse, nunca a los 60 s de haber tenido que rehacerse hacia arriba, solo si lo que hay que
//    volver a subir (niveles [m, ultimo]) no pasa de 4 MiB, y como mucho 4 MiB de eso por fotograma (sin tirones).
//  - La imagen recortada nunca se descarga, copia ni escribe (no es de la GPU: la memoria del juego es la que manda).
// Linea [vram-recorte] cada 10 s.
// Puro (sin Vulkan) para simularlo: tests/VramRecorteTests.cpp; las traducciones de niveles las usan image.cpp e
// imageView.cpp tal cual (la prueba de Vulkan real: tests/VramRecorteVkSim.cpp, lavapipe).

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <unordered_map>
#include <unordered_set>

namespace VramRecorte {

inline bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VRAM_RECORTE");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[vram-recorte] %s (KYTY_VRAM_RECORTE=%s)\n",
		            r ? "ENCENDIDO: las texturas que el juego muestrea desde un BASE_LEVEL > 0 se crean sin los mips de encima"
		              : "apagado (como antes)",
		            v != nullptr ? v : "sin poner");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

constexpr uint64_t MinSave       = uint64_t {256} << 10u; // no merece la pena por menos (ni el rehacer)
constexpr uint64_t WindowMs      = 10000;                 // ventana de las vistas (y la linea)
constexpr uint64_t MinAgeMs      = 20000;                 // nunca se baja una imagen de menos de 20 s
constexpr uint64_t DownHoldMs    = 60000;                 // ni a los 60 s de haberla rehecho hacia arriba
constexpr uint64_t FloorKeepMs   = 30000;                 // el nivel mas bajo pedido por una direccion se recuerda 30 s
constexpr uint64_t ForgetMs      = 300000;                // el historial de una direccion se olvida a los 5 min
constexpr uint64_t DownBytesPerFrame = uint64_t {4} << 20u; // niveles que volver a subir por fotograma al bajar
constexpr uint8_t  NoView        = 0xff;                  // ventana sin vistas
constexpr uint32_t MaxLevels     = 16;

// Bytes del juego de los niveles por debajo de `trim` que NO comparten bytes con los de [trim, levels): lo que no ocupa
// la imagen recortada (la union de los rangos de los niveles que se quedan, restada del total). Los niveles de la cola de
// mips comparten un bloque: los que se quedan lo cuentan entero.
inline uint64_t DroppedBytes(const uint64_t* offsets, const uint64_t* sizes, uint32_t levels, uint32_t trim, uint64_t total) {
	if (trim == 0 || levels == 0 || trim >= levels || levels > MaxLevels || total == 0) return 0;
	std::array<std::pair<uint64_t, uint64_t>, MaxLevels> kept {};
	uint32_t n = 0;
	for (uint32_t l = trim; l < levels; ++l) {
		if (sizes[l] == 0) continue;
		const uint64_t b = std::min(offsets[l], total);
		const uint64_t e = std::min(offsets[l] + sizes[l], total);
		if (b < e) kept[n++] = {b, e};
	}
	if (n == 0) return 0; // (malformado: nada que se quede, no se recorta)
	std::sort(kept.begin(), kept.begin() + n);
	uint64_t len = 0, cur_b = kept[0].first, cur_e = kept[0].second;
	for (uint32_t i = 1; i < n; ++i) {
		if (kept[i].first <= cur_e) cur_e = std::max(cur_e, kept[i].second);
		else {
			len += cur_e - cur_b;
			cur_b = kept[i].first;
			cur_e = kept[i].second;
		}
	}
	len += cur_e - cur_b;
	return len >= total ? 0 : total - len;
}

// Lo que se recuerda de una direccion (las imagenes van y vienen; esto no).
struct Hist {
	uint64_t size     = 0;          // tamano de la textura (si cambia, otra textura)
	uint8_t  floor    = NoView;     // nivel mas bajo pedido por sus vistas
	uint64_t floor_ms = 0;
	uint64_t up_ms    = 0;          // ultima vez que se tuvo que rehacer hacia arriba (0: nunca)
	uint64_t down_ms  = 0;          // se solto para bajarla a `floor` (0: no esta en ello)
	uint64_t last_ms  = 0;
};

// Recorte al crear: el BASE_LEVEL de la vista que la crea, o el nivel mas bajo que esa direccion pidio en los ultimos
// FloorKeepMs si es menor; 0 si lo que deja fuera no llega a MinSave.
inline uint32_t TrimForCreate(uint32_t levels, uint32_t base, const Hist* hist, uint64_t now_ms, const uint64_t* offsets,
                              const uint64_t* sizes, uint64_t total) {
	if (levels < 2 || levels > MaxLevels || base == 0) return 0;
	uint32_t t = std::min(base, levels - 1);
	if (hist != nullptr && hist->floor != NoView && now_ms - hist->floor_ms < FloorKeepMs) t = std::min<uint32_t>(t, hist->floor);
	if (t == 0) return 0;
	return DroppedBytes(offsets, sizes, levels, t, total) >= MinSave ? t : 0;
}

// Hay que rehacer (o soltar) la imagen: un uso que no es muestreo, o una vista que empieza por debajo del recorte.
inline bool MustRebuild(uint32_t trim, bool texture, uint32_t view_base) {
	return trim != 0 && (!texture || view_base < trim);
}

// Bajar el recorte: el nivel mas bajo pedido en las dos ventanas (ninguna vacia) por encima del recorte, lo que deja de mas
// fuera al menos MinSave, la imagen con MinAgeMs y sin rehacerse hacia arriba en DownHoldMs. 0: no.
inline uint32_t DownTo(uint32_t trim, uint8_t min_cur, uint8_t min_prev, uint64_t age_ms, uint64_t now_ms, const Hist* hist,
                       uint32_t levels, const uint64_t* offsets, const uint64_t* sizes, uint64_t total) {
	if (min_cur == NoView || min_prev == NoView || levels < 2 || levels > MaxLevels || age_ms < MinAgeMs) return 0;
	if (hist != nullptr && hist->up_ms != 0 && now_ms - hist->up_ms < DownHoldMs) return 0;
	const uint32_t m = std::min<uint32_t>(std::min(min_cur, min_prev), levels - 1);
	if (m <= trim) return 0;
	const uint64_t now_dropped = DroppedBytes(offsets, sizes, levels, trim, total);
	const uint64_t new_dropped = DroppedBytes(offsets, sizes, levels, m, total);
	// (Lo que hay que volver a subir, sus niveles [m, levels), cabe en el reparto de un fotograma: sin tirones.)
	return new_dropped >= now_dropped + MinSave && total - new_dropped <= DownBytesPerFrame ? m : 0;
}

// Un uso de una imagen recortada que no deberia ocurrir (descarga, copia, objetivo, nivel que no tiene): se cuenta (la
// linea lo da: debe ser 0) y las 16 primeras salen en el log.
inline std::atomic<uint64_t> g_errors {0};
inline void Error(const char* what, uint64_t address, uint32_t trim, uint32_t level) {
	const auto n = g_errors.fetch_add(1, std::memory_order_relaxed) + 1;
	if (n <= 16) {
		std::printf("[vram-recorte] ERROR %llu: %s addr=0x%llx recorte=%u nivel=%u\n", static_cast<unsigned long long>(n), what,
		            static_cast<unsigned long long>(address), trim, level);
		std::fflush(stdout);
	}
}

// --- Traducciones de niveles (las usan image.cpp e imageView.cpp tal cual) ---

// Nivel de Vulkan de un nivel del juego; false si la imagen no lo tiene.
inline bool VkLevel(uint32_t guest_level, uint32_t trim, uint32_t vk_levels, uint32_t& out) {
	if (guest_level < trim || guest_level - trim >= vk_levels) return false;
	out = guest_level - trim;
	return true;
}

// Una copia por niveles (subida o descarga): las de niveles que la imagen no tiene fuera, las demas a su nivel de Vulkan.
// Devuelve cuantas quedan en `out` (que puede ser `in`).
template <typename Copy>
inline size_t MapCopies(const Copy* in, size_t count, uint32_t trim, uint32_t vk_levels, Copy* out) {
	size_t n = 0;
	for (size_t i = 0; i < count; ++i) {
		uint32_t level = 0;
		if (!VkLevel(in[i].imageSubresource.mipLevel, trim, vk_levels, level)) continue;
		out[n]                           = in[i];
		out[n].imageSubresource.mipLevel = level;
		++n;
	}
	return n;
}

// --- Estado de la cache (bajo su m_lock) ---

struct Stats {
	uint64_t created = 0, created_bytes = 0;     // imagenes creadas recortadas (y bytes del juego que no se crearon)
	uint64_t up = 0, down = 0, conflicts = 0;    // rehechas hacia arriba, bajadas, sueltas por otro uso
	uint64_t errors = 0;                         // usos de un nivel que no esta (deben ser 0)
	double   max_up_ms = 0, w_max_up_ms = 0;     // lo mas que tardo un rehacer (soltar + crear + subir)
	uint64_t w_up = 0, w_down = 0, w_created = 0, w_conflicts = 0;
};

struct State {
	std::unordered_map<uint64_t, Hist> hist;     // direccion -> historial
	std::unordered_set<uint64_t>       no_trim;  // direcciones que otro uso necesita enteras (nunca mas recortadas)
	Stats                              stats;
	uint64_t                           window_ms = 0, line_ms = 0;
	std::array<uint64_t, 512>          pending {}; // (las ids empaquetadas por bajar, de la ventana)
	std::array<uint32_t, 512>          pending_bytes {}; // (y lo que cada una volvera a subir)
	uint32_t                           pending_n = 0, pending_at = 0;

	Hist* Find(uint64_t address, uint64_t size) {
		const auto it = hist.find(address);
		return it == hist.end() || it->second.size != size ? nullptr : &it->second;
	}
	Hist& Get(uint64_t address, uint64_t size, uint64_t now_ms) {
		auto& h = hist[address];
		if (h.size != size) h = Hist {size};
		h.last_ms = now_ms;
		return h;
	}
	// Una vista de la direccion pidio `base`.
	void NoteView(uint64_t address, uint64_t size, uint32_t base, uint64_t now_ms) {
		auto& h = Get(address, size, now_ms);
		if (h.floor == NoView || now_ms - h.floor_ms >= FloorKeepMs || base <= h.floor) {
			h.floor    = static_cast<uint8_t>(std::min<uint32_t>(base, NoView - 1));
			h.floor_ms = now_ms;
		}
	}
	void NoteUp(uint64_t address, uint64_t size, uint32_t base, uint64_t now_ms) {
		NoteView(address, size, base, now_ms);
		Get(address, size, now_ms).up_ms = now_ms;
	}
	// La pasada apunto la textura para bajarla a `to`.
	void NoteDown(uint64_t address, uint64_t size, uint32_t to, uint64_t now_ms) {
		auto& h    = Get(address, size, now_ms);
		h.floor    = static_cast<uint8_t>(std::min<uint32_t>(to, NoView - 1));
		h.floor_ms = now_ms;
		h.down_ms  = now_ms;
	}
	// Se creo la imagen de la direccion con `trim` para una vista de `base`. Si se habia soltado para bajarla y la vista no
	// pide menos que eso pero no se recorto hasta ahi (alguna regla de la creacion no la deja), no se vuelve a bajar nunca:
	// sin esto se soltaria y se rehaceria igual cada 30 s (un vaiven).
	void NoteMade(uint64_t address, uint64_t size, uint32_t base, uint32_t trim, uint64_t now_ms) {
		Hist* h = Find(address, size);
		if (h == nullptr || h->down_ms == 0) return;
		if (now_ms - h->down_ms < FloorKeepMs && h->floor != NoView && base >= h->floor && trim < h->floor) NoConflict(address);
		h->down_ms = 0;
	}
	void NoConflict(uint64_t address) {
		if (no_trim.size() >= 65536) no_trim.clear();
		no_trim.insert(address);
	}
	[[nodiscard]] bool Refused(uint64_t address) const { return no_trim.contains(address); }
	void Prune(uint64_t now_ms) {
		for (auto it = hist.begin(); it != hist.end();) it = now_ms - it->second.last_ms >= ForgetMs ? hist.erase(it) : std::next(it);
	}
};

// La linea de cada 10 s. live: imagenes recortadas vivas; saved: bytes del juego de sus niveles no creados.
inline int Format(char* out, size_t cap, const Stats& s, uint64_t live, uint64_t saved, uint64_t live_bytes, uint32_t pending) {
	const auto mib = [](uint64_t b) { return static_cast<unsigned long long>(b >> 20u); };
	return std::snprintf(out, cap,
	                     "[vram-recorte] %llu texturas recortadas vivas: %llu MiB que no se crean (ocupan %llu MiB) | "
	                     "10 s: creadas %llu, rehechas arriba %llu (max %.2f ms), bajadas %llu, sueltas por otro uso %llu | "
	                     "total: creadas %llu, arriba %llu (max %.2f ms), bajadas %llu, otro uso %llu, por bajar %u | "
	                     "niveles equivocados %llu (debe ser 0)",
	                     static_cast<unsigned long long>(live), mib(saved), mib(live_bytes),
	                     static_cast<unsigned long long>(s.w_created), static_cast<unsigned long long>(s.w_up), s.w_max_up_ms,
	                     static_cast<unsigned long long>(s.w_down), static_cast<unsigned long long>(s.w_conflicts),
	                     static_cast<unsigned long long>(s.created), static_cast<unsigned long long>(s.up), s.max_up_ms,
	                     static_cast<unsigned long long>(s.down), static_cast<unsigned long long>(s.conflicts), pending,
	                     static_cast<unsigned long long>(s.errors));
}

} // namespace VramRecorte
