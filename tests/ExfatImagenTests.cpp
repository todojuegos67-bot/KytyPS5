// (exfat) local/exfat-imagen: images made by a generator of this test (checked by fsck.exfat when it is installed)
// and by mkfs.exfat, compared byte by byte with the original files (whole files, thousands of random reads, several
// threads at once), and damaged on purpose (FAT, chains, boot sector, entry sets, random bytes): every fault must be
// found (an error, never a hang or a crash). With KYTY_EXFAT_TEST_ARCHIVE the same image also goes through
// common/archive.cpp ("img.exfat!/dir/file") when this test is built with it.
#include "local/exfat-imagen.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <map>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#if defined(KYTY_EXFAT_TEST_ARCHIVE)
#include "common/archive.h"
#include "common/file.h"
#include "common/stringUtils.h"
#endif

#if defined(_WIN32)
#define popen  _popen
#define pclose _pclose
#endif

namespace fs = std::filesystem;

namespace {

std::atomic<int>     g_checks {0};
std::vector<uint8_t> g_upcase; // mkfs.exfat's up-case table (empty: the generator's own)

void Check(bool value, const std::string& text) {
	g_checks++;
	if (!value) {
		std::fprintf(stderr, "ExfatImagenTests: FALLO: %s\n", text.c_str());
		std::abort();
	}
}

// ---- The generator: an exFAT volume from a tree of files, with the layout chosen by the test. ----

struct GenFile {
	std::string          path; // UTF-8, '/'
	bool                 dir = false;
	std::vector<uint8_t> data;
	bool                 contiguous = false; // NoFatChain
	// Filled by the generator.
	uint32_t              first = 0;
	std::vector<uint32_t> clusters;
	uint64_t              entry_offset = 0; // the image offset of its 0x85 entry
};

std::vector<uint16_t> Utf16(const std::string& s) {
	std::vector<uint16_t> out;
	for (size_t i = 0; i < s.size();) {
		const auto c = static_cast<uint8_t>(s[i]);
		uint32_t   cp;
		int        n;
		if (c < 0x80) cp = c, n = 1;
		else if ((c >> 5u) == 6) cp = c & 0x1Fu, n = 2;
		else if ((c >> 4u) == 14) cp = c & 0x0Fu, n = 3;
		else cp = c & 0x07u, n = 4;
		for (int k = 1; k < n; k++) cp = (cp << 6u) | (static_cast<uint8_t>(s[i + k]) & 0x3Fu);
		i += n;
		if (cp >= 0x10000) {
			cp -= 0x10000;
			out.push_back(static_cast<uint16_t>(0xD800 + (cp >> 10u)));
			out.push_back(static_cast<uint16_t>(0xDC00 + (cp & 0x3FFu)));
		} else {
			out.push_back(static_cast<uint16_t>(cp));
		}
	}
	return out;
}

void Put16(std::vector<uint8_t>& b, size_t at, uint16_t v) {
	b[at] = v & 0xFF;
	b[at + 1] = v >> 8u;
}
void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v) {
	for (int i = 0; i < 4; i++) b[at + i] = (v >> (8 * i)) & 0xFF;
}
void Put64(std::vector<uint8_t>& b, size_t at, uint64_t v) {
	for (int i = 0; i < 8; i++) b[at + i] = (v >> (8 * i)) & 0xFF;
}

class Generator {
public:
	Generator(uint32_t sector_shift, uint32_t spc_shift, uint32_t clusters, uint32_t seed)
	    : m_ss(sector_shift), m_cs(sector_shift + spc_shift), m_count(clusters), m_rng(seed) {
		const uint64_t sector = 1ull << m_ss;
		m_fat_offset_s        = 24;
		m_fat_len_s           = static_cast<uint32_t>(((uint64_t {clusters} + 2) * 4 + sector - 1) / sector);
		const uint64_t spc    = 1ull << spc_shift;
		m_heap_s              = static_cast<uint32_t>(((m_fat_offset_s + m_fat_len_s + spc - 1) / spc) * spc);
		m_volume_s            = m_heap_s + (uint64_t {clusters} << spc_shift);
		m_image.assign(m_volume_s << m_ss, 0);
		m_fat.assign(clusters + 2, 0);
		m_fat[0] = 0xFFFFFFF8u;
		m_fat[1] = 0xFFFFFFFFu;
		m_used.assign(clusters + 2, false);
	}

	[[nodiscard]] uint64_t ClusterBytes() const { return 1ull << m_cs; }
	[[nodiscard]] uint64_t ClusterOffset(uint32_t c) const { return (uint64_t {m_heap_s} << m_ss) + (uint64_t {c - 2} << m_cs); }
	[[nodiscard]] uint64_t FatOffset() const { return uint64_t {m_fat_offset_s} << m_ss; }

	// Clusters for n bytes: contiguous (the first free run) or scattered at random.
	std::vector<uint32_t> Allocate(uint64_t bytes, bool contiguous) {
		const uint64_t        n = (bytes + ClusterBytes() - 1) / ClusterBytes();
		std::vector<uint32_t> out;
		if (n == 0) return out;
		if (contiguous) {
			for (uint32_t c = 2; c + n <= m_count + 2; c++) {
				bool free = true;
				for (uint32_t k = 0; k < n && free; k++) free = !m_used[c + k];
				if (free) {
					for (uint32_t k = 0; k < n; k++) out.push_back(c + k), m_used[c + k] = true;
					return out;
				}
			}
			std::fprintf(stderr, "generator: volume full (contiguous)\n");
			std::abort();
		}
		std::vector<uint32_t> free;
		for (uint32_t c = 2; c < m_count + 2; c++)
			if (!m_used[c]) free.push_back(c);
		if (free.size() < n) {
			std::fprintf(stderr, "generator: volume full\n");
			std::abort();
		}
		std::shuffle(free.begin(), free.end(), m_rng);
		out.assign(free.begin(), free.begin() + static_cast<int64_t>(n));
		// Mostly out of order, sometimes a few in a row (runs that merge into one piece of the reader).
		for (auto c: out) m_used[c] = true;
		for (size_t i = 0; i < out.size(); i++) {
			const auto next = i + 1 < out.size() ? out[i + 1] : 0xFFFFFFFFu;
			m_fat[out[i]]   = next;
		}
		return out;
	}

	void Write(const std::vector<uint32_t>& clusters, const std::vector<uint8_t>& data) {
		for (size_t i = 0; i < clusters.size(); i++) {
			const uint64_t from = i * ClusterBytes();
			const uint64_t n    = std::min<uint64_t>(ClusterBytes(), data.size() - from);
			std::memcpy(m_image.data() + ClusterOffset(clusters[i]), data.data() + from, n);
		}
	}

	static uint16_t NameHash(const std::vector<uint16_t>& name) {
		uint16_t h = 0;
		static const std::vector<uint16_t> map = [] {
			std::vector<uint16_t> m(65536);
			for (uint32_t c = 0; c < 65536; c++) m[c] = static_cast<uint16_t>(c >= 'a' && c <= 'z' ? c - 32 : c);
			if (!g_upcase.empty()) { // (the compressed table: 0xFFFF n = n characters that map to themselves)
				uint32_t c = 0;
				for (size_t i = 0; i + 1 < g_upcase.size() && c < 65536; i += 2) {
					const uint16_t v = static_cast<uint16_t>(g_upcase[i] | g_upcase[i + 1] << 8);
					if (v == 0xFFFF && i + 3 < g_upcase.size()) {
						const uint16_t n = static_cast<uint16_t>(g_upcase[i + 2] | g_upcase[i + 3] << 8);
						for (uint32_t k = 0; k < n && c < 65536; k++, c++) m[c] = static_cast<uint16_t>(c);
						i += 2;
					} else {
						m[c++] = v;
					}
				}
			}
			return m;
		}();
		for (auto c: name) {
			c = map[c];
			for (int k = 0; k < 2; k++) {
				const uint8_t b = k == 0 ? (c & 0xFF) : (c >> 8u);
				h               = static_cast<uint16_t>(((h & 1u) != 0 ? 0x8000u : 0u) + (h >> 1u) + b);
			}
		}
		return h;
	}

	// The 0x85/0xC0/0xC1 set of one entry.
	static std::vector<uint8_t> EntrySet(const std::string& name, bool dir, uint64_t size, uint32_t first, bool contiguous) {
		const auto     u16 = Utf16(name);
		const uint32_t names = static_cast<uint32_t>((u16.size() + 14) / 15);
		std::vector<uint8_t> e((2 + names) * 32, 0);
		e[0] = 0x85;
		e[1] = static_cast<uint8_t>(1 + names);
		Put16(e, 4, dir ? 0x10 : 0x20);
		uint8_t* st = e.data() + 32;
		st[0]       = 0xC0;
		st[1]       = static_cast<uint8_t>(0x01 | (contiguous ? 0x02 : 0));
		st[3]       = static_cast<uint8_t>(u16.size());
		Put16(e, 32 + 4, NameHash(u16));
		Put64(e, 32 + 8, size);
		Put32(e, 32 + 20, first);
		Put64(e, 32 + 24, size);
		for (uint32_t k = 0; k < names; k++) {
			e[(2 + k) * 32] = 0xC1;
			for (uint32_t c = 0; c < 15 && k * 15 + c < u16.size(); c++) Put16(e, (2 + k) * 32 + 2 + c * 2, u16[k * 15 + c]);
		}
		uint16_t sum = 0;
		for (size_t b = 0; b < e.size(); b++) {
			if (b == 2 || b == 3) continue;
			sum = static_cast<uint16_t>(((sum & 1u) != 0 ? 0x8000u : 0u) + (sum >> 1u) + e[b]);
		}
		Put16(e, 2, sum);
		return e;
	}

	// Builds the volume: `files` must list each directory before what it holds (paths with '/').
	std::vector<uint8_t> Build(std::vector<GenFile>& files) {
		// Bitmap and up-case table first (contiguous, as mkfs.exfat).
		const uint64_t bitmap_bytes = (m_count + 7) / 8;
		auto           bitmap_cl    = Allocate(bitmap_bytes, true);
		for (size_t i = 0; i + 1 < bitmap_cl.size(); i++) m_fat[bitmap_cl[i]] = bitmap_cl[i + 1];
		m_fat[bitmap_cl.back()] = 0xFFFFFFFFu;
		// mkfs.exfat's own (compressed) table when it is installed (fsck.exfat 1.2.2 does not read a full 128 KiB one).
		std::vector<uint8_t> upcase = g_upcase;
		if (upcase.empty()) {
			upcase.resize(128 * 1024);
			for (uint32_t c = 0; c < 65536; c++) Put16(upcase, c * 2, static_cast<uint16_t>(c >= 'a' && c <= 'z' ? c - 32 : c));
		}
		uint32_t up_sum = 0;
		for (auto b: upcase) up_sum = ((up_sum & 1u) != 0 ? 0x80000000u : 0u) + (up_sum >> 1u) + b;
		auto up_cl = Allocate(upcase.size(), true);
		for (size_t i = 0; i + 1 < up_cl.size(); i++) m_fat[up_cl[i]] = up_cl[i + 1];
		m_fat[up_cl.back()] = 0xFFFFFFFFu;
		Write(up_cl, upcase);
		// The files' data.
		// (Contiguous ones first: the scattered ones break the free space into small runs.)
		for (int pass = 0; pass < 2; pass++)
			for (auto& f: files) {
				if (f.dir || f.contiguous != (pass == 0)) continue;
				f.clusters = Allocate(f.data.size(), f.contiguous);
				f.first    = f.clusters.empty() ? 0 : f.clusters[0];
				Write(f.clusters, f.data);
			}
		// Directories bottom-up (deepest first).
		std::vector<size_t> dirs;
		for (size_t i = 0; i < files.size(); i++)
			if (files[i].dir) dirs.push_back(i);
		std::sort(dirs.begin(), dirs.end(), [&](size_t a, size_t b) {
			return std::count(files[a].path.begin(), files[a].path.end(), '/') > std::count(files[b].path.begin(), files[b].path.end(), '/');
		});
		const auto parent_of = [](const std::string& p) { const auto s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); };
		const auto name_of   = [](const std::string& p) { const auto s = p.rfind('/'); return s == std::string::npos ? p : p.substr(s + 1); };
		const auto contents  = [&](const std::string& dir, std::vector<size_t>* who, std::vector<size_t>* at) {
			std::vector<uint8_t> d;
			for (size_t i = 0; i < files.size(); i++) {
				if (parent_of(files[i].path) != dir) continue;
				const auto& f   = files[i];
				const auto  set = EntrySet(name_of(f.path), f.dir, f.dir ? f.clusters.size() * ClusterBytes() : f.data.size(), f.first, f.contiguous);
				who->push_back(i);
				at->push_back(d.size());
				d.insert(d.end(), set.begin(), set.end());
			}
			return d;
		};
		const auto place = [&](std::vector<uint8_t>& d, const std::vector<uint32_t>& cl, const std::vector<size_t>& who, const std::vector<size_t>& at) {
			d.resize(cl.size() * ClusterBytes(), 0);
			Write(cl, d);
			for (size_t k = 0; k < who.size(); k++) {
				const uint64_t off = at[k];
				files[who[k]].entry_offset = ClusterOffset(cl[off / ClusterBytes()]) + off % ClusterBytes();
			}
		};
		for (auto i: dirs) {
			std::vector<size_t> who, at;
			auto                d = contents(files[i].path, &who, &at);
			if (d.empty()) d.resize(32, 0);
			files[i].clusters = Allocate(d.size(), files[i].contiguous);
			files[i].first    = files[i].clusters[0];
			place(d, files[i].clusters, who, at);
		}
		// The root: bitmap, up-case, label, then its entries (always through the FAT).
		std::vector<size_t> who, at;
		std::vector<uint8_t> root(96, 0);
		root[0] = 0x83; // empty volume label
		root[32] = 0x81;
		Put32(root, 32 + 20, bitmap_cl[0]);
		Put64(root, 32 + 24, bitmap_bytes);
		root[64] = 0x82;
		Put32(root, 64 + 4, up_sum);
		Put32(root, 64 + 20, up_cl[0]);
		Put64(root, 64 + 24, upcase.size());
		auto rest = contents("", &who, &at);
		for (auto& a: at) a += root.size();
		root.insert(root.end(), rest.begin(), rest.end());
		root.resize(root.size() + 32, 0);
		m_root = Allocate(root.size(), false);
		place(root, m_root, who, at);
		// The bitmap.
		std::vector<uint8_t> bitmap(bitmap_bytes, 0);
		for (uint32_t c = 2; c < m_count + 2; c++)
			if (m_used[c]) bitmap[(c - 2) / 8] |= static_cast<uint8_t>(1u << ((c - 2) % 8));
		Write(bitmap_cl, bitmap);
		// The FAT (contiguous files keep 0 in it: NoFatChain).
		for (auto& f: files)
			if (f.contiguous)
				for (auto c: f.clusters) m_fat[c] = 0;
		for (size_t c = 0; c < m_fat.size(); c++) Put32(m_image, FatOffset() + c * 4, m_fat[c]);
		// The boot region (and its backup).
		std::vector<uint8_t> boot(12ull << m_ss, 0);
		boot[0] = 0xEB, boot[1] = 0x76, boot[2] = 0x90;
		std::memcpy(boot.data() + 3, "EXFAT   ", 8);
		Put64(boot, 72, m_volume_s);
		Put32(boot, 80, m_fat_offset_s);
		Put32(boot, 84, m_fat_len_s);
		Put32(boot, 88, m_heap_s);
		Put32(boot, 92, m_count);
		Put32(boot, 96, m_root[0]);
		Put32(boot, 100, 0x12345678);
		Put16(boot, 104, 0x0100);
		boot[108] = static_cast<uint8_t>(m_ss);
		boot[109] = static_cast<uint8_t>(m_cs - m_ss);
		boot[110] = 1;
		boot[111] = 0x80;
		boot[112] = 0xFF;
		for (uint32_t s = 1; s <= 8; s++) {
			boot[(s << m_ss) - 2] = 0x55;
			boot[(s << m_ss) - 1] = 0xAA;
		}
		boot[510] = 0x55, boot[511] = 0xAA;
		uint32_t sum = 0;
		for (uint64_t i = 0; i < (11ull << m_ss); i++) {
			if (i == 106 || i == 107 || i == 112) continue;
			sum = ((sum & 1u) != 0 ? 0x80000000u : 0u) + (sum >> 1u) + boot[i];
		}
		for (uint64_t i = 11ull << m_ss; i < (12ull << m_ss); i += 4) Put32(boot, i, sum);
		std::memcpy(m_image.data(), boot.data(), boot.size());
		std::memcpy(m_image.data() + boot.size(), boot.data(), boot.size());
		return m_image;
	}

	[[nodiscard]] const std::vector<uint32_t>& RootClusters() const { return m_root; }

private:
	uint32_t              m_ss, m_cs, m_count;
	std::mt19937          m_rng;
	uint32_t              m_fat_offset_s = 0, m_fat_len_s = 0, m_heap_s = 0;
	uint64_t              m_volume_s     = 0;
	std::vector<uint8_t>  m_image;
	std::vector<uint32_t> m_fat;
	std::vector<bool>     m_used;
	std::vector<uint32_t> m_root;
};

void WriteFile(const fs::path& p, const std::vector<uint8_t>& d) {
	std::ofstream o(p, std::ios::binary | std::ios::trunc);
	o.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
	Check(o.good(), "escribir " + p.string());
}

std::vector<uint8_t> Random(std::mt19937& rng, size_t n) {
	std::vector<uint8_t> d(n);
	for (auto& b: d) b = static_cast<uint8_t>(rng());
	return d;
}

// The test tree: the game's shape (eboot.bin, sce_sys/param.json), fragmented and contiguous files, sizes around the
// cluster's, 0 bytes, long and Unicode names, a deep chain of folders and a folder of many files (its own chain).
std::vector<GenFile> Tree(std::mt19937& rng, uint64_t cluster) {
	std::vector<GenFile> t;
	const auto file = [&](const std::string& p, size_t n, bool contiguous) {
		GenFile f;
		f.path       = p;
		f.data       = Random(rng, n);
		f.contiguous = contiguous;
		t.push_back(std::move(f));
	};
	const auto dir = [&](const std::string& p, bool contiguous) {
		GenFile f;
		f.path       = p;
		f.dir        = true;
		f.contiguous = contiguous;
		t.push_back(std::move(f));
	};
	file("eboot.bin", 300000, false);
	t.back().data[0] = 0x7F, t.back().data[1] = 'E', t.back().data[2] = 'L', t.back().data[3] = 'F';
	dir("sce_sys", false);
	{
		GenFile f;
		f.path        = "sce_sys/param.json";
		const char* j = "{\"titleId\":\"PPSA01341\",\"contentVersion\":\"01.007.000\"}";
		f.data.assign(j, j + std::strlen(j));
		t.push_back(std::move(f));
	}
	file("sce_sys/icon0.png", 0, false);
	dir("cp11demonssouls", true);
	dir("cp11demonssouls/dvdroot", false);
	for (uint64_t n: {uint64_t {0}, uint64_t {1}, cluster - 1, cluster, cluster + 1, 3 * cluster + 7})
		file("cp11demonssouls/dvdroot/size_" + std::to_string(n) + ".bin", static_cast<size_t>(n), (n & 1u) != 0);
	file("cp11demonssouls/dvdroot/grande_fragmentado.bnk", 2u << 20u, false);
	file("cp11demonssouls/dvdroot/grande_contiguo.bnk", (3u << 20u) + 12345, true);
	// Long and Unicode names (255 UTF-16 units; ñ, accents, CJK, a pair of surrogates).
	file("cp11demonssouls/" + std::string(255, 'L'), 5000, false);
	file("cp11demonssouls/Ñandú_añejo_ÁÉÍÓÚ.txt", 777, false);
	file("cp11demonssouls/日本語のファイル名.dat", 4096, true);
	file("cp11demonssouls/emoji_😀_🎮.bin", 12, false);
	file("cp11demonssouls/MayusculasMezcladas.Bin", 100, false);
	// A folder of many files: its entries span several clusters (a fragmented directory).
	dir("cp11demonssouls/dvdroot/map", false);
	dir("cp11demonssouls/dvdroot/map/mapstudio", false);
	for (int i = 0; i < 400; i++) {
		char n[96];
		std::snprintf(n, sizeof(n), "cp11demonssouls/dvdroot/map/mapstudio/m%02d_%02d_00_00_con_un_nombre_largo.msb", i / 10, i % 10);
		file(n, static_cast<size_t>(rng() % 9000), (i % 3) == 0);
	}
	// 40 folders deep.
	std::string deep = "profundo";
	dir(deep, false);
	for (int i = 0; i < 40; i++) {
		deep += "/d" + std::to_string(i);
		dir(deep, (i % 2) == 0);
	}
	file(deep + "/hoja.bin", 9999, false);
	dir("vacio", false);
	return t;
}

struct Model {
	std::map<std::string, std::vector<uint8_t>> files;
	std::map<std::string, std::set<std::string>> dirs;
};

Model ModelOf(const std::vector<GenFile>& t) {
	Model m;
	m.dirs[""];
	for (const auto& f: t) {
		const auto s      = f.path.rfind('/');
		const auto parent = s == std::string::npos ? std::string() : f.path.substr(0, s);
		m.dirs[parent].insert(s == std::string::npos ? f.path : f.path.substr(s + 1));
		if (f.dir) m.dirs[f.path];
		else m.files[f.path] = f.data;
	}
	return m;
}

void CompareTree(const ExfatImagen::Imagen& img, const Model& m) {
	for (const auto& [dir, names]: m.dirs) {
		const auto list = img.Listar(dir);
		std::set<std::string> got;
		for (const auto& h: list) got.insert(h.nombre);
		Check(got == names, "lista de /" + dir);
		const auto e = img.Buscar(dir);
		Check(e && !e->archivo, "directorio /" + dir);
	}
	for (const auto& [path, data]: m.files) {
		const auto e = img.Buscar(path);
		Check(e && e->archivo && e->tamano == data.size(), "archivo /" + path);
		std::vector<uint8_t> got(data.size() + 16, 0xCC);
		const auto           n = img.Leer(e->id, 0, data.size() + 16, got.data());
		Check(n == data.size() && std::equal(data.begin(), data.end(), got.begin()), "contenido de /" + path);
	}
}

void RandomReads(const ExfatImagen::Imagen& img, const Model& m, uint32_t seed, int reads) {
	std::mt19937                       rng(seed);
	std::vector<const std::string*>    names;
	for (const auto& [p, d]: m.files) names.push_back(&p);
	std::vector<uint8_t> buf;
	for (int i = 0; i < reads; i++) {
		const auto& path = *names[rng() % names.size()];
		const auto& data = m.files.at(path);
		const auto  e    = img.Buscar(path);
		Check(e.has_value(), "buscar " + path);
		const uint64_t size   = data.size();
		const uint64_t offset = size == 0 ? rng() % 8 : rng() % (size + size / 8 + 2);
		const uint64_t want   = (rng() % 4 == 0) ? rng() % (size + 70000) : rng() % 70000;
		buf.assign(want + 1, 0xCD);
		const auto     got    = img.Leer(e->id, offset, want, buf.data());
		const uint64_t expect = offset >= size ? 0 : std::min(want, size - offset);
		if (got != expect || !std::equal(buf.begin(), buf.begin() + static_cast<int64_t>(got), data.begin() + static_cast<int64_t>(std::min(offset, size))) ||
		    buf[got] != 0xCD) {
			Check(false, "lectura al azar de " + path + " offset " + std::to_string(offset) + " tamano " + std::to_string(want));
		}
	}
}

std::string Run(const std::string& cmd) {
	std::string out;
	if (FILE* p = popen((cmd + " 2>&1").c_str(), "r")) {
		char b[512];
		while (std::fgets(b, sizeof(b), p) != nullptr) out += b;
		const int rc = pclose(p);
		out += "\n[rc=" + std::to_string(rc) + "]";
	}
	return out;
}

bool HaveTool(const char* tool) {
	return std::system((std::string("command -v ") + tool + " >/dev/null 2>&1").c_str()) == 0;
}

// Opens an image that must be rejected: the error must say something.
void MustFail(const fs::path& p, const std::string& what, const std::string& expect_in_error = {}) {
	std::string error;
	const auto  t0  = std::chrono::steady_clock::now();
	auto        img = ExfatImagen::Imagen::Abrir(p, &error);
	const auto  ms  = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
	Check(img == nullptr && !error.empty(), what + ": debe fallar con causa");
	Check(expect_in_error.empty() || error.find(expect_in_error) != std::string::npos, what + ": causa '" + error + "'");
	Check(ms < 5000, what + ": sin colgarse");
	std::printf("  %-44s -> %s\n", what.c_str(), error.c_str());
}

} // namespace

int main() {
	const auto dir = fs::temp_directory_path() / ("exfat_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	fs::create_directories(dir);
	const bool fsck = HaveTool("fsck.exfat");
	const bool mkfs = HaveTool("mkfs.exfat");
	std::printf("fsck.exfat: %s, mkfs.exfat: %s\n", fsck ? "si" : "no", mkfs ? "si" : "no");
	if (mkfs) { // the up-case table of mkfs.exfat
		const auto p = dir / "upcase.img";
		{
			std::ofstream o(p, std::ios::binary);
			o.seekp((8 << 20) - 1);
			o.put(0);
		}
		Run("mkfs.exfat '" + p.string() + "'");
		std::ifstream        in(p, std::ios::binary);
		std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		const auto u32 = [&](size_t o) { return static_cast<uint32_t>(d[o] | d[o + 1] << 8 | d[o + 2] << 16 | static_cast<uint32_t>(d[o + 3]) << 24); };
		const uint32_t ss = d[108], cs = d[109] + ss;
		const uint64_t heap = uint64_t {u32(88)} << ss, root = heap + (uint64_t {u32(96) - 2} << cs);
		for (int i = 0; i < 8; i++)
			if (d[root + i * 32] == 0x82) {
				const uint64_t at = heap + (uint64_t {u32(root + i * 32 + 20) - 2} << cs), n = u32(root + i * 32 + 24);
				g_upcase.assign(d.begin() + static_cast<int64_t>(at), d.begin() + static_cast<int64_t>(at + n));
			}
		std::printf("tabla de mayusculas de mkfs.exfat: %zu bytes\n", g_upcase.size());
	}

	struct Layout {
		uint32_t sector_shift, spc_shift, clusters;
	};
	const Layout layouts[] = {{9, 3, 6000}, {12, 0, 9000}, {9, 0, 60000}, {9, 7, 1200}};
	fs::path     main_image;
	Model        main_model;
	std::vector<GenFile> main_tree;
	uint32_t     main_root_cluster = 0;
	Generator*   main_gen          = nullptr;
	std::vector<std::unique_ptr<Generator>> gens;
	for (size_t li = 0; li < std::size(layouts); li++) {
		const auto& l = layouts[li];
		std::mt19937 rng(1000 + static_cast<uint32_t>(li));
		gens.push_back(std::make_unique<Generator>(l.sector_shift, l.spc_shift, l.clusters, 77 + static_cast<uint32_t>(li)));
		auto& gen  = *gens.back();
		auto  tree = Tree(rng, gen.ClusterBytes());
		const auto image = gen.Build(tree);
		const auto path  = dir / ("juego_" + std::to_string(li) + (li % 2 == 0 ? ".exfat" : ".img"));
		WriteFile(path, image);
		if (fsck) {
			const auto out = Run("fsck.exfat -n '" + path.string() + "'");
			Check(out.find("[rc=0]") != std::string::npos, "fsck.exfat acepta la imagen generada " + path.filename().string() + ":\n" + out);
		}
		std::string error;
		auto        img = ExfatImagen::Imagen::Abrir(path, &error);
		Check(img != nullptr, "abrir " + path.filename().string() + ": " + error);
		const auto model = ModelOf(tree);
		const auto& info = img->Info();
		std::printf("imagen %zu: cluster %u, %u archivos, %u directorios, descartados %u, fuera de bitmap %u\n", li, info.bytes_cluster, info.archivos,
		            info.directorios, info.descartados, info.fuera_de_bitmap);
		Check(info.descartados == 0 && info.fuera_de_bitmap == 0 && img->Errores().empty(), "imagen limpia sin avisos");
		Check(info.archivos == model.files.size() && info.directorios + 1 == model.dirs.size(), "numero de archivos y directorios");
		CompareTree(*img, model);
		// Without case (ASCII), as exFAT; Unicode as written.
		Check(img->Buscar("EBOOT.BIN").has_value() && img->Buscar("/Sce_Sys//PARAM.json").has_value(), "sin distinguir mayusculas");
		Check(img->Buscar("cp11demonssouls/mayusculasmezcladas.bin").has_value(), "mayusculas mezcladas");
		Check(img->Buscar("cp11demonssouls/Ñandú_añejo_ÁÉÍÓÚ.txt").has_value(), "nombre unicode");
		Check(!img->Buscar("../eboot.bin").has_value() && !img->Buscar("no/existe").has_value(), "rutas que no existen");
		Check(img->Listar("eboot.bin").empty() && img->Listar("no").empty(), "listar un archivo");
		RandomReads(*img, model, 5 + static_cast<uint32_t>(li), 5000);
		// Several threads at once (the reader's cache and the descriptor shared).
		{
			std::vector<std::thread> threads;
			for (int t = 0; t < 8; t++) threads.emplace_back([&, t] { RandomReads(*img, model, 100 + t, 2500); });
			for (auto& t: threads) t.join();
		}
		if (li == 0) {
			main_image = path;
			main_model = model;
			main_tree  = tree;
			main_gen   = &gen;
			main_root_cluster = gen.RootClusters()[0];
		}
	}
	(void)main_root_cluster;

	// mkfs.exfat's own empty volumes (another writer's layout: up-case table compressed, its own label, bitmap).
	if (mkfs) {
		for (const char* c: {"4K", "32K", "128K"}) {
			const auto p = dir / (std::string("mkfs_") + c + ".img");
			{
				std::ofstream o(p, std::ios::binary);
				o.seekp((64 << 20) - 1);
				o.put(0);
			}
			const auto out = Run("mkfs.exfat -c " + std::string(c) + " '" + p.string() + "'");
			Check(out.find("[rc=0]") != std::string::npos, "mkfs.exfat:\n" + out);
			std::string error;
			auto        img = ExfatImagen::Imagen::Abrir(p, &error);
			Check(img != nullptr, std::string("abrir la imagen de mkfs.exfat ") + c + ": " + error);
			Check(img->Info().archivos == 0 && img->Listar("").empty() && !img->Buscar("eboot.bin"), "mkfs vacia");
			std::printf("mkfs.exfat -c %s: cluster %u, %u clusteres: ok\n", c, img->Info().bytes_cluster, img->Info().clusteres);
		}
	}

	// ---- Faults on purpose. ----
	std::printf("errores a proposito:\n");
	const auto original = [&] {
		std::ifstream        in(main_image, std::ios::binary);
		return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	}();
	const auto damaged = [&](const std::string& name, const std::function<void(std::vector<uint8_t>&)>& f) {
		auto d = original;
		f(d);
		const auto p = dir / (name + ".exfat");
		WriteFile(p, d);
		return p;
	};
	const auto fat_of = [&](uint32_t c) { return main_gen->FatOffset() + uint64_t {c} * 4; };
	const auto find   = [&](const std::string& path) -> const GenFile& {
		for (const auto& f: main_tree)
			if (f.path == path) return f;
		std::abort();
	};
	const auto& frag = find("cp11demonssouls/dvdroot/grande_fragmentado.bnk");
	Check(frag.clusters.size() > 4 && !frag.contiguous, "archivo fragmentado de prueba");
	// A file whose chain is broken: that file goes (with its cause), the rest of the game stays.
	const auto expect_one_gone = [&](const fs::path& p, const std::string& path, const std::string& cause) {
		std::string error;
		auto        img = ExfatImagen::Imagen::Abrir(p, &error);
		Check(img != nullptr, "abre con un archivo roto: " + error);
		Check(!img->Buscar(path).has_value(), "el archivo roto no existe: " + path);
		Check(img->Info().descartados == 1 && img->Errores().size() == 1, "un descartado");
		Check(img->Errores()[0].find(cause) != std::string::npos, "causa: " + img->Errores()[0]);
		std::printf("  %-44s -> %s\n", p.filename().string().c_str(), img->Errores()[0].c_str());
		auto m = main_model;
		m.files.erase(path);
		for (auto& [d, names]: m.dirs) {
			const auto s = path.rfind('/');
			if (d == path.substr(0, s)) names.erase(path.substr(s + 1));
		}
		CompareTree(*img, m);
	};
	expect_one_gone(damaged("fat_libre", [&](auto& d) { Put32(d, fat_of(frag.clusters[2]), 0); }), frag.path, "cadena rota");
	expect_one_gone(damaged("fat_bucle", [&](auto& d) { Put32(d, fat_of(frag.clusters[3]), frag.clusters[1]); }), frag.path,
	                "mas larga que el archivo");
	expect_one_gone(damaged("fat_fuera", [&](auto& d) { Put32(d, fat_of(frag.clusters[1]), 0x7FFFFFF0u); }), frag.path, "cadena rota");
	expect_one_gone(damaged("fat_corta", [&](auto& d) { Put32(d, fat_of(frag.clusters[1]), 0xFFFFFFFFu); }), frag.path, "cadena rota");
	expect_one_gone(damaged("fat_mala", [&](auto& d) { Put32(d, fat_of(frag.clusters[0]), 0xFFFFFFF7u); }), frag.path, "defectuoso");
	expect_one_gone(damaged("entrada_suma", [&](auto& d) { d[frag.entry_offset + 32 + 24] ^= 0x01; }), frag.path, "suma de control");
	{
		const auto& c = find("cp11demonssouls/dvdroot/grande_contiguo.bnk");
		// NoFatChain past the end of the volume: the set rewritten with a valid checksum.
		expect_one_gone(damaged("contiguo_fuera", [&](auto& d) {
			                uint16_t sum = 0;
			                const size_t n = (d[c.entry_offset + 1] + 1u) * 32u;
			                std::vector<uint8_t> all(d.begin() + static_cast<int64_t>(c.entry_offset), d.begin() + static_cast<int64_t>(c.entry_offset + n));
			                Put32(all, 32 + 20, 6000); // (a cluster of the volume, the run of 3 MiB past its end)
			                for (size_t b = 0; b < n; b++)
				                if (b != 2 && b != 3) sum = static_cast<uint16_t>(((sum & 1u) != 0 ? 0x8000u : 0u) + (sum >> 1u) + all[b]);
			                Put16(all, 2, sum);
			                std::copy(all.begin(), all.end(), d.begin() + static_cast<int64_t>(c.entry_offset));
		                }),
		                c.path, "NoFatChain");
	}
	// A broken directory chain: that directory goes, with everything in it.
	{
		const auto& ms = find("cp11demonssouls/dvdroot/map/mapstudio");
		Check(ms.clusters.size() > 1 && !ms.contiguous, "directorio fragmentado de prueba");
		const auto p = damaged("dir_roto", [&](auto& d) { Put32(d, fat_of(ms.clusters[0]), 0); });
		std::string error;
		auto        img = ExfatImagen::Imagen::Abrir(p, &error);
		Check(img != nullptr && !img->Buscar(ms.path) && img->Buscar("eboot.bin") && img->Info().descartados == 1, "directorio roto descartado");
		std::printf("  %-44s -> %s\n", "dir_roto.exfat", img->Errores()[0].c_str());
	}
	// Whole-volume faults: rejected with their cause.
	MustFail(damaged("raiz_rota", [&](auto& d) { Put32(d, fat_of(main_gen->RootClusters()[0]), 0); }), "cadena de la raiz rota", "directorio raiz");
	MustFail(damaged("raiz_bucle", [&](auto& d) {
		         const auto& r = main_gen->RootClusters();
		         Put32(d, fat_of(r.back()), r[0]);
	         }),
	         "raiz en bucle", "bucle");
	MustFail(damaged("arranque_suma", [&](auto& d) { d[100] ^= 0xFF; }), "suma del sector de arranque", "suma de control");
	MustFail(damaged("sin_firma", [&](auto& d) { std::memset(d.data() + 3, ' ', 8); }), "sin firma EXFAT", "no es exFAT");
	MustFail(damaged("pkg", [&](auto& d) { std::memcpy(d.data(), "\x7F" "CNT", 4); std::memset(d.data() + 4, 0, 8); }), "un .pkg", ".pkg");
	{
		auto d = original;
		d.resize(d.size() / 2);
		const auto p = dir / "cortada.exfat";
		WriteFile(p, d);
		MustFail(p, "imagen cortada", "cortada");
	}
	{
		const auto p = dir / "ceros.img";
		WriteFile(p, std::vector<uint8_t>(1 << 20, 0));
		MustFail(p, "todo ceros", "no es exFAT");
		MustFail(dir / "no_existe.exfat", "archivo que no existe", "no se puede abrir");
		WriteFile(dir / "vacia.exfat", {});
		MustFail(dir / "vacia.exfat", "archivo vacio", "pequena");
	}
	// Random damage: whatever it opens or rejects, no crash, no hang, reads stay inside the buffer.
	{
		std::mt19937 rng(4242);
		int          opened = 0, rejected = 0;
		const auto   t0     = std::chrono::steady_clock::now();
		const auto   meta   = main_gen->ClusterOffset(2); // the boot region, the FAT and the first clusters (bitmap, up-case, dirs)
		const int    count  = std::getenv("KYTY_EXFAT_FUZZ") != nullptr ? std::atoi(std::getenv("KYTY_EXFAT_FUZZ")) : 1500;
		for (int i = 0; i < count; i++) {
			auto d = original;
			const int flips = 1 + static_cast<int>(rng() % 8);
			for (int k = 0; k < flips; k++) {
				// Mostly the metadata: the boot region, the FAT, the directories' clusters.
				uint64_t at;
				switch (rng() % 3) {
					case 0: at = rng() % meta; break;
					case 1: at = main_gen->FatOffset() + rng() % (main_gen->ClusterOffset(2) - main_gen->FatOffset()); break;
					default: {
						const auto& f = main_tree[rng() % main_tree.size()];
						at            = f.entry_offset + rng() % 96;
						if (at == 0 || at >= d.size()) at = rng() % d.size();
					}
				}
				d[at] ^= static_cast<uint8_t>(1u << (rng() % 8));
			}
			// Keep the boot checksum right half of the time, so the damage reaches the FAT and the entries.
			const auto p = dir / "fuzz.exfat";
			WriteFile(p, d);
			std::string error;
			auto        img = ExfatImagen::Imagen::Abrir(p, &error);
			if (img == nullptr) {
				Check(!error.empty(), "fuzz: causa");
				rejected++;
				continue;
			}
			opened++;
			std::vector<uint8_t> buf;
			for (const auto& [path, data]: main_model.files) {
				const auto e = img->Buscar(path);
				if (!e || !e->archivo) continue;
				buf.assign(e->tamano + 1, 0xEE);
				const auto got = img->Leer(e->id, 0, e->tamano, buf.data());
				Check(got <= e->tamano && buf[e->tamano] == 0xEE, "fuzz: lectura dentro del bufer");
			}
		}
		const auto s = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
		std::printf("fuzz: %d imagenes danadas: %d abiertas, %d rechazadas, %lld s\n", count, opened, rejected, static_cast<long long>(s));
		Check(count < 100 || rejected > 0, "fuzz rechaza algunas");
	}

#if defined(KYTY_EXFAT_TEST_ARCHIVE)
	// ---- The same image through common/archive.cpp (the emulator's path: "juego.exfat!/dir/file"). ----
	{
		Check(Common::IsSupportedArchive(main_image) && Common::IsSupportedArchive(dir / "x.IMG"), "formato .exfat/.img");
		const auto keep = Common::OpenArchive(main_image);
		Check(keep != nullptr, "OpenArchive");
		const auto root = Common::MakeArchivePath(main_image);
		Check(Common::File::IsFileExisting(root / "eboot.bin") && Common::File::IsDirectoryExisting(root / "sce_sys"), "archive: existe");
		std::set<std::string> names;
		for (const auto& e: Common::File::GetDirEntries(root / "cp11demonssouls" / "dvdroot" / "map" / "mapstudio")) names.insert(e.name);
		Check(names == main_model.dirs.at("cp11demonssouls/dvdroot/map/mapstudio"), "archive: lista");
		std::mt19937 rng(9);
		std::vector<std::thread> threads;
		std::atomic<int>         bad {0};
		for (int t = 0; t < 6; t++)
			threads.emplace_back([&, t] {
				std::mt19937 r(300 + t);
				std::vector<const std::string*> list;
				for (const auto& [p, d]: main_model.files) list.push_back(&p);
				for (int i = 0; i < 800; i++) {
					const auto& path = *list[r() % list.size()];
					const auto& data = main_model.files.at(path);
					auto        f    = Common::OpenArchiveFile(Common::MakeArchivePath(main_image, Common::PathFromUtf8(path)));
					if (f == nullptr || f->Size() != data.size()) {
						bad++;
						continue;
					}
					const uint64_t off  = data.empty() ? 0 : r() % data.size();
					const uint32_t want = static_cast<uint32_t>(r() % (3u << 20u));
					std::vector<uint8_t> buf(want);
					const auto     got    = f->ReadAt(off, buf.data(), want);
					const uint64_t expect = std::min<uint64_t>(want, data.size() - off);
					if (got != expect || !std::equal(buf.begin(), buf.begin() + got, data.begin() + static_cast<int64_t>(off))) bad++;
				}
			});
		for (auto& t: threads) t.join();
		Check(bad == 0, "archive: lecturas desde varios hilos");
		std::printf("archive.cpp: %s montada como carpeta: ok\n", main_image.filename().string().c_str());
	}
#endif

	std::error_code ec;
	if (std::getenv("KYTY_EXFAT_KEEP") == nullptr) fs::remove_all(dir, ec);
	std::printf("ExfatImagenTests: OK (%d comprobaciones)\n", g_checks.load());
	return 0;
}
