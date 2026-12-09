#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_UPSCALEOPTIONS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_UPSCALEOPTIONS_H_

// Upscalers and frame generation on the PSSR path (wolv-upscalers). Every input comes from the game's own PSSR call
// (renderPssr.cpp: color, depth, motion vectors, exposure, jitter, motion_scale), never from shader hashes. Everything
// off (the defaults) is Frank v0.5.1 as it was.
//
// Options for the port's launcher: name -> values (command-line argument = environment variable, the argument wins).
//
//   --pssr-upscaler <v>          linear | dlss | fsr | xess | fsr4 (with --trinity). fsr = FSR 3.1 (built-in or
//                                 --fsr-folder), xess = Intel XeSS SR (libxess.dll next to the emulator), fsr4 = AMD FSR 4
//                                 INT8/DOT4 (fsr4_shaders/ next to the emulator). Default linear.
//   --upscale-quality <v>        KYTY_UPSCALE_QUALITY = auto | native | quality | balanced | performance | ultraperf
//                                 (native = DLAA / XeSS AA / FSR 4 Native AA). PSSR's render size is the game's: this picks
//                                 the model/preset tuned for it (XeSS quality setting, FSR 4 preset). auto (default): by
//                                 the game's ratio. DLSS keeps --dlss-preset. FSR 4 also reads KYTY_FSR4_PRESET (drs too).
//   --upscale-sharpness <0..1>   KYTY_UPSCALE_SHARPNESS: sharpening after DLSS or XeSS (sharpen.comp), and RCAS strength
//                                 for FSR 4 (KYTY_FSR4_SHARPNESS overrides; FSR 4 default 0.3). Default 0 (off) for DLSS/XeSS.
//   --framegen <n>               KYTY_FRAMEGEN = generated frames per real frame (0 off). dlssg: 1..5 (x2..x6, capped by
//                                 the GPU's numFramesToGenerateMax), fsr: 1..3 (x2..x4). Default 0.
//   --framegen-backend <v>       KYTY_FRAMEGEN_BACKEND = fsr | dlssg. Default fsr (Frank's FSR 3 FG). fsr needs
//                                 --pssr-upscaler fsr (built-in) as before; dlssg works with any PSSR upscaler.
//   --streamline-dir <folder>    KYTY_STREAMLINE_DIR: NVIDIA Streamline runtime (sl.interposer.dll + plugins). Default: a
//                                 "streamline" folder next to the emulator, else _Build/deps/streamline/sdk.
//   Kept from Frank: KYTY_FSR3_FG=1 (FSR 3 FG x2, F8 toggles); KYTY_FSR3_FG_FRAMES is set by KYTY_FRAMEGEN for fsr.
//   Extra (A/B): KYTY_XESS_JITTER_SIGN=-1, KYTY_SR_MV_SIGN=-1, KYTY_FSR4_DIR, KYTY_FSR4_DEPTH_INVERT=0,
//   KYTY_DLSSG_REFLEX=off|low|boost, KYTY_FRAMEGEN_VERBOSE=1.
//
// Option values are read once (the first call), after the command line put them in the environment.
#include <cstdint>

namespace Libs::Graphics::UpscaleOptions {

enum class FrameGenBackend { None, Fsr, Dlssg };
// -1 auto, else 0 native, 1 quality, 2 balanced, 3 performance, 4 ultra performance.
[[nodiscard]] int             Quality();
[[nodiscard]] float           Sharpness(); // 0..1, 0 off (DLSS / XeSS sharpening)
[[nodiscard]] FrameGenBackend Backend();   // None when KYTY_FRAMEGEN is 0 / unset
[[nodiscard]] int             Generated(); // generated frames per real frame (clamped to the backend's maximum)

} // namespace Libs::Graphics::UpscaleOptions

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_UPSCALEOPTIONS_H_
