// (menu-22) Los ajustes del menu en vivo, sin GPU ni juego: las tres maquinas puras (local/fg-vivo.h, tamano-vivo.h y
// ajuste-vivo.h) con millones de cambios al azar, fallos y tiempos al azar, y la cuenta de cada recurso.
//   prueba [cambios] [semilla]     (run.sh la compila normal, con TSan y con cada fallo metido a proposito)
#include "local/ajuste-vivo.h"
#include "local/fg-vivo.h"
#include "local/tamano-vivo.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <thread>
#include <vector>

#define EXIGE(c, ...)                                      \
	do {                                                   \
		if (!(c)) {                                        \
			std::printf("FALLO %s:%d %s: ", __FILE__, __LINE__, #c); \
			std::printf(__VA_ARGS__);                      \
			std::printf("\n");                             \
			std::exit(1);                                  \
		}                                                  \
	} while (0)

namespace {
std::mt19937_64 g_azar;
bool            Suerte(double p) { return std::uniform_real_distribution<double>(0, 1)(g_azar) < p; }
uint32_t        Entre(uint32_t a, uint32_t b) { return a + static_cast<uint32_t>(g_azar() % (b - a + 1)); }

// ---------------------------------------------------------------- 1. FG, VSync y swapchain (FgVivo::Cambiador)
using namespace FgVivo;
enum Clase { Swapchain, Imagen, Vista, Semaforo, ContextoFfx, ContextoFg, SinHud, RecursosDlssg, Clases };
struct Gpu {
	uint64_t ahora = 0; // lo que la GPU ha terminado
	struct Recurso {
		bool     vivo = false;
		uint64_t usado_hasta = 0;
	};
	std::vector<Recurso> todos[Clases];
	uint64_t             creados[Clases] {}, destruidos[Clases] {};
	size_t Crear(Clase c) {
		++creados[c];
		for (size_t i = 0; i < todos[c].size(); ++i)
			if (!todos[c][i].vivo) return todos[c][i] = {true, 0}, i;
		todos[c].push_back({true, 0});
		return todos[c].size() - 1;
	}
	void Usar(Clase c, uint64_t hasta) {
		for (auto& r: todos[c])
			if (r.vivo) r.usado_hasta = std::max(r.usado_hasta, hasta);
	}
	void Esperar() {
		for (auto& c: todos)
			for (auto& r: c)
				if (r.vivo) ahora = std::max(ahora, r.usado_hasta);
	}
	void DestruirTodos(Clase c) {
		for (auto& r: todos[c]) {
			if (!r.vivo) continue;
			EXIGE(r.usado_hasta <= ahora, "clase %d destruida con la GPU usandola", c);
			r.vivo = false;
			++destruidos[c];
		}
	}
	uint32_t Vivos(Clase c) const {
		uint32_t n = 0;
		for (const auto& r: todos[c]) n += r.vivo;
		return n;
	}
};

struct Ops {
	Gpu    gpu;
	double fallo = 0.0, fallo_basico = 0.0;
	bool   ventana = true, minimiza_a_mitad = false;
	bool   ganchos_dlssg = false, dueno_ffx = false, generando = false;
	Modo   real; // el del swapchain que hay

	uint32_t Imagenes(const Modo& m) const { return m.cola_corta ? 2 : 3; }
	bool     HaySwapchain() const { return gpu.Vivos(Swapchain) != 0; }

	bool VentanaLista() const { return ventana; }
	void Parar(const Modo& m) {
		EXIGE(HaySwapchain(), "parar sin swapchain");
		EXIGE(ventana, "minimizada, y se deshace la presentacion");
		EXIGE(m == real, "parar un modo que no es el que corre");
		generando = false;
		if (m.motor == Motor::Dlssg) gpu.Esperar(), gpu.DestruirTodos(RecursosDlssg);
	}
	void DestruirSwapchain() {
		EXIGE(!generando, "el swapchain se va con la FG generando");
		gpu.Esperar();
		if (dueno_ffx)
			for (const Clase c: {ContextoFfx, ContextoFg, SinHud}) gpu.DestruirTodos(c);
		for (const Clase c: {Vista, Semaforo, Imagen, Swapchain}) gpu.DestruirTodos(c);
	}
	void Soltar(Motor m) {
		EXIGE(!HaySwapchain(), "ganchos o contextos quitados con el swapchain vivo");
		if (m == Motor::Dlssg) ganchos_dlssg = false;
		if (m == Motor::Ffx) dueno_ffx = false;
	}
	bool Preparar(const Modo& m) {
		EXIGE(!HaySwapchain(), "preparar con el swapchain viejo vivo");
		EXIGE(!ganchos_dlssg && !dueno_ffx, "un motor nuevo con el viejo sin soltar");
		if (Suerte(m == Modo {} ? fallo_basico : fallo)) return false;
		if (m.motor == Motor::Dlssg) ganchos_dlssg = true;
		if (m.motor == Motor::Ffx) dueno_ffx = true;
		return true;
	}
	Creado CrearSwapchain(const Modo& m) {
		EXIGE(!HaySwapchain(), "dos swapchains en la misma ventana");
		EXIGE(ganchos_dlssg == (m.motor == Motor::Dlssg) && dueno_ffx == (m.motor == Motor::Ffx), "swapchain con los ganchos de otro motor");
		if (minimiza_a_mitad) ventana = false, minimiza_a_mitad = false;
		if (!ventana) return Creado::SinVentana;
		const double p = m == Modo {} ? fallo_basico : fallo;
		if (Suerte(p)) return Creado::No;
		(void)gpu.Crear(Swapchain);
		if (m.motor == Motor::Ffx) (void)gpu.Crear(ContextoFfx);
		for (uint32_t i = 0; i < Imagenes(m); ++i) {
			(void)gpu.Crear(Imagen);
			if (Suerte(p / 3)) return Creado::No; // (a medio crear)
			(void)gpu.Crear(Vista), (void)gpu.Crear(Semaforo), (void)gpu.Crear(Semaforo);
		}
		real      = m;
		generando = m.motor != Motor::Ninguno;
		return Creado::Si;
	}
	bool Ajustar(const Modo& m) {
		EXIGE(HaySwapchain() && real.motor == Motor::Dlssg && m.motor == Motor::Dlssg, "multiplicador sin DLSS-G");
		real.generados = m.generados, real.dinamico = m.dinamico;
		return true;
	}
	void Presentar() {
		EXIGE(HaySwapchain(), "presentar sin swapchain");
		if (generando) { // (perezosos: al primer fotograma con entradas)
			if (real.motor == Motor::Ffx && gpu.Vivos(ContextoFg) == 0) {
				(void)gpu.Crear(ContextoFg);
				for (int i = 0; i < 3; ++i) (void)gpu.Crear(SinHud);
			}
			if (real.motor == Motor::Dlssg && gpu.Vivos(RecursosDlssg) == 0) (void)gpu.Crear(RecursosDlssg);
		}
		for (int c = 0; c < Clases; ++c) gpu.Usar(static_cast<Clase>(c), gpu.ahora + Entre(1, 4));
		gpu.ahora += Entre(0, 2);
	}
	// Ni un recurso de mas ni de menos que recien arrancado asi.
	void Cuadra(const Modo& m) const {
		EXIGE(gpu.Vivos(Swapchain) == 1 && gpu.Vivos(Imagen) == Imagenes(m) && gpu.Vivos(Vista) == Imagenes(m) && gpu.Vivos(Semaforo) == 2 * Imagenes(m),
		      "swapchain %u, imagenes %u", gpu.Vivos(Swapchain), gpu.Vivos(Imagen));
		EXIGE(gpu.Vivos(ContextoFfx) == (m.motor == Motor::Ffx ? 1u : 0u), "contextos de FFX %u", gpu.Vivos(ContextoFfx));
		EXIGE(gpu.Vivos(ContextoFg) <= (m.motor == Motor::Ffx ? 1u : 0u) && gpu.Vivos(SinHud) <= (m.motor == Motor::Ffx ? 3u : 0u), "contexto de FG de mas");
		EXIGE(gpu.Vivos(RecursosDlssg) <= (m.motor == Motor::Dlssg ? 1u : 0u), "recursos de DLSS-G de mas");
		EXIGE(ganchos_dlssg == (m.motor == Motor::Dlssg) && dueno_ffx == (m.motor == Motor::Ffx), "ganchos que no son de este motor");
	}
};

Modo AlAzar() {
	Modo m;
	switch (Entre(0, 3)) {
		case 0: break;
		case 1: m.motor = Motor::Ffx, m.generados = static_cast<int>(Entre(1, 3)), m.dinamico = m.generados == 3 && Suerte(0.5); break;
		default: m.motor = Motor::Dlssg, m.generados = static_cast<int>(Entre(1, 5)); break;
	}
	m.presentar  = Suerte(0.5) ? 0 : 2;
	m.cola_corta = Suerte(0.3);
	return m;
}

void ProbarFg(uint64_t cambios) {
	uint64_t hechos = 0, vueltos = 0, basicos = 0, aplazados = 0, sin_ventana = 0, fatales = 0, partidas = 0;
	while (hechos + vueltos + basicos < cambios) {
		++partidas;
		Ops  ops;
		Modo inicial = AlAzar();
		EXIGE(ops.Preparar(inicial) && ops.CrearSwapchain(inicial) == Creado::Si, "arranque");
		Cambiador<Ops> maquina(inicial);
		ops.fallo        = Suerte(0.5) ? 0.0 : 0.15;
		ops.fallo_basico = Suerte(0.02) ? 0.3 : 0.0;
		Modo     quiere = inicial;
		uint64_t pedido = 0, visto = 0;
		const auto fotograma = [&] { // como Presenter::Impl::AplicarAjuste y Present
			if (pedido != visto || maquina.SinSwapchain()) {
				const Modo      antes = maquina.Activo();
				const Resultado r     = maquina.Paso(ops, quiere);
				switch (r) {
					case Resultado::Aplazado: ++aplazados; break;
					case Resultado::SinVentana:
						++sin_ventana, visto = pedido;
						EXIGE(!ops.HaySwapchain(), "SinVentana con swapchain");
						return;
					case Resultado::Fatal: // (se reintenta al siguiente)
						++fatales, visto = pedido;
						EXIGE(ops.fallo_basico > 0.0 && !ops.HaySwapchain(), "ni el swapchain simple, sin que nada falle");
						return;
					case Resultado::Igual: visto = pedido; break;
					case Resultado::Hecho:
						++hechos, visto = pedido;
						EXIGE(maquina.Activo() == quiere, "hecho, pero no lo pedido");
						break;
					case Resultado::Vuelto:
						++vueltos, visto = pedido;
						EXIGE(ops.fallo > 0.0 || ops.fallo_basico > 0.0, "vuelto sin ningun fallo");
						break;
					case Resultado::Basico: ++basicos, visto = pedido; break;
				}
				if (r != Resultado::Aplazado) {
					EXIGE(!maquina.SinSwapchain() && maquina.Activo() == ops.real, "la maquina cree otro modo del que hay");
					ops.Cuadra(maquina.Activo());
				} else {
					EXIGE(maquina.Activo() == antes, "aplazado, pero cambio");
				}
			}
			if (ops.ventana) ops.Presentar();
		};
		for (uint32_t i = 0, n = Entre(20, 400); i < n; ++i) {
			if (Suerte(0.35))
				for (uint32_t rafaga = Suerte(0.2) ? Entre(2, 8) : 1; rafaga != 0; --rafaga) quiere = AlAzar(), ++pedido;
			if (Suerte(0.05)) ops.ventana = !ops.ventana;
			if (Suerte(0.05)) ops.minimiza_a_mitad = true;
			fotograma();
		}
		// En calma: lo ultimo pedido, tal cual.
		ops.fallo = ops.fallo_basico = 0.0, ops.ventana = true, ops.minimiza_a_mitad = false;
		quiere = AlAzar(), ++pedido;
		fotograma(), fotograma();
		EXIGE(!maquina.SinSwapchain() && maquina.Activo() == quiere && ops.real == quiere, "al final no hay lo pedido");
		ops.Cuadra(quiere);
		if (quiere.motor != Motor::Ninguno) ops.Parar(maquina.Activo());
		ops.DestruirSwapchain();
		for (int c = 0; c < Clases; ++c)
			EXIGE(ops.gpu.creados[c] == ops.gpu.destruidos[c], "clase %d: %llu creados, %llu destruidos", c,
			      static_cast<unsigned long long>(ops.gpu.creados[c]), static_cast<unsigned long long>(ops.gpu.destruidos[c]));
	}
	std::printf("FG / VSync: %llu cambios hechos, %llu vueltos atras, %llu a lo basico, %llu aplazados (minimizada), %llu sin ventana a mitad, %llu sin ningun swapchain y reintentados; "
	            "%llu partidas; 0 fugas, 0 usos despues de soltar\n",
	            static_cast<unsigned long long>(hechos), static_cast<unsigned long long>(vueltos), static_cast<unsigned long long>(basicos),
	            static_cast<unsigned long long>(aplazados), static_cast<unsigned long long>(sin_ventana), static_cast<unsigned long long>(fatales), static_cast<unsigned long long>(partidas));
}

// ---------------------------------------------------------------- 2. Resolucion (TamanoVivo::Maquina)
struct Juego { // lo que el gancho escribe, campo a campo
	static constexpr int Campos = 6;
	TamanoVivo::Tamano   campo[Campos];
	uint64_t             buferes[2] {1000, 2000};
	uint32_t             alias = 0;
	double               fallo = 0.0;
	bool Buferes(uint64_t (&dos)[2]) { return Suerte(fallo) ? false : (dos[0] = 1000, dos[1] = 2000, true); }
	bool Alias(uint32_t ancho, uint32_t alto, uint64_t (&dos)[2]) {
		EXIGE(alto <= TamanoVivo::SalidaMax && ancho <= 3840, "alias mayor que el bufer del juego");
		if (Suerte(fallo)) return false;
		++alias;
		dos[0] = 1000 + alto, dos[1] = 2000 + alto;
		return true;
	}
	bool Escribir(const TamanoVivo::Tamano& t, const uint64_t (&dos)[2]) {
		for (auto& c: campo) {
			if (Suerte(fallo / 4)) return false; // (a medias)
			c = t;
		}
		if (Suerte(fallo / 4)) return false;
		buferes[0] = dos[0], buferes[1] = dos[1];
		return true;
	}
	void Entero(const TamanoVivo::Tamano& t) const {
		for (const auto& c: campo) EXIGE(c == t, "tamano escrito a medias");
		const uint64_t extra = t.salida == TamanoVivo::SalidaMax ? 0 : t.salida;
		EXIGE(buferes[0] == 1000 + extra && buferes[1] == 2000 + extra, "buferes de pantalla de otro tamano");
	}
};
TamanoVivo::Tamano TamanoAlAzar() {
	static const uint32_t salidas[] = {1080, 1440, 1600, 1800, 2160};
	const uint32_t        s         = salidas[Entre(0, 4)];
	static const double   ratios[]  = {1.0, 1.3, 1.5, 1.72, 2.0, 3.0};
	const auto            alto      = static_cast<uint32_t>(s / ratios[Entre(0, 5)]);
	return {s, TamanoVivo::AnchoDe(alto), alto};
}
void ProbarTamano(uint64_t cambios) {
	uint64_t hechos = 0, rechazados = 0;
	while (hechos + rechazados < cambios) {
		TamanoVivo::Maquina maquina;
		Juego               juego;
		TamanoVivo::Tamano  antes, ultimo = TamanoAlAzar();
		(void)maquina.Pedir(ultimo);
		EXIGE(maquina.Fotograma(juego, &antes) == TamanoVivo::Paso::Hecho, "arranque");
		juego.Entero(ultimo);
		const double fallo = Suerte(0.5) ? 0.0 : 0.1;
		for (uint32_t i = 0, n = Entre(20, 300); i < n; ++i) {
			if (Suerte(0.4))
				for (uint32_t r = Suerte(0.3) ? Entre(2, 6) : 1; r != 0; --r) ultimo = TamanoAlAzar(), (void)maquina.Pedir(ultimo);
			if (Suerte(0.3)) continue; // (el juego carga: no llega a FUN_0090a600)
			juego.fallo          = fallo;
			const uint32_t f     = maquina.Fallos();
			const auto     habia = maquina.Aplicado();
			const auto     paso  = maquina.Fotograma(juego, &antes);
			juego.fallo          = 0.0;
			EXIGE(!maquina.Pendiente(), "un fotograma y sigue pendiente");
			if (paso == TamanoVivo::Paso::Hecho) {
				++hechos;
				EXIGE(maquina.Aplicado() == ultimo && antes == habia, "aplicado otro tamano");
				juego.Entero(ultimo);
			} else if (paso == TamanoVivo::Paso::Rechazado) {
				++rechazados;
				EXIGE(maquina.Fallos() == f + 1 && maquina.Aplicado() == habia, "rechazado sin decirlo");
				juego.Entero(habia);
			} else if (paso == TamanoVivo::Paso::RechazadoSinVuelta) {
				++rechazados;
				(void)maquina.Pedir(ultimo); // (el siguiente lo arregla)
				EXIGE(maquina.Fotograma(juego, &antes) == TamanoVivo::Paso::Hecho, "no se arregla");
				juego.Entero(ultimo);
			}
		}
		EXIGE(juego.alias <= 4, "%u alias: uno por tamano, no por cambio", juego.alias);
	}
	std::printf("Resolucion: %llu cambios, %llu rechazados y vueltos enteros; como mucho un alias por tamano\n", static_cast<unsigned long long>(hechos),
	            static_cast<unsigned long long>(rechazados));
}

// (parpadeo-23) El tamano del arranque: no hay nada a lo que volver, se repite hasta que entra; con un juego que nunca lo admite,
// acaba en ReintentosInicio fotogramas y lo dice. Log 20261222-200949-871: fallo una vez y se dio por hecho.
void ProbarArranque(uint64_t casos) {
	uint64_t reintentos = 0, nunca = 0;
	for (uint64_t i = 0; i < casos; ++i) {
		TamanoVivo::Maquina maquina;
		Juego               juego;
		TamanoVivo::Tamano  antes;
		auto                quiere = TamanoAlAzar();
		const bool          jamas  = Suerte(0.02);
		juego.fallo                = jamas ? 4.0 : Suerte(0.5) ? 0.0 : 0.6;
		(void)maquina.Pedir(quiere);
		for (uint32_t f = 0;; ++f) {
			if (Suerte(0.05)) (void)maquina.Pedir(quiere = TamanoAlAzar()); // (el menu, antes de que entre)
			const auto paso = maquina.Fotograma(juego, &antes);
			if (paso == TamanoVivo::Paso::Hecho) {
				EXIGE(!jamas && !maquina.Pendiente() && maquina.Aplicado() == quiere && antes.salida == 0, "arranque aplicado");
				juego.Entero(quiere);
				break;
			}
			if (paso == TamanoVivo::Paso::Rechazado) {
				EXIGE(f == TamanoVivo::ReintentosInicio && maquina.Aplicado().salida == 0 && maquina.Fallos() == 1, "se rinde antes de tiempo o sin decirlo");
				EXIGE(!maquina.Pendiente(), "se rinde y sigue pendiente");
				++nunca;
				break;
			}
			EXIGE(paso == TamanoVivo::Paso::Reintento && maquina.Pendiente() && maquina.Aplicado().salida == 0, "el arranque fallo y no se repite");
			++reintentos;
		}
		EXIGE(juego.alias <= 5, "%u alias en el arranque", juego.alias);
	}
	std::printf("Arranque: %llu casos, %llu fotogramas repetidos, %llu que el juego nunca admitio\n", static_cast<unsigned long long>(casos),
	            static_cast<unsigned long long>(reintentos), static_cast<unsigned long long>(nunca));
}

// ---------------------------------------------------------------- 3. Entre hilos (con TSan en run.sh)
void ProbarHilos(uint64_t vueltas) {
	setenv("KYTY_PRUEBA_A", "1", 1);
	unsetenv("KYTY_PRUEBA_B");
	std::atomic<bool>     fin {false};
	std::atomic<uint64_t> lecturas {0};
	static AjusteVivo::Cache<int>    a, b;
	static AjusteVivo::Cache<double> suma;
	const auto numero = [](const char* clave) {
		const char* v = AjusteVivo::Env(clave);
		return v != nullptr ? std::atoi(v) : 0;
	};
	std::vector<std::thread> hilos;
	for (int i = 0; i < 3; ++i)
		hilos.emplace_back([&] {
			int      ultimo = 0;
			uint64_t vista  = 0;
			while (!fin.load()) {
				const uint64_t gen = AjusteVivo::Generacion();
				const int      va  = AjusteVivo::Leer(a, [&] { return numero("KYTY_PRUEBA_A"); });
				EXIGE(va >= ultimo, "un valor viejo despues de uno nuevo: %d tras %d", va, ultimo); // (A solo crece)
				EXIGE(static_cast<uint64_t>(va) >= gen, "mas viejo que la generacion leida: %d, gen %llu", va, static_cast<unsigned long long>(gen));
				ultimo = va;
				(void)AjusteVivo::Leer(b, [&] { return numero("KYTY_PRUEBA_B"); });
				(void)AjusteVivo::Leer(suma, [&] { return numero("KYTY_PRUEBA_A") * 0.5; });
				(void)AjusteVivo::Cambio(vista);
				lecturas.fetch_add(1, std::memory_order_relaxed);
			}
		});
	// Y la resolucion, pedida en un hilo y tomada en otro.
	TamanoVivo::Maquina maquina;
	std::thread         juego([&] {
        struct Copia {
            TamanoVivo::Tamano t;
            bool Buferes(uint64_t (&dos)[2]) { return dos[0] = 1, dos[1] = 2, true; }
            bool Alias(uint32_t, uint32_t alto, uint64_t (&dos)[2]) { return dos[0] = alto, dos[1] = alto, true; }
            bool Escribir(const TamanoVivo::Tamano& quiere, const uint64_t (&)[2]) { return t = quiere, true; }
        } copia;
        TamanoVivo::Tamano antes;
        while (!fin.load() || maquina.Pendiente()) {
            (void)maquina.Fotograma(copia, &antes);
            EXIGE(copia.t.salida == 0 || copia.t.alto * 2 == copia.t.salida, "tamano mezclado de dos pedidos");
        }
    });
	{ // un cambio publicado mientras se calcula el valor: la cache no se queda con el viejo
		setenv("KYTY_PRUEBA_C", "1", 1);
		AjusteVivo::Cache<int> c;
		(void)AjusteVivo::Leer(c, [&] {
			const int v = numero("KYTY_PRUEBA_C");
			AjusteVivo::Cambios otro;
			otro["KYTY_PRUEBA_C"] = "2", otro["KYTY_PRUEBA_A"] = "2";
			(void)AjusteVivo::Publicar(otro);
			return v;
		});
		EXIGE(AjusteVivo::Leer(c, [&] { return numero("KYTY_PRUEBA_C"); }) == 2, "la cache se queda con el valor de antes del cambio");
	}
	uint64_t visto = 0;
	for (uint64_t i = 3; i < vueltas + 3; ++i) {
		AjusteVivo::Cambios c;
		c["KYTY_PRUEBA_A"] = std::to_string(i);
		c["KYTY_PRUEBA_B"] = i % 3 == 0 ? std::nullopt : std::optional<std::string>(std::to_string(i % 7));
		(void)AjusteVivo::Publicar(c);
		(void)AjusteVivo::Publicar(c); // (lo mismo otra vez: no es un cambio)
		EXIGE(AjusteVivo::Generacion() == i, "generacion %llu, vuelta %llu", static_cast<unsigned long long>(AjusteVivo::Generacion()),
		      static_cast<unsigned long long>(i));
		const uint32_t salida = 1080 + 8 * static_cast<uint32_t>(i % 100);
		(void)maquina.Pedir({salida, 0, salida / 2});
		AjusteVivo::Final fin_uno;
		fin_uno.pedido = AjusteVivo::Pedir();
		AjusteVivo::Contestar(fin_uno);
		AjusteVivo::Final leido;
		EXIGE(AjusteVivo::Contestado(visto, &leido) && leido.pedido == fin_uno.pedido, "contestacion perdida");
	}
	fin = true;
	for (auto& h: hilos) h.join();
	juego.join();
	EXIGE(std::string(AjusteVivo::Env("KYTY_PRUEBA_A")) == std::to_string(vueltas + 2), "el ultimo valor");
	std::printf("Hilos: %llu publicaciones, %llu lecturas a la vez\n", static_cast<unsigned long long>(vueltas), static_cast<unsigned long long>(lecturas.load()));
}

// ---------------------------------------------------------------- 4. Imagenes de los tamanos anteriores (rev-22: TextureCache::RetireOldSizes)
// La GPU va de 0 a 3 fotogramas por detras del juego cuando este cambia. Cada imagen: vieja (se usa hasta ahi y nunca mas) o en
// uso (cada pocos flips), y su uso lo apunta la busqueda (los dos relojes) o una tabla ya resuelta (solo la LRU).
void ProbarRetiro(uint64_t casos) {
	uint64_t sueltas = 0, quedan = 0;
	for (uint64_t i = 0; i < casos; ++i) {
		const uint64_t cambio = 1000 + g_azar() % 1000, retraso = g_azar() % 4, base = g_azar() % 500; // (los relojes no empiezan a la vez)
		const bool     vieja = g_azar() % 2 == 0, tabla = g_azar() % 2 == 0;
		const uint64_t cada = 1 + g_azar() % 60;
		uint64_t       lru = 0, busqueda = 0;
		for (uint64_t t = cambio - 200; t < cambio + 90; ++t) {
			const bool usa = vieja ? t <= cambio + retraso : t % cada == 0;
			if (!usa) continue;
			lru = t;
			if (!tabla || t == cambio - 200) busqueda = t + base;
		}
		const bool en_uso = TamanoVivo::SigueEnUso(busqueda, cambio + base) || TamanoVivo::SigueEnUso(lru, cambio);
		EXIGE(vieja || en_uso, "se suelta una imagen que el juego sigue usando (cada %llu flips, por tabla %d)", static_cast<unsigned long long>(cada), tabla);
		EXIGE(!vieja || !en_uso, "una imagen del tamano anterior se queda (la GPU iba %llu fotogramas por detras)", static_cast<unsigned long long>(retraso));
		++(vieja ? sueltas : quedan);
	}
	std::printf("Retiro: %llu viejas soltadas, %llu en uso que se quedan\n", static_cast<unsigned long long>(sueltas), static_cast<unsigned long long>(quedan));
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t cambios = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	g_azar.seed(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 22);
	ProbarFg(cambios);
	ProbarTamano(cambios);
	ProbarArranque(cambios / 5);
	ProbarRetiro(cambios);
	ProbarHilos(cambios / 100 + 1000);
	std::printf("TODO BIEN\n");
	return 0;
}
