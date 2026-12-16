#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLAPOLITICA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLAPOLITICA_H_
// (int-weave2-b, docs §43) La resolucion de buferes de la ruta de tabla (local/table-xpr.inc, TableBlocks) como UNA
// plantilla de politica: Politica::Serie (el hilo de render, lo de hoy) y Politica::Worker (un hilo de trabajo).
// Misma funcion `Resuelve<Pol>` para los dos; con Serie las ramas `if constexpr (Pol::worker)` desaparecen.
// Generico (sin tipos de Kyty): el Entorno da las consultas de la cache (el emulador: BufferCache/PageManager; la
// simulacion tests/TablaWorkerSim.cpp: las suyas).
//
// Decisiones por V# (las de TableBlocks):
//  solo lectura: memoria escrita por la GPU -> Serie ObtainBuffer | Worker HUECO (GpuEscrita)
//                escrita por la CPU y pequena (<= TopeAnillo) -> copia al anillo (RingCopy). Serie: su anillo.
//                    Worker: SU anillo (16 MiB, parcelas de 1 MiB) con la prueba de mt/copiaT.h (epocas antes y despues)
//                escrita por la CPU y grande, o sin bufer -> Serie ObtainBuffer | Worker HUECO (Obtener)
//                limpia con bufer que la cubre -> direccion del bufer (las dos)
//  escrito por el shader: bufer vivo que lo cubre, sin paginas sucias -> direccion + efecto "marca escrita por la GPU"
//                    (Serie: en el acto; Worker: el efecto va con la orden y lo aplica la serie al reproducirla)
//                otro caso -> Serie ObtainBuffer | Worker HUECO (Obtener)
// El Worker NUNCA escribe en las caches (ni memo `held`, ni registro de buferes, ni marcas): lo estructural es de la serie,
// con mt/safepoint.h (Para <= 40 us; si no, la escritura de la memo se omite: solo cuesta velocidad).
// Antes de reproducir una orden del Worker la serie llama `Valida` (en orden, con el estado de ese punto): comprueba que
// la serie, en ese punto, habria dado EXACTAMENTE la misma salida (mismo tipo, misma direccion o mismos bytes) sin hacer
// nada estructural. Si no: la draw es hueco y la hace la serie en su sitio.
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

namespace Libs::Graphics::Mt::TablaPol {

// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): src/local/weave.h (Weave::Ordered / Weave::Worker, RingBytes,
// SlabBytes, RingAlign). Serie = su Ordered; Worker = su Worker.
namespace Politica {
struct Serie {
	static constexpr bool worker = false;
};
struct Worker {
	static constexpr bool worker = true;
};
using Ordered = Serie;
} // namespace Politica
inline constexpr uint64_t RingBytes = uint64_t {16} << 20u, SlabBytes = uint64_t {1} << 20u, RingAlign = 256;

enum Motivo : uint32_t {
	Ninguno = 0,
	Obtener,      // ObtainBuffer (subida, bufer nuevo o registro): estructural
	GpuEscrita,   // memoria escrita por la GPU: la CPU no puede leer aun lo que producira
	AnilloLleno,  // sin parcela libre en el anillo del worker (sin esperar)
	Parada,       // la serie pidio un punto seguro: la draw se deja
	Grande,       // copia mayor que la parcela
	Invalida,     // la validacion en orden fallo (cambio entre medias)
	Tarde,        // el worker no llego a tiempo: el segmento lo hizo la serie
	Imagen,       // (b2) V# con formato: la cache de texturas no se lee desde el worker
	Concurrente,  // (b2) lectura que no se puede proteger con EBR (KYTY_ASYNC_COMPUTE, policy1 split) o sin seccion
	NumMotivos
};
// Huecos del worker por motivo (TableBlocksT<Worker>; los lee el log [mt-weave]).
inline std::array<std::atomic<uint64_t>, NumMotivos> g_huecos {};
inline void Nota(Motivo m) noexcept { g_huecos[m].fetch_add(1, std::memory_order_relaxed); }
inline const char* Nombre(uint32_t m) {
	static const char* n[] = {"ninguno", "obtener (estructural)", "memoria escrita por la GPU", "anillo lleno",
	                          "punto seguro", "copia grande", "validacion en orden", "tarde",
	                          "formateado (cache de texturas)", "sin proteccion concurrente"};
	return m < NumMotivos ? n[m] : "?";
}

inline constexpr uint64_t TopeAnillo = 64 * 1024; // BufferCache::CACHING_PAGESIZE: rango pequeno -> copia al anillo
inline constexpr uint32_t MaxRegiones = 4;

// Errores metidos a proposito (simulacion). Apagados en el emulador.
struct Controles {
	bool constante_antes = false; // el worker copia la constante ANTES de leer las epocas de observacion/region
	bool anillo_antes    = false; // el anillo reutiliza una parcela que la GPU aun no consumio
	bool cache_sin_punto = false; // la serie escribe la memo compartida sin punto seguro
	bool sin_validar     = false; // la serie reproduce sin validar
};

enum class Tipo : uint8_t { Nulo, Bufer, Anillo };

// Lo que la draw lee por el V# (lo que va al bloque). Anillo: `host` apunta a los bytes en el anillo de quien copio.
struct Slot {
	Tipo           tipo   = Tipo::Nulo;
	bool           marca  = false; // efecto en orden: marcar [dir, dir+tam) escrito por la GPU
	uint64_t       device = 0;
	const uint8_t* host   = nullptr;
	uint64_t       dir = 0, tam = 0;
};

// Prueba del worker (mt/copiaT.h: epoca de observacion + epocas de las regiones; mas registro y bufer).
struct Prueba {
	uint64_t obs = 0, reg = 0;
	uint32_t n   = 0;
	uint64_t region[MaxRegiones] {};
	uint64_t epoca[MaxRegiones] {};
};

struct Vs {
	uint64_t clave = 0; // hash de las 4 palabras del V#
	uint64_t dir = 0, tam = 0;
	bool     escrito = false;
};

// Memo compartida (`held` de TableXpr): la escribe SOLO la serie, bajo punto seguro; el worker la lee dentro de su seccion.
struct Held {
	uint64_t clave = 0, dir = 0, tam = 0, device = 0, reg = 0, cpu = 0;
	uint64_t suma  = 0; // comprobacion (lecturas rotas: solo para la simulacion)
	[[nodiscard]] uint64_t Suma() const noexcept { return clave * 31 ^ dir * 7 ^ tam * 13 ^ device * 3 ^ reg * 5 ^ cpu; }
};

// Anillo de subida de UN worker: `n` parcelas de `cap` bytes; cada parcela recuerda el numero de orden de la ultima draw
// que la usa; se reutiliza solo cuando la GPU consumio hasta ahi (`hecho`, publicado por la serie). Nunca espera.
class AnilloParcelas {
public:
	AnilloParcelas(uint32_t n, uint64_t cap, Controles c = {}): m_mem(uint64_t {n} * cap), m_seq(n), m_n(n), m_cap(cap), m_c(c) {
		for (auto& s: m_seq) s = 0;
	}
	// Toma la parcela siguiente para un segmento cuya ultima draw es `fin`. false: ocupada (hueco AnilloLleno).
	[[nodiscard]] bool Toma(uint64_t fin, const std::atomic<uint64_t>& hecho) {
		const uint32_t p = m_sig % m_n;
		if (!m_c.anillo_antes && m_seq[p] != 0 && hecho.load(std::memory_order_acquire) < m_seq[p]) return false;
		m_seq[p] = fin + 1;
		++m_sig;
		m_act = p;
		m_off = 0;
		m_ok  = true;
		return true;
	}
	void Suelta() noexcept { m_ok = false; }
	[[nodiscard]] uint8_t* Map(uint64_t tam) {
		if (!m_ok) return nullptr;
		const uint64_t a = (m_off + 15) & ~uint64_t {15};
		if (a + tam > m_cap) return nullptr;
		m_off = a + tam;
		return m_mem.data() + uint64_t {m_act} * m_cap + a;
	}
	[[nodiscard]] uint64_t Base() const noexcept { return 0x7000'0000'0000ull; }
	[[nodiscard]] uint64_t Device(const uint8_t* p) const noexcept { return Base() + static_cast<uint64_t>(p - m_mem.data()); }

private:
	std::vector<uint8_t>  m_mem;
	std::vector<uint64_t> m_seq;
	uint32_t              m_n, m_sig = 0, m_act = 0;
	uint64_t              m_cap, m_off = 0;
	bool                  m_ok = false;
	Controles             m_c;
};

// Anillo de la serie (el de hoy, GetTableUploadBuffer): Map sin parcelas.
template <class Ent>
struct AnilloSerie {
	Ent& e;
	[[nodiscard]] uint8_t* Map(uint64_t tam) { return e.MapSerie(tam); }
	[[nodiscard]] uint64_t Device(const uint8_t* p) const { return e.DeviceSerie(p); }
};

// Lee las epocas (observacion + regiones) del rango.
template <class Ent>
[[nodiscard]] bool LeePrueba(const Ent& e, uint64_t dir, uint64_t tam, Prueba& p) {
	p.obs = e.Observacion();
	const uint64_t r0 = dir / e.TamRegion(), r1 = (dir + tam - 1) / e.TamRegion();
	if (r1 - r0 + 1 > MaxRegiones) return false;
	p.n = static_cast<uint32_t>(r1 - r0 + 1);
	for (uint32_t i = 0; i < p.n; ++i) {
		p.region[i] = r0 + i;
		p.epoca[i]  = e.EpocaRegion(p.region[i]);
		if (p.epoca[i] & 1u) return false; // escritura de la CPU en curso
	}
	return true;
}
template <class Ent>
[[nodiscard]] bool IgualPrueba(const Ent& e, const Prueba& p) {
	if (e.Observacion() != p.obs) return false;
	for (uint32_t i = 0; i < p.n; ++i)
		if (e.EpocaRegion(p.region[i]) != p.epoca[i]) return false;
	return true;
}

// LA ruta. Serie: hace lo estructural (Obtiene, marca, memo) en el acto. Worker: hueco o efecto diferido.
// `ent` Entorno; `anillo` AnilloSerie o AnilloParcelas; devuelve el motivo del hueco (Ninguno = resuelto en `s`).
template <class Pol, class Ent, class Anillo>
[[nodiscard]] Motivo Resuelve(Ent& ent, Anillo& anillo, const Vs& v, Slot& s, Prueba& p, const Controles& c = {}) {
	s = {};
	s.dir = v.dir;
	s.tam = v.tam;
	if (v.tam == 0) return Ninguno; // bufer nulo
	if (v.escrito) {
		uint64_t dev = 0;
		if (ent.BuscaBufer(v.dir, v.tam, dev) && !ent.CpuSucia(v.dir, v.tam)) {
			s.tipo   = Tipo::Bufer;
			s.device = dev;
			s.marca  = true;
			if constexpr (!Pol::worker) ent.MarcaGpu(v.dir, v.tam);
			return Ninguno;
		}
		if constexpr (Pol::worker) return Obtener;
		s.tipo   = Tipo::Bufer;
		s.device = ent.Obtiene(v.dir, v.tam);
		s.marca  = true;
		ent.MarcaGpu(v.dir, v.tam);
		return Ninguno;
	}
	// Memo (held) de un bufer limpio: misma respuesta que la busqueda si sus terminos se mantienen.
	if (const Held* h = ent.LeeHeld(v.clave); h != nullptr && h->clave == v.clave && h->dir == v.dir && h->tam == v.tam) {
		if constexpr (Pol::worker) ent.NotaRota(h->suma != h->Suma());
		if (h->reg == ent.Registro(v.dir, v.tam) && h->cpu == ent.EpocaCpu(v.dir, v.tam) && !ent.CpuSucia(v.dir, v.tam) &&
		    !ent.GpuEscrita(v.dir, v.tam)) {
			uint64_t dev = 0;
			if (ent.BuscaBufer(v.dir, v.tam, dev) && dev == h->device) {
				s.tipo   = Tipo::Bufer;
				s.device = dev;
				return Ninguno;
			}
		}
	}
	if (ent.GpuEscrita(v.dir, v.tam)) {
		if constexpr (Pol::worker) return GpuEscrita;
		s.tipo   = Tipo::Bufer;
		s.device = ent.Obtiene(v.dir, v.tam);
		return Ninguno;
	}
	if (ent.CpuSucia(v.dir, v.tam)) {
		if (v.tam <= TopeAnillo) {
			uint8_t* m = anillo.Map(v.tam);
			if (m == nullptr) {
				if constexpr (Pol::worker) return AnilloLleno;
			} else {
				if constexpr (Pol::worker) {
					// mt/copiaT.h: epocas -> copia -> epocas. (Control 1: copia y luego UNA lectura de epocas.)
					if (!c.constante_antes) {
						Prueba q;
						if (!LeePrueba(ent, v.dir, v.tam, p)) return Invalida;
						ent.Lee(v.dir, m, v.tam);
						if (!LeePrueba(ent, v.dir, v.tam, q) || !IgualPrueba(ent, p)) return Invalida;
					} else {
						ent.Lee(v.dir, m, v.tam);
						if (!LeePrueba(ent, v.dir, v.tam, p)) return Invalida;
					}
				} else {
					ent.Lee(v.dir, m, v.tam);
				}
				s.tipo   = Tipo::Anillo;
				s.host   = m;
				s.device = anillo.Device(m);
				return Ninguno;
			}
		} else if constexpr (Pol::worker)
			return Grande;
		s.tipo   = Tipo::Bufer;
		s.device = ent.Obtiene(v.dir, v.tam);
		return Ninguno;
	}
	uint64_t dev = 0;
	if (ent.BuscaBufer(v.dir, v.tam, dev)) {
		s.tipo   = Tipo::Bufer;
		s.device = dev;
		if constexpr (!Pol::worker) ent.GuardaHeld(v, dev); // estructural: la serie, con punto seguro
		return Ninguno;
	}
	if constexpr (Pol::worker) return Obtener;
	s.tipo   = Tipo::Bufer;
	s.device = ent.Obtiene(v.dir, v.tam);
	return Ninguno;
}

// Serie, en orden, antes de reproducir el slot de un worker: ¿daria la serie ahora esta misma salida sin nada estructural?
template <class Ent>
[[nodiscard]] bool Valida(const Ent& ent, const Vs& v, const Slot& s, const Prueba& p) {
	if (v.tam == 0) return s.tipo == Tipo::Nulo;
	uint64_t dev = 0;
	switch (s.tipo) {
	case Tipo::Bufer:
		if (v.escrito) return ent.BuscaBufer(v.dir, v.tam, dev) && dev == s.device && !ent.CpuSucia(v.dir, v.tam);
		return !ent.GpuEscrita(v.dir, v.tam) && !ent.CpuSucia(v.dir, v.tam) && ent.BuscaBufer(v.dir, v.tam, dev) &&
		       dev == s.device;
	case Tipo::Anillo:
		// Los bytes copiados siguen siendo los del juego (copiaT) y la serie tambien copiaria (sucia, sin GPU).
		return IgualPrueba(ent, p) && !ent.GpuEscrita(v.dir, v.tam) && ent.CpuSucia(v.dir, v.tam);
	default: return false;
	}
}

// Grabacion "aparte" del worker: sus ordenes en un bufer propio; la serie las reproduce dentro del primario en orden
// (sin secundarios: sin vkCmdExecuteCommands ni su purga de estado dinamico).
template <class Orden>
struct Grabacion {
	std::vector<Orden> ordenes;
	void               Graba(const Orden& o) { ordenes.push_back(o); }
	template <class Primario>
	void Reproduce(size_t i, Primario& primario) const {
		primario.push_back(ordenes[i]);
	}
	void Limpia() { ordenes.clear(); }
};

} // namespace Libs::Graphics::Mt::TablaPol

#endif
