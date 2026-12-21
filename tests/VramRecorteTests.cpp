// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-recorte) Prueba de las reglas de local/vram-recorte.h:
//   g++ -std=c++20 -O2 -I src tests/VramRecorteTests.cpp -o /tmp/vr && /tmp/vr
//   g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I src tests/VramRecorteTests.cpp -o /tmp/vra && /tmp/vra 2
// 1) DroppedBytes contra la cuenta byte a byte (mapa de bits) en millones de cadenas de mips al azar (con niveles de la
//    cola que comparten bytes y desplazamientos raros): nunca mas que el total, igual a la cuenta exacta.
// 2) MapCopies / VkLevel (las que usan image.cpp e imageView.cpp tal cual) contra la cuenta directa: solo los niveles que
//    la imagen tiene, cada uno a su nivel de Vulkan, en orden.
// 3) La cache entera simulada: cientos de texturas, cada una con su BASE_LEVEL moviendose como lo mueve el streamer del
//    juego (Ghidra 0xa01330 / 0xbc9d80: cargar de los mips pequenos a los grandes, soltar por presupuesto, vaivenes de uno,
//    texturas quietas), vistas por la busqueda (FindImage), por la cache de vistas (TryReuseSampledImage/
//    IsSampledImageCurrent, que reutiliza la imagen de antes si sigue valiendo), usos que no son muestreo (objetivo),
//    el colector que suelta imagenes al azar y la pasada de cada 10 s que baja recortes. Se comprueba en cada muestra:
//    la imagen viva (nunca un uso despues de soltarla), el nivel pedido dentro de los que tiene (0 niveles equivocados),
//    ninguna bajada a menos de 60 s de un rehacer hacia arriba ni de 20 s de crearse, lo soltado por fotograma acotado.
// 4) Errores metidos a proposito que la prueba TIENE que cazar (si alguno pasa, la prueba falla).
#include "local/vram-recorte.h"

#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

using namespace VramRecorte;

static int g_fail = 0;
#define CHECK(c, ...)                                                                                                       \
	do {                                                                                                                    \
		if (!(c)) {                                                                                                         \
			if (++g_fail <= 20) {                                                                                           \
				std::printf("FALLO %s:%d: ", __FILE__, __LINE__);                                                         \
				std::printf(__VA_ARGS__);                                                                                   \
				std::printf("\n");                                                                                          \
			}                                                                                                               \
		}                                                                                                                   \
	} while (0)

// ---------------------------------------------------------------- 1) DroppedBytes
static uint64_t DroppedBrute(const uint64_t* off, const uint64_t* sz, uint32_t levels, uint32_t trim, uint64_t total) {
	if (trim == 0 || levels == 0 || trim >= levels || total == 0) return 0;
	std::vector<uint8_t> kept(total, 0);
	bool any = false;
	for (uint32_t l = trim; l < levels; ++l)
		for (uint64_t b = off[l]; b < off[l] + sz[l] && b < total; ++b) kept[b] = 1, any = true;
	if (!any) return 0;
	uint64_t n = 0;
	for (auto k: kept) n += k;
	return total - n;
}

static void RandomChain(std::mt19937_64& rng, uint32_t& levels, uint64_t* off, uint64_t* sz, uint64_t& total) {
	levels = 1 + rng() % MaxLevels;
	total  = 1 + rng() % 4096;
	// (Como el juego: los mips grandes al final; a veces la cola compartida, a veces desordenado o fuera del total.)
	const int kind = static_cast<int>(rng() % 4);
	uint64_t  at   = 0;
	for (int l = static_cast<int>(levels) - 1; l >= 0; --l) {
		if (kind == 0) { // al final, sin solapes
			sz[l]  = 1 + rng() % 256;
			off[l] = at;
			at += sz[l];
		} else if (kind == 1) { // cola: los ultimos niveles en un bloque
			sz[l]  = l >= static_cast<int>(levels) - 3 ? 64 : 1 + rng() % 512;
			off[l] = l >= static_cast<int>(levels) - 3 ? 0 : (at = std::max<uint64_t>(at, 64)) ;
			if (l < static_cast<int>(levels) - 3) at += sz[l];
		} else { // al azar (malformados incluidos)
			sz[l]  = rng() % 600;
			off[l] = rng() % 5000;
		}
	}
	if (kind < 2) total = std::max<uint64_t>(at, 64) + rng() % 3;
}

static uint64_t DroppedFault(const uint64_t* /*off*/, const uint64_t* sz, uint32_t levels, uint32_t trim, uint64_t total) {
	// error metido: suma los tamanos de los niveles de debajo (cuenta dos veces la cola compartida)
	if (trim == 0 || trim >= levels) return 0;
	uint64_t s = 0;
	for (uint32_t l = 0; l < trim; ++l) s += sz[l];
	return std::min(s, total);
}

static bool TestDropped(uint64_t cases, bool fault) {
	std::mt19937_64 rng(1234 + fault);
	uint64_t bad = 0;
	for (uint64_t i = 0; i < cases; ++i) {
		uint32_t levels;
		uint64_t off[MaxLevels] {}, sz[MaxLevels] {}, total;
		RandomChain(rng, levels, off, sz, total);
		const uint32_t trim = static_cast<uint32_t>(rng() % (levels + 1));
		const uint64_t got  = fault ? DroppedFault(off, sz, levels, trim, total) : DroppedBytes(off, sz, levels, trim, total);
		const uint64_t want = DroppedBrute(off, sz, levels, trim, total);
		if (got != want || got > total) ++bad;
		if (!fault) CHECK(got == want && got <= total, "DroppedBytes caso %llu: %llu != %llu", (unsigned long long)i,
		                  (unsigned long long)got, (unsigned long long)want);
	}
	return bad != 0;
}

// ---------------------------------------------------------------- 2) MapCopies / VkLevel
struct Sub {
	uint32_t mipLevel = 0;
};
struct Copy {
	Sub      imageSubresource;
	uint64_t tag = 0;
};

template <bool Fault>
static size_t MapCopiesFault(const Copy* in, size_t count, uint32_t trim, uint32_t vk_levels, Copy* out) {
	size_t n = 0;
	for (size_t i = 0; i < count; ++i) {
		const uint32_t l = in[i].imageSubresource.mipLevel;
		if (l < trim || (!Fault && l - trim >= vk_levels)) continue; // error metido: sin el tope de arriba
		out[n] = in[i];
		out[n].imageSubresource.mipLevel = l - trim;
		++n;
	}
	return n;
}

static bool TestMap(uint64_t cases, int fault) {
	std::mt19937_64 rng(99 + fault);
	uint64_t bad = 0;
	std::vector<Copy> in, out, want;
	for (uint64_t i = 0; i < cases; ++i) {
		const uint32_t levels = 1 + rng() % MaxLevels;
		const uint32_t trim   = static_cast<uint32_t>(rng() % levels);
		const uint32_t vk     = levels - trim;
		in.resize(rng() % 40);
		for (size_t k = 0; k < in.size(); ++k) in[k] = {{static_cast<uint32_t>(rng() % (levels + 2))}, rng()};
		out.resize(in.size());
		const size_t n = fault ? MapCopiesFault<true>(in.data(), in.size(), trim, vk, out.data())
		                       : MapCopies(in.data(), in.size(), trim, vk, out.data());
		out.resize(n);
		want.clear();
		for (const auto& c: in) {
			uint32_t l = 0;
			const bool has = c.imageSubresource.mipLevel >= trim && c.imageSubresource.mipLevel - trim < vk;
			if (has != VkLevel(c.imageSubresource.mipLevel, trim, vk, l)) ++bad;
			if (has) want.push_back({{c.imageSubresource.mipLevel - trim}, c.tag});
		}
		bool same = want.size() == out.size();
		for (size_t k = 0; same && k < want.size(); ++k)
			same = want[k].tag == out[k].tag && want[k].imageSubresource.mipLevel == out[k].imageSubresource.mipLevel &&
			       out[k].imageSubresource.mipLevel < vk;
		// (en el sitio: in == out, como image.cpp no lo hace pero lo permite)
		if (!fault && !same) CHECK(false, "MapCopies caso %llu", (unsigned long long)i);
		if (!same) ++bad;
	}
	return bad != 0;
}

// ---------------------------------------------------------------- 3) La cache simulada
enum Fault : int {
	FaultNone = 0,
	FaultNoRebuild,     // FindImage no rehace la imagen al bajar el BASE_LEVEL
	FaultReuseNoCheck,  // la cache de vistas reutiliza la imagen sin mirar el recorte
	FaultTrimAbove,     // se crea con un nivel de mas
	FaultNoHysteresis,  // la bajada no mira el historial (rehacer arriba) ni la ventana anterior
	FaultFreeKeepsUse,  // la cache de vistas no mira si la imagen sigue viva (uso despues de soltar)
	FaultNoBudget,      // las bajadas se sueltan todas en el mismo fotograma
	FaultNoMade,        // sin NoteMade: una bajada que la creacion no deja recortar se repite cada 30 s (vaiven)
	FaultCount
};

struct Tex {
	uint32_t levels = 1;
	uint64_t off[MaxLevels] {}, sz[MaxLevels] {}, total = 0, address = 0;
	uint32_t base = 0;       // el BASE_LEVEL del T# ahora
	int      mode = 0;       // 0 quieta, 1 cargando, 2 vaiven de uno, 3 presupuesto (sube y baja de golpe)
	uint64_t next_ms = 0;
	bool     target = false; // a veces se usa como objetivo (otro uso)
	bool     refuse = false; // la creacion no la recorta nunca (una regla que la pasada no ve: vista de cubo, bufer...)
	uint32_t down_to = 0;    // la bajada pendiente de esta textura (para ver si prende)
	uint32_t useless = 0;    // bajadas que no prendieron
};
struct Img {
	bool     alive = false;
	uint32_t tex = 0, trim = 0, vk_levels = 0;
	uint64_t made_ms = 0, bytes = 0;
	uint8_t  cur = NoView, prev = NoView;
};
struct Cached {
	int32_t  img  = -1;
	uint32_t base = 0;
};

struct Result {
	uint64_t samples = 0, wrong = 0, after_free = 0, up = 0, down = 0, conflicts = 0, created = 0, hold_breaks = 0,
	         age_breaks = 0, frame_over = 0, max_frame_bytes = 0, vaiven = 0;
	double   saved_frac = 0; // media de bytes no creados / bytes de las texturas con imagen
};

static Result Simulate(uint64_t seed, uint32_t textures, uint32_t frames, int fault) {
	std::mt19937_64       rng(seed);
	std::vector<Tex>      tex(textures);
	std::vector<Img>      imgs;
	std::vector<int32_t>  reg(textures, -1);      // imagen registrada de cada textura
	std::vector<Cached>   cache(textures);         // la cache de vistas (una entrada por textura)
	std::vector<uint64_t> up_ms(textures, 0);      // el modelo apunta cuando la rehizo hacia arriba
	std::vector<std::pair<int32_t, uint64_t>> pending; // (imagen, lo que volvera a subir)
	size_t                pending_at = 0;
	State                 st;
	Result                r;
	double                saved_sum = 0;
	uint64_t              saved_n   = 0;
	for (uint32_t t = 0; t < textures; ++t) {
		auto& x   = tex[t];
		x.levels  = 2 + rng() % 12;
		x.address = 0x100000000ull + uint64_t {t} * 0x4000000ull;
		// Cadena del juego: los mips grandes al final (SetCurrentStreamingChunk suelta desde el final de la parte nueva).
		uint64_t at = 0;
		const uint32_t tail = std::min<uint32_t>(x.levels, 1 + rng() % 4);
		for (int l = static_cast<int>(x.levels) - 1; l >= 0; --l) {
			const uint64_t full = (uint64_t {1} << std::min<uint32_t>(2 * (x.levels - 1 - l) + 12, 26)); // 4 KiB.. 64 MiB
			if (static_cast<uint32_t>(l) >= x.levels - tail) {
				x.off[l] = 0, x.sz[l] = 65536;
				at       = 65536;
			} else {
				x.off[l] = at, x.sz[l] = full;
				at += full;
			}
		}
		x.total   = at;
		x.mode    = static_cast<int>(rng() % 4);
		x.base    = static_cast<uint32_t>(rng() % x.levels);
		x.target  = rng() % 97 == 0;
		x.refuse  = rng() % 23 == 0;
		x.next_ms = rng() % 20000;
	}
	const auto free_img = [&](int32_t i) {
		if (i < 0 || !imgs[i].alive) return;
		imgs[i].alive         = false;
		reg[imgs[i].tex]      = -1;
	};
	const auto make = [&](uint32_t t, uint32_t base, uint64_t now, bool texture) {
		auto& x    = tex[t];
		uint32_t trim = texture && !st.Refused(x.address) && !x.refuse
		                    ? TrimForCreate(x.levels, base, st.Find(x.address, x.total), now, x.off, x.sz, x.total)
		                    : 0;
		if (fault == FaultTrimAbove && trim != 0 && trim + 1 < x.levels) trim++;
		if (texture && x.down_to != 0) { // (la bajada: prendio si la imagen nueva llega a su nivel o la vista pide menos)
			if (base >= x.down_to && trim < x.down_to && ++x.useless > 1) r.vaiven++;
			x.down_to = 0;
		}
		if (texture && fault != FaultNoMade) st.NoteMade(x.address, x.total, base, trim, now);
		Img im;
		im.alive     = true;
		im.tex       = t;
		im.trim      = trim;
		im.vk_levels = x.levels - trim;
		im.made_ms   = now;
		im.bytes     = x.total - DroppedBytes(x.off, x.sz, x.levels, trim, x.total);
		imgs.push_back(im);
		reg[t] = static_cast<int32_t>(imgs.size() - 1);
		if (trim != 0) r.created++;
		return reg[t];
	};
	// La busqueda (FindImage): la registrada si vale; si es recortada y no vale, se suelta y se rehace.
	const auto find = [&](uint32_t t, uint32_t base, bool texture, uint64_t now) -> int32_t {
		for (int pass = 0;; ++pass) {
			int32_t i = reg[t];
			if (i < 0) return make(t, base, now, texture);
			auto& im = imgs[i];
			if (fault != FaultNoRebuild && MustRebuild(im.trim, texture, base) && pass < 3) {
				if (texture) {
					r.up++;
					st.NoteUp(tex[t].address, tex[t].total, base, now);
					up_ms[t] = now;
				} else {
					r.conflicts++;
					st.NoConflict(tex[t].address);
				}
				free_img(i);
				continue;
			}
			return i;
		}
	};
	const auto sample = [&](int32_t i, uint32_t base) {
		r.samples++;
		if (i < 0 || !imgs[i].alive) {
			r.after_free++;
			return;
		}
		auto& im = imgs[i];
		uint32_t vk = 0;
		if (!VkLevel(base, im.trim, im.vk_levels, vk)) r.wrong++;
		const auto b = static_cast<uint8_t>(std::min<uint32_t>(base, 0xfe));
		if (b < im.cur) im.cur = b;
	};
	uint64_t window_ms = 0;
	for (uint32_t f = 0; f < frames; ++f) {
		const uint64_t now = 1 + uint64_t {f} * 16;
		// El streamer mueve los BASE_LEVEL.
		for (uint32_t t = 0; t < textures; ++t) {
			auto& x = tex[t];
			if (now < x.next_ms) continue;
			switch (x.mode) {
				case 0: x.next_ms = now + 60000 + rng() % 120000; if (rng() % 3 == 0) x.base = static_cast<uint32_t>(rng() % x.levels); break;
				case 1: // cargando: de los pequenos a los grandes, uno cada pocos fotogramas; luego vuelve a soltar
					if (x.base > 0) x.base--, x.next_ms = now + 16 * (1 + rng() % 30);
					else x.base = static_cast<uint32_t>(rng() % x.levels), x.next_ms = now + 20000 + rng() % 90000;
					break;
				case 2: // vaiven de uno
					x.base    = x.base + 1 < x.levels && rng() % 2 ? x.base + 1 : (x.base > 0 ? x.base - 1 : 1 % x.levels);
					x.next_ms = now + 16 * (1 + rng() % 200);
					break;
				default: // presupuesto: de golpe arriba o abajo
					x.base    = rng() % 2 ? x.levels - 1 : static_cast<uint32_t>(rng() % x.levels);
					x.next_ms = now + 1000 + rng() % 40000;
			}
		}
		// Los dibujos: cada textura vista unas veces por fotograma, por la cache de vistas o la busqueda.
		for (uint32_t t = 0; t < textures; ++t) {
			if (rng() % 4 == 0) continue; // (fuera de vista este fotograma)
			auto&          x    = tex[t];
			const uint32_t base = x.base;
			auto&          c    = cache[t];
			int32_t        i    = -1;
			// (La entrada guarda la imagen; la vista de ahora puede ser otra: IsSampledImageCurrent con la desc nueva.)
			const bool     reusable =
			    c.img >= 0 &&
			    (fault == FaultFreeKeepsUse || (imgs[c.img].alive && reg[t] == c.img)) &&
			    (fault == FaultReuseNoCheck || !MustRebuild(imgs[c.img].trim, true, base));
			if (reusable) i = c.img;
			else {
				i = find(t, base, true, now);
				c = {i, base};
			}
			sample(i, base);
			if (x.target && rng() % 50 == 0) { // otro uso: objetivo
				const int32_t j = find(t, 0, false, now);
				if (imgs[j].trim != 0) r.wrong++; // (un objetivo nunca sobre una recortada)
			}
			if (rng() % 3 == 0) { // otra vista del mismo T# a otro nivel (dos descriptores), por la busqueda
				const uint32_t b2 = std::min<uint32_t>(base + rng() % 2, x.levels - 1);
				sample(find(t, b2, true, now), b2);
			}
		}
		// El colector suelta alguna al azar (como el retiro o las lejanas).
		if (rng() % 8 == 0) {
			const uint32_t t = static_cast<uint32_t>(rng() % textures);
			free_img(reg[t]);
		}
		// La pasada: lo apuntado, repartido; cada 10 s la ventana.
		uint64_t budget = 0;
		while (pending_at < pending.size() &&
		       (fault == FaultNoBudget || budget + pending[pending_at].second <= DownBytesPerFrame)) {
			const auto [i, again] = pending[pending_at++];
			if (!imgs[i].alive) continue;
			const uint32_t t = imgs[i].tex;
			if (up_ms[t] != 0 && now - up_ms[t] < DownHoldMs) r.hold_breaks++;
			if (now - imgs[i].made_ms < MinAgeMs) r.age_breaks++;
			budget += again;
			r.down++;
			free_img(i);
		}
		r.max_frame_bytes = std::max(r.max_frame_bytes, budget);
		if (budget > DownBytesPerFrame) r.frame_over++;
		if (window_ms == 0) window_ms = now;
		if (now - window_ms >= WindowMs) {
			window_ms = now;
			pending.clear();
			pending_at = 0;
			uint64_t saved = 0, full = 0;
			for (uint32_t t = 0; t < textures; ++t) {
				const int32_t i = reg[t];
				if (i < 0) continue;
				auto&         im   = imgs[i];
				const uint8_t cur  = im.cur;
				const uint8_t prev = im.prev;
				im.prev            = cur;
				im.cur             = NoView;
				auto& x            = tex[t];
				saved += x.total - im.bytes;
				full += x.total;
				if (st.Refused(x.address)) continue;
				const Hist*    h  = fault == FaultNoHysteresis ? nullptr : st.Find(x.address, x.total);
				const uint32_t to = DownTo(im.trim, cur, fault == FaultNoHysteresis ? cur : prev,
				                           fault == FaultNoHysteresis ? MinAgeMs : now - im.made_ms, now, h, x.levels, x.off,
				                           x.sz, x.total);
				if (to == 0) continue;
				st.NoteDown(x.address, x.total, to, now);
				x.down_to = to;
				pending.push_back({i, x.total - DroppedBytes(x.off, x.sz, x.levels, to, x.total)});
			}
			st.Prune(now);
			if (full != 0) {
				saved_sum += static_cast<double>(saved) / static_cast<double>(full);
				saved_n++;
			}
		}
	}
	r.saved_frac = saved_n != 0 ? saved_sum / static_cast<double>(saved_n) : 0;
	return r;
}

static bool Caught(const Result& r) {
	return r.wrong != 0 || r.after_free != 0 || r.hold_breaks != 0 || r.age_breaks != 0 || r.frame_over != 0 || r.vaiven != 0;
}

int main(int argc, char** argv) {
	const int scale = argc > 1 ? std::atoi(argv[1]) : 10; // (ASan: 2)
	std::printf("[1] DroppedBytes contra la cuenta byte a byte...\n");
	const bool d_bad = TestDropped(uint64_t {200000} * scale, false);
	CHECK(!d_bad, "DroppedBytes");
	const bool d_fault = TestDropped(uint64_t {20000} * scale, true);
	CHECK(d_fault, "error metido en DroppedBytes NO cazado");
	std::printf("    %llu casos, %s; error metido %s\n", (unsigned long long)(200000ull * scale), d_bad ? "FALLOS" : "0 fallos",
	            d_fault ? "cazado" : "NO cazado");

	std::printf("[2] MapCopies / VkLevel...\n");
	const bool m_bad = TestMap(uint64_t {200000} * scale, 0);
	CHECK(!m_bad, "MapCopies");
	const bool m_fault = TestMap(uint64_t {20000} * scale, 1);
	CHECK(m_fault, "error metido en MapCopies NO cazado");
	std::printf("    %llu casos, %s; error metido %s\n", (unsigned long long)(200000ull * scale), m_bad ? "FALLOS" : "0 fallos",
	            m_fault ? "cazado" : "NO cazado");

	std::printf("[3] cache simulada (%d semillas x 300 texturas x 15 min a 60 fps)...\n", scale * 2);
	Result total {};
	double saved = 0;
	for (int s = 0; s < scale * 2; ++s) {
		const auto r = Simulate(1000 + s, 300, 15 * 60 * 60, FaultNone);
		total.samples += r.samples, total.wrong += r.wrong, total.after_free += r.after_free, total.up += r.up;
		total.down += r.down, total.conflicts += r.conflicts, total.created += r.created;
		total.hold_breaks += r.hold_breaks, total.age_breaks += r.age_breaks, total.frame_over += r.frame_over;
		total.vaiven += r.vaiven;
		total.max_frame_bytes = std::max(total.max_frame_bytes, r.max_frame_bytes);
		saved += r.saved_frac;
		CHECK(!Caught(r), "semilla %d: equivocados %llu, tras soltar %llu, histeresis %llu, edad %llu, fotograma %llu, vaiven %llu", s,
		      (unsigned long long)r.wrong, (unsigned long long)r.after_free, (unsigned long long)r.hold_breaks,
		      (unsigned long long)r.age_breaks, (unsigned long long)r.frame_over, (unsigned long long)r.vaiven);
	}
	std::printf("    %llu muestras: niveles equivocados %llu, usos tras soltar %llu, bajadas dentro de la histeresis %llu, "
	            "de imagenes jovenes %llu, bajadas repetidas que no prenden %llu, fotogramas pasados de presupuesto %llu "
	            "(max %.2f MiB en un fotograma)\n",
	            (unsigned long long)total.samples, (unsigned long long)total.wrong, (unsigned long long)total.after_free,
	            (unsigned long long)total.hold_breaks, (unsigned long long)total.age_breaks, (unsigned long long)total.vaiven,
	            (unsigned long long)total.frame_over, total.max_frame_bytes / 1048576.0);
	std::printf("    creadas recortadas %llu, rehechas arriba %llu, bajadas %llu, otro uso %llu; ahorro medio %.1f %% de los "
	            "bytes de las texturas con imagen (en este modelo de streamer)\n",
	            (unsigned long long)total.created, (unsigned long long)total.up, (unsigned long long)total.down,
	            (unsigned long long)total.conflicts, 100.0 * saved / (scale * 2));

	std::printf("[4] errores metidos a proposito (cada uno tiene que salir cazado)...\n");
	static const char* names[] = {"", "FindImage no rehace", "la cache de vistas no mira el recorte", "un nivel de mas al crear",
	                              "bajada sin histeresis", "uso tras soltar", "bajadas sin reparto",
	                              "bajada que no prende, sin NoteMade"};
	for (int fault = 1; fault < FaultCount; ++fault) {
		Result r {};
		bool   caught = false;
		for (int s = 0; s < 3 && !caught; ++s) caught = Caught(r = Simulate(5000 + s, 300, 5 * 60 * 60, fault));
		std::printf("    %-40s %s (equivocados %llu, tras soltar %llu, histeresis %llu, edad %llu, fotograma %llu, vaiven %llu)\n",
		            names[fault], caught ? "cazado" : "NO CAZADO", (unsigned long long)r.wrong,
		            (unsigned long long)r.after_free, (unsigned long long)r.hold_breaks, (unsigned long long)r.age_breaks,
		            (unsigned long long)r.frame_over, (unsigned long long)r.vaiven);
		CHECK(caught, "error metido %d no cazado", fault);
	}
	std::printf(g_fail == 0 ? "OK: 0 fallos\n" : "MAL: %d fallos\n", g_fail);
	return g_fail == 0 ? 0 : 1;
}
