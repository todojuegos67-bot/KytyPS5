// GENERADO por tools/rn/escena/gen.py desde 9ded19b588540a3a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(60);
	// 14: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v4 = (((s10 >> 0u) & 0xffffu) + v8); }
	// 22: s_load_dwordx16 s[0:15], s[26:27], 0xc0
	s0 = ubo(0);
	s1 = ubo(1);
	s2 = ubo(2);
	s3 = ubo(3);
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	s7 = ubo(7);
	s8 = ubo(8);
	s9 = ubo(9);
	s10 = ubo(10);
	s11 = ubo(11);
	s12 = ubo(12);
	s13 = ubo(13);
	s14 = ubo(14);
	s15 = ubo(15);
	// 23: s_load_dwordx8 s[16:23], s[26:27], 0x140
	s16 = ubo(16);
	s17 = ubo(17);
	s18 = ubo(18);
	s19 = ubo(19);
	s20 = ubo(20);
	s21 = ubo(21);
	s22 = ubo(22);
	s23 = ubo(23);
	// 24: s_load_dwordx4 s[44:47], s[26:27], 0x170
	s44 = ubo(24);
	s45 = ubo(25);
	s46 = ubo(26);
	s47 = ubo(27);
	// 25: s_load_dwordx2 s[24:25], s[26:27], 0x1c0
	s24 = ubo(28);
	s25 = ubo(29);
	// 26: s_load_dwordx2 s[48:49], s[26:27], 0x2d0
	s48 = ubo(30);
	s49 = ubo(31);
	// 27: s_load_dword s26, s[26:27], 0x2d8
	s26 = ubo(32);
	// 29: buffer_load_format_xyzw v[14:17], v5, s[28:31], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(48, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 30: buffer_load_dwordx4 v[0:3], v4, s[32:35], 0 idxen offset:32
	if (ex) v0 = ubo(41);
	if (ex) v1 = ubo(42);
	if (ex) v2 = ubo(43);
	if (ex) v3 = ubo(44);
	// 31: buffer_load_dwordx4 v[6:9], v4, s[32:35], 0 idxen offset:16
	if (ex) v6 = ubo(37);
	if (ex) v7 = ubo(38);
	if (ex) v8 = ubo(39);
	if (ex) v9 = ubo(40);
	// 32: buffer_load_dwordx4 v[10:13], v4, s[32:35], 0 idxen
	if (ex) v10 = ubo(33);
	if (ex) v11 = ubo(34);
	if (ex) v12 = ubo(35);
	if (ex) v13 = ubo(36);
	// 33: buffer_load_format_xyz v[18:20], v5, s[36:39], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(52, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 34: buffer_load_format_xy v[4:5], v5, s[40:43], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(56, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 36: v_mad_f32 v21, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 37: v_mad_f32 v15, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v15 = U(r1); }
	// 38: v_mad_f32 v22, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v22 = U(r1); }
	// 40: v_mad_f32 v16, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v16 = U(r1); }
	// 41: v_mac_f32_e32 v9, v20, v8
	if (ex) { precise float r0 = F(v20) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 42: v_mul_f32_e32 v14, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v14 = U(r0); }
	// 43: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 44: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 45: v_mac_f32_e32 v16, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 46: v_mad_f32 v17, v15, v15, v14
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v14); v17 = U(r1); }
	// 47: v_mad_f32 v14, v7, v19, v9
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v9); v14 = U(r1); }
	// 48: v_mad_f32 v9, v11, v19, v13
	if (ex) { precise float r0 = F(v11) * F(v19); precise float r1 = r0 + F(v13); v9 = U(r1); }
	// 49: v_mad_f32 v13, v0, v18, v16
	if (ex) { precise float r0 = F(v0) * F(v18); precise float r1 = r0 + F(v16); v13 = U(r1); }
	// 50: v_cndmask_b32_sdwa v3, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v3 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 51: v_mac_f32_e32 v17, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 52: v_mac_f32_e32 v14, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 53: v_mac_f32_e32 v9, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 54: v_mad_f32 v24, s14, v13, s15
	if (ex) { precise float r0 = F(s14) * F(v13); precise float r1 = r0 + F(s15); v24 = U(r1); }
	// 55: v_mad_f32 v19, s2, v13, s3
	if (ex) { precise float r0 = F(s2) * F(v13); precise float r1 = r0 + F(s3); v19 = U(r1); }
	// 56: v_sub_f32_e32 v23, 2.0, v17
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v17)); v23 = U(r0); }
	// 57: v_mad_f32 v25, s6, v13, s7
	if (ex) { precise float r0 = F(s6) * F(v13); precise float r1 = r0 + F(s7); v25 = U(r1); }
	// 58: v_sub_f32_e32 v20, 1.0, v17
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v17)); v20 = U(r0); }
	// 59: v_mac_f32_e32 v24, s13, v14
	if (ex) { precise float r0 = F(s13) * F(v14); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 60: v_mad_f32 v16, s1, v14, v19
	if (ex) { precise float r0 = F(s1) * F(v14); precise float r1 = r0 + F(v19); v16 = U(r1); }
	// 61: v_sqrt_f32_e32 v17, v23
	if (ex) { v17 = U(sqrt(flush(F(v23)))); }
	// 62: v_mac_f32_e32 v25, s5, v14
	if (ex) { precise float r0 = F(s5) * F(v14); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 63: v_mad_f32 v18, s10, v13, s11
	if (ex) { precise float r0 = F(s10) * F(v13); precise float r1 = r0 + F(s11); v18 = U(r1); }
	// 64: v_mac_f32_e32 v16, s0, v9
	if (ex) { precise float r0 = F(s0) * F(v9); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 65: v_mul_f32_e32 v23, v17, v21
	if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v23 = U(r0); }
	// 66: v_mul_f32_e32 v19, v17, v15
	if (ex) { float r0 = esc_fmul(F(v17), F(v15)); v19 = U(r0); }
	// 67: v_mul_f32_e32 v22, v17, v22
	if (ex) { float r0 = esc_fmul(F(v17), F(v22)); v22 = U(r0); }
	// 68: v_mad_f32 v15, s12, v9, v24
	if (ex) { precise float r0 = F(s12) * F(v9); precise float r1 = r0 + F(v24); v15 = U(r1); }
	// 69: v_mad_f32 v17, s4, v9, v25
	if (ex) { precise float r0 = F(s4) * F(v9); precise float r1 = r0 + F(v25); v17 = U(r1); }
	// 70: v_mul_f32_e32 v24, -2.0, v23
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v23)); v24 = U(r0); }
	// 71: v_mul_f32_e32 v28, 2.0, v19
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v19)); v28 = U(r0); }
	// 72: v_mul_f32_e32 v27, -2.0, v19
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v19)); v27 = U(r0); }
	// 73: v_mul_f32_e32 v25, 2.0, v22
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v22)); v25 = U(r0); }
	// 74: v_mac_f32_e32 v18, s9, v14
	if (ex) { precise float r0 = F(s9) * F(v14); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 75: v_mul_f32_e32 v30, v23, v24
	if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v30 = U(r0); }
	// 76: v_mul_f32_e32 v31, v20, v24
	if (ex) { float r0 = esc_fmul(F(v20), F(v24)); v31 = U(r0); }
	// 77: v_mul_f32_e32 v21, v20, v27
	if (ex) { float r0 = esc_fmul(F(v20), F(v27)); v21 = U(r0); }
	// 78: v_mul_f32_e32 v29, v20, v25
	if (ex) { float r0 = esc_fmul(F(v20), F(v25)); v29 = U(r0); }
	// 79: v_mul_f32_e32 v26, v19, v27
	if (ex) { float r0 = esc_fmul(F(v19), F(v27)); v26 = U(r0); }
	// 80: v_mac_f32_e64 v30, v28, -v19
	if (ex) { precise float r0 = F(v28) * (-F(v19)); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 81: v_mul_f32_e32 v20, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v20 = U(r0); }
	// 82: v_mac_f32_e32 v21, v25, v23
	if (ex) { precise float r0 = F(v25) * F(v23); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 83: v_mac_f32_e32 v31, v28, v22
	if (ex) { precise float r0 = F(v28) * F(v22); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 84: v_mad_f32 v25, -v22, v25, v26
	if (ex) { precise float r0 = (-F(v22)) * F(v25); precise float r1 = r0 + F(v26); v25 = U(r1); }
	// 85: v_mac_f32_e64 v29, v27, -v23
	if (ex) { precise float r0 = F(v27) * (-F(v23)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 86: v_add_f32_e32 v23, 1.0, v30
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v30)); v23 = U(r0); }
	// 87: v_mul_f32_e32 v19, v12, v21
	if (ex) { float r0 = esc_fmul(F(v12), F(v21)); v19 = U(r0); }
	// 88: v_mac_f32_e64 v20, v24, -v22
	if (ex) { precise float r0 = F(v24) * (-F(v22)); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 89: v_mul_f32_e32 v24, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v24 = U(r0); }
	// 90: v_mul_f32_e32 v21, v2, v21
	if (ex) { float r0 = esc_fmul(F(v2), F(v21)); v21 = U(r0); }
	// 91: v_mul_f32_e32 v22, v12, v23
	if (ex) { float r0 = esc_fmul(F(v12), F(v23)); v22 = U(r0); }
	// 92: v_mul_f32_e32 v8, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v8 = U(r0); }
	// 93: v_add_f32_e32 v12, 1.0, v25
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v25)); v12 = U(r0); }
	// 94: v_mac_f32_e32 v19, v29, v11
	if (ex) { precise float r0 = F(v29) * F(v11); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 95: v_mul_f32_e32 v23, v2, v23
	if (ex) { float r0 = esc_fmul(F(v2), F(v23)); v23 = U(r0); }
	// 96: v_mac_f32_e32 v22, v31, v11
	if (ex) { precise float r0 = F(v31) * F(v11); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 97: v_mac_f32_e32 v8, v31, v7
	if (ex) { precise float r0 = F(v31) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 98: v_mac_f32_e32 v24, v29, v7
	if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 99: v_mad_f32 v7, v10, v12, v19
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v19); v7 = U(r1); }
	// 100: v_mad_f32 v25, v1, v31, v23
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v23); v25 = U(r1); }
	// 101: v_mad_f32 v2, v10, v20, v22
	if (ex) { precise float r0 = F(v10) * F(v20); precise float r1 = r0 + F(v22); v2 = U(r1); }
	// 102: v_mad_f32 v10, v1, v29, v21
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v21); v10 = U(r1); }
	// 103: v_mac_f32_e32 v8, v20, v6
	if (ex) { precise float r0 = F(v20) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 104: v_mul_f32_e32 v23, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v23 = U(r0); }
	// 105: v_mac_f32_e32 v24, v12, v6
	if (ex) { precise float r0 = F(v12) * F(v6); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 106: v_mul_f32_e32 v6, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v6 = U(r0); }
	// 107: v_mac_f32_e32 v25, v20, v0
	if (ex) { precise float r0 = F(v20) * F(v0); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 108: v_mac_f32_e32 v10, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 109: v_mad_f32 v22, v13, s46, s47
	if (ex) { precise float r0 = F(v13) * F(s46); precise float r1 = r0 + F(s47); v22 = U(r1); }
	// 110: v_mac_f32_e32 v23, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 111: v_mac_f32_e32 v6, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 112: v_mad_f32 v11, v13, s18, s19
	if (ex) { precise float r0 = F(v13) * F(s18); precise float r1 = r0 + F(s19); v11 = U(r1); }
	// 113: v_mad_f32 v12, v13, s22, s23
	if (ex) { precise float r0 = F(v13) * F(s22); precise float r1 = r0 + F(s23); v12 = U(r1); }
	// 114: v_mad_f32 v20, v15, s25, v17
	if (ex) { precise float r0 = F(v15) * F(s25); precise float r1 = r0 + F(v17); v20 = U(r1); }
	// 115: v_mac_f32_e32 v23, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 116: v_mac_f32_e32 v6, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 117: v_mad_f32 v21, s8, v9, v18
	if (ex) { precise float r0 = F(s8) * F(v9); precise float r1 = r0 + F(v18); v21 = U(r1); }
	// 118: v_mac_f32_e32 v16, s24, v15
	if (ex) { precise float r0 = F(s24) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 119: v_mad_f32 v0, v14, s21, v12
	if (ex) { precise float r0 = F(v14) * F(s21); precise float r1 = r0 + F(v12); v0 = U(r1); }
	// 120: v_rsq_f32_e32 v18, v23
	if (ex) { v18 = U(inversesqrt(flush(F(v23)))); }
	// 121: v_rsq_f32_e32 v17, v6
	if (ex) { v17 = U(inversesqrt(flush(F(v6)))); }
	// 122: v_mac_f32_e32 v22, s45, v14
	if (ex) { precise float r0 = F(s45) * F(v14); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 123: v_mac_f32_e32 v11, s17, v14
	if (ex) { precise float r0 = F(s17) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	pos = vec4(F(v16), F(v20), F(v21), F(v15)); // 124: exp pos0 v16, v20, v21, v15 done
	// 125: v_mul_f32_e32 v10, v18, v10
	if (ex) { float r0 = esc_fmul(F(v18), F(v10)); v10 = U(r0); }
	// 126: v_mul_f32_e32 v8, v17, v8
	if (ex) { float r0 = esc_fmul(F(v17), F(v8)); v8 = U(r0); }
	// 127: v_mul_f32_e32 v1, v17, v25
	if (ex) { float r0 = esc_fmul(F(v17), F(v25)); v1 = U(r0); }
	// 128: v_mul_f32_e32 v7, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v7 = U(r0); }
	// 129: v_mul_f32_e32 v6, v18, v24
	if (ex) { float r0 = esc_fmul(F(v18), F(v24)); v6 = U(r0); }
	// 130: v_mul_f32_e32 v12, v17, v2
	if (ex) { float r0 = esc_fmul(F(v17), F(v2)); v12 = U(r0); }
	// 131: v_subrev_f32_e32 v13, s26, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s26)); v13 = U(r0); }
	// 132: v_subrev_f32_e32 v2, s48, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s48)); v2 = U(r0); }
	// 133: v_subrev_f32_e32 v14, s49, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s49)); v14 = U(r0); }
	// 134: v_mac_f32_e32 v22, s44, v9
	if (ex) { precise float r0 = F(s44) * F(v9); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 135: v_mac_f32_e32 v11, s16, v9
	if (ex) { precise float r0 = F(s16) * F(v9); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 136: v_mac_f32_e32 v0, s20, v9
	if (ex) { precise float r0 = F(s20) * F(v9); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 137: v_cvt_pkrtz_f16_f32_e32 v1, v8, v1
	if (ex) { v1 = pkrtz(F(v8), F(v1)); }
	// 138: v_cvt_pkrtz_f16_f32_e64 v8, v10, 0
	if (ex) { v8 = pkrtz(F(v10), F(0x00000000u)); }
	// 139: v_cvt_pkrtz_f16_f32_e32 v6, v7, v6
	if (ex) { v6 = pkrtz(F(v7), F(v6)); }
	// 141: v_cvt_pkrtz_f16_f32_e32 v5, v5, v12
	if (ex) { v5 = pkrtz(F(v5), F(v12)); }
	// 142: v_cvt_pkrtz_f16_f32_e32 v4, v13, v4
	if (ex) { v4 = pkrtz(F(v13), F(v4)); }
	// 143: v_cvt_pkrtz_f16_f32_e32 v2, v2, v14
	if (ex) { v2 = pkrtz(F(v2), F(v14)); }
	// 144: v_mac_f32_e32 v11, s24, v22
	if (ex) { precise float r0 = F(s24) * F(v22); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 145: v_mac_f32_e32 v0, s25, v22
	if (ex) { precise float r0 = F(s25) * F(v22); precise float r1 = r0 + F(v0); v0 = U(r1); }
	par[0] = uvec4(v11, v0, v22, 0u); // 146: exp param0 v11, v0, v22, off
	par[1] = uvec4(v3, v2, v4, v5); // 147: exp param1 v3, v2, v4, v5
	par[2] = uvec4(v1, v6, v8, 0u); // 148: exp param2 v1, v6, v8, off
}
