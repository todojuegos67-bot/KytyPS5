// GENERADO por tools/rn/escena/gen.py desde 0c6fa3b2c1f412b4 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s2 = 0x3d4ccccdu; // 4: s_mov_b32 s2, 0x3d4ccccd
	// 6: s_load_dwordx2 s[20:21], s[16:17], 0x94
	s20 = ubo(0);
	s21 = ubo(1);
	// 11: s_load_dword vcc_lo, s[16:17], 0x88
	s106 = ubo(2);
	// 12: s_load_dword s22, s[16:17], 0x38
	s22 = ubo(3);
	m18 = ex; // 13: s_mov_b64 s[18:19], exec
	ex = esc_exec_vivo(); // 14: s_wqm_b64 exec, exec
	if (ex) v25 = imov(1, 2, 2); // 15: v_interp_mov_f32_e32 v25, p0, attr1.z
	if (ex) v27 = imov(1, 2, 0); // 16: v_interp_mov_f32_e32 v27, p10, attr1.z
	if (ex) v17 = imov(1, 3, 2); // 17: v_interp_mov_f32_e32 v17, p0, attr1.w
	if (ex) v19 = imov(1, 3, 0); // 18: v_interp_mov_f32_e32 v19, p10, attr1.w
	if (ex) v26 = imov(1, 2, 1); // 19: v_interp_mov_f32_e32 v26, p20, attr1.z
	if (ex) v18 = imov(1, 3, 1); // 20: v_interp_mov_f32_e32 v18, p20, attr1.w
	// 21: v_fma_mix_f32 v6, 1.0, v27, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v25 >> 16u)))); v6 = U(r0); }
	// 23: v_rcp_f32_e32 v9, vcc_lo
	if (ex) { v9 = U((1.0 / flush(F(s106)))); }
	// 24: v_fma_mix_f32 v7, 1.0, v19, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v17))); v7 = U(r0); }
	// 25: v_fma_mix_f32 v4, 1.0, v26, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v25 >> 16u)))); v4 = U(r0); }
	// 26: v_fma_mix_f32 v5, 1.0, v18, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v17))); v5 = U(r0); }
	// 27: v_fma_mix_f32 v11, v0, v6, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v25 >> 16u))); v11 = U(r0); }
	// 28: v_max_f32_sdwa v6, s2, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = U(fmax_e(F(s2), F(s20))); }
	// 29: v_fma_mix_f32 v7, v0, v7, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v17)); v7 = U(r0); }
	// 30: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 31: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 32: v_mad_f32 v4, v1, v4, v11
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v11); v4 = U(r1); }
	// 33: v_rcp_f32_e32 v11, v6
	if (ex) { v11 = U((1.0 / flush(F(v6)))); }
	// 34: v_mad_f32 v5, v1, v5, v7
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v7); v5 = U(r1); }
	// 35: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	m24 = ex; // 36: s_mov_b64 s[24:25], exec
	// 37: image_sample v[6:7], v[4:5], s[4:11], s[12:15] dmask:0xa dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v4), F(v5))); if (ex) { v6 = U(r[1]); v7 = U(r[3]); } }
	// 39: v_mad_f32 v6, 2.0, s21, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s21); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 40: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 41: v_mul_f32_sdwa v6, v9, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v9), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 42: v_add_f32_e32 v6, s20, v6
	if (ex) { float r0 = esc_fadd(F(s20), F(v6)); v6 = U(r0); }
	// 43: v_add_f32_sdwa v6, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 44: v_mul_f32_e32 v15, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v15 = U(r0); }
	ex = ex && (F(s22) < F(v15)); // 45: v_cmpx_lt_f32_e32 s22, v15
	// 47: s_load_dwordx4 s[4:7], s[16:17], 0x70
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	// 49: v_mov_b32_e32 v8, s4
	if (ex) { v8 = s4; }
	// 50: v_mov_b32_e32 v10, s5
	if (ex) { v10 = s5; }
	// 51: v_mov_b32_e32 v13, s6
	if (ex) { v13 = s6; }
	ex = m24; // 52: s_mov_b64 exec, s[24:25]
	// 53: s_load_dwordx2 s[4:5], s[16:17], 0xd8
	s4 = ubo(7);
	s5 = ubo(8);
	// 55: v_mad_f32 v7, 2.0, s5, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 56: s_load_dword vcc_lo, s[16:17], 0xc8
	s106 = ubo(9);
	// 58: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	s107 = 0x3d4ccccdu; // 59: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 60: v_mov_b32_e32 v14, 0x3f4ccccd
	if (ex) { v14 = 0x3f4ccccdu; }
	// 61: v_add_f32_e32 v16, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v16 = U(r0); }
	// 62: v_max_f32_sdwa v7, vcc_hi, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s107), F(s4))); }
	// 63: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 64: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 65: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 66: v_mul_f32_sdwa v16, v6, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v6), F(v16)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 67: v_rcp_f32_e32 v6, v7
	if (ex) { v6 = U((1.0 / flush(F(v7)))); }
	// 68: v_add_f32_e32 v7, s4, v16
	if (ex) { float r0 = esc_fadd(F(s4), F(v16)); v7 = U(r0); }
	// 69: v_add_f32_sdwa v7, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 70: v_mul_f32_e32 v16, v6, v7
	if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v16 = U(r0); }
	ex = ex && (F(s22) < F(v16)); // 71: v_cmpx_lt_f32_e32 s22, v16
	// 73: s_load_dword vcc_lo, s[16:17], 0xcc
	s106 = ubo(10);
	// 74: s_load_dwordx4 s[4:7], s[16:17], 0xb0
	s4 = ubo(11);
	s5 = ubo(12);
	s6 = ubo(13);
	// 76: v_mov_b32_e32 v14, vcc_lo
	if (ex) { v14 = s106; }
	// 77: v_mov_b32_e32 v12, s4
	if (ex) { v12 = s4; }
	// 78: v_mov_b32_e32 v9, s5
	if (ex) { v9 = s5; }
	// 79: v_mov_b32_e32 v11, s6
	if (ex) { v11 = s6; }
	ex = m24; // 80: s_mov_b64 exec, s[24:25]
	// 81: s_load_dword vcc_lo, s[16:17], 0x13c
	s106 = ubo(14);
	// 82: v_fma_mix_f32 v23, 1.0, v19, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v17 >> 16u)))); v23 = U(r0); }
	if (ex) v7 = imov(3, 0, 2); // 83: v_interp_mov_f32_e32 v7, p0, attr3.x
	if (ex) v19 = imov(3, 0, 0); // 84: v_interp_mov_f32_e32 v19, p10, attr3.x
	// 86: v_rcp_f32_e32 v22, vcc_lo
	if (ex) { v22 = U((1.0 / flush(F(s106)))); }
	// 87: s_load_dwordx2 vcc, s[16:17], 0x150
	s106 = ubo(15);
	s107 = ubo(16);
	if (ex) v20 = imov(3, 0, 1); // 88: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 89: v_fma_mix_f32 v6, 1.0, v18, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v17 >> 16u)))); v6 = U(r0); }
	// 90: v_fma_mix_f32 v21, 1.0, v19, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v7 >> 16u)))); v21 = U(r0); }
	// 91: v_fma_mix_f32 v18, v0, v23, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v17 >> 16u))); v18 = U(r0); }
	// 92: v_fma_mix_f32 v17, 1.0, v19, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v7))); v17 = U(r0); }
	// 94: v_mul_f32_sdwa v23, vcc_lo, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v22)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 95: v_fma_mix_f32 v19, 1.0, v20, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v7))); v19 = U(r0); }
	// 96: v_fma_mix_f32 v22, v0, v21, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v7 >> 16u))); v22 = U(r0); }
	// 97: v_fma_mix_f32 v20, 1.0, v20, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v7 >> 16u)))); v20 = U(r0); }
	// 98: v_fma_mix_f32 v7, v0, v17, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v7)); v7 = U(r0); }
	// 99: v_mul_f32_e32 v17, vcc_hi, v23
	if (ex) { float r0 = esc_fmul(F(s107), F(v23)); v17 = U(r0); }
	// 100: v_mad_f32 v21, v1, v6, v18
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v18); v21 = U(r1); }
	if (ex) v18 = imov(3, 2, 2); // 101: v_interp_mov_f32_e32 v18, p0, attr3.z
	// 102: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 103: v_mad_f32 v23, v1, v19, v7
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v7); v23 = U(r1); }
	m106 = ex && (F(s22) < F(v17)); // 104: v_cmp_lt_f32_e32 vcc, s22, v17
	if (ex) v19 = imov(3, 2, 1); // 105: v_interp_mov_f32_e32 v19, p20, attr3.z
	// 106: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 107: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 108: v_mac_f32_e32 v22, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v20 = imov(3, 2, 0); // 109: v_interp_mov_f32_e32 v20, p10, attr3.z
	s20 = 0x3f800000u; // 110: s_mov_b32 s20, 1.0
	bool c111 = subgroupAny(m106); // 112: s_cbranch_vccz 180 (por carril: de la ola, como el emulador)
	if (c111) {
		// 113: v_fma_mix_f32 v6, 1.0, v27, -v25 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v25))); v6 = U(r0); }
		// 115: s_load_dword s10, s[8:9], 0x300
		s10 = ubo(17);
		// 116: s_load_dwordx2 vcc, s[16:17], 0x140
		s106 = ubo(18);
		s107 = ubo(19);
		// 118: v_mad_f32 v7, s10, vcc_hi, v5
		if (ex) { precise float r0 = F(s10) * F(s107); precise float r1 = r0 + F(v5); v7 = U(r1); }
		if (ex) v28 = imov(3, 1, 0); // 120: v_interp_mov_f32_e32 v28, p10, attr3.y
		if (ex) v27 = imov(3, 1, 1); // 121: v_interp_mov_f32_e32 v27, p20, attr3.y
		// 122: v_fma_mix_f32 v34, 1.0, v19, -v18 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v18))); v34 = U(r0); }
		if (ex) v31 = imov(2, 0, 2); // 123: v_interp_mov_f32_e32 v31, p0, attr2.x
		if (ex) v29 = imov(1, 1, 2); // 124: v_interp_mov_f32_e32 v29, p0, attr1.y
		// 125: v_fma_mix_f32 v24, 1.0, v26, -v25 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v25))); v24 = U(r0); }
		// 126: v_fma_mix_f32 v26, 1.0, v20, -v18 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v18))); v26 = U(r0); }
		if (ex) v30 = imov(1, 1, 1); // 127: v_interp_mov_f32_e32 v30, p20, attr1.y
		// 128: v_cvt_f32_i32_e32 v31, v31
		if (ex) { v31 = U(float(int(v31))); }
		// 129: v_fma_mix_f32 v38, v0, v6, v25 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v25)); v38 = U(r0); }
		// 130: v_mad_f32 v6, s10, vcc_lo, v4
		if (ex) { precise float r0 = F(s10) * F(s106); precise float r1 = r0 + F(v4); v6 = U(r1); }
		if (ex) v25 = imov(3, 1, 2); // 131: v_interp_mov_f32_e32 v25, p0, attr3.y
		// 132: v_fma_mix_f32 v26, v0, v26, v18 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v18)); v26 = U(r0); }
		// 133: s_load_dwordx2 vcc, s[16:17], 0x120
		s106 = ubo(20);
		s107 = ubo(21);
		// 134: v_fma_mix_f32 v36, 1.0, v30, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v29))); v36 = U(r0); }
		// 136: image_sample v[6:7], v[6:7], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 137: v_fma_mix_f32 v33, 1.0, v28, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v25 >> 16u)))); v33 = U(r0); }
		// 138: v_fma_mix_f32 v32, 1.0, v27, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v25 >> 16u)))); v32 = U(r0); }
		// 139: v_mac_f32_e32 v26, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 140: v_fma_mix_f32 v28, 1.0, v28, -v25 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v25))); v28 = U(r0); }
		// 141: v_fma_mix_f32 v27, 1.0, v27, -v25 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v25))); v27 = U(r0); }
		// 142: v_fma_mix_f32 v39, v0, v33, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32((v25 >> 16u))); v39 = U(r0); }
		// 143: v_fma_mix_f32 v37, 1.0, v30, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v29 >> 16u)))); v37 = U(r0); }
		// 144: v_mul_f32_e32 v34, v23, v26
		if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v34 = U(r0); }
		// 145: v_mac_f32_e32 v38, v24, v1
		if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 146: v_fma_mix_f32 v24, v0, v28, v25 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v25)); v24 = U(r0); }
		// 147: v_mac_f32_e32 v39, v32, v1
		if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
		if (ex) v28 = imov(1, 1, 0); // 148: v_interp_mov_f32_e32 v28, p10, attr1.y
		// 149: s_load_dwordx2 s[24:25], s[16:17], 0x110
		s24 = ubo(22);
		s25 = ubo(23);
		// 150: s_load_dwordx4 s[28:31], s[16:17], 0x100
		s28 = ubo(24);
		s29 = ubo(25);
		s30 = ubo(26);
		// 151: v_mac_f32_e32 v24, v27, v1
		if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
		// 152: v_mac_f32_e64 v34, -v22, v39
		if (ex) { precise float r0 = (-F(v22)) * F(v39); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 153: v_fma_mix_f32 v35, 1.0, v28, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v29))); v35 = U(r0); }
		// 154: v_fma_mix_f32 v32, 1.0, v28, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v29 >> 16u)))); v32 = U(r0); }
		// 155: v_mul_f32_e32 v25, v21, v39
		if (ex) { float r0 = esc_fmul(F(v21), F(v39)); v25 = U(r0); }
		// 156: v_mul_f32_e32 v27, v22, v24
		if (ex) { float r0 = esc_fmul(F(v22), F(v24)); v27 = U(r0); }
		// 157: v_mul_f32_e32 v30, v31, v34
		if (ex) { float r0 = esc_fmul(F(v31), F(v34)); v30 = U(r0); }
		// 158: v_fma_mix_f32 v33, v0, v35, v29 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v29)); v33 = U(r0); }
		// 159: v_fma_mix_f32 v32, v0, v32, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v32), f16tof32((v29 >> 16u))); v32 = U(r0); }
		// 160: v_mac_f32_e64 v25, -v23, v24
		if (ex) { precise float r0 = (-F(v23)) * F(v24); precise float r1 = r0 + F(v25); v25 = U(r1); }
		// 161: v_mac_f32_e64 v27, -v21, v26
		if (ex) { precise float r0 = (-F(v21)) * F(v26); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 162: s_load_dword s20, s[16:17], 0x130
		s20 = ubo(27);
		// 163: v_mac_f32_e32 v33, v36, v1
		if (ex) { precise float r0 = F(v36) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 164: v_mac_f32_e32 v32, v37, v1
		if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 165: v_mul_f32_e32 v28, v31, v25
		if (ex) { float r0 = esc_fmul(F(v31), F(v25)); v28 = U(r0); }
		// 166: v_mul_f32_e32 v29, v31, v27
		if (ex) { float r0 = esc_fmul(F(v31), F(v27)); v29 = U(r0); }
		// 168: v_mad_f32 v6, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 169: v_mad_f32 v31, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
		// 170: v_mul_f32_e32 v34, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v34 = U(r0); }
		// 171: v_mul_f32_e32 v6, vcc_lo, v6
		if (ex) { float r0 = esc_fmul(F(s106), F(v6)); v6 = U(r0); }
		// 172: v_mul_f32_e32 v7, vcc_lo, v31
		if (ex) { float r0 = esc_fmul(F(s106), F(v31)); v7 = U(r0); }
		// 173: v_mac_f32_e32 v34, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 174: v_mul_f32_e32 v31, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v31 = U(r0); }
		// 175: v_sub_f32_e32 v34, 1.0, v34
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
		// 176: v_mac_f32_e32 v31, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 177: v_max_f32_e32 v34, 0, v34
		if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
		// 178: v_sqrt_f32_e32 v34, v34
		if (ex) { v34 = U(sqrt(flush(F(v34)))); }
		// 179: v_add_f32_e32 v34, 0x358637bd, v34
		if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v34)); v34 = U(r0); }
		// 180: v_mac_f32_e32 v31, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 181: v_rsq_f32_e32 v31, v31
		if (ex) { v31 = U(inversesqrt(flush(F(v31)))); }
		// 182: v_mad_f32 v35, v34, v31, -1.0
		if (ex) { precise float r0 = F(v34) * F(v31); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
		// 183: v_mul_f32_e32 v34, vcc_hi, v31
		if (ex) { float r0 = esc_fmul(F(s107), F(v31)); v34 = U(r0); }
		// 184: v_mad_f32 v31, vcc_hi, v35, 1.0
		if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + F(0x3f800000u); v31 = U(r1); }
		// 185: s_load_dwordx2 vcc, s[8:9], 0x2d0
		s106 = ubo(28);
		s107 = ubo(29);
		// 187: v_add_f32_e32 v25, vcc_lo, v33
		if (ex) { float r0 = esc_fadd(F(s106), F(v33)); v25 = U(r0); }
		// 188: v_add_f32_e32 v32, vcc_hi, v32
		if (ex) { float r0 = esc_fadd(F(s107), F(v32)); v32 = U(r0); }
		// 189: v_mul_f32_e32 v33, v34, v7
		if (ex) { float r0 = esc_fmul(F(v34), F(v7)); v33 = U(r0); }
		// 190: v_mul_f32_e32 v34, v34, v6
		if (ex) { float r0 = esc_fmul(F(v34), F(v6)); v34 = U(r0); }
		// 191: v_sub_f32_e32 v6, vcc_lo, v25
		if (ex) { float r0 = esc_fsub(F(s106), F(v25)); v6 = U(r0); }
		// 192: s_load_dword vcc_lo, s[8:9], 0x2d8
		s106 = ubo(30);
		// 193: v_sub_f32_e32 v7, vcc_hi, v32
		if (ex) { float r0 = esc_fsub(F(s107), F(v32)); v7 = U(r0); }
		// 195: v_add_f32_e32 v36, vcc_lo, v38
		if (ex) { float r0 = esc_fadd(F(s106), F(v38)); v36 = U(r0); }
		// 196: v_mul_f32_e32 v27, v24, v34
		if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v27 = U(r0); }
		// 197: v_mul_f32_e32 v25, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v25 = U(r0); }
		// 198: v_mul_f32_e32 v32, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v32 = U(r0); }
		// 199: v_mul_f32_e32 v26, v26, v34
		if (ex) { float r0 = esc_fmul(F(v26), F(v34)); v26 = U(r0); }
		// 200: v_sub_f32_e32 v36, vcc_lo, v36
		if (ex) { float r0 = esc_fsub(F(s106), F(v36)); v36 = U(r0); }
		// 201: v_mac_f32_e32 v27, v33, v30
		if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 202: v_mac_f32_e32 v25, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v25); v25 = U(r1); }
		// 203: v_mac_f32_e32 v32, v33, v29
		if (ex) { precise float r0 = F(v33) * F(v29); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 204: v_mad_f32 v35, v28, v33, v26
		if (ex) { precise float r0 = F(v28) * F(v33); precise float r1 = r0 + F(v26); v35 = U(r1); }
		// 205: s_load_dword vcc_lo, s[16:17], 0x118
		s106 = ubo(31);
		// 206: v_mac_f32_e32 v27, v31, v21
		if (ex) { precise float r0 = F(v31) * F(v21); precise float r1 = r0 + F(v27); v27 = U(r1); }
		// 207: v_mac_f32_e32 v25, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v25); v25 = U(r1); }
		// 209: v_sub_f32_sdwa v37, vcc_lo, s25 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s25)); v37 = U(r0); }
		// 210: v_mac_f32_e32 v35, v31, v22
		if (ex) { precise float r0 = F(v31) * F(v22); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 211: v_mad_f32 v31, v23, v31, v32
		if (ex) { precise float r0 = F(v23) * F(v31); precise float r1 = r0 + F(v32); v31 = U(r1); }
		// 212: v_mul_f32_e32 v29, v27, v27
		if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v29 = U(r0); }
		// 213: v_rsq_f32_e32 v32, v25
		if (ex) { v32 = U(inversesqrt(flush(F(v25)))); }
		// 214: v_rcp_f32_e32 v37, v37
		if (ex) { v37 = U((1.0 / flush(F(v37)))); }
		// 215: s_load_dword vcc_lo, s[8:9], 0x970
		s106 = ubo(32);
		// 217: v_mul_f32_sdwa v38, vcc_lo, s28 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s28)); v38 = U(r0); }
		// 218: v_mac_f32_e32 v29, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 219: v_mul_f32_e32 v34, v32, v6
		if (ex) { float r0 = esc_fmul(F(v32), F(v6)); v34 = U(r0); }
		// 220: v_mul_f32_e32 v7, v32, v7
		if (ex) { float r0 = esc_fmul(F(v32), F(v7)); v7 = U(r0); }
		// 221: v_mul_f32_e32 v6, v32, v36
		if (ex) { float r0 = esc_fmul(F(v32), F(v36)); v6 = U(r0); }
		// 222: v_mul_f32_sdwa v26, vcc_lo, s29 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s29)); v26 = U(r0); }
		// 223: v_mac_f32_e32 v29, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 224: v_mul_f32_e32 v30, v27, v34
		if (ex) { float r0 = esc_fmul(F(v27), F(v34)); v30 = U(r0); }
		// 225: v_mul_f32_sdwa v25, vcc_lo, s30 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s30)); v25 = U(r0); }
		// 226: v_rsq_f32_e32 v27, v29
		if (ex) { v27 = U(inversesqrt(flush(F(v29)))); }
		// 227: v_mac_f32_e32 v30, v7, v31
		if (ex) { precise float r0 = F(v7) * F(v31); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 228: v_mac_f32_e32 v30, v6, v35
		if (ex) { precise float r0 = F(v6) * F(v35); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 229: v_mul_f32_e32 v6, v27, v30
		if (ex) { float r0 = esc_fmul(F(v27), F(v30)); v6 = U(r0); }
		// 230: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 231: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 232: v_mul_f32_e32 v6, s24, v6
		if (ex) { float r0 = esc_fmul(F(s24), F(v6)); v6 = U(r0); }
		// 233: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 234: v_add_f32_sdwa v6, -s25, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s25)), (-F(v6))); v6 = U(r0); }
		// 235: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 236: v_mul_f32_sdwa v7, v37, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v37), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 237: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 238: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 239: v_mul_f32_e32 v27, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v27 = U(r0); }
		// 240: v_mul_f32_e32 v7, v38, v27
		if (ex) { float r0 = esc_fmul(F(v38), F(v27)); v7 = U(r0); }
		// 241: v_mul_f32_e32 v6, v26, v27
		if (ex) { float r0 = esc_fmul(F(v26), F(v27)); v6 = U(r0); }
		// 242: v_mul_f32_e32 v24, v25, v27
		if (ex) { float r0 = esc_fmul(F(v25), F(v27)); v24 = U(r0); }
	}
	// 243: v_mul_f32_e32 v25, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v25 = U(r0); }
	m0 = ex; // 244: s_mov_b64 s[0:1], exec
	// 245: v_mac_f32_e32 v25, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 246: v_mac_f32_e32 v25, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 247: v_rsq_f32_e32 v28, v25
	if (ex) { v28 = U(inversesqrt(flush(F(v25)))); }
	// 248: v_mul_f32_e32 v26, v28, v21
	if (ex) { float r0 = esc_fmul(F(v28), F(v21)); v26 = U(r0); }
	// 249: v_mul_f32_e32 v27, v28, v22
	if (ex) { float r0 = esc_fmul(F(v28), F(v22)); v27 = U(r0); }
	// 250: v_mul_f32_e32 v25, v28, v23
	if (ex) { float r0 = esc_fmul(F(v28), F(v23)); v25 = U(r0); }
	// 251: v_mad_f32 v29, |v28|, |v23|, |v26|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v23)); precise float r1 = r0 + abs(F(v26)); v29 = U(r1); }
	// 252: v_mac_f32_e64 v29, |v22|, |v28|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v28)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 253: v_rcp_f32_e32 v29, v29
	if (ex) { v29 = U((1.0 / flush(F(v29)))); }
	// 254: v_mul_f32_e32 v27, v29, v27
	if (ex) { float r0 = esc_fmul(F(v29), F(v27)); v27 = U(r0); }
	// 255: v_mul_f32_e32 v28, v29, v26
	if (ex) { float r0 = esc_fmul(F(v29), F(v26)); v28 = U(r0); }
	// 256: v_mul_f32_e32 v26, v29, v25
	if (ex) { float r0 = esc_fmul(F(v29), F(v25)); v26 = U(r0); }
	// 257: v_mov_b32_e32 v25, v28
	if (ex) { v25 = v28; }
	ex = ex && !(F(v27) >= F(0x00000000u)); // 258: v_cmpx_nge_f32_sdwa v27, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v28)); // 260: v_cmp_le_f32_e32 vcc, 0, v28
	// 261: v_add_f32_sdwa v25, -1.0, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v26))); v25 = U(r0); }
	// 262: v_add_f32_sdwa v27, -1.0, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v28))); v27 = U(r0); }
	// 263: v_cndmask_b32_sdwa v25, v25, -v25, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? U((-F(v25))) : v25); }
	m106 = ex && (F(0x00000000u) <= F(v26)); // 264: v_cmp_le_f32_e32 vcc, 0, v26
	// 265: v_cndmask_b32_sdwa v26, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v26 = (m106 ? U((-F(v27))) : v27); }
	ex = m0; // 266: s_mov_b64 exec, s[0:1]
	// 267: v_add_f32_sdwa v27, |v21|, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v21)), abs(F(v23))); v27 = U(r0); }
	// 268: v_add_f32_sdwa v27, v27, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v27), abs(F(v22))); v27 = U(r0); }
	// 269: v_rcp_f32_e32 v28, v27
	if (ex) { v28 = U((1.0 / flush(F(v27)))); }
	// 270: v_mul_f32_e32 v22, v28, v22
	if (ex) { float r0 = esc_fmul(F(v28), F(v22)); v22 = U(r0); }
	// 271: v_mul_f32_e32 v27, v28, v21
	if (ex) { float r0 = esc_fmul(F(v28), F(v21)); v27 = U(r0); }
	// 272: v_mul_f32_e32 v23, v28, v23
	if (ex) { float r0 = esc_fmul(F(v28), F(v23)); v23 = U(r0); }
	// 273: v_mov_b32_e32 v21, v27
	if (ex) { v21 = v27; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 274: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v27)); // 276: v_cmp_le_f32_e32 vcc, 0, v27
	// 277: v_add_f32_sdwa v21, -1.0, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v23))); v21 = U(r0); }
	// 278: v_add_f32_sdwa v22, -1.0, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v27))); v22 = U(r0); }
	// 279: v_cndmask_b32_sdwa v21, v21, -v21, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v21))) : v21); }
	m106 = ex && (F(0x00000000u) <= F(v23)); // 280: v_cmp_le_f32_e32 vcc, 0, v23
	// 281: v_cndmask_b32_sdwa v23, v22, -v22, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? U((-F(v22))) : v22); }
	ex = m0; // 282: s_mov_b64 exec, s[0:1]
	// 284: v_fma_f32 v23, 0.5, v23, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v23), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 285: v_fma_mix_f32 v22, 1.0, v20, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v18 >> 16u)))); v22 = U(r0); }
	// 286: v_fma_f32 v20, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	m106 = ex && !(F(v17) <= F(s22)); // 287: v_cmp_nle_f32_sdwa vcc, v17, s22 src0_sel:DWORD src1_sel:DWORD
	// 288: v_fma_mix_f32 v19, 1.0, v19, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v18 >> 16u)))); v19 = U(r0); }
	// 289: v_mad_f32 v21, 0x437f0000, v23, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 290: v_fma_f32 v23, 0.5, v26, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v26), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 291: v_mad_f32 v20, 0x437f0000, v20, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 292: v_fma_mix_f32 v27, v0, v22, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v18 >> 16u))); v27 = U(r0); }
	// 293: v_interp_p1_f32_e32 v18, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 294: v_cvt_u32_f32_sdwa v21, v21 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v21 = (v21 & 0xff00ffffu) | ((cvt_u32(F(v21)) & 0xffu) << 16u); }
	// 295: v_mad_f32 v22, 0x457ff000, v23, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	s10 = 0x3f4ccccdu; // 296: s_mov_b32 s10, 0x3f4ccccd
	// 297: v_mac_f32_e64 v27, v19, v1 clamp
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v27); float cl = clamp(r1, 0.0, 1.0); v27 = U(cl); }
	if (ex) v18 = iattr(0, 2); // 298: v_interp_p2_f32_e32 v18, v1, attr0.z
	// 299: v_lshlrev_b32_sdwa v21, 8, v21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v21 = (((v21 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 300: v_cvt_u32_f32_e32 v26, v22
	if (ex) { v26 = cvt_u32(F(v22)); }
	// 301: v_fma_f32 v22, 0.5, v25, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v25), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 302: v_cvt_u32_f32_e32 v25, v20
	if (ex) { v25 = cvt_u32(F(v20)); }
	// 303: v_rcp_f32_e32 v20, v18
	if (ex) { v20 = U((1.0 / flush(F(v18)))); }
	// 304: v_mad_f32 v23, 0x457ff000, v22, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 305: v_interp_p1_f32_e32 v22, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 306: v_and_or_b32 v18, 0xff, v25, v21
	if (ex) { v18 = ((0x000000ffu & v25) | v21); }
	// 307: v_cndmask_b32_e32 v21, 0, v17, vcc
	if (ex) { v21 = (m106 ? v17 : 0x00000000u); }
	m106 = ex && !(F(v15) <= F(s22)); // 308: v_cmp_nle_f32_sdwa vcc, v15, s22 src0_sel:DWORD src1_sel:DWORD
	// 309: v_and_b32_e32 v17, 0xfff, v26
	if (ex) { v17 = (0x00000fffu & v26); }
	if (ex) v22 = iattr(0, 0); // 310: v_interp_p2_f32_e32 v22, v1, attr0.x
	// 311: v_cvt_u32_f32_e32 v23, v23
	if (ex) { v23 = cvt_u32(F(v23)); }
	// 312: v_mul_f32_e32 v7, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v7 = U(r0); }
	// 313: v_cndmask_b32_e32 v15, 0, v15, vcc
	if (ex) { v15 = (m106 ? v15 : 0x00000000u); }
	m106 = ex && !(F(v16) <= F(s22)); // 314: v_cmp_nle_f32_sdwa vcc, v16, s22 src0_sel:DWORD src1_sel:DWORD
	// 315: v_mul_f32_e32 v22, v20, v22
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); v22 = U(r0); }
	// 316: v_lshlrev_b32_e32 v26, 12, v17
	if (ex) { v26 = (v17 << (0x0000000cu & 31u)); }
	// 317: v_mul_f32_e32 v17, 0x3a83126f, v7
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v7)); v17 = U(r0); }
	// 318: v_interp_p1_f32_e32 v25, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 319: v_mul_f32_e32 v0, v6, v21
	if (ex) { float r0 = esc_fmul(F(v6), F(v21)); v0 = U(r0); }
	// 321: image_sample v[4:6], v[4:5], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 322: v_mad_f32 v19, 0.5, v22, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 323: v_cndmask_b32_e32 v16, 0, v16, vcc
	if (ex) { v16 = (m106 ? v16 : 0x00000000u); }
	// 324: s_load_dwordx2 vcc, s[8:9], 0x2a8
	s106 = ubo(33);
	s107 = ubo(34);
	// 325: v_and_or_b32 v7, 0xfff, v23, v26
	if (ex) { v7 = ((0x00000fffu & v23) | v26); }
	// 326: v_add_f32_sdwa v23, -1.0, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s20)); v23 = U(r0); }
	// 328: v_mad_f32 v19, vcc_lo, v2, -v19
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 329: s_load_dword vcc_lo, s[16:17], 0x20
	s106 = ubo(35);
	// 330: s_load_dwordx4 s[20:23], s[16:17], 0x50
	s20 = ubo(36);
	s21 = ubo(37);
	s22 = ubo(38);
	if (ex) v25 = iattr(0, 1); // 331: v_interp_p2_f32_e32 v25, v1, attr0.y
	// 332: v_mad_f32 v23, v21, v23, 1.0
	if (ex) { precise float r0 = F(v21) * F(v23); precise float r1 = r0 + F(0x3f800000u); v23 = U(r1); }
	// 333: v_mul_f32_e32 v1, v24, v21
	if (ex) { float r0 = esc_fmul(F(v24), F(v21)); v1 = U(r0); }
	// 334: v_mul_f32_e32 v21, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v21 = U(r0); }
	// 335: v_mad_f32 v0, 0x41700000, v27, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 336: v_mul_f32_e32 v24, v20, v25
	if (ex) { float r0 = esc_fmul(F(v20), F(v25)); v24 = U(r0); }
	// 337: v_mul_f32_e32 v23, 0x437f0000, v23
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v23)); v23 = U(r0); }
	// 338: v_mul_f32_e32 v22, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v22 = U(r0); }
	// 339: v_cvt_pkrtz_f16_f32_e32 v1, v17, v21
	if (ex) { v1 = pkrtz(F(v17), F(v21)); }
	// 340: v_cvt_u32_f32_e32 v2, v0
	if (ex) { v2 = cvt_u32(F(v0)); }
	// 341: v_mad_f32 v24, -0.5, v24, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 342: v_cvt_pk_u8_f32 v0, v23, 3, 0
	if (ex) { v0 = cvt_pk_u8(F(v23), 0x00000003u, 0x00000000u); }
	// 343: v_lshl_or_b32 v20, v2, 4, 0x8001
	if (ex) { v20 = ((v2 << (0x00000004u & 31u)) | 0x00008001u); }
	// 344: v_mad_f32 v24, v3, vcc_hi, -v24
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	s107 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 345: s_bfm_b32 vcc_hi, 4, 20
	// 346: v_cvt_pkrtz_f16_f32_e64 v2, v22, 0
	if (ex) { v2 = pkrtz(F(v22), F(0x00000000u)); }
	// 347: v_and_or_b32 v22, 0xff0080f1, v20, vcc_hi
	if (ex) { v22 = ((0xff0080f1u & v20) | s107); }
	// 348: v_cvt_pkrtz_f16_f32_e32 v3, v19, v24
	if (ex) { v3 = pkrtz(F(v19), F(v24)); }
	// 350: v_mul_f32_sdwa v19, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v19 = U(r0); }
	// 351: s_load_dword vcc_lo, s[16:17], 0x60
	s106 = ubo(39);
	// 353: v_sub_f32_sdwa v17, s10, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s10), F(s106)); v17 = U(r0); }
	// 354: v_med3_f32 v21, 1.0, v19, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v19), F(0x00000000u)), 0.0, 1.0); v21 = U(cl); }
	// 355: v_mad_f32 v23, v15, v17, vcc_lo
	if (ex) { precise float r0 = F(v15) * F(v17); precise float r1 = r0 + F(s106); v23 = U(r1); }
	// 356: v_cvt_pk_u8_f32 v17, 0, 3, v22
	if (ex) { v17 = cvt_pk_u8(F(0x00000000u), 0x00000003u, v22); }
	// 357: v_mad_f32 v20, 0x41700000, v21, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 359: v_mul_f32_e32 v21, s20, v4
	if (ex) { float r0 = esc_fmul(F(s20), F(v4)); v21 = U(r0); }
	// 360: v_mac_f32_e64 v13, s22, -v6
	if (ex) { precise float r0 = F(s22) * (-F(v6)); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 361: v_mul_f32_e32 v6, s22, v6
	if (ex) { float r0 = esc_fmul(F(s22), F(v6)); v6 = U(r0); }
	// 362: v_mac_f32_e64 v8, -s20, v4
	if (ex) { precise float r0 = (-F(s20)) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 363: v_mac_f32_e64 v10, s21, -v5
	if (ex) { precise float r0 = F(s21) * (-F(v5)); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 364: v_cvt_u32_f32_e32 v19, v20
	if (ex) { v19 = cvt_u32(F(v20)); }
	// 365: v_sub_f32_e32 v14, v14, v23
	if (ex) { float r0 = esc_fsub(F(v14), F(v23)); v14 = U(r0); }
	// 366: v_mac_f32_e32 v6, v13, v15
	if (ex) { precise float r0 = F(v13) * F(v15); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 367: v_mac_f32_e32 v21, v8, v15
	if (ex) { precise float r0 = F(v8) * F(v15); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 368: v_mac_f32_e64 v23, v14, v16 clamp
	if (ex) { precise float r0 = F(v14) * F(v16); precise float r1 = r0 + F(v23); float cl = clamp(r1, 0.0, 1.0); v23 = U(cl); }
	// 369: v_sub_f32_e32 v11, v11, v6
	if (ex) { float r0 = esc_fsub(F(v11), F(v6)); v11 = U(r0); }
	// 370: v_lshl_or_b32 v14, v19, 16, v18
	if (ex) { v14 = ((v19 << (0x00000010u & 31u)) | v18); }
	// 371: v_mul_f32_e32 v18, s21, v5
	if (ex) { float r0 = esc_fmul(F(s21), F(v5)); v18 = U(r0); }
	// 372: v_mac_f32_e32 v6, v11, v16
	if (ex) { precise float r0 = F(v11) * F(v16); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 373: v_and_b32_e32 v19, 0xf0ffffff, v14
	if (ex) { v19 = (0xf0ffffffu & v14); }
	// 374: v_mac_f32_e32 v18, v10, v15
	if (ex) { precise float r0 = F(v10) * F(v15); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 375: v_sub_f32_e32 v10, v12, v21
	if (ex) { float r0 = esc_fsub(F(v12), F(v21)); v10 = U(r0); }
	// 376: v_mul_f32_e32 v14, 0x437f0000, v23
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v23)); v14 = U(r0); }
	// 377: v_log_f32_sdwa v6, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v6))))); }
	// 378: v_sub_f32_e32 v9, v9, v18
	if (ex) { float r0 = esc_fsub(F(v9), F(v18)); v9 = U(r0); }
	// 379: v_mac_f32_e32 v21, v10, v16
	if (ex) { precise float r0 = F(v10) * F(v16); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 380: v_cvt_pk_u8_f32 v14, v14, 3, v7
	if (ex) { v14 = cvt_pk_u8(F(v14), 0x00000003u, v7); }
	// 381: v_mul_f32_e32 v6, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v6 = U(r0); }
	// 382: v_mac_f32_e32 v18, v9, v16
	if (ex) { precise float r0 = F(v9) * F(v16); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 383: v_log_f32_sdwa v8, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v21))))); }
	// 384: v_exp_f32_e32 v9, v6
	if (ex) { v9 = U(exp2(flush(F(v6)))); }
	// 385: v_log_f32_sdwa v7, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v18))))); }
	// 386: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 387: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 388: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 389: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 390: v_mul_f32_e32 v6, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v6 = U(r0); }
	// 391: v_mul_f32_e32 v8, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v8 = U(r0); }
	// 392: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 393: v_cvt_pk_u8_f32 v0, v8, 2, v0
	if (ex) { v0 = cvt_pk_u8(F(v8), 0x00000002u, v0); }
	// 394: v_cvt_pk_u8_f32 v0, v7, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v7), 0x00000001u, v0); }
	// 395: v_cvt_pk_u8_f32 v0, v6, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v6), 0x00000000u, v0); }
	ex = m18; // 396: s_mov_b64 exec, s[18:19]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 397: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v14, 0u, 0u, 0u); // 398: exp mrt1 v14, off, off, off
	if (ex) mrt2 = uvec4(v17, 0u, 0u, 0u); // 399: exp mrt2 v17, off, off, off
	if (ex) mrt3 = uvec4(v19, 0u, 0u, 0u); // 400: exp mrt3 v19, off, off, off
	if (ex) mrt4 = uvec4(v3, 0u, 0u, 0u); // 401: exp mrt4 v3, v3, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 402: exp mrt5 v1, v1, v2, v2 done compr
}
