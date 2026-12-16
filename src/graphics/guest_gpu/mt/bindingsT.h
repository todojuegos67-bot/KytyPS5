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

namespace Libs::Graphics::Mt::BindingsT {

// Por que no se pudo componer en T (el primero que falla).
enum Motivo : uint32_t { Ok = 0, Textura, Sampler, BuferFuente, Bufer, BuferNativo, NumMotivos };
// Detalle por motivo (la Fuente lo deja en `detalle`): textura = `why` de ResolveTextureMt (1 no muestreada: almacenamiento,
// escrita, atomica o comparacion; 2 sin estado; 3 sin entrada publicada u otro T# en su hueco; 4 epoca; 5 la imagen ya no
// vale); V# = 1 escrito, 2 atomico, 3 sin VkBuffer registrado / lectura de vuelta / rango, 5 de lectura <= 16 KiB (la serie
// puede copiarlo al bufer de subida si la CPU lo ensucio: M).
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
