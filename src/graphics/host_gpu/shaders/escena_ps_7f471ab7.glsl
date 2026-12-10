// GENERADO por tools/rn/escena/gen.py desde 7f471ab792dae9ca (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 s[2:3], s[26:27], 0x94
	s2 = ubo(0);
	s3 = ubo(1);
	// 9: s_load_dword vcc_lo, s[26:27], 0x88
	s106 = ubo(2);
	s107 = 0x3d4ccccdu; // 10: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 11: s_load_dword s32, s[26:27], 0x38
	s32 = ubo(3);
	m24 = ex; // 12: s_mov_b64 s[24:25], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	if (ex) v35 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v35, p0, attr1.z
	if (ex) v37 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v37, p10, attr1.z
	if (ex) v9 = imov(1, 3, 2); // 16: v_interp_mov_f32_e32 v9, p0, attr1.w
	if (ex) v20 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v20, p10, attr1.w
	if (ex) v36 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v36, p20, attr1.z
	if (ex) v19 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v19, p20, attr1.w
	// 20: v_fma_mix_f32 v7, 1.0, v37, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v35 >> 16u)))); v7 = U(r0); }
	// 22: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 23: v_fma_mix_f32 v8, 1.0, v20, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v9))); v8 = U(r0); }
	// 24: v_fma_mix_f32 v5, 1.0, v36, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v35 >> 16u)))); v5 = U(r0); }
	// 25: v_fma_mix_f32 v6, 1.0, v19, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v9))); v6 = U(r0); }
	// 26: v_fma_mix_f32 v10, v0, v7, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v35 >> 16u))); v10 = U(r0); }
	// 27: v_max_f32_sdwa v7, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s107), F(s2))); }
	// 28: v_fma_mix_f32 v11, v0, v8, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v9)); v11 = U(r0); }
	// 29: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 30: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 31: v_mac_f32_e32 v10, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 32: v_rcp_f32_e32 v5, v7
	if (ex) { v5 = U((1.0 / flush(F(v7)))); }
	// 33: v_mac_f32_e32 v11, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 34: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	m106 = ex; // 35: s_mov_b64 vcc, exec
	// 36: image_sample v6, v[10:11], s[4:11], s[16:19] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v6 = U(r[1]); } }
	// 38: v_mad_f32 v6, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 39: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 40: v_mul_f32_sdwa v4, v4, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v6)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 41: v_add_f32_e32 v4, s2, v4
	if (ex) { float r0 = esc_fadd(F(s2), F(v4)); v4 = U(r0); }
	// 42: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 43: v_mul_f32_e32 v18, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v18 = U(r0); }
	ex = ex && (F(s32) < F(v18)); // 44: v_cmpx_lt_f32_e32 s32, v18
	// 46: s_load_dwordx4 s[4:7], s[26:27], 0x70
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	// 48: v_mov_b32_e32 v12, s4
	if (ex) { v12 = s4; }
	// 49: v_mov_b32_e32 v13, s5
	if (ex) { v13 = s5; }
	// 50: v_mov_b32_e32 v43, s6
	if (ex) { v43 = s6; }
	ex = m106; // 51: s_mov_b64 exec, vcc
	// 52: s_load_dword s33, s[26:27], 0xc0
	s33 = ubo(7);
	m106 = ex && (F(s33) > F(s32)); // 54: v_cmp_gt_f32_sdwa vcc, s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 55: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 56: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 57: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 60: s_load_dword s34, s[28:29], 0x300
	s34 = ubo(8);
	// 61: s_load_dword s35, s[28:29], 0x970
	s35 = ubo(9);
	bool c61 = m106; // 62: s_cbranch_vccz 28 (uniforme: vcc de dos escalares)
	if (c61) {
		// 63: s_load_dwordx2 vcc, s[26:27], 0xb8
		s106 = ubo(10);
		s107 = ubo(11);
		// 65: v_mad_f32 v7, s34, vcc_lo, v10
		if (ex) { precise float r0 = F(s34) * F(s106); precise float r1 = r0 + F(v10); v7 = U(r1); }
		// 66: v_mad_f32 v8, s34, vcc_hi, v11
		if (ex) { precise float r0 = F(s34) * F(s107); precise float r1 = r0 + F(v11); v8 = U(r1); }
		// 70: image_sample v[4:6], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 71: s_load_dword s36, s[26:27], 0xb0
		s36 = ubo(12);
		// 72: image_sample v7, v[7:8], s[8:15], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 74: v_mul_f32_sdwa v8, s35, s36 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s35), F(s36)); v8 = U(r0); }
		// 76: v_mul_f32_e32 v15, v8, v4
		if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v15 = U(r0); }
		// 78: v_mul_f32_e32 v4, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v4 = U(r0); }
		// 79: v_mul_f32_e32 v17, v15, v7
		if (ex) { float r0 = esc_fmul(F(v15), F(v7)); v17 = U(r0); }
		// 80: v_mul_f32_e32 v15, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v15 = U(r0); }
		// 81: v_mul_f32_e32 v16, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v16 = U(r0); }
	}
	// 82: v_fma_mix_f32 v4, 1.0, v20, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v9 >> 16u)))); v4 = U(r0); }
	if (ex) v21 = imov(3, 1, 0); // 84: v_interp_mov_f32_e32 v21, p10, attr3.y
	if (ex) v20 = imov(3, 1, 1); // 85: v_interp_mov_f32_e32 v20, p20, attr3.y
	if (ex) v8 = imov(3, 0, 2); // 86: v_interp_mov_f32_e32 v8, p0, attr3.x
	// 87: v_fma_mix_f32 v25, v0, v4, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32((v9 >> 16u))); v25 = U(r0); }
	// 89: image_sample v[4:6], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	if (ex) v23 = imov(3, 0, 0); // 90: v_interp_mov_f32_e32 v23, p10, attr3.x
	// 91: v_fma_mix_f32 v7, 1.0, v19, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v9 >> 16u)))); v7 = U(r0); }
	if (ex) v19 = imov(3, 1, 2); // 92: v_interp_mov_f32_e32 v19, p0, attr3.y
	// 93: s_load_dword vcc_lo, s[26:27], 0x11c
	s106 = ubo(13);
	if (ex) v22 = imov(2, 0, 2); // 94: v_interp_mov_f32_e32 v22, p0, attr2.x
	// 95: v_fma_mix_f32 v26, 1.0, v23, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v8 >> 16u)))); v26 = U(r0); }
	// 96: v_mad_f32 v7, v1, v7, v25
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v25); v7 = U(r1); }
	// 97: v_fma_mix_f32 v24, 1.0, v21, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v19 >> 16u)))); v24 = U(r0); }
	// 98: v_fma_mix_f32 v9, 1.0, v21, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v19))); v9 = U(r0); }
	// 99: v_fma_mix_f32 v21, 1.0, v20, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v19 >> 16u)))); v21 = U(r0); }
	// 100: v_fma_mix_f32 v20, 1.0, v20, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v19))); v20 = U(r0); }
	// 101: v_fma_mix_f32 v26, v0, v26, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v8 >> 16u))); v26 = U(r0); }
	// 102: v_fma_mix_f32 v25, v0, v24, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v19 >> 16u))); v25 = U(r0); }
	// 103: v_fma_mix_f32 v24, 1.0, v23, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v8))); v24 = U(r0); }
	// 104: v_fma_mix_f32 v27, v0, v9, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v19)); v27 = U(r0); }
	if (ex) v19 = imov(3, 2, 2); // 105: v_interp_mov_f32_e32 v19, p0, attr3.z
	// 106: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 107: v_mad_f32 v23, v1, v21, v25
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v25); v23 = U(r1); }
	if (ex) v25 = imov(3, 0, 1); // 108: v_interp_mov_f32_e32 v25, p20, attr3.x
	if (ex) v21 = imov(3, 2, 0); // 109: v_interp_mov_f32_e32 v21, p10, attr3.z
	// 110: v_fma_mix_f32 v9, v0, v24, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v8)); v9 = U(r0); }
	// 111: v_mad_f32 v24, v1, v20, v27
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v27); v24 = U(r1); }
	if (ex) v20 = imov(3, 2, 1); // 112: v_interp_mov_f32_e32 v20, p20, attr3.z
	// 113: v_fma_mix_f32 v30, 1.0, v25, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v8 >> 16u)))); v30 = U(r0); }
	// 114: v_fma_mix_f32 v29, 1.0, v21, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v19))); v29 = U(r0); }
	// 115: v_fma_mix_f32 v28, 1.0, v25, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v8))); v28 = U(r0); }
	// 116: v_mul_f32_e32 v14, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v14 = U(r0); }
	// 117: v_fma_mix_f32 v25, 1.0, v20, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v19))); v25 = U(r0); }
	// 118: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	s14 = 0x3f800000u; // 119: s_mov_b32 s14, 1.0
	// 120: v_mad_f32 v8, v1, v28, v9
	if (ex) { precise float r0 = F(v1) * F(v28); precise float r1 = r0 + F(v9); v8 = U(r1); }
	// 121: v_mad_f32 v9, v1, v30, v26
	if (ex) { precise float r0 = F(v1) * F(v30); precise float r1 = r0 + F(v26); v9 = U(r1); }
	// 122: v_fma_mix_f32 v30, v0, v29, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32(v19)); v30 = U(r0); }
	// 124: v_rcp_f32_e32 v29, vcc_lo
	if (ex) { v29 = U((1.0 / flush(F(s106)))); }
	// 125: s_load_dwordx2 vcc, s[26:27], 0x130
	s106 = ubo(14);
	s107 = ubo(15);
	// 126: v_mac_f32_e64 v14, -v8, v24
	if (ex) { precise float r0 = (-F(v8)) * F(v24); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 127: v_mul_f32_e32 v28, v9, v24
	if (ex) { float r0 = esc_fmul(F(v9), F(v24)); v28 = U(r0); }
	// 128: v_mad_f32 v25, v1, v25, v30
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v30); v25 = U(r1); }
	// 130: v_mul_f32_sdwa v29, vcc_lo, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v29)); float cl = clamp(r0, 0.0, 1.0); v29 = U(cl); }
	// 131: v_cvt_f32_i32_e32 v30, v22
	if (ex) { v30 = U(float(int(v22))); }
	// 132: v_mul_f32_e32 v31, v8, v25
	if (ex) { float r0 = esc_fmul(F(v8), F(v25)); v31 = U(r0); }
	// 133: v_mul_f32_e32 v22, vcc_hi, v29
	if (ex) { float r0 = esc_fmul(F(s107), F(v29)); v22 = U(r0); }
	// 134: v_mac_f32_e64 v28, -v7, v25
	if (ex) { precise float r0 = (-F(v7)) * F(v25); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 135: v_mul_f32_e32 v26, v30, v14
	if (ex) { float r0 = esc_fmul(F(v30), F(v14)); v26 = U(r0); }
	// 136: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 137: v_mac_f32_e64 v31, -v9, v23
	if (ex) { precise float r0 = (-F(v9)) * F(v23); precise float r1 = r0 + F(v31); v31 = U(r1); }
	m106 = ex && (F(s32) < F(v22)); // 138: v_cmp_lt_f32_e32 vcc, s32, v22
	// 139: v_mul_f32_e32 v28, v30, v28
	if (ex) { float r0 = esc_fmul(F(v30), F(v28)); v28 = U(r0); }
	// 140: v_mul_f32_e32 v30, v30, v31
	if (ex) { float r0 = esc_fmul(F(v30), F(v31)); v30 = U(r0); }
	// 142: v_mad_f32 v31, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 143: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 144: v_mul_f32_e32 v5, v31, v31
	if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v5 = U(r0); }
	// 145: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 146: v_sub_f32_e32 v32, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v32 = U(r0); }
	// 147: v_max_f32_e32 v32, 0, v32
	if (ex) { v32 = U(fmax_e(F(0x00000000u), F(v32))); }
	// 148: v_add_f32_e32 v33, v32, v5
	if (ex) { float r0 = esc_fadd(F(v32), F(v5)); v33 = U(r0); }
	// 149: v_sqrt_f32_e32 v5, v32
	if (ex) { v5 = U(sqrt(flush(F(v32)))); }
	// 150: v_rsq_f32_e32 v33, v33
	if (ex) { v33 = U(inversesqrt(flush(F(v33)))); }
	// 151: v_mul_f32_e32 v32, v33, v31
	if (ex) { float r0 = esc_fmul(F(v33), F(v31)); v32 = U(r0); }
	// 152: v_mul_f32_e32 v31, v33, v5
	if (ex) { float r0 = esc_fmul(F(v33), F(v5)); v31 = U(r0); }
	// 153: v_mul_f32_e32 v33, v33, v4
	if (ex) { float r0 = esc_fmul(F(v33), F(v4)); v33 = U(r0); }
	bool c153 = subgroupAny(m106); // 154: s_cbranch_vccz 138 (por carril: de la ola, como el emulador)
	if (c153) {
		if (ex) v4 = imov(1, 1, 2); // 155: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v27 = imov(1, 1, 0); // 156: v_interp_mov_f32_e32 v27, p10, attr1.y
		// 157: v_fma_mix_f32 v29, 1.0, v37, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v35))); v29 = U(r0); }
		if (ex) v5 = imov(1, 1, 1); // 158: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 159: s_load_dword vcc_lo, s[28:29], 0x2d8
		s106 = ubo(16);
		// 161: s_load_dwordx2 s[12:13], s[26:27], 0xf0
		s12 = ubo(17);
		s13 = ubo(18);
		// 162: v_fma_mix_f32 v14, v0, v29, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v29), f16tof32(v35)); v14 = U(r0); }
		// 163: v_fma_mix_f32 v29, 1.0, v27, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v4))); v29 = U(r0); }
		// 164: v_fma_mix_f32 v34, 1.0, v36, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v35))); v34 = U(r0); }
		// 165: v_fma_mix_f32 v36, 1.0, v27, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v4 >> 16u)))); v36 = U(r0); }
		// 166: v_fma_mix_f32 v35, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v35 = U(r0); }
		// 167: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 168: s_load_dwordx4 s[8:11], s[26:27], 0xe0
		s8 = ubo(19);
		s9 = ubo(20);
		s10 = ubo(21);
		// 169: v_mac_f32_e32 v14, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 170: v_fma_mix_f32 v36, v0, v36, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v4 >> 16u))); v36 = U(r0); }
		// 171: v_fma_mix_f32 v4, v0, v29, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v29), f16tof32(v4)); v4 = U(r0); }
		// 173: v_mul_f32_sdwa v34, s35, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s35), F(s8)); v34 = U(r0); }
		// 174: v_mul_f32_sdwa v29, s35, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s35), F(s9)); v29 = U(r0); }
		// 175: v_add_f32_e32 v37, vcc_lo, v14
		if (ex) { float r0 = esc_fadd(F(s106), F(v14)); v37 = U(r0); }
		// 176: v_mac_f32_e32 v36, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 177: v_mac_f32_e32 v4, v35, v1
		if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 178: v_mul_f32_sdwa v27, s35, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s35), F(s10)); v27 = U(r0); }
		// 179: s_load_dword s14, s[26:27], 0x110
		s14 = ubo(22);
		// 180: v_sub_f32_e32 v35, vcc_lo, v37
		if (ex) { float r0 = esc_fsub(F(s106), F(v37)); v35 = U(r0); }
		// 181: s_load_dwordx2 vcc, s[28:29], 0x2d0
		s106 = ubo(23);
		s107 = ubo(24);
		// 183: v_add_f32_e32 v4, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v4 = U(r0); }
		// 184: v_add_f32_e32 v5, vcc_hi, v36
		if (ex) { float r0 = esc_fadd(F(s107), F(v36)); v5 = U(r0); }
		// 185: v_sub_f32_e32 v36, vcc_lo, v4
		if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v36 = U(r0); }
		// 186: v_sub_f32_e32 v37, vcc_hi, v5
		if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v37 = U(r0); }
		// 187: s_load_dwordx2 vcc, s[26:27], 0x120
		s106 = ubo(25);
		s107 = ubo(26);
		// 189: v_mad_f32 v4, s34, vcc_lo, v10
		if (ex) { precise float r0 = F(s34) * F(s106); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 190: v_mad_f32 v5, s34, vcc_hi, v11
		if (ex) { precise float r0 = F(s34) * F(s107); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 191: s_load_dwordx2 vcc, s[26:27], 0x100
		s106 = ubo(27);
		s107 = ubo(28);
		// 193: v_mul_f32_e32 v39, vcc_lo, v31
		if (ex) { float r0 = esc_fmul(F(s106), F(v31)); v39 = U(r0); }
		// 194: s_load_dword vcc_lo, s[26:27], 0xf8
		s106 = ubo(29);
		// 196: v_sub_f32_sdwa v40, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v40 = U(r0); }
		// 197: image_sample v[4:5], v[4:5], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx4, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 198: v_mul_f32_e32 v38, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v38 = U(r0); }
		// 199: v_mac_f32_e32 v38, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 200: v_mac_f32_e32 v38, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 201: v_rsq_f32_e32 v41, v38
		if (ex) { v41 = U(inversesqrt(flush(F(v38)))); }
		// 202: v_mul_f32_e32 v38, v41, v36
		if (ex) { float r0 = esc_fmul(F(v41), F(v36)); v38 = U(r0); }
		// 203: v_mul_f32_e32 v36, v41, v37
		if (ex) { float r0 = esc_fmul(F(v41), F(v37)); v36 = U(r0); }
		// 204: v_mul_f32_e32 v37, v41, v35
		if (ex) { float r0 = esc_fmul(F(v41), F(v35)); v37 = U(r0); }
		// 205: v_rcp_f32_e32 v35, v40
		if (ex) { v35 = U((1.0 / flush(F(v40)))); }
		// 207: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 208: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 209: v_mul_f32_e32 v40, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v40 = U(r0); }
		// 210: v_mac_f32_e32 v40, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v40); v40 = U(r1); }
		// 211: v_sub_f32_e32 v40, 1.0, v40
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v40 = U(r0); }
		// 212: v_max_f32_e32 v40, 0, v40
		if (ex) { v40 = U(fmax_e(F(0x00000000u), F(v40))); }
		// 213: v_sqrt_f32_e32 v40, v40
		if (ex) { v40 = U(sqrt(flush(F(v40)))); }
		// 214: v_mul_f32_e32 v14, v40, v32
		if (ex) { float r0 = esc_fmul(F(v40), F(v32)); v14 = U(r0); }
		// 215: v_mul_f32_e32 v42, v40, v33
		if (ex) { float r0 = esc_fmul(F(v40), F(v33)); v42 = U(r0); }
		// 216: v_madak_f32 v40, v40, v31, 0x358637bd
		if (ex) { precise float r0 = F(v40) * F(v31); precise float r1 = r0 + F(0x358637bdu); v40 = U(r1); }
		// 217: v_mac_f32_e32 v14, v4, v39
		if (ex) { precise float r0 = F(v4) * F(v39); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 218: v_mac_f32_e32 v42, v5, v39
		if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 219: v_mul_f32_e32 v5, v14, v14
		if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v5 = U(r0); }
		// 220: v_mac_f32_e32 v5, v42, v42
		if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 221: v_mac_f32_e32 v5, v40, v40
		if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 222: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 223: v_mad_f32 v41, v40, v5, -1.0
		if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
		// 224: v_mul_f32_e32 v40, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v40 = U(r0); }
		// 225: v_mad_f32 v5, vcc_hi, v41, 1.0
		if (ex) { precise float r0 = F(s107) * F(v41); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 226: v_mul_f32_e32 v39, v40, v42
		if (ex) { float r0 = esc_fmul(F(v40), F(v42)); v39 = U(r0); }
		// 227: v_mul_f32_e32 v40, v40, v14
		if (ex) { float r0 = esc_fmul(F(v40), F(v14)); v40 = U(r0); }
		// 228: v_mul_f32_e32 v41, v23, v40
		if (ex) { float r0 = esc_fmul(F(v23), F(v40)); v41 = U(r0); }
		// 229: v_mul_f32_e32 v4, v25, v40
		if (ex) { float r0 = esc_fmul(F(v25), F(v40)); v4 = U(r0); }
		// 230: v_mul_f32_e32 v40, v24, v40
		if (ex) { float r0 = esc_fmul(F(v24), F(v40)); v40 = U(r0); }
		// 231: v_mad_f32 v14, v28, v39, v41
		if (ex) { precise float r0 = F(v28) * F(v39); precise float r1 = r0 + F(v41); v14 = U(r1); }
		// 232: v_mac_f32_e32 v4, v39, v26
		if (ex) { precise float r0 = F(v39) * F(v26); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 233: v_mac_f32_e32 v40, v39, v30
		if (ex) { precise float r0 = F(v39) * F(v30); precise float r1 = r0 + F(v40); v40 = U(r1); }
		// 234: v_mac_f32_e32 v14, v5, v8
		if (ex) { precise float r0 = F(v5) * F(v8); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 235: v_mac_f32_e32 v4, v5, v9
		if (ex) { precise float r0 = F(v5) * F(v9); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 236: v_mac_f32_e32 v40, v5, v7
		if (ex) { precise float r0 = F(v5) * F(v7); precise float r1 = r0 + F(v40); v40 = U(r1); }
		// 237: v_mul_f32_e32 v5, v40, v40
		if (ex) { float r0 = esc_fmul(F(v40), F(v40)); v5 = U(r0); }
		// 238: v_mul_f32_e32 v38, v40, v38
		if (ex) { float r0 = esc_fmul(F(v40), F(v38)); v38 = U(r0); }
		// 239: v_mac_f32_e32 v5, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 240: v_mac_f32_e32 v38, v36, v14
		if (ex) { precise float r0 = F(v36) * F(v14); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 241: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 242: v_mac_f32_e32 v38, v37, v4
		if (ex) { precise float r0 = F(v37) * F(v4); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 243: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 244: v_mul_f32_e32 v4, v5, v38
		if (ex) { float r0 = esc_fmul(F(v5), F(v38)); v4 = U(r0); }
		// 245: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 246: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 247: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 248: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 249: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 250: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 251: v_mul_f32_sdwa v5, v35, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v35), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 252: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 253: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 254: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 255: v_mul_f32_e32 v34, v34, v4
		if (ex) { float r0 = esc_fmul(F(v34), F(v4)); v34 = U(r0); }
		// 256: v_mul_f32_e32 v29, v29, v4
		if (ex) { float r0 = esc_fmul(F(v29), F(v4)); v29 = U(r0); }
		// 257: v_mul_f32_e32 v27, v27, v4
		if (ex) { float r0 = esc_fmul(F(v27), F(v4)); v27 = U(r0); }
	}
	// 258: v_mul_f32_e32 v4, v24, v32
	if (ex) { float r0 = esc_fmul(F(v24), F(v32)); v4 = U(r0); }
	// 259: v_mul_f32_e32 v5, v23, v32
	if (ex) { float r0 = esc_fmul(F(v23), F(v32)); v5 = U(r0); }
	// 260: v_mul_f32_e32 v14, v25, v32
	if (ex) { float r0 = esc_fmul(F(v25), F(v32)); v14 = U(r0); }
	m0 = ex; // 261: s_mov_b64 s[0:1], exec
	// 262: v_mad_f32 v23, v30, v33, v4
	if (ex) { precise float r0 = F(v30) * F(v33); precise float r1 = r0 + F(v4); v23 = U(r1); }
	// 263: v_mad_f32 v4, v28, v33, v5
	if (ex) { precise float r0 = F(v28) * F(v33); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 264: v_mac_f32_e32 v14, v33, v26
	if (ex) { precise float r0 = F(v33) * F(v26); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 265: v_mac_f32_e32 v23, v31, v7
	if (ex) { precise float r0 = F(v31) * F(v7); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 266: v_mac_f32_e32 v4, v31, v8
	if (ex) { precise float r0 = F(v31) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 267: v_mac_f32_e32 v14, v31, v9
	if (ex) { precise float r0 = F(v31) * F(v9); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 268: v_mul_f32_e32 v24, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v24 = U(r0); }
	// 269: v_mac_f32_e32 v24, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 270: v_mac_f32_e32 v24, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 271: v_rsq_f32_e32 v26, v24
	if (ex) { v26 = U(inversesqrt(flush(F(v24)))); }
	// 272: v_mul_f32_e32 v25, v26, v23
	if (ex) { float r0 = esc_fmul(F(v26), F(v23)); v25 = U(r0); }
	// 273: v_mul_f32_e32 v24, v26, v14
	if (ex) { float r0 = esc_fmul(F(v26), F(v14)); v24 = U(r0); }
	// 274: v_mul_f32_e32 v23, v26, v4
	if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v23 = U(r0); }
	// 275: v_mad_f32 v4, |v26|, |v4|, |v25|
	if (ex) { precise float r0 = abs(F(v26)) * abs(F(v4)); precise float r1 = r0 + abs(F(v25)); v4 = U(r1); }
	// 276: v_mac_f32_e64 v4, |v14|, |v26|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v26)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 277: v_rcp_f32_e32 v5, v4
	if (ex) { v5 = U((1.0 / flush(F(v4)))); }
	// 278: v_mul_f32_e32 v4, v5, v25
	if (ex) { float r0 = esc_fmul(F(v5), F(v25)); v4 = U(r0); }
	// 279: v_mul_f32_e32 v25, v5, v24
	if (ex) { float r0 = esc_fmul(F(v5), F(v24)); v25 = U(r0); }
	// 280: v_mul_f32_e32 v24, v5, v23
	if (ex) { float r0 = esc_fmul(F(v5), F(v23)); v24 = U(r0); }
	// 281: v_mov_b32_e32 v23, v4
	if (ex) { v23 = v4; }
	ex = ex && !(F(v25) >= F(0x00000000u)); // 282: v_cmpx_nge_f32_sdwa v25, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v4)); // 284: v_cmp_le_f32_e32 vcc, 0, v4
	// 285: v_add_f32_sdwa v5, -1.0, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v24))); v5 = U(r0); }
	// 286: v_add_f32_sdwa v4, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v4 = U(r0); }
	// 287: v_cndmask_b32_sdwa v23, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v24)); // 288: v_cmp_le_f32_e32 vcc, 0, v24
	// 289: v_cndmask_b32_sdwa v24, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = (m106 ? U((-F(v4))) : v4); }
	ex = m0; // 290: s_mov_b64 exec, s[0:1]
	// 291: v_add_f32_sdwa v4, |v7|, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v7)), abs(F(v8))); v4 = U(r0); }
	// 292: v_add_f32_sdwa v4, v4, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v9))); v4 = U(r0); }
	// 293: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 294: v_mul_f32_e32 v5, v4, v9
	if (ex) { float r0 = esc_fmul(F(v4), F(v9)); v5 = U(r0); }
	// 295: v_mul_f32_e32 v7, v4, v7
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v7 = U(r0); }
	// 296: v_mul_f32_e32 v4, v4, v8
	if (ex) { float r0 = esc_fmul(F(v4), F(v8)); v4 = U(r0); }
	// 297: v_mov_b32_e32 v25, v7
	if (ex) { v25 = v7; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 298: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 300: v_cmp_le_f32_e32 vcc, 0, v7
	// 301: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 302: v_cndmask_b32_sdwa v25, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 303: v_cmp_le_f32_e32 vcc, 0, v4
	// 304: v_add_f32_sdwa v4, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v4 = U(r0); }
	// 305: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	ex = m0; // 306: s_mov_b64 exec, s[0:1]
	// 309: image_sample v[7:9], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	m12 = ex && !(F(v22) <= F(s32)); // 310: v_cmp_nle_f32_sdwa s[12:13], v22, s32 src0_sel:DWORD src1_sel:DWORD
	// 311: v_fma_mix_f32 v26, 1.0, v21, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v19 >> 16u)))); v26 = U(r0); }
	m106 = ex && !(F(v18) <= F(s32)); // 312: v_cmp_nle_f32_sdwa vcc, v18, s32 src0_sel:DWORD src1_sel:DWORD
	// 313: v_fma_f32 v21, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 314: v_fma_f32 v24, 0.5, v24, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v24), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 315: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 319: image_sample v31, v[10:11], s[36:43], s[8:11] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v10), F(v11))); if (ex) { v31 = U(r[0]); } }
	// 320: v_cndmask_b32_e64 v10, 0, v22, s[12:13]
	if (ex) { v10 = (m12 ? v22 : 0x00000000u); }
	m12 = ex && !(F(s33) <= F(s32)); // 321: v_cmp_nle_f32_sdwa s[12:13], s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 322: v_interp_p1_f32_e32 v11, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 323: v_cndmask_b32_e32 v4, 0, v18, vcc
	if (ex) { v4 = (m106 ? v18 : 0x00000000u); }
	// 324: v_fma_mix_f32 v22, v0, v26, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v19 >> 16u))); v22 = U(r0); }
	// 325: v_fma_mix_f32 v26, 1.0, v20, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v19 >> 16u)))); v26 = U(r0); }
	// 326: s_load_dwordx4 s[20:23], s[26:27], 0x50
	s20 = ubo(30);
	s21 = ubo(31);
	s22 = ubo(32);
	if (ex) v11 = iattr(0, 2); // 327: v_interp_p2_f32_e32 v11, v1, attr0.z
	// 328: v_add_f32_sdwa v19, -1.0, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s14)); v19 = U(r0); }
	// 329: s_load_dword vcc_lo, s[26:27], 0x20
	s106 = ubo(33);
	// 330: v_mac_f32_e64 v22, v26, v1 clamp
	if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v22); float cl = clamp(r1, 0.0, 1.0); v22 = U(cl); }
	// 331: v_cndmask_b32_e64 v26, 0, s33, s[12:13]
	if (ex) { v26 = (m12 ? s33 : 0x00000000u); }
	// 332: v_interp_p1_f32_e32 v18, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 333: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 334: v_mad_f32 v30, 0x437f0000, v21, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v30 = U(r1); }
	// 335: v_fma_f32 v20, 0.5, v25, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v25), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 337: v_mul_f32_sdwa v21, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v21 = U(r0); }
	// 338: v_mad_f32 v22, 0x41700000, v22, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	if (ex) v0 = iattr(0, 0); // 339: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 340: v_mad_f32 v24, 0x457ff000, v24, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 341: v_mad_f32 v28, v10, v19, 1.0
	if (ex) { precise float r0 = F(v10) * F(v19); precise float r1 = r0 + F(0x3f800000u); v28 = U(r1); }
	// 342: v_rcp_f32_e32 v25, v11
	if (ex) { v25 = U((1.0 / flush(F(v11)))); }
	if (ex) v18 = iattr(0, 1); // 343: v_interp_p2_f32_e32 v18, v1, attr0.y
	// 344: v_mul_f32_e32 v1, v17, v26
	if (ex) { float r0 = esc_fmul(F(v17), F(v26)); v1 = U(r0); }
	// 345: v_cvt_u32_f32_sdwa v19, v30 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v19 = (v19 & 0xff00ffffu) | ((cvt_u32(F(v30)) & 0xffu) << 16u); }
	// 346: v_mad_f32 v20, 0x437f0000, v20, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 347: v_med3_f32 v21, 1.0, v21, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v21), F(0x00000000u)), 0.0, 1.0); v21 = U(cl); }
	// 348: v_cvt_u32_f32_e32 v17, v24
	if (ex) { v17 = cvt_u32(F(v24)); }
	// 349: v_mac_f32_e32 v1, v10, v34
	if (ex) { precise float r0 = F(v10) * F(v34); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 350: v_fma_f32 v24, 0.5, v23, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v23), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 351: v_mul_f32_e32 v23, 0x437f0000, v28
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v28)); v23 = U(r0); }
	// 352: v_mul_f32_e32 v15, v15, v26
	if (ex) { float r0 = esc_fmul(F(v15), F(v26)); v15 = U(r0); }
	// 353: v_mul_f32_e32 v26, v16, v26
	if (ex) { float r0 = esc_fmul(F(v16), F(v26)); v26 = U(r0); }
	// 354: v_mul_f32_e32 v11, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v11 = U(r0); }
	// 355: v_mul_f32_e32 v18, v25, v18
	if (ex) { float r0 = esc_fmul(F(v25), F(v18)); v18 = U(r0); }
	// 357: v_mac_f32_e64 v43, s22, -v9
	if (ex) { precise float r0 = F(s22) * (-F(v9)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 358: v_mul_f32_e32 v9, s22, v9
	if (ex) { float r0 = esc_fmul(F(s22), F(v9)); v9 = U(r0); }
	// 359: v_mad_f32 v1, -v8, s21, v13
	if (ex) { precise float r0 = (-F(v8)) * F(s21); precise float r1 = r0 + F(v13); v1 = U(r1); }
	// 360: v_mul_f32_e32 v25, v25, v0
	if (ex) { float r0 = esc_fmul(F(v25), F(v0)); v25 = U(r0); }
	// 361: v_mul_f32_e32 v0, s20, v7
	if (ex) { float r0 = esc_fmul(F(s20), F(v7)); v0 = U(r0); }
	// 362: v_mad_f32 v7, -s20, v7, v12
	if (ex) { precise float r0 = (-F(s20)) * F(v7); precise float r1 = r0 + F(v12); v7 = U(r1); }
	// 363: v_mac_f32_e32 v9, v43, v4
	if (ex) { precise float r0 = F(v43) * F(v4); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 364: v_lshlrev_b32_sdwa v5, 8, v19 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v5 = (((v19 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 365: v_cvt_u32_f32_e32 v16, v20
	if (ex) { v16 = cvt_u32(F(v20)); }
	// 366: v_mad_f32 v14, 0x41700000, v21, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 367: v_mac_f32_e32 v0, v7, v4
	if (ex) { precise float r0 = F(v7) * F(v4); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 368: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 369: v_cvt_u32_f32_e32 v19, v22
	if (ex) { v19 = cvt_u32(F(v22)); }
	// 370: v_and_b32_e32 v20, 0xfff, v17
	if (ex) { v20 = (0x00000fffu & v17); }
	// 371: v_mad_f32 v21, 0x457ff000, v24, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 372: v_log_f32_sdwa v22, |v0| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v22 = U(log2(flush(abs(F(v0))))); }
	// 373: v_mul_f32_e32 v9, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v9 = U(r0); }
	// 375: v_sub_f32_e32 v17, 0x3f4ccccd, v31
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v31)); v17 = U(r0); }
	// 376: v_cvt_pk_u8_f32 v23, v23, 3, 0
	if (ex) { v23 = cvt_pk_u8(F(v23), 0x00000003u, 0x00000000u); }
	// 377: v_mad_f32 v18, -0.5, v18, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 378: v_mul_f32_e32 v22, 0x3ee8ba2e, v22
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v22)); v22 = U(r0); }
	// 379: v_exp_f32_e32 v9, v9
	if (ex) { v9 = U(exp2(flush(F(v9)))); }
	// 380: v_and_or_b32 v16, 0xff, v16, v5
	if (ex) { v16 = ((0x000000ffu & v16) | v5); }
	// 381: v_cvt_u32_f32_e32 v24, v14
	if (ex) { v24 = cvt_u32(F(v14)); }
	// 382: v_lshl_or_b32 v14, v19, 4, 0x8001
	if (ex) { v14 = ((v19 << (0x00000004u & 31u)) | 0x00008001u); }
	// 383: v_lshlrev_b32_e32 v19, 12, v20
	if (ex) { v19 = (v20 << (0x0000000cu & 31u)); }
	// 384: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 385: v_cvt_u32_f32_e32 v20, v21
	if (ex) { v20 = cvt_u32(F(v21)); }
	// 386: v_exp_f32_e32 v21, v22
	if (ex) { v21 = U(exp2(flush(F(v22)))); }
	// 387: v_mac_f32_e32 v15, v10, v29
	if (ex) { precise float r0 = F(v10) * F(v29); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 388: v_mac_f32_e32 v26, v10, v27
	if (ex) { precise float r0 = F(v10) * F(v27); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 389: v_mad_f32 v10, 0.5, v25, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 390: v_cvt_pk_u8_f32 v7, v9, 2, v23
	if (ex) { v7 = cvt_pk_u8(F(v9), 0x00000002u, v23); }
	// 391: v_mac_f32_e64 v31, v17, v4 clamp
	if (ex) { precise float r0 = F(v17) * F(v4); precise float r1 = r0 + F(v31); float cl = clamp(r1, 0.0, 1.0); v31 = U(cl); }
	s14 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 392: s_bfm_b32 s14, 4, 20
	// 393: s_load_dwordx2 vcc, s[28:29], 0x2a8
	s106 = ubo(34);
	s107 = ubo(35);
	// 394: v_mul_f32_e32 v15, 0x3a83126f, v15
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v15)); v15 = U(r0); }
	// 395: v_mul_f32_e32 v5, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v5 = U(r0); }
	// 397: v_mad_f32 v3, v3, vcc_hi, -v18
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v18)); v3 = U(r1); }
	// 398: v_mad_f32 v10, vcc_lo, v2, -v10
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v10)); v10 = U(r1); }
	// 399: v_lshl_or_b32 v18, v24, 16, v16
	if (ex) { v18 = ((v24 << (0x00000010u & 31u)) | v16); }
	// 400: v_and_or_b32 v25, 0xff0080f1, v14, s14
	if (ex) { v25 = ((0xff0080f1u & v14) | s14); }
	// 401: v_mul_f32_e32 v26, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v26 = U(r0); }
	// 402: v_and_or_b32 v14, 0xfff, v20, v19
	if (ex) { v14 = ((0x00000fffu & v20) | v19); }
	// 403: v_mul_f32_e32 v17, 0x437f0000, v31
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v31)); v17 = U(r0); }
	// 404: v_mul_f32_e32 v2, 0x437f0000, v21
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v21)); v2 = U(r0); }
	// 405: v_cvt_pkrtz_f16_f32_e32 v15, v11, v15
	if (ex) { v15 = pkrtz(F(v11), F(v15)); }
	// 406: v_mul_f32_e32 v11, s21, v8
	if (ex) { float r0 = esc_fmul(F(s21), F(v8)); v11 = U(r0); }
	// 407: v_cvt_pkrtz_f16_f32_e64 v5, v5, 0
	if (ex) { v5 = pkrtz(F(v5), F(0x00000000u)); }
	// 408: v_cvt_pkrtz_f16_f32_e32 v6, v10, v3
	if (ex) { v6 = pkrtz(F(v10), F(v3)); }
	// 409: v_and_b32_e32 v3, 0xf0ffffff, v18
	if (ex) { v3 = (0xf0ffffffu & v18); }
	// 410: v_cvt_pk_u8_f32 v19, v26, 3, v25
	if (ex) { v19 = cvt_pk_u8(F(v26), 0x00000003u, v25); }
	// 411: v_mac_f32_e32 v11, v1, v4
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 412: v_cvt_pk_u8_f32 v1, v17, 3, v14
	if (ex) { v1 = cvt_pk_u8(F(v17), 0x00000003u, v14); }
	// 413: v_log_f32_sdwa v4, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v11))))); }
	// 414: v_mul_f32_e32 v4, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v4 = U(r0); }
	// 415: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 416: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 417: v_cvt_pk_u8_f32 v4, v4, 1, v7
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000001u, v7); }
	// 418: v_cvt_pk_u8_f32 v2, v2, 0, v4
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000000u, v4); }
	ex = m24; // 419: s_mov_b64 exec, s[24:25]
	if (ex) mrt0 = uvec4(v2, 0u, 0u, 0u); // 420: exp mrt0 v2, off, off, off vm
	if (ex) mrt1 = uvec4(v1, 0u, 0u, 0u); // 421: exp mrt1 v1, off, off, off
	if (ex) mrt2 = uvec4(v19, 0u, 0u, 0u); // 422: exp mrt2 v19, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 423: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v6, 0u, 0u, 0u); // 424: exp mrt4 v6, v6, off, off compr
	if (ex) mrt5 = uvec4(v15, v5, 0u, 0u); // 425: exp mrt5 v15, v15, v5, v5 done compr
}
