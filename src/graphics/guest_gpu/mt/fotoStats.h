#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOSTATS_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOSTATS_H_
// (kyty-base-multihilo, paso 6b, docs §28) Contadores de la FOTO de estado por draw (mt/fotoEstado.h): solo el hilo de
// render los toca. Sin tipos de Kyty: los imprime el log [mt] (enganche.h).
#include <cstdint>
#include <cstdio>

namespace Libs::Graphics::Mt::Foto {

struct Stats {
	uint64_t dcbs = 0, dcbs_ccb = 0;    // DCB de la cola 0 con foto / sin foto por llevar CCB
	uint64_t fotos = 0;                 // fotos tomadas (una por draw/dispatch de la pasada)
	uint64_t incompletas = 0;           // pasadas que no llegaron al final de la DCB
	uint64_t sobre_tope = 0, resync = 0; // draws sin foto por el tope por DCB; emparejados fuera de la ventana
	uint64_t comparadas = 0, iguales = 0, diferencias = 0, sin_foto = 0; // (KYTY_MT_VERIFICA=1)
	uint64_t pasada_ns = 0, compara_ns = 0;
	uint64_t bytes_foto = 0; // sizeof de una foto (registros de contexto, guardados, uconfig, shader y estado de draw)
	uint64_t bytes_max  = 0; // lo maximo que ocupo el vector de fotos de una DCB
	uint32_t frame = 0, frame_log = 0;
	bool     hay_primera = false;
	char     primera[512] {};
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
	            "pasadas incompletas %llu, sin foto por tope %llu, foto %llu bytes, maximo por DCB %.2f MB; pasada %.3f ms/frame",
	            seg, fr, static_cast<unsigned long long>(s.dcbs), static_cast<unsigned long long>(s.dcbs_ccb),
	            static_cast<unsigned long long>(s.fotos), static_cast<double>(s.fotos) / f, static_cast<unsigned long long>(s.incompletas), static_cast<unsigned long long>(s.sobre_tope),
	            static_cast<unsigned long long>(s.bytes_foto), static_cast<double>(s.bytes_max) / 1048576.0,
	            static_cast<double>(s.pasada_ns) / 1e6 / f);
	if (verifica)
		std::printf("; VERIFICA: comparadas %llu, iguales %llu, DIFERENCIAS %llu, sin foto %llu, resincronizados %llu, comparar %.3f ms/frame",
		            static_cast<unsigned long long>(s.comparadas), static_cast<unsigned long long>(s.iguales),
		            static_cast<unsigned long long>(s.diferencias), static_cast<unsigned long long>(s.sin_foto), static_cast<unsigned long long>(s.resync),
		            static_cast<double>(s.compara_ns) / 1e6 / f);
	std::printf("\n");
	if (s.hay_primera) std::printf("[mt-foto] primera diferencia: %s\n", s.primera);
	s.hay_primera = false;
	s.dcbs = s.dcbs_ccb = s.fotos = s.incompletas = s.sobre_tope = s.resync = s.comparadas = s.iguales = s.diferencias = s.sin_foto = 0;
	s.pasada_ns = s.compara_ns = s.bytes_max = 0;
	s.frame_log = s.frame;
}

} // namespace Libs::Graphics::Mt::Foto

#endif
