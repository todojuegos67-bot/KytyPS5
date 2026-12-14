# KytyPS5-DSW

[![Latest release](https://img.shields.io/github/v/release/DevList1454/KytyPS5?label=latest%20release)](https://github.com/DevList1454/KytyPS5/releases/latest)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64%20%7C%20Linux%20x64-0078D4.svg)](#download)
[![License](https://img.shields.io/badge/license-GPL--2.0-blue.svg)](LICENSE)

**Demon's Souls at higher frame rates, out of the box.** KytyPS5-DSW is a fork of
[chenxiao07's KytyPS5](https://github.com/chenxiao07/KytyPS5), the PlayStation 5 emulator tuned for Demon's Souls. It
turns on **the weave**, a faster way of rendering that spreads the emulator's drawing work over several CPU cores.
There is nothing to set: start the game as usual.

| Demon's Souls, fps | chenxiao07 default | **This fork's weave** |
| --- | ---: | ---: |
| Inner Ward, standing | 50.08 | **82.48** |
| Inner Ward, walking | 49.31 | **88.74** |
| A tour of the five worlds, all six stops | 83.59 | **105.18** |

Test system: AMD Ryzen 7 9700X (8 cores, 16 threads), AMD Radeon RX 9070 XT, 32 GB RAM, Windows 11, 2560×1440.

> [!IMPORTANT]
> **This is an unofficial fork.** It is not a release of chenxiao07's KytyPS5, of KytyPS5 or of Kyty. The emulator and
> its Demon's Souls work are theirs: see [Credits](#credits).

## Download

**[The latest release](https://github.com/DevList1454/KytyPS5/releases/latest)**, for Demon's Souls (PS5, PPSA01341),
game versions 01.007.000 and 01.005.000. Its notes have the full test results and what changed.

- **Windows x64:** `KytyPS5-DSW-v<date>.zip`
- **Linux x64:** `KytyPS5-DSW-linux-v<date>.zip`
- **Steam Deck:** none here. Use [chenxiao07's releases](https://github.com/chenxiao07/KytyPS5/releases).

Unzip it and follow the `README.md` inside. Use only a game dump made from your own copy of the game.

Using OptiScaler on Windows? It needs its own setup: see [OptiScaler with KytyPS5-DSW](docs/OPTISCALER.md).

The weave is faster on a processor with 6 or 8 cores (12 or 16 threads). On one with 4 cores it stays off, and the
emulator runs as it did. To turn the weave off yourself, untick "Parallel translation (weave)" on the launcher's
Experimental page.

## Credits

- **[Kyty](https://github.com/InoriRus/Kyty)** by InoriRus: the original emulator.
- **[KytyPS5](https://github.com/KytyPS5/KytyPS5)**: the PlayStation 5 emulator made from it.
- **[chenxiao07's KytyPS5](https://github.com/chenxiao07/KytyPS5)** and [its contributors](#contributors-to-this-fork):
  the fork that made Demon's Souls playable and fast. This fork is built on it.

The license is theirs, unchanged: see [License](#license).

---

# From chenxiao07's KytyPS5

> [!NOTE]
> Everything below this line is the README of [chenxiao07's KytyPS5](https://github.com/chenxiao07/KytyPS5), kept for
> how to build and run the emulator. There, "this fork" and "this branch" mean chenxiao07's. Three things differ here:
>
> - The clone address in the build steps is this fork's.
> - His notes on downloads, the Steam Deck and his test PC are left out: the section above replaces them.
> - The weave is on by default. Turning on mode 4 (`-Set KYTY_SPECULATE=4`) makes the weave stand down for that run
>   ([docs/WEAVE.md](docs/WEAVE.md), section 5).

## Fixes worth cherry-picking

Most of this fork is performance work tied to its own caches, but these three fixes stand on their
own and are useful in other KytyPS5 trees:

**1. Game audio: the game was silent, then positional sounds were nearly inaudible**

- [`f203d0f3`](https://github.com/chenxiao07/KytyPS5/commit/f203d0f3), its audio part only (the commit
  also holds Windows packaging): ATRAC9 streams in a RIFF container required the whole `data` chunk in
  the first stream piece, so every decode returned partial input and the game played no sound besides
  its videos; AudioOut2 object ports are mixed into the main port. Take just its two audio files:
  `git show f203d0f3 -- src/libs/ajm/atrac9_decoder.h src/libs/libAudio2.cpp | git apply`
  (upstream has rewritten its RIFF parsing since, in `e40438f9`: compare before taking that part).
- [`c2b48aeb`](https://github.com/chenxiao07/KytyPS5/commit/c2b48aeb), `git cherry-pick c2b48aeb` after
  the above: the game sends its whole mix as two fifth-order ambisonics scenes on AudioOut2 object
  ports (attribute 8 = 0x40 | ACN, SN3D). Summed into the front pair they cancelled out; they are now
  decoded to stereo from the first order, and 7.1 ports are downmixed on stereo devices without SDL's
  -13.5 dB front level.

**2. Nexus: a ring of blue "?" models** ([`3248e372`](https://github.com/chenxiao07/KytyPS5/commit/3248e372),
`src/libs/libAmpr.cpp` only)

APR file ids were hashes of the guest path. The game resolves all of its ~250K files at start-up, 13
pairs collided, and one file of each pair read the other's bytes: the Nexus arch model failed to load
and the engine drew its default "?" model instead (some LODs, a collision mesh and a texture elsewhere
were affected too). Ids are now assigned one per path. Upstream main (cdb64bfd, 2026-10-06) still hashes.

![The Nexus ceiling before and after 3248e372: the ring of "?" models is gone](docs/images/nexus-question-marks.jpg)

**3. Boletaria 1-1: the brazier's stone pillar and other missing objects**
([`3b351932`](https://github.com/chenxiao07/KytyPS5/commit/3b351932))

Indirect draws name a user SGPR (START_INST_LOC) that the command processor fills with the draw's
start instance, and the shader's instance ID counts from 0. Both were ignored (the ID included
firstInstance), so shaders that index per-object data with that SGPR read stale values: the stone
pillar under the brazier at 1-1, rock faces there, the hall behind the cell windows of the Tower of
Latria. The fix is in the shader recompiler (`Translate.cpp`, the SPIR-V emitter), `shader.cpp/.h`
(the static key), `graphicsRun.cpp` / `hardwareContext.h` (the SGPR per draw) and `vulkanWindow.cpp`
(`shaderDrawParameters`, `drawIndirectFirstInstance`); its `src/local` and `tools` changes only follow
this fork's caches.

![Boletaria 1-1 before and after 3b351932: the brazier floats without its stone pillar before the fix](docs/images/boletaria-pillar.jpg)

# KytyPS5

[![Build KytyPS5 (Windows)](https://img.shields.io/github/actions/workflow/status/KytyPS5/KytyPS5/build.yml?branch=main&event=push&label=Build%20KytyPS5%20%28Windows%29)](https://github.com/KytyPS5/KytyPS5/actions/workflows/build.yml)
[![Build KytyPS5 (Linux)](https://img.shields.io/github/actions/workflow/status/KytyPS5/KytyPS5/build.yml?branch=main&event=push&label=Build%20KytyPS5%20%28Linux%29)](https://github.com/KytyPS5/KytyPS5/actions/workflows/build.yml)
[![Build KytyPS5 (macOS)](https://img.shields.io/github/actions/workflow/status/KytyPS5/KytyPS5/build.yml?branch=main&event=push&label=Build%20KytyPS5%20%28macOS%29)](https://github.com/KytyPS5/KytyPS5/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64%20%7C%20Linux%20x64%20%7C%20macOS%20x86__64-0078D4.svg)](#system-requirements)
[![Status](https://img.shields.io/badge/status-early%20development-orange.svg)](#current-status)
[![License](https://img.shields.io/badge/license-GPL--2.0-blue.svg)](LICENSE)

KytyPS5 is a free and open-source PlayStation 5 emulator written in C++ for Windows and Linux,
with experimental macOS support. It is based on a heavily modified version of
[Kyty](https://github.com/InoriRus/Kyty). The project is in an early stage of development, so
compatibility is limited and behavior may change significantly between builds.

> [!IMPORTANT]
> KytyPS5 is not affiliated with Sony Interactive Entertainment or PlayStation. The project does
> not distribute games or copyrighted system software. Use only game files that you have obtained
> legally.

## Current Status

KytyPS5 can boot 2D games and a selection of 3D games, including titles built with Unreal Engine
4/5, Unity, and custom engines. No external low-level emulation modules are currently required.

Development is focused on compatibility and boot reliability.

Windows is the primary platform and receives the most testing. Linux builds and runs; see
[Building on Linux](#building-on-linux).

macOS support is experimental. The emulator is built for x86-64 and runs on Apple Silicon under
Rosetta 2, with Vulkan provided by MoltenVK. A small number of titles have been verified in-game
on Apple Silicon hardware; see [Building on macOS](#building-on-macos).

Community game test results are available in the
[KytyPS5 Compatibility List](https://kytyps5.github.io/).

## Bugs and Issues

The project is in an early stage, so please be mindful when opening new issues. Expect crashes,
graphical glitches, low compatibility, and poor performance.

## Screenshots

<table align="center">
  <tr>
    <td align="center">
      <strong>Disgaea 6</strong><br>
      <img src="docs/screenshots/ps5-01.png" width="300" alt="Disgaea 6 running in KytyPS5">
    </td>
    <td align="center">
      <strong>Dreaming Sarah</strong><br>
      <img src="docs/screenshots/ps5-03.png" width="300" alt="Dreaming Sarah running in KytyPS5">
    </td>
  </tr>
  <tr>
    <td align="center">
      <strong>Neptunia ReVerse</strong><br>
      <img src="docs/screenshots/ps5-04.png" width="300" alt="Neptunia ReVerse running in KytyPS5">
    </td>
    <td align="center">
      <strong>SILENT HILL: The Short Message</strong><br>
      <img src="docs/screenshots/ps5-05.png" width="300" alt="SILENT HILL: The Short Message running in KytyPS5">
    </td>
  </tr>
  <tr>
    <td align="center">
      <strong>Hellboy</strong><br>
      <img src="docs/screenshots/ps5-02.png" width="300" alt="Hellboy running in KytyPS5">
    </td>
    <td align="center">
      <strong>Paleo Pines</strong><br>
      <img src="docs/screenshots/ps5-06.png" width="300" alt="Paleo Pines running in KytyPS5">
    </td>
  </tr>
</table>

<p align="center"><em>And many more...</em></p>

## Contributing

Testing games and submitting detailed bug reports are useful ways to contribute. Search existing
issues first, then use the **Game Emulation Bug Report** template and attach the complete log file.

Code contributions should be focused, build successfully on the platforms they touch, and include
relevant tests where practical. Windows is the primary target, so a change that alters shared code
should not regress it; changes confined to a platform's own code paths only need to build there. Because KytyPS5 is still evolving quickly, consider opening an issue before
starting a large change.

### Formatting

Set up the clang-format hook after cloning:

```powershell
python -m pip install pre-commit
python -m pre_commit install --install-hooks
```

It formats staged `.cpp`, `.h`, and `.inc` files in `src`.

## Developer Information

The PS5 graphics architecture is based on AMD RDNA 2. Use AMD's
[RDNA 2 Instruction Set Architecture Reference Guide (document 70648)](https://docs.amd.com/v/u/en-US/rdna2-shader-instruction-set-architecture)
as the primary instruction-encoding reference when working on shader decoding and recompilation.

Important areas of the codebase:

- [`src/graphics/shader/recompiler`](src/graphics/shader/recompiler) — instruction decoding,
  intermediate representation, control flow, resource tracking, and SPIR-V emission
- [`src/graphics/guest_gpu`](src/graphics/guest_gpu) — PS5 (Prospero) GPU formats and command processing
- [`src/graphics/host_gpu`](src/graphics/host_gpu) — Vulkan host backend and resource management
- [`tests`](tests) — focused memory, shader, and resource-tracking regression tests

The renderer targets Vulkan 1.3. Keep shader changes aligned with both the RDNA 2 ISA semantics and
the Vulkan/SPIR-V validation rules.

## Building

### System requirements

- Windows 10 version 1803, a current Linux distribution, or macOS on Apple Silicon
- A 64-bit x86 processor (on macOS, an Apple Silicon processor with Rosetta 2)
- A Vulkan 1.3-capable GPU with current drivers (on macOS, Vulkan is provided by the bundled
  MoltenVK)

### Building with build-windows.cmd (Windows)

The shortest way to a Release build of the emulator (without the Qt launcher):

1. Install the tools once:
   - Git: `winget install Git.Git`
   - Visual Studio 2022 or Build Tools 2022 with the **Desktop development with C++** workload (its
     **C++ CMake tools for Windows** component brings CMake and Ninja)
   - LLVM 19 for `clang-cl`: `winget install LLVM.LLVM --version 19.1.7` (19.1.7 is tested; the
     **C++ Clang tools for Windows** component of Visual Studio is used when LLVM is not installed;
     LLVM 23.1.2 crashes compiling `agc.cpp`). Visual Studio 2026's C++ library needs Clang 20 or
     newer (`STL1000: Unexpected compiler version`): with it, use its bundled `clang-cl` (no LLVM in
     `Program Files`) or a newer LLVM.
   - Vulkan SDK, for `glslangValidator`: `winget install KhronosGroup.VulkanSDK`
   - Python 3: `winget install Python.Python.3.12`
2. Clone and build from a new terminal (so that the tools are on `PATH`):

   ```powershell
   git clone --recurse-submodules -b weave-base https://github.com/DevList1454/KytyPS5.git
   cd KytyPS5
   .\build-windows.cmd
   ```

   The script finds Visual Studio, `clang-cl` and the Vulkan SDK, checks out submodules that are
   missing, configures `_Build\windows` the first time (CMake downloads xbyak, zydis, zstd and ZArchive) and builds
   `_Build\windows\kyty_emulator.exe`. Run it again after changes for an incremental build;
   `.\build-windows.cmd all` builds every target.
3. Start a game with its folder (the one with `eboot.bin`; it is remembered in `game-path.txt`):

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\run-windows.ps1 -Game "D:\Games\PPSA01341-app0"
   ```

   The emulator's switches default to the release settings (`src/local/performance-switches.h`;
   `-Set KYTY_NAME=value` changes one); `-DryRun` prints the environment and the command,
   `-Fullscreen`, `-Width`/`-Height` and the others are listed at the top of the script.
   `-Set KYTY_SPECULATE=4` turns on the parallel translation of the game's command buffers (mode 4,
   [docs/PARALLEL-TRANSLATION.md](docs/PARALLEL-TRANSLATION.md)). It needs more memory than mode 0:
   ~3.6 GB more private memory over a long session (a tour of the worlds: 21.1 against 17.5 GB), nearly
   all of it mimalloc's heap (3.2 GiB committed at the first area). On a PC with less than 28 GB of
   RAM it stands down at boot and the run stays in mode 0; the log says so. `KYTY_SPECULATE_RAM_GB`
   moves the threshold (in GiB; 0 lifts the gate). It also stands down on a CPU whose performance cores
   have fewer logical CPUs than its threads (3 render threads, the 4 workers, the async queue's 2: 9),
   e.g. 3 performance cores with efficiency cores beside them; naming the workers' CPUs with
   `KYTY_SPECULATE_CPUS` lifts that check.
   Windows builds replace `operator new`/`delete` for this: mode 4 allocates from mimalloc, mode 0 from
   the CRT heap as before (one relaxed load per allocation decides). mimalloc is linked into every
   Windows build and starts with the process even in mode 0: its loader callbacks run, it reads the
   `MIMALLOC_*` variables, and it adds a callback per thread start and exit.
   A ZArchive of the folder (`-Game D:\Games\PPSA01341-app0.zar`) works too, read without extracting
   it; `.\build-windows.cmd zarchive_tool` builds the packer, `_Build\windows\3rdparty\zarchive.exe
   <folder> <file.zar>`. A path longer than 260 characters stops it ("Failed to open input file"):
   pack from a folder near the drive root, or turn on Windows' long paths
   ([#240](https://github.com/chenxiao07/KytyPS5/issues/240)).

The build is optimized for the CPU it is built on (`-march=native`). For an executable that other
PCs can run, set `KYTY_CMAKE_ARGS=-DKYTY_MARCH=x86-64-v3` before the first configure. The release
package is built that way by [`.github/workflows/build.yml`](.github/workflows/build.yml) when
**Actions > Build KytyPS5 (Windows) > Run workflow** is started or a `v*` tag is pushed, and published as a
release (pushes build nothing). [`.github/workflows/build-linux.yml`](.github/workflows/build-linux.yml)
builds the Linux package the same way (a `v*` tag adds it to that tag's release).

AMD's FSR runtime (frame generation, 2x, any GPU without DLSS frame generation: `run-windows.ps1 -Fsr`, a launcher
checkbox; and with `-Upscaler fsr` FSR 4 upscaling on the Radeon cards AMD lists for it) is built in when AMD FSR SDK
2.4's API headers (MIT) are unpacked into `_Build\deps\fsr-sdk` before configuring, keeping their layout:
`Kits\FidelityFX\api\include`, `Kits\FidelityFX\framegeneration\include` and `Kits\FidelityFX\upscalers\include`. At
run time it needs AMD's signed DLLs next to the emulator: SDK 2.4's `amd_fidelityfx_loader_vk.dll` with
`amd_fidelityfx_framegeneration_vk.dll` and `amd_fidelityfx_upscaler_vk.dll`, or FidelityFX SDK 1.1.4's
`amd_fidelityfx_vk.dll` (FSR 3.1 frame generation only). The release build fetches the headers itself (as
Streamline's); the DLLs are not in the package.

### Build requirements (Windows)

- Git
- CMake 3.12 or newer
- Ninja
- Visual Studio 2022 or Build Tools 2022 with the **Desktop development with C++** workload and
  **C++ Clang tools for Windows** component
- The Vulkan SDK (`glslangValidator`) and Python 3
- Qt 6 for MSVC 2022 64-bit, including Concurrent, Network, and Widgets

The Microsoft C++ compiler (`cl.exe`) is not supported; use `clang-cl`.

Open an **x64 Native Tools Command Prompt for Visual Studio 2022** (or the equivalent Developer
PowerShell), change to the repository root, and initialize the dependencies:

```powershell
git submodule update --init --recursive
```

Configure the project. Replace the Qt path with the version installed on your system:

```powershell
cmake -S . -B _Build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
```

Build the launcher and stage a runnable installation:

```powershell
cmake --build _Build/windows --target launcher
cmake --install _Build/windows --prefix _Build/windows/install
```

The finished application and its runtime dependencies will be placed in
`_Build/windows/install`.

### Building on Linux

`./build-linux.sh` builds the emulator (no Qt launcher) in one step: `./build-linux.sh` builds
`kyty_emulator` and `kyty_launcher`, `./build-linux.sh kyty_shader_precompile` another target. `kyty_launcher`
([`launcher-linux/`](launcher-linux)) is the settings window, the Windows launcher's pages and settings with SDL2 and
Dear ImGui linked in (nothing to install); it starts the game through `run_ds.sh`. It uses `-O3`, ThinLTO and
`-march=x86-64-v3` for an executable other PCs can run (`KYTY_MARCH=native` for this CPU only). The
manual steps below build the Qt launcher as well. `tools/local/dlss-bridge/build-dlss-linux.sh` adds DLSS
(`tools/local/dlss-bridge/README.md`), and `./precompile-linux.sh --game <the game>` makes the static shader cache
as `precompile-windows.ps1` does on Windows (`--help`).

Install the toolchain and the libraries the bundled SDL2 needs. Without the audio, Wayland and
udev development packages SDL2 quietly configures itself without those backends, and the resulting
build has no working sound and no gamepad hotplug:

```bash
sudo apt-get install --no-install-recommends \
  clang lld ninja-build cmake git glslang-tools \
  libgl1-mesa-dev libx11-dev libxcursor-dev libxext-dev libxfixes-dev \
  libxi-dev libxrandr-dev libxss-dev libxkbcommon-dev \
  libasound2-dev libpulse-dev libudev-dev libdbus-1-dev libwayland-dev wayland-protocols
```

Qt 6 (Concurrent, Network, Widgets) is also required — either the distribution packages
(`qt6-base-dev`) or an official Qt installation.

```bash
git submodule update --init --recursive

cmake -S . -B _Build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH="$Qt6_DIR"

cmake --build _Build/linux --target launcher --parallel
cmake --install _Build/linux --prefix _Build/linux/install
```

The install step copies the Qt libraries and plugins next to the binaries, so
`_Build/linux/install` runs without a matching system Qt.

As on Windows, the MSVC compiler is not used; Clang is required. `cl.exe` is rejected at configure
time.

The CMake source root is the repository root.

#### PGO on Linux

`tools/pgo/kyty.profdata` is made by clang-cl and matches almost nothing in a Linux build (MSVC-mangled names), so
Linux has its own: `tools/pgo/kyty-linux.profdata`, which the Linux package is built with
(`KYTY_CMAKE_ARGS=-DKYTY_PGO_USE=$PWD/tools/pgo/kyty-linux.profdata ./build-linux.sh` does the same). It is made with
clang 18 (Ubuntu 24.04's, the CI's compiler): clang 18 can't read a profile written by a newer `llvm-profdata`, and a
newer clang may match it less well. Like the Windows profile, it goes stale as the code changes: retrain it before
releases. Use fresh build directories: `KYTY_CMAKE_ARGS` only applies to the first configure.

To make one (with clang 18 for the shipped profile):

1. An instrumented build: `KYTY_BUILD_DIR=_Build/linux-pgogen KYTY_CMAKE_ARGS=-DKYTY_PGO_GENERATE=ON ./build-linux.sh`
2. Play with it for 10-15 minutes (it runs slower). The emulator exits without writing a profile, so write it with
   the live command `pgo <file>`: start the emulator with `KYTY_LIVE_FILE=<command file>` and put
   `id <n>` and `pgo /absolute/path/kyty.profraw` on two lines in that file, with a new `id` each time. The counters
   add up, so the last write has the whole session. Don't give `KYTY_LIVE_FILE` to `run_ds.sh`: its stutter capture
   writes to the same file. Set it in a small wrapper script passed as `KYTY_BIN` instead.
3. Merge and build: `llvm-profdata merge -o kyty-linux.profdata *.profraw`, then
   `KYTY_BUILD_DIR=_Build/linux-pgo KYTY_CMAKE_ARGS=-DKYTY_PGO_USE=$PWD/kyty-linux.profdata ./build-linux.sh`

The shipped profile was made without playing, by [kyty-bench-linux](https://gist.github.com/the2ndday/5a3f2681a7f61081faee483f47c42b5c)'s
`train` command: 8 scenes (1-1 twice, 1-2, the Nexus, 2-1, 3-1, 4-1, 5-1), each a launch warped to a spawn point
with 3 minutes of walking, camera turns and fights, then `pgo`.

### Building on macOS

macOS builds target x86-64 and run under Rosetta 2 on Apple Silicon, so the PS5's x86-64 game
code executes through the same translation layer as the emulator itself. Prebuilt archives are
attached to releases; the steps below are for building from source.

Requirements:

- An Apple Silicon Mac with Rosetta 2 installed (`softwareupdate --install-rosetta`)
- Xcode (or the Command Line Tools)
- Homebrew packages: `brew install cmake ninja glslang`
- Qt 6 (Concurrent, Network, Widgets) with x86-64 support. The official Qt installation is
  universal and works; Homebrew's Qt is arm64-only and will not link

```bash
git submodule update --init --recursive

cmake -S . -B _Build/macos -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH="$Qt6_DIR"

cmake --build _Build/macos --target launcher --parallel
cmake --install _Build/macos --prefix _Build/macos/install
```

The build re-signs `kyty_emulator` with the JIT entitlements it needs to execute translated
guest code; no manual signing step is required. When the launcher is built, the install
also produces `_Build/macos/install/KytyPS5.app` — double-click to launch the GUI.
A flat `kyty_emulator` is kept for CLI usage.

Vulkan comes from MoltenVK. Download `MoltenVK-macos.tar` from the
[MoltenVK releases](https://github.com/KhronosGroup/MoltenVK/releases), then copy
`MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib` next to the flat `kyty_emulator`
(and, for the bundle, into `KytyPS5.app/Contents/Frameworks/`) and ad-hoc sign it:

```bash
codesign --force --sign - _Build/macos/install/libMoltenVK.dylib
# For the bundle (if present):
codesign --force --sign - _Build/macos/install/KytyPS5.app/Contents/Frameworks/libMoltenVK.dylib
codesign --force --sign - _Build/macos/install/KytyPS5.app
```

Release archives already include a signed `libMoltenVK.dylib` (both flat and inside the bundle).

### Regression tests

Build every regression executable and run the registered tests with:

```powershell
cmake --build _Build/windows --target kyty_tests
ctest --test-dir _Build/windows --output-on-failure
```

Use `_Build/linux` instead of `_Build/windows` for a Linux build.

### Visual Studio Code

A ready-made Visual Studio Code setup is included in [`.vscode`](.vscode). It configures CMake
Tools to build the project with Ninja and `clang-cl` and provides launch profiles for both
`launcher.exe` and `kyty_emulator.exe`. It is Windows-only: VS Code settings cannot select a
compiler per platform, so on Linux configure from the command line as shown above.

Before using it:

1. Install the **CMake Tools** and **C/C++** extensions in Visual Studio Code.
2. Update `CMAKE_PREFIX_PATH` in [`.vscode/settings.json`](.vscode/settings.json) to point to your
   Qt 6 MSVC installation.
3. Update the `--game` path in [`.vscode/launch.json`](.vscode/launch.json) for the
   **Debug kyty_emulator** profile.
4. Open the repository in an x64 Visual Studio developer environment, configure the CMake project,
   and select a launch profile from **Run and Debug**.

## Running

Update your graphics driver before reporting rendering problems.

To use the graphical launcher:

```powershell
.\_Build\windows\install\launcher.exe
```

```bash
./_Build/linux/install/launcher
```

```bash
open _Build/macos/install/KytyPS5.app  # or double-click in Finder
```

On first launch, add one or more game folders in the global settings. The launcher searches those
folders recursively for game directories containing `eboot.bin`. Select a detected game and run it
from the game list.

The emulator can also be started directly with a legally obtained game directory or ELF file:

```powershell
.\_Build\windows\install\kyty_emulator.exe --game "D:\Games\ExampleGame"
```

```bash
./_Build/linux/install/kyty_emulator --game "/games/ExampleGame"
```

On macOS, the adjacent flat or app-bundled `libMoltenVK.dylib` is found automatically; no
environment variable is required:

```bash
./_Build/macos/install/kyty_emulator --game "/games/ExampleGame"
```

To override the Vulkan loader, set `SDL_VULKAN_LIBRARY`:

```bash
SDL_VULKAN_LIBRARY=/path/to/libMoltenVK.dylib ./kyty_emulator --game "/games/ExampleGame"
```

Run `kyty_emulator --help` to see the available graphics, logging, validation, profiling, and
debugging options.

### FSR 4 on Linux (AMD Radeon, experimental)

On Linux the emulator's FSR upscaler is FSR 3, built in. FSR 4 (FSR Upscaling 4.1.2, which AMD's FSR SDK 2.4 brought to
Vulkan, with an INT8 model for the RX 6000 series) is only shipped as signed Windows DLLs, so it is run natively by
[ffx-vk-linux](https://github.com/DuIslingr/ffx-vk-linux) (MIT: a small PE loader, no Wine). The DLLs are yours to
supply: AMD's licence allows redistribution in binary form only, so nothing of AMD's is in this repository or its
packages.

1. `./get-fsr4-linux.sh` checks out and builds ffx-vk-linux under `_Build/deps` and puts `libffx_vk_linux.so` in
   `_Build/linux/fsr4` (it needs the development packages of Vulkan, OpenSSL, libdrm with libdrm_amdgpu and
   SPIRV-Tools; the top of the script lists them).
2. Copy into the same `fsr4` folder `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` (FSR SDK 2.4,
   `Kits/FidelityFX/signedbin`) and `amdvkffx64.dll` (from AMD's Windows Adrenalin driver, which carries the FSR 4 model).
3. Build the emulator again (`./build-linux.sh`; CMake finds `_Build/deps/ffx-vk-linux` and says "FSR 4 on Linux:
   ffx-vk-linux headers found").
4. Choose **FSR 4** as the upscaler in the launcher, or run with `KYTY_UPSCALER=fsr KYTY_FSR4=1`.

`get-fsr4-linux.sh` builds one fixed ffx-vk-linux commit (`PINNED_REF` in the script: the one the OpenSSL 4 patch in
`tools/local/fsr4/` was made against and that was built with the emulator), so what is built does not change under you;
`FFX_VK_LINUX_REF=<commit, tag or branch>` tries another one (untested, and the patch may not apply). The release
packages are built without ffx-vk-linux, so FSR 4 needs a build from source: with `KYTY_FSR4` set they say "FSR 4: this
build was made without ffx-vk-linux ..." and use FSR 3.

The log says which one runs ("Super resolution: AMD FSR 4 ..."). When FSR 4 cannot start (library or DLLs missing, a GPU
the DLLs do not take, a failed context) it says why and FSR 3 built in takes over. `KYTY_FSR4_DIR` names another folder
for the library and the DLLs. `KYTY_FSR_DEBUG=1` adds AMD's own messages. ffx-vk-linux was tested on an RX 7900 XTX with
Mesa RADV (SDK 2.4.0, Adrenalin 26.10.1) and is itself marked experimental: other Radeon generations, including RDNA 2,
are untested there. With `KYTY_FSR4=1` the Vulkan device also enables float16/int8 arithmetic, the integer dot product,
storage-image reads without a format and compute shader derivatives where the GPU has them, which a device made without
the variable does not.

### AI Use

AI tools may be used for research, reverse engineering, and development assistance. Contributors
must fully understand, review, and test all code they submit and remain responsible for its
correctness. Repository communication, including pull-request descriptions, code comments, and
issue comments, must come from the human contributor rather than an autonomous AI agent.

Pull requests that include AI-assisted or AI-generated work should disclose the scope of the AI
involvement and describe the human review and testing performed before submission. Unverified or
untested generated changes may be closed without review.

## License

KytyPS5 is licensed under the [GNU General Public License version 2](LICENSE)
(`GPL-2.0-only`).

This project is based on the original [Kyty](https://github.com/InoriRus/Kyty), which was released
under the MIT License. Kyty's original copyright and license notice are preserved in
[`LICENSES/Kyty-MIT.txt`](LICENSES/Kyty-MIT.txt). Third-party components remain subject to the
licenses included with those components.

## Special Thanks

- [InoriRus/Kyty](https://github.com/InoriRus/Kyty) — KytyPS5 is based on a heavily modified version
  of the original Kyty project.
- [shadps4-emu/shadPS4](https://github.com/shadps4-emu/shadPS4) — reference for memory-model
  understanding and the AVPlayer implementation.

## Contributors to this fork

Code from these contributors is part of this branch. Thank you!

- [@nerdjb](https://github.com/nerdjb): the Linux port fixes, the `int 0x41` skip on Linux, Linux packaging
  (`build-linux.sh`, the Linux workflow), the live-budget texture collector and `run_ds.sh`
  ([#3](https://github.com/chenxiao07/KytyPS5/pull/3); its commits carry the author name "CachyOS", mapped in `.mailmap`).
- [@Myoko](https://github.com/Myoko): DualSense haptics and a resizable window ([#18](https://github.com/chenxiao07/KytyPS5/pull/18)),
  add-on content ([#25](https://github.com/chenxiao07/KytyPS5/pull/25)), CJK text in the save dialogs
  ([#75](https://github.com/chenxiao07/KytyPS5/pull/75)), license-only add-ons and checked add-on ids
  ([#104](https://github.com/chenxiao07/KytyPS5/pull/104)).
- [@todojuegos67-bot](https://github.com/todojuegos67-bot): wave OR in pixel shaders, the water in Demon's Souls
  ([#19](https://github.com/chenxiao07/KytyPS5/pull/19)).
- [@MikeSee0](https://github.com/MikeSee0): Windows build tool selection ([#39](https://github.com/chenxiao07/KytyPS5/pull/39)).
- [@iSamigor](https://github.com/iSamigor): AMD pipeline cache keys and unwritten color targets
  ([#41](https://github.com/chenxiao07/KytyPS5/pull/41)), AMD FSR 3.1 frame generation and the volumes' variants of
  recorded compute shaders in the precompile ([#96](https://github.com/chenxiao07/KytyPS5/pull/96)).
- [@Vorshim92](https://github.com/Vorshim92): GPU buffers back in video memory ([#44](https://github.com/chenxiao07/KytyPS5/pull/44)),
  HUD-less frame generation ([#72](https://github.com/chenxiao07/KytyPS5/pull/72)), save bookkeeping after a power cut
  ([#74](https://github.com/chenxiao07/KytyPS5/pull/74)).
- [@Sandermand](https://github.com/Sandermand): AudioOut2 catch-up ([#68](https://github.com/chenxiao07/KytyPS5/pull/68)).
- [@intellq](https://github.com/intellq): Demon's Souls' own 1080p output ([#103](https://github.com/chenxiao07/KytyPS5/pull/103)).
