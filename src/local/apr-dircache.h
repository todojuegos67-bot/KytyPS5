#pragma once
// (apr-dircache, 12-08) KYTY_APR_DIRCACHE (ENCENDIDO por defecto; =0 lo apaga): el tamano y el tipo de un archivo del juego
// (/app0) que el juego resuelve por primera vez (sceKernelAprResolveFilepathsToIdsAndFileSizes -> AprShared::ResolveOnePath)
// salen de UN listado del directorio (FindFirstFileExW con FIND_FIRST_EX_LARGE_FETCH) en vez de una consulta al sistema
// (SysFileGetInfo) por ruta.
//
// Por que (log 20261208-100008-253, tiron 1/20 de 362 ms, muestreador tiron-pila): el worker CPU2 estuvo 122 de 205
// muestras dormido en ntdll <- libsysWindowsFileIO (SysFileGetInfo) <- AprShared::ResolvePathsCommon <- Apr::
// ResolveFilepathsToIdsAndFileSizes: cada ruta nueva de una lista (hasta 1024) es una consulta sincrona a Windows en un
// worker del juego. El juego no avanza mientras ese worker espera (los demas dormian sin trabajo).
//
// Seguridad: solo aciertos positivos. Un archivo que no esta en el listado (o un directorio aun no listado que falla) va a
// la consulta de siempre; asi un archivo creado despues del listado se encuentra igual. Solo rutas del juego (/app0/...),
// de solo lectura. Las redirecciones (menu-nativo-ui, randomizer) se aplican despues, como antes. Memoria: los nombres de
// los directorios que el juego toca (no un recorrido de todo el disco).
// Linea "[apr-dircache]" cada 2000 resoluciones nuevas: aciertos, fallos, listados y su tiempo, y el tiempo de consulta
// ahorrado (aciertos x media medida de una consulta en esta partida).

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace AprDirCache {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_APR_DIRCACHE");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[apr-dircache] KYTY_APR_DIRCACHE=%s: %s\n", v != nullptr ? v : "(sin poner, 1)",
		            r ? "tamano/tipo de los archivos del juego desde un listado por directorio (solo aciertos; fallo -> consulta "
		                "de siempre)"
		              : "apagado (una consulta a Windows por ruta, como antes)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

struct Entry {
	bool     is_file = false;
	uint64_t size    = 0;
};

struct State {
	std::mutex m;
	// directorio (minusculas, '\\') -> nombre (minusculas) -> entrada; un directorio que no se pudo listar queda vacio
	std::unordered_map<std::wstring, std::unordered_map<std::wstring, Entry>> dirs;
	std::atomic<uint64_t> aciertos {0}, fallos {0}, listados {0}, listado_ns {0}, consultas {0}, consulta_ns {0}, nuevas {0};
};
inline State& S() {
	static State s;
	return s;
}

inline std::wstring Lower(std::wstring s) {
	for (auto& c: s) {
		if (c == L'/') c = L'\\';
		else if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
	}
	return s;
}

inline int64_t Ns() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Busca en el listado del directorio de real_path (lo lista la primera vez). nullopt: no se sabe (consulta normal).
inline std::optional<Entry> Find(const std::filesystem::path& real_path) {
#if defined(_WIN32)
	const std::wstring full = Lower(real_path.wstring());
	const auto         cut  = full.find_last_of(L'\\');
	if (cut == std::wstring::npos || cut + 1 >= full.size()) return std::nullopt;
	const std::wstring dir = full.substr(0, cut), name = full.substr(cut + 1);
	if (name.find(L'!') != std::wstring::npos || dir.find(L'!') != std::wstring::npos) return std::nullopt; // archivos zar
	auto& s = S();
	{
		std::scoped_lock lock(s.m);
		if (const auto d = s.dirs.find(dir); d != s.dirs.end()) {
			if (const auto e = d->second.find(name); e != d->second.end()) {
				s.aciertos.fetch_add(1, std::memory_order_relaxed);
				return e->second;
			}
			s.fallos.fetch_add(1, std::memory_order_relaxed);
			return std::nullopt;
		}
	}
	// listar fuera del cerrojo
	const int64_t t0 = Ns();
	std::unordered_map<std::wstring, Entry> list;
	WIN32_FIND_DATAW fd {};
	const std::wstring pattern = real_path.parent_path().wstring() + L"\\*";
	HANDLE h = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (fd.cFileName[0] == L'.' && (fd.cFileName[1] == 0 || (fd.cFileName[1] == L'.' && fd.cFileName[2] == 0))) continue;
			// enlaces / puntos de reanalisis: a la consulta normal (no se apuntan)
			if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;
			Entry e;
			e.is_file = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
			e.size    = e.is_file ? ((static_cast<uint64_t>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow) : 0;
			list.emplace(Lower(fd.cFileName), e);
		} while (FindNextFileW(h, &fd) != 0);
		FindClose(h);
	}
	s.listados.fetch_add(1, std::memory_order_relaxed);
	s.listado_ns.fetch_add(static_cast<uint64_t>(Ns() - t0), std::memory_order_relaxed);
	std::scoped_lock lock(s.m);
	auto& d = s.dirs.try_emplace(dir, std::move(list)).first->second;
	if (const auto e = d.find(name); e != d.end()) {
		s.aciertos.fetch_add(1, std::memory_order_relaxed);
		return e->second;
	}
	s.fallos.fetch_add(1, std::memory_order_relaxed);
	return std::nullopt;
#else
	(void)real_path;
	return std::nullopt;
#endif
}

// La consulta de siempre (fallo o apagado): su tiempo, para la cuenta del ahorro.
inline void ConsultaHecha(int64_t ns) {
	auto& s = S();
	s.consultas.fetch_add(1, std::memory_order_relaxed);
	s.consulta_ns.fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
}

inline void Cuenta() {
	auto& s = S();
	if ((s.nuevas.fetch_add(1, std::memory_order_relaxed) + 1) % 2000 != 0) return;
	const uint64_t a = s.aciertos.load(), f = s.fallos.load(), l = s.listados.load(), c = s.consultas.load();
	const double   lms  = static_cast<double>(s.listado_ns.load()) / 1e6;
	const double   cms  = static_cast<double>(s.consulta_ns.load()) / 1e6;
	const double   media = c != 0 ? cms / static_cast<double>(c) : 0.0;
	std::printf("[apr-dircache] %llu rutas nuevas: aciertos %llu, fallos %llu (consultas %llu, %.1f ms, media %.3f ms), listados "
	            "%llu (%.1f ms); ahorro estimado %.1f ms de consultas sincronas en workers del juego\n",
	            static_cast<unsigned long long>(s.nuevas.load()), static_cast<unsigned long long>(a),
	            static_cast<unsigned long long>(f), static_cast<unsigned long long>(c), cms, media,
	            static_cast<unsigned long long>(l), lms, static_cast<double>(a) * media - lms);
	std::fflush(stdout);
}

} // namespace AprDirCache
