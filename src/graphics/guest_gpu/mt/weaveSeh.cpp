// (int-compila1-fix) mt/weaveSeh.h: una llamada protegida con SEH para los hilos del weave.
#include "graphics/guest_gpu/mt/weaveSeh.h"

#include "common/hostException.h"

#include <cstdio>
#include <cstring>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Libs::Graphics::Mt::WeaveSeh {

#if defined(_WIN32)
namespace {

// En el filtro: solo copiar (sin reservar memoria ni tomar cerrojos: la pila del hilo puede estar en cualquier estado).
int Filtro(EXCEPTION_POINTERS* ep, Fallo& f) noexcept {
	const EXCEPTION_RECORD* r = ep != nullptr ? ep->ExceptionRecord : nullptr;
	if (r == nullptr) return EXCEPTION_CONTINUE_SEARCH;
	if (r->ExceptionCode == 0xC00000FDu /* pila */ || r->ExceptionCode == 0x80000003u /* ruptura */) return EXCEPTION_CONTINUE_SEARCH;
	f.codigo = static_cast<uint32_t>(r->ExceptionCode);
	f.dir    = reinterpret_cast<uint64_t>(r->ExceptionAddress);
	if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2) {
		f.acceso     = static_cast<uint32_t>(r->ExceptionInformation[0]);
		f.acceso_dir = static_cast<uint64_t>(r->ExceptionInformation[1]);
	}
	return EXCEPTION_EXECUTE_HANDLER;
}

bool Protegida(Fn fn, void* ctx, Fallo& f) {
	__try {
		fn(ctx);
		return true;
	} __except (Filtro(GetExceptionInformation(), f)) {
		return false;
	}
}

} // namespace

bool Llama(Fn fn, void* ctx, Fallo& f) {
	++Common::HostException::t_seh_propio;
	const bool ok = Protegida(fn, ctx, f);
	--Common::HostException::t_seh_propio;
	if (!ok) { // (fuera del filtro, la pila ya deshecha hasta aqui) el modulo y su base
		HMODULE m = nullptr;
		if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		                       reinterpret_cast<LPCSTR>(f.dir), &m) != FALSE &&
		    m != nullptr) {
			f.base = reinterpret_cast<uint64_t>(m);
			char ruta[MAX_PATH] {};
			if (GetModuleFileNameA(m, ruta, MAX_PATH) != 0) {
				const char* nombre = std::strrchr(ruta, '\\');
				nombre             = nombre != nullptr ? nombre + 1 : ruta;
				std::snprintf(f.modulo, sizeof f.modulo, "%s", nombre);
			}
		}
	}
	return ok;
}
#else
bool Llama(Fn fn, void* ctx, Fallo& /*f*/) {
	fn(ctx);
	return true;
}
#endif

int Describe(const Fallo& f, char* s, size_t n) noexcept {
	if (n == 0) return 0;
	const char* tipo = f.codigo == 0xC0000005u ? "acceso a memoria" : f.codigo == 0xE06D7363u ? "excepcion de C++" : f.codigo == 0xC0000094u ? "division por cero" : "excepcion";
	int k = std::snprintf(s, n, "%s, codigo 0x%08x en 0x%016llx", tipo, f.codigo, static_cast<unsigned long long>(f.dir));
	if (k > 0 && static_cast<size_t>(k) < n) {
		if (f.base != 0)
			k += std::snprintf(s + k, n - k, " = %s+0x%llx (base 0x%llx, para el .map)", f.modulo[0] != '\0' ? f.modulo : "?",
			                   static_cast<unsigned long long>(f.dir - f.base), static_cast<unsigned long long>(f.base));
		else
			k += std::snprintf(s + k, n - k, " (fuera de los modulos)");
	}
	if (f.codigo == 0xC0000005u && k > 0 && static_cast<size_t>(k) < n)
		k += std::snprintf(s + k, n - k, ", %s en 0x%016llx", f.acceso == 1 ? "escritura" : f.acceso == 8 ? "ejecucion" : "lectura",
		                   static_cast<unsigned long long>(f.acceso_dir));
	return k;
}

} // namespace Libs::Graphics::Mt::WeaveSeh
