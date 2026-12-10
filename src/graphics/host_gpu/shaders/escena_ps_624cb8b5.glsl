// GENERADO por tools/rn/escena/gen.py desde 624cb8b59c63953b (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 s[2:3], s[16:17], 0x94
	s2 = ubo(0);
	s3 = ubo(1);
	// 9: s_load_dword vcc_lo, s[16:17], 0x88
	s106 = ubo(2);
	s20 = 0x3d4ccccdu; // 10: s_mov_b32 s20, 0x3d4ccccd
	// 11: s_load_dword s22, s[16:17], 0x38
	s22 = ubo(3);
	m18 = ex; // 12: s_mov_b64 s[18:19], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	if (ex) v20 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v20, p0, attr1.z
	if (ex) v22 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v22, p10, attr1.z
	if (ex) v6 = imov(1, 3, 2); // 16: v_interp_mov_f32_e32 v6, p0, attr1.w
	if (ex) v12 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v12, p10, attr1.w
	if (ex) v21 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v21, p20, attr1.z
	if (ex) v7 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v7, p20, attr1.w
	// 20: v_fma_mix_f32 v9, 1.0, v22, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v20 >> 16u)))); v9 = U(r0); }
	// 22: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 23: v_fma_mix_f32 v8, 1.0, v12, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v6))); v8 = U(r0); }
	// 24: v_fma_mix_f32 v4, 1.0, v21, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v20 >> 16u)))); v4 = U(r0); }
	// 25: v_fma_mix_f32 v5, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v5 = U(r0); }
	// 26: v_fma_mix_f32 v13, v0, v9, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v20 >> 16u))); v13 = U(r0); }
	// 27: v_max_f32_sdwa v10, s20, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = U(fmax_e(F(s20), F(s2))); }
	// 28: v_fma_mix_f32 v14, v0, v8, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v6)); v14 = U(r0); }
	// 29: v_mov_b32_e32 v33, 1.0
	if (ex) { v33 = 0x3f800000u; }
	// 30: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 31: v_mad_f32 v4, v1, v4, v13
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v13); v4 = U(r1); }
	// 32: v_rcp_f32_e32 v13, v10
	if (ex) { v13 = U((1.0 / flush(F(v10)))); }
	// 33: v_mad_f32 v5, v1, v5, v14
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v14); v5 = U(r1); }
	// 34: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	m106 = ex; // 35: s_mov_b64 vcc, exec
	// 36: image_sample v14, v[4:5], s[4:11], s[12:15] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v4), F(v5))); if (ex) { v14 = U(r[1]); } }
	// 38: v_mad_f32 v14, 2.0, s3, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 39: v_add_f32_e32 v14, -1.0, v14
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v14)); v14 = U(r0); }
	// 40: v_mul_f32_sdwa v11, v11, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 41: v_add_f32_e32 v11, s2, v11
	if (ex) { float r0 = esc_fadd(F(s2), F(v11)); v11 = U(r0); }
	// 42: v_add_f32_sdwa v11, -1.0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 43: v_mul_f32_e32 v11, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v11 = U(r0); }
	ex = ex && (F(s22) < F(v11)); // 44: v_cmpx_lt_f32_e32 s22, v11
	// 46: s_load_dwordx4 s[4:7], s[16:17], 0x70
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	// 48: v_mov_b32_e32 v33, s4
	if (ex) { v33 = s4; }
	// 49: v_mov_b32_e32 v8, s5
	if (ex) { v8 = s5; }
	// 50: v_mov_b32_e32 v10, s6
	if (ex) { v10 = s6; }
	ex = m106; // 51: s_mov_b64 exec, vcc
	// 52: s_load_dword vcc_lo, s[16:17], 0xfc
	s106 = ubo(7);
	// 54: v_rcp_f32_e32 v13, vcc_lo
	if (ex) { v13 = U((1.0 / flush(F(s106)))); }
	if (ex) v15 = imov(3, 0, 2); // 55: v_interp_mov_f32_e32 v15, p0, attr3.x
	if (ex) v16 = imov(3, 0, 0); // 56: v_interp_mov_f32_e32 v16, p10, attr3.x
	// 57: s_load_dwordx2 vcc, s[16:17], 0x110
	s106 = ubo(8);
	s107 = ubo(9);
	// 58: v_fma_mix_f32 v12, 1.0, v12, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v6 >> 16u)))); v12 = U(r0); }
	// 60: v_mul_f32_sdwa v13, vcc_lo, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v13)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	if (ex) v14 = imov(3, 0, 1); // 61: v_interp_mov_f32_e32 v14, p20, attr3.x
	// 62: v_fma_mix_f32 v18, 1.0, v16, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v15))); v18 = U(r0); }
	// 63: v_fma_mix_f32 v16, 1.0, v16, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v15 >> 16u)))); v16 = U(r0); }
	// 64: v_fma_mix_f32 v35, v0, v12, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v6 >> 16u))); v35 = U(r0); }
	// 65: v_mul_f32_e32 v13, vcc_hi, v13
	if (ex) { float r0 = esc_fmul(F(s107), F(v13)); v13 = U(r0); }
	// 66: v_fma_mix_f32 v7, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v7 = U(r0); }
	// 67: v_fma_mix_f32 v18, v0, v18, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v15)); v18 = U(r0); }
	// 68: v_fma_mix_f32 v17, 1.0, v14, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v15))); v17 = U(r0); }
	// 69: v_fma_mix_f32 v16, v0, v16, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v15 >> 16u))); v16 = U(r0); }
	// 70: v_fma_mix_f32 v14, 1.0, v14, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v15 >> 16u)))); v14 = U(r0); }
	m106 = ex && (F(s22) < F(v13)); // 71: v_cmp_lt_f32_e32 vcc, s22, v13
	if (ex) v12 = imov(3, 2, 2); // 72: v_interp_mov_f32_e32 v12, p0, attr3.z
	// 73: v_mad_f32 v17, v1, v17, v18
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v18); v17 = U(r1); }
	if (ex) v15 = imov(3, 2, 0); // 74: v_interp_mov_f32_e32 v15, p10, attr3.z
	// 75: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 76: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 77: v_mac_f32_e32 v35, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 78: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 79: v_mac_f32_e32 v16, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v14 = imov(3, 2, 1); // 80: v_interp_mov_f32_e32 v14, p20, attr3.z
	s23 = 0x3f800000u; // 81: s_mov_b32 s23, 1.0
	bool c82 = subgroupAny(m106); // 83: s_cbranch_vccz 180 (por carril: de la ola, como el emulador)
	if (c82) {
		// 84: v_fma_mix_f32 v6, 1.0, v22, -v20 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v20))); v6 = U(r0); }
		// 86: s_load_dword s8, s[20:21], 0x300
		s8 = ubo(10);
		// 87: s_load_dwordx2 vcc, s[16:17], 0x100
		s106 = ubo(11);
		s107 = ubo(12);
		// 89: v_mad_f32 v7, s8, vcc_hi, v5
		if (ex) { precise float r0 = F(s8) * F(s107); precise float r1 = r0 + F(v5); v7 = U(r1); }
		if (ex) v23 = imov(3, 1, 0); // 91: v_interp_mov_f32_e32 v23, p10, attr3.y
		if (ex) v22 = imov(3, 1, 1); // 92: v_interp_mov_f32_e32 v22, p20, attr3.y
		// 93: v_fma_mix_f32 v29, 1.0, v14, -v12 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v29 = U(r0); }
		if (ex) v26 = imov(2, 0, 2); // 94: v_interp_mov_f32_e32 v26, p0, attr2.x
		if (ex) v24 = imov(1, 1, 2); // 95: v_interp_mov_f32_e32 v24, p0, attr1.y
		if (ex) v25 = imov(1, 1, 1); // 96: v_interp_mov_f32_e32 v25, p20, attr1.y
		// 97: v_fma_mix_f32 v19, 1.0, v21, -v20 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v20))); v19 = U(r0); }
		// 98: v_fma_mix_f32 v21, 1.0, v15, -v12 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v12))); v21 = U(r0); }
		// 99: v_cvt_f32_i32_e32 v26, v26
		if (ex) { v26 = U(float(int(v26))); }
		// 100: v_fma_mix_f32 v9, v0, v6, v20 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v20)); v9 = U(r0); }
		// 101: v_mad_f32 v6, s8, vcc_lo, v4
		if (ex) { precise float r0 = F(s8) * F(s106); precise float r1 = r0 + F(v4); v6 = U(r1); }
		if (ex) v20 = imov(3, 1, 2); // 102: v_interp_mov_f32_e32 v20, p0, attr3.y
		// 103: v_fma_mix_f32 v21, v0, v21, v12 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v12)); v21 = U(r0); }
		// 104: s_load_dwordx2 vcc, s[16:17], 0xe0
		s106 = ubo(13);
		s107 = ubo(14);
		// 105: v_fma_mix_f32 v31, 1.0, v25, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v24))); v31 = U(r0); }
		// 107: image_sample v[6:7], v[6:7], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 108: v_fma_mix_f32 v28, 1.0, v23, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v20 >> 16u)))); v28 = U(r0); }
		// 109: v_fma_mix_f32 v27, 1.0, v22, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v20 >> 16u)))); v27 = U(r0); }
		// 110: v_mac_f32_e32 v21, v29, v1
		if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
		// 111: v_fma_mix_f32 v23, 1.0, v23, -v20 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v20))); v23 = U(r0); }
		// 112: v_fma_mix_f32 v22, 1.0, v22, -v20 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v20))); v22 = U(r0); }
		// 113: v_fma_mix_f32 v34, v0, v28, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v20 >> 16u))); v34 = U(r0); }
		// 114: v_fma_mix_f32 v32, 1.0, v25, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v24 >> 16u)))); v32 = U(r0); }
		// 115: v_mul_f32_e32 v29, v17, v21
		if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v29 = U(r0); }
		// 116: v_mac_f32_e32 v9, v19, v1
		if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 117: v_fma_mix_f32 v19, v0, v23, v20 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v20)); v19 = U(r0); }
		// 118: v_mac_f32_e32 v34, v27, v1
		if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
		if (ex) v23 = imov(1, 1, 0); // 119: v_interp_mov_f32_e32 v23, p10, attr1.y
		// 120: s_load_dwordx2 s[10:11], s[16:17], 0xd0
		s10 = ubo(15);
		s11 = ubo(16);
		// 121: s_load_dwordx4 s[24:27], s[16:17], 0xc0
		s24 = ubo(17);
		s25 = ubo(18);
		s26 = ubo(19);
		// 122: v_mac_f32_e32 v19, v22, v1
		if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 123: v_mac_f32_e64 v29, -v16, v34
		if (ex) { precise float r0 = (-F(v16)) * F(v34); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 124: v_fma_mix_f32 v30, 1.0, v23, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v24))); v30 = U(r0); }
		// 125: v_fma_mix_f32 v27, 1.0, v23, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v24 >> 16u)))); v27 = U(r0); }
		// 126: v_mul_f32_e32 v20, v35, v34
		if (ex) { float r0 = esc_fmul(F(v35), F(v34)); v20 = U(r0); }
		// 127: v_mul_f32_e32 v22, v16, v19
		if (ex) { float r0 = esc_fmul(F(v16), F(v19)); v22 = U(r0); }
		// 128: v_mul_f32_e32 v25, v26, v29
		if (ex) { float r0 = esc_fmul(F(v26), F(v29)); v25 = U(r0); }
		// 129: v_fma_mix_f32 v28, v0, v30, v24 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v24)); v28 = U(r0); }
		// 130: v_fma_mix_f32 v27, v0, v27, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v24 >> 16u))); v27 = U(r0); }
		// 131: v_mac_f32_e64 v20, -v17, v19
		if (ex) { precise float r0 = (-F(v17)) * F(v19); precise float r1 = r0 + F(v20); v20 = U(r1); }
		// 132: v_mac_f32_e64 v22, -v35, v21
		if (ex) { precise float r0 = (-F(v35)) * F(v21); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 133: s_load_dword s23, s[16:17], 0xf0
		s23 = ubo(20);
		// 134: v_mac_f32_e32 v28, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
		// 135: v_mac_f32_e32 v27, v32, v1
		if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 136: v_mul_f32_e32 v23, v26, v20
		if (ex) { float r0 = esc_fmul(F(v26), F(v20)); v23 = U(r0); }
		// 137: v_mul_f32_e32 v24, v26, v22
		if (ex) { float r0 = esc_fmul(F(v26), F(v22)); v24 = U(r0); }
		// 139: v_mad_f32 v6, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 140: v_mad_f32 v26, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
		// 141: v_mul_f32_e32 v29, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v29 = U(r0); }
		// 142: v_mul_f32_e32 v6, vcc_lo, v6
		if (ex) { float r0 = esc_fmul(F(s106), F(v6)); v6 = U(r0); }
		// 143: v_mul_f32_e32 v7, vcc_lo, v26
		if (ex) { float r0 = esc_fmul(F(s106), F(v26)); v7 = U(r0); }
		// 144: v_mac_f32_e32 v29, v26, v26
		if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 145: v_mul_f32_e32 v26, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v26 = U(r0); }
		// 146: v_sub_f32_e32 v29, 1.0, v29
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v29)); v29 = U(r0); }
		// 147: v_mac_f32_e32 v26, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 148: v_max_f32_e32 v29, 0, v29
		if (ex) { v29 = U(fmax_e(F(0x00000000u), F(v29))); }
		// 149: v_sqrt_f32_e32 v29, v29
		if (ex) { v29 = U(sqrt(flush(F(v29)))); }
		// 150: v_add_f32_e32 v29, 0x358637bd, v29
		if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v29)); v29 = U(r0); }
		// 151: v_mac_f32_e32 v26, v29, v29
		if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 152: v_rsq_f32_e32 v26, v26
		if (ex) { v26 = U(inversesqrt(flush(F(v26)))); }
		// 153: v_mad_f32 v30, v29, v26, -1.0
		if (ex) { precise float r0 = F(v29) * F(v26); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
		// 154: v_mul_f32_e32 v29, vcc_hi, v26
		if (ex) { float r0 = esc_fmul(F(s107), F(v26)); v29 = U(r0); }
		// 155: v_mad_f32 v26, vcc_hi, v30, 1.0
		if (ex) { precise float r0 = F(s107) * F(v30); precise float r1 = r0 + F(0x3f800000u); v26 = U(r1); }
		// 156: s_load_dwordx2 vcc, s[20:21], 0x2d0
		s106 = ubo(21);
		s107 = ubo(22);
		// 158: v_add_f32_e32 v18, vcc_lo, v28
		if (ex) { float r0 = esc_fadd(F(s106), F(v28)); v18 = U(r0); }
		// 159: v_add_f32_e32 v20, vcc_hi, v27
		if (ex) { float r0 = esc_fadd(F(s107), F(v27)); v20 = U(r0); }
		// 160: v_mul_f32_e32 v28, v29, v7
		if (ex) { float r0 = esc_fmul(F(v29), F(v7)); v28 = U(r0); }
		// 161: v_mul_f32_e32 v29, v29, v6
		if (ex) { float r0 = esc_fmul(F(v29), F(v6)); v29 = U(r0); }
		// 162: v_sub_f32_e32 v18, vcc_lo, v18
		if (ex) { float r0 = esc_fsub(F(s106), F(v18)); v18 = U(r0); }
		// 163: s_load_dword vcc_lo, s[20:21], 0x2d8
		s106 = ubo(23);
		// 164: v_sub_f32_e32 v7, vcc_hi, v20
		if (ex) { float r0 = esc_fsub(F(s107), F(v20)); v7 = U(r0); }
		// 166: v_add_f32_e32 v31, vcc_lo, v9
		if (ex) { float r0 = esc_fadd(F(s106), F(v9)); v31 = U(r0); }
		// 167: v_mul_f32_e32 v22, v19, v29
		if (ex) { float r0 = esc_fmul(F(v19), F(v29)); v22 = U(r0); }
		// 168: v_mul_f32_e32 v9, v18, v18
		if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v9 = U(r0); }
		// 169: v_mul_f32_e32 v27, v34, v29
		if (ex) { float r0 = esc_fmul(F(v34), F(v29)); v27 = U(r0); }
		// 170: v_mul_f32_e32 v21, v21, v29
		if (ex) { float r0 = esc_fmul(F(v21), F(v29)); v21 = U(r0); }
		// 171: v_sub_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v31 = U(r0); }
		// 172: v_mac_f32_e32 v22, v28, v25
		if (ex) { precise float r0 = F(v28) * F(v25); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 173: v_mac_f32_e32 v9, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 174: v_mac_f32_e32 v27, v28, v24
		if (ex) { precise float r0 = F(v28) * F(v24); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 175: v_mad_f32 v30, v23, v28, v21
		if (ex) { precise float r0 = F(v23) * F(v28); precise float r1 = r0 + F(v21); v30 = U(r1); }
		// 176: s_load_dword vcc_lo, s[16:17], 0xd8
		s106 = ubo(24);
		// 177: v_mac_f32_e32 v22, v26, v35
		if (ex) { precise float r0 = F(v26) * F(v35); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 178: v_mac_f32_e32 v9, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 180: v_sub_f32_sdwa v32, vcc_lo, s11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s11)); v32 = U(r0); }
		// 181: v_mac_f32_e32 v30, v26, v16
		if (ex) { precise float r0 = F(v26) * F(v16); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 182: v_mad_f32 v26, v17, v26, v27
		if (ex) { precise float r0 = F(v17) * F(v26); precise float r1 = r0 + F(v27); v26 = U(r1); }
		// 183: v_mul_f32_e32 v24, v22, v22
		if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v24 = U(r0); }
		// 184: v_rsq_f32_e32 v27, v9
		if (ex) { v27 = U(inversesqrt(flush(F(v9)))); }
		// 185: v_rcp_f32_e32 v32, v32
		if (ex) { v32 = U((1.0 / flush(F(v32)))); }
		// 186: s_load_dword vcc_lo, s[20:21], 0x970
		s106 = ubo(25);
		// 188: v_mul_f32_sdwa v19, vcc_lo, s24 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s24)); v19 = U(r0); }
		// 189: v_mac_f32_e32 v24, v26, v26
		if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v24); v24 = U(r1); }
		// 190: v_mul_f32_e32 v29, v27, v18
		if (ex) { float r0 = esc_fmul(F(v27), F(v18)); v29 = U(r0); }
		// 191: v_mul_f32_e32 v7, v27, v7
		if (ex) { float r0 = esc_fmul(F(v27), F(v7)); v7 = U(r0); }
		// 192: v_mul_f32_e32 v6, v27, v31
		if (ex) { float r0 = esc_fmul(F(v27), F(v31)); v6 = U(r0); }
		// 193: v_mul_f32_sdwa v21, vcc_lo, s25 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s25)); v21 = U(r0); }
		// 194: v_mac_f32_e32 v24, v30, v30
		if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v24); v24 = U(r1); }
		// 195: v_mul_f32_e32 v9, v22, v29
		if (ex) { float r0 = esc_fmul(F(v22), F(v29)); v9 = U(r0); }
		// 196: v_mul_f32_sdwa v20, vcc_lo, s26 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s26)); v20 = U(r0); }
		// 197: v_rsq_f32_e32 v22, v24
		if (ex) { v22 = U(inversesqrt(flush(F(v24)))); }
		// 198: v_mac_f32_e32 v9, v7, v26
		if (ex) { precise float r0 = F(v7) * F(v26); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 199: v_mac_f32_e32 v9, v6, v30
		if (ex) { precise float r0 = F(v6) * F(v30); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 200: v_mul_f32_e32 v6, v22, v9
		if (ex) { float r0 = esc_fmul(F(v22), F(v9)); v6 = U(r0); }
		// 201: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 202: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 203: v_mul_f32_e32 v6, s10, v6
		if (ex) { float r0 = esc_fmul(F(s10), F(v6)); v6 = U(r0); }
		// 204: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 205: v_add_f32_sdwa v6, -s11, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s11)), (-F(v6))); v6 = U(r0); }
		// 206: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 207: v_mul_f32_sdwa v7, v32, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 208: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 209: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 210: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 211: v_mul_f32_e32 v19, v19, v6
		if (ex) { float r0 = esc_fmul(F(v19), F(v6)); v19 = U(r0); }
		// 212: v_mul_f32_e32 v7, v21, v6
		if (ex) { float r0 = esc_fmul(F(v21), F(v6)); v7 = U(r0); }
		// 213: v_mul_f32_e32 v6, v20, v6
		if (ex) { float r0 = esc_fmul(F(v20), F(v6)); v6 = U(r0); }
	}
	// 214: v_mul_f32_e32 v20, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v20 = U(r0); }
	m0 = ex; // 215: s_mov_b64 s[0:1], exec
	// 216: v_mac_f32_e32 v20, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 217: v_mac_f32_e32 v20, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 218: v_rsq_f32_e32 v23, v20
	if (ex) { v23 = U(inversesqrt(flush(F(v20)))); }
	// 219: v_mul_f32_e32 v21, v23, v35
	if (ex) { float r0 = esc_fmul(F(v23), F(v35)); v21 = U(r0); }
	// 220: v_mul_f32_e32 v22, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v22 = U(r0); }
	// 221: v_mul_f32_e32 v20, v23, v17
	if (ex) { float r0 = esc_fmul(F(v23), F(v17)); v20 = U(r0); }
	// 222: v_mad_f32 v9, |v23|, |v17|, |v21|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v17)); precise float r1 = r0 + abs(F(v21)); v9 = U(r1); }
	// 223: v_mac_f32_e64 v9, |v16|, |v23|
	if (ex) { precise float r0 = abs(F(v16)) * abs(F(v23)); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 224: v_rcp_f32_e32 v24, v9
	if (ex) { v24 = U((1.0 / flush(F(v9)))); }
	// 225: v_mul_f32_e32 v22, v24, v22
	if (ex) { float r0 = esc_fmul(F(v24), F(v22)); v22 = U(r0); }
	// 226: v_mul_f32_e32 v23, v24, v21
	if (ex) { float r0 = esc_fmul(F(v24), F(v21)); v23 = U(r0); }
	// 227: v_mul_f32_e32 v21, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v21 = U(r0); }
	// 228: v_mov_b32_e32 v20, v23
	if (ex) { v20 = v23; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 229: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v23)); // 231: v_cmp_le_f32_e32 vcc, 0, v23
	// 232: v_add_f32_sdwa v20, -1.0, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v21))); v20 = U(r0); }
	// 233: v_add_f32_sdwa v22, -1.0, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v23))); v22 = U(r0); }
	// 234: v_cndmask_b32_sdwa v20, v20, -v20, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? U((-F(v20))) : v20); }
	m106 = ex && (F(0x00000000u) <= F(v21)); // 235: v_cmp_le_f32_e32 vcc, 0, v21
	// 236: v_cndmask_b32_sdwa v21, v22, -v22, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v22))) : v22); }
	ex = m0; // 237: s_mov_b64 exec, s[0:1]
	// 238: v_add_f32_sdwa v22, |v35|, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v35)), abs(F(v17))); v22 = U(r0); }
	// 239: v_add_f32_sdwa v22, v22, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v22), abs(F(v16))); v22 = U(r0); }
	// 240: v_rcp_f32_e32 v23, v22
	if (ex) { v23 = U((1.0 / flush(F(v22)))); }
	// 241: v_mul_f32_e32 v18, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v18 = U(r0); }
	// 242: v_mul_f32_e32 v22, v23, v35
	if (ex) { float r0 = esc_fmul(F(v23), F(v35)); v22 = U(r0); }
	// 243: v_mul_f32_e32 v17, v23, v17
	if (ex) { float r0 = esc_fmul(F(v23), F(v17)); v17 = U(r0); }
	// 244: v_mov_b32_e32 v16, v22
	if (ex) { v16 = v22; }
	ex = ex && !(F(v18) >= F(0x00000000u)); // 245: v_cmpx_nge_f32_sdwa v18, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v22)); // 247: v_cmp_le_f32_e32 vcc, 0, v22
	// 248: v_add_f32_sdwa v16, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v16 = U(r0); }
	// 249: v_add_f32_sdwa v18, -1.0, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v22))); v18 = U(r0); }
	// 250: v_cndmask_b32_sdwa v16, v16, -v16, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v16))) : v16); }
	m106 = ex && (F(0x00000000u) <= F(v17)); // 251: v_cmp_le_f32_e32 vcc, 0, v17
	// 252: v_cndmask_b32_sdwa v17, v18, -v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v18))) : v18); }
	ex = m0; // 253: s_mov_b64 exec, s[0:1]
	// 255: v_fma_f32 v18, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 256: v_fma_mix_f32 v17, 1.0, v15, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v12 >> 16u)))); v17 = U(r0); }
	// 257: v_fma_mix_f32 v15, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v15 = U(r0); }
	m106 = ex && !(F(v13) <= F(s22)); // 258: v_cmp_nle_f32_sdwa vcc, v13, s22 src0_sel:DWORD src1_sel:DWORD
	// 259: v_fma_f32 v14, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 260: v_mad_f32 v16, 0x437f0000, v18, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 261: v_fma_f32 v18, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 262: v_fma_mix_f32 v21, v0, v17, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v12 >> 16u))); v21 = U(r0); }
	// 263: v_cndmask_b32_e32 v13, 0, v13, vcc
	if (ex) { v13 = (m106 ? v13 : 0x00000000u); }
	m106 = ex && !(F(v11) <= F(s22)); // 264: v_cmp_nle_f32_sdwa vcc, v11, s22 src0_sel:DWORD src1_sel:DWORD
	// 265: v_cvt_u32_f32_sdwa v16, v16 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v16 = (v16 & 0xff00ffffu) | ((cvt_u32(F(v16)) & 0xffu) << 16u); }
	// 266: v_mad_f32 v17, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 267: v_mac_f32_e64 v21, v15, v1 clamp
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v21); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
	// 268: v_interp_p1_f32_e32 v15, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 269: v_mul_f32_e32 v7, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v7 = U(r0); }
	// 270: v_mad_f32 v14, 0x437f0000, v14, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 271: v_cvt_u32_f32_e32 v17, v17
	if (ex) { v17 = cvt_u32(F(v17)); }
	// 272: v_mad_f32 v21, 0x41700000, v21, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	if (ex) v15 = iattr(0, 2); // 273: v_interp_p2_f32_e32 v15, v1, attr0.z
	// 274: s_load_dwordx4 s[8:11], s[16:17], 0x50
	s8 = ubo(26);
	s9 = ubo(27);
	s10 = ubo(28);
	// 275: v_fma_f32 v18, 0.5, v20, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v20), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 276: v_and_b32_e32 v20, 0xfff, v17
	if (ex) { v20 = (0x00000fffu & v17); }
	// 277: v_interp_p1_f32_e32 v17, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 278: v_rcp_f32_e32 v15, v15
	if (ex) { v15 = U((1.0 / flush(F(v15)))); }
	// 279: v_cvt_u32_f32_e32 v21, v21
	if (ex) { v21 = cvt_u32(F(v21)); }
	// 280: v_lshlrev_b32_sdwa v12, 8, v16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v12 = (((v16 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 281: v_mul_f32_e32 v16, v19, v13
	if (ex) { float r0 = esc_fmul(F(v19), F(v13)); v16 = U(r0); }
	if (ex) v17 = iattr(0, 1); // 282: v_interp_p2_f32_e32 v17, v1, attr0.y
	// 283: v_mad_f32 v19, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 284: v_interp_p1_f32_e32 v18, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 285: v_cndmask_b32_e32 v0, 0, v11, vcc
	if (ex) { v0 = (m106 ? v11 : 0x00000000u); }
	// 287: s_load_dwordx2 vcc, s[20:21], 0x2a8
	s106 = ubo(29);
	s107 = ubo(30);
	// 288: v_mul_f32_e32 v17, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v17 = U(r0); }
	s20 = 0x3f4ccccdu; // 289: s_mov_b32 s20, 0x3f4ccccd
	if (ex) v18 = iattr(0, 0); // 290: v_interp_p2_f32_e32 v18, v1, attr0.x
	// 291: v_cvt_u32_f32_e32 v22, v14
	if (ex) { v22 = cvt_u32(F(v14)); }
	// 292: v_lshl_or_b32 v14, v21, 4, 0x8001
	if (ex) { v14 = ((v21 << (0x00000004u & 31u)) | 0x00008001u); }
	// 293: v_lshlrev_b32_e32 v20, 12, v20
	if (ex) { v20 = (v20 << (0x0000000cu & 31u)); }
	// 294: v_cvt_u32_f32_e32 v19, v19
	if (ex) { v19 = cvt_u32(F(v19)); }
	// 295: v_mul_f32_e32 v15, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v15 = U(r0); }
	// 296: v_mul_f32_e32 v18, v6, v13
	if (ex) { float r0 = esc_fmul(F(v6), F(v13)); v18 = U(r0); }
	// 297: image_sample v[4:6], v[4:5], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 298: v_and_or_b32 v12, 0xff, v22, v12
	if (ex) { v12 = ((0x000000ffu & v22) | v12); }
	// 299: v_mul_f32_e32 v1, 0x3a83126f, v16
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v16)); v1 = U(r0); }
	// 300: v_add_f32_sdwa v16, -1.0, s23 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s23)); v16 = U(r0); }
	// 301: v_and_or_b32 v11, 0xfff, v19, v20
	if (ex) { v11 = ((0x00000fffu & v19) | v20); }
	// 302: v_mad_f32 v20, -0.5, v17, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 303: v_mad_f32 v19, 0.5, v15, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 304: v_mul_f32_e32 v15, 0x3a83126f, v18
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v18)); v15 = U(r0); }
	// 305: v_mad_f32 v13, v13, v16, 1.0
	if (ex) { precise float r0 = F(v13) * F(v16); precise float r1 = r0 + F(0x3f800000u); v13 = U(r1); }
	// 306: v_mul_f32_e32 v16, 0x3a83126f, v7
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v7)); v16 = U(r0); }
	// 308: v_mad_f32 v20, v3, vcc_hi, -v20
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	s107 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 309: s_bfm_b32 vcc_hi, 4, 20
	// 310: v_mad_f32 v19, vcc_lo, v2, -v19
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 311: s_load_dword vcc_lo, s[16:17], 0x20
	s106 = ubo(31);
	// 313: v_mul_f32_sdwa v17, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v17 = U(r0); }
	// 314: v_mul_f32_e32 v3, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v3 = U(r0); }
	// 315: s_load_dword vcc_lo, s[16:17], 0x60
	s106 = ubo(32);
	// 316: v_and_or_b32 v13, 0xff0080f1, v14, vcc_hi
	if (ex) { v13 = ((0xff0080f1u & v14) | s107); }
	// 317: v_cvt_pkrtz_f16_f32_e32 v1, v1, v16
	if (ex) { v1 = pkrtz(F(v1), F(v16)); }
	// 318: v_med3_f32 v16, 1.0, v17, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v17), F(0x00000000u)), 0.0, 1.0); v16 = U(cl); }
	// 319: v_cvt_pk_u8_f32 v2, v3, 3, 0
	if (ex) { v2 = cvt_pk_u8(F(v3), 0x00000003u, 0x00000000u); }
	// 320: v_cvt_pkrtz_f16_f32_e64 v3, v15, 0
	if (ex) { v3 = pkrtz(F(v15), F(0x00000000u)); }
	// 322: v_sub_f32_sdwa v15, s20, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s20), F(s106)); v15 = U(r0); }
	// 323: v_cvt_pkrtz_f16_f32_e32 v7, v19, v20
	if (ex) { v7 = pkrtz(F(v19), F(v20)); }
	// 324: v_mad_f32 v14, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 325: v_cvt_pk_u8_f32 v13, 0, 3, v13
	if (ex) { v13 = cvt_pk_u8(F(0x00000000u), 0x00000003u, v13); }
	// 326: v_mad_f32 v15, v0, v15, vcc_lo clamp
	if (ex) { precise float r0 = F(v0) * F(v15); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
	// 327: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 328: v_mul_f32_e32 v15, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v15 = U(r0); }
	// 329: v_lshl_or_b32 v12, v14, 16, v12
	if (ex) { v12 = ((v14 << (0x00000010u & 31u)) | v12); }
	// 331: v_mul_f32_e32 v14, s10, v6
	if (ex) { float r0 = esc_fmul(F(s10), F(v6)); v14 = U(r0); }
	// 332: v_mac_f32_e64 v10, s10, -v6
	if (ex) { precise float r0 = F(s10) * (-F(v6)); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 333: v_mul_f32_e32 v9, s9, v5
	if (ex) { float r0 = esc_fmul(F(s9), F(v5)); v9 = U(r0); }
	// 334: v_mul_f32_e32 v6, s8, v4
	if (ex) { float r0 = esc_fmul(F(s8), F(v4)); v6 = U(r0); }
	// 335: v_mac_f32_e64 v8, s9, -v5
	if (ex) { precise float r0 = F(s9) * (-F(v5)); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 336: v_mac_f32_e64 v33, -s8, v4
	if (ex) { precise float r0 = (-F(s8)) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 337: v_mac_f32_e32 v14, v10, v0
	if (ex) { precise float r0 = F(v10) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 338: v_and_b32_e32 v12, 0xf0ffffff, v12
	if (ex) { v12 = (0xf0ffffffu & v12); }
	// 339: v_cvt_pk_u8_f32 v11, v15, 3, v11
	if (ex) { v11 = cvt_pk_u8(F(v15), 0x00000003u, v11); }
	// 340: v_mac_f32_e32 v9, v8, v0
	if (ex) { precise float r0 = F(v8) * F(v0); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 341: v_mac_f32_e32 v6, v33, v0
	if (ex) { precise float r0 = F(v33) * F(v0); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 342: v_log_f32_sdwa v5, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v14))))); }
	// 343: v_log_f32_sdwa v0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v0 = U(log2(flush(abs(F(v9))))); }
	// 344: v_log_f32_sdwa v6, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v6))))); }
	// 345: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 346: v_mul_f32_e32 v0, 0x3ee8ba2e, v0
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v0)); v0 = U(r0); }
	// 347: v_mul_f32_e32 v6, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v6 = U(r0); }
	// 348: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 349: v_exp_f32_e32 v8, v6
	if (ex) { v8 = U(exp2(flush(F(v6)))); }
	// 350: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 351: v_exp_f32_e32 v6, v0
	if (ex) { v6 = U(exp2(flush(F(v0)))); }
	// 352: v_mul_f32_e32 v0, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v0 = U(r0); }
	// 353: v_cvt_pk_u8_f32 v2, v5, 2, v2
	if (ex) { v2 = cvt_pk_u8(F(v5), 0x00000002u, v2); }
	// 354: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 355: v_cvt_pk_u8_f32 v2, v6, 1, v2
	if (ex) { v2 = cvt_pk_u8(F(v6), 0x00000001u, v2); }
	// 356: v_cvt_pk_u8_f32 v0, v0, 0, v2
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000000u, v2); }
	ex = m18; // 357: s_mov_b64 exec, s[18:19]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 358: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v11, 0u, 0u, 0u); // 359: exp mrt1 v11, off, off, off
	if (ex) mrt2 = uvec4(v13, 0u, 0u, 0u); // 360: exp mrt2 v13, off, off, off
	if (ex) mrt3 = uvec4(v12, 0u, 0u, 0u); // 361: exp mrt3 v12, off, off, off
	if (ex) mrt4 = uvec4(v7, 0u, 0u, 0u); // 362: exp mrt4 v7, v7, off, off compr
	if (ex) mrt5 = uvec4(v1, v3, 0u, 0u); // 363: exp mrt5 v1, v1, v3, v3 done compr
}
