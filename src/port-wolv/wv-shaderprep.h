#ifndef EMULATOR_SRC_PORT_WOLV_WV_SHADERPREP_H_
#define EMULATOR_SRC_PORT_WOLV_WV_SHADERPREP_H_

// Marvel's Wolverine PC port: the launcher's shader precompile (like the Demon's Souls port's ds-precompile).
// It runs "Wolverine.exe --precompilar" (wv-main.cpp): the same exe, so the GPU driver's pipeline cache it fills is the
// one the game loads (NVIDIA, AMD and Intel key it by the exe and by this PC's GPU and driver: that is why it is made on
// each player's PC, never shipped), at below-normal priority and without a window; Frank does the work as at a game's
// start (shader list from list.hints + the game's files, the ledger's replay, the pipeline recipes, the libraries) and
// writes its progress to precompilar-estado.txt. Started by itself when the launcher opens and something is new for
// this PC (another exe, GPU, driver or game folder), and by Ajustes > Precompilar shaders. JUGAR stops it (what is done
// is saved; the game's own start precompiles the rest with its loading bar).

#include <string>

namespace Port::ShaderPrep {

void Init(const std::string& exe_dir, const std::string& game); // UTF-8; starts it when something is new
void Start(const std::string& game);                            // the button: always (again)
void RequestStop();                                             // JUGAR / Detener: asks it to save and quit
void Stop(unsigned wait_ms);                                    // RequestStop, then waits for it (killed after wait_ms)

struct View {
	bool running = false, ready = false, stopped = false, failed = false;
	int  phase = 0; // 1 game files, 2 shaders, 3 pipelines, 4 libraries
	unsigned done = 0, total = 0;
	float    progress = 0.0f; // 0..1 over the four phases
};
View State(); // reads the status file (at most 4 times a second); call from the launcher's thread

} // namespace Port::ShaderPrep

#endif // EMULATOR_SRC_PORT_WOLV_WV_SHADERPREP_H_
