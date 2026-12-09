#include "graphics/host_gpu/renderer/pipeline/shaderListHints.h"

#include "common/logging/log.h"

#include <algorithm>
#include <chrono>
#include <span>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fmt/format.h>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <xxhash.h>

namespace Libs::Graphics::ShaderLedger::Hints {
namespace {

namespace fs = std::filesystem;

// shaderLedger.cpp's record framing (version 3).
constexpr uint32_t    RecordMagic   = 0x47444c4bu; // 'KLDG'
constexpr uint16_t    RecordVersion = 3;
constexpr size_t      HeaderSize    = 4 + 2 + 1 + 1 + 4 + 8;
constexpr uint32_t    MaxPayload    = 64u << 20u;
constexpr uint8_t     KindSource = 'S', KindPermutation = 'P', KindHint = 'H';
constexpr std::string_view Identity = "KytyLedgerHints1\n";
// A source payload: [u64 id][tail]; the tail (shaderLedgerImport.cpp AppendSourceKeyTail / ParseSourceTail):
// u8 'S', u32 stage, u64 shader_hash, u32 wave_size, u32 user_data_base, u32 user_data count, u8 bindless,
// u8 non_fatal, then the code and the back code as [u64 word count][words], then the input fields.
// (Checked on a played ledger: 1093 of 1095 sources have XXH3(code) == shader_hash, the others are GS+back pairs.)
constexpr size_t CodeAt = 1 + 4 + 8 + 4 + 4 + 4 + 1 + 1;

void HintLog(const std::string& message) {
	Log::WriteToConsoleAndLog(message + "\n");
}

bool ReadFile(const fs::path& path, std::vector<uint8_t>& bytes) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	in.seekg(0, std::ios::end);
	const auto size = static_cast<size_t>(in.tellg());
	in.seekg(0);
	bytes.resize(size);
	return size == 0 || static_cast<bool>(in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)));
}

template <typename T>
T At(const uint8_t* data, size_t offset) {
	T value {};
	std::memcpy(&value, data + offset, sizeof(T));
	return value;
}

struct Record {
	uint8_t                  kind;
	std::span<const uint8_t> payload;
};

// The ledger records of `bytes` from `offset` (stops at the first damaged one).
std::vector<Record> Records(const std::vector<uint8_t>& bytes, size_t offset) {
	std::vector<Record> out;
	while (bytes.size() >= offset + HeaderSize) {
		const auto* p    = bytes.data() + offset;
		const auto  size = At<uint32_t>(p, 8);
		if (At<uint32_t>(p, 0) != RecordMagic || size > MaxPayload || bytes.size() - offset - HeaderSize < size) {
			break;
		}
		const std::span<const uint8_t> payload(p + HeaderSize, size);
		if (XXH3_64bits(payload.data(), payload.size()) != At<uint64_t>(p, 12)) {
			break;
		}
		if (At<uint16_t>(p, 4) == RecordVersion) {
			out.push_back({p[6], payload});
		}
		offset += HeaderSize + size;
	}
	return out;
}

void PutRecord(std::vector<uint8_t>& out, uint8_t kind, std::span<const uint8_t> payload) {
	uint8_t        header[HeaderSize] {};
	const uint32_t magic = RecordMagic, size = static_cast<uint32_t>(payload.size());
	const uint16_t version = RecordVersion;
	const uint64_t hash    = XXH3_64bits(payload.data(), payload.size());
	std::memcpy(header, &magic, 4);
	std::memcpy(header + 4, &version, 2);
	header[6] = kind;
	std::memcpy(header + 8, &size, 4);
	std::memcpy(header + 12, &hash, 8);
	out.insert(out.end(), header, header + HeaderSize);
	out.insert(out.end(), payload.begin(), payload.end());
}

template <typename T>
void Put(std::vector<uint8_t>& out, T value) {
	const auto* p = reinterpret_cast<const uint8_t*>(&value);
	out.insert(out.end(), p, p + sizeof(T));
}

bool WriteFile(const fs::path& path, const std::vector<uint8_t>& bytes) {
	auto            temporary = path;
	temporary += ".tmp";
	{
		std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
		if (!out || !out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
			return false;
		}
	}
	std::error_code error;
	fs::rename(temporary, path, error);
	return !error;
}

// One code field of a source tail at `at`: its word count and where its words are.
bool CodeField(std::span<const uint8_t> tail, size_t at, uint64_t& words) {
	if (tail.size() < at + 8) {
		return false;
	}
	words = At<uint64_t>(tail.data(), at);
	return words <= (tail.size() - at - 8) / 4;
}

// ---------------------------------------------------------------------------------------------------------------
// The game's programs: the shader ELFs of the toc's archives and of eboot.bin
// ---------------------------------------------------------------------------------------------------------------

struct CodeKey {
	uint64_t hash;
	uint64_t words;
	bool     operator==(const CodeKey&) const = default;
};
struct CodeKeyHash {
	size_t operator()(const CodeKey& key) const { return static_cast<size_t>(key.hash ^ (key.words * 0x9e3779b97f4a7c15ull)); }
};

class Programs {
public:
	explicit Programs(std::unordered_set<CodeKey, CodeKeyHash> wanted): m_wanted(std::move(wanted)) {}

	[[nodiscard]] bool Complete() const { return m_found.size() == m_wanted.size(); }
	[[nodiscard]] const std::vector<uint32_t>* Find(const CodeKey& key) const {
		const auto it = m_found.find(key);
		return it == m_found.end() ? nullptr : &it->second;
	}
	[[nodiscard]] size_t Found() const { return m_found.size(); }

	// Every shader ELF in data: '\x7fELF', 64-bit little endian, with .shader_text and a .shader_header that is an
	// AGC header ('1234', version 0x18); its program is the first shader_size (header +68) bytes of .shader_text.
	uint32_t Scan(std::span<const uint8_t> data) {
		static constexpr uint8_t Magic[] = {0x7f, 'E', 'L', 'F', 2, 1, 1};
		uint32_t                 count   = 0;
		auto                     it      = data.begin();
		for (;;) {
			it = std::search(it, data.end(), std::begin(Magic), std::end(Magic));
			if (it == data.end()) {
				break;
			}
			const auto base = static_cast<size_t>(it - data.begin());
			if (Elf(data, base)) {
				count++;
			}
			it += 4;
		}
		return count;
	}

private:
	bool Elf(std::span<const uint8_t> d, size_t base) {
		const auto size = d.size();
		if (size < base + 64) {
			return false;
		}
		const auto* p        = d.data() + base;
		const auto  shoff    = At<uint64_t>(p, 0x28);
		const auto  shnum    = At<uint16_t>(p, 0x3c);
		const auto  shstrndx = At<uint16_t>(p, 0x3e);
		if (shnum == 0 || shnum > 64 || shstrndx >= shnum || shoff > size - base || (size - base - shoff) / 64 < shnum) {
			return false;
		}
		auto section = [&](uint32_t i, uint64_t& offset, uint64_t& bytes) {
			offset = At<uint64_t>(p, shoff + 64ull * i + 24);
			bytes  = At<uint64_t>(p, shoff + 64ull * i + 32);
			return offset <= size - base && bytes <= size - base - offset;
		};
		uint64_t names_at = 0, names_size = 0;
		if (!section(shstrndx, names_at, names_size)) {
			return false;
		}
		const std::string_view names(reinterpret_cast<const char*>(p + names_at), names_size);
		uint64_t text_at = 0, text_size = 0, header_at = 0, header_size = 0;
		bool     text = false, header = false;
		for (uint32_t i = 0; i < shnum; i++) {
			const auto name = At<uint32_t>(p, shoff + 64ull * i);
			if (name >= names.size()) {
				continue;
			}
			const auto end   = names.find('\0', name);
			const auto label = names.substr(name, end == std::string_view::npos ? std::string_view::npos : end - name);
			if (label == ".shader_text") {
				text = section(i, text_at, text_size);
			} else if (label == ".shader_header") {
				header = section(i, header_at, header_size);
			}
		}
		if (!text || !header || header_size < 96 || At<uint32_t>(p, header_at) != 0x34333231u ||
		    At<uint32_t>(p, header_at + 4) != 0x18u) {
			return false;
		}
		const uint64_t code_bytes = At<uint32_t>(p, header_at + 68);
		if (code_bytes == 0 || code_bytes % 4 != 0 || code_bytes > text_size) {
			return false;
		}
		const CodeKey key {XXH3_64bits(p + text_at, code_bytes), code_bytes / 4};
		if (m_wanted.contains(key) && !m_found.contains(key)) {
			std::vector<uint32_t> words(key.words);
			std::memcpy(words.data(), p + text_at, code_bytes);
			m_found.emplace(key, std::move(words));
		}
		return true;
	}

	std::unordered_set<CodeKey, CodeKeyHash>                        m_wanted;
	std::unordered_map<CodeKey, std::vector<uint32_t>, CodeKeyHash> m_found;
};

struct Asset {
	uint32_t archive;
	uint32_t offset;
	uint32_t size;
};

// The toc (checked against the game's: u32 0x34E89035, u32 size, then a DAT1: '1TAD', u32 type, u32, u16 sections
// at +0xC, {u32 id, u32 offset, u32 size} from +0x10): section 0x398ABFF0 the archives (66 bytes each: path[64],
// u16), 0x506D7B8A the asset ids (u64), 0x65BCF461 one {u32 size, u32 archive, u32 offset, u32} per id. The assets
// are stored uncompressed (each starts with its own DAT1; d/0/config: 1802 assets, all DAT1, sizes add up).
bool ReadToc(const fs::path& game, std::vector<std::string>& archives, std::vector<Asset>& assets) {
	std::vector<uint8_t> raw;
	if (!ReadFile(game / "toc", raw) || raw.size() < 8 + 16 || At<uint32_t>(raw.data(), 0) != 0x34E89035u) {
		return false;
	}
	const auto dat_size = At<uint32_t>(raw.data(), 4);
	if (dat_size > raw.size() - 8) {
		return false;
	}
	const std::span<const uint8_t> d(raw.data() + 8, dat_size);
	if (d.size() < 16 || std::memcmp(d.data(), "1TAD", 4) != 0) {
		return false;
	}
	const auto count = At<uint16_t>(d.data(), 12);
	if (d.size() < 16 + 12ull * count) {
		return false;
	}
	std::span<const uint8_t> names, locations;
	for (uint32_t i = 0; i < count; i++) {
		const auto id = At<uint32_t>(d.data(), 16 + 12 * i), at = At<uint32_t>(d.data(), 20 + 12 * i),
		           bytes = At<uint32_t>(d.data(), 24 + 12 * i);
		if (at > d.size() || bytes > d.size() - at) {
			return false;
		}
		if (id == 0x398ABFF0u) {
			names = d.subspan(at, bytes);
		} else if (id == 0x65BCF461u) {
			locations = d.subspan(at, bytes);
		}
	}
	if (names.empty() || locations.empty()) {
		return false;
	}
	for (size_t i = 0; i + 66 <= names.size(); i += 66) {
		const auto* name = reinterpret_cast<const char*>(names.data() + i);
		std::string path(name, strnlen(name, 64));
		std::replace(path.begin(), path.end(), '\\', '/');
		archives.push_back(std::move(path));
	}
	for (size_t i = 0; i + 16 <= locations.size(); i += 16) {
		const Asset asset {At<uint32_t>(locations.data(), i + 4), At<uint32_t>(locations.data(), i + 8),
		                   At<uint32_t>(locations.data(), i)};
		if (asset.archive < archives.size()) {
			assets.push_back(asset);
		}
	}
	return true;
}

// Archive kinds with no shaders to look in (textures, audio, video, streamed animation, light and probe bakes).
bool Media(std::string_view archive) {
	const auto slash = archive.rfind('/');
	const auto name  = slash == std::string_view::npos ? archive : archive.substr(slash + 1);
	for (const std::string_view prefix: {"tex_", "texture", "wem", "soundbank", "movie", "animstrm", "screenreaderwem",
	                                     "envprobes_", "zonelightbin_", "localization", "impostorstream"}) {
		if (name.starts_with(prefix)) {
			return true;
		}
	}
	return false;
}

int Rank(std::string_view archive) {
	// materialgraph first (where the programs are), then the rest.
	return archive.ends_with("/materialgraph") ? 0 : 1;
}

} // namespace

bool Prepare(const fs::path& directory, const fs::path& game, const std::atomic<bool>& stop, std::atomic<uint32_t>& done,
             std::atomic<uint32_t>& total) {
	if (const char* value = std::getenv("KYTY_SHADER_HINTS"); value != nullptr && value[0] == '0') {
		return false;
	}
	const auto           hints_path = directory / "list.hints";
	std::vector<uint8_t> hints;
	if (!ReadFile(hints_path, hints) || hints.size() < Identity.size() ||
	    std::string_view(reinterpret_cast<const char*>(hints.data()), Identity.size()) != Identity) {
		return false;
	}
	const auto hints_hash = XXH3_64bits(hints.data(), hints.size());
	{
		std::ifstream applied(directory / "list.hints.applied");
		std::string   line;
		std::error_code error;
		if (applied && std::getline(applied, line) && line == fmt::format("{:016x}", hints_hash) &&
		    fs::exists(directory / "list.bin", error)) {
			return false; // list.bin already made from this list.hints
		}
	}
	const auto begin   = std::chrono::steady_clock::now();
	const auto records = Records(hints, Identity.size());
	std::unordered_set<CodeKey, CodeKeyHash> wanted;
	for (const auto& r: records) {
		if (r.kind != KindHint || r.payload.size() < 8 + CodeAt + 32) {
			continue;
		}
		const auto tail = r.payload.subspan(8);
		const auto at   = CodeAt;
		wanted.insert({At<uint64_t>(tail.data(), at + 8), At<uint64_t>(tail.data(), at)});
		const auto back_words = At<uint64_t>(tail.data(), at + 16);
		if (back_words != 0) {
			wanted.insert({At<uint64_t>(tail.data(), at + 24), back_words});
		}
	}
	Programs programs(std::move(wanted));

	// The game's files: eboot.bin (a plain ELF or a SELF with plaintext segments: the shader ELFs are whole inside
	// it either way), then the toc's archives, materialgraph first, each read asset by asset in file order; stops as
	// soon as every program is found.
	std::vector<std::string> archives;
	std::vector<Asset>       assets;
	const bool               toc = ReadToc(game, archives, assets);
	std::vector<uint32_t>    order;
	std::vector<std::vector<Asset>> by_archive(archives.size());
	for (const auto& a: assets) {
		by_archive[a.archive].push_back(a);
	}
	for (uint32_t i = 0; i < archives.size(); i++) {
		if (!by_archive[i].empty() && !Media(archives[i])) {
			order.push_back(i);
		}
	}
	std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return Rank(archives[a]) < Rank(archives[b]); });
	done.store(0);
	total.store(static_cast<uint32_t>(order.size() + 1));
	std::string per_file;
	{
		std::vector<uint8_t> eboot;
		if (ReadFile(game / "eboot.bin", eboot)) {
			per_file += fmt::format(" eboot.bin {}", programs.Scan(eboot));
		}
		done.fetch_add(1);
	}
	std::vector<uint8_t> buffer;
	for (const auto index: order) {
		if (programs.Complete() || stop.load(std::memory_order_acquire)) {
			break;
		}
		std::ifstream in(game / archives[index], std::ios::binary);
		auto&         list = by_archive[index];
		std::sort(list.begin(), list.end(), [](const Asset& a, const Asset& b) { return a.offset < b.offset; });
		uint32_t elfs = 0;
		for (const auto& a: list) {
			if (!in) {
				break;
			}
			buffer.resize(a.size);
			in.seekg(a.offset);
			if (!in.read(reinterpret_cast<char*>(buffer.data()), a.size)) {
				break;
			}
			elfs += programs.Scan(buffer);
		}
		if (elfs != 0) {
			per_file += fmt::format(" {} {}", archives[index], elfs);
		}
		done.fetch_add(1);
	}
	if (stop.load(std::memory_order_acquire)) {
		return false;
	}

	// list.bin: each hint with its programs (a source whose program is not in this game's files is left out, and
	// so are its permutations: the precompile ignores a permutation without its source).
	std::vector<uint8_t> out;
	uint64_t             sources = 0, missing = 0, permutations = 0;
	std::vector<uint8_t> payload;
	for (const auto& r: records) {
		if (r.kind == KindPermutation) {
			PutRecord(out, KindPermutation, r.payload);
			permutations++;
			continue;
		}
		if (r.kind != KindHint || r.payload.size() < 8 + CodeAt + 32) {
			continue;
		}
		const auto tail        = r.payload.subspan(8);
		const auto code        = programs.Find({At<uint64_t>(tail.data(), CodeAt + 8), At<uint64_t>(tail.data(), CodeAt)});
		const auto back_words  = At<uint64_t>(tail.data(), CodeAt + 16);
		const auto back        = back_words == 0 ? nullptr
		                                         : programs.Find({At<uint64_t>(tail.data(), CodeAt + 24), back_words});
		if (code == nullptr || (back_words != 0 && back == nullptr)) {
			missing++;
			continue;
		}
		std::vector<uint8_t> source(tail.begin(), tail.begin() + CodeAt);
		Put<uint64_t>(source, code->size());
		source.insert(source.end(), reinterpret_cast<const uint8_t*>(code->data()),
		              reinterpret_cast<const uint8_t*>(code->data() + code->size()));
		Put<uint64_t>(source, back_words);
		if (back != nullptr) {
			source.insert(source.end(), reinterpret_cast<const uint8_t*>(back->data()),
			              reinterpret_cast<const uint8_t*>(back->data() + back->size()));
		}
		source.insert(source.end(), tail.begin() + CodeAt + 32, tail.end());
		payload.clear();
		Put<uint64_t>(payload, XXH3_64bits(source.data(), source.size())); // the source id (shaderLedger.h)
		payload.insert(payload.end(), source.begin(), source.end());
		PutRecord(out, KindSource, payload);
		sources++;
	}
	const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
	if (!toc) {
		HintLog("Shader list hints: the game folder has no readable toc; only eboot.bin was searched");
	}
	if (!WriteFile(directory / "list.bin", out)) {
		HintLog(fmt::format("Shader list hints: cannot write {}", (directory / "list.bin").generic_string()));
		return false;
	}
	{
		std::ofstream applied(directory / "list.hints.applied", std::ios::trunc);
		applied << fmt::format("{:016x}\n", hints_hash);
	}
	HintLog(fmt::format("Shader list hints: list.bin with {} sources and {} permutations from the game's files ({} sources "
	                    "whose program this game does not have), {:.1f} s; shader ELFs read:{}",
	                    sources, permutations, missing, seconds, per_file));
	return true;
}

bool Make(const fs::path& directory) {
	// list.hints first: hints whose program this PC's game lacked (left out of its list.bin) are kept.
	std::vector<fs::path> inputs {directory / "list.hints", directory / "list.bin", directory / "ledger.bin"};
	std::error_code       error;
	for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
		const auto name = it->path().filename().string();
		if (name.starts_with("ledger-") && name.ends_with(".bin")) {
			inputs.push_back(it->path());
		}
	}
	std::vector<uint8_t>         out(Identity.begin(), Identity.end());
	std::unordered_set<uint64_t> seen;
	uint64_t                     sources = 0, permutations = 0;
	std::vector<uint8_t>         bytes, hint;
	for (const auto& path: inputs) {
		if (!ReadFile(path, bytes)) {
			continue;
		}
		const bool hint_file = bytes.size() >= Identity.size() &&
		                       std::string_view(reinterpret_cast<const char*>(bytes.data()), Identity.size()) == Identity;
		for (const auto& r: Records(bytes, hint_file ? Identity.size() : 0)) {
			if (r.kind == KindPermutation || r.kind == KindHint) {
				if (seen.insert(XXH3_64bits(r.payload.data(), r.payload.size()) ^ r.kind).second) {
					PutRecord(out, r.kind, r.payload);
					(r.kind == KindHint ? sources : permutations)++;
				}
				continue;
			}
			if (r.kind != KindSource || r.payload.size() < 8 + CodeAt + 8) {
				continue;
			}
			const auto tail  = r.payload.subspan(8);
			uint64_t   words = 0, back_words = 0;
			if (tail[0] != 'S' || !CodeField(tail, CodeAt, words)) {
				continue;
			}
			const auto back_at = CodeAt + 8 + words * 4;
			if (!CodeField(tail, back_at, back_words)) {
				continue;
			}
			const auto rest = back_at + 8 + back_words * 4;
			hint.assign(8, 0); // (no id: list.bin's is computed from the completed source)
			hint.insert(hint.end(), tail.begin(), tail.begin() + CodeAt);
			Put<uint64_t>(hint, words);
			Put<uint64_t>(hint, XXH3_64bits(tail.data() + CodeAt + 8, words * 4));
			Put<uint64_t>(hint, back_words);
			Put<uint64_t>(hint, back_words == 0 ? 0 : XXH3_64bits(tail.data() + back_at + 8, back_words * 4));
			hint.insert(hint.end(), tail.begin() + static_cast<ptrdiff_t>(rest), tail.end());
			if (seen.insert(XXH3_64bits(hint.data(), hint.size()) ^ KindHint).second) {
				PutRecord(out, KindHint, hint);
				sources++;
			}
		}
	}
	const auto path = directory / "list.hints";
	if (sources == 0 || !WriteFile(path, out)) {
		HintLog(fmt::format("Shader list hints: nothing written ({} sources found)", sources));
		return false;
	}
	HintLog(fmt::format("Shader list hints: {} with {} sources and {} permutations, {} bytes (no game code)",
	                    path.generic_string(), sources, permutations, out.size()));
	return true;
}

} // namespace Libs::Graphics::ShaderLedger::Hints
