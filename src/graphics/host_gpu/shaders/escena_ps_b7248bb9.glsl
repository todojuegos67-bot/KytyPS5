// GENERADO por tools/rn/escena/gen.py desde b7248bb99186a495 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dword vcc_hi, s[24:25], 0x88
	s107 = ubo(0);
	// 9: s_load_dword vcc_lo, s[24:25], 0x78
	s106 = ubo(1);
	// 10: s_load_dword s32, s[24:25], 0x38
	s32 = ubo(2);
	m26 = ex; // 11: s_mov_b64 s[26:27], exec
	ex = esc_exec_vivo(); // 12: s_wqm_b64 exec, exec
	if (ex) v9 = imov(1, 1, 2); // 13: v_interp_mov_f32_e32 v9, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 14: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v7 = imov(1, 1, 1); // 15: v_interp_mov_f32_e32 v7, p20, attr1.y
	// 17: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 18: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 19: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 20: v_fma_mix_f32 v8, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v8 = U(r0); }
	// 21: v_fma_mix_f32 v10, 1.0, v5, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v9 >> 16u)))); v10 = U(r0); }
	// 22: v_fma_mix_f32 v5, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v5 = U(r0); }
	// 23: v_fma_mix_f32 v7, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v7 = U(r0); }
	// 24: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 25: v_fma_mix_f32 v8, v0, v8, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v9)); v8 = U(r0); }
	// 26: v_fma_mix_f32 v11, v0, v10, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v9 >> 16u))); v11 = U(r0); }
	// 27: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 28: v_mov_b32_e32 v29, 1.0
	if (ex) { v29 = 0x3f800000u; }
	// 29: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	// 30: v_mad_f32 v10, v1, v5, v8
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v8); v10 = U(r1); }
	// 31: v_mac_f32_e32 v11, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 32: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 33: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	m2 = ex; // 34: s_mov_b64 s[2:3], exec
	// 35: image_sample v[7:9], v[10:11], s[4:11], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 37: v_mad_f32 v7, 2.0, vcc_hi, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 38: v_add_f32_e32 v5, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v5 = U(r0); }
	// 39: v_mul_f32_sdwa v23, v4, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	ex = ex && (F(s32) < F(v23)); // 40: v_cmpx_lt_f32_e32 s32, v23
	// 42: s_load_dwordx4 s[12:15], s[24:25], 0x60
	s12 = ubo(3);
	s13 = ubo(4);
	s14 = ubo(5);
	// 43: s_load_dword vcc_lo, s[24:25], 0x7c
	s106 = ubo(6);
	// 46: image_sample v[4:6], v[10:11], s[4:11], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 47: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 48: v_mov_b32_e32 v14, s12
	if (ex) { v14 = s12; }
	// 49: v_mov_b32_e32 v15, s13
	if (ex) { v15 = s13; }
	// 50: v_mov_b32_e32 v16, s14
	if (ex) { v16 = s14; }
	// 52: v_mad_f32 v30, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 53: v_mad_f32 v31, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 54: v_mul_f32_e32 v4, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v4 = U(r0); }
	// 55: v_mac_f32_e32 v4, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 56: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 57: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 58: v_sqrt_f32_e32 v29, v4
	if (ex) { v29 = U(sqrt(flush(F(v4)))); }
	ex = m2; // 59: s_mov_b64 exec, s[2:3]
	// 60: s_load_dwordx2 s[4:5], s[24:25], 0xc8
	s4 = ubo(7);
	s5 = ubo(8);
	// 62: v_mad_f32 v9, 2.0, s5, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s5); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 63: s_load_dword vcc_lo, s[24:25], 0xb8
	s106 = ubo(9);
	// 65: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 66: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 67: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 68: v_add_f32_e32 v7, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v7 = U(r0); }
	// 69: v_max_f32_sdwa v5, vcc_hi, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s107), F(s4))); }
	// 70: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 71: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 72: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 73: v_mul_f32_sdwa v7, v4, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 74: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 75: v_add_f32_e32 v5, s4, v7
	if (ex) { float r0 = esc_fadd(F(s4), F(v7)); v5 = U(r0); }
	// 76: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 77: v_mul_f32_e32 v28, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v28 = U(r0); }
	ex = ex && (F(s32) < F(v28)); // 78: v_cmpx_lt_f32_e32 s32, v28
	// 80: s_load_dword vcc_lo, s[24:25], 0xbc
	s106 = ubo(10);
	// 81: s_load_dwordx4 s[4:7], s[24:25], 0xa0
	s4 = ubo(11);
	s5 = ubo(12);
	s6 = ubo(13);
	// 83: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	// 84: v_mov_b32_e32 v18, s4
	if (ex) { v18 = s4; }
	// 85: v_mov_b32_e32 v19, s5
	if (ex) { v19 = s5; }
	// 86: v_mov_b32_e32 v21, s6
	if (ex) { v21 = s6; }
	ex = m2; // 87: s_mov_b64 exec, s[2:3]
	// 88: s_load_dwordx2 s[4:5], s[24:25], 0x104
	s4 = ubo(14);
	s5 = ubo(15);
	// 90: v_mad_f32 v8, 2.0, s5, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s5); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 91: s_load_dword vcc_lo, s[24:25], 0xf8
	s106 = ubo(16);
	// 93: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 94: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 95: v_mov_b32_e32 v20, 1.0
	if (ex) { v20 = 0x3f800000u; }
	// 96: v_add_f32_e32 v7, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v7 = U(r0); }
	// 97: v_max_f32_sdwa v5, vcc_hi, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s107), F(s4))); }
	// 98: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 99: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	m106 = m2; // 100: s_mov_b64 vcc, s[2:3]
	// 101: v_mul_f32_sdwa v7, v4, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 102: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 103: v_add_f32_e32 v5, s4, v7
	if (ex) { float r0 = esc_fadd(F(s4), F(v7)); v5 = U(r0); }
	// 104: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 105: v_mul_f32_e32 v27, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v27 = U(r0); }
	ex = ex && (F(s32) < F(v27)); // 106: v_cmpx_lt_f32_e32 s32, v27
	// 108: s_load_dwordx4 s[4:7], s[24:25], 0xe0
	s4 = ubo(17);
	s5 = ubo(18);
	s6 = ubo(19);
	// 110: v_mov_b32_e32 v20, s4
	if (ex) { v20 = s4; }
	// 111: v_mov_b32_e32 v22, s5
	if (ex) { v22 = s5; }
	// 112: v_mov_b32_e32 v17, s6
	if (ex) { v17 = s6; }
	ex = m106; // 113: s_mov_b64 exec, vcc
	// 114: s_load_dword s33, s[24:25], 0x130
	s33 = ubo(20);
	m106 = ex && (F(s33) > F(s32)); // 116: v_cmp_gt_f32_sdwa vcc, s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 117: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 118: v_mov_b32_e32 v25, 0
	if (ex) { v25 = 0x00000000u; }
	// 119: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	bool c120 = m106; // 121: s_cbranch_vccz 33 (uniforme: vcc de dos escalares)
	if (c120) {
		// 123: s_load_dword s0, s[30:31], 0x300
		s0 = ubo(21);
		// 124: s_load_dwordx2 vcc, s[24:25], 0x128
		s106 = ubo(22);
		s107 = ubo(23);
		// 126: v_mad_f32 v4, s0, vcc_lo, v10
		if (ex) { precise float r0 = F(s0) * F(s106); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 127: v_mad_f32 v5, s0, vcc_hi, v11
		if (ex) { precise float r0 = F(s0) * F(s107); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 131: image_sample v[7:9], v[10:11], s[36:43], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
		// 132: s_load_dword s1, s[30:31], 0x970
		s1 = ubo(24);
		// 133: image_sample v4, v[4:5], s[44:51], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx3, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
		// 134: s_load_dword vcc_lo, s[24:25], 0x120
		s106 = ubo(25);
		// 136: v_mul_f32_sdwa v5, s1, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s1), F(s106)); v5 = U(r0); }
		// 138: v_mul_f32_e32 v7, v5, v7
		if (ex) { float r0 = esc_fmul(F(v5), F(v7)); v7 = U(r0); }
		// 140: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 141: v_mul_f32_e32 v24, v7, v4
		if (ex) { float r0 = esc_fmul(F(v7), F(v4)); v24 = U(r0); }
		// 142: v_mul_f32_e32 v25, v5, v8
		if (ex) { float r0 = esc_fmul(F(v5), F(v8)); v25 = U(r0); }
		// 143: v_mul_f32_e32 v26, v5, v9
		if (ex) { float r0 = esc_fmul(F(v5), F(v9)); v26 = U(r0); }
	}
	if (ex) v5 = imov(1, 2, 2); // 144: v_interp_mov_f32_e32 v5, p0, attr1.z
	// 147: image_sample v[7:9], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v4 = imov(1, 2, 0); // 148: v_interp_mov_f32_e32 v4, p10, attr1.z
	if (ex) v37 = imov(1, 3, 2); // 149: v_interp_mov_f32_e32 v37, p0, attr1.w
	if (ex) v33 = imov(1, 3, 0); // 150: v_interp_mov_f32_e32 v33, p10, attr1.w
	if (ex) v35 = imov(1, 3, 1); // 151: v_interp_mov_f32_e32 v35, p20, attr1.w
	if (ex) v34 = imov(3, 0, 2); // 152: v_interp_mov_f32_e32 v34, p0, attr3.x
	// 153: v_fma_mix_f32 v39, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v39 = U(r0); }
	// 154: v_fma_mix_f32 v32, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v32 = U(r0); }
	// 155: v_fma_mix_f32 v36, 1.0, v33, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v37 >> 16u)))); v36 = U(r0); }
	// 156: v_fma_mix_f32 v38, 1.0, v33, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v37))); v38 = U(r0); }
	// 157: v_fma_mix_f32 v33, 1.0, v35, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v37 >> 16u)))); v33 = U(r0); }
	// 158: v_fma_mix_f32 v40, v0, v39, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v5 >> 16u))); v40 = U(r0); }
	if (ex) v39 = imov(3, 0, 0); // 159: v_interp_mov_f32_e32 v39, p10, attr3.x
	// 160: v_fma_mix_f32 v35, 1.0, v35, -v37 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v37))); v35 = U(r0); }
	// 161: v_fma_mix_f32 v43, v0, v38, v37 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32(v37)); v43 = U(r0); }
	// 162: v_fma_mix_f32 v42, v0, v36, v37 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v37 >> 16u))); v42 = U(r0); }
	if (ex) v37 = imov(1, 2, 1); // 163: v_interp_mov_f32_e32 v37, p20, attr1.z
	if (ex) v36 = imov(3, 0, 1); // 164: v_interp_mov_f32_e32 v36, p20, attr3.x
	// 165: v_fma_mix_f32 v32, v0, v32, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v32), f16tof32(v5)); v32 = U(r0); }
	// 166: v_mac_f32_e32 v43, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 167: v_mac_f32_e32 v42, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 168: v_fma_mix_f32 v38, 1.0, v37, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v5 >> 16u)))); v38 = U(r0); }
	// 169: v_fma_mix_f32 v35, 1.0, v36, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v34 >> 16u)))); v35 = U(r0); }
	// 170: v_fma_mix_f32 v36, 1.0, v36, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v34))); v36 = U(r0); }
	// 171: v_fma_mix_f32 v37, 1.0, v37, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v5))); v37 = U(r0); }
	m106 = ex && !(F(v23) <= F(s32)); // 172: v_cmp_nle_f32_sdwa vcc, v23, s32 src0_sel:DWORD src1_sel:DWORD
	// 173: v_mad_f32 v5, v1, v38, v40
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v40); v5 = U(r1); }
	// 174: v_fma_mix_f32 v40, 1.0, v39, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v34 >> 16u)))); v40 = U(r0); }
	// 175: v_fma_mix_f32 v39, 1.0, v39, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v34))); v39 = U(r0); }
	if (ex) v38 = imov(2, 0, 2); // 176: v_interp_mov_f32_e32 v38, p0, attr2.x
	// 177: v_mac_f32_e32 v32, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 178: v_cndmask_b32_e32 v23, 0, v23, vcc
	if (ex) { v23 = (m106 ? v23 : 0x00000000u); }
	// 179: v_fma_mix_f32 v4, v0, v40, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v34 >> 16u))); v4 = U(r0); }
	// 180: v_fma_mix_f32 v34, v0, v39, v34 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32(v34)); v34 = U(r0); }
	// 181: v_cvt_f32_i32_e32 v37, v38
	if (ex) { v37 = U(float(int(v38))); }
	// 182: v_mul_f32_e32 v38, v43, v42
	if (ex) { float r0 = esc_fmul(F(v43), F(v42)); v38 = U(r0); }
	m8 = ex; // 183: s_mov_b64 s[8:9], exec
	// 184: v_mac_f32_e32 v4, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 185: v_mac_f32_e32 v34, v36, v1
	if (ex) { precise float r0 = F(v36) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 186: v_mul_f32_e32 v33, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v33 = U(r0); }
	// 187: v_mac_f32_e64 v38, -v32, v4
	if (ex) { precise float r0 = (-F(v32)) * F(v4); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 188: v_mul_f32_e32 v35, v32, v34
	if (ex) { float r0 = esc_fmul(F(v32), F(v34)); v35 = U(r0); }
	// 190: v_mad_f32 v41, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 191: v_mac_f32_e64 v33, -v43, v34
	if (ex) { precise float r0 = (-F(v43)) * F(v34); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 192: v_mul_f32_e32 v36, v37, v38
	if (ex) { float r0 = esc_fmul(F(v37), F(v38)); v36 = U(r0); }
	// 193: v_mac_f32_e64 v35, -v5, v42
	if (ex) { precise float r0 = (-F(v5)) * F(v42); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 194: v_mul_f32_e32 v39, v41, v41
	if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v39 = U(r0); }
	// 195: v_mul_f32_e32 v40, v37, v33
	if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v40 = U(r0); }
	// 196: v_mad_f32 v33, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 197: v_sub_f32_e32 v8, v30, v41
	if (ex) { float r0 = esc_fsub(F(v30), F(v41)); v8 = U(r0); }
	// 198: v_mul_f32_e32 v37, v37, v35
	if (ex) { float r0 = esc_fmul(F(v37), F(v35)); v37 = U(r0); }
	// 199: v_mac_f32_e32 v39, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 200: v_sub_f32_e32 v30, v31, v33
	if (ex) { float r0 = esc_fsub(F(v31), F(v33)); v30 = U(r0); }
	// 201: v_mac_f32_e32 v41, v8, v23
	if (ex) { precise float r0 = F(v8) * F(v23); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 202: v_sub_f32_e32 v38, 1.0, v39
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v39)); v38 = U(r0); }
	// 203: v_mac_f32_e32 v33, v30, v23
	if (ex) { precise float r0 = F(v30) * F(v23); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 204: v_mul_f32_e32 v31, v41, v41
	if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v31 = U(r0); }
	// 205: v_max_f32_e32 v38, 0, v38
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v38))); }
	// 206: v_mad_f32 v8, v33, v33, v31
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v31); v8 = U(r1); }
	// 207: v_sqrt_f32_e32 v38, v38
	if (ex) { v38 = U(sqrt(flush(F(v38)))); }
	// 208: v_sub_f32_e32 v29, v29, v38
	if (ex) { float r0 = esc_fsub(F(v29), F(v38)); v29 = U(r0); }
	// 209: v_mac_f32_e32 v38, v29, v23
	if (ex) { precise float r0 = F(v29) * F(v23); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 210: v_mac_f32_e32 v8, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 211: v_rsq_f32_e32 v39, v8
	if (ex) { v39 = U(inversesqrt(flush(F(v8)))); }
	// 212: v_mul_f32_e32 v31, v39, v41
	if (ex) { float r0 = esc_fmul(F(v39), F(v41)); v31 = U(r0); }
	// 213: v_mul_f32_e32 v29, v39, v33
	if (ex) { float r0 = esc_fmul(F(v39), F(v33)); v29 = U(r0); }
	// 214: v_mul_f32_e32 v8, v39, v38
	if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v8 = U(r0); }
	// 215: v_mul_f32_e32 v35, v42, v31
	if (ex) { float r0 = esc_fmul(F(v42), F(v31)); v35 = U(r0); }
	// 216: v_mul_f32_e32 v4, v4, v31
	if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v4 = U(r0); }
	// 217: v_mul_f32_e32 v31, v34, v31
	if (ex) { float r0 = esc_fmul(F(v34), F(v31)); v31 = U(r0); }
	// 218: v_mac_f32_e32 v35, v29, v40
	if (ex) { precise float r0 = F(v29) * F(v40); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 219: v_mac_f32_e32 v4, v29, v37
	if (ex) { precise float r0 = F(v29) * F(v37); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 220: v_mad_f32 v7, v36, v29, v31
	if (ex) { precise float r0 = F(v36) * F(v29); precise float r1 = r0 + F(v31); v7 = U(r1); }
	// 221: v_mac_f32_e32 v35, v8, v32
	if (ex) { precise float r0 = F(v8) * F(v32); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 222: v_mac_f32_e32 v4, v8, v43
	if (ex) { precise float r0 = F(v8) * F(v43); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 223: v_mac_f32_e32 v7, v8, v5
	if (ex) { precise float r0 = F(v8) * F(v5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 224: v_mul_f32_e32 v8, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v8 = U(r0); }
	// 225: v_mac_f32_e32 v8, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 226: v_mac_f32_e32 v8, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 227: v_rsq_f32_e32 v33, v8
	if (ex) { v33 = U(inversesqrt(flush(F(v8)))); }
	// 228: v_mul_f32_e32 v29, v33, v35
	if (ex) { float r0 = esc_fmul(F(v33), F(v35)); v29 = U(r0); }
	// 229: v_mul_f32_e32 v31, v33, v4
	if (ex) { float r0 = esc_fmul(F(v33), F(v4)); v31 = U(r0); }
	// 230: v_mul_f32_e32 v8, v33, v7
	if (ex) { float r0 = esc_fmul(F(v33), F(v7)); v8 = U(r0); }
	// 231: v_mad_f32 v7, |v33|, |v7|, |v29|
	if (ex) { precise float r0 = abs(F(v33)) * abs(F(v7)); precise float r1 = r0 + abs(F(v29)); v7 = U(r1); }
	// 232: v_mac_f32_e64 v7, |v4|, |v33|
	if (ex) { precise float r0 = abs(F(v4)) * abs(F(v33)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 233: v_rcp_f32_e32 v7, v7
	if (ex) { v7 = U((1.0 / flush(F(v7)))); }
	// 234: v_mul_f32_e32 v30, v7, v31
	if (ex) { float r0 = esc_fmul(F(v7), F(v31)); v30 = U(r0); }
	// 235: v_mul_f32_e32 v29, v7, v29
	if (ex) { float r0 = esc_fmul(F(v7), F(v29)); v29 = U(r0); }
	// 236: v_mul_f32_e32 v8, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v8 = U(r0); }
	// 237: v_mov_b32_e32 v7, v29
	if (ex) { v7 = v29; }
	ex = ex && !(F(v30) >= F(0x00000000u)); // 238: v_cmpx_nge_f32_sdwa v30, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v29)); // 240: v_cmp_le_f32_e32 vcc, 0, v29
	// 241: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 242: v_add_f32_sdwa v29, -1.0, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v29))); v29 = U(r0); }
	// 243: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v8)); // 244: v_cmp_le_f32_e32 vcc, 0, v8
	// 245: v_cndmask_b32_sdwa v8, v29, -v29, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v29))) : v29); }
	ex = m8; // 246: s_mov_b64 exec, s[8:9]
	// 247: v_add_f32_sdwa v29, |v32|, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v32)), abs(F(v5))); v29 = U(r0); }
	// 248: v_add_f32_sdwa v29, v29, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v29), abs(F(v43))); v29 = U(r0); }
	// 249: v_rcp_f32_e32 v30, v29
	if (ex) { v30 = U((1.0 / flush(F(v29)))); }
	// 250: v_mul_f32_e32 v4, v30, v43
	if (ex) { float r0 = esc_fmul(F(v30), F(v43)); v4 = U(r0); }
	// 251: v_mul_f32_e32 v29, v30, v32
	if (ex) { float r0 = esc_fmul(F(v30), F(v32)); v29 = U(r0); }
	// 252: v_mul_f32_e32 v5, v30, v5
	if (ex) { float r0 = esc_fmul(F(v30), F(v5)); v5 = U(r0); }
	// 253: v_mov_b32_e32 v30, v29
	if (ex) { v30 = v29; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 254: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v29)); // 256: v_cmp_le_f32_e32 vcc, 0, v29
	// 257: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 258: v_add_f32_sdwa v29, -1.0, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v29))); v29 = U(r0); }
	// 259: v_cndmask_b32_sdwa v30, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 260: v_cmp_le_f32_e32 vcc, 0, v5
	// 261: v_cndmask_b32_sdwa v5, v29, -v29, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v29))) : v29); }
	ex = m8; // 262: s_mov_b64 exec, s[8:9]
	// 264: v_fma_f32 v5, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 265: v_fma_f32 v4, 0.5, v30, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v30), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 266: v_sub_f32_e32 v6, v6, v9
	if (ex) { float r0 = esc_fsub(F(v6), F(v9)); v6 = U(r0); }
	// 267: v_fma_f32 v29, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v29 = U(cl); }
	// 268: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 269: v_mad_f32 v5, 0x437f0000, v5, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 270: v_mad_f32 v4, 0x437f0000, v4, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	m8 = ex && !(F(v28) <= F(s32)); // 271: v_cmp_nle_f32_sdwa s[8:9], v28, s32 src0_sel:DWORD src1_sel:DWORD
	// 272: v_mad_f32 v30, 0x457ff000, v29, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v29); precise float r1 = r0 + F(0x3f000000u); v30 = U(r1); }
	// 273: v_mad_f32 v7, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	m10 = ex && !(F(v27) <= F(s32)); // 274: v_cmp_nle_f32_sdwa s[10:11], v27, s32 src0_sel:DWORD src1_sel:DWORD
	if (ex) v31 = imov(3, 1, 1); // 275: v_interp_mov_f32_e32 v31, p20, attr3.y
	m106 = ex && !(F(s33) <= F(s32)); // 276: v_cmp_nle_f32_sdwa vcc, s33, s32 src0_sel:DWORD src1_sel:DWORD
	// 277: v_cndmask_b32_e64 v8, 0, v28, s[8:9]
	if (ex) { v8 = (m8 ? v28 : 0x00000000u); }
	// 278: v_mad_f32 v28, v23, v6, v9 clamp
	if (ex) { precise float r0 = F(v23) * F(v6); precise float r1 = r0 + F(v9); float cl = clamp(r1, 0.0, 1.0); v28 = U(cl); }
	// 279: v_cvt_u32_f32_e32 v6, v4
	if (ex) { v6 = cvt_u32(F(v4)); }
	// 280: v_cvt_u32_f32_e32 v4, v30
	if (ex) { v4 = cvt_u32(F(v30)); }
	if (ex) v9 = imov(3, 1, 0); // 281: v_interp_mov_f32_e32 v9, p10, attr3.y
	// 282: v_cvt_u32_f32_e32 v29, v7
	if (ex) { v29 = cvt_u32(F(v7)); }
	// 283: s_load_dwordx2 s[12:13], s[30:31], 0x2a8
	s12 = ubo(26);
	s13 = ubo(27);
	// 284: v_cndmask_b32_e64 v27, 0, v27, s[10:11]
	if (ex) { v27 = (m10 ? v27 : 0x00000000u); }
	// 286: v_mul_f32_e32 v7, 0x437f0000, v28
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v28)); v7 = U(r0); }
	if (ex) v28 = imov(3, 1, 2); // 287: v_interp_mov_f32_e32 v28, p0, attr3.y
	// 288: v_and_b32_e32 v30, 0xfff, v29
	if (ex) { v30 = (0x00000fffu & v29); }
	// 289: v_fma_mix_f32 v29, 1.0, v9, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v28))); v29 = U(r0); }
	// 290: v_cvt_u32_f32_sdwa v28, v5 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v28 = (v28 & 0xff00ffffu) | ((cvt_u32(F(v5)) & 0xffu) << 16u); }
	// 291: v_interp_p1_f32_e32 v5, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 292: v_lshlrev_b32_e32 v9, 12, v30
	if (ex) { v9 = (v30 << (0x0000000cu & 31u)); }
	// 293: v_fma_mix_f32 v30, 1.0, v31, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v28))); v30 = U(r0); }
	// 294: v_fma_mix_f32 v29, v0, v29, v28 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32(v28)); v29 = U(r0); }
	// 295: v_lshlrev_b32_sdwa v28, 8, v28 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v28 = (((v28 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	if (ex) v5 = iattr(0, 2); // 296: v_interp_p2_f32_e32 v5, v1, attr0.z
	// 297: v_and_or_b32 v9, 0xfff, v4, v9
	if (ex) { v9 = ((0x00000fffu & v4) | v9); }
	// 298: v_mac_f32_e64 v29, v30, v1 clamp
	if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v29); float cl = clamp(r1, 0.0, 1.0); v29 = U(cl); }
	// 299: v_cndmask_b32_sdwa v30, 0, s33, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? s33 : 0x00000000u); }
	// 300: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 302: s_load_dword vcc_lo, s[24:25], 0x20
	s106 = ubo(28);
	// 303: v_and_or_b32 v28, 0xff, v6, v28
	if (ex) { v28 = ((0x000000ffu & v6) | v28); }
	// 304: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 305: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 306: v_mul_f32_e32 v26, v26, v30
	if (ex) { float r0 = esc_fmul(F(v26), F(v30)); v26 = U(r0); }
	if (ex) v6 = iattr(0, 1); // 307: v_interp_p2_f32_e32 v6, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 308: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 309: v_mul_f32_e32 v1, v4, v6
	if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v1 = U(r0); }
	// 310: v_mul_f32_e32 v0, v4, v0
	if (ex) { float r0 = esc_fmul(F(v4), F(v0)); v0 = U(r0); }
	// 312: image_sample v[4:6], v[10:11], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 313: v_mad_f32 v1, -0.5, v1, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 314: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 315: v_mad_f32 v1, v3, s13, -v1
	if (ex) { precise float r0 = F(v3) * F(s13); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 316: v_mad_f32 v0, s12, v2, -v0
	if (ex) { precise float r0 = F(s12) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 317: v_mul_f32_e32 v3, v24, v30
	if (ex) { float r0 = esc_fmul(F(v24), F(v30)); v3 = U(r0); }
	// 318: v_mul_f32_e32 v24, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v24 = U(r0); }
	// 319: v_mul_f32_e32 v30, v25, v30
	if (ex) { float r0 = esc_fmul(F(v25), F(v30)); v30 = U(r0); }
	// 320: v_mad_f32 v25, 0x41700000, v29, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v29); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 321: v_mul_f32_e32 v26, 0x3a83126f, v3
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v3)); v26 = U(r0); }
	// 322: v_cvt_pkrtz_f16_f32_e32 v3, v0, v1
	if (ex) { v3 = pkrtz(F(v0), F(v1)); }
	// 323: image_sample v[0:2], v[10:11], s[28:35], s[8:11] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v10), F(v11))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[3]); } }
	// 324: v_mul_f32_sdwa v11, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v11 = U(r0); }
	// 325: v_cvt_u32_f32_e32 v25, v25
	if (ex) { v25 = cvt_u32(F(v25)); }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 326: s_bfm_b32 vcc_lo, 4, 20
	// 327: v_mul_f32_e32 v29, 0x3a83126f, v30
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v30)); v29 = U(r0); }
	// 328: v_lshl_or_b32 v25, v25, 4, 1
	if (ex) { v25 = ((v25 << (0x00000004u & 31u)) | 0x00000001u); }
	// 329: v_cvt_pkrtz_f16_f32_e32 v10, v26, v29
	if (ex) { v10 = pkrtz(F(v26), F(v29)); }
	// 330: v_med3_f32 v26, 1.0, v11, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v11), F(0x00000000u)), 0.0, 1.0); v26 = U(cl); }
	// 331: v_cvt_pkrtz_f16_f32_e64 v11, v24, 0
	if (ex) { v11 = pkrtz(F(v24), F(0x00000000u)); }
	// 332: v_and_b32_e32 v24, 0xfffff0ff, v25
	if (ex) { v24 = (0xfffff0ffu & v25); }
	// 333: v_mad_f32 v25, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 334: v_cvt_u32_f32_e32 v25, v25
	if (ex) { v25 = cvt_u32(F(v25)); }
	// 335: v_lshl_or_b32 v25, v25, 16, v28
	if (ex) { v25 = ((v25 << (0x00000010u & 31u)) | v28); }
	// 337: v_sub_f32_e32 v16, v16, v6
	if (ex) { float r0 = esc_fsub(F(v16), F(v6)); v16 = U(r0); }
	// 338: v_sub_f32_e32 v15, v15, v5
	if (ex) { float r0 = esc_fsub(F(v15), F(v5)); v15 = U(r0); }
	// 339: v_sub_f32_e32 v26, v14, v4
	if (ex) { float r0 = esc_fsub(F(v14), F(v4)); v26 = U(r0); }
	// 340: v_and_b32_e32 v28, 0xf0ffffff, v25
	if (ex) { v28 = (0xf0ffffffu & v25); }
	// 341: v_mac_f32_e32 v6, v16, v23
	if (ex) { precise float r0 = F(v16) * F(v23); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 342: v_mac_f32_e32 v5, v15, v23
	if (ex) { precise float r0 = F(v15) * F(v23); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 343: v_mad_f32 v25, v23, v26, v4
	if (ex) { precise float r0 = F(v23) * F(v26); precise float r1 = r0 + F(v4); v25 = U(r1); }
	// 344: v_sub_f32_e32 v4, v21, v6
	if (ex) { float r0 = esc_fsub(F(v21), F(v6)); v4 = U(r0); }
	// 345: v_sub_f32_e32 v16, v19, v5
	if (ex) { float r0 = esc_fsub(F(v19), F(v5)); v16 = U(r0); }
	// 346: v_sub_f32_e32 v18, v18, v25
	if (ex) { float r0 = esc_fsub(F(v18), F(v25)); v18 = U(r0); }
	// 347: v_mad_f32 v4, v8, v4, v6
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v6); v4 = U(r1); }
	// 348: v_mac_f32_e32 v5, v16, v8
	if (ex) { precise float r0 = F(v16) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 350: v_sub_f32_e32 v16, v12, v0
	if (ex) { float r0 = esc_fsub(F(v12), F(v0)); v16 = U(r0); }
	// 351: v_mac_f32_e64 v2, v23, -v2
	if (ex) { precise float r0 = F(v23) * (-F(v2)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 352: v_mac_f32_e32 v25, v18, v8
	if (ex) { precise float r0 = F(v18) * F(v8); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 353: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 354: v_sub_f32_e32 v12, v22, v5
	if (ex) { float r0 = esc_fsub(F(v22), F(v5)); v12 = U(r0); }
	// 355: v_mad_f32 v18, v23, v16, v0
	if (ex) { precise float r0 = F(v23) * F(v16); precise float r1 = r0 + F(v0); v18 = U(r1); }
	// 356: v_sub_f32_e32 v16, v17, v4
	if (ex) { float r0 = esc_fsub(F(v17), F(v4)); v16 = U(r0); }
	// 357: v_mad_f32 v17, -v2, v8, v2
	if (ex) { precise float r0 = (-F(v2)) * F(v8); precise float r1 = r0 + F(v2); v17 = U(r1); }
	// 358: v_sub_f32_e32 v15, v20, v25
	if (ex) { float r0 = esc_fsub(F(v20), F(v25)); v15 = U(r0); }
	// 359: v_mac_f32_e32 v5, v12, v27
	if (ex) { precise float r0 = F(v12) * F(v27); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 360: v_sub_f32_e32 v12, v13, v18
	if (ex) { float r0 = esc_fsub(F(v13), F(v18)); v12 = U(r0); }
	// 361: v_mac_f32_e32 v4, v16, v27
	if (ex) { precise float r0 = F(v16) * F(v27); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 362: v_mac_f32_e64 v17, v27, -v17 clamp
	if (ex) { precise float r0 = F(v27) * (-F(v17)); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	// 363: v_mac_f32_e32 v25, v15, v27
	if (ex) { precise float r0 = F(v15) * F(v27); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 364: v_log_f32_sdwa v5, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v5))))); }
	// 365: v_mac_f32_e32 v18, v12, v8
	if (ex) { precise float r0 = F(v12) * F(v8); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 366: v_log_f32_sdwa v0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v0 = U(log2(flush(abs(F(v4))))); }
	// 367: v_mad_f32 v8, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 368: v_log_f32_sdwa v6, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v25))))); }
	// 369: v_mul_f32_e32 v4, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v4 = U(r0); }
	// 370: v_sub_f32_e32 v12, 0x3f4ccccd, v18
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v18)); v12 = U(r0); }
	// 371: v_mul_f32_e32 v13, 0x3ee8ba2e, v0
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v0)); v13 = U(r0); }
	// 372: v_cvt_pk_u8_f32 v0, v1, 3, 0
	if (ex) { v0 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 373: v_mul_f32_e32 v5, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v5 = U(r0); }
	// 374: v_cvt_u32_f32_e32 v6, v8
	if (ex) { v6 = cvt_u32(F(v8)); }
	// 375: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 376: v_exp_f32_e32 v2, v13
	if (ex) { v2 = U(exp2(flush(F(v13)))); }
	// 377: v_mac_f32_e64 v18, v12, v27 clamp
	if (ex) { precise float r0 = F(v12) * F(v27); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 378: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 379: v_lshl_or_b32 v6, v6, 8, v24
	if (ex) { v6 = ((v6 << (0x00000008u & 31u)) | v24); }
	// 380: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 381: v_mul_f32_e32 v2, 0x437f0000, v2
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v2)); v2 = U(r0); }
	// 382: v_mul_f32_e32 v8, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v8 = U(r0); }
	// 383: v_mul_f32_e32 v1, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v1 = U(r0); }
	// 384: v_or_b32_e32 v6, 0x8000, v6
	if (ex) { v6 = (0x00008000u | v6); }
	// 385: v_cvt_pk_u8_f32 v0, v2, 2, v0
	if (ex) { v0 = cvt_pk_u8(F(v2), 0x00000002u, v0); }
	// 386: v_cvt_pk_u8_f32 v5, v8, 3, v9
	if (ex) { v5 = cvt_pk_u8(F(v8), 0x00000003u, v9); }
	// 387: v_and_or_b32 v2, 0xff008ff1, v6, vcc_lo
	if (ex) { v2 = ((0xff008ff1u & v6) | s106); }
	// 388: v_cvt_pk_u8_f32 v0, v4, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000001u, v0); }
	// 389: v_cvt_pk_u8_f32 v2, v7, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v7), 0x00000003u, v2); }
	// 390: v_cvt_pk_u8_f32 v0, v1, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v1), 0x00000000u, v0); }
	ex = m26; // 391: s_mov_b64 exec, s[26:27]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 392: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 393: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 394: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v28, 0u, 0u, 0u); // 395: exp mrt3 v28, off, off, off
	if (ex) mrt4 = uvec4(v3, 0u, 0u, 0u); // 396: exp mrt4 v3, v3, off, off compr
	if (ex) mrt5 = uvec4(v10, v11, 0u, 0u); // 397: exp mrt5 v10, v10, v11, v11 done compr
}
