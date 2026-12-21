#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (vram-cache) KYTY_VRAM_CACHE (encendido por defecto; =0 sin la linea): linea [vram-cache] cada 10 s con lo que hay en la
// cache de texturas del emulador, por clase, por edad y lo que cada mecanismo ha soltado. Solo mira: no cambia nada.
// Log 20261221-125542-559 (4K DLSS calidad, 16 min, build 88eeae58b): el pool de streaming del juego a 3072 MiB y su
// streaming usando 2,8-3,07 GB, pero las texturas comprimidas del emulador en 2,3-5,4 GB y el resto de imagenes plano en
// 3,5-3,7 GB; "cercanas 8 GB, lejanas 0". La linea de antes no decia QUE son esas cercanas.
// GHIDRA: la pasada de presupuesto del streamer (Ghidra FUN_00bc9d80 = eboot+0xac9d80; la orden de 0xbcc070 es solo una
// ordenacion) quita a cada textura los mips POR ENCIMA del que pide y sube el BASE_LEVEL de su T#; la textura sigue viva
// con sus mips pequenos. El TextureArrayManager (FUN_00bc4f10 -> FUN_00bc4e00 -> FUN_00a01110) suelta capas de un array
// llamando a FUN_008f9f70 modo 2 sobre base + capa * tamano_de_capa (x6 si es cubo).
// En el emulador la imagen de Vulkan se crea con TODA la cadena de mips (textureCache: "sampled from level 3, which of a
// 4096x4096 BC texture is 0.4 of its 21 MiB"): lo que el juego suelta de una textura viva no baja nada en la VRAM. Esta
// linea mide ese desperdicio exacto ("mips que el juego no tiene"): los bytes de los niveles por debajo del BASE_LEVEL
// mas bajo de las vistas de cada textura que solo se muestrea.
// Puro (sin Vulkan) para simularlo: tests/VramCacheTests.cpp.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VramCache {

inline bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VRAM_CACHE");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}

constexpr uint64_t NearTicks = 120; // como VramProp::NearTicks: usada en los ultimos ~2 s
constexpr uint64_t MidTicks  = 780; // ~13 s: hasta donde el colector, sobre el tope, aun no llega

enum Kind : uint32_t {
	KindBc = 0,      // textura comprimida (BC) que el juego solo muestrea
	KindColor,       // textura sin comprimir que solo se muestrea
	KindArray,       // array de capas del juego (TextureArrayManager): 1 nivel, varias capas, >= 256 MiB
	KindTarget,      // render target / salida de video
	KindDepth,       // profundidad
	KindStorage,     // imagen que un shader escribe (storage)
	KindGpuWritten,  // otra escrita por la GPU (copia, resolve)
	KindCount
};

inline const char* KindName(uint32_t kind) {
	static constexpr std::array<const char*, KindCount> names {"comprimidas", "sin comprimir", "arrays del juego",
	                                                            "render targets", "profundidad", "storage", "escritas por GPU"};
	return kind < KindCount ? names[kind] : "?";
}

struct ImageFacts {
	uint64_t bytes          = 0; // lo que ocupa en video (asignacion de VMA)
	uint64_t guest_size     = 0; // bytes del juego (info.data.size)
	bool     registered     = true;
	bool     texture        = false;
	bool     render_target  = false; // o video_out
	bool     depth          = false;
	bool     storage        = false;
	bool     gpu_modified   = false;
	bool     block          = false; // BC
	bool     array_pool     = false; // 1 nivel, varias capas, >= 256 MiB
	bool     alias          = false; // otra imagen ve la misma memoria del juego
	bool     vaiven_held    = false; // tiene plazo del vaiven (vram-vaiven): cuenta si ya no es cercana
	uint64_t last_use       = 0;     // tick del LRU
	uint32_t levels         = 1;
	uint32_t min_base       = UINT32_MAX; // BASE_LEVEL mas bajo de sus vistas (UINT32_MAX: sin vistas)
	uint32_t max_base       = UINT32_MAX; // y el mas alto
	std::array<uint64_t, 16> level_bytes {}; // bytes del juego de cada nivel (mip_layout[l].size)
};

inline uint32_t Classify(const ImageFacts& f) {
	if (f.depth) return KindDepth;
	if (f.render_target) return KindTarget;
	if (f.storage) return KindStorage;
	if (f.gpu_modified) return KindGpuWritten;
	if (f.array_pool) return KindArray;
	return f.block ? KindBc : KindColor;
}

// Bytes de video de los niveles por debajo de `base` (los mips grandes que la vista no muestrea), en proporcion a lo que
// la imagen ocupa en video. 0 si no aplica: escrita por la GPU (su contenido solo esta en la GPU), target, storage,
// profundidad, sin vistas, un solo nivel o base 0.
inline uint64_t HighLevelBytes(const ImageFacts& f, uint32_t base) {
	const uint32_t kind = Classify(f);
	if ((kind != KindBc && kind != KindColor) || base == 0 || base == UINT32_MAX || f.levels <= 1 || f.guest_size == 0)
		return 0;
	const uint32_t upto  = base < f.levels ? base : f.levels - 1; // (una vista siempre deja su ultimo nivel)
	uint64_t       guest = 0;
	for (uint32_t l = 0; l < upto && l < f.level_bytes.size(); ++l) guest += f.level_bytes[l];
	if (guest >= f.guest_size) return 0; // (malformado: nunca todo)
	// guest / guest_size de la asignacion (en double: sin desbordar y exacto a unos bytes; MSVC no tiene __int128).
	const auto out = static_cast<uint64_t>(static_cast<double>(f.bytes) * (static_cast<double>(guest) / static_cast<double>(f.guest_size)));
	return out < f.bytes ? out : f.bytes - 1;
}

struct Totals {
	std::array<uint64_t, KindCount> kind_bytes {};
	std::array<uint32_t, KindCount> kind_count {};
	uint64_t age_near = 0, age_mid = 0, age_old = 0; // por edad: < 2 s, 2-13 s, > 13 s
	uint64_t vaiven = 0, alias = 0, unregistered = 0;
	uint64_t high_min = 0, high_max = 0; // mips que el juego no tiene: por la vista mas baja (seguro) y por la mas alta
	uint32_t high_count = 0;
	uint64_t total = 0;
};

inline void Add(Totals& t, const ImageFacts& f, uint64_t tick) {
	const uint32_t kind = Classify(f);
	t.kind_bytes[kind] += f.bytes;
	t.kind_count[kind]++;
	t.total += f.bytes;
	const uint64_t age = tick > f.last_use ? tick - f.last_use : 0;
	if (age < NearTicks) t.age_near += f.bytes;
	else if (age < MidTicks) t.age_mid += f.bytes;
	else t.age_old += f.bytes;
	if (f.vaiven_held && age >= NearTicks) t.vaiven += f.bytes; // (solo las que sin el plazo ya podrian salir)
	if (f.alias) t.alias += f.bytes;
	if (!f.registered) t.unregistered += f.bytes;
	const uint64_t lo = HighLevelBytes(f, f.min_base);
	if (lo != 0) {
		t.high_min += lo;
		t.high_count++;
	}
	t.high_max += HighLevelBytes(f, f.max_base);
}

// Lo soltado por cada mecanismo (bytes, desde el inicio).
enum Freed : uint32_t { FreedStale = 0, FreedFar, FreedWorld, FreedUnmap, FreedPool, FreedCount };

inline const char* FreedName(uint32_t m) {
	static constexpr std::array<const char*, FreedCount> names {"sin uso (retiro)", "lejanas (tope)", "mundo anterior",
	                                                            "memoria soltada por el juego", "pool de imagenes"};
	return m < FreedCount ? names[m] : "?";
}

inline int Format(char* out, size_t cap, const Totals& t, const std::array<uint64_t, FreedCount>& freed) {
	const auto mib = [](uint64_t b) { return static_cast<unsigned long long>(b >> 20u); };
	int        n   = std::snprintf(out, cap, "[vram-cache] %llu MiB en la cache:", mib(t.total));
	for (uint32_t k = 0; k < KindCount && n > 0 && static_cast<size_t>(n) < cap; ++k)
		n += std::snprintf(out + n, cap - n, "%s %s %llu MiB (%u)", k == 0 ? "" : ",", KindName(k), mib(t.kind_bytes[k]),
		                   t.kind_count[k]);
	if (n > 0 && static_cast<size_t>(n) < cap)
		n += std::snprintf(out + n, cap - n,
		                   " | por uso: <2 s %llu, 2-13 s %llu, >13 s %llu MiB | con plazo del vaiven %llu, alias %llu, sin registrar "
		                   "%llu MiB | mips que el juego no tiene (niveles bajo el BASE_LEVEL de sus vistas): %llu MiB en %u "
		                   "texturas (por la vista mas alta %llu MiB) | soltado:",
		                   mib(t.age_near), mib(t.age_mid), mib(t.age_old), mib(t.vaiven), mib(t.alias), mib(t.unregistered),
		                   mib(t.high_min), t.high_count, mib(t.high_max));
	for (uint32_t m = 0; m < FreedCount && n > 0 && static_cast<size_t>(n) < cap; ++m)
		n += std::snprintf(out + n, cap - n, "%s %s %llu MiB", m == 0 ? "" : ",", FreedName(m), mib(freed[m]));
	return n;
}

} // namespace VramCache
