// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_LOCAL_PORT_LIVE_H_
#define EMULATOR_SRC_LOCAL_PORT_LIVE_H_

// The "Demon's Souls" PC port build (-DKYTY_DS_PORT=ON, src/port): what its in-game options menu changes while the game
// runs, read by the engine where it already applies these settings. Every value's default means "as launched" (the
// environment switches): an emulator without the port never writes them, so nothing changes for it.

#include <atomic>
#include <cstdint>
#include <cstdio>

union SDL_Event;
struct SDL_Window;

namespace PortLive {

inline std::atomic<float> sharpness {-1.0f};  // KYTY_UPSCALE_SHARPNESS; < 0: the environment's
// (10-28) Ray-traced passes the menu turned off live (bits: 1 RT reflections, 2 Antorchas (RT lights + particles),
// 4 Luz volumetrica, 8 Oclusion ambiental, 16 Luz de antorchas RT, 32 Destellos de lente, 64 Sombras RT); 0: as launched. Only an "off": a pass not launched cannot be turned on without a restart.
inline std::atomic<int>   rt_off {0};
inline std::atomic<int>   fg_generate {0};    // generated frames per real frame (fixed DLSS-G, FSR 3 MFG); 0: as launched
inline std::atomic<bool>  status_es {false}; // (10-27b) the shader progress line in the port's words (the texts below)
// (i18n) Those words in the menu language (set by the port; I18n::T keeps the pointers alive).
inline std::atomic<const char*> status_before {"Antes de jugar: "};
inline std::atomic<const char*> status_shaders {"Preparando shaders"};
inline std::atomic<const char*> status_pipelines {"Preparando pipelines"};
inline std::atomic<const char*> fg_now_word {"ahora"}; // "FG x (ahora x3)"
inline std::atomic<float> fps_cap {0.0f};     // KYTY_FPS_CAP (with KYTY_FLIP_WHEN_READY); 0: as launched
inline std::atomic<int>   rumble {-1};        // KYTY_HAPTIC_RUMBLE; < 0: the environment's
inline std::atomic<float> rumble_gain {0.0f}; // KYTY_HAPTIC_RUMBLE_GAIN; 0: the environment's
inline std::atomic<float> volumen {0.0f};     // [volumen-general] master gain (1 = 100 %); 0: KYTY_VOLUMEN_GENERAL
inline std::atomic<bool>  menu_open {false};
// (menu-nativo-ui) The game's Options entries, live in the emulator: forced anisotropic filtering (< 0: KYTY_FORCE_AF; 0 off;
// 2..16) and the scene-texture LOD bias mode (< 0: KYTY_TEXTURE_LOD_BIAS; 0 off, 1 auto, 2 extra sharp). Read by
// renderer/cache/samplerCache.cpp at each sampler lookup; part of its key, so a change makes new samplers at the next binds.
inline std::atomic<float> force_af {-1.0f};
inline std::atomic<int>   tex_sharp {-1};
// (menu-nativo-ui) Texturas from the game's Options (< 0: KYTY_TEXTURE_REDUCE; 0 Maximo, 1 Alto, 2 Medio, 3 Optimizado,
// 4 Bajo), read by renderer/pipeline/descriptors.cpp's HoldFromBaseLevel at each bind of a large BC texture.
inline std::atomic<int>   tex_reduce {-1};  // the options menu is shown: no frame generation, the game gets no input
// The metrics panel's frame generation line (the port sets the name; the engine the multiplier it runs at now).
inline std::atomic<const char*> fg_label {nullptr}; // null: no line
inline std::atomic<int>         fg_vendor {0};      // 1 NVIDIA (green), 2 AMD (red)
inline std::atomic<const char*> gfx_line {nullptr}; // the graphics options line under it (null: none)
inline std::atomic<int>         fg_now {0};
inline std::atomic<int>         fg_measured {0}; // (10-28) the measured multiplier (shown / real), 0: none
inline std::atomic<bool>        fg_plain {false};   // the label alone (no "FG", no multiplier)         // shown frames per real frame (x2...); 0: unknown

// The port's hooks (null in the emulator): set once by the port's main before the game starts.
struct Hooks {
	void (*window_created)(SDL_Window* window); // after the game window and its icon
	bool (*event)(const SDL_Event& event);      // window thread: true when the event is the menu's (the game skips it)
	void (*presented)();                        // present thread, after each present
	bool (*wants_overlay)();                    // the overlay must be drawn (the menu is open)
	unsigned long long (*revision)();           // changes whenever the menu's picture does
	void (*draw)(float width, float height);    // present thread, between ImGui::NewFrame and Render (input fed first)
	const char* (*title)();                     // the window title (null: the emulator's)
	// (ds-pc-port43) The port's menu itself is shown (not just its Metricas panel): only then may the presenter re-present
	// the last frame on its own to refresh the overlay. Null: wants_overlay is used.
	bool (*menu_active)() = nullptr;
};
inline const Hooks* g_hooks = nullptr;

// (pace15, 12-11) [aplicar-vram]: VRAM del proceso al pulsar APLICAR en el menu y 10 s despues (lo que dejan las
// texturas/vistas/samplers rehechos en vivo). La llamada de APLICAR marca; el tick de 200 ms de la cache mide.
inline std::atomic<int>      aplicar_vram_pend {0}; // 1 = medir "antes" en el proximo tick
inline std::atomic<uint64_t> aplicar_vram_n {0};
inline void MarcarAplicarVram() { aplicar_vram_pend.store(1, std::memory_order_relaxed); }
inline void AplicarVramTick(uint64_t uso) {
	static uint64_t antes = 0, ticks = 0;
	if (aplicar_vram_pend.exchange(0, std::memory_order_relaxed) == 1) { antes = uso, ticks = 50; return; }
	if (ticks == 0 || --ticks != 0) return;
	const uint64_t n = aplicar_vram_n.fetch_add(1, std::memory_order_relaxed) + 1;
	std::printf("[aplicar-vram] APLICAR %llu: antes %llu MiB, despues (10 s) %llu MiB (%+lld MiB)\n", static_cast<unsigned long long>(n),
	            static_cast<unsigned long long>(antes >> 20u), static_cast<unsigned long long>(uso >> 20u),
	            static_cast<long long>(uso >> 20u) - static_cast<long long>(antes >> 20u));
	std::fflush(stdout);
}

} // namespace PortLive

#endif // EMULATOR_SRC_LOCAL_PORT_LIVE_H_
