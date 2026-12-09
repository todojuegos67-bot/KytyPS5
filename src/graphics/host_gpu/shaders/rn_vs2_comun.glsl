// (RENDER-NATIVO sombras16, VS2) Funciones comunes de los VS "complejos" de las sombras traducidos operacion por operacion
// (tools/rn/vs2/tr.py -> rn_vs2_<hash>.glsl). Cada una reproduce lo que hace el traductor de shaders del emulador
// (graphics/shader/recompiler/backend/spirv) para esa instruccion, para que el nativo de el MISMO resultado en la misma GPU:
//   v_sqrt/v_rsq/v_rcp/v_exp/v_log: la entrada subnormal a cero con signo (EmitFlushF32DenormToSignedZero);
//   v_sin/v_cos: reduccion de EmitTrigCycleF32 (fract; |x| >= 2^23 finito -> 0; sin conserva el cero con signo) y
//     despues sin/cos(x * 6.2831855);
//   v_max/v_min/v_med3/v_min3: EmitMinMaxF32Value (clasificando: NaN -> el otro, +0/-0 por bits) y EmitFMed3;
//   v_cmp_class: EmitClassMaskF32; v_cvt_pkrtz: EmitF32ToF16RtzBits; v_cvt_f32_f16: unpackHalf2x16.x;
//   buffer_load_format: GetFormatInfo + NormalizeFormatComponent + dst_sel (ResolveFormattedSource); fuera del V# = 0
//     (y el 1 de dst_sel); buffer_load_dword: la palabra, fuera = 0.
// Escrito en el subconjunto comun de GLSL y C++ (lo compila tambien la prueba en la CPU: tools/rn/vs2/prueba.cpp).
// Lo que da cada shader (GLSL: gpu_rn_vs2_*.vert; C++: la prueba): ubo(i) (UBO por draw), camu(off) (camara 0x720),
// meshw(i) (bufer de mallas, palabras), texN(coord).

float F(uint x) { return uintBitsToFloat(x); }
uint U(float x) { return floatBitsToUint(x); }

bool nan_b(uint b) { return (b & 0x7fffffffu) > 0x7f800000u; }

float flush(float x) {
	uint b = floatBitsToUint(x);
	uint a = b & 0x7fffffffu;
	return (a != 0u && a < 0x00800000u) ? uintBitsToFloat(b & 0x80000000u) : x;
}

float fmax_e(float l, float r) {
	uint lb = floatBitsToUint(l), rb = floatBitsToUint(r);
	bool lz = (lb & 0x7fffffffu) == 0u, rz = (rb & 0x7fffffffu) == 0u;
	uint ord = (l >= r) ? lb : rb;
	uint num = (lz && rz) ? (lb & rb) : ord;
	uint res = nan_b(rb) ? lb : num;
	res = nan_b(lb) ? rb : res;
	return uintBitsToFloat(res);
}

float fmin_e(float l, float r) {
	uint lb = floatBitsToUint(l), rb = floatBitsToUint(r);
	bool lz = (lb & 0x7fffffffu) == 0u, rz = (rb & 0x7fffffffu) == 0u;
	uint ord = (l < r) ? lb : rb;
	uint num = (lz && rz) ? (lb | rb) : ord;
	uint res = nan_b(rb) ? lb : num;
	res = nan_b(lb) ? rb : res;
	return uintBitsToFloat(res);
}

float fmed3_e(float a, float b, float c) {
	float min_ab   = fmin_e(a, b);
	float min3     = fmin_e(min_ab, c);
	float max_ab   = fmax_e(a, b);
	float high_min = fmin_e(max_ab, c);
	float median   = fmax_e(min_ab, high_min);
	bool  any_nan  = nan_b(floatBitsToUint(a)) || nan_b(floatBitsToUint(b)) || nan_b(floatBitsToUint(c));
	return any_nan ? min3 : median;
}

float trig_red(float x, bool keep_zero) {
	float f   = fract(x);
	uint  ab  = floatBitsToUint(x) & 0x7fffffffu;
	bool  big = ab >= 0x4b000000u && ab < 0x7f800000u;
	float r   = big ? 0.0 : f;
	if (keep_zero && ab == 0u) r = x;
	return r;
}

float sin_e(float x) {
	float t = trig_red(x, true) * uintBitsToFloat(0x40c90fdbu);
	return sin(t);
}

float cos_e(float x) {
	float t = trig_red(x, false) * uintBitsToFloat(0x40c90fdbu);
	return cos(t);
}

float f16tof32(uint h) { return unpackHalf2x16(h & 0xffffu).x; }

uint f32tof16rtz(float f) {
	uint bits = floatBitsToUint(f);
	uint sg   = (bits >> 16u) & 0x8000u;
	uint e    = (bits >> 23u) & 0xffu;
	uint mant = bits & 0x007fffffu;
	uint normal    = sg | (((e - 112u) << 10u) | (mant >> 13u));
	uint mwh       = mant | 0x00800000u;
	uint sub_shift = e < 103u ? 31u : (126u - e);
	sub_shift      = e > 112u ? 14u : sub_shift;
	uint subnormal = sg | (mwh >> sub_shift);
	uint nanv      = sg | (0x7c00u | ((mant >> 13u) | 0x0200u));
	uint infv      = sg | 0x7c00u;
	uint maxf      = sg | 0x7bffu;
	uint special   = mant == 0u ? infv : nanv;
	uint f0        = e <= 112u ? subnormal : normal;
	uint f1        = e < 103u ? sg : f0;
	uint f2        = e >= 143u ? maxf : f1;
	return (e == 255u ? special : f2) & 0xffffu;
}

// (12-09k) v_cvt_u32_f32 como Convert.cpp ConvertF32ToU32Saturated: NaN o <= 0 -> 0; >= 2^32 -> 0xffffffff; trunc
uint cvt_u32_f32_e(float x) {
	bool  hi = x >= 4294967296.0;
	float sl = (nan_b(floatBitsToUint(x)) || x <= 0.0) ? 0.0 : trunc(x);
	float sf = hi ? 4294967040.0 : sl;
	return hi ? 0xffffffffu : uint(sf);
}

uint pkrtz(float a, float b) { return f32tof16rtz(a) | (f32tof16rtz(b) << 16u); }

bool class_e(float x, uint mask) {
	uint bits = floatBitsToUint(x);
	bool sgn  = (bits & 0x80000000u) != 0u;
	uint ab   = bits & 0x7fffffffu;
	uint ex   = ab & 0x7f800000u;
	uint ma   = ab & 0x007fffffu;
	bool qb   = (ma & 0x00400000u) != 0u;
	bool einf = ex == 0x7f800000u;
	bool ezer = ex == 0u;
	bool nanc = einf && ma != 0u;
	bool snan = nanc && !qb, qnan = nanc && qb;
	bool inf  = einf && ma == 0u;
	bool norm = !ezer && !einf;
	bool den  = ezer && ma != 0u;
	bool zer  = ab == 0u;
	bool r    = false;
	r = r || ((mask & 1u) != 0u && snan);
	r = r || ((mask & 2u) != 0u && qnan);
	r = r || ((mask & 4u) != 0u && inf && sgn);
	r = r || ((mask & 8u) != 0u && norm && sgn);
	r = r || ((mask & 16u) != 0u && den && sgn);
	r = r || ((mask & 32u) != 0u && zer && sgn);
	r = r || ((mask & 64u) != 0u && zer && !sgn);
	r = r || ((mask & 128u) != 0u && den && !sgn);
	r = r || ((mask & 256u) != 0u && norm && !sgn);
	r = r || ((mask & 512u) != 0u && inf && !sgn);
	return r;
}

// ---- bufer de mallas: registro de un flujo en el UBO por draw: [rec] desplazamiento en bytes en el bufer de mallas,
// [rec+1] stride, [rec+2] registros (num_records del V#), [rec+3] palabra 3 del V# (dst_sel, formato).
uint mesh_byte(uint a) { // (byte suelto: palabra alineada y desplazamiento, como LoadSubwordInBounds)
	return (meshw(a >> 2u) >> ((a & 3u) * 8u)) & 0xffu;
}
uint mesh_sub(uint a, uint bits) {
	uint w = meshw(a >> 2u);
	uint v = (w >> ((a & 3u) * 8u));
	return bits == 8u ? (v & 0xffu) : (v & 0xffffu);
}

// Tipo de componente de GetFormatComponentType: 1 Uint, 2 Sint, 3 Unorm, 4 Snorm, 5 Uscaled, 6 Sscaled, 7 Float, 0 otro.
uint fmt_tipo(uint f) {
	if (f == 0u || f > 77u) return 0u;
	if (f <= 13u) { // 8 / 16 de un componente
		uint k = f <= 6u ? f : f - 6u; // 1..6 para 8 y 7..13 -> 1..7 para 16
		if (f <= 6u) return k == 1u ? 3u : k == 2u ? 4u : k == 3u ? 5u : k == 4u ? 6u : k == 5u ? 1u : 2u;
		return k == 1u ? 3u : k == 2u ? 4u : k == 3u ? 5u : k == 4u ? 6u : k == 5u ? 1u : k == 6u ? 2u : 7u;
	}
	if (f <= 19u) { uint k = f - 13u; return k == 1u ? 3u : k == 2u ? 4u : k == 3u ? 5u : k == 4u ? 6u : k == 5u ? 1u : 2u; } // 8_8
	if (f <= 22u) return f == 20u ? 1u : f == 21u ? 2u : 7u;                                                               // 32
	if (f <= 55u) { // 16_16, 11_11_10, 10_11_11, 2_10_10_10, 10_10_10_2: 7 (o 6) variantes
		uint b = f <= 29u ? 23u : f <= 36u ? 30u : f <= 43u ? 37u : f <= 49u ? 44u : 50u;
		uint k = f - b; // 0 UNorm, 1 SNorm, 2 UScaled, 3 SScaled, 4 UInt, 5 SInt, 6 Float
		return k == 0u ? 3u : k == 1u ? 4u : k == 2u ? 5u : k == 3u ? 6u : k == 4u ? 1u : k == 5u ? 2u : 7u;
	}
	if (f <= 61u) { uint k = f - 56u; return k == 0u ? 3u : k == 1u ? 4u : k == 2u ? 5u : k == 3u ? 6u : k == 4u ? 1u : 2u; } // 8_8_8_8
	if (f <= 64u) return f == 62u ? 1u : f == 63u ? 2u : 7u;                                                               // 32_32
	if (f <= 71u) { uint k = f - 65u; return k == 0u ? 3u : k == 1u ? 4u : k == 2u ? 5u : k == 3u ? 6u : k == 4u ? 1u : k == 5u ? 2u : 7u; }
	uint k = (f - 72u) % 3u; // 32_32_32 (72..74) y 32_32_32_32 (75..77)
	return k == 0u ? 1u : k == 1u ? 2u : 7u;
}
uint fmt_ncomp(uint f) {
	if (f <= 13u) return 1u;
	if (f <= 19u) return 2u;
	if (f <= 22u) return 1u;
	if (f <= 29u) return 2u;
	if (f <= 43u) return 3u;
	if (f <= 61u) return 4u;
	if (f <= 64u) return 2u;
	if (f <= 71u) return 4u;
	if (f <= 74u) return 3u;
	return 4u;
}
// bits y desplazamiento en bits del componente c; empaquetado (11_11_10, 10_11_11, 2_10_10_10, 10_10_10_2)
uint fmt_bits(uint f, uint c) {
	if (f <= 6u) return 8u;
	if (f <= 13u) return 16u;
	if (f <= 19u) return 8u;
	if (f <= 22u) return 32u;
	if (f <= 29u) return 16u;
	if (f <= 36u) return c == 2u ? 10u : 11u;
	if (f <= 43u) return c == 0u ? 10u : 11u;
	if (f <= 49u) return c == 0u ? 2u : 10u;
	if (f <= 55u) return c == 3u ? 2u : 10u;
	if (f <= 61u) return 8u;
	if (f <= 64u) return 32u;
	if (f <= 71u) return 16u;
	return 32u;
}
uint fmt_boff(uint f, uint c) {
	if (f <= 36u && f >= 30u) return c == 0u ? 0u : c == 1u ? 11u : 22u;
	if (f <= 43u && f >= 37u) return c == 0u ? 0u : c == 1u ? 10u : 21u;
	if (f <= 49u && f >= 44u) return c == 0u ? 0u : c == 1u ? 2u : c == 2u ? 12u : 22u;
	if (f <= 55u && f >= 50u) return c * 10u;
	return c * fmt_bits(f, c);
}
bool fmt_empaquetado(uint f) { return f >= 30u && f <= 55u; }
uint fmt_bytes(uint f) {
	uint n = fmt_ncomp(f);
	if (fmt_empaquetado(f)) return 4u;
	return n * fmt_bits(f, 0u) / 8u;
}

uint ufloat_bits(uint raw, uint bits) { // EmitUFloatToF32Bits (11 / 10 bits sin signo)
	uint mb  = bits == 11u ? 6u : 5u;
	uint man = raw & ((1u << mb) - 1u);
	uint ex  = (raw >> mb) & 0x1fu;
	uint m32 = man << (23u - mb);
	float normal  = uintBitsToFloat(((ex + 112u) << 23u) | m32);
	float special = uintBitsToFloat(0x7f800000u | m32);
	float subn    = float(man) * (mb == 6u ? uintBitsToFloat(0x35800000u) : uintBitsToFloat(0x36000000u)); // 2^(1-15-mb)
	float fin     = ex == 0u ? subn : normal;
	return floatBitsToUint(ex == 31u ? special : fin);
}

uint fmt_comp(uint f, uint a, uint c) { // el componente c del elemento en el byte a del bufer de mallas, normalizado
	uint t    = fmt_tipo(f);
	uint bits = fmt_bits(f, c);
	bool sgn  = t == 2u || t == 4u || t == 6u;
	uint raw  = 0u;
	if (fmt_empaquetado(f)) {
		uint w  = meshw(a >> 2u);
		uint o  = fmt_boff(f, c);
		raw     = sgn ? uint(bitfieldExtract(int(w), int(o), int(bits))) : bitfieldExtract(w, int(o), int(bits));
	} else if (bits == 32u) {
		raw = meshw((a + fmt_boff(f, c) / 8u) >> 2u);
	} else {
		raw = mesh_sub(a + fmt_boff(f, c) / 8u, bits);
		if (sgn) raw = uint((int(raw << (32u - bits))) >> int(32u - bits));
	}
	if (t == 1u || t == 2u) return raw;
	if (t == 5u) return floatBitsToUint(float(raw));
	if (t == 6u) return floatBitsToUint(float(int(raw)));
	// (divisor constante, como el ConstantF32Value del emulador: OpFDiv por constante)
	if (t == 3u) {
		float x = float(raw);
		float q = bits == 8u ? x / 255.0 : bits == 16u ? x / 65535.0 : bits == 10u ? x / 1023.0 : bits == 11u ? x / 2047.0 : x / 3.0;
		return floatBitsToUint(q);
	}
	if (t == 4u) {
		float x = float(int(raw));
		float q = bits == 8u ? x / 127.0 : bits == 16u ? x / 32767.0 : bits == 10u ? x / 511.0 : bits == 11u ? x / 1023.0 : x / 1.0;
		return floatBitsToUint(max(q, -1.0));
	}
	if (bits == 32u) return raw;
	if (bits == 16u) return floatBitsToUint(f16tof32(raw));
	return ufloat_bits(raw, bits);
}

// (sombras19, log 20261208-215509-693: fd43f583 en c2 con un flujo de stride 0 y 4 registros -[4] w3 0x30038fac- y
// comparacion de control distinta) Dentro / fuera como el EMULADOR, no "indice < registros": el traductor
// (spirvEmitterMemory.cpp) liga el bufer de [base, base + tamano) -tamano = stride x registros, o registros en BYTES con stride
// 0 (ResourceMaterialization ScalarBufferSize)- con la direccion = indice x stride + offset (stride 0: solo el offset) y lee
// cada palabra si su indice es < las palabras del bufer (EmitMemoryElementInBounds: OpULessThan con la longitud; el
// dispositivo, igual). Con stride 0 la leen TODOS los vertices (antes solo los de indice < registros: el resto a 0).
bool en_v(uint stride, uint nrec, uint idx, uint rel) { // rel: byte de la palabra dentro del registro
	if (stride == 0u) return (rel & ~3u) + 4u <= nrec;
	if (idx >= nrec) return false;
	// (sombras28) sin division: "nrec x stride no cabe en 32 bits" con umulExtended (log 20261209-035252-160: los 10
	// pipelines VS2 "NVVM compilation failed: 3" desde sombras21; la division 0xffffffff / stride y el componente calculado
	// fuera de su rama eran lo nuevo)
	uint hi, lo;
	umulExtended(nrec, stride, hi, lo);
	if (hi != 0u) return true; // (flujo enorme: sin cuenta en 32 bits; dentro si indice < registros)
	uint a = idx * stride + rel;
	return (a & ~3u) + 4u <= lo;
}

uvec4 bfmt(int rec, uint idx, uint off) {
#ifdef VS2_FLUJOS
	vs2_flujo = rec; // (12-09k, sombras-puras: meshw lee el SSBO de este flujo)
#endif
	uint mo = ubo(rec), stride = ubo(rec + 1), nrec = ubo(rec + 2), w3 = ubo(rec + 3);
	uint f  = (w3 >> 12u) & 0x7fu;
	uint t  = fmt_tipo(f);
	uint n  = fmt_ncomp(f);
	uint one = (t == 1u || t == 2u) ? 1u : 0x3f800000u;
	uint a   = mo + idx * stride + off;
	uint r0 = 0u, r1 = 0u, r2 = 0u, r3 = 0u;
	for (uint o = 0u; o < 4u; o++) {
		uint sel = (w3 >> (3u * o)) & 7u;
		uint v   = 0u;
		if (sel == 1u) v = one;
		else if (sel >= 4u) { // (el componente solo en su rama, como antes de sombras21)
			uint cc  = (sel - 4u) % n;
			uint rel = off + (fmt_empaquetado(f) ? 0u : fmt_boff(f, cc) / 8u); // (la palabra del componente)
			if (en_v(stride, nrec, idx, rel)) v = fmt_comp(f, a, cc);
		}
		if (o == 0u) r0 = v;
		else if (o == 1u) r1 = v;
		else if (o == 2u) r2 = v;
		else r3 = v;
	}
	return uvec4(r0, r1, r2, r3);
}

uint bdw(int rec, uint idx, uint off) {
#ifdef VS2_FLUJOS
	vs2_flujo = rec;
#endif
	uint mo = ubo(rec), stride = ubo(rec + 1), nrec = ubo(rec + 2);
	return en_v(stride, nrec, idx, off) ? meshw((mo + idx * stride + off) >> 2u) : 0u;
}
