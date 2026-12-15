#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_MTTRAD_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_MTTRAD_H_
// (kyty-base-multihilo, paso 3) Contexto del hilo de traduccion (docs/DISENO-MULTIHILO.md §8, §13).
//
// Un traductor solo hace llamadas T. Cada acierto que usa se apunta aqui (para MaterializarAciertos, en orden); el primer
// fallo o la primera llamada que no es T corta el trozo en ese elemento y guarda el motivo. Generico: no depende de tipos
// de Kyty (HitB / TicketI los pone quien lo usa), asi la simulacion (tests/MtOrquestadorSim.cpp) ejerce este mismo codigo.
//
// Sin un `Ambito` abierto en el hilo (siempre, con KYTY_MT=0) `Activo()` es false y nada de esto hace nada.
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace Libs::Graphics::Mt::Trad {

// Motivos de corte (y de "camino actual"). Orden fijo: son indices de los contadores del log [mt].
enum class Motivo : uint8_t {
	Ninguno = 0,
	FalloBufer,      // LookupBufferMh: miss
	FalloImagen,     // ResolveImageMt: sin acierto
	ImagenOpaca,     // el ticket no da vista: la draw no se puede grabar antes de MaterializeImage
	SubidaBufer,     // ObtainBuffer sube datos y protege paginas: es M
	Pipeline,        // crear o esperar un pipeline: es M
	EfectoCompartido, // etiqueta, MarkGpuWritten, lectura de vuelta, estado compartido
	VistaNueva,       // (paso 4) acierto sin vista publicada (TexMt::TablaVistas): crearla es M
	TransicionLayout, // (paso 4) la misma imagen con otro layout en el trozo: barrera dentro del secundario (M)
	PaseEspecial,     // (paso 5a) etiqueta, WAIT_REG_MEM, modo 4, nativos, sombras, tej: camino actual, en orden
	MemoriaGpu,       // (paso 5a) lee memoria que escribio la GPU sin sincronizar: en orden
	FalloPipeline,    // (paso 5a) sin acierto sin cerrojo (FindGraphicsFast/FindComputeFast): crear es M
	PlanDescargado,   // (paso 5b.1) el plan de recursos del programa esta fuera de memoria (weak_ptr caducado)
	FalloPrograma,    // (paso 5b.1) programa de shader sin publicar para esa especializacion: compilar es M
	TexturaSinPublicar, // (paso 5b.2b) T# sin entrada desc-mt (el hilo de render aun no la resolvio): M
	TexturaNoCubierta,  // (paso 5b.2b) textura de almacenamiento, escrita, atomica o de comparacion: M
	// (paso 5-1b punto 3, extractor: caminos especiales, cortados antes de componer; el camino de siempre los hace)
	SaltoShader,        // KYTY_PAINT / skip-shader activos
	DrawVacia,          // la draw no graba nada (cuentas 0, VS invalido, sin topologia, sin destinos, rect-list sin salidas)
	CopiaEspecial,      // ConsumeMetadataColorOperation, DepthToColorCopy, DepthStencilCopy, ResolveColorTargets
	IndicesNoCubiertos, // indices de 8 bits (se expanden en la CPU) o tipo desconocido
	Indirecta,          // argumentos que lee la GPU (gpu_args / IndirectArgs)
	Malla,              // mesh shader
	Captura,            // captura XPR o de fotograma, diagnostico (niebla2)
	PaseNativo,         // grupo 2: flip/composicion (FrameGen), particulas RT, escena RN
	EfectoDraw,         // grupo 3: direct_run, record_draw, escrituras de shader, TableStore/NativeXpr
	LecturaIndices,     // reinicio con indice propio: el camino de siempre recorre el bufer de indices
	FormatoSinPublicar, // formato de profundidad sin publicar en la tabla sin cerrojo
	MemoriaSinMapa,     // rango no comprometido entero (Memory::FullyCommittedMt): ClampRangeSize es M
	Bda,                // lecturas por direccion (uses_dma): PrepareBda es M
	// (paso 5-2, grabacion T en el secundario: mt/grabacion.h)
	BarreraEnSegmento,  // la misma imagen como adjunto y textura, o adjunto en dos pases: en serie iria una barrera
	AnilloLleno,        // anillo del hilo o pools de descriptores sin sitio sin esperar a la GPU
	GrabacionNoCubierta, // algo que la grabacion T no hace (primitiva legacy invalida, handle nulo, pipeline desalojado)
	PaseConLimpieza,    // la draw sigue un pase abierto que limpia: en serie una barrera lo reabriria limpiando otra vez
	GlobalesCambio,     // (revision M2) la tabla BDA (u otro bufer global de AppendNativeWrites) cambio dentro del segmento
	Num
};

[[nodiscard]] inline const char* Nombre(Motivo m) noexcept {
	switch (m) {
		case Motivo::FalloBufer: return "fallo de bufer";
		case Motivo::FalloImagen: return "fallo de imagen";
		case Motivo::ImagenOpaca: return "imagen sin vista hasta materializar";
		case Motivo::SubidaBufer: return "subida de bufer (M)";
		case Motivo::Pipeline: return "pipeline (M)";
		case Motivo::EfectoCompartido: return "efecto compartido (M)";
		case Motivo::VistaNueva: return "vista nueva (M)";
		case Motivo::TransicionLayout: return "transicion de layout en el trozo (M)";
		case Motivo::PaseEspecial: return "pase especial (en orden)";
		case Motivo::MemoriaGpu: return "memoria escrita por la GPU (en orden)";
		case Motivo::FalloPipeline: return "fallo de pipeline (M)";
		case Motivo::PlanDescargado: return "plan de shader descargado (M)";
		case Motivo::FalloPrograma: return "programa de shader sin publicar (M)";
		case Motivo::TexturaSinPublicar: return "textura sin publicar (M)";
		case Motivo::TexturaNoCubierta: return "textura no cubierta: almacenamiento/escrita/atomica/comparacion (M)";
		case Motivo::SaltoShader: return "salto de shader (KYTY_PAINT)";
		case Motivo::DrawVacia: return "draw vacia";
		case Motivo::CopiaEspecial: return "copia especial (metadatos/prof-color/prof-stencil/resolve)";
		case Motivo::IndicesNoCubiertos: return "indices de 8 bits o desconocidos";
		case Motivo::Indirecta: return "draw indirecta";
		case Motivo::Malla: return "mesh shader";
		case Motivo::Captura: return "captura XPR/fotograma/diagnostico";
		case Motivo::PaseNativo: return "pase nativo (flip/composicion, particulas RT, escena RN)";
		case Motivo::EfectoDraw: return "efecto de draw (direct_run, record_draw, escrituras de shader, TableStore/NativeXpr)";
		case Motivo::LecturaIndices: return "reinicio con indice propio (lee indices)";
		case Motivo::FormatoSinPublicar: return "formato de profundidad sin publicar";
		case Motivo::MemoriaSinMapa: return "memoria sin mapa completo (M)";
		case Motivo::Bda: return "lecturas por direccion (BDA, M)";
		case Motivo::BarreraEnSegmento: return "barrera dentro del segmento (adjunto y textura, o dos pases)";
		case Motivo::AnilloLleno: return "anillo o descriptores del hilo sin sitio (sin esperar)";
		case Motivo::GrabacionNoCubierta: return "grabacion T no cubierta";
		case Motivo::PaseConLimpieza: return "sigue un pase con limpieza (en serie, reabierto tras una barrera)";
		case Motivo::GlobalesCambio: return "bufer global de descriptores cambiado en el segmento (tabla BDA)";
		default: return "ninguno";
	}
}

template <class HitB, class TicketI>
struct Ctx {
	std::vector<std::pair<size_t, HitB>>    buferes;  // (elemento, acierto)
	std::vector<std::pair<size_t, TicketI>> imagenes; // (elemento, ticket)
	Motivo                                  corte    = Motivo::Ninguno;
	size_t                                  elem     = 0; // elemento que se traduce ahora
	size_t                                  elem_corte = 0;

	void Limpia() {
		buferes.clear();
		imagenes.clear();
		corte      = Motivo::Ninguno;
		elem       = 0;
		elem_corte = 0;
	}
};

// Puntero opaco al Ctx del hilo (uno por hilo; nunca compartido). Nulo fuera de un traductor.
inline thread_local void* t_ctx = nullptr;

[[nodiscard]] inline bool Activo() noexcept { return t_ctx != nullptr; }

template <class HitB, class TicketI>
[[nodiscard]] inline Ctx<HitB, TicketI>& Actual() noexcept {
	return *static_cast<Ctx<HitB, TicketI>*>(t_ctx);
}

// RAII: instala el Ctx del trozo en este hilo y lo quita al salir (anidar no se permite: un traductor, un trozo).
template <class HitB, class TicketI>
class Ambito {
public:
	explicit Ambito(Ctx<HitB, TicketI>& c) noexcept: m_prev(t_ctx) { t_ctx = &c; }
	~Ambito() { t_ctx = m_prev; }
	Ambito(const Ambito&)            = delete;
	Ambito& operator=(const Ambito&) = delete;

private:
	void* m_prev;
};

// Corta el trozo en el elemento actual (el primer motivo gana). Devuelve false para encadenar con `return`.
template <class HitB, class TicketI>
inline bool Cortar(Motivo m) noexcept {
	auto& c = Actual<HitB, TicketI>();
	if (c.corte == Motivo::Ninguno) {
		c.corte      = m;
		c.elem_corte = c.elem;
	}
	return false;
}

template <class HitB, class TicketI>
inline void ApuntaBufer(const HitB& h) {
	auto& c = Actual<HitB, TicketI>();
	c.buferes.emplace_back(c.elem, h);
}

template <class HitB, class TicketI>
inline void ApuntaImagen(TicketI t) {
	auto& c = Actual<HitB, TicketI>();
	c.imagenes.emplace_back(c.elem, std::move(t));
}

} // namespace Libs::Graphics::Mt::Trad

#endif
