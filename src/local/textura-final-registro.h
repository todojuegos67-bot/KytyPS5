#pragma once
// (textura-final) El registro de los rangos "finales" de las texturas del streaming (textura-final.h): logica pura, sin
// sistema operativo, para el simulador (tests/textura_final_sim.cpp) y para textura-final.cpp. No es seguro entre hilos:
// quien lo usa tiene su mutex.
//
// Un rango final son paginas enteras de 4 KiB de una parte de textura que el streamer del juego copio (CTexture::
// SetCurrentStreamingChunk, eboot+0x901330) y que la GPU ya tiene subida en su imagen. Desde que es final hasta que el
// juego libera, desmapea, baja de detalle o vuelve a escribir esa memoria, nadie necesita sus bytes de RAM: se pueden
// devolver a Windows (una sola copia: la de la GPU). Ideas de VODKA (skuza-oss/vodka, crates/larp-gpu/src/streamed.rs y
// finals.rs, GPL-3): un rango final tiene una generacion que ningun otro tuvo; un evento nuevo encima lo termina; solo
// paginas que contienen SOLO bytes de esa textura (aqui: ninguna imagen ni bufer mas encima).

#include <algorithm>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace TexturaFinal {

constexpr uint64_t Pagina = 4096;

// Por que deja de ser final un rango (el orden es el de la linea [textura-final]).
enum class Causa : uint8_t {
	Liberado,   // el asignador del motor libero el bloque (eboot+0x80f550, demonsSoulsPageFree.cpp)
	Desmapeado, // la memoria se desmapea (GpuResourceManager::UnmapMemory)
	Reaplicado, // el streamer copio otra vez encima (SetCurrentStreamingChunk subiendo)
	Bajado,     // el streamer bajo de detalle la textura (SetCurrentStreamingChunk bajando: suelta esas partes)
	Escrito,    // una escritura de la CPU del juego (fallo de pagina vigilada)
	Host,       // una escritura del emulador (InvalidateMemory, TryWriteBacking...)
	Imagen,     // la imagen dueña se fue o deja de vigilarse (si ya estaba descartado: perdida)
	Fallo,      // la comprobacion encontro los bytes cambiados, o no se pudo descartar
	NoApto,     // al ir a descartar ya no cumplia (alias de memoria directa, sin vigilancia...)
	Count
};

inline const char* NombreCausa(Causa causa) {
	static const char* nombres[] = {"liberado", "desmapeado", "reaplicado", "bajado", "escrito", "host", "imagen", "fallo", "no-apto"};
	return static_cast<size_t>(causa) < sizeof(nombres) / sizeof(nombres[0]) ? nombres[static_cast<size_t>(causa)] : "?";
}

struct Rango {
	uint64_t begin = 0, end = 0;   // [begin, end): paginas enteras de la vista del juego
	uint64_t textura   = 0;        // el CTexture del juego (r14 en el apply)
	int32_t  parte     = 0;        // su parte (chunk) de streaming
	uint64_t serial    = 0;        // Image::serial de la imagen dueña
	uint64_t imagen    = 0;        // su ImageId (generacion << 32 | indice): el recolector la deja (TextureCache::TexturaFinalTocar)
	uint64_t gen       = 0;        // unica: ningun otro rango la tuvo
	uint64_t tick      = 0;        // tick de la GPU a esperar antes de descartar (la subida va en un envio anterior)
	int64_t  marcado_ns = 0;
	uint64_t suma      = 0;        // suma de los bytes al marcar (hilo trabajador)
	bool     suma_tomada = false;
	bool     gpu_lista   = false;  // el tick ya paso en la GPU
	bool     descartable = false;  // la segunda suma coincidio: se descarta (modo 1) o se habria descartado (modo 2)
	uint64_t descartado  = 0;      // bytes ya devueltos a Windows (modo 1)
	uint8_t  intentos    = 0;      // descartes rechazados por Windows (se reintenta)
};

class Registro {
public:
	using Mapa = std::map<uint64_t, Rango>;

	[[nodiscard]] bool Vacio() const { return m_rangos.empty(); }
	[[nodiscard]] size_t Cuantos() const { return m_rangos.size(); }
	[[nodiscard]] const Mapa& Rangos() const { return m_rangos; }
	[[nodiscard]] Mapa&       Rangos() { return m_rangos; }

	// Algun rango final toca [b, e).
	[[nodiscard]] bool Solapa(uint64_t b, uint64_t e) const {
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e; ++it)
			if (it->second.end > b) return true;
		return false;
	}
	// Algun rango ya descartado (o descartable) toca [b, e).
	[[nodiscard]] bool SolapaDescartado(uint64_t b, uint64_t e) const {
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e; ++it)
			if (it->second.end > b && (it->second.descartado != 0 || it->second.descartable)) return true;
		return false;
	}
	// Bytes descartados de [b, e) (aprox.: los de cada rango que lo toca).
	[[nodiscard]] uint64_t DescartadoEn(uint64_t b, uint64_t e) const {
		uint64_t total = 0;
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e; ++it)
			if (it->second.end > b && it->second.descartado != 0)
				total += std::min(e, it->second.end) - std::max(b, it->second.begin);
		return total;
	}

	// Un rango nuevo (paginas enteras, sin solaparse con otro). Null si no se puede.
	Rango* Anadir(const Rango& nuevo) {
		if (nuevo.begin >= nuevo.end || nuevo.begin % Pagina != 0 || nuevo.end % Pagina != 0 || Solapa(nuevo.begin, nuevo.end))
			return nullptr;
		auto [it, ok] = m_rangos.emplace(nuevo.begin, nuevo);
		if (!ok) return nullptr;
		it->second.gen = ++m_gen;
		m_lo = std::min(m_lo, nuevo.begin);
		m_hi = std::max(m_hi, nuevo.end);
		return &it->second;
	}

	// Termina (quita enteros) los rangos que tocan [b, e); los quitados a `fuera` si no es null. Devuelve cuantos.
	size_t Terminar(uint64_t b, uint64_t e, std::vector<Rango>* fuera) {
		size_t n = 0;
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e;) {
			if (it->second.end <= b) {
				++it;
				continue;
			}
			if (fuera != nullptr) fuera->push_back(it->second);
			it = m_rangos.erase(it);
			n++;
		}
		Recortar();
		return n;
	}
	// Termina los rangos de la textura `textura` de partes mayores que `parte` (el streamer bajo a `parte`).
	size_t TerminarTextura(uint64_t textura, int32_t parte, std::vector<Rango>* fuera) {
		size_t n = 0;
		for (auto it = m_rangos.begin(); it != m_rangos.end();) {
			if (it->second.textura != textura || it->second.parte <= parte) {
				++it;
				continue;
			}
			if (fuera != nullptr) fuera->push_back(it->second);
			it = m_rangos.erase(it);
			n++;
		}
		Recortar();
		return n;
	}
	// Termina los rangos de la imagen `serial` que tocan [b, e).
	size_t TerminarImagen(uint64_t serial, uint64_t b, uint64_t e, std::vector<Rango>* fuera) {
		size_t n = 0;
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e;) {
			if (it->second.end <= b || it->second.serial != serial) {
				++it;
				continue;
			}
			if (fuera != nullptr) fuera->push_back(it->second);
			it = m_rangos.erase(it);
			n++;
		}
		Recortar();
		return n;
	}
	// Termina un rango concreto (begin y generacion). False si ya no estaba.
	bool TerminarUno(uint64_t begin, uint64_t gen, std::vector<Rango>* fuera) {
		const auto it = m_rangos.find(begin);
		if (it == m_rangos.end() || it->second.gen != gen) return false;
		if (fuera != nullptr) fuera->push_back(it->second);
		m_rangos.erase(it);
		Recortar();
		return true;
	}
	[[nodiscard]] Rango* Buscar(uint64_t begin, uint64_t gen) {
		const auto it = m_rangos.find(begin);
		return it == m_rangos.end() || it->second.gen != gen ? nullptr : &it->second;
	}

	// [b, e) menos los rangos finales, en trozos ordenados a `fuera` (vaciado antes). Para marcar sucio sin tocar lo final:
	// el redondeo de una escritura vecina (granulos de 1 MiB, TextureCache::TryInvalidatePartial) no lo cambio.
	void Restar(uint64_t b, uint64_t e, std::vector<std::pair<uint64_t, uint64_t>>& fuera) const {
		fuera.clear();
		uint64_t cursor = b;
		for (auto it = Primero(b); it != m_rangos.end() && it->first < e; ++it) {
			if (it->second.end <= cursor) continue;
			if (it->first > cursor) fuera.emplace_back(cursor, it->first);
			cursor = std::max(cursor, it->second.end);
			if (cursor >= e) break;
		}
		if (cursor < e) fuera.emplace_back(cursor, e);
	}

	// Cotas que nunca se quedan cortas (para el rechazo rapido sin mutex): [Lo, Hi).
	[[nodiscard]] uint64_t Lo() const { return m_lo; }
	[[nodiscard]] uint64_t Hi() const { return m_hi; }
	[[nodiscard]] uint64_t UltimaGen() const { return m_gen; }

private:
	[[nodiscard]] Mapa::const_iterator Primero(uint64_t b) const {
		auto it = m_rangos.upper_bound(b);
		if (it != m_rangos.begin() && std::prev(it)->second.end > b) --it;
		return it;
	}
	[[nodiscard]] Mapa::iterator Primero(uint64_t b) {
		auto it = m_rangos.upper_bound(b);
		if (it != m_rangos.begin() && std::prev(it)->second.end > b) --it;
		return it;
	}
	void Recortar() {
		if (m_rangos.empty()) {
			m_lo = UINT64_MAX;
			m_hi = 0;
		}
	}
	Mapa     m_rangos;
	uint64_t m_gen = 0, m_lo = UINT64_MAX, m_hi = 0;
};

} // namespace TexturaFinal
