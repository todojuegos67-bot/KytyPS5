// GENERADO por tools/rn/escena/gen.py desde ef0eaf0af78f902e (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(68);
	// 14: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v4 = (((s10 >> 0u) & 0xffffu) + v8); }
	// 23: s_load_dwordx16 s[0:15], s[34:35], 0xc0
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
	// 24: s_load_dwordx8 s[24:31], s[34:35], 0x140
	s24 = ubo(16);
	s25 = ubo(17);
	s26 = ubo(18);
	s27 = ubo(19);
	s28 = ubo(20);
	s29 = ubo(21);
	s30 = ubo(22);
	s31 = ubo(23);
	// 25: s_load_dwordx4 s[52:55], s[34:35], 0x170
	s52 = ubo(24);
	s53 = ubo(25);
	s54 = ubo(26);
	s55 = ubo(27);
	// 26: s_load_dwordx2 s[32:33], s[34:35], 0x1c0
	s32 = ubo(28);
	s33 = ubo(29);
	// 27: s_load_dwordx2 s[56:57], s[34:35], 0x2d0
	s56 = ubo(30);
	s57 = ubo(31);
	// 28: s_load_dword s34, s[34:35], 0x2d8
	s34 = ubo(32);
	// 30: buffer_load_format_xyzw v[14:17], v5, s[36:39], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(48, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 31: buffer_load_dwordx4 v[0:3], v4, s[40:43], 0 idxen offset:32
	if (ex) v0 = ubo(41);
	if (ex) v1 = ubo(42);
	if (ex) v2 = ubo(43);
	if (ex) v3 = ubo(44);
	// 32: buffer_load_dwordx4 v[6:9], v4, s[40:43], 0 idxen offset:16
	if (ex) v6 = ubo(37);
	if (ex) v7 = ubo(38);
	if (ex) v8 = ubo(39);
	if (ex) v9 = ubo(40);
	// 33: buffer_load_dwordx4 v[10:13], v4, s[40:43], 0 idxen
	if (ex) v10 = ubo(33);
	if (ex) v11 = ubo(34);
	if (ex) v12 = ubo(35);
	if (ex) v13 = ubo(36);
	// 34: buffer_load_format_xyz v[18:20], v5, s[44:47], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(52, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 35: buffer_load_format_xy v[23:24], v5, s[48:51], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(56, v5, 0u); v23 = t[0]; v24 = t[1]; }
	// 36: buffer_load_format_xy v[21:22], v5, s[20:23], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(60, v5, 0u); v21 = t[0]; v22 = t[1]; }
	// 37: buffer_load_format_xy v[4:5], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(64, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 39: v_mad_f32 v25, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v25 = U(r1); }
	// 40: v_mad_f32 v26, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 41: v_mad_f32 v16, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	// 43: v_mad_f32 v15, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v15 = U(r1); }
	// 44: v_mac_f32_e32 v9, v20, v8
	if (ex) { precise float r0 = F(v20) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 45: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 46: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 47: v_mul_f32_e32 v17, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v17 = U(r0); }
	// 48: v_mad_f32 v14, v1, v19, v15
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v15); v14 = U(r1); }
	// 49: v_mad_f32 v15, v7, v19, v9
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v9); v15 = U(r1); }
	// 50: v_mac_f32_e32 v13, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 52: v_cvt_pkrtz_f16_f32_e64 v3, v24, 0
	if (ex) { v3 = pkrtz(F(v24), F(0x00000000u)); }
	// 53: v_mac_f32_e32 v17, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 54: v_mac_f32_e32 v14, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 55: v_mac_f32_e32 v15, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 56: v_mac_f32_e32 v13, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 58: v_cvt_pkrtz_f16_f32_e32 v5, v5, v21
	if (ex) { v5 = pkrtz(F(v5), F(v21)); }
	// 59: v_mad_f32 v19, v16, v16, v17
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v17); v19 = U(r1); }
	// 60: v_mad_f32 v20, s2, v14, s3
	if (ex) { precise float r0 = F(s2) * F(v14); precise float r1 = r0 + F(s3); v20 = U(r1); }
	// 61: v_mad_f32 v28, s14, v14, s15
	if (ex) { precise float r0 = F(s14) * F(v14); precise float r1 = r0 + F(s15); v28 = U(r1); }
	// 62: v_mad_f32 v18, s6, v14, s7
	if (ex) { precise float r0 = F(s6) * F(v14); precise float r1 = r0 + F(s7); v18 = U(r1); }
	// 63: v_cndmask_b32_sdwa v9, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 64: v_sub_f32_e32 v24, 2.0, v19
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v19)); v24 = U(r0); }
	// 65: v_sub_f32_e32 v21, 1.0, v19
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v19)); v21 = U(r0); }
	// 66: v_mac_f32_e32 v28, s13, v15
	if (ex) { precise float r0 = F(s13) * F(v15); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 67: v_mad_f32 v17, s1, v15, v20
	if (ex) { precise float r0 = F(s1) * F(v15); precise float r1 = r0 + F(v20); v17 = U(r1); }
	// 68: v_mad_f32 v19, s10, v14, s11
	if (ex) { precise float r0 = F(s10) * F(v14); precise float r1 = r0 + F(s11); v19 = U(r1); }
	// 69: v_sqrt_f32_e32 v24, v24
	if (ex) { v24 = U(sqrt(flush(F(v24)))); }
	// 70: v_mac_f32_e32 v18, s5, v15
	if (ex) { precise float r0 = F(s5) * F(v15); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 71: v_mac_f32_e32 v17, s0, v13
	if (ex) { precise float r0 = F(s0) * F(v13); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 72: v_mac_f32_e32 v19, s9, v15
	if (ex) { precise float r0 = F(s9) * F(v15); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 73: v_mul_f32_e32 v27, v24, v25
	if (ex) { float r0 = esc_fmul(F(v24), F(v25)); v27 = U(r0); }
	// 74: v_mul_f32_e32 v20, v24, v26
	if (ex) { float r0 = esc_fmul(F(v24), F(v26)); v20 = U(r0); }
	// 75: v_mul_f32_e32 v25, v24, v16
	if (ex) { float r0 = esc_fmul(F(v24), F(v16)); v25 = U(r0); }
	// 76: v_mad_f32 v16, s12, v13, v28
	if (ex) { precise float r0 = F(s12) * F(v13); precise float r1 = r0 + F(v28); v16 = U(r1); }
	// 77: v_mad_f32 v29, s4, v13, v18
	if (ex) { precise float r0 = F(s4) * F(v13); precise float r1 = r0 + F(v18); v29 = U(r1); }
	// 78: v_mul_f32_e32 v26, -2.0, v27
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v27)); v26 = U(r0); }
	// 79: v_mul_f32_e32 v31, 2.0, v20
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v20)); v31 = U(r0); }
	// 80: v_mul_f32_e32 v30, -2.0, v20
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v20)); v30 = U(r0); }
	// 81: v_mul_f32_e32 v28, 2.0, v25
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v25)); v28 = U(r0); }
	// 82: v_mac_f32_e32 v17, s32, v16
	if (ex) { precise float r0 = F(s32) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 83: v_mul_f32_e32 v33, v27, v26
	if (ex) { float r0 = esc_fmul(F(v27), F(v26)); v33 = U(r0); }
	// 84: v_mul_f32_e32 v34, v21, v26
	if (ex) { float r0 = esc_fmul(F(v21), F(v26)); v34 = U(r0); }
	// 85: v_mul_f32_e32 v24, v21, v30
	if (ex) { float r0 = esc_fmul(F(v21), F(v30)); v24 = U(r0); }
	// 86: v_mul_f32_e32 v32, v21, v28
	if (ex) { float r0 = esc_fmul(F(v21), F(v28)); v32 = U(r0); }
	// 87: v_mul_f32_e32 v35, v20, v30
	if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v35 = U(r0); }
	// 88: v_mac_f32_e64 v33, v31, -v20
	if (ex) { precise float r0 = F(v31) * (-F(v20)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 89: v_mul_f32_e32 v21, v21, v31
	if (ex) { float r0 = esc_fmul(F(v21), F(v31)); v21 = U(r0); }
	// 90: v_mac_f32_e32 v24, v28, v27
	if (ex) { precise float r0 = F(v28) * F(v27); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 91: v_mac_f32_e32 v34, v31, v25
	if (ex) { precise float r0 = F(v31) * F(v25); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 92: v_mac_f32_e64 v32, v30, -v27
	if (ex) { precise float r0 = F(v30) * (-F(v27)); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 93: v_add_f32_e32 v27, 1.0, v33
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v33)); v27 = U(r0); }
	// 94: v_mac_f32_e64 v35, v28, -v25
	if (ex) { precise float r0 = F(v28) * (-F(v25)); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 95: v_mul_f32_e32 v20, v12, v24
	if (ex) { float r0 = esc_fmul(F(v12), F(v24)); v20 = U(r0); }
	// 96: v_mul_f32_e32 v28, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v28 = U(r0); }
	// 97: v_mac_f32_e64 v21, v26, -v25
	if (ex) { precise float r0 = F(v26) * (-F(v25)); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 98: v_mul_f32_e32 v25, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v25 = U(r0); }
	// 99: v_mul_f32_e32 v8, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v8 = U(r0); }
	// 100: v_add_f32_e32 v12, 1.0, v35
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v35)); v12 = U(r0); }
	// 101: v_mac_f32_e32 v20, v32, v11
	if (ex) { precise float r0 = F(v32) * F(v11); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 102: v_mul_f32_e32 v26, v2, v27
	if (ex) { float r0 = esc_fmul(F(v2), F(v27)); v26 = U(r0); }
	// 103: v_mac_f32_e32 v25, v34, v11
	if (ex) { precise float r0 = F(v34) * F(v11); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 104: v_mul_f32_e32 v24, v2, v24
	if (ex) { float r0 = esc_fmul(F(v2), F(v24)); v24 = U(r0); }
	// 105: v_mac_f32_e32 v8, v34, v7
	if (ex) { precise float r0 = F(v34) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 106: v_mac_f32_e32 v28, v32, v7
	if (ex) { precise float r0 = F(v32) * F(v7); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 107: v_mad_f32 v7, v10, v12, v20
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v20); v7 = U(r1); }
	// 108: v_mad_f32 v2, v10, v21, v25
	if (ex) { precise float r0 = F(v10) * F(v21); precise float r1 = r0 + F(v25); v2 = U(r1); }
	// 109: v_mad_f32 v10, v1, v32, v24
	if (ex) { precise float r0 = F(v1) * F(v32); precise float r1 = r0 + F(v24); v10 = U(r1); }
	// 110: v_mac_f32_e32 v8, v21, v6
	if (ex) { precise float r0 = F(v21) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 111: v_mac_f32_e32 v26, v34, v1
	if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 112: v_mul_f32_e32 v27, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v27 = U(r0); }
	// 113: v_mac_f32_e32 v28, v12, v6
	if (ex) { precise float r0 = F(v12) * F(v6); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 114: v_mul_f32_e32 v6, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v6 = U(r0); }
	// 115: v_mac_f32_e32 v10, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 116: v_mad_f32 v1, v0, v21, v26
	if (ex) { precise float r0 = F(v0) * F(v21); precise float r1 = r0 + F(v26); v1 = U(r1); }
	// 117: v_mad_f32 v21, v14, s54, s55
	if (ex) { precise float r0 = F(v14) * F(s54); precise float r1 = r0 + F(s55); v21 = U(r1); }
	// 118: v_mac_f32_e32 v27, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 119: v_mac_f32_e32 v6, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 120: v_mad_f32 v11, v14, s26, s27
	if (ex) { precise float r0 = F(v14) * F(s26); precise float r1 = r0 + F(s27); v11 = U(r1); }
	// 121: v_mad_f32 v12, v14, s30, s31
	if (ex) { precise float r0 = F(v14) * F(s30); precise float r1 = r0 + F(s31); v12 = U(r1); }
	// 122: v_mad_f32 v24, s8, v13, v19
	if (ex) { precise float r0 = F(s8) * F(v13); precise float r1 = r0 + F(v19); v24 = U(r1); }
	// 123: v_mac_f32_e32 v27, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 124: v_mac_f32_e32 v6, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 125: v_mac_f32_e32 v29, s33, v16
	if (ex) { precise float r0 = F(s33) * F(v16); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 126: v_mac_f32_e32 v21, s53, v15
	if (ex) { precise float r0 = F(s53) * F(v15); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 127: v_mac_f32_e32 v11, s25, v15
	if (ex) { precise float r0 = F(s25) * F(v15); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 128: v_rsq_f32_e32 v19, v27
	if (ex) { v19 = U(inversesqrt(flush(F(v27)))); }
	// 129: v_rsq_f32_e32 v18, v6
	if (ex) { v18 = U(inversesqrt(flush(F(v6)))); }
	// 130: v_mac_f32_e32 v12, s29, v15
	if (ex) { precise float r0 = F(s29) * F(v15); precise float r1 = r0 + F(v12); v12 = U(r1); }
	pos = vec4(F(v17), F(v29), F(v24), F(v16)); // 131: exp pos0 v17, v29, v24, v16 done
	// 132: v_subrev_f32_e32 v14, s34, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s34)); v14 = U(r0); }
	// 133: v_mul_f32_e32 v10, v19, v10
	if (ex) { float r0 = esc_fmul(F(v19), F(v10)); v10 = U(r0); }
	// 134: v_mul_f32_e32 v8, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v8 = U(r0); }
	// 135: v_mul_f32_e32 v1, v18, v1
	if (ex) { float r0 = esc_fmul(F(v18), F(v1)); v1 = U(r0); }
	// 136: v_mul_f32_e32 v7, v19, v7
	if (ex) { float r0 = esc_fmul(F(v19), F(v7)); v7 = U(r0); }
	// 137: v_mul_f32_e32 v6, v19, v28
	if (ex) { float r0 = esc_fmul(F(v19), F(v28)); v6 = U(r0); }
	// 138: v_mul_f32_e32 v18, v18, v2
	if (ex) { float r0 = esc_fmul(F(v18), F(v2)); v18 = U(r0); }
	// 139: v_subrev_f32_e32 v2, s56, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s56)); v2 = U(r0); }
	// 140: v_subrev_f32_e32 v15, s57, v15
	if (ex) { float r0 = esc_fsub(F(v15), F(s57)); v15 = U(r0); }
	// 141: v_mad_f32 v0, s24, v13, v11
	if (ex) { precise float r0 = F(s24) * F(v13); precise float r1 = r0 + F(v11); v0 = U(r1); }
	// 142: v_mad_f32 v11, s28, v13, v12
	if (ex) { precise float r0 = F(s28) * F(v13); precise float r1 = r0 + F(v12); v11 = U(r1); }
	// 143: v_mac_f32_e32 v21, s52, v13
	if (ex) { precise float r0 = F(s52) * F(v13); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 144: v_cvt_pkrtz_f16_f32_e32 v1, v8, v1
	if (ex) { v1 = pkrtz(F(v8), F(v1)); }
	// 145: v_cvt_pkrtz_f16_f32_e32 v8, v10, v23
	if (ex) { v8 = pkrtz(F(v10), F(v23)); }
	// 146: v_cvt_pkrtz_f16_f32_e32 v6, v7, v6
	if (ex) { v6 = pkrtz(F(v7), F(v6)); }
	// 147: v_cvt_pkrtz_f16_f32_e32 v7, v22, v18
	if (ex) { v7 = pkrtz(F(v22), F(v18)); }
	// 148: v_cvt_pkrtz_f16_f32_e32 v4, v14, v4
	if (ex) { v4 = pkrtz(F(v14), F(v4)); }
	// 149: v_cvt_pkrtz_f16_f32_e32 v2, v2, v15
	if (ex) { v2 = pkrtz(F(v2), F(v15)); }
	// 150: v_mac_f32_e32 v0, s32, v21
	if (ex) { precise float r0 = F(s32) * F(v21); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 151: v_mac_f32_e32 v11, s33, v21
	if (ex) { precise float r0 = F(s33) * F(v21); precise float r1 = r0 + F(v11); v11 = U(r1); }
	par[0] = uvec4(v0, v11, v21, v9); // 152: exp param0 v0, v11, v21, v9
	par[1] = uvec4(v2, v4, v5, v7); // 153: exp param1 v2, v4, v5, v7
	par[2] = uvec4(v1, v6, v8, v3); // 154: exp param2 v1, v6, v8, v3
}
