#ifndef KYTY_LOCAL_EXFAT_IMAGEN_H_
#define KYTY_LOCAL_EXFAT_IMAGEN_H_

// (exfat) Lector propio de solo lectura de una imagen de sistema de archivos exFAT (.exfat / .img): el volcado ya
// descifrado de la consola, con la misma estructura que la carpeta del juego (eboot.bin, sce_sys/...). Sin descifrado:
// una imagen que no es exFAT valido se rechaza con la causa. Lee el sector de arranque (y su suma de control), la FAT,
// el bitmap de asignacion, las entradas de directorio (archivo 0x85 / stream 0xC0 / nombre UTF-16 0xC1, con su suma de
// control) y las cadenas de clusteres (FAT o contiguas con NoFatChain). Al abrir, todo el arbol queda en memoria con
// los tramos contiguos de cada archivo (la FAT y el bitmap se sueltan); un archivo con la cadena rota se descarta con
// su causa en Errores(). Las lecturas son por desplazamiento (pread / ReadFile con OVERLAPPED): seguras desde varios
// hilos a la vez; las pequenas pasan por una cache de bloques de 64 KiB (2 MiB en total).

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ExfatImagen {

struct Entrada {
	uint32_t id;      // indice del nodo (para Leer)
	uint64_t tamano;  // bytes del archivo (0 en un directorio)
	bool     archivo; // false: directorio
};

struct Hijo {
	std::string nombre; // UTF-8
	bool        archivo;
};

struct Resumen {
	uint64_t tamano_volumen   = 0; // bytes del volumen (sectores * tamano de sector)
	uint32_t bytes_cluster    = 0;
	uint32_t clusteres        = 0;
	uint32_t archivos         = 0;
	uint32_t directorios      = 0;
	uint32_t descartados      = 0; // archivos / directorios con la cadena rota o fuera del volumen
	uint32_t fuera_de_bitmap  = 0; // clusteres usados que el bitmap marca libres (aviso)
};

class Imagen {
public:
	// nullptr y *error con la causa cuando no es un exFAT valido (o no se puede abrir).
	static std::unique_ptr<Imagen> Abrir(const std::filesystem::path& ruta, std::string* error);
	~Imagen();

	// Ruta dentro de la imagen con '/' ("" o "/" = raiz); sin distinguir mayusculas en ASCII, como exFAT.
	[[nodiscard]] std::optional<Entrada> Buscar(std::string_view ruta) const;
	// Los hijos de un directorio; vacio si no existe o no es un directorio.
	[[nodiscard]] std::vector<Hijo> Listar(std::string_view ruta) const;
	// Lee [offset, offset + tamano) del archivo `id`: los bytes leidos (menos al final del archivo o en un error de E/S).
	uint64_t Leer(uint32_t id, uint64_t offset, uint64_t tamano, void* datos) const;

	[[nodiscard]] const Resumen&                  Info() const;
	[[nodiscard]] const std::vector<std::string>& Errores() const; // causas de lo descartado (las primeras 64)

	Imagen(const Imagen&)            = delete;
	Imagen& operator=(const Imagen&) = delete;

private:
	struct Privado;
	explicit Imagen(std::unique_ptr<Privado> p);
	std::unique_ptr<Privado> m_p;
};

} // namespace ExfatImagen

#endif /* KYTY_LOCAL_EXFAT_IMAGEN_H_ */
