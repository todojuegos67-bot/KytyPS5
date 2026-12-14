#pragma once
// (huecos, 12-14) Huecos del modo 4 (KYTY_PAR_RENDER, KYTY_SPECULATE=4) que el trabajador puede hacer el mismo, sin que el
// hilo de render traduzca el draw (log 20261214-063900-125: 41 % de los segmentos de los fotogramas pesados eran huecos).
// Cada arreglo con su interruptor (apagado por defecto); KYTY_HUECOS=1 enciende todos:
//   KYTY_HUECO_SET=1   "table: set validation": el trabajador valida el set de imagenes con la prueba que el hilo de render
//                      hizo de ese set en ESTE fotograma, si nada se registro sobre sus imagenes desde entonces (el registro
//                      de altas sin cerrojo: RegisteredOverlapSince) y cada imagen sigue siendo el mismo objeto, con la
//                      misma validez y sin subida pendiente. Lo mismo que el render acepta para si (su prueba "held").
//                      Ademas: el motivo del rechazo que queda, desglosado (bda / objeto / objetivo / no actual).
//   KYTY_HUECO_CLEAR=1 "table: cleared target": un objetivo de color DCC con un borrado rapido pendiente. En vez de hueco, el
//                      trabajador graba el draw y apunta el borrado; la entrega (hilo de render, en orden, en el bufer del
//                      planificador que va ANTES del segmento) hace lo que haria FindRenderTarget del camino normal:
//                      PrepareDccClear con el estado de la cache de ESE momento (si ya no esta pendiente: nada; si no se
//                      puede decodificar: nada, igual que el camino normal). Luego RestoreState deja la imagen como el
//                      trabajo la encontro. Solo DCC de color, 1 nivel, no volumen, estado de imagen conocido (no Undefined).
//   KYTY_HUECO_IMG=1   "table: refused set (image)": SOLO MEDIDA (desglose del motivo y los pares que mas huecos dan).
//   KYTY_HUECO_PAIR=1  "table: pair refused": SOLO MEDIDA (los pares sin programa de tabla que mas huecos dan).
// Sin ninguno: una carga de un static por sitio, identico.
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>
#include <algorithm>

namespace Huecos {

[[nodiscard]] inline bool EnvOn(const char* name) noexcept {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == '1';
}
[[nodiscard]] inline bool Todos() noexcept {
	static const bool on = EnvOn("KYTY_HUECOS");
	return on;
}
[[nodiscard]] inline bool Set() noexcept {
	static const bool on = Todos() || EnvOn("KYTY_HUECO_SET");
	return on;
}
[[nodiscard]] inline bool Clear() noexcept {
	static const bool on = Todos() || EnvOn("KYTY_HUECO_CLEAR");
	return on;
}
[[nodiscard]] inline bool Img() noexcept {
	static const bool on = Todos() || EnvOn("KYTY_HUECO_IMG");
	return on;
}
[[nodiscard]] inline bool Pair() noexcept {
	static const bool on = Todos() || EnvOn("KYTY_HUECO_PAIR");
	return on;
}

enum Counter : uint32_t {
	SetBorrowed,     // validaciones del trabajador hechas con la prueba del render (antes: hueco)
	SetBorrowMiss,   // intentadas y no valian (sigue la validacion propia)
	SetFailBda,      // las que quedan como hueco, por motivo
	SetFailSerial,
	SetFailTarget,
	SetFailCurrent,
	SetFailUpload,
	ClearRecorded,   // objetivos con borrado pendiente grabados por el trabajador (antes: hueco)
	ClearDeclined,   // con borrado pendiente que siguen siendo hueco (no DCC color / niveles / Undefined / registro)
	ClearApplied,    // en la entrega: PrepareDccClear con el borrado aun pendiente
	ClearGone,       // en la entrega: ya no estaba pendiente (nada que hacer)
	ImgEmpty,        // "refused set (image)" por motivo
	ImgTargetRead,
	ImgTargetStorage,
	ImgLinearStorage,
	Count
};
inline std::array<std::atomic<uint64_t>, Count> g {};
inline void Add(Counter c, uint64_t n = 1) noexcept { g[c].fetch_add(n, std::memory_order_relaxed); }

// Los pares (VS, PS / CS) que mas huecos dan por un motivo (solo con KYTY_HUECO_IMG / _PAIR).
struct Top {
	std::mutex                                                          mutex;
	std::unordered_map<uint64_t, std::pair<std::pair<uint64_t, uint64_t>, uint64_t>> counts;
	void Note(uint64_t vs, uint64_t ps) {
		const std::lock_guard lock(mutex);
		auto& e = counts[vs * 0x9E3779B97F4A7C15ull ^ ps];
		e.first = {vs, ps};
		++e.second;
	}
	void Print(const char* title) {
		std::vector<std::pair<std::pair<uint64_t, uint64_t>, uint64_t>> v;
		{
			const std::lock_guard lock(mutex);
			for (const auto& [k, e]: counts) v.push_back(e);
			counts.clear();
		}
		std::ranges::sort(v, [](const auto& a, const auto& b) { return a.second > b.second; });
		std::printf("; %s:", title);
		for (size_t i = 0; i < v.size() && i < 6; ++i)
			std::printf(" VS 0x%llx PS 0x%llx %llu", static_cast<unsigned long long>(v[i].first.first),
			            static_cast<unsigned long long>(v[i].first.second), static_cast<unsigned long long>(v[i].second));
	}
};
inline Top g_top_img, g_top_pair;

// El ultimo motivo de fallo de TableValidateSet en este hilo (para el desglose del hueco).
inline thread_local Counter t_set_fail = SetFailCurrent;

// Linea [huecos] (con el informe de la especulacion, cada ~5 s): contadores de la ventana, por fotograma.
inline void Report(double frames) {
	if (!Set() && !Clear() && !Img() && !Pair()) return;
	std::array<uint64_t, Count> v {};
	for (uint32_t i = 0; i < Count; ++i) v[i] = g[i].exchange(0, std::memory_order_relaxed);
	const auto f = [&](Counter c) { return static_cast<double>(v[c]) / std::max(frames, 1.0); };
	std::printf("[huecos] SET=%d CLEAR=%d IMG=%d PAIR=%d, por fotograma: set validation hecha por el trabajador con la prueba "
	            "del render %.1f (no valia %.1f), huecos que quedan bda %.1f objeto %.1f objetivo %.1f no-actual %.1f subida %.1f | "
	            "cleared target grabados por el trabajador %.1f (siguen hueco %.1f), en la entrega borrados %.1f / ya no "
	            "pendientes %.1f | refused set (image): vacia %.1f objetivo-sin-lectura %.1f objetivo-storage %.1f "
	            "lineal-storage %.1f",
	            Set() ? 1 : 0, Clear() ? 1 : 0, Img() ? 1 : 0, Pair() ? 1 : 0, f(SetBorrowed), f(SetBorrowMiss), f(SetFailBda),
	            f(SetFailSerial), f(SetFailTarget), f(SetFailCurrent), f(SetFailUpload), f(ClearRecorded), f(ClearDeclined),
	            f(ClearApplied), f(ClearGone), f(ImgEmpty), f(ImgTargetRead), f(ImgTargetStorage), f(ImgLinearStorage));
	if (Img()) g_top_img.Print("pares con refused set (image)");
	if (Pair()) g_top_pair.Print("pares con pair refused");
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace Huecos
