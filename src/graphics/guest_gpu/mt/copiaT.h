#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_COPIAT_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_COPIAT_H_
// (int-cachet, docs §41, arreglo 1) Copia propia de T de un rango que la CPU escribio (el "fallo de bufer" por paginas
// sucias): T copia los bytes de la memoria del juego a SU anillo (memoria visible y coherente) y la draw lee esa copia,
// como RingCopy de la ruta de tabla (local/table-xpr.inc) hace para la serie. Generico (sin tipos de Kyty): lo usa
// tests/CopiaTSim.cpp tal cual.
//
// Por que es correcto (el argumento de RingCopy): entre dos puntos de observacion del juego (PageManager::
// ObservationEpoch) la CPU no reescribe lo que lee el trabajo de GPU de ese envio; toda escritura de la CPU sobre la
// memoria vigilada mueve ANTES la epoca de su region (falta de pagina / NoteHostWrite). Protocolo:
//  T (Copia): lee las epocas (observacion + region de cada pagina del rango) -> copia -> vuelve a leerlas. Si alguna
//    cambio, la copia puede estar a medias: HUECO. Si no, guarda la prueba (epocas) con la copia. (Una pagina ya escribible
//    no mueve la epoca de su region al volver a escribirse: lo que lo cubre es la de OBSERVACION, que el juego mueve antes
//    de reescribir lo que lee un envio ya mandado.)
//  Serie (Valida, en orden, antes de ejecutar el segmento): las epocas siguen iguales -> la memoria del juego sigue siendo
//    la que T copio (ninguna escritura de la CPU desde entonces) y ninguna pagina escrita por la GPU (lo comprueba el
//    llamador bajo el cerrojo: IsRegionGpuModified). Si no: el segmento vuelve a la serie.
//  Anillo: cada reserva lleva el tick del envio en que se ejecuta; solo se reutiliza memoria de ticks ya terminados.
#include <atomic>
#include <cstdint>
#include <cstring>

namespace Libs::Graphics::Mt::CopiaT {

inline constexpr uint32_t MaxRegiones = 4; // rangos de hasta 3 regiones de 4 MiB + 1 (si no: hueco)
inline constexpr uint64_t MaxBytes    = 256 * 1024; // copia maxima por rango (mas grande: hueco; no es una constante)

// Controles de la simulacion (errores a proposito). Apagados en el emulador.
struct Controles {
	bool sin_observacion = false; // la serie no compara la epoca de observacion (escritura del juego sin detectar)
	bool reusar_antes    = false; // el anillo reutiliza memoria de un envio sin terminar
	bool copia_corta     = false; // copia 4 bytes menos del rango
};

struct Prueba {
	uint64_t obs = 0;                 // epoca de observacion (== la del envio)
	uint32_t n   = 0;                 // regiones
	uint64_t region[MaxRegiones] {};  // indice de region
	uint64_t epoca[MaxRegiones] {};   // su epoca de CPU
};

// Fuente de epocas (el emulador: PageManager::ObservationEpoch y MemoryTracker::MhRegionEpoch; la sim: la suya).
// bool Region(uint64_t region, uint64_t& epoca) const;  uint64_t Observacion() const;  uint64_t TamRegion() const.
template <class Fuente>
[[nodiscard]] bool Lee(const Fuente& f, uint64_t dir, uint64_t tam, Prueba& p) {
	p.obs = f.Observacion();
	const uint64_t r0 = dir / f.TamRegion(), r1 = (dir + tam - 1) / f.TamRegion();
	if (r1 - r0 + 1 > MaxRegiones) return false;
	p.n = static_cast<uint32_t>(r1 - r0 + 1);
	for (uint32_t i = 0; i < p.n; ++i) {
		p.region[i] = r0 + i;
		if (!f.Region(p.region[i], p.epoca[i])) return false;
	}
	return true;
}
template <class Fuente>
[[nodiscard]] bool Igual(const Fuente& f, const Prueba& p) {
	if (f.Observacion() != p.obs) return false;
	for (uint32_t i = 0; i < p.n; ++i) {
		uint64_t e = 0;
		if (!f.Region(p.region[i], e) || e != p.epoca[i]) return false;
	}
	return true;
}

// Anillo de UN hilo T (solo su hilo reserva; `completado` lo publica quien ve terminar los envios). Memoria contigua,
// reservas en orden; cada bloque recuerda su tick. Sin sitio: false (hueco), nunca espera.
class Anillo {
public:
	Anillo(uint8_t* mem, uint64_t cap, Controles c = {}): m_mem(mem), m_cap(cap), m_c(c) {}
	[[nodiscard]] uint8_t* Memoria() const noexcept { return m_mem; }
	// T: reserva `tam` (alineado a 256) para un envio con `tick`. `completado`: ultimo tick terminado por la GPU.
	[[nodiscard]] bool Reserva(uint64_t tam, uint64_t tick, uint64_t completado, uint64_t& off) {
		tam = (tam + 255) & ~uint64_t {255};
		if (tam > m_cap / 2) return false;
		Libera(completado);
		uint64_t cab = m_cab % m_cap;
		if (cab + tam > m_cap) { // salta al principio: el hueco del final cuenta como usado con este tick
			if (!Cabe(m_cap - cab + tam)) return false;
			Apunta(m_cap - cab, tick);
			cab = 0;
		} else if (!Cabe(tam)) {
			return false;
		}
		off = cab;
		Apunta(tam, tick);
		return true;
	}
	// T: devuelve lo reservado desde `marca` (la draw corto). Solo lo del final.
	[[nodiscard]] uint64_t Marca() const noexcept { return m_cab; }
	void Devuelve(uint64_t marca) {
		while (m_nb > 0 && m_cab > marca) {
			const Bloque& b = m_b[(m_ib + m_nb - 1) % MaxBloques];
			m_cab -= b.tam, --m_nb;
		}
	}
	uint64_t usados_max = 0;

private:
	static constexpr uint32_t MaxBloques = 1u << 14;
	struct Bloque {
		uint64_t tam, tick;
	};
	[[nodiscard]] bool Cabe(uint64_t tam) const noexcept { return m_cab - m_cola + tam <= m_cap && m_nb < MaxBloques; }
	void Apunta(uint64_t tam, uint64_t tick) {
		m_b[(m_ib + m_nb) % MaxBloques] = {tam, tick};
		++m_nb, m_cab += tam;
		usados_max = m_cab - m_cola > usados_max ? m_cab - m_cola : usados_max;
	}
	void Libera(uint64_t completado) {
		while (m_nb > 0 && (m_c.reusar_antes || m_b[m_ib].tick <= completado)) {
			m_cola += m_b[m_ib].tam;
			m_ib = (m_ib + 1) % MaxBloques, --m_nb;
		}
	}
	uint8_t*  m_mem;
	uint64_t  m_cap;
	Controles m_c;
	uint64_t  m_cab = 0, m_cola = 0; // bytes totales reservados / liberados (monotonos)
	Bloque    m_b[MaxBloques] {};
	uint32_t  m_ib = 0, m_nb = 0;
};

enum class Res : uint8_t { Copiada, Grande, Epocas, Anillo, Cambio };

// T: la copia con su prueba. `src`: la memoria del juego (lecturas relajadas: puede cambiar a la vez; si cambia, las
// epocas lo delatan). Sin efectos fuera del anillo del hilo.
template <class Fuente>
[[nodiscard]] Res Copia(const Fuente& f, Anillo& a, const uint8_t* src, uint64_t dir, uint64_t tam, uint64_t tick,
                        uint64_t completado, uint64_t obs_envio, uint64_t& off, Prueba& p, Controles c = {}) {
	if (tam == 0 || tam > MaxBytes) return Res::Grande;
	if (!Lee(f, dir, tam, p)) return Res::Epocas;
	// La observacion de cuando el juego MANDO el envio: si ya se movio, el juego pudo reescribir lo que este envio lee
	// (los bytes serian los del siguiente). Sin esto la copia seria de otro envio (lo caza CopiaTSim).
	if (!c.sin_observacion && p.obs != obs_envio) return Res::Cambio;
	std::atomic_thread_fence(std::memory_order_seq_cst); // (epocas antes que los bytes)
	const uint64_t marca = a.Marca();
	if (!a.Reserva(tam, tick, completado, off)) return Res::Anillo;
	const uint64_t n = c.copia_corta && tam > 4 ? tam - 4 : tam;
	f.CopiaBytes(a.Memoria() + off, src, n); // (el emulador: memcpy; la sim: lecturas atomicas relajadas, sin carrera de datos)
	std::atomic_thread_fence(std::memory_order_seq_cst); // (bytes antes que la relectura)
	if (!Igual(f, p)) { // (adelanta el hueco: Valida lo veria igual, las epocas solo crecen)
		a.Devuelve(marca);
		return Res::Cambio;
	}
	return Res::Copiada;
}

// Serie (en orden, antes de ejecutar el segmento de la draw): la memoria sigue siendo la copiada.
// `tick_copia` / `tick_ejecuta`: el envio de la copia y el del segmento (la copia solo vale para su envio, como RingCopy).
template <class Fuente>
[[nodiscard]] bool Valida(const Fuente& f, const Prueba& p, uint64_t tick_copia, uint64_t tick_ejecuta, Controles c = {}) {
	if (tick_copia != tick_ejecuta) return false;
	if (c.sin_observacion) {
		Prueba q = p;
		q.obs    = f.Observacion();
		return Igual(f, q);
	}
	return Igual(f, p);
}

// ---- Lo que corre en el emulador (mt/copiaKyty.h es solo la envoltura con los tipos de Kyty) ----
// Una copia hecha por T: el rango y su prueba.
struct CopiaHecha {
	uint64_t dir = 0, tam = 0;
	Prueba   p {};
};
// T: epocas -> bytes (`sube(src, tam)`: reserva y copia en el anillo del hilo) -> epocas otra vez. `f.Observacion()` en T
// devuelve la observacion de la serie al lanzar la pasada. false: hueco (nada que validar).
template <class Fuente, class Sube>
[[nodiscard]] bool HazConPrueba(const Fuente& f, uint64_t dir, uint64_t tam, uint64_t max_bytes, Sube&& sube, CopiaHecha& out) {
	out.dir = dir, out.tam = tam;
	if (tam == 0 || tam > max_bytes || !Lee(f, dir, tam, out.p)) return false;
	std::atomic_thread_fence(std::memory_order_seq_cst); // (epocas antes que los bytes)
	if (!sube(dir, tam)) return false;
	std::atomic_thread_fence(std::memory_order_seq_cst); // (bytes antes que la relectura)
	return Igual(f, out.p);
}
// Serie (en orden, antes de ejecutar el segmento): `f.Observacion()` = la del hilo de render AHORA; `gpu(dir, tam)`: alguna
// pagina escrita por la GPU (bajo su cerrojo). true: todas las copias de la draw valen.
template <class Fuente, class Gpu, class Rango>
[[nodiscard]] bool ValidaCopias(const Fuente& f, const Rango& copias, Gpu&& gpu, uint64_t* invalidas = nullptr, uint64_t* gpu_n = nullptr) {
	for (const auto& c: copias) {
		if (!Igual(f, c.p)) return invalidas != nullptr && ++*invalidas, false;
		if (gpu(c.dir, c.tam)) return gpu_n != nullptr && ++*gpu_n, false;
	}
	return true;
}

} // namespace Libs::Graphics::Mt::CopiaT

#endif
