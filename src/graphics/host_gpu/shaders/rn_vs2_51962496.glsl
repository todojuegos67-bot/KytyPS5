// GENERADO por tr.py desde vs-51962496351ceb3e (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
// Por carril, operacion por operacion (v_mad/v_mac sin fusionar: precise; v_fma: fma).
void vs2_main(uint vid) {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true, scc = false;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v5 = vid;
	v8 = 0u;
	s10 = ubo(52);
	uvec4 p0v = uvec4(0u), p1v = uvec4(0u);
	vec4 pos = vec4(0.0, 0.0, 0.0, 1.0);
	if (ex) v29 = (s10 & 0xffffu) + v8; // 14: v_add_nc_u32_sdwa v29, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	m10 = ex; // 18: s_mov_b64 s[10:11], exec
	// 24: s_load_dword s37, s[22:23], 0x528
	s37 = camu(0x528);
	// 25: s_load_dword s38, s[22:23], 0x538
	s38 = camu(0x538);
	// 26: s_load_dwordx2 s[20:21], s[22:23], 0x520
	s20 = camu(0x520);
	s21 = camu(0x524);
	// 27: s_load_dwordx2 vcc, s[22:23], 0x530
	s106 = camu(0x530);
	s107 = camu(0x534);
	// 28: s_load_dword s36, s[22:23], 0x310
	s36 = camu(0x310);
	// 31: buffer_load_format_xyzw v[14:17], v5, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(32, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 32: buffer_load_format_xyz v[21:23], v5, s[32:35], 0 idxen
	if (ex) { uvec4 t = bfmt(36, v5, 0u); v21 = t[0]; v22 = t[1]; v23 = t[2]; }
	// 33: buffer_load_dwordx4 v[10:13], v29, s[24:27], 0 idxen
	if (ex) v10 = ubo(7);
	if (ex) v11 = ubo(8);
	if (ex) v12 = ubo(9);
	if (ex) v13 = ubo(10);
	// 34: buffer_load_dwordx4 v[0:3], v29, s[24:27], 0 idxen offset:32
	if (ex) v0 = ubo(15);
	if (ex) v1 = ubo(16);
	if (ex) v2 = ubo(17);
	if (ex) v3 = ubo(18);
	// 35: buffer_load_dwordx4 v[6:9], v29, s[24:27], 0 idxen offset:16
	if (ex) v6 = ubo(11);
	if (ex) v7 = ubo(12);
	if (ex) v8 = ubo(13);
	if (ex) v9 = ubo(14);
	// 36: buffer_load_format_xyz v[18:20], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(40, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 37: buffer_load_format_xy v[25:26], v5, s[12:15], 0 idxen
	if (ex) { uvec4 t = bfmt(44, v5, 0u); v25 = t[0]; v26 = t[1]; }
	// 38: buffer_load_format_xy v[27:28], v5, s[16:19], 0 idxen
	if (ex) { uvec4 t = bfmt(48, v5, 0u); v27 = t[0]; v28 = t[1]; }
	s12 = s36 & 0x00000400u; scc = s12 != 0u; // 39: s_and_b32 s12, s36, 0x400
	// 41: v_mul_f32_e32 v5, 0x437f0000, v14
	if (ex) { precise float r0 = F(0x437f0000u) * F(v14); v5 = U(r0); }
	// 42: v_mul_f32_e32 v15, 0x437f0000, v15
	if (ex) { precise float r0 = F(0x437f0000u) * F(v15); v15 = U(r0); }
	// 43: v_mul_f32_e32 v24, 0x437f0000, v16
	if (ex) { precise float r0 = F(0x437f0000u) * F(v16); v24 = U(r0); }
	// 45: v_mad_f32 v4, 2.0, v21, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v21); precise float r1 = r0 + (-F(0x3f800000u)); v4 = U(r1); }
	// 46: v_mad_f32 v14, 2.0, v22, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + (-F(0x3f800000u)); v14 = U(r1); }
	if (ex) v16 = cvt_u32_f32_e(F(v5)); // 47: v_cvt_u32_f32_e32 v16, v5
	if (ex) v30 = cvt_u32_f32_e(F(v15)); // 48: v_cvt_u32_f32_e32 v30, v15
	if (ex) v5 = cvt_u32_f32_e(F(v24)); // 49: v_cvt_u32_f32_e32 v5, v24
	// 50: v_mul_f32_e32 v22, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); v22 = U(r0); }
	// 51: v_mad_f32 v21, 2.0, v23, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v23); precise float r1 = r0 + (-F(0x3f800000u)); v21 = U(r1); }
	// 53: v_mad_f32 v23, v12, v20, v13
	if (ex) { precise float r0 = F(v12) * F(v20); precise float r1 = r0 + F(v13); v23 = U(r1); }
	if (ex) v24 = (v30 << (0x00000008u & 31u)) | v16; // 54: v_lshl_or_b32 v24, v30, 8, v16
	// 55: v_mad_f32 v15, v8, v20, v9
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v9); v15 = U(r1); }
	// 56: v_mad_f32 v16, v14, v14, v22
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v22); v16 = U(r1); }
	// 57: v_mad_f32 v20, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v20 = U(r1); }
	// 58: v_mac_f32_e32 v23, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v24 = (v5 << (0x00000010u & 31u)) | v24; // 59: v_lshl_or_b32 v24, v5, 16, v24
	// 60: v_mac_f32_e32 v15, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 61: v_mac_f32_e32 v16, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 62: v_mac_f32_e32 v20, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 63: v_mad_f32 v5, v10, v18, v23
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v23); v5 = U(r1); }
	// 64: buffer_load_format_xyz v[22:24], v24, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(40, v24, 0u); v22 = t[0]; v23 = t[1]; v24 = t[2]; }
	// 65: v_mac_f32_e32 v15, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 66: v_sub_f32_e32 v30, 2.0, v16
	if (ex) { precise float r0 = F(0x40000000u) - F(v16); v30 = U(r0); }
	// 67: v_sub_f32_e32 v19, 1.0, v16
	if (ex) { precise float r0 = F(0x3f800000u) - F(v16); v19 = U(r0); }
	// 68: v_mad_f32 v16, v0, v18, v20
	if (ex) { precise float r0 = F(v0) * F(v18); precise float r1 = r0 + F(v20); v16 = U(r1); }
	// 69: v_sqrt_f32_e32 v18, v30
	if (ex) { v18 = U(sqrt(flush(F(v30)))); }
	// 70: v_mul_f32_e32 v30, v4, v18
	if (ex) { precise float r0 = F(v4) * F(v18); v30 = U(r0); }
	// 71: v_mul_f32_e32 v4, v14, v18
	if (ex) { precise float r0 = F(v14) * F(v18); v4 = U(r0); }
	// 72: v_mul_f32_e32 v14, v21, v18
	if (ex) { precise float r0 = F(v21) * F(v18); v14 = U(r0); }
	// 73: v_mul_f32_e32 v18, -2.0, v30
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v30); v18 = U(r0); }
	// 74: v_mul_f32_e32 v20, 2.0, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); v20 = U(r0); }
	// 75: v_mul_f32_e32 v30, v30, v18
	if (ex) { precise float r0 = F(v30) * F(v18); v30 = U(r0); }
	// 76: v_mul_f32_e32 v31, v19, v18
	if (ex) { precise float r0 = F(v19) * F(v18); v31 = U(r0); }
	// 77: v_mul_f32_e32 v32, v19, v20
	if (ex) { precise float r0 = F(v19) * F(v20); v32 = U(r0); }
	// 78: v_mac_f32_e64 v30, v20, -v4
	if (ex) { precise float r0 = F(v20) * (-F(v4)); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 79: v_mac_f32_e32 v31, v20, v14
	if (ex) { precise float r0 = F(v20) * F(v14); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 80: v_mac_f32_e64 v32, v18, -v14
	if (ex) { precise float r0 = F(v18) * (-F(v14)); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 81: v_add_f32_e32 v14, 1.0, v30
	if (ex) { precise float r0 = F(0x3f800000u) + F(v30); v14 = U(r0); }
	// 82: v_mul_f32_e32 v4, v11, v31
	if (ex) { precise float r0 = F(v11) * F(v31); v4 = U(r0); }
	// 83: v_mul_f32_e32 v18, v7, v31
	if (ex) { precise float r0 = F(v7) * F(v31); v18 = U(r0); }
	// 84: v_mul_f32_e32 v19, v1, v31
	if (ex) { precise float r0 = F(v1) * F(v31); v19 = U(r0); }
	// 85: v_mac_f32_e32 v4, v14, v12
	if (ex) { precise float r0 = F(v14) * F(v12); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 86: v_mac_f32_e32 v18, v14, v8
	if (ex) { precise float r0 = F(v14) * F(v8); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 87: v_mad_f32 v20, v2, v14, v19
	if (ex) { precise float r0 = F(v2) * F(v14); precise float r1 = r0 + F(v19); v20 = U(r1); }
	// 88: v_mad_f32 v14, v10, v32, v4
	if (ex) { precise float r0 = F(v10) * F(v32); precise float r1 = r0 + F(v4); v14 = U(r1); }
	// 89: v_mac_f32_e32 v18, v32, v6
	if (ex) { precise float r0 = F(v32) * F(v6); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 90: v_mac_f32_e32 v20, v32, v0
	if (ex) { precise float r0 = F(v32) * F(v0); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 91: v_mul_f32_e32 v19, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); v19 = U(r0); }
	// 92: v_mac_f32_e32 v19, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 93: v_mac_f32_e32 v19, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 94: v_rsq_f32_e32 v19, v19
	if (ex) { v19 = U(inversesqrt(flush(F(v19)))); }
	// 95: v_mul_f32_e32 v35, v14, v19
	if (ex) { precise float r0 = F(v14) * F(v19); v35 = U(r0); }
	// 96: v_mul_f32_e32 v34, v18, v19
	if (ex) { precise float r0 = F(v18) * F(v19); v34 = U(r0); }
	// 97: v_mul_f32_e32 v33, v20, v19
	if (ex) { precise float r0 = F(v20) * F(v19); v33 = U(r0); }
	// 99: v_mad_f32 v4, v2, v24, v3
	if (ex) { precise float r0 = F(v2) * F(v24); precise float r1 = r0 + F(v3); v4 = U(r1); }
	// 100: v_mac_f32_e32 v9, v24, v8
	if (ex) { precise float r0 = F(v24) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 101: v_mac_f32_e32 v13, v24, v12
	if (ex) { precise float r0 = F(v24) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 102: v_mac_f32_e32 v4, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 103: v_mac_f32_e32 v9, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 104: v_mac_f32_e32 v13, v23, v11
	if (ex) { precise float r0 = F(v23) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 105: v_mad_f32 v30, v0, v22, v4
	if (ex) { precise float r0 = F(v0) * F(v22); precise float r1 = r0 + F(v4); v30 = U(r1); }
	// 106: v_mad_f32 v31, v6, v22, v9
	if (ex) { precise float r0 = F(v6) * F(v22); precise float r1 = r0 + F(v9); v31 = U(r1); }
	// 107: v_mad_f32 v32, v10, v22, v13
	if (ex) { precise float r0 = F(v10) * F(v22); precise float r1 = r0 + F(v13); v32 = U(r1); }
	// 108: v_mad_f32 v3, v30, s37, s38
	if (ex) { precise float r0 = F(v30) * F(s37); precise float r1 = r0 + F(s38); v3 = U(r1); }
	// 109: v_mad_f32 v2, v31, s21, vcc_hi
	if (ex) { precise float r0 = F(v31) * F(s21); precise float r1 = r0 + F(s107); v2 = U(r1); }
	// 110: v_mad_f32 v1, v32, s20, vcc_lo
	if (ex) { precise float r0 = F(v32) * F(s20); precise float r1 = r0 + F(s106); v1 = U(r1); }
	ex = ex && (F(0x3f800000u) > F(v3)); // 111: v_cmpx_gt_f32_e32 1.0, v3
	ex = ex && (F(0x00000000u) < F(v3)); // 112: v_cmpx_lt_f32_e32 0, v3
	ex = ex && (F(0x3f800000u) > F(v2)); // 113: v_cmpx_gt_f32_e32 1.0, v2
	ex = ex && (F(0x00000000u) < F(v2)); // 114: v_cmpx_lt_f32_e32 0, v2
	ex = ex && (F(0x3f800000u) > F(v1)); // 115: v_cmpx_gt_f32_e32 1.0, v1
	ex = ex && (F(0x00000000u) < F(v1)); // 116: v_cmpx_lt_f32_e32 0, v1
	// 117: s_cbranch_execz 5  (por carril: no-op)
	// 120: image_sample_lz v[7:9], v[1:3], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_3D
	if (ex) { vec4 r = tex0(vec3(F(v1), F(v2), F(v3))); v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); }
	ex = m10 && !ex; // 121: s_andn2_b64 exec, s[10:11], exec
	// 122: s_cbranch_execz 60  (por carril: no-op)
	scc = (0x00000000u != s12); // 123: s_cmp_lg_u32 0, s12
	// 124: s_cbranch_scc0 45
	if (scc) {
		// 125: s_load_dwordx4 s[32:35], s[22:23], 0x510
		s32 = camu(0x510);
		s33 = camu(0x514);
		s34 = camu(0x518);
		s35 = camu(0x51c);
		// 126: s_load_dwordx8 s[0:7], s[22:23], 0x4f0
		s0 = camu(0x4f0);
		s1 = camu(0x4f4);
		s2 = camu(0x4f8);
		s3 = camu(0x4fc);
		s4 = camu(0x500);
		s5 = camu(0x504);
		s6 = camu(0x508);
		s7 = camu(0x50c);
		s107 = 0x437f0000u; // 128: s_mov_b32 vcc_hi, 0x437f0000
		// 129: s_load_dword vcc_lo, s[22:23], 0x52c
		s106 = camu(0x52c);
		// 131: v_mad_f32 v2, s34, v30, s35
		if (ex) { precise float r0 = F(s34) * F(v30); precise float r1 = r0 + F(s35); v2 = U(r1); }
		// 132: v_mad_f32 v3, s6, v30, s7
		if (ex) { precise float r0 = F(s6) * F(v30); precise float r1 = r0 + F(s7); v3 = U(r1); }
		// 133: v_mad_f32 v1, s2, v30, s3
		if (ex) { precise float r0 = F(s2) * F(v30); precise float r1 = r0 + F(s3); v1 = U(r1); }
		// 134: v_mac_f32_e32 v2, s33, v31
		if (ex) { precise float r0 = F(s33) * F(v31); precise float r1 = r0 + F(v2); v2 = U(r1); }
		// 135: v_mac_f32_e32 v3, s5, v31
		if (ex) { precise float r0 = F(s5) * F(v31); precise float r1 = r0 + F(v3); v3 = U(r1); }
		// 136: v_mac_f32_e32 v1, s1, v31
		if (ex) { precise float r0 = F(s1) * F(v31); precise float r1 = r0 + F(v1); v1 = U(r1); }
		// 137: v_mad_f32 v9, s32, v32, v2
		if (ex) { precise float r0 = F(s32) * F(v32); precise float r1 = r0 + F(v2); v9 = U(r1); }
		// 138: v_mad_f32 v8, s4, v32, v3
		if (ex) { precise float r0 = F(s4) * F(v32); precise float r1 = r0 + F(v3); v8 = U(r1); }
		// 139: v_mad_f32 v7, s0, v32, v1
		if (ex) { precise float r0 = F(s0) * F(v32); precise float r1 = r0 + F(v1); v7 = U(r1); }
		// 140: image_sample_lz v[1:4], v[7:9], s[12:19], s[28:31] dmask:0xf dim:SQ_RSRC_IMG_3D
		if (ex) { vec4 r = tex1(vec3(F(v7), F(v8), F(v9))); v1 = U(r[0]); v2 = U(r[1]); v3 = U(r[2]); v4 = U(r[3]); }
		// 142: v_madak_f32 v4, vcc_hi, v4, 0xc2fe0000
		if (ex) { precise float r0 = F(s107) * F(v4); precise float r1 = r0 + F(0xc2fe0000u); v4 = U(r1); }
		// 143: v_mul_f32_e32 v1, 2.0, v1
		if (ex) { precise float r0 = F(0x40000000u) * F(v1); v1 = U(r0); }
		// 144: v_mul_f32_e32 v2, 2.0, v2
		if (ex) { precise float r0 = F(0x40000000u) * F(v2); v2 = U(r0); }
		// 145: v_mul_f32_e32 v3, 2.0, v3
		if (ex) { precise float r0 = F(0x40000000u) * F(v3); v3 = U(r0); }
		// 146: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 147: v_mad_f32 v1, v1, v4, -v4
		if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + (-F(v4)); v1 = U(r1); }
		// 148: v_mad_f32 v2, v2, v4, -v4
		if (ex) { precise float r0 = F(v2) * F(v4); precise float r1 = r0 + (-F(v4)); v2 = U(r1); }
		// 149: v_mad_f32 v4, v3, v4, -v4
		if (ex) { precise float r0 = F(v3) * F(v4); precise float r1 = r0 + (-F(v4)); v4 = U(r1); }
		// 150: v_mul_f32_e32 v7, vcc_lo, v1
		if (ex) { precise float r0 = F(s106) * F(v1); v7 = U(r0); }
		// 151: v_mul_f32_e32 v8, vcc_lo, v2
		if (ex) { precise float r0 = F(s106) * F(v2); v8 = U(r0); }
		// 152: v_mul_f32_e32 v9, vcc_lo, v4
		if (ex) { precise float r0 = F(s106) * F(v4); v9 = U(r0); }
	} else {
		// 154: s_load_dword s0, s[22:23], 0x4e0
		s0 = camu(0x4e0);
		// 155: s_load_dwordx2 vcc, s[22:23], 0x4d0
		s106 = camu(0x4d0);
		s107 = camu(0x4d4);
		// 156: s_load_dword s1, s[22:23], 0x4d8
		s1 = camu(0x4d8);
		// 158: v_mul_f32_sdwa v7, vcc_lo, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s106) * F(s0); v7 = U(r0); }
		// 159: v_mul_f32_sdwa v8, vcc_hi, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s107) * F(s0); v8 = U(r0); }
		// 160: v_mul_f32_sdwa v9, s1, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { precise float r0 = F(s1) * F(s0); v9 = U(r0); }
	}
	scc = ((s36 >> 8u) & 1u) != 0u; // 161: s_bitcmp1_b32 s36, 8
	ex = m10; // 162: s_mov_b64 exec, s[10:11]
	// 163: s_cbranch_scc1 31
	if (!scc) {
		// 164: buffer_load_dwordx4 v[18:21], v29, s[24:27], 0 idxen offset:48
		if (ex) v18 = ubo(19);
		if (ex) v19 = ubo(20);
		if (ex) v20 = ubo(21);
		if (ex) v21 = ubo(22);
		// 165: buffer_load_dwordx4 v[11:14], v29, s[24:27], 0 idxen offset:64
		if (ex) v11 = ubo(23);
		if (ex) v12 = ubo(24);
		if (ex) v13 = ubo(25);
		if (ex) v14 = ubo(26);
		// 166: buffer_load_dwordx4 v[1:4], v29, s[24:27], 0 idxen offset:80
		if (ex) v1 = ubo(27);
		if (ex) v2 = ubo(28);
		if (ex) v3 = ubo(29);
		if (ex) v4 = ubo(30);
		// 167: s_load_dword vcc_lo, s[22:23], 0x30c
		s106 = camu(0x30c);
		// 169: v_mac_f32_e32 v21, v24, v20
		if (ex) { precise float r0 = F(v24) * F(v20); precise float r1 = r0 + F(v21); v21 = U(r1); }
		// 171: v_mac_f32_e32 v14, v24, v13
		if (ex) { precise float r0 = F(v24) * F(v13); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 173: v_mad_f32 v13, v3, v24, v4
		if (ex) { precise float r0 = F(v3) * F(v24); precise float r1 = r0 + F(v4); v13 = U(r1); }
		// 174: v_mac_f32_e32 v21, v23, v19
		if (ex) { precise float r0 = F(v23) * F(v19); precise float r1 = r0 + F(v21); v21 = U(r1); }
		// 175: v_mac_f32_e32 v14, v23, v12
		if (ex) { precise float r0 = F(v23) * F(v12); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 176: v_mac_f32_e32 v13, v23, v2
		if (ex) { precise float r0 = F(v23) * F(v2); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 177: v_mac_f32_e32 v21, v22, v18
		if (ex) { precise float r0 = F(v22) * F(v18); precise float r1 = r0 + F(v21); v21 = U(r1); }
		// 178: v_mac_f32_e32 v14, v22, v11
		if (ex) { precise float r0 = F(v22) * F(v11); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 179: v_mac_f32_e32 v13, v22, v1
		if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 180: v_sub_f32_e32 v2, v32, v21
		if (ex) { precise float r0 = F(v32) - F(v21); v2 = U(r0); }
		// 181: v_sub_f32_e32 v3, v31, v14
		if (ex) { precise float r0 = F(v31) - F(v14); v3 = U(r0); }
		// 182: v_sub_f32_e32 v1, v30, v13
		if (ex) { precise float r0 = F(v30) - F(v13); v1 = U(r0); }
		// 184: v_mac_f32_e64 v7, vcc_lo, -v2
		if (ex) { precise float r0 = F(s106) * (-F(v2)); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 185: v_mac_f32_e64 v8, vcc_lo, -v3
		if (ex) { precise float r0 = F(s106) * (-F(v3)); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 186: v_mac_f32_e64 v9, vcc_lo, -v1
		if (ex) { precise float r0 = F(s106) * (-F(v1)); precise float r1 = r0 + F(v9); v9 = U(r1); }
	} else {
	}
	// 187: v_add_f32_e32 v4, -0.5, v27
	if (ex) { precise float r0 = (-F(0x3f000000u)) + F(v27); v4 = U(r0); }
	// 188: v_add_f32_e32 v3, -0.5, v28
	if (ex) { precise float r0 = (-F(0x3f000000u)) + F(v28); v3 = U(r0); }
	// 189: v_sub_f32_e32 v1, v31, v15
	if (ex) { precise float r0 = F(v31) - F(v15); v1 = U(r0); }
	// 191: v_mul_f32_e32 v2, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); v2 = U(r0); }
	// 192: s_load_dword s4, s[22:23], 0x300
	s4 = camu(0x300);
	// 193: v_mul_f32_e32 v12, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); v12 = U(r0); }
	// 194: v_sub_f32_e32 v4, v32, v5
	if (ex) { precise float r0 = F(v32) - F(v5); v4 = U(r0); }
	s106 = 0x3eb33333u; // 195: s_mov_b32 vcc_lo, 0x3eb33333
	// 196: v_mad_f32 v14, v8, v8, v2
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v2); v14 = U(r1); }
	// 198: v_mul_f32_sdwa v19, vcc_lo, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s106) * F(s4); v19 = U(r0); }
	// 199: v_mac_f32_e32 v12, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 200: v_mul_f32_e32 v13, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); v13 = U(r0); }
	// 201: v_sub_f32_e32 v11, v30, v16
	if (ex) { precise float r0 = F(v30) - F(v16); v11 = U(r0); }
	// 202: v_mac_f32_e32 v14, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 203: v_mul_f32_e32 v2, 0x3f3504f3, v19
	if (ex) { precise float r0 = F(0x3f3504f3u) * F(v19); v2 = U(r0); }
	// 204: v_sqrt_f32_e32 v12, v12
	if (ex) { v12 = U(sqrt(flush(F(v12)))); }
	// 206: v_mac_f32_e32 v13, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 207: v_rsq_f32_e32 v3, v14
	if (ex) { v3 = U(inversesqrt(flush(F(v14)))); }
	// 208: v_sub_f32_e32 v4, v16, v30
	if (ex) { precise float r0 = F(v16) - F(v30); v4 = U(r0); }
	// 209: v_add_f32_e32 v1, v12, v26
	if (ex) { precise float r0 = F(v12) + F(v26); v1 = U(r0); }
	// 211: s_load_dwordx2 s[2:3], s[0:1], 0x50
	s2 = ubo(0);
	s3 = ubo(1);
	// 212: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 213: v_mul_f32_e32 v23, v7, v3
	if (ex) { precise float r0 = F(v7) * F(v3); v23 = U(r0); }
	// 214: v_sub_f32_e32 v11, v15, v31
	if (ex) { precise float r0 = F(v15) - F(v31); v11 = U(r0); }
	// 215: v_sqrt_f32_e32 v12, v14
	if (ex) { v12 = U(sqrt(flush(F(v14)))); }
	// 217: v_rcp_f32_e32 v22, s2
	if (ex) { v22 = U((1.0 / flush(F(s2)))); }
	s107 = 0x3f49e69du; // 218: s_mov_b32 vcc_hi, 0x3f49e69d
	s106 = 0xbe58658cu; // 219: s_mov_b32 vcc_lo, 0xbe58658c
	if (ex) v21 = s107; // 220: v_mov_b32_e32 v21, vcc_hi
	if (ex) v20 = s106; // 221: v_mov_b32_e32 v20, vcc_lo
	m106 = ex && (F(0x3a83126fu) < F(v12)); // 222: v_cmp_lt_f32_e32 vcc_lo, 0x3a83126f, v12
	// 223: v_mul_f32_e32 v14, v8, v3
	if (ex) { precise float r0 = F(v8) * F(v3); v14 = U(r0); }
	// 224: v_madmk_f32 v8, v25, 0x3e4ccccd, v1
	if (ex) { precise float r0 = F(v25) * F(0x3e4ccccdu); precise float r1 = r0 + F(v1); v8 = U(r1); }
	// 225: v_sqrt_f32_e32 v1, v13
	if (ex) { v1 = U(sqrt(flush(F(v13)))); }
	// 226: v_sub_f32_e32 v13, v5, v32
	if (ex) { precise float r0 = F(v5) - F(v32); v13 = U(r0); }
	// 227: v_mul_f32_e32 v7, v9, v3
	if (ex) { precise float r0 = F(v9) * F(v3); v7 = U(r0); }
	if (ex) v3 = m106 ? v14 : 0x00000000u; // 228: v_cndmask_b32_e32 v3, 0, v14, vcc_lo
	// 229: v_mul_f32_e32 v18, 0xbf3504f3, v8
	if (ex) { precise float r0 = F(0xbf3504f3u) * F(v8); v18 = U(r0); }
	// 230: v_mad_f32 v9, -v1, v22, 1.0
	if (ex) { precise float r0 = (-F(v1)) * F(v22); precise float r1 = r0 + F(0x3f800000u); v9 = U(r1); }
	// 231: v_mul_f32_e32 v36, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); v36 = U(r0); }
	if (ex) v7 = m106 ? v7 : 0x00000000u; // 232: v_cndmask_b32_e32 v7, 0, v7, vcc_lo
	// 233: s_load_dword s6, s[0:1], 0x38
	s6 = ubo(2);
	// 234: v_mul_f32_e32 v24, 0x3ebb67af, v18
	if (ex) { precise float r0 = F(0x3ebb67afu) * F(v18); v24 = U(r0); }
	// 235: v_max_f32_e32 v14, 0, v9
	if (ex) { v14 = U(fmax_e(F(0x00000000u), F(v9))); }
	// 236: v_mac_f32_e32 v36, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 237: v_mul_f32_e32 v12, 0x3d638e39, v12
	if (ex) { precise float r0 = F(0x3d638e39u) * F(v12); v12 = U(r0); }
	s5 = 0x3a83126fu; // 238: s_mov_b32 s5, 0x3a83126f
	// 239: v_madmk_f32 v24, v2, 0x3ebb67af, v24
	if (ex) { precise float r0 = F(v2) * F(0x3ebb67afu); precise float r1 = r0 + F(v24); v24 = U(r1); }
	if (ex) v2 = m106 ? v23 : 0x3f800000u; // 240: v_cndmask_b32_e32 v2, 1.0, v23, vcc_lo
	// 241: v_mac_f32_e32 v36, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 242: v_mul_f32_sdwa v12, v12, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(v12) * F(v12); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 243: v_mad_f32 v18, 0x3f3504f3, -v8, v24
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v8)); precise float r1 = r0 + F(v24); v18 = U(r1); }
	// 244: v_madmk_f32 v23, v19, 0x3f3504f3, v24
	if (ex) { precise float r0 = F(v19) * F(0x3f3504f3u); precise float r1 = r0 + F(v24); v23 = U(r1); }
	// 245: v_mul_f32_e32 v45, v2, v35
	if (ex) { precise float r0 = F(v2) * F(v35); v45 = U(r0); }
	// 246: v_rsq_f32_e32 v9, v36
	if (ex) { v9 = U(inversesqrt(flush(F(v36)))); }
	// 247: v_floor_f32_e32 v22, v18
	if (ex) { v22 = U(floor(F(v18))); }
	// 248: v_floor_f32_e32 v23, v23
	if (ex) { v23 = U(floor(F(v23))); }
	// 249: v_mac_f32_e32 v45, v34, v3
	if (ex) { precise float r0 = F(v34) * F(v3); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 250: v_mul_f32_e32 v13, v13, v9
	if (ex) { precise float r0 = F(v13) * F(v9); v13 = U(r0); }
	// 251: v_mul_f32_e32 v11, v11, v9
	if (ex) { precise float r0 = F(v11) * F(v9); v11 = U(r0); }
	// 252: v_fma_f32 v24, 0x3c66c2b4, v22, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v22), F(0x3c66c2b4u)); v24 = U(r0); }
	// 253: v_mul_f32_e32 v35, 0x3c66c2b4, v23
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v23); v35 = U(r0); }
	// 254: v_mul_f32_e32 v37, 0x3c66c2b4, v22
	if (ex) { precise float r0 = F(0x3c66c2b4u) * F(v22); v37 = U(r0); }
	// 255: v_fma_f32 v38, 0x3c66c2b4, v23, 0x3c66c2b4
	if (ex) { float r0 = fma(F(0x3c66c2b4u), F(v23), F(0x3c66c2b4u)); v38 = U(r0); }
	// 256: v_mul_f32_e32 v34, 0x3e58658c, v22
	if (ex) { precise float r0 = F(0x3e58658cu) * F(v22); v34 = U(r0); }
	// 257: v_floor_f32_e32 v24, v24
	if (ex) { v24 = U(floor(F(v24))); }
	// 258: v_floor_f32_e32 v35, v35
	if (ex) { v35 = U(floor(F(v35))); }
	// 259: v_add_f32_e32 v18, 1.0, v22
	if (ex) { precise float r0 = F(0x3f800000u) + F(v22); v18 = U(r0); }
	// 260: v_floor_f32_e32 v37, v37
	if (ex) { v37 = U(floor(F(v37))); }
	// 261: v_floor_f32_e32 v38, v38
	if (ex) { v38 = U(floor(F(v38))); }
	// 262: v_add_f32_e32 v39, 1.0, v23
	if (ex) { precise float r0 = F(0x3f800000u) + F(v23); v39 = U(r0); }
	// 263: v_madmk_f32 v34, v23, 0x3e58658c, v34
	if (ex) { precise float r0 = F(v23) * F(0x3e58658cu); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 264: v_mad_f32 v35, 0x428e0000, -v35, v23
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v35)); precise float r1 = r0 + F(v23); v35 = U(r1); }
	// 265: v_mad_f32 v36, 0x428e0000, -v37, v22
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v37)); precise float r1 = r0 + F(v22); v36 = U(r1); }
	// 266: v_mac_f32_e64 v18, 0x428e0000, -v24
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v24)); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 267: v_mac_f32_e64 v39, 0x428e0000, -v38
	if (ex) { precise float r0 = F(0x428e0000u) * (-F(v38)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 268: v_sub_f32_e32 v22, v22, v34
	if (ex) { precise float r0 = F(v22) - F(v34); v22 = U(r0); }
	// 269: v_sub_f32_e32 v46, v23, v34
	if (ex) { precise float r0 = F(v23) - F(v34); v46 = U(r0); }
	// 270: v_add_f32_e32 v34, 0x43210000, v35
	if (ex) { precise float r0 = F(0x43210000u) + F(v35); v34 = U(r0); }
	// 271: v_add_f32_e32 v24, 0x41d00000, v18
	if (ex) { precise float r0 = F(0x41d00000u) + F(v18); v24 = U(r0); }
	// 272: v_add_f32_e32 v35, 0x41d00000, v36
	if (ex) { precise float r0 = F(0x41d00000u) + F(v36); v35 = U(r0); }
	// 273: v_add_f32_e32 v36, 0x43210000, v39
	if (ex) { precise float r0 = F(0x43210000u) + F(v39); v36 = U(r0); }
	// 274: v_madmk_f32 v22, v8, 0x3f3504f3, v22
	if (ex) { precise float r0 = F(v8) * F(0x3f3504f3u); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 275: v_mul_f32_e32 v34, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); v34 = U(r0); }
	// 276: v_mul_f32_e32 v24, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); v24 = U(r0); }
	// 277: v_mul_f32_e32 v37, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); v37 = U(r0); }
	// 278: v_mul_f32_e32 v36, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v36 = U(r0); }
	// 279: v_mac_f32_e64 v46, 0x3f3504f3, -v19
	if (ex) { precise float r0 = F(0x3f3504f3u) * (-F(v19)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 280: v_mul_f32_e32 v18, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); v18 = U(r0); }
	// 281: v_mul_f32_e32 v35, v24, v34
	if (ex) { precise float r0 = F(v24) * F(v34); v35 = U(r0); }
	// 282: v_mul_f32_e32 v34, v37, v34
	if (ex) { precise float r0 = F(v37) * F(v34); v34 = U(r0); }
	// 283: v_mul_f32_e32 v37, v37, v36
	if (ex) { precise float r0 = F(v37) * F(v36); v37 = U(r0); }
	m106 = ex && (F(v22) < F(v46)); // 284: v_cmp_lt_f32_e32 vcc_lo, v22, v46
	// 285: v_add_f32_e32 v23, 0x3f13cd3a, v22
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v22); v23 = U(r0); }
	// 286: v_mac_f32_e32 v18, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 287: v_mac_f32_e32 v45, v33, v7
	if (ex) { precise float r0 = F(v33) * F(v7); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 288: v_mul_f32_e32 v13, v2, v13
	if (ex) { precise float r0 = F(v2) * F(v13); v13 = U(r0); }
	if (ex) v35 = m106 ? v35 : v37; // 289: v_cndmask_b32_e32 v35, v37, v35, vcc_lo
	if (ex) v38 = m106 ? v21 : 0xbe58658cu; // 290: v_cndmask_b32_e32 v38, 0xbe58658c, v21, vcc_lo
	if (ex) v21 = m106 ? v20 : 0x3f49e69du; // 291: v_cndmask_b32_e32 v21, 0x3f49e69d, v20, vcc_lo
	// 292: v_mul_f32_e32 v37, 0x3acbdc41, v34
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v34); v37 = U(r0); }
	// 293: v_mul_f32_e32 v20, v24, v36
	if (ex) { precise float r0 = F(v24) * F(v36); v20 = U(r0); }
	// 294: v_mul_f32_e32 v36, 0x3a89ce48, v34
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v34); v36 = U(r0); }
	// 295: v_add_f32_e32 v24, v38, v22
	if (ex) { precise float r0 = F(v38) + F(v22); v24 = U(r0); }
	// 296: v_mul_f32_e32 v34, 0x3acbdc41, v35
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v35); v34 = U(r0); }
	// 297: v_add_f32_e32 v21, v21, v46
	if (ex) { precise float r0 = F(v21) + F(v46); v21 = U(r0); }
	// 298: v_fract_f32_e32 v38, v37
	if (ex) { v38 = U(fract(F(v37))); }
	// 299: v_fract_f32_e32 v39, v36
	if (ex) { v39 = U(fract(F(v36))); }
	// 300: v_mul_f32_e32 v36, 0x3a89ce48, v35
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v35); v36 = U(r0); }
	// 301: v_mul_f32_e32 v19, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); v19 = U(r0); }
	// 302: v_mul_f32_e32 v40, 0x3a89ce48, v20
	if (ex) { precise float r0 = F(0x3a89ce48u) * F(v20); v40 = U(r0); }
	// 303: v_fract_f32_e32 v34, v34
	if (ex) { v34 = U(fract(F(v34))); }
	// 304: v_add_f32_e32 v37, 0xbefffeb0, v39
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v39); v37 = U(r0); }
	// 305: v_fract_f32_e32 v36, v36
	if (ex) { v36 = U(fract(F(v36))); }
	// 306: v_add_f32_e32 v35, 0xbefffeb0, v38
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v38); v35 = U(r0); }
	// 307: v_sub_f32_e32 v42, 0.5, v18
	if (ex) { precise float r0 = F(0x3f000000u) - F(v18); v42 = U(r0); }
	// 308: v_fract_f32_e32 v43, v40
	if (ex) { v43 = U(fract(F(v40))); }
	// 309: v_mul_f32_e32 v41, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); v41 = U(r0); }
	// 310: v_add_f32_e32 v36, 0xbefffeb0, v36
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v36); v36 = U(r0); }
	// 311: v_mul_f32_e32 v44, 0x3acbdc41, v20
	if (ex) { precise float r0 = F(0x3acbdc41u) * F(v20); v44 = U(r0); }
	// 312: v_add_f32_e32 v20, 0x3f13cd3a, v46
	if (ex) { precise float r0 = F(0x3f13cd3au) + F(v46); v20 = U(r0); }
	// 313: v_mul_f32_e32 v40, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); v40 = U(r0); }
	// 314: v_mac_f32_e32 v19, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 315: v_add_f32_e32 v34, 0xbefffeb0, v34
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v34); v34 = U(r0); }
	// 316: v_mul_f32_e32 v18, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); v18 = U(r0); }
	// 317: v_mul_f32_e32 v47, v37, v22
	if (ex) { precise float r0 = F(v37) * F(v22); v47 = U(r0); }
	// 318: v_max_f32_e32 v42, 0, v42
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v42))); }
	// 319: v_sub_f32_e32 v39, 0.5, v19
	if (ex) { precise float r0 = F(0x3f000000u) - F(v19); v39 = U(r0); }
	// 320: v_add_f32_e32 v22, 0xbefffeb0, v43
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v43); v22 = U(r0); }
	// 321: v_fract_f32_e32 v43, v44
	if (ex) { v43 = U(fract(F(v44))); }
	// 322: v_mac_f32_e32 v41, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 323: v_mac_f32_e32 v40, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 324: v_mul_f32_e32 v44, v36, v24
	if (ex) { precise float r0 = F(v36) * F(v24); v44 = U(r0); }
	// 325: v_max_f32_e32 v38, 0, v39
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v39))); }
	// 326: v_mul_f32_e32 v42, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); v42 = U(r0); }
	// 327: v_rsq_f32_e32 v41, v41
	if (ex) { v41 = U(inversesqrt(flush(F(v41)))); }
	// 328: v_add_f32_e32 v19, 0xbefffeb0, v43
	if (ex) { precise float r0 = F(0xbefffeb0u) + F(v43); v19 = U(r0); }
	// 329: v_mul_f32_e32 v43, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); v43 = U(r0); }
	// 330: v_sub_f32_e32 v39, 0.5, v40
	if (ex) { precise float r0 = F(0x3f000000u) - F(v40); v39 = U(r0); }
	// 331: v_mac_f32_e32 v18, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 332: v_mac_f32_e32 v47, v46, v35
	if (ex) { precise float r0 = F(v46) * F(v35); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 333: v_mul_f32_e32 v36, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); v36 = U(r0); }
	// 334: v_mul_f32_e32 v40, v22, v23
	if (ex) { precise float r0 = F(v22) * F(v23); v40 = U(r0); }
	// 335: v_max_f32_e32 v37, 0, v39
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v39))); }
	// 336: v_rsq_f32_e32 v24, v18
	if (ex) { v24 = U(inversesqrt(flush(F(v18)))); }
	// 337: v_mul_f32_e32 v35, v41, v47
	if (ex) { precise float r0 = F(v41) * F(v47); v35 = U(r0); }
	// 338: s_load_dword vcc_hi, s[0:1], 0x58
	s107 = ubo(3);
	// 339: s_load_dword vcc_lo, s[22:23], 0x4e4
	s106 = camu(0x4e4);
	// 340: v_mac_f32_e32 v44, v21, v34
	if (ex) { precise float r0 = F(v21) * F(v34); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 341: v_mul_f32_e32 v34, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); v34 = U(r0); }
	// 342: v_mul_f32_e32 v38, s3, v14
	if (ex) { precise float r0 = F(s3) * F(v14); v38 = U(r0); }
	// 343: v_mac_f32_e32 v43, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 344: v_mul_f32_e32 v22, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); v22 = U(r0); }
	// 345: v_mul_f32_e32 v14, v24, v44
	if (ex) { precise float r0 = F(v24) * F(v44); v14 = U(r0); }
	// 346: v_mul_f32_e32 v21, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); v21 = U(r0); }
	// 347: v_mul_f32_e32 v24, v36, v35
	if (ex) { precise float r0 = F(v36) * F(v35); v24 = U(r0); }
	// 349: v_mul_f32_sdwa v23, s6, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = F(s6) * F(s106); v23 = U(r0); }
	// 350: v_med3_f32 v18, 1.0, -v45, 0
	if (ex) { v18 = U(fmed3_e(F(0x3f800000u), (-F(v45)), F(0x00000000u))); }
	// 351: v_mac_f32_e32 v40, v20, v19
	if (ex) { precise float r0 = F(v20) * F(v19); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 352: v_rsq_f32_e32 v20, v43
	if (ex) { v20 = U(inversesqrt(flush(F(v43)))); }
	// 353: v_mac_f32_e64 v38, vcc_hi, -v8
	if (ex) { precise float r0 = F(s107) * (-F(v8)); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 354: v_mul_f32_e32 v4, v4, v9
	if (ex) { precise float r0 = F(v4) * F(v9); v4 = U(r0); }
	// 355: v_mad_f32 v18, 0xbf400000, v18, 1.0
	if (ex) { precise float r0 = F(0xbf400000u) * F(v18); precise float r1 = r0 + F(0x3f800000u); v18 = U(r1); }
	// 356: v_mac_f32_e32 v24, v14, v21
	if (ex) { precise float r0 = F(v14) * F(v21); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 357: v_mul_f32_e32 v19, v20, v40
	if (ex) { precise float r0 = F(v20) * F(v40); v19 = U(r0); }
	// 358: v_mul_f32_e32 v20, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); v20 = U(r0); }
	// 359: v_mac_f32_e32 v38, s4, v23
	if (ex) { precise float r0 = F(s4) * F(v23); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 360: v_mac_f32_e32 v13, v11, v3
	if (ex) { precise float r0 = F(v11) * F(v3); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 361: v_mul_f32_e32 v12, v12, v18
	if (ex) { precise float r0 = F(v12) * F(v18); v12 = U(r0); }
	// 362: s_load_dwordx2 vcc, s[0:1], 0x30
	s106 = ubo(4);
	s107 = ubo(5);
	// 363: v_mac_f32_e32 v24, v19, v20
	if (ex) { precise float r0 = F(v19) * F(v20); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 364: v_mul_f32_e32 v8, 0.15915494, v38
	if (ex) { precise float r0 = F(0x3e22f983u) * F(v38); v8 = U(r0); }
	// 365: v_mac_f32_e32 v13, v4, v7
	if (ex) { precise float r0 = F(v4) * F(v7); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 366: v_log_f32_sdwa v11, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v17))))); }
	// 368: v_mul_f32_e32 v12, vcc_hi, v12
	if (ex) { precise float r0 = F(s107) * F(v12); v12 = U(r0); }
	// 369: v_mul_f32_e32 v9, 0x42c6689f, v24
	if (ex) { precise float r0 = F(0x42c6689fu) * F(v24); v9 = U(r0); }
	// 370: v_sin_f32_e32 v8, v8
	if (ex) { v8 = U(sin_e(F(v8))); }
	// 371: v_mad_f32 v4, 0xbf400000, |v13|, 1.0
	if (ex) { precise float r0 = F(0xbf400000u) * abs(F(v13)); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
	// 372: s_load_dword s0, s[0:1], 0x24
	s0 = ubo(6);
	// 373: v_mad_f32 v8, v8, v9, 1.0
	if (ex) { precise float r0 = F(v8) * F(v9); precise float r1 = r0 + F(0x3f800000u); v8 = U(r1); }
	// 374: v_mul_f32_e32 v9, vcc_lo, v11
	if (ex) { precise float r0 = F(s106) * F(v11); v9 = U(r0); }
	// 375: v_mul_f32_e32 v11, v12, v4
	if (ex) { precise float r0 = F(v12) * F(v4); v11 = U(r0); }
	m106 = ex; // 376: s_mov_b64 vcc, exec
	// 377: v_exp_f32_e32 v4, v9
	if (ex) { v4 = U(exp2(flush(F(v9)))); }
	// 378: v_mul_f32_e32 v8, v11, v8
	if (ex) { precise float r0 = F(v11) * F(v8); v8 = U(r0); }
	// 379: v_mul_f32_e32 v2, v2, v8
	if (ex) { precise float r0 = F(v2) * F(v8); v2 = U(r0); }
	// 380: v_mul_f32_e32 v3, v3, v8
	if (ex) { precise float r0 = F(v3) * F(v8); v3 = U(r0); }
	// 381: v_mul_f32_e32 v7, v7, v8
	if (ex) { precise float r0 = F(v7) * F(v8); v7 = U(r0); }
	// 383: v_mac_f32_e32 v2, s0, v10
	if (ex) { precise float r0 = F(s0) * F(v10); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 384: v_mac_f32_e32 v3, s0, v6
	if (ex) { precise float r0 = F(s0) * F(v6); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 385: v_mac_f32_e32 v7, s0, v0
	if (ex) { precise float r0 = F(s0) * F(v0); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 386: v_mad_f32 v0, v2, v4, v5
	if (ex) { precise float r0 = F(v2) * F(v4); precise float r1 = r0 + F(v5); v0 = U(r1); }
	// 387: v_mac_f32_e32 v15, v4, v3
	if (ex) { precise float r0 = F(v4) * F(v3); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 388: v_mac_f32_e32 v16, v4, v7
	if (ex) { precise float r0 = F(v4) * F(v7); precise float r1 = r0 + F(v16); v16 = U(r1); }
	ex = ex && !(F(v1) < F(s5)); // 389: v_cmpx_nlt_f32_sdwa v1, s5 src0_sel:DWORD src1_sel:DWORD
	// 390: s_cbranch_execz 16  (por carril: no-op)
	// 391: v_sub_f32_e32 v0, v0, v32
	if (ex) { precise float r0 = F(v0) - F(v32); v0 = U(r0); }
	// 392: v_sub_f32_e32 v2, v15, v31
	if (ex) { precise float r0 = F(v15) - F(v31); v2 = U(r0); }
	// 393: v_sub_f32_e32 v3, v16, v30
	if (ex) { precise float r0 = F(v16) - F(v30); v3 = U(r0); }
	// 394: v_mul_f32_e32 v4, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); v4 = U(r0); }
	// 395: v_mac_f32_e32 v4, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 396: v_mac_f32_e32 v4, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 397: v_rsq_f32_e32 v4, v4
	if (ex) { v4 = U(inversesqrt(flush(F(v4)))); }
	// 398: v_mul_f32_e32 v0, v0, v4
	if (ex) { precise float r0 = F(v0) * F(v4); v0 = U(r0); }
	// 399: v_mul_f32_e32 v2, v2, v4
	if (ex) { precise float r0 = F(v2) * F(v4); v2 = U(r0); }
	// 400: v_mul_f32_e32 v3, v3, v4
	if (ex) { precise float r0 = F(v3) * F(v4); v3 = U(r0); }
	// 401: v_mad_f32 v0, v0, v1, v32
	if (ex) { precise float r0 = F(v0) * F(v1); precise float r1 = r0 + F(v32); v0 = U(r1); }
	// 402: v_mad_f32 v15, v2, v1, v31
	if (ex) { precise float r0 = F(v2) * F(v1); precise float r1 = r0 + F(v31); v15 = U(r1); }
	// 403: v_mad_f32 v16, v3, v1, v30
	if (ex) { precise float r0 = F(v3) * F(v1); precise float r1 = r0 + F(v30); v16 = U(r1); }
	// 404: s_load_dwordx16 s[0:15], s[22:23], 0xc0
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
	ex = m106; // 405: s_mov_b64 exec, vcc
	// 406: s_load_dwordx2 s[16:17], s[22:23], 0x1c0
	s16 = camu(0x1c0);
	s17 = camu(0x1c4);
	// 407: s_load_dwordx2 s[18:19], s[22:23], 0x2d0
	s18 = camu(0x2d0);
	s19 = camu(0x2d4);
	// 408: s_load_dword vcc_lo, s[22:23], 0x2d8
	s106 = camu(0x2d8);
	if (ex) v1 = pkrtz(F(v28), F(0x00000000u)); // 409: v_cvt_pkrtz_f16_f32_e64 v1, v28, 0
	if (ex) v3 = pkrtz(F(v26), F(v27)); // 410: v_cvt_pkrtz_f16_f32_e32 v3, v26, v27
	// 412: v_mad_f32 v6, s14, v16, s15
	if (ex) { precise float r0 = F(s14) * F(v16); precise float r1 = r0 + F(s15); v6 = U(r1); }
	// 413: v_mad_f32 v7, s6, v16, s7
	if (ex) { precise float r0 = F(s6) * F(v16); precise float r1 = r0 + F(s7); v7 = U(r1); }
	// 414: v_mad_f32 v8, s2, v16, s3
	if (ex) { precise float r0 = F(s2) * F(v16); precise float r1 = r0 + F(s3); v8 = U(r1); }
	// 415: v_mad_f32 v9, s10, v16, s11
	if (ex) { precise float r0 = F(s10) * F(v16); precise float r1 = r0 + F(s11); v9 = U(r1); }
	// 416: v_subrev_f32_e32 v4, vcc_lo, v16
	if (ex) { precise float r0 = F(v16) - F(s106); v4 = U(r0); }
	// 417: v_mac_f32_e32 v6, s13, v15
	if (ex) { precise float r0 = F(s13) * F(v15); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 418: v_mac_f32_e32 v7, s5, v15
	if (ex) { precise float r0 = F(s5) * F(v15); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 419: v_mac_f32_e32 v8, s1, v15
	if (ex) { precise float r0 = F(s1) * F(v15); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 420: v_mac_f32_e32 v9, s9, v15
	if (ex) { precise float r0 = F(s9) * F(v15); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 421: v_subrev_f32_e32 v5, s18, v0
	if (ex) { precise float r0 = F(v0) - F(s18); v5 = U(r0); }
	// 422: v_mac_f32_e32 v6, s12, v0
	if (ex) { precise float r0 = F(s12) * F(v0); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 423: v_mac_f32_e32 v7, s4, v0
	if (ex) { precise float r0 = F(s4) * F(v0); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 424: v_mac_f32_e32 v8, s0, v0
	if (ex) { precise float r0 = F(s0) * F(v0); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 425: v_mac_f32_e32 v9, s8, v0
	if (ex) { precise float r0 = F(s8) * F(v0); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 426: v_subrev_f32_e32 v2, s19, v15
	if (ex) { precise float r0 = F(v15) - F(s19); v2 = U(r0); }
	if (ex) v4 = pkrtz(F(v4), F(v25)); // 427: v_cvt_pkrtz_f16_f32_e32 v4, v4, v25
	// 428: v_mac_f32_e32 v7, s17, v6
	if (ex) { precise float r0 = F(s17) * F(v6); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 429: v_mac_f32_e32 v8, s16, v6
	if (ex) { precise float r0 = F(s16) * F(v6); precise float r1 = r0 + F(v8); v8 = U(r1); }
	if (ex) v2 = pkrtz(F(v5), F(v2)); // 430: v_cvt_pkrtz_f16_f32_e32 v2, v5, v2
	pos = vec4(F(v8), F(v7), F(v9), F(v6)); // 431: exp pos0 v8, v7, v9, v6 done
	p0v = uvec4(v29, v2, v4, v3); // 432: exp param0 v29, v2, v4, v3
	p1v = uvec4(v1, 0u, 0u, 0u); // 433: exp param1 v1, off, off, off
	vs2_out4(pos, p0v, p1v);
}
