// Link stubs for emu_barrier_layer_sim.cpp: diagnostics only (no decision logic).
#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string_view>
namespace Common {
int DbgExitHandler(char const* file, int line, std::string_view text) {
	std::fprintf(stderr, "EXIT %s:%d %.*s\n", file, line, int(text.size()), text.data());
	std::abort();
}
void DbgExit(int status) { std::exit(status); }
} // namespace Common
namespace Libs::Graphics {
const std::source_location* CurrentBarrierSite() noexcept { return nullptr; }
} // namespace Libs::Graphics
