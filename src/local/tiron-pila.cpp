// (tiron-pila, 12-08) KYTY_MUESTREO_TIRON=1: muestreador de pila solo durante los tirones del juego (local/tiron-pila.h).

#include "local/tiron-pila.h"

#include "local/local-platform.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

// (kernel/pthread.cpp, Windows) base del eboot cargado, 0 si el cargador aun no la dio
namespace Libs::LibKernel {
uint64_t JuegoMuestreoEbootBase();
} // namespace Libs::LibKernel
#endif

namespace TironPila {

#if defined(_WIN32)
namespace {

constexpr uint32_t MaxHilos    = 32;
constexpr uint32_t MaxClaves   = 96;
constexpr size_t   Words       = 12;   // pc y hasta 11 llamadores (SampleThread)
constexpr uint32_t MaxDetalle  = 60;   // tirones con detalle por partida
// (tiron-reparto) Antes los 20 detalles se gastaban en los primeros segundos de la llegada al mapa (log 20261208-105551-217:
// los 20 en 8 s) y los tirones de juego normal (40-80 ms, al moverse) nunca se muestreaban. Ahora: como mucho
// MaxPorMinuto detalles por ventana de 60 s, los de llegada a un mundo tambien.
constexpr uint32_t MaxPorMinuto = 12;
constexpr double   MsCarga      = 1e9; // (el usuario: los tirones que importan son justo al llegar a un mundo: se muestrean todos)
constexpr uint32_t MaxVueltas  = 2000; // muestreo de un mismo fotograma: hasta ~2 s (pantallas de carga)
constexpr uint64_t EbootSize   = 0x4000000ull;
constexpr uint64_t EbootDefecto = 0x900000000ull; // (01.007.000, si el cargador no dio la base)

struct Clave {
	uint64_t a[4]; // RIP (bloque de 64 bytes si es del eboot o del emulador) y 3 llamadores fuera del sistema
	uint32_t n;
};
struct Hilo {
	uint64_t handle = 0;
	uint32_t tid    = 0;
	uint64_t lo = 0, hi = 0;
	char     name[40] {};
	// el tiron en curso (solo el hilo muestreador)
	Clave    claves[MaxClaves] {};
	uint32_t usadas = 0, muestras = 0, juego = 0, emu = 0, sis = 0, otro = 0, dormido = 0, sin_sitio = 0;
};

Hilo                  g_hilos[MaxHilos];
std::atomic<uint32_t> g_n {0};
std::mutex            g_reg; // registro y nombres; el muestreador solo lo toma para copiar nombres al imprimir
std::atomic<bool>     g_arrancado {false};
int64_t Umbral() {
	static const int64_t ns = [] {
		const char* v = std::getenv("KYTY_MUESTREO_TIRON");
		const long  n = v != nullptr ? std::strtol(v, nullptr, 10) : 0;
		return n > 1 && n < 10000 ? static_cast<int64_t>(n) * 1000000ll : 25000000ll;
	}();
	return ns;
}

// Fotograma del juego (como [pico-causa]): abierto al salir de sceAgcSuspendPoint, cerrado al entrar.
std::atomic<int64_t>  g_abierto_ns {0};
std::atomic<uint32_t> g_abre_tid {0};
// El ultimo fotograma lento cerrado, para el muestreador: (g_fin_abierto = su g_abierto_ns, se publica el ultimo)
std::atomic<int64_t>  g_fin_abierto {0};
std::atomic<int64_t>  g_fin_dur {0};
std::atomic<uint32_t> g_fin_abre {0}, g_fin_cierra {0};
std::atomic<uint64_t> g_fin_unix {0};

uint64_t g_exe0 = 0, g_exe1 = 0;

struct Modulo {
	uint64_t b, e;
	char     name[48];
	bool     sistema; // ntdll / KernelBase / kernel32: marcos de la espera, no de quien la pide
};
Modulo   g_mod[256];
uint32_t g_nmod = 0;

constexpr int WaitStubs = 16;
uint64_t      g_wait_stub[WaitStubs] {};
int           g_wait_stubs = 0;

int64_t AhoraNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
unsigned long long UnixMs() {
	return static_cast<unsigned long long>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

bool NombreSistema(const char* n) {
	return _stricmp(n, "ntdll.dll") == 0 || _stricmp(n, "KernelBase.dll") == 0 || _stricmp(n, "kernel32.dll") == 0;
}

// Modulos cargados (rangos y nombres), fuera de toda suspension. Tambien rehace las tablas de SampleThread.
void LeeModulos() {
	LocalPlatform::PrepareSampling();
	g_nmod         = 0;
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
	if (snapshot == INVALID_HANDLE_VALUE) return;
	MODULEENTRY32W entry {};
	entry.dwSize = sizeof(entry);
	for (BOOL ok = Module32FirstW(snapshot, &entry); ok != 0 && g_nmod < 256; ok = Module32NextW(snapshot, &entry)) {
		Modulo& m = g_mod[g_nmod++];
		m.b       = reinterpret_cast<uint64_t>(entry.modBaseAddr);
		m.e       = m.b + entry.modBaseSize;
		std::snprintf(m.name, sizeof(m.name), "%ls", entry.szModule);
		m.sistema = NombreSistema(m.name);
	}
	CloseHandle(snapshot);
}

const Modulo* ModuloDe(uint64_t a) {
	for (uint32_t i = 0; i < g_nmod; ++i)
		if (a >= g_mod[i].b && a < g_mod[i].e) return &g_mod[i];
	return nullptr;
}

void ResuelveEsperas() {
	static const char* const ntdll[] = {"NtWaitForSingleObject", "NtWaitForMultipleObjects", "NtWaitForAlertByThreadId",
	                                    "NtDelayExecution", "NtRemoveIoCompletion", "NtRemoveIoCompletionEx",
	                                    "NtSignalAndWaitForSingleObject", "NtWaitForKeyedEvent",
	                                    "NtWaitForWorkViaWorkerFactory", "NtYieldExecution"};
	static const char* const win32u[] = {"NtUserMsgWaitForMultipleObjectsEx", "NtGdiDdDDIWaitForSynchronizationObjectFromCpu"};
	if (HMODULE m = GetModuleHandleA("ntdll.dll"); m != nullptr)
		for (const char* n: ntdll)
			if (auto* a = GetProcAddress(m, n); a != nullptr && g_wait_stubs < WaitStubs)
				g_wait_stub[g_wait_stubs++] = reinterpret_cast<uint64_t>(a);
	if (HMODULE w = GetModuleHandleA("win32u.dll"); w != nullptr)
		for (const char* n: win32u)
			if (auto* a = GetProcAddress(w, n); a != nullptr && g_wait_stubs < WaitStubs)
				g_wait_stub[g_wait_stubs++] = reinterpret_cast<uint64_t>(a);
}
bool Dormido(uint64_t rip) {
	for (int i = 0; i < g_wait_stubs; ++i)
		if (rip >= g_wait_stub[i] && rip < g_wait_stub[i] + 0x20) return true;
	return false;
}

uint64_t EbootBase() {
	const uint64_t b = Libs::LibKernel::JuegoMuestreoEbootBase();
	return b != 0 ? b : EbootDefecto;
}
bool EsEboot(uint64_t a, uint64_t eb) {
	return a >= eb && a < eb + EbootSize;
}
bool EsExe(uint64_t a) {
	return a >= g_exe0 && a < g_exe1;
}

void Nombre(char* out, size_t size, uint64_t a, uint64_t eb) {
	if (a == 0) {
		std::snprintf(out, size, "-");
	} else if (EsEboot(a, eb)) {
		std::snprintf(out, size, "eboot+0x%llx", static_cast<unsigned long long>(a - eb));
	} else if (EsExe(a)) {
		std::snprintf(out, size, "kyty_emulator+0x%llx", static_cast<unsigned long long>(a - g_exe0));
	} else if (const Modulo* m = ModuloDe(a); m != nullptr) {
		std::snprintf(out, size, "%s+0x%llx", m->name, static_cast<unsigned long long>(a - m->b));
	} else {
		std::snprintf(out, size, "0x%llx", static_cast<unsigned long long>(a));
	}
}

void Anota(Hilo& h, const uint64_t* w, uint64_t eb) {
	const uint64_t rip = w[0];
	if (rip == 0) return;
	h.muestras++;
	const Modulo* mr = nullptr;
	if (EsEboot(rip, eb)) h.juego++;
	else if (EsExe(rip)) h.emu++;
	else if ((mr = ModuloDe(rip)) != nullptr && mr->sistema) h.sis++;
	else h.otro++;
	if (Dormido(rip)) h.dormido++;
	Clave k {};
	k.a[0] = EsEboot(rip, eb) || EsExe(rip) ? (rip & ~uint64_t {63}) : rip;
	// 3 llamadores: solo direcciones de codigo conocido (eboot / emulador / un modulo), sin los marcos del sistema
	// (la palabra en rsp de una hoja del juego puede ser un dato: si no es codigo, no cuenta)
	int nk = 1;
	for (size_t i = 1; i < Words && nk < 4; ++i) {
		const uint64_t a = w[i];
		if (a == 0) break;
		if (EsEboot(a, eb) || EsExe(a)) {
			k.a[nk++] = a;
			continue;
		}
		const Modulo* m = ModuloDe(a);
		if (m == nullptr || m->sistema) continue;
		k.a[nk++] = a;
	}
	for (uint32_t i = 0; i < h.usadas; ++i)
		if (std::memcmp(h.claves[i].a, k.a, sizeof(k.a)) == 0) {
			h.claves[i].n++;
			return;
		}
	if (h.usadas < MaxClaves) {
		k.n                  = 1;
		h.claves[h.usadas++] = k;
	} else {
		h.sin_sitio++;
	}
}


// (carga-afin, 12-08) Estado del planificador de trabajos del juego durante el tiron (solo lecturas de memoria del juego,
// cada una comprobada con VirtualQuery). Ghidra/objdump 01.007.000: q = [eboot+0x2ee6550], sch = q+8; sch+0xaa0 workers,
// +0x4c mascara por defecto, +0xab0 + w*16 trabajo en curso del worker w, +0xe90 + w*8 ranura directa, +0xf08 grupos,
// +0xf10 base (0x9220 cada uno): +0x91e0 + w*4 contador por worker, 15 colas de 0x820 (fondo +0x10, cima +0x18), lista de
// esperas 0x85e0 (256 ranuras), lista global 0x79e0 (256). Trabajo: +0x10 funcion (o +0x50), +0xa8 contador esperado,
// +0x118 banderas (8 = atado al worker que lo empieza, 0x83c352), +0x128 mascara de workers. Cargador: [0x2ef9da0] estado
// de ProcessLoadingThreadLoop (1 hueco/cargas, 2 posproceso, 3 listas), [[0x2ef9418]] tope de cargas, [0x2ef9d88] bytes.
uint64_t g_vq_b = 0, g_vq_e = 0;
bool Legible(uint64_t a, uint64_t n) {
	if (a < 0x10000 || a + n < a) return false;
	if (a >= g_vq_b && a + n <= g_vq_e) return true;
	MEMORY_BASIC_INFORMATION mbi {};
	if (VirtualQuery(reinterpret_cast<const void*>(a), &mbi, sizeof(mbi)) == 0) return false;
	if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) return false;
	const uint64_t b = reinterpret_cast<uint64_t>(mbi.BaseAddress), e = b + mbi.RegionSize;
	if (a + n > e) return false;
	g_vq_b = b, g_vq_e = e;
	return true;
}
template <class T>
bool Lee(uint64_t a, T* out) {
	if (!Legible(a, sizeof(T))) return false;
	*out = *reinterpret_cast<const volatile T*>(a);
	return true;
}
uint64_t FuncionTrabajo(uint64_t j) {
	uint64_t f = 0, o = 0;
	if (Lee(j + 0x10, &f) && f != 0 && (f & 1) == 0) return f;
	if (Lee(j + 0x50, &o) && o != 0 && (o & 1) == 0) return o;
	return f;
}
std::string g_sched;     // ultima foto del tiron en curso
std::string g_sched_ini; // primera foto del tiron en curso

std::string FotoPlanificador(uint64_t eb) {
	std::string s;
	char        b[256], fn[96];
	uint64_t    q = 0, sch = 0;
	if (!Lee(eb + 0x2ee6550, &q) || !Lee(q + 8, &sch)) return " planificador ilegible";
	uint64_t nw = 0, grupos = 0;
	uint32_t ng = 0, defecto = 0, estado = 0;
	(void)Lee(sch + 0xaa0, &nw), (void)Lee(sch + 0xf08, &ng), (void)Lee(sch + 0xf10, &grupos), (void)Lee(sch + 0x4c, &defecto);
	if (nw > 32) nw = 32;
	if (ng > 8) ng = 8;
	uint64_t tope_p = 0, presupuesto = 0;
	uint32_t tope = 0;
	(void)Lee(eb + 0x2ef9da0, &estado), (void)Lee(eb + 0x2ef9418, &tope_p), (void)Lee(tope_p, &tope),
	    (void)Lee(eb + 0x2ef9d88, &presupuesto);
	std::snprintf(b, sizeof(b), " cargador estado %u tope %u presupuesto %llu MiB; %llu workers, mascara por defecto 0x%x; en curso:",
	              estado, tope, static_cast<unsigned long long>(presupuesto >> 20), static_cast<unsigned long long>(nw), defecto);
	s += b;
	for (uint64_t w = 0; w < nw; ++w) {
		uint64_t j = 0, directo = 0;
		(void)Lee(sch + 0xab0 + w * 16, &j), (void)Lee(sch + 0xe90 + w * 8, &directo);
		if (j == 0 && directo == 0) continue;
		uint32_t flags = 0, mask = 0;
		(void)Lee(j + 0x118, &flags), (void)Lee(j + 0x128, &mask);
		Nombre(fn, sizeof(fn), j != 0 ? FuncionTrabajo(j) : 0, eb);
		std::snprintf(b, sizeof(b), " w%llu=%s(f 0x%x m 0x%x)%s", static_cast<unsigned long long>(w), fn, flags, mask,
		              directo != 0 ? "+directo" : "");
		s += b;
	}
	for (uint32_t g = 0; g < ng; ++g) {
		const uint64_t base = grupos + static_cast<uint64_t>(g) * 0x9220;
		int64_t        cola = 0;
		for (uint32_t d = 0; d < 15; ++d) {
			int64_t fondo = 0, cima = 0;
			if (Lee(base + d * 0x820 + 0x10, &fondo) && Lee(base + d * 0x820 + 0x18, &cima) && fondo > cima) cola += fondo - cima;
		}
		std::string cont;
		int32_t     suma = 0;
		for (uint64_t w = 0; w < nw; ++w) {
			int32_t c = 0;
			if (Lee(base + 0x91e0 + w * 4, &c) && c != 0) {
				suma += c;
				std::snprintf(b, sizeof(b), "%sw%llu:%d", cont.empty() ? "" : ",", static_cast<unsigned long long>(w), c);
				cont += b;
			}
		}
		uint32_t espera = 0, condicion = 0, atados = 0, global = 0;
		std::string at;
		for (uint32_t k = 0; k < 256; ++k) {
			uint64_t j = 0, gj = 0;
			if (Lee(base + 0x79e0 + k * 8, &gj) && gj != 0) ++global;
			if (!Lee(base + 0x85e0 + k * 8, &j) || j == 0) continue;
			++espera;
			uint64_t ctr = 0;
			uint32_t mask = 0;
			if (Lee(j + 0xa8, &ctr) && ctr != 0) ++condicion;
			if (Lee(j + 0x128, &mask) && mask != 0 && (mask & (mask - 1)) == 0) {
				++atados;
				if (atados <= 3) {
					Nombre(fn, sizeof(fn), FuncionTrabajo(j), eb);
					unsigned long idx = 0;
					_BitScanForward(&idx, mask);
					std::snprintf(b, sizeof(b), "%s%s->w%lu", at.empty() ? "" : ",", fn, idx);
					at += b;
				}
			}
		}
		if (cola == 0 && suma == 0 && espera == 0 && global == 0) continue;
		std::snprintf(b, sizeof(b), " | grupo %u: colas %lld, esperas %u (con contador %u, atadas a 1 worker %u%s%s%s), global %u, contadores %d [",
		              g, static_cast<long long>(cola), espera, condicion, atados, atados != 0 ? ": " : "", at.c_str(), "", global,
		              suma);
		s += b;
		s += cont;
		s += "]";
	}
	return s;
}

void Limpia() {
	const uint32_t n = g_n.load(std::memory_order_acquire);
	for (uint32_t i = 0; i < n; ++i) {
		Hilo& h  = g_hilos[i];
		h.usadas = h.muestras = h.juego = h.emu = h.sis = h.otro = h.dormido = h.sin_sitio = 0;
	}
	g_sched.clear();
	g_sched_ini.clear();
}

// Resumen de 60 s (solo el hilo muestreador)
struct Resumen {
	uint32_t tirones = 0, detalle = 0, sin_muestras = 0;
	double   mayor_ms = 0.0;
	uint64_t muestras[2] {}, juego[2] {}, emu[2] {}, sis[2] {}, dormido[2] {}; // 0 hilos del juego, 1 render
};
Resumen  g_res;
uint32_t g_detalle_total = 0, g_tirones_total = 0;

double Pct(uint64_t a, uint64_t b) {
	return b != 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0;
}

void Informa(int64_t dur_ns, uint32_t abre, uint32_t cierra, unsigned long long unix_ms, uint32_t vueltas, double desde_ms) {
	const double ms = static_cast<double>(dur_ns) / 1e6;
	++g_tirones_total;
	++g_res.tirones;
	g_res.mayor_ms = std::max(g_res.mayor_ms, ms);
	const uint32_t n = g_n.load(std::memory_order_acquire);
	struct Copia {
		char     name[40];
		uint32_t tid;
	};
	Copia nombres[MaxHilos] {};
	{
		std::lock_guard lock(g_reg);
		for (uint32_t i = 0; i < n; ++i) {
			std::memcpy(nombres[i].name, g_hilos[i].name, sizeof(nombres[i].name));
			nombres[i].name[sizeof(nombres[i].name) - 1] = '\0';
			nombres[i].tid                               = g_hilos[i].tid;
		}
	}
	for (uint32_t i = 0; i < n; ++i) {
		const Hilo& h = g_hilos[i];
		const int   g = std::strcmp(nombres[i].name, "render") == 0 ? 1 : 0;
		g_res.muestras[g] += h.muestras, g_res.juego[g] += h.juego, g_res.emu[g] += h.emu, g_res.sis[g] += h.sis,
		    g_res.dormido[g] += h.dormido;
	}
	if (vueltas == 0) ++g_res.sin_muestras;
	if (g_detalle_total >= MaxDetalle) return;
	if (ms >= MsCarga) return; // (tiron-reparto) carga: solo cuenta en el resumen
	{
		static unsigned long long ventana_ms = 0;
		static uint32_t           en_ventana = 0;
		if (unix_ms >= ventana_ms + 60000) ventana_ms = unix_ms, en_ventana = 0;
		if (en_ventana >= MaxPorMinuto) return;
		++en_ventana;
	}
	++g_detalle_total;
	++g_res.detalle;
	const uint64_t eb = EbootBase();
	// orden: el que cierra, el que abre, MainThread, render, y los demas por muestras despiertas
	uint32_t orden[MaxHilos];
	for (uint32_t i = 0; i < n; ++i) orden[i] = i;
	auto rango = [&](uint32_t i) -> int {
		if (nombres[i].tid == cierra) return 0;
		if (nombres[i].tid == abre) return 1;
		if (std::strcmp(nombres[i].name, "MainThread") == 0) return 2;
		if (std::strcmp(nombres[i].name, "render") == 0) return 3;
		return 4;
	};
	std::sort(orden, orden + n, [&](uint32_t x, uint32_t y) {
		const int rx = rango(x), ry = rango(y);
		if (rx != ry) return rx < ry;
		return g_hilos[x].muestras - g_hilos[x].dormido > g_hilos[y].muestras - g_hilos[y].dormido;
	});
	std::string line;
	line.reserve(8192);
	char buf[512];
	std::snprintf(buf, sizeof(buf),
	              "[tiron-pila] tiron %u/%u: fotograma del juego %.1f ms (unix_ms %llu), lo abre el hilo %u y lo cierra el hilo "
	              "%u; muestreado desde %.0f ms, %u vueltas de ~1 ms. Por hilo: muestras (juego / emulador / sistema / otro, "
	              "dormido en espera del nucleo) y las 5 mas frecuentes: veces RIP(bloque 64 B) <- llamador <- llamador <- "
	              "llamador",
	              g_detalle_total, MaxDetalle, ms, unix_ms, abre, cierra, desde_ms, vueltas);
	line += buf;
	if (vueltas == 0) line += " | sin muestras (el fotograma acabo antes de la primera vuelta)";
	for (uint32_t oi = 0; oi < n; ++oi) {
		const uint32_t i = orden[oi];
		Hilo&          h = g_hilos[i];
		if (h.muestras == 0) continue;
		const char* papel = nombres[i].tid == cierra ? (nombres[i].tid == abre ? " (abre y cierra)" : " (cierra)")
		                    : nombres[i].tid == abre ? " (abre)"
		                                             : "";
		std::snprintf(buf, sizeof(buf), " || %s tid %u%s: %u (%.0f / %.0f / %.0f / %.0f %%, dormido %.0f %%)", nombres[i].name,
		              nombres[i].tid, papel, h.muestras, Pct(h.juego, h.muestras), Pct(h.emu, h.muestras),
		              Pct(h.sis, h.muestras), Pct(h.otro, h.muestras), Pct(h.dormido, h.muestras));
		line += buf;
		std::sort(h.claves, h.claves + h.usadas, [](const Clave& x, const Clave& y) { return x.n > y.n; });
		// un hilo casi siempre dormido: solo su espera mas frecuente
		const uint32_t tope = h.dormido * 100 >= h.muestras * 95 ? 1 : 5;
		for (uint32_t c = 0; c < h.usadas && c < tope; ++c) {
			char a0[96], a1[96], a2[96], a3[96];
			Nombre(a0, sizeof(a0), h.claves[c].a[0], eb);
			Nombre(a1, sizeof(a1), h.claves[c].a[1], eb);
			Nombre(a2, sizeof(a2), h.claves[c].a[2], eb);
			Nombre(a3, sizeof(a3), h.claves[c].a[3], eb);
			std::snprintf(buf, sizeof(buf), "%s%ux %s <- %s <- %s <- %s", c == 0 ? ": " : "; ", h.claves[c].n, a0, a1, a2, a3);
			line += buf;
		}
		if (h.sin_sitio != 0) {
			std::snprintf(buf, sizeof(buf), "; (%u muestras sin sitio en la tabla)", h.sin_sitio);
			line += buf;
		}
	}
	if (!g_sched_ini.empty()) {
		line += " || PLANIFICADOR al empezar el muestreo:";
		line += g_sched_ini;
		line += " || PLANIFICADOR ultima foto:";
		line += g_sched;
	}
	line += "\n";
	std::fputs(line.c_str(), stdout);
	std::fflush(stdout);
}

void ResumenLinea() {
	const auto& r = g_res;
	std::printf("[tiron-pila] resumen 60 s: %u fotogramas del juego de %lld ms o mas (el mayor %.1f ms, %u sin muestras), %u con "
	            "detalle (en la partida %u de %u, tirones vistos %u); hilos del juego %llu muestras: juego %.0f %% emulador %.0f "
	            "%% sistema %.0f %%, dormido %.0f %%; render %llu muestras: emulador %.0f %% sistema %.0f %%, dormido %.0f %%\n",
	            r.tirones, static_cast<long long>(Umbral() / 1000000), r.mayor_ms, r.sin_muestras, r.detalle, g_detalle_total,
	            MaxDetalle, g_tirones_total, static_cast<unsigned long long>(r.muestras[0]), Pct(r.juego[0], r.muestras[0]),
	            Pct(r.emu[0], r.muestras[0]), Pct(r.sis[0], r.muestras[0]), Pct(r.dormido[0], r.muestras[0]),
	            static_cast<unsigned long long>(r.muestras[1]), Pct(r.emu[1], r.muestras[1]), Pct(r.sis[1], r.muestras[1]),
	            Pct(r.dormido[1], r.muestras[1]));
	std::fflush(stdout);
	g_res = Resumen {};
}

void Muestreador() {
	LocalPlatform::SetThreadName("Kyty.TironPila");
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); // (tiene que mirar aunque el juego llene las CPU)
	{
		const auto* m = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
		const auto* d = reinterpret_cast<const IMAGE_DOS_HEADER*>(m);
		g_exe0        = reinterpret_cast<uint64_t>(m);
		g_exe1        = g_exe0 + reinterpret_cast<const IMAGE_NT_HEADERS64*>(m + d->e_lfanew)->OptionalHeader.SizeOfImage;
	}
	LeeModulos();
	ResuelveEsperas();
	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	if (timer == nullptr) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
	char exe_path[MAX_PATH] {};
	GetModuleFileNameA(nullptr, exe_path, MAX_PATH);
	std::printf("[tiron-pila] KYTY_MUESTREO_TIRON: fotogramas del juego de %lld ms o mas -> muestreo de pila cada ~1 ms de "
	            "JobWorkers, MainThread, el hilo que abre/cierra el fotograma y el render; una linea [tiron-pila] al acabar "
	            "(tope %u por partida) y un resumen cada 60 s. kyty_emulator+0x... = %s (base 0x%llx; resolver con el .map de "
	            "esta build); eboot+0x... = Ghidra (base del eboot 0x%llx). Temporizador %s. Solo medida.\n",
	            static_cast<long long>(Umbral() / 1000000), MaxDetalle, exe_path, static_cast<unsigned long long>(g_exe0),
	            static_cast<unsigned long long>(EbootBase()), timer != nullptr ? "de alta resolucion" : "Sleep(1)");
	std::fflush(stdout);
	int64_t  muestreando = 0; // g_abierto_ns del fotograma que se esta muestreando (0: ninguno)
	int64_t  informado   = 0;
	uint32_t vueltas     = 0;
	double   desde_ms    = 0.0;
	int64_t  resumen_ns  = AhoraNs();
	int64_t  cerrado_ns  = 0;
	uint64_t w[Words];
	for (;;) {
		if (timer != nullptr) {
			LARGE_INTEGER due {};
			due.QuadPart = -10000; // 1 ms relativo
			if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) != 0) (void)WaitForSingleObject(timer, 20);
			else Sleep(1);
		} else {
			Sleep(1);
		}
		const int64_t now = AhoraNs();
		// 1) un fotograma lento acabo: su linea
		const int64_t fin = g_fin_abierto.load(std::memory_order_acquire);
		if (fin != 0 && fin != informado) {
			informado = fin;
			Informa(g_fin_dur.load(std::memory_order_relaxed), g_fin_abre.load(std::memory_order_relaxed),
			        g_fin_cierra.load(std::memory_order_relaxed), static_cast<unsigned long long>(g_fin_unix.load(std::memory_order_relaxed)),
			        muestreando == fin ? vueltas : 0, muestreando == fin ? desde_ms : 0.0);
			if (muestreando == fin) {
				Limpia();
				muestreando = 0, vueltas = 0, cerrado_ns = 0;
			}
		}
		// 2) el fotograma en curso pasa del umbral: muestrear
		const int64_t abierto = g_abierto_ns.load(std::memory_order_acquire);
		if (abierto != 0 && now - abierto >= Umbral() && abierto != informado) {
			if (muestreando != abierto) {
				Limpia();
				muestreando = abierto, vueltas = 0, cerrado_ns = 0;
				desde_ms    = static_cast<double>(now - abierto) / 1e6;
			}
			if (vueltas < MaxVueltas) {
				++vueltas;
				const uint64_t eb = EbootBase();
				const uint32_t n  = g_n.load(std::memory_order_acquire);
				for (uint32_t i = 0; i < n; ++i) {
					Hilo& h = g_hilos[i];
					if (h.handle == 0) continue;
					std::memset(w, 0, sizeof(w));
					if (LocalPlatform::SampleThread(h.handle, h.lo, h.hi, w, Words)) Anota(h, w, eb);
				}
				// (carga-afin) foto del planificador: al empezar y cada 8 vueltas (solo lecturas, ~0,1 ms)
				if (vueltas == 1 || (vueltas & 7) == 0) {
					g_sched = FotoPlanificador(eb);
					if (vueltas == 1) g_sched_ini = g_sched;
				}
			}
		} else if (muestreando != 0 && abierto != muestreando) {
			// el fotograma muestreado ya se cerro: su linea sale en la vuelta siguiente (paso 1); si en 100 ms no se
			// publico (dos hilos a la vez en SuspendPoint), se descarta
			if (cerrado_ns == 0) cerrado_ns = now;
			else if (now - cerrado_ns > 100000000ll) {
				Limpia();
				muestreando = 0, vueltas = 0, cerrado_ns = 0;
			}
		}
		// 3) resumen cada 60 s (y tablas de modulos al dia: DLL cargadas despues)
		if (now - resumen_ns >= 60000000000ll && muestreando == 0) {
			resumen_ns = now;
			ResumenLinea();
			LeeModulos();
		}
	}
}

void Arranca() {
	if (g_arrancado.exchange(true)) return;
	std::thread(Muestreador).detach();
}

bool NombreValido(const char* name) {
	return std::strncmp(name, "BPE JobWorker", 13) == 0 || std::strcmp(name, "MainThread") == 0 ||
	       std::strcmp(name, "render") == 0 || std::strcmp(name, "SuspendPoint") == 0;
}

} // namespace

void RegistraSlow(const char* name, uint64_t tid64, uint64_t stack_low, uint64_t stack_high) noexcept {
	if (name == nullptr || tid64 == 0) return;
	const auto tid = static_cast<uint32_t>(tid64);
	{
		std::lock_guard lock(g_reg);
		const uint32_t  n = g_n.load(std::memory_order_relaxed);
		for (uint32_t i = 0; i < n; ++i)
			if (g_hilos[i].tid == tid) {
				// ya estaba (renombrado o tambien llama a SuspendPoint): el nombre del juego gana a "SuspendPoint"
				if (std::strcmp(name, "SuspendPoint") != 0 && NombreValido(name))
					std::snprintf(g_hilos[i].name, sizeof(g_hilos[i].name), "%s", name);
				return;
			}
		if (!NombreValido(name) || n >= MaxHilos) return;
		const uint64_t h = LocalPlatform::OpenThreadForSampling(tid);
		if (h == 0) return;
		Hilo& s  = g_hilos[n];
		s.handle = h;
		s.tid    = tid;
		s.lo     = stack_low;
		s.hi     = stack_high;
		std::snprintf(s.name, sizeof(s.name), "%s", name);
		g_n.store(n + 1, std::memory_order_release);
	}
	Arranca();
}

void SuspendSlow(bool entering) noexcept {
	thread_local bool registrado = false;
	const uint32_t    tid        = LocalPlatform::ThreadId();
	if (!registrado) {
		registrado = true;
		RegistraSlow("SuspendPoint", tid, 0, 0);
	}
	const int64_t now = AhoraNs();
	if (!entering) {
		g_abre_tid.store(tid, std::memory_order_relaxed);
		g_abierto_ns.store(now, std::memory_order_release);
		return;
	}
	// primero se publica el fotograma lento y despues se cierra: el muestreador que ve el fotograma cerrado ya lo ve publicado
	const int64_t abierto = g_abierto_ns.load(std::memory_order_acquire);
	if (abierto != 0 && now - abierto >= Umbral()) {
		g_fin_dur.store(now - abierto, std::memory_order_relaxed);
		g_fin_abre.store(g_abre_tid.load(std::memory_order_relaxed), std::memory_order_relaxed);
		g_fin_cierra.store(tid, std::memory_order_relaxed);
		g_fin_unix.store(UnixMs(), std::memory_order_relaxed);
		g_fin_abierto.store(abierto, std::memory_order_release);
	}
	g_abierto_ns.store(0, std::memory_order_release);
}

#else
void RegistraSlow(const char*, uint64_t, uint64_t, uint64_t) noexcept {}
void SuspendSlow(bool) noexcept {}
#endif

} // namespace TironPila
