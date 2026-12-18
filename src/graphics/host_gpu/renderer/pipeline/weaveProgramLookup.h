#pragma once
// wolv-weave-b camino 2, pieza (2d): busqueda de programas (ProgramCache) SIN CREAR para los workers del weave.
// Modelo de seguridad del weave (local/weave.h, copiado/adaptado de DevList1454/KytyPS5 weave-base, GPL-2):
//  - el worker solo lee el mapa de programas, el conjunto `unsupported`, `permutations` y `plan_reads_noted` dentro de
//    un Weave::DrawScope; el hilo GPU hace toda escritura de ellos dentro de un Weave::Hold (Publish/Insert/Append/Note);
//  - el plan de recursos (ResourcePlan) tiene memoria mutable (memos, trazas): se recorre SOLO con su walk_mutex, como
//    ya hace el ayudante de draw-prep. El worker lo coge con try_lock (nunca espera: ni bloqueo ni abrazo mortal con el
//    Hold) y recorre el plan hacia SUS recursos (snapshot y especializacion propios), nunca hacia los de la entrada;
//  - el worker lee la memoria del juego solo por el lector de sondeo (bytes que ninguna GPU escribio) y apunta cada
//    lectura con sus bytes en el registro de la parcela (ReadLog); el empalme (2h) las vuelve a leer y compara: si un
//    byte cambio, la parcela se desconfia.
// Un worker nunca crea, traduce, compila ni cuenta: si falta algo devuelve el motivo y la parcela la hace el hilo GPU.
// Sin Weave::Active() el Hold no hace nada: apagado = identico.

#include "local/weave.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Libs::Graphics::WeaveProgram {

enum class Miss : uint8_t {
	None = 0,
	AsyncCache,    // la cache del hilo async-compute: los workers no la usan
	Skip,          // KYTY_SKIP_SHADER: el hilo GPU salta el draw y lo registra
	Unsupported,   // el hilo GPU ya sabe que no se traduce (salta el draw)
	Absent,        // shader aun no traducido (la traduccion crea: solo el hilo GPU)
	Busy,          // el plan lo esta recorriendo otro hilo (walk_mutex cogido)
	Verify,        // KYTY_SRT_VERIFY en este programa: el recorrido escribe la entrada
	Unreadable,    // el SRT pide bytes que el lector de sondeo no sirve (escritos por la GPU, sin mapear...)
	GpuRead,       // el recorrido pidio una palabra rellenada por la GPU
	Notes,         // KYTY_MULTI_DRAW_REPLAY y el plan aun sin anotar (escribe)
	NoPermutation, // ningun modulo creado para esta especializacion (crearlo es del hilo GPU)
	ReadsFull,     // el registro de lecturas de la parcela se lleno
};

[[nodiscard]] inline const char* MissName(Miss miss) noexcept {
	switch (miss) {
		case Miss::None: return "ninguno";
		case Miss::AsyncCache: return "cache-async";
		case Miss::Skip: return "lista-salto";
		case Miss::Unsupported: return "shader-no-soportado";
		case Miss::Absent: return "shader-no-traducido";
		case Miss::Busy: return "programa-ocupado";
		case Miss::Verify: return "srt-verify";
		case Miss::Unreadable: return "srt-no-legible";
		case Miss::GpuRead: return "srt-escrito-gpu";
		case Miss::Notes: return "notas-plan";
		case Miss::NoPermutation: return "permutacion-no-creada";
		case Miss::ReadsFull: return "lecturas-llenas";
	}
	return "?";
}

struct Lookup {
	Miss miss = Miss::None;
};

// Reintentos de try_lock del walk_mutex de un programa antes de "programa-ocupado" (cada uno cede el hilo).
// (18/12 b) Sin la espera extra de 300 us de f36594bc3: un worker que insiste se queda el walk_mutex justo cuando el hilo
// GPU lo pide para el mismo programa (lock_guard: el hilo GPU espera) y retrasa su parcela (el hilo GPU la espera en
// el empalme). "programa-ocupado" es un recorte barato; la espera del hilo GPU no.
inline constexpr uint32_t BusyTries = 64;

// (18/12 b) El walk_mutex en los hilos que no son workers (hilo GPU, escaner): con el weave activo, la espera se mide
// (la linea [weave] coste). Sin el weave: lock() como el lock_guard de antes.
inline std::atomic<uint64_t> g_gpu_walk_waits {0}, g_gpu_walk_wait_ns {0};
[[nodiscard]] inline std::unique_lock<std::mutex> GpuWalkLock(std::mutex& mutex) {
	if (!Weave::Active()) [[likely]]
		return std::unique_lock<std::mutex>(mutex);
	std::unique_lock<std::mutex> lock(mutex, std::try_to_lock);
	if (!lock.owns_lock()) {
		const auto start = std::chrono::steady_clock::now();
		lock.lock();
		g_gpu_walk_waits.fetch_add(1, std::memory_order_relaxed);
		g_gpu_walk_wait_ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
		                                                       std::chrono::steady_clock::now() - start)
		                                                       .count()),
		                             std::memory_order_relaxed);
	}
	return lock;
}

// Las lecturas de memoria del juego de una parcela, con sus bytes exactos (sin hash: sin colisiones).
class ReadLog {
public:
	static constexpr size_t MaxWords = size_t {1} << 20u; // 4 MiB por parcela

	void Clear() noexcept {
		m_reads.clear();
		m_words.clear();
		m_full = false;
	}
	[[nodiscard]] bool Full() const noexcept { return m_full; }
	[[nodiscard]] size_t Count() const noexcept { return m_reads.size(); }

	void Note(uint64_t address, const uint32_t* words, size_t count) {
		if (m_full || m_words.size() + count > MaxWords) {
			m_full = true;
			return;
		}
		m_reads.push_back({address, static_cast<uint32_t>(m_words.size()), static_cast<uint32_t>(count)});
		m_words.insert(m_words.end(), words, words + count);
	}

	// (18/12 e) Alguna lectura toca [address, address + size).
	[[nodiscard]] bool Overlaps(uint64_t address, uint64_t size) const noexcept {
		for (const auto& r: m_reads)
			if (size != 0 && r.count != 0 && address < r.address + uint64_t {r.count} * sizeof(uint32_t) && r.address < address + size)
				return true;
		return false;
	}

	// Empalme (hilo GPU): cada lectura otra vez con `read(address, out, bytes)` (false si no se puede leer); true solo
	// si todas se leen y dan los mismos bytes. Un registro lleno nunca vale.
	template <class Read>
	[[nodiscard]] bool Still(Read&& read) const {
		if (m_full) {
			return false;
		}
		std::vector<uint32_t> again;
		for (const auto& r: m_reads) {
			again.resize(r.count);
			if (!read(r.address, again.data(), uint64_t {r.count} * sizeof(uint32_t))) {
				return false;
			}
			if (std::memcmp(again.data(), m_words.data() + r.first, size_t {r.count} * sizeof(uint32_t)) != 0) {
				return false;
			}
		}
		return true;
	}

private:
	struct Read {
		uint64_t address;
		uint32_t first;
		uint32_t count;
	};
	std::vector<Read>     m_reads;
	std::vector<uint32_t> m_words;
	bool                  m_full = false;
};

// Lo propio de un worker: el registro de lecturas de su parcela y sus recursos por programa (tipo borrado: la cache de
// programas los crea con sus tipos de IR). Un Worker es de UN hilo; nunca se comparte.
struct Worker {
	ReadLog               reads;
	std::shared_ptr<void> states;

	// Al empezar cada parcela (2f).
	void BeginParcel() noexcept { reads.Clear(); }
};

// (2f) El Worker del hilo que llama: el de cada worker del weave (GetGraphicsPrograms lo usa en un hilo del weave; el
// cuerpo del worker llama a BeginParcel al empezar cada parcela). Uno por hilo; el hilo GPU no lo usa nunca.
[[nodiscard]] inline Worker& ThreadWorker() noexcept {
	thread_local Worker worker;
	return worker;
}

// Recursos del worker por entrada de programa (las entradas no se borran nunca mientras vive la cache).
template <class State>
struct WorkerStates {
	std::unordered_map<const void*, std::unique_ptr<State>> map;

	State& For(const void* source) {
		auto& slot = map[source];
		if (slot == nullptr) {
			slot = std::make_unique<State>();
		}
		return *slot;
	}
};

template <class State>
[[nodiscard]] WorkerStates<State>& StatesOf(Worker& worker) {
	if (worker.states == nullptr) {
		worker.states = std::make_shared<WorkerStates<State>>();
	}
	return *static_cast<WorkerStates<State>*>(worker.states.get());
}

// Resultado de un recorrido del plan por el worker.
enum class Walk : uint8_t { Ok, Unreadable, GpuRead, Verify };

// Worker (dentro de un DrawScope). `walk(plan, state)` recorre el plan hacia el estado del worker (se llama con el
// walk_mutex de la entrada cogido); `fits(permutation, state)` dice si un modulo vale para esa especializacion.
// Devuelve la permutacion y el estado (recursos) del worker, o {nullptr, nullptr} y el motivo.
template <class State, class Map, class Set, class Key, class WalkFn, class FitsFn>
[[nodiscard]] auto Find(const Map& programs, const Set& unsupported, const Key& key, Worker& worker,
                        bool notes_needed, Lookup& lookup, WalkFn&& walk, FitsFn&& fits) {
	using Source      = typename Map::mapped_type;
	using Permutation = typename decltype(std::declval<Source&>().permutations)::value_type;
	struct Result {
		const Permutation* permutation = nullptr;
		State*             state       = nullptr;
	};
	const auto miss = [&](Miss reason) {
		lookup.miss = reason;
		return Result {};
	};
	if (unsupported.contains(key)) {
		return miss(Miss::Unsupported);
	}
	const auto found = programs.find(key);
	if (found == programs.end()) {
		return miss(Miss::Absent);
	}
	auto& source = const_cast<Source&>(found->second); // solo su walk_mutex y su plan (memos mutables) bajo el mutex
	auto& state  = StatesOf<State>(worker).For(&source);
	{
		std::unique_lock walk_lock(source.walk_mutex, std::try_to_lock);
		// wolv-weave-b: el recorrido de otro hilo dura microsegundos; reintentar un poco (sin esperar nunca en el
		// mutex: try_lock y ceder el hilo, como mucho BusyTries veces) antes de dar "programa-ocupado".
		for (uint32_t i = 0; i < BusyTries && !walk_lock.owns_lock(); i++) {
			std::this_thread::yield();
			(void)walk_lock.try_lock();
		}
		if (!walk_lock.owns_lock()) {
			return miss(Miss::Busy);
		}
		switch (walk(source.resource_plan, state)) {
			case Walk::Ok: break;
			case Walk::Unreadable: return miss(Miss::Unreadable);
			case Walk::GpuRead: return miss(Miss::GpuRead);
			case Walk::Verify: return miss(Miss::Verify);
		}
	}
	if (worker.reads.Full()) {
		return miss(Miss::ReadsFull);
	}
	if (notes_needed && !source.plan_reads_noted) {
		return miss(Miss::Notes);
	}
	for (const auto& permutation: source.permutations) {
		if (fits(permutation, state)) {
			lookup.miss = Miss::None;
			return Result {&permutation, &state};
		}
	}
	return miss(Miss::NoPermutation);
}

// Hilo GPU, con la cache que leen los workers (`shared`): las escrituras de lo que el worker lee, con los workers fuera.
class MaybeHold {
public:
	explicit MaybeHold(bool shared) noexcept {
		if (shared) {
			m_hold.emplace();
		}
	}

private:
	std::optional<Weave::Hold> m_hold;
};

} // namespace Libs::Graphics::WeaveProgram
