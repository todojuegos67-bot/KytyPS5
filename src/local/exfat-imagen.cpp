#include "local/exfat-imagen.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace ExfatImagen {

namespace {

constexpr uint32_t kFatFin     = 0xFFFFFFFFu;
constexpr uint32_t kFatMalo    = 0xFFFFFFF7u;
constexpr uint32_t kMaxNodos   = 4u << 20u;   // 4 M archivos y directorios
constexpr uint32_t kMaxHondura = 128;         // directorios dentro de directorios
constexpr uint64_t kMaxDir     = 256ull << 20u; // bytes de un directorio
constexpr size_t   kMaxErrores = 64;

uint16_t U16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8u)); }
uint32_t U32(const uint8_t* p) { return p[0] | (p[1] << 8u) | (p[2] << 16u) | (static_cast<uint32_t>(p[3]) << 24u); }
uint64_t U64(const uint8_t* p) { return U32(p) | (static_cast<uint64_t>(U32(p + 4)) << 32u); }

// El archivo de la imagen: lecturas por desplazamiento, sin posicion compartida (seguras desde varios hilos).
class Disco {
public:
	~Disco() {
#if defined(_WIN32)
		if (m_h != INVALID_HANDLE_VALUE) CloseHandle(m_h);
#else
		if (m_fd >= 0) close(m_fd);
#endif
	}
	bool Abrir(const std::filesystem::path& ruta, std::string* error) {
#if defined(_WIN32)
		m_h = CreateFileW(ruta.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, nullptr);
		if (m_h == INVALID_HANDLE_VALUE) {
			*error = "no se puede abrir el archivo (error de Windows " + std::to_string(GetLastError()) + ")";
			return false;
		}
		LARGE_INTEGER size {};
		if (GetFileSizeEx(m_h, &size) == 0) {
			*error = "no se puede leer el tamano del archivo";
			return false;
		}
		m_tamano = static_cast<uint64_t>(size.QuadPart);
#else
		m_fd = open(ruta.c_str(), O_RDONLY | O_CLOEXEC);
		if (m_fd < 0) {
			*error = std::string("no se puede abrir el archivo (") + std::strerror(errno) + ")";
			return false;
		}
		struct stat st {};
		if (fstat(m_fd, &st) != 0) {
			*error = "no se puede leer el tamano del archivo";
			return false;
		}
		m_tamano = static_cast<uint64_t>(st.st_size);
#endif
		return true;
	}
	[[nodiscard]] uint64_t Tamano() const { return m_tamano; }
	// Los bytes leidos (menos al final del archivo o en un error).
	uint64_t Leer(uint64_t offset, uint64_t n, void* datos) const {
		auto*    out   = static_cast<uint8_t*>(datos);
		uint64_t hecho = 0;
		while (hecho < n) {
			const uint64_t pide = std::min<uint64_t>(n - hecho, 1u << 30u);
#if defined(_WIN32)
			OVERLAPPED ov {};
			const uint64_t at = offset + hecho;
			ov.Offset         = static_cast<DWORD>(at);
			ov.OffsetHigh     = static_cast<DWORD>(at >> 32u);
			DWORD got         = 0;
			if (ReadFile(m_h, out + hecho, static_cast<DWORD>(pide), &got, &ov) == 0 || got == 0) break;
#else
			const ssize_t got = pread(m_fd, out + hecho, static_cast<size_t>(pide), static_cast<off_t>(offset + hecho));
			if (got < 0 && errno == EINTR) continue;
			if (got <= 0) break;
#endif
			hecho += static_cast<uint64_t>(got);
		}
		return hecho;
	}

private:
#if defined(_WIN32)
	HANDLE m_h = INVALID_HANDLE_VALUE;
#else
	int m_fd = -1;
#endif
	uint64_t m_tamano = 0;
};

struct Tramo {
	uint64_t en_archivo; // byte del archivo donde empieza
	uint64_t en_imagen;  // byte de la imagen
	uint64_t largo;
};

struct Nodo {
	std::string           nombre;
	uint64_t              tamano  = 0;
	uint64_t              validos = 0; // ValidDataLength: lo de detras se lee como ceros
	bool                  archivo = false;
	std::vector<Tramo>    tramos;
	std::vector<uint32_t> hijos;
};

void Utf16AUtf8(const uint16_t* s, size_t n, std::string* out) {
	for (size_t i = 0; i < n; i++) {
		uint32_t c = s[i];
		if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] <= 0xDFFF) {
			c = 0x10000 + ((c - 0xD800) << 10u) + (s[i + 1] - 0xDC00);
			i++;
		} else if (c >= 0xD800 && c <= 0xDFFF) {
			c = 0xFFFD;
		}
		if (c < 0x80) {
			out->push_back(static_cast<char>(c));
		} else if (c < 0x800) {
			out->push_back(static_cast<char>(0xC0 | (c >> 6u)));
			out->push_back(static_cast<char>(0x80 | (c & 0x3Fu)));
		} else if (c < 0x10000) {
			out->push_back(static_cast<char>(0xE0 | (c >> 12u)));
			out->push_back(static_cast<char>(0x80 | ((c >> 6u) & 0x3Fu)));
			out->push_back(static_cast<char>(0x80 | (c & 0x3Fu)));
		} else {
			out->push_back(static_cast<char>(0xF0 | (c >> 18u)));
			out->push_back(static_cast<char>(0x80 | ((c >> 12u) & 0x3Fu)));
			out->push_back(static_cast<char>(0x80 | ((c >> 6u) & 0x3Fu)));
			out->push_back(static_cast<char>(0x80 | (c & 0x3Fu)));
		}
	}
}

// La clave del indice: la ruta sin '/' sobrantes, '\\' como '/', ASCII en minusculas. nullopt con "..".
std::optional<std::string> Clave(std::string_view ruta) {
	std::string clave;
	size_t      i = 0;
	while (i < ruta.size()) {
		size_t j = i;
		while (j < ruta.size() && ruta[j] != '/' && ruta[j] != '\\') j++;
		const auto parte = ruta.substr(i, j - i);
		if (parte == "..") return std::nullopt;
		if (!parte.empty() && parte != ".") {
			if (!clave.empty()) clave += '/';
			for (char c: parte) clave += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + ('a' - 'A')) : c;
		}
		i = j + 1;
	}
	return clave;
}

} // namespace

struct Imagen::Privado {
	Disco                                     disco;
	Resumen                                   info;
	std::vector<std::string>                  errores;
	std::vector<Nodo>                         nodos; // 0 = raiz
	std::unordered_map<std::string, uint32_t> indice;

	// Geometria.
	uint32_t sector_shift = 9, cluster_shift = 12;
	uint64_t fat_inicio = 0, heap_inicio = 0;
	uint32_t clusteres = 0;

	// Durante la apertura: la FAT por bloques de 1 MiB (mapeo directo) y el bitmap.
	static constexpr uint32_t kFatBloque = 1u << 20u;
	static constexpr uint32_t kFatSlots  = 8;
	struct FatSlot {
		uint64_t             bloque = UINT64_MAX;
		std::vector<uint8_t> datos;
	};
	std::array<FatSlot, kFatSlots> fat_cache;
	std::vector<uint8_t>           fat_entera; // the whole FAT while opening (Siguiente)
	bool                           fat_entera_probada = false;
	std::vector<uint8_t>           bitmap;
	bool                           fallo_io = false;

	// La cache de lecturas pequenas: bloques de 64 KiB de la imagen, cada hueco con su cerrojo.
	static constexpr uint32_t kBloque = 64u << 10u;
	static constexpr uint32_t kHuecos = 32;
	struct Hueco {
		std::mutex           cerrojo;
		uint64_t             bloque = UINT64_MAX;
		uint64_t             largo  = 0;
		std::vector<uint8_t> datos;
	};
	mutable std::array<Hueco, kHuecos> cache;

	void Error(std::string e) {
		if (errores.size() < kMaxErrores) errores.push_back(std::move(e));
	}

	[[nodiscard]] uint64_t BytesCluster() const { return uint64_t {1} << cluster_shift; }
	[[nodiscard]] bool     ClusterValido(uint32_t c) const { return c >= 2 && c - 2 < clusteres; }
	[[nodiscard]] uint64_t OffsetCluster(uint32_t c) const { return heap_inicio + (uint64_t {c - 2} << cluster_shift); }

	// El siguiente de la cadena (kFatMalo tambien si la FAT no se puede leer).
	uint32_t Siguiente(uint32_t c) {
		// The whole FAT at once when it is up to 256 MiB (64 M clusters: any game image): a fragmented chain jumps all over it.
		if (!fat_entera_probada) {
			fat_entera_probada = true;
			const uint64_t bytes = (uint64_t {clusteres} + 2) * 4;
			if (bytes <= (256ull << 20u)) {
				fat_entera.resize(bytes);
				if (disco.Leer(fat_inicio, bytes, fat_entera.data()) != bytes) fat_entera.clear();
			}
		}
		if (!fat_entera.empty()) return c < clusteres + 2 ? U32(fat_entera.data() + uint64_t {c} * 4) : kFatMalo;
		const uint64_t at     = fat_inicio + uint64_t {c} * 4;
		const uint64_t bloque = at / kFatBloque;
		auto&          slot   = fat_cache[bloque % kFatSlots];
		if (slot.bloque != bloque) {
			slot.datos.resize(kFatBloque);
			const auto got = disco.Leer(bloque * kFatBloque, kFatBloque, slot.datos.data());
			slot.datos.resize(got);
			slot.bloque = bloque;
		}
		const uint64_t dentro = at - bloque * kFatBloque;
		if (dentro + 4 > slot.datos.size()) {
			fallo_io = true;
			return kFatMalo;
		}
		return U32(slot.datos.data() + dentro);
	}

	// Los tramos de `largo` bytes desde `primero` (contiguos con NoFatChain, por la FAT si no). Con largo_desconocido
	// (el directorio raiz) sigue la FAT hasta su final y deja el largo en *largo. "" = bien; si no, la causa.
	std::string Cadena(uint32_t primero, bool sin_fat, uint64_t* largo, bool largo_desconocido, std::vector<Tramo>* tramos) {
		tramos->clear();
		const uint64_t cs = BytesCluster();
		if (!largo_desconocido && *largo == 0) return {};
		if (!ClusterValido(primero)) return "primer cluster " + std::to_string(primero) + " fuera del volumen";
		if (!largo_desconocido && *largo > (uint64_t {clusteres} << cluster_shift)) return "tamano mayor que el volumen";
		const uint64_t necesarios = largo_desconocido ? uint64_t {clusteres} : (*largo + cs - 1) >> cluster_shift;
		const auto     anade      = [&](uint32_t c, uint64_t indice) {
            const uint64_t img = OffsetCluster(c);
            if (!tramos->empty() && tramos->back().en_imagen + tramos->back().largo == img) {
                tramos->back().largo += cs;
            } else {
                tramos->push_back({indice << cluster_shift, img, cs});
            }
		};
		if (sin_fat) {
			if (uint64_t {primero} - 2 + necesarios > clusteres) return "cadena contigua (NoFatChain) fuera del volumen";
			tramos->push_back({0, OffsetCluster(primero), necesarios << cluster_shift});
		} else {
			uint32_t c = primero;
			uint64_t i = 0;
			for (;;) {
				anade(c, i);
				i++;
				const uint32_t s = Siguiente(c);
				if (s == kFatFin) break;
				if (fallo_io) return "FAT ilegible (la imagen esta cortada)";
				if (s == kFatMalo) return "cluster marcado como defectuoso en la FAT (" + std::to_string(c) + ")";
				if (!ClusterValido(s)) return "cadena rota: la FAT de " + std::to_string(c) + " apunta a " + std::to_string(s);
				if (i >= necesarios) {
					return largo_desconocido ? "cadena en bucle (mas larga que el volumen)"
					                         : "cadena mas larga que el archivo (bucle o FAT corrupta)";
				}
				c = s;
			}
			if (!largo_desconocido && i < necesarios)
				return "cadena rota: " + std::to_string(i) + " clusteres de " + std::to_string(necesarios) + " necesarios";
		}
		if (largo_desconocido) *largo = (tramos->empty() ? 0 : tramos->back().en_archivo + tramos->back().largo);
		// Recorta el ultimo tramo al largo.
		uint64_t total = 0;
		for (auto& t: *tramos) {
			if (total + t.largo > *largo) t.largo = *largo - total;
			total += t.largo;
		}
		// El final de la imagen.
		for (const auto& t: *tramos)
			if (t.en_imagen + t.largo > disco.Tamano()) return "datos fuera del final de la imagen (imagen cortada)";
		// El bitmap (solo aviso: los datos siguen siendo legibles).
		if (!bitmap.empty()) {
			for (const auto& t: *tramos) {
				const uint64_t c0 = ((t.en_imagen - heap_inicio) >> cluster_shift), n = (t.largo + cs - 1) >> cluster_shift;
				for (uint64_t k = c0; k < c0 + n; k++)
					if ((k >> 3u) < bitmap.size() && (bitmap[k >> 3u] & (1u << (k & 7u))) == 0) info.fuera_de_bitmap++;
			}
		}
		return {};
	}

	bool LeerTramos(const std::vector<Tramo>& tramos, std::vector<uint8_t>* out) {
		uint64_t total = 0;
		for (const auto& t: tramos) total += t.largo;
		out->resize(total);
		for (const auto& t: tramos)
			if (disco.Leer(t.en_imagen, t.largo, out->data() + t.en_archivo) != t.largo) return false;
		return true;
	}

	std::string AbrirTodo(const std::filesystem::path& ruta) {
		std::string error;
		if (!disco.Abrir(ruta, &error)) return error;
		uint8_t arranque[12 * 512] = {};
		if (disco.Tamano() < 12 * 512 || disco.Leer(0, 512, arranque) != 512) return "demasiado pequena para ser un exFAT";
		if (std::memcmp(arranque + 3, "EXFAT   ", 8) != 0) {
			if (std::memcmp(arranque, "\x7F" "CNT", 4) == 0 || std::memcmp(arranque, "\x7F" "FIH", 4) == 0)
				return "no es exFAT: parece un .pkg (cifrado); hace falta el volcado ya descifrado en exFAT";
			if (std::memcmp(arranque + 3, "NTFS", 4) == 0) return "no es exFAT: es NTFS";
			if (std::memcmp(arranque + 82, "FAT32", 5) == 0 || std::memcmp(arranque + 54, "FAT", 3) == 0) return "no es exFAT: es FAT12/16/32";
			if (arranque[510] == 0x55 && arranque[511] == 0xAA && arranque[446 + 4] != 0)
				return "no es exFAT: parece un disco con tabla de particiones (MBR); hace falta la imagen de la particion";
			return "no es exFAT (falta la firma EXFAT en el sector de arranque)";
		}
		if (arranque[510] != 0x55 || arranque[511] != 0xAA) return "sector de arranque sin la firma 55AA";
		for (int i = 11; i < 64; i++)
			if (arranque[i] != 0) return "sector de arranque invalido (MustBeZero no es cero)";
		sector_shift  = arranque[108];
		cluster_shift = arranque[109];
		if (sector_shift < 9 || sector_shift > 12) return "tamano de sector invalido (shift " + std::to_string(sector_shift) + ")";
		if (cluster_shift > 25 - sector_shift) return "tamano de cluster invalido";
		cluster_shift += sector_shift;
		const uint64_t sector = uint64_t {1} << sector_shift;
		if (disco.Tamano() < 12 * sector) return "imagen cortada (no cabe la region de arranque)";
		// La suma de control de la region de arranque (sectores 0-10, comparada con el 11).
		{
			std::vector<uint8_t> region(12 * sector);
			if (disco.Leer(0, region.size(), region.data()) != region.size()) return "no se puede leer la region de arranque";
			uint32_t suma = 0;
			for (uint64_t i = 0; i < 11 * sector; i++) {
				if (i == 106 || i == 107 || i == 112) continue;
				suma = ((suma & 1u) != 0 ? 0x80000000u : 0u) + (suma >> 1u) + region[i];
			}
			for (uint64_t i = 11 * sector; i < 12 * sector; i += 4)
				if (U32(region.data() + i) != suma) return "suma de control del sector de arranque incorrecta (imagen corrupta)";
		}
		const uint64_t sectores = U64(arranque + 72);
		fat_inicio              = uint64_t {U32(arranque + 80)} << sector_shift;
		const uint64_t fat_largo = uint64_t {U32(arranque + 84)} << sector_shift;
		heap_inicio             = uint64_t {U32(arranque + 88)} << sector_shift;
		clusteres               = U32(arranque + 92);
		const uint32_t raiz     = U32(arranque + 96);
		if (clusteres == 0 || clusteres > 0xFFFFFFF5u) return "numero de clusteres invalido";
		if (fat_largo < (uint64_t {clusteres} + 2) * 4) return "FAT mas pequena que el volumen";
		if (fat_inicio + fat_largo > disco.Tamano()) return "imagen cortada (la FAT pasa del final)";
		const uint64_t fin_heap = heap_inicio + (uint64_t {clusteres} << cluster_shift);
		if (fin_heap > (sectores << sector_shift)) return "la zona de datos pasa del tamano del volumen";
		if (fin_heap > disco.Tamano())
			return "imagen cortada: el volumen mide " + std::to_string(fin_heap) + " bytes y el archivo " + std::to_string(disco.Tamano());
		info.tamano_volumen = sectores << sector_shift;
		info.bytes_cluster  = static_cast<uint32_t>(BytesCluster());
		info.clusteres      = clusteres;

		// El directorio raiz (por la FAT, hasta su final).
		std::vector<Tramo> tramos;
		uint64_t           largo = 0;
		if (auto e = Cadena(raiz, false, &largo, true, &tramos); !e.empty()) return "directorio raiz: " + e;
		if (largo > kMaxDir) return "directorio raiz demasiado grande";
		std::vector<uint8_t> datos;
		if (!LeerTramos(tramos, &datos)) return "no se puede leer el directorio raiz";
		// El bitmap de asignacion (0x81) de la raiz.
		for (size_t i = 0; i + 32 <= datos.size() && datos[i] != 0; i += 32) {
			if (datos[i] == 0x81 && (datos[i + 1] & 1u) == 0) {
				uint64_t           blargo = U64(datos.data() + i + 24);
				std::vector<Tramo> bt;
				if (blargo < (clusteres + 7) / 8) return "bitmap de asignacion mas pequeno que el volumen";
				if (auto e = Cadena(U32(datos.data() + i + 20), false, &blargo, false, &bt); !e.empty()) return "bitmap de asignacion: " + e;
				if (!LeerTramos(bt, &bitmap)) return "no se puede leer el bitmap de asignacion";
				break;
			}
		}
		if (bitmap.empty()) return "falta el bitmap de asignacion (no es un exFAT valido)";

		nodos.push_back({});
		nodos[0].archivo = false;
		indice[""]       = 0;
		struct Pendiente {
			uint32_t             nodo;
			std::string          clave;
			std::vector<uint8_t> datos;
			uint32_t             hondura;
		};
		std::vector<Pendiente> pila;
		pila.push_back({0, "", std::move(datos), 0});
		while (!pila.empty()) {
			Pendiente dir = std::move(pila.back());
			pila.pop_back();
			const auto&  d = dir.datos;
			const size_t n = d.size() / 32;
			for (size_t i = 0; i < n;) {
				const uint8_t* e    = d.data() + i * 32;
				const uint8_t  tipo = e[0];
				if (tipo == 0x00) break;
				if (tipo != 0x85) {
					i++;
					continue;
				}
				const uint32_t sec = e[1];
				const auto     ruta_err = [&](const std::string& nombre) { return (dir.clave.empty() ? "" : dir.clave + "/") + nombre; };
				if (sec < 2 || sec > 18 || i + sec >= n) {
					Error("entrada de directorio invalida en /" + dir.clave + " (numero de entradas secundarias)");
					info.descartados++;
					i++;
					continue;
				}
				// La suma de control del conjunto.
				uint16_t suma = 0;
				for (size_t b = 0; b < (sec + 1) * 32; b++) {
					if (b == 2 || b == 3) continue;
					suma = static_cast<uint16_t>(((suma & 1u) != 0 ? 0x8000u : 0u) + (suma >> 1u) + e[b]);
				}
				const uint8_t* st = e + 32;
				if (suma != U16(e + 2) || st[0] != 0xC0) {
					Error("entrada de directorio corrupta en /" + dir.clave + (suma != U16(e + 2) ? " (suma de control)" : " (sin stream)"));
					info.descartados++;
					i += sec + 1;
					continue;
				}
				const uint16_t attrs     = U16(e + 4);
				const bool     es_dir    = (attrs & 0x10u) != 0;
				const bool     sin_fat   = (st[1] & 2u) != 0;
				const uint32_t nombre_n  = st[3];
				const uint64_t validos   = U64(st + 8);
				const uint32_t primero   = U32(st + 20);
				uint64_t       tamano    = U64(st + 24);
				std::vector<uint16_t> u16;
				for (uint32_t k = 2; k <= sec && u16.size() < nombre_n; k++) {
					const uint8_t* ne = e + size_t {k} * 32;
					if (ne[0] != 0xC1) break;
					for (int c = 0; c < 15 && u16.size() < nombre_n; c++) u16.push_back(U16(ne + 2 + c * 2));
				}
				i += sec + 1;
				std::string nombre;
				Utf16AUtf8(u16.data(), u16.size(), &nombre);
				if (u16.size() != nombre_n || nombre_n == 0 || nombre == "." || nombre == ".." ||
				    nombre.find_first_of(std::string_view("/\\\0", 3)) != std::string::npos) {
					Error("nombre invalido en /" + dir.clave);
					info.descartados++;
					continue;
				}
				if (validos > tamano) {
					Error("/" + ruta_err(nombre) + ": ValidDataLength mayor que el tamano");
					info.descartados++;
					continue;
				}
				if (nodos.size() >= kMaxNodos) return "demasiados archivos (mas de 4 millones)";
				Nodo nodo;
				nodo.nombre  = nombre;
				nodo.archivo = !es_dir;
				nodo.tamano  = es_dir ? 0 : tamano;
				nodo.validos = es_dir ? 0 : validos;
				if (es_dir && tamano > kMaxDir) {
					Error("/" + ruta_err(nombre) + ": directorio demasiado grande");
					info.descartados++;
					continue;
				}
				if (auto err = Cadena(primero, sin_fat, &tamano, false, &nodo.tramos); !err.empty()) {
					Error("/" + ruta_err(nombre) + ": " + err);
					info.descartados++;
					continue;
				}
				std::string clave = *Clave(dir.clave + "/" + nombre);
				if (indice.count(clave) != 0) {
					Error("/" + ruta_err(nombre) + ": nombre repetido");
					info.descartados++;
					continue;
				}
				const auto id = static_cast<uint32_t>(nodos.size());
				std::vector<uint8_t> hijos_datos;
				if (es_dir) {
					if (dir.hondura + 1 > kMaxHondura) {
						Error("/" + ruta_err(nombre) + ": demasiados directorios anidados");
						info.descartados++;
						continue;
					}
					if (!LeerTramos(nodo.tramos, &hijos_datos)) {
						Error("/" + ruta_err(nombre) + ": no se puede leer el directorio");
						info.descartados++;
						continue;
					}
					nodo.tramos.clear();
					nodo.tramos.shrink_to_fit();
					info.directorios++;
				} else {
					info.archivos++;
				}
				nodos.push_back(std::move(nodo));
				nodos[dir.nodo].hijos.push_back(id);
				indice.emplace(clave, id);
				if (es_dir) pila.push_back({id, std::move(clave), std::move(hijos_datos), dir.hondura + 1});
			}
		}
		// La FAT y el bitmap ya no hacen falta.
		for (auto& s: fat_cache) std::vector<uint8_t>().swap(s.datos);
		std::vector<uint8_t>().swap(fat_entera);
		std::vector<uint8_t>().swap(bitmap);
		for (auto& h: cache) h.datos.resize(kBloque);
		return {};
	}

	// Lee de la imagen: las lecturas pequenas por la cache de bloques.
	uint64_t LeerImagen(uint64_t at, uint64_t n, uint8_t* out) const {
		if (n > kBloque / 2) return disco.Leer(at, n, out);
		uint64_t hecho = 0;
		while (hecho < n) {
			const uint64_t pos    = at + hecho;
			const uint64_t bloque = pos / kBloque;
			const uint64_t dentro = pos - bloque * kBloque;
			const uint64_t pide   = std::min<uint64_t>(n - hecho, kBloque - dentro);
			auto&          h      = cache[(bloque * 0x9E3779B97F4A7C15ull >> 59u) % kHuecos];
			std::lock_guard lock(h.cerrojo);
			if (h.bloque != bloque) {
				h.bloque = UINT64_MAX;
				h.largo  = disco.Leer(bloque * kBloque, kBloque, h.datos.data());
				h.bloque = bloque;
			}
			if (dentro >= h.largo) break;
			const uint64_t got = std::min<uint64_t>(pide, h.largo - dentro);
			std::memcpy(out + hecho, h.datos.data() + dentro, got);
			hecho += got;
			if (got < pide) break;
		}
		return hecho;
	}
};

Imagen::Imagen(std::unique_ptr<Privado> p): m_p(std::move(p)) {}
Imagen::~Imagen() = default;

std::unique_ptr<Imagen> Imagen::Abrir(const std::filesystem::path& ruta, std::string* error) {
	auto p = std::make_unique<Privado>();
	std::string e;
	try {
		e = p->AbrirTodo(ruta);
	} catch (const std::bad_alloc&) {
		e = "sin memoria al leer el indice";
	}
	if (!e.empty()) {
		if (error != nullptr) *error = e;
		return nullptr;
	}
	return std::unique_ptr<Imagen>(new Imagen(std::move(p)));
}

std::optional<Entrada> Imagen::Buscar(std::string_view ruta) const {
	const auto clave = Clave(ruta);
	if (!clave) return std::nullopt;
	const auto it = m_p->indice.find(*clave);
	if (it == m_p->indice.end()) return std::nullopt;
	const auto& n = m_p->nodos[it->second];
	return Entrada {it->second, n.tamano, n.archivo};
}

std::vector<Hijo> Imagen::Listar(std::string_view ruta) const {
	std::vector<Hijo> r;
	const auto        e = Buscar(ruta);
	if (!e || e->archivo) return r;
	const auto& n = m_p->nodos[e->id];
	r.reserve(n.hijos.size());
	for (auto h: n.hijos) r.push_back({m_p->nodos[h].nombre, m_p->nodos[h].archivo});
	return r;
}

uint64_t Imagen::Leer(uint32_t id, uint64_t offset, uint64_t tamano, void* datos) const {
	if (id >= m_p->nodos.size() || datos == nullptr) return 0;
	const auto& n = m_p->nodos[id];
	if (!n.archivo || offset >= n.tamano) return 0;
	tamano    = std::min(tamano, n.tamano - offset);
	auto* out = static_cast<uint8_t*>(datos);
	// Detras de ValidDataLength: ceros.
	uint64_t reales = offset < n.validos ? std::min(tamano, n.validos - offset) : 0;
	if (reales < tamano) std::memset(out + reales, 0, tamano - reales);
	if (reales == 0) return tamano;
	uint64_t hecho = 0;
	auto     it    = std::upper_bound(n.tramos.begin(), n.tramos.end(), offset,
	                                  [](uint64_t o, const Tramo& t) { return o < t.en_archivo; });
	if (it == n.tramos.begin()) return 0;
	--it;
	while (hecho < reales && it != n.tramos.end()) {
		const uint64_t pos    = offset + hecho;
		const uint64_t dentro = pos - it->en_archivo;
		if (dentro >= it->largo) {
			++it;
			continue;
		}
		const uint64_t pide = std::min(reales - hecho, it->largo - dentro);
		const uint64_t got  = m_p->LeerImagen(it->en_imagen + dentro, pide, out + hecho);
		hecho += got;
		if (got < pide) return hecho; // error de E/S: lo leido
		++it;
	}
	return hecho < reales ? hecho : tamano;
}

const Resumen& Imagen::Info() const { return m_p->info; }
const std::vector<std::string>& Imagen::Errores() const { return m_p->errores; }

} // namespace ExfatImagen
