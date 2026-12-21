// (textura-final) Ver textura-final.h.
#include "local/textura-final.h"

#include "kernel/memory.h"
#include "local/local-platform.h"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <xxhash.h>

#if defined(KYTY_TEXTURA_FINAL_SIM)
// (Solo el simulador, tests/textura_final_sim.cpp: su reloj y su "sistema"; el exe no lo define.)
#include "textura-final-sim-so.h"
#define KYTY_TEXTURA_FINAL_DESCARTA 1
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define KYTY_TEXTURA_FINAL_DESCARTA 1
namespace TexturaFinal::So {
inline bool DescartarJuego(uint64_t a, uint64_t n) {
	return DiscardVirtualMemory(reinterpret_cast<void*>(a), n) == ERROR_SUCCESS;
}
inline bool Reset(uint64_t a, uint64_t n) {
	return VirtualAlloc(reinterpret_cast<void*>(a), n, MEM_RESET, PAGE_NOACCESS) != nullptr;
}
inline bool DescartarRespaldo(const uint8_t* p, uint64_t n) {
	return DiscardVirtualMemory(const_cast<uint8_t*>(p), n) == ERROR_SUCCESS;
}
inline void RecortarRespaldo(const uint8_t* p, uint64_t n) {
	(void)VirtualUnlock(const_cast<uint8_t*>(p), n);
}
inline void BajaPrioridad() {
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
}
inline std::chrono::milliseconds Vuelta() {
	return std::chrono::milliseconds(50);
}
} // namespace TexturaFinal::So
#endif

namespace TexturaFinal {

std::atomic<uint64_t> g_lo {UINT64_MAX}, g_hi {0};
std::atomic<bool>     g_parado {false};

Modo GetModo() {
	static const Modo modo = [] {
		const char* valor = std::getenv("KYTY_TEXTURA_FINAL");
		Modo        m     = Modo::Apagado;
		if (valor != nullptr && valor[0] == '1') m = Modo::Descartar;
		if (valor != nullptr && valor[0] == '2') m = Modo::Comprobar;
#if !defined(KYTY_TEXTURA_FINAL_SIM)
		// (21/12) Una linea al leer el interruptor, encendido o no: el log dice si la prueba lo tuvo puesto (antes solo
		// salia la linea de cada 30 s, y solo encendido: sin ella no se distinguia "apagado" de "sin datos").
		std::printf("[textura-final] %s (KYTY_TEXTURA_FINAL=%s)\n",
		            m == Modo::Descartar && PrefijoEncendido()
		                ? "ENCENDIDO modo 1, pero SIN EFECTO con KYTY_TEXTURE_PREFIX encendido (no marca ni descarta: seguro); linea cada 30 s"
		            : m == Modo::Descartar ? "ENCENDIDO modo 1: la RAM de las partes del streaming ya subidas vuelve a Windows; linea cada 30 s"
		            : m == Modo::Comprobar ? "modo 2 (comprobar): se cuenta lo que se devolveria, sin descartar; linea cada 30 s"
		                                   : "apagado (KYTY_TEXTURA_FINAL=1 lo enciende)",
		            valor != nullptr ? valor : "sin poner");
		std::fflush(stdout);
#endif
		return m;
	}();
	return modo;
}

int64_t AhoraNs() {
#if defined(KYTY_TEXTURA_FINAL_SIM)
	return So::Ahora();
#else
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

namespace {

// Una parte copiada espera EsperaApplyNs quieta antes de ser candidata (su subida a la GPU llega con su primera vista, ~1
// fotograma), y un rango marcado espera EsperaDescarteNs mas, con la GPU pasada de su subida, antes de descartarse.
constexpr int64_t  EsperaApplyNs     = 1'500'000'000;
constexpr int64_t  EsperaDescarteNs  = 3'000'000'000;
constexpr uint64_t Trozo             = uint64_t {64} << 10u; // descartes de 64 KiB (el bloqueo del working set, corto)
constexpr uint64_t MinBytes          = uint64_t {64} << 10u; // partes menores: no compensa
constexpr size_t   MaxPendientes     = 65536;
constexpr uint64_t SumaPorVuelta     = uint64_t {32} << 20u; // bytes sumados por vuelta (50 ms): <= 640 MiB/s
constexpr uint64_t DescartePorVuelta = uint64_t {16} << 20u; // bytes descartados por vuelta: <= 320 MiB/s
constexpr uint8_t  MaxIntentos       = 4;

struct Pendiente {
	Candidato c;
	uint64_t  seq = 0;
};

struct Motivo {
	const char* nombre = nullptr;
	uint64_t    veces  = 0, bytes = 0;
};

struct Estado {
	// El registro y las pendientes. Nadie lo tiene mientras hace una llamada lenta: el trabajador anota el trozo que
	// descarta (trozo_*) y suelta el mutex; quien vaya a terminar ESE rango espera en cv_trozo a que acabe.
	std::mutex              mutex;
	Registro                registro;
	std::deque<Pendiente>   pendientes;
	uint64_t                seq = 0, pend_lo = UINT64_MAX, pend_hi = 0;
	std::condition_variable cv, cv_trozo;
	uint64_t                trozo_rango = 0, trozo_gen = 0; // (gen 0: ninguno)
	bool                    hilo = false;
	std::vector<Motivo>     motivos;

	std::atomic<uint64_t> causas[static_cast<size_t>(Causa::Count)] {};
	std::atomic<uint64_t> apply_notas {0}, apply_bytes {0}, marcados {0}, marcados_bytes {0};
	std::atomic<uint64_t> desc_juego {0}, desc_reset {0}, desc_respaldo {0}, desc_rechazado {0}, desc_total {0};
	std::atomic<uint64_t> descartado_vivo {0}, descartable_vivo {0}, marcado_vivo {0};
	std::atomic<uint64_t> fallos_suma {0}, perdidas {0}, lecturas {0}, alias {0}, esperas {0};
	std::atomic<uint64_t> respaldo_lento {0};
	int64_t               siguiente_linea = 0;
};

Estado& E() {
	static auto* estado = new Estado; // (nunca se destruye: los hilos del juego pueden llamar al salir)
	return *estado;
}

// (mutex) Las cotas publicadas: los rangos finales y las partes pendientes (un gancho que llega con las de antes es un
// evento anterior a la marca: la marca lo comprueba de nuevo con la imagen bajo su cerrojo).
void PublicarCotas(Estado& e) {
	if (e.registro.Vacio() && e.pendientes.empty()) {
		e.pend_lo = UINT64_MAX;
		e.pend_hi = 0;
		g_lo.store(UINT64_MAX, std::memory_order_release);
		g_hi.store(0, std::memory_order_release);
		return;
	}
	g_lo.store(std::min(e.registro.Lo(), e.pend_lo), std::memory_order_release);
	g_hi.store(std::max(e.registro.Hi(), e.pend_hi), std::memory_order_release);
}

void Parar(const char* por_que, uint64_t addr, uint64_t size, uint64_t serial) {
	if (GetModo() == Modo::Descartar && !g_parado.exchange(true)) {
		std::printf("[textura-final] PARADO (no se marcan mas rangos esta sesion): %s en 0x%llx+0x%llx (imagen %llu)\n", por_que,
		            static_cast<unsigned long long>(addr), static_cast<unsigned long long>(size),
		            static_cast<unsigned long long>(serial));
		std::fflush(stdout);
	}
}

void Aviso(const char* que, uint64_t addr, uint64_t size, uint64_t serial, const char* donde) {
	static std::atomic<uint32_t> avisos {0};
	if (avisos.fetch_add(1, std::memory_order_relaxed) >= 16) return;
	std::printf("[textura-final] %s%s: 0x%llx+0x%llx imagen %llu (%s)\n", GetModo() == Modo::Comprobar ? "(comprobar) habria: " : "",
	            que, static_cast<unsigned long long>(addr), static_cast<unsigned long long>(size),
	            static_cast<unsigned long long>(serial), donde);
	std::fflush(stdout);
}

// Un rango con bytes ya devueltos (o que se habrian devuelto: modo 2).
bool ConDescarte(const Rango& r) {
	return r.descartado != 0 || r.descartable;
}

// (mutex) Lo que se quita de los vivos al terminar rangos. Terminar un rango con bytes devueltos por algo que no es soltar
// la memoria (liberar, desmapear, bajar de detalle, reaplicar: el juego ya no la usa o la reescribe entera) deja paginas
// a cero que la imagen podria volver a subir: se cuenta como perdida y se para.
void Quitados(Estado& e, const std::vector<Rango>& fuera, Causa causa) {
	for (const auto& r: fuera) {
		e.causas[static_cast<size_t>(causa)].fetch_add(1, std::memory_order_relaxed);
		e.marcado_vivo.fetch_sub(r.end - r.begin, std::memory_order_relaxed);
		if (r.descartado != 0) e.descartado_vivo.fetch_sub(r.descartado, std::memory_order_relaxed);
		if (r.descartable) e.descartable_vivo.fetch_sub(r.end - r.begin, std::memory_order_relaxed);
		const bool suelta = causa == Causa::Liberado || causa == Causa::Desmapeado || causa == Causa::Bajado ||
		                    causa == Causa::Reaplicado || causa == Causa::Imagen; // (Imagen: ImagenSeVa lo cuenta)
		if (!suelta && ConDescarte(r)) {
			e.perdidas.fetch_add(1, std::memory_order_relaxed);
			Aviso("PERDIDA (rango descartado terminado sin soltar la memoria)", r.begin, r.end - r.begin, r.serial, NombreCausa(causa));
			Parar("rango descartado terminado sin soltar la memoria", r.begin, r.end - r.begin, r.serial);
		}
	}
}

// (lock tomado) Si el trozo que el trabajador descarta ahora es de un rango que `quitaria(rango)` va a terminar, se
// espera a que acabe: despues, el trabajador ya no lo toca (busca el rango por su generacion).
template <typename F>
void EsperarTrozo(Estado& e, std::unique_lock<std::mutex>& lock, F&& quitaria) {
	for (;;) {
		if (e.trozo_gen == 0) return;
		const auto* r = e.registro.Buscar(e.trozo_rango, e.trozo_gen);
		if (r == nullptr || !quitaria(*r)) return;
		e.esperas.fetch_add(1, std::memory_order_relaxed);
		e.cv_trozo.wait(lock);
	}
}

// (mutex) Quita las partes pendientes que tocan [b, fin) / de la textura por encima de `parte`.
void QuitarPendientes(Estado& e, uint64_t b, uint64_t fin) {
	for (auto it = e.pendientes.begin(); it != e.pendientes.end();) {
		if (it->c.begin < fin && it->c.end > b) it = e.pendientes.erase(it);
		else ++it;
	}
}
void QuitarPendientesTextura(Estado& e, uint64_t textura, int32_t parte) {
	for (auto it = e.pendientes.begin(); it != e.pendientes.end();) {
		if (it->c.textura == textura && it->c.parte > parte) it = e.pendientes.erase(it);
		else ++it;
	}
}

// (mutex) Termina lo que toca [b, fin) y sus pendientes, esperado antes el trozo en curso si es de esos rangos.
void TerminarRango(Estado& e, std::unique_lock<std::mutex>& lock, uint64_t b, uint64_t fin, Causa causa) {
	EsperarTrozo(e, lock, [&](const Rango& r) { return r.begin < fin && r.end > b; });
	std::vector<Rango> fuera;
	if (e.registro.Terminar(b, fin, &fuera) != 0) Quitados(e, fuera, causa);
	QuitarPendientes(e, b, fin);
	PublicarCotas(e);
}

// ---------------------------------------------------------------------------------------------------------------------
// El trabajador (Kyty.TexturaFinal): sumas y descartes, fuera del hilo de render y del juego.
// ---------------------------------------------------------------------------------------------------------------------

enum class Tarea : uint8_t { Sumar, Comprobar, Descartar };
struct Trabajo {
	uint64_t begin = 0, end = 0, gen = 0;
	Tarea    tarea = Tarea::Sumar; // primera suma; segunda suma (y descarte); seguir descartando
	uint64_t suma  = 0;
	uint64_t hecho = 0; // bytes ya descartados (se sigue desde ahi)
};

// La suma de [b, fin) leida por la vista de respaldo (legible sea cual sea la proteccion del juego). False si no se pudo.
bool Sumar(uint64_t b, uint64_t fin, uint64_t* suma) {
	thread_local std::vector<std::pair<const uint8_t*, uint64_t>> piezas;
	piezas.clear();
	if (!Libs::LibKernel::Memory::TryGetBackingPieces(b, fin - b, piezas) || piezas.empty()) return false;
	XXH3_state_t* estado = XXH3_createState();
	if (estado == nullptr) return false;
	XXH3_64bits_reset(estado);
	uint64_t total = 0;
	for (const auto& [puntero, bytes]: piezas) {
		XXH3_64bits_update(estado, puntero, bytes);
		total += bytes;
	}
	*suma = XXH3_64bits_digest(estado);
	XXH3_freeState(estado);
	return total == fin - b;
}

// El trozo [a, a + n) de un rango aun final (begin, gen) se devuelve a Windows. Lo que toma otros cerrojos (espacio de
// direcciones, gestor de paginas, paginas leidas en caliente) va antes, fuera del mutex; con el mutex solo se comprueba
// que el rango sigue y se anota el trozo; las llamadas al sistema van sin el mutex, y quien vaya a terminar ESE rango
// espera a que acaben. False: el rango ya no es final o no es apto (hay que dejarlo). `rechazado`: Windows no quiso.
bool DescartarTrozo(Estado& e, uint64_t begin, uint64_t gen, uint64_t a, uint64_t n, bool* rechazado) {
	*rechazado = false;
#if defined(KYTY_TEXTURA_FINAL_DESCARTA)
	using namespace Libs::LibKernel::Memory;
	if (!IsUniqueGuestBackingRangeAcrossMappings(a, n)) return false; // (alias de memoria directa: otra vista lo veria)
	for (uint64_t p = a; p < a + n; p += Pagina)
		if (!GuestRangeWatched(p, Pagina)) return false; // (sin vigilancia: una escritura no terminaria el rango)
	thread_local std::vector<std::pair<const uint8_t*, uint64_t>> piezas;
	piezas.clear();
	if (!TryGetBackingPieces(a, n, piezas) || piezas.empty()) return false;
	for (const auto& [puntero, bytes]: piezas) DropHotReadsBacking(reinterpret_cast<uint64_t>(puntero), bytes);
	{
		std::lock_guard lock(e.mutex);
		if (e.registro.Buscar(begin, gen) == nullptr) return false;
		e.trozo_rango = begin;
		e.trozo_gen   = gen;
	}
	// 1) La vista del juego (la rapida: ~0,07 ms cada 256 KiB, demonsSoulsPageFree.cpp): suelta la pagina de las dos
	// vistas. Windows la rechaza si la pagina no se puede escribir (la vigilancia la deja de solo lectura).
	// 2) MEM_RESET (no mira la proteccion): limpias, salen de la RAM al recortar las dos vistas.
	// 3) La vista de respaldo (lenta: 3-20 ms cada 256 KiB con la seccion cambiando; se deja si tarda).
	int        metodo = 0;
	const bool lento  = e.respaldo_lento.load(std::memory_order_relaxed) >= 8;
	if (So::DescartarJuego(a, n)) {
		metodo = 1;
	} else if (So::Reset(a, n)) {
		metodo = 2;
	} else if (!lento) {
		const int64_t inicio = AhoraNs();
		uint64_t      hechos = 0;
		for (const auto& [puntero, bytes]: piezas)
			if (So::DescartarRespaldo(puntero, bytes)) hechos += bytes;
		if (AhoraNs() - inicio > 2'000'000) e.respaldo_lento.fetch_add(1, std::memory_order_relaxed);
		if (hechos == n) metodo = 3;
	}
	{
		std::lock_guard lock(e.mutex);
		e.trozo_gen = 0;
		auto* r     = e.registro.Buscar(begin, gen); // (sigue: quien lo terminaba espero)
		if (metodo != 0) {
			(metodo == 1 ? e.desc_juego : metodo == 2 ? e.desc_reset : e.desc_respaldo).fetch_add(n, std::memory_order_relaxed);
			e.desc_total.fetch_add(n, std::memory_order_relaxed);
			if (r != nullptr) {
				r->descartado += n;
				e.descartado_vivo.fetch_add(n, std::memory_order_relaxed);
			}
		} else {
			e.desc_rechazado.fetch_add(n, std::memory_order_relaxed);
			*rechazado = true;
		}
	}
	e.cv_trozo.notify_all();
	if (metodo != 0) {
		// Fuera de los working sets de las dos vistas: una pagina que ninguna tiene sale de la RAM (un recorte no pierde
		// nada: si alguien la tocara volveria, a ceros o con sus bytes).
		for (const auto& [puntero, bytes]: piezas) So::RecortarRespaldo(puntero, bytes);
		if (metodo != 1) TrimGuestRange(a, n);
	}
	return true;
#else
	// (Linux: el agujero en el memfd quita la pagina tambien de debajo de la proteccion de userfaultfd, y una escritura
	// despues no fallaria: no se descarta.)
	(void)e, (void)begin, (void)gen, (void)a, (void)n;
	*rechazado = true;
	return true;
#endif
}

void Trabajador() {
	LocalPlatform::SetThreadName("Kyty.TexturaFinal");
#if defined(KYTY_TEXTURA_FINAL_DESCARTA)
	So::BajaPrioridad();
#endif
	auto&                e = E();
	std::vector<Trabajo> trabajos;
	const auto           dejar = [&](const Trabajo& t, Causa causa) {
		std::unique_lock lock(e.mutex);
		if (e.registro.Buscar(t.begin, t.gen) == nullptr) return;
		std::vector<Rango> fuera;
		e.registro.TerminarUno(t.begin, t.gen, &fuera);
		Quitados(e, fuera, causa);
		PublicarCotas(e);
	};
	for (;;) {
		trabajos.clear();
		{
			std::unique_lock lock(e.mutex);
#if defined(KYTY_TEXTURA_FINAL_DESCARTA)
			e.cv.wait_for(lock, So::Vuelta());
#else
			e.cv.wait_for(lock, std::chrono::milliseconds(50));
#endif
			const auto ahora = AhoraNs();
			for (auto& [begin, r]: e.registro.Rangos()) {
				if (!r.suma_tomada) {
					trabajos.push_back({r.begin, r.end, r.gen, Tarea::Sumar, 0, 0});
				} else if (!r.descartable && r.gpu_lista && ahora - r.marcado_ns >= EsperaDescarteNs) {
					trabajos.push_back({r.begin, r.end, r.gen, Tarea::Comprobar, r.suma, 0});
				} else if (r.descartable && GetModo() == Modo::Descartar && r.descartado < r.end - r.begin &&
				           r.intentos < MaxIntentos) {
					trabajos.push_back({r.begin, r.end, r.gen, Tarea::Descartar, r.suma, r.descartado});
				}
			}
		}
		uint64_t sumado = 0, descartado = 0;
		for (auto& t: trabajos) {
			if (t.tarea == Tarea::Sumar) {
				// La primera suma: lo que la imagen tiene (estaba limpia y vigilada al marcarse; una escritura despues la
				// termina por su fallo de pagina).
				if (sumado >= SumaPorVuelta) continue;
				uint64_t   suma = 0;
				const bool ok   = Sumar(t.begin, t.end, &suma);
				sumado += t.end - t.begin;
				if (!ok) {
					dejar(t, Causa::NoApto);
					continue;
				}
				std::lock_guard lock(e.mutex);
				if (auto* r = e.registro.Buscar(t.begin, t.gen); r != nullptr) {
					r->suma        = suma;
					r->suma_tomada = true;
				}
				continue;
			}
			if (descartado >= DescartePorVuelta) continue;
			if (t.tarea == Tarea::Comprobar) {
				// La segunda suma (LARP_STREAMED_FINAL_CHECK de VODKA): la misma, o algo escribio sin que se viera.
				uint64_t   suma = 0;
				const bool ok   = Sumar(t.begin, t.end, &suma);
				{
					std::lock_guard lock(e.mutex);
					auto*           r = e.registro.Buscar(t.begin, t.gen);
					if (r == nullptr) continue;
					if (ok && suma == t.suma) {
						r->descartable = true;
						e.descartable_vivo.fetch_add(t.end - t.begin, std::memory_order_relaxed);
					} else if (ok) {
						e.fallos_suma.fetch_add(1, std::memory_order_relaxed);
						Aviso("comprobacion fallida (bytes cambiados sin aviso: no se descarta)", t.begin, t.end - t.begin,
						      r->serial, "suma");
					}
				}
				if (!ok || suma != t.suma) {
					dejar(t, ok ? Causa::Fallo : Causa::NoApto);
					continue;
				}
				if (GetModo() != Modo::Descartar) continue; // (modo 2: solo se cuenta)
			}
			// Los trozos que faltan, hasta el presupuesto de la vuelta.
			for (uint64_t a = t.begin + t.hecho; a < t.end && descartado < DescartePorVuelta;) {
				const uint64_t n         = std::min(Trozo - (a & (Trozo - 1)), t.end - a);
				bool           rechazado = false;
				const int64_t  inicio    = AhoraNs();
				if (!DescartarTrozo(e, t.begin, t.gen, a, n, &rechazado)) {
					dejar(t, Causa::NoApto);
					break;
				}
				if (rechazado) {
					std::lock_guard lock(e.mutex);
					if (auto* r = e.registro.Buscar(t.begin, t.gen); r != nullptr) r->intentos++;
					break; // (se reintenta en otra vuelta)
				}
				descartado += n;
				a += n;
				// Windows recortando (poca RAM): el bloqueo del working set tarda; se espera para no frenar al juego.
				if (AhoraNs() - inicio > 2'000'000) std::this_thread::sleep_for(std::chrono::milliseconds(100));
			}
		}
	}
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Ganchos
// ---------------------------------------------------------------------------------------------------------------------

void NotaApply(uint64_t destino, uint64_t bytes, uint64_t textura, int32_t parte) {
	if (!Activo() || bytes == 0) return;
	auto& e = E();
	e.apply_notas.fetch_add(1, std::memory_order_relaxed);
	e.apply_bytes.fetch_add(bytes, std::memory_order_relaxed);
	const uint64_t   b = (destino + Pagina - 1) & ~(Pagina - 1), fin = (destino + bytes) & ~(Pagina - 1);
	std::unique_lock lock(e.mutex);
	// Lo que fuera final ahi deja de serlo (la copia ya escribio: su fallo de escritura lo termino antes, normalmente).
	TerminarRango(e, lock, destino, destino + bytes, Causa::Reaplicado);
	if (fin > b && fin - b >= MinBytes && e.pendientes.size() < MaxPendientes && !g_parado.load(std::memory_order_relaxed)) {
		e.pendientes.push_back({{b, fin, textura, parte, AhoraNs()}, ++e.seq});
		e.pend_lo = std::min(e.pend_lo, b);
		e.pend_hi = std::max(e.pend_hi, fin);
	}
	PublicarCotas(e);
}

void NotaBajada(uint64_t textura, int32_t parte) {
	if (!Activo()) return;
	auto&            e = E();
	std::unique_lock lock(e.mutex);
	EsperarTrozo(e, lock, [&](const Rango& r) { return r.textura == textura && r.parte > parte; });
	std::vector<Rango> fuera;
	if (e.registro.TerminarTextura(textura, parte, &fuera) != 0) Quitados(e, fuera, Causa::Bajado);
	QuitarPendientesTextura(e, textura, parte);
	PublicarCotas(e);
}

void TerminarLento(uint64_t addr, uint64_t size, Causa causa) {
	auto&            e = E();
	std::unique_lock lock(e.mutex);
	TerminarRango(e, lock, addr, addr + size, causa);
}

bool RestarExcepto(uint64_t b, uint64_t fin, uint64_t escrito_b, uint64_t escrito_e, Causa causa,
                   std::vector<std::pair<uint64_t, uint64_t>>& fuera) {
	const uint64_t lo = std::min(b, escrito_b), hi = std::max(fin, escrito_e);
	if (!PuedeSolapar(lo, hi - lo)) return false;
	auto&            e = E();
	std::unique_lock lock(e.mutex);
	if (escrito_e > escrito_b) TerminarRango(e, lock, escrito_b, escrito_e, causa);
	const bool hay = e.registro.Solapa(b, fin);
	if (hay) e.registro.Restar(b, fin, fuera);
	return hay;
}

bool TieneLento(uint64_t addr, uint64_t size) {
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	return e.registro.Solapa(addr, addr + size);
}

void ImagenSeVa(uint64_t addr, uint64_t size, uint64_t serial, const char* donde) {
	if (!PuedeSolapar(addr, size)) return;
	auto&            e   = E();
	const uint64_t   fin = addr + size;
	std::unique_lock lock(e.mutex);
	EsperarTrozo(e, lock, [&](const Rango& r) { return r.serial == serial && r.begin < fin && r.end > addr; });
	std::vector<Rango> fuera;
	if (e.registro.TerminarImagen(serial, addr, fin, &fuera) == 0) return;
	bool perdida = false;
	for (const auto& r: fuera) perdida = perdida || ConDescarte(r);
	Quitados(e, fuera, Causa::Imagen);
	PublicarCotas(e);
	if (!perdida) return;
	e.perdidas.fetch_add(1, std::memory_order_relaxed);
	Aviso("PERDIDA (la imagen se va o se subira entera con rangos descartados)", addr, size, serial, donde);
	Parar("una imagen con rangos descartados se fue o se subira entera", addr, size, serial);
}

void ImagenNueva(uint64_t addr, uint64_t size, uint64_t serial) {
	if (!PuedeSolapar(addr, size)) return;
	auto&            e   = E();
	const uint64_t   fin = addr + size;
	std::unique_lock lock(e.mutex);
	if (!e.registro.Solapa(addr, fin)) return;
	EsperarTrozo(e, lock, [&](const Rango& r) { return r.begin < fin && r.end > addr; });
	const bool         perdida = e.registro.SolapaDescartado(addr, fin);
	std::vector<Rango> fuera;
	e.registro.Terminar(addr, fin, &fuera);
	Quitados(e, fuera, Causa::Imagen);
	PublicarCotas(e);
	e.alias.fetch_add(1, std::memory_order_relaxed);
	if (!perdida) return;
	e.perdidas.fetch_add(1, std::memory_order_relaxed);
	Aviso("PERDIDA (otra imagen encima de rangos descartados)", addr, size, serial, "alias");
	Parar("otra imagen encima de rangos descartados", addr, size, serial);
}

void LecturaLenta(uint64_t addr, uint64_t size, const char* quien) {
	// (Solo se cuenta, y sin esperar a nadie: una subida de bufer o de imagen puede leer un trozo mayor que lo que usa; lo
	// que de verdad subiria ceros a una imagen lo cuentan ImagenSeVa, ImagenNueva y Quitados.)
	auto&            e = E();
	std::unique_lock lock(e.mutex, std::try_to_lock);
	if (!lock.owns_lock() || !e.registro.SolapaDescartado(addr, addr + size)) return;
	e.lecturas.fetch_add(1, std::memory_order_relaxed);
	Aviso("lectura de un rango descartado (sin perdida conocida)", addr, size, 0, quien);
}

// ---------------------------------------------------------------------------------------------------------------------
// Hilo de la GPU
// ---------------------------------------------------------------------------------------------------------------------

void SacarPendientes(std::vector<Candidato>& fuera, size_t max) {
	fuera.clear();
	if (!Activo()) return;
	auto&           e      = E();
	const auto      limite = AhoraNs() - EsperaApplyNs;
	std::lock_guard lock(e.mutex);
	for (const auto& p: e.pendientes) {
		if (fuera.size() >= max || p.c.ns > limite) break; // (en orden de llegada)
		fuera.push_back(p.c);
	}
}

void Rechazar(const char* motivo, uint64_t bytes) {
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	for (auto& m: e.motivos)
		if (m.nombre == motivo || std::strcmp(m.nombre, motivo) == 0) {
			m.veces++;
			m.bytes += bytes;
			return;
		}
	if (e.motivos.size() < 32) e.motivos.push_back({motivo, 1, bytes});
}

bool Marcar(const Candidato& candidato, uint64_t serial, uint64_t imagen, uint64_t tick) {
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	// Sigue pendiente (nada lo termino desde que se saco): se quita de las pendientes y pasa a final.
	auto it = e.pendientes.begin();
	for (; it != e.pendientes.end(); ++it)
		if (it->c.begin == candidato.begin && it->c.end == candidato.end && it->c.ns == candidato.ns) break;
	if (it == e.pendientes.end()) return false;
	e.pendientes.erase(it);
	if (g_parado.load(std::memory_order_relaxed)) {
		PublicarCotas(e);
		return false;
	}
	Rango r;
	r.begin      = candidato.begin;
	r.end        = candidato.end;
	r.textura    = candidato.textura;
	r.parte      = candidato.parte;
	r.serial     = serial;
	r.imagen     = imagen;
	r.tick       = tick;
	r.marcado_ns = AhoraNs();
	const bool ok = e.registro.Anadir(r) != nullptr;
	if (ok) {
		e.marcados.fetch_add(1, std::memory_order_relaxed);
		e.marcados_bytes.fetch_add(r.end - r.begin, std::memory_order_relaxed);
		e.marcado_vivo.fetch_add(r.end - r.begin, std::memory_order_relaxed);
		if (!e.hilo) {
			e.hilo = true;
			std::thread(Trabajador).detach();
		}
	}
	PublicarCotas(e);
	return ok;
}

void Soltar(const Candidato& candidato) {
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	for (auto it = e.pendientes.begin(); it != e.pendientes.end(); ++it)
		if (it->c.begin == candidato.begin && it->c.end == candidato.end && it->c.ns == candidato.ns) {
			e.pendientes.erase(it);
			break;
		}
	PublicarCotas(e);
}

void Imagenes(std::vector<std::pair<uint64_t, uint64_t>>& fuera) {
	fuera.clear();
	if (!Activo()) return;
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	for (const auto& [begin, r]: e.registro.Rangos())
		if (fuera.empty() || fuera.back().first != r.imagen) fuera.emplace_back(r.imagen, r.serial);
}

void GpuListos(bool (*libre)(void* ctx, uint64_t tick), void* ctx) {
	if (!Activo()) return;
	auto&           e = E();
	std::lock_guard lock(e.mutex);
	bool            alguno = false;
	for (auto& [begin, r]: e.registro.Rangos()) {
		if (r.gpu_lista) continue;
		if (libre(ctx, r.tick)) {
			r.gpu_lista = true;
			alguno      = true;
		}
	}
	if (alguno) e.cv.notify_one();
}

uint64_t Perdidas() {
	return E().perdidas.load(std::memory_order_relaxed);
}

void Linea() {
	if (!Activo()) return;
	auto&         e     = E();
	const int64_t ahora = AhoraNs();
	if (e.siguiente_linea == 0) e.siguiente_linea = ahora + 30'000'000'000;
	if (ahora < e.siguiente_linea) return;
	e.siguiente_linea = ahora + 30'000'000'000;
	size_t      rangos = 0, pendientes = 0;
	std::string motivos;
	{
		std::lock_guard lock(e.mutex);
		rangos     = e.registro.Cuantos();
		pendientes = e.pendientes.size();
		for (auto& m: e.motivos) {
			if (m.veces == 0) continue;
			motivos += std::string(" ") + m.nombre + "=" + std::to_string(m.veces) + " (" +
			           std::to_string((m.bytes + (uint64_t {1} << 19u)) >> 20u) + " MiB)";
			m.veces = 0;
			m.bytes = 0;
		}
	}
	const auto mib = [](uint64_t bytes) { return static_cast<double>(bytes) / (1024.0 * 1024.0); };
	const auto c   = [&](Causa causa) {
		return static_cast<unsigned long long>(e.causas[static_cast<size_t>(causa)].load(std::memory_order_relaxed));
	};
	const bool comprobar = GetModo() == Modo::Comprobar;
	if (PrefijoEncendido() && !comprobar) {
		static bool dicho = false;
		if (!std::exchange(dicho, true))
			std::printf("[textura-final] con KYTY_TEXTURE_PREFIX encendido no se marca ni se descarta nada: cada parte nueva "
			            "hace una imagen nueva que se sube entera desde la RAM (lo descartado saldria negro); 'apta-con-prefijo' "
			            "es lo que se devolveria con la sucesion de imagenes hecha\n");
	}
	std::printf("[textura-final] modo %d%s: RAM devuelta ahora %.0f MiB (en total %.0f MiB; vista del juego %.0f, reset %.0f, "
	            "respaldo %.0f, rechazados %.0f MiB)%s; rangos finales %zu (%.0f MiB marcados, %.0f MiB comprobados), "
	            "pendientes %zu; partes copiadas %llu (%.0f MiB), marcadas %llu (%.0f MiB); no aptas en 30 s:%s; terminados: "
	            "liberado %llu desmapeado %llu reaplicado %llu bajado %llu escrito %llu host %llu imagen %llu fallo %llu "
	            "no-apto %llu; comprobaciones fallidas %llu (debe 0); PERDIDAS %llu (debe 0); lecturas de descartados %llu "
	            "(informativo); alias %llu; esperas %llu\n",
	            static_cast<int>(GetModo()), g_parado.load() ? " PARADO" : "", mib(e.descartado_vivo.load()),
	            mib(e.desc_total.load()), mib(e.desc_juego.load()), mib(e.desc_reset.load()), mib(e.desc_respaldo.load()),
	            mib(e.desc_rechazado.load()),
	            comprobar ? " [modo 2: no se descarta nada; 'comprobados' = lo que se habria devuelto]" : "", rangos,
	            mib(e.marcado_vivo.load()), mib(e.descartable_vivo.load()), pendientes,
	            static_cast<unsigned long long>(e.apply_notas.load()), mib(e.apply_bytes.load()),
	            static_cast<unsigned long long>(e.marcados.load()), mib(e.marcados_bytes.load()),
	            motivos.empty() ? " ninguna" : motivos.c_str(), c(Causa::Liberado), c(Causa::Desmapeado), c(Causa::Reaplicado),
	            c(Causa::Bajado), c(Causa::Escrito), c(Causa::Host), c(Causa::Imagen), c(Causa::Fallo), c(Causa::NoApto),
	            static_cast<unsigned long long>(e.fallos_suma.load()), static_cast<unsigned long long>(e.perdidas.load()),
	            static_cast<unsigned long long>(e.lecturas.load()), static_cast<unsigned long long>(e.alias.load()),
	            static_cast<unsigned long long>(e.esperas.load()));
	std::fflush(stdout);
}

} // namespace TexturaFinal
