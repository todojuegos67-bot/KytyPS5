// GENERADO por tools/rn/escena/gen.py desde ec970f9db75e0486 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(88);
	m20 = ex && (int(0x00000000u) > int(v5)); // 14: v_cmp_gt_i32_sdwa s[20:21], 0, v5 src0_sel:DWORD src1_sel:DWORD
	// 15: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 16: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 17: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 18: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 20: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	m106 = ex; ex = ex && m20; // 21: s_and_saveexec_b64 vcc, s[20:21]
	// 23: v_and_b32_e32 v5, 0x7fffffff, v5
	if (ex) { v5 = (0x7fffffffu & v5); }
	s11 = 0x374cce67u; // 27: s_mov_b32 s11, 0x374cce67
	// 29: buffer_load_dwordx3 v[0:2], v5, s[0:3], 0 idxen
	if (ex) { g_ms = 0; uint ix = v5; v0 = bdw(60, ix, 0u); v1 = bdw(60, ix, 4u); v2 = bdw(60, ix, 8u); }
	// 31: v_add_nc_u32_e32 v4, 2, v0
	if (ex) { v4 = (0x00000002u + v0); }
	// 32: v_add_nc_u32_e32 v6, 1, v0
	if (ex) { v6 = (0x00000001u + v0); }
	// 33: v_cvt_f32_u32_sdwa v3, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v3 = U(float(((v1 >> 0u) & 0xffffu))); }
	// 34: buffer_load_format_x v4, v4, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v4, 0u); v4 = t[0]; }
	// 35: buffer_load_format_x v41, v6, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v6, 0u); v41 = t[0]; }
	// 36: buffer_load_format_x v40, v0, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v0, 0u); v40 = t[0]; }
	// 37: v_cvt_f32_u32_sdwa v0, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v0 = U(float(((v2 >> 16u) & 0xffffu))); }
	// 38: v_cvt_f32_u32_sdwa v6, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v6 = U(float(((v2 >> 0u) & 0xffffu))); }
	// 39: v_cvt_f32_ubyte3_e32 v2, v1
	if (ex) { v2 = U(float((v1 >> 24u) & 0xffu)); }
	// 40: v_cvt_f32_ubyte2_e32 v1, v1
	if (ex) { v1 = U(float((v1 >> 16u) & 0xffu)); }
	// 41: v_madak_f32 v37, s11, v3, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v3); precise float r1 = r0 + F(0xbecccccdu); v37 = U(r1); }
	// 42: v_madak_f32 v38, s11, v0, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v0); precise float r1 = r0 + F(0xbecccccdu); v38 = U(r1); }
	// 43: v_madak_f32 v39, s11, v6, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(0xbecccccdu); v39 = U(r1); }
	// 44: v_mul_f32_e32 v42, 0x3c000000, v2
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v2)); v42 = U(r0); }
	// 45: v_mul_f32_e32 v43, 0x3c000000, v1
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v1)); v43 = U(r0); }
	ex = m106; // 46: s_mov_b64 exec, vcc
	m22 = ex; ex = ex && m20; // 51: s_and_saveexec_b64 s[22:23], s[20:21]
	// 54: buffer_load_format_xyz v[30:32], v40, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v40, 0u); v30 = t[0]; v31 = t[1]; v32 = t[2]; }
	// 55: buffer_load_format_xyz v[27:29], v41, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v41, 0u); v27 = t[0]; v28 = t[1]; v29 = t[2]; }
	// 56: buffer_load_format_xyzw v[0:3], v4, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v4, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; v3 = t[3]; }
	// 57: buffer_load_format_xyz v[24:26], v41, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v41, 0u); v24 = t[0]; v25 = t[1]; v26 = t[2]; }
	// 58: buffer_load_format_xyz v[15:17], v40, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v40, 0u); v15 = t[0]; v16 = t[1]; v17 = t[2]; }
	// 59: buffer_load_format_xyz v[18:20], v4, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v4, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 60: buffer_load_format_xy v[35:36], v41, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v41, 0u); v35 = t[0]; v36 = t[1]; }
	// 61: buffer_load_format_xy v[6:7], v40, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v40, 0u); v6 = t[0]; v7 = t[1]; }
	// 62: buffer_load_format_xy v[33:34], v4, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v4, 0u); v33 = t[0]; v34 = t[1]; }
	// 63: buffer_load_format_xyz v[9:11], v40, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v40, 0u); v9 = t[0]; v10 = t[1]; v11 = t[2]; }
	// 64: buffer_load_format_xyz v[21:23], v41, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v41, 0u); v21 = t[0]; v22 = t[1]; v23 = t[2]; }
	// 65: buffer_load_format_xyz v[12:14], v4, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v4, 0u); v12 = t[0]; v13 = t[1]; v14 = t[2]; }
	// 67: v_mad_f32 v44, 2.0, v30, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v30); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 68: v_mad_f32 v46, 2.0, v31, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v31); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 69: v_mad_f32 v47, 2.0, v32, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v32); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 71: v_mad_f32 v48, 2.0, v27, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v27); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 72: v_mad_f32 v50, 2.0, v28, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v28); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	// 73: v_mul_f32_e32 v28, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v28 = U(r0); }
	// 75: v_mad_f32 v32, 2.0, v0, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v0); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 76: v_mad_f32 v27, 2.0, v29, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v29); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 77: v_mul_f32_e32 v45, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v45 = U(r0); }
	// 78: v_mad_f32 v29, 2.0, v1, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v1); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 79: v_mad_f32 v49, v46, v46, v28
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v28); v49 = U(r1); }
	// 80: v_mul_f32_e32 v31, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v31 = U(r0); }
	// 81: v_mad_f32 v30, 2.0, v2, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v2); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 82: v_mac_f32_e32 v45, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 84: v_sub_f32_e32 v0, v24, v15
	if (ex) { float r0 = esc_fsub(F(v24), F(v15)); v0 = U(r0); }
	// 85: v_mac_f32_e32 v49, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 86: v_mac_f32_e32 v31, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 87: v_sub_f32_e32 v1, v25, v16
	if (ex) { float r0 = esc_fsub(F(v25), F(v16)); v1 = U(r0); }
	// 88: v_mad_f32 v25, v27, v27, v45
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v45); v25 = U(r1); }
	// 89: v_sub_f32_e32 v2, v26, v17
	if (ex) { float r0 = esc_fsub(F(v26), F(v17)); v2 = U(r0); }
	// 90: v_sub_f32_e32 v28, 2.0, v49
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v49)); v28 = U(r0); }
	// 91: v_mad_f32 v26, v30, v30, v31
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v31); v26 = U(r1); }
	// 92: v_sub_f32_e32 v45, 1.0, v49
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v49)); v45 = U(r0); }
	// 93: v_sub_f32_e32 v24, 2.0, v25
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v25)); v24 = U(r0); }
	// 94: v_sub_f32_e32 v31, 1.0, v25
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v25)); v31 = U(r0); }
	// 95: v_sqrt_f32_e32 v28, v28
	if (ex) { v28 = U(sqrt(flush(F(v28)))); }
	// 96: v_sub_f32_e32 v25, 2.0, v26
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v26)); v25 = U(r0); }
	// 97: v_sub_f32_e32 v26, 1.0, v26
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v26)); v26 = U(r0); }
	// 98: v_sqrt_f32_e32 v51, v24
	if (ex) { v51 = U(sqrt(flush(F(v24)))); }
	// 100: v_sub_f32_e32 v24, v35, v6
	if (ex) { float r0 = esc_fsub(F(v35), F(v6)); v24 = U(r0); }
	// 101: v_mul_f32_e32 v49, v28, v44
	if (ex) { float r0 = esc_fmul(F(v28), F(v44)); v49 = U(r0); }
	// 102: v_mul_f32_e32 v44, v28, v46
	if (ex) { float r0 = esc_fmul(F(v28), F(v46)); v44 = U(r0); }
	// 103: v_mul_f32_e32 v46, v28, v47
	if (ex) { float r0 = esc_fmul(F(v28), F(v47)); v46 = U(r0); }
	// 104: v_mul_f32_e32 v28, v51, v48
	if (ex) { float r0 = esc_fmul(F(v51), F(v48)); v28 = U(r0); }
	// 105: v_mul_f32_e32 v50, v51, v50
	if (ex) { float r0 = esc_fmul(F(v51), F(v50)); v50 = U(r0); }
	// 106: v_mul_f32_e32 v57, -2.0, v49
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v49)); v57 = U(r0); }
	// 107: v_mul_f32_e32 v47, -2.0, v44
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v44)); v47 = U(r0); }
	// 108: v_mul_f32_e32 v56, 2.0, v44
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v44)); v56 = U(r0); }
	// 109: v_mul_f32_e32 v53, 2.0, v46
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v46)); v53 = U(r0); }
	// 110: v_sqrt_f32_e32 v58, v25
	if (ex) { v58 = U(sqrt(flush(F(v25)))); }
	// 111: v_mul_f32_e32 v59, v49, v57
	if (ex) { float r0 = esc_fmul(F(v49), F(v57)); v59 = U(r0); }
	// 112: v_mul_f32_e32 v55, v44, v47
	if (ex) { float r0 = esc_fmul(F(v44), F(v47)); v55 = U(r0); }
	// 113: v_mul_f32_e32 v48, -2.0, v28
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v28)); v48 = U(r0); }
	// 114: v_mul_f32_e32 v35, -2.0, v50
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v50)); v35 = U(r0); }
	// 115: v_mul_f32_e32 v25, v58, v32
	if (ex) { float r0 = esc_fmul(F(v58), F(v32)); v25 = U(r0); }
	// 116: v_mac_f32_e64 v59, v56, -v44
	if (ex) { precise float r0 = F(v56) * (-F(v44)); precise float r1 = r0 + F(v59); v59 = U(r1); }
	// 117: v_mac_f32_e64 v55, v53, -v46
	if (ex) { precise float r0 = F(v53) * (-F(v46)); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 118: v_mul_f32_e32 v54, v58, v29
	if (ex) { float r0 = esc_fmul(F(v58), F(v29)); v54 = U(r0); }
	// 119: v_mul_f32_e32 v52, v51, v27
	if (ex) { float r0 = esc_fmul(F(v51), F(v27)); v52 = U(r0); }
	// 120: v_mul_f32_e32 v65, v45, v56
	if (ex) { float r0 = esc_fmul(F(v45), F(v56)); v65 = U(r0); }
	// 121: v_add_f32_e32 v63, 1.0, v59
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v59)); v63 = U(r0); }
	// 122: v_add_f32_e32 v32, 1.0, v55
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v55)); v32 = U(r0); }
	// 123: v_mul_f32_e32 v64, v45, v57
	if (ex) { float r0 = esc_fmul(F(v45), F(v57)); v64 = U(r0); }
	// 124: v_mul_f32_e32 v66, v45, v53
	if (ex) { float r0 = esc_fmul(F(v45), F(v53)); v66 = U(r0); }
	// 125: v_mul_f32_e32 v67, v45, v47
	if (ex) { float r0 = esc_fmul(F(v45), F(v47)); v67 = U(r0); }
	// 126: v_mad_f32 v45, v28, v48, -v63
	if (ex) { precise float r0 = F(v28) * F(v48); precise float r1 = r0 + (-F(v63)); v45 = U(r1); }
	// 127: v_mul_f32_e32 v55, 2.0, v50
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v50)); v55 = U(r0); }
	// 128: v_mul_f32_e32 v29, -2.0, v25
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v25)); v29 = U(r0); }
	// 129: v_mad_f32 v62, v50, v35, -v32
	if (ex) { precise float r0 = F(v50) * F(v35); precise float r1 = r0 + (-F(v32)); v62 = U(r1); }
	// 130: v_mul_f32_e32 v51, 2.0, v52
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v52)); v51 = U(r0); }
	// 131: v_mul_f32_e32 v27, -2.0, v54
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v54)); v27 = U(r0); }
	// 132: v_mul_f32_e32 v30, v58, v30
	if (ex) { float r0 = esc_fmul(F(v58), F(v30)); v30 = U(r0); }
	// 133: v_mac_f32_e64 v65, v57, -v46
	if (ex) { precise float r0 = F(v57) * (-F(v46)); precise float r1 = r0 + F(v65); v65 = U(r1); }
	// 134: v_mac_f32_e32 v64, v56, v46
	if (ex) { precise float r0 = F(v56) * F(v46); precise float r1 = r0 + F(v64); v64 = U(r1); }
	// 135: v_mac_f32_e64 v66, v47, -v49
	if (ex) { precise float r0 = F(v47) * (-F(v49)); precise float r1 = r0 + F(v66); v66 = U(r1); }
	// 136: v_mac_f32_e32 v67, v53, v49
	if (ex) { precise float r0 = F(v53) * F(v49); precise float r1 = r0 + F(v67); v67 = U(r1); }
	// 137: v_mad_f32 v46, v25, v29, -v63
	if (ex) { precise float r0 = F(v25) * F(v29); precise float r1 = r0 + (-F(v63)); v46 = U(r1); }
	// 138: v_mul_f32_e32 v53, 2.0, v54
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v54)); v53 = U(r0); }
	// 139: v_mad_f32 v57, v54, v27, -v32
	if (ex) { precise float r0 = F(v54) * F(v27); precise float r1 = r0 + (-F(v32)); v57 = U(r1); }
	// 140: v_mad_f32 v58, v31, v55, -v65
	if (ex) { precise float r0 = F(v31) * F(v55); precise float r1 = r0 + (-F(v65)); v58 = U(r1); }
	// 141: v_mad_f32 v59, v31, v48, -v64
	if (ex) { precise float r0 = F(v31) * F(v48); precise float r1 = r0 + (-F(v64)); v59 = U(r1); }
	// 142: v_mad_f32 v60, v31, v51, -v66
	if (ex) { precise float r0 = F(v31) * F(v51); precise float r1 = r0 + (-F(v66)); v60 = U(r1); }
	// 143: v_mad_f32 v47, v31, v35, -v67
	if (ex) { precise float r0 = F(v31) * F(v35); precise float r1 = r0 + (-F(v67)); v47 = U(r1); }
	// 144: v_mac_f32_e64 v45, v55, -v50
	if (ex) { precise float r0 = F(v55) * (-F(v50)); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 145: v_mul_f32_e32 v50, 2.0, v30
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v30)); v50 = U(r0); }
	// 146: v_mac_f32_e64 v62, v51, -v52
	if (ex) { precise float r0 = F(v51) * (-F(v52)); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 147: v_mad_f32 v44, v26, v29, -v64
	if (ex) { precise float r0 = F(v26) * F(v29); precise float r1 = r0 + (-F(v64)); v44 = U(r1); }
	// 148: v_mad_f32 v49, v26, v27, -v67
	if (ex) { precise float r0 = F(v26) * F(v27); precise float r1 = r0 + (-F(v67)); v49 = U(r1); }
	// 149: v_add_f32_e32 v31, 1.0, v45
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v45)); v31 = U(r0); }
	// 150: v_mad_f32 v45, v26, v50, -v66
	if (ex) { precise float r0 = F(v26) * F(v50); precise float r1 = r0 + (-F(v66)); v45 = U(r1); }
	// 151: v_add_f32_e32 v56, 1.0, v62
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v62)); v56 = U(r0); }
	// 152: v_mac_f32_e64 v46, v53, -v54
	if (ex) { precise float r0 = F(v53) * (-F(v54)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 153: v_mac_f32_e64 v57, v50, -v30
	if (ex) { precise float r0 = F(v50) * (-F(v30)); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 154: v_mac_f32_e64 v58, v48, -v52
	if (ex) { precise float r0 = F(v48) * (-F(v52)); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 155: v_mad_f32 v48, v26, v53, -v65
	if (ex) { precise float r0 = F(v26) * F(v53); precise float r1 = r0 + (-F(v65)); v48 = U(r1); }
	// 157: v_sub_f32_e32 v26, v22, v10
	if (ex) { float r0 = esc_fsub(F(v22), F(v10)); v26 = U(r0); }
	// 158: v_mac_f32_e32 v59, v55, v52
	if (ex) { precise float r0 = F(v55) * F(v52); precise float r1 = r0 + F(v59); v59 = U(r1); }
	// 159: v_mac_f32_e64 v60, v35, -v28
	if (ex) { precise float r0 = F(v35) * (-F(v28)); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 160: v_sub_f32_e32 v35, v36, v7
	if (ex) { float r0 = esc_fsub(F(v36), F(v7)); v35 = U(r0); }
	// 161: v_mac_f32_e32 v47, v51, v28
	if (ex) { precise float r0 = F(v51) * F(v28); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 162: v_sub_f32_e32 v28, v21, v9
	if (ex) { float r0 = esc_fsub(F(v21), F(v9)); v28 = U(r0); }
	// 163: v_sub_f32_e32 v21, v23, v11
	if (ex) { float r0 = esc_fsub(F(v23), F(v11)); v21 = U(r0); }
	// 164: v_add_f32_e32 v23, 1.0, v46
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v46)); v23 = U(r0); }
	// 165: v_mad_f32 v36, v42, v56, v32
	if (ex) { precise float r0 = F(v42) * F(v56); precise float r1 = r0 + F(v32); v36 = U(r1); }
	// 166: v_add_f32_e32 v32, 1.0, v57
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v57)); v32 = U(r0); }
	// 167: v_mad_f32 v0, v0, v42, v15
	if (ex) { precise float r0 = F(v0) * F(v42); precise float r1 = r0 + F(v15); v0 = U(r1); }
	// 168: v_sub_f32_e32 v15, v18, v15
	if (ex) { float r0 = esc_fsub(F(v18), F(v15)); v15 = U(r0); }
	// 169: v_mad_f32 v1, v1, v42, v16
	if (ex) { precise float r0 = F(v1) * F(v42); precise float r1 = r0 + F(v16); v1 = U(r1); }
	// 170: v_sub_f32_e32 v16, v19, v16
	if (ex) { float r0 = esc_fsub(F(v19), F(v16)); v16 = U(r0); }
	// 171: v_mad_f32 v2, v2, v42, v17
	if (ex) { precise float r0 = F(v2) * F(v42); precise float r1 = r0 + F(v17); v2 = U(r1); }
	// 172: v_sub_f32_e32 v17, v20, v17
	if (ex) { float r0 = esc_fsub(F(v20), F(v17)); v17 = U(r0); }
	// 173: v_mad_f32 v18, v42, v24, v6
	if (ex) { precise float r0 = F(v42) * F(v24); precise float r1 = r0 + F(v6); v18 = U(r1); }
	// 174: v_sub_f32_e32 v6, v33, v6
	if (ex) { float r0 = esc_fsub(F(v33), F(v6)); v6 = U(r0); }
	// 175: v_mad_f32 v19, v42, v35, v7
	if (ex) { precise float r0 = F(v42) * F(v35); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 176: v_sub_f32_e32 v7, v34, v7
	if (ex) { float r0 = esc_fsub(F(v34), F(v7)); v7 = U(r0); }
	// 177: v_mad_f32 v28, v42, v28, v9
	if (ex) { precise float r0 = F(v42) * F(v28); precise float r1 = r0 + F(v9); v28 = U(r1); }
	// 179: v_sub_f32_e32 v9, v12, v9
	if (ex) { float r0 = esc_fsub(F(v12), F(v9)); v9 = U(r0); }
	// 180: v_mad_f32 v33, v42, v26, v10
	if (ex) { precise float r0 = F(v42) * F(v26); precise float r1 = r0 + F(v10); v33 = U(r1); }
	// 181: v_sub_f32_e32 v10, v13, v10
	if (ex) { float r0 = esc_fsub(F(v13), F(v10)); v10 = U(r0); }
	// 182: v_mad_f32 v34, v42, v21, v11
	if (ex) { precise float r0 = F(v42) * F(v21); precise float r1 = r0 + F(v11); v34 = U(r1); }
	// 183: v_sub_f32_e32 v11, v14, v11
	if (ex) { float r0 = esc_fsub(F(v14), F(v11)); v11 = U(r0); }
	m106 = ex && (F(0x3f000000u) < F(v3)); // 184: v_cmp_lt_f32_e32 vcc, 0.5, v3
	// 185: v_mac_f32_e32 v63, v31, v42
	if (ex) { precise float r0 = F(v31) * F(v42); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 186: v_mac_f32_e32 v65, v58, v42
	if (ex) { precise float r0 = F(v58) * F(v42); precise float r1 = r0 + F(v65); v65 = U(r1); }
	// 187: v_mac_f32_e64 v48, v29, -v30
	if (ex) { precise float r0 = F(v29) * (-F(v30)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 188: v_mac_f32_e32 v64, v59, v42
	if (ex) { precise float r0 = F(v59) * F(v42); precise float r1 = r0 + F(v64); v64 = U(r1); }
	// 189: v_mac_f32_e32 v44, v53, v30
	if (ex) { precise float r0 = F(v53) * F(v30); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 190: v_mac_f32_e32 v66, v60, v42
	if (ex) { precise float r0 = F(v60) * F(v42); precise float r1 = r0 + F(v66); v66 = U(r1); }
	// 191: v_mac_f32_e64 v45, v27, -v25
	if (ex) { precise float r0 = F(v27) * (-F(v25)); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 192: v_mac_f32_e32 v67, v47, v42
	if (ex) { precise float r0 = F(v47) * F(v42); precise float r1 = r0 + F(v67); v67 = U(r1); }
	// 193: v_mac_f32_e32 v49, v50, v25
	if (ex) { precise float r0 = F(v50) * F(v25); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 194: v_mad_f32 v12, v15, v43, v0
	if (ex) { precise float r0 = F(v15) * F(v43); precise float r1 = r0 + F(v0); v12 = U(r1); }
	// 195: v_mad_f32 v13, v16, v43, v1
	if (ex) { precise float r0 = F(v16) * F(v43); precise float r1 = r0 + F(v1); v13 = U(r1); }
	// 196: v_mad_f32 v25, v43, v45, v66
	if (ex) { precise float r0 = F(v43) * F(v45); precise float r1 = r0 + F(v66); v25 = U(r1); }
	// 197: v_mad_f32 v14, v17, v43, v2
	if (ex) { precise float r0 = F(v17) * F(v43); precise float r1 = r0 + F(v2); v14 = U(r1); }
	// 198: v_mad_f32 v26, v43, v49, v67
	if (ex) { precise float r0 = F(v43) * F(v49); precise float r1 = r0 + F(v67); v26 = U(r1); }
	// 199: v_mad_f32 v15, v43, v9, v28
	if (ex) { precise float r0 = F(v43) * F(v9); precise float r1 = r0 + F(v28); v15 = U(r1); }
	// 200: v_mad_f32 v16, v43, v10, v33
	if (ex) { precise float r0 = F(v43) * F(v10); precise float r1 = r0 + F(v33); v16 = U(r1); }
	// 201: v_mad_f32 v17, v43, v11, v34
	if (ex) { precise float r0 = F(v43) * F(v11); precise float r1 = r0 + F(v34); v17 = U(r1); }
	// 202: v_cndmask_b32_sdwa v27, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 203: v_mac_f32_e32 v63, v23, v43
	if (ex) { precise float r0 = F(v23) * F(v43); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 204: v_mad_f32 v23, v43, v44, v64
	if (ex) { precise float r0 = F(v43) * F(v44); precise float r1 = r0 + F(v64); v23 = U(r1); }
	// 205: v_mac_f32_e32 v36, v32, v43
	if (ex) { precise float r0 = F(v32) * F(v43); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 206: v_mac_f32_e32 v65, v48, v43
	if (ex) { precise float r0 = F(v48) * F(v43); precise float r1 = r0 + F(v65); v65 = U(r1); }
	// 207: v_mac_f32_e32 v18, v6, v43
	if (ex) { precise float r0 = F(v6) * F(v43); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 208: v_mac_f32_e32 v19, v7, v43
	if (ex) { precise float r0 = F(v7) * F(v43); precise float r1 = r0 + F(v19); v19 = U(r1); }
	ex = m22 && !ex; // 209: s_andn2_b64 exec, s[22:23], exec
	// 212: buffer_load_format_xyzw v[0:3], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; v3 = t[3]; }
	// 213: buffer_load_format_xyz v[12:14], v5, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v12 = t[0]; v13 = t[1]; v14 = t[2]; }
	// 214: buffer_load_format_xy v[18:19], v5, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v5, 0u); v18 = t[0]; v19 = t[1]; }
	// 215: buffer_load_format_xyz v[15:17], v5, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v5, 0u); v15 = t[0]; v16 = t[1]; v17 = t[2]; }
	// 216: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 217: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 218: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 220: v_mad_f32 v0, 2.0, v0, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v0); precise float r1 = r0 + F(0xbf800000u); v0 = U(r1); }
	// 221: v_mad_f32 v1, 2.0, v1, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v1); precise float r1 = r0 + F(0xbf800000u); v1 = U(r1); }
	// 222: v_mad_f32 v6, 2.0, v2, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v2); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v3)); // 223: v_cmp_lt_f32_e32 vcc, 0.5, v3
	// 224: v_mul_f32_e32 v2, v0, v0
	if (ex) { float r0 = esc_fmul(F(v0), F(v0)); v2 = U(r0); }
	// 225: v_cndmask_b32_sdwa v27, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 226: v_mac_f32_e32 v2, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 227: v_mac_f32_e32 v2, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 228: v_sub_f32_e32 v3, 2.0, v2
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v2)); v3 = U(r0); }
	// 229: v_sub_f32_e32 v2, 1.0, v2
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v2)); v2 = U(r0); }
	// 230: v_sqrt_f32_e32 v3, v3
	if (ex) { v3 = U(sqrt(flush(F(v3)))); }
	// 231: v_mul_f32_e32 v0, v3, v0
	if (ex) { float r0 = esc_fmul(F(v3), F(v0)); v0 = U(r0); }
	// 232: v_mul_f32_e32 v21, v3, v1
	if (ex) { float r0 = esc_fmul(F(v3), F(v1)); v21 = U(r0); }
	// 233: v_mul_f32_e32 v7, v3, v6
	if (ex) { float r0 = esc_fmul(F(v3), F(v6)); v7 = U(r0); }
	// 234: v_mul_f32_e32 v11, -2.0, v0
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v0)); v11 = U(r0); }
	// 235: v_mul_f32_e32 v3, -2.0, v21
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v21)); v3 = U(r0); }
	// 236: v_mul_f32_e32 v9, 2.0, v21
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v21)); v9 = U(r0); }
	// 237: v_mul_f32_e32 v1, 2.0, v7
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v7)); v1 = U(r0); }
	// 238: v_mul_f32_e32 v24, v0, v11
	if (ex) { float r0 = esc_fmul(F(v0), F(v11)); v24 = U(r0); }
	// 239: v_mul_f32_e32 v22, v21, v3
	if (ex) { float r0 = esc_fmul(F(v21), F(v3)); v22 = U(r0); }
	// 240: v_mul_f32_e32 v20, v2, v9
	if (ex) { float r0 = esc_fmul(F(v2), F(v9)); v20 = U(r0); }
	// 241: v_mul_f32_e32 v23, v2, v11
	if (ex) { float r0 = esc_fmul(F(v2), F(v11)); v23 = U(r0); }
	// 242: v_mul_f32_e32 v25, v2, v1
	if (ex) { float r0 = esc_fmul(F(v2), F(v1)); v25 = U(r0); }
	// 243: v_mul_f32_e32 v26, v2, v3
	if (ex) { float r0 = esc_fmul(F(v2), F(v3)); v26 = U(r0); }
	// 244: v_mac_f32_e64 v24, v9, -v21
	if (ex) { precise float r0 = F(v9) * (-F(v21)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 245: v_mac_f32_e64 v22, v1, -v7
	if (ex) { precise float r0 = F(v1) * (-F(v7)); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 246: v_mad_f32 v65, -v7, v11, v20
	if (ex) { precise float r0 = (-F(v7)) * F(v11); precise float r1 = r0 + F(v20); v65 = U(r1); }
	// 247: v_mac_f32_e32 v23, v9, v7
	if (ex) { precise float r0 = F(v9) * F(v7); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 248: v_mac_f32_e64 v25, v3, -v0
	if (ex) { precise float r0 = F(v3) * (-F(v0)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 249: v_add_f32_e32 v63, 1.0, v24
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v24)); v63 = U(r0); }
	// 250: v_add_f32_e32 v36, 1.0, v22
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v22)); v36 = U(r0); }
	// 251: v_mac_f32_e32 v26, v1, v0
	if (ex) { precise float r0 = F(v1) * F(v0); precise float r1 = r0 + F(v26); v26 = U(r1); }
	ex = m22; // 253: s_mov_b64 exec, s[22:23]
	// 256: v_add_nc_u32_sdwa v8, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v8 = (((s10 >> 0u) & 0xffffu) + v8); }
	s4 = (s10 >> (0x00000010u & 31u)); // 257: s_lshr_b32 s4, s10, 16
	// 260: s_load_dword vcc_lo, s[0:1], null
	s106 = ubo(0);
	// 262: buffer_load_dword v1, v8, s[16:19], 0 idxen offset:96
	if (ex) v1 = ubo(58);
	s8 = uint(int(s106) * int(s4)); // 264: s_mul_i32 s8, vcc_lo, s4
	// 266: v_and_b32_e32 v0, 2, v1
	if (ex) { v0 = (0x00000002u & v1); }
	// 267: v_and_b32_e32 v1, 6, v1
	if (ex) { v1 = (0x00000006u & v1); }
	m106 = ex && (0x00000000u != v0); // 268: v_cmp_ne_u32_e32 vcc, 0, v0
	m4 = ex && (0x00000004u == v1); // 269: v_cmp_eq_u32_sdwa s[4:5], 4, v1 src0_sel:DWORD src1_sel:DWORD
	// 270: v_cndmask_b32_sdwa v22, 1.0, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v22 = (m106 ? 0x00000000u : 0x3f800000u); }
	m6 = ex; ex = ex && m20; // 271: s_and_saveexec_b64 s[6:7], s[20:21]
	// 273: v_mov_b32_e32 v0, v22
	if (ex) { v0 = v22; }
	// 274: v_mov_b32_e32 v1, v22
	if (ex) { v1 = v22; }
	m106 = ex; ex = ex && m4; // 275: s_and_saveexec_b64 vcc, s[4:5]
	// 277: v_add_nc_u32_e32 v0, s8, v40
	if (ex) { v0 = (s8 + v40); }
	// 278: v_add_nc_u32_e32 v1, s8, v41
	if (ex) { v1 = (s8 + v41); }
	// 279: v_add_nc_u32_e32 v2, s8, v4
	if (ex) { v2 = (s8 + v4); }
	// 280: buffer_load_format_x v22, v0, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v0, 0u); v22 = t[0]; }
	// 281: buffer_load_format_x v0, v1, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v1, 0u); v0 = t[0]; }
	// 282: buffer_load_format_x v1, v2, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v2, 0u); v1 = t[0]; }
	ex = m106; // 283: s_mov_b64 exec, vcc
	// 285: v_sub_f32_e32 v0, v0, v22
	if (ex) { float r0 = esc_fsub(F(v0), F(v22)); v0 = U(r0); }
	// 287: v_sub_f32_e32 v1, v1, v22
	if (ex) { float r0 = esc_fsub(F(v1), F(v22)); v1 = U(r0); }
	// 288: v_mac_f32_e32 v22, v0, v42
	if (ex) { precise float r0 = F(v0) * F(v42); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 289: v_mac_f32_e32 v22, v1, v43
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v22); v22 = U(r1); }
	ex = m6 && !ex; // 290: s_andn2_b64 exec, s[6:7], exec
	ex = m4 && ex; // 292: s_and_b64 exec, s[4:5], exec
	// 294: v_add_nc_u32_e32 v0, s8, v5
	if (ex) { v0 = (s8 + v5); }
	// 295: buffer_load_format_x v22, v0, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v0, 0u); v22 = t[0]; }
	ex = m6; // 296: s_mov_b64 exec, s[6:7]
	// 297: s_load_dwordx16 s[0:15], s[26:27], 0xc0
	s0 = ubo(1);
	s1 = ubo(2);
	s2 = ubo(3);
	s3 = ubo(4);
	s4 = ubo(5);
	s5 = ubo(6);
	s6 = ubo(7);
	s7 = ubo(8);
	s8 = ubo(9);
	s9 = ubo(10);
	s10 = ubo(11);
	s11 = ubo(12);
	s12 = ubo(13);
	s13 = ubo(14);
	s14 = ubo(15);
	s15 = ubo(16);
	// 298: buffer_load_dwordx4 v[0:3], v8, s[16:19], 0 idxen offset:32
	if (ex) v0 = ubo(42);
	if (ex) v1 = ubo(43);
	if (ex) v2 = ubo(44);
	if (ex) v3 = ubo(45);
	// 299: buffer_load_dwordx4 v[4:7], v8, s[16:19], 0 idxen offset:16
	if (ex) v4 = ubo(38);
	if (ex) v5 = ubo(39);
	if (ex) v6 = ubo(40);
	if (ex) v7 = ubo(41);
	// 300: buffer_load_dwordx4 v[8:11], v8, s[16:19], 0 idxen
	if (ex) v8 = ubo(34);
	if (ex) v9 = ubo(35);
	if (ex) v10 = ubo(36);
	if (ex) v11 = ubo(37);
	// 301: s_load_dwordx8 s[16:23], s[26:27], 0x140
	s16 = ubo(17);
	s17 = ubo(18);
	s18 = ubo(19);
	s19 = ubo(20);
	s20 = ubo(21);
	s21 = ubo(22);
	s22 = ubo(23);
	s23 = ubo(24);
	// 302: s_load_dwordx4 s[28:31], s[26:27], 0x170
	s28 = ubo(25);
	s29 = ubo(26);
	s30 = ubo(27);
	s31 = ubo(28);
	// 303: s_load_dwordx2 s[24:25], s[26:27], 0x1c0
	s24 = ubo(29);
	s25 = ubo(30);
	// 304: s_load_dwordx2 s[32:33], s[26:27], 0x2d0
	s32 = ubo(31);
	s33 = ubo(32);
	// 305: s_load_dword vcc_lo, s[26:27], 0x2d8
	s106 = ubo(33);
	// 306: v_cvt_pknorm_u16_f32 v17, v17, 0
	if (ex) { v17 = pknorm_u16(F(v17), F(0x00000000u)); }
	// 307: v_cvt_pknorm_u16_f32 v15, v15, v16
	if (ex) { v15 = pknorm_u16(F(v15), F(v16)); }
	// 308: v_cvt_i32_f32_e32 v16, v27
	if (ex) { v16 = cvt_i32(F(v27)); }
	// 310: v_mad_f32 v28, v2, v14, v3
	if (ex) { precise float r0 = F(v2) * F(v14); precise float r1 = r0 + F(v3); v28 = U(r1); }
	// 312: v_mad_f32 v29, v6, v14, v7
	if (ex) { precise float r0 = F(v6) * F(v14); precise float r1 = r0 + F(v7); v29 = U(r1); }
	// 314: v_mul_f32_e32 v27, v26, v10
	if (ex) { float r0 = esc_fmul(F(v26), F(v10)); v27 = U(r0); }
	// 315: v_mul_f32_e32 v7, v63, v10
	if (ex) { float r0 = esc_fmul(F(v63), F(v10)); v7 = U(r0); }
	// 316: v_mad_f32 v10, v10, v14, v11
	if (ex) { precise float r0 = F(v10) * F(v14); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 317: v_mac_f32_e32 v28, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 318: v_mac_f32_e32 v29, v13, v5
	if (ex) { precise float r0 = F(v13) * F(v5); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 319: v_mad_f32 v30, v25, v9, v27
	if (ex) { precise float r0 = F(v25) * F(v9); precise float r1 = r0 + F(v27); v30 = U(r1); }
	// 320: v_mul_f32_e32 v11, v26, v6
	if (ex) { float r0 = esc_fmul(F(v26), F(v6)); v11 = U(r0); }
	// 321: v_mul_f32_e32 v14, v63, v6
	if (ex) { float r0 = esc_fmul(F(v63), F(v6)); v14 = U(r0); }
	// 322: v_mac_f32_e32 v28, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 323: v_mac_f32_e32 v7, v9, v23
	if (ex) { precise float r0 = F(v9) * F(v23); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 324: v_mac_f32_e32 v29, v12, v4
	if (ex) { precise float r0 = F(v12) * F(v4); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 325: v_mac_f32_e32 v10, v13, v9
	if (ex) { precise float r0 = F(v13) * F(v9); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 326: v_mul_f32_e32 v6, v26, v2
	if (ex) { float r0 = esc_fmul(F(v26), F(v2)); v6 = U(r0); }
	// 327: v_add_f32_e32 v3, v28, v39
	if (ex) { float r0 = esc_fadd(F(v28), F(v39)); v3 = U(r0); }
	// 328: v_mad_f32 v28, v25, v5, v11
	if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v11); v28 = U(r1); }
	// 329: v_mad_f32 v31, v23, v5, v14
	if (ex) { precise float r0 = F(v23) * F(v5); precise float r1 = r0 + F(v14); v31 = U(r1); }
	// 330: v_mul_f32_e32 v5, v63, v2
	if (ex) { float r0 = esc_fmul(F(v63), F(v2)); v5 = U(r0); }
	// 331: v_mac_f32_e32 v30, v36, v8
	if (ex) { precise float r0 = F(v36) * F(v8); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 332: v_mac_f32_e32 v7, v65, v8
	if (ex) { precise float r0 = F(v65) * F(v8); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 334: v_mad_f32 v13, s2, v3, s3
	if (ex) { precise float r0 = F(s2) * F(v3); precise float r1 = r0 + F(s3); v13 = U(r1); }
	// 335: v_add_f32_e32 v2, v29, v38
	if (ex) { float r0 = esc_fadd(F(v29), F(v38)); v2 = U(r0); }
	// 336: v_mad_f32 v27, v8, v12, v10
	if (ex) { precise float r0 = F(v8) * F(v12); precise float r1 = r0 + F(v10); v27 = U(r1); }
	// 337: v_mad_f32 v14, s14, v3, s15
	if (ex) { precise float r0 = F(s14) * F(v3); precise float r1 = r0 + F(s15); v14 = U(r1); }
	// 338: v_mad_f32 v24, s6, v3, s7
	if (ex) { precise float r0 = F(s6) * F(v3); precise float r1 = r0 + F(s7); v24 = U(r1); }
	// 339: v_mul_f32_e32 v12, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v12 = U(r0); }
	// 340: v_mul_f32_e32 v8, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v8 = U(r0); }
	// 341: v_mac_f32_e32 v28, v36, v4
	if (ex) { precise float r0 = F(v36) * F(v4); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 342: v_mac_f32_e32 v6, v1, v25
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 343: v_mac_f32_e32 v31, v65, v4
	if (ex) { precise float r0 = F(v65) * F(v4); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 344: v_mac_f32_e32 v5, v1, v23
	if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 345: v_add_f32_e32 v1, v27, v37
	if (ex) { float r0 = esc_fadd(F(v27), F(v37)); v1 = U(r0); }
	// 346: v_mad_f32 v4, s10, v3, s11
	if (ex) { precise float r0 = F(s10) * F(v3); precise float r1 = r0 + F(s11); v4 = U(r1); }
	// 347: v_mac_f32_e32 v13, s1, v2
	if (ex) { precise float r0 = F(s1) * F(v2); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 348: v_mac_f32_e32 v14, s13, v2
	if (ex) { precise float r0 = F(s13) * F(v2); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 349: v_mac_f32_e32 v24, s5, v2
	if (ex) { precise float r0 = F(s5) * F(v2); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 350: v_mac_f32_e32 v12, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 351: v_mac_f32_e32 v6, v36, v0
	if (ex) { precise float r0 = F(v36) * F(v0); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 352: v_mad_f32 v0, v0, v65, v5
	if (ex) { precise float r0 = F(v0) * F(v65); precise float r1 = r0 + F(v5); v0 = U(r1); }
	// 353: v_mac_f32_e32 v8, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 354: v_mad_f32 v5, s0, v1, v13
	if (ex) { precise float r0 = F(s0) * F(v1); precise float r1 = r0 + F(v13); v5 = U(r1); }
	// 355: v_mad_f32 v9, s12, v1, v14
	if (ex) { precise float r0 = F(s12) * F(v1); precise float r1 = r0 + F(v14); v9 = U(r1); }
	// 356: v_mad_f32 v20, s4, v1, v24
	if (ex) { precise float r0 = F(s4) * F(v1); precise float r1 = r0 + F(v24); v20 = U(r1); }
	// 357: v_mac_f32_e32 v4, s9, v2
	if (ex) { precise float r0 = F(s9) * F(v2); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 358: v_mad_f32 v24, v6, v6, v12
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v12); v24 = U(r1); }
	// 359: v_mad_f32 v10, v3, s30, s31
	if (ex) { precise float r0 = F(v3) * F(s30); precise float r1 = r0 + F(s31); v10 = U(r1); }
	// 360: v_mad_f32 v11, v3, s18, s19
	if (ex) { precise float r0 = F(v3) * F(s18); precise float r1 = r0 + F(s19); v11 = U(r1); }
	// 361: v_mad_f32 v12, v3, s22, s23
	if (ex) { precise float r0 = F(v3) * F(s22); precise float r1 = r0 + F(s23); v12 = U(r1); }
	// 362: v_mac_f32_e32 v8, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 363: v_mac_f32_e32 v5, s24, v9
	if (ex) { precise float r0 = F(s24) * F(v9); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 364: v_mac_f32_e32 v20, s25, v9
	if (ex) { precise float r0 = F(s25) * F(v9); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 365: v_mac_f32_e32 v4, s8, v1
	if (ex) { precise float r0 = F(s8) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 366: v_rsq_f32_e32 v21, v24
	if (ex) { v21 = U(inversesqrt(flush(F(v24)))); }
	// 367: v_rsq_f32_e32 v13, v8
	if (ex) { v13 = U(inversesqrt(flush(F(v8)))); }
	// 368: v_mad_f32 v14, v2, s29, v10
	if (ex) { precise float r0 = F(v2) * F(s29); precise float r1 = r0 + F(v10); v14 = U(r1); }
	// 369: v_mad_f32 v10, v2, s17, v11
	if (ex) { precise float r0 = F(v2) * F(s17); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 370: v_mad_f32 v11, v2, s21, v12
	if (ex) { precise float r0 = F(v2) * F(s21); precise float r1 = r0 + F(v12); v11 = U(r1); }
	pos = vec4(F(v5), F(v20), F(v4), F(v9)); // 371: exp pos0 v5, v20, v4, v9 done
	// 372: v_mul_f32_e32 v8, v21, v6
	if (ex) { float r0 = esc_fmul(F(v21), F(v6)); v8 = U(r0); }
	// 373: v_mul_f32_e32 v6, v21, v30
	if (ex) { float r0 = esc_fmul(F(v21), F(v30)); v6 = U(r0); }
	// 374: v_mul_f32_e32 v12, v21, v28
	if (ex) { float r0 = esc_fmul(F(v21), F(v28)); v12 = U(r0); }
	// 375: v_mul_f32_e32 v21, v13, v31
	if (ex) { float r0 = esc_fmul(F(v13), F(v31)); v21 = U(r0); }
	// 376: v_mul_f32_e32 v0, v13, v0
	if (ex) { float r0 = esc_fmul(F(v13), F(v0)); v0 = U(r0); }
	// 377: v_mul_f32_e32 v7, v13, v7
	if (ex) { float r0 = esc_fmul(F(v13), F(v7)); v7 = U(r0); }
	// 378: v_subrev_f32_e32 v23, vcc_lo, v3
	if (ex) { float r0 = esc_fsub(F(v3), F(s106)); v23 = U(r0); }
	// 379: v_subrev_f32_e32 v3, s32, v1
	if (ex) { float r0 = esc_fsub(F(v1), F(s32)); v3 = U(r0); }
	// 380: v_subrev_f32_e32 v13, s33, v2
	if (ex) { float r0 = esc_fsub(F(v2), F(s33)); v13 = U(r0); }
	// 381: v_mac_f32_e32 v14, s28, v1
	if (ex) { precise float r0 = F(s28) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 382: v_mac_f32_e32 v10, s16, v1
	if (ex) { precise float r0 = F(s16) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 383: v_mac_f32_e32 v11, s20, v1
	if (ex) { precise float r0 = F(s20) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 384: v_cvt_pkrtz_f16_f32_e32 v8, v8, v22
	if (ex) { v8 = pkrtz(F(v8), F(v22)); }
	// 385: v_cvt_pkrtz_f16_f32_e32 v1, v6, v12
	if (ex) { v1 = pkrtz(F(v6), F(v12)); }
	// 386: v_cvt_pkrtz_f16_f32_e32 v0, v21, v0
	if (ex) { v0 = pkrtz(F(v21), F(v0)); }
	// 387: v_cvt_pkrtz_f16_f32_e32 v2, v23, v7
	if (ex) { v2 = pkrtz(F(v23), F(v7)); }
	// 388: v_cvt_pkrtz_f16_f32_e32 v3, v3, v13
	if (ex) { v3 = pkrtz(F(v3), F(v13)); }
	// 389: v_mac_f32_e32 v10, s24, v14
	if (ex) { precise float r0 = F(s24) * F(v14); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 390: v_mac_f32_e32 v11, s25, v14
	if (ex) { precise float r0 = F(s25) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	par[0] = uvec4(v18, v19, v10, v11); // 391: exp param0 v18, v19, v10, v11
	par[1] = uvec4(v14, 0u, 0u, 0u); // 392: exp param1 v14, off, off, off
	par[2] = uvec4(v16, v3, v2, v0); // 393: exp param2 v16, v3, v2, v0
	par[3] = uvec4(v1, v8, v15, v17); // 394: exp param3 v1, v8, v15, v17
}
