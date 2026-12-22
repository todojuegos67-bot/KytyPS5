#ifndef EMULATOR_SRC_LOCAL_PARPADEO_CAUSA_H_
#define EMULATOR_SRC_LOCAL_PARPADEO_CAUSA_H_

// (parpadeo-23) Lo que el emulador deja sin dibujar, dicho solo en el log: que, por que, a que hora y cuantos fotogramas. Los
// fallos graficos duran un instante: el jugador ve "un parpadeo" y no puede decir mas. Una linea al empezar cada racha y otra al
// acabar:
//   [parpadeo-causa] 20:16:03 (184.8 s) EMPIEZA: despacho de computo sin hacer: su pipeline se esta compilando | 6be32a28a3623a8b
//   [parpadeo-causa] 20:16:04 (186.0 s) ACABA: ... | 6be32a28a3623a8b: 47 fotogramas, 94 veces, 1221 ms
// Solo se apunta donde ya se ha decidido no dibujar algo (nunca en el camino normal), asi que jugando sin fallos cuesta mirar un
// numero por fotograma. KYTY_PARPADEO_CAUSA=0: nada. Politica pura (sin Vulkan ni reloj propio) para probarla:
// tests/ParpadeoCausaTests.cpp.

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <mutex>

namespace ParpadeoCausa {

enum Causa : uint8_t {
	DespachoCompilando, // KYTY_FMASK_FONDO: la luz de las particulas
	DespachoSinTablas,  // sus tablas de recursos no se evaluaron
	DibujoSinTablas,
	ImagenSinMemoria,   // la GPU no pudo crear la textura: en su lugar, una vacia (negra)
	ImagenSinAcuerdo,   // dos vistas de la misma memoria se quitan la una a la otra: una vacia
	TexturaCercana,     // soltada por el colector con menos de un segundo sin usar, o vuelta a pedir antes de un segundo
	Causas
};
constexpr const char* Nombre[Causas] = {
    "despacho de computo sin hacer: su pipeline se esta compilando",
    "despacho de computo sin hacer: sus tablas de recursos no se evaluaron",
    "dibujo sin hacer: sus tablas de recursos no se evaluaron",
    "textura vacia en lugar de la suya: la GPU no pudo crearla (sin memoria de video)",
    "textura vacia en lugar de la suya: dos imagenes de la misma memoria no se ponen de acuerdo",
    "textura en uso soltada o rehecha por el colector de video",
};

constexpr uint32_t Rachas    = 64;  // a la vez; las demas solo se cuentan
constexpr uint64_t Silencio  = 30;  // fotogramas sin repetirse: la racha acabo
constexpr uint32_t LineasMax = 600; // por sesion

struct Racha {
	uint64_t clave = 0, desde_ns = 0, hasta_ns = 0, primero = 0, ultimo = 0, veces = 0, fotogramas = 0;
	Causa    causa = Causas;
	bool     viva = false;
};

class Registro {
public:
	// Hilo que sea. `empieza`: la racha nueva (para su linea); null: ya estaba, o no hay sitio.
	const Racha* Nota(Causa causa, uint64_t clave, uint64_t fotograma, uint64_t ns) {
		Racha* libre = nullptr;
		for (auto& r: m_rachas) {
			if (!r.viva) {
				if (libre == nullptr) libre = &r;
				continue;
			}
			if (r.causa != causa || r.clave != clave) continue;
			r.veces++;
			if (r.ultimo != fotograma) r.fotogramas++, r.ultimo = fotograma;
			r.hasta_ns = ns;
			return nullptr;
		}
		if (libre == nullptr) return m_sin_sitio++, nullptr;
		*libre = {clave, ns, ns, fotograma, fotograma, 1, 1, causa, true};
		m_vivas++;
		return libre;
	}
	// Una vez por fotograma si Vivas() != 0. `acaba(racha)` por cada una que lleva Silencio fotogramas sin repetirse.
	template <typename Acaba>
	void Fotograma(uint64_t fotograma, Acaba&& acaba) {
		for (auto& r: m_rachas) {
			if (!r.viva || fotograma < r.ultimo + Silencio) continue;
			r.viva = false;
			m_vivas--;
			acaba(static_cast<const Racha&>(r));
		}
	}
	[[nodiscard]] uint32_t Vivas() const { return m_vivas; }
	[[nodiscard]] uint64_t SinSitio() const { return m_sin_sitio; }

private:
	std::array<Racha, Rachas> m_rachas {};
	uint32_t                  m_vivas     = 0;
	uint64_t                  m_sin_sitio = 0;
};

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PARPADEO_CAUSA");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}

namespace detalle {
struct Estado {
	std::mutex            mutex;
	Registro              registro;
	uint32_t              lineas = 0;
	std::atomic<uint32_t> vivas {0}; // (lo unico que se mira cada fotograma)
	std::atomic<uint64_t> fotograma {0};
	const std::chrono::steady_clock::time_point inicio = std::chrono::steady_clock::now();
};
inline Estado& E() {
	static Estado* const e = new Estado();
	return *e;
}
inline void Linea(Estado& e, const char* que, const Racha& r, uint64_t ns) {
	if (e.lineas >= LineasMax) return;
	char              hora[16] = "?";
	const std::time_t ahora    = std::time(nullptr);
	std::tm           local {};
#if defined(_WIN32)
	const bool ok = localtime_s(&local, &ahora) == 0;
#else
	const bool ok = localtime_r(&ahora, &local) != nullptr;
#endif
	if (ok) std::strftime(hora, sizeof(hora), "%H:%M:%S", &local);
	std::printf("[parpadeo-causa] %s (%.1f s) %s: %s | %016llx", hora, static_cast<double>(ns) / 1e9, que, Nombre[r.causa],
	            static_cast<unsigned long long>(r.clave));
	if (!r.viva)
		std::printf(": %llu fotogramas, %llu veces, %.0f ms", static_cast<unsigned long long>(r.fotogramas),
		            static_cast<unsigned long long>(r.veces), static_cast<double>(r.hasta_ns - r.desde_ns) / 1e6);
	std::printf("%s\n", ++e.lineas == LineasMax ? " (y ya no se dicen mas en esta sesion)" : "");
}
inline uint64_t Ns(const Estado& e) {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - e.inicio).count());
}
} // namespace detalle

// Donde se deja de dibujar algo. `clave`: el shader, o la direccion de la textura.
inline void Nota(Causa causa, uint64_t clave) {
	if (!Encendido()) return;
	auto&           e  = detalle::E();
	const uint64_t  ns = detalle::Ns(e);
	std::lock_guard lock(e.mutex);
	if (const auto* nueva = e.registro.Nota(causa, clave, e.fotograma.load(std::memory_order_relaxed), ns)) detalle::Linea(e, "EMPIEZA", *nueva, ns);
	e.vivas.store(e.registro.Vivas(), std::memory_order_relaxed);
}

// El hilo de la GPU, una vez por fotograma.
inline void Fotograma() {
	auto&          e = detalle::E();
	const uint64_t f = e.fotograma.load(std::memory_order_relaxed) + 1;
	e.fotograma.store(f, std::memory_order_relaxed);
	if (e.vivas.load(std::memory_order_relaxed) == 0) [[likely]] return;
	const uint64_t  ns = detalle::Ns(e);
	std::lock_guard lock(e.mutex);
	e.registro.Fotograma(f, [&](const Racha& r) { detalle::Linea(e, "ACABA", r, ns); });
	e.vivas.store(e.registro.Vivas(), std::memory_order_relaxed);
}

} // namespace ParpadeoCausa

#endif // EMULATOR_SRC_LOCAL_PARPADEO_CAUSA_H_
