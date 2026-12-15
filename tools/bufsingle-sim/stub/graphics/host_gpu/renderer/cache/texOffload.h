#pragma once
// Stub de texOffload para el arnes de [buf-single]: banderas por hilo y el RCU de lecturas limpias (copia literal de
// CleanReadScope / WaitCleanReaders de texOffload.cpp, con m_on = BufSingle encendido).
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>
namespace Libs { bool TexOffloadAmprBusy(uint64_t vaddr, uint64_t size, int* why); }
namespace Libs::Graphics::TexOffload {
inline thread_local bool t_restoring  = false;
inline thread_local bool t_helper     = false;
inline thread_local bool t_no_restore = false;
inline bool              Overlaps(uint64_t, uint64_t) noexcept { return false; }
inline uint64_t          Generation() noexcept { return 0; }
inline std::atomic<uint64_t>                g_clean_epoch {0};
inline std::array<std::atomic<uint64_t>, 2> g_clean_active {};
class CleanReadScope {
public:
	CleanReadScope() noexcept {
		for (;;) {
			const uint64_t epoch = g_clean_epoch.load(std::memory_order_seq_cst);
			m_parity             = static_cast<uint32_t>(epoch & 1u);
			g_clean_active[m_parity].fetch_add(1, std::memory_order_seq_cst);
			if (g_clean_epoch.load(std::memory_order_seq_cst) == epoch) {
				return;
			}
			g_clean_active[m_parity].fetch_sub(1, std::memory_order_seq_cst);
		}
	}
	~CleanReadScope() { g_clean_active[m_parity].fetch_sub(1, std::memory_order_seq_cst); }
	CleanReadScope(const CleanReadScope&)            = delete;
	CleanReadScope& operator=(const CleanReadScope&) = delete;

private:
	uint32_t m_parity = 0;
};
#ifdef OLD_DELEGATE
inline void WaitCleanReaders() {} // codigo anterior: el trabajador de buf-single no esperaba a nadie
#else
inline void WaitCleanReaders() {
	const uint64_t old    = g_clean_epoch.fetch_add(1, std::memory_order_seq_cst);
	auto&          active = g_clean_active[old & 1u];
	for (uint32_t spin = 0; active.load(std::memory_order_seq_cst) != 0; spin++) {
		if (spin < 64) {
			std::this_thread::yield();
		} else {
			std::this_thread::sleep_for(std::chrono::microseconds(50));
		}
	}
}
#endif
} // namespace Libs::Graphics::TexOffload
