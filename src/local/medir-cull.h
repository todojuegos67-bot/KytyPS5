#pragma once
// (medir-cull) KYTY_MEDIR_CULL=1 (apagado por defecto; SOLO MIDE: no cambia orden, envios, esperas ni lo que se dibuja).
// Fase A de la revision externa: de donde salen los ~2,6 ms/fotograma de bloqueo del render y si la espera al cull de
// la GPU (bits del XPR que el juego lee en 0xa1f290 -> SettleChunkBitsFix -> RaizSettleRange -> ReadMemory ->
// CopyGuestReadback -> WaitGuestReadbackGpu) esta en el CAMINO CRITICO del fotograma. Pensado con el cull nativo APAGADO.
// Apagado: una prueba de un bool estatico en cada gancho (coste ~0).
//
// Ghidra (projelf_par1, ver local/cull-bits.h): 0xa0de50 graba "XPRPreRender" (0xa04ed0 flags 2 -> SubmitJob 0xa18840 ->
// 0x911c90 sceAgcSubmitGraphics); el job 0xa0a980 graba los dispatches del cull (0xa0ac90 / 0xa0b020 -> 0xa1f600 /
// 0xa1f930 por objeto; la forma de DCB de cull que reconoce Serie1::Classify, el CS f133d4a008c3259d) y acaba con la
// etiqueta 0x912bc0 / 0x912960 (RELEASE_MEM). Los pases (0xab6080) esperan la etiqueta (0x8351b0) y leen los bits en
// 0xa1f290 (de ahi a 0xad8bc0 / 0xad92f0). sceAgcSuspendPoint (libs/agc.cpp) lo llama una vez por fotograma un hilo de
// trabajo del juego que ROTA (f0-measure, pico-causa2): ese es "el hilo que cierra el fotograma".
//
// Que mide:
//  1) CPU, por cada asentado de bits en 0xa1f290 (hilo del juego): entrada, inicio efectivo de la espera a la GPU (la
//     primera CopyGuestReadback del asentado: espera a la GPU + copia de unos KB), fin de la espera, salida; si la espera
//     encontro el cull sin terminar (bloqueo >= 20 us); y la espera del hilo dentro del fotograma del juego que el MISMO
//     hilo cierra (sceAgcSuspendPoint) = camino critico del juego (pared, no suma de hilos).
//  2) GPU, vkCmdWriteTimestamp en un pool propio, leido sin esperar (WITH_AVAILABILITY) en el flip del render: fin del
//     post/DLSS/UI (tras FlipQueue::Prepare, antes del Flush del flip), inicio del cull (TOP = la GPU llega; BOTTOM = lo
//     de delante acabado = inicio efectivo del dispatch), fin del cull (BOTTOM antes de su envio) e inicio del trabajo
//     siguiente (TOP de la siguiente DCB de la cola 0). A reloj de CPU con vkGetCalibratedTimestamps (dominio DEVICE,
//     VK_KHR/EXT_calibrated_timestamps habilitado SOLO con KYTY_MEDIR_CULL=1) entre dos lecturas del reloj de CPU; sin la
//     extension, calibracion por consulta: cada marca esta entre su grabacion y su lectura (cota inferior / superior).
//  3) Por fotograma del render (flip a flip): render parado (idle: sin trabajo / bloqueado en una DCB), render parado
//     MIENTRAS el hilo que le dio el siguiente trabajo (GuestGpu::Submit) esperaba al cull (= lo que el render ganaria si
//     el cull estuviera listo al leer), render parado mientras CUALQUIER hilo esperaba al cull (cota superior), suma de
//     esperas de todos los hilos y su union (pared).
// Linea "[medir-cull]" cada 5 s (y acumulado desde el inicio) + "[medir-cull] RESPUESTA: ..." con la ganancia estimada.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace MedirCull {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MEDIR_CULL");
		const bool  r = v != nullptr && v[0] == '1' && v[1] == '\0';
		if (r) {
			std::printf("[medir-cull] KYTY_MEDIR_CULL=1: SOLO MIDE la espera del juego al cull de la GPU (bits 0xa1f290) y si "
			            "esta en el camino critico del fotograma (CPU + marcas de tiempo de GPU). Linea [medir-cull] cada 5 s.\n");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}

inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// VK_KHR/EXT_calibrated_timestamps habilitada al crear el dispositivo (vulkanWindow.cpp): 0 no, 1 KHR, 2 EXT.
inline std::atomic<int> g_ext_cal {0};

constexpr int64_t BloqueoNs = 20'000; // una espera de 20 us o mas: el cull (o la copia) aun no estaba en la GPU

// ---- Estado compartido de esperas y render parado (maquina de estados con su cerrojo; solo con KYTY_MEDIR_CULL=1) ----
struct Estado {
	std::mutex m;
	int        esperando = 0;     // hilos ahora en una espera a la GPU de un asentado
	int        parado    = 0;     // 0 render trabajando, 1 parado sin trabajo, 2 parado con la DCB bloqueada
	int64_t    ultimo    = 0;
	int64_t    union_ns = 0;      // pared con algun hilo esperando al cull
	int64_t    parado_ns[3] {};   // pared del render parado por tipo (1, 2)
	int64_t    ambos_ns[3] {};    // ... y a la vez algun hilo esperando al cull
};
inline Estado& E() {
	static Estado* e = new Estado;
	return *e;
}
inline void Avanza(Estado& e, int64_t now) {
	if (e.ultimo != 0 && now > e.ultimo) {
		const int64_t d = now - e.ultimo;
		if (e.esperando > 0) e.union_ns += d;
		if (e.parado != 0) {
			e.parado_ns[e.parado] += d;
			if (e.esperando > 0) e.ambos_ns[e.parado] += d;
		}
	}
	if (now > e.ultimo) e.ultimo = now;
}

// Render parado: desde cuando (0 = trabajando). Huecos de menos de 50 us entre dos paradas (los bucles de 100/200 us del
// hilo de render) cuentan como la misma parada para atribuirla al envio que la acaba.
inline std::atomic<int64_t> g_parado_desde {0};
inline std::atomic<int64_t> g_parado_reclamado {0}; // la parada que ya atribuyo un envio (el primero la acaba)
inline int64_t              g_parado_fin = 0, g_parado_desde_ant = 0; // (hilo de render)

// Acumulados (atomicos; se leen en el flip del render).
inline std::atomic<int64_t>  g_b_ns {0};          // render parado mientras el hilo que lo desperto esperaba al cull
inline std::atomic<int64_t>  g_suma_ns {0};       // suma de esperas a la GPU de todos los hilos
inline std::atomic<uint64_t> g_asentados {0}, g_con_espera {0}, g_bloqueo {0}, g_lecturas {0};
inline std::atomic<int64_t>  g_asentado_ns {0}, g_antes_ns {0}, g_despues_ns {0};
inline std::atomic<uint64_t> g_epoca {0};          // fotogramas del juego (sceAgcSuspendPoint)

// Por fotograma del juego (lo cierra sceAgcSuspendPoint): la espera del hilo que lo cierra.
struct Juego {
	std::mutex           m;
	std::vector<double>  a_ms;        // ventana
	double               a_total = 0; // acumulado
	uint64_t             a_n = 0, a_con = 0;
};
inline Juego& J() {
	static Juego* j = new Juego;
	return *j;
}

// Registro de un asentado (para emparejar con el fin del cull en la GPU).
struct Reg {
	int64_t t_in, g0, g1, t_out;
};
struct Regs {
	std::mutex       m;
	std::vector<Reg> v;
};
inline Regs& R() {
	static Regs* r = new Regs;
	return *r;
}

// ---- Por hilo del juego ----
struct Hilo {
	bool     dentro = false;
	int64_t  t_in = 0, g0 = 0, g1 = 0, gns = 0, cur = 0;
	uint32_t esperas = 0;
	bool     bloqueo = false;
	uint64_t epoca = ~uint64_t {0};
	int64_t  espera_epoca_ns = 0;
	struct I {
		int64_t b, e;
	};
	I        iv[32] {};
	uint32_t n_iv = 0;
};
inline thread_local Hilo t_h;

// SettleChunkBitsFix (hilo del juego): todo el asentado.
struct Asentado {
	bool on;
	Asentado() : on(On()) {
		if (!on) return;
		auto& h   = t_h;
		h.dentro  = true;
		h.t_in    = NowNs();
		h.g0 = h.g1 = h.gns = 0;
		h.esperas = 0;
		h.bloqueo = false;
	}
	~Asentado() {
		if (!on) return;
		auto&         h     = t_h;
		const int64_t t_out = NowNs();
		h.dentro            = false;
		g_asentados.fetch_add(1, std::memory_order_relaxed);
		g_asentado_ns.fetch_add(t_out - h.t_in, std::memory_order_relaxed);
		if (h.esperas == 0) return;
		g_con_espera.fetch_add(1, std::memory_order_relaxed);
		if (h.bloqueo) g_bloqueo.fetch_add(1, std::memory_order_relaxed);
		g_antes_ns.fetch_add(h.g0 - h.t_in, std::memory_order_relaxed);
		g_despues_ns.fetch_add(t_out - h.g1, std::memory_order_relaxed);
		auto&                 r = R();
		const std::lock_guard lock(r.m);
		if (r.v.size() < 16384) r.v.push_back({h.t_in, h.g0, h.g1, t_out});
	}
	Asentado(const Asentado&)            = delete;
	Asentado& operator=(const Asentado&) = delete;
};

// BufferCache::ReadMemory, alrededor de CopyGuestReadback (espera a la GPU + copia), solo dentro de un asentado.
struct EsperaGpu {
	bool on;
	EsperaGpu() : on(On() && t_h.dentro) {
		if (!on) return;
		auto& e = E();
		const std::lock_guard lock(e.m);
		const int64_t now = NowNs();
		Avanza(e, now);
		++e.esperando;
		t_h.cur = now;
	}
	~EsperaGpu() {
		if (!on) return;
		auto&   h   = t_h;
		int64_t now = 0;
		{
			auto& e = E();
			const std::lock_guard lock(e.m);
			now = NowNs();
			Avanza(e, now);
			--e.esperando;
		}
		const int64_t d = now - h.cur;
		if (h.esperas == 0) h.g0 = h.cur;
		h.g1 = now;
		h.gns += d;
		++h.esperas;
		if (d >= BloqueoNs) h.bloqueo = true;
		g_lecturas.fetch_add(1, std::memory_order_relaxed);
		g_suma_ns.fetch_add(d, std::memory_order_relaxed);
		// (camino critico del juego) la espera, en el fotograma del juego en curso de este hilo
		const uint64_t ep = g_epoca.load(std::memory_order_relaxed);
		if (h.epoca != ep) h.epoca = ep, h.espera_epoca_ns = 0;
		h.espera_epoca_ns += d;
		// (render parado por el envio de este hilo) el intervalo, hasta su proximo envio
		if (h.n_iv == 32) {
			for (uint32_t i = 1; i < 32; ++i) h.iv[i - 1] = h.iv[i];
			--h.n_iv;
		}
		h.iv[h.n_iv++] = {h.cur, now};
	}
	EsperaGpu(const EsperaGpu&)            = delete;
	EsperaGpu& operator=(const EsperaGpu&) = delete;
};

// sceAgcSuspendPoint (hilo que cierra el fotograma del juego): su espera al cull dentro del fotograma que cierra.
inline void FinJuego() {
	if (!On()) return;
	auto&          h  = t_h;
	const uint64_t ep = g_epoca.load(std::memory_order_relaxed);
	const double   ms = h.epoca == ep ? static_cast<double>(h.espera_epoca_ns) / 1e6 : 0.0;
	{
		auto&                 j = J();
		const std::lock_guard lock(j.m);
		if (j.a_ms.size() < 4096) j.a_ms.push_back(ms);
		j.a_total += ms;
		++j.a_n;
		if (ms > 0) ++j.a_con;
	}
	g_epoca.fetch_add(1, std::memory_order_relaxed);
}

// GuestGpu::Submit (hilo del juego): si el render esta parado, la parte de su parada en que ESTE hilo esperaba al cull.
inline void Envio() {
	if (!On()) return;
	auto&         h  = t_h;
	const int64_t i0 = g_parado_desde.load(std::memory_order_acquire);
	// (solo el primer envio de cada parada: es el que despierta al render; los demas no la acortarian)
	if (i0 != 0 && g_parado_reclamado.exchange(i0, std::memory_order_acq_rel) != i0 && h.n_iv != 0) {
		const int64_t now = NowNs();
		int64_t       sum = 0;
		for (uint32_t i = 0; i < h.n_iv; ++i) {
			const int64_t b = (std::max)(h.iv[i].b, i0), e = (std::min)(h.iv[i].e, now);
			if (e > b) sum += e - b;
		}
		if (sum > 0) g_b_ns.fetch_add(sum, std::memory_order_relaxed);
	}
	h.n_iv = 0;
}

// Hilo de render: empieza / acaba una parada (`tipo` 1 sin trabajo, 2 con la DCB de delante bloqueada).
inline void ParadoIni(int tipo) {
	if (!On()) return;
	auto&                 e = E();
	const std::lock_guard lock(e.m);
	const int64_t         now = NowNs();
	Avanza(e, now);
	e.parado = tipo;
	g_parado_desde.store(g_parado_fin != 0 && now - g_parado_fin < 50'000 && g_parado_desde_ant != 0 ? g_parado_desde_ant : now,
	                     std::memory_order_release);
}
inline void ParadoFin() {
	if (!On()) return;
	auto&                 e = E();
	const std::lock_guard lock(e.m);
	const int64_t         now = NowNs();
	Avanza(e, now);
	e.parado           = 0;
	g_parado_desde_ant = g_parado_desde.exchange(0, std::memory_order_acq_rel);
	g_parado_fin       = now;
}

// ---- GPU ----
enum Marca : uint8_t { MFinPost = 0, MCullTop = 1, MCullIni = 2, MCullFin = 3, MSigTop = 4 };
constexpr uint32_t QN = 4096;
struct Gpu {
	std::mutex                      m;
	VkDevice                        device = nullptr;
	VkQueryPool                     pool   = VK_NULL_HANDLE;
	PFN_vkCmdWriteTimestamp         write  = nullptr;
	PFN_vkGetQueryPoolResults       get    = nullptr;
	PFN_vkResetQueryPool            reset  = nullptr;
	PFN_vkGetCalibratedTimestampsKHR cal   = nullptr;
	double                          period = 0;
	uint64_t                        mask   = 0;
	bool                            ok     = false;
	uint8_t                         kind[QN] {};
	int64_t                         rec_ns[QN] {};
	uint64_t                        next = 0, read = 0;
	bool                            sig_pendiente = false;
	uint64_t                        sin_hueco = 0, perdidas = 0;
	// calibracion: cpu = base_cpu + (raw - base_raw) * period
	bool     base_ok = false, cal_ok = false;
	uint64_t base_raw = 0;
	int64_t  base_cpu = 0, cota_lo = INT64_MIN, cota_hi = INT64_MAX, cal_err_ns = 0, ultima_cal = 0;
	// emparejado (en orden de la cola)
	int64_t              post = 0, top = 0, ini = 0, ult_fin = 0;
	bool                 abierto = false, primer_cull = false;
	std::vector<int64_t> fines; // fines de cull (GPU) desde el ultimo fin de post
	std::vector<int64_t> fines_cpu; // fines de cull a reloj de CPU (ventana)
	// ventana
	std::vector<double> detras, dur, delante, ult_a_fin, pri_a_fin, hueco;
	uint64_t            culls = 0, fot_gpu = 0;
};
inline Gpu& G() {
	static Gpu* g = new Gpu;
	return *g;
}

// CommandScheduler::BeginCommand, una vez (como cola1 / gpu-tiempo: los PFN del despachador por defecto).
inline void InitGpu(VkDevice device, VkPhysicalDevice phys, uint32_t family, float period_ns, PFN_vkCmdWriteTimestamp write,
                    PFN_vkGetQueryPoolResults get, PFN_vkResetQueryPool reset, PFN_vkCreateQueryPool create,
                    PFN_vkGetPhysicalDeviceQueueFamilyProperties families, PFN_vkGetCalibratedTimestampsKHR cal) {
	auto&    g = G();
	uint32_t n = 0;
	families(phys, &n, nullptr);
	VkQueueFamilyProperties f[16] {};
	n = (std::min)(n, 16u);
	families(phys, &n, f);
	const uint32_t bits = family < n ? f[family].timestampValidBits : 0;
	if (bits == 0 || period_ns <= 0 || write == nullptr || get == nullptr || reset == nullptr || create == nullptr) {
		std::printf("[medir-cull] la cola no admite marcas de tiempo: solo la parte de CPU\n");
		std::fflush(stdout);
		return;
	}
	VkQueryPoolCreateInfo info {};
	info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
	info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
	info.queryCount = QN;
	if (create(device, &info, nullptr, &g.pool) != VK_SUCCESS) {
		std::printf("[medir-cull] sin pool de marcas: solo la parte de CPU\n");
		std::fflush(stdout);
		return;
	}
	reset(device, g.pool, 0, QN);
	g.device = device, g.write = write, g.get = get, g.reset = reset, g.period = period_ns, g.cal = cal;
	g.mask = bits >= 64 ? ~uint64_t {0} : (uint64_t {1} << bits) - 1u;
	g.ok   = true;
	std::printf("[medir-cull] marcas de GPU: %u bits, %.3f ns/tic; reloj de CPU por %s\n", bits, period_ns,
	            cal != nullptr ? "vkGetCalibratedTimestamps (dominio DEVICE)" : "consulta (cotas grabacion/lectura)");
	std::fflush(stdout);
}

// Hilo que traduce (render): una marca en el buffer abierto.
inline void GpuMarca(VkCommandBuffer cmd, Marca k) {
	auto& g = G();
	if (!g.ok || cmd == nullptr) return;
	const std::lock_guard lock(g.m);
	if (g.next - g.read >= QN) {
		++g.sin_hueco;
		return;
	}
	const uint32_t q = static_cast<uint32_t>(g.next % QN);
	g.write(cmd, (k == MCullTop || k == MSigTop) ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, g.pool, q);
	g.kind[q]   = static_cast<uint8_t>(k);
	g.rec_ns[q] = NowNs();
	++g.next;
	if (k == MCullFin) g.sig_pendiente = true;
}
// Primera DCB de la cola 0 tras un cull: su TOP (inicio del trabajo siguiente), si hay un fin de cull pendiente.
[[nodiscard]] inline bool SigPendiente() {
	auto& g = G();
	if (!g.ok) return false;
	const std::lock_guard lock(g.m);
	const bool p    = g.sig_pendiente;
	g.sig_pendiente = false;
	return p;
}

// Diferencia con signo en tics (con la vuelta del contador).
inline int64_t DifTics(const Gpu& g, uint64_t a, uint64_t b) {
	const uint64_t d = (a - b) & g.mask;
	return d > g.mask / 2 ? -static_cast<int64_t>((b - a) & g.mask) : static_cast<int64_t>(d);
}
// Marca de GPU (tics crudos) a ns de una base comun (la primera marca leida): valores de GPU comparables entre si.
inline int64_t GpuNs(const Gpu& g, uint64_t raw) {
	return static_cast<int64_t>(static_cast<double>(DifTics(g, raw & g.mask, g.base_raw)) * g.period);
}
// Reloj de CPU de una marca (ns de GpuNs).
inline int64_t CpuDe(const Gpu& g, int64_t gpu_ns) { return g.base_cpu + gpu_ns; }

inline void Calibra(Gpu& g, int64_t now) {
	if (g.cal == nullptr || !g.base_ok || now - g.ultima_cal < 1'000'000'000ll) return;
	g.ultima_cal = now;
	VkCalibratedTimestampInfoKHR info {};
	info.sType      = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR;
	info.timeDomain = VK_TIME_DOMAIN_DEVICE_KHR;
	int64_t best = INT64_MAX, best_cpu = 0;
	for (int i = 0; i < 3; ++i) {
		uint64_t      ts = 0, dev = 0;
		const int64_t t0 = NowNs();
		if (g.cal(g.device, 1, &info, &ts, &dev) != VK_SUCCESS) return;
		const int64_t t1 = NowNs();
		if (t1 - t0 < best) best = t1 - t0, best_cpu = (t0 + t1) / 2 - GpuNs(g, ts);
	}
	g.base_cpu   = best_cpu;
	g.cal_err_ns = best / 2;
	g.cal_ok     = true;
}

inline double Media(const std::vector<double>& v) {
	double s = 0;
	for (double x: v) s += x;
	return v.empty() ? 0.0 : s / static_cast<double>(v.size());
}
inline double Pct(std::vector<double> v, double p) {
	if (v.empty()) return 0.0;
	std::sort(v.begin(), v.end());
	return v[(std::min)(v.size() - 1, static_cast<size_t>(static_cast<double>(v.size()) * p))];
}

// Una marca leida, en orden de la cola.
inline void Procesa(Gpu& g, uint8_t k, int64_t t) {
	switch (k) {
		case MFinPost:
			if (g.post != 0 && !g.fines.empty()) {
				g.pri_a_fin.push_back(static_cast<double>(t - g.fines.front()) / 1e6);
				g.ult_a_fin.push_back(static_cast<double>(t - g.fines.back()) / 1e6);
			}
			g.fines.clear();
			g.post        = t;
			g.primer_cull = true;
			++g.fot_gpu;
			break;
		case MCullTop: g.top = t; break;
		case MCullIni:
			g.ini     = t;
			g.abierto = true;
			// (el primer cull tras el fin del post/DLSS/UI del fotograma anterior: cuanto va detras de la cola grafica)
			if (g.primer_cull && g.post != 0 && t >= g.post && t - g.post < 100'000'000)
				g.detras.push_back(static_cast<double>(t - g.post) / 1e6);
			g.primer_cull = false;
			if (g.top != 0 && t >= g.top && t - g.top < 100'000'000) g.delante.push_back(static_cast<double>(t - g.top) / 1e6);
			break;
		case MCullFin:
			if (g.abierto && t >= g.ini && t - g.ini < 100'000'000) {
				g.dur.push_back(static_cast<double>(t - g.ini) / 1e6);
				g.fines.push_back(t);
				if (g.cal_ok && g.fines_cpu.size() < 8192) g.fines_cpu.push_back(CpuDe(g, t));
				++g.culls;
			}
			g.abierto = false;
			g.ult_fin = t;
			break;
		case MSigTop:
			if (g.ult_fin != 0 && t >= g.ult_fin && t - g.ult_fin < 100'000'000) g.hueco.push_back(static_cast<double>(t - g.ult_fin) / 1e6);
			break;
		default: break;
	}
}

// Lee sin esperar las marcas ya escritas, en orden (hilo de render, en el flip).
inline void Lee(Gpu& g, int64_t now) {
	const std::lock_guard lock(g.m);
	while (g.read != g.next) {
		const uint32_t q   = static_cast<uint32_t>(g.read % QN);
		uint64_t       r[2] {};
		const VkResult res = g.get(g.device, g.pool, q, 1, sizeof(r), r, sizeof(r), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
		if ((res != VK_SUCCESS && res != VK_NOT_READY) || r[1] == 0) {
			if (now - g.rec_ns[q] < 2'000'000'000ll) break; // (aun en la GPU: el siguiente flip)
			++g.perdidas;
		} else {
			const uint64_t raw = r[0] & g.mask;
			if (!g.base_ok) g.base_raw = raw, g.base_ok = true;
			const int64_t t = GpuNs(g, raw);
			// (sin la extension) la marca se ejecuto entre su grabacion y ahora
			if (g.cal == nullptr) {
				g.cota_lo = (std::max)(g.cota_lo, g.rec_ns[q] - t);
				g.cota_hi = (std::min)(g.cota_hi, now - t);
				if (g.cota_lo <= g.cota_hi) {
					g.base_cpu   = g.cota_lo + (g.cota_hi - g.cota_lo) / 2;
					g.cal_err_ns = (g.cota_hi - g.cota_lo) / 2;
					g.cal_ok     = true;
				}
			}
			Procesa(g, g.kind[q], t);
		}
		g.reset(g.device, g.pool, q, 1);
		++g.read;
	}
}

// ---- Flip del render (LiveControl::Flip): fotograma del render, lectura de la GPU y linea cada 5 s ----
struct Ventana {
	int64_t  t0 = 0, idle0 = 0, b0 = 0, suma0 = 0, union0 = 0, parado0[3] {}, ambos0[3] {};
	uint64_t ases0 = 0, con0 = 0, bloq0 = 0, lect0 = 0;
	int64_t  asns0 = 0, antes0 = 0, desp0 = 0;
	// por fotograma
	int64_t             f_b = 0, f_ambos = 0;
	std::vector<double> b_ms, ambos_ms, suma_ms, idle_ms;
	int64_t             f_idle = 0, f_suma = 0;
	uint64_t            fot = 0;
	// acumulado desde el inicio
	double   tot_b = 0, tot_ambos = 0, tot_idle = 0, tot_suma = 0;
	uint64_t tot_fot = 0;
};
inline Ventana& V() {
	static Ventana* v = new Ventana;
	return *v;
}

inline void OnFlip(int64_t flip_ns, int64_t render_idle_ns) {
	if (!On()) return;
	auto&         w     = V();
	const int64_t coste = NowNs();
	// por fotograma
	int64_t un = 0, par[3] {}, amb[3] {};
	{
		auto&                 e = E();
		const std::lock_guard lock(e.m);
		Avanza(e, NowNs());
		un = e.union_ns;
		for (int i = 0; i < 3; ++i) par[i] = e.parado_ns[i], amb[i] = e.ambos_ns[i];
	}
	const int64_t b = g_b_ns.load(std::memory_order_relaxed), suma = g_suma_ns.load(std::memory_order_relaxed);
	const int64_t ambos = amb[1] + amb[2];
	if (w.t0 != 0) {
		w.b_ms.push_back(static_cast<double>(b - w.f_b) / 1e6);
		w.ambos_ms.push_back(static_cast<double>(ambos - w.f_ambos) / 1e6);
		w.suma_ms.push_back(static_cast<double>(suma - w.f_suma) / 1e6);
		w.idle_ms.push_back(static_cast<double>(render_idle_ns - w.f_idle) / 1e6);
		++w.fot;
	}
	w.f_b = b, w.f_ambos = ambos, w.f_suma = suma, w.f_idle = render_idle_ns;
	auto& g = G();
	if (g.ok) {
		Lee(g, NowNs());
		const std::lock_guard lock(g.m);
		Calibra(g, NowNs());
	}
	const uint64_t ases = g_asentados.load(std::memory_order_relaxed), con = g_con_espera.load(std::memory_order_relaxed),
	               bloq = g_bloqueo.load(std::memory_order_relaxed), lect = g_lecturas.load(std::memory_order_relaxed);
	const int64_t asns = g_asentado_ns.load(std::memory_order_relaxed), antes = g_antes_ns.load(std::memory_order_relaxed),
	              desp = g_despues_ns.load(std::memory_order_relaxed);
	if (w.t0 == 0) {
		w.t0 = flip_ns, w.idle0 = render_idle_ns, w.b0 = b, w.suma0 = suma, w.union0 = un;
		for (int i = 0; i < 3; ++i) w.parado0[i] = par[i], w.ambos0[i] = amb[i];
		w.ases0 = ases, w.con0 = con, w.bloq0 = bloq, w.lect0 = lect, w.asns0 = asns, w.antes0 = antes, w.desp0 = desp;
		return;
	}
	if (flip_ns - w.t0 < 5'000'000'000ll || w.fot == 0) return;
	const double n = static_cast<double>(w.fot);
	// fotogramas del juego: la espera del hilo que los cierra
	std::vector<double> a;
	uint64_t            a_con = 0;
	{
		auto&                 j = J();
		const std::lock_guard lock(j.m);
		a.swap(j.a_ms);
		a_con   = j.a_con;
		j.a_con = 0;
	}
	// GPU: ventana y emparejado de asentados con el fin de cull (reloj de CPU)
	std::vector<Reg> regs;
	{
		auto&                 r = R();
		const std::lock_guard lock(r.m);
		// los de hace mas de 0,2 s (sus marcas de GPU ya leidas); el resto, a la siguiente ventana
		const int64_t limite = flip_ns - 200'000'000ll;
		auto          it     = std::partition(r.v.begin(), r.v.end(), [&](const Reg& x) { return x.g1 < limite; });
		regs.assign(r.v.begin(), it);
		r.v.erase(r.v.begin(), it);
	}
	double   desp_sum = 0, cal_err = 0;
	uint64_t desp_n = 0, sin_term_gpu = 0, emparejados = 0;
	bool     cal_ok = false;
	char     gpu_txt[768];
	gpu_txt[0] = '\0';
	if (g.ok) {
		const std::lock_guard lock(g.m);
		cal_ok  = g.cal_ok;
		cal_err = static_cast<double>(g.cal_err_ns) / 1e3;
		std::sort(g.fines_cpu.begin(), g.fines_cpu.end());
		for (const Reg& x: regs) {
			// el ultimo fin de cull antes del fin de la espera (+ el error de la calibracion)
			auto it = std::upper_bound(g.fines_cpu.begin(), g.fines_cpu.end(), x.g1 + g.cal_err_ns);
			if (it == g.fines_cpu.begin()) continue;
			--it;
			if (x.g1 - *it > 50'000'000ll) continue;
			++emparejados;
			desp_sum += static_cast<double>((std::max<int64_t>)(0, x.g1 - *it)) / 1e6;
			++desp_n;
			if (x.t_in < *it) ++sin_term_gpu;
		}
		// los fines de mas de 0,5 s, fuera
		const int64_t limite = flip_ns - 500'000'000ll;
		g.fines_cpu.erase(g.fines_cpu.begin(), std::lower_bound(g.fines_cpu.begin(), g.fines_cpu.end(), limite));
		const double fg = g.fot_gpu != 0 ? static_cast<double>(g.fot_gpu) : 1.0;
		std::snprintf(gpu_txt, sizeof(gpu_txt),
		              " | GPU (%llu fot): culls/fot %.1f; primer cull DETRAS de la cola grafica (inicio cull - fin post/DLSS/UI anterior) "
		              "media %.3f p95 %.3f ms; trabajo delante en la GPU (TOP->inicio) %.3f ms; DURACION del cull media %.3f p95 "
		              "%.3f ms; fin del ultimo cull -> fin del fotograma %.3f ms (del primero %.3f); fin cull -> inicio trabajo "
		              "siguiente %.3f ms; marcas sin hueco %llu perdidas %llu",
		              static_cast<unsigned long long>(g.fot_gpu), static_cast<double>(g.culls) / fg, Media(g.detras), Pct(g.detras, 0.95),
		              Media(g.delante), Media(g.dur), Pct(g.dur, 0.95), Media(g.ult_a_fin), Media(g.pri_a_fin), Media(g.hueco),
		              static_cast<unsigned long long>(g.sin_hueco), static_cast<unsigned long long>(g.perdidas));
		g.detras.clear(), g.dur.clear(), g.delante.clear(), g.ult_a_fin.clear(), g.pri_a_fin.clear(), g.hueco.clear();
		g.culls = g.fot_gpu = g.sin_hueco = g.perdidas = 0;
		g.cota_lo = INT64_MIN, g.cota_hi = INT64_MAX; // (consulta: cotas nuevas cada ventana, por la deriva de los relojes)
	}
	const double   a_media = Media(a), b_media = Media(w.b_ms), amb_media = Media(w.ambos_ms), idle_media = Media(w.idle_ms);
	const double   suma_media = Media(w.suma_ms);
	const double   union_f    = static_cast<double>(un - w.union0) / 1e6 / n;
	const double   p1 = static_cast<double>(par[1] - w.parado0[1]) / 1e6 / n, p2 = static_cast<double>(par[2] - w.parado0[2]) / 1e6 / n;
	const uint64_t d_ases = ases - w.ases0, d_con = con - w.con0, d_bloq = bloq - w.bloq0, d_lect = lect - w.lect0;
	const double   dc     = d_con != 0 ? static_cast<double>(d_con) : 1.0;
	std::printf("[medir-cull] 5 s, %.0f fot render (%.2f ms/fot), %zu fot juego | ESPERA EN CAMINO CRITICO (hilo que cierra el "
	            "fotograma, pared) media %.3f p95 %.3f p99 %.3f ms por fot del juego (%llu con espera) | RENDER PARADO por el cull "
	            "(hilo que le daba el siguiente trabajo esperando) media %.3f p95 %.3f p99 %.3f ms/f; con ALGUN hilo esperando "
	            "(cota sup.) %.3f p95 %.3f ms/f | SUMA de esperas entre hilos %.3f ms/f, union (pared) %.3f ms/f | RENDER IDLE %.3f "
	            "p95 %.3f ms/f (sin trabajo %.3f, DCB bloqueada %.3f) | asentados %.1f/f, con lectura %.1f/f (%.1f copias/f), cull "
	            "SIN TERMINAR al leer %.1f%% de las lecturas (espera >= 20 us); asentado medio %.3f ms = antes de la espera "
	            "(turno del render) %.3f + espera GPU %.3f + despues %.3f%s | CPU<->GPU %s (error +-%.0f us): fin del cull en la "
	            "GPU -> fin de la espera del juego %.3f ms (%llu emparejadas), entraron con el cull aun en la GPU %.1f%% | coste "
	            "del informe %.3f ms\n",
	            n, static_cast<double>(flip_ns - w.t0) / 1e6 / n, a.size(), a_media, Pct(a, 0.95), Pct(a, 0.99),
	            static_cast<unsigned long long>(a_con), b_media, Pct(w.b_ms, 0.95), Pct(w.b_ms, 0.99), amb_media, Pct(w.ambos_ms, 0.95),
	            suma_media, union_f, idle_media, Pct(w.idle_ms, 0.95), p1, p2, static_cast<double>(d_ases) / n,
	            static_cast<double>(d_con) / n, static_cast<double>(d_lect) / n,
	            d_con != 0 ? 100.0 * static_cast<double>(d_bloq) / dc : 0.0,
	            d_ases != 0 ? static_cast<double>(asns - w.asns0) / 1e6 / static_cast<double>(d_ases) : 0.0,
	            static_cast<double>(antes - w.antes0) / 1e6 / dc, suma_media * n / dc, static_cast<double>(desp - w.desp0) / 1e6 / dc,
	            gpu_txt, !cal_ok ? "sin calibrar" : g.cal != nullptr ? "calibrado (vkGetCalibratedTimestamps)" : "por consulta",
	            cal_err, desp_n != 0 ? desp_sum / static_cast<double>(desp_n) : 0.0, static_cast<unsigned long long>(emparejados),
	            emparejados != 0 ? 100.0 * static_cast<double>(sin_term_gpu) / static_cast<double>(emparejados) : 0.0,
	            static_cast<double>(NowNs() - coste) / 1e6);
	w.tot_b += b_media * n, w.tot_ambos += amb_media * n, w.tot_idle += idle_media * n, w.tot_suma += suma_media * n;
	w.tot_fot += w.fot;
	const double tn = static_cast<double>(w.tot_fot);
	double       a_tot = 0;
	uint64_t     a_n   = 0;
	{
		auto&                 j = J();
		const std::lock_guard lock(j.m);
		a_tot = j.a_total, a_n = j.a_n;
	}
	const double a_acum = a_n != 0 ? a_tot / static_cast<double>(a_n) : 0.0;
	std::printf("[medir-cull] RESPUESTA: si el cull estuviera listo al leer se ganarian ~%.2f ms/fotograma de render parado "
	            "(p95 %.2f; como mucho %.2f si toda espera de cualquier hilo contara) = %.0f%% del render idle (%.2f ms/f); el "
	            "hilo que cierra el fotograma del juego dejaria de esperar %.2f ms/f (p99 %.2f) | ACUMULADO %llu fot: render "
	            "parado por el cull %.2f ms/f, cota %.2f, idle %.2f, suma de esperas %.2f ms/f, camino critico del juego %.2f ms/f\n",
	            b_media, Pct(w.b_ms, 0.95), amb_media, idle_media > 0 ? 100.0 * b_media / idle_media : 0.0, idle_media, a_media,
	            Pct(a, 0.99), static_cast<unsigned long long>(w.tot_fot), w.tot_b / tn, w.tot_ambos / tn, w.tot_idle / tn,
	            w.tot_suma / tn, a_acum);
	std::fflush(stdout);
	// ventana nueva
	w.t0 = flip_ns, w.idle0 = render_idle_ns, w.b0 = b, w.suma0 = suma, w.union0 = un;
	for (int i = 0; i < 3; ++i) w.parado0[i] = par[i], w.ambos0[i] = amb[i];
	w.ases0 = ases, w.con0 = con, w.bloq0 = bloq, w.lect0 = lect, w.asns0 = asns, w.antes0 = antes, w.desp0 = desp;
	w.b_ms.clear(), w.ambos_ms.clear(), w.suma_ms.clear(), w.idle_ms.clear();
	w.fot = 0;
}

} // namespace MedirCull
