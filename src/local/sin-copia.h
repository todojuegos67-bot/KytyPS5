#pragma once
// (SIN-COPIA) KYTY_SIN_COPIA=1 (APAGADO por defecto; se lee una vez al arrancar: todo o nada, sin A/B en la partida).
// La copia en la RAM del juego de los render targets / profundidad / storage de las arenas RT, cuyo contenido de verdad vive
// solo en la VRAM, se suelta (MEM_RESET en su direccion del juego: sin disco, sin almacen, sin copia nueva en VRAM).
//
// Ghidra 01.007.000 (proyecto ELF, VA del juego):
//  - 0x91c680 RenderTargetManager::InitSharedMemory (llamada desde 0x90b27e, PS5CRenderDisplay): crea "RTSharedAllocator"
//    y "RTPersistAllocator" (vtable 0x25afdf0) y reserva cada arena ENTERA de una vez (0x801d00 RequestVirtualPages, 64 KiB
//    de alineado; 0x806b30 la mapea para la GPU). No escribe sus bytes.
//  - 0x915990 (vtable +0xa8, Allocate): reparto lineal desde los dos extremos (+0xa8/+0xb0) con espera por cerrojo; devuelve
//    base + desplazamiento. NO lee ni escribe los bytes de la arena.
//  - 0x915930 (vtable +0x20, Reset): solo vuelve los cursores (+0xb0 = +0x90, +0xa0/+0xa8 = 0). Sin memset.
//  - 0x915970 (vtable +0x38): solo compara si una direccion cae dentro (+0x88, +0x90).
//  Ninguna funcion del asignador toca el contenido: la memoria de la arena es de la GPU (los RT se pintan antes de leerse).
//
// Que hace (encima de KYTY_RT_NATIVO=1 y KYTY_GPUNAT_RT_RAM=1, que pone por defecto si no estan puestas):
//  - Hilo de render (cada 120 flips): las imagenes RT-nativas vivas, escritas por la GPU (IsGpuModified), sin otra imagen
//    no nativa encima, sin descarga pendiente, sin offload, sin textura nativa y sin bytes de bufer de la GPU ni de la CPU
//    sucios encima, se publican como rangos (paginas enteras). Solo recoger: nada de VirtualProtect ni MEM_RESET aqui.
//  - Hilo "Kyty.SinCopia" (prioridad minima): mira cuales de esas paginas estan en RAM (QueryWorkingSetEx) y suelta solo
//    esas, de 1 MiB en 1 MiB (NativeOffloadDrop). Cualquier descarga de la cache de una imagen de las arenas (expulsion,
//    alias, lectura: DownloadImageData) sube la epoca; si cambia, la pasada se abandona (esos bytes descargados pueden
//    hacer falta para volver a subir la imagen) y se rehace con la siguiente publicacion.
//  - Linea "[sin-copia]" cada 5 s: GB soltados, GB que siguen en RAM y por que, vueltas a RAM (re-traidas) y coste en ms.
// Sin fallo-y-traer: la CPU del juego no toca esos bytes (arriba); un toque leeria ceros como en la RAM recien reservada.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#endif

namespace Libs::LibKernel::Memory {
uint64_t NativeOffloadDrop(uint64_t vaddr, uint64_t size, uint64_t* refused);
}

namespace SinCopia {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SIN_COPIA");
		return v != nullptr && v[0] == '1'; // (mem28) como el 28/11 (99125876c): APAGADO por defecto, =1 lo enciende. Antes: (06/12) ENCENDIDO por defecto (log 20261206-210120-307: 0.45 GB de RAM soltados, sin fallos); =0 apaga
	}();
	return on;
}

struct State {
	std::mutex                                 mutex;
	std::condition_variable                    cv;
	std::vector<std::pair<uint64_t, uint64_t>> ranges; // ultima publicacion [b, e), paginas enteras
	uint64_t                                   ranges_epoch = 0;
	bool                                       fresh        = false;
	bool                                       started      = false;
	std::atomic<uint64_t>                      epoch {0}; // descargas de imagenes de las arenas
	// Hilo de render
	std::atomic<uint64_t> pub_count {0}, pub_us {0}, pub_us_max {0}, pub_bytes {0}, pub_images {0}, pub_skipped {0};
	// Hilo SinCopia
	std::atomic<uint64_t> dropped_total {0}, refused_total {0}, back_total {0}, abandoned {0}, races {0}, drop_us {0}, chunk_us_max {0};
	std::atomic<uint64_t> out_now {0}, covered_now {0}, resident_before {0}, resident_after {0}, back_window {0}, passes {0};
};
inline State& Get() {
	static State s;
	return s;
}

// Las ultimas descargas de imagenes de las arenas, para que una descarga solo
// anule los trozos que pisa y no la pasada entera.
constexpr uint64_t RingN = 512;
struct RingEntry {
	std::atomic<uint64_t> epoch {0}, b {0}, e {0};
};
inline RingEntry* Ring() {
	static RingEntry r[RingN];
	return r;
}
// Hilo de render, en cada descarga de una imagen de las arenas RT: [b, e) de la RAM del juego que la descarga escribira.
inline void BumpEpoch(uint64_t b, uint64_t e) {
	// (cualquier hilo: la epoca se sube primero; mientras la entrada no lleva su numero el lector la toma como desbordada,
	// es decir, no suelta nada de esa pasada)
	auto&          s   = Get();
	const uint64_t n   = s.epoch.fetch_add(1, std::memory_order_acq_rel) + 1;
	auto&          ent = Ring()[n % RingN];
	ent.epoch.store(0, std::memory_order_release);
	ent.b.store(b, std::memory_order_relaxed);
	ent.e.store(e, std::memory_order_relaxed);
	ent.epoch.store(n, std::memory_order_release);
}
// Hilo SinCopia: si alguna descarga posterior a `since` pisa [b, e) (o no se puede saber: anillo desbordado), true.
inline bool DownloadedSince(uint64_t since, uint64_t b, uint64_t e) {
	const uint64_t now = Get().epoch.load(std::memory_order_acquire);
	if (now == since) return false;
	if (now - since >= RingN - 8) return true;
	for (uint64_t n = since + 1; n <= now; n++) {
		const auto& ent = Ring()[n % RingN];
		if (ent.epoch.load(std::memory_order_acquire) != n) return true;
		const uint64_t eb = ent.b.load(std::memory_order_relaxed), ee = ent.e.load(std::memory_order_relaxed);
		if (ent.epoch.load(std::memory_order_acquire) != n) return true;
		if (eb < e && ee > b) return true;
	}
	return false;
}

#if defined(_WIN32)
inline void Line(uint64_t window_us) {
	auto&            s   = Get();
	constexpr double GiB = 1024.0 * 1024.0 * 1024.0;
	static uint64_t  last_back = 0, last_drop_us = 0, last_pub_us = 0, last_pub = 0;
	const uint64_t   back      = s.back_total.load(std::memory_order_relaxed);
	const uint64_t   drop_us   = s.drop_us.load(std::memory_order_relaxed);
	const uint64_t   pub_us    = s.pub_us.load(std::memory_order_relaxed);
	const uint64_t   pub       = s.pub_count.load(std::memory_order_relaxed);
	const double     secs      = window_us != 0 ? static_cast<double>(window_us) / 1e6 : 5.0;
	const uint64_t   covered   = s.covered_now.load(std::memory_order_relaxed);
	const uint64_t   after     = s.resident_after.load(std::memory_order_relaxed);
	std::printf("[sin-copia] 5 s (KYTY_SIN_COPIA=1): RT/profundidad de las arenas solo en VRAM: cubierto por %llu imagenes %.2f GB; "
	            "RAM QUITADA ahora %.2f GB (soltado en total %.2f GB, rechazado por Windows %.2f GB); SIGUEN DUPLICADOS %.2f GB "
	            "(paginas de esas imagenes aun en RAM tras la pasada: pasada abandonada por una descarga de la cache o aun sin "
	            "pasar) + lo no publicado (imagenes saltadas por seguridad %llu: otra imagen no nativa encima, descarga pendiente, "
	            "offload, textura nativa o bytes de bufer sucios); re-traidas (vueltas a RAM tras soltarlas) %.1f MB/s (%.0f MB "
	            "en total); pasadas con trozos dejados por una descarga %llu, CARRERAS descarga/soltado %llu (debe ser 0); coste: hilo SinCopia %.1f ms en 5 s (max %.2f ms por MiB), hilo de render "
	            "%.2f ms en 5 s (%llu recogidas, max %.2f ms)\n",
	            static_cast<unsigned long long>(s.pub_images.load(std::memory_order_relaxed)), static_cast<double>(covered) / GiB,
	            static_cast<double>(s.out_now.load(std::memory_order_relaxed)) / GiB,
	            static_cast<double>(s.dropped_total.load(std::memory_order_relaxed)) / GiB,
	            static_cast<double>(s.refused_total.load(std::memory_order_relaxed)) / GiB, static_cast<double>(after) / GiB,
	            static_cast<unsigned long long>(s.pub_skipped.load(std::memory_order_relaxed)),
	            static_cast<double>(back - last_back) / (1024.0 * 1024.0) / secs, static_cast<double>(back) / (1024.0 * 1024.0),
	            static_cast<unsigned long long>(s.abandoned.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(s.races.load(std::memory_order_relaxed)),
	            static_cast<double>(drop_us - last_drop_us) / 1000.0,
	            static_cast<double>(s.chunk_us_max.load(std::memory_order_relaxed)) / 1000.0,
	            static_cast<double>(pub_us - last_pub_us) / 1000.0, static_cast<unsigned long long>(pub - last_pub),
	            static_cast<double>(s.pub_us_max.load(std::memory_order_relaxed)) / 1000.0);
	std::fflush(stdout);
	last_back = back, last_drop_us = drop_us, last_pub_us = pub_us, last_pub = pub;
}

// Paginas de [b, e) en el conjunto de trabajo (en RAM), como tramos [b, e).
inline void ResidentRuns(uint64_t b, uint64_t e, std::vector<PSAPI_WORKING_SET_EX_INFORMATION>& info,
                         std::vector<std::pair<uint64_t, uint64_t>>& runs) {
	runs.clear();
	constexpr uint64_t Page  = 4096;
	constexpr uint64_t Batch = 4096; // paginas por consulta (16 MiB)
	for (uint64_t at = b; at < e;) {
		const uint64_t n = std::min<uint64_t>(Batch, (e - at) / Page);
		if (n == 0) break;
		info.resize(n);
		for (uint64_t i = 0; i < n; i++) info[i].VirtualAddress = reinterpret_cast<void*>(at + i * Page);
		if (K32QueryWorkingSetEx(GetCurrentProcess(), info.data(), static_cast<DWORD>(n * sizeof(info[0]))) == 0) {
			at += n * Page;
			continue;
		}
		for (uint64_t i = 0; i < n; i++) {
			if (info[i].VirtualAttributes.Valid == 0) continue;
			const uint64_t p = at + i * Page;
			if (!runs.empty() && runs.back().second == p) runs.back().second = p + Page;
			else runs.emplace_back(p, p + Page);
		}
		at += n * Page;
	}
}

inline void Thread() {
	SetThreadDescription(GetCurrentThread(), L"Kyty.SinCopia");
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
	auto&                                       s = Get();
	std::vector<std::pair<uint64_t, uint64_t>>  ranges, runs;
	std::vector<PSAPI_WORKING_SET_EX_INFORMATION> info;
	std::unordered_set<uint64_t>                dropped; // paginas soltadas por nosotros (para contar las que vuelven)
	auto                                        line_at = std::chrono::steady_clock::now();
	for (;;) {
		uint64_t epoch0 = 0;
		{
			std::unique_lock lock(s.mutex);
			s.cv.wait_for(lock, std::chrono::seconds(5), [&] { return s.fresh; });
			// (sin publicacion nueva se repasa la anterior con SU epoca: si hubo una descarga desde entonces, se abandona)
			ranges  = s.ranges;
			epoch0  = s.ranges_epoch;
			s.fresh = false;
		}
		const auto t0        = std::chrono::steady_clock::now();
		uint64_t   covered   = 0, before = 0, after = 0, back = 0;
		bool       abandoned = false; // (algun trozo no soltado por una descarga posterior a la publicacion)
		std::unordered_set<uint64_t> still;
		for (const auto& [b, e]: ranges) {
			covered += e - b;
			ResidentRuns(b, e, info, runs);
			for (const auto& [rb, re]: runs) {
				before += re - rb;
				for (uint64_t p = rb; p < re; p += 4096)
					if (dropped.erase(p) != 0) back += 4096;
				for (uint64_t c = rb; c < re;) {
					const uint64_t ce = std::min(re, c + (uint64_t {1} << 20u));
					// Una descarga de la cache sobre la imagen desde la publicacion: sus bytes pueden hacer falta, no se pisa
					// nada de esa imagen hasta la siguiente publicacion.
					if (DownloadedSince(epoch0, b, e)) {
						abandoned = true;
						after += re - c;
						break;
					}
					const auto     c0      = std::chrono::steady_clock::now();
					uint64_t       refused = 0;
					const uint64_t done    = Libs::LibKernel::Memory::NativeOffloadDrop(c, ce - c, &refused);
					const auto     us      = static_cast<uint64_t>(
                        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - c0).count());
					uint64_t prev = s.chunk_us_max.load(std::memory_order_relaxed);
					while (us > prev && !s.chunk_us_max.compare_exchange_weak(prev, us, std::memory_order_relaxed)) {}
					if (DownloadedSince(epoch0, b, e)) s.races.fetch_add(1, std::memory_order_relaxed); // (debe ser 0)
					s.dropped_total.fetch_add(done, std::memory_order_relaxed);
					s.refused_total.fetch_add(refused, std::memory_order_relaxed);
					after += refused;
					for (uint64_t p = c; p < ce; p += 4096) still.insert(p);
					c = ce;
				}
			}
		}
		// (las soltadas que siguen dentro de lo publicado y no volvieron, mas las de esta pasada; `ranges` va ordenado)
		for (uint64_t p: dropped) {
			auto it = std::upper_bound(ranges.begin(), ranges.end(), p, [](uint64_t v, const auto& r) { return v < r.first; });
			if (it != ranges.begin() && p < std::prev(it)->second) still.insert(p);
		}
		dropped.swap(still);
		s.out_now.store(static_cast<uint64_t>(dropped.size()) * 4096u, std::memory_order_relaxed);
		if (abandoned) s.abandoned.fetch_add(1, std::memory_order_relaxed);
		s.back_total.fetch_add(back, std::memory_order_relaxed);
		s.covered_now.store(covered, std::memory_order_relaxed);
		s.resident_before.store(before, std::memory_order_relaxed);
		s.resident_after.store(after, std::memory_order_relaxed);
		s.passes.fetch_add(1, std::memory_order_relaxed);
		s.drop_us.fetch_add(static_cast<uint64_t>(
		                        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count()),
		                    std::memory_order_relaxed);
		const auto now = std::chrono::steady_clock::now();
		if (now - line_at >= std::chrono::seconds(5)) {
			Line(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(now - line_at).count()));
			line_at = now;
		}
	}
}
#endif

// Hilo de render: los rangos seguros de esta recogida (paginas enteras) y lo que costo recogerlos.
inline void Publish(std::vector<std::pair<uint64_t, uint64_t>>&& ranges, uint64_t epoch_at_start, uint64_t images,
                    uint64_t skipped, uint64_t us) {
	auto& s = Get();
	s.pub_count.fetch_add(1, std::memory_order_relaxed);
	s.pub_us.fetch_add(us, std::memory_order_relaxed);
	uint64_t prev = s.pub_us_max.load(std::memory_order_relaxed);
	while (us > prev && !s.pub_us_max.compare_exchange_weak(prev, us, std::memory_order_relaxed)) {}
	s.pub_images.store(images, std::memory_order_relaxed);
	s.pub_skipped.store(skipped, std::memory_order_relaxed);
#if defined(_WIN32)
	std::sort(ranges.begin(), ranges.end());
	std::lock_guard lock(s.mutex);
	s.ranges       = std::move(ranges);
	s.ranges_epoch = epoch_at_start;
	s.fresh        = true;
	if (!s.started) {
		s.started = true;
		std::thread(Thread).detach();
	}
	s.cv.notify_one();
#else
	(void)ranges, (void)epoch_at_start;
#endif
}

} // namespace SinCopia
