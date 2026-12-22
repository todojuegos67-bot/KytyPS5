// Traído de todojuegos67-bot/kytyps5 (GPL-2). (ram-23) La linea [ram-minuto]: cada minuto, de quien es la RAM del proceso, sin
// KYTY_RAM_DESGLOSE y sin parar a nadie. Para que un log normal diga si cada ahorro es verdad.
//
//  - juego: el muestreo de local/ram-vistas.h (las mismas consultas, ya hechas).
//  - privado (total): PrivateWorkingSetSize, una llamada.
//  - su reparto: un recorrido de las ASIGNACIONES del proceso con QueryVirtualMemoryInformation(MemoryRegionInfo), que da de una
//    vez la asignacion entera (VirtualQuery recorre las paginas de la region: fue el tiron de [ram-desglose]), y una muestra de
//    hasta 256 paginas de cada una de 1 MiB o mas con QueryWorkingSetEx, de 32 en 32. 4 asignaciones o un lote cada 5 ms de
//    siesta: ~15 s por minuto de un hilo casi siempre dormido. Cada llamada se mide: si una pasa de 1 ms tres veces, el reparto se
//    apaga en esa sesion (la linea sigue con los totales).
// KYTY_RAM_MINUTO=0 la quita.
#ifndef EMULATOR_SRC_LOCAL_RAM_MINUTO_H_
#define EMULATOR_SRC_LOCAL_RAM_MINUTO_H_

#include "local/ram-emulador.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace RamMinuto {

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_MINUTO");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

constexpr uint64_t MiB = uint64_t {1} << 20u;
enum Parte : uint8_t { Pools = 0, Monton, Grafica, Resto, Partes };

// De quien es una asignacion privada: `comprometido`, su proteccion de origen y la firma de su cabecera (RamEmulador::TipoDe).
inline Parte ParteDe(uint64_t comprometido, uint32_t proteccion, uint32_t firma) {
	const auto tipo = RamEmulador::TipoDe(proteccion, firma);
	if (tipo == RamEmulador::TiGpu) return Grafica;
	if (tipo == RamEmulador::TiMonton) return Monton;
	return comprometido >= RamEmulador::PoolMin ? Pools : Resto;
}
// Que paginas se miran de una asignacion de `tam` bytes: una cada `paso`, 256 como mucho.
inline uint64_t PasoDe(uint64_t tam) {
	constexpr uint64_t Pagina = 4096;
	return std::max(MiB, (tam / 256 + Pagina - 1) / Pagina * Pagina);
}
// Lo que hay en RAM segun las muestras, sin pasar de lo comprometido.
inline uint64_t Estima(uint64_t tam, uint64_t comprometido, uint64_t en_ram, uint64_t miradas) {
	if (miradas == 0) return 0;
	return std::min(comprometido, static_cast<uint64_t>(static_cast<double>(tam) * static_cast<double>(en_ram) / static_cast<double>(miradas)));
}
// Las llamadas lentas: a la tercera de mas de 1 ms, fuera.
struct Freno {
	uint64_t mayor_us = 0;
	uint32_t lentas   = 0;
	void     Nota(uint64_t us) {
        mayor_us = std::max(mayor_us, us);
        lentas += us > 1000 ? 1 : 0;
	}
	[[nodiscard]] bool Fuera() const { return lentas >= 3; }
};

} // namespace RamMinuto

#if defined(_WIN32)
#include "local/local-platform.h"
#include "local/native-memory.h"
#include "local/ram-vistas.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

#include <windows.h>
#include <psapi.h>

namespace RamMinuto {

// (Las dos estructuras con nombre propio: no todas las cabeceras de Windows las traen.)
struct RegionInfo { // WIN32_MEMORY_REGION_INFORMATION
	PVOID  AllocationBase;
	ULONG  AllocationProtect;
	ULONG  Flags; // 1: privada, 2 archivo de datos, 4 imagen, 8 archivo de paginacion, 16 fisica
	SIZE_T RegionSize;
	SIZE_T CommitSize;
};
struct ContadoresEx2 { // PROCESS_MEMORY_COUNTERS_EX2 (Windows 10 22H2 y 11)
	PROCESS_MEMORY_COUNTERS_EX ex;
	SIZE_T                     PrivateWorkingSetSize;
	ULONG64                    SharedCommitUsage;
};
using QueryRegion_t = BOOL(WINAPI*)(HANDLE, const VOID*, int, PVOID, SIZE_T, PSIZE_T);

struct Medida {
	std::array<uint64_t, Partes> en_ram {};
	std::array<uint32_t, Partes> n {};
	bool                         vale = false;
};

inline Medida Recorre(QueryRegion_t consulta, Freno& freno) {
	Medida     m;
	const auto us = [] { return RamVistas::AhoraUs(); };
	uint32_t   n  = 0;
	for (uint64_t at = 0x10000; at < (uint64_t {1} << 47u);) {
		if (freno.Fuera()) return m;
		if (++n % 4 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
		RegionInfo     r {};
		SIZE_T         dado  = 0;
		const uint64_t antes = us();
		const bool     hay   = consulta(GetCurrentProcess(), reinterpret_cast<const void*>(at), 0, &r, sizeof(r), &dado) != 0;
		freno.Nota(us() - antes);
		if (!hay) {
			// Libre: el hueco entero de una vez (VirtualQuery de una region libre no recorre paginas).
			MEMORY_BASIC_INFORMATION mi {};
			if (VirtualQuery(reinterpret_cast<const void*>(at), &mi, sizeof(mi)) != sizeof(mi)) break;
			const uint64_t fin = reinterpret_cast<uint64_t>(mi.BaseAddress) + mi.RegionSize;
			if (fin <= at) break;
			at = fin;
			continue;
		}
		const uint64_t base = reinterpret_cast<uint64_t>(r.AllocationBase), fin = base + r.RegionSize;
		if (fin <= at) break;
		at = fin;
		if ((r.Flags & 1u) == 0 || r.CommitSize < MiB || LocalPlatform::IsRamBallast(base)) continue;
		uint32_t firma = 0;
		SIZE_T   leido = 0;
		if (r.AllocationProtect != 0 && (r.AllocationProtect & (PAGE_GUARD | PAGE_NOACCESS | PAGE_WRITECOMBINE)) == 0 &&
		    (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + 0x10), &firma, sizeof(firma), &leido) == 0 ||
		     leido != sizeof(firma)))
			firma = 0;
		const uint64_t                   paso = PasoDe(r.RegionSize);
		uint64_t                         vistas = 0, dentro = 0;
		PSAPI_WORKING_SET_EX_INFORMATION paginas[32];
		for (uint64_t d = 0; d < r.RegionSize;) {
			DWORD k = 0;
			for (; k < 32 && d < r.RegionSize; ++k, d += paso) {
				paginas[k]                = {};
				paginas[k].VirtualAddress = reinterpret_cast<PVOID>(base + d);
			}
			const uint64_t t0 = us();
			const bool     ok = K32QueryWorkingSetEx(GetCurrentProcess(), paginas, static_cast<DWORD>(k * sizeof(paginas[0]))) != 0;
			freno.Nota(us() - t0);
			for (DWORD i = 0; ok && i < k; ++i) dentro += paginas[i].VirtualAttributes.Valid != 0 ? 1 : 0;
			vistas += ok ? k : 0;
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
			if (freno.Fuera()) return m;
		}
		const auto parte = ParteDe(r.CommitSize, r.AllocationProtect, firma);
		m.en_ram[parte] += Estima(r.RegionSize, r.CommitSize, dentro, vistas);
		m.n[parte]++;
	}
	m.vale = true;
	return m;
}

inline void Linea(QueryRegion_t consulta, Freno& freno) {
	const Medida m = consulta != nullptr && !freno.Fuera() ? Recorre(consulta, freno) : Medida {};
	ContadoresEx2 c {};
	c.ex.cb        = sizeof(c);
	const bool ex2 = K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof(c)) != 0;
	if (!ex2) {
		c.ex.cb = sizeof(c.ex);
		if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c.ex), sizeof(c.ex)) == 0) return;
	}
	const uint64_t lastre  = LocalPlatform::RamBallastBytes();
	const uint64_t ws      = c.ex.WorkingSetSize - std::min<uint64_t>(c.ex.WorkingSetSize, lastre);
	const uint64_t privado = ex2 ? c.PrivateWorkingSetSize - std::min<uint64_t>(c.PrivateWorkingSetSize, lastre) : 0;
	const uint64_t juego   = RamVistas::LaUltima().en_ram.load(std::memory_order_acquire);
	const uint64_t doble   = RamVistas::LaUltima().doble.load(std::memory_order_relaxed);
	uint64_t       anillos = 0;
	auto&          tabla   = RamEmulador::TablaAnillos();
	for (uint32_t i = 0; i < std::min<uint32_t>(tabla.n.load(std::memory_order_relaxed), RamEmulador::MaxAnillos); ++i)
		if (!tabla.a[i].video) anillos += tabla.a[i].bytes.load(std::memory_order_acquire);
	const auto mib = [](uint64_t b) { return static_cast<double>(b) / static_cast<double>(MiB); };
	char       reparto[320];
	if (m.vale)
		std::snprintf(reparto, sizeof(reparto),
		              "pools del driver %.0f en %u, monton de C++ %.0f en %u, visible por la grafica (WC; parte puede ser video) %.0f en %u, "
		              "resto (bloques sueltos, driver) %.0f en %u",
		              mib(m.en_ram[Pools]), m.n[Pools], mib(m.en_ram[Monton]), m.n[Monton], mib(m.en_ram[Grafica]), m.n[Grafica],
		              mib(m.en_ram[Resto]), m.n[Resto]);
	else
		std::snprintf(reparto, sizeof(reparto), "sin reparto (%s)", consulta == nullptr ? "este Windows no lo da" : "una consulta tardaba");
	std::printf("[ram-minuto] en RAM %.0f MiB = juego %.0f (de %.0f mapeados) + contado dos veces %.0f + privado del emulador y del driver "
	            "%.0f%s + exe, dll y archivos %.0f | privado: %s | conocidos: anillos de la grafica %.0f, entradas de la precarga de shaders "
	            "%.0f, caches de pipelines del driver %.0f | consulta mas lenta %llu us (KYTY_RAM_MINUTO=0 la quita)\n",
	            mib(ws), mib(juego), mib(RamVistas::LaUltima().mapeado.load(std::memory_order_relaxed)), mib(doble), mib(privado),
	            ex2 ? "" : " (este Windows no lo da)", mib(ws - std::min(ws, juego + doble + privado)), reparto, mib(anillos),
	            mib(RamEmulador::Bytes()[RamEmulador::EntradasPrefetch].load(std::memory_order_relaxed)),
	            mib(RamEmulador::Bytes()[RamEmulador::CacheDriver].load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(freno.mayor_us));
	std::fflush(stdout);
}

inline void Arranca() {
	static std::atomic<bool> hecho {false};
	if (!Encendido() || hecho.exchange(true)) return;
	std::thread([] {
		LocalPlatform::SetThreadName("Kyty.RamMinuto");
		QueryRegion_t consulta = nullptr;
		if (HMODULE base = GetModuleHandleW(L"kernelbase.dll"); base != nullptr)
			consulta = reinterpret_cast<QueryRegion_t>(reinterpret_cast<void*>(GetProcAddress(base, "QueryVirtualMemoryInformation")));
		Freno freno;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(45));
			Linea(consulta, freno);
		}
	}).detach();
}

} // namespace RamMinuto
#endif // _WIN32

#endif // EMULATOR_SRC_LOCAL_RAM_MINUTO_H_
