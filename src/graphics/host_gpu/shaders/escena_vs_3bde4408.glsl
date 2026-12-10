// GENERADO por tools/rn/escena/gen.py desde 3bde440878f2ad60 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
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
	// 16: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 17: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 18: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 20: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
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
	// 35: buffer_load_format_x v43, v6, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v6, 0u); v43 = t[0]; }
	// 36: buffer_load_format_x v42, v0, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v0, 0u); v42 = t[0]; }
	// 37: v_cvt_f32_u32_sdwa v0, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v0 = U(float(((v2 >> 16u) & 0xffffu))); }
	// 38: v_cvt_f32_u32_sdwa v6, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v6 = U(float(((v2 >> 0u) & 0xffffu))); }
	// 39: v_cvt_f32_ubyte3_e32 v2, v1
	if (ex) { v2 = U(float((v1 >> 24u) & 0xffu)); }
	// 40: v_cvt_f32_ubyte2_e32 v1, v1
	if (ex) { v1 = U(float((v1 >> 16u) & 0xffu)); }
	// 41: v_madak_f32 v39, s11, v3, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v3); precise float r1 = r0 + F(0xbecccccdu); v39 = U(r1); }
	// 42: v_madak_f32 v40, s11, v0, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v0); precise float r1 = r0 + F(0xbecccccdu); v40 = U(r1); }
	// 43: v_madak_f32 v41, s11, v6, 0xbecccccd
	if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(0xbecccccdu); v41 = U(r1); }
	// 44: v_mul_f32_e32 v44, 0x3c000000, v2
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v2)); v44 = U(r0); }
	// 45: v_mul_f32_e32 v45, 0x3c000000, v1
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v1)); v45 = U(r0); }
	ex = m106; // 46: s_mov_b64 exec, vcc
	m22 = ex; ex = ex && m20; // 51: s_and_saveexec_b64 s[22:23], s[20:21]
	// 54: buffer_load_format_xyz v[32:34], v42, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v42, 0u); v32 = t[0]; v33 = t[1]; v34 = t[2]; }
	// 55: buffer_load_format_xyz v[29:31], v43, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v43, 0u); v29 = t[0]; v30 = t[1]; v31 = t[2]; }
	// 56: buffer_load_format_xyzw v[16:19], v4, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v4, 0u); v16 = t[0]; v17 = t[1]; v18 = t[2]; v19 = t[3]; }
	// 57: buffer_load_format_xyz v[26:28], v43, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v43, 0u); v26 = t[0]; v27 = t[1]; v28 = t[2]; }
	// 58: buffer_load_format_xyz v[20:22], v42, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v42, 0u); v20 = t[0]; v21 = t[1]; v22 = t[2]; }
	// 59: buffer_load_format_xyz v[23:25], v4, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v4, 0u); v23 = t[0]; v24 = t[1]; v25 = t[2]; }
	// 60: buffer_load_format_xy v[37:38], v43, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v43, 0u); v37 = t[0]; v38 = t[1]; }
	// 61: buffer_load_format_xy v[6:7], v42, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v42, 0u); v6 = t[0]; v7 = t[1]; }
	// 62: buffer_load_format_xy v[35:36], v4, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v4, 0u); v35 = t[0]; v36 = t[1]; }
	// 63: buffer_load_format_xyzw v[0:3], v42, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v42, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; v3 = t[3]; }
	// 64: buffer_load_format_xyzw v[12:15], v43, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v43, 0u); v12 = t[0]; v13 = t[1]; v14 = t[2]; v15 = t[3]; }
	// 65: buffer_load_format_xyzw v[64:67], v4, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v4, 0u); v64 = t[0]; v65 = t[1]; v66 = t[2]; v67 = t[3]; }
	// 67: v_mad_f32 v46, 2.0, v32, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v32); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 68: v_mad_f32 v47, 2.0, v33, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v33); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 69: v_mad_f32 v48, 2.0, v34, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v34); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 71: v_mad_f32 v29, 2.0, v29, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v29); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 73: v_mad_f32 v33, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 74: v_mul_f32_e32 v32, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v32 = U(r0); }
	// 75: v_mad_f32 v30, 2.0, v30, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v30); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 76: v_mad_f32 v49, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 77: v_mul_f32_e32 v17, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v17 = U(r0); }
	// 78: v_mul_f32_e32 v50, v33, v33
	if (ex) { float r0 = esc_fmul(F(v33), F(v33)); v50 = U(r0); }
	// 79: v_mac_f32_e32 v32, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 80: v_mad_f32 v34, 2.0, v31, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v31); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	// 81: v_mad_f32 v18, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 82: v_mac_f32_e32 v17, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 83: v_mac_f32_e32 v50, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 84: v_mac_f32_e32 v32, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 86: v_sub_f32_e32 v9, v26, v20
	if (ex) { float r0 = esc_fsub(F(v26), F(v20)); v9 = U(r0); }
	// 88: v_sub_f32_e32 v0, v27, v21
	if (ex) { float r0 = esc_fsub(F(v27), F(v21)); v0 = U(r0); }
	// 89: v_sub_f32_e32 v16, v28, v22
	if (ex) { float r0 = esc_fsub(F(v28), F(v22)); v16 = U(r0); }
	// 90: v_mac_f32_e32 v50, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 91: v_sub_f32_e32 v28, 2.0, v32
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v32)); v28 = U(r0); }
	// 92: v_sub_f32_e32 v31, 1.0, v32
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v32)); v31 = U(r0); }
	// 93: v_mad_f32 v32, v34, v34, v17
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v17); v32 = U(r1); }
	// 94: v_mad_f32 v9, v9, v44, v20
	if (ex) { precise float r0 = F(v9) * F(v44); precise float r1 = r0 + F(v20); v9 = U(r1); }
	// 95: v_sub_f32_e32 v27, 2.0, v50
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v50)); v27 = U(r0); }
	// 96: v_sqrt_f32_e32 v17, v28
	if (ex) { v17 = U(sqrt(flush(F(v28)))); }
	// 97: v_sub_f32_e32 v26, 1.0, v50
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v50)); v26 = U(r0); }
	// 98: v_sub_f32_e32 v28, 2.0, v32
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v32)); v28 = U(r0); }
	// 99: v_sub_f32_e32 v32, 1.0, v32
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v32)); v32 = U(r0); }
	// 100: v_sqrt_f32_e32 v27, v27
	if (ex) { v27 = U(sqrt(flush(F(v27)))); }
	// 101: v_mul_f32_e32 v50, v17, v46
	if (ex) { float r0 = esc_fmul(F(v17), F(v46)); v50 = U(r0); }
	// 102: v_mul_f32_e32 v52, v17, v47
	if (ex) { float r0 = esc_fmul(F(v17), F(v47)); v52 = U(r0); }
	// 103: v_mul_f32_e32 v47, v17, v48
	if (ex) { float r0 = esc_fmul(F(v17), F(v48)); v47 = U(r0); }
	// 104: v_sqrt_f32_e32 v53, v28
	if (ex) { v53 = U(sqrt(flush(F(v28)))); }
	// 105: v_mul_f32_e32 v17, v27, v33
	if (ex) { float r0 = esc_fmul(F(v27), F(v33)); v17 = U(r0); }
	// 106: v_mul_f32_e32 v59, -2.0, v50
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v50)); v59 = U(r0); }
	// 107: v_mul_f32_e32 v28, -2.0, v52
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v52)); v28 = U(r0); }
	// 108: v_mul_f32_e32 v55, 2.0, v52
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v52)); v55 = U(r0); }
	// 109: v_mul_f32_e32 v54, 2.0, v47
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v47)); v54 = U(r0); }
	// 110: v_mul_f32_e32 v29, v53, v29
	if (ex) { float r0 = esc_fmul(F(v53), F(v29)); v29 = U(r0); }
	// 111: v_mul_f32_e32 v48, v27, v49
	if (ex) { float r0 = esc_fmul(F(v27), F(v49)); v48 = U(r0); }
	// 112: v_mul_f32_e32 v49, v53, v30
	if (ex) { float r0 = esc_fmul(F(v53), F(v30)); v49 = U(r0); }
	// 113: v_mul_f32_e32 v30, v52, v28
	if (ex) { float r0 = esc_fmul(F(v52), F(v28)); v30 = U(r0); }
	// 114: v_mul_f32_e32 v53, v53, v34
	if (ex) { float r0 = esc_fmul(F(v53), F(v34)); v53 = U(r0); }
	// 115: v_mul_f32_e32 v46, -2.0, v29
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v29)); v46 = U(r0); }
	// 116: v_mul_f32_e32 v63, v31, v55
	if (ex) { float r0 = esc_fmul(F(v31), F(v55)); v63 = U(r0); }
	// 117: v_mul_f32_e32 v33, -2.0, v49
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v49)); v33 = U(r0); }
	// 118: v_mac_f32_e64 v30, v54, -v47
	if (ex) { precise float r0 = F(v54) * (-F(v47)); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 119: v_mul_f32_e32 v62, v31, v54
	if (ex) { float r0 = esc_fmul(F(v31), F(v54)); v62 = U(r0); }
	// 120: v_mul_f32_e32 v56, v31, v28
	if (ex) { float r0 = esc_fmul(F(v31), F(v28)); v56 = U(r0); }
	// 121: v_mul_f32_e32 v51, 2.0, v49
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v49)); v51 = U(r0); }
	// 122: v_mul_f32_e32 v34, -2.0, v17
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v17)); v34 = U(r0); }
	// 123: v_add_f32_e32 v30, 1.0, v30
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v30)); v30 = U(r0); }
	// 124: v_mul_f32_e32 v27, v27, v18
	if (ex) { float r0 = esc_fmul(F(v27), F(v18)); v27 = U(r0); }
	// 125: v_mac_f32_e64 v63, v59, -v47
	if (ex) { precise float r0 = F(v59) * (-F(v47)); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 126: v_mac_f32_e64 v62, v28, -v50
	if (ex) { precise float r0 = F(v28) * (-F(v50)); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 127: v_mul_f32_e32 v28, v50, v59
	if (ex) { float r0 = esc_fmul(F(v50), F(v59)); v28 = U(r0); }
	// 128: v_mad_f32 v57, v49, v33, -v30
	if (ex) { precise float r0 = F(v49) * F(v33); precise float r1 = r0 + (-F(v30)); v57 = U(r1); }
	// 129: v_sub_f32_e32 v18, v37, v6
	if (ex) { float r0 = esc_fsub(F(v37), F(v6)); v18 = U(r0); }
	// 130: v_mul_f32_e32 v37, v31, v59
	if (ex) { float r0 = esc_fmul(F(v31), F(v59)); v37 = U(r0); }
	// 131: v_mad_f32 v58, v32, v51, -v63
	if (ex) { precise float r0 = F(v32) * F(v51); precise float r1 = r0 + (-F(v63)); v58 = U(r1); }
	// 132: v_mac_f32_e64 v28, v55, -v52
	if (ex) { precise float r0 = F(v55) * (-F(v52)); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 133: v_sub_f32_e32 v20, v23, v20
	if (ex) { float r0 = esc_fsub(F(v23), F(v20)); v20 = U(r0); }
	// 134: v_mad_f32 v0, v0, v44, v21
	if (ex) { precise float r0 = F(v0) * F(v44); precise float r1 = r0 + F(v21); v0 = U(r1); }
	// 135: v_mad_f32 v47, v47, v55, v37
	if (ex) { precise float r0 = F(v47) * F(v55); precise float r1 = r0 + F(v37); v47 = U(r1); }
	// 136: v_mul_f32_e32 v55, 2.0, v53
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v53)); v55 = U(r0); }
	// 137: v_add_f32_e32 v52, 1.0, v28
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v28)); v52 = U(r0); }
	// 138: v_mad_f32 v37, v50, v54, v56
	if (ex) { precise float r0 = F(v50) * F(v54); precise float r1 = r0 + F(v56); v37 = U(r1); }
	// 139: v_mul_f32_e32 v50, 2.0, v48
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v48)); v50 = U(r0); }
	// 140: v_mad_f32 v60, v32, v46, -v47
	if (ex) { precise float r0 = F(v32) * F(v46); precise float r1 = r0 + (-F(v47)); v60 = U(r1); }
	// 141: v_mad_f32 v61, v32, v55, -v62
	if (ex) { precise float r0 = F(v32) * F(v55); precise float r1 = r0 + (-F(v62)); v61 = U(r1); }
	// 142: v_mad_f32 v59, v29, v46, -v52
	if (ex) { precise float r0 = F(v29) * F(v46); precise float r1 = r0 + (-F(v52)); v59 = U(r1); }
	// 143: v_mad_f32 v28, v17, v34, -v52
	if (ex) { precise float r0 = F(v17) * F(v34); precise float r1 = r0 + (-F(v52)); v28 = U(r1); }
	// 144: v_mad_f32 v56, v32, v33, -v37
	if (ex) { precise float r0 = F(v32) * F(v33); precise float r1 = r0 + (-F(v37)); v56 = U(r1); }
	// 145: v_mac_f32_e64 v57, v55, -v53
	if (ex) { precise float r0 = F(v55) * (-F(v53)); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 146: v_sub_f32_e32 v32, v38, v7
	if (ex) { float r0 = esc_fsub(F(v38), F(v7)); v32 = U(r0); }
	// 147: v_mac_f32_e64 v59, v51, -v49
	if (ex) { precise float r0 = F(v51) * (-F(v49)); precise float r1 = r0 + F(v59); v59 = U(r1); }
	// 148: v_mul_f32_e32 v49, 2.0, v27
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v27)); v49 = U(r0); }
	// 149: v_mad_f32 v55, v29, v55, v56
	if (ex) { precise float r0 = F(v29) * F(v55); precise float r1 = r0 + F(v56); v55 = U(r1); }
	// 150: v_add_f32_e32 v54, 1.0, v57
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v57)); v54 = U(r0); }
	// 151: v_mad_f32 v57, v26, v50, -v63
	if (ex) { precise float r0 = F(v26) * F(v50); precise float r1 = r0 + (-F(v63)); v57 = U(r1); }
	// 152: v_add_f32_e32 v59, 1.0, v59
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v59)); v59 = U(r0); }
	// 153: v_mac_f32_e64 v28, v50, -v48
	if (ex) { precise float r0 = F(v50) * (-F(v48)); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 154: v_mac_f32_e64 v58, v46, -v53
	if (ex) { precise float r0 = F(v46) * (-F(v53)); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 155: v_mac_f32_e32 v60, v51, v53
	if (ex) { precise float r0 = F(v51) * F(v53); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 156: v_mad_f32 v51, v26, v34, -v47
	if (ex) { precise float r0 = F(v26) * F(v34); precise float r1 = r0 + (-F(v47)); v51 = U(r1); }
	// 157: v_mad_f32 v53, v26, v49, -v62
	if (ex) { precise float r0 = F(v26) * F(v49); precise float r1 = r0 + (-F(v62)); v53 = U(r1); }
	// 158: v_mac_f32_e64 v61, v33, -v29
	if (ex) { precise float r0 = F(v33) * (-F(v29)); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 160: v_sub_f32_e32 v29, v13, v1
	if (ex) { float r0 = esc_fsub(F(v13), F(v1)); v29 = U(r0); }
	// 161: v_sub_f32_e32 v13, v15, v3
	if (ex) { float r0 = esc_fsub(F(v15), F(v3)); v13 = U(r0); }
	// 162: v_add_f32_e32 v15, 1.0, v28
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v28)); v15 = U(r0); }
	// 163: v_mad_f32 v54, v44, v54, v30
	if (ex) { precise float r0 = F(v44) * F(v54); precise float r1 = r0 + F(v30); v54 = U(r1); }
	// 164: v_mad_f32 v38, v44, v60, v47
	if (ex) { precise float r0 = F(v44) * F(v60); precise float r1 = r0 + F(v47); v38 = U(r1); }
	// 165: v_sub_f32_e32 v46, v24, v21
	if (ex) { float r0 = esc_fsub(F(v24), F(v21)); v46 = U(r0); }
	// 166: v_mad_f32 v47, v16, v44, v22
	if (ex) { precise float r0 = F(v16) * F(v44); precise float r1 = r0 + F(v22); v47 = U(r1); }
	// 167: v_mad_f32 v32, v44, v32, v7
	if (ex) { precise float r0 = F(v44) * F(v32); precise float r1 = r0 + F(v7); v32 = U(r1); }
	// 168: v_sub_f32_e32 v7, v36, v7
	if (ex) { float r0 = esc_fsub(F(v36), F(v7)); v7 = U(r0); }
	// 169: v_mad_f32 v29, v44, v29, v1
	if (ex) { precise float r0 = F(v44) * F(v29); precise float r1 = r0 + F(v1); v29 = U(r1); }
	// 171: v_sub_f32_e32 v1, v65, v1
	if (ex) { float r0 = esc_fsub(F(v65), F(v1)); v1 = U(r0); }
	// 172: v_mad_f32 v11, v44, v13, v3
	if (ex) { precise float r0 = F(v44) * F(v13); precise float r1 = r0 + F(v3); v11 = U(r1); }
	// 173: v_sub_f32_e32 v3, v67, v3
	if (ex) { float r0 = esc_fsub(F(v67), F(v3)); v3 = U(r0); }
	m106 = ex && (F(0x3f000000u) < F(v19)); // 174: v_cmp_lt_f32_e32 vcc, 0.5, v19
	// 175: v_mul_f32_e32 v19, -2.0, v48
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v48)); v19 = U(r0); }
	// 176: v_mac_f32_e32 v52, v59, v44
	if (ex) { precise float r0 = F(v59) * F(v44); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 177: v_mac_f32_e32 v63, v58, v44
	if (ex) { precise float r0 = F(v58) * F(v44); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 178: v_mac_f32_e64 v57, v34, -v27
	if (ex) { precise float r0 = F(v34) * (-F(v27)); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 179: v_mac_f32_e32 v51, v50, v27
	if (ex) { precise float r0 = F(v50) * F(v27); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 180: v_mad_f32 v31, v48, v19, -v30
	if (ex) { precise float r0 = F(v48) * F(v19); precise float r1 = r0 + (-F(v30)); v31 = U(r1); }
	// 181: v_mad_f32 v56, v26, v19, -v37
	if (ex) { precise float r0 = F(v26) * F(v19); precise float r1 = r0 + (-F(v37)); v56 = U(r1); }
	// 182: v_sub_f32_e32 v26, v14, v2
	if (ex) { float r0 = esc_fsub(F(v14), F(v2)); v26 = U(r0); }
	// 183: v_sub_f32_e32 v48, v25, v22
	if (ex) { float r0 = esc_fsub(F(v25), F(v22)); v48 = U(r0); }
	// 184: v_mac_f32_e32 v62, v61, v44
	if (ex) { precise float r0 = F(v61) * F(v44); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 185: v_mac_f32_e64 v31, v49, -v27
	if (ex) { precise float r0 = F(v49) * (-F(v27)); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 186: v_mac_f32_e64 v53, v19, -v17
	if (ex) { precise float r0 = F(v19) * (-F(v17)); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 187: v_mad_f32 v19, v44, v18, v6
	if (ex) { precise float r0 = F(v44) * F(v18); precise float r1 = r0 + F(v6); v19 = U(r1); }
	// 188: v_sub_f32_e32 v6, v35, v6
	if (ex) { float r0 = esc_fsub(F(v35), F(v6)); v6 = U(r0); }
	// 189: v_mad_f32 v10, v44, v26, v2
	if (ex) { precise float r0 = F(v44) * F(v26); precise float r1 = r0 + F(v2); v10 = U(r1); }
	// 190: v_add_f32_e32 v33, 1.0, v31
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v31)); v33 = U(r0); }
	// 191: v_sub_f32_e32 v2, v66, v2
	if (ex) { float r0 = esc_fsub(F(v66), F(v2)); v2 = U(r0); }
	// 192: v_mac_f32_e32 v37, v55, v44
	if (ex) { precise float r0 = F(v55) * F(v44); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 193: v_mac_f32_e32 v56, v49, v17
	if (ex) { precise float r0 = F(v49) * F(v17); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 194: v_mad_f32 v23, v45, v51, v38
	if (ex) { precise float r0 = F(v45) * F(v51); precise float r1 = r0 + F(v38); v23 = U(r1); }
	// 195: v_mad_f32 v34, v45, v53, v62
	if (ex) { precise float r0 = F(v45) * F(v53); precise float r1 = r0 + F(v62); v34 = U(r1); }
	// 196: v_mad_f32 v16, v20, v45, v9
	if (ex) { precise float r0 = F(v20) * F(v45); precise float r1 = r0 + F(v9); v16 = U(r1); }
	// 197: v_mad_f32 v17, v46, v45, v0
	if (ex) { precise float r0 = F(v46) * F(v45); precise float r1 = r0 + F(v0); v17 = U(r1); }
	// 198: v_mad_f32 v21, v45, v56, v37
	if (ex) { precise float r0 = F(v45) * F(v56); precise float r1 = r0 + F(v37); v21 = U(r1); }
	// 199: v_mad_f32 v18, v48, v45, v47
	if (ex) { precise float r0 = F(v48) * F(v45); precise float r1 = r0 + F(v47); v18 = U(r1); }
	// 200: v_mad_f32 v20, v45, v7, v32
	if (ex) { precise float r0 = F(v45) * F(v7); precise float r1 = r0 + F(v32); v20 = U(r1); }
	// 201: v_mad_f32 v1, v45, v1, v29
	if (ex) { precise float r0 = F(v45) * F(v1); precise float r1 = r0 + F(v29); v1 = U(r1); }
	// 202: v_mad_f32 v2, v45, v2, v10
	if (ex) { precise float r0 = F(v45) * F(v2); precise float r1 = r0 + F(v10); v2 = U(r1); }
	// 203: v_mad_f32 v3, v45, v3, v11
	if (ex) { precise float r0 = F(v45) * F(v3); precise float r1 = r0 + F(v11); v3 = U(r1); }
	// 204: v_cndmask_b32_sdwa v27, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 205: v_mac_f32_e32 v52, v15, v45
	if (ex) { precise float r0 = F(v15) * F(v45); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 206: v_mac_f32_e32 v54, v33, v45
	if (ex) { precise float r0 = F(v33) * F(v45); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 207: v_mad_f32 v33, v45, v57, v63
	if (ex) { precise float r0 = F(v45) * F(v57); precise float r1 = r0 + F(v63); v33 = U(r1); }
	// 208: v_mac_f32_e32 v19, v6, v45
	if (ex) { precise float r0 = F(v6) * F(v45); precise float r1 = r0 + F(v19); v19 = U(r1); }
	ex = m22 && !ex; // 209: s_andn2_b64 exec, s[22:23], exec
	// 212: buffer_load_format_xyzw v[9:12], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v9 = t[0]; v10 = t[1]; v11 = t[2]; v12 = t[3]; }
	// 213: buffer_load_format_xyzw v[0:3], v5, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v5, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; v3 = t[3]; }
	// 214: buffer_load_format_xyz v[16:18], v5, s[12:15], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v16 = t[0]; v17 = t[1]; v18 = t[2]; }
	// 215: buffer_load_format_xy v[19:20], v5, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v5, 0u); v19 = t[0]; v20 = t[1]; }
	// 216: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 217: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 218: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 220: v_mad_f32 v6, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 222: v_mad_f32 v0, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v0 = U(r1); }
	// 223: v_mad_f32 v9, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v12)); // 224: v_cmp_lt_f32_e32 vcc, 0.5, v12
	// 225: v_mul_f32_e32 v7, v0, v0
	if (ex) { float r0 = esc_fmul(F(v0), F(v0)); v7 = U(r0); }
	// 226: v_cndmask_b32_sdwa v27, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 227: v_mac_f32_e32 v7, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 228: v_mac_f32_e32 v7, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 229: v_sub_f32_e32 v10, 2.0, v7
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v7)); v10 = U(r0); }
	// 230: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 231: v_sqrt_f32_e32 v10, v10
	if (ex) { v10 = U(sqrt(flush(F(v10)))); }
	// 232: v_mul_f32_e32 v0, v10, v0
	if (ex) { float r0 = esc_fmul(F(v10), F(v0)); v0 = U(r0); }
	// 233: v_mul_f32_e32 v21, v10, v6
	if (ex) { float r0 = esc_fmul(F(v10), F(v6)); v21 = U(r0); }
	// 234: v_mul_f32_e32 v11, v10, v9
	if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v11 = U(r0); }
	// 235: v_mul_f32_e32 v14, -2.0, v0
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v0)); v14 = U(r0); }
	// 236: v_mul_f32_e32 v9, -2.0, v21
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v21)); v9 = U(r0); }
	// 237: v_mul_f32_e32 v12, 2.0, v21
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v21)); v12 = U(r0); }
	// 238: v_mul_f32_e32 v6, 2.0, v11
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v11)); v6 = U(r0); }
	// 239: v_mul_f32_e32 v22, v0, v14
	if (ex) { float r0 = esc_fmul(F(v0), F(v14)); v22 = U(r0); }
	// 240: v_mul_f32_e32 v25, v21, v9
	if (ex) { float r0 = esc_fmul(F(v21), F(v9)); v25 = U(r0); }
	// 241: v_mul_f32_e32 v33, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v33 = U(r0); }
	// 242: v_mul_f32_e32 v23, v7, v14
	if (ex) { float r0 = esc_fmul(F(v7), F(v14)); v23 = U(r0); }
	// 243: v_mul_f32_e32 v34, v7, v6
	if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v34 = U(r0); }
	// 244: v_mac_f32_e64 v22, v12, -v21
	if (ex) { precise float r0 = F(v12) * (-F(v21)); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 245: v_mul_f32_e32 v21, v7, v9
	if (ex) { float r0 = esc_fmul(F(v7), F(v9)); v21 = U(r0); }
	// 246: v_mac_f32_e64 v25, v6, -v11
	if (ex) { precise float r0 = F(v6) * (-F(v11)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 247: v_mac_f32_e64 v33, v14, -v11
	if (ex) { precise float r0 = F(v14) * (-F(v11)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 248: v_mac_f32_e32 v23, v12, v11
	if (ex) { precise float r0 = F(v12) * F(v11); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 249: v_add_f32_e32 v52, 1.0, v22
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v22)); v52 = U(r0); }
	// 250: v_mac_f32_e64 v34, v9, -v0
	if (ex) { precise float r0 = F(v9) * (-F(v0)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 251: v_add_f32_e32 v54, 1.0, v25
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v25)); v54 = U(r0); }
	// 252: v_mac_f32_e32 v21, v6, v0
	if (ex) { precise float r0 = F(v6) * F(v0); precise float r1 = r0 + F(v21); v21 = U(r1); }
	ex = m22; // 254: s_mov_b64 exec, s[22:23]
	// 257: v_add_nc_u32_sdwa v12, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v12 = (((s10 >> 0u) & 0xffffu) + v8); }
	s4 = (s10 >> (0x00000010u & 31u)); // 258: s_lshr_b32 s4, s10, 16
	// 261: s_load_dword vcc_lo, s[0:1], null
	s106 = ubo(0);
	// 263: buffer_load_dword v6, v12, s[16:19], 0 idxen offset:96
	if (ex) v6 = ubo(58);
	s8 = uint(int(s106) * int(s4)); // 265: s_mul_i32 s8, vcc_lo, s4
	// 267: v_and_b32_e32 v0, 2, v6
	if (ex) { v0 = (0x00000002u & v6); }
	// 268: v_and_b32_e32 v6, 6, v6
	if (ex) { v6 = (0x00000006u & v6); }
	m106 = ex && (0x00000000u != v0); // 269: v_cmp_ne_u32_e32 vcc, 0, v0
	m4 = ex && (0x00000004u == v6); // 270: v_cmp_eq_u32_sdwa s[4:5], 4, v6 src0_sel:DWORD src1_sel:DWORD
	// 271: v_cndmask_b32_sdwa v0, 1.0, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v0 = (m106 ? 0x00000000u : 0x3f800000u); }
	m6 = ex; ex = ex && m20; // 272: s_and_saveexec_b64 s[6:7], s[20:21]
	// 274: v_mov_b32_e32 v5, v0
	if (ex) { v5 = v0; }
	// 275: v_mov_b32_e32 v6, v0
	if (ex) { v6 = v0; }
	m106 = ex; ex = ex && m4; // 276: s_and_saveexec_b64 vcc, s[4:5]
	// 278: v_add_nc_u32_e32 v0, s8, v42
	if (ex) { v0 = (s8 + v42); }
	// 279: v_add_nc_u32_e32 v5, s8, v43
	if (ex) { v5 = (s8 + v43); }
	// 280: v_add_nc_u32_e32 v4, s8, v4
	if (ex) { v4 = (s8 + v4); }
	// 281: buffer_load_format_x v0, v0, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v0, 0u); v0 = t[0]; }
	// 282: buffer_load_format_x v5, v5, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v5, 0u); v5 = t[0]; }
	// 283: buffer_load_format_x v6, v4, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v4, 0u); v6 = t[0]; }
	ex = m106; // 284: s_mov_b64 exec, vcc
	// 286: v_sub_f32_e32 v4, v5, v0
	if (ex) { float r0 = esc_fsub(F(v5), F(v0)); v4 = U(r0); }
	// 288: v_sub_f32_e32 v5, v6, v0
	if (ex) { float r0 = esc_fsub(F(v6), F(v0)); v5 = U(r0); }
	// 289: v_mac_f32_e32 v0, v4, v44
	if (ex) { precise float r0 = F(v4) * F(v44); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 290: v_mac_f32_e32 v0, v5, v45
	if (ex) { precise float r0 = F(v5) * F(v45); precise float r1 = r0 + F(v0); v0 = U(r1); }
	ex = m6 && !ex; // 291: s_andn2_b64 exec, s[6:7], exec
	ex = m4 && ex; // 293: s_and_b64 exec, s[4:5], exec
	// 295: v_add_nc_u32_e32 v0, s8, v5
	if (ex) { v0 = (s8 + v5); }
	// 296: buffer_load_format_x v0, v0, s[0:3], 0 idxen
	if (ex) { g_ms = 6; uvec4 t = bfmt(84, v0, 0u); v0 = t[0]; }
	ex = m6; // 297: s_mov_b64 exec, s[6:7]
	// 298: s_load_dwordx16 s[0:15], s[26:27], 0xc0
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
	// 299: buffer_load_dwordx4 v[4:7], v12, s[16:19], 0 idxen offset:32
	if (ex) v4 = ubo(42);
	if (ex) v5 = ubo(43);
	if (ex) v6 = ubo(44);
	if (ex) v7 = ubo(45);
	// 300: buffer_load_dwordx4 v[8:11], v12, s[16:19], 0 idxen offset:16
	if (ex) v8 = ubo(38);
	if (ex) v9 = ubo(39);
	if (ex) v10 = ubo(40);
	if (ex) v11 = ubo(41);
	// 301: buffer_load_dwordx4 v[12:15], v12, s[16:19], 0 idxen
	if (ex) v12 = ubo(34);
	if (ex) v13 = ubo(35);
	if (ex) v14 = ubo(36);
	if (ex) v15 = ubo(37);
	// 302: s_load_dwordx8 s[16:23], s[26:27], 0x140
	s16 = ubo(17);
	s17 = ubo(18);
	s18 = ubo(19);
	s19 = ubo(20);
	s20 = ubo(21);
	s21 = ubo(22);
	s22 = ubo(23);
	s23 = ubo(24);
	// 303: s_load_dwordx4 s[28:31], s[26:27], 0x170
	s28 = ubo(25);
	s29 = ubo(26);
	s30 = ubo(27);
	s31 = ubo(28);
	// 304: s_load_dwordx2 s[24:25], s[26:27], 0x1c0
	s24 = ubo(29);
	s25 = ubo(30);
	// 305: s_load_dwordx2 s[32:33], s[26:27], 0x2d0
	s32 = ubo(31);
	s33 = ubo(32);
	// 306: s_load_dword vcc_lo, s[26:27], 0x2d8
	s106 = ubo(33);
	// 307: v_cvt_pknorm_u16_f32 v3, v3, 0
	if (ex) { v3 = pknorm_u16(F(v3), F(0x00000000u)); }
	// 308: v_cvt_pknorm_u16_f32 v1, v1, v2
	if (ex) { v1 = pknorm_u16(F(v1), F(v2)); }
	// 309: v_cvt_i32_f32_e32 v2, v27
	if (ex) { v2 = cvt_i32(F(v27)); }
	// 311: v_mad_f32 v28, v6, v18, v7
	if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v7); v28 = U(r1); }
	// 313: v_mad_f32 v29, v10, v18, v11
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v11); v29 = U(r1); }
	// 315: v_mul_f32_e32 v27, v21, v14
	if (ex) { float r0 = esc_fmul(F(v21), F(v14)); v27 = U(r0); }
	// 316: v_mul_f32_e32 v11, v52, v14
	if (ex) { float r0 = esc_fmul(F(v52), F(v14)); v11 = U(r0); }
	// 317: v_mad_f32 v14, v14, v18, v15
	if (ex) { precise float r0 = F(v14) * F(v18); precise float r1 = r0 + F(v15); v14 = U(r1); }
	// 318: v_mac_f32_e32 v28, v17, v5
	if (ex) { precise float r0 = F(v17) * F(v5); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 319: v_mac_f32_e32 v29, v17, v9
	if (ex) { precise float r0 = F(v17) * F(v9); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 320: v_mad_f32 v30, v34, v13, v27
	if (ex) { precise float r0 = F(v34) * F(v13); precise float r1 = r0 + F(v27); v30 = U(r1); }
	// 321: v_mul_f32_e32 v15, v21, v10
	if (ex) { float r0 = esc_fmul(F(v21), F(v10)); v15 = U(r0); }
	// 322: v_mul_f32_e32 v18, v52, v10
	if (ex) { float r0 = esc_fmul(F(v52), F(v10)); v18 = U(r0); }
	// 323: v_mac_f32_e32 v28, v16, v4
	if (ex) { precise float r0 = F(v16) * F(v4); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 324: v_mac_f32_e32 v11, v13, v23
	if (ex) { precise float r0 = F(v13) * F(v23); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 325: v_mac_f32_e32 v29, v16, v8
	if (ex) { precise float r0 = F(v16) * F(v8); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 326: v_mac_f32_e32 v14, v17, v13
	if (ex) { precise float r0 = F(v17) * F(v13); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 327: v_mul_f32_e32 v10, v21, v6
	if (ex) { float r0 = esc_fmul(F(v21), F(v6)); v10 = U(r0); }
	// 328: v_add_f32_e32 v7, v28, v41
	if (ex) { float r0 = esc_fadd(F(v28), F(v41)); v7 = U(r0); }
	// 329: v_mad_f32 v28, v34, v9, v15
	if (ex) { precise float r0 = F(v34) * F(v9); precise float r1 = r0 + F(v15); v28 = U(r1); }
	// 330: v_mad_f32 v31, v23, v9, v18
	if (ex) { precise float r0 = F(v23) * F(v9); precise float r1 = r0 + F(v18); v31 = U(r1); }
	// 331: v_mul_f32_e32 v9, v52, v6
	if (ex) { float r0 = esc_fmul(F(v52), F(v6)); v9 = U(r0); }
	// 332: v_mac_f32_e32 v30, v54, v12
	if (ex) { precise float r0 = F(v54) * F(v12); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 333: v_mac_f32_e32 v11, v33, v12
	if (ex) { precise float r0 = F(v33) * F(v12); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 335: v_mad_f32 v17, s2, v7, s3
	if (ex) { precise float r0 = F(s2) * F(v7); precise float r1 = r0 + F(s3); v17 = U(r1); }
	// 336: v_add_f32_e32 v6, v29, v40
	if (ex) { float r0 = esc_fadd(F(v29), F(v40)); v6 = U(r0); }
	// 337: v_mad_f32 v27, v12, v16, v14
	if (ex) { precise float r0 = F(v12) * F(v16); precise float r1 = r0 + F(v14); v27 = U(r1); }
	// 338: v_mad_f32 v18, s14, v7, s15
	if (ex) { precise float r0 = F(s14) * F(v7); precise float r1 = r0 + F(s15); v18 = U(r1); }
	// 339: v_mad_f32 v24, s6, v7, s7
	if (ex) { precise float r0 = F(s6) * F(v7); precise float r1 = r0 + F(s7); v24 = U(r1); }
	// 340: v_mul_f32_e32 v16, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v16 = U(r0); }
	// 341: v_mul_f32_e32 v12, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v12 = U(r0); }
	// 342: v_mac_f32_e32 v28, v54, v8
	if (ex) { precise float r0 = F(v54) * F(v8); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 343: v_mac_f32_e32 v10, v5, v34
	if (ex) { precise float r0 = F(v5) * F(v34); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 344: v_mac_f32_e32 v31, v33, v8
	if (ex) { precise float r0 = F(v33) * F(v8); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 345: v_mac_f32_e32 v9, v5, v23
	if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 346: v_add_f32_e32 v5, v27, v39
	if (ex) { float r0 = esc_fadd(F(v27), F(v39)); v5 = U(r0); }
	// 347: v_mad_f32 v8, s10, v7, s11
	if (ex) { precise float r0 = F(s10) * F(v7); precise float r1 = r0 + F(s11); v8 = U(r1); }
	// 348: v_mac_f32_e32 v17, s1, v6
	if (ex) { precise float r0 = F(s1) * F(v6); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 349: v_mac_f32_e32 v18, s13, v6
	if (ex) { precise float r0 = F(s13) * F(v6); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 350: v_mac_f32_e32 v24, s5, v6
	if (ex) { precise float r0 = F(s5) * F(v6); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 351: v_mac_f32_e32 v16, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 352: v_mac_f32_e32 v10, v54, v4
	if (ex) { precise float r0 = F(v54) * F(v4); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 353: v_mad_f32 v4, v4, v33, v9
	if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v9); v4 = U(r1); }
	// 354: v_mac_f32_e32 v12, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 355: v_mad_f32 v9, s0, v5, v17
	if (ex) { precise float r0 = F(s0) * F(v5); precise float r1 = r0 + F(v17); v9 = U(r1); }
	// 356: v_mad_f32 v13, s12, v5, v18
	if (ex) { precise float r0 = F(s12) * F(v5); precise float r1 = r0 + F(v18); v13 = U(r1); }
	// 357: v_mad_f32 v21, s4, v5, v24
	if (ex) { precise float r0 = F(s4) * F(v5); precise float r1 = r0 + F(v24); v21 = U(r1); }
	// 358: v_mac_f32_e32 v8, s9, v6
	if (ex) { precise float r0 = F(s9) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 359: v_mad_f32 v24, v10, v10, v16
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v16); v24 = U(r1); }
	// 360: v_mad_f32 v14, v7, s30, s31
	if (ex) { precise float r0 = F(v7) * F(s30); precise float r1 = r0 + F(s31); v14 = U(r1); }
	// 361: v_mad_f32 v15, v7, s18, s19
	if (ex) { precise float r0 = F(v7) * F(s18); precise float r1 = r0 + F(s19); v15 = U(r1); }
	// 362: v_mad_f32 v16, v7, s22, s23
	if (ex) { precise float r0 = F(v7) * F(s22); precise float r1 = r0 + F(s23); v16 = U(r1); }
	// 363: v_mac_f32_e32 v12, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 364: v_mac_f32_e32 v9, s24, v13
	if (ex) { precise float r0 = F(s24) * F(v13); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 365: v_mac_f32_e32 v21, s25, v13
	if (ex) { precise float r0 = F(s25) * F(v13); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 366: v_mac_f32_e32 v8, s8, v5
	if (ex) { precise float r0 = F(s8) * F(v5); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 367: v_rsq_f32_e32 v22, v24
	if (ex) { v22 = U(inversesqrt(flush(F(v24)))); }
	// 368: v_rsq_f32_e32 v17, v12
	if (ex) { v17 = U(inversesqrt(flush(F(v12)))); }
	// 369: v_mad_f32 v18, v6, s29, v14
	if (ex) { precise float r0 = F(v6) * F(s29); precise float r1 = r0 + F(v14); v18 = U(r1); }
	// 370: v_mad_f32 v14, v6, s17, v15
	if (ex) { precise float r0 = F(v6) * F(s17); precise float r1 = r0 + F(v15); v14 = U(r1); }
	// 371: v_mad_f32 v15, v6, s21, v16
	if (ex) { precise float r0 = F(v6) * F(s21); precise float r1 = r0 + F(v16); v15 = U(r1); }
	pos = vec4(F(v9), F(v21), F(v8), F(v13)); // 372: exp pos0 v9, v21, v8, v13 done
	// 373: v_mul_f32_e32 v12, v22, v10
	if (ex) { float r0 = esc_fmul(F(v22), F(v10)); v12 = U(r0); }
	// 374: v_mul_f32_e32 v10, v22, v30
	if (ex) { float r0 = esc_fmul(F(v22), F(v30)); v10 = U(r0); }
	// 375: v_mul_f32_e32 v16, v22, v28
	if (ex) { float r0 = esc_fmul(F(v22), F(v28)); v16 = U(r0); }
	// 376: v_mul_f32_e32 v22, v17, v31
	if (ex) { float r0 = esc_fmul(F(v17), F(v31)); v22 = U(r0); }
	// 377: v_mul_f32_e32 v4, v17, v4
	if (ex) { float r0 = esc_fmul(F(v17), F(v4)); v4 = U(r0); }
	// 378: v_mul_f32_e32 v11, v17, v11
	if (ex) { float r0 = esc_fmul(F(v17), F(v11)); v11 = U(r0); }
	// 379: v_subrev_f32_e32 v23, vcc_lo, v7
	if (ex) { float r0 = esc_fsub(F(v7), F(s106)); v23 = U(r0); }
	// 380: v_subrev_f32_e32 v7, s32, v5
	if (ex) { float r0 = esc_fsub(F(v5), F(s32)); v7 = U(r0); }
	// 381: v_subrev_f32_e32 v17, s33, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s33)); v17 = U(r0); }
	// 382: v_mac_f32_e32 v18, s28, v5
	if (ex) { precise float r0 = F(s28) * F(v5); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 383: v_mac_f32_e32 v14, s16, v5
	if (ex) { precise float r0 = F(s16) * F(v5); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 384: v_mac_f32_e32 v15, s20, v5
	if (ex) { precise float r0 = F(s20) * F(v5); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 385: v_cvt_pkrtz_f16_f32_e32 v0, v12, v0
	if (ex) { v0 = pkrtz(F(v12), F(v0)); }
	// 386: v_cvt_pkrtz_f16_f32_e32 v5, v10, v16
	if (ex) { v5 = pkrtz(F(v10), F(v16)); }
	// 387: v_cvt_pkrtz_f16_f32_e32 v4, v22, v4
	if (ex) { v4 = pkrtz(F(v22), F(v4)); }
	// 388: v_cvt_pkrtz_f16_f32_e32 v6, v23, v11
	if (ex) { v6 = pkrtz(F(v23), F(v11)); }
	// 389: v_cvt_pkrtz_f16_f32_e32 v7, v7, v17
	if (ex) { v7 = pkrtz(F(v7), F(v17)); }
	// 390: v_mac_f32_e32 v14, s24, v18
	if (ex) { precise float r0 = F(s24) * F(v18); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 391: v_mac_f32_e32 v15, s25, v18
	if (ex) { precise float r0 = F(s25) * F(v18); precise float r1 = r0 + F(v15); v15 = U(r1); }
	par[0] = uvec4(v19, v20, v14, v15); // 392: exp param0 v19, v20, v14, v15
	par[1] = uvec4(v18, 0u, 0u, 0u); // 393: exp param1 v18, off, off, off
	par[2] = uvec4(v2, v7, v6, v4); // 394: exp param2 v2, v7, v6, v4
	par[3] = uvec4(v5, v0, v1, v3); // 395: exp param3 v5, v0, v1, v3
}
