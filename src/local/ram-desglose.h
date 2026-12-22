// (ram-desglose, 12-21) Linea [ram-desglose] cada 30 s: en que se va la RAM del proceso, por categorias.
//
// Por que: la linea [ram] da tres cifras (en RAM, comprometido, memoria del juego comprometida) que no dicen que es que.
// "Comprometido" lleva dentro TODA la memoria de video (Windows la carga al proceso: logs 20261221-014852-678, flips
// 1650->1710: privado +2714 MiB a la vez que la VRAM +2737 MiB), y "memoria del juego comprometida" cuenta paginas que
// el juego mapeo y nunca toco (render targets: solo los escribe la GPU). Sin el reparto no se puede decidir que quitar.
//
// Que mide (Windows; solo lee, no cambia nada):
//  - juego: los rangos virtuales del juego (kernel/memory: SliceGuestRanges, por trozos de 512 rangos para no retener su
//    cerrojo) por tipo (directa, flexible, pilas, codigo...) y por nombre, cuanto esta mapeado ahora y cuanto esta en RAM
//    de verdad (QueryWorkingSetEx de una pagina cada 64 KiB, la del juego y la misma en la vista del emulador), cuanto de
//    ello tiene acceso de GPU (texturas, mallas, render targets: lo que ademas esta en la grafica), y cuanto de la
//    seccion sigue comprometido y en RAM sin que ninguna vista del juego lo mapee (lo que el juego solto).
//  - proceso: en RAM privado / compartido (PROCESS_MEMORY_COUNTERS_EX2), regiones privadas comprometidas fuera del juego
//    (montones del emulador y del driver, anillos...) con las mayores, imagenes (exe/dll), otros archivos proyectados, y la
//    memoria de video cargada al comprometido = comprometido privado - regiones privadas.
// (mem-22) APAGADO por defecto: KYTY_RAM_DESGLOSE=1 lo enciende (con el, [ram-emulador]). Cada pasada, seguida, coincidia con un
// tiron (logs 20261221-192649-536 y 20261222-001148-755): sus llamadas tienen cogidos los cerrojos de la memoria del proceso
// que VirtualProtect necesita (el porque, en local/ram-vistas.h, que mide sin pasada lo unico que hacia falta siempre).
// Coste encendido: un hilo propio; lotes de 32 paginas o regiones como mucho (la mitad si uno pasa de 100 us) y 1 ms de
// siesta entre lotes; sin mirar el lastre de la simulacion, la vista del emulador ni la memoria proyectada del juego con
// VirtualQuery (recorre la region entera). Una pasada dura ~10-20 s; la linea dice la llamada mas lenta.
// KYTY_RAM_DESGLOSE_S=<n> cada n segundos (30 por defecto, minimo 10).
#ifndef EMULATOR_SRC_LOCAL_RAM_DESGLOSE_H_
#define EMULATOR_SRC_LOCAL_RAM_DESGLOSE_H_

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace RamDesglose {

constexpr uint64_t Paso = uint64_t {64} << 10u; // una muestra cada 64 KiB (la pagina del asignador del motor)

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_DESGLOSE");
		return v != nullptr && v[0] == '1'; // (mem-22: apagado sin poner)
	}();
	return on;
}
inline uint32_t Segundos() {
	static const uint32_t s = [] {
		const char* v = std::getenv("KYTY_RAM_DESGLOSE_S");
		const unsigned long n = v != nullptr && *v != '\0' ? std::strtoul(v, nullptr, 10) : 30;
		return static_cast<uint32_t>(std::clamp<unsigned long>(n, 10, 3600));
	}();
	return s;
}

// Las muestras de un rango [inicio, inicio + tam): una cada `Paso` desde su inicio; cada una representa los bytes hasta
// la siguiente (o hasta el final del rango), de modo que los pesos suman exactamente el tamano.
template <class F>
inline void Muestras(uint64_t inicio, uint64_t tam, F&& f) {
	for (uint64_t at = 0; at < tam; at += Paso) f(inicio + at, std::min(Paso, tam - at));
}

// Clases de rango del juego (VirtualRangeType de kernel/memory.cpp: 2 directa, 3 flexible, 4 pool, 5 pila, 6 codigo, 7
// runtime; las reservas, 0 y 1, no cuentan).
enum Clase : uint8_t { Directa = 0, Flexible, Pool, Pila, Codigo, Runtime, Clases };
inline int ClaseDe(int tipo) {
	switch (tipo) {
		case 2: return Directa;
		case 3: return Flexible;
		case 4: return Pool;
		case 5: return Pila;
		case 6: return Codigo;
		case 7: return Runtime;
		default: return -1;
	}
}
inline const char* NombreClase(int c) {
	static const char* n[Clases] = {"directa", "flexible", "pool", "pilas", "codigo", "runtime"};
	return c >= 0 && c < Clases ? n[c] : "?";
}

// Los bits de proteccion de la GPU de un mapeo (PROT_GPU_READ 0x10, PROT_GPU_WRITE 0x20).
inline bool AccesoGpu(int proteccion) {
	return (proteccion & 0x30) != 0;
}

struct PorNombre {
	char     nombre[32] {};
	uint64_t mapeado = 0, en_ram = 0;
};

struct Juego {
	std::array<uint64_t, Clases> mapeado {}, en_ram {};
	uint64_t                     gpu_mapeado = 0, gpu_en_ram = 0;
	uint64_t                     solo_emulador = 0; // en RAM solo por la vista del emulador (el juego no la tiene tocada)
	uint64_t                     dos_vistas    = 0; // en RAM por las dos vistas: cuenta doble en el working set
	uint64_t                     rangos = 0, muestras = 0;
	std::vector<PorNombre>       nombres;

	// Una muestra de `peso` bytes de un rango: `juego` / `emulador` dicen si su pagina esta en el working set por la vista
	// del juego / por la del emulador.
	void Suma(int clase, bool gpu, uint32_t nombre, uint64_t peso, bool juego, bool emulador) {
		const bool en = juego || emulador;
		mapeado[static_cast<size_t>(clase)] += peso;
		if (gpu) gpu_mapeado += peso;
		if (nombre < nombres.size()) nombres[nombre].mapeado += peso;
		muestras++;
		if (!en) return;
		en_ram[static_cast<size_t>(clase)] += peso;
		if (gpu) gpu_en_ram += peso;
		if (nombre < nombres.size()) nombres[nombre].en_ram += peso;
		if (emulador && !juego) solo_emulador += peso;
		if (emulador && juego) dos_vistas += peso;
	}
	uint32_t Nombre(const char* nombre) {
		char key[32] {};
		std::strncpy(key, nombre != nullptr && nombre[0] != '\0' ? nombre : "(sin nombre)", sizeof(key) - 1);
		for (uint32_t i = 0; i < nombres.size(); i++)
			if (std::strncmp(nombres[i].nombre, key, sizeof(key)) == 0) return i;
		if (nombres.size() >= 4096) return UINT32_MAX; // (el juego pone pocos nombres; tope por si acaso)
		PorNombre n {};
		std::memcpy(n.nombre, key, sizeof(key));
		nombres.push_back(n);
		return static_cast<uint32_t>(nombres.size() - 1);
	}
	[[nodiscard]] uint64_t Mapeado() const {
		uint64_t t = 0;
		for (auto v: mapeado) t += v;
		return t;
	}
	[[nodiscard]] uint64_t EnRam() const {
		uint64_t t = 0;
		for (auto v: en_ram) t += v;
		return t;
	}
};

} // namespace RamDesglose

#if defined(_WIN32)
#include "kernel/memory.h"
#include "local/local-platform.h"
#include "local/native-memory.h"
#include "local/ram-duenos.h" // (ram-duenos)
#include "local/ram-emulador.h" // (ram-emulador: la linea [ram-emulador])
#include "local/ram-vistas.h" // (mem-22: LoteSiguiente, AhoraUs)

#include <chrono>
#include <cstdio>
#include <thread>

#include <windows.h>
#include <psapi.h>

namespace RamDesglose {

// PROCESS_MEMORY_COUNTERS_EX2 (Windows 10 22H2 / 11): los SDK viejos no lo traen.
struct Contadores2 {
	DWORD   cb;
	DWORD   PageFaultCount;
	SIZE_T  PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage, QuotaPeakNonPagedPoolUsage,
	    QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage, PrivateUsage, PrivateWorkingSetSize;
	ULONG64 SharedCommitUsage;
};

// (mem-22) La llamada mas lenta de cada clase en la pasada (us), espera incluida.
struct Lentas {
	uint64_t ws = 0, vq = 0;
};
inline Lentas& MasLentas() {
	static Lentas l;
	return l;
}
inline void Siesta() {
	std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

// Lotes de QueryWorkingSetEx: 32 paginas por llamada como mucho (mem-22: antes 256 y un yield) y una siesta entre lotes.
class Lote {
public:
	// `dir`: una direccion cualquiera de la pagina; devuelve su indice en el lote.
	size_t Pide(uint64_t dir) {
		PSAPI_WORKING_SET_EX_INFORMATION e {};
		e.VirtualAddress = reinterpret_cast<PVOID>(dir);
		m_e.push_back(e);
		return m_e.size() - 1;
	}
	[[nodiscard]] bool Lleno() const { return m_e.size() >= Tope(); }
	[[nodiscard]] bool Vacio() const { return m_e.empty(); }
	void               Consulta() {
		if (m_e.empty()) return;
		// (Un lote algo mayor que el tope - una muestra son dos paginas -, en trozos: ninguna llamada pasa del tope.)
		for (size_t i = 0; i < m_e.size();) {
			const size_t   n     = std::min(Tope(), m_e.size() - i);
			const uint64_t antes = RamVistas::AhoraUs();
			if (K32QueryWorkingSetEx(GetCurrentProcess(), m_e.data() + i, static_cast<DWORD>(n * sizeof(m_e[0]))) == 0)
				for (size_t k = 0; k < n; k++) m_e[i + k].VirtualAttributes.Flags = 0;
			const uint64_t us = RamVistas::AhoraUs() - antes;
			MasLentas().ws    = std::max(MasLentas().ws, us);
			Tope()            = RamVistas::LoteSiguiente(Tope(), us, 32);
			i += n;
			if (i < m_e.size()) Siesta();
		}
		m_consultas++;
	}
	[[nodiscard]] bool EnRam(size_t i) const { return m_e[i].VirtualAttributes.Valid != 0; }
	void               Limpia() {
		if (!m_e.empty()) Siesta();
		m_e.clear();
	}
	[[nodiscard]] uint64_t Consultas() const { return m_consultas; }

private:
	static size_t& Tope() {
		static size_t n = 32; // (solo el hilo de la pasada)
		return n;
	}
	std::vector<PSAPI_WORKING_SET_EX_INFORMATION> m_e;
	uint64_t                                      m_consultas = 0;
};

inline double Mib(uint64_t b) {
	return static_cast<double>(b) / (1024.0 * 1024.0);
}

// Una pasada entera, repartida (mem-22). El hilo propio de Arranca.
inline void Pasada() {
	using Libs::LibKernel::Memory::GuestRangeInfo;
	const auto t0 = std::chrono::steady_clock::now();
	MasLentas()   = {};

	// 1) Los rangos del juego, por trozos (su cerrojo solo durante 512 rangos cada vez).
	static std::vector<GuestRangeInfo> rangos;
	rangos.clear();
	for (uint64_t desde = 1;;) {
		desde = Libs::LibKernel::Memory::SliceGuestRanges(desde, 64, &rangos);
		if (desde == 0) break;
		rangos.reserve(std::max(rangos.capacity(), rangos.size() + 64)); // (sin pedir memoria con su cerrojo)
		Siesta();
	}

	uint64_t base = 0, tam_vista = 0;
	const bool hay_vista = Libs::LibKernel::Memory::BackingView(&base, &tam_vista);
	static std::vector<uint64_t> mapeado_bits; // un bit por granulo de 64 KiB de la seccion: alguna vista del juego lo mapea
	mapeado_bits.assign(hay_vista ? static_cast<size_t>((tam_vista / Paso + 63) / 64) : 0, 0);

	// 2) Muestreo de cada rango comprometido: la pagina del juego y la misma en la vista del emulador.
	Juego juego;
	struct Pend {
		uint32_t nombre;
		uint32_t peso;
		int8_t   clase;
		bool     gpu, con_vista;
		uint64_t dir;
	};
	// (ram-duenos) De quien es cada muestra en RAM segun las caches del emulador (lo que ademas esta en la VRAM), y lo
	// demas partido por zona: la de video del motor sin recurso del emulador ahora, y el resto (montones de CPU del juego).
	static std::vector<RamDuenos::Celda> celdas;
	uint64_t                             fotos_img = 0, fotos_buf = 0;
	const bool                           hay_duenos = RamDuenos::Celdas(celdas, &fotos_img, &fotos_buf);
	std::array<uint64_t, RamDuenos::Duenos> dueno_ram {}, dueno_map {};
	uint64_t zona_ram = 0, zona_map = 0, resto_ram = 0, resto_map = 0;
	static std::vector<Pend> pend;
	pend.clear();
	Lote lote;
	const auto vuelca = [&] {
		lote.Consulta();
		size_t i = 0;
		for (const auto& p: pend) {
			const bool j = lote.EnRam(i++);
			const bool e = p.con_vista ? lote.EnRam(i++) : false;
			juego.Suma(p.clase, p.gpu, p.nombre, p.peso, j, e);
			if (!hay_duenos || (p.clase != Directa && p.clase != Flexible && p.clase != Pool)) continue;
			const int d = RamDuenos::DuenoDe(celdas, p.dir);
			uint64_t& mapeado = d >= 0 ? dueno_map[static_cast<size_t>(d)] : RamDuenos::EnZonaVideo(p.dir) ? zona_map : resto_map;
			uint64_t& en_ram  = d >= 0 ? dueno_ram[static_cast<size_t>(d)] : RamDuenos::EnZonaVideo(p.dir) ? zona_ram : resto_ram;
			mapeado += p.peso;
			if (j || e) en_ram += p.peso;
		}
		pend.clear();
		lote.Limpia();
	};
	for (const auto& r: rangos) {
		const int clase = ClaseDe(r.type);
		if (!r.committed || clase < 0 || r.size == 0) continue;
		juego.rangos++;
		const uint32_t nombre = juego.Nombre(r.name);
		const bool     gpu    = AccesoGpu(r.protection);
		// La misma pagina en la vista del emulador. Memoria directa: la seccion en el desplazamiento del rango (un rango
		// directo es un solo mapeo, nunca se funde con otro, y su `offset` es el de la memoria directa, que es el de la
		// seccion: kernel/memory.cpp MapBacking(vaddr, len, direct_offset)); sin cerrojos ni llamadas. Flexible y pool:
		// una pregunta por rango (son pocos rangos) y, si abarca varios mapeos, solo la vista del juego.
		const uint8_t* entero = nullptr;
		if (hay_vista && clase == Directa && r.offset < tam_vista && r.size <= tam_vista - r.offset) {
			entero = reinterpret_cast<const uint8_t*>(base + r.offset);
		} else if (hay_vista && (clase == Flexible || clase == Pool)) {
			entero = Libs::LibKernel::Memory::TryGetBackingPointer(r.start, r.size);
			if (entero != nullptr && (reinterpret_cast<uint64_t>(entero) < base ||
			                          reinterpret_cast<uint64_t>(entero) - base > tam_vista - std::min(tam_vista, r.size)))
				entero = nullptr;
		}
		Muestras(r.start, r.size, [&](uint64_t dir, uint64_t peso) {
			const uint8_t* vista = entero != nullptr ? entero + (dir - r.start) : nullptr;
			(void)lote.Pide(dir);
			if (vista != nullptr) {
				(void)lote.Pide(reinterpret_cast<uint64_t>(vista));
				const uint64_t g = (reinterpret_cast<uint64_t>(vista) - base) / Paso;
				if (g / 64 < mapeado_bits.size()) mapeado_bits[g / 64] |= uint64_t {1} << (g % 64);
			}
			pend.push_back({nombre, static_cast<uint32_t>(peso), static_cast<int8_t>(clase), gpu, vista != nullptr, dir});
			if (lote.Lleno()) vuelca();
		});
	}
	vuelca();

	// 3) Lo que la seccion tiene comprometido y ninguna vista del juego mapea ahora (lo que el juego solto): cuanto y
	// cuanto sigue en RAM por la vista del emulador.
	uint64_t suelto = 0, suelto_ram = 0;
	if (hay_vista) {
		auto*                      store = NativeMemory::Store().load(std::memory_order_acquire);
		const uint64_t             granulos = tam_vista / Paso;
		size_t                     en_lote  = 0;
		const auto                 cuenta   = [&] {
            lote.Consulta();
            for (size_t i = 0; i < en_lote; i++)
                if (lote.EnRam(i)) suelto_ram += Paso;
            en_lote = 0;
            lote.Limpia();
		};
		for (uint64_t g = 0; g < granulos; g++) {
			if ((mapeado_bits[g / 64] >> (g % 64)) & 1u) continue;
			if (store != nullptr && !store->IsSet(g)) continue; // (nunca comprometido)
			suelto += Paso;
			(void)lote.Pide(base + g * Paso);
			en_lote++;
			if (lote.Lleno()) cuenta();
		}
		cuenta();
	}

	// 4) Las regiones del proceso (VirtualQuery): privadas fuera del juego, imagenes, otros proyectados.
	struct Grande {
		uint64_t base = 0, bytes = 0;
		bool     proyectado = false;
	};
	uint64_t privado_reg = 0, privado_juego = 0, privado_emu = 0, lastre = 0, imagenes = 0, proy_otros = 0;
	uint64_t emu_grandes = 0, emu_medianas = 0, emu_pequenas = 0, regiones_emu = 0, regiones = 0, pilas = 0;
	// (ram-duenos) Lo privado del emulador/driver que esta EN RAM de verdad (el working set privado, ~5 GB en el log
	// 20261221-193814-207, no decia donde): una muestra cada 256 KiB de cada region privada comprometida fuera del juego,
	// sumada por asignacion (AllocationBase) y repartida por tamano de la asignacion; las 6 con mas RAM, con su tamano.
	struct Asig {
		uint64_t base = 0, bytes = 0, en_ram = 0;
		uint32_t prot = 0; // (mem-22) la de su primera region si empieza en `base`; 0: no se puede leer su cabecera
	};
	static std::vector<Asig> asigs;
	asigs.clear();
	static std::vector<std::pair<uint32_t, uint32_t>> pend_asig; // la asignacion y el peso de cada pagina pedida
	pend_asig.clear();
	Lote       lote_priv;
	uint64_t   muestras_priv = 0;
	const auto vuelca_priv   = [&] {
        lote_priv.Consulta();
        for (size_t i = 0; i < pend_asig.size(); i++)
            if (lote_priv.EnRam(i)) asigs[pend_asig[i].first].en_ram += pend_asig[i].second;
        pend_asig.clear();
        lote_priv.Limpia();
	};
	std::array<Grande, 8> top {};
	const auto            apunta = [&](uint64_t alloc, uint64_t bytes, bool proyectado) {
        for (auto& t: top)
            if (t.base == alloc && t.proyectado == proyectado) {
                t.bytes += bytes;
                return;
            }
        auto* menor = &top[0];
        for (auto& t: top)
            if (t.bytes < menor->bytes) menor = &t;
        if (bytes > menor->bytes) *menor = {alloc, bytes, proyectado};
	};
	const auto del_juego = [&](uint64_t dir) {
		auto it = std::upper_bound(rangos.begin(), rangos.end(), dir,
		                           [](uint64_t d, const GuestRangeInfo& r) { return d < r.start; });
		if (it == rangos.begin()) return false;
		--it;
		return dir - it->start < it->size;
	};
	{
		// (Una asignacion = las regiones seguidas con la misma AllocationBase: se suma su comprometido.)
		uint64_t alloc = 0, alloc_bytes = 0;
		bool     alloc_emu = false;
		const auto cierra = [&] {
			if (alloc_bytes == 0 || !alloc_emu) return;
			regiones_emu++;
			if (alloc_bytes >= (uint64_t {64} << 20u)) {
				emu_grandes += alloc_bytes;
			} else if (alloc_bytes >= (uint64_t {1} << 20u)) {
				emu_medianas += alloc_bytes;
			} else {
				emu_pequenas += alloc_bytes;
			}
			apunta(alloc, alloc_bytes, false);
		};
		MEMORY_BASIC_INFORMATION info {};
		uint32_t                 n = 0, tope = 32;
		// (mem-22) De `at` se salta lo que ya se sabe que es: la vista del emulador, un bloque del lastre y la memoria directa del
		// juego (nada de ello es privado del emulador). VirtualQuery recorreria todas sus paginas con los cerrojos cogidos.
		const auto salta = [&](uint64_t dir) -> uint64_t {
			if (hay_vista && dir >= base && dir < base + tam_vista) return base + tam_vista;
			if (LocalPlatform::IsRamBallast(dir)) {
				lastre += LocalPlatform::RamBallastBlockBytes(dir);
				privado_reg += LocalPlatform::RamBallastBlockBytes(dir);
				return dir + LocalPlatform::RamBallastBlockSize();
			}
			auto it = std::upper_bound(rangos.begin(), rangos.end(), dir, [](uint64_t d, const GuestRangeInfo& r) { return d < r.start; });
			if (it == rangos.begin()) return dir;
			--it;
			return ClaseDe(it->type) == Directa && dir - it->start < it->size ? it->start + it->size : dir;
		};
		for (uint64_t at = 0x10000;;) {
			for (uint64_t sigue = salta(at); sigue != at; sigue = salta(at)) at = sigue;
			const uint64_t antes_vq = RamVistas::AhoraUs();
			const bool     hay      = VirtualQuery(reinterpret_cast<void*>(at), &info, sizeof(info)) == sizeof(info);
			const uint64_t us_vq    = RamVistas::AhoraUs() - antes_vq;
			MasLentas().vq          = std::max(MasLentas().vq, us_vq);
			if (!hay) break;
			const uint64_t inicio = reinterpret_cast<uint64_t>(info.BaseAddress);
			const uint64_t fin    = inicio + info.RegionSize;
			regiones++;
			if (info.State == MEM_COMMIT) {
				const uint64_t ab = reinterpret_cast<uint64_t>(info.AllocationBase);
				if (info.Type == MEM_PRIVATE) {
					privado_reg += info.RegionSize;
					if ((info.Protect & PAGE_GUARD) != 0) pilas++;
					if (LocalPlatform::IsRamBallast(ab)) {
						lastre += info.RegionSize;
					} else if (del_juego(inicio)) {
						privado_juego += info.RegionSize;
					} else {
						privado_emu += info.RegionSize;
						if (ab != alloc) {
							cierra();
							alloc       = ab;
							alloc_bytes = 0;
						}
						alloc_emu = true;
						alloc_bytes += info.RegionSize;
						if (asigs.empty() || asigs.back().base != ab) asigs.push_back({ab, 0, 0, inicio == ab ? static_cast<uint32_t>(info.Protect) : 0u});
						asigs.back().bytes += info.RegionSize;
						// (Las paginas de guarda y las sin acceso no estan en RAM: no se preguntan.)
						if ((info.Protect & (PAGE_GUARD | PAGE_NOACCESS)) == 0) {
							const auto indice = static_cast<uint32_t>(asigs.size() - 1);
							// (Una muestra cada 256 KiB: ~45.000 consultas por 11 GB, menos que las del juego.)
							constexpr uint64_t PasoPriv = uint64_t {256} << 10u;
							for (uint64_t dir = inicio; dir < fin; dir += PasoPriv) {
								(void)lote_priv.Pide(dir);
								pend_asig.emplace_back(indice, static_cast<uint32_t>(std::min(PasoPriv, fin - dir)));
								muestras_priv++;
								if (lote_priv.Lleno()) vuelca_priv();
							}
						}
					}
				} else if (info.Type == MEM_IMAGE) {
					imagenes += info.RegionSize;
				} else if (info.Type == MEM_MAPPED) {
					const bool vista_emu = hay_vista && inicio >= base && inicio < base + tam_vista;
					if (!vista_emu && !del_juego(inicio)) {
						proy_otros += info.RegionSize;
						apunta(ab, info.RegionSize, true);
					}
				}
			}
			if (fin <= at) break;
			at = fin;
			// (Una siesta cada 32 regiones, o ya si una tardo.)
			if (++n >= tope || us_vq > RamVistas::LoteLentoUs) {
				n = 0;
				Siesta();
			}
		}
		cierra();
		vuelca_priv();
	}

	// (ram-emulador) 4b) Los anillos visibles por la GPU que se apuntaron (StreamBuffer): cuanto de cada uno esta en RAM
	// (una muestra cada 64 KiB) y en que asignacion vive, y las asignaciones privadas del emulador/driver por clase.
	struct AnilloMedido {
		char     nombre[24] {};
		uint64_t bytes = 0, en_ram = 0, vueltas = 0, antes = 0, mayor = 0, alloc = 0;
		bool     privado = false, video = false;
	};
	static std::vector<AnilloMedido>                     anillos;
	static std::array<uint64_t, RamEmulador::MaxAnillos> vueltas_antes {};
	anillos.clear();
	std::array<uint64_t, RamEmulador::Clases> cl_ram {}, cl_com {};
	std::array<uint32_t, RamEmulador::Clases> cl_n {};
	std::array<uint64_t, RamEmulador::Tipos>   ti_ram {}; // (mem-22) las de 1 a 64 MiB por tipo
	const bool                                 emu_on = RamEmulador::Encendido();
	if (emu_on) {
		auto&          tabla = RamEmulador::TablaAnillos();
		const uint32_t n     = std::min<uint32_t>(tabla.n.load(std::memory_order_relaxed), RamEmulador::MaxAnillos);
		Lote           la;
		for (uint32_t i = 0; i < n; i++) {
			auto&          a     = tabla.a[i];
			const uint64_t bytes = a.bytes.load(std::memory_order_acquire);
			const uint64_t dir   = a.base.load(std::memory_order_relaxed);
			if (bytes == 0 || dir == 0) continue;
			MEMORY_BASIC_INFORMATION mi {};
			if (VirtualQuery(reinterpret_cast<void*>(dir), &mi, sizeof(mi)) != sizeof(mi) || mi.State != MEM_COMMIT) continue;
			AnilloMedido m;
			std::memcpy(m.nombre, a.nombre, sizeof(m.nombre));
			m.nombre[sizeof(m.nombre) - 1] = '\0';
			m.bytes        = bytes;
			m.alloc        = reinterpret_cast<uint64_t>(mi.AllocationBase);
			m.privado      = mi.Type == MEM_PRIVATE;
			m.video        = a.video;
			m.vueltas      = a.vueltas.load(std::memory_order_relaxed);
			m.antes        = vueltas_antes[i];
			vueltas_antes[i] = m.vueltas;
			m.mayor        = a.mayor.load(std::memory_order_relaxed);
			for (uint64_t at = 0; at < bytes;) {
				size_t pedidas = 0;
				for (; at < bytes && !la.Lleno(); at += Paso, pedidas++) (void)la.Pide(dir + at);
				la.Consulta();
				// (Cada muestra vale hasta la siguiente; la ultima, lo que quede.)
				const uint64_t primera = at - pedidas * Paso;
				for (size_t k = 0; k < pedidas; k++)
					if (la.EnRam(k)) m.en_ram += std::min(Paso, bytes - (primera + k * Paso));
				la.Limpia();
			}
			anillos.push_back(m);
		}
		for (const auto& a: asigs) {
			const auto anillo    = std::find_if(anillos.begin(), anillos.end(),
			                                    [&](const AnilloMedido& m) { return m.privado && m.alloc == a.base; });
			const bool es_anillo = anillo != anillos.end();
			const auto c         = static_cast<size_t>(RamEmulador::ClaseDe(a.bytes, es_anillo, es_anillo && anillo->video));
			// (mem-22) La cabecera, con ReadProcessMemory: si otro hilo la suelta mientras, falla y ya esta.
			if (c == RamEmulador::ClMedianas) {
				uint32_t firma = 0;
				SIZE_T   leido = 0;
				if (a.prot != 0 && (a.prot & (PAGE_GUARD | PAGE_NOACCESS)) == 0 &&
				    (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a.base + 0x10), &firma, sizeof(firma), &leido) == 0 ||
				     leido != sizeof(firma)))
					firma = 0;
				ti_ram[static_cast<size_t>(RamEmulador::TipoDe(a.prot, firma))] += std::min(a.en_ram, a.bytes);
			}
			cl_ram[c] += std::min(a.en_ram, a.bytes);
			cl_com[c] += a.bytes;
			cl_n[c]++;
		}
	}

	// 5) Los contadores del proceso.
	Contadores2 c {};
	c.cb = sizeof(c);
	bool c2 = GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof(c)) != 0;
	if (!c2) {
		PROCESS_MEMORY_COUNTERS_EX c1 {};
		c1.cb = sizeof(c1);
		if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c1), sizeof(c1)) == 0) return;
		c.WorkingSetSize = c1.WorkingSetSize;
		c.PrivateUsage   = c1.PrivateUsage;
	}
	const uint64_t lastre_ram = LocalPlatform::RamBallastBytes();
	const uint64_t ws         = c.WorkingSetSize - std::min<uint64_t>(c.WorkingSetSize, lastre_ram);
	const uint64_t ws_priv    = c2 ? c.PrivateWorkingSetSize - std::min<uint64_t>(c.PrivateWorkingSetSize, lastre_ram) : 0;
	const uint64_t comprom    = c.PrivateUsage;
	// (La memoria de video del proceso se carga a su comprometido y no sale en ninguna region: es la diferencia. El lastre
	// de la grafica simulada, KYTY_SIMULATE_VRAM_MB, va ahi tambien: fuera.)
	const uint64_t video_todo = comprom - std::min<uint64_t>(comprom, privado_reg);
	const uint64_t lastre_v   = LocalPlatform::SimulationBallast();
	const uint64_t video      = video_todo - std::min(video_todo, lastre_v);
	const double   ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

	std::printf("[ram-desglose] proceso: en RAM %.0f MiB = privado %.0f + compartido %.0f (seccion del juego, exe/dll, archivos)%s | "
	            "comprometido privado %.0f MiB = regiones privadas %.0f (juego %.0f + emulador/driver %.0f%s) + memoria de video "
	            "cargada al proceso ~%.0f (no es RAM) | seccion del juego comprometida %.0f MiB\n",
	            Mib(ws), Mib(ws_priv), Mib(ws - std::min(ws, ws_priv)), c2 ? "" : " (sin PEX2: privado desconocido)",
	            Mib(comprom - std::min<uint64_t>(comprom, lastre + lastre_v)), Mib(privado_reg - std::min(privado_reg, lastre)),
	            Mib(privado_juego), Mib(privado_emu), lastre != 0 ? "; lastre de la simulacion aparte" : "", Mib(video),
	            Mib(NativeMemory::CommittedBytes()));

	std::string clases;
	for (int k = 0; k < Clases; k++) {
		if (juego.mapeado[static_cast<size_t>(k)] == 0) continue;
		char b[96];
		std::snprintf(b, sizeof(b), "%s%s %.0f/%.0f", clases.empty() ? "" : ", ", NombreClase(k),
		              Mib(juego.en_ram[static_cast<size_t>(k)]), Mib(juego.mapeado[static_cast<size_t>(k)]));
		clases += b;
	}
	std::sort(juego.nombres.begin(), juego.nombres.end(), [](const PorNombre& a, const PorNombre& b) { return a.mapeado > b.mapeado; });
	std::string nombres;
	for (size_t k = 0; k < juego.nombres.size() && k < 8; k++) {
		char b[128];
		std::snprintf(b, sizeof(b), "%s%.31s %.0f/%.0f", k == 0 ? "" : ", ", juego.nombres[k].nombre, Mib(juego.nombres[k].en_ram),
		              Mib(juego.nombres[k].mapeado));
		nombres += b;
	}
	std::printf("[ram-desglose] juego (en RAM/mapeado, MiB; una muestra cada 64 KiB): total %.0f/%.0f en %llu rangos [%s] | con "
	            "acceso de GPU (texturas, mallas, render targets: lo que ademas vive en la grafica) %.0f/%.0f | en RAM solo por la "
	            "vista del emulador %.0f, por las dos vistas %.0f (cuentan doble en 'en RAM' del proceso, no en la RAM fisica) | "
	            "soltado por el juego y aun comprometido en la seccion %.0f, de ello en RAM %.0f | por nombre: %s\n",
	            Mib(juego.EnRam()), Mib(juego.Mapeado()), static_cast<unsigned long long>(juego.rangos), clases.c_str(),
	            Mib(juego.gpu_en_ram), Mib(juego.gpu_mapeado), Mib(juego.solo_emulador), Mib(juego.dos_vistas), Mib(suelto),
	            Mib(suelto_ram), nombres.c_str());

	std::sort(top.begin(), top.end(), [](const Grande& a, const Grande& b) { return a.bytes > b.bytes; });
	std::string mayores;
	for (const auto& t: top) {
		if (t.bytes < (uint64_t {32} << 20u)) continue;
		char b[96];
		std::snprintf(b, sizeof(b), "%s0x%llx %s %.0f", mayores.empty() ? "" : ", ", static_cast<unsigned long long>(t.base),
		              t.proyectado ? "proyectado" : "privado", Mib(t.bytes));
		mayores += b;
	}
	std::printf("[ram-desglose] emulador y driver (fuera del juego): privado comprometido %.0f MiB en %llu asignaciones (de 64 MiB "
	            "o mas %.0f, de 1 a 64 MiB %.0f, menores %.0f) | exe y dll %.0f MiB | otros archivos/secciones proyectados %.0f "
	            "MiB | mayores: %s | %llu regiones, %llu paginas de guarda (pilas) | medido en %.0f ms repartidos (%llu muestras, %llu "
	            "consultas; llamada mas lenta: QueryWorkingSetEx %llu us, VirtualQuery %llu us)\n",
	            Mib(privado_emu), static_cast<unsigned long long>(regiones_emu), Mib(emu_grandes), Mib(emu_medianas),
	            Mib(emu_pequenas), Mib(imagenes), Mib(proy_otros), mayores.empty() ? "(ninguna de 32 MiB o mas)" : mayores.c_str(),
	            static_cast<unsigned long long>(regiones), static_cast<unsigned long long>(pilas), ms,
	            static_cast<unsigned long long>(juego.muestras), static_cast<unsigned long long>(lote.Consultas()),
	            static_cast<unsigned long long>(MasLentas().ws), static_cast<unsigned long long>(MasLentas().vq));

	// (ram-duenos) Por dueno. Dos copias (RAM y VRAM) = lo que una cache del emulador tiene subido ahora.
	if (hay_duenos) {
		std::string por;
		uint64_t    doble_ram = 0, doble_map = 0;
		for (int d = 0; d < RamDuenos::Duenos; d++) {
			doble_ram += dueno_ram[static_cast<size_t>(d)];
			doble_map += dueno_map[static_cast<size_t>(d)];
			char b[96];
			std::snprintf(b, sizeof(b), "%s%s %.0f/%.0f", d == 0 ? "" : ", ", RamDuenos::Nombre(d),
			              Mib(dueno_ram[static_cast<size_t>(d)]), Mib(dueno_map[static_cast<size_t>(d)]));
			por += b;
		}
		std::printf("[ram-desglose] juego por dueno (en RAM/mapeado, MiB; memoria directa, flexible y pool): con recurso en "
		            "la grafica ahora (dos copias: RAM y VRAM) %.0f/%.0f [%s] | zona de video del motor (0x10_0000_0000..) sin "
		            "recurso del emulador ahora (texturas del streaming que nadie dibuja, partes aun sin imagen) %.0f/%.0f | "
		            "resto (montones de CPU del juego, datos de carga) %.0f/%.0f | fotos de las caches: imagenes %llu, buferes "
		            "%llu%s\n",
		            Mib(doble_ram), Mib(doble_map), por.c_str(), Mib(zona_ram), Mib(zona_map), Mib(resto_ram), Mib(resto_map),
		            static_cast<unsigned long long>(fotos_img), static_cast<unsigned long long>(fotos_buf),
		            fotos_buf == 0 ? " (buferes aun sin foto: cuentan en zona/resto)" : "");
	} else {
		std::printf("[ram-desglose] juego por dueno: aun sin foto de la cache de texturas (sale con la linea [vram-cache]; "
		            "KYTY_VRAM_CACHE=0 la quita)\n");
	}
	{
		uint64_t ram_grandes = 0, ram_medianas = 0, ram_pequenas = 0;
		for (const auto& a: asigs)
			(a.bytes >= (uint64_t {64} << 20u) ? ram_grandes : a.bytes >= (uint64_t {1} << 20u) ? ram_medianas : ram_pequenas) +=
			    std::min(a.en_ram, a.bytes);
		std::sort(asigs.begin(), asigs.end(), [](const Asig& a, const Asig& b) { return a.en_ram > b.en_ram; });
		std::string tops;
		for (size_t k = 0; k < asigs.size() && k < 6; k++) {
			if (asigs[k].en_ram < (uint64_t {16} << 20u)) break;
			char b[96];
			std::snprintf(b, sizeof(b), "%s0x%llx %.0f de %.0f", tops.empty() ? "" : ", ",
			              static_cast<unsigned long long>(asigs[k].base), Mib(std::min(asigs[k].en_ram, asigs[k].bytes)),
			              Mib(asigs[k].bytes));
			tops += b;
		}
		std::printf("[ram-desglose] emulador y driver EN RAM (privado, una muestra cada 256 KiB; sin el lastre de RAM): %.0f MiB "
		            "= asignaciones de 64 MiB o mas %.0f + de 1 a 64 MiB %.0f + menores %.0f | con mas RAM (en RAM de comprometido): %s | %llu muestras\n",
		            Mib(ram_grandes + ram_medianas + ram_pequenas), Mib(ram_grandes), Mib(ram_medianas), Mib(ram_pequenas),
		            tops.empty() ? "(ninguna de 16 MiB o mas)" : tops.c_str(), static_cast<unsigned long long>(muestras_priv));
	}
	// (ram-emulador) El privado del emulador y del driver por dueno; los anillos uno a uno; las pipelines de la ruta; lo
	// que el emulador sabe que tiene cargado.
	if (emu_on) {
		uint64_t ram = 0, com = 0;
		for (size_t k = 0; k < RamEmulador::Clases; k++) {
			ram += cl_ram[k];
			com += cl_com[k];
		}
		std::string clases_emu;
		for (size_t k = 0; k < RamEmulador::Clases; k++) {
			char b[160];
			std::snprintf(b, sizeof(b), "%s%s %.0f/%.0f en %u", k == 0 ? "" : " + ", RamEmulador::NombreClase(static_cast<int>(k)),
			              Mib(cl_ram[k]), Mib(cl_com[k]), cl_n[k]);
			clases_emu += b;
		}
		std::string lista;
		uint64_t    an_ram = 0, an_bytes = 0;
		for (const auto& m: anillos) {
			if (!m.video) an_ram += m.en_ram;
			an_bytes += m.bytes;
			char b[160];
			std::snprintf(b, sizeof(b), "%s%s%s: %.0f en RAM, %llu vueltas (+%llu), mayor reserva %.1f", lista.empty() ? "" : "; ",
			              m.nombre, m.video ? " (EN VIDEO)" : m.privado ? "" : " (proyectado)", Mib(m.en_ram), static_cast<unsigned long long>(m.vueltas),
			              static_cast<unsigned long long>(m.vueltas - std::min(m.vueltas, m.antes)), Mib(m.mayor));
			lista += b;
		}
		std::string tipos;
		for (int t = 0; t < RamEmulador::Tipos; t++) {
			char b[96];
			std::snprintf(b, sizeof(b), "%s%s %.0f", t == 0 ? "" : ", ", RamEmulador::NombreTipo(t), Mib(ti_ram[static_cast<size_t>(t)]));
			tipos += b;
		}
		auto&          r      = RamEmulador::R();
		const int64_t  vivas  = std::max<int64_t>(r.vivas.load(std::memory_order_relaxed), 0);
		const uint32_t tope   = RamEmulador::RutaTope();
		std::string    conocidos;
		for (int d = 0; d < RamEmulador::Duenos; d++) {
			char b[96];
			std::snprintf(b, sizeof(b), "%s%s %.0f", d == 0 ? "" : ", ", RamEmulador::NombreDueno(d),
			              Mib(RamEmulador::Bytes()[static_cast<size_t>(d)].load(std::memory_order_relaxed)));
			conocidos += b;
		}
		std::printf("[ram-emulador] privado del emulador y del driver (en RAM/comprometido MiB, fuera del juego y del lastre): "
		            "%.0f/%.0f = %s (el comprometido de 1 a 64 MiB lleva la memoria de video del proceso, que no es RAM) | "
		            "anillos %zu, %.0f de %.0f MiB en RAM: %s | pipelines de la ruta: hechas %llu (%llu sin como rehacerse: fuera del tope), ligadas despues %llu, sin ligar "
		            "vivas %lld (~%.0f-%.0f MiB del driver a 0,22-0,30 cada una), fuera por el tope %llu (rehechas %llu), por otros "
		            "barridos %llu, lotes aplazados por el tope %llu; tope %u%s (KYTY_RUTA_TOPE, 0 = sin tope) | lo que el emulador "
		            "tiene cargado (MiB): %s | las de 1 a 64 MiB en RAM por tipo: %s | KYTY_RAM_EMULADOR=0 quita la linea\n",
		            Mib(ram), Mib(com), clases_emu.c_str(), anillos.size(), Mib(an_ram), Mib(an_bytes),
		            lista.empty() ? "(ninguno apuntado aun)" : lista.c_str(),
		            static_cast<unsigned long long>(r.hechas.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(r.sin_rehacer.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(r.ligadas.load(std::memory_order_relaxed)), static_cast<long long>(vivas),
		            static_cast<double>(vivas) * 0.22, static_cast<double>(vivas) * 0.30,
		            static_cast<unsigned long long>(r.fuera.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(r.rehechas.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(r.fuera_otros.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(r.aplazados.load(std::memory_order_relaxed)), tope,
		            r.apagado.load(std::memory_order_relaxed) != 0 ? ", APAGADO esta sesion (volvian demasiadas)" : "", conocidos.c_str(), tipos.c_str());
	}
	std::fflush(stdout);
}

// (mem-22) Con KYTY_RAM_DESGLOSE=1: su hilo, la primera pasada a los `Segundos()` y esa pausa entre pasadas.
inline void Arranca() {
	if (!Encendido()) return;
	std::thread([] {
		LocalPlatform::SetThreadName("Kyty.RamDesglose");
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(Segundos()));
			Pasada();
		}
	}).detach();
}

} // namespace RamDesglose
#endif // _WIN32

#endif // EMULATOR_SRC_LOCAL_RAM_DESGLOSE_H_
