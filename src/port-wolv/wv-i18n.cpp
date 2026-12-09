// Marvel's Wolverine PC port: the menus' strings (wv-i18n.h). Columns: es (the key, as in the code), en.
#include "port-wolv/wv-i18n.h"

#include <cstring>
#include <string>
#include <unordered_map>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace Port::I18n {

const char* const kMenuLanguages[]     = {"es", "en"};
const char* const kMenuLanguageNames[] = {"Espa\xC3\xB1ol", "English"};
const int         kMenuLanguageCount   = 2;

namespace {

int g_lang = 0;

struct Row {
	const char* es;
	const char* en;
};

// clang-format off
const Row kRows[] = {
	{"Requiere el Modo PS5 Pro", "Needs PS5 Pro mode"},
	{"Solo gráficas NVIDIA", "NVIDIA GPUs only"},
	{"Solo con el reescalador NVIDIA DLSS", "Only with the NVIDIA DLSS upscaler"},
	{"Elige un reescalador", "Choose an upscaler"},
	{"Elige una tecnología primero", "Choose a technology first"},
	{"Juego encontrado", "Game found"},
	{"Carpeta del juego sin elegir", "Game folder not chosen"},
	{"CARGANDO", "LOADING"},
	{"Arriba / abajo: elegir   Intro / X: aceptar   Esc / Círculo: cerrar la lista", "Up / down: choose   Enter / Cross: accept   Esc / Circle: close the list"},
	{"(sin elegir)", "(not chosen)"},
	{"Carpeta del juego", "Game folder"},
	{"Carpeta del juego (la que tiene eboot.bin)", "Game folder (the one with eboot.bin)"},
	{"Cerrar el juego", "Close the game"},
	{"Controles", "Controls"},
	{"El altavoz del DualSense.", "The DualSense speaker."},
	{"El idioma de este menú.", "The language of this menu."},
	{"El idioma de la consola: textos y voces del juego.", "The console language: the game's texts and voices."},
	{"El juego usa su modo PS5 Pro (PSSR). Necesario para los reescaladores.", "The game uses its PS5 Pro mode (PSSR). Needed for the upscalers."},
	{"El modelo de DLSS. Automático: el del propio DLSS.", "The DLSS model. Automatic: DLSS's own."},
	{"El tamaño en modo ventana.", "The size in windowed mode."},
	{"Elegir carpeta...", "Choose folder..."},
	{"Elige la carpeta del juego (la que tiene eboot.bin).", "Choose the game folder (the one with eboot.bin)."},
	{"Enciende o apaga la frame generation al momento.", "Turns frame generation on or off right away."},
	{"Esc: saltar la preparación", "Esc: skip the preparation"},
	{"Flechas / cruceta: moverse y cambiar   Q E / L1 R1: pestañas   Intro / X: aceptar   Esc / Círculo / F1: volver", "Arrows / D-pad: move and change   Q E / L1 R1: tabs   Enter / X: accept   Esc / Circle / F1: back"},
	{"Fotogramas mostrados por cada fotograma real.", "Frames shown for each real frame."},
	{"Frame generation", "Frame generation"},
	{"Frame generation ahora (F8)", "Frame generation now (F8)"},
	{"Frecuencia de la consola", "Console refresh rate"},
	{"GUARDAR Y VOLVER", "SAVE AND BACK"},
	{"Genera fotogramas intermedios. En el juego, F8 la enciende y apaga.", "Generates in-between frames. In game, F8 turns it on and off."},
	{"Gráficos", "Graphics"},
	{"Guardado. Se aplica al reiniciar el juego.", "Saved. Applies when the game restarts."},
	{"Idioma", "Language"},
	{"Idioma del juego", "Game language"},
	{"Idioma del menú", "Menu language"},
	{"Ir directo al juego la próxima vez (sin lanzador)", "Go straight to the game next time (no launcher)"},
	{"JUGAR", "PLAY"},
	{"Juego", "Game"},
	{"La frecuencia vblank de la PS5 virtual.", "The virtual PS5's vblank rate."},
	{"La fuerza de la vibración.", "The vibration strength."},
	{"La nitidez del reescalador.", "The upscaler's sharpness."},
	{"La resolución de tele que se le dice al juego.", "The TV resolution the game is told."},
	{"Leyendo la caché de shaders", "Reading the shader cache"},
	{"Modo PS5 Pro", "PS5 Pro mode"},
	{"Modo gráfico", "Graphics mode"},
	{"Multiplicador", "Multiplier"},
	{"Nitidez", "Sharpness"},
	{"OPCIONES", "OPTIONS"},
	{"Oculta el cursor del ratón tras 2 segundos quieto.", "Hides the mouse cursor after 2 idle seconds."},
	{"Ocultar el cursor", "Hide the cursor"},
	{"Pantalla", "Display"},
	{"Pantalla completa", "Fullscreen"},
	{"Para volver al lanzador: borra saltar_lanzador en settings.ini.", "To get the launcher back: remove saltar_lanzador from settings.ini."},
	{"Personalizado", "Custom"},
	{"Preparando pipelines", "Preparing pipelines"},
	{"Preparando shaders", "Preparing shaders"},
	{"Preset de DLSS", "DLSS preset"},
	{"Pulsa otra vez para cerrar (se pierde lo no guardado)", "Press again to close (unsaved progress is lost)"},
	{"Reescalado", "Upscaling"},
	{"Reescalador", "Upscaler"},
	{"Resolución de salida del juego", "Game output resolution"},
	{"SALIR", "QUIT"},
	{"Shaders listos", "Shaders ready"},
	{"Sincronización vertical", "Vertical sync"},
	{"Sustituye al PSSR del juego. Solo con el modo PS5 Pro activado.", "Replaces the game's PSSR. Only with PS5 Pro mode on."},
	{"Sí: sin cortes de imagen, algo más de retraso. Sin límite: el menor retraso, con cortes.", "Yes: no tearing, slightly more latency. Unlimited: lowest latency, with tearing."},
	{"Tamaño de la ventana", "Window size"},
	{"Tecnología", "Technology"},
	{"Ultra: modo PS5 Pro con reescalador. PS5 Calidad: la PS5 normal en 4K. PC de bajos recursos: el juego cree que la tele es 1080p y va a 60 Hz.", "Ultra: PS5 Pro mode with an upscaler. PS5 Quality: the base PS5 at 4K. Low-end PC: the game is told a 1080p TV, at 60 Hz."},
	{"Ventana sin bordes a pantalla completa. F11 o Alt+Intro la cambian en el juego.", "Borderless fullscreen window. F11 or Alt+Enter switch it in game."},
	{"Vibración del mando", "Controller vibration"},
	{"Volumen del altavoz del mando", "Controller speaker volume"},
	{"Volver al juego", "Back to the game"},
	{"solo NVIDIA", "NVIDIA only"},
	{"¿Saltar y jugar ya? Y / Intro / Círculo: sí   N / Cuadrado / Esc: seguir preparando (puede haber tirones hasta que acabe)", "Skip and play now? Y / Enter / Circle: yes   N / Square / Esc: keep preparing (may stutter until it finishes)"},
	{"Automática", "Automatic"},
	{"Automático", "Automatic"},
	{"Desactivada", "Off"},
	{"No (recomendado)", "No (recommended)"},
	{"PC de bajos recursos", "Low-end PC"},
	{"PS5 Calidad", "PS5 Quality"},
	{"PSSR lineal", "Linear PSSR"},
	{"Sin límite (tearing)", "Unlimited (tearing)"},
	{"Sin reescalador (salida del juego)", "No upscaler (game output)"},
	{"Sí", "Yes"},
	{"Ultra (modo PS5 Pro)", "Ultra (PS5 Pro mode)"},
};
// clang-format on

const std::unordered_map<std::string, const char*>& Table() {
	static const std::unordered_map<std::string, const char*> table = [] {
		std::unordered_map<std::string, const char*> t;
		for (const auto& r: kRows) t.emplace(r.es, r.en);
		return t;
	}();
	return table;
}

} // namespace

void SetLanguage(const std::string& id) {
	g_lang = 0;
	for (int i = 0; i < kMenuLanguageCount; i++)
		if (id == kMenuLanguages[i]) g_lang = i;
}

const char* Language() {
	return kMenuLanguages[g_lang];
}

const char* T(const char* es) {
	if (g_lang == 0 || es == nullptr) return es;
	const auto& t  = Table();
	const auto  it = t.find(es);
	return it != t.end() ? it->second : es;
}

std::string DetectWindowsLanguage() {
#if defined(_WIN32)
	return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH ? "es" : "en";
#else
	return "es";
#endif
}

} // namespace Port::I18n
