// (textura-final) Simulador de KYTY_TEXTURA_FINAL con el codigo real de src/local/textura-final.cpp (registro, ganchos,
// trabajador con su hilo) y un modelo de lo que lo rodea en Kyty: la memoria del juego (las dos vistas, la vigilancia de
// escritura del gestor de paginas), la cache de texturas (TryInvalidatePartial con granulos de 1 MiB, subidas parciales de
// lo que la vista usa, la subida entera por cuota, el recolector, imagenes nuevas encima) y el streamer del juego (sube una
// parte con memcpy y fallos de escritura, baja de detalle desmapeando, destruye y reutiliza la memoria).
//
// Comprueba en cada fotograma que lo que la GPU tiene de cada parte residente es lo que el juego copio (una textura negra
// = un byte distinto), y cuenta las perdidas del propio modulo. Con errores metidos a proposito (FALLO=...) la prueba
// tiene que fallar.
//
// Compilar (Linux):
//   g++ -std=c++20 -O1 -g -pthread -DKYTY_TEXTURA_FINAL_SIM -DXXH_INLINE_ALL -I tests/textura_final_sim/inc -I src
//       -I src/local -I 3rdparty/xxHash tests/textura_final_sim/sim.cpp src/local/textura-final.cpp -o /tmp/tfsim
//   (en una linea)
//   (TSan: -fsanitize=thread -O1; supresion de las carreras de bytes de la memoria simulada: tsan.supp)
// Uso: KYTY_TEXTURA_FINAL=1 /tmp/tfsim <semilla> <eventos> [FALLO]
//      SIM_PREFIJO=1 KYTY_TEXTURA_FINAL=1 /tmp/tfsim <semilla> <eventos> [prefijo-sin-guarda]   (imagenes de prefijo)
#include "local/textura-final.h"

#include "kernel/memory.h"
#include "textura-final-sim-so.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr uint64_t Base = 0x1000000000ull, Tam = uint64_t {96} << 20u, Pag = 4096, Paginas = Tam / Pag;
constexpr uint64_t Granulo = uint64_t {1} << 20u; // PartialDirtyGranule

uint8_t*                  g_mem;                 // la RAM del juego (vista del juego = vista de respaldo)
std::vector<uint8_t>      g_esperado(Tam);       // lo que la RAM tendria sin descartes (el modelo del juego)
std::atomic<int>          g_vigila[Paginas];     // vigilantes del gestor de paginas por pagina
std::atomic<int64_t>      g_reloj {1'000'000'000};
std::atomic<uint64_t>     g_descartado_bytes {0};
std::string               g_fallo;               // error metido a proposito
// (12-21) SIM_PREFIJO=1: la cache como con KYTY_TEXTURE_PREFIX (descriptors.cpp HoldFromBaseLevel): la imagen de una
// textura cubre solo sus partes residentes (los niveles desde el base del T#); cada parte que sube o baja hace una
// imagen NUEVA sobre la misma direccion (ResolveOverlap "same-address-extent"), registrada con la anterior aun viva, y
// se sube entera desde la RAM. TexturaFinalMarcar no marca nada entonces (textura-final.h PrefijoEncendido); con
// FALLO=prefijo-sin-guarda se marca como antes y la prueba tiene que ver las texturas negras y las perdidas.
bool                      g_prefijo = false;
std::mutex                m_lock;                // el de la cache de texturas
std::mutex                m_juego;               // el estado de las texturas del juego

bool Fallo(const char* f) {
	return g_fallo == f;
}
uint64_t PaginaDe(uint64_t a) {
	return (a - Base) / Pag;
}

} // namespace

// --- Lo que textura-final.cpp pide al "sistema" ---
namespace Libs::LibKernel::Memory {
bool TryGetBackingPieces(uint64_t vaddr, uint64_t size, std::vector<std::pair<const uint8_t*, uint64_t>>& pieces) {
	if (vaddr < Base || vaddr + size > Base + Tam) return false;
	pieces.emplace_back(g_mem + (vaddr - Base), size);
	return true;
}
bool IsUniqueGuestBackingRangeAcrossMappings(uint64_t, uint64_t) {
	return true;
}
bool GuestRangeWatched(uint64_t vaddr, uint64_t size) {
	for (uint64_t a = vaddr & ~(Pag - 1); a < vaddr + size; a += Pag)
		if (g_vigila[PaginaDe(a)].load() > 0) return true;
	return false;
}
void DropHotReadsBacking(uint64_t, uint64_t) {}
void TrimGuestRange(uint64_t, uint64_t) {}
} // namespace Libs::LibKernel::Memory

namespace TexturaFinal::So {
// Como Windows: la vista del juego rechaza paginas sin escritura (vigiladas); MEM_RESET no mira (aqui: ceros, el peor caso).
bool DescartarJuego(uint64_t a, uint64_t n) {
	if (Libs::LibKernel::Memory::GuestRangeWatched(a, n)) return false;
	for (uint64_t i = 0; i < n; i++) __atomic_store_n(g_mem + (a - Base) + i, 0, __ATOMIC_RELAXED);
	g_descartado_bytes += n;
	return true;
}
bool Reset(uint64_t a, uint64_t n) {
	for (uint64_t i = 0; i < n; i++) __atomic_store_n(g_mem + (a - Base) + i, 0, __ATOMIC_RELAXED);
	g_descartado_bytes += n;
	return true;
}
bool DescartarRespaldo(const uint8_t*, uint64_t) {
	return false;
}
void RecortarRespaldo(const uint8_t*, uint64_t) {}
int64_t Ahora() {
	return g_reloj.load();
}
} // namespace TexturaFinal::So

namespace {

// ---------------------------------------------------------------------------------------------------------------------
// Cache de texturas (modelo; bajo m_lock)
// ---------------------------------------------------------------------------------------------------------------------
struct Img {
	uint64_t             serial = 0, begin = 0, end = 0;
	std::vector<uint8_t> gpu, sucia, vigilada; // por byte / por pagina / por pagina
	uint64_t             toque = 0;
};
std::map<uint64_t, Img> g_imgs; // por begin (una imagen por textura; los alias, por FALLO)
uint64_t                g_serial = 0;
uint64_t                g_negras = 0, g_subidas_enteras = 0, g_comprobados = 0, g_marcados = 0, g_aptas_prefijo = 0;

void Vigilar(Img& im, uint64_t p, bool si) {
	const auto i = (p - im.begin) / Pag;
	if (im.vigilada[i] == si) return;
	im.vigilada[i] = si;
	g_vigila[PaginaDe(p)] += si ? 1 : -1;
}

Img& Crear(uint64_t begin, uint64_t end) {
	Img im;
	im.serial = ++g_serial;
	im.begin  = begin;
	im.end    = end;
	im.gpu.assign(end - begin, 0);
	im.sucia.assign((end - begin) / Pag, 1);
	im.vigilada.assign((end - begin) / Pag, 0);
	TexturaFinal::ImagenNueva(begin, end - begin, im.serial); // (RegisterImage)
	return g_imgs[begin] = std::move(im);
}

void Borrar(uint64_t begin, const char* por) {
	auto it = g_imgs.find(begin);
	if (it == g_imgs.end()) return;
	TexturaFinal::ImagenSeVa(it->second.begin, it->second.end - it->second.begin, it->second.serial, por); // (UntrackImage)
	for (uint64_t p = it->second.begin; p < it->second.end; p += Pag) Vigilar(it->second, p, false);
	g_imgs.erase(it);
}

// TextureCache::TryInvalidatePartial: [address, address + size) escrito; granulo `granulo` desde el principio de la imagen.
void InvalidarParcial(Img& im, uint64_t address, uint64_t size, uint64_t granulo) {
	const uint64_t first = std::max(address, im.begin) - im.begin, last = std::min(address + size, im.end) - im.begin;
	if (first >= last) return;
	const uint64_t gb = im.begin + first / granulo * granulo, ge = im.begin + std::min(im.end - im.begin, ((last - 1) / granulo + 1) * granulo);
	thread_local std::vector<std::pair<uint64_t, uint64_t>> resto;
	std::vector<std::pair<uint64_t, uint64_t>>               piezas;
	if (!Fallo("sin-restar") &&
	    TexturaFinal::RestarExcepto(gb, ge, address, address + size, TexturaFinal::Causa::Escrito, resto))
		piezas = resto;
	else
		piezas.emplace_back(gb, ge);
	for (const auto& [b, e]: piezas)
		for (uint64_t p = b; p < e; p += Pag) {
			im.sucia[(p - im.begin) / Pag] = 1;
			Vigilar(im, p, false);
		}
}

// Fallo de escritura de la CPU del juego en la pagina p (HandleFault -> InvalidateCpuAliases).
void FalloEscritura(uint64_t p) {
	std::lock_guard lock(m_lock);
	for (auto& [b, im]: g_imgs)
		if (p >= im.begin && p < im.end) InvalidarParcial(im, p, Pag, Granulo);
}

// El juego escribe [a, a + n) (con los fallos de las paginas vigiladas, como una memcpy).
void Escribir(uint64_t a, uint64_t n, uint64_t semilla) {
	for (uint64_t p = a & ~(Pag - 1); p < a + n; p += Pag) {
		if (g_vigila[PaginaDe(p)].load() > 0) FalloEscritura(p);
		const uint64_t de = std::max(a, p), hasta = std::min(a + n, p + Pag);
		for (uint64_t x = de; x < hasta; x++) {
			const uint8_t v = static_cast<uint8_t>(1 + ((x * 2654435761ull) ^ semilla) % 255);
			__atomic_store_n(g_mem + (x - Base), v, __ATOMIC_RELAXED);
			g_esperado[x - Base] = v;
		}
	}
}

// Subir a la GPU las paginas [b, e) de la imagen (se leen de la RAM: lo que haya, descartado o no).
void Subir(Img& im, uint64_t b, uint64_t e) {
	for (uint64_t p = b; p < e; p += Pag) {
		for (uint64_t x = p; x < p + Pag; x++) im.gpu[x - im.begin] = __atomic_load_n(g_mem + (x - Base), __ATOMIC_RELAXED);
		im.sucia[(p - im.begin) / Pag] = 0;
		Vigilar(im, p, true);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// El juego (modelo del streamer)
// ---------------------------------------------------------------------------------------------------------------------
struct Tex {
	uint64_t              addr = 0, size = 0, id = 0;
	std::vector<uint64_t> partes; // inicio de cada parte (offset); la ultima acaba en size
	int                   actual = 0; // partes residentes: 0..actual
	uint64_t              version = 0;
	bool                  nueva   = true; // la GPU aun no la vio (imagen por crear o rehacer)
	bool                  visible = true; // fuera de la vista: ni se refresca ni se comprueba (sus partes sucias esperan)
};
std::vector<Tex> g_tex;
std::mt19937_64  g_rng;

uint64_t FinParte(const Tex& t, int k) {
	return k + 1 < static_cast<int>(t.partes.size()) ? t.partes[k + 1] : t.size;
}

void Disenar(Tex& t) {
	// Partes de la mas pequena a la mayor (cola, 2, 1, 0); limites a 256 B (algunos no alineados a pagina).
	t.partes.clear();
	const uint64_t cola = 16384 + (g_rng() % 8) * 4096 + ((g_rng() % 4 == 0) ? 256 * (1 + g_rng() % 15) : 0);
	uint64_t       at   = 0;
	t.partes.push_back(at);
	at += cola;
	for (uint64_t s = cola * 2; at + s <= t.size && t.partes.size() < 4; s *= 4) {
		t.partes.push_back(at);
		at += s;
	}
	t.size = at;
	t.version++;
}

void Subir(Tex& t, int k) {
	const uint64_t a = t.addr + t.partes[k], n = FinParte(t, k) - t.partes[k];
	Escribir(a, n, t.id * 1315423911ull + t.version * 2654435761ull + k);
	TexturaFinal::NotaApply(a, n, t.id, k);
}

void Desmapear(uint64_t a, uint64_t n) {
	// GpuResourceManager::UnmapMemory -> TextureCache::UnmapMemory: lo final termina; las imagenes, sucias ahi.
	if (!Fallo("sin-fin-al-soltar")) TexturaFinal::Terminar(a, n, TexturaFinal::Causa::Desmapeado);
	{
		std::lock_guard lock(m_lock);
		for (auto& [b, im]: g_imgs)
			if (a < im.end && a + n > im.begin) InvalidarParcial(im, a, n, Pag);
	}
	for (uint64_t x = a; x < a + n; x++) {
		__atomic_store_n(g_mem + (x - Base), 0, __ATOMIC_RELAXED);
		g_esperado[x - Base] = 0;
	}
}

void Evento(Tex& t) {
	const auto r = g_rng() % 100;
	if (r < 60) {
		if (t.actual + 1 < static_cast<int>(t.partes.size())) Subir(t, ++t.actual);
	} else if (r < 75) {
		if (t.actual == 0) return;
		const int nueva = static_cast<int>(g_rng() % t.actual);
		// Bajar: se descomprometen las paginas enteras de las partes de mas (el juego, a 64 KiB; aqui a pagina).
		const uint64_t de = (t.addr + FinParte(t, nueva) + Pag - 1) & ~(Pag - 1), hasta = t.addr + t.size;
		if (g_rng() % 2 == 0) {
			// a) Se desmapea (GpuResourceManager::UnmapMemory).
			if (hasta > de) Desmapear(de, hasta - de);
		} else if (hasta > de) {
			// b) El asignador del motor la libera y sigue mapeada (demonsSoulsPageFree: su gancho); luego otro dato la usa.
			if (!Fallo("sin-fin-al-soltar")) TexturaFinal::Terminar(de, hasta - de, TexturaFinal::Causa::Liberado);
			Escribir(de, std::min<uint64_t>(hasta - de, 8192), g_rng());
		}
		if (!Fallo("sin-fin-al-soltar")) TexturaFinal::NotaBajada(t.id, nueva);
		t.actual = nueva;
		// (Lo que quedaba de la ultima parte en una pagina compartida se reescribe al volver: el juego copia la parte entera.)
	} else if (r < 80) {
		// Destruir y reutilizar la memoria para otra textura (otro diseño): el asignador del motor la libera.
		if (!Fallo("sin-fin-al-soltar")) TexturaFinal::Terminar(t.addr, t.size, TexturaFinal::Causa::Liberado);
		Disenar(t);
		t.id     = g_rng();
		t.actual = 0;
		t.nueva  = true;
		Subir(t, 0);
	} else if (r < 82 && Fallo("escritura-suelta")) {
		// Una escritura sin liberar ni copiar encima (no la hace el juego: error metido).
		const uint64_t a = t.addr + (g_rng() % (t.size / Pag)) * Pag;
		Escribir(a, 64, g_rng());
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// La GPU (hilo de la GPU)
// ---------------------------------------------------------------------------------------------------------------------
uint64_t              g_frame = 0;
std::atomic<uint64_t> g_frame_pub {0};

void Fotograma() {
	std::unique_lock juego(m_juego);
	std::unique_lock lock(m_lock);
	g_frame++;
	for (auto& t: g_tex) {
		if (g_rng() % 300 == 0) t.visible = !t.visible;
		if (!t.visible) continue;
		auto it = g_imgs.find(t.addr);
		const uint64_t img_fin = g_prefijo ? (t.addr + FinParte(t, t.actual) + Pag - 1) & ~(Pag - 1) : (t.addr + t.size + Pag - 1) & ~(Pag - 1);
		if (g_prefijo && !t.nueva && it != g_imgs.end() && it->second.end != img_fin) {
			// (prefijo) Otra forma desde la misma direccion: la nueva se registra con la anterior viva (RegisterImage ->
			// ImagenNueva) y la anterior se va despues (el recolector, o FreeImage "same-address-extent").
			Img vieja = std::move(it->second);
			g_imgs.erase(it);
			for (uint64_t p = vieja.begin; p < vieja.end; p += Pag) Vigilar(vieja, p, false);
			it = g_imgs.find(Crear(t.addr, img_fin).begin);
			TexturaFinal::ImagenSeVa(vieja.begin, vieja.end - vieja.begin, vieja.serial, "same-address-extent");
		}
		if (t.nueva || it == g_imgs.end() || it->second.end != img_fin) {
			// Otra forma: la imagen vieja se va (FreeImage "find-resources") y se crea otra.
			if (it != g_imgs.end()) Borrar(t.addr, "find-resources");
			it      = g_imgs.find(Crear(t.addr, img_fin).begin);
			t.nueva = false;
		}
		auto&          im   = it->second;
		const uint64_t vist = (t.addr + FinParte(t, t.actual) + Pag - 1) & ~(Pag - 1);
		im.toque            = g_frame;
		// Lo que la vista usa: si esta sucio, subida parcial; o entera si es mas de la mitad (cuota) y nada lo impide.
		uint64_t sucias = 0;
		for (uint64_t p = im.begin; p < vist; p += Pag) sucias += im.sucia[(p - im.begin) / Pag];
		if (sucias != 0) {
			const bool finales = TexturaFinal::Tiene(im.begin, im.end - im.begin);
			if (sucias * Pag > (im.end - im.begin) / 2 && (!finales || Fallo("cuota"))) {
				Subir(im, im.begin, im.end); // (entera: lee toda la RAM)
				g_subidas_enteras++;
			} else {
				for (uint64_t p = im.begin; p < vist; p += Pag)
					if (im.sucia[(p - im.begin) / Pag]) Subir(im, p, p + Pag);
			}
		}
		// La textura negra: un byte de una parte residente distinto de lo que el juego copio.
		const uint64_t fin = t.addr + FinParte(t, t.actual);
		for (uint64_t y = t.addr; y < fin; y += Pag / 2) {
			const uint64_t x = std::min(fin - 1, y + (g_frame * 131 + y / Pag * 17) % (Pag / 2)); // (otro byte cada vez)
			g_comprobados++;
			if (im.gpu[x - im.begin] != g_esperado[x - Base]) {
				if (g_negras++ < 3)
					std::printf("NEGRA: frame %llu textura 0x%llx byte +0x%llx gpu %u esperado %u\n",
					            static_cast<unsigned long long>(g_frame), static_cast<unsigned long long>(t.addr),
					            static_cast<unsigned long long>(x - t.addr), im.gpu[x - im.begin], g_esperado[x - Base]);
				break;
			}
		}
	}
	// TexturaFinalTick (GpuResourceManager + TextureCache::TexturaFinalMarcar): sin el del juego (el streamer sigue).
	lock.unlock();
	juego.unlock();
	lock.lock();
	std::vector<TexturaFinal::Candidato> cands;
	TexturaFinal::SacarPendientes(cands, 128);
	for (const auto& c: cands) {
		Img* duena = nullptr;
		int  n     = 0;
		for (auto& [b, im]: g_imgs)
			if (c.begin < im.end && c.end > im.begin) duena = &im, n++;
		const char* motivo     = nullptr;
		bool        reintentar = false;
		if (n != 1 || c.begin < duena->begin || c.end > duena->end) {
			motivo     = "imagen";
			reintentar = n == 0;
		} else {
			bool limpia = true;
			for (uint64_t p = c.begin; p < c.end; p += Pag) {
				const auto i = (p - duena->begin) / Pag;
				limpia       = limpia && ((!duena->sucia[i] && duena->vigilada[i]) || Fallo("sin-limpia"));
			}
			if (!limpia) {
				motivo     = "sucia";
				reintentar = true;
			} else if (g_prefijo && TexturaFinal::PrefijoEncendido() && !Fallo("prefijo-sin-guarda")) {
				motivo = "apta-con-prefijo"; // (TextureCache::TexturaFinalMarcar: con el prefijo no se marca)
				g_aptas_prefijo++;
			} else if (TexturaFinal::Marcar(c, duena->serial, duena->serial, g_frame)) {
				g_marcados++;
				continue;
			} else {
				motivo = "terminado";
			}
		}
		if (reintentar && TexturaFinal::AhoraNs() - c.ns < 20'000'000'000) continue;
		TexturaFinal::Soltar(c);
		TexturaFinal::Rechazar(motivo, c.end - c.begin);
	}
	TexturaFinal::GpuListos([](void*, uint64_t tick) { return tick + 2 <= g_frame; }, nullptr);
	if (g_frame % 4 == 0 && !Fallo("recolector")) {
		std::vector<std::pair<uint64_t, uint64_t>> fijas;
		TexturaFinal::Imagenes(fijas);
		std::set<uint64_t> series;
		for (const auto& [id, serial]: fijas) series.insert(serial);
		for (auto& [b, im]: g_imgs)
			if (series.count(im.serial) != 0) im.toque = g_frame; // (TexturaFinalTocar)
	}
	// El recolector: imagenes sin uso 30 fotogramas (las de texturas vivas se usan siempre: solo por FALLO=recolector,
	// que retira a veces una cualquiera no tocada este fotograma).
	if (Fallo("recolector") && g_frame % 50 == 0 && !g_imgs.empty()) {
		auto it = g_imgs.begin();
		std::advance(it, g_rng() % g_imgs.size());
		Borrar(it->first, "colector");
		for (auto& t: g_tex)
			if (t.addr == it->first) t.nueva = true; // (la vista la hace otra vez desde la RAM)
	}
	TexturaFinal::Linea();
	g_reloj += 16'666'667;
	g_frame_pub = g_frame;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t semilla = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t eventos = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 20000;
	g_fallo                = argc > 3 ? argv[3] : "";
	g_prefijo              = std::getenv("SIM_PREFIJO") != nullptr && std::getenv("SIM_PREFIJO")[0] == '1';
	g_rng.seed(semilla);
	g_mem = static_cast<uint8_t*>(std::calloc(Tam, 1));
	// Texturas en sitios fijos de 1-4 MiB.
	for (uint64_t at = Base; at + (uint64_t {4} << 20u) <= Base + Tam; at += uint64_t {4} << 20u) {
		Tex t;
		t.addr = at;
		t.size = (uint64_t {1} << 20u) * (1 + g_rng() % 4);
		t.id   = g_rng();
		Disenar(t);
		g_tex.push_back(t);
	}
	{
		std::lock_guard juego(m_juego);
		for (auto& t: g_tex) Subir(t, 0);
	}
	std::atomic<bool> fin {false};
	// El juego en su hilo (como el streamer: eventos sueltos), la GPU en otro.
	std::thread juego([&] {
		std::mt19937_64 rng(semilla * 7 + 1);
		// Un evento cada FramesPorEvento fotogramas de media (una textura cambia cada ~2-3 s de juego), a destiempo de
		// los fotogramas (el streamer no espera a nadie).
		constexpr uint64_t FramesPorEvento = 6;
		for (uint64_t i = 0; i < eventos; i++) {
			while (g_frame_pub.load() < i * FramesPorEvento) std::this_thread::yield();
			std::lock_guard lock(m_juego);
			Evento(g_tex[rng() % g_tex.size()]);
		}
		fin = true;
	});
	while (!fin) {
		Fotograma();
		std::this_thread::sleep_for(std::chrono::microseconds(50));
	}
	juego.join();
	// Que el trabajador acabe lo suyo, con fotogramas.
	for (int i = 0; i < 600; i++) {
		Fotograma();
		std::this_thread::sleep_for(std::chrono::microseconds(500));
	}
	g_reloj += 31'000'000'000;
	Fotograma(); // (la linea [textura-final])
	if (g_prefijo) std::printf("PREFIJO: aptas sin marcar %llu\n", static_cast<unsigned long long>(g_aptas_prefijo));
	std::printf("RESULTADO semilla %llu fallo '%s': eventos %llu fotogramas %llu comprobados %llu negras %llu perdidas %llu "
	            "marcados %llu descartado %.1f MiB subidas-enteras %llu\n",
	            static_cast<unsigned long long>(semilla), g_fallo.c_str(), static_cast<unsigned long long>(eventos),
	            static_cast<unsigned long long>(g_frame), static_cast<unsigned long long>(g_comprobados),
	            static_cast<unsigned long long>(g_negras), static_cast<unsigned long long>(TexturaFinal::Perdidas()),
	            static_cast<unsigned long long>(g_marcados), static_cast<double>(g_descartado_bytes.load()) / 1048576.0,
	            static_cast<unsigned long long>(g_subidas_enteras));
	std::fflush(stdout);
	std::_Exit(0); // (el trabajador es un hilo suelto, como en el exe)
}
