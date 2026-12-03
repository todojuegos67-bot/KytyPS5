#pragma once
// (cola1) KYTY_COLA1=1 (apagado por defecto; solo mide, no cambia orden ni envio): QUE tiene delante el cull del XPR,
// en la cola del hilo de render (traduccion) y en la cola de la GPU. Responde dos preguntas:
//  1. CPU (hilo de render): desde que el juego deja el cull en la cola 0 (Enqueue) hasta que el hilo EMPIEZA a traducirlo,
//     en que se fue el tiempo: DCB de la cola 0 del fotograma anterior que iban delante, DCB del mismo fotograma, otras
//     DCB con forma de cull, colas de computo (ACB), flip/otros, y "fuera de Process" (esperas del hilo, comandos de
//     mapa/lecturas, flip). Y desde que empieza hasta la etiqueta: su propia traduccion y el tiempo BLOQUEADO en sus
//     WAIT_REG_MEM (cuantos lleva la DCB y cuantos cortes). Si el cull no espera a nada de lo de delante (0 bloqueos,
//     sin WAIT_REG_MEM), traducirlo antes es posible; si se bloquea, la dependencia es real.
//  2. GPU: marcas de tiempo de Vulkan al empezar el cull (TOP_OF_PIPE = el procesador de la GPU llega al cull;
//     BOTTOM_OF_PIPE = todo lo anterior acabado) y al acabarlo (BOTTOM_OF_PIPE): "trabajo delante en la GPU" =
//     BOTTOM inicio - TOP inicio, y "cull en la GPU" = BOTTOM fin - BOTTOM inicio.
// Por cull del fotograma (indice 0..5 en orden de llegada dentro del fotograma). Linea "[cola1]" cada 5 s.
// Ghidra (projelf_par1): 0xa0de50 graba XPRPreRender (0xa04ed0 flags 2, contexto grafico 0x9035e0) tras su envio de
// 0xa0decd; lo envia el siguiente KickoffSubmitJob 0xa08ae0 (0xa0eb80 #1, retorno 0xa0ed3e) -> SubmitJob 0xa18840 en
// orden de huecos. Delante en la cola 0 queda lo que el fotograma anterior envio despues (0xa0eb80 forward final,
// 0xa090e0 diferido, post/flip).

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include <vulkan/vulkan_core.h>

namespace Cola1 {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COLA1");
		const bool  r = v != nullptr && v[0] == '1' && v[1] == '\0';
		if (r) {
			std::printf("[cola1] KYTY_COLA1=1: solo mide que tiene delante el cull del XPR (cola del render y cola de la GPU). "
			            "Linea [cola1] cada 5 s.\n");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}

inline int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Tipo de trozo (Process de una submission).
enum Cat : uint8_t { CDcb = 0, CCullOtro = 1, CAcb = 2, COtro = 3 };
struct Slice {
	int64_t  b = 0, e = 0;
	uint64_t serial = 0, epoch = 0;
	uint8_t  cat = COtro, queue = 0;
	bool     cull = false, blocked = false;
};
constexpr uint32_t RingN = 4096;
constexpr uint32_t Buckets = 6;

struct Acc {
	uint64_t n = 0;
	double   ahead_prev = 0, ahead_same = 0, cull_otro = 0, acb = 0, otro = 0, fuera = 0; // ms antes de empezar
	uint64_t dcb_prev = 0, dcb_same = 0;                                                 // DCB distintas delante
	double   propio = 0, bloqueado = 0;                                                  // ms de empezar a etiqueta
	uint64_t cortes = 0, waits = 0, con_bloqueo = 0;
	double   total = 0;
	// GPU
	uint64_t gpu_n = 0;
	double   gpu_delante = 0, gpu_cull = 0, gpu_cull_max = 0, gpu_delante_max = 0;
};

// GPU: anillo de consultas propias (3 por cull).
constexpr uint32_t GpuN = 256;
struct GpuEntry {
	std::atomic<uint32_t> state {0}; // 0 libre, 1 abierto, 2 completo (por leer)
	uint8_t               bucket = 0;
	int64_t               done_ns = 0;
};

struct State {
	Slice    ring[RingN];
	uint32_t head = 0; // siguiente a escribir
	Acc      acc[Buckets];
	uint64_t last_epoch = ~uint64_t {0};
	uint32_t index_in_frame = 0;
	int64_t  last_report = 0;
	// la submission abierta (hilo de render)
	int64_t  cur_b = 0;
	// GPU
	VkDevice                  device = nullptr;
	VkQueryPool               pool   = VK_NULL_HANDLE;
	PFN_vkCmdWriteTimestamp   write  = nullptr;
	PFN_vkGetQueryPoolResults get    = nullptr;
	PFN_vkResetQueryPool      reset  = nullptr;
	double                    period = 0;
	uint64_t                  mask   = 0;
	bool                      gpu_ok = false;
	GpuEntry                  gpu[GpuN];
	uint32_t                  gpu_next = 0, gpu_read = 0;
	uint64_t                  gpu_sin_hueco = 0, gpu_perdidas = 0;
};
inline State& S() {
	static State* s = new State;
	return *s;
}

// Una vez (CommandScheduler::BeginCommand, como gpu-tiempo).
inline void InitGpu(VkDevice device, VkPhysicalDevice phys, uint32_t family, float period_ns, PFN_vkCmdWriteTimestamp write,
                    PFN_vkGetQueryPoolResults get, PFN_vkResetQueryPool reset, PFN_vkCreateQueryPool create,
                    PFN_vkGetPhysicalDeviceQueueFamilyProperties families) {
	auto& s = S();
	uint32_t n = 0;
	families(phys, &n, nullptr);
	VkQueueFamilyProperties f[16] {};
	n = std::min(n, 16u);
	families(phys, &n, f);
	const uint32_t bits = family < n ? f[family].timestampValidBits : 0;
	if (bits == 0 || period_ns <= 0 || write == nullptr || get == nullptr || reset == nullptr || create == nullptr) {
		std::printf("[cola1] la cola no admite marcas de tiempo: solo la parte de CPU\n");
		return;
	}
	VkQueryPoolCreateInfo info {};
	info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
	info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
	info.queryCount = GpuN * 3;
	if (create(device, &info, nullptr, &s.pool) != VK_SUCCESS) {
		std::printf("[cola1] sin pool de marcas: solo la parte de CPU\n");
		return;
	}
	reset(device, s.pool, 0, GpuN * 3);
	s.device = device, s.write = write, s.get = get, s.reset = reset, s.period = period_ns;
	s.mask   = bits >= 64 ? ~uint64_t {0} : (uint64_t {1} << bits) - 1u;
	s.gpu_ok = true;
}

// Hilo de render: empieza un trozo (Process de una submission que no es frontera de fotograma).
inline void SliceBegin() { S().cur_b = NowNs(); }
// Acaba el trozo.
inline void SliceEnd(uint8_t cat, uint8_t queue, uint64_t serial, uint64_t epoch, bool cull, bool complete) {
	auto& s = S();
	Slice& x = s.ring[s.head++ % RingN];
	x.b = s.cur_b, x.e = NowNs(), x.serial = serial, x.epoch = epoch, x.cat = cat, x.queue = queue, x.cull = cull,
	x.blocked = !complete;
}

// Cuenta los WAIT_REG_MEM de primer nivel de una DCB (cabeceras de tipo 3).
[[nodiscard]] inline uint32_t CountWaits(const uint32_t* p, uint64_t n) {
	uint64_t at = 0;
	uint32_t w  = 0;
	while (at < n) {
		const uint32_t h = p[at];
		if (h == 0x80000000u) {
			++at;
			continue;
		}
		if ((h >> 30u) != 3u) break;
		const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
		const uint32_t op  = (h >> 8u) & 0xffu;
		if (op == 0x3Cu || op == 0x93u) ++w;
		at += len;
	}
	return w;
}

// GPU: abre una entrada para un cull (en su primer trozo); devuelve el indice o -1.
[[nodiscard]] inline int GpuBegin(VkCommandBuffer cmd) {
	auto& s = S();
	if (!s.gpu_ok || cmd == nullptr) return -1;
	const uint32_t i = s.gpu_next % GpuN;
	if (s.gpu[i].state.load(std::memory_order_relaxed) != 0) {
		++s.gpu_sin_hueco;
		return -1;
	}
	++s.gpu_next;
	s.gpu[i].state.store(1, std::memory_order_relaxed);
	s.write(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, s.pool, i * 3 + 0);
	s.write(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, s.pool, i * 3 + 1);
	return static_cast<int>(i);
}
inline void GpuEnd(int i, VkCommandBuffer cmd, uint32_t bucket) {
	auto& s = S();
	if (i < 0 || cmd == nullptr) return;
	s.write(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, s.pool, static_cast<uint32_t>(i) * 3 + 2);
	s.gpu[i].bucket  = static_cast<uint8_t>(std::min(bucket, Buckets - 1));
	s.gpu[i].done_ns = NowNs();
	s.gpu[i].state.store(2, std::memory_order_release);
}
// El indice del cull dentro del fotograma (CullDone), para su entrada ya cerrada.
inline void SetBucket(int i, uint32_t bucket) {
	if (i < 0 || i >= static_cast<int>(GpuN)) return;
	S().gpu[i].bucket = static_cast<uint8_t>(std::min(bucket, Buckets - 1));
}
// Un cull abierto que no llego a acabar (se tira la entrada; sus consultas se reinician al leer).
inline void GpuAbandon(int i) {
	if (i < 0) return;
	auto& s = S();
	s.gpu[i].done_ns = NowNs();
	s.gpu[i].bucket  = 0xff;
	s.gpu[i].state.store(2, std::memory_order_release);
}
// Lee sin esperar las entradas completas, en orden.
inline void GpuPoll() {
	auto& s = S();
	if (!s.gpu_ok) return;
	const int64_t now = NowNs();
	while (s.gpu_read != s.gpu_next) {
		const uint32_t i = s.gpu_read % GpuN;
		auto&          e = s.gpu[i];
		if (e.state.load(std::memory_order_acquire) != 2) break;
		uint64_t       r[6] {};
		const VkResult res = s.get(s.device, s.pool, i * 3, 3, sizeof(r), r, sizeof(uint64_t) * 2,
		                           VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
		const bool ready = (res == VK_SUCCESS || res == VK_NOT_READY) && r[1] != 0 && r[3] != 0 && r[5] != 0;
		if (!ready) {
			if (now - e.done_ns < 2'000'000'000ll) break; // (aun en la GPU)
			++s.gpu_perdidas;
		} else if (e.bucket < Buckets) {
			const uint64_t top = r[0] & s.mask, b0 = r[2] & s.mask, b1 = r[4] & s.mask;
			const double   delante = static_cast<double>((b0 - top) & s.mask) * s.period / 1e6;
			const double   cull    = static_cast<double>((b1 - b0) & s.mask) * s.period / 1e6;
			if (delante < 100.0 && cull < 100.0) {
				auto& a = s.acc[e.bucket];
				++a.gpu_n;
				a.gpu_delante += delante, a.gpu_cull += cull;
				a.gpu_delante_max = std::max(a.gpu_delante_max, delante);
				a.gpu_cull_max    = std::max(a.gpu_cull_max, cull);
			}
		}
		s.reset(s.device, s.pool, i * 3, 3);
		e.state.store(0, std::memory_order_release);
		++s.gpu_read;
	}
}

// Hilo de render: el cull `serial` (cola 0, fotograma `epoch`) acaba de escribir su etiqueta (traducido entero).
// Devuelve su indice dentro del fotograma (para la GPU).
inline uint32_t CullDone(uint64_t serial, uint64_t epoch, int64_t enqueue_ns, uint32_t waits) {
	auto& s = S();
	if (epoch != s.last_epoch) s.last_epoch = epoch, s.index_in_frame = 0;
	const uint32_t idx = std::min(s.index_in_frame++, Buckets - 1);
	const int64_t  now = NowNs();
	if (enqueue_ns <= 0 || now <= enqueue_ns || now - enqueue_ns > 200'000'000ll) return idx;
	// El primer trozo del cull (empieza) y los suyos.
	int64_t  first = now;
	double   propio = 0;
	uint64_t cortes = 0;
	bool     bloqueo = false;
	for (uint32_t k = 1; k <= RingN && k <= s.head; ++k) {
		const Slice& x = s.ring[(s.head - k) % RingN];
		if (x.e < enqueue_ns) break;
		if (x.queue == 0 && x.serial == serial) {
			first = std::min(first, x.b);
			propio += static_cast<double>(x.e - x.b) / 1e6;
			++cortes;
			bloqueo |= x.blocked;
		}
	}
	auto& a = s.acc[idx];
	++a.n;
	a.total += static_cast<double>(now - enqueue_ns) / 1e6;
	a.propio += propio;
	a.bloqueado += std::max(0.0, static_cast<double>(now - first) / 1e6 - propio);
	a.cortes += cortes;
	a.waits += waits;
	if (bloqueo) ++a.con_bloqueo;
	// Antes de empezar: [enqueue, first).
	double   prev = 0, same = 0, otro_cull = 0, acb = 0, otro = 0, dentro = 0;
	uint64_t last_serial_prev = ~uint64_t {0}, last_serial_same = ~uint64_t {0};
	for (uint32_t k = 1; k <= RingN && k <= s.head; ++k) {
		const Slice& x = s.ring[(s.head - k) % RingN];
		if (x.e <= enqueue_ns) break;
		if (x.b >= first) continue;
		const double d = static_cast<double>(std::min(x.e, first) - std::max(x.b, enqueue_ns)) / 1e6;
		if (d <= 0) continue;
		dentro += d;
		switch (x.cat) {
		case CDcb:
			if (x.epoch < epoch) {
				prev += d;
				if (x.serial != last_serial_prev) ++a.dcb_prev, last_serial_prev = x.serial;
			} else {
				same += d;
				if (x.serial != last_serial_same) ++a.dcb_same, last_serial_same = x.serial;
			}
			break;
		case CCullOtro: otro_cull += d; break;
		case CAcb: acb += d; break;
		default: otro += d; break;
		}
	}
	a.ahead_prev += prev, a.ahead_same += same, a.cull_otro += otro_cull, a.acb += acb, a.otro += otro;
	a.fuera += std::max(0.0, static_cast<double>(first - enqueue_ns) / 1e6 - dentro);
	return idx;
}

inline void MaybeReport() {
	auto&         s   = S();
	const int64_t now = NowNs();
	GpuPoll();
	if (s.last_report == 0) {
		s.last_report = now;
		return;
	}
	if (now - s.last_report < 5'000'000'000ll) return;
	s.last_report = now;
	for (uint32_t b = 0; b < Buckets; ++b) {
		auto& a = s.acc[b];
		if (a.n == 0) continue;
		const double n = static_cast<double>(a.n);
		const double g = a.gpu_n != 0 ? static_cast<double>(a.gpu_n) : 1.0;
		std::printf("[cola1] cull %u del fotograma: %llu | en cola -> etiqueta %.3f ms = ANTES DE EMPEZAR: DCB del fotograma anterior "
		            "%.3f ms (%.1f DCB), DCB del mismo fotograma %.3f ms (%.1f DCB), otros culls %.3f, colas de computo %.3f, "
		            "flip/otros %.3f, fuera de Process %.3f | DESDE QUE EMPIEZA: su traduccion %.3f ms, bloqueado %.3f ms "
		            "(%.1f trozos, %.1f WAIT_REG_MEM en la DCB, %.0f%% con bloqueo) | GPU (%llu): trabajo delante %.3f ms "
		            "(max %.3f), cull en la GPU %.3f ms (max %.3f)\n",
		            b, static_cast<unsigned long long>(a.n), a.total / n, a.ahead_prev / n, static_cast<double>(a.dcb_prev) / n,
		            a.ahead_same / n, static_cast<double>(a.dcb_same) / n, a.cull_otro / n, a.acb / n, a.otro / n, a.fuera / n,
		            a.propio / n, a.bloqueado / n, static_cast<double>(a.cortes) / n, static_cast<double>(a.waits) / n,
		            100.0 * static_cast<double>(a.con_bloqueo) / n, static_cast<unsigned long long>(a.gpu_n),
		            a.gpu_delante / g, a.gpu_delante_max, a.gpu_cull / g, a.gpu_cull_max);
		a = Acc {};
	}
	if (s.gpu_sin_hueco != 0 || s.gpu_perdidas != 0)
		std::printf("[cola1] marcas sin hueco %llu, perdidas %llu\n", static_cast<unsigned long long>(s.gpu_sin_hueco),
		            static_cast<unsigned long long>(s.gpu_perdidas));
	s.gpu_sin_hueco = s.gpu_perdidas = 0;
	std::fflush(stdout);
}

} // namespace Cola1
