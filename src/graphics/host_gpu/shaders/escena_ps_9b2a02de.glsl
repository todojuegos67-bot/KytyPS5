// GENERADO por tools/rn/escena/gen.py desde 9b2a02de28b618df (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 5: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 9: s_load_dwordx2 s[78:79], s[64:65], 0xa0
	s78 = ubo(0);
	s79 = ubo(1);
	// 11: s_load_dwordx2 s[70:71], s[64:65], 0x138
	s70 = ubo(2);
	s71 = ubo(3);
	// 13: s_load_dwordx2 s[72:73], s[64:65], 0x174
	s72 = ubo(4);
	s73 = ubo(5);
	// 15: s_load_dword vcc_lo, s[64:65], 0x128
	s106 = ubo(6);
	// 16: s_load_dwordx2 s[74:75], s[64:65], 0x1d8
	s74 = ubo(7);
	s75 = ubo(8);
	// 18: s_load_dwordx2 s[2:3], s[64:65], 0x88
	s2 = ubo(9);
	s3 = ubo(10);
	// 19: s_load_dword s82, s[64:65], 0xe8
	s82 = ubo(11);
	// 20: s_load_dwordx2 s[0:1], s[64:65], 0x250
	s0 = ubo(12);
	s1 = ubo(13);
	// 21: s_load_dword s80, s[64:65], 0x38
	s80 = ubo(14);
	// 22: s_load_dword s81, s[64:65], 0x1a0
	s81 = ubo(15);
	m66 = ex; // 23: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	// 26: s_load_dwordx2 s[76:77], s[68:69], 0x2d0
	s76 = ubo(16);
	s77 = ubo(17);
	if (ex) v8 = imov(1, 2, 2); // 27: v_interp_mov_f32_e32 v8, p0, attr1.z
	if (ex) v10 = imov(1, 2, 0); // 28: v_interp_mov_f32_e32 v10, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 29: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v7 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v7, p10, attr1.w
	if (ex) v11 = imov(1, 2, 1); // 31: v_interp_mov_f32_e32 v11, p20, attr1.z
	if (ex) v5 = imov(1, 3, 1); // 32: v_interp_mov_f32_e32 v5, p20, attr1.w
	// 33: v_fma_mix_f32 v13, 1.0, v10, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v8 >> 16u)))); v13 = U(r0); }
	if (ex) v16 = imov(3, 3, 2); // 34: v_interp_mov_f32_e32 v16, p0, attr3.w
	// 35: v_fma_mix_f32 v9, 1.0, v7, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v4))); v9 = U(r0); }
	// 36: v_fma_mix_f32 v12, 1.0, v11, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v8 >> 16u)))); v12 = U(r0); }
	// 37: v_fma_mix_f32 v15, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v15 = U(r0); }
	// 38: v_fma_mix_f32 v14, v0, v13, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v8 >> 16u))); v14 = U(r0); }
	if (ex) v6 = imov(3, 3, 1); // 39: v_interp_mov_f32_e32 v6, p20, attr3.w
	// 40: v_fma_mix_f32 v13, v0, v9, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v4)); v13 = U(r0); }
	// 41: v_fma_mix_f32 v7, 1.0, v7, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v4 >> 16u)))); v7 = U(r0); }
	if (ex) v9 = imov(3, 3, 0); // 42: v_interp_mov_f32_e32 v9, p10, attr3.w
	// 43: v_mac_f32_e32 v14, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 44: v_fma_mix_f32 v10, 1.0, v10, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v8))); v10 = U(r0); }
	// 45: v_mad_f32 v15, v1, v15, v13
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v13); v15 = U(r1); }
	// 46: v_fma_mix_f32 v13, 1.0, v6, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v16))); v13 = U(r0); }
	// 47: v_fma_mix_f32 v6, 1.0, v6, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v16 >> 16u)))); v6 = U(r0); }
	// 48: v_fma_mix_f32 v17, 1.0, v9, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v16))); v17 = U(r0); }
	// 49: v_fma_mix_f32 v9, 1.0, v9, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v16 >> 16u)))); v9 = U(r0); }
	// 50: v_mul_f32_e32 v22, s79, v15
	if (ex) { float r0 = esc_fmul(F(s79), F(v15)); v22 = U(r0); }
	// 51: v_mul_f32_e32 v21, s78, v14
	if (ex) { float r0 = esc_fmul(F(s78), F(v14)); v21 = U(r0); }
	if (ex) v19 = imov(1, 1, 0); // 52: v_interp_mov_f32_e32 v19, p10, attr1.y
	// 53: v_fma_mix_f32 v17, v0, v17, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v16)); v17 = U(r0); }
	if (ex) v20 = imov(1, 1, 1); // 54: v_interp_mov_f32_e32 v20, p20, attr1.y
	// 55: v_fma_mix_f32 v12, v0, v10, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v8)); v12 = U(r0); }
	// 56: v_fma_mix_f32 v10, v0, v9, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v16 >> 16u))); v10 = U(r0); }
	// 57: image_sample v22, v[21:22], s[12:19], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v21), F(v22))); if (ex) { v22 = U(r[0]); } }
	// 58: v_mac_f32_e32 v17, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v21 = imov(1, 1, 2); // 59: v_interp_mov_f32_e32 v21, p0, attr1.y
	// 60: v_fma_mix_f32 v11, 1.0, v11, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v8))); v11 = U(r0); }
	// 61: v_mac_f32_e32 v10, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 62: v_max_f32_sdwa v8, vcc_hi, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = U(fmax_e(F(s107), F(s70))); }
	if (ex) v48 = imov(3, 1, 2); // 63: v_interp_mov_f32_e32 v48, p0, attr3.y
	// 64: v_fma_mix_f32 v28, 1.0, v20, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v21))); v28 = U(r0); }
	// 65: v_fma_mix_f32 v20, 1.0, v20, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v21 >> 16u)))); v20 = U(r0); }
	// 66: image_sample v[16:17], [v17, v10], s[44:51], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v17), F(v10))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 67: v_mac_f32_e32 v12, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 68: v_max_f32_sdwa v11, vcc_hi, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = U(fmax_e(F(s107), F(s74))); }
	// 69: v_rcp_f32_e32 v13, s3
	if (ex) { v13 = U((1.0 / flush(F(s3)))); }
	if (ex) v24 = imov(3, 2, 1); // 70: v_interp_mov_f32_e32 v24, p20, attr3.z
	// 71: v_fma_mix_f32 v34, 1.0, v19, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v21))); v34 = U(r0); }
	// 72: v_fma_mix_f32 v19, 1.0, v19, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v21 >> 16u)))); v19 = U(r0); }
	// 73: v_fma_mix_f32 v18, v0, v7, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v4 >> 16u))); v18 = U(r0); }
	// 74: v_fma_mix_f32 v4, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v4 = U(r0); }
	// 75: v_rcp_f32_e32 v26, vcc_lo
	if (ex) { v26 = U((1.0 / flush(F(s106)))); }
	// 76: s_load_dword vcc_lo, s[64:65], 0x168
	s106 = ubo(18);
	// 77: v_fma_mix_f32 v39, v0, v19, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v21 >> 16u))); v39 = U(r0); }
	if (ex) v19 = imov(3, 0, 2); // 78: v_interp_mov_f32_e32 v19, p0, attr3.x
	// 79: v_fma_mix_f32 v36, v0, v34, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v21)); v36 = U(r0); }
	if (ex) v21 = imov(3, 0, 0); // 80: v_interp_mov_f32_e32 v21, p10, attr3.x
	// 82: v_rcp_f32_e32 v30, vcc_lo
	if (ex) { v30 = U((1.0 / flush(F(s106)))); }
	// 83: v_mac_f32_e32 v39, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 84: s_load_dword vcc_lo, s[64:65], 0x1c8
	s106 = ubo(19);
	// 85: v_mac_f32_e32 v36, v28, v1
	if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v36); v36 = U(r1); }
	if (ex) v28 = imov(3, 0, 1); // 86: v_interp_mov_f32_e32 v28, p20, attr3.x
	// 88: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 89: s_load_dword vcc_lo, s[64:65], 0x90
	s106 = ubo(20);
	// 90: v_fma_mix_f32 v34, 1.0, v21, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v19))); v34 = U(r0); }
	// 91: v_mac_f32_e32 v18, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 92: image_sample v[4:7], v[14:15], s[36:43], s[60:63] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 93: v_fma_mix_f32 v20, 1.0, v28, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v19))); v20 = U(r0); }
	// 94: v_add_f32_e32 v38, s76, v36
	if (ex) { float r0 = esc_fadd(F(s76), F(v36)); v38 = U(r0); }
	// 95: v_add_f32_e32 v36, s77, v39
	if (ex) { float r0 = esc_fadd(F(s77), F(v39)); v36 = U(r0); }
	if (ex) v39 = imov(3, 2, 0); // 96: v_interp_mov_f32_e32 v39, p10, attr3.z
	// 97: v_fma_mix_f32 v55, v0, v34, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v19)); v55 = U(r0); }
	// 98: v_fma_mix_f32 v40, 1.0, v21, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v19 >> 16u)))); v40 = U(r0); }
	// 99: v_fma_mix_f32 v21, 1.0, v28, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v19 >> 16u)))); v21 = U(r0); }
	if (ex) v28 = imov(3, 1, 0); // 100: v_interp_mov_f32_e32 v28, p10, attr3.y
	// 101: v_sub_f32_e32 v38, s76, v38
	if (ex) { float r0 = esc_fsub(F(s76), F(v38)); v38 = U(r0); }
	// 102: v_mac_f32_e32 v55, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 103: s_load_dwordx2 s[84:85], s[68:69], 0x6b4
	s84 = ubo(21);
	s85 = ubo(22);
	// 104: v_rcp_f32_e32 v29, v8
	if (ex) { v29 = U((1.0 / flush(F(v8)))); }
	// 105: v_max_f32_sdwa v8, vcc_hi, s72 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = U(fmax_e(F(s107), F(s72))); }
	// 106: v_fma_mix_f32 v54, 1.0, v28, -v48 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v48 >> 16u)))); v54 = U(r0); }
	// 107: v_fma_mix_f32 v28, 1.0, v28, -v48 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v48))); v28 = U(r0); }
	// 108: v_rcp_f32_e32 v31, v11
	if (ex) { v31 = U((1.0 / flush(F(v11)))); }
	// 110: v_rcp_f32_e32 v25, vcc_lo
	if (ex) { v25 = U((1.0 / flush(F(s106)))); }
	// 111: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(23);
	// 112: v_fma_mix_f32 v54, v0, v54, v48 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v54), f16tof32((v48 >> 16u))); v54 = U(r0); }
	// 113: v_fma_mix_f32 v28, v0, v28, v48 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v48)); v28 = U(r0); }
	// 114: v_rcp_f32_e32 v33, v8
	if (ex) { v33 = U((1.0 / flush(F(v8)))); }
	// 115: image_sample v[8:10], v[14:15], s[28:35], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 117: v_subrev_f32_e32 v22, s2, v22
	if (ex) { float r0 = esc_fsub(F(v22), F(s2)); v22 = U(r0); }
	// 119: v_rcp_f32_e32 v32, vcc_lo
	if (ex) { v32 = U((1.0 / flush(F(s106)))); }
	// 120: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(24);
	m14 = ex && (F(s84) >= F(0x00000000u)); // 121: v_cmp_ge_f32_sdwa s[14:15], s84, 0 src0_sel:DWORD src1_sel:DWORD
	// 123: v_add_f32_e32 v12, vcc_lo, v12
	if (ex) { float r0 = esc_fadd(F(s106), F(v12)); v12 = U(r0); }
	// 124: v_mul_f32_e32 v47, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v47 = U(r0); }
	// 125: v_sub_f32_e32 v34, s77, v36
	if (ex) { float r0 = esc_fsub(F(s77), F(v36)); v34 = U(r0); }
	if (ex) v36 = imov(3, 2, 2); // 126: v_interp_mov_f32_e32 v36, p0, attr3.z
	// 127: v_fma_mix_f32 v19, v0, v40, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v19 >> 16u))); v19 = U(r0); }
	// 128: s_load_dword vcc_hi, s[64:65], 0xa8
	s107 = ubo(25);
	// 129: v_sub_f32_e32 v23, vcc_lo, v12
	if (ex) { float r0 = esc_fsub(F(s106), F(v12)); v23 = U(r0); }
	// 130: s_load_dword vcc_lo, s[64:65], 0x23c
	s106 = ubo(26);
	// 131: v_fma_mix_f32 v42, 1.0, v39, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v36))); v42 = U(r0); }
	// 132: v_fma_mix_f32 v49, 1.0, v24, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v36))); v49 = U(r0); }
	// 134: v_rcp_f32_e32 v50, vcc_lo
	if (ex) { v50 = U((1.0 / flush(F(s106)))); }
	// 135: v_mul_f32_sdwa v27, vcc_hi, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v13)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 136: image_sample v[11:13], v[14:15], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v15))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 137: v_fma_mix_f32 v20, v0, v42, v36 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v42), f16tof32(v36)); v20 = U(r0); }
	m16 = ex && (F(s85) >= F(0x00000000u)); // 138: v_cmp_ge_f32_sdwa s[16:17], s85, 0 src0_sel:DWORD src1_sel:DWORD
	// 139: v_mul_f32_sdwa v50, s0, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s0), F(v50)); float cl = clamp(r0, 0.0, 1.0); v50 = U(cl); }
	// 140: v_mac_f32_e32 v47, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 141: v_mac_f32_e32 v19, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	if (ex) v21 = imov(3, 1, 1); // 142: v_interp_mov_f32_e32 v21, p20, attr3.y
	// 143: v_mac_f32_e32 v20, v49, v1
	if (ex) { precise float r0 = F(v49) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v51 = imov(2, 0, 2); // 144: v_interp_mov_f32_e32 v51, p0, attr2.x
	// 145: v_fma_mix_f32 v40, 1.0, v39, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v36 >> 16u)))); v40 = U(r0); }
	// 146: v_mac_f32_e32 v47, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v47); v47 = U(r1); }
	m106 = ex && !(F(s81) <= F(s80)); // 147: v_cmp_nle_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 148: v_fma_mix_f32 v53, 1.0, v24, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v36 >> 16u)))); v53 = U(r0); }
	// 149: v_cvt_f32_i32_e32 v51, v51
	if (ex) { v51 = U(float(int(v51))); }
	// 150: v_fma_mix_f32 v52, v0, v40, v36 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v36 >> 16u))); v52 = U(r0); }
	// 151: v_rsq_f32_e32 v47, v47
	if (ex) { v47 = U(inversesqrt(flush(F(v47)))); }
	// 153: v_mad_f32 v39, 2.0, s73, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s73); precise float r1 = r0 + F(v5); v39 = U(r1); }
	// 154: v_mad_f32 v7, 2.0, s75, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 155: v_mad_f32 v46, 2.0, s71, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v6); v46 = U(r1); }
	// 156: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 157: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 158: v_add_f32_e32 v43, -1.0, v39
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); v43 = U(r0); }
	// 159: v_add_f32_e32 v39, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v39 = U(r0); }
	// 160: v_add_f32_e32 v46, -1.0, v46
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v46)); v46 = U(r0); }
	// 161: v_cndmask_b32_e64 v7, v17, s84, s[14:15]
	if (ex) { v7 = (m14 ? s84 : v17); }
	// 162: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 163: v_mul_f32_sdwa v30, v30, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v43)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 164: v_mul_f32_sdwa v24, v35, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v39)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 165: v_mul_f32_sdwa v26, v26, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v26), F(v46)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 166: v_mad_f32 v35, 2.0, s82, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s82); precise float r1 = r0 + F(v4); v35 = U(r1); }
	// 167: v_fma_mix_f32 v4, 1.0, v21, -v48 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v48 >> 16u)))); v4 = U(r0); }
	// 168: v_add_f32_e32 v30, s72, v30
	if (ex) { float r0 = esc_fadd(F(s72), F(v30)); v30 = U(r0); }
	// 169: v_add_f32_e32 v39, s74, v24
	if (ex) { float r0 = esc_fadd(F(s74), F(v24)); v39 = U(r0); }
	// 170: v_add_f32_e32 v26, s70, v26
	if (ex) { float r0 = esc_fadd(F(s70), F(v26)); v26 = U(r0); }
	// 171: v_add_f32_e32 v35, -1.0, v35
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v35)); v35 = U(r0); }
	// 172: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 173: v_add_f32_sdwa v30, -1.0, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v30)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 174: v_add_f32_sdwa v17, -1.0, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 176: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 177: v_add_f32_sdwa v24, -1.0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v26)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 178: v_mad_f32 v42, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v42 = U(r1); }
	// 179: v_mul_f32_e32 v33, v33, v30
	if (ex) { float r0 = esc_fmul(F(v33), F(v30)); v33 = U(r0); }
	// 180: v_mul_f32_e32 v31, v31, v17
	if (ex) { float r0 = esc_fmul(F(v31), F(v17)); v31 = U(r0); }
	// 181: v_fma_mix_f32 v17, 1.0, v21, -v48 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v48))); v17 = U(r0); }
	// 182: v_mad_f32 v21, v1, v4, v54
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v54); v21 = U(r1); }
	// 183: image_sample v[4:6], v[14:15], s[4:11], s[52:55] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	// 184: v_mul_f32_sdwa v9, v25, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v25), F(v22)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 185: v_mul_f32_sdwa v26, v32, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v32), F(v35)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 186: v_mac_f32_e32 v28, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 187: v_mul_f32_e32 v22, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v22 = U(r0); }
	// 188: v_mul_f32_e32 v35, v29, v24
	if (ex) { float r0 = esc_fmul(F(v29), F(v24)); v35 = U(r0); }
	m2 = ex && !(F(v33) <= F(s80)); // 189: v_cmp_nle_f32_sdwa s[2:3], v33, s80 src0_sel:DWORD src1_sel:DWORD
	m12 = ex && !(F(v31) <= F(s80)); // 190: v_cmp_nle_f32_sdwa s[12:13], v31, s80 src0_sel:DWORD src1_sel:DWORD
	// 191: v_mul_f32_e32 v49, v27, v9
	if (ex) { float r0 = esc_fmul(F(v27), F(v9)); v49 = U(r0); }
	// 192: v_mac_f32_e64 v22, -v55, v28
	if (ex) { precise float r0 = (-F(v55)) * F(v28); precise float r1 = r0 + F(v22); v22 = U(r1); }
	m14 = ex && !(F(v35) <= F(s80)); // 193: v_cmp_nle_f32_sdwa s[14:15], v35, s80 src0_sel:DWORD src1_sel:DWORD
	// 194: v_mul_f32_e32 v7, v7, v26
	if (ex) { float r0 = esc_fmul(F(v7), F(v26)); v7 = U(r0); }
	// 195: v_cndmask_b32_e64 v39, v16, s85, s[16:17]
	if (ex) { v39 = (m16 ? s85 : v16); }
	// 196: v_mul_f32_e32 v17, v19, v28
	if (ex) { float r0 = esc_fmul(F(v19), F(v28)); v17 = U(r0); }
	// 197: v_mul_f32_e32 v32, s1, v50
	if (ex) { float r0 = esc_fmul(F(s1), F(v50)); v32 = U(r0); }
	// 198: v_cndmask_b32_e64 v36, 0, v35, s[14:15]
	if (ex) { v36 = (m14 ? v35 : 0x00000000u); }
	m14 = ex && !(F(v49) <= F(s80)); // 199: v_cmp_nle_f32_sdwa s[14:15], v49, s80 src0_sel:DWORD src1_sel:DWORD
	// 200: v_cndmask_b32_e64 v9, 0, v33, s[2:3]
	if (ex) { v9 = (m2 ? v33 : 0x00000000u); }
	m2 = ex && !(F(v7) <= F(s80)); // 201: v_cmp_nle_f32_sdwa s[2:3], v7, s80 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v32) <= F(s80)); // 202: v_cmp_nle_f32_sdwa s[0:1], v32, s80 src0_sel:DWORD src1_sel:DWORD
	// 203: v_mac_f32_e64 v17, -v18, v20
	if (ex) { precise float r0 = (-F(v18)) * F(v20); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 204: v_cndmask_b32_e64 v30, 0, v31, s[12:13]
	if (ex) { v30 = (m12 ? v31 : 0x00000000u); }
	m12 = ex && !(F(v39) <= F(s80)); // 205: v_cmp_nle_f32_sdwa s[12:13], v39, s80 src0_sel:DWORD src1_sel:DWORD
	// 206: v_cndmask_b32_e64 v43, 0, v49, s[14:15]
	if (ex) { v43 = (m14 ? v49 : 0x00000000u); }
	// 207: v_cndmask_b32_e64 v40, 0, v7, s[2:3]
	if (ex) { v40 = (m2 ? v7 : 0x00000000u); }
	// 208: v_mul_f32_e32 v27, v47, v38
	if (ex) { float r0 = esc_fmul(F(v47), F(v38)); v27 = U(r0); }
	// 209: v_mul_f32_e32 v24, v47, v34
	if (ex) { float r0 = esc_fmul(F(v47), F(v34)); v24 = U(r0); }
	// 210: v_mul_f32_e32 v25, v47, v23
	if (ex) { float r0 = esc_fmul(F(v47), F(v23)); v25 = U(r0); }
	// 211: v_mul_f32_e32 v23, v55, v20
	if (ex) { float r0 = esc_fmul(F(v55), F(v20)); v23 = U(r0); }
	// 212: v_cndmask_b32_e64 v38, 0, v39, s[12:13]
	if (ex) { v38 = (m12 ? v39 : 0x00000000u); }
	// 213: v_mul_f32_e32 v29, v51, v17
	if (ex) { float r0 = esc_fmul(F(v51), F(v17)); v29 = U(r0); }
	// 214: v_cndmask_b32_e64 v17, 0, v32, s[0:1]
	if (ex) { v17 = (m0 ? v32 : 0x00000000u); }
	// 215: v_cndmask_b32_sdwa v34, 0, s81, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s81 : 0x00000000u); }
	// 216: v_mac_f32_e64 v23, -v19, v21
	if (ex) { precise float r0 = (-F(v19)) * F(v21); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 217: v_mad_f32 v16, v1, v53, v52
	if (ex) { precise float r0 = F(v1) * F(v53); precise float r1 = r0 + F(v52); v16 = U(r1); }
	m106 = ex; // 218: s_mov_b64 vcc, exec
	// 219: v_mul_f32_e32 v26, v51, v23
	if (ex) { float r0 = esc_fmul(F(v51), F(v23)); v26 = U(r0); }
	// 220: v_mul_f32_e32 v23, v51, v22
	if (ex) { float r0 = esc_fmul(F(v51), F(v22)); v23 = U(r0); }
	// 221: v_mul_f32_e32 v22, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v22 = U(r0); }
	// 222: v_mac_f32_e32 v22, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 223: v_sub_f32_e32 v46, 1.0, v22
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v22)); v46 = U(r0); }
	// 224: v_max_f32_e32 v48, 0, v46
	if (ex) { v48 = U(fmax_e(F(0x00000000u), F(v46))); }
	// 225: v_sqrt_f32_e32 v46, v48
	if (ex) { v46 = U(sqrt(flush(F(v48)))); }
	ex = ex && (F(s80) < F(v49)); // 226: v_cmpx_lt_f32_e32 s80, v49
	// 228: v_mul_f32_e32 v44, v8, v28
	if (ex) { float r0 = esc_fmul(F(v8), F(v28)); v44 = U(r0); }
	// 229: v_mul_f32_e32 v49, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v49 = U(r0); }
	// 230: v_mul_f32_e32 v41, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v41 = U(r0); }
	// 231: s_load_dwordx8 s[0:7], s[64:65], 0x60
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	s4 = ubo(30);
	s5 = ubo(31);
	s6 = ubo(32);
	// 232: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 233: v_mad_f32 v45, v42, v26, v44
	if (ex) { precise float r0 = F(v42) * F(v26); precise float r1 = r0 + F(v44); v45 = U(r1); }
	// 234: v_mac_f32_e32 v49, v29, v42
	if (ex) { precise float r0 = F(v29) * F(v42); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 235: v_mac_f32_e32 v41, v23, v42
	if (ex) { precise float r0 = F(v23) * F(v42); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 236: v_mac_f32_e32 v45, v18, v46
	if (ex) { precise float r0 = F(v18) * F(v46); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 237: v_mad_f32 v44, v46, v55, v49
	if (ex) { precise float r0 = F(v46) * F(v55); precise float r1 = r0 + F(v49); v44 = U(r1); }
	// 238: v_mac_f32_e32 v41, v19, v46
	if (ex) { precise float r0 = F(v19) * F(v46); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 239: v_mul_f32_e32 v49, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v49 = U(r0); }
	// 240: v_mul_f32_e32 v50, v45, v27
	if (ex) { float r0 = esc_fmul(F(v45), F(v27)); v50 = U(r0); }
	// 241: v_mad_f32 v45, v44, v44, v49
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v49); v45 = U(r1); }
	// 242: v_mac_f32_e32 v50, v24, v44
	if (ex) { precise float r0 = F(v24) * F(v44); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 243: v_mac_f32_e32 v45, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 244: v_mac_f32_e32 v50, v25, v41
	if (ex) { precise float r0 = F(v25) * F(v41); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 245: v_rsq_f32_e32 v44, v45
	if (ex) { v44 = U(inversesqrt(flush(F(v45)))); }
	// 246: v_mul_f32_sdwa v51, v44, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v44), F(v50)); float cl = clamp(r0, 0.0, 1.0); v51 = U(cl); }
	// 247: v_sub_f32_e32 v45, 1.0, v51
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v51)); v45 = U(r0); }
	// 248: v_fma_f32 v41, 0x3ecccccd, -v51, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v51)), F(0x3ecccccdu)); v41 = U(r0); }
	// 250: v_add_f32_e32 v49, s4, v51
	if (ex) { float r0 = esc_fadd(F(s4), F(v51)); v49 = U(r0); }
	// 251: v_add_f32_e32 v50, s5, v51
	if (ex) { float r0 = esc_fadd(F(s5), F(v51)); v50 = U(r0); }
	// 252: v_add_f32_e32 v54, s6, v51
	if (ex) { float r0 = esc_fadd(F(s6), F(v51)); v54 = U(r0); }
	// 253: v_log_f32_e32 v52, v45
	if (ex) { v52 = U(log2(flush(F(v45)))); }
	// 254: v_mul_f32_e32 v45, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v45 = U(r0); }
	// 255: v_mac_f32_e64 v49, -s4, v51 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v51); precise float r1 = r0 + F(v49); float cl = clamp(r1, 0.0, 1.0); v49 = U(cl); }
	// 256: v_mac_f32_e64 v50, -s5, v51 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v51); precise float r1 = r0 + F(v50); float cl = clamp(r1, 0.0, 1.0); v50 = U(cl); }
	// 257: v_mac_f32_e64 v54, -s6, v51 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v51); precise float r1 = r0 + F(v54); float cl = clamp(r1, 0.0, 1.0); v54 = U(cl); }
	// 258: v_fmac_f32_e32 v52, 4.0, v52
	if (ex) { precise float r0 = F(0x40800000u) * F(v52); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 259: v_log_f32_e32 v51, v45
	if (ex) { v51 = U(log2(flush(F(v45)))); }
	// 260: v_mul_f32_e32 v44, s0, v49
	if (ex) { float r0 = esc_fmul(F(s0), F(v49)); v44 = U(r0); }
	// 261: v_mul_f32_e32 v45, s1, v50
	if (ex) { float r0 = esc_fmul(F(s1), F(v50)); v45 = U(r0); }
	// 262: v_mul_f32_e32 v49, s2, v54
	if (ex) { float r0 = esc_fmul(F(s2), F(v54)); v49 = U(r0); }
	// 263: v_exp_f32_e32 v52, v52
	if (ex) { v52 = U(exp2(flush(F(v52)))); }
	// 264: v_fmac_f32_e32 v51, 4.0, v51
	if (ex) { precise float r0 = F(0x40800000u) * F(v51); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 265: v_sub_f32_e32 v41, v41, v52
	if (ex) { float r0 = esc_fsub(F(v41), F(v52)); v41 = U(r0); }
	// 266: v_exp_f32_sdwa v51, v51 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v51))), 0.0, 1.0); v51 = U(cl); }
	// 267: v_mac_f32_e32 v52, 0.5, v41
	if (ex) { precise float r0 = F(0x3f000000u) * F(v41); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 268: v_mul_f32_e32 v50, 0x3dcccccd, v51
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v51)); v50 = U(r0); }
	// 269: v_mad_f32 v44, v44, v52, v50
	if (ex) { precise float r0 = F(v44) * F(v52); precise float r1 = r0 + F(v50); v44 = U(r1); }
	// 270: v_mad_f32 v45, v45, v52, v50
	if (ex) { precise float r0 = F(v45) * F(v52); precise float r1 = r0 + F(v50); v45 = U(r1); }
	// 271: v_mac_f32_e32 v50, v52, v49
	if (ex) { precise float r0 = F(v52) * F(v49); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 273: v_add_f32_sdwa v41, v44, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v44), F(v11)); float cl = clamp(r0, 0.0, 1.0); v41 = U(cl); }
	// 274: v_add_f32_sdwa v44, v45, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v45), F(v12)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 275: v_add_f32_sdwa v45, v50, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v50), F(v13)); float cl = clamp(r0, 0.0, 1.0); v45 = U(cl); }
	ex = m106; // 276: s_mov_b64 exec, vcc
	m12 = m106; // 277: s_mov_b64 s[12:13], vcc
	// 278: v_add_f32_e32 v47, v48, v22
	if (ex) { float r0 = esc_fadd(F(v48), F(v22)); v47 = U(r0); }
	// 280: v_sub_f32_e32 v48, v41, v11
	if (ex) { float r0 = esc_fsub(F(v41), F(v11)); v48 = U(r0); }
	// 281: v_sub_f32_e32 v44, v44, v12
	if (ex) { float r0 = esc_fsub(F(v44), F(v12)); v44 = U(r0); }
	// 282: v_sub_f32_e32 v45, v45, v13
	if (ex) { float r0 = esc_fsub(F(v45), F(v13)); v45 = U(r0); }
	// 284: v_sub_f32_e32 v37, v37, v4
	if (ex) { float r0 = esc_fsub(F(v37), F(v4)); v37 = U(r0); }
	// 285: v_rsq_f32_e32 v41, v47
	if (ex) { v41 = U(inversesqrt(flush(F(v47)))); }
	// 286: v_mov_b32_e32 v50, 1.0
	if (ex) { v50 = 0x3f800000u; }
	// 287: v_mad_f32 v52, v43, v44, v12
	if (ex) { precise float r0 = F(v43) * F(v44); precise float r1 = r0 + F(v12); v52 = U(r1); }
	// 288: v_mad_f32 v53, v43, v45, v13
	if (ex) { precise float r0 = F(v43) * F(v45); precise float r1 = r0 + F(v13); v53 = U(r1); }
	// 289: v_mad_f32 v54, v43, v37, v4
	if (ex) { precise float r0 = F(v43) * F(v37); precise float r1 = r0 + F(v4); v54 = U(r1); }
	// 290: v_mul_f32_e32 v44, v41, v8
	if (ex) { float r0 = esc_fmul(F(v41), F(v8)); v44 = U(r0); }
	// 291: v_mul_f32_e32 v51, v41, v42
	if (ex) { float r0 = esc_fmul(F(v41), F(v42)); v51 = U(r0); }
	// 292: v_mul_f32_e32 v42, v41, v46
	if (ex) { float r0 = esc_fmul(F(v41), F(v46)); v42 = U(r0); }
	// 293: v_mad_f32 v41, -v6, v43, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v43); precise float r1 = r0 + F(v6); v41 = U(r1); }
	// 294: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 295: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 296: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 297: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 298: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 299: v_mac_f32_e32 v11, v48, v43
	if (ex) { precise float r0 = F(v48) * F(v43); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 300: v_mov_b32_e32 v43, 0x3f4ccccd
	if (ex) { v43 = 0x3f4ccccdu; }
	// 301: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	ex = ex && (F(s80) < F(v7)); // 302: v_cmpx_lt_f32_e32 s80, v7
	// 304: s_load_dwordx4 s[8:11], s[64:65], 0xc0
	s8 = ubo(33);
	s9 = ubo(34);
	s10 = ubo(35);
	// 305: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(36);
	// 308: image_sample v[6:8], v[14:15], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 309: v_mov_b32_e32 v43, vcc_lo
	if (ex) { v43 = s106; }
	// 310: v_mov_b32_e32 v47, s8
	if (ex) { v47 = s8; }
	// 311: v_mov_b32_e32 v45, s9
	if (ex) { v45 = s9; }
	// 312: v_mov_b32_e32 v46, s10
	if (ex) { v46 = s10; }
	// 314: v_mad_f32 v6, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 315: v_mad_f32 v48, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 316: v_mul_f32_e32 v7, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v7 = U(r0); }
	// 317: v_mac_f32_e32 v7, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 318: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 319: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 320: v_sqrt_f32_e32 v50, v7
	if (ex) { v50 = U(sqrt(flush(F(v7)))); }
	ex = m12; // 321: s_mov_b64 exec, s[12:13]
	// 322: v_sub_f32_e32 v49, v6, v44
	if (ex) { float r0 = esc_fsub(F(v6), F(v44)); v49 = U(r0); }
	// 323: v_sub_f32_e32 v48, v48, v51
	if (ex) { float r0 = esc_fsub(F(v48), F(v51)); v48 = U(r0); }
	// 324: v_sub_f32_e32 v50, v50, v42
	if (ex) { float r0 = esc_fsub(F(v50), F(v42)); v50 = U(r0); }
	// 325: v_sub_f32_e32 v6, v47, v11
	if (ex) { float r0 = esc_fsub(F(v47), F(v11)); v6 = U(r0); }
	// 326: v_sub_f32_e32 v7, v45, v52
	if (ex) { float r0 = esc_fsub(F(v45), F(v52)); v7 = U(r0); }
	// 327: v_mac_f32_e32 v44, v49, v40
	if (ex) { precise float r0 = F(v49) * F(v40); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 328: v_mac_f32_e32 v51, v48, v40
	if (ex) { precise float r0 = F(v48) * F(v40); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 329: v_mac_f32_e32 v42, v50, v40
	if (ex) { precise float r0 = F(v50) * F(v40); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 330: v_sub_f32_e32 v46, v46, v53
	if (ex) { float r0 = esc_fsub(F(v46), F(v53)); v46 = U(r0); }
	// 331: v_sub_f32_e32 v37, v8, v10
	if (ex) { float r0 = esc_fsub(F(v8), F(v10)); v37 = U(r0); }
	// 332: v_mul_f32_e32 v8, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v8 = U(r0); }
	// 333: v_sub_f32_e32 v43, v43, v54
	if (ex) { float r0 = esc_fsub(F(v43), F(v54)); v43 = U(r0); }
	// 334: v_mad_f32 v49, v40, v6, v11
	if (ex) { precise float r0 = F(v40) * F(v6); precise float r1 = r0 + F(v11); v49 = U(r1); }
	// 335: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 336: v_mad_f32 v48, v40, v37, v10
	if (ex) { precise float r0 = F(v40) * F(v37); precise float r1 = r0 + F(v10); v48 = U(r1); }
	// 337: v_mac_f32_e32 v8, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 338: v_mac_f32_e32 v52, v7, v40
	if (ex) { precise float r0 = F(v7) * F(v40); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 339: v_mad_f32 v7, -v41, v40, v41
	if (ex) { precise float r0 = (-F(v41)) * F(v40); precise float r1 = r0 + F(v41); v7 = U(r1); }
	// 340: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 341: v_mac_f32_e32 v53, v46, v40
	if (ex) { precise float r0 = F(v46) * F(v40); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 342: v_mac_f32_e32 v8, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 343: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 344: v_mac_f32_e32 v54, v43, v40
	if (ex) { precise float r0 = F(v43) * F(v40); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 345: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 346: v_rsq_f32_e32 v40, v8
	if (ex) { v40 = U(inversesqrt(flush(F(v8)))); }
	// 347: v_mul_f32_e32 v47, v40, v44
	if (ex) { float r0 = esc_fmul(F(v40), F(v44)); v47 = U(r0); }
	// 348: v_mul_f32_e32 v4, v40, v42
	if (ex) { float r0 = esc_fmul(F(v40), F(v42)); v4 = U(r0); }
	// 349: v_mul_f32_e32 v40, v40, v51
	if (ex) { float r0 = esc_fmul(F(v40), F(v51)); v40 = U(r0); }
	ex = ex && (F(s80) < F(v39)); // 350: v_cmpx_lt_f32_e32 s80, v39
	// 352: v_mac_f32_e64 v39, v39, -v7
	if (ex) { precise float r0 = F(v39) * (-F(v7)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 353: s_load_dwordx2 vcc, s[64:65], 0x100
	s106 = ubo(37);
	s107 = ubo(38);
	// 355: v_mad_f32 v13, vcc_hi, v54, -v54
	if (ex) { precise float r0 = F(s107) * F(v54); precise float r1 = r0 + (-F(v54)); v13 = U(r1); }
	// 356: v_mad_f32 v41, vcc_lo, v49, -v49
	if (ex) { precise float r0 = F(s106) * F(v49); precise float r1 = r0 + (-F(v49)); v41 = U(r1); }
	// 357: v_mad_f32 v43, vcc_lo, v52, -v52
	if (ex) { precise float r0 = F(s106) * F(v52); precise float r1 = r0 + (-F(v52)); v43 = U(r1); }
	// 358: v_mad_f32 v42, vcc_lo, v53, -v53
	if (ex) { precise float r0 = F(s106) * F(v53); precise float r1 = r0 + (-F(v53)); v42 = U(r1); }
	// 359: v_mad_f32 v13, v39, v13, v54
	if (ex) { precise float r0 = F(v39) * F(v13); precise float r1 = r0 + F(v54); v13 = U(r1); }
	// 360: v_mad_f32 v41, v39, v41, v49
	if (ex) { precise float r0 = F(v39) * F(v41); precise float r1 = r0 + F(v49); v41 = U(r1); }
	// 361: v_mad_f32 v43, v39, v43, v52
	if (ex) { precise float r0 = F(v39) * F(v43); precise float r1 = r0 + F(v52); v43 = U(r1); }
	// 362: v_mad_f32 v46, v39, v42, v53
	if (ex) { precise float r0 = F(v39) * F(v42); precise float r1 = r0 + F(v53); v46 = U(r1); }
	ex = m12; // 363: s_mov_b64 exec, s[12:13]
	// 364: v_sub_f32_e32 v39, v41, v49
	if (ex) { float r0 = esc_fsub(F(v41), F(v49)); v39 = U(r0); }
	// 365: v_sub_f32_e32 v41, v43, v52
	if (ex) { float r0 = esc_fsub(F(v43), F(v52)); v41 = U(r0); }
	// 366: v_sub_f32_e32 v42, v46, v53
	if (ex) { float r0 = esc_fsub(F(v46), F(v53)); v42 = U(r0); }
	// 367: v_sub_f32_e32 v43, v13, v54
	if (ex) { float r0 = esc_fsub(F(v13), F(v54)); v43 = U(r0); }
	// 368: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 369: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 370: v_mad_f32 v45, v38, v41, v52
	if (ex) { precise float r0 = F(v38) * F(v41); precise float r1 = r0 + F(v52); v45 = U(r1); }
	// 371: v_mad_f32 v12, v38, v42, v53
	if (ex) { precise float r0 = F(v38) * F(v42); precise float r1 = r0 + F(v53); v12 = U(r1); }
	// 372: v_mad_f32 v46, v38, v43, v54
	if (ex) { precise float r0 = F(v38) * F(v43); precise float r1 = r0 + F(v54); v46 = U(r1); }
	// 373: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 374: v_mac_f32_e32 v49, v39, v38
	if (ex) { precise float r0 = F(v39) * F(v38); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 375: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	ex = ex && (F(s80) < F(v35)); // 376: v_cmpx_lt_f32_e32 s80, v35
	// 378: s_load_dword vcc_lo, s[64:65], 0x12c
	s106 = ubo(39);
	// 379: s_load_dwordx4 s[0:3], s[64:65], 0x110
	s0 = ubo(40);
	s1 = ubo(41);
	s2 = ubo(42);
	// 381: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	// 382: v_mov_b32_e32 v41, s0
	if (ex) { v41 = s0; }
	// 383: v_mov_b32_e32 v38, s1
	if (ex) { v38 = s1; }
	// 384: v_mov_b32_e32 v6, s2
	if (ex) { v6 = s2; }
	ex = m12; // 385: s_mov_b64 exec, s[12:13]
	m106 = m12; // 386: s_mov_b64 vcc, s[12:13]
	// 387: v_sub_f32_e32 v35, v41, v49
	if (ex) { float r0 = esc_fsub(F(v41), F(v49)); v35 = U(r0); }
	// 388: v_sub_f32_e32 v38, v38, v45
	if (ex) { float r0 = esc_fsub(F(v38), F(v45)); v38 = U(r0); }
	// 389: v_sub_f32_e32 v41, v6, v12
	if (ex) { float r0 = esc_fsub(F(v6), F(v12)); v41 = U(r0); }
	// 390: v_sub_f32_e32 v13, v13, v46
	if (ex) { float r0 = esc_fsub(F(v13), F(v46)); v13 = U(r0); }
	// 391: v_mac_f32_e64 v7, v36, -v7
	if (ex) { precise float r0 = F(v36) * (-F(v7)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 392: v_mad_f32 v42, v36, v35, v49
	if (ex) { precise float r0 = F(v36) * F(v35); precise float r1 = r0 + F(v49); v42 = U(r1); }
	// 393: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 394: v_mac_f32_e32 v45, v38, v36
	if (ex) { precise float r0 = F(v38) * F(v36); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 395: v_mac_f32_e32 v12, v41, v36
	if (ex) { precise float r0 = F(v41) * F(v36); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 396: v_mac_f32_e32 v46, v13, v36
	if (ex) { precise float r0 = F(v13) * F(v36); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 397: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 398: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	ex = ex && (F(s80) < F(v33)); // 399: v_cmpx_lt_f32_e32 s80, v33
	// 401: s_load_dwordx4 s[0:3], s[64:65], 0x150
	s0 = ubo(43);
	s1 = ubo(44);
	s2 = ubo(45);
	// 403: v_mov_b32_e32 v36, s0
	if (ex) { v36 = s0; }
	// 404: v_mov_b32_e32 v35, s1
	if (ex) { v35 = s1; }
	// 405: v_mov_b32_e32 v13, s2
	if (ex) { v13 = s2; }
	ex = m106; // 406: s_mov_b64 exec, vcc
	// 407: s_load_dword s18, s[68:69], 0x300
	s18 = ubo(46);
	// 408: v_sub_f32_e32 v33, v36, v42
	if (ex) { float r0 = esc_fsub(F(v36), F(v42)); v33 = U(r0); }
	// 409: v_sub_f32_e32 v36, v35, v45
	if (ex) { float r0 = esc_fsub(F(v35), F(v45)); v36 = U(r0); }
	// 410: v_sub_f32_e32 v38, v13, v12
	if (ex) { float r0 = esc_fsub(F(v13), F(v12)); v38 = U(r0); }
	// 411: v_sub_f32_e32 v13, 0x3f4ccccd, v46
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v46)); v13 = U(r0); }
	m106 = ex && (F(s81) > F(s80)); // 412: v_cmp_gt_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 413: v_mad_f32 v41, -v7, v9, v7
	if (ex) { precise float r0 = (-F(v7)) * F(v9); precise float r1 = r0 + F(v7); v41 = U(r1); }
	// 414: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 415: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 416: v_mac_f32_e32 v42, v33, v9
	if (ex) { precise float r0 = F(v33) * F(v9); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 417: v_mac_f32_e32 v45, v36, v9
	if (ex) { precise float r0 = F(v36) * F(v9); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 418: v_mac_f32_e32 v12, v38, v9
	if (ex) { precise float r0 = F(v38) * F(v9); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 419: v_mac_f32_e32 v46, v13, v9
	if (ex) { precise float r0 = F(v13) * F(v9); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 420: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 421: s_load_dword s19, s[68:69], 0x970
	s19 = ubo(47);
	bool c421 = m106; // 422: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c421) {
		// 423: s_load_dwordx2 vcc, s[64:65], 0x198
		s106 = ubo(48);
		s107 = ubo(49);
		// 425: s_load_dword s16, s[64:65], 0x190
		s16 = ubo(50);
		// 427: v_mad_f32 v9, s18, vcc_lo, v14
		if (ex) { precise float r0 = F(s18) * F(s106); precise float r1 = r0 + F(v14); v9 = U(r1); }
		// 428: v_mad_f32 v10, s18, vcc_hi, v15
		if (ex) { precise float r0 = F(s18) * F(s107); precise float r1 = r0 + F(v15); v10 = U(r1); }
		// 429: image_sample v[6:8], v[14:15], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 430: v_mul_f32_sdwa v11, s19, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s16)); v11 = U(r0); }
		// 431: image_sample v9, v[9:10], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 433: v_mul_f32_e32 v10, v11, v6
		if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v10 = U(r0); }
		// 435: v_mul_f32_e32 v6, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v6 = U(r0); }
		// 436: v_mul_f32_e32 v9, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
		// 437: v_mul_f32_e32 v7, v6, v7
		if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v7 = U(r0); }
		// 438: v_mul_f32_e32 v6, v6, v8
		if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v6 = U(r0); }
	}
	// 439: v_mul_f32_e32 v43, v9, v34
	if (ex) { float r0 = esc_fmul(F(v9), F(v34)); v43 = U(r0); }
	// 440: v_mul_f32_e32 v33, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v33 = U(r0); }
	// 441: v_mul_f32_e32 v44, v6, v34
	if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v44 = U(r0); }
	// 442: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 443: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 444: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 445: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	m4 = ex; // 446: s_mov_b64 s[4:5], exec
	ex = ex && (F(s80) < F(v31)); // 447: v_cmpx_lt_f32_e32 s80, v31
	// 449: s_load_dword vcc_lo, s[64:65], 0x1cc
	s106 = ubo(51);
	// 450: s_load_dwordx4 s[0:3], s[64:65], 0x1b0
	s0 = ubo(52);
	s1 = ubo(53);
	s2 = ubo(54);
	// 452: v_mov_b32_e32 v6, vcc_lo
	if (ex) { v6 = s106; }
	// 453: v_mov_b32_e32 v8, s0
	if (ex) { v8 = s0; }
	// 454: v_mov_b32_e32 v9, s1
	if (ex) { v9 = s1; }
	// 455: v_mov_b32_e32 v7, s2
	if (ex) { v7 = s2; }
	ex = m4; // 456: s_mov_b64 exec, s[4:5]
	s20 = 0x3f800000u; // 457: s_mov_b32 s20, 1.0
	// 458: v_mac_f32_e64 v47, v30, -v47
	if (ex) { precise float r0 = F(v30) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 459: v_add_f32_e32 v11, v30, v4
	if (ex) { float r0 = esc_fadd(F(v30), F(v4)); v11 = U(r0); }
	// 460: v_mac_f32_e64 v40, v30, -v40
	if (ex) { precise float r0 = F(v30) * (-F(v40)); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 461: v_sub_f32_e32 v8, v8, v42
	if (ex) { float r0 = esc_fsub(F(v8), F(v42)); v8 = U(r0); }
	// 462: v_sub_f32_e32 v10, v9, v45
	if (ex) { float r0 = esc_fsub(F(v9), F(v45)); v10 = U(r0); }
	// 463: v_mul_f32_e32 v13, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v13 = U(r0); }
	// 464: v_mac_f32_e64 v11, v30, -v4
	if (ex) { precise float r0 = F(v30) * (-F(v4)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 465: v_sub_f32_e32 v4, v7, v12
	if (ex) { float r0 = esc_fsub(F(v7), F(v12)); v4 = U(r0); }
	// 466: v_sub_f32_e32 v6, v6, v46
	if (ex) { float r0 = esc_fsub(F(v6), F(v46)); v6 = U(r0); }
	m106 = ex && (F(s80) < F(v32)); // 467: v_cmp_lt_f32_e32 vcc, s80, v32
	// 468: v_mac_f32_e32 v13, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 469: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 470: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 471: v_mac_f32_e32 v42, v8, v30
	if (ex) { precise float r0 = F(v8) * F(v30); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 472: v_mac_f32_e32 v45, v10, v30
	if (ex) { precise float r0 = F(v10) * F(v30); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 473: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 474: v_mac_f32_e32 v12, v4, v30
	if (ex) { precise float r0 = F(v4) * F(v30); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 475: v_mac_f32_e32 v46, v6, v30
	if (ex) { precise float r0 = F(v6) * F(v30); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 476: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 477: v_mac_f32_e64 v41, v30, -v41
	if (ex) { precise float r0 = F(v30) * (-F(v41)); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 478: v_mac_f32_e64 v48, v30, -v48
	if (ex) { precise float r0 = F(v30) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 479: v_rsq_f32_e32 v30, v13
	if (ex) { v30 = U(inversesqrt(flush(F(v13)))); }
	// 480: v_mul_f32_e32 v34, v30, v47
	if (ex) { float r0 = esc_fmul(F(v30), F(v47)); v34 = U(r0); }
	// 481: v_mul_f32_e32 v32, v30, v40
	if (ex) { float r0 = esc_fmul(F(v30), F(v40)); v32 = U(r0); }
	// 482: v_mul_f32_e32 v30, v30, v11
	if (ex) { float r0 = esc_fmul(F(v30), F(v11)); v30 = U(r0); }
	bool c482 = subgroupAny(m106); // 483: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c482) {
		// 484: s_load_dwordx2 s[12:13], s[64:65], 0x240
		s12 = ubo(55);
		s13 = ubo(56);
		// 486: s_load_dwordx2 s[14:15], s[64:65], 0x220
		s14 = ubo(57);
		s15 = ubo(58);
		// 487: s_load_dwordx2 s[16:17], s[64:65], 0x210
		s16 = ubo(59);
		s17 = ubo(60);
		// 488: s_load_dword vcc_lo, s[64:65], 0x218
		s106 = ubo(61);
		// 489: s_load_dwordx4 s[8:11], s[64:65], 0x200
		s8 = ubo(62);
		s9 = ubo(63);
		s10 = ubo(64);
		// 490: s_load_dword s20, s[64:65], 0x230
		s20 = ubo(65);
		// 492: v_mad_f32 v6, s18, s12, v14
		if (ex) { precise float r0 = F(s18) * F(s12); precise float r1 = r0 + F(v14); v6 = U(r1); }
		// 493: v_mad_f32 v7, s18, s13, v15
		if (ex) { precise float r0 = F(s18) * F(s13); precise float r1 = r0 + F(v15); v7 = U(r1); }
		// 494: v_mul_f32_e32 v37, s14, v30
		if (ex) { float r0 = esc_fmul(F(s14), F(v30)); v37 = U(r0); }
		// 495: v_sub_f32_sdwa v36, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v36 = U(r0); }
		// 496: v_mul_f32_sdwa v15, s19, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s8)); v15 = U(r0); }
		// 497: v_mul_f32_sdwa v14, s19, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s9)); v14 = U(r0); }
		// 498: image_sample v[6:7], v[6:7], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 499: v_mul_f32_sdwa v35, s19, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s10)); v35 = U(r0); }
		// 500: v_rcp_f32_e32 v36, v36
		if (ex) { v36 = U((1.0 / flush(F(v36)))); }
		// 502: v_mad_f32 v38, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 503: v_mad_f32 v7, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
		// 504: v_mul_f32_e32 v6, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v6 = U(r0); }
		// 505: v_mac_f32_e32 v6, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 506: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 507: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 508: v_sqrt_f32_e32 v6, v6
		if (ex) { v6 = U(sqrt(flush(F(v6)))); }
		// 509: v_mul_f32_e32 v11, v6, v34
		if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v11 = U(r0); }
		// 510: v_mul_f32_e32 v13, v6, v32
		if (ex) { float r0 = esc_fmul(F(v6), F(v32)); v13 = U(r0); }
		// 511: v_madak_f32 v6, v6, v30, 0x358637bd
		if (ex) { precise float r0 = F(v6) * F(v30); precise float r1 = r0 + F(0x358637bdu); v6 = U(r1); }
		// 512: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 513: v_mac_f32_e32 v13, v7, v37
		if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 514: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 515: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 516: v_mac_f32_e32 v37, v6, v6
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 517: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 518: v_mul_f32_e32 v39, s15, v37
		if (ex) { float r0 = esc_fmul(F(s15), F(v37)); v39 = U(r0); }
		// 519: v_mad_f32 v6, v6, v37, -1.0
		if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 520: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 521: v_mul_f32_e32 v7, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v7 = U(r0); }
		// 522: v_mad_f32 v6, s15, v6, 1.0
		if (ex) { precise float r0 = F(s15) * F(v6); precise float r1 = r0 + F(0x3f800000u); v6 = U(r1); }
		// 523: v_mul_f32_e32 v39, v28, v37
		if (ex) { float r0 = esc_fmul(F(v28), F(v37)); v39 = U(r0); }
		// 524: v_mul_f32_e32 v38, v21, v37
		if (ex) { float r0 = esc_fmul(F(v21), F(v37)); v38 = U(r0); }
		// 525: v_mul_f32_e32 v11, v20, v37
		if (ex) { float r0 = esc_fmul(F(v20), F(v37)); v11 = U(r0); }
		// 526: v_mad_f32 v13, v26, v7, v39
		if (ex) { precise float r0 = F(v26) * F(v7); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 527: v_mad_f32 v39, v29, v7, v38
		if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v38); v39 = U(r1); }
		// 528: v_mac_f32_e32 v11, v7, v23
		if (ex) { precise float r0 = F(v7) * F(v23); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 529: v_mac_f32_e32 v13, v6, v18
		if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 530: v_mac_f32_e32 v39, v6, v55
		if (ex) { precise float r0 = F(v6) * F(v55); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 531: v_mac_f32_e32 v11, v6, v19
		if (ex) { precise float r0 = F(v6) * F(v19); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 532: v_mul_f32_e32 v6, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v6 = U(r0); }
		// 533: v_mul_f32_e32 v7, v13, v27
		if (ex) { float r0 = esc_fmul(F(v13), F(v27)); v7 = U(r0); }
		// 534: v_mac_f32_e32 v6, v39, v39
		if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 535: v_mac_f32_e32 v7, v24, v39
		if (ex) { precise float r0 = F(v24) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 536: v_mad_f32 v24, v11, v11, v6
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v6); v24 = U(r1); }
		// 537: v_mad_f32 v6, v11, v25, v7
		if (ex) { precise float r0 = F(v11) * F(v25); precise float r1 = r0 + F(v7); v6 = U(r1); }
		// 538: v_rsq_f32_e32 v7, v24
		if (ex) { v7 = U(inversesqrt(flush(F(v24)))); }
		// 539: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 540: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 541: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 542: v_mul_f32_e32 v6, s16, v6
		if (ex) { float r0 = esc_fmul(F(s16), F(v6)); v6 = U(r0); }
		// 543: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 544: v_add_f32_sdwa v6, -s17, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v6))); v6 = U(r0); }
		// 545: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 546: v_mul_f32_sdwa v7, v36, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v36), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 547: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 548: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 549: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 550: v_mul_f32_e32 v7, v15, v6
		if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v7 = U(r0); }
		// 551: v_mul_f32_e32 v36, v14, v6
		if (ex) { float r0 = esc_fmul(F(v14), F(v6)); v36 = U(r0); }
		// 552: v_mul_f32_e32 v6, v35, v6
		if (ex) { float r0 = esc_fmul(F(v35), F(v6)); v6 = U(r0); }
	}
	// 553: v_mul_f32_e32 v15, v28, v34
	if (ex) { float r0 = esc_fmul(F(v28), F(v34)); v15 = U(r0); }
	// 554: v_mul_f32_e32 v24, v21, v34
	if (ex) { float r0 = esc_fmul(F(v21), F(v34)); v24 = U(r0); }
	// 555: v_mul_f32_e32 v25, v20, v34
	if (ex) { float r0 = esc_fmul(F(v20), F(v34)); v25 = U(r0); }
	// 556: v_interp_p1_f32_e32 v22, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 557: v_interp_p1_f32_e32 v14, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 558: v_mad_f32 v21, v26, v32, v15
	if (ex) { precise float r0 = F(v26) * F(v32); precise float r1 = r0 + F(v15); v21 = U(r1); }
	// 559: v_mad_f32 v15, v29, v32, v24
	if (ex) { precise float r0 = F(v29) * F(v32); precise float r1 = r0 + F(v24); v15 = U(r1); }
	// 560: v_mac_f32_e32 v25, v32, v23
	if (ex) { precise float r0 = F(v32) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	if (ex) v22 = iattr(0, 2); // 561: v_interp_p2_f32_e32 v22, v1, attr0.z
	// 562: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 563: v_mac_f32_e32 v21, v30, v18
	if (ex) { precise float r0 = F(v30) * F(v18); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 564: v_mac_f32_e32 v15, v30, v55
	if (ex) { precise float r0 = F(v30) * F(v55); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v14 = iattr(0, 1); // 565: v_interp_p2_f32_e32 v14, v1, attr0.y
	// 566: v_rcp_f32_e32 v23, v22
	if (ex) { v23 = U((1.0 / flush(F(v22)))); }
	// 567: v_mad_f32 v22, v19, v30, v25
	if (ex) { precise float r0 = F(v19) * F(v30); precise float r1 = r0 + F(v25); v22 = U(r1); }
	// 568: v_mul_f32_e32 v25, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v25 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 569: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 570: v_mad_f32 v1, v5, s20, -v5
	if (ex) { precise float r0 = F(v5) * F(s20); precise float r1 = r0 + (-F(v5)); v1 = U(r1); }
	// 571: v_mul_f32_e32 v24, v23, v14
	if (ex) { float r0 = esc_fmul(F(v23), F(v14)); v24 = U(r0); }
	// 572: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(66);
	// 573: v_mac_f32_e32 v25, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 574: v_mul_f32_e32 v0, v23, v0
	if (ex) { float r0 = esc_fmul(F(v23), F(v0)); v0 = U(r0); }
	// 575: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(67);
	s1 = ubo(68);
	// 576: v_mad_f32 v14, v17, v1, v5
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v5); v14 = U(r1); }
	// 577: v_mad_f32 v1, -0.5, v24, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 578: v_mac_f32_e32 v25, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 579: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 580: v_mac_f32_e32 v43, v17, v7
	if (ex) { precise float r0 = F(v17) * F(v7); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 581: v_mac_f32_e32 v33, v17, v36
	if (ex) { precise float r0 = F(v17) * F(v36); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 583: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 584: v_rsq_f32_e32 v7, v25
	if (ex) { v7 = U(inversesqrt(flush(F(v25)))); }
	// 585: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 586: v_mac_f32_e32 v44, v17, v6
	if (ex) { precise float r0 = F(v17) * F(v6); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 587: v_mul_f32_sdwa v6, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m2 = ex; // 588: s_mov_b64 s[2:3], exec
	// 589: v_mul_f32_e32 v13, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v13 = U(r0); }
	// 590: v_mul_f32_e32 v17, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v17 = U(r0); }
	// 591: v_mul_f32_e32 v11, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v11 = U(r0); }
	// 592: v_mad_f32 v2, |v7|, |v15|, |v13|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v15)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 593: v_mac_f32_e64 v2, |v22|, |v7|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 594: v_rcp_f32_e32 v7, v2
	if (ex) { v7 = U((1.0 / flush(F(v2)))); }
	// 595: v_mul_f32_e32 v15, v7, v17
	if (ex) { float r0 = esc_fmul(F(v7), F(v17)); v15 = U(r0); }
	// 596: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 597: v_mul_f32_e32 v11, v7, v11
	if (ex) { float r0 = esc_fmul(F(v7), F(v11)); v11 = U(r0); }
	// 598: v_mov_b32_e32 v7, v13
	if (ex) { v7 = v13; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 599: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 601: v_cmp_le_f32_e32 vcc, 0, v13
	// 602: v_add_f32_sdwa v7, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v7 = U(r0); }
	// 603: v_add_f32_sdwa v13, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v13 = U(r0); }
	// 604: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 605: v_cmp_le_f32_e32 vcc, 0, v11
	// 606: v_cndmask_b32_sdwa v11, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v13))) : v13); }
	ex = m2; // 607: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 608: s_bfm_b32 vcc_lo, 4, 20
	// 609: v_max_f32_sdwa v13, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v13 = U(cl); }
	// 610: v_fma_f32 v16, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 611: v_max_f32_sdwa v15, 0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v41)), 0.0, 1.0); v15 = U(cl); }
	// 612: v_log_f32_sdwa v12, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v12))))); }
	// 613: v_log_f32_sdwa v11, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v45))))); }
	// 614: v_mad_f32 v10, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 615: v_mad_f32 v17, 0x457ff000, v16, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 616: v_mad_f32 v13, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 617: v_mul_f32_e32 v15, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v15 = U(r0); }
	// 618: v_add_f32_sdwa v12, |v18|, |v55| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v55))); v12 = U(r0); }
	// 619: v_cvt_u32_f32_e32 v16, v10
	if (ex) { v16 = cvt_u32(F(v10)); }
	// 620: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 621: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 622: v_cvt_u32_f32_e32 v13, v17
	if (ex) { v13 = cvt_u32(F(v17)); }
	// 623: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 624: v_lshl_or_b32 v21, v16, 4, 1
	if (ex) { v21 = ((v16 << (0x00000004u & 31u)) | 0x00000001u); }
	// 625: v_mul_f32_e32 v17, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v17 = U(r0); }
	// 626: v_mul_f32_e32 v14, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v14 = U(r0); }
	// 627: v_log_f32_sdwa v9, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v42))))); }
	// 628: v_add_f32_sdwa v16, v12, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v19))); v16 = U(r0); }
	// 629: v_and_b32_e32 v21, 0xfffff0ff, v21
	if (ex) { v21 = (0xfffff0ffu & v21); }
	// 630: v_and_b32_e32 v11, 0xfff, v13
	if (ex) { v11 = (0x00000fffu & v13); }
	// 631: v_mad_f32 v12, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 632: v_mul_f32_e32 v7, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v7 = U(r0); }
	// 633: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 634: v_lshl_or_b32 v15, v10, 8, v21
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v21); }
	// 635: v_exp_f32_e32 v10, v14
	if (ex) { v10 = U(exp2(flush(F(v14)))); }
	// 636: v_mul_f32_e32 v14, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v14 = U(r0); }
	// 637: v_rcp_f32_e32 v9, v16
	if (ex) { v9 = U((1.0 / flush(F(v16)))); }
	// 638: v_max_f32_sdwa v8, 0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v48)), 0.0, 1.0); v8 = U(cl); }
	// 639: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 640: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 641: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 642: v_max_f32_sdwa v4, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v4 = U(cl); }
	// 643: v_cvt_pk_u8_f32 v7, v7, 2, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v13); }
	// 644: v_mul_f32_e32 v13, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v13 = U(r0); }
	// 645: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 646: v_mul_f32_e32 v10, v9, v19
	if (ex) { float r0 = esc_fmul(F(v9), F(v19)); v10 = U(r0); }
	// 647: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 648: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 649: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 650: v_mul_f32_e32 v16, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v16 = U(r0); }
	// 651: v_cvt_pk_u8_f32 v13, v13, 1, v7
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v7); }
	// 652: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 653: v_mul_f32_e32 v12, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v12 = U(r0); }
	// 654: v_cvt_pk_u8_f32 v4, v8, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v15); }
	// 655: v_cvt_pk_u8_f32 v7, v16, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v16), 0x00000003u, v11); }
	// 656: v_mul_f32_e32 v9, v9, v55
	if (ex) { float r0 = esc_fmul(F(v9), F(v55)); v9 = U(r0); }
	// 657: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 658: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 659: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 661: v_cmp_le_f32_e32 vcc, 0, v12
	// 662: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 663: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 664: v_cmp_le_f32_e32 vcc, 0, v9
	// 665: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 666: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 667: s_mov_b64 exec, s[2:3]
	// 668: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 669: v_mul_f32_e32 v5, 0x3a83126f, v33
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v33)); v5 = U(r0); }
	// 670: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 671: v_mul_f32_e32 v3, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v3 = U(r0); }
	// 672: v_max_f32_sdwa v11, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v11 = U(cl); }
	// 673: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 674: v_mul_f32_e32 v6, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v6 = U(r0); }
	// 675: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 676: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 677: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 678: v_cvt_pkrtz_f16_f32_e32 v1, v6, v5
	if (ex) { v1 = pkrtz(F(v6), F(v5)); }
	// 679: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 680: v_cvt_u32_f32_e32 v6, v2
	if (ex) { v6 = cvt_u32(F(v2)); }
	// 681: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 682: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 683: v_lshlrev_b32_sdwa v3, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 684: v_and_or_b32 v3, 0xff, v6, v3
	if (ex) { v3 = ((0x000000ffu & v6) | v3); }
	// 685: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 686: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m66; // 687: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 688: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 689: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 690: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 691: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 692: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 693: exp mrt5 v1, v1, v2, v2 done compr
}
