// Prueba de KYTY_RUTA_NORMAL: cuentas, muestreo, muestras largas aparte y la linea; y otro hilo leyendo mientras se cuenta.
#include "ruta-normal.h"
#include <cmath>
#include <thread>
static int mal = 0;
#define C(x) do { if (!(x)) { std::printf("MAL %d: %s\n", __LINE__, #x); ++mal; } } while (0)
int main() {
	using namespace RutaNormal;
	C(EncendidoCon(nullptr) && EncendidoCon("") && EncendidoCon("1") && !EncendidoCon("0") && !EncendidoCon("x") && !EncendidoCon("11"));
	const auto a = Mira(100);
	C(Linea(a, a).empty());
	{ Medida m(false, DibujoGpu); }
	C(Mira(0).v[DibujoGpu][0] == 0); // (otro hilo que no es el de render: nada)
	std::atomic<bool> fin {false};
	std::thread       lector([&] { uint64_t antes = 0; while (!fin) { const auto f = Mira(1); C(f.v[DibujoIndices][0] >= antes); antes = f.v[DibujoIndices][0]; } });
	for (int i = 0; i < 61000; ++i) { Medida m(true, DibujoIndices); if (i % 10 == 0) m.Es(DespachoCopia); }
	fin = true; lector.join();
	const auto b = Mira(200);
	C(b.v[DibujoIndices][0] == 54900 && b.v[DespachoCopia][0] == 6100);
	uint64_t muestras = 0;
	for (auto& v: b.v) muestras += v[1] + v[3];
	C(muestras == 1000);
	Foto x, y; y.fotogramas = 10;
	y.v[DespachoRechazado] = {200, 4, 40000, 1, 50'000'000}; // 20 por fotograma de 10 us = 0,2 ms; la compilacion, aparte
	y.v[DibujoGpu]         = {5, 0, 0, 0, 0};
	y.porque[1]            = 60, y.porque[3] = 5;
	const auto l = Linea(x, y);
	std::printf("%s\n", l.c_str());
	C(l == "[ruta-normal] por fotograma (10): ~0.200 ms del hilo de render; dibujos con argumentos de la GPU 0.5 (sin muestras); despachos sin tabla 20.0 (0.200 ms); "
	       "muestras de mas de 1 ms, aparte: 1 (50.0 ms) | la tabla los dejo: conjunto rechazado 6.0, indirectos rechazados 0.5");
	Apunta(DespachoNuevo, true, LargaNs + 1);
	C(Mira(0).v[DespachoNuevo][1] == 0 && Mira(0).v[DespachoNuevo][3] == 1);
	const auto t0 = std::chrono::steady_clock::now();
	for (int i = 0; i < 10'000'000; ++i) Medida m(true, DibujoIndices);
	std::printf("   coste por dibujo o despacho normal: %.2f ns\n", std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / 1e7);
	std::puts(mal ? "HAY FALLOS" : "ruta-normal: bien");
	return mal != 0;
}
