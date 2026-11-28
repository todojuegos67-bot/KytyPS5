#ifndef EMULATOR_SRC_LOCAL_BLOQUES_PAR_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_PAR_H_
// (bloques-par) KYTY_BLOQUES_PAR (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks (table-xpr.inc), V# de solo lectura: el juego reparte su memoria dinamica en doble bufer por fotograma
// (Ghidra: FUN_009035e0, 3 MiB, indice alterno en +0x918, espera por etiqueta antes de reusar; llamado desde
// FUN_00a0eb80, pase forward): las palabras de un V# del fotograma N son las del N-2, no las del N-1, y la entrada held
// (una por V# de la tabla) ya tiene las del N-1 => "resolver por palabras". Aqui se guarda cada V# resuelto por
// ObtainBuffer (no copias al anillo: su anillo se reutiliza) en el juego de su paridad de fotograma, clave las palabras;
// en N se busca en el juego de N mod 2 y, si las palabras coinciden, se pone en held y pasa LA MISMA validacion de hoy
// (special, epoca de registro por region de 4 MiB, epoca CPU y reprueba de paginas limpias). Si no la pasa, se resuelve.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/reent.h"
#include "local/techo.h"

namespace BloquesPar {

inline constexpr uint32_t Entries = 4096; // por paridad

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_PAR");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-par] KYTY_BLOQUES_PAR=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-par] KYTY_BLOQUES_PAR=%d (%s): memo de V# leidos por paridad de fotograma (N usa N-2)\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}

struct Tag;
enum Cell : uint32_t { CLook, CHit, CValid, CStore, NCells };
inline void Count(Cell c, uint64_t v = 1) {
	if (Techo::On()) Reent::Add<Tag, NCells>(c, v);
}
// Ventana de 5 s de [techo] (como BloquesChk::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep) {
	const int m = Mode();
	if (m == 0 || frames <= 0) return;
	uint64_t  c[NCells];
	Reent::Take<Tag, NCells>(c);
	const bool was   = g_ab_on.load(std::memory_order_relaxed);
	double     delta = 0, cnt[2] {};
	if (m == 2) {
		struct W {
			bool   b;
			double busy;
		};
		static W      w[4096];
		static size_t k = 0;
		if (keep && k < 4096) w[k++] = {was, busy_ms};
		double sum[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].busy - 0.5 * (w[i - 1].busy + w[i + 1].busy);
				sum[w[i].b ? 1 : 0] += d, cnt[w[i].b ? 1 : 0] += 1;
			}
		const double db = cnt[1] > 0 ? sum[1] / cnt[1] : 0, da = cnt[0] > 0 ? sum[0] / cnt[0] : 0;
		delta = (cnt[0] > 0 && cnt[1] > 0) ? 0.5 * (db - da) : cnt[1] > 0 ? db : -da;
	}
	std::printf("[bloques-par] ventana %s: render ocupado %.2f ms, %.1f fps | buscadas %.0f/fot, palabras iguales %.0f, "
	            "validas (sin resolver) %.0f, guardadas %.0f",
	            m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps, c[CLook] / frames,
	            c[CHit] / frames, c[CValid] / frames, c[CStore] / frames);
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesPar

#endif
