// GENERADO por tools/rn/escena/gen.py desde a3ee9d644e109bd8 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	m20 = ex; // 7: s_mov_b64 s[20:21], exec
	ex = esc_exec_vivo(); // 8: s_wqm_b64 exec, exec
	s26 = 0x3f4ccccdu; // 9: s_mov_b32 s26, 0x3f4ccccd
	if (ex) v6 = imov(3, 0, 2); // 10: v_interp_mov_f32_e32 v6, p0, attr3.x
	if (ex) v7 = imov(3, 0, 0); // 11: v_interp_mov_f32_e32 v7, p10, attr3.x
	if (ex) v8 = imov(3, 1, 2); // 12: v_interp_mov_f32_e32 v8, p0, attr3.y
	if (ex) v10 = imov(3, 1, 0); // 13: v_interp_mov_f32_e32 v10, p10, attr3.y
	if (ex) v5 = imov(3, 0, 1); // 14: v_interp_mov_f32_e32 v5, p20, attr3.x
	if (ex) v11 = imov(3, 1, 1); // 15: v_interp_mov_f32_e32 v11, p20, attr3.y
	// 16: v_fma_mix_f32 v13, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v13 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 17: v_cmp_ne_u32_e32 vcc, 0, v4
	// 18: v_fma_mix_f32 v12, 1.0, v10, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v8))); v12 = U(r0); }
	// 19: v_fma_mix_f32 v15, 1.0, v10, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v8 >> 16u)))); v15 = U(r0); }
	// 20: v_fma_mix_f32 v10, 1.0, v5, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 21: v_fma_mix_f32 v9, 1.0, v11, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v8))); v9 = U(r0); }
	// 22: v_fma_mix_f32 v11, 1.0, v11, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v8 >> 16u)))); v11 = U(r0); }
	// 23: v_fma_mix_f32 v5, 1.0, v5, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v6))); v5 = U(r0); }
	// 24: v_fma_mix_f32 v16, v0, v13, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v6 >> 16u))); v16 = U(r0); }
	// 25: v_fma_mix_f32 v13, v0, v12, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v8)); v13 = U(r0); }
	// 26: v_fma_mix_f32 v12, v0, v15, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v8 >> 16u))); v12 = U(r0); }
	if (ex) v8 = imov(1, 3, 1); // 27: v_interp_mov_f32_e32 v8, p20, attr1.w
	// 28: v_mov_b32_e32 v21, 1.0
	if (ex) { v21 = 0x3f800000u; }
	// 29: v_mac_f32_e32 v16, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v10 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v10, p10, attr1.w
	// 31: v_mac_f32_e32 v13, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v9 = imov(1, 3, 2); // 32: v_interp_mov_f32_e32 v9, p0, attr1.w
	// 33: v_mac_f32_e32 v12, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 34: v_cndmask_b32_sdwa v18, -v16, v16, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v16 : U((-F(v16)))); }
	// 35: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 36: v_cndmask_b32_sdwa v19, -v13, v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? v13 : U((-F(v13)))); }
	// 37: v_fma_mix_f32 v13, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v13 = U(r0); }
	// 38: v_fma_mix_f32 v7, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v7 = U(r0); }
	// 39: v_cndmask_b32_sdwa v20, -v12, v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? v12 : U((-F(v12)))); }
	// 40: v_fma_mix_f32 v12, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v12 = U(r0); }
	// 41: s_load_dword vcc_lo, s[24:25], 0x58
	s106 = ubo(0);
	// 42: v_fma_mix_f32 v13, v0, v13, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v6)); v13 = U(r0); }
	// 44: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 45: s_load_dword vcc_hi, s[24:25], 0x68
	s107 = ubo(1);
	// 46: v_fma_mix_f32 v6, v0, v12, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v9 >> 16u))); v6 = U(r0); }
	// 47: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 48: v_mad_f32 v12, v1, v5, v13
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 50: v_mul_f32_e32 v17, vcc_hi, v11
	if (ex) { float r0 = esc_fmul(F(s107), F(v11)); v17 = U(r0); }
	// 52: v_mad_f32 v11, v1, v7, v6
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v6); v11 = U(r1); }
	m106 = ex && (F(0x3d4ccccdu) < F(v17)); // 54: v_cmp_lt_f32_e32 vcc, 0x3d4ccccd, v17
	// 56: image_sample v[5:7], v[11:12], s[0:7], s[8:11] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v11), F(v12))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	bool c56 = subgroupAny(m106); // 57: s_cbranch_vccz 90 (por carril: de la ola, como el emulador)
	if (c56) {
		if (ex) v13 = imov(1, 2, 2); // 58: v_interp_mov_f32_e32 v13, p0, attr1.z
		if (ex) v21 = imov(1, 2, 0); // 59: v_interp_mov_f32_e32 v21, p10, attr1.z
		if (ex) v14 = imov(1, 2, 1); // 60: v_interp_mov_f32_e32 v14, p20, attr1.z
		// 61: v_fma_mix_f32 v15, 1.0, v10, -v9 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v15 = U(r0); }
		// 62: v_fma_mix_f32 v10, 1.0, v8, -v9 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v10 = U(r0); }
		// 63: s_load_dwordx2 s[12:13], s[22:23], 0x2d0
		s12 = ubo(2);
		s13 = ubo(3);
		// 64: v_fma_mix_f32 v16, 1.0, v21, -v13 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v13))); v16 = U(r0); }
		// 65: v_fma_mix_f32 v8, 1.0, v14, -v13 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v13))); v8 = U(r0); }
		// 66: v_fma_mix_f32 v21, 1.0, v21, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v13 >> 16u)))); v21 = U(r0); }
		// 67: v_fma_mix_f32 v9, v0, v15, v9 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v9)); v9 = U(r0); }
		// 68: v_fma_mix_f32 v14, 1.0, v14, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v13 >> 16u)))); v14 = U(r0); }
		// 69: v_fma_mix_f32 v15, v0, v16, v13 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v13)); v15 = U(r0); }
		// 70: s_load_dword vcc_lo, s[22:23], 0x2d8
		s106 = ubo(4);
		// 71: v_fma_mix_f32 v16, v0, v21, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v13 >> 16u))); v16 = U(r0); }
		// 72: v_mac_f32_e32 v9, v10, v1
		if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 73: s_load_dwordx8 s[0:7], s[24:25], 0x30
		s0 = ubo(5);
		s1 = ubo(6);
		s2 = ubo(7);
		s4 = ubo(8);
		s5 = ubo(9);
		s6 = ubo(10);
		// 74: v_mac_f32_e32 v15, v8, v1
		if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		s26 = 0x3f800000u; // 75: s_mov_b32 s26, 1.0
		// 76: v_mac_f32_e32 v16, v14, v1
		if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 78: v_add_f32_e32 v9, vcc_lo, v9
		if (ex) { float r0 = esc_fadd(F(s106), F(v9)); v9 = U(r0); }
		// 79: v_add_f32_e32 v13, s12, v15
		if (ex) { float r0 = esc_fadd(F(s12), F(v15)); v13 = U(r0); }
		// 80: v_add_f32_e32 v10, s13, v16
		if (ex) { float r0 = esc_fadd(F(s13), F(v16)); v10 = U(r0); }
		// 81: v_sub_f32_e32 v8, vcc_lo, v9
		if (ex) { float r0 = esc_fsub(F(s106), F(v9)); v8 = U(r0); }
		// 82: v_sub_f32_e32 v9, s12, v13
		if (ex) { float r0 = esc_fsub(F(s12), F(v13)); v9 = U(r0); }
		// 83: v_sub_f32_e32 v10, s13, v10
		if (ex) { float r0 = esc_fsub(F(s13), F(v10)); v10 = U(r0); }
		// 84: v_mul_f32_e32 v13, v9, v9
		if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v13 = U(r0); }
		// 85: v_mac_f32_e32 v13, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 86: v_mac_f32_e32 v13, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 87: v_rsq_f32_e32 v13, v13
		if (ex) { v13 = U(inversesqrt(flush(F(v13)))); }
		// 88: v_mul_f32_e32 v9, v13, v9
		if (ex) { float r0 = esc_fmul(F(v13), F(v9)); v9 = U(r0); }
		// 89: v_mul_f32_e32 v10, v13, v10
		if (ex) { float r0 = esc_fmul(F(v13), F(v10)); v10 = U(r0); }
		// 90: v_mul_f32_e32 v8, v13, v8
		if (ex) { float r0 = esc_fmul(F(v13), F(v8)); v8 = U(r0); }
		// 91: v_mul_f32_e32 v9, v18, v9
		if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v9 = U(r0); }
		// 92: v_mad_f32 v15, v19, v10, v9
		if (ex) { precise float r0 = F(v19) * F(v10); precise float r1 = r0 + F(v9); v15 = U(r1); }
		// 93: v_mac_f32_e64 v15, v8, v20 clamp
		if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
		// 94: v_sub_f32_e32 v10, 1.0, v15
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v15)); v10 = U(r0); }
		// 95: v_fma_f32 v8, 0x3ecccccd, -v15, 0x3ecccccd
		if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v15)), F(0x3ecccccdu)); v8 = U(r0); }
		// 96: v_add_f32_e32 v13, s4, v15
		if (ex) { float r0 = esc_fadd(F(s4), F(v15)); v13 = U(r0); }
		// 97: v_add_f32_e32 v14, s5, v15
		if (ex) { float r0 = esc_fadd(F(s5), F(v15)); v14 = U(r0); }
		// 98: v_add_f32_e32 v22, s6, v15
		if (ex) { float r0 = esc_fadd(F(s6), F(v15)); v22 = U(r0); }
		// 99: v_log_f32_e32 v16, v10
		if (ex) { v16 = U(log2(flush(F(v10)))); }
		// 100: v_mul_f32_e32 v10, v10, v10
		if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v10 = U(r0); }
		// 101: v_mac_f32_e64 v13, -s4, v15 clamp
		if (ex) { precise float r0 = (-F(s4)) * F(v15); precise float r1 = r0 + F(v13); float cl = clamp(r1, 0.0, 1.0); v13 = U(cl); }
		// 102: v_mac_f32_e64 v14, -s5, v15 clamp
		if (ex) { precise float r0 = (-F(s5)) * F(v15); precise float r1 = r0 + F(v14); float cl = clamp(r1, 0.0, 1.0); v14 = U(cl); }
		// 103: v_mac_f32_e64 v22, -s6, v15 clamp
		if (ex) { precise float r0 = (-F(s6)) * F(v15); precise float r1 = r0 + F(v22); float cl = clamp(r1, 0.0, 1.0); v22 = U(cl); }
		// 104: v_fmac_f32_e32 v16, 4.0, v16
		if (ex) { precise float r0 = F(0x40800000u) * F(v16); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 105: v_log_f32_e32 v15, v10
		if (ex) { v15 = U(log2(flush(F(v10)))); }
		// 106: v_mul_f32_e32 v9, s0, v13
		if (ex) { float r0 = esc_fmul(F(s0), F(v13)); v9 = U(r0); }
		// 107: v_mul_f32_e32 v10, s1, v14
		if (ex) { float r0 = esc_fmul(F(s1), F(v14)); v10 = U(r0); }
		// 108: v_mul_f32_e32 v13, s2, v22
		if (ex) { float r0 = esc_fmul(F(s2), F(v22)); v13 = U(r0); }
		// 109: v_exp_f32_e32 v16, v16
		if (ex) { v16 = U(exp2(flush(F(v16)))); }
		// 110: v_fmac_f32_e32 v15, 4.0, v15
		if (ex) { precise float r0 = F(0x40800000u) * F(v15); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 111: v_sub_f32_e32 v8, v8, v16
		if (ex) { float r0 = esc_fsub(F(v8), F(v16)); v8 = U(r0); }
		// 112: v_exp_f32_sdwa v15, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
		if (ex) { float cl = clamp(exp2(flush(F(v15))), 0.0, 1.0); v15 = U(cl); }
		// 113: v_mac_f32_e32 v16, 0.5, v8
		if (ex) { precise float r0 = F(0x3f000000u) * F(v8); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 114: v_mul_f32_e32 v8, 0x3dcccccd, v15
		if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v15)); v8 = U(r0); }
		// 115: v_mad_f32 v9, v9, v16, v8
		if (ex) { precise float r0 = F(v9) * F(v16); precise float r1 = r0 + F(v8); v9 = U(r1); }
		// 116: v_mad_f32 v10, v10, v16, v8
		if (ex) { precise float r0 = F(v10) * F(v16); precise float r1 = r0 + F(v8); v10 = U(r1); }
		// 117: v_mac_f32_e32 v8, v16, v13
		if (ex) { precise float r0 = F(v16) * F(v13); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 119: v_add_f32_sdwa v21, v9, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v9), F(v5)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
		// 120: v_add_f32_sdwa v22, v10, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v10), F(v6)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
		// 121: v_add_f32_sdwa v24, v8, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v8), F(v7)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	}
	if (ex) v15 = imov(3, 2, 0); // 122: v_interp_mov_f32_e32 v15, p10, attr3.z
	// 123: s_load_dwordx4 s[12:15], s[24:25], 0x80
	s12 = ubo(11);
	s13 = ubo(12);
	s14 = ubo(13);
	s15 = ubo(14);
	// 126: v_mad_f32 v13, s14, v11, s12
	if (ex) { precise float r0 = F(s14) * F(v11); precise float r1 = r0 + F(s12); v13 = U(r1); }
	// 127: v_mad_f32 v14, s15, v12, s13
	if (ex) { precise float r0 = F(s15) * F(v12); precise float r1 = r0 + F(s13); v14 = U(r1); }
	// 128: image_sample v[8:10], v[11:12], s[0:7], s[8:11] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v11), F(v12))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	if (ex) v28 = imov(3, 2, 2); // 130: v_interp_mov_f32_e32 v28, p0, attr3.z
	if (ex) v23 = imov(3, 3, 2); // 131: v_interp_mov_f32_e32 v23, p0, attr3.w
	if (ex) v25 = imov(3, 3, 0); // 132: v_interp_mov_f32_e32 v25, p10, attr3.w
	if (ex) v29 = imov(3, 2, 1); // 133: v_interp_mov_f32_e32 v29, p20, attr3.z
	m106 = ex && (0x00000000u != v4); // 134: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v4 = imov(3, 3, 1); // 135: v_interp_mov_f32_e32 v4, p20, attr3.w
	// 136: v_fma_mix_f32 v27, 1.0, v15, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v28))); v27 = U(r0); }
	// 137: v_fma_mix_f32 v31, 1.0, v15, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v28 >> 16u)))); v31 = U(r0); }
	// 139: image_sample v[15:16], v[13:14], s[28:35], s[8:11] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v13), F(v14))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); } }
	// 140: v_fma_mix_f32 v26, 1.0, v29, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v28))); v26 = U(r0); }
	// 141: v_fma_mix_f32 v33, 1.0, v4, -v23 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v23))); v33 = U(r0); }
	// 142: v_fma_mix_f32 v30, v0, v27, v28 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32(v28)); v30 = U(r0); }
	// 143: v_fma_mix_f32 v27, v0, v31, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32((v28 >> 16u))); v27 = U(r0); }
	// 144: v_fma_mix_f32 v31, 1.0, v29, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v28 >> 16u)))); v31 = U(r0); }
	// 145: v_fma_mix_f32 v28, 1.0, v25, -v23 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v23))); v28 = U(r0); }
	if (ex) v29 = imov(2, 1, 2); // 146: v_interp_mov_f32_e32 v29, p0, attr2.y
	// 147: v_mad_f32 v26, v1, v26, v30
	if (ex) { precise float r0 = F(v1) * F(v26); precise float r1 = r0 + F(v30); v26 = U(r1); }
	m18 = ex; // 148: s_mov_b64 s[18:19], exec
	// 149: v_mac_f32_e32 v27, v31, v1
	if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 150: v_fma_mix_f32 v28, v0, v28, v23 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v23)); v28 = U(r0); }
	// 151: v_sub_nc_u32_e32 v32, 0, v29
	if (ex) { v32 = (0x00000000u - v29); }
	// 152: v_mul_f32_e32 v30, v20, v26
	if (ex) { float r0 = esc_fmul(F(v20), F(v26)); v30 = U(r0); }
	// 153: v_mul_f32_e32 v31, v18, v27
	if (ex) { float r0 = esc_fmul(F(v18), F(v27)); v31 = U(r0); }
	// 154: v_mac_f32_e32 v28, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 155: v_cndmask_b32_e32 v29, v32, v29, vcc
	if (ex) { v29 = (m106 ? v29 : v32); }
	// 156: v_mac_f32_e64 v31, -v19, v26
	if (ex) { precise float r0 = (-F(v19)) * F(v26); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 157: v_mul_f32_e32 v33, v19, v28
	if (ex) { float r0 = esc_fmul(F(v19), F(v28)); v33 = U(r0); }
	// 158: v_cvt_f32_i32_e32 v32, v29
	if (ex) { v32 = U(float(int(v29))); }
	// 159: v_mac_f32_e64 v30, -v18, v28
	if (ex) { precise float r0 = (-F(v18)) * F(v28); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 160: v_mac_f32_e64 v33, -v20, v27
	if (ex) { precise float r0 = (-F(v20)) * F(v27); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 161: v_mul_f32_e32 v29, v32, v30
	if (ex) { float r0 = esc_fmul(F(v32), F(v30)); v29 = U(r0); }
	// 162: v_mul_f32_e32 v30, v32, v31
	if (ex) { float r0 = esc_fmul(F(v32), F(v31)); v30 = U(r0); }
	// 163: v_mul_f32_e32 v31, v32, v33
	if (ex) { float r0 = esc_fmul(F(v32), F(v33)); v31 = U(r0); }
	// 165: v_mad_f32 v33, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 166: v_mad_f32 v32, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 168: v_mad_f32 v8, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 169: v_mad_f32 v9, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 170: v_mul_f32_e32 v15, v33, v33
	if (ex) { float r0 = esc_fmul(F(v33), F(v33)); v15 = U(r0); }
	// 171: v_mul_f32_e32 v34, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v34 = U(r0); }
	// 172: v_mac_f32_e32 v15, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 173: v_mac_f32_e32 v34, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 174: v_sub_f32_e32 v16, 1.0, v15
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v15)); v16 = U(r0); }
	// 175: v_sub_f32_e32 v34, 1.0, v34
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
	// 176: v_max_f32_e32 v16, 0, v16
	if (ex) { v16 = U(fmax_e(F(0x00000000u), F(v16))); }
	// 177: v_max_f32_e32 v34, 0, v34
	if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
	// 178: v_add_f32_e32 v35, v16, v15
	if (ex) { float r0 = esc_fadd(F(v16), F(v15)); v35 = U(r0); }
	// 179: v_sqrt_f32_e32 v16, v16
	if (ex) { v16 = U(sqrt(flush(F(v16)))); }
	// 180: v_sqrt_f32_e32 v15, v34
	if (ex) { v15 = U(sqrt(flush(F(v34)))); }
	// 181: v_rsq_f32_e32 v34, v35
	if (ex) { v34 = U(inversesqrt(flush(F(v35)))); }
	// 182: v_mul_f32_e32 v33, v34, v33
	if (ex) { float r0 = esc_fmul(F(v34), F(v33)); v33 = U(r0); }
	// 183: v_mul_f32_e32 v16, v34, v16
	if (ex) { float r0 = esc_fmul(F(v34), F(v16)); v16 = U(r0); }
	// 184: v_mul_f32_e32 v34, v34, v32
	if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v34 = U(r0); }
	// 185: v_mul_f32_e32 v35, v33, v15
	if (ex) { float r0 = esc_fmul(F(v33), F(v15)); v35 = U(r0); }
	// 186: v_mul_f32_e32 v33, v34, v15
	if (ex) { float r0 = esc_fmul(F(v34), F(v15)); v33 = U(r0); }
	// 187: v_madak_f32 v15, v15, v16, 0x358637bd
	if (ex) { precise float r0 = F(v15) * F(v16); precise float r1 = r0 + F(0x358637bdu); v15 = U(r1); }
	// 188: v_mac_f32_e32 v35, v8, v16
	if (ex) { precise float r0 = F(v8) * F(v16); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 189: v_mac_f32_e32 v33, v9, v16
	if (ex) { precise float r0 = F(v9) * F(v16); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 190: v_mul_f32_e32 v16, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v16 = U(r0); }
	// 191: v_mac_f32_e32 v16, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 192: v_mac_f32_e32 v16, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 193: v_rsq_f32_e32 v32, v16
	if (ex) { v32 = U(inversesqrt(flush(F(v16)))); }
	// 194: v_mul_f32_e32 v16, v32, v35
	if (ex) { float r0 = esc_fmul(F(v32), F(v35)); v16 = U(r0); }
	// 195: v_mul_f32_e32 v9, v32, v33
	if (ex) { float r0 = esc_fmul(F(v32), F(v33)); v9 = U(r0); }
	// 196: v_mul_f32_e32 v8, v32, v15
	if (ex) { float r0 = esc_fmul(F(v32), F(v15)); v8 = U(r0); }
	// 197: v_mul_f32_e32 v15, v26, v16
	if (ex) { float r0 = esc_fmul(F(v26), F(v16)); v15 = U(r0); }
	// 198: v_mul_f32_e32 v26, v28, v16
	if (ex) { float r0 = esc_fmul(F(v28), F(v16)); v26 = U(r0); }
	// 199: v_mul_f32_e32 v16, v27, v16
	if (ex) { float r0 = esc_fmul(F(v27), F(v16)); v16 = U(r0); }
	// 200: v_mac_f32_e32 v15, v9, v31
	if (ex) { precise float r0 = F(v9) * F(v31); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 201: v_mad_f32 v28, v30, v9, v26
	if (ex) { precise float r0 = F(v30) * F(v9); precise float r1 = r0 + F(v26); v28 = U(r1); }
	// 202: v_mac_f32_e32 v16, v9, v29
	if (ex) { precise float r0 = F(v9) * F(v29); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 203: v_mac_f32_e32 v15, v8, v18
	if (ex) { precise float r0 = F(v8) * F(v18); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 204: v_mac_f32_e32 v28, v8, v20
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 205: v_mac_f32_e32 v16, v8, v19
	if (ex) { precise float r0 = F(v8) * F(v19); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 206: v_mul_f32_e32 v8, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v8 = U(r0); }
	// 207: v_mac_f32_e32 v8, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 208: v_mac_f32_e32 v8, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 209: v_rsq_f32_e32 v27, v8
	if (ex) { v27 = U(inversesqrt(flush(F(v8)))); }
	// 210: v_mul_f32_e32 v15, v27, v15
	if (ex) { float r0 = esc_fmul(F(v27), F(v15)); v15 = U(r0); }
	// 211: v_mul_f32_e32 v26, v27, v28
	if (ex) { float r0 = esc_fmul(F(v27), F(v28)); v26 = U(r0); }
	// 212: v_mul_f32_e32 v8, v27, v16
	if (ex) { float r0 = esc_fmul(F(v27), F(v16)); v8 = U(r0); }
	// 213: v_mad_f32 v9, |v27|, |v16|, |v15|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v16)); precise float r1 = r0 + abs(F(v15)); v9 = U(r1); }
	// 214: v_mac_f32_e64 v9, |v28|, |v27|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v27)); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 215: v_rcp_f32_e32 v27, v9
	if (ex) { v27 = U((1.0 / flush(F(v9)))); }
	// 216: v_mul_f32_e32 v9, v27, v26
	if (ex) { float r0 = esc_fmul(F(v27), F(v26)); v9 = U(r0); }
	// 217: v_mul_f32_e32 v16, v27, v15
	if (ex) { float r0 = esc_fmul(F(v27), F(v15)); v16 = U(r0); }
	// 218: v_mul_f32_e32 v26, v27, v8
	if (ex) { float r0 = esc_fmul(F(v27), F(v8)); v26 = U(r0); }
	// 219: v_mov_b32_e32 v15, v16
	if (ex) { v15 = v16; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 220: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v16)); // 222: v_cmp_le_f32_e32 vcc, 0, v16
	// 223: v_add_f32_sdwa v8, -1.0, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v26))); v8 = U(r0); }
	// 224: v_add_f32_sdwa v9, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v9 = U(r0); }
	// 225: v_cndmask_b32_sdwa v15, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v26)); // 226: v_cmp_le_f32_e32 vcc, 0, v26
	// 227: v_cndmask_b32_sdwa v26, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v26 = (m106 ? U((-F(v9))) : v9); }
	ex = m18; // 228: s_mov_b64 exec, s[18:19]
	// 229: v_add_f32_sdwa v8, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v8 = U(r0); }
	// 230: v_add_f32_sdwa v8, v8, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v8), abs(F(v20))); v8 = U(r0); }
	// 231: v_rcp_f32_e32 v16, v8
	if (ex) { v16 = U((1.0 / flush(F(v8)))); }
	// 232: v_mul_f32_e32 v8, v20, v16
	if (ex) { float r0 = esc_fmul(F(v20), F(v16)); v8 = U(r0); }
	// 233: v_mul_f32_e32 v9, v16, v18
	if (ex) { float r0 = esc_fmul(F(v16), F(v18)); v9 = U(r0); }
	// 234: v_mul_f32_e32 v18, v19, v16
	if (ex) { float r0 = esc_fmul(F(v19), F(v16)); v18 = U(r0); }
	// 235: v_mov_b32_e32 v16, v9
	if (ex) { v16 = v9; }
	ex = ex && !(F(v8) >= F(0x00000000u)); // 236: v_cmpx_nge_f32_sdwa v8, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 238: v_cmp_le_f32_e32 vcc, 0, v9
	// 239: v_add_f32_sdwa v8, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v8 = U(r0); }
	// 240: v_add_f32_sdwa v9, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v9 = U(r0); }
	// 241: v_cndmask_b32_sdwa v16, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v18)); // 242: v_cmp_le_f32_e32 vcc, 0, v18
	// 243: v_cndmask_b32_sdwa v18, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v9))) : v9); }
	ex = m18; // 244: s_mov_b64 exec, s[18:19]
	// 249: image_sample v[8:9], v[11:12], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v11), F(v12))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); } }
	// 250: image_sample v12, v[13:14], s[8:15], s[16:19] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v12 = U(r[1]); } }
	s106 = 0x3d4ccccdu; // 251: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 252: v_max_f32_sdwa v11, 0, v17 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v17)), 0.0, 1.0); v11 = U(cl); }
	m106 = ex && !(F(v17) <= F(s106)); // 253: v_cmp_nle_f32_sdwa vcc, v17, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 254: v_interp_p1_f32_e32 v13, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 255: v_sub_f32_e32 v19, v24, v7
	if (ex) { float r0 = esc_fsub(F(v24), F(v7)); v19 = U(r0); }
	// 256: v_fma_mix_f32 v14, 1.0, v25, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v23 >> 16u)))); v14 = U(r0); }
	// 257: v_sub_f32_e32 v22, v22, v6
	if (ex) { float r0 = esc_fsub(F(v22), F(v6)); v22 = U(r0); }
	// 258: v_cndmask_b32_e32 v11, 0, v11, vcc
	if (ex) { v11 = (m106 ? v11 : 0x00000000u); }
	if (ex) v13 = iattr(0, 2); // 259: v_interp_p2_f32_e32 v13, v1, attr0.z
	// 260: v_fma_mix_f32 v17, 1.0, v4, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v23 >> 16u)))); v17 = U(r0); }
	// 261: v_fma_mix_f32 v23, v0, v14, v23 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v23 >> 16u))); v23 = U(r0); }
	// 262: v_sub_f32_e32 v14, v21, v5
	if (ex) { float r0 = esc_fsub(F(v21), F(v5)); v14 = U(r0); }
	// 263: v_mad_f32 v19, v11, v19, v7
	if (ex) { precise float r0 = F(v11) * F(v19); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 264: v_mad_f32 v7, v11, v22, v6
	if (ex) { precise float r0 = F(v11) * F(v22); precise float r1 = r0 + F(v6); v7 = U(r1); }
	// 265: v_interp_p1_f32_e32 v6, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 266: v_fma_f32 v20, 0.5, v26, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v26), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 267: v_interp_p1_f32_e32 v4, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 268: v_log_f32_sdwa v21, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v21 = U(log2(flush(abs(F(v19))))); }
	// 269: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	if (ex) v6 = iattr(0, 0); // 270: v_interp_p2_f32_e32 v6, v1, attr0.x
	// 271: v_mad_f32 v20, 0x457ff000, v20, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 272: v_mac_f32_e64 v23, v17, v1 clamp
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v23); float cl = clamp(r1, 0.0, 1.0); v23 = U(cl); }
	// 273: v_mul_f32_e32 v21, 0x3ee8ba2e, v21
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v21)); v21 = U(r0); }
	// 274: v_mad_f32 v17, v11, v14, v5
	if (ex) { precise float r0 = F(v11) * F(v14); precise float r1 = r0 + F(v5); v17 = U(r1); }
	// 275: v_fma_f32 v14, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 276: v_mul_f32_e32 v5, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v5 = U(r0); }
	if (ex) v4 = iattr(0, 1); // 277: v_interp_p2_f32_e32 v4, v1, attr0.y
	// 278: v_exp_f32_e32 v15, v21
	if (ex) { v15 = U(exp2(flush(F(v21)))); }
	// 279: v_fma_f32 v18, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 280: v_mad_f32 v1, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 281: v_max_f32_sdwa v19, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v19 = U(cl); }
	// 282: v_rcp_f32_e32 v10, v13
	if (ex) { v10 = U((1.0 / flush(F(v13)))); }
	// 283: v_cvt_u32_f32_e32 v13, v20
	if (ex) { v13 = cvt_u32(F(v20)); }
	// 284: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 286: v_mul_f32_e32 v12, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v12 = U(r0); }
	// 287: v_log_f32_sdwa v7, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v17))))); }
	// 288: v_mul_f32_e32 v6, v10, v6
	if (ex) { float r0 = esc_fmul(F(v10), F(v6)); v6 = U(r0); }
	// 289: v_mul_f32_e32 v4, v10, v4
	if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v4 = U(r0); }
	// 290: v_fma_f32 v10, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 291: v_mul_f32_e32 v17, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v17 = U(r0); }
	// 292: v_mad_f32 v18, 0x437f0000, v18, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 293: v_cvt_u32_f32_e32 v1, v1
	if (ex) { v1 = cvt_u32(F(v1)); }
	// 294: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 295: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 296: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 297: v_mad_f32 v16, -0.5, v4, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 298: v_mad_f32 v4, 0.5, v6, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 299: v_cvt_u32_f32_sdwa v9, v18 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v9 = (v9 & 0xff00ffffu) | ((cvt_u32(F(v18)) & 0xffu) << 16u); }
	// 300: v_cvt_u32_f32_e32 v6, v10
	if (ex) { v6 = cvt_u32(F(v10)); }
	// 301: v_lshl_or_b32 v1, v1, 4, 0x8001
	if (ex) { v1 = ((v1 << (0x00000004u & 31u)) | 0x00008001u); }
	// 302: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	s24 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 303: s_bfm_b32 s24, 4, 20
	// 304: s_load_dwordx2 vcc, s[22:23], 0x2a8
	s106 = ubo(15);
	s107 = ubo(16);
	// 306: v_mad_f32 v16, v3, vcc_hi, -v16
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 307: v_mad_f32 v2, vcc_lo, v2, -v4
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v4)); v2 = U(r1); }
	// 308: v_lshlrev_b32_sdwa v4, 8, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v4 = (((v9 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 309: v_and_or_b32 v10, 0xff0080f1, v1, s24
	if (ex) { v10 = ((0xff0080f1u & v1) | s24); }
	// 310: v_mul_f32_e32 v0, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v0 = U(r0); }
	// 311: v_and_b32_e32 v19, 0xfff, v13
	if (ex) { v19 = (0x00000fffu & v13); }
	// 312: v_mad_f32 v13, 0x457ff000, v14, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 313: v_mul_f32_e32 v14, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v14 = U(r0); }
	// 314: v_cvt_pk_u8_f32 v15, v17, 3, 0
	if (ex) { v15 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 315: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 316: v_lshlrev_b32_e32 v19, 12, v19
	if (ex) { v19 = (v19 << (0x0000000cu & 31u)); }
	// 317: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 318: v_cvt_pkrtz_f16_f32_e32 v2, v2, v16
	if (ex) { v2 = pkrtz(F(v2), F(v16)); }
	// 319: v_cvt_pk_u8_f32 v14, v14, 2, v15
	if (ex) { v14 = cvt_pk_u8(F(v14), 0x00000002u, v15); }
	// 320: v_and_or_b32 v3, 0xff, v6, v4
	if (ex) { v3 = ((0x000000ffu & v6) | v4); }
	// 321: v_sub_f32_e32 v6, s26, v8
	if (ex) { float r0 = esc_fsub(F(s26), F(v8)); v6 = U(r0); }
	// 322: v_and_or_b32 v1, 0xfff, v13, v19
	if (ex) { v1 = ((0x00000fffu & v13) | v19); }
	// 323: v_cvt_pk_u8_f32 v0, v0, 3, v10
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v10); }
	// 324: v_cvt_pk_u8_f32 v5, v5, 1, v14
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000001u, v14); }
	// 325: v_mac_f32_e64 v8, v6, v11 clamp
	if (ex) { precise float r0 = F(v6) * F(v11); precise float r1 = r0 + F(v8); float cl = clamp(r1, 0.0, 1.0); v8 = U(cl); }
	// 326: v_cvt_pk_u8_f32 v4, v7, 0, v5
	if (ex) { v4 = cvt_pk_u8(F(v7), 0x00000000u, v5); }
	// 327: v_mul_f32_e32 v5, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v5 = U(r0); }
	// 328: v_cvt_pk_u8_f32 v1, v5, 3, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000003u, v1); }
	ex = m20; // 329: s_mov_b64 exec, s[20:21]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 330: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v1, 0u, 0u, 0u); // 331: exp mrt1 v1, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 332: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 333: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 334: exp mrt4 v2, v2, off, off done compr
}
