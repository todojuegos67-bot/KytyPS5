# OptiScaler with KytyPS5-DSW

**Why it doesn't work out of the box:** when OptiScaler is loaded, it answers Windows' signature check for some of AMD's FSR files with a bare "OK" that doesn't say who signed them. The emulator only loads files signed by AMD, so it turns FSR off: `FSR: ... not signed by AMD, not loaded`. The setup below avoids the files OptiScaler does that for.

Tested on Windows 11 with a Radeon RX 9070 XT, KytyPS5-DSW v20261213 and the OptiScaler v10 nightly of 13 Dec 2026. It's a workaround with a test build of OptiScaler, not an official feature.

## Before you start

- Close the game and the launcher.
- In File Explorer, turn on file name extensions (**View → Show → File name extensions**). Otherwise renaming in step 4 can leave you with `winmm.dll.dll`.
- "The emulator folder" below means the folder with `kyty_emulator.exe` in it.

## 1. Move old AMD FSR files out of the way

In the emulator folder, make a new folder called `backup`. Move these files into it, if they're there:

- `amd_fidelityfx_vk.dll`
- `amd_fidelityfx_upscaler_vk.dll`

Move them, don't delete them, so you can put them back later.

## 2. Download the OptiScaler v10 nightly

From [github.com/optiscaler/OptiScaler-nightly/releases](https://github.com/optiscaler/OptiScaler-nightly/releases), download the `.7z` file of a v10 nightly. The tested one is `OptiScaler_v10.0.0-pre1_20261213_d5d0bb91.7z`.

Use the v10 nightly, not OptiScaler 0.9.5: with 0.9.5 the game stops at start.

## 3. Extract it into the emulator folder

Extract **everything** from the `.7z` into the emulator folder. Windows 11 can open `.7z` files; on Windows 10 use [7-Zip](https://www.7-zip.org/).

You should now see `OptiScaler.dll`, `OptiScaler.ini` and a folder called `OptiScaler` next to `kyty_emulator.exe`.

## 4. Rename `OptiScaler.dll` to `winmm.dll`

Right-click `OptiScaler.dll` → **Rename** → `winmm.dll`.

- Don't use `dxgi.dll`: the emulator never loads that name, so OptiScaler would do nothing.
- Don't run `setup_windows.bat`. Rename by hand.

## 5. Copy two AMD files out of the `OptiScaler` folder

Open the `OptiScaler` folder. **Copy** (don't move) these two files and paste them into the emulator folder, next to `kyty_emulator.exe`:

- `amd_fidelityfx_loader_vk.dll`
- `amd_fidelityfx_framegeneration_vk.dll`

**Leave `amd_fidelityfx_upscaler_vk.dll` inside the `OptiScaler` folder.** If it's next to `kyty_emulator.exe`, FSR turns off.

## 6. Check the emulator folder

Next to `kyty_emulator.exe` you should have:

- `winmm.dll`
- `OptiScaler.ini`
- the `OptiScaler` folder
- `amd_fidelityfx_loader_vk.dll`
- `amd_fidelityfx_framegeneration_vk.dll`

And **not**: `amd_fidelityfx_upscaler_vk.dll`, `amd_fidelityfx_vk.dll`, `OptiScaler.dll`.

## 7. Turn on FSR in the launcher

Open the launcher and set:

- **AMD FSR frame generation:** on
- **Upscaler:** AMD FSR (PS5 Pro path)

Then play.

## 8. Check that it worked

- In the console window, you should see:
  - `FSR: AMD's runtime amd_fidelityfx_loader_vk.dll (FSR SDK 2)`
  - `Frame generation: AMD FSR (2x)`
- In the game, press **Insert** to open OptiScaler's menu and pick the upscaler there.
- The console's upscaling line says `AMD FSR 3.1.6`. That's normal: it's OptiScaler's answer, and the upscaler actually used is the one OptiScaler's menu shows.

## Important: leave OptiScaler's frame generation off

The emulator already does frame generation. **Don't turn on Frame Generation in OptiScaler's menu.** Two frame generators at once crash the game a few seconds after start.

If the game starts crashing after you changed something in OptiScaler's menu, open `OptiScaler.ini` in Notepad and set these two lines, then save:

```
FGInput = auto
FGOutput = auto
```

## If something's wrong

| What you see | What to do |
| --- | --- |
| `... not signed by AMD, not loaded` in the console | `amd_fidelityfx_upscaler_vk.dll` or `amd_fidelityfx_vk.dll` is next to `kyty_emulator.exe`. Move it into `backup` (step 1). |
| `Frame generation: no AMD runtime next to the emulator`, with no "not signed" line before it | One of the two files from step 5 is missing next to `kyty_emulator.exe`. |
| Insert does nothing | OptiScaler isn't loaded. Check the file is named exactly `winmm.dll` (step 4). |
| The game stops at start | Check you're using the v10 nightly (step 2), then OptiScaler's frame generation (above). |
| The launcher doesn't offer AMD FSR frame generation | The two files from step 5 aren't next to `kyty_emulator.exe`. |

Before reporting an emulator bug, try once without OptiScaler (undo below), in case OptiScaler is the cause.

## To undo

Delete these from the emulator folder:

- `winmm.dll`, `OptiScaler.ini` and the `OptiScaler` folder
- `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_framegeneration_vk.dll`
- OptiScaler's other loose files: `setup_windows.bat`, `setup_linux.sh` and the `!! EXTRACT ALL FILES TO GAME FOLDER !!` file

Then move your files back from `backup`.

## Good to know

- The nightly is a test build of OptiScaler. Its `OptiScaler.dll` isn't code-signed, and it checks online for updates when the game starts.
- Without OptiScaler, this setup has no AMD upscaler next to the emulator, so undo it fully (above) to get the emulator's own AMD FSR 4 upscaling back.
