#pragma once
// (precarga) KYTY_PRECARGA=1 (apagado por defecto; solo Windows): un hilo en el HERMANO SMT del render (el nucleo que
// NUCLEO deja para el render solo) va por delante del cursor PM4 del render y hace las lecturas de memoria del juego que
// el render hara al evaluar las tablas SRT de los proximos draws y dispatches (nivel a nivel, como TableEvaluate), y
// precarga la linea de la entrada de V# que TableBlocks mirara: cuando el render llega, estan en la L1/L2/TLB que los dos
// hilos del nucleo comparten. (El callejon "helper-thread prefetch -9 %" era otro nucleo: no llena la L2 de este.)
// Medido sin TECHO (KYTY_MEDIR_FASES, log 20261130-081614-881): evaluar 1.97 + 0.63 ms/fot, bloques 1.8 + 1.0.
// BLINDAJE (no cambia nada de lo que hace el render):
//  - Toda lectura de memoria del juego por Common::GuardedCopy: una pagina sin acceso (vigilada), desmapeada o de guarda
//    acaba la copia sin falta (hostException.cpp la reanuda ANTES del manejador de faltas del juego: ni lectura de vuelta
//    ni cambio del rastreador). Antes, el bitmap de granulos con vigilancia de lectura (el de NativeXprReader): esas paginas
//    no se leen. El ultimo nivel solo con prefetch (nunca falla).
//  - Lo leido solo sirve para direcciones que precargar: un valor viejo o falso da una copia corta o un prefetch inutil.
//  - El hilo no escribe nada que el render lea ni llama a ninguna cache del emulador: usa copias INMUTABLES de las formas
//    empaquetadas que el render publica (borradas solo cuando la epoca del hilo paso dos veces) y una foto de los registros
//    SH que el render escribe cuando el hilo la pide (seqlock).
//  - Nunca mas de Lead draws por delante (luego _mm_pause, que cede el nucleo al render); duerme si el render no traduce.
//  - Sin hermano SMT (NUCLEO apagado o sin SMT) o con KYTY_RENDER_CPUS: no arranca.
// KYTY_PRECARGA_ALTERNA=1: 10 s encendido / 10 s apagado ("[precarga] ALTERNA: ..."); [medir-fases] separa las ventanas.
// Linea [precarga] por ventana: draws/dispatches precargados, lecturas, copias cortas, saltadas por vigilancia, resincros.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "common/guardedCopy.h"
#include "local/local-platform.h"
#include "local/medir-fases.h"
#include "local/nucleo.h"

namespace Precarga {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
#if defined(_WIN32)
		const char* v  = std::getenv("KYTY_PRECARGA");
		const bool  is = v != nullptr && v[0] == '1';
#else
		const bool is = false; // (GuardedCopy va por /proc/self/mem en Linux: una llamada al sistema por lectura)
#endif
		const char* a = std::getenv("KYTY_PRECARGA_ALTERNA");
		std::printf("[precarga] KYTY_PRECARGA=%d (%s)%s\n", is ? 1 : 0,
		            is ? "encendido: hilo de precarga en el hermano SMT del render" : "apagado",
		            is && a != nullptr && a[0] == '1' ? ", KYTY_PRECARGA_ALTERNA=1: 10 s encendido / 10 s apagado" : "");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

// ---- Formas publicadas (inmutables) ----
struct PRun {
	uint16_t address[3] {};
	int32_t  immediate = 0;
	uint16_t first = 0, count = 0;
};
struct Stage {
	std::vector<PRun>     runs;
	std::vector<uint16_t> level_ends, buffer_words;
	std::vector<uint32_t> constants;
	uint32_t              slots = 0;
};
struct Form {
	uint64_t vs = 0, ps = 0;
	uint32_t stages = 0;
	Stage    st[2];
};
constexpr uint32_t FormSlots = 16384; // (direct-mapped: ~1200 pairs a frame)
inline std::atomic<const Form*> g_forms[FormSlots] {};
[[nodiscard]] inline uint32_t SlotOf(uint64_t vs, uint64_t ps) {
	return static_cast<uint32_t>(((vs ^ (ps * 0x9e3779b97f4a7c15ull)) * 0xff51afd7ed558ccdull) >> 50u) & (FormSlots - 1);
}

// Lo que el render deja una vez (punteros que viven todo el proceso).
inline std::atomic<const std::atomic<uint64_t>*> g_granules {nullptr};
inline std::atomic<const uint8_t*>               g_resolved {nullptr}; // base de TableXpr::resolved (64 B por entrada)
inline std::atomic<uint64_t>                     g_resolved_mask {0};
inline uint64_t (*g_hash)(const void*, size_t) = nullptr; // XXH3_64bits (puesto por el render antes de arrancar)
constexpr uint64_t TrackerSize = uint64_t {1} << 40u;     // (TRACKER_ADDRESS_SIZE)
constexpr uint32_t GranuleBits = 16;                      // (PageManager::READ_GRANULE_BITS)

// ---- Estado del render y del hilo ----
inline std::atomic<bool> g_active {false};   // la ventana encendida (el render la pone en OnFlip)
struct alignas(64) Cursor {
	std::atomic<const uint32_t*> at {nullptr};
	std::atomic<uint32_t>        rem {0};
	std::atomic<uint64_t>        seq {0};
};
inline Cursor g_cursor;
inline std::atomic<bool> g_want {false}; // el hilo pide una foto de los registros
struct alignas(64) Snapshot {
	std::atomic<uint64_t> ver {0}; // impar: escribiendose
	uint32_t              gs[32] {}, ps[32] {}, cs[32] {};
	uint64_t              es_addr = 0, ps_addr = 0, cs_addr = 0;
	const uint32_t*       at  = nullptr;
	uint32_t              rem = 0;
	uint64_t              seq = 0;
};
inline Snapshot g_snap;
struct alignas(64) Counters {
	std::atomic<uint64_t> draws {0}, dispatches {0}, reads {0}, short_reads {0}, watched {0}, resyncs {0}, no_form {0},
	    epoch {0};
};
inline Counters g_c;

// Render: un draw o dispatch en `packet` (quedan `remaining` dwords en su buffer). True: el hilo pide la foto ahora
// (el render llama a WriteSnapshot). Apagado: una carga.
[[nodiscard]] inline bool Note(const uint32_t* packet, uint32_t remaining) {
	if (!On() || !g_active.load(std::memory_order_relaxed)) return false;
	static thread_local uint64_t seq = 0, last_snap = 0;
	++seq;
	g_cursor.at.store(packet, std::memory_order_relaxed);
	g_cursor.rem.store(remaining, std::memory_order_relaxed);
	g_cursor.seq.store(seq, std::memory_order_release);
	if (!g_want.load(std::memory_order_relaxed) || seq - last_snap < 8) return false;
	last_snap = seq;
	return true;
}
inline void WriteSnapshot(const uint32_t* gs, const uint32_t* ps, const uint32_t* cs, uint64_t es_addr, uint64_t ps_addr,
                          uint64_t cs_addr, const uint32_t* packet, uint32_t remaining) {
	auto&          s = g_snap;
	const uint64_t v = s.ver.load(std::memory_order_relaxed);
	s.ver.store(v + 1, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	std::memcpy(s.gs, gs, sizeof(s.gs));
	std::memcpy(s.ps, ps, sizeof(s.ps));
	std::memcpy(s.cs, cs, sizeof(s.cs));
	s.es_addr = es_addr, s.ps_addr = ps_addr, s.cs_addr = cs_addr;
	s.at = packet, s.rem = remaining;
	s.seq = g_cursor.seq.load(std::memory_order_relaxed);
	s.ver.store(v + 2, std::memory_order_release);
	g_want.store(false, std::memory_order_relaxed);
}

// ---- El hilo ----
class Worker {
public:
	void Run() {
		LocalPlatform::SetThreadName("Kyty.Precarga");
		LocalPlatform::MakeBackgroundThread(nullptr);
		(void)LocalPlatform::SetCurrentThreadMask(m_mask);
		(void)LocalPlatform::SetCurrentThreadCpus(m_mask);
		for (;;) {
			g_c.epoch.fetch_add(1, std::memory_order_release);
			if (!g_active.load(std::memory_order_relaxed)) {
				m_have = false;
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
				continue;
			}
			if (!m_have && !Sync()) continue;
			Step();
		}
	}
	uint64_t m_mask = 0;

private:
	static constexpr uint32_t Lead = 24, Window = 256;
	uint32_t        m_regs[0x300] {};
	const uint32_t* m_pos = nullptr;
	const uint32_t* m_end = nullptr;
	uint64_t        m_base = 0, m_done = 0;
	bool            m_have = false;
	uint32_t        m_win[Window] {};
	const uint32_t* m_win_at = nullptr;
	uint32_t        m_win_n  = 0;
	uint32_t        m_slots[2][4096] {};

	bool Sync() {
		g_want.store(true, std::memory_order_relaxed);
		const uint64_t v0 = g_snap.ver.load(std::memory_order_acquire);
		for (uint32_t i = 0; i < 4096; ++i) {
			const uint64_t v = g_snap.ver.load(std::memory_order_acquire);
			if (v != v0 && (v & 1u) == 0) break;
			if (!g_active.load(std::memory_order_relaxed)) return false;
			_mm_pause();
			if ((i & 255u) == 255u) std::this_thread::yield();
		}
		auto&          s = g_snap;
		const uint64_t v = s.ver.load(std::memory_order_acquire);
		if (v == v0 || (v & 1u) != 0) return false;
		uint32_t gs[32], ps[32], cs[32];
		std::memcpy(gs, s.gs, sizeof(gs));
		std::memcpy(ps, s.ps, sizeof(ps));
		std::memcpy(cs, s.cs, sizeof(cs));
		const uint64_t  es_addr = s.es_addr, ps_addr = s.ps_addr, cs_addr = s.cs_addr, seq = s.seq;
		const uint32_t* at      = s.at;
		const uint32_t  rem     = s.rem;
		std::atomic_thread_fence(std::memory_order_acquire);
		if (s.ver.load(std::memory_order_relaxed) != v || at == nullptr) return false; // (torn: again)
		std::memcpy(m_regs + 0x8C, gs, sizeof(gs));  // SPI_SHADER_USER_DATA_GS_0..31
		std::memcpy(m_regs + 0x0C, ps, sizeof(ps));  // SPI_SHADER_USER_DATA_PS_0..31
		std::memcpy(m_regs + 0x240, cs, 16 * 4);     // COMPUTE_USER_DATA_0..15
		m_regs[0xC8]  = static_cast<uint32_t>(es_addr >> 8u), m_regs[0xC9] = static_cast<uint32_t>(es_addr >> 40u);
		m_regs[0x08]  = static_cast<uint32_t>(ps_addr >> 8u), m_regs[0x09] = static_cast<uint32_t>(ps_addr >> 40u);
		m_regs[0x20C] = static_cast<uint32_t>(cs_addr >> 8u), m_regs[0x20D] = static_cast<uint32_t>(cs_addr >> 40u);
		m_pos = at, m_end = at + rem, m_base = seq, m_done = 0, m_win_n = 0;
		m_have = true;
		g_c.resyncs.fetch_add(1, std::memory_order_relaxed);
		// (The packet at `at` is the render's current one: skipped.)
		uint32_t header = 0;
		if (!Load(m_pos, 1, &header) || (header >> 30u) != 3u) return m_have = false, false;
		m_pos += (((header >> 16u) & 0x3fffu) + 2u);
		return true;
	}
	// `count` dwords at `at` (through the window).
	bool Load(const uint32_t* at, uint32_t count, uint32_t* out) {
		if (count > Window) return false;
		if (m_win_n == 0 || at < m_win_at || at + count > m_win_at + m_win_n) {
			const uint32_t n    = static_cast<uint32_t>(std::min<uint64_t>(Window, static_cast<uint64_t>(m_end - at)));
			const uint64_t left = Common::GuardedCopy(m_win, at, uint64_t {n} * 4u);
			m_win_at            = at;
			m_win_n             = n - static_cast<uint32_t>((left + 3u) / 4u);
			if (count > m_win_n) return false;
		}
		std::memcpy(out, m_win + (at - m_win_at), count * 4u);
		return true;
	}
	void Step() {
		const uint64_t rendered = g_cursor.seq.load(std::memory_order_acquire) - m_base;
		if (m_done < rendered) { // (the render passed it: from where it is)
			m_have = false;
			return;
		}
		if (m_done - rendered >= Lead || m_pos >= m_end) {
			for (int i = 0; i < 32; ++i) _mm_pause();
			return;
		}
		uint32_t header = 0;
		if (!Load(m_pos, 1, &header)) return void(m_have = false);
		if (header == 0x80000000u || (header >> 30u) == 2u) {
			++m_pos;
			return;
		}
		if ((header >> 30u) != 3u) return void(m_have = false);
		const uint32_t len = ((header >> 16u) & 0x3fffu) + 2u, op = (header >> 8u) & 0xffu;
		if (m_pos + len > m_end) return void(m_have = false);
		uint32_t p[64];
		switch (op) {
			case 0x76: // SET_SH_REG
				if (len <= 64 && Load(m_pos, len, p))
					for (uint32_t i = 2; i < len; ++i)
						if (p[1] + i - 2 < 0x300) m_regs[p[1] + i - 2] = p[i];
				break;
			case 0x63: // SET_SH_REG_INDIRECT
				if (len == 5 && Load(m_pos, 5, p)) {
					const auto*    block = reinterpret_cast<const uint32_t*>((uint64_t {p[1]} & 0xfffffffcu) | (uint64_t {p[2]} << 32u));
					const uint32_t n     = std::min<uint32_t>(p[4] & 0x3fffu, 64);
					uint32_t       pairs[128];
					const uint64_t left  = n != 0 ? Common::GuardedCopy(pairs, block, uint64_t {n} * 8u) : 0;
					if (left == 0)
						for (uint32_t i = 0; i < n; ++i)
							if (const uint32_t r = pairs[2 * i] & ~0x70000000u; r < 0x300) m_regs[r] = pairs[2 * i + 1];
				}
				break;
			case 0x24: case 0x25: case 0x27: case 0x2C: case 0x2D: case 0x35: case 0x38: // draws
				Prepare((uint64_t {m_regs[0xC8]} << 8u) | (uint64_t {m_regs[0xC9] & 0xffu} << 40u),
				        (uint64_t {m_regs[0x08]} << 8u) | (uint64_t {m_regs[0x09] & 0xffu} << 40u), m_regs + 0x8C, m_regs + 0x0C);
				++m_done;
				g_c.draws.fetch_add(1, std::memory_order_relaxed);
				break;
			case 0x15: case 0x16: // dispatches
				Prepare((uint64_t {m_regs[0x20C]} << 8u) | (uint64_t {m_regs[0x20D] & 0xffu} << 40u), 0, m_regs + 0x240, nullptr);
				++m_done;
				g_c.dispatches.fetch_add(1, std::memory_order_relaxed);
				break;
			case 0x3F: case 0x33: // INDIRECT_BUFFER: not followed (the render's next Note says where it is)
				m_pos = m_end;
				return;
			default: break;
		}
		m_pos += len;
	}
	void Prepare(uint64_t vs, uint64_t ps, const uint32_t* ud0, const uint32_t* ud1) {
		const Form* form = g_forms[SlotOf(vs, ps)].load(std::memory_order_acquire);
		if (form == nullptr || form->vs != vs || form->ps != ps) {
			g_c.no_form.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		const auto* granules = g_granules.load(std::memory_order_relaxed);
		const auto* resolved = g_resolved.load(std::memory_order_relaxed);
		const uint64_t mask  = g_resolved_mask.load(std::memory_order_relaxed);
		uint32_t    zero[64] {};
		uint64_t    reads = 0, shorts = 0, watched = 0;
		for (uint32_t st = 0; st < form->stages && st < 2; ++st) {
			const Stage&    s     = form->st[st];
			uint32_t* const slots = m_slots[st];
			const uint32_t* ud    = st == 0 ? ud0 : ud1;
			if (ud == nullptr) ud = zero;
			if (s.slots > 4096) continue;
			const auto get = [&](uint16_t operand) -> uint32_t {
				const uint32_t i = operand & 0x3fffu;
				switch (operand >> 14u) {
					case 0: return i < 32 ? ud[i] : 0u;
					case 1: return i < s.slots ? slots[i] : 0u;
					case 2: return i < s.constants.size() ? s.constants[i] : 0u;
					default: return 0u;
				}
			};
			uint32_t begin = 0;
			for (size_t level = 0; level < s.level_ends.size(); ++level) {
				const uint32_t end  = std::min<uint32_t>(s.level_ends[level], static_cast<uint32_t>(s.runs.size()));
				const bool     last = level + 1 == s.level_ends.size();
				for (uint32_t i = begin; i < end; ++i) {
					const PRun&    r       = s.runs[i];
					const uint64_t address = ((uint64_t {get(r.address[0])} | uint64_t {get(r.address[1])} << 32u) & 0x0000fffffffffffcull) +
					                         (get(r.address[2]) & ~3u) + static_cast<uint64_t>(int64_t {r.immediate});
					const uint64_t bytes = uint64_t {r.count} * 4u;
					if (r.first + r.count > s.slots || address == 0) continue;
					if (last) {
						for (uint64_t line = address & ~63ull; line < address + bytes && line < address + 512; line += 64)
							__builtin_prefetch(reinterpret_cast<const void*>(line));
						continue;
					}
					const uint64_t granule = address >> GranuleBits;
					if (granules == nullptr || address >= TrackerSize ||
					    ((granules[granule / 64u].load(std::memory_order_relaxed) >> (granule % 64u)) & 1u) != 0) {
						std::memset(slots + r.first, 0, bytes);
						++watched;
						continue;
					}
					++reads;
					if (Common::GuardedCopy(slots + r.first, reinterpret_cast<const void*>(address), bytes) != 0) {
						std::memset(slots + r.first, 0, bytes);
						++shorts;
					}
				}
				begin = end;
			}
			// The V#s' entries TableBlocks will look at (TableGather hashes the same 4 words).
			if (resolved != nullptr && g_hash != nullptr)
				for (size_t i = 0; i + 4 <= s.buffer_words.size(); i += 4) {
					const uint32_t words[4] {get(s.buffer_words[i]), get(s.buffer_words[i + 1]), get(s.buffer_words[i + 2]),
					                         get(s.buffer_words[i + 3])};
					__builtin_prefetch(resolved + (g_hash(words, sizeof(words)) & mask) * 64u);
				}
		}
		g_c.reads.fetch_add(reads, std::memory_order_relaxed);
		g_c.short_reads.fetch_add(shorts, std::memory_order_relaxed);
		g_c.watched.fetch_add(watched, std::memory_order_relaxed);
	}
};

// ---- Publicacion (render) ----
struct Retired {
	const Form* form  = nullptr;
	uint64_t    epoch = 0;
};
inline std::vector<Retired>& RetiredList() {
	static std::vector<Retired> list; // (hilo de render solo)
	return list;
}
inline void Publish(std::unique_ptr<Form> fresh) {
	const uint32_t slot = SlotOf(fresh->vs, fresh->ps);
	const Form*    old  = g_forms[slot].exchange(fresh.release(), std::memory_order_acq_rel);
	if (old != nullptr) RetiredList().push_back({old, g_c.epoch.load(std::memory_order_acquire)});
}

struct Start {
	bool                    tried = false, running = false;
	std::unique_ptr<Worker> worker;
	std::chrono::steady_clock::time_point t0 {}, window {};
	uint64_t last[6] {};
};
inline Start g_start;

// Cada flip, hilo de render. Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	auto&      s   = g_start;
	const auto now = std::chrono::steady_clock::now();
	if (!s.tried) {
		s.tried = true;
		s.t0 = s.window = now;
		const auto& n  = Nucleo::g_state;
		const char* pin = std::getenv("KYTY_RENDER_CPUS");
		uint64_t    sib = n.usable && n.render >= 0 ? n.core & ~(uint64_t {1} << n.render) : 0;
		if (pin != nullptr && *pin != '\0') sib = 0;
		if (sib == 0 || g_hash == nullptr) {
			std::printf("[precarga] no arranca: %s\n", sib == 0 ? "sin hermano SMT libre (NUCLEO apagado, sin SMT o KYTY_RENDER_CPUS)"
			                                                     : "las tablas no estan listas");
			std::fflush(stdout);
			if (g_hash == nullptr) s.tried = false; // (otra vez en el proximo flip)
			return;
		}
		s.worker         = std::make_unique<Worker>();
		s.worker->m_mask = sib;
		std::thread([w = s.worker.get()] { w->Run(); }).detach(); // (vive todo el proceso)
		s.running = true;
		std::printf("[precarga] hilo en el hermano SMT del render: CPU 0x%llx\n", static_cast<unsigned long long>(sib));
		std::fflush(stdout);
	}
	if (!s.running) return;
	static const bool alterna = [] {
		const char* a = std::getenv("KYTY_PRECARGA_ALTERNA");
		return a != nullptr && a[0] == '1';
	}();
	const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now - s.t0).count();
	const bool want = !alterna || ((secs / 10) % 2) == 0;
	if (alterna) MedirFases::g_bda_side.store(want ? 1 : 0, std::memory_order_relaxed);
	const bool line = !alterna && std::chrono::duration<double>(now - s.window).count() >= 10.0; // (sin alterna: cada 10 s)
	if (want != g_active.load(std::memory_order_relaxed) || line) {
		// La ventana que termina.
		const double wall = std::chrono::duration<double>(now - s.window).count();
		const uint64_t v[6] {g_c.draws.load(), g_c.dispatches.load(), g_c.reads.load(), g_c.short_reads.load(),
		                     g_c.watched.load(), g_c.resyncs.load()};
		const uint64_t nf = g_c.no_form.exchange(0);
		if (g_active.load(std::memory_order_relaxed) && wall > 0)
			std::printf("[precarga] ventana ENCENDIDO %.0f s: draws %.0f/s dispatches %.0f/s sin forma %.0f/s | lecturas %.0f/s, "
			            "cortas %.0f/s, saltadas por vigilancia %.0f/s | resincros %.0f/s\n",
			            wall, (v[0] - s.last[0]) / wall, (v[1] - s.last[1]) / wall, nf / wall, (v[2] - s.last[2]) / wall,
			            (v[3] - s.last[3]) / wall, (v[4] - s.last[4]) / wall, (v[5] - s.last[5]) / wall);
		std::copy(v, v + 6, s.last);
		s.window = now;
		if (want != g_active.load(std::memory_order_relaxed)) {
			g_active.store(want, std::memory_order_relaxed);
			std::printf("[precarga] ALTERNA: %s (segundo %lld)\n", want ? "ENCENDIDO" : "APAGADO", static_cast<long long>(secs));
		}
		std::fflush(stdout);
	}
	// Formas viejas: fuera cuando la epoca del hilo paso dos veces desde que se retiraron.
	auto&          list  = RetiredList();
	const uint64_t epoch = g_c.epoch.load(std::memory_order_acquire);
	std::erase_if(list, [&](const Retired& r) {
		if (epoch < r.epoch + 2) return false;
		delete r.form;
		return true;
	});
}

} // namespace Precarga
