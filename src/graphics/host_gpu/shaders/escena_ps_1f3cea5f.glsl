// GENERADO por tools/rn/escena/gen.py desde 1f3cea5fa3e08920 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	m24 = ex; // 5: s_mov_b64 s[24:25], exec
	ex = esc_exec_vivo(); // 6: s_wqm_b64 exec, exec
	if (ex) v9 = imov(4, 0, 2); // 9: v_interp_mov_f32_e32 v9, p0, attr4.x
	if (ex) v8 = imov(4, 0, 0); // 10: v_interp_mov_f32_e32 v8, p10, attr4.x
	if (ex) v10 = imov(4, 1, 2); // 11: v_interp_mov_f32_e32 v10, p0, attr4.y
	if (ex) v14 = imov(4, 1, 0); // 12: v_interp_mov_f32_e32 v14, p10, attr4.y
	if (ex) v13 = imov(4, 1, 1); // 13: v_interp_mov_f32_e32 v13, p20, attr4.y
	if (ex) v11 = imov(4, 0, 1); // 14: v_interp_mov_f32_e32 v11, p20, attr4.x
	// 15: v_fma_mix_f32 v6, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v6 = U(r0); }
	// 16: v_fma_mix_f32 v15, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v15 = U(r0); }
	// 17: v_fma_mix_f32 v12, 1.0, v14, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v10))); v12 = U(r0); }
	// 18: v_fma_mix_f32 v17, 1.0, v14, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	if (ex) v5 = imov(2, 3, 2); // 19: v_interp_mov_f32_e32 v5, p0, attr2.w
	if (ex) v7 = imov(2, 3, 0); // 20: v_interp_mov_f32_e32 v7, p10, attr2.w
	// 21: v_fma_mix_f32 v15, v0, v15, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v9)); v15 = U(r0); }
	// 22: v_fma_mix_f32 v14, v0, v12, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v10)); v14 = U(r0); }
	// 23: v_fma_mix_f32 v12, v0, v17, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v10 >> 16u))); v12 = U(r0); }
	// 24: v_fma_mix_f32 v17, 1.0, v13, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	// 25: v_fma_mix_f32 v16, 1.0, v11, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 27: v_cmp_ne_u32_e32 vcc, 0, v4
	// 28: v_fma_mix_f32 v18, v0, v6, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v9 >> 16u))); v18 = U(r0); }
	// 29: v_fma_mix_f32 v6, 1.0, v13, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v10))); v6 = U(r0); }
	if (ex) v10 = imov(2, 2, 2); // 30: v_interp_mov_f32_e32 v10, p0, attr2.z
	// 31: v_fma_mix_f32 v13, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v13 = U(r0); }
	// 32: v_mac_f32_e32 v12, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 33: v_fma_mix_f32 v7, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v7 = U(r0); }
	// 34: v_mac_f32_e32 v14, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v6 = imov(2, 3, 1); // 35: v_interp_mov_f32_e32 v6, p20, attr2.w
	// 36: v_fma_mix_f32 v13, v0, v13, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v5)); v13 = U(r0); }
	// 37: v_fma_mix_f32 v9, 1.0, v11, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v9))); v9 = U(r0); }
	if (ex) v11 = imov(2, 2, 0); // 38: v_interp_mov_f32_e32 v11, p10, attr2.z
	// 39: v_fma_mix_f32 v7, v0, v7, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v5 >> 16u))); v7 = U(r0); }
	// 40: v_fma_mix_f32 v8, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v8 = U(r0); }
	// 41: v_fma_mix_f32 v5, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v5 = U(r0); }
	// 42: v_mac_f32_e32 v18, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 43: v_mad_f32 v9, v1, v9, v15
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v15); v9 = U(r1); }
	// 44: v_fma_mix_f32 v15, 1.0, v11, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v10 >> 16u)))); v15 = U(r0); }
	// 45: v_mac_f32_e32 v13, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 46: v_mad_f32 v8, v1, v5, v7
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v7); v8 = U(r1); }
	// 47: v_cndmask_b32_sdwa v18, -v18, v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v18 : U((-F(v18)))); }
	// 48: v_cndmask_b32_sdwa v19, -v14, v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? v14 : U((-F(v14)))); }
	if (ex) v14 = imov(2, 2, 1); // 49: v_interp_mov_f32_e32 v14, p20, attr2.z
	// 50: v_cndmask_b32_sdwa v20, -v12, v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? v12 : U((-F(v12)))); }
	// 51: v_fma_mix_f32 v12, v0, v15, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v10 >> 16u))); v12 = U(r0); }
	// 52: s_load_dword vcc_lo, s[26:27], 0x58
	s106 = ubo(0);
	// 53: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	// 54: v_fma_mix_f32 v16, 1.0, v14, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v10 >> 16u)))); v16 = U(r0); }
	// 56: v_rcp_f32_e32 v15, vcc_lo
	if (ex) { v15 = U((1.0 / flush(F(s106)))); }
	// 57: s_load_dword vcc_lo, s[26:27], 0x68
	s106 = ubo(1);
	// 58: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 59: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 60: v_mac_f32_e32 v12, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 62: v_mul_f32_e32 v21, vcc_lo, v15
	if (ex) { float r0 = esc_fmul(F(s106), F(v15)); v21 = U(r0); }
	s34 = 0x3f4ccccdu; // 64: s_mov_b32 s34, 0x3f4ccccd
	// 65: image_sample v[5:7], v[12:13], s[4:11], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	m106 = ex && (F(0x3d4ccccdu) < F(v21)); // 66: v_cmp_lt_f32_e32 vcc, 0x3d4ccccd, v21
	bool c66 = subgroupAny(m106); // 67: s_cbranch_vccz 91 (por carril: de la ola, como el emulador)
	if (c66) {
		if (ex) v15 = imov(2, 1, 2); // 68: v_interp_mov_f32_e32 v15, p0, attr2.y
		if (ex) v23 = imov(2, 1, 0); // 69: v_interp_mov_f32_e32 v23, p10, attr2.y
		if (ex) v16 = imov(2, 1, 1); // 70: v_interp_mov_f32_e32 v16, p20, attr2.y
		// 71: v_fma_mix_f32 v17, 1.0, v11, -v10 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v10))); v17 = U(r0); }
		// 73: s_load_dwordx2 s[2:3], s[28:29], 0x2d0
		s2 = ubo(2);
		s3 = ubo(3);
		// 74: v_fma_mix_f32 v14, 1.0, v14, -v10 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v10))); v14 = U(r0); }
		// 75: v_fma_mix_f32 v22, 1.0, v23, -v15 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v15))); v22 = U(r0); }
		// 76: v_fma_mix_f32 v11, 1.0, v16, -v15 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v15))); v11 = U(r0); }
		// 77: v_fma_mix_f32 v23, 1.0, v23, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v15 >> 16u)))); v23 = U(r0); }
		// 78: v_fma_mix_f32 v16, 1.0, v16, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v15 >> 16u)))); v16 = U(r0); }
		// 79: v_fma_mix_f32 v10, v0, v17, v10 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v10)); v10 = U(r0); }
		// 80: v_fma_mix_f32 v17, v0, v22, v15 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v15)); v17 = U(r0); }
		// 81: s_load_dword vcc_lo, s[28:29], 0x2d8
		s106 = ubo(4);
		// 82: v_fma_mix_f32 v15, v0, v23, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v15 >> 16u))); v15 = U(r0); }
		// 83: s_load_dwordx8 s[4:11], s[26:27], 0x30
		s4 = ubo(5);
		s5 = ubo(6);
		s6 = ubo(7);
		s8 = ubo(8);
		s9 = ubo(9);
		s10 = ubo(10);
		// 84: v_mac_f32_e32 v10, v14, v1
		if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 85: v_mac_f32_e32 v17, v11, v1
		if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
		s34 = 0x3f800000u; // 86: s_mov_b32 s34, 1.0
		// 87: v_mac_f32_e32 v15, v16, v1
		if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 89: v_add_f32_e32 v10, vcc_lo, v10
		if (ex) { float r0 = esc_fadd(F(s106), F(v10)); v10 = U(r0); }
		// 90: v_add_f32_e32 v11, s2, v17
		if (ex) { float r0 = esc_fadd(F(s2), F(v17)); v11 = U(r0); }
		// 91: v_add_f32_e32 v14, s3, v15
		if (ex) { float r0 = esc_fadd(F(s3), F(v15)); v14 = U(r0); }
		// 92: v_sub_f32_e32 v10, vcc_lo, v10
		if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v10 = U(r0); }
		// 93: v_sub_f32_e32 v11, s2, v11
		if (ex) { float r0 = esc_fsub(F(s2), F(v11)); v11 = U(r0); }
		// 94: v_sub_f32_e32 v14, s3, v14
		if (ex) { float r0 = esc_fsub(F(s3), F(v14)); v14 = U(r0); }
		// 95: v_mul_f32_e32 v15, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v15 = U(r0); }
		// 96: v_mac_f32_e32 v15, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 97: v_mac_f32_e32 v15, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 98: v_rsq_f32_e32 v15, v15
		if (ex) { v15 = U(inversesqrt(flush(F(v15)))); }
		// 99: v_mul_f32_e32 v11, v15, v11
		if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v11 = U(r0); }
		// 100: v_mul_f32_e32 v14, v15, v14
		if (ex) { float r0 = esc_fmul(F(v15), F(v14)); v14 = U(r0); }
		// 101: v_mul_f32_e32 v10, v15, v10
		if (ex) { float r0 = esc_fmul(F(v15), F(v10)); v10 = U(r0); }
		// 102: v_mul_f32_e32 v11, v18, v11
		if (ex) { float r0 = esc_fmul(F(v18), F(v11)); v11 = U(r0); }
		// 103: v_mad_f32 v17, v19, v14, v11
		if (ex) { precise float r0 = F(v19) * F(v14); precise float r1 = r0 + F(v11); v17 = U(r1); }
		// 104: v_mac_f32_e64 v17, v10, v20 clamp
		if (ex) { precise float r0 = F(v10) * F(v20); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
		// 105: v_sub_f32_e32 v14, 1.0, v17
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v17)); v14 = U(r0); }
		// 106: v_fma_f32 v10, 0x3ecccccd, -v17, 0x3ecccccd
		if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v17)), F(0x3ecccccdu)); v10 = U(r0); }
		// 107: v_add_f32_e32 v15, s8, v17
		if (ex) { float r0 = esc_fadd(F(s8), F(v17)); v15 = U(r0); }
		// 108: v_add_f32_e32 v16, s9, v17
		if (ex) { float r0 = esc_fadd(F(s9), F(v17)); v16 = U(r0); }
		// 109: v_add_f32_e32 v24, s10, v17
		if (ex) { float r0 = esc_fadd(F(s10), F(v17)); v24 = U(r0); }
		// 110: v_log_f32_e32 v22, v14
		if (ex) { v22 = U(log2(flush(F(v14)))); }
		// 111: v_mul_f32_e32 v14, v14, v14
		if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v14 = U(r0); }
		// 112: v_mac_f32_e64 v15, -s8, v17 clamp
		if (ex) { precise float r0 = (-F(s8)) * F(v17); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
		// 113: v_mac_f32_e64 v16, -s9, v17 clamp
		if (ex) { precise float r0 = (-F(s9)) * F(v17); precise float r1 = r0 + F(v16); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
		// 114: v_mac_f32_e64 v24, -s10, v17 clamp
		if (ex) { precise float r0 = (-F(s10)) * F(v17); precise float r1 = r0 + F(v24); float cl = clamp(r1, 0.0, 1.0); v24 = U(cl); }
		// 115: v_fmac_f32_e32 v22, 4.0, v22
		if (ex) { precise float r0 = F(0x40800000u) * F(v22); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 116: v_log_f32_e32 v17, v14
		if (ex) { v17 = U(log2(flush(F(v14)))); }
		// 117: v_mul_f32_e32 v11, s4, v15
		if (ex) { float r0 = esc_fmul(F(s4), F(v15)); v11 = U(r0); }
		// 118: v_mul_f32_e32 v14, s5, v16
		if (ex) { float r0 = esc_fmul(F(s5), F(v16)); v14 = U(r0); }
		// 119: v_mul_f32_e32 v15, s6, v24
		if (ex) { float r0 = esc_fmul(F(s6), F(v24)); v15 = U(r0); }
		// 120: v_exp_f32_e32 v22, v22
		if (ex) { v22 = U(exp2(flush(F(v22)))); }
		// 121: v_fmac_f32_e32 v17, 4.0, v17
		if (ex) { precise float r0 = F(0x40800000u) * F(v17); precise float r1 = r0 + F(v17); v17 = U(r1); }
		// 122: v_sub_f32_e32 v10, v10, v22
		if (ex) { float r0 = esc_fsub(F(v10), F(v22)); v10 = U(r0); }
		// 123: v_exp_f32_sdwa v17, v17 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
		if (ex) { float cl = clamp(exp2(flush(F(v17))), 0.0, 1.0); v17 = U(cl); }
		// 124: v_mac_f32_e32 v22, 0.5, v10
		if (ex) { precise float r0 = F(0x3f000000u) * F(v10); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 125: v_mul_f32_e32 v10, 0x3dcccccd, v17
		if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v17)); v10 = U(r0); }
		// 126: v_mad_f32 v11, v11, v22, v10
		if (ex) { precise float r0 = F(v11) * F(v22); precise float r1 = r0 + F(v10); v11 = U(r1); }
		// 127: v_mad_f32 v14, v14, v22, v10
		if (ex) { precise float r0 = F(v14) * F(v22); precise float r1 = r0 + F(v10); v14 = U(r1); }
		// 128: v_mac_f32_e32 v10, v22, v15
		if (ex) { precise float r0 = F(v22) * F(v15); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 130: v_add_f32_sdwa v28, v11, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v11), F(v5)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
		// 131: v_add_f32_sdwa v29, v14, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v14), F(v6)); float cl = clamp(r0, 0.0, 1.0); v29 = U(cl); }
		// 132: v_add_f32_sdwa v38, v10, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v10), F(v7)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	}
	if (ex) v10 = imov(1, 3, 2); // 133: v_interp_mov_f32_e32 v10, p0, attr1.w
	// 136: s_load_dword s12, s[26:27], 0xbc
	s12 = ubo(11);
	// 137: v_mov_b32_e32 v25, 0
	if (ex) { v25 = 0x00000000u; }
	// 140: image_sample v15, v[8:9], s[0:7], s[16:19] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v8), F(v9))); if (ex) { v15 = U(r[0]); } }
	// 142: buffer_load_dwordx3 v[9:11], v10, s[8:11], 0 idxen offset:112
	if (ex) { g_ms = 0; uint ix = v10; v9 = bdw(32, ix, 112u); v10 = bdw(32, ix, 116u); v11 = bdw(32, ix, 120u); }
	// 143: v_rcp_f32_e32 v14, s12
	if (ex) { v14 = U((1.0 / flush(F(s12)))); }
	// 144: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 145: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	// 146: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 147: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 148: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	m32 = ex; // 149: s_mov_b64 s[32:33], exec
	// 151: v_mad_f32 v9, 2.0, v9, v15
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(v15); v9 = U(r1); }
	// 152: v_add_f32_e32 v9, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v9 = U(r0); }
	// 153: v_mul_f32_e32 v41, v14, v9
	if (ex) { float r0 = esc_fmul(F(v14), F(v9)); v41 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v41)); // 154: v_cmpx_lt_f32_e32 0x3d4ccccd, v41
	// 156: s_load_dwordx8 s[0:7], s[26:27], 0x90
	s0 = ubo(12);
	s1 = ubo(13);
	s2 = ubo(14);
	s4 = ubo(15);
	s5 = ubo(16);
	s6 = ubo(17);
	// 158: v_mov_b32_e32 v25, s4
	if (ex) { v25 = s4; }
	// 159: v_mov_b32_e32 v27, s5
	if (ex) { v27 = s5; }
	// 160: v_mov_b32_e32 v26, s6
	if (ex) { v26 = s6; }
	// 161: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 162: v_mov_b32_e32 v34, s1
	if (ex) { v34 = s1; }
	// 163: v_mov_b32_e32 v35, s2
	if (ex) { v35 = s2; }
	ex = m32; // 164: s_mov_b64 exec, s[32:33]
	// 165: s_load_dword vcc_lo, s[26:27], 0x10c
	s106 = ubo(18);
	// 166: v_mac_f32_e32 v15, 2.0, v10
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 168: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 169: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 170: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 171: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 172: v_add_f32_e32 v9, -1.0, v15
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); v9 = U(r0); }
	// 173: v_mov_b32_e32 v30, 1.0
	if (ex) { v30 = 0x3f800000u; }
	// 174: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 175: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 176: v_mul_f32_e32 v40, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v40 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v40)); // 177: v_cmpx_lt_f32_e32 0x3d4ccccd, v40
	// 179: s_load_dwordx8 s[0:7], s[26:27], 0xe0
	s0 = ubo(19);
	s1 = ubo(20);
	s2 = ubo(21);
	s4 = ubo(22);
	s5 = ubo(23);
	s6 = ubo(24);
	// 181: v_mov_b32_e32 v24, s4
	if (ex) { v24 = s4; }
	// 182: v_mov_b32_e32 v23, s5
	if (ex) { v23 = s5; }
	// 183: v_mov_b32_e32 v22, s6
	if (ex) { v22 = s6; }
	// 184: v_mov_b32_e32 v30, s0
	if (ex) { v30 = s0; }
	// 185: v_mov_b32_e32 v31, s1
	if (ex) { v31 = s1; }
	// 186: v_mov_b32_e32 v33, s2
	if (ex) { v33 = s2; }
	ex = m32; // 187: s_mov_b64 exec, s[32:33]
	// 188: s_load_dwordx4 s[20:23], s[26:27], 0x80
	s20 = ubo(25);
	s21 = ubo(26);
	s22 = ubo(27);
	s23 = ubo(28);
	if (ex) v42 = imov(4, 2, 2); // 191: v_interp_mov_f32_e32 v42, p0, attr4.z
	// 193: v_mad_f32 v14, s22, v12, s20
	if (ex) { precise float r0 = F(s22) * F(v12); precise float r1 = r0 + F(s20); v14 = U(r1); }
	// 194: v_mad_f32 v15, s23, v13, s21
	if (ex) { precise float r0 = F(s23) * F(v13); precise float r1 = r0 + F(s21); v15 = U(r1); }
	// 195: image_sample v[8:10], v[12:13], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v12), F(v13))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	if (ex) v37 = imov(4, 2, 0); // 196: v_interp_mov_f32_e32 v37, p10, attr4.z
	if (ex) v44 = imov(4, 2, 1); // 197: v_interp_mov_f32_e32 v44, p20, attr4.z
	if (ex) v36 = imov(4, 3, 2); // 198: v_interp_mov_f32_e32 v36, p0, attr4.w
	// 199: image_sample v[16:17], v[14:15], s[8:15], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	if (ex) v39 = imov(4, 3, 0); // 200: v_interp_mov_f32_e32 v39, p10, attr4.w
	// 201: v_fma_mix_f32 v43, 1.0, v37, -v42 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v42))); v43 = U(r0); }
	// 202: v_fma_mix_f32 v45, 1.0, v44, -v42 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v42))); v45 = U(r0); }
	// 203: v_fma_mix_f32 v46, 1.0, v37, -v42 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v42 >> 16u)))); v46 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 204: v_cmp_ne_u32_e32 vcc, 0, v4
	// 205: v_fma_mix_f32 v47, 1.0, v39, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v36))); v47 = U(r0); }
	// 206: v_fma_mix_f32 v51, v0, v43, v42 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v43), f16tof32(v42)); v51 = U(r0); }
	if (ex) v37 = imov(4, 3, 1); // 207: v_interp_mov_f32_e32 v37, p20, attr4.w
	// 208: v_fma_mix_f32 v43, v0, v46, v42 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v46), f16tof32((v42 >> 16u))); v43 = U(r0); }
	// 209: v_fma_mix_f32 v47, v0, v47, v36 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v47), f16tof32(v36)); v47 = U(r0); }
	// 210: v_mac_f32_e32 v51, v45, v1
	if (ex) { precise float r0 = F(v45) * F(v1); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 211: v_fma_mix_f32 v45, 1.0, v44, -v42 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v42 >> 16u)))); v45 = U(r0); }
	if (ex) v44 = imov(3, 0, 2); // 212: v_interp_mov_f32_e32 v44, p0, attr3.x
	// 213: v_fma_mix_f32 v46, 1.0, v37, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v36))); v46 = U(r0); }
	// 214: v_mac_f32_e32 v43, v45, v1
	if (ex) { precise float r0 = F(v45) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 215: v_sub_nc_u32_e32 v48, 0, v44
	if (ex) { v48 = (0x00000000u - v44); }
	// 216: v_mad_f32 v42, v1, v46, v47
	if (ex) { precise float r0 = F(v1) * F(v46); precise float r1 = r0 + F(v47); v42 = U(r1); }
	// 217: v_mul_f32_e32 v46, v20, v51
	if (ex) { float r0 = esc_fmul(F(v20), F(v51)); v46 = U(r0); }
	// 218: v_mul_f32_e32 v47, v18, v43
	if (ex) { float r0 = esc_fmul(F(v18), F(v43)); v47 = U(r0); }
	// 219: v_cndmask_b32_e32 v44, v48, v44, vcc
	if (ex) { v44 = (m106 ? v44 : v48); }
	// 220: v_mul_f32_e32 v45, v19, v42
	if (ex) { float r0 = esc_fmul(F(v19), F(v42)); v45 = U(r0); }
	// 221: v_mac_f32_e64 v46, -v18, v42
	if (ex) { precise float r0 = (-F(v18)) * F(v42); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 222: v_mac_f32_e64 v47, -v19, v51
	if (ex) { precise float r0 = (-F(v19)) * F(v51); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 223: v_cvt_f32_i32_e32 v48, v44
	if (ex) { v48 = U(float(int(v44))); }
	// 224: v_mac_f32_e64 v45, -v20, v43
	if (ex) { precise float r0 = (-F(v20)) * F(v43); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 225: v_mul_f32_e32 v44, v48, v46
	if (ex) { float r0 = esc_fmul(F(v48), F(v46)); v44 = U(r0); }
	// 226: v_mul_f32_e32 v45, v48, v45
	if (ex) { float r0 = esc_fmul(F(v48), F(v45)); v45 = U(r0); }
	// 227: v_mul_f32_e32 v46, v48, v47
	if (ex) { float r0 = esc_fmul(F(v48), F(v47)); v46 = U(r0); }
	// 229: v_mad_f32 v48, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 230: v_mad_f32 v47, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 232: v_mad_f32 v8, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 233: v_mul_f32_e32 v16, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v16 = U(r0); }
	// 234: v_mad_f32 v9, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 235: v_mul_f32_e32 v4, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v4 = U(r0); }
	// 236: v_mac_f32_e32 v16, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 237: v_mac_f32_e32 v4, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 238: v_sub_f32_e32 v17, 1.0, v16
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v16)); v17 = U(r0); }
	// 239: v_sub_f32_e32 v49, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v49 = U(r0); }
	// 240: v_max_f32_e32 v17, 0, v17
	if (ex) { v17 = U(fmax_e(F(0x00000000u), F(v17))); }
	// 241: v_max_f32_e32 v49, 0, v49
	if (ex) { v49 = U(fmax_e(F(0x00000000u), F(v49))); }
	// 242: v_add_f32_e32 v50, v17, v16
	if (ex) { float r0 = esc_fadd(F(v17), F(v16)); v50 = U(r0); }
	// 243: v_sqrt_f32_e32 v17, v17
	if (ex) { v17 = U(sqrt(flush(F(v17)))); }
	// 244: v_sqrt_f32_e32 v16, v49
	if (ex) { v16 = U(sqrt(flush(F(v49)))); }
	// 245: v_rsq_f32_e32 v49, v50
	if (ex) { v49 = U(inversesqrt(flush(F(v50)))); }
	// 246: v_mul_f32_e32 v48, v49, v48
	if (ex) { float r0 = esc_fmul(F(v49), F(v48)); v48 = U(r0); }
	// 247: v_mul_f32_e32 v17, v49, v17
	if (ex) { float r0 = esc_fmul(F(v49), F(v17)); v17 = U(r0); }
	// 248: v_mul_f32_e32 v49, v49, v47
	if (ex) { float r0 = esc_fmul(F(v49), F(v47)); v49 = U(r0); }
	// 249: v_mul_f32_e32 v4, v48, v16
	if (ex) { float r0 = esc_fmul(F(v48), F(v16)); v4 = U(r0); }
	// 250: v_mul_f32_e32 v48, v49, v16
	if (ex) { float r0 = esc_fmul(F(v49), F(v16)); v48 = U(r0); }
	// 251: v_madak_f32 v16, v16, v17, 0x358637bd
	if (ex) { precise float r0 = F(v16) * F(v17); precise float r1 = r0 + F(0x358637bdu); v16 = U(r1); }
	// 252: v_mac_f32_e32 v4, v8, v17
	if (ex) { precise float r0 = F(v8) * F(v17); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 253: v_mac_f32_e32 v48, v9, v17
	if (ex) { precise float r0 = F(v9) * F(v17); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 254: v_mul_f32_e32 v17, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v17 = U(r0); }
	// 255: v_mac_f32_e32 v17, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 256: v_mac_f32_e32 v17, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 257: v_rsq_f32_e32 v47, v17
	if (ex) { v47 = U(inversesqrt(flush(F(v17)))); }
	// 258: v_mul_f32_e32 v17, v47, v4
	if (ex) { float r0 = esc_fmul(F(v47), F(v4)); v17 = U(r0); }
	// 259: v_mul_f32_e32 v9, v47, v48
	if (ex) { float r0 = esc_fmul(F(v47), F(v48)); v9 = U(r0); }
	// 260: v_mul_f32_e32 v8, v47, v16
	if (ex) { float r0 = esc_fmul(F(v47), F(v16)); v8 = U(r0); }
	// 261: v_mul_f32_e32 v4, v51, v17
	if (ex) { float r0 = esc_fmul(F(v51), F(v17)); v4 = U(r0); }
	// 262: v_mul_f32_e32 v16, v42, v17
	if (ex) { float r0 = esc_fmul(F(v42), F(v17)); v16 = U(r0); }
	// 263: v_mul_f32_e32 v17, v43, v17
	if (ex) { float r0 = esc_fmul(F(v43), F(v17)); v17 = U(r0); }
	// 264: v_mad_f32 v43, v45, v9, v4
	if (ex) { precise float r0 = F(v45) * F(v9); precise float r1 = r0 + F(v4); v43 = U(r1); }
	// 265: v_mad_f32 v4, v46, v9, v16
	if (ex) { precise float r0 = F(v46) * F(v9); precise float r1 = r0 + F(v16); v4 = U(r1); }
	// 266: v_mad_f32 v16, v44, v9, v17
	if (ex) { precise float r0 = F(v44) * F(v9); precise float r1 = r0 + F(v17); v16 = U(r1); }
	// 267: v_mac_f32_e32 v43, v8, v18
	if (ex) { precise float r0 = F(v8) * F(v18); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 268: v_mac_f32_e32 v4, v8, v20
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 269: v_mac_f32_e32 v16, v8, v19
	if (ex) { precise float r0 = F(v8) * F(v19); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 270: v_mul_f32_e32 v8, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v8 = U(r0); }
	// 271: v_mac_f32_e32 v8, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 272: v_mac_f32_e32 v8, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 273: v_rsq_f32_e32 v42, v8
	if (ex) { v42 = U(inversesqrt(flush(F(v8)))); }
	// 274: v_mul_f32_e32 v9, v42, v43
	if (ex) { float r0 = esc_fmul(F(v42), F(v43)); v9 = U(r0); }
	// 275: v_mul_f32_e32 v17, v42, v4
	if (ex) { float r0 = esc_fmul(F(v42), F(v4)); v17 = U(r0); }
	// 276: v_mul_f32_e32 v8, v42, v16
	if (ex) { float r0 = esc_fmul(F(v42), F(v16)); v8 = U(r0); }
	// 277: v_mad_f32 v16, |v42|, |v16|, |v9|
	if (ex) { precise float r0 = abs(F(v42)) * abs(F(v16)); precise float r1 = r0 + abs(F(v9)); v16 = U(r1); }
	// 278: v_mac_f32_e64 v16, |v4|, |v42|
	if (ex) { precise float r0 = abs(F(v4)) * abs(F(v42)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 279: v_rcp_f32_e32 v16, v16
	if (ex) { v16 = U((1.0 / flush(F(v16)))); }
	// 280: v_mul_f32_e32 v4, v16, v17
	if (ex) { float r0 = esc_fmul(F(v16), F(v17)); v4 = U(r0); }
	// 281: v_mul_f32_e32 v9, v16, v9
	if (ex) { float r0 = esc_fmul(F(v16), F(v9)); v9 = U(r0); }
	// 282: v_mul_f32_e32 v43, v16, v8
	if (ex) { float r0 = esc_fmul(F(v16), F(v8)); v43 = U(r0); }
	// 283: v_mov_b32_e32 v42, v9
	if (ex) { v42 = v9; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 284: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 286: v_cmp_le_f32_e32 vcc, 0, v9
	// 287: v_add_f32_sdwa v4, -1.0, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v43))); v4 = U(r0); }
	// 288: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 289: v_cndmask_b32_sdwa v42, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v42 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v43)); // 290: v_cmp_le_f32_e32 vcc, 0, v43
	// 291: v_cndmask_b32_sdwa v43, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v43 = (m106 ? U((-F(v8))) : v8); }
	ex = m32; // 292: s_mov_b64 exec, s[32:33]
	// 293: v_add_f32_sdwa v4, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v4 = U(r0); }
	// 294: v_add_f32_sdwa v4, v4, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v20))); v4 = U(r0); }
	// 295: v_rcp_f32_e32 v9, v4
	if (ex) { v9 = U((1.0 / flush(F(v4)))); }
	// 296: v_mul_f32_e32 v4, v20, v9
	if (ex) { float r0 = esc_fmul(F(v20), F(v9)); v4 = U(r0); }
	// 297: v_mul_f32_e32 v8, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v8 = U(r0); }
	// 298: v_mul_f32_e32 v17, v19, v9
	if (ex) { float r0 = esc_fmul(F(v19), F(v9)); v17 = U(r0); }
	// 299: v_mov_b32_e32 v16, v8
	if (ex) { v16 = v8; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 300: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 302: v_cmp_le_f32_e32 vcc, 0, v8
	// 303: v_add_f32_sdwa v4, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v4 = U(r0); }
	// 304: v_cndmask_b32_sdwa v16, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v17)); // 305: v_cmp_le_f32_e32 vcc, 0, v17
	// 306: v_add_f32_sdwa v4, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v4 = U(r0); }
	// 307: v_cndmask_b32_sdwa v17, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v4))) : v4); }
	ex = m32; // 308: s_mov_b64 exec, s[32:33]
	s20 = 0x3d4ccccdu; // 312: s_mov_b32 s20, 0x3d4ccccd
	// 314: image_sample v[8:9], v[12:13], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v12), F(v13))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); } }
	// 315: image_sample v12, v[14:15], s[8:15], s[16:19] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v12 = U(r[1]); } }
	m22 = ex && !(F(v21) <= F(s20)); // 316: v_cmp_nle_f32_sdwa s[22:23], v21, s20 src0_sel:DWORD src1_sel:DWORD
	// 317: v_max_f32_sdwa v4, 0, v21 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v21)), 0.0, 1.0); v4 = U(cl); }
	// 318: v_sub_f32_e32 v15, v38, v7
	if (ex) { float r0 = esc_fsub(F(v38), F(v7)); v15 = U(r0); }
	// 319: v_sub_f32_e32 v18, v29, v6
	if (ex) { float r0 = esc_fsub(F(v29), F(v6)); v18 = U(r0); }
	m106 = ex && !(F(v41) <= F(s20)); // 320: v_cmp_nle_f32_sdwa vcc, v41, s20 src0_sel:DWORD src1_sel:DWORD
	// 321: v_max_f32_sdwa v13, 0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v41)), 0.0, 1.0); v13 = U(cl); }
	// 322: v_cndmask_b32_e64 v4, 0, v4, s[22:23]
	if (ex) { v4 = (m22 ? v4 : 0x00000000u); }
	// 323: v_sub_f32_e32 v19, v28, v5
	if (ex) { float r0 = esc_fsub(F(v28), F(v5)); v19 = U(r0); }
	m30 = ex && !(F(v40) <= F(s20)); // 324: v_cmp_nle_f32_sdwa s[30:31], v40, s20 src0_sel:DWORD src1_sel:DWORD
	// 325: v_max_f32_sdwa v14, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v14 = U(cl); }
	// 326: v_cndmask_b32_e32 v13, 0, v13, vcc
	if (ex) { v13 = (m106 ? v13 : 0x00000000u); }
	// 327: v_mac_f32_e32 v7, v15, v4
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 328: v_mac_f32_e32 v6, v18, v4
	if (ex) { precise float r0 = F(v18) * F(v4); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 329: v_fma_mix_f32 v18, 1.0, v39, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v36 >> 16u)))); v18 = U(r0); }
	// 330: v_mad_f32 v38, v4, v19, v5
	if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v5); v38 = U(r1); }
	// 331: v_cndmask_b32_e64 v5, 0, v14, s[30:31]
	if (ex) { v5 = (m30 ? v14 : 0x00000000u); }
	// 332: v_sub_f32_e32 v20, v35, v7
	if (ex) { float r0 = esc_fsub(F(v35), F(v7)); v20 = U(r0); }
	// 333: v_sub_f32_e32 v21, v34, v6
	if (ex) { float r0 = esc_fsub(F(v34), F(v6)); v21 = U(r0); }
	// 334: v_fma_mix_f32 v15, v0, v18, v36 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v36 >> 16u))); v15 = U(r0); }
	// 335: v_sub_f32_e32 v14, v32, v38
	if (ex) { float r0 = esc_fsub(F(v32), F(v38)); v14 = U(r0); }
	// 336: s_load_dword vcc_lo, s[26:27], 0x138
	s106 = ubo(29);
	// 337: v_mad_f32 v19, v13, v20, v7
	if (ex) { precise float r0 = F(v13) * F(v20); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 338: v_mad_f32 v20, v13, v21, v6
	if (ex) { precise float r0 = F(v13) * F(v21); precise float r1 = r0 + F(v6); v20 = U(r1); }
	// 339: v_interp_p1_f32_e32 v7, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 340: v_fma_mix_f32 v6, 1.0, v37, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v36 >> 16u)))); v6 = U(r0); }
	// 341: v_mac_f32_e32 v38, v14, v13
	if (ex) { precise float r0 = F(v14) * F(v13); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 342: v_sub_f32_e32 v32, v33, v19
	if (ex) { float r0 = esc_fsub(F(v33), F(v19)); v32 = U(r0); }
	// 343: v_sub_f32_e32 v29, v31, v20
	if (ex) { float r0 = esc_fsub(F(v31), F(v20)); v29 = U(r0); }
	if (ex) v7 = iattr(0, 2); // 344: v_interp_p2_f32_e32 v7, v1, attr0.z
	// 345: v_mac_f32_e64 v15, v6, v1 clamp
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
	// 347: v_rcp_f32_e32 v18, vcc_lo
	if (ex) { v18 = U((1.0 / flush(F(s106)))); }
	// 348: v_mac_f32_e32 v19, v32, v5
	if (ex) { precise float r0 = F(v32) * F(v5); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 349: v_mac_f32_e32 v20, v29, v5
	if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 350: v_fma_f32 v28, 0.5, v43, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v43), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 351: v_sub_f32_e32 v21, v30, v38
	if (ex) { float r0 = esc_fsub(F(v30), F(v38)); v21 = U(r0); }
	// 352: v_mul_f32_e32 v29, v11, v18
	if (ex) { float r0 = esc_fmul(F(v11), F(v18)); v29 = U(r0); }
	// 353: v_log_f32_sdwa v19, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v19))))); }
	// 354: v_log_f32_sdwa v20, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v20 = U(log2(flush(abs(F(v20))))); }
	// 355: v_interp_p1_f32_e32 v11, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 356: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 357: v_mad_f32 v18, 0x457ff000, v28, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v28); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 358: v_mul_f32_e32 v19, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v19 = U(r0); }
	// 359: v_mac_f32_e32 v38, v21, v5
	if (ex) { precise float r0 = F(v21) * F(v5); precise float r1 = r0 + F(v38); v38 = U(r1); }
	m106 = ex && !(F(v29) <= F(s20)); // 360: v_cmp_nle_f32_sdwa vcc, v29, s20 src0_sel:DWORD src1_sel:DWORD
	if (ex) v0 = iattr(0, 0); // 361: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 362: v_max_f32_sdwa v14, 0, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v29)), 0.0, 1.0); v14 = U(cl); }
	// 363: v_mul_f32_e32 v21, v25, v13
	if (ex) { float r0 = esc_fmul(F(v25), F(v13)); v21 = U(r0); }
	// 364: v_mul_f32_e32 v25, v27, v13
	if (ex) { float r0 = esc_fmul(F(v27), F(v13)); v25 = U(r0); }
	// 365: v_fma_f32 v27, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 366: v_mul_f32_e32 v26, v26, v13
	if (ex) { float r0 = esc_fmul(F(v26), F(v13)); v26 = U(r0); }
	if (ex) v11 = iattr(0, 1); // 367: v_interp_p2_f32_e32 v11, v1, attr0.y
	// 368: v_mad_f32 v13, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 369: v_rcp_f32_e32 v15, v7
	if (ex) { v15 = U((1.0 / flush(F(v7)))); }
	// 370: v_cvt_u32_f32_e32 v28, v18
	if (ex) { v28 = cvt_u32(F(v18)); }
	// 372: v_mul_f32_e32 v1, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v1 = U(r0); }
	// 373: v_fma_f32 v6, 0.5, v42, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v42), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 374: v_exp_f32_e32 v17, v19
	if (ex) { v17 = U(exp2(flush(F(v19)))); }
	// 375: v_mul_f32_e32 v19, 0x3ee8ba2e, v20
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v20)); v19 = U(r0); }
	// 376: v_mad_f32 v20, 0x437f0000, v27, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 377: v_mul_f32_e32 v18, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v18 = U(r0); }
	// 378: v_log_f32_sdwa v7, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v38))))); }
	// 379: v_cndmask_b32_e32 v14, 0, v14, vcc
	if (ex) { v14 = (m106 ? v14 : 0x00000000u); }
	// 380: v_mul_f32_e32 v11, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v11 = U(r0); }
	// 381: v_mul_f32_e32 v15, v15, v0
	if (ex) { float r0 = esc_fmul(F(v15), F(v0)); v15 = U(r0); }
	// 382: v_fma_f32 v16, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 383: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 384: v_mad_f32 v0, 0x457ff000, v6, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 385: v_and_b32_e32 v6, 0xfff, v28
	if (ex) { v6 = (0x00000fffu & v28); }
	// 386: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 387: v_mac_f32_e32 v21, v5, v24
	if (ex) { precise float r0 = F(v5) * F(v24); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 388: v_mac_f32_e32 v25, v5, v23
	if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 389: v_mac_f32_e32 v26, v5, v22
	if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 390: v_mul_f32_e32 v5, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v5 = U(r0); }
	// 391: v_cvt_pk_u8_f32 v17, v18, 3, 0
	if (ex) { v17 = cvt_pk_u8(F(v18), 0x00000003u, 0x00000000u); }
	// 392: v_exp_f32_e32 v22, v19
	if (ex) { v22 = U(exp2(flush(F(v19)))); }
	// 393: v_mad_f32 v11, -0.5, v11, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 394: v_mad_f32 v19, 0.5, v15, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 395: v_cvt_u32_f32_sdwa v15, v20 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v15 = (v15 & 0xff00ffffu) | ((cvt_u32(F(v20)) & 0xffu) << 16u); }
	// 396: v_mad_f32 v16, 0x437f0000, v16, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 397: v_lshl_or_b32 v13, v13, 4, 0x8001
	if (ex) { v13 = ((v13 << (0x00000004u & 31u)) | 0x00008001u); }
	// 398: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 399: v_lshlrev_b32_e32 v6, 12, v6
	if (ex) { v6 = (v6 << (0x0000000cu & 31u)); }
	// 400: v_cvt_u32_f32_e32 v0, v0
	if (ex) { v0 = cvt_u32(F(v0)); }
	// 401: v_cvt_pk_u8_f32 v12, v5, 2, v17
	if (ex) { v12 = cvt_pk_u8(F(v5), 0x00000002u, v17); }
	// 402: v_mul_f32_e32 v22, 0x437f0000, v22
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v22)); v22 = U(r0); }
	// 403: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 404: v_mac_f32_e64 v21, v14, -v21
	if (ex) { precise float r0 = F(v14) * (-F(v21)); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 405: v_mac_f32_e64 v25, v14, -v25
	if (ex) { precise float r0 = F(v14) * (-F(v25)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 406: v_mac_f32_e64 v26, v14, -v26
	if (ex) { precise float r0 = F(v14) * (-F(v26)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 407: s_load_dwordx2 vcc, s[28:29], 0x2a8
	s106 = ubo(30);
	s107 = ubo(31);
	s21 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 408: s_bfm_b32 s21, 4, 20
	// 409: v_mul_f32_e32 v14, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v14 = U(r0); }
	// 410: v_mul_f32_e32 v21, 0x3a83126f, v25
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v25)); v21 = U(r0); }
	// 411: v_mul_f32_e32 v23, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v23 = U(r0); }
	// 413: v_mad_f32 v3, v3, vcc_hi, -v11
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v11)); v3 = U(r1); }
	// 414: v_mad_f32 v19, vcc_lo, v2, -v19
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 415: v_lshlrev_b32_sdwa v5, 8, v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v5 = (((v15 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 416: v_sub_f32_e32 v15, s34, v8
	if (ex) { float r0 = esc_fsub(F(s34), F(v8)); v15 = U(r0); }
	// 417: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 418: v_and_or_b32 v13, 0xff0080f1, v13, s21
	if (ex) { v13 = ((0xff0080f1u & v13) | s21); }
	// 419: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 420: v_and_or_b32 v0, 0xfff, v0, v6
	if (ex) { v0 = ((0x00000fffu & v0) | v6); }
	// 421: v_mac_f32_e64 v8, v15, v4 clamp
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + F(v8); float cl = clamp(r1, 0.0, 1.0); v8 = U(cl); }
	// 422: v_cvt_pk_u8_f32 v6, v22, 1, v12
	if (ex) { v6 = cvt_pk_u8(F(v22), 0x00000001u, v12); }
	// 423: v_mul_f32_e32 v20, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v20 = U(r0); }
	// 424: v_cvt_pkrtz_f16_f32_e32 v7, v14, v21
	if (ex) { v7 = pkrtz(F(v14), F(v21)); }
	// 425: v_cvt_pkrtz_f16_f32_e64 v14, v23, 0
	if (ex) { v14 = pkrtz(F(v23), F(0x00000000u)); }
	// 426: v_mul_f32_e32 v4, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v4 = U(r0); }
	// 427: v_cvt_pkrtz_f16_f32_e32 v2, v19, v3
	if (ex) { v2 = pkrtz(F(v19), F(v3)); }
	// 428: v_and_or_b32 v11, 0xff, v16, v5
	if (ex) { v11 = ((0x000000ffu & v16) | v5); }
	// 429: v_cvt_pk_u8_f32 v10, v10, 3, v13
	if (ex) { v10 = cvt_pk_u8(F(v10), 0x00000003u, v13); }
	// 430: v_cvt_pk_u8_f32 v6, v20, 0, v6
	if (ex) { v6 = cvt_pk_u8(F(v20), 0x00000000u, v6); }
	// 431: v_cvt_pk_u8_f32 v0, v4, 3, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000003u, v0); }
	ex = m24; // 432: s_mov_b64 exec, s[24:25]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 433: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 434: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v10, 0u, 0u, 0u); // 435: exp mrt2 v10, off, off, off
	if (ex) mrt3 = uvec4(v11, 0u, 0u, 0u); // 436: exp mrt3 v11, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 437: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v7, v14, 0u, 0u); // 438: exp mrt5 v7, v7, v14, v14 done compr
}
