#pragma once
// KYTY_DETECTOR_GLITCH=1 (diagnostico): nucleo sin dependencias del detector de glitches sobre la
// imagen presentada reducida (por defecto 320x180, blit lineal: cada pixel es la media de un
// bloque de 8x8 a 1440p). Se prueba igual fuera del emulador (tools/caja-negra-sim).
//
// Trabaja por celdas de 8x8 pixeles reducidos (40x22 celdas). Un fotograma se juzga cuando llega el
// siguiente (para "aparece un fotograma y se va" hacen falta n-2, n-1 y n). Detecta:
//  - reserva: color de depuracion puro (azul, rojo o magenta: un canal >= 230 y los otros <= 25;
//    magenta: R y B >= 230, G <= 25) en >= 24 pixeles de una celda, >= 48 en la imagen, y nuevo
//    (en n-2 habia menos de la mitad);
//  - plano: celda de color plano y muy saturado (triangulo verde) que difiere mucho de su entorno
//    (al menos 2 celdas juntas);
//  - rayas: columnas reducidas que difieren de sus dos vecinas en el mismo sentido a lo largo de casi
//    toda una franja (4 o mas columnas asi en 16);
//  - negro/blanco: fotograma casi entero negro o blanco entre dos que no lo son (un solo fotograma);
//  - nan: celda negra pura (NaN escrito como 0 en la salida UNORM) que en n-2 no era oscura (luma
//    media >= 25), sin que la imagen entera se vaya a negro (en la salida de 8 bits NaN/Inf no se distinguen de otra forma);
//  - parpadeo: celda que cambia mucho en n-1 y vuelve en n a lo que era en n-2 (hasta un 40 % de
//    la pantalla; mas es un destello global, que solo cuenta si es negro/blanco entero).
// La vineta, el bloom y la noche no disparan: los umbrales exigen colores puros, planos saturados o
// cambios de ida y vuelta grandes en un fotograma, no niveles oscuros ni gradientes suaves.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace Kyty::GlitchCore {

inline constexpr uint32_t Width = 320, Height = 180, Cell = 8, CellsX = Width / Cell,
                          CellsY = Height / Cell; // 40 x 22 (las 4 filas de abajo no cuentan)
inline constexpr uint32_t Cells = CellsX * CellsY;

enum Kind : uint32_t {
	KindDebugColor = 1u << 0u,
	KindFlat       = 1u << 1u,
	KindStripes    = 1u << 2u,
	KindBlackWhite = 1u << 3u,
	KindNan        = 1u << 4u,
	KindFlicker    = 1u << 5u,
};

inline const char* KindName(uint32_t k) {
	switch (k) {
		case KindDebugColor: return "color-reserva";
		case KindFlat: return "plano-anomalo";
		case KindStripes: return "rayas";
		case KindBlackWhite: return "negro-blanco";
		case KindNan: return "nan-negro";
		case KindFlicker: return "parpadeo";
		default: return "?";
	}
}

struct CellStats {
	std::array<int16_t, 3> mean {}; // media RGB
	uint8_t                lmin = 0, lmax = 0;
	uint8_t                chroma = 0;  // max-min de los canales de la media
	uint8_t                debug  = 0;  // pixeles de color de reserva (0..64)
	uint8_t                flat   = 0;  // 1: rango por canal <= 3
	uint8_t                pad    = 0;
};

struct FrameStats {
	std::array<CellStats, Cells> cells {};
	uint32_t                     dark = 0, bright = 0; // pixeles luma < 6 / > 249
	uint32_t                     debug_total = 0;       // pixeles de color de reserva
	std::array<uint8_t, Width * Height> luma {};
	uint32_t                     stripes_mask = 0;      // bandas (de 4) con rayas
	bool                         valid        = false;
};

struct Result {
	uint32_t kinds = 0;
	// Rectangulo en celdas [x0,x1] x [y0,y1] (inclusive) del primer hallazgo.
	uint32_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	uint32_t cells = 0; // celdas afectadas
};

inline uint32_t Luma(const uint8_t* p) { return (p[0] * 54u + p[1] * 183u + p[2] * 19u) >> 8u; }

inline bool DebugPixel(const uint8_t* p) {
	// Azul, rojo o magenta puros: G <= 25, y R y B cada uno <= 25 o >= 230, con al menos uno alto.
	const uint32_t r = p[0], g = p[1], b = p[2];
	const uint32_t r_hi = r >= 230u, r_lo = r <= 25u, b_hi = b >= 230u, b_lo = b <= 25u;
	return (g <= 25u) & (r_hi | r_lo) & (b_hi | b_lo) & (r_hi | b_hi);
}

// Estadisticas de un fotograma RGBA8 Width x Height (una pasada; ~0,1 ms).
inline void Measure(const uint8_t* rgba, FrameStats& out) {
	out.dark = out.bright = out.debug_total = 0;
	for (uint32_t i = 0; i < Width * Height; i++) out.luma[i] = static_cast<uint8_t>(Luma(rgba + i * 4u));
	for (uint32_t cy = 0; cy < CellsY; cy++) {
		for (uint32_t cx = 0; cx < CellsX; cx++) {
			uint32_t sum[4] = {0, 0, 0, 0};
			uint8_t  cmin[4] = {255, 255, 255, 255}, cmax[4] = {0, 0, 0, 0};
			uint32_t lmin = 255, lmax = 0, debug = 0, dark = 0, bright = 0;
			for (uint32_t y = cy * Cell; y < cy * Cell + Cell; y++) {
				const uint8_t* row = rgba + (static_cast<size_t>(y) * Width + cx * Cell) * 4u;
				const uint8_t* lr  = out.luma.data() + static_cast<size_t>(y) * Width + cx * Cell;
				for (uint32_t x = 0; x < Cell * 4u; x++) { // 8 pixeles RGBA: el compilador lo vectoriza
					const uint8_t v = row[x];
					sum[x & 3u] += v;
					cmin[x & 3u] = cmin[x & 3u] < v ? cmin[x & 3u] : v;
					cmax[x & 3u] = cmax[x & 3u] > v ? cmax[x & 3u] : v;
				}
				for (uint32_t x = 0; x < Cell; x++) {
					const uint32_t l = lr[x];
					lmin             = lmin < l ? lmin : l;
					lmax             = lmax > l ? lmax : l;
					dark += l < 6 ? 1u : 0u;
					bright += l > 249 ? 1u : 0u;
					debug += DebugPixel(row + x * 4u) ? 1u : 0u;
				}
			}
			out.dark += dark;
			out.bright += bright;
			CellStats& s = out.cells[cy * CellsX + cx];
			for (uint32_t c = 0; c < 3; c++) s.mean[c] = static_cast<int16_t>(sum[c] / (Cell * Cell));
			s.lmin   = static_cast<uint8_t>(lmin);
			s.lmax   = static_cast<uint8_t>(lmax);
			const int hi = std::max({s.mean[0], s.mean[1], s.mean[2]});
			const int lo = std::min({s.mean[0], s.mean[1], s.mean[2]});
			s.chroma = static_cast<uint8_t>(hi - lo);
			s.debug  = static_cast<uint8_t>(debug);
			out.debug_total += debug;
			s.flat   = (cmax[0] - cmin[0] <= 3 && cmax[1] - cmin[1] <= 3 && cmax[2] - cmin[2] <= 3) ? 1 : 0;
		}
	}
	// Rayas: por franja de 44 filas, columnas que difieren de sus dos vecinas en el mismo sentido
	// (> 40 de luma) en >= 85 % de las filas; 4 o mas en una ventana de 16 columnas.
	out.stripes_mask = 0;
	constexpr uint32_t Band = 44;
	for (uint32_t band = 0; band < Height / Band; band++) {
		std::array<uint8_t, Width> hits {};
		for (uint32_t y = band * Band; y < band * Band + Band; y++) {
			const uint8_t* l = out.luma.data() + static_cast<size_t>(y) * Width;
			for (uint32_t x = 1; x + 1 < Width; x++) {
				const int c = l[x], a = l[x - 1], b = l[x + 1];
				hits[x] += ((c - a > 40 && c - b > 40) || (a - c > 40 && b - c > 40)) ? 1u : 0u;
			}
		}
		uint32_t window = 0;
		for (uint32_t x = 0; x < Width; x++) {
			const uint32_t col = hits[x] * 100u >= Band * 85u ? 1u : 0u;
			window += col;
			if (x >= 16) window -= (hits[x - 16] * 100u >= Band * 85u ? 1u : 0u);
			if (window >= 4) {
				out.stripes_mask |= 1u << band;
				break;
			}
		}
	}
	out.valid = true;
}

inline int MaxDiff(const CellStats& a, const CellStats& b) {
	return std::max({std::abs(a.mean[0] - b.mean[0]), std::abs(a.mean[1] - b.mean[1]),
	                 std::abs(a.mean[2] - b.mean[2])});
}

inline int MeanLuma(const CellStats& s) { return (s.mean[0] * 54 + s.mean[1] * 183 + s.mean[2] * 19) >> 8; }

// Juzga el fotograma `mid` (n-1) con `prev` (n-2) y `next` (n).
inline Result Judge(const FrameStats& prev, const FrameStats& mid, const FrameStats& next) {
	Result r;
	std::array<uint8_t, Cells> hit {};
	const auto add = [&](uint32_t kind, uint32_t i) {
		r.kinds |= kind;
		hit[i] = 1;
	};
	constexpr uint32_t Px = Width * (CellsY * Cell);
	// Negro/blanco entero de un solo fotograma.
	const auto whole = [&](const FrameStats& f) { return f.dark * 100u >= Px * 97u || f.bright * 100u >= Px * 97u; };
	const auto mostly = [&](const FrameStats& f) { return f.dark * 100u >= Px * 60u || f.bright * 100u >= Px * 60u; };
	if (whole(mid) && !mostly(prev) && !mostly(next)) {
		r.kinds |= KindBlackWhite;
		for (auto& h: hit) h = 1;
	}
	uint32_t flicker = 0;
	std::array<uint8_t, Cells> flick {};
	for (uint32_t cy = 0; cy < CellsY; cy++) {
		for (uint32_t cx = 0; cx < CellsX; cx++) {
			const uint32_t   i = cy * CellsX + cx;
			const CellStats& c = mid.cells[i];
			if (c.debug >= 24 && mid.debug_total >= 48 && prev.debug_total * 2u < mid.debug_total) {
				add(KindDebugColor, i); // nuevo: lo que ya estaba en n-2 es del decorado o ya se apunto
			}
			// Vecinos (4).
			int      n_count = 0, n_bright = 0, n_far = 0;
			const int dx[4] = {-1, 1, 0, 0}, dy[4] = {0, 0, -1, 1};
			for (int k = 0; k < 4; k++) {
				const int x = static_cast<int>(cx) + dx[k], y = static_cast<int>(cy) + dy[k];
				if (x < 0 || y < 0 || x >= static_cast<int>(CellsX) || y >= static_cast<int>(CellsY)) continue;
				const CellStats& o = mid.cells[static_cast<uint32_t>(y) * CellsX + static_cast<uint32_t>(x)];
				n_count++;
				n_bright += MeanLuma(o) >= 25 ? 1 : 0;
				n_far += MaxDiff(o, c) > 80 ? 1 : 0;
			}
			if (c.flat != 0 && c.chroma >= 120 && MeanLuma(c) > 40 && n_far >= 2) {
				// Plano saturado distinto de su entorno: cuenta si tiene una celda igual al lado.
				for (int k = 0; k < 4; k++) {
					const int x = static_cast<int>(cx) + dx[k], y = static_cast<int>(cy) + dy[k];
					if (x < 0 || y < 0 || x >= static_cast<int>(CellsX) || y >= static_cast<int>(CellsY)) continue;
					const CellStats& o = mid.cells[static_cast<uint32_t>(y) * CellsX + static_cast<uint32_t>(x)];
					if (o.flat != 0 && MaxDiff(o, c) <= 6) {
						add(KindFlat, i);
						break;
					}
				}
			}
			if (prev.valid && c.lmax <= 3 && n_bright >= 1 && MeanLuma(prev.cells[i]) >= 25 && mid.dark * 100u < Px * 60u) {
				add(KindNan, i);
			}
			if (prev.valid && next.valid) {
				const int d1 = MaxDiff(c, prev.cells[i]), d2 = MaxDiff(c, next.cells[i]),
				          d0 = MaxDiff(next.cells[i], prev.cells[i]);
				if (d1 > 70 && d2 > 70 && d0 < 25) {
					flick[i] = 1;
					flicker++;
				}
			}
		}
	}
	if (flicker > 0 && flicker * 100u <= Cells * 40u) {
		for (uint32_t i = 0; i < Cells; i++) {
			if (flick[i] != 0) add(KindFlicker, i);
		}
	}
	if (mid.stripes_mask != 0 && (prev.stripes_mask & mid.stripes_mask) != mid.stripes_mask) {
		// Rayas nuevas (las que ya estaban en n-2 se apuntaron entonces o son del decorado).
		r.kinds |= KindStripes;
		for (uint32_t band = 0; band < 4; band++) {
			if ((mid.stripes_mask >> band & 1u) == 0) continue;
			for (uint32_t cy = band * 44u / Cell; cy < std::min<uint32_t>(CellsY, (band + 1) * 44u / Cell + 1u); cy++) {
				for (uint32_t cx = 0; cx < CellsX; cx++) hit[cy * CellsX + cx] = 1;
			}
		}
	}
	if (r.kinds != 0) {
		r.x0 = CellsX;
		r.y0 = CellsY;
		for (uint32_t i = 0; i < Cells; i++) {
			if (hit[i] == 0) continue;
			r.cells++;
			const uint32_t x = i % CellsX, y = i / CellsX;
			r.x0 = std::min(r.x0, x);
			r.y0 = std::min(r.y0, y);
			r.x1 = std::max(r.x1, x);
			r.y1 = std::max(r.y1, y);
		}
	}
	return r;
}

} // namespace Kyty::GlitchCore
