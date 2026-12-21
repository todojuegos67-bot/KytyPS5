// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-vaiven) Simulacion del vaiven de la VRAM:
//   g++ -std=c++17 -O2 -I src tests/VramVaivenTests.cpp -o /tmp/vv && /tmp/vv
// 3000 texturas, 10 min a 60 fps, siempre por encima del tope (como en los logs 20261221-014852-678 y 021153-372):
// 40 % cercanas (se usan cada fotograma), 40 % "de camara" (vuelven tras huecos irregulares de 1,5-60 s durante 1-3 s; la
// mitad va apareciendo en los 5 primeros minutos, como al avanzar) y 20 % muertas (no se
// usan mas). El colector de antes expulsa todo lo que lleva 2 s sin uso; el nuevo, ademas, pregunta a VramVaiven.
// Reglas: ninguna cercana expulsada nunca; las muertas salen todas; las recargas caen a casi nada. Los errores metidos
// a proposito tienen que dar fallo.
#include "local/vram-vaiven.h"

#include <cstdio>
#include <random>
#include <vector>

struct Tex {
	int      kind;     // 0 cercana, 1 camara, 2 muerta
	uint64_t period, phase, span, bytes, start = 0; // start: las de camara van apareciendo (el jugador avanza)
	bool     present  = true;
	uint64_t last_use = 0;
};
struct Result {
	uint64_t expelled = 0, reloaded = 0, reloaded_late = 0, near_expelled = 0, dead_left = 0, reload_bytes = 0;
	uint64_t worst_window_late = 0;
};
enum Mode { Old, New, BugNoGuard, BugGapNoDouble, BugAlwaysCritical, BugSyncExpiry };

static Result Run(Mode mode, uint64_t seed) {
	std::mt19937_64 r(seed);
	std::vector<Tex> tex(3000);
	for (size_t i = 0; i < tex.size(); i++) {
		auto& t  = tex[i];
		t.kind   = i % 5 < 2 ? 0 : i % 5 < 4 ? 1 : 2;
		t.period = 180 + r() % 2220; // 3-40 s
		t.phase  = r() % t.period;
		t.span   = 60 + r() % 120; // 1-3 s
		t.bytes  = (1 + r() % 8) << 20;
		t.start  = t.kind == 1 ? (i % 2 == 0 ? r() % 18000 : t.phase) : 0;
	}
	VramVaiven::State st;
	Result            res;
	const uint64_t    ticks = 36000;
	uint64_t          window_late = 0;
	for (uint64_t tick = 1; tick <= ticks; tick++) {
		// El juego usa sus texturas; una expulsada se vuelve a crear.
		for (size_t i = 0; i < tex.size(); i++) {
			auto&      t    = tex[i];
			// (Las de camara: un rato de uso y un hueco que cambia cada vez, entre la mitad y vez y media de su periodo.)
			if (t.kind == 1 && tick >= t.start + t.span) t.start += t.span + t.period / 2 + r() % t.period;
			const bool used = t.kind == 0 || (t.kind == 1 && tick >= t.start) || (t.kind == 2 && tick < 600);
			if (!used) continue;
			if (!t.present) {
				t.present = true;
				res.reloaded++;
				res.reload_bytes += t.bytes;
				if (tick > ticks / 2) { res.reloaded_late++; window_late++; }
				if (mode != Old) (void)st.NoteCreated(VramVaiven::Key(i * 0x10000, t.bytes), t.bytes, tick);
			}
			t.last_use = tick;
		}
		// El colector (siempre sobre el tope): hasta 160 por fotograma, sin uso hace 2 s o mas.
		uint64_t taken = 0;
		for (size_t i = 0; i < tex.size() && taken < 160; i++) {
			auto& t = tex[i];
			if (!t.present || t.last_use + 120 >= tick) continue; // (VramProp::MayTake: las cercanas nunca)
			const uint64_t key = VramVaiven::Key(i * 0x10000, t.bytes);
			bool           ok  = true;
			if (mode == New) ok = st.Allows(key, t.last_use, tick, false);
			if (mode == BugAlwaysCritical) ok = st.Allows(key, t.last_use, tick, true);
			if (mode == BugNoGuard) ok = true; // (se apunta pero no se respeta el plazo)
			// (el plazo = el hueco, sin doblar: vuelve justo cuando la iban a pedir)
			if (mode == BugGapNoDouble) { const auto g = st.guarded.find(key); ok = !(g != st.guarded.end() && t.last_use + g->second.min_idle / 2 >= tick); }
			// (proteccion de 5 min desde que se aprendio, la primera version: caducan todas a la vez)
			if (mode == BugSyncExpiry) { const auto g = st.guarded.find(key); ok = !(g != st.guarded.end() && g->second.stamp + 18000 > tick); }
			if (!ok) continue;
			if (t.last_use + 120 >= tick) res.near_expelled++;
			t.present = false;
			res.expelled++;
			taken++;
			if (mode != Old) st.NoteExpelled(key, t.bytes, t.last_use);
		}
		if (tick % 600 == 0) {
			st.EndWindow(tick);
			res.worst_window_late = std::max(res.worst_window_late, window_late);
			window_late           = 0;
		}
	}
	for (const auto& t: tex) res.dead_left += t.kind == 2 && t.present ? 1 : 0;
	return res;
}

int main() {
	int            fails = 0;
	const char*    names[] = {"colector de antes", "nuevo (vram-vaiven)", "error: plazo sin respetar", "error: plazo sin doblar",
	                          "error: siempre critico", "error: caducan a la vez"};
	Result         res[6];
	for (int m = 0; m < 6; m++) {
		Result sum;
		for (uint64_t seed = 1; seed <= 8; seed++) {
			const auto r = Run(static_cast<Mode>(m), seed);
			sum.expelled += r.expelled;
			sum.reloaded += r.reloaded;
			sum.reloaded_late += r.reloaded_late;
			sum.near_expelled += r.near_expelled;
			sum.dead_left += r.dead_left;
			sum.reload_bytes += r.reload_bytes;
			sum.worst_window_late = std::max(sum.worst_window_late, r.worst_window_late);
		}
		res[m] = sum;
		std::printf("%-30s expulsadas %7llu, recargadas %7llu (%6llu MiB); en los ultimos 5 min %6llu (peor ventana de 10 s: %llu); "
		            "cercanas expulsadas %llu; muertas sin salir %llu\n",
		            names[m], (unsigned long long)sum.expelled, (unsigned long long)sum.reloaded, (unsigned long long)(sum.reload_bytes >> 20),
		            (unsigned long long)sum.reloaded_late, (unsigned long long)sum.worst_window_late, (unsigned long long)sum.near_expelled,
		            (unsigned long long)sum.dead_left);
	}
	const auto& o = res[Old];
	const auto& n = res[New];
	// Reglas del nuevo.
	const bool ok_new = n.near_expelled == 0 && n.dead_left == 0 && n.reloaded_late * 100 <= o.reloaded_late && n.reloaded * 20 <= o.reloaded;
	std::printf("nuevo: %s (recargas del final %.2f %% de las de antes; totales %.1f %%)\n", ok_new ? "BIEN" : "FALLO",
	            100.0 * n.reloaded_late / std::max<uint64_t>(1, o.reloaded_late), 100.0 * n.reloaded / std::max<uint64_t>(1, o.reloaded));
	fails += !ok_new;
	// El de antes y los errores metidos tienen que incumplir la regla de las recargas del final.
	for (int m: {Old, BugNoGuard, BugGapNoDouble, BugAlwaysCritical, BugSyncExpiry}) {
		// (Mas del doble de recargas al final que el nuevo, o fuera de la regla.)
		const bool caught = m == Old || res[m].reloaded_late * 100 > o.reloaded_late || res[m].reloaded_late > 2 * n.reloaded_late + 50;
		if (m != Old) std::printf("%s: %s\n", names[m], caught ? "cazado" : "NO CAZADO");
		fails += !caught;
	}
	std::printf(fails == 0 ? "TODO BIEN\n" : "FALLOS: %d\n", fails);
	return fails == 0 ? 0 : 1;
}
