// GENERADO por tools/rn/escena/gen.py desde a459a5082d2a8df8 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m52 = ex; // 6: s_mov_b64 s[52:53], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	// 9: s_load_dword s70, s[54:55], 0x1dc
	s70 = ubo(0);
	if (ex) v12 = imov(1, 3, 2); // 10: v_interp_mov_f32_e32 v12, p0, attr1.w
	if (ex) v6 = imov(1, 3, 1); // 11: v_interp_mov_f32_e32 v6, p20, attr1.w
	if (ex) v7 = imov(3, 3, 2); // 12: v_interp_mov_f32_e32 v7, p0, attr3.w
	if (ex) v11 = imov(3, 3, 0); // 13: v_interp_mov_f32_e32 v11, p10, attr3.w
	if (ex) v8 = imov(3, 3, 1); // 14: v_interp_mov_f32_e32 v8, p20, attr3.w
	if (ex) v32 = imov(1, 2, 2); // 15: v_interp_mov_f32_e32 v32, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 16: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v4 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v33 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v33, p20, attr1.z
	// 19: v_fma_mix_f32 v5, 1.0, v6, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v12))); v5 = U(r0); }
	if (ex) v15 = imov(3, 1, 0); // 20: v_interp_mov_f32_e32 v15, p10, attr3.y
	// 23: v_fma_mix_f32 v14, 1.0, v11, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v7))); v14 = U(r0); }
	// 24: v_fma_mix_f32 v13, 1.0, v4, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v12 >> 16u)))); v13 = U(r0); }
	// 25: v_fma_mix_f32 v4, 1.0, v4, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v12))); v4 = U(r0); }
	// 26: v_fma_mix_f32 v9, 1.0, v6, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v12 >> 16u)))); v9 = U(r0); }
	// 27: v_fma_mix_f32 v6, 1.0, v11, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v7 >> 16u)))); v6 = U(r0); }
	// 28: v_fma_mix_f32 v16, v0, v14, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v7)); v16 = U(r0); }
	// 29: v_fma_mix_f32 v11, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v11 = U(r0); }
	// 30: v_fma_mix_f32 v21, v0, v4, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v12)); v21 = U(r0); }
	if (ex) v4 = imov(3, 1, 2); // 31: v_interp_mov_f32_e32 v4, p0, attr3.y
	// 32: v_fma_mix_f32 v10, v0, v6, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v7 >> 16u))); v10 = U(r0); }
	// 33: v_fma_mix_f32 v6, 1.0, v34, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v32 >> 16u)))); v6 = U(r0); }
	// 34: v_mac_f32_e32 v16, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 35: v_mac_f32_e32 v21, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v5 = imov(3, 1, 1); // 36: v_interp_mov_f32_e32 v5, p20, attr3.y
	// 38: v_fma_mix_f32 v20, v0, v6, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v32 >> 16u))); v20 = U(r0); }
	// 40: s_load_dwordx2 s[66:67], s[54:55], 0x1f0
	s66 = ubo(1);
	s67 = ubo(2);
	// 41: s_load_dwordx2 s[58:59], s[54:55], 0xd8
	s58 = ubo(3);
	s59 = ubo(4);
	// 42: s_load_dword vcc_lo, s[54:55], 0xc8
	s106 = ubo(5);
	// 43: s_load_dwordx2 s[62:63], s[54:55], 0x178
	s62 = ubo(6);
	s63 = ubo(7);
	s107 = 0x3d4ccccdu; // 44: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 46: v_rcp_f32_e32 v36, vcc_lo
	if (ex) { v36 = U((1.0 / flush(F(s106)))); }
	// 47: s_load_dword vcc_lo, s[54:55], 0x108
	s106 = ubo(8);
	// 48: s_load_dwordx2 s[60:61], s[54:55], 0x114
	s60 = ubo(9);
	s61 = ubo(10);
	// 50: s_load_dword s68, s[54:55], 0x38
	s68 = ubo(11);
	// 51: s_load_dword s69, s[54:55], 0x88
	s69 = ubo(12);
	// 52: s_load_dwordx2 s[64:65], s[56:57], 0x6b4
	s64 = ubo(13);
	s65 = ubo(14);
	// 53: v_fma_mix_f32 v22, v0, v13, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v12 >> 16u))); v22 = U(r0); }
	// 54: v_fma_mix_f32 v12, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v12 = U(r0); }
	// 55: v_fma_mix_f32 v7, 1.0, v15, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v4))); v7 = U(r0); }
	if (ex) v8 = imov(3, 0, 0); // 56: v_interp_mov_f32_e32 v8, p10, attr3.x
	// 57: v_fma_mix_f32 v13, 1.0, v15, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v4 >> 16u)))); v13 = U(r0); }
	// 59: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 60: v_mac_f32_e32 v10, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 61: v_rcp_f32_e32 v12, s70
	if (ex) { v12 = U((1.0 / flush(F(s70)))); }
	// 62: s_load_dword vcc_lo, s[54:55], 0x168
	s106 = ubo(15);
	// 63: v_fma_mix_f32 v26, v0, v13, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v4 >> 16u))); v26 = U(r0); }
	// 65: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	// 66: image_sample v[17:18], [v16, v10], s[24:31], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v10))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	// 67: v_mul_f32_sdwa v14, s66, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s66), F(v12)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 68: v_fma_mix_f32 v12, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v12 = U(r0); }
	// 69: v_fma_mix_f32 v27, v0, v7, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v4)); v27 = U(r0); }
	// 70: v_mac_f32_e32 v22, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v9 = imov(3, 0, 2); // 71: v_interp_mov_f32_e32 v9, p0, attr3.x
	// 72: v_mul_f32_e32 v35, s67, v14
	if (ex) { float r0 = esc_fmul(F(s67), F(v14)); v35 = U(r0); }
	// 73: v_mac_f32_e32 v20, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 74: v_fma_mix_f32 v12, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v12 = U(r0); }
	// 75: v_fma_mix_f32 v14, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v14 = U(r0); }
	// 76: v_fma_mix_f32 v13, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v13 = U(r0); }
	// 77: v_fma_mix_f32 v16, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 78: image_sample v[4:7], v[20:21], s[16:23], s[48:51] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	if (ex) v8 = imov(3, 2, 2); // 79: v_interp_mov_f32_e32 v8, p0, attr3.z
	// 80: v_mac_f32_e32 v26, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 81: v_max_f32_sdwa v14, vcc_hi, s58 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = U(fmax_e(F(s107), F(s58))); }
	// 82: v_fma_mix_f32 v23, v0, v13, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v9)); v23 = U(r0); }
	if (ex) v13 = imov(3, 0, 1); // 83: v_interp_mov_f32_e32 v13, p20, attr3.x
	// 84: v_fma_mix_f32 v24, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v24 = U(r0); }
	// 85: v_max_f32_sdwa v16, vcc_hi, s60 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = U(fmax_e(F(s107), F(s60))); }
	// 86: v_rcp_f32_e32 v45, v14
	if (ex) { v45 = U((1.0 / flush(F(v14)))); }
	if (ex) v14 = imov(3, 2, 1); // 87: v_interp_mov_f32_e32 v14, p20, attr3.z
	// 88: v_fma_mix_f32 v15, 1.0, v13, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 89: v_fma_mix_f32 v9, 1.0, v13, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v9))); v9 = U(r0); }
	// 90: v_rcp_f32_e32 v47, v16
	if (ex) { v47 = U((1.0 / flush(F(v16)))); }
	// 91: v_mac_f32_e32 v27, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 92: image_sample v[11:13], v[20:21], s[8:15], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v20), F(v21))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 93: v_fma_mix_f32 v10, 1.0, v14, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 94: v_mac_f32_e32 v23, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v9 = imov(3, 2, 0); // 95: v_interp_mov_f32_e32 v9, p10, attr3.z
	// 96: v_mac_f32_e32 v24, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	if (ex) v15 = imov(2, 0, 2); // 97: v_interp_mov_f32_e32 v15, p0, attr2.x
	// 98: v_mul_f32_e32 v39, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v39 = U(r0); }
	// 99: s_load_dword s71, s[54:55], 0x140
	s71 = ubo(16);
	// 100: v_fma_mix_f32 v25, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v25 = U(r0); }
	// 101: v_fma_mix_f32 v19, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v19 = U(r0); }
	// 102: v_fma_mix_f32 v9, 1.0, v14, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v8))); v9 = U(r0); }
	// 103: v_mul_f32_e32 v29, v24, v27
	if (ex) { float r0 = esc_fmul(F(v24), F(v27)); v29 = U(r0); }
	// 104: v_cvt_f32_i32_e32 v31, v15
	if (ex) { v31 = U(float(int(v15))); }
	// 105: image_sample v[14:16], v[20:21], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v20), F(v21))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	m0 = ex && (F(s64) >= F(0x00000000u)); // 106: v_cmp_ge_f32_sdwa s[0:1], s64, 0 src0_sel:DWORD src1_sel:DWORD
	// 107: v_fma_mix_f32 v28, v0, v19, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v8)); v28 = U(r0); }
	// 108: v_fma_mix_f32 v8, v0, v25, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v8 >> 16u))); v8 = U(r0); }
	// 109: v_max_f32_sdwa v25, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = U(fmax_e(F(s107), F(s62))); }
	// 110: v_mac_f32_e64 v39, -v23, v27
	if (ex) { precise float r0 = (-F(v23)) * F(v27); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 111: s_load_dword vcc_hi, s[54:55], 0x78
	s107 = ubo(17);
	// 112: v_mac_f32_e32 v28, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 114: v_rcp_f32_e32 v49, vcc_hi
	if (ex) { v49 = U((1.0 / flush(F(s107)))); }
	// 115: v_rcp_f32_e32 v48, v25
	if (ex) { v48 = U((1.0 / flush(F(v25)))); }
	// 116: v_mad_f32 v25, v1, v10, v8
	if (ex) { precise float r0 = F(v1) * F(v10); precise float r1 = r0 + F(v8); v25 = U(r1); }
	// 117: image_sample v[8:10], v[20:21], s[40:47], s[32:35] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[3]); } }
	// 118: v_mul_f32_e32 v30, v23, v28
	if (ex) { float r0 = esc_fmul(F(v23), F(v28)); v30 = U(r0); }
	// 119: v_mac_f32_e64 v29, -v22, v28
	if (ex) { precise float r0 = (-F(v22)) * F(v28); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 120: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 121: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 123: v_cndmask_b32_e64 v18, v18, s64, s[0:1]
	if (ex) { v18 = (m0 ? s64 : v18); }
	// 124: v_mac_f32_e64 v30, -v24, v26
	if (ex) { precise float r0 = (-F(v24)) * F(v26); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 125: v_mul_f32_e32 v29, v31, v29
	if (ex) { float r0 = esc_fmul(F(v31), F(v29)); v29 = U(r0); }
	// 126: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 127: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 128: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 129: v_mul_f32_e32 v30, v31, v30
	if (ex) { float r0 = esc_fmul(F(v31), F(v30)); v30 = U(r0); }
	// 130: v_mul_f32_e32 v31, v31, v39
	if (ex) { float r0 = esc_fmul(F(v31), F(v39)); v31 = U(r0); }
	// 131: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 132: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 133: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	m72 = ex; // 134: s_mov_b64 s[72:73], exec
	// 136: v_mad_f32 v6, 2.0, s59, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s59); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 137: v_mad_f32 v7, 2.0, s63, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 138: v_mad_f32 v5, 2.0, s61, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s61); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 139: v_mad_f32 v4, 2.0, s69, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 140: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 141: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 142: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 143: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 144: v_mul_f32_sdwa v6, v36, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v36), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 145: v_mul_f32_sdwa v7, v38, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 146: v_mul_f32_sdwa v5, v37, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 147: v_mul_f32_sdwa v4, v49, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v49), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 149: v_mad_f32 v51, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 150: v_add_f32_e32 v6, s58, v6
	if (ex) { float r0 = esc_fadd(F(s58), F(v6)); v6 = U(r0); }
	// 151: v_add_f32_e32 v7, s62, v7
	if (ex) { float r0 = esc_fadd(F(s62), F(v7)); v7 = U(r0); }
	// 152: v_add_f32_e32 v5, s60, v5
	if (ex) { float r0 = esc_fadd(F(s60), F(v5)); v5 = U(r0); }
	// 153: v_mul_f32_e32 v18, v18, v4
	if (ex) { float r0 = esc_fmul(F(v18), F(v4)); v18 = U(r0); }
	// 154: v_mul_f32_e32 v4, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v4 = U(r0); }
	// 155: v_add_f32_sdwa v6, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 156: v_add_f32_sdwa v11, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 157: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 158: v_mad_f32 v50, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	// 159: v_mul_f32_e32 v7, v45, v6
	if (ex) { float r0 = esc_fmul(F(v45), F(v6)); v7 = U(r0); }
	// 160: v_mul_f32_e32 v37, v48, v11
	if (ex) { float r0 = esc_fmul(F(v48), F(v11)); v37 = U(r0); }
	// 161: v_mul_f32_e32 v5, v47, v5
	if (ex) { float r0 = esc_fmul(F(v47), F(v5)); v5 = U(r0); }
	// 162: v_mac_f32_e32 v4, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v4); v4 = U(r1); }
	m106 = ex && !(F(v7) <= F(s68)); // 163: v_cmp_nle_f32_sdwa vcc, v7, s68 src0_sel:DWORD src1_sel:DWORD
	// 164: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 165: v_cndmask_b32_e32 v6, 0, v7, vcc
	if (ex) { v6 = (m106 ? v7 : 0x00000000u); }
	m106 = ex && (F(s65) >= F(0x00000000u)); // 166: v_cmp_ge_f32_sdwa vcc, s65, 0 src0_sel:DWORD src1_sel:DWORD
	// 167: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 168: v_cndmask_b32_sdwa v45, v17, s65, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v45 = (m106 ? s65 : v17); }
	m106 = ex && !(F(v5) <= F(s68)); // 169: v_cmp_nle_f32_sdwa vcc, v5, s68 src0_sel:DWORD src1_sel:DWORD
	// 170: v_sqrt_f32_e32 v48, v4
	if (ex) { v48 = U(sqrt(flush(F(v4)))); }
	// 171: v_cndmask_b32_e32 v4, 0, v5, vcc
	if (ex) { v4 = (m106 ? v5 : 0x00000000u); }
	m106 = ex && !(F(v45) <= F(s68)); // 172: v_cmp_nle_f32_sdwa vcc, v45, s68 src0_sel:DWORD src1_sel:DWORD
	// 173: v_cndmask_b32_e32 v38, 0, v45, vcc
	if (ex) { v38 = (m106 ? v45 : 0x00000000u); }
	m106 = ex && !(F(v35) <= F(s68)); // 174: v_cmp_nle_f32_sdwa vcc, v35, s68 src0_sel:DWORD src1_sel:DWORD
	// 175: v_cndmask_b32_e32 v11, 0, v35, vcc
	if (ex) { v11 = (m106 ? v35 : 0x00000000u); }
	m106 = ex && !(F(v18) <= F(s68)); // 176: v_cmp_nle_f32_sdwa vcc, v18, s68 src0_sel:DWORD src1_sel:DWORD
	// 177: v_cndmask_b32_e32 v47, 0, v18, vcc
	if (ex) { v47 = (m106 ? v18 : 0x00000000u); }
	m106 = ex && !(F(v37) <= F(s68)); // 178: v_cmp_nle_f32_sdwa vcc, v37, s68 src0_sel:DWORD src1_sel:DWORD
	// 179: v_cndmask_b32_e32 v36, 0, v37, vcc
	if (ex) { v36 = (m106 ? v37 : 0x00000000u); }
	m106 = ex && !(F(s71) <= F(s68)); // 180: v_cmp_nle_f32_sdwa vcc, s71, s68 src0_sel:DWORD src1_sel:DWORD
	// 181: v_cndmask_b32_sdwa v12, 0, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? s71 : 0x00000000u); }
	ex = ex && (F(s68) < F(v18)); // 182: v_cmpx_lt_f32_e32 s68, v18
	// 184: s_load_dwordx4 s[8:11], s[54:55], 0x60
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	// 185: s_load_dword vcc_lo, s[54:55], 0x7c
	s106 = ubo(21);
	// 188: image_sample v[17:19], v[20:21], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); v19 = U(r[2]); } }
	// 189: v_mov_b32_e32 v39, vcc_lo
	if (ex) { v39 = s106; }
	// 190: v_mov_b32_e32 v41, s8
	if (ex) { v41 = s8; }
	// 191: v_mov_b32_e32 v42, s9
	if (ex) { v42 = s9; }
	// 192: v_mov_b32_e32 v40, s10
	if (ex) { v40 = s10; }
	// 194: v_mad_f32 v43, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 195: v_mad_f32 v44, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 196: v_mul_f32_e32 v17, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v17 = U(r0); }
	// 197: v_mac_f32_e32 v17, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 198: v_sub_f32_e32 v17, 1.0, v17
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v17)); v17 = U(r0); }
	// 199: v_max_f32_e32 v17, 0, v17
	if (ex) { v17 = U(fmax_e(F(0x00000000u), F(v17))); }
	// 200: v_sqrt_f32_e32 v46, v17
	if (ex) { v46 = U(sqrt(flush(F(v17)))); }
	ex = m72; // 201: s_mov_b64 exec, s[72:73]
	// 202: v_sub_f32_e32 v18, v43, v51
	if (ex) { float r0 = esc_fsub(F(v43), F(v51)); v18 = U(r0); }
	// 203: v_sub_f32_e32 v43, v44, v50
	if (ex) { float r0 = esc_fsub(F(v44), F(v50)); v43 = U(r0); }
	// 204: v_sub_f32_e32 v44, v46, v48
	if (ex) { float r0 = esc_fsub(F(v46), F(v48)); v44 = U(r0); }
	// 206: v_sub_f32_e32 v46, v41, v14
	if (ex) { float r0 = esc_fsub(F(v41), F(v14)); v46 = U(r0); }
	// 207: v_sub_f32_e32 v17, v42, v15
	if (ex) { float r0 = esc_fsub(F(v42), F(v15)); v17 = U(r0); }
	// 208: v_mac_f32_e32 v51, v18, v47
	if (ex) { precise float r0 = F(v18) * F(v47); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 209: v_mac_f32_e32 v50, v43, v47
	if (ex) { precise float r0 = F(v43) * F(v47); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 210: v_mad_f32 v43, v47, v44, v48
	if (ex) { precise float r0 = F(v47) * F(v44); precise float r1 = r0 + F(v48); v43 = U(r1); }
	// 211: v_sub_f32_e32 v40, v40, v16
	if (ex) { float r0 = esc_fsub(F(v40), F(v16)); v40 = U(r0); }
	// 212: v_sub_f32_e32 v44, v19, v13
	if (ex) { float r0 = esc_fsub(F(v19), F(v13)); v44 = U(r0); }
	// 213: v_mad_f32 v18, v47, v46, v14
	if (ex) { precise float r0 = F(v47) * F(v46); precise float r1 = r0 + F(v14); v18 = U(r1); }
	// 214: v_mul_f32_e32 v46, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v46 = U(r0); }
	// 216: v_mad_f32 v14, -v10, v47, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v47); precise float r1 = r0 + F(v10); v14 = U(r1); }
	// 217: v_sub_f32_e32 v10, v39, v8
	if (ex) { float r0 = esc_fsub(F(v39), F(v8)); v10 = U(r0); }
	// 218: v_mad_f32 v49, v47, v44, v13
	if (ex) { precise float r0 = F(v47) * F(v44); precise float r1 = r0 + F(v13); v49 = U(r1); }
	// 219: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 220: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 221: v_mac_f32_e32 v15, v17, v47
	if (ex) { precise float r0 = F(v17) * F(v47); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 222: v_mad_f32 v17, v50, v50, v46
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v46); v17 = U(r1); }
	// 223: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 224: v_mac_f32_e32 v16, v40, v47
	if (ex) { precise float r0 = F(v40) * F(v47); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 225: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 226: v_mac_f32_e32 v8, v10, v47
	if (ex) { precise float r0 = F(v10) * F(v47); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 227: v_mac_f32_e32 v17, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 228: v_rsq_f32_e32 v10, v17
	if (ex) { v10 = U(inversesqrt(flush(F(v17)))); }
	// 229: v_mul_f32_e32 v47, v10, v51
	if (ex) { float r0 = esc_fmul(F(v10), F(v51)); v47 = U(r0); }
	// 230: v_mul_f32_e32 v48, v10, v50
	if (ex) { float r0 = esc_fmul(F(v10), F(v50)); v48 = U(r0); }
	// 231: v_mul_f32_e32 v10, v10, v43
	if (ex) { float r0 = esc_fmul(F(v10), F(v43)); v10 = U(r0); }
	ex = ex && (F(s68) < F(v45)); // 232: v_cmpx_lt_f32_e32 s68, v45
	// 234: v_mac_f32_e64 v45, v45, -v14
	if (ex) { precise float r0 = F(v45) * (-F(v14)); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 235: s_load_dwordx2 vcc, s[54:55], 0xa0
	s106 = ubo(22);
	s107 = ubo(23);
	// 237: v_mad_f32 v39, vcc_hi, v8, -v8
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + (-F(v8)); v39 = U(r1); }
	// 238: v_mad_f32 v40, vcc_lo, v18, -v18
	if (ex) { precise float r0 = F(s106) * F(v18); precise float r1 = r0 + (-F(v18)); v40 = U(r1); }
	// 239: v_mad_f32 v43, vcc_lo, v15, -v15
	if (ex) { precise float r0 = F(s106) * F(v15); precise float r1 = r0 + (-F(v15)); v43 = U(r1); }
	// 240: v_mad_f32 v42, vcc_lo, v16, -v16
	if (ex) { precise float r0 = F(s106) * F(v16); precise float r1 = r0 + (-F(v16)); v42 = U(r1); }
	// 241: v_mad_f32 v39, v45, v39, v8
	if (ex) { precise float r0 = F(v45) * F(v39); precise float r1 = r0 + F(v8); v39 = U(r1); }
	// 242: v_mad_f32 v40, v45, v40, v18
	if (ex) { precise float r0 = F(v45) * F(v40); precise float r1 = r0 + F(v18); v40 = U(r1); }
	// 243: v_mad_f32 v44, v45, v43, v15
	if (ex) { precise float r0 = F(v45) * F(v43); precise float r1 = r0 + F(v15); v44 = U(r1); }
	// 244: v_mad_f32 v46, v45, v42, v16
	if (ex) { precise float r0 = F(v45) * F(v42); precise float r1 = r0 + F(v16); v46 = U(r1); }
	ex = m72; // 245: s_mov_b64 exec, s[72:73]
	// 246: v_sub_f32_e32 v40, v40, v18
	if (ex) { float r0 = esc_fsub(F(v40), F(v18)); v40 = U(r0); }
	// 247: v_sub_f32_e32 v41, v44, v15
	if (ex) { float r0 = esc_fsub(F(v44), F(v15)); v41 = U(r0); }
	// 248: v_sub_f32_e32 v42, v46, v16
	if (ex) { float r0 = esc_fsub(F(v46), F(v16)); v42 = U(r0); }
	// 249: v_sub_f32_e32 v43, v39, v8
	if (ex) { float r0 = esc_fsub(F(v39), F(v8)); v43 = U(r0); }
	// 250: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 251: v_mad_f32 v17, v38, v40, v18
	if (ex) { precise float r0 = F(v38) * F(v40); precise float r1 = r0 + F(v18); v17 = U(r1); }
	// 252: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 253: v_mad_f32 v13, v38, v42, v16
	if (ex) { precise float r0 = F(v38) * F(v42); precise float r1 = r0 + F(v16); v13 = U(r1); }
	// 254: v_mad_f32 v46, v38, v43, v8
	if (ex) { precise float r0 = F(v38) * F(v43); precise float r1 = r0 + F(v8); v46 = U(r1); }
	// 255: v_mac_f32_e32 v15, v41, v38
	if (ex) { precise float r0 = F(v41) * F(v38); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 256: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 257: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	ex = ex && (F(s68) < F(v7)); // 258: v_cmpx_lt_f32_e32 s68, v7
	// 260: s_load_dword vcc_lo, s[54:55], 0xcc
	s106 = ubo(24);
	// 261: s_load_dwordx4 s[0:3], s[54:55], 0xb0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 263: v_mov_b32_e32 v39, vcc_lo
	if (ex) { v39 = s106; }
	// 264: v_mov_b32_e32 v38, s0
	if (ex) { v38 = s0; }
	// 265: v_mov_b32_e32 v40, s1
	if (ex) { v40 = s1; }
	// 266: v_mov_b32_e32 v41, s2
	if (ex) { v41 = s2; }
	ex = m72; // 267: s_mov_b64 exec, s[72:73]
	m106 = m72; // 268: s_mov_b64 vcc, s[72:73]
	// 269: v_sub_f32_e32 v38, v38, v17
	if (ex) { float r0 = esc_fsub(F(v38), F(v17)); v38 = U(r0); }
	// 270: v_sub_f32_e32 v40, v40, v15
	if (ex) { float r0 = esc_fsub(F(v40), F(v15)); v40 = U(r0); }
	// 271: v_sub_f32_e32 v41, v41, v13
	if (ex) { float r0 = esc_fsub(F(v41), F(v13)); v41 = U(r0); }
	// 272: v_sub_f32_e32 v39, v39, v46
	if (ex) { float r0 = esc_fsub(F(v39), F(v46)); v39 = U(r0); }
	// 273: v_mad_f32 v16, -v14, v6, v14
	if (ex) { precise float r0 = (-F(v14)) * F(v6); precise float r1 = r0 + F(v14); v16 = U(r1); }
	// 274: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 275: v_mad_f32 v42, v6, v40, v15
	if (ex) { precise float r0 = F(v6) * F(v40); precise float r1 = r0 + F(v15); v42 = U(r1); }
	// 276: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 277: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 278: v_mac_f32_e32 v17, v38, v6
	if (ex) { precise float r0 = F(v38) * F(v6); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 279: v_mac_f32_e32 v13, v41, v6
	if (ex) { precise float r0 = F(v41) * F(v6); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 280: v_mac_f32_e32 v46, v39, v6
	if (ex) { precise float r0 = F(v39) * F(v6); precise float r1 = r0 + F(v46); v46 = U(r1); }
	ex = ex && (F(s68) < F(v5)); // 281: v_cmpx_lt_f32_e32 s68, v5
	// 283: s_load_dwordx4 s[0:3], s[54:55], 0xf0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 285: v_mov_b32_e32 v18, s0
	if (ex) { v18 = s0; }
	// 286: v_mov_b32_e32 v19, s1
	if (ex) { v19 = s1; }
	// 287: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m106; // 288: s_mov_b64 exec, vcc
	// 289: s_load_dword s17, s[56:57], 0x300
	s17 = ubo(31);
	// 290: v_sub_f32_e32 v18, v18, v17
	if (ex) { float r0 = esc_fsub(F(v18), F(v17)); v18 = U(r0); }
	// 291: v_sub_f32_e32 v19, v19, v42
	if (ex) { float r0 = esc_fsub(F(v19), F(v42)); v19 = U(r0); }
	// 292: v_sub_f32_e32 v8, v8, v13
	if (ex) { float r0 = esc_fsub(F(v8), F(v13)); v8 = U(r0); }
	// 293: v_sub_f32_e32 v5, 0x3f4ccccd, v46
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v46)); v5 = U(r0); }
	m106 = ex && (F(s71) > F(s68)); // 294: v_cmp_gt_f32_sdwa vcc, s71, s68 src0_sel:DWORD src1_sel:DWORD
	// 295: v_mad_f32 v41, v4, v18, v17
	if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v17); v41 = U(r1); }
	// 296: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 297: v_mac_f32_e32 v42, v19, v4
	if (ex) { precise float r0 = F(v19) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 298: v_mac_f32_e32 v13, v8, v4
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 299: v_mac_f32_e32 v46, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 300: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 301: v_mac_f32_e64 v16, v4, -v16
	if (ex) { precise float r0 = F(v4) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 302: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 303: s_load_dword s16, s[56:57], 0x970
	s16 = ubo(32);
	bool c303 = m106; // 304: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c303) {
		// 305: s_load_dwordx2 vcc, s[54:55], 0x138
		s106 = ubo(33);
		s107 = ubo(34);
		// 307: s_load_dword s18, s[54:55], 0x130
		s18 = ubo(35);
		// 309: v_mad_f32 v7, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v7 = U(r1); }
		// 310: v_mad_f32 v8, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v8 = U(r1); }
		// 311: image_sample v[4:6], v[20:21], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 312: v_mul_f32_sdwa v14, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v14 = U(r0); }
		// 313: image_sample v7, v[7:8], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 315: v_mul_f32_e32 v8, v14, v4
		if (ex) { float r0 = esc_fmul(F(v14), F(v4)); v8 = U(r0); }
		// 317: v_mul_f32_e32 v4, v14, v7
		if (ex) { float r0 = esc_fmul(F(v14), F(v7)); v4 = U(r0); }
		// 318: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 319: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 320: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 321: v_mul_f32_e32 v43, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v43 = U(r0); }
	// 322: v_mul_f32_e32 v44, v5, v12
	if (ex) { float r0 = esc_fmul(F(v5), F(v12)); v44 = U(r0); }
	// 323: v_mul_f32_e32 v45, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v45 = U(r0); }
	// 324: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 325: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 326: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 327: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 328: s_mov_b64 s[4:5], exec
	ex = ex && (F(s68) < F(v37)); // 329: v_cmpx_lt_f32_e32 s68, v37
	// 331: s_load_dword vcc_lo, s[54:55], 0x16c
	s106 = ubo(36);
	// 332: s_load_dwordx4 s[0:3], s[54:55], 0x150
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 334: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 335: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 336: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 337: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 338: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 339: s_mov_b32 s14, 1.0
	// 340: v_mac_f32_e64 v47, v36, -v47
	if (ex) { precise float r0 = F(v36) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 341: v_add_f32_e32 v12, v36, v10
	if (ex) { float r0 = esc_fadd(F(v36), F(v10)); v12 = U(r0); }
	// 342: v_mac_f32_e64 v48, v36, -v48
	if (ex) { precise float r0 = F(v36) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 343: v_sub_f32_e32 v6, v6, v41
	if (ex) { float r0 = esc_fsub(F(v6), F(v41)); v6 = U(r0); }
	// 344: v_sub_f32_e32 v7, v7, v42
	if (ex) { float r0 = esc_fsub(F(v7), F(v42)); v7 = U(r0); }
	// 345: v_mul_f32_e32 v14, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v14 = U(r0); }
	// 346: v_mac_f32_e64 v12, v36, -v10
	if (ex) { precise float r0 = F(v36) * (-F(v10)); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 347: v_sub_f32_e32 v5, v5, v13
	if (ex) { float r0 = esc_fsub(F(v5), F(v13)); v5 = U(r0); }
	// 348: v_sub_f32_e32 v4, v4, v46
	if (ex) { float r0 = esc_fsub(F(v4), F(v46)); v4 = U(r0); }
	m106 = ex && (F(s68) < F(v35)); // 349: v_cmp_lt_f32_e32 vcc, s68, v35
	// 350: v_mac_f32_e32 v14, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 351: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 352: v_mac_f32_e32 v41, v6, v36
	if (ex) { precise float r0 = F(v6) * F(v36); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 353: v_mac_f32_e32 v42, v7, v36
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 354: v_mac_f32_e32 v13, v5, v36
	if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 355: v_mac_f32_e32 v14, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 356: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 357: v_mac_f32_e32 v46, v4, v36
	if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 358: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 359: v_mac_f32_e64 v16, v36, -v16
	if (ex) { precise float r0 = F(v36) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 360: v_rsq_f32_e32 v17, v14
	if (ex) { v17 = U(inversesqrt(flush(F(v14)))); }
	// 361: v_mac_f32_e64 v49, v36, -v49
	if (ex) { precise float r0 = F(v36) * (-F(v49)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 362: v_mul_f32_e32 v19, v17, v47
	if (ex) { float r0 = esc_fmul(F(v17), F(v47)); v19 = U(r0); }
	// 363: v_mul_f32_e32 v18, v17, v48
	if (ex) { float r0 = esc_fmul(F(v17), F(v48)); v18 = U(r0); }
	// 364: v_mul_f32_e32 v17, v17, v12
	if (ex) { float r0 = esc_fmul(F(v17), F(v12)); v17 = U(r0); }
	bool c364 = subgroupAny(m106); // 365: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c364) {
		// 366: v_fma_mix_f32 v36, 1.0, v34, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v32))); v36 = U(r0); }
		// 367: s_load_dwordx2 vcc, s[54:55], 0x1e0
		s106 = ubo(40);
		s107 = ubo(41);
		if (ex) v35 = imov(1, 1, 2); // 369: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 371: v_mad_f32 v4, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v4 = U(r1); }
		// 372: v_mad_f32 v5, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v5 = U(r1); }
		if (ex) v20 = imov(1, 1, 1); // 373: v_interp_mov_f32_e32 v20, p20, attr1.y
		if (ex) v21 = imov(1, 1, 0); // 374: v_interp_mov_f32_e32 v21, p10, attr1.y
		// 375: s_load_dword vcc_hi, s[56:57], 0x2d8
		s107 = ubo(42);
		// 376: s_load_dwordx2 s[10:11], s[54:55], 0x1c0
		s10 = ubo(43);
		s11 = ubo(44);
		// 377: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 378: v_fma_mix_f32 v34, 1.0, v20, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v35 >> 16u)))); v34 = U(r0); }
		// 379: v_fma_mix_f32 v38, 1.0, v21, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v35 >> 16u)))); v38 = U(r0); }
		// 380: v_fma_mix_f32 v37, 1.0, v21, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v35))); v37 = U(r0); }
		// 381: v_fma_mix_f32 v21, 1.0, v20, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v35))); v21 = U(r0); }
		// 382: v_fma_mix_f32 v20, v0, v36, v32 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v32)); v20 = U(r0); }
		// 383: v_fma_mix_f32 v32, 1.0, v33, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v32 = U(r0); }
		// 384: v_fma_mix_f32 v14, v0, v38, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v35 >> 16u))); v14 = U(r0); }
		// 385: v_fma_mix_f32 v12, v0, v37, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v35)); v12 = U(r0); }
		// 386: s_load_dwordx2 s[8:9], s[56:57], 0x2d0
		s8 = ubo(45);
		s9 = ubo(46);
		// 388: v_mul_f32_e32 v37, s10, v17
		if (ex) { float r0 = esc_fmul(F(s10), F(v17)); v37 = U(r0); }
		// 389: v_mac_f32_e32 v20, v32, v1
		if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
		// 390: v_mac_f32_e32 v14, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 391: v_mac_f32_e32 v12, v21, v1
		if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 392: s_load_dwordx2 s[12:13], s[54:55], 0x1b0
		s12 = ubo(47);
		s13 = ubo(48);
		// 393: s_load_dword vcc_lo, s[54:55], 0x1b8
		s106 = ubo(49);
		// 394: v_add_f32_e32 v33, vcc_hi, v20
		if (ex) { float r0 = esc_fadd(F(s107), F(v20)); v33 = U(r0); }
		// 395: v_add_f32_e32 v32, s9, v14
		if (ex) { float r0 = esc_fadd(F(s9), F(v14)); v32 = U(r0); }
		// 396: v_add_f32_e32 v21, s8, v12
		if (ex) { float r0 = esc_fadd(F(s8), F(v12)); v21 = U(r0); }
		// 398: v_sub_f32_sdwa v20, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v20 = U(r0); }
		// 399: s_load_dwordx4 s[20:23], s[54:55], 0x1a0
		s20 = ubo(50);
		s21 = ubo(51);
		s22 = ubo(52);
		// 400: v_sub_f32_e32 v38, vcc_hi, v33
		if (ex) { float r0 = esc_fsub(F(s107), F(v33)); v38 = U(r0); }
		// 401: v_sub_f32_e32 v35, s9, v32
		if (ex) { float r0 = esc_fsub(F(s9), F(v32)); v35 = U(r0); }
		// 402: v_sub_f32_e32 v34, s8, v21
		if (ex) { float r0 = esc_fsub(F(s8), F(v21)); v34 = U(r0); }
		// 403: v_rcp_f32_e32 v33, v20
		if (ex) { v33 = U((1.0 / flush(F(v20)))); }
		// 405: v_mul_f32_sdwa v32, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v32 = U(r0); }
		// 406: v_mul_f32_sdwa v21, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v21 = U(r0); }
		// 407: v_mul_f32_sdwa v20, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v20 = U(r0); }
		// 408: v_mul_f32_e32 v36, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v36 = U(r0); }
		// 409: s_load_dword s14, s[54:55], 0x1d0
		s14 = ubo(53);
		// 410: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 411: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 412: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 413: v_mul_f32_e32 v36, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v36 = U(r0); }
		// 414: v_mul_f32_e32 v34, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v34 = U(r0); }
		// 415: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 417: v_mad_f32 v38, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 418: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 419: v_mul_f32_e32 v4, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v4 = U(r0); }
		// 420: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 421: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 422: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 423: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 424: v_mul_f32_e32 v12, v4, v19
		if (ex) { float r0 = esc_fmul(F(v4), F(v19)); v12 = U(r0); }
		// 425: v_mul_f32_e32 v14, v4, v18
		if (ex) { float r0 = esc_fmul(F(v4), F(v18)); v14 = U(r0); }
		// 426: v_madak_f32 v4, v4, v17, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 427: v_mac_f32_e32 v12, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 428: v_mac_f32_e32 v14, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 429: v_mul_f32_e32 v37, v12, v12
		if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v37 = U(r0); }
		// 430: v_mac_f32_e32 v37, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 431: v_mac_f32_e32 v37, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 432: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 433: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 434: v_mad_f32 v4, v4, v37, -1.0
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 435: v_mul_f32_e32 v37, v39, v12
		if (ex) { float r0 = esc_fmul(F(v39), F(v12)); v37 = U(r0); }
		// 436: v_mul_f32_e32 v5, v39, v14
		if (ex) { float r0 = esc_fmul(F(v39), F(v14)); v5 = U(r0); }
		// 437: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 438: v_mul_f32_e32 v39, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v39 = U(r0); }
		// 439: v_mul_f32_e32 v38, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v38 = U(r0); }
		// 440: v_mul_f32_e32 v12, v28, v37
		if (ex) { float r0 = esc_fmul(F(v28), F(v37)); v12 = U(r0); }
		// 441: v_mad_f32 v14, v30, v5, v39
		if (ex) { precise float r0 = F(v30) * F(v5); precise float r1 = r0 + F(v39); v14 = U(r1); }
		// 442: v_mad_f32 v15, v29, v5, v38
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v38); v15 = U(r1); }
		// 443: v_mac_f32_e32 v12, v5, v31
		if (ex) { precise float r0 = F(v5) * F(v31); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 444: v_mac_f32_e32 v14, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 445: v_mac_f32_e32 v15, v4, v23
		if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 446: v_mac_f32_e32 v12, v4, v24
		if (ex) { precise float r0 = F(v4) * F(v24); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 447: v_mul_f32_e32 v4, v14, v14
		if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v4 = U(r0); }
		// 448: v_mul_f32_e32 v5, v14, v36
		if (ex) { float r0 = esc_fmul(F(v14), F(v36)); v5 = U(r0); }
		// 449: v_mac_f32_e32 v4, v15, v15
		if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 450: v_mac_f32_e32 v5, v34, v15
		if (ex) { precise float r0 = F(v34) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 451: v_mad_f32 v34, v12, v12, v4
		if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v4); v34 = U(r1); }
		// 452: v_mad_f32 v4, v12, v35, v5
		if (ex) { precise float r0 = F(v12) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 453: v_rsq_f32_e32 v5, v34
		if (ex) { v5 = U(inversesqrt(flush(F(v34)))); }
		// 454: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 455: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 456: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 457: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 458: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 459: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 460: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 461: v_mul_f32_sdwa v5, v33, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 462: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 463: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 464: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 465: v_mul_f32_e32 v4, v32, v5
		if (ex) { float r0 = esc_fmul(F(v32), F(v5)); v4 = U(r0); }
		// 466: v_mul_f32_e32 v35, v21, v5
		if (ex) { float r0 = esc_fmul(F(v21), F(v5)); v35 = U(r0); }
		// 467: v_mul_f32_e32 v5, v20, v5
		if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v5 = U(r0); }
	}
	// 468: v_mul_f32_e32 v27, v27, v19
	if (ex) { float r0 = esc_fmul(F(v27), F(v19)); v27 = U(r0); }
	// 469: v_mul_f32_e32 v26, v26, v19
	if (ex) { float r0 = esc_fmul(F(v26), F(v19)); v26 = U(r0); }
	// 470: v_mul_f32_e32 v28, v28, v19
	if (ex) { float r0 = esc_fmul(F(v28), F(v19)); v28 = U(r0); }
	// 471: v_interp_p1_f32_e32 v21, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 472: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 473: v_mad_f32 v19, v30, v18, v27
	if (ex) { precise float r0 = F(v30) * F(v18); precise float r1 = r0 + F(v27); v19 = U(r1); }
	// 474: v_mad_f32 v27, v29, v18, v26
	if (ex) { precise float r0 = F(v29) * F(v18); precise float r1 = r0 + F(v26); v27 = U(r1); }
	// 475: v_mac_f32_e32 v28, v18, v31
	if (ex) { precise float r0 = F(v18) * F(v31); precise float r1 = r0 + F(v28); v28 = U(r1); }
	if (ex) v21 = iattr(0, 2); // 476: v_interp_p2_f32_e32 v21, v1, attr0.z
	// 477: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 478: v_mac_f32_e32 v19, v17, v22
	if (ex) { precise float r0 = F(v17) * F(v22); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 479: v_mac_f32_e32 v27, v17, v23
	if (ex) { precise float r0 = F(v17) * F(v23); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 480: v_mac_f32_e32 v28, v17, v24
	if (ex) { precise float r0 = F(v17) * F(v24); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 481: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	if (ex) v20 = iattr(0, 1); // 482: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 483: v_mul_f32_e32 v26, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v26 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 484: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 486: v_mad_f32 v1, v9, s14, -v9
	if (ex) { precise float r0 = F(v9) * F(s14); precise float r1 = r0 + (-F(v9)); v1 = U(r1); }
	// 487: s_load_dword vcc_lo, s[54:55], 0x20
	s106 = ubo(54);
	// 488: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	// 489: v_mad_f32 v17, v27, v27, v26
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v26); v17 = U(r1); }
	// 490: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 491: s_load_dwordx2 s[0:1], s[56:57], 0x2a8
	s0 = ubo(55);
	s1 = ubo(56);
	// 492: v_mac_f32_e32 v9, v1, v11
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 493: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 494: v_mac_f32_e32 v17, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 495: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 496: v_mac_f32_e32 v43, v11, v4
	if (ex) { precise float r0 = F(v11) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 497: v_mac_f32_e32 v44, v11, v35
	if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 499: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 500: v_rsq_f32_e32 v14, v17
	if (ex) { v14 = U(inversesqrt(flush(F(v17)))); }
	// 501: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 502: v_mac_f32_e32 v45, v11, v5
	if (ex) { precise float r0 = F(v11) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 503: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 504: s_mov_b64 s[2:3], exec
	// 505: v_mul_f32_e32 v12, v14, v19
	if (ex) { float r0 = esc_fmul(F(v14), F(v19)); v12 = U(r0); }
	// 506: v_mul_f32_e32 v15, v14, v28
	if (ex) { float r0 = esc_fmul(F(v14), F(v28)); v15 = U(r0); }
	// 507: v_mul_f32_e32 v11, v14, v27
	if (ex) { float r0 = esc_fmul(F(v14), F(v27)); v11 = U(r0); }
	// 508: v_mad_f32 v2, |v14|, |v27|, |v12|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v27)); precise float r1 = r0 + abs(F(v12)); v2 = U(r1); }
	// 509: v_mac_f32_e64 v2, |v28|, |v14|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v14)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 510: v_rcp_f32_e32 v17, v2
	if (ex) { v17 = U((1.0 / flush(F(v2)))); }
	// 511: v_mul_f32_e32 v14, v17, v15
	if (ex) { float r0 = esc_fmul(F(v17), F(v15)); v14 = U(r0); }
	// 512: v_mul_f32_e32 v15, v17, v12
	if (ex) { float r0 = esc_fmul(F(v17), F(v12)); v15 = U(r0); }
	// 513: v_mul_f32_e32 v12, v17, v11
	if (ex) { float r0 = esc_fmul(F(v17), F(v11)); v12 = U(r0); }
	// 514: v_mov_b32_e32 v11, v15
	if (ex) { v11 = v15; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 515: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v15)); // 517: v_cmp_le_f32_e32 vcc, 0, v15
	// 518: v_add_f32_sdwa v11, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v11 = U(r0); }
	// 519: v_add_f32_sdwa v14, -1.0, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v15))); v14 = U(r0); }
	// 520: v_cndmask_b32_sdwa v11, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 521: v_cmp_le_f32_e32 vcc, 0, v12
	// 522: v_cndmask_b32_sdwa v12, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v14))) : v14); }
	ex = m2; // 523: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 524: s_bfm_b32 vcc_lo, 4, 20
	// 525: v_max_f32_sdwa v14, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v14 = U(cl); }
	// 526: v_max_f32_sdwa v15, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v15 = U(cl); }
	// 527: v_fma_f32 v16, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 528: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 529: v_log_f32_sdwa v12, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v42))))); }
	// 530: v_mad_f32 v10, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 531: v_mad_f32 v14, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 532: v_mad_f32 v15, 0x457ff000, v16, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 533: v_mul_f32_e32 v16, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v16 = U(r0); }
	// 534: v_add_f32_sdwa v13, |v22|, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v23))); v13 = U(r0); }
	// 535: v_cvt_u32_f32_e32 v17, v10
	if (ex) { v17 = cvt_u32(F(v10)); }
	// 536: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 537: v_cvt_u32_f32_e32 v14, v15
	if (ex) { v14 = cvt_u32(F(v15)); }
	// 538: v_fma_f32 v15, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 539: v_exp_f32_e32 v16, v16
	if (ex) { v16 = U(exp2(flush(F(v16)))); }
	// 540: v_lshl_or_b32 v11, v17, 4, 1
	if (ex) { v11 = ((v17 << (0x00000004u & 31u)) | 0x00000001u); }
	// 541: v_mul_f32_e32 v19, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v19 = U(r0); }
	// 542: v_mul_f32_e32 v17, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v17 = U(r0); }
	// 543: v_log_f32_sdwa v8, |v41| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v41))))); }
	// 544: v_add_f32_sdwa v18, v13, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v24))); v18 = U(r0); }
	// 545: v_and_b32_e32 v20, 0xfffff0ff, v11
	if (ex) { v20 = (0xfffff0ffu & v11); }
	// 546: v_and_b32_e32 v11, 0xfff, v14
	if (ex) { v11 = (0x00000fffu & v14); }
	// 547: v_mad_f32 v12, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 548: v_mul_f32_e32 v9, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v9 = U(r0); }
	// 549: v_cvt_pk_u8_f32 v13, v19, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v19), 0x00000003u, 0x00000000u); }
	// 550: v_lshl_or_b32 v15, v10, 8, v20
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v20); }
	// 551: v_exp_f32_e32 v10, v17
	if (ex) { v10 = U(exp2(flush(F(v17)))); }
	// 552: v_mul_f32_e32 v14, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v14 = U(r0); }
	// 553: v_rcp_f32_e32 v8, v18
	if (ex) { v8 = U((1.0 / flush(F(v18)))); }
	// 554: v_max_f32_sdwa v7, 0, v49 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v49)), 0.0, 1.0); v7 = U(cl); }
	// 555: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 556: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 557: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 558: v_max_f32_sdwa v6, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v6 = U(cl); }
	// 559: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 560: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 561: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 562: v_mul_f32_e32 v9, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v9 = U(r0); }
	// 563: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 564: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 565: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 566: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 567: v_cvt_pk_u8_f32 v13, v10, 1, v13
	if (ex) { v13 = cvt_pk_u8(F(v10), 0x00000001u, v13); }
	// 568: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 569: v_mul_f32_e32 v10, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v10 = U(r0); }
	// 570: v_cvt_pk_u8_f32 v6, v7, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v15); }
	// 571: v_cvt_pk_u8_f32 v7, v12, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000003u, v11); }
	// 572: v_mul_f32_e32 v11, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v11 = U(r0); }
	// 573: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 574: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 575: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 577: v_cmp_le_f32_e32 vcc, 0, v10
	// 578: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 579: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 580: v_cmp_le_f32_e32 vcc, 0, v11
	// 581: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 582: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 583: s_mov_b64 exec, s[2:3]
	// 584: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 585: v_mul_f32_e32 v4, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v4 = U(r0); }
	// 586: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 587: v_mul_f32_e32 v3, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v3 = U(r0); }
	// 588: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 589: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 590: v_mul_f32_e32 v5, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v5 = U(r0); }
	// 591: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 592: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 593: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 594: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 595: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 596: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 597: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 598: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 599: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 600: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 601: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 602: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m52; // 603: s_mov_b64 exec, s[52:53]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 604: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 605: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 606: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 607: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 608: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 609: exp mrt5 v1, v1, v2, v2 done compr
}
