// GENERADO por tools/rn/escena/gen.py desde e9aab451080b1551 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx2 vcc, s[62:63], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 12: s_load_dwordx2 s[72:73], s[64:65], 0x74
	s72 = ubo(2);
	s73 = ubo(3);
	// 15: s_load_dwordx2 s[70:71], s[64:65], 0xc8
	s70 = ubo(4);
	s71 = ubo(5);
	// 16: s_load_dwordx2 s[66:67], s[64:65], 0x104
	s66 = ubo(6);
	s67 = ubo(7);
	// 17: s_load_dwordx2 s[74:75], s[64:65], 0x50
	s74 = ubo(8);
	s75 = ubo(9);
	// 18: s_load_dword s76, s[64:65], 0x38
	s76 = ubo(10);
	// 19: s_load_dword s77, s[62:63], 0x6b8
	s77 = ubo(11);
	// 20: s_load_dword s78, s[62:63], 0x970
	s78 = ubo(12);
	// 21: s_load_dword s79, s[64:65], 0x130
	s79 = ubo(13);
	m60 = ex; // 22: s_mov_b64 s[60:61], exec
	ex = esc_exec_vivo(); // 23: s_wqm_b64 exec, exec
	if (ex) v6 = imov(1, 1, 2); // 24: v_interp_mov_f32_e32 v6, p0, attr1.y
	if (ex) v8 = imov(1, 1, 0); // 25: v_interp_mov_f32_e32 v8, p10, attr1.y
	if (ex) v4 = imov(1, 1, 1); // 26: v_interp_mov_f32_e32 v4, p20, attr1.y
	if (ex) v5 = imov(1, 3, 2); // 27: v_interp_mov_f32_e32 v5, p0, attr1.w
	if (ex) v7 = imov(1, 3, 1); // 28: v_interp_mov_f32_e32 v7, p20, attr1.w
	if (ex) v9 = imov(1, 3, 0); // 29: v_interp_mov_f32_e32 v9, p10, attr1.w
	// 30: v_fma_mix_f32 v10, 1.0, v8, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 31: v_fma_mix_f32 v11, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v11 = U(r0); }
	// 32: v_fma_mix_f32 v13, 1.0, v8, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v6))); v13 = U(r0); }
	// 33: v_fma_mix_f32 v8, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v8 = U(r0); }
	// 34: v_fma_mix_f32 v4, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v4 = U(r0); }
	// 35: v_fma_mix_f32 v12, v0, v10, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v6 >> 16u))); v12 = U(r0); }
	if (ex) v22 = imov(3, 0, 2); // 36: v_interp_mov_f32_e32 v22, p0, attr3.x
	// 37: v_fma_mix_f32 v13, v0, v13, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v6)); v13 = U(r0); }
	if (ex) v19 = imov(3, 0, 0); // 38: v_interp_mov_f32_e32 v19, p10, attr3.x
	// 39: v_fma_mix_f32 v14, v0, v4, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v5)); v14 = U(r0); }
	// 40: v_mac_f32_e32 v12, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	if (ex) v11 = imov(3, 1, 0); // 41: v_interp_mov_f32_e32 v11, p10, attr3.y
	// 42: v_mac_f32_e32 v13, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v8 = imov(1, 2, 1); // 43: v_interp_mov_f32_e32 v8, p20, attr1.z
	if (ex) v16 = imov(3, 1, 2); // 44: v_interp_mov_f32_e32 v16, p0, attr3.y
	// 45: v_add_f32_e32 v12, vcc_hi, v12
	if (ex) { float r0 = esc_fadd(F(s107), F(v12)); v12 = U(r0); }
	// 46: v_fma_mix_f32 v10, 1.0, v9, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v5 >> 16u)))); v10 = U(r0); }
	// 47: v_fma_mix_f32 v9, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v9 = U(r0); }
	// 48: v_fma_mix_f32 v26, 1.0, v19, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v22 >> 16u)))); v26 = U(r0); }
	if (ex) v21 = imov(3, 3, 2); // 49: v_interp_mov_f32_e32 v21, p0, attr3.w
	if (ex) v24 = imov(3, 3, 0); // 50: v_interp_mov_f32_e32 v24, p10, attr3.w
	// 51: v_fma_mix_f32 v6, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v6 = U(r0); }
	if (ex) v7 = imov(1, 2, 0); // 52: v_interp_mov_f32_e32 v7, p10, attr1.z
	// 53: v_mac_f32_e32 v14, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 54: v_add_f32_e32 v4, vcc_lo, v13
	if (ex) { float r0 = esc_fadd(F(s106), F(v13)); v4 = U(r0); }
	if (ex) v27 = imov(3, 0, 1); // 55: v_interp_mov_f32_e32 v27, p20, attr3.x
	// 56: v_sub_f32_e32 v9, vcc_hi, v12
	if (ex) { float r0 = esc_fsub(F(s107), F(v12)); v9 = U(r0); }
	// 57: s_load_dword vcc_hi, s[62:63], 0x2d8
	s107 = ubo(14);
	// 58: v_fma_mix_f32 v17, 1.0, v11, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v16 >> 16u)))); v17 = U(r0); }
	// 59: v_fma_mix_f32 v15, v0, v10, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v5 >> 16u))); v15 = U(r0); }
	if (ex) v5 = imov(1, 2, 2); // 60: v_interp_mov_f32_e32 v5, p0, attr1.z
	// 61: v_fma_mix_f32 v18, 1.0, v11, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v16))); v18 = U(r0); }
	if (ex) v11 = imov(3, 1, 1); // 62: v_interp_mov_f32_e32 v11, p20, attr3.y
	// 63: v_fma_mix_f32 v43, v0, v17, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v16 >> 16u))); v43 = U(r0); }
	// 64: v_fma_mix_f32 v17, 1.0, v19, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v22))); v17 = U(r0); }
	// 65: v_fma_mix_f32 v12, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v12 = U(r0); }
	// 66: v_fma_mix_f32 v10, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v10 = U(r0); }
	// 67: v_fma_mix_f32 v25, 1.0, v11, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v16))); v25 = U(r0); }
	// 68: v_fma_mix_f32 v20, 1.0, v11, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v16 >> 16u)))); v20 = U(r0); }
	// 69: v_fma_mix_f32 v17, v0, v17, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v22)); v17 = U(r0); }
	// 70: v_fma_mix_f32 v13, v0, v12, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v5 >> 16u))); v13 = U(r0); }
	// 71: v_fma_mix_f32 v12, v0, v10, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v5)); v12 = U(r0); }
	// 72: v_sub_f32_e32 v10, vcc_lo, v4
	if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v10 = U(r0); }
	// 73: s_load_dword vcc_lo, s[64:65], 0xb8
	s106 = ubo(15);
	// 74: v_mac_f32_e32 v15, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 75: v_fma_mix_f32 v6, 1.0, v8, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v5))); v6 = U(r0); }
	// 76: v_fma_mix_f32 v5, 1.0, v8, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v5 >> 16u)))); v5 = U(r0); }
	// 77: v_fma_mix_f32 v18, v0, v18, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v16)); v18 = U(r0); }
	// 78: v_fma_mix_f32 v16, 1.0, v27, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v22))); v16 = U(r0); }
	// 79: v_mac_f32_e32 v43, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 80: v_mac_f32_e32 v12, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 81: v_mac_f32_e32 v13, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 82: v_fma_mix_f32 v20, 1.0, v27, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v22 >> 16u)))); v20 = U(r0); }
	// 83: v_fma_mix_f32 v27, v0, v26, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v22 >> 16u))); v27 = U(r0); }
	if (ex) v26 = imov(3, 3, 1); // 84: v_interp_mov_f32_e32 v26, p20, attr3.w
	// 86: v_add_f32_e32 v11, vcc_hi, v12
	if (ex) { float r0 = esc_fadd(F(s107), F(v12)); v11 = U(r0); }
	// 87: image_sample v[7:8], v[13:14], s[16:23], s[56:59] dmask:0x6 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[1]); v8 = U(r[2]); } }
	// 88: image_sample v[4:6], v[13:14], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 89: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 90: s_load_dword vcc_lo, s[64:65], 0x68
	s106 = ubo(16);
	// 91: v_sub_f32_e32 v11, vcc_hi, v11
	if (ex) { float r0 = esc_fsub(F(s107), F(v11)); v11 = U(r0); }
	// 92: v_mad_f32 v16, v1, v16, v17
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v17); v16 = U(r1); }
	// 93: v_mad_f32 v17, v1, v20, v27
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v27); v17 = U(r1); }
	// 94: v_fma_mix_f32 v27, 1.0, v24, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v21 >> 16u)))); v27 = U(r0); }
	if (ex) v20 = imov(3, 2, 2); // 95: v_interp_mov_f32_e32 v20, p0, attr3.z
	s107 = 0x3d4ccccdu; // 96: s_mov_b32 vcc_hi, 0x3d4ccccd
	m6 = ex && (F(s77) >= F(0x00000000u)); // 97: v_cmp_ge_f32_sdwa s[6:7], s77, 0 src0_sel:DWORD src1_sel:DWORD
	// 98: v_max_f32_sdwa v34, vcc_hi, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = U(fmax_e(F(s107), F(s66))); }
	// 99: v_fma_mix_f32 v29, v0, v27, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v21 >> 16u))); v29 = U(r0); }
	if (ex) v27 = imov(3, 2, 1); // 100: v_interp_mov_f32_e32 v27, p20, attr3.z
	// 101: v_mac_f32_e32 v18, v25, v1
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 102: v_fma_mix_f32 v25, 1.0, v24, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v21))); v25 = U(r0); }
	// 103: v_fma_mix_f32 v24, 1.0, v26, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v21 >> 16u)))); v24 = U(r0); }
	// 104: v_fma_mix_f32 v26, 1.0, v26, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v21))); v26 = U(r0); }
	// 105: v_fma_mix_f32 v32, 1.0, v27, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v20 >> 16u)))); v32 = U(r0); }
	// 106: v_mul_f32_sdwa v22, s78, s75 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s78), F(s75)); v22 = U(r0); }
	// 107: v_fma_mix_f32 v19, v0, v25, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v21)); v19 = U(r0); }
	if (ex) v25 = imov(3, 2, 0); // 108: v_interp_mov_f32_e32 v25, p10, attr3.z
	// 109: v_mac_f32_e32 v29, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 110: v_fma_mix_f32 v21, 1.0, v27, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v20))); v21 = U(r0); }
	// 111: v_max_f32_sdwa v27, vcc_hi, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = U(fmax_e(F(s107), F(s70))); }
	// 112: v_mac_f32_e32 v19, v26, v1
	if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 113: v_fma_mix_f32 v28, 1.0, v25, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v20 >> 16u)))); v28 = U(r0); }
	// 114: v_fma_mix_f32 v25, 1.0, v25, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v20))); v25 = U(r0); }
	// 115: v_mul_f32_e32 v42, v17, v18
	if (ex) { float r0 = esc_fmul(F(v17), F(v18)); v42 = U(r0); }
	// 116: v_rcp_f32_e32 v27, v27
	if (ex) { v27 = U((1.0 / flush(F(v27)))); }
	// 117: image_sample v24, [v19, v29], s[24:31], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v29))); if (ex) { v24 = U(r[0]); } }
	// 118: v_mul_f32_e32 v19, v10, v10
	if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v19 = U(r0); }
	// 119: v_fma_mix_f32 v29, v0, v25, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v20)); v29 = U(r0); }
	if (ex) v23 = imov(2, 0, 2); // 120: v_interp_mov_f32_e32 v23, p0, attr2.x
	m16 = ex && !(F(s79) <= F(s76)); // 121: v_cmp_nle_f32_sdwa s[16:17], s79, s76 src0_sel:DWORD src1_sel:DWORD
	// 122: v_fma_mix_f32 v20, v0, v28, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v20 >> 16u))); v20 = U(r0); }
	// 123: v_mac_f32_e32 v19, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 125: v_rcp_f32_e32 v28, vcc_lo
	if (ex) { v28 = U((1.0 / flush(F(s106)))); }
	// 126: v_mad_f32 v21, v1, v21, v29
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v29); v21 = U(r1); }
	// 127: v_mul_f32_e32 v29, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v29 = U(r0); }
	// 128: s_load_dword vcc_lo, s[64:65], 0xf8
	s106 = ubo(17);
	// 129: v_mac_f32_e32 v19, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 130: v_cvt_f32_i32_e32 v23, v23
	if (ex) { v23 = U(float(int(v23))); }
	// 131: v_mul_f32_e32 v41, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v41 = U(r0); }
	// 132: v_mac_f32_e32 v29, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 134: v_mad_f32 v8, 2.0, s71, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 135: v_rsq_f32_e32 v19, v19
	if (ex) { v19 = U(inversesqrt(flush(F(v19)))); }
	// 136: v_mad_f32 v7, 2.0, s67, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 138: v_mad_f32 v26, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 139: v_mac_f32_e32 v29, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 140: v_add_f32_e32 v8, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v8 = U(r0); }
	// 141: v_mul_f32_e32 v35, v19, v10
	if (ex) { float r0 = esc_fmul(F(v19), F(v10)); v35 = U(r0); }
	// 142: v_mul_f32_e32 v10, v19, v9
	if (ex) { float r0 = esc_fmul(F(v19), F(v9)); v10 = U(r0); }
	// 143: v_mul_f32_e32 v33, v19, v11
	if (ex) { float r0 = esc_fmul(F(v19), F(v11)); v33 = U(r0); }
	// 144: v_mul_f32_sdwa v11, s72, v28 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s72), F(v28)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 145: v_add_f32_e32 v30, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v30 = U(r0); }
	// 146: v_mul_f32_e32 v19, v35, v15
	if (ex) { float r0 = esc_fmul(F(v35), F(v15)); v19 = U(r0); }
	// 147: v_mul_f32_sdwa v7, v12, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v12), F(v8)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 148: v_rsq_f32_e32 v35, v29
	if (ex) { v35 = U(inversesqrt(flush(F(v29)))); }
	// 149: v_mul_f32_e32 v40, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v40 = U(r0); }
	// 150: v_mad_f32 v25, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v25 = U(r1); }
	// 151: image_sample v[4:5], v[13:14], s[8:15], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 152: v_mac_f32_e32 v19, v16, v10
	if (ex) { precise float r0 = F(v16) * F(v10); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 153: v_add_f32_e32 v31, s70, v7
	if (ex) { float r0 = esc_fadd(F(s70), F(v7)); v31 = U(r0); }
	// 154: image_sample v[7:9], v[13:14], s[32:39], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 155: v_mac_f32_e32 v40, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 156: v_mul_f32_e32 v36, s73, v11
	if (ex) { float r0 = esc_fmul(F(s73), F(v11)); v36 = U(r0); }
	// 157: image_sample v[10:12], v[13:14], s[40:47], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 158: v_mac_f32_e32 v19, v17, v33
	if (ex) { precise float r0 = F(v17) * F(v33); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 159: v_add_f32_sdwa v31, -1.0, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 160: v_rcp_f32_e32 v28, v34
	if (ex) { v28 = U((1.0 / flush(F(v34)))); }
	// 161: v_sub_f32_e32 v37, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v37 = U(r0); }
	// 162: v_mac_f32_e64 v41, -v17, v43
	if (ex) { precise float r0 = (-F(v17)) * F(v43); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 163: v_mul_f32_sdwa v19, v35, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v19)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 164: v_mul_f32_e32 v35, v15, v43
	if (ex) { float r0 = esc_fmul(F(v15), F(v43)); v35 = U(r0); }
	// 165: v_mov_b32_e32 v34, 1.0
	if (ex) { v34 = 0x3f800000u; }
	// 166: v_max_f32_e32 v37, 0, v37
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v37))); }
	// 167: v_mac_f32_e32 v20, v32, v1
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 169: v_rcp_f32_e32 v32, vcc_lo
	if (ex) { v32 = U((1.0 / flush(F(s106)))); }
	// 170: v_log_f32_e32 v39, v19
	if (ex) { v39 = U(log2(flush(F(v19)))); }
	m106 = ex && !(F(v36) <= F(s76)); // 171: v_cmp_nle_f32_sdwa vcc, v36, s76 src0_sel:DWORD src1_sel:DWORD
	// 172: v_add_f32_e32 v29, v40, v37
	if (ex) { float r0 = esc_fadd(F(v40), F(v37)); v29 = U(r0); }
	// 173: v_mad_f32 v19, v21, -v15, v42
	if (ex) { precise float r0 = F(v21) * (-F(v15)); precise float r1 = r0 + F(v42); v19 = U(r1); }
	// 174: v_mul_f32_sdwa v30, v32, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v32), F(v30)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 175: v_mac_f32_e64 v35, -v16, v18
	if (ex) { precise float r0 = (-F(v16)) * F(v18); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 176: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 177: v_rsq_f32_e32 v32, v29
	if (ex) { v32 = U(inversesqrt(flush(F(v29)))); }
	m68 = ex; // 178: s_mov_b64 s[68:69], exec
	// 179: v_add_f32_e32 v33, s66, v30
	if (ex) { float r0 = esc_fadd(F(s66), F(v30)); v33 = U(r0); }
	// 180: v_cndmask_b32_e32 v30, 0, v36, vcc
	if (ex) { v30 = (m106 ? v36 : 0x00000000u); }
	// 181: v_mul_f32_e32 v29, v23, v35
	if (ex) { float r0 = esc_fmul(F(v23), F(v35)); v29 = U(r0); }
	// 182: v_mul_f32_e32 v26, v32, v26
	if (ex) { float r0 = esc_fmul(F(v32), F(v26)); v26 = U(r0); }
	// 183: v_mul_f32_e32 v25, v32, v25
	if (ex) { float r0 = esc_fmul(F(v32), F(v25)); v25 = U(r0); }
	// 184: v_add_f32_sdwa v38, -1.0, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v33)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 185: v_mul_f32_e32 v33, v27, v31
	if (ex) { float r0 = esc_fmul(F(v27), F(v31)); v33 = U(r0); }
	// 186: v_mul_f32_e32 v27, v23, v19
	if (ex) { float r0 = esc_fmul(F(v23), F(v19)); v27 = U(r0); }
	// 187: v_mul_f32_e32 v31, v28, v38
	if (ex) { float r0 = esc_fmul(F(v28), F(v38)); v31 = U(r0); }
	// 188: v_mul_f32_e32 v38, s74, v39
	if (ex) { float r0 = esc_fmul(F(s74), F(v39)); v38 = U(r0); }
	// 189: v_sqrt_f32_e32 v39, v37
	if (ex) { v39 = U(sqrt(flush(F(v37)))); }
	// 191: v_cndmask_b32_e64 v37, v24, s77, s[6:7]
	if (ex) { v37 = (m6 ? s77 : v24); }
	// 192: v_mul_f32_e32 v28, v23, v41
	if (ex) { float r0 = esc_fmul(F(v23), F(v41)); v28 = U(r0); }
	m106 = ex && !(F(v31) <= F(s76)); // 193: v_cmp_nle_f32_sdwa vcc, v31, s76 src0_sel:DWORD src1_sel:DWORD
	// 194: v_exp_f32_e32 v38, v38
	if (ex) { v38 = U(exp2(flush(F(v38)))); }
	// 195: v_mul_f32_e32 v24, v32, v39
	if (ex) { float r0 = esc_fmul(F(v32), F(v39)); v24 = U(r0); }
	// 196: v_cndmask_b32_e64 v23, 0, s79, s[16:17]
	if (ex) { v23 = (m16 ? s79 : 0x00000000u); }
	// 197: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 198: v_cndmask_b32_e32 v32, 0, v31, vcc
	if (ex) { v32 = (m106 ? v31 : 0x00000000u); }
	// 199: v_mul_f32_e32 v42, v22, v38
	if (ex) { float r0 = esc_fmul(F(v22), F(v38)); v42 = U(r0); }
	m106 = ex && !(F(v37) <= F(s76)); // 200: v_cmp_nle_f32_sdwa vcc, v37, s76 src0_sel:DWORD src1_sel:DWORD
	// 201: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 203: v_mul_f32_e32 v10, v22, v10
	if (ex) { float r0 = esc_fmul(F(v22), F(v10)); v10 = U(r0); }
	// 204: v_mul_f32_e32 v22, v42, v11
	if (ex) { float r0 = esc_fmul(F(v42), F(v11)); v22 = U(r0); }
	// 205: v_mul_f32_e32 v42, v42, v12
	if (ex) { float r0 = esc_fmul(F(v42), F(v12)); v42 = U(r0); }
	// 206: v_cndmask_b32_e32 v36, 0, v37, vcc
	if (ex) { v36 = (m106 ? v37 : 0x00000000u); }
	// 207: v_mul_f32_e32 v10, v10, v38
	if (ex) { float r0 = esc_fmul(F(v10), F(v38)); v10 = U(r0); }
	m106 = ex && !(F(v33) <= F(s76)); // 208: v_cmp_nle_f32_sdwa vcc, v33, s76 src0_sel:DWORD src1_sel:DWORD
	// 209: v_mac_f32_e64 v22, v30, -v22
	if (ex) { precise float r0 = F(v30) * (-F(v22)); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 210: v_mac_f32_e64 v42, v30, -v42
	if (ex) { precise float r0 = F(v30) * (-F(v42)); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 211: v_mad_f32 v30, -v10, v30, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v30); precise float r1 = r0 + F(v10); v30 = U(r1); }
	// 212: v_cndmask_b32_e32 v35, 0, v33, vcc
	if (ex) { v35 = (m106 ? v33 : 0x00000000u); }
	ex = ex && (F(s76) < F(v37)); // 213: v_cmpx_lt_f32_e32 s76, v37
	// 215: s_load_dwordx2 vcc, s[64:65], 0x90
	s106 = ubo(18);
	s107 = ubo(19);
	// 217: v_mad_f32 v38, vcc_hi, v4, -v4
	if (ex) { precise float r0 = F(s107) * F(v4); precise float r1 = r0 + (-F(v4)); v38 = U(r1); }
	// 218: v_mad_f32 v34, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v34 = U(r1); }
	// 219: v_mad_f32 v11, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v11 = U(r1); }
	// 220: v_mad_f32 v10, vcc_lo, v9, -v9
	if (ex) { precise float r0 = F(s106) * F(v9); precise float r1 = r0 + (-F(v9)); v10 = U(r1); }
	// 221: v_mad_f32 v39, v37, v38, v4
	if (ex) { precise float r0 = F(v37) * F(v38); precise float r1 = r0 + F(v4); v39 = U(r1); }
	// 222: v_mad_f32 v34, v37, v34, v7
	if (ex) { precise float r0 = F(v37) * F(v34); precise float r1 = r0 + F(v7); v34 = U(r1); }
	// 223: v_mad_f32 v40, v37, v11, v8
	if (ex) { precise float r0 = F(v37) * F(v11); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 224: v_mad_f32 v41, v37, v10, v9
	if (ex) { precise float r0 = F(v37) * F(v10); precise float r1 = r0 + F(v9); v41 = U(r1); }
	ex = m68; // 225: s_mov_b64 exec, s[68:69]
	// 226: v_sub_f32_e32 v11, v34, v7
	if (ex) { float r0 = esc_fsub(F(v34), F(v7)); v11 = U(r0); }
	// 227: v_sub_f32_e32 v34, v40, v8
	if (ex) { float r0 = esc_fsub(F(v40), F(v8)); v34 = U(r0); }
	// 228: v_sub_f32_e32 v37, v41, v9
	if (ex) { float r0 = esc_fsub(F(v41), F(v9)); v37 = U(r0); }
	// 229: v_sub_f32_e32 v38, v39, v4
	if (ex) { float r0 = esc_fsub(F(v39), F(v4)); v38 = U(r0); }
	// 230: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 231: v_mac_f32_e32 v7, v11, v36
	if (ex) { precise float r0 = F(v11) * F(v36); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 232: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 233: v_mac_f32_e32 v8, v34, v36
	if (ex) { precise float r0 = F(v34) * F(v36); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 234: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 235: v_mac_f32_e32 v9, v37, v36
	if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 236: v_mac_f32_e32 v4, v38, v36
	if (ex) { precise float r0 = F(v38) * F(v36); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 237: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	ex = ex && (F(s76) < F(v33)); // 238: v_cmpx_lt_f32_e32 s76, v33
	// 240: s_load_dword vcc_lo, s[64:65], 0xbc
	s106 = ubo(20);
	// 241: s_load_dwordx4 s[0:3], s[64:65], 0xa0
	s0 = ubo(21);
	s1 = ubo(22);
	s2 = ubo(23);
	// 243: v_mov_b32_e32 v10, vcc_lo
	if (ex) { v10 = s106; }
	// 244: v_mov_b32_e32 v11, s0
	if (ex) { v11 = s0; }
	// 245: v_mov_b32_e32 v36, s1
	if (ex) { v36 = s1; }
	// 246: v_mov_b32_e32 v34, s2
	if (ex) { v34 = s2; }
	ex = m68; // 247: s_mov_b64 exec, s[68:69]
	m106 = m68; // 248: s_mov_b64 vcc, s[68:69]
	// 249: v_sub_f32_e32 v11, v11, v7
	if (ex) { float r0 = esc_fsub(F(v11), F(v7)); v11 = U(r0); }
	// 250: v_sub_f32_e32 v33, v36, v8
	if (ex) { float r0 = esc_fsub(F(v36), F(v8)); v33 = U(r0); }
	// 251: v_sub_f32_e32 v34, v34, v9
	if (ex) { float r0 = esc_fsub(F(v34), F(v9)); v34 = U(r0); }
	// 252: v_sub_f32_e32 v36, v10, v4
	if (ex) { float r0 = esc_fsub(F(v10), F(v4)); v36 = U(r0); }
	// 253: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 254: v_mad_f32 v37, v35, v11, v7
	if (ex) { precise float r0 = F(v35) * F(v11); precise float r1 = r0 + F(v7); v37 = U(r1); }
	// 255: v_mad_f32 v38, v35, v33, v8
	if (ex) { precise float r0 = F(v35) * F(v33); precise float r1 = r0 + F(v8); v38 = U(r1); }
	// 256: v_mad_f32 v34, v35, v34, v9
	if (ex) { precise float r0 = F(v35) * F(v34); precise float r1 = r0 + F(v9); v34 = U(r1); }
	// 257: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 258: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 259: v_mac_f32_e32 v4, v36, v35
	if (ex) { precise float r0 = F(v36) * F(v35); precise float r1 = r0 + F(v4); v4 = U(r1); }
	ex = ex && (F(s76) < F(v31)); // 260: v_cmpx_lt_f32_e32 s76, v31
	// 262: s_load_dwordx4 s[0:3], s[64:65], 0xe0
	s0 = ubo(24);
	s1 = ubo(25);
	s2 = ubo(26);
	// 264: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 265: v_mov_b32_e32 v33, s1
	if (ex) { v33 = s1; }
	// 266: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 267: s_mov_b64 exec, vcc
	// 268: v_sub_f32_e32 v31, v10, v37
	if (ex) { float r0 = esc_fsub(F(v10), F(v37)); v31 = U(r0); }
	// 269: v_sub_f32_e32 v33, v33, v38
	if (ex) { float r0 = esc_fsub(F(v33), F(v38)); v33 = U(r0); }
	// 270: v_sub_f32_e32 v11, v11, v34
	if (ex) { float r0 = esc_fsub(F(v11), F(v34)); v11 = U(r0); }
	// 271: v_sub_f32_e32 v10, 0x3f4ccccd, v4
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v4)); v10 = U(r0); }
	m106 = ex && (F(s79) > F(s76)); // 272: v_cmp_gt_f32_sdwa vcc, s79, s76 src0_sel:DWORD src1_sel:DWORD
	// 273: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 274: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 275: v_mac_f32_e32 v37, v31, v32
	if (ex) { precise float r0 = F(v31) * F(v32); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 276: v_mac_f32_e32 v38, v33, v32
	if (ex) { precise float r0 = F(v33) * F(v32); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 277: v_mac_f32_e32 v34, v11, v32
	if (ex) { precise float r0 = F(v11) * F(v32); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 278: v_mac_f32_e32 v4, v10, v32
	if (ex) { precise float r0 = F(v10) * F(v32); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 279: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	bool c279 = m106; // 280: s_cbranch_vccz 27 (uniforme: vcc de dos escalares)
	if (c279) {
		// 281: s_load_dword vcc_lo, s[64:65], 0x120
		s106 = ubo(27);
		// 282: s_load_dwordx2 s[16:17], s[64:65], 0x128
		s16 = ubo(28);
		s17 = ubo(29);
		// 285: image_sample v[7:9], v[13:14], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
		// 286: v_mul_f32_sdwa v32, s78, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s78), F(s106)); v32 = U(r0); }
		// 287: s_load_dword vcc_lo, s[62:63], 0x300
		s106 = ubo(30);
		// 289: v_mad_f32 v10, vcc_lo, s16, v13
		if (ex) { precise float r0 = F(s106) * F(s16); precise float r1 = r0 + F(v13); v10 = U(r1); }
		// 290: v_mad_f32 v11, vcc_lo, s17, v14
		if (ex) { precise float r0 = F(s106) * F(s17); precise float r1 = r0 + F(v14); v11 = U(r1); }
		// 291: image_sample v10, v[10:11], s[8:15], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v10), F(v11))); if (ex) { v10 = U(r[0]); } }
		// 293: v_mul_f32_e32 v7, v32, v7
		if (ex) { float r0 = esc_fmul(F(v32), F(v7)); v7 = U(r0); }
		// 295: v_mul_f32_e32 v11, v32, v10
		if (ex) { float r0 = esc_fmul(F(v32), F(v10)); v11 = U(r0); }
		// 296: v_mul_f32_e32 v7, v7, v10
		if (ex) { float r0 = esc_fmul(F(v7), F(v10)); v7 = U(r0); }
		// 297: v_mul_f32_e32 v10, v11, v8
		if (ex) { float r0 = esc_fmul(F(v11), F(v8)); v10 = U(r0); }
		// 298: v_mul_f32_e32 v8, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v8 = U(r0); }
	}
	// 299: v_mul_f32_e32 v11, v26, v18
	if (ex) { float r0 = esc_fmul(F(v26), F(v18)); v11 = U(r0); }
	// 300: v_mul_f32_e32 v13, v26, v43
	if (ex) { float r0 = esc_fmul(F(v26), F(v43)); v13 = U(r0); }
	// 301: v_interp_p1_f32_e32 v18, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 302: v_mul_f32_e32 v19, v26, v21
	if (ex) { float r0 = esc_fmul(F(v26), F(v21)); v19 = U(r0); }
	// 303: v_interp_p1_f32_e32 v9, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 304: v_mad_f32 v14, v25, v28, v11
	if (ex) { precise float r0 = F(v25) * F(v28); precise float r1 = r0 + F(v11); v14 = U(r1); }
	// 305: v_mad_f32 v11, v25, v27, v13
	if (ex) { precise float r0 = F(v25) * F(v27); precise float r1 = r0 + F(v13); v11 = U(r1); }
	if (ex) v18 = iattr(0, 2); // 306: v_interp_p2_f32_e32 v18, v1, attr0.z
	// 307: v_mac_f32_e32 v19, v29, v25
	if (ex) { precise float r0 = F(v29) * F(v25); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 308: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 309: v_mac_f32_e32 v14, v15, v24
	if (ex) { precise float r0 = F(v15) * F(v24); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 310: v_mac_f32_e32 v11, v16, v24
	if (ex) { precise float r0 = F(v16) * F(v24); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v9 = iattr(0, 1); // 311: v_interp_p2_f32_e32 v9, v1, attr0.y
	// 312: v_mad_f32 v13, v24, v17, v19
	if (ex) { precise float r0 = F(v24) * F(v17); precise float r1 = r0 + F(v19); v13 = U(r1); }
	// 313: v_rcp_f32_e32 v19, v18
	if (ex) { v19 = U((1.0 / flush(F(v18)))); }
	// 314: v_mul_f32_e32 v18, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v18 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 315: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 316: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(31);
	// 317: s_load_dwordx2 s[0:1], s[62:63], 0x2a8
	s0 = ubo(32);
	s1 = ubo(33);
	// 318: v_mul_f32_e32 v9, v19, v9
	if (ex) { float r0 = esc_fmul(F(v19), F(v9)); v9 = U(r0); }
	// 319: v_mac_f32_e32 v18, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 320: v_mul_f32_e32 v0, v19, v0
	if (ex) { float r0 = esc_fmul(F(v19), F(v0)); v0 = U(r0); }
	// 321: v_mac_f32_e32 v30, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 322: v_mac_f32_e32 v22, v23, v10
	if (ex) { precise float r0 = F(v23) * F(v10); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 323: v_mad_f32 v21, -0.5, v9, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 324: v_mac_f32_e32 v18, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 325: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 327: v_mul_f32_sdwa v9, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 328: v_mac_f32_e32 v42, v23, v8
	if (ex) { precise float r0 = F(v23) * F(v8); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 329: v_mad_f32 v21, v3, s1, -v21
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 330: v_rsq_f32_e32 v10, v18
	if (ex) { v10 = U(inversesqrt(flush(F(v18)))); }
	// 331: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	m2 = ex; // 332: s_mov_b64 s[2:3], exec
	// 333: v_mul_f32_e32 v12, v10, v14
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); v12 = U(r0); }
	// 334: v_mul_f32_e32 v14, v10, v13
	if (ex) { float r0 = esc_fmul(F(v10), F(v13)); v14 = U(r0); }
	// 335: v_mul_f32_e32 v3, v10, v11
	if (ex) { float r0 = esc_fmul(F(v10), F(v11)); v3 = U(r0); }
	// 336: v_mad_f32 v1, |v10|, |v11|, |v12|
	if (ex) { precise float r0 = abs(F(v10)) * abs(F(v11)); precise float r1 = r0 + abs(F(v12)); v1 = U(r1); }
	// 337: v_mac_f32_e64 v1, |v13|, |v10|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v10)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 338: v_rcp_f32_e32 v13, v1
	if (ex) { v13 = U((1.0 / flush(F(v1)))); }
	// 339: v_mul_f32_e32 v10, v13, v14
	if (ex) { float r0 = esc_fmul(F(v13), F(v14)); v10 = U(r0); }
	// 340: v_mul_f32_e32 v11, v13, v12
	if (ex) { float r0 = esc_fmul(F(v13), F(v12)); v11 = U(r0); }
	// 341: v_mul_f32_e32 v12, v13, v3
	if (ex) { float r0 = esc_fmul(F(v13), F(v3)); v12 = U(r0); }
	// 342: v_mov_b32_e32 v3, v11
	if (ex) { v3 = v11; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 343: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 345: v_cmp_le_f32_e32 vcc, 0, v11
	// 346: v_add_f32_sdwa v3, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v3 = U(r0); }
	// 347: v_add_f32_sdwa v10, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v10 = U(r0); }
	// 348: v_cndmask_b32_sdwa v3, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v3 = (m106 ? U((-F(v3))) : v3); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 349: v_cmp_le_f32_e32 vcc, 0, v12
	// 350: v_cndmask_b32_sdwa v12, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v10))) : v10); }
	ex = m2; // 351: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 352: s_bfm_b32 vcc_lo, 4, 20
	// 353: v_fma_f32 v12, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 354: v_log_f32_sdwa v18, |v34| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v34))))); }
	// 355: v_log_f32_sdwa v13, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v38))))); }
	// 356: v_max_f32_sdwa v11, 0, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v20)), 0.0, 1.0); v11 = U(cl); }
	// 357: v_add_f32_sdwa v10, |v15|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v15)), abs(F(v16))); v10 = U(r0); }
	// 358: v_mad_f32 v14, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 359: v_mul_f32_e32 v18, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v18 = U(r0); }
	// 360: v_fma_f32 v12, 0.5, v3, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v3), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 361: v_mul_f32_e32 v3, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v3 = U(r0); }
	// 362: v_mul_f32_e32 v5, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v5 = U(r0); }
	// 363: v_cvt_u32_f32_e32 v20, v14
	if (ex) { v20 = cvt_u32(F(v14)); }
	// 364: v_exp_f32_e32 v19, v18
	if (ex) { v19 = U(exp2(flush(F(v18)))); }
	// 365: v_log_f32_sdwa v13, |v37| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v37))))); }
	// 366: v_mad_f32 v11, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 367: v_add_f32_sdwa v14, v10, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v10), abs(F(v17))); v14 = U(r0); }
	// 368: v_and_b32_e32 v18, 0xfff, v20
	if (ex) { v18 = (0x00000fffu & v20); }
	// 369: v_mad_f32 v12, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 370: v_mul_f32_e32 v10, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v10 = U(r0); }
	// 371: v_cvt_pk_u8_f32 v19, v3, 3, 0
	if (ex) { v19 = cvt_pk_u8(F(v3), 0x00000003u, 0x00000000u); }
	// 372: v_exp_f32_e32 v20, v5
	if (ex) { v20 = U(exp2(flush(F(v5)))); }
	// 373: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 374: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 375: v_rcp_f32_e32 v5, v14
	if (ex) { v5 = U((1.0 / flush(F(v14)))); }
	// 376: v_lshlrev_b32_e32 v3, 12, v18
	if (ex) { v3 = (v18 << (0x0000000cu & 31u)); }
	// 377: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 378: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 379: v_cvt_pk_u8_f32 v10, v10, 2, v19
	if (ex) { v10 = cvt_pk_u8(F(v10), 0x00000002u, v19); }
	// 380: v_mul_f32_e32 v14, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v14 = U(r0); }
	// 381: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 382: v_lshl_or_b32 v11, v11, 4, 0x8001
	if (ex) { v11 = ((v11 << (0x00000004u & 31u)) | 0x00008001u); }
	// 383: v_max_f32_sdwa v18, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v18 = U(cl); }
	// 384: v_mul_f32_e32 v6, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v6 = U(r0); }
	// 385: v_and_or_b32 v3, 0xfff, v12, v3
	if (ex) { v3 = ((0x00000fffu & v12) | v3); }
	// 386: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 387: v_cvt_pk_u8_f32 v12, v14, 1, v10
	if (ex) { v12 = cvt_pk_u8(F(v14), 0x00000001u, v10); }
	// 388: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	// 389: v_and_or_b32 v11, 0xff0080f1, v11, vcc_lo
	if (ex) { v11 = ((0xff0080f1u & v11) | s106); }
	// 390: v_mul_f32_e32 v14, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v14 = U(r0); }
	// 391: v_mul_f32_e32 v10, v5, v15
	if (ex) { float r0 = esc_fmul(F(v5), F(v15)); v10 = U(r0); }
	// 392: v_cvt_pk_u8_f32 v3, v4, 3, v3
	if (ex) { v3 = cvt_pk_u8(F(v4), 0x00000003u, v3); }
	// 393: v_cvt_pk_u8_f32 v4, v13, 0, v12
	if (ex) { v4 = cvt_pk_u8(F(v13), 0x00000000u, v12); }
	// 394: v_mul_f32_e32 v12, v5, v16
	if (ex) { float r0 = esc_fmul(F(v5), F(v16)); v12 = U(r0); }
	// 395: v_cvt_pk_u8_f32 v5, v14, 3, v11
	if (ex) { v5 = cvt_pk_u8(F(v14), 0x00000003u, v11); }
	// 396: v_mov_b32_e32 v11, v10
	if (ex) { v11 = v10; }
	ex = ex && !(F(v6) >= F(0x00000000u)); // 397: v_cmpx_nge_f32_sdwa v6, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 399: v_cmp_le_f32_e32 vcc, 0, v10
	// 400: v_add_f32_sdwa v6, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v6 = U(r0); }
	// 401: v_cndmask_b32_sdwa v11, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 402: v_cmp_le_f32_e32 vcc, 0, v12
	// 403: v_add_f32_sdwa v6, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v6 = U(r0); }
	// 404: v_cndmask_b32_sdwa v12, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v6))) : v6); }
	ex = m2; // 405: s_mov_b64 exec, s[2:3]
	// 406: v_fma_f32 v6, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 407: v_mul_f32_e32 v7, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v7 = U(r0); }
	// 408: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 409: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 410: v_mul_f32_e32 v1, 0x3a83126f, v30
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v30)); v1 = U(r0); }
	// 411: v_mad_f32 v6, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 412: v_mul_f32_e32 v8, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v8 = U(r0); }
	// 413: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 414: v_mad_f32 v9, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 415: v_cvt_pkrtz_f16_f32_e32 v1, v1, v7
	if (ex) { v1 = pkrtz(F(v1), F(v7)); }
	// 416: v_cvt_u32_f32_sdwa v7, v6 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v7 = (v7 & 0xff00ffffu) | ((cvt_u32(F(v6)) & 0xffu) << 16u); }
	// 417: v_cvt_pkrtz_f16_f32_e64 v6, v8, 0
	if (ex) { v6 = pkrtz(F(v8), F(0x00000000u)); }
	// 418: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 419: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 420: v_cvt_pkrtz_f16_f32_e32 v0, v0, v21
	if (ex) { v0 = pkrtz(F(v0), F(v21)); }
	// 421: v_lshlrev_b32_sdwa v2, 8, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v2 = (((v7 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 422: v_and_or_b32 v2, 0xff, v10, v2
	if (ex) { v2 = ((0x000000ffu & v10) | v2); }
	// 423: v_lshl_or_b32 v2, v9, 16, v2
	if (ex) { v2 = ((v9 << (0x00000010u & 31u)) | v2); }
	// 424: v_and_b32_e32 v2, 0xf0ffffff, v2
	if (ex) { v2 = (0xf0ffffffu & v2); }
	ex = m60; // 425: s_mov_b64 exec, s[60:61]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 426: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 427: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v5, 0u, 0u, 0u); // 428: exp mrt2 v5, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 429: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 430: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v6, 0u, 0u); // 431: exp mrt5 v1, v1, v6, v6 done compr
}
