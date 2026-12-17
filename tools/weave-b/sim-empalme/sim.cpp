// wolv-weave-b, riesgo de la pieza (b): tras empalmar (SubmitRecorded / SpliceApart) lo grabado aparte ligo otro estado
// en el MISMO command buffer y tick. La base de repeticion de RenderExecutor (m_replay) se guardaba por tick y command
// buffer: una repeticion despues del empalme habria dado por ligado el pipeline de la base. Modelo: el estado ligado de
// verdad frente a la prueba de la base (tick, SpliceSerial, render state), con draws, empalmes, fin/inicio de render y
// flushes al azar. Uso: sim <eventos> [0|1: 1 = sin SpliceSerial, el fallo de antes]. Sale 1 con diferencias.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>

int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 10000000;
	const bool     old = argc > 2 && argv[2][0] == '1';
	std::mt19937_64 rng(3);
	uint64_t tick = 1, splice = 0, bound = 0, render_state = 0, replays = 0, wrong = 0;
	bool     rendering = false;
	struct {
		bool     valid = false;
		uint64_t tick = 0, splice = 0, pipeline = 0, render_state = 0;
	} base;
	for (uint64_t i = 0; i < n; i++) {
		switch (rng() % 8) {
			case 0: case 1: { // draw completo: liga su pipeline y toma la base (CaptureReplayBase)
				if (!rendering) { rendering = true; render_state = rng() % 3; }
				bound = 1 + rng() % 4;
				base  = {true, tick, splice, bound, render_state};
				break;
			}
			case 2: case 3: { // repeticion: aceptada si la base sigue (ReplayDraw / ReplayIndirect / CensusMultiDraw)
				const bool ok = base.valid && base.tick == tick && (old || base.splice == splice) && rendering &&
				                base.render_state == render_state;
				if (ok) { replays++; if (bound != base.pipeline) wrong++; }
				break;
			}
			case 4: // empalme: EndRendering, lo grabado liga otro pipeline (m_splice_serial++)
				rendering = false;
				bound     = 1 + rng() % 4;
				splice++;
				break;
			case 5: // BeginRendering del hilo GPU (mismo render state posible)
				if (!rendering) { rendering = true; render_state = rng() % 3; }
				break;
			case 6: rendering = false; break; // EndRendering
			case 7: if (rng() % 8 == 0) { tick++; bound = 0; rendering = false; } break; // flush: buffer nuevo
		}
	}
	std::printf("eventos %llu, repeticiones aceptadas %llu, con el pipeline equivocado %llu\n", (unsigned long long)n,
	            (unsigned long long)replays, (unsigned long long)wrong);
	const bool fine = wrong == 0 && replays > 0;
	std::printf(fine ? "OK\n" : "DIFERENCIAS\n");
	return fine ? 0 : 1;
}
