// GENERADO por tr.py desde vs-fd43f5833e2ec699 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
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
	m20 = ex && (int(0x00000000u) > int(v5)); // 14: v_cmp_gt_i32_sdwa s20, 0, v5 src0_sel:DWORD src1_sel:DWORD
	if (ex) v10 = (s10 & 0xffffu) + v8; // 15: v_add_nc_u32_sdwa v10, s10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0 src1_sel:DWORD
	m10 = ex; ex = ex && m20; // 17: s_and_saveexec_b64 s[10:11], s[20:21]
	// 18: s_cbranch_execz 39  (por carril: no-op)
	if (ex) v0 = 0x7fffffffu & v5; // 19: v_and_b32_e32 v0, 0x7fffffff, v5
	s106 = 0x374cce67u; // 23: s_mov_b32 vcc_lo, 0x374cce67
	// 25: buffer_load_dwordx3 v[0:2], v0, s[0:3], 0 idxen
	if (ex) { uint ix = v0; v0 = bdw(20, ix, 0u); v1 = bdw(20, ix, 4u); v2 = bdw(20, ix, 8u); }
	if (ex) v6 = 0x00000002u + v0; // 27: v_add_nc_u32_e32 v6, 2, v0
	if (ex) v4 = 0x00000001u + v0; // 28: v_add_nc_u32_e32 v4, 1, v0
	// 29: v_cvt_f32_u32_sdwa v3, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v3 = U(float((v1 & 0xffffu))); }
	// 30: buffer_load_format_x v17, v6, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(24, v6, 0u); v17 = t[0]; }
	// 31: buffer_load_format_x v18, v4, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(24, v4, 0u); v18 = t[0]; }
	// 32: buffer_load_format_x v14, v0, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(24, v0, 0u); v14 = t[0]; }
	// 33: v_cvt_f32_u32_sdwa v0, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v0 = U(float((v2 >> 16u))); }
	// 34: v_cvt_f32_u32_sdwa v6, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v6 = U(float((v2 & 0xffffu))); }
	// 35: v_cvt_f32_ubyte3_e32 v2, v1
	if (ex) { v2 = U(float((v1 >> 24u) & 0xffu)); }
	// 36: v_cvt_f32_ubyte2_e32 v1, v1
	if (ex) { v1 = U(float((v1 >> 16u) & 0xffu)); }
	// 37: v_madak_f32 v4, vcc_lo, v3, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v3); precise float r1 = r0 + F(0xbecccccdu); v4 = U(r1); }
	// 38: v_madak_f32 v23, vcc_lo, v0, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v0); precise float r1 = r0 + F(0xbecccccdu); v23 = U(r1); }
	// 39: v_madak_f32 v24, vcc_lo, v6, 0xbecccccd
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + F(0xbecccccdu); v24 = U(r1); }
	// 40: v_mul_f32_e32 v26, 0x3c000000, v2
	if (ex) { precise float r0 = F(0x3c000000u) * F(v2); v26 = U(r0); }
	// 41: v_mul_f32_e32 v25, 0x3c000000, v1
	if (ex) { precise float r0 = F(0x3c000000u) * F(v1); v25 = U(r0); }
	ex = m10; // 43: s_mov_b64 exec, s[10:11]
	// 48: buffer_load_dwordx4 v[0:3], v10, s[0:3], 0 idxen
	if (ex) v0 = ubo(6);
	if (ex) v1 = ubo(7);
	if (ex) v2 = ubo(8);
	if (ex) v3 = ubo(9);
	// 49: buffer_load_dwordx4 v[6:9], v10, s[0:3], 0 idxen offset:16
	if (ex) v6 = ubo(10);
	if (ex) v7 = ubo(11);
	if (ex) v8 = ubo(12);
	if (ex) v9 = ubo(13);
	// 50: buffer_load_dwordx4 v[10:13], v10, s[0:3], 0 idxen offset:32
	if (ex) v10 = ubo(14);
	if (ex) v11 = ubo(15);
	if (ex) v12 = ubo(16);
	if (ex) v13 = ubo(17);
	m10 = ex; ex = ex && m20; // 51: s_and_saveexec_b64 s[10:11], s[20:21]
	// 52: s_cbranch_execz 24  (por carril: no-op)
	// 54: buffer_load_format_xyz v[14:16], v14, s[12:15], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v14, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; }
	// 55: buffer_load_format_xyz v[20:22], v18, s[12:15], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v18, 0u); v20 = t[0]; v21 = t[1]; v22 = t[2]; }
	// 56: buffer_load_format_xyz v[17:19], v17, s[12:15], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v17, 0u); v17 = t[0]; v18 = t[1]; v19 = t[2]; }
	// 58: v_sub_f32_e32 v20, v20, v14
	if (ex) { precise float r0 = F(v20) - F(v14); v20 = U(r0); }
	// 59: v_sub_f32_e32 v21, v21, v15
	if (ex) { precise float r0 = F(v21) - F(v15); v21 = U(r0); }
	// 60: v_sub_f32_e32 v22, v22, v16
	if (ex) { precise float r0 = F(v22) - F(v16); v22 = U(r0); }
	// 62: v_sub_f32_e32 v5, v17, v14
	if (ex) { precise float r0 = F(v17) - F(v14); v5 = U(r0); }
	// 63: v_sub_f32_e32 v17, v18, v15
	if (ex) { precise float r0 = F(v18) - F(v15); v17 = U(r0); }
	// 64: v_mad_f32 v18, v20, v26, v14
	if (ex) { precise float r0 = F(v20) * F(v26); precise float r1 = r0 + F(v14); v18 = U(r1); }
	// 65: v_mac_f32_e32 v15, v26, v21
	if (ex) { precise float r0 = F(v26) * F(v21); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 66: v_mad_f32 v20, v22, v26, v16
	if (ex) { precise float r0 = F(v22) * F(v26); precise float r1 = r0 + F(v16); v20 = U(r1); }
	// 67: v_sub_f32_e32 v16, v19, v16
	if (ex) { precise float r0 = F(v19) - F(v16); v16 = U(r0); }
	// 68: v_mac_f32_e32 v18, v25, v5
	if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 69: v_mad_f32 v19, v17, v25, v15
	if (ex) { precise float r0 = F(v17) * F(v25); precise float r1 = r0 + F(v15); v19 = U(r1); }
	// 70: v_mac_f32_e32 v20, v25, v16
	if (ex) { precise float r0 = F(v25) * F(v16); precise float r1 = r0 + F(v20); v20 = U(r1); }
	ex = m10 && !ex; // 71: s_andn2_b64 exec, s[10:11], exec
	// 72: s_cbranch_execz 86  (por carril: no-op)
	// 74: buffer_load_format_xyz v[18:20], v5, s[12:15], 0 idxen
	if (ex) { uvec4 t = bfmt(28, v5, 0u); v18 = t[0]; v19 = t[1]; v20 = t[2]; }
	// 78: buffer_load_format_xyz v[21:23], v5, s[4:7], 0 idxen
	if (ex) { uvec4 t = bfmt(32, v5, 0u); v21 = t[0]; v22 = t[1]; v23 = t[2]; }
	// 80: buffer_load_format_xyzw v[14:17], v5, s[0:3], 0 idxen
	if (ex) { uvec4 t = bfmt(36, v5, 0u); v14 = t[0]; v15 = t[1]; v16 = t[2]; v17 = t[3]; }
	// 81: s_load_dwordx2 vcc, s[8:9], 0x20
	s106 = ubo(0);
	s107 = ubo(1);
	// 82: s_load_dwordx2 s[0:1], s[8:9], 0x38
	s0 = ubo(2);
	s1 = ubo(3);
	// 83: s_load_dwordx2 s[2:3], s[8:9], 0x78
	s2 = ubo(4);
	s3 = ubo(5);
	// 85: v_mul_f32_sdwa v5, -2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(s106); v5 = U(r0); }
	// 86: v_mul_f32_sdwa v24, -2.0, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(s0); v24 = U(r0); }
	// 87: v_mul_f32_sdwa v4, -2.0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(s2); v4 = U(r0); }
	// 88: v_mul_f32_e32 v5, vcc_hi, v5
	if (ex) { precise float r0 = F(s107) * F(v5); v5 = U(r0); }
	// 89: v_mul_f32_e32 v24, s1, v24
	if (ex) { precise float r0 = F(s1) * F(v24); v24 = U(r0); }
	// 90: v_mul_f32_e32 v4, s3, v4
	if (ex) { precise float r0 = F(s3) * F(v4); v4 = U(r0); }
	// 91: v_min_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmin_e(F(0x00000000u), F(v5))); }
	// 92: v_min3_f32 v4, v4, v5, v24
	if (ex) { v4 = U(fmin_e(fmin_e(F(v4), F(v5)), F(v24))); }
	// 94: v_mad_f32 v5, 2.0, v21, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v21); precise float r1 = r0 + (-F(0x3f800000u)); v5 = U(r1); }
	// 96: v_mad_f32 v14, 2.0, v22, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + (-F(0x3f800000u)); v14 = U(r1); }
	// 97: v_mad_f32 v15, 2.0, v23, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v23); precise float r1 = r0 + (-F(0x3f800000u)); v15 = U(r1); }
	m106 = ex && (F(0x00000000u) < F(v17)); // 98: v_cmp_lt_f32_e32 vcc_lo, 0, v17
	// 99: v_mul_f32_e32 v16, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); v16 = U(r0); }
	if (ex) v4 = m106 ? v4 : 0x00000000u; // 100: v_cndmask_b32_e32 v4, 0, v4, vcc_lo
	s106 = 0xbecccccdu; // 101: s_mov_b32 vcc_lo, 0xbecccccd
	// 102: v_mac_f32_e32 v16, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 103: v_mac_f32_e32 v16, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 104: v_sub_f32_e32 v17, 2.0, v16
	if (ex) { precise float r0 = F(0x40000000u) - F(v16); v17 = U(r0); }
	// 105: v_sub_f32_e32 v16, 1.0, v16
	if (ex) { precise float r0 = F(0x3f800000u) - F(v16); v16 = U(r0); }
	// 106: v_sqrt_f32_e32 v17, v17
	if (ex) { v17 = U(sqrt(flush(F(v17)))); }
	// 107: v_mul_f32_e32 v21, v5, v17
	if (ex) { precise float r0 = F(v5) * F(v17); v21 = U(r0); }
	// 108: v_mul_f32_e32 v5, v14, v17
	if (ex) { precise float r0 = F(v14) * F(v17); v5 = U(r0); }
	// 109: v_mul_f32_e32 v14, v15, v17
	if (ex) { precise float r0 = F(v15) * F(v17); v14 = U(r0); }
	// 110: v_mul_f32_e32 v15, -2.0, v21
	if (ex) { precise float r0 = (-F(0x40000000u)) * F(v21); v15 = U(r0); }
	// 111: v_mul_f32_e32 v17, 2.0, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); v17 = U(r0); }
	// 112: v_mul_f32_e32 v22, v21, v15
	if (ex) { precise float r0 = F(v21) * F(v15); v22 = U(r0); }
	// 113: v_mul_f32_e32 v21, v16, v15
	if (ex) { precise float r0 = F(v16) * F(v15); v21 = U(r0); }
	// 114: v_mul_f32_e32 v23, v16, v17
	if (ex) { precise float r0 = F(v16) * F(v17); v23 = U(r0); }
	// 115: v_mac_f32_e64 v22, v17, -v5
	if (ex) { precise float r0 = F(v17) * (-F(v5)); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 116: v_mac_f32_e32 v21, v17, v14
	if (ex) { precise float r0 = F(v17) * F(v14); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 117: v_mac_f32_e64 v23, v15, -v14
	if (ex) { precise float r0 = F(v15) * (-F(v14)); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 118: v_add_f32_e32 v16, 1.0, v22
	if (ex) { precise float r0 = F(0x3f800000u) + F(v22); v16 = U(r0); }
	// 119: v_mul_f32_e32 v14, v21, v4
	if (ex) { precise float r0 = F(v21) * F(v4); v14 = U(r0); }
	// 120: v_mul_f32_e32 v5, v23, v4
	if (ex) { precise float r0 = F(v23) * F(v4); v5 = U(r0); }
	// 121: v_mul_f32_e32 v4, v16, v4
	if (ex) { precise float r0 = F(v16) * F(v4); v4 = U(r0); }
	// 122: v_mul_f32_e32 v16, v1, v14
	if (ex) { precise float r0 = F(v1) * F(v14); v16 = U(r0); }
	// 123: v_mul_f32_e32 v15, v7, v14
	if (ex) { precise float r0 = F(v7) * F(v14); v15 = U(r0); }
	// 124: v_mul_f32_e32 v17, v11, v14
	if (ex) { precise float r0 = F(v11) * F(v14); v17 = U(r0); }
	// 125: v_mad_f32 v14, v2, v4, v16
	if (ex) { precise float r0 = F(v2) * F(v4); precise float r1 = r0 + F(v16); v14 = U(r1); }
	// 126: v_mac_f32_e32 v15, v4, v8
	if (ex) { precise float r0 = F(v4) * F(v8); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 127: v_mac_f32_e32 v17, v4, v12
	if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 128: v_mac_f32_e32 v14, v5, v0
	if (ex) { precise float r0 = F(v5) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 129: v_mac_f32_e32 v15, v5, v6
	if (ex) { precise float r0 = F(v5) * F(v6); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 130: v_mac_f32_e32 v17, v5, v10
	if (ex) { precise float r0 = F(v5) * F(v10); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 131: v_med3_f32 v4, 0x3ecccccd, v14, vcc_lo
	if (ex) { v4 = U(fmed3_e(F(0x3ecccccdu), F(v14), F(s106))); }
	// 132: v_med3_f32 v23, 0x3ecccccd, v15, vcc_lo
	if (ex) { v23 = U(fmed3_e(F(0x3ecccccdu), F(v15), F(s106))); }
	// 133: v_med3_f32 v24, 0x3ecccccd, v17, vcc_lo
	if (ex) { v24 = U(fmed3_e(F(0x3ecccccdu), F(v17), F(s106))); }
	ex = m10; // 134: s_mov_b64 exec, s[10:11]
	// 135: s_load_dwordx16 s[0:15], s[18:19], 0xc0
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
	// 136: v_mac_f32_e32 v13, v20, v12
	if (ex) { precise float r0 = F(v20) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 137: v_mad_f32 v5, v2, v20, v3
	if (ex) { precise float r0 = F(v2) * F(v20); precise float r1 = r0 + F(v3); v5 = U(r1); }
	// 138: v_mac_f32_e32 v9, v20, v8
	if (ex) { precise float r0 = F(v20) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 139: s_load_dwordx2 vcc, s[18:19], 0x1c0
	s106 = camu(0x1c0);
	s107 = camu(0x1c4);
	// 140: v_mac_f32_e32 v13, v19, v11
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 141: v_mac_f32_e32 v5, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 142: v_mac_f32_e32 v9, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 143: v_mac_f32_e32 v13, v18, v10
	if (ex) { precise float r0 = F(v18) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 144: v_mac_f32_e32 v5, v18, v0
	if (ex) { precise float r0 = F(v18) * F(v0); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 145: v_mac_f32_e32 v9, v18, v6
	if (ex) { precise float r0 = F(v18) * F(v6); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 146: v_add_f32_e32 v2, v13, v24
	if (ex) { precise float r0 = F(v13) + F(v24); v2 = U(r0); }
	// 147: v_add_f32_e32 v0, v5, v4
	if (ex) { precise float r0 = F(v5) + F(v4); v0 = U(r0); }
	// 148: v_add_f32_e32 v1, v9, v23
	if (ex) { precise float r0 = F(v9) + F(v23); v1 = U(r0); }
	// 150: v_mad_f32 v4, s2, v2, s3
	if (ex) { precise float r0 = F(s2) * F(v2); precise float r1 = r0 + F(s3); v4 = U(r1); }
	// 151: v_mad_f32 v5, s14, v2, s15
	if (ex) { precise float r0 = F(s14) * F(v2); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 152: v_mad_f32 v3, s6, v2, s7
	if (ex) { precise float r0 = F(s6) * F(v2); precise float r1 = r0 + F(s7); v3 = U(r1); }
	// 153: v_mad_f32 v2, s10, v2, s11
	if (ex) { precise float r0 = F(s10) * F(v2); precise float r1 = r0 + F(s11); v2 = U(r1); }
	// 154: v_mac_f32_e32 v4, s1, v1
	if (ex) { precise float r0 = F(s1) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 155: v_mac_f32_e32 v5, s13, v1
	if (ex) { precise float r0 = F(s13) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 156: v_mac_f32_e32 v3, s5, v1
	if (ex) { precise float r0 = F(s5) * F(v1); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 157: v_mad_f32 v1, s9, v1, v2
	if (ex) { precise float r0 = F(s9) * F(v1); precise float r1 = r0 + F(v2); v1 = U(r1); }
	// 158: v_mad_f32 v2, s0, v0, v4
	if (ex) { precise float r0 = F(s0) * F(v0); precise float r1 = r0 + F(v4); v2 = U(r1); }
	// 159: v_mac_f32_e32 v5, s12, v0
	if (ex) { precise float r0 = F(s12) * F(v0); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 160: v_mac_f32_e32 v3, s4, v0
	if (ex) { precise float r0 = F(s4) * F(v0); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 161: v_mac_f32_e32 v1, s8, v0
	if (ex) { precise float r0 = F(s8) * F(v0); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 162: v_mac_f32_e32 v2, vcc_lo, v5
	if (ex) { precise float r0 = F(s106) * F(v5); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 163: v_mac_f32_e32 v3, vcc_hi, v5
	if (ex) { precise float r0 = F(s107) * F(v5); precise float r1 = r0 + F(v3); v3 = U(r1); }
	pos = vec4(F(v2), F(v3), F(v1), F(v5)); // 164: exp pos0 v2, v3, v1, v5 done
	vs2_out(pos, p0);
}
