// GENERADO por tools/rn/escena/gen.py desde 113d9c41f5c91230 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx2 s[8:9], s[44:45], 0x2d0
	s8 = ubo(0);
	s9 = ubo(1);
	// 11: s_load_dword s11, s[44:45], 0x2d8
	s11 = ubo(2);
	// 12: s_load_dwordx4 s[36:39], s[46:47], 0x38
	s36 = ubo(3);
	s37 = ubo(4);
	s38 = ubo(5);
	s39 = ubo(6);
	// 13: s_load_dword s52, s[46:47], 0x50
	s52 = ubo(7);
	// 14: s_load_dwordx2 s[50:51], s[46:47], 0x48
	s50 = ubo(8);
	s51 = ubo(9);
	// 17: s_load_dword vcc_lo, s[46:47], 0x10
	s106 = ubo(10);
	s10 = 0x3d4ccccdu; // 18: s_mov_b32 s10, 0x3d4ccccd
	// 19: s_load_dword vcc_hi, s[46:47], 0x78
	s107 = ubo(11);
	s12 = 0x3f733333u; // 20: s_mov_b32 s12, 0x3f733333
	m48 = ex; // 21: s_mov_b64 s[48:49], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	if (ex) v7 = imov(1, 1, 2); // 23: v_interp_mov_f32_e32 v7, p0, attr1.y
	if (ex) v13 = imov(1, 1, 0); // 24: v_interp_mov_f32_e32 v13, p10, attr1.y
	if (ex) v8 = imov(1, 1, 1); // 25: v_interp_mov_f32_e32 v8, p20, attr1.y
	if (ex) v4 = imov(1, 2, 2); // 26: v_interp_mov_f32_e32 v4, p0, attr1.z
	if (ex) v6 = imov(1, 2, 0); // 27: v_interp_mov_f32_e32 v6, p10, attr1.z
	if (ex) v9 = imov(1, 3, 2); // 28: v_interp_mov_f32_e32 v9, p0, attr1.w
	// 29: v_fma_mix_f32 v15, 1.0, v13, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v7))); v15 = U(r0); }
	if (ex) v12 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v12, p10, attr1.w
	// 31: v_fma_mix_f32 v17, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v17 = U(r0); }
	// 32: v_fma_mix_f32 v18, 1.0, v13, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v7 >> 16u)))); v18 = U(r0); }
	if (ex) v5 = imov(1, 2, 1); // 33: v_interp_mov_f32_e32 v5, p20, attr1.z
	// 34: v_fma_mix_f32 v16, v0, v15, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v7)); v16 = U(r0); }
	if (ex) v10 = imov(1, 3, 1); // 35: v_interp_mov_f32_e32 v10, p20, attr1.w
	// 36: v_fma_mix_f32 v11, 1.0, v12, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v9))); v11 = U(r0); }
	// 37: v_fma_mix_f32 v14, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v14 = U(r0); }
	// 38: v_fma_mix_f32 v6, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v6 = U(r0); }
	// 39: v_fma_mix_f32 v15, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v15 = U(r0); }
	// 40: v_mac_f32_e32 v16, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 41: v_fma_mix_f32 v17, v0, v18, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v7 >> 16u))); v17 = U(r0); }
	// 42: v_fma_mix_f32 v7, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v7 = U(r0); }
	// 43: v_fma_mix_f32 v11, v0, v11, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v9)); v11 = U(r0); }
	// 44: v_fma_mix_f32 v13, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v13 = U(r0); }
	// 45: v_fma_mix_f32 v19, v0, v14, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v4 >> 16u))); v19 = U(r0); }
	// 46: v_add_f32_e32 v8, s8, v16
	if (ex) { float r0 = esc_fadd(F(s8), F(v16)); v8 = U(r0); }
	// 47: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v5 = U(r0); }
	// 48: v_mac_f32_e32 v17, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 49: v_mad_f32 v18, v1, v13, v11
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v11); v18 = U(r1); }
	// 50: v_mac_f32_e32 v19, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 51: v_fma_mix_f32 v15, v0, v6, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v4)); v15 = U(r0); }
	// 52: v_sub_f32_e32 v14, s8, v8
	if (ex) { float r0 = esc_fsub(F(s8), F(v8)); v14 = U(r0); }
	// 53: v_add_f32_e32 v8, s9, v17
	if (ex) { float r0 = esc_fadd(F(s9), F(v17)); v8 = U(r0); }
	if (ex) v7 = imov(3, 2, 2); // 54: v_interp_mov_f32_e32 v7, p0, attr3.z
	if (ex) v6 = imov(3, 2, 0); // 55: v_interp_mov_f32_e32 v6, p10, attr3.z
	if (ex) v16 = imov(3, 0, 2); // 56: v_interp_mov_f32_e32 v16, p0, attr3.x
	if (ex) v20 = imov(3, 0, 0); // 57: v_interp_mov_f32_e32 v20, p10, attr3.x
	// 58: v_mac_f32_e32 v15, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 60: image_sample v4, [v19, v18], s[0:7], s[32:35] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v19), F(v18))); if (ex) { v4 = U(r[0]); } }
	// 61: v_mul_f32_e32 v21, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v21 = U(r0); }
	// 62: v_sub_f32_e32 v13, s9, v8
	if (ex) { float r0 = esc_fsub(F(s9), F(v8)); v13 = U(r0); }
	if (ex) v26 = imov(3, 1, 0); // 63: v_interp_mov_f32_e32 v26, p10, attr3.y
	// 64: v_add_f32_e32 v22, s11, v15
	if (ex) { float r0 = esc_fadd(F(s11), F(v15)); v22 = U(r0); }
	if (ex) v15 = imov(3, 1, 2); // 65: v_interp_mov_f32_e32 v15, p0, attr3.y
	// 66: v_fma_mix_f32 v25, 1.0, v6, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v7))); v25 = U(r0); }
	if (ex) v8 = imov(3, 2, 1); // 67: v_interp_mov_f32_e32 v8, p20, attr3.z
	// 68: v_fma_mix_f32 v23, 1.0, v20, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v16))); v23 = U(r0); }
	if (ex) v17 = imov(3, 0, 1); // 69: v_interp_mov_f32_e32 v17, p20, attr3.x
	// 70: v_mad_f32 v28, s52, v18, s39
	if (ex) { precise float r0 = F(s52) * F(v18); precise float r1 = r0 + F(s39); v28 = U(r1); }
	// 71: v_mad_f32 v27, s51, v19, s38
	if (ex) { precise float r0 = F(s51) * F(v19); precise float r1 = r0 + F(s38); v27 = U(r1); }
	// 72: v_sub_f32_e32 v11, s11, v22
	if (ex) { float r0 = esc_fsub(F(s11), F(v22)); v11 = U(r0); }
	// 73: v_fma_mix_f32 v22, 1.0, v26, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v15))); v22 = U(r0); }
	if (ex) v24 = imov(3, 1, 1); // 74: v_interp_mov_f32_e32 v24, p20, attr3.y
	// 75: v_fma_mix_f32 v26, 1.0, v26, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v15 >> 16u)))); v26 = U(r0); }
	// 76: v_fma_mix_f32 v29, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v29 = U(r0); }
	// 77: v_fma_mix_f32 v30, v0, v23, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v16)); v30 = U(r0); }
	// 78: v_fma_mix_f32 v31, 1.0, v17, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v16))); v31 = U(r0); }
	// 79: v_fma_mix_f32 v32, 1.0, v20, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v16 >> 16u)))); v32 = U(r0); }
	// 80: v_mac_f32_e32 v21, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 81: image_sample v5, v[27:28], s[16:23], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v27), F(v28))); if (ex) { v5 = U(r[2]); } }
	// 82: v_fma_mix_f32 v28, v0, v25, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v7)); v28 = U(r0); }
	// 83: v_fma_mix_f32 v22, v0, v22, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v15)); v22 = U(r0); }
	// 84: v_fma_mix_f32 v25, 1.0, v24, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v15))); v25 = U(r0); }
	// 85: v_fma_mix_f32 v26, v0, v26, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v15 >> 16u))); v26 = U(r0); }
	// 86: v_fma_mix_f32 v27, 1.0, v24, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v15 >> 16u)))); v27 = U(r0); }
	// 87: v_mad_f32 v20, v1, v29, v28
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v28); v20 = U(r1); }
	// 88: v_mad_f32 v15, v1, v31, v30
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v30); v15 = U(r1); }
	// 89: v_fma_mix_f32 v28, v0, v32, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v32), f16tof32((v16 >> 16u))); v28 = U(r0); }
	// 90: v_fma_mix_f32 v16, 1.0, v17, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v16 >> 16u)))); v16 = U(r0); }
	// 91: v_fma_mix_f32 v29, 1.0, v12, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v9 >> 16u)))); v29 = U(r0); }
	if (ex) v23 = imov(3, 3, 2); // 92: v_interp_mov_f32_e32 v23, p0, attr3.w
	// 93: v_mac_f32_e32 v21, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v24 = imov(3, 3, 0); // 94: v_interp_mov_f32_e32 v24, p10, attr3.w
	// 95: v_mad_f32 v16, v1, v16, v28
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v28); v16 = U(r1); }
	// 96: v_fma_mix_f32 v28, v0, v29, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v9 >> 16u))); v28 = U(r0); }
	// 97: v_fma_mix_f32 v29, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v29 = U(r0); }
	// 98: v_cvt_f32_ubyte0_e32 v17, v23
	if (ex) { v17 = U(float((v23 >> 0u) & 0xffu)); }
	// 99: v_rsq_f32_e32 v12, v21
	if (ex) { v12 = U(inversesqrt(flush(F(v21)))); }
	// 100: v_mad_f32 v21, v1, v25, v22
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v22); v21 = U(r1); }
	// 101: v_mad_f32 v22, v1, v27, v26
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v26); v22 = U(r1); }
	// 102: v_mul_f32_e32 v26, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v26 = U(r0); }
	if (ex) v27 = imov(2, 0, 2); // 103: v_interp_mov_f32_e32 v27, p0, attr2.x
	// 104: v_mul_f32_e32 v35, 0x3b808081, v17
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v17)); v35 = U(r0); }
	// 105: v_mul_f32_e32 v34, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v34 = U(r0); }
	// 106: v_mad_f32 v17, v1, v29, v28
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v28); v17 = U(r1); }
	// 107: v_cvt_f32_ubyte0_e32 v30, v24
	if (ex) { v30 = U(float((v24 >> 0u) & 0xffu)); }
	if (ex) v9 = imov(3, 3, 1); // 108: v_interp_mov_f32_e32 v9, p20, attr3.w
	// 109: v_mac_f32_e64 v26, -v16, v22
	if (ex) { precise float r0 = (-F(v16)) * F(v22); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 110: v_mul_f32_e32 v10, v12, v14
	if (ex) { float r0 = esc_fmul(F(v12), F(v14)); v10 = U(r0); }
	// 111: v_cvt_f32_i32_e32 v14, v27
	if (ex) { v14 = U(float(int(v27))); }
	// 112: v_mad_f32 v33, 0x3b808081, v30, -v35
	if (ex) { precise float r0 = F(0x3b808081u) * F(v30); precise float r1 = r0 + (-F(v35)); v33 = U(r1); }
	// 113: v_cvt_f32_ubyte0_e32 v31, v9
	if (ex) { v31 = U(float((v9 >> 0u) & 0xffu)); }
	// 114: v_cvt_f32_ubyte1_e32 v32, v23
	if (ex) { v32 = U(float((v23 >> 8u) & 0xffu)); }
	// 115: v_mac_f32_e64 v34, -v17, v20
	if (ex) { precise float r0 = (-F(v17)) * F(v20); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 116: v_mul_f32_e32 v23, v14, v26
	if (ex) { float r0 = esc_fmul(F(v14), F(v26)); v23 = U(r0); }
	// 117: v_mul_f32_e32 v29, v21, v10
	if (ex) { float r0 = esc_fmul(F(v21), F(v10)); v29 = U(r0); }
	// 118: v_mul_f32_e32 v13, v12, v13
	if (ex) { float r0 = esc_fmul(F(v12), F(v13)); v13 = U(r0); }
	// 119: v_mul_f32_e32 v28, v17, v22
	if (ex) { float r0 = esc_fmul(F(v17), F(v22)); v28 = U(r0); }
	// 120: v_mul_f32_e32 v25, v14, v34
	if (ex) { float r0 = esc_fmul(F(v14), F(v34)); v25 = U(r0); }
	// 121: v_mad_f32 v37, v0, v33, v35
	if (ex) { precise float r0 = F(v0) * F(v33); precise float r1 = r0 + F(v35); v37 = U(r1); }
	// 122: v_mad_f32 v35, 0x3b808081, v31, -v35
	if (ex) { precise float r0 = F(0x3b808081u) * F(v31); precise float r1 = r0 + (-F(v35)); v35 = U(r1); }
	// 123: v_mul_f32_e32 v27, 0x3b808081, v32
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v32)); v27 = U(r0); }
	// 124: v_cvt_f32_ubyte1_e32 v32, v24
	if (ex) { v32 = U(float((v24 >> 8u) & 0xffu)); }
	// 125: v_mad_f32 v36, v22, v13, v29
	if (ex) { precise float r0 = F(v22) * F(v13); precise float r1 = r0 + F(v29); v36 = U(r1); }
	// 126: v_mul_f32_e32 v24, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v24 = U(r0); }
	// 127: v_mul_f32_e32 v11, v23, v10
	if (ex) { float r0 = esc_fmul(F(v23), F(v10)); v11 = U(r0); }
	// 128: v_sub_f32_sdwa v12, s52, s51 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s52), F(s51)); v12 = U(r0); }
	// 129: v_mad_f32 v30, 0x3b808081, v32, -v27
	if (ex) { precise float r0 = F(0x3b808081u) * F(v32); precise float r1 = r0 + (-F(v27)); v30 = U(r1); }
	// 130: v_cvt_f32_ubyte1_e32 v31, v9
	if (ex) { v31 = U(float((v9 >> 8u) & 0xffu)); }
	// 131: v_mac_f32_e64 v28, -v15, v21
	if (ex) { precise float r0 = (-F(v15)) * F(v21); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 132: v_mac_f32_e32 v37, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 133: v_mac_f32_e32 v11, v13, v25
	if (ex) { precise float r0 = F(v13) * F(v25); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 134: v_mul_f32_e32 v9, v17, v10
	if (ex) { float r0 = esc_fmul(F(v17), F(v10)); v9 = U(r0); }
	// 135: v_mad_f32 v12, 0.5, v12, s51
	if (ex) { precise float r0 = F(0x3f000000u) * F(v12); precise float r1 = r0 + F(s51); v12 = U(r1); }
	// 136: v_mul_f32_e32 v26, v14, v28
	if (ex) { float r0 = esc_fmul(F(v14), F(v28)); v26 = U(r0); }
	// 137: v_mad_f32 v33, v0, v30, v27
	if (ex) { precise float r0 = F(v0) * F(v30); precise float r1 = r0 + F(v27); v33 = U(r1); }
	// 138: v_mad_f32 v27, 0x3b808081, v31, -v27
	if (ex) { precise float r0 = F(0x3b808081u) * F(v31); precise float r1 = r0 + (-F(v27)); v27 = U(r1); }
	// 139: v_mac_f32_e32 v36, v24, v20
	if (ex) { precise float r0 = F(v24) * F(v20); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 140: v_rcp_f32_e32 v29, v12
	if (ex) { v29 = U((1.0 / flush(F(v12)))); }
	// 141: v_mad_f32 v10, v26, v24, v11
	if (ex) { precise float r0 = F(v26) * F(v24); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 143: v_mad_f32 v11, 2.0, v37, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(v37); precise float r1 = r0 + F(v4); v11 = U(r1); }
	// 144: v_mul_f32_sdwa v30, vcc_lo, s37 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s37)); v30 = U(r0); }
	// 145: v_mul_f32_e32 v14, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v14 = U(r0); }
	// 146: v_rcp_f32_e32 v12, s50
	if (ex) { v12 = U((1.0 / flush(F(s50)))); }
	// 147: v_mac_f32_e32 v9, v13, v15
	if (ex) { precise float r0 = F(v13) * F(v15); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 148: v_add_f32_e32 v11, -1.0, v11
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); v11 = U(r0); }
	// 149: v_mac_f32_e32 v33, v27, v1
	if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 151: v_subrev_f32_e32 v5, s36, v5
	if (ex) { float r0 = esc_fsub(F(v5), F(s36)); v5 = U(r0); }
	// 152: v_mul_f32_e32 v29, v30, v29
	if (ex) { float r0 = esc_fmul(F(v30), F(v29)); v29 = U(r0); }
	// 153: v_mac_f32_e32 v14, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 154: v_mul_f32_e32 v35, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v35 = U(r0); }
	// 155: v_mac_f32_e32 v9, v24, v16
	if (ex) { precise float r0 = F(v24) * F(v16); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 156: v_mac_f32_e32 v4, 2.0, v33
	if (ex) { precise float r0 = F(0x40000000u) * F(v33); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 157: v_mul_f32_e32 v5, v29, v5
	if (ex) { float r0 = esc_fmul(F(v29), F(v5)); v5 = U(r0); }
	// 158: v_rcp_f32_e32 v28, vcc_hi
	if (ex) { v28 = U((1.0 / flush(F(s107)))); }
	// 159: v_max_f32_sdwa v11, 0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v35)), 0.0, 1.0); v11 = U(cl); }
	// 160: v_mad_f32 v13, v9, v9, v14
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v14); v13 = U(r1); }
	m106 = ex && !(F(v35) <= F(s10)); // 161: v_cmp_nle_f32_sdwa vcc, v35, s10 src0_sel:DWORD src1_sel:DWORD
	// 162: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 163: v_fma_mix_f32 v24, 1.0, v6, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v7 >> 16u)))); v24 = U(r0); }
	// 164: v_mul_f32_e32 v5, v5, v11
	if (ex) { float r0 = esc_fmul(F(v5), F(v11)); v5 = U(r0); }
	// 165: v_rsq_f32_e32 v30, v13
	if (ex) { v30 = U(inversesqrt(flush(F(v13)))); }
	// 166: v_fma_mix_f32 v8, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 167: v_mul_f32_e32 v28, v28, v4
	if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v28 = U(r0); }
	// 168: v_cndmask_b32_e32 v4, 0, v11, vcc
	if (ex) { v4 = (m106 ? v11 : 0x00000000u); }
	// 169: v_fma_mix_f32 v24, v0, v24, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v7 >> 16u))); v24 = U(r0); }
	// 170: v_mul_f32_e32 v36, v30, v36
	if (ex) { float r0 = esc_fmul(F(v30), F(v36)); v36 = U(r0); }
	// 171: v_mul_f32_sdwa v11, v30, -v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), (-F(v5))); v11 = U(r0); }
	m0 = ex && !(F(v28) <= F(s10)); // 172: v_cmp_nle_f32_sdwa s[0:1], v28, s10 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && !(F(v4) >= F(s12)); // 173: v_cmp_nge_f32_sdwa vcc, v4, s12 src0_sel:DWORD src1_sel:DWORD
	// 174: v_max_f32_sdwa v12, 0, v28 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v28)), 0.0, 1.0); v12 = U(cl); }
	// 175: v_mul_f32_e32 v29, v36, v5
	if (ex) { float r0 = esc_fmul(F(v36), F(v5)); v29 = U(r0); }
	// 176: v_mul_f32_e32 v30, v11, v10
	if (ex) { float r0 = esc_fmul(F(v11), F(v10)); v30 = U(r0); }
	// 177: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 178: v_cndmask_b32_e32 v33, 1.0, v4, vcc
	if (ex) { v33 = (m106 ? v4 : 0x3f800000u); }
	// 179: v_cndmask_b32_e64 v27, 0, v12, s[0:1]
	if (ex) { v27 = (m0 ? v12 : 0x00000000u); }
	// 180: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	// 181: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 182: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 183: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 184: v_mov_b32_e32 v34, 1.0
	if (ex) { v34 = 0x3f800000u; }
	// 185: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 186: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 187: v_mac_f32_e32 v24, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 188: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	m106 = ex; // 189: s_mov_b64 vcc, exec
	ex = ex && (F(0x3f733333u) > F(v4)); // 190: v_cmpx_gt_f32_e32 0x3f733333, v4
	// 192: v_add_f32_e32 v10, v19, v29
	if (ex) { float r0 = esc_fadd(F(v19), F(v29)); v10 = U(r0); }
	// 193: v_add_f32_e32 v11, v18, v30
	if (ex) { float r0 = esc_fadd(F(v18), F(v30)); v11 = U(r0); }
	// 197: image_sample v[4:6], v[10:11], s[8:15], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 198: image_sample v[13:14], v[10:11], s[24:31], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); } }
	// 199: image_sample v[7:9], v[10:11], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 201: v_mad_f32 v31, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 202: v_mad_f32 v32, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 203: v_mul_f32_e32 v4, v31, v31
	if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v4 = U(r0); }
	// 204: v_mac_f32_e32 v4, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 205: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 206: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 207: v_sqrt_f32_e32 v34, v4
	if (ex) { v34 = U(sqrt(flush(F(v4)))); }
	ex = m106; // 208: s_mov_b64 exec, vcc
	// 209: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 210: v_mov_b32_e32 v5, 1.0
	if (ex) { v5 = 0x3f800000u; }
	// 211: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 212: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 213: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 214: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 215: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 216: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 217: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	ex = ex && (F(0x3d4ccccdu) < F(v35)); // 218: v_cmpx_lt_f32_e32 0x3d4ccccd, v35
	// 220: v_add_f32_e32 v5, v19, v29
	if (ex) { float r0 = esc_fadd(F(v19), F(v29)); v5 = U(r0); }
	// 221: v_add_f32_e32 v4, v18, v30
	if (ex) { float r0 = esc_fadd(F(v18), F(v30)); v4 = U(r0); }
	// 223: s_load_dwordx4 s[8:11], s[46:47], 0x20
	s8 = ubo(12);
	s9 = ubo(13);
	s10 = ubo(14);
	// 225: v_mov_b32_e32 v38, s8
	if (ex) { v38 = s8; }
	// 226: v_mad_f32 v35, s51, v5, s38
	if (ex) { precise float r0 = F(s51) * F(v5); precise float r1 = r0 + F(s38); v35 = U(r1); }
	// 227: v_mad_f32 v36, s52, v4, s39
	if (ex) { precise float r0 = F(s52) * F(v4); precise float r1 = r0 + F(s39); v36 = U(r1); }
	// 228: v_mov_b32_e32 v37, s9
	if (ex) { v37 = s9; }
	// 229: image_sample v[10:12], v[35:36], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v35), F(v36))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 230: image_sample v[4:5], v[35:36], s[16:23], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v35), F(v36))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 231: v_mov_b32_e32 v36, s10
	if (ex) { v36 = s10; }
	// 233: v_mad_f32 v10, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v10 = U(r1); }
	// 234: v_mad_f32 v11, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v11 = U(r1); }
	// 235: v_mul_f32_e32 v35, v10, v10
	if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v35 = U(r0); }
	// 236: v_mac_f32_e32 v35, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 237: v_sub_f32_e32 v35, 1.0, v35
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v35)); v35 = U(r0); }
	// 238: v_max_f32_e32 v35, 0, v35
	if (ex) { v35 = U(fmax_e(F(0x00000000u), F(v35))); }
	// 239: v_sqrt_f32_e32 v39, v35
	if (ex) { v39 = U(sqrt(flush(F(v35)))); }
	ex = m106; // 240: s_mov_b64 exec, vcc
	m8 = m106; // 241: s_mov_b64 s[8:9], vcc
	// 242: v_sub_f32_e32 v10, v10, v31
	if (ex) { float r0 = esc_fsub(F(v10), F(v31)); v10 = U(r0); }
	// 243: v_sub_f32_e32 v11, v11, v32
	if (ex) { float r0 = esc_fsub(F(v11), F(v32)); v11 = U(r0); }
	// 244: v_sub_f32_e32 v39, v39, v34
	if (ex) { float r0 = esc_fsub(F(v39), F(v34)); v39 = U(r0); }
	// 246: v_sub_f32_e32 v38, v38, v7
	if (ex) { float r0 = esc_fsub(F(v38), F(v7)); v38 = U(r0); }
	// 247: v_sub_f32_e32 v37, v37, v8
	if (ex) { float r0 = esc_fsub(F(v37), F(v8)); v37 = U(r0); }
	// 248: v_mad_f32 v35, v33, v10, v31
	if (ex) { precise float r0 = F(v33) * F(v10); precise float r1 = r0 + F(v31); v35 = U(r1); }
	// 249: v_mac_f32_e32 v32, v11, v33
	if (ex) { precise float r0 = F(v11) * F(v33); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 250: v_mac_f32_e32 v34, v39, v33
	if (ex) { precise float r0 = F(v39) * F(v33); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 251: v_sub_f32_e32 v10, v36, v9
	if (ex) { float r0 = esc_fsub(F(v36), F(v9)); v10 = U(r0); }
	// 252: v_sub_f32_e32 v4, v4, v13
	if (ex) { float r0 = esc_fsub(F(v4), F(v13)); v4 = U(r0); }
	// 253: v_sub_f32_e32 v5, v5, v14
	if (ex) { float r0 = esc_fsub(F(v5), F(v14)); v5 = U(r0); }
	// 254: v_mad_f32 v38, v33, v38, v7
	if (ex) { precise float r0 = F(v33) * F(v38); precise float r1 = r0 + F(v7); v38 = U(r1); }
	// 255: v_mul_f32_e32 v7, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v7 = U(r0); }
	// 256: v_mad_f32 v31, v33, v37, v8
	if (ex) { precise float r0 = F(v33) * F(v37); precise float r1 = r0 + F(v8); v31 = U(r1); }
	// 257: v_sub_f32_e32 v8, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v8 = U(r0); }
	// 258: v_mad_f32 v36, v33, v10, v9
	if (ex) { precise float r0 = F(v33) * F(v10); precise float r1 = r0 + F(v9); v36 = U(r1); }
	// 259: v_mad_f32 v37, v33, v4, v13
	if (ex) { precise float r0 = F(v33) * F(v4); precise float r1 = r0 + F(v13); v37 = U(r1); }
	// 260: v_mac_f32_e32 v7, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 261: v_mad_f32 v10, v33, v5, v14
	if (ex) { precise float r0 = F(v33) * F(v5); precise float r1 = r0 + F(v14); v10 = U(r1); }
	// 262: v_mad_f32 v9, v33, v8, v6
	if (ex) { precise float r0 = F(v33) * F(v8); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 263: v_mov_b32_e32 v14, 0x3f4ccccd
	if (ex) { v14 = 0x3f4ccccdu; }
	// 264: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 265: v_mac_f32_e32 v7, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 266: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 267: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 268: v_rsq_f32_e32 v7, v7
	if (ex) { v7 = U(inversesqrt(flush(F(v7)))); }
	// 269: v_mul_f32_e32 v35, v7, v35
	if (ex) { float r0 = esc_fmul(F(v7), F(v35)); v35 = U(r0); }
	// 270: v_mul_f32_e32 v32, v7, v32
	if (ex) { float r0 = esc_fmul(F(v7), F(v32)); v32 = U(r0); }
	// 271: v_mul_f32_e32 v33, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v33 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v28)); // 272: v_cmpx_lt_f32_e32 0x3d4ccccd, v28
	// 274: v_add_f32_e32 v7, v19, v29
	if (ex) { float r0 = esc_fadd(F(v19), F(v29)); v7 = U(r0); }
	// 275: v_add_f32_e32 v8, v18, v30
	if (ex) { float r0 = esc_fadd(F(v18), F(v30)); v8 = U(r0); }
	// 277: s_load_dword vcc_lo, s[46:47], 0x7c
	s106 = ubo(15);
	// 279: v_mov_b32_e32 v14, vcc_lo
	if (ex) { v14 = s106; }
	// 280: image_sample v[4:6], v[7:8], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	ex = m8; // 281: s_mov_b64 exec, s[8:9]
	// 282: s_load_dwordx2 vcc, s[44:45], 0x2a8
	s106 = ubo(16);
	s107 = ubo(17);
	// 283: v_mul_f32_e32 v7, v21, v35
	if (ex) { float r0 = esc_fmul(F(v21), F(v35)); v7 = U(r0); }
	// 284: v_mul_f32_e32 v8, v22, v35
	if (ex) { float r0 = esc_fmul(F(v22), F(v35)); v8 = U(r0); }
	// 285: v_mul_f32_e32 v21, v20, v35
	if (ex) { float r0 = esc_fmul(F(v20), F(v35)); v21 = U(r0); }
	// 286: v_interp_p1_f32_e32 v19, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 287: v_interp_p1_f32_e32 v20, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 288: v_mad_f32 v18, v23, v32, v7
	if (ex) { precise float r0 = F(v23) * F(v32); precise float r1 = r0 + F(v7); v18 = U(r1); }
	// 289: v_mad_f32 v7, v25, v32, v8
	if (ex) { precise float r0 = F(v25) * F(v32); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 290: v_mac_f32_e32 v21, v32, v26
	if (ex) { precise float r0 = F(v32) * F(v26); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v19 = iattr(0, 1); // 291: v_interp_p2_f32_e32 v19, v1, attr0.y
	if (ex) v20 = iattr(0, 2); // 292: v_interp_p2_f32_e32 v20, v1, attr0.z
	// 293: v_mac_f32_e32 v18, v33, v17
	if (ex) { precise float r0 = F(v33) * F(v17); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 294: v_mac_f32_e32 v7, v33, v15
	if (ex) { precise float r0 = F(v33) * F(v15); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 295: v_mad_f32 v8, v16, v33, v21
	if (ex) { precise float r0 = F(v16) * F(v33); precise float r1 = r0 + F(v21); v8 = U(r1); }
	// 296: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 297: v_rcp_f32_e32 v20, v20
	if (ex) { v20 = U((1.0 / flush(F(v20)))); }
	// 298: v_mul_f32_e32 v21, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v21 = U(r0); }
	// 300: v_mad_f32 v6, v6, v36, -v36
	if (ex) { precise float r0 = F(v6) * F(v36); precise float r1 = r0 + (-F(v36)); v6 = U(r1); }
	// 301: v_mad_f32 v5, v5, v31, -v31
	if (ex) { precise float r0 = F(v5) * F(v31); precise float r1 = r0 + (-F(v31)); v5 = U(r1); }
	if (ex) v0 = iattr(0, 0); // 302: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 303: v_mad_f32 v1, v4, v38, -v38
	if (ex) { precise float r0 = F(v4) * F(v38); precise float r1 = r0 + (-F(v38)); v1 = U(r1); }
	// 304: v_mac_f32_e32 v21, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 305: v_mul_f32_e32 v4, v20, v19
	if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v4 = U(r0); }
	// 306: v_mad_f32 v14, v14, v37, -v37
	if (ex) { precise float r0 = F(v14) * F(v37); precise float r1 = r0 + (-F(v37)); v14 = U(r1); }
	// 307: v_mul_f32_e32 v0, v20, v0
	if (ex) { float r0 = esc_fmul(F(v20), F(v0)); v0 = U(r0); }
	// 308: v_mac_f32_e32 v38, v1, v27
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 309: v_mad_f32 v19, v8, v8, v21
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v21); v19 = U(r1); }
	// 310: v_mad_f32 v20, -0.5, v4, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 311: v_mac_f32_e32 v31, v5, v27
	if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 312: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 313: v_mac_f32_e32 v36, v6, v27
	if (ex) { precise float r0 = F(v6) * F(v27); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 314: v_rsq_f32_e32 v11, v19
	if (ex) { v11 = U(inversesqrt(flush(F(v19)))); }
	// 316: v_mad_f32 v20, v3, vcc_hi, -v20
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 317: v_mac_f32_e32 v37, v14, v27
	if (ex) { precise float r0 = F(v14) * F(v27); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 318: v_mad_f32 v0, vcc_lo, v2, -v0
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 319: v_mul_f32_e32 v12, v11, v18
	if (ex) { float r0 = esc_fmul(F(v11), F(v18)); v12 = U(r0); }
	// 320: v_mul_f32_e32 v13, v11, v8
	if (ex) { float r0 = esc_fmul(F(v11), F(v8)); v13 = U(r0); }
	// 321: v_mul_f32_e32 v6, v11, v7
	if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v6 = U(r0); }
	// 322: v_mad_f32 v7, |v11|, |v7|, |v12|
	if (ex) { precise float r0 = abs(F(v11)) * abs(F(v7)); precise float r1 = r0 + abs(F(v12)); v7 = U(r1); }
	// 323: v_mac_f32_e64 v7, |v8|, |v11|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v11)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 324: v_rcp_f32_e32 v11, v7
	if (ex) { v11 = U((1.0 / flush(F(v7)))); }
	// 325: v_mul_f32_e32 v7, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v7 = U(r0); }
	// 326: v_mul_f32_e32 v8, v11, v12
	if (ex) { float r0 = esc_fmul(F(v11), F(v12)); v8 = U(r0); }
	// 327: v_mul_f32_e32 v11, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v11 = U(r0); }
	// 328: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 329: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 331: v_cmp_le_f32_e32 vcc, 0, v8
	// 332: v_add_f32_sdwa v6, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v6 = U(r0); }
	// 333: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 334: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 335: v_cmp_le_f32_e32 vcc, 0, v11
	// 336: v_cndmask_b32_sdwa v11, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v7))) : v7); }
	ex = m8; // 337: s_mov_b64 exec, s[8:9]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 338: s_bfm_b32 vcc_lo, 4, 20
	// 339: v_fma_f32 v8, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 340: v_log_f32_sdwa v13, |v36| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v36))))); }
	// 341: v_log_f32_sdwa v11, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v31))))); }
	// 342: v_max_f32_sdwa v7, 0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v24)), 0.0, 1.0); v7 = U(cl); }
	// 343: v_add_f32_sdwa v3, |v17|, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v17)), abs(F(v15))); v3 = U(r0); }
	// 344: v_mad_f32 v12, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 345: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 346: v_fma_f32 v8, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 347: v_mul_f32_e32 v5, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v5 = U(r0); }
	// 348: v_mul_f32_e32 v6, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v6 = U(r0); }
	// 349: v_cvt_u32_f32_e32 v11, v12
	if (ex) { v11 = cvt_u32(F(v12)); }
	// 350: v_exp_f32_e32 v12, v13
	if (ex) { v12 = U(exp2(flush(F(v13)))); }
	// 351: v_log_f32_sdwa v10, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v38))))); }
	// 352: v_mad_f32 v7, 0x41700000, v7, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 353: v_add_f32_sdwa v3, v3, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v3), abs(F(v16))); v3 = U(r0); }
	// 354: v_and_b32_e32 v11, 0xfff, v11
	if (ex) { v11 = (0x00000fffu & v11); }
	// 355: v_mad_f32 v8, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 356: v_mul_f32_e32 v4, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v4 = U(r0); }
	// 357: v_cvt_pk_u8_f32 v12, v5, 3, 0
	if (ex) { v12 = cvt_pk_u8(F(v5), 0x00000003u, 0x00000000u); }
	// 358: v_exp_f32_e32 v6, v6
	if (ex) { v6 = U(exp2(flush(F(v6)))); }
	// 359: v_mul_f32_e32 v10, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v10 = U(r0); }
	// 360: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 361: v_rcp_f32_e32 v3, v3
	if (ex) { v3 = U((1.0 / flush(F(v3)))); }
	// 362: v_lshlrev_b32_e32 v5, 12, v11
	if (ex) { v5 = (v11 << (0x0000000cu & 31u)); }
	// 363: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 364: v_max_f32_sdwa v11, 0, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v37)), 0.0, 1.0); v11 = U(cl); }
	// 365: v_cvt_pk_u8_f32 v4, v4, 2, v12
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, v12); }
	// 366: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 367: v_exp_f32_e32 v10, v10
	if (ex) { v10 = U(exp2(flush(F(v10)))); }
	// 368: v_lshl_or_b32 v7, v7, 4, 0x8001
	if (ex) { v7 = ((v7 << (0x00000004u & 31u)) | 0x00008001u); }
	// 369: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 370: v_mul_f32_e32 v2, v3, v16
	if (ex) { float r0 = esc_fmul(F(v3), F(v16)); v2 = U(r0); }
	// 371: v_and_or_b32 v5, 0xfff, v8, v5
	if (ex) { v5 = ((0x00000fffu & v8) | v5); }
	// 372: v_mul_f32_e32 v8, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v8 = U(r0); }
	// 373: v_cvt_pk_u8_f32 v11, v6, 1, v4
	if (ex) { v11 = cvt_pk_u8(F(v6), 0x00000001u, v4); }
	// 374: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 375: v_and_or_b32 v7, 0xff0080f1, v7, vcc_lo
	if (ex) { v7 = ((0xff0080f1u & v7) | s106); }
	// 376: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 377: v_mul_f32_e32 v6, v3, v17
	if (ex) { float r0 = esc_fmul(F(v3), F(v17)); v6 = U(r0); }
	// 378: v_cvt_pk_u8_f32 v4, v8, 3, v5
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v5); }
	// 379: v_cvt_pk_u8_f32 v5, v10, 0, v11
	if (ex) { v5 = cvt_pk_u8(F(v10), 0x00000000u, v11); }
	// 380: v_mul_f32_e32 v8, v3, v15
	if (ex) { float r0 = esc_fmul(F(v3), F(v15)); v8 = U(r0); }
	// 381: v_cvt_pk_u8_f32 v3, v9, 3, v7
	if (ex) { v3 = cvt_pk_u8(F(v9), 0x00000003u, v7); }
	// 382: v_mov_b32_e32 v7, v6
	if (ex) { v7 = v6; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 383: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v6)); // 385: v_cmp_le_f32_e32 vcc, 0, v6
	// 386: v_add_f32_sdwa v2, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v2 = U(r0); }
	// 387: v_cndmask_b32_sdwa v7, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v8)); // 388: v_cmp_le_f32_e32 vcc, 0, v8
	// 389: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 390: v_cndmask_b32_sdwa v8, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v2))) : v2); }
	ex = m8; // 391: s_mov_b64 exec, s[8:9]
	// 392: v_fma_f32 v2, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 393: v_fma_f32 v6, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 394: v_cvt_pkrtz_f16_f32_e32 v0, v0, v20
	if (ex) { v0 = pkrtz(F(v0), F(v20)); }
	// 395: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 396: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 397: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 398: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 399: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 400: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m48; // 401: s_mov_b64 exec, s[48:49]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 402: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 403: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 404: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 405: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 406: exp mrt4 v0, v0, off, off done compr
}
