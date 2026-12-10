// GENERADO por tools/rn/escena/gen.py desde 5d8eb752206f6fbd (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s57 = 0x3d4ccccdu; // 6: s_mov_b32 s57, 0x3d4ccccd
	// 8: s_load_dwordx2 vcc, s[32:33], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 14: s_load_dwordx2 s[54:55], s[50:51], 0x40
	s54 = ubo(2);
	s55 = ubo(3);
	m58 = ex; // 15: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 16: s_wqm_b64 exec, exec
	// 17: s_load_dword s56, s[32:33], 0x300
	s56 = ubo(4);
	if (ex) v9 = imov(1, 2, 2); // 18: v_interp_mov_f32_e32 v9, p0, attr1.z
	if (ex) v7 = imov(1, 2, 0); // 19: v_interp_mov_f32_e32 v7, p10, attr1.z
	if (ex) v4 = imov(1, 2, 1); // 20: v_interp_mov_f32_e32 v4, p20, attr1.z
	if (ex) v10 = imov(1, 3, 0); // 21: v_interp_mov_f32_e32 v10, p10, attr1.w
	if (ex) v6 = imov(1, 3, 2); // 22: v_interp_mov_f32_e32 v6, p0, attr1.w
	if (ex) v15 = imov(3, 1, 0); // 23: v_interp_mov_f32_e32 v15, p10, attr3.y
	// 24: v_fma_mix_f32 v11, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v11 = U(r0); }
	// 25: v_fma_mix_f32 v12, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v12 = U(r0); }
	// 26: v_fma_mix_f32 v7, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v7 = U(r0); }
	// 27: v_fma_mix_f32 v8, 1.0, v10, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v6 >> 16u)))); v8 = U(r0); }
	// 28: v_fma_mix_f32 v14, 1.0, v10, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v6))); v14 = U(r0); }
	// 29: v_fma_mix_f32 v16, v0, v11, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v9)); v16 = U(r0); }
	if (ex) v10 = imov(1, 3, 1); // 30: v_interp_mov_f32_e32 v10, p20, attr1.w
	if (ex) v5 = imov(3, 0, 2); // 31: v_interp_mov_f32_e32 v5, p0, attr3.x
	// 32: v_fma_mix_f32 v18, v0, v12, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v9 >> 16u))); v18 = U(r0); }
	if (ex) v12 = imov(3, 2, 0); // 33: v_interp_mov_f32_e32 v12, p10, attr3.z
	// 34: v_mac_f32_e32 v16, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 35: v_fma_mix_f32 v11, 1.0, v10, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v6 >> 16u)))); v11 = U(r0); }
	// 36: v_fma_mix_f32 v13, 1.0, v10, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v6))); v13 = U(r0); }
	if (ex) v10 = imov(3, 2, 2); // 37: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 38: v_fma_mix_f32 v4, 1.0, v4, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v9 >> 16u)))); v4 = U(r0); }
	if (ex) v9 = imov(3, 2, 1); // 39: v_interp_mov_f32_e32 v9, p20, attr3.z
	// 41: v_add_f32_e32 v7, vcc_lo, v16
	if (ex) { float r0 = esc_fadd(F(s106), F(v16)); v7 = U(r0); }
	// 42: v_fma_mix_f32 v19, v0, v14, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v6)); v19 = U(r0); }
	// 43: v_fma_mix_f32 v16, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v16 = U(r0); }
	// 44: v_fma_mix_f32 v14, 1.0, v12, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v10 >> 16u)))); v14 = U(r0); }
	if (ex) v12 = imov(3, 3, 1); // 45: v_interp_mov_f32_e32 v12, p20, attr3.w
	// 46: v_fma_mix_f32 v29, v0, v8, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v6 >> 16u))); v29 = U(r0); }
	if (ex) v8 = imov(3, 3, 2); // 47: v_interp_mov_f32_e32 v8, p0, attr3.w
	// 48: v_fma_mix_f32 v26, v0, v16, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v10)); v26 = U(r0); }
	// 49: v_mac_f32_e32 v18, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 50: v_mac_f32_e32 v19, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 51: v_fma_mix_f32 v13, 1.0, v9, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v10))); v13 = U(r0); }
	// 52: v_fma_mix_f32 v9, 1.0, v9, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 53: v_mac_f32_e32 v29, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	if (ex) v11 = imov(3, 1, 2); // 54: v_interp_mov_f32_e32 v11, p0, attr3.y
	// 55: v_add_f32_e32 v4, vcc_hi, v18
	if (ex) { float r0 = esc_fadd(F(s107), F(v18)); v4 = U(r0); }
	// 56: v_mac_f32_e32 v26, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 57: v_fma_mix_f32 v13, 1.0, v12, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v8))); v13 = U(r0); }
	// 58: v_fma_mix_f32 v27, v0, v14, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v10 >> 16u))); v27 = U(r0); }
	if (ex) v10 = imov(3, 3, 0); // 59: v_interp_mov_f32_e32 v10, p10, attr3.w
	if (ex) v14 = imov(3, 0, 0); // 60: v_interp_mov_f32_e32 v14, p10, attr3.x
	// 61: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 62: v_mov_b32_e32 v33, 0x3f4ccccd
	if (ex) { v33 = 0x3f4ccccdu; }
	// 63: v_mac_f32_e32 v27, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 64: v_fma_mix_f32 v16, 1.0, v10, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v8))); v16 = U(r0); }
	// 65: v_fma_mix_f32 v9, 1.0, v12, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v8 >> 16u)))); v9 = U(r0); }
	if (ex) v12 = imov(3, 1, 1); // 66: v_interp_mov_f32_e32 v12, p20, attr3.y
	// 67: v_fma_mix_f32 v10, 1.0, v10, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 68: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 69: v_fma_mix_f32 v28, v0, v16, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v8)); v28 = U(r0); }
	// 70: v_fma_mix_f32 v16, 1.0, v15, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v11))); v16 = U(r0); }
	// 71: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 72: v_fma_mix_f32 v25, v0, v10, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v8 >> 16u))); v25 = U(r0); }
	// 73: v_fma_mix_f32 v8, 1.0, v15, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v11 >> 16u)))); v8 = U(r0); }
	// 74: v_mac_f32_e32 v28, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 75: v_fma_mix_f32 v22, v0, v16, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v11)); v22 = U(r0); }
	// 76: v_fma_mix_f32 v16, 1.0, v12, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v11))); v16 = U(r0); }
	// 77: v_fma_mix_f32 v12, 1.0, v12, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v11 >> 16u)))); v12 = U(r0); }
	// 78: v_fma_mix_f32 v24, v0, v8, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v11 >> 16u))); v24 = U(r0); }
	// 79: v_fma_mix_f32 v11, 1.0, v14, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v5 >> 16u)))); v11 = U(r0); }
	if (ex) v8 = imov(3, 0, 1); // 80: v_interp_mov_f32_e32 v8, p20, attr3.x
	// 81: v_fma_mix_f32 v14, 1.0, v14, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v5))); v14 = U(r0); }
	// 82: v_mac_f32_e32 v22, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 83: v_mac_f32_e32 v24, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 84: v_fma_mix_f32 v23, v0, v11, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v5 >> 16u))); v23 = U(r0); }
	// 85: v_fma_mix_f32 v16, 1.0, v8, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v5 >> 16u)))); v16 = U(r0); }
	// 86: v_fma_mix_f32 v35, v0, v14, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v5)); v35 = U(r0); }
	// 87: v_fma_mix_f32 v5, 1.0, v8, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v5))); v5 = U(r0); }
	// 88: v_mul_f32_e32 v6, v24, v26
	if (ex) { float r0 = esc_fmul(F(v24), F(v26)); v6 = U(r0); }
	// 89: v_sub_f32_e32 v8, vcc_lo, v7
	if (ex) { float r0 = esc_fsub(F(s106), F(v7)); v8 = U(r0); }
	// 90: v_mac_f32_e32 v23, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v7 = imov(2, 1, 2); // 91: v_interp_mov_f32_e32 v7, p0, attr2.y
	// 92: v_mac_f32_e32 v35, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 93: s_load_dword vcc_lo, s[32:33], 0x2d8
	s106 = ubo(5);
	// 94: v_mul_f32_e32 v16, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v16 = U(r0); }
	// 95: v_mac_f32_e64 v6, -v23, v28
	if (ex) { precise float r0 = (-F(v23)) * F(v28); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 96: v_cvt_f32_i32_e32 v7, v7
	if (ex) { v7 = U(float(int(v7))); }
	// 97: image_sample v13, [v29, v35], s[8:15], s[36:39] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v29), F(v35))); if (ex) { v13 = U(r[2]); } }
	// 98: v_mul_f32_e32 v12, v22, v28
	if (ex) { float r0 = esc_fmul(F(v22), F(v28)); v12 = U(r0); }
	// 99: v_mul_f32_e32 v14, v23, v27
	if (ex) { float r0 = esc_fmul(F(v23), F(v27)); v14 = U(r0); }
	// 100: image_sample v11, [v29, v35], s[16:23], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v29), F(v35))); if (ex) { v11 = U(r[0]); } }
	// 101: v_mul_f32_e32 v31, v7, v6
	if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v31 = U(r0); }
	// 103: v_add_f32_e32 v6, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v6 = U(r0); }
	// 104: v_mac_f32_e64 v12, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 105: v_mac_f32_e64 v14, -v22, v26
	if (ex) { precise float r0 = (-F(v22)) * F(v26); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 106: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 107: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 108: v_sub_f32_e32 v10, vcc_lo, v6
	if (ex) { float r0 = esc_fsub(F(s106), F(v6)); v10 = U(r0); }
	// 109: v_mul_f32_e32 v30, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v30 = U(r0); }
	// 110: v_mul_f32_e32 v32, v7, v14
	if (ex) { float r0 = esc_fmul(F(v7), F(v14)); v32 = U(r0); }
	// 111: s_load_dword vcc_lo, s[50:51], 0x60
	s106 = ubo(6);
	// 112: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 114: v_rcp_f32_e32 v14, vcc_lo
	if (ex) { v14 = U((1.0 / flush(F(s106)))); }
	// 115: s_load_dword vcc_lo, s[50:51], 0xc8
	s106 = ubo(7);
	// 116: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 118: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 119: v_mac_f32_e32 v25, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 120: v_sub_f32_e32 v9, vcc_hi, v4
	if (ex) { float r0 = esc_fsub(F(s107), F(v4)); v9 = U(r0); }
	if (ex) v4 = imov(2, 0, 2); // 121: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 122: s_load_dword vcc_hi, s[50:51], 0x20
	s107 = ubo(8);
	m52 = ex; // 123: s_mov_b64 s[52:53], exec
	// 125: v_mul_f32_sdwa v15, vcc_hi, s55 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(s55)); v15 = U(r0); }
	// 126: v_mac_f32_e32 v16, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 127: buffer_load_dwordx4 v[4:7], v4, s[44:47], 0 idxen offset:112
	if (ex) v4 = ubo(61);
	if (ex) v5 = ubo(62);
	if (ex) v6 = ubo(63);
	if (ex) v7 = ubo(64);
	// 128: s_load_dword vcc_hi, s[50:51], 0xf8
	s107 = ubo(9);
	// 130: v_rcp_f32_e32 v40, vcc_hi
	if (ex) { v40 = U((1.0 / flush(F(s107)))); }
	// 131: v_mac_f32_e32 v16, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 132: v_rsq_f32_e32 v20, v16
	if (ex) { v20 = U(inversesqrt(flush(F(v16)))); }
	// 133: v_mul_f32_e32 v16, v20, v8
	if (ex) { float r0 = esc_fmul(F(v20), F(v8)); v16 = U(r0); }
	// 134: v_mul_f32_e32 v9, v20, v9
	if (ex) { float r0 = esc_fmul(F(v20), F(v9)); v9 = U(r0); }
	// 135: v_mul_f32_e32 v8, v20, v10
	if (ex) { float r0 = esc_fmul(F(v20), F(v10)); v8 = U(r0); }
	// 136: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 137: v_mul_f32_e32 v36, v26, v16
	if (ex) { float r0 = esc_fmul(F(v26), F(v16)); v36 = U(r0); }
	// 138: v_mul_f32_e32 v21, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v21 = U(r0); }
	// 139: v_mul_f32_e32 v16, v30, v16
	if (ex) { float r0 = esc_fmul(F(v30), F(v16)); v16 = U(r0); }
	// 140: v_mac_f32_e32 v36, v9, v27
	if (ex) { precise float r0 = F(v9) * F(v27); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 141: v_mac_f32_e32 v21, v9, v22
	if (ex) { precise float r0 = F(v9) * F(v22); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 142: v_mac_f32_e32 v16, v9, v31
	if (ex) { precise float r0 = F(v9) * F(v31); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 144: v_subrev_f32_e32 v13, s54, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s54)); v13 = U(r0); }
	// 145: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 146: v_mac_f32_e32 v36, v8, v28
	if (ex) { precise float r0 = F(v8) * F(v28); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 147: v_mac_f32_e32 v21, v8, v24
	if (ex) { precise float r0 = F(v8) * F(v24); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 148: v_mac_f32_e32 v16, v8, v32
	if (ex) { precise float r0 = F(v8) * F(v32); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 149: v_mul_f32_e32 v13, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v13 = U(r0); }
	// 150: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 151: v_mul_f32_e32 v34, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v34 = U(r0); }
	// 152: v_mad_f32 v20, v16, v16, v34
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v34); v20 = U(r1); }
	// 153: v_mac_f32_e32 v20, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 154: v_rsq_f32_e32 v21, v20
	if (ex) { v21 = U(inversesqrt(flush(F(v20)))); }
	// 156: v_mac_f32_e64 v40, v40, -v7
	if (ex) { precise float r0 = F(v40) * (-F(v7)); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 157: v_mad_f32 v4, 2.0, v4, v11
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(v11); v4 = U(r1); }
	// 158: v_mac_f32_e32 v11, 2.0, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 159: v_mul_f32_e32 v20, v21, v36
	if (ex) { float r0 = esc_fmul(F(v21), F(v36)); v20 = U(r0); }
	// 160: v_mul_f32_sdwa v15, v21, -v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v21), (-F(v13))); v15 = U(r0); }
	// 161: v_max_f32_sdwa v21, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v21 = U(cl); }
	// 162: v_add_f32_e32 v5, -1.0, v11
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); v5 = U(r0); }
	// 163: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 164: v_mad_f32 v20, v20, v13, v29
	if (ex) { precise float r0 = F(v20) * F(v13); precise float r1 = r0 + F(v29); v20 = U(r1); }
	m106 = ex && !(F(v40) <= F(s57)); // 165: v_cmp_nle_f32_sdwa vcc, v40, s57 src0_sel:DWORD src1_sel:DWORD
	// 166: v_mul_f32_e32 v40, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v40 = U(r0); }
	// 167: v_mul_f32_e32 v4, v14, v4
	if (ex) { float r0 = esc_fmul(F(v14), F(v4)); v4 = U(r0); }
	// 168: v_cndmask_b32_e32 v34, 0, v21, vcc
	if (ex) { v34 = (m106 ? v21 : 0x00000000u); }
	// 169: v_mad_f32 v21, v15, v16, v35
	if (ex) { precise float r0 = F(v15) * F(v16); precise float r1 = r0 + F(v35); v21 = U(r1); }
	// 170: v_max_f32_sdwa v5, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v5 = U(cl); }
	m106 = ex && !(F(v4) <= F(s57)); // 171: v_cmp_nle_f32_sdwa vcc, v4, s57 src0_sel:DWORD src1_sel:DWORD
	// 172: v_max_f32_sdwa v36, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v36 = U(cl); }
	// 173: image_sample v[14:16], v[20:21], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v20), F(v21))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 174: image_sample v[11:13], v[20:21], s[24:31], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v20), F(v21))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 175: image_sample v7, v[20:21], s[8:15], s[36:39] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v20), F(v21))); if (ex) { v7 = U(r[1]); } }
	// 176: v_cndmask_b32_e32 v41, 0, v36, vcc
	if (ex) { v41 = (m106 ? v36 : 0x00000000u); }
	m106 = ex && !(F(v40) <= F(s57)); // 177: v_cmp_nle_f32_sdwa vcc, v40, s57 src0_sel:DWORD src1_sel:DWORD
	// 178: v_cndmask_b32_e32 v36, 0, v5, vcc
	if (ex) { v36 = (m106 ? v5 : 0x00000000u); }
	// 180: v_mad_f32 v46, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 181: v_mad_f32 v47, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 182: v_mul_f32_e32 v5, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v5 = U(r0); }
	// 183: v_mac_f32_e32 v5, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 184: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 185: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 186: v_sqrt_f32_e32 v42, v5
	if (ex) { v42 = U(sqrt(flush(F(v5)))); }
	ex = ex && (F(0x3d4ccccdu) < F(v4)); // 187: v_cmpx_lt_f32_e32 0x3d4ccccd, v4
	// 189: s_load_dword vcc_lo, s[50:51], 0x58
	s106 = ubo(10);
	// 190: s_load_dwordx4 s[24:27], s[50:51], 0x64
	s24 = ubo(11);
	s25 = ubo(12);
	s26 = ubo(13);
	s27 = ubo(14);
	// 191: s_load_dword vcc_hi, s[50:51], 0x74
	s107 = ubo(15);
	// 195: image_sample v[8:10], v[20:21], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 198: image_sample v[43:45], v[20:21], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v43 = U(r[0]); v44 = U(r[1]); v45 = U(r[2]); } }
	// 200: v_mad_f32 v37, 2.0, v43, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v43); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 201: v_mad_f32 v38, 2.0, v44, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v44); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 202: v_mul_f32_e32 v4, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
	// 203: v_mac_f32_e32 v4, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 204: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 205: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 206: v_sqrt_f32_e32 v39, v4
	if (ex) { v39 = U(sqrt(flush(F(v4)))); }
	// 208: v_mad_f32 v14, s56, s25, v20
	if (ex) { precise float r0 = F(s56) * F(s25); precise float r1 = r0 + F(v20); v14 = U(r1); }
	// 209: v_mad_f32 v15, s56, s27, v21
	if (ex) { precise float r0 = F(s56) * F(s27); precise float r1 = r0 + F(v21); v15 = U(r1); }
	// 210: v_mad_f32 v4, s56, s26, v20
	if (ex) { precise float r0 = F(s56) * F(s26); precise float r1 = r0 + F(v20); v4 = U(r1); }
	// 211: v_mad_f32 v5, s56, vcc_hi, v21
	if (ex) { precise float r0 = F(s56) * F(s107); precise float r1 = r0 + F(v21); v5 = U(r1); }
	// 213: image_sample v[17:19], v[20:21], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v20), F(v21))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); v19 = U(r[2]); } }
	// 214: v_mov_b32_e32 v33, s24
	if (ex) { v33 = s24; }
	// 215: image_sample v14, v[14:15], s[0:7], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v14), F(v15))); if (ex) { v14 = U(r[0]); } }
	// 216: image_sample v4, v[4:5], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
	// 218: v_mul_f32_e32 v15, vcc_lo, v17
	if (ex) { float r0 = esc_fmul(F(s106), F(v17)); v15 = U(r0); }
	// 220: v_mul_f32_e32 v5, vcc_lo, v14
	if (ex) { float r0 = esc_fmul(F(s106), F(v14)); v5 = U(r0); }
	// 221: v_mul_f32_e32 v14, v15, v14
	if (ex) { float r0 = esc_fmul(F(v15), F(v14)); v14 = U(r0); }
	// 223: v_mul_f32_e32 v5, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
	// 224: v_mul_f32_e32 v17, v14, v4
	if (ex) { float r0 = esc_fmul(F(v14), F(v4)); v17 = U(r0); }
	// 225: v_mul_f32_e32 v18, v5, v18
	if (ex) { float r0 = esc_fmul(F(v5), F(v18)); v18 = U(r0); }
	// 226: v_mul_f32_e32 v19, v5, v19
	if (ex) { float r0 = esc_fmul(F(v5), F(v19)); v19 = U(r0); }
	ex = m52; // 227: s_mov_b64 exec, s[52:53]
	// 228: s_load_dword vcc_lo, s[50:51], 0x48
	s106 = ubo(16);
	// 229: v_sub_f32_e32 v14, v37, v46
	if (ex) { float r0 = esc_fsub(F(v37), F(v46)); v14 = U(r0); }
	// 230: v_sub_f32_e32 v15, v38, v47
	if (ex) { float r0 = esc_fsub(F(v38), F(v47)); v15 = U(r0); }
	// 231: v_sub_f32_e32 v37, v39, v42
	if (ex) { float r0 = esc_fsub(F(v39), F(v42)); v37 = U(r0); }
	// 233: v_sub_f32_e32 v5, v8, v11
	if (ex) { float r0 = esc_fsub(F(v8), F(v11)); v5 = U(r0); }
	// 234: v_sub_f32_e32 v8, v9, v12
	if (ex) { float r0 = esc_fsub(F(v9), F(v12)); v8 = U(r0); }
	// 235: v_mac_f32_e32 v46, v14, v41
	if (ex) { precise float r0 = F(v14) * F(v41); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 236: v_mac_f32_e32 v47, v15, v41
	if (ex) { precise float r0 = F(v15) * F(v41); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 237: v_mac_f32_e32 v42, v37, v41
	if (ex) { precise float r0 = F(v37) * F(v41); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 239: v_subrev_f32_e32 v9, vcc_lo, v33
	if (ex) { float r0 = esc_fsub(F(v33), F(s106)); v9 = U(r0); }
	// 240: v_sub_f32_e32 v4, v45, v16
	if (ex) { float r0 = esc_fsub(F(v45), F(v16)); v4 = U(r0); }
	// 241: v_mul_f32_e32 v6, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v6 = U(r0); }
	// 242: v_mad_f32 v45, v41, v5, v11
	if (ex) { precise float r0 = F(v41) * F(v5); precise float r1 = r0 + F(v11); v45 = U(r1); }
	// 243: v_sub_f32_e32 v5, v10, v13
	if (ex) { float r0 = esc_fsub(F(v10), F(v13)); v5 = U(r0); }
	// 244: v_mad_f32 v9, v41, v9, vcc_lo
	if (ex) { precise float r0 = F(v41) * F(v9); precise float r1 = r0 + F(s106); v9 = U(r1); }
	// 245: v_mad_f32 v10, v41, v8, v12
	if (ex) { precise float r0 = F(v41) * F(v8); precise float r1 = r0 + F(v12); v10 = U(r1); }
	// 246: v_mac_f32_e32 v6, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 247: v_mad_f32 v8, v41, v4, v16
	if (ex) { precise float r0 = F(v41) * F(v4); precise float r1 = r0 + F(v16); v8 = U(r1); }
	// 248: v_mad_f32 v11, v41, v5, v13
	if (ex) { precise float r0 = F(v41) * F(v5); precise float r1 = r0 + F(v13); v11 = U(r1); }
	// 249: v_mul_f32_e32 v43, v17, v41
	if (ex) { float r0 = esc_fmul(F(v17), F(v41)); v43 = U(r0); }
	// 250: v_mul_f32_e32 v44, v18, v41
	if (ex) { float r0 = esc_fmul(F(v18), F(v41)); v44 = U(r0); }
	// 251: v_mac_f32_e32 v6, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 252: v_mul_f32_e32 v14, v19, v41
	if (ex) { float r0 = esc_fmul(F(v19), F(v41)); v14 = U(r0); }
	// 253: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 254: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 255: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 256: v_rsq_f32_e32 v19, v6
	if (ex) { v19 = U(inversesqrt(flush(F(v6)))); }
	// 257: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 258: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 259: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 260: v_mul_f32_e32 v38, v19, v46
	if (ex) { float r0 = esc_fmul(F(v19), F(v46)); v38 = U(r0); }
	// 261: v_mul_f32_e32 v33, v19, v47
	if (ex) { float r0 = esc_fmul(F(v19), F(v47)); v33 = U(r0); }
	// 262: v_mul_f32_e32 v19, v19, v42
	if (ex) { float r0 = esc_fmul(F(v19), F(v42)); v19 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v40)); // 263: v_cmpx_lt_f32_e32 0x3d4ccccd, v40
	// 265: v_mov_b32_e32 v13, 0.5
	if (ex) { v13 = 0x3f000000u; }
	// 266: s_load_dwordx8 s[16:23], s[50:51], 0x90
	s16 = ubo(17);
	s17 = ubo(18);
	s18 = ubo(19);
	s20 = ubo(20);
	s21 = ubo(21);
	s22 = ubo(22);
	s23 = ubo(23);
	// 268: s_load_dwordx2 vcc, s[50:51], 0xcc
	s106 = ubo(24);
	s107 = ubo(25);
	// 269: s_load_dwordx4 s[44:47], s[50:51], 0xb8
	s44 = ubo(26);
	s45 = ubo(27);
	s46 = ubo(28);
	s47 = ubo(29);
	// 273: v_mul_f32_e32 v12, s22, v29
	if (ex) { float r0 = esc_fmul(F(s22), F(v29)); v12 = U(r0); }
	// 274: v_mul_f32_e32 v4, s23, v35
	if (ex) { float r0 = esc_fmul(F(s23), F(v35)); v4 = U(r0); }
	// 275: v_mad_f32 v29, s56, vcc_lo, v20
	if (ex) { precise float r0 = F(s56) * F(s106); precise float r1 = r0 + F(v20); v29 = U(r1); }
	// 276: v_mad_f32 v21, s56, vcc_hi, v21
	if (ex) { precise float r0 = F(s56) * F(s107); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 277: s_load_dword vcc_lo, s[32:33], 0x970
	s106 = ubo(30);
	// 278: v_mad_f32 v12, s56, s20, v12
	if (ex) { precise float r0 = F(s56) * F(s20); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 279: v_mad_f32 v4, s56, s21, v4
	if (ex) { precise float r0 = F(s56) * F(s21); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 281: v_mul_f32_sdwa v20, vcc_lo, s45 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s45)); v20 = U(r0); }
	// 282: v_mov_b32_e32 v18, s16
	if (ex) { v18 = s16; }
	// 283: v_mov_b32_e32 v15, s17
	if (ex) { v15 = s17; }
	// 284: v_mov_b32_e32 v16, s18
	if (ex) { v16 = s18; }
	// 285: image_sample v[4:5], [v12, v4], s[24:31], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v12), F(v4))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 287: v_mac_f32_e32 v29, s46, v4
	if (ex) { precise float r0 = F(s46) * F(v4); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 288: v_mac_f32_e32 v21, s46, v5
	if (ex) { precise float r0 = F(s46) * F(v5); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 289: image_sample v4, [v29, v21], s[0:7], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v29), F(v21))); if (ex) { v4 = U(r[0]); } }
	// 291: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 292: v_mul_f32_e32 v4, s47, v4
	if (ex) { float r0 = esc_fmul(F(s47), F(v4)); v4 = U(r0); }
	// 293: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 294: v_mul_f32_e32 v12, s44, v4
	if (ex) { float r0 = esc_fmul(F(s44), F(v4)); v12 = U(r0); }
	// 295: image_sample v[4:6], v[12:13], s[8:15], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 297: v_mul_f32_e32 v37, v20, v4
	if (ex) { float r0 = esc_fmul(F(v20), F(v4)); v37 = U(r0); }
	// 298: v_mul_f32_e32 v5, v20, v5
	if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v5 = U(r0); }
	// 299: v_mul_f32_e32 v4, v20, v6
	if (ex) { float r0 = esc_fmul(F(v20), F(v6)); v4 = U(r0); }
	ex = m52; // 300: s_mov_b64 exec, s[52:53]
	// 301: s_load_dwordx2 vcc, s[32:33], 0x2a8
	s106 = ubo(31);
	s107 = ubo(32);
	// 302: v_mul_f32_e32 v6, v26, v38
	if (ex) { float r0 = esc_fmul(F(v26), F(v38)); v6 = U(r0); }
	// 303: v_mul_f32_e32 v20, v27, v38
	if (ex) { float r0 = esc_fmul(F(v27), F(v38)); v20 = U(r0); }
	// 304: v_interp_p1_f32_e32 v27, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 305: v_mul_f32_e32 v28, v28, v38
	if (ex) { float r0 = esc_fmul(F(v28), F(v38)); v28 = U(r0); }
	// 306: v_interp_p1_f32_e32 v26, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 307: v_mad_f32 v21, v30, v33, v6
	if (ex) { precise float r0 = F(v30) * F(v33); precise float r1 = r0 + F(v6); v21 = U(r1); }
	// 308: v_mac_f32_e32 v20, v33, v31
	if (ex) { precise float r0 = F(v33) * F(v31); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v27 = iattr(0, 2); // 309: v_interp_p2_f32_e32 v27, v1, attr0.z
	// 310: v_mac_f32_e32 v28, v33, v32
	if (ex) { precise float r0 = F(v33) * F(v32); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 311: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 312: v_mac_f32_e32 v21, v19, v23
	if (ex) { precise float r0 = F(v19) * F(v23); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 313: v_mac_f32_e32 v20, v19, v22
	if (ex) { precise float r0 = F(v19) * F(v22); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v26 = iattr(0, 1); // 314: v_interp_p2_f32_e32 v26, v1, attr0.y
	// 315: v_mad_f32 v6, v24, v19, v28
	if (ex) { precise float r0 = F(v24) * F(v19); precise float r1 = r0 + F(v28); v6 = U(r1); }
	// 316: v_rcp_f32_e32 v19, v27
	if (ex) { v19 = U((1.0 / flush(F(v27)))); }
	// 317: v_mul_f32_e32 v27, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v27 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 318: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 319: v_sub_f32_e32 v1, v5, v44
	if (ex) { float r0 = esc_fsub(F(v5), F(v44)); v1 = U(r0); }
	// 320: v_sub_f32_e32 v5, v37, v43
	if (ex) { float r0 = esc_fsub(F(v37), F(v43)); v5 = U(r0); }
	// 321: v_mul_f32_e32 v26, v19, v26
	if (ex) { float r0 = esc_fmul(F(v19), F(v26)); v26 = U(r0); }
	// 322: v_mac_f32_e32 v27, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 323: v_mul_f32_e32 v19, v19, v0
	if (ex) { float r0 = esc_fmul(F(v19), F(v0)); v19 = U(r0); }
	// 324: v_sub_f32_e32 v28, v4, v14
	if (ex) { float r0 = esc_fsub(F(v4), F(v14)); v28 = U(r0); }
	// 325: v_mad_f32 v17, v18, v45, -v45
	if (ex) { precise float r0 = F(v18) * F(v45); precise float r1 = r0 + (-F(v45)); v17 = U(r1); }
	// 326: v_mad_f32 v0, -0.5, v26, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 327: v_mac_f32_e32 v27, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 328: v_mad_f32 v26, 0.5, v19, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 329: v_mad_f32 v15, v15, v10, -v10
	if (ex) { precise float r0 = F(v15) * F(v10); precise float r1 = r0 + (-F(v10)); v15 = U(r1); }
	// 330: v_mad_f32 v16, v16, v11, -v11
	if (ex) { precise float r0 = F(v16) * F(v11); precise float r1 = r0 + (-F(v11)); v16 = U(r1); }
	// 331: v_mac_f32_e32 v43, v5, v36
	if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 332: v_rsq_f32_e32 v13, v27
	if (ex) { v13 = U(inversesqrt(flush(F(v27)))); }
	// 333: v_mac_f32_e32 v44, v1, v36
	if (ex) { precise float r0 = F(v1) * F(v36); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 334: v_mad_f32 v1, v36, v28, v14
	if (ex) { precise float r0 = F(v36) * F(v28); precise float r1 = r0 + F(v14); v1 = U(r1); }
	// 336: v_mad_f32 v0, v3, vcc_hi, -v0
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 337: v_mad_f32 v26, vcc_lo, v2, -v26
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v26)); v26 = U(r1); }
	// 338: v_mul_f32_e32 v19, v13, v21
	if (ex) { float r0 = esc_fmul(F(v13), F(v21)); v19 = U(r0); }
	// 339: v_mul_f32_e32 v21, v13, v6
	if (ex) { float r0 = esc_fmul(F(v13), F(v6)); v21 = U(r0); }
	// 340: v_mul_f32_e32 v18, v13, v20
	if (ex) { float r0 = esc_fmul(F(v13), F(v20)); v18 = U(r0); }
	// 341: v_mac_f32_e64 v43, v34, -v43
	if (ex) { precise float r0 = F(v34) * (-F(v43)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 342: v_mac_f32_e64 v44, v34, -v44
	if (ex) { precise float r0 = F(v34) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 343: v_mad_f32 v2, |v13|, |v20|, |v19|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v20)); precise float r1 = r0 + abs(F(v19)); v2 = U(r1); }
	// 344: v_mac_f32_e64 v1, v34, -v1
	if (ex) { precise float r0 = F(v34) * (-F(v1)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 345: v_mac_f32_e32 v45, v17, v36
	if (ex) { precise float r0 = F(v17) * F(v36); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 346: v_mac_f32_e32 v10, v15, v36
	if (ex) { precise float r0 = F(v15) * F(v36); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 347: v_mac_f32_e32 v11, v16, v36
	if (ex) { precise float r0 = F(v16) * F(v36); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 348: v_mac_f32_e64 v2, |v6|, |v13|
	if (ex) { precise float r0 = abs(F(v6)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 349: v_rcp_f32_e32 v6, v2
	if (ex) { v6 = U((1.0 / flush(F(v2)))); }
	// 350: v_mul_f32_e32 v12, v6, v21
	if (ex) { float r0 = esc_fmul(F(v6), F(v21)); v12 = U(r0); }
	// 351: v_mul_f32_e32 v13, v6, v19
	if (ex) { float r0 = esc_fmul(F(v6), F(v19)); v13 = U(r0); }
	// 352: v_mul_f32_e32 v14, v6, v18
	if (ex) { float r0 = esc_fmul(F(v6), F(v18)); v14 = U(r0); }
	// 353: v_mov_b32_e32 v6, v13
	if (ex) { v6 = v13; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 354: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 356: v_cmp_le_f32_e32 vcc, 0, v13
	// 357: v_add_f32_sdwa v6, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v6 = U(r0); }
	// 358: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 359: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v14)); // 360: v_cmp_le_f32_e32 vcc, 0, v14
	// 361: v_cndmask_b32_sdwa v14, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? U((-F(v12))) : v12); }
	ex = m52; // 362: s_mov_b64 exec, s[52:53]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 363: s_bfm_b32 vcc_lo, 4, 20
	// 364: v_fma_f32 v12, 0.5, v14, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v14), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 365: v_log_f32_sdwa v15, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v11))))); }
	// 366: v_log_f32_sdwa v13, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v10))))); }
	// 367: v_max_f32_sdwa v11, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v11 = U(cl); }
	// 368: v_add_f32_sdwa v10, |v23|, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v23)), abs(F(v22))); v10 = U(r0); }
	// 369: v_mad_f32 v14, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 370: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 371: v_fma_f32 v12, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 373: v_mul_f32_e32 v6, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v6 = U(r0); }
	// 374: v_mul_f32_e32 v7, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v7 = U(r0); }
	// 375: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 376: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 377: v_log_f32_sdwa v5, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v45))))); }
	// 378: v_mad_f32 v11, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 379: v_add_f32_sdwa v13, v10, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v10), abs(F(v24))); v13 = U(r0); }
	// 380: v_and_b32_e32 v14, 0xfff, v14
	if (ex) { v14 = (0x00000fffu & v14); }
	// 381: v_mad_f32 v12, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 382: v_mul_f32_e32 v10, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v10 = U(r0); }
	// 383: v_cvt_pk_u8_f32 v15, v6, 3, 0
	if (ex) { v15 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 384: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 385: v_mul_f32_e32 v16, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v16 = U(r0); }
	// 386: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 387: v_rcp_f32_e32 v5, v13
	if (ex) { v5 = U((1.0 / flush(F(v13)))); }
	// 388: v_lshlrev_b32_e32 v6, 12, v14
	if (ex) { v6 = (v14 << (0x0000000cu & 31u)); }
	// 389: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 390: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 391: v_cvt_pk_u8_f32 v10, v10, 2, v15
	if (ex) { v10 = cvt_pk_u8(F(v10), 0x00000002u, v15); }
	// 392: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 393: v_exp_f32_e32 v13, v16
	if (ex) { v13 = U(exp2(flush(F(v16)))); }
	// 394: v_lshl_or_b32 v11, v11, 4, 0x8001
	if (ex) { v11 = ((v11 << (0x00000004u & 31u)) | 0x00008001u); }
	// 395: v_max_f32_sdwa v14, 0, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v8)), 0.0, 1.0); v14 = U(cl); }
	// 396: v_mul_f32_e32 v8, v5, v24
	if (ex) { float r0 = esc_fmul(F(v5), F(v24)); v8 = U(r0); }
	// 397: v_and_or_b32 v6, 0xfff, v12, v6
	if (ex) { v6 = ((0x00000fffu & v12) | v6); }
	// 398: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 399: v_cvt_pk_u8_f32 v7, v7, 1, v10
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000001u, v10); }
	// 400: v_mul_f32_e32 v12, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v12 = U(r0); }
	// 401: v_and_or_b32 v11, 0xff0080f1, v11, vcc_lo
	if (ex) { v11 = ((0xff0080f1u & v11) | s106); }
	// 402: v_mul_f32_e32 v13, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v13 = U(r0); }
	// 403: v_mul_f32_e32 v10, v5, v23
	if (ex) { float r0 = esc_fmul(F(v5), F(v23)); v10 = U(r0); }
	// 404: v_cvt_pk_u8_f32 v6, v9, 3, v6
	if (ex) { v6 = cvt_pk_u8(F(v9), 0x00000003u, v6); }
	// 405: v_cvt_pk_u8_f32 v7, v12, 0, v7
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000000u, v7); }
	// 406: v_mul_f32_e32 v9, v5, v22
	if (ex) { float r0 = esc_fmul(F(v5), F(v22)); v9 = U(r0); }
	// 407: v_cvt_pk_u8_f32 v5, v13, 3, v11
	if (ex) { v5 = cvt_pk_u8(F(v13), 0x00000003u, v11); }
	// 408: v_mov_b32_e32 v11, v10
	if (ex) { v11 = v10; }
	ex = ex && !(F(v8) >= F(0x00000000u)); // 409: v_cmpx_nge_f32_sdwa v8, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 411: v_cmp_le_f32_e32 vcc, 0, v10
	// 412: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 413: v_cndmask_b32_sdwa v11, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 414: v_cmp_le_f32_e32 vcc, 0, v9
	// 415: v_add_f32_sdwa v8, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v8 = U(r0); }
	// 416: v_cndmask_b32_sdwa v9, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v8))) : v8); }
	ex = m52; // 417: s_mov_b64 exec, s[52:53]
	// 418: v_fma_f32 v8, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 419: v_mul_f32_e32 v3, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v3 = U(r0); }
	// 420: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 421: v_mul_f32_e32 v4, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v4 = U(r0); }
	// 422: v_mul_f32_e32 v2, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v2 = U(r0); }
	// 423: v_mad_f32 v8, 0x437f0000, v8, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 424: v_cvt_pkrtz_f16_f32_e32 v0, v26, v0
	if (ex) { v0 = pkrtz(F(v26), F(v0)); }
	// 425: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 426: v_cvt_pkrtz_f16_f32_e32 v1, v2, v3
	if (ex) { v1 = pkrtz(F(v2), F(v3)); }
	// 427: v_cvt_u32_f32_sdwa v3, v8 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v3 = (v3 & 0xff00ffffu) | ((cvt_u32(F(v8)) & 0xffu) << 16u); }
	// 428: v_cvt_pkrtz_f16_f32_e64 v2, v4, 0
	if (ex) { v2 = pkrtz(F(v4), F(0x00000000u)); }
	// 429: v_cvt_u32_f32_e32 v4, v9
	if (ex) { v4 = cvt_u32(F(v9)); }
	// 430: v_lshlrev_b32_sdwa v3, 8, v3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v3 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 431: v_and_or_b32 v3, 0xff, v4, v3
	if (ex) { v3 = ((0x000000ffu & v4) | v3); }
	ex = m58; // 432: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 433: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 434: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v5, 0u, 0u, 0u); // 435: exp mrt2 v5, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 436: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 437: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 438: exp mrt5 v1, v1, v2, v2 done compr
}
