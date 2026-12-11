#include "common/abi.h"
#include "common/dateTime.h"
#include "common/file.h"
#include "common/floorStats.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "common/timer.h"
#include "common/threads.h"
#include "kernel/eventQueue.h"
#include "kernel/fileSystem.h"
#include "kernel/memory.h"
#include "kernel/pthread.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "loader/symbolDatabase.h"

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#define WIN32_LEAN_AND_MEAN
#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <memory>
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <condition_variable>
#include <cinttypes>
#include <cstring>
#include <deque>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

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
	bool     done             = false;
};

struct ResolvedPathInfo {
	int         result    = OK;
	uint32_t    file_id   = 0xffffffffu;
	uint64_t    file_size = 0;
	bool        is_dir    = false;
	std::string host_path;
};

static std::mutex                                        g_mutex;
static uint32_t                                          g_next_submission_id = 1;
static std::unordered_map<uint32_t, SubmissionState>     g_submissions;
static std::condition_variable                           g_submissions_done;
static std::unordered_map<uint32_t, std::string>         g_files;
static std::unordered_map<uint32_t, uint64_t>            g_file_sizes;
static std::unordered_map<std::string, ResolvedPathInfo> g_resolved_paths;

static bool IsValidGuestRange(uint64_t addr, uint64_t size, bool write = false) {
	(void)write;
	if (size == 0) {
		return true;
	}
	return addr != 0 && addr <= std::numeric_limits<uint64_t>::max() - size;
}

// The kernel's table of guest mappings answers with one lookup. Asking the host (VirtualQuery) took
// one call per host region, and the memory tracker's per-page protections split the game's buffers
// into thousands of regions: the check was ~90 % of the file reader's time while the title loaded.
static bool IsGuestRangeCommitted(uint64_t addr, uint64_t size) {
	return LibKernel::Memory::IsCommittedRange(addr, size);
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

static uint32_t ComputeFileId(const char* guest_path) {
	uint32_t hash = 2166136261u;
	for (auto* p = reinterpret_cast<const uint8_t*>(guest_path); p != nullptr && *p != 0; ++p) {
		hash ^= *p;
		hash *= 16777619u;
	}
	return hash & static_cast<uint32_t>(std::numeric_limits<int32_t>::max());
}

static bool CopyStringToOutput(const std::string& str, char* out, size_t out_size) {
	if (str.empty() || str.size() + 1 > out_size) {
		return false;
	}

	std::memcpy(out, str.c_str(), str.size() + 1);
	return true;
}

static bool ReadGuestCString(uint64_t addr, char* out, size_t out_size) {
	if (out == nullptr || out_size == 0 || addr == 0) {
		return false;
	}

	const auto  max_len = static_cast<uint64_t>(out_size - 1);
	const auto* src     = reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
	for (uint64_t pos = 0; pos < max_len; pos++) {
		if (addr > std::numeric_limits<uint64_t>::max() - pos) {
			out[pos] = '\0';
			return false;
		}
		if ((pos == 0 || ((addr + pos) & 0xfffu) == 0) && !IsGuestRangeCommitted(addr + pos, 1)) {
			out[pos] = '\0';
			return false;
		}

		const auto ch = src[pos];
		out[pos]      = ch;
		if (ch == '\0') {
			return pos != 0;
		}
	}

	out[max_len] = '\0';
	return false;
}

static bool ReadGuestWideCString(uint64_t addr, char* out, size_t out_size) {
	if (out == nullptr || out_size == 0 || addr == 0) {
		return false;
	}

	std::array<char16_t, 1024> tmp {};
	const auto                 max_len = std::min<uint64_t>(tmp.size() - 1, out_size - 1);
	const auto*                src = reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
	for (uint64_t pos = 0; pos < max_len; pos++) {
		if (pos > (std::numeric_limits<uint64_t>::max() - addr) / sizeof(char16_t)) {
			return false;
		}
		const auto at = addr + pos * sizeof(char16_t);
		if ((pos == 0 || (at & 0xfffu) < sizeof(char16_t)) &&
		    !IsGuestRangeCommitted(at, sizeof(char16_t))) {
			return false;
		}

		char16_t ch = 0;
		std::memcpy(&ch, src + pos * sizeof(char16_t), sizeof(ch));
		tmp[static_cast<size_t>(pos)] = ch;
		if (ch == u'\0') {
			return pos != 0 && CopyStringToOutput(Common::Utf16ToUtf8(tmp.data()), out, out_size);
		}
	}

	return false;
}

// A UTF-16 path read as 8-bit text stops after its first character. The UTF-16 reading counts
// only when it is longer and all ASCII (every high byte zero): an 8-bit "/" followed by other text
// reads as non-ASCII code units.
static bool IsWidePathReading(const char* wide, size_t narrow_len) {
	const auto len = std::strlen(wide);
	return len > narrow_len &&
	       std::all_of(wide, wide + len, [](char ch) { return static_cast<unsigned char>(ch) < 0x80; });
}

static bool ReadGuestPathText(uint64_t addr, char* out, size_t out_size) {
	std::array<char, 1024> narrow {};
	if (ReadGuestCString(addr, narrow.data(), std::min(narrow.size(), out_size))) {
		const auto narrow_len = std::strlen(narrow.data());
		if (narrow_len > 1 || !ReadGuestWideCString(addr, out, out_size) ||
		    !IsWidePathReading(out, narrow_len)) {
			std::memcpy(out, narrow.data(), narrow_len + 1);
		}
		return true;
	}

	if (ReadGuestWideCString(addr, out, out_size)) {
		return true;
	}
	return false;
}

// Like ReadGuestPathText, but an empty prefix is valid: the paths are then used as they are.
static bool ReadGuestPrefix(uint64_t addr, char* out, size_t out_size) {
	if (out != nullptr && out_size != 0 && addr != 0 && IsGuestRangeCommitted(addr, 1) &&
	    *reinterpret_cast<const char*>(static_cast<uintptr_t>(addr)) == '\0') {
		out[0] = '\0';
		return true;
	}
	return ReadGuestPathText(addr, out, out_size);
}

static bool ReadPathPointer(uint64_t pointer_addr, char* out, size_t out_size) {
	uint64_t path_addr = 0;
	if (!ReadGuest(pointer_addr, &path_addr)) {
		return false;
	}
	if (path_addr == 0) {
		return false;
	}
	if (ReadGuestPathText(path_addr, out, out_size)) {
		return true;
	}
	return false;
}

static bool ResolvePathFromList(uint64_t path_list, uint64_t index, char* out, size_t out_size) {
	if (ReadPathPointer(path_list + index * sizeof(uint64_t), out, out_size)) {
		return true;
	}
	if (index != 0) {
		return false;
	}
	if (ReadGuestPathText(path_list, out, out_size)) {
		return true;
	}
	for (uint64_t offset = 0; offset < 0x40; offset += sizeof(uint64_t)) {
		if (ReadPathPointer(path_list + offset, out, out_size)) {
			return true;
		}
	}
	return false;
}

static void RegisterHostPathLocked(uint32_t file_id, const std::string& host_path,
                                   uint64_t file_size, bool is_dir) {
	g_files[file_id]      = host_path;
	g_file_sizes[file_id] = is_dir ? 0 : file_size;
}

static void RegisterHostPath(uint32_t file_id, const std::string& host_path, uint64_t file_size,
                             bool is_dir) {
	std::scoped_lock lock(g_mutex);
	RegisterHostPathLocked(file_id, host_path, file_size, is_dir);
}

static bool TryGetHostPath(uint32_t file_id, std::string* out) {
	std::scoped_lock lock(g_mutex);
	const auto       it = g_files.find(file_id);
	if (it == g_files.end()) {
		return false;
	}
	*out = it->second;
	return true;
}

static bool TryGetHostFileSize(uint32_t file_id, uint64_t* out) {
	std::scoped_lock lock(g_mutex);
	const auto       it = g_file_sizes.find(file_id);
	if (it == g_file_sizes.end()) {
		return false;
	}
	*out = it->second;
	return true;
}

static int GetHostPathStat(const std::string& host_path, LibKernel::FileSystem::FileStat* st) {
	if (st == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const bool is_dir  = Common::File::IsDirectoryExisting(host_path);
	const bool is_file = Common::File::IsFileExisting(host_path);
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
		stat.st_size    = static_cast<int64_t>(Common::File::Size(host_path));
		stat.st_blksize = 512;
		stat.st_blocks  = (stat.st_size + 511) / 512;

		Common::File::GetLastAccessAndWriteTimeUTC(host_path, &at, &wt);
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

static bool JoinPrefixPath(const char* prefix, const char* path, char* out, size_t out_size) {
	if (path == nullptr || out == nullptr || out_size == 0) {
		return false;
	}

	if (prefix == nullptr || prefix[0] == '\0') {
		std::strncpy(out, path, out_size - 1);
		out[out_size - 1] = '\0';
		return true;
	}

	// The SDK concatenates prefix and path as they are ("/app0/" + "test1.dat"): no separator.
	const auto prefix_len = std::strlen(prefix);
	const auto path_len   = std::strlen(path);
	const auto total_len  = prefix_len + path_len;
	if (total_len + 1u > out_size) {
		return false;
	}

	std::memcpy(out, prefix, prefix_len);
	std::memcpy(out + prefix_len, path, path_len);
	out[total_len] = '\0';
	return true;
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
		const auto       it = g_resolved_paths.find(path);
		if (it != g_resolved_paths.end()) {
			info  = it->second;
			found = true;
		}
	}

	if (!found) {
		const auto real_path = LibKernel::FileSystem::GetRealFilename(path);
		info.file_id         = AprShared::ComputeFileId(guest_path);
		info.host_path       = Common::PathToString(real_path);

		if (Common::File::IsDirectoryExisting(real_path)) {
			info.is_dir    = true;
			info.file_size = 0x10000;
		} else if (Common::File::IsFileExisting(real_path)) {
			info.file_size = Common::File::Size(real_path);
		} else {
			info.result = LibKernel::KERNEL_ERROR_ENOENT;
		}

		bool log_missing = false;
		{
			std::scoped_lock lock(g_mutex);
			auto [it, inserted] = g_resolved_paths.emplace(path, info);
			if (!inserted) {
				info = it->second;
			} else if (info.result == OK) {
				RegisterHostPathLocked(info.file_id, info.host_path, info.file_size, info.is_dir);
			} else if (info.result == LibKernel::KERNEL_ERROR_ENOENT) {
				log_missing = true;
			}
		}
		if (log_missing) {
			static const bool log_io_fail = std::getenv("KYTY_LOG_IO_FAIL") != nullptr;
			if (log_io_fail) {
				std::fprintf(stderr, "[io-fail] apr-resolve %s -> %s\n", guest_path,
				             info.host_path.c_str());
			}
			LOGF("\tAPR resolve missing path: %s -> %s\n", guest_path, info.host_path.c_str());
		}
	} else if (info.result == OK) {
		AprShared::RegisterHostPath(info.file_id, info.host_path, info.file_size, info.is_dir);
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

static int ResolvePathsCommon(const void* path_list, uint64_t count, uint32_t* ids, uint64_t* sizes,
                              uint32_t* error_index, const char* prefix, int* results) {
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

	const auto path_list_addr = reinterpret_cast<uint64_t>(path_list);
	bool       any_error      = false;
	int        first_error    = OK;
	uint32_t   success_count  = 0;
	for (uint64_t i = 0; i < count; i++) {
		char guest_path[1024] {};
		char resolved_path[2048] {};
		int  result = OK;
		if (!AprShared::ResolvePathFromList(path_list_addr, i, guest_path, sizeof(guest_path)) ||
		    !JoinPrefixPath(prefix, guest_path, resolved_path, sizeof(resolved_path))) {
			result = LibKernel::KERNEL_ERROR_EFAULT;
		} else {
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
			if (!any_error) {
				any_error   = true;
				first_error = result;
			}
			if (results == nullptr) {
				return result;
			}
		}
	}

	return results != nullptr ? static_cast<int>(success_count) : (any_error ? first_error : OK);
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
	g_submissions_done.notify_all();
	auto it = g_submissions.find(submission_id);
	if (it != g_submissions.end()) {
		it->second.done             = true;
		it->second.execution_result = execution_result;
		it->second.error_offset     = error_offset;
	}
}

// Blocks until the engine has run the submission, then retires it.
static void DiscardSubmission(uint32_t submission_id) {
	std::scoped_lock lock(g_mutex);
	g_submissions.erase(submission_id);
	g_submissions_done.notify_all();
}

static bool CompleteSubmission(uint32_t submission_id, SubmissionState* state) {
	std::unique_lock lock(g_mutex);
	auto             it = g_submissions.find(submission_id);
	if (it == g_submissions.end()) {
		return false;
	}
	g_submissions_done.wait(lock, [&] {
		it = g_submissions.find(submission_id);
		return it == g_submissions.end() || it->second.done;
	});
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
// Queues the command buffer on the APR or AMM engine and returns at once; the engine runs
// it in order and retires submission_id (0 for an anonymous submit) when done.
static int EnqueueCommandBuffer(uint64_t command_buffer, bool amm_engine, uint32_t priority,
                                uint32_t submission_id, uint64_t result_address);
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

static int KYTY_SYSV_ABI ResolveFilepathsToIds(const void* path_list, uint32_t count, uint32_t* ids,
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

	if (Common::File::IsDirectoryExisting(host_path)) {
		*size = 0;
		return OK;
	}
	if (!Common::File::IsFileExisting(host_path)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_ENOENT);
	}

	*size = Common::File::Size(host_path);
	return OK;
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsAndFileSizes(const void* path_list, uint32_t count,
                                                           uint32_t* ids, uint64_t* sizes,
                                                           uint32_t* error_index) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, error_index, nullptr, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIds(const char* prefix, const void* path_list,
                                                         uint32_t count, uint32_t* ids,
                                                         uint32_t* error_index) {
	PRINT_NAME();

	char prefix_buf[1024] {};
	if (prefix != nullptr && !AprShared::ReadGuestPrefix(reinterpret_cast<uint64_t>(prefix),
	                                                       prefix_buf, sizeof(prefix_buf))) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}
	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, nullptr,
	                                                         error_index, prefix_buf, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsAndFileSizes(const char* prefix,
                                                                     const void* path_list,
                                                                     uint32_t count, uint32_t* ids,
                                                                     uint64_t* sizes,
                                                                     uint32_t* error_index) {
	PRINT_NAME();

	char prefix_buf[1024] {};
	if (prefix != nullptr && !AprShared::ReadGuestPrefix(reinterpret_cast<uint64_t>(prefix),
	                                                       prefix_buf, sizeof(prefix_buf))) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}
	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, sizes,
	                                                         error_index, prefix_buf, nullptr));
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsForEach(const void* path_list, uint32_t count,
                                                      uint32_t* ids, int* results) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, nullptr, nullptr, nullptr, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsToIdsAndFileSizesForEach(const void* path_list,
                                                                  uint32_t count, uint32_t* ids,
                                                                  uint64_t* sizes, int* results) {
	PRINT_NAME();

	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, nullptr, nullptr, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsForEach(const char* prefix,
                                                                const void* path_list,
                                                                uint32_t count, uint32_t* ids,
                                                                int* results) {
	PRINT_NAME();

	char prefix_buf[1024] {};
	if (prefix != nullptr && !AprShared::ReadGuestPrefix(reinterpret_cast<uint64_t>(prefix),
	                                                       prefix_buf, sizeof(prefix_buf))) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}
	return KernelSyscallResult(AprShared::ResolvePathsCommon(path_list, count, ids, nullptr,
	                                                         nullptr, prefix_buf, results));
}

static int KYTY_SYSV_ABI ResolveFilepathsWithPrefixToIdsAndFileSizesForEach(
    const char* prefix, const void* path_list, uint32_t count, uint32_t* ids, uint64_t* sizes,
    int* results) {
	PRINT_NAME();

	char prefix_buf[1024] {};
	if (prefix != nullptr && !AprShared::ReadGuestPrefix(reinterpret_cast<uint64_t>(prefix),
	                                                       prefix_buf, sizeof(prefix_buf))) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}
	return KernelSyscallResult(
	    AprShared::ResolvePathsCommon(path_list, count, ids, sizes, nullptr, prefix_buf, results));
}

static int KYTY_SYSV_ABI SubmitCommandBufferAndGetResult(void* command_buffer, uint64_t priority,
                                                         void*     result,
                                                         uint32_t* out_submission_id) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	const auto id =
	    AprShared::AllocateSubmissionId(command_buffer_addr, reinterpret_cast<uint64_t>(result));

	const auto submit_result = LibAmpr::Ampr::EnqueueCommandBuffer(
	    command_buffer_addr, false, static_cast<uint32_t>(priority), id,
	    reinterpret_cast<uint64_t>(result));
	if (submit_result != OK) {
		AprShared::DiscardSubmission(id);
		return KernelSyscallResult(submit_result);
	}

	if (out_submission_id != nullptr) {
		if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
			return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
		}
	}

	return OK;
}

static int KYTY_SYSV_ABI SubmitCommandBuffer(void* command_buffer, uint64_t priority) {
	PRINT_NAME();

	if (command_buffer == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	return KernelSyscallResult(LibAmpr::Ampr::EnqueueCommandBuffer(
	    reinterpret_cast<uint64_t>(command_buffer), false, static_cast<uint32_t>(priority), 0, 0));
}

static int KYTY_SYSV_ABI SubmitCommandBufferAndGetId(void* command_buffer, uint64_t priority,
                                                     uint32_t* out_submission_id) {
	PRINT_NAME();

	if (command_buffer == nullptr || out_submission_id == nullptr) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EINVAL);
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer);
	const auto id                  = AprShared::AllocateSubmissionId(command_buffer_addr, 0);

	const auto submit_result = LibAmpr::Ampr::EnqueueCommandBuffer(
	    command_buffer_addr, false, static_cast<uint32_t>(priority), id, 0);
	if (submit_result != OK) {
		AprShared::DiscardSubmission(id);
		return KernelSyscallResult(submit_result);
	}

	if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return KernelSyscallResult(LibKernel::KERNEL_ERROR_EFAULT);
	}

	return OK;
}

static int KYTY_SYSV_ABI WaitCommandBuffer(uint32_t submission_id) {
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
constexpr uint64_t APR_MAX_READ_LENGTH           = 0x0000000100000000ull;
constexpr uint64_t APR_MAX_FILE_OFFSET           = 0x0000010000000000ull;
constexpr uint64_t APR_MAX_APP_ADDRESS           = 0x0000f00000000000ull;
constexpr uint64_t APR_HOST_READ_CHUNK_SIZE      = 4 * 1024 * 1024;
constexpr uint32_t APR_TYPE_GATHER_SCATTER_VALID = 0x00010000;
constexpr uint32_t APR_TYPE_MAP_ACTIVE           = 0x00020000;

constexpr uint32_t AMPR_WAIT_COMPARE_EQUAL                         = 0;
constexpr uint32_t AMPR_WAIT_COMPARE_GREATER_THAN_UNSIGNED         = 1;
constexpr uint32_t AMPR_WAIT_COMPARE_LESS_THAN_UNSIGNED            = 2;
constexpr uint32_t AMPR_WAIT_COMPARE_NOT_EQUAL                     = 3;
constexpr uint32_t AMPR_WAIT_COMPARE_GREATER_THAN_OR_EQUAL_WRAPPED = 4;
constexpr uint32_t AMPR_WAIT_COMPARE_GREATER_THAN_SIGNED           = 5;
constexpr uint32_t AMPR_WAIT_COMPARE_LESS_THAN_SIGNED              = 6;

// CounterAccessSizeAndOffset: 8-byte pair, whole counter, or a 2/1-byte slice at an offset.
constexpr uint8_t AMPR_COUNTER_ACCESS_SIZE_8          = 0;
constexpr uint8_t AMPR_COUNTER_ACCESS_SIZE_4          = 1;
constexpr uint8_t AMPR_COUNTER_ACCESS_SIZE_2_OFFSET_0 = 2;
constexpr uint8_t AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_0 = 4;
constexpr uint8_t AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_3 = 7;

constexpr uint8_t AMPR_WRITE_COUNTER_STORE                 = 0;
constexpr uint8_t AMPR_WRITE_COUNTER_ATOMIC_OR             = 1;
constexpr uint8_t AMPR_WRITE_COUNTER_ATOMIC_AND_COMPLEMENT = 2;
constexpr uint8_t AMPR_WRITE_COUNTER_ATOMIC_XOR            = 3;
constexpr uint8_t AMPR_WRITE_COUNTER_ATOMIC_ADD            = 4;

constexpr uint8_t AMPR_WAIT_ON_COUNTER_MASK_DISABLED = 0;
constexpr uint8_t AMPR_WAIT_ON_COUNTER_MASK_AND      = 1;

// The AMPR unit has a bank of 4-byte counters, addressed by an 8-bit index, that APR and AMM
// submissions share: one engine's writeCounterOnCompletion is what the other engine's
// waitOnCounter observes.
constexpr size_t AMPR_NUM_COUNTERS = 256;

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
	struct WaitAddressCommand {
		uint64_t record_offset = 0;
		uint64_t address       = 0;
		uint64_t ref_value     = 0;
		uint32_t compare       = 0;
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
		// v400: run ahead of its ring for a guest access that needed it (AmmResolveQueuedMap);
		// the ring skips it.
		bool           applied_early = false;
	};
	enum class CounterCommandKind : uint32_t {
		Write,
		Wait,
		WriteAddressFromCounter,
		WriteAddressFromCounterPair,
	};
	struct CounterCommand {
		uint64_t           record_offset = 0;
		CounterCommandKind kind          = CounterCommandKind::Write;
		uint8_t            index         = 0;
		uint8_t            access        = AMPR_COUNTER_ACCESS_SIZE_4;
		uint8_t            op            = 0; // WriteCounterOperation or WaitCompare
		uint8_t            mask_op       = AMPR_WAIT_ON_COUNTER_MASK_DISABLED;
		uint64_t           value         = 0; // write value or wait reference
		uint64_t           mask          = 0;
		uint64_t           address       = 0;
	};
	std::vector<ReadFileCommand>     read_file_commands;
	std::vector<KernelEventCommand>  kernel_event_commands;
	std::vector<WriteAddressCommand> write_address_commands;
	std::vector<WaitAddressCommand>  wait_address_commands;
	std::vector<AmmMapCommand>       amm_map_commands;
	std::vector<CounterCommand>      counter_commands;
	bool                             gather_scatter_valid       = false;
	uint32_t                         gather_scatter_file_id     = 0;
	uint64_t                         gather_scatter_destination = 0;
	uint64_t                         gather_scatter_file_offset = 0;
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
using CommandBufferIterator = std::unordered_map<uint64_t, CommandBufferState>::iterator;

static bool HasQueuedCommands(const CommandBufferState& state) {
	return !state.read_file_commands.empty() || !state.kernel_event_commands.empty() ||
	       !state.write_address_commands.empty() || !state.wait_address_commands.empty() ||
	       !state.amm_map_commands.empty() || !state.counter_commands.empty();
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
	state.wait_address_commands.clear();
	state.amm_map_commands.clear();
	state.counter_commands.clear();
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

static bool AppendWaitAddressRecord(uint64_t command_buffer, uint64_t address, uint64_t ref_value,
                                    uint32_t compare, uint64_t record_size = 0x20) {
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
	state.wait_address_commands.push_back({record_offset, address, ref_value, compare});
	return CommitCommandBufferRecord(command_buffer, &state, record_size);
}

struct CounterAccess {
	uint32_t byte_offset = 0;
	uint32_t bytes       = 0;
};

static std::mutex              g_counter_mutex;
static std::condition_variable g_counter_cv;
alignas(8) static uint8_t      g_counters[AMPR_NUM_COUNTERS * sizeof(uint32_t)] = {};

static bool DecodeCounterAccess(uint8_t index, uint8_t access, CounterAccess* out) {
	const uint32_t base = static_cast<uint32_t>(index) * sizeof(uint32_t);
	switch (access) {
		case AMPR_COUNTER_ACCESS_SIZE_8:
			if ((index & 1u) != 0) {
				return false;
			}
			*out = {base, 8};
			return true;
		case AMPR_COUNTER_ACCESS_SIZE_4: *out = {base, 4}; return true;
		case AMPR_COUNTER_ACCESS_SIZE_2_OFFSET_0:
		case AMPR_COUNTER_ACCESS_SIZE_2_OFFSET_0 + 1:
			*out = {base + (access - AMPR_COUNTER_ACCESS_SIZE_2_OFFSET_0) * 2u, 2};
			return true;
		case AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_0:
		case AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_0 + 1:
		case AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_0 + 2:
		case AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_3:
			*out = {base + (access - AMPR_COUNTER_ACCESS_SIZE_1_OFFSET_0), 1};
			return true;
		default: return false;
	}
}

static uint64_t CounterValueMask(uint32_t bytes) {
	return bytes >= 8 ? ~uint64_t {0} : (uint64_t {1} << (bytes * 8u)) - 1u;
}

static uint64_t ReadCounterLocked(const CounterAccess& access) {
	uint64_t value = 0;
	std::memcpy(&value, g_counters + access.byte_offset, access.bytes);
	return value;
}

static void WriteCounterLocked(const CounterAccess& access, uint64_t value) {
	std::memcpy(g_counters + access.byte_offset, &value, access.bytes);
}

// WaitCompare semantics at the width of the value read; the wrapped and signed forms sign-extend
// from that width.
static bool AmprWaitSatisfied(uint64_t observed, uint64_t ref, uint32_t compare, uint32_t bytes) {
	const auto mask = CounterValueMask(bytes);
	const auto bits = bytes * 8u;
	observed &= mask;
	ref &= mask;
	const auto sign_extend = [bits](uint64_t v) {
		return bits >= 64 ? static_cast<int64_t>(v)
		                  : (static_cast<int64_t>(v << (64u - bits)) >> (64u - bits));
	};
	switch (compare) {
		case AMPR_WAIT_COMPARE_EQUAL: return observed == ref;
		case AMPR_WAIT_COMPARE_GREATER_THAN_UNSIGNED: return observed > ref;
		case AMPR_WAIT_COMPARE_LESS_THAN_UNSIGNED: return observed < ref;
		case AMPR_WAIT_COMPARE_NOT_EQUAL: return observed != ref;
		case AMPR_WAIT_COMPARE_GREATER_THAN_OR_EQUAL_WRAPPED:
			return sign_extend((observed - ref) & mask) >= 0;
		case AMPR_WAIT_COMPARE_GREATER_THAN_SIGNED: return sign_extend(observed) > sign_extend(ref);
		case AMPR_WAIT_COMPARE_LESS_THAN_SIGNED: return sign_extend(observed) < sign_extend(ref);
		default: return true;
	}
}

static bool AppendCounterRecord(uint64_t                                  command_buffer,
                                const CommandBufferState::CounterCommand& cmd,
                                uint64_t                                  record_size = 0x20) {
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
	std::memset(reinterpret_cast<void*>(state.buffer + state.write_offset), 0,
	            static_cast<size_t>(record_size));
	state.counter_commands.push_back(record);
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

static int ExecuteAmmMapCommand(const CommandBufferState::AmmMapCommand& command) {
	if (!ValidateAmmMapArgs(command.va, command.size)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	if (command.kind == AmmCommandKind::MapAuto) {
		return LibKernel::Memory::MapAutomaticMemory(command.va, command.size, command.type,
		                                             NormalizeAmmProtection(command.prot));
	}

	void* addr = reinterpret_cast<void*>(command.va);
	return LibKernel::Memory::KernelMapDirectMemory2(
	    &addr, command.size, command.type, NormalizeAmmProtection(command.prot), AMM_MAP_FIXED,
	    static_cast<int64_t>(command.dmem_offset), AMM_PAGE_SIZE);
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

// Diagnostics on the game's own file reads (stderr, so they survive the chain's silenced LOGF):
//   KYTY_LOG_APR_PATHS=1  -> "[apr-path] <host path>" once per file, on its first read
//   KYTY_APR_GREP=<hex>[/<hex>...] -> "[apr-grep] p<i> <host path> off=<file offset>" when a read
//                             buffer contains the byte pattern (up to 8 hits per pattern per file)
namespace AprDiag {
struct Pattern {
	std::vector<uint8_t> bytes;
};
static std::mutex                          g_mutex;
static std::set<std::string>               g_paths_seen;
static std::map<std::string, uint32_t>     g_grep_hits;
static std::vector<Pattern>                g_patterns;
static bool                                g_log_paths = false;
static bool                                g_init      = false;
static uint32_t                            g_max_hits  = 8;   // KYTY_APR_GREP_MAX
static uint64_t                            g_context   = 0;   // KYTY_APR_GREP_CONTEXT (bytes)

static void Init() {
	g_log_paths = std::getenv("KYTY_LOG_APR_PATHS") != nullptr;
	if (const char* v = std::getenv("KYTY_APR_GREP_MAX"); v != nullptr) {
		g_max_hits = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
	}
	if (const char* v = std::getenv("KYTY_APR_GREP_CONTEXT"); v != nullptr) {
		g_context = std::strtoull(v, nullptr, 10);
	}
	if (const char* spec = std::getenv("KYTY_APR_GREP"); spec != nullptr) {
		std::string text(spec);
		size_t      start = 0;
		while (start <= text.size()) {
			auto end = text.find('/', start);
			if (end == std::string::npos) {
				end = text.size();
			}
			const auto hex = text.substr(start, end - start);
			Pattern    pattern;
			for (size_t i = 0; i + 1 < hex.size(); i += 2) {
				pattern.bytes.push_back(
				    static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
			}
			if (!pattern.bytes.empty()) {
				g_patterns.push_back(std::move(pattern));
			}
			start = end + 1;
		}
	}
	g_init = true;
}

static void OnRead(const std::string& host_path, uint64_t file_offset, uint64_t destination,
                   uint64_t bytes_read) {
	std::scoped_lock lock(g_mutex);
	if (!g_init) {
		Init();
	}
	if (g_log_paths && g_paths_seen.insert(host_path).second) {
		std::fprintf(stderr, "[apr-path] %s\n", host_path.c_str());
	}
	if (g_patterns.empty() || bytes_read == 0 || destination == 0) {
		return;
	}
	const auto* data = reinterpret_cast<const uint8_t*>(destination);
	for (size_t p = 0; p < g_patterns.size(); p++) {
		const auto& bytes = g_patterns[p].bytes;
		if (bytes.size() > bytes_read) {
			continue;
		}
		const auto key = host_path + "#" + std::to_string(p);
		for (uint64_t at = 0; at + bytes.size() <= bytes_read; at++) {
			if (data[at] == bytes[0] && std::memcmp(data + at, bytes.data(), bytes.size()) == 0) {
				auto& hits = g_grep_hits[key];
				if (hits++ < g_max_hits) {
					std::fprintf(stderr, "[apr-grep] p%zu %s off=0x%llx\n", p, host_path.c_str(),
					             static_cast<unsigned long long>(file_offset + at));
					if (g_context > 0) {
						// hex + ascii of the bytes around the hit (clipped to the read buffer)
						const uint64_t from = at > g_context ? at - g_context : 0;
						const uint64_t to   = std::min<uint64_t>(bytes_read, at + bytes.size() + g_context);
						for (uint64_t row = from & ~15ull; row < to; row += 16) {
							char line[160];
							int  n = std::snprintf(line, sizeof(line), "[apr-ctx] %08llx ",
							                       static_cast<unsigned long long>(file_offset + row));
							for (uint64_t c = row; c < row + 16; c++) {
								n += std::snprintf(line + n, sizeof(line) - n, c >= from && c < to ? "%02x " : "   ",
								                   c >= from && c < to ? data[c] : 0);
							}
							n += std::snprintf(line + n, sizeof(line) - n, " ");
							for (uint64_t c = row; c < row + 16; c++) {
								const auto ch = (c >= from && c < to) ? data[c] : ' ';
								n += std::snprintf(line + n, sizeof(line) - n, "%c", (ch >= 0x20 && ch < 0x7f) ? ch : '.');
							}
							std::fprintf(stderr, "%s\n", line);
						}
					}
				}
				at += bytes.size() - 1;
			}
		}
	}
	std::fflush(stderr);
}
} // namespace AprDiag

static int ExecuteCommandBufferState(const CommandBufferState& state, bool amm_engine,
                                     int32_t* execution_result, uint32_t* error_offset);

// Diagnostics: AMM maps queued behind other work in their ring (not yet executed), and the
// recently executed ones, for the report of a guest fault in extended memory.
struct QueuedAmmMaps {
	uint64_t                                   token     = 0;
	uint32_t                                   priority  = 0;
	uint64_t                                   queued_us = 0;
	uint64_t                                   done_us   = 0;
	const char*                                why       = "";
	std::vector<std::pair<uint64_t, uint64_t>> ranges; // va, size
};
static std::mutex                g_amm_diag_mutex;
static std::vector<QueuedAmmMaps> g_amm_queued;
static std::deque<QueuedAmmMaps>  g_amm_done;
static std::atomic<uint64_t>     g_amm_token {0};

// The wait each ring's running batch is in now (address or counter), for the fault report.
struct CurrentWait {
	const char* engine   = nullptr;
	bool        counter  = false;
	uint64_t    target   = 0; // address or counter index
	uint64_t    ref      = 0;
	uint32_t    compare  = 0;
	uint64_t    since_us = 0;
	size_t      maps_behind_in_batch = 0;
};
static std::vector<CurrentWait> g_current_waits;
thread_local const char*         t_ampr_engine = "inline";

static uint64_t AmmDiagMicros() {
	static const auto start = std::chrono::steady_clock::now();
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
	                                 std::chrono::steady_clock::now() - start)
	                                 .count());
}

static uint64_t AmmDiagQueue(const CommandBufferState& state, uint32_t priority, const char* why) {
	if (state.amm_map_commands.empty()) {
		return 0;
	}
	QueuedAmmMaps entry;
	entry.token     = ++g_amm_token;
	entry.priority  = priority;
	entry.queued_us = AmmDiagMicros();
	entry.why       = why;
	for (const auto& map: state.amm_map_commands) {
		entry.ranges.emplace_back(map.va, map.size);
	}
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1) < 32) {
		std::fprintf(stderr, "[amm-queued] p%u %zu maps first=0x%016" PRIx64 "+0x%" PRIx64 " (%s)\n",
		             priority, entry.ranges.size(), entry.ranges.front().first,
		             entry.ranges.front().second, why);
	}
	const auto token = entry.token;
	std::scoped_lock lock(g_amm_diag_mutex);
	g_amm_queued.push_back(std::move(entry));
	return token;
}

static void AmmDiagDone(uint64_t token) {
	if (token == 0) {
		return;
	}
	std::scoped_lock lock(g_amm_diag_mutex);
	for (auto it = g_amm_queued.begin(); it != g_amm_queued.end(); ++it) {
		if (it->token == token) {
			it->done_us = AmmDiagMicros();
			g_amm_done.push_back(std::move(*it));
			if (g_amm_done.size() > 4096) {
				g_amm_done.pop_front();
			}
			g_amm_queued.erase(it);
			return;
		}
	}
}

// This thread's total time in batch waits (address and counter), for the [amm-batch] report.
static thread_local uint64_t t_wait_total_us = 0;
static thread_local uint64_t t_wait_begin_us = 0;

static void AmmDiagWaitBegin(bool counter, uint64_t target, uint64_t ref, uint32_t compare,
                             size_t maps_behind) {
	t_wait_begin_us = AmmDiagMicros();
	std::scoped_lock lock(g_amm_diag_mutex);
	g_current_waits.push_back({t_ampr_engine, counter, target, ref, compare, AmmDiagMicros(), maps_behind});
}

static void AmmDiagWaitEnd() {
	t_wait_total_us += AmmDiagMicros() - t_wait_begin_us;
	if (Common::FloorStats::Enabled()) {
		Common::FloorStats::Add(Common::FloorStats::Get().amm_wait_ns, (AmmDiagMicros() - t_wait_begin_us) * 1000u);
	}
	std::scoped_lock lock(g_amm_diag_mutex);
	for (auto it = g_current_waits.begin(); it != g_current_waits.end(); ++it) {
		if (it->engine == t_ampr_engine) {
			g_current_waits.erase(it);
			return;
		}
	}
}

// Called from the unhandled-fault report (Memory::SetUnhandledFaultHook).
static void AmmDiagDescribe(uint64_t vaddr) {
	std::unique_lock lock(g_amm_diag_mutex, std::try_to_lock);
	if (!lock.owns_lock()) {
		std::printf("AMM diagnostics: busy\n");
		return;
	}
	const auto now = AmmDiagMicros();
	for (const auto& w: g_current_waits) {
		uint64_t observed = 0;
		if (!w.counter) {
			(void)AprShared::ReadGuest(w.target, &observed);
		}
		std::printf("ring %s waiting on %s 0x%" PRIx64 " compare=%u ref=0x%016" PRIx64
		            " observed=0x%016" PRIx64 " for %" PRIu64 " us; %zu maps behind it in its batch\n",
		            w.engine, w.counter ? "counter" : "address", w.target, w.compare, w.ref, observed,
		            now - w.since_us, w.maps_behind_in_batch);
	}
	std::printf("AMM batches still queued: %zu\n", g_amm_queued.size());
	for (const auto& q: g_amm_queued) {
		for (const auto& [va, size]: q.ranges) {
			if (vaddr >= va && vaddr - va < size) {
				std::printf("  QUEUED map covering it: 0x%016" PRIx64 "+0x%" PRIx64
				            " p%u queued %" PRIu64 " us ago (%s)\n",
				            va, size, q.priority, now - q.queued_us, q.why);
			}
		}
	}
	for (const auto& q: g_amm_done) {
		for (const auto& [va, size]: q.ranges) {
			if (vaddr >= va && vaddr - va < size) {
				std::printf("  queued map covering it ran: 0x%016" PRIx64 "+0x%" PRIx64
				            " p%u queued %" PRIu64 " us ago, ran %" PRIu64 " us after queueing (%s)\n",
				            va, size, q.priority, now - q.queued_us, q.done_us - q.queued_us, q.why);
			}
		}
	}
	std::fflush(stdout);
}

namespace {

struct PendingSubmission {
	CommandBufferState state;
	uint32_t           id     = 0;
	uint64_t           result = 0;
	uint64_t           diag   = 0; // AmmDiagQueue token
};

// One in-order engine each for the asset reader and the memory mapper, as on the hardware:
// a wait in one engine only holds that engine, and the guest keeps submitting to the other.
class SubmissionEngine {
public:
	SubmissionEngine(const char* name, bool amm_engine): m_name(name), m_amm_engine(amm_engine) {
		std::thread([this] { Run(); }).detach();
	}

	// v400: a guest thread touched `vaddr`, which a map of a batch still queued on this ring
	// covers: the batch's maps up to and including it run now, on the faulting thread, in their
	// order, and are marked so the ring skips them. Unmaps are never run early, and a batch is
	// not reached past one that waits, counts or reads files (the hardware ring would hold there
	// too). True when a covering map ran.
	bool ResolveQueuedMap(uint64_t vaddr) {
		std::scoped_lock lock(m_mutex);
		for (auto& submission: m_queue) {
			auto& state = submission.state;
			if (!state.wait_address_commands.empty() || !state.counter_commands.empty() ||
			    !state.read_file_commands.empty()) {
				return false;
			}
			size_t covering = state.amm_map_commands.size();
			for (size_t i = 0; i < state.amm_map_commands.size(); i++) {
				const auto& map = state.amm_map_commands[i];
				if (map.kind != AmmCommandKind::Unmap && !map.applied_early && vaddr >= map.va &&
				    vaddr - map.va < map.size) {
					covering = i;
					break;
				}
			}
			if (covering == state.amm_map_commands.size()) {
				continue;
			}
			for (size_t i = 0; i <= covering; i++) {
				if (state.amm_map_commands[i].kind == AmmCommandKind::Unmap) {
					return false; // an unmap before it in the batch: leave the order to the ring
				}
			}
			for (size_t i = 0; i <= covering; i++) {
				auto& map = state.amm_map_commands[i];
				if (map.applied_early) {
					continue;
				}
				if (ExecuteAmmMapCommand(map) != OK) {
					return false;
				}
				map.applied_early = true;
			}
			return true;
		}
		return false;
	}

	void Enqueue(PendingSubmission&& submission) {
		{
			std::scoped_lock lock(m_mutex);
			m_queue.push_back(std::move(submission));
		}
		m_wake.notify_one();
	}

	// Runs the submission on the calling thread if nothing is queued or running on this ring,
	// so the ring's order holds; returns false (and runs nothing) otherwise.
	bool TryRunInline(const PendingSubmission& submission) {
		{
			std::scoped_lock lock(m_mutex);
			if (m_running || !m_queue.empty()) {
				return false;
			}
			m_running = true;
		}
		Execute(submission, "inline");
		{
			std::scoped_lock lock(m_mutex);
			m_running = false;
		}
		m_wake.notify_one();
		return true;
	}

private:
	void Run() {
		for (;;) {
			PendingSubmission submission;
			{
				std::unique_lock lock(m_mutex);
				m_wake.wait(lock, [this] { return !m_running && !m_queue.empty(); });
				submission = std::move(m_queue.front());
				m_queue.pop_front();
				m_running = true;
			}
			Execute(submission, "engine");
			{
				std::scoped_lock lock(m_mutex);
				m_running = false;
			}
		}
	}

	void Execute(const PendingSubmission& submission, const char* where) {
		int32_t  execution_result = OK;
		uint32_t error_offset     = 0;
		t_ampr_engine = m_name;
		LOGF("AMPRTRACE begin %s id=%u (%s)\n", m_name, submission.id, where);
		const auto batch_begin   = std::chrono::steady_clock::now();
		const auto cost_begin    = LibKernel::Memory::MapCostSnapshot();
		const auto wait_begin_us = t_wait_total_us;
		const auto submit_result = ExecuteCommandBufferState(submission.state, m_amm_engine,
		                                                     &execution_result, &error_offset);
		const auto cost_end      = LibKernel::Memory::MapCostSnapshot();
		if (m_amm_engine && !submission.state.amm_map_commands.empty()) {
			const double ms = std::chrono::duration<double, std::milli>(
			                      std::chrono::steady_clock::now() - batch_begin)
			                      .count();
			if (Common::FloorStats::Enabled()) {
				auto& floor = Common::FloorStats::Get();
				Common::FloorStats::Add(floor.amm_batches, 1);
				Common::FloorStats::Add(floor.amm_batch_ns, static_cast<uint64_t>(ms * 1e6));
			}
			// The first 2,000 (64 until v438m: a 23-minute session passed that in its first half).
			static std::atomic<uint32_t> logged {0};
			if (ms >= 20.0 && logged.fetch_add(1) < 2000) {
				size_t unmaps = 0;
				for (const auto& map: submission.state.amm_map_commands) {
					unmaps += map.kind == AmmCommandKind::Unmap ? 1u : 0u;
				}
				const auto d = [](uint64_t a, uint64_t b) { return static_cast<double>(b - a) / 1e6; };
				std::fprintf(stderr,
				             "[amm-batch]   host: commit %.1f ms (%.1f MB), map view %.1f ms (%llu), protect view %.1f ms\n",
				             d(cost_begin.commit_ns, cost_end.commit_ns),
				             static_cast<double>(cost_end.commit_bytes - cost_begin.commit_bytes) / 1048576.0,
				             d(cost_begin.mapview_ns, cost_end.mapview_ns),
				             static_cast<unsigned long long>(cost_end.mapviews - cost_begin.mapviews),
				             d(cost_begin.view_protect_ns, cost_end.view_protect_ns));
				std::fprintf(stderr,
				             "[amm-batch]   view splits %llu (%.1f MB mapped again) %.1f ms, protection resync %.1f ms\n",
				             static_cast<unsigned long long>(cost_end.splits - cost_begin.splits),
				             static_cast<double>(cost_end.split_bytes - cost_begin.split_bytes) / 1048576.0,
				             d(cost_begin.split_ns, cost_end.split_ns), d(cost_begin.resync_ns, cost_end.resync_ns));
				std::fprintf(stderr,
				             "[amm-batch]   waits %.1f, munmap %.1f (%llu calls: lock wait %.1f, query %.1f, "
				             "backing %.1f, owner %.1f, range table %.1f, free callback %.1f) ms\n",
				             static_cast<double>(t_wait_total_us - wait_begin_us) / 1e3,
				             d(cost_begin.munmap_ns, cost_end.munmap_ns),
				             static_cast<unsigned long long>(cost_end.munmaps - cost_begin.munmaps),
				             d(cost_begin.unmap_steps[0], cost_end.unmap_steps[0]),
				             d(cost_begin.unmap_steps[1], cost_end.unmap_steps[1]),
				             d(cost_begin.unmap_steps[2], cost_end.unmap_steps[2]),
				             d(cost_begin.unmap_steps[3], cost_end.unmap_steps[3]),
				             d(cost_begin.unmap_steps[4], cost_end.unmap_steps[4]),
				             d(cost_begin.unmap_steps[5], cost_end.unmap_steps[5]));
				std::fprintf(stderr,
				             "[amm-batch]   lock wait %.1f, replace %.1f, host backing %.1f, can-map %.1f, "
				             "query %.1f, physical map %.1f, find %.1f, publish+ %.1f, set physical type %.1f, "
				             "set range type %.1f ms\n",
				             d(cost_begin.lock_wait_ns, cost_end.lock_wait_ns),
				             d(cost_begin.replace_ns, cost_end.replace_ns),
				             d(cost_begin.backing_ns, cost_end.backing_ns), d(cost_begin.steps[0], cost_end.steps[0]),
				             d(cost_begin.steps[1], cost_end.steps[1]), d(cost_begin.steps[2], cost_end.steps[2]),
				             d(cost_begin.steps[3], cost_end.steps[3]), d(cost_begin.steps[4], cost_end.steps[4]),
				             d(cost_begin.steps[5], cost_end.steps[5]), d(cost_begin.steps[6], cost_end.steps[6]));
				std::fprintf(stderr,
				             "[amm-batch] %s %zu maps (%zu unmap commands) took %.1f ms (%s): GPU-side "
				             "unmaps %.1f ms (%llu calls), GPU-side maps %.1f ms, the rest %.1f ms\n",
				             m_name, submission.state.amm_map_commands.size(), unmaps, ms, where,
				             static_cast<double>(cost_end.gpu_unmap_ns - cost_begin.gpu_unmap_ns) / 1e6,
				             static_cast<unsigned long long>(cost_end.gpu_unmaps - cost_begin.gpu_unmaps),
				             static_cast<double>(cost_end.gpu_map_ns - cost_begin.gpu_map_ns) / 1e6,
				             ms - static_cast<double>((cost_end.gpu_unmap_ns - cost_begin.gpu_unmap_ns) +
				                                      (cost_end.gpu_map_ns - cost_begin.gpu_map_ns)) / 1e6);
			}
		}
		LOGF("AMPRTRACE end %s id=%u result=0x%08" PRIx32 "\n", m_name, submission.id,
		     static_cast<uint32_t>(execution_result));
		if (submit_result != OK && execution_result == OK) {
			execution_result = submit_result;
		}
		if (execution_result != OK) {
			LOGF("\t%s submission failed: id=%u result=0x%08" PRIx32 " offset=0x%08" PRIx32 "\n",
			     m_name, submission.id, static_cast<uint32_t>(execution_result), error_offset);
		}
		if (submission.result != 0) {
			(void)AprShared::WriteResult(reinterpret_cast<void*>(submission.result),
			                             execution_result, error_offset);
		}
		if (submission.id != 0) {
			AprShared::SetSubmissionResult(submission.id, execution_result, error_offset);
		}
		AmmDiagDone(submission.diag);
	}

	const char*                   m_name;
	bool                          m_amm_engine = false;
	bool                          m_running    = false;
	std::mutex                    m_mutex;
	std::condition_variable       m_wake;
	std::deque<PendingSubmission> m_queue;
};

// Each priority level is its own in-order ring on the hardware (APR has six, AMM three): a
// wait suspends only the commands behind it at the same priority, and a buffer submitted
// later at another priority runs past it. One thread per ring keeps that property; folding
// them into one queue deadlocked a wait-on-address against the higher-priority writer of
// the value it waited for.
std::mutex                                             g_engines_mutex;
std::map<std::pair<bool, uint32_t>, SubmissionEngine*> g_engines;

SubmissionEngine& Engine(bool amm_engine, uint32_t priority) {
	std::scoped_lock lock(g_engines_mutex);
	auto& engine = g_engines[{amm_engine, priority}];
	if (engine == nullptr) {
		static std::deque<std::string> names;
		names.push_back((amm_engine ? "amm" : "apr") + std::string(" p") + std::to_string(priority));
		engine = new SubmissionEngine(names.back().c_str(), amm_engine);
	}
	return *engine;
}

} // namespace

// v400: Memory::SetQueuedMapResolver's resolver (SubmissionEngine::ResolveQueuedMap on every
// AMM ring).
static bool AmmResolveQueuedMap(uint64_t vaddr) {
	std::vector<SubmissionEngine*> engines;
	{
		std::scoped_lock lock(g_engines_mutex);
		for (const auto& [key, engine]: g_engines) {
			if (key.first) {
				engines.push_back(engine);
			}
		}
	}
	for (auto* engine: engines) {
		if (engine->ResolveQueuedMap(vaddr)) {
			static std::atomic<uint32_t> logged {0};
			if (logged.fetch_add(1) < 64) {
				std::fprintf(stderr, "[amm-early] a guest access to 0x%016" PRIx64
				                     " ran a queued map ahead of its ring\n",
				             vaddr);
			}
			return true;
		}
	}
	return false;
}

static int EnqueueCommandBuffer(uint64_t command_buffer, bool amm_engine, uint32_t priority,
                                uint32_t submission_id, uint64_t result_address) {
	PendingSubmission submission;
	if (!TryGetCommandBufferState(command_buffer, &submission.state)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}
	submission.id     = submission_id;
	submission.result = result_address;
	LOGF("AMPRTRACE queue %s p%u id=%u cb=0x%016" PRIx64 " maps=%zu counters=%zu events=%zu "
	     "waits=%zu writes=%zu reads=%zu\n",
	     amm_engine ? "amm" : "apr", priority, submission_id, command_buffer,
	     submission.state.amm_map_commands.size(), submission.state.counter_commands.size(),
	     submission.state.kernel_event_commands.size(),
	     submission.state.wait_address_commands.size(),
	     submission.state.write_address_commands.size(),
	     submission.state.read_file_commands.size());
	if (!submission.state.amm_map_commands.empty()) {
		const auto& first = submission.state.amm_map_commands.front();
		const auto& last  = submission.state.amm_map_commands.back();
		LOGF("AMPRTRACE queue-maps first=0x%016" PRIx64 "+0x%" PRIx64 " last=0x%016" PRIx64
		     "+0x%" PRIx64 "\n",
		     first.va, first.size, last.va, last.size);
	}
	// The memory mapper finishes a few maps in microseconds on the hardware. A streaming title
	// wrote into a freshly mapped texture 2-6 ms after submitting the map, while the batch still
	// sat in its ring, so a batch that cannot block (no waits, counters or file reads) runs on
	// the submitting thread when its ring is idle. Anything else keeps the ring's order.
	auto&      engine = Engine(amm_engine, priority);
	const auto& state = submission.state;
	const bool can_inline = amm_engine && state.wait_address_commands.empty() &&
	                        state.counter_commands.empty() && state.read_file_commands.empty();
	if (can_inline && engine.TryRunInline(submission)) {
		return OK;
	}
	if (amm_engine) {
		submission.diag = AmmDiagQueue(state, priority,
		                               can_inline ? "ring busy"
		                                          : (!state.wait_address_commands.empty()
		                                                 ? "batch waits on an address"
		                                                 : (!state.counter_commands.empty()
		                                                        ? "batch has counter commands"
		                                                        : "batch reads files")));
	}
	engine.Enqueue(std::move(submission));
	return OK;
}

// 12-12 (carga de zona): reads of the asset reader in parallel and their timing.
// The hardware engine keeps many reads in flight against the SSD; the emulator read the
// commands of a buffer one after another, 4 MB at a time, on one thread (queue depth 1).
// A run of consecutive ReadFile commands (no wait, event, map or counter between them, so no
// order the guest can observe inside the run) is cut into pieces of KYTY_APR_READ_PIECE_MB
// (8) and read by KYTY_APR_READ_THREADS (4) threads at once; the buffer goes on once every
// piece is in, as before. Overlapping destinations, an unknown file or a single small read:
// read one by one as before. KYTY_APR_READ_THREADS=1: off.
// KYTY_APR_IO_STATS=1: [apr-io] every 2 s (reads, MB, read time, slowest run, parallel runs).
namespace AprParallel {
struct Piece {
	const std::string* path        = nullptr;
	uint64_t           file_offset = 0;
	uint64_t           destination = 0;
	uint64_t           size        = 0;
	size_t             command     = 0; // index into the run
	int                result      = OK;
	uint64_t           bytes_read  = 0;
};

static uint32_t Threads() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_APR_READ_THREADS");
		const unsigned long x = v != nullptr ? std::strtoul(v, nullptr, 10) : 4ul;
		return static_cast<uint32_t>(std::clamp<unsigned long>(x, 1ul, 16ul));
	}();
	return n;
}

static uint64_t PieceBytes() {
	static const uint64_t n = [] {
		const char* v = std::getenv("KYTY_APR_READ_PIECE_MB");
		const unsigned long x = v != nullptr ? std::strtoul(v, nullptr, 10) : 8ul;
		return static_cast<uint64_t>(std::clamp<unsigned long>(x, 1ul, 256ul)) << 20u;
	}();
	return n;
}

static bool StatsOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_APR_IO_STATS");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

struct Stats {
	std::atomic<uint64_t> reads {0}, bytes {0}, ns {0}, max_ns {0}, runs {0}, par_runs {0}, pieces {0};
	std::atomic<int64_t>  window_start {0};
};
static Stats g_stats;

static void AddRun(uint64_t reads, uint64_t bytes, uint64_t ns, bool parallel, uint64_t pieces) {
	if (!StatsOn()) {
		return;
	}
	g_stats.reads.fetch_add(reads, std::memory_order_relaxed);
	g_stats.bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_stats.ns.fetch_add(ns, std::memory_order_relaxed);
	g_stats.runs.fetch_add(1, std::memory_order_relaxed);
	if (parallel) {
		g_stats.par_runs.fetch_add(1, std::memory_order_relaxed);
		g_stats.pieces.fetch_add(pieces, std::memory_order_relaxed);
	}
	uint64_t m = g_stats.max_ns.load(std::memory_order_relaxed);
	while (ns > m && !g_stats.max_ns.compare_exchange_weak(m, ns)) {
	}
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch())
	                        .count();
	int64_t start = g_stats.window_start.load(std::memory_order_relaxed);
	if (start == 0) {
		g_stats.window_start.compare_exchange_strong(start, now);
		return;
	}
	if (now - start < 2000 || !g_stats.window_start.compare_exchange_strong(start, now)) {
		return;
	}
	const double s     = static_cast<double>(now - start) / 1000.0;
	const auto   r     = g_stats.reads.exchange(0);
	const auto   b     = g_stats.bytes.exchange(0);
	const auto   t     = g_stats.ns.exchange(0);
	const auto   mx    = g_stats.max_ns.exchange(0);
	const auto   runs  = g_stats.runs.exchange(0);
	const auto   pruns = g_stats.par_runs.exchange(0);
	const auto   pcs   = g_stats.pieces.exchange(0);
	std::fprintf(stderr,
	             "[apr-io] %.1f s: reads %llu (%.0f MB, %.0f MB/s of read time) | read time %.0f ms (%.0f%% of the "
	             "window) | runs %llu, slowest %.1f ms | in parallel %llu runs, %llu pieces, %u threads\n",
	             s, static_cast<unsigned long long>(r), static_cast<double>(b) / 1048576.0,
	             t != 0 ? static_cast<double>(b) / 1048576.0 / (static_cast<double>(t) * 1e-9) : 0.0,
	             static_cast<double>(t) * 1e-6, static_cast<double>(t) * 1e-7 / s,
	             static_cast<unsigned long long>(runs), static_cast<double>(mx) * 1e-6,
	             static_cast<unsigned long long>(pruns), static_cast<unsigned long long>(pcs), Threads());
}

// A small pool: the engine thread works too, Threads()-1 helpers.
class Pool {
public:
	static Pool& Get() {
		static Pool pool;
		return pool;
	}
	void Run(std::vector<Piece>& pieces) {
		{
			std::scoped_lock lock(m_mutex);
			m_pieces = &pieces;
			m_next.store(0);
			m_done.store(0);
			m_generation++;
		}
		m_wake.notify_all();
		Work(pieces);
		std::unique_lock lock(m_mutex);
		m_finished.wait(lock, [&] { return m_done.load() == pieces.size() && m_active == 0; });
		m_pieces = nullptr;
	}

private:
	Pool() {
		for (uint32_t i = 1; i < Threads(); i++) {
			std::thread([this] { Helper(); }).detach();
		}
	}
	void Work(std::vector<Piece>& pieces) {
		for (;;) {
			const size_t i = m_next.fetch_add(1);
			if (i >= pieces.size()) {
				return;
			}
			auto& p  = pieces[i];
			p.result = ReadHostFileToGuest(*p.path, p.file_offset, p.destination, p.size, &p.bytes_read);
			if (m_done.fetch_add(1) + 1 == pieces.size()) {
				std::scoped_lock lock(m_mutex);
				m_finished.notify_all();
			}
		}
	}
	void Helper() {
		uint64_t seen = 0;
		for (;;) {
			std::vector<Piece>* pieces = nullptr;
			{
				std::unique_lock lock(m_mutex);
				m_wake.wait(lock, [&] { return m_generation != seen && m_pieces != nullptr; });
				seen   = m_generation;
				pieces = m_pieces;
				m_active++;
			}
			Work(*pieces);
			{
				std::scoped_lock lock(m_mutex);
				m_active--;
				m_finished.notify_all();
			}
		}
	}
	std::mutex              m_mutex;
	std::condition_variable m_wake;
	std::condition_variable m_finished;
	std::vector<Piece>*     m_pieces     = nullptr;
	uint64_t                m_generation = 0;
	uint32_t                m_active     = 0;
	std::atomic<size_t>     m_next {0};
	std::atomic<size_t>     m_done {0};
};

// The reads of one run, [first, first+count) in buffer order. True when it was read here
// (results[i] / bytes[i] per command); false: the caller reads them one by one.
static bool ReadRun(const std::vector<const std::string*>& paths, const std::vector<uint64_t>& offsets,
                    const std::vector<uint64_t>& destinations, const std::vector<uint64_t>& sizes,
                    std::vector<int>* results, std::vector<uint64_t>* bytes) {
	const size_t n = paths.size();
	if (Threads() <= 1 || n == 0) {
		return false;
	}
	const uint64_t piece = PieceBytes();
	uint64_t       total = 0;
	for (size_t i = 0; i < n; i++) total += sizes[i];
	if (n == 1 && sizes[0] <= piece) {
		return false; // one small read: nothing to share
	}
	// Destinations must not overlap (a later read would have to land last).
	{
		std::vector<std::pair<uint64_t, uint64_t>> ranges;
		ranges.reserve(n);
		for (size_t i = 0; i < n; i++) {
			if (sizes[i] != 0) ranges.emplace_back(destinations[i], destinations[i] + sizes[i]);
		}
		std::sort(ranges.begin(), ranges.end());
		for (size_t i = 1; i < ranges.size(); i++) {
			if (ranges[i].first < ranges[i - 1].second) {
				return false;
			}
		}
	}
	std::vector<Piece> pieces;
	pieces.reserve(n + static_cast<size_t>(total / piece));
	for (size_t i = 0; i < n; i++) {
		uint64_t done = 0;
		do {
			const uint64_t len = std::min<uint64_t>(piece, sizes[i] - done);
			Piece          p;
			p.path        = paths[i];
			p.file_offset = offsets[i] + done;
			p.destination = destinations[i] + done;
			p.size        = len;
			p.command     = i;
			pieces.push_back(p);
			done += len;
		} while (done < sizes[i]);
	}
	static std::mutex run_mutex; // one run at a time in the pool
	{
		std::scoped_lock lock(run_mutex);
		Pool::Get().Run(pieces);
	}
	results->assign(n, OK);
	bytes->assign(n, 0);
	std::vector<bool> short_seen(n, false);
	for (const auto& p: pieces) {
		auto& r = (*results)[p.command];
		if (r == OK && p.result != OK) {
			r = p.result;
		}
		// Bytes in order: a piece after a short one does not count (as the serial read stopped).
		if (!short_seen[p.command]) {
			(*bytes)[p.command] += p.bytes_read;
			if (p.bytes_read < p.size) short_seen[p.command] = true;
		}
	}
	return true;
}
} // namespace AprParallel

static int ExecuteCommandBufferState(const CommandBufferState& state, bool amm_engine,
                                     int32_t* execution_result, uint32_t* error_offset) {
	*execution_result = OK;
	*error_offset     = 0;

	enum class CommandKind {
		ReadFile,
		KernelEvent,
		WriteAddress,
		WaitAddress,
		AmmMap,
		Counter,
	};

	struct OrderedCommand {
		uint64_t    record_offset = 0;
		CommandKind kind          = CommandKind::ReadFile;
		size_t      index         = 0;
	};

	std::vector<OrderedCommand> ordered;
	ordered.reserve(state.read_file_commands.size() + state.kernel_event_commands.size() +
	                state.write_address_commands.size() + state.wait_address_commands.size() +
	                state.amm_map_commands.size() + state.counter_commands.size());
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
	for (size_t i = 0; i < state.wait_address_commands.size(); i++) {
		if (state.wait_address_commands[i].record_offset < state.write_offset) {
			ordered.push_back(
			    {state.wait_address_commands[i].record_offset, CommandKind::WaitAddress, i});
		}
	}
	for (size_t i = 0; i < state.amm_map_commands.size(); i++) {
		if (state.amm_map_commands[i].record_offset < state.write_offset) {
			ordered.push_back({state.amm_map_commands[i].record_offset, CommandKind::AmmMap, i});
		}
	}
	for (size_t i = 0; i < state.counter_commands.size(); i++) {
		if (state.counter_commands[i].record_offset < state.write_offset) {
			ordered.push_back({state.counter_commands[i].record_offset, CommandKind::Counter, i});
		}
	}

	std::sort(ordered.begin(), ordered.end(), [](const OrderedCommand& a, const OrderedCommand& b) {
		return a.record_offset < b.record_offset;
	});

	// One lock per unit: a unit's buffers interleave only at a wait, but the memory mapper
	// never queues behind the asset reader's file reads. Sharing one lock held an AMM batch
	// (one map) for milliseconds behind an APR read from slow storage, and the title wrote
	// into the range before the map ran.
	static std::mutex g_apr_execution_mutex;
	static std::mutex g_amm_execution_mutex;
	std::unique_lock  execution_lock(amm_engine ? g_amm_execution_mutex : g_apr_execution_mutex);

	// AMM: the GPU side of the unmaps of each run of map commands (between waits) is done once,
	// ahead of the run. KYTY_AMM_BATCH_UNMAP=0: one GPU-thread round trip per map, as before.
	static const bool batch_unmap = [] {
		const char* value = std::getenv("KYTY_AMM_BATCH_UNMAP");
		return value == nullptr || value[0] != '0';
	}();
	std::vector<std::pair<uint64_t, uint64_t>> run_ranges;
	for (size_t position = 0; position < ordered.size(); position++) {
		const auto& entry = ordered[position];
		if (batch_unmap && amm_engine && entry.kind == CommandKind::AmmMap &&
		    (position == 0 || ordered[position - 1].kind != CommandKind::AmmMap)) {
			run_ranges.clear();
			for (size_t next = position;
			     next < ordered.size() && ordered[next].kind == CommandKind::AmmMap; next++) {
				const auto& map = state.amm_map_commands[ordered[next].index];
				if (ValidateAmmMapArgs(map.va, map.size)) {
					run_ranges.emplace_back(map.va, map.size);
				}
			}
			LibKernel::Memory::PrepareGpuUnmap(run_ranges);
		}
		// 12-12: a run of reads at once (AprParallel above); timing for [apr-io].
		if (entry.kind == CommandKind::ReadFile) {
			size_t end = position;
			while (end < ordered.size() && ordered[end].kind == CommandKind::ReadFile) end++;
			std::vector<std::string>          host_paths(end - position);
			std::vector<const std::string*>   paths;
			std::vector<uint64_t>             offsets, destinations, sizes;
			bool                              known = true;
			for (size_t k = position; k < end && known; k++) {
				const auto& command = state.read_file_commands[ordered[k].index];
				known = AprShared::TryGetHostPath(command.file_id, &host_paths[k - position]);
				paths.push_back(&host_paths[k - position]);
				offsets.push_back(command.file_offset);
				destinations.push_back(command.destination);
				sizes.push_back(command.size);
			}
			std::vector<int>      results;
			std::vector<uint64_t> read_bytes;
			const auto            run_begin = std::chrono::steady_clock::now();
			if (known && std::getenv("KYTY_TRACE_APR_READS") == nullptr &&
			    AprParallel::ReadRun(paths, offsets, destinations, sizes, &results, &read_bytes)) {
				uint64_t total = 0, pieces = 0;
				for (size_t k = position; k < end; k++) {
					const auto  i       = k - position;
					const auto& command = state.read_file_commands[ordered[k].index];
					total += read_bytes[i];
					pieces += std::max<uint64_t>(1, (command.size + AprParallel::PieceBytes() - 1) / AprParallel::PieceBytes());
					if (results[i] == OK) {
						AprDiag::OnRead(host_paths[i], command.file_offset, command.destination, read_bytes[i]);
						continue;
					}
					std::fprintf(stderr, "[io-fail] apr-read %s off=0x%" PRIx64 " size=0x%" PRIx64 " -> %08x\n",
					             host_paths[i].c_str(), command.file_offset, command.size,
					             static_cast<uint32_t>(results[i]));
					*execution_result = results[i];
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
				AprParallel::AddRun(end - position, total,
				                    static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
				                                              std::chrono::steady_clock::now() - run_begin)
				                                              .count()),
				                    true, pieces);
				position = end - 1;
				continue;
			}
		}
		const auto serial_begin = std::chrono::steady_clock::now();
		(void)serial_begin;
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

				// KYTY_TRACE_APR_READS=1: log every file read (path, offset, size), to map the
				// assets a scene loads back to the game's table of contents.
				static const bool trace_reads = std::getenv("KYTY_TRACE_APR_READS") != nullptr;
				if (trace_reads) {
					LOGF("APRREAD path=%s offset=0x%" PRIx64 " size=0x%" PRIx64 "\n",
					     host_path.c_str(), command.file_offset, command.size);
				}
				uint64_t bytes_read = 0;
				auto result = ReadHostFileToGuest(host_path, command.file_offset,
				                                  command.destination, command.size, &bytes_read);
				if (result == OK) {
					AprDiag::OnRead(host_path, command.file_offset, command.destination, bytes_read);
					AprParallel::AddRun(1, bytes_read,
					                    static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
					                                              std::chrono::steady_clock::now() - serial_begin)
					                                              .count()),
					                    false, 0);
				}
				if (result != OK) {
					std::fprintf(stderr, "[io-fail] apr-read %s off=0x%" PRIx64 " size=0x%" PRIx64 " -> %08x\n",
					             host_path.c_str(), command.file_offset, command.size,
					             static_cast<uint32_t>(result));
					LOGF("\tAPR submit read failed: id=0x%08" PRIx32 ", result=0x%08" PRIx32
					     ", path=%s dst=0x%016" PRIx64 " size=0x%" PRIx64 " offset=0x%" PRIx64 "\n",
					     command.file_id, static_cast<uint32_t>(result), host_path.c_str(),
					     command.destination, command.size, command.file_offset);
					*execution_result = result;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
			case CommandKind::KernelEvent: {
				const auto& command = state.kernel_event_commands[entry.index];
				const auto  eq      = static_cast<LibKernel::EventQueue::KernelEqueue>(command.eq);
				LOGF("AMPRTRACE event eq=0x%016" PRIx64 " id=%" PRId32 " data=0x%016" PRIx64 "\n",
				     command.eq, command.id, command.data);
				auto        result  = LibKernel::EventQueue::KernelTriggerEvent(
				    eq, static_cast<uintptr_t>(command.id), LibKernel::EventQueue::KERNEL_EVFILT_AMPR,
				    reinterpret_cast<void*>(command.data));
				if (result != OK) {
					LOGF("\tAPR submit event failed: eq=0x%016" PRIx64 ", id=%" PRId32
					     ", result=0x%08" PRIx32 "\n",
					     command.eq, command.id, static_cast<uint32_t>(result));
					*execution_result = result;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
			} break;
			case CommandKind::WaitAddress: {
				const auto& command = state.wait_address_commands[entry.index];

				const auto satisfied = [&command](uint64_t observed) {
					return AmprWaitSatisfied(observed, command.ref_value, command.compare, 8);
				};

				// Another queue's submission satisfies this wait; it may be a while away.
				constexpr uint32_t WaitPollMicros    = 50;
				constexpr double   WaitSpinSeconds   = 0.0002;
				constexpr double   WaitTimeoutSecond = 10.0;
				Common::Timer      wait_timer;
				wait_timer.Start();
				execution_lock.unlock();
				size_t maps_behind = 0;
				for (const auto& map: state.amm_map_commands) {
					maps_behind += map.record_offset > command.record_offset ? 1u : 0u;
				}
				AmmDiagWaitBegin(false, command.address, command.ref_value, command.compare, maps_behind);
				uint64_t observed = 0;
				for (;;) {
					if (!AprShared::ReadGuest(command.address, &observed) || satisfied(observed) ||
					    wait_timer.GetTimeS() >= WaitTimeoutSecond) {
						break;
					}
					if (wait_timer.GetTimeS() < WaitSpinSeconds) {
						Common::Thread::SleepNano(0);
					} else {
						Common::Thread::SleepMicro(WaitPollMicros);
					}
				}
				AmmDiagWaitEnd();
				execution_lock.lock();
				// stderr: a long wait holds every batch behind it in this ring, maps included, and
				// the game writes into memory those maps were to provide.
				if (const double waited_ms = wait_timer.GetTimeS() * 1000.0;
				    waited_ms >= (amm_engine ? 5.0 : 50.0)) {
					static std::atomic<uint32_t> logged {0};
					if (logged.fetch_add(1) < 2000) {
						std::fprintf(stderr,
						             "[amm-wait] %s address=0x%016" PRIx64 " compare=%u ref=0x%016" PRIx64
						             " observed=0x%016" PRIx64 " waited=%.1f ms%s\n",
						             amm_engine ? "amm" : "apr", command.address, command.compare,
						             command.ref_value, observed, waited_ms,
						             satisfied(observed) ? "" : " (timed out)");
					}
				}
				LOGF("AMPRTRACE wait-address address=0x%016" PRIx64 " compare=%u ref=0x%016" PRIx64
				     " observed=0x%016" PRIx64 " waited_ms=%.1f\n",
				     command.address, command.compare, command.ref_value, observed,
				     wait_timer.GetTimeS() * 1000.0);
				if (!satisfied(observed)) {
					LOGF("\tAMPR wait-on-address timed out: address=0x%016" PRIx64
					     " compare=%u ref=0x%016" PRIx64 " observed=0x%016" PRIx64 "\n",
					     command.address, command.compare, command.ref_value, observed);
				}
			} break;
			case CommandKind::WriteAddress: {
				const auto& command = state.write_address_commands[entry.index];
				LOGF("AMPRTRACE write address=0x%016" PRIx64 " value=0x%016" PRIx64 "\n",
				     command.address, command.value);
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
				if (command.applied_early) {
					break; // v400: done already, for the access that needed it
				}
				if (command.kind == AmmCommandKind::Unmap) {
					result = LibKernel::Memory::KernelMunmap(command.va, command.size);
				} else {
					result = ExecuteAmmMapCommand(command);
				}
				LOGF("AMPRTRACE amm %s va=0x%016" PRIx64 " size=0x%016" PRIx64 " dmem=0x%016" PRIx64
				     " result=0x%08" PRIx32 "\n",
				     command.kind == AmmCommandKind::Unmap ? "unmap" : "map", command.va, command.size,
				     command.dmem_offset, static_cast<uint32_t>(result));

				if (result != OK) {
					// stderr too: the game goes on to use the mapping (the Render Thread's
					// memcpy fault in extended memory, 2026-10-18).
					static std::atomic<uint32_t> reported {0};
					if (reported.fetch_add(1) < 64) {
						std::fprintf(stderr,
						             "[amm] command failed: kind=%u va=0x%016" PRIx64 " dmem=0x%016" PRIx64
						             " size=0x%016" PRIx64 " type=%" PRId32 " prot=0x%08" PRIx32
						             " result=0x%08" PRIx32 "\n",
						             static_cast<uint32_t>(command.kind), command.va, command.dmem_offset,
						             command.size, command.type, static_cast<uint32_t>(command.prot),
						             static_cast<uint32_t>(result));
					}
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
			case CommandKind::Counter: {
				const auto&   command = state.counter_commands[entry.index];
				CounterAccess access {};
				if (!DecodeCounterAccess(command.index, command.access, &access)) {
					*execution_result = LibKernel::KERNEL_ERROR_EINVAL;
					*error_offset     = static_cast<uint32_t>(command.record_offset);
					return OK;
				}
				using CounterCommandKind = CommandBufferState::CounterCommandKind;
				switch (command.kind) {
					case CounterCommandKind::Write: {
						const auto       mask = CounterValueMask(access.bytes);
						std::scoped_lock lock(g_counter_mutex);
						const auto       current = ReadCounterLocked(access);
						uint64_t         next    = command.value;
						switch (command.op) {
							case AMPR_WRITE_COUNTER_STORE: next = command.value; break;
							case AMPR_WRITE_COUNTER_ATOMIC_OR: next = current | command.value; break;
							case AMPR_WRITE_COUNTER_ATOMIC_AND_COMPLEMENT:
								next = current & ~command.value;
								break;
							case AMPR_WRITE_COUNTER_ATOMIC_XOR: next = current ^ command.value; break;
							case AMPR_WRITE_COUNTER_ATOMIC_ADD: next = current + command.value; break;
							default: break;
						}
						WriteCounterLocked(access, next & mask);
						g_counter_cv.notify_all();
						LOGF("AMPRTRACE counter-write index=%u op=%u value=0x%016" PRIx64
						     " now=0x%016" PRIx64 "\n",
						     static_cast<uint32_t>(command.index), static_cast<uint32_t>(command.op),
						     command.value, next & mask);
					} break;
					case CounterCommandKind::Wait: {
						// The writer is usually the other engine, so give up the execution lock.
						constexpr auto WaitTimeout = std::chrono::seconds(10);
						const auto     satisfied   = [&]() {
							auto observed = ReadCounterLocked(access);
							if (command.mask_op == AMPR_WAIT_ON_COUNTER_MASK_AND) {
								observed &= command.mask;
							}
							return AmprWaitSatisfied(observed, command.value, command.op,
							                         access.bytes);
						};
						execution_lock.unlock();
						{
							size_t maps_behind = 0;
							for (const auto& map: state.amm_map_commands) {
								maps_behind += map.record_offset > command.record_offset ? 1u : 0u;
							}
							AmmDiagWaitBegin(true, command.index, command.value, command.op, maps_behind);
							const auto       wait_begin = std::chrono::steady_clock::now();
							std::unique_lock lock(g_counter_mutex);
							const bool met = g_counter_cv.wait_for(lock, WaitTimeout, satisfied);
							AmmDiagWaitEnd();
							if (const double waited_ms = std::chrono::duration<double, std::milli>(
							                                 std::chrono::steady_clock::now() - wait_begin)
							                                 .count();
							    waited_ms >= 5.0) {
								static std::atomic<uint32_t> logged {0};
								if (logged.fetch_add(1) < 2000) {
									std::fprintf(stderr,
									             "[amm-wait] %s counter=%u compare=%u ref=0x%016" PRIx64
									             " observed=0x%016" PRIx64 " waited=%.1f ms%s\n",
									             amm_engine ? "amm" : "apr",
									             static_cast<uint32_t>(command.index),
									             static_cast<uint32_t>(command.op), command.value,
									             ReadCounterLocked(access), waited_ms, met ? "" : " (timed out)");
								}
							}
							LOGF("AMPRTRACE counter-wait index=%u compare=%u ref=0x%016" PRIx64
							     " observed=0x%016" PRIx64 " met=%d\n",
							     static_cast<uint32_t>(command.index), static_cast<uint32_t>(command.op),
							     command.value, ReadCounterLocked(access), met ? 1 : 0);
							if (!met) {
								LOGF("\tAMPR wait-on-counter timed out: index=%u access=%u "
								     "compare=%u ref=0x%016" PRIx64 " observed=0x%016" PRIx64 "\n",
								     static_cast<uint32_t>(command.index),
								     static_cast<uint32_t>(command.access),
								     static_cast<uint32_t>(command.op), command.value,
								     ReadCounterLocked(access));
							}
						}
						execution_lock.lock();
					} break;
					case CounterCommandKind::WriteAddressFromCounter:
					case CounterCommandKind::WriteAddressFromCounterPair: {
						uint64_t value = 0;
						{
							std::scoped_lock lock(g_counter_mutex);
							value = ReadCounterLocked(access);
						}
						if (!AprShared::WriteGuest(command.address, value)) {
							LOGF("\tAMPR submit write-address-from-counter failed: address=0x%016"
							     PRIx64 " index=%u\n",
							     command.address, static_cast<uint32_t>(command.index));
							*execution_result = LibKernel::KERNEL_ERROR_EFAULT;
							*error_offset     = static_cast<uint32_t>(command.record_offset);
							return OK;
						}
					} break;
				}
			} break;
		}
	}

	return OK;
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

static int ReadHostFileToGuest(const std::string& host_path, uint64_t file_offset,
                               uint64_t destination, uint64_t size, uint64_t* bytes_read) {
	if (bytes_read == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	*bytes_read = 0;
	if (size == 0) {
		return OK;
	}
	if (!AprShared::IsValidGuestRange(destination, size, true) ||
	    !AprShared::IsGuestRangeCommitted(destination, size)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	struct CachedFile {
		std::string  path;
		Common::File file;
		uint64_t     size = 0;
	};
	static thread_local std::vector<std::unique_ptr<CachedFile>> cache;

	CachedFile* entry = nullptr;
	for (auto& candidate: cache) {
		if (candidate->path == host_path) {
			entry = candidate.get();
			break;
		}
	}
	if (entry == nullptr) {
		if (cache.size() >= 16) {
			cache.front()->file.Close();
			cache.erase(cache.begin());
		}
		auto opened  = std::make_unique<CachedFile>();
		opened->path = host_path;
		if (!opened->file.Open(host_path, Common::File::Mode::Read)) {
			return LibKernel::KERNEL_ERROR_ENOENT;
		}
		opened->size = opened->file.Size();
		cache.push_back(std::move(opened));
		entry = cache.back().get();
	}

	auto&      file      = entry->file;
	const auto file_size = entry->size;
	if (file_offset >= file_size) {
		return OK;
	}
	if (!file.Seek(file_offset)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto readable = std::min<uint64_t>(size, file_size - file_offset);
	if (readable == 0) {
		return OK;
	}

	// The destination may be cached as a GPU buffer and write-protected by the memory tracker.
	// ReadFile into such a page raises no user-mode fault; it fails silently and the asset
	// lands as zeros (seen as PAGE_READONLY + ERROR_NOACCESS). Reading into a host chunk and
	// copying takes the tracked-page fault like any CPU write, so the tracker unprotects the
	// page and marks it dirty, and the bytes land.
	LibKernel::Memory::InvalidateMemory(destination, readable);
	thread_local std::vector<uint8_t> chunk;
	if (chunk.size() < APR_HOST_READ_CHUNK_SIZE) {
		chunk.resize(APR_HOST_READ_CHUNK_SIZE);
	}

	while (*bytes_read < readable) {
		const auto request = static_cast<uint32_t>(
		    std::min<uint64_t>(APR_HOST_READ_CHUNK_SIZE, readable - *bytes_read));
		uint32_t read = 0;
		file.Read(chunk.data(), request, &read);
		if (read == 0) {
			break;
		}
		std::memcpy(reinterpret_cast<void*>(destination + *bytes_read), chunk.data(), read);
		*bytes_read += read;
	}
	if (*bytes_read < readable) {
		// The hardware engine would have written every byte; a short read here means the host
		// could not write the destination. Report what the page looked like and carry on, as
		// the silent version of this did, so the guest's loader is not left waiting.
		uint32_t state = 0, protect = 0, last_error = 0;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		last_error = static_cast<uint32_t>(GetLastError());
		MEMORY_BASIC_INFORMATION info {};
		if (VirtualQuery(reinterpret_cast<const void*>(destination + *bytes_read), &info,
		                 sizeof(info)) != 0) {
			state   = static_cast<uint32_t>(info.State);
			protect = static_cast<uint32_t>(info.Protect);
		}
#endif
		LOGF("\tAPR read short: dst=0x%016" PRIx64 " wanted=0x%" PRIx64 " got=0x%" PRIx64
		     " page state=0x%x protect=0x%x error=%u path=%s\n",
		     destination, readable, *bytes_read, state, protect, last_error, host_path.c_str());
	}

	return OK;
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

static int KYTY_SYSV_ABI CommandBufferWaitOnAddress(void* command_buffer,
                                                    volatile uint64_t* address, uint64_t ref_value,
                                                    uint8_t compare, uint8_t flush) {
	PRINT_NAME();

	(void)flush;
	if (command_buffer == nullptr || address == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}
	if (compare > AMPR_WAIT_COMPARE_LESS_THAN_SIGNED) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}
	return AppendWaitAddressRecord(reinterpret_cast<uint64_t>(command_buffer),
	                               reinterpret_cast<uint64_t>(address), ref_value, compare)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int KYTY_SYSV_ABI CommandBufferWaitOnCounter(void* command_buffer, uint8_t counter_index,
                                                    uint8_t access, uint64_t ref_value,
                                                    uint8_t compare, uint8_t mask_op,
                                                    uint64_t mask, uint8_t flush) {
	PRINT_NAME();

	(void)flush;
	CounterAccess decoded {};
	if (command_buffer == nullptr || !DecodeCounterAccess(counter_index, access, &decoded) ||
	    compare > AMPR_WAIT_COMPARE_LESS_THAN_SIGNED || mask_op > AMPR_WAIT_ON_COUNTER_MASK_AND) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::CounterCommand command {};
	command.kind    = CommandBufferState::CounterCommandKind::Wait;
	command.index   = counter_index;
	command.access  = access;
	command.op      = compare;
	command.mask_op = mask_op;
	command.value   = ref_value;
	command.mask    = mask;
	return AppendCounterRecord(reinterpret_cast<uint64_t>(command_buffer), command)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int AppendWriteCounterCommand(void* command_buffer, uint8_t counter_index, uint8_t access,
                                     uint64_t value, uint8_t op) {
	CounterAccess decoded {};
	if (command_buffer == nullptr || !DecodeCounterAccess(counter_index, access, &decoded) ||
	    op > AMPR_WRITE_COUNTER_ATOMIC_ADD) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::CounterCommand command {};
	command.kind   = CommandBufferState::CounterCommandKind::Write;
	command.index  = counter_index;
	command.access = access;
	command.op     = op;
	command.value  = value;
	return AppendCounterRecord(reinterpret_cast<uint64_t>(command_buffer), command)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
}

static int AppendWriteAddressFromCounterCommand(void* command_buffer, volatile uint64_t* address,
                                                uint8_t counter_index, bool pair) {
	const auto    access = pair ? AMPR_COUNTER_ACCESS_SIZE_8 : AMPR_COUNTER_ACCESS_SIZE_4;
	CounterAccess decoded {};
	if (command_buffer == nullptr || address == nullptr ||
	    (reinterpret_cast<uint64_t>(address) & 7u) != 0 ||
	    !DecodeCounterAccess(counter_index, access, &decoded)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	CommandBufferState::CounterCommand command {};
	command.kind    = pair ? CommandBufferState::CounterCommandKind::WriteAddressFromCounterPair
	                       : CommandBufferState::CounterCommandKind::WriteAddressFromCounter;
	command.index   = counter_index;
	command.access  = access;
	command.address = reinterpret_cast<uint64_t>(address);
	return AppendCounterRecord(reinterpret_cast<uint64_t>(command_buffer), command)
	           ? OK
	           : LibKernel::KERNEL_ERROR_EBUSY;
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

// Commands run in order and to completion here, so "immediately" and "on completion" coincide.
static int KYTY_SYSV_ABI CommandBufferWriteCounter(void* command_buffer, uint8_t counter_index,
                                                   uint8_t access, uint64_t value, uint8_t op,
                                                   uint32_t) {
	PRINT_NAME();

	return AppendWriteCounterCommand(command_buffer, counter_index, access, value, op);
}

static int KYTY_SYSV_ABI CommandBufferWriteCounterOnCompletion(void*   command_buffer,
                                                               uint8_t counter_index, uint8_t access,
                                                               uint64_t value, uint8_t op) {
	PRINT_NAME();

	return AppendWriteCounterCommand(command_buffer, counter_index, access, value, op);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromTimeCounter(void*              command_buffer,
                                                                  volatile uint64_t* address,
                                                                  uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address,
	                                 LibKernel::KernelGetProcessTimeCounter());
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromTimeCounterOnCompletion(
    void* command_buffer, volatile uint64_t* address) {
	PRINT_NAME();

	return AppendWriteAddressCommand(command_buffer, address,
	                                 LibKernel::KernelGetProcessTimeCounter());
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounter(void*              command_buffer,
                                                              volatile uint64_t* address,
                                                              uint8_t counter_index, uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressFromCounterCommand(command_buffer, address, counter_index, false);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterOnCompletion(
    void* command_buffer, volatile uint64_t* address, uint8_t counter_index) {
	PRINT_NAME();

	return AppendWriteAddressFromCounterCommand(command_buffer, address, counter_index, false);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterPair(void*              command_buffer,
                                                                  volatile uint64_t* address,
                                                                  uint8_t counter_index, uint32_t) {
	PRINT_NAME();

	return AppendWriteAddressFromCounterCommand(command_buffer, address, counter_index, true);
}

static int KYTY_SYSV_ABI CommandBufferWriteAddressFromCounterPairOnCompletion(
    void* command_buffer, volatile uint64_t* address, uint8_t counter_index) {
	PRINT_NAME();

	return AppendWriteAddressFromCounterCommand(command_buffer, address, counter_index, true);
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

// mapBegin/mapDirectBegin are AMM map commands riding in an APR buffer: the reads that follow
// land in the pages they map. Recording them as no-ops leaves those reads faulting on reserved
// but uncommitted memory.
static int KYTY_SYSV_ABI AprCommandBufferMapBegin(void* command_buffer, uint64_t va, uint64_t size,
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
	if (!AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                        APR_MAP_BEGIN_RECORD_SIZE)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	UpdateCommandBufferTypeFlags(reinterpret_cast<uint64_t>(command_buffer), APR_TYPE_MAP_ACTIVE,
	                             0);
	return OK;
}

static int KYTY_SYSV_ABI AprCommandBufferMapDirectBegin(void* command_buffer, uint64_t va,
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
	if (!AppendAmmMapRecord(reinterpret_cast<uint64_t>(command_buffer), command,
	                        APR_MAP_DIRECT_BEGIN_SIZE)) {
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

	constexpr uint64_t block_size = 0x200000;
	if (dmem_offset == nullptr || size == 0 || (size & (block_size - 1)) != 0 ||
	    (align & (block_size - 1)) != 0 || (usage != AMM_USAGE_DIRECT && usage != AMM_USAGE_AUTO)) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return LibKernel::Memory::AllocateDirectMemory(search_start, search_end, size,
	                                               align != 0 ? align : block_size, 0, dmem_offset,
	                                               usage == AMM_USAGE_AUTO);
}

static void KYTY_SYSV_ABI AmmGetVirtualAddressRanges(uint64_t* va_start, uint64_t* va_end,
                                                     uint64_t* multimap_va_start,
                                                     uint64_t* multimap_va_end) {
	PRINT_NAME();

	constexpr auto end = LibKernel::Memory::kExtendedMemoryBase + LibKernel::Memory::kExtendedMemorySize;
	if (va_start != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(va_start), LibKernel::Memory::kExtendedMemoryBase);
	}
	if (va_end != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(va_end), end);
	}
	if (multimap_va_start != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(multimap_va_start), end);
	}
	if (multimap_va_end != nullptr) {
		AprShared::WriteGuest(reinterpret_cast<uint64_t>(multimap_va_end), end);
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

static int KYTY_SYSV_ABI AmmSubmitCommandBuffer(void* command_buffer_base, uint32_t,
                                                uint32_t priority) {
	PRINT_NAME();

	if (command_buffer_base == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	return EnqueueCommandBuffer(reinterpret_cast<uint64_t>(command_buffer_base), true, priority, 0,
	                            0);
}

static int KYTY_SYSV_ABI AmmSubmitCommandBufferAndGetId(void* command_buffer_base, uint32_t,
                                                        uint32_t  priority,
                                                        uint32_t* out_submission_id) {
	PRINT_NAME();

	if (command_buffer_base == nullptr || out_submission_id == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer_base);
	const auto id                  = AprShared::AllocateSubmissionId(command_buffer_addr, 0);

	const auto submit_result = EnqueueCommandBuffer(command_buffer_addr, true, priority, id, 0);
	if (submit_result != OK) {
		AprShared::DiscardSubmission(id);
		return submit_result;
	}

	if (!AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	return OK;
}

static int KYTY_SYSV_ABI AmmSubmitCommandBufferAndGetResult(void* command_buffer_base, uint32_t,
                                                            uint32_t priority, void* result,
                                                            uint32_t* out_submission_id) {
	PRINT_NAME();

	if (command_buffer_base == nullptr) {
		return LibKernel::KERNEL_ERROR_EINVAL;
	}

	const auto command_buffer_addr = reinterpret_cast<uint64_t>(command_buffer_base);
	const auto id =
	    AprShared::AllocateSubmissionId(command_buffer_addr, reinterpret_cast<uint64_t>(result));

	const auto submit_result =
	    EnqueueCommandBuffer(command_buffer_addr, true, priority, id,
	                         reinterpret_cast<uint64_t>(result));
	if (submit_result != OK) {
		AprShared::DiscardSubmission(id);
		return submit_result;
	}

	if (out_submission_id != nullptr &&
	    !AprShared::WriteGuest(reinterpret_cast<uint64_t>(out_submission_id), id)) {
		return LibKernel::KERNEL_ERROR_EFAULT;
	}

	return OK;
}

static int KYTY_SYSV_ABI AmmWaitCommandBufferCompletion(uint32_t submission_id) {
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
	LibKernel::Memory::SetUnhandledFaultHook(&Ampr::AmmDiagDescribe);
	LibKernel::Memory::SetQueuedMapResolver(&Ampr::AmmResolveQueuedMap); // v400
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
