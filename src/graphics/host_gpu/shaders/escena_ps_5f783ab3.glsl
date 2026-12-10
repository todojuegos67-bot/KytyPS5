// GENERADO por tools/rn/escena/gen.py desde 5f783ab301a3fbcf (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 5: s_load_dwordx2 vcc, s[44:45], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 13: s_load_dwordx4 s[36:39], s[48:49], 0x68
	s36 = ubo(2);
	s37 = ubo(3);
	s38 = ubo(4);
	s39 = ubo(5);
	// 15: s_load_dwordx2 s[50:51], s[48:49], 0x20
	s50 = ubo(6);
	s51 = ubo(7);
	// 16: s_load_dwordx2 s[52:53], s[48:49], 0x38
	s52 = ubo(8);
	s53 = ubo(9);
	// 17: s_load_dword s56, s[48:49], 0x14
	s56 = ubo(10);
	s55 = 0x3d4ccccdu; // 18: s_mov_b32 s55, 0x3d4ccccd
	s54 = 0x3f733333u; // 19: s_mov_b32 s54, 0x3f733333
	m46 = ex; // 20: s_mov_b64 s[46:47], exec
	ex = esc_exec_vivo(); // 21: s_wqm_b64 exec, exec
	if (ex) v10 = imov(2, 1, 2); // 22: v_interp_mov_f32_e32 v10, p0, attr2.y
	if (ex) v8 = imov(2, 1, 0); // 23: v_interp_mov_f32_e32 v8, p10, attr2.y
	if (ex) v9 = imov(2, 1, 1); // 24: v_interp_mov_f32_e32 v9, p20, attr2.y
	if (ex) v6 = imov(2, 2, 2); // 25: v_interp_mov_f32_e32 v6, p0, attr2.z
	if (ex) v7 = imov(2, 2, 0); // 26: v_interp_mov_f32_e32 v7, p10, attr2.z
	if (ex) v14 = imov(2, 2, 1); // 27: v_interp_mov_f32_e32 v14, p20, attr2.z
	// 28: v_fma_mix_f32 v12, 1.0, v8, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v10))); v12 = U(r0); }
	// 29: v_fma_mix_f32 v13, 1.0, v8, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v10 >> 16u)))); v13 = U(r0); }
	// 30: v_fma_mix_f32 v8, 1.0, v9, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v10))); v8 = U(r0); }
	// 31: v_fma_mix_f32 v9, 1.0, v9, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 32: v_fma_mix_f32 v11, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v11 = U(r0); }
	// 33: v_fma_mix_f32 v12, v0, v12, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v10)); v12 = U(r0); }
	// 34: v_fma_mix_f32 v15, v0, v13, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v10 >> 16u))); v15 = U(r0); }
	// 35: v_fma_mix_f32 v17, 1.0, v14, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v6))); v17 = U(r0); }
	// 36: v_fma_mix_f32 v10, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 37: v_fma_mix_f32 v19, v0, v11, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v6)); v19 = U(r0); }
	// 38: v_mac_f32_e32 v12, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 39: v_mac_f32_e32 v15, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v8 = imov(4, 0, 0); // 40: v_interp_mov_f32_e32 v8, p10, attr4.x
	if (ex) v9 = imov(4, 0, 2); // 41: v_interp_mov_f32_e32 v9, p0, attr4.x
	// 42: v_mac_f32_e32 v19, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 43: v_add_f32_e32 v16, vcc_lo, v12
	if (ex) { float r0 = esc_fadd(F(s106), F(v12)); v16 = U(r0); }
	// 44: v_add_f32_e32 v12, vcc_hi, v15
	if (ex) { float r0 = esc_fadd(F(s107), F(v15)); v12 = U(r0); }
	if (ex) v7 = imov(4, 0, 1); // 45: v_interp_mov_f32_e32 v7, p20, attr4.x
	// 46: v_fma_mix_f32 v18, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v18 = U(r0); }
	// 47: v_fma_mix_f32 v15, 1.0, v14, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v6 >> 16u)))); v15 = U(r0); }
	if (ex) v14 = imov(4, 1, 1); // 48: v_interp_mov_f32_e32 v14, p20, attr4.y
	// 49: v_sub_f32_e32 v11, vcc_hi, v12
	if (ex) { float r0 = esc_fsub(F(s107), F(v12)); v11 = U(r0); }
	// 50: v_fma_mix_f32 v17, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v17 = U(r0); }
	// 51: v_fma_mix_f32 v25, v0, v18, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v9)); v25 = U(r0); }
	// 52: v_fma_mix_f32 v21, v0, v10, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v6 >> 16u))); v21 = U(r0); }
	// 53: v_sub_f32_e32 v6, vcc_lo, v16
	if (ex) { float r0 = esc_fsub(F(s106), F(v16)); v6 = U(r0); }
	// 54: s_load_dword vcc_lo, s[44:45], 0x2d8
	s106 = ubo(11);
	// 56: v_add_f32_e32 v12, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v12 = U(r0); }
	// 57: v_fma_mix_f32 v16, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 58: v_mac_f32_e32 v25, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 59: v_mul_f32_e32 v20, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v20 = U(r0); }
	// 60: v_interp_p1_f32_e32 v10, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 61: v_sub_f32_e32 v8, vcc_lo, v12
	if (ex) { float r0 = esc_fsub(F(s106), F(v12)); v8 = U(r0); }
	if (ex) v12 = imov(2, 3, 0); // 62: v_interp_mov_f32_e32 v12, p10, attr2.w
	// 63: v_fma_mix_f32 v26, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v26 = U(r0); }
	// 64: v_mac_f32_e32 v20, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v10 = iattr(0, 0); // 65: v_interp_p2_f32_e32 v10, v1, attr0.x
	// 66: v_mac_f32_e32 v21, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 67: v_fma_mix_f32 v15, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	if (ex) v9 = imov(4, 1, 2); // 68: v_interp_mov_f32_e32 v9, p0, attr4.y
	if (ex) v7 = imov(4, 1, 0); // 69: v_interp_mov_f32_e32 v7, p10, attr4.y
	// 70: v_mac_f32_e32 v20, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 71: s_load_dword vcc_lo, s[48:49], 0x78
	s106 = ubo(12);
	// 72: v_mac_f32_e32 v26, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 73: v_fma_mix_f32 v15, 1.0, v14, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v9))); v15 = U(r0); }
	// 74: v_fma_mix_f32 v18, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v18 = U(r0); }
	// 75: v_rsq_f32_e32 v13, v20
	if (ex) { v13 = U(inversesqrt(flush(F(v20)))); }
	// 76: v_fma_mix_f32 v17, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v17 = U(r0); }
	// 77: v_fma_mix_f32 v16, 1.0, v14, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	if (ex) v14 = imov(2, 3, 1); // 78: v_interp_mov_f32_e32 v14, p20, attr2.w
	// 79: v_mul_f32_e32 v30, v21, v26
	if (ex) { float r0 = esc_fmul(F(v21), F(v26)); v30 = U(r0); }
	// 80: v_mul_f32_e32 v7, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v7 = U(r0); }
	// 81: v_fma_mix_f32 v27, v0, v17, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v9)); v27 = U(r0); }
	// 82: v_interp_p1_f32_e32 v11, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 83: v_mul_f32_e32 v8, v13, v8
	if (ex) { float r0 = esc_fmul(F(v13), F(v8)); v8 = U(r0); }
	// 84: v_rcp_f32_e32 v5, s39
	if (ex) { v5 = U((1.0 / flush(F(s39)))); }
	// 85: v_rcp_f32_e32 v33, s38
	if (ex) { v33 = U((1.0 / flush(F(s38)))); }
	// 86: v_mac_f32_e32 v27, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	if (ex) v11 = iattr(0, 1); // 87: v_interp_p2_f32_e32 v11, v1, attr0.y
	// 88: v_fma_mix_f32 v24, v0, v18, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v9 >> 16u))); v24 = U(r0); }
	// 89: v_mul_f32_e32 v9, v13, v6
	if (ex) { float r0 = esc_fmul(F(v13), F(v6)); v9 = U(r0); }
	if (ex) v6 = imov(2, 3, 2); // 90: v_interp_mov_f32_e32 v6, p0, attr2.w
	// 91: v_mov_b32_e32 v32, 0x3f4ccccd
	if (ex) { v32 = 0x3f4ccccdu; }
	// 92: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 93: v_mac_f32_e32 v24, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 94: v_mul_f32_e32 v16, v25, v9
	if (ex) { float r0 = esc_fmul(F(v25), F(v9)); v16 = U(r0); }
	// 95: v_fma_mix_f32 v18, 1.0, v12, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v6 >> 16u)))); v18 = U(r0); }
	// 96: v_fma_mix_f32 v17, 1.0, v12, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v6))); v17 = U(r0); }
	// 97: v_fma_mix_f32 v12, 1.0, v14, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v6))); v12 = U(r0); }
	// 98: v_fma_mix_f32 v15, 1.0, v14, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v6 >> 16u)))); v15 = U(r0); }
	if (ex) v14 = imov(4, 2, 2); // 99: v_interp_mov_f32_e32 v14, p0, attr4.z
	// 100: v_mac_f32_e32 v16, v7, v26
	if (ex) { precise float r0 = F(v7) * F(v26); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 101: v_fma_mix_f32 v22, v0, v17, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v6)); v22 = U(r0); }
	// 102: v_fma_mix_f32 v23, v0, v18, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v6 >> 16u))); v23 = U(r0); }
	if (ex) v18 = imov(3, 0, 2); // 103: v_interp_mov_f32_e32 v18, p0, attr3.x
	// 104: v_mul_f32_e32 v13, v21, v9
	if (ex) { float r0 = esc_fmul(F(v21), F(v9)); v13 = U(r0); }
	// 105: v_mad_f32 v6, v27, v8, v16
	if (ex) { precise float r0 = F(v27) * F(v8); precise float r1 = r0 + F(v16); v6 = U(r1); }
	// 106: v_mac_f32_e32 v22, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 107: v_cvt_f32_u32_sdwa v12, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v12 = U(float(((v14 >> 16u) & 0xffffu))); }
	// 108: v_cvt_f32_i32_e32 v17, v18
	if (ex) { v17 = U(float(int(v18))); }
	// 109: v_mac_f32_e32 v23, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v15 = imov(4, 2, 0); // 110: v_interp_mov_f32_e32 v15, p10, attr4.z
	// 111: v_mul_f32_e32 v19, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v19 = U(r0); }
	// 112: v_mul_f32_e32 v31, 0x37800080, v12
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v12)); v31 = U(r0); }
	// 113: v_cvt_f32_u32_sdwa v14, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v14 = U(float(((v14 >> 0u) & 0xffffu))); }
	// 114: v_mul_f32_e32 v20, v23, v25
	if (ex) { float r0 = esc_fmul(F(v23), F(v25)); v20 = U(r0); }
	// 115: v_cvt_f32_u32_sdwa v16, v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v16 = U(float(((v15 >> 16u) & 0xffffu))); }
	// 116: v_mac_f32_e64 v19, -v23, v26
	if (ex) { precise float r0 = (-F(v23)) * F(v26); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 117: v_mac_f32_e64 v30, -v22, v25
	if (ex) { precise float r0 = (-F(v22)) * F(v25); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 118: v_mul_f32_e32 v35, 0x37800080, v14
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v14)); v35 = U(r0); }
	// 119: v_mac_f32_e64 v20, -v21, v27
	if (ex) { precise float r0 = (-F(v21)) * F(v27); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 120: v_mad_f32 v18, 0x37800080, v16, -v31
	if (ex) { precise float r0 = F(0x37800080u) * F(v16); precise float r1 = r0 + (-F(v31)); v18 = U(r1); }
	// 121: v_mul_f32_e32 v28, v17, v19
	if (ex) { float r0 = esc_fmul(F(v17), F(v19)); v28 = U(r0); }
	// 122: v_cvt_f32_u32_sdwa v19, v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v19 = U(float(((v15 >> 0u) & 0xffffu))); }
	// 123: v_mul_f32_e32 v30, v17, v30
	if (ex) { float r0 = esc_fmul(F(v17), F(v30)); v30 = U(r0); }
	// 124: v_mul_f32_e32 v29, v17, v20
	if (ex) { float r0 = esc_fmul(F(v17), F(v20)); v29 = U(r0); }
	if (ex) v17 = imov(4, 2, 1); // 125: v_interp_mov_f32_e32 v17, p20, attr4.z
	// 126: v_mad_f32 v18, v0, v18, v31
	if (ex) { precise float r0 = F(v0) * F(v18); precise float r1 = r0 + F(v31); v18 = U(r1); }
	// 127: v_mul_f32_e32 v20, v28, v9
	if (ex) { float r0 = esc_fmul(F(v28), F(v9)); v20 = U(r0); }
	// 128: v_mul_f32_e32 v34, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v34 = U(r0); }
	// 129: v_mad_f32 v16, 0x37800080, v19, -v35
	if (ex) { precise float r0 = F(0x37800080u) * F(v19); precise float r1 = r0 + (-F(v35)); v16 = U(r1); }
	// 130: v_cvt_f32_u32_sdwa v15, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v15 = U(float(((v17 >> 16u) & 0xffffu))); }
	// 131: image_sample v19, v[10:11], s[8:15], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v19 = U(r[2]); } }
	// 132: v_cvt_f32_u32_sdwa v9, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v9 = U(float(((v17 >> 0u) & 0xffffu))); }
	// 133: image_sample v17, v[10:11], s[16:23], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v17 = U(r[2]); } }
	// 134: v_mac_f32_e32 v20, v7, v29
	if (ex) { precise float r0 = F(v7) * F(v29); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 135: v_mad_f32 v31, 0x37800080, v15, -v31
	if (ex) { precise float r0 = F(0x37800080u) * F(v15); precise float r1 = r0 + (-F(v31)); v31 = U(r1); }
	// 136: v_mac_f32_e32 v13, v7, v22
	if (ex) { precise float r0 = F(v7) * F(v22); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 138: v_mul_f32_sdwa v7, s37, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s37), F(s106)); v7 = U(r0); }
	// 139: s_load_dword vcc_lo, s[48:49], 0x40
	s106 = ubo(13);
	// 140: v_mad_f32 v12, v30, v8, v20
	if (ex) { precise float r0 = F(v30) * F(v8); precise float r1 = r0 + F(v20); v12 = U(r1); }
	// 141: v_mac_f32_e32 v18, v31, v1
	if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v20 = imov(4, 3, 1); // 142: v_interp_mov_f32_e32 v20, p20, attr4.w
	// 143: v_mad_f32 v15, v0, v16, v35
	if (ex) { precise float r0 = F(v0) * F(v16); precise float r1 = r0 + F(v35); v15 = U(r1); }
	// 144: v_mad_f32 v35, 0x37800080, v9, -v35
	if (ex) { precise float r0 = F(0x37800080u) * F(v9); precise float r1 = r0 + (-F(v35)); v35 = U(r1); }
	// 145: v_mac_f32_e32 v13, v8, v23
	if (ex) { precise float r0 = F(v8) * F(v23); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 146: v_mac_f32_e32 v34, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 147: v_cvt_f32_u32_sdwa v20, v20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v20 = U(float(((v20 >> 0u) & 0xffffu))); }
	// 148: v_subrev_f32_e32 v14, s36, v18
	if (ex) { float r0 = esc_fsub(F(v18), F(s36)); v14 = U(r0); }
	// 149: image_sample v18, v[10:11], s[0:7], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v18 = U(r[2]); } }
	// 150: v_mac_f32_e32 v15, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 151: v_mac_f32_e32 v34, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 153: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	// 154: s_load_dwordx2 vcc, s[24:25], null
	s106 = ubo(14);
	s107 = ubo(15);
	// 157: image_sample v8, v[10:11], s[24:31], s[32:35] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v8 = U(r[0]); } }
	// 158: v_mad_f32 v4, vcc_lo, v4, vcc_hi
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); v4 = U(r1); }
	// 159: v_mul_f32_sdwa v43, v7, v14 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v14)); float om = esc_fmul(r0, 2.0); v43 = U(om); }
	if (ex) v7 = imov(4, 3, 2); // 160: v_interp_mov_f32_e32 v7, p0, attr4.w
	// 161: v_mad_f32 v40, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 162: s_load_dword vcc_lo, s[48:49], 0x98
	s106 = ubo(16);
	// 163: v_sub_f32_sdwa v15, 1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	if (ex) v4 = imov(4, 3, 0); // 164: v_interp_mov_f32_e32 v4, p10, attr4.w
	// 165: v_cvt_f32_u32_sdwa v7, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v7 = U(float(((v7 >> 0u) & 0xffffu))); }
	// 167: v_rcp_f32_e32 v16, vcc_lo
	if (ex) { v16 = U((1.0 / flush(F(s106)))); }
	// 168: v_rsq_f32_e32 v13, v34
	if (ex) { v13 = U(inversesqrt(flush(F(v34)))); }
	// 169: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 170: v_cvt_f32_u32_sdwa v9, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v9 = U(float(((v4 >> 0u) & 0xffffu))); }
	// 171: v_mul_f32_e32 v31, 0x37800080, v7
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v7)); v31 = U(r0); }
	// 172: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 173: v_mul_f32_e32 v14, v13, v6
	if (ex) { float r0 = esc_fmul(F(v13), F(v6)); v14 = U(r0); }
	// 174: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 175: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 176: v_mad_f32 v9, 0x37800080, v9, -v31
	if (ex) { precise float r0 = F(0x37800080u) * F(v9); precise float r1 = r0 + (-F(v31)); v9 = U(r1); }
	// 177: v_mad_f32 v20, 0x37800080, v20, -v31
	if (ex) { precise float r0 = F(0x37800080u) * F(v20); precise float r1 = r0 + (-F(v31)); v20 = U(r1); }
	// 178: v_mac_f32_e32 v31, v9, v0
	if (ex) { precise float r0 = F(v9) * F(v0); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 180: v_subrev_f32_e32 v17, s52, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s52)); v17 = U(r0); }
	// 181: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 182: v_mac_f32_e32 v31, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 183: v_mul_f32_e32 v20, s53, v17
	if (ex) { float r0 = esc_fmul(F(s53), F(v17)); v20 = U(r0); }
	// 185: v_mac_f32_e32 v8, 2.0, v31
	if (ex) { precise float r0 = F(0x40000000u) * F(v31); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 186: v_subrev_f32_e32 v31, s36, v18
	if (ex) { float r0 = esc_fsub(F(v18), F(s36)); v31 = U(r0); }
	// 187: v_add_f32_e32 v18, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v18 = U(r0); }
	// 188: v_mul_f32_e32 v8, s37, v31
	if (ex) { float r0 = esc_fmul(F(s37), F(v31)); v8 = U(r0); }
	// 189: v_subrev_f32_e32 v31, s50, v19
	if (ex) { float r0 = esc_fsub(F(v19), F(s50)); v31 = U(r0); }
	// 190: v_sub_f32_e32 v19, v19, v40
	if (ex) { float r0 = esc_fsub(F(v19), F(v40)); v19 = U(r0); }
	// 191: v_mad_f32 v17, 2.0, v8, v43
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(v43); v17 = U(r1); }
	// 192: v_mul_f32_e32 v34, s51, v31
	if (ex) { float r0 = esc_fmul(F(s51), F(v31)); v34 = U(r0); }
	// 193: v_mad_f32 v19, -v38, v19, 1.0 clamp
	if (ex) { precise float r0 = (-F(v38)) * F(v19); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
	// 194: v_mul_f32_e32 v31, 2.0, v20
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v20)); v31 = U(r0); }
	// 195: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 196: v_mul_f32_e32 v36, 2.0, v34
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v34)); v36 = U(r0); }
	// 197: v_mad_f32 v34, 2.0, v34, -v17
	if (ex) { precise float r0 = F(0x40000000u) * F(v34); precise float r1 = r0 + (-F(v17)); v34 = U(r1); }
	// 198: v_mad_f32 v41, 2.0, v20, -v36
	if (ex) { precise float r0 = F(0x40000000u) * F(v20); precise float r1 = r0 + (-F(v36)); v41 = U(r1); }
	// 199: v_mul_f32_e32 v20, v15, v36
	if (ex) { float r0 = esc_fmul(F(v15), F(v36)); v20 = U(r0); }
	// 200: v_mac_f32_e32 v34, v41, v19
	if (ex) { precise float r0 = F(v41) * F(v19); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 201: v_mad_f32 v36, v15, v31, -v20
	if (ex) { precise float r0 = F(v15) * F(v31); precise float r1 = r0 + (-F(v20)); v36 = U(r1); }
	// 202: v_mul_f32_sdwa v31, v5, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 203: v_mac_f32_e32 v20, v36, v19
	if (ex) { precise float r0 = F(v36) * F(v19); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 204: v_mul_f32_e32 v34, v16, v18
	if (ex) { float r0 = esc_fmul(F(v16), F(v18)); v34 = U(r0); }
	// 205: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 206: v_mad_f32 v16, -v31, v33, v33 clamp
	if (ex) { precise float r0 = (-F(v31)) * F(v33); precise float r1 = r0 + F(v33); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
	// 207: v_mad_f32 v17, v15, v17, -v20
	if (ex) { precise float r0 = F(v15) * F(v17); precise float r1 = r0 + (-F(v20)); v17 = U(r1); }
	// 208: v_max_f32_sdwa v15, 0, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v34)), 0.0, 1.0); v15 = U(cl); }
	m106 = ex && !(F(v34) <= F(s55)); // 209: v_cmp_nle_f32_sdwa vcc, v34, s55 src0_sel:DWORD src1_sel:DWORD
	// 210: v_mac_f32_e32 v20, v17, v16
	if (ex) { precise float r0 = F(v17) * F(v16); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 211: v_cndmask_b32_e32 v31, 0, v15, vcc
	if (ex) { v31 = (m106 ? v15 : 0x00000000u); }
	// 212: v_mul_f32_sdwa v15, s56, v20 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s56), F(v20)); float om = esc_fmul(r0, 0.5); v15 = U(om); }
	// 213: v_mad_f32 v19, v14, v15, v10
	if (ex) { precise float r0 = F(v14) * F(v15); precise float r1 = r0 + F(v10); v19 = U(r1); }
	// 214: v_mul_f32_sdwa v10, v13, -v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v13), (-F(v15))); v10 = U(r0); }
	// 215: v_mad_f32 v20, v10, v12, v11
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v11); v20 = U(r1); }
	// 216: image_sample v[10:12], v[19:20], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v20))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 217: image_sample v[16:18], v[19:20], s[8:15], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v19), F(v20))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); v18 = U(r[2]); } }
	// 218: image_sample v[13:15], v[19:20], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v19), F(v20))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 220: v_subrev_f32_e32 v12, s36, v12
	if (ex) { float r0 = esc_fsub(F(v12), F(s36)); v12 = U(r0); }
	// 222: v_sub_f32_e32 v40, v18, v40
	if (ex) { float r0 = esc_fsub(F(v18), F(v40)); v40 = U(r0); }
	// 223: v_subrev_f32_e32 v18, s50, v18
	if (ex) { float r0 = esc_fsub(F(v18), F(s50)); v18 = U(r0); }
	// 225: v_subrev_f32_e32 v42, s52, v15
	if (ex) { float r0 = esc_fsub(F(v15), F(s52)); v42 = U(r0); }
	// 226: v_mul_f32_e32 v41, s37, v12
	if (ex) { float r0 = esc_fmul(F(s37), F(v12)); v41 = U(r0); }
	// 227: v_mad_f32 v12, -v38, v40, 1.0 clamp
	if (ex) { precise float r0 = (-F(v38)) * F(v40); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v12 = U(cl); }
	// 228: v_mul_f32_e32 v15, s51, v18
	if (ex) { float r0 = esc_fmul(F(s51), F(v18)); v15 = U(r0); }
	// 229: v_mul_f32_e32 v18, s53, v42
	if (ex) { float r0 = esc_fmul(F(s53), F(v42)); v18 = U(r0); }
	// 230: v_mul_f32_e32 v38, v38, v40
	if (ex) { float r0 = esc_fmul(F(v38), F(v40)); v38 = U(r0); }
	// 231: v_mac_f32_e32 v43, 2.0, v41
	if (ex) { precise float r0 = F(0x40000000u) * F(v41); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 232: v_mul_f32_e32 v39, 2.0, v15
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v15)); v39 = U(r0); }
	m0 = ex && (F(s54) <= F(v38)); // 233: v_cmp_le_f32_sdwa s[0:1], s54, v38 src0_sel:DWORD src1_sel:DWORD
	// 234: v_mad_f32 v43, 2.0, v15, -v43
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + (-F(v43)); v43 = U(r1); }
	// 235: v_mad_f32 v39, 2.0, v18, -v39
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + (-F(v39)); v39 = U(r1); }
	// 236: v_cndmask_b32_e64 v18, v12, 0, s[0:1]
	if (ex) { v18 = (m0 ? 0x00000000u : v12); }
	// 237: v_mac_f32_e32 v43, v39, v12
	if (ex) { precise float r0 = F(v39) * F(v12); precise float r1 = r0 + F(v43); v43 = U(r1); }
	m106 = ex && (F(0x3f733333u) <= F(v18)); // 238: v_cmp_le_f32_e32 vcc, 0x3f733333, v18
	// 239: v_mul_f32_sdwa v5, v5, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v43)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 240: v_cndmask_b32_sdwa v38, v18, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? 0x3f800000u : v18); }
	// 241: v_mac_f32_e64 v33, v33, -v5
	if (ex) { precise float r0 = F(v33) * (-F(v5)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	m2 = ex && !(F(v33) <= F(s55)); // 242: v_cmp_nle_f32_sdwa s[2:3], v33, s55 src0_sel:DWORD src1_sel:DWORD
	// 243: v_max_f32_sdwa v5, 0, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v33)), 0.0, 1.0); v5 = U(cl); }
	// 244: v_cndmask_b32_e64 v5, 0, v5, s[2:3]
	if (ex) { v5 = (m2 ? v5 : 0x00000000u); }
	m2 = ex && (F(s54) <= F(v5)); // 245: v_cmp_le_f32_sdwa s[2:3], s54, v5 src0_sel:DWORD src1_sel:DWORD
	// 246: v_cndmask_b32_e64 v5, v5, 1.0, s[2:3]
	if (ex) { v5 = (m2 ? 0x3f800000u : v5); }
	m106 = !(m2 || m106); // 247: s_nor_b64 vcc, s[2:3], vcc
	m2 = ex && (F(s54) <= F(v5)); // 248: v_cmp_le_f32_sdwa s[2:3], s54, v5 src0_sel:DWORD src1_sel:DWORD
	m0 = m2 || m0; // 249: s_or_b64 s[0:1], s[2:3], s[0:1]
	// 250: v_cndmask_b32_e64 v12, v5, 1.0, s[2:3]
	if (ex) { v12 = (m2 ? 0x3f800000u : v5); }
	// 251: v_cndmask_b32_e64 v39, 1, 0, s[0:1]
	if (ex) { v39 = (m0 ? 0x00000000u : 0x00000001u); }
	m106 = ex; ex = ex && m106; // 252: s_and_saveexec_b64 vcc, vcc
	// 256: image_sample v[7:9], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v19), F(v20))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 259: image_sample v[4:6], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 260: v_mov_b32_e32 v36, v17
	if (ex) { v36 = v17; }
	// 261: v_mov_b32_e32 v32, v16
	if (ex) { v32 = v16; }
	// 263: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 264: v_mad_f32 v35, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
	// 265: v_mul_f32_e32 v5, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v5 = U(r0); }
	// 266: v_mac_f32_e32 v5, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 267: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 268: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 269: v_sqrt_f32_e32 v37, v5
	if (ex) { v37 = U(sqrt(flush(F(v5)))); }
	ex = m106; // 270: s_mov_b64 exec, vcc
	// 271: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 272: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 273: v_mov_b32_e32 v5, 0x3f4ccccd
	if (ex) { v5 = 0x3f4ccccdu; }
	// 274: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 275: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 276: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 277: v_mov_b32_e32 v16, 1.0
	if (ex) { v16 = 0x3f800000u; }
	// 278: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 279: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	ex = ex && (0x00000000u != v39); // 280: v_cmpx_ne_u32_e32 0, v39
	// 284: image_sample v[16:18], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); v18 = U(r[2]); } }
	// 286: v_mov_b32_e32 v40, v14
	if (ex) { v40 = v14; }
	// 287: v_mov_b32_e32 v5, v13
	if (ex) { v5 = v13; }
	// 289: image_sample v[13:15], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v19), F(v20))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 291: v_mad_f32 v41, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 292: v_mad_f32 v42, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v42 = U(r1); }
	// 293: v_mul_f32_e32 v13, v41, v41
	if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v13 = U(r0); }
	// 294: v_mac_f32_e32 v13, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 295: v_sub_f32_e32 v13, 1.0, v13
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v13)); v13 = U(r0); }
	// 296: v_max_f32_e32 v13, 0, v13
	if (ex) { v13 = U(fmax_e(F(0x00000000u), F(v13))); }
	// 297: v_sqrt_f32_e32 v43, v13
	if (ex) { v43 = U(sqrt(flush(F(v13)))); }
	ex = m106; // 298: s_mov_b64 exec, vcc
	// 299: v_sub_f32_e32 v13, v41, v4
	if (ex) { float r0 = esc_fsub(F(v41), F(v4)); v13 = U(r0); }
	// 300: v_sub_f32_e32 v41, v42, v35
	if (ex) { float r0 = esc_fsub(F(v42), F(v35)); v41 = U(r0); }
	// 301: v_sub_f32_e32 v42, v16, v7
	if (ex) { float r0 = esc_fsub(F(v16), F(v7)); v42 = U(r0); }
	// 302: v_sub_f32_e32 v16, v43, v37
	if (ex) { float r0 = esc_fsub(F(v43), F(v37)); v16 = U(r0); }
	// 303: v_sub_f32_e32 v14, v17, v8
	if (ex) { float r0 = esc_fsub(F(v17), F(v8)); v14 = U(r0); }
	// 304: v_mad_f32 v39, v38, v13, v4
	if (ex) { precise float r0 = F(v38) * F(v13); precise float r1 = r0 + F(v4); v39 = U(r1); }
	// 305: v_mac_f32_e32 v35, v41, v38
	if (ex) { precise float r0 = F(v41) * F(v38); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 306: v_sub_f32_e32 v4, v18, v9
	if (ex) { float r0 = esc_fsub(F(v18), F(v9)); v4 = U(r0); }
	// 307: v_mac_f32_e32 v37, v16, v38
	if (ex) { precise float r0 = F(v16) * F(v38); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 308: v_sub_f32_e32 v5, v5, v32
	if (ex) { float r0 = esc_fsub(F(v5), F(v32)); v5 = U(r0); }
	// 309: v_sub_f32_e32 v17, v40, v36
	if (ex) { float r0 = esc_fsub(F(v40), F(v36)); v17 = U(r0); }
	// 310: v_mad_f32 v13, v38, v42, v7
	if (ex) { precise float r0 = F(v38) * F(v42); precise float r1 = r0 + F(v7); v13 = U(r1); }
	// 311: v_mul_f32_e32 v7, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v7 = U(r0); }
	// 312: v_mad_f32 v14, v38, v14, v8
	if (ex) { precise float r0 = F(v38) * F(v14); precise float r1 = r0 + F(v8); v14 = U(r1); }
	// 313: v_sub_f32_e32 v8, v15, v6
	if (ex) { float r0 = esc_fsub(F(v15), F(v6)); v8 = U(r0); }
	// 314: v_mad_f32 v15, v38, v4, v9
	if (ex) { precise float r0 = F(v38) * F(v4); precise float r1 = r0 + F(v9); v15 = U(r1); }
	// 315: v_mad_f32 v16, v38, v17, v36
	if (ex) { precise float r0 = F(v38) * F(v17); precise float r1 = r0 + F(v36); v16 = U(r1); }
	// 316: v_mac_f32_e32 v7, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 317: v_mad_f32 v17, v38, v5, v32
	if (ex) { precise float r0 = F(v38) * F(v5); precise float r1 = r0 + F(v32); v17 = U(r1); }
	// 318: v_mad_f32 v43, v38, v8, v6
	if (ex) { precise float r0 = F(v38) * F(v8); precise float r1 = r0 + F(v6); v43 = U(r1); }
	// 319: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 320: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 321: v_mac_f32_e32 v7, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 322: v_mov_b32_e32 v32, 0x3f4ccccd
	if (ex) { v32 = 0x3f4ccccdu; }
	// 323: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 324: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 325: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 326: v_rsq_f32_e32 v38, v7
	if (ex) { v38 = U(inversesqrt(flush(F(v7)))); }
	// 327: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 328: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 329: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 330: v_mul_f32_e32 v42, v38, v39
	if (ex) { float r0 = esc_fmul(F(v38), F(v39)); v42 = U(r0); }
	// 331: v_mul_f32_e32 v35, v38, v35
	if (ex) { float r0 = esc_fmul(F(v38), F(v35)); v35 = U(r0); }
	// 332: v_mul_f32_e32 v37, v38, v37
	if (ex) { float r0 = esc_fmul(F(v38), F(v37)); v37 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v33)); // 333: v_cmpx_lt_f32_e32 0x3d4ccccd, v33
	// 337: image_sample v[4:6], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 340: image_sample v[7:9], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v19), F(v20))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 341: v_mov_b32_e32 v36, v11
	if (ex) { v36 = v11; }
	// 342: v_mov_b32_e32 v32, v10
	if (ex) { v32 = v10; }
	// 344: v_mad_f32 v40, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 345: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 346: v_mul_f32_e32 v7, v40, v40
	if (ex) { float r0 = esc_fmul(F(v40), F(v40)); v7 = U(r0); }
	// 347: v_mac_f32_e32 v7, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 348: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 349: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 350: v_sqrt_f32_e32 v41, v7
	if (ex) { v41 = U(sqrt(flush(F(v7)))); }
	ex = m106; // 351: s_mov_b64 exec, vcc
	m8 = m106; // 352: s_mov_b64 s[8:9], vcc
	// 353: v_sub_f32_e32 v10, v40, v42
	if (ex) { float r0 = esc_fsub(F(v40), F(v42)); v10 = U(r0); }
	// 354: v_sub_f32_e32 v8, v8, v35
	if (ex) { float r0 = esc_fsub(F(v8), F(v35)); v8 = U(r0); }
	// 355: v_sub_f32_e32 v11, v41, v37
	if (ex) { float r0 = esc_fsub(F(v41), F(v37)); v11 = U(r0); }
	// 356: v_sub_f32_e32 v7, v4, v13
	if (ex) { float r0 = esc_fsub(F(v4), F(v13)); v7 = U(r0); }
	// 357: v_sub_f32_e32 v4, v5, v14
	if (ex) { float r0 = esc_fsub(F(v5), F(v14)); v4 = U(r0); }
	// 358: v_mac_f32_e32 v42, v10, v12
	if (ex) { precise float r0 = F(v10) * F(v12); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 359: v_mac_f32_e32 v35, v8, v12
	if (ex) { precise float r0 = F(v8) * F(v12); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 360: v_mac_f32_e32 v37, v11, v12
	if (ex) { precise float r0 = F(v11) * F(v12); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 361: v_sub_f32_e32 v11, v6, v15
	if (ex) { float r0 = esc_fsub(F(v6), F(v15)); v11 = U(r0); }
	// 362: v_sub_f32_e32 v5, v9, v43
	if (ex) { float r0 = esc_fsub(F(v9), F(v43)); v5 = U(r0); }
	// 363: v_mul_f32_e32 v9, v42, v42
	if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v9 = U(r0); }
	// 364: v_sub_f32_e32 v6, v32, v17
	if (ex) { float r0 = esc_fsub(F(v32), F(v17)); v6 = U(r0); }
	// 365: v_sub_f32_e32 v8, v36, v16
	if (ex) { float r0 = esc_fsub(F(v36), F(v16)); v8 = U(r0); }
	// 366: v_mad_f32 v38, v12, v7, v13
	if (ex) { precise float r0 = F(v12) * F(v7); precise float r1 = r0 + F(v13); v38 = U(r1); }
	// 367: v_mad_f32 v32, v12, v4, v14
	if (ex) { precise float r0 = F(v12) * F(v4); precise float r1 = r0 + F(v14); v32 = U(r1); }
	// 368: v_mac_f32_e32 v9, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 369: v_mad_f32 v39, v12, v11, v15
	if (ex) { precise float r0 = F(v12) * F(v11); precise float r1 = r0 + F(v15); v39 = U(r1); }
	// 370: v_mad_f32 v36, v12, v6, v17
	if (ex) { precise float r0 = F(v12) * F(v6); precise float r1 = r0 + F(v17); v36 = U(r1); }
	// 371: v_mad_f32 v8, v12, v8, v16
	if (ex) { precise float r0 = F(v12) * F(v8); precise float r1 = r0 + F(v16); v8 = U(r1); }
	// 372: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 373: v_mac_f32_e32 v9, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 374: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 375: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 376: v_mac_f32_e32 v43, v5, v12
	if (ex) { precise float r0 = F(v5) * F(v12); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 377: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 378: v_rsq_f32_e32 v14, v9
	if (ex) { v14 = U(inversesqrt(flush(F(v9)))); }
	// 379: v_mul_f32_e32 v16, v14, v42
	if (ex) { float r0 = esc_fmul(F(v14), F(v42)); v16 = U(r0); }
	// 380: v_mul_f32_e32 v15, v14, v37
	if (ex) { float r0 = esc_fmul(F(v14), F(v37)); v15 = U(r0); }
	// 381: v_mul_f32_e32 v14, v14, v35
	if (ex) { float r0 = esc_fmul(F(v14), F(v35)); v14 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v34)); // 382: v_cmpx_lt_f32_e32 0x3d4ccccd, v34
	// 384: s_load_dword vcc_lo, s[48:49], 0x9c
	s106 = ubo(17);
	// 387: image_sample v[4:6], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 388: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	ex = m8; // 389: s_mov_b64 exec, s[8:9]
	// 390: s_load_dwordx2 vcc, s[44:45], 0x2a8
	s106 = ubo(18);
	s107 = ubo(19);
	// 391: v_mul_f32_e32 v19, v25, v16
	if (ex) { float r0 = esc_fmul(F(v25), F(v16)); v19 = U(r0); }
	// 392: v_mul_f32_e32 v20, v26, v16
	if (ex) { float r0 = esc_fmul(F(v26), F(v16)); v20 = U(r0); }
	// 393: v_mul_f32_e32 v25, v27, v16
	if (ex) { float r0 = esc_fmul(F(v27), F(v16)); v25 = U(r0); }
	// 394: v_interp_p1_f32_e32 v18, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 395: v_interp_p1_f32_e32 v17, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 396: v_mad_f32 v16, v28, v14, v19
	if (ex) { precise float r0 = F(v28) * F(v14); precise float r1 = r0 + F(v19); v16 = U(r1); }
	// 397: v_mac_f32_e32 v20, v14, v29
	if (ex) { precise float r0 = F(v14) * F(v29); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 398: v_mac_f32_e32 v25, v14, v30
	if (ex) { precise float r0 = F(v14) * F(v30); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 399: v_interp_p1_f32_e32 v0, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	if (ex) v18 = iattr(1, 0); // 400: v_interp_p2_f32_e32 v18, v1, attr1.x
	// 401: v_mac_f32_e32 v16, v15, v21
	if (ex) { precise float r0 = F(v15) * F(v21); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 402: v_mac_f32_e32 v20, v15, v22
	if (ex) { precise float r0 = F(v15) * F(v22); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 403: v_mac_f32_e32 v25, v15, v23
	if (ex) { precise float r0 = F(v15) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	if (ex) v0 = iattr(0, 2); // 404: v_interp_p2_f32_e32 v0, v1, attr0.z
	// 405: v_rcp_f32_e32 v18, v18
	if (ex) { v18 = U((1.0 / flush(F(v18)))); }
	// 406: v_mul_f32_e32 v14, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v14 = U(r0); }
	if (ex) v17 = iattr(0, 3); // 407: v_interp_p2_f32_e32 v17, v1, attr0.w
	// 409: v_mad_f32 v6, v6, v39, -v39
	if (ex) { precise float r0 = F(v6) * F(v39); precise float r1 = r0 + (-F(v39)); v6 = U(r1); }
	// 410: v_mad_f32 v1, v4, v38, -v38
	if (ex) { precise float r0 = F(v4) * F(v38); precise float r1 = r0 + (-F(v38)); v1 = U(r1); }
	// 411: v_mad_f32 v13, v13, v36, -v36
	if (ex) { precise float r0 = F(v13) * F(v36); precise float r1 = r0 + (-F(v36)); v13 = U(r1); }
	// 412: v_mac_f32_e32 v14, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 413: v_mul_f32_e32 v4, v18, v17
	if (ex) { float r0 = esc_fmul(F(v18), F(v17)); v4 = U(r0); }
	// 414: v_mul_f32_e32 v18, v18, v0
	if (ex) { float r0 = esc_fmul(F(v18), F(v0)); v18 = U(r0); }
	// 415: v_mad_f32 v0, v5, v32, -v32
	if (ex) { precise float r0 = F(v5) * F(v32); precise float r1 = r0 + (-F(v32)); v0 = U(r1); }
	// 416: v_mac_f32_e32 v38, v1, v31
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 417: v_mac_f32_e32 v14, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 418: v_mad_f32 v15, -0.5, v4, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 419: v_mad_f32 v17, 0.5, v18, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 420: v_mac_f32_e32 v32, v0, v31
	if (ex) { precise float r0 = F(v0) * F(v31); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 421: v_mac_f32_e32 v39, v6, v31
	if (ex) { precise float r0 = F(v6) * F(v31); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 422: v_rsq_f32_e32 v9, v14
	if (ex) { v9 = U(inversesqrt(flush(F(v14)))); }
	// 424: v_mad_f32 v15, v3, vcc_hi, -v15
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v15)); v15 = U(r1); }
	// 425: v_mad_f32 v17, vcc_lo, v2, -v17
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v17)); v17 = U(r1); }
	// 426: v_mac_f32_e32 v36, v13, v31
	if (ex) { precise float r0 = F(v13) * F(v31); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 427: v_mul_f32_e32 v10, v9, v16
	if (ex) { float r0 = esc_fmul(F(v9), F(v16)); v10 = U(r0); }
	// 428: v_mul_f32_e32 v11, v9, v25
	if (ex) { float r0 = esc_fmul(F(v9), F(v25)); v11 = U(r0); }
	// 429: v_mul_f32_e32 v6, v9, v20
	if (ex) { float r0 = esc_fmul(F(v9), F(v20)); v6 = U(r0); }
	// 430: v_mad_f32 v0, |v9|, |v20|, |v10|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v20)); precise float r1 = r0 + abs(F(v10)); v0 = U(r1); }
	// 431: v_mac_f32_e64 v0, |v25|, |v9|
	if (ex) { precise float r0 = abs(F(v25)) * abs(F(v9)); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 432: v_rcp_f32_e32 v12, v0
	if (ex) { v12 = U((1.0 / flush(F(v0)))); }
	// 433: v_mul_f32_e32 v9, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v9 = U(r0); }
	// 434: v_mul_f32_e32 v10, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v10 = U(r0); }
	// 435: v_mul_f32_e32 v11, v12, v6
	if (ex) { float r0 = esc_fmul(F(v12), F(v6)); v11 = U(r0); }
	// 436: v_mov_b32_e32 v6, v10
	if (ex) { v6 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 437: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 439: v_cmp_le_f32_e32 vcc, 0, v10
	// 440: v_add_f32_sdwa v6, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v6 = U(r0); }
	// 441: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 442: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 443: v_cmp_le_f32_e32 vcc, 0, v11
	// 444: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m8; // 445: s_mov_b64 exec, s[8:9]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 446: s_bfm_b32 vcc_lo, 4, 20
	// 447: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 448: v_log_f32_sdwa v13, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v39))))); }
	// 449: v_log_f32_sdwa v11, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v32))))); }
	// 450: v_max_f32_sdwa v9, 0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v24)), 0.0, 1.0); v9 = U(cl); }
	// 451: v_add_f32_sdwa v3, |v21|, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v21)), abs(F(v22))); v3 = U(r0); }
	// 452: v_mad_f32 v12, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 453: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 454: v_fma_f32 v10, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 455: v_mul_f32_e32 v5, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v5 = U(r0); }
	// 456: v_mul_f32_e32 v6, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v6 = U(r0); }
	// 457: v_cvt_u32_f32_e32 v11, v12
	if (ex) { v11 = cvt_u32(F(v12)); }
	// 458: v_exp_f32_e32 v12, v13
	if (ex) { v12 = U(exp2(flush(F(v13)))); }
	// 459: v_log_f32_sdwa v8, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v38))))); }
	// 460: v_mad_f32 v9, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 461: v_add_f32_sdwa v3, v3, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v3), abs(F(v23))); v3 = U(r0); }
	// 462: v_and_b32_e32 v11, 0xfff, v11
	if (ex) { v11 = (0x00000fffu & v11); }
	// 463: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 464: v_mul_f32_e32 v4, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v4 = U(r0); }
	// 465: v_cvt_pk_u8_f32 v12, v5, 3, 0
	if (ex) { v12 = cvt_pk_u8(F(v5), 0x00000003u, 0x00000000u); }
	// 466: v_exp_f32_e32 v6, v6
	if (ex) { v6 = U(exp2(flush(F(v6)))); }
	// 467: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 468: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 469: v_rcp_f32_e32 v3, v3
	if (ex) { v3 = U((1.0 / flush(F(v3)))); }
	// 470: v_lshlrev_b32_e32 v5, 12, v11
	if (ex) { v5 = (v11 << (0x0000000cu & 31u)); }
	// 471: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 472: v_max_f32_sdwa v11, 0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v36)), 0.0, 1.0); v11 = U(cl); }
	// 473: v_cvt_pk_u8_f32 v4, v4, 2, v12
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, v12); }
	// 474: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 475: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 476: v_lshl_or_b32 v9, v9, 4, 0x8001
	if (ex) { v9 = ((v9 << (0x00000004u & 31u)) | 0x00008001u); }
	// 477: v_max_f32_sdwa v7, 0, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v43)), 0.0, 1.0); v7 = U(cl); }
	// 478: v_mul_f32_e32 v2, v3, v23
	if (ex) { float r0 = esc_fmul(F(v3), F(v23)); v2 = U(r0); }
	// 479: v_and_or_b32 v5, 0xfff, v10, v5
	if (ex) { v5 = ((0x00000fffu & v10) | v5); }
	// 480: v_mul_f32_e32 v10, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v10 = U(r0); }
	// 481: v_cvt_pk_u8_f32 v11, v6, 1, v4
	if (ex) { v11 = cvt_pk_u8(F(v6), 0x00000001u, v4); }
	// 482: v_mul_f32_e32 v12, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v12 = U(r0); }
	// 483: v_and_or_b32 v8, 0xff0080f1, v9, vcc_lo
	if (ex) { v8 = ((0xff0080f1u & v9) | s106); }
	// 484: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 485: v_mul_f32_e32 v6, v3, v21
	if (ex) { float r0 = esc_fmul(F(v3), F(v21)); v6 = U(r0); }
	// 486: v_cvt_pk_u8_f32 v4, v10, 3, v5
	if (ex) { v4 = cvt_pk_u8(F(v10), 0x00000003u, v5); }
	// 487: v_cvt_pk_u8_f32 v5, v12, 0, v11
	if (ex) { v5 = cvt_pk_u8(F(v12), 0x00000000u, v11); }
	// 488: v_mul_f32_e32 v9, v3, v22
	if (ex) { float r0 = esc_fmul(F(v3), F(v22)); v9 = U(r0); }
	// 489: v_cvt_pk_u8_f32 v3, v7, 3, v8
	if (ex) { v3 = cvt_pk_u8(F(v7), 0x00000003u, v8); }
	// 490: v_mov_b32_e32 v7, v6
	if (ex) { v7 = v6; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 491: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v6)); // 493: v_cmp_le_f32_e32 vcc, 0, v6
	// 494: v_add_f32_sdwa v2, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v2 = U(r0); }
	// 495: v_cndmask_b32_sdwa v7, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 496: v_cmp_le_f32_e32 vcc, 0, v9
	// 497: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 498: v_cndmask_b32_sdwa v9, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v2))) : v2); }
	ex = m8; // 499: s_mov_b64 exec, s[8:9]
	// 500: v_fma_f32 v2, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 501: v_fma_f32 v6, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 502: v_cvt_pkrtz_f16_f32_e32 v0, v17, v15
	if (ex) { v0 = pkrtz(F(v17), F(v15)); }
	// 503: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 504: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 505: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 506: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 507: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 508: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m46; // 509: s_mov_b64 exec, s[46:47]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 510: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 511: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 512: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 513: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 514: exp mrt4 v0, v0, off, off done compr
}
