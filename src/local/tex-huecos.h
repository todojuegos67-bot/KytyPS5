#ifndef KYTY_LOCAL_TEX_HUECOS_H_
#define KYTY_LOCAL_TEX_HUECOS_H_

// (TEX-HUECOS) Diagnostico de caras/piel negras en AMD: KYTY_TEX_HUECOS=1 (apagado por defecto; tambien en NVIDIA).
// Cada textura dispersa (nativa por mip, KYTY_TEX_NATIVA, o array por capas, KYTY_RAM_NATIVE_TEX) que un draw lee con un
// mip, la cola de mips o una capa sin memoria de video ligada (se lee como cero = negro) sale UNA vez en el log
// ("[tex-huecos] nueva ..."), y cada 5 s un resumen "[tex-huecos] resumen ...".
// KYTY_TEX_HUECOS_FIX=1 (apagado por defecto; implica el diagnostico): a esas texturas (nativas por mip) se les liga
// memoria a los mips comprometidos que faltan y a la cola antes del draw, y esos mips se vuelven a subir desde la RAM
// (donde cae toda subida a un mip sin ligar). Las demas texturas no cambian.
// Apagado: una sola carga relaxed por textura del draw.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace TexHuecos {

inline uint8_t LeerEstado() {
	const char* d = std::getenv("KYTY_TEX_HUECOS");
	const char* f = std::getenv("KYTY_TEX_HUECOS_FIX");
	const bool  fix = f != nullptr && f[0] == '1';
	const bool  on  = fix || (d != nullptr && d[0] == '1');
	if (on) {
		std::printf("[tex-huecos] encendido: diagnostico%s (KYTY_TEX_HUECOS=1 / KYTY_TEX_HUECOS_FIX=1)\n",
		            fix ? " + arreglo (memoria a los mips/cola que faltan)" : "");
		std::fflush(stdout);
	}
	return static_cast<uint8_t>((on ? 1u : 0u) | (fix ? 2u : 0u));
}
inline std::atomic<uint8_t> g_estado {LeerEstado()};

inline bool On() { return g_estado.load(std::memory_order_relaxed) != 0; }
inline bool Fix() { return (g_estado.load(std::memory_order_relaxed) & 2u) != 0; }

// Hash del shader cuyas texturas se adquieren ahora (RenderExecutor::AcquireImages; solo con el diagnostico encendido).
inline thread_local uint64_t t_shader = 0;

// Contadores (hilo de render).
inline uint64_t c_texturas = 0, c_nativas = 0, c_capas = 0, c_usos = 0, c_cola = 0, c_sin_comp = 0, c_arregladas = 0,
                c_mips_ligados = 0;

inline void Resumen() {
	static auto ultimo = std::chrono::steady_clock::now();
	const auto  ahora  = std::chrono::steady_clock::now();
	if (ahora - ultimo < std::chrono::seconds(5)) return;
	ultimo = ahora;
	std::printf("[tex-huecos] resumen texturas_con_huecos=%llu (nativas %llu, arrays %llu) usos_con_hueco=%llu "
	            "cola_sin_ligar=%llu mips_sin_comprometer=%llu arregladas=%llu mips_ligados_fix=%llu fix=%d\n",
	            static_cast<unsigned long long>(c_texturas), static_cast<unsigned long long>(c_nativas),
	            static_cast<unsigned long long>(c_capas), static_cast<unsigned long long>(c_usos),
	            static_cast<unsigned long long>(c_cola), static_cast<unsigned long long>(c_sin_comp),
	            static_cast<unsigned long long>(c_arregladas), static_cast<unsigned long long>(c_mips_ligados), Fix() ? 1 : 0);
	std::fflush(stdout);
}

} // namespace TexHuecos

#endif
