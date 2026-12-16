#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOSTATS_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOSTATS_H_
// (kyty-base-multihilo, paso 6b, docs §28) Contadores de la FOTO de estado por draw (mt/fotoEstado.h): solo el hilo de
// render los toca. Sin tipos de Kyty: los imprime el log [mt] (enganche.h).
#include "graphics/guest_gpu/mt/mtCoste.h" // (int-weave-c) [MT-EJECUTA]
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace Libs::Graphics::Mt::Foto {

struct Stats {
	uint64_t dcbs = 0, dcbs_ccb = 0;    // DCB de la cola 0 con foto / sin foto por llevar CCB
	uint64_t fotos = 0;                 // fotos tomadas (una por draw/dispatch de la pasada)
	uint64_t incompletas = 0;           // pasadas que no llegaron al final de la DCB
	uint64_t parcheadas = 0, corte_gpu = 0, corte_escrita = 0, corte_sin_escanear = 0;
	uint64_t espera_inicio_ns = 0, espera_cierre_ns = 0, escaneo_ns = 0; // hilo de render: esperar a la pasada al empezar/acabar una DCB; escanear sus tablas // bloques indirectos: leidos por el registro / pasada parada
	uint64_t sin_espera = 0, ocupadas = 0, no_copiables = 0, copia_ns = 0, en_draw_ns = 0; // (16/12) DCB acabadas sin esperar (copia + abortar); saltadas (pasada ocupada); sin fotos por no copiables; copiar; esperar a que nadie este dentro de una draw // [MT-EJECUTA]
	uint64_t sobre_tope = 0, resync = 0; // draws sin foto por el tope por DCB; emparejados fuera de la ventana
	uint64_t comparadas = 0, iguales = 0, diferencias = 0, sin_foto = 0;
	uint64_t dif_todo = 0; // (diferencias si se compara TODO el estado, como antes)
	uint64_t efectivo_comparadas = 0, efectivo_dif = 0, efectivo_sin_ejecutar = 0; // dispatch: estado con que corre DispatchDirect/Indirect // (KYTY_MT_VERIFICA=1)
	uint64_t pasada_ns = 0, compara_ns = 0, espera_ns = 0, render_ns = 0; // pasada (en su hilo); en el hilo de render: comparar, esperar fotos, lanzar
	uint64_t bytes_foto = 0; // sizeof de una foto (registros de contexto, guardados, uconfig, shader y estado de draw)
	uint64_t bytes_max  = 0; // lo maximo que ocupo el vector de fotos de una DCB
	uint64_t bytes_estado = 0; // (int-weave-c) sizeof(Estado) [MT-EJECUTA]
	uint64_t bytes_delta = 0; // (int-weave-c, §40) bytes de los estados por delta (deltas + claves) [MT-EJECUTA]
	uint32_t frame = 0, frame_log = 0;
	bool     hay_primera = false;
	char     primera[2048] {};
	// Desglose de las diferencias por parte / campo / opcode del paquete (y hueco de user data con su uso por el shader).
	struct Clave {
		char     k[128] {};
		uint64_t n = 0;
	};
	Clave    desglose[48] {};
	uint64_t desglose_otros = 0;
	void     Suma(const char* clave) {
        for (auto& c: desglose) {
            if (c.n != 0 && std::strcmp(c.k, clave) == 0) return void(++c.n);
            if (c.n == 0) {
                std::snprintf(c.k, sizeof c.k, "%s", clave);
                c.n = 1;
                return;
            }
        }
        ++desglose_otros;
	}
};
[[nodiscard]] inline Stats& S() {
	static Stats s;
	return s;
}

// (hilo de render, desde Enganche::Log) Una linea [mt-foto]; reinicia los contadores (la primera diferencia se queda
// hasta que se imprime una vez).
inline void Log(double seg, bool verifica) {
	auto&          s  = S();
	const uint32_t fr = s.frame - s.frame_log;
	const double   f  = fr != 0 ? static_cast<double>(fr) : 1.0;
	std::printf("[mt-foto] %.1f s, %u frames: DCB con foto %llu (sin foto por CCB %llu), fotos %llu (%.0f por frame), "
	            "pasadas incompletas %llu (paradas en tabla escrita por la GPU %llu, por escritura desconocida %llu, por tabla sin escanear %llu; tablas leidas por el registro %llu), sin foto por tope %llu, foto %llu bytes, maximo por DCB %.2f MB; pasada %.3f ms/frame EN SU HILO, hilo de render %.3f ms/frame (lanzar y escanear %.3f, esperar a la pasada al empezar %.3f y al acabar la DCB %.3f)",
	            seg, fr, static_cast<unsigned long long>(s.dcbs), static_cast<unsigned long long>(s.dcbs_ccb),
	            static_cast<unsigned long long>(s.fotos), static_cast<double>(s.fotos) / f, static_cast<unsigned long long>(s.incompletas), static_cast<unsigned long long>(s.corte_gpu),
	            static_cast<unsigned long long>(s.corte_escrita), static_cast<unsigned long long>(s.corte_sin_escanear), static_cast<unsigned long long>(s.parcheadas), static_cast<unsigned long long>(s.sobre_tope),
	            static_cast<unsigned long long>(s.bytes_foto), static_cast<double>(s.bytes_max) / 1048576.0,
	            static_cast<double>(s.pasada_ns) / 1e6 / f,
	            static_cast<double>(s.render_ns + s.espera_inicio_ns + s.espera_cierre_ns + s.espera_ns + s.compara_ns) / 1e6 / f,
	            static_cast<double>(s.render_ns) / 1e6 / f, static_cast<double>(s.espera_inicio_ns) / 1e6 / f,
	            static_cast<double>(s.espera_cierre_ns) / 1e6 / f);
	std::printf("; FOTO POR DELTA %.0f B de media por foto (estado entero %zu B: %.1f %%)", s.fotos != 0 ? static_cast<double>(s.bytes_delta) / static_cast<double>(s.fotos) : 0.0, // [MT-EJECUTA]
	            static_cast<size_t>(s.bytes_estado), s.fotos != 0 ? 100.0 * static_cast<double>(s.bytes_delta) / static_cast<double>(s.fotos) / static_cast<double>(s.bytes_estado != 0 ? s.bytes_estado : 1) : 0.0); // [MT-EJECUTA]
	std::printf("; ESPERAS DEL HILO DE RENDER: DCB acabadas sin esperar %llu, saltadas por pasada ocupada %llu, sin fotos por no copiables %llu, copiar la DCB %.3f ms/frame, esperar fuera de draw %.3f ms/frame", // [MT-EJECUTA]
	            static_cast<unsigned long long>(s.sin_espera), static_cast<unsigned long long>(s.ocupadas), static_cast<unsigned long long>(s.no_copiables), // [MT-EJECUTA]
	            static_cast<double>(s.copia_ns) / 1e6 / f, static_cast<double>(s.en_draw_ns) / 1e6 / f); // [MT-EJECUTA]
	if (verifica)
		std::printf("; VERIFICA (por clase: draw = estado grafico, dispatch = compute): comparadas %llu, iguales %llu, DIFERENCIAS %llu (comparando todo %llu), dispatches al ejecutarse %llu con %llu distintos (%llu sin pasar por DispatchDirect), sin foto %llu, resincronizados %llu, comparar %.3f ms/frame (esperando fotos %.3f)",
		            static_cast<unsigned long long>(s.comparadas), static_cast<unsigned long long>(s.iguales),
		            static_cast<unsigned long long>(s.diferencias), static_cast<unsigned long long>(s.dif_todo),
		            static_cast<unsigned long long>(s.efectivo_comparadas), static_cast<unsigned long long>(s.efectivo_dif),
		            static_cast<unsigned long long>(s.efectivo_sin_ejecutar), static_cast<unsigned long long>(s.sin_foto), static_cast<unsigned long long>(s.resync),
		            static_cast<double>(s.compara_ns) / 1e6 / f, static_cast<double>(s.espera_ns) / 1e6 / f);
	std::printf("\n");
	if (verifica && s.diferencias != 0) {
		Stats::Clave orden[48];
		std::copy(std::begin(s.desglose), std::end(s.desglose), orden);
		std::sort(std::begin(orden), std::end(orden), [](const Stats::Clave& a, const Stats::Clave& b) { return a.n > b.n; });
		std::printf("[mt-foto] desglose de diferencias:");
		for (const auto& c: orden)
			if (c.n != 0) std::printf(" [%s] %llu", c.k, static_cast<unsigned long long>(c.n));
		if (s.desglose_otros != 0) std::printf(" [otras claves] %llu", static_cast<unsigned long long>(s.desglose_otros));
		std::printf("\n");
	}
	if (s.hay_primera) std::printf("[mt-foto] primera diferencia: %s\n", s.primera);
	for (auto& c: s.desglose) c = Stats::Clave {};
	s.desglose_otros = 0;
	s.hay_primera = false;
	s.dcbs = s.dcbs_ccb = s.fotos = s.incompletas = s.parcheadas = s.corte_gpu = s.corte_escrita = s.corte_sin_escanear = s.sobre_tope = s.resync = s.comparadas = s.iguales = s.diferencias = s.sin_foto = 0;
	s.dif_todo = s.efectivo_comparadas = s.efectivo_dif = s.efectivo_sin_ejecutar = 0;
	s.pasada_ns = s.compara_ns = s.espera_ns = s.render_ns = s.bytes_max = 0;
	s.espera_inicio_ns = s.espera_cierre_ns = s.escaneo_ns = 0;
	s.bytes_delta = 0; // [MT-EJECUTA]
	s.sin_espera = s.ocupadas = s.no_copiables = s.copia_ns = s.en_draw_ns = 0; // [MT-EJECUTA]
	::MtCoste::Log(fr); // (int-weave-c, §40) [MT-EJECUTA]
	s.frame_log = s.frame;
}

} // namespace Libs::Graphics::Mt::Foto

#endif
