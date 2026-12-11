// SPDX-License-Identifier: GPL-2.0-or-later
using System;
using System.IO;

namespace KytyLauncher {

// The Experimental page's core reservation: off by default. The weave keeps a processor core for the render thread,
// which keeps the emulator's own threads off it; kyty_core_reserve.exe (tools/core-reserve) keeps every other program
// and Windows' own threads off it too, by moving the core into a CPU partition while the game runs. Only a program
// with administrator rights may do that, so Play passes run-windows.ps1 -ReserveCore, which starts the helper with
// Windows' prompt before the game; the emulator, finding it waiting, tells it the core it kept
// (src/local/core-reserve.h). The helper ends with the game and the core is every program's again. Nothing is
// installed; with the switch off nothing is started. Not in a direct start (from Steam or a shortcut): Windows' prompt
// may find nobody at the keyboard.
static class ReserveCore {
	public enum Gate { Available, Windows, Missing, NeedsWeave, NoCore }

	// The helper, next to the emulator (the package's folder, or _Build\windows of a source tree).
	public static string Helper(string emulatorExe) {
		return Path.Combine(Path.GetDirectoryName(emulatorExe) ?? "", "kyty_core_reserve.exe");
	}

	// Offered where it can work: Windows has CPU partitions (Windows 11 version 24H2 on), the helper is there, the game
	// will weave, and the weave keeps a core there (`keepsCore`: Commands.KeepsCore); otherwise the helper would reserve
	// none.
	public static Gate Check(bool weaveOn, bool keepsCore, string helper) {
		if (!WindowsHasPartitions()) return Gate.Windows;
		if (!File.Exists(helper)) return Gate.Missing;
		if (!weaveOn) return Gate.NeedsWeave;
		return keepsCore ? Gate.Available : Gate.NoCore;
	}

	// The text under the switch: what it does, or why it is not offered here.
	public static string Description(Gate gate) {
		switch (gate) {
			case Gate.Windows: return Strings.T("reserve.windows");
			case Gate.Missing: return Strings.T("reserve.missing");
			case Gate.NeedsWeave: return Strings.T("reserve.needsWeave");
			case Gate.NoCore: return Strings.T("reserve.noCore");
			default: return Strings.T("reserve.desc");
		}
	}

	// Windows 11 version 24H2 is build 26100 (app.manifest names Windows 10 and 11, so Windows gives its own version).
	// The helper checks for the partition calls itself and changes nothing where they are missing. (Not looked up in
	// ntdll.dll by name here: Microsoft Defender's machine-learning verdict flags a launcher that does.)
	static bool WindowsHasPartitions() {
		var version = Environment.OSVersion.Version;
		return Environment.OSVersion.Platform == PlatformID.Win32NT && version.Major >= 10 && version.Build >= 26100;
	}
}

}
