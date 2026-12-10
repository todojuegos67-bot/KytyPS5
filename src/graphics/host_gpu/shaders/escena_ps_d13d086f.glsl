// GENERADO por tools/rn/escena/gen.py desde d13d086f9764624c (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s70 = 0x3d4ccccdu; // 5: s_mov_b32 s70, 0x3d4ccccd
	// 11: s_load_dwordx2 s[2:3], s[58:59], 0xd8
	s2 = ubo(0);
	s3 = ubo(1);
	// 12: s_load_dwordx2 s[62:63], s[58:59], 0x114
	s62 = ubo(2);
	s63 = ubo(3);
	// 13: s_load_dword s72, s[58:59], 0x108
	s72 = ubo(4);
	// 14: s_load_dwordx2 s[66:67], s[58:59], 0x178
	s66 = ubo(5);
	s67 = ubo(6);
	// 15: s_load_dword vcc_lo, s[58:59], 0x1dc
	s106 = ubo(7);
	// 16: s_load_dword s71, s[58:59], 0x88
	s71 = ubo(8);
	// 18: s_load_dword vcc_hi, s[58:59], 0xc8
	s107 = ubo(9);
	// 20: s_load_dwordx2 s[64:65], s[58:59], 0x1f0
	s64 = ubo(10);
	s65 = ubo(11);
	// 21: s_load_dword s68, s[58:59], 0x38
	s68 = ubo(12);
	// 22: s_load_dword s69, s[58:59], 0x140
	s69 = ubo(13);
	m56 = ex; // 23: s_mov_b64 s[56:57], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	// 26: s_load_dwordx2 s[0:1], s[60:61], 0x6b4
	s0 = ubo(14);
	s1 = ubo(15);
	if (ex) v32 = imov(1, 2, 2); // 27: v_interp_mov_f32_e32 v32, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 28: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v8 = imov(3, 3, 2); // 29: v_interp_mov_f32_e32 v8, p0, attr3.w
	if (ex) v9 = imov(3, 3, 0); // 30: v_interp_mov_f32_e32 v9, p10, attr3.w
	if (ex) v33 = imov(1, 2, 1); // 31: v_interp_mov_f32_e32 v33, p20, attr1.z
	if (ex) v7 = imov(3, 3, 1); // 32: v_interp_mov_f32_e32 v7, p20, attr3.w
	// 33: v_fma_mix_f32 v6, 1.0, v34, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v32 >> 16u)))); v6 = U(r0); }
	if (ex) v4 = imov(3, 1, 0); // 34: v_interp_mov_f32_e32 v4, p10, attr3.y
	// 35: v_fma_mix_f32 v10, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v10 = U(r0); }
	// 36: v_fma_mix_f32 v5, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v5 = U(r0); }
	// 37: v_fma_mix_f32 v11, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v11 = U(r0); }
	// 38: v_fma_mix_f32 v20, v0, v6, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v32 >> 16u))); v20 = U(r0); }
	// 39: v_fma_mix_f32 v6, 1.0, v7, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v8))); v6 = U(r0); }
	// 40: v_fma_mix_f32 v9, v0, v10, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v8)); v9 = U(r0); }
	// 41: v_fma_mix_f32 v7, 1.0, v7, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v8 >> 16u)))); v7 = U(r0); }
	// 42: v_fma_mix_f32 v10, v0, v11, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v8 >> 16u))); v10 = U(r0); }
	if (ex) v8 = imov(3, 1, 1); // 43: v_interp_mov_f32_e32 v8, p20, attr3.y
	// 44: v_mac_f32_e32 v20, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v5 = imov(3, 1, 2); // 45: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 46: v_mac_f32_e32 v9, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 47: v_mac_f32_e32 v10, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	if (ex) v7 = imov(1, 3, 1); // 48: v_interp_mov_f32_e32 v7, p20, attr1.w
	if (ex) v19 = imov(3, 0, 1); // 49: v_interp_mov_f32_e32 v19, p20, attr3.x
	// 50: v_fma_mix_f32 v6, 1.0, v8, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v5 >> 16u)))); v6 = U(r0); }
	// 51: v_fma_mix_f32 v8, 1.0, v8, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v5))); v8 = U(r0); }
	// 52: v_fma_mix_f32 v14, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v14 = U(r0); }
	// 53: image_sample v[11:12], v[9:10], s[12:19], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v9), F(v10))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); } }
	// 54: v_fma_mix_f32 v9, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v9 = U(r0); }
	if (ex) v4 = imov(2, 0, 2); // 55: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 56: v_rcp_f32_e32 v36, s72
	if (ex) { v36 = U((1.0 / flush(F(s72)))); }
	// 57: v_max_f32_sdwa v17, s70, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = U(fmax_e(F(s70), F(s62))); }
	// 58: v_rcp_f32_e32 v24, vcc_lo
	if (ex) { v24 = U((1.0 / flush(F(s106)))); }
	// 59: s_load_dword vcc_lo, s[58:59], 0x168
	s106 = ubo(16);
	// 60: v_fma_mix_f32 v26, v0, v9, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v5 >> 16u))); v26 = U(r0); }
	if (ex) v9 = imov(1, 3, 0); // 61: v_interp_mov_f32_e32 v9, p10, attr1.w
	// 63: v_rcp_f32_e32 v52, vcc_lo
	if (ex) { v52 = U((1.0 / flush(F(s106)))); }
	// 64: v_rcp_f32_e32 v49, v17
	if (ex) { v49 = U((1.0 / flush(F(v17)))); }
	// 65: v_max_f32_sdwa v13, s70, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = U(fmax_e(F(s70), F(s66))); }
	// 66: v_fma_mix_f32 v27, v0, v14, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v5)); v27 = U(r0); }
	if (ex) v5 = imov(1, 3, 2); // 67: v_interp_mov_f32_e32 v5, p0, attr1.w
	// 68: v_mul_f32_sdwa v25, s64, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s64), F(v24)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	// 69: v_mac_f32_e32 v26, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 70: v_rcp_f32_e32 v38, vcc_hi
	if (ex) { v38 = U((1.0 / flush(F(s107)))); }
	// 71: s_load_dword vcc_hi, s[58:59], 0x78
	s107 = ubo(17);
	// 72: v_fma_mix_f32 v6, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v6 = U(r0); }
	// 73: v_fma_mix_f32 v7, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v7 = U(r0); }
	// 74: v_fma_mix_f32 v10, 1.0, v9, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v5 >> 16u)))); v10 = U(r0); }
	// 75: v_rcp_f32_e32 v39, v13
	if (ex) { v39 = U((1.0 / flush(F(v13)))); }
	// 76: v_mul_f32_e32 v35, s65, v25
	if (ex) { float r0 = esc_fmul(F(s65), F(v25)); v35 = U(r0); }
	// 77: v_mac_f32_e32 v27, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 78: v_fma_mix_f32 v8, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v8 = U(r0); }
	// 79: v_fma_mix_f32 v22, v0, v10, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v5 >> 16u))); v22 = U(r0); }
	// 81: v_rcp_f32_e32 v47, vcc_hi
	if (ex) { v47 = U((1.0 / flush(F(s107)))); }
	m106 = ex && (F(s1) >= F(0x00000000u)); // 82: v_cmp_ge_f32_sdwa vcc, s1, 0 src0_sel:DWORD src1_sel:DWORD
	m14 = ex && (F(s0) >= F(0x00000000u)); // 83: v_cmp_ge_f32_sdwa s[14:15], s0, 0 src0_sel:DWORD src1_sel:DWORD
	// 84: v_fma_mix_f32 v21, v0, v8, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v5)); v21 = U(r0); }
	if (ex) v8 = imov(3, 0, 2); // 85: v_interp_mov_f32_e32 v8, p0, attr3.x
	// 86: v_mac_f32_e32 v22, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 87: v_max_f32_sdwa v23, s70, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = U(fmax_e(F(s70), F(s2))); }
	// 88: v_cvt_f32_i32_e32 v31, v4
	if (ex) { v31 = U(float(int(v4))); }
	if (ex) v4 = imov(3, 0, 0); // 89: v_interp_mov_f32_e32 v4, p10, attr3.x
	// 90: v_mac_f32_e32 v21, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 91: v_fma_mix_f32 v18, 1.0, v19, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v8))); v18 = U(r0); }
	// 92: v_fma_mix_f32 v19, 1.0, v19, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v8 >> 16u)))); v19 = U(r0); }
	// 93: v_mul_f32_e32 v46, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v46 = U(r0); }
	// 94: v_fma_mix_f32 v10, 1.0, v4, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 95: image_sample v[14:16], v[20:21], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v20), F(v21))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 96: v_fma_mix_f32 v9, 1.0, v4, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v8))); v9 = U(r0); }
	// 97: image_sample v[4:7], v[20:21], s[4:11], s[52:55] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 98: v_rcp_f32_e32 v48, v23
	if (ex) { v48 = U((1.0 / flush(F(v23)))); }
	// 99: v_fma_mix_f32 v54, v0, v10, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v8 >> 16u))); v54 = U(r0); }
	if (ex) v10 = imov(3, 2, 2); // 100: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 101: v_fma_mix_f32 v53, v0, v9, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v8)); v53 = U(r0); }
	if (ex) v8 = imov(3, 2, 0); // 102: v_interp_mov_f32_e32 v8, p10, attr3.z
	// 103: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 104: v_mac_f32_e32 v54, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 105: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 106: v_mac_f32_e32 v53, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v53); v53 = U(r1); }
	if (ex) v18 = imov(3, 2, 1); // 107: v_interp_mov_f32_e32 v18, p20, attr3.z
	// 108: v_fma_mix_f32 v9, 1.0, v8, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v10))); v9 = U(r0); }
	// 109: v_fma_mix_f32 v8, 1.0, v8, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v10 >> 16u)))); v8 = U(r0); }
	// 111: v_cndmask_b32_e64 v12, v12, s0, s[14:15]
	if (ex) { v12 = (m14 ? s0 : v12); }
	// 112: v_mac_f32_e64 v46, -v53, v27
	if (ex) { precise float r0 = (-F(v53)) * F(v27); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 113: v_fma_mix_f32 v17, 1.0, v18, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	// 114: v_fma_mix_f32 v18, 1.0, v18, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v10))); v18 = U(r0); }
	// 115: v_fma_mix_f32 v23, v0, v9, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v10)); v23 = U(r0); }
	// 116: v_mul_f32_e32 v29, v54, v27
	if (ex) { float r0 = esc_fmul(F(v54), F(v27)); v29 = U(r0); }
	// 117: v_fma_mix_f32 v25, v0, v8, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v10 >> 16u))); v25 = U(r0); }
	// 118: image_sample v[8:10], v[20:21], s[28:35], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v20), F(v21))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[3]); } }
	// 119: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 120: v_mac_f32_e32 v23, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 121: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 122: v_mov_b32_e32 v45, 1.0
	if (ex) { v45 = 0x3f800000u; }
	// 123: v_mov_b32_e32 v42, 1.0
	if (ex) { v42 = 0x3f800000u; }
	// 124: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 125: v_mul_f32_e32 v30, v53, v23
	if (ex) { float r0 = esc_fmul(F(v53), F(v23)); v30 = U(r0); }
	// 126: v_mac_f32_e64 v29, -v22, v23
	if (ex) { precise float r0 = (-F(v22)) * F(v23); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 127: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 128: v_mac_f32_e32 v25, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 129: image_sample v[17:19], v[20:21], s[44:51], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); v19 = U(r[2]); } }
	// 130: v_mac_f32_e64 v30, -v54, v26
	if (ex) { precise float r0 = (-F(v54)) * F(v26); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 131: v_mul_f32_e32 v29, v31, v29
	if (ex) { float r0 = esc_fmul(F(v31), F(v29)); v29 = U(r0); }
	m74 = ex; // 132: s_mov_b64 s[74:75], exec
	// 133: v_mul_f32_e32 v30, v31, v30
	if (ex) { float r0 = esc_fmul(F(v31), F(v30)); v30 = U(r0); }
	// 134: v_mul_f32_e32 v31, v31, v46
	if (ex) { float r0 = esc_fmul(F(v31), F(v46)); v31 = U(r0); }
	// 135: v_cndmask_b32_sdwa v46, v11, s1, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v46 = (m106 ? s1 : v11); }
	// 137: v_mad_f32 v50, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	// 138: v_mad_f32 v51, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 140: v_mad_f32 v6, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 141: v_mad_f32 v11, 2.0, s63, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v5); v11 = U(r1); }
	// 142: v_mad_f32 v7, 2.0, s67, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 143: v_mul_f32_e32 v5, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v5 = U(r0); }
	// 144: v_mad_f32 v4, 2.0, s71, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 145: v_add_f32_e32 v14, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v14 = U(r0); }
	// 146: v_add_f32_e32 v6, -1.0, v11
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); v6 = U(r0); }
	// 147: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 148: v_mac_f32_e32 v5, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 149: v_add_f32_e32 v15, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v15 = U(r0); }
	// 150: v_mul_f32_sdwa v11, v38, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v14)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 151: v_mul_f32_sdwa v6, v36, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v36), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 152: v_mul_f32_sdwa v4, v52, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v52), F(v7)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 153: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 154: v_mul_f32_sdwa v7, v47, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v47), F(v15)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 155: v_add_f32_e32 v14, s2, v11
	if (ex) { float r0 = esc_fadd(F(s2), F(v11)); v14 = U(r0); }
	// 156: v_add_f32_e32 v6, s62, v6
	if (ex) { float r0 = esc_fadd(F(s62), F(v6)); v6 = U(r0); }
	// 157: v_add_f32_e32 v4, s66, v4
	if (ex) { float r0 = esc_fadd(F(s66), F(v4)); v4 = U(r0); }
	// 158: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 159: v_mul_f32_e32 v11, v12, v7
	if (ex) { float r0 = esc_fmul(F(v12), F(v7)); v11 = U(r0); }
	// 160: v_add_f32_sdwa v7, -1.0, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v14)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 161: v_add_f32_sdwa v6, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 162: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 163: v_sqrt_f32_e32 v52, v5
	if (ex) { v52 = U(sqrt(flush(F(v5)))); }
	// 164: v_mul_f32_e32 v7, v48, v7
	if (ex) { float r0 = esc_fmul(F(v48), F(v7)); v7 = U(r0); }
	// 165: v_mul_f32_e32 v5, v49, v6
	if (ex) { float r0 = esc_fmul(F(v49), F(v6)); v5 = U(r0); }
	// 166: v_mul_f32_e32 v38, v39, v4
	if (ex) { float r0 = esc_fmul(F(v39), F(v4)); v38 = U(r0); }
	m106 = ex && !(F(v5) <= F(s68)); // 167: v_cmp_nle_f32_sdwa vcc, v5, s68 src0_sel:DWORD src1_sel:DWORD
	// 168: v_cndmask_b32_e32 v4, 0, v5, vcc
	if (ex) { v4 = (m106 ? v5 : 0x00000000u); }
	m106 = ex && !(F(v35) <= F(s68)); // 169: v_cmp_nle_f32_sdwa vcc, v35, s68 src0_sel:DWORD src1_sel:DWORD
	// 170: v_cndmask_b32_e32 v14, 0, v35, vcc
	if (ex) { v14 = (m106 ? v35 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s68)); // 171: v_cmp_nle_f32_sdwa vcc, v38, s68 src0_sel:DWORD src1_sel:DWORD
	// 172: v_cndmask_b32_e32 v36, 0, v38, vcc
	if (ex) { v36 = (m106 ? v38 : 0x00000000u); }
	m106 = ex && !(F(v46) <= F(s68)); // 173: v_cmp_nle_f32_sdwa vcc, v46, s68 src0_sel:DWORD src1_sel:DWORD
	// 174: v_cndmask_b32_e32 v15, 0, v46, vcc
	if (ex) { v15 = (m106 ? v46 : 0x00000000u); }
	m106 = ex && !(F(v11) <= F(s68)); // 175: v_cmp_nle_f32_sdwa vcc, v11, s68 src0_sel:DWORD src1_sel:DWORD
	// 176: v_cndmask_b32_e32 v47, 0, v11, vcc
	if (ex) { v47 = (m106 ? v11 : 0x00000000u); }
	m106 = ex && !(F(s69) <= F(s68)); // 177: v_cmp_nle_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 178: v_cndmask_b32_sdwa v39, 0, s69, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v39 = (m106 ? s69 : 0x00000000u); }
	m106 = ex && !(F(v7) <= F(s68)); // 179: v_cmp_nle_f32_sdwa vcc, v7, s68 src0_sel:DWORD src1_sel:DWORD
	// 180: v_cndmask_b32_e32 v6, 0, v7, vcc
	if (ex) { v6 = (m106 ? v7 : 0x00000000u); }
	ex = ex && (F(s68) < F(v11)); // 181: v_cmpx_lt_f32_e32 s68, v11
	// 183: s_load_dwordx4 s[8:11], s[58:59], 0x60
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	// 184: s_load_dword vcc_lo, s[58:59], 0x7c
	s106 = ubo(21);
	// 187: image_sample v[11:13], v[20:21], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 188: v_mov_b32_e32 v37, vcc_lo
	if (ex) { v37 = s106; }
	// 189: v_mov_b32_e32 v42, s8
	if (ex) { v42 = s8; }
	// 190: v_mov_b32_e32 v41, s9
	if (ex) { v41 = s9; }
	// 191: v_mov_b32_e32 v40, s10
	if (ex) { v40 = s10; }
	// 193: v_mad_f32 v43, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 194: v_mad_f32 v44, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 195: v_mul_f32_e32 v11, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v11 = U(r0); }
	// 196: v_mac_f32_e32 v11, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 197: v_sub_f32_e32 v11, 1.0, v11
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v11)); v11 = U(r0); }
	// 198: v_max_f32_e32 v11, 0, v11
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v11))); }
	// 199: v_sqrt_f32_e32 v45, v11
	if (ex) { v45 = U(sqrt(flush(F(v11)))); }
	ex = m74; // 200: s_mov_b64 exec, s[74:75]
	// 201: v_sub_f32_e32 v12, v43, v50
	if (ex) { float r0 = esc_fsub(F(v43), F(v50)); v12 = U(r0); }
	// 202: v_sub_f32_e32 v44, v44, v51
	if (ex) { float r0 = esc_fsub(F(v44), F(v51)); v44 = U(r0); }
	// 203: v_sub_f32_e32 v45, v45, v52
	if (ex) { float r0 = esc_fsub(F(v45), F(v52)); v45 = U(r0); }
	// 205: v_sub_f32_e32 v11, v42, v17
	if (ex) { float r0 = esc_fsub(F(v42), F(v17)); v11 = U(r0); }
	// 206: v_sub_f32_e32 v43, v41, v18
	if (ex) { float r0 = esc_fsub(F(v41), F(v18)); v43 = U(r0); }
	// 207: v_mac_f32_e32 v50, v12, v47
	if (ex) { precise float r0 = F(v12) * F(v47); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 208: v_mac_f32_e32 v51, v44, v47
	if (ex) { precise float r0 = F(v44) * F(v47); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 209: v_mac_f32_e32 v52, v45, v47
	if (ex) { precise float r0 = F(v45) * F(v47); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 210: v_sub_f32_e32 v44, v40, v19
	if (ex) { float r0 = esc_fsub(F(v40), F(v19)); v44 = U(r0); }
	// 211: v_sub_f32_e32 v45, v13, v16
	if (ex) { float r0 = esc_fsub(F(v13), F(v16)); v45 = U(r0); }
	// 212: v_mul_f32_e32 v12, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v12 = U(r0); }
	// 213: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 214: v_mac_f32_e32 v17, v11, v47
	if (ex) { precise float r0 = F(v11) * F(v47); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 215: v_mad_f32 v11, -v10, v47, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v47); precise float r1 = r0 + F(v10); v11 = U(r1); }
	// 216: v_mad_f32 v49, v47, v45, v16
	if (ex) { precise float r0 = F(v47) * F(v45); precise float r1 = r0 + F(v16); v49 = U(r1); }
	// 217: v_mac_f32_e32 v12, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 218: v_mac_f32_e32 v18, v43, v47
	if (ex) { precise float r0 = F(v43) * F(v47); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 219: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 220: v_mac_f32_e32 v19, v44, v47
	if (ex) { precise float r0 = F(v44) * F(v47); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 221: v_sub_f32_e32 v44, v37, v8
	if (ex) { float r0 = esc_fsub(F(v37), F(v8)); v44 = U(r0); }
	// 222: v_mac_f32_e32 v12, v52, v52
	if (ex) { precise float r0 = F(v52) * F(v52); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 223: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 224: v_mac_f32_e32 v8, v44, v47
	if (ex) { precise float r0 = F(v44) * F(v47); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 225: v_rsq_f32_e32 v10, v12
	if (ex) { v10 = U(inversesqrt(flush(F(v12)))); }
	// 226: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 227: v_mul_f32_e32 v47, v10, v50
	if (ex) { float r0 = esc_fmul(F(v10), F(v50)); v47 = U(r0); }
	// 228: v_mul_f32_e32 v48, v10, v51
	if (ex) { float r0 = esc_fmul(F(v10), F(v51)); v48 = U(r0); }
	// 229: v_mul_f32_e32 v10, v10, v52
	if (ex) { float r0 = esc_fmul(F(v10), F(v52)); v10 = U(r0); }
	ex = ex && (F(s68) < F(v46)); // 230: v_cmpx_lt_f32_e32 s68, v46
	// 232: v_mac_f32_e64 v46, v46, -v11
	if (ex) { precise float r0 = F(v46) * (-F(v11)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 233: s_load_dwordx2 vcc, s[58:59], 0xa0
	s106 = ubo(22);
	s107 = ubo(23);
	// 235: v_mad_f32 v37, vcc_hi, v8, -v8
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + (-F(v8)); v37 = U(r1); }
	// 236: v_mad_f32 v40, vcc_lo, v17, -v17
	if (ex) { precise float r0 = F(s106) * F(v17); precise float r1 = r0 + (-F(v17)); v40 = U(r1); }
	// 237: v_mad_f32 v43, vcc_lo, v18, -v18
	if (ex) { precise float r0 = F(s106) * F(v18); precise float r1 = r0 + (-F(v18)); v43 = U(r1); }
	// 238: v_mad_f32 v42, vcc_lo, v19, -v19
	if (ex) { precise float r0 = F(s106) * F(v19); precise float r1 = r0 + (-F(v19)); v42 = U(r1); }
	// 239: v_mad_f32 v37, v46, v37, v8
	if (ex) { precise float r0 = F(v46) * F(v37); precise float r1 = r0 + F(v8); v37 = U(r1); }
	// 240: v_mad_f32 v40, v46, v40, v17
	if (ex) { precise float r0 = F(v46) * F(v40); precise float r1 = r0 + F(v17); v40 = U(r1); }
	// 241: v_mad_f32 v43, v46, v43, v18
	if (ex) { precise float r0 = F(v46) * F(v43); precise float r1 = r0 + F(v18); v43 = U(r1); }
	// 242: v_mad_f32 v44, v46, v42, v19
	if (ex) { precise float r0 = F(v46) * F(v42); precise float r1 = r0 + F(v19); v44 = U(r1); }
	ex = m74; // 243: s_mov_b64 exec, s[74:75]
	// 244: v_sub_f32_e32 v40, v40, v17
	if (ex) { float r0 = esc_fsub(F(v40), F(v17)); v40 = U(r0); }
	// 245: v_sub_f32_e32 v41, v43, v18
	if (ex) { float r0 = esc_fsub(F(v43), F(v18)); v41 = U(r0); }
	// 246: v_sub_f32_e32 v42, v44, v19
	if (ex) { float r0 = esc_fsub(F(v44), F(v19)); v42 = U(r0); }
	// 247: v_sub_f32_e32 v43, v37, v8
	if (ex) { float r0 = esc_fsub(F(v37), F(v8)); v43 = U(r0); }
	// 248: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 249: v_mad_f32 v13, v15, v40, v17
	if (ex) { precise float r0 = F(v15) * F(v40); precise float r1 = r0 + F(v17); v13 = U(r1); }
	// 250: v_mad_f32 v46, v15, v41, v18
	if (ex) { precise float r0 = F(v15) * F(v41); precise float r1 = r0 + F(v18); v46 = U(r1); }
	// 251: v_mad_f32 v12, v15, v42, v19
	if (ex) { precise float r0 = F(v15) * F(v42); precise float r1 = r0 + F(v19); v12 = U(r1); }
	// 252: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 253: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 254: v_mac_f32_e32 v8, v43, v15
	if (ex) { precise float r0 = F(v43) * F(v15); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 255: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	ex = ex && (F(s68) < F(v7)); // 256: v_cmpx_lt_f32_e32 s68, v7
	// 258: s_load_dword vcc_lo, s[58:59], 0xcc
	s106 = ubo(24);
	// 259: s_load_dwordx4 s[0:3], s[58:59], 0xb0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 261: v_mov_b32_e32 v37, vcc_lo
	if (ex) { v37 = s106; }
	// 262: v_mov_b32_e32 v15, s0
	if (ex) { v15 = s0; }
	// 263: v_mov_b32_e32 v40, s1
	if (ex) { v40 = s1; }
	// 264: v_mov_b32_e32 v41, s2
	if (ex) { v41 = s2; }
	ex = m74; // 265: s_mov_b64 exec, s[74:75]
	m106 = m74; // 266: s_mov_b64 vcc, s[74:75]
	// 267: v_sub_f32_e32 v15, v15, v13
	if (ex) { float r0 = esc_fsub(F(v15), F(v13)); v15 = U(r0); }
	// 268: v_sub_f32_e32 v40, v40, v46
	if (ex) { float r0 = esc_fsub(F(v40), F(v46)); v40 = U(r0); }
	// 269: v_sub_f32_e32 v41, v41, v12
	if (ex) { float r0 = esc_fsub(F(v41), F(v12)); v41 = U(r0); }
	// 270: v_sub_f32_e32 v37, v37, v8
	if (ex) { float r0 = esc_fsub(F(v37), F(v8)); v37 = U(r0); }
	// 271: v_mad_f32 v16, -v11, v6, v11
	if (ex) { precise float r0 = (-F(v11)) * F(v6); precise float r1 = r0 + F(v11); v16 = U(r1); }
	// 272: v_mad_f32 v42, v6, v15, v13
	if (ex) { precise float r0 = F(v6) * F(v15); precise float r1 = r0 + F(v13); v42 = U(r1); }
	// 273: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 274: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 275: v_mac_f32_e32 v46, v40, v6
	if (ex) { precise float r0 = F(v40) * F(v6); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 276: v_mad_f32 v40, v6, v37, v8
	if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 277: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 278: v_mac_f32_e32 v12, v41, v6
	if (ex) { precise float r0 = F(v41) * F(v6); precise float r1 = r0 + F(v12); v12 = U(r1); }
	ex = ex && (F(s68) < F(v5)); // 279: v_cmpx_lt_f32_e32 s68, v5
	// 281: s_load_dwordx4 s[0:3], s[58:59], 0xf0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 283: v_mov_b32_e32 v18, s0
	if (ex) { v18 = s0; }
	// 284: v_mov_b32_e32 v19, s1
	if (ex) { v19 = s1; }
	// 285: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m106; // 286: s_mov_b64 exec, vcc
	// 287: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(31);
	// 288: v_sub_f32_e32 v18, v18, v42
	if (ex) { float r0 = esc_fsub(F(v18), F(v42)); v18 = U(r0); }
	// 289: v_sub_f32_e32 v19, v19, v46
	if (ex) { float r0 = esc_fsub(F(v19), F(v46)); v19 = U(r0); }
	// 290: v_sub_f32_e32 v8, v8, v12
	if (ex) { float r0 = esc_fsub(F(v8), F(v12)); v8 = U(r0); }
	// 291: v_sub_f32_e32 v5, 0x3f4ccccd, v40
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v40)); v5 = U(r0); }
	m106 = ex && (F(s69) > F(s68)); // 292: v_cmp_gt_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 293: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 294: v_mac_f32_e32 v42, v18, v4
	if (ex) { precise float r0 = F(v18) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 295: v_mac_f32_e32 v46, v19, v4
	if (ex) { precise float r0 = F(v19) * F(v4); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 296: v_mac_f32_e32 v12, v8, v4
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 297: v_mac_f32_e32 v40, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 298: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 299: v_mac_f32_e64 v16, v4, -v16
	if (ex) { precise float r0 = F(v4) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 300: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 301: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(32);
	bool c301 = m106; // 302: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c301) {
		// 303: s_load_dwordx2 vcc, s[58:59], 0x138
		s106 = ubo(33);
		s107 = ubo(34);
		// 305: s_load_dword s18, s[58:59], 0x130
		s18 = ubo(35);
		// 307: v_mad_f32 v7, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v7 = U(r1); }
		// 308: v_mad_f32 v8, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v8 = U(r1); }
		// 309: image_sample v[4:6], v[20:21], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 310: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 311: image_sample v7, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 313: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 315: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 316: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 317: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 318: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 319: v_mul_f32_e32 v43, v7, v39
	if (ex) { float r0 = esc_fmul(F(v7), F(v39)); v43 = U(r0); }
	// 320: v_mul_f32_e32 v44, v5, v39
	if (ex) { float r0 = esc_fmul(F(v5), F(v39)); v44 = U(r0); }
	// 321: v_mul_f32_e32 v45, v4, v39
	if (ex) { float r0 = esc_fmul(F(v4), F(v39)); v45 = U(r0); }
	// 322: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 323: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 324: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 325: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 326: s_mov_b64 s[4:5], exec
	ex = ex && (F(s68) < F(v38)); // 327: v_cmpx_lt_f32_e32 s68, v38
	// 329: s_load_dword vcc_lo, s[58:59], 0x16c
	s106 = ubo(36);
	// 330: s_load_dwordx4 s[0:3], s[58:59], 0x150
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 332: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 333: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 334: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 335: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 336: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 337: s_mov_b32 s14, 1.0
	// 338: v_mac_f32_e64 v47, v36, -v47
	if (ex) { precise float r0 = F(v36) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 339: v_add_f32_e32 v11, v36, v10
	if (ex) { float r0 = esc_fadd(F(v36), F(v10)); v11 = U(r0); }
	// 340: v_mac_f32_e64 v48, v36, -v48
	if (ex) { precise float r0 = F(v36) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 341: v_sub_f32_e32 v6, v6, v42
	if (ex) { float r0 = esc_fsub(F(v6), F(v42)); v6 = U(r0); }
	// 342: v_sub_f32_e32 v7, v7, v46
	if (ex) { float r0 = esc_fsub(F(v7), F(v46)); v7 = U(r0); }
	// 343: v_mul_f32_e32 v13, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v13 = U(r0); }
	// 344: v_mac_f32_e64 v11, v36, -v10
	if (ex) { precise float r0 = F(v36) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 345: v_sub_f32_e32 v5, v5, v12
	if (ex) { float r0 = esc_fsub(F(v5), F(v12)); v5 = U(r0); }
	// 346: v_sub_f32_e32 v4, v4, v40
	if (ex) { float r0 = esc_fsub(F(v4), F(v40)); v4 = U(r0); }
	m106 = ex && (F(s68) < F(v35)); // 347: v_cmp_lt_f32_e32 vcc, s68, v35
	// 348: v_mac_f32_e32 v13, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 349: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 350: v_mac_f32_e32 v42, v6, v36
	if (ex) { precise float r0 = F(v6) * F(v36); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 351: v_mac_f32_e32 v46, v7, v36
	if (ex) { precise float r0 = F(v7) * F(v36); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 352: v_mac_f32_e32 v12, v5, v36
	if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 353: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 354: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 355: v_mac_f32_e32 v40, v4, v36
	if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 356: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 357: v_mac_f32_e64 v16, v36, -v16
	if (ex) { precise float r0 = F(v36) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 358: v_rsq_f32_e32 v17, v13
	if (ex) { v17 = U(inversesqrt(flush(F(v13)))); }
	// 359: v_mac_f32_e64 v49, v36, -v49
	if (ex) { precise float r0 = F(v36) * (-F(v49)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 360: v_mul_f32_e32 v19, v17, v47
	if (ex) { float r0 = esc_fmul(F(v17), F(v47)); v19 = U(r0); }
	// 361: v_mul_f32_e32 v18, v17, v48
	if (ex) { float r0 = esc_fmul(F(v17), F(v48)); v18 = U(r0); }
	// 362: v_mul_f32_e32 v17, v17, v11
	if (ex) { float r0 = esc_fmul(F(v17), F(v11)); v17 = U(r0); }
	bool c362 = subgroupAny(m106); // 363: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c362) {
		// 364: v_fma_mix_f32 v36, 1.0, v34, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v32))); v36 = U(r0); }
		// 365: s_load_dwordx2 vcc, s[58:59], 0x1e0
		s106 = ubo(40);
		s107 = ubo(41);
		if (ex) v35 = imov(1, 1, 2); // 367: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 369: v_mad_f32 v4, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v4 = U(r1); }
		// 370: v_mad_f32 v5, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v5 = U(r1); }
		if (ex) v20 = imov(1, 1, 1); // 371: v_interp_mov_f32_e32 v20, p20, attr1.y
		if (ex) v21 = imov(1, 1, 0); // 372: v_interp_mov_f32_e32 v21, p10, attr1.y
		// 373: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(42);
		// 374: s_load_dwordx2 s[10:11], s[58:59], 0x1c0
		s10 = ubo(43);
		s11 = ubo(44);
		// 375: image_sample v[4:5], v[4:5], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 376: v_fma_mix_f32 v34, 1.0, v20, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v35 >> 16u)))); v34 = U(r0); }
		// 377: v_fma_mix_f32 v38, 1.0, v21, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v35 >> 16u)))); v38 = U(r0); }
		// 378: v_fma_mix_f32 v37, 1.0, v21, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v35))); v37 = U(r0); }
		// 379: v_fma_mix_f32 v21, 1.0, v20, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v35))); v21 = U(r0); }
		// 380: v_fma_mix_f32 v20, v0, v36, v32 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v32)); v20 = U(r0); }
		// 381: v_fma_mix_f32 v32, 1.0, v33, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v32 = U(r0); }
		// 382: v_fma_mix_f32 v13, v0, v38, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v35 >> 16u))); v13 = U(r0); }
		// 383: v_fma_mix_f32 v11, v0, v37, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v35)); v11 = U(r0); }
		// 384: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(45);
		s9 = ubo(46);
		// 386: v_mul_f32_e32 v37, s10, v17
		if (ex) { float r0 = esc_fmul(F(s10), F(v17)); v37 = U(r0); }
		// 387: v_mac_f32_e32 v20, v32, v1
		if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
		// 388: v_mac_f32_e32 v13, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 389: v_mac_f32_e32 v11, v21, v1
		if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 390: s_load_dwordx2 s[12:13], s[58:59], 0x1b0
		s12 = ubo(47);
		s13 = ubo(48);
		// 391: s_load_dword vcc_lo, s[58:59], 0x1b8
		s106 = ubo(49);
		// 392: v_add_f32_e32 v33, vcc_hi, v20
		if (ex) { float r0 = esc_fadd(F(s107), F(v20)); v33 = U(r0); }
		// 393: v_add_f32_e32 v32, s9, v13
		if (ex) { float r0 = esc_fadd(F(s9), F(v13)); v32 = U(r0); }
		// 394: v_add_f32_e32 v21, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v21 = U(r0); }
		// 396: v_sub_f32_sdwa v20, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v20 = U(r0); }
		// 397: s_load_dwordx4 s[20:23], s[58:59], 0x1a0
		s20 = ubo(50);
		s21 = ubo(51);
		s22 = ubo(52);
		// 398: v_sub_f32_e32 v38, vcc_hi, v33
		if (ex) { float r0 = esc_fsub(F(s107), F(v33)); v38 = U(r0); }
		// 399: v_sub_f32_e32 v35, s9, v32
		if (ex) { float r0 = esc_fsub(F(s9), F(v32)); v35 = U(r0); }
		// 400: v_sub_f32_e32 v34, s8, v21
		if (ex) { float r0 = esc_fsub(F(s8), F(v21)); v34 = U(r0); }
		// 401: v_rcp_f32_e32 v33, v20
		if (ex) { v33 = U((1.0 / flush(F(v20)))); }
		// 403: v_mul_f32_sdwa v32, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v32 = U(r0); }
		// 404: v_mul_f32_sdwa v21, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v21 = U(r0); }
		// 405: v_mul_f32_sdwa v20, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v20 = U(r0); }
		// 406: v_mul_f32_e32 v36, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v36 = U(r0); }
		// 407: s_load_dword s14, s[58:59], 0x1d0
		s14 = ubo(53);
		// 408: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 409: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 410: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 411: v_mul_f32_e32 v36, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v36 = U(r0); }
		// 412: v_mul_f32_e32 v34, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v34 = U(r0); }
		// 413: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 415: v_mad_f32 v38, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 416: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 417: v_mul_f32_e32 v4, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v4 = U(r0); }
		// 418: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 419: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 420: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 421: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 422: v_mul_f32_e32 v11, v4, v19
		if (ex) { float r0 = esc_fmul(F(v4), F(v19)); v11 = U(r0); }
		// 423: v_mul_f32_e32 v13, v4, v18
		if (ex) { float r0 = esc_fmul(F(v4), F(v18)); v13 = U(r0); }
		// 424: v_madak_f32 v4, v4, v17, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 425: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 426: v_mac_f32_e32 v13, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 427: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 428: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 429: v_mac_f32_e32 v37, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 430: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 431: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 432: v_mad_f32 v4, v4, v37, -1.0
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 433: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 434: v_mul_f32_e32 v5, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v5 = U(r0); }
		// 435: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 436: v_mul_f32_e32 v39, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v39 = U(r0); }
		// 437: v_mul_f32_e32 v38, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v38 = U(r0); }
		// 438: v_mul_f32_e32 v11, v23, v37
		if (ex) { float r0 = esc_fmul(F(v23), F(v37)); v11 = U(r0); }
		// 439: v_mad_f32 v13, v30, v5, v39
		if (ex) { precise float r0 = F(v30) * F(v5); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 440: v_mad_f32 v15, v29, v5, v38
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v38); v15 = U(r1); }
		// 441: v_mac_f32_e32 v11, v5, v31
		if (ex) { precise float r0 = F(v5) * F(v31); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 442: v_mac_f32_e32 v13, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 443: v_mac_f32_e32 v15, v4, v53
		if (ex) { precise float r0 = F(v4) * F(v53); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 444: v_mac_f32_e32 v11, v4, v54
		if (ex) { precise float r0 = F(v4) * F(v54); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 445: v_mul_f32_e32 v4, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v4 = U(r0); }
		// 446: v_mul_f32_e32 v5, v13, v36
		if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v5 = U(r0); }
		// 447: v_mac_f32_e32 v4, v15, v15
		if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 448: v_mac_f32_e32 v5, v34, v15
		if (ex) { precise float r0 = F(v34) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 449: v_mad_f32 v34, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v34 = U(r1); }
		// 450: v_mad_f32 v4, v11, v35, v5
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 451: v_rsq_f32_e32 v5, v34
		if (ex) { v5 = U(inversesqrt(flush(F(v34)))); }
		// 452: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 453: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 454: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 455: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 456: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 457: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 458: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 459: v_mul_f32_sdwa v5, v33, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 460: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 461: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 462: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 463: v_mul_f32_e32 v4, v32, v5
		if (ex) { float r0 = esc_fmul(F(v32), F(v5)); v4 = U(r0); }
		// 464: v_mul_f32_e32 v35, v21, v5
		if (ex) { float r0 = esc_fmul(F(v21), F(v5)); v35 = U(r0); }
		// 465: v_mul_f32_e32 v5, v20, v5
		if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v5 = U(r0); }
	}
	// 466: v_mul_f32_e32 v27, v27, v19
	if (ex) { float r0 = esc_fmul(F(v27), F(v19)); v27 = U(r0); }
	// 467: v_mul_f32_e32 v26, v26, v19
	if (ex) { float r0 = esc_fmul(F(v26), F(v19)); v26 = U(r0); }
	// 468: v_mul_f32_e32 v28, v23, v19
	if (ex) { float r0 = esc_fmul(F(v23), F(v19)); v28 = U(r0); }
	// 469: v_interp_p1_f32_e32 v21, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 470: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 471: v_mad_f32 v19, v30, v18, v27
	if (ex) { precise float r0 = F(v30) * F(v18); precise float r1 = r0 + F(v27); v19 = U(r1); }
	// 472: v_mad_f32 v27, v29, v18, v26
	if (ex) { precise float r0 = F(v29) * F(v18); precise float r1 = r0 + F(v26); v27 = U(r1); }
	// 473: v_mac_f32_e32 v28, v18, v31
	if (ex) { precise float r0 = F(v18) * F(v31); precise float r1 = r0 + F(v28); v28 = U(r1); }
	if (ex) v21 = iattr(0, 2); // 474: v_interp_p2_f32_e32 v21, v1, attr0.z
	// 475: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 476: v_mac_f32_e32 v19, v17, v22
	if (ex) { precise float r0 = F(v17) * F(v22); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 477: v_mac_f32_e32 v27, v17, v53
	if (ex) { precise float r0 = F(v17) * F(v53); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 478: v_mac_f32_e32 v28, v17, v54
	if (ex) { precise float r0 = F(v17) * F(v54); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 479: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	if (ex) v20 = iattr(0, 1); // 480: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 481: v_mul_f32_e32 v26, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v26 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 482: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 484: v_mad_f32 v1, v9, s14, -v9
	if (ex) { precise float r0 = F(v9) * F(s14); precise float r1 = r0 + (-F(v9)); v1 = U(r1); }
	// 485: s_load_dword vcc_lo, s[58:59], 0x20
	s106 = ubo(54);
	// 486: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	// 487: v_mad_f32 v17, v27, v27, v26
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v26); v17 = U(r1); }
	// 488: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 489: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(55);
	s1 = ubo(56);
	// 490: v_mac_f32_e32 v9, v1, v14
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 491: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 492: v_mac_f32_e32 v17, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 493: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 494: v_mac_f32_e32 v43, v14, v4
	if (ex) { precise float r0 = F(v14) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 495: v_mac_f32_e32 v44, v14, v35
	if (ex) { precise float r0 = F(v14) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 497: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 498: v_rsq_f32_e32 v13, v17
	if (ex) { v13 = U(inversesqrt(flush(F(v17)))); }
	// 499: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 500: v_mac_f32_e32 v45, v14, v5
	if (ex) { precise float r0 = F(v14) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 501: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 502: s_mov_b64 s[2:3], exec
	// 503: v_mul_f32_e32 v14, v13, v19
	if (ex) { float r0 = esc_fmul(F(v13), F(v19)); v14 = U(r0); }
	// 504: v_mul_f32_e32 v15, v13, v28
	if (ex) { float r0 = esc_fmul(F(v13), F(v28)); v15 = U(r0); }
	// 505: v_mul_f32_e32 v11, v13, v27
	if (ex) { float r0 = esc_fmul(F(v13), F(v27)); v11 = U(r0); }
	// 506: v_mad_f32 v2, |v13|, |v27|, |v14|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v27)); precise float r1 = r0 + abs(F(v14)); v2 = U(r1); }
	// 507: v_mac_f32_e64 v2, |v28|, |v13|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 508: v_rcp_f32_e32 v13, v2
	if (ex) { v13 = U((1.0 / flush(F(v2)))); }
	// 509: v_mul_f32_e32 v15, v13, v15
	if (ex) { float r0 = esc_fmul(F(v13), F(v15)); v15 = U(r0); }
	// 510: v_mul_f32_e32 v14, v13, v14
	if (ex) { float r0 = esc_fmul(F(v13), F(v14)); v14 = U(r0); }
	// 511: v_mul_f32_e32 v13, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v13 = U(r0); }
	// 512: v_mov_b32_e32 v11, v14
	if (ex) { v11 = v14; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 513: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 515: v_cmp_le_f32_e32 vcc, 0, v14
	// 516: v_add_f32_sdwa v11, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v11 = U(r0); }
	// 517: v_add_f32_sdwa v14, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v14 = U(r0); }
	// 518: v_cndmask_b32_sdwa v11, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 519: v_cmp_le_f32_e32 vcc, 0, v13
	// 520: v_cndmask_b32_sdwa v13, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v14))) : v14); }
	ex = m2; // 521: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 522: s_bfm_b32 vcc_lo, 4, 20
	// 523: v_max_f32_sdwa v14, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v14 = U(cl); }
	// 524: v_max_f32_sdwa v15, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v15 = U(cl); }
	// 525: v_fma_f32 v13, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 526: v_log_f32_sdwa v16, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v12))))); }
	// 527: v_log_f32_sdwa v12, |v46| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v46))))); }
	// 528: v_mad_f32 v10, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 529: v_mad_f32 v14, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 530: v_mad_f32 v15, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 531: v_mul_f32_e32 v16, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v16 = U(r0); }
	// 532: v_add_f32_sdwa v13, |v22|, |v53| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v53))); v13 = U(r0); }
	// 533: v_cvt_u32_f32_e32 v17, v10
	if (ex) { v17 = cvt_u32(F(v10)); }
	// 534: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 535: v_cvt_u32_f32_e32 v14, v15
	if (ex) { v14 = cvt_u32(F(v15)); }
	// 536: v_fma_f32 v15, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 537: v_exp_f32_e32 v16, v16
	if (ex) { v16 = U(exp2(flush(F(v16)))); }
	// 538: v_lshl_or_b32 v11, v17, 4, 1
	if (ex) { v11 = ((v17 << (0x00000004u & 31u)) | 0x00000001u); }
	// 539: v_mul_f32_e32 v19, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v19 = U(r0); }
	// 540: v_mul_f32_e32 v17, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v17 = U(r0); }
	// 541: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 542: v_add_f32_sdwa v18, v13, |v54| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v54))); v18 = U(r0); }
	// 543: v_and_b32_e32 v20, 0xfffff0ff, v11
	if (ex) { v20 = (0xfffff0ffu & v11); }
	// 544: v_and_b32_e32 v11, 0xfff, v14
	if (ex) { v11 = (0x00000fffu & v14); }
	// 545: v_mad_f32 v12, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 546: v_mul_f32_e32 v9, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v9 = U(r0); }
	// 547: v_cvt_pk_u8_f32 v13, v19, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v19), 0x00000003u, 0x00000000u); }
	// 548: v_lshl_or_b32 v15, v10, 8, v20
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v20); }
	// 549: v_exp_f32_e32 v10, v17
	if (ex) { v10 = U(exp2(flush(F(v17)))); }
	// 550: v_mul_f32_e32 v14, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v14 = U(r0); }
	// 551: v_rcp_f32_e32 v8, v18
	if (ex) { v8 = U((1.0 / flush(F(v18)))); }
	// 552: v_max_f32_sdwa v7, 0, v49 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v49)), 0.0, 1.0); v7 = U(cl); }
	// 553: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 554: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 555: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 556: v_max_f32_sdwa v6, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v6 = U(cl); }
	// 557: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 558: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 559: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 560: v_mul_f32_e32 v9, v8, v54
	if (ex) { float r0 = esc_fmul(F(v8), F(v54)); v9 = U(r0); }
	// 561: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 562: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 563: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 564: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 565: v_cvt_pk_u8_f32 v13, v10, 1, v13
	if (ex) { v13 = cvt_pk_u8(F(v10), 0x00000001u, v13); }
	// 566: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 567: v_mul_f32_e32 v10, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v10 = U(r0); }
	// 568: v_cvt_pk_u8_f32 v6, v7, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v15); }
	// 569: v_cvt_pk_u8_f32 v7, v12, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000003u, v11); }
	// 570: v_mul_f32_e32 v11, v8, v53
	if (ex) { float r0 = esc_fmul(F(v8), F(v53)); v11 = U(r0); }
	// 571: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 572: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 573: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 575: v_cmp_le_f32_e32 vcc, 0, v10
	// 576: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 577: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 578: v_cmp_le_f32_e32 vcc, 0, v11
	// 579: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 580: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 581: s_mov_b64 exec, s[2:3]
	// 582: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 583: v_mul_f32_e32 v4, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v4 = U(r0); }
	// 584: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 585: v_mul_f32_e32 v3, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v3 = U(r0); }
	// 586: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 587: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 588: v_mul_f32_e32 v5, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v5 = U(r0); }
	// 589: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 590: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 591: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 592: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 593: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 594: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 595: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 596: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 597: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 598: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 599: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 600: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m56; // 601: s_mov_b64 exec, s[56:57]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 602: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 603: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 604: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 605: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 606: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 607: exp mrt5 v1, v1, v2, v2 done compr
}
