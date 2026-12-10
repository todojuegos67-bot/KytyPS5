// GENERADO por tools/rn/escena/gen.py desde 4b763fb69c05e319 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dword s30, s[24:25], 0x38
	s30 = ubo(0);
	// 6: s_load_dword s31, s[24:25], 0x80
	s31 = ubo(1);
	m26 = ex; // 7: s_mov_b64 s[26:27], exec
	ex = esc_exec_vivo(); // 8: s_wqm_b64 exec, exec
	if (ex) v24 = imov(1, 2, 2); // 10: v_interp_mov_f32_e32 v24, p0, attr1.z
	if (ex) v26 = imov(1, 2, 0); // 11: v_interp_mov_f32_e32 v26, p10, attr1.z
	if (ex) v16 = imov(1, 3, 2); // 12: v_interp_mov_f32_e32 v16, p0, attr1.w
	if (ex) v18 = imov(1, 3, 0); // 13: v_interp_mov_f32_e32 v18, p10, attr1.w
	if (ex) v25 = imov(1, 2, 1); // 14: v_interp_mov_f32_e32 v25, p20, attr1.z
	if (ex) v17 = imov(1, 3, 1); // 15: v_interp_mov_f32_e32 v17, p20, attr1.w
	// 16: v_fma_mix_f32 v7, 1.0, v26, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v24 >> 16u)))); v7 = U(r0); }
	m106 = ex && (F(s31) > F(s30)); // 18: v_cmp_gt_f32_sdwa vcc, s31, s30 src0_sel:DWORD src1_sel:DWORD
	// 19: v_fma_mix_f32 v6, 1.0, v18, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v16))); v6 = U(r0); }
	// 20: v_fma_mix_f32 v5, 1.0, v25, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v24 >> 16u)))); v5 = U(r0); }
	// 21: v_fma_mix_f32 v4, 1.0, v17, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v16))); v4 = U(r0); }
	// 22: v_fma_mix_f32 v7, v0, v7, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v24 >> 16u))); v7 = U(r0); }
	// 23: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 24: v_fma_mix_f32 v8, v0, v6, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v16)); v8 = U(r0); }
	// 25: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 26: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 27: v_mac_f32_e32 v7, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 29: v_mac_f32_e32 v8, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 30: s_load_dword s33, s[28:29], 0x300
	s33 = ubo(2);
	// 31: s_load_dword s32, s[28:29], 0x970
	s32 = ubo(3);
	bool c33 = m106; // 34: s_cbranch_vccz 28 (uniforme: vcc de dos escalares)
	if (c33) {
		// 35: s_load_dwordx2 vcc, s[24:25], 0x78
		s106 = ubo(4);
		s107 = ubo(5);
		// 37: v_mad_f32 v9, s33, vcc_lo, v7
		if (ex) { precise float r0 = F(s33) * F(s106); precise float r1 = r0 + F(v7); v9 = U(r1); }
		// 38: v_mad_f32 v10, s33, vcc_hi, v8
		if (ex) { precise float r0 = F(s33) * F(s107); precise float r1 = r0 + F(v8); v10 = U(r1); }
		// 42: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 43: s_load_dword s34, s[24:25], 0x70
		s34 = ubo(6);
		// 44: image_sample v9, v[9:10], s[8:15], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 46: v_mul_f32_sdwa v10, s32, s34 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s32), F(s34)); v10 = U(r0); }
		// 48: v_mul_f32_e32 v11, v10, v4
		if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v11 = U(r0); }
		// 50: v_mul_f32_e32 v4, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v4 = U(r0); }
		// 51: v_mul_f32_e32 v13, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v13 = U(r0); }
		// 52: v_mul_f32_e32 v15, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v15 = U(r0); }
		// 53: v_mul_f32_e32 v6, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v6 = U(r0); }
	}
	// 54: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 57: image_sample v14, v[7:8], s[0:7], s[16:19] dmask:0x8 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v14 = U(r[3]); } }
	// 58: s_load_dwordx2 s[8:9], s[24:25], 0xb8
	s8 = ubo(7);
	s9 = ubo(8);
	// 59: s_load_dword vcc_lo, s[24:25], 0xa8
	s106 = ubo(9);
	// 61: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 62: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 63: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 64: v_max_f32_sdwa v4, vcc_hi, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s107), F(s8))); }
	// 65: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 66: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	m10 = ex; // 67: s_mov_b64 s[10:11], exec
	// 68: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 70: v_mad_f32 v14, 2.0, s9, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s9); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 71: v_add_f32_e32 v14, -1.0, v14
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v14)); v14 = U(r0); }
	// 72: v_mul_f32_sdwa v5, v5, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v14)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 73: v_add_f32_e32 v5, s8, v5
	if (ex) { float r0 = esc_fadd(F(s8), F(v5)); v5 = U(r0); }
	// 74: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 75: v_mul_f32_e32 v14, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v14 = U(r0); }
	ex = ex && (F(s30) < F(v14)); // 76: v_cmpx_lt_f32_e32 s30, v14
	// 78: s_load_dword vcc_lo, s[24:25], 0xac
	s106 = ubo(10);
	// 79: s_load_dwordx4 s[0:3], s[24:25], 0x90
	s0 = ubo(11);
	s1 = ubo(12);
	s2 = ubo(13);
	// 81: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 82: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 83: v_mov_b32_e32 v9, s1
	if (ex) { v9 = s1; }
	// 84: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m10; // 85: s_mov_b64 exec, s[10:11]
	// 86: s_load_dword vcc_lo, s[24:25], 0x11c
	s106 = ubo(14);
	// 87: v_fma_mix_f32 v20, 1.0, v18, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v16 >> 16u)))); v20 = U(r0); }
	if (ex) v4 = imov(3, 0, 2); // 88: v_interp_mov_f32_e32 v4, p0, attr3.x
	if (ex) v5 = imov(3, 0, 1); // 89: v_interp_mov_f32_e32 v5, p20, attr3.x
	if (ex) v19 = imov(3, 0, 0); // 90: v_interp_mov_f32_e32 v19, p10, attr3.x
	// 91: v_fma_mix_f32 v18, 1.0, v17, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v16 >> 16u)))); v18 = U(r0); }
	// 92: v_fma_mix_f32 v16, v0, v20, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v16 >> 16u))); v16 = U(r0); }
	// 94: v_rcp_f32_e32 v20, vcc_lo
	if (ex) { v20 = U((1.0 / flush(F(s106)))); }
	// 95: s_load_dwordx2 vcc, s[24:25], 0x130
	s106 = ubo(15);
	s107 = ubo(16);
	// 96: v_fma_mix_f32 v17, 1.0, v19, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v4))); v17 = U(r0); }
	// 97: v_fma_mix_f32 v21, 1.0, v19, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v4 >> 16u)))); v21 = U(r0); }
	// 98: v_fma_mix_f32 v19, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v19 = U(r0); }
	// 100: v_mul_f32_sdwa v20, vcc_lo, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v20)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 101: v_mad_f32 v18, v1, v18, v16
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v16); v18 = U(r1); }
	// 102: v_fma_mix_f32 v16, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v16 = U(r0); }
	// 103: v_fma_mix_f32 v22, v0, v17, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v4)); v22 = U(r0); }
	// 104: v_fma_mix_f32 v23, v0, v21, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v4 >> 16u))); v23 = U(r0); }
	if (ex) v17 = imov(3, 2, 2); // 105: v_interp_mov_f32_e32 v17, p0, attr3.z
	// 106: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 107: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 108: v_mad_f32 v21, v1, v16, v22
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v22); v21 = U(r1); }
	// 109: v_mul_f32_e32 v16, vcc_hi, v20
	if (ex) { float r0 = esc_fmul(F(s107), F(v20)); v16 = U(r0); }
	// 110: v_mad_f32 v22, v1, v19, v23
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v23); v22 = U(r1); }
	if (ex) v20 = imov(3, 2, 0); // 111: v_interp_mov_f32_e32 v20, p10, attr3.z
	if (ex) v19 = imov(3, 2, 1); // 112: v_interp_mov_f32_e32 v19, p20, attr3.z
	// 113: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	m106 = ex && (F(s30) < F(v16)); // 114: v_cmp_lt_f32_e32 vcc, s30, v16
	s8 = 0x3f800000u; // 115: s_mov_b32 s8, 1.0
	bool c115 = subgroupAny(m106); // 116: s_cbranch_vccz 178 (por carril: de la ola, como el emulador)
	if (c115) {
		// 117: v_fma_mix_f32 v4, 1.0, v26, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v24))); v4 = U(r0); }
		// 118: s_load_dwordx2 vcc, s[24:25], 0x120
		s106 = ubo(17);
		s107 = ubo(18);
		// 120: v_mad_f32 v5, s33, vcc_hi, v8
		if (ex) { precise float r0 = F(s33) * F(s107); precise float r1 = r0 + F(v8); v5 = U(r1); }
		if (ex) v27 = imov(3, 1, 2); // 122: v_interp_mov_f32_e32 v27, p0, attr3.y
		if (ex) v31 = imov(3, 1, 0); // 123: v_interp_mov_f32_e32 v31, p10, attr3.y
		// 124: v_fma_mix_f32 v26, 1.0, v20, -v17 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v17))); v26 = U(r0); }
		// 125: v_fma_mix_f32 v30, 1.0, v19, -v17 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v17))); v30 = U(r0); }
		if (ex) v28 = imov(3, 1, 1); // 126: v_interp_mov_f32_e32 v28, p20, attr3.y
		// 127: v_fma_mix_f32 v25, 1.0, v25, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v24))); v25 = U(r0); }
		if (ex) v23 = imov(1, 1, 2); // 128: v_interp_mov_f32_e32 v23, p0, attr1.y
		// 129: v_fma_mix_f32 v38, v0, v26, v17 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v17)); v38 = U(r0); }
		if (ex) v29 = imov(1, 1, 0); // 130: v_interp_mov_f32_e32 v29, p10, attr1.y
		// 131: v_fma_mix_f32 v26, 1.0, v28, -v27 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v27))); v26 = U(r0); }
		// 132: v_fma_mix_f32 v28, 1.0, v28, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v27 >> 16u)))); v28 = U(r0); }
		if (ex) v33 = imov(1, 1, 1); // 133: v_interp_mov_f32_e32 v33, p20, attr1.y
		// 134: v_mac_f32_e32 v38, v30, v1
		if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 135: v_fma_mix_f32 v30, 1.0, v31, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v27 >> 16u)))); v30 = U(r0); }
		// 136: v_fma_mix_f32 v31, 1.0, v31, -v27 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v27))); v31 = U(r0); }
		// 137: v_fma_mix_f32 v34, 1.0, v29, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v23))); v34 = U(r0); }
		// 138: v_fma_mix_f32 v24, v0, v4, v24 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v24)); v24 = U(r0); }
		// 139: v_mad_f32 v4, s33, vcc_lo, v7
		if (ex) { precise float r0 = F(s33) * F(s106); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 140: s_load_dwordx2 vcc, s[24:25], 0x100
		s106 = ubo(19);
		s107 = ubo(20);
		// 141: v_fma_mix_f32 v39, v0, v31, v27 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v31), f16tof32(v27)); v39 = U(r0); }
		// 142: v_fma_mix_f32 v31, 1.0, v29, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v23 >> 16u)))); v31 = U(r0); }
		// 143: v_mac_f32_e32 v24, v25, v1
		if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
		// 145: image_sample v[4:5], v[4:5], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx3, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 146: v_fma_mix_f32 v25, v0, v30, v27 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v30), f16tof32((v27 >> 16u))); v25 = U(r0); }
		// 147: v_mac_f32_e32 v39, v26, v1
		if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 148: v_mul_f32_e32 v26, v21, v38
		if (ex) { float r0 = esc_fmul(F(v21), F(v38)); v26 = U(r0); }
		// 149: v_fma_mix_f32 v32, v0, v31, v23 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v31), f16tof32((v23 >> 16u))); v32 = U(r0); }
		// 150: v_fma_mix_f32 v31, v0, v34, v23 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v23)); v31 = U(r0); }
		// 151: v_mac_f32_e32 v25, v28, v1
		if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
		// 152: v_fma_mix_f32 v34, 1.0, v33, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v23))); v34 = U(r0); }
		if (ex) v30 = imov(2, 0, 2); // 153: v_interp_mov_f32_e32 v30, p0, attr2.x
		// 154: v_fma_mix_f32 v23, 1.0, v33, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v23 >> 16u)))); v23 = U(r0); }
		// 155: v_mul_f32_e32 v27, v22, v39
		if (ex) { float r0 = esc_fmul(F(v22), F(v39)); v27 = U(r0); }
		// 156: v_mac_f32_e64 v26, -v22, v25
		if (ex) { precise float r0 = (-F(v22)) * F(v25); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 157: v_mac_f32_e32 v31, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 158: v_cvt_f32_i32_e32 v30, v30
		if (ex) { v30 = U(float(int(v30))); }
		// 159: v_mad_f32 v33, v1, v23, v32
		if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v32); v33 = U(r1); }
		// 160: v_mac_f32_e64 v27, -v18, v38
		if (ex) { precise float r0 = (-F(v18)) * F(v38); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 161: v_mul_f32_e32 v28, v18, v25
		if (ex) { float r0 = esc_fmul(F(v18), F(v25)); v28 = U(r0); }
		// 162: s_load_dwordx2 s[10:11], s[24:25], 0xf0
		s10 = ubo(21);
		s11 = ubo(22);
		// 163: s_load_dwordx4 s[12:15], s[24:25], 0xe0
		s12 = ubo(23);
		s13 = ubo(24);
		s14 = ubo(25);
		// 165: v_mul_f32_sdwa v23, s32, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s32), F(s13)); v23 = U(r0); }
		// 166: v_mul_f32_e32 v29, v30, v27
		if (ex) { float r0 = esc_fmul(F(v30), F(v27)); v29 = U(r0); }
		// 167: v_mac_f32_e64 v28, -v21, v39
		if (ex) { precise float r0 = (-F(v21)) * F(v39); precise float r1 = r0 + F(v28); v28 = U(r1); }
		// 168: s_load_dword s8, s[24:25], 0x110
		s8 = ubo(26);
		// 169: v_mul_f32_e32 v28, v30, v28
		if (ex) { float r0 = esc_fmul(F(v30), F(v28)); v28 = U(r0); }
		// 170: v_mul_f32_e32 v30, v30, v26
		if (ex) { float r0 = esc_fmul(F(v30), F(v26)); v30 = U(r0); }
		// 172: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 173: v_mad_f32 v36, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
		// 174: v_mul_f32_sdwa v5, s32, s12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s32), F(s12)); v5 = U(r0); }
		// 175: v_mul_f32_e32 v26, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v26 = U(r0); }
		// 176: v_mul_f32_e32 v34, vcc_lo, v4
		if (ex) { float r0 = esc_fmul(F(s106), F(v4)); v34 = U(r0); }
		// 177: v_mul_f32_e32 v35, vcc_lo, v36
		if (ex) { float r0 = esc_fmul(F(s106), F(v36)); v35 = U(r0); }
		// 178: v_mul_f32_sdwa v4, s32, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s32), F(s14)); v4 = U(r0); }
		// 179: v_mac_f32_e32 v26, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 180: v_mul_f32_e32 v32, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v32 = U(r0); }
		// 181: v_sub_f32_e32 v36, 1.0, v26
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v26)); v36 = U(r0); }
		// 182: v_mac_f32_e32 v32, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 183: v_max_f32_e32 v36, 0, v36
		if (ex) { v36 = U(fmax_e(F(0x00000000u), F(v36))); }
		// 184: v_sqrt_f32_e32 v36, v36
		if (ex) { v36 = U(sqrt(flush(F(v36)))); }
		// 185: v_add_f32_e32 v36, 0x358637bd, v36
		if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v36)); v36 = U(r0); }
		// 186: v_mac_f32_e32 v32, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 187: v_rsq_f32_e32 v32, v32
		if (ex) { v32 = U(inversesqrt(flush(F(v32)))); }
		// 188: v_mad_f32 v37, v36, v32, -1.0
		if (ex) { precise float r0 = F(v36) * F(v32); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 189: v_mul_f32_e32 v36, vcc_hi, v32
		if (ex) { float r0 = esc_fmul(F(s107), F(v32)); v36 = U(r0); }
		// 190: v_mad_f32 v32, vcc_hi, v37, 1.0
		if (ex) { precise float r0 = F(s107) * F(v37); precise float r1 = r0 + F(0x3f800000u); v32 = U(r1); }
		// 191: s_load_dwordx2 vcc, s[28:29], 0x2d0
		s106 = ubo(27);
		s107 = ubo(28);
		// 192: v_mul_f32_e32 v34, v36, v34
		if (ex) { float r0 = esc_fmul(F(v36), F(v34)); v34 = U(r0); }
		// 194: v_add_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fadd(F(s106), F(v31)); v31 = U(r0); }
		// 195: v_mul_f32_e32 v35, v36, v35
		if (ex) { float r0 = esc_fmul(F(v36), F(v35)); v35 = U(r0); }
		// 196: v_add_f32_e32 v36, vcc_hi, v33
		if (ex) { float r0 = esc_fadd(F(s107), F(v33)); v36 = U(r0); }
		// 197: v_mul_f32_e32 v26, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v26 = U(r0); }
		// 198: v_sub_f32_e32 v27, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v27 = U(r0); }
		// 199: s_load_dword vcc_lo, s[28:29], 0x2d8
		s106 = ubo(29);
		// 200: v_sub_f32_e32 v31, vcc_hi, v36
		if (ex) { float r0 = esc_fsub(F(s107), F(v36)); v31 = U(r0); }
		// 202: v_add_f32_e32 v24, vcc_lo, v24
		if (ex) { float r0 = esc_fadd(F(s106), F(v24)); v24 = U(r0); }
		// 203: v_mul_f32_e32 v33, v25, v34
		if (ex) { float r0 = esc_fmul(F(v25), F(v34)); v33 = U(r0); }
		// 204: v_sub_f32_e32 v25, vcc_lo, v24
		if (ex) { float r0 = esc_fsub(F(s106), F(v24)); v25 = U(r0); }
		// 205: v_mac_f32_e32 v33, v35, v29
		if (ex) { precise float r0 = F(v35) * F(v29); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 206: v_mul_f32_e32 v29, v38, v34
		if (ex) { float r0 = esc_fmul(F(v38), F(v34)); v29 = U(r0); }
		// 207: v_mad_f32 v34, v30, v35, v26
		if (ex) { precise float r0 = F(v30) * F(v35); precise float r1 = r0 + F(v26); v34 = U(r1); }
		// 208: v_mul_f32_e32 v30, v27, v27
		if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v30 = U(r0); }
		// 209: s_load_dword vcc_lo, s[24:25], 0xf8
		s106 = ubo(30);
		// 211: v_sub_f32_sdwa v24, vcc_lo, s11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s11)); v24 = U(r0); }
		// 212: v_mac_f32_e32 v29, v35, v28
		if (ex) { precise float r0 = F(v35) * F(v28); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 213: v_mac_f32_e32 v34, v32, v18
		if (ex) { precise float r0 = F(v32) * F(v18); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 214: v_mac_f32_e32 v30, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 215: v_rcp_f32_e32 v24, v24
		if (ex) { v24 = U((1.0 / flush(F(v24)))); }
		// 216: v_mad_f32 v26, v22, v32, v29
		if (ex) { precise float r0 = F(v22) * F(v32); precise float r1 = r0 + F(v29); v26 = U(r1); }
		// 217: v_mad_f32 v29, v21, v32, v33
		if (ex) { precise float r0 = F(v21) * F(v32); precise float r1 = r0 + F(v33); v29 = U(r1); }
		// 218: v_mul_f32_e32 v32, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v32 = U(r0); }
		// 219: v_mac_f32_e32 v30, v25, v25
		if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 220: v_mad_f32 v28, v29, v29, v32
		if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v32); v28 = U(r1); }
		// 221: v_rsq_f32_e32 v32, v30
		if (ex) { v32 = U(inversesqrt(flush(F(v30)))); }
		// 222: v_mac_f32_e32 v28, v26, v26
		if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v28); v28 = U(r1); }
		// 223: v_mul_f32_e32 v27, v32, v27
		if (ex) { float r0 = esc_fmul(F(v32), F(v27)); v27 = U(r0); }
		// 224: v_mul_f32_e32 v31, v32, v31
		if (ex) { float r0 = esc_fmul(F(v32), F(v31)); v31 = U(r0); }
		// 225: v_mul_f32_e32 v25, v32, v25
		if (ex) { float r0 = esc_fmul(F(v32), F(v25)); v25 = U(r0); }
		// 226: v_rsq_f32_e32 v30, v28
		if (ex) { v30 = U(inversesqrt(flush(F(v28)))); }
		// 227: v_mul_f32_e32 v27, v34, v27
		if (ex) { float r0 = esc_fmul(F(v34), F(v27)); v27 = U(r0); }
		// 228: v_mac_f32_e32 v27, v31, v29
		if (ex) { precise float r0 = F(v31) * F(v29); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 229: v_mac_f32_e32 v27, v25, v26
		if (ex) { precise float r0 = F(v25) * F(v26); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 230: v_mul_f32_e32 v25, v30, v27
		if (ex) { float r0 = esc_fmul(F(v30), F(v27)); v25 = U(r0); }
		// 231: v_med3_f32 v25, 1.0, |v25|, 0
		if (ex) { v25 = U(fmed3_e(F(0x3f800000u), abs(F(v25)), F(0x00000000u))); }
		// 232: v_log_f32_e32 v25, v25
		if (ex) { v25 = U(log2(flush(F(v25)))); }
		// 233: v_mul_f32_e32 v25, s10, v25
		if (ex) { float r0 = esc_fmul(F(s10), F(v25)); v25 = U(r0); }
		// 234: v_exp_f32_e32 v25, v25
		if (ex) { v25 = U(exp2(flush(F(v25)))); }
		// 235: v_add_f32_sdwa v25, -s11, -v25 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s11)), (-F(v25))); v25 = U(r0); }
		// 236: v_add_f32_e32 v25, 1.0, v25
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v25)); v25 = U(r0); }
		// 237: v_mul_f32_sdwa v25, v24, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v24), F(v25)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
		// 238: v_madak_f32 v24, -2.0, v25, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v25); precise float r1 = r0 + F(0x40400000u); v24 = U(r1); }
		// 239: v_mul_f32_e32 v25, v25, v25
		if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v25 = U(r0); }
		// 240: v_mul_f32_e32 v24, v25, v24
		if (ex) { float r0 = esc_fmul(F(v25), F(v24)); v24 = U(r0); }
		// 241: v_mul_f32_e32 v5, v5, v24
		if (ex) { float r0 = esc_fmul(F(v5), F(v24)); v5 = U(r0); }
		// 242: v_mul_f32_e32 v23, v23, v24
		if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v23 = U(r0); }
		// 243: v_mul_f32_e32 v4, v4, v24
		if (ex) { float r0 = esc_fmul(F(v4), F(v24)); v4 = U(r0); }
	}
	// 244: v_mul_f32_e32 v24, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v24 = U(r0); }
	m0 = ex; // 245: s_mov_b64 s[0:1], exec
	// 246: v_mac_f32_e32 v24, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 247: v_mac_f32_e32 v24, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 248: v_rsq_f32_e32 v27, v24
	if (ex) { v27 = U(inversesqrt(flush(F(v24)))); }
	// 249: v_mul_f32_e32 v25, v27, v18
	if (ex) { float r0 = esc_fmul(F(v27), F(v18)); v25 = U(r0); }
	// 250: v_mul_f32_e32 v26, v27, v22
	if (ex) { float r0 = esc_fmul(F(v27), F(v22)); v26 = U(r0); }
	// 251: v_mul_f32_e32 v24, v27, v21
	if (ex) { float r0 = esc_fmul(F(v27), F(v21)); v24 = U(r0); }
	// 252: v_mad_f32 v28, |v27|, |v21|, |v25|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v21)); precise float r1 = r0 + abs(F(v25)); v28 = U(r1); }
	// 253: v_mac_f32_e64 v28, |v22|, |v27|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v27)); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 254: v_rcp_f32_e32 v28, v28
	if (ex) { v28 = U((1.0 / flush(F(v28)))); }
	// 255: v_mul_f32_e32 v26, v28, v26
	if (ex) { float r0 = esc_fmul(F(v28), F(v26)); v26 = U(r0); }
	// 256: v_mul_f32_e32 v27, v28, v25
	if (ex) { float r0 = esc_fmul(F(v28), F(v25)); v27 = U(r0); }
	// 257: v_mul_f32_e32 v25, v28, v24
	if (ex) { float r0 = esc_fmul(F(v28), F(v24)); v25 = U(r0); }
	// 258: v_mov_b32_e32 v24, v27
	if (ex) { v24 = v27; }
	ex = ex && !(F(v26) >= F(0x00000000u)); // 259: v_cmpx_nge_f32_sdwa v26, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v27)); // 261: v_cmp_le_f32_e32 vcc, 0, v27
	// 262: v_add_f32_sdwa v24, -1.0, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v25))); v24 = U(r0); }
	// 263: v_add_f32_sdwa v26, -1.0, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v27))); v26 = U(r0); }
	// 264: v_cndmask_b32_sdwa v24, v24, -v24, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = (m106 ? U((-F(v24))) : v24); }
	m106 = ex && (F(0x00000000u) <= F(v25)); // 265: v_cmp_le_f32_e32 vcc, 0, v25
	// 266: v_cndmask_b32_sdwa v25, v26, -v26, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? U((-F(v26))) : v26); }
	ex = m0; // 267: s_mov_b64 exec, s[0:1]
	// 268: v_add_f32_sdwa v26, |v18|, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v21))); v26 = U(r0); }
	// 269: v_add_f32_sdwa v26, v26, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v26), abs(F(v22))); v26 = U(r0); }
	// 270: v_rcp_f32_e32 v27, v26
	if (ex) { v27 = U((1.0 / flush(F(v26)))); }
	// 271: v_mul_f32_e32 v22, v27, v22
	if (ex) { float r0 = esc_fmul(F(v27), F(v22)); v22 = U(r0); }
	// 272: v_mul_f32_e32 v26, v27, v18
	if (ex) { float r0 = esc_fmul(F(v27), F(v18)); v26 = U(r0); }
	// 273: v_mul_f32_e32 v21, v27, v21
	if (ex) { float r0 = esc_fmul(F(v27), F(v21)); v21 = U(r0); }
	// 274: v_mov_b32_e32 v18, v26
	if (ex) { v18 = v26; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 275: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v26)); // 277: v_cmp_le_f32_e32 vcc, 0, v26
	// 278: v_add_f32_sdwa v18, -1.0, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v21))); v18 = U(r0); }
	// 279: v_add_f32_sdwa v22, -1.0, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v26))); v22 = U(r0); }
	// 280: v_cndmask_b32_sdwa v18, v18, -v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v18))) : v18); }
	m106 = ex && (F(0x00000000u) <= F(v21)); // 281: v_cmp_le_f32_e32 vcc, 0, v21
	// 282: v_cndmask_b32_sdwa v21, v22, -v22, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v22))) : v22); }
	ex = m0; // 283: s_mov_b64 exec, s[0:1]
	m106 = ex && !(F(s31) <= F(s30)); // 285: v_cmp_nle_f32_sdwa vcc, s31, s30 src0_sel:DWORD src1_sel:DWORD
	// 286: v_fma_f32 v22, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 287: v_fma_f32 v27, 0.5, v25, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v25), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 288: v_fma_mix_f32 v21, 1.0, v20, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v17 >> 16u)))); v21 = U(r0); }
	// 289: v_fma_mix_f32 v20, 1.0, v19, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v17 >> 16u)))); v20 = U(r0); }
	// 290: v_fma_f32 v19, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 291: v_cndmask_b32_sdwa v18, 0, s31, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? s31 : 0x00000000u); }
	m106 = ex && !(F(v16) <= F(s30)); // 292: v_cmp_nle_f32_sdwa vcc, v16, s30 src0_sel:DWORD src1_sel:DWORD
	// 293: v_mad_f32 v26, 0x437f0000, v22, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 294: v_mad_f32 v22, 0x437f0000, v19, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	// 295: v_mul_f32_e32 v19, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v19 = U(r0); }
	// 296: v_cndmask_b32_e32 v16, 0, v16, vcc
	if (ex) { v16 = (m106 ? v16 : 0x00000000u); }
	// 297: v_cvt_u32_f32_sdwa v25, v26 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v25 = (v25 & 0xff00ffffu) | ((cvt_u32(F(v26)) & 0xffu) << 16u); }
	// 298: v_mad_f32 v26, 0x457ff000, v27, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 299: v_fma_mix_f32 v15, v0, v21, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v17 >> 16u))); v15 = U(r0); }
	// 300: v_interp_p1_f32_e32 v17, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	m106 = ex && !(F(v14) <= F(s30)); // 301: v_cmp_nle_f32_sdwa vcc, v14, s30 src0_sel:DWORD src1_sel:DWORD
	// 302: v_lshlrev_b32_sdwa v21, 8, v25 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v21 = (((v25 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 303: v_cvt_u32_f32_e32 v26, v26
	if (ex) { v26 = cvt_u32(F(v26)); }
	// 304: v_fma_f32 v25, 0.5, v24, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v24), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	if (ex) v17 = iattr(0, 2); // 305: v_interp_p2_f32_e32 v17, v1, attr0.z
	// 306: v_interp_p1_f32_e32 v24, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 307: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 308: v_mac_f32_e64 v15, v20, v1 clamp
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
	// 309: v_and_b32_e32 v20, 0xfff, v26
	if (ex) { v20 = (0x00000fffu & v26); }
	// 310: v_cvt_u32_f32_e32 v27, v22
	if (ex) { v27 = cvt_u32(F(v22)); }
	// 311: v_mul_f32_e32 v22, v13, v18
	if (ex) { float r0 = esc_fmul(F(v13), F(v18)); v22 = U(r0); }
	if (ex) v24 = iattr(0, 1); // 312: v_interp_p2_f32_e32 v24, v1, attr0.y
	// 313: v_mul_f32_e32 v18, v6, v18
	if (ex) { float r0 = esc_fmul(F(v6), F(v18)); v18 = U(r0); }
	// 314: v_rcp_f32_e32 v6, v17
	if (ex) { v6 = U((1.0 / flush(F(v17)))); }
	if (ex) v0 = iattr(0, 0); // 315: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 316: v_mac_f32_e32 v22, v16, v5
	if (ex) { precise float r0 = F(v16) * F(v5); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 317: v_lshlrev_b32_e32 v20, 12, v20
	if (ex) { v20 = (v20 << (0x0000000cu & 31u)); }
	// 318: v_mac_f32_e32 v18, v16, v4
	if (ex) { precise float r0 = F(v16) * F(v4); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 319: v_mul_f32_e32 v4, v6, v24
	if (ex) { float r0 = esc_fmul(F(v6), F(v24)); v4 = U(r0); }
	// 320: v_cndmask_b32_e32 v1, 0, v14, vcc
	if (ex) { v1 = (m106 ? v14 : 0x00000000u); }
	// 321: v_mul_f32_e32 v5, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v5 = U(r0); }
	// 322: v_add_f32_sdwa v14, -1.0, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s8)); v14 = U(r0); }
	// 323: s_load_dwordx4 s[8:11], s[24:25], 0x50
	s8 = ubo(31);
	s9 = ubo(32);
	s10 = ubo(33);
	// 324: s_load_dwordx2 vcc, s[28:29], 0x2a8
	s106 = ubo(34);
	s107 = ubo(35);
	// 325: v_and_or_b32 v13, 0xff, v27, v21
	if (ex) { v13 = ((0x000000ffu & v27) | v21); }
	// 326: v_mad_f32 v21, 0x457ff000, v25, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 327: v_mac_f32_e32 v19, v16, v23
	if (ex) { precise float r0 = F(v16) * F(v23); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 328: v_mad_f32 v16, v16, v14, 1.0
	if (ex) { precise float r0 = F(v16) * F(v14); precise float r1 = r0 + F(0x3f800000u); v16 = U(r1); }
	// 329: v_mul_f32_e32 v17, 0x3a83126f, v18
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v18)); v17 = U(r0); }
	// 330: v_mul_f32_e32 v18, v6, v0
	if (ex) { float r0 = esc_fmul(F(v6), F(v0)); v18 = U(r0); }
	// 331: v_cvt_u32_f32_e32 v21, v21
	if (ex) { v21 = cvt_u32(F(v21)); }
	// 332: v_mul_f32_e32 v19, 0x3a83126f, v19
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v19)); v19 = U(r0); }
	// 333: v_and_or_b32 v14, 0xfff, v21, v20
	if (ex) { v14 = ((0x00000fffu & v21) | v20); }
	// 334: v_mad_f32 v20, -0.5, v4, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 335: v_cvt_pkrtz_f16_f32_e32 v0, v5, v19
	if (ex) { v0 = pkrtz(F(v5), F(v19)); }
	// 337: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 338: v_mad_f32 v8, 0.5, v18, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 339: v_mad_f32 v7, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 340: v_mul_f32_e32 v15, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v15 = U(r0); }
	// 341: v_mad_f32 v20, v3, vcc_hi, -v20
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	s107 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 342: s_bfm_b32 vcc_hi, 4, 20
	// 343: v_mad_f32 v8, vcc_lo, v2, -v8
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v8)); v8 = U(r1); }
	// 344: v_cvt_u32_f32_e32 v18, v7
	if (ex) { v18 = cvt_u32(F(v7)); }
	// 345: s_load_dword vcc_lo, s[24:25], 0x20
	s106 = ubo(36);
	// 346: v_cvt_pk_u8_f32 v7, v15, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v15), 0x00000003u, 0x00000000u); }
	// 347: v_cvt_pkrtz_f16_f32_e64 v3, v17, 0
	if (ex) { v3 = pkrtz(F(v17), F(0x00000000u)); }
	// 348: v_cvt_pkrtz_f16_f32_e32 v2, v8, v20
	if (ex) { v2 = pkrtz(F(v8), F(v20)); }
	// 350: v_mul_f32_sdwa v8, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v8 = U(r0); }
	// 351: v_lshl_or_b32 v15, v18, 4, 0x8001
	if (ex) { v15 = ((v18 << (0x00000004u & 31u)) | 0x00008001u); }
	// 352: s_load_dword vcc_lo, s[24:25], 0x60
	s106 = ubo(37);
	// 354: v_subrev_f32_e32 v12, vcc_lo, v12
	if (ex) { float r0 = esc_fsub(F(v12), F(s106)); v12 = U(r0); }
	// 355: v_med3_f32 v16, 1.0, v8, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v8), F(0x00000000u)), 0.0, 1.0); v16 = U(cl); }
	// 356: v_and_or_b32 v15, 0xff0080f1, v15, vcc_hi
	if (ex) { v15 = ((0xff0080f1u & v15) | s107); }
	// 357: v_mad_f32 v12, v1, v12, vcc_lo clamp
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v12 = U(cl); }
	// 358: v_cvt_pk_u8_f32 v8, 0, 3, v15
	if (ex) { v8 = cvt_pk_u8(F(0x00000000u), 0x00000003u, v15); }
	// 359: v_mad_f32 v15, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 360: v_mul_f32_e32 v12, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v12 = U(r0); }
	// 361: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 362: v_cvt_pk_u8_f32 v12, v12, 3, v14
	if (ex) { v12 = cvt_pk_u8(F(v12), 0x00000003u, v14); }
	// 363: v_lshl_or_b32 v13, v15, 16, v13
	if (ex) { v13 = ((v15 << (0x00000010u & 31u)) | v13); }
	// 364: v_and_b32_e32 v13, 0xf0ffffff, v13
	if (ex) { v13 = (0xf0ffffffu & v13); }
	// 366: v_mac_f32_e64 v11, s10, -v6
	if (ex) { precise float r0 = F(s10) * (-F(v6)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 367: v_mul_f32_e32 v6, s10, v6
	if (ex) { float r0 = esc_fmul(F(s10), F(v6)); v6 = U(r0); }
	// 368: v_mul_f32_e32 v14, s9, v5
	if (ex) { float r0 = esc_fmul(F(s9), F(v5)); v14 = U(r0); }
	// 369: v_mac_f32_e64 v9, s9, -v5
	if (ex) { precise float r0 = F(s9) * (-F(v5)); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 370: v_mac_f32_e64 v10, -s8, v4
	if (ex) { precise float r0 = (-F(s8)) * F(v4); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 371: v_mul_f32_e32 v4, s8, v4
	if (ex) { float r0 = esc_fmul(F(s8), F(v4)); v4 = U(r0); }
	// 372: v_mac_f32_e32 v6, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 373: v_mac_f32_e32 v14, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 374: v_mac_f32_e32 v4, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 375: v_log_f32_sdwa v5, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v6))))); }
	// 376: v_log_f32_sdwa v1, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v1 = U(log2(flush(abs(F(v14))))); }
	// 377: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 378: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 379: v_mul_f32_e32 v1, 0x3ee8ba2e, v1
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v1)); v1 = U(r0); }
	// 380: v_mul_f32_e32 v6, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v6 = U(r0); }
	// 381: v_exp_f32_e32 v4, v5
	if (ex) { v4 = U(exp2(flush(F(v5)))); }
	// 382: v_exp_f32_e32 v5, v1
	if (ex) { v5 = U(exp2(flush(F(v1)))); }
	// 383: v_exp_f32_e32 v6, v6
	if (ex) { v6 = U(exp2(flush(F(v6)))); }
	// 384: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 385: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 386: v_mul_f32_e32 v1, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v1 = U(r0); }
	// 387: v_cvt_pk_u8_f32 v4, v4, 2, v7
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, v7); }
	// 388: v_cvt_pk_u8_f32 v4, v5, 1, v4
	if (ex) { v4 = cvt_pk_u8(F(v5), 0x00000001u, v4); }
	// 389: v_cvt_pk_u8_f32 v1, v1, 0, v4
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000000u, v4); }
	ex = m26; // 390: s_mov_b64 exec, s[26:27]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 391: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v12, 0u, 0u, 0u); // 392: exp mrt1 v12, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 393: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v13, 0u, 0u, 0u); // 394: exp mrt3 v13, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 395: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v0, v3, 0u, 0u); // 396: exp mrt5 v0, v0, v3, v3 done compr
}
