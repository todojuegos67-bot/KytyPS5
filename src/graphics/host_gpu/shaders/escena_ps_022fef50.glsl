// GENERADO por tools/rn/escena/gen.py desde 022fef50e55ad48b (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s59 = 0x3d4ccccdu; // 5: s_mov_b32 s59, 0x3d4ccccd
	// 11: s_load_dwordx2 s[2:3], s[44:45], 0xd8
	s2 = ubo(0);
	s3 = ubo(1);
	// 12: s_load_dwordx2 s[50:51], s[44:45], 0x114
	s50 = ubo(2);
	s51 = ubo(3);
	// 13: s_load_dwordx2 s[52:53], s[44:45], 0x178
	s52 = ubo(4);
	s53 = ubo(5);
	// 14: s_load_dword s60, s[44:45], 0xc8
	s60 = ubo(6);
	// 15: s_load_dword s61, s[44:45], 0x108
	s61 = ubo(7);
	// 16: s_load_dword s62, s[44:45], 0x168
	s62 = ubo(8);
	// 17: s_load_dword s58, s[44:45], 0x90
	s58 = ubo(9);
	// 19: s_load_dword s64, s[44:45], 0x78
	s64 = ubo(10);
	// 20: s_load_dword s63, s[44:45], 0x1dc
	s63 = ubo(11);
	// 21: s_load_dwordx2 s[54:55], s[44:45], 0x1f0
	s54 = ubo(12);
	s55 = ubo(13);
	// 22: s_load_dword s56, s[44:45], 0x40
	s56 = ubo(14);
	// 23: s_load_dword s57, s[44:45], 0x140
	s57 = ubo(15);
	m46 = ex; // 24: s_mov_b64 s[46:47], exec
	ex = esc_exec_vivo(); // 25: s_wqm_b64 exec, exec
	// 27: s_load_dwordx2 s[0:1], s[48:49], 0x6b4
	s0 = ubo(16);
	s1 = ubo(17);
	if (ex) v22 = imov(1, 2, 2); // 28: v_interp_mov_f32_e32 v22, p0, attr1.z
	if (ex) v25 = imov(1, 2, 0); // 29: v_interp_mov_f32_e32 v25, p10, attr1.z
	if (ex) v18 = imov(1, 3, 2); // 30: v_interp_mov_f32_e32 v18, p0, attr1.w
	if (ex) v8 = imov(1, 3, 0); // 31: v_interp_mov_f32_e32 v8, p10, attr1.w
	if (ex) v23 = imov(1, 2, 1); // 32: v_interp_mov_f32_e32 v23, p20, attr1.z
	if (ex) v19 = imov(1, 3, 1); // 33: v_interp_mov_f32_e32 v19, p20, attr1.w
	// 34: v_fma_mix_f32 v7, 1.0, v25, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v22 >> 16u)))); v7 = U(r0); }
	if (ex) v4 = imov(3, 2, 2); // 35: v_interp_mov_f32_e32 v4, p0, attr3.z
	// 36: v_fma_mix_f32 v9, 1.0, v8, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v18))); v9 = U(r0); }
	// 37: v_fma_mix_f32 v6, 1.0, v23, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v22 >> 16u)))); v6 = U(r0); }
	// 38: v_fma_mix_f32 v5, 1.0, v19, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v18))); v5 = U(r0); }
	// 39: v_fma_mix_f32 v16, v0, v7, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v22 >> 16u))); v16 = U(r0); }
	if (ex) v7 = imov(3, 2, 0); // 40: v_interp_mov_f32_e32 v7, p10, attr3.z
	// 41: v_fma_mix_f32 v17, v0, v9, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v18)); v17 = U(r0); }
	if (ex) v26 = imov(3, 3, 2); // 42: v_interp_mov_f32_e32 v26, p0, attr3.w
	if (ex) v9 = imov(3, 3, 0); // 43: v_interp_mov_f32_e32 v9, p10, attr3.w
	// 44: v_mac_f32_e32 v16, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 45: v_fma_mix_f32 v10, 1.0, v7, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v4 >> 16u)))); v10 = U(r0); }
	// 46: v_mac_f32_e32 v17, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v6 = imov(3, 2, 1); // 47: v_interp_mov_f32_e32 v6, p20, attr3.z
	// 48: v_fma_mix_f32 v21, 1.0, v9, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v26))); v21 = U(r0); }
	// 49: v_fma_mix_f32 v7, 1.0, v7, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v4))); v7 = U(r0); }
	// 50: v_cvt_f32_ubyte3_e32 v5, v26
	if (ex) { v5 = U(float((v26 >> 24u) & 0xffu)); }
	// 51: image_sample v[12:15], v[16:17], s[20:27], s[36:39] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v17))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); v15 = U(r[3]); } }
	// 52: v_fma_mix_f32 v41, v0, v10, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v4 >> 16u))); v41 = U(r0); }
	// 53: v_fma_mix_f32 v20, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v20 = U(r0); }
	// 54: v_fma_mix_f32 v45, v0, v21, v26 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v26)); v45 = U(r0); }
	if (ex) v37 = imov(3, 1, 2); // 55: v_interp_mov_f32_e32 v37, p0, attr3.y
	if (ex) v10 = imov(3, 1, 0); // 56: v_interp_mov_f32_e32 v10, p10, attr3.y
	// 57: v_cvt_f32_ubyte2_e32 v11, v26
	if (ex) { v11 = U(float((v26 >> 16u) & 0xffu)); }
	// 58: v_mac_f32_e32 v41, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v41); v41 = U(r1); }
	if (ex) v29 = imov(3, 0, 2); // 59: v_interp_mov_f32_e32 v29, p0, attr3.x
	if (ex) v30 = imov(3, 0, 0); // 60: v_interp_mov_f32_e32 v30, p10, attr3.x
	if (ex) v33 = imov(3, 0, 1); // 61: v_interp_mov_f32_e32 v33, p20, attr3.x
	// 62: v_mul_f32_e32 v43, 0x3b808081, v5
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v5)); v43 = U(r0); }
	// 63: v_cvt_f32_ubyte3_e32 v34, v9
	if (ex) { v34 = U(float((v9 >> 24u) & 0xffu)); }
	// 64: v_rcp_f32_e32 v21, s60
	if (ex) { v21 = U((1.0 / flush(F(s60)))); }
	// 65: v_fma_mix_f32 v35, 1.0, v30, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v29 >> 16u)))); v35 = U(r0); }
	// 66: v_fma_mix_f32 v48, 1.0, v33, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v29 >> 16u)))); v48 = U(r0); }
	// 67: v_rcp_f32_e32 v28, s61
	if (ex) { v28 = U((1.0 / flush(F(s61)))); }
	// 68: v_max_f32_sdwa v39, s59, s50 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v39 = U(fmax_e(F(s59), F(s50))); }
	// 69: v_rcp_f32_e32 v24, s62
	if (ex) { v24 = U((1.0 / flush(F(s62)))); }
	// 70: v_fma_mix_f32 v46, v0, v35, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32((v29 >> 16u))); v46 = U(r0); }
	// 71: v_fma_mix_f32 v30, 1.0, v30, -v29 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v29))); v30 = U(r0); }
	if (ex) v38 = imov(3, 1, 1); // 72: v_interp_mov_f32_e32 v38, p20, attr3.y
	// 73: v_fma_mix_f32 v40, 1.0, v8, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v18 >> 16u)))); v40 = U(r0); }
	// 74: v_mad_f32 v47, 0x3b808081, v34, -v43
	if (ex) { precise float r0 = F(0x3b808081u) * F(v34); precise float r1 = r0 + (-F(v43)); v47 = U(r1); }
	// 75: v_mul_f32_e32 v20, 0x3b808081, v11
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v11)); v20 = U(r0); }
	// 76: v_fma_mix_f32 v11, 1.0, v10, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v37 >> 16u)))); v11 = U(r0); }
	// 77: v_cvt_f32_ubyte2_e32 v31, v9
	if (ex) { v31 = U(float((v9 >> 16u) & 0xffu)); }
	if (ex) v9 = imov(3, 3, 1); // 78: v_interp_mov_f32_e32 v9, p20, attr3.w
	// 79: v_fma_mix_f32 v36, 1.0, v38, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v37 >> 16u)))); v36 = U(r0); }
	// 80: v_fma_mix_f32 v51, 1.0, v10, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v37))); v51 = U(r0); }
	// 81: v_max_f32_sdwa v42, s59, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v42 = U(fmax_e(F(s59), F(s2))); }
	// 82: v_mad_f32 v31, 0x3b808081, v31, -v20
	if (ex) { precise float r0 = F(0x3b808081u) * F(v31); precise float r1 = r0 + (-F(v20)); v31 = U(r1); }
	// 83: v_fma_mix_f32 v32, 1.0, v9, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v26))); v32 = U(r0); }
	// 84: v_cvt_f32_ubyte2_e32 v50, v9
	if (ex) { v50 = U(float((v9 >> 16u) & 0xffu)); }
	// 85: v_cvt_f32_ubyte3_e32 v49, v9
	if (ex) { v49 = U(float((v9 >> 24u) & 0xffu)); }
	// 86: v_max_f32_sdwa v26, s59, s52 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v26 = U(fmax_e(F(s59), F(s52))); }
	// 87: v_fma_mix_f32 v44, 1.0, v33, -v29 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v29))); v44 = U(r0); }
	// 88: v_mac_f32_e32 v45, v32, v1
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 89: v_fma_mix_f32 v32, v0, v30, v29 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v29)); v32 = U(r0); }
	// 90: v_rcp_f32_e32 v29, s64
	if (ex) { v29 = U((1.0 / flush(F(s64)))); }
	// 91: v_fma_mix_f32 v27, v0, v7, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v4)); v27 = U(r0); }
	// 92: v_fma_mix_f32 v30, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v30 = U(r0); }
	// 93: image_sample v[4:7], v[16:17], s[12:19], s[36:39] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 94: v_fma_mix_f32 v35, v0, v11, v37 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v37 >> 16u))); v35 = U(r0); }
	// 95: image_sample v[8:11], v[16:17], s[4:11], s[36:39] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v16), F(v17))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); v11 = U(r[3]); } }
	m4 = ex && (F(s0) >= F(0x00000000u)); // 97: v_cmp_ge_f32_sdwa s[4:5], s0, 0 src0_sel:DWORD src1_sel:DWORD
	m6 = ex && (F(s1) >= F(0x00000000u)); // 98: v_cmp_ge_f32_sdwa s[6:7], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 99: v_fma_mix_f32 v34, v0, v51, v37 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v51), f16tof32(v37)); v34 = U(r0); }
	// 100: v_fma_mix_f32 v38, 1.0, v38, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v37))); v38 = U(r0); }
	// 101: v_fma_mix_f32 v37, v0, v40, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v18 >> 16u))); v37 = U(r0); }
	// 102: v_fma_mix_f32 v40, 1.0, v19, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v18 >> 16u)))); v40 = U(r0); }
	// 103: image_sample v[18:19], [v41, v45], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v41), F(v45))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); } }
	// 104: v_rcp_f32_e32 v33, s63
	if (ex) { v33 = U((1.0 / flush(F(s63)))); }
	// 105: v_mad_f32 v31, v0, v31, v20
	if (ex) { precise float r0 = F(v0) * F(v31); precise float r1 = r0 + F(v20); v31 = U(r1); }
	// 106: v_mad_f32 v45, 0x3b808081, v50, -v20
	if (ex) { precise float r0 = F(0x3b808081u) * F(v50); precise float r1 = r0 + (-F(v20)); v45 = U(r1); }
	// 108: v_mad_f32 v14, 2.0, s3, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 109: v_mad_f32 v13, 2.0, s51, v13
	if (ex) { precise float r0 = F(0x40000000u) * F(s51); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 110: v_mad_f32 v15, 2.0, s53, v15
	if (ex) { precise float r0 = F(0x40000000u) * F(s53); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 111: v_mad_f32 v12, 2.0, s58, v12
	if (ex) { precise float r0 = F(0x40000000u) * F(s58); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 112: v_mad_f32 v41, 0x3b808081, v49, -v43
	if (ex) { precise float r0 = F(0x3b808081u) * F(v49); precise float r1 = r0 + (-F(v43)); v41 = U(r1); }
	// 113: v_mac_f32_e32 v43, v47, v0
	if (ex) { precise float r0 = F(v47) * F(v0); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 114: v_rcp_f32_e32 v42, v42
	if (ex) { v42 = U((1.0 / flush(F(v42)))); }
	// 115: v_add_f32_e32 v15, -1.0, v15
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); v15 = U(r0); }
	// 116: v_rcp_f32_e32 v47, v39
	if (ex) { v47 = U((1.0 / flush(F(v39)))); }
	// 117: v_rcp_f32_e32 v49, v26
	if (ex) { v49 = U((1.0 / flush(F(v26)))); }
	// 118: v_mad_f32 v20, v1, v48, v46
	if (ex) { precise float r0 = F(v1) * F(v48); precise float r1 = r0 + F(v46); v20 = U(r1); }
	// 119: v_add_f32_e32 v46, -1.0, v14
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v14)); v46 = U(r0); }
	// 120: v_add_f32_e32 v48, -1.0, v13
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v13)); v48 = U(r0); }
	// 121: v_mul_f32_sdwa v15, v24, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v24), F(v15)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 122: v_add_f32_e32 v13, -1.0, v12
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v12)); v13 = U(r0); }
	// 123: v_mad_f32 v24, v1, v36, v35
	if (ex) { precise float r0 = F(v1) * F(v36); precise float r1 = r0 + F(v35); v24 = U(r1); }
	// 124: v_mul_f32_sdwa v12, v21, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v21), F(v46)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 125: v_mul_f32_sdwa v28, v28, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v28), F(v48)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 126: v_add_f32_e32 v36, s52, v15
	if (ex) { float r0 = esc_fadd(F(s52), F(v15)); v36 = U(r0); }
	// 127: v_mad_f32 v21, v1, v44, v32
	if (ex) { precise float r0 = F(v1) * F(v44); precise float r1 = r0 + F(v32); v21 = U(r1); }
	// 128: v_mad_f32 v26, v1, v40, v37
	if (ex) { precise float r0 = F(v1) * F(v40); precise float r1 = r0 + F(v37); v26 = U(r1); }
	// 129: v_add_f32_e32 v32, s2, v12
	if (ex) { float r0 = esc_fadd(F(s2), F(v12)); v32 = U(r0); }
	// 130: v_add_f32_e32 v28, s50, v28
	if (ex) { float r0 = esc_fadd(F(s50), F(v28)); v28 = U(r0); }
	if (ex) v40 = imov(2, 0, 2); // 131: v_interp_mov_f32_e32 v40, p0, attr2.x
	// 132: v_mul_f32_sdwa v33, s54, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s54), F(v33)); float cl = clamp(r0, 0.0, 1.0); v33 = U(cl); }
	// 133: v_mac_f32_e32 v27, v30, v1
	if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 134: v_add_f32_sdwa v14, -1.0, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v32)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 135: v_add_f32_sdwa v30, -1.0, v28 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v28)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 136: v_add_f32_sdwa v32, -1.0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v36)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 137: v_mad_f32 v28, v1, v38, v34
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v34); v28 = U(r1); }
	// 138: v_mad_f32 v45, v1, v45, v31
	if (ex) { precise float r0 = F(v1) * F(v45); precise float r1 = r0 + F(v31); v45 = U(r1); }
	// 139: v_mad_f32 v50, v1, v41, v43
	if (ex) { precise float r0 = F(v1) * F(v41); precise float r1 = r0 + F(v43); v50 = U(r1); }
	// 140: v_mul_f32_e32 v38, v42, v14
	if (ex) { float r0 = esc_fmul(F(v42), F(v14)); v38 = U(r0); }
	// 141: v_mul_f32_e32 v35, v47, v30
	if (ex) { float r0 = esc_fmul(F(v47), F(v30)); v35 = U(r0); }
	// 142: v_mul_f32_e32 v37, v21, v27
	if (ex) { float r0 = esc_fmul(F(v21), F(v27)); v37 = U(r0); }
	// 143: v_mul_f32_e32 v30, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v30 = U(r0); }
	// 144: v_mul_f32_e32 v36, v26, v24
	if (ex) { float r0 = esc_fmul(F(v26), F(v24)); v36 = U(r0); }
	// 145: v_mul_f32_e32 v31, s55, v33
	if (ex) { float r0 = esc_fmul(F(s55), F(v33)); v31 = U(r0); }
	// 146: v_mul_f32_e32 v33, v49, v32
	if (ex) { float r0 = esc_fmul(F(v49), F(v32)); v33 = U(r0); }
	// 147: v_max_f32_e32 v51, v45, v50
	if (ex) { v51 = U(fmax_e(F(v45), F(v50))); }
	m2 = ex && !(F(v35) <= F(s56)); // 148: v_cmp_nle_f32_sdwa s[2:3], v35, s56 src0_sel:DWORD src1_sel:DWORD
	// 149: v_cvt_f32_i32_e32 v41, v40
	if (ex) { v41 = U(float(int(v40))); }
	// 151: v_mad_f32 v39, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 152: v_mad_f32 v43, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 153: v_mul_f32_sdwa v4, v29, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v29), F(v13)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	m10 = ex && !(F(v33) <= F(s56)); // 154: v_cmp_nle_f32_sdwa s[10:11], v33, s56 src0_sel:DWORD src1_sel:DWORD
	m8 = ex && !(F(v31) <= F(s56)); // 155: v_cmp_nle_f32_sdwa s[8:9], v31, s56 src0_sel:DWORD src1_sel:DWORD
	// 156: v_mul_f32_e32 v13, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v13 = U(r0); }
	m12 = ex && !(F(s57) <= F(s56)); // 157: v_cmp_nle_f32_sdwa s[12:13], s57, s56 src0_sel:DWORD src1_sel:DWORD
	// 158: v_mac_f32_e64 v37, -v20, v24
	if (ex) { precise float r0 = (-F(v20)) * F(v24); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 159: v_mac_f32_e64 v30, -v26, v27
	if (ex) { precise float r0 = (-F(v26)) * F(v27); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 161: v_cndmask_b32_e64 v12, v19, s0, s[4:5]
	if (ex) { v12 = (m4 ? s0 : v19); }
	// 162: v_cndmask_b32_e64 v40, v18, s1, s[6:7]
	if (ex) { v40 = (m6 ? s1 : v18); }
	// 163: v_mac_f32_e32 v13, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 164: v_mac_f32_e64 v36, -v21, v28
	if (ex) { precise float r0 = (-F(v21)) * F(v28); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 165: v_cndmask_b32_e64 v32, 0, v33, s[10:11]
	if (ex) { v32 = (m10 ? v33 : 0x00000000u); }
	// 166: v_mul_f32_e32 v4, v12, v4
	if (ex) { float r0 = esc_fmul(F(v12), F(v4)); v4 = U(r0); }
	m0 = ex && !(F(v40) <= F(s56)); // 167: v_cmp_nle_f32_sdwa s[0:1], v40, s56 src0_sel:DWORD src1_sel:DWORD
	// 168: v_sub_f32_e32 v34, 1.0, v13
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v13)); v34 = U(r0); }
	// 169: v_mul_f32_e32 v29, v41, v37
	if (ex) { float r0 = esc_fmul(F(v41), F(v37)); v29 = U(r0); }
	// 170: v_mul_f32_e32 v19, v41, v30
	if (ex) { float r0 = esc_fmul(F(v41), F(v30)); v19 = U(r0); }
	m4 = ex && !(F(v4) <= F(s56)); // 171: v_cmp_nle_f32_sdwa s[4:5], v4, s56 src0_sel:DWORD src1_sel:DWORD
	// 172: v_mul_f32_e32 v30, v41, v36
	if (ex) { float r0 = esc_fmul(F(v41), F(v36)); v30 = U(r0); }
	// 173: v_max_f32_e32 v5, 0, v34
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v34))); }
	// 174: v_cndmask_b32_e64 v36, 0, v35, s[2:3]
	if (ex) { v36 = (m2 ? v35 : 0x00000000u); }
	// 175: v_cndmask_b32_e64 v41, 0, v40, s[0:1]
	if (ex) { v41 = (m0 ? v40 : 0x00000000u); }
	m0 = ex && !(F(v38) <= F(s56)); // 176: v_cmp_nle_f32_sdwa s[0:1], v38, s56 src0_sel:DWORD src1_sel:DWORD
	// 177: v_cndmask_b32_e64 v42, 0, v4, s[4:5]
	if (ex) { v42 = (m4 ? v4 : 0x00000000u); }
	// 178: v_sqrt_f32_e32 v44, v5
	if (ex) { v44 = U(sqrt(flush(F(v5)))); }
	// 179: v_cndmask_b32_e64 v18, 0, v31, s[8:9]
	if (ex) { v18 = (m8 ? v31 : 0x00000000u); }
	// 180: v_cndmask_b32_e64 v34, 0, s57, s[12:13]
	if (ex) { v34 = (m12 ? s57 : 0x00000000u); }
	// 181: v_cndmask_b32_e64 v37, 0, v38, s[0:1]
	if (ex) { v37 = (m0 ? v38 : 0x00000000u); }
	m66 = ex; // 182: s_mov_b64 s[66:67], exec
	ex = ex && (F(0x3c23d70au) < F(v51)); // 183: v_cmpx_lt_f32_e32 0x3c23d70a, v51
	// 187: image_sample v[12:15], v[16:17], s[0:7], s[36:39] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); v15 = U(r[3]); } }
	// 188: v_max_f32_sdwa v47, 0, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v45)), 0.0, 1.0); v47 = U(cl); }
	// 189: v_max_f32_sdwa v45, 0, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v50)), 0.0, 1.0); v45 = U(cl); }
	// 190: v_sub_f32_e32 v39, v39, v47
	if (ex) { float r0 = esc_fsub(F(v39), F(v47)); v39 = U(r0); }
	// 191: v_sub_f32_e32 v43, v43, v47
	if (ex) { float r0 = esc_fsub(F(v43), F(v47)); v43 = U(r0); }
	// 192: v_sub_f32_e32 v39, v39, v45
	if (ex) { float r0 = esc_fsub(F(v39), F(v45)); v39 = U(r0); }
	// 193: v_sub_f32_e32 v43, v43, v45
	if (ex) { float r0 = esc_fsub(F(v43), F(v45)); v43 = U(r0); }
	// 195: v_mul_f32_e32 v12, v47, v12
	if (ex) { float r0 = esc_fmul(F(v47), F(v12)); v12 = U(r0); }
	// 196: v_mul_f32_e32 v13, v47, v13
	if (ex) { float r0 = esc_fmul(F(v47), F(v13)); v13 = U(r0); }
	// 197: v_mac_f32_e32 v12, v14, v45
	if (ex) { precise float r0 = F(v14) * F(v45); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 198: v_mac_f32_e32 v13, v15, v45
	if (ex) { precise float r0 = F(v15) * F(v45); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 199: v_mac_f32_e32 v39, 2.0, v12
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 200: v_mac_f32_e32 v43, 2.0, v13
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 201: v_mac_f32_e32 v5, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 202: v_mac_f32_e32 v5, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 203: v_rsq_f32_e32 v5, v5
	if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
	// 204: v_mul_f32_e32 v39, v5, v39
	if (ex) { float r0 = esc_fmul(F(v5), F(v39)); v39 = U(r0); }
	// 205: v_mul_f32_e32 v43, v5, v43
	if (ex) { float r0 = esc_fmul(F(v5), F(v43)); v43 = U(r0); }
	// 206: v_mul_f32_e32 v44, v5, v44
	if (ex) { float r0 = esc_fmul(F(v5), F(v44)); v44 = U(r0); }
	ex = m66; // 207: s_mov_b64 exec, s[66:67]
	// 210: s_load_dword vcc_lo, s[44:45], 0x50
	s106 = ubo(18);
	// 211: v_mov_b32_e32 v45, 1.0
	if (ex) { v45 = 0x3f800000u; }
	// 213: image_sample v12, v[16:17], s[0:7], s[8:11] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v17))); if (ex) { v12 = U(r[1]); } }
	// 214: v_mul_f32_e32 v13, vcc_lo, v6
	if (ex) { float r0 = esc_fmul(F(s106), F(v6)); v13 = U(r0); }
	// 215: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 216: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 217: v_mov_b32_e32 v14, 0x3f4ccccd
	if (ex) { v14 = 0x3f4ccccdu; }
	// 218: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 219: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 220: v_mov_b32_e32 v51, 1.0
	if (ex) { v51 = 0x3f800000u; }
	// 221: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	// 222: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 223: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	ex = ex && (F(s56) < F(v4)); // 224: v_cmpx_lt_f32_e32 s56, v4
	// 226: s_load_dwordx4 s[8:11], s[44:45], 0x60
	s8 = ubo(19);
	s9 = ubo(20);
	s10 = ubo(21);
	// 227: s_load_dwordx2 s[14:15], s[44:45], 0x7c
	s14 = ubo(22);
	s15 = ubo(23);
	// 228: s_load_dword vcc_lo, s[44:45], 0x84
	s106 = ubo(24);
	// 231: image_sample v[4:6], v[16:17], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 232: v_mov_b32_e32 v45, s15
	if (ex) { v45 = s15; }
	// 233: v_mov_b32_e32 v47, vcc_lo
	if (ex) { v47 = s106; }
	// 234: v_mov_b32_e32 v14, s14
	if (ex) { v14 = s14; }
	// 235: v_mov_b32_e32 v15, s8
	if (ex) { v15 = s8; }
	// 236: v_mov_b32_e32 v46, s9
	if (ex) { v46 = s9; }
	// 237: v_mov_b32_e32 v48, s10
	if (ex) { v48 = s10; }
	// 239: v_mad_f32 v49, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 240: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 241: v_mul_f32_e32 v4, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v4 = U(r0); }
	// 242: v_mac_f32_e32 v4, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 243: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 244: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 245: v_sqrt_f32_e32 v51, v4
	if (ex) { v51 = U(sqrt(flush(F(v4)))); }
	ex = m66; // 246: s_mov_b64 exec, s[66:67]
	// 247: v_sub_f32_e32 v49, v49, v39
	if (ex) { float r0 = esc_fsub(F(v49), F(v39)); v49 = U(r0); }
	// 248: v_sub_f32_e32 v50, v5, v43
	if (ex) { float r0 = esc_fsub(F(v5), F(v43)); v50 = U(r0); }
	// 249: v_sub_f32_e32 v5, v51, v44
	if (ex) { float r0 = esc_fsub(F(v51), F(v44)); v5 = U(r0); }
	// 250: v_sub_f32_e32 v4, v15, v8
	if (ex) { float r0 = esc_fsub(F(v15), F(v8)); v4 = U(r0); }
	// 251: v_sub_f32_e32 v48, v48, v10
	if (ex) { float r0 = esc_fsub(F(v48), F(v10)); v48 = U(r0); }
	// 252: v_mad_f32 v15, v42, v49, v39
	if (ex) { precise float r0 = F(v42) * F(v49); precise float r1 = r0 + F(v39); v15 = U(r1); }
	// 253: v_mac_f32_e32 v43, v50, v42
	if (ex) { precise float r0 = F(v50) * F(v42); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 254: v_sub_f32_e32 v39, v46, v9
	if (ex) { float r0 = esc_fsub(F(v46), F(v9)); v39 = U(r0); }
	// 255: v_mad_f32 v46, v42, v5, v44
	if (ex) { precise float r0 = F(v42) * F(v5); precise float r1 = r0 + F(v44); v46 = U(r1); }
	// 256: v_sub_f32_e32 v47, v47, v13
	if (ex) { float r0 = esc_fsub(F(v47), F(v13)); v47 = U(r0); }
	// 257: v_mul_f32_e32 v49, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v49 = U(r0); }
	// 258: v_sub_f32_e32 v44, v45, v13
	if (ex) { float r0 = esc_fsub(F(v45), F(v13)); v44 = U(r0); }
	// 259: v_mad_f32 v4, v42, v4, v8
	if (ex) { precise float r0 = F(v42) * F(v4); precise float r1 = r0 + F(v8); v4 = U(r1); }
	// 260: v_sub_f32_e32 v8, v14, v11
	if (ex) { float r0 = esc_fsub(F(v14), F(v11)); v8 = U(r0); }
	// 261: v_mad_f32 v5, v42, v39, v9
	if (ex) { precise float r0 = F(v42) * F(v39); precise float r1 = r0 + F(v9); v5 = U(r1); }
	// 262: v_mac_f32_e32 v49, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 263: v_mul_f32_e32 v39, v6, v42
	if (ex) { float r0 = esc_fmul(F(v6), F(v42)); v39 = U(r0); }
	// 264: v_mad_f32 v6, v42, v48, v10
	if (ex) { precise float r0 = F(v42) * F(v48); precise float r1 = r0 + F(v10); v6 = U(r1); }
	// 265: v_mad_f32 v48, v42, v8, v11
	if (ex) { precise float r0 = F(v42) * F(v8); precise float r1 = r0 + F(v11); v48 = U(r1); }
	// 266: v_mad_f32 v10, v42, v47, v13
	if (ex) { precise float r0 = F(v42) * F(v47); precise float r1 = r0 + F(v13); v10 = U(r1); }
	// 267: v_mac_f32_e32 v49, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 268: v_mad_f32 v11, v42, v44, v13
	if (ex) { precise float r0 = F(v42) * F(v44); precise float r1 = r0 + F(v13); v11 = U(r1); }
	// 269: v_mov_b32_e32 v9, 0x3f4ccccd
	if (ex) { v9 = 0x3f4ccccdu; }
	// 270: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 271: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 272: v_rsq_f32_e32 v42, v49
	if (ex) { v42 = U(inversesqrt(flush(F(v49)))); }
	// 273: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 274: v_mul_f32_e32 v44, v42, v15
	if (ex) { float r0 = esc_fmul(F(v42), F(v15)); v44 = U(r0); }
	// 275: v_mul_f32_e32 v43, v42, v43
	if (ex) { float r0 = esc_fmul(F(v42), F(v43)); v43 = U(r0); }
	// 276: v_mul_f32_e32 v42, v42, v46
	if (ex) { float r0 = esc_fmul(F(v42), F(v46)); v42 = U(r0); }
	ex = ex && (F(s56) < F(v40)); // 277: v_cmpx_lt_f32_e32 s56, v40
	// 279: s_load_dwordx2 vcc, s[44:45], 0xa0
	s106 = ubo(25);
	s107 = ubo(26);
	// 281: v_mad_f32 v9, vcc_hi, v48, -v48
	if (ex) { precise float r0 = F(s107) * F(v48); precise float r1 = r0 + (-F(v48)); v9 = U(r1); }
	// 282: v_mad_f32 v13, vcc_lo, v4, -v4
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + (-F(v4)); v13 = U(r1); }
	// 283: v_mad_f32 v14, vcc_lo, v5, -v5
	if (ex) { precise float r0 = F(s106) * F(v5); precise float r1 = r0 + (-F(v5)); v14 = U(r1); }
	// 284: v_mad_f32 v15, vcc_lo, v6, -v6
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + (-F(v6)); v15 = U(r1); }
	// 285: v_mad_f32 v9, v40, v9, v48
	if (ex) { precise float r0 = F(v40) * F(v9); precise float r1 = r0 + F(v48); v9 = U(r1); }
	// 286: v_mad_f32 v13, v40, v13, v4
	if (ex) { precise float r0 = F(v40) * F(v13); precise float r1 = r0 + F(v4); v13 = U(r1); }
	// 287: v_mad_f32 v14, v40, v14, v5
	if (ex) { precise float r0 = F(v40) * F(v14); precise float r1 = r0 + F(v5); v14 = U(r1); }
	// 288: v_mad_f32 v45, v40, v15, v6
	if (ex) { precise float r0 = F(v40) * F(v15); precise float r1 = r0 + F(v6); v45 = U(r1); }
	ex = m66; // 289: s_mov_b64 exec, s[66:67]
	// 290: v_sub_f32_e32 v13, v13, v4
	if (ex) { float r0 = esc_fsub(F(v13), F(v4)); v13 = U(r0); }
	// 291: v_sub_f32_e32 v14, v14, v5
	if (ex) { float r0 = esc_fsub(F(v14), F(v5)); v14 = U(r0); }
	// 292: v_sub_f32_e32 v15, v45, v6
	if (ex) { float r0 = esc_fsub(F(v45), F(v6)); v15 = U(r0); }
	// 293: v_sub_f32_e32 v40, v9, v48
	if (ex) { float r0 = esc_fsub(F(v9), F(v48)); v40 = U(r0); }
	// 294: v_mov_b32_e32 v9, 0x3f4ccccd
	if (ex) { v9 = 0x3f4ccccdu; }
	// 295: v_mac_f32_e32 v4, v13, v41
	if (ex) { precise float r0 = F(v13) * F(v41); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 296: v_mad_f32 v46, v41, v14, v5
	if (ex) { precise float r0 = F(v41) * F(v14); precise float r1 = r0 + F(v5); v46 = U(r1); }
	// 297: v_mad_f32 v47, v41, v15, v6
	if (ex) { precise float r0 = F(v41) * F(v15); precise float r1 = r0 + F(v6); v47 = U(r1); }
	// 298: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 299: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 300: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 301: v_mac_f32_e32 v48, v40, v41
	if (ex) { precise float r0 = F(v40) * F(v41); precise float r1 = r0 + F(v48); v48 = U(r1); }
	ex = ex && (F(s56) < F(v38)); // 302: v_cmpx_lt_f32_e32 s56, v38
	// 304: s_load_dword vcc_lo, s[44:45], 0xcc
	s106 = ubo(27);
	// 305: s_load_dwordx4 s[0:3], s[44:45], 0xb0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 307: v_mov_b32_e32 v9, vcc_lo
	if (ex) { v9 = s106; }
	// 308: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 309: v_mov_b32_e32 v14, s1
	if (ex) { v14 = s1; }
	// 310: v_mov_b32_e32 v15, s2
	if (ex) { v15 = s2; }
	ex = m66; // 311: s_mov_b64 exec, s[66:67]
	m106 = m66; // 312: s_mov_b64 vcc, s[66:67]
	// 313: v_sub_f32_e32 v13, v13, v4
	if (ex) { float r0 = esc_fsub(F(v13), F(v4)); v13 = U(r0); }
	// 314: v_sub_f32_e32 v14, v14, v46
	if (ex) { float r0 = esc_fsub(F(v14), F(v46)); v14 = U(r0); }
	// 315: v_sub_f32_e32 v15, v15, v47
	if (ex) { float r0 = esc_fsub(F(v15), F(v47)); v15 = U(r0); }
	// 316: v_sub_f32_e32 v38, v9, v48
	if (ex) { float r0 = esc_fsub(F(v9), F(v48)); v38 = U(r0); }
	// 317: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 318: v_mad_f32 v40, v37, v13, v4
	if (ex) { precise float r0 = F(v37) * F(v13); precise float r1 = r0 + F(v4); v40 = U(r1); }
	// 319: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 320: v_mac_f32_e32 v46, v14, v37
	if (ex) { precise float r0 = F(v14) * F(v37); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 321: v_mac_f32_e32 v47, v15, v37
	if (ex) { precise float r0 = F(v15) * F(v37); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 322: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 323: v_mac_f32_e32 v48, v38, v37
	if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v48); v48 = U(r1); }
	ex = ex && (F(s56) < F(v35)); // 324: v_cmpx_lt_f32_e32 s56, v35
	// 326: s_load_dwordx4 s[0:3], s[44:45], 0xf0
	s0 = ubo(31);
	s1 = ubo(32);
	s2 = ubo(33);
	// 328: v_mov_b32_e32 v9, s0
	if (ex) { v9 = s0; }
	// 329: v_mov_b32_e32 v15, s1
	if (ex) { v15 = s1; }
	// 330: v_mov_b32_e32 v13, s2
	if (ex) { v13 = s2; }
	ex = m106; // 331: s_mov_b64 exec, vcc
	// 332: s_load_dword s16, s[48:49], 0x970
	s16 = ubo(34);
	// 333: v_sub_f32_e32 v14, v9, v40
	if (ex) { float r0 = esc_fsub(F(v9), F(v40)); v14 = U(r0); }
	// 334: v_sub_f32_e32 v15, v15, v46
	if (ex) { float r0 = esc_fsub(F(v15), F(v46)); v15 = U(r0); }
	// 335: v_sub_f32_e32 v13, v13, v47
	if (ex) { float r0 = esc_fsub(F(v13), F(v47)); v13 = U(r0); }
	// 336: v_sub_f32_e32 v9, 0x3f4ccccd, v48
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v48)); v9 = U(r0); }
	m106 = ex && (F(s57) > F(s56)); // 337: v_cmp_gt_f32_sdwa vcc, s57, s56 src0_sel:DWORD src1_sel:DWORD
	// 338: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 339: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 340: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 341: v_mac_f32_e32 v40, v14, v36
	if (ex) { precise float r0 = F(v14) * F(v36); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 342: v_mac_f32_e32 v46, v15, v36
	if (ex) { precise float r0 = F(v15) * F(v36); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 343: v_mac_f32_e32 v47, v13, v36
	if (ex) { precise float r0 = F(v13) * F(v36); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 344: v_mac_f32_e32 v48, v9, v36
	if (ex) { precise float r0 = F(v9) * F(v36); precise float r1 = r0 + F(v48); v48 = U(r1); }
	bool c344 = m106; // 345: s_cbranch_vccz 26 (uniforme: vcc de dos escalares)
	if (c344) {
		// 346: s_load_dword s17, s[48:49], 0x300
		s17 = ubo(35);
		// 347: s_load_dwordx2 vcc, s[44:45], 0x138
		s106 = ubo(36);
		s107 = ubo(37);
		// 349: s_load_dword s18, s[44:45], 0x130
		s18 = ubo(38);
		// 351: v_mad_f32 v8, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v8 = U(r1); }
		// 352: v_mad_f32 v9, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v9 = U(r1); }
		// 353: image_sample v[4:6], v[16:17], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 354: v_mul_f32_sdwa v13, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v13 = U(r0); }
		// 355: image_sample v8, v[8:9], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v8), F(v9))); if (ex) { v8 = U(r[0]); } }
		// 357: v_mul_f32_e32 v4, v13, v4
		if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v4 = U(r0); }
		// 359: v_mul_f32_e32 v9, v13, v8
		if (ex) { float r0 = esc_fmul(F(v13), F(v8)); v9 = U(r0); }
		// 360: v_mul_f32_e32 v4, v4, v8
		if (ex) { float r0 = esc_fmul(F(v4), F(v8)); v4 = U(r0); }
		// 361: v_mul_f32_e32 v5, v9, v5
		if (ex) { float r0 = esc_fmul(F(v9), F(v5)); v5 = U(r0); }
		// 362: v_mul_f32_e32 v6, v9, v6
		if (ex) { float r0 = esc_fmul(F(v9), F(v6)); v6 = U(r0); }
	}
	// 363: v_mul_f32_e32 v41, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v41 = U(r0); }
	// 364: v_mul_f32_e32 v14, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v14 = U(r0); }
	// 365: v_mul_f32_e32 v45, v6, v34
	if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v45 = U(r0); }
	// 366: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 367: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 368: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 369: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 370: s_mov_b64 s[4:5], exec
	ex = ex && (F(s56) < F(v33)); // 371: v_cmpx_lt_f32_e32 s56, v33
	// 373: s_load_dword vcc_lo, s[44:45], 0x16c
	s106 = ubo(39);
	// 374: s_load_dwordx4 s[0:3], s[44:45], 0x150
	s0 = ubo(40);
	s1 = ubo(41);
	s2 = ubo(42);
	// 376: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 377: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 378: v_mov_b32_e32 v8, s1
	if (ex) { v8 = s1; }
	// 379: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 380: s_mov_b64 exec, s[4:5]
	s2 = 0x3f800000u; // 381: s_mov_b32 s2, 1.0
	// 382: v_mac_f32_e64 v44, v32, -v44
	if (ex) { precise float r0 = F(v32) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 383: v_add_f32_e32 v13, v32, v42
	if (ex) { float r0 = esc_fadd(F(v32), F(v42)); v13 = U(r0); }
	// 384: v_mac_f32_e64 v43, v32, -v43
	if (ex) { precise float r0 = F(v32) * (-F(v43)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 385: v_sub_f32_e32 v6, v6, v40
	if (ex) { float r0 = esc_fsub(F(v6), F(v40)); v6 = U(r0); }
	// 386: v_sub_f32_e32 v8, v8, v46
	if (ex) { float r0 = esc_fsub(F(v8), F(v46)); v8 = U(r0); }
	// 387: v_mul_f32_e32 v15, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v15 = U(r0); }
	// 388: v_mac_f32_e64 v13, v32, -v42
	if (ex) { precise float r0 = F(v32) * (-F(v42)); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 389: v_sub_f32_e32 v5, v5, v47
	if (ex) { float r0 = esc_fsub(F(v5), F(v47)); v5 = U(r0); }
	// 390: v_sub_f32_e32 v4, v4, v48
	if (ex) { float r0 = esc_fsub(F(v4), F(v48)); v4 = U(r0); }
	m106 = ex && (F(s56) < F(v31)); // 391: v_cmp_lt_f32_e32 vcc, s56, v31
	// 392: v_mac_f32_e32 v15, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 393: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 394: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 395: v_mac_f32_e32 v40, v6, v32
	if (ex) { precise float r0 = F(v6) * F(v32); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 396: v_mac_f32_e32 v46, v8, v32
	if (ex) { precise float r0 = F(v8) * F(v32); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 397: v_mac_f32_e32 v15, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 398: v_mac_f32_e32 v47, v5, v32
	if (ex) { precise float r0 = F(v5) * F(v32); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 399: v_mac_f32_e32 v48, v4, v32
	if (ex) { precise float r0 = F(v4) * F(v32); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 400: v_mac_f32_e64 v39, v32, -v39
	if (ex) { precise float r0 = F(v32) * (-F(v39)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 401: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 402: v_rsq_f32_e32 v35, v15
	if (ex) { v35 = U(inversesqrt(flush(F(v15)))); }
	// 403: v_mul_f32_e32 v31, v35, v44
	if (ex) { float r0 = esc_fmul(F(v35), F(v44)); v31 = U(r0); }
	// 404: v_mul_f32_e32 v17, v35, v43
	if (ex) { float r0 = esc_fmul(F(v35), F(v43)); v17 = U(r0); }
	// 405: v_mul_f32_e32 v16, v35, v13
	if (ex) { float r0 = esc_fmul(F(v35), F(v13)); v16 = U(r0); }
	bool c405 = subgroupAny(m106); // 406: s_cbranch_vccz 114 (por carril: de la ola, como el emulador)
	if (c405) {
		if (ex) v35 = imov(1, 1, 2); // 407: v_interp_mov_f32_e32 v35, p0, attr1.y
		if (ex) v37 = imov(1, 1, 0); // 408: v_interp_mov_f32_e32 v37, p10, attr1.y
		if (ex) v34 = imov(1, 1, 1); // 409: v_interp_mov_f32_e32 v34, p20, attr1.y
		// 410: v_mul_f32_e32 v38, v31, v31
		if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v38 = U(r0); }
		// 411: v_add_f32_e32 v32, 0x358637bd, v16
		if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v16)); v32 = U(r0); }
		// 412: v_fma_mix_f32 v33, 1.0, v25, -v22 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v22))); v33 = U(r0); }
		// 413: v_fma_mix_f32 v36, 1.0, v37, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v35))); v36 = U(r0); }
		// 414: v_fma_mix_f32 v25, 1.0, v34, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v35))); v25 = U(r0); }
		// 415: v_fma_mix_f32 v37, 1.0, v37, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v35 >> 16u)))); v37 = U(r0); }
		// 416: v_mad_f32 v13, v17, v17, v38
		if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v38); v13 = U(r1); }
		// 417: v_fma_mix_f32 v34, 1.0, v34, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v35 >> 16u)))); v34 = U(r0); }
		// 418: v_fma_mix_f32 v15, v0, v36, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v35)); v15 = U(r0); }
		// 419: s_load_dwordx2 s[0:1], s[48:49], 0x2d0
		s0 = ubo(43);
		s1 = ubo(44);
		// 420: v_fma_mix_f32 v35, v0, v37, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v35 >> 16u))); v35 = U(r0); }
		// 421: v_mac_f32_e32 v13, v32, v32
		if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 422: v_fma_mix_f32 v33, v0, v33, v22 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v22)); v33 = U(r0); }
		// 423: v_mac_f32_e32 v15, v25, v1
		if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 424: v_fma_mix_f32 v22, 1.0, v23, -v22 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v22))); v22 = U(r0); }
		// 425: v_mac_f32_e32 v35, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 426: v_rsq_f32_e32 v23, v13
		if (ex) { v23 = U(inversesqrt(flush(F(v13)))); }
		// 427: s_load_dword vcc_hi, s[44:45], 0x1c4
		s107 = ubo(45);
		// 429: v_add_f32_e32 v34, s0, v15
		if (ex) { float r0 = esc_fadd(F(s0), F(v15)); v34 = U(r0); }
		// 430: v_mac_f32_e32 v33, v22, v1
		if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 431: v_add_f32_e32 v35, s1, v35
		if (ex) { float r0 = esc_fadd(F(s1), F(v35)); v35 = U(r0); }
		// 432: v_mul_f32_e32 v25, vcc_hi, v23
		if (ex) { float r0 = esc_fmul(F(s107), F(v23)); v25 = U(r0); }
		// 433: s_load_dword vcc_lo, s[48:49], 0x2d8
		s106 = ubo(46);
		// 434: v_sub_f32_e32 v22, s0, v34
		if (ex) { float r0 = esc_fsub(F(s0), F(v34)); v22 = U(r0); }
		// 435: v_mad_f32 v32, v32, v23, -1.0
		if (ex) { precise float r0 = F(v32) * F(v23); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
		// 436: v_sub_f32_e32 v23, s1, v35
		if (ex) { float r0 = esc_fsub(F(s1), F(v35)); v23 = U(r0); }
		// 438: v_add_f32_e32 v35, vcc_lo, v33
		if (ex) { float r0 = esc_fadd(F(s106), F(v33)); v35 = U(r0); }
		// 439: v_mul_f32_e32 v34, v25, v31
		if (ex) { float r0 = esc_fmul(F(v25), F(v31)); v34 = U(r0); }
		// 440: v_mul_f32_e32 v36, v22, v22
		if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v36 = U(r0); }
		// 441: v_mul_f32_e32 v33, v25, v17
		if (ex) { float r0 = esc_fmul(F(v25), F(v17)); v33 = U(r0); }
		// 442: v_mad_f32 v32, vcc_hi, v32, 1.0
		if (ex) { precise float r0 = F(s107) * F(v32); precise float r1 = r0 + F(0x3f800000u); v32 = U(r1); }
		// 443: v_sub_f32_e32 v25, vcc_lo, v35
		if (ex) { float r0 = esc_fsub(F(s106), F(v35)); v25 = U(r0); }
		// 444: v_mul_f32_e32 v37, v28, v34
		if (ex) { float r0 = esc_fmul(F(v28), F(v34)); v37 = U(r0); }
		// 445: v_mac_f32_e32 v36, v23, v23
		if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 446: v_mul_f32_e32 v13, v24, v34
		if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v13 = U(r0); }
		// 447: v_mul_f32_e32 v34, v27, v34
		if (ex) { float r0 = esc_fmul(F(v27), F(v34)); v34 = U(r0); }
		// 448: s_load_dwordx2 s[4:5], s[44:45], 0x1b0
		s4 = ubo(47);
		s5 = ubo(48);
		// 449: v_mad_f32 v15, v29, v33, v37
		if (ex) { precise float r0 = F(v29) * F(v33); precise float r1 = r0 + F(v37); v15 = U(r1); }
		// 450: v_mac_f32_e32 v36, v25, v25
		if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 451: v_mac_f32_e32 v13, v33, v19
		if (ex) { precise float r0 = F(v33) * F(v19); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 452: v_mac_f32_e32 v34, v33, v30
		if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 453: s_load_dword vcc_lo, s[44:45], 0x1b8
		s106 = ubo(49);
		// 454: v_mac_f32_e32 v15, v32, v26
		if (ex) { precise float r0 = F(v32) * F(v26); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 455: v_rsq_f32_e32 v37, v36
		if (ex) { v37 = U(inversesqrt(flush(F(v36)))); }
		// 456: v_mac_f32_e32 v13, v32, v21
		if (ex) { precise float r0 = F(v32) * F(v21); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 457: v_mac_f32_e32 v34, v32, v20
		if (ex) { precise float r0 = F(v32) * F(v20); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 459: v_sub_f32_sdwa v32, vcc_lo, s5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s5)); v32 = U(r0); }
		// 460: v_mul_f32_e32 v33, v15, v15
		if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v33 = U(r0); }
		// 461: v_mul_f32_e32 v22, v37, v22
		if (ex) { float r0 = esc_fmul(F(v37), F(v22)); v22 = U(r0); }
		// 462: v_mul_f32_e32 v36, v37, v23
		if (ex) { float r0 = esc_fmul(F(v37), F(v23)); v36 = U(r0); }
		// 463: v_mul_f32_e32 v37, v37, v25
		if (ex) { float r0 = esc_fmul(F(v37), F(v25)); v37 = U(r0); }
		// 464: v_rcp_f32_e32 v32, v32
		if (ex) { v32 = U((1.0 / flush(F(v32)))); }
		// 465: v_mac_f32_e32 v33, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 466: v_mul_f32_e32 v15, v15, v22
		if (ex) { float r0 = esc_fmul(F(v15), F(v22)); v15 = U(r0); }
		// 467: s_load_dwordx4 s[8:11], s[44:45], 0x1a0
		s8 = ubo(50);
		s9 = ubo(51);
		s10 = ubo(52);
		// 468: s_load_dword s2, s[44:45], 0x1d0
		s2 = ubo(53);
		// 469: v_mad_f32 v38, v34, v34, v33
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v33); v38 = U(r1); }
		// 470: v_mac_f32_e32 v15, v36, v13
		if (ex) { precise float r0 = F(v36) * F(v13); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 472: v_mul_f32_sdwa v25, s16, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s8)); v25 = U(r0); }
		// 473: v_mul_f32_sdwa v22, s16, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s9)); v22 = U(r0); }
		// 474: v_mul_f32_sdwa v23, s16, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s10)); v23 = U(r0); }
		// 475: v_rsq_f32_e32 v35, v38
		if (ex) { v35 = U(inversesqrt(flush(F(v38)))); }
		// 476: v_mac_f32_e32 v15, v37, v34
		if (ex) { precise float r0 = F(v37) * F(v34); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 477: v_mul_f32_e32 v33, v35, v15
		if (ex) { float r0 = esc_fmul(F(v35), F(v15)); v33 = U(r0); }
		// 478: v_med3_f32 v33, 1.0, |v33|, 0
		if (ex) { v33 = U(fmed3_e(F(0x3f800000u), abs(F(v33)), F(0x00000000u))); }
		// 479: v_log_f32_e32 v33, v33
		if (ex) { v33 = U(log2(flush(F(v33)))); }
		// 480: v_mul_f32_e32 v33, s4, v33
		if (ex) { float r0 = esc_fmul(F(s4), F(v33)); v33 = U(r0); }
		// 481: v_exp_f32_e32 v33, v33
		if (ex) { v33 = U(exp2(flush(F(v33)))); }
		// 482: v_add_f32_sdwa v33, -s5, -v33 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s5)), (-F(v33))); v33 = U(r0); }
		// 483: v_add_f32_e32 v33, 1.0, v33
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v33)); v33 = U(r0); }
		// 484: v_mul_f32_sdwa v33, v32, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v33)); float cl = clamp(r0, 0.0, 1.0); v33 = U(cl); }
		// 485: v_madak_f32 v32, -2.0, v33, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v33); precise float r1 = r0 + F(0x40400000u); v32 = U(r1); }
		// 486: v_mul_f32_e32 v33, v33, v33
		if (ex) { float r0 = esc_fmul(F(v33), F(v33)); v33 = U(r0); }
		// 487: v_mul_f32_e32 v32, v33, v32
		if (ex) { float r0 = esc_fmul(F(v33), F(v32)); v32 = U(r0); }
		// 488: v_mul_f32_e32 v33, v25, v32
		if (ex) { float r0 = esc_fmul(F(v25), F(v32)); v33 = U(r0); }
		// 489: v_mul_f32_e32 v34, v22, v32
		if (ex) { float r0 = esc_fmul(F(v22), F(v32)); v34 = U(r0); }
		// 490: v_mul_f32_e32 v32, v23, v32
		if (ex) { float r0 = esc_fmul(F(v23), F(v32)); v32 = U(r0); }
	}
	// 491: v_mul_f32_e32 v25, v28, v31
	if (ex) { float r0 = esc_fmul(F(v28), F(v31)); v25 = U(r0); }
	// 492: v_mul_f32_e32 v24, v24, v31
	if (ex) { float r0 = esc_fmul(F(v24), F(v31)); v24 = U(r0); }
	// 493: v_mul_f32_e32 v27, v27, v31
	if (ex) { float r0 = esc_fmul(F(v27), F(v31)); v27 = U(r0); }
	// 494: v_interp_p1_f32_e32 v23, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 495: v_interp_p1_f32_e32 v22, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 496: v_mac_f32_e32 v25, v17, v29
	if (ex) { precise float r0 = F(v17) * F(v29); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 497: v_mac_f32_e32 v24, v17, v19
	if (ex) { precise float r0 = F(v17) * F(v19); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 498: v_mac_f32_e32 v27, v17, v30
	if (ex) { precise float r0 = F(v17) * F(v30); precise float r1 = r0 + F(v27); v27 = U(r1); }
	if (ex) v23 = iattr(0, 2); // 499: v_interp_p2_f32_e32 v23, v1, attr0.z
	// 500: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 501: v_mac_f32_e32 v25, v16, v26
	if (ex) { precise float r0 = F(v16) * F(v26); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 502: v_mac_f32_e32 v24, v16, v21
	if (ex) { precise float r0 = F(v16) * F(v21); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 503: v_mac_f32_e32 v27, v16, v20
	if (ex) { precise float r0 = F(v16) * F(v20); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 504: v_rcp_f32_e32 v16, v23
	if (ex) { v16 = U((1.0 / flush(F(v23)))); }
	if (ex) v22 = iattr(0, 1); // 505: v_interp_p2_f32_e32 v22, v1, attr0.y
	// 506: v_mul_f32_e32 v17, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v17 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 507: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 509: v_mad_f32 v1, v12, s2, -v12
	if (ex) { precise float r0 = F(v12) * F(s2); precise float r1 = r0 + (-F(v12)); v1 = U(r1); }
	// 510: s_load_dword vcc_lo, s[44:45], 0x20
	s106 = ubo(54);
	// 511: v_mul_f32_e32 v21, v16, v22
	if (ex) { float r0 = esc_fmul(F(v16), F(v22)); v21 = U(r0); }
	// 512: v_mac_f32_e32 v17, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 513: v_mul_f32_e32 v0, v16, v0
	if (ex) { float r0 = esc_fmul(F(v16), F(v0)); v0 = U(r0); }
	// 514: s_load_dwordx2 s[0:1], s[48:49], 0x2a8
	s0 = ubo(55);
	s1 = ubo(56);
	// 515: v_mad_f32 v16, v18, v1, v12
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v12); v16 = U(r1); }
	// 516: v_mad_f32 v21, -0.5, v21, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 517: v_mac_f32_e32 v17, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 518: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 519: v_mac_f32_e32 v41, v18, v33
	if (ex) { precise float r0 = F(v18) * F(v33); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 520: v_mac_f32_e32 v14, v18, v34
	if (ex) { precise float r0 = F(v18) * F(v34); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 522: v_mad_f32 v21, v3, s1, -v21
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 523: v_rsq_f32_e32 v15, v17
	if (ex) { v15 = U(inversesqrt(flush(F(v17)))); }
	// 524: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 525: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 526: v_mac_f32_e32 v45, v18, v32
	if (ex) { precise float r0 = F(v18) * F(v32); precise float r1 = r0 + F(v45); v45 = U(r1); }
	m2 = ex; // 527: s_mov_b64 s[2:3], exec
	// 528: v_mul_f32_e32 v18, v15, v25
	if (ex) { float r0 = esc_fmul(F(v15), F(v25)); v18 = U(r0); }
	// 529: v_mul_f32_e32 v19, v15, v27
	if (ex) { float r0 = esc_fmul(F(v15), F(v27)); v19 = U(r0); }
	// 530: v_mul_f32_e32 v13, v15, v24
	if (ex) { float r0 = esc_fmul(F(v15), F(v24)); v13 = U(r0); }
	// 531: v_mad_f32 v1, |v15|, |v24|, |v18|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v24)); precise float r1 = r0 + abs(F(v18)); v1 = U(r1); }
	// 532: v_mac_f32_e64 v1, |v27|, |v15|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v15)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 533: v_rcp_f32_e32 v20, v1
	if (ex) { v20 = U((1.0 / flush(F(v1)))); }
	// 534: v_mul_f32_e32 v15, v20, v19
	if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v15 = U(r0); }
	// 535: v_mul_f32_e32 v17, v20, v18
	if (ex) { float r0 = esc_fmul(F(v20), F(v18)); v17 = U(r0); }
	// 536: v_mul_f32_e32 v18, v20, v13
	if (ex) { float r0 = esc_fmul(F(v20), F(v13)); v18 = U(r0); }
	// 537: v_mov_b32_e32 v13, v17
	if (ex) { v13 = v17; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 538: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v17)); // 540: v_cmp_le_f32_e32 vcc, 0, v17
	// 541: v_add_f32_sdwa v13, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v13 = U(r0); }
	// 542: v_add_f32_sdwa v15, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v15 = U(r0); }
	// 543: v_cndmask_b32_sdwa v13, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v13))) : v13); }
	m106 = ex && (F(0x00000000u) <= F(v18)); // 544: v_cmp_le_f32_e32 vcc, 0, v18
	// 545: v_cndmask_b32_sdwa v18, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v15))) : v15); }
	ex = m2; // 546: s_mov_b64 exec, s[2:3]
	// 547: s_load_dword vcc_hi, s[44:45], 0x30
	s107 = ubo(57);
	// 548: v_max_f32_sdwa v7, 0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v7)), 0.0, 1.0); v7 = U(cl); }
	// 549: v_max_f32_sdwa v17, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v17 = U(cl); }
	// 550: v_mul_f32_e32 v16, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v16 = U(r0); }
	// 551: v_fma_f32 v15, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 552: v_max_f32_sdwa v18, 0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v11)), 0.0, 1.0); v18 = U(cl); }
	// 553: v_mad_f32 v19, 0x41700000, v7, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 554: v_mad_f32 v11, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 555: v_log_f32_sdwa v8, |v47| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v47))))); }
	// 556: v_cvt_pk_u8_f32 v16, v16, 3, 0
	if (ex) { v16 = cvt_pk_u8(F(v16), 0x00000003u, 0x00000000u); }
	// 557: v_mad_f32 v7, 0x41700000, v18, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 558: v_cvt_u32_f32_e32 v17, v19
	if (ex) { v17 = cvt_u32(F(v19)); }
	// 559: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 560: s_load_dword vcc_lo, s[44:45], 0x24
	s106 = ubo(58);
	// 561: v_mad_f32 v15, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 562: v_fma_f32 v18, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 563: v_lshl_or_b32 v17, v17, 4, 4
	if (ex) { v17 = ((v17 << (0x00000004u & 31u)) | 0x00000004u); }
	// 564: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 566: v_max_f32_sdwa v9, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v9 = U(cl); }
	// 567: v_mul_f32_e32 v19, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v19 = U(r0); }
	// 568: v_log_f32_sdwa v10, |v46| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v46))))); }
	// 569: v_and_b32_e32 v17, 0xfffff0ff, v17
	if (ex) { v17 = (0xfffff0ffu & v17); }
	// 570: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 571: v_mad_f32 v9, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 572: v_log_f32_sdwa v13, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v40))))); }
	// 573: v_mul_f32_e32 v10, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v10 = U(r0); }
	// 574: v_lshl_or_b32 v17, v11, 8, v17
	if (ex) { v17 = ((v11 << (0x00000008u & 31u)) | v17); }
	// 575: v_and_b32_e32 v11, 0xfff, v15
	if (ex) { v11 = (0x00000fffu & v15); }
	// 576: v_mad_f32 v8, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 577: v_exp_f32_e32 v18, v19
	if (ex) { v18 = U(exp2(flush(F(v19)))); }
	// 578: v_cvt_u32_f32_e32 v6, v9
	if (ex) { v6 = cvt_u32(F(v9)); }
	// 579: v_max_f32_sdwa v9, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v9 = U(cl); }
	// 580: v_and_b32_e32 v3, 0xf0000ff4, v17
	if (ex) { v3 = (0xf0000ff4u & v17); }
	// 581: v_exp_f32_e32 v10, v10
	if (ex) { v10 = U(exp2(flush(F(v10)))); }
	// 582: v_mul_f32_e32 v15, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v15 = U(r0); }
	// 583: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 584: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 585: v_lshl_or_b32 v17, vcc_hi, 12, v3
	if (ex) { v17 = ((s107 << (0x0000000cu & 31u)) | v3); }
	// 586: v_max_f32_sdwa v5, 0, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v39)), 0.0, 1.0); v5 = U(cl); }
	// 587: v_cvt_pk_u8_f32 v3, v15, 2, v16
	if (ex) { v3 = cvt_pk_u8(F(v15), 0x00000002u, v16); }
	// 588: v_cvt_u32_f32_e32 v15, v8
	if (ex) { v15 = cvt_u32(F(v8)); }
	// 589: v_mad_f32 v8, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 590: v_and_b32_e32 v16, 0xf000fff4, v17
	if (ex) { v16 = (0xf000fff4u & v17); }
	// 591: v_max_f32_sdwa v9, 0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v48)), 0.0, 1.0); v9 = U(cl); }
	// 592: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 593: v_exp_f32_e32 v4, v13
	if (ex) { v4 = U(exp2(flush(F(v13)))); }
	// 594: v_mul_f32_e32 v12, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v12 = U(r0); }
	// 595: v_lshl_or_b32 v16, v7, 16, v16
	if (ex) { v16 = ((v7 << (0x00000010u & 31u)) | v16); }
	// 596: v_mul_f32_e32 v13, 0x3a83126f, v14
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v14)); v13 = U(r0); }
	// 597: v_mul_f32_e32 v2, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v2 = U(r0); }
	// 598: v_and_or_b32 v7, 0xfff, v15, v11
	if (ex) { v7 = ((0x00000fffu & v15) | v11); }
	// 599: v_mul_f32_e32 v11, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v11 = U(r0); }
	// 600: v_and_b32_e32 v14, 0xf00ffff4, v16
	if (ex) { v14 = (0xf00ffff4u & v16); }
	// 601: v_cvt_u32_f32_e32 v5, v8
	if (ex) { v5 = cvt_u32(F(v8)); }
	// 602: v_mul_f32_e32 v8, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v8 = U(r0); }
	// 603: v_cvt_pk_u8_f32 v3, v10, 1, v3
	if (ex) { v3 = cvt_pk_u8(F(v10), 0x00000001u, v3); }
	// 604: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 605: v_lshl_or_b32 v6, v6, 20, v14
	if (ex) { v6 = ((v6 << (0x00000014u & 31u)) | v14); }
	// 606: v_cvt_pkrtz_f16_f32_e32 v9, v12, v13
	if (ex) { v9 = pkrtz(F(v12), F(v13)); }
	// 607: v_cvt_pkrtz_f16_f32_e64 v2, v2, 0
	if (ex) { v2 = pkrtz(F(v2), F(0x00000000u)); }
	// 608: v_cvt_pkrtz_f16_f32_e32 v0, v0, v21
	if (ex) { v0 = pkrtz(F(v0), F(v21)); }
	// 609: v_cvt_pk_u8_f32 v1, v11, 3, v7
	if (ex) { v1 = cvt_pk_u8(F(v11), 0x00000003u, v7); }
	// 610: v_and_b32_e32 v6, 0xf0fffff4, v6
	if (ex) { v6 = (0xf0fffff4u & v6); }
	// 611: v_cvt_pk_u8_f32 v7, v8, 3, v7
	if (ex) { v7 = cvt_pk_u8(F(v8), 0x00000003u, v7); }
	// 612: v_cvt_pk_u8_f32 v3, v4, 0, v3
	if (ex) { v3 = cvt_pk_u8(F(v4), 0x00000000u, v3); }
	// 613: v_lshl_or_b32 v4, v5, 24, v6
	if (ex) { v4 = ((v5 << (0x00000018u & 31u)) | v6); }
	ex = m46; // 614: s_mov_b64 exec, s[46:47]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 615: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 616: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 617: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 618: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 619: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v9, v2, 0u, 0u); // 620: exp mrt5 v9, v9, v2, v2 done compr
}
