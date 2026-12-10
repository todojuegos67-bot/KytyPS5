// GENERADO por tools/rn/escena/gen.py desde 0eb99f974a2da25a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx2 vcc, s[36:37], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 11: s_load_dwordx2 s[16:17], s[32:33], 0x20
	s16 = ubo(2);
	s17 = ubo(3);
	m34 = ex; // 13: s_mov_b64 s[34:35], exec
	ex = esc_exec_vivo(); // 14: s_wqm_b64 exec, exec
	if (ex) v6 = imov(1, 1, 2); // 15: v_interp_mov_f32_e32 v6, p0, attr1.y
	if (ex) v7 = imov(1, 1, 0); // 16: v_interp_mov_f32_e32 v7, p10, attr1.y
	if (ex) v8 = imov(1, 1, 1); // 17: v_interp_mov_f32_e32 v8, p20, attr1.y
	if (ex) v4 = imov(1, 2, 2); // 18: v_interp_mov_f32_e32 v4, p0, attr1.z
	if (ex) v9 = imov(1, 2, 0); // 19: v_interp_mov_f32_e32 v9, p10, attr1.z
	if (ex) v15 = imov(3, 1, 1); // 20: v_interp_mov_f32_e32 v15, p20, attr3.y
	// 21: v_fma_mix_f32 v11, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v11 = U(r0); }
	// 22: v_fma_mix_f32 v12, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v12 = U(r0); }
	// 23: v_fma_mix_f32 v7, 1.0, v8, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v6))); v7 = U(r0); }
	// 24: v_fma_mix_f32 v8, 1.0, v8, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v6 >> 16u)))); v8 = U(r0); }
	// 25: v_fma_mix_f32 v10, 1.0, v9, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v4))); v10 = U(r0); }
	// 26: v_fma_mix_f32 v11, v0, v11, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v6)); v11 = U(r0); }
	// 27: v_fma_mix_f32 v13, v0, v12, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v6 >> 16u))); v13 = U(r0); }
	if (ex) v6 = imov(1, 2, 1); // 28: v_interp_mov_f32_e32 v6, p20, attr1.z
	// 29: v_fma_mix_f32 v12, 1.0, v9, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v4 >> 16u)))); v12 = U(r0); }
	// 30: v_fma_mix_f32 v10, v0, v10, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v4)); v10 = U(r0); }
	// 31: v_mac_f32_e32 v11, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 32: v_mac_f32_e32 v13, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 33: v_fma_mix_f32 v14, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v14 = U(r0); }
	if (ex) v7 = imov(3, 1, 2); // 34: v_interp_mov_f32_e32 v7, p0, attr3.y
	if (ex) v9 = imov(3, 2, 2); // 35: v_interp_mov_f32_e32 v9, p0, attr3.z
	if (ex) v5 = imov(3, 0, 0); // 36: v_interp_mov_f32_e32 v5, p10, attr3.x
	// 37: v_add_f32_e32 v13, vcc_hi, v13
	if (ex) { float r0 = esc_fadd(F(s107), F(v13)); v13 = U(r0); }
	// 38: v_mac_f32_e32 v10, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 39: v_add_f32_e32 v14, vcc_lo, v11
	if (ex) { float r0 = esc_fadd(F(s106), F(v11)); v14 = U(r0); }
	if (ex) v11 = imov(3, 1, 0); // 40: v_interp_mov_f32_e32 v11, p10, attr3.y
	if (ex) v8 = imov(3, 0, 1); // 41: v_interp_mov_f32_e32 v8, p20, attr3.x
	if (ex) v23 = imov(1, 3, 0); // 42: v_interp_mov_f32_e32 v23, p10, attr1.w
	// 43: v_fma_mix_f32 v26, v0, v12, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v4 >> 16u))); v26 = U(r0); }
	// 44: v_sub_f32_e32 v17, vcc_lo, v14
	if (ex) { float r0 = esc_fsub(F(s106), F(v14)); v17 = U(r0); }
	// 45: v_fma_mix_f32 v4, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v4 = U(r0); }
	// 46: s_load_dword vcc_lo, s[36:37], 0x2d8
	s106 = ubo(4);
	// 47: v_sub_f32_e32 v6, vcc_hi, v13
	if (ex) { float r0 = esc_fsub(F(s107), F(v13)); v6 = U(r0); }
	// 49: v_add_f32_e32 v10, vcc_lo, v10
	if (ex) { float r0 = esc_fadd(F(s106), F(v10)); v10 = U(r0); }
	if (ex) v12 = imov(3, 0, 2); // 50: v_interp_mov_f32_e32 v12, p0, attr3.x
	// 51: v_fma_mix_f32 v14, 1.0, v15, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v7))); v14 = U(r0); }
	// 52: v_fma_mix_f32 v16, 1.0, v11, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v7))); v16 = U(r0); }
	// 53: v_fma_mix_f32 v20, 1.0, v11, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v7 >> 16u)))); v20 = U(r0); }
	// 54: v_sub_f32_e32 v18, vcc_lo, v10
	if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v18 = U(r0); }
	// 55: v_fma_mix_f32 v11, 1.0, v15, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v7 >> 16u)))); v11 = U(r0); }
	if (ex) v10 = imov(3, 2, 0); // 56: v_interp_mov_f32_e32 v10, p10, attr3.z
	// 57: v_fma_mix_f32 v24, 1.0, v8, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v12))); v24 = U(r0); }
	// 58: v_fma_mix_f32 v13, 1.0, v5, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v12 >> 16u)))); v13 = U(r0); }
	// 59: v_fma_mix_f32 v5, 1.0, v5, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v12))); v5 = U(r0); }
	// 60: v_fma_mix_f32 v15, v0, v16, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v7)); v15 = U(r0); }
	// 61: v_fma_mix_f32 v16, v0, v20, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v7 >> 16u))); v16 = U(r0); }
	// 62: v_fma_mix_f32 v7, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v7 = U(r0); }
	// 63: v_fma_mix_f32 v13, v0, v13, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v12 >> 16u))); v13 = U(r0); }
	// 64: v_fma_mix_f32 v22, v0, v5, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v12)); v22 = U(r0); }
	// 65: v_mac_f32_e32 v15, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v14 = imov(1, 3, 2); // 66: v_interp_mov_f32_e32 v14, p0, attr1.w
	// 67: v_fma_mix_f32 v27, v0, v7, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v9)); v27 = U(r0); }
	// 68: v_mac_f32_e32 v16, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v11 = imov(3, 2, 1); // 69: v_interp_mov_f32_e32 v11, p20, attr3.z
	// 70: v_mac_f32_e32 v26, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 71: v_mul_f32_e32 v4, v17, v17
	if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v4 = U(r0); }
	// 72: v_fma_mix_f32 v5, 1.0, v23, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v14))); v5 = U(r0); }
	// 73: v_fma_mix_f32 v23, 1.0, v23, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v14 >> 16u)))); v23 = U(r0); }
	// 74: s_load_dword vcc_lo, s[32:33], 0x10
	s106 = ubo(5);
	m20 = ex; // 75: s_mov_b64 s[20:21], exec
	// 76: v_mac_f32_e32 v4, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 77: v_fma_mix_f32 v5, v0, v5, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v14)); v5 = U(r0); }
	// 78: v_mac_f32_e32 v4, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 79: v_rsq_f32_e32 v21, v4
	if (ex) { v21 = U(inversesqrt(flush(F(v4)))); }
	// 80: v_mul_f32_e32 v7, v21, v6
	if (ex) { float r0 = esc_fmul(F(v21), F(v6)); v7 = U(r0); }
	// 81: v_mul_f32_e32 v20, v21, v17
	if (ex) { float r0 = esc_fmul(F(v21), F(v17)); v20 = U(r0); }
	// 82: v_fma_mix_f32 v17, 1.0, v11, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v9))); v17 = U(r0); }
	// 83: v_mul_f32_e32 v6, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v6 = U(r0); }
	if (ex) v18 = imov(1, 3, 1); // 84: v_interp_mov_f32_e32 v18, p20, attr1.w
	// 85: v_fma_mix_f32 v21, 1.0, v8, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v12 >> 16u)))); v21 = U(r0); }
	// 86: v_mad_f32 v12, v1, v24, v22
	if (ex) { precise float r0 = F(v1) * F(v24); precise float r1 = r0 + F(v22); v12 = U(r1); }
	// 87: v_mac_f32_e32 v27, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	if (ex) v8 = imov(2, 0, 2); // 88: v_interp_mov_f32_e32 v8, p0, attr2.x
	// 89: v_fma_mix_f32 v19, 1.0, v18, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v14))); v19 = U(r0); }
	// 90: v_fma_mix_f32 v22, 1.0, v18, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v14 >> 16u)))); v22 = U(r0); }
	// 91: v_mac_f32_e32 v13, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 92: v_fma_mix_f32 v21, v0, v23, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v14 >> 16u))); v21 = U(r0); }
	// 93: v_mul_f32_e32 v23, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v23 = U(r0); }
	// 94: v_mac_f32_e32 v5, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 95: v_cvt_f32_i32_e32 v8, v8
	if (ex) { v8 = U(float(int(v8))); }
	// 96: v_mul_f32_e32 v4, v13, v15
	if (ex) { float r0 = esc_fmul(F(v13), F(v15)); v4 = U(r0); }
	// 97: v_mad_f32 v14, v1, v22, v21
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v21); v14 = U(r1); }
	// 98: v_mac_f32_e64 v23, -v13, v16
	if (ex) { precise float r0 = (-F(v13)) * F(v16); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 99: v_mul_f32_e32 v17, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v17 = U(r0); }
	// 100: v_mul_f32_e32 v24, v14, v16
	if (ex) { float r0 = esc_fmul(F(v14), F(v16)); v24 = U(r0); }
	// 101: v_mul_f32_e32 v18, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v18 = U(r0); }
	// 102: v_mac_f32_e64 v4, -v14, v27
	if (ex) { precise float r0 = (-F(v14)) * F(v27); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 103: v_mac_f32_e32 v17, v7, v16
	if (ex) { precise float r0 = F(v7) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 104: v_mul_f32_e32 v22, v14, v20
	if (ex) { float r0 = esc_fmul(F(v14), F(v20)); v22 = U(r0); }
	// 105: v_mac_f32_e64 v24, -v12, v15
	if (ex) { precise float r0 = (-F(v12)) * F(v15); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 106: v_mul_f32_e32 v19, v8, v4
	if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v19 = U(r0); }
	// 107: v_mul_f32_e32 v4, v18, v20
	if (ex) { float r0 = esc_fmul(F(v18), F(v20)); v4 = U(r0); }
	// 108: v_mac_f32_e32 v17, v6, v27
	if (ex) { precise float r0 = F(v6) * F(v27); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 109: v_mul_f32_e32 v20, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v20 = U(r0); }
	// 110: v_mac_f32_e32 v22, v7, v12
	if (ex) { precise float r0 = F(v7) * F(v12); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 112: v_mul_f32_sdwa v8, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s17)); v8 = U(r0); }
	// 113: v_mac_f32_e32 v4, v7, v19
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 114: image_sample v7, [v26, v5], s[8:15], s[24:27] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v26), F(v5))); if (ex) { v7 = U(r[2]); } }
	// 115: v_mul_f32_e32 v23, v17, v17
	if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v23 = U(r0); }
	// 116: v_mac_f32_e32 v22, v6, v13
	if (ex) { precise float r0 = F(v6) * F(v13); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 117: v_mac_f32_e32 v4, v6, v20
	if (ex) { precise float r0 = F(v6) * F(v20); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 118: v_mad_f32 v6, v4, v4, v23
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v23); v6 = U(r1); }
	// 119: v_mac_f32_e32 v6, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 120: v_rsq_f32_e32 v22, v6
	if (ex) { v22 = U(inversesqrt(flush(F(v6)))); }
	// 121: v_mul_f32_e32 v21, v22, v17
	if (ex) { float r0 = esc_fmul(F(v22), F(v17)); v21 = U(r0); }
	// 123: v_subrev_f32_e32 v7, s16, v7
	if (ex) { float r0 = esc_fsub(F(v7), F(s16)); v7 = U(r0); }
	// 124: v_mul_f32_e32 v7, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
	// 125: v_mul_f32_sdwa v8, v22, -v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v22), (-F(v7))); v8 = U(r0); }
	// 126: v_mad_f32 v7, v21, v7, v26
	if (ex) { precise float r0 = F(v21) * F(v7); precise float r1 = r0 + F(v26); v7 = U(r1); }
	// 127: v_mad_f32 v8, v8, v4, v5
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v5); v8 = U(r1); }
	// 128: image_sample v[4:6], v[7:8], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 130: v_mad_f32 v21, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 131: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 132: v_mul_f32_e32 v22, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v22 = U(r0); }
	// 133: v_mul_f32_e32 v5, v15, v21
	if (ex) { float r0 = esc_fmul(F(v15), F(v21)); v5 = U(r0); }
	// 134: v_mul_f32_e32 v15, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v15 = U(r0); }
	// 135: v_mul_f32_e32 v17, v27, v21
	if (ex) { float r0 = esc_fmul(F(v27), F(v21)); v17 = U(r0); }
	// 136: v_mac_f32_e32 v22, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 137: v_mad_f32 v16, v18, v4, v5
	if (ex) { precise float r0 = F(v18) * F(v4); precise float r1 = r0 + F(v5); v16 = U(r1); }
	// 138: v_mac_f32_e32 v15, v4, v19
	if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 139: v_mad_f32 v5, v20, v4, v17
	if (ex) { precise float r0 = F(v20) * F(v4); precise float r1 = r0 + F(v17); v5 = U(r1); }
	// 140: v_sub_f32_e32 v4, 1.0, v22
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v22)); v4 = U(r0); }
	// 141: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 142: v_sqrt_f32_e32 v18, v4
	if (ex) { v18 = U(sqrt(flush(F(v4)))); }
	// 143: v_mac_f32_e32 v16, v14, v18
	if (ex) { precise float r0 = F(v14) * F(v18); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 144: v_mad_f32 v4, v18, v12, v15
	if (ex) { precise float r0 = F(v18) * F(v12); precise float r1 = r0 + F(v15); v4 = U(r1); }
	// 145: v_mac_f32_e32 v5, v13, v18
	if (ex) { precise float r0 = F(v13) * F(v18); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 146: v_mul_f32_e32 v15, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v15 = U(r0); }
	// 147: v_mac_f32_e32 v15, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 148: v_mac_f32_e32 v15, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 149: v_rsq_f32_e32 v18, v15
	if (ex) { v18 = U(inversesqrt(flush(F(v15)))); }
	// 150: v_mul_f32_e32 v16, v18, v16
	if (ex) { float r0 = esc_fmul(F(v18), F(v16)); v16 = U(r0); }
	// 151: v_mul_f32_e32 v17, v18, v5
	if (ex) { float r0 = esc_fmul(F(v18), F(v5)); v17 = U(r0); }
	// 152: v_mul_f32_e32 v15, v18, v4
	if (ex) { float r0 = esc_fmul(F(v18), F(v4)); v15 = U(r0); }
	// 153: v_mad_f32 v4, |v18|, |v4|, |v16|
	if (ex) { precise float r0 = abs(F(v18)) * abs(F(v4)); precise float r1 = r0 + abs(F(v16)); v4 = U(r1); }
	// 154: v_mac_f32_e64 v4, |v5|, |v18|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v18)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 155: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 156: v_mul_f32_e32 v17, v4, v17
	if (ex) { float r0 = esc_fmul(F(v4), F(v17)); v17 = U(r0); }
	// 157: v_mul_f32_e32 v16, v4, v16
	if (ex) { float r0 = esc_fmul(F(v4), F(v16)); v16 = U(r0); }
	// 158: v_mul_f32_e32 v4, v4, v15
	if (ex) { float r0 = esc_fmul(F(v4), F(v15)); v4 = U(r0); }
	// 159: v_mov_b32_e32 v5, v16
	if (ex) { v5 = v16; }
	ex = ex && !(F(v17) >= F(0x00000000u)); // 160: v_cmpx_nge_f32_sdwa v17, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v16)); // 162: v_cmp_le_f32_e32 vcc, 0, v16
	// 163: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 164: v_add_f32_sdwa v15, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v15 = U(r0); }
	// 165: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 166: v_cmp_le_f32_e32 vcc, 0, v4
	// 167: v_cndmask_b32_sdwa v4, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v15))) : v15); }
	ex = m20; // 168: s_mov_b64 exec, s[20:21]
	// 169: v_add_f32_sdwa v15, |v14|, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v14)), abs(F(v12))); v15 = U(r0); }
	// 170: v_add_f32_sdwa v15, v15, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v15), abs(F(v13))); v15 = U(r0); }
	// 171: v_rcp_f32_e32 v15, v15
	if (ex) { v15 = U((1.0 / flush(F(v15)))); }
	// 172: v_mul_f32_e32 v13, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v13 = U(r0); }
	// 173: v_mul_f32_e32 v14, v15, v14
	if (ex) { float r0 = esc_fmul(F(v15), F(v14)); v14 = U(r0); }
	// 174: v_mul_f32_e32 v15, v15, v12
	if (ex) { float r0 = esc_fmul(F(v15), F(v12)); v15 = U(r0); }
	// 175: v_mov_b32_e32 v12, v14
	if (ex) { v12 = v14; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 176: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 178: v_cmp_le_f32_e32 vcc, 0, v14
	// 179: v_add_f32_sdwa v12, -1.0, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v15))); v12 = U(r0); }
	// 180: v_add_f32_sdwa v13, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v13 = U(r0); }
	// 181: v_cndmask_b32_sdwa v12, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v12))) : v12); }
	m106 = ex && (F(0x00000000u) <= F(v15)); // 182: v_cmp_le_f32_e32 vcc, 0, v15
	// 183: v_cndmask_b32_sdwa v15, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v13))) : v13); }
	ex = m20; // 184: s_mov_b64 exec, s[20:21]
	// 185: s_load_dwordx8 s[16:23], s[32:33], 0x30
	s16 = ubo(6);
	s17 = ubo(7);
	s18 = ubo(8);
	s19 = ubo(9);
	// 186: v_fma_f32 v12, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 187: v_fma_f32 v13, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 188: v_fma_f32 v15, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 189: v_fma_mix_f32 v4, 1.0, v11, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v9 >> 16u)))); v4 = U(r0); }
	// 190: v_fma_f32 v14, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 191: v_fma_mix_f32 v5, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v5 = U(r0); }
	// 192: v_mad_f32 v11, 0x437f0000, v12, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 193: v_mad_f32 v12, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 194: v_mad_f32 v10, 0x437f0000, v15, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 195: v_mad_f32 v14, 0x457ff000, v14, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 196: v_fma_mix_f32 v15, v0, v5, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v9 >> 16u))); v15 = U(r0); }
	// 197: v_interp_p1_f32_e32 v9, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 198: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 199: v_interp_p1_f32_e32 v5, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 200: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 201: v_mac_f32_e64 v15, v4, v1 clamp
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
	if (ex) v9 = iattr(0, 2); // 202: v_interp_p2_f32_e32 v9, v1, attr0.z
	// 203: v_and_b32_e32 v12, 0xfff, v12
	if (ex) { v12 = (0x00000fffu & v12); }
	if (ex) v5 = iattr(0, 0); // 204: v_interp_p2_f32_e32 v5, v1, attr0.x
	s4 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 205: s_bfm_b32 s4, 4, 20
	// 207: s_mov_b32 s0, s20 (copia de un dword cargado: se resuelve por direccion)
	// 208: v_rcp_f32_e32 v9, v9
	if (ex) { v9 = U((1.0 / flush(F(v9)))); }
	// 209: v_lshlrev_b32_e32 v4, 12, v12
	if (ex) { v4 = (v12 << (0x0000000cu & 31u)); }
	// 210: s_mov_b32 s1, s21 (copia de un dword cargado: se resuelve por direccion)
	// 211: s_mov_b32 s2, s22 (copia de un dword cargado: se resuelve por direccion)
	// 212: s_mov_b32 s3, s23 (copia de un dword cargado: se resuelve por direccion)
	// 213: v_mul_f32_e32 v5, v9, v5
	if (ex) { float r0 = esc_fmul(F(v9), F(v5)); v5 = U(r0); }
	// 214: s_load_dwordx2 vcc, s[36:37], 0x2a8
	s106 = ubo(10);
	s107 = ubo(11);
	// 215: v_cvt_u32_f32_sdwa v13, v10 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v13 = (v13 & 0xff00ffffu) | ((cvt_u32(F(v10)) & 0xffu) << 16u); }
	// 216: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 217: v_max_f32_sdwa v14, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v14 = U(cl); }
	// 218: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 219: v_lshlrev_b32_sdwa v13, 8, v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v13 = (((v13 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 220: v_and_or_b32 v16, 0xfff, v10, v4
	if (ex) { v16 = ((0x00000fffu & v10) | v4); }
	// 221: v_mul_f32_e32 v0, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v0 = U(r0); }
	if (ex) v6 = iattr(0, 1); // 222: v_interp_p2_f32_e32 v6, v1, attr0.y
	// 223: v_mad_f32 v1, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 224: v_and_or_b32 v13, 0xff, v11, v13
	if (ex) { v13 = ((0x000000ffu & v11) | v13); }
	// 225: v_mad_f32 v11, 0.5, v5, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 226: v_cvt_u32_f32_e32 v4, v1
	if (ex) { v4 = cvt_u32(F(v1)); }
	// 227: v_mul_f32_e32 v1, v9, v6
	if (ex) { float r0 = esc_fmul(F(v9), F(v6)); v1 = U(r0); }
	// 228: image_sample v[9:10], v[7:8], s[8:15], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); } }
	// 230: v_mad_f32 v11, vcc_lo, v2, -v11
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v11)); v11 = U(r1); }
	// 231: s_load_dword vcc_lo, s[36:37], 0x300
	s106 = ubo(12);
	// 232: v_lshl_or_b32 v4, v4, 4, 0x8001
	if (ex) { v4 = ((v4 << (0x00000004u & 31u)) | 0x00008001u); }
	// 233: v_mad_f32 v1, -0.5, v1, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 236: v_mad_f32 v12, vcc_lo, s19, v8
	if (ex) { precise float r0 = F(s106) * F(s19); precise float r1 = r0 + F(v8); v12 = U(r1); }
	// 238: v_and_or_b32 v6, 0xff0080f1, v4, s4
	if (ex) { v6 = ((0xff0080f1u & v4) | s4); }
	// 240: v_mad_f32 v1, v3, vcc_hi, -v1
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 242: image_sample v[3:5], v[7:8], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 243: v_cvt_pk_u8_f32 v14, v0, 3, v6
	if (ex) { v14 = cvt_pk_u8(F(v0), 0x00000003u, v6); }
	// 244: v_mad_f32 v6, vcc_lo, s16, v7
	if (ex) { precise float r0 = F(s106) * F(s16); precise float r1 = r0 + F(v7); v6 = U(r1); }
	// 245: v_cvt_pkrtz_f16_f32_e32 v15, v11, v1
	if (ex) { v15 = pkrtz(F(v11), F(v1)); }
	// 246: v_mad_f32 v11, vcc_lo, s17, v7
	if (ex) { precise float r0 = F(s106) * F(s17); precise float r1 = r0 + F(v7); v11 = U(r1); }
	// 247: image_sample v[0:2], v[7:8], s[36:43], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 248: v_mad_f32 v7, vcc_lo, s18, v8
	if (ex) { precise float r0 = F(s106) * F(s18); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 249: s_load_dword vcc_lo, s[32:33], 0x28
	s106 = ubo(13);
	// 250: image_sample v7, v[6:7], s[44:51], s[28:31] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v6), F(v7))); if (ex) { v7 = U(r[0]); } }
	// 251: image_sample v6, v[11:12], s[8:15], s[28:31] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v11), F(v12))); if (ex) { v6 = U(r[0]); } }
	// 253: v_max_f32_sdwa v8, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v8 = U(cl); }
	// 254: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 255: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 257: v_log_f32_sdwa v5, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v5))))); }
	// 258: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 259: v_log_f32_sdwa v3, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v3))))); }
	// 260: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 261: v_mul_f32_e32 v10, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v10 = U(r0); }
	// 263: v_mul_f32_e32 v4, vcc_lo, v0
	if (ex) { float r0 = esc_fmul(F(s106), F(v0)); v4 = U(r0); }
	// 264: v_mul_f32_e32 v11, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v11 = U(r0); }
	// 265: v_cvt_pk_u8_f32 v3, v9, 3, 0
	if (ex) { v3 = cvt_pk_u8(F(v9), 0x00000003u, 0x00000000u); }
	// 266: v_exp_f32_e32 v12, v5
	if (ex) { v12 = U(exp2(flush(F(v5)))); }
	// 267: v_exp_f32_e32 v5, v10
	if (ex) { v5 = U(exp2(flush(F(v10)))); }
	// 268: v_cvt_pk_u8_f32 v0, v8, 3, v16
	if (ex) { v0 = cvt_pk_u8(F(v8), 0x00000003u, v16); }
	// 270: v_mul_f32_e32 v8, vcc_lo, v7
	if (ex) { float r0 = esc_fmul(F(s106), F(v7)); v8 = U(r0); }
	// 271: v_mul_f32_e32 v7, v4, v7
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v7 = U(r0); }
	// 272: v_mul_f32_e32 v10, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v10 = U(r0); }
	// 273: v_exp_f32_e32 v9, v11
	if (ex) { v9 = U(exp2(flush(F(v11)))); }
	// 274: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 275: v_mul_f32_e32 v4, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v4 = U(r0); }
	// 276: v_cvt_pk_u8_f32 v9, v10, 2, v3
	if (ex) { v9 = cvt_pk_u8(F(v10), 0x00000002u, v3); }
	// 278: v_mul_f32_e32 v3, v8, v6
	if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v3 = U(r0); }
	// 279: v_mul_f32_e32 v6, v7, v6
	if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
	// 280: v_cvt_pk_u8_f32 v5, v5, 1, v9
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000001u, v9); }
	// 281: v_mul_f32_e32 v2, v3, v2
	if (ex) { float r0 = esc_fmul(F(v3), F(v2)); v2 = U(r0); }
	// 282: v_mul_f32_e32 v3, v3, v1
	if (ex) { float r0 = esc_fmul(F(v3), F(v1)); v3 = U(r0); }
	// 283: v_mul_f32_e32 v1, 0x3a83126f, v6
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v6)); v1 = U(r0); }
	// 284: v_cvt_pk_u8_f32 v4, v4, 0, v5
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000000u, v5); }
	// 285: v_mul_f32_e32 v2, 0x3a83126f, v2
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v2)); v2 = U(r0); }
	// 286: v_mul_f32_e32 v3, 0x3a83126f, v3
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v3)); v3 = U(r0); }
	// 287: v_cvt_pkrtz_f16_f32_e64 v2, v2, 0
	if (ex) { v2 = pkrtz(F(v2), F(0x00000000u)); }
	// 288: v_cvt_pkrtz_f16_f32_e32 v1, v1, v3
	if (ex) { v1 = pkrtz(F(v1), F(v3)); }
	ex = m34; // 289: s_mov_b64 exec, s[34:35]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 290: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 291: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v14, 0u, 0u, 0u); // 292: exp mrt2 v14, off, off, off
	if (ex) mrt3 = uvec4(v13, 0u, 0u, 0u); // 293: exp mrt3 v13, off, off, off
	if (ex) mrt4 = uvec4(v15, 0u, 0u, 0u); // 294: exp mrt4 v15, v15, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 295: exp mrt5 v1, v1, v2, v2 done compr
}
