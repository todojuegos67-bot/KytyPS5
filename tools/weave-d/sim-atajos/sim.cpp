// wolv-weave-d: simulacion de los dos atajos que el weave deja encendidos (KYTY_SRT_EARLY_READBACK y
// KYTY_MULTI_DRAW_REPLAY) con parcelas empalmadas entre medias.
//
// 1. srt-early. Modelo del protocolo de BufferCache (bufferCache.cpp: SrtEarlyNoteWrite, SrtEarlyComplete,
//    SrtEarlyRecordCopiesLocked, SrtEarlyRead, SrtEarlyRegister) con su orden real: write_seq/ready_seq/copy_seq,
//    armed/armed_by, copy_tick, la copia inmediata (cmdbuf abierto) y la normal (al enviar, al final del cmdbuf). La GPU
//    ejecuta los cmdbuf enviados en orden y va por detras (IsFree). El hilo GPU hace: dispatches enteros (marca ->
//    [envio] -> graba -> completa), draws (completa), lecturas del SRT en cualquier momento, envios, y EMPALMES de
//    parcelas con dispatches que escriben: al abrir paga las escrituras (marca, hilo GPU) en orden de op, reproduce lo
//    grabado (las escrituras van al cmdbuf abierto) y luego recorre el tramo (cada dispatch/draw completa). Cada lectura
//    que toma la copia adelantada se compara con la VERDAD: el valor tras todo lo grabado antes de la lectura (orden de
//    programa), que es lo que leeria la descarga normal.
// 2. multi-draw. La base de repeticion de RenderExecutor (ReplayMultiDraw): BeginMultiDraw la invalida por paquete, la
//    captura el primer sub-draw entero, y la repeticion exige mismo tick, SpliceSerial, commit y cmdbuf. Los empalmes
//    (entre paquetes) ligan su propio pipeline en el cmdbuf real y suben CommandSerial/SpliceSerial. Cada draw grabado
//    se comprueba contra el pipeline que de verdad esta ligado en ese punto del cmdbuf.
// 3. TSan: workers que, como los reales, llaman a la marca de escritura (MarkGpuWritten -> Weave::KeepsOut: vuelve sin
//    tocar nada) mientras el hilo GPU marca, completa, copia y lee.
//
// Errores metidos (BUGX): 1 empalme que paga las escrituras sin marcarlas; 2 marcas pagadas DESPUES de reproducir y
// recorrer el tramo (con lecturas entre medias); 3 la copia se graba aunque la entrada siga armada (escritor sin grabar);
// 4 la base de multi-draw no se olvida por paquete ni mira SpliceSerial; 5 la marca de un worker sin la puerta (TSan).
// Uso: run.sh [pasos] [semilla]

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <thread>
#include <vector>

#ifndef BUGX
#define BUGX 0
#endif

namespace {

// ---------------------------------------------------------------- srt-early
constexpr int      Addrs = 6;
constexpr uint32_t NoThread = 0, GpuThread = 1;

struct Op {
	enum Kind { Write, Copy } kind;
	int      addr;
	uint32_t value;
	int      slot;
};

struct Entry {
	bool     used = false;
	uint64_t write_seq = 0, ready_seq = 0, copy_seq = 0, copy_tick = 0;
	bool     armed = false;
	uint32_t armed_by = NoThread;
};

struct Model {
	std::mt19937_64 rng;
	// La GPU: cmdbufs enviados (tick i+1 = submitted[i]) y el abierto; ejecutados hasta `executed`.
	std::vector<std::vector<Op>> submitted;
	std::vector<Op>              open;
	uint64_t                     executed = 0;
	uint32_t                     gpu_mem[Addrs] {};  // la memoria de la GPU (lo ejecutado)
	uint32_t                     slots[Addrs] {};    // el bufer de copias adelantadas
	uint32_t                     truth[Addrs] {};    // orden de programa: lo ultimo grabado
	uint32_t                     guest[Addrs] {};    // la memoria del juego (descargas normales)
	bool                         dirty[Addrs] {};    // HasGpuDirtyBytes
	Entry                        e[Addrs];
	uint64_t                     seq = 0;
	std::atomic<uint32_t>        armed_count {0}; // m_srt_early_armed (lo lee la puerta)
	uint32_t                     next_value = 1;
	// contadores
	uint64_t reads = 0, hits = 0, inline_hits = 0, fallbacks = 0, diffs = 0, splices = 0, spliced_writes = 0;

	explicit Model(uint64_t seed): rng(seed) {}
	uint64_t CurrentTick() const { return submitted.size() + 1; }
	bool     IsFree(uint64_t tick) const { return tick <= executed; }
	void     Execute(const std::vector<Op>& ops) {
		for (const auto& op: ops) {
			if (op.kind == Op::Write) gpu_mem[op.addr] = op.value;
			else slots[op.slot] = gpu_mem[op.addr];
		}
	}
	void WaitFor(uint64_t tick) {
		while (executed < tick && executed < submitted.size()) Execute(submitted[executed++]);
	}
	void GpuProgress() {
		if (executed < submitted.size() && (rng() & 1u)) Execute(submitted[executed++]);
	}
	void RecordWrite(int addr, uint32_t value) {
		open.push_back({Op::Write, addr, value, 0});
		truth[addr] = value;
	}
	// SrtEarlyNoteWrite (thread = quien marca) + el resto de MarkGpuWritten que importa aqui (dirty).
	void NoteWrite(int addr, uint32_t thread) {
		dirty[addr] = true;
		auto& x     = e[addr];
		if (!x.used) return;
		x.write_seq = ++seq;
		if (x.armed && x.armed_by != thread) {
			x.armed_by = NoThread;
		} else if (!x.armed) {
			x.armed    = true;
			x.armed_by = thread;
			armed_count.fetch_add(1, std::memory_order_relaxed);
		}
	}
	void Complete(uint32_t thread) {
		if (armed_count.load(std::memory_order_relaxed) == 0) return;
		for (auto& x: e) {
			if (!x.used || !x.armed || x.armed_by != thread) continue;
			x.armed = false;
			armed_count.fetch_sub(1, std::memory_order_relaxed);
			x.ready_seq = x.write_seq;
		}
	}
	void RecordCopies() {
		for (int a = 0; a < Addrs; a++) {
			auto& x = e[a];
			if (!x.used || x.ready_seq <= x.copy_seq) continue;
			const bool still_armed = BUGX == 3 ? false : x.armed;
			if (still_armed || x.ready_seq != x.write_seq) {
				x.copy_seq  = x.ready_seq;
				x.copy_tick = 0;
				continue;
			}
			open.push_back({Op::Copy, a, 0, a});
			x.copy_seq  = x.ready_seq;
			x.copy_tick = CurrentTick();
		}
#if BUGX == 3
		// (el error: la copia de una entrada aun armada, con la secuencia de la escritura sin grabar)
		for (int a = 0; a < Addrs; a++) {
			auto& x = e[a];
			if (x.used && x.armed && x.write_seq > x.copy_seq) {
				open.push_back({Op::Copy, a, 0, a});
				x.copy_seq = x.ready_seq = x.write_seq;
				x.copy_tick = CurrentTick();
			}
		}
#endif
	}
	void Submit() {
		RecordCopies(); // SetBeforeSubmit
		submitted.push_back(std::move(open));
		open.clear();
	}
	// La descarga normal: todo lo grabado, enviado y terminado; la memoria del juego al dia.
	uint32_t OrdinaryRead(int addr) {
		if (dirty[addr]) {
			Submit();
			WaitFor(submitted.size());
			guest[addr] = gpu_mem[addr];
			dirty[addr] = false;
		}
		return guest[addr];
	}
	void Check(int addr, uint32_t value) {
		if (value != truth[addr]) diffs++;
	}
	// SrtEarlyRead + la lectura del SRT del hilo GPU (pipelineCache SrtEarlyRead / espera / lectura normal).
	void Read(int addr) {
		reads++;
		auto& x = e[addr];
		if (!x.used) {
			if (dirty[addr]) {
				fallbacks++;
				x.used = true; // NoteSrtWaitedRead -> SrtEarlyRegister
				x.write_seq = ++seq; // (una entrada nueva: inservible hasta la siguiente escritura)
			}
			Check(addr, OrdinaryRead(addr));
			return;
		}
		if (x.armed && x.armed_by != GpuThread) {
			x.armed = false;
			armed_count.fetch_sub(1, std::memory_order_relaxed);
			if (dirty[addr]) {
				fallbacks++;
				Check(addr, OrdinaryRead(addr));
				return;
			}
		}
		if (!dirty[addr] || x.copy_tick == 0 || x.copy_seq != x.write_seq || x.armed) {
			if (dirty[addr] && x.ready_seq > x.copy_seq && x.ready_seq == x.write_seq) {
				// La copia inmediata: grabada ya, detras del escritor, y se envia.
				RecordCopies();
				if (x.copy_tick != 0 && x.copy_seq == x.write_seq) {
					const uint64_t tick = x.copy_tick;
					if (tick >= CurrentTick()) Submit();
					WaitFor(tick);
					inline_hits++;
					Check(addr, slots[addr]);
					return;
				}
			}
			if (dirty[addr]) fallbacks++;
			Check(addr, OrdinaryRead(addr));
			return;
		}
		if (!IsFree(x.copy_tick)) WaitFor(x.copy_tick);
		hits++;
		Check(addr, slots[addr]);
	}

	// Un dispatch entero del hilo GPU que escribe `addr`.
	void FullDispatch(int addr) {
		NoteWrite(addr, GpuThread); // ObtainBufferWritten -> MarkGpuWritten
		if ((rng() % 16) == 0) Submit(); // (un envio entre la marca y la grabacion: la copia debe saltarse)
		RecordWrite(addr, next_value++);
		Complete(GpuThread); // SrtEarlyComplete tras grabarlo
	}
	void Draw() { Complete(GpuThread); } // CompleteDraw

	// Una parcela empalmada: ops (dispatch que escribe addr >= 0, o draw -1) hechas por un worker.
	void Splice(const std::vector<int>& ops) {
		splices++;
		std::vector<uint32_t> values;
		for (int a: ops) values.push_back(a >= 0 ? next_value++ : 0);
		// Open: las escrituras pagadas en orden de op (WeavePayBufferWrite: MarkGpuWritten en el hilo GPU)...
#if BUGX != 1 && BUGX != 2
		for (int a: ops)
			if (a >= 0) NoteWrite(a, GpuThread);
#endif
		// ...luego SpliceChunks reproduce lo grabado por el worker...
		for (size_t i = 0; i < ops.size(); i++)
			if (ops[i] >= 0) {
				RecordWrite(ops[i], values[i]);
				spliced_writes++;
			}
		// ...y el hilo GPU recorre el tramo: cada dispatch (SplicedDispatch) y draw (CompleteDraw) completa. Con
		// lecturas del SRT y envios entre medias (el peor caso: en el juego no hay lecturas dentro de un tramo).
		for (size_t i = 0; i < ops.size(); i++) {
			if ((rng() % 8) == 0) Read(static_cast<int>(rng() % Addrs));
			if ((rng() % 16) == 0) Submit();
			Complete(GpuThread);
		}
#if BUGX == 2
		for (int a: ops)
			if (a >= 0) NoteWrite(a, GpuThread);
#endif
	}

	void Step() {
		switch (rng() % 10) {
			case 0:
			case 1: FullDispatch(static_cast<int>(rng() % Addrs)); break;
			case 2: Draw(); break;
			case 3:
			case 4: Read(static_cast<int>(rng() % Addrs)); break;
			case 5: Submit(); break;
			case 6: GpuProgress(); break;
			default: {
				std::vector<int> ops(1 + rng() % 12);
				for (auto& a: ops) a = (rng() % 3) == 0 ? -1 : static_cast<int>(rng() % Addrs);
				Splice(ops);
				break;
			}
		}
	}
};

// La puerta de MarkGpuWritten para un worker (Weave::KeepsOut("marca-gpu")): vuelve antes de tocar nada.
std::atomic<bool> g_stop {false};
void WorkerBody(Model* m, int id) {
	std::mt19937_64 rng(1000 + id);
	uint64_t        calls = 0;
	while (!g_stop.load(std::memory_order_relaxed)) {
		const int addr = static_cast<int>(rng() % Addrs);
		const bool keeps_out = BUGX != 5; // (Weave::KeepsOut en un hilo del weave)
		if (!keeps_out) m->NoteWrite(addr, 100 + id);
		calls++;
	}
	(void)calls;
}

// ---------------------------------------------------------------- multi-draw
struct Md {
	std::mt19937_64 rng;
	// cmdbuf real
	int      actual = -1; // el pipeline ligado de verdad en el cmdbuf abierto (-1 ninguno)
	uint64_t tick = 1, command_serial = 1, splice_serial = 0, commit_generation = 0;
	// executor del hilo GPU
	int      believed = -1;
	uint64_t believed_serial = 0;
	struct Base {
		bool     active = false, valid = false;
		uint64_t tick = 0, splice_serial = 0, commit_generation = 0;
		int      program = -1;
	} base;
	int      program = 0; // registros: el programa de los draws que vienen
	uint64_t draws = 0, replays = 0, diffs = 0, splices = 0;
	explicit Md(uint64_t seed): rng(seed) {}
	void Record(int want) {
		draws++;
		if (actual != want) diffs++;
	}
	void FullDraw() {
		if (believed != program || believed_serial != command_serial) {
			actual = program; // bind
			believed = program;
			believed_serial = command_serial;
			commit_generation++;
		}
		Record(program);
	}
	void Submit() {
		tick++;
		command_serial++;
		actual = -1;
	}
	void Splice() {
		splices++;
		actual = static_cast<int>(rng() % 4); // lo que ligo el worker por ultimo
		command_serial++;
		splice_serial++;
	}
	void MultiPacket() {
		const uint32_t n = 2 + rng() % 6;
#if BUGX != 4
		base.active = true;
		base.valid  = false;
#else
		base.active = true;
#endif
		for (uint32_t i = 0; i < n; i++) {
			bool replayed = false;
			if ((i > 0 || BUGX == 4) && base.active && base.valid) {
				const bool same = base.tick == tick && base.commit_generation == commit_generation &&
				                  base.program == program && (BUGX == 4 || base.splice_serial == splice_serial);
				if (same) {
					replays++;
					Record(base.program);
					replayed = true;
				} else {
					base.valid = false;
				}
			}
			if (!replayed) {
				FullDraw();
				base.valid             = true;
				base.tick              = tick;
				base.splice_serial     = splice_serial;
				base.commit_generation = commit_generation;
				base.program           = program;
			}
			if ((rng() % 32) == 0) Submit(); // (CompleteDraw diferido: un envio dentro del paquete)
		}
#if BUGX != 4
		base.active = false;
		base.valid  = false;
#endif
		// (con BUGX 4 la base sigue valida al acabar el paquete y la usa el siguiente, tras un empalme)
	}
	void Step() {
		switch (rng() % 8) {
			case 0: program = static_cast<int>(rng() % 4); break;
			case 1:
			case 2: FullDraw(); break;
			case 3: Submit(); break;
			case 4:
			case 5: Splice(); break;
			default: MultiPacket(); break;
		}
	}
#if BUGX == 4
	// Con el error: el primer sub-draw del paquete tambien se repite de la base anterior.
#endif
};

} // namespace

int main(int argc, char** argv) {
	const uint64_t steps = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2'000'000;
	const uint64_t seed  = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	Model          m(seed);
	std::vector<std::thread> workers;
	for (int i = 0; i < 4; i++) workers.emplace_back(WorkerBody, &m, i);
	for (uint64_t i = 0; i < steps; i++) m.Step();
	g_stop.store(true);
	for (auto& t: workers) t.join();
	Md md(seed * 7 + 3);
#if BUGX == 4
	// (el error de la base: el primer sub-draw tambien prueba la base que quedo)
#endif
	for (uint64_t i = 0; i < steps; i++) md.Step();
	std::printf("srt-early: pasos %llu, lecturas %llu, aciertos de la copia adelantada %llu (inmediatas %llu), via normal %llu, "
	            "empalmes %llu (escrituras de workers %llu); DIFERENCIAS %llu\n",
	            (unsigned long long)steps, (unsigned long long)m.reads, (unsigned long long)m.hits,
	            (unsigned long long)m.inline_hits, (unsigned long long)m.fallbacks, (unsigned long long)m.splices,
	            (unsigned long long)m.spliced_writes, (unsigned long long)m.diffs);
	std::printf("multi-draw: draws %llu, repetidos de la base %llu, empalmes %llu; DIFERENCIAS %llu\n",
	            (unsigned long long)md.draws, (unsigned long long)md.replays, (unsigned long long)md.splices,
	            (unsigned long long)md.diffs);
	const bool ok = m.diffs == 0 && md.diffs == 0 && m.hits + m.inline_hits > steps / 50 && md.replays > steps / 50;
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
