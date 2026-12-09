// (piel-pura modo 2, 12-09) El CS de skinning del juego cs_4c68b8a405db2693 (UpdateSkinningGPUData; ver la cabecera de
// src/native/rn-piel-pura.cpp) despachado con un compute PROPIO (gpu_piel_pura.comp) en el MISMO punto del envio en que
// el juego emite su DISPATCH: el paquete llega aqui (DispatchDirect) y, si todo encaja, no pasa por la traduccion del
// emulador (ni programa recompilado, ni tabla de V#/SRT, ni CommitBindings). Los draws siguientes del mismo envio leen
// la salida detras de la misma barrera que pone el camino normal tras un dispatch (ShaderAccessBarrier).
//
// KYTY_PIEL_PURA=2 lo enciende (apagado por defecto). KYTY_PIEL_PURA_VERIFICAR=1: el nativo escribe en buferes propios,
// el juego despacha como siempre y se comparan las dos salidas (1 de cada 64 dispatches, 64 vertices repartidos; el resto en nativo): linea [piel-pura-nat].
//
// De donde sale cada dato (Ghidra 01.007.000):
//  - 0x9f8b30 (DCB) / 0x9f8930 (ACB): const de 0x80 bytes = 0x909890(G+0x790): [0] = nverts (*parte), +0x10 V# de
//    parte+0x1c0 (int 0x70) = INDICES, +0x20 V# parte+0x1e8 (int 0x7a) = PESOS (lo que lee
//    la ISA: S_LOAD_DWORDX8 en const+0x10), +0x30 V# *(obj+0xf8)+0x10 (no lo usa este CS),
//    +0x40 V# *(obj+0xf8)+0x38, +0x50/+0x60/+0x70 V# de *(sub+0x38)+0x30/+0x40/+0x68 (+k*0x60) = SALIDAS (pos +0x50,
//    marco +0x70). El V# entero (16 bytes) se copia tal cual: base, stride, num_records, dst_sel y formato son del juego.
//  - Tabla ud de 0x18 bytes (0x7f9cf0): [0] = *(ctx+0xb0) (pos +0x10, marco +0x80), [1] = *(ctx+0xd0) (const de
//    0xabeb80: G+0x768, huesos +0x20), [2] = *(ctx+0xd8) (la const de arriba). Su puntero va a 2 user SGPR (0x1d0cfd0).
//  - Grupos = (nverts + 63) >> 6 (0x1d0a900): se comprueba contra el paquete.
// Los V# se decodifican con ShaderBufferResource (la misma decodificacion del emulador) y los buferes son los del
// BufferCache del emulador (ObtainBuffer, misma VkBuffer, sin copia). Lo que no encaja (formato no admitido,
// alineacion, tabla ilegible, grupos distintos) va al camino del emulador y se cuenta por motivo.
#include "gpu_blit_shaders/gpu_piel_pura_spv.h"
#include "gpu_blit_shaders/gpu_piel_pura_morph_spv.h"
#include "native/piel-pura-hecho.h" // (ya incluida en ambito global por renderCompute.cpp: pragma once)
#include "local/piel-sombras.h"

namespace PielPuraNat {

constexpr uint64_t kHash  = 0x4c68b8a405db2693ull; // (cs_4c68b8a405db2693: la variante de 7 V#)
constexpr uint64_t kHash2 = 0xabf2e4efdcec565cull; // (cs_abf2e4efdcec565c: 10 V#, con mezcla de formas)

enum Motivo { MNativo, MUd, MGrupos, MFormato, MAlinea, MBufer, MVerifSaltado, MPush, MCount };
const char* const kMotivo[MCount] = {"nativo", "tabla ud ilegible", "grupos != (nverts+63)/64", "formato no admitido",
                                     "alineacion", "sin VkBuffer", "verificacion saltada", "push constants < 172 (10 V#)"};

struct Estado {
	bool                    init = false, roto = false;
	vk::DescriptorSetLayout set[2] {};    // [0] = 7 V#, [1] = 10 V# (mezcla de formas)
	vk::PipelineLayout      layout[2] {};
	vk::Pipeline            pipe[2] {};
	uint64_t                nat_morph = 0, verts_morph = 0;
	uint64_t                n[MCount] {};
	uint64_t                total = 0, verts = 0;
	uint32_t                rech_i = 0xffu, rech_f = 0, rech_st = 0, rech_sel = 0, rech_flags = 0; // (ultimo V# rechazado)
	// Verificacion
	struct Ranura {
		VkBuffer      scratch = VK_NULL_HANDLE, rb = VK_NULL_HANDLE;
		VmaAllocation scratch_mem = nullptr, rb_mem = nullptr;
		uint8_t*      rb_map = nullptr, *scratch_map = nullptr;
		uint64_t      tick = 0;
		bool          busy = false;
		uint32_t      nverts = 0, stride[2] {}, fmt[2] {};
		uint64_t      off[2] {}, bytes[2] {};
	};
	static constexpr uint64_t kTam = 512u * 1024u; // (por salida; scratch: 2 salidas; readback: 2 x (juego + nativo))
	Ranura   r[4];
	uint32_t next = 0, cada = 0;
	uint64_t comparadas = 0, vdist_pos = 0, vdist_tan = 0, vtot = 0;
	float    max_pos = 0.0f;
	uint32_t max_tan = 0;
};
Estado g_s;

int Modo() {
	static const int m = [] {
		const char* v = std::getenv("KYTY_PIEL_PURA");
		const char* f = std::getenv("KYTY_PIEL_PURA_VERIFICAR");
		const int   r = (v != nullptr && v[0] == '2') ? ((f != nullptr && f[0] == '1') ? 3 : 2) : 0;
		if (r != 0) {
			std::printf("[piel-pura-nat] %s: CS cs_%016llx (skinning, 7 V#) con compute propio en el punto del DISPATCH "
			            "del juego; linea [piel-pura-nat] cada 600 dispatches\n",
			            r == 3 ? "VERIFICACION (nativo a buferes propios, juego igual, se comparan)" : "ENCENDIDO",
			            static_cast<unsigned long long>(kHash));
			std::fflush(stdout);
		}
		return r;
	}();
	return m;
}

bool FormatoCarga(uint32_t f) {
	switch (f) {
		case 22: case 64: case 74: case 77: case 20: case 21: case 62: case 63: case 72: case 73: case 75: case 76:
		case 13: case 29: case 71: case 7: case 23: case 65: case 8: case 24: case 66: case 11: case 27: case 69:
		case 12: case 28: case 70: case 1: case 14: case 56: case 2: case 15: case 57: case 5: case 18: case 60:
		case 6: case 19: case 61: case 3: case 16: case 58: case 9: case 25: case 67:
		case 50: return true; // (50 = 10_10_10_2 UNORM: el marco tangente de entrada, b4)
		default: return false;
	}
}
bool FormatoEntero(uint32_t f) {
	switch (f) {
		case 20: case 21: case 62: case 63: case 72: case 73: case 75: case 76: case 11: case 27: case 69: case 12:
		case 28: case 70: case 5: case 18: case 60: case 6: case 19: case 61: return true;
		default: return false;
	}
}
// Bytes que lee/escribe un elemento (para la alineacion de las escrituras).
uint32_t BytesFormato(uint32_t f) {
	switch (f) {
		case 74: return 12;
		case 77: return 16;
		case 71: case 65: return 8;
		case 56: case 50: return 4;
		default: return 0;
	}
}

bool Init(GraphicContext& g) {
	auto& s = g_s;
	if (s.init) return !s.roto;
	s.init = true;
	s.roto = true;
	const auto crea = [&](int k, uint32_t nb, uint32_t push_bytes, const uint32_t* spv, size_t spv_bytes) {
		std::array<vk::DescriptorSetLayoutBinding, 10> b {};
		for (uint32_t i = 0; i < nb; ++i) b[i] = {i, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = nb;
		set.pBindings    = b.data();
		if (g.device.createDescriptorSetLayout(&set, nullptr, &s.set[k]) != vk::Result::eSuccess) return false;
		const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eCompute, 0, push_bytes};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &s.set[k];
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		if (g.device.createPipelineLayout(&layout, nullptr, &s.layout[k]) != vk::Result::eSuccess) return false;
		vk::ShaderModuleCreateInfo mc {};
		mc.codeSize        = spv_bytes;
		mc.pCode           = spv;
		vk::ShaderModule m = nullptr;
		if (g.device.createShaderModule(&mc, nullptr, &m) != vk::Result::eSuccess) return false;
		vk::ComputePipelineCreateInfo pc {};
		pc.stage.stage  = vk::ShaderStageFlagBits::eCompute;
		pc.stage.module = m;
		pc.stage.pName  = "main";
		pc.layout       = s.layout[k];
		const vk::Result made = g.device.createComputePipelines(nullptr, 1, &pc, nullptr, &s.pipe[k]);
		g.device.destroyShaderModule(m, nullptr);
		return made == vk::Result::eSuccess;
	};
	// (push: uvec4 v[N] + nverts + flags + nmorph)
	if (!crea(0, 7, 7 * 16 + 12, GPU_PIEL_PURA_SPV, sizeof(GPU_PIEL_PURA_SPV))) return false;
	if (g.GetPhysicalDeviceProperties().limits.maxPushConstantsSize >= 10 * 16 + 12 &&
	    !crea(1, 10, 10 * 16 + 12, GPU_PIEL_PURA_MORPH_SPV, sizeof(GPU_PIEL_PURA_MORPH_SPV)))
		s.pipe[1] = nullptr; // (sin la variante: esa va al emulador, motivo "push constants")
	if (Modo() == 3) {
		for (auto& r: s.r) {
			VkBufferCreateInfo c {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
			c.size        = 2 * Estado::kTam;
			c.usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
			c.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			VmaAllocationCreateInfo a {};
			a.usage = VMA_MEMORY_USAGE_AUTO;
			a.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
			VmaAllocationInfo info {};
			if (vmaCreateBuffer(g.allocator, &c, &a, &r.scratch, &r.scratch_mem, &info) != VK_SUCCESS) return false;
			r.scratch_map = static_cast<uint8_t*>(info.pMappedData);
			c.size  = 4 * Estado::kTam;
			c.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
			a.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
			if (vmaCreateBuffer(g.allocator, &c, &a, &r.rb, &r.rb_mem, &info) != VK_SUCCESS || info.pMappedData == nullptr)
				return false;
			r.rb_map = static_cast<uint8_t*>(info.pMappedData);
		}
	}
	s.roto = false;
	return true;
}

float F32(const uint8_t* p) {
	float f = 0.0f;
	std::memcpy(&f, p, 4);
	return f;
}
float Half(uint16_t h) {
	const uint32_t e = (h >> 10u) & 0x1fu, m = h & 0x3ffu, sg = (h >> 15u) & 1u;
	float          v = e == 0 ? std::ldexp(static_cast<float>(m), -24) : e == 31 ? 65504.0f : std::ldexp(1.0f + static_cast<float>(m) / 1024.0f, static_cast<int>(e) - 15);
	return sg != 0 ? -v : v;
}

// Ranuras de verificacion ya hechas por la GPU: compara salida del juego (rb[0..]) y nativa (rb[2k..]).
void Sondear(CommandScheduler& scheduler, GraphicContext& g) {
	auto& s = g_s;
	for (auto& r: s.r) {
		if (!r.busy || !scheduler.IsFree(r.tick)) continue;
		r.busy = false;
		vmaInvalidateAllocation(g.allocator, r.rb_mem, 0, VK_WHOLE_SIZE);
		++s.comparadas;
		// (Muestreo: 64 vertices repartidos por dispatch; coste en el hilo de render de microsegundos.)
		const uint32_t paso = r.nverts > 64 ? r.nverts / 64 : 1;
		for (uint32_t v = 0; v < r.nverts; v += paso) {
			++s.vtot;
			// Posicion
			const uint8_t* a = r.rb_map + v * r.stride[0];
			const uint8_t* b = r.rb_map + Estado::kTam + v * r.stride[0];
			if (static_cast<uint64_t>(v) * r.stride[0] + 12 <= r.bytes[0]) {
				float d = 0.0f;
				for (int k = 0; k < 3; ++k) {
					const float x = r.fmt[0] == 71 ? Half(static_cast<uint16_t>(a[k * 2] | (a[k * 2 + 1] << 8u))) : F32(a + k * 4);
					const float y = r.fmt[0] == 71 ? Half(static_cast<uint16_t>(b[k * 2] | (b[k * 2 + 1] << 8u))) : F32(b + k * 4);
					const float e = std::fabs(x - y);
					d = std::max(d, std::isnan(e) ? 1e30f : e / std::max(1.0f, std::fabs(x)));
				}
				if (d > 1e-3f) ++s.vdist_pos;
				s.max_pos = std::max(s.max_pos, d);
			}
			// Marco tangente (en pasos del formato: 8 bits -> 1 = 1/255)
			const uint8_t* c  = r.rb_map + 2 * Estado::kTam + v * r.stride[1];
			const uint8_t* dd = r.rb_map + 3 * Estado::kTam + v * r.stride[1];
			if (static_cast<uint64_t>(v) * r.stride[1] + BytesFormato(r.fmt[1]) <= r.bytes[1]) {
				uint32_t m = 0;
				if (r.fmt[1] == 50) { // (10_10_10_2: pasos de 10 bits en xyz, de 2 bits en w)
					uint32_t wc = 0, wd = 0;
					std::memcpy(&wc, c, 4), std::memcpy(&wd, dd, 4);
					for (int k = 0; k < 3; ++k) {
						const int x = static_cast<int>((wc >> (10 * k)) & 0x3ffu), y = static_cast<int>((wd >> (10 * k)) & 0x3ffu);
						m = std::max<uint32_t>(m, static_cast<uint32_t>(std::abs(x - y)));
					}
					m = std::max<uint32_t>(m, static_cast<uint32_t>(std::abs(static_cast<int>(wc >> 30u) - static_cast<int>(wd >> 30u))));
				} else if (r.fmt[1] == 56) {
					for (int k = 0; k < 4; ++k) m = std::max<uint32_t>(m, static_cast<uint32_t>(std::abs(int {c[k]} - int {dd[k]})));
				} else if (r.fmt[1] == 65) {
					for (int k = 0; k < 4; ++k) {
						const int x = c[k * 2] | (c[k * 2 + 1] << 8), y = dd[k * 2] | (dd[k * 2 + 1] << 8);
						m = std::max<uint32_t>(m, static_cast<uint32_t>(std::abs(x - y) >> 8));
					}
				} else {
					for (int k = 0; k < 4; ++k) {
						const float x = r.fmt[1] == 71 ? Half(static_cast<uint16_t>(c[k * 2] | (c[k * 2 + 1] << 8u))) : F32(c + k * 4);
						const float y = r.fmt[1] == 71 ? Half(static_cast<uint16_t>(dd[k * 2] | (dd[k * 2 + 1] << 8u))) : F32(dd + k * 4);
						m = std::max<uint32_t>(m, static_cast<uint32_t>(std::min(255.0f, std::fabs(x - y) * 255.0f)));
					}
				}
				if (m > 1) ++s.vdist_tan;
				s.max_tan = std::max(s.max_tan, m);
			}
		}
	}
}

void Informe() {
	auto& s = g_s;
	std::printf("[piel-pura-nat] dispatches %llu: NATIVOS %llu (vertices %llu) | al emulador: tabla ud %llu, grupos %llu, formato "
	            "%llu, alineacion %llu, sin VkBuffer %llu | verificacion: saltadas %llu, comparadas %llu, vertices %llu, "
	            "DISTINTOS posicion %llu (err rel max %.2e) marco %llu (max %u pasos del formato: 10 bits en 10_10_10_2)\n",
	            static_cast<unsigned long long>(s.total), static_cast<unsigned long long>(s.n[MNativo]),
	            static_cast<unsigned long long>(s.verts), static_cast<unsigned long long>(s.n[MUd]),
	            static_cast<unsigned long long>(s.n[MGrupos]), static_cast<unsigned long long>(s.n[MFormato]),
	            static_cast<unsigned long long>(s.n[MAlinea]), static_cast<unsigned long long>(s.n[MBufer]),
	            static_cast<unsigned long long>(s.n[MVerifSaltado]), static_cast<unsigned long long>(s.comparadas),
	            static_cast<unsigned long long>(s.vtot), static_cast<unsigned long long>(s.vdist_pos),
	            static_cast<double>(s.max_pos), static_cast<unsigned long long>(s.vdist_tan), s.max_tan);
	std::printf("[piel-pura-nat] variante 10 V# (formas): nativos %llu (vertices %llu), sin push constants %llu\n",
	            static_cast<unsigned long long>(s.nat_morph), static_cast<unsigned long long>(s.verts_morph),
	            static_cast<unsigned long long>(s.n[MPush]));
	if (s.n[MFormato] != 0)
		std::printf("[piel-pura-nat] ultimo V# rechazado por formato: b%u fmt %u stride %u dst_sel 0x%03x swz/addtid %u\n", s.rech_i,
		            s.rech_f, s.rech_st, s.rech_sel, s.rech_flags);
	std::fflush(stdout);
}

// Lo que queda pendiente para despues del dispatch del juego (solo verificacion).
struct Pendiente {
	RenderContext*   ctx  = nullptr;
	CommandBuffer*   buf  = nullptr;
	Estado::Ranura*  r    = nullptr;
	vk::Buffer       real[2] {};
	uint64_t         real_off[2] {};
	~Pendiente() {
		if (r == nullptr) return;
		const RenderLockGuard lock(ctx->GetMutex()); // (el del dispatch ya se solto: Pendiente se declara antes)
		// (Despues del DISPATCH del juego, en el mismo envio: su salida y la nativa a la memoria de lectura.)
		auto       cmd = buf->Handle();
		vk::MemoryBarrier2 mb {};
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
		mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		mb.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
		vk::DependencyInfo dep {};
		dep.memoryBarrierCount = 1;
		dep.pMemoryBarriers    = &mb;
		buf->EndRendering();
		cmd.pipelineBarrier2(dep);
		for (int k = 0; k < 2; ++k) {
			const vk::BufferCopy juego {real_off[k], uint64_t {2u * k} * Estado::kTam, r->bytes[k]};
			const vk::BufferCopy nat {r->off[k] + static_cast<uint64_t>(k) * Estado::kTam, uint64_t {2u * k + 1u} * Estado::kTam, r->bytes[k]};
			cmd.copyBuffer(real[k], vk::Buffer(r->rb), 1, &juego);
			cmd.copyBuffer(vk::Buffer(r->scratch), vk::Buffer(r->rb), 1, &nat);
		}
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		mb.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eHost | vk::PipelineStageFlagBits2::eAllCommands;
		mb.dstAccessMask = vk::AccessFlagBits2::eHostRead | vk::AccessFlagBits2::eMemoryRead;
		cmd.pipelineBarrier2(dep);
		r->tick = ctx->GetCommandScheduler().CurrentTick();
		r->busy = true;
	}
};

// Tabla de "skinning nativo hecho" (ver native/piel-pura-hecho.h). Direccionamiento abierto sin candado: la escribe
// solo el hilo de render; los lectores (sombras, hilo del juego) leen atomicos. Clave = base48 de la salida de posicion.
struct Hecho {
	std::atomic<uint64_t> clave {0}, fot {0}, tan {0};
	std::atomic<uint32_t> nverts {0};
};
constexpr uint32_t        kHechoN = 8192; // (potencia de 2; ~1300 dispatches/fotograma)
Hecho                     g_hecho[kHechoN];
std::atomic<uint64_t>     g_fot {0};
inline uint32_t HechoHash(uint64_t k) { return static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ull) >> 51u) & (kHechoN - 1u); }
void MarcaHecho(uint64_t pos, uint64_t tan, uint64_t fot, uint32_t nverts) {
	g_fot.store(fot, std::memory_order_relaxed);
	uint32_t h = HechoHash(pos);
	for (uint32_t n = 0; n < 32; ++n, h = (h + 1u) & (kHechoN - 1u)) {
		auto& e = g_hecho[h];
		const uint64_t c = e.clave.load(std::memory_order_relaxed);
		// (hueco libre, la misma clave, o una entrada vieja de hace > 8 fotogramas: se reutiliza)
		if (c == 0 || c == pos || e.fot.load(std::memory_order_relaxed) + 8 < fot) {
			e.fot.store(0, std::memory_order_release);
			e.clave.store(pos, std::memory_order_relaxed);
			e.tan.store(tan, std::memory_order_relaxed);
			e.nverts.store(nverts, std::memory_order_relaxed);
			e.fot.store(fot, std::memory_order_release);
			return;
		}
	}
}

} // namespace PielPuraNat

// --- API publica (native/piel-pura-hecho.h) ---
uint64_t PielPuraFotogramaRender() { return PielPuraNat::g_fot.load(std::memory_order_relaxed); }
bool PielPuraHecho(uint64_t base_pos_salida, PielPuraHechoInfo* out) {
	namespace P = PielPuraNat;
	const uint64_t k = base_pos_salida & 0xFFFFFFFFFFFFull;
	if (k == 0) return false;
	uint32_t h = P::HechoHash(k);
	for (uint32_t n = 0; n < 32; ++n, h = (h + 1u) & (P::kHechoN - 1u)) {
		auto&          e = P::g_hecho[h];
		const uint64_t f = e.fot.load(std::memory_order_acquire);
		if (e.clave.load(std::memory_order_relaxed) != k) {
			if (e.clave.load(std::memory_order_relaxed) == 0) return false;
			continue;
		}
		if (f == 0) return false;
		if (out != nullptr) {
			out->fotograma     = f;
			out->base_tan      = e.tan.load(std::memory_order_relaxed);
			out->nverts        = e.nverts.load(std::memory_order_relaxed);
		}
		return true;
	}
	return false;
}

// Hilo de render (Role 0, sin especulacion), con el candado de render tomado. true: despachado en nativo (el dispatch
// del juego no se hace). En verificacion devuelve false y deja `pend` para copiar las dos salidas tras el del juego.
bool PielPuraDispatch(RenderContext& context, CommandBuffer& buffer, const HW::Shader& sh, uint32_t gx, uint32_t gy,
                      uint32_t gz, bool morph, PielPuraNat::Pendiente& pend) {
	namespace P = PielPuraNat;
	auto& s     = P::g_s;
	auto& g     = context.GetGraphics();
	if (!P::Init(g)) return false;
	P::Sondear(context.GetCommandScheduler(), g);
	const bool verif = P::Modo() == 3;
	++s.total;
	if (s.total % 600 == 0) P::Informe();
	const auto& cs = sh.GetCs();
	const auto  no = [&](P::Motivo m) {
		++s.n[m];
		return false;
	};
	// Tabla ud: el puntero en los 2 primeros user SGPR (0x1d0cfd0(.., &tabla, 2)).
	if (cs.cs_regs.user_sgpr < 2) return no(P::MUd);
	const uint64_t ud = (cs.cs_user_sgpr.value[0] | (uint64_t {cs.cs_user_sgpr.value[1]} << 32u)) & 0xFFFFFFFFFFFFull;
	uint64_t       t[3] {};
	if (ud == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(t, reinterpret_cast<const void*>(ud), sizeof(t)))
		return no(P::MUd);
	for (auto& x: t) x &= 0xFFFFFFFFFFFFull;
	uint32_t nverts = 0;
	if (t[0] == 0 || t[1] == 0 || t[2] == 0 ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(&nverts, reinterpret_cast<const void*>(t[2]), 4))
		return no(P::MUd);
	if (gy != 1 || gz != 1 || gx != (nverts + 63u) / 64u || nverts == 0) return no(P::MGrupos);
	// Los 7 V# en el orden de gpu_piel_pura.comp (b0..b6).
	// (ISA cs_4c68b8a405db2693 pc 0x30: S_LOAD_DWORDX8 s4, const+0x10 -> V# de indices en +0x10 y de pesos en +0x20,
	// los dos BUFFER_LOAD_FORMAT_XYZW de pc 0x3c/0x44. Antes se leia +0x30: otro V#, rechazado siempre por formato.)
	// Variante de 10 V# (cs_abf2e4efdcec565c, ISA en E:\dsdump): b7 = V# *(ud+8)+0x10 (lista de formas, pc 0x80/0x160),
	// b8 = V# const+0x30 (mascaras, pc 0x88/0x178), b9 = V# const+0x40 (deltas, pc 0x1d0); nmorph = dword *(ud+8)+4 (pc 0x78).
	const int      nb     = morph ? 10 : 7;
	const uint64_t at[10] = {t[2] + 0x10, t[2] + 0x20, t[1] + 0x20, t[0] + 0x10, t[0] + 0x80,
	                         t[2] + 0x50, t[2] + 0x70, t[1] + 0x10, t[2] + 0x30, t[2] + 0x40};
	uint32_t       nmorph = 0;
	if (morph) {
		if (s.pipe[1] == nullptr) return no(P::MPush);
		if (!Libs::LibKernel::Memory::NativeGuardedRead(&nmorph, reinterpret_cast<const void*>(t[1] + 4), 4) || nmorph > 4096u)
			return no(P::MUd);
	}
	ShaderBufferResource v[10];
	for (int i = 0; i < nb; ++i)
		if (!Libs::LibKernel::Memory::NativeGuardedRead(v[i].fields, reinterpret_cast<const void*>(at[i]), 16)) return no(P::MUd);
	const auto rech = [&](int i) {
		s.rech_i = static_cast<uint32_t>(i), s.rech_f = v[i].RawFormat(), s.rech_st = v[i].Stride();
		s.rech_sel = v[i].DstSelXYZW(), s.rech_flags = (v[i].SwizzleEnabled() ? 1u : 0u) | (v[i].AddTid() ? 2u : 0u);
		return no(P::MFormato);
	};
	for (int i: {0, 1, 3, 4})
		if (!P::FormatoCarga(v[i].RawFormat()) || v[i].Stride() == 0) return rech(i);
	const uint32_t fpos = v[5].RawFormat(), ftan = v[6].RawFormat();
	if (!(fpos == 74 || fpos == 77 || fpos == 71)) return rech(5);
	if (!(ftan == 50 || ftan == 56 || ftan == 65 || ftan == 71 || ftan == 77)) return rech(6);
	if (v[5].Stride() == 0) return rech(5);
	if (v[6].Stride() == 0) return rech(6);
	for (int i = 0; i < nb; ++i)
		if (v[i].SwizzleEnabled() || v[i].AddTid()) return rech(i);
	for (int i = 7; i < nb; ++i)
		if ((v[i].Base48() | v[i].Stride()) % 4 != 0) return no(P::MAlinea);
	if ((v[5].Base48() | v[5].Stride() | v[6].Base48() | v[6].Stride()) % 4 != 0) return no(P::MAlinea);
	// b2 (huesos): la ISA los lee RAW (BUFFER_LOAD_DWORDX4 idxen, pc 0xd8/0xe0/0xe8, desplazamientos 0/16/32): su
	// formato y dst_sel no cuentan; solo base, stride (paso por hueso en bytes) y num_records. Se leen como float4.
	if (v[2].Base48() % 16 != 0 || v[2].Stride() % 16 != 0) return no(P::MAlinea);
	for (int i: {0, 1, 3, 4})
		if ((v[i].Base48() % 2) != 0 || (v[i].Stride() % 2) != 0) return no(P::MAlinea);

	// Buferes del emulador (BufferCache: misma VkBuffer, sin copia), como NativeStorageBuffer.
	const uint64_t align = g.StorageMinAlignment();
	vk::DescriptorBufferInfo info[10] {};
	uint32_t                 pc[10 * 4 + 3] {};
	const uint32_t           pc_bytes = static_cast<uint32_t>(nb * 16 + 12);
	auto&                    cache = context.GetBufferCache();
	// Verificacion por MUESTREO: 1 de cada 64 dispatches (si hay ranura libre) va a buferes propios y se compara con
	// el del juego; todos los demas van en NATIVO a los buferes reales (cuentan como NATIVOS).
	P::Estado::Ranura* r = nullptr;
	if (verif && (++s.cada & 63u) == 0)
		for (auto& x: s.r)
			if (!x.busy) r = &x;
	const bool muestra = r != nullptr;
	buffer.EndRendering(); // (como el camino normal antes de PrepareBindings: las subidas no van dentro de un pase)
	VkBuffer     alta_buf   = VK_NULL_HANDLE; // (piel-sombras: el destino REAL de la posicion, para las sombras)
	VkDeviceSize alta_off   = 0;
	uint64_t     alta_bytes = 0;
	for (int i = 0; i < nb; ++i) {
		const uint64_t size  = v[i].Stride() != 0 ? uint64_t {v[i].NumRecords()} * v[i].Stride() : v[i].NumRecords();
		const uint64_t base  = v[i].Base48();
		const bool     write = i >= 5 && !muestra;
		if (base == 0 || size == 0) return no(P::MBufer);
		auto [b, off] = cache.ObtainBuffer(base, size, write, false);
		if (b == nullptr) return no(P::MBufer);
		if (write) context.GetTextureCache().InvalidateMemoryFromGPU(base, size, "storage-buffer"); // (como NativeStorageBuffer)
		const uint64_t aligned = off - off % align;
		const uint64_t adj     = off - aligned;
		const uint64_t range   = std::min<uint64_t>(b->Size() - aligned, (adj + size + 15u) & ~uint64_t {3u});
		if (range > g.GetPhysicalDeviceProperties().limits.maxStorageBufferRange) return no(P::MBufer);
		if (i == 2 && adj % 16 != 0) return no(P::MAlinea);
		if (i >= 7 && adj % 4 != 0) return no(P::MAlinea);
		info[i] = {b->Handle(), aligned, range};
		if (i == 5) alta_buf = static_cast<VkBuffer>(b->Handle()), alta_off = off, alta_bytes = size; // (piel-sombras)
		pc[i * 4 + 0] = static_cast<uint32_t>(adj);
		pc[i * 4 + 1] = v[i].Stride();
		pc[i * 4 + 2] = (i == 7 || i == 9) ? static_cast<uint32_t>(std::min<uint64_t>(size, 0xffffffffu)) : v[i].NumRecords(); // (b7/b9 crudos: bytes)
		pc[i * 4 + 3] = v[i].RawFormat() | (v[i].DstSelXYZW() << 8u);
	}
	pc[nb * 4 + 0] = nverts;
	pc[nb * 4 + 1] = P::FormatoEntero(v[0].RawFormat()) ? 1u : 0u;
	pc[nb * 4 + 2] = nmorph;

	// Verificacion: las salidas a buferes propios (mismo desplazamiento), el juego despacha igual despues.
	if (muestra) {
		const uint64_t b5 = pc[20] + uint64_t {nverts} * v[5].Stride(), b6 = pc[24] + uint64_t {nverts} * v[6].Stride();
		if (b5 > P::Estado::kTam || b6 > P::Estado::kTam) { // (no cabe: al emulador, sin escritura nativa)
			++s.n[P::MVerifSaltado];
			return false;
		}
		pend.real[0]     = info[5].buffer;
		pend.real[1]     = info[6].buffer;
		pend.real_off[0] = info[5].offset;
		pend.real_off[1] = info[6].offset;
		r->stride[0] = v[5].Stride(), r->stride[1] = v[6].Stride();
		r->fmt[0] = fpos, r->fmt[1] = ftan;
		r->nverts = nverts;
		// (Las lecturas de la comparacion empiezan en el elemento 0: rb[..] guarda desde `adj`.)
		r->off[0] = pc[20], r->off[1] = pc[24];
		r->bytes[0] = b5 - pc[20], r->bytes[1] = b6 - pc[24];
		pend.real_off[0] += pc[20];
		pend.real_off[1] += pc[24];
		info[5] = {vk::Buffer(r->scratch), 0, P::Estado::kTam};
		info[6] = {vk::Buffer(r->scratch), P::Estado::kTam, P::Estado::kTam};
		pend.ctx = &context;
		pend.buf = &buffer;
		pend.r   = r;
	}

	auto cmd = buffer.Handle();
	// Antes: lo escrito antes en el envio (subidas, draws que leian la salida anterior) frente a este compute.
	ShaderWriteHazardBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	vk::MemoryBarrier2 mb {};
	mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead;
	mb.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
	mb.dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
	vk::DependencyInfo dep {};
	dep.memoryBarrierCount = 1;
	dep.pMemoryBarriers    = &mb;
	cmd.pipelineBarrier2(dep);
	std::array<vk::WriteDescriptorSet, 10> w {};
	for (uint32_t i = 0; i < static_cast<uint32_t>(nb); ++i) {
		w[i].dstBinding      = i;
		w[i].descriptorCount = 1;
		w[i].descriptorType  = vk::DescriptorType::eStorageBuffer;
		w[i].pBufferInfo     = &info[i];
	}
	const int k = morph ? 1 : 0;
	cmd.bindPipeline(vk::PipelineBindPoint::eCompute, s.pipe[k]);
	cmd.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, s.layout[k], 0, static_cast<uint32_t>(nb), w.data());
	cmd.pushConstants(s.layout[k], vk::ShaderStageFlagBits::eCompute, 0, pc_bytes, pc);
	cmd.dispatch(gx, 1, 1);
	// Despues: igual que el camino normal tras un dispatch (los draws del mismo envio leen la salida).
	ShaderAccessBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	if (muestra) return false;
	++s.n[P::MNativo];
	s.verts += nverts;
	if (morph) ++s.nat_morph, s.verts_morph += nverts;
	// (API para las sombras, native/piel-pura-hecho.h: esta submalla, por la base de su salida de posicion, quedo hecha
	// en nativo en este fotograma.)
	P::MarcaHecho(v[5].Base48(), v[6].Base48(), context.FrameNumber() + 1u, nverts); // (+1: 0 = nunca)
	// (12-09f, local/piel-sombras.h) el VkBuffer de la cache que este compute acaba de escribir (posicion): las sombras lo
	// leen como vertex buffer en el ancla de la cascada (despues en la DCB), sin copia.
	PielSombras::Alta(v[5].Base48(), context.FrameNumber() + 1u, alta_buf, alta_off, alta_bytes, v[5].Stride());
	return true;
}
