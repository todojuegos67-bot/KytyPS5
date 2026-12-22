#ifndef EMULATOR_SRC_LOCAL_ETIQUETA_GPU_H_
#define EMULATOR_SRC_LOCAL_ETIQUETA_GPU_H_

// KYTY_ETIQUETA_GPU (render-22): las etiquetas que solo lee la GPU no esperan a las copias de subida pendientes.
//
// Que pasaba. Antes de cada escritura del procesador de comandos en memoria del juego (WriteGuestMemory) el hilo de
// render espera a que Kyty.Upload termine TODAS las copias pendientes (AsyncUpload::Drain, issue #196): el juego puede
// tomar la escritura como "la GPU ha acabado" y reescribir los bufers que esas copias aun leen. Perfil
// 20261222-001148-755 (build 5cebbc556): esa espera es 0,58 ms por fotograma del hilo de render, y 0,48 de ellos entran
// por WRITE_DATA, casi todos en la cola asincrona de computo.
//
// Por que sobra en esas. Ghidra / desensamblado del eboot 01.007.000 (direccion de Ghidra = eboot + 0x100000):
//  - sceAgcAcbWriteData (la version de las colas de computo) solo se llama desde FUN_01e18e30, y con etiqueta solo desde
//    FUN_00a152f0 y FUN_00a151d0. Las dos escriben 8 bytes con valor 1 (WRITE_DATA de 2 dwords).
//  - FUN_00a152f0 (~80 sitios): "espera a que acabe el computo". La etiqueta son 8 bytes reservados dentro del propio
//    bufer de comandos, puestos a 0 y esperados por la MISMA cola con el WAIT_REG_MEM que emite a continuacion; su
//    direccion no sale de la funcion.
//  - FUN_00a151d0 (37 sitios): etiquetas de fin de pase en los bloques por fotograma [ctx+0x110], [ctx+0x118] y
//    [ctx+0x120] (o embebidas). Todas las lecturas de esas ranuras en el ejecutable son sceAgc{Dcb,Acb}WaitRegMem: las
//    esperan otras colas de la GPU. Las unicas ranuras que espera la CPU (FUN_009351b0: +0x120:0x200, +0x118:0x180) las
//    escribe FUN_00a12960 con RELEASE_MEM, que sigue esperando a todas las copias.
// Es decir: ninguna de esas escrituras le dice nada a la CPU del juego. Quien si se lo dice (RELEASE_MEM, los WRITE_DATA de
// la cola de graficos, el reloj de referencia y el fin de fotograma) espera como siempre, y como la cola de copias va en
// orden, espera tambien a las que aqui no se esperaron. Las copias pendientes que lean los 8 bytes de la etiqueta se
// esperan igual (DrainRange): toman el valor viejo, como antes.
//
// Solo con Demon's Souls PPSA0134x 01.007.000 (la version desensamblada); cualquier otra: como antes.
// KYTY_ETIQUETA_GPU: 1 (por defecto) encendido; 0 exactamente como antes; 2 espera como antes pero cuenta y cronometra lo
// que se ahorraria (para comparar en la misma partida). Linea [etiqueta-gpu] cada 5 s.

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace EtiquetaGpu {

enum Modo : uint32_t { Apagado = 0, Encendido = 1, Medir = 2 };

constexpr uint32_t ModoDe(const char* valor) {
	if (valor == nullptr || valor[0] == '\0') return Encendido;
	if (valor[1] == '\0' && valor[0] >= '0' && valor[0] <= '2') return static_cast<uint32_t>(valor[0] - '0');
	return Apagado; // (algo que no se entiende: como antes)
}

// La version cuyo codigo se comprobo.
constexpr bool VersionComprobada(std::string_view titulo, std::string_view version) {
	return titulo == "PPSA01341" && version == "01.007.000";
}

// La escritura es la de FUN_00a151d0 / FUN_00a152f0: cola de computo, WRITE_DATA a memoria (selector 4: el 2 de AGC), direcciones
// consecutivas, 2 dwords, valor 1 en 64 bits, direccion alineada a 8. Cualquier otra forma: no.
constexpr bool SoloLaLeeLaGpu(bool cola_computo, uint32_t selector, bool una_direccion, uint64_t direccion, uint32_t dwords,
                              const uint32_t* datos) {
	return cola_computo && selector == 4 && !una_direccion && dwords == 2 && direccion != 0 && (direccion & 7u) == 0 &&
	       datos[0] == 1 && datos[1] == 0;
}

// Lo que se cuenta. Solo lo toca el hilo de render.
struct Cuenta {
	uint64_t etiquetas = 0, con_pendientes = 0, por_solape = 0, ns_solape = 0;
	uint64_t ns_medidos = 0;               // (modo 2) la espera entera delante de una etiqueta que sobraria
	uint64_t otras = 0, otras_esperan = 0; // las demas escrituras, que esperan a todo
	uint64_t ns_otras = 0;
};
inline Cuenta g_cuenta;

// Una vez por fotograma, en el hilo de render. `fotogramas`: los hechos hasta ahora.
inline void Informe(uint32_t modo, uint64_t fotogramas) {
	if (modo == Apagado) return;
	using Reloj = std::chrono::steady_clock;
	static Reloj::time_point desde {};
	static uint64_t          primeros = 0;
	static Cuenta            antes;
	const auto               ahora = Reloj::now();
	if (desde == Reloj::time_point {}) {
		desde = ahora, primeros = fotogramas, antes = g_cuenta;
		return;
	}
	const double s = std::chrono::duration<double>(ahora - desde).count();
	if (s < 5.0) return;
	const auto&  c = g_cuenta;
	const double n = fotogramas > primeros ? static_cast<double>(fotogramas - primeros) : 1.0;
	const auto   f = [&](uint64_t a, uint64_t b) { return static_cast<double>(a - b) / n; };
	const auto   m = [&](uint64_t a, uint64_t b) { return static_cast<double>(a - b) / n / 1e6; };
	std::printf("[etiqueta-gpu] %.1f s (%.0f fot), KYTY_ETIQUETA_GPU=%u: etiquetas que solo lee la GPU %.1f/fot, con copias "
	            "pendientes %.1f/fot (%s); esperadas porque una copia leia la etiqueta %.2f/fot, %.3f ms/fot | las demas escrituras, "
	            "que esperan a todas las copias: %.1f/fot, con espera %.1f/fot, %.3f ms/fot\n",
	            s, n, modo, f(c.etiquetas, antes.etiquetas), f(c.con_pendientes, antes.con_pendientes),
	            modo == Medir ? "esperadas como antes" : "sin esperar", f(c.por_solape, antes.por_solape),
	            m(c.ns_solape, antes.ns_solape), f(c.otras, antes.otras), f(c.otras_esperan, antes.otras_esperan),
	            m(c.ns_otras, antes.ns_otras));
	if (modo == Medir)
		std::printf("[etiqueta-gpu] medida: esas etiquetas cuestan %.3f ms/fot de espera al hilo de render (con "
		            "KYTY_ETIQUETA_GPU=1 no se esperan)\n",
		            m(c.ns_medidos, antes.ns_medidos));
	desde = ahora, primeros = fotogramas, antes = c;
}

} // namespace EtiquetaGpu

#endif
