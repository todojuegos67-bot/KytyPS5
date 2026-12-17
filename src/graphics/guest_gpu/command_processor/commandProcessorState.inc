// wolv-weave-b (KYTY_WEAVE): el estado copiable y comparable del procesador de comandos.
// Adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, graphicsRun.cpp: SaveStateTo, CopyStateFrom, SameState,
// SameDrawState, CopyStateParts), GPL-2, a los miembros de Wolverine (commandProcessor.h: KYTY_CP_STATE_MEMBERS).
// Lo incluye graphicsRun.cpp (y tools/weave-b/sim-estado, que lo prueba contra un modelo de referencia). Solo lo
// llama el weave: con KYTY_WEAVE apagado nada de esto se ejecuta.

#include "graphics/guest_gpu/command_processor/commandProcessor.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <string_view>

namespace Libs::Graphics {

namespace CommandProcessorStateDetail {
// Un miembro, en los dos sentidos: la RAM de constantes es un arreglo C en el procesador y un std::array en el estado.
template <typename T>
inline void CopyMember(T& to, const T& from) {
	to = from;
}
template <size_t N>
inline void CopyMember(uint32_t (&to)[N], const std::array<uint32_t, N>& from) {
	std::memcpy(to, from.data(), sizeof(to));
}
template <size_t N>
inline void CopyMember(std::array<uint32_t, N>& to, const uint32_t (&from)[N]) {
	std::memcpy(to.data(), from, sizeof(from));
}
template <typename T>
[[nodiscard]] inline bool SameMember(const T& a, const T& b) {
	return a == b;
}
template <size_t N>
[[nodiscard]] inline bool SameMember(const uint32_t (&a)[N], const std::array<uint32_t, N>& b) {
	return std::memcmp(a, b.data(), sizeof(a)) == 0;
}
} // namespace CommandProcessorStateDetail

// Cada miembro de CommandProcessorState, en su orden (la misma lista que lo declara).
template <typename To, typename From>
void CommandProcessor::CopyStateParts(To& to, const From& from) {
#define KYTY_CP_STATE_COPY(kind, type, name, init) CommandProcessorStateDetail::CopyMember(to.name, from.name);
	KYTY_CP_STATE_MEMBERS(KYTY_CP_STATE_COPY)
#undef KYTY_CP_STATE_COPY
}

void CommandProcessor::SaveStateTo(CommandProcessorState& state) const {
	CopyStateParts(state, *this);
}

void CommandProcessor::CopyStateFrom(const CommandProcessorState& state) {
	CopyStateParts(*this, state);
}

// (Clase D: el estado de draw. R, C y N no entran aqui.)
#define KYTY_CP_STATE_SAME_R(name)
#define KYTY_CP_STATE_SAME_C(name)
#define KYTY_CP_STATE_SAME_N(name)
#define KYTY_CP_STATE_SAME_D(name) && CommandProcessorStateDetail::SameMember(name, other.name)
#define KYTY_CP_STATE_SAME_DRAW(kind, type, name, init) KYTY_CP_STATE_SAME_##kind(name)
bool CommandProcessor::SameDrawState(const CommandProcessorState& other) const {
	return true KYTY_CP_STATE_MEMBERS(KYTY_CP_STATE_SAME_DRAW);
}
#undef KYTY_CP_STATE_SAME_DRAW
#undef KYTY_CP_STATE_SAME_D

// (Clases R y C, y SameDrawState para las D; N no se compara.)
#define KYTY_CP_STATE_SAME_D(name)
#undef KYTY_CP_STATE_SAME_R
#undef KYTY_CP_STATE_SAME_C
#define KYTY_CP_STATE_SAME_R(name) && CommandProcessorStateDetail::SameMember(name, other.name)
#define KYTY_CP_STATE_SAME_C(name) && CommandProcessorStateDetail::SameMember(name, other.name)
#define KYTY_CP_STATE_SAME_ALL(kind, type, name, init) KYTY_CP_STATE_SAME_##kind(name)
bool CommandProcessor::SameState(const CommandProcessorState& other) const {
	return SameDrawState(other) KYTY_CP_STATE_MEMBERS(KYTY_CP_STATE_SAME_ALL);
}
#undef KYTY_CP_STATE_SAME_ALL
#undef KYTY_CP_STATE_SAME_R
#undef KYTY_CP_STATE_SAME_C
#undef KYTY_CP_STATE_SAME_D
#undef KYTY_CP_STATE_SAME_N

// wolv-weave-b (2h): weaveTurn.cpp, al abrir una parcela (commandProcessor.h).
namespace CommandProcessorStateDetail {
[[nodiscard]] constexpr bool WeaveIgnored(std::string_view name) {
	return name == "m_de_count" || name == "m_ce_count" || name == "m_multi_draw_defer" ||
	       name == "m_multi_draw_deferred" || name == "m_synthetic_occlusion_counter";
}
} // namespace CommandProcessorStateDetail
#define KYTY_CP_STATE_DIFF_R(name)                                                                                      \
	if (!CommandProcessorStateDetail::WeaveIgnored(#name) && !CommandProcessorStateDetail::SameMember(name, other.name)) \
		return #name;
#define KYTY_CP_STATE_DIFF_D(name) KYTY_CP_STATE_DIFF_R(name)
#define KYTY_CP_STATE_DIFF_C(name)
#define KYTY_CP_STATE_DIFF_N(name)
#define KYTY_CP_STATE_DIFF(kind, type, name, init) KYTY_CP_STATE_DIFF_##kind(name)
const char* CommandProcessor::WeaveDrawDifference(const CommandProcessorState& other) const {
	KYTY_CP_STATE_MEMBERS(KYTY_CP_STATE_DIFF)
	return nullptr;
}
#undef KYTY_CP_STATE_DIFF
#undef KYTY_CP_STATE_DIFF_R
#undef KYTY_CP_STATE_DIFF_D
#undef KYTY_CP_STATE_DIFF_C
#undef KYTY_CP_STATE_DIFF_N

} // namespace Libs::Graphics
