// GENERADO por tools/rn/escena/gen.py desde be23667464373085 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = esc_exec_vivo();
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = uint(gl_VertexIndex);
	v8 = 0u;
	s10 = ubo(84);
	// 14: v_add_nc_u32_sdwa v41, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	if (ex) { v41 = (((s10 >> 0u) & 0xffffu) + v8); }
	// 23: s_load_dwordx16 s[0:15], s[42:43], 0xc0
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
	// 24: s_load_dwordx8 s[32:39], s[42:43], 0x140
	s32 = ubo(16);
	s33 = ubo(17);
	s34 = ubo(18);
	s35 = ubo(19);
	s36 = ubo(20);
	s37 = ubo(21);
	s38 = ubo(22);
	s39 = ubo(23);
	// 25: s_load_dwordx4 s[52:55], s[42:43], 0x170
	s52 = ubo(24);
	s53 = ubo(25);
	s54 = ubo(26);
	s55 = ubo(27);
	// 26: s_load_dwordx2 s[40:41], s[42:43], 0x1c0
	s40 = ubo(28);
	s41 = ubo(29);
	// 27: s_load_dwordx2 s[60:61], s[42:43], 0x2d0
	s60 = ubo(30);
	s61 = ubo(31);
	// 28: s_load_dword vcc_lo, s[42:43], 0x2d8
	s106 = ubo(32);
	// 30: buffer_load_format_xyz v[33:35], v5, s[20:23], 0 idxen
	if (ex) { g_ms = 0; uvec4 t = bfmt(60, v5, 0u); v33 = t[0]; v34 = t[1]; v35 = t[2]; }
	// 31: buffer_load_format_xyzw v[26:29], v5, s[24:27], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v5, 0u); v26 = t[0]; v27 = t[1]; v28 = t[2]; v29 = t[3]; }
	// 32: buffer_load_dwordx4 v[14:17], v41, s[44:47], 0 idxen offset:32
	if (ex) v14 = ubo(41);
	if (ex) v15 = ubo(42);
	if (ex) v16 = ubo(43);
	if (ex) v17 = ubo(44);
	// 33: buffer_load_dwordx4 v[18:21], v41, s[44:47], 0 idxen
	if (ex) v18 = ubo(33);
	if (ex) v19 = ubo(34);
	if (ex) v20 = ubo(35);
	if (ex) v21 = ubo(36);
	// 34: buffer_load_dwordx4 v[22:25], v41, s[44:47], 0 idxen offset:16
	if (ex) v22 = ubo(37);
	if (ex) v23 = ubo(38);
	if (ex) v24 = ubo(39);
	if (ex) v25 = ubo(40);
	// 35: buffer_load_dwordx4 v[10:13], v41, s[44:47], 0 idxen offset:80
	if (ex) v10 = ubo(53);
	if (ex) v11 = ubo(54);
	if (ex) v12 = ubo(55);
	if (ex) v13 = ubo(56);
	// 36: buffer_load_dwordx4 v[6:9], v41, s[44:47], 0 idxen offset:64
	if (ex) v6 = ubo(49);
	if (ex) v7 = ubo(50);
	if (ex) v8 = ubo(51);
	if (ex) v9 = ubo(52);
	// 37: buffer_load_dwordx4 v[0:3], v41, s[44:47], 0 idxen offset:48
	if (ex) v0 = ubo(45);
	if (ex) v1 = ubo(46);
	if (ex) v2 = ubo(47);
	if (ex) v3 = ubo(48);
	// 38: buffer_load_format_xy v[39:40], v5, s[48:51], 0 idxen
	if (ex) { g_ms = 2; uvec4 t = bfmt(68, v5, 0u); v39 = t[0]; v40 = t[1]; }
	// 40: v_mul_f32_e32 v33, 0x437f0000, v33
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v33)); v33 = U(r0); }
	// 41: v_mul_f32_e32 v34, 0x437f0000, v34
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v34)); v34 = U(r0); }
	// 42: v_mul_f32_e32 v35, 0x437f0000, v35
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v35)); v35 = U(r0); }
	// 44: v_mad_f32 v42, 2.0, v26, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v26); precise float r1 = r0 + F(0xbf800000u); v42 = U(r1); }
	// 45: v_mad_f32 v43, 2.0, v27, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v27); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 46: v_cvt_u32_f32_e32 v27, v33
	if (ex) { v27 = cvt_u32(F(v33)); }
	// 47: v_cvt_u32_f32_e32 v34, v34
	if (ex) { v34 = cvt_u32(F(v34)); }
	// 48: v_cvt_u32_f32_e32 v26, v35
	if (ex) { v26 = cvt_u32(F(v35)); }
	// 49: v_mul_f32_e32 v33, v42, v42
	if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v33 = U(r0); }
	// 50: v_mad_f32 v45, 2.0, v28, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v28); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	m20 = ex && (F(0x3f000000u) < F(v29)); // 51: v_cmp_lt_f32_sdwa s[20:21], 0.5, v29 src0_sel:DWORD src1_sel:DWORD
	// 52: v_lshl_or_b32 v27, v34, 8, v27
	if (ex) { v27 = ((v34 << (0x00000008u & 31u)) | v27); }
	// 54: v_cvt_pkrtz_f16_f32_e64 v29, v40, 0
	if (ex) { v29 = pkrtz(F(v40), F(0x00000000u)); }
	// 55: v_mac_f32_e32 v33, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 56: v_cndmask_b32_e64 v40, -1, 1, s[20:21]
	if (ex) { v40 = (m20 ? 0x00000001u : 0xffffffffu); }
	// 57: v_lshl_or_b32 v26, v26, 16, v27
	if (ex) { v26 = ((v26 << (0x00000010u & 31u)) | v27); }
	// 58: v_mad_f32 v44, v45, v45, v33
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v33); v44 = U(r1); }
	// 59: buffer_load_format_xyz v[36:38], v26, s[24:27], 0 idxen
	if (ex) { g_ms = 1; uvec4 t = bfmt(64, v26, 0u); v36 = t[0]; v37 = t[1]; v38 = t[2]; }
	// 60: buffer_load_format_xyz v[30:32], v5, s[16:19], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v5, 0u); v30 = t[0]; v31 = t[1]; v32 = t[2]; }
	// 61: buffer_load_format_xyz v[33:35], v26, s[16:19], 0 idxen
	if (ex) { g_ms = 3; uvec4 t = bfmt(72, v26, 0u); v33 = t[0]; v34 = t[1]; v35 = t[2]; }
	// 62: buffer_load_format_xyz v[26:28], v26, s[28:31], 0 idxen
	if (ex) { g_ms = 4; uvec4 t = bfmt(76, v26, 0u); v26 = t[0]; v27 = t[1]; v28 = t[2]; }
	// 63: buffer_load_format_xy v[4:5], v5, s[56:59], 0 idxen
	if (ex) { g_ms = 5; uvec4 t = bfmt(80, v5, 0u); v4 = t[0]; v5 = t[1]; }
	// 64: v_sub_f32_e32 v46, 2.0, v44
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v44)); v46 = U(r0); }
	// 65: v_sub_f32_e32 v44, 1.0, v44
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v44)); v44 = U(r0); }
	// 66: v_sqrt_f32_e32 v46, v46
	if (ex) { v46 = U(sqrt(flush(F(v46)))); }
	// 67: v_mul_f32_e32 v49, v46, v43
	if (ex) { float r0 = esc_fmul(F(v46), F(v43)); v49 = U(r0); }
	// 68: v_mul_f32_e32 v45, v46, v45
	if (ex) { float r0 = esc_fmul(F(v46), F(v45)); v45 = U(r0); }
	// 69: v_mul_f32_e32 v46, v46, v42
	if (ex) { float r0 = esc_fmul(F(v46), F(v42)); v46 = U(r0); }
	// 70: v_mul_f32_e32 v53, -2.0, v49
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v49)); v53 = U(r0); }
	// 71: v_mul_f32_e32 v47, 2.0, v45
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v45)); v47 = U(r0); }
	// 72: v_mul_f32_e32 v42, -2.0, v46
	if (ex) { float r0 = esc_fmul(F(0xc0000000u), F(v46)); v42 = U(r0); }
	// 73: v_mul_f32_e32 v50, 2.0, v49
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v49)); v50 = U(r0); }
	// 74: v_mul_f32_e32 v52, v49, v53
	if (ex) { float r0 = esc_fmul(F(v49), F(v53)); v52 = U(r0); }
	// 75: v_mul_f32_e32 v43, v44, v47
	if (ex) { float r0 = esc_fmul(F(v44), F(v47)); v43 = U(r0); }
	// 76: v_mul_f32_e32 v61, v44, v42
	if (ex) { float r0 = esc_fmul(F(v44), F(v42)); v61 = U(r0); }
	// 77: v_mul_f32_e32 v62, v44, v50
	if (ex) { float r0 = esc_fmul(F(v44), F(v50)); v62 = U(r0); }
	// 78: v_mul_f32_e32 v54, v46, v42
	if (ex) { float r0 = esc_fmul(F(v46), F(v42)); v54 = U(r0); }
	// 79: v_mac_f32_e64 v52, v47, -v45
	if (ex) { precise float r0 = F(v47) * (-F(v45)); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 80: v_mad_f32 v60, -v46, v53, v43
	if (ex) { precise float r0 = (-F(v46)) * F(v53); precise float r1 = r0 + F(v43); v60 = U(r1); }
	// 81: v_mac_f32_e32 v61, v50, v45
	if (ex) { precise float r0 = F(v50) * F(v45); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 82: v_mul_f32_e32 v53, v44, v53
	if (ex) { float r0 = esc_fmul(F(v44), F(v53)); v53 = U(r0); }
	// 83: v_mac_f32_e64 v62, v42, -v45
	if (ex) { precise float r0 = F(v42) * (-F(v45)); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 84: v_add_f32_e32 v45, 1.0, v52
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v52)); v45 = U(r0); }
	// 85: v_mac_f32_e64 v54, v50, -v49
	if (ex) { precise float r0 = F(v50) * (-F(v49)); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 86: v_mac_f32_e32 v53, v47, v46
	if (ex) { precise float r0 = F(v47) * F(v46); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 87: v_add_f32_e32 v47, 1.0, v54
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v54)); v47 = U(r0); }
	// 89: v_mad_f32 v46, 2.0, v36, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v36); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 90: v_mad_f32 v49, 2.0, v37, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v37); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 91: v_mad_f32 v36, 2.0, v38, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v38); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 92: v_mul_f32_e32 v37, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v37 = U(r0); }
	// 93: v_mad_f32 v38, v49, v49, v37
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v37); v38 = U(r1); }
	// 94: v_mac_f32_e32 v38, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 95: v_sub_f32_e32 v37, 2.0, v38
	if (ex) { float r0 = esc_fsub(F(0x40000000u), F(v38)); v37 = U(r0); }
	// 96: v_sub_f32_e32 v48, 1.0, v38
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v48 = U(r0); }
	// 97: v_sqrt_f32_e32 v38, v37
	if (ex) { v38 = U(sqrt(flush(F(v37)))); }
	// 98: v_mul_f32_e32 v36, v36, v38
	if (ex) { float r0 = esc_fmul(F(v36), F(v38)); v36 = U(r0); }
	// 99: v_mul_f32_e32 v37, v46, v38
	if (ex) { float r0 = esc_fmul(F(v46), F(v38)); v37 = U(r0); }
	// 100: v_mul_f32_e32 v38, v49, v38
	if (ex) { float r0 = esc_fmul(F(v49), F(v38)); v38 = U(r0); }
	// 102: v_mul_f32_e32 v51, v36, v30
	if (ex) { float r0 = esc_fmul(F(v36), F(v30)); v51 = U(r0); }
	// 103: v_mul_f32_e32 v42, v37, v31
	if (ex) { float r0 = esc_fmul(F(v37), F(v31)); v42 = U(r0); }
	// 104: v_mul_f32_e32 v44, v38, v32
	if (ex) { float r0 = esc_fmul(F(v38), F(v32)); v44 = U(r0); }
	// 105: v_mul_f32_e32 v50, v37, v60
	if (ex) { float r0 = esc_fmul(F(v37), F(v60)); v50 = U(r0); }
	// 106: v_mul_f32_e32 v49, v37, v61
	if (ex) { float r0 = esc_fmul(F(v37), F(v61)); v49 = U(r0); }
	// 107: v_mac_f32_e64 v51, v32, -v37 mul:2
	if (ex) { precise float r0 = F(v32) * (-F(v37)); precise float r1 = r0 + F(v51); float om = esc_fmul(r1, 2.0); v51 = U(om); }
	// 108: v_mac_f32_e64 v42, v30, -v38 mul:2
	if (ex) { precise float r0 = F(v30) * (-F(v38)); precise float r1 = r0 + F(v42); float om = esc_fmul(r1, 2.0); v42 = U(om); }
	// 109: v_mac_f32_e64 v44, v31, -v36 mul:2
	if (ex) { precise float r0 = F(v31) * (-F(v36)); precise float r1 = r0 + F(v44); float om = esc_fmul(r1, 2.0); v44 = U(om); }
	// 110: v_mul_f32_e32 v46, v36, v45
	if (ex) { float r0 = esc_fmul(F(v36), F(v45)); v46 = U(r0); }
	// 111: v_mul_f32_e32 v63, v36, v62
	if (ex) { float r0 = esc_fmul(F(v36), F(v62)); v63 = U(r0); }
	// 112: v_mul_f32_e32 v52, v37, v51
	if (ex) { float r0 = esc_fmul(F(v37), F(v51)); v52 = U(r0); }
	// 113: v_mac_f32_e64 v50, v45, -v38 mul:2
	if (ex) { precise float r0 = F(v45) * (-F(v38)); precise float r1 = r0 + F(v50); float om = esc_fmul(r1, 2.0); v50 = U(om); }
	// 114: v_mac_f32_e64 v49, v62, -v38 mul:2
	if (ex) { precise float r0 = F(v62) * (-F(v38)); precise float r1 = r0 + F(v49); float om = esc_fmul(r1, 2.0); v49 = U(om); }
	// 115: v_mad_f32 v59, v48, v42, v32
	if (ex) { precise float r0 = F(v48) * F(v42); precise float r1 = r0 + F(v32); v59 = U(r1); }
	// 116: v_mul_f32_e32 v57, v36, v44
	if (ex) { float r0 = esc_fmul(F(v36), F(v44)); v57 = U(r0); }
	// 117: v_mac_f32_e64 v52, v44, -v38
	if (ex) { precise float r0 = F(v44) * (-F(v38)); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 118: v_mad_f32 v55, v48, v50, v53
	if (ex) { precise float r0 = F(v48) * F(v50); precise float r1 = r0 + F(v53); v55 = U(r1); }
	// 119: v_mul_f32_e32 v32, v38, v53
	if (ex) { float r0 = esc_fmul(F(v38), F(v53)); v32 = U(r0); }
	// 120: v_mad_f32 v54, v48, v49, v47
	if (ex) { precise float r0 = F(v48) * F(v49); precise float r1 = r0 + F(v47); v54 = U(r1); }
	// 121: v_mac_f32_e64 v46, v53, -v37 mul:2
	if (ex) { precise float r0 = F(v53) * (-F(v37)); precise float r1 = r0 + F(v46); float om = esc_fmul(r1, 2.0); v46 = U(om); }
	// 122: v_mul_f32_e32 v53, v38, v47
	if (ex) { float r0 = esc_fmul(F(v38), F(v47)); v53 = U(r0); }
	// 123: v_mac_f32_e64 v63, v47, -v37 mul:2
	if (ex) { precise float r0 = F(v47) * (-F(v37)); precise float r1 = r0 + F(v63); float om = esc_fmul(r1, 2.0); v63 = U(om); }
	// 124: v_add_f32_e32 v47, v59, v52
	if (ex) { float r0 = esc_fadd(F(v59), F(v52)); v47 = U(r0); }
	// 125: v_mul_f32_e32 v56, v38, v42
	if (ex) { float r0 = esc_fmul(F(v38), F(v42)); v56 = U(r0); }
	// 126: v_mac_f32_e64 v57, v42, -v37
	if (ex) { precise float r0 = F(v42) * (-F(v37)); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 127: v_mac_f32_e32 v31, v51, v48
	if (ex) { precise float r0 = F(v51) * F(v48); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 128: v_mad_f32 v43, v37, v46, v55
	if (ex) { precise float r0 = F(v37) * F(v46); precise float r1 = r0 + F(v55); v43 = U(r1); }
	// 129: v_mac_f32_e64 v32, v60, -v36 mul:2
	if (ex) { precise float r0 = F(v60) * (-F(v36)); precise float r1 = r0 + F(v32); float om = esc_fmul(r1, 2.0); v32 = U(om); }
	// 130: v_mac_f32_e32 v60, v46, v48
	if (ex) { precise float r0 = F(v46) * F(v48); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 131: v_mac_f32_e32 v54, v63, v37
	if (ex) { precise float r0 = F(v63) * F(v37); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 132: v_mac_f32_e64 v53, v61, -v36 mul:2
	if (ex) { precise float r0 = F(v61) * (-F(v36)); precise float r1 = r0 + F(v53); float om = esc_fmul(r1, 2.0); v53 = U(om); }
	// 133: v_mac_f32_e32 v61, v63, v48
	if (ex) { precise float r0 = F(v63) * F(v48); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 135: v_add_f32_e32 v35, v47, v35
	if (ex) { float r0 = esc_fadd(F(v47), F(v35)); v35 = U(r0); }
	// 136: v_add_f32_e32 v31, v31, v57
	if (ex) { float r0 = esc_fadd(F(v31), F(v57)); v31 = U(r0); }
	// 137: v_mac_f32_e64 v56, v51, -v36
	if (ex) { precise float r0 = F(v51) * (-F(v36)); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 138: v_mac_f32_e32 v30, v44, v48
	if (ex) { precise float r0 = F(v44) * F(v48); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 139: v_mad_f32 v44, -v38, v53, v54
	if (ex) { precise float r0 = (-F(v38)) * F(v53); precise float r1 = r0 + F(v54); v44 = U(r1); }
	// 140: v_mac_f32_e64 v43, v32, -v38
	if (ex) { precise float r0 = F(v32) * (-F(v38)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 141: v_mac_f32_e32 v60, v32, v36
	if (ex) { precise float r0 = F(v32) * F(v36); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 142: v_mad_f32 v32, v48, v32, v45
	if (ex) { precise float r0 = F(v48) * F(v32); precise float r1 = r0 + F(v45); v32 = U(r1); }
	// 143: v_mac_f32_e32 v61, v53, v36
	if (ex) { precise float r0 = F(v53) * F(v36); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 144: v_mac_f32_e32 v62, v53, v48
	if (ex) { precise float r0 = F(v53) * F(v48); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 145: v_add_f32_e32 v42, v31, v34
	if (ex) { float r0 = esc_fadd(F(v31), F(v34)); v42 = U(r0); }
	// 146: v_add_f32_e32 v30, v30, v56
	if (ex) { float r0 = esc_fadd(F(v30), F(v56)); v30 = U(r0); }
	// 147: v_mac_f32_e32 v17, v35, v16
	if (ex) { precise float r0 = F(v35) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 148: v_mul_f32_e32 v34, v20, v43
	if (ex) { float r0 = esc_fmul(F(v20), F(v43)); v34 = U(r0); }
	// 149: v_mul_f32_e32 v45, v20, v44
	if (ex) { float r0 = esc_fmul(F(v20), F(v44)); v45 = U(r0); }
	// 150: v_mac_f32_e64 v60, v50, -v37
	if (ex) { precise float r0 = F(v50) * (-F(v37)); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 151: v_mac_f32_e32 v32, v50, v38
	if (ex) { precise float r0 = F(v50) * F(v38); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 152: v_mac_f32_e64 v61, v49, -v37
	if (ex) { precise float r0 = F(v49) * (-F(v37)); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 153: v_mac_f32_e32 v62, v49, v38
	if (ex) { precise float r0 = F(v49) * F(v38); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 154: v_add_f32_e32 v33, v30, v33
	if (ex) { float r0 = esc_fadd(F(v30), F(v33)); v33 = U(r0); }
	// 155: v_mad_f32 v37, v24, v35, v25
	if (ex) { precise float r0 = F(v24) * F(v35); precise float r1 = r0 + F(v25); v37 = U(r1); }
	// 156: v_mac_f32_e32 v17, v42, v15
	if (ex) { precise float r0 = F(v42) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 157: v_mad_f32 v25, -v36, v46, v32
	if (ex) { precise float r0 = (-F(v36)) * F(v46); precise float r1 = r0 + F(v32); v25 = U(r1); }
	// 158: v_mul_f32_e32 v32, v24, v43
	if (ex) { float r0 = esc_fmul(F(v24), F(v43)); v32 = U(r0); }
	// 159: v_mad_f32 v46, v19, v61, v45
	if (ex) { precise float r0 = F(v19) * F(v61); precise float r1 = r0 + F(v45); v46 = U(r1); }
	// 160: v_mul_f32_e32 v38, v24, v44
	if (ex) { float r0 = esc_fmul(F(v24), F(v44)); v38 = U(r0); }
	// 162: v_add_f32_e32 v24, v47, v28
	if (ex) { float r0 = esc_fadd(F(v47), F(v28)); v24 = U(r0); }
	// 163: v_mac_f32_e32 v34, v60, v19
	if (ex) { precise float r0 = F(v60) * F(v19); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 164: v_mac_f32_e64 v62, v63, -v36
	if (ex) { precise float r0 = F(v63) * (-F(v36)); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 165: v_mad_f32 v20, v20, v35, v21
	if (ex) { precise float r0 = F(v20) * F(v35); precise float r1 = r0 + F(v21); v20 = U(r1); }
	// 166: v_mac_f32_e32 v17, v33, v14
	if (ex) { precise float r0 = F(v33) * F(v14); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 167: v_mac_f32_e32 v37, v42, v23
	if (ex) { precise float r0 = F(v42) * F(v23); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 168: v_mad_f32 v21, v18, v25, v34
	if (ex) { precise float r0 = F(v18) * F(v25); precise float r1 = r0 + F(v34); v21 = U(r1); }
	// 169: v_mul_f32_e32 v34, v16, v43
	if (ex) { float r0 = esc_fmul(F(v16), F(v43)); v34 = U(r0); }
	// 170: v_mul_f32_e32 v16, v16, v44
	if (ex) { float r0 = esc_fmul(F(v16), F(v44)); v16 = U(r0); }
	// 171: v_mad_f32 v12, v12, v24, v13
	if (ex) { precise float r0 = F(v12) * F(v24); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 172: v_mac_f32_e32 v32, v60, v23
	if (ex) { precise float r0 = F(v60) * F(v23); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 173: v_mac_f32_e32 v46, v62, v18
	if (ex) { precise float r0 = F(v62) * F(v18); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 174: v_mac_f32_e32 v38, v61, v23
	if (ex) { precise float r0 = F(v61) * F(v23); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 175: v_add_f32_e32 v23, v31, v27
	if (ex) { float r0 = esc_fadd(F(v31), F(v27)); v23 = U(r0); }
	// 176: v_mad_f32 v13, s2, v17, s3
	if (ex) { precise float r0 = F(s2) * F(v17); precise float r1 = r0 + F(s3); v13 = U(r1); }
	// 177: v_mad_f32 v27, s14, v17, s15
	if (ex) { precise float r0 = F(s14) * F(v17); precise float r1 = r0 + F(s15); v27 = U(r1); }
	// 178: v_mad_f32 v31, s6, v17, s7
	if (ex) { precise float r0 = F(s6) * F(v17); precise float r1 = r0 + F(s7); v31 = U(r1); }
	// 179: v_mac_f32_e32 v37, v33, v22
	if (ex) { precise float r0 = F(v33) * F(v22); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 180: v_mac_f32_e32 v20, v42, v19
	if (ex) { precise float r0 = F(v42) * F(v19); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 181: v_mul_f32_e32 v19, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v19 = U(r0); }
	// 182: v_mul_f32_e32 v35, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v35 = U(r0); }
	// 183: v_mad_f32 v8, v8, v24, v9
	if (ex) { precise float r0 = F(v8) * F(v24); precise float r1 = r0 + F(v9); v8 = U(r1); }
	// 184: v_mac_f32_e32 v32, v25, v22
	if (ex) { precise float r0 = F(v25) * F(v22); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 185: v_mac_f32_e32 v34, v60, v15
	if (ex) { precise float r0 = F(v60) * F(v15); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 186: v_mac_f32_e32 v38, v62, v22
	if (ex) { precise float r0 = F(v62) * F(v22); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 187: v_mac_f32_e32 v16, v61, v15
	if (ex) { precise float r0 = F(v61) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 188: v_mac_f32_e32 v12, v23, v11
	if (ex) { precise float r0 = F(v23) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 189: v_add_f32_e32 v11, v26, v30
	if (ex) { float r0 = esc_fadd(F(v26), F(v30)); v11 = U(r0); }
	// 190: v_mad_f32 v9, s5, v37, v31
	if (ex) { precise float r0 = F(s5) * F(v37); precise float r1 = r0 + F(v31); v9 = U(r1); }
	// 191: v_mad_f32 v26, s10, v17, s11
	if (ex) { precise float r0 = F(s10) * F(v17); precise float r1 = r0 + F(s11); v26 = U(r1); }
	// 192: v_mac_f32_e32 v13, s1, v37
	if (ex) { precise float r0 = F(s1) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 193: v_mac_f32_e32 v20, v33, v18
	if (ex) { precise float r0 = F(v33) * F(v18); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 194: v_mac_f32_e32 v27, s13, v37
	if (ex) { precise float r0 = F(s13) * F(v37); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 195: v_mad_f32 v2, v2, v24, v3
	if (ex) { precise float r0 = F(v2) * F(v24); precise float r1 = r0 + F(v3); v2 = U(r1); }
	// 196: v_mac_f32_e32 v19, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 197: v_mac_f32_e32 v34, v25, v14
	if (ex) { precise float r0 = F(v25) * F(v14); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 198: v_mac_f32_e32 v35, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 199: v_mac_f32_e32 v16, v62, v14
	if (ex) { precise float r0 = F(v62) * F(v14); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 200: v_mac_f32_e32 v12, v11, v10
	if (ex) { precise float r0 = F(v11) * F(v10); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 201: v_mac_f32_e32 v8, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 202: v_mac_f32_e32 v13, s0, v20
	if (ex) { precise float r0 = F(s0) * F(v20); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 203: v_mac_f32_e32 v27, s12, v20
	if (ex) { precise float r0 = F(s12) * F(v20); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 204: v_mac_f32_e32 v9, s4, v20
	if (ex) { precise float r0 = F(s4) * F(v20); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 205: v_mac_f32_e32 v26, s9, v37
	if (ex) { precise float r0 = F(s9) * F(v37); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 206: v_mad_f32 v15, s54, v12, s55
	if (ex) { precise float r0 = F(s54) * F(v12); precise float r1 = r0 + F(s55); v15 = U(r1); }
	// 207: v_mad_f32 v7, s34, v12, s35
	if (ex) { precise float r0 = F(s34) * F(v12); precise float r1 = r0 + F(s35); v7 = U(r1); }
	// 208: v_mad_f32 v3, s38, v12, s39
	if (ex) { precise float r0 = F(s38) * F(v12); precise float r1 = r0 + F(s39); v3 = U(r1); }
	// 209: v_mac_f32_e32 v19, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 210: v_mac_f32_e32 v35, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 211: v_mac_f32_e32 v8, v11, v6
	if (ex) { precise float r0 = F(v11) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 212: v_mac_f32_e32 v2, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 213: v_mac_f32_e32 v13, s40, v27
	if (ex) { precise float r0 = F(s40) * F(v27); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 214: v_mac_f32_e32 v9, s41, v27
	if (ex) { precise float r0 = F(s41) * F(v27); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 215: v_mac_f32_e32 v26, s8, v20
	if (ex) { precise float r0 = F(s8) * F(v20); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 216: v_rsq_f32_e32 v19, v19
	if (ex) { v19 = U(inversesqrt(flush(F(v19)))); }
	// 217: v_rsq_f32_e32 v6, v35
	if (ex) { v6 = U(inversesqrt(flush(F(v35)))); }
	// 218: v_mad_f32 v0, v0, v11, v2
	if (ex) { precise float r0 = F(v0) * F(v11); precise float r1 = r0 + F(v2); v0 = U(r1); }
	// 219: v_mac_f32_e32 v15, s53, v8
	if (ex) { precise float r0 = F(s53) * F(v8); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 220: v_mac_f32_e32 v7, s33, v8
	if (ex) { precise float r0 = F(s33) * F(v8); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 221: v_mac_f32_e32 v3, s37, v8
	if (ex) { precise float r0 = F(s37) * F(v8); precise float r1 = r0 + F(v3); v3 = U(r1); }
	pos = vec4(F(v13), F(v9), F(v26), F(v27)); // 222: exp pos0 v13, v9, v26, v27 done
	// 223: v_mul_f32_e32 v2, v19, v34
	if (ex) { float r0 = esc_fmul(F(v19), F(v34)); v2 = U(r0); }
	// 224: v_mul_f32_e32 v1, v19, v21
	if (ex) { float r0 = esc_fmul(F(v19), F(v21)); v1 = U(r0); }
	// 225: v_mul_f32_e32 v10, v19, v32
	if (ex) { float r0 = esc_fmul(F(v19), F(v32)); v10 = U(r0); }
	// 226: v_mul_f32_e32 v11, v6, v38
	if (ex) { float r0 = esc_fmul(F(v6), F(v38)); v11 = U(r0); }
	// 227: v_mul_f32_e32 v16, v6, v16
	if (ex) { float r0 = esc_fmul(F(v6), F(v16)); v16 = U(r0); }
	// 228: v_mul_f32_e32 v6, v6, v46
	if (ex) { float r0 = esc_fmul(F(v6), F(v46)); v6 = U(r0); }
	// 229: v_subrev_f32_e32 v14, vcc_lo, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s106)); v14 = U(r0); }
	// 230: v_subrev_f32_e32 v8, s60, v20
	if (ex) { float r0 = esc_fsub(F(v20), F(s60)); v8 = U(r0); }
	// 231: v_subrev_f32_e32 v12, s61, v37
	if (ex) { float r0 = esc_fsub(F(v37), F(s61)); v12 = U(r0); }
	// 232: v_mac_f32_e32 v15, s52, v0
	if (ex) { precise float r0 = F(s52) * F(v0); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 233: v_mac_f32_e32 v7, s32, v0
	if (ex) { precise float r0 = F(s32) * F(v0); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 234: v_mad_f32 v0, s36, v0, v3
	if (ex) { precise float r0 = F(s36) * F(v0); precise float r1 = r0 + F(v3); v0 = U(r1); }
	// 235: v_cvt_pkrtz_f16_f32_e32 v2, v2, v39
	if (ex) { v2 = pkrtz(F(v2), F(v39)); }
	// 236: v_cvt_pkrtz_f16_f32_e32 v3, v1, v10
	if (ex) { v3 = pkrtz(F(v1), F(v10)); }
	// 237: v_cvt_pkrtz_f16_f32_e32 v1, v11, v16
	if (ex) { v1 = pkrtz(F(v11), F(v16)); }
	// 239: v_cvt_pkrtz_f16_f32_e32 v5, v5, v6
	if (ex) { v5 = pkrtz(F(v5), F(v6)); }
	// 240: v_cvt_pkrtz_f16_f32_e32 v4, v14, v4
	if (ex) { v4 = pkrtz(F(v14), F(v4)); }
	// 241: v_cvt_pkrtz_f16_f32_e32 v6, v8, v12
	if (ex) { v6 = pkrtz(F(v8), F(v12)); }
	// 242: v_mac_f32_e32 v7, s40, v15
	if (ex) { precise float r0 = F(s40) * F(v15); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 243: v_mac_f32_e32 v0, s41, v15
	if (ex) { precise float r0 = F(s41) * F(v15); precise float r1 = r0 + F(v0); v0 = U(r1); }
	par[0] = uvec4(v7, v0, v15, v41); // 244: exp param0 v7, v0, v15, v41
	par[1] = uvec4(v40, v6, v4, v5); // 245: exp param1 v40, v6, v4, v5
	par[2] = uvec4(v1, v3, v2, v29); // 246: exp param2 v1, v3, v2, v29
}
