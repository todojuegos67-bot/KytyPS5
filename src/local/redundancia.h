#pragma once
// (redundancia, 12-11) Censo de trabajo REDUNDANTE en el hilo de render, para decidir con datos antes de construir nada.
// KYTY_REDUNDANCIA=1 lo enciende (apagado por defecto: una lectura de un bool). No cambia nada de lo que se dibuja.
// Linea "[redundancia]" cada 5 s con tres techos (ms/s en el hilo de render; dividir por fps para ms/fot):
//   1. SET_SH_REG: paquetes cuyos valores son TODOS iguales a los ultimos escritos en ese registro (por cola/cp), con el
//      tiempo de sus manejadores (rdtsc solo con el censo). Techo = ese tiempo (saltarlos daria el mismo estado).
//   2. Copias lineales: rama CPU con origen y destino ya iguales (memcmp, 1 de cada 4, sin fallos de lectura) y su
//      tiempo de copia; rama GPU directa con los mismos bytes que la ultima copia directa a ese destino (hash XXH3,
//      1 de cada 4; cota superior: la GPU pudo escribir el destino entre medias).
//   3. Dispatches del camino normal (one-shot): iguales al anterior del camino normal (programa, user SGPR, grupos,
//      modo) y el tiempo de su preparacion. Techo = ese tiempo si la preparacion se pudiera reutilizar.
#include <x86intrin.h>
#include <xxhash.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

namespace Redundancia {

inline int8_t g_on = -1;
[[gnu::noinline]] inline bool Leer() {
	const char* v = std::getenv("KYTY_REDUNDANCIA");
	g_on          = (v != nullptr && v[0] == '1') ? 1 : 0;
	if (g_on != 0) {
		std::printf("[redundancia] KYTY_REDUNDANCIA=1: censo de SET_SH_REG repetidos, copias lineales iguales y dispatches "
		            "repetidos del camino normal; linea [redundancia] cada 5 s (solo cuenta)\n");
		std::fflush(stdout);
	}
	return g_on != 0;
}
[[nodiscard]] inline bool On() { return g_on < 0 ? Leer() : g_on != 0; }

inline double TscUs() {
	static const double v = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(10)) {}
		return static_cast<double>(__rdtsc() - c0) / 10000.0;
	}();
	return v;
}

struct Estado {
	// 1. SET_SH_REG
	uint64_t sh_paq = 0, sh_dw = 0, sh_dw_igual = 0, sh_paq_igual = 0, sh_ciclos = 0, sh_ciclos_igual = 0;
	// 2. copias
	uint64_t cpu_muestra = 0, cpu_igual = 0, cpu_igual_bytes = 0, cpu_ns_igual = 0, cpu_ns_muestra = 0;
	uint64_t dir_muestra = 0, dir_igual = 0, dir_ns_igual = 0, dir_ns_muestra = 0;
	// 3. dispatches del camino normal
	uint64_t ds_n = 0, ds_igual = 0, ds_ciclos = 0, ds_ciclos_igual = 0;
	uint64_t ultimo_ms = 0;
};
inline thread_local Estado* t_e = nullptr;
inline Estado& E() {
	if (t_e == nullptr) t_e = new Estado;
	return *t_e;
}

// ---- 1. SET_SH_REG (sombra de valores crudos por command processor; hasta 8 cp distintos) ----
constexpr uint32_t kShNum = 0x300;
struct Sombra {
	const void* cp = nullptr;
	uint32_t    v[kShNum] {};
	uint8_t     ok[kShNum] {};
};
inline thread_local Sombra* t_sombra = nullptr; // [8]
inline Sombra& SombraDe(const void* cp) {
	if (t_sombra == nullptr) t_sombra = new Sombra[8];
	for (int i = 0; i < 8; ++i)
		if (t_sombra[i].cp == cp) return t_sombra[i];
	for (int i = 0; i < 8; ++i)
		if (t_sombra[i].cp == nullptr) return t_sombra[i].cp = cp, t_sombra[i];
	return t_sombra[0]; // (no pasa: pocas colas)
}
// Antes del manejador: true si todos los valores ya estaban; actualiza la sombra.
inline bool ShAntes(const void* cp, uint32_t off, const uint32_t* vals, uint32_t n) {
	Sombra& s     = SombraDe(cp);
	bool    todos = n != 0;
	auto&   e     = E();
	for (uint32_t i = 0; i < n; ++i) {
		const uint32_t r = off + i;
		if (r >= kShNum) {
			todos = false;
			continue;
		}
		const bool igual = s.ok[r] != 0 && s.v[r] == vals[i];
		e.sh_dw_igual += igual ? 1 : 0;
		todos = todos && igual;
		s.v[r] = vals[i], s.ok[r] = 1;
	}
	e.sh_dw += n, e.sh_paq++;
	e.sh_paq_igual += todos ? 1 : 0;
	return todos;
}
inline void Informe();
inline void ShDespues(bool igual, uint64_t ciclos) {
	auto& e = E();
	e.sh_ciclos += ciclos;
	if (igual) e.sh_ciclos_igual += ciclos;
	Informe();
}

// ---- 2. copias lineales ----
inline thread_local uint32_t t_copia_n = 0;
[[nodiscard]] inline bool CopiaMuestra() { return ((++t_copia_n) & 3u) == 0; }
inline void CopiaCpu(bool igual, uint64_t bytes, uint64_t ns_copia) {
	auto& e = E();
	e.cpu_muestra++, e.cpu_ns_muestra += ns_copia;
	if (igual) e.cpu_igual++, e.cpu_igual_bytes += bytes, e.cpu_ns_igual += ns_copia;
}
inline thread_local std::unordered_map<uint64_t, uint64_t>* t_dir = nullptr; // destino -> hash(tamano, bytes)
inline bool DirectaIgual(uint64_t dst, const void* src, uint64_t size) {
	if (t_dir == nullptr) t_dir = new std::unordered_map<uint64_t, uint64_t>;
	if (t_dir->size() > 65536) t_dir->clear();
	const uint64_t h      = XXH3_64bits_withSeed(src, size, size);
	auto [it, nuevo]      = t_dir->try_emplace(dst, h);
	const bool     igual  = !nuevo && it->second == h;
	it->second            = h;
	return igual;
}
inline void CopiaDirecta(bool igual, uint64_t ns_copia) {
	auto& e = E();
	e.dir_muestra++, e.dir_ns_muestra += ns_copia;
	if (igual) e.dir_igual++, e.dir_ns_igual += ns_copia;
}

// ---- 3. dispatches del camino normal ----
inline thread_local uint64_t t_ds_prev = 0;
inline uint64_t DsClave(uint64_t programa, const uint32_t* sgpr, uint32_t n_sgpr, uint32_t x, uint32_t y, uint32_t z,
                        uint32_t modo, uint64_t indirecto) {
	uint64_t buf[6] = {programa, (static_cast<uint64_t>(x) << 32u) | y, (static_cast<uint64_t>(z) << 32u) | modo, indirecto,
	                   n_sgpr, 0};
	const uint64_t h0 = XXH3_64bits(buf, sizeof(buf));
	return XXH3_64bits_withSeed(sgpr, static_cast<size_t>(n_sgpr) * 4u, h0);
}
struct DsAmbito {
	uint64_t t0 = 0;
	bool     igual = false;
	DsAmbito(bool activo, uint64_t clave) {
		if (!activo) return;
		igual     = clave == t_ds_prev && t_ds_prev != 0;
		t_ds_prev = clave;
		t0        = __rdtsc();
	}
	~DsAmbito() {
		if (t0 == 0) return;
		const uint64_t c = __rdtsc() - t0;
		auto&          e = E();
		e.ds_n++, e.ds_ciclos += c;
		if (igual) e.ds_igual++, e.ds_ciclos_igual += c;
	}
	DsAmbito(const DsAmbito&)            = delete;
	DsAmbito& operator=(const DsAmbito&) = delete;
};

// ---- informe (hilo de render, cada 5 s; se llama desde CopyLinear y desde el dispatch) ----
inline void Informe() {
	static thread_local uint32_t llamadas = 0;
	if ((++llamadas & 255u) != 0) return;
	const uint64_t ahora = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
	auto& e = E();
	if (e.ultimo_ms == 0) e.ultimo_ms = ahora;
	if (ahora - e.ultimo_ms < 5000) return;
	const double s  = static_cast<double>(ahora - e.ultimo_ms) / 1000.0;
	const double tu = TscUs();
	const auto   ms = [&](uint64_t c) { return static_cast<double>(c) / tu / 1000.0 / s; };
	const auto   pc = [](uint64_t a, uint64_t b) { return b ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
	// las copias van en ns, muestreadas 1/4 -> x4
	const auto   msns4 = [&](uint64_t ns) { return static_cast<double>(ns) * 4.0 / 1e6 / s; };
	std::printf("[redundancia] %.1f s | SET_SH_REG %.0f paq/s (%.0f dw/s): dw iguales %.1f%%, paquetes todo-igual %.1f%% | "
	            "manejadores %.3f ms/s, de ellos todo-igual %.3f ms/s (TECHO) | copias CPU muestra %llu: iguales %.1f%% "
	            "(%.1f KB media), su copia %.3f ms/s de %.3f (TECHO) | copias GPU directa muestra %llu: mismos bytes que la "
	            "anterior al destino %.1f%%, su copia %.3f ms/s de %.3f (TECHO, cota superior) | dispatches camino normal "
	            "%.0f/s: iguales al anterior %.1f%%, su preparacion %.3f ms/s de %.3f (TECHO)\n",
	            s, static_cast<double>(e.sh_paq) / s, static_cast<double>(e.sh_dw) / s, pc(e.sh_dw_igual, e.sh_dw),
	            pc(e.sh_paq_igual, e.sh_paq), ms(e.sh_ciclos), ms(e.sh_ciclos_igual),
	            static_cast<unsigned long long>(e.cpu_muestra), pc(e.cpu_igual, e.cpu_muestra),
	            e.cpu_igual ? static_cast<double>(e.cpu_igual_bytes) / 1024.0 / static_cast<double>(e.cpu_igual) : 0.0,
	            msns4(e.cpu_ns_igual), msns4(e.cpu_ns_muestra), static_cast<unsigned long long>(e.dir_muestra),
	            pc(e.dir_igual, e.dir_muestra), msns4(e.dir_ns_igual), msns4(e.dir_ns_muestra), static_cast<double>(e.ds_n) / s,
	            pc(e.ds_igual, e.ds_n), ms(e.ds_ciclos_igual), ms(e.ds_ciclos));
	std::fflush(stdout);
	const uint64_t keep = ahora;
	e                   = Estado {};
	e.ultimo_ms         = keep;
}

} // namespace Redundancia
