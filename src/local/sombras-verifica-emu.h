#pragma once
// (12-12 c2-diag) Con KYTY_SOMBRAS_VERIFICA=1: el sesgo que el EMULADOR aplica de verdad (estado del CP, como
// renderDraw.cpp) a los draws del juego con VS 9c5f1fe2d67ef309 en cada cascada: cull, enables, PA_SU_POLY_OFFSET_*
// (escala/desplazamiento de delante y de detras, clamp, formato float). Linea [sombras-verifica-emu] cada 5 s con los
// estados distintos (los 6 mas vistos por cascada). Comparar con [sombras-verifica-nat] (el sesgo del nativo en los
// draws distintos). Apagado: un bool estatico por DRAW_INDEX_INDIRECT. Solo hilo de la GPU (sin cerrojos).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <vector>
#include <algorithm>

namespace SombrasVerificaEmu {
inline bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_VERIFICA"); return v != nullptr && v[0] == '1'; }();
	return on;
}
struct Clave {
	uint32_t c, cull_f, cull_b, en_f, en_b, flt, fs, fo, bs, bo, cl;
	bool operator==(const Clave&) const = default;
};
struct Hash {
	size_t operator()(const Clave& k) const {
		uint64_t h = 1469598103934665603ull;
		const auto* b = reinterpret_cast<const uint8_t*>(&k);
		for (size_t i = 0; i < sizeof(k); ++i) h = (h ^ b[i]) * 1099511628211ull;
		return static_cast<size_t>(h);
	}
};
inline std::unordered_map<Clave, uint64_t, Hash>& Mapa() {
	static std::unordered_map<Clave, uint64_t, Hash> m;
	return m;
}
inline std::unordered_map<uint64_t, bool>& Vs() { // (direccion del VS -> es 9c5f1fe2)
	static std::unordered_map<uint64_t, bool> m;
	return m;
}
inline uint32_t F(float f) {
	uint32_t u = 0;
	std::memcpy(&u, &f, 4);
	return u;
}
inline float U(uint32_t u) {
	float f = 0;
	std::memcpy(&f, &u, 4);
	return f;
}
inline void Nota(int c, bool cull_f, bool cull_b, bool en_f, bool en_b, bool flt, float fs, float fo, float bs, float bo, float cl) {
	if (c < 0 || c > 3) return;
	auto& m = Mapa();
	if (m.size() > 4096) return;
	++m[Clave {static_cast<uint32_t>(c), cull_f, cull_b, en_f, en_b, flt, F(fs), F(fo), F(bs), F(bo), F(cl)}];
	static auto ult = std::chrono::steady_clock::now();
	const auto  ahora = std::chrono::steady_clock::now();
	if (ahora - ult < std::chrono::seconds(5)) return;
	ult = ahora;
	std::vector<std::pair<Clave, uint64_t>> v(m.begin(), m.end());
	std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first.c != b.first.c ? a.first.c < b.first.c : a.second > b.second; });
	uint32_t por_c[4] {};
	for (const auto& [k, n]: v) {
		if (por_c[k.c]++ >= 6) continue;
		std::printf("[sombras-verifica-emu] VS 9c5f1fe2 cascada %u: draws %llu | cull frente %u detras %u | sesgo frente %u detras %u | "
		            "float %u | frente escala %g desp %g | detras escala %g desp %g | clamp %g\n",
		            k.c, static_cast<unsigned long long>(n), k.cull_f, k.cull_b, k.en_f, k.en_b, k.flt, U(k.fs), U(k.fo), U(k.bs),
		            U(k.bo), U(k.cl));
	}
}
} // namespace SombrasVerificaEmu
