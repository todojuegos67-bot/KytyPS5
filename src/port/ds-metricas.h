// Traído de todojuegos67-bot/kytyps5 (GPL-2): las lineas de medida del port en el log, para medir igual que en el
// nuestro sobre este fork:
//   [fps] N frames: mean X ms, max Y, over 17 ms: A, over 25 ms: B      (cada segundo, fotogramas presentados)
//   [ram] disponible X GB de Y GB, emulador en RAM Z GB, lecturas de disco por paginacion P   (cada 10 s)
//   [vram] used U / budget B MiB                                         (cada 10 s, DXGI: NVIDIA, AMD e Intel)
// [fps] se cuenta en el hilo de presentacion (Port::Presented, tras cada present: un reloj y unas sumas); RAM y VRAM
// en un hilo propio, nunca en el hilo de render ni por draw. KYTY_PORT_METRICAS_LOG=0: sin estas lineas.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include "local/local-platform.h"
#include "local/native-memory.h"
#include "local/prestamo-vectores.h" // (render-22b) linea [prestamo] con KYTY_PRESTAMO=2
#include "local/ruta-normal.h" // (render-22b) linea [ruta-normal] cada 10 s en el hilo de las lineas [ram]
#include "local/ram-desglose.h" // (ram-desglose, 12-21) linea [ram-desglose] cada 30 s en el hilo de las lineas [ram]

#if defined(_WIN32)
#include <windows.h>
#include <dxgi1_4.h>
#include <pdh.h>
#include <psapi.h>
#endif

namespace Libs::Graphics::FrameGen { uint64_t GuestFlips(); } // (frame-gen.cpp)

namespace Port::Metricas {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PORT_METRICAS_LOG");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}

#if defined(_WIN32)
// The process's use of the adapter's local memory and the driver's budget for it (IDXGIAdapter3), every vendor's.
inline bool VramMiB(uint64_t* used, uint64_t* budget) {
	static IDXGIAdapter3* adapter = [] {
		IDXGIFactory4* factory = nullptr;
		if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory4), reinterpret_cast<void**>(&factory))) || factory == nullptr) return static_cast<IDXGIAdapter3*>(nullptr);
		IDXGIAdapter3* best = nullptr;
		SIZE_T         most = 0;
		IDXGIAdapter1* a    = nullptr;
		for (UINT i = 0; factory->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
			DXGI_ADAPTER_DESC1 desc {};
			IDXGIAdapter3*     a3 = nullptr;
			if (SUCCEEDED(a->GetDesc1(&desc)) && (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 && desc.DedicatedVideoMemory > most &&
			    SUCCEEDED(a->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&a3)))) {
				if (best != nullptr) best->Release();
				best = a3;
				most = desc.DedicatedVideoMemory;
			}
			a->Release();
		}
		factory->Release();
		return best;
	}();
	if (adapter == nullptr) return false;
	DXGI_QUERY_VIDEO_MEMORY_INFO info {};
	if (FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) return false;
	*used   = info.CurrentUsage >> 20u;
	*budget = info.Budget >> 20u;
	return true;
}

// Pages read from disk to resolve hard faults, the whole system's, since the last call (PDH "\Memory\Pages Input/sec"
// is a rate: its raw count is read instead).
inline uint64_t PageReads() {
	static PDH_HQUERY   query   = nullptr;
	static PDH_HCOUNTER counter = nullptr;
	static bool         tried   = false;
	static LONGLONG     last    = -1;
	if (!tried) {
		tried = true;
		if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS ||
		    PdhAddEnglishCounterW(query, L"\\Memory\\Pages Input/sec", 0, &counter) != ERROR_SUCCESS)
			query = nullptr;
	}
	if (query == nullptr || PdhCollectQueryData(query) != ERROR_SUCCESS) return 0;
	PDH_RAW_COUNTER raw {};
	if (PdhGetRawCounterValue(counter, nullptr, &raw) != ERROR_SUCCESS) return 0;
	const LONGLONG now  = raw.FirstValue;
	const uint64_t diff = last >= 0 && now >= last ? static_cast<uint64_t>(now - last) : 0;
	last                = now;
	return diff;
}

// (fork-weave-port, 12-17) The page file's use (PDH "\Paging File(_Total)\% Usage", of its size): "Pages Input" counts
// every hard fault of the whole PC (mapped files, DLLs, the game's archives too), not only page-file reads. A flat page
// file with reads = mapped files read in, not RAM pressure. -1: not known.
inline double PageFilePercent() {
	static PDH_HQUERY   query   = nullptr;
	static PDH_HCOUNTER counter = nullptr;
	static bool         tried   = false;
	if (!tried) {
		tried = true;
		if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS ||
		    PdhAddEnglishCounterW(query, L"\\Paging File(_Total)\\% Usage", 0, &counter) != ERROR_SUCCESS)
			query = nullptr;
	}
	if (query == nullptr || PdhCollectQueryData(query) != ERROR_SUCCESS) return -1.0;
	PDH_FMT_COUNTERVALUE v {};
	if (PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE, nullptr, &v) != ERROR_SUCCESS) return -1.0;
	return v.doubleValue;
}

inline void SampleMemory() {
	MEMORYSTATUSEX status {};
	status.dwLength = sizeof(status);
	PROCESS_MEMORY_COUNTERS_EX process {};
	if (GlobalMemoryStatusEx(&status) == 0 ||
	    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&process), sizeof(process)) == 0)
		return;
	constexpr double Gb    = 1024.0 * 1024.0 * 1024.0;
	const uint64_t   reads = PageReads();
	// (ramsim, port viejo sim-ram3) RAM simulada: el total es el del PC simulado y el lastre (de la prueba, bloqueado) sale
	// de las cifras del emulador. Lo disponible ya es lo que queda de verdad (el lastre no esta disponible).
	if (const uint64_t lastre = LocalPlatform::RamBallastBytes(); lastre != 0) {
		if (const uint64_t sim = LocalPlatform::SimRamVisible(); sim != 0) status.ullTotalPhys = sim;
		process.WorkingSetSize -= std::min<SIZE_T>(process.WorkingSetSize, static_cast<SIZE_T>(lastre));
		process.PrivateUsage -= std::min<SIZE_T>(process.PrivateUsage, static_cast<SIZE_T>(lastre));
	}
	// (ram-desglose, 12-17) El lastre de VRAM (KYTY_SIMULATE_VRAM_MB) tambien se carga al comprometido del proceso (Windows
	// cuenta la memoria de video como comprometida): logs 082954-702/081938-481/075424-956 arrancan con 10.3-11.2 GB
	// comprometidos y los demas con 2.6-3.1 GB; la diferencia (7.6 GB) es el lastre de 7785 MiB. No es RAM: se descuenta.
	if (const uint64_t lastre_vram = LocalPlatform::SimulationBallast(); lastre_vram != 0)
		process.PrivateUsage -= std::min<SIZE_T>(process.PrivateUsage, static_cast<SIZE_T>(lastre_vram));
	std::printf("[ram] disponible %.1f GB de %.1f GB, emulador en RAM %.1f GB, comprometido %.1f GB, memoria del juego "
	            "comprometida %.1f GB%s, lecturas de disco por paginacion %llu%s\n",
	            static_cast<double>(status.ullAvailPhys) / Gb, static_cast<double>(status.ullTotalPhys) / Gb,
	            static_cast<double>(process.WorkingSetSize) / Gb, static_cast<double>(process.PrivateUsage) / Gb,
	            static_cast<double>(NativeMemory::CommittedBytes()) / Gb,
	            NativeMemory::Store().load(std::memory_order_relaxed) != nullptr ? " (mem-nativa)" : " (toda, sin mem-nativa)",
	            static_cast<unsigned long long>(reads), reads > 0 ? " (archivos proyectados; la paginacion real es la linea [ram-pagefile])" : "");
	// (12-21) Lo que de verdad le quedaria al PC simulado: "disponible" es de este PC y cambia con sus otros programas.
	if (const uint64_t sim = LocalPlatform::SimRamVisible(); sim != 0) {
		const double en_uso = static_cast<double>(LocalPlatform::SimRamUsed()) / Gb, visible = static_cast<double>(sim) / Gb;
		std::printf("[ram-sim] en el PC simulado: en uso %.1f GB de %.1f GB (%s %.1f GB); juego y emulador %.1f GB\n", en_uso, visible,
		            en_uso <= visible ? "libres" : "FALTAN", en_uso <= visible ? visible - en_uso : en_uso - visible,
		            static_cast<double>(LocalPlatform::GameRamUsed()) / Gb);
	}
	// (compromiso, 12-21) KYTY_COMMIT_PEREZOSO: lo que la memoria de GPU nunca tocada no compromete (local/native-memory.h).
	static unsigned compromiso_n = 0;
	if (auto* lazy = NativeMemory::Lazy(); lazy != nullptr && compromiso_n++ % 3 == 0) { // (cada 30 s)
		using L = NativeMemory::LazyCommit;
		std::printf("[compromiso] comprometido %.2f GB, reservado sin comprometer %.2f GB (dejado reservado al proyectar, "
		            "total %.2f GB); comprometido despues: por acceso del juego %.2f GB, por el emulador %.2f GB, al reutilizar "
		            "%.2f GB; protecciones guardadas %llu, por la vista del emulador %llu, sin compromiso %llu, reintentos %llu\n",
		            static_cast<double>(NativeMemory::CommittedBytes()) / Gb, static_cast<double>(lazy->ArmedBytes()) / Gb,
		            static_cast<double>(lazy->DeferredBytes()) / Gb, static_cast<double>(lazy->CommittedBy(L::WhyGuest)) / Gb,
		            static_cast<double>(lazy->CommittedBy(L::WhyEmulator)) / Gb,
		            static_cast<double>(lazy->CommittedBy(L::WhyReuse)) / Gb, static_cast<unsigned long long>(lazy->Recorded()),
		            static_cast<unsigned long long>(lazy->Fallbacks()), static_cast<unsigned long long>(lazy->Failures()),
		            static_cast<unsigned long long>(lazy->Retries()));
	}
	// (ram-margen, 12-21) Con la RAM simulada: si el lastre cedio RAM para no dejar a Windows sin memoria, el juego tiene
	// ahora mas RAM que el PC simulado. Se dice aqui, junto a las cifras, para que una partida "sin paginar" no engane.
	if (const uint64_t cedido = LocalPlatform::RamBallastCeded(); cedido != 0)
		std::printf("[ram] OJO simulacion: el lastre ha cedido %.1f GB para dejar margen a Windows; en el PC simulado esos %.1f GB "
		            "faltarian (con los programas que hay abiertos ahora) y el juego estaria paginando\n",
		            static_cast<double>(cedido) / Gb, static_cast<double>(cedido) / Gb);
	// (12-17) Pagefile en uso: si no sube mientras hay lecturas, son archivos proyectados (no falta de RAM).
	if (const double pf = PageFilePercent(); pf >= 0.0)
		std::printf("[ram-pagefile] archivo de paginacion en uso %.1f %% (si no sube con lecturas: son archivos proyectados, no falta de RAM); fallos de pagina del emulador desde el inicio %lu (blandos+duros)\n",
		            pf, static_cast<unsigned long>(process.PageFaultCount));
	if (uint64_t used = 0, budget = 0; VramMiB(&used, &budget)) {
		// (vramfix) DXGI cuenta todo el proceso, tambien el lastre de KYTY_SIMULATE_VRAM_MB (log 20261217-075424-956:
		// 12996 usados = ~5200 reales + 7785 de lastre). Se descuenta aqui.
		const uint64_t lastre = LocalPlatform::SimulationBallast() >> 20u;
		const uint64_t real   = used - std::min(used, lastre);
		std::printf("[vram] used %llu / budget %llu MiB\n", static_cast<unsigned long long>(real),
		            static_cast<unsigned long long>(budget - std::min(budget, lastre)));
		static unsigned n = 0;
		if (n++ % 3 == 0) // cada 30 s
			std::printf("[vram-desglose] proceso %llu MiB = real %llu + lastre de la simulacion %llu (no es del juego); "
			            "reparto del real en la linea 'Video memory' (VMA = juego; plain y driver = FG/SR/swapchain/driver)\n",
			            static_cast<unsigned long long>(used), static_cast<unsigned long long>(real),
			            static_cast<unsigned long long>(lastre));
	}
	std::fflush(stdout);
}
#endif

// The memory lines' thread: started at the first presented frame, every 10 s.
inline void StartMemoryThread() {
#if defined(_WIN32)
	static std::atomic<bool> started {false};
	if (!On() || started.exchange(true)) return;
	std::thread([] {
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
		// (ram-desglose, 12-21) El reparto de la RAM por categorias cada KYTY_RAM_DESGLOSE_S segundos (30), la primera vez a
		// los 30 s; KYTY_RAM_DESGLOSE=0: nada (ni una llamada mas que antes).
		const bool     desglose = RamDesglose::Encendido();
		const uint32_t cada     = desglose ? std::max<uint32_t>(1, RamDesglose::Segundos() / 10) : 0;
		for (uint32_t n = 1;; n++) {
			SampleMemory();
			RutaNormal::Informe(Libs::Graphics::FrameGen::GuestFlips());
			if (Prestamo::Modo() == 2) // (KYTY_PRESTAMO=2: lo comprobado hasta ahora; distintas tiene que ser 0)
				std::printf("[prestamo] comprobadas %llu, distintas %llu, con la memoria cambiando entre medias %llu\n",
				            static_cast<unsigned long long>(Prestamo::g_comprobadas.load(std::memory_order_relaxed)),
				            static_cast<unsigned long long>(Prestamo::g_distintas.load(std::memory_order_relaxed)),
				            static_cast<unsigned long long>(Prestamo::g_movidas.load(std::memory_order_relaxed)));
			if (desglose && n % cada == 0) RamDesglose::Pasada();
			std::this_thread::sleep_for(std::chrono::seconds(10));
		}
	}).detach();
#endif
}

} // namespace Port::Metricas
namespace Libs::Graphics::FrameGen { uint64_t GuestFlips(); uint64_t TakeGuestFlipMaxNs(); uint64_t GeneratedPresents(); } // (frame-gen.cpp)
namespace Port::Metricas {

// Each presented frame (present thread): the [fps] line once a second.
inline void Presented() {
	if (!On()) return;
	using Clock = std::chrono::steady_clock;
	static Clock::time_point last {}, second {};
	static uint32_t          frames = 0, over17 = 0, over25 = 0;
	static double            sum_ms = 0.0, max_ms = 0.0;
	const auto               now    = Clock::now();
	if (last == Clock::time_point {}) {
		last = second = now;
		StartMemoryThread();
		return;
	}
	const double ms = std::chrono::duration<double, std::milli>(now - last).count();
	last            = now;
	frames++;
	sum_ms += ms;
	max_ms = std::max(max_ms, ms);
	if (ms > 17.0) over17++;
	if (ms > 25.0) over25++;
	if (now - second >= std::chrono::seconds(1)) {
		// (fork-weave-fgfix, 12-17) The presents count FFX's generated frames too (AMD frame generation presents them on
		// its own thread, never through here): its swapchain's present count beyond ours (FrameGen::GeneratedPresents).
		static uint64_t generated_before = Libs::Graphics::FrameGen::GeneratedPresents();
		const uint64_t  generated_now    = Libs::Graphics::FrameGen::GeneratedPresents();
		// (Its count against ours can step back a frame or two: only what it gains is added.)
		if (generated_now > generated_before) {
			frames += static_cast<uint32_t>(generated_now - generated_before);
			generated_before = generated_now;
		}
		// (Traído de kytyps5) [fps-juego]: only the game's own flips (guest flips: swapchain.cpp takes each one, FrameGen::
		// TakeScene), not repeated presents nor generated frames.
		// (fork-weave-port, 12-17) [fps] counts the game's REAL frames too (the guest flips; the HUD / F8 reads its mean):
		// the presents went on the end of the line, so a repeated present or a generated frame never shows as fps.
		static uint64_t flips_before = Libs::Graphics::FrameGen::GuestFlips();
		const uint64_t  flips_now    = Libs::Graphics::FrameGen::GuestFlips();
		const uint64_t  flips        = flips_now - flips_before;
		flips_before                 = flips_now;
		const double    secs         = std::chrono::duration<double>(now - second).count();
		const double    flip_max_ms  = Libs::Graphics::FrameGen::TakeGuestFlipMaxNs() / 1e6;
		const double    flip_mean_ms = flips != 0 ? secs * 1000.0 / static_cast<double>(flips) : 0.0;
		if (flips != 0) {
			std::printf("[fps] %llu frames: mean %.1f ms, max %.1f, over 17 ms: %u, over 25 ms: %u | reales del juego; "
			            "presentaciones %u\n",
			            static_cast<unsigned long long>(flips), flip_mean_ms, flip_max_ms, over17, over25, frames);
		} else {
			std::printf("[fps] %u frames: mean %.1f ms, max %.1f, over 17 ms: %u, over 25 ms: %u | presentaciones (sin flips del "
			            "juego)\n",
			            frames, sum_ms / frames, max_ms, over17, over25);
		}
		std::printf("[fps-juego] %llu flips del juego (%.1f/s): media %.2f ms, max %.2f ms entre flips | presentaciones: %u\n",
		            static_cast<unsigned long long>(flips), flips / secs, flip_mean_ms, flip_max_ms, frames);
		std::fflush(stdout);
		second = now;
		frames = over17 = over25 = 0;
		sum_ms = max_ms = 0.0;
	}
}

} // namespace Port::Metricas
