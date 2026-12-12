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
#include "local/ab-interruptores.h" // (12-11: KYTY_NATIVO_LIMPIO_AB)

namespace PielPuraNat {

constexpr uint64_t kHash  = 0x4c68b8a405db2693ull; // (cs_4c68b8a405db2693: la variante de 7 V#)
constexpr uint64_t kHash2 = 0xabf2e4efdcec565cull; // (cs_abf2e4efdcec565c: 10 V#, con mezcla de formas)

enum Motivo { MNativo, MUd, MGrupos, MFormato, MAlinea, MBufer, MVerifSaltado, MPush, MNegro, MSlots, MInit, MCalienta, MCount };
const char* const kMotivo[MCount] = {"nativo", "tabla ud ilegible", "grupos != (nverts+63)/64", "formato no admitido",
                                     "alineacion", "sin VkBuffer", "verificacion saltada", "push constants < 176 (10 V#)",
                                     "lista negra", "tabla de claves llena", "pipelines compilandose (hilo aparte)", "submalla nueva (calentando)"};
// (12-09i) Submallas vistas por la base de sus dos salidas: las 2 primeras veces (en fotogramas distintos) al emulador.
struct Vista {
	uint64_t pos = 0, tan = 0, fot = 0;
	uint32_t veces = 0;
};
constexpr uint32_t kVistasN = 8192;
inline Vista       g_vistas[kVistasN];
inline bool        Caliente(uint64_t pos, uint64_t tan, uint64_t fot) {
	auto& e = g_vistas[static_cast<uint32_t>(((pos ^ (tan << 7u)) * 0x9E3779B97F4A7C15ull) >> 51u) & (kVistasN - 1u)];
	if (e.pos != pos || e.tan != tan) {
		e = {pos, tan, fot, 1u}; // (nueva o sustituida: empieza de nuevo)
		return false;
	}
	if (e.veces > 2u) return true;
	if (e.fot != fot) e.fot = fot, ++e.veces; // (fotogramas 1 y 2 al emulador; desde el 3.o, nativo)
	return false;
}
// (12-09g, coste) Fases del camino nativo en el hilo de render (medidas 1 de cada 16 dispatches nativos).
enum Fase { FSondear, FLeer, FObtain, FInval, FGrabar, FAlta, FCount };
const char* const kFase[FCount] = {"sondear", "leer V#", "ObtainBuffer", "invalidar texturas", "grabar", "alta/hecho"};
// (12-09b) Clave de formatos de un dispatch: variante + palabra 3 del V# (formato, dst_sel, OOB) y stride de b0-b6.
// Cada clave tiene una palabra de alarma en la GPU (posicion NaN/Inf) y una marca de lista negra en el host: una clave
// con una diferencia en la verificacion o con alarma va al emulador el resto de la sesion.
constexpr uint32_t kSlots = 1024;
constexpr uint32_t kMuestras = 66; // (vertices muestreados por dispatch verificado: 0, paso, 2 paso...)

struct Estado {
	// (12-09g) 0 sin empezar, 1 compilandose en un hilo aparte, 2 listo, 3 roto. Antes Init iba DENTRO del primer
	// dispatch nativo del hilo de render: ~340 ms de una vez (log 20261209-113849-693: 545 dispatches x 616.82 us, y luego
	// cada dispatch nuevo solo sumaba ~3 us): un tiron y la media "616 us/dispatch" engañosa.
	std::atomic<int>        init_estado {0};
	double                  init_ms = 0.0;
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
		// (diagnostico del primer vertice distinto)
		uint32_t      slot = 0, nb = 7, vs[10][4] {};
		uint8_t       crudo[kMuestras][32] {}; // (indices 16 B + pesos 16 B de la RAM del juego, por muestra)
		bool          crudo_ok[kMuestras] {};
	};
	static constexpr uint64_t kTam = 512u * 1024u; // (por salida; scratch: 2 salidas; readback: 2 x (juego + nativo))
	Ranura   r[4];
	uint32_t next = 0, cada = 0;
	uint64_t comparadas = 0, vdist_pos = 0, vdist_tan = 0, vtot = 0;
	float    max_pos = 0.0f;
	uint32_t max_tan = 0;
	// (12-09b) claves, alarma y lista negra
	std::unordered_map<uint64_t, uint32_t> slots;
	uint8_t                                negro[kSlots] {};
	uint32_t                               nslots = 0, negros = 0, alarmas = 0, detalles = 0;
	VkBuffer                               alarma = VK_NULL_HANDLE;
	VmaAllocation                          alarma_mem = nullptr;
	volatile uint32_t*                     alarma_map = nullptr;
	uint64_t                               alinea_b[10] {};
	// (12-09b) coste en el hilo de render: nativo frente al emulador para estos dos CS
	uint64_t ns_nat = 0, k_nat = 0, ns_emu = 0, k_emu = 0;
	// (12-09g) fases (muestreo 1/16), memo de ObtainBuffer y verificacion con referencia sin escribir
	uint64_t fase_ns[FCount] {}, fase_k = 0, fase_cont = 0;
	uint64_t memo_lec = 0, memo_esc = 0, obtain_llamadas = 0, sin_leer = 0;
	uint64_t ref_vacia = 0, ref_fallo = 0;
	uint64_t signo_eq = 0; // (12-09h) marco con el signo del cuaternion cambiado y w ~ 0: misma rotacion
};
Estado g_s;

// ---- (12-12 piel-gd) KYTY_PIEL_GD=1 (fijo en el entorno o en una ventana de KYTY_CONVAR_AB). Apagado por defecto. ----
// El metodo de las sombras (GD2) en la piel nativa:
//  (1) ObtainBuffer de las ENTRADAS de malla (b0 indices, b1 pesos, b3/b4 y las formas cuando caen en un bloque de
//      MALLAS-PURAS) sellado por la epoca de MallaNativa (F3c): ObtainBuffer devuelve para esos rangos el VkBuffer del
//      bloque (Lookup: vale mientras `epoch` no se mueva; toda baja de VkBuffer/bloque la mueve, y la fosa solo destruye
//      por DeferOperation despues de este grabado). Antes no se memorizaban (Obtener solo memoriza buferes REGISTRADOS).
//      Los huesos (b2: la CPU los escribe cada fotograma) y las salidas siguen con la memo/ObtainBuffer de siempre.
//  (2) Lecturas de la tabla ud y las 3 constantes por Common::GuardedCopy directa; si alguna pagina no se lee, la de
//      siempre (NativeGuardedRead) entera: mismo resultado.
//  (3) Desglose aparte en [piel-ancla] (fases con GD, aciertos del sello y lecturas directas/lentas).
static bool PielGdEntorno() {
	static const bool on = [] { const char* v = std::getenv("KYTY_PIEL_GD"); return v != nullptr && v[0] == '1'; }();
	return on;
}
static bool PielGd() {
	if (PielGdEntorno()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_PIEL_GD");
	return slot->load(std::memory_order_relaxed) == 1;
}
struct GdEst {
	uint64_t fase_ns[6] {}, fase_k = 0, k = 0, ns = 0;
	uint64_t sello_ok = 0, sello_epoca = 0, sello_nuevo = 0, sello_no = 0, sello_spec = 0;
	uint64_t lec_dir = 0, lec_lenta = 0;
};
GdEst g_gd;
struct MemoMalla {
	uint64_t base = 0, size = 0, off = 0, epoca = 0;
	Buffer*  buf = nullptr;
};
constexpr uint32_t kMemoMallaN = 4096;
MemoMalla          g_mm[kMemoMallaN];
inline MemoMalla&  MemoMallaDe(uint64_t base, uint64_t size) {
	return g_mm[static_cast<uint32_t>(((base ^ (size << 40u)) * 0x9E3779B97F4A7C15ull) >> 52u) & (kMemoMallaN - 1u)];
}
inline bool LeeGd(bool gd, void* out, uint64_t addr, uint64_t n) {
	if (gd) {
		if (Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0) {
			++g_gd.lec_dir;
			return true;
		}
		++g_gd.lec_lenta;
	}
	return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
}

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

bool InitSync(GraphicContext& g);
// (12-09g) Los pipelines se crean en un hilo aparte la primera vez; mientras tanto estos CS van por el emulador (motivo
// "pipelines compilandose"). El hilo de render nunca espera al compilador del driver.
bool Init(GraphicContext& g) {
	auto&     s = g_s;
	const int e = s.init_estado.load(std::memory_order_acquire);
	if (e == 2) return true;
	if (e == 0) {
		int cero = 0;
		if (s.init_estado.compare_exchange_strong(cero, 1, std::memory_order_acq_rel)) {
			std::thread([&g] {
				auto&      st = g_s;
				const auto t0 = std::chrono::steady_clock::now();
				const bool ok = InitSync(g);
				st.init_ms    = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
				std::printf("[piel-pura-nat] pipelines %s en %.1f ms (hilo aparte, sin parar el render)\n", ok ? "listos" : "ROTOS",
				            st.init_ms);
				std::fflush(stdout);
				st.init_estado.store(ok ? 2 : 3, std::memory_order_release);
			}).detach();
		}
	}
	return false;
}
bool InitSync(GraphicContext& g) {
	auto& s = g_s;
	if (s.init) return !s.roto;
	s.init = true;
	s.roto = true;
	const auto crea = [&](int k, uint32_t nb, uint32_t push_bytes, const uint32_t* spv, size_t spv_bytes) {
		std::array<vk::DescriptorSetLayoutBinding, 11> b {};
		for (uint32_t i = 0; i <= nb; ++i) /* (+1: la alarma en binding nb) */ b[i] = {i, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = nb + 1;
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
	// (push: uvec4 v[N] + nverts + flags + nmorph + slot)
	if (!crea(0, 7, 7 * 16 + 16, GPU_PIEL_PURA_SPV, sizeof(GPU_PIEL_PURA_SPV))) return false;
	if (g.GetPhysicalDeviceProperties().limits.maxPushConstantsSize < 10 * 16 + 16 ||
	    !crea(1, 10, 10 * 16 + 16, GPU_PIEL_PURA_MORPH_SPV, sizeof(GPU_PIEL_PURA_MORPH_SPV)))
		s.pipe[1] = nullptr; // (sin la variante: esa va al emulador, motivo "push constants")
	{ // (12-09b) alarma: una palabra por clave, visible y coherente para el host (se lee sin invalidar)
		VkBufferCreateInfo c {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		c.size        = kSlots * 4u;
		c.usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		c.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		VmaAllocationCreateInfo a {};
		a.usage         = VMA_MEMORY_USAGE_AUTO;
		a.flags         = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
		a.requiredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		VmaAllocationInfo info {};
		if (vmaCreateBuffer(g.allocator, &c, &a, &s.alarma, &s.alarma_mem, &info) != VK_SUCCESS || info.pMappedData == nullptr)
			return false;
		s.alarma_map = static_cast<volatile uint32_t*>(info.pMappedData);
		for (uint32_t i = 0; i < kSlots; ++i) s.alarma_map[i] = 0;
	}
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
		bool           dist = false;
		for (uint32_t v = 0; v < r.nverts; v += paso) {
			// (12-09g) Referencia sin escribir: posicion del juego con sus bytes a 0 (log 20261209-113849-693, claves 0 y 2:
			// "pos juego 0 0 0" contra un nativo normal, y el marco del juego igual al nativo en la clave 0). Un vertice
			// skinneado no sale en (0,0,0) exacto: es la copia de un rango que el dispatch del juego aun no habia escrito.
			// No cuenta como diferencia (ni lleva a la lista negra); se cuenta aparte ("ref sin escribir").
			if (static_cast<uint64_t>(v) * r.stride[0] + 6 <= r.bytes[0]) {
				const uint8_t* a0   = r.rb_map + v * r.stride[0];
				bool           cero = true;
				for (uint32_t q = 0; q < (r.fmt[0] == 71 ? 6u : 12u); ++q) cero &= a0[q] == 0;
				if (cero) {
					++s.ref_vacia;
					continue;
				}
			}
			++s.vtot;
			bool vd = false;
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
				if (d > 1e-3f) ++s.vdist_pos, vd = true;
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
					uint32_t meq = 0; // (contra el negado: x' = 1023 - x)
					float    lq  = 0.0f;
					for (int k = 0; k < 3; ++k) {
						const int x = static_cast<int>((wc >> (10 * k)) & 0x3ffu), y = static_cast<int>((wd >> (10 * k)) & 0x3ffu);
						m   = std::max<uint32_t>(m, static_cast<uint32_t>(std::abs(x - y)));
						meq = std::max<uint32_t>(meq, static_cast<uint32_t>(std::abs(x + y - 1023)));
						const float q = 2.0f * (static_cast<float>(x) / 1023.0f) - 1.0f;
						lq += q * q;
					}
					const uint32_t mw = static_cast<uint32_t>(std::abs(static_cast<int>(wc >> 30u) - static_cast<int>(wd >> 30u)));
					m = std::max<uint32_t>(m, mw);
					// (12-09h) Signo equivalente: el marco se guarda como v = q.xyz/sqrt(1+w) y se lee (este mismo CS, entrada
					// b4 del mismo formato) como q = (sqrt(2-L) v, 1-L), T/N = columnas de la matriz de q: CUADRATICA en q,
					// igual para q y -q. Con w ~ 0 (L ~ 1, rama w2 == 0 de la ISA: se niega todo) el redondeo de una suma
					// decide el signo; v y -v dan la misma matriz salvo O(4|1-L|). Los 4 [piel-pura-dif] del log
					// 20261209-124112-177 eran eso: x+y = 1023 exacto en las tres componentes, w igual, |1-L| < 0.002.
					if (m > 1 && meq <= 1 && mw == 0 && std::fabs(1.0f - lq) <= 4.0f / 1023.0f) {
						++s.signo_eq;
						m = 0;
					}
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
				if (m > 1) ++s.vdist_tan, vd = true;
				s.max_tan = std::max(s.max_tan, m);
			}
			if (vd && !dist) {
				dist = true;
				if (s.detalles < 40) { // (primer vertice distinto del dispatch; 40 lineas como mucho por sesion)
					++s.detalles;
					const uint32_t k = std::min(v / paso, kMuestras - 1);
					std::string    l;
					char           t[256];
					std::snprintf(t, sizeof(t), "[piel-pura-dif] vertice %u de nverts %u, variante %u V#, clave %u |", v, r.nverts, r.nb, r.slot);
					l += t;
					for (uint32_t b = 0; b < r.nb; ++b) {
						ShaderBufferResource x;
						std::memcpy(x.fields, r.vs[b], 16);
						std::snprintf(t, sizeof(t), " b%u fmt %u st %u nr %u sel 0x%03x oob %u;", b, x.RawFormat(), x.Stride(), x.NumRecords(),
						              x.DstSelXYZW(), x.OutOfBounds());
						l += t;
					}
					uint32_t ci[4] {}, cw[4] {};
					if (r.crudo_ok[k]) std::memcpy(ci, r.crudo[k], 16), std::memcpy(cw, r.crudo[k] + 16, 16);
					std::snprintf(t, sizeof(t), " | huesos nr %u | crudo%s idx %08x %08x %08x %08x pesos %08x %08x %08x %08x", r.vs[2][2],
					              r.crudo_ok[k] ? "" : " (ilegible)", ci[0], ci[1], ci[2], ci[3], cw[0], cw[1], cw[2], cw[3]);
					l += t;
					uint32_t pj[3] {}, pn[3] {}, mj[4] {}, mn[4] {};
					const uint8_t* a = r.rb_map + v * r.stride[0];
					const uint8_t* b = r.rb_map + Estado::kTam + v * r.stride[0];
					const uint8_t* c = r.rb_map + 2 * Estado::kTam + v * r.stride[1];
					const uint8_t* e = r.rb_map + 3 * Estado::kTam + v * r.stride[1];
					std::memcpy(pj, a, r.fmt[0] == 71 ? 6 : 12), std::memcpy(pn, b, r.fmt[0] == 71 ? 6 : 12);
					const uint32_t mb = std::min<uint32_t>(16, BytesFormato(r.fmt[1]));
					std::memcpy(mj, c, mb), std::memcpy(mn, e, mb);
					bool nan = false;
					if (r.fmt[0] != 71)
						for (int q = 0; q < 3; ++q) nan |= !std::isfinite(F32(b + q * 4)) || !std::isfinite(F32(a + q * 4));
					std::snprintf(t, sizeof(t), " | pos juego %g %g %g nativo %g %g %g%s", r.fmt[0] == 71 ? 0.0 : F32(a), r.fmt[0] == 71 ? 0.0 : F32(a + 4),
					              r.fmt[0] == 71 ? 0.0 : F32(a + 8), r.fmt[0] == 71 ? 0.0 : F32(b), r.fmt[0] == 71 ? 0.0 : F32(b + 4),
					              r.fmt[0] == 71 ? 0.0 : F32(b + 8), nan ? " NaN/Inf" : "");
					l += t;
					std::snprintf(t, sizeof(t), " (crudo %08x %08x %08x / %08x %08x %08x) | marco juego %08x %08x nativo %08x %08x\n", pj[0], pj[1],
					              pj[2], pn[0], pn[1], pn[2], mj[0], mj[1], mn[0], mn[1]);
					l += t;
					std::fputs(l.c_str(), stdout);
				}
			}
		}
		// (12-09b) Diferencia en esta clave de formatos: al emulador el resto de la sesion (nunca mas negro por ella).
		if (dist && r.slot < kSlots && s.negro[r.slot] == 0) {
			s.negro[r.slot] = 1;
			++s.negros;
			std::printf("[piel-pura-nat] clave %u a la LISTA NEGRA (diferencia en la verificacion): al emulador el resto de la sesion\n", r.slot);
		}
	}
}

std::atomic<uint64_t> g_alta_emu {0}, g_alta_emu_fallo {0}; // (12-10) salidas publicadas tras un dispatch del emulador
std::atomic<RenderContext*> g_ctx {nullptr};   // (12-10zb) el del hilo de render, para PielPuraObtenerSalida
std::atomic<uint64_t>       g_obt_ahora[3] {}; // (12-10zb) publicadas / sin cerrojo a tiempo / sin bufer valido
void Informe() {
	auto& s = g_s;
	std::printf("[piel-pura-nat] (12-10zb) salidas obtenidas EN EL FOTOGRAMA por las sombras (hilo del juego): publicadas %llu, sin cerrojo a "
	            "tiempo %llu, sin bufer valido %llu\n", static_cast<unsigned long long>(g_obt_ahora[0].load()),
	            static_cast<unsigned long long>(g_obt_ahora[1].load()), static_cast<unsigned long long>(g_obt_ahora[2].load()));
	std::printf("[piel-pura-nat] (12-10) salidas del EMULADOR publicadas en piel-sombras %llu (sin bufer %llu) | traspasadas al unir "
	            "buferes %llu\n", static_cast<unsigned long long>(g_alta_emu.load()), static_cast<unsigned long long>(g_alta_emu_fallo.load()),
	            static_cast<unsigned long long>(PielSombras::g_traspasadas.load()));
	std::printf("[piel-pura-nat] (12-10b) copias pedidas por las sombras resueltas con el bufer de la cache %llu, sin resolver %llu | (12-10n) re-pedidas al morir su VkBuffer %llu\n",
	            static_cast<unsigned long long>(PielSombras::G().resueltas.load()), static_cast<unsigned long long>(PielSombras::G().no_resueltas.load()),
	            static_cast<unsigned long long>(PielSombras::g_repedidas.load()));
	std::printf("[piel-pura-nat] dispatches %llu: NATIVOS %llu (vertices %llu) | al emulador: tabla ud %llu, grupos %llu, formato "
	            "%llu, alineacion %llu, sin VkBuffer %llu | verificacion: saltadas %llu, comparadas %llu, vertices %llu, "
	            "DISTINTOS posicion %llu (err rel max %.2e) marco %llu (max %u pasos del formato: 10 bits en 10_10_10_2), signo equivalente %llu\n",
	            static_cast<unsigned long long>(s.total), static_cast<unsigned long long>(s.n[MNativo]),
	            static_cast<unsigned long long>(s.verts), static_cast<unsigned long long>(s.n[MUd]),
	            static_cast<unsigned long long>(s.n[MGrupos]), static_cast<unsigned long long>(s.n[MFormato]),
	            static_cast<unsigned long long>(s.n[MAlinea]), static_cast<unsigned long long>(s.n[MBufer]),
	            static_cast<unsigned long long>(s.n[MVerifSaltado]), static_cast<unsigned long long>(s.comparadas),
	            static_cast<unsigned long long>(s.vtot), static_cast<unsigned long long>(s.vdist_pos),
	            static_cast<double>(s.max_pos), static_cast<unsigned long long>(s.vdist_tan), s.max_tan,
	            static_cast<unsigned long long>(s.signo_eq));
	std::printf("[piel-pura-nat] variante 10 V# (formas): nativos %llu (vertices %llu), sin push constants %llu\n",
	            static_cast<unsigned long long>(s.nat_morph), static_cast<unsigned long long>(s.verts_morph),
	            static_cast<unsigned long long>(s.n[MPush]));
	std::printf("[piel-pura-nat] claves %u, en lista negra %u (alarmas NaN/Inf %u), dispatches por lista negra %llu | alineacion por "
	            "bufer b0-b9: %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu | hilo de render: nativo %.2f us/dispatch (%llu), "
	            "emulador %.2f us/dispatch (%llu)\n",
	            s.nslots, s.negros, s.alarmas, static_cast<unsigned long long>(s.n[MNegro] + s.n[MSlots]),
	            static_cast<unsigned long long>(s.alinea_b[0]), static_cast<unsigned long long>(s.alinea_b[1]),
	            static_cast<unsigned long long>(s.alinea_b[2]), static_cast<unsigned long long>(s.alinea_b[3]),
	            static_cast<unsigned long long>(s.alinea_b[4]), static_cast<unsigned long long>(s.alinea_b[5]),
	            static_cast<unsigned long long>(s.alinea_b[6]), static_cast<unsigned long long>(s.alinea_b[7]),
	            static_cast<unsigned long long>(s.alinea_b[8]), static_cast<unsigned long long>(s.alinea_b[9]),
	            s.k_nat != 0 ? static_cast<double>(s.ns_nat) / 1000.0 / static_cast<double>(s.k_nat) : 0.0,
	            static_cast<unsigned long long>(s.k_nat),
	            s.k_emu != 0 ? static_cast<double>(s.ns_emu) / 1000.0 / static_cast<double>(s.k_emu) : 0.0,
	            static_cast<unsigned long long>(s.k_emu));
	{ // (12-09g) coste por fases del camino nativo y lo que hizo la memo; verificacion sin referencia
		std::string l = "[piel-pura-nat] fases (us/dispatch nativo, 1 de cada 16):";
		double      tot = 0.0;
		for (int f = 0; f < FCount; ++f) {
			const double us = s.fase_k != 0 ? static_cast<double>(s.fase_ns[f]) / 1000.0 / static_cast<double>(s.fase_k) : 0.0;
			tot += us;
			char t[64];
			std::snprintf(t, sizeof(t), " %s %.2f", kFase[f], us);
			l += t;
		}
		char t[512];
		std::snprintf(t, sizeof(t), " | total %.2f | ObtainBuffer: llamadas %llu, memo lectura %llu, memo escritura %llu, V# no leidos %llu | "
		              "pipelines %.1f ms (al emulador mientras: %llu) | verificacion: ref sin escribir %llu vertices, sin bufer %llu\n",
		              tot, static_cast<unsigned long long>(s.obtain_llamadas), static_cast<unsigned long long>(s.memo_lec),
		              static_cast<unsigned long long>(s.memo_esc), static_cast<unsigned long long>(s.sin_leer), s.init_ms,
		              static_cast<unsigned long long>(s.n[MInit]), static_cast<unsigned long long>(s.ref_vacia),
		              static_cast<unsigned long long>(s.ref_fallo));
		l += t;
		std::fputs(l.c_str(), stdout);
	}
	{ // (12-12 piel-gd) [piel-ancla]: lo mismo con KYTY_PIEL_GD=1 (las fases de arriba quedan solo para la base)
		const auto& d = g_gd;
		std::string l = "[piel-ancla] KYTY_PIEL_GD: dispatches nativos " + std::to_string(d.k);
		char        t[640];
		std::snprintf(t, sizeof(t), " | hilo de render %.2f us/dispatch | fases (1 de cada 16):",
		              d.k != 0 ? static_cast<double>(d.ns) / 1000.0 / static_cast<double>(d.k) : 0.0);
		l += t;
		double tot = 0.0;
		for (int f = 0; f < FCount; ++f) {
			const double us = d.fase_k != 0 ? static_cast<double>(d.fase_ns[f]) / 1000.0 / static_cast<double>(d.fase_k) : 0.0;
			tot += us;
			std::snprintf(t, sizeof(t), " %s %.2f", kFase[f], us);
			l += t;
		}
		std::snprintf(t, sizeof(t), " | total %.2f | sello de malla: ACIERTOS %llu, sellados %llu, epoca movida %llu, no sellable %llu, "
		              "con especulacion/grabador %llu | lecturas ud/const: directas %llu, lentas %llu\n",
		              tot, static_cast<unsigned long long>(d.sello_ok), static_cast<unsigned long long>(d.sello_nuevo),
		              static_cast<unsigned long long>(d.sello_epoca), static_cast<unsigned long long>(d.sello_no),
		              static_cast<unsigned long long>(d.sello_spec), static_cast<unsigned long long>(d.lec_dir),
		              static_cast<unsigned long long>(d.lec_lenta));
		l += t;
		std::fputs(l.c_str(), stdout);
	}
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
	uint64_t         base[2] {}, size[2] {}; // (rangos del juego de las dos salidas: V# b5/b6 enteros)
	// (12-10, piel-sombras) Dispatch de skinning que acaba en el EMULADOR (calentamiento de submalla nueva, muestra de
	// verificacion, lista negra, ranuras...): su salida de posicion se publica igual en piel-sombras, DESPUES del dispatch
	// del juego, con el VkBuffer de la cache que ese dispatch acaba de escribir (ObtainBuffer como ESCRITO, igual que la
	// referencia de la verificacion). Antes solo publicaba el nativo: las submallas cuyo unico recalculo fue por el
	// emulador (las de la seleccion de 0xabbc90 que no se recalculan cada fotograma) no estaban NUNCA en la tabla y su
	// sombra iba al juego todos los fotogramas ("sin salida en piel-sombras", log 20261210-012219: 134.479 draws).
	uint64_t         alta_base = 0, alta_size = 0, alta_escritos = 0, alta_fot = 0, alta_tan = 0;
	uint32_t         alta_stride = 0, alta_nverts = 0;
	void             AltaEmu();
	~Pendiente() {
		if (alta_base != 0 && ctx != nullptr) AltaEmu();
		if (r == nullptr) return;
		const RenderLockGuard lock(ctx->GetMutex()); // (el del dispatch ya se solto: Pendiente se declara antes)
		// (12-09g) La referencia del juego se busca AHORA, despues de su DISPATCH, y como ESCRITA: el mismo bufer que su
		// dispatch acaba de escribir (antes se pedia antes del dispatch y como lectura: MALLA-NATIVA/FRAME-NATIVO2 dan
		// para una lectura OTRO VkBuffer, y una union del rango por la escritura del juego deja el viejo atras -> la copia
		// leia ceros: "pos juego 0 0 0", claves 0 y 2 a la lista negra sin razon).
		vk::Buffer real[2] {};
		uint64_t   real_off[2] {};
		for (int k = 0; k < 2; ++k) {
			auto [b, off] = ctx->GetBufferCache().ObtainBuffer(base[k], size[k], true, false);
			if (b == nullptr || off + r->bytes[k] > b->Size()) {
				++g_s.ref_fallo;
				r->busy = false; // (sin referencia: esta muestra no se compara)
				return;
			}
			real[k]     = b->Handle();
			real_off[k] = off; // (el elemento 0 del V#: lo mismo que el nativo escribe en scratch + r->off[k])
		}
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
bool PielPuraObtenerSalida(uint64_t base, uint64_t bytes, uint64_t max_ns) {
	namespace P = PielPuraNat;
	RenderContext* const ctx = P::g_ctx.load(std::memory_order_acquire);
	if (ctx == nullptr || base == 0 || bytes == 0) return false;
	auto& mx = ctx->GetMutex();
	if (!mx.TryRequesterLock(max_ns)) {
		P::g_obt_ahora[1].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	auto&   cache = ctx->GetBufferCache();
	Buffer* b     = cache.GetBufferIfLive(cache.RegisteredBuffer(base, bytes));
	if (b == nullptr) {
		(void)cache.ObtainBuffer(base, bytes, false, false);
		b = cache.GetBufferIfLive(cache.RegisteredBuffer(base, bytes));
	}
	const bool ok = b != nullptr && base >= b->CpuAddress() && base - b->CpuAddress() + bytes <= b->Size() && !cache.IsRegionCpuModified(base, bytes);
	if (ok) PielSombras::Alta(base, ctx->FrameNumber() + 1u, static_cast<VkBuffer>(b->Handle()), base - b->CpuAddress(), bytes, 12u);
	mx.Unlock();
	P::g_obt_ahora[ok ? 0 : 2].fetch_add(1, std::memory_order_relaxed);
	return ok;
}
bool PielPuraRenderListo() { return PielPuraNat::g_ctx.load(std::memory_order_acquire) != nullptr; }
// (12-10zf) motivo de cada diferida no resuelta en el ancla: [0] sin contexto/argumentos, [1] ObtainBuffer sin bufer,
// [2] el bufer no cubre el rango, [3] sin alinear a 4. (Contadores informativos: [4] resueltas con el bufer que DEVUELVE
// ObtainBuffer y no es el registrado de la pagina; [5] rango aun con bytes de la CPU tras ObtainBuffer, se usa igual.)
std::atomic<uint64_t> g_resolver_mot[6] {};
bool PielPuraResolverCacheBda(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off, uint64_t* bda, bool sello);
bool PielPuraResolverCache(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off) {
	return PielPuraResolverCacheBda(base, bytes, buf, off, nullptr, false);
}
// (12-12 F3) Cache por objeto con SELLO (solo hilo de render, bajo el cerrojo del contexto): rango -> bufer REGISTRADO de
// la cache, desplazamiento y direccion, con la epoca de registro del momento. Se reutiliza sin ObtainBuffer solo si:
//  - ningun bufer se registro ni se quito en las regiones del rango desde entonces (RegisteredSince con la
//    RegistrationEpoch del sellado: borrado, union, recreado),
//  - la epoca de escrituras de la CPU del rango (CpuModificationEpoch, la misma prueba que usan las memorias de
//    traduccion) es la misma y no es 0 (con 0 no se puede probar nada: no se sella),
//  - el mismo id sigue vivo, cubre el rango y tiene el mismo VkBuffer (TouchLiveBuffer: ademas refresca su LRU como
//    ObtainBuffer, para que el recolector no lo retire por no verlo usado).
// Si no, ObtainBuffer normal (y se vuelve a sellar). Motivos: 0 acierto, 1 nuevo, 2 epoca (registro/borrado), 3 CPU
// escribio, 4 id muerto o distinto, 5 bufer no registrado (no se sella).
namespace PielSello {
struct Ent {
	Common::SlotId id {};
	VkBuffer       vk  = VK_NULL_HANDLE;
	uint64_t       off = 0, bda = 0, epoca = 0, cpu = 0;
	bool           malla = false; // (F3c) bufer de MALLA-NATIVA/MallasPuras: vale mientras MallaNativa::Get().epoch no se mueva
};
inline std::unordered_map<uint64_t, Ent> g_tabla; // clave = base ^ (bytes << 40)
inline std::atomic<uint64_t>             g_mot[10] {}; // (F3b: 5 no registrado, 6 epoca no probable, 7 CPU sucia; F3c: 8 malla con la epoca movida, 9 selladas de malla)
} // namespace PielSello
uint64_t PielPuraSelloMotivo(int i) { return i >= 0 && i < 10 ? PielSello::g_mot[i].load(std::memory_order_relaxed) : 0; }
// (12-12 F1 GPU-driven) igual, y ademas la direccion de dispositivo del rango (0 si ese bufer de la cache no tiene
// SHADER_DEVICE_ADDRESS: entonces ese draw sigue por el camino de siempre).
bool PielPuraResolverCacheBda(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off, uint64_t* bda, bool sello) {
	namespace P = PielPuraNat;
	namespace S = PielSello;
	if (bda != nullptr) *bda = 0;
	RenderContext* const ctx = P::g_ctx.load(std::memory_order_acquire);
	if (ctx == nullptr || base == 0 || bytes == 0 || buf == nullptr || off == nullptr) return false;
	auto& mx = ctx->GetMutex();
	mx.Lock();
	auto&          cache = ctx->GetBufferCache();
	const uint64_t clave = base ^ (bytes << 40u);
	S::Ent*        ent   = nullptr;
	if (sello) {
		auto it = S::g_tabla.find(clave);
		int  m  = 1;
		if (it != S::g_tabla.end()) {
			ent = &it->second;
			if (ent->malla) m = ::MallaNativa::Get().epoch.load(std::memory_order_acquire) == ent->epoca ? 0 : 8;
			else if (cache.RegisteredSince(base, bytes, ent->epoca)) m = 2;
			else if (bool ok = false; cache.CpuModificationEpochProbada(base, bytes, &ok) != ent->cpu || !ok || cache.IsRegionCpuModified(base, bytes)) m = 3;
			else if (!cache.TouchLiveBuffer(ent->id, vk::Buffer(ent->vk), base, bytes) || cache.GetBufferIfLive(ent->id) == nullptr) m = 4;
			else m = 0;
		}
		S::g_mot[m].fetch_add(1, std::memory_order_relaxed);
		if (m == 0) {
			(void)PielSombras::Fijar(ent->vk);
			*buf = reinterpret_cast<uint64_t>(ent->vk);
			*off = ent->off;
			if (bda != nullptr) *bda = ent->bda;
			mx.Unlock();
			return true;
		}
	}
	auto [ob, ooff] = cache.ObtainBuffer(base, bytes, false, false);
	const bool ok   = ob != nullptr && ooff + bytes <= ob->Size();
	if (ok) {
		const VkBuffer vb = static_cast<VkBuffer>(ob->Handle());
		(void)PielSombras::Fijar(vb);
		*buf = reinterpret_cast<uint64_t>(vb);
		*off = ooff;
		if (bda != nullptr && ob->HasDeviceAddress()) *bda = static_cast<uint64_t>(ob->BufferDeviceAddress()) + ooff;
		if (sello) { // (F3) sellar solo si es el bufer REGISTRADO del rango (no uno de paso) y no quedan bytes de la CPU
			const Common::SlotId id = cache.RegisteredBuffer(base, bytes);
			Buffer* const        rb = id ? cache.GetBufferIfLive(id) : nullptr;
			bool                 probada = false;
			const uint64_t       cpu     = rb == ob ? cache.CpuModificationEpochProbada(base, bytes, &probada) : 0;
			int                  no      = rb != ob ? 5 : !probada ? 6 : cache.IsRegionCpuModified(base, bytes) ? 7 : -1;
			if (no == 5 && ::MallaNativa::On() && ::MallaNativa::PurasOn()) {
				// (F3c) No es de la cache: es el VkBuffer del bloque de malla (ObtainBuffer -> MallaNativa::Lookup). Con
				// MALLAS-PURAS su contenido no cambia (Ghidra: ningun escritor de CPU tras 0xaa06a0; baja en 0xaa1d10) y el
				// VkBuffer vive mientras `epoch` no se mueva (toda baja de VkBuffer o de bloque la mueve: Bury/EraseLocked).
				// Se comprueba que el bloque que cubre el rango sea ESE bufer (LeerListo, con su fijacion, que se suelta).
				const uint64_t ep  = ::MallaNativa::Get().epoch.load(std::memory_order_acquire);
				uint64_t       plo = 0;
				void* const    g   = ::MallaNativa::LeerListo(base, bytes, &plo);
				if (g != nullptr) ::MallaNativa::Soltar(g);
				if (g == static_cast<void*>(ob) && base - plo == ooff) {
					if (S::g_tabla.size() > 262144u) S::g_tabla.clear();
					S::Ent e {};
					e.vk = vb, e.off = ooff, e.bda = bda != nullptr ? *bda : 0, e.epoca = ep, e.malla = true;
					S::g_tabla[clave] = e;
					S::g_mot[9].fetch_add(1, std::memory_order_relaxed);
					no = -2;
				}
			}
			if (no == -2) {
			} else if (no < 0) {
				if (S::g_tabla.size() > 262144u) S::g_tabla.clear();
				S::g_tabla[clave] = {id, vb, ooff, bda != nullptr ? *bda : 0, cache.RegistrationEpoch(), cpu};
			} else {
				S::g_mot[no].fetch_add(1, std::memory_order_relaxed);
				S::g_tabla.erase(clave);
			}
		}
	}
	mx.Unlock();
	return ok;
}
bool PielPuraResolverEnRender(uint64_t base, uint64_t bytes, uint64_t* buf, uint64_t* off) {
	namespace P = PielPuraNat;
	RenderContext* const ctx = P::g_ctx.load(std::memory_order_acquire);
	if (ctx == nullptr || base == 0 || bytes == 0 || buf == nullptr || off == nullptr) {
		g_resolver_mot[0].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	auto& mx = ctx->GetMutex();
	mx.Lock(); // (hilo de render = dueno: recursivo, sin espera)
	auto& cache = ctx->GetBufferCache();
	// (12-10zf) CAUSA de las PERDIDAS (log 20261210-213146-462, 265): antes se descartaba lo que devuelve ObtainBuffer y se
	// pedia RegisteredBuffer(base, bytes), que es nulo cuando el rango no cae entero en el bufer registrado de su primera
	// pagina (rango partido entre dos bufferes / union en curso: ObtainBuffer da entonces OTRO bufer que si lo cubre), y se
	// exigia ademas que la CPU no tuviera bytes en el rango. El draw del juego lee justo lo que devuelve ObtainBuffer en este
	// punto de la DCB: eso es lo que se usa ahora (misma pose, mismo VkBuffer que el juego).
	auto [ob, ooff] = cache.ObtainBuffer(base, bytes, false, false);
	Buffer*  b  = ob;
	uint64_t o  = ooff;
	int      mot = -1;
	if (b == nullptr) {
		b = cache.GetBufferIfLive(cache.RegisteredBuffer(base, bytes));
		o = b != nullptr && base >= b->CpuAddress() ? base - b->CpuAddress() : 0;
	} else if (P::Modo() == 3 && !cache.RegisteredBuffer(base, bytes)) { // (12-11b: solo diagnostico; fuera de verificacion
		g_resolver_mot[4].fetch_add(1, std::memory_order_relaxed);    //  se ahorra la busqueda en cada draw diferido)
	}
	if (b == nullptr) mot = 1;
	else if (o + bytes > b->Size()) mot = 2;
	else if (o % 4 != 0) mot = 3;
	if (mot < 0) {
		if (P::Modo() == 3 && cache.IsRegionCpuModified(base, bytes)) g_resolver_mot[5].fetch_add(1, std::memory_order_relaxed); // (12-11b)
		const VkBuffer vb = static_cast<VkBuffer>(b->Handle());
		PielSombras::Alta(base, ctx->FrameNumber() + 1u, vb, o, bytes, 12u);
		(void)PielSombras::Fijar(vb);
		*buf = reinterpret_cast<uint64_t>(vb);
		*off = o;
	} else {
		g_resolver_mot[mot].fetch_add(1, std::memory_order_relaxed);
	}
	mx.Unlock();
	return mot < 0;
}
uint64_t PielPuraResolverMotivo(int i) { return i >= 0 && i < 6 ? g_resolver_mot[i].load(std::memory_order_relaxed) : 0; }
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

namespace PielPuraNat {
// (12-09g, coste) Memo de ObtainBuffer por rango, con las MISMAS pruebas que la tabla del emulador usa para no repetirlo
// (table-xpr.inc: V# de solo lectura "held" y escritos por trad1): el camino del emulador para estos CS costaba 1.77
// us/dispatch porque no repite ObtainBuffer; el nativo lo llamaba 7-10 veces por dispatch (~3 us).
//  - lectura: mismo bufer vivo (TouchLiveBuffer: el LRU como ObtainBuffer), ningun bufer registrado/quitado en sus
//    regiones desde entonces, y la CPU no escribio el rango (epoca de sus regiones igual, o rango limpio como range_clean).
//  - escritura: Trad1RenoteWritten (lo que ObtainBuffer hace con un rango ya escrito: politica, vaciado de lecturas de
//    vuelta, LRU, notas de escritura de la GPU) si la cobertura de la GPU de sus regiones no se movio.
struct Memo {
	uint64_t base = 0, size = 0;
	bool     write = false;
	Buffer*  buf = nullptr;
	BufferId id {};
	uint64_t off = 0, reg = 0, cpu = 0, cov = 0;
};
constexpr uint32_t kMemoN = 4096; // (potencia de 2; ~10 rangos por dispatch, ~1300 dispatches por fotograma)
Memo               g_memo[kMemoN];
inline Memo&       MemoDe(uint64_t base, uint64_t size, bool write) {
	return g_memo[static_cast<uint32_t>(((base ^ (size << 40u) ^ (write ? 0x5bd1e995ull : 0ull)) * 0x9E3779B97F4A7C15ull) >> 52u) & (kMemoN - 1u)];
}
std::pair<Buffer*, uint64_t> Obtener(BufferCache& cache, uint64_t base, uint64_t size, bool write, bool gd = false) {
	auto& s = g_s;
	// (12-12 piel-gd) sello de malla: mismas condiciones en que ObtainBuffer daria el bloque de MallaNativa (lectura, no
	// texel, sin especulacion ni grabador de otro hilo) y la epoca de MallaNativa sin moverse desde el sellado.
	const bool gd_malla = gd && !write && ::MallaNativa::On() && ::MallaNativa::PurasOn();
	bool       gd_ctx   = false;
	if (gd_malla) {
		gd_ctx = Spec::Current() == nullptr && CommandScheduler::ThreadRecorder() == nullptr;
		if (!gd_ctx) {
			++g_gd.sello_spec;
		} else {
			auto& mm = MemoMallaDe(base, size);
			if (mm.buf != nullptr && mm.base == base && mm.size == size) {
				if (::MallaNativa::Get().epoch.load(std::memory_order_acquire) == mm.epoca) {
					++g_gd.sello_ok;
					return {mm.buf, mm.off};
				}
				++g_gd.sello_epoca;
				mm.buf = nullptr;
			}
		}
	}
	if (write) cache.Trad1EnableCoverage(); // (una vez: sin el sello por region no hay prueba de cobertura)
	auto& m = MemoDe(base, size, write);
	if (m.buf != nullptr && m.base == base && m.size == size && m.write == write) {
		bool reg_ok = m.reg == cache.RegistrationEpoch();
		if (!reg_ok && !cache.RegisteredSince(base, size, m.reg)) reg_ok = true, m.reg = cache.RegistrationEpoch();
		if (reg_ok) {
			if (!write) {
				if (cache.TouchLiveBuffer(m.id, m.buf->Handle(), base, size)) {
					const uint64_t e = cache.CpuModificationEpoch(base, size);
					bool           limpio = e != 0 && e == m.cpu;
					if (!limpio) {
						limpio = !cache.IsRegionCpuModified(base, size);
						for (auto rg = base / TRACKER_REGION_SIZE; limpio && rg <= (base + size - 1) / TRACKER_REGION_SIZE; ++rg)
							limpio = !cache.DeferredProtectionPending(rg * TRACKER_REGION_SIZE);
						if (limpio) m.cpu = e;
					}
					if (limpio) {
						++s.memo_lec;
						return {m.buf, m.off};
					}
				}
			} else if (cache.GetBufferIfLive(m.id) == m.buf &&
			           cache.Trad1RenoteWritten(m.id, m.buf, base, size, cache.RegistrationEpoch(), m.cov)) {
				++s.memo_esc;
				return {m.buf, m.off};
			}
		}
	}
	++s.obtain_llamadas;
	m.buf     = nullptr;
	auto [b, off] = cache.ObtainBuffer(base, size, write, false);
	if (b == nullptr) return {b, off};
	// (Solo un bufer registrado de la cache: MALLA-NATIVA / FRAME-NATIVO2 / anillo no se memorizan.)
	const BufferId id = cache.RegisteredBuffer(base, size);
	if (cache.GetBufferIfLive(id) == b) {
		const uint64_t e = cache.CpuModificationEpoch(base, size);
		if (write || e != 0) m = {base, size, write, b, id, off, cache.RegistrationEpoch(), e, cache.GpuCoverageEpoch()};
	} else if (gd_malla && gd_ctx) {
		// (12-12 piel-gd, como F3c) Se sella solo si el bloque de malla que cubre el rango es ESE bufer y ese desplazamiento
		// (LeerListo con su fijacion, que se suelta); epoca leida ANTES de comprobar: si se mueve despues, el sello falla.
		const uint64_t ep  = ::MallaNativa::Get().epoch.load(std::memory_order_acquire);
		uint64_t       plo = 0;
		void* const    g   = ::MallaNativa::LeerListo(base, size, &plo);
		if (g != nullptr) ::MallaNativa::Soltar(g);
		if (g == static_cast<void*>(b) && base >= plo && base - plo == off) {
			auto& mm = MemoMallaDe(base, size);
			mm       = {base, size, off, ep, b};
			++g_gd.sello_nuevo;
		} else {
			++g_gd.sello_no;
		}
	}
	return {b, off};
}
void Pendiente::AltaEmu() {
	const RenderLockGuard lock(ctx->GetMutex());
	auto [b, off] = Obtener(ctx->GetBufferCache(), alta_base, alta_size, true); // (el bufer que el juego acaba de escribir)
	if (b == nullptr || off + alta_escritos > b->Size()) {
		g_alta_emu_fallo.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	MarcaHecho(alta_base, alta_tan, alta_fot, alta_nverts);
	PielSombras::Alta(alta_base, alta_fot, static_cast<VkBuffer>(b->Handle()), off, alta_escritos, alta_stride);
	g_alta_emu.fetch_add(1, std::memory_order_relaxed);
}
// (12-10b, log 20261210-020700: "sin salida" 381.433 con la clave correcta) La sombra busca la copia k que dice el sello
// de 0x9f80a0 (la que dibuja el juego) y la tabla solo tiene la k^1: la copia k la escribe un dispatch que no pasa por
// aqui (otro CS). Lo que el draw del juego lee es el bufer REGISTRADO de la cache que cubre ese rango, en el mismo punto
// de la DCB que el ancla de la sombra: se publica ese (sin copia, misma pose que el juego), solo si la CPU no tiene el
// rango modificado (el draw del juego lo subiria antes; el nativo no). Muere / Traspasa lo siguen como a los demas.
// (12-10z) las no resueltas se REINTENTAN en cada ResolverPedidas durante kReintento fotogramas (antes se perdian hasta
// que una sombra volvia a fallar = un fotograma al juego por cada intento).
void ResolverPedidas(RenderContext& context) {
	static std::unordered_map<uint64_t, uint64_t> m;
	struct Reint {
		uint64_t bytes = 0, desde = 0;
	};
	static std::unordered_map<uint64_t, Reint> reint;
	constexpr uint64_t                         kReintento = 8;
	static uint64_t                            ult_fot = 0;
	m.clear();
	PielSombras::TomarPedidas(m);
	const uint64_t fot = context.FrameNumber() + 1u;
	if (m.empty() && (reint.empty() || ult_fot == fot)) return; // (reintentos: una vez por fotograma)
	ult_fot     = fot;
	auto& cache = context.GetBufferCache();
	auto& g     = PielSombras::G();
	for (const auto& [base, bf]: m) {
		if (auto r = reint.find(base); r != reint.end()) r->second.bytes = bf;
		else reint.emplace(base, Reint {bf, fot});
	}
	for (auto ri = reint.begin(); ri != reint.end();) {
		const uint64_t base = ri->first, bf = ri->second.bytes, bytes = bf & ~(PielSombras::kSoloGpu | PielSombras::kObtener);
		Buffer* b = nullptr;
		if (base != 0 && bytes != 0) b = cache.GetBufferIfLive(cache.RegisteredBuffer(base, bytes));
		if (b == nullptr && base != 0 && bytes != 0 && (bf & PielSombras::kObtener) != 0) {
			// (12-10za) murio su VkBuffer y nadie lo ha vuelto a crear: lo que haria el draw del juego (ObtainBuffer sube de
			// la RAM, que la cache dejo al dia al retirarlo); luego el registrado que lo cubre, como siempre.
			(void)cache.ObtainBuffer(base, bytes, false, false);
			b = cache.GetBufferIfLive(cache.RegisteredBuffer(base, bytes));
			if (b != nullptr) PielSombras::g_obtenidas.fetch_add(1, std::memory_order_relaxed);
		}
		if (b == nullptr || base < b->CpuAddress() || base - b->CpuAddress() + bytes > b->Size() || cache.IsRegionCpuModified(base, bytes) ||
		    ((bf & PielSombras::kSoloGpu) != 0 && !cache.IsRegionGpuModified(base, bytes))) {
			if (ri->second.desde + kReintento <= fot) {
				g.no_resueltas.fetch_add(1, std::memory_order_relaxed);
				ri = reint.erase(ri);
			} else {
				++ri;
			}
			continue;
		}
		ri = reint.erase(ri);
		PielSombras::Alta(base, fot, static_cast<VkBuffer>(b->Handle()), base - b->CpuAddress(), bytes, 12u);
		g.resueltas.fetch_add(1, std::memory_order_relaxed);
	}
}
// Tiempo de una fase (solo en los dispatches muestreados).
struct Cronofase {
	bool                                  on;
	std::chrono::steady_clock::time_point t;
	uint64_t                              ns[FCount] {}; // (12-09h) solo se suma a g_s si el dispatch fue nativo
	void Suma() {
		for (int f = 0; f < FCount; ++f) g_s.fase_ns[f] += ns[f];
		++g_s.fase_k;
	}
	explicit Cronofase(bool o): on(o) {
		if (on) t = std::chrono::steady_clock::now();
	}
	void Fin(Fase f) {
		if (!on) return;
		const auto ahora = std::chrono::steady_clock::now();
		ns[f] += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(ahora - t).count());
		t = ahora;
	}
};
} // namespace PielPuraNat

// Hilo de render (Role 0, sin especulacion), con el candado de render tomado. true: despachado en nativo (el dispatch
// del juego no se hace). En verificacion devuelve false y deja `pend` para copiar las dos salidas tras el del juego.
static bool PielPuraDispatchImpl(RenderContext& context, CommandBuffer& buffer, const HW::Shader& sh, uint32_t gx, uint32_t gy,
                                 uint32_t gz, bool morph, PielPuraNat::Pendiente& pend) {
	namespace P = PielPuraNat;
	auto& s     = P::g_s;
	auto& g     = context.GetGraphics();
	++s.total;
	const auto no = [&](P::Motivo m) {
		++s.n[m];
		return false;
	};
	if (!P::Init(g)) return no(P::MInit);
	P::g_ctx.store(&context, std::memory_order_release); // (12-10zb)
	P::ResolverPedidas(context); // (12-10b)
	const bool  gd   = P::PielGd(); // (12-12 piel-gd)
	const bool  mide = (++s.fase_cont & 15u) == 0; // (fases: 1 de cada 16)
	P::Cronofase crono(mide);
	const bool verif = P::Modo() == 3;
	if (verif) P::Sondear(context.GetCommandScheduler(), g); // (12-09h: fuera de la verificacion no hay ranuras que sondear)
	if (s.total % 600 == 0) P::Informe();
	crono.Fin(P::FSondear);
	const auto& cs = sh.GetCs();
	// Tabla ud: el puntero en los 2 primeros user SGPR (0x1d0cfd0(.., &tabla, 2)).
	if (cs.cs_regs.user_sgpr < 2) return no(P::MUd);
	const uint64_t ud = (cs.cs_user_sgpr.value[0] | (uint64_t {cs.cs_user_sgpr.value[1]} << 32u)) & 0xFFFFFFFFFFFFull;
	uint64_t       t[3] {};
	if (ud == 0 || !P::LeeGd(gd, t, ud, sizeof(t)))
		return no(P::MUd);
	for (auto& x: t) x &= 0xFFFFFFFFFFFFull;
	// (12-09g) Tres lecturas de bloque en vez de 9-12 sueltas (cada NativeGuardedRead toma su boleto de raiz11):
	// const t[2] +0x00..+0x7f (nverts b0 b1 b8 b9 b5 b6), *(ud+0) +0x10..+0x8f (b3 b4), *(ud+8) +0x00..+0x2f (nmorph b7 b2).
	alignas(16) uint8_t c2[0x80], c0[0x80], c1[0x30];
	if (t[0] == 0 || t[1] == 0 || t[2] == 0 ||
	    !P::LeeGd(gd, c2, t[2], sizeof(c2)) || !P::LeeGd(gd, c0, t[0] + 0x10, sizeof(c0)) || !P::LeeGd(gd, c1, t[1], sizeof(c1)))
		return no(P::MUd);
	uint32_t nverts = 0;
	std::memcpy(&nverts, c2, 4);
	if (gy != 1 || gz != 1 || gx != (nverts + 63u) / 64u || nverts == 0) return no(P::MGrupos);
	// Los 7 V# en el orden de gpu_piel_pura.comp (b0..b6).
	// (ISA cs_4c68b8a405db2693 pc 0x30: S_LOAD_DWORDX8 s4, const+0x10 -> V# de indices en +0x10 y de pesos en +0x20,
	// los dos BUFFER_LOAD_FORMAT_XYZW de pc 0x3c/0x44. Antes se leia +0x30: otro V#, rechazado siempre por formato.)
	// Variante de 10 V# (cs_abf2e4efdcec565c, ISA en E:\dsdump): b7 = V# *(ud+8)+0x10 (lista de formas, pc 0x80/0x160),
	// b8 = V# const+0x30 (mascaras, pc 0x88/0x178), b9 = V# const+0x40 (deltas, pc 0x1d0); nmorph = dword *(ud+8)+4 (pc 0x78).
	const int nb     = morph ? 10 : 7;
	uint32_t  nmorph = 0;
	if (morph && s.pipe[1] == nullptr) return no(P::MPush);
	ShaderBufferResource v[10];
	const uint8_t* const at[10] = {c2 + 0x10, c2 + 0x20, c1 + 0x20, c0 + 0x00, c0 + 0x70,
	                               c2 + 0x50, c2 + 0x70, c1 + 0x10, c2 + 0x30, c2 + 0x40};
	for (int i = 0; i < nb; ++i) std::memcpy(v[i].fields, at[i], 16);
	if (morph) {
		std::memcpy(&nmorph, c1 + 4, 4);
		if (nmorph > 4096u) return no(P::MUd);
	}
	// (12-09g, alineacion) Variante de 10 V#: b7 solo se lee si nmorph > 0; b8 (mascaras) y b9 (deltas) solo si hay una
	// mascara con bits: con b8 de stride 0 y < 8 bytes (el V# vacio del juego: "st 0 nr 4 oob 3", log 20261209-113849-693,
	// los 41.061 "alineacion" eran todos de b9) idx8 da d.y = 0 siempre y b9 NUNCA se lee (pc 0x88/0x178 de la ISA:
	// mascara 0 -> salta los deltas). Esos V# no se atan (bufer de alarma, num_records 0) ni rechazan por alineacion.
	bool lee[10] = {true, true, true, true, true, true, true, true, true, true};
	if (morph) {
		const bool sin_mascaras = nmorph == 0 || (v[8].Stride() == 0 ? v[8].NumRecords() < 8u : v[8].NumRecords() == 0u);
		lee[7] = nmorph != 0;
		lee[8] = nmorph != 0 && !sin_mascaras;
		lee[9] = lee[8];
	}
	crono.Fin(P::FLeer);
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
	{ // (12-10) si este dispatch acaba en el emulador, su salida se publica tras el (Pendiente::AltaEmu)
		const uint64_t sz5 = uint64_t {v[5].NumRecords()} * v[5].Stride(), esc = uint64_t {nverts} * v[5].Stride();
		if (v[5].Base48() != 0 && sz5 != 0) {
			pend.ctx = &context, pend.alta_base = v[5].Base48(), pend.alta_size = sz5, pend.alta_escritos = esc < sz5 ? esc : sz5;
			pend.alta_fot = context.FrameNumber() + 1u, pend.alta_tan = v[6].Base48(), pend.alta_stride = v[5].Stride();
			pend.alta_nverts = nverts;
		}
	}
	for (int i = 0; i < nb; ++i)
		if (v[i].SwizzleEnabled() || v[i].AddTid()) return rech(i);
	// (12-09b) Alineacion: solo lo que se ESCRIBE (b5/b6, palabras enteras) y lo que se lee por dwords crudos con
	// desplazamiento libre (b7-b9) necesita 4. Las cargas con formato (b0,b1,b3,b4) y los huesos (b2, antes exigia 16:
	// casi todos los 31287 "alineacion" del log 20261209-110856-191) se leen con rd32, que acepta cualquier byte.
	// (12-09h) b7/b9 ya no: la ISA los lee con S_BUFFER_LOAD / BUFFER_LOAD_DWORDX2 offen (bytes, sin stride) y el CS
	// los lee con raw7/raw9 desplazando dos dwords cuando la base no va a 4 (log 20261209-124112-177: 205.431 por b9).
	for (int i: {5, 6, 8})
		if (i < nb && lee[i] && (v[i].Base48() | v[i].Stride()) % 4 != 0) {
			++s.alinea_b[i];
			return no(P::MAlinea);
		}
	// (12-09b) Clave de formatos -> ranura de alarma / lista negra.
	uint64_t key = morph ? 0x9e3779b97f4a7c15ull : 0x2545f4914f6cdd1dull;
	for (int i = 0; i < 7; ++i) {
		key = (key ^ (i == 2 ? 0u : v[i].fields[3])) * 0x100000001b3ull;
		key = (key ^ v[i].Stride()) * 0x100000001b3ull;
	}
	uint32_t slot = 0;
	if (const auto it = s.slots.find(key); it != s.slots.end()) {
		slot = it->second;
	} else {
		if (s.nslots >= P::kSlots) return no(P::MSlots);
		slot = s.nslots++;
		s.slots.emplace(key, slot);
	}
	if (s.negro[slot] != 0) return no(P::MNegro);
	if (s.alarma_map[slot] != 0) {
		s.negro[slot] = 1, ++s.negros, ++s.alarmas;
		std::printf("[piel-pura-nat] clave %u a la LISTA NEGRA (posicion NaN/Inf en el nativo; no se escribio): al emulador el "
		            "resto de la sesion | b0 fmt %u st %u, b1 fmt %u st %u, b2 st %u nr %u, b3 fmt %u, b4 fmt %u, b5 fmt %u, b6 fmt %u\n",
		            slot, v[0].RawFormat(), v[0].Stride(), v[1].RawFormat(), v[1].Stride(), v[2].Stride(), v[2].NumRecords(),
		            v[3].RawFormat(), v[4].RawFormat(), fpos, ftan);
		return no(P::MNegro);
	}

	// (12-09i, NEGRO al entrar un personaje) Submalla nueva: sus primeros fotogramas van al emulador, que establece y
	// marca el rango de salida en la cache (registro, subida, escrito por la GPU); despues, nativo.
	if (!P::Caliente(v[5].Base48(), v[6].Base48(), context.FrameNumber())) return no(P::MCalienta);

	// Buferes del emulador (BufferCache: misma VkBuffer, sin copia), como NativeStorageBuffer.
	const uint64_t align = g.StorageMinAlignment();
	static const uint64_t max_rango = g.GetPhysicalDeviceProperties().limits.maxStorageBufferRange;
	vk::DescriptorBufferInfo info[11] {};
	uint32_t                 pc[10 * 4 + 4] {};
	const uint32_t           pc_bytes = static_cast<uint32_t>(nb * 16 + 16);
	auto&                    cache = context.GetBufferCache();
	// Verificacion por MUESTREO: 1 de cada 64 dispatches (si hay ranura libre) va a buferes propios y se compara con
	// el del juego; todos los demas van en NATIVO a los buferes reales (cuentan como NATIVOS).
	P::Estado::Ranura* r = nullptr;
	if (verif && (++s.cada & 63u) == 0)
		for (auto& x: s.r)
			if (!x.busy) r = &x;
	const bool muestra = r != nullptr;
	buffer.EndRendering(); // (como el camino normal antes de PrepareBindings: las subidas no van dentro de un pase)
	std::array<P7::ChainAccess, 16> acc {};
	size_t                          nacc = 0;
	VkBuffer     alta_buf   = VK_NULL_HANDLE; // (piel-sombras: el destino REAL de la posicion, para las sombras)
	VkDeviceSize alta_off   = 0;
	uint64_t     alta_bytes = 0;
	for (int i = 0; i < nb; ++i) {
		if (!lee[i]) { // (no lo lee la ISA en este dispatch: nada atado de la cache, num_records 0)
			++s.sin_leer;
			info[i] = {vk::Buffer(s.alarma), 0, P::kSlots * 4u};
			pc[i * 4 + 0] = pc[i * 4 + 1] = pc[i * 4 + 2] = 0;
			pc[i * 4 + 3] = v[i].RawFormat() | (v[i].DstSelXYZW() << 8u);
			continue;
		}
		const uint64_t size  = v[i].Stride() != 0 ? uint64_t {v[i].NumRecords()} * v[i].Stride() : v[i].NumRecords();
		const uint64_t base  = v[i].Base48();
		// (12-09i, NEGRO) Solo b5/b6 se ESCRIBEN. Antes i >= 5 marcaba tambien b7-b9 (formas, mascaras y deltas de la
		// variante de 10 V#: ENTRADAS) como escritos por la GPU: la cache dejaba de subir lo que la CPU del juego escribe
		// ahi (personaje nuevo en escena) y el CS leia datos viejos o ceros. La verificacion no lo veia (muestra: sin escritura).
		const bool     write = (i == 5 || i == 6) && !muestra;
		if (base == 0 || size == 0) return no(P::MBufer);
		auto [b, off] = P::Obtener(cache, base, size, write, gd);
		if (b == nullptr) return no(P::MBufer);
		if (nacc < acc.size()) acc[nacc++] = {.begin = base, .end = base + size, .read = !write, .write = write, .atomic = false};
		if (write) {
			crono.Fin(P::FObtain);
			context.GetTextureCache().InvalidateMemoryFromGPU(base, size, "storage-buffer"); // (como NativeStorageBuffer)
			crono.Fin(P::FInval);
		}
		const uint64_t aligned = off - off % align;
		const uint64_t adj     = off - aligned;
		const uint64_t range   = std::min<uint64_t>(b->Size() - aligned, (adj + size + 15u) & ~uint64_t {3u});
		if (range > max_rango) return no(P::MBufer);
		if ((i == 5 || i == 6 || i == 8) && adj % 4 != 0) {
			++s.alinea_b[i];
			return no(P::MAlinea);
		}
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
	pc[nb * 4 + 3] = slot;
	info[nb]       = {vk::Buffer(s.alarma), 0, P::kSlots * 4u};
	crono.Fin(P::FObtain);

	// Verificacion: las salidas a buferes propios (mismo desplazamiento), el juego despacha igual despues.
	if (muestra) {
		const uint64_t b5 = pc[20] + uint64_t {nverts} * v[5].Stride(), b6 = pc[24] + uint64_t {nverts} * v[6].Stride();
		if (b5 > P::Estado::kTam || b6 > P::Estado::kTam) { // (no cabe: al emulador, sin escritura nativa)
			++s.n[P::MVerifSaltado];
			return false;
		}
		for (int k = 0; k < 2; ++k)
			pend.base[k] = v[5 + k].Base48(), pend.size[k] = uint64_t {v[5 + k].NumRecords()} * v[5 + k].Stride();
		r->stride[0] = v[5].Stride(), r->stride[1] = v[6].Stride();
		r->fmt[0] = fpos, r->fmt[1] = ftan;
		r->nverts = nverts;
		r->slot = slot, r->nb = static_cast<uint32_t>(nb);
		for (int i = 0; i < nb; ++i) std::memcpy(r->vs[i], v[i].fields, 16);
		{ // (indices y pesos crudos de los vertices que se comparan, de la RAM del juego)
			const uint32_t paso = nverts > 64 ? nverts / 64 : 1;
			for (uint32_t k = 0; k < P::kMuestras; ++k) {
				const uint64_t vi = uint64_t {k} * paso;
				r->crudo_ok[k]    = false;
				if (vi >= nverts) continue;
				r->crudo_ok[k] = Libs::LibKernel::Memory::NativeGuardedRead(
				                     r->crudo[k], reinterpret_cast<const void*>(v[0].Base48() + vi * v[0].Stride()), 16) &&
				                 Libs::LibKernel::Memory::NativeGuardedRead(
				                     r->crudo[k] + 16, reinterpret_cast<const void*>(v[1].Base48() + vi * v[1].Stride()), 16);
			}
		}
		// (Las lecturas de la comparacion empiezan en el elemento 0: rb[..] guarda desde `adj`.)
		r->off[0] = pc[20], r->off[1] = pc[24];
		r->bytes[0] = b5 - pc[20], r->bytes[1] = b6 - pc[24];
		info[5] = {vk::Buffer(r->scratch), 0, P::Estado::kTam};
		info[6] = {vk::Buffer(r->scratch), P::Estado::kTam, P::Estado::kTam};
		pend.ctx = &context;
		pend.buf = &buffer;
		pend.r   = r;
	}

	// (12-09b, coste) Barreras como el camino del emulador para estos CS: dentro de una cadena de computes (otro
	// dispatch justo antes, DemonsSouls::ComputeChains) no hay barrera entre uno y otro, la de acceso se deja pendiente
	// (ContinueComputeChain) y la pone el siguiente que no sea de la cadena. Antes: 3 barreras por dispatch (una de ellas
	// AllCommands->compute de lectura y escritura), ~1300/fotograma: la GPU no solapaba nada (fotograma 9.5 -> 12-19 ms).
	const bool chains   = DemonsSouls::ComputeChains(morph ? P::kHash2 : P::kHash) && !muestra;
	const bool continua = chains && buffer.ComputeChainPending();
	auto       cmd      = continua ? buffer.ChainHandle() : buffer.Handle();
	if (!continua) ShaderWriteHazardBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	if (chains && P7::Tracking()) { // (12-09i) como el emulador: el nativo entra en el seguimiento de la cadena
		const auto haz = P7::ChainStep(&buffer, continua, 0, acc.data(), nacc, false);
		if (haz != 0 && P7::ChainPrecise()) {
			VulkanMemoryBarrier hb {};
			hb.srcAccessMask = vk::AccessFlagBits::eShaderWrite;
			hb.dstAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite;
			cmd.pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader, vk::PipelineStageFlagBits::eComputeShader,
			                    vk::DependencyFlags {}, 1, &hb, 0, nullptr, 0, nullptr);
			P7::Add(P7::ChainBarriers);
		}
	}
	std::array<vk::WriteDescriptorSet, 11> w {};
	for (uint32_t i = 0; i <= static_cast<uint32_t>(nb); ++i) {
		w[i].dstBinding      = i;
		w[i].descriptorCount = 1;
		w[i].descriptorType  = vk::DescriptorType::eStorageBuffer;
		w[i].pBufferInfo     = &info[i];
	}
	const int k = morph ? 1 : 0;
	cmd.bindPipeline(vk::PipelineBindPoint::eCompute, s.pipe[k]);
	cmd.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, s.layout[k], 0, static_cast<uint32_t>(nb) + 1u, w.data());
	cmd.pushConstants(s.layout[k], vk::ShaderStageFlagBits::eCompute, 0, pc_bytes, pc);
	cmd.dispatch(gx, 1, 1);
	// Despues: igual que el camino normal tras un dispatch (los draws del mismo envio leen la salida).
	if (chains)
		buffer.ContinueComputeChain();
	else
		ShaderAccessBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	crono.Fin(P::FGrabar);
	if (muestra) return false;
	pend.alta_base = 0; // (nativo: publica abajo con su propio destino)
	++s.n[P::MNativo];
	s.verts += nverts;
	if (morph) ++s.nat_morph, s.verts_morph += nverts;
	// (API para las sombras, native/piel-pura-hecho.h: esta submalla, por la base de su salida de posicion, quedo hecha
	// en nativo en este fotograma.)
	P::MarcaHecho(v[5].Base48(), v[6].Base48(), context.FrameNumber() + 1u, nverts); // (+1: 0 = nunca)
	// (12-09f, local/piel-sombras.h) el VkBuffer de la cache que este compute acaba de escribir (posicion): las sombras lo
	// leen como vertex buffer en el ancla de la cascada (despues en la DCB), sin copia.
	// (12-09n) el RANGO que el dispatch ESCRIBE de verdad (nverts registros), no el del V#: con la busqueda por rango
	// (12-09l) una sombra con base dentro de la salida pasaba el control de bytes aunque sus vertices quedaran por encima
	// de nverts (la comprobacion de nverts de sombras-puras va por la base exacta y no la veia): pose de otro fotograma.
	const uint64_t escritos = uint64_t {nverts} * v[5].Stride();
	PielSombras::Alta(v[5].Base48(), context.FrameNumber() + 1u, alta_buf, alta_off, escritos < alta_bytes ? escritos : alta_bytes, v[5].Stride());
	crono.Fin(P::FAlta);
	if (mide) {
		if (gd) {
			for (int f = 0; f < P::FCount; ++f) P::g_gd.fase_ns[f] += crono.ns[f];
			++P::g_gd.fase_k;
		} else {
			crono.Suma();
		}
	}
	if (gd) ++P::g_gd.k; // (12-09h) antes sumaba tambien las fases de los que acababan en el emulador (lista negra)
	return true;
}

// (12-09b) Medida del coste en el hilo de render (us por dispatch nativo; el del emulador lo mide renderCompute.cpp).
bool PielPuraDispatch(RenderContext& context, CommandBuffer& buffer, const HW::Shader& sh, uint32_t gx, uint32_t gy,
                      uint32_t gz, bool morph, PielPuraNat::Pendiente& pend) {
	{ // (12-11) KYTY_NATIVO_LIMPIO_AB=1: en las ventanas de [convar-ab] sin KYTY_NATIVO_ON=1, el emulador tal cual
		static const bool ab = [] { const char* v = std::getenv("KYTY_NATIVO_LIMPIO_AB"); return v != nullptr && v[0] == '1'; }();
		if (ab && AbInterruptores::g_ready.load(std::memory_order_acquire)) {
			static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_NATIVO_ON");
			if (slot->load(std::memory_order_relaxed) == 0) return false;
		}
	}
	const auto t0 = std::chrono::steady_clock::now();
	const bool r  = PielPuraDispatchImpl(context, buffer, sh, gx, gy, gz, morph, pend);
	if (r && PielPuraNat::PielGd()) {
		PielPuraNat::g_gd.ns += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
	} else if (r) {
		PielPuraNat::g_s.ns_nat += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
		++PielPuraNat::g_s.k_nat;
	}
	return r;
}
namespace PielPuraNat {
// Dispatch de estos CS que acaba yendo por el emulador: su coste hasta el final de DispatchDirect.
struct TiempoEmu {
	bool                                  on = false;
	std::chrono::steady_clock::time_point t0 {};
	~TiempoEmu() {
		if (!on) return;
		g_s.ns_emu += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
		++g_s.k_emu;
	}
};
} // namespace PielPuraNat
