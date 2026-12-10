// GENERADO por tools/rn/escena/gen.py desde 3d54893fd90d18ee (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(80);
	// 14: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v4 = (((s10 >> 0u) & 0xffffu) + v8); }
	m12 = ex; // 16: s_mov_b64 s[12:13], exec
	// 20: buffer_load_dword v0, v4, s[0:3], 0 idxen offset:96
	if (ex) v0 = ubo(58);
	// 22: v_and_b32_e32 v1, 6, v0
	if (ex) { v1 = (0x00000006u & v0); }
	ex = ex && (0x00000004u != v1); // 23: v_cmpx_ne_u32_e32 4, v1
	// 24: v_and_b32_e32 v0, 2, v0
	if (ex) { v0 = (0x00000002u & v0); }
	m106 = ex && (0x00000000u != v0); // 25: v_cmp_ne_u32_e32 vcc, 0, v0
	// 26: v_cndmask_b32_sdwa v23, 1.0, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? 0x00000000u : 0x3f800000u); }
	ex = m12 && !ex; // 27: s_andn2_b64 exec, s[12:13], exec
	s107 = (s10 >> (0x00000010u & 31u)); // 30: s_lshr_b32 vcc_hi, s10, 16
	// 32: s_load_dword vcc_lo, s[4:5], null
	s106 = ubo(0);
	s106 = uint(int(s106) * int(s107)); // 35: s_mul_i32 vcc_lo, vcc_lo, vcc_hi
	// 36: v_add_nc_u32_e32 v0, vcc_lo, v5
	if (ex) { v0 = (s106 + v5); }
	// 37: buffer_load_format_x v23, v0, s[4:7], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(60, v0, 0u); v23 = t[0]; }
	ex = m12; // 39: s_mov_b64 exec, s[12:13]
	// 40: buffer_load_dwordx4 v[0:3], v4, s[0:3], 0 idxen offset:32
	if (ex) v0 = ubo(42);
	if (ex) v1 = ubo(43);
	if (ex) v2 = ubo(44);
	if (ex) v3 = ubo(45);
	// 41: buffer_load_dwordx4 v[10:13], v4, s[0:3], 0 idxen
	if (ex) v10 = ubo(34);
	if (ex) v11 = ubo(35);
	if (ex) v12 = ubo(36);
	if (ex) v13 = ubo(37);
	// 42: buffer_load_dwordx4 v[6:9], v4, s[0:3], 0 idxen offset:16
	if (ex) v6 = ubo(38);
	if (ex) v7 = ubo(39);
	if (ex) v8 = ubo(40);
	if (ex) v9 = ubo(41);
	// 48: s_load_dwordx16 s[0:15], s[26:27], 0xc0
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
	// 49: s_load_dwordx8 s[16:23], s[26:27], 0x140
	s16 = ubo(17);
	s17 = ubo(18);
	s18 = ubo(19);
	s19 = ubo(20);
	s20 = ubo(21);
	s21 = ubo(22);
	s22 = ubo(23);
	s23 = ubo(24);
	// 50: s_load_dwordx4 s[44:47], s[26:27], 0x170
	s44 = ubo(25);
	s45 = ubo(26);
	s46 = ubo(27);
	s47 = ubo(28);
	// 51: s_load_dwordx2 s[24:25], s[26:27], 0x1c0
	s24 = ubo(29);
	s25 = ubo(30);
	// 52: s_load_dwordx2 s[48:49], s[26:27], 0x2d0
	s48 = ubo(31);
	s49 = ubo(32);
	// 53: s_load_dword s26, s[26:27], 0x2d8
	s26 = ubo(33);
	// 55: buffer_load_format_xyzw v[14:17], v5, s[28:31], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 56: buffer_load_format_xyz v[18:20], v5, s[32:35], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 57: buffer_load_format_xy v[21:22], v5, s[36:39], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v21 = t[0]; v22 = t[1]; }
	// 58: buffer_load_format_xy v[4:5], v5, s[40:43], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 60: v_mad_f32 v24, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v24 = U(r1); }
	// 61: v_mad_f32 v25, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v25 = U(r1); }
	// 62: v_mad_f32 v26, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 64: v_mad_f32 v14, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v14 = U(r1); }
	// 65: v_mac_f32_e32 v9, v20, v8
	if (ex) { precise float r0 = F(v20) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 66: v_mul_f32_e32 v16, v24, v24
	if (ex) { float r0 = esc_fmul(F(v24), F(v24)); v16 = U(r0); }
	// 67: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 68: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 69: v_mad_f32 v15, v1, v19, v14
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v14); v15 = U(r1); }
	// 70: v_mad_f32 v35, v7, v19, v9
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v9); v35 = U(r1); }
	// 71: v_mac_f32_e32 v16, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 72: v_mad_f32 v14, v11, v19, v13
	if (ex) { precise float r0 = F(v11) * F(v19); precise float r1 = r0 + F(v13); v14 = U(r1); }
	// 74: v_cvt_pkrtz_f16_f32_e32 v3, v21, v22
	if (ex) { v3 = pkrtz(F(v21), F(v22)); }
	// 75: v_mac_f32_e32 v15, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 76: v_mac_f32_e32 v35, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 77: v_mac_f32_e32 v16, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 78: v_mac_f32_e32 v14, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 79: v_cndmask_b32_sdwa v9, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 80: v_mad_f32 v17, s2, v15, s3
	if (ex) { precise float r0 = F(s2) * F(v15); precise float r1 = r0 + F(s3); v17 = U(r1); }
	// 81: v_mad_f32 v13, s14, v15, s15
	if (ex) { precise float r0 = F(s14) * F(v15); precise float r1 = r0 + F(s15); v13 = U(r1); }
	// 82: v_sub_f32_e32 v18, 2.0, v16
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v16)); v18 = U(r0); }
	// 83: v_sub_f32_e32 v22, 1.0, v16
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v16)); v22 = U(r0); }
	// 84: v_mad_f32 v20, s6, v15, s7
	if (ex) { precise float r0 = F(s6) * F(v15); precise float r1 = r0 + F(s7); v20 = U(r1); }
	// 85: v_mad_f32 v16, s10, v15, s11
	if (ex) { precise float r0 = F(s10) * F(v15); precise float r1 = r0 + F(s11); v16 = U(r1); }
	// 86: v_mac_f32_e32 v17, s1, v35
	if (ex) { precise float r0 = F(s1) * F(v35); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 87: v_sqrt_f32_e32 v19, v18
	if (ex) { v19 = U(sqrt(flush(F(v18)))); }
	// 88: v_mac_f32_e32 v13, s13, v35
	if (ex) { precise float r0 = F(s13) * F(v35); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 89: v_mac_f32_e32 v20, s5, v35
	if (ex) { precise float r0 = F(s5) * F(v35); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 90: v_mac_f32_e32 v16, s9, v35
	if (ex) { precise float r0 = F(s9) * F(v35); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 91: v_mac_f32_e32 v17, s0, v14
	if (ex) { precise float r0 = F(s0) * F(v14); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 92: v_mul_f32_e32 v27, v19, v24
	if (ex) { float r0 = esc_fmul(F(v19), F(v24)); v27 = U(r0); }
	// 93: v_mul_f32_e32 v21, v19, v25
	if (ex) { float r0 = esc_fmul(F(v19), F(v25)); v21 = U(r0); }
	// 94: v_mul_f32_e32 v25, v19, v26
	if (ex) { float r0 = esc_fmul(F(v19), F(v26)); v25 = U(r0); }
	// 95: v_mac_f32_e32 v13, s12, v14
	if (ex) { precise float r0 = F(s12) * F(v14); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 96: v_mac_f32_e32 v20, s4, v14
	if (ex) { precise float r0 = F(s4) * F(v14); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 97: v_mul_f32_e32 v26, -2.0, v27
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v27)); v26 = U(r0); }
	// 98: v_mul_f32_e32 v32, 2.0, v21
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v21)); v32 = U(r0); }
	// 99: v_mul_f32_e32 v30, -2.0, v21
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v21)); v30 = U(r0); }
	// 100: v_mul_f32_e32 v28, 2.0, v25
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v25)); v28 = U(r0); }
	// 101: v_mad_f32 v31, v15, s46, s47
	if (ex) { precise float r0 = F(v15) * F(s46); precise float r1 = r0 + F(s47); v31 = U(r1); }
	// 102: v_mul_f32_e32 v33, v27, v26
	if (ex) { float r0 = esc_fmul(F(v27), F(v26)); v33 = U(r0); }
	// 103: v_mul_f32_e32 v19, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v19 = U(r0); }
	// 104: v_mul_f32_e32 v24, v22, v30
	if (ex) { float r0 = esc_fmul(F(v22), F(v30)); v24 = U(r0); }
	// 105: v_mul_f32_e32 v34, v22, v28
	if (ex) { float r0 = esc_fmul(F(v22), F(v28)); v34 = U(r0); }
	// 106: v_mul_f32_e32 v29, v21, v30
	if (ex) { float r0 = esc_fmul(F(v21), F(v30)); v29 = U(r0); }
	// 107: v_mac_f32_e64 v33, v32, -v21
	if (ex) { precise float r0 = F(v32) * (-F(v21)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 108: v_mac_f32_e32 v19, v32, v25
	if (ex) { precise float r0 = F(v32) * F(v25); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 109: v_mac_f32_e32 v24, v28, v27
	if (ex) { precise float r0 = F(v28) * F(v27); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 110: v_mul_f32_e32 v32, v22, v32
	if (ex) { float r0 = esc_fmul(F(v22), F(v32)); v32 = U(r0); }
	// 111: v_mad_f32 v28, -v25, v28, v29
	if (ex) { precise float r0 = (-F(v25)) * F(v28); precise float r1 = r0 + F(v29); v28 = U(r1); }
	// 112: v_mac_f32_e64 v34, v30, -v27
	if (ex) { precise float r0 = F(v30) * (-F(v27)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 113: v_add_f32_e32 v27, 1.0, v33
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v33)); v27 = U(r0); }
	// 114: v_mul_f32_e32 v21, v12, v24
	if (ex) { float r0 = esc_fmul(F(v12), F(v24)); v21 = U(r0); }
	// 115: v_mac_f32_e64 v32, v26, -v25
	if (ex) { precise float r0 = F(v26) * (-F(v25)); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 116: v_mul_f32_e32 v25, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v25 = U(r0); }
	// 117: v_mul_f32_e32 v24, v2, v24
	if (ex) { float r0 = esc_fmul(F(v2), F(v24)); v24 = U(r0); }
	// 118: v_mul_f32_e32 v22, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v22 = U(r0); }
	// 119: v_mul_f32_e32 v8, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v8 = U(r0); }
	// 120: v_add_f32_e32 v12, 1.0, v28
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v28)); v12 = U(r0); }
	// 121: v_mac_f32_e32 v21, v34, v11
	if (ex) { precise float r0 = F(v34) * F(v11); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 122: v_mul_f32_e32 v26, v2, v27
	if (ex) { float r0 = esc_fmul(F(v2), F(v27)); v26 = U(r0); }
	// 123: v_mac_f32_e32 v22, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 124: v_mac_f32_e32 v8, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 125: v_mac_f32_e32 v25, v34, v7
	if (ex) { precise float r0 = F(v34) * F(v7); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 126: v_mad_f32 v7, v10, v12, v21
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v21); v7 = U(r1); }
	// 127: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 128: v_mad_f32 v2, v10, v32, v22
	if (ex) { precise float r0 = F(v10) * F(v32); precise float r1 = r0 + F(v22); v2 = U(r1); }
	// 129: v_mac_f32_e32 v8, v32, v6
	if (ex) { precise float r0 = F(v32) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 130: v_mac_f32_e32 v25, v12, v6
	if (ex) { precise float r0 = F(v12) * F(v6); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 131: v_mul_f32_e32 v10, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v10 = U(r0); }
	// 132: v_mac_f32_e32 v24, v34, v1
	if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 133: v_mul_f32_e32 v21, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v21 = U(r0); }
	// 134: v_mac_f32_e32 v26, v32, v0
	if (ex) { precise float r0 = F(v32) * F(v0); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 135: v_mad_f32 v11, v15, s18, s19
	if (ex) { precise float r0 = F(v15) * F(s18); precise float r1 = r0 + F(s19); v11 = U(r1); }
	// 136: v_mad_f32 v6, v25, v25, v10
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v10); v6 = U(r1); }
	// 137: v_mad_f32 v0, v0, v12, v24
	if (ex) { precise float r0 = F(v0) * F(v12); precise float r1 = r0 + F(v24); v0 = U(r1); }
	// 138: v_mad_f32 v1, v8, v8, v21
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v21); v1 = U(r1); }
	// 139: v_mad_f32 v12, v15, s22, s23
	if (ex) { precise float r0 = F(v15) * F(s22); precise float r1 = r0 + F(s23); v12 = U(r1); }
	// 140: v_mac_f32_e32 v17, s24, v13
	if (ex) { precise float r0 = F(s24) * F(v13); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 141: v_mac_f32_e32 v20, s25, v13
	if (ex) { precise float r0 = F(s25) * F(v13); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 142: v_mac_f32_e32 v6, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 143: v_mac_f32_e32 v1, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 144: v_mac_f32_e32 v16, s8, v14
	if (ex) { precise float r0 = F(s8) * F(v14); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 145: v_mad_f32 v10, v35, s17, v11
	if (ex) { precise float r0 = F(v35) * F(s17); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 146: v_mad_f32 v11, v35, s21, v12
	if (ex) { precise float r0 = F(v35) * F(s21); precise float r1 = r0 + F(v12); v11 = U(r1); }
	// 147: v_rsq_f32_e32 v19, v6
	if (ex) { v19 = U(inversesqrt(flush(F(v6)))); }
	// 148: v_rsq_f32_e32 v18, v1
	if (ex) { v18 = U(inversesqrt(flush(F(v1)))); }
	// 149: v_mac_f32_e32 v31, s45, v35
	if (ex) { precise float r0 = F(s45) * F(v35); precise float r1 = r0 + F(v31); v31 = U(r1); }
	pos = vec4(F(v17), F(v20), F(v16), F(v13)); // 150: exp pos0 v17, v20, v16, v13 done
	// 151: v_subrev_f32_e32 v15, s26, v15
	if (ex) { float r0 = esc_fsub(F(v15), F(s26)); v15 = U(r0); }
	// 152: v_mul_f32_e32 v0, v19, v0
	if (ex) { float r0 = esc_fmul(F(v19), F(v0)); v0 = U(r0); }
	// 153: v_mul_f32_e32 v8, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v8 = U(r0); }
	// 154: v_mul_f32_e32 v1, v18, v26
	if (ex) { float r0 = esc_fmul(F(v18), F(v26)); v1 = U(r0); }
	// 155: v_mul_f32_e32 v7, v19, v7
	if (ex) { float r0 = esc_fmul(F(v19), F(v7)); v7 = U(r0); }
	// 156: v_mul_f32_e32 v12, v19, v25
	if (ex) { float r0 = esc_fmul(F(v19), F(v25)); v12 = U(r0); }
	// 157: v_mul_f32_e32 v2, v18, v2
	if (ex) { float r0 = esc_fmul(F(v18), F(v2)); v2 = U(r0); }
	// 158: v_subrev_f32_e32 v6, s48, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s48)); v6 = U(r0); }
	// 159: v_subrev_f32_e32 v18, s49, v35
	if (ex) { float r0 = esc_fsub(F(v35), F(s49)); v18 = U(r0); }
	// 160: v_mac_f32_e32 v31, s44, v14
	if (ex) { precise float r0 = F(s44) * F(v14); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 161: v_mac_f32_e32 v10, s16, v14
	if (ex) { precise float r0 = F(s16) * F(v14); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 162: v_mac_f32_e32 v11, s20, v14
	if (ex) { precise float r0 = F(s20) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 163: v_cvt_pkrtz_f16_f32_e32 v1, v8, v1
	if (ex) { v1 = pkrtz(F(v8), F(v1)); }
	// 164: v_cvt_pkrtz_f16_f32_e32 v0, v0, v23
	if (ex) { v0 = pkrtz(F(v0), F(v23)); }
	// 165: v_cvt_pkrtz_f16_f32_e32 v7, v7, v12
	if (ex) { v7 = pkrtz(F(v7), F(v12)); }
	// 167: v_cvt_pkrtz_f16_f32_e32 v5, v5, v2
	if (ex) { v5 = pkrtz(F(v5), F(v2)); }
	// 168: v_cvt_pkrtz_f16_f32_e32 v4, v15, v4
	if (ex) { v4 = pkrtz(F(v15), F(v4)); }
	// 169: v_cvt_pkrtz_f16_f32_e32 v6, v6, v18
	if (ex) { v6 = pkrtz(F(v6), F(v18)); }
	// 170: v_mad_f32 v8, s24, v31, v10
	if (ex) { precise float r0 = F(s24) * F(v31); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 171: v_mac_f32_e32 v11, s25, v31
	if (ex) { precise float r0 = F(s25) * F(v31); precise float r1 = r0 + F(v11); v11 = U(r1); }
	par[0] = uvec4(v8, v11, v31, 0u); // 172: exp param0 v8, v11, v31, off
	par[1] = uvec4(v9, v6, v4, v5); // 173: exp param1 v9, v6, v4, v5
	par[2] = uvec4(v1, v7, v0, v3); // 174: exp param2 v1, v7, v0, v3
}
