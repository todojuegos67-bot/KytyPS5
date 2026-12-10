// GENERADO por tools/rn/escena/gen.py desde aa6b374ea5200de5 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s76 = 0x3d4ccccdu; // 5: s_mov_b32 s76, 0x3d4ccccd
	// 9: s_load_dwordx2 s[2:3], s[64:65], 0x174
	s2 = ubo(0);
	s3 = ubo(1);
	// 10: s_load_dword vcc_lo, s[64:65], 0x168
	s106 = ubo(2);
	// 14: s_load_dwordx2 s[70:71], s[64:65], 0x138
	s70 = ubo(3);
	s71 = ubo(4);
	// 16: s_load_dword s77, s[64:65], 0xa8
	s77 = ubo(5);
	// 17: s_load_dwordx2 s[72:73], s[64:65], 0x88
	s72 = ubo(6);
	s73 = ubo(7);
	// 18: s_load_dword s78, s[64:65], 0xe8
	s78 = ubo(8);
	// 20: s_load_dword s74, s[64:65], 0x38
	s74 = ubo(9);
	// 21: s_load_dword s75, s[64:65], 0x1a0
	s75 = ubo(10);
	m66 = ex; // 22: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 23: s_wqm_b64 exec, exec
	// 25: s_load_dwordx2 s[0:1], s[68:69], 0x6b4
	s0 = ubo(11);
	s1 = ubo(12);
	if (ex) v7 = imov(1, 3, 2); // 26: v_interp_mov_f32_e32 v7, p0, attr1.w
	if (ex) v4 = imov(1, 3, 0); // 27: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v33 = imov(1, 2, 2); // 28: v_interp_mov_f32_e32 v33, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 29: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v35 = imov(1, 2, 1); // 30: v_interp_mov_f32_e32 v35, p20, attr1.z
	if (ex) v8 = imov(1, 3, 1); // 31: v_interp_mov_f32_e32 v8, p20, attr1.w
	// 32: v_fma_mix_f32 v9, 1.0, v4, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	// 33: v_fma_mix_f32 v10, 1.0, v4, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v7))); v10 = U(r0); }
	if (ex) v17 = imov(3, 3, 1); // 34: v_interp_mov_f32_e32 v17, p20, attr3.w
	if (ex) v5 = imov(3, 1, 1); // 35: v_interp_mov_f32_e32 v5, p20, attr3.y
	// 36: v_fma_mix_f32 v6, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v6 = U(r0); }
	// 37: v_fma_mix_f32 v8, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 38: v_fma_mix_f32 v16, v0, v10, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v7)); v16 = U(r0); }
	if (ex) v4 = imov(3, 1, 0); // 39: v_interp_mov_f32_e32 v4, p10, attr3.y
	if (ex) v10 = imov(3, 2, 2); // 40: v_interp_mov_f32_e32 v10, p0, attr3.z
	if (ex) v40 = imov(3, 2, 0); // 41: v_interp_mov_f32_e32 v40, p10, attr3.z
	if (ex) v39 = imov(3, 2, 1); // 42: v_interp_mov_f32_e32 v39, p20, attr3.z
	// 43: v_mac_f32_e32 v16, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v6 = imov(3, 3, 2); // 44: v_interp_mov_f32_e32 v6, p0, attr3.w
	if (ex) v26 = imov(2, 0, 2); // 45: v_interp_mov_f32_e32 v26, p0, attr2.x
	// 46: v_fma_mix_f32 v19, v0, v9, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v7 >> 16u))); v19 = U(r0); }
	// 47: v_fma_mix_f32 v9, 1.0, v34, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v33 >> 16u)))); v9 = U(r0); }
	// 48: v_fma_mix_f32 v7, 1.0, v35, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v33 >> 16u)))); v7 = U(r0); }
	// 49: v_fma_mix_f32 v38, 1.0, v39, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v10))); v38 = U(r0); }
	// 50: v_rcp_f32_e32 v29, vcc_lo
	if (ex) { v29 = U((1.0 / flush(F(s106)))); }
	// 51: s_load_dwordx2 vcc, s[64:65], 0xa0
	s106 = ubo(13);
	s107 = ubo(14);
	// 52: v_fma_mix_f32 v15, v0, v9, v33 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v33 >> 16u))); v15 = U(r0); }
	// 53: v_max_f32_sdwa v9, s76, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = U(fmax_e(F(s76), F(s2))); }
	// 55: v_mul_f32_e32 v21, vcc_hi, v16
	if (ex) { float r0 = esc_fmul(F(s107), F(v16)); v21 = U(r0); }
	// 56: v_mac_f32_e32 v19, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	if (ex) v8 = imov(3, 3, 0); // 57: v_interp_mov_f32_e32 v8, p10, attr3.w
	// 58: v_mac_f32_e32 v15, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 59: v_rcp_f32_e32 v32, s73
	if (ex) { v32 = U((1.0 / flush(F(s73)))); }
	// 60: v_rcp_f32_e32 v28, v9
	if (ex) { v28 = U((1.0 / flush(F(v9)))); }
	// 61: v_fma_mix_f32 v9, 1.0, v17, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v6))); v9 = U(r0); }
	// 62: v_fma_mix_f32 v7, 1.0, v8, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v6))); v7 = U(r0); }
	// 63: image_sample v[12:14], v[15:16], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v15), F(v16))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 64: v_mul_f32_e32 v20, vcc_lo, v15
	if (ex) { float r0 = esc_fmul(F(s106), F(v15)); v20 = U(r0); }
	// 65: v_fma_mix_f32 v11, 1.0, v8, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v6 >> 16u)))); v11 = U(r0); }
	if (ex) v8 = imov(3, 1, 2); // 66: v_interp_mov_f32_e32 v8, p0, attr3.y
	// 67: v_fma_mix_f32 v18, v0, v7, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v6)); v18 = U(r0); }
	// 68: v_fma_mix_f32 v17, 1.0, v17, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v6 >> 16u)))); v17 = U(r0); }
	// 69: image_sample v25, v[20:21], s[52:59], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v20), F(v21))); if (ex) { v25 = U(r[0]); } }
	// 70: v_fma_mix_f32 v23, v0, v11, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v6 >> 16u))); v23 = U(r0); }
	// 71: v_fma_mix_f32 v7, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v7 = U(r0); }
	// 72: v_mac_f32_e32 v18, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v6 = imov(3, 0, 0); // 73: v_interp_mov_f32_e32 v6, p10, attr3.x
	if (ex) v20 = imov(3, 0, 1); // 74: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 75: v_mac_f32_e32 v23, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 76: v_fma_mix_f32 v21, 1.0, v4, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v8 >> 16u)))); v21 = U(r0); }
	// 77: v_fma_mix_f32 v4, 1.0, v4, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v8))); v4 = U(r0); }
	// 78: s_load_dword vcc_lo, s[64:65], 0x128
	s106 = ubo(15);
	// 79: v_fma_mix_f32 v5, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v5 = U(r0); }
	// 80: image_sample v[17:18], [v18, v23], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v18), F(v23))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	// 82: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 83: v_fma_mix_f32 v24, v0, v4, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v8)); v24 = U(r0); }
	if (ex) v4 = imov(3, 0, 2); // 84: v_interp_mov_f32_e32 v4, p0, attr3.x
	// 85: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(16);
	m22 = ex && (F(s0) >= F(0x00000000u)); // 86: v_cmp_ge_f32_sdwa s[22:23], s0, 0 src0_sel:DWORD src1_sel:DWORD
	// 88: v_rcp_f32_e32 v31, vcc_lo
	if (ex) { v31 = U((1.0 / flush(F(s106)))); }
	// 89: v_mac_f32_e32 v24, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 90: v_fma_mix_f32 v5, 1.0, v20, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 91: v_fma_mix_f32 v36, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v36 = U(r0); }
	// 92: s_load_dword vcc_lo, s[64:65], 0x90
	s106 = ubo(17);
	// 93: v_fma_mix_f32 v23, v0, v21, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v8 >> 16u))); v23 = U(r0); }
	// 94: v_fma_mix_f32 v21, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v21 = U(r0); }
	// 95: v_fma_mix_f32 v6, 1.0, v20, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v4))); v6 = U(r0); }
	// 97: v_rcp_f32_e32 v30, vcc_lo
	if (ex) { v30 = U((1.0 / flush(F(s106)))); }
	// 98: v_fma_mix_f32 v20, v0, v36, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v4)); v20 = U(r0); }
	m106 = ex && !(F(s75) <= F(s74)); // 99: v_cmp_nle_f32_sdwa vcc, s75, s74 src0_sel:DWORD src1_sel:DWORD
	// 100: v_fma_mix_f32 v21, v0, v21, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v4 >> 16u))); v21 = U(r0); }
	// 101: v_max_f32_sdwa v4, s76, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s76), F(s70))); }
	m24 = ex && (F(s1) >= F(0x00000000u)); // 102: v_cmp_ge_f32_sdwa s[24:25], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 103: v_mac_f32_e32 v20, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 104: v_fma_mix_f32 v6, 1.0, v40, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v40), (-f16tof32(v10))); v6 = U(r0); }
	// 105: v_mac_f32_e32 v21, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 106: v_rcp_f32_e32 v36, v4
	if (ex) { v36 = U((1.0 / flush(F(v4)))); }
	// 107: v_mac_f32_e32 v23, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 108: image_sample v[7:9], v[15:16], s[4:11], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v15), F(v16))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 109: v_fma_mix_f32 v44, v0, v6, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v10)); v44 = U(r0); }
	// 110: image_sample v[4:6], v[15:16], s[12:19], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v15), F(v16))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	// 111: v_mul_f32_e32 v45, v21, v24
	if (ex) { float r0 = esc_fmul(F(v21), F(v24)); v45 = U(r0); }
	// 112: v_mul_f32_e32 v46, v19, v23
	if (ex) { float r0 = esc_fmul(F(v19), F(v23)); v46 = U(r0); }
	// 113: v_fma_mix_f32 v27, 1.0, v40, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v40 >> 16u)), (-f16tof32((v10 >> 16u)))); v27 = U(r0); }
	// 114: v_fma_mix_f32 v43, 1.0, v39, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v10 >> 16u)))); v43 = U(r0); }
	// 115: v_cndmask_b32_sdwa v22, 0, s75, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v22 = (m106 ? s75 : 0x00000000u); }
	// 117: v_mad_f32 v14, 2.0, s71, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 118: v_mac_f32_e64 v46, -v20, v24
	if (ex) { precise float r0 = (-F(v20)) * F(v24); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 119: v_fma_mix_f32 v27, v0, v27, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v10 >> 16u))); v27 = U(r0); }
	// 120: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 121: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 122: v_add_f32_e32 v42, -1.0, v14
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v14)); v42 = U(r0); }
	// 123: v_mad_f32 v14, v1, v38, v44
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v44); v14 = U(r1); }
	// 125: v_subrev_f32_e32 v37, s72, v25
	if (ex) { float r0 = esc_fsub(F(v25), F(s72)); v37 = U(r0); }
	// 126: v_mad_f32 v38, 2.0, s78, v12
	if (ex) { precise float r0 = F(0x40000000u) * F(s78); precise float r1 = r0 + F(v12); v38 = U(r1); }
	m80 = ex; // 127: s_mov_b64 s[80:81], exec
	// 128: v_mul_f32_sdwa v11, v11, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v42)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 129: v_cvt_f32_i32_e32 v42, v26
	if (ex) { v42 = U(float(int(v26))); }
	// 130: v_mac_f32_e64 v45, -v19, v14
	if (ex) { precise float r0 = (-F(v19)) * F(v14); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 131: v_mul_f32_sdwa v30, v30, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v37)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 132: v_mul_f32_e32 v47, v20, v14
	if (ex) { float r0 = esc_fmul(F(v20), F(v14)); v47 = U(r0); }
	// 133: v_add_f32_e32 v44, s70, v11
	if (ex) { float r0 = esc_fadd(F(s70), F(v11)); v44 = U(r0); }
	// 134: image_sample v[10:12], v[15:16], s[44:51], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v15), F(v16))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 135: v_mul_f32_e32 v25, v42, v45
	if (ex) { float r0 = esc_fmul(F(v42), F(v45)); v25 = U(r0); }
	// 136: v_mad_f32 v45, 2.0, s77, v13
	if (ex) { precise float r0 = F(0x40000000u) * F(s77); precise float r1 = r0 + F(v13); v45 = U(r1); }
	// 137: v_mac_f32_e64 v47, -v21, v23
	if (ex) { precise float r0 = (-F(v21)) * F(v23); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 138: v_add_f32_sdwa v40, -1.0, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v44)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 139: v_mad_f32 v44, 2.0, s3, v13
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v13); v44 = U(r1); }
	// 140: v_mul_f32_e32 v26, v42, v46
	if (ex) { float r0 = esc_fmul(F(v42), F(v46)); v26 = U(r0); }
	// 141: v_mad_f32 v13, v1, v43, v27
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v27); v13 = U(r1); }
	// 142: v_mul_f32_e32 v27, v42, v47
	if (ex) { float r0 = esc_fmul(F(v42), F(v47)); v27 = U(r0); }
	// 143: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 144: v_add_f32_e32 v42, -1.0, v44
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v44)); v42 = U(r0); }
	// 145: v_add_f32_e32 v44, -1.0, v45
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v45)); v44 = U(r0); }
	// 146: v_add_f32_e32 v45, -1.0, v38
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v38)); v45 = U(r0); }
	// 147: v_mul_f32_sdwa v29, v29, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v29), F(v42)); float cl = clamp(r0, 0.0, 1.0); v29 = U(cl); }
	// 148: v_mul_f32_sdwa v38, v32, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v32), F(v44)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 149: v_mul_f32_sdwa v32, v31, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v31), F(v45)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 150: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 151: v_add_f32_e32 v31, s2, v29
	if (ex) { float r0 = esc_fadd(F(s2), F(v29)); v31 = U(r0); }
	// 152: v_mul_f32_e32 v29, v36, v40
	if (ex) { float r0 = esc_fmul(F(v36), F(v40)); v29 = U(r0); }
	// 153: v_mul_f32_e32 v45, v38, v30
	if (ex) { float r0 = esc_fmul(F(v38), F(v30)); v45 = U(r0); }
	// 155: v_cndmask_b32_e64 v30, v18, s0, s[22:23]
	if (ex) { v30 = (m22 ? s0 : v18); }
	// 156: v_add_f32_sdwa v31, -1.0, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 158: v_mad_f32 v36, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 159: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	m106 = ex && !(F(v29) <= F(s74)); // 160: v_cmp_nle_f32_sdwa vcc, v29, s74 src0_sel:DWORD src1_sel:DWORD
	// 161: v_mul_f32_e32 v7, v30, v32
	if (ex) { float r0 = esc_fmul(F(v30), F(v32)); v7 = U(r0); }
	// 162: v_mul_f32_e32 v28, v28, v31
	if (ex) { float r0 = esc_fmul(F(v28), F(v31)); v28 = U(r0); }
	// 163: v_mul_f32_e32 v40, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v40 = U(r0); }
	// 164: v_cndmask_b32_e64 v31, v17, s1, s[24:25]
	if (ex) { v31 = (m24 ? s1 : v17); }
	// 165: v_cndmask_b32_e32 v18, 0, v29, vcc
	if (ex) { v18 = (m106 ? v29 : 0x00000000u); }
	m106 = ex && !(F(v45) <= F(s74)); // 166: v_cmp_nle_f32_sdwa vcc, v45, s74 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v28) <= F(s74)); // 167: v_cmp_nle_f32_sdwa s[0:1], v28, s74 src0_sel:DWORD src1_sel:DWORD
	// 168: v_mac_f32_e32 v40, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 169: v_cndmask_b32_e32 v37, 0, v45, vcc
	if (ex) { v37 = (m106 ? v45 : 0x00000000u); }
	m106 = ex && !(F(v7) <= F(s74)); // 170: v_cmp_nle_f32_sdwa vcc, v7, s74 src0_sel:DWORD src1_sel:DWORD
	// 171: v_sub_f32_e32 v30, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v30 = U(r0); }
	// 172: v_cndmask_b32_e64 v17, 0, v28, s[0:1]
	if (ex) { v17 = (m0 ? v28 : 0x00000000u); }
	m0 = ex && !(F(v31) <= F(s74)); // 173: v_cmp_nle_f32_sdwa s[0:1], v31, s74 src0_sel:DWORD src1_sel:DWORD
	// 174: v_cndmask_b32_e32 v32, 0, v7, vcc
	if (ex) { v32 = (m106 ? v7 : 0x00000000u); }
	// 175: v_max_f32_e32 v42, 0, v30
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v30))); }
	// 176: v_cndmask_b32_e64 v30, 0, v31, s[0:1]
	if (ex) { v30 = (m0 ? v31 : 0x00000000u); }
	// 177: v_sqrt_f32_e32 v38, v42
	if (ex) { v38 = U(sqrt(flush(F(v42)))); }
	ex = ex && (F(s74) < F(v45)); // 178: v_cmpx_lt_f32_e32 s74, v45
	if (ex) v43 = imov(1, 1, 0); // 180: v_interp_mov_f32_e32 v43, p10, attr1.y
	// 181: v_fma_mix_f32 v45, 1.0, v34, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v33))); v45 = U(r0); }
	if (ex) v41 = imov(1, 1, 1); // 182: v_interp_mov_f32_e32 v41, p20, attr1.y
	// 183: v_mul_f32_e32 v44, v36, v23
	if (ex) { float r0 = esc_fmul(F(v36), F(v23)); v44 = U(r0); }
	// 184: s_load_dwordx2 vcc, s[68:69], 0x2d0
	s106 = ubo(18);
	s107 = ubo(19);
	// 185: v_fma_mix_f32 v39, 1.0, v35, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v33))); v39 = U(r0); }
	if (ex) v35 = imov(1, 1, 2); // 186: v_interp_mov_f32_e32 v35, p0, attr1.y
	// 187: v_fma_mix_f32 v45, v0, v45, v33 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v45), f16tof32(v33)); v45 = U(r0); }
	// 188: v_mac_f32_e32 v44, v25, v8
	if (ex) { precise float r0 = F(v25) * F(v8); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 189: v_mul_f32_e32 v46, v36, v14
	if (ex) { float r0 = esc_fmul(F(v36), F(v14)); v46 = U(r0); }
	// 190: v_mul_f32_e32 v47, v36, v24
	if (ex) { float r0 = esc_fmul(F(v36), F(v24)); v47 = U(r0); }
	// 191: v_fma_mix_f32 v34, 1.0, v43, -v35 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v43), (-f16tof32(v35))); v34 = U(r0); }
	// 192: v_fma_mix_f32 v43, 1.0, v43, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v43 >> 16u)), (-f16tof32((v35 >> 16u)))); v43 = U(r0); }
	// 193: v_mad_f32 v39, v1, v39, v45
	if (ex) { precise float r0 = F(v1) * F(v39); precise float r1 = r0 + F(v45); v39 = U(r1); }
	// 194: v_fma_mix_f32 v45, 1.0, v41, -v35 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v41), (-f16tof32(v35))); v45 = U(r0); }
	// 195: v_mac_f32_e32 v46, v26, v8
	if (ex) { precise float r0 = F(v26) * F(v8); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 196: v_fma_mix_f32 v33, v0, v34, v35 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v35)); v33 = U(r0); }
	// 197: v_fma_mix_f32 v43, v0, v43, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v43), f16tof32((v35 >> 16u))); v43 = U(r0); }
	// 198: v_fma_mix_f32 v35, 1.0, v41, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v41 >> 16u)), (-f16tof32((v35 >> 16u)))); v35 = U(r0); }
	// 199: v_mac_f32_e32 v47, v27, v8
	if (ex) { precise float r0 = F(v27) * F(v8); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 200: v_mad_f32 v34, v38, v21, v46
	if (ex) { precise float r0 = F(v38) * F(v21); precise float r1 = r0 + F(v46); v34 = U(r1); }
	// 201: v_mac_f32_e32 v33, v45, v1
	if (ex) { precise float r0 = F(v45) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 202: s_load_dwordx8 s[0:7], s[64:65], 0x60
	s0 = ubo(20);
	s1 = ubo(21);
	s2 = ubo(22);
	s4 = ubo(23);
	s5 = ubo(24);
	s6 = ubo(25);
	// 203: v_mac_f32_e32 v43, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 204: v_mac_f32_e32 v47, v19, v38
	if (ex) { precise float r0 = F(v19) * F(v38); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 205: v_mad_f32 v35, v38, v20, v44
	if (ex) { precise float r0 = F(v38) * F(v20); precise float r1 = r0 + F(v44); v35 = U(r1); }
	// 207: v_add_f32_e32 v44, vcc_lo, v33
	if (ex) { float r0 = esc_fadd(F(s106), F(v33)); v44 = U(r0); }
	// 208: v_add_f32_e32 v45, vcc_hi, v43
	if (ex) { float r0 = esc_fadd(F(s107), F(v43)); v45 = U(r0); }
	// 209: v_mul_f32_e32 v41, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v41 = U(r0); }
	// 210: v_sub_f32_e32 v43, vcc_lo, v44
	if (ex) { float r0 = esc_fsub(F(s106), F(v44)); v43 = U(r0); }
	// 211: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(26);
	// 212: v_sub_f32_e32 v44, vcc_hi, v45
	if (ex) { float r0 = esc_fsub(F(s107), F(v45)); v44 = U(r0); }
	// 214: v_add_f32_e32 v45, vcc_lo, v39
	if (ex) { float r0 = esc_fadd(F(s106), F(v39)); v45 = U(r0); }
	// 215: v_mac_f32_e32 v41, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 216: v_mul_f32_e32 v46, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v46 = U(r0); }
	// 217: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 218: v_sub_f32_e32 v45, vcc_lo, v45
	if (ex) { float r0 = esc_fsub(F(s106), F(v45)); v45 = U(r0); }
	// 219: v_mac_f32_e32 v41, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 220: v_mac_f32_e32 v46, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 221: v_rsq_f32_e32 v41, v41
	if (ex) { v41 = U(inversesqrt(flush(F(v41)))); }
	// 222: v_mac_f32_e32 v46, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 223: v_rsq_f32_e32 v46, v46
	if (ex) { v46 = U(inversesqrt(flush(F(v46)))); }
	// 224: v_mul_f32_e32 v43, v46, v43
	if (ex) { float r0 = esc_fmul(F(v46), F(v43)); v43 = U(r0); }
	// 225: v_mul_f32_e32 v44, v46, v44
	if (ex) { float r0 = esc_fmul(F(v46), F(v44)); v44 = U(r0); }
	// 226: v_mul_f32_e32 v45, v46, v45
	if (ex) { float r0 = esc_fmul(F(v46), F(v45)); v45 = U(r0); }
	// 227: v_mul_f32_e32 v33, v47, v43
	if (ex) { float r0 = esc_fmul(F(v47), F(v43)); v33 = U(r0); }
	// 228: v_mac_f32_e32 v33, v44, v35
	if (ex) { precise float r0 = F(v44) * F(v35); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 229: v_mac_f32_e32 v33, v45, v34
	if (ex) { precise float r0 = F(v45) * F(v34); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 230: v_mul_f32_sdwa v44, v41, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v41), F(v33)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 231: v_sub_f32_e32 v35, 1.0, v44
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v44)); v35 = U(r0); }
	// 232: v_fma_f32 v33, 0x3ecccccd, -v44, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v44)), F(0x3ecccccdu)); v33 = U(r0); }
	// 233: v_add_f32_e32 v41, s4, v44
	if (ex) { float r0 = esc_fadd(F(s4), F(v44)); v41 = U(r0); }
	// 234: v_add_f32_e32 v43, s5, v44
	if (ex) { float r0 = esc_fadd(F(s5), F(v44)); v43 = U(r0); }
	// 235: v_add_f32_e32 v47, s6, v44
	if (ex) { float r0 = esc_fadd(F(s6), F(v44)); v47 = U(r0); }
	// 236: v_log_f32_e32 v45, v35
	if (ex) { v45 = U(log2(flush(F(v35)))); }
	// 237: v_mul_f32_e32 v35, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v35 = U(r0); }
	// 238: v_mac_f32_e64 v41, -s4, v44 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v44); precise float r1 = r0 + F(v41); float cl = clamp(r1, 0.0, 1.0); v41 = U(cl); }
	// 239: v_mac_f32_e64 v43, -s5, v44 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v44); precise float r1 = r0 + F(v43); float cl = clamp(r1, 0.0, 1.0); v43 = U(cl); }
	// 240: v_mac_f32_e64 v47, -s6, v44 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v44); precise float r1 = r0 + F(v47); float cl = clamp(r1, 0.0, 1.0); v47 = U(cl); }
	// 241: v_fmac_f32_e32 v45, 4.0, v45
	if (ex) { precise float r0 = F(0x40800000u) * F(v45); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 242: v_log_f32_e32 v44, v35
	if (ex) { v44 = U(log2(flush(F(v35)))); }
	// 243: v_mul_f32_e32 v34, s0, v41
	if (ex) { float r0 = esc_fmul(F(s0), F(v41)); v34 = U(r0); }
	// 244: v_mul_f32_e32 v35, s1, v43
	if (ex) { float r0 = esc_fmul(F(s1), F(v43)); v35 = U(r0); }
	// 245: v_mul_f32_e32 v41, s2, v47
	if (ex) { float r0 = esc_fmul(F(s2), F(v47)); v41 = U(r0); }
	// 246: v_exp_f32_e32 v45, v45
	if (ex) { v45 = U(exp2(flush(F(v45)))); }
	// 247: v_fmac_f32_e32 v44, 4.0, v44
	if (ex) { precise float r0 = F(0x40800000u) * F(v44); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 248: v_sub_f32_e32 v33, v33, v45
	if (ex) { float r0 = esc_fsub(F(v33), F(v45)); v33 = U(r0); }
	// 249: v_exp_f32_sdwa v44, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v44))), 0.0, 1.0); v44 = U(cl); }
	// 250: v_mac_f32_e32 v45, 0.5, v33
	if (ex) { precise float r0 = F(0x3f000000u) * F(v33); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 251: v_mul_f32_e32 v33, 0x3dcccccd, v44
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v44)); v33 = U(r0); }
	// 252: v_mad_f32 v34, v34, v45, v33
	if (ex) { precise float r0 = F(v34) * F(v45); precise float r1 = r0 + F(v33); v34 = U(r1); }
	// 253: v_mad_f32 v35, v35, v45, v33
	if (ex) { precise float r0 = F(v35) * F(v45); precise float r1 = r0 + F(v33); v35 = U(r1); }
	// 254: v_mac_f32_e32 v33, v45, v41
	if (ex) { precise float r0 = F(v45) * F(v41); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 256: v_add_f32_sdwa v41, v34, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v34), F(v10)); float cl = clamp(r0, 0.0, 1.0); v41 = U(cl); }
	// 257: v_add_f32_sdwa v43, v35, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v35), F(v11)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	// 258: v_add_f32_sdwa v44, v33, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v33), F(v12)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	ex = m80; // 259: s_mov_b64 exec, s[80:81]
	// 260: v_add_f32_e32 v33, v42, v40
	if (ex) { float r0 = esc_fadd(F(v42), F(v40)); v33 = U(r0); }
	// 262: v_sub_f32_e32 v35, v41, v10
	if (ex) { float r0 = esc_fsub(F(v41), F(v10)); v35 = U(r0); }
	// 263: v_sub_f32_e32 v40, v43, v11
	if (ex) { float r0 = esc_fsub(F(v43), F(v11)); v40 = U(r0); }
	// 264: v_sub_f32_e32 v41, v44, v12
	if (ex) { float r0 = esc_fsub(F(v44), F(v12)); v41 = U(r0); }
	// 265: v_sub_f32_e32 v39, v39, v4
	if (ex) { float r0 = esc_fsub(F(v39), F(v4)); v39 = U(r0); }
	// 266: v_rsq_f32_e32 v34, v33
	if (ex) { v34 = U(inversesqrt(flush(F(v33)))); }
	// 267: v_mad_f32 v47, -v6, v37, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v37); precise float r1 = r0 + F(v6); v47 = U(r1); }
	// 268: v_mad_f32 v44, v37, v40, v11
	if (ex) { precise float r0 = F(v37) * F(v40); precise float r1 = r0 + F(v11); v44 = U(r1); }
	// 269: v_mad_f32 v45, v37, v41, v12
	if (ex) { precise float r0 = F(v37) * F(v41); precise float r1 = r0 + F(v12); v45 = U(r1); }
	// 270: v_mad_f32 v46, v37, v39, v4
	if (ex) { precise float r0 = F(v37) * F(v39); precise float r1 = r0 + F(v4); v46 = U(r1); }
	// 271: v_mul_f32_e32 v38, v34, v38
	if (ex) { float r0 = esc_fmul(F(v34), F(v38)); v38 = U(r0); }
	// 272: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 273: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 274: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 275: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 276: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 277: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 278: v_mac_f32_e32 v10, v35, v37
	if (ex) { precise float r0 = F(v35) * F(v37); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 279: v_mul_f32_e32 v35, v34, v36
	if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v35 = U(r0); }
	// 280: v_mul_f32_e32 v36, v34, v8
	if (ex) { float r0 = esc_fmul(F(v34), F(v8)); v36 = U(r0); }
	// 281: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 282: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	ex = ex && (F(s74) < F(v7)); // 283: v_cmpx_lt_f32_e32 s74, v7
	// 285: s_load_dwordx4 s[8:11], s[64:65], 0xc0
	s8 = ubo(27);
	s9 = ubo(28);
	s10 = ubo(29);
	// 286: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(30);
	// 289: image_sample v[6:8], v[15:16], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v15), F(v16))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 290: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 291: v_mov_b32_e32 v40, s8
	if (ex) { v40 = s8; }
	// 292: v_mov_b32_e32 v39, s9
	if (ex) { v39 = s9; }
	// 293: v_mov_b32_e32 v37, s10
	if (ex) { v37 = s10; }
	// 295: v_mad_f32 v6, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 296: v_mad_f32 v41, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 297: v_mul_f32_e32 v7, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v7 = U(r0); }
	// 298: v_mac_f32_e32 v7, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 299: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 300: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 301: v_sqrt_f32_e32 v43, v7
	if (ex) { v43 = U(sqrt(flush(F(v7)))); }
	ex = m80; // 302: s_mov_b64 exec, s[80:81]
	// 303: v_sub_f32_e32 v42, v6, v35
	if (ex) { float r0 = esc_fsub(F(v6), F(v35)); v42 = U(r0); }
	// 304: v_sub_f32_e32 v41, v41, v36
	if (ex) { float r0 = esc_fsub(F(v41), F(v36)); v41 = U(r0); }
	// 305: v_sub_f32_e32 v43, v43, v38
	if (ex) { float r0 = esc_fsub(F(v43), F(v38)); v43 = U(r0); }
	// 306: v_sub_f32_e32 v6, v40, v10
	if (ex) { float r0 = esc_fsub(F(v40), F(v10)); v6 = U(r0); }
	// 307: v_sub_f32_e32 v7, v39, v44
	if (ex) { float r0 = esc_fsub(F(v39), F(v44)); v7 = U(r0); }
	// 308: v_mac_f32_e32 v35, v42, v32
	if (ex) { precise float r0 = F(v42) * F(v32); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 309: v_mac_f32_e32 v36, v41, v32
	if (ex) { precise float r0 = F(v41) * F(v32); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 310: v_mac_f32_e32 v38, v43, v32
	if (ex) { precise float r0 = F(v43) * F(v32); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 311: v_sub_f32_e32 v40, v37, v45
	if (ex) { float r0 = esc_fsub(F(v37), F(v45)); v40 = U(r0); }
	// 312: v_sub_f32_e32 v37, v8, v9
	if (ex) { float r0 = esc_fsub(F(v8), F(v9)); v37 = U(r0); }
	// 313: v_mul_f32_e32 v8, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v8 = U(r0); }
	// 314: v_sub_f32_e32 v39, v4, v46
	if (ex) { float r0 = esc_fsub(F(v4), F(v46)); v39 = U(r0); }
	// 315: v_mad_f32 v42, v32, v6, v10
	if (ex) { precise float r0 = F(v32) * F(v6); precise float r1 = r0 + F(v10); v42 = U(r1); }
	// 316: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 317: v_mad_f32 v4, v32, v37, v9
	if (ex) { precise float r0 = F(v32) * F(v37); precise float r1 = r0 + F(v9); v4 = U(r1); }
	// 318: v_mac_f32_e32 v8, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 319: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 320: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 321: v_mac_f32_e32 v44, v7, v32
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 322: v_mac_f32_e32 v45, v40, v32
	if (ex) { precise float r0 = F(v40) * F(v32); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 323: v_mac_f32_e32 v8, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 324: v_mac_f32_e32 v46, v39, v32
	if (ex) { precise float r0 = F(v39) * F(v32); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 325: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 326: v_mac_f32_e64 v47, v32, -v47
	if (ex) { precise float r0 = F(v32) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 327: v_rsq_f32_e32 v33, v8
	if (ex) { v33 = U(inversesqrt(flush(F(v8)))); }
	// 328: v_mul_f32_e32 v34, v33, v35
	if (ex) { float r0 = esc_fmul(F(v33), F(v35)); v34 = U(r0); }
	// 329: v_mul_f32_e32 v32, v33, v38
	if (ex) { float r0 = esc_fmul(F(v33), F(v38)); v32 = U(r0); }
	// 330: v_mul_f32_e32 v33, v33, v36
	if (ex) { float r0 = esc_fmul(F(v33), F(v36)); v33 = U(r0); }
	ex = ex && (F(s74) < F(v31)); // 331: v_cmpx_lt_f32_e32 s74, v31
	// 333: v_mac_f32_e64 v31, v31, -v47
	if (ex) { precise float r0 = F(v31) * (-F(v47)); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 334: s_load_dwordx2 vcc, s[64:65], 0x100
	s106 = ubo(31);
	s107 = ubo(32);
	// 336: v_mad_f32 v11, vcc_hi, v46, -v46
	if (ex) { precise float r0 = F(s107) * F(v46); precise float r1 = r0 + (-F(v46)); v11 = U(r1); }
	// 337: v_mad_f32 v12, vcc_lo, v42, -v42
	if (ex) { precise float r0 = F(s106) * F(v42); precise float r1 = r0 + (-F(v42)); v12 = U(r1); }
	// 338: v_mad_f32 v36, vcc_lo, v44, -v44
	if (ex) { precise float r0 = F(s106) * F(v44); precise float r1 = r0 + (-F(v44)); v36 = U(r1); }
	// 339: v_mad_f32 v35, vcc_lo, v45, -v45
	if (ex) { precise float r0 = F(s106) * F(v45); precise float r1 = r0 + (-F(v45)); v35 = U(r1); }
	// 340: v_mad_f32 v11, v31, v11, v46
	if (ex) { precise float r0 = F(v31) * F(v11); precise float r1 = r0 + F(v46); v11 = U(r1); }
	// 341: v_mad_f32 v12, v31, v12, v42
	if (ex) { precise float r0 = F(v31) * F(v12); precise float r1 = r0 + F(v42); v12 = U(r1); }
	// 342: v_mad_f32 v37, v31, v36, v44
	if (ex) { precise float r0 = F(v31) * F(v36); precise float r1 = r0 + F(v44); v37 = U(r1); }
	// 343: v_mad_f32 v39, v31, v35, v45
	if (ex) { precise float r0 = F(v31) * F(v35); precise float r1 = r0 + F(v45); v39 = U(r1); }
	ex = m80; // 344: s_mov_b64 exec, s[80:81]
	// 345: v_sub_f32_e32 v12, v12, v42
	if (ex) { float r0 = esc_fsub(F(v12), F(v42)); v12 = U(r0); }
	// 346: v_sub_f32_e32 v31, v37, v44
	if (ex) { float r0 = esc_fsub(F(v37), F(v44)); v31 = U(r0); }
	// 347: v_sub_f32_e32 v35, v39, v45
	if (ex) { float r0 = esc_fsub(F(v39), F(v45)); v35 = U(r0); }
	// 348: v_sub_f32_e32 v36, v11, v46
	if (ex) { float r0 = esc_fsub(F(v11), F(v46)); v36 = U(r0); }
	// 349: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 350: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 351: v_mad_f32 v8, v30, v31, v44
	if (ex) { precise float r0 = F(v30) * F(v31); precise float r1 = r0 + F(v44); v8 = U(r1); }
	// 352: v_mad_f32 v10, v30, v35, v45
	if (ex) { precise float r0 = F(v30) * F(v35); precise float r1 = r0 + F(v45); v10 = U(r1); }
	// 353: v_mad_f32 v35, v30, v36, v46
	if (ex) { precise float r0 = F(v30) * F(v36); precise float r1 = r0 + F(v46); v35 = U(r1); }
	// 354: v_mov_b32_e32 v31, 1.0
	if (ex) { v31 = 0x3f800000u; }
	// 355: v_mac_f32_e32 v42, v12, v30
	if (ex) { precise float r0 = F(v12) * F(v30); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 356: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	ex = ex && (F(s74) < F(v29)); // 357: v_cmpx_lt_f32_e32 s74, v29
	// 359: s_load_dword vcc_lo, s[64:65], 0x12c
	s106 = ubo(33);
	// 360: s_load_dwordx4 s[0:3], s[64:65], 0x110
	s0 = ubo(34);
	s1 = ubo(35);
	s2 = ubo(36);
	// 362: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 363: v_mov_b32_e32 v31, s0
	if (ex) { v31 = s0; }
	// 364: v_mov_b32_e32 v30, s1
	if (ex) { v30 = s1; }
	// 365: v_mov_b32_e32 v6, s2
	if (ex) { v6 = s2; }
	ex = m80; // 366: s_mov_b64 exec, s[80:81]
	m106 = m80; // 367: s_mov_b64 vcc, s[80:81]
	// 368: v_sub_f32_e32 v29, v31, v42
	if (ex) { float r0 = esc_fsub(F(v31), F(v42)); v29 = U(r0); }
	// 369: v_sub_f32_e32 v30, v30, v8
	if (ex) { float r0 = esc_fsub(F(v30), F(v8)); v30 = U(r0); }
	// 370: v_sub_f32_e32 v31, v6, v10
	if (ex) { float r0 = esc_fsub(F(v6), F(v10)); v31 = U(r0); }
	// 371: v_sub_f32_e32 v11, v11, v35
	if (ex) { float r0 = esc_fsub(F(v11), F(v35)); v11 = U(r0); }
	// 372: v_mad_f32 v36, -v47, v18, v47
	if (ex) { precise float r0 = (-F(v47)) * F(v18); precise float r1 = r0 + F(v47); v36 = U(r1); }
	// 373: v_mad_f32 v29, v18, v29, v42
	if (ex) { precise float r0 = F(v18) * F(v29); precise float r1 = r0 + F(v42); v29 = U(r1); }
	// 374: v_mad_f32 v30, v18, v30, v8
	if (ex) { precise float r0 = F(v18) * F(v30); precise float r1 = r0 + F(v8); v30 = U(r1); }
	// 375: v_mad_f32 v31, v18, v31, v10
	if (ex) { precise float r0 = F(v18) * F(v31); precise float r1 = r0 + F(v10); v31 = U(r1); }
	// 376: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 377: v_mac_f32_e32 v35, v11, v18
	if (ex) { precise float r0 = F(v11) * F(v18); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 378: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 379: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (F(s74) < F(v28)); // 380: v_cmpx_lt_f32_e32 s74, v28
	// 382: s_load_dwordx4 s[0:3], s[64:65], 0x150
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 384: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 385: v_mov_b32_e32 v18, s1
	if (ex) { v18 = s1; }
	// 386: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 387: s_mov_b64 exec, vcc
	// 388: v_sub_f32_e32 v12, v12, v29
	if (ex) { float r0 = esc_fsub(F(v12), F(v29)); v12 = U(r0); }
	// 389: v_sub_f32_e32 v18, v18, v30
	if (ex) { float r0 = esc_fsub(F(v18), F(v30)); v18 = U(r0); }
	// 390: v_sub_f32_e32 v28, v11, v31
	if (ex) { float r0 = esc_fsub(F(v11), F(v31)); v28 = U(r0); }
	// 391: v_sub_f32_e32 v11, 0x3f4ccccd, v35
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v35)); v11 = U(r0); }
	m106 = ex && (F(s75) > F(s74)); // 392: v_cmp_gt_f32_sdwa vcc, s75, s74 src0_sel:DWORD src1_sel:DWORD
	// 393: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 394: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 395: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 396: v_mac_f32_e32 v29, v12, v17
	if (ex) { precise float r0 = F(v12) * F(v17); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 397: v_mac_f32_e32 v30, v18, v17
	if (ex) { precise float r0 = F(v18) * F(v17); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 398: v_mac_f32_e32 v31, v28, v17
	if (ex) { precise float r0 = F(v28) * F(v17); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 399: v_mac_f32_e32 v35, v11, v17
	if (ex) { precise float r0 = F(v11) * F(v17); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 400: v_mac_f32_e64 v36, v17, -v36
	if (ex) { precise float r0 = F(v17) * (-F(v36)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	bool c400 = m106; // 401: s_cbranch_vccz 28 (uniforme: vcc de dos escalares)
	if (c400) {
		// 402: s_load_dword s16, s[68:69], 0x300
		s16 = ubo(40);
		// 403: s_load_dwordx2 vcc, s[64:65], 0x198
		s106 = ubo(41);
		s107 = ubo(42);
		// 405: s_load_dword s17, s[68:69], 0x970
		s17 = ubo(43);
		// 406: s_load_dword s18, s[64:65], 0x190
		s18 = ubo(44);
		// 408: v_mad_f32 v9, s16, vcc_lo, v15
		if (ex) { precise float r0 = F(s16) * F(s106); precise float r1 = r0 + F(v15); v9 = U(r1); }
		// 409: v_mad_f32 v10, s16, vcc_hi, v16
		if (ex) { precise float r0 = F(s16) * F(s107); precise float r1 = r0 + F(v16); v10 = U(r1); }
		// 410: image_sample v[6:8], v[15:16], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v15), F(v16))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 411: v_mul_f32_sdwa v15, s17, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s17), F(s18)); v15 = U(r0); }
		// 412: image_sample v9, v[9:10], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 414: v_mul_f32_e32 v6, v15, v6
		if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v6 = U(r0); }
		// 416: v_mul_f32_e32 v10, v15, v9
		if (ex) { float r0 = esc_fmul(F(v15), F(v9)); v10 = U(r0); }
		// 417: v_mul_f32_e32 v9, v6, v9
		if (ex) { float r0 = esc_fmul(F(v6), F(v9)); v9 = U(r0); }
		// 418: v_mul_f32_e32 v6, v10, v7
		if (ex) { float r0 = esc_fmul(F(v10), F(v7)); v6 = U(r0); }
		// 419: v_mul_f32_e32 v8, v10, v8
		if (ex) { float r0 = esc_fmul(F(v10), F(v8)); v8 = U(r0); }
	}
	// 420: v_mul_f32_e32 v10, v24, v34
	if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v10 = U(r0); }
	// 421: v_mul_f32_e32 v23, v23, v34
	if (ex) { float r0 = esc_fmul(F(v23), F(v34)); v23 = U(r0); }
	// 422: v_mul_f32_e32 v14, v14, v34
	if (ex) { float r0 = esc_fmul(F(v14), F(v34)); v14 = U(r0); }
	// 423: v_interp_p1_f32_e32 v7, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 424: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 425: v_mad_f32 v15, v27, v33, v10
	if (ex) { precise float r0 = F(v27) * F(v33); precise float r1 = r0 + F(v10); v15 = U(r1); }
	// 426: v_mac_f32_e32 v23, v33, v25
	if (ex) { precise float r0 = F(v33) * F(v25); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 427: v_mac_f32_e32 v14, v33, v26
	if (ex) { precise float r0 = F(v33) * F(v26); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v7 = iattr(0, 2); // 428: v_interp_p2_f32_e32 v7, v1, attr0.z
	// 429: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 430: v_mac_f32_e32 v15, v32, v19
	if (ex) { precise float r0 = F(v32) * F(v19); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 431: v_mad_f32 v10, v20, v32, v23
	if (ex) { precise float r0 = F(v20) * F(v32); precise float r1 = r0 + F(v23); v10 = U(r1); }
	// 432: v_mac_f32_e32 v14, v32, v21
	if (ex) { precise float r0 = F(v32) * F(v21); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v16 = iattr(0, 1); // 433: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 434: v_rcp_f32_e32 v23, v7
	if (ex) { v23 = U((1.0 / flush(F(v7)))); }
	// 435: v_mul_f32_e32 v24, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v24 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 436: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 437: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(45);
	// 438: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(46);
	s1 = ubo(47);
	// 439: v_mul_f32_e32 v7, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v7 = U(r0); }
	// 440: v_mac_f32_e32 v24, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 441: v_mul_f32_e32 v23, v23, v0
	if (ex) { float r0 = esc_fmul(F(v23), F(v0)); v23 = U(r0); }
	// 443: v_mul_f32_sdwa v1, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 444: v_mul_f32_e32 v0, v9, v22
	if (ex) { float r0 = esc_fmul(F(v9), F(v22)); v0 = U(r0); }
	// 445: v_mad_f32 v25, -0.5, v7, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 446: v_mac_f32_e32 v24, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 447: v_mad_f32 v26, 0.5, v23, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 448: v_mul_f32_e32 v7, v6, v22
	if (ex) { float r0 = esc_fmul(F(v6), F(v22)); v7 = U(r0); }
	// 449: v_mul_f32_e32 v6, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v6 = U(r0); }
	// 450: v_mad_f32 v25, v3, s1, -v25
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v25)); v25 = U(r1); }
	// 451: v_rsq_f32_e32 v9, v24
	if (ex) { v9 = U(inversesqrt(flush(F(v24)))); }
	// 452: v_mad_f32 v26, s0, v2, -v26
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v26)); v26 = U(r1); }
	m2 = ex; // 453: s_mov_b64 s[2:3], exec
	// 454: v_mul_f32_e32 v15, v9, v15
	if (ex) { float r0 = esc_fmul(F(v9), F(v15)); v15 = U(r0); }
	// 455: v_mul_f32_e32 v16, v9, v14
	if (ex) { float r0 = esc_fmul(F(v9), F(v14)); v16 = U(r0); }
	// 456: v_mul_f32_e32 v8, v9, v10
	if (ex) { float r0 = esc_fmul(F(v9), F(v10)); v8 = U(r0); }
	// 457: v_mad_f32 v2, |v9|, |v10|, |v15|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v10)); precise float r1 = r0 + abs(F(v15)); v2 = U(r1); }
	// 458: v_mac_f32_e64 v2, |v14|, |v9|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v9)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 459: v_rcp_f32_e32 v9, v2
	if (ex) { v9 = U((1.0 / flush(F(v2)))); }
	// 460: v_mul_f32_e32 v10, v9, v16
	if (ex) { float r0 = esc_fmul(F(v9), F(v16)); v10 = U(r0); }
	// 461: v_mul_f32_e32 v14, v9, v15
	if (ex) { float r0 = esc_fmul(F(v9), F(v15)); v14 = U(r0); }
	// 462: v_mul_f32_e32 v9, v9, v8
	if (ex) { float r0 = esc_fmul(F(v9), F(v8)); v9 = U(r0); }
	// 463: v_mov_b32_e32 v8, v14
	if (ex) { v8 = v14; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 464: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 466: v_cmp_le_f32_e32 vcc, 0, v14
	// 467: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 468: v_add_f32_sdwa v10, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v10 = U(r0); }
	// 469: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 470: v_cmp_le_f32_e32 vcc, 0, v9
	// 471: v_cndmask_b32_sdwa v9, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v10))) : v10); }
	ex = m2; // 472: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 473: s_bfm_b32 vcc_lo, 4, 20
	// 474: v_max_f32_sdwa v13, 0, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v13)), 0.0, 1.0); v13 = U(cl); }
	// 475: v_max_f32_sdwa v14, 0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v36)), 0.0, 1.0); v14 = U(cl); }
	// 476: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 477: v_log_f32_sdwa v15, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v31))))); }
	// 478: v_log_f32_sdwa v10, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v30))))); }
	// 479: v_mad_f32 v16, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 480: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 481: v_mad_f32 v17, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 482: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 483: v_add_f32_sdwa v13, |v19|, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v19)), abs(F(v20))); v13 = U(r0); }
	// 484: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 485: v_cvt_u32_f32_e32 v9, v14
	if (ex) { v9 = cvt_u32(F(v14)); }
	// 486: v_cvt_u32_f32_e32 v14, v17
	if (ex) { v14 = cvt_u32(F(v17)); }
	// 487: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 488: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 489: v_lshl_or_b32 v23, v16, 4, 1
	if (ex) { v23 = ((v16 << (0x00000004u & 31u)) | 0x00000001u); }
	// 490: v_mul_f32_e32 v22, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v22 = U(r0); }
	// 491: v_mul_f32_e32 v16, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v16 = U(r0); }
	// 492: v_log_f32_sdwa v17, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v29))))); }
	// 493: v_add_f32_sdwa v18, v13, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v21))); v18 = U(r0); }
	// 494: v_and_b32_e32 v23, 0xfffff0ff, v23
	if (ex) { v23 = (0xfffff0ffu & v23); }
	// 495: v_and_b32_e32 v10, 0xfff, v14
	if (ex) { v10 = (0x00000fffu & v14); }
	// 496: v_mad_f32 v12, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 497: v_mul_f32_e32 v5, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v5 = U(r0); }
	// 498: v_cvt_pk_u8_f32 v13, v22, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v22), 0x00000003u, 0x00000000u); }
	// 499: v_lshl_or_b32 v15, v9, 8, v23
	if (ex) { v15 = ((v9 << (0x00000008u & 31u)) | v23); }
	// 500: v_exp_f32_e32 v9, v16
	if (ex) { v9 = U(exp2(flush(F(v16)))); }
	// 501: v_mul_f32_e32 v14, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v14 = U(r0); }
	// 502: v_rcp_f32_e32 v8, v18
	if (ex) { v8 = U((1.0 / flush(F(v18)))); }
	// 503: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 504: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 505: v_lshlrev_b32_e32 v10, 12, v10
	if (ex) { v10 = (v10 << (0x0000000cu & 31u)); }
	// 506: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 507: v_max_f32_sdwa v11, 0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v35)), 0.0, 1.0); v11 = U(cl); }
	// 508: v_cvt_pk_u8_f32 v5, v5, 2, v13
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v13); }
	// 509: v_mul_f32_e32 v13, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v13 = U(r0); }
	// 510: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 511: v_mul_f32_e32 v9, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v9 = U(r0); }
	// 512: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 513: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 514: v_and_or_b32 v10, 0xfff, v12, v10
	if (ex) { v10 = ((0x00000fffu & v12) | v10); }
	// 515: v_mul_f32_e32 v12, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v12 = U(r0); }
	// 516: v_cvt_pk_u8_f32 v13, v13, 1, v5
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v5); }
	// 517: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 518: v_mul_f32_e32 v11, v8, v19
	if (ex) { float r0 = esc_fmul(F(v8), F(v19)); v11 = U(r0); }
	// 519: v_cvt_pk_u8_f32 v4, v4, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000003u, v15); }
	// 520: v_cvt_pk_u8_f32 v5, v12, 3, v10
	if (ex) { v5 = cvt_pk_u8(F(v12), 0x00000003u, v10); }
	// 521: v_mul_f32_e32 v10, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v10 = U(r0); }
	// 522: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 523: v_mov_b32_e32 v12, v11
	if (ex) { v12 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 524: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 526: v_cmp_le_f32_e32 vcc, 0, v11
	// 527: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 528: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 529: v_cmp_le_f32_e32 vcc, 0, v10
	// 530: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 531: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 532: s_mov_b64 exec, s[2:3]
	// 533: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 534: v_mul_f32_e32 v7, 0x3a83126f, v7
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v7)); v7 = U(r0); }
	// 535: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 536: v_max_f32_sdwa v11, 0, v1 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v1)), 0.0, 1.0); v11 = U(cl); }
	// 537: v_mul_f32_e32 v0, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v0 = U(r0); }
	// 538: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 539: v_mul_f32_e32 v1, 0x3a83126f, v6
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v6)); v1 = U(r0); }
	// 540: v_mad_f32 v6, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 541: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 542: v_cvt_pkrtz_f16_f32_e32 v0, v0, v7
	if (ex) { v0 = pkrtz(F(v0), F(v7)); }
	// 543: v_cvt_u32_f32_sdwa v7, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v7 = (v7 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 544: v_cvt_pkrtz_f16_f32_e64 v1, v1, 0
	if (ex) { v1 = pkrtz(F(v1), F(0x00000000u)); }
	// 545: v_cvt_u32_f32_e32 v3, v6
	if (ex) { v3 = cvt_u32(F(v6)); }
	// 546: v_cvt_u32_f32_e32 v6, v10
	if (ex) { v6 = cvt_u32(F(v10)); }
	// 547: v_cvt_pkrtz_f16_f32_e32 v2, v26, v25
	if (ex) { v2 = pkrtz(F(v26), F(v25)); }
	// 548: v_lshlrev_b32_sdwa v7, 8, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v7 = (((v7 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 549: v_and_or_b32 v3, 0xff, v3, v7
	if (ex) { v3 = ((0x000000ffu & v3) | v7); }
	// 550: v_lshl_or_b32 v3, v6, 16, v3
	if (ex) { v3 = ((v6 << (0x00000010u & 31u)) | v3); }
	// 551: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m66; // 552: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 553: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 554: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 555: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 556: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 557: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v0, v1, 0u, 0u); // 558: exp mrt5 v0, v0, v1, v1 done compr
}
