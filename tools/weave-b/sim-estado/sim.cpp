// wolv-weave-b, pieza (a): simulacion del estado copiable del procesador de comandos de Wolverine
// (SaveStateTo, CopyStateFrom, SameState, SameDrawState; commandProcessorState.inc) contra un modelo de referencia
// escrito aparte (la tabla de abajo, con offsetof de los miembros reales). Comprueba:
//  1. Reflexion (clang __builtin_dump_struct): los miembros reales de CommandProcessor y de CommandProcessorState son
//     exactamente los de la tabla. Un miembro nuevo que no se copie se detecta por su nombre.
//  2. La lista KYTY_CP_STATE_MEMBERS (la que usan la estructura, la copia y la comparacion) dice lo mismo que la tabla.
//  3. Millones de casos al azar: guardar, copiar y comparar estados; cada byte significativo de cada miembro
//     (bytes que cambian el operator== del tipo, o todos para escalares y la RAM de constantes) se copia, y un
//     cambio en cualquiera de ellos lo detecta SameState/SameDrawState segun su clase (0 diferencias).
// Uso: sim [casos]. Sale 1 con la primera diferencia.
#include "graphics/guest_gpu/command_processor/commandProcessorState.inc"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace Libs::Graphics {

static int Fail(const char* what, const std::string& name) {
	std::printf("DIFERENCIAS: %s (%s)\n", what, name.c_str());
	std::fflush(stdout);
	std::exit(1);
}

// Nombres de los miembros de primer nivel de un tipo (__builtin_dump_struct: sangria de 2 espacios).
static std::vector<std::string>* g_names = nullptr;
static int Collect(const char* format, ...) {
	if (std::strncmp(format, "%s%s %s", 7) != 0) return 0;
	va_list ap;
	va_start(ap, format);
	const char* indent = va_arg(ap, const char*);
	(void)va_arg(ap, const char*);
	const char* name = va_arg(ap, const char*);
	va_end(ap);
	if (std::strcmp(indent, "  ") == 0) g_names->emplace_back(name);
	return 0;
}

enum Kind { R, D, C, N, X_ }; // X_: fuera del estado (de la cola)

struct Member {
	const char* name;
	size_t      offset;  // en CommandProcessor
	size_t      size;
	size_t      state_offset; // en CommandProcessorState (SIZE_MAX: no esta)
	Kind        kind;
	int         sig;     // tabla de bytes significativos: 0 todos, 1 Context, 2 UserConfig, 3 Shader, 4 FlipInfo
};

struct CommandProcessorStateCheck {
	using P = CommandProcessor;
	using S = CommandProcessorState;
#define M(n, k, s) {#n, offsetof(P, n), sizeof(P::n), offsetof(S, n), k, s}
	static std::vector<Member> Table() {
		return {
		    {"m_renderer", 0, sizeof(void*), SIZE_MAX, X_, 0},
		    M(m_ctx, R, 1), M(m_saved_ctx, R, 1), M(m_context_state_pushed, D, 0), M(m_ucfg, R, 2), M(m_sh_ctx, R, 3),
		    M(m_user_data_marker, D, 0), M(m_index_type_and_size, D, 0), M(m_index_buffer_size, D, 0),
		    M(m_index_base_addr, D, 0), M(m_draw_indirect_args_base_addr, D, 0),
		    M(m_dispatch_indirect_args_base_addr, D, 0), M(m_num_instances, D, 0), M(m_num_instances_args, D, 0),
		    M(m_start_instance_register, D, 0), M(m_de_count, D, 0), M(m_ce_count, D, 0), M(m_ce_complete, N, 0),
		    M(m_const_ram, C, 0), M(m_flip, N, 4),
		    {"m_interrupt_event_id", offsetof(P, m_interrupt_event_id), sizeof(int), SIZE_MAX, X_, 0},
		    M(m_submit_id, N, 0), M(m_multi_draw_defer, D, 0), M(m_multi_draw_deferred, D, 0),
		    M(m_synthetic_occlusion_counter, D, 0), M(m_predicate_skip, D, 0),
		};
	}
#undef M
};

// Bytes significativos de un tipo con operator==: los que, cambiados de 0 a 1 o de 1 a 0, cambian la comparacion.
template <typename T>
static std::vector<size_t> Significant(std::mt19937_64& rng) {
	std::vector<size_t> sig;
	alignas(T) unsigned char a[sizeof(T)], b[sizeof(T)];
	for (int round = 0; round < 4; ++round) {
		for (auto& c: a) c = static_cast<unsigned char>(rng() & 1u);
		for (size_t i = 0; i < sizeof(T); ++i) {
			std::memcpy(b, a, sizeof(T));
			b[i] ^= 1u;
			const bool same = *reinterpret_cast<const T*>(a) == *reinterpret_cast<const T*>(b);
			if (!same && std::find(sig.begin(), sig.end(), i) == sig.end()) sig.push_back(i);
		}
	}
	std::sort(sig.begin(), sig.end());
	return sig;
}

static int Run(uint64_t cases) {
	std::mt19937_64 rng(0x5eedu);
	// 1. Reflexion (solo clang; el binario de TSan, de g++, solo corre RunThreads).
	auto table = CommandProcessorStateCheck::Table();
#if !defined(__clang__)
	Fail("la reflexion necesita clang", "");
#else
	{
		alignas(CommandProcessor) static unsigned char raw[sizeof(CommandProcessor)];
		std::vector<std::string> names;
		g_names = &names;
		__builtin_dump_struct(reinterpret_cast<CommandProcessor*>(raw), Collect);
		std::vector<std::string> expected;
		for (const auto& m: table) expected.emplace_back(m.name);
		for (const auto& n: names)
			if (std::find(expected.begin(), expected.end(), n) == expected.end()) Fail("miembro de CommandProcessor fuera de la tabla", n);
		for (const auto& n: expected)
			if (std::find(names.begin(), names.end(), n) == names.end()) Fail("miembro de la tabla que CommandProcessor no tiene", n);
		std::vector<std::string> snames;
		static CommandProcessorState s;
		g_names = &snames;
		__builtin_dump_struct(&s, Collect);
		std::vector<std::string> sexpected;
		for (const auto& m: table)
			if (m.kind != X_) sexpected.emplace_back(m.name);
		if (snames != sexpected) Fail("los miembros de CommandProcessorState no son los del estado", snames.empty() ? "" : snames[0]);
		std::printf("reflexion: %zu miembros de CommandProcessor, %zu de estado, todos en la tabla\n", names.size(), snames.size());
	}
#endif
	// 2. La lista de la cabecera dice lo mismo que la tabla.
	{
		struct L { const char* name; Kind kind; };
		const L list[] = {
#define KYTY_LIST(kind, type, name, init) {#name, kind},
		    KYTY_CP_STATE_MEMBERS(KYTY_LIST)
#undef KYTY_LIST
		};
		size_t i = 0;
		for (const auto& m: table) {
			if (m.kind == X_) continue;
			if (i >= std::size(list) || std::strcmp(list[i].name, m.name) != 0 || list[i].kind != m.kind)
				Fail("KYTY_CP_STATE_MEMBERS no coincide con el modelo", m.name);
			++i;
		}
		if (i != std::size(list)) Fail("KYTY_CP_STATE_MEMBERS tiene miembros de mas", list[i].name);
	}
	// Bytes significativos de cada miembro.
	const auto sig_ctx  = Significant<HW::Context>(rng);
	const auto sig_ucfg = Significant<HW::UserConfig>(rng);
	const auto sig_sh   = Significant<HW::Shader>(rng);
	std::vector<std::vector<size_t>> sig(table.size());
	for (size_t k = 0; k < table.size(); ++k) {
		const auto& m = table[k];
		switch (m.sig) {
			case 1: sig[k] = sig_ctx; break;
			case 2: sig[k] = sig_ucfg; break;
			case 3: sig[k] = sig_sh; break;
			case 4: sig[k] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19, 20, 21, 22, 23}; break; // FlipInfo
			default:
				for (size_t i = 0; i < m.size; ++i) sig[k].push_back(i);
		}
	}
	std::printf("bytes significativos: Context %zu/%zu, UserConfig %zu/%zu, Shader %zu/%zu\n", sig_ctx.size(),
	            sizeof(HW::Context), sig_ucfg.size(), sizeof(HW::UserConfig), sig_sh.size(), sizeof(HW::Shader));

	alignas(CommandProcessor) static unsigned char dummy_renderer[64];
	auto* pa = new CommandProcessor(*reinterpret_cast<RenderContext*>(dummy_renderer), 7);
	auto* pb = new CommandProcessor(*reinterpret_cast<RenderContext*>(dummy_renderer), 9);
	auto* ps = new CommandProcessorState;
	auto* ba = reinterpret_cast<unsigned char*>(pa);
	auto* bb = reinterpret_cast<unsigned char*>(pb);
	auto* bs = reinterpret_cast<unsigned char*>(ps);
	auto  randomize = [&](unsigned char* base, const Member& m, bool state) {
		auto* p = base + (state ? m.state_offset : m.offset);
		for (size_t i = 0; i < m.size; ++i) p[i] = static_cast<unsigned char>(rng() & 1u);
	};
	auto same_bytes = [&](size_t k, const unsigned char* x, const unsigned char* y) {
		if (table[k].sig == 0) return std::memcmp(x, y, table[k].size) == 0; // (todos los bytes)
		for (auto i: sig[k])
			if (x[i] != y[i]) return false;
		return true;
	};
	std::vector<unsigned char> b_before(sizeof(CommandProcessor));
	uint64_t mutations = 0, detected = 0;
	for (uint64_t c = 0; c < cases; ++c) {
		// Todos los miembros al azar de vez en cuando; si no, unos pocos (mas rapido, los mismos bytes posibles).
		const bool full = (c & 255u) == 0;
		for (size_t k = 0; k < table.size(); ++k) {
			const auto& m = table[k];
			if (m.kind == X_) continue;
			if (full || (rng() & 7u) == 0) {
				randomize(ba, m, false);
				randomize(bb, m, false);
				randomize(bs, m, true);
			}
		}
		pa->SaveStateTo(*ps);
		for (size_t k = 0; k < table.size(); ++k) {
			const auto& m = table[k];
			if (m.kind == X_) continue;
			if (!same_bytes(k, ba + m.offset, bs + m.state_offset)) Fail("SaveStateTo no copia", m.name);
		}
		std::memcpy(b_before.data(), bb, sizeof(CommandProcessor));
		pb->CopyStateFrom(*ps);
		for (size_t k = 0; k < table.size(); ++k) {
			const auto& m = table[k];
			if (m.kind == X_) {
				if (std::memcmp(bb + m.offset, b_before.data() + m.offset, m.size) != 0) Fail("CopyStateFrom toca un miembro de la cola", m.name);
				continue;
			}
			if (!same_bytes(k, ba + m.offset, bb + m.offset)) Fail("CopyStateFrom no copia", m.name);
		}
		if (!pb->SameState(*ps)) Fail("SameState falso tras copiar", "");
		if (!pb->SameDrawState(*ps)) Fail("SameDrawState falso tras copiar", "");
		// Un cambio de un byte significativo en el procesador o en el estado.
		size_t k;
		do k = rng() % table.size(); while (table[k].kind == X_ && (rng() & 3u) != 0);
		const auto& m      = table[k];
		const bool  in_s   = m.kind != X_ && (rng() & 1u);
		auto*       p      = in_s ? bs + m.state_offset : bb + m.offset;
		const auto  i      = sig[k][rng() % sig[k].size()];
		p[i] ^= 1u;
		++mutations;
		const bool want_state = !(m.kind == R || m.kind == D || m.kind == C);
		const bool want_draw  = m.kind != D;
		const bool got_state  = pb->SameState(*ps);
		const bool got_draw   = pb->SameDrawState(*ps);
		if (got_state != want_state) Fail("SameState no ve el cambio (o ve uno que no debe)", m.name);
		if (got_draw != want_draw) Fail("SameDrawState no ve el cambio (o ve uno que no debe)", m.name);
		detected += !got_state;
		p[i] ^= 1u;
	}
	std::printf("casos %llu, cambios %llu (detectados por SameState %llu), DIFERENCIAS 0\n",
	            static_cast<unsigned long long>(cases), static_cast<unsigned long long>(mutations),
	            static_cast<unsigned long long>(detected));
	return 0;
}

// Hilos (TSan): un estado comun, de solo lectura, que varios hilos copian a su procesador y comparan a la vez (como
// los workers del weave con el estado de partida de una parcela), cada uno cambiando solo el suyo.
static int RunThreads(uint64_t cases, unsigned threads) {
	alignas(CommandProcessor) static unsigned char dummy_renderer[64];
	auto* origin = new CommandProcessor(*reinterpret_cast<RenderContext*>(dummy_renderer), 1);
	origin->GetCtx().SetRenderTargetMask(0x1234u);
	origin->GetShCtx().SetCsWaveSize(64);
	auto* shared = new CommandProcessorState;
	origin->SaveStateTo(*shared);
	std::atomic<uint64_t> bad {0};
	std::vector<std::thread> pool;
	for (unsigned t = 0; t < threads; ++t) {
		pool.emplace_back([&, t] {
			auto* own = new CommandProcessor(*reinterpret_cast<RenderContext*>(dummy_renderer), static_cast<int>(t));
			for (uint64_t c = 0; c < cases; ++c) {
				own->CopyStateFrom(*shared);
				if (!own->SameState(*shared)) bad.fetch_add(1);
				own->SetUserDataMarker((c & 1u) != 0 ? HW::UserSgprType::Region : HW::UserSgprType::Vsharp);
				if (own->SameState(*shared) || own->SameDrawState(*shared)) bad.fetch_add(1);
				CommandProcessorState mine;
				own->SaveStateTo(mine);
				if (!own->SameState(mine)) bad.fetch_add(1);
			}
			delete own;
		});
	}
	for (auto& th: pool) th.join();
	std::printf("hilos %u x %llu casos, DIFERENCIAS %llu\n", threads, static_cast<unsigned long long>(cases),
	            static_cast<unsigned long long>(bad.load()));
	return bad.load() == 0 ? 0 : 1;
}

} // namespace Libs::Graphics

int main(int argc, char** argv) {
	const uint64_t cases = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	if (argc > 2) return Libs::Graphics::RunThreads(cases, static_cast<unsigned>(std::strtoul(argv[2], nullptr, 10)));
	return Libs::Graphics::Run(cases);
}
