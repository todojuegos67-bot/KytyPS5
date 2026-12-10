// GENERADO por tools/rn/escena/gen.py desde a8484c5cb70b9ac3 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 7: s_load_dword s8, s[28:29], 0x98
	s8 = ubo(0);
	// 8: s_load_dword vcc_hi, s[28:29], 0x88
	s107 = ubo(1);
	// 12: s_load_dword vcc_lo, s[26:27], 0x6b4
	s106 = ubo(2);
	// 13: s_load_dword s32, s[28:29], 0x38
	s32 = ubo(3);
	m30 = ex; // 14: s_mov_b64 s[30:31], exec
	ex = esc_exec_vivo(); // 15: s_wqm_b64 exec, exec
	if (ex) v10 = imov(1, 1, 2); // 16: v_interp_mov_f32_e32 v10, p0, attr1.y
	if (ex) v7 = imov(1, 1, 0); // 17: v_interp_mov_f32_e32 v7, p10, attr1.y
	if (ex) v8 = imov(1, 1, 1); // 18: v_interp_mov_f32_e32 v8, p20, attr1.y
	// 19: v_rcp_f32_e32 v5, vcc_hi
	if (ex) { v5 = U((1.0 / flush(F(s107)))); }
	// 21: v_max_f32_sdwa v4, 0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(s106))); }
	// 22: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 23: v_fma_mix_f32 v9, 1.0, v7, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v10))); v9 = U(r0); }
	// 24: v_fma_mix_f32 v11, 1.0, v7, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	// 25: v_fma_mix_f32 v7, 1.0, v8, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v10))); v7 = U(r0); }
	// 26: v_fma_mix_f32 v8, 1.0, v8, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v10 >> 16u)))); v8 = U(r0); }
	// 27: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 28: v_fma_mix_f32 v9, v0, v9, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v10)); v9 = U(r0); }
	// 29: v_fma_mix_f32 v11, v0, v11, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v10 >> 16u))); v11 = U(r0); }
	// 30: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 31: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 32: v_mov_b32_e32 v27, 1.0
	if (ex) { v27 = 0x3f800000u; }
	// 33: v_mad_f32 v10, v1, v7, v9
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v9); v10 = U(r1); }
	// 34: v_mac_f32_e32 v11, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 35: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	// 36: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 37: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	m12 = ex; // 38: s_mov_b64 s[12:13], exec
	// 39: image_sample v[7:9], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 41: v_mad_f32 v7, 2.0, s8, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s8); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 42: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 43: v_mul_f32_sdwa v5, v5, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v7)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 44: v_mul_f32_e32 v23, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v23 = U(r0); }
	ex = ex && (F(s32) < F(v23)); // 45: v_cmpx_lt_f32_e32 s32, v23
	// 47: s_load_dwordx4 s[8:11], s[28:29], 0x70
	s8 = ubo(4);
	s9 = ubo(5);
	s10 = ubo(6);
	// 48: s_load_dword vcc_lo, s[28:29], 0x8c
	s106 = ubo(7);
	// 51: image_sample v[4:6], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 52: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 53: v_mov_b32_e32 v14, s8
	if (ex) { v14 = s8; }
	// 54: v_mov_b32_e32 v15, s9
	if (ex) { v15 = s9; }
	// 55: v_mov_b32_e32 v16, s10
	if (ex) { v16 = s10; }
	// 57: v_mad_f32 v28, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 58: v_mad_f32 v29, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 59: v_mul_f32_e32 v4, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v4 = U(r0); }
	// 60: v_mac_f32_e32 v4, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 61: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 62: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 63: v_sqrt_f32_e32 v27, v4
	if (ex) { v27 = U(sqrt(flush(F(v4)))); }
	ex = m12; // 64: s_mov_b64 exec, s[12:13]
	// 65: s_load_dwordx2 s[0:1], s[28:29], 0xd8
	s0 = ubo(8);
	s1 = ubo(9);
	// 67: v_mad_f32 v9, 2.0, s1, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 68: s_load_dword vcc_lo, s[28:29], 0xc8
	s106 = ubo(10);
	// 70: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 71: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 72: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 73: v_add_f32_e32 v7, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v7 = U(r0); }
	// 74: v_max_f32_sdwa v5, vcc_hi, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s107), F(s0))); }
	// 75: v_mov_b32_e32 v17, 1.0
	if (ex) { v17 = 0x3f800000u; }
	// 76: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 77: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	// 78: v_mul_f32_sdwa v7, v4, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 79: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 80: v_add_f32_e32 v5, s0, v7
	if (ex) { float r0 = esc_fadd(F(s0), F(v7)); v5 = U(r0); }
	// 81: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 82: v_mul_f32_e32 v24, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v24 = U(r0); }
	ex = ex && (F(s32) < F(v24)); // 83: v_cmpx_lt_f32_e32 s32, v24
	// 85: s_load_dword vcc_lo, s[28:29], 0xcc
	s106 = ubo(11);
	// 86: s_load_dwordx4 s[0:3], s[28:29], 0xb0
	s0 = ubo(12);
	s1 = ubo(13);
	s2 = ubo(14);
	// 88: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	// 89: v_mov_b32_e32 v17, s0
	if (ex) { v17 = s0; }
	// 90: v_mov_b32_e32 v18, s1
	if (ex) { v18 = s1; }
	// 91: v_mov_b32_e32 v20, s2
	if (ex) { v20 = s2; }
	ex = m12; // 92: s_mov_b64 exec, s[12:13]
	// 93: s_load_dwordx2 s[0:1], s[28:29], 0x114
	s0 = ubo(15);
	s1 = ubo(16);
	// 95: v_mad_f32 v8, 2.0, s1, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 96: s_load_dword vcc_lo, s[28:29], 0x108
	s106 = ubo(17);
	// 98: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 99: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 100: v_mov_b32_e32 v19, 1.0
	if (ex) { v19 = 0x3f800000u; }
	// 101: v_add_f32_e32 v7, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v7 = U(r0); }
	// 102: v_max_f32_sdwa v5, vcc_hi, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s107), F(s0))); }
	// 103: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 104: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	m106 = m12; // 105: s_mov_b64 vcc, s[12:13]
	// 106: v_mul_f32_sdwa v7, v4, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 107: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 108: v_add_f32_e32 v5, s0, v7
	if (ex) { float r0 = esc_fadd(F(s0), F(v7)); v5 = U(r0); }
	// 109: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 110: v_mul_f32_e32 v25, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v25 = U(r0); }
	ex = ex && (F(s32) < F(v25)); // 111: v_cmpx_lt_f32_e32 s32, v25
	// 113: s_load_dwordx4 s[0:3], s[28:29], 0xf0
	s0 = ubo(18);
	s1 = ubo(19);
	s2 = ubo(20);
	// 115: v_mov_b32_e32 v19, s0
	if (ex) { v19 = s0; }
	// 116: v_mov_b32_e32 v21, s1
	if (ex) { v21 = s1; }
	// 117: v_mov_b32_e32 v22, s2
	if (ex) { v22 = s2; }
	ex = m106; // 118: s_mov_b64 exec, vcc
	// 119: s_load_dword s34, s[28:29], 0x140
	s34 = ubo(21);
	m106 = ex && (F(s34) > F(s32)); // 121: v_cmp_gt_f32_sdwa vcc, s34, s32 src0_sel:DWORD src1_sel:DWORD
	// 122: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 123: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 124: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	bool c124 = m106; // 125: s_cbranch_vccz 32 (uniforme: vcc de dos escalares)
	if (c124) {
		// 126: s_load_dword s0, s[26:27], 0x300
		s0 = ubo(22);
		// 127: s_load_dwordx2 vcc, s[28:29], 0x138
		s106 = ubo(23);
		s107 = ubo(24);
		// 129: v_mad_f32 v4, s0, vcc_lo, v10
		if (ex) { precise float r0 = F(s0) * F(s106); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 130: v_mad_f32 v5, s0, vcc_hi, v11
		if (ex) { precise float r0 = F(s0) * F(s107); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 134: image_sample v[7:9], v[10:11], s[36:43], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
		// 135: s_load_dword s1, s[26:27], 0x970
		s1 = ubo(25);
		// 136: image_sample v4, v[4:5], s[44:51], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx3, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
		// 137: s_load_dword vcc_lo, s[28:29], 0x130
		s106 = ubo(26);
		// 139: v_mul_f32_sdwa v5, s1, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s1), F(s106)); v5 = U(r0); }
		// 141: v_mul_f32_e32 v26, v5, v7
		if (ex) { float r0 = esc_fmul(F(v5), F(v7)); v26 = U(r0); }
		// 143: v_mul_f32_e32 v7, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v7 = U(r0); }
		// 144: v_mul_f32_e32 v4, v26, v4
		if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v4 = U(r0); }
		// 145: v_mul_f32_e32 v5, v7, v8
		if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v5 = U(r0); }
		// 146: v_mul_f32_e32 v26, v7, v9
		if (ex) { float r0 = esc_fmul(F(v7), F(v9)); v26 = U(r0); }
	}
	if (ex) v37 = imov(1, 3, 2); // 147: v_interp_mov_f32_e32 v37, p0, attr1.w
	// 150: image_sample v[7:9], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v33 = imov(1, 3, 0); // 151: v_interp_mov_f32_e32 v33, p10, attr1.w
	if (ex) v31 = imov(1, 2, 2); // 152: v_interp_mov_f32_e32 v31, p0, attr1.z
	if (ex) v30 = imov(1, 2, 0); // 153: v_interp_mov_f32_e32 v30, p10, attr1.z
	if (ex) v35 = imov(1, 3, 1); // 154: v_interp_mov_f32_e32 v35, p20, attr1.w
	if (ex) v34 = imov(3, 0, 2); // 155: v_interp_mov_f32_e32 v34, p0, attr3.x
	// 156: v_fma_mix_f32 v38, 1.0, v33, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v37))); v38 = U(r0); }
	// 157: v_fma_mix_f32 v36, 1.0, v33, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v37 >> 16u)))); v36 = U(r0); }
	// 158: v_fma_mix_f32 v40, 1.0, v30, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v31 >> 16u)))); v40 = U(r0); }
	// 159: v_fma_mix_f32 v33, 1.0, v35, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v37 >> 16u)))); v33 = U(r0); }
	// 160: v_fma_mix_f32 v35, 1.0, v35, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v37))); v35 = U(r0); }
	// 161: v_fma_mix_f32 v43, v0, v38, v37 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32(v37)); v43 = U(r0); }
	if (ex) v38 = imov(1, 2, 1); // 162: v_interp_mov_f32_e32 v38, p20, attr1.z
	// 163: v_fma_mix_f32 v42, v0, v36, v37 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v37 >> 16u))); v42 = U(r0); }
	if (ex) v36 = imov(3, 0, 1); // 164: v_interp_mov_f32_e32 v36, p20, attr3.x
	// 165: v_fma_mix_f32 v32, 1.0, v30, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v31))); v32 = U(r0); }
	// 166: v_fma_mix_f32 v30, v0, v40, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v31 >> 16u))); v30 = U(r0); }
	if (ex) v40 = imov(3, 0, 0); // 167: v_interp_mov_f32_e32 v40, p10, attr3.x
	// 168: v_fma_mix_f32 v39, 1.0, v38, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v31))); v39 = U(r0); }
	// 169: v_fma_mix_f32 v37, 1.0, v38, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v31 >> 16u)))); v37 = U(r0); }
	// 170: v_fma_mix_f32 v38, 1.0, v36, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v34))); v38 = U(r0); }
	// 171: v_mac_f32_e32 v43, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 172: v_fma_mix_f32 v35, 1.0, v36, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v34 >> 16u)))); v35 = U(r0); }
	m106 = ex && !(F(v23) <= F(s32)); // 173: v_cmp_nle_f32_sdwa vcc, v23, s32 src0_sel:DWORD src1_sel:DWORD
	// 174: v_mac_f32_e32 v30, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 175: v_fma_mix_f32 v32, v0, v32, v31 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v32), f16tof32(v31)); v32 = U(r0); }
	// 176: v_mac_f32_e32 v42, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
	if (ex) v36 = imov(2, 0, 2); // 177: v_interp_mov_f32_e32 v36, p0, attr2.x
	// 178: v_cndmask_b32_e32 v23, 0, v23, vcc
	if (ex) { v23 = (m106 ? v23 : 0x00000000u); }
	m8 = ex; // 179: s_mov_b64 s[8:9], exec
	// 180: v_mac_f32_e32 v32, v39, v1
	if (ex) { precise float r0 = F(v39) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 181: v_fma_mix_f32 v39, 1.0, v40, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v40 >> 16u)), (-f16tof32((v34 >> 16u)))); v39 = U(r0); }
	// 182: v_fma_mix_f32 v40, 1.0, v40, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v40), (-f16tof32(v34))); v40 = U(r0); }
	// 183: v_mul_f32_e32 v37, v43, v42
	if (ex) { float r0 = esc_fmul(F(v43), F(v42)); v37 = U(r0); }
	// 184: v_cvt_f32_i32_e32 v36, v36
	if (ex) { v36 = U(float(int(v36))); }
	// 185: v_fma_mix_f32 v31, v0, v39, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v34 >> 16u))); v31 = U(r0); }
	// 186: v_fma_mix_f32 v40, v0, v40, v34 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32(v34)); v40 = U(r0); }
	// 187: v_mac_f32_e32 v31, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 188: v_mad_f32 v35, v1, v38, v40
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v40); v35 = U(r1); }
	// 190: v_mad_f32 v34, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	// 191: v_mul_f32_e32 v33, v30, v31
	if (ex) { float r0 = esc_fmul(F(v30), F(v31)); v33 = U(r0); }
	// 192: v_mad_f32 v38, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 193: v_mac_f32_e64 v37, -v32, v31
	if (ex) { precise float r0 = (-F(v32)) * F(v31); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 194: v_mul_f32_e32 v39, v32, v35
	if (ex) { float r0 = esc_fmul(F(v32), F(v35)); v39 = U(r0); }
	// 195: v_sub_f32_e32 v41, v28, v34
	if (ex) { float r0 = esc_fsub(F(v28), F(v34)); v41 = U(r0); }
	// 196: v_mac_f32_e64 v33, -v43, v35
	if (ex) { precise float r0 = (-F(v43)) * F(v35); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 197: v_sub_f32_e32 v29, v29, v38
	if (ex) { float r0 = esc_fsub(F(v29), F(v38)); v29 = U(r0); }
	// 198: v_mul_f32_e32 v8, v36, v37
	if (ex) { float r0 = esc_fmul(F(v36), F(v37)); v8 = U(r0); }
	// 199: v_mac_f32_e64 v39, -v30, v42
	if (ex) { precise float r0 = (-F(v30)) * F(v42); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 200: v_mul_f32_e32 v40, v36, v33
	if (ex) { float r0 = esc_fmul(F(v36), F(v33)); v40 = U(r0); }
	// 201: v_mul_f32_e32 v33, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v33 = U(r0); }
	// 202: v_mac_f32_e32 v34, v41, v23
	if (ex) { precise float r0 = F(v41) * F(v23); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 203: v_mad_f32 v29, v23, v29, v38
	if (ex) { precise float r0 = F(v23) * F(v29); precise float r1 = r0 + F(v38); v29 = U(r1); }
	// 204: v_mul_f32_e32 v39, v36, v39
	if (ex) { float r0 = esc_fmul(F(v36), F(v39)); v39 = U(r0); }
	// 205: v_mac_f32_e32 v33, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 206: v_mul_f32_e32 v37, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v37 = U(r0); }
	// 207: v_sub_f32_e32 v38, 1.0, v33
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v33)); v38 = U(r0); }
	// 208: v_mac_f32_e32 v37, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 209: v_max_f32_e32 v38, 0, v38
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v38))); }
	// 210: v_sqrt_f32_e32 v33, v38
	if (ex) { v33 = U(sqrt(flush(F(v38)))); }
	// 211: v_sub_f32_e32 v27, v27, v33
	if (ex) { float r0 = esc_fsub(F(v27), F(v33)); v27 = U(r0); }
	// 212: v_mac_f32_e32 v33, v27, v23
	if (ex) { precise float r0 = F(v27) * F(v23); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 213: v_mac_f32_e32 v37, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 214: v_rsq_f32_e32 v37, v37
	if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
	// 215: v_mul_f32_e32 v36, v37, v34
	if (ex) { float r0 = esc_fmul(F(v37), F(v34)); v36 = U(r0); }
	// 216: v_mul_f32_e32 v29, v37, v29
	if (ex) { float r0 = esc_fmul(F(v37), F(v29)); v29 = U(r0); }
	// 217: v_mul_f32_e32 v27, v37, v33
	if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v27 = U(r0); }
	// 218: v_mul_f32_e32 v33, v42, v36
	if (ex) { float r0 = esc_fmul(F(v42), F(v36)); v33 = U(r0); }
	// 219: v_mul_f32_e32 v34, v35, v36
	if (ex) { float r0 = esc_fmul(F(v35), F(v36)); v34 = U(r0); }
	// 220: v_mul_f32_e32 v31, v31, v36
	if (ex) { float r0 = esc_fmul(F(v31), F(v36)); v31 = U(r0); }
	// 221: v_mac_f32_e32 v33, v29, v40
	if (ex) { precise float r0 = F(v29) * F(v40); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 222: v_mac_f32_e32 v34, v29, v8
	if (ex) { precise float r0 = F(v29) * F(v8); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 223: v_mac_f32_e32 v31, v29, v39
	if (ex) { precise float r0 = F(v29) * F(v39); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 224: v_mad_f32 v8, v32, v27, v33
	if (ex) { precise float r0 = F(v32) * F(v27); precise float r1 = r0 + F(v33); v8 = U(r1); }
	// 225: v_mac_f32_e32 v34, v27, v30
	if (ex) { precise float r0 = F(v27) * F(v30); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 226: v_mac_f32_e32 v31, v27, v43
	if (ex) { precise float r0 = F(v27) * F(v43); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 227: v_mul_f32_e32 v28, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v28 = U(r0); }
	// 228: v_mac_f32_e32 v28, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 229: v_mac_f32_e32 v28, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 230: v_rsq_f32_e32 v33, v28
	if (ex) { v33 = U(inversesqrt(flush(F(v28)))); }
	// 231: v_mul_f32_e32 v28, v33, v8
	if (ex) { float r0 = esc_fmul(F(v33), F(v8)); v28 = U(r0); }
	// 232: v_mul_f32_e32 v29, v33, v31
	if (ex) { float r0 = esc_fmul(F(v33), F(v31)); v29 = U(r0); }
	// 233: v_mul_f32_e32 v8, v33, v34
	if (ex) { float r0 = esc_fmul(F(v33), F(v34)); v8 = U(r0); }
	// 234: v_mad_f32 v7, |v33|, |v34|, |v28|
	if (ex) { precise float r0 = abs(F(v33)) * abs(F(v34)); precise float r1 = r0 + abs(F(v28)); v7 = U(r1); }
	// 235: v_mac_f32_e64 v7, |v31|, |v33|
	if (ex) { precise float r0 = abs(F(v31)) * abs(F(v33)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 236: v_rcp_f32_e32 v7, v7
	if (ex) { v7 = U((1.0 / flush(F(v7)))); }
	// 237: v_mul_f32_e32 v27, v7, v29
	if (ex) { float r0 = esc_fmul(F(v7), F(v29)); v27 = U(r0); }
	// 238: v_mul_f32_e32 v28, v7, v28
	if (ex) { float r0 = esc_fmul(F(v7), F(v28)); v28 = U(r0); }
	// 239: v_mul_f32_e32 v7, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v7 = U(r0); }
	// 240: v_mov_b32_e32 v8, v28
	if (ex) { v8 = v28; }
	ex = ex && !(F(v27) >= F(0x00000000u)); // 241: v_cmpx_nge_f32_sdwa v27, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v28)); // 243: v_cmp_le_f32_e32 vcc, 0, v28
	// 244: v_add_f32_sdwa v8, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v8 = U(r0); }
	// 245: v_add_f32_sdwa v27, -1.0, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v28))); v27 = U(r0); }
	// 246: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 247: v_cmp_le_f32_e32 vcc, 0, v7
	// 248: v_cndmask_b32_sdwa v7, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v27))) : v27); }
	ex = m8; // 249: s_mov_b64 exec, s[8:9]
	// 250: v_add_f32_sdwa v27, |v32|, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v32)), abs(F(v30))); v27 = U(r0); }
	// 251: v_add_f32_sdwa v27, v27, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v27), abs(F(v43))); v27 = U(r0); }
	// 252: v_rcp_f32_e32 v29, v27
	if (ex) { v29 = U((1.0 / flush(F(v27)))); }
	// 253: v_mul_f32_e32 v27, v29, v43
	if (ex) { float r0 = esc_fmul(F(v29), F(v43)); v27 = U(r0); }
	// 254: v_mul_f32_e32 v28, v29, v32
	if (ex) { float r0 = esc_fmul(F(v29), F(v32)); v28 = U(r0); }
	// 255: v_mul_f32_e32 v29, v29, v30
	if (ex) { float r0 = esc_fmul(F(v29), F(v30)); v29 = U(r0); }
	// 256: v_mov_b32_e32 v30, v28
	if (ex) { v30 = v28; }
	ex = ex && !(F(v27) >= F(0x00000000u)); // 257: v_cmpx_nge_f32_sdwa v27, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v28)); // 259: v_cmp_le_f32_e32 vcc, 0, v28
	// 260: v_add_f32_sdwa v27, -1.0, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v29))); v27 = U(r0); }
	// 261: v_cndmask_b32_sdwa v30, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? U((-F(v27))) : v27); }
	m106 = ex && (F(0x00000000u) <= F(v29)); // 262: v_cmp_le_f32_e32 vcc, 0, v29
	// 263: v_add_f32_sdwa v27, -1.0, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v28))); v27 = U(r0); }
	// 264: v_cndmask_b32_sdwa v29, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = (m106 ? U((-F(v27))) : v27); }
	ex = m8; // 265: s_mov_b64 exec, s[8:9]
	// 267: v_fma_f32 v29, 0.5, v29, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v29), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v29 = U(cl); }
	// 268: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 269: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 270: v_sub_f32_e32 v27, v6, v9
	if (ex) { float r0 = esc_fsub(F(v6), F(v9)); v27 = U(r0); }
	m106 = ex && !(F(s34) <= F(s32)); // 271: v_cmp_nle_f32_sdwa vcc, s34, s32 src0_sel:DWORD src1_sel:DWORD
	// 272: v_mad_f32 v6, 0x437f0000, v29, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v29); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 273: v_mad_f32 v29, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v29 = U(r1); }
	m8 = ex && !(F(v24) <= F(s32)); // 274: v_cmp_nle_f32_sdwa s[8:9], v24, s32 src0_sel:DWORD src1_sel:DWORD
	m10 = ex && !(F(v25) <= F(s32)); // 275: v_cmp_nle_f32_sdwa s[10:11], v25, s32 src0_sel:DWORD src1_sel:DWORD
	// 276: v_mad_f32 v7, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	if (ex) v8 = imov(3, 1, 2); // 277: v_interp_mov_f32_e32 v8, p0, attr3.y
	// 278: v_cvt_u32_f32_e32 v29, v29
	if (ex) { v29 = cvt_u32(F(v29)); }
	// 279: v_fma_f32 v28, 0.5, v30, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v30), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	if (ex) v30 = imov(3, 1, 1); // 280: v_interp_mov_f32_e32 v30, p20, attr3.y
	// 281: s_load_dwordx4 s[20:23], s[28:29], 0x50
	s20 = ubo(27);
	s21 = ubo(28);
	s22 = ubo(29);
	// 282: v_cvt_u32_f32_sdwa v8, v6 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v8 = (v8 & 0xff00ffffu) | ((cvt_u32(F(v6)) & 0xffu) << 16u); }
	// 283: v_cvt_u32_f32_e32 v6, v7
	if (ex) { v6 = cvt_u32(F(v7)); }
	// 284: v_mad_f32 v28, 0x437f0000, v28, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v28); precise float r1 = r0 + F(0x3f000000u); v28 = U(r1); }
	// 285: v_mad_f32 v7, v23, v27, v9 clamp
	if (ex) { precise float r0 = F(v23) * F(v27); precise float r1 = r0 + F(v9); float cl = clamp(r1, 0.0, 1.0); v7 = U(cl); }
	// 286: v_interp_p1_f32_e32 v27, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	if (ex) v9 = imov(3, 1, 0); // 287: v_interp_mov_f32_e32 v9, p10, attr3.y
	// 288: v_lshlrev_b32_sdwa v32, 8, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v32 = (((v8 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 289: v_cvt_u32_f32_e32 v28, v28
	if (ex) { v28 = cvt_u32(F(v28)); }
	// 290: s_load_dwordx2 s[32:33], s[26:27], 0x2a8
	s32 = ubo(30);
	s33 = ubo(31);
	if (ex) v27 = iattr(0, 2); // 291: v_interp_p2_f32_e32 v27, v1, attr0.z
	// 292: v_fma_mix_f32 v31, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v31 = U(r0); }
	// 294: v_and_or_b32 v9, 0xff, v28, v32
	if (ex) { v9 = ((0x000000ffu & v28) | v32); }
	// 295: v_fma_mix_f32 v32, 1.0, v30, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v8))); v32 = U(r0); }
	// 296: v_interp_p1_f32_e32 v30, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 297: v_fma_mix_f32 v8, v0, v31, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32(v8)); v8 = U(r0); }
	// 298: v_interp_p1_f32_e32 v28, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 299: v_and_b32_e32 v0, 0xfff, v29
	if (ex) { v0 = (0x00000fffu & v29); }
	// 300: v_cndmask_b32_sdwa v29, 0, s34, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = (m106 ? s34 : 0x00000000u); }
	if (ex) v30 = iattr(0, 1); // 301: v_interp_p2_f32_e32 v30, v1, attr0.y
	// 302: v_mac_f32_e64 v8, v32, v1 clamp
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v8); float cl = clamp(r1, 0.0, 1.0); v8 = U(cl); }
	// 303: s_load_dword vcc_hi, s[28:29], 0x60
	s107 = ubo(32);
	// 304: s_load_dword vcc_lo, s[28:29], 0x20
	s106 = ubo(33);
	// 305: v_mul_f32_e32 v26, v26, v29
	if (ex) { float r0 = esc_fmul(F(v26), F(v29)); v26 = U(r0); }
	if (ex) v28 = iattr(0, 0); // 306: v_interp_p2_f32_e32 v28, v1, attr0.x
	// 307: v_rcp_f32_e32 v1, v27
	if (ex) { v1 = U((1.0 / flush(F(v27)))); }
	// 308: v_lshlrev_b32_e32 v0, 12, v0
	if (ex) { v0 = (v0 << (0x0000000cu & 31u)); }
	// 309: v_mul_f32_e32 v26, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v26 = U(r0); }
	// 310: v_mul_f32_e32 v27, v1, v30
	if (ex) { float r0 = esc_fmul(F(v1), F(v30)); v27 = U(r0); }
	// 311: v_mul_f32_e32 v28, v1, v28
	if (ex) { float r0 = esc_fmul(F(v1), F(v28)); v28 = U(r0); }
	// 312: v_cndmask_b32_e64 v1, 0, v25, s[10:11]
	if (ex) { v1 = (m10 ? v25 : 0x00000000u); }
	// 313: v_mul_f32_e32 v25, v5, v29
	if (ex) { float r0 = esc_fmul(F(v5), F(v29)); v25 = U(r0); }
	// 314: v_and_or_b32 v0, 0xfff, v6, v0
	if (ex) { v0 = ((0x00000fffu & v6) | v0); }
	// 315: v_cndmask_b32_e64 v6, 0, v24, s[8:9]
	if (ex) { v6 = (m8 ? v24 : 0x00000000u); }
	// 317: v_mad_f32 v24, -0.5, v27, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 318: v_mul_f32_e32 v27, v4, v29
	if (ex) { float r0 = esc_fmul(F(v4), F(v29)); v27 = U(r0); }
	// 320: image_sample v29, v[10:11], s[8:15], s[24:27] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v10), F(v11))); if (ex) { v29 = U(r[0]); } }
	// 321: v_mad_f32 v28, 0.5, v28, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v28); precise float r1 = r0 + F(0x3f000000u); v28 = U(r1); }
	// 322: v_mad_f32 v24, v3, s33, -v24
	if (ex) { precise float r0 = F(v3) * F(s33); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	// 323: image_sample v[3:5], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v10), F(v11))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 324: v_mad_f32 v11, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 325: v_mul_f32_e32 v8, 0x3a83126f, v27
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v27)); v8 = U(r0); }
	// 326: v_mad_f32 v28, s32, v2, -v28
	if (ex) { precise float r0 = F(s32) * F(v2); precise float r1 = r0 + (-F(v28)); v28 = U(r1); }
	// 327: v_cvt_pkrtz_f16_f32_e64 v2, v26, 0
	if (ex) { v2 = pkrtz(F(v26), F(0x00000000u)); }
	// 328: v_mul_f32_e32 v26, 0x3a83126f, v25
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v25)); v26 = U(r0); }
	// 329: v_log_f32_sdwa v25, |vcc_hi| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v25 = U(log2(flush(abs(F(s107))))); }
	// 330: v_cvt_u32_f32_e32 v27, v11
	if (ex) { v27 = cvt_u32(F(v11)); }
	// 331: v_mul_f32_e32 v11, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v11 = U(r0); }
	// 332: v_cvt_pkrtz_f16_f32_e32 v7, v28, v24
	if (ex) { v7 = pkrtz(F(v28), F(v24)); }
	// 333: v_cvt_pkrtz_f16_f32_e32 v8, v8, v26
	if (ex) { v8 = pkrtz(F(v8), F(v26)); }
	// 334: v_mul_f32_sdwa v26, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v26 = U(r0); }
	// 335: v_mul_f32_e32 v25, 0x3ee8ba2e, v25
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v25)); v25 = U(r0); }
	// 336: v_lshl_or_b32 v24, v27, 4, 0x8001
	if (ex) { v24 = ((v27 << (0x00000004u & 31u)) | 0x00008001u); }
	// 337: v_med3_f32 v26, 1.0, v26, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v26), F(0x00000000u)), 0.0, 1.0); v26 = U(cl); }
	// 338: v_exp_f32_sdwa v27, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v25))), 0.0, 1.0); v27 = U(cl); }
	// 339: v_and_b32_e32 v24, 0xff0080f1, v24
	if (ex) { v24 = (0xff0080f1u & v24); }
	// 340: v_mad_f32 v25, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 341: v_mad_f32 v26, 0x41700000, v27, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 342: v_cvt_u32_f32_e32 v25, v25
	if (ex) { v25 = cvt_u32(F(v25)); }
	// 343: v_cvt_u32_f32_e32 v26, v26
	if (ex) { v26 = cvt_u32(F(v26)); }
	// 344: v_lshl_or_b32 v9, v25, 16, v9
	if (ex) { v9 = ((v25 << (0x00000010u & 31u)) | v9); }
	// 345: v_lshlrev_b32_e32 v25, 16, v26
	if (ex) { v25 = (v26 << (0x00000010u & 31u)); }
	// 346: v_and_b32_e32 v9, 0xf0ffffff, v9
	if (ex) { v9 = (0xf0ffffffu & v9); }
	// 347: v_or3_b32 v24, 0xf00000, v25, v24
	if (ex) { v24 = (0x00f00000u | v25 | v24); }
	// 348: v_cvt_pk_u8_f32 v24, v11, 3, v24
	if (ex) { v24 = cvt_pk_u8(F(v11), 0x00000003u, v24); }
	// 350: v_mac_f32_e64 v16, s22, -v5
	if (ex) { precise float r0 = F(s22) * (-F(v5)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 351: v_mul_f32_e32 v5, s22, v5
	if (ex) { float r0 = esc_fmul(F(s22), F(v5)); v5 = U(r0); }
	// 352: v_mul_f32_e32 v25, s21, v4
	if (ex) { float r0 = esc_fmul(F(s21), F(v4)); v25 = U(r0); }
	// 353: v_mac_f32_e64 v15, s21, -v4
	if (ex) { precise float r0 = F(s21) * (-F(v4)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 354: v_mac_f32_e64 v14, -s20, v3
	if (ex) { precise float r0 = (-F(s20)) * F(v3); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 355: v_mul_f32_e32 v26, s20, v3
	if (ex) { float r0 = esc_fmul(F(s20), F(v3)); v26 = U(r0); }
	// 356: v_mac_f32_e32 v5, v16, v23
	if (ex) { precise float r0 = F(v16) * F(v23); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 357: v_sub_f32_e32 v4, v12, v29
	if (ex) { float r0 = esc_fsub(F(v12), F(v29)); v4 = U(r0); }
	// 358: v_mac_f32_e32 v25, v15, v23
	if (ex) { precise float r0 = F(v15) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 359: v_mac_f32_e32 v26, v14, v23
	if (ex) { precise float r0 = F(v14) * F(v23); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 360: v_sub_f32_e32 v14, v20, v5
	if (ex) { float r0 = esc_fsub(F(v20), F(v5)); v14 = U(r0); }
	// 361: v_mac_f32_e32 v29, v4, v23
	if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 362: v_sub_f32_e32 v15, v18, v25
	if (ex) { float r0 = esc_fsub(F(v18), F(v25)); v15 = U(r0); }
	// 363: v_sub_f32_e32 v16, v17, v26
	if (ex) { float r0 = esc_fsub(F(v17), F(v26)); v16 = U(r0); }
	// 364: v_mac_f32_e32 v5, v14, v6
	if (ex) { precise float r0 = F(v14) * F(v6); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 365: v_sub_f32_e32 v13, v13, v29
	if (ex) { float r0 = esc_fsub(F(v13), F(v29)); v13 = U(r0); }
	// 366: v_mac_f32_e32 v25, v15, v6
	if (ex) { precise float r0 = F(v15) * F(v6); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 367: v_mac_f32_e32 v26, v16, v6
	if (ex) { precise float r0 = F(v16) * F(v6); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 368: v_sub_f32_e32 v10, v22, v5
	if (ex) { float r0 = esc_fsub(F(v22), F(v5)); v10 = U(r0); }
	// 369: v_mac_f32_e32 v29, v13, v6
	if (ex) { precise float r0 = F(v13) * F(v6); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 370: v_sub_f32_e32 v14, v21, v25
	if (ex) { float r0 = esc_fsub(F(v21), F(v25)); v14 = U(r0); }
	// 371: v_sub_f32_e32 v15, v19, v26
	if (ex) { float r0 = esc_fsub(F(v19), F(v26)); v15 = U(r0); }
	// 372: v_mac_f32_e32 v5, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 373: v_sub_f32_e32 v10, 0x3f4ccccd, v29
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v29)); v10 = U(r0); }
	// 374: v_mac_f32_e32 v25, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 375: v_mac_f32_e32 v26, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 376: v_log_f32_sdwa v6, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v5))))); }
	// 377: v_mac_f32_e64 v29, v10, v1 clamp
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v29); float cl = clamp(r1, 0.0, 1.0); v29 = U(cl); }
	// 378: v_log_f32_sdwa v5, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v25))))); }
	// 379: v_log_f32_sdwa v12, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v26))))); }
	// 380: v_mul_f32_e32 v11, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v11 = U(r0); }
	// 381: v_mul_f32_e32 v10, 0x437f0000, v29
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v29)); v10 = U(r0); }
	// 382: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 383: v_mul_f32_e32 v6, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v6 = U(r0); }
	// 384: v_exp_f32_e32 v4, v11
	if (ex) { v4 = U(exp2(flush(F(v11)))); }
	// 385: v_cvt_pk_u8_f32 v0, v10, 3, v0
	if (ex) { v0 = cvt_pk_u8(F(v10), 0x00000003u, v0); }
	// 386: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 387: v_exp_f32_e32 v6, v6
	if (ex) { v6 = U(exp2(flush(F(v6)))); }
	// 388: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 389: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 390: v_mul_f32_e32 v1, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v1 = U(r0); }
	// 391: v_cvt_pk_u8_f32 v4, v4, 2, 0xff000000
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, 0xff000000u); }
	// 392: v_cvt_pk_u8_f32 v4, v5, 1, v4
	if (ex) { v4 = cvt_pk_u8(F(v5), 0x00000001u, v4); }
	// 393: v_cvt_pk_u8_f32 v1, v1, 0, v4
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000000u, v4); }
	ex = m30; // 394: s_mov_b64 exec, s[30:31]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 395: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 396: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v24, 0u, 0u, 0u); // 397: exp mrt2 v24, off, off, off
	if (ex) mrt3 = uvec4(v9, 0u, 0u, 0u); // 398: exp mrt3 v9, off, off, off
	if (ex) mrt4 = uvec4(v7, 0u, 0u, 0u); // 399: exp mrt4 v7, v7, off, off compr
	if (ex) mrt5 = uvec4(v8, v2, 0u, 0u); // 400: exp mrt5 v8, v8, v2, v2 done compr
}
