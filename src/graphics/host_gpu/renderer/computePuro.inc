// (compute-puro, 12-09) El COMPUTE general del juego fuera de los pases capturados, a nativo por CS. Primero el que mas
// dispatches emite: cs_fe938d3a2d22b5c2 (0x269ec7300; ~344 dispatches/fotograma de 1 grupo, censo [render-nativo]
// "fuera cs" del log 20261209-060417-412), que prepara los argumentos de un dispatch indirecto por objeto.
//
// GHIDRA (01.007.000): FUN_00a92f36 (bucle por subobjeto, paso 0x170, entre FUN_009152f0 y FUN_009150f0(..,1)): por cada
// uno, const de 0x50 B (0x909890): [0] = *(item->malla+4), [1] = *(lod+0x48)+4, [2] = rango (fin - inicio), [3] = cuenta
// de instancias (0 en la variante sin lod: entonces s6 = 1), [4] = 0, +0x20 V# B (contadores, comun al bucle), +0x30 V# A
// (comun), +0x40 V# O = item+0x120 (salida PROPIA de cada subobjeto); tabla ud de 8 B (0x7f9cf0) con el puntero a la
// const, a los 2 primeros user SGPR (0x1d0cfd0); FUN_01d0a900(cb, 1, 1, 1): un grupo. Las entradas A/B son las mismas en
// todo el bucle y de solo lectura; cada dispatch escribe 5 dwords solo en su O: no dependen entre si, se pueden juntar.
// ISA: ver gpu_compute_puro_args.comp (replica exacta, un hilo por dispatch del juego).
//
// Como va: el DISPATCH_DIRECT del juego (pm4Handlers.cpp, ComputePuroRun) mira los paquetes que siguen: mientras sean
// SET_SH_REG solo de COMPUTE_USER_DATA (los aplica el manejador normal) y DISPATCH_DIRECT 1x1x1 del mismo CS, apunta cada
// dispatch aqui (ComputePuroAnadir: V# leidos de la const del juego, decodificados con ShaderBufferResource, buferes del
// BufferCache por direccion, sin copia) y al primer paquete distinto lanza UN dispatch propio con todos
// (ComputePuroLanzar), en ese punto del envio, con las mismas barreras que el camino normal tras un dispatch.
// Lo que no encaja (formato, alineacion, fuera de rango, solape, otro VkBuffer de salida) va al emulador, por motivo.
//
// KYTY_COMPUTE_PURO=1 lo enciende (apagado por defecto). KYTY_COMPUTE_PURO_VERIFICAR=1 (desarrollo): 1 de cada 64
// dispatches lo hace el EMULADOR y el nativo escribe la misma cuenta en un bufer propio; se comparan los 5 dwords.
// Linea [compute-puro] cada 5000 dispatches.
#include "gpu_blit_shaders/gpu_compute_puro_args_spv.h"
#include "local/compute-puro-ab.h"

namespace ComputePuroNat {

constexpr uint64_t kHashArgs = 0xfe938d3a2d22b5c2ull; // (cs_fe938d3a2d22b5c2, 0x269ec7300 en 01.007.000)
constexpr uint32_t kMaxLote  = 1024;                  // (registros de 32 B: 32 KiB, por debajo de vkCmdUpdateBuffer)
constexpr uint32_t kVerifRanuras = 4;

// (12-11) Tope de dispatches por lote (KYTY_COMPUTE_PURO_LOTE, 16..1024; 256 por defecto): un lote largo concentra en un
// solo punto del envio la subida de registros (32 B por dispatch, vkCmdUpdateBuffer) y su dispatch propio; partido en
// trozos de 256 se siguen ahorrando ~255 de cada 256 dispatches de Vulkan.
inline uint32_t MaxLote() {
	static const uint32_t m = [] {
		const char* v = std::getenv("KYTY_COMPUTE_PURO_LOTE");
		const long  n = v != nullptr ? std::strtol(v, nullptr, 10) : 256;
		return static_cast<uint32_t>(n < 16 ? 16 : (n > 1024 ? 1024 : n));
	}();
	return m;
}

// (12-11, log 20261211-025834-781: ni una linea [compute-puro] periodica en 3562 fotogramas B) Por que un dispatch 1x1x1
// candidato NO entra en el lote: el motivo de la puerta, contado y escrito con cada linea A/B.
enum Puerta { GSaltar, GPasada, GEspec, GModo, GVentanaA, GRol, GCaptura, GDireccion, GHash, GSgpr, GEntra, GCount };
const char* const kPuerta[GCount] = {"saltar (tras rechazo)", "pasada de estado/trozos/parada", "especulacion",
                                     "modo apagado", "ventana A (emulador)", "rol de especulacion", "captura",
                                     "direccion de shader", "otro CS", "user_sgpr < 2", "ENTRA"};

enum Motivo { MNativo, MUd, MFormato, MAlinea, MRango, MBufer, MSolape, MOtroBufer, MInit, MCount };
const char* const kMotivo[MCount] = {"nativo", "tabla ud ilegible", "formato", "alineacion", "fuera de rango",
                                     "sin VkBuffer", "solape con entradas", "otro bufer (corta el lote)", "init"};

struct Reg {
	uint32_t p[4];
	uint64_t o_off;   // bytes dentro del VkBuffer de salida
	uint32_t o_st;    // bytes
	uint32_t o_nr;
	uint64_t o_guest; // (solape)
};

struct Estado {
	bool                    init = false, roto = false;
	vk::DescriptorSetLayout set {};
	vk::PipelineLayout      layout {};
	vk::Pipeline            pipe {};
	VkBuffer                regs = VK_NULL_HANDLE;
	VmaAllocation           regs_mem = nullptr;
	// Lote pendiente
	uint32_t                n = 0;
	Reg                     r[kMaxLote] {};
	uint64_t                v_b[2] {}, v_a[2] {}; // (V# A y B del lote: los 16 B, tal cual)
	vk::Buffer              b_buf {}, a_buf {}, o_buf {};
	uint64_t                b_off = 0, a_off = 0, b_bytes = 0, a_bytes = 0;
	uint64_t                b_guest = 0, a_guest = 0;
	uint64_t                o_min = 0, o_max = 0, ultimo_fin = 0;
	bool                    monotono = true;
	// Cuentas
	uint64_t                total = 0, n_m[MCount] {}, lotes = 0, lotes_partidos = 0, max_lote = 0;
	uint64_t                cortes[256] {}; // (opcode del paquete que corto el lote)
	uint64_t                sh_iguales = 0; // (SetShader con el mismo CS entre dispatches: absorbido, el lote sigue)
	uint64_t                puerta[GCount] {}; // (12-11: ver Puerta)
	// (12-11) Coste en el hilo de render de Anadir + Lanzar: total, por fotograma (max) y por ventana de la linea.
	uint64_t                ns_total = 0, ns_fot = 0, ns_fot_max = 0, fot_id = 0, fot_con = 0, ns_lanzar_max = 0;
	uint64_t                w_lotes = 0, w_nat = 0, w_max = 0, w_comp = 0, w_dist = 0, w_cortes = 0, w_sh = 0;
	// Verificacion
	struct Ranura {
		VkBuffer      rb = VK_NULL_HANDLE; // (host: [0..4] nativo, [8..12] emulador)
		VmaAllocation rb_mem = nullptr;
		uint32_t*     map = nullptr;
		uint64_t      tick = 0;
		bool          busy = false;
	};
	VkBuffer      scratch = VK_NULL_HANDLE;
	VmaAllocation scratch_mem = nullptr;
	Ranura        v[kVerifRanuras];
	uint32_t      cada = 0;
	uint64_t      comparadas = 0, distintas = 0;
	uint32_t      dist_ej[10] {};
	// Verificacion pendiente: el emulador despacha este, despues se copia su salida
	Ranura*       pend = nullptr;
	vk::Buffer    pend_buf {};
	uint64_t      pend_off = 0;
	uint32_t      pend_st = 0;
};
Estado g_s;

void Informe();
// (12-11, log 20261211-031633-892: ni una linea "[compute-puro] ventana" con A/B) ComputePuroAb::g_informe se ponia en el
// inicializador de una variable inline (g_informe_puesto) que nadie usa: MSVC no lo emite (variable inline sin uso ODR,
// su inicializacion dinamica descartada con el COMDAT), g_informe quedaba nulo y la linea no salia nunca. Ahora se pone
// aqui, en la primera llamada a Modo() (la que escribe la cabecera, que si sale).
int Modo() {
	static const int m = [] {
		ComputePuroAb::g_informe = &Informe;
		const char* v = std::getenv("KYTY_COMPUTE_PURO");
		const char* f = std::getenv("KYTY_COMPUTE_PURO_VERIFICAR");
		const bool  on = (v != nullptr && v[0] == '1') || ComputePuroAb::On(); // (A/B: B nativo, A emulador)
		const int   r = on ? ((f != nullptr && f[0] == '1') ? 2 : 1) : 0;
		if (r != 0) {
			std::printf("[compute-puro] %s: CS cs_%016llx (argumentos indirectos, 1 grupo por objeto) en nativo, los "
			            "dispatches seguidos en uno solo; linea [compute-puro] cada 5000 dispatches\n",
			            r == 2 ? "VERIFICACION (1 de cada 64 lo hace el emulador y se compara con el nativo)" : "ENCENDIDO",
			            static_cast<unsigned long long>(kHashArgs));
			std::fflush(stdout);
		}
		return r;
	}();
	return m;
}

bool Formato32(uint32_t f) { return f == 20 || f == 21 || f == 22; } // (32_UINT, 32_SINT, 32_FLOAT: el store X escribe los 32 bits)

bool Init(GraphicContext& g) {
	auto& s = g_s;
	if (s.init) return !s.roto;
	s.init = true;
	s.roto = true;
	std::array<vk::DescriptorSetLayoutBinding, 4> b {};
	for (uint32_t i = 0; i < 4; ++i) b[i] = {i, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
	vk::DescriptorSetLayoutCreateInfo set {};
	set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set.bindingCount = 4;
	set.pBindings    = b.data();
	if (g.device.createDescriptorSetLayout(&set, nullptr, &s.set) != vk::Result::eSuccess) return false;
	const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eCompute, 0, 6 * 4};
	vk::PipelineLayoutCreateInfo layout {};
	layout.setLayoutCount         = 1;
	layout.pSetLayouts            = &s.set;
	layout.pushConstantRangeCount = 1;
	layout.pPushConstantRanges    = &push;
	if (g.device.createPipelineLayout(&layout, nullptr, &s.layout) != vk::Result::eSuccess) return false;
	vk::ShaderModuleCreateInfo mc {};
	mc.codeSize        = sizeof(GPU_COMPUTE_PURO_ARGS_SPV);
	mc.pCode           = GPU_COMPUTE_PURO_ARGS_SPV;
	vk::ShaderModule m = nullptr;
	if (g.device.createShaderModule(&mc, nullptr, &m) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo pc {};
	pc.stage.stage  = vk::ShaderStageFlagBits::eCompute;
	pc.stage.module = m;
	pc.stage.pName  = "main";
	pc.layout       = s.layout;
	const vk::Result made = g.device.createComputePipelines(nullptr, 1, &pc, nullptr, &s.pipe);
	g.device.destroyShaderModule(m, nullptr);
	if (made != vk::Result::eSuccess) return false;
	{
		VkBufferCreateInfo c {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		c.size        = uint64_t {kMaxLote} * 32u;
		c.usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		c.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		VmaAllocationCreateInfo a {};
		a.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		if (vmaCreateBuffer(g.allocator, &c, &a, &s.regs, &s.regs_mem, nullptr) != VK_SUCCESS) return false;
	}
	if (Modo() == 2) {
		VkBufferCreateInfo c {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		c.size        = 4096;
		c.usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
		c.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		VmaAllocationCreateInfo a {};
		a.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		if (vmaCreateBuffer(g.allocator, &c, &a, &s.scratch, &s.scratch_mem, nullptr) != VK_SUCCESS) return false;
		for (auto& r: s.v) {
			c.size  = 64;
			c.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
			a.usage = VMA_MEMORY_USAGE_AUTO;
			a.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
			VmaAllocationInfo info {};
			if (vmaCreateBuffer(g.allocator, &c, &a, &r.rb, &r.rb_mem, &info) != VK_SUCCESS || info.pMappedData == nullptr)
				return false;
			r.map = static_cast<uint32_t*>(info.pMappedData);
		}
	}
	s.roto = false;
	return true;
}

void Sondear(CommandScheduler& scheduler, GraphicContext& g) {
	auto& s = g_s;
	for (auto& r: s.v) {
		if (!r.busy || !scheduler.IsFree(r.tick)) continue;
		r.busy = false;
		vmaInvalidateAllocation(g.allocator, r.rb_mem, 0, VK_WHOLE_SIZE);
		++s.comparadas;
		if (std::memcmp(r.map, r.map + 8, 5 * 4) != 0) {
			if (s.distintas == 0) std::memcpy(s.dist_ej, r.map, 5 * 4), std::memcpy(s.dist_ej + 5, r.map + 8, 5 * 4);
			++s.distintas;
		}
	}
}

void Informe() {
	auto&    s = g_s;
	// (Coste medido del camino de la tabla para este CS: 0.64-0.67 us/dispatch, censo [render-nativo] del 12-09. El
	// lote propio cuesta en el hilo de render lo de Anadir por dispatch mas un dispatch por lote.)
	std::string cortes;
	for (uint32_t i = 0; i < 256; ++i)
		if (s.cortes[i] != 0) cortes += fmt::format(" 0x{:02x}:{}", i, s.cortes[i]);
	std::printf("[compute-puro] cs_%016llx: dispatches %llu: NATIVOS %llu en %llu lotes (max %llu, partidos por solape %llu, "
	            "dispatches de Vulkan ahorrados %llu) | al emulador: tabla ud %llu, formato %llu, alineacion %llu, fuera de "
	            "rango %llu, sin VkBuffer %llu, solape %llu, init %llu | SetShader igual absorbido %llu | lote cortado por paquete (opcode:veces):%s\n",
	            static_cast<unsigned long long>(kHashArgs), static_cast<unsigned long long>(s.total),
	            static_cast<unsigned long long>(s.n_m[MNativo]), static_cast<unsigned long long>(s.lotes),
	            static_cast<unsigned long long>(s.max_lote), static_cast<unsigned long long>(s.lotes_partidos),
	            static_cast<unsigned long long>(s.n_m[MNativo] - std::min(s.n_m[MNativo], s.lotes)),
	            static_cast<unsigned long long>(s.n_m[MUd]), static_cast<unsigned long long>(s.n_m[MFormato]),
	            static_cast<unsigned long long>(s.n_m[MAlinea]), static_cast<unsigned long long>(s.n_m[MRango]),
	            static_cast<unsigned long long>(s.n_m[MBufer]), static_cast<unsigned long long>(s.n_m[MSolape]),
	            static_cast<unsigned long long>(s.n_m[MInit]), static_cast<unsigned long long>(s.sh_iguales), cortes.c_str());
	if (Modo() == 2)
		std::printf("[compute-puro] verificacion: comparadas %llu, DISTINTAS %llu (primera: nativo %u %u %u %u %u / emulador %u %u "
		            "%u %u %u)\n",
		            static_cast<unsigned long long>(s.comparadas), static_cast<unsigned long long>(s.distintas), s.dist_ej[0],
		            s.dist_ej[1], s.dist_ej[2], s.dist_ej[3], s.dist_ej[4], s.dist_ej[5], s.dist_ej[6], s.dist_ej[7],
		            s.dist_ej[8], s.dist_ej[9]);
	// (12-11) Por ventana (desde la linea anterior): lo que cambio, el coste en el hilo de render y la puerta.
	{
		uint64_t c_tot = 0;
		for (uint32_t i = 0; i < 256; ++i) c_tot += s.cortes[i];
		std::string pu;
		for (uint32_t i = 0; i < GCount; ++i)
			if (s.puerta[i] != 0) pu += fmt::format(" {}:{}", kPuerta[i], s.puerta[i]);
		const uint64_t nat = s.n_m[MNativo] - s.w_nat, lot = s.lotes - s.w_lotes;
		std::printf("[compute-puro] ventana: NATIVOS %llu en %llu lotes (max %llu, tope %u), ahorrados %llu, cortes %llu, SetShader "
		            "igual %llu | hilo de render: %.3f ms/fot en %llu fot con lote, peor fotograma %.3f ms, peor Lanzar %.3f ms | "
		            "verificacion: comparadas %llu, DIFERENCIAS %llu | puerta (acumulado):%s\n",
		            static_cast<unsigned long long>(nat), static_cast<unsigned long long>(lot),
		            static_cast<unsigned long long>(s.w_max), MaxLote(),
		            static_cast<unsigned long long>(nat - std::min(nat, lot)), static_cast<unsigned long long>(c_tot - s.w_cortes),
		            static_cast<unsigned long long>(s.sh_iguales - s.w_sh),
		            s.fot_con != 0 ? static_cast<double>(s.ns_total) / 1e6 / static_cast<double>(s.fot_con) : 0.0,
		            static_cast<unsigned long long>(s.fot_con), static_cast<double>(s.ns_fot_max) / 1e6,
		            static_cast<double>(s.ns_lanzar_max) / 1e6, static_cast<unsigned long long>(s.comparadas - s.w_comp),
		            static_cast<unsigned long long>(s.distintas - s.w_dist), pu.c_str());
		s.w_nat = s.n_m[MNativo], s.w_lotes = s.lotes, s.w_max = 0, s.w_comp = s.comparadas, s.w_dist = s.distintas;
		s.w_cortes = c_tot, s.w_sh = s.sh_iguales;
		s.ns_total = 0, s.fot_con = 0, s.ns_fot_max = 0, s.ns_lanzar_max = 0;
	}
	std::fflush(stdout);
}

// (12-11) Coste de Anadir / Lanzar en el hilo de render, por fotograma (ComputePuroAb::g_frame).
inline int g_reloj_prof = 0; // (Anadir llama a Lanzar: solo el de fuera suma)
struct Reloj {
	int64_t t0 = ComputePuroAb::NowNs();
	bool    lanzar;
	explicit Reloj(bool l): lanzar(l) { ++g_reloj_prof; }
	~Reloj() {
		auto&          s = g_s;
		const uint64_t d = static_cast<uint64_t>(ComputePuroAb::NowNs() - t0);
		if (lanzar) s.ns_lanzar_max = std::max(s.ns_lanzar_max, d);
		if (--g_reloj_prof != 0) return;
		if (s.fot_id != ComputePuroAb::g_frame) s.fot_id = ComputePuroAb::g_frame, s.ns_fot = 0, ++s.fot_con;
		s.ns_fot += d, s.ns_total += d;
		s.ns_fot_max = std::max(s.ns_fot_max, s.ns_fot);
	}
};

// Sin A/B la linea sale cada 5000 dispatches; con A/B, con cada linea A/B (30 s).
inline const bool g_informe_puesto = [] {
	ComputePuroAb::g_informe = &Informe;
	return true;
}();

} // namespace ComputePuroNat

// (compute-puro) El opcode del paquete que corto un lote, para la linea del log (pm4Handlers.cpp).
void RenderExecutor::ComputePuroCorte(uint32_t opcode) {
	if (ComputePuroNat::Modo() == 0) return;
	if (opcode == 0x1000u) ++ComputePuroNat::g_s.sh_iguales;
	else ++ComputePuroNat::g_s.cortes[opcode & 0xffu];
}

void RenderExecutor::ComputePuroPuerta(uint32_t g) {
	namespace P = ComputePuroNat;
	if (P::Modo() == 0 || g >= P::GCount) return;
	// (12-11) La primera vez de cada motivo, al momento (con rol, CS y user_sgpr del que no entro): sin esperar a la linea.
	if (P::g_s.puerta[g]++ == 0) {
		std::printf("[compute-puro] puerta, primera vez: %s (rol %u, especulacion %s, captura %s)\n", P::kPuerta[g], Role(),
		            Spec::Current() != nullptr ? "si" : "no", FrameCapture::Active() ? "si" : "no");
		std::fflush(stdout);
	}
}

bool RenderExecutor::ComputePuroEs(uint64_t cs_addr) {
	namespace P = ComputePuroNat;
	const auto no = [this](uint32_t g) {
		ComputePuroPuerta(g);
		return false;
	};
	if (P::Modo() == 0) return false;
	// (El CS primero: los demas dispatches 1x1x1 no cuentan en la puerta.)
	if (cs_addr == 0 || !ShaderAddressValid(cs_addr)) return no(P::GDireccion);
	if (ShaderHashAt(cs_addr) != P::kHashArgs) return no(P::GHash);
	if (!ComputePuroAb::Nativo()) return no(P::GVentanaA);
	if (Role() != 0) return no(P::GRol);
	if (Spec::Current() != nullptr) return no(P::GEspec);
	if (FrameCapture::Active()) return no(P::GCaptura);
	return true;
}

bool RenderExecutor::ComputePuroAnadir(CommandBuffer& buffer, uint64_t ud) {
	namespace P = ComputePuroNat;
	auto& s = P::g_s;
	auto& g = m_context.GetGraphics();
	const RenderLockGuard lock(m_context.GetMutex());
	const P::Reloj        reloj(false);
	++s.total;
	if (!ComputePuroAb::On() && s.total % 5000 == 0) P::Informe();
	const auto no = [&](P::Motivo m) {
		++s.n_m[m];
		return false;
	};
	if (!P::Init(g)) return no(P::MInit);
	P::Sondear(m_context.GetCommandScheduler(), g);
	// Tabla ud -> const del juego (ISA pc 0x04: S_LOAD_DWORDX2 s4, s[0:1]).
	uint64_t c = 0;
	if (ud == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(&c, reinterpret_cast<const void*>(ud & 0xFFFFFFFFFFFFull), 8))
		return no(P::MUd);
	c &= 0xFFFFFFFFFFFFull;
	uint32_t             p[4] {};
	ShaderBufferResource vb, va, vo; // (+0x20 B, +0x30 A, +0x40 O)
	if (c == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(p, reinterpret_cast<const void*>(c), 16) ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(vb.fields, reinterpret_cast<const void*>(c + 0x20), 16) ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(va.fields, reinterpret_cast<const void*>(c + 0x30), 16) ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(vo.fields, reinterpret_cast<const void*>(c + 0x40), 16))
		return no(P::MUd);
	// Salida: store con formato de 32 bits, 5 elementos dentro del V# (sin la semantica de fuera de rango del hardware).
	if (!P::Formato32(vo.RawFormat()) || vo.SwizzleEnabled() || vo.AddTid()) return no(P::MFormato);
	if (vo.Stride() < 4 || vo.Stride() % 4 != 0 || vo.Base48() % 4 != 0) return no(P::MAlinea);
	if (vo.NumRecords() < 5) return no(P::MRango);
	// Entradas: cargas escalares crudas de 4 B (idx * 4); el rango de bytes como lo cuenta el emulador.
	const auto bytes = [](const ShaderBufferResource& v) {
		return v.Stride() != 0 ? uint64_t {v.NumRecords()} * v.Stride() : uint64_t {v.NumRecords()};
	};
	const bool usa_a = p[3] != 0;
	if (vb.Base48() % 4 != 0 || (usa_a && va.Base48() % 4 != 0)) return no(P::MAlinea);
	if (uint64_t {p[0]} * 4u + 4u > bytes(vb) || (usa_a && uint64_t {p[1]} * 4u + 4u > bytes(va))) return no(P::MRango);
	const uint64_t o_bytes = uint64_t {vo.NumRecords()} * vo.Stride();
	const uint64_t o_fin   = vo.Base48() + 4u * vo.Stride() + 4u; // (lo que se escribe: 5 elementos)
	const auto     cruza   = [&](uint64_t base, uint64_t n) { return vo.Base48() < base + n && base < o_fin; };
	// Mismo A y B que el lote pendiente (si no, se lanza el pendiente y empieza otro).
	const bool mismo_b = s.n != 0 && std::memcmp(s.v_b, vb.fields, 16) == 0;
	const bool mismo_a = s.n != 0 && std::memcmp(s.v_a, va.fields, 16) == 0;
	if (s.n != 0 && (!mismo_b || !mismo_a || s.n >= P::MaxLote())) ComputePuroLanzar(buffer);
	buffer.EndRendering(); // (como el camino normal antes de PrepareBindings: las subidas no van dentro de un pase)
	auto&          cache = m_context.GetBufferCache();
	const uint64_t align = g.StorageMinAlignment();
	if (s.n == 0) {
		const uint64_t nb = bytes(vb), na = bytes(va);
		if (vb.Base48() == 0 || nb == 0 || va.Base48() == 0 || na == 0) return no(P::MBufer);
		auto [bb, boff] = cache.ObtainBuffer(vb.Base48(), nb, false, false);
		auto [ab, aoff] = cache.ObtainBuffer(va.Base48(), na, false, false);
		if (bb == nullptr || ab == nullptr) return no(P::MBufer);
		std::memcpy(s.v_b, vb.fields, 16);
		std::memcpy(s.v_a, va.fields, 16);
		s.b_buf = bb->Handle(), s.a_buf = ab->Handle();
		s.b_off = boff, s.a_off = aoff, s.b_bytes = nb, s.a_bytes = na;
		s.b_guest = vb.Base48(), s.a_guest = va.Base48();
	}
	// La salida no pisa las entradas del lote (las leen otros hilos del mismo dispatch propio).
	if (cruza(s.b_guest, s.b_bytes) || cruza(s.a_guest, s.a_bytes)) return no(P::MSolape);
	auto [ob, ooff] = cache.ObtainBuffer(vo.Base48(), o_bytes, true, true);
	if (ob == nullptr) return no(P::MBufer);
	const uint64_t span = s.n == 0 ? 0 : std::max<uint64_t>(s.o_max, ooff + 4u * vo.Stride() + 4u) - std::min(s.o_min, ooff) + align;
	if (s.n != 0 && (ob->Handle() != s.o_buf || span > g.GetPhysicalDeviceProperties().limits.maxStorageBufferRange)) {
		ComputePuroLanzar(buffer); // (otro VkBuffer de salida: el lote sigue con este como primero)
		++s.n_m[P::MOtroBufer];
		--s.total;
		return ComputePuroAnadir(buffer, ud); // (A/B se vuelven a obtener: lote vacio)
	}
	m_context.GetTextureCache().InvalidateMemoryFromGPU(vo.Base48(), o_bytes, "storage-buffer"); // (como NativeStorageBuffer)
	if (ooff % 4 != 0) return no(P::MAlinea);

	// Verificacion: este lo despacha el emulador; el nativo escribe la misma cuenta en el bufer propio y se compara.
	if (P::Modo() == 2 && s.pend == nullptr && vo.Stride() <= 1020u && (++s.cada & 63u) == 0) {
		P::Estado::Ranura* r = nullptr;
		for (auto& x: s.v)
			if (!x.busy) r = &x;
		if (r != nullptr) {
			const P::Reg uno {{p[0], p[1], p[2], p[3]}, 0, vo.Stride(), vo.NumRecords(), vo.Base48()};
			const vk::Buffer o_real = ob->Handle();
			ComputePuroLanzar(buffer); // (lo pendiente antes, en orden)
			// Lote de 1 con la salida en el bufer propio.
			s.r[0] = uno, s.n = 1, s.o_buf = vk::Buffer(s.scratch), s.o_min = 0, s.o_max = 4u * vo.Stride() + 4u;
			s.monotono = true;
			// (A/B se re-obtienen en el lote vacio: se fijaron arriba si s.n era 0; si no, siguen siendo los del lote.)
			ComputePuroLanzar(buffer, false); // (no cuenta como nativo: el emulador despacha este)
			s.pend     = r;
			s.pend_buf = o_real, s.pend_off = ooff, s.pend_st = vo.Stride();
			return false; // (el emulador despacha; ComputePuroTras copia despues su salida y la nativa)
		}
	}

	P::Reg& rg = s.r[s.n];
	std::memcpy(rg.p, p, 16);
	rg.o_off = ooff, rg.o_st = vo.Stride(), rg.o_nr = vo.NumRecords(), rg.o_guest = vo.Base48();
	if (s.n == 0) {
		s.o_buf = ob->Handle(), s.o_min = ooff, s.o_max = ooff + 4u * vo.Stride() + 4u, s.monotono = true;
	} else {
		if (ooff < s.ultimo_fin) s.monotono = false;
		s.o_min = std::min(s.o_min, ooff), s.o_max = std::max<uint64_t>(s.o_max, ooff + 4u * vo.Stride() + 4u);
	}
	s.ultimo_fin = ooff + 4u * vo.Stride() + 4u;
	++s.n;
	return true;
}

void RenderExecutor::ComputePuroLanzar(CommandBuffer& buffer, bool contar) {
	namespace P = ComputePuroNat;
	auto& s = P::g_s;
	auto& g = m_context.GetGraphics();
	const RenderLockGuard lock(m_context.GetMutex()); // (recursivo con el de Anadir: RenderMutex)
	auto cmd = buffer.Handle();
	if (s.n == 0) return;
	const P::Reloj reloj(true);
	const uint32_t n = s.n;
	s.n              = 0;
	buffer.EndRendering();
	const uint64_t align = g.StorageMinAlignment();
	const auto     ata   = [&](vk::Buffer b, uint64_t off, uint64_t bytes, uint32_t& dw_off) {
		const uint64_t al  = off - off % align;
		dw_off             = static_cast<uint32_t>((off - al) / 4u);
		return vk::DescriptorBufferInfo {b, al, ((off - al) + bytes + 3u) & ~uint64_t {3u}};
	};
	uint32_t pc[6] {};
	vk::DescriptorBufferInfo info[4] {};
	info[0] = ata(s.b_buf, s.b_off, s.b_bytes, pc[2]);
	pc[3]   = static_cast<uint32_t>(std::min<uint64_t>(s.b_bytes, 0xfffffffcu));
	info[1] = ata(s.a_buf, s.a_off, s.a_bytes, pc[4]);
	pc[5]   = static_cast<uint32_t>(std::min<uint64_t>(s.a_bytes, 0xfffffffcu));
	uint32_t o_dw = 0;
	info[2]       = ata(s.o_buf, s.o_min, s.o_max - s.o_min, o_dw);
	const uint64_t o_base = info[2].offset;
	info[3]               = vk::DescriptorBufferInfo {vk::Buffer(s.regs), 0, uint64_t {n} * 32u};
	// Registros: (p0..p3) y (elemento 0 de O en uints desde el inicio atado, paso en uints, num_records, 0).
	static std::array<uint32_t, P::kMaxLote * 8> datos;
	for (uint32_t i = 0; i < n; ++i) {
		const auto& r = s.r[i];
		uint32_t*   d = datos.data() + i * 8u;
		std::memcpy(d, r.p, 16);
		d[4] = static_cast<uint32_t>((r.o_off - o_base) / 4u), d[5] = r.o_st / 4u, d[6] = r.o_nr, d[7] = 0;
	}
	// Solapes entre salidas (raro): si las salidas no van en orden creciente sin pisarse, se comprueba de verdad y, si se
	// pisan, el lote va en dispatches de 1 en el orden del juego (el ultimo gana, como en el emulador).
	bool partir = false;
	if (!s.monotono) {
		std::vector<std::pair<uint64_t, uint64_t>> v(n);
		for (uint32_t i = 0; i < n; ++i) v[i] = {s.r[i].o_off, s.r[i].o_off + 4u * s.r[i].o_st + 4u};
		std::sort(v.begin(), v.end());
		for (uint32_t i = 1; i < n && !partir; ++i) partir = v[i].first < v[i - 1].second;
	}
	// Antes: lo escrito antes en el envio frente a este compute; y la lectura del lote anterior frente a la subida.
	ShaderWriteHazardBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	vk::MemoryBarrier2 mb {};
	mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead;
	mb.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eTransfer;
	mb.dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eTransferWrite;
	vk::DependencyInfo dep {};
	dep.memoryBarrierCount = 1;
	dep.pMemoryBarriers    = &mb;
	cmd.pipelineBarrier2(dep);
	cmd.updateBuffer(vk::Buffer(s.regs), 0, uint64_t {n} * 32u, datos.data());
	mb.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	mb.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	mb.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
	mb.dstAccessMask = vk::AccessFlagBits2::eShaderRead;
	cmd.pipelineBarrier2(dep);
	std::array<vk::WriteDescriptorSet, 4> w {};
	for (uint32_t i = 0; i < 4; ++i) {
		w[i].dstBinding      = i;
		w[i].descriptorCount = 1;
		w[i].descriptorType  = vk::DescriptorType::eStorageBuffer;
		w[i].pBufferInfo     = &info[i];
	}
	cmd.bindPipeline(vk::PipelineBindPoint::eCompute, s.pipe);
	cmd.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, s.layout, 0, 4, w.data());
	if (!partir) {
		pc[0] = n, pc[1] = 0;
		cmd.pushConstants(s.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(pc), pc);
		cmd.dispatch((n + 63u) / 64u, 1, 1);
	} else {
		++s.lotes_partidos;
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
		mb.srcAccessMask = vk::AccessFlagBits2::eShaderWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
		mb.dstAccessMask = vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eShaderRead;
		for (uint32_t i = 0; i < n; ++i) {
			pc[0] = 1, pc[1] = i;
			cmd.pushConstants(s.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(pc), pc);
			cmd.dispatch(1, 1, 1);
			if (i + 1 < n) cmd.pipelineBarrier2(dep);
		}
	}
	// Despues: igual que el camino normal tras un dispatch (los dispatches indirectos siguientes leen la salida).
	ShaderAccessBarrier(cmd, vk::PipelineStageFlagBits::eComputeShader);
	ResetBindings(); // (lo atado por el compute propio no es del emulador)
	if (!contar) return;
	s.n_m[P::MNativo] += n;
	++s.lotes;
	s.max_lote = std::max<uint64_t>(s.max_lote, n);
	s.w_max    = std::max<uint64_t>(s.w_max, n);
	for (uint32_t i = 0; i < n; ++i) m_context.GetCommandScheduler().CompleteDispatch();
}

// (verificacion) Tras el dispatch del EMULADOR de la muestra: su salida y la nativa a la memoria de lectura.
void RenderExecutor::ComputePuroTras(CommandBuffer& buffer) {
	namespace P = ComputePuroNat;
	auto& s = P::g_s;
	if (s.pend == nullptr) return;
	const RenderLockGuard lock(m_context.GetMutex());
	auto cmd = buffer.Handle();
	// Verificacion pendiente: el emulador ya despacho; su salida a la memoria de lectura, junto a la nativa.
	{
		auto* r = s.pend;
		s.pend  = nullptr;
		buffer.EndRendering();
		vk::MemoryBarrier2 mb {};
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
		mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		mb.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
		vk::DependencyInfo dep {};
		dep.memoryBarrierCount = 1;
		dep.pMemoryBarriers    = &mb;
		cmd.pipelineBarrier2(dep);
		std::array<vk::BufferCopy, 5> nat {}, emu {};
		for (uint32_t k = 0; k < 5; ++k) {
			nat[k] = {uint64_t {k} * s.pend_st, uint64_t {k} * 4u, 4};
			emu[k] = {s.pend_off + uint64_t {k} * s.pend_st, 32u + uint64_t {k} * 4u, 4};
		}
		cmd.copyBuffer(vk::Buffer(s.scratch), vk::Buffer(r->rb), 5, nat.data());
		cmd.copyBuffer(s.pend_buf, vk::Buffer(r->rb), 5, emu.data());
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		mb.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eHost | vk::PipelineStageFlagBits2::eAllCommands;
		mb.dstAccessMask = vk::AccessFlagBits2::eHostRead | vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
		cmd.pipelineBarrier2(dep);
		r->tick = m_context.GetCommandScheduler().CurrentTick();
		r->busy = true;
		ResetBindings();
		return;
	}
}

