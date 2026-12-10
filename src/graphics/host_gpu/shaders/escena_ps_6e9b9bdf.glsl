// GENERADO por tools/rn/escena/gen.py desde 6e9b9bdf94525063 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s88 = 0x3f733333u; // 6: s_mov_b32 s88, 0x3f733333
	// 8: s_load_dwordx2 vcc, s[72:73], 0xec
	s106 = ubo(0);
	s107 = ubo(1);
	// 9: s_load_dwordx4 s[68:71], s[72:73], 0x118
	s68 = ubo(2);
	s69 = ubo(3);
	s70 = ubo(4);
	s71 = ubo(5);
	// 10: s_load_dwordx16 s[0:15], s[72:73], 0x10
	s0 = ubo(6);
	s1 = ubo(7);
	s2 = ubo(8);
	s3 = ubo(9);
	s4 = ubo(10);
	s5 = ubo(11);
	s6 = ubo(12);
	s7 = ubo(13);
	s9 = ubo(14);
	s10 = ubo(15);
	s11 = ubo(16);
	s12 = ubo(17);
	s13 = ubo(18);
	s14 = ubo(19);
	s15 = ubo(20);
	// 18: s_load_dwordx2 s[78:79], s[72:73], 0x78
	s78 = ubo(21);
	s79 = ubo(22);
	// 19: s_load_dwordx2 s[80:81], s[72:73], 0x60
	s80 = ubo(23);
	s81 = ubo(24);
	// 20: s_load_dwordx2 s[82:83], s[72:73], 0xa8
	s82 = ubo(25);
	s83 = ubo(26);
	// 21: s_load_dwordx2 s[84:85], s[72:73], 0x138
	s84 = ubo(27);
	s85 = ubo(28);
	// 22: s_load_dword s86, s[72:73], 0xe0
	s86 = ubo(29);
	// 23: s_load_dword s87, s[72:73], 0xfc
	s87 = ubo(30);
	s91 = 0x42c80000u; // 24: s_mov_b32 s91, 0x42c80000
	// 25: s_load_dword s90, s[72:73], 0x54
	s90 = ubo(31);
	s89 = 0xbf666666u; // 26: s_mov_b32 s89, 0xbf666666
	m76 = ex; // 27: s_mov_b64 s[76:77], exec
	ex = esc_exec_vivo(); // 28: s_wqm_b64 exec, exec
	if (ex) v9 = imov(1, 1, 2); // 29: v_interp_mov_f32_e32 v9, p0, attr1.y
	if (ex) v6 = imov(1, 1, 0); // 30: v_interp_mov_f32_e32 v6, p10, attr1.y
	if (ex) v7 = imov(1, 2, 2); // 31: v_interp_mov_f32_e32 v7, p0, attr1.z
	if (ex) v10 = imov(1, 2, 0); // 32: v_interp_mov_f32_e32 v10, p10, attr1.z
	if (ex) v4 = imov(1, 1, 1); // 33: v_interp_mov_f32_e32 v4, p20, attr1.y
	if (ex) v8 = imov(1, 3, 2); // 34: v_interp_mov_f32_e32 v8, p0, attr1.w
	// 35: v_fma_mix_f32 v12, 1.0, v6, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v9 >> 16u)))); v12 = U(r0); }
	if (ex) v21 = imov(3, 1, 0); // 36: v_interp_mov_f32_e32 v21, p10, attr3.y
	// 37: v_fma_mix_f32 v13, 1.0, v10, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v7))); v13 = U(r0); }
	// 38: v_fma_mix_f32 v11, 1.0, v4, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v9 >> 16u)))); v11 = U(r0); }
	// 39: v_fma_mix_f32 v5, 1.0, v10, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v7 >> 16u)))); v5 = U(r0); }
	// 40: v_fma_mix_f32 v10, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v10 = U(r0); }
	// 41: v_fma_mix_f32 v6, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v6 = U(r0); }
	// 42: v_fma_mix_f32 v30, v0, v12, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v9 >> 16u))); v30 = U(r0); }
	if (ex) v12 = imov(1, 2, 1); // 43: v_interp_mov_f32_e32 v12, p20, attr1.z
	// 44: v_fma_mix_f32 v4, v0, v13, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v7)); v4 = U(r0); }
	// 45: v_fma_mix_f32 v29, v0, v10, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v9)); v29 = U(r0); }
	if (ex) v9 = imov(1, 3, 0); // 46: v_interp_mov_f32_e32 v9, p10, attr1.w
	// 47: v_mac_f32_e32 v30, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	if (ex) v11 = imov(1, 3, 1); // 48: v_interp_mov_f32_e32 v11, p20, attr1.w
	// 49: v_fma_mix_f32 v13, 1.0, v12, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v7))); v13 = U(r0); }
	// 50: v_fma_mix_f32 v14, 1.0, v12, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v7 >> 16u)))); v14 = U(r0); }
	// 51: v_fma_mix_f32 v12, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v12 = U(r0); }
	// 52: v_mac_f32_e32 v29, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 53: v_fma_mix_f32 v10, 1.0, v11, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v8))); v10 = U(r0); }
	// 54: v_mac_f32_e32 v4, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 55: v_fma_mix_f32 v13, 1.0, v11, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v8 >> 16u)))); v13 = U(r0); }
	if (ex) v11 = imov(3, 3, 1); // 56: v_interp_mov_f32_e32 v11, p20, attr3.w
	// 57: v_fma_mix_f32 v22, v0, v12, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v8 >> 16u))); v22 = U(r0); }
	if (ex) v12 = imov(3, 3, 0); // 58: v_interp_mov_f32_e32 v12, p10, attr3.w
	// 59: v_fma_mix_f32 v15, v0, v5, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v7 >> 16u))); v15 = U(r0); }
	// 61: v_rcp_f32_e32 v7, s87
	if (ex) { v7 = U((1.0 / flush(F(s87)))); }
	// 62: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 63: v_mac_f32_e32 v22, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 64: v_cvt_f32_ubyte0_e32 v13, v11
	if (ex) { v13 = U(float((v11 >> 0u) & 0xffu)); }
	// 65: v_cvt_f32_ubyte0_e32 v18, v12
	if (ex) { v18 = U(float((v12 >> 0u) & 0xffu)); }
	// 66: v_mac_f32_e32 v15, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 67: v_fma_mix_f32 v14, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v14 = U(r0); }
	if (ex) v9 = imov(3, 3, 2); // 68: v_interp_mov_f32_e32 v9, p0, attr3.w
	// 69: v_mov_b32_e32 v59, 0x3f4ccccd
	if (ex) { v59 = 0x3f4ccccdu; }
	// 70: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 71: v_mov_b32_e32 v58, 0
	if (ex) { v58 = 0x00000000u; }
	// 72: v_fma_mix_f32 v16, v0, v14, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v8)); v16 = U(r0); }
	// 73: v_cvt_f32_ubyte0_e32 v8, v9
	if (ex) { v8 = U(float((v9 >> 0u) & 0xffu)); }
	// 74: v_cvt_f32_ubyte1_e32 v14, v9
	if (ex) { v14 = U(float((v9 >> 8u) & 0xffu)); }
	// 75: v_cvt_f32_ubyte2_e32 v9, v9
	if (ex) { v9 = U(float((v9 >> 16u) & 0xffu)); }
	// 76: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 77: v_mac_f32_e32 v16, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 78: v_mul_f32_e32 v5, 0x3b808081, v8
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v8)); v5 = U(r0); }
	// 79: v_mul_f32_e32 v6, 0x3b808081, v14
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v14)); v6 = U(r0); }
	// 80: v_cvt_f32_ubyte1_e32 v10, v12
	if (ex) { v10 = U(float((v12 >> 8u) & 0xffu)); }
	// 81: v_mul_f32_e32 v9, 0x3b808081, v9
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v9)); v9 = U(r0); }
	if (ex) v14 = imov(3, 0, 1); // 82: v_interp_mov_f32_e32 v14, p20, attr3.x
	// 83: v_mad_f32 v19, 0x3b808081, v13, -v5
	if (ex) { precise float r0 = F(0x3b808081u) * F(v13); precise float r1 = r0 + (-F(v5)); v19 = U(r1); }
	if (ex) v13 = imov(3, 0, 0); // 84: v_interp_mov_f32_e32 v13, p10, attr3.x
	// 85: v_mad_f32 v10, 0x3b808081, v10, -v6
	if (ex) { precise float r0 = F(0x3b808081u) * F(v10); precise float r1 = r0 + (-F(v6)); v10 = U(r1); }
	// 86: v_mad_f32 v20, 0x3b808081, v18, -v5
	if (ex) { precise float r0 = F(0x3b808081u) * F(v18); precise float r1 = r0 + (-F(v5)); v20 = U(r1); }
	// 87: v_cvt_f32_ubyte2_e32 v18, v12
	if (ex) { v18 = U(float((v12 >> 16u) & 0xffu)); }
	if (ex) v12 = imov(3, 0, 2); // 88: v_interp_mov_f32_e32 v12, p0, attr3.x
	// 89: v_cvt_f32_ubyte1_e32 v8, v11
	if (ex) { v8 = U(float((v11 >> 8u) & 0xffu)); }
	// 90: v_cvt_f32_ubyte2_e32 v11, v11
	if (ex) { v11 = U(float((v11 >> 16u) & 0xffu)); }
	// 91: v_mac_f32_e32 v5, v20, v0
	if (ex) { precise float r0 = F(v20) * F(v0); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 92: v_mad_f32 v23, 0x3b808081, v18, -v9
	if (ex) { precise float r0 = F(0x3b808081u) * F(v18); precise float r1 = r0 + (-F(v9)); v23 = U(r1); }
	// 93: v_fma_mix_f32 v18, 1.0, v14, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v18 = U(r0); }
	// 94: v_fma_mix_f32 v14, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v14 = U(r0); }
	// 95: v_mad_f32 v8, 0x3b808081, v8, -v6
	if (ex) { precise float r0 = F(0x3b808081u) * F(v8); precise float r1 = r0 + (-F(v6)); v8 = U(r1); }
	// 96: v_mac_f32_e32 v5, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 97: v_mad_f32 v19, 0x3b808081, v11, -v9
	if (ex) { precise float r0 = F(0x3b808081u) * F(v11); precise float r1 = r0 + (-F(v9)); v19 = U(r1); }
	// 98: v_fma_mix_f32 v11, 1.0, v13, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v12 >> 16u)))); v11 = U(r0); }
	// 99: v_fma_mix_f32 v13, 1.0, v13, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v12))); v13 = U(r0); }
	// 100: v_mac_f32_e32 v9, v23, v0
	if (ex) { precise float r0 = F(v23) * F(v0); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 101: v_mac_f32_e32 v6, v10, v0
	if (ex) { precise float r0 = F(v10) * F(v0); precise float r1 = r0 + F(v6); v6 = U(r1); }
	if (ex) v10 = imov(3, 2, 2); // 102: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 103: v_fma_mix_f32 v24, v0, v11, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v12 >> 16u))); v24 = U(r0); }
	if (ex) v11 = imov(3, 1, 1); // 104: v_interp_mov_f32_e32 v11, p20, attr3.y
	// 105: v_fma_mix_f32 v23, v0, v13, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v12)); v23 = U(r0); }
	if (ex) v13 = imov(3, 1, 2); // 106: v_interp_mov_f32_e32 v13, p0, attr3.y
	// 107: v_mac_f32_e32 v9, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 108: v_rcp_f32_e32 v12, s71
	if (ex) { v12 = U((1.0 / flush(F(s71)))); }
	// 109: v_mac_f32_e32 v24, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	if (ex) v14 = imov(3, 2, 0); // 110: v_interp_mov_f32_e32 v14, p10, attr3.z
	// 111: v_fma_mix_f32 v19, 1.0, v21, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v13))); v19 = U(r0); }
	// 112: v_fma_mix_f32 v25, 1.0, v21, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v13 >> 16u)))); v25 = U(r0); }
	// 113: v_mac_f32_e32 v23, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 114: v_fma_mix_f32 v18, 1.0, v11, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v13 >> 16u)))); v18 = U(r0); }
	// 115: v_mac_f32_e32 v6, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 116: v_fma_mix_f32 v26, v0, v19, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v13)); v26 = U(r0); }
	if (ex) v19 = imov(3, 2, 1); // 117: v_interp_mov_f32_e32 v19, p20, attr3.z
	// 118: v_fma_mix_f32 v27, v0, v25, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v13 >> 16u))); v27 = U(r0); }
	// 119: v_fma_mix_f32 v8, 1.0, v11, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v13))); v8 = U(r0); }
	// 120: v_fma_mix_f32 v11, 1.0, v14, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	// 121: v_fma_mix_f32 v14, 1.0, v14, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v10))); v14 = U(r0); }
	// 122: v_fma_mix_f32 v13, 1.0, v19, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v10))); v13 = U(r0); }
	// 123: v_mac_f32_e32 v27, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 124: v_mac_f32_e32 v26, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 125: v_fma_mix_f32 v8, 1.0, v19, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v10 >> 16u)))); v8 = U(r0); }
	// 126: v_fma_mix_f32 v28, v0, v14, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v10)); v28 = U(r0); }
	// 127: image_sample v17, v[15:16], s[24:31], s[64:67] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v15), F(v16))); if (ex) { v17 = U(r[2]); } }
	// 128: v_mul_f32_e32 v14, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v14 = U(r0); }
	// 129: image_sample v20, v[15:16], s[32:39], s[64:67] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v15), F(v16))); if (ex) { v20 = U(r[2]); } }
	// 130: v_mad_f32 v45, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 131: v_mac_f32_e32 v28, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 132: v_mad_f32 v48, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 133: v_mac_f32_e64 v14, -v23, v26
	if (ex) { precise float r0 = (-F(v23)) * F(v26); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 134: v_mul_f32_sdwa v21, s85, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s85), F(v12)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 135: v_mad_f32 v37, vcc_hi, v9, vcc_lo
	if (ex) { precise float r0 = F(s107) * F(v9); precise float r1 = r0 + F(s106); v37 = U(r1); }
	// 136: s_load_dwordx2 vcc, s[74:75], 0x2d0
	s106 = ubo(32);
	s107 = ubo(33);
	// 137: v_mul_f32_e32 v9, v23, v28
	if (ex) { float r0 = esc_fmul(F(v23), F(v28)); v9 = U(r0); }
	// 139: v_add_f32_e32 v35, vcc_lo, v29
	if (ex) { float r0 = esc_fadd(F(s106), F(v29)); v35 = U(r0); }
	// 140: v_add_f32_e32 v38, vcc_hi, v30
	if (ex) { float r0 = esc_fadd(F(s107), F(v30)); v38 = U(r0); }
	// 141: v_sub_f32_e32 v32, s84, v21
	if (ex) { float r0 = esc_fsub(F(s84), F(v21)); v32 = U(r0); }
	// 142: v_fma_mix_f32 v25, v0, v11, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v10 >> 16u))); v25 = U(r0); }
	if (ex) v11 = imov(2, 0, 2); // 143: v_interp_mov_f32_e32 v11, p0, attr2.x
	// 144: v_sub_f32_e32 v5, vcc_lo, v35
	if (ex) { float r0 = esc_fsub(F(s106), F(v35)); v5 = U(r0); }
	// 145: s_load_dword vcc_lo, s[74:75], 0x2d8
	s106 = ubo(34);
	// 146: v_subrev_f32_e32 v13, s13, v35
	if (ex) { float r0 = esc_fsub(F(v35), F(s13)); v13 = U(r0); }
	// 148: v_add_f32_e32 v39, vcc_lo, v4
	if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v39 = U(r0); }
	// 149: v_sub_f32_e32 v4, vcc_hi, v38
	if (ex) { float r0 = esc_fsub(F(s107), F(v38)); v4 = U(r0); }
	// 150: v_mul_f32_e32 v12, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v12 = U(r0); }
	// 151: v_cvt_f32_i32_e32 v11, v11
	if (ex) { v11 = U(float(int(v11))); }
	// 152: v_mac_f32_e64 v9, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 153: v_subrev_f32_e32 v6, s14, v38
	if (ex) { float r0 = esc_fsub(F(v38), F(s14)); v6 = U(r0); }
	// 154: v_mul_f32_e32 v18, 0.5, v35
	if (ex) { float r0 = esc_fmul(F(0x3f000000u), F(v35)); v18 = U(r0); }
	// 155: v_mac_f32_e32 v12, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 156: v_mul_f32_e32 v19, 0.5, v39
	if (ex) { float r0 = esc_fmul(F(0x3f000000u), F(v39)); v19 = U(r0); }
	// 157: v_mul_f32_e32 v30, v11, v9
	if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v30 = U(r0); }
	// 158: v_sub_f32_e32 v9, vcc_lo, v39
	if (ex) { float r0 = esc_fsub(F(s106), F(v39)); v9 = U(r0); }
	// 159: s_load_dword vcc_lo, s[72:73], 0x80
	s106 = ubo(35);
	// 160: v_mul_f32_e32 v29, v11, v14
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); v29 = U(r0); }
	// 161: v_mul_f32_e32 v14, s10, v13
	if (ex) { float r0 = esc_fmul(F(s10), F(v13)); v14 = U(r0); }
	// 162: image_sample v10, v[18:19], s[56:63], s[64:67] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v18), F(v19))); if (ex) { v10 = U(r[2]); } }
	// 163: v_mac_f32_e32 v12, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 165: v_rcp_f32_e32 v50, vcc_lo
	if (ex) { v50 = U((1.0 / flush(F(s106)))); }
	// 166: s_load_dword vcc_lo, s[72:73], 0xb0
	s106 = ubo(36);
	// 167: v_mac_f32_e32 v14, s11, v6
	if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 169: v_rcp_f32_e32 v49, vcc_lo
	if (ex) { v49 = U((1.0 / flush(F(s106)))); }
	// 170: s_load_dword vcc_lo, s[72:73], 0x128
	s106 = ubo(37);
	// 171: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 173: v_rcp_f32_e32 v34, vcc_lo
	if (ex) { v34 = U((1.0 / flush(F(s106)))); }
	s106 = 0x3d4ccccdu; // 174: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 175: v_mac_f32_e32 v25, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 176: v_mul_f32_e32 v8, v24, v26
	if (ex) { float r0 = esc_fmul(F(v24), F(v26)); v8 = U(r0); }
	// 177: v_mac_f32_e64 v8, -v22, v28
	if (ex) { precise float r0 = (-F(v22)) * F(v28); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 178: v_mul_f32_e32 v31, v11, v8
	if (ex) { float r0 = esc_fmul(F(v11), F(v8)); v31 = U(r0); }
	// 179: v_mul_f32_e32 v11, s4, v13
	if (ex) { float r0 = esc_fmul(F(s4), F(v13)); v11 = U(r0); }
	// 180: v_subrev_f32_e32 v8, s15, v39
	if (ex) { float r0 = esc_fsub(F(v39), F(s15)); v8 = U(r0); }
	// 181: v_mad_f32 v13, s5, v6, v11
	if (ex) { precise float r0 = F(s5) * F(v6); precise float r1 = r0 + F(v11); v13 = U(r1); }
	// 182: v_rsq_f32_e32 v6, v12
	if (ex) { v6 = U(inversesqrt(flush(F(v12)))); }
	// 183: v_mac_f32_e32 v14, s12, v8
	if (ex) { precise float r0 = F(s12) * F(v8); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 185: v_subrev_f32_e32 v55, s78, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s78)); v55 = U(r0); }
	// 187: v_sub_f32_e32 v51, v20, v48
	if (ex) { float r0 = esc_fsub(F(v20), F(v48)); v51 = U(r0); }
	// 188: v_mac_f32_e32 v13, s6, v8
	if (ex) { precise float r0 = F(s6) * F(v8); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 189: v_mul_f32_e32 v12, v6, v5
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); v12 = U(r0); }
	// 190: v_mad_f32 v14, s1, v14, s3
	if (ex) { precise float r0 = F(s1) * F(v14); precise float r1 = r0 + F(s3); v14 = U(r1); }
	// 191: v_mul_f32_e32 v8, v6, v4
	if (ex) { float r0 = esc_fmul(F(v6), F(v4)); v8 = U(r0); }
	// 192: v_mul_f32_e32 v9, v6, v9
	if (ex) { float r0 = esc_fmul(F(v6), F(v9)); v9 = U(r0); }
	// 193: v_mad_f32 v13, s0, v13, s2
	if (ex) { precise float r0 = F(s0) * F(v13); precise float r1 = r0 + F(s2); v13 = U(r1); }
	// 194: image_sample v[4:6], v[18:19], s[48:55], s[64:67] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v18), F(v19))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 195: v_mul_f32_e32 v11, v26, v12
	if (ex) { float r0 = esc_fmul(F(v26), F(v12)); v11 = U(r0); }
	// 196: v_sub_f32_e32 v17, v17, v20
	if (ex) { float r0 = esc_fsub(F(v17), F(v20)); v17 = U(r0); }
	// 197: v_mul_f32_e32 v36, v30, v12
	if (ex) { float r0 = esc_fmul(F(v30), F(v12)); v36 = U(r0); }
	// 198: v_mul_f32_e32 v40, v22, v12
	if (ex) { float r0 = esc_fmul(F(v22), F(v12)); v40 = U(r0); }
	// 199: image_sample v[12:14], v[13:14], s[40:47], s[20:23] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 200: v_mac_f32_e32 v11, v8, v27
	if (ex) { precise float r0 = F(v8) * F(v27); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 201: v_mad_f32 v41, v31, v8, v36
	if (ex) { precise float r0 = F(v31) * F(v8); precise float r1 = r0 + F(v36); v41 = U(r1); }
	// 202: v_mac_f32_e32 v40, v8, v23
	if (ex) { precise float r0 = F(v8) * F(v23); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 203: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 204: v_mad_f32 v47, v28, v9, v11
	if (ex) { precise float r0 = F(v28) * F(v9); precise float r1 = r0 + F(v11); v47 = U(r1); }
	// 205: v_mac_f32_e32 v41, v9, v29
	if (ex) { precise float r0 = F(v9) * F(v29); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 206: v_mac_f32_e32 v40, v9, v24
	if (ex) { precise float r0 = F(v9) * F(v24); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 207: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 208: v_mul_f32_e32 v11, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v11 = U(r0); }
	// 209: v_mac_f32_e32 v11, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 211: v_subrev_f32_e32 v36, s68, v10
	if (ex) { float r0 = esc_fsub(F(v10), F(s68)); v36 = U(r0); }
	// 212: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 213: v_mad_f32 v52, v40, v40, v11
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v11); v52 = U(r1); }
	// 214: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 215: v_rsq_f32_e32 v52, v52
	if (ex) { v52 = U(inversesqrt(flush(F(v52)))); }
	// 216: v_mul_f32_e32 v53, v52, v47
	if (ex) { float r0 = esc_fmul(F(v52), F(v47)); v53 = U(r0); }
	// 218: v_subrev_f32_e32 v6, s82, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s82)); v6 = U(r0); }
	// 220: v_mad_f32 v12, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v12 = U(r1); }
	// 221: v_mad_f32 v54, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v54 = U(r1); }
	// 222: v_mad_f32 v47, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 223: v_mul_f32_e32 v14, s79, v55
	if (ex) { float r0 = esc_fmul(F(s79), F(v55)); v14 = U(r0); }
	// 224: v_sub_f32_e32 v13, v20, v45
	if (ex) { float r0 = esc_fsub(F(v20), F(v45)); v13 = U(r0); }
	// 225: v_mul_f32_e32 v57, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v57 = U(r0); }
	// 226: v_mul_f32_e32 v55, v54, v54
	if (ex) { float r0 = esc_fmul(F(v54), F(v54)); v55 = U(r0); }
	// 227: v_mul_f32_e32 v56, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v56 = U(r0); }
	// 228: v_mul_f32_e32 v6, s83, v6
	if (ex) { float r0 = esc_fmul(F(s83), F(v6)); v6 = U(r0); }
	// 229: v_mad_f32 v13, -v50, v13, 1.0 clamp
	if (ex) { precise float r0 = (-F(v50)) * F(v13); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v13 = U(cl); }
	// 230: v_bfi_b32 v12, 0x80000000, v12, v57
	if (ex) { v12 = ((0x80000000u & v12) | (~0x80000000u & v57)); }
	// 231: v_subrev_f32_e32 v57, s80, v20
	if (ex) { float r0 = esc_fsub(F(v20), F(s80)); v57 = U(r0); }
	// 232: v_bfi_b32 v55, 0x80000000, v54, v55
	if (ex) { v55 = ((0x80000000u & v54) | (~0x80000000u & v55)); }
	// 233: v_bfi_b32 v47, 0x80000000, v47, v56
	if (ex) { v47 = ((0x80000000u & v47) | (~0x80000000u & v56)); }
	// 234: v_mac_f32_e32 v51, v17, v13
	if (ex) { precise float r0 = F(v17) * F(v13); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 235: v_mul_f32_e32 v54, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v54 = U(r0); }
	// 236: v_mul_f32_sdwa v20, s81, v57 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s81), F(v57)); float om = esc_fmul(r0, 2.0); v20 = U(om); }
	// 237: v_mad_f32 v55, 0x3e4ccccd, v55, -s70
	if (ex) { precise float r0 = F(0x3e4ccccdu) * F(v55); precise float r1 = r0 + (-F(s70)); v55 = U(r1); }
	// 238: v_mul_f32_e32 v17, s12, v47
	if (ex) { float r0 = esc_fmul(F(s12), F(v47)); v17 = U(r0); }
	// 239: v_mul_f32_e32 v33, s10, v47
	if (ex) { float r0 = esc_fmul(F(s10), F(v47)); v33 = U(r0); }
	// 240: v_mac_f32_e32 v54, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 241: v_mad_f32 v56, 2.0, v14, -v20
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + (-F(v20)); v56 = U(r1); }
	// 242: v_mul_f32_sdwa v34, v34, v55 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v34), F(v55)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 243: v_sub_f32_e32 v47, 1.0, v54
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v54)); v47 = U(r0); }
	// 244: v_mad_f32 v14, v13, v56, v20
	if (ex) { precise float r0 = F(v13) * F(v56); precise float r1 = r0 + F(v20); v14 = U(r1); }
	// 245: v_mul_f32_e32 v13, s69, v36
	if (ex) { float r0 = esc_fmul(F(s69), F(v36)); v13 = U(r0); }
	// 246: v_mad_f32 v36, v34, v32, v21
	if (ex) { precise float r0 = F(v34) * F(v32); precise float r1 = r0 + F(v21); v36 = U(r1); }
	// 247: v_mad_f32 v34, -v49, v51, 1.0 clamp
	if (ex) { precise float r0 = (-F(v49)) * F(v51); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v34 = U(cl); }
	// 248: v_sqrt_f32_e32 v32, v47
	if (ex) { v32 = U(sqrt(flush(F(v47)))); }
	// 249: v_mad_f32 v21, 2.0, v6, -v14
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + (-F(v14)); v21 = U(r1); }
	// 250: v_mul_f32_e32 v47, 2.0, v6
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v6)); v47 = U(r0); }
	m106 = ex && !(F(v36) <= F(s106)); // 251: v_cmp_nle_f32_sdwa vcc, v36, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 252: v_mac_f32_e32 v17, s9, v32
	if (ex) { precise float r0 = F(s9) * F(v32); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 253: v_mac_f32_e32 v14, v21, v34
	if (ex) { precise float r0 = F(v21) * F(v34); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 254: v_mac_f32_e32 v33, s7, v32
	if (ex) { precise float r0 = F(s7) * F(v32); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 255: v_cndmask_b32_e32 v21, 0, v36, vcc
	if (ex) { v21 = (m106 ? v36 : 0x00000000u); }
	// 256: v_sub_f32_e32 v32, v37, v14
	if (ex) { float r0 = esc_fsub(F(v37), F(v14)); v32 = U(r0); }
	// 257: v_mad_f32 v34, s4, v12, v33
	if (ex) { precise float r0 = F(s4) * F(v12); precise float r1 = r0 + F(v33); v34 = U(r1); }
	// 258: v_mad_f32 v33, s6, v12, v17
	if (ex) { precise float r0 = F(s6) * F(v12); precise float r1 = r0 + F(v17); v33 = U(r1); }
	m6 = ex && (F(s88) <= F(v21)); // 259: v_cmp_le_f32_sdwa s[6:7], s88, v21 src0_sel:DWORD src1_sel:DWORD
	// 260: v_max_f32_e32 v12, 0, v32
	if (ex) { v12 = U(fmax_e(F(0x00000000u), F(v32))); }
	// 261: v_mad_f32 v20, v7, v32, 1.0 clamp
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 262: v_mul_f32_sdwa v17, s91, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s91), F(v32)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 263: v_cndmask_b32_e64 v21, v21, 1.0, s[6:7]
	if (ex) { v21 = (m6 ? 0x3f800000u : v21); }
	// 264: v_mul_f32_e32 v32, s86, v12
	if (ex) { float r0 = esc_fmul(F(s86), F(v12)); v32 = U(r0); }
	// 265: v_mad_f32 v12, -0.5, v12, -v14
	if (ex) { precise float r0 = F(0xbf000000u) * F(v12); precise float r1 = r0 + (-F(v14)); v12 = U(r1); }
	m4 = ex && (F(s88) <= F(v21)); // 266: v_cmp_le_f32_sdwa s[4:5], s88, v21 src0_sel:DWORD src1_sel:DWORD
	// 267: v_mul_f32_e32 v32, 0xbfb8aa3b, v32
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v32)); v32 = U(r0); }
	// 268: v_cndmask_b32_e64 v21, v21, 1.0, s[4:5]
	if (ex) { v21 = (m4 ? 0x3f800000u : v21); }
	// 269: v_exp_f32_e32 v32, v32
	if (ex) { v32 = U(exp2(flush(F(v32)))); }
	m0 = ex && (F(s88) <= F(v21)); // 270: v_cmp_le_f32_sdwa s[0:1], s88, v21 src0_sel:DWORD src1_sel:DWORD
	// 271: v_sub_f32_e32 v32, v20, v32
	if (ex) { float r0 = esc_fsub(F(v20), F(v32)); v32 = U(r0); }
	// 272: v_cndmask_b32_e64 v20, v21, 1.0, s[0:1]
	if (ex) { v20 = (m0 ? 0x3f800000u : v21); }
	m106 = ex && (F(0xbf800000u) >= F(v32)); // 273: v_cmp_ge_f32_e32 vcc, -1.0, v32
	m8 = ex && (F(0x3f800000u) <= F(v32)); // 274: v_cmp_le_f32_sdwa s[8:9], 1.0, v32 src0_sel:DWORD src1_sel:DWORD
	// 275: v_fma_f32 v21, 0.5, v32, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v32), F(0x3f000000u)); v21 = U(r0); }
	m2 = ex && (F(s88) <= F(v20)); // 276: v_cmp_le_f32_sdwa s[2:3], s88, v20 src0_sel:DWORD src1_sel:DWORD
	m106 = m106 || m8; // 277: s_or_b64 vcc, vcc, s[8:9]
	// 278: v_cndmask_b32_e32 v17, v17, v21, vcc
	if (ex) { v17 = (m106 ? v21 : v17); }
	// 279: v_cndmask_b32_e64 v32, v20, 1.0, s[2:3]
	if (ex) { v32 = (m2 ? 0x3f800000u : v20); }
	// 280: v_mac_f32_e32 v14, v12, v17
	if (ex) { precise float r0 = F(v12) * F(v17); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 281: v_mad_f32 v13, 2.0, v13, -v14
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + (-F(v14)); v13 = U(r1); }
	// 282: v_mac_f32_e32 v14, v13, v36
	if (ex) { precise float r0 = F(v13) * F(v36); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 283: v_mul_f32_sdwa v12, s90, v14 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s90), F(v14)); float om = esc_fmul(r0, 0.5); v12 = U(om); }
	// 284: v_mad_f32 v20, v53, v12, v15
	if (ex) { precise float r0 = F(v53) * F(v12); precise float r1 = r0 + F(v15); v20 = U(r1); }
	// 285: v_mul_f32_sdwa v12, v52, -v12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v52), (-F(v12))); v12 = U(r0); }
	// 286: v_mad_f32 v21, v12, v41, v16
	if (ex) { precise float r0 = F(v12) * F(v41); precise float r1 = r0 + F(v16); v21 = U(r1); }
	// 287: image_sample v[12:14], v[20:21], s[24:31], s[64:67] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v20), F(v21))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 288: image_sample v[15:17], v[20:21], s[32:39], s[64:67] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v20), F(v21))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 290: v_subrev_f32_e32 v51, s78, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s78)); v51 = U(r0); }
	// 292: v_subrev_f32_e32 v52, s80, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s80)); v52 = U(r0); }
	// 293: v_sub_f32_e32 v45, v17, v45
	if (ex) { float r0 = esc_fsub(F(v17), F(v45)); v45 = U(r0); }
	// 294: v_sub_f32_e32 v53, v14, v17
	if (ex) { float r0 = esc_fsub(F(v14), F(v17)); v53 = U(r0); }
	// 295: v_sub_f32_e32 v40, v17, v48
	if (ex) { float r0 = esc_fsub(F(v17), F(v48)); v40 = U(r0); }
	// 296: v_mul_f32_sdwa v14, s81, v52 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s81), F(v52)); float om = esc_fmul(r0, 2.0); v14 = U(om); }
	// 297: v_mad_f32 v17, -v50, v45, 1.0 clamp
	if (ex) { precise float r0 = (-F(v50)) * F(v45); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	// 298: v_mul_f32_e32 v45, v50, v45
	if (ex) { float r0 = esc_fmul(F(v50), F(v45)); v45 = U(r0); }
	// 299: v_mul_f32_e32 v50, s79, v51
	if (ex) { float r0 = esc_fmul(F(s79), F(v51)); v50 = U(r0); }
	// 300: v_mac_f32_e32 v40, v53, v17
	if (ex) { precise float r0 = F(v53) * F(v17); precise float r1 = r0 + F(v40); v40 = U(r1); }
	m12 = ex && (F(s88) <= F(v45)); // 301: v_cmp_le_f32_sdwa s[12:13], s88, v45 src0_sel:DWORD src1_sel:DWORD
	// 302: v_mad_f32 v48, 2.0, v50, -v14
	if (ex) { precise float r0 = F(0x40000000u) * F(v50); precise float r1 = r0 + (-F(v14)); v48 = U(r1); }
	// 303: v_mul_f32_e32 v52, 2.0, v50
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v50)); v52 = U(r0); }
	// 304: v_mad_f32 v45, -v49, v40, 1.0 clamp
	if (ex) { precise float r0 = (-F(v49)) * F(v40); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v45 = U(cl); }
	// 305: v_mul_f32_e32 v50, v49, v40
	if (ex) { float r0 = esc_fmul(F(v49), F(v40)); v50 = U(r0); }
	// 306: v_cndmask_b32_e64 v49, v17, 0, s[12:13]
	if (ex) { v49 = (m12 ? 0x00000000u : v17); }
	// 307: v_mad_f32 v17, v17, v48, v14
	if (ex) { precise float r0 = F(v17) * F(v48); precise float r1 = r0 + F(v14); v17 = U(r1); }
	m8 = ex && (F(s88) <= F(v50)); // 308: v_cmp_le_f32_sdwa s[8:9], s88, v50 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x3f733333u) <= F(v49)); // 309: v_cmp_le_f32_e32 vcc, 0x3f733333, v49
	// 310: v_mad_f32 v48, 2.0, v6, -v17
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + (-F(v17)); v48 = U(r1); }
	// 311: v_cndmask_b32_e64 v6, v45, 0, s[8:9]
	if (ex) { v6 = (m8 ? 0x00000000u : v45); }
	// 312: v_cndmask_b32_sdwa v50, v49, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v50 = (m106 ? 0x3f800000u : v49); }
	// 313: v_mac_f32_e32 v17, v48, v45
	if (ex) { precise float r0 = F(v48) * F(v45); precise float r1 = r0 + F(v17); v17 = U(r1); }
	m10 = ex && (F(s88) <= F(v6)); // 314: v_cmp_le_f32_sdwa s[10:11], s88, v6 src0_sel:DWORD src1_sel:DWORD
	// 315: v_sub_f32_e32 v45, v37, v17
	if (ex) { float r0 = esc_fsub(F(v37), F(v17)); v45 = U(r0); }
	// 316: v_cndmask_b32_e64 v17, v6, 1.0, s[10:11]
	if (ex) { v17 = (m10 ? 0x3f800000u : v6); }
	m106 = m10 || m106; // 317: s_or_b64 vcc, s[10:11], vcc
	// 318: v_mad_f32 v6, v7, v45, 1.0 clamp
	if (ex) { precise float r0 = F(v7) * F(v45); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v6 = U(cl); }
	// 319: v_max_f32_e32 v7, 0, v45
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v45))); }
	m14 = ex && (F(s88) <= F(v17)); // 320: v_cmp_le_f32_sdwa s[14:15], s88, v17 src0_sel:DWORD src1_sel:DWORD
	// 321: v_mul_f32_e32 v7, s86, v7
	if (ex) { float r0 = esc_fmul(F(s86), F(v7)); v7 = U(r0); }
	// 322: v_cndmask_b32_e64 v49, v17, 1.0, s[14:15]
	if (ex) { v49 = (m14 ? 0x3f800000u : v17); }
	// 323: v_mul_f32_e32 v7, 0xbfb8aa3b, v7
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v7)); v7 = U(r0); }
	// 324: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 325: v_sub_f32_e32 v6, v6, v7
	if (ex) { float r0 = esc_fsub(F(v6), F(v7)); v6 = U(r0); }
	m10 = ex && (F(s89) >= F(v6)); // 326: v_cmp_ge_f32_sdwa s[10:11], s89, v6 src0_sel:DWORD src1_sel:DWORD
	// 327: v_fma_f32 v6, 0.5, v6, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); v6 = U(r0); }
	// 328: v_cndmask_b32_e64 v6, v6, 0, s[10:11]
	if (ex) { v6 = (m10 ? 0x00000000u : v6); }
	m24 = ex && (F(s88) <= F(v6)); // 329: v_cmp_le_f32_sdwa s[24:25], s88, v6 src0_sel:DWORD src1_sel:DWORD
	// 330: v_cndmask_b32_e64 v6, v6, 1.0, s[24:25]
	if (ex) { v6 = (m24 ? 0x3f800000u : v6); }
	m106 = m24 || m106; // 331: s_or_b64 vcc, s[24:25], vcc
	m6 = !(m6 || m106); // 332: s_nor_b64 s[6:7], s[6:7], vcc
	m106 = m14 || m12; // 333: s_or_b64 vcc, s[14:15], s[12:13]
	m12 = ex && (F(s88) <= F(v6)); // 334: v_cmp_le_f32_sdwa s[12:13], s88, v6 src0_sel:DWORD src1_sel:DWORD
	// 335: v_cndmask_b32_e64 v6, v6, 1.0, s[12:13]
	if (ex) { v6 = (m12 ? 0x3f800000u : v6); }
	m106 = m12 || m106; // 336: s_or_b64 vcc, s[12:13], vcc
	m106 = m4 || m106; // 337: s_or_b64 vcc, s[4:5], vcc
	m4 = ex && (F(s88) <= F(v6)); // 338: v_cmp_le_f32_sdwa s[4:5], s88, v6 src0_sel:DWORD src1_sel:DWORD
	// 339: v_cndmask_b32_sdwa v55, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v55 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m4 || m8; // 340: s_or_b64 vcc, s[4:5], s[8:9]
	// 341: v_cndmask_b32_e64 v45, v6, 1.0, s[4:5]
	if (ex) { v45 = (m4 ? 0x3f800000u : v6); }
	m106 = m0 || m106; // 342: s_or_b64 vcc, s[0:1], vcc
	// 343: v_cndmask_b32_sdwa v51, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v51 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m2 || m10; // 344: s_or_b64 vcc, s[2:3], s[10:11]
	// 345: v_cndmask_b32_sdwa v48, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v48 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = ex; ex = ex && m6; // 346: s_and_saveexec_b64 vcc, s[6:7]
	// 350: image_sample v[9:11], v[20:21], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 353: image_sample v[6:8], v[20:21], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v20), F(v21))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 354: v_mov_b32_e32 v46, v16
	if (ex) { v46 = v16; }
	// 355: v_mov_b32_e32 v59, v15
	if (ex) { v59 = v15; }
	// 356: v_mov_b32_e32 v42, v14
	if (ex) { v42 = v14; }
	// 358: v_mad_f32 v58, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v58 = U(r1); }
	// 359: v_mad_f32 v43, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 360: v_mul_f32_e32 v6, v58, v58
	if (ex) { float r0 = esc_fmul(F(v58), F(v58)); v6 = U(r0); }
	// 361: v_mac_f32_e32 v6, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 362: v_sub_f32_e32 v6, 1.0, v6
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
	// 363: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 364: v_sqrt_f32_e32 v44, v6
	if (ex) { v44 = U(sqrt(flush(F(v6)))); }
	ex = m106; // 365: s_mov_b64 exec, vcc
	// 366: v_mov_b32_e32 v53, 0
	if (ex) { v53 = 0x00000000u; }
	// 367: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 368: v_mov_b32_e32 v54, 1.0
	if (ex) { v54 = 0x3f800000u; }
	// 369: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 370: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 371: v_mov_b32_e32 v56, 0
	if (ex) { v56 = 0x00000000u; }
	// 372: v_mov_b32_e32 v57, 1.0
	if (ex) { v57 = 0x3f800000u; }
	// 373: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	// 374: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 375: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	ex = ex && (0x00000000u != v55); // 376: v_cmpx_ne_u32_e32 0, v55
	// 380: image_sample v[15:17], v[20:21], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v20), F(v21))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 382: v_mov_b32_e32 v53, v52
	if (ex) { v53 = v52; }
	// 383: v_mov_b32_e32 v54, v13
	if (ex) { v54 = v13; }
	// 384: v_mov_b32_e32 v6, v12
	if (ex) { v6 = v12; }
	// 386: image_sample v[12:14], v[20:21], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v20), F(v21))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 388: v_mad_f32 v7, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 389: v_mad_f32 v56, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v56 = U(r1); }
	// 390: v_mul_f32_e32 v12, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v12 = U(r0); }
	// 391: v_mac_f32_e32 v12, v56, v56
	if (ex) { precise float r0 = F(v56) * F(v56); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 392: v_sub_f32_e32 v12, 1.0, v12
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v12)); v12 = U(r0); }
	// 393: v_max_f32_e32 v12, 0, v12
	if (ex) { v12 = U(fmax_e(F(0x00000000u), F(v12))); }
	// 394: v_sqrt_f32_e32 v57, v12
	if (ex) { v57 = U(sqrt(flush(F(v12)))); }
	ex = m106; // 395: s_mov_b64 exec, vcc
	// 396: v_sub_f32_e32 v7, v7, v58
	if (ex) { float r0 = esc_fsub(F(v7), F(v58)); v7 = U(r0); }
	// 397: v_sub_f32_e32 v20, v56, v43
	if (ex) { float r0 = esc_fsub(F(v56), F(v43)); v20 = U(r0); }
	// 398: v_sub_f32_e32 v21, v57, v44
	if (ex) { float r0 = esc_fsub(F(v57), F(v44)); v21 = U(r0); }
	// 399: v_sub_f32_e32 v12, v15, v9
	if (ex) { float r0 = esc_fsub(F(v15), F(v9)); v12 = U(r0); }
	// 400: v_sub_f32_e32 v13, v16, v10
	if (ex) { float r0 = esc_fsub(F(v16), F(v10)); v13 = U(r0); }
	// 401: v_mac_f32_e32 v58, v7, v50
	if (ex) { precise float r0 = F(v7) * F(v50); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 402: v_mac_f32_e32 v43, v20, v50
	if (ex) { precise float r0 = F(v20) * F(v50); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 403: v_mac_f32_e32 v44, v21, v50
	if (ex) { precise float r0 = F(v21) * F(v50); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 404: v_sub_f32_e32 v16, v17, v11
	if (ex) { float r0 = esc_fsub(F(v17), F(v11)); v16 = U(r0); }
	// 405: v_sub_f32_e32 v6, v6, v59
	if (ex) { float r0 = esc_fsub(F(v6), F(v59)); v6 = U(r0); }
	// 406: v_sub_f32_e32 v15, v54, v46
	if (ex) { float r0 = esc_fsub(F(v54), F(v46)); v15 = U(r0); }
	// 407: v_sub_f32_e32 v20, v53, v42
	if (ex) { float r0 = esc_fsub(F(v53), F(v42)); v20 = U(r0); }
	// 408: v_mad_f32 v55, v50, v12, v9
	if (ex) { precise float r0 = F(v50) * F(v12); precise float r1 = r0 + F(v9); v55 = U(r1); }
	// 409: v_mul_f32_e32 v9, v58, v58
	if (ex) { float r0 = esc_fmul(F(v58), F(v58)); v9 = U(r0); }
	// 410: v_mad_f32 v56, v50, v13, v10
	if (ex) { precise float r0 = F(v50) * F(v13); precise float r1 = r0 + F(v10); v56 = U(r1); }
	// 411: v_sub_f32_e32 v10, v14, v8
	if (ex) { float r0 = esc_fsub(F(v14), F(v8)); v10 = U(r0); }
	// 412: v_mad_f32 v57, v50, v16, v11
	if (ex) { precise float r0 = F(v50) * F(v16); precise float r1 = r0 + F(v11); v57 = U(r1); }
	// 413: v_mad_f32 v20, v50, v20, v42
	if (ex) { precise float r0 = F(v50) * F(v20); precise float r1 = r0 + F(v42); v20 = U(r1); }
	// 414: v_mad_f32 v7, v43, v43, v9
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v9); v7 = U(r1); }
	// 415: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 416: v_mad_f32 v16, v50, v10, v8
	if (ex) { precise float r0 = F(v50) * F(v10); precise float r1 = r0 + F(v8); v16 = U(r1); }
	// 417: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 418: v_mov_b32_e32 v21, 1.0
	if (ex) { v21 = 0x3f800000u; }
	// 419: v_mac_f32_e32 v7, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 420: v_mov_b32_e32 v41, 0x3f4ccccd
	if (ex) { v41 = 0x3f4ccccdu; }
	// 421: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 422: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 423: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 424: v_rsq_f32_e32 v11, v7
	if (ex) { v11 = U(inversesqrt(flush(F(v7)))); }
	// 425: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 426: v_mac_f32_e32 v59, v6, v50
	if (ex) { precise float r0 = F(v6) * F(v50); precise float r1 = r0 + F(v59); v59 = U(r1); }
	// 427: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 428: v_mac_f32_e32 v46, v15, v50
	if (ex) { precise float r0 = F(v15) * F(v50); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 429: v_mul_f32_e32 v53, v11, v58
	if (ex) { float r0 = esc_fmul(F(v11), F(v58)); v53 = U(r0); }
	// 430: v_mul_f32_e32 v43, v11, v43
	if (ex) { float r0 = esc_fmul(F(v11), F(v43)); v43 = U(r0); }
	// 431: v_mul_f32_e32 v54, v11, v44
	if (ex) { float r0 = esc_fmul(F(v11), F(v44)); v54 = U(r0); }
	// 432: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (0x00000000u != v51); // 433: v_cmpx_ne_u32_e32 0, v51
	// 437: image_sample v[9:11], v[18:19], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v18), F(v19))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 440: image_sample v[6:8], v[18:19], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v18), F(v19))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 441: v_mov_b32_e32 v40, v47
	if (ex) { v40 = v47; }
	// 442: v_mov_b32_e32 v21, v5
	if (ex) { v21 = v5; }
	// 443: v_mov_b32_e32 v41, v4
	if (ex) { v41 = v4; }
	// 445: v_mad_f32 v6, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 446: v_mad_f32 v4, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 447: v_mul_f32_e32 v44, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v44 = U(r0); }
	// 448: v_mul_f32_e32 v7, v26, v6
	if (ex) { float r0 = esc_fmul(F(v26), F(v6)); v7 = U(r0); }
	// 449: v_mul_f32_e32 v5, v30, v6
	if (ex) { float r0 = esc_fmul(F(v30), F(v6)); v5 = U(r0); }
	// 450: v_mul_f32_e32 v12, v22, v6
	if (ex) { float r0 = esc_fmul(F(v22), F(v6)); v12 = U(r0); }
	// 451: v_mac_f32_e32 v44, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 452: v_sub_f32_e32 v44, 1.0, v44
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v44)); v44 = U(r0); }
	// 453: v_max_f32_e32 v44, 0, v44
	if (ex) { v44 = U(fmax_e(F(0x00000000u), F(v44))); }
	// 454: v_sqrt_f32_e32 v44, v44
	if (ex) { v44 = U(sqrt(flush(F(v44)))); }
	// 455: v_mad_f32 v6, v44, v27, v7
	if (ex) { precise float r0 = F(v44) * F(v27); precise float r1 = r0 + F(v7); v6 = U(r1); }
	// 456: v_mad_f32 v13, v44, v31, v5
	if (ex) { precise float r0 = F(v44) * F(v31); precise float r1 = r0 + F(v5); v13 = U(r1); }
	// 457: v_mac_f32_e32 v12, v23, v44
	if (ex) { precise float r0 = F(v23) * F(v44); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 458: v_mac_f32_e64 v6, -v4, v28
	if (ex) { precise float r0 = (-F(v4)) * F(v28); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 459: v_mac_f32_e64 v13, v29, -v4
	if (ex) { precise float r0 = F(v29) * (-F(v4)); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 460: v_mac_f32_e64 v12, -v4, v24
	if (ex) { precise float r0 = (-F(v4)) * F(v24); precise float r1 = r0 + F(v12); v12 = U(r1); }
	ex = m106; // 461: s_mov_b64 exec, vcc
	m28 = m106; // 462: s_mov_b64 s[28:29], vcc
	// 463: v_sub_f32_e32 v4, v6, v53
	if (ex) { float r0 = esc_fsub(F(v6), F(v53)); v4 = U(r0); }
	// 464: v_sub_f32_e32 v7, v13, v43
	if (ex) { float r0 = esc_fsub(F(v13), F(v43)); v7 = U(r0); }
	// 465: v_sub_f32_e32 v44, v12, v54
	if (ex) { float r0 = esc_fsub(F(v12), F(v54)); v44 = U(r0); }
	// 466: v_sub_f32_e32 v6, v9, v55
	if (ex) { float r0 = esc_fsub(F(v9), F(v55)); v6 = U(r0); }
	// 467: v_sub_f32_e32 v5, v10, v56
	if (ex) { float r0 = esc_fsub(F(v10), F(v56)); v5 = U(r0); }
	// 468: v_mac_f32_e32 v53, v4, v49
	if (ex) { precise float r0 = F(v4) * F(v49); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 469: v_mac_f32_e32 v43, v7, v49
	if (ex) { precise float r0 = F(v7) * F(v49); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 470: v_mac_f32_e32 v54, v44, v49
	if (ex) { precise float r0 = F(v44) * F(v49); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 471: v_sub_f32_e32 v9, v11, v57
	if (ex) { float r0 = esc_fsub(F(v11), F(v57)); v9 = U(r0); }
	// 472: v_sub_f32_e32 v11, v8, v16
	if (ex) { float r0 = esc_fsub(F(v8), F(v16)); v11 = U(r0); }
	// 473: v_mul_f32_e32 v4, v53, v53
	if (ex) { float r0 = esc_fmul(F(v53), F(v53)); v4 = U(r0); }
	// 474: v_sub_f32_e32 v21, v21, v46
	if (ex) { float r0 = esc_fsub(F(v21), F(v46)); v21 = U(r0); }
	// 475: v_sub_f32_e32 v10, v40, v20
	if (ex) { float r0 = esc_fsub(F(v40), F(v20)); v10 = U(r0); }
	// 476: v_sub_f32_e32 v40, v41, v59
	if (ex) { float r0 = esc_fsub(F(v41), F(v59)); v40 = U(r0); }
	// 477: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 478: v_mac_f32_e32 v4, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 479: v_mad_f32 v14, v49, v21, v46
	if (ex) { precise float r0 = F(v49) * F(v21); precise float r1 = r0 + F(v46); v14 = U(r1); }
	// 480: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 481: v_mad_f32 v50, v49, v40, v59
	if (ex) { precise float r0 = F(v49) * F(v40); precise float r1 = r0 + F(v59); v50 = U(r1); }
	// 482: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 483: v_mac_f32_e32 v4, v54, v54
	if (ex) { precise float r0 = F(v54) * F(v54); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 484: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 485: v_mov_b32_e32 v51, 1.0
	if (ex) { v51 = 0x3f800000u; }
	// 486: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 487: v_mov_b32_e32 v52, 0
	if (ex) { v52 = 0x00000000u; }
	// 488: v_mac_f32_e32 v55, v6, v49
	if (ex) { precise float r0 = F(v6) * F(v49); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 489: v_mac_f32_e32 v56, v5, v49
	if (ex) { precise float r0 = F(v5) * F(v49); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 490: v_mov_b32_e32 v5, 1.0
	if (ex) { v5 = 0x3f800000u; }
	// 491: v_mac_f32_e32 v57, v9, v49
	if (ex) { precise float r0 = F(v9) * F(v49); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 492: v_mac_f32_e32 v16, v11, v49
	if (ex) { precise float r0 = F(v11) * F(v49); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 493: v_rsq_f32_e32 v11, v4
	if (ex) { v11 = U(inversesqrt(flush(F(v4)))); }
	// 494: v_mac_f32_e32 v20, v10, v49
	if (ex) { precise float r0 = F(v10) * F(v49); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 495: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 496: v_mul_f32_e32 v49, v11, v53
	if (ex) { float r0 = esc_fmul(F(v11), F(v53)); v49 = U(r0); }
	// 497: v_mul_f32_e32 v21, v11, v43
	if (ex) { float r0 = esc_fmul(F(v11), F(v43)); v21 = U(r0); }
	// 498: v_mul_f32_e32 v11, v11, v54
	if (ex) { float r0 = esc_fmul(F(v11), F(v54)); v11 = U(r0); }
	ex = ex && (0x00000000u != v48); // 499: v_cmpx_ne_u32_e32 0, v48
	// 501: v_mov_b32_e32 v42, v37
	if (ex) { v42 = v37; }
	// 502: s_load_dwordx4 s[8:11], s[74:75], 0x660
	s8 = ubo(38);
	s9 = ubo(39);
	s10 = ubo(40);
	s11 = ubo(41);
	// 503: s_load_dwordx4 s[12:15], s[74:75], 0x640
	s12 = ubo(42);
	s13 = ubo(43);
	s14 = ubo(44);
	s15 = ubo(45);
	// 505: s_load_dwordx2 vcc, s[72:73], 0xe4
	s106 = ubo(46);
	s107 = ubo(47);
	// 506: s_load_dwordx4 s[24:27], s[72:73], 0xd0
	s24 = ubo(48);
	s25 = ubo(49);
	s26 = ubo(50);
	// 507: v_mov_b32_e32 v10, 0xbe4ccccc
	if (ex) { v10 = 0xbe4cccccu; }
	// 509: v_mad_f32 v4, s10, v39, s11
	if (ex) { precise float r0 = F(s10) * F(v39); precise float r1 = r0 + F(s11); v4 = U(r1); }
	// 510: v_mad_f32 v5, s14, v39, s15
	if (ex) { precise float r0 = F(s14) * F(v39); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 511: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 512: v_mov_b32_e32 v51, s24
	if (ex) { v51 = s24; }
	// 513: v_mov_b32_e32 v15, s25
	if (ex) { v15 = s25; }
	// 514: v_mad_f32 v13, s9, v38, v4
	if (ex) { precise float r0 = F(s9) * F(v38); precise float r1 = r0 + F(v4); v13 = U(r1); }
	// 515: v_mad_f32 v4, s13, v38, v5
	if (ex) { precise float r0 = F(s13) * F(v38); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 516: v_mov_b32_e32 v52, s26
	if (ex) { v52 = s26; }
	// 517: v_mac_f32_e32 v13, s8, v35
	if (ex) { precise float r0 = F(s8) * F(v35); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 518: v_mac_f32_e32 v4, s12, v35
	if (ex) { precise float r0 = F(s12) * F(v35); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 519: image_sample v[4:5], [v4, v13], s[0:7], s[20:23] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v4), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 521: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 522: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 523: v_mul_f32_e32 v37, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v37 = U(r0); }
	// 524: v_mul_f32_e32 v35, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v35 = U(r0); }
	// 525: v_bfi_b32 v4, 0x80000000, v4, v37
	if (ex) { v4 = ((0x80000000u & v4) | (~0x80000000u & v37)); }
	// 526: v_bfi_b32 v5, 0x80000000, v5, v35
	if (ex) { v5 = ((0x80000000u & v5) | (~0x80000000u & v35)); }
	// 527: v_mul_f32_e32 v4, vcc_hi, v4
	if (ex) { float r0 = esc_fmul(F(s107), F(v4)); v4 = U(r0); }
	// 528: v_mul_f32_e32 v35, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v35 = U(r0); }
	// 529: v_mul_f32_e32 v5, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v5 = U(r0); }
	// 530: v_mac_f32_e32 v5, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 531: v_add_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 532: v_rsq_f32_e32 v5, v5
	if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
	// 533: v_mul_f32_e32 v46, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v46 = U(r0); }
	// 534: v_mul_f32_e32 v40, v5, v35
	if (ex) { float r0 = esc_fmul(F(v5), F(v35)); v40 = U(r0); }
	ex = m28; // 535: s_mov_b64 exec, s[28:29]
	s106 = 0xbe800000u; // 536: s_mov_b32 vcc_lo, 0xbe800000
	s2 = 0x3f400000u; // 537: s_mov_b32 s2, 0x3f400000
	// 538: v_mad_f32 v35, 0x3fa00000, v50, vcc_lo clamp
	if (ex) { precise float r0 = F(0x3fa00000u) * F(v50); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v35 = U(cl); }
	// 539: v_sub_f32_e32 v38, v42, v20
	if (ex) { float r0 = esc_fsub(F(v42), F(v20)); v38 = U(r0); }
	// 540: v_mad_f32 v4, v46, v26, -v49
	if (ex) { precise float r0 = F(v46) * F(v26); precise float r1 = r0 + (-F(v49)); v4 = U(r1); }
	// 541: v_mad_f32 v39, v46, v30, -v21
	if (ex) { precise float r0 = F(v46) * F(v30); precise float r1 = r0 + (-F(v21)); v39 = U(r1); }
	m0 = ex && (F(0x00000000u) >= F(v45)); // 542: v_cmp_ge_f32_sdwa s[0:1], 0, v45 src0_sel:DWORD src1_sel:DWORD
	// 543: v_madak_f32 v41, s2, v35, 0x3e800000
	if (ex) { precise float r0 = F(s2) * F(v35); precise float r1 = r0 + F(0x3e800000u); v41 = U(r1); }
	// 544: v_max_f32_e32 v37, 0, v38
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v38))); }
	m106 = ex && (F(0x3f800000u) <= F(v45)); // 545: v_cmp_le_f32_e32 vcc, 1.0, v45
	// 546: v_mad_f32 v47, v5, v27, v4
	if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v4); v47 = U(r1); }
	// 547: v_mac_f32_e32 v39, v31, v5
	if (ex) { precise float r0 = F(v31) * F(v5); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 548: v_mul_f32_e32 v41, s87, v41
	if (ex) { float r0 = esc_fmul(F(s87), F(v41)); v41 = U(r0); }
	// 549: v_mul_f32_e32 v42, s86, v37
	if (ex) { float r0 = esc_fmul(F(s86), F(v37)); v42 = U(r0); }
	s2 = 0x42c80000u; // 550: s_mov_b32 s2, 0x42c80000
	m0 = m0 || m106; // 551: s_or_b64 s[0:1], s[0:1], vcc
	// 552: v_mul_f32_sdwa v37, s2, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v38)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 553: v_max_f32_e32 v43, 0x3c23d70a, v41
	if (ex) { v43 = U(fmax_e(F(0x3c23d70au), F(v41))); }
	// 554: v_mul_f32_e32 v41, 0xbfb8aa3b, v42
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v42)); v41 = U(r0); }
	// 555: v_mad_f32 v44, v46, v22, -v11
	if (ex) { precise float r0 = F(v46) * F(v22); precise float r1 = r0 + (-F(v11)); v44 = U(r1); }
	// 556: v_mac_f32_e32 v47, v28, v40
	if (ex) { precise float r0 = F(v28) * F(v40); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 557: v_cndmask_b32_e64 v4, v37, v45, s[0:1]
	if (ex) { v4 = (m0 ? v45 : v37); }
	// 558: v_rcp_f32_e32 v43, v43
	if (ex) { v43 = U((1.0 / flush(F(v43)))); }
	// 559: v_mac_f32_e32 v39, v29, v40
	if (ex) { precise float r0 = F(v29) * F(v40); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 560: v_exp_f32_e32 v41, v41
	if (ex) { v41 = U(exp2(flush(F(v41)))); }
	// 561: v_mad_f32 v5, v5, v23, v44
	if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v44); v5 = U(r1); }
	// 562: v_mac_f32_e32 v49, v47, v4
	if (ex) { precise float r0 = F(v47) * F(v4); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 563: v_mul_f32_sdwa v42, -v38, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v38)), F(v43)); float cl = clamp(r0, 0.0, 1.0); v42 = U(cl); }
	s107 = 0x3f866666u; // 564: s_mov_b32 vcc_hi, 0x3f866666
	// 565: v_mac_f32_e32 v21, v39, v4
	if (ex) { precise float r0 = F(v39) * F(v4); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 566: v_mac_f32_e32 v5, v24, v40
	if (ex) { precise float r0 = F(v24) * F(v40); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 567: v_sub_f32_sdwa v40, vcc_hi, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s107), F(v41)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 568: v_mad_f32 v39, -v42, v42, 1.0
	if (ex) { precise float r0 = (-F(v42)) * F(v42); precise float r1 = r0 + F(0x3f800000u); v39 = U(r1); }
	// 569: v_mul_f32_e32 v20, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v20 = U(r0); }
	// 570: s_load_dword s2, s[72:73], 0xf8
	s2 = ubo(51);
	// 571: s_load_dword vcc_lo, s[72:73], 0x100
	s106 = ubo(52);
	// 572: v_mul_f32_e32 v42, v37, v40
	if (ex) { float r0 = esc_fmul(F(v37), F(v40)); v42 = U(r0); }
	// 573: v_cndmask_b32_e64 v41, v39, v45, s[0:1]
	if (ex) { v41 = (m0 ? v45 : v39); }
	// 575: v_add_f32_sdwa v39, -1.0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s2)); v39 = U(r0); }
	// 576: v_sub_f32_e32 v40, vcc_lo, v50
	if (ex) { float r0 = esc_fsub(F(s106), F(v50)); v40 = U(r0); }
	// 577: v_mad_f32 v43, v21, v21, v20
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v20); v43 = U(r1); }
	// 578: v_mac_f32_e32 v11, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 579: v_mul_f32_e32 v35, v41, v35
	if (ex) { float r0 = esc_fmul(F(v41), F(v35)); v35 = U(r0); }
	// 580: v_cndmask_b32_e64 v38, v42, v45, s[0:1]
	if (ex) { v38 = (m0 ? v45 : v42); }
	// 581: v_mad_f32 v44, v4, v10, 0.5
	if (ex) { precise float r0 = F(v4) * F(v10); precise float r1 = r0 + F(0x3f000000u); v44 = U(r1); }
	// 582: v_mad_f32 v46, v4, -v16, v16
	if (ex) { precise float r0 = F(v4) * (-F(v16)); precise float r1 = r0 + F(v16); v46 = U(r1); }
	// 583: v_mac_f32_e32 v43, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 584: v_mad_f32 v41, v35, v39, 1.0
	if (ex) { precise float r0 = F(v35) * F(v39); precise float r1 = r0 + F(0x3f800000u); v41 = U(r1); }
	// 585: v_mac_f32_e32 v50, v40, v35
	if (ex) { precise float r0 = F(v40) * F(v35); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 586: v_add_f32_e32 v13, v38, v14
	if (ex) { float r0 = esc_fadd(F(v38), F(v14)); v13 = U(r0); }
	// 587: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 588: v_rsq_f32_e32 v39, v43
	if (ex) { v39 = U(inversesqrt(flush(F(v43)))); }
	// 589: v_mul_f32_e32 v43, v55, v41
	if (ex) { float r0 = esc_fmul(F(v55), F(v41)); v43 = U(r0); }
	// 590: v_mul_f32_e32 v16, v56, v41
	if (ex) { float r0 = esc_fmul(F(v56), F(v41)); v16 = U(r0); }
	// 591: v_mul_f32_e32 v9, v57, v41
	if (ex) { float r0 = esc_fmul(F(v57), F(v41)); v9 = U(r0); }
	// 592: v_mac_f32_e64 v51, v41, -v55
	if (ex) { precise float r0 = F(v41) * (-F(v55)); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 593: v_mac_f32_e64 v15, v41, -v56
	if (ex) { precise float r0 = F(v41) * (-F(v56)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 594: v_mac_f32_e64 v52, v41, -v57
	if (ex) { precise float r0 = F(v41) * (-F(v57)); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 595: v_sub_f32_e32 v41, v12, v50
	if (ex) { float r0 = esc_fsub(F(v12), F(v50)); v41 = U(r0); }
	// 596: v_mul_f32_e32 v42, v39, v49
	if (ex) { float r0 = esc_fmul(F(v39), F(v49)); v42 = U(r0); }
	// 597: v_mul_f32_e32 v37, v39, v11
	if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
	// 598: v_mov_b32_e32 v20, 0x3f4ccccd
	if (ex) { v20 = 0x3f4ccccdu; }
	// 599: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 600: v_mad_f32 v40, v4, v41, v50
	if (ex) { precise float r0 = F(v4) * F(v41); precise float r1 = r0 + F(v50); v40 = U(r1); }
	// 601: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 602: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 603: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 604: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 605: v_mac_f32_e32 v43, v51, v38
	if (ex) { precise float r0 = F(v51) * F(v38); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 606: v_mac_f32_e32 v16, v15, v38
	if (ex) { precise float r0 = F(v15) * F(v38); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 607: v_mad_f32 v15, v38, v52, v9
	if (ex) { precise float r0 = F(v38) * F(v52); precise float r1 = r0 + F(v9); v15 = U(r1); }
	// 608: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 609: v_mac_f32_e64 v13, -v14, v38
	if (ex) { precise float r0 = (-F(v14)) * F(v38); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 610: v_mul_f32_e32 v38, v39, v21
	if (ex) { float r0 = esc_fmul(F(v39), F(v21)); v38 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v36)); // 611: v_cmpx_lt_f32_e32 0x3d4ccccd, v36
	// 613: s_load_dword vcc_lo, s[72:73], 0x12c
	s106 = ubo(53);
	// 616: image_sample v[7:9], v[18:19], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx12, vec2(F(v18), F(v19))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 619: image_sample v[4:6], v[18:19], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx13, vec2(F(v18), F(v19))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 620: v_mov_b32_e32 v20, vcc_lo
	if (ex) { v20 = s106; }
	// 622: v_mad_f32 v18, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 623: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 624: v_mul_f32_e32 v35, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v35 = U(r0); }
	// 625: v_mul_f32_e32 v19, v26, v18
	if (ex) { float r0 = esc_fmul(F(v26), F(v18)); v19 = U(r0); }
	// 626: v_mul_f32_e32 v5, v30, v18
	if (ex) { float r0 = esc_fmul(F(v30), F(v18)); v5 = U(r0); }
	// 627: v_mul_f32_e32 v18, v22, v18
	if (ex) { float r0 = esc_fmul(F(v22), F(v18)); v18 = U(r0); }
	// 628: v_mac_f32_e32 v35, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 629: v_sub_f32_e32 v35, 1.0, v35
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v35)); v35 = U(r0); }
	// 630: v_max_f32_e32 v35, 0, v35
	if (ex) { v35 = U(fmax_e(F(0x00000000u), F(v35))); }
	// 631: v_sqrt_f32_e32 v35, v35
	if (ex) { v35 = U(sqrt(flush(F(v35)))); }
	// 632: v_mad_f32 v10, v35, v27, v19
	if (ex) { precise float r0 = F(v35) * F(v27); precise float r1 = r0 + F(v19); v10 = U(r1); }
	// 633: v_mad_f32 v11, v35, v23, v18
	if (ex) { precise float r0 = F(v35) * F(v23); precise float r1 = r0 + F(v18); v11 = U(r1); }
	// 634: v_mac_f32_e32 v5, v31, v35
	if (ex) { precise float r0 = F(v31) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 635: v_mac_f32_e64 v10, -v4, v28
	if (ex) { precise float r0 = (-F(v4)) * F(v28); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 636: v_mac_f32_e64 v11, -v4, v24
	if (ex) { precise float r0 = (-F(v4)) * F(v24); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 637: v_mac_f32_e64 v5, v29, -v4
	if (ex) { precise float r0 = F(v29) * (-F(v4)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	ex = m28; // 638: s_mov_b64 exec, s[28:29]
	// 639: s_load_dword vcc_lo, s[72:73], 0x50
	s106 = ubo(54);
	// 640: v_sub_f32_e32 v18, v10, v42
	if (ex) { float r0 = esc_fsub(F(v10), F(v42)); v18 = U(r0); }
	// 641: v_sub_f32_e32 v19, v5, v38
	if (ex) { float r0 = esc_fsub(F(v5), F(v38)); v19 = U(r0); }
	// 642: v_sub_f32_e32 v36, v11, v37
	if (ex) { float r0 = esc_fsub(F(v11), F(v37)); v36 = U(r0); }
	// 643: v_interp_p1_f32_e32 v35, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 645: v_mul_f32_e32 v5, vcc_lo, v34
	if (ex) { float r0 = esc_fmul(F(s106), F(v34)); v5 = U(r0); }
	// 646: v_mac_f32_e32 v42, v18, v32
	if (ex) { precise float r0 = F(v18) * F(v32); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 647: v_mac_f32_e32 v38, v19, v32
	if (ex) { precise float r0 = F(v19) * F(v32); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 648: v_mac_f32_e32 v37, v36, v32
	if (ex) { precise float r0 = F(v36) * F(v32); precise float r1 = r0 + F(v37); v37 = U(r1); }
	if (ex) v35 = iattr(0, 2); // 649: v_interp_p2_f32_e32 v35, v1, attr0.z
	// 650: v_mul_f32_e32 v17, vcc_lo, v33
	if (ex) { float r0 = esc_fmul(F(s106), F(v33)); v17 = U(r0); }
	// 651: v_mul_f32_e32 v4, v42, v42
	if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v4 = U(r0); }
	// 652: v_interp_p1_f32_e32 v21, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 653: v_interp_p1_f32_e32 v33, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 654: v_rcp_f32_e32 v34, v35
	if (ex) { v34 = U((1.0 / flush(F(v35)))); }
	// 655: v_sub_f32_e32 v0, v7, v43
	if (ex) { float r0 = esc_fsub(F(v7), F(v43)); v0 = U(r0); }
	// 656: v_mac_f32_e32 v4, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v4); v4 = U(r1); }
	if (ex) v21 = iattr(0, 1); // 657: v_interp_p2_f32_e32 v21, v1, attr0.y
	if (ex) v33 = iattr(0, 0); // 658: v_interp_p2_f32_e32 v33, v1, attr0.x
	// 659: v_sub_f32_e32 v7, v8, v16
	if (ex) { float r0 = esc_fsub(F(v8), F(v16)); v7 = U(r0); }
	// 660: v_sub_f32_e32 v8, v9, v15
	if (ex) { float r0 = esc_fsub(F(v9), F(v15)); v8 = U(r0); }
	// 661: v_mac_f32_e32 v4, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 662: v_sub_f32_e32 v9, 0.5, v44
	if (ex) { float r0 = esc_fsub(F(0x3f000000u), F(v44)); v9 = U(r0); }
	// 663: v_mul_f32_e32 v21, v34, v21
	if (ex) { float r0 = esc_fmul(F(v34), F(v21)); v21 = U(r0); }
	// 664: v_mul_f32_e32 v33, v34, v33
	if (ex) { float r0 = esc_fmul(F(v34), F(v33)); v33 = U(r0); }
	// 665: v_sub_f32_e32 v6, v6, v46
	if (ex) { float r0 = esc_fsub(F(v6), F(v46)); v6 = U(r0); }
	// 666: v_rsq_f32_e32 v34, v4
	if (ex) { v34 = U(inversesqrt(flush(F(v4)))); }
	// 667: s_load_dwordx2 vcc, s[74:75], 0x2a8
	s106 = ubo(55);
	s107 = ubo(56);
	// 668: v_mad_f32 v35, -0.5, v21, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v35 = U(r1); }
	// 669: v_mad_f32 v1, 0.5, v33, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v33); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 670: v_sub_f32_e32 v21, v20, v40
	if (ex) { float r0 = esc_fsub(F(v20), F(v40)); v21 = U(r0); }
	// 671: v_mul_f32_e32 v4, v34, v42
	if (ex) { float r0 = esc_fmul(F(v34), F(v42)); v4 = U(r0); }
	// 672: v_mul_f32_e32 v18, v34, v38
	if (ex) { float r0 = esc_fmul(F(v34), F(v38)); v18 = U(r0); }
	// 673: v_mul_f32_e32 v19, v34, v37
	if (ex) { float r0 = esc_fmul(F(v34), F(v37)); v19 = U(r0); }
	// 674: v_add_f32_e32 v20, v32, v13
	if (ex) { float r0 = esc_fadd(F(v32), F(v13)); v20 = U(r0); }
	// 676: v_mad_f32 v35, v3, vcc_hi, -v35
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v35)); v35 = U(r1); }
	// 677: v_mac_f32_e32 v4, v5, v26
	if (ex) { precise float r0 = F(v5) * F(v26); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 678: v_mac_f32_e32 v18, v5, v30
	if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 679: v_mac_f32_e32 v19, v5, v22
	if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 680: v_mad_f32 v1, vcc_lo, v2, -v1
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 681: v_mac_f32_e32 v43, v0, v32
	if (ex) { precise float r0 = F(v0) * F(v32); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 682: v_mac_f32_e32 v4, v17, v28
	if (ex) { precise float r0 = F(v17) * F(v28); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 683: v_mac_f32_e32 v18, v17, v29
	if (ex) { precise float r0 = F(v17) * F(v29); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 684: v_mac_f32_e32 v19, v17, v24
	if (ex) { precise float r0 = F(v17) * F(v24); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 685: v_mac_f32_e32 v16, v7, v32
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 686: v_mac_f32_e32 v15, v8, v32
	if (ex) { precise float r0 = F(v8) * F(v32); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 687: v_mul_f32_e32 v0, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v0 = U(r0); }
	// 688: v_mac_f32_e32 v44, v9, v32
	if (ex) { precise float r0 = F(v9) * F(v32); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 689: v_mac_f32_e32 v46, v6, v32
	if (ex) { precise float r0 = F(v6) * F(v32); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 690: v_mac_f32_e32 v40, v21, v32
	if (ex) { precise float r0 = F(v21) * F(v32); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 691: v_mac_f32_e64 v20, v32, -v13
	if (ex) { precise float r0 = F(v32) * (-F(v13)); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 692: v_mac_f32_e32 v0, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 693: v_mac_f32_e32 v0, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 694: v_rsq_f32_e32 v9, v0
	if (ex) { v9 = U(inversesqrt(flush(F(v0)))); }
	// 695: v_mul_f32_e32 v11, v9, v4
	if (ex) { float r0 = esc_fmul(F(v9), F(v4)); v11 = U(r0); }
	// 696: v_mul_f32_e32 v10, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v10 = U(r0); }
	// 697: v_mul_f32_e32 v9, v9, v19
	if (ex) { float r0 = esc_fmul(F(v9), F(v19)); v9 = U(r0); }
	// 698: v_mul_f32_e32 v12, v26, v11
	if (ex) { float r0 = esc_fmul(F(v26), F(v11)); v12 = U(r0); }
	// 699: v_mul_f32_e32 v13, v27, v11
	if (ex) { float r0 = esc_fmul(F(v27), F(v11)); v13 = U(r0); }
	// 700: v_mul_f32_e32 v0, v28, v11
	if (ex) { float r0 = esc_fmul(F(v28), F(v11)); v0 = U(r0); }
	// 701: v_mad_f32 v2, v30, v10, v12
	if (ex) { precise float r0 = F(v30) * F(v10); precise float r1 = r0 + F(v12); v2 = U(r1); }
	// 702: v_mad_f32 v3, v31, v10, v13
	if (ex) { precise float r0 = F(v31) * F(v10); precise float r1 = r0 + F(v13); v3 = U(r1); }
	// 703: v_mac_f32_e32 v0, v10, v29
	if (ex) { precise float r0 = F(v10) * F(v29); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 704: v_mac_f32_e32 v2, v9, v22
	if (ex) { precise float r0 = F(v9) * F(v22); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 705: v_mac_f32_e32 v3, v9, v23
	if (ex) { precise float r0 = F(v9) * F(v23); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 706: v_mac_f32_e32 v0, v9, v24
	if (ex) { precise float r0 = F(v9) * F(v24); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 707: v_mul_f32_e32 v12, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v12 = U(r0); }
	// 708: v_mac_f32_e32 v12, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 709: v_mac_f32_e32 v12, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 710: v_rsq_f32_e32 v14, v12
	if (ex) { v14 = U(inversesqrt(flush(F(v12)))); }
	// 711: v_mul_f32_e32 v12, v14, v2
	if (ex) { float r0 = esc_fmul(F(v14), F(v2)); v12 = U(r0); }
	// 712: v_mul_f32_e32 v13, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v13 = U(r0); }
	// 713: v_mul_f32_e32 v11, v14, v3
	if (ex) { float r0 = esc_fmul(F(v14), F(v3)); v11 = U(r0); }
	// 714: v_mad_f32 v2, |v14|, |v3|, |v12|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v3)); precise float r1 = r0 + abs(F(v12)); v2 = U(r1); }
	// 715: v_mac_f32_e64 v2, |v0|, |v14|
	if (ex) { precise float r0 = abs(F(v0)) * abs(F(v14)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 716: v_rcp_f32_e32 v9, v2
	if (ex) { v9 = U((1.0 / flush(F(v2)))); }
	// 717: v_mul_f32_e32 v10, v9, v13
	if (ex) { float r0 = esc_fmul(F(v9), F(v13)); v10 = U(r0); }
	// 718: v_mul_f32_e32 v12, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v12 = U(r0); }
	// 719: v_mul_f32_e32 v11, v9, v11
	if (ex) { float r0 = esc_fmul(F(v9), F(v11)); v11 = U(r0); }
	// 720: v_mov_b32_e32 v9, v12
	if (ex) { v9 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 721: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 723: v_cmp_le_f32_e32 vcc, 0, v12
	// 724: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 725: v_add_f32_sdwa v10, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v10 = U(r0); }
	// 726: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 727: v_cmp_le_f32_e32 vcc, 0, v11
	// 728: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	ex = m28; // 729: s_mov_b64 exec, s[28:29]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 730: s_bfm_b32 vcc_lo, 4, 20
	// 731: v_max_f32_sdwa v10, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v10 = U(cl); }
	// 732: v_fma_f32 v11, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 733: v_log_f32_sdwa v7, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v15))))); }
	// 734: v_max_f32_sdwa v8, 0, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v44)), 0.0, 1.0); v8 = U(cl); }
	// 735: v_log_f32_sdwa v5, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v16))))); }
	// 736: v_mad_f32 v10, 0x41700000, v10, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 737: v_mad_f32 v13, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 738: v_mul_f32_e32 v11, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v11 = U(r0); }
	// 739: v_add_f32_sdwa v7, |v22|, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v23))); v7 = U(r0); }
	// 740: v_mad_f32 v8, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 741: v_cvt_u32_f32_e32 v12, v10
	if (ex) { v12 = cvt_u32(F(v10)); }
	// 742: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 743: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 744: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 745: v_mul_f32_e32 v6, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v6 = U(r0); }
	// 746: v_lshl_or_b32 v13, v12, 4, 1
	if (ex) { v13 = ((v12 << (0x00000004u & 31u)) | 0x00000001u); }
	// 747: v_mul_f32_e32 v12, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v12 = U(r0); }
	// 748: v_log_f32_sdwa v4, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v43))))); }
	// 749: v_add_f32_sdwa v7, v7, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v24))); v7 = U(r0); }
	// 750: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 751: v_and_b32_e32 v13, 0xff0000f1, v13
	if (ex) { v13 = (0xff0000f1u & v13); }
	// 752: v_and_b32_e32 v10, 0xfff, v10
	if (ex) { v10 = (0x00000fffu & v10); }
	// 753: v_mad_f32 v9, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 754: v_mul_f32_e32 v5, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v5 = U(r0); }
	// 755: v_cvt_pk_u8_f32 v6, v6, 3, 0
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 756: v_exp_f32_e32 v11, v12
	if (ex) { v11 = U(exp2(flush(F(v12)))); }
	// 757: v_mul_f32_e32 v12, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v12 = U(r0); }
	// 758: v_rcp_f32_e32 v4, v7
	if (ex) { v4 = U((1.0 / flush(F(v7)))); }
	// 759: v_lshl_or_b32 v7, v8, 12, v13
	if (ex) { v7 = ((v8 << (0x0000000cu & 31u)) | v13); }
	// 760: v_max_f32_sdwa v3, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v3 = U(cl); }
	// 761: v_lshlrev_b32_e32 v8, 12, v10
	if (ex) { v8 = (v10 << (0x0000000cu & 31u)); }
	// 762: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 763: v_max_f32_sdwa v10, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v10 = U(cl); }
	// 764: v_cvt_pk_u8_f32 v5, v5, 2, v6
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v6); }
	// 765: v_mul_f32_e32 v6, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v6 = U(r0); }
	// 766: v_exp_f32_e32 v11, v12
	if (ex) { v11 = U(exp2(flush(F(v12)))); }
	// 767: v_mul_f32_e32 v2, v4, v24
	if (ex) { float r0 = esc_fmul(F(v4), F(v24)); v2 = U(r0); }
	// 768: v_and_or_b32 v7, 0xff00f0f1, v7, vcc_lo
	if (ex) { v7 = ((0xff00f0f1u & v7) | s106); }
	// 769: v_mul_f32_e32 v3, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v3 = U(r0); }
	// 770: v_and_or_b32 v8, 0xfff, v9, v8
	if (ex) { v8 = ((0x00000fffu & v9) | v8); }
	// 771: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 772: v_cvt_pk_u8_f32 v10, v6, 1, v5
	if (ex) { v10 = cvt_pk_u8(F(v6), 0x00000001u, v5); }
	// 773: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 774: v_mul_f32_e32 v6, v4, v22
	if (ex) { float r0 = esc_fmul(F(v4), F(v22)); v6 = U(r0); }
	// 775: v_cvt_pk_u8_f32 v3, v3, 3, v7
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000003u, v7); }
	// 776: v_cvt_pk_u8_f32 v5, v9, 3, v8
	if (ex) { v5 = cvt_pk_u8(F(v9), 0x00000003u, v8); }
	// 777: v_mul_f32_e32 v7, v4, v23
	if (ex) { float r0 = esc_fmul(F(v4), F(v23)); v7 = U(r0); }
	// 778: v_cvt_pk_u8_f32 v4, v11, 0, v10
	if (ex) { v4 = cvt_pk_u8(F(v11), 0x00000000u, v10); }
	// 779: v_mov_b32_e32 v8, v6
	if (ex) { v8 = v6; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 780: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v6)); // 782: v_cmp_le_f32_e32 vcc, 0, v6
	// 783: v_add_f32_sdwa v2, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v2 = U(r0); }
	// 784: v_cndmask_b32_sdwa v8, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 785: v_cmp_le_f32_e32 vcc, 0, v7
	// 786: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 787: v_cndmask_b32_sdwa v7, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v2))) : v2); }
	ex = m28; // 788: s_mov_b64 exec, s[28:29]
	// 789: v_fma_f32 v2, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 790: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 791: v_cvt_pkrtz_f16_f32_e32 v0, v1, v35
	if (ex) { v0 = pkrtz(F(v1), F(v35)); }
	// 792: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 793: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 794: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 795: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 796: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 797: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m76; // 798: s_mov_b64 exec, s[76:77]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 799: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 800: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 801: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 802: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 803: exp mrt4 v0, v0, off, off done compr
}
