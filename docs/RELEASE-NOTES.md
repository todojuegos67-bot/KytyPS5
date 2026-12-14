# KytyPS5-DSW

**Higher frame rates, out of the box.** This build turns on **the weave**, a faster way of rendering that spreads the emulator's drawing work over several CPU cores. There is nothing to set: start the game as usual.

**Downloads**, both built from `29b726bd` for Demon's Souls (PPSA01341, versions 01.007.000 and 01.005.000):

- **Windows x64:** `KytyPS5-DSW-v20261213.zip`. Unzip it and double-click `KytyLauncher.exe` (or `run.cmd`).
- **Linux x64:** `KytyPS5-DSW-linux-v20261213.zip`. Unzip it and run `./kyty_launcher` (the settings window), or `./run_ds.sh` with `KYTY_GAME` set to the game.

The `README.md` inside each explains the rest.

| Demon's Souls, fps | Weave off | **The weave** |
| --- | ---: | ---: |
| A tour of the five worlds, all six stops | 83.59 | **105.18** |
| Inner Ward, standing | 50.08 | **82.48** |
| Inner Ward, walking | 49.31 | **88.74** |

Your saves and your precompiled shaders stay valid.

---

## Will it run on my PC?

The weave turns itself on when your PC has **10 or more logical CPUs** on its performance cores. There is no memory check: it turns on whatever your RAM, and uses about 550 MB more memory than with the weave off.

With fewer CPUs, nothing breaks: the emulator runs as it did, and the log says why the weave stayed off.

Both downloads need a processor with AVX2 (Intel Core 4th generation, AMD Ryzen or later), as before. There is no Steam Deck download: on the Deck, use [chenxiao07's releases](https://github.com/chenxiao07/KytyPS5/releases).

---

## What's new

- **The weave is on by default**, and much faster than the experimental version in the last release. The picture is the same as without it.
- **Launcher, Experimental page: "Parallel translation (weave)".** Ticked by default. Untick it to go back to the old rendering.
- **Launcher, Experimental page: "Reserve the render thread's core"** (Windows 11 24H2 or later, off by default). Keeps other programs off the CPU core the render thread uses while the game runs. Windows asks for administrator rights at each start. Not available when starting from Steam or a shortcut.
- **Linux:** with the weave on, faster memory tracking (userfaultfd), and the upload thread on a CPU of its own on 12 or more logical CPUs. Both automatic.
- **Linux:** the build's optimization profile is now trained with the weave on. In our Inner Ward test under Linux, walking went from 76.5 to 80.4 fps; standing was level.
- **Fixed:** the Windows launcher no longer uses WMI to start the Big Picture focus helper.
- **Fixed (Linux):** a weave that fails to start gives back the CPU set aside for the upload thread.

---

## If something looks wrong

1. **Turn the weave off.** In the launcher, untick "Parallel translation (weave)" on the Experimental page. From the command line, add `-Set KYTY_WEAVE=0`.
2. **Check the log.** A line starting `Weave: on` means it is running. Any other `Weave:` line gives the reason it stayed off.

---

## Test results

**Test system:** AMD Ryzen 7 9700X (8 cores, 16 threads), AMD Radeon RX 9070 XT, 32 GB RAM, Windows 11, 2560×1440.

### A tour of the worlds

Standing at one spot in each of the five worlds. Mode 4 is the last release's experimental parallel translation.

| Stop | Weave off | Mode 4 | **The weave** |
| --- | ---: | ---: | ---: |
| 2-1 Stonefang Tunnel | 105.23 | 105.46 | **119.85** (at the cap) |
| 3-1 Tower of Latria | 73.23 | 84.31 | **103.92** |
| 4-1 Shrine of Storms | 80.46 | 87.92 | **107.38** |
| 5-1 Valley of Defilement | 102.00 | 101.15 | **119.61** (at the cap) |
| 1-1 Boletarian Palace | 70.08 | 81.31 | **94.54** |
| **Average, all six stops** | 83.59 | 88.94 | **105.18** |
| Slowest 1% of frames, all six stops | 70.8 | 75.4 | **87.7** |

The average also counts an earlier visit to 1-1. At 2-1 and 5-1 the weave reached the 120 fps cap.

### The Inner Ward

We test in the Inner Ward of Boletarian Palace because it is the heaviest part of the game: about 13,700 draws a frame, three times as many as at the start of the palace. Each test stands at the spawn, then walks to the stairs.

| Inner Ward | Weave off | **The weave** |
| --- | ---: | ---: |
| Standing, fps | 50.08 | **82.48** |
| Standing, slowest 1% of frames | 41.62 | **69.07** |
| Walking, fps | 49.31 | **88.74** |
| Walking, slowest 1% of frames | 35.64 | **52.59** |

The weave's built-in self-checks found no difference from the old rendering.

---

# What was improved

Against the experimental weave of the last release, the pieces below together took the start of Boletarian Palace from 88.35 to 97.20 fps and the Tower of Latria from 98.38 to 111.93 fps.

**How the weave works.** A reader thread cuts the game's stream of draws into batches. Up to eight worker threads translate them ahead of time. The render thread then drops each worker's finished run into place, in order, once it has checked that nothing the worker relied on has changed. A draw a worker couldn't do safely goes back to the render thread, the slow path.

### The render thread does less for each batch

- **Setup remembered:** images already set up aren't set up again for a worker's run. `KYTY_WEAVE_TURN_NOTES`
- **Bookkeeping cut:** one mark per buffer, one lookup per memory region, and ready-made lists from the worker in place of searches. `KYTY_WEAVE_TURN_CUTS`, `KYTY_WEAVE_TOUCH_ONCE`, `KYTY_WEAVE_REGION_EPOCHS`
- **A shortlist:** the worker lists only the draws where images need setting up, and the render thread skips the rest. `KYTY_WEAVE_TURN_LISTS`
- **Longer runs:** a run is cut every 1024 draws instead of every 64, so its fixed cost is paid less often. Always on.

### The workers finish sooner

- **Faster comparison:** graphics settings are compared in fixed-size blocks, with no library call. `KYTY_WEAVE_LOG_BLOCKS`
- **Reads kept by page:** a worker files the memory it reads by page as it goes. `KYTY_WEAVE_PAGE_CHAINS`
- **A leaner finish:** duplicates removed before sorting; a draw's fingerprint recomputed only when its state changed. `KYTY_WEAVE_LEAN_MAKE`

### Fewer draws fall back to the slow path

- **Fresh memory accepted:** a worker keeps a draw whose buffer the game just wrote, and the buffer is uploaded before the run goes in. `KYTY_WEAVE_KEEP_DIRTY`
- **Hot data left alone:** memory the game rewrites every frame is left open for 128 frames at a time, instead of being re-protected and re-uploaded after every write. `KYTY_HOT_CONSTANTS`
- **Arguments uploaded early:** after some level loads, workers handed back hundreds of draws a frame because their arguments weren't uploaded yet. Now they are uploaded first. `KYTY_ARGS_UPLOAD`
- **Indirect draws on the fast path:** a kind of draw that always took the slow path now takes the fast one. `KYTY_WEAVE_DRAW_INDIRECT`

### Fewer slow frames

- **Setup agreed up front:** the render thread sets up all the images a run uses once, before its first draw. `KYTY_WEAVE_CONTRACT`
- **Secondary command buffers:** a worker records its run into a command buffer of its own, run in place instead of replayed command by command. Needs `VK_KHR_maintenance7`. **Off by default:** `-Set KYTY_WEAVE_SECONDARIES=1` turns it on.

### The game waits less for the graphics card

- **Results copied ahead:** results the game reads back are copied as soon as they're written, so they're ready when it asks. `KYTY_RESULT_SNAPSHOTS`
- **Game threads help themselves:** when a copy is ready, the game thread takes it without waiting for the render thread. `KYTY_SELF_SERVE`

Every switch here but `KYTY_WEAVE_SECONDARIES` is on while the weave runs. To turn one off for testing, add `-Set <switch>=0`. `docs/WEAVE.md` explains the weave in full.
