#pragma once

// KYTY_BARRIER_SITES=1 (medida, apagada por defecto): cada 5 s
//  [barrier-sites] las barreras completas (ALL_COMMANDS/MEMORY_WRITE -> ALL_COMMANDS/MEMORY_READ|WRITE)
//                  agrupadas por sitio del emulador (fichero:linea si pasa por CommandRecorder; si no,
//                  las 3 direcciones de retorno como RVA del exe, para resolver con el .map/.pdb) y por
//                  mascaras src/dst de etapas y accesos.
//  [copy-sites]    las copias (vkCmdCopy*) por sitio, con bytes (los de copias de bufer), y las subidas
//                  del emulador (bufer y textura) con bytes y cuantas repiten exactamente los mismos
//                  bytes que la subida anterior al mismo destino (hash muestreado: 1 de cada 8 subidas,
//                  3 trozos de 4 KB: inicio, medio y final, leidos con TryReadBacking).
// Apagada: una lectura de un bool estatico por llamada.

#include "kernel/memory.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <source_location>
#include <string>
#include <unordered_map>
#include <vector>

#include <xxhash.h>

#ifdef _WIN32
// Sin <windows.h>: su macro MemoryBarrier rompe vk::MemoryBarrier en quien incluya esta cabecera.
extern "C" __declspec(dllimport) unsigned short __stdcall RtlCaptureStackBackTrace(unsigned long, unsigned long, void**, unsigned long*);
// Base del exe sin GetModuleHandleW (choca con libloaderapi.h si otro .cpp ya incluyo windows.h).
extern "C" char __ImageBase;
#endif

namespace Libs::Graphics::BarrierSites {

inline bool Enabled() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_BARRIER_SITES");
		const bool  r     = value != nullptr && value[0] == '1';
		if (r) std::fprintf(stderr, "[barrier-sites] on (KYTY_BARRIER_SITES=1): full barriers and copies by site, every 5 s\n");
		return r;
	}();
	return on;
}

struct SiteKey {
	// file_name() es un literal estatico (estable); el source_location en si vive en la pila de
	// CommandRecorder y muere al volver (crash strrchr(0x80) en SiteName, medir-gpu 13/12 t=9.9).
	const char* file = nullptr;
	uint64_t    line = 0;
	uint64_t    rva[5] {};
	uint64_t                    src = 0, src_access = 0, dst = 0, dst_access = 0;
	bool operator==(const SiteKey& o) const {
		return file == o.file && line == o.line && std::memcmp(rva, o.rva, sizeof(rva)) == 0 && src == o.src &&
		       src_access == o.src_access && dst == o.dst && dst_access == o.dst_access;
	}
};
struct SiteKeyHash {
	size_t operator()(const SiteKey& k) const { return static_cast<size_t>(XXH3_64bits(&k, sizeof(k))); }
};
struct SiteValue {
	uint64_t count = 0;
	uint64_t bytes = 0;
};
struct UploadStat {
	uint64_t count = 0, bytes = 0, sampled = 0, repeated = 0;
};

struct State {
	std::mutex                                           mutex;
	std::unordered_map<SiteKey, SiteValue, SiteKeyHash>  barriers;
	std::unordered_map<SiteKey, SiteValue, SiteKeyHash>  copies;
	std::unordered_map<uint64_t, uint64_t>               last_hash; // destino -> hash de la ultima subida muestreada
	UploadStat                                           upload_buffer, upload_texture;
	std::chrono::steady_clock::time_point                last = std::chrono::steady_clock::now();
	std::atomic<uint64_t>                                upload_calls {0};
};
inline State& Get() {
	static State s;
	return s;
}

inline void FillSite(SiteKey& key, const std::source_location* loc) {
	if (loc != nullptr) {
		key.file = loc->file_name();
		key.line = loc->line();
		return;
	}
#ifdef _WIN32
	static const uint64_t base = reinterpret_cast<uint64_t>(&__ImageBase);
	void*                 frames[5] {};
	// Salta este marco; 5 marcos cubren los ganchos (barrierSink/barrierMerge) y el sitio del emulador.
	const unsigned short n = RtlCaptureStackBackTrace(1, 5, frames, nullptr);
	for (unsigned short i = 0; i < n; i++) key.rva[i] = reinterpret_cast<uint64_t>(frames[i]) - base;
#endif
}

inline std::string SiteName(const SiteKey& k) {
	char text[160];
	if (k.file != nullptr) {
		const char* file  = k.file;
		const char* slash = std::max(std::strrchr(file, '/'), std::strrchr(file, '\\'));
		std::snprintf(text, sizeof(text), "%s:%u", slash != nullptr ? slash + 1 : file, static_cast<unsigned>(k.line));
	} else {
		std::snprintf(text, sizeof(text), "rva:%llx<%llx<%llx<%llx<%llx", static_cast<unsigned long long>(k.rva[0]),
		              static_cast<unsigned long long>(k.rva[1]), static_cast<unsigned long long>(k.rva[2]),
		              static_cast<unsigned long long>(k.rva[3]), static_cast<unsigned long long>(k.rva[4]));
	}
	return text;
}

// Con el mutex tomado.
inline void ReportLocked(State& s) {
	const auto   now = std::chrono::steady_clock::now();
	const double sec = std::chrono::duration<double>(now - s.last).count();
	if (sec < 5.0) return;
	s.last = now;
	using Item = std::pair<SiteKey, SiteValue>;
	const auto top = [](auto& map, size_t max) {
		std::vector<Item> items(map.begin(), map.end());
		std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.second.count > b.second.count; });
		if (items.size() > max) items.resize(max);
		return items;
	};
	std::string line;
	uint64_t    total = 0;
	for (const auto& [k, v]: s.barriers) total += v.count;
	char part[320];
	std::snprintf(part, sizeof(part), "[barrier-sites] %.1f s: full %.0f/s |", sec, static_cast<double>(total) / sec);
	line += part;
	for (const auto& [k, v]: top(s.barriers, 14)) {
		std::snprintf(part, sizeof(part), " %s=%.0f/s(src=%llx sa=%llx dst=%llx da=%llx)", SiteName(k).c_str(),
		              static_cast<double>(v.count) / sec, static_cast<unsigned long long>(k.src),
		              static_cast<unsigned long long>(k.src_access), static_cast<unsigned long long>(k.dst),
		              static_cast<unsigned long long>(k.dst_access));
		line += part;
	}
	std::fprintf(stderr, "%s\n", line.c_str());
	line.clear();
	std::snprintf(part, sizeof(part), "[copy-sites] %.1f s:", sec);
	line += part;
	for (const auto& [k, v]: top(s.copies, 12)) {
		std::snprintf(part, sizeof(part), " %s=%.0f/s,%.2fMB/s", SiteName(k).c_str(), static_cast<double>(v.count) / sec,
		              static_cast<double>(v.bytes) / sec / 1e6);
		line += part;
	}
	const auto up = [&](const char* name, const UploadStat& u) {
		std::snprintf(part, sizeof(part), " | %s %.0f/s %.2fMB/s same-bytes %llu/%llu sampled (%.0f%%)", name,
		              static_cast<double>(u.count) / sec, static_cast<double>(u.bytes) / sec / 1e6,
		              static_cast<unsigned long long>(u.repeated), static_cast<unsigned long long>(u.sampled),
		              u.sampled != 0 ? 100.0 * static_cast<double>(u.repeated) / static_cast<double>(u.sampled) : 0.0);
		line += part;
	};
	up("upload-buffer", s.upload_buffer);
	up("upload-texture", s.upload_texture);
	std::fprintf(stderr, "%s\n", line.c_str());
	s.barriers.clear();
	s.copies.clear();
	s.upload_buffer = {};
	s.upload_texture = {};
	if (s.last_hash.size() > 65536) s.last_hash.clear();
}

inline void NoteFullBarrier(const std::source_location* loc, uint64_t src, uint64_t src_access, uint64_t dst,
                            uint64_t dst_access) {
	SiteKey key;
	FillSite(key, loc);
	key.src = src, key.src_access = src_access, key.dst = dst, key.dst_access = dst_access;
	auto&            s = Get();
	std::scoped_lock lock(s.mutex);
	s.barriers[key].count++;
	ReportLocked(s);
}

inline void NoteCopy(const std::source_location* loc, uint64_t bytes) {
	SiteKey key;
	FillSite(key, loc);
	auto&            s = Get();
	std::scoped_lock lock(s.mutex);
	auto&            v = s.copies[key];
	v.count++;
	v.bytes += bytes;
	ReportLocked(s);
}

// Subida del emulador: destination identifica el destino (bufer+offset o imagen), guest_address/size los
// bytes del juego que se suben.
inline void NoteUpload(bool texture, uint64_t destination, uint64_t guest_address, uint64_t size) {
	auto&    s       = Get();
	const bool sample = (s.upload_calls.fetch_add(1, std::memory_order_relaxed) & 7) == 0 && size != 0;
	uint64_t hash    = 0;
	if (sample) {
		constexpr uint64_t Chunk = 4096;
		thread_local uint8_t data[Chunk * 3];
		const uint64_t     offsets[3] = {0, size / 2, size > Chunk ? size - Chunk : 0};
		uint64_t           used       = 0;
		for (uint64_t o: offsets) {
			const uint64_t n = std::min(Chunk, size - std::min(o, size));
			if (n == 0) continue;
			if (!Libs::LibKernel::Memory::TryReadBacking(guest_address + o, data + used, n)) std::memset(data + used, 0, n);
			used += n;
		}
		hash = XXH3_64bits_withSeed(data, used, size);
	}
	std::scoped_lock lock(s.mutex);
	auto&            u = texture ? s.upload_texture : s.upload_buffer;
	u.count++;
	u.bytes += size;
	if (sample) {
		u.sampled++;
		auto [it, inserted] = s.last_hash.try_emplace(destination, hash);
		if (!inserted) {
			u.repeated += it->second == hash ? 1 : 0;
			it->second = hash;
		}
	}
	ReportLocked(s);
}

// Bytes de una copia de bufer (vkCmdCopyBuffer / vkCmdCopyBuffer2); 0 para las demas.
inline uint64_t CopyBytes(VkBuffer, VkBuffer, uint32_t count, const VkBufferCopy* regions) {
	uint64_t total = 0;
	for (uint32_t i = 0; i < count; i++) total += regions[i].size;
	return total;
}
inline uint64_t CopyBytes(const VkCopyBufferInfo2* info) {
	uint64_t total = 0;
	for (uint32_t i = 0; info != nullptr && i < info->regionCount; i++) total += info->pRegions[i].size;
	return total;
}
template <typename... A>
inline uint64_t CopyBytes(A...) {
	return 0;
}

} // namespace Libs::Graphics::BarrierSites
