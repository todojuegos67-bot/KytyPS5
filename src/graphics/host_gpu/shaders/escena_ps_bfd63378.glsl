// GENERADO por tools/rn/escena/gen.py desde bfd6337884112f9d (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dword s26, s[30:31], 0x38
	s26 = ubo(0);
	// 6: s_load_dword s27, s[30:31], 0x80
	s27 = ubo(1);
	m28 = ex; // 7: s_mov_b64 s[28:29], exec
	ex = esc_exec_vivo(); // 8: s_wqm_b64 exec, exec
	if (ex) v4 = imov(1, 1, 2); // 10: v_interp_mov_f32_e32 v4, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 11: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v6 = imov(1, 1, 1); // 12: v_interp_mov_f32_e32 v6, p20, attr1.y
	m106 = ex && (F(s27) > F(s26)); // 14: v_cmp_gt_f32_sdwa vcc, s27, s26 src0_sel:DWORD src1_sel:DWORD
	// 15: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 16: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 17: v_fma_mix_f32 v7, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v7 = U(r0); }
	// 18: v_fma_mix_f32 v8, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v8 = U(r0); }
	// 19: v_fma_mix_f32 v5, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v5 = U(r0); }
	// 20: v_fma_mix_f32 v6, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v6 = U(r0); }
	// 21: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 22: v_fma_mix_f32 v7, v0, v7, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v4)); v7 = U(r0); }
	// 23: v_fma_mix_f32 v8, v0, v8, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v4 >> 16u))); v8 = U(r0); }
	// 26: v_mac_f32_e32 v7, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 27: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	bool c27 = m106; // 28: s_cbranch_vccz 33 (uniforme: vcc de dos escalares)
	if (c27) {
		// 30: s_load_dword s0, s[32:33], 0x300
		s0 = ubo(2);
		// 31: s_load_dwordx2 vcc, s[30:31], 0x78
		s106 = ubo(3);
		s107 = ubo(4);
		// 33: v_mad_f32 v9, s0, vcc_lo, v7
		if (ex) { precise float r0 = F(s0) * F(s106); precise float r1 = r0 + F(v7); v9 = U(r1); }
		// 34: v_mad_f32 v10, s0, vcc_hi, v8
		if (ex) { precise float r0 = F(s0) * F(s107); precise float r1 = r0 + F(v8); v10 = U(r1); }
		// 38: image_sample v[4:6], v[7:8], s[36:43], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 39: s_load_dword s1, s[32:33], 0x970
		s1 = ubo(5);
		// 40: image_sample v9, v[9:10], s[44:51], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 41: s_load_dword vcc_lo, s[30:31], 0x70
		s106 = ubo(6);
		// 43: v_mul_f32_sdwa v10, s1, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s1), F(s106)); v10 = U(r0); }
		// 45: v_mul_f32_e32 v11, v10, v4
		if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v11 = U(r0); }
		// 47: v_mul_f32_e32 v4, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v4 = U(r0); }
		// 48: v_mul_f32_e32 v10, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v10 = U(r0); }
		// 49: v_mul_f32_e32 v9, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v9 = U(r0); }
		// 50: v_mul_f32_e32 v11, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v11 = U(r0); }
	}
	if (ex) v4 = imov(1, 3, 0); // 51: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v19 = imov(1, 3, 2); // 53: v_interp_mov_f32_e32 v19, p0, attr1.w
	if (ex) v20 = imov(1, 3, 1); // 54: v_interp_mov_f32_e32 v20, p20, attr1.w
	if (ex) v12 = imov(1, 2, 2); // 55: v_interp_mov_f32_e32 v12, p0, attr1.z
	if (ex) v14 = imov(1, 2, 0); // 56: v_interp_mov_f32_e32 v14, p10, attr1.z
	if (ex) v16 = imov(3, 0, 2); // 57: v_interp_mov_f32_e32 v16, p0, attr3.x
	if (ex) v22 = imov(3, 0, 0); // 58: v_interp_mov_f32_e32 v22, p10, attr3.x
	// 59: v_fma_mix_f32 v21, 1.0, v20, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v19 >> 16u)))); v21 = U(r0); }
	// 60: v_fma_mix_f32 v13, 1.0, v4, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v19))); v13 = U(r0); }
	// 61: v_fma_mix_f32 v18, 1.0, v14, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v18 = U(r0); }
	// 62: v_fma_mix_f32 v17, 1.0, v20, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v19))); v17 = U(r0); }
	if (ex) v20 = imov(1, 2, 1); // 63: v_interp_mov_f32_e32 v20, p20, attr1.z
	// 64: v_fma_mix_f32 v23, 1.0, v22, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v16))); v23 = U(r0); }
	// 65: v_fma_mix_f32 v13, v0, v13, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v19)); v13 = U(r0); }
	// 66: v_fma_mix_f32 v18, v0, v18, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v12)); v18 = U(r0); }
	// 67: v_fma_mix_f32 v15, 1.0, v4, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v19 >> 16u)))); v15 = U(r0); }
	// 69: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 70: v_fma_mix_f32 v23, v0, v23, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v16)); v23 = U(r0); }
	m8 = ex; // 71: s_mov_b64 s[8:9], exec
	// 72: v_fma_mix_f32 v15, v0, v15, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v19 >> 16u))); v15 = U(r0); }
	// 73: v_fma_mix_f32 v19, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v19 = U(r0); }
	// 74: v_fma_mix_f32 v14, 1.0, v20, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v12))); v14 = U(r0); }
	// 75: v_mac_f32_e32 v15, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 76: v_fma_mix_f32 v21, 1.0, v20, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v12 >> 16u)))); v21 = U(r0); }
	if (ex) v20 = imov(3, 0, 1); // 77: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 78: v_fma_mix_f32 v19, v0, v19, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v12 >> 16u))); v19 = U(r0); }
	// 79: v_mad_f32 v12, v1, v17, v13
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v13); v12 = U(r1); }
	if (ex) v17 = imov(2, 0, 2); // 80: v_interp_mov_f32_e32 v17, p0, attr2.x
	// 81: v_mad_f32 v14, v1, v14, v18
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v18); v14 = U(r1); }
	// 82: v_fma_mix_f32 v18, 1.0, v20, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v16 >> 16u)))); v18 = U(r0); }
	// 83: v_mad_f32 v13, v1, v21, v19
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v19); v13 = U(r1); }
	// 84: v_fma_mix_f32 v21, 1.0, v22, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v16 >> 16u)))); v21 = U(r0); }
	// 85: v_fma_mix_f32 v22, 1.0, v20, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v16))); v22 = U(r0); }
	// 86: v_mul_f32_e32 v19, v12, v15
	if (ex) { float r0 = esc_fmul(F(v12), F(v15)); v19 = U(r0); }
	// 87: v_cvt_f32_i32_e32 v20, v17
	if (ex) { v20 = U(float(int(v17))); }
	// 88: v_fma_mix_f32 v16, v0, v21, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v16 >> 16u))); v16 = U(r0); }
	// 89: v_mad_f32 v17, v1, v22, v23
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v23); v17 = U(r1); }
	// 91: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 92: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 93: v_mac_f32_e32 v16, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 94: v_mul_f32_e32 v21, v14, v17
	if (ex) { float r0 = esc_fmul(F(v14), F(v17)); v21 = U(r0); }
	// 95: v_mul_f32_e32 v23, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v23 = U(r0); }
	// 96: v_mul_f32_e32 v22, v13, v16
	if (ex) { float r0 = esc_fmul(F(v13), F(v16)); v22 = U(r0); }
	// 97: v_mac_f32_e64 v21, -v13, v15
	if (ex) { precise float r0 = (-F(v13)) * F(v15); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 98: v_mac_f32_e32 v23, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 99: v_mac_f32_e64 v19, -v14, v16
	if (ex) { precise float r0 = (-F(v14)) * F(v16); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 100: v_mac_f32_e64 v22, -v12, v17
	if (ex) { precise float r0 = (-F(v12)) * F(v17); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 101: v_mul_f32_e32 v18, v20, v19
	if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v18 = U(r0); }
	// 102: v_mul_f32_e32 v19, v20, v22
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); v19 = U(r0); }
	// 103: v_sub_f32_e32 v22, 1.0, v23
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v23)); v22 = U(r0); }
	// 104: v_mul_f32_e32 v20, v20, v21
	if (ex) { float r0 = esc_fmul(F(v20), F(v21)); v20 = U(r0); }
	// 105: v_max_f32_e32 v22, 0, v22
	if (ex) { v22 = U(fmax_e(F(0x00000000u), F(v22))); }
	// 106: v_add_f32_e32 v21, v22, v23
	if (ex) { float r0 = esc_fadd(F(v22), F(v23)); v21 = U(r0); }
	// 107: v_sqrt_f32_e32 v22, v22
	if (ex) { v22 = U(sqrt(flush(F(v22)))); }
	// 108: v_rsq_f32_e32 v23, v21
	if (ex) { v23 = U(inversesqrt(flush(F(v21)))); }
	// 109: v_mul_f32_e32 v21, v23, v4
	if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v21 = U(r0); }
	// 110: v_mul_f32_e32 v5, v23, v5
	if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v5 = U(r0); }
	// 111: v_mul_f32_e32 v4, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v4 = U(r0); }
	// 112: v_mul_f32_e32 v22, v15, v21
	if (ex) { float r0 = esc_fmul(F(v15), F(v21)); v22 = U(r0); }
	// 113: v_mul_f32_e32 v17, v17, v21
	if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v17 = U(r0); }
	// 114: v_mul_f32_e32 v16, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v16 = U(r0); }
	// 115: v_mac_f32_e32 v22, v5, v19
	if (ex) { precise float r0 = F(v5) * F(v19); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 116: v_mac_f32_e32 v17, v5, v18
	if (ex) { precise float r0 = F(v5) * F(v18); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 117: v_mad_f32 v19, v20, v5, v16
	if (ex) { precise float r0 = F(v20) * F(v5); precise float r1 = r0 + F(v16); v19 = U(r1); }
	// 118: v_mac_f32_e32 v22, v4, v14
	if (ex) { precise float r0 = F(v4) * F(v14); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 119: v_mad_f32 v16, v13, v4, v17
	if (ex) { precise float r0 = F(v13) * F(v4); precise float r1 = r0 + F(v17); v16 = U(r1); }
	// 120: v_mac_f32_e32 v19, v4, v12
	if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 121: v_mul_f32_e32 v4, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v4 = U(r0); }
	// 122: v_mac_f32_e32 v4, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 123: v_mac_f32_e32 v4, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 124: v_rsq_f32_e32 v18, v4
	if (ex) { v18 = U(inversesqrt(flush(F(v4)))); }
	// 125: v_mul_f32_e32 v15, v18, v22
	if (ex) { float r0 = esc_fmul(F(v18), F(v22)); v15 = U(r0); }
	// 126: v_mul_f32_e32 v17, v18, v19
	if (ex) { float r0 = esc_fmul(F(v18), F(v19)); v17 = U(r0); }
	// 127: v_mul_f32_e32 v4, v18, v16
	if (ex) { float r0 = esc_fmul(F(v18), F(v16)); v4 = U(r0); }
	// 128: v_mad_f32 v5, |v18|, |v16|, |v15|
	if (ex) { precise float r0 = abs(F(v18)) * abs(F(v16)); precise float r1 = r0 + abs(F(v15)); v5 = U(r1); }
	// 129: v_mac_f32_e64 v5, |v19|, |v18|
	if (ex) { precise float r0 = abs(F(v19)) * abs(F(v18)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 130: v_rcp_f32_e32 v5, v5
	if (ex) { v5 = U((1.0 / flush(F(v5)))); }
	// 131: v_mul_f32_e32 v16, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v16 = U(r0); }
	// 132: v_mul_f32_e32 v15, v5, v15
	if (ex) { float r0 = esc_fmul(F(v5), F(v15)); v15 = U(r0); }
	// 133: v_mul_f32_e32 v4, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
	// 134: v_mov_b32_e32 v5, v15
	if (ex) { v5 = v15; }
	ex = ex && !(F(v16) >= F(0x00000000u)); // 135: v_cmpx_nge_f32_sdwa v16, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v15)); // 137: v_cmp_le_f32_e32 vcc, 0, v15
	// 138: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 139: v_add_f32_sdwa v15, -1.0, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v15))); v15 = U(r0); }
	// 140: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 141: v_cmp_le_f32_e32 vcc, 0, v4
	// 142: v_cndmask_b32_sdwa v4, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v15))) : v15); }
	ex = m8; // 143: s_mov_b64 exec, s[8:9]
	// 144: v_add_f32_sdwa v15, |v14|, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v14)), abs(F(v13))); v15 = U(r0); }
	// 145: v_add_f32_sdwa v15, v15, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v15), abs(F(v12))); v15 = U(r0); }
	// 146: v_rcp_f32_e32 v16, v15
	if (ex) { v16 = U((1.0 / flush(F(v15)))); }
	// 147: v_mul_f32_e32 v15, v16, v12
	if (ex) { float r0 = esc_fmul(F(v16), F(v12)); v15 = U(r0); }
	// 148: v_mul_f32_e32 v14, v16, v14
	if (ex) { float r0 = esc_fmul(F(v16), F(v14)); v14 = U(r0); }
	// 149: v_mul_f32_e32 v13, v16, v13
	if (ex) { float r0 = esc_fmul(F(v16), F(v13)); v13 = U(r0); }
	// 150: v_mov_b32_e32 v12, v14
	if (ex) { v12 = v14; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 151: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 153: v_cmp_le_f32_e32 vcc, 0, v14
	// 154: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 155: v_add_f32_sdwa v14, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v14 = U(r0); }
	// 156: v_cndmask_b32_sdwa v12, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v12))) : v12); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 157: v_cmp_le_f32_e32 vcc, 0, v13
	// 158: v_cndmask_b32_sdwa v13, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v14))) : v14); }
	ex = m8; // 159: s_mov_b64 exec, s[8:9]
	// 161: v_fma_f32 v13, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 162: v_fma_f32 v14, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 163: v_max_f32_sdwa v4, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v4 = U(cl); }
	// 164: v_fma_f32 v6, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m106 = ex && !(F(s27) <= F(s26)); // 165: v_cmp_nle_f32_sdwa vcc, s27, s26 src0_sel:DWORD src1_sel:DWORD
	// 166: v_fma_f32 v15, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 167: v_mad_f32 v5, 0x437f0000, v13, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 168: v_mad_f32 v13, 0x457ff000, v14, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 169: v_interp_p1_f32_e32 v17, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 171: v_mad_f32 v14, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 172: v_cndmask_b32_sdwa v15, 0, s27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? s27 : 0x00000000u); }
	// 173: v_cvt_u32_f32_e32 v16, v13
	if (ex) { v16 = cvt_u32(F(v13)); }
	if (ex) v17 = iattr(0, 2); // 174: v_interp_p2_f32_e32 v17, v1, attr0.z
	// 177: image_sample v[22:23], v[7:8], s[8:15], s[20:23] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v22 = U(r[0]); v23 = U(r[1]); } }
	// 178: s_load_dwordx4 s[24:27], s[30:31], 0x50
	s24 = ubo(7);
	s25 = ubo(8);
	s26 = ubo(9);
	// 179: v_and_b32_e32 v16, 0xfff, v16
	if (ex) { v16 = (0x00000fffu & v16); }
	// 180: s_load_dword vcc_lo, s[30:31], 0x20
	s106 = ubo(10);
	// 181: s_load_dwordx2 s[30:31], s[32:33], 0x2a8
	s30 = ubo(11);
	s31 = ubo(12);
	// 182: v_mul_f32_e32 v13, v10, v15
	if (ex) { float r0 = esc_fmul(F(v10), F(v15)); v13 = U(r0); }
	// 183: v_cvt_u32_f32_e32 v12, v14
	if (ex) { v12 = cvt_u32(F(v14)); }
	// 184: v_lshlrev_b32_e32 v19, 12, v16
	if (ex) { v19 = (v16 << (0x0000000cu & 31u)); }
	// 185: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 186: v_mul_f32_e32 v14, v11, v15
	if (ex) { float r0 = esc_fmul(F(v11), F(v15)); v14 = U(r0); }
	// 187: v_mul_f32_e32 v13, 0x3a83126f, v13
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v13)); v13 = U(r0); }
	// 188: v_mul_f32_e32 v10, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v10 = U(r0); }
	// 189: v_cvt_u32_f32_sdwa v4, v5 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v5)) & 0xffu) << 16u); }
	// 190: v_mad_f32 v5, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	if (ex) v16 = iattr(0, 1); // 191: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 192: v_lshlrev_b32_sdwa v11, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v11 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 193: v_cvt_u32_f32_e32 v18, v5
	if (ex) { v18 = cvt_u32(F(v5)); }
	// 194: image_sample v[4:6], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 195: v_and_or_b32 v11, 0xff, v18, v11
	if (ex) { v11 = ((0x000000ffu & v18) | v11); }
	// 196: v_mul_f32_e32 v18, v9, v15
	if (ex) { float r0 = esc_fmul(F(v9), F(v15)); v18 = U(r0); }
	// 197: v_rcp_f32_e32 v15, v17
	if (ex) { v15 = U((1.0 / flush(F(v17)))); }
	// 198: v_interp_p1_f32_e32 v17, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 199: v_and_or_b32 v9, 0xfff, v12, v19
	if (ex) { v9 = ((0x00000fffu & v12) | v19); }
	// 200: v_mul_f32_e32 v12, 0x3a83126f, v14
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v14)); v12 = U(r0); }
	// 201: v_mul_f32_e32 v19, 0x3a83126f, v18
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v18)); v19 = U(r0); }
	if (ex) v18 = imov(3, 1, 0); // 202: v_interp_mov_f32_e32 v18, p10, attr3.y
	// 203: v_mul_f32_e32 v14, v15, v16
	if (ex) { float r0 = esc_fmul(F(v15), F(v16)); v14 = U(r0); }
	if (ex) v16 = imov(3, 1, 2); // 204: v_interp_mov_f32_e32 v16, p0, attr3.y
	if (ex) v17 = iattr(0, 0); // 205: v_interp_p2_f32_e32 v17, v1, attr0.x
	// 206: v_cvt_pkrtz_f16_f32_e32 v13, v13, v19
	if (ex) { v13 = pkrtz(F(v13), F(v19)); }
	if (ex) v19 = imov(3, 1, 1); // 207: v_interp_mov_f32_e32 v19, p20, attr3.y
	// 208: v_mad_f32 v21, -0.5, v14, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 209: v_fma_mix_f32 v18, 1.0, v18, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v16))); v18 = U(r0); }
	// 210: v_mul_f32_e32 v15, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v15 = U(r0); }
	// 211: v_cvt_pkrtz_f16_f32_e64 v12, v12, 0
	if (ex) { v12 = pkrtz(F(v12), F(0x00000000u)); }
	// 212: v_fma_mix_f32 v14, 1.0, v19, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v16))); v14 = U(r0); }
	// 214: v_mul_f32_sdwa v19, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v19 = U(r0); }
	// 215: v_fma_mix_f32 v0, v0, v18, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v16)); v0 = U(r0); }
	// 216: v_mad_f32 v15, 0.5, v15, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 218: v_mul_f32_e32 v17, s26, v6
	if (ex) { float r0 = esc_fmul(F(s26), F(v6)); v17 = U(r0); }
	// 219: v_mul_f32_e32 v20, s25, v5
	if (ex) { float r0 = esc_fmul(F(s25), F(v5)); v20 = U(r0); }
	// 220: v_mul_f32_e32 v18, s24, v4
	if (ex) { float r0 = esc_fmul(F(s24), F(v4)); v18 = U(r0); }
	// 221: v_mac_f32_e64 v0, v14, v1 clamp
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v0); float cl = clamp(r1, 0.0, 1.0); v0 = U(cl); }
	// 222: v_mad_f32 v1, s30, v2, -v15
	if (ex) { precise float r0 = F(s30) * F(v2); precise float r1 = r0 + (-F(v15)); v1 = U(r1); }
	// 223: v_log_f32_sdwa v17, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v17))))); }
	// 224: v_log_f32_sdwa v16, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v20))))); }
	// 225: v_med3_f32 v19, 1.0, v19, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v19), F(0x00000000u)), 0.0, 1.0); v19 = U(cl); }
	// 226: v_mad_f32 v0, 0x41700000, v0, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 227: v_log_f32_sdwa v8, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v18))))); }
	// 228: v_mul_f32_e32 v6, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v6 = U(r0); }
	// 229: v_mul_f32_e32 v7, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v7 = U(r0); }
	// 230: v_mad_f32 v14, 0x41700000, v19, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 231: v_cvt_u32_f32_e32 v0, v0
	if (ex) { v0 = cvt_u32(F(v0)); }
	// 232: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 233: v_exp_f32_e32 v16, v6
	if (ex) { v16 = U(exp2(flush(F(v6)))); }
	// 234: v_exp_f32_e32 v4, v7
	if (ex) { v4 = U(exp2(flush(F(v7)))); }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 235: s_bfm_b32 vcc_lo, 4, 20
	// 236: v_lshl_or_b32 v0, v0, 4, 0x8001
	if (ex) { v0 = ((v0 << (0x00000004u & 31u)) | 0x00008001u); }
	// 237: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 238: v_mul_f32_e32 v5, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v5 = U(r0); }
	// 239: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 240: v_exp_f32_e32 v16, v8
	if (ex) { v16 = U(exp2(flush(F(v8)))); }
	// 241: v_and_or_b32 v7, 0xff0080f1, v0, vcc_lo
	if (ex) { v7 = ((0xff0080f1u & v0) | s106); }
	// 242: v_max_f32_sdwa v8, 0, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v22)), 0.0, 1.0); v8 = U(cl); }
	// 243: v_mad_f32 v21, v3, s31, -v21
	if (ex) { precise float r0 = F(v3) * F(s31); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 244: v_lshl_or_b32 v11, v14, 16, v11
	if (ex) { v11 = ((v14 << (0x00000010u & 31u)) | v11); }
	// 245: v_mul_f32_e32 v3, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v3 = U(r0); }
	// 246: v_cvt_pk_u8_f32 v0, v10, 3, v7
	if (ex) { v0 = cvt_pk_u8(F(v10), 0x00000003u, v7); }
	// 247: v_mul_f32_e32 v7, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v7 = U(r0); }
	// 248: v_cvt_pkrtz_f16_f32_e32 v2, v1, v21
	if (ex) { v2 = pkrtz(F(v1), F(v21)); }
	// 249: v_mul_f32_e32 v1, 0x437f0000, v23
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v23)); v1 = U(r0); }
	// 250: v_cvt_pk_u8_f32 v6, v7, 3, v9
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v9); }
	// 251: v_cvt_pk_u8_f32 v1, v1, 3, 0
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 252: v_cvt_pk_u8_f32 v5, v5, 2, v1
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v1); }
	// 253: v_and_b32_e32 v1, 0xf0ffffff, v11
	if (ex) { v1 = (0xf0ffffffu & v11); }
	// 254: v_cvt_pk_u8_f32 v4, v4, 1, v5
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000001u, v5); }
	// 255: v_cvt_pk_u8_f32 v3, v3, 0, v4
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000000u, v4); }
	ex = m28; // 256: s_mov_b64 exec, s[28:29]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 257: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 258: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 259: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 260: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 261: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v13, v12, 0u, 0u); // 262: exp mrt5 v13, v13, v12, v12 done compr
}
