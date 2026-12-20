// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_PORT_DS_PRECOMPILE_CAUSA_H_
#define EMULATOR_SRC_PORT_DS_PRECOMPILE_CAUSA_H_

// (precomp-causa) Why a kyty_shader_precompile.exe run failed, from its exit code and its log (logs\<stamp>-precompile\
// <name>.out.log), in plain words for the launcher: what happened and what to do. Users only saw "Falló un trozo de la
// preparación de shaders (shard0of512-seeds)", a code that told them nothing (12/2026: the release's zip came without
// tools\local\static-precompile, so no seed file was ever made and every shard said "Shader seeds: cannot read").
// No Windows here: the battery (tools/local/pruebas-primer-arranque) runs it on Linux with the same texts.
//
// The texts are the Spanish keys of ds-i18n.cpp (the port's 6 languages); the battery checks each one has its row.

#include <cstdint>
#include <string>
#include <string_view>

namespace Port::PrecompileCausa {

enum class Causa {
	Ninguna,       // exit 0
	Detenido,      // stopped by the player (RunOne -1)
	NoArranca,     // CreateProcess failed (antivirus, blocked file)
	FaltaDll,      // 0xC0000135 / 0xC0000139 / 0xC000007B: a DLL (the VC++ runtime) missing or of another kind
	OtraVersion,   // exit 2 with its usage: a program of another build (or a bad command line)
	Semillas,      // "Shader seeds: cannot read": the seed file missing or damaged
	EstadosPase,   // --make-seeds without pass-states.json (an older program without the copy inside it)
	CarpetaJuego,  // no param.json / eboot.bin in the game folder, or the game's files unreadable
	SinVulkan,     // "no Vulkan device": no GPU with Vulkan 1.3 and what the precompile needs
	SinEscritura,  // the port's folder cannot be written (Archivos de programa, OneDrive, controlled folder access)
	DiscoLleno,    // no space left on the port's drive
	Memoria,       // out of RAM / commit / VRAM
	DriverCaido,   // a crash or a lost device inside the driver
	Desconocida,   // anything else: the log says it
};

inline bool Contiene(std::string_view text, std::string_view what) {
	if (what.empty() || text.size() < what.size()) return false;
	for (size_t i = 0; i + what.size() <= text.size(); i++) {
		bool same = true;
		for (size_t k = 0; k < what.size() && same; k++) {
			char a = text[i + k], b = what[k];
			if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
			if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
			same = a == b;
		}
		if (same) return true;
	}
	return false;
}

// A line "no <game>\sce_sys\param.json" (shader-precompile.cpp: the game folder has none).
inline bool LineaNoParam(std::string_view log) {
	size_t at = 0;
	while (at < log.size()) {
		size_t end = log.find('\n', at);
		if (end == std::string_view::npos) end = log.size();
		const std::string_view line = log.substr(at, end - at);
		if (line.size() > 3 && line.substr(0, 3) == "no " && Contiene(line, "param.json")) return true;
		at = end + 1;
	}
	return false;
}

// code: the process' exit code as Windows gives it (DWORD); started: CreateProcess worked; stopped: the player stopped it.
inline Causa Clasificar(uint32_t code, bool started, bool stopped, std::string_view log) {
	if (stopped) return Causa::Detenido;
	if (!started) return Causa::NoArranca;
	if (code == 0) return Causa::Ninguna;
	if (code == 0xC0000135u || code == 0xC0000139u || code == 0xC000007Bu || code == 0xC0000142u) return Causa::FaltaDll;
	// Its own words first (the log names the cause better than a code).
	if (Contiene(log, "Shader seeds: cannot read")) return Causa::Semillas;
	if (Contiene(log, "no tools/local/static-precompile/pass-states.json")) return Causa::EstadosPase;
	if (Contiene(log, "no Vulkan device")) return Causa::SinVulkan;
	if (Contiene(log, "There is not enough space") || Contiene(log, "No space left") || Contiene(log, "espacio suficiente") ||
	    Contiene(log, "disk full") || Contiene(log, "ERROR_DISK_FULL"))
		return Causa::DiscoLleno;
	if (Contiene(log, "Access is denied") || Contiene(log, "Acceso denegado") || Contiene(log, "Permission denied") ||
	    Contiene(log, "cannot write") || Contiene(log, "cannot create") || Contiene(log, "read-only file system"))
		return Causa::SinEscritura;
	// (Not "out of memory" alone: "Shader plans: N out of memory" is a normal line, plans paged out.)
	if (Contiene(log, "nearly out of memory") || Contiene(log, "not enough memory") || Contiene(log, "bad_alloc") || Contiene(log, "OutOfHostMemory") ||
	    Contiene(log, "OutOfDeviceMemory") || Contiene(log, "ERROR_OUT_OF_HOST_MEMORY") ||
	    Contiene(log, "ERROR_OUT_OF_DEVICE_MEMORY") || code == 0xC0000017u || code == 0xC00000FDu)
		return Causa::Memoria;
	if (Contiene(log, "no game (eboot.bin") || LineaNoParam(log) ||
	    Contiene(log, "no shader bundles") || Contiene(log, "--game must point"))
		return Causa::CarpetaJuego;
	if (code == 2 && Contiene(log, "usage: kyty_shader_precompile")) return Causa::OtraVersion;
	if (Contiene(log, "--- Precompile crash ---") || Contiene(log, "DeviceLost") || Contiene(log, "device lost") ||
	    code == 0xC0000005u || code == 0xC0000409u || code == 0xC000001Du || code == 0xC0000374u || code == 0xC0000096u)
		return Causa::DriverCaido;
	return Causa::Desconocida;
}

// The Spanish key (ds-i18n.cpp) of what happened and what to do; nullptr for Ninguna / Detenido.
inline const char* Texto(Causa c) {
	switch (c) {
		case Causa::Ninguna:
		case Causa::Detenido: return nullptr;
		case Causa::NoArranca:
			return "Windows no deja arrancar kyty_shader_precompile.exe (suele ser el antivirus). Añade la carpeta del port a las "
			       "exclusiones del antivirus y vuelve a pulsar Preparar shaders.";
		case Causa::FaltaDll:
			return "A kyty_shader_precompile.exe le falta un archivo de Windows. Instala Microsoft Visual C++ Redistributable "
			       "2015-2022 (x64) y descarga otra vez el zip completo de la release.";
		case Causa::OtraVersion:
			return "kyty_shader_precompile.exe es de otra versión del port (no coincide con este Demon's Souls.exe). Descarga otra "
			       "vez el zip completo de la release y usa el que trae; no uses el de otra versión.";
		case Causa::Semillas:
			return "La lista de shaders del juego falta o está dañada. Vuelve a pulsar Preparar shaders: se rehace sola.";
		case Causa::EstadosPase:
			return "Falta la carpeta tools junto a Demon's Souls.exe. Descarga otra vez el zip completo de la release y "
			       "descomprímelo entero.";
		case Causa::CarpetaJuego:
			return "No se pueden leer los archivos del juego. Elige otra vez la carpeta del juego (la que tiene eboot.bin y "
			       "sce_sys) y vuelve a pulsar Preparar shaders.";
		case Causa::SinVulkan:
			return "Tu gráfica o su driver no tienen Vulkan 1.3 para preparar los shaders. Actualiza el driver de la gráfica "
			       "(NVIDIA, AMD o Intel) desde la web del fabricante.";
		case Causa::SinEscritura:
			return "No se puede escribir en la carpeta del port. Muévela a una carpeta tuya (por ejemplo C:\\Juegos), fuera de "
			       "Archivos de programa y de OneDrive, o permítela en el acceso controlado a carpetas de Windows.";
		case Causa::DiscoLleno:
			return "No queda espacio en el disco del port. Libera unos 10 GB y vuelve a pulsar Preparar shaders: lo hecho se "
			       "guarda.";
		case Causa::Memoria:
			return "Falta memoria para preparar los shaders. Cierra otros programas, elige el modo relajado (botón Hilos) y "
			       "vuelve a pulsar Preparar shaders: lo hecho se guarda.";
		case Causa::DriverCaido:
			return "El driver de la gráfica se cerró mientras compilaba. Actualiza el driver de la gráfica y vuelve a pulsar "
			       "Preparar shaders: lo hecho se guarda.";
		case Causa::Desconocida:
			return "El driver de la gráfica no pudo compilar algunos shaders. Actualiza el driver de la gráfica; la causa exacta "
			       "está en logs\\*-precompile.";
	}
	return "El driver de la gráfica no pudo compilar algunos shaders. Actualiza el driver de la gráfica; la causa exacta "
	       "está en logs\\*-precompile.";
}

// The cause's name for the launcher's log ([precomp-causa]).
inline const char* Nombre(Causa c) {
	switch (c) {
		case Causa::Ninguna: return "ninguna";
		case Causa::Detenido: return "detenido";
		case Causa::NoArranca: return "no-arranca";
		case Causa::FaltaDll: return "falta-dll";
		case Causa::OtraVersion: return "otra-version";
		case Causa::Semillas: return "semillas";
		case Causa::EstadosPase: return "falta-tools";
		case Causa::CarpetaJuego: return "carpeta-juego";
		case Causa::SinVulkan: return "sin-vulkan";
		case Causa::SinEscritura: return "sin-escritura";
		case Causa::DiscoLleno: return "disco-lleno";
		case Causa::Memoria: return "memoria";
		case Causa::DriverCaido: return "driver-caido";
		case Causa::Desconocida: return "desconocida";
	}
	return "desconocida";
}

// A cause no other shard would get past: the whole run stops at once (the rest would fail the same way).
inline bool ParaTodo(Causa c) {
	return c == Causa::NoArranca || c == Causa::FaltaDll || c == Causa::OtraVersion || c == Causa::Semillas ||
	       c == Causa::EstadosPase || c == Causa::CarpetaJuego || c == Causa::SinVulkan || c == Causa::SinEscritura ||
	       c == Causa::DiscoLleno;
}

// A shard failed with `c` on its try number `intentos` (1 = the first): the run stops now. A missing file, DLL, Vulkan or
// game stops at once; a folder that could not be written or a full disk after a second try (an antivirus holding a file
// for a moment says "Access is denied" once).
inline bool ParaYa(Causa c, int intentos) {
	if (!ParaTodo(c)) return false;
	return intentos >= 2 || (c != Causa::SinEscritura && c != Causa::DiscoLleno && c != Causa::NoArranca);
}

// (precomp-causa) After a shard failed all its tries: stop the run (true) or leave that shard out and go on (false: the
// game compiles its pipelines as it meets them; the store keeps all the others). Hardware-dependent failures (one
// driver crashing on a few shaders) cost a few shards, not the whole preparation; a run where nothing works stops soon.
inline bool PararTrasTrozoFallido(Causa c, int fallidos, int bien) {
	if (ParaTodo(c)) return true;
	if (bien == 0 && fallidos >= 3) return true;                // nothing works on this PC: say why now
	if (fallidos >= 16 && fallidos * 4 > fallidos + bien) return true; // more than a quarter failing
	return false;
}

} // namespace Port::PrecompileCausa

#endif // EMULATOR_SRC_PORT_DS_PRECOMPILE_CAUSA_H_
