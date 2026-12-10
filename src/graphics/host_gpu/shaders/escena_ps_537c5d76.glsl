// GENERADO por tools/rn/escena/gen.py desde 537c5d761c203972 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s73 = 0x3d4ccccdu; // 4: s_mov_b32 s73, 0x3d4ccccd
	// 6: s_load_dwordx2 s[66:67], s[56:57], 0x114
	s66 = ubo(0);
	s67 = ubo(1);
	// 7: s_load_dwordx2 s[64:65], s[56:57], 0x178
	s64 = ubo(2);
	s65 = ubo(3);
	// 9: s_load_dword vcc_lo, s[56:57], 0x168
	s106 = ubo(4);
	// 10: s_load_dword vcc_hi, s[56:57], 0x108
	s107 = ubo(5);
	// 12: s_load_dwordx2 s[68:69], s[56:57], 0xd8
	s68 = ubo(6);
	s69 = ubo(7);
	// 13: s_load_dword s72, s[56:57], 0x88
	s72 = ubo(8);
	// 16: s_load_dword s70, s[56:57], 0x38
	s70 = ubo(9);
	// 17: s_load_dword s71, s[56:57], 0x140
	s71 = ubo(10);
	// 18: s_load_dwordx4 s[52:55], s[56:57], 0x50
	s52 = ubo(11);
	s53 = ubo(12);
	s54 = ubo(13);
	m58 = ex; // 19: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 20: s_wqm_b64 exec, exec
	if (ex) v31 = imov(1, 2, 2); // 23: v_interp_mov_f32_e32 v31, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 24: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v5 = imov(3, 1, 2); // 25: v_interp_mov_f32_e32 v5, p0, attr3.y
	if (ex) v10 = imov(3, 1, 0); // 26: v_interp_mov_f32_e32 v10, p10, attr3.y
	if (ex) v32 = imov(1, 2, 1); // 27: v_interp_mov_f32_e32 v32, p20, attr1.z
	if (ex) v6 = imov(1, 3, 2); // 28: v_interp_mov_f32_e32 v6, p0, attr1.w
	// 29: v_fma_mix_f32 v12, 1.0, v34, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v31 >> 16u)))); v12 = U(r0); }
	if (ex) v4 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v11 = imov(3, 0, 0); // 31: v_interp_mov_f32_e32 v11, p10, attr3.x
	// 32: v_fma_mix_f32 v15, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v15 = U(r0); }
	if (ex) v9 = imov(3, 1, 1); // 33: v_interp_mov_f32_e32 v9, p20, attr3.y
	// 34: v_fma_mix_f32 v17, v0, v12, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v31 >> 16u))); v17 = U(r0); }
	// 35: v_fma_mix_f32 v12, 1.0, v10, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v5))); v12 = U(r0); }
	// 36: v_fma_mix_f32 v8, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v8 = U(r0); }
	// 37: v_fma_mix_f32 v7, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v7 = U(r0); }
	if (ex) v4 = imov(1, 3, 1); // 38: v_interp_mov_f32_e32 v4, p20, attr1.w
	// 39: v_max_f32_sdwa v24, s73, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = U(fmax_e(F(s73), F(s66))); }
	// 40: v_mac_f32_e32 v17, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 41: v_fma_mix_f32 v18, v0, v8, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v6)); v18 = U(r0); }
	if (ex) v8 = imov(3, 3, 2); // 42: v_interp_mov_f32_e32 v8, p0, attr3.w
	// 43: v_fma_mix_f32 v14, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v14 = U(r0); }
	// 44: v_fma_mix_f32 v4, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v4 = U(r0); }
	// 47: v_fma_mix_f32 v13, 1.0, v9, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v5 >> 16u)))); v13 = U(r0); }
	// 48: v_mac_f32_e32 v18, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 49: v_fma_mix_f32 v14, 1.0, v10, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v5 >> 16u)))); v14 = U(r0); }
	// 50: v_fma_mix_f32 v10, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v10 = U(r0); }
	if (ex) v9 = imov(3, 3, 0); // 51: v_interp_mov_f32_e32 v9, p10, attr3.w
	// 52: v_rcp_f32_e32 v33, vcc_hi
	if (ex) { v33 = U((1.0 / flush(F(s107)))); }
	// 53: v_rcp_f32_e32 v28, vcc_lo
	if (ex) { v28 = U((1.0 / flush(F(s106)))); }
	// 54: s_load_dword vcc_lo, s[56:57], 0xc8
	s106 = ubo(14);
	// 55: v_fma_mix_f32 v26, v0, v14, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v5 >> 16u))); v26 = U(r0); }
	// 56: v_fma_mix_f32 v35, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v35 = U(r0); }
	// 57: v_fma_mix_f32 v29, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v29 = U(r0); }
	// 59: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 60: s_load_dword vcc_lo, s[56:57], 0x1dc
	s106 = ubo(15);
	// 61: v_mac_f32_e32 v26, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 62: s_load_dwordx2 s[62:63], s[60:61], 0x6b4
	s62 = ubo(16);
	s63 = ubo(17);
	// 63: v_fma_mix_f32 v25, v0, v12, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v5)); v25 = U(r0); }
	if (ex) v12 = imov(3, 0, 2); // 64: v_interp_mov_f32_e32 v12, p0, attr3.x
	// 65: v_fma_mix_f32 v21, v0, v7, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v6 >> 16u))); v21 = U(r0); }
	// 66: v_max_f32_sdwa v7, s73, s64 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s73), F(s64))); }
	// 67: v_rcp_f32_e32 v41, v24
	if (ex) { v41 = U((1.0 / flush(F(v24)))); }
	// 68: v_mac_f32_e32 v25, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 69: v_fma_mix_f32 v15, 1.0, v11, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v12 >> 16u)))); v15 = U(r0); }
	if (ex) v10 = imov(3, 2, 0); // 70: v_interp_mov_f32_e32 v10, p10, attr3.z
	// 71: v_fma_mix_f32 v13, 1.0, v11, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v12))); v13 = U(r0); }
	if (ex) v11 = imov(3, 0, 1); // 72: v_interp_mov_f32_e32 v11, p20, attr3.x
	// 73: v_rcp_f32_e32 v36, v7
	if (ex) { v36 = U((1.0 / flush(F(v7)))); }
	// 74: v_fma_mix_f32 v19, v0, v15, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v12 >> 16u))); v19 = U(r0); }
	if (ex) v15 = imov(3, 2, 2); // 75: v_interp_mov_f32_e32 v15, p0, attr3.z
	// 76: v_fma_mix_f32 v22, v0, v13, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v12)); v22 = U(r0); }
	// 77: v_fma_mix_f32 v20, 1.0, v11, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v12))); v20 = U(r0); }
	// 78: v_fma_mix_f32 v23, 1.0, v11, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v12 >> 16u)))); v23 = U(r0); }
	// 79: image_sample v[11:13], v[17:18], s[16:23], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v17), F(v18))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 80: v_fma_mix_f32 v16, 1.0, v10, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v15))); v16 = U(r0); }
	// 81: v_fma_mix_f32 v27, 1.0, v10, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v15 >> 16u)))); v27 = U(r0); }
	// 82: v_mac_f32_e32 v22, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 83: v_mad_f32 v23, v1, v23, v19
	if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v19); v23 = U(r1); }
	if (ex) v19 = imov(3, 2, 1); // 84: v_interp_mov_f32_e32 v19, p20, attr3.z
	// 85: v_fma_mix_f32 v24, v0, v16, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v15)); v24 = U(r0); }
	if (ex) v16 = imov(3, 3, 1); // 86: v_interp_mov_f32_e32 v16, p20, attr3.w
	// 87: v_fma_mix_f32 v14, v0, v27, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v15 >> 16u))); v14 = U(r0); }
	// 88: v_mac_f32_e32 v21, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 89: image_sample v[4:7], v[17:18], s[0:7], s[48:51] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v17), F(v18))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 90: v_fma_mix_f32 v20, 1.0, v19, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v15))); v20 = U(r0); }
	// 91: v_fma_mix_f32 v9, 1.0, v16, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v8))); v9 = U(r0); }
	// 92: v_fma_mix_f32 v15, 1.0, v19, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v15 >> 16u)))); v15 = U(r0); }
	// 94: v_rcp_f32_e32 v19, vcc_lo
	if (ex) { v19 = U((1.0 / flush(F(s106)))); }
	// 95: s_load_dwordx2 vcc, s[56:57], 0x1f0
	s106 = ubo(18);
	s107 = ubo(19);
	// 96: v_mad_f32 v27, v1, v20, v24
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v24); v27 = U(r1); }
	// 97: v_fma_mix_f32 v20, v0, v29, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v8 >> 16u))); v20 = U(r0); }
	// 98: v_fma_mix_f32 v24, 1.0, v16, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v8 >> 16u)))); v24 = U(r0); }
	// 99: v_fma_mix_f32 v16, v0, v35, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v8)); v16 = U(r0); }
	// 101: v_mul_f32_sdwa v8, vcc_lo, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v19)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 102: v_max_f32_sdwa v29, s73, s68 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = U(fmax_e(F(s73), F(s68))); }
	// 103: v_mul_f32_e32 v43, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v43 = U(r0); }
	// 104: v_mac_f32_e32 v20, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 105: v_mac_f32_e32 v16, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 106: v_mul_f32_e32 v35, vcc_hi, v8
	if (ex) { float r0 = esc_fmul(F(s107), F(v8)); v35 = U(r0); }
	if (ex) v8 = imov(2, 0, 2); // 107: v_interp_mov_f32_e32 v8, p0, attr2.x
	// 108: s_load_dword vcc_lo, s[56:57], 0x78
	s106 = ubo(20);
	// 109: v_rcp_f32_e32 v42, v29
	if (ex) { v42 = U((1.0 / flush(F(v29)))); }
	// 110: image_sample v[19:20], [v16, v20], s[8:15], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v16), F(v20))); if (ex) { v19 = U(r[0]); v20 = U(r[1]); } }
	// 112: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	m0 = ex && (F(s62) >= F(0x00000000u)); // 113: v_cmp_ge_f32_sdwa s[0:1], s62, 0 src0_sel:DWORD src1_sel:DWORD
	// 114: v_cvt_f32_i32_e32 v44, v8
	if (ex) { v44 = U(float(int(v8))); }
	// 115: image_sample v[8:10], v[17:18], s[40:47], s[32:35] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v17), F(v18))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[3]); } }
	m106 = ex && !(F(v35) <= F(s70)); // 116: v_cmp_nle_f32_sdwa vcc, v35, s70 src0_sel:DWORD src1_sel:DWORD
	// 117: v_mac_f32_e64 v43, -v23, v26
	if (ex) { precise float r0 = (-F(v23)) * F(v26); precise float r1 = r0 + F(v43); v43 = U(r1); }
	m2 = ex && (F(s63) >= F(0x00000000u)); // 118: v_cmp_ge_f32_sdwa s[2:3], s63, 0 src0_sel:DWORD src1_sel:DWORD
	// 119: v_mul_f32_e32 v45, v23, v25
	if (ex) { float r0 = esc_fmul(F(v23), F(v25)); v45 = U(r0); }
	// 120: v_mul_f32_e32 v30, v21, v26
	if (ex) { float r0 = esc_fmul(F(v21), F(v26)); v30 = U(r0); }
	// 121: v_mad_f32 v24, v1, v15, v14
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v14); v24 = U(r1); }
	// 122: image_sample v[14:16], v[17:18], s[24:31], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v17), F(v18))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 123: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 124: v_mac_f32_e64 v45, -v21, v27
	if (ex) { precise float r0 = (-F(v21)) * F(v27); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 125: v_mac_f32_e64 v30, -v22, v25
	if (ex) { precise float r0 = (-F(v22)) * F(v25); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 126: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 127: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 128: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 129: v_mul_f32_e32 v29, v44, v45
	if (ex) { float r0 = esc_fmul(F(v44), F(v45)); v29 = U(r0); }
	// 130: v_mul_f32_e32 v30, v44, v30
	if (ex) { float r0 = esc_fmul(F(v44), F(v30)); v30 = U(r0); }
	// 131: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	m74 = ex; // 132: s_mov_b64 s[74:75], exec
	// 134: v_mul_f32_e32 v13, s54, v13
	if (ex) { float r0 = esc_fmul(F(s54), F(v13)); v13 = U(r0); }
	// 136: v_mad_f32 v6, 2.0, s69, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 137: v_mad_f32 v5, 2.0, s67, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 138: v_mad_f32 v7, 2.0, s65, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s65); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 139: v_mad_f32 v4, 2.0, s72, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s72); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 140: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 141: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 142: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 143: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 144: v_mul_f32_sdwa v6, v37, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 145: v_mul_f32_sdwa v5, v33, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v33), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 146: v_mul_f32_sdwa v7, v28, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v28), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 147: v_mul_f32_sdwa v4, v38, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 148: v_mul_f32_e32 v33, v44, v43
	if (ex) { float r0 = esc_fmul(F(v44), F(v43)); v33 = U(r0); }
	// 149: v_add_f32_e32 v6, s68, v6
	if (ex) { float r0 = esc_fadd(F(s68), F(v6)); v6 = U(r0); }
	// 150: v_add_f32_e32 v37, s66, v5
	if (ex) { float r0 = esc_fadd(F(s66), F(v5)); v37 = U(r0); }
	// 151: v_add_f32_e32 v7, s64, v7
	if (ex) { float r0 = esc_fadd(F(s64), F(v7)); v7 = U(r0); }
	// 152: v_cndmask_b32_e32 v28, 0, v35, vcc
	if (ex) { v28 = (m106 ? v35 : 0x00000000u); }
	// 154: v_cndmask_b32_e64 v49, v20, s62, s[0:1]
	if (ex) { v49 = (m0 ? s62 : v20); }
	// 155: v_add_f32_sdwa v5, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 156: v_add_f32_sdwa v44, -1.0, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v37)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 157: v_add_f32_sdwa v7, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	m106 = ex && !(F(s71) <= F(s70)); // 158: v_cmp_nle_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	// 159: v_mul_f32_e32 v4, v49, v4
	if (ex) { float r0 = esc_fmul(F(v49), F(v4)); v4 = U(r0); }
	// 160: v_mul_f32_e32 v43, v42, v5
	if (ex) { float r0 = esc_fmul(F(v42), F(v5)); v43 = U(r0); }
	// 161: v_mul_f32_e32 v41, v41, v44
	if (ex) { float r0 = esc_fmul(F(v41), F(v44)); v41 = U(r0); }
	// 162: v_mul_f32_e32 v37, v36, v7
	if (ex) { float r0 = esc_fmul(F(v36), F(v7)); v37 = U(r0); }
	// 163: v_cndmask_b32_sdwa v38, 0, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? s71 : 0x00000000u); }
	// 164: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 166: v_mad_f32 v20, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v20 = U(r1); }
	// 167: v_mad_f32 v50, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	m106 = ex && !(F(v43) <= F(s70)); // 168: v_cmp_nle_f32_sdwa vcc, v43, s70 src0_sel:DWORD src1_sel:DWORD
	// 169: v_cndmask_b32_e64 v14, v19, s63, s[2:3]
	if (ex) { v14 = (m2 ? s63 : v19); }
	m6 = ex && !(F(v41) <= F(s70)); // 170: v_cmp_nle_f32_sdwa s[6:7], v41, s70 src0_sel:DWORD src1_sel:DWORD
	// 171: v_mul_f32_e32 v48, v20, v20
	if (ex) { float r0 = esc_fmul(F(v20), F(v20)); v48 = U(r0); }
	m4 = ex && !(F(v37) <= F(s70)); // 172: v_cmp_nle_f32_sdwa s[4:5], v37, s70 src0_sel:DWORD src1_sel:DWORD
	// 173: v_cndmask_b32_e32 v42, 0, v43, vcc
	if (ex) { v42 = (m106 ? v43 : 0x00000000u); }
	m106 = ex && !(F(v4) <= F(s70)); // 174: v_cmp_nle_f32_sdwa vcc, v4, s70 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v14) <= F(s70)); // 175: v_cmp_nle_f32_sdwa s[0:1], v14, s70 src0_sel:DWORD src1_sel:DWORD
	// 176: v_mac_f32_e32 v48, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 177: v_cndmask_b32_e64 v7, 0, v41, s[6:7]
	if (ex) { v7 = (m6 ? v41 : 0x00000000u); }
	// 178: v_cndmask_b32_e64 v36, 0, v37, s[4:5]
	if (ex) { v36 = (m4 ? v37 : 0x00000000u); }
	// 179: v_mul_f32_e32 v15, s52, v11
	if (ex) { float r0 = esc_fmul(F(s52), F(v11)); v15 = U(r0); }
	// 180: v_cndmask_b32_e64 v11, 0, v14, s[0:1]
	if (ex) { v11 = (m0 ? v14 : 0x00000000u); }
	// 181: v_sub_f32_e32 v49, 1.0, v48
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v48)); v49 = U(r0); }
	// 182: v_mul_f32_e32 v19, s53, v12
	if (ex) { float r0 = esc_fmul(F(s53), F(v12)); v19 = U(r0); }
	// 183: v_cndmask_b32_e32 v12, 0, v4, vcc
	if (ex) { v12 = (m106 ? v4 : 0x00000000u); }
	// 184: v_mov_b32_e32 v44, 0x3f4ccccd
	if (ex) { v44 = 0x3f4ccccdu; }
	// 185: v_mov_b32_e32 v5, 1.0
	if (ex) { v5 = 0x3f800000u; }
	// 186: v_max_f32_e32 v49, 0, v49
	if (ex) { v49 = U(fmax_e(F(0x00000000u), F(v49))); }
	// 187: v_sqrt_f32_e32 v51, v49
	if (ex) { v51 = U(sqrt(flush(F(v49)))); }
	ex = ex && (F(s70) < F(v4)); // 188: v_cmpx_lt_f32_e32 s70, v4
	// 190: s_load_dwordx4 s[8:11], s[56:57], 0x60
	s8 = ubo(21);
	s9 = ubo(22);
	s10 = ubo(23);
	// 191: s_load_dword vcc_lo, s[56:57], 0x7c
	s106 = ubo(24);
	// 194: image_sample v[4:6], v[17:18], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v17), F(v18))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 195: v_mov_b32_e32 v44, vcc_lo
	if (ex) { v44 = s106; }
	// 196: v_mov_b32_e32 v47, s8
	if (ex) { v47 = s8; }
	// 197: v_mov_b32_e32 v46, s9
	if (ex) { v46 = s9; }
	// 198: v_mov_b32_e32 v45, s10
	if (ex) { v45 = s10; }
	// 200: v_mad_f32 v39, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 201: v_mad_f32 v40, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 202: v_mul_f32_e32 v4, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v4 = U(r0); }
	// 203: v_mac_f32_e32 v4, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 204: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 205: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 206: v_sqrt_f32_e32 v5, v4
	if (ex) { v5 = U(sqrt(flush(F(v4)))); }
	ex = m74; // 207: s_mov_b64 exec, s[74:75]
	// 208: v_sub_f32_e32 v39, v39, v20
	if (ex) { float r0 = esc_fsub(F(v39), F(v20)); v39 = U(r0); }
	// 209: v_sub_f32_e32 v40, v40, v50
	if (ex) { float r0 = esc_fsub(F(v40), F(v50)); v40 = U(r0); }
	// 210: v_sub_f32_e32 v5, v5, v51
	if (ex) { float r0 = esc_fsub(F(v5), F(v51)); v5 = U(r0); }
	// 211: v_sub_f32_e32 v46, v46, v19
	if (ex) { float r0 = esc_fsub(F(v46), F(v19)); v46 = U(r0); }
	// 212: v_sub_f32_e32 v4, v47, v15
	if (ex) { float r0 = esc_fsub(F(v47), F(v15)); v4 = U(r0); }
	// 213: v_mac_f32_e32 v20, v39, v12
	if (ex) { precise float r0 = F(v39) * F(v12); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 214: v_mac_f32_e32 v50, v40, v12
	if (ex) { precise float r0 = F(v40) * F(v12); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 215: v_mac_f32_e32 v51, v5, v12
	if (ex) { precise float r0 = F(v5) * F(v12); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 216: v_sub_f32_e32 v47, v45, v13
	if (ex) { float r0 = esc_fsub(F(v45), F(v13)); v47 = U(r0); }
	// 217: v_sub_f32_e32 v48, v6, v16
	if (ex) { float r0 = esc_fsub(F(v6), F(v16)); v48 = U(r0); }
	// 218: v_mul_f32_e32 v39, v20, v20
	if (ex) { float r0 = esc_fmul(F(v20), F(v20)); v39 = U(r0); }
	// 219: v_mad_f32 v5, v12, v4, v15
	if (ex) { precise float r0 = F(v12) * F(v4); precise float r1 = r0 + F(v15); v5 = U(r1); }
	// 220: v_mad_f32 v6, v12, v46, v19
	if (ex) { precise float r0 = F(v12) * F(v46); precise float r1 = r0 + F(v19); v6 = U(r1); }
	// 221: v_sub_f32_e32 v46, v44, v8
	if (ex) { float r0 = esc_fsub(F(v44), F(v8)); v46 = U(r0); }
	// 222: v_mad_f32 v49, v12, v48, v16
	if (ex) { precise float r0 = F(v12) * F(v48); precise float r1 = r0 + F(v16); v49 = U(r1); }
	// 223: v_mac_f32_e32 v39, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 224: v_mad_f32 v4, -v10, v12, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v12); precise float r1 = r0 + F(v10); v4 = U(r1); }
	// 225: v_mov_b32_e32 v19, 0x3f4ccccd
	if (ex) { v19 = 0x3f4ccccdu; }
	// 226: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 227: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 228: v_mac_f32_e32 v39, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 229: v_mac_f32_e32 v13, v47, v12
	if (ex) { precise float r0 = F(v47) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 230: v_mac_f32_e32 v8, v46, v12
	if (ex) { precise float r0 = F(v46) * F(v12); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 231: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 232: v_rsq_f32_e32 v15, v39
	if (ex) { v15 = U(inversesqrt(flush(F(v39)))); }
	// 233: v_mul_f32_e32 v47, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v47 = U(r0); }
	// 234: v_mul_f32_e32 v48, v15, v50
	if (ex) { float r0 = esc_fmul(F(v15), F(v50)); v48 = U(r0); }
	// 235: v_mul_f32_e32 v10, v15, v51
	if (ex) { float r0 = esc_fmul(F(v15), F(v51)); v10 = U(r0); }
	ex = ex && (F(s70) < F(v14)); // 236: v_cmpx_lt_f32_e32 s70, v14
	// 238: v_mac_f32_e64 v14, v14, -v4
	if (ex) { precise float r0 = F(v14) * (-F(v4)); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 239: s_load_dwordx2 vcc, s[56:57], 0xa0
	s106 = ubo(25);
	s107 = ubo(26);
	// 241: v_mad_f32 v19, vcc_hi, v8, -v8
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + (-F(v8)); v19 = U(r1); }
	// 242: v_mad_f32 v40, vcc_lo, v5, -v5
	if (ex) { precise float r0 = F(s106) * F(v5); precise float r1 = r0 + (-F(v5)); v40 = U(r1); }
	// 243: v_mad_f32 v39, vcc_lo, v6, -v6
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + (-F(v6)); v39 = U(r1); }
	// 244: v_mad_f32 v20, vcc_lo, v13, -v13
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + (-F(v13)); v20 = U(r1); }
	// 245: v_mad_f32 v19, v14, v19, v8
	if (ex) { precise float r0 = F(v14) * F(v19); precise float r1 = r0 + F(v8); v19 = U(r1); }
	// 246: v_mad_f32 v44, v14, v40, v5
	if (ex) { precise float r0 = F(v14) * F(v40); precise float r1 = r0 + F(v5); v44 = U(r1); }
	// 247: v_mad_f32 v45, v14, v39, v6
	if (ex) { precise float r0 = F(v14) * F(v39); precise float r1 = r0 + F(v6); v45 = U(r1); }
	// 248: v_mad_f32 v46, v14, v20, v13
	if (ex) { precise float r0 = F(v14) * F(v20); precise float r1 = r0 + F(v13); v46 = U(r1); }
	ex = m74; // 249: s_mov_b64 exec, s[74:75]
	// 250: v_sub_f32_e32 v20, v44, v5
	if (ex) { float r0 = esc_fsub(F(v44), F(v5)); v20 = U(r0); }
	// 251: v_sub_f32_e32 v39, v45, v6
	if (ex) { float r0 = esc_fsub(F(v45), F(v6)); v39 = U(r0); }
	// 252: v_sub_f32_e32 v40, v46, v13
	if (ex) { float r0 = esc_fsub(F(v46), F(v13)); v40 = U(r0); }
	// 253: v_sub_f32_e32 v19, v19, v8
	if (ex) { float r0 = esc_fsub(F(v19), F(v8)); v19 = U(r0); }
	// 254: v_mov_b32_e32 v14, 0x3f4ccccd
	if (ex) { v14 = 0x3f4ccccdu; }
	// 255: v_mac_f32_e32 v5, v20, v11
	if (ex) { precise float r0 = F(v20) * F(v11); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 256: v_mad_f32 v46, v11, v39, v6
	if (ex) { precise float r0 = F(v11) * F(v39); precise float r1 = r0 + F(v6); v46 = U(r1); }
	// 257: v_mad_f32 v12, v11, v40, v13
	if (ex) { precise float r0 = F(v11) * F(v40); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 258: v_mad_f32 v40, v11, v19, v8
	if (ex) { precise float r0 = F(v11) * F(v19); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 259: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 260: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 261: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	ex = ex && (F(s70) < F(v43)); // 262: v_cmpx_lt_f32_e32 s70, v43
	// 264: s_load_dword vcc_lo, s[56:57], 0xcc
	s106 = ubo(27);
	// 265: s_load_dwordx4 s[0:3], s[56:57], 0xb0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 267: v_mov_b32_e32 v14, vcc_lo
	if (ex) { v14 = s106; }
	// 268: v_mov_b32_e32 v11, s0
	if (ex) { v11 = s0; }
	// 269: v_mov_b32_e32 v19, s1
	if (ex) { v19 = s1; }
	// 270: v_mov_b32_e32 v20, s2
	if (ex) { v20 = s2; }
	ex = m74; // 271: s_mov_b64 exec, s[74:75]
	m106 = m74; // 272: s_mov_b64 vcc, s[74:75]
	// 273: v_sub_f32_e32 v11, v11, v5
	if (ex) { float r0 = esc_fsub(F(v11), F(v5)); v11 = U(r0); }
	// 274: v_sub_f32_e32 v19, v19, v46
	if (ex) { float r0 = esc_fsub(F(v19), F(v46)); v19 = U(r0); }
	// 275: v_sub_f32_e32 v20, v20, v12
	if (ex) { float r0 = esc_fsub(F(v20), F(v12)); v20 = U(r0); }
	// 276: v_sub_f32_e32 v14, v14, v40
	if (ex) { float r0 = esc_fsub(F(v14), F(v40)); v14 = U(r0); }
	// 277: v_mad_f32 v15, -v4, v42, v4
	if (ex) { precise float r0 = (-F(v4)) * F(v42); precise float r1 = r0 + F(v4); v15 = U(r1); }
	// 278: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 279: v_mac_f32_e32 v5, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 280: v_mac_f32_e32 v46, v19, v42
	if (ex) { precise float r0 = F(v19) * F(v42); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 281: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 282: v_mac_f32_e32 v12, v20, v42
	if (ex) { precise float r0 = F(v20) * F(v42); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 283: v_mac_f32_e32 v40, v14, v42
	if (ex) { precise float r0 = F(v14) * F(v42); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 284: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	ex = ex && (F(s70) < F(v41)); // 285: v_cmpx_lt_f32_e32 s70, v41
	// 287: s_load_dwordx4 s[0:3], s[56:57], 0xf0
	s0 = ubo(31);
	s1 = ubo(32);
	s2 = ubo(33);
	// 289: v_mov_b32_e32 v14, s0
	if (ex) { v14 = s0; }
	// 290: v_mov_b32_e32 v19, s1
	if (ex) { v19 = s1; }
	// 291: v_mov_b32_e32 v13, s2
	if (ex) { v13 = s2; }
	ex = m106; // 292: s_mov_b64 exec, vcc
	// 293: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(34);
	// 294: v_sub_f32_e32 v14, v14, v5
	if (ex) { float r0 = esc_fsub(F(v14), F(v5)); v14 = U(r0); }
	// 295: v_sub_f32_e32 v20, v19, v46
	if (ex) { float r0 = esc_fsub(F(v19), F(v46)); v20 = U(r0); }
	// 296: v_sub_f32_e32 v39, v13, v12
	if (ex) { float r0 = esc_fsub(F(v13), F(v12)); v39 = U(r0); }
	// 297: v_sub_f32_e32 v13, 0x3f4ccccd, v40
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v40)); v13 = U(r0); }
	m106 = ex && (F(s71) > F(s70)); // 298: v_cmp_gt_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	// 299: v_mad_f32 v42, v7, v14, v5
	if (ex) { precise float r0 = F(v7) * F(v14); precise float r1 = r0 + F(v5); v42 = U(r1); }
	// 300: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 301: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 302: v_mac_f32_e32 v46, v20, v7
	if (ex) { precise float r0 = F(v20) * F(v7); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 303: v_mac_f32_e32 v12, v39, v7
	if (ex) { precise float r0 = F(v39) * F(v7); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 304: v_mac_f32_e32 v40, v13, v7
	if (ex) { precise float r0 = F(v13) * F(v7); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 305: v_mac_f32_e64 v15, v7, -v15
	if (ex) { precise float r0 = F(v7) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 306: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 307: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(35);
	bool c307 = m106; // 308: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c307) {
		// 309: s_load_dwordx2 vcc, s[56:57], 0x138
		s106 = ubo(36);
		s107 = ubo(37);
		// 311: s_load_dword s18, s[56:57], 0x130
		s18 = ubo(38);
		// 313: v_mad_f32 v7, s17, vcc_lo, v17
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v17); v7 = U(r1); }
		// 314: v_mad_f32 v8, s17, vcc_hi, v18
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v18); v8 = U(r1); }
		// 315: image_sample v[4:6], v[17:18], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v17), F(v18))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 316: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 317: image_sample v7, v[7:8], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 319: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 321: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 322: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 323: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 324: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 325: v_mul_f32_e32 v43, v7, v38
	if (ex) { float r0 = esc_fmul(F(v7), F(v38)); v43 = U(r0); }
	// 326: v_mul_f32_e32 v44, v5, v38
	if (ex) { float r0 = esc_fmul(F(v5), F(v38)); v44 = U(r0); }
	// 327: v_mul_f32_e32 v45, v4, v38
	if (ex) { float r0 = esc_fmul(F(v4), F(v38)); v45 = U(r0); }
	// 328: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 329: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 330: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 331: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 332: s_mov_b64 s[4:5], exec
	ex = ex && (F(s70) < F(v37)); // 333: v_cmpx_lt_f32_e32 s70, v37
	// 335: s_load_dword vcc_lo, s[56:57], 0x16c
	s106 = ubo(39);
	// 336: s_load_dwordx4 s[0:3], s[56:57], 0x150
	s0 = ubo(40);
	s1 = ubo(41);
	s2 = ubo(42);
	// 338: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 339: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 340: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 341: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 342: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 343: s_mov_b32 s14, 1.0
	// 344: v_mac_f32_e64 v47, v36, -v47
	if (ex) { precise float r0 = F(v36) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 345: v_add_f32_e32 v11, v36, v10
	if (ex) { float r0 = esc_fadd(F(v36), F(v10)); v11 = U(r0); }
	// 346: v_mac_f32_e64 v48, v36, -v48
	if (ex) { precise float r0 = F(v36) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 347: v_sub_f32_e32 v6, v6, v42
	if (ex) { float r0 = esc_fsub(F(v6), F(v42)); v6 = U(r0); }
	// 348: v_sub_f32_e32 v7, v7, v46
	if (ex) { float r0 = esc_fsub(F(v7), F(v46)); v7 = U(r0); }
	// 349: v_mul_f32_e32 v13, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v13 = U(r0); }
	// 350: v_mac_f32_e64 v11, v36, -v10
	if (ex) { precise float r0 = F(v36) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 351: v_sub_f32_e32 v5, v5, v12
	if (ex) { float r0 = esc_fsub(F(v5), F(v12)); v5 = U(r0); }
	// 352: v_sub_f32_e32 v4, v4, v40
	if (ex) { float r0 = esc_fsub(F(v4), F(v40)); v4 = U(r0); }
	m106 = ex && (F(s70) < F(v35)); // 353: v_cmp_lt_f32_e32 vcc, s70, v35
	// 354: v_mac_f32_e32 v13, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 355: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 356: v_mac_f32_e32 v42, v6, v36
	if (ex) { precise float r0 = F(v6) * F(v36); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 357: v_mac_f32_e32 v46, v7, v36
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 358: v_mac_f32_e32 v12, v5, v36
	if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 359: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 360: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 361: v_mac_f32_e32 v40, v4, v36
	if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 362: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 363: v_mac_f32_e64 v15, v36, -v15
	if (ex) { precise float r0 = F(v36) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 364: v_rsq_f32_e32 v16, v13
	if (ex) { v16 = U(inversesqrt(flush(F(v13)))); }
	// 365: v_mac_f32_e64 v49, v36, -v49
	if (ex) { precise float r0 = F(v36) * (-F(v49)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 366: v_mul_f32_e32 v20, v16, v47
	if (ex) { float r0 = esc_fmul(F(v16), F(v47)); v20 = U(r0); }
	// 367: v_mul_f32_e32 v19, v16, v48
	if (ex) { float r0 = esc_fmul(F(v16), F(v48)); v19 = U(r0); }
	// 368: v_mul_f32_e32 v16, v16, v11
	if (ex) { float r0 = esc_fmul(F(v16), F(v11)); v16 = U(r0); }
	bool c368 = subgroupAny(m106); // 369: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c368) {
		// 370: v_fma_mix_f32 v36, 1.0, v34, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v31))); v36 = U(r0); }
		// 371: s_load_dwordx2 vcc, s[56:57], 0x1e0
		s106 = ubo(43);
		s107 = ubo(44);
		if (ex) v35 = imov(1, 1, 2); // 373: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 375: v_mad_f32 v4, s17, vcc_lo, v17
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v17); v4 = U(r1); }
		// 376: v_mad_f32 v5, s17, vcc_hi, v18
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v18); v5 = U(r1); }
		if (ex) v17 = imov(1, 1, 1); // 377: v_interp_mov_f32_e32 v17, p20, attr1.y
		if (ex) v18 = imov(1, 1, 0); // 378: v_interp_mov_f32_e32 v18, p10, attr1.y
		// 379: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(45);
		// 380: s_load_dwordx2 s[10:11], s[56:57], 0x1c0
		s10 = ubo(46);
		s11 = ubo(47);
		// 381: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 382: v_fma_mix_f32 v34, 1.0, v17, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v35 >> 16u)))); v34 = U(r0); }
		// 383: v_fma_mix_f32 v38, 1.0, v18, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v35 >> 16u)))); v38 = U(r0); }
		// 384: v_fma_mix_f32 v37, 1.0, v18, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v35))); v37 = U(r0); }
		// 385: v_fma_mix_f32 v18, 1.0, v17, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v35))); v18 = U(r0); }
		// 386: v_fma_mix_f32 v17, v0, v36, v31 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v31)); v17 = U(r0); }
		// 387: v_fma_mix_f32 v31, 1.0, v32, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v31 = U(r0); }
		// 388: v_fma_mix_f32 v13, v0, v38, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v35 >> 16u))); v13 = U(r0); }
		// 389: v_fma_mix_f32 v11, v0, v37, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v35)); v11 = U(r0); }
		// 390: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(48);
		s9 = ubo(49);
		// 392: v_mul_f32_e32 v37, s10, v16
		if (ex) { float r0 = esc_fmul(F(s10), F(v16)); v37 = U(r0); }
		// 393: v_mac_f32_e32 v17, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
		// 394: v_mac_f32_e32 v13, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 395: v_mac_f32_e32 v11, v18, v1
		if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 396: s_load_dwordx2 s[12:13], s[56:57], 0x1b0
		s12 = ubo(50);
		s13 = ubo(51);
		// 397: s_load_dword vcc_lo, s[56:57], 0x1b8
		s106 = ubo(52);
		// 398: v_add_f32_e32 v32, vcc_hi, v17
		if (ex) { float r0 = esc_fadd(F(s107), F(v17)); v32 = U(r0); }
		// 399: v_add_f32_e32 v31, s9, v13
		if (ex) { float r0 = esc_fadd(F(s9), F(v13)); v31 = U(r0); }
		// 400: v_add_f32_e32 v18, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v18 = U(r0); }
		// 402: v_sub_f32_sdwa v17, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v17 = U(r0); }
		// 403: s_load_dwordx4 s[20:23], s[56:57], 0x1a0
		s20 = ubo(53);
		s21 = ubo(54);
		s22 = ubo(55);
		// 404: v_sub_f32_e32 v38, vcc_hi, v32
		if (ex) { float r0 = esc_fsub(F(s107), F(v32)); v38 = U(r0); }
		// 405: v_sub_f32_e32 v35, s9, v31
		if (ex) { float r0 = esc_fsub(F(s9), F(v31)); v35 = U(r0); }
		// 406: v_sub_f32_e32 v34, s8, v18
		if (ex) { float r0 = esc_fsub(F(s8), F(v18)); v34 = U(r0); }
		// 407: v_rcp_f32_e32 v32, v17
		if (ex) { v32 = U((1.0 / flush(F(v17)))); }
		// 409: v_mul_f32_sdwa v31, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v31 = U(r0); }
		// 410: v_mul_f32_sdwa v18, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v18 = U(r0); }
		// 411: v_mul_f32_sdwa v17, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v17 = U(r0); }
		// 412: v_mul_f32_e32 v36, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v36 = U(r0); }
		// 413: s_load_dword s14, s[56:57], 0x1d0
		s14 = ubo(56);
		// 414: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 415: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 416: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 417: v_mul_f32_e32 v36, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v36 = U(r0); }
		// 418: v_mul_f32_e32 v34, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v34 = U(r0); }
		// 419: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 421: v_mad_f32 v38, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 422: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 423: v_mul_f32_e32 v4, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v4 = U(r0); }
		// 424: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 425: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 426: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 427: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 428: v_mul_f32_e32 v11, v4, v20
		if (ex) { float r0 = esc_fmul(F(v4), F(v20)); v11 = U(r0); }
		// 429: v_mul_f32_e32 v13, v4, v19
		if (ex) { float r0 = esc_fmul(F(v4), F(v19)); v13 = U(r0); }
		// 430: v_madak_f32 v4, v4, v16, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 431: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 432: v_mac_f32_e32 v13, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 433: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 434: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 435: v_mac_f32_e32 v37, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 436: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 437: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 438: v_mad_f32 v4, v4, v37, -1.0
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 439: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 440: v_mul_f32_e32 v5, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v5 = U(r0); }
		// 441: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 442: v_mul_f32_e32 v39, v25, v37
		if (ex) { float r0 = esc_fmul(F(v25), F(v37)); v39 = U(r0); }
		// 443: v_mul_f32_e32 v38, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v38 = U(r0); }
		// 444: v_mul_f32_e32 v11, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v11 = U(r0); }
		// 445: v_mad_f32 v13, v33, v5, v39
		if (ex) { precise float r0 = F(v33) * F(v5); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 446: v_mad_f32 v14, v29, v5, v38
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v38); v14 = U(r1); }
		// 447: v_mac_f32_e32 v11, v5, v30
		if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 448: v_mac_f32_e32 v13, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 449: v_mac_f32_e32 v14, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 450: v_mac_f32_e32 v11, v4, v23
		if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 451: v_mul_f32_e32 v4, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v4 = U(r0); }
		// 452: v_mul_f32_e32 v5, v13, v36
		if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v5 = U(r0); }
		// 453: v_mac_f32_e32 v4, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 454: v_mac_f32_e32 v5, v34, v14
		if (ex) { precise float r0 = F(v34) * F(v14); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 455: v_mad_f32 v34, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v34 = U(r1); }
		// 456: v_mad_f32 v4, v11, v35, v5
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 457: v_rsq_f32_e32 v5, v34
		if (ex) { v5 = U(inversesqrt(flush(F(v34)))); }
		// 458: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 459: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 460: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 461: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 462: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 463: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 464: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 465: v_mul_f32_sdwa v5, v32, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 466: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 467: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 468: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 469: v_mul_f32_e32 v4, v31, v5
		if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v4 = U(r0); }
		// 470: v_mul_f32_e32 v35, v18, v5
		if (ex) { float r0 = esc_fmul(F(v18), F(v5)); v35 = U(r0); }
		// 471: v_mul_f32_e32 v5, v17, v5
		if (ex) { float r0 = esc_fmul(F(v17), F(v5)); v5 = U(r0); }
	}
	// 472: v_mul_f32_e32 v17, v25, v20
	if (ex) { float r0 = esc_fmul(F(v25), F(v20)); v17 = U(r0); }
	// 473: v_mul_f32_e32 v31, v26, v20
	if (ex) { float r0 = esc_fmul(F(v26), F(v20)); v31 = U(r0); }
	// 474: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 475: v_mul_f32_e32 v26, v27, v20
	if (ex) { float r0 = esc_fmul(F(v27), F(v20)); v26 = U(r0); }
	// 476: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 477: v_mad_f32 v18, v33, v19, v17
	if (ex) { precise float r0 = F(v33) * F(v19); precise float r1 = r0 + F(v17); v18 = U(r1); }
	// 478: v_mac_f32_e32 v31, v19, v29
	if (ex) { precise float r0 = F(v19) * F(v29); precise float r1 = r0 + F(v31); v31 = U(r1); }
	if (ex) v25 = iattr(0, 2); // 479: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 480: v_mac_f32_e32 v26, v19, v30
	if (ex) { precise float r0 = F(v19) * F(v30); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 481: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 482: v_mac_f32_e32 v18, v16, v21
	if (ex) { precise float r0 = F(v16) * F(v21); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 483: v_mac_f32_e32 v31, v16, v22
	if (ex) { precise float r0 = F(v16) * F(v22); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 484: v_rcp_f32_e32 v19, v25
	if (ex) { v19 = U((1.0 / flush(F(v25)))); }
	// 485: v_mac_f32_e32 v26, v16, v23
	if (ex) { precise float r0 = F(v16) * F(v23); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v20 = iattr(0, 1); // 486: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 487: v_mul_f32_e32 v25, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v25 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 488: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 490: v_mad_f32 v1, v9, s14, -v9
	if (ex) { precise float r0 = F(v9) * F(s14); precise float r1 = r0 + (-F(v9)); v1 = U(r1); }
	// 491: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(57);
	// 492: v_mul_f32_e32 v20, v19, v20
	if (ex) { float r0 = esc_fmul(F(v19), F(v20)); v20 = U(r0); }
	// 493: v_mad_f32 v16, v31, v31, v25
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v25); v16 = U(r1); }
	// 494: v_mul_f32_e32 v0, v19, v0
	if (ex) { float r0 = esc_fmul(F(v19), F(v0)); v0 = U(r0); }
	// 495: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(58);
	s1 = ubo(59);
	// 496: v_mac_f32_e32 v9, v1, v28
	if (ex) { precise float r0 = F(v1) * F(v28); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 497: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 498: v_mac_f32_e32 v16, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 499: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 500: v_mac_f32_e32 v43, v28, v4
	if (ex) { precise float r0 = F(v28) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 501: v_mac_f32_e32 v44, v28, v35
	if (ex) { precise float r0 = F(v28) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 503: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 504: v_rsq_f32_e32 v13, v16
	if (ex) { v13 = U(inversesqrt(flush(F(v16)))); }
	// 505: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 506: v_mac_f32_e32 v45, v28, v5
	if (ex) { precise float r0 = F(v28) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 507: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 508: s_mov_b64 s[2:3], exec
	// 509: v_mul_f32_e32 v14, v13, v18
	if (ex) { float r0 = esc_fmul(F(v13), F(v18)); v14 = U(r0); }
	// 510: v_mul_f32_e32 v18, v13, v26
	if (ex) { float r0 = esc_fmul(F(v13), F(v26)); v18 = U(r0); }
	// 511: v_mul_f32_e32 v11, v13, v31
	if (ex) { float r0 = esc_fmul(F(v13), F(v31)); v11 = U(r0); }
	// 512: v_mad_f32 v2, |v13|, |v31|, |v14|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v31)); precise float r1 = r0 + abs(F(v14)); v2 = U(r1); }
	// 513: v_mac_f32_e64 v2, |v26|, |v13|
	if (ex) { precise float r0 = abs(F(v26)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 514: v_rcp_f32_e32 v13, v2
	if (ex) { v13 = U((1.0 / flush(F(v2)))); }
	// 515: v_mul_f32_e32 v16, v13, v18
	if (ex) { float r0 = esc_fmul(F(v13), F(v18)); v16 = U(r0); }
	// 516: v_mul_f32_e32 v14, v13, v14
	if (ex) { float r0 = esc_fmul(F(v13), F(v14)); v14 = U(r0); }
	// 517: v_mul_f32_e32 v13, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v13 = U(r0); }
	// 518: v_mov_b32_e32 v11, v14
	if (ex) { v11 = v14; }
	ex = ex && !(F(v16) >= F(0x00000000u)); // 519: v_cmpx_nge_f32_sdwa v16, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 521: v_cmp_le_f32_e32 vcc, 0, v14
	// 522: v_add_f32_sdwa v11, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v11 = U(r0); }
	// 523: v_add_f32_sdwa v14, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v14 = U(r0); }
	// 524: v_cndmask_b32_sdwa v11, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 525: v_cmp_le_f32_e32 vcc, 0, v13
	// 526: v_cndmask_b32_sdwa v13, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v14))) : v14); }
	ex = m2; // 527: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 528: s_bfm_b32 vcc_lo, 4, 20
	// 529: v_max_f32_sdwa v14, 0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v24)), 0.0, 1.0); v14 = U(cl); }
	// 530: v_max_f32_sdwa v15, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v15 = U(cl); }
	// 531: v_fma_f32 v13, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 532: v_log_f32_sdwa v16, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v12))))); }
	// 533: v_log_f32_sdwa v12, |v46| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v46))))); }
	// 534: v_mad_f32 v10, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 535: v_mad_f32 v14, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 536: v_mad_f32 v15, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 537: v_mul_f32_e32 v16, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v16 = U(r0); }
	// 538: v_add_f32_sdwa v13, |v21|, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v21)), abs(F(v22))); v13 = U(r0); }
	// 539: v_cvt_u32_f32_e32 v17, v10
	if (ex) { v17 = cvt_u32(F(v10)); }
	// 540: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 541: v_cvt_u32_f32_e32 v14, v15
	if (ex) { v14 = cvt_u32(F(v15)); }
	// 542: v_fma_f32 v15, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 543: v_exp_f32_e32 v16, v16
	if (ex) { v16 = U(exp2(flush(F(v16)))); }
	// 544: v_lshl_or_b32 v11, v17, 4, 1
	if (ex) { v11 = ((v17 << (0x00000004u & 31u)) | 0x00000001u); }
	// 545: v_mul_f32_e32 v19, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v19 = U(r0); }
	// 546: v_mul_f32_e32 v17, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v17 = U(r0); }
	// 547: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 548: v_add_f32_sdwa v18, v13, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v23))); v18 = U(r0); }
	// 549: v_and_b32_e32 v20, 0xfffff0ff, v11
	if (ex) { v20 = (0xfffff0ffu & v11); }
	// 550: v_and_b32_e32 v11, 0xfff, v14
	if (ex) { v11 = (0x00000fffu & v14); }
	// 551: v_mad_f32 v12, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 552: v_mul_f32_e32 v9, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v9 = U(r0); }
	// 553: v_cvt_pk_u8_f32 v13, v19, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v19), 0x00000003u, 0x00000000u); }
	// 554: v_lshl_or_b32 v15, v10, 8, v20
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v20); }
	// 555: v_exp_f32_e32 v10, v17
	if (ex) { v10 = U(exp2(flush(F(v17)))); }
	// 556: v_mul_f32_e32 v14, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v14 = U(r0); }
	// 557: v_rcp_f32_e32 v8, v18
	if (ex) { v8 = U((1.0 / flush(F(v18)))); }
	// 558: v_max_f32_sdwa v7, 0, v49 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v49)), 0.0, 1.0); v7 = U(cl); }
	// 559: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 560: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 561: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 562: v_max_f32_sdwa v6, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v6 = U(cl); }
	// 563: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 564: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 565: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 566: v_mul_f32_e32 v9, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v9 = U(r0); }
	// 567: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 568: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 569: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 570: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 571: v_cvt_pk_u8_f32 v13, v10, 1, v13
	if (ex) { v13 = cvt_pk_u8(F(v10), 0x00000001u, v13); }
	// 572: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 573: v_mul_f32_e32 v10, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v10 = U(r0); }
	// 574: v_cvt_pk_u8_f32 v6, v7, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v15); }
	// 575: v_cvt_pk_u8_f32 v7, v12, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000003u, v11); }
	// 576: v_mul_f32_e32 v11, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v11 = U(r0); }
	// 577: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 578: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 579: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 581: v_cmp_le_f32_e32 vcc, 0, v10
	// 582: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 583: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 584: v_cmp_le_f32_e32 vcc, 0, v11
	// 585: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 586: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 587: s_mov_b64 exec, s[2:3]
	// 588: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 589: v_mul_f32_e32 v4, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v4 = U(r0); }
	// 590: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 591: v_mul_f32_e32 v3, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v3 = U(r0); }
	// 592: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 593: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 594: v_mul_f32_e32 v5, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v5 = U(r0); }
	// 595: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 596: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 597: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 598: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 599: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 600: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 601: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 602: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 603: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 604: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 605: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 606: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 607: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 608: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 609: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 610: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 611: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 612: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 613: exp mrt5 v1, v1, v2, v2 done compr
}
