// (menu-22) Los ajustes que el menu del juego y F1 aplican con el juego en marcha, los dos por aqui: resolucion (salida y 3D),
// reescalador, frame generation, 60 FPS clasico y ritmos fijos, VSync, G-Sync y latencia. Una sola verdad: BuildLaunch, lo
// mismo que hace el lanzador. Al aplicar se calcula el plan de los ajustes nuevos, se compara con el del ultimo aplicado y
// solo se publican (AjusteVivo::Publicar) las variables distintas que el emulador lee en vivo; asi el resultado es el de un
// arranque nuevo con esos ajustes, se venga de donde se venga. Todo en el hilo de presentacion (F1, el menu del juego y
// Presented corren en el). KYTY_MENU_VIVO=0: nada de esto (cada menu hace lo de antes).
namespace Ajuste {

using Plan = std::map<std::string, std::string>;

// Las variables que el emulador vuelve a leer en vivo. Las de las dos primeras listas pasan por el presentador (FG, VSync,
// ritmo); las otras solo se publican.
constexpr const char* kPresentacion[] = {
    "KYTY_FRAMEGEN", "KYTY_FRAMEGEN_BACKEND", "KYTY_FSR3_FG", "KYTY_FSR3_FG_FRAMES", "KYTY_FSR3_MFG", "KYTY_FSR3_DYNAMIC",
    "KYTY_FSR3_HUD_LAYER", "KYTY_DLSSG_DYNAMIC", "KYTY_DLSSG_REFLEX", "KYTY_VRR_CAP_FPS", "KYTY_FLIP_WHEN_READY", "KYTY_VRR",
    "KYTY_VSYNC_LOCK", "KYTY_REFLEX", "KYTY_VIVO_PRESENTAR"};
constexpr const char* kRitmo[] = {
    "KYTY_FRAMEGEN_BASE", "KYTY_FLIP_DECOUPLE", "KYTY_FLIP_FPS", "KYTY_DYN_QUALITY", "KYTY_PAD_LATE_MS", "KYTY_DISPLAYED_WAIT",
    "KYTY_MODO60", "KYTY_LOWLAT", "KYTY_LOWLAT_QUEUE", "KYTY_LOW_LATENCY", "KYTY_ANTI_LAG", "KYTY_FPS_CAP", "KYTY_VIVO_VBLANK"};
constexpr const char* kTamano[] = {"KYTY_RENDER_HEIGHT", "KYTY_OUTPUT_HEIGHT", "KYTY_DISPLAY_HEIGHT", "KYTY_SCREEN_HEIGHT",
                                   "KYTY_GC_BUDGET_CAP_MB", "KYTY_VRAM_TOTAL_MIB", "KYTY_UPSCALE_RATIO"};
constexpr const char* kReescalado[] = {"KYTY_UPSCALER", "KYTY_UPSCALER_INICIO", "KYTY_DLSS_PRESET", "KYTY_FSR4_PRESET", "KYTY_UPSCALE_SHARPNESS"};

bool EnVivo() { return AjusteVivo::Vivo() && !g_start_mode; }

Plan PlanDe(const Settings& s) {
	const LaunchPlan plan = BuildLaunch(s, std::string(), g_rt.pc);
	Plan             out;
	for (const auto& [clave, valor]: plan.env) {
		if (valor.empty()) out.erase(clave); // ("" la quita, como SetEnv)
		else out[clave] = valor;
	}
	for (size_t i = 0; i + 1 < plan.args.size(); ++i) {
		if (plan.args[i] == "--vblank-frequency") out["KYTY_VIVO_VBLANK"] = plan.args[i + 1];
		if (plan.args[i] == "--present-mode") out["KYTY_VIVO_PRESENTAR"] = plan.args[i + 1];
	}
	return out;
}

struct Medida {
	uint64_t vram = 0, ram = 0; // MiB
};
Medida Medir() {
	Medida   m;
	uint64_t uso = 0, presupuesto = 0;
	if (LocalPlatform::QueryVideoMemory(&uso, &presupuesto)) m.vram = uso >> 20u;
	m.ram = LocalPlatform::ProcessMemory().working_set >> 20u;
	return m;
}

// Un cambio aplicado que se sigue hasta que acaba (para volver atras si algo no se pudo, y para su linea [ajuste]).
struct Curso {
	bool                                  hay = false, espera_fg = false, espera_tamano = false, avisado = false;
	int                                   vueltas_tamano = 0;
	uint64_t                              pedido = 0;
	uint32_t                              imagenes = 0;
	uint64_t                              bytes = 0;
	std::string                           que, donde, soltado;
	double                                ms = 0.0;
	Medida                                medida;
	std::chrono::steady_clock::time_point empezo {}, acabo {};
};
Curso    g_curso;
bool     g_listo = false;  // g_aplicado / g_plan son los del arranque o los ultimos aplicados
Settings g_aplicado;
Settings g_firme;          // lo ultimo que se sabe en uso (la FG y el tamano, cada uno al contestar quien lo hace): a donde se vuelve
Plan     g_plan;
uint64_t g_contestado = 0; // (AjusteVivo::Contestado)
// Tras un fallo, si volver a lo de antes tampoco entro (presentacion simple con VSync): unas pocas veces mas, espaciadas.
constexpr int kReintentoFotogramas = 120;
int           g_reintentos = 0, g_reintento_en = 0;

std::string FgNombre(const Settings& s) {
	if (FixedFg(s)) return "AMD " + std::to_string(FgFijaRitmo(s)) + "x2 (Modo Souls)";
	return FrameGenLabel(s.framegen);
}
std::string ResNombre(const std::string& id) {
	for (int i = 0; i < kResModeCount; i++)
		if (id == kResModes[i].id) return kResModes[i].label;
	return id;
}
std::string SalidaNombre(const Settings& s) {
	return std::to_string(OutputHeight(s, g_rt.pc)) + "p";
}
void CopiarFg(Settings* a, const Settings& de) { // los ajustes que decide el presentador
	a->framegen = de.framegen, a->souls_mode = de.souls_mode, a->antilag_mode = de.antilag_mode, a->antilag_dlssg = de.antilag_dlssg;
	a->reflex = de.reflex, a->vsync = de.vsync, a->gsync = de.gsync, a->unlock_fps = de.unlock_fps, a->fps_cap = de.fps_cap;
}
void CopiarTamano(Settings* a, const Settings& de) {
	a->resolution = de.resolution, a->width = de.width, a->height = de.height, a->res = de.res;
	a->ps5_mode = de.ps5_mode, a->render3d = de.render3d, a->fullscreen = de.fullscreen;
}

FgVivo::Motor MotorDe(const Plan& plan) {
	const auto fg = plan.find("KYTY_FRAMEGEN");
	if (fg == plan.end() || std::atoi(fg->second.c_str()) == 0) return FgVivo::Motor::Ninguno;
	const auto backend = plan.find("KYTY_FRAMEGEN_BACKEND");
	return backend != plan.end() && backend->second == "fsr" ? FgVivo::Motor::Ffx : FgVivo::Motor::Dlssg;
}

int Numero(const Plan& plan, const char* clave) {
	const auto it = plan.find(clave);
	return it != plan.end() ? std::atoi(it->second.c_str()) : 0;
}
std::string Texto(const Plan& plan, const char* clave) {
	const auto it = plan.find(clave);
	return it != plan.end() ? it->second : std::string();
}

// Las claves de `lista` distintas entre los dos planes, a `cambios`. Cuantas.
template <size_t N>
int Distintas(const char* const (&lista)[N], const Plan& a, const Plan& b, AjusteVivo::Cambios* cambios) {
	int n = 0;
	for (const char* clave: lista) {
		const auto ia = a.find(clave), ib = b.find(clave);
		const bool ha = ia != a.end(), hb = ib != b.end();
		if (ha == hb && (!ha || ia->second == ib->second)) continue;
		(*cambios)[clave] = hb ? std::optional<std::string>(ib->second) : std::nullopt;
		++n;
	}
	return n;
}

// El nombre de la FG en el panel de metricas (InstallMenu lo pone al arrancar).
void EtiquetaFg(const Settings& s) {
	const bool        fijo = FixedFg(s);
	const std::string fg   = fijo ? std::string("amd-x2") : s.framegen;
	const bool        hay  = fg != "sin-fg" && fg != "clasico-60" && !fg.empty();
	PortLive::fg_label     = !hay ? nullptr
	                         : fijo ? I18n::T(s.souls_mode == "equilibrado" ? "MODO SOULS EQUILIBRADO" : s.souls_mode == "low" ? "MODO SOULS PC LOW PROFILE"
	                                          : s.souls_mode == "ligero-plus" ? "MODO SOULS LIGERO +" : "MODO SOULS LIGERO")
	                                : I18n::T(FrameGenLabel(fg));
	PortLive::fg_plain  = fijo;
	PortLive::fg_vendor = !hay ? 0 : fg.rfind("dlss", 0) == 0 ? 1 : 2;
	PortLive::fg_now    = fg == "amd-x2" || fg == "amd-30x2" || fg == "amd-40x2" || fg == "amd-45x2" ? 2 : fg == "amd-x3" || fg == "amd-120" ? 3 : fg == "amd-x4" ? 4 : 0;
}

// Se cierra el cambio en curso con su linea: `quieto`: 6 s despues de acabar, con lo viejo ya soltado.
void CerrarCurso(bool quieto) {
	auto& c = g_curso;
	if (!c.hay) return;
	namespace RS    = Loader::DemonsSoulsRenderSize;
	const Medida  m = Medir();
	const uint32_t imagenes = RS::g_old_images_freed.load(std::memory_order_relaxed) - c.imagenes;
	const uint64_t bytes    = RS::g_old_bytes_freed.load(std::memory_order_relaxed) - c.bytes;
	std::string    soltado  = c.soltado;
	if (imagenes != 0)
		soltado += (soltado.empty() ? "" : ", ") + std::to_string(imagenes) + " imagenes de los tamanos anteriores (" + std::to_string(bytes >> 20u) + " MiB)";
	std::printf("[ajuste] %s (%s): %.0f ms, VRAM %llu -> %llu MiB, RAM %llu -> %llu MiB (%s), soltado: %s\n", c.que.c_str(), c.donde.c_str(), c.ms,
	            static_cast<unsigned long long>(c.medida.vram), static_cast<unsigned long long>(m.vram), static_cast<unsigned long long>(c.medida.ram),
	            static_cast<unsigned long long>(m.ram), quieto ? "6 s despues" : "seguido de otro cambio", soltado.empty() ? "nada que soltar" : soltado.c_str());
	std::fflush(stdout);
	c = Curso {};
}

void PonerReescalador(const Plan& plan, bool cambia, bool preset) {
	namespace FG = Libs::Graphics::FrameGen;
	if (cambia) {
		const std::string cual = Texto(plan, "KYTY_UPSCALER");
		const bool        juego = Texto(plan, "KYTY_UPSCALER_INICIO") == "nativo" || cual.empty();
		const int         kind  = cual == "dlss" ? 1 : cual == "xess" ? 2 : cual == "fsr" ? 3 : cual == "fsr4" ? 4 : 0;
		(void)Loader::DemonsSoulsSuperResolution::SetGameUpscaler(!juego);
		if (!juego && kind != 0) FG::SetUpscalerLive(kind);
	}
	if (preset) FG::SetDlssPresetLive(Texto(plan, "KYTY_DLSS_PRESET").c_str());
}

// Publica lo distinto entre lo aplicado y `s` y lo deja como aplicado. `pedir`: lo hace el presentador.
struct Hecho {
	int presentacion = 0, ritmo = 0, tamano = 0, reescalado = 0;
};
Hecho Publicar(const Settings& s, Plan plan) {
	Hecho               h;
	AjusteVivo::Cambios cambios;
	h.presentacion = Distintas(kPresentacion, g_plan, plan, &cambios);
	h.ritmo        = Distintas(kRitmo, g_plan, plan, &cambios);
	h.tamano       = Distintas(kTamano, g_plan, plan, &cambios);
	h.reescalado   = Distintas(kReescalado, g_plan, plan, &cambios);
	if (!cambios.empty()) (void)AjusteVivo::Publicar(cambios);
	if (h.reescalado != 0) { // (tambien al volver atras)
		const auto distinto = [&](const char* clave) { return Texto(g_plan, clave) != Texto(plan, clave); };
		PonerReescalador(plan, distinto("KYTY_UPSCALER") || distinto("KYTY_UPSCALER_INICIO"), distinto("KYTY_DLSS_PRESET"));
	}
	g_aplicado = s;
	g_plan     = std::move(plan);
	return h;
}

// La 3D y la salida del plan, pedidas al juego (las toma en su siguiente fotograma). false: no se puede en esta partida.
bool PonerTamano(const Plan& plan, std::string* por_que) {
	namespace RS       = Loader::DemonsSoulsRenderSize;
	const auto salida  = static_cast<uint32_t>(std::max(Numero(plan, "KYTY_OUTPUT_HEIGHT"), 0));
	auto       alto    = static_cast<uint32_t>(std::max(Numero(plan, "KYTY_RENDER_HEIGHT"), 0));
	if (salida == 0 || alto == 0) return true;
	const uint32_t real = std::clamp(salida, 1080u, 2160u); // (la interfaz del juego, de 1080 en adelante)
	alto                = RS::FitSuperResolution(std::min(alto, real), real);
	uint32_t ancho      = 0;
	if (Texto(plan, "KYTY_UPSCALER") == "dlss" && Texto(plan, "KYTY_UPSCALER_INICIO") != "nativo") {
		// (El ancho que da NGX para esa altura, si es la suya: el del juego puede quedar fuera de lo que admite DLSS.)
		uint32_t w = 0, h = 0;
		if (Libs::Graphics::FrameGen::DlssLiveRenderSize(static_cast<double>(real) / alto, &w, &h, TamanoVivo::AnchoDe(real), real) && h == alto) ancho = w;
	}
	if (const char* mal = RS::SetSizeLive(real, alto, ancho); mal != nullptr) {
		*por_que = mal;
		return false;
	}
	// (La nitidez de texturas sigue a la 3D: KYTY_TEXTURE_LOD_BIAS se leyo al arrancar, PortLive::tex_sharp se recalcula.)
	if (PortLive::tex_sharp.load(std::memory_order_relaxed) < 0 && std::getenv("KYTY_TEXTURE_LOD_BIAS") != nullptr)
		PortLive::tex_sharp = g_rt.launched.texture_sharpness == "2" ? 2 : g_rt.launched.texture_sharpness == "1" ? 1 : 0;
	return true;
}

void Aviso(const char* titulo, const std::vector<std::string>& lineas); // (el aviso en pantalla del menu del juego)
void FilasNativas();                                                    // (sus filas, a lo que hay aplicado)

// Los ajustes que quedan tras algo que no se pudo: publicados, guardados y en los menus; y el tamano, si con ellos es otro
// (un Modo Souls que vuelve trae su salida).
void Volver(const Settings& bien) {
	namespace RS     = Loader::DemonsSoulsRenderSize;
	const bool  modo = bien.fullscreen != g_aplicado.fullscreen;
	const Plan  plan = PlanDe(bien);
	std::string por_que;
	(void)Publicar(bien, plan);
	if (modo) (void)Libs::Graphics::WindowRequestFullscreen(bien.fullscreen);
	if (PonerTamano(plan, &por_que) && RS::LiveSizePending()) g_curso.espera_tamano = true;
	(void)AjusteVivo::Pedir(); // (lo que queda, con su VSync y sus topes de VRAM; el presentador pudo quedarse en lo mas simple)
	SaveChanged(true);
	EtiquetaFg(bien);
	FilasNativas();
}

// Lo que han contestado el presentador y el juego: queda firme, o se vuelve a lo ultimo firme (tambien en settings.ini).
void Resolver() {
	namespace RS = Loader::DemonsSoulsRenderSize;
	auto&             c = g_curso;
	AjusteVivo::Final fin;
	const bool        contestado = AjusteVivo::Contestado(g_contestado, &fin);
	if (contestado && fin.hecho) g_reintentos = g_reintento_en = 0;
	if (contestado && !fin.hecho && !c.espera_fg && g_reintentos > 0) g_reintento_en = kReintentoFotogramas;
	if (contestado && c.espera_fg && fin.pedido >= c.pedido) {
		c.espera_fg = false;
		c.soltado   = fin.soltado;
		if (fin.hecho) {
			CopiarFg(&g_firme, g_aplicado);
		} else {
			// El presentador se quedo en lo de antes (o sin FG): los ajustes vuelven con el, tambien los guardados.
			Settings bien = g_aplicado;
			CopiarFg(&bien, g_firme);
			if (fin.sin_fg && MotorDe(PlanDe(bien)) != FgVivo::Motor::Ninguno) bien.framegen = "sin-fg", bien.souls_mode = "ninguno";
			g_reintentos = 5, g_reintento_en = 0;
			CopiarFg(&g_firme, bien);
			CopiarFg(&g_edit, bien);
			Volver(bien);
			c.que += " | NO se pudo (" + fin.motivo + "): " + FgNombre(bien);
			Aviso(I18n::T("No se pudo cambiar"), {fin.motivo, std::string(I18n::T("Se queda")) + ": " + I18n::T(FgNombre(bien).c_str())});
		}
	}
	if (c.espera_tamano && !RS::LiveSizePending()) {
		c.espera_tamano = false;
		if (RS::LiveSizeAsAsked()) {
			CopiarTamano(&g_firme, g_aplicado);
		} else {
			Settings bien = g_aplicado;
			CopiarTamano(&bien, g_firme);
			if (const uint32_t hay = RS::LiveOutputApplied(); ++c.vueltas_tamano > 1 && hay != 0 && hay != static_cast<uint32_t>(std::clamp(OutputHeight(bien, g_rt.pc), 1080, 2160))) { // (ni eso: la salida que el juego tiene de verdad)
				bien.width = static_cast<int>(TamanoVivo::AnchoDe(hay)), bien.height = static_cast<int>(hay);
				bien.resolution = std::to_string(bien.width) + "x" + std::to_string(bien.height);
				bien.render3d = 0, bien.ps5_mode = "personalizado";
			}
			CopiarTamano(&g_edit, bien);
			if (c.vueltas_tamano <= 4) Volver(bien);
			if (!c.espera_tamano) CopiarTamano(&g_firme, bien);
			c.que += " | la resolucion NO se pudo cambiar";
			Aviso(I18n::T("No se pudo cambiar"), {std::string(I18n::T("Resolución")) + ": " + I18n::T("Se queda") + " " + SalidaNombre(bien)});
		}
	}
}

// Aplica g_edit. `donde`: quien lo pide, para el log; `notas`: a donde van los avisos (null: uno propio en pantalla). Devuelve lo que se ha pedido, en palabras ("" si nada cambio).
std::string Aplicar(const char* donde, std::vector<std::string>* notas) {
	if (!EnVivo()) return {};
	if (!g_listo) {
		g_listo    = true;
		g_aplicado = g_rt.launched;
		g_plan     = PlanDe(g_aplicado);
		g_firme    = g_aplicado;
	}
	Resolver(); // (lo de antes ya contestado, antes de pedir otro)
	namespace RS = Loader::DemonsSoulsRenderSize;
	namespace FG = Libs::Graphics::FrameGen;
	const auto avisar = [notas](const char* titulo, const std::vector<std::string>& lineas) {
		if (notas != nullptr) notas->insert(notas->end(), lineas.begin(), lineas.end());
		else Aviso(titulo, lineas);
	};
	Settings quiere = g_edit;
	if (SettingsText(quiere) == SettingsText(g_aplicado)) return {};
	Plan        plan = PlanDe(quiere);
	std::string por_que;
	if (const auto motor = MotorDe(plan); motor != MotorDe(g_plan) && !FG::VivaDisponible(motor, &por_que)) {
		// Ese motor no se puede encender en esta partida: se dice, queda guardado para la proxima y el resto se aplica.
		static std::string dicha; // (una vez por eleccion: sigue guardada, y cada APLICAR pasa por aqui)
		if (std::exchange(dicha, quiere.framegen + quiere.souls_mode) != quiere.framegen + quiere.souls_mode)
			avisar(I18n::T("Frame generation"), {std::string(I18n::T(FrameGenLabel(quiere.framegen))) + ": " + I18n::T("no se puede encender ahora"), I18n::T(por_que.c_str()),
		                                     I18n::T("Queda guardado para la próxima vez que inicies el juego.")});
		std::printf("[ajuste] frame generation %s no disponible en vivo: %s; guardada para el proximo inicio\n", quiere.framegen.c_str(), por_que.c_str());
		CopiarFg(&quiere, g_aplicado);
		plan = PlanDe(quiere);
	}
	const Settings antes      = g_aplicado;
	const Plan     plan_antes = g_plan;
	const Curso    sin_acabar = g_curso; // (lo que aun no han contestado se sigue esperando con este)
	CerrarCurso(false);
	const Medida medida = Medir();
	const auto   ahora  = std::chrono::steady_clock::now();
	const Hecho  h      = Publicar(quiere, plan);

	std::string que;
	const auto  cambio = [&](const std::string& nombre, const std::string& a, const std::string& b) {
        if (a != b) que += (que.empty() ? "" : "; ") + nombre + " " + a + " -> " + b;
	};
	const auto si = [](bool v) { return std::string(v ? "si" : "no"); };
	cambio("frame generation", FgNombre(antes), FgNombre(quiere));
	cambio("resolucion", SalidaNombre(antes), SalidaNombre(quiere));
	cambio("reescalado", ResNombre(antes.res), ResNombre(quiere.res));
	cambio("3D", Texto(plan_antes, "KYTY_RENDER_HEIGHT") + "p", Texto(plan, "KYTY_RENDER_HEIGHT") + "p");
	cambio("modelo DLSS", antes.dlss_preset, quiere.dlss_preset);
	cambio("nitidez", antes.sharpness, quiere.sharpness);
	cambio("VSync", si(antes.vsync), si(quiere.vsync));
	cambio("G-Sync", si(antes.gsync), si(quiere.gsync));
	cambio("anti-lag", antes.antilag_mode + "/" + antes.antilag_dlssg, quiere.antilag_mode + "/" + quiere.antilag_dlssg);
	cambio("pantalla completa", si(antes.fullscreen), si(quiere.fullscreen));

	std::vector<std::string> avisos;
	if (h.tamano != 0 && !PonerTamano(plan, &por_que)) {
		avisos.push_back(std::string(I18n::T("Resolución")) + ": " + I18n::T("se aplicará la próxima vez que inicies el juego") + " (" + por_que + ")");
		std::printf("[ajuste] tamano no aplicado en vivo: %s\n", por_que.c_str());
	}
	if (quiere.fullscreen != antes.fullscreen) {
		(void)Libs::Graphics::WindowRequestFullscreen(quiere.fullscreen);
	} else if (!quiere.fullscreen && (quiere.width != antes.width || quiere.height != antes.height)) {
		(void)Libs::Graphics::WindowRequestSize(static_cast<uint32_t>(quiere.width), static_cast<uint32_t>(quiere.height));
	} else if (quiere.fullscreen && h.tamano != 0 && OutputHeight(quiere, g_rt.pc) <= g_rt.pc.screen_h) {
		// (Arrancado en un modo DSR / VSR por encima del escritorio: el monitor vuelve al del escritorio. Nunca al reves: una
		// salida mayor que el escritorio la reduce el presentador, sin tocar el monitor.)
		(void)Libs::Graphics::WindowRequestFullscreen(true);
	}
	auto& c         = g_curso;
	c.hay           = !que.empty();
	c.que           = que;
	c.donde         = donde;
	c.medida        = medida;
	c.empezo        = ahora;
	c.imagenes      = RS::g_old_images_freed.load(std::memory_order_relaxed);
	c.bytes         = RS::g_old_bytes_freed.load(std::memory_order_relaxed);
	c.espera_tamano = RS::LiveSizePending() || sin_acabar.espera_tamano;
	c.espera_fg     = sin_acabar.espera_fg, c.pedido = sin_acabar.pedido;
	if (h.presentacion + h.ritmo + h.tamano != 0) c.espera_fg = true, c.pedido = AjusteVivo::Pedir();
	if (!c.espera_tamano) CopiarTamano(&g_firme, quiere);
	if (!c.espera_fg) CopiarFg(&g_firme, quiere);
	if (c.hay) {
		std::printf("[ajuste] pedido (%s): %s\n", donde, que.c_str());
		std::fflush(stdout);
	}
	EtiquetaFg(quiere);
	if (!avisos.empty()) avisar(I18n::T("Cambios aplicados"), avisos);
	return que;
}

// Cada fotograma presentado: el cambio en curso acaba, o se deshace si no se pudo.
void Tick() {
	if (!EnVivo()) return;
	auto&      c     = g_curso;
	const auto ahora = std::chrono::steady_clock::now();
	Resolver();
	if (g_reintento_en > 0 && --g_reintento_en == 0 && g_reintentos-- > 0) (void)AjusteVivo::Pedir();
	if (!c.espera_fg && !c.espera_tamano) {
		if (!c.hay) return;
		if (c.acabo == std::chrono::steady_clock::time_point {}) {
			c.acabo = ahora;
			c.ms    = std::chrono::duration<double, std::milli>(ahora - c.empezo).count();
		} else if (ahora - c.acabo > std::chrono::seconds(6)) {
			CerrarCurso(true);
		}
	} else if (!c.avisado && c.espera_tamano && ahora - c.empezo > std::chrono::seconds(3)) {
		c.avisado = true; // (una carga o un video: el juego no dibuja su escena; queda pedido)
		Aviso(I18n::T("Resolución"), {I18n::T("Se aplicará en cuanto el juego termine de cargar.")});
	}
	// DLSS x3 / x4 en una tarjeta que hace menos: Streamline lo dice con la FG ya en marcha.
	if (static int dicho = 0; !c.espera_fg && MotorDe(g_plan) == FgVivo::Motor::Dlssg) {
		const int max = Libs::Graphics::FrameGen::DlssgMaximo(), pedidos = Numero(g_plan, "KYTY_FRAMEGEN");
		if (max > 0 && pedidos > max && dicho != pedidos && g_aplicado.framegen != "dlss-dinamico") {
			dicho = pedidos;
			Aviso(I18n::T("Frame generation"), {std::string(I18n::T("Tu tarjeta llega a DLSS")) + " x" + std::to_string(max + 1)});
		}
	}
}

// Los cambios que ya no necesitan reiniciar, para el "(requiere reinicio)": como los lanzados.
void SinReinicio(const Settings& lanzado, Settings* n) {
	if (!EnVivo()) return;
	n->framegen = lanzado.framegen, n->vsync = lanzado.vsync, n->gsync = lanzado.gsync, n->unlock_fps = lanzado.unlock_fps;
	n->sharpness = lanzado.sharpness, n->dlss_preset = lanzado.dlss_preset, n->antilag_dlssg = lanzado.antilag_dlssg;
	n->fullscreen = lanzado.fullscreen;
	// (AMD Anti-Lag 2 y el Reflex propio piden su extension al dispositivo: solo se encienden al arrancar.)
	if (n->antilag_mode != "amd2" && !(g_rt.pc.amd && (n->antilag_mode == "auto" || n->antilag_mode.empty()))) n->antilag_mode = lanzado.antilag_mode;
	if (n->reflex == "off") n->reflex = lanzado.reflex;
	if (Loader::DemonsSoulsRenderSize::LiveSize())
		n->resolution = lanzado.resolution, n->width = lanzado.width, n->height = lanzado.height, n->res = lanzado.res;
}

} // namespace Ajuste
