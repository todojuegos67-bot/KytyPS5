#include "kernel/fileSystem.h"

#include "common/archive.h"
#include "common/assert.h"
#include "common/common.h"
#include "common/dateTime.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/hash.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "kernel/memory.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "libs/network.h"
#include "loader/demonsSoulsWarp.h"
#include "loader/gameArgs.h"
#include "graphics/presentation/videoOut.h"
#include "local/f0-measure.h" // (esperas, KYTY_ESPERAS: the game thread's file calls)
#include "local/rando-msb.h" // (randomizer)
#include "local/pvp-bots.h"  // (pvp-bots1) KYTY_PVP_BOTS=1
#include "local/niebla-multi.h" // (niebla1) the host-only light fogs, passable online with the F3 summons
#include "local/iconos-botones.h" // (iconos-xbox) los iconos de botones del juego al estilo Xbox
#include "local/mando-xbox.h"     // (mando-xbox) el dibujo del mando de Ajustes > Controles al estilo Xbox
#include "local/menu-nativo-ui.h" // (menu-nativo-ui) KYTY_MENU_NATIVO=1: the port's rows in the game's Options
#include "local/golpes.h"    // (golpes) KYTY_TECHO=1
#include "local/soft-release.h"
#include "local/tiron4-counters.h" // (tiron4)

#include <algorithm>
#include <atomic>
#include <cctype>
#include <climits>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <random>
#include <system_error>
#include <vector>
#ifdef _WIN32
#include <intrin.h>
#else
#include <x86intrin.h>
#endif
#include <cstdlib>

namespace Libs::LibKernel::FileSystem {

LIB_NAME("libkernel", "libkernel");

constexpr int      DESCRIPTOR_MIN = 3;
constexpr uint64_t DIR_BLOCK_SIZE = 512;

enum class SpecialFile {
	None,
	Random,
};

class MountPoints {
public:
	struct MountPair {
		std::filesystem::path                  dir;
		std::string                            point;
		std::shared_ptr<Common::ArchiveReader> archive; // A mounted archive stays open (its index and block cache).
	};

	MountPoints() { EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread()); }
	virtual ~MountPoints() = default;

	KYTY_CLASS_NO_COPY(MountPoints);

	void Mount(const std::filesystem::path& folder, const std::string& point);
	void Umount(const std::string& folder_or_point);

	[[nodiscard]] std::filesystem::path ResolvePath(const std::string& mounted_name);

private:
	std::vector<MountPair> m_mount_pairs;
	Common::Mutex          m_mutex;
};

struct File {
	Common::File                        f;
	std::string                         name;
	std::filesystem::path               real_name;
	std::atomic_bool                    opened;
	std::atomic_bool                    directory;
	std::atomic_bool                    writable;
	std::atomic_bool                    append;
	std::atomic_bool                    sync_writes;
	SpecialFile                         special;
	Common::Mutex                       mutex;
	std::vector<uint8_t>                dirents;
	uint64_t                            dents_offset;
	bool                                cinematic = false; // under the game's cinematics folder (VideoOut::NoteCinematic)
	bool                                save_write = false; // (ds-pc-port8) open for writing under _SaveData (OpenSaveWrites)
};

// (ds-pc-port8) The PC port's save-and-quit (F1) waits for the game's save files to be closed.
static std::atomic<int>      g_save_writes_open {0};
static std::atomic<uint64_t> g_save_write_opens {0};

static bool IsUnderSaveData(const std::filesystem::path& real) {
	for (const auto& part: real) {
		if (part == "_SaveData" || part == "_SaveData-trucos" || part == "_SaveData-randomizer") return true; // (rando-partida) // (trucos-partida) the cheats' save too
	}
	return false;
}

int OpenSaveWrites() {
	return g_save_writes_open.load(std::memory_order_acquire);
}

uint64_t SaveWriteOpens() {
	return g_save_write_opens.load(std::memory_order_acquire);
}

class FileDescriptors {
public:
	FileDescriptors() { EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread()); }
	virtual ~FileDescriptors() = default;

	KYTY_CLASS_NO_COPY(FileDescriptors);

	int   CreateDescriptor();
	void  DeleteDescriptor(int d);
	File* GetFile(int d);
	File* GetFile(const std::filesystem::path& real_name);
	void  CloseAll();

private:
	std::vector<File*> m_files;
	Common::Mutex      m_mutex;
};

static MountPoints*     g_mount_points = nullptr;
static FileDescriptors* g_files        = nullptr;

static bool IsRandomDevice(const std::string& path) {
	return path == "/dev/random" || path == "/dev/urandom";
}

static void FillRandomBuffer(void* buf, size_t nbytes) {
	auto*              out = reinterpret_cast<uint8_t*>(buf);
	std::random_device random;

	for (size_t i = 0; i < nbytes; i++) {
		out[i] = static_cast<uint8_t>(random());
	}
}

static void SecToTimespec(KernelTimespec* ts, double sec) {
	ts->tv_sec  = static_cast<int64_t>(sec);
	ts->tv_nsec = static_cast<int64_t>((sec - static_cast<double>(ts->tv_sec)) * 1000000000.0);
}

static uint64_t AlignDown(uint64_t value, uint64_t alignment) {
	return (alignment != 0 ? value & ~(alignment - 1) : value);
}

static uint64_t AlignUp(uint64_t value, uint64_t alignment) {
	return (alignment != 0 ? (value + alignment - 1) & ~(alignment - 1) : value);
}

static std::vector<uint8_t> PackDirents(const std::vector<Common::File::DirEntry>& entries) {
	std::vector<uint8_t> dirents;
	uint64_t             offset             = 0;
	uint64_t             last_reclen_offset = 0;
	for (const auto& entry: entries) {
		const auto& name = entry.name;
		EXIT_NOT_IMPLEMENTED(name.size() > 255);
		const auto reclen = AlignUp(8 + name.size() + 1, 4);
		if (offset + reclen > dirents.size()) {
			if (!dirents.empty()) {
				auto* last_reclen =
				    reinterpret_cast<uint16_t*>(dirents.data() + last_reclen_offset);
				*last_reclen += static_cast<uint16_t>(dirents.size() - offset);
			}
			offset = dirents.size();
			dirents.resize(offset + DIR_BLOCK_SIZE);
		}
		*reinterpret_cast<uint32_t*>(dirents.data() + offset) =
		    Common::hash(name.data(), static_cast<uint32_t>(name.size()));
		*reinterpret_cast<uint16_t*>(dirents.data() + offset + 4) = static_cast<uint16_t>(reclen);
		dirents[offset + 6]                                       = entry.is_file ? 8 : 4;
		dirents[offset + 7] = static_cast<uint8_t>(name.size());
		memcpy(dirents.data() + offset + 8, name.c_str(), name.size() + 1);
		last_reclen_offset = offset + 4;
		offset += reclen;
	}
	if (!dirents.empty()) {
		auto* last_reclen = reinterpret_cast<uint16_t*>(dirents.data() + last_reclen_offset);
		*last_reclen += static_cast<uint16_t>(dirents.size() - offset);
	}
	return dirents;
}

static uint64_t ReadDirectory(File* file, void* buf, uint64_t count) {
	const auto remaining =
	    file->dents_offset < file->dirents.size() ? file->dirents.size() - file->dents_offset : 0;
	const auto bytes = std::min(count, remaining);
	if (bytes != 0) {
		Memory::InvalidateMemoryForWrite(reinterpret_cast<uint64_t>(buf), bytes);
		memcpy(buf, file->dirents.data() + file->dents_offset, bytes);
		file->dents_offset += bytes;
	}
	return bytes;
}

static int PosixToKernel(int posix_errno) {
	return KERNEL_ERROR_UNKNOWN + posix_errno;
}

// A guest write the host refused (a create, an open for writing, a write that wrote less): printed, as the game goes on
// without its data and says nothing (issue #31: progress never saved). The first 32.
static void ReportWriteFailure(const char* what, const std::filesystem::path& path, uint64_t written = 0,
                               uint64_t wanted = 0) {
	const auto                   error = Common::File::TakeLastError();
	static std::atomic<uint32_t> reported {0};
	if (reported.fetch_add(1, std::memory_order_relaxed) >= 32) return;
	char sizes[64] = "";
	if (wanted != 0) {
		std::snprintf(sizes, sizeof(sizes), " (%llu of %llu bytes)", static_cast<unsigned long long>(written),
		              static_cast<unsigned long long>(wanted));
	}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// ERROR_ACCESS_DENIED: Windows Security's Controlled folder access blocks programs it does not know from writing in
	// Documents, Desktop and other protected folders, a read-only folder or file the same.
	const char* hint = error == 5 ? ": if the folder is under Documents or Desktop, allow kyty_emulator.exe in Windows "
	                                "Security > Ransomware protection > Controlled folder access, or move the emulator"
	                              : "";
#else
	const char* hint = "";
#endif
	std::printf("FileSystem: %s failed%s: %s: error %u (%s)%s\n", what, sizes, Common::PathToString(path).c_str(), error,
	            error != 0 ? Common::File::ErrorText(error).c_str() : "unknown", hint);
	std::fflush(stdout);
}

int FileDescriptors::CreateDescriptor() {
	Common::LockGuard lock(m_mutex);

	auto* file        = new File {};
	file->opened      = false;
	file->directory   = false;
	file->writable    = false;
	file->append      = false;
	file->sync_writes = false;
	file->special     = SpecialFile::None;

	int files_num = static_cast<int>(m_files.size());
	for (int index = 0; index < files_num; index++) {
		if (m_files[index] == nullptr) {
			m_files[index] = file;
			return index + DESCRIPTOR_MIN;
		}
	}

	m_files.push_back(file);
	return static_cast<int>(m_files.size()) + DESCRIPTOR_MIN - 1;
}

void FileDescriptors::DeleteDescriptor(int d) {
	Common::LockGuard lock(m_mutex);

	auto index = static_cast<size_t>(d - DESCRIPTOR_MIN);

	EXIT_IF(index >= m_files.size());
	EXIT_IF(m_files[index] == nullptr);
	EXIT_IF(m_files[index]->opened);

#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
	// Close host files opened before a failed descriptor setup.
	m_files[index]->f.Close();
#endif

	delete m_files[index];
	m_files[index] = nullptr;
}

File* FileDescriptors::GetFile(int d) {
	Common::LockGuard lock(m_mutex);

	auto index = static_cast<size_t>(d - DESCRIPTOR_MIN);

	if (index >= m_files.size()) {
		return nullptr;
	}

	return m_files[index];
}

File* FileDescriptors::GetFile(const std::filesystem::path& real_name) {
	Common::LockGuard lock(m_mutex);

	for (auto* f: m_files) {
		if (f != nullptr && f->real_name == real_name) {
			return f;
		}
	}

	return nullptr;
}

void FileDescriptors::CloseAll() {
	Common::LockGuard lock(m_mutex);

	for (auto& f: m_files) {
		if (f != nullptr) {
			if (f->opened) {
				f->f.Close();
			}
			delete f;
			f = nullptr;
		}
	}
}

void MountPoints::Mount(const std::filesystem::path& folder, const std::string& point) {
	Common::LockGuard lock(m_mutex);

	auto folder_str = Common::FixDirectorySlash(Common::PathToGenericString(folder));
	auto point_str  = Common::FixDirectorySlash(point);

	Umount(point_str);

	MountPair p;
	p.dir     = Common::PathFromUtf8(folder_str);
	p.point   = point_str;
	p.archive = Common::OpenArchive(folder);

	m_mount_pairs.push_back(std::move(p));
}

void MountPoints::Umount(const std::string& folder_or_point) {
	Common::LockGuard lock(m_mutex);

	auto folder_or_point_str = Common::FixDirectorySlash(folder_or_point);

	const auto it = std::find_if(
	    m_mount_pairs.begin(), m_mount_pairs.end(), [&folder_or_point_str](const MountPair& p) {
		    return Common::PathToGenericString(p.dir) == folder_or_point_str ||
		           p.point == folder_or_point_str;
	    });
	if (it != m_mount_pairs.end()) {
		m_mount_pairs.erase(it);
	}
}

#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
// Resolve guest paths case-insensitively on case-sensitive hosts.
static std::filesystem::path ResolvePathIgnoringCase(const std::filesystem::path& path) {
	std::error_code ec;
	if (std::filesystem::exists(path, ec)) {
		return path;
	}

	// Preserve unmatched components for the caller's ENOENT path.
	std::filesystem::path resolved =
	    path.has_root_path() ? path.root_path() : std::filesystem::path(".");
	bool matched = true;

	for (const auto& component: path.relative_path()) {
		if (component.empty()) {
			continue;
		}

		auto candidate = resolved / component;
		if (!matched || std::filesystem::exists(candidate, ec)) {
			resolved = std::move(candidate);
			continue;
		}

		bool found = false;
		for (std::filesystem::directory_iterator entry(resolved, ec), end; entry != end;
		     entry.increment(ec)) {
			if (ec) {
				break;
			}
			if (Common::EqualNoCase(entry->path().filename().string(), component.string())) {
				resolved = entry->path();
				found    = true;
				break;
			}
		}

		if (!found) {
			resolved = std::move(candidate);
			matched  = false;
		}
	}

	return resolved;
}
#else
static bool HasWindowsForbiddenFilenameCharacter(const std::string& relative_path) {
	return relative_path.find_first_of("<>:\"|?*") != std::string::npos;
}
#endif

std::filesystem::path MountPoints::ResolvePath(const std::string& mounted_name) {
	Common::LockGuard lock(m_mutex);

	// Match the entire guest path so a mount root works with or without a trailing slash.
	const auto mounted_path = Common::FixDirectorySlash(mounted_name);
	const auto it = std::find_if(
	    m_mount_pairs.begin(), m_mount_pairs.end(),
	    [&mounted_path](const MountPair& p) { return Common::StartsWith(mounted_path, p.point); });
	if (it != m_mount_pairs.end()) {
		const auto& p = *it;
		auto rel_path = Common::RemoveFirst(Common::FixFilenameSlash(mounted_name), p.point.size());
		while (Common::StartsWith(rel_path, '/')) {
			rel_path = Common::RemoveFirst(rel_path, 1);
		}
		const auto native_rel_path = Common::PathFromUtf8(rel_path);
		if (p.archive != nullptr) {
			return p.dir / native_rel_path; // (archive names compare without case)
		}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (HasWindowsForbiddenFilenameCharacter(rel_path)) {
			::printf("FileSystem: Windows-incompatible guest filename: %s\n",
			         mounted_name.c_str());
		}
		return p.dir / native_rel_path;
#else
		return ResolvePathIgnoringCase(p.dir / native_rel_path);
#endif
	}

	return mounted_name;
}

void Initialize() {
	g_mount_points = new MountPoints;
	g_files        = new FileDescriptors;
}

void EmergencyShutdown() {
	if (g_files != nullptr) {
		g_files->CloseAll();
	}
}

void Shutdown() {
	EmergencyShutdown();
	delete g_files;
	delete g_mount_points;
	g_files        = nullptr;
	g_mount_points = nullptr;
}

void Mount(const std::filesystem::path& folder, const std::string& point) {

	g_mount_points->Mount(folder, point);
}

void Umount(const std::string& folder_or_point) {

	g_mount_points->Umount(folder_or_point);
}

std::filesystem::path GetRealFilename(const std::string& mounted_file_name) {

	return g_mount_points->ResolvePath(mounted_file_name);
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
// KYTY_APR_LOG: plain kernel reads too (files the game streams without APR, e.g. movies).
static void LogKernelRead(const char* kind, const std::filesystem::path& name, uint64_t bytes, int64_t offset, uint32_t got) {
	static const bool log_reads = std::getenv("KYTY_APR_LOG") != nullptr;
	if (!log_reads) return;
	const auto text = Common::PathToString(name);
	if (text.find("movie") == std::string::npos && text.find("Movie") == std::string::npos && got == bytes) return;
	std::printf("[tsc %llu] KREAD %s size=0x%llx offset=%lld got=0x%x file=%s\n", static_cast<unsigned long long>(__rdtsc()), kind,
	            static_cast<unsigned long long>(bytes), static_cast<long long>(offset), got, text.c_str());
}

bool IntroMovieBlocked(const char* path) {
	static const bool skip = [] {
		const char* v = std::getenv("KYTY_SKIP_INTRO");
		return v != nullptr && std::strcmp(v, "1") == 0;
	}();
	(void)skip; // (11-10 09:09: blocking the logo left the game retrying it on a black screen; it plays hidden instead)
	if (path != nullptr || path == nullptr) return false;
	std::string p(path);
	for (auto& c: p) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	const bool blocked = p.find("movies/ps_studios_logo.bk2") != std::string::npos || p.find("movies/logo_intro.bk2") != std::string::npos;
	if (blocked) {
		static std::atomic<int> logged {0};
		if (logged.fetch_add(1) < 4) {
			std::printf("[port] intro: %s not loaded (KYTY_SKIP_INTRO)\n", path);
			std::fflush(stdout);
		}
	}
	return blocked;
}

int KYTY_SYSV_ABI KernelOpen(const char* path, int flags, uint16_t mode) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's file call, KYTY_ESPERAS)
	PRINT_NAME();
	const Tiron4::FileScope tiron4_scope(true); // (tiron4: ms in the guest's file calls)

	if (path == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}
	if (IntroMovieBlocked(path)) return KERNEL_ERROR_ENOENT;

	auto flags_u = static_cast<uint32_t>(flags);
	if (std::getenv("KYTY_APR_LOG") != nullptr && (std::strstr(path, "movie") != nullptr || std::strstr(path, "Movie") != nullptr))
		std::printf("[tsc %llu] KOPEN %s flags=%x\n", static_cast<unsigned long long>(__rdtsc()), path, flags_u);

	LOGF("\t path = %s\n"
	     "\t flags = %08" PRIx32 "\n"
	     "\t mode = %04" PRIx16 "\n",
	     path, flags_u, mode);

	bool append    = (flags_u & 0x0008u) != 0;
	bool fsync     = (flags_u & 0x0080u) != 0;
	bool sync      = (flags_u & 0x0080u) != 0;
	bool creat     = (flags_u & 0x0200u) != 0;
	bool trunc     = (flags_u & 0x0400u) != 0;
	bool excl      = (flags_u & 0x0800u) != 0;
	bool dsync     = (flags_u & 0x1000u) != 0;
	bool direct    = (flags_u & 0x00010000u) != 0;
	bool directory = (flags_u & 0x00020000u) != 0;

	if (direct) {
		LOGF("\t O_DIRECT ignored on host file backend\n");
	}

	flags_u &= 0x3u;

	Common::File::Mode rw_mode = Common::File::Mode::Read;

	switch (flags_u) {
		case 0: rw_mode = Common::File::Mode::Read; break;
		case 1: rw_mode = Common::File::Mode::Write; break;
		case 2: rw_mode = Common::File::Mode::ReadWrite; break;
		default: EXIT("invalid flag_u: %u\n", flags_u);
	}

	EXIT_NOT_IMPLEMENTED(directory && rw_mode != Common::File::Mode::Read);
	EXIT_NOT_IMPLEMENTED(directory && (trunc || creat));

	int   descriptor = g_files->CreateDescriptor();
	auto* file       = g_files->GetFile(descriptor);

	EXIT_IF(file == nullptr || file->opened || file->directory);

	file->name        = path;
	file->writable    = rw_mode != Common::File::Mode::Read;
	file->append      = append;
	file->sync_writes = fsync || sync || dsync;

	if (!directory && IsRandomDevice(file->name)) {
		file->real_name = file->name;
		file->special   = SpecialFile::Random;
		file->opened    = true;

		LOGF_COLOR(Log::Color::Green, "\tOpen device: %s, [ok]\n",
		           Common::PathToString(file->real_name).c_str());

		return descriptor;
	}

	file->real_name = g_mount_points->ResolvePath(file->name);
	// The game's in-engine cinematics (Demon's Souls: cinematics/scnNNNNNN_<name>/...): presented as a movie while
	// their files are read (VideoOut::NoteCinematic).
	file->cinematic = file->name.find("/cinematics/") != std::string::npos;
	if (file->cinematic) Libs::VideoOut::NoteCinematic(file->name.c_str());
	// A world's files (Demon's Souls: levels/<world>/...): the world gate's signal (VideoOut::NoteWorldFile).
	if (file->name.find("/levels/") != std::string::npos) Libs::VideoOut::NoteWorldFile(file->name.c_str());

	if (Common::IsArchivePath(file->real_name) && (rw_mode != Common::File::Mode::Read || trunc || creat)) {
		g_files->DeleteDescriptor(descriptor);
		return KERNEL_ERROR_EROFS;
	}

	if (trunc && rw_mode == Common::File::Mode::Read) {
		g_files->DeleteDescriptor(descriptor);
		return KERNEL_ERROR_EACCES;
	}

	const auto info       = Common::File::GetInfo(file->real_name);
	const bool dir_exist  = info && !info->is_file;
	const bool file_exist = info && info->is_file;

	// A missing path opened without O_CREAT is ENOENT
	if (!creat && !dir_exist && !file_exist) {
		g_files->DeleteDescriptor(descriptor);
		return KERNEL_ERROR_ENOENT;
	}

	if (directory || dir_exist) {
		if (!dir_exist) {
			g_files->DeleteDescriptor(descriptor);
			return KERNEL_ERROR_ENOTDIR;
		}

		EXIT_NOT_IMPLEMENTED(!directory && rw_mode != Common::File::Mode::Read);
		EXIT_NOT_IMPLEMENTED(!directory && (trunc || creat));

		const auto entries = Common::File::GetDirEntries(file->real_name);
		file->dirents      = PackDirents(entries);
		file->dents_offset = 0;
		file->directory    = true;

		LOGF_COLOR(Log::Color::Green, "\tOpen dir: %s, entries = %" PRIu32 ", [ok]\n",
		           Common::PathToString(file->real_name).c_str(),
		           static_cast<uint32_t>(entries.size()));

		for (const auto& f: entries) {
			LOGF("\t\t%s %s\n", f.is_file ? "[file]" : "[dir ]", f.name.c_str());
		}
	} else {
		bool result = false;

		if (excl && creat && file_exist) {
			g_files->DeleteDescriptor(descriptor);
			return KERNEL_ERROR_EEXIST;
		}
		if (rw_mode != Common::File::Mode::Read) {
			Loader::DemonsSoulsWarp::NoteWrite(file->real_name);
		}

		if (creat && (!file_exist || trunc)) {
			Common::File::CreateDirectories(file->real_name.parent_path());
			result = file->f.Create(file->real_name);

			LOGF_COLOR(result ? Log::Color::Green : Log::Color::Red, "\tCreate: %s, %s\n",
			           Common::PathToString(file->real_name).c_str(), result ? "[ok]" : "[fail]");
		} else {
			// Debug warp (loader/demonsSoulsWarp.h): a read of the save gets a copy on the chosen map; the
			// game's command-line file gets the console variables of KYTY_GAME_CONVARS (loader/gameArgs.h).
			auto open_name = file->real_name;
			if (rw_mode == Common::File::Mode::Read) {
				if (auto copy = Loader::DemonsSoulsWarp::RedirectRead(file->real_name); !copy.empty()) {
					open_name = std::move(copy);
				} else if (auto args = Loader::GameArgs::RedirectRead(file->real_name); !args.empty()) {
					open_name = std::move(args);
				} else if (auto icon = ButtonIcons::RedirectRead(file->real_name); !icon.empty()) { // (iconos-xbox)
					open_name = std::move(icon);
				} else if (auto ui = MenuNativoUi::RedirectRead(file->real_name); !ui.empty()) { // (menu-nativo-ui)
					open_name = std::move(ui);
				} else if (RandoMsb::CrossOn()) { // (randomizer, fase 2: el MSB con enemigos de otros mundos)
					if (auto cross = RandoMsb::RedirectRead(Common::PathToString(file->real_name), 0); !cross.empty()) {
						open_name = std::move(cross);
						RandoMsb::TraceRead(Common::PathToString(file->real_name), true);
					}
				}
				if (RandoMsb::Traced() && open_name == file->real_name) { // (randomizer: traza)
					RandoMsb::TraceRead(Common::PathToString(file->real_name), false);
				}
			}
			result = file->f.Open(open_name, rw_mode);

			LOGF_COLOR(result ? Log::Color::Green : Log::Color::Red, "\tOpen: %s, %s\n",
			           Common::PathToString(file->real_name).c_str(), result ? "[ok]" : "[fail]");
		}

		if (result && trunc) {
			result = file->f.Truncate(0);
		}

		if (result && append) {
			file->f.Seek(file->f.Size());
		}

		if (!result || file->f.IsInvalid()) {
			if (rw_mode != Common::File::Mode::Read || creat || trunc) {
				ReportWriteFailure(creat ? "create" : "open for writing", file->real_name);
			}
			g_files->DeleteDescriptor(descriptor);
			return KERNEL_ERROR_EACCES;
		}
	}

	file->save_write = !directory && rw_mode != Common::File::Mode::Read && IsUnderSaveData(file->real_name);
	if (file->save_write) {
		g_save_write_opens.fetch_add(1, std::memory_order_acq_rel);
		g_save_writes_open.fetch_add(1, std::memory_order_acq_rel);
	}
	file->opened = true;
	return descriptor;
}

int KYTY_SYSV_ABI KernelClose(int d) {
	PRINT_NAME();

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EPERM;
	}

	if (::Libs::Network::Net::IsSocket(d)) {
		const auto result = ::Libs::Network::Net::SocketClose(d);
		return (result == OK ? OK : PosixToKernel(::Libs::Network::NetToPosix(result)));
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_IF(!file->opened);

	if (!file->directory && file->special == SpecialFile::None) {
		file->f.Close();
	}

	file->opened = false;
	if (file->save_write) {
		file->save_write = false;
		g_save_writes_open.fetch_sub(1, std::memory_order_acq_rel);
	}

	LOGF("\tClose: %s\n", Common::PathToString(file->real_name).c_str());

	g_files->DeleteDescriptor(d);

	return OK;
}

// A file read into guest memory goes through a host buffer and is copied in by a write that takes the
// fault path like any other. The kernel writes a guest buffer without it: a page the GPU trackers
// protected again after the read invalidated it (a buffer or image sync on the render thread) made
// ReadFile stop short, and the short count went to the game as the read's result.
static uint32_t ReadIntoGuest(Common::File& f, void* buf, uint32_t nbytes) {
	constexpr uint32_t                 Chunk = 4u << 20u;
	thread_local SoftRelease::Scratch bounce_scratch("guest read bounce");
	const auto                        bounce_hold = bounce_scratch.Use();
	auto&                             bounce      = bounce_scratch.bytes;
	uint32_t                          total = 0;
	while (total < nbytes) {
		const uint32_t want = std::min(nbytes - total, Chunk);
		if (bounce.size() < want) bounce.resize(want);
		uint32_t got = 0;
		f.Read(bounce.data(), want, &got);
		if (got == 0) break;
		const auto destination = reinterpret_cast<uint64_t>(buf) + total;
		Memory::InvalidateMemoryForWrite(destination, got);
		std::memcpy(reinterpret_cast<void*>(destination), bounce.data(), got);
		// Again after the copy: a GPU copy of these bytes registered while they were being written (a Bink video's
		// bitstream, read by the GPU decoder) is dropped, so the decoder sees the new bytes, not a stale mix.
		Memory::FinishHostOverwrite(destination, got, true);
		total += got;
		if (got < want) break;
	}
	return total;
}

// (randomizer, fase 1) Un MSB de mapa leído entero desde el inicio se baraja en memoria (local/rando-msb.h); el archivo
// del disco no se toca. Apagado: un bool estático por lectura.
static void RandomizeMsbRead(const std::filesystem::path& name, int64_t offset, void* buf, uint32_t got) {
	if (RandoMsb::TraceLevel() >= 2) { // (randomizer, traza 2: cada lectura de MSB/legacy_instances)
		const auto t = Common::PathToString(name);
		RandoMsb::TraceChunk(t, offset, got, got, RandoMsb::CrossOn() && !RandoMsb::RedirectRead(t).empty());
	}
	if (offset != 0 || got < 0x40 || !(RandoMsb::Enabled() || PvpBots::On())) return; // (pvp-bots1)
	const auto text = Common::PathToString(name);
	if (!RandoMsb::IsMsbPath(text)) return;
	std::vector<uint8_t> copy(got);
	std::memcpy(copy.data(), buf, got);
	const bool shuffled = RandoMsb::Enabled() && RandoMsb::Shuffle(text, copy);
	const bool bot      = PvpBots::Apply(text, copy); // (pvp-bots1) the 1-1 bot (only with KYTY_PVP_BOTS=1)
	if (!shuffled && !bot) return;
	const auto destination = reinterpret_cast<uint64_t>(buf);
	Memory::InvalidateMemoryForWrite(destination, got);
	std::memcpy(buf, copy.data(), got);
	Memory::FinishHostOverwrite(destination, got, true);
}

// (niebla1) A script file read (local/niebla-multi.h): only online with KYTY_INVOCAR=1, the edits in memory.
static void NieblaRead(const std::filesystem::path& name, int64_t offset, void* buf, uint32_t got) {
	if (got != 0 && MandoXbox::Wants(name.native())) { // (mando-xbox) the controller drawing in the UI atlas
		const auto d = reinterpret_cast<uint64_t>(buf);
		Memory::InvalidateMemoryForWrite(d, got);
		MandoXbox::Apply(static_cast<uint64_t>(offset), buf, got);
		Memory::FinishHostOverwrite(d, got, true);
	}
	if (PvpBots::On() && got != 0) { // (pvp-bots2) the 1-1 script: Miralda always there (local/pvp-bots.h)
		const auto t = Common::PathToString(name);
		if (PvpBots::IsMapScript(t)) {
			const auto d = reinterpret_cast<uint64_t>(buf);
			Memory::InvalidateMemoryForWrite(d, got);
			PvpBots::ApplyScript(t, offset, buf, got);
			Memory::FinishHostOverwrite(d, got, true);
		}
	}
	if (!NieblaMulti::On() || got == 0) return;
	const auto text = Common::PathToString(name);
	if (!NieblaMulti::IsScript(text)) return;
	const auto destination = reinterpret_cast<uint64_t>(buf);
	Memory::InvalidateMemoryForWrite(destination, got);
	NieblaMulti::Apply(text, offset, buf, got);
	Memory::FinishHostOverwrite(destination, got, true);
}

// (ram20, KYTY_RAM20=1 with native memory) A file write of a guest buffer: WriteFile reads it in kernel mode, where a
// page RAM20 (or RAM16/17/18) took - no-access, its bytes on disk - makes the write fail short with no fault (a save or a
// trophy file cut), and a page whose bytes were reset but not yet watched would be written as zeros. So the buffer goes
// through a host bounce, read by NativeGuardedRead (straight through readable pages; a window - whose hook brings the
// taken bytes back from the disk store first - over the no-access ones), and the bounce is written. A chunk the guarded
// read cannot read whole is written from the guest buffer as before. Off: the plain write (one static bool read).
static bool GuestWriteBounceOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM20");
		return v != nullptr && v[0] == '1' && v[1] == '\0' && Memory::NativeMemoryEnabled();
	}();
	return on;
}

static void WriteFromGuest(Common::File& f, const void* buf, uint32_t nbytes, uint32_t* written) {
	if (!GuestWriteBounceOn() || nbytes == 0) {
		f.Write(buf, nbytes, written);
		return;
	}
	constexpr uint32_t                Chunk = 4u << 20u;
	thread_local SoftRelease::Scratch bounce_scratch("guest write bounce");
	const auto                        bounce_hold = bounce_scratch.Use();
	auto&                             bounce      = bounce_scratch.bytes;
	uint32_t                          total       = 0;
	while (total < nbytes) {
		const uint32_t want = std::min(nbytes - total, Chunk);
		if (bounce.size() < want) bounce.resize(want);
		const auto* source = static_cast<const uint8_t*>(buf) + total;
		uint32_t    got    = 0;
		if (Memory::NativeGuardedRead(bounce.data(), source, want)) f.Write(bounce.data(), want, &got);
		else f.Write(source, want, &got);
		total += got;
		if (got < want) break;
	}
	*written = total;
}

int64_t KYTY_SYSV_ABI KernelRead(int d, void* buf, size_t nbytes) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's file call, KYTY_ESPERAS)
	PRINT_NAME();
	const Tiron4::FileScope tiron4_scope(false, nbytes); // (tiron4: ms in the guest's file calls)

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EPERM;
	}

	if (buf == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (::Libs::Network::Net::IsSocket(d)) {
		const auto result = ::Libs::Network::Net::Recv(d, buf, nbytes, 0);
		return (result >= 0 ? result : PosixToKernel(*Posix::GetErrorAddr()));
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_IF(!file->opened);

	if (nbytes > INT_MAX) {
		return KERNEL_ERROR_EINVAL;
	}
	if (file->directory) {
		Common::LockGuard lock(file->mutex);
		const auto        bytes = ReadDirectory(file, buf, nbytes);
		LOGF("\tRead %" PRIu64 " directory bytes from: %s\n", bytes,
		     Common::PathToString(file->real_name).c_str());
		return static_cast<int64_t>(bytes);
	}

	if (file->special == SpecialFile::Random) {
		FillRandomBuffer(buf, nbytes);

		LOGF("\tRead %" PRIu64 " random bytes from: %s\n", static_cast<uint64_t>(nbytes),
		     Common::PathToString(file->real_name).c_str());

		return static_cast<int64_t>(nbytes);
	}

	file->mutex.Lock();

	bool       is_invalid = file->f.IsInvalid();
	const auto read_at    = is_invalid ? int64_t {-1} : static_cast<int64_t>(file->f.Tell()); // (randomizer)
	const auto bytes_read = ReadIntoGuest(file->f, buf, static_cast<uint32_t>(nbytes));

	file->mutex.Unlock();

	if (is_invalid) {
		LOGF("\tfile is invalid\n");
		return KERNEL_ERROR_EIO;
	}

	RandomizeMsbRead(file->real_name, read_at, buf, bytes_read);
	NieblaRead(file->real_name, read_at, buf, bytes_read); // (niebla1)
	if (file->cinematic) Libs::VideoOut::NoteCinematic(nullptr);
	LogKernelRead("read", file->real_name, nbytes, -1, bytes_read);
	LOGF("\tRead %u bytes from: %s\n", bytes_read, Common::PathToString(file->real_name).c_str());

	return bytes_read;
}

int64_t KYTY_SYSV_ABI KernelWrite(int d, const void* buf, size_t nbytes) {
	PRINT_NAME();

	if (buf == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (d == 1 || d == 2) {
		auto*      out      = (d == 1 ? stdout : stderr);
		// (The C runtime may hand the guest buffer to WriteFile itself: KYTY_GUEST_LAZY_COMMIT.)
		(void)Memory::PrefaultGuestRange(buf, nbytes);
		const auto written  = std::fwrite(buf, 1, nbytes, out);
		const auto flush_ok = std::fflush(out) == 0;

		if (written != nbytes || !flush_ok) {
			return KERNEL_ERROR_EIO;
		}

		return static_cast<int64_t>(written);
	}

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EBADF;
	}

	if (::Libs::Network::Net::IsSocket(d)) {
		const auto result = ::Libs::Network::Net::Send(d, buf, nbytes, 0);
		return (result >= 0 ? result : PosixToKernel(*Posix::GetErrorAddr()));
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_NOT_IMPLEMENTED(file->directory);
	EXIT_NOT_IMPLEMENTED(file->special != SpecialFile::None);

	EXIT_IF(!file->opened);

	EXIT_NOT_IMPLEMENTED(nbytes > UINT_MAX);

	file->mutex.Lock();

	bool     is_invalid    = file->f.IsInvalid();
	uint32_t bytes_written = 0;
	if (file->append) {
		file->f.Seek(file->f.Size());
	}
	WriteFromGuest(file->f, buf, static_cast<uint32_t>(nbytes), &bytes_written); // (ram20)
	if (bytes_written < nbytes && !is_invalid) ReportWriteFailure("write", file->real_name, bytes_written, nbytes);
	if (file->sync_writes) {
		file->f.Flush();
	}

	file->mutex.Unlock();

	if (is_invalid) {
		LOGF("\tfile is invalid\n");
		return KERNEL_ERROR_EIO;
	}

	LOGF("\tWrite %u bytes to: %s\n", bytes_written, Common::PathToString(file->real_name).c_str());

	return bytes_written;
}

int64_t KYTY_SYSV_ABI KernelPread(int d, void* buf, size_t nbytes, int64_t offset) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's file call, KYTY_ESPERAS)
	PRINT_NAME();
	const Tiron4::FileScope tiron4_scope(false, nbytes); // (tiron4: ms in the guest's file calls)

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EPERM;
	}

	if (buf == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (offset < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_NOT_IMPLEMENTED(file->directory);

	EXIT_IF(!file->opened);

	EXIT_NOT_IMPLEMENTED(nbytes > UINT_MAX);

	if (file->special == SpecialFile::Random) {
		FillRandomBuffer(buf, nbytes);

		LOGF("\tRead %" PRIu64 " random bytes (pos = %" PRId64 ") from: %s\n",
		     static_cast<uint64_t>(nbytes), offset, Common::PathToString(file->real_name).c_str());

		return static_cast<int64_t>(nbytes);
	}

	file->mutex.Lock();

	bool       is_invalid = file->f.IsInvalid();
	auto       pos        = file->f.Tell();
	file->f.Seek(offset);
	const auto bytes_read = ReadIntoGuest(file->f, buf, static_cast<uint32_t>(nbytes));
	file->f.Seek(pos);

	file->mutex.Unlock();

	if (is_invalid) {
		LOGF("\tfile is invalid\n");
		return KERNEL_ERROR_EIO;
	}

	RandomizeMsbRead(file->real_name, offset, buf, bytes_read);
	NieblaRead(file->real_name, offset, buf, bytes_read); // (niebla1)
	if (file->cinematic) Libs::VideoOut::NoteCinematic(nullptr);
	LogKernelRead("pread", file->real_name, nbytes, offset, bytes_read);
	LOGF("\tRead %u bytes (pos = %" PRId64 ") from: %s\n", bytes_read, offset,
	     Common::PathToString(file->real_name).c_str());

	return bytes_read;
}

int64_t KYTY_SYSV_ABI KernelPwrite(int d, const void* buf, size_t nbytes, int64_t offset) {
	PRINT_NAME();

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EPERM;
	}

	if (buf == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (offset < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_NOT_IMPLEMENTED(file->directory);
	EXIT_NOT_IMPLEMENTED(file->special != SpecialFile::None);

	EXIT_IF(!file->opened);

	EXIT_NOT_IMPLEMENTED(nbytes > UINT_MAX);

	file->mutex.Lock();

	bool     is_invalid    = file->f.IsInvalid();
	auto     pos           = file->f.Tell();
	uint32_t bytes_written = 0;
	file->f.Seek(file->append ? file->f.Size() : static_cast<uint64_t>(offset));
	WriteFromGuest(file->f, buf, static_cast<uint32_t>(nbytes), &bytes_written); // (ram20)
	if (bytes_written < nbytes && !is_invalid) ReportWriteFailure("write", file->real_name, bytes_written, nbytes);
	if (file->sync_writes) {
		file->f.Flush();
	}
	file->f.Seek(pos);

	file->mutex.Unlock();

	if (is_invalid) {
		LOGF("\tfile is invalid\n");
		return KERNEL_ERROR_EIO;
	}

	LOGF("\tWrite %u bytes (pos = %" PRId64 ") to: %s\n", bytes_written, offset,
	     Common::PathToString(file->real_name).c_str());

	return bytes_written;
}

int64_t KYTY_SYSV_ABI KernelLseek(int d, int64_t offset, int whence) {
	PRINT_NAME();

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EBADF;
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_IF(!file->opened);

	if (file->special != SpecialFile::None) {
		return KERNEL_ERROR_ESPIPE;
	}

	Common::LockGuard lock(file->mutex);

	if (!file->directory && file->f.IsInvalid()) {
		LOGF("\tfile is invalid\n");
		return KERNEL_ERROR_EIO;
	}

	uint64_t base = 0;
	switch (whence) {
		case 0: break;
		case 1: base = file->directory ? file->dents_offset : file->f.Tell(); break;
		case 2: base = file->directory ? file->dirents.size() : file->f.Size(); break;
		default: return KERNEL_ERROR_EINVAL;
	}

	uint64_t position = 0;
	if (offset >= 0) {
		if (base > static_cast<uint64_t>(INT64_MAX - offset)) {
			return KERNEL_ERROR_EOVERFLOW;
		}
		position = base + static_cast<uint64_t>(offset);
	} else {
		const auto distance = uint64_t {0} - static_cast<uint64_t>(offset);
		if (base < distance) {
			return KERNEL_ERROR_EINVAL;
		}
		position = base - distance;
		if (position > INT64_MAX) {
			return KERNEL_ERROR_EOVERFLOW;
		}
	}

	if (file->directory) {
		file->dents_offset = position;
	} else {
		file->f.Seek(position);
		EXIT_IF(file->f.Tell() != position);
	}

	LOGF("\tLseek (pos = %" PRIu64 ") to: %s\n", position,
	     Common::PathToString(file->real_name).c_str());

	return static_cast<int64_t>(position);
}

int KYTY_SYSV_ABI KernelStat(const char* path, FileStat* sb) {
	PRINT_NAME();

	if (path == nullptr || sb == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	LOGF("\t KernelStat: %s\n", path);
	if (IntroMovieBlocked(path)) return KERNEL_ERROR_ENOENT;

	auto real_file_name = g_mount_points->ResolvePath(path);

	const auto info = Common::File::GetInfo(real_file_name);
	if (!info) {
		LOGF("\t file not found\n");
		return KERNEL_ERROR_ENOENT;
	}

	const bool is_dir = !info->is_file;

	FileStat stat {};
	stat.st_mode = 0000777u | (is_dir ? 0040000u : 0100000u);

	auto at = Common::DateTime::FromSystemUTC();
	auto wt = at;

	if (is_dir) {
		stat.st_size =
		    static_cast<int64_t>(PackDirents(Common::File::GetDirEntries(real_file_name)).size());
		stat.st_blksize = 512;
		stat.st_blocks  = stat.st_size / 512;
	} else {
		// Debug warp and game console variables: a read gets a copy of another size (KernelOpen).
		auto redirected = Loader::DemonsSoulsWarp::RedirectedSize(real_file_name);
		if (!redirected) redirected = Loader::GameArgs::RedirectedSize(real_file_name);
		if (!redirected) redirected = MenuNativoUi::RedirectedSize(real_file_name); // (menu-nativo-ui)
		if (!redirected && RandoMsb::CrossOn()) redirected = RandoMsb::RedirectedSize(Common::PathToString(real_file_name));
		stat.st_size = static_cast<int64_t>(redirected ? *redirected : info->size);
		stat.st_blksize = 512;
		stat.st_blocks  = (stat.st_size + 511) / 512;

		Common::File::GetLastAccessAndWriteTimeUTC(real_file_name, &at, &wt);
	}

	SecToTimespec(&stat.st_atim, at.ToUnix());
	SecToTimespec(&stat.st_mtim, wt.ToUnix());
	stat.st_ctim     = stat.st_atim;
	stat.st_birthtim = stat.st_mtim;
	*sb              = stat;

	return OK;
}

int KYTY_SYSV_ABI KernelFstat(int d, FileStat* sb) {
	PRINT_NAME();

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EPERM;
	}

	if (sb == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	EXIT_IF(!file->opened);

	LOGF("\tKernelFstat: %s\n", Common::PathToString(file->real_name).c_str());

	FileStat stat {};
	stat.st_mode = 0000777u | (file->directory ? 0040000u : 0100000u);

	auto at = Common::DateTime::FromSystemUTC();
	auto wt = at;

	if (file->special != SpecialFile::None) {
		stat.st_size    = 0;
		stat.st_blksize = 512;
		stat.st_blocks  = 0;
		SecToTimespec(&stat.st_atim, at.ToUnix());
		SecToTimespec(&stat.st_mtim, wt.ToUnix());
		stat.st_ctim     = stat.st_atim;
		stat.st_birthtim = stat.st_mtim;
		*sb              = stat;

		return OK;
	}

	if (!file->directory) {
		file->mutex.Lock();

		bool is_invalid = file->f.IsInvalid();
		auto size       = file->f.Size();
		file->f.GetLastAccessAndWriteTimeUTC(&at, &wt);

		file->mutex.Unlock();

		if (is_invalid) {
			LOGF("\tfile is invalid\n");
			return KERNEL_ERROR_EIO;
		}

		stat.st_size    = static_cast<int64_t>(size);
		stat.st_blksize = 512;
		stat.st_blocks  = (stat.st_size + 511) / 512;
	} else {
		stat.st_size    = static_cast<int64_t>(file->dirents.size());
		stat.st_blksize = 512;
		stat.st_blocks  = stat.st_size / 512;
	}

	SecToTimespec(&stat.st_atim, at.ToUnix());
	SecToTimespec(&stat.st_mtim, wt.ToUnix());
	stat.st_ctim     = stat.st_atim;
	stat.st_birthtim = stat.st_mtim;
	*sb              = stat;

	return OK;
}

int KYTY_SYSV_ABI KernelFtruncate(int d, int64_t length) {
	PRINT_NAME();

	if (d < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EBADF;
	}

	if (length < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	if (::Libs::Network::Net::IsSocket(d)) {
		return KERNEL_ERROR_EINVAL;
	}

	auto* file = g_files->GetFile(d);

	if (file == nullptr || !file->opened) {
		return KERNEL_ERROR_EBADF;
	}

	if (!file->writable) {
		return KERNEL_ERROR_EBADF;
	}

	if (file->directory || file->special != SpecialFile::None) {
		return KERNEL_ERROR_EINVAL;
	}

	Common::LockGuard lock(file->mutex);

	if (file->f.IsInvalid() || !file->f.Truncate(static_cast<uint64_t>(length))) {
		return KERNEL_ERROR_EIO;
	}

	LOGF("\tFtruncate (size = %" PRId64 ") file: %s\n", length,
	     Common::PathToString(file->real_name).c_str());

	return OK;
}

int KYTY_SYSV_ABI KernelUnlink(const char* path) {
	PRINT_NAME();

	if (path == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	auto real_file_name = g_mount_points->ResolvePath(path);
	if (Common::IsArchivePath(real_file_name)) {
		return KERNEL_ERROR_EROFS;
	}

	bool is_dir  = Common::File::IsDirectoryExisting(real_file_name);
	bool is_file = Common::File::IsFileExisting(real_file_name);

	if (is_dir) {
		return KERNEL_ERROR_EPERM;
	}

	if (!is_file) {
		return KERNEL_ERROR_ENOENT;
	}

	auto* open_file = g_files->GetFile(real_file_name);
	bool  ok        = (open_file != nullptr && open_file->opened && !open_file->directory
	                       ? open_file->f.Unlink()
	                       : Common::File::DeleteFile(real_file_name));

	if (!ok) {
		return KERNEL_ERROR_EIO;
	}

	LOGF("\tKernelUnlink: %s\n", path);

	return OK;
}

int KYTY_SYSV_ABI KernelRename(const char* from, const char* to) {
	PRINT_NAME();

	if (from == nullptr || to == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	auto from_path = std::string(from);
	auto to_path   = std::string(to);
	auto real_from = g_mount_points->ResolvePath(from_path);
	auto real_to   = g_mount_points->ResolvePath(to_path);
	if (Common::IsArchivePath(real_from) || Common::IsArchivePath(real_to)) {
		return KERNEL_ERROR_EROFS;
	}

	if (!Common::File::IsFileExisting(real_from)) {
		return KERNEL_ERROR_ENOENT;
	}

	Common::File::CreateDirectories(real_to.parent_path());

	if (Common::File::IsFileExisting(real_to)) {
		Common::File::DeleteFile(real_to);
	}

	if (!Common::File::RenameFile(real_from, real_to)) {
		return KERNEL_ERROR_EIO;
	}

	LOGF("\tKernelRename: %s -> %s\n", from, to);

	return OK;
}

int KYTY_SYSV_ABI KernelGetdirentries(int fd, char* buf, int nbytes, int64_t* basep) {
	PRINT_NAME();

	if (fd < DESCRIPTOR_MIN) {
		return KERNEL_ERROR_EBADF;
	}

	if (buf == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	auto* file = g_files->GetFile(fd);

	if (file == nullptr) {
		return KERNEL_ERROR_EBADF;
	}

	if (!file->directory || nbytes < static_cast<int>(DIR_BLOCK_SIZE)) {
		return KERNEL_ERROR_EINVAL;
	}

	EXIT_IF(!file->opened);
	Common::LockGuard lock(file->mutex);
	if (file->dents_offset > file->dirents.size() || file->dents_offset % DIR_BLOCK_SIZE != 0) {
		return KERNEL_ERROR_EINVAL;
	}

	LOGF("\t dir    = %s\n"
	     "\t nbytes = %d\n"
	     "\t offset = %" PRIu64 "\n",
	     Common::PathToString(file->real_name).c_str(), nbytes, file->dents_offset);

	if (basep != nullptr) {
		*basep = static_cast<int64_t>(file->dents_offset);
	}
	return static_cast<int>(
	    ReadDirectory(file, buf, AlignDown(static_cast<uint64_t>(nbytes), DIR_BLOCK_SIZE)));
}

int KYTY_SYSV_ABI KernelGetdents(int fd, char* buf, int nbytes) {
	PRINT_NAME();

	return KernelGetdirentries(fd, buf, nbytes, nullptr);
}

int KYTY_SYSV_ABI KernelMkdir(const char* path, uint16_t mode) {
	PRINT_NAME();

	if (path == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	if (std::strlen(path) > 255) {
		return KERNEL_ERROR_ENAMETOOLONG;
	}

	LOGF("\t path = %s\n"
	     "\t mode = %04" PRIx16 "\n",
	     path, mode);

	auto real_name = g_mount_points->ResolvePath(std::string(path));
	if (Common::IsArchivePath(real_name)) {
		return Common::File::IsDirectoryExisting(real_name) ? KERNEL_ERROR_EEXIST : KERNEL_ERROR_EROFS;
	}

	if (Common::File::IsDirectoryExisting(real_name)) {
		return KERNEL_ERROR_EEXIST;
	}

	if (!Common::File::CreateDirectory(real_name)) {
		return KERNEL_ERROR_EIO;
	}

	if (!Common::File::IsDirectoryExisting(real_name)) {
		return KERNEL_ERROR_ENOENT;
	}

	return OK;
}

int KYTY_SYSV_ABI KernelRmdir(const char* path) {
	PRINT_NAME();

	if (path == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	LOGF("\t path = %s\n", path);

	auto real_name = g_mount_points->ResolvePath(std::string(path));
	if (Common::IsArchivePath(real_name)) {
		return KERNEL_ERROR_EROFS;
	}

	if (!Common::File::IsDirectoryExisting(real_name)) {
		return KERNEL_ERROR_ENOENT;
	}

	if (!Common::File::DeleteDirectory(real_name)) {
		return KERNEL_ERROR_EIO;
	}

	return OK;
}

int KYTY_SYSV_ABI KernelCheckReachability(const char* path) {
	PRINT_NAME();

	if (path == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	if (std::strlen(path) > 255) {
		return KERNEL_ERROR_ENAMETOOLONG;
	}

	LOGF("\t KernelCheckReachability: %s\n", path);

	std::string mounted_path = std::string(path);

	if (IsRandomDevice(mounted_path)) {
		return OK;
	}

	auto real_name = g_mount_points->ResolvePath(mounted_path);

	if (Common::File::GetInfo(real_name)) {
		return OK;
	}

	return KERNEL_ERROR_ENOENT;
}

} // namespace Libs::LibKernel::FileSystem
