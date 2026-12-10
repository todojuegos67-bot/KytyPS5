// GENERADO por tools/rn/escena/gen.py desde 6f21e0295b16db87 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(76);
	// 14: v_add_nc_u32_sdwa v21, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v21 = (((s10 >> 0u) & 0xffffu) + v8); }
	m12 = ex; // 16: s_mov_b64 s[12:13], exec
	// 20: buffer_load_dword v0, v21, s[0:3], 0 idxen offset:96
	if (ex) v0 = ubo(58);
	// 22: v_and_b32_e32 v1, 6, v0
	if (ex) { v1 = (0x00000006u & v0); }
	ex = ex && (0x00000004u != v1); // 23: v_cmpx_ne_u32_e32 4, v1
	// 24: v_and_b32_e32 v0, 2, v0
	if (ex) { v0 = (0x00000002u & v0); }
	m106 = ex && (0x00000000u != v0); // 25: v_cmp_ne_u32_e32 vcc, 0, v0
	// 26: v_cndmask_b32_sdwa v22, 1.0, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v22 = (m106 ? 0x00000000u : 0x3f800000u); }
	ex = m12 && !ex; // 27: s_andn2_b64 exec, s[12:13], exec
	s107 = (s10 >> (0x00000010u & 31u)); // 30: s_lshr_b32 vcc_hi, s10, 16
	// 32: s_load_dword vcc_lo, s[4:5], null
	s106 = ubo(0);
	s106 = uint(int(s106) * int(s107)); // 35: s_mul_i32 vcc_lo, vcc_lo, vcc_hi
	// 36: v_add_nc_u32_e32 v0, vcc_lo, v5
	if (ex) { v0 = (s106 + v5); }
	// 37: buffer_load_format_x v22, v0, s[4:7], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(60, v0, 0u); v22 = t[0]; }
	ex = m12; // 39: s_mov_b64 exec, s[12:13]
	// 40: buffer_load_dwordx4 v[0:3], v21, s[0:3], 0 idxen offset:32
	if (ex) v0 = ubo(42);
	if (ex) v1 = ubo(43);
	if (ex) v2 = ubo(44);
	if (ex) v3 = ubo(45);
	// 41: buffer_load_dwordx4 v[6:9], v21, s[0:3], 0 idxen offset:16
	if (ex) v6 = ubo(38);
	if (ex) v7 = ubo(39);
	if (ex) v8 = ubo(40);
	if (ex) v9 = ubo(41);
	// 42: buffer_load_dwordx4 v[10:13], v21, s[0:3], 0 idxen
	if (ex) v10 = ubo(34);
	if (ex) v11 = ubo(35);
	if (ex) v12 = ubo(36);
	if (ex) v13 = ubo(37);
	// 47: s_load_dwordx16 s[0:15], s[26:27], 0xc0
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
	// 48: s_load_dwordx8 s[16:23], s[26:27], 0x140
	s16 = ubo(17);
	s17 = ubo(18);
	s18 = ubo(19);
	s19 = ubo(20);
	s20 = ubo(21);
	s21 = ubo(22);
	s22 = ubo(23);
	s23 = ubo(24);
	// 49: s_load_dwordx4 s[40:43], s[26:27], 0x170
	s40 = ubo(25);
	s41 = ubo(26);
	s42 = ubo(27);
	s43 = ubo(28);
	// 50: s_load_dwordx2 s[24:25], s[26:27], 0x1c0
	s24 = ubo(29);
	s25 = ubo(30);
	// 51: s_load_dwordx2 s[44:45], s[26:27], 0x2d0
	s44 = ubo(31);
	s45 = ubo(32);
	// 52: s_load_dword s26, s[26:27], 0x2d8
	s26 = ubo(33);
	// 54: buffer_load_format_xyzw v[14:17], v5, s[28:31], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 55: buffer_load_format_xyz v[18:20], v5, s[32:35], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 56: buffer_load_format_xy v[4:5], v5, s[36:39], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 58: v_mad_f32 v23, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v23 = U(r1); }
	// 59: v_mad_f32 v24, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v24 = U(r1); }
	// 61: v_mad_f32 v15, v8, v20, v9
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v9); v15 = U(r1); }
	// 62: v_mad_f32 v16, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	// 63: v_mac_f32_e32 v3, v20, v2
	if (ex) { precise float r0 = F(v20) * F(v2); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 64: v_mul_f32_e32 v25, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v25 = U(r0); }
	// 65: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 66: v_mac_f32_e32 v15, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v15); v15 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 67: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 68: v_mad_f32 v14, v1, v19, v3
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v3); v14 = U(r1); }
	// 69: v_mac_f32_e32 v25, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 70: v_mac_f32_e32 v13, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 71: v_mad_f32 v9, v6, v18, v15
	if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v15); v9 = U(r1); }
	// 72: v_cndmask_b32_sdwa v3, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v3 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 73: v_mac_f32_e32 v14, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 74: v_mac_f32_e32 v25, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 75: v_mac_f32_e32 v13, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 76: v_mad_f32 v20, s2, v14, s3
	if (ex) { precise float r0 = F(s2) * F(v14); precise float r1 = r0 + F(s3); v20 = U(r1); }
	// 77: v_sub_f32_e32 v15, 2.0, v25
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v25)); v15 = U(r0); }
	// 78: v_mad_f32 v26, s6, v14, s7
	if (ex) { precise float r0 = F(s6) * F(v14); precise float r1 = r0 + F(s7); v26 = U(r1); }
	// 79: v_sub_f32_e32 v25, 1.0, v25
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v25)); v25 = U(r0); }
	// 80: v_mad_f32 v17, s14, v14, s15
	if (ex) { precise float r0 = F(s14) * F(v14); precise float r1 = r0 + F(s15); v17 = U(r1); }
	// 81: v_mac_f32_e32 v20, s1, v9
	if (ex) { precise float r0 = F(s1) * F(v9); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 82: v_sqrt_f32_e32 v19, v15
	if (ex) { v19 = U(sqrt(flush(F(v15)))); }
	// 83: v_mac_f32_e32 v26, s5, v9
	if (ex) { precise float r0 = F(s5) * F(v9); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 84: v_mad_f32 v35, s10, v14, s11
	if (ex) { precise float r0 = F(s10) * F(v14); precise float r1 = r0 + F(s11); v35 = U(r1); }
	// 85: v_mac_f32_e32 v17, s13, v9
	if (ex) { precise float r0 = F(s13) * F(v9); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 86: v_mad_f32 v29, s0, v13, v20
	if (ex) { precise float r0 = F(s0) * F(v13); precise float r1 = r0 + F(v20); v29 = U(r1); }
	// 87: v_mul_f32_e32 v23, v19, v23
	if (ex) { float r0 = esc_fmul(F(v19), F(v23)); v23 = U(r0); }
	// 88: v_mul_f32_e32 v20, v19, v24
	if (ex) { float r0 = esc_fmul(F(v19), F(v24)); v20 = U(r0); }
	// 89: v_mac_f32_e32 v35, s9, v9
	if (ex) { precise float r0 = F(s9) * F(v9); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 90: v_mad_f32 v15, s12, v13, v17
	if (ex) { precise float r0 = F(s12) * F(v13); precise float r1 = r0 + F(v17); v15 = U(r1); }
	// 91: v_mad_f32 v17, s4, v13, v26
	if (ex) { precise float r0 = F(s4) * F(v13); precise float r1 = r0 + F(v26); v17 = U(r1); }
	// 92: v_mul_f32_e32 v27, -2.0, v23
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v23)); v27 = U(r0); }
	// 93: v_mul_f32_e32 v31, 2.0, v20
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v20)); v31 = U(r0); }
	// 94: v_mul_f32_e32 v26, v19, v16
	if (ex) { float r0 = esc_fmul(F(v19), F(v16)); v26 = U(r0); }
	// 95: v_mul_f32_e32 v30, -2.0, v20
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v20)); v30 = U(r0); }
	// 96: v_mad_f32 v32, v14, s42, s43
	if (ex) { precise float r0 = F(v14) * F(s42); precise float r1 = r0 + F(s43); v32 = U(r1); }
	// 97: v_mul_f32_e32 v33, v23, v27
	if (ex) { float r0 = esc_fmul(F(v23), F(v27)); v33 = U(r0); }
	// 98: v_mul_f32_e32 v19, v25, v27
	if (ex) { float r0 = esc_fmul(F(v25), F(v27)); v19 = U(r0); }
	// 99: v_mul_f32_e32 v28, 2.0, v26
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v26)); v28 = U(r0); }
	// 100: v_mul_f32_e32 v24, v25, v30
	if (ex) { float r0 = esc_fmul(F(v25), F(v30)); v24 = U(r0); }
	// 101: v_mad_f32 v16, v15, s24, v29
	if (ex) { precise float r0 = F(v15) * F(s24); precise float r1 = r0 + F(v29); v16 = U(r1); }
	// 102: v_mac_f32_e64 v33, v31, -v20
	if (ex) { precise float r0 = F(v31) * (-F(v20)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 103: v_mul_f32_e32 v29, v20, v30
	if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v29 = U(r0); }
	// 104: v_mul_f32_e32 v34, v25, v28
	if (ex) { float r0 = esc_fmul(F(v25), F(v28)); v34 = U(r0); }
	// 105: v_mac_f32_e32 v24, v28, v23
	if (ex) { precise float r0 = F(v28) * F(v23); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 106: v_mul_f32_e32 v25, v25, v31
	if (ex) { float r0 = esc_fmul(F(v25), F(v31)); v25 = U(r0); }
	// 107: v_mac_f32_e32 v19, v31, v26
	if (ex) { precise float r0 = F(v31) * F(v26); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 108: v_mad_f32 v28, -v26, v28, v29
	if (ex) { precise float r0 = (-F(v26)) * F(v28); precise float r1 = r0 + F(v29); v28 = U(r1); }
	// 109: v_mac_f32_e64 v34, v30, -v23
	if (ex) { precise float r0 = F(v30) * (-F(v23)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 110: v_add_f32_e32 v30, 1.0, v33
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v33)); v30 = U(r0); }
	// 111: v_mul_f32_e32 v20, v12, v24
	if (ex) { float r0 = esc_fmul(F(v12), F(v24)); v20 = U(r0); }
	// 112: v_mul_f32_e32 v29, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v29 = U(r0); }
	// 113: v_mac_f32_e64 v25, v27, -v26
	if (ex) { precise float r0 = F(v27) * (-F(v26)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 114: v_mul_f32_e32 v24, v2, v24
	if (ex) { float r0 = esc_fmul(F(v2), F(v24)); v24 = U(r0); }
	// 115: v_mul_f32_e32 v23, v12, v30
	if (ex) { float r0 = esc_fmul(F(v12), F(v30)); v23 = U(r0); }
	// 116: v_mul_f32_e32 v8, v8, v30
	if (ex) { float r0 = esc_fmul(F(v8), F(v30)); v8 = U(r0); }
	// 117: v_add_f32_e32 v12, 1.0, v28
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v28)); v12 = U(r0); }
	// 118: v_mac_f32_e32 v20, v34, v11
	if (ex) { precise float r0 = F(v34) * F(v11); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 119: v_mul_f32_e32 v26, v2, v30
	if (ex) { float r0 = esc_fmul(F(v2), F(v30)); v26 = U(r0); }
	// 120: v_mac_f32_e32 v23, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 121: v_mac_f32_e32 v8, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 122: v_mac_f32_e32 v29, v34, v7
	if (ex) { precise float r0 = F(v34) * F(v7); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 123: v_mad_f32 v7, v10, v12, v20
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v20); v7 = U(r1); }
	// 124: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 125: v_mad_f32 v2, v10, v25, v23
	if (ex) { precise float r0 = F(v10) * F(v25); precise float r1 = r0 + F(v23); v2 = U(r1); }
	// 126: v_mac_f32_e32 v8, v25, v6
	if (ex) { precise float r0 = F(v25) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 127: v_mac_f32_e32 v29, v12, v6
	if (ex) { precise float r0 = F(v12) * F(v6); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 128: v_mul_f32_e32 v10, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v10 = U(r0); }
	// 129: v_mac_f32_e32 v24, v34, v1
	if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 130: v_mul_f32_e32 v20, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v20 = U(r0); }
	// 131: v_mac_f32_e32 v26, v25, v0
	if (ex) { precise float r0 = F(v25) * F(v0); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 132: v_mad_f32 v11, v14, s18, s19
	if (ex) { precise float r0 = F(v14) * F(s18); precise float r1 = r0 + F(s19); v11 = U(r1); }
	// 133: v_mad_f32 v1, v29, v29, v10
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v10); v1 = U(r1); }
	// 134: v_mac_f32_e32 v24, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 135: v_mac_f32_e32 v20, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 136: v_mad_f32 v12, v14, s22, s23
	if (ex) { precise float r0 = F(v14) * F(s22); precise float r1 = r0 + F(s23); v12 = U(r1); }
	// 137: v_mac_f32_e32 v17, s25, v15
	if (ex) { precise float r0 = F(s25) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 138: v_mac_f32_e32 v35, s8, v13
	if (ex) { precise float r0 = F(s8) * F(v13); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 139: v_mac_f32_e32 v1, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 140: v_mac_f32_e32 v20, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 141: v_mad_f32 v0, v9, s17, v11
	if (ex) { precise float r0 = F(v9) * F(s17); precise float r1 = r0 + F(v11); v0 = U(r1); }
	// 142: v_mad_f32 v10, v9, s21, v12
	if (ex) { precise float r0 = F(v9) * F(s21); precise float r1 = r0 + F(v12); v10 = U(r1); }
	// 143: v_mac_f32_e32 v32, s41, v9
	if (ex) { precise float r0 = F(s41) * F(v9); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 144: v_rsq_f32_e32 v18, v1
	if (ex) { v18 = U(inversesqrt(flush(F(v1)))); }
	// 145: v_rsq_f32_e32 v20, v20
	if (ex) { v20 = U(inversesqrt(flush(F(v20)))); }
	pos = vec4(F(v16), F(v17), F(v35), F(v15)); // 146: exp pos0 v16, v17, v35, v15 done
	// 147: v_subrev_f32_e32 v11, s26, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s26)); v11 = U(r0); }
	// 148: v_subrev_f32_e32 v14, s44, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s44)); v14 = U(r0); }
	// 149: v_mul_f32_e32 v12, v18, v24
	if (ex) { float r0 = esc_fmul(F(v18), F(v24)); v12 = U(r0); }
	// 150: v_mul_f32_e32 v8, v20, v8
	if (ex) { float r0 = esc_fmul(F(v20), F(v8)); v8 = U(r0); }
	// 151: v_mul_f32_e32 v1, v20, v26
	if (ex) { float r0 = esc_fmul(F(v20), F(v26)); v1 = U(r0); }
	// 152: v_mul_f32_e32 v2, v20, v2
	if (ex) { float r0 = esc_fmul(F(v20), F(v2)); v2 = U(r0); }
	// 153: v_mul_f32_e32 v7, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v7 = U(r0); }
	// 154: v_mul_f32_e32 v18, v18, v29
	if (ex) { float r0 = esc_fmul(F(v18), F(v29)); v18 = U(r0); }
	// 155: v_subrev_f32_e32 v6, s45, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s45)); v6 = U(r0); }
	// 156: v_mac_f32_e32 v32, s40, v13
	if (ex) { precise float r0 = F(s40) * F(v13); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 157: v_mac_f32_e32 v0, s16, v13
	if (ex) { precise float r0 = F(s16) * F(v13); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 158: v_mac_f32_e32 v10, s20, v13
	if (ex) { precise float r0 = F(s20) * F(v13); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 159: v_cvt_pkrtz_f16_f32_e32 v1, v8, v1
	if (ex) { v1 = pkrtz(F(v8), F(v1)); }
	// 161: v_cvt_pkrtz_f16_f32_e32 v2, v5, v2
	if (ex) { v2 = pkrtz(F(v5), F(v2)); }
	// 162: v_cvt_pkrtz_f16_f32_e32 v5, v12, v22
	if (ex) { v5 = pkrtz(F(v12), F(v22)); }
	// 163: v_cvt_pkrtz_f16_f32_e32 v7, v7, v18
	if (ex) { v7 = pkrtz(F(v7), F(v18)); }
	// 164: v_cvt_pkrtz_f16_f32_e32 v4, v11, v4
	if (ex) { v4 = pkrtz(F(v11), F(v4)); }
	// 165: v_cvt_pkrtz_f16_f32_e32 v6, v14, v6
	if (ex) { v6 = pkrtz(F(v14), F(v6)); }
	// 166: v_mac_f32_e32 v0, s24, v32
	if (ex) { precise float r0 = F(s24) * F(v32); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 167: v_mac_f32_e32 v10, s25, v32
	if (ex) { precise float r0 = F(s25) * F(v32); precise float r1 = r0 + F(v10); v10 = U(r1); }
	par[0] = uvec4(v0, v10, v32, 0u); // 168: exp param0 v0, v10, v32, off
	par[1] = uvec4(v21, v3, v6, v4); // 169: exp param1 v21, v3, v6, v4
	par[2] = uvec4(v2, v1, v7, v5); // 170: exp param2 v2, v1, v7, v5
}
