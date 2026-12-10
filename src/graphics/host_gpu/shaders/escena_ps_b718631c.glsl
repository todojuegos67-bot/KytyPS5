// GENERADO por tools/rn/escena/gen.py desde b718631cb67942fe (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 4: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 6: s_load_dwordx2 s[2:3], s[56:57], 0xc8
	s2 = ubo(0);
	s3 = ubo(1);
	// 7: s_load_dwordx2 s[62:63], s[56:57], 0x104
	s62 = ubo(2);
	s63 = ubo(3);
	// 8: s_load_dwordx2 s[64:65], s[56:57], 0x168
	s64 = ubo(4);
	s65 = ubo(5);
	// 11: s_load_dword vcc_lo, s[56:57], 0xb8
	s106 = ubo(6);
	// 13: s_load_dwordx2 s[66:67], s[56:57], 0x1e0
	s66 = ubo(7);
	s67 = ubo(8);
	// 15: s_load_dword s70, s[56:57], 0x88
	s70 = ubo(9);
	// 17: s_load_dword s68, s[56:57], 0x38
	s68 = ubo(10);
	// 18: s_load_dword s72, s[56:57], 0x50
	s72 = ubo(11);
	// 19: s_load_dword s69, s[56:57], 0x130
	s69 = ubo(12);
	m58 = ex; // 20: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 21: s_wqm_b64 exec, exec
	if (ex) v5 = imov(1, 3, 2); // 24: v_interp_mov_f32_e32 v5, p0, attr1.w
	if (ex) v6 = imov(1, 3, 0); // 25: v_interp_mov_f32_e32 v6, p10, attr1.w
	// 26: v_max_f32_sdwa v14, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = U(fmax_e(F(s107), F(s2))); }
	if (ex) v9 = imov(3, 3, 0); // 27: v_interp_mov_f32_e32 v9, p10, attr3.w
	if (ex) v32 = imov(1, 2, 2); // 28: v_interp_mov_f32_e32 v32, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 29: v_interp_mov_f32_e32 v34, p10, attr1.z
	// 30: v_fma_mix_f32 v8, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v8 = U(r0); }
	// 31: v_fma_mix_f32 v15, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v15 = U(r0); }
	if (ex) v33 = imov(1, 2, 1); // 32: v_interp_mov_f32_e32 v33, p20, attr1.z
	if (ex) v4 = imov(1, 3, 1); // 33: v_interp_mov_f32_e32 v4, p20, attr1.w
	// 34: v_fma_mix_f32 v7, 1.0, v34, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v32 >> 16u)))); v7 = U(r0); }
	// 35: v_fma_mix_f32 v21, v0, v8, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v5)); v21 = U(r0); }
	if (ex) v8 = imov(3, 3, 2); // 36: v_interp_mov_f32_e32 v8, p0, attr3.w
	// 37: v_fma_mix_f32 v10, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v10 = U(r0); }
	if (ex) v6 = imov(3, 0, 1); // 38: v_interp_mov_f32_e32 v6, p20, attr3.x
	// 39: v_fma_mix_f32 v20, v0, v7, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v32 >> 16u))); v20 = U(r0); }
	// 40: v_fma_mix_f32 v7, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v7 = U(r0); }
	// 41: v_fma_mix_f32 v16, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v16 = U(r0); }
	// 42: v_fma_mix_f32 v4, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v4 = U(r0); }
	// 44: v_mac_f32_e32 v20, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 45: v_max_f32_sdwa v10, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = U(fmax_e(F(s107), F(s62))); }
	// 46: v_mac_f32_e32 v21, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 47: v_max_f32_sdwa v7, vcc_hi, s64 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s107), F(s64))); }
	// 48: v_fma_mix_f32 v19, v0, v16, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v8 >> 16u))); v19 = U(r0); }
	// 49: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 50: s_load_dword vcc_lo, s[56:57], 0xf8
	s106 = ubo(13);
	// 52: image_sample v[11:13], v[20:21], s[28:35], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v20), F(v21))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 53: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	// 54: s_load_dword vcc_lo, s[56:57], 0x158
	s106 = ubo(14);
	// 55: s_load_dword s71, s[60:61], 0x6b4
	s71 = ubo(15);
	// 56: v_rcp_f32_e32 v17, v14
	if (ex) { v17 = U((1.0 / flush(F(v14)))); }
	// 57: v_fma_mix_f32 v14, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v14 = U(r0); }
	// 59: v_rcp_f32_e32 v39, vcc_lo
	if (ex) { v39 = U((1.0 / flush(F(s106)))); }
	// 60: s_load_dword vcc_lo, s[56:57], 0x78
	s106 = ubo(16);
	m0 = ex && (F(s71) >= F(0x00000000u)); // 61: v_cmp_ge_f32_sdwa s[0:1], s71, 0 src0_sel:DWORD src1_sel:DWORD
	// 63: v_rcp_f32_e32 v42, vcc_lo
	if (ex) { v42 = U((1.0 / flush(F(s106)))); }
	// 64: v_fma_mix_f32 v9, v0, v14, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v8)); v9 = U(r0); }
	// 65: v_fma_mix_f32 v23, v0, v15, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v5 >> 16u))); v23 = U(r0); }
	if (ex) v15 = imov(3, 3, 1); // 66: v_interp_mov_f32_e32 v15, p20, attr3.w
	// 67: s_load_dword vcc_lo, s[56:57], 0x1cc
	s106 = ubo(17);
	// 68: v_rcp_f32_e32 v18, v10
	if (ex) { v18 = U((1.0 / flush(F(v10)))); }
	if (ex) v10 = imov(3, 0, 2); // 69: v_interp_mov_f32_e32 v10, p0, attr3.x
	// 70: v_rcp_f32_e32 v43, v7
	if (ex) { v43 = U((1.0 / flush(F(v7)))); }
	// 71: v_fma_mix_f32 v16, 1.0, v15, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v8))); v16 = U(r0); }
	// 72: v_fma_mix_f32 v8, 1.0, v15, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v8 >> 16u)))); v8 = U(r0); }
	if (ex) v15 = imov(3, 2, 0); // 73: v_interp_mov_f32_e32 v15, p10, attr3.z
	// 74: v_fma_mix_f32 v7, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v7 = U(r0); }
	// 75: v_fma_mix_f32 v14, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v14 = U(r0); }
	// 76: v_mac_f32_e32 v9, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	if (ex) v16 = imov(3, 0, 0); // 77: v_interp_mov_f32_e32 v16, p10, attr3.x
	// 78: v_mac_f32_e32 v19, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 80: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 81: v_mac_f32_e32 v23, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	m106 = ex && !(F(s72) <= F(s68)); // 82: v_cmp_nle_f32_sdwa vcc, s72, s68 src0_sel:DWORD src1_sel:DWORD
	// 83: v_fma_mix_f32 v22, 1.0, v16, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v10 >> 16u)))); v22 = U(r0); }
	// 84: image_sample v40, [v9, v19], s[12:19], s[40:43] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v9), F(v19))); if (ex) { v40 = U(r[1]); } }
	if (ex) v9 = imov(3, 2, 2); // 85: v_interp_mov_f32_e32 v9, p0, attr3.z
	// 86: v_fma_mix_f32 v19, 1.0, v16, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v10))); v19 = U(r0); }
	// 87: v_mul_f32_sdwa v16, s66, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s66), F(v8)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	if (ex) v8 = imov(3, 1, 0); // 88: v_interp_mov_f32_e32 v8, p10, attr3.y
	// 89: v_fma_mix_f32 v24, v0, v22, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v10 >> 16u))); v24 = U(r0); }
	// 90: v_fma_mix_f32 v6, 1.0, v15, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v9))); v6 = U(r0); }
	// 91: v_fma_mix_f32 v19, v0, v19, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v10)); v19 = U(r0); }
	if (ex) v10 = imov(3, 2, 1); // 92: v_interp_mov_f32_e32 v10, p20, attr3.z
	// 93: v_mul_f32_e32 v35, s67, v16
	if (ex) { float r0 = esc_fmul(F(s67), F(v16)); v35 = U(r0); }
	// 94: v_fma_mix_f32 v16, 1.0, v15, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	if (ex) v15 = imov(3, 1, 1); // 95: v_interp_mov_f32_e32 v15, p20, attr3.y
	// 96: v_fma_mix_f32 v26, v0, v6, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v9)); v26 = U(r0); }
	// 97: v_mad_f32 v22, v1, v7, v19
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v19); v22 = U(r1); }
	// 98: image_sample v[4:7], v[20:21], s[4:11], s[52:55] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 99: v_fma_mix_f32 v19, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v19 = U(r0); }
	// 100: v_mac_f32_e32 v24, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 101: v_fma_mix_f32 v14, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	if (ex) v10 = imov(2, 0, 2); // 102: v_interp_mov_f32_e32 v10, p0, attr2.x
	m4 = ex && !(F(v35) <= F(s68)); // 103: v_cmp_nle_f32_sdwa s[4:5], v35, s68 src0_sel:DWORD src1_sel:DWORD
	// 104: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 105: v_fma_mix_f32 v25, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v25 = U(r0); }
	if (ex) v16 = imov(3, 1, 2); // 106: v_interp_mov_f32_e32 v16, p0, attr3.y
	// 107: v_cvt_f32_i32_e32 v36, v10
	if (ex) { v36 = U(float(int(v10))); }
	m6 = ex && (F(s72) > F(s68)); // 108: v_cmp_gt_f32_sdwa s[6:7], s72, s68 src0_sel:DWORD src1_sel:DWORD
	// 109: v_mul_f32_e32 v19, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v19 = U(r0); }
	// 111: v_mad_f32 v49, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 112: v_fma_mix_f32 v9, 1.0, v15, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v16))); v9 = U(r0); }
	// 113: v_fma_mix_f32 v27, 1.0, v8, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v16 >> 16u)))); v27 = U(r0); }
	// 114: v_fma_mix_f32 v28, 1.0, v8, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v16))); v28 = U(r0); }
	// 115: v_fma_mix_f32 v8, 1.0, v15, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v16 >> 16u)))); v8 = U(r0); }
	// 116: v_mad_f32 v51, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 117: v_cndmask_b32_sdwa v46, 0, s72, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v46 = (m106 ? s72 : 0x00000000u); }
	// 118: v_fma_mix_f32 v27, v0, v27, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v16 >> 16u))); v27 = U(r0); }
	// 119: v_fma_mix_f32 v30, v0, v28, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v16)); v30 = U(r0); }
	m106 = ex && !(F(s69) <= F(s68)); // 120: v_cmp_nle_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 121: v_mad_f32 v12, v1, v14, v25
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v25); v12 = U(r1); }
	// 122: image_sample v[14:16], v[20:21], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v20), F(v21))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 123: v_mac_f32_e32 v27, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 124: v_mac_f32_e32 v30, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 125: image_sample v[8:10], v[20:21], s[44:51], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[3]); } }
	// 126: v_cndmask_b32_e64 v25, 0, v35, s[4:5]
	if (ex) { v25 = (m4 ? v35 : 0x00000000u); }
	// 127: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 128: v_mul_f32_e32 v28, v23, v27
	if (ex) { float r0 = esc_fmul(F(v23), F(v27)); v28 = U(r0); }
	// 129: v_mul_f32_e32 v31, v24, v30
	if (ex) { float r0 = esc_fmul(F(v24), F(v30)); v31 = U(r0); }
	// 130: v_mac_f32_e64 v19, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 131: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 132: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 133: v_mac_f32_e64 v28, -v22, v30
	if (ex) { precise float r0 = (-F(v22)) * F(v30); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 134: v_mac_f32_e64 v31, -v23, v26
	if (ex) { precise float r0 = (-F(v23)) * F(v26); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 135: v_mul_f32_e32 v29, v36, v19
	if (ex) { float r0 = esc_fmul(F(v36), F(v19)); v29 = U(r0); }
	// 136: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 137: v_mul_f32_e32 v28, v36, v28
	if (ex) { float r0 = esc_fmul(F(v36), F(v28)); v28 = U(r0); }
	// 138: v_mul_f32_e32 v31, v36, v31
	if (ex) { float r0 = esc_fmul(F(v36), F(v31)); v31 = U(r0); }
	// 139: v_cndmask_b32_sdwa v36, 0, s69, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v36 = (m106 ? s69 : 0x00000000u); }
	m106 = m6; // 140: s_mov_b64 vcc, s[6:7]
	// 142: v_mad_f32 v6, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 143: v_mad_f32 v5, 2.0, s63, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 144: v_mad_f32 v7, 2.0, s65, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s65); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 145: v_mad_f32 v4, 2.0, s70, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s70); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 146: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 147: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 148: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 149: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 150: v_mul_f32_sdwa v6, v37, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 151: v_mul_f32_sdwa v37, v38, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v5)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 152: v_mul_f32_sdwa v7, v39, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v39), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 153: v_mul_f32_e32 v5, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v5 = U(r0); }
	// 154: v_mul_f32_sdwa v4, v42, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v42), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 155: v_add_f32_e32 v6, s2, v6
	if (ex) { float r0 = esc_fadd(F(s2), F(v6)); v6 = U(r0); }
	// 156: v_add_f32_e32 v11, s62, v37
	if (ex) { float r0 = esc_fadd(F(s62), F(v37)); v11 = U(r0); }
	// 157: v_add_f32_e32 v37, s64, v7
	if (ex) { float r0 = esc_fadd(F(s64), F(v7)); v37 = U(r0); }
	// 158: v_mac_f32_e32 v5, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 159: v_add_f32_sdwa v38, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 160: v_add_f32_sdwa v7, -1.0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 161: v_add_f32_sdwa v6, -1.0, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v37)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 162: v_mul_f32_e32 v39, v17, v38
	if (ex) { float r0 = esc_fmul(F(v17), F(v38)); v39 = U(r0); }
	// 163: v_mul_f32_e32 v11, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v11 = U(r0); }
	// 164: v_cndmask_b32_e64 v7, v40, s71, s[0:1]
	if (ex) { v7 = (m0 ? s71 : v40); }
	// 165: v_mul_f32_e32 v38, v43, v6
	if (ex) { float r0 = esc_fmul(F(v43), F(v6)); v38 = U(r0); }
	// 166: v_sub_f32_e32 v6, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v6 = U(r0); }
	m2 = ex && !(F(v39) <= F(s68)); // 167: v_cmp_nle_f32_sdwa s[2:3], v39, s68 src0_sel:DWORD src1_sel:DWORD
	m4 = ex && !(F(v11) <= F(s68)); // 168: v_cmp_nle_f32_sdwa s[4:5], v11, s68 src0_sel:DWORD src1_sel:DWORD
	// 169: v_mul_f32_e32 v4, v7, v4
	if (ex) { float r0 = esc_fmul(F(v7), F(v4)); v4 = U(r0); }
	m0 = ex && !(F(v38) <= F(s68)); // 170: v_cmp_nle_f32_sdwa s[0:1], v38, s68 src0_sel:DWORD src1_sel:DWORD
	// 171: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 172: v_cndmask_b32_e64 v40, 0, v39, s[2:3]
	if (ex) { v40 = (m2 ? v39 : 0x00000000u); }
	// 173: v_cndmask_b32_e64 v7, 0, v11, s[4:5]
	if (ex) { v7 = (m4 ? v11 : 0x00000000u); }
	m2 = ex && !(F(v4) <= F(s68)); // 174: v_cmp_nle_f32_sdwa s[2:3], v4, s68 src0_sel:DWORD src1_sel:DWORD
	// 175: v_cndmask_b32_e64 v37, 0, v38, s[0:1]
	if (ex) { v37 = (m0 ? v38 : 0x00000000u); }
	// 176: v_sqrt_f32_e32 v43, v6
	if (ex) { v43 = U(sqrt(flush(F(v6)))); }
	// 177: v_cndmask_b32_e64 v42, 0, v4, s[2:3]
	if (ex) { v42 = (m2 ? v4 : 0x00000000u); }
	bool c177 = m106; // 178: s_cbranch_vccz 15 (uniforme: vcc de dos escalares)
	if (c177) {
		// 181: image_sample v[17:19], v[20:21], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); v19 = U(r[2]); } }
		// 183: v_mad_f32 v44, 2.0, v17, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
		// 184: v_mad_f32 v45, 2.0, v18, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
		// 185: v_mul_f32_e32 v6, v44, v44
		if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v6 = U(r0); }
		// 186: v_mac_f32_e32 v6, v45, v45
		if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 187: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 188: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 189: v_sqrt_f32_e32 v47, v6
		if (ex) { v47 = U(sqrt(flush(F(v6)))); }
	}
	// 190: v_sub_f32_e32 v17, v44, v49
	if (ex) { float r0 = esc_fsub(F(v44), F(v49)); v17 = U(r0); }
	// 191: v_sub_f32_e32 v18, v45, v51
	if (ex) { float r0 = esc_fsub(F(v45), F(v51)); v18 = U(r0); }
	// 192: v_sub_f32_e32 v45, v47, v43
	if (ex) { float r0 = esc_fsub(F(v47), F(v43)); v45 = U(r0); }
	// 193: v_sub_f32_e32 v19, v19, v13
	if (ex) { float r0 = esc_fsub(F(v19), F(v13)); v19 = U(r0); }
	// 194: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 195: v_mac_f32_e32 v49, v17, v46
	if (ex) { precise float r0 = F(v17) * F(v46); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 196: v_mac_f32_e32 v51, v18, v46
	if (ex) { precise float r0 = F(v18) * F(v46); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 197: v_mac_f32_e32 v43, v45, v46
	if (ex) { precise float r0 = F(v45) * F(v46); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 198: v_mov_b32_e32 v18, 0x3f4ccccd
	if (ex) { v18 = 0x3f4ccccdu; }
	// 199: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 200: v_mul_f32_e32 v44, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v44 = U(r0); }
	// 201: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 202: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 203: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 204: v_mac_f32_e32 v13, v19, v46
	if (ex) { precise float r0 = F(v19) * F(v46); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 205: v_mac_f32_e32 v44, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 206: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 207: v_mov_b32_e32 v19, 1.0
	if (ex) { v19 = 0x3f800000u; }
	m12 = ex; // 208: s_mov_b64 s[12:13], exec
	// 209: v_mac_f32_e32 v44, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 210: v_rsq_f32_e32 v48, v44
	if (ex) { v48 = U(inversesqrt(flush(F(v44)))); }
	// 211: v_mul_f32_e32 v50, v48, v49
	if (ex) { float r0 = esc_fmul(F(v48), F(v49)); v50 = U(r0); }
	// 212: v_mul_f32_e32 v51, v48, v51
	if (ex) { float r0 = esc_fmul(F(v48), F(v51)); v51 = U(r0); }
	// 213: v_mul_f32_e32 v45, v48, v43
	if (ex) { float r0 = esc_fmul(F(v48), F(v43)); v45 = U(r0); }
	ex = ex && (F(s68) < F(v4)); // 214: v_cmpx_lt_f32_e32 s68, v4
	// 216: s_load_dwordx4 s[8:11], s[56:57], 0x60
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	// 217: s_load_dword vcc_lo, s[56:57], 0x7c
	s106 = ubo(21);
	// 220: image_sample v[4:6], v[20:21], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 221: v_mov_b32_e32 v18, vcc_lo
	if (ex) { v18 = s106; }
	// 222: v_mov_b32_e32 v19, s8
	if (ex) { v19 = s8; }
	// 223: v_mov_b32_e32 v41, s9
	if (ex) { v41 = s9; }
	// 224: v_mov_b32_e32 v17, s10
	if (ex) { v17 = s10; }
	// 226: v_mad_f32 v46, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 227: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 228: v_mul_f32_e32 v4, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v4 = U(r0); }
	// 229: v_mac_f32_e32 v4, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 230: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 231: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 232: v_sqrt_f32_e32 v47, v4
	if (ex) { v47 = U(sqrt(flush(F(v4)))); }
	ex = m12; // 233: s_mov_b64 exec, s[12:13]
	// 234: v_sub_f32_e32 v48, v46, v50
	if (ex) { float r0 = esc_fsub(F(v46), F(v50)); v48 = U(r0); }
	// 235: v_sub_f32_e32 v49, v5, v51
	if (ex) { float r0 = esc_fsub(F(v5), F(v51)); v49 = U(r0); }
	// 236: v_sub_f32_e32 v47, v47, v45
	if (ex) { float r0 = esc_fsub(F(v47), F(v45)); v47 = U(r0); }
	// 238: v_sub_f32_e32 v4, v19, v14
	if (ex) { float r0 = esc_fsub(F(v19), F(v14)); v4 = U(r0); }
	// 239: v_sub_f32_e32 v46, v41, v15
	if (ex) { float r0 = esc_fsub(F(v41), F(v15)); v46 = U(r0); }
	// 240: v_mac_f32_e32 v50, v48, v42
	if (ex) { precise float r0 = F(v48) * F(v42); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 241: v_mac_f32_e32 v51, v49, v42
	if (ex) { precise float r0 = F(v49) * F(v42); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 242: v_mac_f32_e32 v45, v47, v42
	if (ex) { precise float r0 = F(v47) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 244: v_sub_f32_e32 v18, v18, v8
	if (ex) { float r0 = esc_fsub(F(v18), F(v8)); v18 = U(r0); }
	// 245: v_mad_f32 v48, v42, v46, v15
	if (ex) { precise float r0 = F(v42) * F(v46); precise float r1 = r0 + F(v15); v48 = U(r1); }
	// 246: v_mul_f32_e32 v43, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v43 = U(r0); }
	// 247: v_sub_f32_e32 v15, v17, v16
	if (ex) { float r0 = esc_fsub(F(v17), F(v16)); v15 = U(r0); }
	// 248: v_sub_f32_e32 v17, v6, v13
	if (ex) { float r0 = esc_fsub(F(v6), F(v13)); v17 = U(r0); }
	// 249: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 250: v_mac_f32_e32 v14, v4, v42
	if (ex) { precise float r0 = F(v4) * F(v42); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 251: v_mad_f32 v4, v51, v51, v43
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v43); v4 = U(r1); }
	// 252: v_mad_f32 v15, v42, v15, v16
	if (ex) { precise float r0 = F(v42) * F(v15); precise float r1 = r0 + F(v16); v15 = U(r1); }
	// 253: v_mad_f32 v49, v42, v17, v13
	if (ex) { precise float r0 = F(v42) * F(v17); precise float r1 = r0 + F(v13); v49 = U(r1); }
	// 254: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 255: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 256: v_mac_f32_e32 v4, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 257: v_mac_f32_e32 v8, v18, v42
	if (ex) { precise float r0 = F(v18) * F(v42); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 258: v_mad_f32 v18, -v10, v42, v10
	if (ex) { precise float r0 = (-F(v10)) * F(v42); precise float r1 = r0 + F(v10); v18 = U(r1); }
	// 259: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 260: v_rsq_f32_e32 v10, v4
	if (ex) { v10 = U(inversesqrt(flush(F(v4)))); }
	// 261: v_mul_f32_e32 v46, v10, v50
	if (ex) { float r0 = esc_fmul(F(v10), F(v50)); v46 = U(r0); }
	// 262: v_mul_f32_e32 v47, v10, v51
	if (ex) { float r0 = esc_fmul(F(v10), F(v51)); v47 = U(r0); }
	// 263: v_mul_f32_e32 v10, v10, v45
	if (ex) { float r0 = esc_fmul(F(v10), F(v45)); v10 = U(r0); }
	ex = ex && (F(s68) < F(v39)); // 264: v_cmpx_lt_f32_e32 s68, v39
	// 266: s_load_dword vcc_lo, s[56:57], 0xbc
	s106 = ubo(22);
	// 267: s_load_dwordx4 s[0:3], s[56:57], 0xa0
	s0 = ubo(23);
	s1 = ubo(24);
	s2 = ubo(25);
	// 269: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	// 270: v_mov_b32_e32 v44, s0
	if (ex) { v44 = s0; }
	// 271: v_mov_b32_e32 v43, s1
	if (ex) { v43 = s1; }
	// 272: v_mov_b32_e32 v42, s2
	if (ex) { v42 = s2; }
	ex = m12; // 273: s_mov_b64 exec, s[12:13]
	m106 = m12; // 274: s_mov_b64 vcc, s[12:13]
	// 275: v_sub_f32_e32 v19, v44, v14
	if (ex) { float r0 = esc_fsub(F(v44), F(v14)); v19 = U(r0); }
	// 276: v_sub_f32_e32 v39, v43, v48
	if (ex) { float r0 = esc_fsub(F(v43), F(v48)); v39 = U(r0); }
	// 277: v_sub_f32_e32 v41, v42, v15
	if (ex) { float r0 = esc_fsub(F(v42), F(v15)); v41 = U(r0); }
	// 278: v_sub_f32_e32 v42, v13, v8
	if (ex) { float r0 = esc_fsub(F(v13), F(v8)); v42 = U(r0); }
	// 279: v_mad_f32 v16, -v18, v40, v18
	if (ex) { precise float r0 = (-F(v18)) * F(v40); precise float r1 = r0 + F(v18); v16 = U(r1); }
	// 280: v_mad_f32 v4, v40, v19, v14
	if (ex) { precise float r0 = F(v40) * F(v19); precise float r1 = r0 + F(v14); v4 = U(r1); }
	// 281: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 282: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 283: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 284: v_mac_f32_e32 v48, v39, v40
	if (ex) { precise float r0 = F(v39) * F(v40); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 285: v_mac_f32_e32 v15, v41, v40
	if (ex) { precise float r0 = F(v41) * F(v40); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 286: v_mad_f32 v40, v40, v42, v8
	if (ex) { precise float r0 = F(v40) * F(v42); precise float r1 = r0 + F(v8); v40 = U(r1); }
	ex = ex && (F(s68) < F(v11)); // 287: v_cmpx_lt_f32_e32 s68, v11
	// 289: s_load_dwordx4 s[0:3], s[56:57], 0xe0
	s0 = ubo(26);
	s1 = ubo(27);
	s2 = ubo(28);
	// 291: v_mov_b32_e32 v18, s0
	if (ex) { v18 = s0; }
	// 292: v_mov_b32_e32 v19, s1
	if (ex) { v19 = s1; }
	// 293: v_mov_b32_e32 v14, s2
	if (ex) { v14 = s2; }
	ex = m106; // 294: s_mov_b64 exec, vcc
	// 295: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(29);
	// 296: v_sub_f32_e32 v18, v18, v4
	if (ex) { float r0 = esc_fsub(F(v18), F(v4)); v18 = U(r0); }
	// 297: v_sub_f32_e32 v19, v19, v48
	if (ex) { float r0 = esc_fsub(F(v19), F(v48)); v19 = U(r0); }
	// 298: v_sub_f32_e32 v14, v14, v15
	if (ex) { float r0 = esc_fsub(F(v14), F(v15)); v14 = U(r0); }
	// 299: v_sub_f32_e32 v11, 0x3f4ccccd, v40
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v40)); v11 = U(r0); }
	m106 = ex && (F(s69) > F(s68)); // 300: v_cmp_gt_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 301: v_mad_f32 v42, v7, v18, v4
	if (ex) { precise float r0 = F(v7) * F(v18); precise float r1 = r0 + F(v4); v42 = U(r1); }
	// 302: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 303: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 304: v_mac_f32_e32 v48, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 305: v_mac_f32_e32 v15, v14, v7
	if (ex) { precise float r0 = F(v14) * F(v7); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 306: v_mac_f32_e32 v40, v11, v7
	if (ex) { precise float r0 = F(v11) * F(v7); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 307: v_mac_f32_e64 v16, v7, -v16
	if (ex) { precise float r0 = F(v7) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 308: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 309: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(30);
	bool c309 = m106; // 310: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c309) {
		// 311: s_load_dwordx2 vcc, s[56:57], 0x128
		s106 = ubo(31);
		s107 = ubo(32);
		// 313: s_load_dword s18, s[56:57], 0x120
		s18 = ubo(33);
		// 315: v_mad_f32 v7, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v7 = U(r1); }
		// 316: v_mad_f32 v8, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v8 = U(r1); }
		// 317: image_sample v[4:6], v[20:21], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 318: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 319: image_sample v7, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 321: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 323: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 324: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 325: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 326: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 327: v_mul_f32_e32 v43, v7, v36
	if (ex) { float r0 = esc_fmul(F(v7), F(v36)); v43 = U(r0); }
	// 328: v_mul_f32_e32 v44, v5, v36
	if (ex) { float r0 = esc_fmul(F(v5), F(v36)); v44 = U(r0); }
	// 329: v_mul_f32_e32 v45, v4, v36
	if (ex) { float r0 = esc_fmul(F(v4), F(v36)); v45 = U(r0); }
	// 330: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 331: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 332: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 333: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 334: s_mov_b64 s[4:5], exec
	ex = ex && (F(s68) < F(v38)); // 335: v_cmpx_lt_f32_e32 s68, v38
	// 337: s_load_dword vcc_lo, s[56:57], 0x15c
	s106 = ubo(34);
	// 338: s_load_dwordx4 s[0:3], s[56:57], 0x140
	s0 = ubo(35);
	s1 = ubo(36);
	s2 = ubo(37);
	// 340: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 341: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 342: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 343: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 344: s_mov_b64 exec, s[4:5]
	s9 = 0x3f800000u; // 345: s_mov_b32 s9, 1.0
	// 346: v_mac_f32_e64 v46, v37, -v46
	if (ex) { precise float r0 = F(v37) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 347: v_add_f32_e32 v11, v37, v10
	if (ex) { float r0 = esc_fadd(F(v37), F(v10)); v11 = U(r0); }
	// 348: v_mac_f32_e64 v47, v37, -v47
	if (ex) { precise float r0 = F(v37) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 349: v_sub_f32_e32 v6, v6, v42
	if (ex) { float r0 = esc_fsub(F(v6), F(v42)); v6 = U(r0); }
	// 350: v_sub_f32_e32 v7, v7, v48
	if (ex) { float r0 = esc_fsub(F(v7), F(v48)); v7 = U(r0); }
	// 351: v_mul_f32_e32 v13, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v13 = U(r0); }
	// 352: v_mac_f32_e64 v11, v37, -v10
	if (ex) { precise float r0 = F(v37) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 353: v_sub_f32_e32 v5, v5, v15
	if (ex) { float r0 = esc_fsub(F(v5), F(v15)); v5 = U(r0); }
	// 354: v_sub_f32_e32 v4, v4, v40
	if (ex) { float r0 = esc_fsub(F(v4), F(v40)); v4 = U(r0); }
	m106 = ex && (F(s68) < F(v35)); // 355: v_cmp_lt_f32_e32 vcc, s68, v35
	// 356: v_mac_f32_e32 v13, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 357: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 358: v_mac_f32_e32 v42, v6, v37
	if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 359: v_mac_f32_e32 v48, v7, v37
	if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 360: v_mac_f32_e32 v15, v5, v37
	if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 361: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 362: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 363: v_mac_f32_e32 v40, v4, v37
	if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 364: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 365: v_mac_f32_e64 v16, v37, -v16
	if (ex) { precise float r0 = F(v37) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 366: v_rsq_f32_e32 v18, v13
	if (ex) { v18 = U(inversesqrt(flush(F(v13)))); }
	// 367: v_mac_f32_e64 v49, v37, -v49
	if (ex) { precise float r0 = F(v37) * (-F(v49)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 368: v_mul_f32_e32 v19, v18, v46
	if (ex) { float r0 = esc_fmul(F(v18), F(v46)); v19 = U(r0); }
	// 369: v_mul_f32_e32 v17, v18, v11
	if (ex) { float r0 = esc_fmul(F(v18), F(v11)); v17 = U(r0); }
	// 370: v_mul_f32_e32 v18, v18, v47
	if (ex) { float r0 = esc_fmul(F(v18), F(v47)); v18 = U(r0); }
	bool c370 = subgroupAny(m106); // 371: s_cbranch_vccz 139 (por carril: de la ola, como el emulador)
	if (c370) {
		if (ex) v35 = imov(1, 1, 2); // 372: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 373: s_load_dwordx2 vcc, s[56:57], 0x1d0
		s106 = ubo(38);
		s107 = ubo(39);
		// 375: s_load_dword s8, s[60:61], 0x2d8
		s8 = ubo(40);
		// 376: s_load_dwordx2 s[10:11], s[56:57], 0x1b0
		s10 = ubo(41);
		s11 = ubo(42);
		// 377: s_load_dwordx2 s[12:13], s[56:57], 0x1a0
		s12 = ubo(43);
		s13 = ubo(44);
		// 378: s_load_dwordx4 s[20:23], s[56:57], 0x190
		s20 = ubo(45);
		s21 = ubo(46);
		s22 = ubo(47);
		// 379: s_load_dword s9, s[56:57], 0x1c0
		s9 = ubo(48);
		// 381: v_mad_f32 v4, s17, vcc_lo, v20
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v20); v4 = U(r1); }
		// 382: v_mad_f32 v5, s17, vcc_hi, v21
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v21); v5 = U(r1); }
		// 383: v_fma_mix_f32 v20, 1.0, v34, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v32))); v20 = U(r0); }
		if (ex) v21 = imov(1, 1, 0); // 384: v_interp_mov_f32_e32 v21, p10, attr1.y
		if (ex) v34 = imov(1, 1, 1); // 385: v_interp_mov_f32_e32 v34, p20, attr1.y
		// 386: s_load_dwordx2 vcc, s[60:61], 0x2d0
		s106 = ubo(49);
		s107 = ubo(50);
		// 387: image_sample v[4:5], v[4:5], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 388: v_fma_mix_f32 v20, v0, v20, v32 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v32)); v20 = U(r0); }
		// 389: v_fma_mix_f32 v32, 1.0, v33, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v32 = U(r0); }
		// 390: v_fma_mix_f32 v36, 1.0, v21, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v35))); v36 = U(r0); }
		// 391: v_fma_mix_f32 v37, 1.0, v21, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v35 >> 16u)))); v37 = U(r0); }
		// 392: v_fma_mix_f32 v21, 1.0, v34, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v35))); v21 = U(r0); }
		// 393: v_fma_mix_f32 v34, 1.0, v34, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v35 >> 16u)))); v34 = U(r0); }
		// 394: v_mac_f32_e32 v20, v32, v1
		if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
		// 395: v_fma_mix_f32 v11, v0, v36, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v35)); v11 = U(r0); }
		// 396: v_fma_mix_f32 v13, v0, v37, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v35 >> 16u))); v13 = U(r0); }
		// 397: v_mul_f32_e32 v37, s10, v17
		if (ex) { float r0 = esc_fmul(F(s10), F(v17)); v37 = U(r0); }
		// 398: v_add_f32_e32 v20, s8, v20
		if (ex) { float r0 = esc_fadd(F(s8), F(v20)); v20 = U(r0); }
		// 399: v_mac_f32_e32 v11, v21, v1
		if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 400: v_mac_f32_e32 v13, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 401: v_sub_f32_e32 v38, s8, v20
		if (ex) { float r0 = esc_fsub(F(s8), F(v20)); v38 = U(r0); }
		// 403: v_add_f32_e32 v21, vcc_lo, v11
		if (ex) { float r0 = esc_fadd(F(s106), F(v11)); v21 = U(r0); }
		// 404: v_add_f32_e32 v32, vcc_hi, v13
		if (ex) { float r0 = esc_fadd(F(s107), F(v13)); v32 = U(r0); }
		// 405: v_mul_f32_sdwa v20, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v20 = U(r0); }
		// 406: v_sub_f32_e32 v34, vcc_lo, v21
		if (ex) { float r0 = esc_fsub(F(s106), F(v21)); v34 = U(r0); }
		// 407: v_sub_f32_e32 v35, vcc_hi, v32
		if (ex) { float r0 = esc_fsub(F(s107), F(v32)); v35 = U(r0); }
		// 408: s_load_dword vcc_lo, s[56:57], 0x1a8
		s106 = ubo(51);
		// 409: v_mul_f32_sdwa v32, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v32 = U(r0); }
		// 411: v_sub_f32_sdwa v33, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v33 = U(r0); }
		// 412: v_mul_f32_e32 v36, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v36 = U(r0); }
		// 413: v_mul_f32_sdwa v21, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v21 = U(r0); }
		// 414: v_rcp_f32_e32 v33, v33
		if (ex) { v33 = U((1.0 / flush(F(v33)))); }
		// 415: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 416: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 417: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 418: v_mul_f32_e32 v36, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v36 = U(r0); }
		// 419: v_mul_f32_e32 v34, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v34 = U(r0); }
		// 420: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 422: v_mad_f32 v38, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 423: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 424: v_mul_f32_e32 v4, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v4 = U(r0); }
		// 425: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 426: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 427: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 428: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 429: v_mul_f32_e32 v11, v4, v19
		if (ex) { float r0 = esc_fmul(F(v4), F(v19)); v11 = U(r0); }
		// 430: v_mul_f32_e32 v13, v4, v18
		if (ex) { float r0 = esc_fmul(F(v4), F(v18)); v13 = U(r0); }
		// 431: v_madak_f32 v4, v4, v17, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 432: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 433: v_mac_f32_e32 v13, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 434: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 435: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 436: v_mac_f32_e32 v37, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 437: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 438: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 439: v_mad_f32 v4, v4, v37, -1.0
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 440: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 441: v_mul_f32_e32 v5, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v5 = U(r0); }
		// 442: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 443: v_mul_f32_e32 v39, v30, v37
		if (ex) { float r0 = esc_fmul(F(v30), F(v37)); v39 = U(r0); }
		// 444: v_mul_f32_e32 v38, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v38 = U(r0); }
		// 445: v_mul_f32_e32 v11, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v11 = U(r0); }
		// 446: v_mad_f32 v13, v29, v5, v39
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 447: v_mad_f32 v14, v31, v5, v38
		if (ex) { precise float r0 = F(v31) * F(v5); precise float r1 = r0 + F(v38); v14 = U(r1); }
		// 448: v_mac_f32_e32 v11, v5, v28
		if (ex) { precise float r0 = F(v5) * F(v28); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 449: v_mac_f32_e32 v13, v4, v23
		if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 450: v_mac_f32_e32 v14, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 451: v_mac_f32_e32 v11, v4, v24
		if (ex) { precise float r0 = F(v4) * F(v24); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 452: v_mul_f32_e32 v4, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v4 = U(r0); }
		// 453: v_mul_f32_e32 v5, v13, v36
		if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v5 = U(r0); }
		// 454: v_mac_f32_e32 v4, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 455: v_mac_f32_e32 v5, v34, v14
		if (ex) { precise float r0 = F(v34) * F(v14); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 456: v_mad_f32 v34, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v34 = U(r1); }
		// 457: v_mad_f32 v4, v11, v35, v5
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 458: v_rsq_f32_e32 v5, v34
		if (ex) { v5 = U(inversesqrt(flush(F(v34)))); }
		// 459: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 460: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 461: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 462: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 463: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 464: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 465: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 466: v_mul_f32_sdwa v5, v33, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 467: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 468: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 469: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 470: v_mul_f32_e32 v4, v32, v5
		if (ex) { float r0 = esc_fmul(F(v32), F(v5)); v4 = U(r0); }
		// 471: v_mul_f32_e32 v35, v21, v5
		if (ex) { float r0 = esc_fmul(F(v21), F(v5)); v35 = U(r0); }
		// 472: v_mul_f32_e32 v5, v20, v5
		if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v5 = U(r0); }
	}
	// 473: v_mul_f32_e32 v30, v30, v19
	if (ex) { float r0 = esc_fmul(F(v30), F(v19)); v30 = U(r0); }
	// 474: v_mul_f32_e32 v27, v27, v19
	if (ex) { float r0 = esc_fmul(F(v27), F(v19)); v27 = U(r0); }
	// 475: v_mul_f32_e32 v26, v26, v19
	if (ex) { float r0 = esc_fmul(F(v26), F(v19)); v26 = U(r0); }
	// 476: v_interp_p1_f32_e32 v21, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 477: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 478: v_mac_f32_e32 v30, v18, v29
	if (ex) { precise float r0 = F(v18) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 479: v_mac_f32_e32 v27, v18, v31
	if (ex) { precise float r0 = F(v18) * F(v31); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 480: v_mac_f32_e32 v26, v18, v28
	if (ex) { precise float r0 = F(v18) * F(v28); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v21 = iattr(0, 2); // 481: v_interp_p2_f32_e32 v21, v1, attr0.z
	// 482: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 483: v_mac_f32_e32 v30, v17, v23
	if (ex) { precise float r0 = F(v17) * F(v23); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 484: v_mac_f32_e32 v27, v17, v22
	if (ex) { precise float r0 = F(v17) * F(v22); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 485: v_mad_f32 v17, v24, v17, v26
	if (ex) { precise float r0 = F(v24) * F(v17); precise float r1 = r0 + F(v26); v17 = U(r1); }
	// 486: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	if (ex) v20 = iattr(0, 1); // 487: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 488: v_mul_f32_e32 v26, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v26 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 489: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 490: v_mad_f32 v1, v9, s9, -v9
	if (ex) { precise float r0 = F(v9) * F(s9); precise float r1 = r0 + (-F(v9)); v1 = U(r1); }
	// 491: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(52);
	// 492: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	// 493: v_mad_f32 v18, v27, v27, v26
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v26); v18 = U(r1); }
	// 494: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 495: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(53);
	s1 = ubo(54);
	// 496: v_mac_f32_e32 v9, v1, v25
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 497: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 498: v_mac_f32_e32 v18, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 499: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 500: v_mac_f32_e32 v43, v25, v4
	if (ex) { precise float r0 = F(v25) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 501: v_mac_f32_e32 v44, v25, v35
	if (ex) { precise float r0 = F(v25) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 503: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 504: v_rsq_f32_e32 v13, v18
	if (ex) { v13 = U(inversesqrt(flush(F(v18)))); }
	// 505: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 506: v_mac_f32_e32 v45, v25, v5
	if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 507: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 508: s_mov_b64 s[2:3], exec
	// 509: v_mul_f32_e32 v14, v13, v30
	if (ex) { float r0 = esc_fmul(F(v13), F(v30)); v14 = U(r0); }
	// 510: v_mul_f32_e32 v19, v13, v17
	if (ex) { float r0 = esc_fmul(F(v13), F(v17)); v19 = U(r0); }
	// 511: v_mul_f32_e32 v11, v13, v27
	if (ex) { float r0 = esc_fmul(F(v13), F(v27)); v11 = U(r0); }
	// 512: v_mad_f32 v2, |v13|, |v27|, |v14|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v27)); precise float r1 = r0 + abs(F(v14)); v2 = U(r1); }
	// 513: v_mac_f32_e64 v2, |v17|, |v13|
	if (ex) { precise float r0 = abs(F(v17)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 514: v_rcp_f32_e32 v13, v2
	if (ex) { v13 = U((1.0 / flush(F(v2)))); }
	// 515: v_mul_f32_e32 v17, v13, v19
	if (ex) { float r0 = esc_fmul(F(v13), F(v19)); v17 = U(r0); }
	// 516: v_mul_f32_e32 v14, v13, v14
	if (ex) { float r0 = esc_fmul(F(v13), F(v14)); v14 = U(r0); }
	// 517: v_mul_f32_e32 v13, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v13 = U(r0); }
	// 518: v_mov_b32_e32 v11, v14
	if (ex) { v11 = v14; }
	ex = ex && !(F(v17) >= F(0x00000000u)); // 519: v_cmpx_nge_f32_sdwa v17, 0 src0_sel:DWORD src1_sel:DWORD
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
	// 529: v_max_f32_sdwa v17, 0, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v12)), 0.0, 1.0); v17 = U(cl); }
	// 530: v_fma_f32 v13, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 531: v_log_f32_sdwa v14, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v15))))); }
	// 532: v_max_f32_sdwa v15, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v15 = U(cl); }
	// 533: v_log_f32_sdwa v12, |v48| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v48))))); }
	// 534: v_mad_f32 v16, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 535: v_mad_f32 v13, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 536: v_mul_f32_e32 v14, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v14 = U(r0); }
	// 537: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 538: v_mad_f32 v11, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 539: v_cvt_u32_f32_e32 v17, v16
	if (ex) { v17 = cvt_u32(F(v16)); }
	// 540: v_add_f32_sdwa v15, |v23|, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v23)), abs(F(v22))); v15 = U(r0); }
	// 541: v_cvt_u32_f32_e32 v16, v13
	if (ex) { v16 = cvt_u32(F(v13)); }
	// 542: v_exp_f32_e32 v13, v14
	if (ex) { v13 = U(exp2(flush(F(v14)))); }
	// 543: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 544: v_lshl_or_b32 v18, v17, 4, 1
	if (ex) { v18 = ((v17 << (0x00000004u & 31u)) | 0x00000001u); }
	// 545: v_mul_f32_e32 v17, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v17 = U(r0); }
	// 546: v_mul_f32_e32 v14, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v14 = U(r0); }
	// 547: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 548: v_add_f32_sdwa v15, v15, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v15), abs(F(v24))); v15 = U(r0); }
	// 549: v_and_b32_e32 v18, 0xfffff0ff, v18
	if (ex) { v18 = (0xfffff0ffu & v18); }
	// 550: v_and_b32_e32 v12, 0xfff, v16
	if (ex) { v12 = (0x00000fffu & v16); }
	// 551: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 552: v_mul_f32_e32 v9, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v9 = U(r0); }
	// 553: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 554: v_lshl_or_b32 v16, v11, 8, v18
	if (ex) { v16 = ((v11 << (0x00000008u & 31u)) | v18); }
	// 555: v_exp_f32_e32 v11, v14
	if (ex) { v11 = U(exp2(flush(F(v14)))); }
	// 556: v_mul_f32_e32 v14, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v14 = U(r0); }
	// 557: v_rcp_f32_e32 v8, v15
	if (ex) { v8 = U((1.0 / flush(F(v15)))); }
	// 558: v_max_f32_sdwa v7, 0, v49 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v49)), 0.0, 1.0); v7 = U(cl); }
	// 559: v_or_b32_e32 v15, 0x8000, v16
	if (ex) { v15 = (0x00008000u | v16); }
	// 560: v_lshlrev_b32_e32 v12, 12, v12
	if (ex) { v12 = (v12 << (0x0000000cu & 31u)); }
	// 561: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 562: v_max_f32_sdwa v6, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v6 = U(cl); }
	// 563: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 564: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 565: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 566: v_mul_f32_e32 v9, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v9 = U(r0); }
	// 567: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 568: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 569: v_and_or_b32 v10, 0xfff, v10, v12
	if (ex) { v10 = ((0x00000fffu & v10) | v12); }
	// 570: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 571: v_cvt_pk_u8_f32 v13, v11, 1, v13
	if (ex) { v13 = cvt_pk_u8(F(v11), 0x00000001u, v13); }
	// 572: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 573: v_mul_f32_e32 v11, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v11 = U(r0); }
	// 574: v_cvt_pk_u8_f32 v6, v7, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v15); }
	// 575: v_cvt_pk_u8_f32 v7, v12, 3, v10
	if (ex) { v7 = cvt_pk_u8(F(v12), 0x00000003u, v10); }
	// 576: v_mul_f32_e32 v10, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v10 = U(r0); }
	// 577: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 578: v_mov_b32_e32 v12, v11
	if (ex) { v12 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 579: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 581: v_cmp_le_f32_e32 vcc, 0, v11
	// 582: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 583: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 584: v_cmp_le_f32_e32 vcc, 0, v10
	// 585: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 586: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 587: s_mov_b64 exec, s[2:3]
	// 588: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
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
