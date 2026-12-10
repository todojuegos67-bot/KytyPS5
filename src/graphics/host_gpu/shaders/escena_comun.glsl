// (12-10 pos, bit-exacto con el prepaso) OpFMul/OpFAdd/OpFSub SIN NoContraction, como v_mul/v_add/v_sub y omod en el
// emulador (spirvEmitterAlu.cpp FPMul32/FPAdd32/FPSub32): glslang no propaga 'precise' a una spirv_instruction.
spirv_instruction(id = 133) float esc_fmul(float a, float b);
spirv_instruction(id = 129) float esc_fadd(float a, float b);
spirv_instruction(id = 131) float esc_fsub(float a, float b);
// (escena-pura =2) Funciones de los VS/PS del G-buffer traducidos (tools/rn/escena/tre.py) que no estan en
// rn_vs2_comun.glsl, escritas como las hace el traductor del emulador (frontend/translate/Convert.cpp):
//   v_cvt_u32_f32 / v_cvt_i32_f32: ConvertF32To{U,I}32Saturated (NaN y <= 0 -> 0, >= tope -> tope, si no trunc);
//   v_cvt_pk_u8_f32: el byte (src1 & 3) de src2 = ConvertF32ToU32Saturated(src0, 255, 255, 255) (TRUNCA, como el emulador);
//   v_cvt_pknorm_u16_f32: packUnorm2x16 (PackUnorm2x16 del emulador).
uint cvt_u32(float v) {
	bool  nan_  = isnan(v);
	bool  low   = v <= 0.0;
	bool  high  = v >= 4294967296.0;
	float t     = trunc(v);
	float safe  = (nan_ || low) ? 0.0 : t;
	safe        = high ? 4294967040.0 : safe;
	return high ? 0xffffffffu : uint(safe);
}
uint cvt_i32(float v) {
	bool  nan_ = isnan(v);
	bool  low  = v <= -2147483648.0;
	bool  high = v >= 2147483648.0;
	float t    = trunc(v);
	float safe = nan_ ? 0.0 : (low ? -2147483648.0 : t);
	safe       = high ? 2147483520.0 : safe;
	uint r     = uint(int(safe));
	r          = low ? 0x80000000u : r;
	return high ? 0x7fffffffu : r;
}
uint cvt_pk_u8(float v, uint sel, uint base) {
	bool  nan_ = isnan(v);
	bool  low  = v <= 0.0;
	bool  high = v >= 255.0;
	float t    = trunc(v);
	float safe = (nan_ || low) ? 0.0 : t;
	safe       = high ? 255.0 : safe;
	uint  b    = high ? 255u : uint(safe);
	uint  sh   = (sel & 3u) << 3u;
	return (base & ~(0xffu << sh)) | (b << sh);
}
uint pknorm_u16(float a, float b) { return packUnorm2x16(vec2(a, b)); }

// (12-10g, bit-exacto) EXEC como lo tiene el emulador tras escribirlo desde exec_lo/hi (Translate.cpp: exec_lo/hi = Ballot(true)
// en la entrada; s_wqm_b64 -> WqmU64 -> ThreadBit): un valor de la GPU, no la constante true. Con true constante el
// compilador quitaba los Select(exec, nuevo, viejo) y FUSIONABA v_mul + v_add en fma donde el emulador no puede (sus
// Select en medio lo impiden): diferencias de 1-2 LSB en el G-buffer (VERIFICAR) y posiciones del VS distintas (EQUAL).
bool esc_exec_vivo() {
	uvec4 b  = subgroupBallot(true);
	uint  id = gl_SubgroupInvocationID;
	uint  w  = b[id >> 5u];
	uint  q  = w | (w >> 1u);
	q        = q | (q >> 2u);
	q        = (q & 0x11111111u) * 0x0fu;
	return ((q >> (id & 31u)) & 1u) != 0u;
}
// (12-10m) s_wqm_b64 exec, exec con el exec ya cambiado (region execz tras un v_cmpx): el emulador hace exec_lo/hi = Ballot
// del exec vigente (v_cmpx -> BallotMask), WqmU64 (cada quad entero si tiene algun carril) y ThreadBit.
bool esc_wqm(bool e) {
	uvec4 b  = subgroupBallot(e);
	uint  id = gl_SubgroupInvocationID;
	uint  w  = b[id >> 5u];
	uint  q  = w | (w >> 1u);
	q        = q | (q >> 2u);
	q        = (q & 0x11111111u) * 0x0fu;
	return ((q >> (id & 31u)) & 1u) != 0u;
}
