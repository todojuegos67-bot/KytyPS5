// KYTY_COMMIT_PEREZOSO (src/local/native-memory.h LazyCommit): simulacion en Linux con un modelo de Windows.
//
// Modelo de Windows (lo que hace la seccion SEC_RESERVE del juego):
//  - la seccion es un memfd; su compromiso es por pagina de 4 KiB y de la seccion (sec[]): comprometida por una vista,
//    lo esta para todas; una pagina no comprometida falla en cualquier vista (aqui: PROT_NONE en todas);
//  - VirtualAlloc(MEM_COMMIT, prot) en una vista: compromete esas paginas con esa proteccion en esa vista; las demas
//    vistas las ven con la proteccion de su proyeccion (VAD: la del emulador, lectura/escritura);
//  - VirtualProtect sobre una pagina no comprometida FALLA (STATUS_NOT_COMMITTED), sobre placeholder tambien;
//  - el manejador vectorizado de excepciones es el de SIGSEGV.
// Encima, el gestor de la GPU del emulador simplificado: la memoria fresca (FreshWatch: un granulo nunca escrito se
// vigila con solo lectura; su primera escritura falla, se marca escrito y se quita la vigilancia), las escrituras del
// emulador por su vista (marcan escrito), las subidas (un granulo no escrito se sube a ceros sin leerlo) y las lecturas
// del weave por punteros estables de la vista del emulador.
// Comprobaciones:
//  1. equivalencia: miles de operaciones aleatorias (proyectar, quitar, escribir y leer el juego, escribir y leer el
//     emulador, vigilar y desvigilar, subir) con el commit de siempre y con el perezoso: la suma de todo lo leido y
//     subido tiene que ser identica (una escritura no vista daria una subida a ceros distinta);
//  2. concurrencia (TSan): un hilo del juego escribiendo y leyendo en vistas fijas y un hilo weave leyendo por la vista
//     del emulador mientras el principal vigila, desvigila, proyecta y quita; al final, todo granulo que el hilo
//     escribio tiene que estar marcado escrito (ninguna escritura sin ver) y ningun fallo sin atender;
//  3. errores metidos a proposito (cada uno tiene que cazarse): no guardar la proteccion pedida en reservado, comprometer
//     sin aplicar la guardada, sin manejador de fallos del juego, sin Forget al quitar una vista, un camino de proteccion
//     sin el filtro (como si ProtectView o la guarda de escrituras protegieran directo), una llamada al sistema sobre un
//     bufer del juego sin CommitForSystem (recv, ReadFile, una pila: en modo nucleo una pagina reservada no falla).
// Build: g++ -O2 -std=c++20 -pthread -I src tests/lazy_commit_test.cpp -o /tmp/lct && /tmp/lct
//        clang++ -O1 -g -std=c++20 -fsanitize=thread -I src tests/lazy_commit_test.cpp -o /tmp/lct-tsan && /tmp/lct-tsan tsan
#include "local/native-memory.h"

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <random>
#include <sys/mman.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

using NativeMemory::LazyCommit;

static constexpr uint64_t Size       = uint64_t {64} << 20u; // seccion de 64 MiB
static constexpr uint64_t Page       = 4096;
static constexpr uint64_t G          = 65536;
static constexpr uint64_t Granules   = Size / G;
static constexpr uint64_t PagesTotal = Size / Page;
static constexpr uint64_t GuestBase  = uint64_t {0x2000000000}; // (< 1 TiB: LazyCommit::GuestLimit)
static constexpr uint64_t GuestSize  = uint64_t {256} << 20u;
static constexpr uint64_t GuestPages = GuestSize / Page;
static constexpr int      PR = PROT_READ, PRW = PROT_READ | PROT_WRITE;

// Errores metidos.
enum Bug { None = 0, NoRecord = 1, NoApply = 2, NoGuestNet = 3, NoForget = 4, NoFilter = 5, NoSystem = 6, BugCount = 7 };
static int g_bug = None;

static int                     g_fd    = -1;
static uint8_t*                g_alias = nullptr; // vista del emulador
static NativeMemory::Committer g_c;
static LazyCommit*             g_lazy  = nullptr;
static bool                    g_native_lazy = false;

// Modelo de Windows: compromiso de la seccion por pagina, y por pagina de la zona del juego: la vista que la muestra
// (pagina de la seccion + 1; 0 placeholder) y su proteccion pedida (la de la pagina una vez comprometida).
static std::atomic<uint8_t>  g_sec[PagesTotal];
static std::atomic<uint32_t> g_view[GuestPages];
static std::atomic<int>      g_vprot[GuestPages]; // (proteccion de la vista en esa pagina; la base al proyectar)
static std::atomic<int>      g_base[GuestPages];
static std::mutex            g_os; // (el "nucleo": las llamadas al sistema del modelo, una a la vez)
static std::vector<uint32_t> g_rev[PagesTotal]; // (pagina de la seccion -> paginas del juego que la muestran; bajo g_os)

static uint64_t GuestIndex(uint64_t a) { return (a - GuestBase) / Page; }
static bool     InGuest(uint64_t a) { return a >= GuestBase && a < GuestBase + GuestSize; }

// Proteccion real de una pagina del juego segun el modelo.
static void ApplyGuest(uint64_t i) {
	const uint32_t v = g_view[i].load();
	int            p = PROT_NONE;
	if (v != 0 && g_sec[v - 1].load()) p = g_vprot[i].load();
	mprotect(reinterpret_cast<void*>(GuestBase + i * Page), Page, p);
}
static void CommitSectionPage(uint64_t sp) {
	if (g_sec[sp].exchange(1)) return;
	mprotect(g_alias + sp * Page, Page, PRW);
	// (las vistas del juego que la muestran la ven ya, con su proteccion)
	for (const uint32_t i: g_rev[sp])
		if (g_view[i].load() == sp + 1) ApplyGuest(i);
}

// LazyCommit::Os del modelo.
static bool ModelCommitView(uint64_t address, uint64_t size, uint32_t protection) {
	std::lock_guard l(g_os);
	if (!InGuest(address)) return false;
	for (uint64_t a = address; a < address + size; a += Page)
		if (g_view[GuestIndex(a)].load() == 0) return false; // (placeholder: no hay vista)
	for (uint64_t a = address; a < address + size; a += Page) {
		const uint64_t i = GuestIndex(a);
		g_vprot[i].store(static_cast<int>(protection));
		const uint32_t sp = g_view[i].load() - 1;
		if (!g_sec[sp].exchange(1)) {
			mprotect(g_alias + sp * Page, Page, PRW);
			for (const uint32_t k: g_rev[sp])
				if (k != i && g_view[k].load() == sp + 1) ApplyGuest(k);
		}
		ApplyGuest(i);
	}
	return true;
}
static bool ModelProtect(uint64_t address, uint64_t size, uint32_t protection) {
	std::lock_guard l(g_os);
	for (uint64_t a = address; a < address + size; a += Page) {
		const uint32_t v = g_view[GuestIndex(a)].load();
		if (v == 0 || !g_sec[v - 1].load()) return false; // (STATUS_NOT_COMMITTED / placeholder)
	}
	for (uint64_t a = address; a < address + size; a += Page) {
		g_vprot[GuestIndex(a)].store(static_cast<int>(protection));
		ApplyGuest(GuestIndex(a));
	}
	return true;
}
static bool ModelCommitBacking(void* address, uint64_t size) {
	std::lock_guard l(g_os);
	const uint64_t first = (static_cast<uint8_t*>(address) - g_alias) / Page;
	for (uint64_t sp = first; sp < first + size / Page; sp++) CommitSectionPage(sp);
	return true;
}
static void ModelPause(uint32_t spins) {
	if (spins > 64) std::this_thread::yield();
}

// El gestor de la GPU simplificado: vigilancia de memoria fresca por pagina del juego, granulos escritos.
static std::atomic<uint8_t>  g_written[Granules];
static std::atomic<uint8_t>  g_watched[GuestPages];
static std::atomic<uint64_t> g_unhandled {0}, g_tracker_faults {0};
static std::mutex            g_tracker; // (el m_fresh_mutex del gestor: los fallos de proteccion lo toman, como en Kyty)

// Cambio de proteccion como ProtectView: por LazyCommit si esta (lo reservado se guarda), si no directo.
static bool ProtectGuest(uint64_t address, uint64_t size, int prot) {
	if (g_lazy != nullptr && g_bug == NoFilter) return ModelProtect(address, size, static_cast<uint32_t>(prot));
	if (g_lazy != nullptr && g_bug != NoRecord)
		return g_lazy->Protect(address, size, static_cast<uint32_t>(prot),
		                       [prot](uint64_t a, uint64_t s) { return ModelProtect(a, s, static_cast<uint32_t>(prot)); });
	if (g_lazy != nullptr && g_bug == NoRecord) {
		// (error: lo reservado no guarda nada, solo se protege lo comprometido)
		bool ok = true;
		for (uint64_t a = address; a < address + size; a += Page) {
			const uint32_t v = g_view[GuestIndex(a)].load();
			if (v != 0 && g_sec[v - 1].load()) ok = ModelProtect(a, Page, static_cast<uint32_t>(prot)) && ok;
		}
		return ok;
	}
	return ModelProtect(address, size, static_cast<uint32_t>(prot));
}

// Primera escritura de un granulo vigilado (FreshFirstWrite): marcado escrito y desvigilado (la proteccion de la vista).
static bool TrackerFault(uint64_t address) {
	std::lock_guard l(g_tracker);
	const uint64_t i = GuestIndex(address);
	const uint32_t v = g_view[i].load();
	if (v == 0) return false;
	// (Un fallo que otro hilo ya resolvio mientras este esperaba el cerrojo: la pagina deja escribir: se repite, como
	// RestoreIfUnwatched del gestor.)
	if (g_sec[v - 1].load() && (g_vprot[i].load() & PROT_WRITE) != 0) return true;
	if (!g_watched[i].load()) return false;
	g_written[(v - 1) * Page / G].store(1);
	// Toda la vigilancia del granulo en esta vista fuera.
	const uint64_t first = i - ((address - GuestBase) % G) / Page;
	for (uint64_t k = first; k < first + G / Page; k++) {
		if (!g_watched[k].exchange(0)) continue;
		ProtectGuest(GuestBase + k * Page, Page, g_base[k].load());
	}
	g_tracker_faults++;
	return true;
}

static void OnSegv(int, siginfo_t* info, void*) {
	const auto address = reinterpret_cast<uint64_t>(info->si_addr);
	if (g_native_lazy || g_lazy != nullptr) {
		if (g_c.OnFault(address)) return;
	}
	// (Perezoso: un fallo en la vista del emulador de un granulo que otro hilo acabo de comprometer: se repite si la pagina
	// ya esta comprometida; en Windows, VirtualQuery. Sin perezoso, como hoy: no se mira.)
	if (g_lazy != nullptr && address >= reinterpret_cast<uint64_t>(g_alias) &&
	    address < reinterpret_cast<uint64_t>(g_alias) + Size &&
	    g_sec[(address - reinterpret_cast<uint64_t>(g_alias)) / Page].load()) {
		g_lazy->NoteRetry();
		return;
	}
	if (g_lazy != nullptr && g_bug != NoGuestNet) {
		const int r = g_lazy->OnGuestFault(address);
		if (r == 1) return;
		if (r == 2 && InGuest(address)) {
			// (VirtualQuery: la pagina deja pasar el acceso ahora: se repite)
			const uint64_t i = GuestIndex(address);
			const uint32_t v = g_view[i].load();
			if (v != 0 && g_sec[v - 1].load() && (g_vprot[i].load() & PROT_WRITE) != 0) {
				g_lazy->NoteRetry();
				return;
			}
		}
	}
	if (InGuest(address) && TrackerFault(address)) return;
	// Lectura de una pagina vigilada de solo lectura no falla; cualquier otro fallo es un error.
	g_unhandled++;
	if (std::getenv("LCT_DEBUG") != nullptr) {
		char buf[256];
		const bool     ig = InGuest(address);
		const uint64_t i  = ig ? GuestIndex(address) : 0;
		const uint32_t v  = ig ? g_view[i].load() : 0;
		const int      n  = std::snprintf(buf, sizeof(buf),
		                                  "fallo sin atender: %llx guest %d view %u sec %d vprot %d watched %d lazy %d estado %u code %d\n",
		                                  static_cast<unsigned long long>(address), ig, v, v ? g_sec[v - 1].load() : -1,
		                                  ig ? g_vprot[i].load() : -1, ig ? g_watched[i].load() : -1, g_lazy != nullptr,
		                                  g_lazy != nullptr && v ? g_lazy->State((v - 1) * Page / G) : 99, info->si_code);
		(void)!write(2, buf, static_cast<size_t>(n));
	}
	_exit(13);
}

struct View {
	uint64_t vaddr, size, off;
	bool     fixed; // (vista fija: no se quita; la usa el hilo del juego)
};
static std::vector<View> g_views;
static std::mutex        g_views_mutex;

// Proyectar una vista (ReplacePlaceholderView + FreshWatch): DeferView del perezoso o Ensure de siempre.
static bool MapView(uint64_t vaddr, uint64_t size, uint64_t off, bool fixed, bool gpu) {
	bool deferred = false;
	if (g_lazy != nullptr) {
		// DeferView (memoryAddressSpace.inc), con la misma logica.
		const uint64_t first = off / G, last = (off + size) / G;
		bool           ok    = true;
		for (uint64_t g = first; g < last && ok; g++)
			if (g_lazy->State(g) == LazyCommit::Armed) ok = g_lazy->Commit(g, LazyCommit::WhyReuse);
		bool ever = gpu;
		for (uint64_t g = first; g < last && !ever; g++) ever = g_lazy->Ever(g);
		if (ok && ever) {
			uint64_t run = first;
			for (uint64_t g = first; g < last; g++) {
				if ((gpu || g_lazy->Ever(g)) && g_lazy->Defer(g, vaddr + (g - first) * G, PRW)) {
					if (run < g && !g_c.Ensure(run * G, (g - run) * G)) _exit(21);
					run = g + 1;
				}
			}
			if (run < last && !g_c.Ensure(run * G, (last - run) * G)) _exit(21);
			deferred = true;
		}
	}
	if (!deferred && (g_native_lazy || g_lazy != nullptr) && !g_c.Ensure(off, size)) _exit(21);
	{
		std::lock_guard l(g_os);
		void* p = mmap(reinterpret_cast<void*>(vaddr), size, PROT_NONE, MAP_SHARED | MAP_FIXED, g_fd, static_cast<off_t>(off));
		if (p != reinterpret_cast<void*>(vaddr)) _exit(22);
		for (uint64_t a = 0; a < size; a += Page) {
			const uint64_t i = GuestIndex(vaddr + a);
			g_base[i].store(PRW);
			g_vprot[i].store(PRW);
			g_view[i].store(static_cast<uint32_t>((off + a) / Page + 1));
			g_rev[(off + a) / Page].push_back(static_cast<uint32_t>(i));
			ApplyGuest(i);
		}
	}
	{
		std::lock_guard l(g_views_mutex);
		g_views.push_back({vaddr, size, off, fixed});
	}
	// FreshWatch: los granulos nunca escritos, vigilados (solo lectura).
	std::lock_guard l(g_tracker);
	for (uint64_t a = 0; a < size; a += G) {
		if (g_written[(off + a) / G].load()) continue;
		for (uint64_t k = 0; k < G; k += Page) g_watched[GuestIndex(vaddr + a + k)].store(1);
		ProtectGuest(vaddr + a, G, PR);
	}
	return true;
}

static void UnmapView(size_t index) {
	View v;
	{
		std::lock_guard l(g_views_mutex);
		v = g_views[index];
		g_views.erase(g_views.begin() + static_cast<long>(index));
	}
	{
		std::lock_guard l(g_tracker);
		for (uint64_t a = 0; a < v.size; a += Page) g_watched[GuestIndex(v.vaddr + a)].store(0);
	}
	{
		std::lock_guard l(g_os);
		mmap(reinterpret_cast<void*>(v.vaddr), v.size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
		for (uint64_t a = 0; a < v.size; a += Page) {
			const uint64_t i  = GuestIndex(v.vaddr + a);
			auto&          r  = g_rev[(v.off + a) / Page];
			for (size_t k = 0; k < r.size(); k++)
				if (r[k] == i) {
					r.erase(r.begin() + static_cast<long>(k));
					break;
				}
			g_view[i].store(0);
		}
	}
	if (g_lazy != nullptr && g_bug != NoForget) g_lazy->Forget(v.vaddr, v.size);
}

static uint64_t g_sum = 0;
static void     Mix(uint64_t v) { g_sum = g_sum * 1000003u + v; }

static void GuestWrite(uint64_t address, uint64_t value) {
	__atomic_store_n(reinterpret_cast<uint64_t*>(address), value, __ATOMIC_RELAXED);
}
static uint64_t GuestRead(uint64_t address) { return __atomic_load_n(reinterpret_cast<uint64_t*>(address), __ATOMIC_RELAXED); }

// Subida (BufferCache::Upload con memoria fresca): un granulo no escrito sube a ceros sin leerse.
static uint64_t Upload(uint64_t off) {
	const uint64_t g = off / G;
	if (!g_written[g].load()) return 0;
	return __atomic_load_n(reinterpret_cast<uint64_t*>(g_alias + off), __ATOMIC_RELAXED);
}

// Una pasada: modo 0 compromiso entero al arrancar, 1 al proyectar (mem-nativa de hoy), 2 perezoso.
struct Result {
	uint64_t sum = 0, committed = 0, deferred = 0, armed = 0, by_guest = 0, by_emu = 0, recorded = 0, tracker = 0;
	int      code = 0;
};

static Result Run(int mode, uint64_t seed, int ops, bool threads) {
	g_fd = static_cast<int>(memfd_create("lct", 0));
	if (g_fd < 0 || ftruncate(g_fd, Size) != 0) _exit(20);
	g_alias = static_cast<uint8_t*>(mmap(nullptr, Size, mode == 0 ? PRW : PROT_NONE, MAP_SHARED, g_fd, 0));
	void* guest = mmap(reinterpret_cast<void*>(GuestBase), GuestSize, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
	if (guest != reinterpret_cast<void*>(GuestBase)) _exit(23);
	for (auto& s: g_sec) s.store(mode == 0 ? 1 : 0);
	for (uint64_t i = 0; i < GuestPages; i++) {
		g_view[i].store(0);
		g_watched[i].store(0);
	}
	for (auto& w: g_written) w.store(0);
	static LazyCommit lazy;
	if (mode >= 1) g_c.Init(g_alias, Size, ModelCommitBacking);
	g_native_lazy = mode >= 1;
	if (mode == 2) {
		LazyCommit::Os os;
		os.commit_view  = g_bug == NoApply ? +[](uint64_t a, uint64_t s, uint32_t) { return ModelCommitView(a, s, PRW); } : &ModelCommitView;
		os.protect_view = ModelProtect;
		os.pause        = ModelPause;
		lazy.Init(&g_c, os);
		g_c.SetLazy(&lazy);
		g_lazy = &lazy;
		NativeMemory::Store().store(&g_c, std::memory_order_release);
	}
	std::mt19937_64 rng(seed);
	g_sum = 0;
	g_views.clear();
	// Vistas fijas (el hilo del juego las usa): 4 de 1 MiB al principio de la zona del juego.
	for (uint64_t k = 0; k < 4; k++) MapView(GuestBase + k * (1u << 20u), 1u << 20u, k * (1u << 20u), true, true);
	std::atomic<bool>     stop {false};
	std::atomic<uint64_t> wrote_mask[4];
	for (auto& w: wrote_mask) w.store(0);
	std::thread game, weave;
	if (threads) {
		game = std::thread([&] {
			std::mt19937_64 r(seed * 7 + 1);
			while (!stop.load(std::memory_order_acquire)) {
				const uint64_t k = r() % 4, at = (r() % ((1u << 20u) / 8)) * 8;
				const uint64_t a = GuestBase + k * (1u << 20u) + at;
				if (r() % 3 == 0) {
					GuestWrite(a, r() | 1);
					wrote_mask[k].fetch_or(uint64_t {1} << (at / G));
				} else {
					(void)GuestRead(a);
				}
			}
		});
		weave = std::thread([&] {
			std::mt19937_64 r(seed * 13 + 5);
			uint64_t        s = 0;
			while (!stop.load(std::memory_order_acquire)) {
				const uint64_t off = (r() % (Size / 8)) * 8;
				s += __atomic_load_n(reinterpret_cast<uint64_t*>(g_alias + off), __ATOMIC_RELAXED);
			}
			(void)s;
		});
	}
	for (int op = 0; op < ops; op++) {
		const int kind = static_cast<int>(rng() % 10);
		std::vector<View> views;
		{
			std::lock_guard l(g_views_mutex);
			views = g_views;
		}
		std::vector<size_t> movable;
		for (size_t i = 0; i < views.size(); i++)
			if (!views[i].fixed) movable.push_back(i);
		if (kind == 0 || movable.empty()) { // proyectar (a veces la misma memoria en dos sitios)
			const uint64_t granules = 1 + rng() % 8, size = granules * G;
			const uint64_t off      = (rng() % (Granules - granules)) * G;
			uint64_t       slot     = 4 + rng() % (GuestSize / G - 4 - granules);
			bool           free     = true;
			for (const auto& v: views)
				if (GuestBase + slot * G < v.vaddr + v.size && v.vaddr < GuestBase + slot * G + size) free = false;
			if (free) MapView(GuestBase + slot * G, size, off, false, rng() % 4 != 0);
			Mix(1);
		} else if (kind == 1) { // quitar
			std::lock_guard l(g_views_mutex);
			(void)l;
		} else if (kind == 2 && !threads) { // el juego escribe
			const auto&    v  = views[rng() % views.size()];
			const uint64_t at = (rng() % (v.size / 8)) * 8;
			GuestWrite(v.vaddr + at, rng() | 1);
		} else if (kind == 3 && !threads) { // el juego lee
			const auto& v = views[rng() % views.size()];
			Mix(GuestRead(v.vaddr + (rng() % (v.size / 8)) * 8));
		} else if (kind == 4) { // el emulador escribe por su vista (write-back): marca escrito
			const auto&    v  = views[movable.empty() ? 0 : movable[rng() % movable.size()]];
			const uint64_t at = (rng() % (v.size / 8)) * 8;
			if (!threads || !v.fixed) {
				if (!g_c.Ensure(v.off + at, 8) && mode >= 1) _exit(24);
				__atomic_store_n(reinterpret_cast<uint64_t*>(g_alias + v.off + at), rng(), __ATOMIC_RELAXED);
				g_written[(v.off + at) / G].store(1);
			}
		} else if (kind == 5) { // un vigilante (cache de texturas): solo lectura y vuelta
			const auto&    v  = views[rng() % views.size()];
			const uint64_t at = (rng() % (v.size / Page)) * Page;
			std::lock_guard l(g_tracker);
			if (!g_watched[GuestIndex(v.vaddr + at)].load()) {
				if (!ProtectGuest(v.vaddr + at, Page, PR)) {
					std::printf("[proteccion rechazada]\n");
					_exit(25);
				}
				if (!ProtectGuest(v.vaddr + at, Page, PRW)) _exit(25);
			}
		} else if (kind == 6) { // subida
			const auto& v = views[rng() % views.size()];
			if (!threads || !v.fixed) Mix(Upload(v.off + (rng() % (v.size / 8)) * 8));
		} else if (kind == 7) { // el weave lee por la vista del emulador
			const uint64_t off = (rng() % (Size / 8)) * 8;
			if (!threads) Mix(__atomic_load_n(reinterpret_cast<uint64_t*>(g_alias + off), __ATOMIC_RELAXED));
		} else if (kind == 9) { // una llamada al sistema lee o escribe un bufer del juego (recv, ReadFile, una pila)
			const auto&    v     = views[rng() % views.size()];
			const uint64_t at    = (rng() % (v.size / Page)) * Page;
			const uint64_t bytes = std::min<uint64_t>(v.size - at, (1 + rng() % 4) * Page);
			if (g_bug != NoSystem) NativeMemory::CommitForSystem(reinterpret_cast<void*>(v.vaddr + at), bytes);
			for (uint64_t a = v.vaddr + at; a < v.vaddr + at + bytes; a += Page) {
				const uint32_t vi = g_view[GuestIndex(a)].load();
				if (vi == 0 || !g_sec[vi - 1].load()) _exit(26); // (en Windows: la llamada falla, o la pila mata el proceso)
			}
			Mix(2);
		} else { // quitar una vista no fija
			if (!movable.empty()) UnmapView(movable[rng() % movable.size()]);
		}
	}
	stop.store(true, std::memory_order_release);
	if (threads) {
		game.join();
		weave.join();
	}
	Result res;
	// Ninguna escritura del hilo del juego sin ver: todo granulo escrito esta marcado.
	if (threads)
		for (uint64_t k = 0; k < 4; k++)
			for (uint64_t gi = 0; gi < 16; gi++)
				if ((wrote_mask[k].load() >> gi) & 1u)
					if (!g_written[(k * (1u << 20u)) / G + gi].load()) res.code = 14;
	// Ademas: las subidas de todo lo escrito coinciden con lo que hay (ninguna a ceros de algo escrito sin ver).
	if (!threads) {
		std::vector<View> views;
		{
			std::lock_guard l(g_views_mutex);
			views = g_views;
		}
		for (const auto& v: views)
			for (uint64_t a = 0; a < v.size; a += 8) {
				const uint64_t off = v.off + a;
				Mix(Upload(off));
				const uint32_t vi = g_view[GuestIndex(v.vaddr + a)].load();
				if (vi != 0 && g_sec[vi - 1].load() && !g_written[off / G].load() &&
				    __atomic_load_n(reinterpret_cast<uint64_t*>(g_alias + off), __ATOMIC_RELAXED) != 0)
					res.code = 15; // (datos en un granulo que la memoria fresca cree sin escribir)
			}
	}
	for (uint64_t sp = 0; sp < PagesTotal; sp++) res.committed += g_sec[sp].load() ? Page : 0;
	res.sum     = g_sum;
	res.tracker = g_tracker_faults.load();
	if (g_lazy != nullptr) {
		res.deferred = g_lazy->DeferredBytes();
		res.armed    = g_lazy->ArmedBytes();
		res.by_guest = g_lazy->CommittedBy(LazyCommit::WhyGuest);
		res.by_emu   = g_lazy->CommittedBy(LazyCommit::WhyEmulator) + g_lazy->CommittedBy(LazyCommit::WhyReuse);
		res.recorded = g_lazy->Recorded();
		// Coherencia: lo que el comprometedor cree comprometido lo esta en la seccion, y al reves.
		for (uint64_t g = 0; g < Granules; g++) {
			bool all = true, none = true;
			for (uint64_t p = g * G / Page; p < (g + 1) * G / Page; p++) (g_sec[p].load() ? none : all) = false;
			if (g_c.IsSet(g) && !all) res.code = 16;
			if (g_lazy->State(g) == LazyCommit::Armed && !none) res.code = 17;
		}
	}
	return res;
}

static int Child(int mode, uint64_t seed, int ops, int bug, bool threads, Result* out) {
	int p[2];
	if (pipe(p) != 0) return -1;
	pid_t pid = fork();
	if (pid == 0) {
		g_bug = bug;
		struct sigaction sa {};
		sa.sa_sigaction = OnSegv;
		sa.sa_flags     = SA_SIGINFO | SA_NODEFER;
		sigaction(SIGSEGV, &sa, nullptr);
		Result r = Run(mode, seed, ops, threads);
		if (write(p[1], &r, sizeof(r)) != sizeof(r)) _exit(30);
		_exit(r.code);
	}
	close(p[1]);
	int st = 0;
	waitpid(pid, &st, 0);
	if (read(p[0], out, sizeof(*out)) != sizeof(*out)) *out = Result {};
	close(p[0]);
	return WIFEXITED(st) ? WEXITSTATUS(st) : 99;
}

int main(int argc, char** argv) {
	const bool tsan  = argc > 1 && (std::strcmp(argv[1], "tsan") == 0 || std::strcmp(argv[1], "hilos") == 0);
	const int  seeds = tsan ? 20 : 400, ops = tsan ? 2000 : 6000;
	int        fails = 0, cases = 0;
	double     c1 = 0, c2 = 0, defer = 0, armed = 0, byg = 0, bye = 0;
	for (uint64_t seed = 1; seed <= static_cast<uint64_t>(seeds) && !tsan; seed++) {
		Result a, b, c;
		const int ra = Child(0, seed, ops, None, false, &a), rb = Child(1, seed, ops, None, false, &b),
		          rc = Child(2, seed, ops, None, false, &c);
		cases++;
		c1 += static_cast<double>(b.committed);
		c2 += static_cast<double>(c.committed);
		defer += static_cast<double>(c.deferred);
		armed += static_cast<double>(c.armed);
		byg += static_cast<double>(c.by_guest);
		bye += static_cast<double>(c.by_emu);
		if (ra != 0 || rb != 0 || rc != 0 || a.sum != b.sum || a.sum != c.sum) {
			fails++;
			if (fails < 10)
				std::printf("semilla %llu: siempre %d, al proyectar %d, perezoso %d, sumas %s\n",
				            static_cast<unsigned long long>(seed), ra, rb, rc, a.sum == b.sum && a.sum == c.sum ? "=" : "!=");
		}
	}
	if (!tsan) {
		std::printf("equivalencia: %d semillas x %d ops x 3 modos, %d fallos\n", cases, ops, fails);
		std::printf("compromiso medio: al proyectar %.1f MiB, perezoso %.1f MiB (%.1f %% menos); dejado reservado %.1f MiB, "
		            "aun reservado %.1f, comprometido luego por el juego %.1f, por el emulador %.1f\n",
		            c1 / cases / 1048576, c2 / cases / 1048576, 100.0 * (1.0 - c2 / c1), defer / cases / 1048576,
		            armed / cases / 1048576, byg / cases / 1048576, bye / cases / 1048576);
	}
	// Concurrencia: hilo del juego y weave contra el principal.
	int tfails = 0, base_race = 0;
	for (uint64_t seed = 1; seed <= static_cast<uint64_t>(tsan ? 20 : 100); seed++) {
		Result r;
		const int rc = Child(2, seed, ops, None, true, &r);
		if (rc != 0) {
			tfails++;
			if (tfails < 10) std::printf("hilos semilla %llu: codigo %d\n", static_cast<unsigned long long>(seed), rc);
		}
		Result r1;
		if (Child(1, seed, ops, None, true, &r1) != 0) base_race++;
	}
	std::printf("concurrencia: %d semillas con hilo del juego y weave, %d fallos del perezoso; mem-nativa de hoy (sin "
	            "perezoso): %d con la carrera ya existente (fallo de la vista del emulador mientras otro hilo compromete)\n",
	            tsan ? 20 : 100, tfails, base_race);
	if (tsan) return tfails == 0 ? 0 : 1;
	const char* names[] = {"", "no guardar la proteccion pedida en reservado", "comprometer sin la proteccion guardada",
	                       "sin manejador de fallos del juego", "sin Forget al quitar una vista",
	                       "un camino de proteccion sin el filtro", "llamada al sistema sin CommitForSystem"};
	int caught = 0;
	for (int bug = 1; bug < BugCount; bug++) {
		int hit = 0;
		for (uint64_t seed = 1; seed <= 30; seed++) {
			Result a, b;
			Child(0, seed, ops, None, false, &a);
			const int rb = Child(2, seed, ops, bug, false, &b);
			Result t;
			const int rt = Child(2, seed, 1500, bug, true, &t);
			if (rb != 0 || a.sum != b.sum || rt != 0) hit++;
		}
		std::printf("error metido '%s': cazado en %d/30\n", names[bug], hit);
		if (hit > 0) caught++;
	}
	const bool ok = fails == 0 && tfails == 0 && caught == BugCount - 1;
	std::printf("RESULTADO: %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
