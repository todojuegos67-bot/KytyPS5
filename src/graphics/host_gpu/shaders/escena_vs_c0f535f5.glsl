// GENERADO por tools/rn/escena/gen.py desde c0f535f576d4d500 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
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
	// 21: s_load_dwordx8 s[32:39], s[42:43], 0x140
	s32 = ubo(0);
	s33 = ubo(1);
	s34 = ubo(2);
	s35 = ubo(3);
	s36 = ubo(4);
	s37 = ubo(5);
	s38 = ubo(6);
	s39 = ubo(7);
	// 23: s_load_dwordx2 s[40:41], s[42:43], 0x2d0
	s40 = ubo(8);
	s41 = ubo(9);
	// 24: s_load_dwordx16 s[0:15], s[42:43], 0xc0
	s0 = ubo(10);
	s1 = ubo(11);
	s2 = ubo(12);
	s3 = ubo(13);
	s4 = ubo(14);
	s5 = ubo(15);
	s6 = ubo(16);
	s7 = ubo(17);
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	s11 = ubo(21);
	s12 = ubo(22);
	s13 = ubo(23);
	s14 = ubo(24);
	s15 = ubo(25);
	// 25: s_load_dwordx4 s[52:55], s[42:43], 0x170
	s52 = ubo(26);
	s53 = ubo(27);
	s54 = ubo(28);
	s55 = ubo(29);
	// 26: s_load_dword vcc_lo, s[42:43], 0x2d8
	s106 = ubo(30);
	// 27: s_load_dwordx2 s[42:43], s[42:43], 0x1c0
	s42 = ubo(31);
	s43 = ubo(32);
	// 29: buffer_load_format_xyz v[36:38], v5, s[20:23], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(60, v5, 0u); v36 = t[0]; v37 = t[1]; v38 = t[2]; }
	// 30: buffer_load_format_xyzw v[14:17], v5, s[24:27], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 31: buffer_load_dwordx4 v[0:3], v4, s[44:47], 0 idxen offset:32
	if (ex) v0 = ubo(41);
	if (ex) v1 = ubo(42);
	if (ex) v2 = ubo(43);
	if (ex) v3 = ubo(44);
	// 32: buffer_load_dwordx4 v[26:29], v4, s[44:47], 0 idxen offset:80
	if (ex) v26 = ubo(53);
	if (ex) v27 = ubo(54);
	if (ex) v28 = ubo(55);
	if (ex) v29 = ubo(56);
	// 33: buffer_load_dwordx4 v[6:9], v4, s[44:47], 0 idxen
	if (ex) v6 = ubo(33);
	if (ex) v7 = ubo(34);
	if (ex) v8 = ubo(35);
	if (ex) v9 = ubo(36);
	// 34: buffer_load_dwordx4 v[22:25], v4, s[44:47], 0 idxen offset:64
	if (ex) v22 = ubo(49);
	if (ex) v23 = ubo(50);
	if (ex) v24 = ubo(51);
	if (ex) v25 = ubo(52);
	// 35: buffer_load_dwordx4 v[18:21], v4, s[44:47], 0 idxen offset:48
	if (ex) v18 = ubo(45);
	if (ex) v19 = ubo(46);
	if (ex) v20 = ubo(47);
	if (ex) v21 = ubo(48);
	// 36: buffer_load_dwordx4 v[10:13], v4, s[44:47], 0 idxen offset:16
	if (ex) v10 = ubo(37);
	if (ex) v11 = ubo(38);
	if (ex) v12 = ubo(39);
	if (ex) v13 = ubo(40);
	// 37: buffer_load_format_xyz v[30:32], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v30 = t[0]; v31 = t[1]; v32 = t[2]; }
	// 38: buffer_load_format_xyz v[33:35], v5, s[28:31], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v33 = t[0]; v34 = t[1]; v35 = t[2]; }
	// 39: buffer_load_format_xy v[39:40], v5, s[48:51], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v5, 0u); v39 = t[0]; v40 = t[1]; }
	// 41: v_mul_f32_e32 v4, 0x437f0000, v36
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v36)); v4 = U(r0); }
	// 42: v_mul_f32_e32 v36, 0x437f0000, v37
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v37)); v36 = U(r0); }
	// 43: v_mul_f32_e32 v38, 0x437f0000, v38
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v38)); v38 = U(r0); }
	// 45: v_mac_f32_e32 v3, v32, v2
	if (ex) { precise float r0 = F(v32) * F(v2); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 46: v_mad_f32 v15, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v15 = U(r1); }
	// 47: v_cvt_u32_f32_e32 v5, v4
	if (ex) { v5 = cvt_u32(F(v4)); }
	// 48: v_cvt_u32_f32_e32 v37, v36
	if (ex) { v37 = cvt_u32(F(v36)); }
	// 49: v_cvt_u32_f32_e32 v4, v38
	if (ex) { v4 = cvt_u32(F(v38)); }
	// 50: v_mad_f32 v36, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 52: v_mac_f32_e32 v29, v28, v35
	if (ex) { precise float r0 = F(v28) * F(v35); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 53: v_mac_f32_e32 v9, v32, v8
	if (ex) { precise float r0 = F(v32) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 54: v_lshl_or_b32 v14, v37, 8, v5
	if (ex) { v14 = ((v37 << (0x00000008u & 31u)) | v5); }
	// 55: v_mad_f32 v37, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 56: v_mul_f32_e32 v38, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v38 = U(r0); }
	// 57: v_mac_f32_e32 v29, v27, v34
	if (ex) { precise float r0 = F(v27) * F(v34); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 58: v_mac_f32_e32 v21, v35, v20
	if (ex) { precise float r0 = F(v35) * F(v20); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 59: v_lshl_or_b32 v4, v4, 16, v14
	if (ex) { v4 = ((v4 << (0x00000010u & 31u)) | v14); }
	// 60: v_mad_f32 v14, v35, v24, v25
	if (ex) { precise float r0 = F(v35) * F(v24); precise float r1 = r0 + F(v25); v14 = U(r1); }
	// 61: v_mac_f32_e32 v38, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 62: v_mad_f32 v41, v7, v31, v9
	if (ex) { precise float r0 = F(v7) * F(v31); precise float r1 = r0 + F(v9); v41 = U(r1); }
	// 63: v_mad_f32 v9, v33, v26, v29
	if (ex) { precise float r0 = F(v33) * F(v26); precise float r1 = r0 + F(v29); v9 = U(r1); }
	// 64: v_mad_f32 v16, v1, v31, v3
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v3); v16 = U(r1); }
	// 65: buffer_load_format_xyz v[3:5], v4, s[24:27], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v4, 0u); v3 = t[0]; v4 = t[1]; v5 = t[2]; }
	// 66: v_mac_f32_e32 v38, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 67: v_mac_f32_e32 v14, v23, v34
	if (ex) { precise float r0 = F(v23) * F(v34); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 68: v_mad_f32 v26, s34, v9, s35
	if (ex) { precise float r0 = F(s34) * F(v9); precise float r1 = r0 + F(s35); v26 = U(r1); }
	// 69: v_mac_f32_e32 v41, v30, v6
	if (ex) { precise float r0 = F(v30) * F(v6); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 70: v_mac_f32_e32 v16, v30, v0
	if (ex) { precise float r0 = F(v30) * F(v0); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 71: v_sub_f32_e32 v23, 1.0, v38
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v23 = U(r0); }
	// 72: v_mac_f32_e32 v14, v22, v33
	if (ex) { precise float r0 = F(v22) * F(v33); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 73: v_mac_f32_e32 v13, v32, v12
	if (ex) { precise float r0 = F(v32) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 74: v_mad_f32 v35, v19, v34, v21
	if (ex) { precise float r0 = F(v19) * F(v34); precise float r1 = r0 + F(v21); v35 = U(r1); }
	// 75: v_sub_f32_e32 v21, 2.0, v38
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v38)); v21 = U(r0); }
	// 76: v_mad_f32 v42, s2, v16, s3
	if (ex) { precise float r0 = F(s2) * F(v16); precise float r1 = r0 + F(s3); v42 = U(r1); }
	// 77: v_mac_f32_e32 v26, s33, v14
	if (ex) { precise float r0 = F(s33) * F(v14); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 78: v_mac_f32_e32 v13, v31, v11
	if (ex) { precise float r0 = F(v31) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 79: v_mad_f32 v20, s6, v16, s7
	if (ex) { precise float r0 = F(s6) * F(v16); precise float r1 = r0 + F(s7); v20 = U(r1); }
	// 80: v_sqrt_f32_e32 v21, v21
	if (ex) { v21 = U(sqrt(flush(F(v21)))); }
	// 81: v_mac_f32_e32 v35, v18, v33
	if (ex) { precise float r0 = F(v18) * F(v33); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 82: v_mac_f32_e32 v13, v30, v10
	if (ex) { precise float r0 = F(v30) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 83: v_mul_f32_e32 v28, v21, v36
	if (ex) { float r0 = esc_fmul(F(v21), F(v36)); v28 = U(r0); }
	// 84: v_mul_f32_e32 v25, v21, v15
	if (ex) { float r0 = esc_fmul(F(v21), F(v15)); v25 = U(r0); }
	// 85: v_mul_f32_e32 v22, v21, v37
	if (ex) { float r0 = esc_fmul(F(v21), F(v37)); v22 = U(r0); }
	// 86: v_mad_f32 v21, s14, v16, s15
	if (ex) { precise float r0 = F(s14) * F(v16); precise float r1 = r0 + F(s15); v21 = U(r1); }
	// 87: v_mac_f32_e32 v42, s1, v13
	if (ex) { precise float r0 = F(s1) * F(v13); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 88: v_mac_f32_e32 v20, s5, v13
	if (ex) { precise float r0 = F(s5) * F(v13); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 89: v_mul_f32_e32 v24, 2.0, v25
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v25)); v24 = U(r0); }
	// 90: v_mul_f32_e32 v31, 2.0, v22
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v22)); v31 = U(r0); }
	// 91: v_mul_f32_e32 v29, -2.0, v25
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v25)); v29 = U(r0); }
	// 92: v_mac_f32_e32 v42, s0, v41
	if (ex) { precise float r0 = F(s0) * F(v41); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 93: v_mac_f32_e32 v20, s4, v41
	if (ex) { precise float r0 = F(s4) * F(v41); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 94: v_mad_f32 v15, s32, v35, v26
	if (ex) { precise float r0 = F(s32) * F(v35); precise float r1 = r0 + F(v26); v15 = U(r1); }
	// 95: v_mul_f32_e32 v26, -2.0, v28
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v28)); v26 = U(r0); }
	// 96: v_mul_f32_e32 v18, v23, v31
	if (ex) { float r0 = esc_fmul(F(v23), F(v31)); v18 = U(r0); }
	// 97: v_mul_f32_e32 v27, v23, v29
	if (ex) { float r0 = esc_fmul(F(v23), F(v29)); v27 = U(r0); }
	// 98: v_mul_f32_e32 v19, v25, v29
	if (ex) { float r0 = esc_fmul(F(v25), F(v29)); v19 = U(r0); }
	// 99: v_mul_f32_e32 v34, v28, v26
	if (ex) { float r0 = esc_fmul(F(v28), F(v26)); v34 = U(r0); }
	// 100: v_mul_f32_e32 v36, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v36 = U(r0); }
	// 101: v_mac_f32_e64 v18, v29, -v28
	if (ex) { precise float r0 = F(v29) * (-F(v28)); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 102: v_mac_f32_e32 v27, v31, v28
	if (ex) { precise float r0 = F(v31) * F(v28); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 103: v_mac_f32_e64 v19, v31, -v22
	if (ex) { precise float r0 = F(v31) * (-F(v22)); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 104: v_mac_f32_e64 v34, v24, -v25
	if (ex) { precise float r0 = F(v24) * (-F(v25)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 105: v_mac_f32_e32 v36, v24, v22
	if (ex) { precise float r0 = F(v24) * F(v22); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 106: v_mul_f32_e32 v31, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v31 = U(r0); }
	// 107: v_add_f32_e32 v25, 1.0, v19
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v19)); v25 = U(r0); }
	// 108: v_add_f32_e32 v28, 1.0, v34
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v34)); v28 = U(r0); }
	// 109: v_mul_f32_e32 v32, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v32 = U(r0); }
	// 110: v_mul_f32_e32 v19, v2, v27
	if (ex) { float r0 = esc_fmul(F(v2), F(v27)); v19 = U(r0); }
	// 111: v_mad_f32 v34, v7, v18, v31
	if (ex) { precise float r0 = F(v7) * F(v18); precise float r1 = r0 + F(v31); v34 = U(r1); }
	// 112: v_mad_f32 v27, s13, v13, v21
	if (ex) { precise float r0 = F(s13) * F(v13); precise float r1 = r0 + F(v21); v27 = U(r1); }
	// 113: v_mul_f32_e32 v29, v8, v28
	if (ex) { float r0 = esc_fmul(F(v8), F(v28)); v29 = U(r0); }
	// 114: v_mad_f32 v37, v11, v18, v32
	if (ex) { precise float r0 = F(v11) * F(v18); precise float r1 = r0 + F(v32); v37 = U(r1); }
	// 115: v_mac_f32_e32 v19, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 116: v_mul_f32_e32 v18, v23, v24
	if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v18 = U(r0); }
	// 117: v_mac_f32_e32 v34, v25, v6
	if (ex) { precise float r0 = F(v25) * F(v6); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 118: v_mul_f32_e32 v23, v2, v28
	if (ex) { float r0 = esc_fmul(F(v2), F(v28)); v23 = U(r0); }
	// 119: v_mac_f32_e32 v37, v25, v10
	if (ex) { precise float r0 = F(v25) * F(v10); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 120: v_mac_f32_e32 v19, v25, v0
	if (ex) { precise float r0 = F(v25) * F(v0); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 121: v_mac_f32_e64 v18, v26, -v22
	if (ex) { precise float r0 = F(v26) * (-F(v22)); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 122: v_mul_f32_e32 v22, v12, v28
	if (ex) { float r0 = esc_fmul(F(v12), F(v28)); v22 = U(r0); }
	// 123: v_mul_f32_e32 v30, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v30 = U(r0); }
	// 124: v_mac_f32_e32 v23, v36, v1
	if (ex) { precise float r0 = F(v36) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 125: v_mad_f32 v38, v7, v36, v29
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v29); v38 = U(r1); }
	// 126: v_mad_f32 v32, s10, v16, s11
	if (ex) { precise float r0 = F(s10) * F(v16); precise float r1 = r0 + F(s11); v32 = U(r1); }
	// 127: v_mac_f32_e32 v22, v36, v11
	if (ex) { precise float r0 = F(v36) * F(v11); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 128: v_mac_f32_e32 v30, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 129: v_mad_f32 v26, v0, v18, v23
	if (ex) { precise float r0 = F(v0) * F(v18); precise float r1 = r0 + F(v23); v26 = U(r1); }
	// 130: v_subrev_f32_e32 v23, s40, v41
	if (ex) { float r0 = esc_fsub(F(v41), F(s40)); v23 = U(r0); }
	// 131: v_mac_f32_e32 v38, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 132: v_mac_f32_e32 v22, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 133: v_mac_f32_e32 v30, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 134: v_mad_f32 v18, s9, v13, v32
	if (ex) { precise float r0 = F(s9) * F(v13); precise float r1 = r0 + F(v32); v18 = U(r1); }
	// 135: v_mac_f32_e32 v27, s12, v41
	if (ex) { precise float r0 = F(s12) * F(v41); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 136: v_mul_f32_e32 v29, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v29 = U(r0); }
	// 137: v_subrev_f32_e32 v25, vcc_lo, v16
	if (ex) { float r0 = esc_fsub(F(v16), F(s106)); v25 = U(r0); }
	// 138: v_rsq_f32_e32 v30, v30
	if (ex) { v30 = U(inversesqrt(flush(F(v30)))); }
	// 139: v_mac_f32_e32 v18, s8, v41
	if (ex) { precise float r0 = F(s8) * F(v41); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 140: v_mac_f32_e32 v42, s42, v27
	if (ex) { precise float r0 = F(s42) * F(v27); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 141: v_mad_f32 v36, v22, v22, v29
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v29); v36 = U(r1); }
	// 142: v_mad_f32 v29, s54, v9, s55
	if (ex) { precise float r0 = F(s54) * F(v9); precise float r1 = r0 + F(s55); v29 = U(r1); }
	// 143: v_mul_f32_e32 v24, v30, v37
	if (ex) { float r0 = esc_fmul(F(v30), F(v37)); v24 = U(r0); }
	// 144: v_mul_f32_e32 v21, v30, v34
	if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v21 = U(r0); }
	// 145: v_mul_f32_e32 v33, v30, v19
	if (ex) { float r0 = esc_fmul(F(v30), F(v19)); v33 = U(r0); }
	// 146: v_mad_f32 v30, s38, v9, s39
	if (ex) { precise float r0 = F(s38) * F(v9); precise float r1 = r0 + F(s39); v30 = U(r1); }
	// 147: v_mac_f32_e32 v36, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 148: v_mac_f32_e32 v20, s43, v27
	if (ex) { precise float r0 = F(s43) * F(v27); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 149: v_mad_f32 v28, s53, v14, v29
	if (ex) { precise float r0 = F(s53) * F(v14); precise float r1 = r0 + F(v29); v28 = U(r1); }
	// 150: v_cvt_pkrtz_f16_f32_e64 v9, v33, 0
	if (ex) { v9 = pkrtz(F(v33), F(0x00000000u)); }
	// 151: v_mad_f32 v14, s37, v14, v30
	if (ex) { precise float r0 = F(s37) * F(v14); precise float r1 = r0 + F(v30); v14 = U(r1); }
	// 152: v_rsq_f32_e32 v19, v36
	if (ex) { v19 = U(inversesqrt(flush(F(v36)))); }
	pos = vec4(F(v42), F(v20), F(v18), F(v27)); // 153: exp pos0 v42, v20, v18, v27 done
	// 154: v_subrev_f32_e32 v29, s41, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s41)); v29 = U(r0); }
	m106 = ex && (F(0x3f000000u) < F(v17)); // 155: v_cmp_lt_f32_e32 vcc, 0.5, v17
	// 156: v_mac_f32_e32 v28, s52, v35
	if (ex) { precise float r0 = F(s52) * F(v35); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 157: v_mul_f32_e32 v16, v19, v22
	if (ex) { float r0 = esc_fmul(F(v19), F(v22)); v16 = U(r0); }
	// 158: v_mul_f32_e32 v13, v19, v26
	if (ex) { float r0 = esc_fmul(F(v19), F(v26)); v13 = U(r0); }
	// 159: v_mul_f32_e32 v19, v19, v38
	if (ex) { float r0 = esc_fmul(F(v19), F(v38)); v19 = U(r0); }
	// 160: v_mac_f32_e32 v14, s36, v35
	if (ex) { precise float r0 = F(s36) * F(v35); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 162: v_cvt_pkrtz_f16_f32_e32 v25, v25, v39
	if (ex) { v25 = pkrtz(F(v25), F(v39)); }
	// 163: v_mac_f32_e32 v15, s42, v28
	if (ex) { precise float r0 = F(s42) * F(v28); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 164: v_cvt_pkrtz_f16_f32_e32 v13, v16, v13
	if (ex) { v13 = pkrtz(F(v16), F(v13)); }
	// 165: v_cvt_pkrtz_f16_f32_e32 v16, v21, v24
	if (ex) { v16 = pkrtz(F(v21), F(v24)); }
	// 166: v_cvt_pkrtz_f16_f32_e32 v17, v40, v19
	if (ex) { v17 = pkrtz(F(v40), F(v19)); }
	// 167: v_cvt_pkrtz_f16_f32_e32 v19, v23, v29
	if (ex) { v19 = pkrtz(F(v23), F(v29)); }
	// 168: v_cndmask_b32_sdwa v29, -1, 1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = (m106 ? 0x00000001u : 0xffffffffu); }
	// 169: v_mac_f32_e32 v14, s43, v28
	if (ex) { precise float r0 = F(s43) * F(v28); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 171: v_mad_f32 v22, 2.0, v3, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v3); precise float r1 = r0 + F(0xbf800000u); v22 = U(r1); }
	// 172: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 173: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 174: v_mul_f32_e32 v3, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v3 = U(r0); }
	// 175: v_mac_f32_e32 v3, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 176: v_mac_f32_e32 v3, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 177: v_sub_f32_e32 v23, 2.0, v3
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v3)); v23 = U(r0); }
	// 178: v_sub_f32_e32 v3, 1.0, v3
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v3)); v3 = U(r0); }
	// 179: v_sqrt_f32_e32 v23, v23
	if (ex) { v23 = U(sqrt(flush(F(v23)))); }
	// 180: v_mul_f32_e32 v24, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v24 = U(r0); }
	// 181: v_mul_f32_e32 v4, v23, v4
	if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v4 = U(r0); }
	// 182: v_mul_f32_e32 v5, v23, v5
	if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v5 = U(r0); }
	// 183: v_mul_f32_e32 v22, -2.0, v24
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v24)); v22 = U(r0); }
	// 184: v_mul_f32_e32 v23, 2.0, v4
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v4)); v23 = U(r0); }
	// 185: v_mul_f32_e32 v26, v24, v22
	if (ex) { float r0 = esc_fmul(F(v24), F(v22)); v26 = U(r0); }
	// 186: v_mul_f32_e32 v21, v3, v22
	if (ex) { float r0 = esc_fmul(F(v3), F(v22)); v21 = U(r0); }
	// 187: v_mul_f32_e32 v24, v3, v23
	if (ex) { float r0 = esc_fmul(F(v3), F(v23)); v24 = U(r0); }
	// 188: v_mac_f32_e64 v26, v23, -v4
	if (ex) { precise float r0 = F(v23) * (-F(v4)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 189: v_mac_f32_e32 v21, v23, v5
	if (ex) { precise float r0 = F(v23) * F(v5); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 190: v_mac_f32_e64 v24, v22, -v5
	if (ex) { precise float r0 = F(v22) * (-F(v5)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 191: v_add_f32_e32 v5, 1.0, v26
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v26)); v5 = U(r0); }
	// 192: v_mul_f32_e32 v4, v8, v5
	if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v4 = U(r0); }
	// 193: v_mul_f32_e32 v8, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v8 = U(r0); }
	// 194: v_mul_f32_e32 v3, v2, v5
	if (ex) { float r0 = esc_fmul(F(v2), F(v5)); v3 = U(r0); }
	// 195: v_mac_f32_e32 v4, v21, v7
	if (ex) { precise float r0 = F(v21) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 196: v_mac_f32_e32 v8, v21, v11
	if (ex) { precise float r0 = F(v21) * F(v11); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 197: v_mac_f32_e32 v3, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 198: v_mac_f32_e32 v4, v24, v6
	if (ex) { precise float r0 = F(v24) * F(v6); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 199: v_mac_f32_e32 v8, v24, v10
	if (ex) { precise float r0 = F(v24) * F(v10); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 200: v_mad_f32 v0, v0, v24, v3
	if (ex) { precise float r0 = F(v0) * F(v24); precise float r1 = r0 + F(v3); v0 = U(r1); }
	// 201: v_mul_f32_e32 v3, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v3 = U(r0); }
	// 202: v_mac_f32_e32 v3, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 203: v_mac_f32_e32 v3, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 204: v_rsq_f32_e32 v3, v3
	if (ex) { v3 = U(inversesqrt(flush(F(v3)))); }
	// 205: v_mul_f32_e32 v1, v3, v4
	if (ex) { float r0 = esc_fmul(F(v3), F(v4)); v1 = U(r0); }
	// 206: v_mul_f32_e32 v2, v3, v8
	if (ex) { float r0 = esc_fmul(F(v3), F(v8)); v2 = U(r0); }
	// 207: v_mul_f32_e32 v0, v3, v0
	if (ex) { float r0 = esc_fmul(F(v3), F(v0)); v0 = U(r0); }
	// 208: v_mad_f32 v1, 0.5, v1, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 209: v_mad_f32 v2, 0.5, v2, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 210: v_mad_f32 v3, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 211: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 212: v_mul_f32_e32 v0, 0x437f0000, v2
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v2)); v0 = U(r0); }
	// 213: v_mul_f32_e32 v2, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v2 = U(r0); }
	// 214: v_cvt_pk_u8_f32 v1, v1, 2, v9
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000002u, v9); }
	// 215: v_cvt_pk_u8_f32 v2, v2, 0, 0
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000000u, 0x00000000u); }
	// 216: v_cvt_pk_u8_f32 v0, v0, 3, v1
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v1); }
	par[0] = uvec4(v15, v14, v28, 0u); // 217: exp param0 v15, v14, v28, off
	par[1] = uvec4(v29, v19, v25, v17); // 218: exp param1 v29, v19, v25, v17
	par[2] = uvec4(v13, v16, v0, v2); // 219: exp param2 v13, v16, v0, v2
}
