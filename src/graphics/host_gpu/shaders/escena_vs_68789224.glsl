// GENERADO por tools/rn/escena/gen.py desde 687892241b441c48 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(76);
	// 14: v_add_nc_u32_sdwa v0, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v0 = (((s10 >> 0u) & 0xffffu) + v8); }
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
	// 25: s_load_dwordx2 s[32:33], s[34:35], 0x1c0
	s32 = ubo(28);
	s33 = ubo(29);
	// 26: s_load_dwordx2 s[52:53], s[34:35], 0x2d0
	s52 = ubo(30);
	s53 = ubo(31);
	// 27: s_load_dword s34, s[34:35], 0x2d8
	s34 = ubo(32);
	// 29: buffer_load_format_xyzw v[26:29], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(60, v5, 0u); v26 = t[0]; v27 = t[1]; v28 = t[2]; v29 = t[3]; }
	// 30: buffer_load_dwordx4 v[6:9], v0, s[36:39], 0 idxen offset:64
	if (ex) v6 = ubo(49);
	if (ex) v7 = ubo(50);
	if (ex) v8 = ubo(51);
	if (ex) v9 = ubo(52);
	// 31: buffer_load_dwordx4 v[22:25], v0, s[36:39], 0 idxen offset:80
	if (ex) v22 = ubo(53);
	if (ex) v23 = ubo(54);
	if (ex) v24 = ubo(55);
	if (ex) v25 = ubo(56);
	// 32: buffer_load_dwordx4 v[10:13], v0, s[36:39], 0 idxen offset:32
	if (ex) v10 = ubo(41);
	if (ex) v11 = ubo(42);
	if (ex) v12 = ubo(43);
	if (ex) v13 = ubo(44);
	// 33: buffer_load_dwordx4 v[18:21], v0, s[36:39], 0 idxen
	if (ex) v18 = ubo(33);
	if (ex) v19 = ubo(34);
	if (ex) v20 = ubo(35);
	if (ex) v21 = ubo(36);
	// 34: buffer_load_dwordx4 v[14:17], v0, s[36:39], 0 idxen offset:16
	if (ex) v14 = ubo(37);
	if (ex) v15 = ubo(38);
	if (ex) v16 = ubo(39);
	if (ex) v17 = ubo(40);
	// 35: buffer_load_dwordx4 v[0:3], v0, s[36:39], 0 idxen offset:48
	if (ex) v0 = ubo(45);
	if (ex) v1 = ubo(46);
	if (ex) v2 = ubo(47);
	if (ex) v3 = ubo(48);
	// 36: buffer_load_format_xyz v[33:35], v5, s[40:43], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v5, 0u); v33 = t[0]; v34 = t[1]; v35 = t[2]; }
	// 37: buffer_load_format_xyz v[30:32], v5, s[20:23], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v30 = t[0]; v31 = t[1]; v32 = t[2]; }
	// 38: buffer_load_format_xy v[4:5], v5, s[44:47], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 40: v_mad_f32 v26, 2.0, v26, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v26); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 41: v_mad_f32 v27, 2.0, v27, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v27); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 42: v_mad_f32 v28, 2.0, v28, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v28); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	m106 = ex && (F(0x3f000000u) < F(v29)); // 43: v_cmp_lt_f32_e32 vcc, 0.5, v29
	// 45: v_mac_f32_e32 v13, v35, v12
	if (ex) { precise float r0 = F(v35) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 46: v_mul_f32_e32 v29, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v29 = U(r0); }
	// 47: v_mac_f32_e32 v17, v35, v16
	if (ex) { precise float r0 = F(v35) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 48: v_mac_f32_e32 v21, v35, v20
	if (ex) { precise float r0 = F(v35) * F(v20); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 50: v_mad_f32 v35, v32, v24, v25
	if (ex) { precise float r0 = F(v32) * F(v24); precise float r1 = r0 + F(v25); v35 = U(r1); }
	// 51: v_mad_f32 v41, v11, v34, v13
	if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v13); v41 = U(r1); }
	// 52: v_mac_f32_e32 v29, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 53: v_mad_f32 v13, v15, v34, v17
	if (ex) { precise float r0 = F(v15) * F(v34); precise float r1 = r0 + F(v17); v13 = U(r1); }
	// 54: v_mad_f32 v17, v19, v34, v21
	if (ex) { precise float r0 = F(v19) * F(v34); precise float r1 = r0 + F(v21); v17 = U(r1); }
	// 55: v_mac_f32_e32 v35, v23, v31
	if (ex) { precise float r0 = F(v23) * F(v31); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 56: v_mac_f32_e32 v41, v33, v10
	if (ex) { precise float r0 = F(v33) * F(v10); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 57: v_mac_f32_e32 v29, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 58: v_mac_f32_e32 v13, v33, v14
	if (ex) { precise float r0 = F(v33) * F(v14); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 59: v_mad_f32 v42, v32, v8, v9
	if (ex) { precise float r0 = F(v32) * F(v8); precise float r1 = r0 + F(v9); v42 = U(r1); }
	// 60: v_mac_f32_e32 v17, v33, v18
	if (ex) { precise float r0 = F(v33) * F(v18); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 61: v_mad_f32 v21, s2, v41, s3
	if (ex) { precise float r0 = F(s2) * F(v41); precise float r1 = r0 + F(s3); v21 = U(r1); }
	// 62: v_sub_f32_e32 v8, 2.0, v29
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v29)); v8 = U(r0); }
	// 63: v_sub_f32_e32 v29, 1.0, v29
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v29)); v29 = U(r0); }
	// 64: v_mad_f32 v23, s14, v41, s15
	if (ex) { precise float r0 = F(s14) * F(v41); precise float r1 = r0 + F(s15); v23 = U(r1); }
	// 65: v_mad_f32 v24, s6, v41, s7
	if (ex) { precise float r0 = F(s6) * F(v41); precise float r1 = r0 + F(s7); v24 = U(r1); }
	// 66: v_mad_f32 v25, s10, v41, s11
	if (ex) { precise float r0 = F(s10) * F(v41); precise float r1 = r0 + F(s11); v25 = U(r1); }
	// 67: v_sqrt_f32_e32 v9, v8
	if (ex) { v9 = U(sqrt(flush(F(v8)))); }
	// 68: v_mac_f32_e32 v21, s1, v13
	if (ex) { precise float r0 = F(s1) * F(v13); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 69: v_mad_f32 v40, s13, v13, v23
	if (ex) { precise float r0 = F(s13) * F(v13); precise float r1 = r0 + F(v23); v40 = U(r1); }
	// 70: v_mad_f32 v43, s5, v13, v24
	if (ex) { precise float r0 = F(s5) * F(v13); precise float r1 = r0 + F(v24); v43 = U(r1); }
	// 71: v_mac_f32_e32 v42, v7, v31
	if (ex) { precise float r0 = F(v7) * F(v31); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 72: v_mul_f32_e32 v26, v9, v26
	if (ex) { float r0 = esc_fmul(F(v9), F(v26)); v26 = U(r0); }
	// 73: v_mul_f32_e32 v27, v9, v27
	if (ex) { float r0 = esc_fmul(F(v9), F(v27)); v27 = U(r0); }
	// 74: v_mul_f32_e32 v28, v9, v28
	if (ex) { float r0 = esc_fmul(F(v9), F(v28)); v28 = U(r0); }
	// 75: v_mad_f32 v9, v30, v22, v35
	if (ex) { precise float r0 = F(v30) * F(v22); precise float r1 = r0 + F(v35); v9 = U(r1); }
	// 76: v_mac_f32_e32 v40, s12, v17
	if (ex) { precise float r0 = F(s12) * F(v17); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 77: v_mul_f32_e32 v33, -2.0, v26
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v26)); v33 = U(r0); }
	// 78: v_mul_f32_e32 v37, 2.0, v27
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v27)); v37 = U(r0); }
	// 79: v_mul_f32_e32 v36, -2.0, v27
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v27)); v36 = U(r0); }
	// 80: v_mul_f32_e32 v35, 2.0, v28
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v28)); v35 = U(r0); }
	// 81: v_mac_f32_e32 v43, s4, v17
	if (ex) { precise float r0 = F(s4) * F(v17); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 82: v_mul_f32_e32 v39, v26, v33
	if (ex) { float r0 = esc_fmul(F(v26), F(v33)); v39 = U(r0); }
	// 83: v_mul_f32_e32 v22, v29, v33
	if (ex) { float r0 = esc_fmul(F(v29), F(v33)); v22 = U(r0); }
	// 84: v_mul_f32_e32 v7, v29, v36
	if (ex) { float r0 = esc_fmul(F(v29), F(v36)); v7 = U(r0); }
	// 85: v_mul_f32_e32 v8, v29, v35
	if (ex) { float r0 = esc_fmul(F(v29), F(v35)); v8 = U(r0); }
	// 86: v_mul_f32_e32 v34, v27, v36
	if (ex) { float r0 = esc_fmul(F(v27), F(v36)); v34 = U(r0); }
	// 87: v_mac_f32_e64 v39, v37, -v27
	if (ex) { precise float r0 = F(v37) * (-F(v27)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 88: v_mul_f32_e32 v38, v29, v37
	if (ex) { float r0 = esc_fmul(F(v29), F(v37)); v38 = U(r0); }
	// 89: v_mac_f32_e32 v7, v35, v26
	if (ex) { precise float r0 = F(v35) * F(v26); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 90: v_mac_f32_e32 v22, v37, v28
	if (ex) { precise float r0 = F(v37) * F(v28); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 91: v_mac_f32_e64 v8, v36, -v26
	if (ex) { precise float r0 = F(v36) * (-F(v26)); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 92: v_add_f32_e32 v29, 1.0, v39
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v39)); v29 = U(r0); }
	// 93: v_mac_f32_e64 v34, v35, -v28
	if (ex) { precise float r0 = F(v35) * (-F(v28)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 94: v_mul_f32_e32 v26, v20, v7
	if (ex) { float r0 = esc_fmul(F(v20), F(v7)); v26 = U(r0); }
	// 95: v_mac_f32_e64 v38, v33, -v28
	if (ex) { precise float r0 = F(v33) * (-F(v28)); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 96: v_mul_f32_e32 v33, v16, v7
	if (ex) { float r0 = esc_fmul(F(v16), F(v7)); v33 = U(r0); }
	// 97: v_mul_f32_e32 v28, v20, v29
	if (ex) { float r0 = esc_fmul(F(v20), F(v29)); v28 = U(r0); }
	// 98: v_mul_f32_e32 v16, v16, v29
	if (ex) { float r0 = esc_fmul(F(v16), F(v29)); v16 = U(r0); }
	// 99: v_add_f32_e32 v20, 1.0, v34
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v34)); v20 = U(r0); }
	// 100: v_mac_f32_e32 v26, v8, v19
	if (ex) { precise float r0 = F(v8) * F(v19); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 101: v_mul_f32_e32 v29, v12, v29
	if (ex) { float r0 = esc_fmul(F(v12), F(v29)); v29 = U(r0); }
	// 102: v_mac_f32_e32 v28, v22, v19
	if (ex) { precise float r0 = F(v22) * F(v19); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 103: v_mul_f32_e32 v7, v12, v7
	if (ex) { float r0 = esc_fmul(F(v12), F(v7)); v7 = U(r0); }
	// 104: v_mac_f32_e32 v16, v22, v15
	if (ex) { precise float r0 = F(v22) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 105: v_mac_f32_e32 v33, v8, v15
	if (ex) { precise float r0 = F(v8) * F(v15); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 106: v_mad_f32 v15, v18, v20, v26
	if (ex) { precise float r0 = F(v18) * F(v20); precise float r1 = r0 + F(v26); v15 = U(r1); }
	// 107: v_mac_f32_e32 v28, v38, v18
	if (ex) { precise float r0 = F(v38) * F(v18); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 108: v_mac_f32_e32 v29, v22, v11
	if (ex) { precise float r0 = F(v22) * F(v11); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 109: v_mac_f32_e32 v16, v38, v14
	if (ex) { precise float r0 = F(v38) * F(v14); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 110: v_mac_f32_e32 v33, v20, v14
	if (ex) { precise float r0 = F(v20) * F(v14); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 111: v_mul_f32_e32 v22, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v22 = U(r0); }
	// 112: v_mul_f32_e32 v19, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v19 = U(r0); }
	// 113: v_mac_f32_e32 v7, v8, v11
	if (ex) { precise float r0 = F(v8) * F(v11); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 114: v_mad_f32 v8, v2, v32, v3
	if (ex) { precise float r0 = F(v2) * F(v32); precise float r1 = r0 + F(v3); v8 = U(r1); }
	// 115: v_mac_f32_e32 v29, v38, v10
	if (ex) { precise float r0 = F(v38) * F(v10); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 116: v_mac_f32_e32 v22, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 117: v_mad_f32 v3, v16, v16, v19
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v19); v3 = U(r1); }
	// 118: v_mad_f32 v2, v10, v20, v7
	if (ex) { precise float r0 = F(v10) * F(v20); precise float r1 = r0 + F(v7); v2 = U(r1); }
	// 119: v_mad_f32 v10, s0, v17, v21
	if (ex) { precise float r0 = F(s0) * F(v17); precise float r1 = r0 + F(v21); v10 = U(r1); }
	// 120: v_mad_f32 v21, s9, v13, v25
	if (ex) { precise float r0 = F(s9) * F(v13); precise float r1 = r0 + F(v25); v21 = U(r1); }
	// 121: v_mad_f32 v19, s50, v9, s51
	if (ex) { precise float r0 = F(s50) * F(v9); precise float r1 = r0 + F(s51); v19 = U(r1); }
	// 122: v_mad_f32 v18, s26, v9, s27
	if (ex) { precise float r0 = F(s26) * F(v9); precise float r1 = r0 + F(s27); v18 = U(r1); }
	// 123: v_mac_f32_e32 v3, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 124: v_mac_f32_e32 v22, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 125: v_mac_f32_e32 v42, v6, v30
	if (ex) { precise float r0 = F(v6) * F(v30); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 126: v_mad_f32 v6, s30, v9, s31
	if (ex) { precise float r0 = F(s30) * F(v9); precise float r1 = r0 + F(s31); v6 = U(r1); }
	// 127: v_mac_f32_e32 v8, v31, v1
	if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 128: v_mac_f32_e32 v10, s32, v40
	if (ex) { precise float r0 = F(s32) * F(v40); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 129: v_mac_f32_e32 v43, s33, v40
	if (ex) { precise float r0 = F(s33) * F(v40); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 130: v_mac_f32_e32 v21, s8, v17
	if (ex) { precise float r0 = F(s8) * F(v17); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 131: v_rsq_f32_e32 v7, v3
	if (ex) { v7 = U(inversesqrt(flush(F(v3)))); }
	// 132: v_rsq_f32_e32 v20, v22
	if (ex) { v20 = U(inversesqrt(flush(F(v22)))); }
	// 133: v_mad_f32 v0, v30, v0, v8
	if (ex) { precise float r0 = F(v30) * F(v0); precise float r1 = r0 + F(v8); v0 = U(r1); }
	// 134: v_mac_f32_e32 v19, s49, v42
	if (ex) { precise float r0 = F(s49) * F(v42); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 135: v_mac_f32_e32 v18, s25, v42
	if (ex) { precise float r0 = F(s25) * F(v42); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 136: v_mac_f32_e32 v6, s29, v42
	if (ex) { precise float r0 = F(s29) * F(v42); precise float r1 = r0 + F(v6); v6 = U(r1); }
	pos = vec4(F(v10), F(v43), F(v21), F(v40)); // 137: exp pos0 v10, v43, v21, v40 done
	// 138: v_mul_f32_e32 v3, v7, v16
	if (ex) { float r0 = esc_fmul(F(v7), F(v16)); v3 = U(r0); }
	// 139: v_mul_f32_e32 v1, v7, v29
	if (ex) { float r0 = esc_fmul(F(v7), F(v29)); v1 = U(r0); }
	// 140: v_mul_f32_e32 v2, v20, v2
	if (ex) { float r0 = esc_fmul(F(v20), F(v2)); v2 = U(r0); }
	// 141: v_mul_f32_e32 v11, v20, v15
	if (ex) { float r0 = esc_fmul(F(v20), F(v15)); v11 = U(r0); }
	// 142: v_mul_f32_e32 v14, v20, v33
	if (ex) { float r0 = esc_fmul(F(v20), F(v33)); v14 = U(r0); }
	// 143: v_mul_f32_e32 v7, v7, v28
	if (ex) { float r0 = esc_fmul(F(v7), F(v28)); v7 = U(r0); }
	// 144: v_subrev_f32_e32 v12, s34, v41
	if (ex) { float r0 = esc_fsub(F(v41), F(s34)); v12 = U(r0); }
	// 145: v_subrev_f32_e32 v8, s52, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s52)); v8 = U(r0); }
	// 146: v_subrev_f32_e32 v13, s53, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s53)); v13 = U(r0); }
	// 147: v_mac_f32_e32 v19, s48, v0
	if (ex) { precise float r0 = F(s48) * F(v0); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 148: v_mac_f32_e32 v18, s24, v0
	if (ex) { precise float r0 = F(s24) * F(v0); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 149: v_mad_f32 v0, s28, v0, v6
	if (ex) { precise float r0 = F(s28) * F(v0); precise float r1 = r0 + F(v6); v0 = U(r1); }
	// 150: v_cvt_pkrtz_f16_f32_e32 v3, v3, v1
	if (ex) { v3 = pkrtz(F(v3), F(v1)); }
	// 151: v_cvt_pkrtz_f16_f32_e64 v2, v2, 0
	if (ex) { v2 = pkrtz(F(v2), F(0x00000000u)); }
	// 152: v_cvt_pkrtz_f16_f32_e32 v6, v11, v14
	if (ex) { v6 = pkrtz(F(v11), F(v14)); }
	// 154: v_cvt_pkrtz_f16_f32_e32 v5, v5, v7
	if (ex) { v5 = pkrtz(F(v5), F(v7)); }
	// 155: v_cvt_pkrtz_f16_f32_e32 v4, v12, v4
	if (ex) { v4 = pkrtz(F(v12), F(v4)); }
	// 156: v_cvt_pkrtz_f16_f32_e32 v7, v8, v13
	if (ex) { v7 = pkrtz(F(v8), F(v13)); }
	// 157: v_cndmask_b32_sdwa v8, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 158: v_mac_f32_e32 v18, s32, v19
	if (ex) { precise float r0 = F(s32) * F(v19); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 159: v_mac_f32_e32 v0, s33, v19
	if (ex) { precise float r0 = F(s33) * F(v19); precise float r1 = r0 + F(v0); v0 = U(r1); }
	par[0] = uvec4(v18, v0, v19, 0u); // 160: exp param0 v18, v0, v19, off
	par[1] = uvec4(v8, v7, v4, v5); // 161: exp param1 v8, v7, v4, v5
	par[2] = uvec4(v3, v6, v2, 0u); // 162: exp param2 v3, v6, v2, off
}
