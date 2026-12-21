#pragma once
// (tirones-16gb, KYTY_RUTA; pipelineCache.cpp PipelineCache::RutaLoop) El precalentado por ruta de los PCs que no
// precalientan (menos de 20 GB de RAM para el emulador: "Shader warmup: recording only" y "Pipeline warmup: skipped").
// Alli cada pipeline normal se hacia en el hilo de render la primera vez que un draw la ligaba (log 20261221-021153-372:
// 1.630 en 4 minutos, 1.206 de ellas en los 20 s tras cargar el mundo, 3,5 s de "compile" en total y fotogramas de
// 213-922 ms). Hacer las ~7.000 grabadas del mundo (como con 32/64 GB) no cabe: ~220 KB de RAM del driver cada una mas
// sus shaders. Aqui solo se decide CUALES se hacen antes, con lo que la partida ya apunta (BindPipelineHandle: la primera
// vez que una pipeline grabada se liga en cada visita a una escena):
//   - `orden`: las recetas de la escena en el orden de la grabacion, que es el orden en que se vieron por primera vez
//     (lo calcula quien llama: la grabacion filtrada por las etiquetas de la escena). Vecinas en el orden = vistas
//     seguidas = cerca en el mapa.
//   - al ENTRAR en una escena (seguro: es lo que el juego liga en cuanto sale la imagen): lo primero que se ligo la
//     ultima vez que se llego a ella viajando (`viaje`) o, en la primera escena de la sesion (se reanuda donde se dejo),
//     el final y el principio de lo ligado en la ultima visita (`fin`).
//   - JUGANDO (especulativo, solo con RAM libre): cada receta ligada por primera vez es un centro; se piden sus vecinas
//     del orden [centro - atras, centro + adelante] que no se hayan pedido ya.
// Nada de aqui toca Vulkan ni el juego: son listas de claves de receta (LocalShaderWarmup::RecipeKey). Sin Activar no
// hace nada (g_activa 0: una carga relajada en BindPipelineHandle).
// Archivo <grabacion>.ruta: "KytySceneRuta1:" identidad, XXH3 de la carga, carga = numero de escenas; por escena: id,
// n de `viaje`, n de `fin`, sus claves (2 palabras cada una). Ausente, ajeno o danado: se empieza vacio.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <xxhash.h>

namespace SceneRuta {

inline constexpr uint32_t Ninguna   = 0;
inline constexpr size_t   MaxViaje  = 2048; // lo primero ligado en una llegada
inline constexpr size_t   MaxCabeza = 1024; // principio de la visita (lo global: cielo, personaje, postproceso)
inline constexpr size_t   MaxCola   = 3072; // final de la visita (donde se dejo)
inline constexpr size_t   MinVisita = 64;   // una visita con menos ligadas no sustituye a lo guardado (pantallas de carga)
inline constexpr size_t   MaxOrden  = 1u << 20u;

struct Estado {
	std::mutex mutex;
	std::mutex save_mutex; // (Save entero; se toma antes que `mutex`)
	// Guardado (por escena).
	std::unordered_map<uint32_t, std::vector<uint64_t>> viaje, fin;
	std::filesystem::path                               path;
	std::string                                         identity;
	bool                                                dirty = false;
	// La visita en curso.
	uint32_t                               escena   = Ninguna;
	bool                                   de_viaje = false; // la visita empezo viajando (no es la primera de la sesion)
	std::vector<uint64_t>                  orden;
	std::unordered_map<uint64_t, uint32_t> pos;
	std::vector<uint8_t>                   pedido, centro;
	std::vector<uint32_t>                  centros;      // pendientes de Pedir
	std::vector<uint64_t>                  cabeza, cola; // lo ligado en la visita: principio y anillo del final
	size_t                                 cola_at = 0, ligadas = 0;
	uint32_t                               adelante = 256, atras = 96;
	// Contadores (la linea [ruta]).
	uint64_t n_ligadas = 0, n_conocidas = 0, n_centros = 0, n_pedidas = 0;
};
inline Estado& Get() {
	static Estado* const e = new Estado(); // (nunca destruido: los hilos que ligan pueden sobrevivir a la destruccion estatica)
	return *e;
}
inline std::atomic<uint32_t> g_activa {0};

inline bool Activa() { return g_activa.load(std::memory_order_relaxed) != 0; }

// La cola de la visita en orden (de la mas antigua a la mas nueva).
inline std::vector<uint64_t> ColaEnOrden(const Estado& e) {
	const size_t n = e.cola.size();
	if (n < MaxCola) return e.cola;
	std::vector<uint64_t> out;
	out.reserve(n);
	for (size_t i = 0; i < n; ++i) out.push_back(e.cola[(e.cola_at + i) % n]);
	return out;
}

// (Bajo el mutex) Lo ligado en la visita en curso pasa a lo guardado: `viaje` si la visita empezo viajando (su principio)
// y `fin` siempre (principio + final). Una visita corta (MinVisita) no sustituye nada.
inline void GuardarVisita(Estado& e) {
	if (e.escena == Ninguna || e.ligadas < MinVisita) return;
	std::vector<uint64_t> todo = e.cabeza;
	const auto            cola = ColaEnOrden(e);
	todo.insert(todo.end(), cola.begin(), cola.end());
	if (e.de_viaje) {
		std::vector<uint64_t> primero(todo.begin(), todo.begin() + static_cast<std::ptrdiff_t>(std::min(todo.size(), MaxViaje)));
		if (auto& viaje = e.viaje[e.escena]; viaje != primero) {
			viaje   = std::move(primero);
			e.dirty = true;
		}
	}
	if (auto& fin = e.fin[e.escena]; fin != todo) {
		fin     = std::move(todo);
		e.dirty = true;
	}
}

// Cualquier hilo que liga: la receta `recipe` ligada por primera vez en esta visita a `escena_ahora` (la del juego).
inline void NoteUse(uint32_t escena_ahora, uint64_t recipe) {
	if (recipe == 0 || escena_ahora == Ninguna) return;
	auto&           e = Get();
	std::lock_guard lock(e.mutex);
	// (Entre que el juego cambia de escena y Entrar: lo ligado es de la carga, de ninguna de las dos listas.)
	if (e.escena != escena_ahora) return;
	// (Su sitio en el orden; una grabada en esta sesion va al final: ya esta hecha y detras solo tiene lo recien visto,
	// asi que no es centro. Cada receta cuenta una vez por visita: `centro` es tambien "ya ligada en esta visita".)
	auto       found = e.pos.find(recipe);
	const bool nueva = found == e.pos.end();
	if (nueva) {
		if (e.orden.size() >= MaxOrden) return;
		found = e.pos.emplace(recipe, static_cast<uint32_t>(e.orden.size())).first;
		e.orden.push_back(recipe);
		e.pedido.push_back(1);
		e.centro.push_back(0);
	}
	const uint32_t index = found->second;
	if (e.centro[index] != 0) return;
	e.centro[index] = 1;
	e.pedido[index] = 1; // (ya existe: nadie tiene que pedirla)
	e.n_ligadas++;
	e.ligadas++;
	if (e.cabeza.size() < MaxCabeza) {
		e.cabeza.push_back(recipe);
	} else if (e.cola.size() < MaxCola) {
		e.cola.push_back(recipe);
	} else {
		e.cola[e.cola_at] = recipe;
		e.cola_at         = (e.cola_at + 1) % MaxCola;
	}
	if (nueva) return;
	e.n_conocidas++;
	e.centros.push_back(index);
	e.n_centros++;
}

// El hilo del precalentado: el juego entro en `escena`; `orden` son sus recetas grabadas en el orden de la grabacion
// (sin repetir). Devuelve lo SEGURO a hacer ya (a lo sumo `tope`): lo guardado de la ultima llegada o del final de la
// ultima visita; si hay poco guardado (la primera sesion con esto), el principio del orden (y su final en la primera
// escena de la sesion: lo jugado mas recientemente).
inline std::vector<uint64_t> Entrar(uint32_t escena, std::vector<uint64_t> orden, bool primera, size_t tope) {
	auto&           e = Get();
	std::lock_guard lock(e.mutex);
	GuardarVisita(e);
	e.escena   = escena;
	e.de_viaje = !primera;
	if (orden.size() > MaxOrden) orden.resize(MaxOrden);
	e.orden = std::move(orden);
	e.pos.clear();
	e.pos.reserve(e.orden.size());
	for (uint32_t i = 0; i < e.orden.size(); ++i) e.pos.emplace(e.orden[i], i);
	e.pedido.assign(e.orden.size(), 0);
	e.centro.assign(e.orden.size(), 0);
	e.centros.clear();
	e.cabeza.clear();
	e.cola.clear();
	e.cola_at = 0;
	e.ligadas = 0;
	std::vector<uint64_t> out;
	const auto            toma = [&](uint64_t recipe) {
		if (out.size() >= tope) return;
		const auto found = e.pos.find(recipe);
		if (found == e.pos.end() || e.pedido[found->second] != 0) return;
		e.pedido[found->second] = 1;
		out.push_back(recipe);
	};
	const auto fin   = e.fin.find(escena);
	const auto viaje = e.viaje.find(escena);
	if (primera) {
		// (Se reanuda donde se dejo: el final de la ultima visita y su principio, luego la ultima llegada.)
		if (fin != e.fin.end()) {
			// (La mitad del tope para el final, lo mas nuevo primero; luego el principio; luego lo que quede del final.)
			const auto&  todo  = fin->second;
			const size_t corte = std::min(todo.size(), MaxCabeza);
			size_t       i     = todo.size();
			for (size_t n = 0; i > corte && n < tope / 2; --i, ++n) toma(todo[i - 1]);
			for (size_t j = 0; j < corte; ++j) toma(todo[j]);
			for (; i > corte; --i) toma(todo[i - 1]);
		}
		if (viaje != e.viaje.end())
			for (const auto recipe: viaje->second) toma(recipe);
	} else {
		if (viaje != e.viaje.end())
			for (const auto recipe: viaje->second) toma(recipe);
		if (fin != e.fin.end())
			for (size_t i = 0; i < std::min(fin->second.size(), MaxCabeza); ++i) toma(fin->second[i]);
	}
	// Poco guardado: el principio del orden (lo que se vio primero en la escena: su llegada) y, en la primera escena de la
	// sesion, tambien su final (lo ultimo grabado).
	constexpr size_t Poco = 256, Principio = 1024, Final = 512;
	if (out.size() < Poco) {
		for (size_t i = 0; i < std::min(e.orden.size(), Principio); ++i) toma(e.orden[i]);
		if (primera)
			for (size_t i = e.orden.size(); i > 0 && e.orden.size() - i < Final; --i) toma(e.orden[i - 1]);
	}
	e.n_pedidas += out.size();
	return out;
}

// El hilo del precalentado, jugando: las vecinas en el orden de los centros pendientes que nadie ha pedido aun. `tope`
// es blando: la ventana de un centro no se parte.
inline std::vector<uint64_t> Pedir(size_t tope) {
	auto&                 e = Get();
	std::lock_guard       lock(e.mutex);
	std::vector<uint64_t> out;
	while (!e.centros.empty() && out.size() < tope) {
		const uint32_t c = e.centros.back();
		e.centros.pop_back();
		const size_t first = c > e.atras ? c - e.atras : 0;
		const size_t last  = std::min<size_t>(e.orden.size(), static_cast<size_t>(c) + e.adelante + 1);
		for (size_t i = first; i < last; ++i) {
			if (e.pedido[i] != 0) continue;
			e.pedido[i] = 1;
			out.push_back(e.orden[i]);
		}
	}
	e.n_pedidas += out.size();
	return out;
}

inline size_t CentrosPendientes() {
	auto&           e = Get();
	std::lock_guard lock(e.mutex);
	return e.centros.size();
}

struct Cuenta {
	uint64_t ligadas = 0, conocidas = 0, centros = 0, pedidas = 0;
	size_t   orden = 0;
};
inline Cuenta Contar() {
	auto&           e = Get();
	std::lock_guard lock(e.mutex);
	return {e.n_ligadas, e.n_conocidas, e.n_centros, e.n_pedidas, e.orden.size()};
}

inline bool Load(const std::filesystem::path& path, const std::string& identity) {
	auto&           e = Get();
	std::lock_guard lock(e.mutex);
	e.path     = path;
	e.identity = "KytySceneRuta1:" + identity;
	e.viaje.clear();
	e.fin.clear();
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file) return true;
	const auto size = static_cast<uint64_t>(file.tellg());
	if (size < e.identity.size() + 8 || (size - e.identity.size() - 8) % 4 != 0) return false;
	std::string           saved(e.identity.size(), '\0');
	uint64_t              checksum = 0;
	std::vector<uint32_t> words((size - e.identity.size() - 8) / 4);
	file.seekg(0);
	file.read(saved.data(), static_cast<std::streamsize>(saved.size()));
	file.read(reinterpret_cast<char*>(&checksum), 8);
	file.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(words.size() * 4));
	if (!file || saved != e.identity || XXH3_64bits(words.data(), words.size() * 4) != checksum) return false;
	size_t     at   = 0;
	const auto take = [&](uint32_t& out) { return at < words.size() ? (out = words[at++], true) : false; };
	const auto fail = [&] {
		e.viaje.clear();
		e.fin.clear();
		return false;
	};
	uint32_t escenas = 0;
	if (!take(escenas)) return false;
	for (uint32_t i = 0; i < escenas; ++i) {
		uint32_t escena = 0, n_viaje = 0, n_fin = 0;
		if (!take(escena) || !take(n_viaje) || !take(n_fin) || n_viaje > MaxViaje || n_fin > MaxCabeza + MaxCola ||
		    words.size() - at < (uint64_t {n_viaje} + n_fin) * 2)
			return fail();
		const auto lee = [&](std::vector<uint64_t>& out, uint32_t n) {
			out.reserve(n);
			for (uint32_t r = 0; r < n; ++r, at += 2) out.push_back(uint64_t {words[at]} | uint64_t {words[at + 1]} << 32u);
		};
		lee(e.viaje[escena], n_viaje);
		lee(e.fin[escena], n_fin);
	}
	if (at != words.size()) return fail();
	return true;
}

// Lo ligado en la visita en curso pasa a lo guardado y, si algo cambio, se escribe (archivo temporal renombrado encima).
// El archivo se escribe sin el mutex de NoteUse (el hilo de render no espera al disco): bajo el solo se copian las listas.
inline bool Save() {
	auto&                 e = Get();
	std::lock_guard       saving(e.save_mutex);
	std::vector<uint32_t> words;
	std::filesystem::path path;
	std::string           identity;
	{
		std::lock_guard lock(e.mutex);
		if (e.path.empty()) return true;
		GuardarVisita(e);
		if (!e.dirty) return true;
		std::unordered_set<uint32_t> escenas;
		for (const auto& [escena, lista]: e.viaje) escenas.insert(escena);
		for (const auto& [escena, lista]: e.fin) escenas.insert(escena);
		words.push_back(static_cast<uint32_t>(escenas.size()));
		const auto pon = [&](const std::vector<uint64_t>& lista) {
			for (const auto recipe: lista) {
				words.push_back(static_cast<uint32_t>(recipe));
				words.push_back(static_cast<uint32_t>(recipe >> 32u));
			}
		};
		static const std::vector<uint64_t> vacia;
		for (const auto escena: escenas) {
			const auto  v     = e.viaje.find(escena);
			const auto  f     = e.fin.find(escena);
			const auto& viaje = v != e.viaje.end() ? v->second : vacia;
			const auto& fin   = f != e.fin.end() ? f->second : vacia;
			words.push_back(escena);
			words.push_back(static_cast<uint32_t>(viaje.size()));
			words.push_back(static_cast<uint32_t>(fin.size()));
			pon(viaje);
			pon(fin);
		}
		path     = e.path;
		identity = e.identity;
		e.dirty  = false;
	}
	const auto again = [&] {
		std::lock_guard lock(e.mutex);
		e.dirty = true; // (no se escribio: la proxima vez)
		return false;
	};
	const uint64_t checksum  = XXH3_64bits(words.data(), words.size() * 4);
	auto           temporary = path;
	temporary += ".tmp";
	std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
	file.write(identity.data(), static_cast<std::streamsize>(identity.size()));
	file.write(reinterpret_cast<const char*>(&checksum), 8);
	file.write(reinterpret_cast<const char*>(words.data()), static_cast<std::streamsize>(words.size() * 4));
	file.close();
	std::error_code error;
	if (!file) return again();
	std::filesystem::rename(temporary, path, error);
	if (error) return again();
	return true;
}

// Enciende el apuntado (BindPipelineHandle). `adelante`/`atras`: la ventana de vecinas de cada centro.
inline void Activar(uint32_t adelante, uint32_t atras) {
	auto& e = Get();
	{
		std::lock_guard lock(e.mutex);
		e.adelante = adelante;
		e.atras    = atras;
	}
	g_activa.store(1, std::memory_order_release);
}

} // namespace SceneRuta
