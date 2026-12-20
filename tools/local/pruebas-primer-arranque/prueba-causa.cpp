// (precomp-causa) ds-precompile-causa.h: why a kyty_shader_precompile.exe run failed, from its exit code and its log, and
// whether the preparation stops or leaves a shard out. The players' case first: "shard0of512-seeds" (no seed file).
#include "port/ds-precompile-causa.h"

#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace Port::PrecompileCausa;

static int g_fail = 0, g_ok = 0;
#define CHECK(cond, ...)                                                                                                         \
	do {                                                                                                                         \
		if (cond) g_ok++;                                                                                                        \
		else {                                                                                                                   \
			if (g_fail < 40) {                                                                                                   \
				std::printf("FALLO %s:%d: %s -- ", __FILE__, __LINE__, #cond);                                                 \
				std::printf(__VA_ARGS__);                                                                                        \
				std::printf("\n");                                                                                               \
			}                                                                                                                    \
			g_fail++;                                                                                                            \
		}                                                                                                                        \
	} while (0)

// Lines of a shard that ended well or failed for no named reason (none of them names a cause).
static const std::vector<std::string> kNormales = {
    "Vulkan GPU in use: Intel(R) Arc(TM) A770 Graphics",
    "Vulkan pipeline binaries: internal cache 1 (control 1, preferred 0, precompiled 0), compressed 1",
    "Shader seeds: 20141 programs and 31544 graphics pipelines from F:\\Demon's Souls PC\\seeds-PPSA01341_01.007.000.seeds (shard 0/512)",
    "Shader plans: 300 out of memory (12 now), 0 brought back so far (0 beside the render thread, 0 of those used)",
    "Static pipeline binaries: 120 created from the store, 0 captured, 0 left out",
    "pass-states.json: the copy inside this program",
    "Shader precompile: failed",
    "Shader precompile: the driver refused 3 pipelines of this run: the game stops at the first it needs",
    "Translation features 0x28 off: the static pipeline store was made without them (precompile again to use them)",
};

struct Linea {
	Causa       causa;
	std::string texto;
};
static const std::vector<Linea> kCausas = {
    {Causa::Semillas, "Shader seeds: cannot read C:\\Users\\Jos\xC3\xA9\\Juegos\\Demon's Souls PC\\seeds-PPSA01341_01.007.000.seeds"},
    {Causa::EstadosPase, "no tools/local/static-precompile/pass-states.json (--states <file>)"},
    {Causa::SinVulkan, "no Vulkan device"},
    {Causa::DiscoLleno, "Static pipeline binaries: cannot save: There is not enough space on the disk."},
    {Causa::SinEscritura, "cannot write _PipelineCache\\static\\PPSA01341_01.007.000.binaries.tmp: Access is denied."},
    {Causa::Memoria, "std::bad_alloc"},
    {Causa::Memoria, "vk::Result::ErrorOutOfDeviceMemory"},
    {Causa::CarpetaJuego, "no E:\\Demon's Souls\\sce_sys\\param.json"},
    {Causa::CarpetaJuego, "no game (eboot.bin and sce_sys/param.json) in E:\\x"},
    {Causa::DriverCaido, "--- Precompile crash ---\nexception 0xc0000005 on thread 1234, reading 0x0000000000000010\nat nvoglv64.dll+0x123456"},
    {Causa::DriverCaido, "vk::DeviceLostError: vkQueueSubmit"},
};

int main() {
	// 1. The players' report (12/2026): every shard "Shader seeds: cannot read" (no seed file), exit 1.
	{
		const std::string log = kNormales[0] + "\n" + kCausas[0].texto + "\nShader precompile: failed\n";
		const Causa       c   = Clasificar(1, true, false, log);
		CHECK(c == Causa::Semillas, "shard0of512-seeds: %s", Nombre(c));
		CHECK(ParaTodo(c), "semillas debe parar todo");
		CHECK(Texto(c) != nullptr && std::string(Texto(c)).find("shard") == std::string::npos, "texto sin codigos");
	}
	// 2. Codes without words.
	CHECK(Clasificar(0xC0000135u, true, false, "") == Causa::FaltaDll, "dll");
	CHECK(Clasificar(0xC0000139u, true, false, "") == Causa::FaltaDll, "entrada");
	CHECK(Clasificar(0xC000007Bu, true, false, "") == Causa::FaltaDll, "imagen");
	CHECK(Clasificar(0xC0000005u, true, false, "") == Causa::DriverCaido, "av");
	CHECK(Clasificar(0xC0000409u, true, false, "") == Causa::DriverCaido, "stack");
	CHECK(Clasificar(0xC0000017u, true, false, "") == Causa::Memoria, "memoria");
	CHECK(Clasificar(2, true, false, "usage: kyty_shader_precompile --game <dir> --seeds <file>") == Causa::OtraVersion, "uso");
	CHECK(Clasificar(1, false, false, "") == Causa::NoArranca, "no arranca");
	CHECK(Clasificar(static_cast<uint32_t>(-1), true, true, "") == Causa::Detenido, "detenido");
	CHECK(Clasificar(0, true, false, kCausas[2].texto) == Causa::Ninguna, "exit 0 es bien");
	// 3. Every cause has its words, none of them a code; the ones nothing gets past stop the run.
	for (int k = 0; k <= static_cast<int>(Causa::Desconocida); k++) {
		const Causa c = static_cast<Causa>(k);
		const char* t = Texto(c);
		if (c == Causa::Ninguna || c == Causa::Detenido) {
			CHECK(t == nullptr, "%s con texto", Nombre(c));
			continue;
		}
		CHECK(t != nullptr && std::string(t).size() > 40, "%s sin texto", Nombre(c));
		CHECK(std::string(t).find("shard") == std::string::npos && std::string(t).find("0x") == std::string::npos, "%s con codigo", Nombre(c));
		CHECK(std::string(Nombre(c)) != "desconocida" || c == Causa::Desconocida, "nombre %d", k);
		if (ParaTodo(c)) CHECK(PararTrasTrozoFallido(c, 1, 500), "%s no para", Nombre(c));
		CHECK(ParaYa(c, 4) == ParaTodo(c), "%s: ParaYa en el ultimo intento", Nombre(c));
		if (c == Causa::SinEscritura || c == Causa::DiscoLleno || c == Causa::NoArranca) CHECK(!ParaYa(c, 1), "%s para al primer intento", Nombre(c));
		else CHECK(ParaYa(c, 1) == ParaTodo(c), "%s: ParaYa al primer intento", Nombre(c));
	}
	// 4. Normal lines alone never name a cause ("Shader plans: N out of memory" is not memory, "pass-states.json: the
	// copy" is not a missing tools folder).
	{
		std::string all;
		for (const auto& l: kNormales) all += l + "\n";
		CHECK(Clasificar(1, true, false, all) == Causa::Desconocida, "normales -> %s", Nombre(Clasificar(1, true, false, all)));
		CHECK(Clasificar(3, true, false, all) == Causa::Desconocida, "exit 3");
	}
	// 5. 50000 random logs: normal lines in any order, one cause line among them (or none), the cause found.
	{
		std::mt19937 rng(1220);
		for (int n = 0; n < 50000; n++) {
			std::vector<std::string> lines;
			const int                count = static_cast<int>(rng() % 12);
			for (int k = 0; k < count; k++) lines.push_back(kNormales[rng() % kNormales.size()]);
			const int pick     = static_cast<int>(rng() % (kCausas.size() + 1));
			Causa     expected = Causa::Desconocida;
			if (pick < static_cast<int>(kCausas.size())) {
				lines.insert(lines.begin() + static_cast<long>(rng() % (lines.size() + 1)), kCausas[pick].texto);
				expected = kCausas[pick].causa;
			}
			std::string log;
			for (const auto& l: lines) log += l + (rng() % 2 ? "\r\n" : "\n");
			const uint32_t codes[] = {1u, 3u, 4u, 255u};
			const Causa    got     = Clasificar(codes[rng() % 4], true, false, log);
			CHECK(got == expected, "azar %d: %s, se esperaba %s", n, Nombre(got), Nombre(expected));
		}
	}
	// 6. The run: a cause nothing gets past stops at once; nothing working stops after 3 shards; a driver that fails a few
	// shards of 512 leaves them out and finishes; more than a quarter failing stops.
	{
		CHECK(!PararTrasTrozoFallido(Causa::DriverCaido, 1, 0), "1 fallo sin bien");
		CHECK(!PararTrasTrozoFallido(Causa::DriverCaido, 2, 0), "2 fallos sin bien");
		CHECK(PararTrasTrozoFallido(Causa::DriverCaido, 3, 0), "3 fallos sin bien");
		CHECK(PararTrasTrozoFallido(Causa::Desconocida, 3, 0), "3 desconocidos");
		CHECK(!PararTrasTrozoFallido(Causa::DriverCaido, 3, 1), "3 con 1 bien");
		CHECK(!PararTrasTrozoFallido(Causa::Memoria, 15, 10), "15 de 25");
		CHECK(PararTrasTrozoFallido(Causa::DriverCaido, 16, 40), "16 de 56");
		CHECK(!PararTrasTrozoFallido(Causa::DriverCaido, 16, 100), "16 de 116");
		// A model of the shard loop: 512 shards, each failing on this "driver" with probability p (all 4 tries).
		std::mt19937 rng(7);
		for (const double p: {0.0, 0.002, 0.01, 0.03, 0.2, 0.5, 1.0}) {
			for (int run = 0; run < 200; run++) {
				int  bad = 0, good = 0;
				bool stopped = false;
				for (int s = 0; s < 512 && !stopped; s++) {
					if (std::uniform_real_distribution<double>(0, 1)(rng) < p) {
						bad++;
						stopped = PararTrasTrozoFallido(Causa::DriverCaido, bad, good);
					} else {
						good++;
					}
				}
				if (p == 1.0) CHECK(stopped && bad == 3, "todo falla: para tras %d", bad);
				if (p == 0.0) CHECK(!stopped && good == 512, "nada falla");
				if (p > 0.0 && p <= 0.03) CHECK(!stopped, "p=%.3f: paro con %d malos / %d buenos", p, bad, good);
				if (p >= 0.5) CHECK(stopped, "p=%.2f: no paro", p);
			}
		}
	}
	std::printf("causa de los fallos: %d comprobaciones, %d fallos\n", g_ok + g_fail, g_fail);
	return g_fail == 0 ? 0 : 1;
}
