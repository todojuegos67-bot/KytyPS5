// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (mando-xbox) El dibujo del mando de la pantalla de controles (Ajustes > Controles: un DualSense dibujado con lineas y
// las lineas guia hacia cada etiqueta) se cambia por un mando de Xbox dibujado con el mismo estilo cuando los iconos
// de botones son de Xbox (ButtonIcons::UseXbox(): KYTY_BUTTON_ICONS / mando conectado). Sin tocar el codigo del juego
// ni copiar el atlas: los pixeles se cambian en memoria al leer el archivo, como los scripts de niebla / pvp-bots.
//
// [archivos del juego 01.007.000; eboot]
// * ui/scripts/_cmn/uistartmenu.cgpr (ControllerSettings / ControllerDiagram): un Quad con la textura
//   "Tex_Settings_Controller_Diagram_A" (y _B, _C: los esquemas que cambia DiagramToggle, SETTINGS_POPUP_DIAGRAM_TOGGLE_*),
//   tenido con MainUIColor igual que los textos; las etiquetas son textos aparte (SETTINGS_CONTROLS_STANDARD_L2, L1,
//   DPAD_U, DPAD_L, DPAD_D, DPAD_R, ANALOG_L, Options ... en ese orden), en filas fijas: no se mueven.
// * Esas texturas son entradas del atlas ui/textures/_ps5/global.ctal (clave = FNV-1a 32 del nombre en mayusculas,
//   4 esquinas u,v y pagina) dentro de ui/textures/_ps5/_ps5/global_pages.ctxr: 65 bytes de cabecera, 5 paginas de
//   4096 x 4096 RGBA8 sRGB premultiplicado sin mips (T#: SW_64KB_S, mosaico standard64 de 64 KiB, 128 x 128) y 12 bytes
//   de cola "RTXT". Las tres: pagina 0, 1300 x 876 cada una: A (2370,2060), B (4,3068), C (1312,3068).
// * Original: lineas blancas (rgb = alfa) de ~2 px, alfa ~214 en el cuerpo y 255 en las lineas guia, sobre alfa 0.
// Aqui: la misma caja, formato y estilo; el mando Xbox y sus lineas guia (que acaban en el boton Xbox de cada fila)
// salen de mando-xbox-data.h (alfa en RLE, ~220 KB). Solo se escriben los pixeles de esas tres cajas; el resto del
// atlas queda tal cual. Con PlayStation: nada cambia (una comparacion del nombre por lectura).
#pragma once

#include "iconos-botones.h"
#include "mando-xbox-data.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace MandoXbox {

namespace Detail {

constexpr int      kW = 1300, kH = 876, kPage = 4096, kHeader = 65;
constexpr uint64_t kPageBytes = static_cast<uint64_t>(kPage) * kPage * 4;

struct Box {
	int            x0, y0, page;
	const uint8_t* rle;
	uint32_t       rle_size;
};
inline const std::array<Box, 3>& Boxes() {
	static const std::array<Box, 3> b {{{2370, 2060, 0, MandoXboxData::kA, MandoXboxData::kASize},
	                                    {4, 3068, 0, MandoXboxData::kB, MandoXboxData::kBSize},
	                                    {1312, 3068, 0, MandoXboxData::kC, MandoXboxData::kCSize}}};
	return b;
}

inline uint32_t Swizzle64(uint32_t x, uint32_t y) { // standard 64 KiB, 4-byte elements (gpu_tiler_standard64.inc)
	return ((x << 2) & 0x00cu) ^ ((x << 5) & 0x080u) ^ ((x << 6) & 0x200u) ^ ((x << 7) & 0x800u) ^ ((x << 8) & 0x2000u) ^ ((x << 9) & 0x8000u) ^
	       ((y << 4) & 0x070u) ^ ((y << 5) & 0x100u) ^ ((y << 6) & 0x400u) ^ ((y << 7) & 0x1000u) ^ ((y << 8) & 0x4000u);
}

// The three alpha planes (kW x kH each), decoded once, the first time the atlas is read in Xbox mode.
inline const std::vector<uint8_t>& Alpha(int i) {
	static std::once_flag                       once;
	static std::array<std::vector<uint8_t>, 3> planes;
	std::call_once(once, [] {
		for (int k = 0; k < 3; k++) {
			const auto& b = Boxes()[k];
			auto&       p = planes[k];
			p.assign(static_cast<size_t>(kW) * kH, 0);
			uint32_t pos = 0;
			size_t   at  = 0;
			const auto varint = [&](uint32_t* v) {
				*v = 0;
				for (int s = 0; pos < b.rle_size; s += 7) {
					const uint8_t c = b.rle[pos++];
					*v |= static_cast<uint32_t>(c & 0x7f) << s;
					if ((c & 0x80) == 0) return true;
				}
				return false;
			};
			while (pos < b.rle_size) {
				uint32_t zeros = 0, lits = 0;
				if (!varint(&zeros) || !varint(&lits)) break;
				at += zeros;
				if (at + lits > p.size() || pos + lits > b.rle_size) break;
				std::memcpy(p.data() + at, b.rle + pos, lits);
				at += lits;
				pos += lits;
			}
		}
	});
	return planes[i];
}

// "global_pages.ctxr" at the end of the name (any case; char or wchar_t paths).
template <class S>
inline bool IsAtlas(const S& s) {
	static constexpr char k[] = "global_pages.ctxr";
	constexpr size_t      n   = sizeof(k) - 1;
	if (s.size() < n) return false;
	for (size_t i = 0; i < n; i++) {
		const auto c = s[s.size() - n + i];
		const auto u = static_cast<uint32_t>(c);
		if (u > 127 || std::tolower(static_cast<int>(u)) != k[i]) return false;
	}
	return true;
}

} // namespace Detail

// Is this read worth a look (cheap: the name first, then the style).
template <class S>
inline bool Wants(const S& name) {
	// (12-11 mando-ps) Xbox salvo con un mando de PlayStation (el ultimo mando usado): entonces el DualSense original.
	// Con teclado cuenta el mando (PadStyle), no el teclado: antes al releer el atlas con teclado salia el DualSense.
	return Detail::IsAtlas(name) && ButtonIcons::PadStyle() != ButtonIcons::kPs;
}

// The bytes [offset, offset + n) of global_pages.ctxr just read into buf: the pixels of the three boxes replaced by the
// Xbox drawing (rgb = alfa, premultiplied white, like the original). Any part of a read (chunks, unaligned) works.
inline void Apply(uint64_t offset, void* buf, uint64_t n) {
	using namespace Detail;
	if (n == 0) return;
	auto*          out = static_cast<uint8_t*>(buf);
	const uint64_t end = offset + n;
	static std::atomic<bool> logged {false};
	uint64_t       written = 0;
	for (int i = 0; i < 3; i++) {
		const auto&    b      = Boxes()[i];
		const uint64_t page0  = kHeader + static_cast<uint64_t>(b.page) * kPageBytes;
		const int      tx0 = b.x0 / 128, tx1 = (b.x0 + kW - 1) / 128, ty0 = b.y0 / 128, ty1 = (b.y0 + kH - 1) / 128;
		for (int ty = ty0; ty <= ty1; ty++)
			for (int tx = tx0; tx <= tx1; tx++) {
				const uint64_t t0 = page0 + (static_cast<uint64_t>(ty) * (kPage / 128) + tx) * 65536u;
				if (t0 + 65536u <= offset || t0 >= end) continue; // this tile is not in the read
				const auto& a  = Alpha(i);
				const int   gx0 = std::max(b.x0, tx * 128), gx1 = std::min(b.x0 + kW, tx * 128 + 128);
				const int   gy0 = std::max(b.y0, ty * 128), gy1 = std::min(b.y0 + kH, ty * 128 + 128);
				for (int gy = gy0; gy < gy1; gy++)
					for (int gx = gx0; gx < gx1; gx++) {
						const uint64_t at = t0 + Swizzle64(gx % 128, gy % 128);
						if (at + 4 <= offset || at >= end) continue;
						const uint8_t v = a[static_cast<size_t>(gy - b.y0) * kW + (gx - b.x0)];
						for (int c = 0; c < 4; c++)
							if (at + c >= offset && at + c < end) out[at + c - offset] = v;
						written++;
					}
			}
	}
	if (written != 0 && !logged.exchange(true))
		std::printf("[mando-xbox] dibujo del mando de Xbox puesto en global_pages.ctxr (Tex_Settings_Controller_Diagram_A/B/C)\n");
}

} // namespace MandoXbox
