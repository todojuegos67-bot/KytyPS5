// GENERADO por tools/rn/escena/gen.py desde af91c3027c8274c0 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	m16 = ex; // 6: s_mov_b64 s[16:17], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	s22 = 0x3f4ccccdu; // 8: s_mov_b32 s22, 0x3f4ccccd
	if (ex) v6 = imov(3, 0, 2); // 9: v_interp_mov_f32_e32 v6, p0, attr3.x
	if (ex) v7 = imov(3, 0, 0); // 10: v_interp_mov_f32_e32 v7, p10, attr3.x
	if (ex) v11 = imov(3, 1, 2); // 11: v_interp_mov_f32_e32 v11, p0, attr3.y
	if (ex) v14 = imov(3, 1, 0); // 12: v_interp_mov_f32_e32 v14, p10, attr3.y
	if (ex) v12 = imov(3, 1, 1); // 13: v_interp_mov_f32_e32 v12, p20, attr3.y
	if (ex) v19 = imov(1, 3, 2); // 14: v_interp_mov_f32_e32 v19, p0, attr1.w
	if (ex) v18 = imov(1, 3, 0); // 15: v_interp_mov_f32_e32 v18, p10, attr1.w
	if (ex) v5 = imov(3, 0, 1); // 16: v_interp_mov_f32_e32 v5, p20, attr3.x
	// 17: v_fma_mix_f32 v9, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v9 = U(r0); }
	// 18: v_fma_mix_f32 v13, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v13 = U(r0); }
	// 19: v_fma_mix_f32 v8, 1.0, v12, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v11))); v8 = U(r0); }
	if (ex) v10 = imov(1, 3, 1); // 20: v_interp_mov_f32_e32 v10, p20, attr1.w
	// 21: v_fma_mix_f32 v7, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v7 = U(r0); }
	// 22: v_fma_mix_f32 v9, v0, v9, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v6 >> 16u))); v9 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 23: v_cmp_ne_u32_e32 vcc, 0, v4
	// 24: v_fma_mix_f32 v14, 1.0, v14, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v11 >> 16u)))); v14 = U(r0); }
	// 25: v_fma_mix_f32 v16, v0, v13, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v11)); v16 = U(r0); }
	// 26: v_fma_mix_f32 v13, 1.0, v5, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v6 >> 16u)))); v13 = U(r0); }
	// 27: v_fma_mix_f32 v7, v0, v7, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v6)); v7 = U(r0); }
	// 28: v_fma_mix_f32 v5, 1.0, v5, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v6))); v5 = U(r0); }
	// 29: v_fma_mix_f32 v6, 1.0, v10, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v19 >> 16u)))); v6 = U(r0); }
	// 30: v_fma_mix_f32 v14, v0, v14, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v11 >> 16u))); v14 = U(r0); }
	// 31: v_mac_f32_e32 v9, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 32: v_fma_mix_f32 v11, 1.0, v12, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v11 >> 16u)))); v11 = U(r0); }
	// 33: v_mac_f32_e32 v16, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 34: v_fma_mix_f32 v8, 1.0, v18, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v19 >> 16u)))); v8 = U(r0); }
	// 35: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 36: v_cndmask_b32_sdwa v13, -v9, v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? v9 : U((-F(v9)))); }
	// 37: v_mad_f32 v9, v1, v5, v7
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v7); v9 = U(r1); }
	// 38: v_mac_f32_e32 v14, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 39: v_fma_mix_f32 v8, v0, v8, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v19 >> 16u))); v8 = U(r0); }
	// 40: v_cndmask_b32_sdwa v11, -v16, v16, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? v16 : U((-F(v16)))); }
	// 41: v_mov_b32_e32 v16, 1.0
	if (ex) { v16 = 0x3f800000u; }
	// 42: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 43: v_cndmask_b32_sdwa v14, -v14, v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? v14 : U((-F(v14)))); }
	// 44: s_load_dword vcc_lo, s[20:21], 0x48
	s106 = ubo(0);
	// 46: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 47: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 48: s_load_dword vcc_hi, s[20:21], 0x58
	s107 = ubo(1);
	s23 = 0x00000000u; // 49: s_mov_b32 s23, 0
	// 52: v_mul_f32_e32 v12, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v12 = U(r0); }
	// 57: image_sample v[5:7], v[8:9], s[4:11], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v8), F(v9))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	m106 = ex && (F(0x3d4ccccdu) < F(v12)); // 58: v_cmp_lt_f32_e32 vcc, 0x3d4ccccd, v12
	bool c58 = subgroupAny(m106); // 59: s_cbranch_vccz 88 (por carril: de la ola, como el emulador)
	if (c58) {
		if (ex) v15 = imov(1, 2, 2); // 60: v_interp_mov_f32_e32 v15, p0, attr1.z
		// 61: v_fma_mix_f32 v17, 1.0, v18, -v19 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v19))); v17 = U(r0); }
		if (ex) v18 = imov(1, 2, 0); // 62: v_interp_mov_f32_e32 v18, p10, attr1.z
		if (ex) v16 = imov(1, 2, 1); // 63: v_interp_mov_f32_e32 v16, p20, attr1.z
		// 64: s_load_dwordx2 vcc, s[18:19], 0x2d0
		s106 = ubo(2);
		s107 = ubo(3);
		// 65: v_fma_mix_f32 v10, 1.0, v10, -v19 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v19))); v10 = U(r0); }
		// 66: v_fma_mix_f32 v20, v0, v17, v19 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v19)); v20 = U(r0); }
		// 67: v_fma_mix_f32 v17, 1.0, v18, -v15 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v15))); v17 = U(r0); }
		// 68: v_fma_mix_f32 v19, 1.0, v16, -v15 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v15))); v19 = U(r0); }
		// 69: v_fma_mix_f32 v18, 1.0, v18, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v15 >> 16u)))); v18 = U(r0); }
		// 70: v_fma_mix_f32 v16, 1.0, v16, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v15 >> 16u)))); v16 = U(r0); }
		// 71: v_mac_f32_e32 v20, v10, v1
		if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
		// 72: v_fma_mix_f32 v17, v0, v17, v15 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v15)); v17 = U(r0); }
		// 73: s_load_dwordx8 s[0:7], s[20:21], 0x20
		s0 = ubo(4);
		s1 = ubo(5);
		s2 = ubo(6);
		s4 = ubo(7);
		s5 = ubo(8);
		s6 = ubo(9);
		// 74: v_fma_mix_f32 v15, v0, v18, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v15 >> 16u))); v15 = U(r0); }
		s8 = 0xbecccccdu; // 75: s_mov_b32 s8, 0xbecccccd
		// 76: s_load_dword s22, s[20:21], 0x4c
		s22 = ubo(10);
		// 77: v_mac_f32_e32 v17, v19, v1
		if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
		s23 = 0x3f59999au; // 78: s_mov_b32 s23, 0x3f59999a
		// 79: v_mac_f32_e32 v15, v16, v1
		if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 81: v_add_f32_e32 v16, vcc_lo, v17
		if (ex) { float r0 = esc_fadd(F(s106), F(v17)); v16 = U(r0); }
		// 82: v_add_f32_e32 v17, vcc_hi, v15
		if (ex) { float r0 = esc_fadd(F(s107), F(v15)); v17 = U(r0); }
		// 83: v_sub_f32_e32 v15, vcc_lo, v16
		if (ex) { float r0 = esc_fsub(F(s106), F(v16)); v15 = U(r0); }
		// 84: s_load_dword vcc_lo, s[18:19], 0x2d8
		s106 = ubo(11);
		// 85: v_sub_f32_e32 v16, vcc_hi, v17
		if (ex) { float r0 = esc_fsub(F(s107), F(v17)); v16 = U(r0); }
		// 87: v_add_f32_e32 v10, vcc_lo, v20
		if (ex) { float r0 = esc_fadd(F(s106), F(v20)); v10 = U(r0); }
		// 88: v_mul_f32_e32 v17, v15, v15
		if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v17 = U(r0); }
		// 89: v_sub_f32_e32 v10, vcc_lo, v10
		if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v10 = U(r0); }
		// 90: v_mac_f32_e32 v17, v16, v16
		if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v17); v17 = U(r1); }
		// 91: v_mac_f32_e32 v17, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v17); v17 = U(r1); }
		// 92: v_rsq_f32_e32 v17, v17
		if (ex) { v17 = U(inversesqrt(flush(F(v17)))); }
		// 93: v_mul_f32_e32 v15, v17, v15
		if (ex) { float r0 = esc_fmul(F(v17), F(v15)); v15 = U(r0); }
		// 94: v_mul_f32_e32 v16, v17, v16
		if (ex) { float r0 = esc_fmul(F(v17), F(v16)); v16 = U(r0); }
		// 95: v_mul_f32_e32 v10, v17, v10
		if (ex) { float r0 = esc_fmul(F(v17), F(v10)); v10 = U(r0); }
		// 96: v_mul_f32_e32 v15, v13, v15
		if (ex) { float r0 = esc_fmul(F(v13), F(v15)); v15 = U(r0); }
		// 97: v_mad_f32 v19, v11, v16, v15
		if (ex) { precise float r0 = F(v11) * F(v16); precise float r1 = r0 + F(v15); v19 = U(r1); }
		// 98: v_mac_f32_e64 v19, v10, v14 clamp
		if (ex) { precise float r0 = F(v10) * F(v14); precise float r1 = r0 + F(v19); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
		// 99: v_mad_f32 v15, -0.5, v19, 1.0
		if (ex) { precise float r0 = F(0xbf000000u) * F(v19); precise float r1 = r0 + F(0x3f800000u); v15 = U(r1); }
		// 100: v_add_f32_e32 v17, s4, v19
		if (ex) { float r0 = esc_fadd(F(s4), F(v19)); v17 = U(r0); }
		// 101: v_add_f32_e32 v18, s5, v19
		if (ex) { float r0 = esc_fadd(F(s5), F(v19)); v18 = U(r0); }
		// 102: v_add_f32_e32 v20, s6, v19
		if (ex) { float r0 = esc_fadd(F(s6), F(v19)); v20 = U(r0); }
		// 103: v_madak_f32 v10, s8, v19, 0x3ecccccd
		if (ex) { precise float r0 = F(s8) * F(v19); precise float r1 = r0 + F(0x3ecccccdu); v10 = U(r1); }
		// 104: v_mul_f32_e32 v16, 0x3f1eb852, v15
		if (ex) { float r0 = esc_fmul(F(0x3f1eb852u), F(v15)); v16 = U(r0); }
		// 105: v_mac_f32_e64 v17, -s4, v19 clamp
		if (ex) { precise float r0 = (-F(s4)) * F(v19); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
		// 106: v_mac_f32_e64 v18, -s5, v19 clamp
		if (ex) { precise float r0 = (-F(s5)) * F(v19); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
		// 107: v_mac_f32_e64 v20, -s6, v19 clamp
		if (ex) { precise float r0 = (-F(s6)) * F(v19); precise float r1 = r0 + F(v20); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
		// 108: v_mad_f32 v15, v16, v15, -1.0
		if (ex) { precise float r0 = F(v16) * F(v15); precise float r1 = r0 + F(0xbf800000u); v15 = U(r1); }
		// 109: v_mul_f32_e32 v16, s0, v17
		if (ex) { float r0 = esc_fmul(F(s0), F(v17)); v16 = U(r0); }
		// 110: v_mul_f32_e32 v18, s1, v18
		if (ex) { float r0 = esc_fmul(F(s1), F(v18)); v18 = U(r0); }
		// 111: v_mul_f32_e32 v19, s2, v20
		if (ex) { float r0 = esc_fmul(F(s2), F(v20)); v19 = U(r0); }
		// 112: v_mad_f32 v17, s22, v15, 1.0 clamp
		if (ex) { precise float r0 = F(s22) * F(v15); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
		// 113: v_mul_f32_e32 v16, v16, v10
		if (ex) { float r0 = esc_fmul(F(v16), F(v10)); v16 = U(r0); }
		// 114: v_mul_f32_e32 v15, v18, v10
		if (ex) { float r0 = esc_fmul(F(v18), F(v10)); v15 = U(r0); }
		// 115: v_mul_f32_e32 v10, v19, v10
		if (ex) { float r0 = esc_fmul(F(v19), F(v10)); v10 = U(r0); }
		// 117: v_mac_f32_e64 v16, v17, v5 clamp
		if (ex) { precise float r0 = F(v17) * F(v5); precise float r1 = r0 + F(v16); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
		// 118: v_mac_f32_e64 v15, v17, v6 clamp
		if (ex) { precise float r0 = F(v17) * F(v6); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
		// 119: v_mad_f32 v17, v7, v17, v10 clamp
		if (ex) { precise float r0 = F(v7) * F(v17); precise float r1 = r0 + F(v10); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	}
	if (ex) v20 = imov(3, 2, 2); // 120: v_interp_mov_f32_e32 v20, p0, attr3.z
	// 123: image_sample v[8:10], v[8:9], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v8), F(v9))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	if (ex) v21 = imov(3, 2, 0); // 124: v_interp_mov_f32_e32 v21, p10, attr3.z
	if (ex) v19 = imov(3, 2, 1); // 125: v_interp_mov_f32_e32 v19, p20, attr3.z
	// 126: s_load_dword s8, s[20:21], 0x10
	s8 = ubo(12);
	// 128: v_add_f32_sdwa v25, -1.0, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s8)); v25 = U(r0); }
	if (ex) v18 = imov(3, 3, 2); // 129: v_interp_mov_f32_e32 v18, p0, attr3.w
	// 130: v_fma_mix_f32 v23, 1.0, v21, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v20))); v23 = U(r0); }
	// 131: v_fma_mix_f32 v22, 1.0, v19, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v20))); v22 = U(r0); }
	m106 = ex && (F(s8) <= F(0x3f800000u)); // 132: v_cmp_le_f32_sdwa vcc, s8, 1.0 src0_sel:DWORD src1_sel:DWORD
	// 133: v_fma_mix_f32 v24, 1.0, v21, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v20 >> 16u)))); v24 = U(r0); }
	// 134: v_fma_mix_f32 v21, 1.0, v19, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v20 >> 16u)))); v21 = U(r0); }
	// 135: v_fma_mix_f32 v27, v0, v23, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v20)); v27 = U(r0); }
	if (ex) v19 = imov(3, 3, 0); // 136: v_interp_mov_f32_e32 v19, p10, attr3.w
	m10 = ex; // 137: s_mov_b64 s[10:11], exec
	// 138: v_fma_mix_f32 v31, v0, v24, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v20 >> 16u))); v31 = U(r0); }
	if (ex) v20 = imov(3, 3, 1); // 139: v_interp_mov_f32_e32 v20, p20, attr3.w
	// 140: v_mad_f32 v22, v1, v22, v27
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v27); v22 = U(r1); }
	// 141: v_fma_mix_f32 v23, 1.0, v19, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v18))); v23 = U(r0); }
	if (ex) v24 = imov(2, 1, 2); // 142: v_interp_mov_f32_e32 v24, p0, attr2.y
	// 143: v_mac_f32_e32 v31, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 144: v_fma_mix_f32 v27, 1.0, v20, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v18))); v27 = U(r0); }
	// 145: v_mul_f32_e32 v30, v14, v22
	if (ex) { float r0 = esc_fmul(F(v14), F(v22)); v30 = U(r0); }
	// 146: v_fma_mix_f32 v23, v0, v23, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v18)); v23 = U(r0); }
	// 147: v_sub_nc_u32_e32 v26, 0, v24
	if (ex) { v26 = (0x00000000u - v24); }
	// 148: v_mul_f32_e32 v21, v13, v31
	if (ex) { float r0 = esc_fmul(F(v13), F(v31)); v21 = U(r0); }
	// 149: v_mac_f32_e32 v23, v27, v1
	if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 150: v_mac_f32_e64 v21, -v11, v22
	if (ex) { precise float r0 = (-F(v11)) * F(v22); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 152: v_mad_f32 v28, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 153: v_mad_f32 v29, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 154: v_mul_f32_e32 v27, v11, v23
	if (ex) { float r0 = esc_fmul(F(v11), F(v23)); v27 = U(r0); }
	// 155: v_mad_f32 v8, v23, -v13, v30
	if (ex) { precise float r0 = F(v23) * (-F(v13)); precise float r1 = r0 + F(v30); v8 = U(r1); }
	// 156: v_mul_f32_e32 v30, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v30 = U(r0); }
	// 157: v_mac_f32_e64 v27, -v14, v31
	if (ex) { precise float r0 = (-F(v14)) * F(v31); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 158: v_mac_f32_e32 v30, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 159: v_sqrt_f32_e32 v30, v30
	if (ex) { v30 = U(sqrt(flush(F(v30)))); }
	// 160: v_max_f32_e32 v30, 0x3a83126f, v30
	if (ex) { v30 = U(fmax_e(F(0x3a83126fu), F(v30))); }
	// 161: v_rcp_f32_e32 v30, v30
	if (ex) { v30 = U((1.0 / flush(F(v30)))); }
	// 162: v_add_f32_e32 v30, -1.0, v30
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v30)); v30 = U(r0); }
	// 163: v_mad_f32 v25, v25, v30, 1.0
	if (ex) { precise float r0 = F(v25) * F(v30); precise float r1 = r0 + F(0x3f800000u); v25 = U(r1); }
	// 164: v_cndmask_b32_sdwa v25, v25, s8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? s8 : v25); }
	m106 = ex && (0x00000000u != v4); // 165: v_cmp_ne_u32_e32 vcc, 0, v4
	// 166: v_mul_f32_e32 v4, v25, v28
	if (ex) { float r0 = esc_fmul(F(v25), F(v28)); v4 = U(r0); }
	// 167: v_mul_f32_e32 v25, v25, v29
	if (ex) { float r0 = esc_fmul(F(v25), F(v29)); v25 = U(r0); }
	// 168: v_cndmask_b32_e32 v24, v26, v24, vcc
	if (ex) { v24 = (m106 ? v24 : v26); }
	// 169: v_mul_f32_e32 v26, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v26 = U(r0); }
	// 170: v_cvt_f32_i32_e32 v24, v24
	if (ex) { v24 = U(float(int(v24))); }
	// 171: v_mac_f32_e32 v26, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 172: v_mul_f32_e32 v9, v24, v27
	if (ex) { float r0 = esc_fmul(F(v24), F(v27)); v9 = U(r0); }
	// 173: v_mul_f32_e32 v8, v24, v8
	if (ex) { float r0 = esc_fmul(F(v24), F(v8)); v8 = U(r0); }
	// 174: v_mul_f32_e32 v24, v24, v21
	if (ex) { float r0 = esc_fmul(F(v24), F(v21)); v24 = U(r0); }
	// 175: v_sub_f32_e32 v27, 1.0, v26
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v26)); v27 = U(r0); }
	// 176: v_max_f32_e32 v27, 0, v27
	if (ex) { v27 = U(fmax_e(F(0x00000000u), F(v27))); }
	// 177: v_add_f32_e32 v26, v27, v26
	if (ex) { float r0 = esc_fadd(F(v27), F(v26)); v26 = U(r0); }
	// 178: v_sqrt_f32_e32 v27, v27
	if (ex) { v27 = U(sqrt(flush(F(v27)))); }
	// 179: v_rsq_f32_e32 v28, v26
	if (ex) { v28 = U(inversesqrt(flush(F(v26)))); }
	// 180: v_mul_f32_e32 v26, v28, v4
	if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v26 = U(r0); }
	// 181: v_mul_f32_e32 v25, v28, v25
	if (ex) { float r0 = esc_fmul(F(v28), F(v25)); v25 = U(r0); }
	// 182: v_mul_f32_e32 v4, v28, v27
	if (ex) { float r0 = esc_fmul(F(v28), F(v27)); v4 = U(r0); }
	// 183: v_mul_f32_e32 v27, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v27 = U(r0); }
	// 184: v_mul_f32_e32 v21, v31, v26
	if (ex) { float r0 = esc_fmul(F(v31), F(v26)); v21 = U(r0); }
	// 185: v_mul_f32_e32 v22, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v22 = U(r0); }
	// 186: v_mac_f32_e32 v27, v25, v9
	if (ex) { precise float r0 = F(v25) * F(v9); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 187: v_mac_f32_e32 v21, v25, v8
	if (ex) { precise float r0 = F(v25) * F(v8); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 188: v_mac_f32_e32 v22, v25, v24
	if (ex) { precise float r0 = F(v25) * F(v24); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 189: v_mac_f32_e32 v27, v4, v13
	if (ex) { precise float r0 = F(v4) * F(v13); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 190: v_mac_f32_e32 v21, v4, v11
	if (ex) { precise float r0 = F(v4) * F(v11); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 191: v_mad_f32 v8, v14, v4, v22
	if (ex) { precise float r0 = F(v14) * F(v4); precise float r1 = r0 + F(v22); v8 = U(r1); }
	// 192: v_mul_f32_e32 v4, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v4 = U(r0); }
	// 193: v_mac_f32_e32 v4, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 194: v_mac_f32_e32 v4, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 195: v_rsq_f32_e32 v23, v4
	if (ex) { v23 = U(inversesqrt(flush(F(v4)))); }
	// 196: v_mul_f32_e32 v9, v23, v27
	if (ex) { float r0 = esc_fmul(F(v23), F(v27)); v9 = U(r0); }
	// 197: v_mul_f32_e32 v22, v23, v8
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); v22 = U(r0); }
	// 198: v_mul_f32_e32 v4, v23, v21
	if (ex) { float r0 = esc_fmul(F(v23), F(v21)); v4 = U(r0); }
	// 199: v_mad_f32 v21, |v23|, |v21|, |v9|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v21)); precise float r1 = r0 + abs(F(v9)); v21 = U(r1); }
	// 200: v_mac_f32_e64 v21, |v8|, |v23|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v23)); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 201: v_rcp_f32_e32 v8, v21
	if (ex) { v8 = U((1.0 / flush(F(v21)))); }
	// 202: v_mul_f32_e32 v22, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v22 = U(r0); }
	// 203: v_mul_f32_e32 v9, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v9 = U(r0); }
	// 204: v_mul_f32_e32 v21, v8, v4
	if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v21 = U(r0); }
	// 205: v_mov_b32_e32 v8, v9
	if (ex) { v8 = v9; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 206: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 208: v_cmp_le_f32_e32 vcc, 0, v9
	// 209: v_add_f32_sdwa v4, -1.0, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v21))); v4 = U(r0); }
	// 210: v_cndmask_b32_sdwa v8, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v21)); // 211: v_cmp_le_f32_e32 vcc, 0, v21
	// 212: v_add_f32_sdwa v4, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v4 = U(r0); }
	// 213: v_cndmask_b32_sdwa v21, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v4))) : v4); }
	ex = m10; // 214: s_mov_b64 exec, s[10:11]
	// 215: v_add_f32_sdwa v4, |v13|, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v13)), abs(F(v11))); v4 = U(r0); }
	// 216: v_add_f32_sdwa v4, v4, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v14))); v4 = U(r0); }
	// 217: v_rcp_f32_e32 v9, v4
	if (ex) { v9 = U((1.0 / flush(F(v4)))); }
	// 218: v_mul_f32_e32 v4, v14, v9
	if (ex) { float r0 = esc_fmul(F(v14), F(v9)); v4 = U(r0); }
	// 219: v_mul_f32_e32 v13, v9, v13
	if (ex) { float r0 = esc_fmul(F(v9), F(v13)); v13 = U(r0); }
	// 220: v_mul_f32_e32 v11, v11, v9
	if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v11 = U(r0); }
	// 221: v_mov_b32_e32 v9, v13
	if (ex) { v9 = v13; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 222: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 224: v_cmp_le_f32_e32 vcc, 0, v13
	// 225: v_add_f32_sdwa v4, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v4 = U(r0); }
	// 226: v_cndmask_b32_sdwa v9, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 227: v_cmp_le_f32_e32 vcc, 0, v11
	// 228: v_add_f32_sdwa v4, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v4 = U(r0); }
	// 229: v_cndmask_b32_sdwa v11, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v4))) : v4); }
	ex = m10; // 230: s_mov_b64 exec, s[10:11]
	s106 = 0x3d4ccccdu; // 231: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 232: v_fma_mix_f32 v14, 1.0, v19, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v18 >> 16u)))); v14 = U(r0); }
	// 233: v_fma_mix_f32 v13, 1.0, v20, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v18 >> 16u)))); v13 = U(r0); }
	m106 = ex && !(F(v12) <= F(s106)); // 234: v_cmp_nle_f32_sdwa vcc, v12, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 235: v_max_f32_sdwa v4, 0, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v12)), 0.0, 1.0); v4 = U(cl); }
	// 236: v_sub_f32_e32 v17, v17, v7
	if (ex) { float r0 = esc_fsub(F(v17), F(v7)); v17 = U(r0); }
	// 237: v_fma_mix_f32 v18, v0, v14, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v18 >> 16u))); v18 = U(r0); }
	// 238: v_sub_f32_e32 v15, v15, v6
	if (ex) { float r0 = esc_fsub(F(v15), F(v6)); v15 = U(r0); }
	// 239: v_interp_p1_f32_e32 v12, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 240: v_cndmask_b32_e32 v4, 0, v4, vcc
	if (ex) { v4 = (m106 ? v4 : 0x00000000u); }
	// 241: v_fma_f32 v14, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 242: v_mac_f32_e64 v18, v13, v1 clamp
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 243: v_sub_f32_e32 v13, v16, v5
	if (ex) { float r0 = esc_fsub(F(v16), F(v5)); v13 = U(r0); }
	if (ex) v12 = iattr(0, 2); // 244: v_interp_p2_f32_e32 v12, v1, attr0.z
	// 245: v_mad_f32 v19, v4, v17, v7
	if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 246: v_mul_f32_sdwa v7, s23, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s23), F(v4)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 247: v_mad_f32 v16, 0x41700000, v18, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 248: v_mad_f32 v17, v4, v15, v6
	if (ex) { precise float r0 = F(v4) * F(v15); precise float r1 = r0 + F(v6); v17 = U(r1); }
	// 249: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 250: v_log_f32_sdwa v18, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v19))))); }
	// 251: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 252: v_cvt_u32_f32_e32 v19, v16
	if (ex) { v19 = cvt_u32(F(v16)); }
	// 253: v_mad_f32 v15, 0x41700000, v7, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 254: v_mad_f32 v16, 0x457ff000, v14, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 255: v_mul_f32_e32 v7, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v7 = U(r0); }
	// 256: v_log_f32_sdwa v14, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v17))))); }
	// 257: v_lshl_or_b32 v17, v19, 4, 1
	if (ex) { v17 = ((v19 << (0x00000004u & 31u)) | 0x00000001u); }
	// 258: v_mad_f32 v13, v4, v13, v5
	if (ex) { precise float r0 = F(v4) * F(v13); precise float r1 = r0 + F(v5); v13 = U(r1); }
	// 259: v_rcp_f32_e32 v5, v12
	if (ex) { v5 = U((1.0 / flush(F(v12)))); }
	if (ex) v6 = iattr(0, 1); // 260: v_interp_p2_f32_e32 v6, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 261: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 262: v_fma_f32 v12, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 263: v_and_b32_e32 v1, 0xfffff0ff, v17
	if (ex) { v1 = (0xfffff0ffu & v17); }
	// 264: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 265: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 266: v_fma_f32 v17, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 267: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 268: v_mul_f32_e32 v8, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v8 = U(r0); }
	// 269: v_log_f32_sdwa v11, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v13))))); }
	s106 = 0xbf4ccccdu; // 270: s_mov_b32 vcc_lo, 0xbf4ccccd
	// 271: v_mul_f32_e32 v6, v5, v6
	if (ex) { float r0 = esc_fmul(F(v5), F(v6)); v6 = U(r0); }
	// 272: v_mul_f32_e32 v13, v5, v0
	if (ex) { float r0 = esc_fmul(F(v5), F(v0)); v13 = U(r0); }
	// 273: v_mad_f32 v12, 0x437f0000, v12, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 274: v_fma_f32 v14, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 275: v_lshl_or_b32 v18, v15, 8, v1
	if (ex) { v18 = ((v15 << (0x00000008u & 31u)) | v1); }
	// 276: v_and_b32_e32 v15, 0xfff, v16
	if (ex) { v15 = (0x00000fffu & v16); }
	// 277: v_mad_f32 v16, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 278: v_add_f32_sdwa v0, vcc_lo, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(s106), F(s22)); v0 = U(r0); }
	// 279: v_mul_f32_e32 v1, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v1 = U(r0); }
	// 280: v_exp_f32_e32 v5, v8
	if (ex) { v5 = U(exp2(flush(F(v8)))); }
	// 281: v_mul_f32_e32 v7, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v7 = U(r0); }
	// 282: v_mad_f32 v17, -0.5, v6, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 283: v_mad_f32 v19, 0.5, v13, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 284: v_cvt_u32_f32_sdwa v9, v12 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v9 = (v9 & 0xff00ffffu) | ((cvt_u32(F(v12)) & 0xffu) << 16u); }
	// 285: v_mad_f32 v11, 0x437f0000, v14, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 286: v_or_b32_e32 v12, 0x8000, v18
	if (ex) { v12 = (0x00008000u | v18); }
	// 287: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 288: v_lshlrev_b32_e32 v13, 12, v15
	if (ex) { v13 = (v15 << (0x0000000cu & 31u)); }
	// 289: v_cvt_u32_f32_e32 v14, v16
	if (ex) { v14 = cvt_u32(F(v16)); }
	// 290: v_mad_f32 v0, v4, v0, 0x3f4ccccd clamp
	if (ex) { precise float r0 = F(v4) * F(v0); precise float r1 = r0 + F(0x3f4ccccdu); float cl = clamp(r1, 0.0, 1.0); v0 = U(cl); }
	// 291: v_cvt_pk_u8_f32 v1, v1, 2, 0xff000000
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000002u, 0xff000000u); }
	// 292: v_mul_f32_e32 v4, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v4 = U(r0); }
	// 293: v_exp_f32_e32 v5, v7
	if (ex) { v5 = U(exp2(flush(F(v7)))); }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 294: s_bfm_b32 vcc_lo, 4, 20
	// 295: s_load_dwordx2 s[0:1], s[18:19], 0x2a8
	s0 = ubo(13);
	s1 = ubo(14);
	// 297: v_mad_f32 v17, v3, s1, -v17
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v17)); v17 = U(r1); }
	// 298: v_mad_f32 v19, s0, v2, -v19
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 299: v_lshlrev_b32_sdwa v6, 8, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v6 = (((v9 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 300: v_cvt_u32_f32_e32 v7, v11
	if (ex) { v7 = cvt_u32(F(v11)); }
	// 301: v_and_or_b32 v8, 0xff008ff1, v12, vcc_lo
	if (ex) { v8 = ((0xff008ff1u & v12) | s106); }
	// 302: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 303: v_and_or_b32 v10, 0xfff, v14, v13
	if (ex) { v10 = ((0x00000fffu & v14) | v13); }
	// 304: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 305: v_cvt_pk_u8_f32 v1, v4, 1, v1
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000001u, v1); }
	// 306: v_mul_f32_e32 v4, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v4 = U(r0); }
	// 307: v_cvt_pkrtz_f16_f32_e32 v2, v19, v17
	if (ex) { v2 = pkrtz(F(v19), F(v17)); }
	// 308: v_and_or_b32 v3, 0xff, v7, v6
	if (ex) { v3 = ((0x000000ffu & v7) | v6); }
	// 309: v_cvt_pk_u8_f32 v5, v9, 3, v8
	if (ex) { v5 = cvt_pk_u8(F(v9), 0x00000003u, v8); }
	// 310: v_cvt_pk_u8_f32 v0, v0, 3, v10
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v10); }
	// 311: v_cvt_pk_u8_f32 v1, v4, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000000u, v1); }
	ex = m16; // 312: s_mov_b64 exec, s[16:17]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 313: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 314: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v5, 0u, 0u, 0u); // 315: exp mrt2 v5, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 316: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 317: exp mrt4 v2, v2, off, off done compr
}
