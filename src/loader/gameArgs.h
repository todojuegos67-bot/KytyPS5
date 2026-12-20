#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>

// Engine console variables for the game's own command-line file: Demon's Souls' defaults (gameArgs.cpp) and
// KYTY_GAME_CONVARS="name=value;name=value" give a read-only open of the PackageCmdLineArgs.txt the game ships a copy
// with a "+name=value" line per entry added (Demon's Souls passes every line of that file to its console at boot),
// so engine settings change without touching the game's files. With the game's super resolution path on
// (loader/demonsSoulsSuperResolution.h), a read of RenderConfig_PS5_Perf.txt gets a copy whose r_Wants4K line asks
// for display mode 5 (WantsTrinity) instead of 3 (WantsHigh).
namespace Loader::GameArgs {
// Traído de todojuegos67-bot/kytyps5 (GPL-2): la velocidad de cámara efectiva con teclado y ratón (0: sin fijar) y si se subió.
int  KbmCameraSpeed();
bool KbmCameraSpeedRaised();

// The host file a read-only open of `real` should open instead (empty: `real` itself).
std::filesystem::path RedirectRead(const std::filesystem::path& real);
// (cine-auto, 20/12) With the super resolution path, RenderConfig_PS5_High (the game's cinematic preset) is read with
// r_Wants4K = WantsTrinity too: the cinematic mode at display mode 5 with the upscaler's 3D instead of display mode 4's
// 3840x2160 native. KYTY_CINE_SR=0: its own WantsSuperHigh (as before).
bool HighConfigToTrinity();
// A stat of `real`: the size of the copy a read would get (nothing: its own).
std::optional<uint64_t> RedirectedSize(const std::filesystem::path& real);

} // namespace Loader::GameArgs
