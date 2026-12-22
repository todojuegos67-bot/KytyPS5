// KYTY_ETIQUETA_GPU (local/etiqueta-gpu.h): la cola de copias DE VERDAD (AsyncUpload::Worker) con un hilo de render y un
// "juego" que reescribe sus bufers en cuanto ve la etiqueta de la CPU.
//
// Cada fotograma el hilo de render encola copias de los bufers del juego (doble bufer), escribe etiquetas que solo lee la
// GPU (dentro de un "bufer de comandos", esperadas por la propia cola) sin esperar a la cola, y al final la etiqueta que
// lee la CPU, que espera a todas. Se comprueba que cada copia tomo los datos de SU fotograma, y que una copia pendiente
// que lee los 8 bytes de una etiqueta tomo su valor viejo (0).
//
//   etiqueta-gpu-sim [fotogramas] [mutante]
//     mutante 1: la etiqueta de la CPU tomada por una de la GPU (no espera)      -> tiene que fallar
//     mutante 2: la etiqueta de la GPU sin esperar a las copias que la leen       -> tiene que fallar
#include "apoyo.h"
#include "local/etiqueta-gpu.h"

#include <random>

namespace {
constexpr uint32_t Bufers = 24, Palabras = 2048, Etiquetas = 12, PalabrasCmd = 64;
struct Lado {
	std::vector<uint32_t> datos;                      // Bufers x Palabras
	alignas(8) uint32_t   cmd[Etiquetas][PalabrasCmd]; // constantes embebidas; la etiqueta son las palabras 8 y 9
};
uint32_t Valor(uint64_t f, uint32_t b, uint32_t w) { return static_cast<uint32_t>(f * 2654435761u) ^ (b << 20u) ^ w; }
} // namespace

int main(int argc, char** argv) {
	const uint64_t fotogramas = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20000;
	const int      mutante    = argc > 2 ? std::atoi(argv[2]) : 0;
	static Lado    lados[2];
	for (auto& l: lados) l.datos.resize(size_t {Bufers} * Palabras);
	const auto llena = [&](uint64_t f) {
		auto& l = lados[f % 2];
		for (uint32_t b = 0; b < Bufers; ++b)
			for (uint32_t w = 0; w < Palabras; ++w) l.datos[size_t {b} * Palabras + w] = Valor(f, b, w);
		for (auto& c: l.cmd)
			for (uint32_t w = 0; w < PalabrasCmd; ++w) c[w] = w == 8 || w == 9 ? 0u : Valor(f, 99, w);
	};
	llena(0), llena(1);
	std::atomic<uint64_t> listos {2}, cpu {0}; // fotogramas que el juego ya preparo; etiqueta que lee la CPU
	std::thread           juego([&] {
        for (uint64_t f = 0; f < fotogramas; ++f) {
            while (cpu.load(std::memory_order_acquire) <= f) _mm_pause();
            llena(f + 2); // (el lado f % 2: la GPU "ha acabado" con el)
            listos.store(f + 3, std::memory_order_release);
        }
    });
	auto&                 cola = AsyncUpload::Get();
	std::vector<uint32_t> paso(size_t {Bufers} * Palabras);
	std::vector<std::array<uint32_t, PalabrasCmd>> paso_cmd(Etiquetas);
	std::mt19937                                   azar(22);
	uint64_t                                       malas = 0, malas_etiqueta = 0, sin_espera = 0, solapes = 0;
	const auto escribe = [&](uint32_t* dst, bool computo) {
		const uint32_t uno[2] = {1, 0};
		const auto     dir    = reinterpret_cast<uint64_t>(dst);
		if (EtiquetaGpu::SoloLaLeeLaGpu(computo, 4, false, dir, 2, uno)) {
			if (cola.Done() < cola.Pushed()) ++sin_espera;
			if (mutante != 2)
				if (const auto hasta = cola.PendingOn(dir, 8); hasta != 0) ++solapes, AsyncUpload::Wait(hasta);
		} else {
			AsyncUpload::Drain();
		}
		std::memcpy(dst, uno, 8);
	};
	for (uint64_t f = 0; f < fotogramas; ++f) {
		while (listos.load(std::memory_order_acquire) <= f) _mm_pause();
		auto&    l = lados[f % 2];
		uint32_t b = 0;
		for (uint32_t e = 0; e < Etiquetas; ++e) {
			for (uint32_t k = 0; k < Bufers / Etiquetas; ++k, ++b) {
				const auto* de = &l.datos[size_t {b} * Palabras];
				cola.Push(reinterpret_cast<uint8_t*>(&paso[size_t {b} * Palabras]), reinterpret_cast<const uint8_t*>(de),
				          Palabras * 4, reinterpret_cast<uint64_t>(de));
			}
			const bool lee_etiqueta = azar() % 4 == 0; // una copia de las constantes embebidas, etiqueta incluida
			if (lee_etiqueta)
				cola.Push(reinterpret_cast<uint8_t*>(paso_cmd[e].data()), reinterpret_cast<const uint8_t*>(l.cmd[e]),
				          PalabrasCmd * 4, reinterpret_cast<uint64_t>(l.cmd[e]));
			else
				paso_cmd[e][8] = 0;
			cola.Kick();
			escribe(&l.cmd[e][8], true);
			if (l.cmd[e][8] != 1) ++malas; // (el WAIT_REG_MEM de la propia cola)
		}
		alignas(8) uint32_t fin[2] {};
		escribe(fin, mutante == 1); // la etiqueta de la CPU: cola de graficos o RELEASE_MEM, espera a todo
		cpu.store(f + 1, std::memory_order_release);
		AsyncUpload::Drain(); // (lo que el envio espera antes de leer el paso)
		for (uint32_t i = 0; i < Bufers; ++i)
			for (uint32_t w = 0; w < Palabras; w += 1)
				if (paso[size_t {i} * Palabras + w] != Valor(f, i, w)) {
					++malas;
					break;
				}
		for (auto& c: paso_cmd) malas_etiqueta += c[8] != 0;
	}
	juego.join();
	std::printf("fotogramas %llu mutante %d: etiquetas sin esperar a la cola %llu, por solape %llu | bufers con datos de otro "
	            "fotograma %llu, etiquetas nuevas en una copia vieja %llu\n",
	            static_cast<unsigned long long>(fotogramas), mutante, static_cast<unsigned long long>(sin_espera),
	            static_cast<unsigned long long>(solapes), static_cast<unsigned long long>(malas),
	            static_cast<unsigned long long>(malas_etiqueta));
	std::fflush(stdout);
	const bool mal = malas != 0 || malas_etiqueta != 0;
	std::_Exit(mutante == 0 ? (mal ? 1 : 0) : (mal ? 0 : 1));
}
