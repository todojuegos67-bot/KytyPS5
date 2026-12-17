#!/bin/bash
# wolv-weave-b pieza (e): simulacion de los executors por hilo con el codigo REAL (weave-executors.h entero; el enrutado
# de RenderContext y WeaveForgetCarried se extraen del texto de renderContext.h y render.h). Uso: run.sh [tsan]
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); D=$(mktemp -d /tmp/sim-exec.XXXX); S=$(dirname "$(readlink -f "$0")")
mkdir -p $D/graphics/host_gpu/renderer $D/common
RC=$W/src/graphics/host_gpu/renderer/renderContext.h; RH=$W/src/graphics/host_gpu/renderer/render.h
route=$(awk '/wolv-weave-b \(e\): the calling thread/{p=1} p{print} /ThreadExecutors\(\) noexcept/{exit}' $RC)
tls=$(grep -E 'inline static thread_local const Executors\* t_executors = nullptr;' $RC)
forget=$(awk '/void WeaveForgetCarried\(\) noexcept \{/{p=1} p{print} p&&/^\t\}$/{exit}' $RH)
case "${BUGX:-0}" in
 4) forget=$(printf '%s\n' "$forget" | grep -v -e 'm_replay.valid        = false;' -e 'generation++') ;;  # olvida la base de repeticion (y la generacion que tambien la invalida)
 5) route=$(printf '%s\n' "$route" | sed 's/Weave::Enabled() && //') ;;            # sin la puerta del interruptor
 6) forget=$(printf '%s\n' "$forget" | grep -v 'InvalidateDrawPushDelta();') ;;     # olvida el push delta
esac
[ -n "$route" ] && [ -n "$tls" ] && [ -n "$forget" ] || { echo "no se pudo extraer el codigo real"; exit 1; }
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n' > $D/common/assert.h
cat > $D/graphics/host_gpu/renderer/render.h <<H
#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace Libs::Graphics {
class RenderContext;
class RenderExecutor {
public:
	explicit RenderExecutor(RenderContext&) {}
	struct { bool valid = false, census_valid = false; uint64_t key = 0, gen = 0; } m_replay;
	struct { bool writes_valid = false, push_valid = false, bindless_valid = false; uint64_t key = 0; } m_draw_push;
	void InvalidateDrawPushDelta() { m_draw_push.writes_valid = m_draw_push.push_valid = m_draw_push.bindless_valid = false; }
	struct DD { bool valid = false, writes_valid = false; uint64_t key = 0; };
	DD m_dispatch_delta; std::array<DD, 4> m_draw_delta; const DD* m_delta_reuse = nullptr;
	struct { uint64_t generation = 0; } m_last_commit;
$forget
	// Modelo de un draw: lo que se reutiliza de lo que el executor lleva de un draw al siguiente.
	void Draw(uint64_t key, std::vector<uint64_t>& out) {
		uint64_t code = key * 8;
		if (m_replay.valid && m_replay.key == key && m_replay.gen == m_last_commit.generation) code |= 1;
		if (m_draw_push.writes_valid && m_draw_push.key == (key & 7)) code |= 2;
		auto& d = m_draw_delta[key & 3];
		if (d.valid && d.key == (key >> 2)) code |= 4;
		if ((key & 15) == 0) m_last_commit.generation++; // un commit nuevo
		m_replay = {true, true, key, m_last_commit.generation};
		m_draw_push.writes_valid = true; m_draw_push.key = key & 7;
		d.valid = d.writes_valid = true; d.key = key >> 2;
		out.push_back(code);
	}
};
}
H
cat > $D/graphics/host_gpu/renderer/renderContext.h <<H
#pragma once
#include "graphics/host_gpu/renderer/render.h"
#include "weave.h"
namespace Libs::Graphics {
class RenderContext {
public:
	RenderContext(): m_render_executor(*this) {}
$route
private:
	$tls
	RenderExecutor m_render_executor;
};
}
H
CXX=${CXX:-g++}; FL="-std=c++20 -O2 -pthread -I$D -I$W/src -I$W/src/local"
[ "${1:-}" = tsan ] && FL="$FL -fsanitize=thread -g -O1"
$CXX $FL ${EXTRA:-} $S/sim.cpp -o $D/sim && $D/sim ${ARGS:-}
