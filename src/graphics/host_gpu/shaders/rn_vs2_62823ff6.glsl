// GENERADO por tr.py desde vs-62823ff67d74aee2 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
// Por carril, operacion por operacion (v_mad/v_mac sin fusionar: precise; v_fma: fma).
void vs2_main(uint vid) {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true, scc = false;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = vid;
	v8 = 0u;
	s10 = ubo(40);
	uint p0 = 0u;
	vec4 pos = vec4(0.0, 0.0, 0.0, 1.0);
	if (ex) v30 = s10 + v8; // 14: v_add_nc_u32_e32 v30, s10, v8
	m36 = ex; // 18: s_mov_b64 s[36:37], exec
	// 22: s_load_dword s10, s[22:23], 0x528
	s10 = camu(0x528);
	// 23: s_load_dword s11, s[22:23], 0x538
	s11 = camu(0x538);
	// 24: s_load_dwordx2 s[4:5], s[22:23], 0x520
	s4 = camu(0x520);
	s5 = camu(0x524);
	// 25: s_load_dwordx2 s[6:7], s[22:23], 0x530
	s6 = camu(0x530);
	s7 = camu(0x534);
	// 28: buffer_load_dwordx3 v[13:15], v30, s[24:27], 0 idxen offset:16
	if (ex) v13 = ubo(17);
	if (ex) v14 = ubo(18);
	if (ex) v15 = ubo(19);
	// 29: buffer_load_dwordx3 v[6:8], v30, s[24:27], 0 idxen offset:32
	if (ex) v6 = ubo(21);
	if (ex) v7 = ubo(22);
	if (ex) v8 = ubo(23);
	// 30: buffer_load_dwordx3 v[10:12], v30, s[24:27], 0 idxen
	if (ex) v10 = ubo(13);
	if (ex) v11 = ubo(14);
	if (ex) v12 = ubo(15);
	// 31: buffer_load_format_xyzw v[0:3], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(24, v5, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; v3 = t[3]; }
	// 33: v_cvt_f32_f16_e32 v4, v13
	if (ex) { v4 = U(f16tof32(v13)); }
	// 34: v_cvt_f32_f16_e32 v9, v14
	if (ex) { v9 = U(f16tof32(v14)); }
	// 35: v_cvt_f32_f16_e32 v13, v15
	if (ex) { v13 = U(f16tof32(v15)); }
	// 37: v_cvt_f32_f16_e32 v18, v8
	if (ex) { v18 = U(f16tof32(v8)); }
	// 38: v_cvt_f32_f16_e32 v7, v7
	if (ex) { v7 = U(f16tof32(v7)); }
	// 39: v_mul_f32_e32 v8, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); v8 = U(r0); }
	// 40: v_cvt_f32_f16_e32 v6, v6
	if (ex) { v6 = U(f16tof32(v6)); }
	// 41: v_mad_f32 v14, v9, v9, v8
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v8); v14 = U(r1); }
	// 42: v_mac_f32_e32 v14, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 43: v_sub_f32_e32 v8, 2.0, v14
	if (ex) { precise float r0 = F(0x40000000u) - F(v14); v8 = U(r0); }
	// 44: v_sub_f32_e32 v15, 1.0, v14
	if (ex) { precise float r0 = F(0x3f800000u) - F(v14); v15 = U(r0); }
	// 45: v_sqrt_f32_e32 v14, v8
	if (ex) { v14 = U(sqrt(flush(F(v8)))); }
	// 46: v_mul_f32_e32 v8, v4, v14
	if (ex) { precise float r0 = F(v4) * F(v14); v8 = U(r0); }
	// 47: v_mul_f32_e32 v4, v9, v14
	if (ex) { precise float r0 = F(v9) * F(v14); v4 = U(r0); }
	// 48: v_mul_f32_e32 v9, v13, v14
	if (ex) { precise float r0 = F(v13) * F(v14); v9 = U(r0); }
	// 49: v_mul_f32_e32 v22, -2.0, v8
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v8); v22 = U(r0); }
	// 50: v_mul_f32_e32 v16, 2.0, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); v16 = U(r0); }
	// 51: v_mul_f32_e32 v14, 2.0, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); v14 = U(r0); }
	// 52: v_mul_f32_e32 v20, -2.0, v9
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v9); v20 = U(r0); }
	// 53: v_mul_f32_e32 v21, -2.0, v4
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v4); v21 = U(r0); }
	// 54: v_mul_f32_e32 v26, v8, v22
	if (ex) { precise float r0 = F(v8) * F(v22); v26 = U(r0); }
	// 55: v_mul_f32_e32 v13, 2.0, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); v13 = U(r0); }
	// 56: v_mul_f32_e32 v24, v15, v14
	if (ex) { precise float r0 = F(v15) * F(v14); v24 = U(r0); }
	// 57: v_mul_f32_e32 v19, v15, v22
	if (ex) { precise float r0 = F(v15) * F(v22); v19 = U(r0); }
	// 58: v_mul_f32_e32 v25, v15, v21
	if (ex) { precise float r0 = F(v15) * F(v21); v25 = U(r0); }
	// 59: v_mac_f32_e64 v26, v16, -v4
	if (ex) { precise float r0 = F(v16) * (-F(v4)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 60: v_mul_f32_e32 v23, v9, v20
	if (ex) { precise float r0 = F(v9) * F(v20); v23 = U(r0); }
	// 61: v_mac_f32_e64 v24, v20, -v4
	if (ex) { precise float r0 = F(v20) * (-F(v4)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 62: v_mac_f32_e32 v19, v16, v9
	if (ex) { precise float r0 = F(v16) * F(v9); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 63: v_mac_f32_e32 v25, v13, v8
	if (ex) { precise float r0 = F(v13) * F(v8); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 64: v_add_f32_e32 v26, 1.0, v26
	if (ex) { precise float r0 = F(0x3f800000u) + F(v26); v26 = U(r0); }
	// 65: v_mac_f32_e64 v23, v14, -v8
	if (ex) { precise float r0 = F(v14) * (-F(v8)); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 66: v_mul_f32_e32 v17, v24, v18
	if (ex) { precise float r0 = F(v24) * F(v18); v17 = U(r0); }
	// 67: v_mul_f32_e32 v28, v15, v16
	if (ex) { precise float r0 = F(v15) * F(v16); v28 = U(r0); }
	// 68: v_mul_f32_e32 v16, v25, v18
	if (ex) { precise float r0 = F(v25) * F(v18); v16 = U(r0); }
	// 69: v_mul_f32_e32 v18, v26, v18
	if (ex) { precise float r0 = F(v26) * F(v18); v18 = U(r0); }
	// 70: v_mul_f32_e32 v19, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); v19 = U(r0); }
	// 71: v_add_f32_e32 v25, 1.0, v23
	if (ex) { precise float r0 = F(0x3f800000u) + F(v23); v25 = U(r0); }
	// 72: v_mul_f32_e32 v23, v15, v13
	if (ex) { precise float r0 = F(v15) * F(v13); v23 = U(r0); }
	// 73: v_mul_f32_e32 v26, v15, v20
	if (ex) { precise float r0 = F(v15) * F(v20); v26 = U(r0); }
	// 74: v_mul_f32_e32 v24, v4, v21
	if (ex) { precise float r0 = F(v4) * F(v21); v24 = U(r0); }
	// 76: v_mad_f32 v15, v19, v2, v11
	if (ex) { precise float r0 = F(v19) * F(v2); precise float r1 = r0 + F(v11); v15 = U(r1); }
	// 77: v_mul_f32_e32 v20, v25, v7
	if (ex) { precise float r0 = F(v25) * F(v7); v20 = U(r0); }
	// 78: v_mac_f32_e64 v28, v22, -v9
	if (ex) { precise float r0 = F(v22) * (-F(v9)); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 79: v_mad_f32 v22, v18, v2, v12
	if (ex) { precise float r0 = F(v18) * F(v2); precise float r1 = r0 + F(v12); v22 = U(r1); }
	// 80: v_mac_f32_e64 v23, v21, -v8
	if (ex) { precise float r0 = F(v21) * (-F(v8)); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 81: v_mac_f32_e32 v26, v14, v4
	if (ex) { precise float r0 = F(v14) * F(v4); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 82: v_mac_f32_e64 v24, v13, -v9
	if (ex) { precise float r0 = F(v13) * (-F(v9)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 83: v_mul_f32_e32 v21, v28, v6
	if (ex) { precise float r0 = F(v28) * F(v6); v21 = U(r0); }
	// 84: v_mac_f32_e32 v22, v1, v17
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 85: v_mac_f32_e32 v15, v1, v20
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 86: v_add_f32_e32 v8, 1.0, v24
	if (ex) { precise float r0 = F(0x3f800000u) + F(v24); v8 = U(r0); }
	// 87: v_mad_f32 v4, v16, v0, v22
	if (ex) { precise float r0 = F(v16) * F(v0); precise float r1 = r0 + F(v22); v4 = U(r1); }
	// 88: v_mul_f32_e32 v22, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); v22 = U(r0); }
	// 89: v_mad_f32 v7, v21, v2, v10
	if (ex) { precise float r0 = F(v21) * F(v2); precise float r1 = r0 + F(v10); v7 = U(r1); }
	// 90: v_mul_f32_e32 v23, v26, v6
	if (ex) { precise float r0 = F(v26) * F(v6); v23 = U(r0); }
	// 91: v_mul_f32_e32 v24, v8, v6
	if (ex) { precise float r0 = F(v8) * F(v6); v24 = U(r0); }
	// 92: v_mad_f32 v2, v4, s10, s11
	if (ex) { precise float r0 = F(v4) * F(s10); precise float r1 = r0 + F(s11); v2 = U(r1); }
	// 93: v_mad_f32 v25, v22, v0, v15
	if (ex) { precise float r0 = F(v22) * F(v0); precise float r1 = r0 + F(v15); v25 = U(r1); }
	// 94: v_mad_f32 v26, v23, v1, v7
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v7); v26 = U(r1); }
	// 95: v_mad_f32 v1, v25, s5, s7
	if (ex) { precise float r0 = F(v25) * F(s5); precise float r1 = r0 + F(s7); v1 = U(r1); }
	// 96: v_mac_f32_e32 v26, v0, v24
	if (ex) { precise float r0 = F(v0) * F(v24); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 97: v_mad_f32 v0, v26, s4, s6
	if (ex) { precise float r0 = F(v26) * F(s4); precise float r1 = r0 + F(s6); v0 = U(r1); }
	ex = ex && (F(0x3f800000u) > F(v2)); // 98: v_cmpx_gt_f32_e32 1.0, v2
	ex = ex && (F(0x00000000u) < F(v2)); // 99: v_cmpx_lt_f32_e32 0, v2
	ex = ex && (F(0x3f800000u) > F(v1)); // 100: v_cmpx_gt_f32_e32 1.0, v1
	ex = ex && (F(0x00000000u) < F(v1)); // 101: v_cmpx_lt_f32_e32 0, v1
	ex = ex && (F(0x3f800000u) > F(v0)); // 102: v_cmpx_gt_f32_e32 1.0, v0
	ex = ex && (F(0x00000000u) < F(v0)); // 103: v_cmpx_lt_f32_e32 0, v0
	// 104: s_cbranch_execz 5  (por carril: no-op)
	// 107: image_sample_lz v[0:2], v[0:2], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_3D
	if (ex) { vec4 r = tex0(vec3(F(v0), F(v1), F(v2))); v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); }
	ex = m36 && !ex; // 108: s_andn2_b64 exec, s[36:37], exec
	// 109: s_cbranch_execz 63  (por carril: no-op)
	// 110: s_load_dword vcc_lo, s[22:23], 0x310
	s106 = camu(0x310);
	scc = ((s106 >> 10u) & 1u) != 0u; // 112: s_bitcmp1_b32 vcc_lo, 10
	// 113: s_cbranch_scc0 45
	if (scc) {
		// 114: s_load_dwordx4 s[32:35], s[22:23], 0x510
		s32 = camu(0x510);
		s33 = camu(0x514);
		s34 = camu(0x518);
		s35 = camu(0x51c);
		// 115: s_load_dwordx8 s[0:7], s[22:23], 0x4f0
		s0 = camu(0x4f0);
		s1 = camu(0x4f4);
		s2 = camu(0x4f8);
		s3 = camu(0x4fc);
		s4 = camu(0x500);
		s5 = camu(0x504);
		s6 = camu(0x508);
		s7 = camu(0x50c);
		s107 = 0x437f0000u; // 117: s_mov_b32 vcc_hi, 0x437f0000
		// 118: s_load_dword vcc_lo, s[22:23], 0x52c
		s106 = camu(0x52c);
		// 120: v_mad_f32 v1, s34, v4, s35
		if (ex) { precise float r0 = F(s34) * F(v4); precise float r1 = r0 + F(s35); v1 = U(r1); }
		// 121: v_mad_f32 v2, s6, v4, s7
		if (ex) { precise float r0 = F(s6) * F(v4); precise float r1 = r0 + F(s7); v2 = U(r1); }
		// 122: v_mad_f32 v0, s2, v4, s3
		if (ex) { precise float r0 = F(s2) * F(v4); precise float r1 = r0 + F(s3); v0 = U(r1); }
		// 123: v_mac_f32_e32 v1, s33, v25
		if (ex) { precise float r0 = F(s33) * F(v25); precise float r1 = r0 + F(v1); v1 = U(r1); }
		// 124: v_mac_f32_e32 v2, s5, v25
		if (ex) { precise float r0 = F(s5) * F(v25); precise float r1 = r0 + F(v2); v2 = U(r1); }
		// 125: v_mac_f32_e32 v0, s1, v25
		if (ex) { precise float r0 = F(s1) * F(v25); precise float r1 = r0 + F(v0); v0 = U(r1); }
		// 126: v_mad_f32 v8, s32, v26, v1
		if (ex) { precise float r0 = F(s32) * F(v26); precise float r1 = r0 + F(v1); v8 = U(r1); }
		// 127: v_mad_f32 v7, s4, v26, v2
		if (ex) { precise float r0 = F(s4) * F(v26); precise float r1 = r0 + F(v2); v7 = U(r1); }
		// 128: v_mad_f32 v6, s0, v26, v0
		if (ex) { precise float r0 = F(s0) * F(v26); precise float r1 = r0 + F(v0); v6 = U(r1); }
		// 129: image_sample_lz v[6:9], v[6:8], s[12:19], s[28:31] dmask:0xf dim:SQ_RSRC_IMG_3D
		if (ex) { vec4 r = tex1(vec3(F(v6), F(v7), F(v8))); v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); v9 = U(r[3]); }
		// 131: v_madak_f32 v0, vcc_hi, v9, 0xc2fe0000
		if (ex) { precise float r0 = F(s107) * F(v9); precise float r1 = r0 + F(0xc2fe0000u); v0 = U(r1); }
		// 132: v_mul_f32_e32 v1, 2.0, v6
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); v1 = U(r0); }
		// 133: v_mul_f32_e32 v2, 2.0, v7
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); v2 = U(r0); }
		// 134: v_mul_f32_e32 v6, 2.0, v8
		if (ex) { precise float r0 = F(0x40000000u) * F(v8); v6 = U(r0); }
		// 135: v_exp_f32_e32 v7, v0
		if (ex) { v7 = U(exp2(flush(F(v0)))); }
		// 136: v_mad_f32 v1, v1, v7, -v7
		if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + (-F(v7)); v1 = U(r1); }
		// 137: v_mad_f32 v2, v2, v7, -v7
		if (ex) { precise float r0 = F(v2) * F(v7); precise float r1 = r0 + (-F(v7)); v2 = U(r1); }
		// 138: v_mad_f32 v7, v6, v7, -v7
		if (ex) { precise float r0 = F(v6) * F(v7); precise float r1 = r0 + (-F(v7)); v7 = U(r1); }
		// 139: v_mul_f32_e32 v0, vcc_lo, v1
		if (ex) { precise float r0 = F(s106) * F(v1); v0 = U(r0); }
		// 140: v_mul_f32_e32 v1, vcc_lo, v2
		if (ex) { precise float r0 = F(s106) * F(v2); v1 = U(r0); }
		// 141: v_mul_f32_e32 v2, vcc_lo, v7
		if (ex) { precise float r0 = F(s106) * F(v7); v2 = U(r0); }
	} else {
		// 143: s_load_dword s0, s[22:23], 0x4e0
		s0 = camu(0x4e0);
		// 144: s_load_dwordx2 vcc, s[22:23], 0x4d0
		s106 = camu(0x4d0);
		s107 = camu(0x4d4);
		// 145: s_load_dword s1, s[22:23], 0x4d8
		s1 = camu(0x4d8);
		// 147: v_mul_f32_sdwa v0, vcc_lo, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s106) * F(s0); v0 = U(r0); }
		// 148: v_mul_f32_sdwa v1, vcc_hi, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s107) * F(s0); v1 = U(r0); }
		// 149: v_mul_f32_sdwa v2, s1, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s1) * F(s0); v2 = U(r0); }
	}
	ex = m36; // 151: s_mov_b64 exec, s[36:37]
	// 152: s_load_dword vcc_lo, s[22:23], 0x558
	s106 = camu(0x558);
	// 153: s_load_dwordx2 s[6:7], s[22:23], 0x550
	s6 = camu(0x550);
	s7 = camu(0x554);
	// 154: s_load_dword s14, s[22:23], 0x548
	s14 = camu(0x548);
	// 155: s_load_dwordx2 s[4:5], s[22:23], 0x540
	s4 = camu(0x540);
	s5 = camu(0x544);
	if (ex) v27 = 0x00000000u; // 157: v_mov_b32_e32 v27, 0
	if (ex) v28 = 0x00000000u; // 158: v_mov_b32_e32 v28, 0
	if (ex) v29 = 0x00000000u; // 159: v_mov_b32_e32 v29, 0
	// 161: buffer_load_format_xyz v[13:15], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v5, 0u); v13 = t[0]; v14 = t[1]; v15 = t[2]; }
	// 163: v_mac_f32_e32 v11, v15, v19
	if (ex) { precise float r0 = F(v15) * F(v19); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 164: v_mac_f32_e32 v11, v14, v20
	if (ex) { precise float r0 = F(v14) * F(v20); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 165: v_mac_f32_e32 v11, v13, v22
	if (ex) { precise float r0 = F(v13) * F(v22); precise float r1 = r0 + F(v11); v11 = U(r1); }
	ex = ex && (F(s106) > F(v4)); // 166: v_cmpx_gt_f32_e32 vcc_lo, v4
	ex = ex && (F(s7) > F(v25)); // 167: v_cmpx_gt_f32_e32 s7, v25
	ex = ex && (F(s6) > F(v26)); // 168: v_cmpx_gt_f32_e32 s6, v26
	ex = ex && (F(s14) <= F(v4)); // 169: v_cmpx_le_f32_e32 s14, v4
	ex = ex && (F(s5) <= F(v25)); // 170: v_cmpx_le_f32_e32 s5, v25
	ex = ex && (F(s4) <= F(v26)); // 171: v_cmpx_le_f32_e32 s4, v26
	// 172: s_cbranch_execz 51  (por carril: no-op)
	// 173: v_mul_f32_e32 v8, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); v8 = U(r0); }
	// 174: s_load_dword vcc_lo, s[12:13], 0x34
	s106 = ubo(0);
	// 175: s_load_dword vcc_hi, s[22:23], 0x54c
	s107 = camu(0x54c);
	// 176: s_load_dwordx4 s[8:11], s[22:23], 0x55c
	s8 = camu(0x55c);
	s9 = camu(0x560);
	s11 = camu(0x568);
	// 177: v_subrev_f32_e32 v6, s4, v26
	if (ex) { precise float r0 = F(v26) - F(s4); v6 = U(r0); }
	// 178: v_mac_f32_e32 v8, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 179: v_subrev_f32_e32 v7, s14, v4
	if (ex) { precise float r0 = F(v4) - F(s14); v7 = U(r0); }
	// 181: v_mac_f32_e32 v8, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 183: v_mul_f32_e32 v6, s9, v6
	if (ex) { precise float r0 = F(s9) * F(v6); v6 = U(r0); }
	// 184: v_mul_f32_e32 v7, s11, v7
	if (ex) { precise float r0 = F(s11) * F(v7); v7 = U(r0); }
	// 185: v_sqrt_f32_e32 v8, v8
	if (ex) { v8 = U(sqrt(flush(F(v8)))); }
	// 186: v_mul_f32_e32 v8, vcc_lo, v8
	if (ex) { precise float r0 = F(s106) * F(v8); v8 = U(r0); }
	// 187: v_mad_f32 v8, v8, s8, vcc_hi
	if (ex) { precise float r0 = F(v8) * F(s8); precise float r1 = r0 + F(s107); v8 = U(r1); }
	// 188: image_sample_lz v[6:9], v[6:8], s[0:7], s[28:31] dmask:0xf dim:SQ_RSRC_IMG_3D
	if (ex) { vec4 r = tex2(vec3(F(v6), F(v7), F(v8))); v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); v9 = U(r[3]); }
	ex = ex && class_e((-abs(F(v9))), 0x00000038u); // 190: v_cmpx_class_f32_sdwa -|v9|, 56 src0_sel:DWORD src1_sel:DWORD
	// 191: s_cbranch_execz 25  (por carril: no-op)
	// 192: v_min_f32_e32 v31, v11, v25
	if (ex) { v31 = U(fmin_e(F(v11), F(v25))); }
	// 193: v_add_f32_e32 v32, 2.0, v9
	if (ex) { precise float r0 = F(0x40000000u) + F(v9); v32 = U(r0); }
	// 194: v_max_f32_e32 v33, v11, v25
	if (ex) { v33 = U(fmax_e(F(v11), F(v25))); }
	ex = ex && (F(v31) < F(v32)); // 195: v_cmpx_lt_f32_e32 v31, v32
	ex = ex && (F(v33) > F(v9)); // 196: v_cmpx_gt_f32_e32 v33, v9
	// 197: s_cbranch_execz 19  (por carril: no-op)
	// 198: v_mul_f32_e32 v27, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); v27 = U(r0); }
	// 199: s_load_dword vcc_lo, s[12:13], 0x30
	s106 = ubo(1);
	s107 = 0x3c8efa35u; // 200: s_mov_b32 vcc_hi, 0x3c8efa35
	// 201: v_mac_f32_e32 v27, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 203: v_mul_f32_sdwa v28, vcc_hi, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s107) * F(s106); v28 = U(r0); }
	// 204: v_sqrt_f32_e32 v9, v27
	if (ex) { v9 = U(sqrt(flush(F(v27)))); }
	// 205: v_rsq_f32_e32 v27, v27
	if (ex) { v27 = U(inversesqrt(flush(F(v27)))); }
	// 206: v_mul_f32_e32 v28, v9, v28
	if (ex) { precise float r0 = F(v9) * F(v28); v28 = U(r0); }
	m106 = ex && (F(0x00000000u) < F(v9)); // 207: v_cmp_lt_f32_e32 vcc_lo, 0, v9
	// 208: v_mul_f32_e32 v6, v6, v27
	if (ex) { precise float r0 = F(v6) * F(v27); v6 = U(r0); }
	// 209: v_mul_f32_e32 v7, v7, v27
	if (ex) { precise float r0 = F(v7) * F(v27); v7 = U(r0); }
	// 210: v_mul_f32_e32 v8, v28, v8
	if (ex) { precise float r0 = F(v28) * F(v8); v8 = U(r0); }
	if (ex) v28 = m106 ? v6 : 0x00000000u; // 211: v_cndmask_b32_e32 v28, 0, v6, vcc_lo
	if (ex) v29 = m106 ? v7 : 0x00000000u; // 212: v_cndmask_b32_e32 v29, 0, v7, vcc_lo
	if (ex) v27 = m106 ? v8 : 0x00000000u; // 213: v_cndmask_b32_e32 v27, 0, v8, vcc_lo
	ex = m36; // 214: s_mov_b64 exec, s[36:37]
	// 215: s_load_dword s16, s[22:23], 0x300
	s16 = camu(0x300);
	// 216: buffer_load_dword v30, v30, s[24:27], 0 idxen offset:12
	if (ex) v30 = ubo(16);
	// 217: v_mul_f32_e32 v31, v24, v26
	if (ex) { precise float r0 = F(v24) * F(v26); v31 = U(r0); }
	s106 = 0x3eb33333u; // 218: s_mov_b32 vcc_lo, 0x3eb33333
	// 219: v_mad_f32 v8, v21, v15, v10
	if (ex) { precise float r0 = F(v21) * F(v15); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 221: v_mul_f32_sdwa v32, vcc_lo, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s106) * F(s16); v32 = U(r0); }
	// 222: v_mul_f32_e32 v7, 0x3ba3d70a, v26
	if (ex) { precise float r0 = F(0x3ba3d70au) * F(v26); v7 = U(r0); }
	// 223: s_load_dword vcc_hi, s[22:23], 0x4ec
	s107 = camu(0x4ec);
	// 224: v_mul_f32_e32 v10, s16, v16
	if (ex) { precise float r0 = F(s16) * F(v16); v10 = U(r0); }
	// 225: v_mul_f32_e32 v33, 0x3ba3d70a, v4
	if (ex) { precise float r0 = F(0x3ba3d70au) * F(v4); v33 = U(r0); }
	// 226: v_mac_f32_e32 v31, v25, v22
	if (ex) { precise float r0 = F(v25) * F(v22); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 227: v_mul_f32_e32 v6, 0x3f3504f3, v32
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v32); v6 = U(r0); }
	// 230: v_mac_f32_e32 v8, v14, v23
	if (ex) { precise float r0 = F(v14) * F(v23); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 232: v_mac_f32_e32 v33, vcc_hi, v10
	if (ex) { precise float r0 = F(s107) * F(v10); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 233: v_mad_f32 v9, v18, v15, v12
	if (ex) { precise float r0 = F(v18) * F(v15); precise float r1 = r0 + F(v12); v9 = U(r1); }
	// 234: v_mul_f32_e32 v15, s16, v24
	if (ex) { precise float r0 = F(s16) * F(v24); v15 = U(r0); }
	// 235: v_sub_f32_e32 v35, v25, v11
	if (ex) { precise float r0 = F(v25) - F(v11); v35 = U(r0); }
	// 236: v_mac_f32_e32 v8, v13, v24
	if (ex) { precise float r0 = F(v13) * F(v24); precise float r1 = r0 + F(v8); v8 = U(r1); }
	s106 = 0x3f49e69du; // 237: s_mov_b32 vcc_lo, 0x3f49e69d
	// 238: v_mac_f32_e32 v9, v14, v17
	if (ex) { precise float r0 = F(v14) * F(v17); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 239: v_mac_f32_e32 v7, vcc_hi, v15
	if (ex) { precise float r0 = F(s107) * F(v15); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 240: v_mad_f32 v15, v16, v4, v31
	if (ex) { precise float r0 = F(v16) * F(v4); precise float r1 = r0 + F(v31); v15 = U(r1); }
	// 241: v_sub_f32_e32 v31, v26, v8
	if (ex) { precise float r0 = F(v26) - F(v8); v31 = U(r0); }
	if (ex) v14 = s106; // 242: v_mov_b32_e32 v14, vcc_lo
	// 243: v_mac_f32_e32 v9, v13, v16
	if (ex) { precise float r0 = F(v13) * F(v16); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 244: image_sample_lz v10, [v7, v33], s[0:7], s[8:11] dmask:0x1 dim:SQ_RSRC_IMG_2D
	if (ex) { vec4 r = tex3(vec2(F(v7), F(v33))); v10 = U(r[0]); }
	// 245: v_mul_f32_e32 v12, 0x3f3504f3, v15
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v15); v12 = U(r0); }
	// 246: v_mul_f32_e32 v7, 0x3ebb67af, v6
	if (ex) { precise float r0 = F(0x3ebb67afu) * F(v6); v7 = U(r0); }
	// 247: v_mul_f32_e32 v36, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); v36 = U(r0); }
	// 248: v_sub_f32_e32 v37, v4, v9
	if (ex) { precise float r0 = F(v4) - F(v9); v37 = U(r0); }
	s106 = 0xbe58658cu; // 249: s_mov_b32 vcc_lo, 0xbe58658c
	// 250: s_load_dwordx2 s[14:15], s[12:13], 0x3c
	s14 = ubo(2);
	s15 = ubo(3);
	// 251: v_madmk_f32 v12, v12, 0x3ebb67af, v7
	if (ex) { precise float r0 = F(v12) * F(0x3ebb67afu); precise float r1 = r0 + F(v7); v12 = U(r1); }
	// 252: v_mac_f32_e32 v36, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
	if (ex) v33 = s106; // 253: v_mov_b32_e32 v33, vcc_lo
	// 254: s_load_dword s17, s[12:13], 0x44
	s17 = ubo(4);
	// 255: s_load_dwordx2 s[18:19], s[22:23], 0x4e4
	s18 = camu(0x4e4);
	s19 = camu(0x4e8);
	// 256: v_madmk_f32 v13, v15, 0x3f3504f3, v12
	if (ex) { precise float r0 = F(v15) * F(0x3f3504f3u); precise float r1 = r0 + F(v12); v13 = U(r1); }
	// 257: v_madmk_f32 v31, v32, 0x3f3504f3, v12
	if (ex) { precise float r0 = F(v32) * F(0x3f3504f3u); precise float r1 = r0 + F(v12); v31 = U(r1); }
	// 258: v_sub_f32_e32 v12, v8, v26
	if (ex) { precise float r0 = F(v8) - F(v26); v12 = U(r0); }
	// 259: s_load_dwordx2 s[24:25], s[12:13], 0x10
	s24 = ubo(5);
	s25 = ubo(6);
	// 260: v_log_f32_sdwa v3, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v3))))); }
	// 261: v_floor_f32_e32 v34, v13
	if (ex) { v34 = U(floor(F(v13))); }
	// 262: v_floor_f32_e32 v35, v31
	if (ex) { v35 = U(floor(F(v31))); }
	// 263: v_mul_f32_e32 v46, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); v46 = U(r0); }
	// 264: v_sub_f32_e32 v31, v9, v4
	if (ex) { precise float r0 = F(v9) - F(v4); v31 = U(r0); }
	// 265: v_mad_f32 v13, v37, v37, v36
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v36); v13 = U(r1); }
	// 266: v_fma_f32 v36, 0x3c66c2b4, v34, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v34), F(0x3c66c2b4u)); v36 = U(r0); }
	// 267: v_mul_f32_e32 v38, 0x3c66c2b4, v35
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v35); v38 = U(r0); }
	// 268: v_mul_f32_e32 v40, 0x3c66c2b4, v34
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v34); v40 = U(r0); }
	// 269: v_fma_f32 v41, 0x3c66c2b4, v35, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v35), F(0x3c66c2b4u)); v41 = U(r0); }
	// 270: v_mul_f32_e32 v37, 0x3e58658c, v34
	if (ex) { precise float r0 = F(0x3e58658cu) * F(v34); v37 = U(r0); }
	// 271: v_floor_f32_e32 v36, v36
	if (ex) { v36 = U(floor(F(v36))); }
	// 272: v_floor_f32_e32 v38, v38
	if (ex) { v38 = U(floor(F(v38))); }
	// 273: v_add_f32_e32 v43, 1.0, v34
	if (ex) { precise float r0 = F(0x3f800000u) + F(v34); v43 = U(r0); }
	// 274: v_floor_f32_e32 v40, v40
	if (ex) { v40 = U(floor(F(v40))); }
	// 275: v_floor_f32_e32 v41, v41
	if (ex) { v41 = U(floor(F(v41))); }
	// 276: v_add_f32_e32 v42, 1.0, v35
	if (ex) { precise float r0 = F(0x3f800000u) + F(v35); v42 = U(r0); }
	// 277: v_madmk_f32 v37, v35, 0x3e58658c, v37
	if (ex) { precise float r0 = F(v35) * F(0x3e58658cu); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 278: v_mad_f32 v38, 0x428e0000, -v38, v35
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v38)); precise float r1 = r0 + F(v35); v38 = U(r1); }
	// 279: v_mad_f32 v39, 0x428e0000, -v40, v34
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v40)); precise float r1 = r0 + F(v34); v39 = U(r1); }
	// 280: v_mac_f32_e64 v43, 0x428e0000, -v36
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v36)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 281: v_mac_f32_e64 v42, 0x428e0000, -v41
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v41)); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 282: v_sub_f32_e32 v36, v34, v37
	if (ex) { precise float r0 = F(v34) - F(v37); v36 = U(r0); }
	// 283: v_sub_f32_e32 v51, v35, v37
	if (ex) { precise float r0 = F(v35) - F(v37); v51 = U(r0); }
	// 284: v_add_f32_e32 v37, 0x43210000, v38
	if (ex) { precise float r0 = F(0x43210000u) + F(v38); v37 = U(r0); }
	// 285: v_add_f32_e32 v38, 0x41d00000, v43
	if (ex) { precise float r0 = F(0x41d00000u) + F(v43); v38 = U(r0); }
	// 286: v_add_f32_e32 v39, 0x41d00000, v39
	if (ex) { precise float r0 = F(0x41d00000u) + F(v39); v39 = U(r0); }
	// 287: v_add_f32_e32 v40, 0x43210000, v42
	if (ex) { precise float r0 = F(0x43210000u) + F(v42); v40 = U(r0); }
	// 288: v_mac_f32_e64 v36, 0x3f3504f3, -v15
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v15)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 289: v_mul_f32_e32 v34, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); v34 = U(r0); }
	// 290: v_mul_f32_e32 v37, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); v37 = U(r0); }
	// 291: v_mul_f32_e32 v41, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); v41 = U(r0); }
	// 292: v_mul_f32_e32 v39, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); v39 = U(r0); }
	// 293: v_mac_f32_e64 v51, 0x3f3504f3, -v32
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v32)); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 294: v_add_f32_e32 v35, 0x3f13cd3a, v36
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v36); v35 = U(r0); }
	// 295: v_mul_f32_e32 v38, v37, v34
	if (ex) { precise float r0 = F(v37) * F(v34); v38 = U(r0); }
	// 296: v_mul_f32_e32 v34, v41, v34
	if (ex) { precise float r0 = F(v41) * F(v34); v34 = U(r0); }
	// 297: v_mul_f32_e32 v40, v41, v39
	if (ex) { precise float r0 = F(v41) * F(v39); v40 = U(r0); }
	m106 = ex && (F(v36) < F(v51)); // 298: v_cmp_lt_f32_e32 vcc_lo, v36, v51
	// 299: v_mul_f32_e32 v32, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v32 = U(r0); }
	// 300: v_sqrt_f32_e32 v13, v13
	if (ex) { v13 = U(sqrt(flush(F(v13)))); }
	// 302: v_rcp_f32_e32 v45, s14
	if (ex) { v45 = U((1.0 / flush(F(s14)))); }
	s26 = 0x3a83126fu; // 303: s_mov_b32 s26, 0x3a83126f
	if (ex) v38 = m106 ? v38 : v40; // 304: v_cndmask_b32_e32 v38, v40, v38, vcc_lo
	if (ex) v41 = m106 ? v14 : 0xbe58658cu; // 305: v_cndmask_b32_e32 v41, 0xbe58658c, v14, vcc_lo
	if (ex) v14 = m106 ? v33 : 0x3f49e69du; // 306: v_cndmask_b32_e32 v14, 0x3f49e69d, v33, vcc_lo
	// 307: v_mul_f32_e32 v33, v37, v39
	if (ex) { precise float r0 = F(v37) * F(v39); v33 = U(r0); }
	// 308: v_mul_f32_e32 v39, 0x3a89ce48, v34
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v34); v39 = U(r0); }
	// 309: v_mac_f32_e32 v32, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 310: v_add_f32_e32 v37, v41, v36
	if (ex) { precise float r0 = F(v41) + F(v36); v37 = U(r0); }
	// 311: v_mul_f32_e32 v41, 0x3acbdc41, v34
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v34); v41 = U(r0); }
	// 312: v_mul_f32_e32 v44, 0x3a89ce48, v33
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v33); v44 = U(r0); }
	// 313: v_fract_f32_e32 v39, v39
	if (ex) { v39 = U(fract(F(v39))); }
	// 314: v_mul_f32_e32 v50, 0x3acbdc41, v33
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v33); v50 = U(r0); }
	// 315: v_add_f32_e32 v33, 0x3f13cd3a, v51
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v51); v33 = U(r0); }
	// 316: v_fract_f32_e32 v42, v41
	if (ex) { v42 = U(fract(F(v41))); }
	// 317: v_fract_f32_e32 v49, v44
	if (ex) { v49 = U(fract(F(v44))); }
	// 318: v_mul_f32_e32 v44, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); v44 = U(r0); }
	// 319: v_add_f32_e32 v41, 0xbefffeb0, v39
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v39); v41 = U(r0); }
	// 320: v_add_f32_e32 v34, v14, v51
	if (ex) { precise float r0 = F(v14) + F(v51); v34 = U(r0); }
	// 321: v_mul_f32_e32 v14, 0x3a89ce48, v38
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v38); v14 = U(r0); }
	// 322: v_add_f32_e32 v40, 0xbefffeb0, v42
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v42); v40 = U(r0); }
	// 323: v_mac_f32_e32 v44, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 324: v_mul_f32_e32 v38, 0x3acbdc41, v38
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v38); v38 = U(r0); }
	// 325: v_mul_f32_e32 v43, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); v43 = U(r0); }
	// 326: v_fract_f32_e32 v39, v14
	if (ex) { v39 = U(fract(F(v14))); }
	// 327: v_sub_f32_e32 v14, v11, v25
	if (ex) { precise float r0 = F(v11) - F(v25); v14 = U(r0); }
	// 328: v_mul_f32_e32 v47, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); v47 = U(r0); }
	// 329: v_fract_f32_e32 v38, v38
	if (ex) { v38 = U(fract(F(v38))); }
	// 330: v_sub_f32_e32 v48, 0.5, v32
	if (ex) { precise float r0 = F(0x3f000000u) - F(v32); v48 = U(r0); }
	// 331: v_add_f32_e32 v39, 0xbefffeb0, v39
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v39); v39 = U(r0); }
	// 332: v_mac_f32_e32 v46, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 333: v_mac_f32_e32 v43, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 334: v_add_f32_e32 v38, 0xbefffeb0, v38
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v38); v38 = U(r0); }
	// 335: v_mul_f32_e32 v32, v41, v36
	if (ex) { precise float r0 = F(v41) * F(v36); v32 = U(r0); }
	// 336: v_add_f32_e32 v36, 0xbefffeb0, v49
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v49); v36 = U(r0); }
	// 337: v_fract_f32_e32 v49, v50
	if (ex) { v49 = U(fract(F(v50))); }
	// 338: v_sub_f32_e32 v41, 0.5, v44
	if (ex) { precise float r0 = F(0x3f000000u) - F(v44); v41 = U(r0); }
	// 339: v_mac_f32_e32 v46, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 340: v_mul_f32_e32 v42, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); v42 = U(r0); }
	// 341: v_sub_f32_e32 v43, 0.5, v43
	if (ex) { precise float r0 = F(0x3f000000u) - F(v43); v43 = U(r0); }
	// 342: v_max_f32_e32 v48, 0, v48
	if (ex) { v48 = U(fmax_e(F(0x00000000u), F(v48))); }
	// 343: v_max_f32_e32 v41, 0, v41
	if (ex) { v41 = U(fmax_e(F(0x00000000u), F(v41))); }
	// 344: v_mad_f32 v45, -v13, v45, 1.0
	if (ex) { precise float r0 = (-F(v13)) * F(v45); precise float r1 = r0 + F(0x3f800000u); v45 = U(r1); }
	// 345: v_mac_f32_e32 v47, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 346: v_mul_f32_e32 v50, v39, v37
	if (ex) { precise float r0 = F(v39) * F(v37); v50 = U(r0); }
	// 347: v_add_f32_e32 v39, 0xbefffeb0, v49
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v49); v39 = U(r0); }
	// 348: v_rsq_f32_e32 v37, v46
	if (ex) { v37 = U(inversesqrt(flush(F(v46)))); }
	// 349: v_mul_f32_e32 v41, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); v41 = U(r0); }
	// 350: v_max_f32_e32 v43, 0, v43
	if (ex) { v43 = U(fmax_e(F(0x00000000u), F(v43))); }
	// 351: v_rsq_f32_e32 v47, v47
	if (ex) { v47 = U(inversesqrt(flush(F(v47)))); }
	// 352: v_mul_f32_e32 v48, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); v48 = U(r0); }
	// 353: v_max_f32_e32 v44, 0, v45
	if (ex) { v44 = U(fmax_e(F(0x00000000u), F(v45))); }
	m106 = ex && (0x7fffffffu < v30); // 355: v_cmp_lt_u32_e32 vcc_lo, 0x7fffffff, v30
	// 356: v_mac_f32_e32 v42, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 357: v_mac_f32_e32 v32, v51, v40
	if (ex) { precise float r0 = F(v51) * F(v40); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 358: v_mul_f32_e32 v40, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v40 = U(r0); }
	// 359: v_mul_f32_e32 v45, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); v45 = U(r0); }
	// 360: v_mul_f32_e32 v46, v36, v35
	if (ex) { precise float r0 = F(v36) * F(v35); v46 = U(r0); }
	// 361: v_mul_f32_e32 v36, v12, v37
	if (ex) { precise float r0 = F(v12) * F(v37); v36 = U(r0); }
	// 362: v_mul_f32_e32 v48, s15, v44
	if (ex) { precise float r0 = F(s15) * F(v44); v48 = U(r0); }
	// 363: v_mac_f32_e32 v40, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 364: v_mac_f32_e32 v50, v34, v38
	if (ex) { precise float r0 = F(v34) * F(v38); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 365: v_rsq_f32_e32 v38, v42
	if (ex) { v38 = U(inversesqrt(flush(F(v42)))); }
	// 366: v_mul_f32_e32 v42, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); v42 = U(r0); }
	// 367: v_mul_f32_e32 v43, v47, v32
	if (ex) { precise float r0 = F(v47) * F(v32); v43 = U(r0); }
	// 368: v_rsq_f32_e32 v40, v40
	if (ex) { v40 = U(inversesqrt(flush(F(v40)))); }
	// 369: v_mul_f32_e32 v47, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); v47 = U(r0); }
	// 370: v_mul_f32_e32 v34, v38, v50
	if (ex) { precise float r0 = F(v38) * F(v50); v34 = U(r0); }
	// 371: v_mul_f32_e32 v35, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); v35 = U(r0); }
	// 372: v_mul_f32_e32 v42, v45, v43
	if (ex) { precise float r0 = F(v45) * F(v43); v42 = U(r0); }
	// 373: v_mul_f32_e32 v43, v29, v36
	if (ex) { precise float r0 = F(v29) * F(v36); v43 = U(r0); }
	// 374: v_mul_f32_e32 v36, v14, v37
	if (ex) { precise float r0 = F(v14) * F(v37); v36 = U(r0); }
	// 375: v_mul_f32_e32 v44, v31, v37
	if (ex) { precise float r0 = F(v31) * F(v37); v44 = U(r0); }
	// 376: v_mac_f32_e32 v46, v33, v39
	if (ex) { precise float r0 = F(v33) * F(v39); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 377: v_mul_f32_e32 v39, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); v39 = U(r0); }
	// 378: v_mul_f32_e32 v33, 0x3da2f983, v27
	if (ex) { precise float r0 = F(0x3da2f983u) * F(v27); v33 = U(r0); }
	// 379: v_mac_f32_e32 v47, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 380: v_mac_f32_e32 v42, v34, v35
	if (ex) { precise float r0 = F(v34) * F(v35); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 381: v_mul_f32_e32 v38, v40, v46
	if (ex) { precise float r0 = F(v40) * F(v46); v38 = U(r0); }
	// 382: v_mul_f32_e32 v40, v28, v36
	if (ex) { precise float r0 = F(v28) * F(v36); v40 = U(r0); }
	// 383: v_sin_f32_e32 v35, v33
	if (ex) { v35 = U(sin_e(F(v33))); }
	// 384: v_mul_f32_sdwa v36, -v29, v36 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = (-F(v29)) * F(v36); v36 = U(r0); }
	// 385: v_mac_f32_e32 v47, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 386: v_mac_f32_e64 v43, v44, -v28
	if (ex) { precise float r0 = F(v44) * (-F(v28)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 387: v_mac_f32_e32 v42, v38, v39
	if (ex) { precise float r0 = F(v38) * F(v39); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 388: v_cvt_f32_ubyte2_e32 v39, v30
	if (ex) { v39 = U(float((v30 >> 16u) & 0xffu)); }
	// 389: v_mul_f32_e32 v34, v40, v35
	if (ex) { precise float r0 = F(v40) * F(v35); v34 = U(r0); }
	// 390: v_sqrt_f32_e32 v29, v47
	if (ex) { v29 = U(sqrt(flush(F(v47)))); }
	// 391: v_mul_f32_e32 v28, v43, v35
	if (ex) { precise float r0 = F(v43) * F(v35); v28 = U(r0); }
	// 392: v_sub_f32_e32 v43, 1.0, v27
	if (ex) { precise float r0 = F(0x3f800000u) - F(v27); v43 = U(r0); }
	// 393: v_mul_f32_e32 v40, 0x3b808081, v39
	if (ex) { precise float r0 = F(0x3b808081u) * F(v39); v40 = U(r0); }
	// 394: v_mul_f32_e32 v45, v36, v35
	if (ex) { precise float r0 = F(v36) * F(v35); v45 = U(r0); }
	// 395: v_mul_f32_e32 v35, 0x42c6689f, v42
	if (ex) { precise float r0 = F(0x42c6689fu) * F(v42); v35 = U(r0); }
	// 396: v_mul_f32_e32 v41, 0x3d638e39, v29
	if (ex) { precise float r0 = F(0x3d638e39u) * F(v29); v41 = U(r0); }
	// 397: v_mul_f32_e32 v38, v28, v31
	if (ex) { precise float r0 = F(v28) * F(v31); v38 = U(r0); }
	if (ex) v40 = m106 ? v40 : v15; // 398: v_cndmask_b32_e32 v40, v15, v40, vcc_lo
	// 399: s_load_dword vcc_lo, s[12:13], 0x20
	s106 = ubo(7);
	// 400: v_mul_f32_e32 v36, v45, v14
	if (ex) { precise float r0 = F(v45) * F(v14); v36 = U(r0); }
	// 401: v_mul_f32_e32 v32, v34, v12
	if (ex) { precise float r0 = F(v34) * F(v12); v32 = U(r0); }
	// 402: v_mul_f32_sdwa v46, v41, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(v41) * F(v41); float cl = clamp(r0, 0.0, 1.0); v46 = U(cl); }
	// 403: v_mac_f32_e32 v48, s17, v40
	if (ex) { precise float r0 = F(s17) * F(v40); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 405: v_mul_f32_sdwa v39, vcc_lo, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s106) * F(s18); v39 = U(r0); }
	// 406: s_load_dword vcc_lo, s[12:13], 0x2c
	s106 = ubo(8);
	// 407: v_mac_f32_e64 v38, v14, -v34 mul:2
	if (ex) { precise float r0 = F(v14) * (-F(v34)); precise float r1 = r0 + F(v38); precise float om = r1 * 2.0; v38 = U(om); }
	// 408: v_mac_f32_e64 v36, v12, -v28 mul:2
	if (ex) { precise float r0 = F(v12) * (-F(v28)); precise float r1 = r0 + F(v36); precise float om = r1 * 2.0; v36 = U(om); }
	// 409: v_mac_f32_e64 v32, v31, -v45 mul:2
	if (ex) { precise float r0 = F(v31) * (-F(v45)); precise float r1 = r0 + F(v32); precise float om = r1 * 2.0; v32 = U(om); }
	// 410: v_mac_f32_e32 v48, s16, v39
	if (ex) { precise float r0 = F(s16) * F(v39); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 412: v_mul_f32_e32 v39, vcc_lo, v10
	if (ex) { precise float r0 = F(s106) * F(v10); v39 = U(r0); }
	// 413: s_load_dword vcc_lo, s[12:13], 0x18
	s106 = ubo(9);
	// 414: v_rsq_f32_e32 v37, v47
	if (ex) { v37 = U(inversesqrt(flush(F(v47)))); }
	// 415: v_cos_f32_e32 v27, v33
	if (ex) { v27 = U(cos_e(F(v33))); }
	// 416: v_mul_f32_e32 v44, 0.15915494, v48
	if (ex) { precise float r0 = F(0x3e22f983u) * F(v48); v44 = U(r0); }
	// 417: v_mul_f32_e32 v42, v28, v36
	if (ex) { precise float r0 = F(v28) * F(v36); v42 = U(r0); }
	// 419: v_mul_f32_e32 v33, vcc_lo, v46
	if (ex) { precise float r0 = F(s106) * F(v46); v33 = U(r0); }
	// 420: v_mul_f32_e32 v41, v34, v38
	if (ex) { precise float r0 = F(v34) * F(v38); v41 = U(r0); }
	// 421: v_mul_f32_e32 v49, v45, v32
	if (ex) { precise float r0 = F(v45) * F(v32); v49 = U(r0); }
	// 422: v_max_f32_e32 v47, 0x3ecccccd, v43
	if (ex) { v47 = U(fmax_e(F(0x3ecccccdu), F(v43))); }
	// 423: v_sin_f32_e32 v43, v44
	if (ex) { v43 = U(sin_e(F(v44))); }
	m106 = ex && (F(0x3a83126fu) < F(v29)); // 424: v_cmp_lt_f32_e32 vcc_lo, 0x3a83126f, v29
	// 425: v_mul_f32_e32 v0, v0, v37
	if (ex) { precise float r0 = F(v0) * F(v37); v0 = U(r0); }
	// 426: v_mad_f32 v29, v27, v38, v12
	if (ex) { precise float r0 = F(v27) * F(v38); precise float r1 = r0 + F(v12); v29 = U(r1); }
	// 427: v_mul_f32_e32 v1, v1, v37
	if (ex) { precise float r0 = F(v1) * F(v37); v1 = U(r0); }
	// 428: v_mul_f32_e32 v2, v2, v37
	if (ex) { precise float r0 = F(v2) * F(v37); v2 = U(r0); }
	// 429: v_mad_f32 v28, -v28, v38, v49
	if (ex) { precise float r0 = (-F(v28)) * F(v38); precise float r1 = r0 + F(v49); v28 = U(r1); }
	// 430: v_mac_f32_e64 v42, v32, -v34
	if (ex) { precise float r0 = F(v32) * (-F(v34)); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 431: v_mad_f32 v34, v43, v35, 1.0
	if (ex) { precise float r0 = F(v43) * F(v35); precise float r1 = r0 + F(0x3f800000u); v34 = U(r1); }
	// 432: v_mac_f32_e64 v41, v36, -v45
	if (ex) { precise float r0 = F(v36) * (-F(v45)); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 433: v_mac_f32_e32 v14, v32, v27
	if (ex) { precise float r0 = F(v32) * F(v27); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 434: v_mad_f32 v27, v27, v36, v31
	if (ex) { precise float r0 = F(v27) * F(v36); precise float r1 = r0 + F(v31); v27 = U(r1); }
	if (ex) v0 = m106 ? v0 : 0x3f800000u; // 435: v_cndmask_b32_e32 v0, 1.0, v0, vcc_lo
	// 436: v_mac_f32_e32 v34, s19, v39
	if (ex) { precise float r0 = F(s19) * F(v39); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 437: v_add_f32_e32 v29, v29, v42
	if (ex) { precise float r0 = F(v29) + F(v42); v29 = U(r0); }
	if (ex) v1 = m106 ? v1 : 0x00000000u; // 438: v_cndmask_b32_e32 v1, 0, v1, vcc_lo
	// 439: v_add_f32_e32 v14, v14, v41
	if (ex) { precise float r0 = F(v14) + F(v41); v14 = U(r0); }
	if (ex) v12 = m106 ? v2 : 0x00000000u; // 440: v_cndmask_b32_e32 v12, 0, v2, vcc_lo
	// 441: v_mul_f32_e32 v31, v33, v34
	if (ex) { precise float r0 = F(v33) * F(v34); v31 = U(r0); }
	// 442: v_add_f32_e32 v27, v27, v28
	if (ex) { precise float r0 = F(v27) + F(v28); v27 = U(r0); }
	// 443: v_add_f32_e32 v29, v29, v26
	if (ex) { precise float r0 = F(v29) + F(v26); v29 = U(r0); }
	// 444: v_mul_f32_e32 v37, s25, v3
	if (ex) { precise float r0 = F(s25) * F(v3); v37 = U(r0); }
	// 445: v_add_f32_e32 v32, v14, v25
	if (ex) { precise float r0 = F(v14) + F(v25); v32 = U(r0); }
	// 446: v_mul_f32_e32 v10, v31, v47
	if (ex) { precise float r0 = F(v31) * F(v47); v10 = U(r0); }
	// 447: v_add_f32_e32 v27, v27, v4
	if (ex) { precise float r0 = F(v27) + F(v4); v27 = U(r0); }
	// 448: v_sub_f32_e32 v14, v29, v8
	if (ex) { precise float r0 = F(v29) - F(v8); v14 = U(r0); }
	// 449: v_exp_f32_e32 v36, v37
	if (ex) { v36 = U(exp2(flush(F(v37)))); }
	// 450: v_sub_f32_e32 v32, v32, v11
	if (ex) { precise float r0 = F(v32) - F(v11); v32 = U(r0); }
	// 451: v_mul_f32_e32 v31, v0, v10
	if (ex) { precise float r0 = F(v0) * F(v10); v31 = U(r0); }
	// 452: v_mul_f32_e32 v28, v1, v10
	if (ex) { precise float r0 = F(v1) * F(v10); v28 = U(r0); }
	// 453: v_mul_f32_e32 v3, v12, v10
	if (ex) { precise float r0 = F(v12) * F(v10); v3 = U(r0); }
	// 454: v_sub_f32_e32 v29, v27, v9
	if (ex) { precise float r0 = F(v27) - F(v9); v29 = U(r0); }
	m106 = m36; // 455: s_mov_b64 vcc, s[36:37]
	// 456: v_mac_f32_e32 v31, s24, v24
	if (ex) { precise float r0 = F(s24) * F(v24); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 457: v_mac_f32_e32 v28, s24, v22
	if (ex) { precise float r0 = F(s24) * F(v22); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 458: v_mac_f32_e32 v3, s24, v16
	if (ex) { precise float r0 = F(s24) * F(v16); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 459: v_mac_f32_e32 v14, v36, v31
	if (ex) { precise float r0 = F(v36) * F(v31); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 460: v_mad_f32 v2, v28, v36, v32
	if (ex) { precise float r0 = F(v28) * F(v36); precise float r1 = r0 + F(v32); v2 = U(r1); }
	// 461: v_mac_f32_e32 v29, v36, v3
	if (ex) { precise float r0 = F(v36) * F(v3); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 462: v_add_f32_e32 v8, v8, v14
	if (ex) { precise float r0 = F(v8) + F(v14); v8 = U(r0); }
	// 463: v_add_f32_e32 v10, v11, v2
	if (ex) { precise float r0 = F(v11) + F(v2); v10 = U(r0); }
	// 464: v_add_f32_e32 v9, v9, v29
	if (ex) { precise float r0 = F(v9) + F(v29); v9 = U(r0); }
	ex = ex && !(F(v13) < F(s26)); // 465: v_cmpx_nlt_f32_sdwa v13, s26 src0_sel:DWORD src1_sel:DWORD
	// 466: s_cbranch_execz 16  (por carril: no-op)
	// 467: v_sub_f32_e32 v2, v8, v26
	if (ex) { precise float r0 = F(v8) - F(v26); v2 = U(r0); }
	// 468: v_sub_f32_e32 v3, v10, v25
	if (ex) { precise float r0 = F(v10) - F(v25); v3 = U(r0); }
	// 469: v_sub_f32_e32 v8, v9, v4
	if (ex) { precise float r0 = F(v9) - F(v4); v8 = U(r0); }
	// 470: v_mul_f32_e32 v9, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); v9 = U(r0); }
	// 471: v_mac_f32_e32 v9, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 472: v_mac_f32_e32 v9, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 473: v_rsq_f32_e32 v9, v9
	if (ex) { v9 = U(inversesqrt(flush(F(v9)))); }
	// 474: v_mul_f32_e32 v2, v2, v9
	if (ex) { precise float r0 = F(v2) * F(v9); v2 = U(r0); }
	// 475: v_mul_f32_e32 v3, v3, v9
	if (ex) { precise float r0 = F(v3) * F(v9); v3 = U(r0); }
	// 476: v_mul_f32_e32 v9, v8, v9
	if (ex) { precise float r0 = F(v8) * F(v9); v9 = U(r0); }
	// 477: v_mad_f32 v8, v2, v13, v26
	if (ex) { precise float r0 = F(v2) * F(v13); precise float r1 = r0 + F(v26); v8 = U(r1); }
	// 478: v_mad_f32 v10, v3, v13, v25
	if (ex) { precise float r0 = F(v3) * F(v13); precise float r1 = r0 + F(v25); v10 = U(r1); }
	// 479: v_mad_f32 v9, v9, v13, v4
	if (ex) { precise float r0 = F(v9) * F(v13); precise float r1 = r0 + F(v4); v9 = U(r1); }
	ex = m106; // 480: s_mov_b64 exec, vcc
	// 482: v_mul_f32_e32 v14, v0, v8
	if (ex) { precise float r0 = F(v0) * F(v8); v14 = U(r0); }
	// 484: s_load_dword vcc_hi, s[12:13], 0x38
	s107 = ubo(10);
	// 485: s_load_dword vcc_lo, s[12:13], 0x28
	s106 = ubo(11);
	s9 = 0x3f49e69du; // 486: s_mov_b32 s9, 0x3f49e69d
	// 487: v_mac_f32_e32 v14, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	s10 = 0xbe58658cu; // 488: s_mov_b32 s10, 0xbe58658c
	if (ex) v11 = s9; // 489: v_mov_b32_e32 v11, s9
	// 491: buffer_load_format_xyz v[0:2], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(32, v5, 0u); v0 = t[0]; v1 = t[1]; v2 = t[2]; }
	// 492: buffer_load_format_xy v[3:4], v5, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(36, v5, 0u); v3 = t[0]; v4 = t[1]; }
	// 493: v_mad_f32 v12, v12, v9, v14
	if (ex) { precise float r0 = F(v12) * F(v9); precise float r1 = r0 + F(v14); v12 = U(r1); }
	// 494: v_mul_f32_sdwa v14, vcc_hi, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s107) * F(s18); v14 = U(r0); }
	// 495: s_load_dword vcc_hi, s[12:13], 0x48
	s107 = ubo(12);
	if (ex) v13 = s10; // 496: v_mov_b32_e32 v13, s10
	// 497: v_mul_f32_e32 v5, vcc_lo, v46
	if (ex) { precise float r0 = F(s106) * F(v46); v5 = U(r0); }
	// 498: v_mul_f32_e32 v15, 0x3f3504f3, v12
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v12); v15 = U(r0); }
	// 499: v_mul_f32_e32 v14, s16, v14
	if (ex) { precise float r0 = F(s16) * F(v14); v14 = U(r0); }
	// 500: s_load_dwordx16 s[24:39], s[22:23], 0xc0
	s24 = camu(0xc0);
	s25 = camu(0xc4);
	s26 = camu(0xc8);
	s27 = camu(0xcc);
	s28 = camu(0xd0);
	s29 = camu(0xd4);
	s30 = camu(0xd8);
	s31 = camu(0xdc);
	s32 = camu(0xe0);
	s33 = camu(0xe4);
	s34 = camu(0xe8);
	s35 = camu(0xec);
	s36 = camu(0xf0);
	s37 = camu(0xf4);
	s38 = camu(0xf8);
	s39 = camu(0xfc);
	// 501: s_load_dwordx2 s[8:9], s[22:23], 0x1c0
	s8 = camu(0x1c0);
	s9 = camu(0x1c4);
	// 502: v_madmk_f32 v15, v15, 0x3ebb67af, v7
	if (ex) { precise float r0 = F(v15) * F(0x3ebb67afu); precise float r1 = r0 + F(v7); v15 = U(r1); }
	// 504: v_mac_f32_e32 v14, vcc_hi, v12
	if (ex) { precise float r0 = F(s107) * F(v12); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 505: v_madmk_f32 v7, v12, 0x3f3504f3, v15
	if (ex) { precise float r0 = F(v12) * F(0x3f3504f3u); precise float r1 = r0 + F(v15); v7 = U(r1); }
	// 506: v_add_f32_e32 v15, v6, v15
	if (ex) { precise float r0 = F(v6) + F(v15); v15 = U(r0); }
	// 507: v_mul_f32_e32 v25, 0.15915494, v14
	if (ex) { precise float r0 = F(0x3e22f983u) * F(v14); v25 = U(r0); }
	// 508: v_floor_f32_e32 v14, v7
	if (ex) { v14 = U(floor(F(v7))); }
	// 509: v_floor_f32_e32 v15, v15
	if (ex) { v15 = U(floor(F(v15))); }
	// 510: v_sin_f32_e32 v7, v25
	if (ex) { v7 = U(sin_e(F(v25))); }
	// 511: v_fma_f32 v26, 0x3c66c2b4, v14, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v14), F(0x3c66c2b4u)); v26 = U(r0); }
	// 512: v_mul_f32_e32 v28, 0x3c66c2b4, v15
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v15); v28 = U(r0); }
	// 513: v_mul_f32_e32 v29, 0x3c66c2b4, v14
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v14); v29 = U(r0); }
	// 514: v_fma_f32 v30, 0x3c66c2b4, v15, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v15), F(0x3c66c2b4u)); v30 = U(r0); }
	// 515: v_mul_f32_e32 v25, 0x3e58658c, v14
	if (ex) { precise float r0 = F(0x3e58658cu) * F(v14); v25 = U(r0); }
	// 516: v_floor_f32_e32 v26, v26
	if (ex) { v26 = U(floor(F(v26))); }
	// 517: v_add_f32_e32 v32, 1.0, v14
	if (ex) { precise float r0 = F(0x3f800000u) + F(v14); v32 = U(r0); }
	// 518: v_floor_f32_e32 v28, v28
	if (ex) { v28 = U(floor(F(v28))); }
	// 519: v_floor_f32_e32 v29, v29
	if (ex) { v29 = U(floor(F(v29))); }
	// 520: v_floor_f32_e32 v30, v30
	if (ex) { v30 = U(floor(F(v30))); }
	// 521: v_add_f32_e32 v31, 1.0, v15
	if (ex) { precise float r0 = F(0x3f800000u) + F(v15); v31 = U(r0); }
	// 522: v_madmk_f32 v25, v15, 0x3e58658c, v25
	if (ex) { precise float r0 = F(v15) * F(0x3e58658cu); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 523: v_mad_f32 v27, 0x428e0000, -v28, v15
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v28)); precise float r1 = r0 + F(v15); v27 = U(r1); }
	// 524: v_mad_f32 v28, 0x428e0000, -v29, v14
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v29)); precise float r1 = r0 + F(v14); v28 = U(r1); }
	// 525: v_mac_f32_e64 v32, 0x428e0000, -v26
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v26)); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 526: v_mac_f32_e64 v31, 0x428e0000, -v30
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v30)); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 527: v_sub_f32_e32 v36, v14, v25
	if (ex) { precise float r0 = F(v14) - F(v25); v36 = U(r0); }
	// 528: v_sub_f32_e32 v15, v15, v25
	if (ex) { precise float r0 = F(v15) - F(v25); v15 = U(r0); }
	// 529: v_add_f32_e32 v26, 0x43210000, v27
	if (ex) { precise float r0 = F(0x43210000u) + F(v27); v26 = U(r0); }
	// 530: v_add_f32_e32 v25, 0x41d00000, v32
	if (ex) { precise float r0 = F(0x41d00000u) + F(v32); v25 = U(r0); }
	// 531: v_add_f32_e32 v27, 0x41d00000, v28
	if (ex) { precise float r0 = F(0x41d00000u) + F(v28); v27 = U(r0); }
	// 532: v_add_f32_e32 v28, 0x43210000, v31
	if (ex) { precise float r0 = F(0x43210000u) + F(v31); v28 = U(r0); }
	// 533: v_sub_f32_e32 v6, v15, v6
	if (ex) { precise float r0 = F(v15) - F(v6); v6 = U(r0); }
	// 534: v_mul_f32_e32 v26, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); v26 = U(r0); }
	// 535: v_mul_f32_e32 v14, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); v14 = U(r0); }
	// 536: v_mul_f32_e32 v29, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); v29 = U(r0); }
	// 537: v_mul_f32_e32 v27, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); v27 = U(r0); }
	// 538: v_mac_f32_e64 v36, 0x3f3504f3, -v12
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v12)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 539: v_mul_f32_e32 v15, v14, v26
	if (ex) { precise float r0 = F(v14) * F(v26); v15 = U(r0); }
	// 540: v_mul_f32_e32 v26, v29, v26
	if (ex) { precise float r0 = F(v29) * F(v26); v26 = U(r0); }
	// 541: v_mul_f32_e32 v28, v29, v27
	if (ex) { precise float r0 = F(v29) * F(v27); v28 = U(r0); }
	m106 = ex && (F(v36) < F(v6)); // 542: v_cmp_lt_f32_e32 vcc_lo, v36, v6
	// 543: v_mul_f32_e32 v12, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v12 = U(r0); }
	// 544: v_mul_f32_e32 v14, v14, v27
	if (ex) { precise float r0 = F(v14) * F(v27); v14 = U(r0); }
	if (ex) v27 = m106 ? v15 : v28; // 545: v_cndmask_b32_e32 v27, v28, v15, vcc_lo
	if (ex) v29 = m106 ? v11 : 0xbe58658cu; // 546: v_cndmask_b32_e32 v29, 0xbe58658c, v11, vcc_lo
	if (ex) v11 = m106 ? v13 : 0x3f49e69du; // 547: v_cndmask_b32_e32 v11, 0x3f49e69d, v13, vcc_lo
	// 548: v_mul_f32_e32 v13, 0x3a89ce48, v26
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v26); v13 = U(r0); }
	// 549: v_mul_f32_e32 v28, 0x3acbdc41, v26
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v26); v28 = U(r0); }
	// 550: v_mul_f32_e32 v31, 0x3a89ce48, v14
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v14); v31 = U(r0); }
	// 551: v_add_f32_e32 v15, v29, v36
	if (ex) { precise float r0 = F(v29) + F(v36); v15 = U(r0); }
	// 552: v_add_f32_e32 v11, v11, v6
	if (ex) { precise float r0 = F(v11) + F(v6); v11 = U(r0); }
	// 553: v_fract_f32_e32 v30, v13
	if (ex) { v30 = U(fract(F(v13))); }
	// 554: v_mul_f32_e32 v13, 0x3a89ce48, v27
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v27); v13 = U(r0); }
	// 555: v_mul_f32_e32 v27, 0x3acbdc41, v27
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v27); v27 = U(r0); }
	// 556: v_mul_f32_e32 v37, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); v37 = U(r0); }
	// 557: v_fract_f32_e32 v29, v28
	if (ex) { v29 = U(fract(F(v28))); }
	// 558: v_add_f32_e32 v28, 0xbefffeb0, v30
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v30); v28 = U(r0); }
	// 559: v_fract_f32_e32 v30, v13
	if (ex) { v30 = U(fract(F(v13))); }
	// 560: v_add_f32_e32 v13, 0x3f13cd3a, v36
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v36); v13 = U(r0); }
	// 561: v_mac_f32_e32 v12, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 562: v_fract_f32_e32 v25, v27
	if (ex) { v25 = U(fract(F(v27))); }
	// 563: v_add_f32_e32 v26, 0xbefffeb0, v29
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v29); v26 = U(r0); }
	// 564: v_add_f32_e32 v27, 0xbefffeb0, v30
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v30); v27 = U(r0); }
	// 565: v_mul_f32_e32 v32, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); v32 = U(r0); }
	// 566: v_sub_f32_e32 v33, 0.5, v12
	if (ex) { precise float r0 = F(0x3f000000u) - F(v12); v33 = U(r0); }
	// 567: v_fract_f32_e32 v34, v31
	if (ex) { v34 = U(fract(F(v31))); }
	// 568: v_mul_f32_e32 v35, 0x3acbdc41, v14
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v14); v35 = U(r0); }
	// 569: v_add_f32_e32 v14, 0x3f13cd3a, v6
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v6); v14 = U(r0); }
	// 570: v_mul_f32_e32 v31, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); v31 = U(r0); }
	// 571: v_mac_f32_e32 v37, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 572: v_add_f32_e32 v25, 0xbefffeb0, v25
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v25); v25 = U(r0); }
	// 573: v_mul_f32_e32 v38, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); v38 = U(r0); }
	// 574: v_mul_f32_e32 v36, v28, v36
	if (ex) { precise float r0 = F(v28) * F(v36); v36 = U(r0); }
	// 575: v_max_f32_e32 v33, 0, v33
	if (ex) { v33 = U(fmax_e(F(0x00000000u), F(v33))); }
	// 576: v_sub_f32_e32 v30, 0.5, v37
	if (ex) { precise float r0 = F(0x3f000000u) - F(v37); v30 = U(r0); }
	// 577: v_add_f32_e32 v12, 0xbefffeb0, v34
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v34); v12 = U(r0); }
	// 578: v_fract_f32_e32 v34, v35
	if (ex) { v34 = U(fract(F(v35))); }
	// 579: v_mac_f32_e32 v32, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 580: v_mac_f32_e32 v31, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 581: v_mul_f32_e32 v35, v27, v15
	if (ex) { precise float r0 = F(v27) * F(v15); v35 = U(r0); }
	// 582: v_max_f32_e32 v29, 0, v30
	if (ex) { v29 = U(fmax_e(F(0x00000000u), F(v30))); }
	// 583: v_mul_f32_e32 v33, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); v33 = U(r0); }
	// 584: v_rsq_f32_e32 v32, v32
	if (ex) { v32 = U(inversesqrt(flush(F(v32)))); }
	// 585: v_sub_f32_e32 v30, 0.5, v31
	if (ex) { precise float r0 = F(0x3f000000u) - F(v31); v30 = U(r0); }
	// 586: v_mac_f32_e32 v38, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 587: v_mac_f32_e32 v36, v6, v26
	if (ex) { precise float r0 = F(v6) * F(v26); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 588: v_add_f32_e32 v6, 0xbefffeb0, v34
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v34); v6 = U(r0); }
	// 589: v_mul_f32_e32 v34, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); v34 = U(r0); }
	// 590: v_mul_f32_e32 v27, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); v27 = U(r0); }
	// 591: v_rsq_f32_e32 v15, v38
	if (ex) { v15 = U(inversesqrt(flush(F(v38)))); }
	// 592: v_mul_f32_e32 v26, v32, v36
	if (ex) { precise float r0 = F(v32) * F(v36); v26 = U(r0); }
	// 593: v_max_f32_e32 v28, 0, v30
	if (ex) { v28 = U(fmax_e(F(0x00000000u), F(v30))); }
	// 594: v_mac_f32_e32 v35, v11, v25
	if (ex) { precise float r0 = F(v11) * F(v25); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 595: v_mul_f32_e32 v25, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); v25 = U(r0); }
	// 596: v_mul_f32_e32 v29, v12, v13
	if (ex) { precise float r0 = F(v12) * F(v13); v29 = U(r0); }
	// 597: v_mac_f32_e32 v34, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 598: v_mul_f32_e32 v13, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); v13 = U(r0); }
	// 599: v_mul_f32_e32 v11, v15, v35
	if (ex) { precise float r0 = F(v15) * F(v35); v11 = U(r0); }
	// 600: v_mul_f32_e32 v15, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); v15 = U(r0); }
	// 601: v_mul_f32_e32 v25, v27, v26
	if (ex) { precise float r0 = F(v27) * F(v26); v25 = U(r0); }
	// 602: v_rsq_f32_e32 v12, v34
	if (ex) { v12 = U(inversesqrt(flush(F(v34)))); }
	// 603: v_mac_f32_e32 v29, v14, v6
	if (ex) { precise float r0 = F(v14) * F(v6); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 604: v_mac_f32_e32 v25, v11, v15
	if (ex) { precise float r0 = F(v11) * F(v15); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 606: v_mad_f32 v1, 2.0, v1, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v1); precise float r1 = r0 + (-F(0x3f800000u)); v1 = U(r1); }
	// 607: v_mul_f32_e32 v6, v12, v29
	if (ex) { precise float r0 = F(v12) * F(v29); v6 = U(r0); }
	// 608: v_mul_f32_e32 v12, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); v12 = U(r0); }
	// 609: v_mad_f32 v2, 2.0, v2, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v2); precise float r1 = r0 + (-F(0x3f800000u)); v2 = U(r1); }
	// 610: v_mac_f32_e32 v25, v6, v12
	if (ex) { precise float r0 = F(v6) * F(v12); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 611: v_mul_f32_e32 v6, 0x42c6689f, v25
	if (ex) { precise float r0 = F(0x42c6689fu) * F(v25); v6 = U(r0); }
	// 612: v_mad_f32 v6, 0.5, v6, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 613: v_mul_f32_e32 v6, v7, v6
	if (ex) { precise float r0 = F(v7) * F(v6); v6 = U(r0); }
	// 614: v_mul_f32_e32 v5, v5, v6
	if (ex) { precise float r0 = F(v5) * F(v6); v5 = U(r0); }
	// 615: v_mad_f32 v6, 2.0, v0, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v0); precise float r1 = r0 + (-F(0x3f800000u)); v6 = U(r1); }
	if (ex) v0 = pkrtz(F(v3), F(v4)); // 617: v_cvt_pkrtz_f16_f32_e32 v0, v3, v4
	// 618: v_mul_f32_e32 v3, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); v3 = U(r0); }
	// 619: v_mac_f32_e32 v3, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 620: v_mac_f32_e32 v3, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 621: v_sub_f32_e32 v4, 2.0, v3
	if (ex) { precise float r0 = F(0x40000000u) - F(v3); v4 = U(r0); }
	// 622: v_sub_f32_e32 v3, 1.0, v3
	if (ex) { precise float r0 = F(0x3f800000u) - F(v3); v3 = U(r0); }
	// 623: v_sqrt_f32_e32 v4, v4
	if (ex) { v4 = U(sqrt(flush(F(v4)))); }
	// 624: v_mul_f32_e32 v7, v6, v4
	if (ex) { precise float r0 = F(v6) * F(v4); v7 = U(r0); }
	// 625: v_mul_f32_e32 v1, v1, v4
	if (ex) { precise float r0 = F(v1) * F(v4); v1 = U(r0); }
	// 626: v_mul_f32_e32 v2, v2, v4
	if (ex) { precise float r0 = F(v2) * F(v4); v2 = U(r0); }
	// 627: v_mul_f32_e32 v4, -2.0, v7
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v7); v4 = U(r0); }
	// 628: v_mul_f32_e32 v6, 2.0, v1
	if (ex) { precise float r0 = F(0x40000000u) * F(v1); v6 = U(r0); }
	// 629: v_mul_f32_e32 v11, v7, v4
	if (ex) { precise float r0 = F(v7) * F(v4); v11 = U(r0); }
	// 630: v_mul_f32_e32 v7, v3, v4
	if (ex) { precise float r0 = F(v3) * F(v4); v7 = U(r0); }
	// 631: v_mul_f32_e32 v12, v3, v6
	if (ex) { precise float r0 = F(v3) * F(v6); v12 = U(r0); }
	// 632: v_mac_f32_e64 v11, v6, -v1
	if (ex) { precise float r0 = F(v6) * (-F(v1)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 633: v_mac_f32_e32 v7, v6, v2
	if (ex) { precise float r0 = F(v6) * F(v2); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 634: v_mac_f32_e64 v12, v4, -v2
	if (ex) { precise float r0 = F(v4) * (-F(v2)); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 635: v_add_f32_e32 v2, 1.0, v11
	if (ex) { precise float r0 = F(0x3f800000u) + F(v11); v2 = U(r0); }
	// 636: v_mul_f32_e32 v3, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); v3 = U(r0); }
	// 637: v_mul_f32_e32 v4, v20, v7
	if (ex) { precise float r0 = F(v20) * F(v7); v4 = U(r0); }
	// 638: v_mul_f32_e32 v6, v17, v7
	if (ex) { precise float r0 = F(v17) * F(v7); v6 = U(r0); }
	// 639: v_mad_f32 v7, v21, v2, v3
	if (ex) { precise float r0 = F(v21) * F(v2); precise float r1 = r0 + F(v3); v7 = U(r1); }
	// 640: v_mad_f32 v3, v19, v2, v4
	if (ex) { precise float r0 = F(v19) * F(v2); precise float r1 = r0 + F(v4); v3 = U(r1); }
	// 641: v_mad_f32 v1, v18, v2, v6
	if (ex) { precise float r0 = F(v18) * F(v2); precise float r1 = r0 + F(v6); v1 = U(r1); }
	// 642: v_mac_f32_e32 v7, v12, v24
	if (ex) { precise float r0 = F(v12) * F(v24); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 643: v_mac_f32_e32 v3, v12, v22
	if (ex) { precise float r0 = F(v12) * F(v22); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 644: v_mac_f32_e32 v1, v12, v16
	if (ex) { precise float r0 = F(v12) * F(v16); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 645: v_mul_f32_e32 v4, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); v4 = U(r0); }
	// 646: v_mac_f32_e32 v4, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 647: v_mac_f32_e32 v4, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 648: v_rsq_f32_e32 v4, v4
	if (ex) { v4 = U(inversesqrt(flush(F(v4)))); }
	// 649: v_mul_f32_e32 v1, v1, v4
	if (ex) { precise float r0 = F(v1) * F(v4); v1 = U(r0); }
	// 650: v_mul_f32_e32 v6, v3, v4
	if (ex) { precise float r0 = F(v3) * F(v4); v6 = U(r0); }
	// 651: v_mul_f32_e32 v4, v7, v4
	if (ex) { precise float r0 = F(v7) * F(v4); v4 = U(r0); }
	// 652: v_mac_f32_e32 v9, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 653: v_mac_f32_e32 v10, v5, v6
	if (ex) { precise float r0 = F(v5) * F(v6); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 654: v_mac_f32_e32 v8, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 655: v_mad_f32 v5, s38, v9, s39
	if (ex) { precise float r0 = F(s38) * F(v9); precise float r1 = r0 + F(s39); v5 = U(r1); }
	// 656: v_mad_f32 v6, s30, v9, s31
	if (ex) { precise float r0 = F(s30) * F(v9); precise float r1 = r0 + F(s31); v6 = U(r1); }
	// 657: v_mad_f32 v4, s26, v9, s27
	if (ex) { precise float r0 = F(s26) * F(v9); precise float r1 = r0 + F(s27); v4 = U(r1); }
	// 658: v_mad_f32 v3, s34, v9, s35
	if (ex) { precise float r0 = F(s34) * F(v9); precise float r1 = r0 + F(s35); v3 = U(r1); }
	// 659: v_mad_f32 v2, s37, v10, v5
	if (ex) { precise float r0 = F(s37) * F(v10); precise float r1 = r0 + F(v5); v2 = U(r1); }
	// 660: v_mad_f32 v5, s29, v10, v6
	if (ex) { precise float r0 = F(s29) * F(v10); precise float r1 = r0 + F(v6); v5 = U(r1); }
	// 661: v_mac_f32_e32 v4, s25, v10
	if (ex) { precise float r0 = F(s25) * F(v10); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 662: v_mad_f32 v1, s33, v10, v3
	if (ex) { precise float r0 = F(s33) * F(v10); precise float r1 = r0 + F(v3); v1 = U(r1); }
	// 663: v_mac_f32_e32 v2, s36, v8
	if (ex) { precise float r0 = F(s36) * F(v8); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 664: v_mac_f32_e32 v5, s28, v8
	if (ex) { precise float r0 = F(s28) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 665: v_mac_f32_e32 v4, s24, v8
	if (ex) { precise float r0 = F(s24) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 666: v_mac_f32_e32 v1, s32, v8
	if (ex) { precise float r0 = F(s32) * F(v8); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 667: v_mac_f32_e32 v5, s9, v2
	if (ex) { precise float r0 = F(s9) * F(v2); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 668: v_mac_f32_e32 v4, s8, v2
	if (ex) { precise float r0 = F(s8) * F(v2); precise float r1 = r0 + F(v4); v4 = U(r1); }
	pos = vec4(F(v4), F(v5), F(v1), F(v2)); // 669: exp pos0 v4, v5, v1, v2 done
	p0 = v0; // 670: exp param0 v0, off, off, off
	vs2_out(pos, p0);
}
