// (lanzador-fx6) Off-line: the launcher's own fog banks (src/port/ds-fog-fx-bancos.inc) for prueba.py. One time in seconds per
// line comes in, one line with all the numbers of FogFxBanks::Now goes out. bancos <na> <nb> <nc>
#include "port/ds-fog-fx-bancos.inc"
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
	if (argc < 4) return 2;
	double t = 0.0;
	while (std::scanf("%lf", &t) == 1) {
		FogFxBanks::Now o;
		FogFxBanks::Make(t, std::atoi(argv[1]), std::atoi(argv[2]), std::atoi(argv[3]), &o);
		const float* v = &o.a[0][0];
		for (size_t i = 0; i < sizeof(o) / sizeof(float); i++) std::printf("%.7g ", static_cast<double>(v[i]));
		std::printf("\n");
		std::fflush(stdout);
	}
}
