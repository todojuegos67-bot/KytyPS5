// Apoyo de las pruebas de render-22: lo que async-upload.h pide del resto del emulador, en vacio.
#pragma once
#include "local/async-upload.h"

extern "C" {
volatile std::atomic<uint32_t> kyty_local_async_upload_mode {1};
volatile std::atomic_uint32_t  kyty_local_speculate_threads {0};
volatile std::atomic_uint32_t  kyty_local_speculate_mode {0};
volatile std::atomic<uint32_t> kyty_local_upload_lanes {1};
volatile std::atomic_uint32_t  kyty_local_write_guard_mode {0};
}
namespace LocalPlatform {
void        AvoidCpuList(const char*) {}
void        PinThreadToCpuList(const char*) {}
void        MakeAboveGameThread() {}
uint64_t    CpuListMask(const char*) { return 0; }
int         KeepThreadAloneOnCpu(const char*, bool) { return -1; }
std::string SpeculationCpuList() { return {}; }
uint32_t    CoresIn(uint64_t) { return 4; }
void        SetThreadName(const char*) {}
NormalPriority::NormalPriority() {}
NormalPriority::~NormalPriority() {}
} // namespace LocalPlatform
namespace Weave {
bool UploadCpuFallback() noexcept { return false; }
} // namespace Weave
