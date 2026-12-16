#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACIONAPARTE_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACIONAPARTE_H_
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Este archivo se distribuye bajo GPL-2 como el resto del repo.
// Origen: src/local/weave-recording.inc (Apart: llamadas numeradas de un worker en un bufer propio, Take de partes en
// orden y Replay dentro del flujo del hilo GPU), src/local/weave-recording-api.inc (BeginApart/EndApart,
// SpliceApartPart, ResyncAfterSecondary: tras la parte, cada estado dinamico dos veces con dos valores distintos) y
// src/local/weave-draw.inc (la instanciacion Worker de TableDraw: graba aparte; lo que escribiria en lo compartido va
// como sello/accion que aplica el hilo GPU en su turno, o la draw es hueco).
//
// (int-weave2-b3, docs §44) La GRABACION APARTE de TableDrawT<Worker>: una lista de ordenes NUESTRA (no un secundario,
// sin vkCmdExecuteCommands). El worker graba; la serie toma partes en orden (Toma) y las reproduce dentro del primario
// (Reproduce): bind de pipeline/set/indices, push constants y draws tal cual, y las ACCIONES (efectos diferidos: marca
// de memoria escrita por la GPU, AcquireRenderTargets de la ultima draw de la parte, etc.) con el aplicador de la serie,
// en su sitio del orden. Tras cada parte: purga del estado dinamico (mt/purgaDinamico.h, el arreglo de AMD) y el
// llamador invalida las caches de emision de la serie (pipeline/indices/set ligados), como su "olvidar el estado ligado
// una vez por parte".
// Generico (sin tipos de Kyty): `T` da los tipos de los handles (en el emulador los de vk::; en tests/GrabacionAparteSim
// los suyos). La reproduccion llama a `C` con la interfaz de vk::CommandBuffer que usa TableDraw.
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <type_traits>
#include <vector>

namespace Libs::Graphics::Mt::Aparte {

enum class Op : uint8_t {
	Pipeline,            // bindPipeline(punto, pipeline)
	Set,                 // bindDescriptorSets(punto, layout, 0, 1, &set, 0, nullptr)
	Push,                // pushConstants(layout, etapas, desplazamiento, bytes, datos)
	Indices,             // bindIndexBuffer(bufer, desplazamiento, tipo)
	Draw,                // draw(n, inst, primero, primera_inst)
	DrawIndexed,         // drawIndexed(n, inst, primer_indice, vertex_offset, primera_inst)
	DrawIndirect,        // drawIndirect(bufer, desplazamiento, n, stride)
	DrawIndexedIndirect, // drawIndexedIndirect(bufer, desplazamiento, n, stride)
	Accion,              // efecto diferido: lo aplica la serie en su sitio (Aplicador)
};

// Acciones (lo que la serie hace en orden al reproducir; los datos son del llamador).
enum class Accion : uint16_t {
	MarcaGpu,     // marcar [a, a+b) escrito por la GPU (TableBlocksT<Worker>: Slot::marca)
	Adjuntos,     // AcquireRenderTargets / BeginRendering de la draw (dato = su NativeXprDrawState)
	Barrera,      // ShaderWriteBarrier tras una draw que escribe (EndRendering + barrera)
	Emitido,      // la serie apunta lo que emitio la ultima draw de la parte (cache.emit / table.last_*)
	Dinamico,     // estado dinamico de la draw (NativeXprEmitDynamic con el `same_command` del worker, x)
	Transita,     // NativeXprEmitTargets + TableTransit cuando no esta "en su sitio" (dato = draw state, y = set)
	Comienza,     // BeginRendering(draw_state.rendering) (dato = draw state)
	Prueba,       // al empezar la llamada: x = epoca de registro de buferes, y = epoca de observacion (iguales en la serie)
	Rango,        // un rango que la draw lee: x direccion, y bytes, z epoca de CPU (igual en la serie, sin escritura de GPU)
	Bufer,        // (int-weave-fix2) un V# resuelto por el worker: x direccion, y bytes, z su direccion de dispositivo (la misma
	              // que el bufer que la serie encuentra ahora: mt/tablaLimpio.h ValidaBufer)
	Otra,
};

template <class T>
struct Orden {
	Op                       op   = Op::Draw;
	Accion                   acc  = Accion::Otra;
	uint32_t                 a    = 0, b = 0, c = 0, d = 0;
	int32_t                  e    = 0;
	uint32_t                 push = 0; // (Push) primera palabra en `datos`
	uint64_t                 x = 0, y = 0, z = 0;
	const void*              dato = nullptr;
	typename T::Pipeline     pipeline {};
	typename T::Layout       layout {};
	typename T::Set          set {};
	typename T::Buffer       buffer {};
	typename T::Punto        punto {};
	typename T::Etapas       etapas {};
	typename T::TipoIndice   tipo {};
};

// UNA grabacion aparte (la de un tramo de un worker). Hilo del worker: Graba*, Parte, Cierra. Hilo de render (tras el
// acquire de `cerradas`): Toma y Reproduce. Las partes se toman en orden y sin solaparse (su Take).
template <class T>
class Grabacion {
public:
	using O = Orden<T>;
	// --- worker ---
	void Empieza() {
		m_o.clear(), m_datos.clear(), m_partes.clear();
		m_fallo = false, m_tomado = 0;
		m_cerradas.store(0, std::memory_order_relaxed);
	}
	void Falla() noexcept { m_fallo = true; }
	[[nodiscard]] bool     Fallo() const noexcept { return m_fallo; }
	[[nodiscard]] uint32_t Ordenes() const noexcept { return static_cast<uint32_t>(m_o.size()); }

	// La interfaz de vk::CommandBuffer que usa TableDraw (para escribir `rec.bindPipeline(...)` donde la serie tiene
	// `vk_buffer.bindPipeline(...)` con los mismos argumentos).
	void bindPipeline(typename T::Punto p, typename T::Pipeline pl) {
		O o;
		o.op = Op::Pipeline, o.punto = p, o.pipeline = pl;
		Mete(o);
	}
	void bindDescriptorSets(typename T::Punto p, typename T::Layout l, uint32_t first, uint32_t n, const typename T::Set* s,
	                        uint32_t ndin, const uint32_t* din) {
		if (n != 1 || ndin != 0 || din != nullptr) return Falla(); // (TableDraw liga un set sin dinamicos)
		O o;
		o.op = Op::Set, o.punto = p, o.layout = l, o.a = first, o.set = *s;
		Mete(o);
	}
	void pushConstants(typename T::Layout l, typename T::Etapas et, uint32_t off, uint32_t bytes, const void* datos) {
		if ((bytes & 3u) != 0) return Falla();
		O o;
		o.op = Op::Push, o.layout = l, o.etapas = et, o.a = off, o.b = bytes, o.push = static_cast<uint32_t>(m_datos.size());
		const size_t n = bytes / 4u;
		m_datos.resize(m_datos.size() + n);
		std::memcpy(m_datos.data() + o.push, datos, bytes);
		Mete(o);
	}
	void bindIndexBuffer(typename T::Buffer bf, uint64_t off, typename T::TipoIndice t) {
		O o;
		o.op = Op::Indices, o.buffer = bf, o.x = off, o.tipo = t;
		Mete(o);
	}
	void draw(uint32_t n, uint32_t inst, uint32_t primero, uint32_t primera_inst) {
		O o;
		o.op = Op::Draw, o.a = n, o.b = inst, o.c = primero, o.d = primera_inst;
		Mete(o);
	}
	void drawIndexed(uint32_t n, uint32_t inst, uint32_t primer, int32_t vo, uint32_t primera_inst) {
		O o;
		o.op = Op::DrawIndexed, o.a = n, o.b = inst, o.c = primer, o.e = vo, o.d = primera_inst;
		Mete(o);
	}
	void drawIndirect(typename T::Buffer bf, uint64_t off, uint32_t n, uint32_t stride) {
		O o;
		o.op = Op::DrawIndirect, o.buffer = bf, o.x = off, o.a = n, o.b = stride;
		Mete(o);
	}
	void drawIndexedIndirect(typename T::Buffer bf, uint64_t off, uint32_t n, uint32_t stride) {
		O o;
		o.op = Op::DrawIndexedIndirect, o.buffer = bf, o.x = off, o.a = n, o.b = stride;
		Mete(o);
	}
	// Efecto diferido en su sitio del orden.
	void Acciona(Accion ac, uint64_t x = 0, uint64_t y = 0, const void* dato = nullptr, uint64_t z = 0) {
		O o;
		o.op = Op::Accion, o.acc = ac, o.x = x, o.y = y, o.z = z, o.dato = dato;
		Mete(o);
	}
	// Fin de la llamada (draw de la tabla) numero `llamada` del tramo: las ordenes hasta aqui son suyas.
	void Parte() { m_partes.push_back(static_cast<uint32_t>(m_o.size())); }
	// La llamada en curso fue hueco: sus ordenes fuera (las grabadas desde la ultima Parte).
	void Deshaz() {
		const uint32_t fin = m_partes.empty() ? 0 : m_partes.back();
		uint32_t       push = static_cast<uint32_t>(m_datos.size());
		for (uint32_t k = fin; k < m_o.size(); ++k)
			if (m_o[k].op == Op::Push && m_o[k].push < push) push = m_o[k].push;
		m_o.resize(fin), m_datos.resize(push);
		m_fallo = false;
	}
	[[nodiscard]] uint32_t Llamadas() const noexcept { return static_cast<uint32_t>(m_partes.size()); }
	// Publica (release) las llamadas cerradas: la serie puede tomar partes que acaben en ellas. Las ordenes van en vectores
	// que crecen: el worker publica UNA vez, al acabar de grabar el tramo (despues no escribe mas en esta grabacion).
	void Publica() { m_cerradas.store(static_cast<uint32_t>(m_partes.size()), std::memory_order_release); }

	// --- render ---
	[[nodiscard]] uint32_t Cerradas() const noexcept { return m_cerradas.load(std::memory_order_acquire); }
	// Las llamadas [ini, fin) como la parte siguiente: empieza donde acabo la anterior y estan publicadas.
	[[nodiscard]] bool Toma(uint32_t ini, uint32_t fin) {
		if (m_fallo || ini < m_tomado || ini >= fin || fin > Cerradas()) return false; // (las saltadas no se ejecutan)
		m_tomado = fin;
		return true;
	}
	// Reproduce las ordenes de las llamadas [ini, fin) en `c` (el primario) en orden; las acciones, con `ap(orden)`
	// (bool o void; false = la accion no se pudo aplicar: se para al acabar la llamada ANTERIOR a esa -lo ya grabado de
	// la llamada que fallo queda ligado, sin draw, y lo tapa la purga-). Despues, siempre: `purga(c)` (estado dinamico,
	// mt/purgaDinamico.h, y caches de emision de la serie invalidadas). Devuelve las llamadas reproducidas enteras.
	template <class C, class Ap, class Pu>
	uint32_t Reproduce(uint32_t ini, uint32_t fin, C& c, Ap&& ap, Pu&& purga) const {
		return Reproduce(ini, fin, c, ap, purga, [](uint32_t) { return true; });
	}
	// Igual, con `antes(llamada)` al empezar cada llamada (efectos diferidos de la llamada que no son ordenes: p. ej. las
	// notas trad1 de mt/trad1Diferido.h). false: se para ahi (las anteriores, hechas).
	template <class C, class Ap, class Pu, class An>
	uint32_t Reproduce(uint32_t ini, uint32_t fin, C& c, Ap&& ap, Pu&& purga, An&& antes) const {
		const uint32_t o0 = ini == 0 ? 0 : m_partes[ini - 1], o1 = m_partes[fin - 1];
		uint32_t       llamada = ini;
		if (!antes(ini)) return purga(c), 0u;
		for (uint32_t k = o0; k < o1; ++k) {
			while (llamada < fin && k >= m_partes[llamada]) {
				++llamada;
				if (llamada < fin && !antes(llamada)) {
					purga(c);
					return llamada - ini;
				}
			}
			const O& o = m_o[k];
			switch (o.op) {
			case Op::Pipeline: c.bindPipeline(o.punto, o.pipeline); break;
			case Op::Set: c.bindDescriptorSets(o.punto, o.layout, o.a, 1, &o.set, 0, nullptr); break;
			case Op::Push: c.pushConstants(o.layout, o.etapas, o.a, o.b, m_datos.data() + o.push); break;
			case Op::Indices: c.bindIndexBuffer(o.buffer, o.x, o.tipo); break;
			case Op::Draw: c.draw(o.a, o.b, o.c, o.d); break;
			case Op::DrawIndexed: c.drawIndexed(o.a, o.b, o.c, o.e, o.d); break;
			case Op::DrawIndirect: c.drawIndirect(o.buffer, o.x, o.a, o.b); break;
			case Op::DrawIndexedIndirect: c.drawIndexedIndirect(o.buffer, o.x, o.a, o.b); break;
			case Op::Accion:
				if constexpr (std::is_same_v<decltype(ap(o)), bool>) {
					if (!ap(o)) {
						purga(c);
						return llamada - ini;
					}
				} else
					ap(o);
				break;
			}
		}
		purga(c);
		return fin - ini;
	}
	[[nodiscard]] const O& operator[](uint32_t k) const noexcept { return m_o[k]; }
	// (simulacion: controles) acceso de escritura a las ordenes ya grabadas.
	std::vector<O>& OrdenesMut() noexcept { return m_o; }

private:
	void Mete(const O& o) {
		if (!m_fallo) m_o.push_back(o);
	}
	std::vector<O>        m_o;
	std::vector<uint32_t> m_datos;
	std::vector<uint32_t> m_partes; // fin (en m_o) de cada llamada
	std::atomic<uint32_t> m_cerradas {0};
	uint32_t              m_tomado = 0;
	bool                  m_fallo  = false;
};

// ---- El enganche con el salto (parte A, mt/salto.h) ----
// Una parte hecha por un worker: las draws (fotos) [foto_ini, foto_fin] de la pasada, una llamada de la grabacion por draw
// (llamada k = foto foto_ini + k). El worker la publica (Indice::Publica, release) cuando su grabacion esta cerrada
// (Grabacion::Publica); la serie, al llegar a foto_ini, la VALIDA en orden (`valida`: p. ej. mt/weaveParcela.h
// PruebaTramo + comparacion de registros, del bucle de parcelas) y, si vale, la reproduce y salta el cursor tras foto_fin.
template <class G>
struct ParteHecha {
	G*              grabacion = nullptr;
	const void*     notas     = nullptr; // (efectos diferidos por llamada, p. ej. Trad1Dif::Notas; null: ninguno)
	const uint32_t* paquete   = nullptr; // paquete ORIGINAL de la draw foto_ini (una entrada de otra DCB no casa)
	uint32_t        foto_ini = 0, foto_fin = 0, llamadas = 0, llamada_ini = 0; // (llamadas [llamada_ini, +llamadas) de la grabacion)
	bool        (*valida)(const void* ctx) = nullptr; // (null: no validada: no se toma)
	// Efectos diferidos de la llamada k antes de reproducirla (p. ej. WeaveKyty::AplicaTrad1Llamada); false: esa draw y
	// las siguientes, la serie. null: ninguno (o `notas`).
	bool        (*antes)(const void* ctx, uint32_t llamada) = nullptr;
	const void* ctx = nullptr;
	[[nodiscard]] bool Valida() const { return valida != nullptr && valida(ctx); }
};
// Indice foto -> parte. Worker: Publica (release). Serie: En (acquire) / Quita. Nueva pasada: Limpia (workers parados).
template <class G, uint32_t TopeFotos>
class Indice {
public:
	Indice(): m_p(new std::atomic<ParteHecha<G>*>[TopeFotos]) {
		for (uint32_t k = 0; k < TopeFotos; ++k) m_p[k].store(nullptr, std::memory_order_relaxed);
	}
	void Publica(ParteHecha<G>* p) {
		if (p != nullptr && p->foto_ini < TopeFotos) m_p[p->foto_ini].store(p, std::memory_order_release);
	}
	[[nodiscard]] ParteHecha<G>* En(uint32_t i) const noexcept { return i < TopeFotos ? m_p[i].load(std::memory_order_acquire) : nullptr; }
	void Quita(uint32_t i) noexcept {
		if (i < TopeFotos) m_p[i].store(nullptr, std::memory_order_relaxed);
	}
	void Limpia(uint32_t n) noexcept {
		for (uint32_t k = 0; k < n && k < TopeFotos; ++k) m_p[k].store(nullptr, std::memory_order_relaxed);
	}

private:
	std::unique_ptr<std::atomic<ParteHecha<G>*>[]> m_p;
};

// Huecos de TableDrawT<Worker> por motivo (log [mt-weave]).
enum Hueco : uint32_t {
	HNinguno = 0,
	HModo,       // modos de medida/verificacion activos (mdraw, port-r, trusted-depth, Render1, HwScene, Spec)
	HEvalua,     // TableEvaluate/TableGather escriben el estado de la tabla compartido
	HSet,        // el set no estaba hecho (TableSet crea/escribe la cache de sets) o hace transiciones
	HBloques,    // TableBlocksT<Worker> dio hueco (sus motivos en TablaPol::g_huecos)
	HIndices,    // indices o argumentos que piden ObtainBuffer/subida
	HPipeline,   // pipeline aun no creada (la crea la serie)
	HAdjuntos,   // la pasada de render cambia (AcquireRenderTargets/BeginRendering es de la serie: Accion)
	HEscribe,    // la draw escribe (barrera y fin de pasada: de la serie)
	HGrabacion,  // la grabacion fallo (orden no grabable) o el executor no es un worker
	HBda,        // la draw lee memoria global: PrepareBda (tabla de paginas) es de la serie
	HStore,      // el par/estado aun sin variante (store: de la serie)
	HGpu,        // lee memoria escrita por la GPU (IB, argumentos, V#)
	HSucio,      // lee memoria escrita por la CPU sin copia propia probada (o mayor que el anillo)
	HEpoca,      // epoca de CPU no demostrable (0) o movida durante la copia
	HForma,      // forma de draw que el worker no intenta (decal, otra forma de paquete, captura)
	HResueltas,  // (no es hueco) draws grabadas por un worker
	NumHuecos
};
inline std::atomic<uint64_t> g_huecos[NumHuecos] {};
inline void Nota(Hueco h) noexcept { g_huecos[h].fetch_add(1, std::memory_order_relaxed); }
inline const char* Nombre(uint32_t h) {
	static const char* n[] = {"ninguno", "modo de medida", "evaluacion compartida", "set", "bloques", "indices/argumentos",
	                          "pipeline", "adjuntos", "escribe", "grabacion", "tabla BDA", "store", "memoria GPU", "sucio sin copia", "epoca", "forma", "RESUELTAS"};
	return h < NumHuecos ? n[h] : "?";
}

} // namespace Libs::Graphics::Mt::Aparte

#endif
