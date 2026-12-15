#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_FGCAMERA_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_FGCAMERA_H_

#include <cmath>
#include <cstddef>
#include <cstdint>

// Camara real para la frame generation (KYTY_FG_CAMARA_REAL=1, solo lectura y log): busca en la vista del juego una
// matriz de proyeccion en perspectiva con Z invertida (fila o columna mayor) y saca near, far (0 = infinita), fov
// vertical y el jitter de la matriz. Funcion pura: sin la variable no se llama. Cualquier valor fuera de rango = no hay.
namespace Libs::Graphics::FgCamera {

struct Camera {
	bool     ok       = false;
	uint32_t offset   = 0;     // bytes desde el inicio del bloque leido
	bool     columns  = false; // matriz en columnas
	float    znear    = 0.0f;
	float    zfar     = 0.0f;  // 0: infinita
	float    fov      = 0.0f;  // vertical, radianes
	float    aspect   = 0.0f;
	float    jitter_x = 0.0f;  // NDC
	float    jitter_y = 0.0f;
};

inline bool Fin(float v) { return std::isfinite(v); }
inline bool Zero(float v) { return v == 0.0f; }

// m[r][c] leido como fila mayor; `columns` lo traspone.
inline bool Parse(const float* p, bool columns, Camera* out) {
	float m[4][4];
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c) {
			const float v = columns ? p[c * 4 + r] : p[r * 4 + c];
			if (!Fin(v)) return false;
			m[r][c] = v;
		}
	// Convencion D3D (fila mayor, vector fila): w = z_vista -> m[2][3] = +-1, m[3][3] = 0.
	const float sx = m[0][0], sy = m[1][1];
	if (!(sx > 0.05f && sx < 20.0f && sy > 0.05f && sy < 20.0f)) return false;
	if (!Zero(m[0][1]) || !Zero(m[0][2]) || !Zero(m[0][3]) || !Zero(m[1][0]) || !Zero(m[1][2]) || !Zero(m[1][3]) ||
	    !Zero(m[3][0]) || !Zero(m[3][1]) || !Zero(m[3][3]))
		return false;
	if (!(m[2][3] == 1.0f || m[2][3] == -1.0f)) return false;
	const float s  = m[2][3];
	const float jx = m[2][0] * s, jy = m[2][1] * s;
	if (!(std::fabs(jx) < 0.05f && std::fabs(jy) < 0.05f)) return false;
	// Z invertida: z_ndc = (A*z + B) / z con A = m[2][2]*s, B = m[3][2]. Infinita: A = 0, near = B.
	// Finita: z_ndc(near) = 1, z_ndc(far) = 0 -> far = -B/A, near = B/(1-A).
	const float a = m[2][2] * s, b = m[3][2];
	float       zn = 0.0f, zf = 0.0f;
	if (a == 0.0f) {
		zn = b;
	} else {
		if (!(a < 0.0f && a > -1.0f)) return false;
		zf = -b / a;
		zn = b / (1.0f - a);
		if (!(zf > zn * 1.5f && zf < 1.0e7f)) return false;
	}
	if (!(zn > 1.0e-4f && zn < 50.0f)) return false;
	out->ok       = true;
	out->columns  = columns;
	out->znear    = zn;
	out->zfar     = zf;
	out->fov      = 2.0f * std::atan(1.0f / sy);
	out->aspect   = sy / sx;
	out->jitter_x = jx;
	out->jitter_y = jy;
	return out->fov > 0.1f && out->fov < 2.6f && out->aspect > 0.3f && out->aspect < 5.0f;
}

// Busca en `count` floats alineados a 16 bytes. Devuelve la primera que cuadre (o ok = false).
inline Camera Find(const float* block, size_t count) {
	Camera c {};
	if (block == nullptr) return c;
	for (size_t i = 0; i + 16 <= count; i += 4) {
		for (int k = 0; k < 2; ++k) {
			const bool columns = k != 0;
			Camera t {};
			if (Parse(block + i, columns, &t)) {
				t.offset = static_cast<uint32_t>(i * sizeof(float));
				return t;
			}
		}
	}
	return c;
}

} // namespace Libs::Graphics::FgCamera

#endif
