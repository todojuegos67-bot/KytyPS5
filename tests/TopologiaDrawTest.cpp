// (kyty-base-multihilo, paso 5-1b) Igualdad de topologia y reinicio de primitivas: topologiaDraw.h frente a la COPIA LITERAL
// de GetDrawTopology y ResolvePrimitiveRestart (bad0cc0d7; esta con un CommandBuffer de prueba que da UserConfig y
// registros), sobre tipos de primitiva, controles e indices de reinicio y buferes de indices sinteticos (con y sin el
// indice de reinicio dentro: salida fatal recuperable comparada por su texto). Y el modo traductor: si marca
// `necesita_memoria`, el camino de siempre leia el bufer de indices; si no, da lo mismo. Control: un resultado cambiado.
// Enlazar con tests/DecodificaColorApoyo.cpp (+ sus .o).
#include "graphics/host_gpu/renderer/topologiaDraw.h"

#include <csetjmp>
#include <random>
#include <string>
#include <vector>

namespace viejo {
using Libs::Graphics::DrawIndexBufferSource;
namespace HW       = Libs::Graphics::HW;
namespace Prospero = Libs::Graphics::Prospero;
struct CommandBuffer {
	const HW::UserConfig* u = nullptr;
	const HW::Context*    c = nullptr;
	[[nodiscard]] const HW::UserConfig& GetUserConfig() const { return *u; }
	[[nodiscard]] const HW::Context&    GetRegisters() const { return *c; }
};
static bool GetDrawTopologyViejo(const HW::UserConfig& ucfg, bool auto_draw,
                            vk::PrimitiveTopology& topology) {

	topology = vk::PrimitiveTopology::ePointList;

	switch (ucfg.GetPrimType()) {
		case Prospero::PrimitiveType::kNone: return false;
		case Prospero::PrimitiveType::kPointList:
			topology = vk::PrimitiveTopology::ePointList;
			break;
		case Prospero::PrimitiveType::kLineList: topology = vk::PrimitiveTopology::eLineList; break;
		case Prospero::PrimitiveType::kLineStrip:
			topology = vk::PrimitiveTopology::eLineStrip;
			break;
		case Prospero::PrimitiveType::kTriList:
			topology = vk::PrimitiveTopology::eTriangleList;
			break;
		case Prospero::PrimitiveType::kTriFan:
			topology = vk::PrimitiveTopology::eTriangleFan;
			break;
		case Prospero::PrimitiveType::kTriStrip:
			topology = vk::PrimitiveTopology::eTriangleStrip;
			break;
		case Prospero::PrimitiveType::kRectList:
			topology = vk::PrimitiveTopology::ePatchList;
			break;
		case Prospero::PrimitiveType::kRectListLegacy:
			if (!auto_draw) {
				EXIT("unknown primitive type: %u\n", static_cast<uint32_t>(ucfg.GetPrimType()));
			}
			topology = vk::PrimitiveTopology::eTriangleStrip;
			break;
		case Prospero::PrimitiveType::kQuadListLegacy:
			topology = vk::PrimitiveTopology::eTriangleFan;
			break;
		default: {
			static std::atomic_bool logged = false;
			if (!logged.exchange(true, std::memory_order_relaxed)) {
				std::printf("Skipping draw with unknown primitive type: %u\n",
				            static_cast<uint32_t>(ucfg.GetPrimType()));
			}
			return false;
		}
	}

	return true;
}

static bool ResolvePrimitiveRestartViejo(const CommandBuffer& buffer,
                                    const DrawIndexBufferSource& source) {
	const auto control = buffer.GetUserConfig().GetPrimitiveResetControl();
	EXIT_NOT_IMPLEMENTED((control & ~0x3u) != 0);
	if ((control & 0x1u) == 0) {
		return false;
	}
	switch (buffer.GetUserConfig().GetPrimType()) {
		case Prospero::PrimitiveType::kLineStrip:
		case Prospero::PrimitiveType::kTriFan:
		case Prospero::PrimitiveType::kTriStrip: break;
		default: return false;
	}

	const auto element_size = source.guest_element_size;
	const auto index_mask   = UINT32_MAX >> ((4 - element_size) * 8);
	const auto reset_index  = buffer.GetRegisters().GetPrimitiveResetIndex();
	if ((control & 0x2u) != 0 && (reset_index & ~index_mask) != 0) {
		return false;
	}
	const auto restart_index = reset_index & index_mask;
	if (restart_index == index_mask) {
		// Use native restart; the 8-bit path widens its marker to 0xffff.
		return true;
	}

	// A game can set a custom reset value without using it in the index buffer.
	// Keep restart off in that case; fail if we actually find the value.
	// Scan before preparing draw resources: readback can restart the command buffer.
	EXIT_NOT_IMPLEMENTED(source.address == 0);
	const auto* indices = reinterpret_cast<const uint8_t*>(source.address);
	for (uint64_t offset = 0; offset < source.size; offset += element_size) {
		uint32_t index = 0;
		std::memcpy(&index, indices + offset, element_size);
		EXIT_NOT_IMPLEMENTED(index == restart_index);
	}
	return false;
}

} // namespace viejo

extern std::jmp_buf* g_salida;
extern std::string   g_texto;
using namespace Libs::Graphics;

namespace {
struct R {
	bool        fatal = false, v = false;
	std::string texto;
	int         topo = 0;
};
template <class F>
void Corre(F&& f, R& out) {
	std::jmp_buf jb;
	g_salida = &jb;
	if (setjmp(jb) == 0) out.v = f(out);
	else out.fatal = true, out.texto = g_texto;
	g_salida = nullptr;
}
const uint32_t kPrims[] = {0, 1, 2, 3, 4, 5, 6, 0x11, 0x13, 0x14, 0x7, 0x8, 0x22};
} // namespace

int main(int argc, char** argv) {
	const uint64_t casos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	uint64_t dif = 0, dif_control = 0, dif_mt = 0, cortes_mt = 0, reinicios = 0, fatales = 0;
	std::vector<uint8_t> memoria(4096);
	for (int control = 0; control < 2; ++control) {
		std::mt19937_64 r(semilla);
		for (uint64_t c = 0; c < casos; ++c) {
			static HW::UserConfig u;
			static HW::Context    ctx;
			u   = HW::UserConfig {};
			ctx = HW::Context {};
			u.SetPrimitiveType(static_cast<Prospero::PrimitiveType>(kPrims[r() % std::size(kPrims)]));
			u.SetPrimitiveResetControl((r() % 32) == 0 ? static_cast<uint32_t>(r() % 16) : static_cast<uint32_t>(r() % 4));
			const uint32_t es = (r() % 2) ? 2u : 4u;
			uint32_t       ri = (r() % 3) == 0 ? static_cast<uint32_t>(r()) : (r() % 2 ? 0xffffu : 0xffffffffu);
			if (r() % 4 == 0) ri = static_cast<uint32_t>(r() % 64);
			ctx.SetPrimitiveResetIndex(ri);
			for (auto& b: memoria) b = static_cast<uint8_t>(r() % 64 == 0 ? 0 : r() % 40);
			DrawIndexBufferSource src;
			src.address            = reinterpret_cast<uint64_t>(memoria.data());
			src.size               = (r() % 1024) / es * es;
			src.guest_element_size = es;
			const bool auto_draw   = r() & 1;
			viejo::CommandBuffer cb {&u, &ctx};
			R a, b, m;
			Corre([&](R& o) { vk::PrimitiveTopology t; const bool ok = viejo::GetDrawTopologyViejo(u, auto_draw, t); o.topo = static_cast<int>(t); return ok && viejo::ResolvePrimitiveRestartViejo(cb, src); }, a);
			Corre([&](R& o) { vk::PrimitiveTopology t; const bool ok = GetDrawTopology(u, auto_draw, t); o.topo = static_cast<int>(t); return ok && ResolvePrimitiveRestart(u, ctx, src); }, b);
			bool necesita = false;
			Corre([&](R& o) { vk::PrimitiveTopology t; const bool ok = GetDrawTopology(u, auto_draw, t); o.topo = static_cast<int>(t); return ok && ResolvePrimitiveRestart(u, ctx, src, &necesita); }, m);
			if (control == 1 && !b.fatal) b.v = !b.v;
			const bool igual = a.fatal == b.fatal && a.texto == b.texto && (a.fatal || (a.v == b.v && a.topo == b.topo));
			if (!igual) ++(control == 0 ? dif : dif_control);
			if (control == 0) {
				if (a.fatal) ++fatales;
				else if (a.v) ++reinicios;
				if (necesita) ++cortes_mt; // (el camino de siempre leyo el bufer: o fatal o false)
				else if (!(a.fatal == m.fatal && a.texto == m.texto && (a.fatal || (a.v == m.v && a.topo == m.topo)))) ++dif_mt;
			}
		}
	}
	std::printf("[topologia-draw] semilla %llu: %llu draws (con reinicio %llu, salida fatal igual %llu): DIFERENCIAS %llu; "
	            "traductor: cortes por leer indices %llu, DIFERENCIAS %llu; control (resultado cambiado): %llu -> %s\n",
	            (unsigned long long)semilla, (unsigned long long)casos, (unsigned long long)reinicios,
	            (unsigned long long)fatales, (unsigned long long)dif, (unsigned long long)cortes_mt, (unsigned long long)dif_mt,
	            (unsigned long long)dif_control, dif_control != 0 ? "DETECTADO" : "NO DETECTADO");
	const bool ok = dif == 0 && dif_mt == 0 && dif_control != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
