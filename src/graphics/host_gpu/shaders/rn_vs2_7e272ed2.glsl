// GENERADO por tr.py desde vs-7e272ed27b8eb7f0 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
// Por carril, operacion por operacion (v_mad/v_mac sin fusionar: precise; v_fma: fma).
void vs2_main(uint vid) {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true, scc = false;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = vid;
	v8 = 0u;
	s10 = ubo(32);
	uint p0 = 0u;
	vec4 pos = vec4(0.0, 0.0, 0.0, 1.0);
	if (ex) v4 = (s10 & 0xffffu) + v8; // 14: v_add_nc_u32_sdwa v4, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	m32 = ex; // 18: s_mov_b64 s[32:33], exec
	// 23: s_load_dword s28, s[22:23], 0x528
	s28 = camu(0x528);
	// 24: s_load_dword s29, s[22:23], 0x538
	s29 = camu(0x538);
	// 25: s_load_dwordx2 s[20:21], s[22:23], 0x520
	s20 = camu(0x520);
	s21 = camu(0x524);
	// 26: s_load_dwordx2 vcc, s[22:23], 0x530
	s106 = camu(0x530);
	s107 = camu(0x534);
	// 29: buffer_load_format_xyzw v[14:17], v5, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(20, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 30: buffer_load_dwordx4 v[0:3], v4, s[12:15], 0 idxen offset:32
	if (ex) v0 = ubo(16);
	if (ex) v1 = ubo(17);
	if (ex) v2 = ubo(18);
	if (ex) v3 = ubo(19);
	// 31: buffer_load_dwordx4 v[10:13], v4, s[12:15], 0 idxen offset:16
	if (ex) v10 = ubo(12);
	if (ex) v11 = ubo(13);
	if (ex) v12 = ubo(14);
	if (ex) v13 = ubo(15);
	// 32: buffer_load_dwordx4 v[6:9], v4, s[12:15], 0 idxen
	if (ex) v6 = ubo(8);
	if (ex) v7 = ubo(9);
	if (ex) v8 = ubo(10);
	if (ex) v9 = ubo(11);
	// 33: buffer_load_format_xyz v[18:20], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(24, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 34: buffer_load_format_xy v[21:22], v5, s[16:19], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v5, 0u); v21 = t[0]; v22 = t[1]; }
	// 36: v_mad_f32 v23, v2, v16, v3
	if (ex) { precise float r0 = F(v2) * F(v16); precise float r1 = r0 + F(v3); v23 = U(r1); }
	// 38: v_mad_f32 v24, v12, v16, v13
	if (ex) { precise float r0 = F(v12) * F(v16); precise float r1 = r0 + F(v13); v24 = U(r1); }
	// 40: v_mad_f32 v16, v8, v16, v9
	if (ex) { precise float r0 = F(v8) * F(v16); precise float r1 = r0 + F(v9); v16 = U(r1); }
	// 42: v_mad_f32 v4, v8, v20, v9
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v9); v4 = U(r1); }
	// 43: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 44: v_mac_f32_e32 v23, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 45: v_mac_f32_e32 v24, v15, v11
	if (ex) { precise float r0 = F(v15) * F(v11); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 46: v_mac_f32_e32 v16, v15, v7
	if (ex) { precise float r0 = F(v15) * F(v7); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 47: v_mad_f32 v12, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v12 = U(r1); }
	// 48: v_mad_f32 v9, v7, v19, v4
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v4); v9 = U(r1); }
	// 49: v_mad_f32 v5, v0, v14, v23
	if (ex) { precise float r0 = F(v0) * F(v14); precise float r1 = r0 + F(v23); v5 = U(r1); }
	// 50: v_mad_f32 v7, v10, v14, v24
	if (ex) { precise float r0 = F(v10) * F(v14); precise float r1 = r0 + F(v24); v7 = U(r1); }
	// 51: v_mad_f32 v8, v6, v14, v16
	if (ex) { precise float r0 = F(v6) * F(v14); precise float r1 = r0 + F(v16); v8 = U(r1); }
	// 52: v_mac_f32_e32 v13, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 53: v_mac_f32_e32 v12, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 54: v_mad_f32 v3, v5, s28, s29
	if (ex) { precise float r0 = F(v5) * F(s28); precise float r1 = r0 + F(s29); v3 = U(r1); }
	// 55: v_mad_f32 v2, v7, s21, vcc_hi
	if (ex) { precise float r0 = F(v7) * F(s21); precise float r1 = r0 + F(s107); v2 = U(r1); }
	// 56: v_mad_f32 v1, v8, s20, vcc_lo
	if (ex) { precise float r0 = F(v8) * F(s20); precise float r1 = r0 + F(s106); v1 = U(r1); }
	// 57: v_mad_f32 v11, v10, v18, v13
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v13); v11 = U(r1); }
	// 58: v_mac_f32_e32 v9, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 59: v_mac_f32_e32 v12, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v12); v12 = U(r1); }
	ex = ex && (F(0x3f800000u) > F(v3)); // 60: v_cmpx_gt_f32_e32 1.0, v3
	ex = ex && (F(0x00000000u) < F(v3)); // 61: v_cmpx_lt_f32_e32 0, v3
	ex = ex && (F(0x3f800000u) > F(v2)); // 62: v_cmpx_gt_f32_e32 1.0, v2
	ex = ex && (F(0x00000000u) < F(v2)); // 63: v_cmpx_lt_f32_e32 0, v2
	ex = ex && (F(0x3f800000u) > F(v1)); // 64: v_cmpx_gt_f32_e32 1.0, v1
	ex = ex && (F(0x00000000u) < F(v1)); // 65: v_cmpx_lt_f32_e32 0, v1
	// 66: s_cbranch_execz 5  (por carril: no-op)
	// 69: image_sample_lz v[1:3], v[1:3], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_3D
	if (ex) { vec4 r = tex0(vec3(F(v1), F(v2), F(v3))); v1 = U(r[0]); v2 = U(r[1]); v3 = U(r[2]); }
	ex = m32 && !ex; // 70: s_andn2_b64 exec, s[32:33], exec
	// 71: s_cbranch_execz 63  (por carril: no-op)
	// 72: s_load_dword vcc_lo, s[22:23], 0x310
	s106 = camu(0x310);
	scc = ((s106 >> 10u) & 1u) != 0u; // 74: s_bitcmp1_b32 vcc_lo, 10
	// 75: s_cbranch_scc0 45
	if (scc) {
		// 76: s_load_dwordx4 s[28:31], s[22:23], 0x510
		s28 = camu(0x510);
		s29 = camu(0x514);
		s30 = camu(0x518);
		s31 = camu(0x51c);
		// 77: s_load_dwordx8 s[0:7], s[22:23], 0x4f0
		s0 = camu(0x4f0);
		s1 = camu(0x4f4);
		s2 = camu(0x4f8);
		s3 = camu(0x4fc);
		s4 = camu(0x500);
		s5 = camu(0x504);
		s6 = camu(0x508);
		s7 = camu(0x50c);
		s107 = 0x437f0000u; // 79: s_mov_b32 vcc_hi, 0x437f0000
		// 80: s_load_dword vcc_lo, s[22:23], 0x52c
		s106 = camu(0x52c);
		// 82: v_mad_f32 v2, s30, v5, s31
		if (ex) { precise float r0 = F(s30) * F(v5); precise float r1 = r0 + F(s31); v2 = U(r1); }
		// 83: v_mad_f32 v3, s6, v5, s7
		if (ex) { precise float r0 = F(s6) * F(v5); precise float r1 = r0 + F(s7); v3 = U(r1); }
		// 84: v_mad_f32 v1, s2, v5, s3
		if (ex) { precise float r0 = F(s2) * F(v5); precise float r1 = r0 + F(s3); v1 = U(r1); }
		// 85: v_mac_f32_e32 v2, s29, v7
		if (ex) { precise float r0 = F(s29) * F(v7); precise float r1 = r0 + F(v2); v2 = U(r1); }
		// 86: v_mac_f32_e32 v3, s5, v7
		if (ex) { precise float r0 = F(s5) * F(v7); precise float r1 = r0 + F(v3); v3 = U(r1); }
		// 87: v_mac_f32_e32 v1, s1, v7
		if (ex) { precise float r0 = F(s1) * F(v7); precise float r1 = r0 + F(v1); v1 = U(r1); }
		// 88: v_mad_f32 v15, s28, v8, v2
		if (ex) { precise float r0 = F(s28) * F(v8); precise float r1 = r0 + F(v2); v15 = U(r1); }
		// 89: v_mad_f32 v14, s4, v8, v3
		if (ex) { precise float r0 = F(s4) * F(v8); precise float r1 = r0 + F(v3); v14 = U(r1); }
		// 90: v_mad_f32 v13, s0, v8, v1
		if (ex) { precise float r0 = F(s0) * F(v8); precise float r1 = r0 + F(v1); v13 = U(r1); }
		// 91: image_sample_lz v[1:4], v[13:15], s[12:19], s[24:27] dmask:0xf dim:SQ_RSRC_IMG_3D
		if (ex) { vec4 r = tex1(vec3(F(v13), F(v14), F(v15))); v1 = U(r[0]); v2 = U(r[1]); v3 = U(r[2]); v4 = U(r[3]); }
		// 93: v_madak_f32 v4, vcc_hi, v4, 0xc2fe0000
		if (ex) { precise float r0 = F(s107) * F(v4); precise float r1 = r0 + F(0xc2fe0000u); v4 = U(r1); }
		// 94: v_mul_f32_e32 v1, 2.0, v1
		if (ex) { precise float r0 = F(0x40000000u) * F(v1); v1 = U(r0); }
		// 95: v_mul_f32_e32 v2, 2.0, v2
		if (ex) { precise float r0 = F(0x40000000u) * F(v2); v2 = U(r0); }
		// 96: v_mul_f32_e32 v3, 2.0, v3
		if (ex) { precise float r0 = F(0x40000000u) * F(v3); v3 = U(r0); }
		// 97: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 98: v_mad_f32 v1, v1, v4, -v4
		if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + (-F(v4)); v1 = U(r1); }
		// 99: v_mad_f32 v2, v2, v4, -v4
		if (ex) { precise float r0 = F(v2) * F(v4); precise float r1 = r0 + (-F(v4)); v2 = U(r1); }
		// 100: v_mad_f32 v4, v3, v4, -v4
		if (ex) { precise float r0 = F(v3) * F(v4); precise float r1 = r0 + (-F(v4)); v4 = U(r1); }
		// 101: v_mul_f32_e32 v1, vcc_lo, v1
		if (ex) { precise float r0 = F(s106) * F(v1); v1 = U(r0); }
		// 102: v_mul_f32_e32 v2, vcc_lo, v2
		if (ex) { precise float r0 = F(s106) * F(v2); v2 = U(r0); }
		// 103: v_mul_f32_e32 v3, vcc_lo, v4
		if (ex) { precise float r0 = F(s106) * F(v4); v3 = U(r0); }
	} else {
		// 105: s_load_dword s0, s[22:23], 0x4e0
		s0 = camu(0x4e0);
		// 106: s_load_dwordx2 vcc, s[22:23], 0x4d0
		s106 = camu(0x4d0);
		s107 = camu(0x4d4);
		// 107: s_load_dword s1, s[22:23], 0x4d8
		s1 = camu(0x4d8);
		// 109: v_mul_f32_sdwa v1, vcc_lo, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s106) * F(s0); v1 = U(r0); }
		// 110: v_mul_f32_sdwa v2, vcc_hi, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s107) * F(s0); v2 = U(r0); }
		// 111: v_mul_f32_sdwa v3, s1, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s1) * F(s0); v3 = U(r0); }
	}
	// 112: s_load_dword s14, s[22:23], 0x300
	s14 = camu(0x300);
	ex = m32; // 113: s_mov_b64 exec, s[32:33]
	// 115: v_mul_f32_e32 v13, 0x3ba3d70a, v8
	if (ex) { precise float r0 = F(0x3ba3d70au) * F(v8); v13 = U(r0); }
	// 116: s_load_dword vcc_lo, s[22:23], 0x4ec
	s106 = camu(0x4ec);
	// 117: v_mul_f32_e32 v15, 0x3ba3d70a, v5
	if (ex) { precise float r0 = F(0x3ba3d70au) * F(v5); v15 = U(r0); }
	// 119: v_mul_f32_e32 v14, v6, v8
	if (ex) { precise float r0 = F(v6) * F(v8); v14 = U(r0); }
	s107 = 0x3eb33333u; // 120: s_mov_b32 vcc_hi, 0x3eb33333
	// 121: v_sub_f32_e32 v4, v8, v9
	if (ex) { precise float r0 = F(v8) - F(v9); v4 = U(r0); }
	// 122: v_sub_f32_e32 v19, v7, v11
	if (ex) { precise float r0 = F(v7) - F(v11); v19 = U(r0); }
	// 124: v_mul_f32_e32 v18, s14, v6
	if (ex) { precise float r0 = F(s14) * F(v6); v18 = U(r0); }
	// 125: v_mul_f32_e32 v16, s14, v0
	if (ex) { precise float r0 = F(s14) * F(v0); v16 = U(r0); }
	// 127: v_mac_f32_e32 v14, v7, v10
	if (ex) { precise float r0 = F(v7) * F(v10); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 128: v_mul_f32_sdwa v20, vcc_hi, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s107) * F(s14); v20 = U(r0); }
	// 129: v_mad_f32 v23, v18, vcc_lo, v13
	if (ex) { precise float r0 = F(v18) * F(s106); precise float r1 = r0 + F(v13); v23 = U(r1); }
	// 130: v_mad_f32 v24, v16, vcc_lo, v15
	if (ex) { precise float r0 = F(v16) * F(s106); precise float r1 = r0 + F(v15); v24 = U(r1); }
	// 132: v_mul_f32_e32 v25, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); v25 = U(r0); }
	// 133: v_mac_f32_e32 v14, v5, v0
	if (ex) { precise float r0 = F(v5) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	s15 = 0x3f49e69du; // 134: s_mov_b32 s15, 0x3f49e69d
	s106 = 0xbe58658cu; // 135: s_mov_b32 vcc_lo, 0xbe58658c
	// 137: image_sample_lz v13, v[23:24], s[0:7], s[8:11] dmask:0x1 dim:SQ_RSRC_IMG_2D
	if (ex) { vec4 r = tex2(vec2(F(v23), F(v24))); v13 = U(r[0]); }
	// 138: v_mac_f32_e32 v25, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 139: v_mul_f32_e32 v18, 0x3f3504f3, v14
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v14); v18 = U(r0); }
	if (ex) v24 = s15; // 140: v_mov_b32_e32 v24, s15
	// 141: v_mul_f32_e32 v16, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); v16 = U(r0); }
	// 142: v_mul_f32_e32 v4, 0x3f3504f3, v20
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v20); v4 = U(r0); }
	if (ex) v23 = s106; // 143: v_mov_b32_e32 v23, vcc_lo
	// 144: v_mul_f32_e32 v18, 0x3ebb67af, v18
	if (ex) { precise float r0 = F(0x3ebb67afu) * F(v18); v18 = U(r0); }
	// 145: v_sub_f32_e32 v15, v5, v12
	if (ex) { precise float r0 = F(v5) - F(v12); v15 = U(r0); }
	// 146: v_mac_f32_e32 v16, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 147: s_load_dwordx8 s[24:31], s[12:13], 0x10
	s24 = ubo(0);
	s25 = ubo(1);
	s26 = ubo(2);
	s27 = ubo(3);
	s28 = ubo(4);
	s29 = ubo(5);
	s30 = ubo(6);
	s31 = ubo(7);
	// 148: s_load_dwordx2 s[16:17], s[22:23], 0x4e4
	s16 = camu(0x4e4);
	s17 = camu(0x4e8);
	// 149: v_madmk_f32 v4, v4, 0x3ebb67af, v18
	if (ex) { precise float r0 = F(v4) * F(0x3ebb67afu); precise float r1 = r0 + F(v18); v4 = U(r1); }
	// 150: v_mad_f32 v18, v3, v3, v25
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v25); v18 = U(r1); }
	// 151: v_mac_f32_e32 v16, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 152: v_log_f32_sdwa v15, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v17))))); }
	// 154: v_rcp_f32_e32 v17, s29
	if (ex) { v17 = U((1.0 / flush(F(s29)))); }
	// 155: v_madmk_f32 v19, v14, 0x3f3504f3, v4
	if (ex) { precise float r0 = F(v14) * F(0x3f3504f3u); precise float r1 = r0 + F(v4); v19 = U(r1); }
	// 156: v_madmk_f32 v26, v20, 0x3f3504f3, v4
	if (ex) { precise float r0 = F(v20) * F(0x3f3504f3u); precise float r1 = r0 + F(v4); v26 = U(r1); }
	// 157: v_sqrt_f32_e32 v4, v16
	if (ex) { v4 = U(sqrt(flush(F(v16)))); }
	// 158: v_mul_f32_sdwa v16, s27, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s27) * F(s16); v16 = U(r0); }
	// 159: v_mul_f32_e32 v15, s25, v15
	if (ex) { precise float r0 = F(s25) * F(v15); v15 = U(r0); }
	// 160: v_floor_f32_e32 v25, v19
	if (ex) { v25 = U(floor(F(v19))); }
	// 161: v_floor_f32_e32 v26, v26
	if (ex) { v26 = U(floor(F(v26))); }
	// 162: v_mad_f32 v19, -v4, v17, 1.0
	if (ex) { precise float r0 = (-F(v4)) * F(v17); precise float r1 = r0 + F(0x3f800000u); v19 = U(r1); }
	// 163: v_sqrt_f32_e32 v17, v18
	if (ex) { v17 = U(sqrt(flush(F(v18)))); }
	s15 = 0x3a83126fu; // 164: s_mov_b32 s15, 0x3a83126f
	// 165: v_fma_f32 v27, 0x3c66c2b4, v25, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v25), F(0x3c66c2b4u)); v27 = U(r0); }
	// 166: v_mul_f32_e32 v29, 0x3c66c2b4, v26
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v26); v29 = U(r0); }
	// 167: v_mul_f32_e32 v31, 0x3c66c2b4, v25
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v25); v31 = U(r0); }
	// 168: v_fma_f32 v32, 0x3c66c2b4, v26, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v26), F(0x3c66c2b4u)); v32 = U(r0); }
	// 169: v_mul_f32_e32 v28, 0x3e58658c, v25
	if (ex) { precise float r0 = F(0x3e58658cu) * F(v25); v28 = U(r0); }
	// 170: v_floor_f32_e32 v27, v27
	if (ex) { v27 = U(floor(F(v27))); }
	// 171: v_floor_f32_e32 v29, v29
	if (ex) { v29 = U(floor(F(v29))); }
	// 172: v_add_f32_e32 v34, 1.0, v25
	if (ex) { precise float r0 = F(0x3f800000u) + F(v25); v34 = U(r0); }
	// 173: v_floor_f32_e32 v31, v31
	if (ex) { v31 = U(floor(F(v31))); }
	// 174: v_floor_f32_e32 v32, v32
	if (ex) { v32 = U(floor(F(v32))); }
	// 175: v_add_f32_e32 v33, 1.0, v26
	if (ex) { precise float r0 = F(0x3f800000u) + F(v26); v33 = U(r0); }
	// 176: v_madmk_f32 v28, v26, 0x3e58658c, v28
	if (ex) { precise float r0 = F(v26) * F(0x3e58658cu); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 177: v_mad_f32 v29, 0x428e0000, -v29, v26
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v29)); precise float r1 = r0 + F(v26); v29 = U(r1); }
	// 178: v_mad_f32 v30, 0x428e0000, -v31, v25
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v31)); precise float r1 = r0 + F(v25); v30 = U(r1); }
	// 179: v_mac_f32_e64 v34, 0x428e0000, -v27
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v27)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 180: v_mac_f32_e64 v33, 0x428e0000, -v32
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v32)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 181: v_sub_f32_e32 v25, v25, v28
	if (ex) { precise float r0 = F(v25) - F(v28); v25 = U(r0); }
	// 182: v_sub_f32_e32 v39, v26, v28
	if (ex) { precise float r0 = F(v26) - F(v28); v39 = U(r0); }
	// 183: v_add_f32_e32 v28, 0x43210000, v29
	if (ex) { precise float r0 = F(0x43210000u) + F(v29); v28 = U(r0); }
	// 184: v_add_f32_e32 v27, 0x41d00000, v34
	if (ex) { precise float r0 = F(0x41d00000u) + F(v34); v27 = U(r0); }
	// 185: v_add_f32_e32 v29, 0x41d00000, v30
	if (ex) { precise float r0 = F(0x41d00000u) + F(v30); v29 = U(r0); }
	// 186: v_add_f32_e32 v30, 0x43210000, v33
	if (ex) { precise float r0 = F(0x43210000u) + F(v33); v30 = U(r0); }
	// 187: v_mac_f32_e64 v25, 0x3f3504f3, -v14
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v14)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 188: v_mul_f32_e32 v31, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); v31 = U(r0); }
	// 189: v_mul_f32_e32 v26, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); v26 = U(r0); }
	// 190: v_mul_f32_e32 v32, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); v32 = U(r0); }
	// 191: v_mul_f32_e32 v30, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); v30 = U(r0); }
	// 192: v_mac_f32_e64 v39, 0x3f3504f3, -v20
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v20)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 193: v_mul_f32_e32 v20, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); v20 = U(r0); }
	// 194: v_mul_f32_e32 v27, v26, v31
	if (ex) { precise float r0 = F(v26) * F(v31); v27 = U(r0); }
	// 195: v_mul_f32_e32 v29, v32, v31
	if (ex) { precise float r0 = F(v32) * F(v31); v29 = U(r0); }
	// 196: v_mul_f32_e32 v31, v32, v30
	if (ex) { precise float r0 = F(v32) * F(v30); v31 = U(r0); }
	m106 = ex && (F(v25) < F(v39)); // 197: v_cmp_lt_f32_e32 vcc_lo, v25, v39
	// 198: v_mul_f32_e32 v26, v26, v30
	if (ex) { precise float r0 = F(v26) * F(v30); v26 = U(r0); }
	// 199: v_mac_f32_e32 v20, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 200: v_mul_f32_e32 v30, 0x3a89ce48, v29
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v29); v30 = U(r0); }
	// 201: v_max_f32_e32 v19, 0, v19
	if (ex) { v19 = U(fmax_e(F(0x00000000u), F(v19))); }
	if (ex) v31 = m106 ? v27 : v31; // 202: v_cndmask_b32_e32 v31, v31, v27, vcc_lo
	if (ex) v24 = m106 ? v24 : 0xbe58658cu; // 203: v_cndmask_b32_e32 v24, 0xbe58658c, v24, vcc_lo
	if (ex) v23 = m106 ? v23 : 0x3f49e69du; // 204: v_cndmask_b32_e32 v23, 0x3f49e69d, v23, vcc_lo
	// 205: v_fract_f32_e32 v34, v30
	if (ex) { v34 = U(fract(F(v30))); }
	// 206: v_sub_f32_e32 v36, 0.5, v20
	if (ex) { precise float r0 = F(0x3f000000u) - F(v20); v36 = U(r0); }
	// 207: v_mul_f32_e32 v33, 0x3a89ce48, v31
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v31); v33 = U(r0); }
	// 208: v_add_f32_e32 v27, v24, v25
	if (ex) { precise float r0 = F(v24) + F(v25); v27 = U(r0); }
	// 209: v_mul_f32_e32 v24, 0x3acbdc41, v29
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v29); v24 = U(r0); }
	// 210: v_mul_f32_e32 v30, 0x3acbdc41, v31
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v31); v30 = U(r0); }
	// 211: v_add_f32_e32 v23, v23, v39
	if (ex) { precise float r0 = F(v23) + F(v39); v23 = U(r0); }
	// 212: v_fract_f32_e32 v33, v33
	if (ex) { v33 = U(fract(F(v33))); }
	// 213: v_mul_f32_e32 v29, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); v29 = U(r0); }
	// 214: v_add_f32_e32 v31, 0xbefffeb0, v34
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v34); v31 = U(r0); }
	// 215: v_fract_f32_e32 v32, v24
	if (ex) { v32 = U(fract(F(v24))); }
	// 216: v_mul_f32_e32 v34, 0x3a89ce48, v26
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v26); v34 = U(r0); }
	// 217: v_add_f32_e32 v24, 0x3f13cd3a, v25
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v25); v24 = U(r0); }
	// 218: v_fract_f32_e32 v28, v30
	if (ex) { v28 = U(fract(F(v30))); }
	// 219: v_add_f32_e32 v30, 0xbefffeb0, v33
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v33); v30 = U(r0); }
	// 220: v_mad_f32 v33, v23, v23, v29
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v29); v33 = U(r1); }
	// 221: v_add_f32_e32 v29, 0xbefffeb0, v32
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v32); v29 = U(r0); }
	// 222: v_mul_f32_e32 v35, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); v35 = U(r0); }
	// 223: v_fract_f32_e32 v37, v34
	if (ex) { v37 = U(fract(F(v34))); }
	// 224: v_mul_f32_e32 v38, 0x3acbdc41, v26
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v26); v38 = U(r0); }
	// 225: v_add_f32_e32 v26, 0x3f13cd3a, v39
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v39); v26 = U(r0); }
	// 226: v_mul_f32_e32 v34, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); v34 = U(r0); }
	// 227: v_add_f32_e32 v28, 0xbefffeb0, v28
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v28); v28 = U(r0); }
	// 228: v_mul_f32_e32 v32, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); v32 = U(r0); }
	// 229: v_sub_f32_e32 v33, 0.5, v33
	if (ex) { precise float r0 = F(0x3f000000u) - F(v33); v33 = U(r0); }
	// 230: v_mul_f32_e32 v31, v31, v25
	if (ex) { precise float r0 = F(v31) * F(v25); v31 = U(r0); }
	// 231: v_max_f32_e32 v36, 0, v36
	if (ex) { v36 = U(fmax_e(F(0x00000000u), F(v36))); }
	// 232: v_add_f32_e32 v25, 0xbefffeb0, v37
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v37); v25 = U(r0); }
	// 233: v_fract_f32_e32 v37, v38
	if (ex) { v37 = U(fract(F(v38))); }
	// 234: v_mac_f32_e32 v35, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 235: v_mac_f32_e32 v34, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 236: v_mul_f32_e32 v38, v30, v27
	if (ex) { precise float r0 = F(v30) * F(v27); v38 = U(r0); }
	// 237: v_mad_f32 v30, v28, v28, v32
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v32); v30 = U(r1); }
	// 238: v_max_f32_e32 v32, 0, v33
	if (ex) { v32 = U(fmax_e(F(0x00000000u), F(v33))); }
	// 239: v_mad_f32 v29, v29, v39, v31
	if (ex) { precise float r0 = F(v29) * F(v39); precise float r1 = r0 + F(v31); v29 = U(r1); }
	// 240: v_rsq_f32_e32 v35, v35
	if (ex) { v35 = U(inversesqrt(flush(F(v35)))); }
	// 241: v_mul_f32_e32 v36, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v36 = U(r0); }
	// 242: v_add_f32_e32 v20, 0xbefffeb0, v37
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v37); v20 = U(r0); }
	// 243: v_mul_f32_e32 v37, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); v37 = U(r0); }
	// 244: v_sub_f32_e32 v33, 0.5, v34
	if (ex) { precise float r0 = F(0x3f000000u) - F(v34); v33 = U(r0); }
	// 245: v_rsq_f32_e32 v27, v30
	if (ex) { v27 = U(inversesqrt(flush(F(v30)))); }
	// 246: v_mul_f32_e32 v29, v35, v29
	if (ex) { precise float r0 = F(v35) * F(v29); v29 = U(r0); }
	// 247: v_mul_f32_e32 v30, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v30 = U(r0); }
	// 248: v_mac_f32_e32 v38, v23, v28
	if (ex) { precise float r0 = F(v23) * F(v28); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 249: v_mul_f32_e32 v28, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); v28 = U(r0); }
	// 250: v_mul_f32_e32 v32, v25, v24
	if (ex) { precise float r0 = F(v25) * F(v24); v32 = U(r0); }
	// 251: v_max_f32_e32 v31, 0, v33
	if (ex) { v31 = U(fmax_e(F(0x00000000u), F(v33))); }
	// 252: v_mul_f32_e32 v33, s30, v19
	if (ex) { precise float r0 = F(s30) * F(v19); v33 = U(r0); }
	// 253: v_mac_f32_e32 v37, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 254: v_mul_f32_e32 v23, v27, v38
	if (ex) { precise float r0 = F(v27) * F(v38); v23 = U(r0); }
	// 255: v_mul_f32_e32 v27, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); v27 = U(r0); }
	// 256: v_mul_f32_e32 v19, v30, v29
	if (ex) { precise float r0 = F(v30) * F(v29); v19 = U(r0); }
	// 257: v_mul_f32_e32 v25, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); v25 = U(r0); }
	// 258: v_rsq_f32_e32 v24, v37
	if (ex) { v24 = U(inversesqrt(flush(F(v37)))); }
	// 259: v_mac_f32_e32 v32, v26, v20
	if (ex) { precise float r0 = F(v26) * F(v20); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 260: v_mac_f32_e32 v33, s31, v14
	if (ex) { precise float r0 = F(s31) * F(v14); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 261: v_mac_f32_e32 v19, v23, v27
	if (ex) { precise float r0 = F(v23) * F(v27); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 262: v_mul_f32_e32 v20, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); v20 = U(r0); }
	// 263: v_rsq_f32_e32 v14, v18
	if (ex) { v14 = U(inversesqrt(flush(F(v18)))); }
	// 264: v_mul_f32_e32 v18, v24, v32
	if (ex) { precise float r0 = F(v24) * F(v32); v18 = U(r0); }
	// 265: v_mac_f32_e32 v33, s14, v16
	if (ex) { precise float r0 = F(s14) * F(v16); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 266: v_mul_f32_e32 v23, 0x3d638e39, v17
	if (ex) { precise float r0 = F(0x3d638e39u) * F(v17); v23 = U(r0); }
	// 268: v_mul_f32_e32 v13, s28, v13
	if (ex) { precise float r0 = F(s28) * F(v13); v13 = U(r0); }
	// 269: v_mul_f32_e32 v16, v1, v14
	if (ex) { precise float r0 = F(v1) * F(v14); v16 = U(r0); }
	m106 = ex && (F(0x3a83126fu) < F(v17)); // 270: v_cmp_lt_f32_e32 vcc_lo, 0x3a83126f, v17
	// 271: v_mad_f32 v17, v20, v18, v19
	if (ex) { precise float r0 = F(v20) * F(v18); precise float r1 = r0 + F(v19); v17 = U(r1); }
	// 272: v_mul_f32_e32 v18, 0.15915494, v33
	if (ex) { precise float r0 = F(0x3e22f983u) * F(v33); v18 = U(r0); }
	// 273: v_mul_f32_sdwa v19, v23, v23 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(v23) * F(v23); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 274: v_mul_f32_e32 v3, v3, v14
	if (ex) { precise float r0 = F(v3) * F(v14); v3 = U(r0); }
	// 275: v_exp_f32_e32 v1, v15
	if (ex) { v1 = U(exp2(flush(F(v15)))); }
	// 276: v_mul_f32_e32 v17, 0x42c6689f, v17
	if (ex) { precise float r0 = F(0x42c6689fu) * F(v17); v17 = U(r0); }
	// 277: v_sin_f32_e32 v18, v18
	if (ex) { v18 = U(sin_e(F(v18))); }
	// 278: v_mul_f32_e32 v15, s26, v19
	if (ex) { precise float r0 = F(s26) * F(v19); v15 = U(r0); }
	// 279: v_mul_f32_e32 v19, v2, v14
	if (ex) { precise float r0 = F(v2) * F(v14); v19 = U(r0); }
	if (ex) v2 = m106 ? v16 : 0x3f800000u; // 280: v_cndmask_b32_e32 v2, 1.0, v16, vcc_lo
	if (ex) v3 = m106 ? v3 : 0x00000000u; // 281: v_cndmask_b32_e32 v3, 0, v3, vcc_lo
	// 282: v_mad_f32 v16, v18, v17, 1.0
	if (ex) { precise float r0 = F(v18) * F(v17); precise float r1 = r0 + F(0x3f800000u); v16 = U(r1); }
	if (ex) v14 = m106 ? v19 : 0x00000000u; // 283: v_cndmask_b32_e32 v14, 0, v19, vcc_lo
	m106 = m32; // 284: s_mov_b64 vcc, s[32:33]
	// 285: v_mac_f32_e32 v16, s17, v13
	if (ex) { precise float r0 = F(s17) * F(v13); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 286: v_mul_f32_e32 v13, v15, v16
	if (ex) { precise float r0 = F(v15) * F(v16); v13 = U(r0); }
	// 287: v_mul_f32_e32 v2, v2, v13
	if (ex) { precise float r0 = F(v2) * F(v13); v2 = U(r0); }
	// 288: v_mul_f32_e32 v14, v14, v13
	if (ex) { precise float r0 = F(v14) * F(v13); v14 = U(r0); }
	// 289: v_mul_f32_e32 v3, v3, v13
	if (ex) { precise float r0 = F(v3) * F(v13); v3 = U(r0); }
	// 290: v_mac_f32_e32 v2, s24, v6
	if (ex) { precise float r0 = F(s24) * F(v6); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 291: v_mac_f32_e32 v14, s24, v10
	if (ex) { precise float r0 = F(s24) * F(v10); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 292: v_mac_f32_e32 v3, s24, v0
	if (ex) { precise float r0 = F(s24) * F(v0); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 293: v_mac_f32_e32 v9, v1, v2
	if (ex) { precise float r0 = F(v1) * F(v2); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 294: v_mac_f32_e32 v11, v1, v14
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 295: v_mac_f32_e32 v12, v1, v3
	if (ex) { precise float r0 = F(v1) * F(v3); precise float r1 = r0 + F(v12); v12 = U(r1); }
	ex = ex && !(F(v4) < F(s15)); // 296: v_cmpx_nlt_f32_sdwa v4, s15 src0_sel:DWORD src1_sel:DWORD
	// 297: s_cbranch_execz 16  (por carril: no-op)
	// 298: v_sub_f32_e32 v0, v9, v8
	if (ex) { precise float r0 = F(v9) - F(v8); v0 = U(r0); }
	// 299: v_sub_f32_e32 v1, v11, v7
	if (ex) { precise float r0 = F(v11) - F(v7); v1 = U(r0); }
	// 300: v_sub_f32_e32 v2, v12, v5
	if (ex) { precise float r0 = F(v12) - F(v5); v2 = U(r0); }
	// 301: v_mul_f32_e32 v3, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); v3 = U(r0); }
	// 302: v_mac_f32_e32 v3, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 303: v_mac_f32_e32 v3, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 304: v_rsq_f32_e32 v3, v3
	if (ex) { v3 = U(inversesqrt(flush(F(v3)))); }
	// 305: v_mul_f32_e32 v0, v0, v3
	if (ex) { precise float r0 = F(v0) * F(v3); v0 = U(r0); }
	// 306: v_mul_f32_e32 v1, v1, v3
	if (ex) { precise float r0 = F(v1) * F(v3); v1 = U(r0); }
	// 307: v_mul_f32_e32 v3, v2, v3
	if (ex) { precise float r0 = F(v2) * F(v3); v3 = U(r0); }
	// 308: v_mad_f32 v9, v0, v4, v8
	if (ex) { precise float r0 = F(v0) * F(v4); precise float r1 = r0 + F(v8); v9 = U(r1); }
	// 309: v_mad_f32 v11, v1, v4, v7
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v7); v11 = U(r1); }
	// 310: v_mad_f32 v12, v3, v4, v5
	if (ex) { precise float r0 = F(v3) * F(v4); precise float r1 = r0 + F(v5); v12 = U(r1); }
	// 311: s_load_dwordx16 s[0:15], s[22:23], 0xc0
	s0 = camu(0xc0);
	s1 = camu(0xc4);
	s2 = camu(0xc8);
	s3 = camu(0xcc);
	s4 = camu(0xd0);
	s5 = camu(0xd4);
	s6 = camu(0xd8);
	s7 = camu(0xdc);
	s8 = camu(0xe0);
	s9 = camu(0xe4);
	s10 = camu(0xe8);
	s11 = camu(0xec);
	s12 = camu(0xf0);
	s13 = camu(0xf4);
	s14 = camu(0xf8);
	s15 = camu(0xfc);
	ex = m106; // 312: s_mov_b64 exec, vcc
	// 313: s_load_dwordx2 vcc, s[22:23], 0x1c0
	s106 = camu(0x1c0);
	s107 = camu(0x1c4);
	if (ex) v1 = pkrtz(F(v21), F(v22)); // 314: v_cvt_pkrtz_f16_f32_e32 v1, v21, v22
	// 316: v_mad_f32 v5, s14, v12, s15
	if (ex) { precise float r0 = F(s14) * F(v12); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 317: v_mad_f32 v6, s6, v12, s7
	if (ex) { precise float r0 = F(s6) * F(v12); precise float r1 = r0 + F(s7); v6 = U(r1); }
	// 318: v_mad_f32 v4, s2, v12, s3
	if (ex) { precise float r0 = F(s2) * F(v12); precise float r1 = r0 + F(s3); v4 = U(r1); }
	// 319: v_mad_f32 v3, s10, v12, s11
	if (ex) { precise float r0 = F(s10) * F(v12); precise float r1 = r0 + F(s11); v3 = U(r1); }
	// 320: v_mad_f32 v7, s13, v11, v5
	if (ex) { precise float r0 = F(s13) * F(v11); precise float r1 = r0 + F(v5); v7 = U(r1); }
	// 321: v_mad_f32 v5, s5, v11, v6
	if (ex) { precise float r0 = F(s5) * F(v11); precise float r1 = r0 + F(v6); v5 = U(r1); }
	// 322: v_mac_f32_e32 v4, s1, v11
	if (ex) { precise float r0 = F(s1) * F(v11); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 323: v_mad_f32 v2, s9, v11, v3
	if (ex) { precise float r0 = F(s9) * F(v11); precise float r1 = r0 + F(v3); v2 = U(r1); }
	// 324: v_mac_f32_e32 v7, s12, v9
	if (ex) { precise float r0 = F(s12) * F(v9); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 325: v_mac_f32_e32 v5, s4, v9
	if (ex) { precise float r0 = F(s4) * F(v9); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 326: v_mac_f32_e32 v4, s0, v9
	if (ex) { precise float r0 = F(s0) * F(v9); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 327: v_mac_f32_e32 v2, s8, v9
	if (ex) { precise float r0 = F(s8) * F(v9); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 328: v_mac_f32_e32 v5, vcc_hi, v7
	if (ex) { precise float r0 = F(s107) * F(v7); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 329: v_mac_f32_e32 v4, vcc_lo, v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	pos = vec4(F(v4), F(v5), F(v2), F(v7)); // 330: exp pos0 v4, v5, v2, v7 done
	p0 = v1; // 331: exp param0 v1, off, off, off
	vs2_out(pos, p0);
}
