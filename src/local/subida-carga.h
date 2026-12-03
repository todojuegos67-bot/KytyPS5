#pragma once
// (subida-carga, 12-03) KYTY_SUBIDA_CARGA=1 (APAGADO por defecto): los bufferes y texturas del mundo se registran y suben a
// la GPU DURANTE la pantalla de carga (el hilo de render esta ocioso 70-150 ms por fotograma), en cuanto el juego los tiene
// escritos, y no todos en el primer fotograma del mundo.
//
// Por que (log 20261203-071038-260, igual en 065014 y 062444): el primer fotograma del mundo dura 145,7 ms: copia ~1 GB
// (568 MB de bufferes con 1886 registros nuevos + 430 MB de imagenes; upload_busy 108,6 ms; la imagen de 180 MB 0x3c5500000,
// 360 capas, 1 nivel, kind=cpu espera 69,7 ms sitio en el anillo de staging de 768 MiB lleno por esos bufferes).
//
// Ghidra (eboot 01.007.000, proyecto ELF projelf_par1):
//  - CBuffer::Create 0x909460(this, fmt, stride, n, flags, datos): bytes = stride*n en +0x20, flags en +0x18. Sin 0x800 reserva
//    con 0x7f9cf0 (flags 2/0x1000: arena por fotograma 0x2f643f0) y copia los datos con memcpy (0x90954b) ANTES de su unica
//    salida 0x909819 (call 0x1d10480 = escribe el V#). Con 0x800 el V# apunta a los datos del llamador (las mallas: el bloque
//    que MeshFactory 0xac0410 ya leyo del archivo). Asi, a la salida de 0x909819 los bytes del bufer ya estan escritos.
//    Gancho existente (demonsSoulsWriteAudit, OnCreateAfter): aqui solo se apunta [V#, bytes) si no es de la GPU ni por
//    fotograma (flags 0x1|0x2|0x4|0x400|0x1000 fuera, arenas de fotograma fuera).
//  - Fabrica de CTexture 0x8fe750: lee el T# del flujo (+0xbc), y o bien reserva en el monton (0x7f9cf0) y lee los datos
//    (0x8fed14), o bien (clase de pool +0x66 != -1) pide una capa a la gestora de pools 0xac4980(*0x2f684b0, tex, &array):
//    pools en *(gestora), 0x60 bytes por clase, hasta 512 capas por pool (8 mascaras de 64 bits); el array es la CTexture
//    *(*(pool)+0x20) y su capa (+0x68) se compromete con 0x901030 y se lee del archivo con 0x8fedc0 (0x813130 en
//    base + capa*tamano, o conversion 0x1d2fb70). Esa CTexture devuelta queda con base 0 en su T# y +0x65 = 2. Los pools los
//    crea 0xac4160 con 0xac3f20 -> 0x8ffed0(ancho, alto, 1, capas, mips, formato, tipo): Particle_Srgb/Linear 128-1024,
//    LightGobo2D, LightGoboCube y BakedShadow (clase 10: 1024x1024, 1 mip, capas comprometidas por ranura con 0x901030):
//    arrays que se llenan capa a capa durante la carga. Todo antes del retorno de 0x8fe750 (gancho de retorno existente de
//    tex-anticipada). (Sin comprobar en el juego que el array de 360 capas 0x3c5500000 sea BakedShadow: lo dira la linea.)
//  - La carga empieza al leer el .arealoadlist (libAmpr NoteSceneRead) y acaba con el primer fotograma 3D presentado.
//
// Que hace (solo entre la lectura del .arealoadlist y el primer fotograma 3D):
//  - Los hilos del juego apuntan bufferes (salida de CBuffer::Create) y texturas (retorno de 0x8fe750: su T# copiado ya; la
//    de pool -> el T# de su array) en colas con duplicados fuera.
//  - El hilo de render, antes de un draw de la pantalla de carga (TexAnticipadaDrain, el mismo sitio que tex-anticipada),
//    como mucho una vez cada 16 ms y <= KYTY_SUBIDA_CARGA_MS (10) ms cada vez, hace con cada uno LO MISMO que hara el draw:
//    BufferCache::ObtainBuffer(rango, lectura) y RenderExecutor::ResolveTextureUncached(T#). Crea el VkBuffer / la imagen y
//    sube sus bytes con la vigilancia de siempre: si el juego los reescribe despues, la pagina se marca y se resube como hoy.
//    Los arrays de pool solo cuando llevan >= 250 ms sin capa nueva (no subir 180 MB dos veces).
//  - Nada se salta ni se aplaza: el draw del mundo hace su camino normal; solo encuentra el trabajo hecho.
// Linea "[subida-carga]" por carga: MB subidos durante la carga, MB que quedaron para el primer fotograma y su ms.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "common/guardedCopy.h"
#include "local/blackbox.h"
#include "live-counters.h"

namespace SubidaCarga {

constexpr uint64_t kEbootBase   = 0x900000000ull;
constexpr uint64_t kPoolMgrRva  = 0x2f684b0; // *(eboot+0x2f684b0) = gestora de pools (0xac4980 param_1)
constexpr uint64_t kMinBuffer   = 16 * 1024;  // (los pequenos van por el anillo del draw: nada que ganar)
constexpr int64_t  kArrayQuietNs = 250'000'000;

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v   = std::getenv("KYTY_SUBIDA_CARGA");
		const bool  yes = v != nullptr && v[0] == '1';
		std::printf("[subida-carga] KYTY_SUBIDA_CARGA=%d: %s\n", yes ? 1 : 0,
		            yes ? "ENCENDIDO: bufferes y texturas del mundo subidos durante la pantalla de carga"
		                : "apagado (como antes: todo en el primer fotograma del mundo)");
		std::fflush(stdout);
		return yes;
	}();
	return on;
}
[[nodiscard]] inline int64_t BudgetUs() {
	static const int64_t us = [] {
		const char*     v = std::getenv("KYTY_SUBIDA_CARGA_MS");
		const long long n = v != nullptr ? std::strtoll(v, nullptr, 10) : 10;
		return static_cast<int64_t>(n > 0 && n <= 100 ? n : 10) * 1000;
	}();
	return us;
}

inline int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Entre la lectura del .arealoadlist y el primer fotograma 3D (solo con el interruptor: sin el, nunca se pone).
inline std::atomic<bool> g_cargando {false};
[[nodiscard, gnu::always_inline]] inline bool Cargando() { return g_cargando.load(std::memory_order_relaxed); }

struct Buf {
	uint64_t addr, bytes;
};
struct Tex {
	uint32_t t[8];
	uint64_t key;
	int64_t  touch_ns;
	bool     array;
};
struct Colas {
	std::mutex                             m;
	std::vector<Buf>                       bufs;
	std::unordered_set<uint64_t>           bufs_seen;
	std::vector<Tex>                       texs;     // (regulares: listas ya)
	std::unordered_map<uint64_t, Tex>      arrays;   // clave del T# -> ultimo toque
	std::unordered_set<uint64_t>           tex_seen; // T# ya tomados en esta carga
};
inline Colas& Q() {
	static Colas q;
	return q;
}

// Contadores de la carga en curso.
inline std::atomic<uint64_t> c_carga {0}, c_buf_notas {0}, c_buf_hechos {0}, c_buf_bytes {0}, c_tex_notas {0}, c_tex_hechas {0},
    c_tex_bytes {0}, c_arr_hechos {0}, c_arr_bytes {0}, c_fallos {0}, c_render_us {0}, c_bytes_subidos {0}, c_vueltas {0};
inline std::atomic<uint32_t> g_escena {0};

// libAmpr NoteSceneRead: el juego empieza a cargar un mapa.
inline void OnSceneRead(uint32_t escena) {
	if (!On()) return;
	g_escena.store(escena, std::memory_order_relaxed);
	if (!g_cargando.exchange(true, std::memory_order_acq_rel)) {
		c_carga.fetch_add(1, std::memory_order_relaxed);
		std::printf("[subida-carga] carga %llu: el juego lee el .arealoadlist de m%02x_%02x: subida anticipada en marcha\n",
		            static_cast<unsigned long long>(c_carga.load()), (escena >> 24u) & 0xffu, (escena >> 16u) & 0xffu);
		std::fflush(stdout);
	}
}

inline uint64_t HashT(const uint32_t t[8]) {
	uint64_t h = 1469598103934665603ull;
	for (int i = 0; i < 8; i++) h = (h ^ t[i]) * 1099511628211ull;
	return h;
}
inline uint64_t BaseT(const uint32_t t[8]) { return ((static_cast<uint64_t>(t[1] & 0xffu) << 32u) | t[0]) << 8u; }

// (hilo del juego, salida de CBuffer::Create, ya filtrado) Un bufer con sus bytes escritos.
inline void NotaBufer(uint64_t addr, uint64_t bytes) {
	if (bytes < kMinBuffer || bytes > (uint64_t {1} << 32u) || addr < 0x10000 || addr >= (uint64_t {1} << 47u)) return;
	auto&                       q = Q();
	std::lock_guard<std::mutex> lock(q.m);
	if (q.bufs.size() >= 200000 || !q.bufs_seen.insert(addr ^ (bytes << 47u)).second) return;
	q.bufs.push_back({addr, bytes});
	c_buf_notas.fetch_add(1, std::memory_order_relaxed);
}

// (hilo del juego, retorno de 0x8fe750) La CTexture devuelta: su T#, o si es una capa de pool, el T# de su array.
inline void NotaTextura(uint64_t tex) {
	uint32_t t[8];
	if (tex < 0x10000 || Common::GuardedCopy(t, reinterpret_cast<const void*>(tex + 0xbc), 32) != 0) return;
	bool array = false;
	if (BaseT(t) == 0) {
		uint8_t  estado = 0;
		uint16_t clase  = 0;
		uint64_t mgr = 0, pools = 0, holder = 0, arr = 0;
		if (Common::GuardedCopy(&estado, reinterpret_cast<const void*>(tex + 0x65), 1) != 0 || estado != 2) return;
		if (Common::GuardedCopy(&clase, reinterpret_cast<const void*>(tex + 0x66), 2) != 0 || clase >= 64) return;
		if (Common::GuardedCopy(&mgr, reinterpret_cast<const void*>(kEbootBase + kPoolMgrRva), 8) != 0 || mgr < 0x10000) return;
		if (Common::GuardedCopy(&pools, reinterpret_cast<const void*>(mgr), 8) != 0 || pools < 0x10000) return;
		if (Common::GuardedCopy(&holder, reinterpret_cast<const void*>(pools + uint64_t {clase} * 0x60), 8) != 0 || holder < 0x10000)
			return;
		if (Common::GuardedCopy(&arr, reinterpret_cast<const void*>(holder + 0x20), 8) != 0 || arr < 0x10000) return;
		if (Common::GuardedCopy(t, reinterpret_cast<const void*>(arr + 0xbc), 32) != 0 || BaseT(t) == 0) return;
		array = true;
	}
	const uint64_t key = HashT(t);
	const int64_t  now = NowNs();
	auto&          q   = Q();
	std::lock_guard<std::mutex> lock(q.m);
	if (array) {
		auto [it, nuevo] = q.arrays.try_emplace(key);
		if (nuevo) {
			std::memcpy(it->second.t, t, sizeof(t));
			it->second.key   = key;
			it->second.array = true;
			c_tex_notas.fetch_add(1, std::memory_order_relaxed);
		}
		it->second.touch_ns = now; // (una capa mas: el array espera a estar quieto)
		q.tex_seen.erase(key);     // (si ya se subio, otra vez cuando vuelva a estar quieto)
		return;
	}
	if (q.texs.size() >= 100000 || !q.tex_seen.insert(key).second) return;
	Tex e {};
	std::memcpy(e.t, t, sizeof(t));
	e.key      = key;
	e.touch_ns = now;
	q.texs.push_back(e);
	c_tex_notas.fetch_add(1, std::memory_order_relaxed);
}

// (hilo de render) Lo que hay que hacer en esta vuelta: hasta `max_b` bufferes y las texturas listas.
inline void Tomar(std::vector<Buf>& bufs, size_t max_b, std::vector<Tex>& texs, size_t max_t) {
	bufs.clear();
	texs.clear();
	const int64_t               now = NowNs();
	auto&                       q   = Q();
	std::lock_guard<std::mutex> lock(q.m);
	const size_t nb = std::min(max_b, q.bufs.size());
	bufs.assign(q.bufs.end() - static_cast<std::ptrdiff_t>(nb), q.bufs.end());
	q.bufs.resize(q.bufs.size() - nb);
	const size_t nt = std::min(max_t, q.texs.size());
	texs.assign(q.texs.end() - static_cast<std::ptrdiff_t>(nt), q.texs.end());
	q.texs.resize(q.texs.size() - nt);
	for (auto& [k, a]: q.arrays) {
		if (texs.size() >= max_t + 4) break;
		if (now - a.touch_ns < kArrayQuietNs || q.tex_seen.count(k) != 0) continue;
		q.tex_seen.insert(k);
		texs.push_back(a);
	}
}
// (hilo de render) Lo no hecho vuelve a su cola.
inline void Devolver(const std::vector<Buf>& bufs, size_t from_b, const std::vector<Tex>& texs, size_t from_t) {
	auto&                       q = Q();
	std::lock_guard<std::mutex> lock(q.m);
	for (size_t i = from_b; i < bufs.size(); i++) q.bufs.push_back(bufs[i]);
	for (size_t i = from_t; i < texs.size(); i++) {
		if (texs[i].array) q.tex_seen.erase(texs[i].key);
		else q.texs.push_back(texs[i]);
	}
}
[[nodiscard]] inline bool Pendiente() {
	auto&                       q = Q();
	std::lock_guard<std::mutex> lock(q.m);
	return !q.bufs.empty() || !q.texs.empty() || !q.arrays.empty();
}

// (hilo de render, en cada flip) Llegada al mundo: el primer fotograma 3D tras la carga. Se miden los 3 flips de antes y
// los 3 de despues (el fotograma pesado se presenta en el primero 3D): el mas largo, sus MB y los MB de toda la ventana.
inline void OnFlip(int64_t flip_ns) {
	if (!On()) return;
	using C = LiveCounters::Id;
	struct F {
		double   ms    = 0;
		uint64_t bytes = 0;
	};
	static F        ring[8] {};
	static int      n = 0, despues = -1;
	static int64_t  last_ns = 0;
	static uint64_t last_bytes = 0;
	const uint64_t  bytes = LiveCounters::Value(C::UploadBytes) + LiveCounters::Value(C::AsyncImageBytes);
	F               f {last_ns != 0 ? static_cast<double>(flip_ns - last_ns) / 1e6 : 0.0, bytes - last_bytes};
	last_ns    = flip_ns;
	last_bytes = bytes;
	ring[n % 8] = f;
	n++;
	static bool visto_carga = false; // (una pantalla sin 3D vista tras el .arealoadlist: si no, el 3D es el de antes)
	if (despues < 0) {
		if (!Cargando()) return;
		const uint32_t kind = Blackbox::g_scene_frame.load(std::memory_order_relaxed);
		if (kind == 2) visto_carga = true;
		if (kind != 1 || !visto_carga) return;
		g_cargando.store(false, std::memory_order_release); // (se acabo la carga: nada mas se apunta)
		visto_carga = false;
		despues     = 0;
	}
	if (++despues < 3) return;
	despues = -1;
	F        peor {};
	uint64_t total = 0;
	for (int i = 0; i < 6 && i < n; i++) {
		const F& x = ring[(n - 1 - i) % 8];
		total += x.bytes;
		if (x.ms > peor.ms) peor = x;
	}
	// Lo que quedo sin hacer: fuera (el draw lo hara como siempre).
	uint64_t quedan_b = 0, quedan_bytes = 0, quedan_t = 0;
	{
		auto&                       q = Q();
		std::lock_guard<std::mutex> lock(q.m);
		quedan_b = q.bufs.size();
		for (const auto& b: q.bufs) quedan_bytes += b.bytes;
		quedan_t = q.texs.size() + q.arrays.size();
		q.bufs.clear();
		q.bufs_seen.clear();
		q.texs.clear();
		q.arrays.clear();
		q.tex_seen.clear();
	}
	const auto e = g_escena.load(std::memory_order_relaxed);
	std::printf("[subida-carga] carga %llu (m%02x_%02x) llegada: subido DURANTE la carga %.0f MB (bufferes %llu de %llu apuntados, "
	            "%.0f MB; texturas %llu de %llu, %.0f MB; arrays de pool %llu, %.0f MB; %llu vueltas, %.0f ms del render, fallos %llu); "
	            "sin hacer al llegar: bufferes %llu (%.0f MB), texturas %llu | PRIMER FOTOGRAMA del mundo: %.1f ms, %.0f MB copiados en "
	            "el (%.0f MB en los 6 flips alrededor)\n",
	            static_cast<unsigned long long>(c_carga.load()), (e >> 24u) & 0xffu, (e >> 16u) & 0xffu,
	            static_cast<double>(c_bytes_subidos.load()) / 1048576.0, static_cast<unsigned long long>(c_buf_hechos.load()),
	            static_cast<unsigned long long>(c_buf_notas.load()), static_cast<double>(c_buf_bytes.load()) / 1048576.0,
	            static_cast<unsigned long long>(c_tex_hechas.load()), static_cast<unsigned long long>(c_tex_notas.load()),
	            static_cast<double>(c_tex_bytes.load()) / 1048576.0, static_cast<unsigned long long>(c_arr_hechos.load()),
	            static_cast<double>(c_arr_bytes.load()) / 1048576.0, static_cast<unsigned long long>(c_vueltas.load()),
	            static_cast<double>(c_render_us.load()) / 1000.0, static_cast<unsigned long long>(c_fallos.load()),
	            static_cast<unsigned long long>(quedan_b), static_cast<double>(quedan_bytes) / 1048576.0,
	            static_cast<unsigned long long>(quedan_t), peor.ms, static_cast<double>(peor.bytes) / 1048576.0,
	            static_cast<double>(total) / 1048576.0);
	std::fflush(stdout);
	for (auto* c: {&c_buf_notas, &c_buf_hechos, &c_buf_bytes, &c_tex_notas, &c_tex_hechas, &c_tex_bytes, &c_arr_hechos, &c_arr_bytes,
	               &c_fallos, &c_render_us, &c_bytes_subidos, &c_vueltas})
		c->store(0, std::memory_order_relaxed);
}

} // namespace SubidaCarga
