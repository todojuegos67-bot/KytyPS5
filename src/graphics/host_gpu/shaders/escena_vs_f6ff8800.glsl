// GENERADO por tools/rn/escena/gen.py desde f6ff8800b0cdfc76 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(80);
	m36 = ex && (int(0x00000000u) > int(v5)); // 14: v_cmp_gt_i32_sdwa s[36:37], 0, v5 src0_sel:DWORD src1_sel:DWORD
	// 15: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v4 = (((s10 >> 0u) & 0xffffu) + v8); }
	// 16: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 17: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 18: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 20: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 21: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	m12 = ex; ex = ex && m36; // 22: s_and_saveexec_b64 s[12:13], s[36:37]
	// 24: v_and_b32_e32 v5, 0x7fffffff, v5
	if (ex) { v5 = (0x7fffffffu & v5); }
	s106 = 0x374cce67u; // 28: s_mov_b32 vcc_lo, 0x374cce67
	// 30: buffer_load_dwordx3 v[0:2], v5, s[0:3], 0 idxen
	if (ex) { g_ms = 0; uint ix = v5; v0 = bdw(56, ix, 0u); v1 = bdw(56, ix, 4u); v2 = bdw(56, ix, 8u); }
	// 32: v_add_nc_u32_e32 v7, 2, v0
	if (ex) { v7 = (0x00000002u + v0); }
	// 33: v_add_nc_u32_e32 v6, 1, v0
	if (ex) { v6 = (0x00000001u + v0); }
	// 34: v_cvt_f32_u32_sdwa v3, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v3 = U(float(((v1 >> 0u) & 0xffffu))); }
	// 35: buffer_load_format_x v39, v7, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(60, v7, 0u); v39 = t[0]; }
	// 36: buffer_load_format_x v41, v6, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(60, v6, 0u); v41 = t[0]; }
	// 37: buffer_load_format_x v40, v0, s[4:7], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(60, v0, 0u); v40 = t[0]; }
	// 38: v_cvt_f32_u32_sdwa v0, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v0 = U(float(((v2 >> 16u) & 0xffffu))); }
	// 39: v_cvt_f32_u32_sdwa v6, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v6 = U(float(((v2 >> 0u) & 0xffffu))); }
	// 40: v_cvt_f32_ubyte3_e32 v2, v1
	if (ex) { v2 = U(float((v1 >> 24u) & 0xffu)); }
	// 41: v_cvt_f32_ubyte2_e32 v1, v1
	if (ex) { v1 = U(float((v1 >> 16u) & 0xffu)); }
	// 42: v_madak_f32 v45, vcc_lo, v3, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v3); precise float r1 = r0 + F(0xbecccccdu); v45 = U(r1); }
	// 43: v_madak_f32 v46, vcc_lo, v0, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v0); precise float r1 = r0 + F(0xbecccccdu); v46 = U(r1); }
	// 44: v_madak_f32 v47, vcc_lo, v6, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + F(0xbecccccdu); v47 = U(r1); }
	// 45: v_mul_f32_e32 v42, 0x3c000000, v2
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v2)); v42 = U(r0); }
	// 46: v_mul_f32_e32 v43, 0x3c000000, v1
	if (ex) { float r0 = esc_fmul(F(0x3c000000u), F(v1)); v43 = U(r0); }
	ex = m12; // 48: s_mov_b64 exec, s[12:13]
	// 55: buffer_load_dwordx4 v[6:9], v4, s[16:19], 0 idxen
	if (ex) v6 = ubo(31);
	if (ex) v7 = ubo(32);
	if (ex) v8 = ubo(33);
	if (ex) v9 = ubo(34);
	// 56: buffer_load_dwordx4 v[10:13], v4, s[16:19], 0 idxen offset:16
	if (ex) v10 = ubo(35);
	if (ex) v11 = ubo(36);
	if (ex) v12 = ubo(37);
	if (ex) v13 = ubo(38);
	// 57: buffer_load_dwordx4 v[0:3], v4, s[16:19], 0 idxen offset:32
	if (ex) v0 = ubo(39);
	if (ex) v1 = ubo(40);
	if (ex) v2 = ubo(41);
	if (ex) v3 = ubo(42);
	// 58: buffer_load_dword v44, v4, s[16:19], 0 idxen offset:96
	if (ex) v44 = ubo(55);
	m20 = ex; ex = ex && m36; // 59: s_and_saveexec_b64 s[20:21], s[36:37]
	// 62: buffer_load_format_xyz v[30:32], v40, s[12:15], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(64, v40, 0u); v30 = t[0]; v31 = t[1]; v32 = t[2]; }
	// 63: buffer_load_format_xyz v[27:29], v41, s[12:15], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(64, v41, 0u); v27 = t[0]; v28 = t[1]; v29 = t[2]; }
	// 64: buffer_load_format_xyzw v[14:17], v39, s[12:15], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(64, v39, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 65: buffer_load_format_xyz v[24:26], v41, s[0:3], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(68, v41, 0u); v24 = t[0]; v25 = t[1]; v26 = t[2]; }
	// 66: buffer_load_format_xyz v[18:20], v40, s[0:3], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(68, v40, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 67: buffer_load_format_xyz v[21:23], v39, s[0:3], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(68, v39, 0u); v21 = t[0]; v22 = t[1]; v23 = t[2]; }
	// 68: buffer_load_format_xy v[37:38], v41, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(72, v41, 0u); v37 = t[0]; v38 = t[1]; }
	// 69: buffer_load_format_xy v[33:34], v40, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(72, v40, 0u); v33 = t[0]; v34 = t[1]; }
	// 70: buffer_load_format_xy v[35:36], v39, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(72, v39, 0u); v35 = t[0]; v36 = t[1]; }
	// 72: v_mad_f32 v30, 2.0, v30, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v30); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 73: v_mad_f32 v49, 2.0, v31, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v31); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 75: v_mad_f32 v27, 2.0, v27, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v27); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 76: v_mad_f32 v51, 2.0, v32, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v32); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 77: v_mad_f32 v52, 2.0, v28, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v28); precise float r1 = r0 + F(0xbf800000u); v52 = U(r1); }
	// 78: v_mul_f32_e32 v50, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v50 = U(r0); }
	// 80: v_mad_f32 v48, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 81: v_mul_f32_e32 v53, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v53 = U(r0); }
	// 82: v_mad_f32 v28, 2.0, v29, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v29); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 83: v_mad_f32 v31, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 84: v_mac_f32_e32 v50, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 85: v_mul_f32_e32 v29, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v29 = U(r0); }
	// 86: v_mac_f32_e32 v53, v52, v52
	if (ex) { precise float r0 = F(v52) * F(v52); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 87: v_mad_f32 v32, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 89: v_sub_f32_e32 v14, v24, v18
	if (ex) { float r0 = esc_fsub(F(v24), F(v18)); v14 = U(r0); }
	// 90: v_mad_f32 v24, v51, v51, v50
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v50); v24 = U(r1); }
	// 91: v_mac_f32_e32 v29, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 92: v_sub_f32_e32 v15, v25, v19
	if (ex) { float r0 = esc_fsub(F(v25), F(v19)); v15 = U(r0); }
	// 93: v_mad_f32 v25, v28, v28, v53
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v53); v25 = U(r1); }
	// 94: v_sub_f32_e32 v16, v26, v20
	if (ex) { float r0 = esc_fsub(F(v26), F(v20)); v16 = U(r0); }
	// 95: v_sub_f32_e32 v53, 2.0, v24
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v24)); v53 = U(r0); }
	// 96: v_mad_f32 v26, v32, v32, v29
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v29); v26 = U(r1); }
	// 97: v_sub_f32_e32 v50, 1.0, v24
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v24)); v50 = U(r0); }
	// 98: v_sub_f32_e32 v24, 2.0, v25
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v25)); v24 = U(r0); }
	// 99: v_sub_f32_e32 v29, 1.0, v25
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v25)); v29 = U(r0); }
	// 100: v_sqrt_f32_e32 v55, v53
	if (ex) { v55 = U(sqrt(flush(F(v53)))); }
	// 101: v_sub_f32_e32 v25, 2.0, v26
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v26)); v25 = U(r0); }
	// 102: v_sub_f32_e32 v26, 1.0, v26
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v26)); v26 = U(r0); }
	// 103: v_sqrt_f32_e32 v54, v24
	if (ex) { v54 = U(sqrt(flush(F(v24)))); }
	// 105: v_sub_f32_e32 v24, v37, v33
	if (ex) { float r0 = esc_fsub(F(v37), F(v33)); v24 = U(r0); }
	// 106: v_mul_f32_e32 v53, v55, v30
	if (ex) { float r0 = esc_fmul(F(v55), F(v30)); v53 = U(r0); }
	// 107: v_mul_f32_e32 v37, v55, v49
	if (ex) { float r0 = esc_fmul(F(v55), F(v49)); v37 = U(r0); }
	// 108: v_mul_f32_e32 v51, v55, v51
	if (ex) { float r0 = esc_fmul(F(v55), F(v51)); v51 = U(r0); }
	// 109: v_mul_f32_e32 v27, v54, v27
	if (ex) { float r0 = esc_fmul(F(v54), F(v27)); v27 = U(r0); }
	// 110: v_mul_f32_e32 v56, v54, v52
	if (ex) { float r0 = esc_fmul(F(v54), F(v52)); v56 = U(r0); }
	// 111: v_mul_f32_e32 v61, -2.0, v53
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v53)); v61 = U(r0); }
	// 112: v_mul_f32_e32 v52, -2.0, v37
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v37)); v52 = U(r0); }
	// 113: v_mul_f32_e32 v60, 2.0, v37
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v37)); v60 = U(r0); }
	// 114: v_mul_f32_e32 v59, 2.0, v51
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v51)); v59 = U(r0); }
	// 115: v_sqrt_f32_e32 v62, v25
	if (ex) { v62 = U(sqrt(flush(F(v25)))); }
	// 116: v_mul_f32_e32 v63, v53, v61
	if (ex) { float r0 = esc_fmul(F(v53), F(v61)); v63 = U(r0); }
	// 117: v_mul_f32_e32 v58, v37, v52
	if (ex) { float r0 = esc_fmul(F(v37), F(v52)); v58 = U(r0); }
	// 118: v_mul_f32_e32 v49, -2.0, v27
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v27)); v49 = U(r0); }
	// 119: v_mul_f32_e32 v30, -2.0, v56
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v56)); v30 = U(r0); }
	// 120: v_mul_f32_e32 v25, v62, v48
	if (ex) { float r0 = esc_fmul(F(v62), F(v48)); v25 = U(r0); }
	// 121: v_mac_f32_e64 v63, v60, -v37
	if (ex) { precise float r0 = F(v60) * (-F(v37)); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 122: v_mac_f32_e64 v58, v59, -v51
	if (ex) { precise float r0 = F(v59) * (-F(v51)); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 123: v_mul_f32_e32 v57, v62, v31
	if (ex) { float r0 = esc_fmul(F(v62), F(v31)); v57 = U(r0); }
	// 124: v_mul_f32_e32 v55, v54, v28
	if (ex) { float r0 = esc_fmul(F(v54), F(v28)); v55 = U(r0); }
	// 125: v_mul_f32_e32 v69, v50, v60
	if (ex) { float r0 = esc_fmul(F(v50), F(v60)); v69 = U(r0); }
	// 126: v_add_f32_e32 v71, 1.0, v63
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v63)); v71 = U(r0); }
	// 127: v_add_f32_e32 v37, 1.0, v58
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v58)); v37 = U(r0); }
	// 128: v_mul_f32_e32 v68, v50, v61
	if (ex) { float r0 = esc_fmul(F(v50), F(v61)); v68 = U(r0); }
	// 129: v_mul_f32_e32 v70, v50, v59
	if (ex) { float r0 = esc_fmul(F(v50), F(v59)); v70 = U(r0); }
	// 130: v_mul_f32_e32 v50, v50, v52
	if (ex) { float r0 = esc_fmul(F(v50), F(v52)); v50 = U(r0); }
	// 131: v_mad_f32 v67, v27, v49, -v71
	if (ex) { precise float r0 = F(v27) * F(v49); precise float r1 = r0 + (-F(v71)); v67 = U(r1); }
	// 132: v_mul_f32_e32 v58, 2.0, v56
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v56)); v58 = U(r0); }
	// 133: v_mul_f32_e32 v31, -2.0, v25
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v25)); v31 = U(r0); }
	// 134: v_mad_f32 v66, v56, v30, -v37
	if (ex) { precise float r0 = F(v56) * F(v30); precise float r1 = r0 + (-F(v37)); v66 = U(r1); }
	// 135: v_mul_f32_e32 v54, 2.0, v55
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v55)); v54 = U(r0); }
	// 136: v_mul_f32_e32 v28, -2.0, v57
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v57)); v28 = U(r0); }
	// 137: v_mul_f32_e32 v32, v62, v32
	if (ex) { float r0 = esc_fmul(F(v62), F(v32)); v32 = U(r0); }
	// 138: v_mac_f32_e64 v69, v61, -v51
	if (ex) { precise float r0 = F(v61) * (-F(v51)); precise float r1 = r0 + F(v69); v69 = U(r1); }
	// 139: v_mac_f32_e32 v68, v60, v51
	if (ex) { precise float r0 = F(v60) * F(v51); precise float r1 = r0 + F(v68); v68 = U(r1); }
	// 140: v_mac_f32_e64 v70, v52, -v53
	if (ex) { precise float r0 = F(v52) * (-F(v53)); precise float r1 = r0 + F(v70); v70 = U(r1); }
	// 141: v_mac_f32_e32 v50, v59, v53
	if (ex) { precise float r0 = F(v59) * F(v53); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 142: v_mad_f32 v51, v25, v31, -v71
	if (ex) { precise float r0 = F(v25) * F(v31); precise float r1 = r0 + (-F(v71)); v51 = U(r1); }
	// 143: v_mul_f32_e32 v59, 2.0, v57
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v57)); v59 = U(r0); }
	// 144: v_mad_f32 v61, v57, v28, -v37
	if (ex) { precise float r0 = F(v57) * F(v28); precise float r1 = r0 + (-F(v37)); v61 = U(r1); }
	// 145: v_mad_f32 v63, v29, v58, -v69
	if (ex) { precise float r0 = F(v29) * F(v58); precise float r1 = r0 + (-F(v69)); v63 = U(r1); }
	// 146: v_mad_f32 v65, v29, v49, -v68
	if (ex) { precise float r0 = F(v29) * F(v49); precise float r1 = r0 + (-F(v68)); v65 = U(r1); }
	// 147: v_mad_f32 v64, v29, v54, -v70
	if (ex) { precise float r0 = F(v29) * F(v54); precise float r1 = r0 + (-F(v70)); v64 = U(r1); }
	// 148: v_mad_f32 v52, v29, v30, -v50
	if (ex) { precise float r0 = F(v29) * F(v30); precise float r1 = r0 + (-F(v50)); v52 = U(r1); }
	// 149: v_mac_f32_e64 v67, v58, -v56
	if (ex) { precise float r0 = F(v58) * (-F(v56)); precise float r1 = r0 + F(v67); v67 = U(r1); }
	// 150: v_mul_f32_e32 v56, 2.0, v32
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v32)); v56 = U(r0); }
	// 151: v_mac_f32_e64 v66, v54, -v55
	if (ex) { precise float r0 = F(v54) * (-F(v55)); precise float r1 = r0 + F(v66); v66 = U(r1); }
	// 152: v_mad_f32 v53, v26, v59, -v69
	if (ex) { precise float r0 = F(v26) * F(v59); precise float r1 = r0 + (-F(v69)); v53 = U(r1); }
	// 153: v_mad_f32 v48, v26, v31, -v68
	if (ex) { precise float r0 = F(v26) * F(v31); precise float r1 = r0 + (-F(v68)); v48 = U(r1); }
	// 154: v_add_f32_e32 v29, 1.0, v67
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v67)); v29 = U(r0); }
	// 155: v_mac_f32_e64 v51, v59, -v57
	if (ex) { precise float r0 = F(v59) * (-F(v57)); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 156: v_add_f32_e32 v60, 1.0, v66
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v66)); v60 = U(r0); }
	// 157: v_mac_f32_e64 v61, v56, -v32
	if (ex) { precise float r0 = F(v56) * (-F(v32)); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 158: v_mac_f32_e64 v63, v49, -v55
	if (ex) { precise float r0 = F(v49) * (-F(v55)); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 159: v_mad_f32 v49, v26, v56, -v70
	if (ex) { precise float r0 = F(v26) * F(v56); precise float r1 = r0 + (-F(v70)); v49 = U(r1); }
	// 160: v_mac_f32_e32 v65, v58, v55
	if (ex) { precise float r0 = F(v58) * F(v55); precise float r1 = r0 + F(v65); v65 = U(r1); }
	// 161: v_mac_f32_e64 v64, v30, -v27
	if (ex) { precise float r0 = F(v30) * (-F(v27)); precise float r1 = r0 + F(v64); v64 = U(r1); }
	// 162: v_mac_f32_e32 v52, v54, v27
	if (ex) { precise float r0 = F(v54) * F(v27); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 163: v_mad_f32 v27, v26, v28, -v50
	if (ex) { precise float r0 = F(v26) * F(v28); precise float r1 = r0 + (-F(v50)); v27 = U(r1); }
	// 164: v_sub_f32_e32 v26, v38, v34
	if (ex) { float r0 = esc_fsub(F(v38), F(v34)); v26 = U(r0); }
	// 165: v_mad_f32 v38, v42, v60, v37
	if (ex) { precise float r0 = F(v42) * F(v60); precise float r1 = r0 + F(v37); v38 = U(r1); }
	// 166: v_add_f32_e32 v37, 1.0, v61
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v61)); v37 = U(r0); }
	// 167: v_mad_f32 v14, v14, v42, v18
	if (ex) { precise float r0 = F(v14) * F(v42); precise float r1 = r0 + F(v18); v14 = U(r1); }
	// 168: v_sub_f32_e32 v18, v21, v18
	if (ex) { float r0 = esc_fsub(F(v21), F(v18)); v18 = U(r0); }
	// 169: v_mad_f32 v21, v15, v42, v19
	if (ex) { precise float r0 = F(v15) * F(v42); precise float r1 = r0 + F(v19); v21 = U(r1); }
	// 170: v_sub_f32_e32 v19, v22, v19
	if (ex) { float r0 = esc_fsub(F(v22), F(v19)); v19 = U(r0); }
	// 171: v_mad_f32 v22, v16, v42, v20
	if (ex) { precise float r0 = F(v16) * F(v42); precise float r1 = r0 + F(v20); v22 = U(r1); }
	// 172: v_sub_f32_e32 v20, v23, v20
	if (ex) { float r0 = esc_fsub(F(v23), F(v20)); v20 = U(r0); }
	// 173: v_mad_f32 v26, v42, v26, v34
	if (ex) { precise float r0 = F(v42) * F(v26); precise float r1 = r0 + F(v34); v26 = U(r1); }
	// 175: v_sub_f32_e32 v34, v36, v34
	if (ex) { float r0 = esc_fsub(F(v36), F(v34)); v34 = U(r0); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 176: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 177: v_mac_f32_e32 v71, v29, v42
	if (ex) { precise float r0 = F(v29) * F(v42); precise float r1 = r0 + F(v71); v71 = U(r1); }
	// 178: v_add_f32_e32 v29, 1.0, v51
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v51)); v29 = U(r0); }
	// 179: v_mad_f32 v51, v42, v24, v33
	if (ex) { precise float r0 = F(v42) * F(v24); precise float r1 = r0 + F(v33); v51 = U(r1); }
	// 180: v_sub_f32_e32 v33, v35, v33
	if (ex) { float r0 = esc_fsub(F(v35), F(v33)); v33 = U(r0); }
	// 181: v_mac_f32_e32 v69, v63, v42
	if (ex) { precise float r0 = F(v63) * F(v42); precise float r1 = r0 + F(v69); v69 = U(r1); }
	// 182: v_mac_f32_e64 v53, v31, -v32
	if (ex) { precise float r0 = F(v31) * (-F(v32)); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 183: v_mac_f32_e32 v68, v65, v42
	if (ex) { precise float r0 = F(v65) * F(v42); precise float r1 = r0 + F(v68); v68 = U(r1); }
	// 184: v_mac_f32_e32 v48, v59, v32
	if (ex) { precise float r0 = F(v59) * F(v32); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 185: v_mac_f32_e32 v70, v64, v42
	if (ex) { precise float r0 = F(v64) * F(v42); precise float r1 = r0 + F(v70); v70 = U(r1); }
	// 186: v_mac_f32_e64 v49, v28, -v25
	if (ex) { precise float r0 = F(v28) * (-F(v25)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 187: v_mac_f32_e32 v50, v52, v42
	if (ex) { precise float r0 = F(v52) * F(v42); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 188: v_mac_f32_e32 v27, v56, v25
	if (ex) { precise float r0 = F(v56) * F(v25); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 189: v_mad_f32 v35, v43, v53, v69
	if (ex) { precise float r0 = F(v43) * F(v53); precise float r1 = r0 + F(v69); v35 = U(r1); }
	// 190: v_mad_f32 v36, v43, v48, v68
	if (ex) { precise float r0 = F(v43) * F(v48); precise float r1 = r0 + F(v68); v36 = U(r1); }
	// 191: v_mad_f32 v18, v18, v43, v14
	if (ex) { precise float r0 = F(v18) * F(v43); precise float r1 = r0 + F(v14); v18 = U(r1); }
	// 192: v_mad_f32 v19, v19, v43, v21
	if (ex) { precise float r0 = F(v19) * F(v43); precise float r1 = r0 + F(v21); v19 = U(r1); }
	// 193: v_mad_f32 v15, v43, v27, v50
	if (ex) { precise float r0 = F(v43) * F(v27); precise float r1 = r0 + F(v50); v15 = U(r1); }
	// 194: v_mad_f32 v20, v20, v43, v22
	if (ex) { precise float r0 = F(v20) * F(v43); precise float r1 = r0 + F(v22); v20 = U(r1); }
	// 195: v_mad_f32 v21, v43, v33, v51
	if (ex) { precise float r0 = F(v43) * F(v33); precise float r1 = r0 + F(v51); v21 = U(r1); }
	// 196: v_mad_f32 v22, v43, v34, v26
	if (ex) { precise float r0 = F(v43) * F(v34); precise float r1 = r0 + F(v26); v22 = U(r1); }
	// 197: v_cndmask_b32_sdwa v14, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 198: v_mac_f32_e32 v71, v29, v43
	if (ex) { precise float r0 = F(v29) * F(v43); precise float r1 = r0 + F(v71); v71 = U(r1); }
	// 199: v_mac_f32_e32 v38, v37, v43
	if (ex) { precise float r0 = F(v37) * F(v43); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 200: v_mad_f32 v37, v43, v49, v70
	if (ex) { precise float r0 = F(v43) * F(v49); precise float r1 = r0 + F(v70); v37 = U(r1); }
	ex = m20 && !ex; // 201: s_andn2_b64 exec, s[20:21], exec
	// 203: buffer_load_format_xyzw v[14:17], v5, s[12:15], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(64, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 204: buffer_load_format_xyz v[18:20], v5, s[0:3], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(68, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 205: buffer_load_format_xy v[21:22], v5, s[4:7], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(72, v5, 0u); v21 = t[0]; v22 = t[1]; }
	// 206: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 207: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 208: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 210: v_mad_f32 v23, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v23 = U(r1); }
	// 211: v_mad_f32 v24, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v24 = U(r1); }
	// 212: v_mad_f32 v16, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 213: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 214: v_mul_f32_e32 v15, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v15 = U(r0); }
	// 215: v_cndmask_b32_sdwa v14, -1.0, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? 0x3f800000u : 0xbf800000u); }
	// 216: v_mac_f32_e32 v15, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 217: v_mac_f32_e32 v15, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 218: v_sub_f32_e32 v17, 2.0, v15
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v15)); v17 = U(r0); }
	// 219: v_sub_f32_e32 v15, 1.0, v15
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v15)); v15 = U(r0); }
	// 220: v_sqrt_f32_e32 v17, v17
	if (ex) { v17 = U(sqrt(flush(F(v17)))); }
	// 221: v_mul_f32_e32 v25, v17, v23
	if (ex) { float r0 = esc_fmul(F(v17), F(v23)); v25 = U(r0); }
	// 222: v_mul_f32_e32 v28, v17, v24
	if (ex) { float r0 = esc_fmul(F(v17), F(v24)); v28 = U(r0); }
	// 223: v_mul_f32_e32 v16, v17, v16
	if (ex) { float r0 = esc_fmul(F(v17), F(v16)); v16 = U(r0); }
	// 224: v_mul_f32_e32 v29, -2.0, v25
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v25)); v29 = U(r0); }
	// 225: v_mul_f32_e32 v23, -2.0, v28
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v28)); v23 = U(r0); }
	// 226: v_mul_f32_e32 v17, 2.0, v28
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v28)); v17 = U(r0); }
	// 227: v_mul_f32_e32 v26, 2.0, v16
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v16)); v26 = U(r0); }
	// 228: v_mul_f32_e32 v31, v25, v29
	if (ex) { float r0 = esc_fmul(F(v25), F(v29)); v31 = U(r0); }
	// 229: v_mul_f32_e32 v32, v28, v23
	if (ex) { float r0 = esc_fmul(F(v28), F(v23)); v32 = U(r0); }
	// 230: v_mul_f32_e32 v35, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v35 = U(r0); }
	// 231: v_mul_f32_e32 v36, v15, v29
	if (ex) { float r0 = esc_fmul(F(v15), F(v29)); v36 = U(r0); }
	// 232: v_mul_f32_e32 v37, v15, v26
	if (ex) { float r0 = esc_fmul(F(v15), F(v26)); v37 = U(r0); }
	// 233: v_mul_f32_e32 v15, v15, v23
	if (ex) { float r0 = esc_fmul(F(v15), F(v23)); v15 = U(r0); }
	// 234: v_mac_f32_e64 v31, v17, -v28
	if (ex) { precise float r0 = F(v17) * (-F(v28)); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 235: v_mac_f32_e64 v32, v26, -v16
	if (ex) { precise float r0 = F(v26) * (-F(v16)); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 236: v_mac_f32_e64 v35, v29, -v16
	if (ex) { precise float r0 = F(v29) * (-F(v16)); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 237: v_mac_f32_e32 v36, v17, v16
	if (ex) { precise float r0 = F(v17) * F(v16); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 238: v_mac_f32_e64 v37, v23, -v25
	if (ex) { precise float r0 = F(v23) * (-F(v25)); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 239: v_add_f32_e32 v71, 1.0, v31
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v31)); v71 = U(r0); }
	// 240: v_add_f32_e32 v38, 1.0, v32
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v32)); v38 = U(r0); }
	// 241: v_mac_f32_e32 v15, v26, v25
	if (ex) { precise float r0 = F(v26) * F(v25); precise float r1 = r0 + F(v15); v15 = U(r1); }
	ex = m20; // 242: s_mov_b64 exec, s[20:21]
	// 243: s_load_dwordx16 s[12:27], s[30:31], 0xc0
	s12 = ubo(0);
	s13 = ubo(1);
	s14 = ubo(2);
	s15 = ubo(3);
	s16 = ubo(4);
	s17 = ubo(5);
	s18 = ubo(6);
	s19 = ubo(7);
	s20 = ubo(8);
	s21 = ubo(9);
	s22 = ubo(10);
	s23 = ubo(11);
	s24 = ubo(12);
	s25 = ubo(13);
	s26 = ubo(14);
	s27 = ubo(15);
	// 245: v_mad_f32 v29, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v29 = U(r1); }
	// 246: v_mul_f32_e32 v3, v71, v8
	if (ex) { float r0 = esc_fmul(F(v71), F(v8)); v3 = U(r0); }
	// 247: v_mul_f32_e32 v26, v15, v8
	if (ex) { float r0 = esc_fmul(F(v15), F(v8)); v26 = U(r0); }
	// 248: v_mad_f32 v30, v12, v20, v13
	if (ex) { precise float r0 = F(v12) * F(v20); precise float r1 = r0 + F(v13); v30 = U(r1); }
	// 249: v_mul_f32_e32 v13, v71, v12
	if (ex) { float r0 = esc_fmul(F(v71), F(v12)); v13 = U(r0); }
	// 250: v_mac_f32_e32 v29, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 251: v_mac_f32_e32 v3, v7, v36
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 252: v_mad_f32 v28, v37, v7, v26
	if (ex) { precise float r0 = F(v37) * F(v7); precise float r1 = r0 + F(v26); v28 = U(r1); }
	// 253: v_mul_f32_e32 v26, v15, v12
	if (ex) { float r0 = esc_fmul(F(v15), F(v12)); v26 = U(r0); }
	// 254: v_mad_f32 v20, v8, v20, v9
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v9); v20 = U(r1); }
	// 255: v_mad_f32 v8, v36, v11, v13
	if (ex) { precise float r0 = F(v36) * F(v11); precise float r1 = r0 + F(v13); v8 = U(r1); }
	// 256: v_mul_f32_e32 v13, v71, v2
	if (ex) { float r0 = esc_fmul(F(v71), F(v2)); v13 = U(r0); }
	// 257: v_mul_f32_e32 v2, v15, v2
	if (ex) { float r0 = esc_fmul(F(v15), F(v2)); v2 = U(r0); }
	// 258: v_mac_f32_e32 v30, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 259: v_mac_f32_e32 v29, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 260: v_mac_f32_e32 v3, v35, v6
	if (ex) { precise float r0 = F(v35) * F(v6); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 261: v_mac_f32_e32 v28, v38, v6
	if (ex) { precise float r0 = F(v38) * F(v6); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 262: v_mac_f32_e32 v26, v11, v37
	if (ex) { precise float r0 = F(v11) * F(v37); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 263: v_mad_f32 v27, v7, v19, v20
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v20); v27 = U(r1); }
	// 264: v_add_f32_e32 v9, v29, v47
	if (ex) { float r0 = esc_fadd(F(v29), F(v47)); v9 = U(r0); }
	// 265: s_load_dwordx4 s[32:35], s[30:31], 0x170
	s32 = ubo(16);
	s33 = ubo(17);
	s34 = ubo(18);
	s35 = ubo(19);
	// 266: s_load_dwordx8 s[0:7], s[30:31], 0x140
	s0 = ubo(20);
	s1 = ubo(21);
	s2 = ubo(22);
	s3 = ubo(23);
	s4 = ubo(24);
	s5 = ubo(25);
	s6 = ubo(26);
	s7 = ubo(27);
	// 267: v_mul_f32_e32 v29, v3, v3
	if (ex) { float r0 = esc_fmul(F(v3), F(v3)); v29 = U(r0); }
	// 268: v_mul_f32_e32 v12, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v12 = U(r0); }
	// 269: v_mad_f32 v7, v10, v38, v26
	if (ex) { precise float r0 = F(v10) * F(v38); precise float r1 = r0 + F(v26); v7 = U(r1); }
	// 270: v_mac_f32_e32 v30, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 271: v_mac_f32_e32 v8, v35, v10
	if (ex) { precise float r0 = F(v35) * F(v10); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 272: v_mac_f32_e32 v13, v1, v36
	if (ex) { precise float r0 = F(v1) * F(v36); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 273: v_mac_f32_e32 v2, v1, v37
	if (ex) { precise float r0 = F(v1) * F(v37); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 275: v_mad_f32 v31, s14, v9, s15
	if (ex) { precise float r0 = F(s14) * F(v9); precise float r1 = r0 + F(s15); v31 = U(r1); }
	// 276: v_add_f32_e32 v10, v30, v46
	if (ex) { float r0 = esc_fadd(F(v30), F(v46)); v10 = U(r0); }
	// 277: v_mad_f32 v26, s26, v9, s27
	if (ex) { precise float r0 = F(s26) * F(v9); precise float r1 = r0 + F(s27); v26 = U(r1); }
	// 278: v_mad_f32 v25, s18, v9, s19
	if (ex) { precise float r0 = F(s18) * F(v9); precise float r1 = r0 + F(s19); v25 = U(r1); }
	// 279: v_mad_f32 v19, v9, s34, s35
	if (ex) { precise float r0 = F(v9) * F(s34); precise float r1 = r0 + F(s35); v19 = U(r1); }
	// 280: v_mad_f32 v20, v9, s2, s3
	if (ex) { precise float r0 = F(v9) * F(s2); precise float r1 = r0 + F(s3); v20 = U(r1); }
	// 281: v_mad_f32 v1, v0, v35, v13
	if (ex) { precise float r0 = F(v0) * F(v35); precise float r1 = r0 + F(v13); v1 = U(r1); }
	// 282: v_mad_f32 v17, v7, v7, v12
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v12); v17 = U(r1); }
	// 283: v_mac_f32_e32 v27, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 284: v_mad_f32 v18, v9, s6, s7
	if (ex) { precise float r0 = F(v9) * F(s6); precise float r1 = r0 + F(s7); v18 = U(r1); }
	// 285: v_mad_f32 v6, v0, v38, v2
	if (ex) { precise float r0 = F(v0) * F(v38); precise float r1 = r0 + F(v2); v6 = U(r1); }
	// 286: v_mac_f32_e32 v29, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 287: v_mad_f32 v2, v10, s1, v20
	if (ex) { precise float r0 = F(v10) * F(s1); precise float r1 = r0 + F(v20); v2 = U(r1); }
	// 288: v_add_f32_e32 v11, v27, v45
	if (ex) { float r0 = esc_fadd(F(v27), F(v45)); v11 = U(r0); }
	// 289: v_mad_f32 v20, v10, s5, v18
	if (ex) { precise float r0 = F(v10) * F(s5); precise float r1 = r0 + F(v18); v20 = U(r1); }
	// 290: v_mad_f32 v23, s22, v9, s23
	if (ex) { precise float r0 = F(s22) * F(v9); precise float r1 = r0 + F(s23); v23 = U(r1); }
	// 291: v_and_b32_e32 v12, 2, v44
	if (ex) { v12 = (0x00000002u & v44); }
	// 292: v_mac_f32_e32 v31, s13, v10
	if (ex) { precise float r0 = F(s13) * F(v10); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 293: v_mac_f32_e32 v26, s25, v10
	if (ex) { precise float r0 = F(s25) * F(v10); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 294: v_mac_f32_e32 v25, s17, v10
	if (ex) { precise float r0 = F(s17) * F(v10); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 295: v_mac_f32_e32 v19, s33, v10
	if (ex) { precise float r0 = F(s33) * F(v10); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 296: v_mac_f32_e32 v29, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 297: v_mac_f32_e32 v17, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 299: s_load_dwordx2 vcc, s[30:31], 0x1c0
	s106 = ubo(28);
	s107 = ubo(29);
	// 300: v_mad_f32 v0, s32, v11, v19
	if (ex) { precise float r0 = F(s32) * F(v11); precise float r1 = r0 + F(v19); v0 = U(r1); }
	// 301: v_mad_f32 v9, s21, v10, v23
	if (ex) { precise float r0 = F(s21) * F(v10); precise float r1 = r0 + F(v23); v9 = U(r1); }
	// 302: v_rsq_f32_e32 v18, v29
	if (ex) { v18 = U(inversesqrt(flush(F(v29)))); }
	// 303: v_rsq_f32_e32 v16, v17
	if (ex) { v16 = U(inversesqrt(flush(F(v17)))); }
	m30 = ex && (0x00000000u != v12); // 304: v_cmp_ne_u32_sdwa s[30:31], 0, v12 src0_sel:DWORD src1_sel:DWORD
	// 305: v_and_b32_e32 v17, 6, v44
	if (ex) { v17 = (0x00000006u & v44); }
	// 306: v_mac_f32_e32 v31, s12, v11
	if (ex) { precise float r0 = F(s12) * F(v11); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 307: v_mac_f32_e32 v26, s24, v11
	if (ex) { precise float r0 = F(s24) * F(v11); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 308: v_mac_f32_e32 v25, s16, v11
	if (ex) { precise float r0 = F(s16) * F(v11); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 309: v_mac_f32_e32 v2, s0, v11
	if (ex) { precise float r0 = F(s0) * F(v11); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 310: v_mac_f32_e32 v20, s4, v11
	if (ex) { precise float r0 = F(s4) * F(v11); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 312: s_load_dword s8, s[28:29], null
	s8 = ubo(30);
	// 313: v_mul_f32_e32 v3, v18, v3
	if (ex) { float r0 = esc_fmul(F(v18), F(v3)); v3 = U(r0); }
	// 314: v_mul_f32_e32 v1, v18, v1
	if (ex) { float r0 = esc_fmul(F(v18), F(v1)); v1 = U(r0); }
	// 315: v_mad_f32 v10, vcc_lo, v0, v2
	if (ex) { precise float r0 = F(s106) * F(v0); precise float r1 = r0 + F(v2); v10 = U(r1); }
	// 316: v_mul_f32_e32 v2, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v2 = U(r0); }
	// 317: v_mul_f32_e32 v8, v16, v28
	if (ex) { float r0 = esc_fmul(F(v16), F(v28)); v8 = U(r0); }
	// 318: v_mul_f32_e32 v7, v16, v7
	if (ex) { float r0 = esc_fmul(F(v16), F(v7)); v7 = U(r0); }
	// 319: v_mul_f32_e32 v16, v16, v6
	if (ex) { float r0 = esc_fmul(F(v16), F(v6)); v16 = U(r0); }
	// 320: v_cndmask_b32_e64 v18, 1.0, 0, s[30:31]
	if (ex) { v18 = (m30 ? 0x00000000u : 0x3f800000u); }
	m38 = ex && (0x00000004u == v17); // 322: v_cmp_eq_u32_sdwa s[38:39], 4, v17 src0_sel:DWORD src1_sel:DWORD
	// 323: v_cvt_i32_f32_e32 v6, v14
	if (ex) { v6 = cvt_i32(F(v14)); }
	// 324: v_mac_f32_e32 v31, vcc_lo, v26
	if (ex) { precise float r0 = F(s106) * F(v26); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 325: v_mac_f32_e32 v25, vcc_hi, v26
	if (ex) { precise float r0 = F(s107) * F(v26); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 326: v_mac_f32_e32 v20, vcc_hi, v0
	if (ex) { precise float r0 = F(s107) * F(v0); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 327: v_mac_f32_e32 v9, s20, v11
	if (ex) { precise float r0 = F(s20) * F(v11); precise float r1 = r0 + F(v9); v9 = U(r1); }
	s106 = (s10 >> (0x00000010u & 31u)); // 328: s_lshr_b32 vcc_lo, s10, 16
	m10 = ex; ex = ex && m36; // 329: s_and_saveexec_b64 s[10:11], s[36:37]
	s8 = uint(int(s8) * int(s106)); // 331: s_mul_i32 s8, s8, vcc_lo
	// 333: v_mov_b32_e32 v5, v18
	if (ex) { v5 = v18; }
	// 334: v_mov_b32_e32 v14, v18
	if (ex) { v14 = v18; }
	m106 = ex; ex = ex && m38; // 335: s_and_saveexec_b64 vcc, s[38:39]
	// 337: v_add_nc_u32_e32 v5, s8, v40
	if (ex) { v5 = (s8 + v40); }
	// 338: v_add_nc_u32_e32 v14, s8, v41
	if (ex) { v14 = (s8 + v41); }
	// 339: v_add_nc_u32_e32 v17, s8, v39
	if (ex) { v17 = (s8 + v39); }
	// 340: buffer_load_format_x v18, v5, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(76, v5, 0u); v18 = t[0]; }
	// 341: buffer_load_format_x v5, v14, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(76, v14, 0u); v5 = t[0]; }
	// 342: buffer_load_format_x v14, v17, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(76, v17, 0u); v14 = t[0]; }
	ex = m106; // 343: s_mov_b64 exec, vcc
	// 345: v_sub_f32_e32 v5, v5, v18
	if (ex) { float r0 = esc_fsub(F(v5), F(v18)); v5 = U(r0); }
	// 347: v_sub_f32_e32 v14, v14, v18
	if (ex) { float r0 = esc_fsub(F(v14), F(v18)); v14 = U(r0); }
	// 348: v_mac_f32_e32 v18, v5, v42
	if (ex) { precise float r0 = F(v5) * F(v42); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 349: v_mac_f32_e32 v18, v14, v43
	if (ex) { precise float r0 = F(v14) * F(v43); precise float r1 = r0 + F(v18); v18 = U(r1); }
	ex = m10 && !ex; // 350: s_andn2_b64 exec, s[10:11], exec
	ex = m38 && ex; // 352: s_and_b64 exec, s[38:39], exec
	// 354: v_add_nc_u32_e32 v5, s8, v5
	if (ex) { v5 = (s8 + v5); }
	// 355: buffer_load_format_x v18, v5, s[0:3], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(76, v5, 0u); v18 = t[0]; }
	ex = m10; // 356: s_mov_b64 exec, s[10:11]
	pos = vec4(F(v31), F(v25), F(v9), F(v26)); // 357: exp pos0 v31, v25, v9, v26 done
	// 359: v_cvt_pkrtz_f16_f32_e64 v5, v18, 0
	if (ex) { v5 = pkrtz(F(v18), F(0x00000000u)); }
	// 360: v_cvt_pkrtz_f16_f32_e32 v7, v7, v16
	if (ex) { v7 = pkrtz(F(v7), F(v16)); }
	// 361: v_cvt_pkrtz_f16_f32_e32 v1, v1, v8
	if (ex) { v1 = pkrtz(F(v1), F(v8)); }
	// 362: v_cvt_pkrtz_f16_f32_e32 v2, v3, v2
	if (ex) { v2 = pkrtz(F(v3), F(v2)); }
	par[0] = uvec4(v21, v22, v10, v20); // 363: exp param0 v21, v22, v10, v20
	par[1] = uvec4(v0, v4, v6, v2); // 364: exp param1 v0, v4, v6, v2
	par[2] = uvec4(v1, v7, v5, 0u); // 365: exp param2 v1, v7, v5, off
}
