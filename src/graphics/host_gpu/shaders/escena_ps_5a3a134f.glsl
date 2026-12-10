// GENERADO por tools/rn/escena/gen.py desde 5a3a134f0603384d (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 5: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 9: s_load_dwordx2 s[12:13], s[26:27], 0x98
	s12 = ubo(0);
	s13 = ubo(1);
	// 10: s_load_dword vcc_lo, s[26:27], 0x88
	s106 = ubo(2);
	// 11: s_load_dword s32, s[26:27], 0x38
	s32 = ubo(3);
	m24 = ex; // 12: s_mov_b64 s[24:25], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	if (ex) v39 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v39, p0, attr1.z
	if (ex) v41 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v41, p10, attr1.z
	if (ex) v11 = imov(1, 3, 2); // 16: v_interp_mov_f32_e32 v11, p0, attr1.w
	if (ex) v25 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v25, p10, attr1.w
	if (ex) v40 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v40, p20, attr1.z
	if (ex) v12 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v12, p20, attr1.w
	// 20: v_fma_mix_f32 v7, 1.0, v41, -v39 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v41 >> 16u)), (-f16tof32((v39 >> 16u)))); v7 = U(r0); }
	// 22: v_rcp_f32_e32 v9, vcc_lo
	if (ex) { v9 = U((1.0 / flush(F(s106)))); }
	// 23: v_fma_mix_f32 v8, 1.0, v25, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v11))); v8 = U(r0); }
	// 24: v_fma_mix_f32 v5, 1.0, v40, -v39 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v40 >> 16u)), (-f16tof32((v39 >> 16u)))); v5 = U(r0); }
	// 25: v_fma_mix_f32 v4, 1.0, v12, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v11))); v4 = U(r0); }
	// 26: v_fma_mix_f32 v7, v0, v7, v39 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v39 >> 16u))); v7 = U(r0); }
	// 27: v_max_f32_sdwa v6, vcc_hi, s12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = U(fmax_e(F(s107), F(s12))); }
	// 28: v_fma_mix_f32 v8, v0, v8, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v11)); v8 = U(r0); }
	// 29: v_mov_b32_e32 v15, 0x3f4ccccd
	if (ex) { v15 = 0x3f4ccccdu; }
	// 30: v_mov_b32_e32 v16, 1.0
	if (ex) { v16 = 0x3f800000u; }
	// 31: v_mac_f32_e32 v7, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 32: v_rcp_f32_e32 v6, v6
	if (ex) { v6 = U((1.0 / flush(F(v6)))); }
	// 33: v_mac_f32_e32 v8, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 34: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 35: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	m2 = ex; // 36: s_mov_b64 s[2:3], exec
	// 37: image_sample v[4:5], v[7:8], s[4:11], s[16:19] dmask:0x6 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[1]); v5 = U(r[2]); } }
	// 39: v_mad_f32 v5, 2.0, s13, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s13); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 40: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 41: v_mul_f32_sdwa v5, v9, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v9), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 42: v_add_f32_e32 v5, s12, v5
	if (ex) { float r0 = esc_fadd(F(s12), F(v5)); v5 = U(r0); }
	// 43: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 44: v_mul_f32_e32 v23, v6, v5
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); v23 = U(r0); }
	ex = ex && (F(s32) < F(v23)); // 45: v_cmpx_lt_f32_e32 s32, v23
	// 47: s_load_dword vcc_lo, s[26:27], 0x8c
	s106 = ubo(4);
	// 48: s_load_dwordx4 s[4:7], s[26:27], 0x70
	s4 = ubo(5);
	s5 = ubo(6);
	s6 = ubo(7);
	// 50: v_mov_b32_e32 v15, vcc_lo
	if (ex) { v15 = s106; }
	// 51: v_mov_b32_e32 v16, s4
	if (ex) { v16 = s4; }
	// 52: v_mov_b32_e32 v18, s5
	if (ex) { v18 = s5; }
	// 53: v_mov_b32_e32 v19, s6
	if (ex) { v19 = s6; }
	ex = m2; // 54: s_mov_b64 exec, s[2:3]
	// 55: s_load_dwordx2 s[4:5], s[26:27], 0xd4
	s4 = ubo(8);
	s5 = ubo(9);
	// 56: s_load_dword vcc_lo, s[26:27], 0xc8
	s106 = ubo(10);
	s107 = 0x3d4ccccdu; // 57: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 59: v_mad_f32 v6, 2.0, s5, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s5); precise float r1 = r0 + F(v4); v6 = U(r1); }
	// 60: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 61: v_max_f32_sdwa v4, vcc_hi, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s107), F(s4))); }
	// 62: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 63: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 64: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 65: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 66: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	m106 = m2; // 67: s_mov_b64 vcc, s[2:3]
	// 68: v_mul_f32_sdwa v5, v5, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v6)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 69: v_add_f32_e32 v5, s4, v5
	if (ex) { float r0 = esc_fadd(F(s4), F(v5)); v5 = U(r0); }
	// 70: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 71: v_mul_f32_e32 v24, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v24 = U(r0); }
	ex = ex && (F(s32) < F(v24)); // 72: v_cmpx_lt_f32_e32 s32, v24
	// 74: s_load_dwordx4 s[4:7], s[26:27], 0xb0
	s4 = ubo(11);
	s5 = ubo(12);
	s6 = ubo(13);
	// 76: v_mov_b32_e32 v13, s4
	if (ex) { v13 = s4; }
	// 77: v_mov_b32_e32 v17, s5
	if (ex) { v17 = s5; }
	// 78: v_mov_b32_e32 v14, s6
	if (ex) { v14 = s6; }
	ex = m106; // 79: s_mov_b64 exec, vcc
	// 80: s_load_dword s33, s[26:27], 0x100
	s33 = ubo(14);
	// 81: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	m106 = ex && (F(s33) > F(s32)); // 83: v_cmp_gt_f32_sdwa vcc, s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 84: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 85: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 88: s_load_dword s35, s[30:31], 0x300
	s35 = ubo(15);
	// 89: s_load_dword s36, s[30:31], 0x970
	s36 = ubo(16);
	bool c89 = m106; // 90: s_cbranch_vccz 26 (uniforme: vcc de dos escalares)
	if (c89) {
		// 91: s_load_dwordx2 vcc, s[26:27], 0xf8
		s106 = ubo(17);
		s107 = ubo(18);
		// 94: s_load_dword s34, s[26:27], 0xf0
		s34 = ubo(19);
		// 96: v_mad_f32 v9, s35, vcc_lo, v7
		if (ex) { precise float r0 = F(s35) * F(s106); precise float r1 = r0 + F(v7); v9 = U(r1); }
		// 97: v_mad_f32 v10, s35, vcc_hi, v8
		if (ex) { precise float r0 = F(s35) * F(s107); precise float r1 = r0 + F(v8); v10 = U(r1); }
		// 98: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 99: v_mul_f32_sdwa v20, s36, s34 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s36), F(s34)); v20 = U(r0); }
		// 100: image_sample v9, v[9:10], s[8:15], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 102: v_mul_f32_e32 v10, v20, v4
		if (ex) { float r0 = esc_fmul(F(v20), F(v4)); v10 = U(r0); }
		// 104: v_mul_f32_e32 v4, v20, v9
		if (ex) { float r0 = esc_fmul(F(v20), F(v9)); v4 = U(r0); }
		// 105: v_mul_f32_e32 v20, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v20 = U(r0); }
		// 106: v_mul_f32_e32 v21, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v21 = U(r0); }
		// 107: v_mul_f32_e32 v22, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v22 = U(r0); }
	}
	// 108: v_fma_mix_f32 v4, 1.0, v25, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v11 >> 16u)))); v4 = U(r0); }
	if (ex) v26 = imov(3, 1, 0); // 110: v_interp_mov_f32_e32 v26, p10, attr3.y
	if (ex) v25 = imov(3, 1, 1); // 111: v_interp_mov_f32_e32 v25, p20, attr3.y
	if (ex) v10 = imov(3, 0, 2); // 112: v_interp_mov_f32_e32 v10, p0, attr3.x
	// 113: v_fma_mix_f32 v29, v0, v4, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32((v11 >> 16u))); v29 = U(r0); }
	// 115: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	if (ex) v27 = imov(3, 0, 0); // 116: v_interp_mov_f32_e32 v27, p10, attr3.x
	// 117: v_fma_mix_f32 v9, 1.0, v12, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v11 >> 16u)))); v9 = U(r0); }
	if (ex) v12 = imov(3, 1, 2); // 118: v_interp_mov_f32_e32 v12, p0, attr3.y
	// 119: s_load_dword vcc_lo, s[26:27], 0x15c
	s106 = ubo(20);
	if (ex) v28 = imov(2, 0, 2); // 120: v_interp_mov_f32_e32 v28, p0, attr2.x
	// 121: v_fma_mix_f32 v30, 1.0, v27, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v10))); v30 = U(r0); }
	// 122: v_fma_mix_f32 v32, 1.0, v27, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v10 >> 16u)))); v32 = U(r0); }
	// 123: v_fma_mix_f32 v11, 1.0, v26, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v12 >> 16u)))); v11 = U(r0); }
	// 124: v_fma_mix_f32 v26, 1.0, v26, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v12))); v26 = U(r0); }
	// 125: v_mad_f32 v9, v1, v9, v29
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v29); v9 = U(r1); }
	// 126: v_fma_mix_f32 v29, 1.0, v25, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v12 >> 16u)))); v29 = U(r0); }
	// 127: v_fma_mix_f32 v32, v0, v32, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v32), f16tof32((v10 >> 16u))); v32 = U(r0); }
	// 128: v_fma_mix_f32 v31, v0, v11, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v12 >> 16u))); v31 = U(r0); }
	// 129: v_fma_mix_f32 v27, v0, v26, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v12)); v27 = U(r0); }
	if (ex) v26 = imov(3, 2, 0); // 130: v_interp_mov_f32_e32 v26, p10, attr3.z
	// 131: v_fma_mix_f32 v11, 1.0, v25, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v12))); v11 = U(r0); }
	if (ex) v25 = imov(3, 2, 2); // 132: v_interp_mov_f32_e32 v25, p0, attr3.z
	// 133: v_mad_f32 v12, v1, v29, v31
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v31); v12 = U(r1); }
	if (ex) v29 = imov(3, 0, 1); // 134: v_interp_mov_f32_e32 v29, p20, attr3.x
	// 135: v_fma_mix_f32 v31, v0, v30, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v10)); v31 = U(r0); }
	// 136: v_cvt_f32_i32_e32 v35, v28
	if (ex) { v35 = U(float(int(v28))); }
	// 137: v_fma_mix_f32 v36, 1.0, v26, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v25))); v36 = U(r0); }
	// 138: v_mul_f32_e32 v30, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v30 = U(r0); }
	// 139: v_fma_mix_f32 v33, 1.0, v29, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v10))); v33 = U(r0); }
	// 140: v_fma_mix_f32 v34, 1.0, v29, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v10 >> 16u)))); v34 = U(r0); }
	// 141: v_mad_f32 v29, v1, v11, v27
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v27); v29 = U(r1); }
	if (ex) v27 = imov(3, 2, 1); // 142: v_interp_mov_f32_e32 v27, p20, attr3.z
	// 143: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 144: v_mad_f32 v10, v1, v33, v31
	if (ex) { precise float r0 = F(v1) * F(v33); precise float r1 = r0 + F(v31); v10 = U(r1); }
	// 145: v_fma_mix_f32 v31, v0, v36, v25 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v25)); v31 = U(r0); }
	// 146: v_mad_f32 v11, v1, v34, v32
	if (ex) { precise float r0 = F(v1) * F(v34); precise float r1 = r0 + F(v32); v11 = U(r1); }
	// 147: v_fma_mix_f32 v33, 1.0, v27, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v25))); v33 = U(r0); }
	// 149: v_rcp_f32_e32 v32, vcc_lo
	if (ex) { v32 = U((1.0 / flush(F(s106)))); }
	// 150: s_load_dwordx2 vcc, s[26:27], 0x170
	s106 = ubo(21);
	s107 = ubo(22);
	// 151: v_mac_f32_e64 v30, -v10, v29
	if (ex) { precise float r0 = (-F(v10)) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 152: v_mul_f32_e32 v36, v11, v29
	if (ex) { float r0 = esc_fmul(F(v11), F(v29)); v36 = U(r0); }
	// 153: v_mac_f32_e32 v31, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 155: v_mul_f32_sdwa v33, vcc_lo, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v32)); float cl = clamp(r0, 0.0, 1.0); v33 = U(cl); }
	// 156: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 157: v_mul_f32_e32 v30, v35, v30
	if (ex) { float r0 = esc_fmul(F(v35), F(v30)); v30 = U(r0); }
	s34 = 0x3f800000u; // 158: s_mov_b32 s34, 1.0
	// 159: v_mac_f32_e64 v36, -v9, v31
	if (ex) { precise float r0 = (-F(v9)) * F(v31); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 160: v_mul_f32_e32 v37, v10, v31
	if (ex) { float r0 = esc_fmul(F(v10), F(v31)); v37 = U(r0); }
	// 161: v_mul_f32_e32 v28, vcc_hi, v33
	if (ex) { float r0 = esc_fmul(F(s107), F(v33)); v28 = U(r0); }
	// 162: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 163: v_mul_f32_e32 v32, v35, v36
	if (ex) { float r0 = esc_fmul(F(v35), F(v36)); v32 = U(r0); }
	// 164: v_mac_f32_e64 v37, -v11, v12
	if (ex) { precise float r0 = (-F(v11)) * F(v12); precise float r1 = r0 + F(v37); v37 = U(r1); }
	m106 = ex && (F(s32) < F(v28)); // 165: v_cmp_lt_f32_e32 vcc, s32, v28
	// 167: v_mad_f32 v36, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 168: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 169: v_mul_f32_e32 v35, v35, v37
	if (ex) { float r0 = esc_fmul(F(v35), F(v37)); v35 = U(r0); }
	// 170: v_mul_f32_e32 v5, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v5 = U(r0); }
	// 171: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 172: v_sub_f32_e32 v37, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v37 = U(r0); }
	// 173: v_max_f32_e32 v37, 0, v37
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v37))); }
	// 174: v_add_f32_e32 v38, v37, v5
	if (ex) { float r0 = esc_fadd(F(v37), F(v5)); v38 = U(r0); }
	// 175: v_sqrt_f32_e32 v5, v37
	if (ex) { v5 = U(sqrt(flush(F(v37)))); }
	// 176: v_rsq_f32_e32 v38, v38
	if (ex) { v38 = U(inversesqrt(flush(F(v38)))); }
	// 177: v_mul_f32_e32 v37, v38, v36
	if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v37 = U(r0); }
	// 178: v_mul_f32_e32 v36, v38, v5
	if (ex) { float r0 = esc_fmul(F(v38), F(v5)); v36 = U(r0); }
	// 179: v_mul_f32_e32 v38, v38, v4
	if (ex) { float r0 = esc_fmul(F(v38), F(v4)); v38 = U(r0); }
	bool c179 = subgroupAny(m106); // 180: s_cbranch_vccz 138 (por carril: de la ola, como el emulador)
	if (c179) {
		if (ex) v4 = imov(1, 1, 2); // 181: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v33 = imov(1, 1, 0); // 182: v_interp_mov_f32_e32 v33, p10, attr1.y
		if (ex) v5 = imov(1, 1, 1); // 183: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 184: s_load_dword vcc_lo, s[30:31], 0x2d8
		s106 = ubo(23);
		// 186: v_fma_mix_f32 v41, 1.0, v41, -v39 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v41), (-f16tof32(v39))); v41 = U(r0); }
		// 187: s_load_dwordx2 s[12:13], s[26:27], 0x130
		s12 = ubo(24);
		s13 = ubo(25);
		// 188: v_fma_mix_f32 v34, 1.0, v40, -v39 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v40), (-f16tof32(v39))); v34 = U(r0); }
		// 189: v_fma_mix_f32 v40, 1.0, v33, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v4 >> 16u)))); v40 = U(r0); }
		// 190: v_fma_mix_f32 v33, 1.0, v33, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v4))); v33 = U(r0); }
		// 191: v_fma_mix_f32 v42, v0, v41, v39 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v41), f16tof32(v39)); v42 = U(r0); }
		// 192: v_fma_mix_f32 v39, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v39 = U(r0); }
		// 193: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 194: v_fma_mix_f32 v43, v0, v40, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v4 >> 16u))); v43 = U(r0); }
		// 195: v_fma_mix_f32 v4, v0, v33, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v4)); v4 = U(r0); }
		// 196: v_mac_f32_e32 v42, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 197: s_load_dwordx4 s[8:11], s[26:27], 0x120
		s8 = ubo(26);
		s9 = ubo(27);
		s10 = ubo(28);
		// 198: s_load_dword s34, s[26:27], 0x150
		s34 = ubo(29);
		// 199: v_mac_f32_e32 v43, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 200: v_mac_f32_e32 v4, v39, v1
		if (ex) { precise float r0 = F(v39) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 202: v_add_f32_e32 v42, vcc_lo, v42
		if (ex) { float r0 = esc_fadd(F(s106), F(v42)); v42 = U(r0); }
		// 203: v_mul_f32_sdwa v34, s36, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s36), F(s8)); v34 = U(r0); }
		// 204: v_mul_f32_sdwa v33, s36, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s36), F(s9)); v33 = U(r0); }
		// 205: v_mul_f32_sdwa v39, s36, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s36), F(s10)); v39 = U(r0); }
		// 206: v_sub_f32_e32 v40, vcc_lo, v42
		if (ex) { float r0 = esc_fsub(F(s106), F(v42)); v40 = U(r0); }
		// 207: s_load_dwordx2 vcc, s[30:31], 0x2d0
		s106 = ubo(30);
		s107 = ubo(31);
		// 209: v_add_f32_e32 v5, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v5 = U(r0); }
		// 210: v_add_f32_e32 v4, vcc_hi, v43
		if (ex) { float r0 = esc_fadd(F(s107), F(v43)); v4 = U(r0); }
		// 211: v_sub_f32_e32 v41, vcc_lo, v5
		if (ex) { float r0 = esc_fsub(F(s106), F(v5)); v41 = U(r0); }
		// 212: v_sub_f32_e32 v42, vcc_hi, v4
		if (ex) { float r0 = esc_fsub(F(s107), F(v4)); v42 = U(r0); }
		// 213: s_load_dwordx2 vcc, s[26:27], 0x160
		s106 = ubo(32);
		s107 = ubo(33);
		// 215: v_mad_f32 v4, s35, vcc_lo, v7
		if (ex) { precise float r0 = F(s35) * F(s106); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 216: v_mad_f32 v5, s35, vcc_hi, v8
		if (ex) { precise float r0 = F(s35) * F(s107); precise float r1 = r0 + F(v8); v5 = U(r1); }
		// 217: s_load_dwordx2 vcc, s[26:27], 0x140
		s106 = ubo(34);
		s107 = ubo(35);
		// 218: v_mul_f32_e32 v43, v41, v41
		if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v43 = U(r0); }
		// 220: v_mul_f32_e32 v44, vcc_lo, v36
		if (ex) { float r0 = esc_fmul(F(s106), F(v36)); v44 = U(r0); }
		// 221: s_load_dword vcc_lo, s[26:27], 0x138
		s106 = ubo(36);
		// 222: image_sample v[4:5], v[4:5], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx4, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 224: v_sub_f32_sdwa v45, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v45 = U(r0); }
		// 225: v_mac_f32_e32 v43, v42, v42
		if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 226: v_mac_f32_e32 v43, v40, v40
		if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 227: v_rsq_f32_e32 v46, v43
		if (ex) { v46 = U(inversesqrt(flush(F(v43)))); }
		// 228: v_mul_f32_e32 v43, v46, v41
		if (ex) { float r0 = esc_fmul(F(v46), F(v41)); v43 = U(r0); }
		// 229: v_mul_f32_e32 v41, v46, v42
		if (ex) { float r0 = esc_fmul(F(v46), F(v42)); v41 = U(r0); }
		// 230: v_mul_f32_e32 v42, v46, v40
		if (ex) { float r0 = esc_fmul(F(v46), F(v40)); v42 = U(r0); }
		// 231: v_rcp_f32_e32 v40, v45
		if (ex) { v40 = U((1.0 / flush(F(v45)))); }
		// 233: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 234: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 235: v_mul_f32_e32 v45, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v45 = U(r0); }
		// 236: v_mac_f32_e32 v45, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 237: v_sub_f32_e32 v45, 1.0, v45
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v45)); v45 = U(r0); }
		// 238: v_max_f32_e32 v45, 0, v45
		if (ex) { v45 = U(fmax_e(F(0x00000000u), F(v45))); }
		// 239: v_sqrt_f32_e32 v45, v45
		if (ex) { v45 = U(sqrt(flush(F(v45)))); }
		// 240: v_mul_f32_e32 v47, v45, v37
		if (ex) { float r0 = esc_fmul(F(v45), F(v37)); v47 = U(r0); }
		// 241: v_mul_f32_e32 v46, v45, v38
		if (ex) { float r0 = esc_fmul(F(v45), F(v38)); v46 = U(r0); }
		// 242: v_madak_f32 v45, v45, v36, 0x358637bd
		if (ex) { precise float r0 = F(v45) * F(v36); precise float r1 = r0 + F(0x358637bdu); v45 = U(r1); }
		// 243: v_mac_f32_e32 v47, v4, v44
		if (ex) { precise float r0 = F(v4) * F(v44); precise float r1 = r0 + F(v47); v47 = U(r1); }
		// 244: v_mad_f32 v44, v44, v5, v46
		if (ex) { precise float r0 = F(v44) * F(v5); precise float r1 = r0 + F(v46); v44 = U(r1); }
		// 245: v_mul_f32_e32 v5, v47, v47
		if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v5 = U(r0); }
		// 246: v_mac_f32_e32 v5, v44, v44
		if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 247: v_mac_f32_e32 v5, v45, v45
		if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 248: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 249: v_mad_f32 v46, v45, v5, -1.0
		if (ex) { precise float r0 = F(v45) * F(v5); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
		// 250: v_mul_f32_e32 v45, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v45 = U(r0); }
		// 251: v_mad_f32 v5, vcc_hi, v46, 1.0
		if (ex) { precise float r0 = F(s107) * F(v46); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 252: v_mul_f32_e32 v44, v45, v44
		if (ex) { float r0 = esc_fmul(F(v45), F(v44)); v44 = U(r0); }
		// 253: v_mul_f32_e32 v45, v45, v47
		if (ex) { float r0 = esc_fmul(F(v45), F(v47)); v45 = U(r0); }
		// 254: v_mul_f32_e32 v46, v12, v45
		if (ex) { float r0 = esc_fmul(F(v12), F(v45)); v46 = U(r0); }
		// 255: v_mul_f32_e32 v4, v31, v45
		if (ex) { float r0 = esc_fmul(F(v31), F(v45)); v4 = U(r0); }
		// 256: v_mul_f32_e32 v45, v29, v45
		if (ex) { float r0 = esc_fmul(F(v29), F(v45)); v45 = U(r0); }
		// 257: v_mac_f32_e32 v46, v44, v32
		if (ex) { precise float r0 = F(v44) * F(v32); precise float r1 = r0 + F(v46); v46 = U(r1); }
		// 258: v_mac_f32_e32 v4, v44, v30
		if (ex) { precise float r0 = F(v44) * F(v30); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 259: v_mac_f32_e32 v45, v44, v35
		if (ex) { precise float r0 = F(v44) * F(v35); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 260: v_mac_f32_e32 v46, v5, v10
		if (ex) { precise float r0 = F(v5) * F(v10); precise float r1 = r0 + F(v46); v46 = U(r1); }
		// 261: v_mac_f32_e32 v4, v5, v11
		if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 262: v_mac_f32_e32 v45, v5, v9
		if (ex) { precise float r0 = F(v5) * F(v9); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 263: v_mul_f32_e32 v5, v45, v45
		if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v5 = U(r0); }
		// 264: v_mul_f32_e32 v43, v45, v43
		if (ex) { float r0 = esc_fmul(F(v45), F(v43)); v43 = U(r0); }
		// 265: v_mac_f32_e32 v5, v46, v46
		if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 266: v_mac_f32_e32 v43, v41, v46
		if (ex) { precise float r0 = F(v41) * F(v46); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 267: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 268: v_mac_f32_e32 v43, v42, v4
		if (ex) { precise float r0 = F(v42) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 269: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 270: v_mul_f32_e32 v4, v5, v43
		if (ex) { float r0 = esc_fmul(F(v5), F(v43)); v4 = U(r0); }
		// 271: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 272: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 273: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 274: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 275: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 276: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 277: v_mul_f32_sdwa v5, v40, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v40), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 278: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 279: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 280: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 281: v_mul_f32_e32 v34, v34, v4
		if (ex) { float r0 = esc_fmul(F(v34), F(v4)); v34 = U(r0); }
		// 282: v_mul_f32_e32 v33, v33, v4
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); v33 = U(r0); }
		// 283: v_mul_f32_e32 v42, v39, v4
		if (ex) { float r0 = esc_fmul(F(v39), F(v4)); v42 = U(r0); }
	}
	// 284: v_mul_f32_e32 v4, v29, v37
	if (ex) { float r0 = esc_fmul(F(v29), F(v37)); v4 = U(r0); }
	// 285: v_mul_f32_e32 v5, v12, v37
	if (ex) { float r0 = esc_fmul(F(v12), F(v37)); v5 = U(r0); }
	// 286: v_mul_f32_e32 v29, v31, v37
	if (ex) { float r0 = esc_fmul(F(v31), F(v37)); v29 = U(r0); }
	m0 = ex; // 287: s_mov_b64 s[0:1], exec
	// 288: v_mad_f32 v12, v35, v38, v4
	if (ex) { precise float r0 = F(v35) * F(v38); precise float r1 = r0 + F(v4); v12 = U(r1); }
	// 289: v_mad_f32 v4, v32, v38, v5
	if (ex) { precise float r0 = F(v32) * F(v38); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 290: v_mac_f32_e32 v29, v38, v30
	if (ex) { precise float r0 = F(v38) * F(v30); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 291: v_mac_f32_e32 v12, v36, v9
	if (ex) { precise float r0 = F(v36) * F(v9); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 292: v_mac_f32_e32 v4, v36, v10
	if (ex) { precise float r0 = F(v36) * F(v10); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 293: v_mad_f32 v5, v11, v36, v29
	if (ex) { precise float r0 = F(v11) * F(v36); precise float r1 = r0 + F(v29); v5 = U(r1); }
	// 294: v_mul_f32_e32 v29, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v29 = U(r0); }
	// 295: v_mac_f32_e32 v29, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 296: v_mac_f32_e32 v29, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 297: v_rsq_f32_e32 v31, v29
	if (ex) { v31 = U(inversesqrt(flush(F(v29)))); }
	// 298: v_mul_f32_e32 v29, v31, v12
	if (ex) { float r0 = esc_fmul(F(v31), F(v12)); v29 = U(r0); }
	// 299: v_mul_f32_e32 v30, v31, v5
	if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v30 = U(r0); }
	// 300: v_mul_f32_e32 v12, v31, v4
	if (ex) { float r0 = esc_fmul(F(v31), F(v4)); v12 = U(r0); }
	// 301: v_mad_f32 v4, |v31|, |v4|, |v29|
	if (ex) { precise float r0 = abs(F(v31)) * abs(F(v4)); precise float r1 = r0 + abs(F(v29)); v4 = U(r1); }
	// 302: v_mac_f32_e64 v4, |v5|, |v31|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v31)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 303: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 304: v_mul_f32_e32 v5, v4, v30
	if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v5 = U(r0); }
	// 305: v_mul_f32_e32 v30, v4, v29
	if (ex) { float r0 = esc_fmul(F(v4), F(v29)); v30 = U(r0); }
	// 306: v_mul_f32_e32 v4, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v4 = U(r0); }
	// 307: v_mov_b32_e32 v29, v30
	if (ex) { v29 = v30; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 308: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v30)); // 310: v_cmp_le_f32_e32 vcc, 0, v30
	// 311: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 312: v_add_f32_sdwa v12, -1.0, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v30))); v12 = U(r0); }
	// 313: v_cndmask_b32_sdwa v29, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 314: v_cmp_le_f32_e32 vcc, 0, v4
	// 315: v_cndmask_b32_sdwa v4, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v12))) : v12); }
	ex = m0; // 316: s_mov_b64 exec, s[0:1]
	// 317: v_add_f32_sdwa v5, |v9|, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v9)), abs(F(v10))); v5 = U(r0); }
	// 318: v_add_f32_sdwa v5, v5, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v5), abs(F(v11))); v5 = U(r0); }
	// 319: v_rcp_f32_e32 v12, v5
	if (ex) { v12 = U((1.0 / flush(F(v5)))); }
	// 320: v_mul_f32_e32 v5, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v5 = U(r0); }
	// 321: v_mul_f32_e32 v9, v12, v9
	if (ex) { float r0 = esc_fmul(F(v12), F(v9)); v9 = U(r0); }
	// 322: v_mul_f32_e32 v31, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v31 = U(r0); }
	// 323: v_mov_b32_e32 v30, v9
	if (ex) { v30 = v9; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 324: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 326: v_cmp_le_f32_e32 vcc, 0, v9
	// 327: v_add_f32_sdwa v5, -1.0, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v31))); v5 = U(r0); }
	// 328: v_cndmask_b32_sdwa v30, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v31)); // 329: v_cmp_le_f32_e32 vcc, 0, v31
	// 330: v_add_f32_sdwa v5, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v5 = U(r0); }
	// 331: v_cndmask_b32_sdwa v31, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v31 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 332: s_mov_b64 exec, s[0:1]
	// 336: v_fma_mix_f32 v26, 1.0, v26, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v25 >> 16u)))); v26 = U(r0); }
	// 338: image_sample v[10:12], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v7), F(v8))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 339: image_sample v[7:9], v[7:8], s[8:15], s[20:23] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[3]); } }
	// 340: v_fma_mix_f32 v32, 1.0, v27, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v25 >> 16u)))); v32 = U(r0); }
	m106 = ex && !(F(v23) <= F(s32)); // 341: v_cmp_nle_f32_sdwa vcc, v23, s32 src0_sel:DWORD src1_sel:DWORD
	// 342: v_fma_mix_f32 v25, v0, v26, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v25 >> 16u))); v25 = U(r0); }
	// 343: v_fma_f32 v27, 0.5, v31, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v31), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 344: v_interp_p1_f32_e32 v26, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	m28 = ex && !(F(v24) <= F(s32)); // 345: v_cmp_nle_f32_sdwa s[28:29], v24, s32 src0_sel:DWORD src1_sel:DWORD
	// 346: v_cndmask_b32_e32 v5, 0, v23, vcc
	if (ex) { v5 = (m106 ? v23 : 0x00000000u); }
	// 347: v_mac_f32_e64 v25, v32, v1 clamp
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v25); float cl = clamp(r1, 0.0, 1.0); v25 = U(cl); }
	m106 = ex && !(F(v28) <= F(s32)); // 348: v_cmp_nle_f32_sdwa vcc, v28, s32 src0_sel:DWORD src1_sel:DWORD
	// 349: v_fma_f32 v32, 0.5, v30, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v30), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	if (ex) v26 = iattr(0, 2); // 350: v_interp_p2_f32_e32 v26, v1, attr0.z
	// 351: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 352: v_mad_f32 v31, 0x41700000, v25, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v31 = U(r1); }
	// 353: s_load_dwordx4 s[36:39], s[26:27], 0x50
	s36 = ubo(37);
	s37 = ubo(38);
	s38 = ubo(39);
	// 354: v_cndmask_b32_e32 v23, 0, v28, vcc
	if (ex) { v23 = (m106 ? v28 : 0x00000000u); }
	// 355: v_fma_f32 v28, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 356: s_load_dword vcc_lo, s[26:27], 0x20
	s106 = ubo(40);
	m26 = ex && !(F(s33) <= F(s32)); // 357: v_cmp_nle_f32_sdwa s[26:27], s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 359: v_mul_f32_sdwa v30, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v30 = U(r0); }
	// 360: v_rcp_f32_e32 v26, v26
	if (ex) { v26 = U((1.0 / flush(F(v26)))); }
	// 361: v_cndmask_b32_e64 v4, 0, v24, s[28:29]
	if (ex) { v4 = (m28 ? v24 : 0x00000000u); }
	// 362: v_interp_p1_f32_e32 v24, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 363: v_cvt_u32_f32_e32 v35, v31
	if (ex) { v35 = cvt_u32(F(v31)); }
	// 364: v_mad_f32 v31, 0x457ff000, v28, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v28); precise float r1 = r0 + F(0x3f000000u); v31 = U(r1); }
	// 365: v_med3_f32 v30, 1.0, v30, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v30), F(0x00000000u)), 0.0, 1.0); v30 = U(cl); }
	// 366: v_mad_f32 v28, 0x437f0000, v32, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v32); precise float r1 = r0 + F(0x3f000000u); v28 = U(r1); }
	// 367: v_fma_f32 v32, 0.5, v29, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v29), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	if (ex) v24 = iattr(0, 1); // 368: v_interp_p2_f32_e32 v24, v1, attr0.y
	// 369: v_cvt_u32_f32_e32 v31, v31
	if (ex) { v31 = cvt_u32(F(v31)); }
	// 370: v_interp_p1_f32_e32 v25, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 371: v_mad_f32 v0, 0x437f0000, v27, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 372: v_cndmask_b32_e64 v27, 0, s33, s[26:27]
	if (ex) { v27 = (m26 ? s33 : 0x00000000u); }
	// 373: v_cvt_u32_f32_e32 v28, v28
	if (ex) { v28 = cvt_u32(F(v28)); }
	// 374: v_lshl_or_b32 v35, v35, 4, 1
	if (ex) { v35 = ((v35 << (0x00000004u & 31u)) | 0x00000001u); }
	if (ex) v25 = iattr(0, 0); // 375: v_interp_p2_f32_e32 v25, v1, attr0.x
	// 376: v_mad_f32 v29, 0x41700000, v30, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v30); precise float r1 = r0 + F(0x3f000000u); v29 = U(r1); }
	// 377: v_mul_f32_e32 v36, v21, v27
	if (ex) { float r0 = esc_fmul(F(v21), F(v27)); v36 = U(r0); }
	// 378: v_and_b32_e32 v21, 0xfff, v31
	if (ex) { v21 = (0x00000fffu & v31); }
	// 379: v_mul_f32_e32 v1, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v1 = U(r0); }
	// 380: v_cvt_u32_f32_sdwa v22, v0 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v22 = (v22 & 0xff00ffffu) | ((cvt_u32(F(v0)) & 0xffu) << 16u); }
	// 381: v_and_b32_e32 v0, 0xfffff0ff, v35
	if (ex) { v0 = (0xfffff0ffu & v35); }
	// 382: v_mul_f32_e32 v35, v20, v27
	if (ex) { float r0 = esc_fmul(F(v20), F(v27)); v35 = U(r0); }
	// 383: v_mul_f32_e32 v27, v26, v24
	if (ex) { float r0 = esc_fmul(F(v26), F(v24)); v27 = U(r0); }
	// 384: v_mul_f32_e32 v25, v26, v25
	if (ex) { float r0 = esc_fmul(F(v26), F(v25)); v25 = U(r0); }
	// 385: v_lshlrev_b32_sdwa v26, 8, v22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v26 = (((v22 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 386: v_mad_f32 v22, 0x457ff000, v32, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v32); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	// 387: v_mac_f32_e32 v35, v23, v34
	if (ex) { precise float r0 = F(v23) * F(v34); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 388: v_mad_f32 v31, -0.5, v27, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v31 = U(r1); }
	// 390: v_mac_f32_e64 v19, s38, -v12
	if (ex) { precise float r0 = F(s38) * (-F(v12)); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 391: v_mul_f32_e32 v12, s38, v12
	if (ex) { float r0 = esc_fmul(F(s38), F(v12)); v12 = U(r0); }
	// 392: v_mad_f32 v30, -v11, s37, v18
	if (ex) { precise float r0 = (-F(v11)) * F(s37); precise float r1 = r0 + F(v18); v30 = U(r1); }
	// 393: v_mul_f32_e32 v24, s37, v11
	if (ex) { float r0 = esc_fmul(F(s37), F(v11)); v24 = U(r0); }
	// 395: v_sub_f32_e32 v11, v15, v7
	if (ex) { float r0 = esc_fsub(F(v15), F(v7)); v11 = U(r0); }
	// 396: v_mac_f32_e64 v16, -s36, v10
	if (ex) { precise float r0 = (-F(s36)) * F(v10); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 397: v_mac_f32_e32 v12, v19, v5
	if (ex) { precise float r0 = F(v19) * F(v5); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 398: v_mac_f32_e64 v9, v5, -v9
	if (ex) { precise float r0 = F(v5) * (-F(v9)); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 399: v_mac_f32_e32 v24, v30, v5
	if (ex) { precise float r0 = F(v30) * F(v5); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 400: v_mad_f32 v18, v5, v11, v7
	if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v7); v18 = U(r1); }
	// 401: v_mad_f32 v20, 0.5, v25, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 402: v_sub_f32_e32 v7, v14, v12
	if (ex) { float r0 = esc_fsub(F(v14), F(v12)); v7 = U(r0); }
	// 403: v_mac_f32_e64 v9, v4, -v9 clamp
	if (ex) { precise float r0 = F(v4) * (-F(v9)); precise float r1 = r0 + F(v9); float cl = clamp(r1, 0.0, 1.0); v9 = U(cl); }
	// 404: v_and_or_b32 v25, 0xff, v28, v26
	if (ex) { v25 = ((0x000000ffu & v28) | v26); }
	// 405: v_sub_f32_e32 v28, v17, v24
	if (ex) { float r0 = esc_fsub(F(v17), F(v24)); v28 = U(r0); }
	// 406: v_cvt_u32_f32_e32 v26, v29
	if (ex) { v26 = cvt_u32(F(v29)); }
	// 407: v_mac_f32_e32 v12, v7, v4
	if (ex) { precise float r0 = F(v7) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 408: v_mad_f32 v11, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 409: v_lshlrev_b32_e32 v29, 12, v21
	if (ex) { v29 = (v21 << (0x0000000cu & 31u)); }
	// 410: v_cvt_u32_f32_e32 v21, v22
	if (ex) { v21 = cvt_u32(F(v22)); }
	// 411: v_mad_f32 v27, v4, v28, v24
	if (ex) { precise float r0 = F(v4) * F(v28); precise float r1 = r0 + F(v24); v27 = U(r1); }
	// 412: v_mac_f32_e32 v36, v23, v33
	if (ex) { precise float r0 = F(v23) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 413: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 414: v_mac_f32_e32 v1, v23, v42
	if (ex) { precise float r0 = F(v23) * F(v42); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 415: s_load_dwordx2 vcc, s[30:31], 0x2a8
	s106 = ubo(41);
	s107 = ubo(42);
	// 416: v_log_f32_sdwa v27, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v27 = U(log2(flush(abs(F(v27))))); }
	s30 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 417: s_bfm_b32 s30, 4, 20
	// 418: v_lshl_or_b32 v9, v11, 8, v0
	if (ex) { v9 = ((v11 << (0x00000008u & 31u)) | v0); }
	// 419: v_mul_f32_e32 v22, 0x3a83126f, v35
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v35)); v22 = U(r0); }
	// 420: v_mul_f32_e32 v32, 0x3a83126f, v36
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v36)); v32 = U(r0); }
	// 421: v_mul_f32_e32 v17, 0x3ee8ba2e, v27
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v27)); v17 = U(r0); }
	// 422: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 423: v_or_b32_e32 v9, 0x8000, v9
	if (ex) { v9 = (0x00008000u | v9); }
	// 425: v_mad_f32 v31, v3, vcc_hi, -v31
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v31)); v31 = U(r1); }
	// 426: v_mad_f32 v20, vcc_lo, v2, -v20
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 427: v_lshl_or_b32 v25, v26, 16, v25
	if (ex) { v25 = ((v26 << (0x00000010u & 31u)) | v25); }
	// 428: v_mul_f32_e32 v2, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v2 = U(r0); }
	// 429: v_and_or_b32 v9, 0xff008ff1, v9, s30
	if (ex) { v9 = ((0xff008ff1u & v9) | s30); }
	// 430: v_and_or_b32 v26, 0xfff, v21, v29
	if (ex) { v26 = ((0x00000fffu & v21) | v29); }
	// 431: v_mul_f32_e32 v21, s36, v10
	if (ex) { float r0 = esc_fmul(F(s36), F(v10)); v21 = U(r0); }
	// 432: v_cvt_pkrtz_f16_f32_e32 v3, v22, v32
	if (ex) { v3 = pkrtz(F(v22), F(v32)); }
	// 433: v_cvt_pkrtz_f16_f32_e64 v1, v1, 0
	if (ex) { v1 = pkrtz(F(v1), F(0x00000000u)); }
	// 434: v_cvt_pkrtz_f16_f32_e32 v6, v20, v31
	if (ex) { v6 = pkrtz(F(v20), F(v31)); }
	// 435: v_and_b32_e32 v25, 0xf0ffffff, v25
	if (ex) { v25 = (0xf0ffffffu & v25); }
	// 436: v_mac_f32_e32 v21, v16, v5
	if (ex) { precise float r0 = F(v16) * F(v5); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 437: v_mad_f32 v16, v8, s34, -v8
	if (ex) { precise float r0 = F(v8) * F(s34); precise float r1 = r0 + (-F(v8)); v16 = U(r1); }
	// 438: v_cvt_pk_u8_f32 v2, v2, 3, v9
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000003u, v9); }
	// 439: v_sub_f32_e32 v13, v13, v21
	if (ex) { float r0 = esc_fsub(F(v13), F(v21)); v13 = U(r0); }
	// 440: v_mad_f32 v14, v23, v16, v8
	if (ex) { precise float r0 = F(v23) * F(v16); precise float r1 = r0 + F(v8); v14 = U(r1); }
	// 441: v_sub_f32_e32 v8, 0x3f4ccccd, v18
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v18)); v8 = U(r0); }
	// 442: v_mac_f32_e32 v21, v13, v4
	if (ex) { precise float r0 = F(v13) * F(v4); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 443: v_mul_f32_e32 v7, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v7 = U(r0); }
	// 444: v_mac_f32_e64 v18, v8, v4 clamp
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 445: v_log_f32_sdwa v8, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v12))))); }
	// 446: v_log_f32_sdwa v5, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v21))))); }
	// 447: v_cvt_pk_u8_f32 v0, v7, 3, 0
	if (ex) { v0 = cvt_pk_u8(F(v7), 0x00000003u, 0x00000000u); }
	// 448: v_exp_f32_e32 v7, v17
	if (ex) { v7 = U(exp2(flush(F(v17)))); }
	// 449: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 450: v_mul_f32_e32 v4, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v4 = U(r0); }
	// 451: v_mul_f32_e32 v11, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v11 = U(r0); }
	// 452: v_mul_f32_e32 v5, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v5 = U(r0); }
	// 453: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 454: v_cvt_pk_u8_f32 v4, v4, 3, v26
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000003u, v26); }
	// 455: v_exp_f32_e32 v7, v11
	if (ex) { v7 = U(exp2(flush(F(v11)))); }
	// 456: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 457: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 458: v_cvt_pk_u8_f32 v0, v8, 2, v0
	if (ex) { v0 = cvt_pk_u8(F(v8), 0x00000002u, v0); }
	// 459: v_cvt_pk_u8_f32 v0, v5, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v5), 0x00000001u, v0); }
	// 460: v_cvt_pk_u8_f32 v0, v7, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v7), 0x00000000u, v0); }
	ex = m24; // 461: s_mov_b64 exec, s[24:25]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 462: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 463: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 464: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v25, 0u, 0u, 0u); // 465: exp mrt3 v25, off, off, off
	if (ex) mrt4 = uvec4(v6, 0u, 0u, 0u); // 466: exp mrt4 v6, v6, off, off compr
	if (ex) mrt5 = uvec4(v3, v1, 0u, 0u); // 467: exp mrt5 v3, v3, v1, v1 done compr
}
