#ifndef KYTY_LOCAL_JUEGO_FS_H_
#define KYTY_LOCAL_JUEGO_FS_H_

// (exfat) The game's files for the code that reads them from the host directly (randomizer, menu nativo, trophies,
// launcher): a path inside a game image or archive ("game.exfat!/dir/file", "game.zar!/...") goes through
// Common::File / the archive readers; any other path keeps the std::filesystem call it had (a game folder: the same
// behaviour as before).

#include "common/archive.h"
#include "common/file.h"
#include "common/stringUtils.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <istream>
#include <streambuf>
#include <system_error>
#include <vector>

namespace JuegoFs {

inline bool InImage(const std::filesystem::path& p) {
	return Common::IsArchivePath(p);
}

inline uint64_t FileSize(const std::filesystem::path& p, std::error_code& ec) {
	if (!InImage(p)) {
		return std::filesystem::file_size(p, ec);
	}
	const auto info = Common::File::GetInfo(p);
	if (!info || !info->is_file) {
		ec = std::make_error_code(std::errc::no_such_file_or_directory);
		return static_cast<uint64_t>(-1);
	}
	ec.clear();
	return info->size;
}

inline bool IsDirectory(const std::filesystem::path& p, std::error_code& ec) {
	if (!InImage(p)) {
		return std::filesystem::is_directory(p, ec);
	}
	ec.clear();
	const auto info = Common::File::GetInfo(p);
	return info && !info->is_file;
}

inline bool IsRegularFile(const std::filesystem::path& p, std::error_code& ec) {
	if (!InImage(p)) {
		return std::filesystem::is_regular_file(p, ec);
	}
	ec.clear();
	const auto info = Common::File::GetInfo(p);
	return info && info->is_file;
}

inline bool Exists(const std::filesystem::path& p, std::error_code& ec) {
	if (!InImage(p)) {
		return std::filesystem::exists(p, ec);
	}
	ec.clear();
	return Common::File::GetInfo(p).has_value();
}

// The children of a directory (full paths), as a directory_iterator loop that stops at its first error.
inline std::vector<std::filesystem::path> List(const std::filesystem::path& dir, std::error_code& ec) {
	std::vector<std::filesystem::path> out;
	if (InImage(dir)) {
		ec.clear();
		for (const auto& e: Common::File::GetDirEntries(dir)) {
			out.push_back(dir / Common::PathFromUtf8(e.name));
		}
		return out;
	}
	for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
		out.push_back(it->path());
	}
	return out;
}

// A whole file inside an image (false when it is not there or is bigger than max_size).
inline bool ReadImageFile(const std::filesystem::path& p, std::vector<uint8_t>* out, uint64_t max_size = uint64_t {1} << 31u) {
	Common::File f;
	if (!f.Open(p, Common::File::Mode::Read)) {
		return false;
	}
	const uint64_t size = f.Size();
	if (size > max_size) {
		return false;
	}
	out->resize(static_cast<size_t>(size));
	uint32_t got = 0;
	if (size != 0) {
		f.Read(out->data(), static_cast<uint32_t>(size), &got);
	}
	return got == size;
}

// The game's root as a path the readers above take: an image or archive file (.exfat, .img, .zar) as "game.exfat!",
// a folder as it is.
inline std::filesystem::path Root(const std::filesystem::path& game) {
	std::error_code ec;
	if (Common::IsSupportedArchive(game) && std::filesystem::is_regular_file(game, ec)) {
		return Common::MakeArchivePath(game);
	}
	return game;
}

// A file read as a std::ifstream (read, seekg, tellg): a host file through std::filebuf, a file inside an image
// through Common::File (64 KiB at a time).
class ImageBuf final: public std::streambuf {
public:
	bool Open(const std::filesystem::path& p) {
		if (!m_file.Open(p, Common::File::Mode::Read)) {
			return false;
		}
		m_size = m_file.Size();
		m_buffer.resize(64u << 10u);
		setg(m_buffer.data(), m_buffer.data(), m_buffer.data());
		return true;
	}

protected:
	int_type underflow() override {
		if (gptr() < egptr()) {
			return traits_type::to_int_type(*gptr());
		}
		m_base += static_cast<uint64_t>(egptr() - eback());
		setg(m_buffer.data(), m_buffer.data(), m_buffer.data());
		if (m_base >= m_size) {
			return traits_type::eof();
		}
		const auto want = static_cast<uint32_t>(std::min<uint64_t>(m_buffer.size(), m_size - m_base));
		uint32_t   got  = 0;
		m_file.Seek(m_base);
		m_file.Read(m_buffer.data(), want, &got);
		if (got == 0) {
			return traits_type::eof();
		}
		setg(m_buffer.data(), m_buffer.data(), m_buffer.data() + got);
		return traits_type::to_int_type(*gptr());
	}

	pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode which) override {
		if ((which & std::ios_base::in) == 0) {
			return pos_type(off_type(-1));
		}
		const auto current = static_cast<int64_t>(m_base) + (gptr() - eback());
		const auto from    = dir == std::ios_base::beg ? 0 : dir == std::ios_base::cur ? current : static_cast<int64_t>(m_size);
		const auto target  = from + static_cast<int64_t>(off);
		if (target < 0 || static_cast<uint64_t>(target) > m_size) {
			return pos_type(off_type(-1));
		}
		if (target >= static_cast<int64_t>(m_base) && target <= static_cast<int64_t>(m_base) + (egptr() - eback())) {
			setg(eback(), eback() + (target - static_cast<int64_t>(m_base)), egptr());
		} else {
			m_base = static_cast<uint64_t>(target);
			setg(m_buffer.data(), m_buffer.data(), m_buffer.data());
		}
		return pos_type(off_type(target));
	}

	pos_type seekpos(pos_type pos, std::ios_base::openmode which) override {
		return seekoff(off_type(pos), std::ios_base::beg, which);
	}

private:
	Common::File      m_file;
	std::vector<char> m_buffer;
	uint64_t          m_base = 0; // the file offset of eback()
	uint64_t          m_size = 0;
};

class InFile final: public std::istream {
public:
	explicit InFile(const std::filesystem::path& p): std::istream(nullptr) {
		if (InImage(p) ? m_image.Open(p) : m_host.open(p, std::ios::in | std::ios::binary) != nullptr) {
			rdbuf(InImage(p) ? static_cast<std::streambuf*>(&m_image) : &m_host);
		} else {
			setstate(std::ios::failbit);
		}
	}

	InFile(const InFile&)            = delete;
	InFile& operator=(const InFile&) = delete;

private:
	std::filebuf m_host;
	ImageBuf     m_image;
};

} // namespace JuegoFs

#endif /* KYTY_LOCAL_JUEGO_FS_H_ */
