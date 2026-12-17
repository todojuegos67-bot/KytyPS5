// Copyright (C) Kyty project contributors. Licensed under the GNU General Public License, version 2 (GPL-2.0).
// (mallas-nativas, fork-weave-port) Traído de todojuegos67-bot/kytyps5 (MALLA-NATIVA / MALLAS-PURAS) y rehecho para el
// weave: una malla del juego se sirve con UN SOLO buffer de la cache del emulador (BufferCache), el mismo que el lector y
// los workers del weave encuentran por la tabla de paginas (FindLiveBuffer). Nada de VkBuffer aparte ni camino paralelo
// del hilo GPU: la leccion del weave (parcelas que veian otra cosa que el hilo GPU) se evita por construccion.
//
// Ghidra (Demon's Souls 01.007.000, docs/mallas-nativas.md de kyty-base-multihilo):
//  - 0xaa06a0 (CMesh build): deja en malla+0x298 el bloque de vertices y en malla+0x2a0 el de indices; 14 CBuffer en
//    malla+8+i*0x28 con flags 0x800 (V# DENTRO de los bloques, sin copia). Sin escritor de CPU hasta 0xaa1d10.
//  - 0xaa1d10 (destructor de la CMesh): libera +0x298/+0x2a0 (0x903460) y los 14 CBuffer.
// Aqui: alta del rango [bloque, fin del ultimo V# propio) al volver de 0xaa06a0, baja antes de 0xaa1d10.
//
// Uso en BufferCache::FindBuffer (hilo GPU, solo cuando ya iba a crear un buffer, nunca en el camino de acierto): si el
// rango pedido cae en un bloque de malla y NINGUN buffer registrado toca el bloque ampliado, se crea el buffer sobre el
// bloque entero en vez de solo sobre el rango. Los demas V# de la malla (posiciones, color, uv, huesos, indices) caen ya
// dentro: sin buffers nuevos, sin uniones (JoinOverlap = copia de GPU + baja = parcelas del weave rechazadas).
// El contenido lo sigue llevando entero la cache (vigilancia de paginas, subida de lo sucio): 0 diferencias.
// KYTY_MALLAS_NATIVAS=1 lo enciende; APAGADO por defecto (otro nombre que KYTY_MALLA_NATIVA, que el lanzador pone a 1:
// asi el lanzador no lo enciende sin querer). Apagado: FindBuffer y los ganchos, como antes (ni se instalan).
// Coherencia con el weave: la unica decision (crear el buffer sobre la malla entera) la toma el hilo GPU al CREAR, en el
// mismo sitio de siempre; lector y workers no deciden nada, solo encuentran ese buffer por la tabla de paginas
// (FindLiveBuffer). No cambia registros ni nada de lo que se compara al empalmar (Weave::Registers). Lo unico que podria
// romper la confianza es una union (JoinOverlap: baja de buffers que una parcela ya tomo): por eso no se ensancha si
// algo registrado toca el bloque (+1 pagina a cada lado), y las uniones que aun asi salgan se cuentan.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace MallasNativas {

constexpr uint64_t VertexBlock = 0x298, IndexBlock = 0x2a0;
constexpr uint64_t SlotFirst = 0x8, SlotStride = 0x28, SlotCount = 14;
constexpr uint32_t ExternFlag = 0x800u, AliasFlag = 0x400u;
constexpr uint64_t MaxBlock = uint64_t {256} << 20u;
constexpr uint64_t MaxWiden = uint64_t {8} << 20u; // (un bloque mayor no se ensancha: buffer de 8 MiB como tope)

// (KYTY_MALLAS_AHORRO=1, con KYTY_MALLAS_NATIVAS=1; APAGADO por defecto hasta probarlo) El buffer de malla entera se
// retira al destruirse la malla (0xaa1d10), por el camino de baja normal de la cache (UntrackMemory + DeleteBuffer:
// Unregister mueve la epoca de registro, la tabla de paginas deja de apuntarlo y el hueco lo guarda EraseRetired
// mientras un worker lo tenga), en el colector de cada flip del hilo GPU (RunGarbageCollector, junto a
// RetireStaleBuffers, que hace lo mismo a los 30 s). Solo si el buffer es EXACTAMENTE el creado por la malla (ni unido
// ni crecido), sin uso de la GPU en los ultimos RetireIdleTicks flips, sin bytes de la GPU, sin lecturas BDA, y ninguna
// malla viva tiene ya un bloque dentro (memoria reutilizada). Lector y workers siguen resolviendo por la tabla de paginas:
// nadie decide nada con el tiempo; la baja es la del colector de siempre.
inline bool Ahorro() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MALLAS_AHORRO");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
constexpr uint64_t RetireIdleTicks = 3;     // (flips sin uso antes de retirarlo: una parcela no cruza un flip)
constexpr size_t   MaxDead         = 65536; // (cola de bajas pendientes; llena: el colector de 30 s se encarga)
constexpr uint32_t MaxTries        = 600;   // (~10 s a 60 fps)

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MALLAS_NATIVAS");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// Las secciones de una malla (V# propios, 0x800 sin 0x400) leidas de la CMesh: base y bytes.
struct Section {
	uint64_t base = 0, size = 0;
};

struct Block {
	uint64_t end = 0, owner = 0;
	uint64_t wlo = 0, whi = 0; // (KYTY_MALLAS_AHORRO: paginas del buffer entero creado; 0 si no se ensancho)
	uint32_t sections = 0;  // (V# de la malla dentro del bloque)
	bool     widened  = false;
};

struct Registry {
	std::mutex                                       mutex;
	std::map<uint64_t, Block>                        blocks;   // inicio -> bloque
	std::unordered_map<uint64_t, std::vector<uint64_t>> by_owner; // CMesh -> inicios
	std::atomic<uint64_t> meshes {0}, built {0}, freed {0}, overlapped {0};
	std::atomic<uint64_t> widened {0}, widened_bytes {0}, avoided {0}, refused_overlap {0}, refused_big {0};
	std::atomic<uint64_t> joins_by_widen {0}, regions_extra {0}, requested_bytes {0};
	std::atomic<uint64_t> lo {UINT64_MAX}, hi {0};
	std::atomic<int64_t>  last_log {0};
	// (KYTY_MALLAS_AHORRO) Bajas de mallas con buffer entero, pendientes del colector del hilo GPU.
	struct Dead {
		uint64_t lo = 0, hi = 0; // (paginas del buffer creado: Decide)
		uint32_t tries = 0;      // (flips que se quedo por uso reciente; pasado MaxTries, al colector de 30 s)
	};
	std::vector<Dead>     dead;
	std::atomic<uint64_t> retired {0}, retired_bytes {0}, kept_recent {0}, kept_changed {0}, kept_reused {0},
	    kept_gpu {0}, dead_dropped {0}, retired_recent {0};
};

inline Registry& Get() {
	static Registry r;
	return r;
}

// (hilo del juego, 0xaa06a0 al volver) Pura: los bloques de una malla desde sus secciones. `other` = el otro bloque.
inline uint64_t BlockEnd(const std::vector<Section>& sections, uint64_t block, uint64_t other, uint32_t* count) {
	uint64_t end = 0;
	uint32_t n   = 0;
	for (const auto& s: sections) {
		if (s.size == 0 || s.base < block || s.base - block >= MaxBlock) continue;
		if (other > block && s.base >= other) continue; // (datos del otro bloque)
		end = std::max(end, s.base + s.size);
		n++;
	}
	if (count != nullptr) *count = n;
	return end;
}

inline void Erase(Registry& r, std::map<uint64_t, Block>::iterator it) {
	if (it->second.widened && it->second.whi > it->second.wlo && Ahorro()) {
		if (r.dead.size() < MaxDead)
			r.dead.push_back({it->second.wlo, it->second.whi});
		else
			r.dead_dropped.fetch_add(1, std::memory_order_relaxed);
	}
	auto o = r.by_owner.find(it->second.owner);
	if (o != r.by_owner.end()) {
		auto& v = o->second;
		v.erase(std::remove(v.begin(), v.end(), it->first), v.end());
		if (v.empty()) r.by_owner.erase(o);
	}
	r.blocks.erase(it);
}

inline void Build(uint64_t mesh, uint64_t vblock, uint64_t iblock, const std::vector<Section>& sections) {
	auto& r = Get();
	r.built.fetch_add(1, std::memory_order_relaxed);
	std::lock_guard lock(r.mutex);
	// (La misma CMesh construida otra vez sin destruirse: sus bloques viejos fuera.)
	if (auto o = r.by_owner.find(mesh); o != r.by_owner.end()) {
		const auto starts = o->second;
		for (const auto s: starts)
			if (auto it = r.blocks.find(s); it != r.blocks.end()) Erase(r, it);
	}
	for (const uint64_t block: {vblock, iblock}) {
		if (block == 0) continue;
		uint32_t       n   = 0;
		const uint64_t end = BlockEnd(sections, block, block == vblock ? iblock : vblock, &n);
		if (end <= block) continue;
		auto it = r.blocks.upper_bound(block);
		if (it != r.blocks.begin() && std::prev(it)->second.end > block) it = std::prev(it);
		while (it != r.blocks.end() && it->first < end) { // (memoria reutilizada: el bloque viejo fuera)
			auto next = std::next(it);
			r.overlapped.fetch_add(1, std::memory_order_relaxed);
			Erase(r, it);
			it = next;
		}
		r.blocks.emplace(block, Block {.end = end, .owner = mesh, .sections = n});
		r.by_owner[mesh].push_back(block);
		if (block < r.lo.load(std::memory_order_relaxed)) r.lo.store(block, std::memory_order_relaxed);
		if (end > r.hi.load(std::memory_order_relaxed)) r.hi.store(end, std::memory_order_relaxed);
	}
	r.meshes.store(r.by_owner.size(), std::memory_order_relaxed);
}

inline void Free(uint64_t mesh) {
	auto&           r = Get();
	std::lock_guard lock(r.mutex);
	auto            o = r.by_owner.find(mesh);
	if (o == r.by_owner.end()) return;
	const auto starts = o->second;
	for (const auto s: starts)
		if (auto it = r.blocks.find(s); it != r.blocks.end()) Erase(r, it);
	r.freed.fetch_add(1, std::memory_order_relaxed);
	r.meshes.store(r.by_owner.size(), std::memory_order_relaxed);
}

// (hilo GPU, solo al ir a crear) El bloque de malla que contiene [vaddr, vaddr + size) entero; false si ninguno.
inline bool Find(uint64_t vaddr, uint64_t size, uint64_t* lo, uint64_t* hi, uint32_t* sections) {
	auto& r = Get();
	if (vaddr < r.lo.load(std::memory_order_relaxed) || vaddr >= r.hi.load(std::memory_order_relaxed)) return false;
	std::lock_guard lock(r.mutex);
	auto            it = r.blocks.upper_bound(vaddr);
	if (it == r.blocks.begin()) return false;
	--it;
	if (vaddr + size > it->second.end) return false;
	*lo       = it->first;
	*hi       = it->second.end;
	*sections = it->second.sections;
	return true;
}

inline void MarkWidened(uint64_t lo, uint64_t wlo = 0, uint64_t whi = 0) {
	auto&           r = Get();
	std::lock_guard lock(r.mutex);
	if (auto it = r.blocks.find(lo); it != r.blocks.end()) {
		it->second.widened = true;
		it->second.wlo     = wlo;
		it->second.whi     = whi;
	}
}

// (hilo GPU, colector) Las bajas pendientes, de una vez.
inline void TakeDead(std::vector<Registry::Dead>* out) {
	auto&           r = Get();
	std::lock_guard lock(r.mutex);
	out->clear();
	out->swap(r.dead);
}

// (hilo GPU, colector) Una baja que se quedo por uso reciente: otra vez a la cola (hasta MaxTries).
inline void Requeue(Registry::Dead d) {
	auto& r = Get();
	if (++d.tries > MaxTries) {
		r.kept_recent.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	std::lock_guard lock(r.mutex);
	if (r.dead.size() < MaxDead) r.dead.push_back(d);
}

// (hilo GPU) Alguna malla viva con un bloque que toca [lo, hi): memoria reutilizada, el buffer se queda.
inline bool LiveOverlap(uint64_t lo, uint64_t hi) {
	auto&           r = Get();
	std::lock_guard lock(r.mutex);
	auto            it = r.blocks.lower_bound(lo);
	if (it != r.blocks.begin() && std::prev(it)->second.end > lo) return true;
	return it != r.blocks.end() && it->first < hi;
}

// La decision pura de retirar (simulada en tools/mallas-nativas-sim.cpp). `live` = hay buffer registrado en lo.
enum class Retire : uint8_t { Yes, Changed, Recent, Gpu, Reused };
inline Retire DecideRetire(const Registry::Dead& d, bool live, uint64_t buf_lo, uint64_t buf_size, bool gpu_or_bda,
                           uint64_t used_tick, uint64_t tick, bool reused) {
	if (!live || buf_lo != d.lo || buf_size != d.hi - d.lo) return Retire::Changed; // (unido, crecido o ya fuera)
	if (reused) return Retire::Reused;
	if (gpu_or_bda) return Retire::Gpu;
	if (used_tick + RetireIdleTicks > tick) return Retire::Recent;
	return Retire::Yes;
}

// La decision pura (simulada en tools/mallas-nativas-sim.cpp): el rango a crear. `any_overlap(a, b)` dice si algun
// buffer registrado toca [a, b). Devuelve false (crear como siempre) si no hay bloque, si es enorme o si ensanchar
// tocaria un buffer existente (eso uniria buffers: copia + baja que rechaza parcelas del weave).
template <typename Overlap>
inline bool Decide(uint64_t page, uint64_t vaddr, uint64_t size, uint64_t block_lo, uint64_t block_hi, Overlap&& any_overlap,
                   uint64_t* out_lo, uint64_t* out_hi) {
	if (block_hi <= block_lo || vaddr < block_lo || vaddr + size > block_hi) return false;
	const uint64_t lo = block_lo & ~(page - 1), hi = (block_hi + page - 1) & ~(page - 1);
	const uint64_t nlo = vaddr & ~(page - 1), nhi = (vaddr + size + page - 1) & ~(page - 1);
	if (lo == nlo && hi == nhi) return false; // (nada que ganar)
	if (hi - lo > MaxWiden) {
		Get().refused_big.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	// (Una pagina de margen a cada lado: ResolveOverlaps no tiene nada que unir ni salto de flujo que dar.)
	if (any_overlap(lo >= page ? lo - page : 0, hi + page)) {
		Get().refused_overlap.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	*out_lo = lo;
	*out_hi = hi;
	return true;
}

// Linea [mallas-nativas] cada 5 s (sale en el siguiente alta de malla o buffer creado; sin actividad, no sale).
inline void MaybeLog() {
	auto&      r   = Get();
	const auto now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	auto       last = r.last_log.load(std::memory_order_relaxed);
	if (now - last < 5 || !r.last_log.compare_exchange_strong(last, now)) return;
	uint64_t blocks = 0;
	{
		std::lock_guard lock(r.mutex);
		blocks = r.blocks.size();
	}
	const double mib   = 1024.0 * 1024.0;
	const double whole = double(r.widened_bytes.load()), asked = double(r.requested_bytes.load());
	std::printf("[mallas-nativas] usadas %llu (buffers sobre la malla entera) + %llu V# servidos sin buffer nuevo; "
	            "desconfiadas atribuibles %llu (uniones por ensanchar: deben ser 0), regiones extra %llu; "
	            "RAM ahorrada 0 MiB (la RAM del juego no se toca), VRAM: %.1f MiB en buffers de malla, %+.1f MiB frente a pedir "
	            "solo el rango; no ensanchadas: solape %llu, tamano %llu; mallas vivas %llu, bloques %llu, altas %llu, bajas %llu, "
	            "pisadas %llu; ahorro %s: VRAM devuelta %.1f MiB, buffers retirados %llu, desconfiadas atribuibles %llu (retiradas "
	            "con uso reciente: deben ser 0), se quedan: en uso %llu, cambiados %llu, reutilizada %llu, GPU/BDA %llu, cola llena %llu\n",
	            (unsigned long long)r.widened.load(), (unsigned long long)r.avoided.load(),
	            (unsigned long long)r.joins_by_widen.load(), (unsigned long long)r.regions_extra.load(), whole / mib,
	            (whole - asked) / mib, (unsigned long long)r.refused_overlap.load(), (unsigned long long)r.refused_big.load(),
	            (unsigned long long)r.meshes.load(), (unsigned long long)blocks, (unsigned long long)r.built.load(),
	            (unsigned long long)r.freed.load(), (unsigned long long)r.overlapped.load(), Ahorro() ? "on" : "off (KYTY_MALLAS_AHORRO=1)",
	            double(r.retired_bytes.load()) / mib, (unsigned long long)r.retired.load(), (unsigned long long)r.retired_recent.load(),
	            (unsigned long long)r.kept_recent.load(), (unsigned long long)r.kept_changed.load(),
	            (unsigned long long)r.kept_reused.load(), (unsigned long long)r.kept_gpu.load(), (unsigned long long)r.dead_dropped.load());
	std::fflush(stdout);
}

// (hilo del juego) La CMesh viva tras 0xaa06a0: sus secciones y bloques.
inline void OnBuild(uint64_t mesh) {
	if (mesh == 0) return;
	std::vector<Section> sections;
	sections.reserve(SlotCount);
	for (uint64_t i = 0; i < SlotCount; i++) {
		const uint64_t slot  = mesh + SlotFirst + i * SlotStride;
		const uint32_t flags = *reinterpret_cast<const uint32_t*>(slot + 0x18);
		const uint32_t size  = *reinterpret_cast<const uint32_t*>(slot + 0x20);
		if ((flags & ExternFlag) == 0 || (flags & AliasFlag) != 0 || size == 0) continue;
		const uint64_t base = uint64_t {*reinterpret_cast<const uint32_t*>(slot)} |
		                      (uint64_t {*reinterpret_cast<const uint16_t*>(slot + 4)} << 32u);
		sections.push_back({base, size});
	}
	Build(mesh, *reinterpret_cast<const uint64_t*>(mesh + VertexBlock), *reinterpret_cast<const uint64_t*>(mesh + IndexBlock),
	      sections);
	MaybeLog();
}

inline void OnFree(uint64_t mesh) {
	if (mesh != 0) Free(mesh);
}

} // namespace MallasNativas
