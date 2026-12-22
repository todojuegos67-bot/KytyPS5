// (menu-22) De extremo a extremo, sin GPU ni juego: src/port/ds-ajuste-vivo.inc tal cual, con el BuildLaunch de verdad, un
// presentador simulado (FgVivo::Cambiador) y un juego simulado (TamanoVivo::Maquina). Tras cualquier serie de cambios, con
// fallos, cargas y ventana minimizada, lo que queda es lo mismo que un arranque nuevo con los ajustes guardados:
//   - cada variable que el emulador lee en vivo (AjusteVivo::Env) vale lo que valdria al arrancar asi;
//   - el motor de FG, el VSync y las imagenes del presentador son los del plan; la salida y la 3D del juego tambien;
//   - y si nada fallo, los ajustes son los pedidos.
//   extremo [series] [semilla] [lista]   (lista: que variables cambian y siguen necesitando reiniciar)
#include "loader/demonsSoulsRenderSize.h"
#include "local/ajuste-vivo.h"
#include "local/fg-vivo.h"
#include "local/port-live.h"
#include "local/tamano-vivo.h"
#include "port/ds-port.h"
#include "port/ds-settings.h"
#include "port/ds-tables.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <random>
#include <set>

namespace Libs::SaveData {
void UseRandoSaveAtStart(bool) {}
void UseCheatSaveAtStart(bool) {}
bool RandoSaveActive() { return false; }
bool CheatSaveActive() { return false; }
bool SwitchToCheatSave(int, std::string*) { return false; }
} // namespace Libs::SaveData
namespace Port::I18n {
const char* T(const char* s) { return s; }
} // namespace Port::I18n
namespace LocalPlatform { // (local-platform.h de verdad es de Windows)
struct MemoryUse {
	uint64_t working_set = 0;
};
MemoryUse ProcessMemory() { return {}; }
bool      QueryVideoMemory(uint64_t* a, uint64_t* b) { return *a = *b = 0, false; }
} // namespace LocalPlatform

namespace {
std::mt19937_64     g_azar;
bool                Suerte(double p) { return std::uniform_real_distribution<double>(0, 1)(g_azar) < p; }
size_t              Entre(size_t n) { return static_cast<size_t>(g_azar() % n); }
TamanoVivo::Maquina g_tamano;
bool                g_dlssg_disponible = true;
double              g_fallo            = 0.0;
int                 g_reescalador      = 0; // (0: el TAA del juego)
uint32_t            g_salida_mala      = 0; // (una salida que el juego nunca admite)
FgVivo::Motor       g_motor_malo       = FgVivo::Motor::Ninguno; // (una FG que nunca se deja crear)
std::string         g_preset;
#define EXIGE(c, ...)                                                                                                                  \
	do {                                                                                                                               \
		if (!(c)) {                                                                                                                    \
			std::fprintf(stderr, "FALLO %s:%d %s: ", __FILE__, __LINE__, #c), std::fprintf(stderr, __VA_ARGS__), std::fprintf(stderr, "\n"); \
			std::exit(1);                                                                                                              \
		}                                                                                                                              \
	} while (0)
} // namespace

namespace Libs::Graphics {
bool WindowRequestSize(uint32_t, uint32_t) { return true; }
bool WindowRequestFullscreen(bool) { return true; }
namespace FrameGen {
bool VivaDisponible(FgVivo::Motor motor, std::string* por_que) {
	if (motor != FgVivo::Motor::Dlssg || g_dlssg_disponible) return true;
	*por_que = "no preparada";
	return false;
}
int  DlssgMaximo() { return 0; }
void SetUpscalerLive(int kind) { g_reescalador = kind; }
void SetDlssPresetLive(const char* preset) { g_preset = preset; }
bool DlssLiveRenderSize(double, uint32_t*, uint32_t*, uint32_t, uint32_t) { return false; }
} // namespace FrameGen
} // namespace Libs::Graphics
namespace Loader::DemonsSoulsSuperResolution {
bool SetGameUpscaler(bool on) { if (!on) g_reescalador = 0;
	return true; }
} // namespace Loader::DemonsSoulsSuperResolution
namespace Loader::DemonsSoulsRenderSize {
const char* SetSizeLive(uint32_t salida, uint32_t alto, uint32_t ancho) { // (como demonsSoulsRenderSize.cpp)
	const Size                size = RenderSizeFor(std::clamp(alto, LeastRenderHeight, salida));
	const TamanoVivo::Tamano t {salida, ancho != 0 ? ancho : size.width, size.height};
	if (!g_tamano.Pendiente() && g_tamano.Aplicado() == t) return nullptr;
	(void)g_tamano.Pedir(t);
	return nullptr;
}
bool LiveSize() { return true; }
bool LiveSizePending() { return g_tamano.Pendiente(); }
uint32_t LiveOutputApplied() { return g_tamano.Aplicado().salida; }
bool LiveSizeAsAsked() { return g_tamano.Cumplido(); }
} // namespace Loader::DemonsSoulsRenderSize

namespace Port {
namespace {
Runtime  g_rt;
Settings g_edit, g_guardado;
bool     g_start_mode = false;
int      g_avisos     = 0;
void     SaveChanged(bool) { g_guardado = g_edit; }

#include "port/ds-ajuste-vivo.inc"
void Ajuste::Aviso(const char*, const std::vector<std::string>&) { ++g_avisos; }
void Ajuste::FilasNativas() {}

// Como FrameGen::ModoFgPedido + ConPresentacion.
FgVivo::Modo ModoDe(const std::function<const char*(const char*)>& env) {
	const auto   n = [&](const char* k) { const char* v = env(k); return v != nullptr ? std::atoi(v) : 0; };
	const auto   t = [&](const char* k) { const char* v = env(k); return std::string(v != nullptr ? v : ""); };
	FgVivo::Modo m;
	if (n("KYTY_FRAMEGEN") > 0) {
		if (t("KYTY_FRAMEGEN_BACKEND") == "fsr") {
			m.motor     = FgVivo::Motor::Ffx;
			m.dinamico  = n("KYTY_FSR3_DYNAMIC") == 1;
			m.generados = m.dinamico ? 3 : n("KYTY_FSR3_MFG") >= 3 ? std::clamp(n("KYTY_FSR3_MFG"), 2, 4) - 1 : std::clamp(n("KYTY_FSR3_FG_FRAMES"), 1, 3);
		} else {
			m.motor = FgVivo::Motor::Dlssg, m.generados = std::clamp(n("KYTY_FRAMEGEN"), 1, 5);
		}
	}
	m.presentar  = t("KYTY_VIVO_PRESENTAR") == "Immediate" ? 2 : t("KYTY_VIVO_PRESENTAR") == "Mailbox" ? 1 : 0;
	m.cola_corta = n("KYTY_FLIP_WHEN_READY") == 1;
	return m;
}
FgVivo::Modo ModoDePlan(const Ajuste::Plan& p) {
	return ModoDe([&](const char* k) { const auto it = p.find(k); return it != p.end() ? it->second.c_str() : nullptr; });
}

struct Presentador {
	struct Ops {
		bool ventana = true, hay = true;
		bool VentanaLista() const { return ventana; }
		void Parar(const FgVivo::Modo&) {}
		void DestruirSwapchain() { hay = false; }
		void Soltar(FgVivo::Motor) {}
		bool Preparar(const FgVivo::Modo& m) const { return m == FgVivo::Modo {} || !(Suerte(g_fallo) || (g_motor_malo != FgVivo::Motor::Ninguno && m.motor == g_motor_malo)); }
		FgVivo::Creado CrearSwapchain(const FgVivo::Modo& m) {
			if (m != FgVivo::Modo {} && Suerte(g_fallo)) return FgVivo::Creado::No;
			return hay = true, FgVivo::Creado::Si;
		}
		bool Ajustar(const FgVivo::Modo&) const { return true; }
	} ops;
	FgVivo::Cambiador<Ops> maquina;
	uint64_t               visto;
	explicit Presentador(const FgVivo::Modo& m): maquina(m), visto(AjusteVivo::Pedido()) {}
	void Fotograma() { // (Presenter::Impl::AplicarAjuste)
		const uint64_t pedido = AjusteVivo::Pedido();
		if (pedido == visto && !maquina.SinSwapchain()) return;
		const auto r = maquina.Paso(ops, ModoDe(AjusteVivo::Env));
		if (r == FgVivo::Resultado::Aplazado) return;
		visto = pedido;
		if (r == FgVivo::Resultado::SinVentana || r == FgVivo::Resultado::Fatal) return;
		AjusteVivo::Final fin;
		fin.pedido = pedido;
		fin.hecho  = r == FgVivo::Resultado::Hecho || r == FgVivo::Resultado::Igual;
		fin.sin_fg = maquina.Activo().motor == FgVivo::Motor::Ninguno;
		fin.motivo = "simulado";
		AjusteVivo::Contestar(fin);
	}
};
struct JuegoOps {
	bool Buferes(uint64_t (&d)[2]) { return d[0] = 1, d[1] = 2, true; }
	bool Alias(uint32_t, uint32_t alto, uint64_t (&d)[2]) { return d[0] = d[1] = alto, alto != g_salida_mala && !Suerte(g_fallo); }
	bool Escribir(const TamanoVivo::Tamano&, const uint64_t (&)[2]) { return !Suerte(g_fallo / 2); }
};

const char* const kFgs[] = {"sin-fg", "clasico-60", "amd-x2", "amd-x3", "amd-x4", "amd-30x2", "amd-40x2", "amd-45x2", "amd-120", "amd-dinamico",
                            "dlss-x2", "dlss-x3", "dlss-x4", "dlss-x5", "dlss-x6", "dlss-120", "dlss-dinamico"};
void Mover(Settings* s) { // un ajuste, como lo mueven F1 y el menu del juego
	switch (Entre(13)) {
		case 0: case 1: case 2:
			s->framegen = kFgs[Entre(g_rt.pc.nvidia ? std::size(kFgs) : 10)];
			if (FixedFg(*s)) s->souls_mode = "ninguno";
			break;
		case 3: case 4: { static const char* r[] = {"escritorio", "1920x1080", "2560x1440", "3840x2160"}; s->resolution = r[Entre(4)]; s->render3d = 0; s->ps5_mode = "personalizado"; break; }
		case 5: case 6: {
			const std::string id = kResModes[Entre(static_cast<size_t>(kResModeCount))].id;
			if (!g_rt.pc.nvidia && id.rfind("dlss", 0) == 0) break;
			const std::string antes = s->res;
			s->res = id;
			Res3DChosen(s, antes, "prueba");
			break;
		}
		case 7: s->vsync = !s->vsync; break;
		case 8: s->gsync = !s->gsync; break;
		case 9: s->fullscreen = !s->fullscreen; if (!s->fullscreen) { static const int h[] = {720, 1080, 1440, 2160}; s->height = h[Entre(4)], s->width = s->height * 16 / 9; } break;
		case 10: { static const char* a[] = {"auto", "normal", "ultra", "no"}; s->antilag_mode = a[Entre(4)]; static const char* n[] = {"0", "0.3", "auto"}; s->sharpness = n[Entre(3)]; break; }
		case 12: { static const char* m[] = {"ninguno", "ligero", "ligero-plus", "equilibrado"}; s->souls_mode = m[Entre(4)]; break; }
		case 11: { static const char* p[] = {"auto", "K", "J"}; s->dlss_preset = p[Entre(3)]; s->unlock_fps = Suerte(0.5); s->fps_cap = Suerte(0.5) ? 0.0f : 90.0f; break; }
	}
}

int ReescaladorDe(const Ajuste::Plan& p) {
	const std::string up = Ajuste::Texto(p, "KYTY_UPSCALER");
	return Ajuste::Texto(p, "KYTY_UPSCALER_INICIO") == "nativo" || up.empty() ? 0 : up == "dlss" ? 1 : up == "xess" ? 2 : up == "fsr" ? 3 : 4;
}
// Las que estos ajustes tambien mueven y se leen solo al arrancar, sabidas (y por que no importan o se dicen en el menu).
const std::set<std::string> kSoloAlArrancar {
    "KYTY_ANTILAG",            // (nadie la lee)
    "KYTY_RES_UPSCALER",       // (nadie la lee)
    "KYTY_DISPLAY_MODE",       // (el modo del monitor: en vivo no se cambia nunca)
    "KYTY_DS_FORCE_MODE",      // (cinematico / rendimiento del juego: el que habia, hasta reiniciar)
    "KYTY_DS_FORCE_MODE_AUTO", "KYTY_GAME_CONVARS_EXTRA", // (IBL y teselado de serie segun la salida: idem)
    "KYTY_VRAM_VACIADO",       // (0 o sin poner: lo mismo)
};
std::map<std::string, std::set<std::string>> g_reinicio; // clave que cambia y no es de las vivas -> valores

void ComoRecienArrancado(const Presentador& p, const char* cuando) {
	if (!Ajuste::g_listo) return; // (aun sin ningun APLICAR)
	const Ajuste::Plan nuevo = Ajuste::PlanDe(Ajuste::g_aplicado);
	const auto         mira  = [&](const auto& lista) {
        for (const char* k: lista) {
            const auto  it = nuevo.find(k);
            const char* v  = AjusteVivo::Env(k);
            EXIGE((it == nuevo.end()) == (v == nullptr) && (v == nullptr || it->second == v), "%s: %s = %s, un arranque nuevo da %s (FG %s, res %s, salida %s)", cuando, k,
			              v != nullptr ? v : "(sin poner)", it != nuevo.end() ? it->second.c_str() : "(sin poner)", Ajuste::g_aplicado.framegen.c_str(),
			              Ajuste::g_aplicado.res.c_str(), Ajuste::g_aplicado.resolution.c_str());
        }
	};
	mira(Ajuste::kPresentacion), mira(Ajuste::kRitmo), mira(Ajuste::kTamano), mira(Ajuste::kReescalado);
	EXIGE(p.maquina.Activo() == ModoDePlan(nuevo) || (g_fallo > 0.0 && p.maquina.Activo() == FgVivo::Modo {}), "%s: el presentador no esta en lo guardado (%s): motor %d x%d", cuando,
	      Ajuste::g_aplicado.framegen.c_str(), static_cast<int>(p.maquina.Activo().motor), p.maquina.Activo().generados + 1);
	const auto num = [&](const char* k) { const auto it = nuevo.find(k); return it != nuevo.end() ? static_cast<uint32_t>(std::atoi(it->second.c_str())) : 0u; };
	if (const uint32_t salida = num("KYTY_OUTPUT_HEIGHT"), alto = num("KYTY_RENDER_HEIGHT"); salida != 0 && alto != 0) {
		namespace RS      = Loader::DemonsSoulsRenderSize;
		const uint32_t so = std::clamp(salida, 1080u, 2160u), al = std::max(RS::FitSuperResolution(std::min(alto, so), so), RS::LeastRenderHeight);
		const auto     hay = g_tamano.Aplicado();
		EXIGE(hay.salida == so && hay.alto == al, "%s: el juego a %u/%u y lo guardado es %u/%u", cuando, hay.salida, hay.alto, so, al);
	}
	const int quiere = ReescaladorDe(nuevo);
	EXIGE(g_reescalador == quiere, "%s: reescalador %d, quiere %d", cuando, g_reescalador, quiere);
}

void Serie(bool nvidia) {
	// Un arranque: PC y ajustes al azar, el entorno del lanzador.
	PcInfo pc;
	pc.nvidia = nvidia, pc.amd = !nvidia, pc.gpu = nvidia ? "NVIDIA GeForce RTX 5080" : "AMD Radeon RX 9070 XT";
	pc.vram = 16ull << 30, pc.ram_gb = 32, pc.cpu_cores = 8, pc.cpu_threads = 16, pc.refresh_hz = 144;
	static const int pantallas[] = {1080, 1440, 2160};
	pc.screen_h = pantallas[Entre(3)], pc.screen_w = pc.screen_h * 16 / 9;
	Settings s;
	static const char* modos[] = {"ninguno", "ninguno", "ligero", "ligero-plus", "equilibrado", "low", "ultra"};
	s.souls_mode = modos[Entre(std::size(modos))];
	s.res        = "fsr-calidad";
	g_fallo      = 0.0;
	g_rt         = Runtime {};
	g_rt.pc      = pc;
	for (int i = 0; i < 6; ++i) Mover(&s);
	g_rt.launched = g_edit = g_guardado = s;
	g_dlssg_disponible = nvidia && !Suerte(0.1);
	{ // (proceso nuevo: sin cambios del menu, sin nada en curso)
		std::lock_guard lock(AjusteVivo::detalle::g_mutex);
		AjusteVivo::detalle::Foto().clear();
		AjusteVivo::detalle::g_gen = 1;
	}
	Ajuste::g_listo = false, Ajuste::g_curso = {}, Ajuste::g_reintentos = Ajuste::g_reintento_en = 0;
	static std::set<std::string> puestas;
	for (const auto& k: puestas) unsetenv(k.c_str());
	puestas.clear();
	const auto arranque = Ajuste::PlanDe(s);
	for (const auto& [k, v]: arranque) setenv(k.c_str(), v.c_str(), 1), puestas.insert(k);
	g_reescalador = ReescaladorDe(arranque), g_salida_mala = 0, g_motor_malo = FgVivo::Motor::Ninguno;
	Presentador p(ModoDePlan(arranque));
	JuegoOps    juego;
	TamanoVivo::Tamano antes;
	{ // el tamano del arranque
		std::string nada;
		(void)Ajuste::PonerTamano(arranque, &nada);
		(void)g_tamano.Fotograma(juego, &antes);
	}
	const double fallo   = Suerte(0.5) ? 0.0 : Suerte(0.5) ? 0.15 : 0.6;
	if (Suerte(0.2)) g_salida_mala = Suerte(0.5) ? 1080 : 1440;
	if (g_salida_mala == g_tamano.Aplicado().salida) g_salida_mala = 0;
	if (Suerte(0.2)) g_motor_malo = Suerte(0.5) ? FgVivo::Motor::Ffx : FgVivo::Motor::Dlssg;
	if (g_motor_malo == p.maquina.Activo().motor) g_motor_malo = FgVivo::Motor::Ninguno;
	bool         fallado = false;
	const int    avisos  = g_avisos;
	bool         cargando = false;
	const auto   vuelta  = [&] {
		if (!cargando) (void)g_tamano.Fotograma(juego, &antes);
		p.Fotograma();
		if (p.ops.ventana && p.ops.hay) Ajuste::Tick(); // (Presented)
	};
	const auto calma = [&] {
		cargando = false, p.ops.ventana = true;
		for (int i = 0; i < 12; ++i) vuelta();
		EXIGE(!Ajuste::g_curso.espera_fg && !Ajuste::g_curso.espera_tamano, "un cambio que no acaba nunca");
	};
	for (int i = 0; i < 40; ++i) {
		g_fallo = fallo;
		for (size_t n = Entre(4); n != 0; --n) {
			Mover(&g_edit);
			if (Suerte(0.7)) SaveChanged(true), (void)Ajuste::Aplicar("prueba", nullptr); // (varios APLICAR en un fotograma)
		}
		if (Suerte(0.1)) cargando = !cargando;
		if (Suerte(0.1)) p.ops.ventana = !p.ops.ventana;
		for (size_t n = Entre(4); n != 0; --n) vuelta();
		if (Suerte(0.2)) {
			calma();
			g_fallo = fallo;
			ComoRecienArrancado(p, "a mitad");
		}
	}
	fallado = g_avisos != avisos;
	g_fallo = 0.0;
	for (int i = 0; i < Ajuste::kReintentoFotogramas / 10; ++i) calma();
	(void)Ajuste::Aplicar("prueba", nullptr);
	calma();
	ComoRecienArrancado(p, "al final");
	EXIGE(p.maquina.Activo() == ModoDePlan(Ajuste::PlanDe(Ajuste::g_aplicado)), "sin fallos y no queda lo pedido");
	if (!fallado) EXIGE(SettingsText(Ajuste::g_aplicado) == SettingsText(g_edit), "sin fallos y los ajustes no son los pedidos");
	if (!fallado) if (g_dlssg_disponible || Ajuste::MotorDe(Ajuste::PlanDe(g_edit)) != FgVivo::Motor::Dlssg) EXIGE(Ajuste::g_aplicado.framegen == g_edit.framegen, "FG %s y se pidio %s", Ajuste::g_aplicado.framegen.c_str(), g_edit.framegen.c_str());
	// Lo que un arranque nuevo pondria distinto y no se lee en vivo.
	const auto fresco = Ajuste::PlanDe(Ajuste::g_aplicado);
	std::set<std::string> vivas;
	for (const char* k: Ajuste::kPresentacion) vivas.insert(k);
	for (const char* k: Ajuste::kRitmo) vivas.insert(k);
	for (const char* k: Ajuste::kTamano) vivas.insert(k);
	for (const char* k: Ajuste::kReescalado) vivas.insert(k);
	const auto distinta = [&](const std::string& k) {
		const auto a = arranque.find(k), b = fresco.find(k);
		const std::string va = a != arranque.end() ? a->second : "-", vb = b != fresco.end() ? b->second : "-";
		if (va != vb && !vivas.count(k)) EXIGE(kSoloAlArrancar.count(k), "%s cambia (%s -> %s) y nadie la aplica en vivo", k.c_str(), va.c_str(), vb.c_str());
		if (va != vb && !vivas.count(k)) g_reinicio[k].insert((va + " -> " + vb).substr(0, 60));
	};
	for (const auto& [k, v]: arranque) distinta(k);
	for (const auto& [k, v]: fresco) distinta(k);
}
} // namespace

int Prueba(int argc, char** argv) {
	const int series = argc > 1 ? std::atoi(argv[1]) : 2000;
	g_azar.seed(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 22);
	for (int i = 0; i < series; ++i) Serie(i % 2 == 0);
	// (rev-22) Tarjetas en las que no se cargan los plugins de DLSS-G al arrancar.
	for (const char* no: {"NVIDIA GeForce RTX 2060 SUPER", "NVIDIA GeForce RTX 3090 Ti", "NVIDIA GeForce RTX 3050 Laptop GPU", "NVIDIA TITAN RTX", "NVIDIA RTX A4000", "Quadro RTX 4000"})
		EXIGE(Port::SinDlssFrameGen(no), "%s no tiene DLSS-G", no);
	for (const char* si: {"NVIDIA GeForce RTX 4060", "NVIDIA GeForce RTX 5080", "NVIDIA GeForce RTX 4090 Laptop GPU", "NVIDIA RTX 3500 Ada Generation Laptop GPU", "NVIDIA RTX 6000 Ada Generation", "NVIDIA RTX PRO 6000 Blackwell", ""})
		EXIGE(!Port::SinDlssFrameGen(si), "%s puede tener DLSS-G", si);
	std::fprintf(stderr, "Extremo a extremo: %d partidas de 40 tandas de cambios (%d avisos por fallos simulados): siempre como un arranque nuevo\n", series, g_avisos);
	if (argc > 3) for (const auto& [k, v]: g_reinicio) { std::fprintf(stderr, "  reinicio: %s", k.c_str()); int n = 0; for (const auto& x: v) if (n++ < 3) std::fprintf(stderr, "  [%s]", x.c_str()); std::fprintf(stderr, "\n"); }
	return 0;
}
} // namespace Port
int main(int argc, char** argv) { return Port::Prueba(argc, argv); }
