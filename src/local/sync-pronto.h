#pragma once
// (sync-pronto, 12-08) KYTY_SYNC_PRONTO (encendido por defecto; =0 como antes). Log 20261208-100008-253 (930dcc2):
//   - Tiron de 140.8 ms: un trabajador del juego 48 de 69 muestras en GuestGpu::SendCommandSync <- GpuResourceManager::
//     UnmapMemory (sceKernelMunmap, con g_memory_operation_mutex tomado: los demas hilos del juego que tocan memoria
//     esperan detras, "cerrojo-emu"), mientras el hilo de render esperaba la valla de la GPU dentro de
//     BufferCache::ObtainBufferForImage ("SLOW ObtainBufferForImage 70.8 ms ... size=0xb400000 path=staging map=70.8":
//     una imagen de 180 MiB, 360 capas, en el anillo de staging de 768 MiB ya lleno con 539 MB subidos en ese fotograma;
//     StreamBuffer::Map da la vuelta y espera a que la GPU acabe el tick que uso esa parte del anillo, y la GPU espera a
//     las copias del trabajador de subida: upload_wait 88 ms).
//   - Tiron de 362 ms (y el de 90.6): el hilo de render bloqueado en PipelineCache::TryCreateComputePipelineAsync(Block)
//     (52 de 205 muestras) esperando a que un trabajador compile el pipeline de un dispatch; detras, un hilo del juego
//     en SendCommandSync <- UnmapMemory.
//   - Tiron de 71.1 ms: el hilo que cierra el fotograma 97 % en SendCommandSync <- BufferCache::InvalidateMemoryForWrite
//     (el memcpy del juego, CoherentMove <- bpe::InputStream::Read eboot 0x813130 <- ResourceFactoryEntry::BuildResource
//     eboot 0x8a69f0: el juego escribe los bytes del recurso en memoria que la GPU escribio y sigue al momento).
// Las ordenes sincronas solo las ejecuta el hilo de render entre paquetes PM4 (ProcessCommands) o en la espera del flip:
// un paquete que se queda decenas de ms en una espera deja al hilo del juego esperando su turno.
// Arreglo (sin tocar el juego, sin carreras):
//   A) Dispatch cuyo pipeline de compute aun compila (espera de presupuesto y espera de bloqueo): mientras espera, el hilo
//      de render ejecuta las ordenes sincronas pendientes. Es el mismo estado que entre paquetes: nada del dispatch se ha
//      grabado ni resuelto aun (buferes, imagenes, bindings van despues; ese punto ya se disenyo para poder saltar el
//      dispatch sin dejar nada), y el RenderMutex del dispatch se suelta mientras (la misma profundidad que entre paquetes).
//   B) ObtainBufferForImage: si el anillo de staging tendria que esperar a la GPU, la imagen se sube desde un bufer de
//      subida propio (memoria visible del host, de un solo uso) en vez de esperar. Se entrega a DeferOperation en el
//      recolector (fin de envio o flip: entre paquetes, con su copia ya grabada), asi que se libera cuando la GPU acabo
//      un tick no anterior al de su copia (y ese envio espero antes a las copias del trabajador de subida). Tope de memoria viva: KYTY_SYNC_PRONTO_MB (512); por
//      encima, se espera como antes.
// Linea "[sync-pronto]" cada 5 s: ordenes sincronas de los hilos del juego, su espera media y maxima (con =0 la misma
// linea da el "antes"), las atendidas durante una compilacion y las esperas del anillo evitadas.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace SyncPronto {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SYNC_PRONTO");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[sync-pronto] KYTY_SYNC_PRONTO=%d (el hilo de render atiende las ordenes sincronas del juego mientras "
		            "espera un pipeline de compute; una imagen no espera al anillo de staging lleno; =0 como antes)\n",
		            r ? 1 : 0);
		std::fflush(stdout);
		return r;
	}();
	return on;
}

[[nodiscard]] inline uint64_t CapBytes() noexcept {
	static const uint64_t cap = [] {
		const char* v  = std::getenv("KYTY_SYNC_PRONTO_MB");
		uint64_t    mb = v != nullptr && v[0] != '\0' ? std::strtoull(v, nullptr, 10) : 512ull;
		if (mb > 4096) mb = 4096;
		return mb << 20u;
	}();
	return cap;
}

[[nodiscard]] inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Hilos del juego: ordenes sincronas y su espera (encolar -> hecha).
inline std::atomic<uint64_t> g_sync_n {0}, g_sync_ns {0}, g_sync_max_ns {0}, g_sync_largas {0};
// A) Esperas de pipeline de compute en las que se atendieron ordenes, y ordenes atendidas asi.
inline std::atomic<uint64_t> g_comp_servidas {0}, g_comp_esperas {0};
// B) Imagenes subidas desde un bufer propio en vez de esperar al anillo, sus bytes; memoria viva ahora.
inline std::atomic<uint64_t> g_anillo_evitadas {0}, g_anillo_bytes {0}, g_anillo_sin_sitio {0};
inline std::atomic<uint64_t> g_vivos_bytes {0};
inline std::atomic<int64_t>  g_last_ns {0};

[[nodiscard]] inline bool OverflowFits(uint64_t bytes) noexcept {
	if (g_vivos_bytes.load(std::memory_order_relaxed) + bytes <= CapBytes()) return true;
	g_anillo_sin_sitio.fetch_add(1, std::memory_order_relaxed);
	return false;
}

inline void MaybeReport() noexcept {
	const int64_t now  = NowNs();
	int64_t       last = g_last_ns.load(std::memory_order_relaxed);
	if (last == 0) {
		g_last_ns.compare_exchange_strong(last, now);
		return;
	}
	if (now - last < 5'000'000'000ll || !g_last_ns.compare_exchange_strong(last, now)) return;
	const uint64_t n = g_sync_n.exchange(0), ns = g_sync_ns.exchange(0), mx = g_sync_max_ns.exchange(0),
	               largas = g_sync_largas.exchange(0);
	const uint64_t cs = g_comp_servidas.exchange(0), ce = g_comp_esperas.exchange(0);
	const uint64_t ae = g_anillo_evitadas.exchange(0), ab = g_anillo_bytes.exchange(0), as = g_anillo_sin_sitio.exchange(0);
	std::printf("[sync-pronto] 5 s (%s): ordenes sincronas del juego %llu, espera media %.3f ms, la mayor %.1f ms, >5 ms %llu | "
	            "atendidas mientras compila un pipeline de compute: %llu ordenes en %llu esperas | anillo de staging lleno "
	            "sin esperar: %llu imagenes, %.0f MB (sin sitio bajo el tope: %llu), vivos %.0f MB\n",
	            On() ? "encendido" : "apagado, como antes", static_cast<unsigned long long>(n),
	            n != 0 ? static_cast<double>(ns) / static_cast<double>(n) / 1e6 : 0.0, static_cast<double>(mx) / 1e6,
	            static_cast<unsigned long long>(largas), static_cast<unsigned long long>(cs), static_cast<unsigned long long>(ce),
	            static_cast<unsigned long long>(ae), static_cast<double>(ab) / 1e6, static_cast<unsigned long long>(as),
	            static_cast<double>(g_vivos_bytes.load(std::memory_order_relaxed)) / 1e6);
	std::fflush(stdout);
}

inline void NoteSync(int64_t ns) noexcept {
	if (ns < 0) ns = 0;
	const auto u = static_cast<uint64_t>(ns);
	g_sync_n.fetch_add(1, std::memory_order_relaxed);
	g_sync_ns.fetch_add(u, std::memory_order_relaxed);
	if (u > 5'000'000u) g_sync_largas.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = g_sync_max_ns.load(std::memory_order_relaxed);
	while (u > m && !g_sync_max_ns.compare_exchange_weak(m, u, std::memory_order_relaxed)) {}
	MaybeReport();
}

} // namespace SyncPronto
