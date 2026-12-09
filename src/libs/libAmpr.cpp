#include "common/abi.h"
#include "common/archive.h"
#include "common/dateTime.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "graphics/presentation/videoOut.h"
#include "kernel/eventQueue.h"
#include "kernel/fileSystem.h"
#include "kernel/memory.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "loader/symbolDatabase.h"
#include "loader/systemContent.h"
#include "audio-vigia.h" // (audio-vigia: las lecturas del juego durante un corte de sonido)
#include "blackbox.h"
#include "f0-measure.h" // (esperas, KYTY_ESPERAS: the game thread's reads)
#include "local-platform.h"
#include "rando-msb.h"
#include "pvp-bots.h" // (pvp-bots1) KYTY_PVP_BOTS=1
#include "niebla-multi.h" // (niebla2) the host-only light fogs: the game reads its scripts through AMPR
#include "menu-nativo-ui.h" // (menu-nativo-ui) KYTY_MENU_NATIVO=1
#include "iconos-botones.h"
#include "tex-directa.h" // (iconos-nativas) a native texture's icon goes up like the game's chunks // (iconos-xbox) KYTY_BUTTON_ICONS: los iconos de botones al estilo Xbox
#include "mando-xbox.h"     // (mando-xbox) el dibujo del mando de Ajustes > Controles al estilo Xbox
#include "scene-tags.h"
#include "subida-carga.h" // (subida-carga, KYTY_SUBIDA_CARGA)
#include "shader-gate.h"
#include "slow-log.h"
#include "soft-release.h"
#include "apr-dircache.h" // (apr-dircache) KYTY_APR_DIRCACHE: tamanos desde un listado por directorio
#include "veto-carga.h" // (veto-carga2) every map load lifts the old vetoes

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <string>
#include <unordered_map>
#include <vector>

void CullNativoReiniciarMundo(const char* por); // (12-08 cull6) libs/agc.cpp, espacio global


#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

namespace Libs {

namespace AprShared {

struct ResultBuffer {
	int32_t  result      = 0;
	uint32_t errorOffset = 0;
};

struct SubmissionState {
	uint64_t command_buffer   = 0;
	uint64_t result           = 0;
	int32_t  execution_result = 0;
	uint32_t error_offset     = 0;
};

struct ResolvedPathInfo {
	int      result    = OK;
	uint32_t file_id   = 0xffffffffu;
	uint64_t file_size = 0;
	bool     is_dir    = false;
};

static std::mutex                                        g_mutex;
static uint32_t                                          g_next_submission_id = 1;
static uint32_t                                          g_next_file_id       = 1;
static std::unordered_map<uint32_t, SubmissionState>     g_submissions;
// The guest paths resolved, where they never move or go (a path is resolved once and kept), for g_resolved_paths' keys to
// view: a std::string key gave each of the ~224K paths the game resolves at start-up a heap block of its own besides
// its node (~50 characters: 64-80 bytes with the heap's header; ~10 MiB in all). Under g_mutex.
class PathArena {
public:
	std::string_view Keep(std::string_view path) {
		if (m_chunks.empty() || m_size - m_used < path.size()) {
			m_size = std::max(ChunkBytes, path.size());
			m_chunks.push_back(std::make_unique<char[]>(m_size));
			m_used = 0;
		}
		char* at = m_chunks.back().get() + m_used;
		std::memcpy(at, path.data(), path.size());
		m_used += path.size();
		return {at, path.size()};
	}

private:
	static constexpr size_t              ChunkBytes = size_t {256} << 10u;
	std::vector<std::unique_ptr<char[]>> m_chunks;
	size_t                               m_size = 0, m_used = 0;
};
static PathArena g_path_arena;
// A resolved path (its guest path in g_path_arena) and its info; it never moves or goes (a path is resolved once and kept).
struct ResolvedPath {
	std::string_view first;
	ResolvedPathInfo second;
};
// (apr-rutas) The resolved paths by guest path: entries in blocks of their own (never moved: g_files_by_id points at them)
// and an open-addressing index of 32-bit entry numbers. Before: a std::unordered_map<std::string_view, ResolvedPathInfo>,
// a heap block per path (a node of 56 bytes, 64-80 with the heap's header) and two pointers a bucket: the ~224K paths the
// game resolves at start-up (bpe::FileBase::GatherFileInfo, eboot 0x830cf0 -> 0x1d354b0 -> ResolveFilepathsToIdsAndFileSizes;
// and one per File open, 0x830760) held 39-40 MiB ([monton-censo] Apr::ResolveFilepathsToIdsAndFileSizes, log
// 20261203-004238, 133 notes). Now 40 bytes a path in 320 KiB blocks and 4 bytes a slot (half full at most). Under g_mutex.
class PathTable {
public:
	ResolvedPath* Find(std::string_view path) const {
		if (m_slots.empty()) return nullptr;
		const size_t mask = m_slots.size() - 1;
		for (size_t i = Hash(path) & mask;; i = (i + 1) & mask) {
			const uint32_t n = m_slots[i];
			if (n == 0) return nullptr;
			ResolvedPath& e = At(n - 1);
			if (e.first.size() == path.size() && std::memcmp(e.first.data(), path.data(), path.size()) == 0) return &e;
		}
	}
	// `kept` must stay valid for good (g_path_arena's) and not be in the table yet.
	ResolvedPath* Add(std::string_view kept, const ResolvedPathInfo& info) {
		if ((m_count + 1) * 2 > m_slots.size()) Grow();
		const uint32_t n = m_count++;
		if (n / BlockEntries >= m_blocks.size()) m_blocks.push_back(std::make_unique<ResolvedPath[]>(BlockEntries));
		ResolvedPath& e = At(n);
		e.first         = kept;
		e.second        = info;
		Place(n);
		return &e;
	}

private:
	static constexpr uint32_t BlockEntries = 8192;
	static size_t Hash(std::string_view path) { return std::hash<std::string_view> {}(path); }
	ResolvedPath& At(uint32_t n) const { return m_blocks[n / BlockEntries][n % BlockEntries]; }
	void Place(uint32_t n) {
		const size_t mask = m_slots.size() - 1;
		size_t       i    = Hash(At(n).first) & mask;
		while (m_slots[i] != 0) i = (i + 1) & mask;
		m_slots[i] = n + 1;
	}
	void Grow() {
		// (a power of two, at least four times the entries: a quarter to half full)
		size_t size = size_t {1} << 12u;
		while (size < (static_cast<size_t>(m_count) + 1) * 4) size <<= 1u;
		std::vector<uint32_t>().swap(m_slots);
		m_slots.assign(size, 0);
		for (uint32_t n = 0; n < m_count; ++n) Place(n);
	}
	std::vector<std::unique_ptr<ResolvedPath[]>> m_blocks;
	std::vector<uint32_t>                        m_slots;
	uint32_t                                     m_count = 0;
};
static PathTable g_resolved_paths;
// The files by id (at file_id - 1: ids are handed out in order from 1, under g_mutex): their g_resolved_paths entries
// (the guest path and its info). Two maps by id held a second copy of each host path and its size before: the game
// resolves its ~250K paths at start-up, so the copies were tens of MiB of heap.
static std::vector<const ResolvedPath*> g_files_by_id;
// The host paths of the files read so far, by id: made from the guest path at a file's first read as resolving it makes
// them (GetRealFilename: the mount point's directory or archive and the rest of the path). The game resolves ~224K paths
// at start-up and reads a few thousand: a host path kept with each was ~140 bytes of heap apiece (~35 MiB).
static std::unordered_map<uint32_t, std::string> g_host_paths;

static bool IsValidGuestRange(uint64_t addr, uint64_t size, bool write = false) {
	(void)write;
	if (size == 0) {
		return true;
	}
	return addr != 0 && addr <= std::numeric_limits<uint64_t>::max() - size;
}

static bool ReadGuestBytes(uint64_t addr, void* out, uint64_t size) {
	if (out == nullptr || !IsValidGuestRange(addr, size)) {
		return false;
	}
	std::memcpy(out, reinterpret_cast<const void*>(addr), static_cast<size_t>(size));
	return true;
}

static bool WriteGuestBytes(uint64_t addr, const void* in, uint64_t size) {
	if (in == nullptr || !IsValidGuestRange(addr, size, true)) {
		return false;
	}
	std::memcpy(reinterpret_cast<void*>(addr), in, static_cast<size_t>(size));
	return true;
}

template <typename T>
static bool ReadGuest(uint64_t addr, T* value) {
	return ReadGuestBytes(addr, value, sizeof(T));
}

template <typename T>
static bool WriteGuest(uint64_t addr, const T& value) {
	return WriteGuestBytes(addr, &value, sizeof(T));
}

static int ReadGuestCString(uint64_t addr, char* out, size_t out_size) {
	if (addr == 0) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	const auto* src = reinterpret_cast<const char*>(addr);
	for (size_t pos = 0; pos < out_size; pos++) {
		if (addr > std::numeric_limits<uint64_t>::max() - pos) {
			return LibKernel::KERNEL_ERROR_EFAULT;
		}
		out[pos] = src[pos];
		if (out[pos] == '\0') {
			return OK;
		}
	}

	return LibKernel::KERNEL_ERROR_ENAMETOOLONG;
}

static void RegisterHostPathLocked(uint32_t file_id, const ResolvedPath* entry) {
	if (g_files_by_id.size() < file_id) {
		g_files_by_id.resize(file_id, nullptr);
	}
	g_files_by_id[file_id - 1] = entry;
}

static const ResolvedPath* FindFileLocked(uint32_t file_id) {
	return file_id != 0 && file_id <= g_files_by_id.size() ? g_files_by_id[file_id - 1] : nullptr;
}

static bool TryGetHostPath(uint32_t file_id, std::string* out) {
	std::string guest_path;
	{
		std::scoped_lock lock(g_mutex);
		const auto*      entry = FindFileLocked(file_id);
		if (entry == nullptr) {
			return false;
		}
		if (const auto kept = g_host_paths.find(file_id); kept != g_host_paths.end()) {
			*out = kept->second;
			return true;
		}
		guest_path.assign(entry->first);
	}
	// (Outside g_mutex, as ResolveOnePath: the mount points take a lock of their own.)
	auto             host_path = Common::PathToString(LibKernel::FileSystem::GetRealFilename(guest_path));
	std::scoped_lock lock(g_mutex);
	*out = g_host_paths.try_emplace(file_id, std::move(host_path)).first->second;
	return true;
}

static bool TryGetHostFileSize(uint32_t file_id, uint64_t* out) {
	std::scoped_lock lock(g_mutex);
	const auto*      entry = FindFileLocked(file_id);
	if (entry == nullptr) {
		return false;
	}
	*out = entry->second.is_dir ? 0 : entry->second.file_size;
	return true;
}

static int GetHostPathStat(const std::string& host_path, LibKernel::FileSystem::FileStat* st) {
	if (st == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto path    = Common::PathFromUtf8(host_path); // (kept as UTF-8)
	const bool is_dir  = Common::File::IsDirectoryExisting(path);
	const bool is_file = Common::File::IsFileExisting(path);
	if (!is_dir && !is_file) {
		return LibKernel::KERNEL_ERROR_ENOENT;
	}

	LibKernel::FileSystem::FileStat stat {};
	stat.st_mode = 0000777u | (is_dir ? 0040000u : 0100000u);

	auto at = Common::DateTime::FromSystemUTC();
	auto wt = at;

	if (is_dir) {
		stat.st_size    = 0;
		stat.st_blksize = 512;
		stat.st_blocks  = 0;
	} else {
		stat.st_size    = static_cast<int64_t>(Common::File::Size(path));
		stat.st_blksize = 512;
		stat.st_blocks  = (stat.st_size + 511) / 512;

		Common::File::GetLastAccessAndWriteTimeUTC(path, &at, &wt);
	}

	stat.st_atim.tv_sec  = static_cast<int64_t>(at.ToUnix());
	stat.st_atim.tv_nsec = static_cast<int64_t>(
	    (at.ToUnix() - static_cast<double>(stat.st_atim.tv_sec)) * 1000000000.0);
	stat.st_mtim.tv_sec  = static_cast<int64_t>(wt.ToUnix());
	stat.st_mtim.tv_nsec = static_cast<int64_t>(
	    (wt.ToUnix() - static_cast<double>(stat.st_mtim.tv_sec)) * 1000000000.0);
	stat.st_ctim     = stat.st_atim;
	stat.st_birthtim = stat.st_mtim;
	*st              = stat;

	return OK;
}

static int ResolveOnePath(const char* guest_path, uint32_t* id, uint64_t* size) {
	if (guest_path == nullptr || guest_path[0] == '\0') {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	ResolvedPathInfo  info {};
	const std::string path(guest_path);
	bool              found = false;
	{
		std::scoped_lock lock(g_mutex);
		if (const auto* it = g_resolved_paths.Find(path); it != nullptr) {
			info  = it->second;
			found = true;
		}
	}

	if (!found && LibKernel::FileSystem::IntroMovieBlocked(path.c_str())) {
		info.result = LibKernel::KERNEL_ERROR_ENOENT;
		found       = true;
	}
	if (!found) {
		const auto real_path = LibKernel::FileSystem::GetRealFilename(path);

		// (One query for the kind and the size: the game resolves its ~250K paths at start-up.)
		// (apr-dircache) /app0: un listado por directorio en vez de una consulta por ruta (solo aciertos)
		std::optional<Common::File::Info> found_info;
		const bool juego = AprDirCache::On() && path.rfind("/app0/", 0) == 0;
		if (juego) {
			if (const auto e = AprDirCache::Find(real_path)) {
				Common::File::Info fi {};
				fi.is_file = e->is_file;
				fi.size    = e->size;
				found_info = fi;
			}
		}
		if (!found_info) {
			const auto t0 = std::chrono::steady_clock::now();
			found_info    = Common::File::GetInfo(real_path);
			AprDirCache::ConsultaHecha(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
		}
		if (juego) AprDirCache::Cuenta();
		if (!found_info) {
			info.result = LibKernel::KERNEL_ERROR_ENOENT;
		} else if (!found_info->is_file) {
			info.is_dir    = true;
			info.file_size = 0x10000;
		} else {
			info.file_size = found_info->size;
			if (const auto ui = MenuNativoUi::RedirectedSize(real_path)) info.file_size = *ui; // (menu-nativo-ui)
			// (randomizer, fase 2) Un MSB con enemigos de otros mundos se lee de una copia más grande: su tamaño.
			if (RandoMsb::CrossOn()) {
				if (const auto cross = RandoMsb::RedirectedSize(Common::PathToString(real_path))) info.file_size = *cross;
			}
		}

		bool log_missing = false;
		{
			std::scoped_lock lock(g_mutex);
			auto*      it       = g_resolved_paths.Find(path);
			const bool inserted = it == nullptr;
			if (inserted) it = g_resolved_paths.Add(g_path_arena.Keep(path), info);
			if (!inserted) {
				info = it->second;
			} else if (info.result == OK) {
				// One id per path. Ids hashed from the path collided (13 pairs among Demon's Souls' 250K
				// files, which the game resolves at start-up): one file of a pair read the other's bytes.
				info.file_id = it->second.file_id = g_next_file_id++;
				RegisterHostPathLocked(info.file_id, it);
			} else if (info.result == LibKernel::KERNEL_ERROR_ENOENT) {
				log_missing = true;
			}
		}
		if (log_missing) {
			LOGF("\tAPR resolve missing path: %s -> %s\n", guest_path, Common::PathToString(real_path).c_str());
		}
	}

	if (info.result != OK) {
		return info.result;
	}

	if (id != nullptr) {
		if (!AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(id), sizeof(*id), true)) {
			return LibKernel::KERNEL_ERROR_EFAULT;
		}
		*id = info.file_id;
	}

	if (size != nullptr) {
		if (!AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(size), sizeof(*size), true)) {
			return LibKernel::KERNEL_ERROR_EFAULT;
		}
		*size = info.file_size;
	}

	return OK;
}

static int ResolvePathsCommon(const char* const* path_list, uint32_t count, uint32_t* ids,
                              uint64_t* sizes, uint32_t* error_index, const char* prefix, int* results) {
	if (path_list == nullptr || count == 0 || count > 1024 ||
	    (ids == nullptr && sizes == nullptr && results == nullptr)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	if (error_index != nullptr &&
	    !AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(error_index), sizeof(*error_index),
	                                  true)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (ids != nullptr && !AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(ids),
	                                                    count * sizeof(*ids), true)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (sizes != nullptr && !AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(sizes),
	                                                      count * sizeof(*sizes), true)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (results != nullptr && !AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(results),
	                                                        count * sizeof(*results), true)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	if (!IsValidGuestRange(reinterpret_cast<uint64_t>(path_list), count * sizeof(*path_list))) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	char prefix_buf[1024] {};
	if (prefix != nullptr) {
		const int result = ReadGuestCString(reinterpret_cast<uint64_t>(prefix), prefix_buf,
		                                   sizeof(prefix_buf));
		if (result != OK) {
			return result;
		}
	}
	const auto prefix_size   = std::strlen(prefix_buf);
	uint32_t   success_count = 0;
	for (uint32_t i = 0; i < count; i++) {
		char resolved_path[1024] {};
		// Concatenate the prefix literally, including an empty prefix.
		std::memcpy(resolved_path, prefix_buf, prefix_size);
		int result = ReadGuestCString(reinterpret_cast<uint64_t>(path_list[i]),
		                             resolved_path + prefix_size, sizeof(resolved_path) - prefix_size);
		if (result == OK) {
			result = ResolveOnePath(resolved_path, ids != nullptr ? &ids[i] : nullptr,
			                        sizes != nullptr ? &sizes[i] : nullptr);
		}

		if (results != nullptr) {
			results[i] = result;
		}
		if (result == OK) {
			success_count++;
		} else {
			if (ids != nullptr) {
				ids[i] = 0xffffffffu;
			}
			if (sizes != nullptr) {
				sizes[i] = 0;
			}
			if (error_index != nullptr) {
				*error_index = static_cast<uint32_t>(i);
			}
			if (results == nullptr) {
				return result;
			}
		}
	}

	return results != nullptr ? static_cast<int>(success_count) : OK;
}

static uint32_t AllocateSubmissionId(uint64_t command_buffer, uint64_t result) {
	std::scoped_lock lock(g_mutex);

	auto id = g_next_submission_id++;
	if (id == 0) {
		id = g_next_submission_id++;
	}
	g_submissions[id] = SubmissionState {command_buffer, result};
	return id;
}

static void SetSubmissionResult(uint32_t submission_id, int32_t execution_result,
                                uint32_t error_offset) {
	std::scoped_lock lock(g_mutex);
	auto             it = g_submissions.find(submission_id);
	if (it != g_submissions.end()) {
		it->second.execution_result = execution_result;
		it->second.error_offset     = error_offset;
	}
}

static bool CompleteSubmission(uint32_t submission_id, SubmissionState* state) {
	std::scoped_lock lock(g_mutex);
	auto             it = g_submissions.find(submission_id);
	if (it == g_submissions.end()) {
		return false;
	}
	if (state != nullptr) {
		*state = it->second;
	}
	g_submissions.erase(it);
	return true;
}

static int WriteResult(void* result, int32_t execution_result = 0, uint32_t error_offset = 0) {
	if (result == nullptr) {
		return OK;
	}
	ResultBuffer res {};
	res.result      = execution_result;
	res.errorOffset = error_offset;
	if (!WriteGuest(reinterpret_cast<uint64_t>(result), res)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	return OK;
}

} // namespace AprShared

namespace LibAmpr::Ampr {
static int ExecuteAprCommandBuffer(uint64_t command_buffer, int32_t* execution_result,
                                   uint32_t* error_offset);
static bool TrySubmitAprAsync(uint64_t command_buffer, int* result);
}

namespace LibKernelApr {

LIB_VERSION("libkernel", 1, "libkernel", 1, 1);

namespace Apr {

// TODO: change helper name
static int KernelSyscallResult(int result) {
	if (result >= OK) {
		return result;
	}

	// TODO: actually __error() thread local
	*Posix::GetErrorAddr() = LibKernel::KernelToPosix(result);
	return -1;
}

static int KYTY_SYSV_ABI ResolveFilepathsToIds(const char* const* path_list, uint32_t count, uint32_t* ids,
                                               uint32_t* error_index) {
	PRINT_NAME();

	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, nullptr,
	                                                         error_index, nullptr, nullptr));
}

static int KYTY_SYSV_ABI GetFileStat(uint32_t file_id, LibKernel::FileSystem::FileStat* st) {
	PRINT_NAME();

	if (st == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	std::string host_path;
	if (!AprShared::TryGetHostPath(file_id, &host_path)) {
		LOGF("\tAPR stat failed for unknown file id: 0x%08" PRIx32 "\n", file_id);
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_ENOENT);
	}
	if (!AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(st), sizeof(*st), true)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}

	return KernelSyscallResult(AprShared::GetHostPathStat(host_path, st));
}

static int KYTY_SYSV_ABI GetFileSize(uint32_t file_id, uint64_t* size) {
	PRINT_NAME();

	if (size == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}
	if (!AprShared::IsValidGuestRange(reinterpret_cast<uint64_t>(size), sizeof(*size), true)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}

	std::string host_path;
	if (!AprShared::TryGetHostPath(file_id, &host_path)) {
		LOGF("\tAPR size failed for unknown file id: 0x%08" PRIx32 "\n", file_id);
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_ENOENT);
	}

	uint64_t cached_size = 0;
	if (AprShared::TryGetHostFileSize(file_id, &cached_size)) {
		*size = cached_size;
		return OK;
	}

	const auto path = Common::PathFromUtf8(host_path); // (kept as UTF-8)
	if (Common::File::IsDirectoryExisting(path)) {
		*size = 0;
		return OK;
	}
	if (!Common::File::IsFileExisting(path)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_ENOENT);
	}

	*size = Common::File::Size(path);
	return OK;
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsAndFileSizes(const char* const* path_list, uint32_t count,
                                                           uint32_t* ids, uint64_t* sizes,
                                                           uint32_t* error_index) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, error_index, nullptr, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIds(const char* prefix, const char* const* path_list,
                                                         uint32_t count, uint32_t* ids,
                                                         uint32_t* error_index) {
	PRINT_NAME();

	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, nullptr,
	                                                         error_index, prefix, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsAndFileSizes(const char* prefix,
                                                                     const char* const* path_list,
                                                                     uint32_t count, uint32_t* ids,
                                                                     uint64_t* sizes,
                                                                     uint32_t* error_index) {
	PRINT_NAME();

	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, sizes,
	                                                         error_index, prefix, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsForEach(const char* const* path_list, uint32_t count,
                                                      uint32_t* ids, int* results) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, nullptr, nullptr, nullptr, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsAndFileSizesForEach(const char* const* path_list,
                                                                  uint32_t count, uint32_t* ids,
                                                                  uint64_t* sizes, int* results) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, nullptr, nullptr, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsForEach(const char* prefix,
                                                                const char* const* path_list,
                                                                uint32_t count, uint32_t* ids,
                                                                int* results) {
	PRINT_NAME();

	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, nullptr,
	                                                         nullptr, prefix, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsAndFileSizesForEach(
    const char* prefix, const char* const* path_list, uint32_t count, uint32_t* ids, uint64_t* sizes,
    int* results) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, nullptr, prefix, results));
}

static int KYTY_SYSV_ABI SubmitCommandBufferAndGetResult(void*     command_buffer, uint64_t,
                                                         void*     result,
                                                         uint32_t* out_submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	const auto id =
	    AprShared::AllocateSubmissionId(command_buffer_addr, reinterpret_cast<uint64_t>(result));

	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	auto submit_result = LibAmpr::Ampr::ExecuteAprCommandBuffer(command_buffer_addr,
	                                                            &execution_result, &error_offset);
	if (submit_result != OK) {
		return KernelSyscallResult(submit_result);
	}
	AprShared::SetSubmissionResult(id, execution_result, error_offset);

	if (out_submission_id != nullptr) {
		if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
			return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
		}
	}

	return KernelSyscallResult(AprShared::WriteResult(result, execution_result, error_offset));
}

static int KYTY_SYSV_ABI SubmitCommandBuffer(void* command_buffer, uint64_t) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	// (ampr-async, KYTY_AMPR_ASYNC=1) As the console's: queued to the I/O threads, back at once (TrySubmitAprAsync).
	if (int async_result = OK; LibAmpr::Ampr::TrySubmitAprAsync(reinterpret_cast<uint64_t>(command_buffer), &async_result)) {
		return KernelSyscallResult(async_result);
	}
	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	return KernelSyscallResult(LibAmpr::Ampr::ExecuteAprCommandBuffer(
	    reinterpret_cast<uint64_t>(command_buffer), &execution_result, &error_offset));
}

static int KYTY_SYSV_ABI SubmitCommandBufferAndGetId(void*     command_buffer, uint64_t,
                                                     uint32_t* out_submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer == nullptr || out_submission_id == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	const auto id                  = AprShared::AllocateSubmissionId(command_buffer_addr, 0);

	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	auto submit_result = LibAmpr::Ampr::ExecuteAprCommandBuffer(command_buffer_addr,
	                                                            &execution_result, &error_offset);
	if (submit_result != OK) {
		return KernelSyscallResult(submit_result);
	}
	AprShared::SetSubmissionResult(id, execution_result, error_offset);

	if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}

	return OK;
}

static int KYTY_SYSV_ABI WaitCommandBuffer(uint32_t submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	AprShared::SubmissionState state {};
	if (!AprShared::CompleteSubmission(submission_id, &state)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_ESRCH);
	}
	if (state.result != 0) {
		return KernelSyscallResult(AprShared::WriteResult(
		    reinterpret_cast<void*>(state.result), state.execution_result, state.error_offset));
	}
	return OK;
}

} // namespace Apr

LIB_DEFINE(InitLibKernel_1_Apr) {
	LIB_FUNC("WT-5NKy42fw", Apr::ResolveFilepathsToIds);
	LIB_FUNC("ApkYaHb8Sek", Apr::GetFileStat);
	LIB_FUNC("WvEu7yl3Ivg", Apr::GetFileSize);
	LIB_FUNC("gEpBkcwxUjw", Apr::ResolveFilepathsToIdsAndFileSizes);
	LIB_FUNC("i3HWvW35jao", Apr::ResolveFilepathsWithPrefixToIds);
	LIB_FUNC("w5fcCG+t31g", Apr::ResolveFilepathsWithPrefixToIdsAndFileSizes);
	LIB_FUNC("eYAh2vlCY-U", Apr::ResolveFilepathsToIdsForEach);
	LIB_FUNC("QzB4O+bJQyA", Apr::ResolveFilepathsToIdsAndFileSizesForEach);
	LIB_FUNC("VB-BtuIW8Xc", Apr::ResolveFilepathsWithPrefixToIdsForEach);
	LIB_FUNC("C+Khtbbx2g8", Apr::ResolveFilepathsWithPrefixToIdsAndFileSizesForEach);
	LIB_FUNC("ASoW5WE-UPo", Apr::SubmitCommandBufferAndGetResult);
	LIB_FUNC("rqwFKI4PAiM", Apr::WaitCommandBuffer);
	LIB_FUNC("eE4Szl8sil8", Apr::SubmitCommandBuffer);
	LIB_FUNC("qvMUCyyaCSI", Apr::SubmitCommandBufferAndGetId);
}

} // namespace LibKernelApr

namespace LibAmpr {

LIB_VERSION("Ampr", 1, "Ampr", 1, 1);

namespace Ampr {

constexpr uint64_t COMMAND_BUFFER_TYPE_OFFSET    = 0x00;
constexpr uint64_t COMMAND_BUFFER_OFFSET_OFFSET  = 0x04;
constexpr uint64_t COMMAND_BUFFER_NUM_OFFSET     = 0x08;
constexpr uint64_t COMMAND_BUFFER_SIZE_OFFSET    = 0x0c;
constexpr uint64_t COMMAND_BUFFER_DATA_OFFSET    = 0x10;
constexpr uint64_t COMMAND_BUFFER_SIZE           = 0x18;
constexpr uint64_t APR_COMMAND_BUFFER_MAP_OFFSET = 0x18;
constexpr uint64_t APR_COMMAND_BUFFER_SG_OFFSET  = 0x20;
constexpr uint32_t COMMAND_BUFFER_SIZE_MAX       = 64 * 1024 * 1024;
constexpr uint64_t READ_FILE_RECORD_SIZE         = 0x14;
constexpr uint64_t READ_FILE_RECORD_SIZE_EXT     = 0x18;
constexpr uint64_t READ_GATHER_RECORD_SIZE       = 0x08;
constexpr uint64_t READ_GATHER_RECORD_SIZE_EXT   = 0x0c;
constexpr uint64_t READ_SCATTER_RECORD_SIZE      = 0x0c;
constexpr uint64_t READ_GATHER_SCATTER_SIZE      = 0x10;
constexpr uint64_t READ_GATHER_SCATTER_SIZE_EXT  = 0x14;
constexpr uint64_t RESET_GATHER_SCATTER_SIZE     = 0x04;
constexpr uint64_t KERNEL_EVENT_RECORD_SIZE      = 0x20;
constexpr uint64_t APR_MAP_BEGIN_RECORD_SIZE     = 0x0c;
constexpr uint64_t APR_MAP_DIRECT_BEGIN_SIZE     = 0x10;
constexpr uint64_t APR_MAP_END_RECORD_SIZE       = 0x04;
constexpr uint64_t AMM_MAP_RECORD_SIZE           = 0x20;
constexpr uint64_t AMM_MAP_DIRECT_RECORD_SIZE    = 0x30;
constexpr uint64_t AMM_UNMAP_RECORD_SIZE         = 0x20;
constexpr uint64_t AMM_PAGE_SIZE                 = 0x4000;
constexpr int      AMM_MAP_FIXED                 = 0x10;
constexpr int      AMM_USAGE_DIRECT              = 0;
constexpr int      AMM_USAGE_AUTO                = 1;
constexpr int      PROT_CPU_READ                 = 0x01;
constexpr int      PROT_CPU_WRITE                = 0x02;
constexpr int      PROT_CPU_EXEC                 = 0x04;
constexpr int      PROT_GPU_READ                 = 0x10;
constexpr int      PROT_GPU_WRITE                = 0x20;
constexpr int      PROT_AMPR_READ                = 0x40;
constexpr int      PROT_AMPR_WRITE               = 0x80;
constexpr int      PROT_ACP_READ                 = 0x100;
constexpr int      PROT_ACP_WRITE                = 0x200;
constexpr uint64_t AMM_VA_START                  = 0x0000001000000000ull;
constexpr uint64_t AMM_VA_SIZE                   = 0x0000001000000000ull;
constexpr uint64_t APR_MAX_READ_LENGTH           = 0x0000000100000000ull;
constexpr uint64_t APR_MAX_FILE_OFFSET           = 0x0000010000000000ull;
constexpr uint64_t APR_MAX_APP_ADDRESS           = 0x0000f00000000000ull;
constexpr uint64_t APR_HOST_READ_CHUNK_SIZE      = 4 * 1024 * 1024;
// A read of up to a stream piece from a file of these sizes reads the whole file in the background
// (LocalPlatform::PrefetchKeptFile): the game's audio streams (.at9, .xvag) are 16 KiB pieces of files of 1 to 13 MiB;
// the tens of thousands of small files it reads whole in one piece are not read again.
constexpr uint64_t APR_STREAM_PIECE_SIZE         = 64 * 1024;
constexpr uint64_t APR_PREFETCH_MIN_FILE_SIZE    = 1024 * 1024;
constexpr uint64_t APR_PREFETCH_MAX_FILE_SIZE    = 16 * 1024 * 1024;
constexpr uint32_t APR_TYPE_GATHER_SCATTER_VALID = 0x00010000;
constexpr uint32_t APR_TYPE_MAP_ACTIVE           = 0x00020000;

enum class AmmCommandKind : uint32_t {
	MapAuto,
	MapDirect,
	Unmap,
};

struct CommandBufferState {
	uint64_t buffer           = 0;
	uint64_t size             = 0;
	uint64_t write_offset     = 0;
	bool     header_validated = false;
	bool     buffer_validated = false;
	struct ReadFileCommand {
		uint64_t record_offset = 0;
		uint32_t file_id       = 0;
		uint64_t destination   = 0;
		uint64_t size          = 0;
		uint64_t file_offset   = 0;
	};
	struct KernelEventCommand {
		uint64_t record_offset = 0;
		uint64_t eq            = 0;
		int32_t  id            = 0;
		uint64_t data          = 0;
	};
	struct WriteAddressCommand {
		uint64_t record_offset = 0;
		uint64_t address       = 0;
		uint64_t value         = 0;
	};
	struct AmmMapCommand {
		uint64_t       record_offset = 0;
		AmmCommandKind kind          = AmmCommandKind::MapAuto;
		uint64_t       va            = 0;
		uint64_t       dmem_offset   = 0;
		uint64_t       size          = 0;
		int32_t        type          = 0;
		int32_t        prot          = 0;
		uint8_t        gpu_mask_id   = 0;
	};
	std::vector<ReadFileCommand>     read_file_commands;
	std::vector<KernelEventCommand>  kernel_event_commands;
	std::vector<WriteAddressCommand> write_address_commands;
	std::vector<AmmMapCommand>       amm_map_commands;
	bool                             gather_scatter_valid       = false;
	uint32_t                         gather_scatter_file_id     = 0;
	uint64_t                         gather_scatter_destination = 0;
	uint64_t                         gather_scatter_file_offset = 0;
};

struct AmmAutoPoolRange {
	uint64_t start = 0;
	uint64_t size  = 0;
	uint64_t used  = 0;
};

struct AmmVirtualAddressRanges {
	uint64_t va_start          = 0;
	uint64_t va_end            = 0;
	uint64_t multimap_va_start = 0;
	uint64_t multimap_va_end   = 0;
};

struct AmmUsageStatsData {
	uint64_t size_in_bytes                                    = 0;
	uint16_t num_page_table_pool_entries                      = 0;
	uint16_t snapshot_page_table_pool_allocated_entries       = 0;
	uint16_t high_watermark_allocated_page_table_pool_entries = 0;
	uint16_t reserved1                                        = 0;
	uint32_t ring_idle_flags                                  = 0;
};
static_assert(sizeof(AmmUsageStatsData) == 0x18);

static std::mutex                                       g_command_buffer_mutex;
static std::unordered_map<uint64_t, CommandBufferState> g_command_buffers;
static std::unordered_map<uint64_t, uint64_t>           g_command_buffer_aliases;
static std::mutex                                       g_amm_auto_pool_mutex;
static std::vector<AmmAutoPoolRange>                    g_amm_auto_pool;
using CommandBufferIterator = std::unordered_map<uint64_t, CommandBufferState>::iterator;

static bool HasQueuedCommands(const CommandBufferState& state) {
	return !state.read_file_commands.empty() || !state.kernel_event_commands.empty() ||
	       !state.write_address_commands.empty() || !state.amm_map_commands.empty();
}

static void RegisterCommandBufferAliasLocked(uint64_t command_buffer, uint64_t buffer) {
	for (auto it = g_command_buffer_aliases.begin(); it != g_command_buffer_aliases.end();) {
		if (it->second == command_buffer) {
			it = g_command_buffer_aliases.erase(it);
		} else {
			++it;
		}
	}

	if (buffer != 0 && buffer != command_buffer) {
		g_command_buffer_aliases[buffer] = command_buffer;
	}
}

static void EraseCommandBufferStateLocked(uint64_t command_buffer) {
	g_command_buffers.erase(command_buffer);
	for (auto it = g_command_buffer_aliases.begin(); it != g_command_buffer_aliases.end();) {
		if (it->first == command_buffer || it->second == command_buffer) {
			it = g_command_buffer_aliases.erase(it);
		} else {
			++it;
		}
	}
}

static bool AddU64(uint64_t a, uint64_t b, uint64_t* out) {
	if (out == nullptr || std::numeric_limits<uint64_t>::max() - a < b) {
		return false;
	}

	*out = a + b;
	return true;
}

static bool IsValidAprFileOffset(uint64_t file_offset) {
	return file_offset < APR_MAX_FILE_OFFSET;
}

static bool IsValidAprReadSize(uint64_t size) {
	return size != 0 && size <= APR_MAX_READ_LENGTH;
}

static bool IsValidAprReadRange(uint64_t destination, uint64_t size) {
	return IsValidAprReadSize(size) && destination <= APR_MAX_APP_ADDRESS &&
	       APR_MAX_APP_ADDRESS - destination >= size;
}

static uint64_t KernelErrorU64(int error) {
	return static_cast<uint32_t>(error);
}

template <typename T>
static T ReadCommandBufferUnchecked(uint64_t addr) {
	T value {};
	std::memcpy(&value, reinterpret_cast<const void*>(addr), sizeof(value));
	return value;
}

template <typename T>
static void WriteCommandBufferUnchecked(uint64_t addr, const T& value) {
	std::memcpy(reinterpret_cast<void*>(addr), &value, sizeof(value));
}

static bool ValidateCommandBufferHeader(uint64_t            command_buffer,
                                        CommandBufferState* state = nullptr) {
	if (state != nullptr && state->header_validated) {
		return true;
	}
	if (!AprShared::IsValidGuestRange(command_buffer, COMMAND_BUFFER_SIZE, true)) {
		return false;
	}
	if (state != nullptr) {
		state->header_validated = true;
	}
	return true;
}

static bool ValidateCommandBufferBacking(CommandBufferState* state) {
	if (state == nullptr || state->buffer == 0 || state->size == 0) {
		return false;
	}
	if (state->buffer_validated) {
		return true;
	}
	if (!AprShared::IsValidGuestRange(state->buffer, state->size, true)) {
		return false;
	}
	state->buffer_validated = true;
	return true;
}

static bool LoadCommandBufferStateFromGuest(uint64_t command_buffer, CommandBufferState* state) {
	if (state == nullptr || !ValidateCommandBufferHeader(command_buffer)) {
		return false;
	}

	CommandBufferState loaded {};
	loaded.buffer =
	    ReadCommandBufferUnchecked<uint64_t>(command_buffer + COMMAND_BUFFER_DATA_OFFSET);
	loaded.size = ReadCommandBufferUnchecked<uint32_t>(command_buffer + COMMAND_BUFFER_SIZE_OFFSET);
	loaded.write_offset =
	    ReadCommandBufferUnchecked<uint32_t>(command_buffer + COMMAND_BUFFER_OFFSET_OFFSET);
	loaded.header_validated = true;
	*state                  = loaded;
	return true;
}

static bool GetOrCreateCommandBufferStateLocked(uint64_t               command_buffer,
                                                CommandBufferIterator* out) {
	if (out == nullptr) {
		return false;
	}

	auto it = g_command_buffers.find(command_buffer);
	if (it == g_command_buffers.end()) {
		CommandBufferState state {};
		if (!LoadCommandBufferStateFromGuest(command_buffer, &state)) {
			return false;
		}
		it = g_command_buffers.emplace(command_buffer, state).first;
	}

	*out = it;
	return true;
}

static bool EnsureCommandBufferRecordSpace(uint64_t command_buffer, CommandBufferState* state,
                                           uint64_t record_size) {
	if (state == nullptr || record_size == 0 ||
	    !ValidateCommandBufferHeader(command_buffer, state) || state->buffer == 0 ||
	    record_size > state->size || state->write_offset > state->size - record_size) {
		return false;
	}

	return ValidateCommandBufferBacking(state);
}

static bool CommitCommandBufferRecord(uint64_t command_buffer, CommandBufferState* state,
                                      uint64_t record_size) {
	if (state == nullptr) {
		return false;
	}

	state->write_offset += record_size;
	if (state->write_offset > std::numeric_limits<uint32_t>::max()) {
		return false;
	}

	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_OFFSET_OFFSET,
	                            static_cast<uint32_t>(state->write_offset));
	const auto num =
	    ReadCommandBufferUnchecked<int32_t>(command_buffer + COMMAND_BUFFER_NUM_OFFSET);
	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_NUM_OFFSET, num + 1);
	return true;
}

static void UpdateCommandBufferTypeFlagsUnchecked(uint64_t command_buffer, uint32_t set_bits,
                                                  uint32_t clear_bits) {
	auto type = ReadCommandBufferUnchecked<uint32_t>(command_buffer + COMMAND_BUFFER_TYPE_OFFSET);
	type |= set_bits;
	type &= ~clear_bits;
	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_TYPE_OFFSET, type);
}

static uint64_t AprReadFileRecordSize(uint64_t file_offset) {
	return (file_offset >> 32u) != 0 ? READ_FILE_RECORD_SIZE_EXT : READ_FILE_RECORD_SIZE;
}

static uint64_t AprReadGatherRecordSize(uint64_t file_offset) {
	return file_offset > 0x3ffffu ? READ_GATHER_RECORD_SIZE_EXT : READ_GATHER_RECORD_SIZE;
}

static uint64_t AprReadGatherScatterRecordSize(uint64_t file_offset) {
	return (file_offset >> 32u) != 0 ? READ_GATHER_SCATTER_SIZE_EXT : READ_GATHER_SCATTER_SIZE;
}

static bool UpdateCommandBufferTypeFlags(uint64_t command_buffer, uint32_t set_bits,
                                         uint32_t clear_bits) {
	if (!ValidateCommandBufferHeader(command_buffer)) {
		return false;
	}
	UpdateCommandBufferTypeFlagsUnchecked(command_buffer, set_bits, clear_bits);
	return true;
}

static std::unordered_map<uint64_t, CommandBufferState>::iterator
ResolveCommandBufferStateLocked(uint64_t command_buffer) {
	auto it = g_command_buffers.find(command_buffer);
	if (it != g_command_buffers.end() && HasQueuedCommands(it->second)) {
		return it;
	}

	const auto alias = g_command_buffer_aliases.find(command_buffer);
	if (alias != g_command_buffer_aliases.end()) {
		const auto alias_it = g_command_buffers.find(alias->second);
		if (alias_it != g_command_buffers.end()) {
			return alias_it;
		}
	}

	return it;
}

static bool WriteVisibleCommandBufferPointers(uint64_t command_buffer, uint64_t buffer,
                                              uint64_t size) {
	if (size > std::numeric_limits<uint32_t>::max() ||
	    !ValidateCommandBufferHeader(command_buffer)) {
		return false;
	}

	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_DATA_OFFSET, buffer);
	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_SIZE_OFFSET,
	                            static_cast<uint32_t>(size));
	return true;
}

static bool WriteCommandBufferPointers(uint64_t command_buffer, uint64_t buffer, uint64_t size,
                                       uint64_t write_offset = 0) {
	if (write_offset > std::numeric_limits<uint32_t>::max() ||
	    size > std::numeric_limits<uint32_t>::max() ||
	    !ValidateCommandBufferHeader(command_buffer)) {
		return false;
	}

	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_DATA_OFFSET, buffer);
	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_SIZE_OFFSET,
	                            static_cast<uint32_t>(size));
	WriteCommandBufferUnchecked(command_buffer + COMMAND_BUFFER_OFFSET_OFFSET,
	                            static_cast<uint32_t>(write_offset));

	std::scoped_lock lock(g_command_buffer_mutex);
	auto&            state = g_command_buffers[command_buffer];
	state.buffer           = buffer;
	state.size             = size;
	state.write_offset     = write_offset;
	state.header_validated = true;
	state.buffer_validated = false;
	state.read_file_commands.clear();
	state.kernel_event_commands.clear();
	state.write_address_commands.clear();
	state.amm_map_commands.clear();
	state.gather_scatter_valid       = false;
	state.gather_scatter_file_id     = 0;
	state.gather_scatter_destination = 0;
	state.gather_scatter_file_offset = 0;
	RegisterCommandBufferAliasLocked(command_buffer, buffer);
	return true;
}

static bool TryGetCommandBufferState(uint64_t command_buffer, CommandBufferState* out) {
	if (out == nullptr) {
		return false;
	}

	{
		std::scoped_lock lock(g_command_buffer_mutex);
		const auto       it = ResolveCommandBufferStateLocked(command_buffer);
		if (it != g_command_buffers.end()) {
			*out = it->second;
			return true;
		}
	}

	CommandBufferState state {};
	if (!LoadCommandBufferStateFromGuest(command_buffer, &state)) {
		return false;
	}

	std::scoped_lock lock(g_command_buffer_mutex);
	g_command_buffers[command_buffer] = state;
	*out                              = state;
	return true;
}

static bool InitializeBaseCommandBuffer(uint64_t command_buffer) {
	if (!AprShared::IsValidGuestRange(command_buffer, COMMAND_BUFFER_SIZE, true)) {
		return false;
	}

	std::memset(reinterpret_cast<void*>(command_buffer), 0, COMMAND_BUFFER_SIZE);

	std::scoped_lock lock(g_command_buffer_mutex);
	EraseCommandBufferStateLocked(command_buffer);
	return true;
}

static bool WriteGuestZero64Validated(uint64_t addr) {
	if (!AprShared::IsValidGuestRange(addr, sizeof(uint64_t), true)) {
		return false;
	}
	WriteCommandBufferUnchecked(addr, uint64_t {0});
	return true;
}

static bool InitializeAprReservedState(uint64_t command_buffer, uint64_t reserved_state0,
                                       uint64_t reserved_state1) {
	if (reserved_state0 == 0) {
		reserved_state0 = command_buffer + APR_COMMAND_BUFFER_MAP_OFFSET;
	}
	if (reserved_state1 == 0) {
		reserved_state1 = command_buffer + APR_COMMAND_BUFFER_SG_OFFSET;
	}

	if (reserved_state0 == reserved_state1) {
		return WriteGuestZero64Validated(reserved_state0);
	}

	const auto word_size = static_cast<uint64_t>(sizeof(uint64_t));
	const auto span_size = word_size * 2u;
	const bool adjacent  = (reserved_state0 <= std::numeric_limits<uint64_t>::max() - word_size &&
	                        reserved_state0 + word_size == reserved_state1) ||
	                       (reserved_state1 <= std::numeric_limits<uint64_t>::max() - word_size &&
	                        reserved_state1 + word_size == reserved_state0);
	if (adjacent) {
		const auto first = std::min(reserved_state0, reserved_state1);
		if (first > std::numeric_limits<uint64_t>::max() - span_size ||
		    !AprShared::IsValidGuestRange(first, span_size, true)) {
			return false;
		}
		WriteCommandBufferUnchecked(reserved_state0, uint64_t {0});
		WriteCommandBufferUnchecked(reserved_state1, uint64_t {0});
		return true;
	}

	return WriteGuestZero64Validated(reserved_state0) && WriteGuestZero64Validated(reserved_state1);
}

static bool AppendReadFileRecord(uint64_t command_buffer, uint8_t opcode, uint32_t file_id,
                                 uint64_t destination, uint64_t size, uint64_t file_offset,
                                 uint64_t record_size) {
	std::scoped_lock      lock(g_command_buffer_mutex);
	CommandBufferIterator it;
	if (!GetOrCreateCommandBufferStateLocked(command_buffer, &it)) {
		return false;
	}

	auto& state = it->second;
	if (!EnsureCommandBufferRecordSpace(command_buffer, &state, record_size)) {
		return false;
	}

	const auto record_offset = state.write_offset;
	std::memset(reinterpret_cast<void*>(state.buffer + record_offset), 0,
	            static_cast<size_t>(record_size));
	std::memcpy(reinterpret_cast<void*>(state.buffer + record_offset), &opcode, sizeof(opcode));
	state.read_file_commands.push_back({record_offset, file_id, destination, size, file_offset});
	if (!CommitCommandBufferRecord(command_buffer, &state, record_size)) {
		return false;
	}
	state.gather_scatter_valid   = true;
	state.gather_scatter_file_id = file_id;
	if (!AddU64(destination, size, &state.gather_scatter_destination) ||
	    !AddU64(file_offset, size, &state.gather_scatter_file_offset)) {
		state.gather_scatter_valid = false;
		return false;
	}
	UpdateCommandBufferTypeFlagsUnchecked(command_buffer, APR_TYPE_GATHER_SCATTER_VALID, 0);
	return true;
}

static bool AppendKernelEventRecord(uint64_t command_buffer, uint64_t eq, int32_t id,
                                    uint64_t data) {
	std::array<uint8_t, KERNEL_EVENT_RECORD_SIZE> record {};
	const uint32_t                                type = 2;
	std::memcpy(&record[0x00], &type, sizeof(type));
	std::memcpy(&record[0x08], &eq, sizeof(eq));
	std::memcpy(&record[0x10], &id, sizeof(id));
	std::memcpy(&record[0x18], &data, sizeof(data));

	std::scoped_lock      lock(g_command_buffer_mutex);
	CommandBufferIterator it;
	if (!GetOrCreateCommandBufferStateLocked(command_buffer, &it)) {
		return false;
	}

	auto& state = it->second;
	if (!EnsureCommandBufferRecordSpace(command_buffer, &state, KERNEL_EVENT_RECORD_SIZE)) {
		return false;
	}

	const auto record_offset = state.write_offset;
	std::memcpy(reinterpret_cast<void*>(state.buffer + record_offset), record.data(),
	            record.size());
	state.kernel_event_commands.push_back({record_offset, eq, id, data});
	return CommitCommandBufferRecord(command_buffer, &state, KERNEL_EVENT_RECORD_SIZE);
}

static bool AppendWriteAddressRecord(uint64_t command_buffer, uint64_t address, uint64_t value,
                                     uint64_t record_size = 0x20) {
	std::scoped_lock      lock(g_command_buffer_mutex);
	CommandBufferIterator it;
	if (!GetOrCreateCommandBufferStateLocked(command_buffer, &it)) {
		return false;
	}

	auto& state = it->second;
	if (!EnsureCommandBufferRecordSpace(command_buffer, &state, record_size)) {
		return false;
	}

	const auto record_offset = state.write_offset;
	std::memset(reinterpret_cast<void*>(state.buffer + record_offset), 0,
	            static_cast<size_t>(record_size));
	state.write_address_commands.push_back({record_offset, address, value});
	return CommitCommandBufferRecord(command_buffer, &state, record_size);
}

static bool ValidateAmmMapArgs(uint64_t va, uint64_t size) {
	return va != 0 && size != 0 && (va & (AMM_PAGE_SIZE - 1u)) == 0 &&
	       (size & (AMM_PAGE_SIZE - 1u)) == 0 && va + size >= va;
}

static int KYTY_SYSV_ABI AmmCommandBufferConstructor(void* command_buffer) {
	PRINT_NAME();

	(void)command_buffer;
	return OK;
}

static int KYTY_SYSV_ABI AmmCommandBufferDestructor(void* command_buffer) {
	PRINT_NAME();

	(void)command_buffer;
	return OK;
}

static int NormalizeAmmProtection(int prot) {
	constexpr int cpu_gpu_bits =
	    PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC | PROT_GPU_READ | PROT_GPU_WRITE;

	int normalized = prot & cpu_gpu_bits;

	if ((prot & PROT_AMPR_READ) != 0) {
		normalized |= PROT_CPU_READ;
	}
	if ((prot & PROT_AMPR_WRITE) != 0) {
		normalized |= PROT_CPU_READ | PROT_CPU_WRITE;
	}
	if ((prot & PROT_ACP_READ) != 0) {
		normalized |= PROT_CPU_READ;
	}
	if ((prot & PROT_ACP_WRITE) != 0) {
		normalized |= PROT_CPU_READ | PROT_CPU_WRITE;
	}

	return normalized;
}

static bool AllocateAmmAutoDirectMemory(uint64_t size, int memory_type, uint64_t* dmem_offset) {
	if (dmem_offset == nullptr || size == 0) {
		return false;
	}

	std::scoped_lock lock(g_amm_auto_pool_mutex);

	for (auto& range: g_amm_auto_pool) {
		const auto aligned_used = (range.used + (AMM_PAGE_SIZE - 1u)) & ~(AMM_PAGE_SIZE - 1u);
		if (aligned_used <= range.size && size <= range.size - aligned_used) {
			*dmem_offset = range.start + aligned_used;
			range.used   = aligned_used + size;
			return true;
		}
	}

	int64_t allocated = 0;
	if (LibKernel::Memory::KernelAllocateDirectMemory(
	        0, LibKernel::Memory::KernelGetDirectMemorySize(), size, AMM_PAGE_SIZE, memory_type,
	        &allocated) != OK) {
		return false;
	}

	*dmem_offset = static_cast<uint64_t>(allocated);
	return true;
}

static int ExecuteAmmMapCommand(const CommandBufferState::AmmMapCommand& command) {
	if (!ValidateAmmMapArgs(command.va, command.size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	uint64_t dmem_offset = command.dmem_offset;
	if (command.kind == AmmCommandKind::MapAuto &&
	    !AllocateAmmAutoDirectMemory(command.size, command.type, &dmem_offset)) {
		return LibKernel::KERNEL_ERROR_EAGAIN;
	}

	void* addr = reinterpret_cast<void*>(command.va);
	return LibKernel::Memory::KernelMapDirectMemory2(
	    &addr, command.size, command.type, NormalizeAmmProtection(command.prot), AMM_MAP_FIXED,
	    static_cast<int64_t>(dmem_offset), AMM_PAGE_SIZE);
}

static bool AppendAmmMapRecord(uint64_t                                 command_buffer,
                               const CommandBufferState::AmmMapCommand& cmd, uint64_t record_size) {
	std::scoped_lock      lock(g_command_buffer_mutex);
	CommandBufferIterator it;
	if (!GetOrCreateCommandBufferStateLocked(command_buffer, &it)) {
		return false;
	}

	auto& state = it->second;
	if (!EnsureCommandBufferRecordSpace(command_buffer, &state, record_size)) {
		return false;
	}

	auto record          = cmd;
	record.record_offset = state.write_offset;
	auto* record_addr    = reinterpret_cast<void*>(state.buffer + state.write_offset);
	std::memset(record_addr, 0, static_cast<size_t>(record_size));
	state.amm_map_commands.push_back(record);
	return CommitCommandBufferRecord(command_buffer, &state, record_size);
}

static int ReadHostFileToGuest(const std::string& host_path, uint64_t file_offset,
                               uint64_t destination, uint64_t size, uint64_t* bytes_read);

// Demon's Souls loads a map: its .arealoadlist first (/map/m02_00_00_00/m02_00_00_00.arealoadlist). The map is the
// scene the pipeline warmup makes the recorded pipelines of (local/scene-tags.h).

static void NoteSceneRead(const std::string& path) {
	constexpr std::string_view Suffix = ".arealoadlist";
	constexpr size_t           Name   = 12; // m02_00_00_00
	if (path.size() < Suffix.size() + Name || !path.ends_with(Suffix)) return;
	const auto name = std::string_view(path).substr(path.size() - Suffix.size() - Name, Name);
	if (name[0] != 'm') return;
	uint32_t id = 0;
	for (const char c: name.substr(1)) {
		if (c >= '0' && c <= '9') id = id << 4u | static_cast<uint32_t>(c - '0');
		else if (c != '_') return;
	}
	// (ds-pc-port44) No world before the start-up's shaders and pipelines are all made (local/shader-gate.h).
	ShaderGate::WaitBeforeWorld(name);
	SceneTags::Enter(id != 0 ? id : 0x80000000u);
	VetoCarga::AlCargar(id); // (veto-carga2) every map load (the same map too: a reload reads its list again)
	// (12-08 cull6) Cada carga de mapa (viajes por el Nexo, mundos 1-5, recarga de muerte): el cull nativo olvida el mundo
	// anterior (antes solo el comando de carga y el Boss Rush: m02 -> m01 -> m06 seguia con lo aprendido en m02).
	::CullNativoReiniciarMundo("carga de mapa (.arealoadlist)");
	SubidaCarga::OnSceneRead(id); // (subida-carga, KYTY_SUBIDA_CARGA: la carga del mapa empieza)
	// A map's load list: the world (the world gate: frame generation and frames above 60 from here).
	VideoOut::NoteWorldFile(path.c_str());
}

// The notes a read's file gives (on the thread that submits it): a map's load list (the shader gate's wait and the
// world gate) and the in-engine cinematics.
static void NoteReadPath(const std::string& host_path) {
	NoteSceneRead(host_path);
	// The game's in-engine cinematics (cinematics/scnNNNNNN_<name>/...): shown as a movie while read.
	if (host_path.find("cinematics") != std::string::npos) {
		static thread_local std::string last;
		const auto slash = host_path.find("scn");
		const auto scene = slash != std::string::npos ? host_path.substr(slash, host_path.find_first_of("/\\", slash) - slash) : host_path;
		VideoOut::NoteCinematic(scene != last ? scene.c_str() : nullptr);
		last = scene;
	}
}

// A command buffer's commands, in record order, from its snapshot (TryGetCommandBufferState: a copy taken at submit).
// `notes`: NoteReadPath for each read here (false: the submitting thread made them, AmprAsync).
static int ExecuteAprState(const CommandBufferState& state, int32_t* execution_result, uint32_t* error_offset,
                           bool notes);

static int ExecuteAprCommandBuffer(uint64_t command_buffer, int32_t* execution_result,
                                   uint32_t* error_offset) {
	if (execution_result == nullptr || error_offset == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	*execution_result = OK;
	*error_offset     = 0;

	CommandBufferState state {};
	if (!TryGetCommandBufferState(command_buffer, &state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	return ExecuteAprState(state, execution_result, error_offset, true);
}

static int ExecuteAprState(const CommandBufferState& state, int32_t* execution_result, uint32_t* error_offset,
                           bool notes) {
	*execution_result = OK;
	*error_offset     = 0;
	// The submitting guest thread does the reads (the console's submit returns at once): a slow one stalls that thread.
	SlowLog::Scope slow([&](double ms) {
		uint64_t bytes = 0;
		for (const auto& read: state.read_file_commands) bytes += read.size;
		std::printf("SLOW AprExecute %.1f ms reads=%zu bytes=%llu tid=%u\n", ms, state.read_file_commands.size(),
		            static_cast<unsigned long long>(bytes), LocalPlatform::ThreadId());
	}, SlowLog::HitchThreshold());

	enum class CommandKind {
		ReadFile,
		KernelEvent,
		WriteAddress,
		AmmMap,
	};

	struct OrderedCommand {
		uint64_t    record_offset = 0;
		CommandKind kind          = CommandKind::ReadFile;
		size_t      index         = 0;
	};

	std::vector<OrderedCommand> ordered;
	ordered.reserve(state.read_file_commands.size() + state.kernel_event_commands.size() +
	                state.write_address_commands.size() + state.amm_map_commands.size());
	for (size_t i = 0; i < state.read_file_commands.size(); i++) {
		if (state.read_file_commands[i].record_offset < state.write_offset) {
			ordered.push_back(
			    {state.read_file_commands[i].record_offset, CommandKind::ReadFile, i});
		}
	}
	for (size_t i = 0; i < state.kernel_event_commands.size(); i++) {
		if (state.kernel_event_commands[i].record_offset < state.write_offset) {
			ordered.push_back(
			    {state.kernel_event_commands[i].record_offset, CommandKind::KernelEvent, i});
		}
	}
	for (size_t i = 0; i < state.write_address_commands.size(); i++) {
		if (state.write_address_commands[i].record_offset < state.write_offset) {
			ordered.push_back(
			    {state.write_address_commands[i].record_offset, CommandKind::WriteAddress, i});
		}
	}
	for (size_t i = 0; i < state.amm_map_commands.size(); i++) {
		if (state.amm_map_commands[i].record_offset < state.write_offset) {
			ordered.push_back({state.amm_map_commands[i].record_offset, CommandKind::AmmMap, i});
		}
	}

	std::sort(ordered.begin(), ordered.end(), [](const OrderedCommand& a, const OrderedCommand& b) {
		return a.record_offset < b.record_offset;
	});

	for (const auto& entry: ordered) {
		switch (entry.kind) {
			case CommandKind::ReadFile: {
				const auto& command = state.read_file_commands[entry.index];
				std::string host_path;
				if (!AprShared::TryGetHostPath(command.file_id, &host_path)) {
					LOGF("\tAPR submit failed for unknown file id: 0x%08" PRIx32 "\n",
					     command.file_id);
					*execution_result = LibKernel::KERNEL_ERROR_ENOENT;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}

				if (notes) NoteReadPath(host_path);
				uint64_t bytes_read = 0;
				auto result = ReadHostFileToGuest(host_path, command.file_offset,
				                                  command.destination, command.size, &bytes_read);
				if (result != OK) {
					LOGF("\tAPR submit read failed: id=0x%08" PRIx32 ", result=0x%08" PRIx32
					     ", path=%s\n",
					     command.file_id, static_cast<uint32_t>(result), host_path.c_str());
					*execution_result = result;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
			case CommandKind::KernelEvent: {
				// (ampr-async) The reads before it all in memory first, as the console's completion: the copies may be
				// non-temporal stores (weakly ordered) and the waiting thread is another one.
				std::atomic_thread_fence(std::memory_order_seq_cst);
				const auto& command = state.kernel_event_commands[entry.index];
				const auto  eq      = static_cast<LibKernel::EventQueue::KernelEqueue>(command.eq);
				auto        result  = LibKernel::EventQueue::KernelTriggerUserEvent(
				    eq, command.id, reinterpret_cast<void*>(command.data));
				if (result != OK) {
					LOGF("\tAPR submit event failed: eq=0x%016" PRIx64 ", id=%" PRId32
					     ", result=0x%08" PRIx32 "\n",
					     command.eq, command.id, static_cast<uint32_t>(result));
					*execution_result = result;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
			case CommandKind::WriteAddress: {
				// (ampr-async) As above: the completion word (bpe::File::ReadAsync's mDoneWatcher) after the data.
				std::atomic_thread_fence(std::memory_order_seq_cst);
				const auto& command = state.write_address_commands[entry.index];
				if (!AprShared::WriteGuest(command.address, command.value)) {
					LOGF("\tAMPR submit write-address failed: address=0x%016" PRIx64
					     " value=0x%016" PRIx64 "\n",
					     command.address, command.value);
					*execution_result = LibKernel::KERNEL_ERROR_EFAULT;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
			case CommandKind::AmmMap: {
				const auto& command = state.amm_map_commands[entry.index];
				int         result  = OK;
				if (command.kind == AmmCommandKind::Unmap) {
					result = LibKernel::Memory::KernelMunmap(command.va, command.size);
				} else {
					result = ExecuteAmmMapCommand(command);
				}

				if (result != OK) {
					LOGF("\tAMM submit command failed: kind=%u va=0x%016" PRIx64
					     " dmem=0x%016" PRIx64 " size=0x%016" PRIx64 " type=%" PRId32
					     " prot=0x%08" PRIx32 " result=0x%08" PRIx32 "\n",
					     static_cast<uint32_t>(command.kind), command.va, command.dmem_offset,
					     command.size, command.type, static_cast<uint32_t>(command.prot),
					     static_cast<uint32_t>(result));
					*execution_result = result;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
		}
	}

	return OK;
}

// (ampr-async, KYTY_AMPR_ASYNC=1) sce::Ampr::Apr::submitCommandBuffer as the console's: it returns at once and the
// command buffer runs elsewhere (on the console the I/O hardware and its kernel queue; here a pool of the emulator's
// I/O threads). The game's only submit (Ghidra, eboot: the one call to 0x1d35680, the eE4Szl8sil8 wrapper, is at
// 0x830a3e in bpe::File::ReadAsync 0x8308a0; the wrappers of qvMUCyyaCSI/ASoW5WE-UPo/rqwFKI4PAiM, 0x1d356b0/0x1d356e0/
// 0x1d35710, are never called) builds readFile + writeAddressOnCompletion(&mDoneWatcher, 1) on one of 8 slots of the
// file (+0x70 + slot*0xc0; mDoneWatcher at +0xa8, set to 0 before the submit) and the game reads the data only after
// WaitAsync 0x830b50 (vtable +0xb0: sceKernelUsleep(1) until mDoneWatcher == 1; also before a slot is used again) or
// IsAsyncDone 0x830b20 (vtable +0xa8: mDoneWatcher == 1). Each command buffer runs whole on one I/O thread, its
// commands in record order (ExecuteAprState, the same code as the synchronous path: PrepareHostOverwrite before each
// copy, FinishHostOverwrite after it, then a full fence and the completion writes). Two lanes: pieces of up to 64 KiB
// (the audio streams, read by Scream 0x8c7700 in 16 KiB pieces) have a thread of their own, never behind the hundreds of
// MB of a load; the rest two threads. Synchronous as before: a buffer with no completion after its last read (nobody
// could wait for it), a map's load list (the shader gate's wait, NoteSceneRead), AMM map commands, unknown file ids.
namespace AmprAsync {

using Clock = std::chrono::steady_clock;

enum SyncReason : int { SyncMap, SyncNoCompletion, SyncAmm, SyncNoRead, SyncUnknownId, SyncReasonCount };

struct Job {
	CommandBufferState state;
	uint64_t           bytes = 0;
	Clock::time_point  queued;
};

struct Lane {
	std::deque<Job>         jobs;
	std::condition_variable cv;
	uint32_t                max_depth = 0; // (this window)
};

struct Stats {
	std::atomic<uint64_t> buffers {0}, bytes {0}, exec_us {0}, latency_us {0}, latency_max_us {0}, errors {0};
	std::atomic<uint64_t> sync[SyncReasonCount] {};
	std::atomic<uint64_t> total_exec_us {0}, total_buffers {0};
};

static bool Enabled() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_AMPR_ASYNC");
		const bool  on = v == nullptr || v[0] != '0'; // encendido por defecto (probado 03/12: sin las esperas de 30 s, 0 errores); =0 como antes
		std::printf("[ampr-async] KYTY_AMPR_ASYNC=%d: lecturas del juego (submitCommandBuffer) %s\n", on ? 1 : 0,
		            on ? "aparte, en 3 hilos de E/S (1 para piezas <= 64 KiB, 2 para el resto); el juego espera su palabra de fin como en la consola"
		               : "como antes (enteras en el hilo del juego que las pide)");
		std::fflush(stdout);
		return on;
	}();
	return on;
}

class Pool {
public:
	static Pool& Get() {
		static Pool* pool = new Pool(); // (never destroyed: its threads may still run at exit)
		return *pool;
	}

	void Push(Job&& job, bool small) {
		{
			std::lock_guard lock(m_mutex);
			auto&           lane = small ? m_small : m_big;
			lane.jobs.push_back(std::move(job));
			lane.max_depth = std::max<uint32_t>(lane.max_depth, static_cast<uint32_t>(lane.jobs.size()));
		}
		(small ? m_small : m_big).cv.notify_one();
	}

	void NoteSync(SyncReason reason) { m_stats.sync[reason].fetch_add(1, std::memory_order_relaxed); }

private:
	Pool(): m_window_start(Clock::now()) {
		Start(true, "Kyty.AmprAsync.P");
		Start(false, "Kyty.AmprAsync.G1");
		Start(false, "Kyty.AmprAsync.G2");
	}

	void Start(bool small, const char* name) {
		std::thread([this, small, name] {
			LocalPlatform::SetThreadName(name);
			Run(small ? m_small : m_big);
		}).detach();
	}

	void Run(Lane& lane) {
		for (;;) {
			Job job;
			{
				std::unique_lock lock(m_mutex);
				while (lane.jobs.empty()) {
					if (lane.cv.wait_for(lock, std::chrono::seconds(1)) == std::cv_status::timeout) PrintLocked();
				}
				job = std::move(lane.jobs.front());
				lane.jobs.pop_front();
			}
			const auto start            = Clock::now();
			int32_t    execution_result = OK;
			uint32_t   error_offset     = 0;
			(void)ExecuteAprState(job.state, &execution_result, &error_offset, false);
			const auto end     = Clock::now();
			const auto exec    = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
			const auto latency = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(end - job.queued).count());
			m_stats.buffers.fetch_add(1, std::memory_order_relaxed);
			m_stats.total_buffers.fetch_add(1, std::memory_order_relaxed);
			m_stats.bytes.fetch_add(job.bytes, std::memory_order_relaxed);
			m_stats.exec_us.fetch_add(exec, std::memory_order_relaxed);
			m_stats.total_exec_us.fetch_add(exec, std::memory_order_relaxed);
			m_stats.latency_us.fetch_add(latency, std::memory_order_relaxed);
			for (auto seen = m_stats.latency_max_us.load(std::memory_order_relaxed);
			     latency > seen && !m_stats.latency_max_us.compare_exchange_weak(seen, latency, std::memory_order_relaxed);) {
			}
			if (execution_result != OK) m_stats.errors.fetch_add(1, std::memory_order_relaxed);
			std::unique_lock lock(m_mutex);
			PrintLocked();
		}
	}

	// [ampr-async] each 5 s with something in it.
	void PrintLocked() {
		const auto now = Clock::now();
		const auto secs = std::chrono::duration<double>(now - m_window_start).count();
		if (secs < 5.0) return;
		uint64_t sync[SyncReasonCount];
		uint64_t sync_all = 0;
		for (int i = 0; i < SyncReasonCount; i++) sync_all += (sync[i] = m_stats.sync[i].exchange(0, std::memory_order_relaxed));
		const auto buffers = m_stats.buffers.exchange(0, std::memory_order_relaxed);
		const auto bytes   = m_stats.bytes.exchange(0, std::memory_order_relaxed);
		const auto exec    = m_stats.exec_us.exchange(0, std::memory_order_relaxed);
		const auto lat     = m_stats.latency_us.exchange(0, std::memory_order_relaxed);
		const auto lat_max = m_stats.latency_max_us.exchange(0, std::memory_order_relaxed);
		const auto errors  = m_stats.errors.exchange(0, std::memory_order_relaxed);
		const auto depth_s = m_small.max_depth, depth_b = m_big.max_depth;
		m_small.max_depth  = static_cast<uint32_t>(m_small.jobs.size());
		m_big.max_depth    = static_cast<uint32_t>(m_big.jobs.size());
		m_window_start     = now;
		if (buffers == 0 && sync_all == 0 && depth_s == 0 && depth_b == 0) return; // (nothing read: no line)
		std::printf("[ampr-async] %.1f s: %.0f comandos/s, %.1f MB/s, cola max %u (piezas %u / grandes %u), latencia media %.2f ms max %.1f ms, "
		            "ms que el hilo del juego ya no espera %.0f (total %.0f ms en %llu), sincronos %llu (mapa %llu, sin-aviso %llu, amm %llu, "
		            "sin-lectura %llu, id-desconocido %llu), errores %llu\n",
		            secs, static_cast<double>(buffers) / secs, static_cast<double>(bytes) / (1024.0 * 1024.0) / secs,
		            std::max(depth_s, depth_b), depth_s, depth_b, buffers != 0 ? static_cast<double>(lat) / 1000.0 / static_cast<double>(buffers) : 0.0,
		            static_cast<double>(lat_max) / 1000.0, static_cast<double>(exec) / 1000.0,
		            static_cast<double>(m_stats.total_exec_us.load(std::memory_order_relaxed)) / 1000.0,
		            static_cast<unsigned long long>(m_stats.total_buffers.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(sync_all), static_cast<unsigned long long>(sync[SyncMap]),
		            static_cast<unsigned long long>(sync[SyncNoCompletion]), static_cast<unsigned long long>(sync[SyncAmm]),
		            static_cast<unsigned long long>(sync[SyncNoRead]), static_cast<unsigned long long>(sync[SyncUnknownId]),
		            static_cast<unsigned long long>(errors));
		std::fflush(stdout);
	}

	std::mutex        m_mutex;
	Lane              m_small, m_big;
	Stats             m_stats;
	Clock::time_point m_window_start;
};

} // namespace AmprAsync

// The plain submit (eE4Szl8sil8) of a command buffer queued to the I/O threads: true (`*result` its return). False: run
// it on this thread as before (KYTY_AMPR_ASYNC off, or one of the cases above).
static bool TrySubmitAprAsync(uint64_t command_buffer, int* result) {
	if (!AmprAsync::Enabled()) return false;
	AmprAsync::Job job;
	if (!TryGetCommandBufferState(command_buffer, &job.state)) return false; // (the synchronous path's EFAULT)
	auto&       pool  = AmprAsync::Pool::Get();
	const auto& state = job.state;
	if (!state.amm_map_commands.empty()) {
		pool.NoteSync(AmprAsync::SyncAmm);
		return false;
	}
	bool     has_read  = false;
	uint64_t last_read = 0;
	for (const auto& read: state.read_file_commands) {
		if (read.record_offset >= state.write_offset) continue;
		has_read  = true;
		last_read = std::max(last_read, read.record_offset);
	}
	if (!has_read) {
		pool.NoteSync(AmprAsync::SyncNoRead);
		return false;
	}
	bool completion = false;
	for (const auto& write: state.write_address_commands)
		completion = completion || (write.record_offset > last_read && write.record_offset < state.write_offset);
	for (const auto& event: state.kernel_event_commands)
		completion = completion || (event.record_offset > last_read && event.record_offset < state.write_offset);
	if (!completion) {
		pool.NoteSync(AmprAsync::SyncNoCompletion);
		return false;
	}
	std::vector<std::string> paths;
	for (const auto& read: state.read_file_commands) {
		if (read.record_offset >= state.write_offset) continue;
		std::string host_path;
		if (!AprShared::TryGetHostPath(read.file_id, &host_path)) {
			pool.NoteSync(AmprAsync::SyncUnknownId);
			return false;
		}
		if (host_path.ends_with(".arealoadlist")) {
			pool.NoteSync(AmprAsync::SyncMap);
			return false;
		}
		job.bytes += read.size;
		paths.push_back(std::move(host_path));
	}
	// The notes on this thread, as the synchronous path makes them (the cinematics' is per thread).
	for (const auto& path: paths) NoteReadPath(path);
	job.queued       = AmprAsync::Clock::now();
	const bool small = job.bytes <= APR_STREAM_PIECE_SIZE;
	pool.Push(std::move(job), small);
	*result = OK;
	return true;
}

static bool AdvanceCommandBuffer(uint64_t command_buffer, uint64_t record_size) {
	std::scoped_lock      lock(g_command_buffer_mutex);
	CommandBufferIterator it;
	if (!GetOrCreateCommandBufferStateLocked(command_buffer, &it)) {
		return false;
	}

	auto& state = it->second;
	if (!EnsureCommandBufferRecordSpace(command_buffer, &state, record_size)) {
		return false;
	}

	std::memset(reinterpret_cast<void*>(state.buffer + state.write_offset), 0,
	            static_cast<size_t>(record_size));
	return CommitCommandBufferRecord(command_buffer, &state, record_size);
}

// KYTY_APR_LOG: each read's guest range and file (texture uploads matched with the reads that wrote them).
static void LogAprRead(const std::string& host_path, uint64_t destination, uint64_t bytes, uint64_t file_offset) {
	static const bool log_reads = std::getenv("KYTY_APR_LOG") != nullptr;
	if (log_reads) {
		const auto slash = host_path.find_last_of("/\\");
		std::printf("[tsc %llu] APRREAD addr=0x%llx size=0x%llx offset=0x%llx file=%s\n",
		            static_cast<unsigned long long>(__rdtsc()), static_cast<unsigned long long>(destination),
		            static_cast<unsigned long long>(bytes), static_cast<unsigned long long>(file_offset),
		            host_path.c_str() + (slash == std::string::npos ? 0 : slash + 1));
	}
}

// A PC's recording of the game's file opens (LocalPlatform::FollowKeptFiles) starts, on its first launch, as the
// release's (tools/local/static-precompile/files-<title>_<version>.files: a tour of every world's opens): its first loads
// are followed too (1-1 on a 16 GB laptop: 110 s of loading fog unfollowed, ~20 s followed).
static void SeedFileRecording(const std::string& recording, const std::string& released) {
	std::error_code error;
	if (std::filesystem::exists(recording, error) || !std::filesystem::exists(released, error)) return;
	std::filesystem::create_directories(std::filesystem::path(recording).parent_path(), error);
	std::filesystem::copy_file(released, recording, error);
}

// A file of a game packed into a ZArchive ("game.zar!/dir/file"), kept open like LocalPlatform::OpenKeptReadFile's:
// positional reads from any thread. Null: it is not in the archive.
static const Common::ArchiveFile* KeptArchiveFile(const std::string& host_path) {
	static std::mutex                                                            mutex;
	static std::unordered_map<std::string, std::unique_ptr<Common::ArchiveFile>> files;
	std::lock_guard                                                              lock(mutex);
	auto&                                                                        file = files[host_path];
	if (file == nullptr) {
		file = Common::OpenArchiveFile(Common::PathFromUtf8(host_path)); // (kept as UTF-8)
	}
	return file.get();
}


// (apr-cache, KYTY_APR_CACHE=0: como antes) Lecturas grandes repetidas de los ficheros del juego (solo lectura) servidas
// desde RAM. Log 20261204-100835-859: sky_boletarian_01_col.chunk0.ctxc (64 MiB, desplazamiento 0) leido 16 veces en la
// partida, cada una ~34-41 ms (read 16-20 + copy 16) con el juego esperando (SLOW Frame idle 45-54 ms). Clave: ruta +
// tamano del fichero + desplazamiento + bytes. Solo entra a la SEGUNDA lectura de la misma clave (los bancos que se leen
// una vez no ocupan RAM); LRU con tope min(512 MiB, RAM libre / 8); se vacia si la RAM libre baja de 2 GiB.
namespace AprCache {
struct Entry {
	std::shared_ptr<std::vector<uint8_t>> data;
	uint64_t                              last = 0;
};
struct State {
	std::mutex                                mutex;
	std::unordered_map<std::string, Entry>    entries;
	std::unordered_map<std::string, uint32_t> seen;
	uint64_t                                  bytes = 0, tick = 0;
	uint64_t hits = 0, misses = 0, hit_bytes = 0, inserted = 0, evicted = 0;
	double   saved_ms = 0;
	std::chrono::steady_clock::time_point window = std::chrono::steady_clock::now();
};
constexpr uint64_t MinBytes = uint64_t {1} << 20u;
static bool Enabled() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_APR_CACHE");
		const bool  r = v != nullptr && v[0] == '1'; // (mem28) como el 28/11 (99125876c): APAGADO por defecto, =1 lo enciende
		std::printf("[apr-cache] KYTY_APR_CACHE=%d: lecturas grandes repetidas del juego %s\n", r ? 1 : 0,
		            r ? "desde RAM (tope 512 MiB o RAM libre/8)" : "del disco como antes");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
static State& Get() {
	static auto* s = new State; // (nunca destruido: lecturas durante la salida)
	return *s;
}
static std::string Key(const std::string& path, uint64_t file_size, uint64_t offset, uint64_t bytes) {
	return path + '|' + std::to_string(file_size) + '|' + std::to_string(offset) + '|' + std::to_string(bytes);
}
static uint64_t Budget() {
	const uint64_t free_ram = LocalPlatform::AvailablePhysicalBytes();
	if (free_ram != 0 && free_ram < (uint64_t {2} << 30u)) return 0;
	const uint64_t cap = uint64_t {512} << 20u;
	return free_ram == 0 ? cap : std::min(cap, free_ram / 8);
}
// (apr-grandes, KYTY_APR_GRANDES=0: como antes) Log 20261207-101554-624: la cache rotaba (metidas 3186, echadas 2982)
// con lecturas de 1-8 MiB y echaba la de 64 MiB del cielo (sky_boletarian_01_col.chunk0.ctxc), que se volvia a leer
// del disco 6 veces (30-36 ms cada una) justo antes de fotogramas lentos con el render ocioso (SLOW Frame 37.0/45.4/61.6/
// 74.0 ms idle 21-56). Las lecturas de 16 MiB o mas solo se echan si ya no queda ninguna pequena que echar.
static bool KeepLarge() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_APR_GRANDES");
		const bool  r = v == nullptr || v[0] != '0';
		std::printf("[apr-cache] KYTY_APR_GRANDES=%d: lecturas de 16 MiB o mas %s\n", r ? 1 : 0,
		            r ? "se quedan en la cache mientras haya pequenas que echar" : "echadas por antiguedad como antes");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
static void EvictLocked(State& s, uint64_t budget) {
	constexpr uint64_t LargeBytes = uint64_t {16} << 20u;
	const bool         keep_large = KeepLarge();
	while (s.bytes > budget && !s.entries.empty()) {
		auto oldest = s.entries.end();
		for (auto it = s.entries.begin(); it != s.entries.end(); ++it) {
			if (keep_large && it->second.data->size() >= LargeBytes) continue;
			if (oldest == s.entries.end() || it->second.last < oldest->second.last) oldest = it;
		}
		if (oldest == s.entries.end()) {
			oldest = s.entries.begin();
			for (auto it = s.entries.begin(); it != s.entries.end(); ++it)
				if (it->second.last < oldest->second.last) oldest = it;
		}
		s.bytes -= oldest->second.data->size();
		s.entries.erase(oldest);
		s.evicted++;
	}
}
static void ReportLocked(State& s) {
	const auto now = std::chrono::steady_clock::now();
	if (now - s.window < std::chrono::seconds(5)) return;
	s.window = now;
	if (s.hits == 0 && s.misses == 0) return;
	std::printf("[apr-cache] aciertos %llu fallos %llu (%.0f MiB servidos de RAM, ~%.0f ms de disco ahorrados) en cache %.0f MiB "
	            "en %zu lecturas, metidas %llu echadas %llu\n",
	            static_cast<unsigned long long>(s.hits), static_cast<unsigned long long>(s.misses),
	            static_cast<double>(s.hit_bytes) / 1048576.0, s.saved_ms, static_cast<double>(s.bytes) / 1048576.0,
	            s.entries.size(), static_cast<unsigned long long>(s.inserted), static_cast<unsigned long long>(s.evicted));
	std::fflush(stdout);
}
// Copia la lectura en cache a `destination` (ya preparada). Verdadero: servida.
static bool Lookup(const std::string& key, uint64_t destination, uint64_t bytes) {
	auto&                                 s = Get();
	std::shared_ptr<std::vector<uint8_t>> data;
	{
		std::lock_guard lock(s.mutex);
		auto            it = s.entries.find(key);
		if (it == s.entries.end() || it->second.data->size() != bytes) {
			s.misses++;
			ReportLocked(s);
			return false;
		}
		it->second.last = ++s.tick;
		data            = it->second.data;
	}
	std::memcpy(reinterpret_cast<void*>(destination), data->data(), static_cast<size_t>(bytes));
	std::lock_guard lock(s.mutex);
	s.hits++;
	s.hit_bytes += bytes;
	s.saved_ms += static_cast<double>(bytes) / (3.5e9 / 1000.0); // (el disco a ~3,5 GB/s: lo que ya no se lee)
	ReportLocked(s);
	return true;
}
// Tras una lectura completa del disco: a la segunda vez de la misma clave se guarda (copia de los bytes del juego).
static void Note(const std::string& key, uint64_t source, uint64_t bytes) {
	auto& s = Get();
	{
		std::lock_guard lock(s.mutex);
		if (++s.seen[key] < 2 || s.entries.count(key) != 0) return;
	}
	const uint64_t budget = Budget();
	if (bytes > budget) return;
	auto data = std::make_shared<std::vector<uint8_t>>(static_cast<size_t>(bytes));
	std::memcpy(data->data(), reinterpret_cast<const void*>(source), static_cast<size_t>(bytes));
	std::lock_guard lock(s.mutex);
	if (s.entries.count(key) != 0) return;
	s.bytes += bytes;
	s.entries[key] = Entry {std::move(data), ++s.tick};
	s.inserted++;
	EvictLocked(s, budget);
}
} // namespace AprCache

static int ReadHostFileToGuestRaw(const std::string& host_path, uint64_t file_offset,
                                  uint64_t destination, uint64_t size, uint64_t* bytes_read) {
	if (bytes_read == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	*bytes_read = 0;
	if (size == 0) {
		return OK;
	}
	if (!AprShared::IsValidGuestRange(destination, size, true)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	// (The black box: the reads in flight, the bytes read and the last file.)
	Blackbox::InFlightScope in_flight(Blackbox::g_reads);
	Blackbox::NoteRead(host_path.data(), host_path.size(), size);

	// A slow read's phases (a 16 KiB read took 221 ms in play): opening the file, reading it, copying into guest memory
	// (whose pages may be write-protected: faults).
	using Clock = std::chrono::steady_clock;
	const auto start = Clock::now();
	// (audio-vigia) Cuantas lecturas, bytes y ms caen dentro de un corte de sonido ([audio-hueco]).
	AudioVigia::ReadScope vigia_in_flight;
	struct VigiaNote {
		const uint64_t*   bytes;
		Clock::time_point from;
		~VigiaNote() {
			AudioVigia::NoteRead(*bytes, static_cast<uint64_t>(
			                                 std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - from).count()));
		}
	} vigia_note {bytes_read, start};
	Clock::duration opening {}, reading {}, copying {};
	// (11-23) The untimed parts too: the protection hand-over before / refresh after the copy (they take the texture
	// cache's lock) and the stream prefetch. Small audio reads took 230-513 ms with open+read+copy under 1 ms and the
	// game waiting on them (SLOW Frame idle 215-486 ms).
	Clock::duration preparing {}, finishing {}, prefetching {};
	// (The thread's run time over the read, in TSC ticks: far under the wall time is waiting, for the disk or a CPU.)
	const uint64_t cycles = LocalPlatform::CurrentThreadCycles();
	SlowLog::Scope slow([&](double ms) {
		const auto at = [](Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); };
		const auto slash = host_path.find_last_of("/\\");
		std::printf("SLOW AprRead %.1f ms open=%.1f read=%.1f copy=%.1f prep=%.1f fin=%.1f prefetch=%.1f cpu_mcycles=%.2f prio=%d "
		            "bytes=%llu offset=0x%llx file=%s\n",
		            ms, at(opening), at(reading), at(copying), at(preparing), at(finishing), at(prefetching),
		            static_cast<double>(LocalPlatform::CurrentThreadCycles() - cycles) / 1e6,
		            LocalPlatform::CurrentThreadPriority(), static_cast<unsigned long long>(*bytes_read),
		            static_cast<unsigned long long>(file_offset),
		            host_path.c_str() + (slash == std::string::npos ? 0 : slash + 1));
	}, SlowLog::HitchThreshold());

	if (host_path.find('!') != std::string::npos && Common::IsArchivePath(Common::PathFromUtf8(host_path))) {
		const auto* archive = KeptArchiveFile(host_path);
		if (archive == nullptr) {
			LOGF("\tAPR read missing archive file: %s\n", host_path.c_str());
			return LibKernel::KERNEL_ERROR_ENOENT;
		}
		opening = Clock::now() - start;
		if (file_offset >= archive->Size()) {
			return OK;
		}
		// Decompressed on the archive's host threads, copied into the guest range on this one (pages may fault). One
		// call for the whole read keeps its chunks in flight on all the lanes.
		const auto readable = std::min<uint64_t>(size, archive->Size() - file_offset);
		const auto prep_at  = Clock::now();
		const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, readable);
		preparing           = Clock::now() - prep_at;
		while (*bytes_read < readable) {
			const auto request = static_cast<uint32_t>(std::min<uint64_t>(uint64_t {1} << 30u, readable - *bytes_read));
			const auto read    = archive->ReadAt(file_offset + *bytes_read, reinterpret_cast<void*>(destination + *bytes_read), request);
			if (read == 0) {
				break;
			}
			*bytes_read += read;
		}
		reading = Clock::now() - start - opening - preparing;
		const auto fin_at = Clock::now();
		LibKernel::Memory::FinishHostOverwrite(destination, *bytes_read, prepared);
		finishing = Clock::now() - fin_at;
		LogAprRead(host_path, destination, *bytes_read, file_offset);
		return OK;
	}

	// The file kept open (LocalPlatform::OpenKeptReadFile): opened per read, a streamed file (audio, read 16 KiB at a
	// time) lost the cache manager's read-ahead at each close, so each chunk was a disk read of its own; under load
	// one took 100-550 ms while the game waited for it. Positional reads into a buffer of the thread's (the kernel
	// cannot write into write-protected guest pages), then copied. The read's protected pages are made the host's first,
	// once for the whole read (Memory::PrepareHostOverwrite: GPU-written bytes it replaces dropped, writable at once; a
	// page protected again meanwhile faults as before). Copied through the write faults page by page, a level's banks
	// went in at 0.3 GB/s (obj_bg_nex.bnk, 95 MB: 291 ms of copying on a job thread while the Nexus loaded, 10-12); with
	// a preparation per 4 MiB piece each waited for the GPU thread (obj_bg_tow.bnk, 141 MB: 174 ms).
	// (The game's opens followed: LocalPlatform::FollowKeptFiles. The recording is the game build's, as the shader caches.)
	static std::once_flag follow;
	std::call_once(follow, [] {
		std::string title, version;
		if (!Loader::SystemContentParamSfoGetString("TITLE_ID", &title) || title.empty()) return;
		(void)Loader::SystemContentParamSfoGetString("APP_VER", &version);
		const auto root      = Common::PathToString(LibKernel::FileSystem::GetRealFilename("/app0"));
		const auto id        = title + (version.empty() ? "" : "_" + version);
		const auto recording = "_PipelineCache/files/" + id + ".files";
		SeedFileRecording(recording, "tools/local/static-precompile/files-" + id + ".files");
		LocalPlatform::FollowKeptFiles(recording, root);
	});
	if (uint64_t kept_size = 0; const auto kept = LocalPlatform::OpenKeptReadFile(host_path, &kept_size)) {
		opening = Clock::now() - start;
		if (file_offset >= kept_size) {
			return OK;
		}
		const auto readable = std::min<uint64_t>(size, kept_size - file_offset);
		// A small file read in pieces (an audio stream, 16 KiB at a time from places of the file far apart, so the cache
		// manager's read-ahead misses them): read whole in the background once, its later pieces wait for no disk (one
		// waited 330 ms behind the write-back of a store just precompiled).
		const auto pf_at = Clock::now();
		if (readable <= APR_STREAM_PIECE_SIZE && kept_size >= APR_PREFETCH_MIN_FILE_SIZE && kept_size <= APR_PREFETCH_MAX_FILE_SIZE)
			LocalPlatform::PrefetchKeptFile(host_path);
		prefetching         = Clock::now() - pf_at;
		const auto prep_at  = Clock::now();
		const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, readable);
		preparing           = Clock::now() - prep_at;
		const bool  cacheable = AprCache::Enabled() && readable >= AprCache::MinBytes;
		std::string cache_key = cacheable ? AprCache::Key(host_path, kept_size, file_offset, readable) : std::string();
		if (cacheable) {
			const auto before = Clock::now();
			if (AprCache::Lookup(cache_key, destination, readable)) {
				copying     = Clock::now() - before;
				*bytes_read = readable;
				const auto fin_at = Clock::now();
				LibKernel::Memory::FinishHostOverwrite(destination, *bytes_read, prepared);
				finishing = Clock::now() - fin_at;
				LogAprRead(host_path, destination, *bytes_read, file_offset);
				return OK;
			}
		}
		// (ampr-directo, KYTY_AMPR_DIRECTO=0: as before) A large read (cache-cero / lectura-sin-cache: >= 16 KiB) goes from
		// the uncached read's sector-aligned bounce buffer straight into the game's range: before it was copied into this
		// thread's 4 MiB scratch buffer first and from it into the game's (two copies of every byte: 29.7 GB in log
		// 20261203-004238; and a 4 MiB heap buffer kept by each reading thread: 41.5 MiB in 10 blocks in [monton-censo],
		// ReadHostFileToGuestRaw). The copy into the game's range is the same memcpy as before, on this thread, after the same
		// PrepareHostOverwrite (a page protected again meanwhile faults as it did). The game's read: bpe::File::ReadAsync
		// (eboot 0x8308a0) -> sceAmprAprCommandBufferReadFile(file id, its buffer, size, offset) + writeAddressOnCompletion,
		// submitCommandBuffer on its own thread (0x1d35680): the destination is the game's own buffer.
		static const bool     directo      = [] {
			const char* v = std::getenv("KYTY_AMPR_DIRECTO");
			const bool  on = v == nullptr || v[0] != '0';
			std::printf("[ampr-directo] KYTY_AMPR_DIRECTO=%d: lecturas grandes del juego %s\n", on ? 1 : 0,
			            on ? "directas al bufer del juego (sin el bufer de 4 MiB por hilo ni la segunda copia)" : "como antes");
			std::fflush(stdout);
			return on;
		}();
		static const uint32_t uncached_min = LocalPlatform::UncachedReadMinBytes();
		// (audio-stream-cache, KYTY_AUDIO_STREAM_CACHE=0: como antes) Las piezas de stream (<= 64 KiB: musica, voces y
		// sonidos que el juego lee por trozos con bpe::File::ReadAsync, eboot 0x8308a0, desde la lectura de Scream
		// 0x8c7700) van por el asa CON cache de Windows y su lectura adelantada, como decia el diseno de
		// lectura-sin-cache ("the small pieces (audio streams, 16 KiB) keep the cached handle"): con cache-cero (umbral
		// 16 KiB) cada pieza iba al disco sin lectura adelantada y, en una carga, a la cola del disco detras de los
		// cientos de MB de texturas y bancos (log 20261203-061231-768: 768 MB sin cache en ~2 s y 1953 ms sin sonido).
		// Las lecturas grandes siguen sin cache: la RAM de cache-cero no cambia mas que en esos trozos.
		static const bool stream_cache = [] {
			const char* v  = std::getenv("KYTY_AUDIO_STREAM_CACHE");
			const bool  on = v == nullptr || v[0] != '0';
			std::printf("[audio-stream-cache] KYTY_AUDIO_STREAM_CACHE=%d: lecturas <= 64 KiB del juego %s\n", on ? 1 : 0,
			            on ? "con cache de Windows y lectura adelantada (piezas de stream de audio)" : "como antes (sin cache si >= el umbral)");
			std::fflush(stdout);
			return on;
		}();
		const bool uncached_ok = uncached_min != 0 && readable >= uncached_min && !(stream_cache && readable <= APR_STREAM_PIECE_SIZE);
		if (directo && uncached_ok) {
			while (*bytes_read < readable) {
				const auto request = static_cast<uint32_t>(std::min<uint64_t>(APR_HOST_READ_CHUNK_SIZE, readable - *bytes_read));
				const auto before  = Clock::now();
				const auto read    = LocalPlatform::ReadOpenFileAtUncached(kept, file_offset + *bytes_read,
				                                                           reinterpret_cast<void*>(destination + *bytes_read), request);
				reading += Clock::now() - before;
				if (read == 0) break; // (the rest the cached way, below)
				*bytes_read += read;
				if (read < request) break; // (the end of the file)
			}
		}
		if (*bytes_read < readable) {
			thread_local SoftRelease::Scratch kept_scratch("file read buffer");
			const auto                        kept_hold   = kept_scratch.Use();
			auto&                             kept_buffer = kept_scratch.bytes;
			kept_buffer.resize(static_cast<size_t>(std::min<uint64_t>(APR_HOST_READ_CHUNK_SIZE, readable - *bytes_read)));
			while (*bytes_read < readable) {
				const auto request = static_cast<uint32_t>(std::min<uint64_t>(kept_buffer.size(), readable - *bytes_read));
				const auto before  = Clock::now();
				// (lectura-sin-cache: a large read call through the uncached twin; 0 back: the cached way)
				uint32_t read = 0;
				if (!directo && uncached_ok)
					read = LocalPlatform::ReadOpenFileAtUncached(kept, file_offset + *bytes_read, kept_buffer.data(), request);
				if (read == 0) read = LocalPlatform::ReadOpenFileAt(kept, file_offset + *bytes_read, kept_buffer.data(), request);
				const auto after   = Clock::now();
				reading += after - before;
				if (read == 0) {
					break;
				}
				std::memcpy(reinterpret_cast<void*>(destination + *bytes_read), kept_buffer.data(), read);
				copying += Clock::now() - after;
				*bytes_read += read;
			}
		}
		if (cacheable && *bytes_read == readable) AprCache::Note(cache_key, destination, readable);
		const auto fin_at = Clock::now();
		LibKernel::Memory::FinishHostOverwrite(destination, *bytes_read, prepared);
		finishing = Clock::now() - fin_at;
		LogAprRead(host_path, destination, *bytes_read, file_offset);
		return OK;
	}

	Common::File file;
	if (!file.Open(Common::PathFromUtf8(host_path), Common::File::Mode::Read)) {
		LOGF("\tAPR read missing host file: %s\n", host_path.c_str());
		// (upstream dfeac9cb: in the run log too, the first few; a game whose file reads fail waits on its loading screen,
		// issue #249.)
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 8) {
			std::printf("APR: the game's file %s could not be opened\n", host_path.c_str());
			std::fflush(stdout);
		}
		return LibKernel::KERNEL_ERROR_ENOENT;
	}
	opening = Clock::now() - start;
	const auto file_size = file.Size();
	if (file_offset >= file_size) {
		file.Close();
		return OK;
	}
	if (!file.Seek(file_offset)) {
		file.Close();
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto readable = std::min<uint64_t>(size, file_size - file_offset);
	if (readable == 0) {
		file.Close();
		return OK;
	}

	std::vector<uint8_t> buffer(
	    static_cast<size_t>(std::min<uint64_t>(APR_HOST_READ_CHUNK_SIZE, readable)));
	const auto prep_at  = Clock::now();
	const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, readable);
	preparing           = Clock::now() - prep_at;
	while (*bytes_read < readable) {
		const auto request =
		    static_cast<uint32_t>(std::min<uint64_t>(buffer.size(), readable - *bytes_read));
		uint32_t   read   = 0;
		const auto before = Clock::now();
		file.Read(buffer.data(), request, &read);
		const auto after = Clock::now();
		reading += after - before;
		if (read == 0) {
			break;
		}
		std::memcpy(reinterpret_cast<void*>(destination + *bytes_read), buffer.data(), read);
		copying += Clock::now() - after;
		*bytes_read += read;
	}
	const auto fin_at = Clock::now();
	LibKernel::Memory::FinishHostOverwrite(destination, *bytes_read, prepared);
	finishing = Clock::now() - fin_at;

	file.Close();
	return OK;
}

// (iconos-xbox2) The hot swap's writer, set at start: before it was set only on the first icon read by AMPR, and with the
// icons opened through the file system (fileSystem.cpp) it stayed null: no swap ever, the first style for good.
static const bool g_button_icons_writer = [] {
	// (iconos-nativas) A native texture (KYTY_TEX_NATIVA) lives only in the GPU: its bytes go up the same way as the game's
	// streaming chunks (TexDirecta::NativeChunkCopy, the upload ring, one 64 KiB block at a time: the mip tail, then
	// mip 0). What that path does not take (no image, ring full, not native) is written to the RAM as before
	// (PrepareHostOverwrite / FinishHostOverwrite: the texture cache drops its copy and uploads it again).
	ButtonIcons::g_write = [](uint64_t address, const uint8_t* data, uint64_t n, uint64_t base) {
		const bool native = base != 0 && TexNativa::IsNative(base);
		for (uint64_t at = 0; at < n;) {
			const uint64_t piece = std::min<uint64_t>(0x10000u, n - at);
			bool           gpu   = false;
			if (native) {
				const int      saved_in = TexDirecta::tl_in_chunk;
				const uint64_t saved_b = TexDirecta::tl_chunk_base, saved_t = TexDirecta::tl_chunk_tex;
				TexDirecta::tl_in_chunk   = 1;
				TexDirecta::tl_chunk_base = base;
				TexDirecta::tl_chunk_tex  = 0; // no urgent creation from this thread
				gpu = TexDirecta::NativeChunkCopy(reinterpret_cast<void*>(address + at), data + at, static_cast<size_t>(piece));
				TexDirecta::tl_in_chunk   = saved_in;
				TexDirecta::tl_chunk_base = saved_b;
				TexDirecta::tl_chunk_tex  = saved_t;
			}
			if (!gpu) {
				const bool prepared = LibKernel::Memory::PrepareHostOverwrite(address + at, piece);
				std::memcpy(reinterpret_cast<void*>(address + at), data + at, static_cast<size_t>(piece));
				LibKernel::Memory::FinishHostOverwrite(address + at, piece, prepared);
			}
			at += piece;
		}
	};
	return true;
}();

// (randomizer, fase 1) Un MSB de mapa leído entero desde el inicio se baraja en memoria (local/rando-msb.h); el archivo
// del disco no se toca. Con el randomizer apagado: una comparación de un bool estático por lectura.
static int ReadHostFileToGuest(const std::string& host_path, uint64_t file_offset,
                               uint64_t destination, uint64_t size, uint64_t* bytes_read) {
	// (iconos-xbox) ui/textures/buttonicons/_ps5/ps4_*.ctxr: the port's copy (same size and layout) of the style in use.
	// (iconos-teclado) A body read straight into its texture is noted (the hot swap rewrites it there).
	if (host_path.find("buttonicons") != std::string::npos) {
		const auto real = Common::PathFromUtf8(host_path);
		if (const auto icon = ButtonIcons::RedirectRead(real); !icon.empty()) {
			const int r = ReadHostFileToGuestRaw(Common::PathToString(icon), file_offset, destination, size, bytes_read);
			if (r == OK && bytes_read != nullptr) ButtonIcons::NoteRead(real, file_offset, destination, *bytes_read);
			return r;
		}
	}
	// (menu-nativo-ui) KYTY_MENU_NATIVO=1: the Options page and its texts from the port's copies.
	if (MenuNativoUi::g_on.load(std::memory_order_relaxed)) {
		if (const auto ui = MenuNativoUi::RedirectRead(Common::PathFromUtf8(host_path)); !ui.empty())
			return ReadHostFileToGuestRaw(Common::PathToString(ui), file_offset, destination, size, bytes_read);
	}
	// (randomizer, fase 2) Con enemigos de otros mundos el MSB se lee de su copia (ya barajada; local/rando-msb.h).
	if (RandoMsb::CrossOn()) {
		if (const auto cross = RandoMsb::RedirectRead(host_path, static_cast<int64_t>(file_offset)); !cross.empty()) {
			RandoMsb::TraceRead(host_path, true);
			const int r = ReadHostFileToGuestRaw(Common::PathToString(cross), file_offset, destination, size, bytes_read);
			RandoMsb::TraceChunk(host_path, static_cast<int64_t>(file_offset), size, bytes_read != nullptr ? *bytes_read : 0, true);
			return r;
		}
	}
	if (RandoMsb::Traced()) RandoMsb::TraceRead(host_path, false); // (randomizer: traza de personajes y MSB)
	const int result = ReadHostFileToGuestRaw(host_path, file_offset, destination, size, bytes_read);
	RandoMsb::TraceChunk(host_path, static_cast<int64_t>(file_offset), size, bytes_read != nullptr ? *bytes_read : 0, false);
	if (result == OK && file_offset == 0 && bytes_read != nullptr && *bytes_read >= 0x40 && (RandoMsb::Enabled() || PvpBots::On()) &&
	    RandoMsb::IsMsbPath(host_path)) {
		const auto           n = *bytes_read;
		std::vector<uint8_t> copy(static_cast<size_t>(n));
		std::memcpy(copy.data(), reinterpret_cast<const void*>(destination), static_cast<size_t>(n));
		const bool shuffled = RandoMsb::Enabled() && RandoMsb::Shuffle(host_path, copy);
		if (const bool bot = PvpBots::Apply(host_path, copy); shuffled || bot) { // (pvp-bots1)
			const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, n);
			std::memcpy(reinterpret_cast<void*>(destination), copy.data(), static_cast<size_t>(n));
			LibKernel::Memory::FinishHostOverwrite(destination, n, prepared);
		}
	}
	// (mando-xbox) The UI atlas (ui/textures/_ps5/_ps5/global_pages.ctxr): the controller drawing in Xbox style.
	if (result == OK && bytes_read != nullptr && *bytes_read > 0 && MandoXbox::Wants(host_path)) {
		const auto n        = *bytes_read;
		const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, n);
		MandoXbox::Apply(file_offset, reinterpret_cast<void*>(destination), n);
		LibKernel::Memory::FinishHostOverwrite(destination, n, prepared);
	}
	// (niebla2) The map scripts (script/*.luabnd, *.lua) come through here (AMPR), not through read/pread: niebla1 only
	// hooked those and never saw one (log 20261201-014138-794: no "[niebla]" line at all). The same in-memory edit.
	if (result == OK && bytes_read != nullptr && *bytes_read > 0 && PvpBots::On() && PvpBots::IsMapScript(host_path)) { // (pvp-bots2)
		const auto n        = *bytes_read;
		const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, n);
		PvpBots::ApplyScript(host_path, static_cast<int64_t>(file_offset), reinterpret_cast<void*>(destination), static_cast<uint32_t>(n));
		LibKernel::Memory::FinishHostOverwrite(destination, n, prepared);
	}
	if (result == OK && bytes_read != nullptr && *bytes_read > 0 && NieblaMulti::On() && NieblaMulti::IsScript(host_path)) {
		const auto n        = *bytes_read;
		const bool prepared = LibKernel::Memory::PrepareHostOverwrite(destination, n);
		NieblaMulti::Apply(host_path, static_cast<int64_t>(file_offset), reinterpret_cast<void*>(destination), static_cast<uint32_t>(n));
		LibKernel::Memory::FinishHostOverwrite(destination, n, prepared);
	}
	return result;
}

static int KYTY_SYSV_ABI CommandBufferConstructor(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return OK;
	}

	return InitializeBaseCommandBuffer(reinterpret_cast<uint64_t>(command_buffer))
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AprCommandBufferConstructor(void* command_buffer, void* reserved_state0,
                                                     void* reserved_state1) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return OK;
	}

	return InitializeAprReservedState(reinterpret_cast<uint64_t>(command_buffer),
	                                  reinterpret_cast<uint64_t>(reserved_state0),
	                                  reinterpret_cast<uint64_t>(reserved_state1))
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AprCommandBufferDestructor(void* command_buffer) {
	PRINT_NAME();

	(void)command_buffer;
	return OK;
}

static int KYTY_SYSV_ABI CommandBufferDestructor(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return OK;
	}

	const auto       command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	std::scoped_lock lock(g_command_buffer_mutex);
	EraseCommandBufferStateLocked(command_buffer_addr);
	return OK;
}

static int KYTY_SYSV_ABI CommandBufferSetBuffer(void* command_buffer, void* buffer, uint32_t size) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!ValidateCommandBufferHeader(command_buffer_addr)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (buffer == nullptr || (reinterpret_cast<uint64_t>(buffer) & 0x3u) != 0 || size == 0 ||
	    size > COMMAND_BUFFER_SIZE_MAX || (size & 0x3u) != 0) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto old_buffer =
	    ReadCommandBufferUnchecked<uint64_t>(command_buffer_addr + COMMAND_BUFFER_DATA_OFFSET);
	if (old_buffer != 0) {
		return LibKernel::KERNEL_ERROR_EBUSY;
	}

	if (!WriteCommandBufferPointers(command_buffer_addr, reinterpret_cast<uint64_t>(buffer),
	                                size)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	WriteCommandBufferUnchecked(command_buffer_addr + COMMAND_BUFFER_NUM_OFFSET, int32_t {0});
	return OK;
}

static int KYTY_SYSV_ABI CommandBufferReset(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EPERM;
	}

	const auto         command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	CommandBufferState state {};
	if (!TryGetCommandBufferState(command_buffer_addr, &state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (state.buffer == 0) {
		return LibKernel::KERNEL_ERROR_EPERM;
	}

	if (!WriteCommandBufferPointers(command_buffer_addr, state.buffer, state.size)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	WriteCommandBufferUnchecked(command_buffer_addr + COMMAND_BUFFER_NUM_OFFSET, int32_t {0});
	return OK;
}

static void* KYTY_SYSV_ABI CommandBufferClearBuffer(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return nullptr;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!ValidateCommandBufferHeader(command_buffer_addr)) {
		return nullptr;
	}
	const auto buffer =
	    ReadCommandBufferUnchecked<uint64_t>(command_buffer_addr + COMMAND_BUFFER_DATA_OFFSET);
	const auto size =
	    ReadCommandBufferUnchecked<uint32_t>(command_buffer_addr + COMMAND_BUFFER_SIZE_OFFSET);
	if (buffer == 0 || size == 0) {
		return nullptr;
	}

	if (!WriteVisibleCommandBufferPointers(command_buffer_addr, 0, 0)) {
		return nullptr;
	}

	std::scoped_lock lock(g_command_buffer_mutex);
	EraseCommandBufferStateLocked(command_buffer_addr);
	return reinterpret_cast<void*>(buffer);
}

static int KYTY_SYSV_ABI AprCommandBufferReadFile(void*    command_buffer, uint64_t, uint64_t,
                                                  uint32_t file_id, void* destination,
                                                  uint64_t size, uint64_t file_offset) {
	PRINT_NAME();

	const auto destination_addr = reinterpret_cast<uint64_t>(destination);
	if (command_buffer == nullptr || !IsValidAprReadRange(destination_addr, size) ||
	    !IsValidAprFileOffset(file_offset)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto append_ok = AppendReadFileRecord(reinterpret_cast<uint64_t>(command_buffer), 0x17,
	                                            file_id, destination_addr, size, file_offset,
	                                            AprReadFileRecordSize(file_offset));
	return append_ok ? OK : LibKernel::KERNEL_ERROR_EFAULT;
}

static uint64_t AlignUp4(uint64_t value) {
	return (value + 3u) & ~uint64_t {3};
}

static uint64_t MarkerCommandSize(const char* msg, bool with_color) {
	const uint64_t msg_size = (msg == nullptr ? 0 : std::strlen(msg) + 1);
	return AlignUp4((with_color ? 8u : 4u) + msg_size);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeReadFile(uint64_t, uint64_t destination,
                                                         uint64_t size, uint64_t file_offset) {
	PRINT_NAME();

	return IsValidAprReadRange(destination, size) && IsValidAprFileOffset(file_offset)
	           ? AprReadFileRecordSize(file_offset)
	           : KernelErrorU64(LibKernel::KERNEL_ERROR_EINVAL);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeWriteKernelEventQueue(uint64_t, uint64_t, uint64_t,
                                                                      uint64_t, uint64_t,
                                                                      uint64_t) {
	PRINT_NAME();

	return KERNEL_EVENT_RECORD_SIZE;
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeFixed32(uint64_t, uint64_t, uint64_t, uint64_t,
                                                        uint64_t, uint64_t) {
	PRINT_NAME();

	return 0x20;
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeWriteAddressOnCompletion(volatile uint64_t*,
                                                                         uint64_t) {
	PRINT_NAME();

	return 0x20;
}

static uint64_t KYTY_SYSV_ABI
MeasureCommandSizeWriteAddressFromTimeCounterOnCompletion(volatile uint64_t*) {
	PRINT_NAME();

	return 0x20;
}

static uint64_t KYTY_SYSV_ABI
MeasureCommandSizeWriteAddressFromCounterOnCompletion(volatile uint64_t*, uint8_t) {
	PRINT_NAME();

	return 0x20;
}

static uint64_t KYTY_SYSV_ABI
MeasureCommandSizeWriteAddressFromCounterPairOnCompletion(volatile uint64_t*, uint8_t) {
	PRINT_NAME();

	return 0x20;
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeWriteCounterOnCompletion(uint8_t, uint8_t, uint64_t,
                                                                         uint8_t) {
	PRINT_NAME();

	return 0x20;
}

static int64_t KYTY_SYSV_ABI MeasureAmmCommandSizeMap(uint64_t, uint64_t, int32_t, int32_t) {
	PRINT_NAME();

	return AMM_MAP_RECORD_SIZE;
}

static int64_t KYTY_SYSV_ABI MeasureAmmCommandSizeMapWithGpuMaskId(uint64_t, uint64_t, int32_t,
                                                                   int32_t, uint8_t) {
	PRINT_NAME();

	return AMM_MAP_RECORD_SIZE;
}

static int64_t KYTY_SYSV_ABI MeasureAmmCommandSizeMapDirect(uint64_t, uint64_t, uint64_t, int32_t,
                                                            int32_t) {
	PRINT_NAME();

	return AMM_MAP_DIRECT_RECORD_SIZE;
}

static int64_t KYTY_SYSV_ABI MeasureAmmCommandSizeMapDirectWithGpuMaskId(uint64_t, uint64_t,
                                                                         uint64_t, int32_t, int32_t,
                                                                         uint8_t) {
	PRINT_NAME();

	return AMM_MAP_DIRECT_RECORD_SIZE;
}

static int64_t KYTY_SYSV_ABI MeasureAmmCommandSizeUnmap(uint64_t, uint64_t) {
	PRINT_NAME();

	return AMM_UNMAP_RECORD_SIZE;
}

static int64_t KYTY_SYSV_ABI MeasureAprCommandSizeMapBegin(uint64_t va, uint64_t size, int32_t,
                                                           int32_t) {
	PRINT_NAME();

	return ValidateAmmMapArgs(va, size) ? APR_MAP_BEGIN_RECORD_SIZE
	                                    : LibKernel::KERNEL_ERROR_EINVAL;
}

static int64_t KYTY_SYSV_ABI MeasureAprCommandSizeMapDirectBegin(uint64_t va, uint64_t dmem_offset,
                                                                 uint64_t size, int32_t, int32_t) {
	PRINT_NAME();

	return ValidateAmmMapArgs(va, size) && (dmem_offset & (AMM_PAGE_SIZE - 1u)) == 0
	           ? APR_MAP_DIRECT_BEGIN_SIZE
	           : LibKernel::KERNEL_ERROR_EINVAL;
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeNop(uint32_t num_u32) {
	PRINT_NAME();

	return num_u32 == 0 ? sizeof(uint32_t)
	                    : AlignUp4(static_cast<uint64_t>(num_u32) * sizeof(uint32_t));
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeNopWithData(uint32_t num_u32, const uint32_t*) {
	PRINT_NAME();

	return AlignUp4((static_cast<uint64_t>(num_u32) + 1u) * sizeof(uint32_t));
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeReadFileGather(uint64_t size,
                                                               uint64_t file_offset) {
	PRINT_NAME();

	return IsValidAprReadSize(size) && IsValidAprFileOffset(file_offset)
	           ? AprReadGatherRecordSize(file_offset)
	           : KernelErrorU64(LibKernel::KERNEL_ERROR_EINVAL);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeReadFileScatter(uint64_t destination,
                                                                uint64_t size) {
	PRINT_NAME();

	return IsValidAprReadRange(destination, size) ? READ_SCATTER_RECORD_SIZE
	                                              : KernelErrorU64(LibKernel::KERNEL_ERROR_EINVAL);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeReadFileGatherScatter(uint64_t destination,
                                                                      uint64_t size,
                                                                      uint64_t file_offset) {
	PRINT_NAME();

	return IsValidAprReadRange(destination, size) && IsValidAprFileOffset(file_offset)
	           ? AprReadGatherScatterRecordSize(file_offset)
	           : KernelErrorU64(LibKernel::KERNEL_ERROR_EINVAL);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeMarkerWithColor(const char* msg, uint32_t) {
	PRINT_NAME();

	return MarkerCommandSize(msg, true);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizeMarker(const char* msg) {
	PRINT_NAME();

	return MarkerCommandSize(msg, false);
}

static uint64_t KYTY_SYSV_ABI MeasureCommandSizePopMarker() {
	PRINT_NAME();

	return sizeof(uint32_t);
}

static uint64_t KYTY_SYSV_ABI CommandBufferGetSize(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return 0;
	}

	uint32_t size = 0;
	AprShared::ReadGuest(reinterpret_cast<uint64_t>(command_buffer) + COMMAND_BUFFER_SIZE_OFFSET,
	                     &size);
	return size;
}

static uint64_t KYTY_SYSV_ABI CommandBufferGetCurrentOffset(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return 0;
	}

	uint32_t offset = 0;
	AprShared::ReadGuest(reinterpret_cast<uint64_t>(command_buffer) + COMMAND_BUFFER_OFFSET_OFFSET,
	                     &offset);
	return offset;
}

static int KYTY_SYSV_ABI CommandBufferGetType(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return 0;
	}

	uint32_t type = 0;
	AprShared::ReadGuest(reinterpret_cast<uint64_t>(command_buffer) + COMMAND_BUFFER_TYPE_OFFSET,
	                     &type);
	return static_cast<int>(type);
}

static void* KYTY_SYSV_ABI CommandBufferGetBufferBaseAddress(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return nullptr;
	}

	uint64_t buffer = 0;
	AprShared::ReadGuest(reinterpret_cast<uint64_t>(command_buffer) + COMMAND_BUFFER_DATA_OFFSET,
	                     &buffer);
	return reinterpret_cast<void*>(buffer);
}

static uint32_t KYTY_SYSV_ABI CommandBufferGetNumCommands(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return 0;
	}

	uint32_t num = 0;
	AprShared::ReadGuest(reinterpret_cast<uint64_t>(command_buffer) + COMMAND_BUFFER_NUM_OFFSET,
	                     &num);
	return num;
}

static int AppendNoOpCommand(void* command_buffer, uint64_t size) {
	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return AdvanceCommandBuffer(reinterpret_cast<uint64_t>(command_buffer), AlignUp4(size))
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI CommandBufferWriteKernelEventQueue(void* command_buffer, uint64_t eq,
                                                            uint64_t id, uint64_t data, uint64_t,
                                                            uint64_t) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return AppendKernelEventRecord(reinterpret_cast<uint64_t>(command_buffer), eq,
	                               static_cast<int32_t>(id), data)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI CommandBufferNop(void* command_buffer, uint32_t num_u32) {
	PRINT_NAME();

	if (num_u32 == 0 || num_u32 > 16) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}
	return AppendNoOpCommand(command_buffer, static_cast<uint64_t>(num_u32) * sizeof(uint32_t));
}

static int KYTY_SYSV_ABI CommandBufferNopWithData(void* command_buffer, uint32_t num_u32,
                                                  const uint32_t*) {
	PRINT_NAME();

	if (num_u32 > 15) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}
	return AppendNoOpCommand(command_buffer,
	                         (static_cast<uint64_t>(num_u32) + 1u) * sizeof(uint32_t));
}

static int KYTY_SYSV_ABI CommandBufferConstructNop(void*    command_buffer, uint32_t, const void*,
                                                   uint32_t bytes, const uint32_t*) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, sizeof(uint32_t) + bytes);
}

static int KYTY_SYSV_ABI CommandBufferConstructMarker(void*       command_buffer, uint32_t,
                                                      const char* msg, const uint32_t* color) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, MarkerCommandSize(msg, color != nullptr));
}

static int KYTY_SYSV_ABI CommandBufferSetMarker(void* command_buffer, const char* msg) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, MarkerCommandSize(msg, false));
}

static int KYTY_SYSV_ABI CommandBufferSetMarkerWithColor(void* command_buffer, const char* msg,
                                                         uint32_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, MarkerCommandSize(msg, true));
}

static int KYTY_SYSV_ABI CommandBufferPushMarker(void* command_buffer, const char* msg) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, MarkerCommandSize(msg, false));
}

static int KYTY_SYSV_ABI CommandBufferPushMarkerWithColor(void* command_buffer, const char* msg,
                                                          uint32_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, MarkerCommandSize(msg, true));
}

static int KYTY_SYSV_ABI CommandBufferPopMarker(void* command_buffer) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, sizeof(uint32_t));
}

static int KYTY_SYSV_ABI CommandBufferWaitOnAddress(void* command_buffer, volatile uint64_t*,
                                                    uint64_t, uint8_t, uint8_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, 0x20);
}

static int KYTY_SYSV_ABI CommandBufferWaitOnCounter(void* command_buffer, uint8_t, uint8_t,
                                                    uint64_t, uint8_t, uint8_t, uint64_t, uint8_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, 0x20);
}

static int AppendWriteAddressCommand(void* command_buffer, volatile uint64_t* address,
                                     uint64_t value) {
	if (command_buffer == nullptr || address == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}
	return AppendWriteAddressRecord(reinterpret_cast<uint64_t>(command_buffer),
	                                reinterpret_cast<uint64_t>(address), value)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI CommandBufferWriteAddress(void* command_buffer, volatile uint64_t* address,
                                                   uint64_t value, uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, value);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressOnCompletion(void*              command_buffer,
                                                               volatile uint64_t* address,
                                                               uint64_t           value) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, value);
}

static int KYTY_SYSV_ABI CommandBufferWriteCounter(void* command_buffer, uint8_t, uint8_t, uint64_t,
                                                   uint8_t, uint32_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, 0x20);
}

static int KYTY_SYSV_ABI CommandBufferWriteCounterOnCompletion(void* command_buffer, uint8_t,
                                                               uint8_t, uint64_t, uint8_t) {
	PRINT_NAME();

	return AppendNoOpCommand(command_buffer, 0x20);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromTimeCounter(void*              command_buffer,
                                                                  volatile uint64_t* address,
                                                                  uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromTimeCounterOnCompletion(
    void* command_buffer, volatile uint64_t* address) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounter(void*              command_buffer,
                                                              volatile uint64_t* address, uint8_t,
                                                              uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterOnCompletion(
    void* command_buffer, volatile uint64_t* address, uint8_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterPair(void*              command_buffer,
                                                                  volatile uint64_t* address,
                                                                  uint8_t, uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterPairOnCompletion(
    void* command_buffer, volatile uint64_t* address, uint8_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address, uint64_t {0});
}

static int KYTY_SYSV_ABI AprCommandBufferReadFileGather(void*    command_buffer, uint64_t, uint64_t,
                                                        uint64_t size, uint64_t file_offset) {
	PRINT_NAME();

	if (command_buffer == nullptr || !IsValidAprReadSize(size) ||
	    !IsValidAprFileOffset(file_offset)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState state {};
	const auto         command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!TryGetCommandBufferState(command_buffer_addr, &state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (!state.gather_scatter_valid ||
	    !IsValidAprReadRange(state.gather_scatter_destination, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return AppendReadFileRecord(command_buffer_addr, 0x18, state.gather_scatter_file_id,
	                            state.gather_scatter_destination, size, file_offset,
	                            AprReadGatherRecordSize(file_offset))
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AprCommandBufferReadFileScatter(void* command_buffer, uint64_t, uint64_t,
                                                         void* destination, uint64_t size) {
	PRINT_NAME();

	const auto destination_addr = reinterpret_cast<uint64_t>(destination);
	if (command_buffer == nullptr || !IsValidAprReadRange(destination_addr, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState state {};
	const auto         command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!TryGetCommandBufferState(command_buffer_addr, &state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (!state.gather_scatter_valid || !IsValidAprFileOffset(state.gather_scatter_file_offset)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return AppendReadFileRecord(command_buffer_addr, 0x19, state.gather_scatter_file_id,
	                            destination_addr, size, state.gather_scatter_file_offset,
	                            READ_SCATTER_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AprCommandBufferReadFileGatherScatter(void* command_buffer, uint64_t,
                                                               uint64_t, void* destination,
                                                               uint64_t size,
                                                               uint64_t file_offset) {
	PRINT_NAME();

	const auto destination_addr = reinterpret_cast<uint64_t>(destination);
	if (command_buffer == nullptr || !IsValidAprReadRange(destination_addr, size) ||
	    !IsValidAprFileOffset(file_offset)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState state {};
	const auto         command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!TryGetCommandBufferState(command_buffer_addr, &state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if (!state.gather_scatter_valid) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return AppendReadFileRecord(command_buffer_addr, 0x1a, state.gather_scatter_file_id,
	                            destination_addr, size, file_offset,
	                            AprReadGatherScatterRecordSize(file_offset))
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AprCommandBufferResetGatherScatterState(void* command_buffer, uint64_t,
                                                                 uint64_t) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (AppendNoOpCommand(command_buffer, RESET_GATHER_SCATTER_SIZE) != OK) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	std::scoped_lock lock(g_command_buffer_mutex);
	auto             it = g_command_buffers.find(command_buffer_addr);
	if (it != g_command_buffers.end()) {
		it->second.gather_scatter_valid       = false;
		it->second.gather_scatter_file_id     = 0;
		it->second.gather_scatter_destination = 0;
		it->second.gather_scatter_file_offset = 0;
	}
	UpdateCommandBufferTypeFlags(command_buffer_addr, 0, APR_TYPE_GATHER_SCATTER_VALID);
	return OK;
}

static int KYTY_SYSV_ABI AprCommandBufferMapBegin(void* command_buffer, uint64_t va, uint64_t size,
                                                  int32_t, int32_t) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	if (AppendNoOpCommand(command_buffer, APR_MAP_BEGIN_RECORD_SIZE) != OK) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	UpdateCommandBufferTypeFlags(reinterpret_cast<uint64_t>(command_buffer), APR_TYPE_MAP_ACTIVE,
	                             0);
	return OK;
}

static int KYTY_SYSV_ABI AprCommandBufferMapDirectBegin(void* command_buffer, uint64_t va,
                                                        uint64_t dmem_offset, uint64_t size,
                                                        int32_t, int32_t) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size) ||
	    (dmem_offset & (AMM_PAGE_SIZE - 1u)) != 0) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	if (AppendNoOpCommand(command_buffer, APR_MAP_DIRECT_BEGIN_SIZE) != OK) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	UpdateCommandBufferTypeFlags(reinterpret_cast<uint64_t>(command_buffer), APR_TYPE_MAP_ACTIVE,
	                             0);
	return OK;
}

static int KYTY_SYSV_ABI AprCommandBufferMapEnd(void* command_buffer) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return LibKernel::KERNEL_ERROR_EPERM;
	}

	uint32_t   type                = 0;
	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	if (!AprShared::ReadGuest(command_buffer_addr + COMMAND_BUFFER_TYPE_OFFSET, &type)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	if ((type & APR_TYPE_MAP_ACTIVE) == 0) {
		return LibKernel::KERNEL_ERROR_EPERM;
	}

	if (AppendNoOpCommand(command_buffer, APR_MAP_END_RECORD_SIZE) != OK) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	UpdateCommandBufferTypeFlags(command_buffer_addr, 0, APR_TYPE_MAP_ACTIVE);
	return OK;
}

static int KYTY_SYSV_ABI AmmCommandBufferMap(void* command_buffer, uint64_t va, uint64_t size,
                                             int32_t type, int32_t prot) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::AmmMapCommand command {};
	command.kind = AmmCommandKind::MapAuto;
	command.va   = va;
	command.size = size;
	command.type = type;
	command.prot = prot;

	return AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                          AMM_MAP_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI AmmCommandBufferMapWithGpuMaskId(void* command_buffer, uint64_t va,
                                                          uint64_t size, int32_t type, int32_t prot,
                                                          uint8_t gpu_mask_id) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::AmmMapCommand command {};
	command.kind        = AmmCommandKind::MapAuto;
	command.va          = va;
	command.size        = size;
	command.type        = type;
	command.prot        = prot;
	command.gpu_mask_id = gpu_mask_id;

	return AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                          AMM_MAP_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI AmmCommandBufferMapDirect(void* command_buffer, uint64_t va,
                                                   uint64_t dmem_offset, uint64_t size,
                                                   int32_t type, int32_t prot) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size) ||
	    (dmem_offset & (AMM_PAGE_SIZE - 1u)) != 0) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::AmmMapCommand command {};
	command.kind        = AmmCommandKind::MapDirect;
	command.va          = va;
	command.dmem_offset = dmem_offset;
	command.size        = size;
	command.type        = type;
	command.prot        = prot;

	return AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                          AMM_MAP_DIRECT_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI AmmCommandBufferMapDirectWithGpuMaskId(void* command_buffer, uint64_t va,
                                                                uint64_t dmem_offset, uint64_t size,
                                                                int32_t type, int32_t prot,
                                                                uint8_t gpu_mask_id) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size) ||
	    (dmem_offset & (AMM_PAGE_SIZE - 1u)) != 0) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::AmmMapCommand command {};
	command.kind        = AmmCommandKind::MapDirect;
	command.va          = va;
	command.dmem_offset = dmem_offset;
	command.size        = size;
	command.type        = type;
	command.prot        = prot;
	command.gpu_mask_id = gpu_mask_id;

	return AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                          AMM_MAP_DIRECT_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI AmmCommandBufferUnmap(void* command_buffer, uint64_t va, uint64_t size) {
	PRINT_NAME();

	if (command_buffer == nullptr || !ValidateAmmMapArgs(va, size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::AmmMapCommand command {};
	command.kind = AmmCommandKind::Unmap;
	command.va   = va;
	command.size = size;

	return AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                          AMM_UNMAP_RECORD_SIZE)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI AmmGiveDirectMemory(int64_t search_start, int64_t search_end,
                                             uint64_t size, uint64_t align, int32_t usage,
                                             int64_t* dmem_offset) {
	PRINT_NAME();

	if (dmem_offset == nullptr || size == 0 ||
	    (usage != AMM_USAGE_DIRECT && usage != AMM_USAGE_AUTO)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	int64_t allocated = 0;
	int     result = LibKernel::Memory::KernelAllocateDirectMemory(search_start, search_end, size,
	                                                               align, 0, &allocated);
	if (result != OK) {
		return result;
	}

	*dmem_offset = allocated;
	if (usage == AMM_USAGE_AUTO) {
		std::scoped_lock lock(g_amm_auto_pool_mutex);
		g_amm_auto_pool.push_back(AmmAutoPoolRange {static_cast<uint64_t>(allocated), size, 0});
	}

	return OK;
}

static void KYTY_SYSV_ABI AmmGetVirtualAddressRanges(uint64_t* va_start, uint64_t* va_end,
                                                     uint64_t* multimap_va_start,
                                                     uint64_t* multimap_va_end) {
	PRINT_NAME();

	if (va_start != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(va_start), AMM_VA_START);
	}
	if (va_end != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(va_end), AMM_VA_START + AMM_VA_SIZE);
	}
	if (multimap_va_start != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(multimap_va_start),
		                      AMM_VA_START + AMM_VA_SIZE / 2u);
	}
	if (multimap_va_end != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(multimap_va_end),
		                      AMM_VA_START + AMM_VA_SIZE);
	}
}

static int KYTY_SYSV_ABI AmmGetUsageStatsData(AmmUsageStatsData* stats) {
	PRINT_NAME();

	if (stats == nullptr || stats->size_in_bytes > sizeof(AmmUsageStatsData)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	AmmUsageStatsData out {};
	out.size_in_bytes               = stats->size_in_bytes;
	out.num_page_table_pool_entries = 512;
	out.ring_idle_flags             = 0x7;
	const auto write_size           = std::min<uint64_t>(stats->size_in_bytes, sizeof(out));
	return AprShared::WriteGuestBytes(reinterpret_cast<uint64_t>(stats), &out, write_size)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EFAULT;
}

static int KYTY_SYSV_ABI AmmSetPageTablePoolOccupancyNotificationThreshold(uint32_t) {
	PRINT_NAME();

	return OK;
}

static int KYTY_SYSV_ABI AmmSubmitCommandBuffer(void* command_buffer_base, uint32_t, uint32_t) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer_base == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	return ExecuteAprCommandBuffer(reinterpret_cast<uint64_t>(command_buffer_base),
	                               &execution_result, &error_offset);
}

static int KYTY_SYSV_ABI AmmSubmitCommandBufferAndGetId(void* command_buffer_base, uint32_t,
                                                        uint32_t, uint32_t* out_submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer_base == nullptr || out_submission_id == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer_base);
	const auto id                  = AprShared::AllocateSubmissionId(command_buffer_addr, 0);

	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	auto     submit_result =
	    ExecuteAprCommandBuffer(command_buffer_addr, &execution_result, &error_offset);
	if (submit_result != OK) {
		return submit_result;
	}
	AprShared::SetSubmissionResult(id, execution_result, error_offset);

	if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	return OK;
}

static int KYTY_SYSV_ABI AmmSubmitCommandBufferAndGetResult(void* command_buffer_base, uint32_t,
                                                            uint32_t, void* result,
                                                            uint32_t* out_submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	if (command_buffer_base == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer_base);
	const auto id =
	    AprShared::AllocateSubmissionId(command_buffer_addr, reinterpret_cast<uint64_t>(result));

	int32_t  execution_result = OK;
	uint32_t error_offset     = 0;
	auto     submit_result =
	    ExecuteAprCommandBuffer(command_buffer_addr, &execution_result, &error_offset);
	if (submit_result != OK) {
		return submit_result;
	}
	AprShared::SetSubmissionResult(id, execution_result, error_offset);

	if (out_submission_id != nullptr &&
	    !AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	return AprShared::WriteResult(result, execution_result, error_offset);
}

static int KYTY_SYSV_ABI AmmWaitCommandBufferCompletion(uint32_t submission_id) {
	F0Measure::WaitScope f0w_(8, KYTY_F0_RET()); // (esperas: the game thread's read, KYTY_ESPERAS)
	PRINT_NAME();

	AprShared::SubmissionState state {};
	if (!AprShared::CompleteSubmission(submission_id, &state)) {
		return LibKernel::KERNEL_ERROR_ESRCH;
	}

	if (state.result != 0) {
		return AprShared::WriteResult(reinterpret_cast<void*>(state.result), state.execution_result,
		                              state.error_offset);
	}

	return OK;
}

} // namespace Ampr

LIB_DEFINE(InitAmpr_1) {
	LIB_FUNC("8aI7R7WaOlc", Ampr::CommandBufferConstructor);
	LIB_FUNC("a8uLzYY--tM", Ampr::AprCommandBufferConstructor);
	LIB_FUNC("Qs1xtplKo0U", Ampr::AprCommandBufferDestructor);
	LIB_FUNC("GuchCTefuZw", Ampr::CommandBufferDestructor);
	LIB_FUNC("N-FSPA4S3nI", Ampr::CommandBufferSetBuffer);
	LIB_FUNC("baQO9ez2gL4", Ampr::CommandBufferReset);
	LIB_FUNC("ULvXMDz56po", Ampr::CommandBufferClearBuffer);
	LIB_FUNC("VEDMaQmJZng", Ampr::CommandBufferGetType);
	LIB_FUNC("RPCAhx-aabE", Ampr::CommandBufferGetBufferBaseAddress);
	LIB_FUNC("gzndltBEzWc", Ampr::CommandBufferGetNumCommands);
	LIB_FUNC("GmOguNIsuKk", Ampr::CommandBufferConstructNop);
	LIB_FUNC("tNn5WBkta60", Ampr::CommandBufferNop);
	LIB_FUNC("pFQ9UHpO52s", Ampr::CommandBufferNopWithData);
	LIB_FUNC("4UkZbYKVF7c", Ampr::CommandBufferConstructMarker);
	LIB_FUNC("sWbST0oQKsc", Ampr::CommandBufferSetMarkerWithColor);
	LIB_FUNC("4quckD2y7Pg", Ampr::CommandBufferSetMarker);
	LIB_FUNC("f12ObAMEi9A", Ampr::CommandBufferPushMarkerWithColor);
	LIB_FUNC("dXPaz65HNmk", Ampr::CommandBufferPushMarker);
	LIB_FUNC("mv0O8Zg0woU", Ampr::CommandBufferPopMarker);
	LIB_FUNC("DLfoNxTFNVk", Ampr::CommandBufferWaitOnAddress);
	LIB_FUNC("V7GQTEeUfhw", Ampr::CommandBufferWaitOnAddress);
	LIB_FUNC("cQb8Zr8Q0Y0", Ampr::CommandBufferWaitOnCounter);
	LIB_FUNC("j0+3uJMxYJY", Ampr::CommandBufferWriteAddress);
	LIB_FUNC("sJXyWHjP-F8", Ampr::CommandBufferWriteAddressOnCompletion);
	LIB_FUNC("jK+yuYCI7MA", Ampr::CommandBufferWriteCounter);
	LIB_FUNC("3wn42MWTzTs", Ampr::CommandBufferWriteCounterOnCompletion);
	LIB_FUNC("bt3LHR9xjK4", Ampr::CommandBufferWriteAddressFromTimeCounter);
	LIB_FUNC("FI2JD0jAHCs", Ampr::CommandBufferWriteAddressFromTimeCounterOnCompletion);
	LIB_FUNC("t4ExS+SwLjs", Ampr::CommandBufferWriteAddressFromCounter);
	LIB_FUNC("gSF5OsXdfIg", Ampr::CommandBufferWriteAddressFromCounterOnCompletion);
	LIB_FUNC("enZm-6GjWqw", Ampr::CommandBufferWriteAddressFromCounterPair);
	LIB_FUNC("ZLWtNUP6R5E", Ampr::CommandBufferWriteAddressFromCounterPairOnCompletion);
	LIB_FUNC("vWU-odnS+fU", Ampr::MeasureCommandSizeReadFile);
	LIB_FUNC("sSAUCCU1dv4", Ampr::MeasureCommandSizeWriteKernelEventQueue);
	LIB_FUNC("Zi3dBUjgyXI", Ampr::MeasureCommandSizeWriteKernelEventQueue);
	LIB_FUNC("C+IEj+BsAFM", Ampr::MeasureCommandSizeWriteAddressOnCompletion);
	LIB_FUNC("x7SQEXfeovg", Ampr::MeasureCommandSizeWriteAddressFromTimeCounterOnCompletion);
	LIB_FUNC("32AcaTaBPSY", Ampr::MeasureCommandSizeWriteAddressFromCounterOnCompletion);
	LIB_FUNC("vxC58+DRk-U", Ampr::MeasureCommandSizeWriteAddressFromCounterPairOnCompletion);
	LIB_FUNC("4muPEJ-x5N8", Ampr::MeasureCommandSizeWriteCounterOnCompletion);
	LIB_FUNC("0BMj1hgG+kE", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("ClnsFLLLcss", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("4fgtGfXDrFc", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("gAtc79UTt5E", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("JYd9g9L+TmE", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("2Hw8gjMdwSY", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("I-Qm+MEso5c", Ampr::MeasureCommandSizeFixed32);
	LIB_FUNC("6hbai6KIXkk", Ampr::MeasureAmmCommandSizeMap);
	LIB_FUNC("m+fYyX8oFqw", Ampr::MeasureAmmCommandSizeMapWithGpuMaskId);
	LIB_FUNC("ZFDZoN9IbVU", Ampr::MeasureAmmCommandSizeMapDirect);
	LIB_FUNC("KUjtdPZJo5I", Ampr::MeasureAmmCommandSizeMapDirectWithGpuMaskId);
	LIB_FUNC("Ayg6PIon2wA", Ampr::MeasureAmmCommandSizeUnmap);
	LIB_FUNC("NNIZ-FMyz3M", Ampr::MeasureCommandSizeNop);
	LIB_FUNC("Xp85BP3+BBI", Ampr::MeasureCommandSizeNopWithData);
	LIB_FUNC("qesF88X4DRg", Ampr::MeasureCommandSizeReadFileGather);
	LIB_FUNC("7nXGDGMXSqo", Ampr::MeasureCommandSizeReadFileScatter);
	LIB_FUNC("DXmgc5op8Yw", Ampr::MeasureCommandSizeReadFileGatherScatter);
	LIB_FUNC("rddQYXM0CjM", Ampr::MeasureCommandSizePopMarker);
	LIB_FUNC("kdFImtTD0hc", Ampr::MeasureAprCommandSizeMapBegin);
	LIB_FUNC("qvbdJc7bG+s", Ampr::MeasureAprCommandSizeMapDirectBegin);
	LIB_FUNC("iwTNhyaemnw", Ampr::MeasureCommandSizePopMarker);
	LIB_FUNC("tmfr97+ED5I", Ampr::MeasureCommandSizeMarkerWithColor);
	LIB_FUNC("VGkEj4d6-Kg", Ampr::MeasureCommandSizeMarker);
	LIB_FUNC("3OfeY4pzDV0", Ampr::MeasureCommandSizeMarkerWithColor);
	LIB_FUNC("0RdLmAh7WVo", Ampr::MeasureCommandSizeMarker);
	LIB_FUNC("pbnNnahE8vk", Ampr::MeasureCommandSizePopMarker);
	LIB_FUNC("tZDDEo2tE5k", Ampr::CommandBufferGetSize);
	LIB_FUNC("GnxKOHEawhk", Ampr::CommandBufferGetCurrentOffset);
	LIB_FUNC("H896Pt-yB4I", Ampr::CommandBufferWriteKernelEventQueue);
	LIB_FUNC("o67gODLFpls", Ampr::CommandBufferWriteKernelEventQueue);
	LIB_FUNC("mQ16-QdKv7k", Ampr::AprCommandBufferReadFile);
	LIB_FUNC("mZSbNJVJpV8", Ampr::AprCommandBufferReadFileGather);
	LIB_FUNC("Jg-AgkdJHkk", Ampr::AprCommandBufferReadFileScatter);
	LIB_FUNC("BVmR1H8l+XI", Ampr::AprCommandBufferReadFileGatherScatter);
	LIB_FUNC("YPxkUDhgoNI", Ampr::AprCommandBufferResetGatherScatterState);
	LIB_FUNC("Eul7AGEpjLo", Ampr::AprCommandBufferMapBegin);
	LIB_FUNC("bFEs0Gs6D2A", Ampr::AprCommandBufferMapDirectBegin);
	LIB_FUNC("X169CE6G3Y4", Ampr::AprCommandBufferMapEnd);
	LIB_FUNC("Q07J7XpvhrU", Ampr::AmmGiveDirectMemory);
	LIB_FUNC("wkQR9+xTFKY", Ampr::AmmGetVirtualAddressRanges);
	LIB_FUNC("KqiWXLgCVe0", Ampr::AmmGetUsageStatsData);
	LIB_FUNC("touqMEt6qXQ", Ampr::AmmSetPageTablePoolOccupancyNotificationThreshold);
	LIB_FUNC("EDq5bqCqYpA", Ampr::AmmCommandBufferConstructor);
	LIB_FUNC("pvUFDOHilnE", Ampr::AmmCommandBufferDestructor);
	LIB_FUNC("JEVYGhDc97M", Ampr::AmmCommandBufferMap);
	LIB_FUNC("ojBkmG7+CgE", Ampr::AmmCommandBufferMapWithGpuMaskId);
	LIB_FUNC("8TBE+9XCZbI", Ampr::AmmCommandBufferMapDirect);
	LIB_FUNC("kOfZlhbVAkc", Ampr::AmmCommandBufferMapDirectWithGpuMaskId);
	LIB_FUNC("M-VFI2DJWQA", Ampr::AmmCommandBufferUnmap);
	LIB_FUNC("lwS-7y3jcBI", Ampr::AmmSubmitCommandBuffer);
	LIB_FUNC("NnKhlMJtIsI", Ampr::AmmSubmitCommandBufferAndGetId);
	LIB_FUNC("OJf3vCckPAM", Ampr::AmmSubmitCommandBufferAndGetResult);
	LIB_FUNC("HXymib4T8gc", Ampr::AmmWaitCommandBufferCompletion);
}

} // namespace LibAmpr

} // namespace Libs
