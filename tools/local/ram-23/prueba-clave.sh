#!/usr/bin/env bash
# (ram-23) La cache de otra build con el mismo traductor: SameTranslatorKey y RekeyDiskIndex, sacadas tal cual de pipelineCache.cpp, con
# un millon de claves al azar y el indice escrito y releido. Uso: prueba-clave.sh [carpeta]
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/../../.."; W="${1:-$(mktemp -d)}"; mkdir -p "$W"
P=src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp
saca() { awk -v f="$1" 'index($0,f){p=1} p{print} p&&/^\t}$/{exit}' $P; }
{
cat <<'C'
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#ifndef KYTY_TRANSLATOR_SOURCES
#define KYTY_TRANSLATOR_SOURCES "otro"
#endif
struct T {
static constexpr uint32_t PrefetchCacheMagic = 0x5346504bu, PrefetchCacheVersion = 1;
static std::string PrefetchCacheKeyTail(uint32_t s) { return "|features 123|subgroup " + std::to_string(s) + "|KYTY_LANE_LOCAL=|KYTY_CUBE_SEAM_FIX="; }
template <typename V>
C
saca "static void CachePut(std::vector<uint8_t>& out, const T& value)" | sed 's/const T& value/const V\& value/;s/is_trivially_copyable_v<T>/is_trivially_copyable_v<V>/;s/sizeof(T)/sizeof(V)/g'
saca "static bool SameTranslatorKey("; saca "static bool RekeyDiskIndex("; saca "static std::vector<size_t> VerifyPicks("
cat <<'C'
};
int main(int, char** v) {
	const std::string id = "PPSA01341|NVIDIA 1.2.3", rev = "deed5ee25f46c2e5a3dbe0e9a26557c13137c7fb", tail = T::PrefetchCacheKeyTail(32);
	const std::string good = id + "|" + rev + "|91234567|133793824000000000" + tail;
	uint64_t mal = 0, n = 0; const auto mira = [&](bool b, const char* q) { n++; if (!b && mal++ < 3) std::printf("  mal: %s\n", q); };
	mira(T::SameTranslatorKey(good, id, 32), "la suya");
	mira(!T::SameTranslatorKey(good, id, 64), "otro subgrupo"); mira(!T::SameTranslatorKey(good, id + "x", 32), "otra tarjeta");
	mira(!T::SameTranslatorKey(id + "|build abc" + tail, id, 32), "otra clave"); mira(!T::SameTranslatorKey("", id, 32) && !T::SameTranslatorKey(id, id, 32) && !T::SameTranslatorKey(id + tail, id, 32), "rota");
	mira(!T::SameTranslatorKey(id + "|" + rev + tail, id, 32), "sin tamano");
	std::mt19937_64 az(5);
	for (int i = 0; i < 1000000; i++) { // un caracter cambiado: solo vale si cambia una cifra del tamano o la fecha
		auto k = good; const size_t at = az() % k.size(); const char c = static_cast<char>(32 + az() % 95); const char old = k[at]; k[at] = c;
		const size_t a = id.size() + 1 + rev.size(), b = good.size() - tail.size();
		const bool   vale = c == old || (at > a && at < b && std::strchr("0123456789|-", c) != nullptr);
		mira(T::SameTranslatorKey(k, id, 32) == vale, k.c_str());
	}
	const std::filesystem::path f = std::filesystem::path(v[1]) / "x.idx";
	for (int i = 0; i < 300; i++) {
		std::vector<uint8_t> idx, ent(az() % 5000); for (auto& e: ent) e = static_cast<uint8_t>(az());
		T::CachePut(idx, T::PrefetchCacheMagic); T::CachePut(idx, T::PrefetchCacheVersion); T::CachePut(idx, static_cast<uint32_t>(good.size()));
		idx.insert(idx.end(), good.begin(), good.end()); const size_t at = idx.size(); idx.insert(idx.end(), ent.begin(), ent.end());
		const std::string key(1 + az() % 700, 'k');
		mira(T::RekeyDiskIndex(f, key, at, idx), "escribe");
		std::ifstream in(f, std::ios::binary); std::vector<uint8_t> r(std::istreambuf_iterator<char>(in), {});
		uint32_t h[3]; std::memcpy(h, r.data(), 12);
		mira(r == idx && h[0] == T::PrefetchCacheMagic && h[1] == 1 && h[2] == key.size() && std::equal(key.begin(), key.end(), r.begin() + 12) &&
		     std::equal(ent.begin(), ent.end(), r.begin() + 12 + key.size(), r.end()), "releido");
	}
	std::vector<uint8_t> x(50); auto y = x; mira(!T::RekeyDiskIndex("/no/existe/x", "k", 5, x) && x == y, "sin sitio: nada cambia");
	for (size_t c = 0; c < 3000; c++) for (size_t s: {0, 1, 2, 32}) {
		const auto p = T::VerifyPicks(c, s); mira(p.size() == std::min(c, s) && std::is_sorted(p.begin(), p.end()) && std::adjacent_find(p.begin(), p.end()) == p.end() && (p.empty() || (p[0] == 0 && p.back() < c && (p.size() < 2 || p.back() == c - 1))), "muestra");
	}
	std::printf("%llu casos, %llu mal\n", (unsigned long long)n, (unsigned long long)mal); return mal != 0;
}
C
} > "$W/clave.cpp"
F="$(sed -n 's/.*KYTY_TRANSLATOR_SOURCES) != "\([0-9a-f]*\)".*/\1/p' $P)"
g++ -std=c++20 -O1 "$W/clave.cpp" -o "$W/clave" && if "$W/clave" "$W" > "$W/clave.txt"; then echo "MAL: se aprovecha con otro traductor"; exit 1; else echo "con otro traductor: ninguna cache vieja vale"; fi
g++ -std=c++20 -O1 -fsanitize=address,undefined "-DKYTY_TRANSLATOR_SOURCES=\"$F\"" "$W/clave.cpp" -o "$W/clave" && "$W/clave" "$W"
