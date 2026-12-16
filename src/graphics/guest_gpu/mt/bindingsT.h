#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_BINDINGST_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_BINDINGST_H_
// (kyty-base-multihilo, paso 2 del enganche, docs §29) PreparedBindings en T: lo que la serie deja en un PreparedBindings
// (PrepareBindingsInto + FindBuffers + RebindBuffers) compuesto SOLO con aciertos de los resolutores sin hilo de render
// (ResolveTextureMt / ResolveSamplerMt / FindBufferMt + FullyCommittedMt / ResolveStorageBufferMt) y la parte pura
// (shader_data). No crea, no sube, no toca el estado de la serie (ni BindImage, ni FrameNativo2Pump, ni LRU). Lo que
// queda para la M: las subidas (flattened_srt, shader_data_buffer: al anillo con Hilo::Sube) y RebindImages.
// Generico sobre la Fuente para que el modelo (tests/BindingsTSim.cpp) pruebe ESTE codigo.
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

namespace Libs::Graphics::Mt::BindingsT {

// Por que no se pudo componer en T (el primero que falla).
enum Motivo : uint32_t { Ok = 0, Textura, Sampler, BuferFuente, Bufer, BuferNativo, NumMotivos };

// (paso 2, d5 por anillo) Un V# de lectura <= 16 KiB: la serie lo copia al bufer de subida si la CPU lo ensucio (y la GPU
// no) o usa el de la cache si no. T no puede saberlo: reserva en SU anillo el hueco (tam, alineado) y apunta el V# ahi;
// la M (hilo de render, en orden, donde la serie llamaria a ObtainBuffer) decide: sucio -> copia los bytes del juego a ese
// hueco (el V# queda en el anillo); limpio -> reescribe el V# al bufer de la cache (y su desplazamiento en shader_data).
struct Pendiente {
	uint32_t i = 0;        // V# de la etapa
	uint64_t dir = 0, tam = 0;
	uint64_t off = 0;      // en el anillo
};
// Anillo de T (memoria del hilo; con la grabacion, el del Hilo). Marca/Vuelve: lo de una etapa que corta se devuelve.
class AnilloT {
public:
	void     Configura(uint8_t* mem, uint64_t cap) noexcept { m_mem = mem, m_cap = cap, m_cabeza = 0; }
	void     Reinicia() noexcept { m_cabeza = 0; }
	uint64_t Marca() const noexcept { return m_cabeza; }
	void     Vuelve(uint64_t m) noexcept { m_cabeza = m; }
	uint8_t* Memoria() const noexcept { return m_mem; }
	// false: sin sitio (el V# corta: motivo Bufer, detalle 6).
	[[nodiscard]] bool Reserva(uint64_t tam, uint64_t alin, uint64_t& off) noexcept {
		const uint64_t a = alin == 0 ? 1 : alin;
		const uint64_t o = (m_cabeza + a - 1) / a * a;
		if (o > m_cap || tam > m_cap - o) return false;
		off = o, m_cabeza = o + tam;
		return true;
	}

private:
	uint8_t* m_mem = nullptr;
	uint64_t m_cap = 0, m_cabeza = 0;
};
// M: lo pendiente de una etapa compuesta en T, en orden. Mf: bool Sucio(const Pendiente&); bool Copia(const Pendiente&) (bytes del
// juego al hueco); bool Cache(i, const Src&, Vista&, uint32_t& desp) (lo que la serie daria sin copiar); void
// ReponeDesp(P&, i, desp). false: no se pudo (la etapa vuelve a la serie).
template <typename Mf, typename P>
[[nodiscard]] bool MaterializaSubidas(Mf& m, std::span<const Pendiente> pend, P& out) {
	for (const auto& p: pend) {
		if (m.Sucio(p)) {
			if (!m.Copia(p)) return false;
			continue; // (el V# ya apunta al hueco, con desplazamiento 0)
		}
		uint32_t desp = 0;
		if (!m.Cache(p.i, out.buffer_sources[p.i], out.buffers[p.i], desp)) return false;
		m.ReponeDesp(out, p.i, desp);
	}
	return true;
}
// Detalle por motivo (la Fuente lo deja en `detalle`): textura = `why` de ResolveTextureMt (1 no muestreada: almacenamiento,
// escrita, atomica o comparacion; 2 sin estado; 3 sin entrada publicada u otro T# en su hueco; 4 epoca; 5 la imagen ya no
// vale); V# = 1 escrito, 2 atomico, 3 sin VkBuffer registrado / lectura de vuelta / rango, 5 de lectura <= 16 KiB sin
// anillo (ya no: va por el anillo), 6 anillo de T lleno.
constexpr uint32_t NumDetalles = 8;
inline const char* NombreMotivo(uint32_t m) {
	switch (m) {
		case Ok: return "ok";
		case Textura: return "textura sin acierto";
		case Sampler: return "sampler sin decision publicada";
		case BuferFuente: return "V# no comprometido o sin bufer registrado";
		case Bufer: return "V# sin VkBuffer";
		case BuferNativo: return "V# de solo lectura por camino nativo posible (MallaNativa/FrameNativo2: M)";
		default: return "?";
	}
}

// F: Fuente con
//   uint32_t NumImagenes(), NumSamplers(), NumBuferes();
//   bool Imagen(i, Img&), Sampler(i, const Prep&, Smp&), FuenteBufer(i, Src&), Bufer(i, const Src&, Vista&, uint32_t& desp);
//   bool Pequeno(i, const Src&) (V# de lectura <= 16 KiB) y bool Reserva(i, const Src&, Vista&) (hueco en el anillo, apuntado
//   como Pendiente: false = anillo lleno);
//   bool Nativo(i, const Src&): la serie podria tomar ese V# de otro sitio que la cache (ObtainBuffer: MallaNativa::Lookup,
//   FrameNativo2Obtain: crean/importan = M) -> no se compone;
//   void Datos(Prep&) (shader_data sin desplazamientos), void Desplazamiento(Prep&, i, desp), void Palabras(Prep&)
// P: el PreparedBindings (o el del modelo) con images / samplers / buffer_sources / buffers (vectores).
template <typename F, typename P>
Motivo Compone(F& f, P& out) {
	out.images.clear(), out.samplers.clear(), out.buffer_sources.clear(), out.buffers.clear();
	const uint32_t ni = f.NumImagenes();
	out.images.resize(ni);
	for (uint32_t i = 0; i < ni; ++i)
		if (!f.Imagen(i, out.images[i])) return Textura;
	const uint32_t ns = f.NumSamplers();
	out.samplers.resize(ns);
	for (uint32_t i = 0; i < ns; ++i)
		if (!f.Sampler(i, out, out.samplers[i])) return Sampler;
	f.Datos(out);
	const uint32_t nb = f.NumBuferes();
	out.buffer_sources.resize(nb);
	for (uint32_t i = 0; i < nb; ++i)
		if (!f.FuenteBufer(i, out.buffer_sources[i])) return BuferFuente;
	out.buffers.resize(nb);
	for (uint32_t i = 0; i < nb; ++i) {
		uint32_t desp = 0;
		if (f.Nativo(i, out.buffer_sources[i])) return BuferNativo;
		if (f.Pequeno(i, out.buffer_sources[i])) { // (d5 por anillo: hueco en el anillo de T; la M decide)
			if (!f.Reserva(i, out.buffer_sources[i], out.buffers[i])) return Bufer;
			f.Desplazamiento(out, i, 0);
			continue;
		}
		if (!f.Bufer(i, out.buffer_sources[i], out.buffers[i], desp)) return Bufer;
		f.Desplazamiento(out, i, desp);
	}
	f.Palabras(out);
	return Ok;
}

// Lo que cuenta el verificador (hilo de render). Campo de la primera diferencia: 0 nada.
enum Campo : uint32_t { Igual = 0, CImagen, CVista, CSampler, CFuente, CBufer, CDatos, CGds, NumCampos };
inline const char* NombreCampo(uint32_t c) {
	static const char* n[] = {"igual", "imagen", "rango de vista (desc.view_info)", "sampler", "V# (direccion/tam/id)", "V# (VkBuffer/desp)",
	                          "shader_data", "gds"};
	return c < NumCampos ? n[c] : "?";
}
struct Stats {
	uint64_t etapas = 0, compuestas = 0, iguales = 0, dif = 0;
	uint64_t motivo[NumMotivos] {};
	uint64_t detalle[NumMotivos][NumDetalles] {};
	uint64_t campo[NumCampos] {};
	void Nota(Motivo m, Campo c, uint32_t det = 0) {
		++etapas, ++motivo[m], ++detalle[m][det < NumDetalles ? det : 0];
		if (m != Ok) return;
		++compuestas, ++campo[c];
		if (c == Igual) ++iguales;
		else ++dif;
	}
	void Log(const char* donde) const {
		std::printf("[mt-bindt] %s: etapas %llu, compuestas en T %llu (%.1f %%), iguales %llu, DIFERENCIAS %llu", donde,
		            static_cast<unsigned long long>(etapas), static_cast<unsigned long long>(compuestas),
		            etapas != 0 ? 100.0 * static_cast<double>(compuestas) / static_cast<double>(etapas) : 0.0,
		            static_cast<unsigned long long>(iguales), static_cast<unsigned long long>(dif));
		for (uint32_t c = 1; c < NumCampos; ++c)
			if (campo[c] != 0) std::printf(" [%s %llu]", NombreCampo(c), static_cast<unsigned long long>(campo[c]));
		std::printf(" | sin componer:");
		for (uint32_t m = 1; m < NumMotivos; ++m)
			if (motivo[m] != 0) {
				std::printf(" [%s %llu", NombreMotivo(m), static_cast<unsigned long long>(motivo[m]));
				for (uint32_t d = 1; d < NumDetalles; ++d)
					if (detalle[m][d] != 0) std::printf(" d%u:%llu", d, static_cast<unsigned long long>(detalle[m][d]));
				std::printf("]");
			}
		std::printf("\n");
		std::fflush(stdout);
	}
};

} // namespace Libs::Graphics::Mt::BindingsT

#endif /* EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_BINDINGST_H_ */
