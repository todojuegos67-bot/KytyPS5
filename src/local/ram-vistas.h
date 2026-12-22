// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) Cuanta RAM del juego cuenta Windows DOS veces (la misma pagina de la
// seccion en RAM por la vista del juego y por la del emulador), sin parar a nadie: lo que "RAM juego" del panel F8 y la RAM
// en uso del PC simulado descuentan (LocalPlatform::NoteRamContadaDoble).
//
// Por que: lo media [ram-desglose], una pasada seguida de ~0,8 s cada 30 s, y cada pasada coincidia con un tiron (logs
// 20261221-192649-536 y 20261222-001148-755): el hilo de render esperaba en VirtualProtect. Que cerrojo toma cada llamada:
//  - VirtualQuery (NtQueryVirtualMemory, MemoryBasicInformation): el del espacio de direcciones del proceso, compartido, y
//    recorre las paginas de la region mientras el estado y la proteccion sean los mismos para dar RegionSize: su tiempo crece
//    con la REGION (el lastre: 65536 paginas por bloque; la vista del emulador: 13,8 GiB). VirtualProtect/VirtualAlloc piden
//    ese cerrojo en exclusiva: esperan a que acabe.
//  - QueryWorkingSetEx: el del conjunto de trabajo, el tiempo de mirar las direcciones del lote (una entrada de pagina cada
//    una): crece con el LOTE. Un fallo de pagina o un cambio de proteccion de otro hilo esperan como mucho un lote.
//  (Es lo que se conoce de ntoskrnl, no un contrato de Microsoft: por eso cada llamada se mide y el lote se ajusta.)
// Aqui no hay ningun VirtualQuery. Un hilo propio toma `Muestras` direcciones repartidas por igual entre toda la memoria
// mapeada del juego (muestreo sistematico con principio al azar), en lotes de 32 direcciones (16 muestras, las dos vistas) y
// 20 ms de siesta entre lotes: ~11 s por vuelta. Si un lote tarda mas de 100 us (espera incluida), el siguiente es la
// mitad. Los rangos del juego se copian de 64 en 64 con siestas (su cerrojo, unos microsegundos).
// Error: con T mapeado y una parte p doble, sd = T * raiz(p (1-p) / 8192): con 10,9 GiB y p = 10 %, 37 MiB
// (tests/RamVistasTests.cpp: el 100 % de las vueltas por debajo de 150). KYTY_RAM_VISTAS=0 lo apaga (entonces no se descuenta nada).
#ifndef EMULATOR_SRC_LOCAL_RAM_VISTAS_H_
#define EMULATOR_SRC_LOCAL_RAM_VISTAS_H_

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace RamVistas {

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_VISTAS");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

constexpr uint64_t Muestras = 8192;

struct Tramo {
	uint64_t inicio = 0, tam = 0;
	uint64_t vista  = 0; // la direccion de su primer byte en la vista del emulador (0: preguntar)
};

// Una vuelta: que direcciones mirar y la cuenta. Puro.
class Vuelta {
public:
	// `azar`: cualquier numero (el principio dentro del paso).
	void Empieza(std::vector<Tramo>&& tramos, uint64_t muestras, uint64_t azar) {
		m_tramos = std::move(tramos);
		m_total  = 0;
		for (const auto& t: m_tramos) m_total += t.tam;
		m_n     = m_total == 0 ? 0 : muestras;
		m_azar  = m_n == 0 ? 0 : azar % std::max<uint64_t>(1, m_total / m_n);
		m_i     = 0;
		m_tramo = 0;
		m_antes = 0;
		m_dobles = 0;
		m_presentes = 0;
	}
	// La muestra siguiente: su tramo y el desplazamiento dentro. False: no quedan.
	bool Siguiente(size_t* tramo, uint64_t* dentro) {
		if (m_i >= m_n) return false;
		// (i * total / n sin desbordar: total < 2^40, n <= 2^20.)
		const uint64_t punto = std::min(m_total - 1, m_i * m_total / m_n + m_azar);
		m_i++;
		while (punto >= m_antes + m_tramos[m_tramo].tam) m_antes += m_tramos[m_tramo++].tam;
		*tramo  = m_tramo;
		*dentro = punto - m_antes;
		return true;
	}
	void Nota(bool doble) { m_dobles += doble ? 1 : 0; }
	void NotaPresente(bool presente) { m_presentes += presente ? 1 : 0; } // (ram-23) en RAM por alguna de las dos vistas
	[[nodiscard]] uint64_t Dobles() const {
		return m_n == 0 ? 0 : static_cast<uint64_t>(static_cast<double>(m_total) * static_cast<double>(m_dobles) / static_cast<double>(m_n));
	}
	[[nodiscard]] uint64_t Presentes() const {
		return m_n == 0 ? 0 : static_cast<uint64_t>(static_cast<double>(m_total) * static_cast<double>(m_presentes) / static_cast<double>(m_n));
	}
	[[nodiscard]] uint64_t     Total() const { return m_total; }
	[[nodiscard]] const Tramo& De(size_t i) const { return m_tramos[i]; }

private:
	std::vector<Tramo> m_tramos;
	uint64_t           m_total = 0, m_n = 0, m_azar = 0, m_i = 0, m_antes = 0, m_dobles = 0, m_presentes = 0;
	size_t             m_tramo = 0;
};

// El tamano del lote segun lo que tardo el ultimo (us): la mitad si paso de 100, el doble (hasta el de partida) si bajo de 40.
constexpr uint64_t LoteLentoUs = 100, LoteRapidoUs = 40;
inline size_t LoteSiguiente(size_t lote, uint64_t us, size_t maximo) {
	if (us > LoteLentoUs) return std::max<size_t>(1, lote / 2);
	if (us < LoteRapidoUs) return std::min(maximo, lote * 2);
	return lote;
}

// (ram-23) Lo que la ultima vuelta vio: la memoria mapeada por el juego (bytes) y la que esta en RAM. Para [ram-minuto].
struct Ultima {
	std::atomic<uint64_t> mapeado {0}, en_ram {0}, doble {0};
};
inline Ultima& LaUltima() {
	static Ultima* const u = new Ultima();
	return *u;
}

} // namespace RamVistas

#if defined(_WIN32)
#include "kernel/memory.h"
#include "local/local-platform.h"

#include <chrono>
#include <cstdio>
#include <thread>

#include <windows.h>
#include <psapi.h>

namespace RamVistas {

inline uint64_t AhoraUs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

inline void Hilo() {
	using Libs::LibKernel::Memory::GuestRangeInfo;
	LocalPlatform::SetThreadName("Kyty.RamVistas");
	constexpr size_t             MaxPares = 16;
	std::vector<GuestRangeInfo>  rangos;
	Vuelta                       vuelta;
	size_t                       lote = MaxPares;
	uint64_t                     lento_us = 0, lentos = 0, lotes = 0, vueltas = 0, azar = __rdtsc();
	PSAPI_WORKING_SET_EX_INFORMATION paginas[MaxPares * 2];
	for (;; std::this_thread::sleep_for(std::chrono::seconds(1))) {
		uint64_t base = 0, tam_vista = 0;
		if (!Libs::LibKernel::Memory::BackingView(&base, &tam_vista)) continue;
		// (El hilo va a prioridad normal, no baja: casi siempre duerme, y uno de prioridad baja echado de la CPU con el cerrojo
		// de los rangos dentro, que el juego tambien pide, lo haria esperar. El vector, con sitio de antes.)
		rangos.clear();
		for (uint64_t desde = 1; desde != 0;) {
			rangos.reserve(std::max(rangos.capacity(), rangos.size() + 64));
			desde = Libs::LibKernel::Memory::SliceGuestRanges(desde, 64, &rangos);
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		std::vector<Tramo> tramos;
		tramos.reserve(rangos.size());
		for (const auto& r: rangos) {
			if (!r.committed || r.size == 0) continue;
			// Memoria directa: la seccion en el desplazamiento del rango. Flexible y pool: se pregunta al caer una muestra.
			if (r.type == 2 && r.offset < tam_vista && r.size <= tam_vista - r.offset) tramos.push_back({r.start, r.size, base + r.offset});
			else if (r.type == 3 || r.type == 4) tramos.push_back({r.start, r.size, 0});
		}
		azar = azar * 6364136223846793005ull + 1442695040888963407ull;
		vuelta.Empieza(std::move(tramos), Muestras, azar >> 20u);
		for (bool quedan = true; quedan;) {
			size_t pares = 0;
			while (pares < lote) {
				size_t   t      = 0;
				uint64_t dentro = 0;
				if (!(quedan = vuelta.Siguiente(&t, &dentro))) break;
				const auto& tramo = vuelta.De(t);
				uint64_t    vista = tramo.vista != 0 ? tramo.vista + dentro : 0;
				if (vista == 0) {
					vista = reinterpret_cast<uint64_t>(Libs::LibKernel::Memory::TryGetBackingPointer(tramo.inicio + dentro, 1));
					if (vista < base || vista - base >= tam_vista) continue; // (ya no esta: no es doble)
				}
				paginas[pares * 2]     = {};
				paginas[pares * 2 + 1] = {};
				paginas[pares * 2].VirtualAddress     = reinterpret_cast<PVOID>(tramo.inicio + dentro);
				paginas[pares * 2 + 1].VirtualAddress = reinterpret_cast<PVOID>(vista);
				pares++;
			}
			if (pares == 0) continue;
			const uint64_t antes = AhoraUs();
			const bool     ok    = K32QueryWorkingSetEx(GetCurrentProcess(), paginas, static_cast<DWORD>(pares * 2 * sizeof(paginas[0]))) != 0;
			const uint64_t us    = AhoraUs() - antes;
			lento_us             = std::max(lento_us, us);
			lentos += us > 200 ? 1 : 0;
			lotes++;
			for (size_t i = 0; ok && i < pares; i++) {
				const bool una = paginas[i * 2].VirtualAttributes.Valid != 0, otra = paginas[i * 2 + 1].VirtualAttributes.Valid != 0;
				vuelta.Nota(una && otra);
				vuelta.NotaPresente(una || otra);
			}
			lote = LoteSiguiente(lote, us, MaxPares);
			std::this_thread::sleep_for(std::chrono::milliseconds(us > LoteLentoUs ? 100 : 20));
		}
		LocalPlatform::NoteRamContadaDoble(vuelta.Dobles());
		LaUltima().mapeado.store(vuelta.Total(), std::memory_order_relaxed);
		LaUltima().doble.store(vuelta.Dobles(), std::memory_order_relaxed);
		LaUltima().en_ram.store(vuelta.Presentes(), std::memory_order_release);
		// (La primera y luego cada ~minuto.)
		if (vueltas++ % 6 == 0) {
			std::printf("[ram-vistas] contada dos veces por Windows (las dos vistas) %llu MiB de %llu mapeados por el juego | lote mas lento "
			            "%llu us (espera incluida), %llu de %llu de mas de 200 us (KYTY_RAM_VISTAS=0 lo apaga)\n",
			            static_cast<unsigned long long>(vuelta.Dobles() >> 20u), static_cast<unsigned long long>(vuelta.Total() >> 20u),
			            static_cast<unsigned long long>(lento_us), static_cast<unsigned long long>(lentos),
			            static_cast<unsigned long long>(lotes));
			std::fflush(stdout);
			lento_us = lentos = lotes = 0;
		}
	}
}

inline void Arranca() {
	static std::atomic<bool> hecho {false};
	if (!Encendido() || hecho.exchange(true)) return;
	std::thread(Hilo).detach();
}

} // namespace RamVistas
#endif // _WIN32

#endif // EMULATOR_SRC_LOCAL_RAM_VISTAS_H_
