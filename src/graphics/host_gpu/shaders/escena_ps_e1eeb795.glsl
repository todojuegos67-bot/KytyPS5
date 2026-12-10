// GENERADO por tools/rn/escena/gen.py desde e1eeb7950eabbc83 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m66 = ex; // 6: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	// 9: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(0);
	if (ex) v7 = imov(1, 2, 2); // 10: v_interp_mov_f32_e32 v7, p0, attr1.z
	if (ex) v5 = imov(1, 2, 0); // 11: v_interp_mov_f32_e32 v5, p10, attr1.z
	if (ex) v8 = imov(1, 1, 2); // 12: v_interp_mov_f32_e32 v8, p0, attr1.y
	if (ex) v13 = imov(1, 1, 0); // 13: v_interp_mov_f32_e32 v13, p10, attr1.y
	if (ex) v4 = imov(1, 2, 1); // 14: v_interp_mov_f32_e32 v4, p20, attr1.z
	if (ex) v11 = imov(1, 1, 1); // 15: v_interp_mov_f32_e32 v11, p20, attr1.y
	// 16: v_fma_mix_f32 v12, 1.0, v5, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v7))); v12 = U(r0); }
	// 17: v_fma_mix_f32 v15, 1.0, v5, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v7 >> 16u)))); v15 = U(r0); }
	// 18: v_fma_mix_f32 v9, 1.0, v13, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v8))); v9 = U(r0); }
	// 19: v_fma_mix_f32 v10, 1.0, v4, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v7))); v10 = U(r0); }
	// 20: v_fma_mix_f32 v16, 1.0, v13, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v8 >> 16u)))); v16 = U(r0); }
	// 21: v_fma_mix_f32 v17, v0, v12, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v7)); v17 = U(r0); }
	// 22: v_fma_mix_f32 v13, 1.0, v11, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v8 >> 16u)))); v13 = U(r0); }
	// 23: v_fma_mix_f32 v19, v0, v9, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v8)); v19 = U(r0); }
	if (ex) v9 = imov(3, 1, 2); // 24: v_interp_mov_f32_e32 v9, p0, attr3.y
	// 25: v_fma_mix_f32 v18, v0, v16, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v8 >> 16u))); v18 = U(r0); }
	// 26: v_mac_f32_e32 v17, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 27: v_fma_mix_f32 v6, 1.0, v4, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v7 >> 16u)))); v6 = U(r0); }
	if (ex) v4 = imov(3, 1, 1); // 28: v_interp_mov_f32_e32 v4, p20, attr3.y
	// 29: v_fma_mix_f32 v7, v0, v15, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v7 >> 16u))); v7 = U(r0); }
	// 30: v_fma_mix_f32 v15, 1.0, v11, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v8))); v15 = U(r0); }
	// 32: v_add_f32_e32 v8, vcc_lo, v17
	if (ex) { float r0 = esc_fadd(F(s106), F(v17)); v8 = U(r0); }
	// 33: v_mac_f32_e32 v18, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 34: v_fma_mix_f32 v11, 1.0, v4, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v9 >> 16u)))); v11 = U(r0); }
	// 35: v_fma_mix_f32 v12, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v12 = U(r0); }
	// 36: v_mac_f32_e32 v19, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	if (ex) v15 = imov(1, 3, 0); // 37: v_interp_mov_f32_e32 v15, p10, attr1.w
	if (ex) v14 = imov(3, 1, 0); // 38: v_interp_mov_f32_e32 v14, p10, attr3.y
	if (ex) v10 = imov(1, 3, 2); // 39: v_interp_mov_f32_e32 v10, p0, attr1.w
	// 40: v_sub_f32_e32 v4, vcc_lo, v8
	if (ex) { float r0 = esc_fsub(F(s106), F(v8)); v4 = U(r0); }
	// 41: s_load_dwordx2 vcc, s[68:69], 0x2d0
	s106 = ubo(1);
	s107 = ubo(2);
	if (ex) v8 = imov(3, 2, 2); // 42: v_interp_mov_f32_e32 v8, p0, attr3.z
	// 43: v_fma_mix_f32 v16, 1.0, v14, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v9))); v16 = U(r0); }
	if (ex) v22 = imov(3, 2, 1); // 44: v_interp_mov_f32_e32 v22, p20, attr3.z
	if (ex) v5 = imov(3, 0, 0); // 45: v_interp_mov_f32_e32 v5, p10, attr3.x
	// 46: v_fma_mix_f32 v17, 1.0, v14, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v9 >> 16u)))); v17 = U(r0); }
	// 47: v_fma_mix_f32 v14, 1.0, v15, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v10 >> 16u)))); v14 = U(r0); }
	// 48: v_mad_f32 v13, v1, v6, v7
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v7); v13 = U(r1); }
	// 50: v_add_f32_e32 v6, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v6 = U(r0); }
	// 51: v_add_f32_e32 v7, vcc_hi, v18
	if (ex) { float r0 = esc_fadd(F(s107), F(v18)); v7 = U(r0); }
	// 52: v_fma_mix_f32 v18, 1.0, v15, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v10))); v18 = U(r0); }
	if (ex) v15 = imov(3, 2, 0); // 53: v_interp_mov_f32_e32 v15, p10, attr3.z
	// 54: v_fma_mix_f32 v21, 1.0, v22, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v8 >> 16u)))); v21 = U(r0); }
	// 55: v_sub_f32_e32 v6, vcc_lo, v6
	if (ex) { float r0 = esc_fsub(F(s106), F(v6)); v6 = U(r0); }
	// 56: v_sub_f32_e32 v7, vcc_hi, v7
	if (ex) { float r0 = esc_fsub(F(s107), F(v7)); v7 = U(r0); }
	// 57: v_fma_mix_f32 v19, v0, v16, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v9)); v19 = U(r0); }
	// 58: v_fma_mix_f32 v20, 1.0, v15, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v8))); v20 = U(r0); }
	// 59: v_fma_mix_f32 v16, v0, v14, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v10 >> 16u))); v16 = U(r0); }
	// 60: v_fma_mix_f32 v14, v0, v18, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v10)); v14 = U(r0); }
	// 61: v_fma_mix_f32 v17, v0, v17, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v9 >> 16u))); v17 = U(r0); }
	// 62: v_fma_mix_f32 v22, 1.0, v22, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v8))); v22 = U(r0); }
	// 63: s_load_dwordx8 s[40:47], s[64:65], 0x50
	s40 = ubo(3);
	s41 = ubo(4);
	s42 = ubo(5);
	s43 = ubo(6);
	s44 = ubo(7);
	s45 = ubo(8);
	s46 = ubo(9);
	s47 = ubo(10);
	// 64: v_mac_f32_e32 v19, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 65: v_mul_f32_e32 v12, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v12 = U(r0); }
	// 66: v_mac_f32_e32 v17, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v11 = imov(1, 3, 1); // 67: v_interp_mov_f32_e32 v11, p20, attr1.w
	// 68: s_load_dword s74, s[68:69], 0x300
	s74 = ubo(11);
	// 70: v_mac_f32_e32 v12, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 72: v_fma_mix_f32 v18, 1.0, v11, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v10 >> 16u)))); v18 = U(r0); }
	// 73: v_fma_mix_f32 v10, 1.0, v11, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v10))); v10 = U(r0); }
	if (ex) v11 = imov(3, 0, 2); // 74: v_interp_mov_f32_e32 v11, p0, attr3.x
	// 75: s_load_dword vcc_lo, s[64:65], 0x80
	s106 = ubo(12);
	// 76: v_fma_mix_f32 v9, 1.0, v15, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v8 >> 16u)))); v9 = U(r0); }
	// 77: v_mad_f32 v18, v1, v18, v16
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v16); v18 = U(r1); }
	// 78: v_fma_mix_f32 v16, v0, v20, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v8)); v16 = U(r0); }
	if (ex) v20 = imov(3, 0, 1); // 79: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 80: v_fma_mix_f32 v15, 1.0, v5, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v11))); v15 = U(r0); }
	// 81: v_fma_mix_f32 v23, 1.0, v5, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v11 >> 16u)))); v23 = U(r0); }
	// 82: v_mac_f32_e32 v14, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 83: v_mad_f32 v22, v1, v22, v16
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v16); v22 = U(r1); }
	// 84: v_fma_mix_f32 v5, 1.0, v20, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v11 >> 16u)))); v5 = U(r0); }
	// 85: v_mul_f32_e32 v24, v18, v17
	if (ex) { float r0 = esc_fmul(F(v18), F(v17)); v24 = U(r0); }
	if (ex) v10 = imov(3, 3, 2); // 86: v_interp_mov_f32_e32 v10, p0, attr3.w
	// 87: s_load_dwordx4 s[60:63], s[64:65], 0x70
	s60 = ubo(13);
	s61 = ubo(14);
	s62 = ubo(15);
	s63 = ubo(16);
	// 88: v_fma_mix_f32 v9, v0, v9, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v8 >> 16u))); v9 = U(r0); }
	// 89: v_fma_mix_f32 v8, 1.0, v20, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v11))); v8 = U(r0); }
	// 90: v_fma_mix_f32 v20, v0, v15, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v11)); v20 = U(r0); }
	// 91: s_load_dword s75, s[64:65], 0xf8
	s75 = ubo(17);
	// 93: v_mac_f32_e32 v9, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 94: v_fma_mix_f32 v21, v0, v23, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v11 >> 16u))); v21 = U(r0); }
	// 95: v_mac_f32_e32 v20, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 96: v_mad_f32 v8, v4, v4, v12
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v12); v8 = U(r1); }
	// 99: v_mac_f32_e32 v21, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 100: v_mul_f32_e32 v15, v20, v22
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); v15 = U(r0); }
	// 101: v_rsq_f32_e32 v8, v8
	if (ex) { v8 = U(inversesqrt(flush(F(v8)))); }
	if (ex) v5 = imov(2, 0, 2); // 102: v_interp_mov_f32_e32 v5, p0, attr2.x
	// 103: v_mac_f32_e64 v24, -v20, v19
	if (ex) { precise float r0 = (-F(v20)) * F(v19); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 104: v_mul_f32_e32 v11, v21, v19
	if (ex) { float r0 = esc_fmul(F(v21), F(v19)); v11 = U(r0); }
	// 105: v_mac_f32_e64 v15, -v21, v17
	if (ex) { precise float r0 = (-F(v21)) * F(v17); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 106: v_mul_f32_e32 v27, v8, v6
	if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v27 = U(r0); }
	// 107: v_cvt_f32_i32_e32 v5, v5
	if (ex) { v5 = U(float(int(v5))); }
	// 108: v_mul_f32_e32 v26, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v26 = U(r0); }
	// 110: v_mul_f32_e32 v7, s42, v13
	if (ex) { float r0 = esc_fmul(F(s42), F(v13)); v7 = U(r0); }
	// 111: v_mac_f32_e64 v11, -v18, v22
	if (ex) { precise float r0 = (-F(v18)) * F(v22); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 112: v_mul_f32_e32 v28, v8, v4
	if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v28 = U(r0); }
	// 113: v_mul_f32_e32 v8, s43, v14
	if (ex) { float r0 = esc_fmul(F(s43), F(v14)); v8 = U(r0); }
	// 114: v_mul_f32_e32 v23, v5, v24
	if (ex) { float r0 = esc_fmul(F(v5), F(v24)); v23 = U(r0); }
	// 115: v_mad_f32 v7, s74, s40, v7
	if (ex) { precise float r0 = F(s74) * F(s40); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 116: v_mul_f32_e32 v24, v5, v15
	if (ex) { float r0 = esc_fmul(F(v5), F(v15)); v24 = U(r0); }
	// 117: v_mul_f32_e32 v25, v5, v11
	if (ex) { float r0 = esc_fmul(F(v5), F(v11)); v25 = U(r0); }
	// 118: v_mad_f32 v8, s74, s41, v8
	if (ex) { precise float r0 = F(s74) * F(s41); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 119: v_mul_f32_e32 v11, v19, v27
	if (ex) { float r0 = esc_fmul(F(v19), F(v27)); v11 = U(r0); }
	// 120: v_mul_f32_e32 v6, v18, v27
	if (ex) { float r0 = esc_fmul(F(v18), F(v27)); v6 = U(r0); }
	// 121: v_mul_f32_e32 v5, v24, v27
	if (ex) { float r0 = esc_fmul(F(v24), F(v27)); v5 = U(r0); }
	// 122: v_mul_f32_e32 v15, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v15 = U(r0); }
	// 123: image_sample v[7:8], v[7:8], s[48:55], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); } }
	// 124: v_mac_f32_e32 v11, v26, v17
	if (ex) { precise float r0 = F(v26) * F(v17); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 125: v_mad_f32 v16, v20, v26, v6
	if (ex) { precise float r0 = F(v20) * F(v26); precise float r1 = r0 + F(v6); v16 = U(r1); }
	// 126: v_mad_f32 v12, v25, v26, v5
	if (ex) { precise float r0 = F(v25) * F(v26); precise float r1 = r0 + F(v5); v12 = U(r1); }
	// 127: v_mac_f32_e32 v15, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 128: image_sample v[4:6], v[13:14], s[16:23], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 129: v_mac_f32_e32 v11, v28, v22
	if (ex) { precise float r0 = F(v28) * F(v22); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 130: v_mac_f32_e32 v16, v28, v21
	if (ex) { precise float r0 = F(v28) * F(v21); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 131: v_mac_f32_e32 v12, v28, v23
	if (ex) { precise float r0 = F(v28) * F(v23); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 132: v_mac_f32_e32 v15, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 133: s_load_dwordx2 s[70:71], s[68:69], 0x6b4
	s70 = ubo(18);
	s71 = ubo(19);
	// 134: v_mul_f32_e32 v29, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v29 = U(r0); }
	m20 = ex && (F(s70) >= F(0x00000000u)); // 136: v_cmp_ge_f32_sdwa s[20:21], s70, 0 src0_sel:DWORD src1_sel:DWORD
	m22 = ex && (F(s71) >= F(0x00000000u)); // 137: v_cmp_ge_f32_sdwa s[22:23], s71, 0 src0_sel:DWORD src1_sel:DWORD
	// 138: v_rsq_f32_e32 v30, v15
	if (ex) { v30 = U(inversesqrt(flush(F(v15)))); }
	// 139: v_sub_f32_sdwa v42, s60, s61 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s60), F(s61)); v42 = U(r0); }
	// 140: v_mad_f32 v31, v12, v12, v29
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v29); v31 = U(r1); }
	if (ex) v29 = imov(3, 3, 0); // 141: v_interp_mov_f32_e32 v29, p10, attr3.w
	// 144: s_load_dwordx2 s[96:97], s[64:65], 0x158
	s96 = ubo(20);
	s97 = ubo(21);
	// 145: v_mac_f32_e32 v31, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 146: v_mul_f32_sdwa v16, v30, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v16)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 147: s_load_dwordx2 s[98:99], s[64:65], 0x194
	s98 = ubo(22);
	s99 = ubo(23);
	// 148: s_load_dword s100, s[64:65], 0x108
	s100 = ubo(24);
	// 149: s_load_dword s72, s[64:65], 0x3c
	s72 = ubo(25);
	// 150: v_rsq_f32_e32 v30, v31
	if (ex) { v30 = U(inversesqrt(flush(F(v31)))); }
	// 151: v_fma_mix_f32 v31, 1.0, v29, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v10))); v31 = U(r0); }
	if (ex) v29 = imov(3, 3, 1); // 152: v_interp_mov_f32_e32 v29, p20, attr3.w
	// 153: v_log_f32_e32 v16, v16
	if (ex) { v16 = U(log2(flush(F(v16)))); }
	// 154: s_load_dword s73, s[64:65], 0x1c0
	s73 = ubo(26);
	// 155: v_mul_f32_e32 v30, vcc_lo, v30
	if (ex) { float r0 = esc_fmul(F(s106), F(v30)); v30 = U(r0); }
	// 156: s_load_dwordx2 vcc, s[64:65], 0x88
	s106 = ubo(27);
	s107 = ubo(28);
	// 157: v_fma_mix_f32 v31, v0, v31, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32(v10)); v31 = U(r0); }
	// 158: v_fma_mix_f32 v32, 1.0, v29, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v10))); v32 = U(r0); }
	// 159: v_rcp_f32_e32 v29, s75
	if (ex) { v29 = U((1.0 / flush(F(s75)))); }
	// 160: v_mad_f32 v10, v30, v11, v13
	if (ex) { precise float r0 = F(v30) * F(v11); precise float r1 = r0 + F(v13); v10 = U(r1); }
	// 161: v_mad_f32 v11, v30, -v12, v14
	if (ex) { precise float r0 = F(v30) * (-F(v12)); precise float r1 = r0 + F(v14); v11 = U(r1); }
	// 162: v_mul_f32_e32 v16, s44, v16
	if (ex) { float r0 = esc_fmul(F(s44), F(v16)); v16 = U(r0); }
	// 163: v_mac_f32_e32 v31, v32, v1
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 164: v_mov_b32_e32 v12, 0.5
	if (ex) { v12 = 0x3f000000u; }
	// 166: v_mad_f32 v33, vcc_lo, v10, s62
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + F(s62); v33 = U(r1); }
	// 167: v_mad_f32 v34, vcc_hi, v11, s63
	if (ex) { precise float r0 = F(s107) * F(v11); precise float r1 = r0 + F(s63); v34 = U(r1); }
	// 168: v_exp_f32_e32 v46, v16
	if (ex) { v46 = U(exp2(flush(F(v16)))); }
	// 169: image_sample v[10:11], [v9, v31], s[24:31], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v9), F(v31))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 170: s_load_dword vcc_lo, s[64:65], 0x148
	s106 = ubo(29);
	// 171: s_load_dword vcc_hi, s[64:65], 0x188
	s107 = ubo(30);
	// 172: s_load_dword s101, s[68:69], 0x970
	s101 = ubo(31);
	m24 = ex && (F(0x3f800000u) > F(s72)); // 173: v_cmp_gt_f32_sdwa s[24:25], 1.0, s72 src0_sel:DWORD src1_sel:DWORD
	// 175: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 176: v_rcp_f32_e32 v30, vcc_hi
	if (ex) { v30 = U((1.0 / flush(F(s107)))); }
	// 177: v_mul_f32_sdwa v48, s101, s46 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s101), F(s46)); v48 = U(r0); }
	// 178: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	s106 = 0x3d4ccccdu; // 179: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 180: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 182: v_mac_f32_e32 v33, s47, v7
	if (ex) { precise float r0 = F(s47) * F(v7); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 183: v_mac_f32_e32 v34, s47, v8
	if (ex) { precise float r0 = F(s47) * F(v8); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 184: v_max_f32_sdwa v9, vcc_lo, s96 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = U(fmax_e(F(s106), F(s96))); }
	// 185: v_max_f32_sdwa v31, vcc_lo, s98 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v31 = U(fmax_e(F(s106), F(s98))); }
	m106 = ex && (F(0x3f800000u) <= F(s72)); // 186: v_cmp_le_f32_sdwa vcc, 1.0, s72 src0_sel:DWORD src1_sel:DWORD
	// 188: v_mad_f32 v6, 2.0, s97, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s97); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 189: image_sample v47, v[33:34], s[88:95], s[32:35] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v33), F(v34))); if (ex) { v47 = U(r[0]); } }
	// 190: v_mad_f32 v5, 2.0, s99, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s99); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 191: v_mad_f32 v4, 2.0, s100, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s100); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 192: v_rcp_f32_e32 v32, v31
	if (ex) { v32 = U((1.0 / flush(F(v31)))); }
	// 193: v_add_f32_e32 v36, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v36 = U(r0); }
	// 194: v_rcp_f32_e32 v31, v9
	if (ex) { v31 = U((1.0 / flush(F(v9)))); }
	// 195: v_add_f32_e32 v38, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v38 = U(r0); }
	// 196: v_add_f32_e32 v41, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v41 = U(r0); }
	// 197: image_sample v[4:6], v[33:34], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v33), F(v34))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 198: v_mul_f32_sdwa v35, v35, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v36)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 199: v_cndmask_b32_sdwa v40, 1.0, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v40 = (m106 ? 0x00000000u : 0x3f800000u); }
	// 200: v_mul_f32_sdwa v30, v30, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v38)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	m106 = ex && !(F(s73) <= F(s72)); // 201: v_cmp_nle_f32_sdwa vcc, s73, s72 src0_sel:DWORD src1_sel:DWORD
	// 202: v_mul_f32_sdwa v36, v29, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v29), F(v41)); float cl = clamp(r0, 0.0, 1.0); v36 = U(cl); }
	// 203: image_sample v29, v[33:34], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v33), F(v34))); if (ex) { v29 = U(r[0]); } }
	// 204: v_add_f32_e32 v35, s96, v35
	if (ex) { float r0 = esc_fadd(F(s96), F(v35)); v35 = U(r0); }
	// 205: v_add_f32_e32 v38, s98, v30
	if (ex) { float r0 = esc_fadd(F(s98), F(v30)); v38 = U(r0); }
	// 206: v_cndmask_b32_sdwa v52, 0, s73, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v52 = (m106 ? s73 : 0x00000000u); }
	// 207: s_load_dword vcc_lo, s[64:65], 0x21c
	s106 = ubo(32);
	// 208: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 209: v_add_f32_sdwa v35, -1.0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v35)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 210: v_add_f32_sdwa v33, -1.0, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v38)); float cl = clamp(r0, 0.0, 1.0); v33 = U(cl); }
	// 212: v_rcp_f32_e32 v9, vcc_lo
	if (ex) { v9 = U((1.0 / flush(F(s106)))); }
	// 213: s_load_dwordx2 vcc, s[64:65], 0x230
	s106 = ubo(33);
	s107 = ubo(34);
	// 214: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 215: v_mul_f32_e32 v35, v31, v35
	if (ex) { float r0 = esc_fmul(F(v31), F(v35)); v35 = U(r0); }
	// 216: v_mul_f32_e32 v33, v32, v33
	if (ex) { float r0 = esc_fmul(F(v32), F(v33)); v33 = U(r0); }
	// 218: v_mul_f32_sdwa v9, vcc_lo, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v9)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 219: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 220: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	m10 = ex && !(F(v35) <= F(s72)); // 221: v_cmp_nle_f32_sdwa s[10:11], v35, s72 src0_sel:DWORD src1_sel:DWORD
	m8 = ex && !(F(v33) <= F(s72)); // 222: v_cmp_nle_f32_sdwa s[8:9], v33, s72 src0_sel:DWORD src1_sel:DWORD
	// 223: v_mul_f32_e32 v31, vcc_hi, v9
	if (ex) { float r0 = esc_fmul(F(s107), F(v9)); v31 = U(r0); }
	// 224: v_mov_b32_e32 v53, 1.0
	if (ex) { v53 = 0x3f800000u; }
	// 225: v_mov_b32_e32 v54, 0
	if (ex) { v54 = 0x00000000u; }
	// 226: v_cndmask_b32_e64 v34, 0, v35, s[10:11]
	if (ex) { v34 = (m10 ? v35 : 0x00000000u); }
	// 227: v_cndmask_b32_e64 v32, 0, v33, s[8:9]
	if (ex) { v32 = (m8 ? v33 : 0x00000000u); }
	m106 = ex && !(F(v31) <= F(s72)); // 228: v_cmp_nle_f32_sdwa vcc, v31, s72 src0_sel:DWORD src1_sel:DWORD
	// 230: v_cndmask_b32_e64 v11, v11, s70, s[20:21]
	if (ex) { v11 = (m20 ? s70 : v11); }
	// 231: v_cndmask_b32_e64 v38, v10, s71, s[22:23]
	if (ex) { v38 = (m22 ? s71 : v10); }
	// 232: v_mov_b32_e32 v55, 0
	if (ex) { v55 = 0x00000000u; }
	// 233: v_mul_f32_e32 v43, v11, v36
	if (ex) { float r0 = esc_fmul(F(v11), F(v36)); v43 = U(r0); }
	m8 = ex && !(F(v38) <= F(s72)); // 234: v_cmp_nle_f32_sdwa s[8:9], v38, s72 src0_sel:DWORD src1_sel:DWORD
	m10 = ex && !(F(v43) <= F(s72)); // 235: v_cmp_nle_f32_sdwa s[10:11], v43, s72 src0_sel:DWORD src1_sel:DWORD
	// 236: v_cndmask_b32_e64 v36, 0, v38, s[8:9]
	if (ex) { v36 = (m8 ? v38 : 0x00000000u); }
	// 237: v_cndmask_b32_e64 v41, 0, v43, s[10:11]
	if (ex) { v41 = (m10 ? v43 : 0x00000000u); }
	// 239: v_mad_f32 v42, v47, v42, s61
	if (ex) { precise float r0 = F(v47) * F(v42); precise float r1 = r0 + F(s61); v42 = U(r1); }
	// 241: v_mul_f32_e32 v10, s45, v29
	if (ex) { float r0 = esc_fmul(F(s45), F(v29)); v10 = U(r0); }
	// 242: v_cndmask_b32_e32 v29, 0, v31, vcc
	if (ex) { v29 = (m106 ? v31 : 0x00000000u); }
	m106 = m24; // 243: s_mov_b64 vcc, s[24:25]
	// 244: v_mul_f32_e32 v11, v10, v46
	if (ex) { float r0 = esc_fmul(F(v10), F(v46)); v11 = U(r0); }
	// 245: image_sample v[10:12], v[11:12], s[80:87], s[76:79] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v11), F(v12))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 247: v_mul_f32_e32 v47, v48, v10
	if (ex) { float r0 = esc_fmul(F(v48), F(v10)); v47 = U(r0); }
	// 248: v_mul_f32_e32 v46, v48, v12
	if (ex) { float r0 = esc_fmul(F(v48), F(v12)); v46 = U(r0); }
	// 249: v_mul_f32_e32 v48, v48, v11
	if (ex) { float r0 = esc_fmul(F(v48), F(v11)); v48 = U(r0); }
	bool c249 = m106; // 250: s_cbranch_vccz 53 (uniforme: vcc de dos escalares)
	if (c249) {
		// 251: s_load_dwordx8 s[40:47], s[64:65], 0xa0
		s40 = ubo(35);
		s41 = ubo(36);
		s42 = ubo(37);
		s43 = ubo(38);
		s44 = ubo(39);
		s45 = ubo(40);
		s46 = ubo(41);
		s47 = ubo(42);
		// 253: s_load_dwordx4 s[48:51], s[64:65], 0xc4
		s48 = ubo(43);
		s49 = ubo(44);
		s50 = ubo(45);
		s51 = ubo(46);
		// 256: v_mul_f32_e32 v8, s42, v13
		if (ex) { float r0 = esc_fmul(F(s42), F(v13)); v8 = U(r0); }
		// 257: v_mul_f32_e32 v11, s43, v14
		if (ex) { float r0 = esc_fmul(F(s43), F(v14)); v11 = U(r0); }
		// 258: v_mad_f32 v9, s48, v13, s46
		if (ex) { precise float r0 = F(s48) * F(v13); precise float r1 = r0 + F(s46); v9 = U(r1); }
		// 259: v_mad_f32 v10, s49, v14, s47
		if (ex) { precise float r0 = F(s49) * F(v14); precise float r1 = r0 + F(s47); v10 = U(r1); }
		// 260: v_mad_f32 v8, s74, s40, v8
		if (ex) { precise float r0 = F(s74) * F(s40); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 261: v_mad_f32 v11, s74, s41, v11
		if (ex) { precise float r0 = F(s74) * F(s41); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 262: v_mad_f32 v9, s74, s50, v9
		if (ex) { precise float r0 = F(s74) * F(s50); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 263: v_mad_f32 v10, s74, s51, v10
		if (ex) { precise float r0 = F(s74) * F(s51); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 264: image_sample v[7:8], [v8, v11], s[8:15], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v8), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); } }
		// 266: v_mad_f32 v8, s45, v8, v10
		if (ex) { precise float r0 = F(s45) * F(v8); precise float r1 = r0 + F(v10); v8 = U(r1); }
		// 267: v_mac_f32_e32 v9, s45, v7
		if (ex) { precise float r0 = F(s45) * F(v7); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 268: image_sample v[15:16], [v9, v8], s[0:7], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v9), F(v8))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); } }
		// 269: image_sample v[10:12], [v9, v8], s[24:31], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v9), F(v8))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
		// 270: image_sample v[53:55], [v9, v8], s[16:23], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx10, vec2(F(v9), F(v8))); if (ex) { v53 = U(r[0]); v54 = U(r[1]); v55 = U(r[2]); } }
		// 272: v_mad_f32 v37, 2.0, v15, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 273: v_mad_f32 v15, 2.0, v16, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v15 = U(r1); }
		// 275: v_mul_f32_e32 v45, s44, v10
		if (ex) { float r0 = esc_fmul(F(s44), F(v10)); v45 = U(r0); }
		// 276: v_mul_f32_e32 v16, s44, v11
		if (ex) { float r0 = esc_fmul(F(s44), F(v11)); v16 = U(r0); }
		// 277: v_mul_f32_e32 v39, s44, v12
		if (ex) { float r0 = esc_fmul(F(s44), F(v12)); v39 = U(r0); }
		// 278: v_mul_f32_e32 v10, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v10 = U(r0); }
		// 279: v_mac_f32_e32 v10, v15, v15
		if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 280: v_sub_f32_e32 v10, 1.0, v10
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
		// 281: v_max_f32_e32 v10, 0, v10
		if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
		// 282: v_sqrt_f32_e32 v44, v10
		if (ex) { v44 = U(sqrt(flush(F(v10)))); }
	}
	// 283: v_mul_f32_e32 v10, v37, v40
	if (ex) { float r0 = esc_fmul(F(v37), F(v40)); v10 = U(r0); }
	m106 = ex && (F(0x3f000000u) > F(v4)); // 284: v_cmp_gt_f32_e32 vcc, 0.5, v4
	// 286: v_mul_f32_sdwa v49, v4, v53 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v53)); float om = esc_fmul(r0, 2.0); v49 = U(om); }
	// 287: v_mad_f32 v51, 2.0, v5, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xc0000000u); v51 = U(r1); }
	// 288: v_sub_f32_e32 v50, 1.0, v54
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v54)); v50 = U(r0); }
	// 289: v_mad_f32 v7, 2.0, v6, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xc0000000u); v7 = U(r1); }
	// 290: v_sub_f32_e32 v9, 1.0, v55
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v55)); v9 = U(r0); }
	// 291: v_mul_f32_e32 v8, v15, v40
	if (ex) { float r0 = esc_fmul(F(v15), F(v40)); v8 = U(r0); }
	// 292: v_sub_f32_e32 v15, 1.0, v53
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v53)); v15 = U(r0); }
	// 293: v_mul_f32_sdwa v12, v6, v55 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v6), F(v55)); float om = esc_fmul(r0, 2.0); v12 = U(om); }
	// 294: v_add_f32_e32 v11, 0x358637bd, v44
	if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v44)); v11 = U(r0); }
	// 295: v_mad_f32 v44, v48, v16, -v48
	if (ex) { precise float r0 = F(v48) * F(v16); precise float r1 = r0 + (-F(v48)); v44 = U(r1); }
	// 296: v_mad_f32 v37, v47, v45, -v47
	if (ex) { precise float r0 = F(v47) * F(v45); precise float r1 = r0 + (-F(v47)); v37 = U(r1); }
	// 297: v_mul_f32_sdwa v45, v5, v54 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v54)); float om = esc_fmul(r0, 2.0); v45 = U(om); }
	// 298: v_mad_f32 v39, v46, v39, -v46
	if (ex) { precise float r0 = F(v46) * F(v39); precise float r1 = r0 + (-F(v46)); v39 = U(r1); }
	m12 = ex; // 299: s_mov_b64 s[12:13], exec
	// 300: v_mad_f32 v16, v40, v37, v47
	if (ex) { precise float r0 = F(v40) * F(v37); precise float r1 = r0 + F(v47); v16 = U(r1); }
	// 301: v_mul_f32_e32 v47, v10, v10
	if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v47 = U(r0); }
	// 302: v_mad_f32 v37, v40, v44, v48
	if (ex) { precise float r0 = F(v40) * F(v44); precise float r1 = r0 + F(v48); v37 = U(r1); }
	// 303: v_mad_f32 v44, 2.0, v4, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xc0000000u); v44 = U(r1); }
	// 304: v_mad_f32 v39, v40, v39, v46
	if (ex) { precise float r0 = F(v40) * F(v39); precise float r1 = r0 + F(v46); v39 = U(r1); }
	// 305: v_mad_f32 v46, v9, v7, 1.0
	if (ex) { precise float r0 = F(v9) * F(v7); precise float r1 = r0 + F(0x3f800000u); v46 = U(r1); }
	// 306: v_mad_f32 v48, v8, v8, v47
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v47); v48 = U(r1); }
	// 307: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 308: v_mad_f32 v47, v15, v44, 1.0
	if (ex) { precise float r0 = F(v15) * F(v44); precise float r1 = r0 + F(0x3f800000u); v47 = U(r1); }
	// 309: v_mad_f32 v44, v50, v51, 1.0
	if (ex) { precise float r0 = F(v50) * F(v51); precise float r1 = r0 + F(0x3f800000u); v44 = U(r1); }
	// 310: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 311: v_mac_f32_e32 v48, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 312: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 313: v_cndmask_b32_e32 v47, v47, v49, vcc
	if (ex) { v47 = (m106 ? v49 : v47); }
	m106 = ex && (F(0x3f000000u) > F(v5)); // 314: v_cmp_gt_f32_e32 vcc, 0.5, v5
	// 315: v_sub_f32_e32 v47, v47, v4
	if (ex) { float r0 = esc_fsub(F(v47), F(v4)); v47 = U(r0); }
	// 316: v_cndmask_b32_e32 v44, v44, v45, vcc
	if (ex) { v44 = (m106 ? v45 : v44); }
	m106 = ex && (F(0x3f000000u) > F(v6)); // 317: v_cmp_gt_f32_e32 vcc, 0.5, v6
	// 318: v_mac_f32_e32 v4, v47, v40
	if (ex) { precise float r0 = F(v47) * F(v40); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 319: v_sub_f32_e32 v45, v44, v5
	if (ex) { float r0 = esc_fsub(F(v44), F(v5)); v45 = U(r0); }
	// 320: v_cndmask_b32_e32 v47, v46, v12, vcc
	if (ex) { v47 = (m106 ? v12 : v46); }
	// 321: v_rsq_f32_e32 v46, v48
	if (ex) { v46 = U(inversesqrt(flush(F(v48)))); }
	// 322: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 323: v_mad_f32 v48, v40, v45, v5
	if (ex) { precise float r0 = F(v40) * F(v45); precise float r1 = r0 + F(v5); v48 = U(r1); }
	// 324: v_sub_f32_e32 v5, v47, v6
	if (ex) { float r0 = esc_fsub(F(v47), F(v6)); v5 = U(r0); }
	// 325: v_mul_f32_e32 v45, v46, v10
	if (ex) { float r0 = esc_fmul(F(v46), F(v10)); v45 = U(r0); }
	// 326: v_mul_f32_e32 v10, v46, v11
	if (ex) { float r0 = esc_fmul(F(v46), F(v11)); v10 = U(r0); }
	// 327: v_mul_f32_e32 v46, v46, v8
	if (ex) { float r0 = esc_fmul(F(v46), F(v8)); v46 = U(r0); }
	// 328: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 329: v_mad_f32 v49, v40, v5, v6
	if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(v6); v49 = U(r1); }
	// 330: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 331: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 332: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	ex = ex && (F(s72) < F(v43)); // 333: v_cmpx_lt_f32_e32 s72, v43
	// 335: s_load_dwordx4 s[8:11], s[64:65], 0xe0
	s8 = ubo(47);
	s9 = ubo(48);
	s10 = ubo(49);
	// 336: s_load_dword vcc_lo, s[64:65], 0xfc
	s106 = ubo(50);
	// 339: image_sample v[5:7], v[13:14], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v13), F(v14))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	// 340: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 341: v_mov_b32_e32 v44, s8
	if (ex) { v44 = s8; }
	// 342: v_mov_b32_e32 v15, s9
	if (ex) { v15 = s9; }
	// 343: v_mov_b32_e32 v9, s10
	if (ex) { v9 = s10; }
	// 345: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 346: v_mad_f32 v6, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 347: v_mul_f32_e32 v40, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v40 = U(r0); }
	// 348: v_mac_f32_e32 v40, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 349: v_sub_f32_e32 v40, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v40 = U(r0); }
	// 350: v_max_f32_e32 v40, 0, v40
	if (ex) { v40 = U(fmax_e(F(0x00000000u), F(v40))); }
	// 351: v_sqrt_f32_e32 v47, v40
	if (ex) { v47 = U(sqrt(flush(F(v40)))); }
	ex = m12; // 352: s_mov_b64 exec, s[12:13]
	// 353: v_sub_f32_e32 v40, v5, v45
	if (ex) { float r0 = esc_fsub(F(v5), F(v45)); v40 = U(r0); }
	// 354: v_sub_f32_e32 v43, v6, v46
	if (ex) { float r0 = esc_fsub(F(v6), F(v46)); v43 = U(r0); }
	// 355: v_sub_f32_e32 v47, v47, v10
	if (ex) { float r0 = esc_fsub(F(v47), F(v10)); v47 = U(r0); }
	// 356: v_sub_f32_e32 v5, v44, v4
	if (ex) { float r0 = esc_fsub(F(v44), F(v4)); v5 = U(r0); }
	// 357: v_sub_f32_e32 v6, v15, v48
	if (ex) { float r0 = esc_fsub(F(v15), F(v48)); v6 = U(r0); }
	// 358: v_mac_f32_e32 v45, v40, v41
	if (ex) { precise float r0 = F(v40) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 359: v_mac_f32_e32 v46, v43, v41
	if (ex) { precise float r0 = F(v43) * F(v41); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 360: v_mac_f32_e32 v10, v47, v41
	if (ex) { precise float r0 = F(v47) * F(v41); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 361: v_sub_f32_e32 v40, v9, v49
	if (ex) { float r0 = esc_fsub(F(v9), F(v49)); v40 = U(r0); }
	// 362: v_sub_f32_e32 v11, v11, v42
	if (ex) { float r0 = esc_fsub(F(v11), F(v42)); v11 = U(r0); }
	// 363: v_mul_f32_e32 v12, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v12 = U(r0); }
	// 364: v_mul_f32_e32 v9, v7, v41
	if (ex) { float r0 = esc_fmul(F(v7), F(v41)); v9 = U(r0); }
	// 365: v_mov_b32_e32 v7, 0x3f4ccccd
	if (ex) { v7 = 0x3f4ccccdu; }
	// 366: v_mac_f32_e32 v4, v5, v41
	if (ex) { precise float r0 = F(v5) * F(v41); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 367: v_mad_f32 v8, v41, v11, v42
	if (ex) { precise float r0 = F(v41) * F(v11); precise float r1 = r0 + F(v42); v8 = U(r1); }
	// 368: v_mac_f32_e32 v12, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 369: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 370: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 371: v_mac_f32_e32 v48, v6, v41
	if (ex) { precise float r0 = F(v6) * F(v41); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 372: v_mac_f32_e32 v49, v40, v41
	if (ex) { precise float r0 = F(v40) * F(v41); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 373: v_mac_f32_e32 v12, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 374: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 375: v_rsq_f32_e32 v12, v12
	if (ex) { v12 = U(inversesqrt(flush(F(v12)))); }
	// 376: v_mul_f32_e32 v40, v12, v45
	if (ex) { float r0 = esc_fmul(F(v12), F(v45)); v40 = U(r0); }
	// 377: v_mul_f32_e32 v15, v12, v46
	if (ex) { float r0 = esc_fmul(F(v12), F(v46)); v15 = U(r0); }
	// 378: v_mul_f32_e32 v12, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v12 = U(r0); }
	ex = ex && (F(s72) < F(v38)); // 379: v_cmpx_lt_f32_e32 s72, v38
	// 381: s_load_dwordx2 vcc, s[64:65], 0x120
	s106 = ubo(51);
	s107 = ubo(52);
	// 383: v_mad_f32 v7, vcc_hi, v8, -v8
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + (-F(v8)); v7 = U(r1); }
	// 384: v_mad_f32 v11, vcc_lo, v4, -v4
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + (-F(v4)); v11 = U(r1); }
	// 385: v_mad_f32 v41, vcc_lo, v48, -v48
	if (ex) { precise float r0 = F(s106) * F(v48); precise float r1 = r0 + (-F(v48)); v41 = U(r1); }
	// 386: v_mad_f32 v10, vcc_lo, v49, -v49
	if (ex) { precise float r0 = F(s106) * F(v49); precise float r1 = r0 + (-F(v49)); v10 = U(r1); }
	// 387: v_mad_f32 v7, v38, v7, v8
	if (ex) { precise float r0 = F(v38) * F(v7); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 388: v_mad_f32 v11, v38, v11, v4
	if (ex) { precise float r0 = F(v38) * F(v11); precise float r1 = r0 + F(v4); v11 = U(r1); }
	// 389: v_mad_f32 v41, v38, v41, v48
	if (ex) { precise float r0 = F(v38) * F(v41); precise float r1 = r0 + F(v48); v41 = U(r1); }
	// 390: v_mad_f32 v42, v38, v10, v49
	if (ex) { precise float r0 = F(v38) * F(v10); precise float r1 = r0 + F(v49); v42 = U(r1); }
	ex = m12; // 391: s_mov_b64 exec, s[12:13]
	// 392: v_sub_f32_e32 v10, v11, v4
	if (ex) { float r0 = esc_fsub(F(v11), F(v4)); v10 = U(r0); }
	// 393: v_sub_f32_e32 v11, v41, v48
	if (ex) { float r0 = esc_fsub(F(v41), F(v48)); v11 = U(r0); }
	// 394: v_sub_f32_e32 v38, v42, v49
	if (ex) { float r0 = esc_fsub(F(v42), F(v49)); v38 = U(r0); }
	// 395: v_sub_f32_e32 v41, v7, v8
	if (ex) { float r0 = esc_fsub(F(v7), F(v8)); v41 = U(r0); }
	// 396: v_mov_b32_e32 v7, 0x3f4ccccd
	if (ex) { v7 = 0x3f4ccccdu; }
	// 397: v_mac_f32_e32 v4, v10, v36
	if (ex) { precise float r0 = F(v10) * F(v36); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 398: v_mad_f32 v42, v36, v11, v48
	if (ex) { precise float r0 = F(v36) * F(v11); precise float r1 = r0 + F(v48); v42 = U(r1); }
	// 399: v_mad_f32 v43, v36, v38, v49
	if (ex) { precise float r0 = F(v36) * F(v38); precise float r1 = r0 + F(v49); v43 = U(r1); }
	// 400: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 401: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 402: v_mac_f32_e32 v8, v41, v36
	if (ex) { precise float r0 = F(v41) * F(v36); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 403: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	ex = ex && (F(s72) < F(v35)); // 404: v_cmpx_lt_f32_e32 s72, v35
	// 406: s_load_dword vcc_lo, s[64:65], 0x14c
	s106 = ubo(53);
	// 407: s_load_dwordx4 s[0:3], s[64:65], 0x130
	s0 = ubo(54);
	s1 = ubo(55);
	s2 = ubo(56);
	// 409: v_mov_b32_e32 v7, vcc_lo
	if (ex) { v7 = s106; }
	// 410: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 411: v_mov_b32_e32 v11, s1
	if (ex) { v11 = s1; }
	// 412: v_mov_b32_e32 v36, s2
	if (ex) { v36 = s2; }
	ex = m12; // 413: s_mov_b64 exec, s[12:13]
	m106 = m12; // 414: s_mov_b64 vcc, s[12:13]
	// 415: v_sub_f32_e32 v10, v10, v4
	if (ex) { float r0 = esc_fsub(F(v10), F(v4)); v10 = U(r0); }
	// 416: v_sub_f32_e32 v11, v11, v42
	if (ex) { float r0 = esc_fsub(F(v11), F(v42)); v11 = U(r0); }
	// 417: v_sub_f32_e32 v35, v36, v43
	if (ex) { float r0 = esc_fsub(F(v36), F(v43)); v35 = U(r0); }
	// 418: v_sub_f32_e32 v36, v7, v8
	if (ex) { float r0 = esc_fsub(F(v7), F(v8)); v36 = U(r0); }
	// 419: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 420: v_mad_f32 v41, v34, v10, v4
	if (ex) { precise float r0 = F(v34) * F(v10); precise float r1 = r0 + F(v4); v41 = U(r1); }
	// 421: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 422: v_mac_f32_e32 v42, v11, v34
	if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 423: v_mad_f32 v36, v34, v36, v8
	if (ex) { precise float r0 = F(v34) * F(v36); precise float r1 = r0 + F(v8); v36 = U(r1); }
	// 424: v_mac_f32_e32 v43, v35, v34
	if (ex) { precise float r0 = F(v35) * F(v34); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 425: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	ex = ex && (F(s72) < F(v33)); // 426: v_cmpx_lt_f32_e32 s72, v33
	// 428: s_load_dwordx4 s[0:3], s[64:65], 0x170
	s0 = ubo(57);
	s1 = ubo(58);
	s2 = ubo(59);
	// 430: v_mov_b32_e32 v7, s0
	if (ex) { v7 = s0; }
	// 431: v_mov_b32_e32 v34, s1
	if (ex) { v34 = s1; }
	// 432: v_mov_b32_e32 v10, s2
	if (ex) { v10 = s2; }
	ex = m106; // 433: s_mov_b64 exec, vcc
	// 434: v_sub_f32_e32 v11, v7, v41
	if (ex) { float r0 = esc_fsub(F(v7), F(v41)); v11 = U(r0); }
	// 435: v_sub_f32_e32 v33, v34, v42
	if (ex) { float r0 = esc_fsub(F(v34), F(v42)); v33 = U(r0); }
	// 436: v_sub_f32_e32 v10, v10, v43
	if (ex) { float r0 = esc_fsub(F(v10), F(v43)); v10 = U(r0); }
	// 437: v_sub_f32_e32 v7, 0x3f4ccccd, v36
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v36)); v7 = U(r0); }
	m106 = ex && (F(s73) > F(s72)); // 438: v_cmp_gt_f32_sdwa vcc, s73, s72 src0_sel:DWORD src1_sel:DWORD
	// 439: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 440: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 441: v_mac_f32_e32 v41, v11, v32
	if (ex) { precise float r0 = F(v11) * F(v32); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 442: v_mac_f32_e32 v42, v33, v32
	if (ex) { precise float r0 = F(v33) * F(v32); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 443: v_mac_f32_e32 v43, v10, v32
	if (ex) { precise float r0 = F(v10) * F(v32); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 444: v_mac_f32_e32 v36, v7, v32
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 445: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	bool c445 = m106; // 446: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c445) {
		// 447: s_load_dwordx2 vcc, s[64:65], 0x1b8
		s106 = ubo(60);
		s107 = ubo(61);
		// 449: s_load_dword s16, s[64:65], 0x1b0
		s16 = ubo(62);
		// 451: v_mad_f32 v7, s74, vcc_lo, v13
		if (ex) { precise float r0 = F(s74) * F(s106); precise float r1 = r0 + F(v13); v7 = U(r1); }
		// 452: v_mad_f32 v8, s74, vcc_hi, v14
		if (ex) { precise float r0 = F(s74) * F(s107); precise float r1 = r0 + F(v14); v8 = U(r1); }
		// 453: image_sample v[4:6], v[13:14], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx12, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 454: v_mul_f32_sdwa v32, s101, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s101), F(s16)); v32 = U(r0); }
		// 455: image_sample v7, v[7:8], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx13, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 457: v_mul_f32_e32 v8, v32, v4
		if (ex) { float r0 = esc_fmul(F(v32), F(v4)); v8 = U(r0); }
		// 459: v_mul_f32_e32 v4, v32, v7
		if (ex) { float r0 = esc_fmul(F(v32), F(v7)); v4 = U(r0); }
		// 460: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 461: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 462: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 463: v_sub_f32_e32 v6, v7, v16
	if (ex) { float r0 = esc_fsub(F(v7), F(v16)); v6 = U(r0); }
	// 464: v_sub_f32_e32 v5, v5, v37
	if (ex) { float r0 = esc_fsub(F(v5), F(v37)); v5 = U(r0); }
	// 465: v_sub_f32_e32 v7, v4, v39
	if (ex) { float r0 = esc_fsub(F(v4), F(v39)); v7 = U(r0); }
	m106 = ex && (F(s72) < F(v31)); // 466: v_cmp_lt_f32_e32 vcc, s72, v31
	// 467: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 468: v_mad_f32 v38, v52, v6, v16
	if (ex) { precise float r0 = F(v52) * F(v6); precise float r1 = r0 + F(v16); v38 = U(r1); }
	// 469: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 470: v_mac_f32_e32 v37, v5, v52
	if (ex) { precise float r0 = F(v5) * F(v52); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 471: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 472: v_mac_f32_e32 v39, v7, v52
	if (ex) { precise float r0 = F(v7) * F(v52); precise float r1 = r0 + F(v39); v39 = U(r1); }
	s18 = 0x3f800000u; // 473: s_mov_b32 s18, 1.0
	bool c473 = subgroupAny(m106); // 474: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c473) {
		// 475: s_load_dwordx2 s[12:13], s[64:65], 0x220
		s12 = ubo(63);
		s13 = ubo(64);
		// 477: s_load_dwordx2 s[14:15], s[64:65], 0x200
		s14 = ubo(65);
		s15 = ubo(66);
		// 478: s_load_dwordx2 s[16:17], s[64:65], 0x1f0
		s16 = ubo(67);
		s17 = ubo(68);
		// 479: s_load_dword vcc_lo, s[64:65], 0x1f8
		s106 = ubo(69);
		// 480: s_load_dwordx4 s[8:11], s[64:65], 0x1e0
		s8 = ubo(70);
		s9 = ubo(71);
		s10 = ubo(72);
		// 481: s_load_dword s18, s[64:65], 0x210
		s18 = ubo(73);
		// 483: v_mad_f32 v4, s74, s12, v13
		if (ex) { precise float r0 = F(s74) * F(s12); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 484: v_mad_f32 v5, s74, s13, v14
		if (ex) { precise float r0 = F(s74) * F(s13); precise float r1 = r0 + F(v14); v5 = U(r1); }
		// 485: v_mul_f32_e32 v31, s14, v12
		if (ex) { float r0 = esc_fmul(F(s14), F(v12)); v31 = U(r0); }
		// 486: v_sub_f32_sdwa v30, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v30 = U(r0); }
		// 487: v_mul_f32_sdwa v14, s101, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s101), F(s8)); v14 = U(r0); }
		// 488: v_mul_f32_sdwa v13, s101, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s101), F(s9)); v13 = U(r0); }
		// 489: image_sample v[4:5], v[4:5], s[0:7], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx14, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 490: v_mul_f32_sdwa v16, s101, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s101), F(s10)); v16 = U(r0); }
		// 491: v_rcp_f32_e32 v30, v30
		if (ex) { v30 = U((1.0 / flush(F(v30)))); }
		// 493: v_mad_f32 v32, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
		// 494: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 495: v_mul_f32_e32 v4, v32, v32
		if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v4 = U(r0); }
		// 496: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 497: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 498: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 499: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 500: v_mul_f32_e32 v6, v4, v40
		if (ex) { float r0 = esc_fmul(F(v4), F(v40)); v6 = U(r0); }
		// 501: v_mul_f32_e32 v7, v4, v15
		if (ex) { float r0 = esc_fmul(F(v4), F(v15)); v7 = U(r0); }
		// 502: v_madak_f32 v4, v4, v12, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 503: v_mac_f32_e32 v6, v32, v31
		if (ex) { precise float r0 = F(v32) * F(v31); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 504: v_mac_f32_e32 v7, v5, v31
		if (ex) { precise float r0 = F(v5) * F(v31); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 505: v_mul_f32_e32 v31, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v31 = U(r0); }
		// 506: v_mac_f32_e32 v31, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 507: v_mac_f32_e32 v31, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 508: v_rsq_f32_e32 v31, v31
		if (ex) { v31 = U(inversesqrt(flush(F(v31)))); }
		// 509: v_mul_f32_e32 v35, s15, v31
		if (ex) { float r0 = esc_fmul(F(s15), F(v31)); v35 = U(r0); }
		// 510: v_mad_f32 v4, v4, v31, -1.0
		if (ex) { precise float r0 = F(v4) * F(v31); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 511: v_mul_f32_e32 v31, v35, v6
		if (ex) { float r0 = esc_fmul(F(v35), F(v6)); v31 = U(r0); }
		// 512: v_mul_f32_e32 v5, v35, v7
		if (ex) { float r0 = esc_fmul(F(v35), F(v7)); v5 = U(r0); }
		// 513: v_mad_f32 v4, s15, v4, 1.0
		if (ex) { precise float r0 = F(s15) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 514: v_mul_f32_e32 v35, v19, v31
		if (ex) { float r0 = esc_fmul(F(v19), F(v31)); v35 = U(r0); }
		// 515: v_mul_f32_e32 v32, v17, v31
		if (ex) { float r0 = esc_fmul(F(v17), F(v31)); v32 = U(r0); }
		// 516: v_mul_f32_e32 v6, v22, v31
		if (ex) { float r0 = esc_fmul(F(v22), F(v31)); v6 = U(r0); }
		// 517: v_mad_f32 v7, v24, v5, v35
		if (ex) { precise float r0 = F(v24) * F(v5); precise float r1 = r0 + F(v35); v7 = U(r1); }
		// 518: v_mad_f32 v8, v25, v5, v32
		if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v32); v8 = U(r1); }
		// 519: v_mac_f32_e32 v6, v5, v23
		if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 520: v_mac_f32_e32 v7, v4, v18
		if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 521: v_mac_f32_e32 v8, v4, v20
		if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 522: v_mac_f32_e32 v6, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 523: v_mul_f32_e32 v4, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v4 = U(r0); }
		// 524: v_mul_f32_e32 v5, v7, v27
		if (ex) { float r0 = esc_fmul(F(v7), F(v27)); v5 = U(r0); }
		// 525: v_mac_f32_e32 v4, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 526: v_mac_f32_e32 v5, v26, v8
		if (ex) { precise float r0 = F(v26) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 527: v_mad_f32 v26, v6, v6, v4
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v26 = U(r1); }
		// 528: v_mad_f32 v4, v6, v28, v5
		if (ex) { precise float r0 = F(v6) * F(v28); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 529: v_rsq_f32_e32 v5, v26
		if (ex) { v5 = U(inversesqrt(flush(F(v26)))); }
		// 530: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 531: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 532: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 533: v_mul_f32_e32 v4, s16, v4
		if (ex) { float r0 = esc_fmul(F(s16), F(v4)); v4 = U(r0); }
		// 534: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 535: v_add_f32_sdwa v4, -s17, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v4))); v4 = U(r0); }
		// 536: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 537: v_mul_f32_sdwa v5, v30, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v30), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 538: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 539: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 540: v_mul_f32_e32 v26, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v26 = U(r0); }
		// 541: v_mul_f32_e32 v4, v14, v26
		if (ex) { float r0 = esc_fmul(F(v14), F(v26)); v4 = U(r0); }
		// 542: v_mul_f32_e32 v5, v13, v26
		if (ex) { float r0 = esc_fmul(F(v13), F(v26)); v5 = U(r0); }
		// 543: v_mul_f32_e32 v16, v16, v26
		if (ex) { float r0 = esc_fmul(F(v16), F(v26)); v16 = U(r0); }
	}
	// 544: v_mul_f32_e32 v13, v19, v40
	if (ex) { float r0 = esc_fmul(F(v19), F(v40)); v13 = U(r0); }
	// 545: v_mul_f32_e32 v26, v17, v40
	if (ex) { float r0 = esc_fmul(F(v17), F(v40)); v26 = U(r0); }
	// 546: v_mul_f32_e32 v22, v22, v40
	if (ex) { float r0 = esc_fmul(F(v22), F(v40)); v22 = U(r0); }
	// 547: v_interp_p1_f32_e32 v19, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 548: v_interp_p1_f32_e32 v17, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 549: v_mad_f32 v14, v24, v15, v13
	if (ex) { precise float r0 = F(v24) * F(v15); precise float r1 = r0 + F(v13); v14 = U(r1); }
	// 550: v_mac_f32_e32 v26, v15, v25
	if (ex) { precise float r0 = F(v15) * F(v25); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 551: v_mac_f32_e32 v22, v15, v23
	if (ex) { precise float r0 = F(v15) * F(v23); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v19 = iattr(0, 2); // 552: v_interp_p2_f32_e32 v19, v1, attr0.z
	// 553: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 554: v_mac_f32_e32 v14, v12, v18
	if (ex) { precise float r0 = F(v12) * F(v18); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 555: v_mac_f32_e32 v26, v12, v20
	if (ex) { precise float r0 = F(v12) * F(v20); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 556: v_mac_f32_e32 v22, v12, v21
	if (ex) { precise float r0 = F(v12) * F(v21); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 557: v_rcp_f32_e32 v12, v19
	if (ex) { v12 = U((1.0 / flush(F(v19)))); }
	if (ex) v17 = iattr(0, 1); // 558: v_interp_p2_f32_e32 v17, v1, attr0.y
	// 559: v_mul_f32_e32 v18, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v18 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 560: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 561: v_add_f32_sdwa v1, -1.0, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s18)); v1 = U(r0); }
	// 562: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(74);
	// 563: v_mul_f32_e32 v17, v12, v17
	if (ex) { float r0 = esc_fmul(F(v12), F(v17)); v17 = U(r0); }
	// 564: v_mad_f32 v13, v26, v26, v18
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v18); v13 = U(r1); }
	// 565: v_mul_f32_e32 v19, v12, v0
	if (ex) { float r0 = esc_fmul(F(v12), F(v0)); v19 = U(r0); }
	// 566: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(75);
	s1 = ubo(76);
	// 567: v_mul_f32_e32 v12, v29, v1
	if (ex) { float r0 = esc_fmul(F(v29), F(v1)); v12 = U(r0); }
	// 568: v_mad_f32 v0, -0.5, v17, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 569: v_mac_f32_e32 v13, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 570: v_mad_f32 v1, 0.5, v19, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 571: v_mac_f32_e32 v38, v29, v4
	if (ex) { precise float r0 = F(v29) * F(v4); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 572: v_mac_f32_e32 v37, v29, v5
	if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 574: v_mad_f32 v0, v3, s1, -v0
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 575: v_rsq_f32_e32 v6, v13
	if (ex) { v6 = U(inversesqrt(flush(F(v13)))); }
	// 576: v_mad_f32 v1, s0, v2, -v1
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 577: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 578: v_mac_f32_e32 v39, v29, v16
	if (ex) { precise float r0 = F(v29) * F(v16); precise float r1 = r0 + F(v39); v39 = U(r1); }
	m2 = ex; // 579: s_mov_b64 s[2:3], exec
	// 580: v_mul_f32_e32 v8, v6, v14
	if (ex) { float r0 = esc_fmul(F(v6), F(v14)); v8 = U(r0); }
	// 581: v_mul_f32_e32 v14, v6, v22
	if (ex) { float r0 = esc_fmul(F(v6), F(v22)); v14 = U(r0); }
	// 582: v_mul_f32_e32 v7, v6, v26
	if (ex) { float r0 = esc_fmul(F(v6), F(v26)); v7 = U(r0); }
	// 583: v_mad_f32 v2, |v6|, |v26|, |v8|
	if (ex) { precise float r0 = abs(F(v6)) * abs(F(v26)); precise float r1 = r0 + abs(F(v8)); v2 = U(r1); }
	// 584: v_mac_f32_e64 v2, |v22|, |v6|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v6)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 585: v_rcp_f32_e32 v6, v2
	if (ex) { v6 = U((1.0 / flush(F(v2)))); }
	// 586: v_mul_f32_e32 v13, v6, v14
	if (ex) { float r0 = esc_fmul(F(v6), F(v14)); v13 = U(r0); }
	// 587: v_mul_f32_e32 v8, v6, v8
	if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v8 = U(r0); }
	// 588: v_mul_f32_e32 v6, v6, v7
	if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v6 = U(r0); }
	// 589: v_mov_b32_e32 v7, v8
	if (ex) { v7 = v8; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 590: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 592: v_cmp_le_f32_e32 vcc, 0, v8
	// 593: v_add_f32_sdwa v7, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v7 = U(r0); }
	// 594: v_add_f32_sdwa v8, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v8 = U(r0); }
	// 595: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 596: v_cmp_le_f32_e32 vcc, 0, v6
	// 597: v_cndmask_b32_sdwa v6, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v8))) : v8); }
	ex = m2; // 598: s_mov_b64 exec, s[2:3]
	// 599: s_load_dwordx2 vcc, s[64:65], 0x90
	s106 = ubo(77);
	s107 = ubo(78);
	// 600: v_fma_f32 v15, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 602: v_max_f32_sdwa v14, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v14 = U(cl); }
	// 603: v_max_f32_sdwa v6, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v6 = U(cl); }
	// 604: v_log_f32_sdwa v8, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v43))))); }
	// 605: v_log_f32_sdwa v13, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v42))))); }
	// 606: v_mad_f32 v15, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 607: v_mad_f32 v16, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 608: v_mad_f32 v14, 0x41700000, v6, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 609: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 610: s_load_dword vcc_lo, s[64:65], 0x2c
	s106 = ubo(79);
	// 611: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 612: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	s106 = (s106 << (0x0000000cu & 31u)); // 614: s_lshl_b32 vcc_lo, vcc_lo, 12
	// 615: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 616: v_mul_f32_e32 v6, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v6 = U(r0); }
	// 617: v_fma_f32 v13, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 618: v_lshl_or_b32 v16, v16, 8, 0x84
	if (ex) { v16 = ((v16 << (0x00000008u & 31u)) | 0x00000084u); }
	// 619: v_cvt_u32_f32_e32 v7, v14
	if (ex) { v7 = cvt_u32(F(v14)); }
	// 620: v_fma_f32 v14, 0x437f0000, v12, 0x437f0000
	if (ex) { float r0 = fma(F(0x437f0000u), F(v12), F(0x437f0000u)); v14 = U(r0); }
	// 621: v_log_f32_sdwa v11, |v41| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v41))))); }
	// 622: v_and_b32_e32 v12, 0xfff, v15
	if (ex) { v12 = (0x00000fffu & v15); }
	// 623: v_and_or_b32 v15, 0xf0000f84, v16, vcc_lo
	if (ex) { v15 = ((0xf0000f84u & v16) | s106); }
	// 624: v_mad_f32 v17, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 625: v_lshlrev_b32_e32 v7, 16, v7
	if (ex) { v7 = (v7 << (0x00000010u & 31u)); }
	// 626: v_max_f32_sdwa v13, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v13 = U(cl); }
	// 627: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 628: v_and_b32_e32 v18, 0xf000ff84, v15
	if (ex) { v18 = (0xf000ff84u & v15); }
	// 629: v_cvt_pk_u8_f32 v14, v14, 3, 0
	if (ex) { v14 = cvt_pk_u8(F(v14), 0x00000003u, 0x00000000u); }
	// 630: v_exp_f32_e32 v15, v6
	if (ex) { v15 = U(exp2(flush(F(v6)))); }
	// 631: v_mul_f32_e32 v16, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v16 = U(r0); }
	// 632: v_lshlrev_b32_e32 v3, 12, v12
	if (ex) { v3 = (v12 << (0x0000000cu & 31u)); }
	// 633: v_cvt_u32_f32_e32 v6, v17
	if (ex) { v6 = cvt_u32(F(v17)); }
	// 634: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 635: v_or3_b32 v7, 0xf00000, v7, v18
	if (ex) { v7 = (0x00f00000u | v7 | v18); }
	// 636: v_mad_f32 v11, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 637: v_max_f32_sdwa v10, 0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v36)), 0.0, 1.0); v10 = U(cl); }
	// 638: v_cvt_pk_u8_f32 v8, v8, 2, v14
	if (ex) { v8 = cvt_pk_u8(F(v8), 0x00000002u, v14); }
	// 639: v_mul_f32_e32 v12, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v12 = U(r0); }
	// 640: v_exp_f32_e32 v13, v16
	if (ex) { v13 = U(exp2(flush(F(v16)))); }
	// 641: v_mul_f32_e32 v4, 0x3a83126f, v38
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v38)); v4 = U(r0); }
	// 642: v_mul_f32_e32 v5, 0x3a83126f, v37
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v37)); v5 = U(r0); }
	// 643: v_mul_f32_e32 v14, 0x3a83126f, v39
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v39)); v14 = U(r0); }
	// 644: v_and_or_b32 v2, 0xfff, v6, v3
	if (ex) { v2 = ((0x00000fffu & v6) | v3); }
	// 645: v_mul_f32_e32 v3, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v3 = U(r0); }
	// 646: v_and_b32_e32 v6, 0xf0ffff84, v7
	if (ex) { v6 = (0xf0ffff84u & v7); }
	// 647: v_cvt_u32_f32_e32 v7, v11
	if (ex) { v7 = cvt_u32(F(v11)); }
	// 648: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 649: v_cvt_pk_u8_f32 v8, v12, 1, v8
	if (ex) { v8 = cvt_pk_u8(F(v12), 0x00000001u, v8); }
	// 650: v_mul_f32_e32 v10, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v10 = U(r0); }
	// 651: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 652: v_cvt_pkrtz_f16_f32_e64 v5, v14, 0
	if (ex) { v5 = pkrtz(F(v14), F(0x00000000u)); }
	// 653: v_cvt_pkrtz_f16_f32_e32 v0, v1, v0
	if (ex) { v0 = pkrtz(F(v1), F(v0)); }
	// 654: v_cvt_pk_u8_f32 v1, v3, 3, v2
	if (ex) { v1 = cvt_pk_u8(F(v3), 0x00000003u, v2); }
	// 655: v_lshl_or_b32 v3, v7, 24, v6
	if (ex) { v3 = ((v7 << (0x00000018u & 31u)) | v6); }
	// 656: v_cvt_pk_u8_f32 v2, v9, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v9), 0x00000003u, v2); }
	// 657: v_cvt_pk_u8_f32 v6, v10, 0, v8
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000000u, v8); }
	ex = m66; // 658: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 659: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 660: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 661: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 662: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 663: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 664: exp mrt5 v4, v4, v5, v5 done compr
}
