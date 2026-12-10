// GENERADO por tools/rn/escena/gen.py desde 4181a264bc79e571 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(64);
	// 14: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v4 = (((s10 >> 0u) & 0xffffu) + v8); }
	// 22: s_load_dwordx16 s[0:15], s[34:35], 0xc0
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
	// 23: s_load_dwordx8 s[24:31], s[34:35], 0x140
	s24 = ubo(16);
	s25 = ubo(17);
	s26 = ubo(18);
	s27 = ubo(19);
	s28 = ubo(20);
	s29 = ubo(21);
	s30 = ubo(22);
	s31 = ubo(23);
	// 24: s_load_dwordx4 s[48:51], s[34:35], 0x170
	s48 = ubo(24);
	s49 = ubo(25);
	s50 = ubo(26);
	s51 = ubo(27);
	// 25: s_load_dwordx2 s[32:33], s[34:35], 0x2d0
	s32 = ubo(28);
	s33 = ubo(29);
	// 26: s_load_dword vcc_lo, s[34:35], 0x2d8
	s106 = ubo(30);
	// 27: s_load_dwordx2 s[34:35], s[34:35], 0x1c0
	s34 = ubo(31);
	s35 = ubo(32);
	// 29: buffer_load_format_xyz v[21:23], v5, s[20:23], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(48, v5, 0u); v21 = t[0]; v22 = t[1]; v23 = t[2]; }
	// 30: buffer_load_dwordx4 v[6:9], v4, s[36:39], 0 idxen offset:16
	if (ex) v6 = ubo(37);
	if (ex) v7 = ubo(38);
	if (ex) v8 = ubo(39);
	if (ex) v9 = ubo(40);
	// 31: buffer_load_dwordx4 v[0:3], v4, s[36:39], 0 idxen offset:32
	if (ex) v0 = ubo(41);
	if (ex) v1 = ubo(42);
	if (ex) v2 = ubo(43);
	if (ex) v3 = ubo(44);
	// 32: buffer_load_dwordx4 v[10:13], v4, s[36:39], 0 idxen
	if (ex) v10 = ubo(33);
	if (ex) v11 = ubo(34);
	if (ex) v12 = ubo(35);
	if (ex) v13 = ubo(36);
	// 33: buffer_load_format_xyz v[18:20], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(52, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 34: buffer_load_format_xyzw v[14:17], v5, s[40:43], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(56, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 35: buffer_load_format_xy v[24:25], v5, s[44:47], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(60, v5, 0u); v24 = t[0]; v25 = t[1]; }
	// 37: v_mul_f32_e32 v5, 0x437f0000, v21
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v21)); v5 = U(r0); }
	// 38: v_mul_f32_e32 v21, 0x437f0000, v22
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v22)); v21 = U(r0); }
	// 39: v_mul_f32_e32 v22, 0x437f0000, v23
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v23)); v22 = U(r0); }
	// 41: v_mac_f32_e32 v3, v20, v2
	if (ex) { precise float r0 = F(v20) * F(v2); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 43: v_mad_f32 v15, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v15 = U(r1); }
	// 44: v_mad_f32 v16, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	// 45: v_cvt_u32_f32_e32 v23, v21
	if (ex) { v23 = cvt_u32(F(v21)); }
	// 46: v_mad_f32 v21, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 47: v_mad_f32 v35, v1, v19, v3
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v3); v35 = U(r1); }
	// 48: v_mad_f32 v27, v8, v20, v9
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v9); v27 = U(r1); }
	// 49: v_cvt_u32_f32_e32 v9, v5
	if (ex) { v9 = cvt_u32(F(v5)); }
	// 50: v_cvt_u32_f32_e32 v5, v22
	if (ex) { v5 = cvt_u32(F(v22)); }
	// 51: v_mul_f32_e32 v22, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v22 = U(r0); }
	// 52: v_mac_f32_e32 v35, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 53: v_mac_f32_e32 v27, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 54: v_lshl_or_b32 v9, v23, 8, v9
	if (ex) { v9 = ((v23 << (0x00000008u & 31u)) | v9); }
	// 55: v_mac_f32_e32 v22, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 56: v_mad_f32 v30, s14, v35, s15
	if (ex) { precise float r0 = F(s14) * F(v35); precise float r1 = r0 + F(s15); v30 = U(r1); }
	// 57: v_mad_f32 v29, s2, v35, s3
	if (ex) { precise float r0 = F(s2) * F(v35); precise float r1 = r0 + F(s3); v29 = U(r1); }
	// 58: v_lshl_or_b32 v3, v5, 16, v9
	if (ex) { v3 = ((v5 << (0x00000010u & 31u)) | v9); }
	// 59: v_mad_f32 v9, v12, v20, v13
	if (ex) { precise float r0 = F(v12) * F(v20); precise float r1 = r0 + F(v13); v9 = U(r1); }
	// 60: v_mad_f32 v26, v16, v16, v22
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v22); v26 = U(r1); }
	// 61: v_mad_f32 v13, v6, v18, v27
	if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v27); v13 = U(r1); }
	// 62: buffer_load_format_xyz v[3:5], v3, s[40:43], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(56, v3, 0u); v3 = t[0]; v4 = t[1]; v5 = t[2]; }
	// 63: v_mac_f32_e32 v9, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 64: v_sub_f32_e32 v28, 2.0, v26
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v26)); v28 = U(r0); }
	// 65: v_mac_f32_e32 v30, s13, v13
	if (ex) { precise float r0 = F(s13) * F(v13); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 66: v_sub_f32_e32 v20, 1.0, v26
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v26)); v20 = U(r0); }
	// 67: v_mac_f32_e32 v29, s1, v13
	if (ex) { precise float r0 = F(s1) * F(v13); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 68: v_mad_f32 v19, s6, v35, s7
	if (ex) { precise float r0 = F(s6) * F(v35); precise float r1 = r0 + F(s7); v19 = U(r1); }
	// 69: v_sqrt_f32_e32 v28, v28
	if (ex) { v28 = U(sqrt(flush(F(v28)))); }
	// 70: v_mad_f32 v14, v10, v18, v9
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v9); v14 = U(r1); }
	// 71: v_mad_f32 v18, s10, v35, s11
	if (ex) { precise float r0 = F(s10) * F(v35); precise float r1 = r0 + F(s11); v18 = U(r1); }
	// 72: v_mac_f32_e32 v19, s5, v13
	if (ex) { precise float r0 = F(s5) * F(v13); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 73: v_mul_f32_e32 v23, v28, v21
	if (ex) { float r0 = esc_fmul(F(v28), F(v21)); v23 = U(r0); }
	// 74: v_mul_f32_e32 v22, v28, v15
	if (ex) { float r0 = esc_fmul(F(v28), F(v15)); v22 = U(r0); }
	// 75: v_mul_f32_e32 v21, v28, v16
	if (ex) { float r0 = esc_fmul(F(v28), F(v16)); v21 = U(r0); }
	// 76: v_mad_f32 v15, s0, v14, v29
	if (ex) { precise float r0 = F(s0) * F(v14); precise float r1 = r0 + F(v29); v15 = U(r1); }
	// 77: v_mad_f32 v16, s12, v14, v30
	if (ex) { precise float r0 = F(s12) * F(v14); precise float r1 = r0 + F(v30); v16 = U(r1); }
	// 78: v_mul_f32_e32 v26, -2.0, v23
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v23)); v26 = U(r0); }
	// 79: v_mul_f32_e32 v31, -2.0, v22
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v22)); v31 = U(r0); }
	// 80: v_mul_f32_e32 v30, 2.0, v22
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v22)); v30 = U(r0); }
	// 81: v_mul_f32_e32 v28, 2.0, v21
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v21)); v28 = U(r0); }
	// 82: v_mul_f32_e32 v33, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v33 = U(r0); }
	// 83: v_mul_f32_e32 v27, v20, v31
	if (ex) { float r0 = esc_fmul(F(v20), F(v31)); v27 = U(r0); }
	// 84: v_mul_f32_e32 v9, v20, v26
	if (ex) { float r0 = esc_fmul(F(v20), F(v26)); v9 = U(r0); }
	// 85: v_mul_f32_e32 v34, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v34 = U(r0); }
	// 86: v_mul_f32_e32 v32, v20, v30
	if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v32 = U(r0); }
	// 87: v_mac_f32_e64 v33, v30, -v22
	if (ex) { precise float r0 = F(v30) * (-F(v22)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 88: v_mac_f32_e32 v27, v28, v23
	if (ex) { precise float r0 = F(v28) * F(v23); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 89: v_mul_f32_e32 v29, v22, v31
	if (ex) { float r0 = esc_fmul(F(v22), F(v31)); v29 = U(r0); }
	// 90: v_mac_f32_e64 v34, v31, -v23
	if (ex) { precise float r0 = F(v31) * (-F(v23)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 91: v_mac_f32_e32 v9, v30, v21
	if (ex) { precise float r0 = F(v30) * F(v21); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 92: v_add_f32_e32 v20, 1.0, v33
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v33)); v20 = U(r0); }
	// 93: v_mul_f32_e32 v22, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v22 = U(r0); }
	// 94: v_mad_f32 v28, -v21, v28, v29
	if (ex) { precise float r0 = (-F(v21)) * F(v28); precise float r1 = r0 + F(v29); v28 = U(r1); }
	// 95: v_mul_f32_e32 v31, v2, v27
	if (ex) { float r0 = esc_fmul(F(v2), F(v27)); v31 = U(r0); }
	// 96: v_mad_f32 v26, -v21, v26, v32
	if (ex) { precise float r0 = (-F(v21)) * F(v26); precise float r1 = r0 + F(v32); v26 = U(r1); }
	// 97: v_mul_f32_e32 v32, v12, v20
	if (ex) { float r0 = esc_fmul(F(v12), F(v20)); v32 = U(r0); }
	// 98: v_mul_f32_e32 v33, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v33 = U(r0); }
	// 99: v_mac_f32_e32 v22, v34, v11
	if (ex) { precise float r0 = F(v34) * F(v11); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 100: v_add_f32_e32 v28, 1.0, v28
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v28)); v28 = U(r0); }
	// 101: v_mad_f32 v23, s9, v13, v18
	if (ex) { precise float r0 = F(s9) * F(v13); precise float r1 = r0 + F(v18); v23 = U(r1); }
	// 102: v_mad_f32 v21, v11, v9, v32
	if (ex) { precise float r0 = F(v11) * F(v9); precise float r1 = r0 + F(v32); v21 = U(r1); }
	// 103: v_mac_f32_e32 v33, v9, v7
	if (ex) { precise float r0 = F(v9) * F(v7); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 104: v_mul_f32_e32 v30, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v30 = U(r0); }
	// 105: v_mad_f32 v18, v10, v28, v22
	if (ex) { precise float r0 = F(v10) * F(v28); precise float r1 = r0 + F(v22); v18 = U(r1); }
	// 106: v_mad_f32 v22, s4, v14, v19
	if (ex) { precise float r0 = F(s4) * F(v14); precise float r1 = r0 + F(v19); v22 = U(r1); }
	// 107: v_mac_f32_e32 v21, v26, v10
	if (ex) { precise float r0 = F(v26) * F(v10); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 108: v_mad_f32 v27, v6, v26, v33
	if (ex) { precise float r0 = F(v6) * F(v26); precise float r1 = r0 + F(v33); v27 = U(r1); }
	// 109: v_mac_f32_e32 v30, v34, v7
	if (ex) { precise float r0 = F(v34) * F(v7); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 110: v_mad_f32 v34, v1, v34, v31
	if (ex) { precise float r0 = F(v1) * F(v34); precise float r1 = r0 + F(v31); v34 = U(r1); }
	// 111: v_mul_f32_e32 v31, v2, v20
	if (ex) { float r0 = esc_fmul(F(v2), F(v20)); v31 = U(r0); }
	// 112: v_mad_f32 v19, v35, s50, s51
	if (ex) { precise float r0 = F(v35) * F(s50); precise float r1 = r0 + F(s51); v19 = U(r1); }
	// 113: v_mad_f32 v32, v35, s30, s31
	if (ex) { precise float r0 = F(v35) * F(s30); precise float r1 = r0 + F(s31); v32 = U(r1); }
	// 114: v_mad_f32 v20, v6, v28, v30
	if (ex) { precise float r0 = F(v6) * F(v28); precise float r1 = r0 + F(v30); v20 = U(r1); }
	// 115: v_mul_f32_e32 v30, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v30 = U(r0); }
	// 116: v_mac_f32_e32 v31, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 117: v_mad_f32 v9, v35, s26, s27
	if (ex) { precise float r0 = F(v35) * F(s26); precise float r1 = r0 + F(s27); v9 = U(r1); }
	// 118: v_mac_f32_e32 v34, v28, v0
	if (ex) { precise float r0 = F(v28) * F(v0); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 119: v_mul_f32_e32 v28, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v28 = U(r0); }
	// 120: v_mac_f32_e32 v30, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 121: v_mad_f32 v26, v0, v26, v31
	if (ex) { precise float r0 = F(v0) * F(v26); precise float r1 = r0 + F(v31); v26 = U(r1); }
	// 122: v_mac_f32_e32 v9, s25, v13
	if (ex) { precise float r0 = F(s25) * F(v13); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 123: v_mad_f32 v29, v16, s34, v15
	if (ex) { precise float r0 = F(v16) * F(s34); precise float r1 = r0 + F(v15); v29 = U(r1); }
	// 124: v_mac_f32_e32 v28, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 125: v_mac_f32_e32 v30, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 126: v_mad_f32 v31, v16, s35, v22
	if (ex) { precise float r0 = F(v16) * F(s35); precise float r1 = r0 + F(v22); v31 = U(r1); }
	// 127: v_mad_f32 v22, s24, v14, v9
	if (ex) { precise float r0 = F(s24) * F(v14); precise float r1 = r0 + F(v9); v22 = U(r1); }
	// 128: v_mac_f32_e32 v19, s49, v13
	if (ex) { precise float r0 = F(s49) * F(v13); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 129: v_mac_f32_e32 v28, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 130: v_rsq_f32_e32 v30, v30
	if (ex) { v30 = U(inversesqrt(flush(F(v30)))); }
	// 131: v_mac_f32_e32 v32, s29, v13
	if (ex) { precise float r0 = F(s29) * F(v13); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 132: v_mad_f32 v9, s48, v14, v19
	if (ex) { precise float r0 = F(s48) * F(v14); precise float r1 = r0 + F(v19); v9 = U(r1); }
	// 133: v_rsq_f32_e32 v28, v28
	if (ex) { v28 = U(inversesqrt(flush(F(v28)))); }
	// 134: v_mul_f32_e32 v33, v30, v34
	if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v33 = U(r0); }
	// 135: v_mad_f32 v34, s8, v14, v23
	if (ex) { precise float r0 = F(s8) * F(v14); precise float r1 = r0 + F(v23); v34 = U(r1); }
	// 136: v_mul_f32_e32 v18, v30, v18
	if (ex) { float r0 = esc_fmul(F(v30), F(v18)); v18 = U(r0); }
	// 137: v_mul_f32_e32 v30, v30, v20
	if (ex) { float r0 = esc_fmul(F(v30), F(v20)); v30 = U(r0); }
	// 138: v_mul_f32_e32 v23, v28, v21
	if (ex) { float r0 = esc_fmul(F(v28), F(v21)); v23 = U(r0); }
	// 139: v_mul_f32_e32 v26, v28, v26
	if (ex) { float r0 = esc_fmul(F(v28), F(v26)); v26 = U(r0); }
	// 140: v_mul_f32_e32 v21, v28, v27
	if (ex) { float r0 = esc_fmul(F(v28), F(v27)); v21 = U(r0); }
	// 141: v_cvt_pkrtz_f16_f32_e64 v15, v33, 0
	if (ex) { v15 = pkrtz(F(v33), F(0x00000000u)); }
	pos = vec4(F(v29), F(v31), F(v34), F(v16)); // 142: exp pos0 v29, v31, v34, v16 done
	// 143: v_subrev_f32_e32 v27, vcc_lo, v35
	if (ex) { float r0 = esc_fsub(F(v35), F(s106)); v27 = U(r0); }
	// 144: v_subrev_f32_e32 v20, s32, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s32)); v20 = U(r0); }
	// 145: v_subrev_f32_e32 v28, s33, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s33)); v28 = U(r0); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 146: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 147: v_mac_f32_e32 v32, s28, v14
	if (ex) { precise float r0 = F(s28) * F(v14); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 148: v_cvt_pkrtz_f16_f32_e32 v13, v21, v26
	if (ex) { v13 = pkrtz(F(v21), F(v26)); }
	// 149: v_cvt_pkrtz_f16_f32_e32 v14, v18, v30
	if (ex) { v14 = pkrtz(F(v18), F(v30)); }
	// 151: v_cvt_pkrtz_f16_f32_e32 v25, v25, v23
	if (ex) { v25 = pkrtz(F(v25), F(v23)); }
	// 152: v_cvt_pkrtz_f16_f32_e32 v17, v27, v24
	if (ex) { v17 = pkrtz(F(v27), F(v24)); }
	// 153: v_cvt_pkrtz_f16_f32_e32 v18, v20, v28
	if (ex) { v18 = pkrtz(F(v20), F(v28)); }
	// 154: v_cndmask_b32_sdwa v19, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 155: v_mad_f32 v20, s34, v9, v22
	if (ex) { precise float r0 = F(s34) * F(v9); precise float r1 = r0 + F(v22); v20 = U(r1); }
	// 156: v_mac_f32_e32 v32, s35, v9
	if (ex) { precise float r0 = F(s35) * F(v9); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 158: v_mad_f32 v22, 2.0, v3, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v3); precise float r1 = r0 + F(0xbf800000u); v22 = U(r1); }
	// 159: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 160: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 161: v_mul_f32_e32 v3, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v3 = U(r0); }
	// 162: v_mac_f32_e32 v3, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 163: v_mac_f32_e32 v3, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 164: v_sub_f32_e32 v23, 2.0, v3
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v3)); v23 = U(r0); }
	// 165: v_sub_f32_e32 v3, 1.0, v3
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v3)); v3 = U(r0); }
	// 166: v_sqrt_f32_e32 v23, v23
	if (ex) { v23 = U(sqrt(flush(F(v23)))); }
	// 167: v_mul_f32_e32 v24, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v24 = U(r0); }
	// 168: v_mul_f32_e32 v4, v23, v4
	if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v4 = U(r0); }
	// 169: v_mul_f32_e32 v5, v23, v5
	if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v5 = U(r0); }
	// 170: v_mul_f32_e32 v22, -2.0, v24
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v24)); v22 = U(r0); }
	// 171: v_mul_f32_e32 v23, 2.0, v4
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v4)); v23 = U(r0); }
	// 172: v_mul_f32_e32 v26, v24, v22
	if (ex) { float r0 = esc_fmul(F(v24), F(v22)); v26 = U(r0); }
	// 173: v_mul_f32_e32 v21, v3, v22
	if (ex) { float r0 = esc_fmul(F(v3), F(v22)); v21 = U(r0); }
	// 174: v_mul_f32_e32 v24, v3, v23
	if (ex) { float r0 = esc_fmul(F(v3), F(v23)); v24 = U(r0); }
	// 175: v_mac_f32_e64 v26, v23, -v4
	if (ex) { precise float r0 = F(v23) * (-F(v4)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 176: v_mac_f32_e32 v21, v23, v5
	if (ex) { precise float r0 = F(v23) * F(v5); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 177: v_mac_f32_e64 v24, v22, -v5
	if (ex) { precise float r0 = F(v22) * (-F(v5)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 178: v_add_f32_e32 v5, 1.0, v26
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v26)); v5 = U(r0); }
	// 179: v_mul_f32_e32 v4, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v4 = U(r0); }
	// 180: v_mul_f32_e32 v8, v8, v5
	if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v8 = U(r0); }
	// 181: v_mul_f32_e32 v3, v2, v5
	if (ex) { float r0 = esc_fmul(F(v2), F(v5)); v3 = U(r0); }
	// 182: v_mac_f32_e32 v4, v21, v11
	if (ex) { precise float r0 = F(v21) * F(v11); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 183: v_mac_f32_e32 v8, v21, v7
	if (ex) { precise float r0 = F(v21) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 184: v_mac_f32_e32 v3, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 185: v_mac_f32_e32 v4, v24, v10
	if (ex) { precise float r0 = F(v24) * F(v10); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 186: v_mac_f32_e32 v8, v24, v6
	if (ex) { precise float r0 = F(v24) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 187: v_mad_f32 v0, v0, v24, v3
	if (ex) { precise float r0 = F(v0) * F(v24); precise float r1 = r0 + F(v3); v0 = U(r1); }
	// 188: v_mul_f32_e32 v3, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v3 = U(r0); }
	// 189: v_mac_f32_e32 v3, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 190: v_mac_f32_e32 v3, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 191: v_rsq_f32_e32 v3, v3
	if (ex) { v3 = U(inversesqrt(flush(F(v3)))); }
	// 192: v_mul_f32_e32 v1, v3, v4
	if (ex) { float r0 = esc_fmul(F(v3), F(v4)); v1 = U(r0); }
	// 193: v_mul_f32_e32 v2, v3, v8
	if (ex) { float r0 = esc_fmul(F(v3), F(v8)); v2 = U(r0); }
	// 194: v_mul_f32_e32 v0, v3, v0
	if (ex) { float r0 = esc_fmul(F(v3), F(v0)); v0 = U(r0); }
	// 195: v_mad_f32 v1, 0.5, v1, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 196: v_mad_f32 v2, 0.5, v2, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 197: v_mad_f32 v3, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 198: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 199: v_mul_f32_e32 v0, 0x437f0000, v2
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v2)); v0 = U(r0); }
	// 200: v_mul_f32_e32 v2, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v2 = U(r0); }
	// 201: v_cvt_pk_u8_f32 v1, v1, 2, v15
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000002u, v15); }
	// 202: v_cvt_pk_u8_f32 v2, v2, 0, 0
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000000u, 0x00000000u); }
	// 203: v_cvt_pk_u8_f32 v0, v0, 3, v1
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v1); }
	par[0] = uvec4(v20, v32, v9, 0u); // 204: exp param0 v20, v32, v9, off
	par[1] = uvec4(v19, v18, v17, v25); // 205: exp param1 v19, v18, v17, v25
	par[2] = uvec4(v13, v14, v0, v2); // 206: exp param2 v13, v14, v0, v2
}
