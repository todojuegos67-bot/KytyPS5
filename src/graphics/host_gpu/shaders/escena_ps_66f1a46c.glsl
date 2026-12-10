// GENERADO por tools/rn/escena/gen.py desde 66f1a46c0bb360a0 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s60 = 0x3d4ccccdu; // 5: s_mov_b32 s60, 0x3d4ccccd
	// 10: s_load_dwordx2 s[54:55], s[46:47], 0x104
	s54 = ubo(0);
	s55 = ubo(1);
	// 11: s_load_dword vcc_hi, s[46:47], 0xf8
	s107 = ubo(2);
	// 12: s_load_dwordx2 s[56:57], s[46:47], 0x1e0
	s56 = ubo(3);
	s57 = ubo(4);
	// 15: s_load_dwordx2 s[2:3], s[46:47], 0xc8
	s2 = ubo(5);
	s3 = ubo(6);
	// 16: s_load_dwordx2 s[52:53], s[46:47], 0x168
	s52 = ubo(7);
	s53 = ubo(8);
	// 17: s_load_dword s0, s[46:47], 0x88
	s0 = ubo(9);
	// 18: s_load_dword s1, s[46:47], 0x78
	s1 = ubo(10);
	// 19: s_load_dword s58, s[46:47], 0x38
	s58 = ubo(11);
	// 20: s_load_dword s59, s[46:47], 0x130
	s59 = ubo(12);
	m44 = ex; // 21: s_mov_b64 s[44:45], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	// 24: s_load_dword vcc_lo, s[48:49], 0x6b4
	s106 = ubo(13);
	if (ex) v31 = imov(1, 2, 2); // 25: v_interp_mov_f32_e32 v31, p0, attr1.z
	if (ex) v33 = imov(1, 2, 0); // 26: v_interp_mov_f32_e32 v33, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 27: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v10 = imov(1, 3, 0); // 28: v_interp_mov_f32_e32 v10, p10, attr1.w
	if (ex) v32 = imov(1, 2, 1); // 29: v_interp_mov_f32_e32 v32, p20, attr1.z
	if (ex) v8 = imov(1, 3, 1); // 30: v_interp_mov_f32_e32 v8, p20, attr1.w
	// 31: v_fma_mix_f32 v7, 1.0, v33, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v31 >> 16u)))); v7 = U(r0); }
	if (ex) v6 = imov(3, 0, 1); // 32: v_interp_mov_f32_e32 v6, p20, attr3.x
	// 33: v_fma_mix_f32 v9, 1.0, v10, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v4))); v9 = U(r0); }
	// 34: v_fma_mix_f32 v5, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v5 = U(r0); }
	if (ex) v14 = imov(3, 1, 1); // 35: v_interp_mov_f32_e32 v14, p20, attr3.y
	// 36: v_fma_mix_f32 v18, v0, v7, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v31 >> 16u))); v18 = U(r0); }
	if (ex) v7 = imov(3, 0, 2); // 37: v_interp_mov_f32_e32 v7, p0, attr3.x
	// 38: v_fma_mix_f32 v19, v0, v9, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v4)); v19 = U(r0); }
	if (ex) v9 = imov(3, 0, 0); // 39: v_interp_mov_f32_e32 v9, p10, attr3.x
	// 40: v_fma_mix_f32 v12, 1.0, v10, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v4 >> 16u)))); v12 = U(r0); }
	// 41: v_fma_mix_f32 v10, 1.0, v8, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v4))); v10 = U(r0); }
	// 42: v_mac_f32_e32 v18, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v5 = imov(3, 1, 2); // 43: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 44: v_fma_mix_f32 v8, 1.0, v8, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v4 >> 16u)))); v8 = U(r0); }
	// 45: v_fma_mix_f32 v13, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v13 = U(r0); }
	// 46: v_mac_f32_e32 v19, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 47: v_fma_mix_f32 v20, v0, v12, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v4 >> 16u))); v20 = U(r0); }
	if (ex) v4 = imov(3, 1, 0); // 48: v_interp_mov_f32_e32 v4, p10, attr3.y
	// 49: v_fma_mix_f32 v12, 1.0, v6, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v7))); v12 = U(r0); }
	// 50: v_fma_mix_f32 v6, 1.0, v6, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v7 >> 16u)))); v6 = U(r0); }
	// 51: v_fma_mix_f32 v23, 1.0, v14, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v5))); v23 = U(r0); }
	// 52: v_fma_mix_f32 v21, v0, v13, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v7)); v21 = U(r0); }
	// 53: v_fma_mix_f32 v17, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v17 = U(r0); }
	// 54: v_fma_mix_f32 v13, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v13 = U(r0); }
	if (ex) v4 = imov(2, 0, 2); // 55: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 56: v_mac_f32_e32 v20, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 57: v_fma_mix_f32 v8, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 58: image_sample v[9:11], v[18:19], s[4:11], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v18), F(v19))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 59: v_fma_mix_f32 v26, v0, v17, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v5)); v26 = U(r0); }
	// 60: v_fma_mix_f32 v24, v0, v13, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v5 >> 16u))); v24 = U(r0); }
	// 61: v_fma_mix_f32 v17, 1.0, v14, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v5 >> 16u)))); v17 = U(r0); }
	if (ex) v5 = imov(3, 2, 2); // 62: v_interp_mov_f32_e32 v5, p0, attr3.z
	if (ex) v14 = imov(3, 2, 0); // 63: v_interp_mov_f32_e32 v14, p10, attr3.z
	// 64: v_fma_mix_f32 v22, v0, v8, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v7 >> 16u))); v22 = U(r0); }
	if (ex) v7 = imov(3, 2, 1); // 65: v_interp_mov_f32_e32 v7, p20, attr3.z
	// 66: v_mac_f32_e32 v26, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 67: v_mac_f32_e32 v21, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 68: v_fma_mix_f32 v8, 1.0, v14, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v5 >> 16u)))); v8 = U(r0); }
	// 69: v_fma_mix_f32 v12, 1.0, v14, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v5))); v12 = U(r0); }
	// 70: v_fma_mix_f32 v23, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v23 = U(r0); }
	// 71: v_mac_f32_e32 v22, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 72: v_fma_mix_f32 v6, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v6 = U(r0); }
	// 73: v_mac_f32_e32 v24, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 74: v_fma_mix_f32 v27, v0, v12, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v5)); v27 = U(r0); }
	// 75: image_sample v[12:14], v[18:19], s[28:35], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v18), F(v19))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 76: v_mul_f32_e32 v25, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v25 = U(r0); }
	// 77: v_rcp_f32_e32 v15, vcc_hi
	if (ex) { v15 = U((1.0 / flush(F(s107)))); }
	// 78: s_load_dword vcc_hi, s[46:47], 0x1cc
	s107 = ubo(14);
	// 79: v_mac_f32_e32 v27, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 80: v_rcp_f32_e32 v16, s1
	if (ex) { v16 = U((1.0 / flush(F(s1)))); }
	// 82: v_max_f32_sdwa v36, 0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v36 = U(fmax_e(F(0x00000000u), F(s106))); }
	// 83: s_load_dword vcc_lo, s[46:47], 0xb8
	s106 = ubo(15);
	// 84: v_mul_f32_e32 v17, v20, v24
	if (ex) { float r0 = esc_fmul(F(v20), F(v24)); v17 = U(r0); }
	// 85: v_mac_f32_e64 v25, -v20, v27
	if (ex) { precise float r0 = (-F(v20)) * F(v27); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 87: v_rcp_f32_e32 v47, vcc_lo
	if (ex) { v47 = U((1.0 / flush(F(s106)))); }
	// 88: s_load_dword vcc_lo, s[46:47], 0x158
	s106 = ubo(16);
	// 89: v_fma_mix_f32 v23, v0, v8, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v5 >> 16u))); v23 = U(r0); }
	// 90: v_cvt_f32_i32_e32 v8, v4
	if (ex) { v8 = U(float(int(v4))); }
	// 92: v_rcp_f32_e32 v50, vcc_lo
	if (ex) { v50 = U((1.0 / flush(F(s106)))); }
	// 93: v_mac_f32_e64 v17, -v21, v26
	if (ex) { precise float r0 = (-F(v21)) * F(v26); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 94: v_mov_b32_e32 v38, 0x3f4ccccd
	if (ex) { v38 = 0x3f4ccccdu; }
	// 95: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 96: v_mul_f32_e32 v28, v8, v25
	if (ex) { float r0 = esc_fmul(F(v8), F(v25)); v28 = U(r0); }
	// 97: v_mul_f32_e32 v25, v21, v27
	if (ex) { float r0 = esc_fmul(F(v21), F(v27)); v25 = U(r0); }
	// 98: v_mul_f32_e32 v29, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v29 = U(r0); }
	// 99: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 100: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 101: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 102: v_mac_f32_e64 v25, -v22, v24
	if (ex) { precise float r0 = (-F(v22)) * F(v24); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 103: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 104: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 105: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 106: v_mac_f32_e32 v23, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 107: image_sample v[4:7], v[18:19], s[20:27], s[36:39] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v18), F(v19))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 108: v_mul_f32_e32 v30, v8, v25
	if (ex) { float r0 = esc_fmul(F(v8), F(v25)); v30 = U(r0); }
	// 109: v_max_f32_sdwa v8, s60, s54 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = U(fmax_e(F(s60), F(s54))); }
	// 110: v_max_f32_sdwa v25, s60, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = U(fmax_e(F(s60), F(s2))); }
	m62 = ex; // 111: s_mov_b64 s[62:63], exec
	// 112: v_rcp_f32_e32 v49, v8
	if (ex) { v49 = U((1.0 / flush(F(v8)))); }
	// 113: v_rcp_f32_e32 v8, vcc_hi
	if (ex) { v8 = U((1.0 / flush(F(s107)))); }
	// 115: v_mad_f32 v51, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 116: v_mad_f32 v43, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	m106 = ex && !(F(s59) <= F(s58)); // 117: v_cmp_nle_f32_sdwa vcc, s59, s58 src0_sel:DWORD src1_sel:DWORD
	// 118: v_rcp_f32_e32 v48, v25
	if (ex) { v48 = U((1.0 / flush(F(v25)))); }
	// 119: v_mul_f32_sdwa v8, s56, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s56), F(v8)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 120: v_max_f32_sdwa v25, s60, s52 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = U(fmax_e(F(s60), F(s52))); }
	// 121: v_cndmask_b32_sdwa v35, 0, s59, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v35 = (m106 ? s59 : 0x00000000u); }
	// 122: v_mul_f32_e32 v34, s57, v8
	if (ex) { float r0 = esc_fmul(F(s57), F(v8)); v34 = U(r0); }
	// 123: image_sample v[8:10], v[18:19], s[12:19], s[40:43] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v18), F(v19))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[3]); } }
	// 124: v_rcp_f32_e32 v37, v25
	if (ex) { v37 = U((1.0 / flush(F(v25)))); }
	m106 = ex && !(F(v34) <= F(s58)); // 125: v_cmp_nle_f32_sdwa vcc, v34, s58 src0_sel:DWORD src1_sel:DWORD
	// 126: v_cndmask_b32_e32 v25, 0, v34, vcc
	if (ex) { v25 = (m106 ? v34 : 0x00000000u); }
	// 128: v_mad_f32 v6, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 129: v_mad_f32 v5, 2.0, s55, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s55); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 130: v_mad_f32 v7, 2.0, s53, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s53); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 131: v_mad_f32 v4, 2.0, s0, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s0); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 132: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 133: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 134: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 135: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 136: v_mul_f32_sdwa v6, v47, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v47), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 137: v_mul_f32_sdwa v5, v15, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v15), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 138: v_mul_f32_sdwa v7, v50, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v50), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 139: v_mul_f32_sdwa v15, v16, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v16), F(v4)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 140: v_mul_f32_e32 v16, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v16 = U(r0); }
	// 141: v_add_f32_e32 v4, s2, v6
	if (ex) { float r0 = esc_fadd(F(s2), F(v6)); v4 = U(r0); }
	// 142: v_add_f32_e32 v5, s54, v5
	if (ex) { float r0 = esc_fadd(F(s54), F(v5)); v5 = U(r0); }
	// 143: v_add_f32_e32 v6, s52, v7
	if (ex) { float r0 = esc_fadd(F(s52), F(v7)); v6 = U(r0); }
	// 144: v_mul_f32_e32 v15, v36, v15
	if (ex) { float r0 = esc_fmul(F(v36), F(v15)); v15 = U(r0); }
	// 145: v_mac_f32_e32 v16, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 146: v_add_f32_sdwa v7, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 147: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 148: v_add_f32_sdwa v4, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	m106 = ex && !(F(v15) <= F(s58)); // 149: v_cmp_nle_f32_sdwa vcc, v15, s58 src0_sel:DWORD src1_sel:DWORD
	// 150: v_sub_f32_e32 v16, 1.0, v16
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v16)); v16 = U(r0); }
	// 151: v_mul_f32_e32 v7, v48, v7
	if (ex) { float r0 = esc_fmul(F(v48), F(v7)); v7 = U(r0); }
	// 152: v_mul_f32_e32 v5, v49, v5
	if (ex) { float r0 = esc_fmul(F(v49), F(v5)); v5 = U(r0); }
	// 153: v_mul_f32_e32 v37, v37, v4
	if (ex) { float r0 = esc_fmul(F(v37), F(v4)); v37 = U(r0); }
	// 154: v_cndmask_b32_e32 v47, 0, v15, vcc
	if (ex) { v47 = (m106 ? v15 : 0x00000000u); }
	// 155: v_max_f32_e32 v16, 0, v16
	if (ex) { v16 = U(fmax_e(F(0x00000000u), F(v16))); }
	m106 = ex && !(F(v7) <= F(s58)); // 156: v_cmp_nle_f32_sdwa vcc, v7, s58 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v5) <= F(s58)); // 157: v_cmp_nle_f32_sdwa s[0:1], v5, s58 src0_sel:DWORD src1_sel:DWORD
	m2 = ex && !(F(v37) <= F(s58)); // 158: v_cmp_nle_f32_sdwa s[2:3], v37, s58 src0_sel:DWORD src1_sel:DWORD
	// 159: v_sqrt_f32_e32 v48, v16
	if (ex) { v48 = U(sqrt(flush(F(v16)))); }
	// 160: v_cndmask_b32_e32 v6, 0, v7, vcc
	if (ex) { v6 = (m106 ? v7 : 0x00000000u); }
	// 161: v_cndmask_b32_e64 v4, 0, v5, s[0:1]
	if (ex) { v4 = (m0 ? v5 : 0x00000000u); }
	// 162: v_cndmask_b32_e64 v36, 0, v37, s[2:3]
	if (ex) { v36 = (m2 ? v37 : 0x00000000u); }
	ex = ex && (F(s58) < F(v15)); // 163: v_cmpx_lt_f32_e32 s58, v15
	// 165: s_load_dwordx4 s[8:11], s[46:47], 0x60
	s8 = ubo(17);
	s9 = ubo(18);
	s10 = ubo(19);
	// 166: s_load_dword vcc_lo, s[46:47], 0x7c
	s106 = ubo(20);
	// 169: image_sample v[15:17], v[18:19], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v18), F(v19))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 170: v_mov_b32_e32 v38, vcc_lo
	if (ex) { v38 = s106; }
	// 171: v_mov_b32_e32 v41, s8
	if (ex) { v41 = s8; }
	// 172: v_mov_b32_e32 v40, s9
	if (ex) { v40 = s9; }
	// 173: v_mov_b32_e32 v39, s10
	if (ex) { v39 = s10; }
	// 175: v_mad_f32 v44, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 176: v_mad_f32 v45, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 177: v_mul_f32_e32 v15, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v15 = U(r0); }
	// 178: v_mac_f32_e32 v15, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 179: v_sub_f32_e32 v15, 1.0, v15
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v15)); v15 = U(r0); }
	// 180: v_max_f32_e32 v15, 0, v15
	if (ex) { v15 = U(fmax_e(F(0x00000000u), F(v15))); }
	// 181: v_sqrt_f32_e32 v46, v15
	if (ex) { v46 = U(sqrt(flush(F(v15)))); }
	ex = m62; // 182: s_mov_b64 exec, s[62:63]
	// 183: v_sub_f32_e32 v15, v44, v51
	if (ex) { float r0 = esc_fsub(F(v44), F(v51)); v15 = U(r0); }
	// 184: v_sub_f32_e32 v44, v45, v43
	if (ex) { float r0 = esc_fsub(F(v45), F(v43)); v44 = U(r0); }
	// 185: v_sub_f32_e32 v45, v46, v48
	if (ex) { float r0 = esc_fsub(F(v46), F(v48)); v45 = U(r0); }
	// 186: v_sub_f32_e32 v46, v41, v12
	if (ex) { float r0 = esc_fsub(F(v41), F(v12)); v46 = U(r0); }
	// 187: v_sub_f32_e32 v16, v40, v13
	if (ex) { float r0 = esc_fsub(F(v40), F(v13)); v16 = U(r0); }
	// 188: v_mac_f32_e32 v51, v15, v47
	if (ex) { precise float r0 = F(v15) * F(v47); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 189: v_mad_f32 v40, v47, v44, v43
	if (ex) { precise float r0 = F(v47) * F(v44); precise float r1 = r0 + F(v43); v40 = U(r1); }
	// 190: v_mac_f32_e32 v48, v45, v47
	if (ex) { precise float r0 = F(v45) * F(v47); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 191: v_sub_f32_e32 v43, v39, v14
	if (ex) { float r0 = esc_fsub(F(v39), F(v14)); v43 = U(r0); }
	// 192: v_sub_f32_e32 v42, v17, v11
	if (ex) { float r0 = esc_fsub(F(v17), F(v11)); v42 = U(r0); }
	// 193: v_mul_f32_e32 v15, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v15 = U(r0); }
	// 195: v_sub_f32_e32 v38, v38, v8
	if (ex) { float r0 = esc_fsub(F(v38), F(v8)); v38 = U(r0); }
	// 196: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 197: v_mad_f32 v17, v47, v43, v14
	if (ex) { precise float r0 = F(v47) * F(v43); precise float r1 = r0 + F(v14); v17 = U(r1); }
	// 198: v_mad_f32 v49, v47, v42, v11
	if (ex) { precise float r0 = F(v47) * F(v42); precise float r1 = r0 + F(v11); v49 = U(r1); }
	// 199: v_mac_f32_e32 v15, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 200: v_mad_f32 v11, -v10, v47, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v47); precise float r1 = r0 + F(v10); v11 = U(r1); }
	// 201: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 202: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 203: v_mac_f32_e32 v12, v46, v47
	if (ex) { precise float r0 = F(v46) * F(v47); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 204: v_mac_f32_e32 v15, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 205: v_mac_f32_e32 v13, v16, v47
	if (ex) { precise float r0 = F(v16) * F(v47); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 206: v_mac_f32_e32 v8, v38, v47
	if (ex) { precise float r0 = F(v38) * F(v47); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 207: v_mov_b32_e32 v38, 0x3f4ccccd
	if (ex) { v38 = 0x3f4ccccdu; }
	// 208: v_rsq_f32_e32 v44, v15
	if (ex) { v44 = U(inversesqrt(flush(F(v15)))); }
	// 209: v_mul_f32_e32 v47, v44, v51
	if (ex) { float r0 = esc_fmul(F(v44), F(v51)); v47 = U(r0); }
	// 210: v_mul_f32_e32 v10, v44, v48
	if (ex) { float r0 = esc_fmul(F(v44), F(v48)); v10 = U(r0); }
	// 211: v_mul_f32_e32 v48, v44, v40
	if (ex) { float r0 = esc_fmul(F(v44), F(v40)); v48 = U(r0); }
	ex = ex && (F(s58) < F(v7)); // 212: v_cmpx_lt_f32_e32 s58, v7
	// 214: s_load_dword vcc_lo, s[46:47], 0xbc
	s106 = ubo(21);
	// 215: s_load_dwordx4 s[0:3], s[46:47], 0xa0
	s0 = ubo(22);
	s1 = ubo(23);
	s2 = ubo(24);
	// 217: v_mov_b32_e32 v38, vcc_lo
	if (ex) { v38 = s106; }
	// 218: v_mov_b32_e32 v43, s0
	if (ex) { v43 = s0; }
	// 219: v_mov_b32_e32 v42, s1
	if (ex) { v42 = s1; }
	// 220: v_mov_b32_e32 v39, s2
	if (ex) { v39 = s2; }
	ex = m62; // 221: s_mov_b64 exec, s[62:63]
	m106 = m62; // 222: s_mov_b64 vcc, s[62:63]
	// 223: v_sub_f32_e32 v40, v43, v12
	if (ex) { float r0 = esc_fsub(F(v43), F(v12)); v40 = U(r0); }
	// 224: v_sub_f32_e32 v41, v42, v13
	if (ex) { float r0 = esc_fsub(F(v42), F(v13)); v41 = U(r0); }
	// 225: v_sub_f32_e32 v39, v39, v17
	if (ex) { float r0 = esc_fsub(F(v39), F(v17)); v39 = U(r0); }
	// 226: v_sub_f32_e32 v38, v38, v8
	if (ex) { float r0 = esc_fsub(F(v38), F(v8)); v38 = U(r0); }
	// 227: v_mad_f32 v15, -v11, v6, v11
	if (ex) { precise float r0 = (-F(v11)) * F(v6); precise float r1 = r0 + F(v11); v15 = U(r1); }
	// 228: v_mad_f32 v42, v6, v40, v12
	if (ex) { precise float r0 = F(v6) * F(v40); precise float r1 = r0 + F(v12); v42 = U(r1); }
	// 229: v_mad_f32 v43, v6, v41, v13
	if (ex) { precise float r0 = F(v6) * F(v41); precise float r1 = r0 + F(v13); v43 = U(r1); }
	// 230: v_mad_f32 v14, v6, v39, v17
	if (ex) { precise float r0 = F(v6) * F(v39); precise float r1 = r0 + F(v17); v14 = U(r1); }
	// 231: v_mad_f32 v40, v6, v38, v8
	if (ex) { precise float r0 = F(v6) * F(v38); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 232: v_mov_b32_e32 v17, 1.0
	if (ex) { v17 = 0x3f800000u; }
	// 233: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 234: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	ex = ex && (F(s58) < F(v5)); // 235: v_cmpx_lt_f32_e32 s58, v5
	// 237: s_load_dwordx4 s[0:3], s[46:47], 0xe0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 239: v_mov_b32_e32 v17, s0
	if (ex) { v17 = s0; }
	// 240: v_mov_b32_e32 v38, s1
	if (ex) { v38 = s1; }
	// 241: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m106; // 242: s_mov_b64 exec, vcc
	// 243: s_load_dword s21, s[48:49], 0x300
	s21 = ubo(28);
	// 244: v_sub_f32_e32 v17, v17, v42
	if (ex) { float r0 = esc_fsub(F(v17), F(v42)); v17 = U(r0); }
	// 245: v_sub_f32_e32 v38, v38, v43
	if (ex) { float r0 = esc_fsub(F(v38), F(v43)); v38 = U(r0); }
	// 246: v_sub_f32_e32 v8, v8, v14
	if (ex) { float r0 = esc_fsub(F(v8), F(v14)); v8 = U(r0); }
	// 247: v_sub_f32_e32 v5, 0x3f4ccccd, v40
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v40)); v5 = U(r0); }
	m106 = ex && (F(s59) > F(s58)); // 248: v_cmp_gt_f32_sdwa vcc, s59, s58 src0_sel:DWORD src1_sel:DWORD
	// 249: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 250: v_mac_f32_e32 v42, v17, v4
	if (ex) { precise float r0 = F(v17) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 251: v_mac_f32_e32 v43, v38, v4
	if (ex) { precise float r0 = F(v38) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 252: v_mac_f32_e32 v14, v8, v4
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 253: v_mac_f32_e32 v40, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 254: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 255: v_mac_f32_e64 v15, v4, -v15
	if (ex) { precise float r0 = F(v4) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 256: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 257: s_load_dword s20, s[48:49], 0x970
	s20 = ubo(29);
	bool c257 = m106; // 258: s_cbranch_vccz 26 (uniforme: vcc de dos escalares)
	if (c257) {
		// 259: s_load_dwordx2 vcc, s[46:47], 0x128
		s106 = ubo(30);
		s107 = ubo(31);
		// 262: s_load_dword s22, s[46:47], 0x120
		s22 = ubo(32);
		// 264: v_mad_f32 v7, s21, vcc_lo, v18
		if (ex) { precise float r0 = F(s21) * F(s106); precise float r1 = r0 + F(v18); v7 = U(r1); }
		// 265: v_mad_f32 v8, s21, vcc_hi, v19
		if (ex) { precise float r0 = F(s21) * F(s107); precise float r1 = r0 + F(v19); v8 = U(r1); }
		// 266: image_sample v[4:6], v[18:19], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v18), F(v19))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 267: v_mul_f32_sdwa v11, s20, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s20), F(s22)); v11 = U(r0); }
		// 268: image_sample v7, v[7:8], s[8:15], s[16:19] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 270: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 272: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 273: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 274: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 275: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 276: v_mul_f32_e32 v44, v7, v35
	if (ex) { float r0 = esc_fmul(F(v7), F(v35)); v44 = U(r0); }
	// 277: v_mul_f32_e32 v45, v5, v35
	if (ex) { float r0 = esc_fmul(F(v5), F(v35)); v45 = U(r0); }
	// 278: v_mul_f32_e32 v46, v4, v35
	if (ex) { float r0 = esc_fmul(F(v4), F(v35)); v46 = U(r0); }
	// 279: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 280: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 281: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 282: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 283: s_mov_b64 s[4:5], exec
	ex = ex && (F(s58) < F(v37)); // 284: v_cmpx_lt_f32_e32 s58, v37
	// 286: s_load_dword vcc_lo, s[46:47], 0x15c
	s106 = ubo(33);
	// 287: s_load_dwordx4 s[0:3], s[46:47], 0x140
	s0 = ubo(34);
	s1 = ubo(35);
	s2 = ubo(36);
	// 289: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 290: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 291: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 292: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 293: s_mov_b64 exec, s[4:5]
	s9 = 0x3f800000u; // 294: s_mov_b32 s9, 1.0
	// 295: v_mac_f32_e64 v47, v36, -v47
	if (ex) { precise float r0 = F(v36) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 296: v_add_f32_e32 v11, v36, v10
	if (ex) { float r0 = esc_fadd(F(v36), F(v10)); v11 = U(r0); }
	// 297: v_mac_f32_e64 v48, v36, -v48
	if (ex) { precise float r0 = F(v36) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 298: v_sub_f32_e32 v6, v6, v42
	if (ex) { float r0 = esc_fsub(F(v6), F(v42)); v6 = U(r0); }
	// 299: v_sub_f32_e32 v7, v7, v43
	if (ex) { float r0 = esc_fsub(F(v7), F(v43)); v7 = U(r0); }
	// 300: v_mul_f32_e32 v12, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v12 = U(r0); }
	// 301: v_mac_f32_e64 v11, v36, -v10
	if (ex) { precise float r0 = F(v36) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 302: v_sub_f32_e32 v5, v5, v14
	if (ex) { float r0 = esc_fsub(F(v5), F(v14)); v5 = U(r0); }
	// 303: v_sub_f32_e32 v4, v4, v40
	if (ex) { float r0 = esc_fsub(F(v4), F(v40)); v4 = U(r0); }
	m106 = ex && (F(s58) < F(v34)); // 304: v_cmp_lt_f32_e32 vcc, s58, v34
	// 305: v_mac_f32_e32 v12, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 306: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 307: v_mac_f32_e32 v42, v6, v36
	if (ex) { precise float r0 = F(v6) * F(v36); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 308: v_mac_f32_e32 v43, v7, v36
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 309: v_mac_f32_e32 v14, v5, v36
	if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 310: v_mac_f32_e32 v12, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 311: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 312: v_mac_f32_e32 v40, v4, v36
	if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 313: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 314: v_mac_f32_e64 v15, v36, -v15
	if (ex) { precise float r0 = F(v36) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 315: v_rsq_f32_e32 v17, v12
	if (ex) { v17 = U(inversesqrt(flush(F(v12)))); }
	// 316: v_mac_f32_e64 v49, v36, -v49
	if (ex) { precise float r0 = F(v36) * (-F(v49)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 317: v_mul_f32_e32 v34, v17, v47
	if (ex) { float r0 = esc_fmul(F(v17), F(v47)); v34 = U(r0); }
	// 318: v_mul_f32_e32 v16, v17, v11
	if (ex) { float r0 = esc_fmul(F(v17), F(v11)); v16 = U(r0); }
	// 319: v_mul_f32_e32 v17, v17, v48
	if (ex) { float r0 = esc_fmul(F(v17), F(v48)); v17 = U(r0); }
	bool c319 = subgroupAny(m106); // 320: s_cbranch_vccz 139 (por carril: de la ola, como el emulador)
	if (c319) {
		if (ex) v35 = imov(1, 1, 2); // 321: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 322: s_load_dwordx2 vcc, s[46:47], 0x1d0
		s106 = ubo(37);
		s107 = ubo(38);
		// 324: s_load_dword s8, s[48:49], 0x2d8
		s8 = ubo(39);
		// 325: s_load_dwordx2 s[10:11], s[46:47], 0x1b0
		s10 = ubo(40);
		s11 = ubo(41);
		// 326: s_load_dwordx2 s[12:13], s[46:47], 0x1a0
		s12 = ubo(42);
		s13 = ubo(43);
		// 327: s_load_dwordx4 s[16:19], s[46:47], 0x190
		s16 = ubo(44);
		s17 = ubo(45);
		s18 = ubo(46);
		// 328: s_load_dword s9, s[46:47], 0x1c0
		s9 = ubo(47);
		// 330: v_mad_f32 v4, s21, vcc_lo, v18
		if (ex) { precise float r0 = F(s21) * F(s106); precise float r1 = r0 + F(v18); v4 = U(r1); }
		// 331: v_mad_f32 v5, s21, vcc_hi, v19
		if (ex) { precise float r0 = F(s21) * F(s107); precise float r1 = r0 + F(v19); v5 = U(r1); }
		// 332: v_fma_mix_f32 v18, 1.0, v33, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v31))); v18 = U(r0); }
		if (ex) v19 = imov(1, 1, 0); // 333: v_interp_mov_f32_e32 v19, p10, attr1.y
		if (ex) v33 = imov(1, 1, 1); // 334: v_interp_mov_f32_e32 v33, p20, attr1.y
		// 335: s_load_dwordx2 vcc, s[48:49], 0x2d0
		s106 = ubo(48);
		s107 = ubo(49);
		// 336: image_sample v[4:5], v[4:5], s[0:7], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 337: v_fma_mix_f32 v18, v0, v18, v31 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v31)); v18 = U(r0); }
		// 338: v_fma_mix_f32 v31, 1.0, v32, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v31 = U(r0); }
		// 339: v_fma_mix_f32 v36, 1.0, v19, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v35))); v36 = U(r0); }
		// 340: v_fma_mix_f32 v37, 1.0, v19, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v35 >> 16u)))); v37 = U(r0); }
		// 341: v_fma_mix_f32 v19, 1.0, v33, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v35))); v19 = U(r0); }
		// 342: v_fma_mix_f32 v33, 1.0, v33, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v35 >> 16u)))); v33 = U(r0); }
		// 343: v_mac_f32_e32 v18, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
		// 344: v_fma_mix_f32 v11, v0, v36, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v35)); v11 = U(r0); }
		// 345: v_fma_mix_f32 v12, v0, v37, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v35 >> 16u))); v12 = U(r0); }
		// 346: v_mul_f32_e32 v37, s10, v16
		if (ex) { float r0 = esc_fmul(F(s10), F(v16)); v37 = U(r0); }
		// 347: v_add_f32_e32 v18, s8, v18
		if (ex) { float r0 = esc_fadd(F(s8), F(v18)); v18 = U(r0); }
		// 348: v_mac_f32_e32 v11, v19, v1
		if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 349: v_mac_f32_e32 v12, v33, v1
		if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 350: v_sub_f32_e32 v38, s8, v18
		if (ex) { float r0 = esc_fsub(F(s8), F(v18)); v38 = U(r0); }
		// 352: v_add_f32_e32 v19, vcc_lo, v11
		if (ex) { float r0 = esc_fadd(F(s106), F(v11)); v19 = U(r0); }
		// 353: v_add_f32_e32 v31, vcc_hi, v12
		if (ex) { float r0 = esc_fadd(F(s107), F(v12)); v31 = U(r0); }
		// 354: v_mul_f32_sdwa v18, s20, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s20), F(s18)); v18 = U(r0); }
		// 355: v_sub_f32_e32 v33, vcc_lo, v19
		if (ex) { float r0 = esc_fsub(F(s106), F(v19)); v33 = U(r0); }
		// 356: v_sub_f32_e32 v35, vcc_hi, v31
		if (ex) { float r0 = esc_fsub(F(s107), F(v31)); v35 = U(r0); }
		// 357: s_load_dword vcc_lo, s[46:47], 0x1a8
		s106 = ubo(50);
		// 358: v_mul_f32_sdwa v31, s20, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s20), F(s16)); v31 = U(r0); }
		// 360: v_sub_f32_sdwa v32, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v32 = U(r0); }
		// 361: v_mul_f32_e32 v36, v33, v33
		if (ex) { float r0 = esc_fmul(F(v33), F(v33)); v36 = U(r0); }
		// 362: v_mul_f32_sdwa v19, s20, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s20), F(s17)); v19 = U(r0); }
		// 363: v_rcp_f32_e32 v32, v32
		if (ex) { v32 = U((1.0 / flush(F(v32)))); }
		// 364: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 365: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 366: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 367: v_mul_f32_e32 v36, v39, v33
		if (ex) { float r0 = esc_fmul(F(v39), F(v33)); v36 = U(r0); }
		// 368: v_mul_f32_e32 v33, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v33 = U(r0); }
		// 369: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 371: v_mad_f32 v38, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 372: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 373: v_mul_f32_e32 v4, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v4 = U(r0); }
		// 374: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 375: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 376: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 377: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 378: v_mul_f32_e32 v11, v4, v34
		if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v11 = U(r0); }
		// 379: v_mul_f32_e32 v12, v4, v17
		if (ex) { float r0 = esc_fmul(F(v4), F(v17)); v12 = U(r0); }
		// 380: v_madak_f32 v4, v4, v16, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 381: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 382: v_mac_f32_e32 v12, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 383: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 384: v_mac_f32_e32 v37, v12, v12
		if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 385: v_mac_f32_e32 v37, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 386: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 387: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 388: v_mad_f32 v4, v4, v37, -1.0
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 389: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 390: v_mul_f32_e32 v5, v39, v12
		if (ex) { float r0 = esc_fmul(F(v39), F(v12)); v5 = U(r0); }
		// 391: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 392: v_mul_f32_e32 v39, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v39 = U(r0); }
		// 393: v_mul_f32_e32 v38, v24, v37
		if (ex) { float r0 = esc_fmul(F(v24), F(v37)); v38 = U(r0); }
		// 394: v_mul_f32_e32 v11, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v11 = U(r0); }
		// 395: v_mad_f32 v12, v30, v5, v39
		if (ex) { precise float r0 = F(v30) * F(v5); precise float r1 = r0 + F(v39); v12 = U(r1); }
		// 396: v_mad_f32 v13, v28, v5, v38
		if (ex) { precise float r0 = F(v28) * F(v5); precise float r1 = r0 + F(v38); v13 = U(r1); }
		// 397: v_mac_f32_e32 v11, v5, v29
		if (ex) { precise float r0 = F(v5) * F(v29); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 398: v_mac_f32_e32 v12, v4, v20
		if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 399: v_mac_f32_e32 v13, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 400: v_mac_f32_e32 v11, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 401: v_mul_f32_e32 v4, v12, v12
		if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v4 = U(r0); }
		// 402: v_mul_f32_e32 v5, v12, v36
		if (ex) { float r0 = esc_fmul(F(v12), F(v36)); v5 = U(r0); }
		// 403: v_mac_f32_e32 v4, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 404: v_mac_f32_e32 v5, v33, v13
		if (ex) { precise float r0 = F(v33) * F(v13); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 405: v_mad_f32 v33, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v33 = U(r1); }
		// 406: v_mad_f32 v4, v11, v35, v5
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 407: v_rsq_f32_e32 v5, v33
		if (ex) { v5 = U(inversesqrt(flush(F(v33)))); }
		// 408: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 409: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 410: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 411: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 412: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 413: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 414: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 415: v_mul_f32_sdwa v5, v32, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 416: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 417: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 418: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 419: v_mul_f32_e32 v4, v31, v5
		if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v4 = U(r0); }
		// 420: v_mul_f32_e32 v35, v19, v5
		if (ex) { float r0 = esc_fmul(F(v19), F(v5)); v35 = U(r0); }
		// 421: v_mul_f32_e32 v5, v18, v5
		if (ex) { float r0 = esc_fmul(F(v18), F(v5)); v5 = U(r0); }
	}
	// 422: v_mul_f32_e32 v18, v26, v34
	if (ex) { float r0 = esc_fmul(F(v26), F(v34)); v18 = U(r0); }
	// 423: v_mul_f32_e32 v26, v24, v34
	if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v26 = U(r0); }
	// 424: v_mul_f32_e32 v27, v27, v34
	if (ex) { float r0 = esc_fmul(F(v27), F(v34)); v27 = U(r0); }
	// 425: v_interp_p1_f32_e32 v24, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 426: v_interp_p1_f32_e32 v19, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 427: v_mac_f32_e32 v18, v17, v30
	if (ex) { precise float r0 = F(v17) * F(v30); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 428: v_mad_f32 v28, v28, v17, v26
	if (ex) { precise float r0 = F(v28) * F(v17); precise float r1 = r0 + F(v26); v28 = U(r1); }
	// 429: v_mac_f32_e32 v27, v17, v29
	if (ex) { precise float r0 = F(v17) * F(v29); precise float r1 = r0 + F(v27); v27 = U(r1); }
	if (ex) v24 = iattr(0, 2); // 430: v_interp_p2_f32_e32 v24, v1, attr0.z
	// 431: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 432: v_mac_f32_e32 v18, v16, v20
	if (ex) { precise float r0 = F(v16) * F(v20); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 433: v_mac_f32_e32 v28, v16, v21
	if (ex) { precise float r0 = F(v16) * F(v21); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 434: v_mac_f32_e32 v27, v16, v22
	if (ex) { precise float r0 = F(v16) * F(v22); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 435: v_rcp_f32_e32 v24, v24
	if (ex) { v24 = U((1.0 / flush(F(v24)))); }
	if (ex) v19 = iattr(0, 1); // 436: v_interp_p2_f32_e32 v19, v1, attr0.y
	// 437: v_mul_f32_e32 v26, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v26 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 438: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 439: v_mad_f32 v1, v9, s9, -v9
	if (ex) { precise float r0 = F(v9) * F(s9); precise float r1 = r0 + (-F(v9)); v1 = U(r1); }
	// 440: s_load_dword vcc_lo, s[46:47], 0x20
	s106 = ubo(51);
	// 441: v_mul_f32_e32 v19, v24, v19
	if (ex) { float r0 = esc_fmul(F(v24), F(v19)); v19 = U(r0); }
	// 442: v_mad_f32 v16, v28, v28, v26
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v26); v16 = U(r1); }
	// 443: v_mul_f32_e32 v0, v24, v0
	if (ex) { float r0 = esc_fmul(F(v24), F(v0)); v0 = U(r0); }
	// 444: s_load_dwordx2 s[0:1], s[48:49], 0x2a8
	s0 = ubo(52);
	s1 = ubo(53);
	// 445: v_mac_f32_e32 v9, v1, v25
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 446: v_mad_f32 v1, -0.5, v19, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 447: v_mac_f32_e32 v16, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 448: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 449: v_mac_f32_e32 v44, v25, v4
	if (ex) { precise float r0 = F(v25) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 450: v_mac_f32_e32 v45, v25, v35
	if (ex) { precise float r0 = F(v25) * F(v35); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 452: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 453: v_rsq_f32_e32 v12, v16
	if (ex) { v12 = U(inversesqrt(flush(F(v16)))); }
	// 454: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 455: v_mac_f32_e32 v46, v25, v5
	if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 456: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 457: s_mov_b64 s[2:3], exec
	// 458: v_mul_f32_e32 v13, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v13 = U(r0); }
	// 459: v_mul_f32_e32 v18, v12, v27
	if (ex) { float r0 = esc_fmul(F(v12), F(v27)); v18 = U(r0); }
	// 460: v_mul_f32_e32 v11, v12, v28
	if (ex) { float r0 = esc_fmul(F(v12), F(v28)); v11 = U(r0); }
	// 461: v_mad_f32 v2, |v12|, |v28|, |v13|
	if (ex) { precise float r0 = abs(F(v12)) * abs(F(v28)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 462: v_mac_f32_e64 v2, |v27|, |v12|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v12)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 463: v_rcp_f32_e32 v12, v2
	if (ex) { v12 = U((1.0 / flush(F(v2)))); }
	// 464: v_mul_f32_e32 v16, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v16 = U(r0); }
	// 465: v_mul_f32_e32 v13, v12, v13
	if (ex) { float r0 = esc_fmul(F(v12), F(v13)); v13 = U(r0); }
	// 466: v_mul_f32_e32 v12, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v12 = U(r0); }
	// 467: v_mov_b32_e32 v11, v13
	if (ex) { v11 = v13; }
	ex = ex && !(F(v16) >= F(0x00000000u)); // 468: v_cmpx_nge_f32_sdwa v16, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 470: v_cmp_le_f32_e32 vcc, 0, v13
	// 471: v_add_f32_sdwa v11, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v11 = U(r0); }
	// 472: v_add_f32_sdwa v13, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v13 = U(r0); }
	// 473: v_cndmask_b32_sdwa v11, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 474: v_cmp_le_f32_e32 vcc, 0, v12
	// 475: v_cndmask_b32_sdwa v12, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v13))) : v13); }
	ex = m2; // 476: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 477: s_bfm_b32 vcc_lo, 4, 20
	// 478: v_max_f32_sdwa v16, 0, v23 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v23)), 0.0, 1.0); v16 = U(cl); }
	// 479: v_log_f32_sdwa v13, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v14))))); }
	// 480: v_max_f32_sdwa v14, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v14 = U(cl); }
	// 481: v_fma_f32 v15, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 482: v_log_f32_sdwa v12, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v43))))); }
	// 483: v_mad_f32 v16, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 484: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 485: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 486: v_mad_f32 v11, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 487: v_mad_f32 v14, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 488: v_cvt_u32_f32_e32 v17, v16
	if (ex) { v17 = cvt_u32(F(v16)); }
	// 489: v_add_f32_sdwa v15, |v20|, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v20)), abs(F(v21))); v15 = U(r0); }
	// 490: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 491: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 492: v_cvt_u32_f32_e32 v16, v14
	if (ex) { v16 = cvt_u32(F(v14)); }
	// 493: v_lshl_or_b32 v18, v17, 4, 1
	if (ex) { v18 = ((v17 << (0x00000004u & 31u)) | 0x00000001u); }
	// 494: v_mul_f32_e32 v17, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v17 = U(r0); }
	// 495: v_mul_f32_e32 v14, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v14 = U(r0); }
	// 496: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 497: v_add_f32_sdwa v15, v15, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v15), abs(F(v22))); v15 = U(r0); }
	// 498: v_and_b32_e32 v18, 0xfffff0ff, v18
	if (ex) { v18 = (0xfffff0ffu & v18); }
	// 499: v_and_b32_e32 v12, 0xfff, v16
	if (ex) { v12 = (0x00000fffu & v16); }
	// 500: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 501: v_mul_f32_e32 v9, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v9 = U(r0); }
	// 502: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 503: v_lshl_or_b32 v16, v11, 8, v18
	if (ex) { v16 = ((v11 << (0x00000008u & 31u)) | v18); }
	// 504: v_exp_f32_e32 v11, v14
	if (ex) { v11 = U(exp2(flush(F(v14)))); }
	// 505: v_mul_f32_e32 v14, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v14 = U(r0); }
	// 506: v_rcp_f32_e32 v8, v15
	if (ex) { v8 = U((1.0 / flush(F(v15)))); }
	// 507: v_max_f32_sdwa v7, 0, v49 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v49)), 0.0, 1.0); v7 = U(cl); }
	// 508: v_or_b32_e32 v15, 0x8000, v16
	if (ex) { v15 = (0x00008000u | v16); }
	// 509: v_lshlrev_b32_e32 v12, 12, v12
	if (ex) { v12 = (v12 << (0x0000000cu & 31u)); }
	// 510: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 511: v_max_f32_sdwa v6, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v6 = U(cl); }
	// 512: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 513: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 514: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 515: v_mul_f32_e32 v9, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v9 = U(r0); }
	// 516: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 517: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 518: v_and_or_b32 v10, 0xfff, v10, v12
	if (ex) { v10 = ((0x00000fffu & v10) | v12); }
	// 519: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 520: v_cvt_pk_u8_f32 v13, v11, 1, v13
	if (ex) { v13 = cvt_pk_u8(F(v11), 0x00000001u, v13); }
	// 521: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 522: v_mul_f32_e32 v11, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v11 = U(r0); }
	// 523: v_cvt_pk_u8_f32 v6, v7, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v15); }
	// 524: v_cvt_pk_u8_f32 v7, v12, 3, v10
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000003u, v10); }
	// 525: v_mul_f32_e32 v10, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v10 = U(r0); }
	// 526: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 527: v_mov_b32_e32 v12, v11
	if (ex) { v12 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 528: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 530: v_cmp_le_f32_e32 vcc, 0, v11
	// 531: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 532: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 533: v_cmp_le_f32_e32 vcc, 0, v10
	// 534: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 535: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 536: s_mov_b64 exec, s[2:3]
	// 537: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 538: v_mul_f32_e32 v4, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v4 = U(r0); }
	// 539: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 540: v_mul_f32_e32 v3, 0x3a83126f, v46
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v46)); v3 = U(r0); }
	// 541: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 542: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 543: v_mul_f32_e32 v5, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v5 = U(r0); }
	// 544: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 545: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 546: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 547: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 548: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 549: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 550: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 551: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 552: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 553: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 554: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 555: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m44; // 556: s_mov_b64 exec, s[44:45]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 557: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 558: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 559: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 560: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 561: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 562: exp mrt5 v1, v1, v2, v2 done compr
}
