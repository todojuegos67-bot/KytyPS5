#pragma once
// (tej-cheque, KYTY_TEJ=4 paso B) Comprobacion F2p por EPOCAS AGREGADAS en el render (sin dependencias del motor: banco
// offline src/local/bench/tej-cheque-bench.cpp).
// El render apunta cada efecto suyo (escritura GPU, escritura CPU, set retirado) UNA vez, en tablas de cubos con la
// ultima epoca (indice del registro de efectos) que escribio en ese cubo: paginas de 64 KiB para escrituras <= 1 MiB y
// regiones de 4 MiB para todas (y aparte las grandes). El TRABAJADOR convierte al cerrar el paquete sus rangos (imagenes,
// lecturas limpias, copias, buffers) y sus sets en listas compactas de cubos. El render solo mira si algun cubo del
// paquete tiene epoca >= la de inicio de la DCB del trabajador: si ninguno, no hubo efecto del render encima (exacto por
// construccion: un solape comparte pagina o region; un cubo compartido por otra direccion solo da falsos positivos, que
// van al recorrido completo de siempre). Si alguno, recorrido completo (RealWhy con los efectos acumulados), igual que antes.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace TejEpoca {

inline constexpr unsigned FineShift = 16, CoarseShift = 22; // 64 KiB, 4 MiB
inline constexpr unsigned FineBits = 14, CoarseBits = 12, SetBits = 16;
inline constexpr uint32_t FineN = 1u << FineBits, CoarseN = 1u << CoarseBits, SetN = 1u << SetBits;
inline constexpr uint64_t SmallMax  = uint64_t {1} << 20; // escritura/rango "pequeno": por paginas
inline constexpr uint64_t MaxCoarse = 256;                // mas regiones: 'enorme' (todo cuenta como tocado)

// Sets: mezcla (manejadores sin orden). Paginas/regiones: indice local + etiqueta exacta (con mezcla pura, el banco daba
// 75 % de falsos positivos por choques de cubos con ~200 regiones escritas por fotograma).
[[nodiscard]] inline uint32_t H(uint64_t x, unsigned bits) { return static_cast<uint32_t>((x * 0x9E3779B97F4A7C15ull) >> (64 - bits)); }
// (indice = pagina + mezcla de sus bits altos: contiguas dentro del mismo bloque siguen contiguas, y los bloques que se
// alinean igual (destinos cada 32 MiB) no caen en los mismos cubos)
[[nodiscard]] inline uint32_t D(uint64_t x, unsigned bits) {
	return static_cast<uint32_t>((x + ((x >> bits) * 0x9E3779B97F4A7C15ull >> 40)) & ((uint64_t {1} << bits) - 1));
}
[[nodiscard]] inline uint32_t T(uint64_t x, unsigned bits) { return static_cast<uint32_t>((x >> bits) & 0x7fffffffu); }

// Cubo con etiqueta (bits altos de la pagina/region): un cubo solo cuenta como tocado para la MISMA pagina, o para
// cualquiera si dos paginas distintas lo escribieron dentro de la ventana viva ('varias', conservador). Lo escrito antes
// de 'floor' (inicio del registro que aun se puede consultar) se sustituye sin mas: ninguna consulta valida lo mira.
struct B {
	uint32_t tag = 0, ep = 0;
};
inline constexpr uint32_t Multi = ~uint32_t {0};
inline void Put(B& b, uint32_t tag, uint32_t ep, uint32_t floor) {
	if (b.ep == 0 || b.ep < floor || b.tag == tag) b.tag = tag;
	else b.tag = Multi;
	b.ep = ep;
}
[[nodiscard]] inline bool Hot(const B& b, uint32_t tag, uint32_t ep) { return b.ep >= ep && (b.tag == tag || b.tag == Multi); }

struct Tab {
	B        fine[FineN] {}, cbig[CoarseN] {}, call[CoarseN] {};
	uint32_t huge = 0, floor = 0;
	void     Clear() { *this = Tab {}; }
	void     Mark(uint64_t a, uint64_t n, uint32_t ep) {
		    if (n == 0) n = 1;
		    const uint64_t e = a + n - 1;
		    if ((e >> CoarseShift) - (a >> CoarseShift) >= MaxCoarse) {
			    huge = ep;
			    return;
		    }
		    for (uint64_t r = a >> CoarseShift; r <= e >> CoarseShift; ++r) Put(call[D(r, CoarseBits)], T(r, CoarseBits), ep, floor);
		    if (n <= SmallMax)
			    for (uint64_t pg = a >> FineShift; pg <= e >> FineShift; ++pg) Put(fine[D(pg, FineBits)], T(pg, FineBits), ep, floor);
		    else
			    for (uint64_t r = a >> CoarseShift; r <= e >> CoarseShift; ++r) Put(cbig[D(r, CoarseBits)], T(r, CoarseBits), ep, floor);
	}
};

// Lista de cubos de un grupo de rangos (la prepara el trabajador; ordenada y sin repetidos).
struct E {
	uint32_t i, tag;
	bool     operator<(const E& o) const { return i != o.i ? i < o.i : tag < o.tag; }
	bool     operator==(const E& o) const { return i == o.i && tag == o.tag; }
};
struct List {
	std::vector<E> fine, cbig, call;
	bool                  all = false; // algun rango enorme: siempre 'tocado'
	void                  Clear() { fine.clear(), cbig.clear(), call.clear(), all = false; }
	void                  Add(uint64_t b, uint64_t e) { // [b, e)
		                 if (e <= b) return;
		                 const uint64_t l = e - 1;
		                 if ((l >> CoarseShift) - (b >> CoarseShift) >= MaxCoarse) {
			                 all = true;
			                 return;
		                 }
		                 if (e - b <= SmallMax) {
			                 for (uint64_t pg = b >> FineShift; pg <= l >> FineShift; ++pg) fine.push_back({D(pg, FineBits), T(pg, FineBits)});
			                 for (uint64_t r = b >> CoarseShift; r <= l >> CoarseShift; ++r) cbig.push_back({D(r, CoarseBits), T(r, CoarseBits)});
		                 } else {
			                 for (uint64_t r = b >> CoarseShift; r <= l >> CoarseShift; ++r) call.push_back({D(r, CoarseBits), T(r, CoarseBits)});
		                 }
	}
	void Finish() {
		const auto u = [](std::vector<E>& v) {
			std::sort(v.begin(), v.end());
			v.erase(std::unique(v.begin(), v.end()), v.end());
		};
		u(fine), u(cbig), u(call);
	}
	// true = algun efecto de 't' con epoca >= ep puede solapar
	[[nodiscard]] bool Hit(const Tab& t, uint32_t ep) const {
		if (all || t.huge >= ep) return true;
		for (const auto& x: fine)
			if (Hot(t.fine[x.i], x.tag, ep)) return true;
		for (const auto& x: cbig)
			if (Hot(t.cbig[x.i], x.tag, ep)) return true;
		for (const auto& x: call)
			if (Hot(t.call[x.i], x.tag, ep)) return true;
		return false;
	}
	[[nodiscard]] size_t Size() const { return fine.size() + cbig.size() + call.size(); }
};

// Lo que el trabajador deja en el paquete: lh = imagenes + lecturas (contra escrituras CPU), lg = lecturas + copias
// (contra escrituras GPU), lb = buffers (escrituras CPU: Before), sets (cubos de los sets que usa).
struct Pk {
	List                  lh, lg, lb;
	std::vector<uint16_t> sets;
	std::vector<uint64_t> sset; // los sets, ordenados (contraste exacto si su cubo esta tocado)
	bool                  ok = false;
	void                  Clear() { lh.Clear(), lg.Clear(), lb.Clear(), sets.clear(), sset.clear(), ok = false; }
};

// Tablas del render (solo su hilo). Epoca de la entrada i del registro = i - rebase + 1 (0 = nunca).
struct State {
	Tab      hw, gw;
	uint32_t sets[SetN] {};
	std::vector<std::pair<uint64_t, uint64_t>> setlog; // (entrada, set) de los sets retirados, en orden
	uint64_t rebase = 0, scan = 0, valid_from = 0;
	bool     init   = false;
	void     Reset(uint64_t at) {
		    hw.Clear(), gw.Clear(), std::memset(sets, 0, sizeof(sets));
		    rebase = scan = valid_from = at, init = true;
	}
	[[nodiscard]] uint32_t Ep(uint64_t i) const { return static_cast<uint32_t>(i - rebase + 1); }
	// kind: 0 escritura GPU, 1 escritura CPU, 2 set retirado
	void Feed(uint64_t i, int kind, uint64_t a, uint64_t n) {
		const uint32_t ep = Ep(i);
		if (kind == 0) gw.Mark(a, n, ep);
		else if (kind == 1) hw.Mark(a, n, ep);
		else sets[H(a, SetBits)] = ep, setlog.emplace_back(i, a);
	}
	// Antes de alimentar [base, end): reinicio si se perdieron entradas sin ver o la epoca se acerca a 2^32.
	void Prepare(uint64_t base, uint64_t end) {
		if (!init) Reset(base);
		if (scan < base) scan = base, valid_from = std::max(valid_from, base);
		if (end - rebase > (uint64_t {1} << 31)) Reset(scan);
		hw.floor = gw.floor = Ep(std::max(base, valid_from));
		if (setlog.size() > 8192 && setlog.front().first < base) { // poda de lo que ya nadie puede consultar
			const auto it = std::lower_bound(setlog.begin(), setlog.end(), std::pair<uint64_t, uint64_t> {base, 0});
			setlog.erase(setlog.begin(), it);
		}
	}
	struct R {
		bool lost, hit_h, hit_g, hit_b, hit_s;
	};
	// from: inicio del registro al empezar el trabajador la DCB. lost: las tablas no cubren desde 'from'.
	[[nodiscard]] R Check(const Pk& p, uint64_t from) const {
		if (from < valid_from) return {true, true, true, true, true};
		const uint32_t ep = Ep(from);
		bool           hs = false;
		for (const auto i: p.sets)
			if (sets[i] >= ep) {
				hs = true;
				break;
			}
		if (hs) { // contraste exacto: los sets retirados desde 'from' contra los del paquete (ordenados)
			hs = false;
			for (auto it = std::lower_bound(setlog.begin(), setlog.end(), std::pair<uint64_t, uint64_t> {from, 0});
			     it != setlog.end() && !hs; ++it)
				hs = std::binary_search(p.sset.begin(), p.sset.end(), it->second);
		}
		return {false, p.lh.Hit(hw, ep), p.lg.Hit(gw, ep), p.lb.Hit(hw, ep), hs};
	}
};

} // namespace TejEpoca
