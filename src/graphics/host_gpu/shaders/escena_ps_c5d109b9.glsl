// GENERADO por tools/rn/escena/gen.py desde c5d109b9c4fdd76a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s63 = 0x3d4ccccdu; // 6: s_mov_b32 s63, 0x3d4ccccd
	// 8: s_load_dwordx2 s[58:59], s[52:53], 0x2d0
	s58 = ubo(0);
	s59 = ubo(1);
	// 9: s_load_dword s62, s[52:53], 0x2d8
	s62 = ubo(2);
	// 13: s_load_dwordx16 s[0:15], s[54:55], 0x10
	s0 = ubo(3);
	s1 = ubo(4);
	s2 = ubo(5);
	s3 = ubo(6);
	s4 = ubo(7);
	s5 = ubo(8);
	s6 = ubo(9);
	s7 = ubo(10);
	s9 = ubo(11);
	s10 = ubo(12);
	s11 = ubo(13);
	s12 = ubo(14);
	s13 = ubo(15);
	s14 = ubo(16);
	s15 = ubo(17);
	// 17: s_load_dwordx4 s[80:83], s[54:55], 0xf8
	s80 = ubo(18);
	s81 = ubo(19);
	s82 = ubo(20);
	s83 = ubo(21);
	// 18: s_load_dwordx2 s[60:61], s[54:55], 0x88
	s60 = ubo(22);
	s61 = ubo(23);
	// 19: s_load_dwordx2 s[66:67], s[54:55], 0x70
	s66 = ubo(24);
	s67 = ubo(25);
	// 20: s_load_dword vcc_lo, s[54:55], 0x90
	s106 = ubo(26);
	// 21: s_load_dwordx2 s[76:77], s[54:55], 0xcc
	s76 = ubo(27);
	s77 = ubo(28);
	// 22: s_load_dword s65, s[54:55], 0xc0
	s65 = ubo(29);
	// 23: s_load_dword s78, s[54:55], 0xdc
	s78 = ubo(30);
	s107 = 0x42c80000u; // 24: s_mov_b32 vcc_hi, 0x42c80000
	// 25: s_load_dwordx2 s[84:85], s[54:55], 0x118
	s84 = ubo(31);
	s85 = ubo(32);
	// 26: s_load_dword s79, s[54:55], 0x54
	s79 = ubo(33);
	s64 = 0x3f733333u; // 27: s_mov_b32 s64, 0x3f733333
	m56 = ex; // 28: s_mov_b64 s[56:57], exec
	ex = esc_exec_vivo(); // 29: s_wqm_b64 exec, exec
	if (ex) v9 = imov(1, 1, 2); // 30: v_interp_mov_f32_e32 v9, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 31: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v6 = imov(1, 2, 2); // 32: v_interp_mov_f32_e32 v6, p0, attr1.z
	if (ex) v12 = imov(1, 2, 0); // 33: v_interp_mov_f32_e32 v12, p10, attr1.z
	if (ex) v4 = imov(1, 1, 1); // 34: v_interp_mov_f32_e32 v4, p20, attr1.y
	if (ex) v7 = imov(1, 2, 1); // 35: v_interp_mov_f32_e32 v7, p20, attr1.z
	// 36: v_fma_mix_f32 v13, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v13 = U(r0); }
	if (ex) v18 = imov(1, 3, 2); // 37: v_interp_mov_f32_e32 v18, p0, attr1.w
	// 38: v_fma_mix_f32 v11, 1.0, v12, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v6))); v11 = U(r0); }
	// 39: v_fma_mix_f32 v10, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v10 = U(r0); }
	// 40: v_fma_mix_f32 v8, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v8 = U(r0); }
	// 41: v_fma_mix_f32 v13, v0, v13, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v9)); v13 = U(r0); }
	if (ex) v17 = imov(1, 3, 0); // 42: v_interp_mov_f32_e32 v17, p10, attr1.w
	// 43: v_fma_mix_f32 v11, v0, v11, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v6)); v11 = U(r0); }
	// 44: v_fma_mix_f32 v12, 1.0, v12, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v6 >> 16u)))); v12 = U(r0); }
	if (ex) v22 = imov(1, 3, 1); // 45: v_interp_mov_f32_e32 v22, p20, attr1.w
	// 46: v_mac_f32_e32 v13, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 47: v_fma_mix_f32 v10, 1.0, v17, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v18))); v10 = U(r0); }
	// 48: v_mac_f32_e32 v11, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 49: v_fma_mix_f32 v8, v0, v12, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v6 >> 16u))); v8 = U(r0); }
	// 50: v_fma_mix_f32 v7, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v7 = U(r0); }
	// 52: v_add_f32_e32 v26, s58, v13
	if (ex) { float r0 = esc_fadd(F(s58), F(v13)); v26 = U(r0); }
	// 53: v_fma_mix_f32 v15, v0, v10, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v18)); v15 = U(r0); }
	// 54: v_add_f32_e32 v27, s62, v11
	if (ex) { float r0 = esc_fadd(F(s62), F(v11)); v27 = U(r0); }
	// 55: v_fma_mix_f32 v10, 1.0, v22, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v18))); v10 = U(r0); }
	// 56: v_mad_f32 v7, v1, v7, v8
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 57: v_mul_f32_e32 v12, 0.5, v26
	if (ex) { float r0 = esc_fmul(F(0x3f000000u), F(v26)); v12 = U(r0); }
	// 58: v_fma_mix_f32 v14, 1.0, v4, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 59: v_mul_f32_e32 v13, 0.5, v27
	if (ex) { float r0 = esc_fmul(F(0x3f000000u), F(v27)); v13 = U(r0); }
	// 60: v_mac_f32_e32 v15, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 61: v_fma_mix_f32 v10, 1.0, v5, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v9 >> 16u)))); v10 = U(r0); }
	// 62: v_subrev_f32_e32 v16, s13, v26
	if (ex) { float r0 = esc_fsub(F(v26), F(s13)); v16 = U(r0); }
	if (ex) v20 = imov(3, 3, 2); // 63: v_interp_mov_f32_e32 v20, p0, attr3.w
	// 64: image_sample v[4:6], v[12:13], s[16:23], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 65: image_sample v8, [v7, v15], s[24:31], s[48:51] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v15))); if (ex) { v8 = U(r[2]); } }
	// 66: v_fma_mix_f32 v9, v0, v10, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v9 >> 16u))); v9 = U(r0); }
	// 67: v_mul_f32_e32 v25, s4, v16
	if (ex) { float r0 = esc_fmul(F(s4), F(v16)); v25 = U(r0); }
	// 68: v_cvt_f32_ubyte0_e32 v19, v20
	if (ex) { v19 = U(float((v20 >> 0u) & 0xffu)); }
	if (ex) v11 = imov(3, 3, 0); // 69: v_interp_mov_f32_e32 v11, p10, attr3.w
	// 70: v_subrev_f32_e32 v10, s15, v27
	if (ex) { float r0 = esc_fsub(F(v27), F(s15)); v10 = U(r0); }
	// 71: v_mac_f32_e32 v9, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 72: v_mul_f32_e32 v14, s10, v16
	if (ex) { float r0 = esc_fmul(F(s10), F(v16)); v14 = U(r0); }
	// 73: v_mul_f32_e32 v19, 0x3b808081, v19
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v19)); v19 = U(r0); }
	// 74: v_cvt_f32_ubyte0_e32 v24, v11
	if (ex) { v24 = U(float((v11 >> 0u) & 0xffu)); }
	// 75: v_cvt_f32_ubyte1_e32 v20, v20
	if (ex) { v20 = U(float((v20 >> 8u) & 0xffu)); }
	// 76: v_add_f32_e32 v28, s59, v9
	if (ex) { float r0 = esc_fadd(F(s59), F(v9)); v28 = U(r0); }
	if (ex) v9 = imov(3, 3, 1); // 77: v_interp_mov_f32_e32 v9, p20, attr3.w
	if (ex) v36 = imov(3, 2, 0); // 78: v_interp_mov_f32_e32 v36, p10, attr3.z
	// 79: v_mad_f32 v24, 0x3b808081, v24, -v19
	if (ex) { precise float r0 = F(0x3b808081u) * F(v24); precise float r1 = r0 + (-F(v19)); v24 = U(r1); }
	if (ex) v32 = imov(3, 0, 0); // 80: v_interp_mov_f32_e32 v32, p10, attr3.x
	// 81: v_subrev_f32_e32 v23, s14, v28
	if (ex) { float r0 = esc_fsub(F(v28), F(s14)); v23 = U(r0); }
	// 82: v_cvt_f32_ubyte0_e32 v21, v9
	if (ex) { v21 = U(float((v9 >> 0u) & 0xffu)); }
	// 83: v_cvt_f32_ubyte1_e32 v11, v11
	if (ex) { v11 = U(float((v11 >> 8u) & 0xffu)); }
	// 84: v_mul_f32_e32 v16, 0x3b808081, v20
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v20)); v16 = U(r0); }
	// 85: v_cvt_f32_ubyte1_e32 v20, v9
	if (ex) { v20 = U(float((v9 >> 8u) & 0xffu)); }
	// 86: v_mac_f32_e32 v25, s5, v23
	if (ex) { precise float r0 = F(s5) * F(v23); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 87: v_mac_f32_e32 v14, s11, v23
	if (ex) { precise float r0 = F(s11) * F(v23); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 88: v_mad_f32 v23, v0, v24, v19
	if (ex) { precise float r0 = F(v0) * F(v24); precise float r1 = r0 + F(v19); v23 = U(r1); }
	// 89: v_mad_f32 v21, 0x3b808081, v21, -v19
	if (ex) { precise float r0 = F(0x3b808081u) * F(v21); precise float r1 = r0 + (-F(v19)); v21 = U(r1); }
	// 90: v_sub_f32_e32 v24, s59, v28
	if (ex) { float r0 = esc_fsub(F(s59), F(v28)); v24 = U(r0); }
	// 91: v_mac_f32_e32 v25, s6, v10
	if (ex) { precise float r0 = F(s6) * F(v10); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 92: v_mac_f32_e32 v14, s12, v10
	if (ex) { precise float r0 = F(s12) * F(v10); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 93: v_mad_f32 v19, 0x3b808081, v11, -v16
	if (ex) { precise float r0 = F(0x3b808081u) * F(v11); precise float r1 = r0 + (-F(v16)); v19 = U(r1); }
	// 94: v_mac_f32_e32 v23, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 95: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 96: v_mad_f32 v29, s0, v25, s2
	if (ex) { precise float r0 = F(s0) * F(v25); precise float r1 = r0 + F(s2); v29 = U(r1); }
	if (ex) v25 = imov(3, 2, 2); // 97: v_interp_mov_f32_e32 v25, p0, attr3.z
	// 98: v_mad_f32 v30, s1, v14, s3
	if (ex) { precise float r0 = F(s1) * F(v14); precise float r1 = r0 + F(s3); v30 = U(r1); }
	// 99: image_sample v14, v[12:13], s[40:47], s[48:51] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v12), F(v13))); if (ex) { v14 = U(r[2]); } }
	// 100: v_mad_f32 v34, 2.0, v23, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v23); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	// 101: v_sub_f32_e32 v23, s62, v27
	if (ex) { float r0 = esc_fsub(F(s62), F(v27)); v23 = U(r0); }
	// 102: v_fma_mix_f32 v40, 1.0, v36, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v25))); v40 = U(r0); }
	// 103: image_sample v[9:11], v[29:30], s[32:39], s[72:75] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v29), F(v30))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 104: v_sub_f32_e32 v29, s58, v26
	if (ex) { float r0 = esc_fsub(F(s58), F(v26)); v29 = U(r0); }
	// 105: v_mad_f32 v21, v0, v19, v16
	if (ex) { precise float r0 = F(v0) * F(v19); precise float r1 = r0 + F(v16); v21 = U(r1); }
	// 106: v_mad_f32 v16, 0x3b808081, v20, -v16
	if (ex) { precise float r0 = F(0x3b808081u) * F(v20); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	if (ex) v20 = imov(3, 0, 2); // 107: v_interp_mov_f32_e32 v20, p0, attr3.x
	// 108: v_fma_mix_f32 v40, v0, v40, v25 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32(v25)); v40 = U(r0); }
	// 109: v_mul_f32_e32 v37, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v37 = U(r0); }
	if (ex) v19 = imov(3, 1, 1); // 110: v_interp_mov_f32_e32 v19, p20, attr3.y
	if (ex) v31 = imov(3, 2, 1); // 111: v_interp_mov_f32_e32 v31, p20, attr3.z
	// 112: v_fma_mix_f32 v44, 1.0, v32, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v20 >> 16u)))); v44 = U(r0); }
	// 113: v_fma_mix_f32 v39, 1.0, v32, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v20))); v39 = U(r0); }
	// 114: v_mac_f32_e32 v37, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 115: v_mac_f32_e32 v21, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v16 = imov(3, 1, 2); // 116: v_interp_mov_f32_e32 v16, p0, attr3.y
	if (ex) v38 = imov(3, 1, 0); // 117: v_interp_mov_f32_e32 v38, p10, attr3.y
	// 118: v_fma_mix_f32 v41, 1.0, v31, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v25))); v41 = U(r0); }
	// 119: v_mad_f32 v32, v23, v23, v37
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v37); v32 = U(r1); }
	// 121: v_subrev_f32_e32 v6, s60, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s60)); v6 = U(r0); }
	// 122: v_mad_f32 v30, s77, v21, s76
	if (ex) { precise float r0 = F(s77) * F(v21); precise float r1 = r0 + F(s76); v30 = U(r1); }
	if (ex) v21 = imov(3, 0, 1); // 123: v_interp_mov_f32_e32 v21, p20, attr3.x
	// 124: v_fma_mix_f32 v33, 1.0, v38, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v16))); v33 = U(r0); }
	// 125: v_rsq_f32_e32 v32, v32
	if (ex) { v32 = U(inversesqrt(flush(F(v32)))); }
	// 126: v_mul_f32_e32 v6, s61, v6
	if (ex) { float r0 = esc_fmul(F(s61), F(v6)); v6 = U(r0); }
	// 127: v_fma_mix_f32 v38, 1.0, v38, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v16 >> 16u)))); v38 = U(r0); }
	// 128: v_fma_mix_f32 v42, v0, v39, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32(v20)); v42 = U(r0); }
	// 129: v_fma_mix_f32 v39, 1.0, v19, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v16 >> 16u)))); v39 = U(r0); }
	// 130: v_fma_mix_f32 v43, 1.0, v21, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v20))); v43 = U(r0); }
	// 131: v_fma_mix_f32 v33, v0, v33, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v16)); v33 = U(r0); }
	// 132: v_fma_mix_f32 v37, 1.0, v19, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v16))); v37 = U(r0); }
	// 133: v_fma_mix_f32 v38, v0, v38, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v16 >> 16u))); v38 = U(r0); }
	// 134: v_mad_f32 v19, v1, v41, v40
	if (ex) { precise float r0 = F(v1) * F(v41); precise float r1 = r0 + F(v40); v19 = U(r1); }
	// 135: v_fma_mix_f32 v40, v0, v44, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v44), f16tof32((v20 >> 16u))); v40 = U(r0); }
	// 136: v_mad_f32 v16, v1, v43, v42
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v42); v16 = U(r1); }
	// 137: v_fma_mix_f32 v43, 1.0, v21, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v20 >> 16u)))); v43 = U(r0); }
	// 138: v_fma_mix_f32 v41, 1.0, v17, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v18 >> 16u)))); v41 = U(r0); }
	// 139: v_rcp_f32_e32 v42, s78
	if (ex) { v42 = U((1.0 / flush(F(s78)))); }
	// 140: v_mad_f32 v20, v1, v37, v33
	if (ex) { precise float r0 = F(v1) * F(v37); precise float r1 = r0 + F(v33); v20 = U(r1); }
	// 141: v_mad_f32 v21, v1, v39, v38
	if (ex) { precise float r0 = F(v1) * F(v39); precise float r1 = r0 + F(v38); v21 = U(r1); }
	// 142: v_mul_f32_e32 v39, v32, v23
	if (ex) { float r0 = esc_fmul(F(v32), F(v23)); v39 = U(r0); }
	// 143: v_mul_f32_e32 v44, v16, v19
	if (ex) { float r0 = esc_fmul(F(v16), F(v19)); v44 = U(r0); }
	// 144: v_mad_f32 v17, v1, v43, v40
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v40); v17 = U(r1); }
	// 145: v_rcp_f32_e32 v40, s83
	if (ex) { v40 = U((1.0 / flush(F(s83)))); }
	if (ex) v38 = imov(2, 0, 2); // 146: v_interp_mov_f32_e32 v38, p0, attr2.x
	// 147: v_fma_mix_f32 v37, v0, v41, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v41), f16tof32((v18 >> 16u))); v37 = U(r0); }
	// 148: v_fma_mix_f32 v18, 1.0, v22, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v18 >> 16u)))); v18 = U(r0); }
	// 149: v_mul_f32_e32 v29, v32, v29
	if (ex) { float r0 = esc_fmul(F(v32), F(v29)); v29 = U(r0); }
	// 150: v_mul_f32_e32 v41, v17, v20
	if (ex) { float r0 = esc_fmul(F(v17), F(v20)); v41 = U(r0); }
	// 151: v_cvt_f32_i32_e32 v33, v38
	if (ex) { v33 = U(float(int(v38))); }
	// 152: v_mac_f32_e64 v44, -v17, v21
	if (ex) { precise float r0 = (-F(v17)) * F(v21); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 153: v_mad_f32 v18, v1, v18, v37
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v37); v18 = U(r1); }
	// 154: v_mul_f32_e32 v37, v20, v29
	if (ex) { float r0 = esc_fmul(F(v20), F(v29)); v37 = U(r0); }
	// 155: v_mul_f32_e32 v38, v32, v24
	if (ex) { float r0 = esc_fmul(F(v32), F(v24)); v38 = U(r0); }
	// 156: s_load_dword vcc_lo, s[54:55], 0x108
	s106 = ubo(34);
	// 157: v_mul_f32_e32 v22, v33, v44
	if (ex) { float r0 = esc_fmul(F(v33), F(v44)); v22 = U(r0); }
	// 158: v_mul_f32_e32 v24, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v24 = U(r0); }
	// 160: v_mad_f32 v9, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 161: v_mac_f32_e64 v41, -v18, v19
	if (ex) { precise float r0 = (-F(v18)) * F(v19); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 162: v_mac_f32_e32 v37, v38, v21
	if (ex) { precise float r0 = F(v38) * F(v21); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 163: v_mul_f32_e32 v44, v22, v29
	if (ex) { float r0 = esc_fmul(F(v22), F(v29)); v44 = U(r0); }
	// 164: v_mac_f32_e64 v24, -v16, v20
	if (ex) { precise float r0 = (-F(v16)) * F(v20); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 166: v_rcp_f32_e32 v47, vcc_lo
	if (ex) { v47 = U((1.0 / flush(F(s106)))); }
	// 167: v_mul_f32_e32 v23, v33, v41
	if (ex) { float r0 = esc_fmul(F(v33), F(v41)); v23 = U(r0); }
	// 168: v_mul_f32_sdwa v32, s85, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s85), F(v40)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 169: v_subrev_f32_e32 v40, s66, v8
	if (ex) { float r0 = esc_fsub(F(v8), F(s66)); v40 = U(r0); }
	// 170: v_sub_f32_e32 v8, v8, v34
	if (ex) { float r0 = esc_fsub(F(v8), F(v34)); v8 = U(r0); }
	// 171: v_mul_f32_e32 v24, v33, v24
	if (ex) { float r0 = esc_fmul(F(v33), F(v24)); v24 = U(r0); }
	// 172: v_mul_f32_e32 v41, v18, v29
	if (ex) { float r0 = esc_fmul(F(v18), F(v29)); v41 = U(r0); }
	// 173: v_mac_f32_e32 v37, v39, v19
	if (ex) { precise float r0 = F(v39) * F(v19); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 174: v_mac_f32_e32 v44, v38, v23
	if (ex) { precise float r0 = F(v38) * F(v23); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 175: v_sub_f32_e32 v33, s84, v32
	if (ex) { float r0 = esc_fsub(F(s84), F(v32)); v33 = U(r0); }
	// 176: v_fma_mix_f32 v43, 1.0, v36, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v25 >> 16u)))); v43 = U(r0); }
	// 177: v_mul_f32_sdwa v36, s67, v40 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s67), F(v40)); float om = esc_fmul(r0, 2.0); v36 = U(om); }
	// 178: v_mul_f32_e32 v45, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v45 = U(r0); }
	// 179: v_mad_f32 v29, v24, v39, v44
	if (ex) { precise float r0 = F(v24) * F(v39); precise float r1 = r0 + F(v44); v29 = U(r1); }
	// 180: v_mac_f32_e32 v41, v38, v16
	if (ex) { precise float r0 = F(v38) * F(v16); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 181: v_fma_mix_f32 v38, v0, v43, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v43), f16tof32((v25 >> 16u))); v38 = U(r0); }
	// 182: v_fma_mix_f32 v25, 1.0, v31, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v25 >> 16u)))); v25 = U(r0); }
	// 183: v_mad_f32 v31, 2.0, v6, -v36
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + (-F(v36)); v31 = U(r1); }
	// 184: v_mac_f32_e32 v45, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 185: v_mac_f32_e32 v41, v39, v17
	if (ex) { precise float r0 = F(v39) * F(v17); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 186: v_mad_f32 v39, -v35, v8, 1.0 clamp
	if (ex) { precise float r0 = (-F(v35)) * F(v8); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v39 = U(cl); }
	// 187: v_mul_f32_e32 v46, 2.0, v6
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v6)); v46 = U(r0); }
	// 188: v_mad_f32 v25, v1, v25, v38
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v38); v25 = U(r1); }
	// 189: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 190: v_mac_f32_e32 v45, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 191: v_mad_f32 v31, v39, v31, v36
	if (ex) { precise float r0 = F(v39) * F(v31); precise float r1 = r0 + F(v36); v31 = U(r1); }
	// 192: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 193: v_mov_b32_e32 v38, 0x3f4ccccd
	if (ex) { v38 = 0x3f4ccccdu; }
	// 194: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 195: v_rsq_f32_e32 v48, v45
	if (ex) { v48 = U(inversesqrt(flush(F(v45)))); }
	// 196: v_sub_f32_e32 v40, v30, v31
	if (ex) { float r0 = esc_fsub(F(v30), F(v31)); v40 = U(r0); }
	// 197: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 198: v_mov_b32_e32 v45, 1.0
	if (ex) { v45 = 0x3f800000u; }
	// 199: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 200: v_mul_f32_e32 v49, v48, v37
	if (ex) { float r0 = esc_fmul(F(v48), F(v37)); v49 = U(r0); }
	// 201: v_max_f32_e32 v50, 0, v40
	if (ex) { v50 = U(fmax_e(F(0x00000000u), F(v40))); }
	// 202: v_mad_f32 v52, v42, v40, 1.0 clamp
	if (ex) { precise float r0 = F(v42) * F(v40); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v52 = U(cl); }
	// 203: v_mul_f32_sdwa v51, vcc_hi, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v40)); float cl = clamp(r0, 0.0, 1.0); v51 = U(cl); }
	// 204: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 205: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 206: v_mul_f32_e32 v53, s65, v50
	if (ex) { float r0 = esc_fmul(F(s65), F(v50)); v53 = U(r0); }
	// 207: v_mad_f32 v50, -0.5, v50, -v31
	if (ex) { precise float r0 = F(0xbf000000u) * F(v50); precise float r1 = r0 + (-F(v31)); v50 = U(r1); }
	// 208: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 209: v_mul_f32_e32 v54, 0xbfb8aa3b, v53
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v53)); v54 = U(r0); }
	// 210: v_subrev_f32_e32 v53, s80, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s80)); v53 = U(r0); }
	// 211: v_mad_f32 v14, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v14 = U(r1); }
	// 212: v_mad_f32 v11, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v11 = U(r1); }
	// 213: v_exp_f32_e32 v54, v54
	if (ex) { v54 = U(exp2(flush(F(v54)))); }
	// 214: v_mul_f32_e32 v10, s81, v53
	if (ex) { float r0 = esc_fmul(F(s81), F(v53)); v10 = U(r0); }
	// 215: v_mul_f32_e32 v55, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v55 = U(r0); }
	// 216: v_mul_f32_e32 v53, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v53 = U(r0); }
	// 217: v_sub_f32_e32 v54, v52, v54
	if (ex) { float r0 = esc_fsub(F(v52), F(v54)); v54 = U(r0); }
	// 218: v_mul_f32_e32 v52, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v52 = U(r0); }
	// 219: v_bfi_b32 v14, 0x80000000, v14, v55
	if (ex) { v14 = ((0x80000000u & v14) | (~0x80000000u & v55)); }
	// 220: v_bfi_b32 v9, 0x80000000, v9, v53
	if (ex) { v9 = ((0x80000000u & v9) | (~0x80000000u & v53)); }
	m0 = ex && (F(0xbf800000u) >= F(v54)); // 221: v_cmp_ge_f32_sdwa s[0:1], -1.0, v54 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x3f800000u) <= F(v54)); // 222: v_cmp_le_f32_e32 vcc, 1.0, v54
	// 223: v_fma_f32 v53, 0.5, v54, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v54), F(0x3f000000u)); v53 = U(r0); }
	// 224: v_mad_f32 v54, 0x3e4ccccd, v14, -s82
	if (ex) { precise float r0 = F(0x3e4ccccdu) * F(v14); precise float r1 = r0 + (-F(s82)); v54 = U(r1); }
	// 225: v_bfi_b32 v14, 0x80000000, v11, v52
	if (ex) { v14 = ((0x80000000u & v11) | (~0x80000000u & v52)); }
	// 226: v_mul_f32_e32 v52, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v52 = U(r0); }
	m106 = m0 || m106; // 227: s_or_b64 vcc, s[0:1], vcc
	// 228: v_cndmask_b32_e32 v51, v51, v53, vcc
	if (ex) { v51 = (m106 ? v53 : v51); }
	// 229: v_mul_f32_sdwa v47, v47, v54 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v47), F(v54)); float cl = clamp(r0, 0.0, 1.0); v47 = U(cl); }
	// 230: v_mac_f32_e32 v52, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 231: v_mul_f32_e32 v53, s10, v14
	if (ex) { float r0 = esc_fmul(F(s10), F(v14)); v53 = U(r0); }
	// 232: v_mul_f32_e32 v14, s12, v14
	if (ex) { float r0 = esc_fmul(F(s12), F(v14)); v14 = U(r0); }
	// 233: v_mac_f32_e32 v31, v50, v51
	if (ex) { precise float r0 = F(v50) * F(v51); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 234: v_mad_f32 v33, v47, v33, v32
	if (ex) { precise float r0 = F(v47) * F(v33); precise float r1 = r0 + F(v32); v33 = U(r1); }
	// 235: v_sub_f32_e32 v32, 1.0, v52
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v52)); v32 = U(r0); }
	// 236: v_mad_f32 v10, 2.0, v10, -v31
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + (-F(v31)); v10 = U(r1); }
	m106 = ex && !(F(v33) <= F(s63)); // 237: v_cmp_nle_f32_sdwa vcc, v33, s63 src0_sel:DWORD src1_sel:DWORD
	// 238: v_sqrt_f32_e32 v32, v32
	if (ex) { v32 = U(sqrt(flush(F(v32)))); }
	// 239: v_mac_f32_e32 v31, v10, v33
	if (ex) { precise float r0 = F(v10) * F(v33); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 240: v_cndmask_b32_e32 v10, 0, v33, vcc
	if (ex) { v10 = (m106 ? v33 : 0x00000000u); }
	// 241: v_mac_f32_e32 v53, s7, v32
	if (ex) { precise float r0 = F(s7) * F(v32); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 242: v_mad_f32 v32, s9, v32, v14
	if (ex) { precise float r0 = F(s9) * F(v32); precise float r1 = r0 + F(v14); v32 = U(r1); }
	// 243: v_mul_f32_sdwa v11, s79, v31 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s79), F(v31)); float om = esc_fmul(r0, 0.5); v11 = U(om); }
	m0 = ex && (F(s64) <= F(v10)); // 244: v_cmp_le_f32_sdwa s[0:1], s64, v10 src0_sel:DWORD src1_sel:DWORD
	// 245: v_mac_f32_e32 v53, s4, v9
	if (ex) { precise float r0 = F(s4) * F(v9); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 246: v_mac_f32_e32 v32, s6, v9
	if (ex) { precise float r0 = F(s6) * F(v9); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 247: v_mul_f32_sdwa v9, v48, -v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v48), (-F(v11))); v9 = U(r0); }
	// 248: v_mad_f32 v14, v49, v11, v7
	if (ex) { precise float r0 = F(v49) * F(v11); precise float r1 = r0 + F(v7); v14 = U(r1); }
	// 249: v_cndmask_b32_e64 v47, v10, 1.0, s[0:1]
	if (ex) { v47 = (m0 ? 0x3f800000u : v10); }
	// 250: v_mac_f32_e32 v15, v29, v9
	if (ex) { precise float r0 = F(v29) * F(v9); precise float r1 = r0 + F(v15); v15 = U(r1); }
	m2 = ex && (F(s64) <= F(v47)); // 251: v_cmp_le_f32_sdwa s[2:3], s64, v47 src0_sel:DWORD src1_sel:DWORD
	// 252: image_sample v[9:11], v[14:15], s[24:31], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v14), F(v15))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 253: v_cndmask_b32_e64 v7, v47, 1.0, s[2:3]
	if (ex) { v7 = (m2 ? 0x3f800000u : v47); }
	m4 = ex && (F(s64) <= F(v7)); // 254: v_cmp_le_f32_sdwa s[4:5], s64, v7 src0_sel:DWORD src1_sel:DWORD
	// 255: v_cndmask_b32_e64 v29, v7, 1.0, s[4:5]
	if (ex) { v29 = (m4 ? 0x3f800000u : v7); }
	// 257: v_subrev_f32_e32 v7, s66, v11
	if (ex) { float r0 = esc_fsub(F(v11), F(s66)); v7 = U(r0); }
	// 258: v_sub_f32_e32 v34, v11, v34
	if (ex) { float r0 = esc_fsub(F(v11), F(v34)); v34 = U(r0); }
	// 259: v_mul_f32_sdwa v11, s67, v7 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s67), F(v7)); float om = esc_fmul(r0, 2.0); v11 = U(om); }
	// 260: v_mad_f32 v7, -v35, v34, 1.0 clamp
	if (ex) { precise float r0 = (-F(v35)) * F(v34); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v7 = U(cl); }
	// 261: v_mul_f32_e32 v34, v35, v34
	if (ex) { float r0 = esc_fmul(F(v35), F(v34)); v34 = U(r0); }
	// 262: v_mad_f32 v6, 2.0, v6, -v11
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + (-F(v11)); v6 = U(r1); }
	m6 = ex && (F(s64) <= F(v34)); // 263: v_cmp_le_f32_sdwa s[6:7], s64, v34 src0_sel:DWORD src1_sel:DWORD
	// 264: v_mad_f32 v6, v7, v6, v11
	if (ex) { precise float r0 = F(v7) * F(v6); precise float r1 = r0 + F(v11); v6 = U(r1); }
	// 265: v_cndmask_b32_e64 v7, v7, 0, s[6:7]
	if (ex) { v7 = (m6 ? 0x00000000u : v7); }
	// 266: v_sub_f32_e32 v6, v30, v6
	if (ex) { float r0 = esc_fsub(F(v30), F(v6)); v6 = U(r0); }
	m8 = ex && (F(s64) <= F(v7)); // 267: v_cmp_le_f32_sdwa s[8:9], s64, v7 src0_sel:DWORD src1_sel:DWORD
	// 268: v_max_f32_e32 v34, 0, v6
	if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 269: v_mad_f32 v6, v42, v6, 1.0 clamp
	if (ex) { precise float r0 = F(v42) * F(v6); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v6 = U(cl); }
	// 270: v_cndmask_b32_e64 v42, v7, 1.0, s[8:9]
	if (ex) { v42 = (m8 ? 0x3f800000u : v7); }
	// 271: v_mul_f32_e32 v7, s65, v34
	if (ex) { float r0 = esc_fmul(F(s65), F(v34)); v7 = U(r0); }
	// 272: v_mul_f32_e32 v7, 0xbfb8aa3b, v7
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v7)); v7 = U(r0); }
	// 273: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 274: v_sub_f32_e32 v6, v6, v7
	if (ex) { float r0 = esc_fsub(F(v6), F(v7)); v6 = U(r0); }
	m106 = ex && (F(0xbf666666u) >= F(v6)); // 275: v_cmp_ge_f32_e32 vcc, 0xbf666666, v6
	// 276: v_fma_f32 v6, 0.5, v6, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); v6 = U(r0); }
	// 277: v_cndmask_b32_sdwa v6, v6, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? 0x00000000u : v6); }
	m106 = m4 || m106; // 278: s_or_b64 vcc, s[4:5], vcc
	// 279: v_cndmask_b32_sdwa v35, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v35 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = ex && (F(s64) <= F(v6)); // 280: v_cmp_le_f32_e32 vcc, s64, v6
	// 281: v_cndmask_b32_sdwa v6, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? 0x3f800000u : v6); }
	m106 = m106 || m8; // 282: s_or_b64 vcc, vcc, s[8:9]
	m0 = !(m0 || m106); // 283: s_nor_b64 s[0:1], s[0:1], vcc
	m106 = ex && (F(s64) <= F(v6)); // 284: v_cmp_le_f32_e32 vcc, s64, v6
	// 285: v_cndmask_b32_sdwa v34, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? 0x3f800000u : v6); }
	m106 = m106 || m6; // 286: s_or_b64 vcc, vcc, s[6:7]
	m106 = m2 || m106; // 287: s_or_b64 vcc, s[2:3], vcc
	// 288: v_cndmask_b32_sdwa v47, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v47 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = ex; ex = ex && m0; // 289: s_and_saveexec_b64 vcc, s[0:1]
	// 291: s_load_dwordx4 s[8:11], s[54:55], 0x60
	s8 = ubo(35);
	s9 = ubo(36);
	s10 = ubo(37);
	// 294: image_sample v[6:8], v[14:15], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 296: v_mul_f32_e32 v39, s8, v6
	if (ex) { float r0 = esc_fmul(F(s8), F(v6)); v39 = U(r0); }
	// 297: v_mul_f32_e32 v40, s9, v7
	if (ex) { float r0 = esc_fmul(F(s9), F(v7)); v40 = U(r0); }
	// 298: v_mul_f32_e32 v41, s10, v8
	if (ex) { float r0 = esc_fmul(F(s10), F(v8)); v41 = U(r0); }
	// 301: image_sample v[6:8], v[14:15], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 302: v_mov_b32_e32 v36, v10
	if (ex) { v36 = v10; }
	// 303: v_mov_b32_e32 v38, v9
	if (ex) { v38 = v9; }
	// 304: v_mov_b32_e32 v37, v11
	if (ex) { v37 = v11; }
	// 306: v_mad_f32 v43, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 307: v_mad_f32 v44, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 308: v_mul_f32_e32 v6, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v6 = U(r0); }
	// 309: v_mac_f32_e32 v6, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 310: v_sub_f32_e32 v6, 1.0, v6
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
	// 311: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 312: v_sqrt_f32_e32 v45, v6
	if (ex) { v45 = U(sqrt(flush(F(v6)))); }
	ex = m106; // 313: s_mov_b64 exec, vcc
	// 314: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 315: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 316: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	// 317: v_mov_b32_e32 v15, 0x3f4ccccd
	if (ex) { v15 = 0x3f4ccccdu; }
	// 318: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	// 319: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 320: v_mov_b32_e32 v51, 1.0
	if (ex) { v51 = 0x3f800000u; }
	// 321: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 322: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 323: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (0x00000000u != v47); // 324: v_cmpx_ne_u32_e32 0, v47
	// 328: image_sample v[9:11], v[12:13], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 330: v_mov_b32_e32 v7, v46
	if (ex) { v7 = v46; }
	// 331: v_mov_b32_e32 v14, v5
	if (ex) { v14 = v5; }
	// 332: v_mov_b32_e32 v15, v4
	if (ex) { v15 = v4; }
	// 334: image_sample v[4:6], v[12:13], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 336: v_mad_f32 v47, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 337: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 338: v_mul_f32_e32 v48, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v48 = U(r0); }
	// 339: v_mul_f32_e32 v5, v20, v47
	if (ex) { float r0 = esc_fmul(F(v20), F(v47)); v5 = U(r0); }
	// 340: v_mul_f32_e32 v46, v22, v47
	if (ex) { float r0 = esc_fmul(F(v22), F(v47)); v46 = U(r0); }
	// 341: v_mul_f32_e32 v47, v18, v47
	if (ex) { float r0 = esc_fmul(F(v18), F(v47)); v47 = U(r0); }
	// 342: v_mac_f32_e32 v48, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 343: v_sub_f32_e32 v48, 1.0, v48
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v48)); v48 = U(r0); }
	// 344: v_max_f32_e32 v48, 0, v48
	if (ex) { v48 = U(fmax_e(F(0x00000000u), F(v48))); }
	// 345: v_sqrt_f32_e32 v48, v48
	if (ex) { v48 = U(sqrt(flush(F(v48)))); }
	// 346: v_mad_f32 v49, v48, v23, v46
	if (ex) { precise float r0 = F(v48) * F(v23); precise float r1 = r0 + F(v46); v49 = U(r1); }
	// 347: v_mad_f32 v51, v48, v16, v47
	if (ex) { precise float r0 = F(v48) * F(v16); precise float r1 = r0 + F(v47); v51 = U(r1); }
	// 348: v_mad_f32 v48, v48, v21, v5
	if (ex) { precise float r0 = F(v48) * F(v21); precise float r1 = r0 + F(v5); v48 = U(r1); }
	// 349: v_mac_f32_e64 v49, v24, -v4
	if (ex) { precise float r0 = F(v24) * (-F(v4)); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 350: v_mac_f32_e64 v51, -v4, v17
	if (ex) { precise float r0 = (-F(v4)) * F(v17); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 351: v_mac_f32_e64 v48, -v4, v19
	if (ex) { precise float r0 = (-F(v4)) * F(v19); precise float r1 = r0 + F(v48); v48 = U(r1); }
	ex = m106; // 352: s_mov_b64 exec, vcc
	m28 = m106; // 353: s_mov_b64 s[28:29], vcc
	// 354: v_sub_f32_e32 v4, v48, v43
	if (ex) { float r0 = esc_fsub(F(v48), F(v43)); v4 = U(r0); }
	// 355: v_sub_f32_e32 v5, v49, v44
	if (ex) { float r0 = esc_fsub(F(v49), F(v44)); v5 = U(r0); }
	// 356: v_sub_f32_e32 v46, v51, v45
	if (ex) { float r0 = esc_fsub(F(v51), F(v45)); v46 = U(r0); }
	// 357: v_sub_f32_e32 v47, v9, v39
	if (ex) { float r0 = esc_fsub(F(v9), F(v39)); v47 = U(r0); }
	// 358: v_sub_f32_e32 v9, v10, v40
	if (ex) { float r0 = esc_fsub(F(v10), F(v40)); v9 = U(r0); }
	// 359: v_mad_f32 v4, v42, v4, v43
	if (ex) { precise float r0 = F(v42) * F(v4); precise float r1 = r0 + F(v43); v4 = U(r1); }
	// 360: v_mad_f32 v5, v42, v5, v44
	if (ex) { precise float r0 = F(v42) * F(v5); precise float r1 = r0 + F(v44); v5 = U(r1); }
	// 361: v_mad_f32 v46, v42, v46, v45
	if (ex) { precise float r0 = F(v42) * F(v46); precise float r1 = r0 + F(v45); v46 = U(r1); }
	// 362: v_sub_f32_e32 v10, v11, v41
	if (ex) { float r0 = esc_fsub(F(v11), F(v41)); v10 = U(r0); }
	// 363: v_sub_f32_e32 v6, v6, v8
	if (ex) { float r0 = esc_fsub(F(v6), F(v8)); v6 = U(r0); }
	// 364: v_mul_f32_e32 v43, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v43 = U(r0); }
	// 365: v_sub_f32_e32 v15, v15, v38
	if (ex) { float r0 = esc_fsub(F(v15), F(v38)); v15 = U(r0); }
	// 366: v_sub_f32_e32 v11, v14, v36
	if (ex) { float r0 = esc_fsub(F(v14), F(v36)); v11 = U(r0); }
	// 367: v_sub_f32_e32 v14, v7, v37
	if (ex) { float r0 = esc_fsub(F(v7), F(v37)); v14 = U(r0); }
	// 368: v_mad_f32 v7, v42, v47, v39
	if (ex) { precise float r0 = F(v42) * F(v47); precise float r1 = r0 + F(v39); v7 = U(r1); }
	// 369: v_mac_f32_e32 v43, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 370: v_mad_f32 v9, v42, v9, v40
	if (ex) { precise float r0 = F(v42) * F(v9); precise float r1 = r0 + F(v40); v9 = U(r1); }
	// 371: v_mad_f32 v10, v42, v10, v41
	if (ex) { precise float r0 = F(v42) * F(v10); precise float r1 = r0 + F(v41); v10 = U(r1); }
	// 372: v_mad_f32 v6, v42, v6, v8
	if (ex) { precise float r0 = F(v42) * F(v6); precise float r1 = r0 + F(v8); v6 = U(r1); }
	// 373: v_mad_f32 v40, v42, v15, v38
	if (ex) { precise float r0 = F(v42) * F(v15); precise float r1 = r0 + F(v38); v40 = U(r1); }
	// 374: v_mac_f32_e32 v43, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 375: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 376: v_mov_b32_e32 v8, 0x3f4ccccd
	if (ex) { v8 = 0x3f4ccccdu; }
	// 377: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 378: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 379: v_mov_b32_e32 v50, 0
	if (ex) { v50 = 0x00000000u; }
	// 380: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 381: v_mac_f32_e32 v36, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 382: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 383: v_mac_f32_e32 v37, v14, v42
	if (ex) { precise float r0 = F(v14) * F(v42); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 384: v_rsq_f32_e32 v14, v43
	if (ex) { v14 = U(inversesqrt(flush(F(v43)))); }
	// 385: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 386: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 387: v_mul_f32_e32 v48, v14, v4
	if (ex) { float r0 = esc_fmul(F(v14), F(v4)); v48 = U(r0); }
	// 388: v_mul_f32_e32 v49, v14, v5
	if (ex) { float r0 = esc_fmul(F(v14), F(v5)); v49 = U(r0); }
	// 389: v_mul_f32_e32 v14, v14, v46
	if (ex) { float r0 = esc_fmul(F(v14), F(v46)); v14 = U(r0); }
	ex = ex && (0x00000000u != v35); // 390: v_cmpx_ne_u32_e32 0, v35
	// 392: v_mov_b32_e32 v45, v30
	if (ex) { v45 = v30; }
	// 393: s_load_dwordx4 s[8:11], s[52:53], 0x660
	s8 = ubo(38);
	s9 = ubo(39);
	s10 = ubo(40);
	s11 = ubo(41);
	// 394: s_load_dwordx4 s[12:15], s[52:53], 0x640
	s12 = ubo(42);
	s13 = ubo(43);
	s14 = ubo(44);
	s15 = ubo(45);
	// 396: s_load_dwordx2 vcc, s[54:55], 0xc4
	s106 = ubo(46);
	s107 = ubo(47);
	// 397: s_load_dwordx4 s[24:27], s[54:55], 0xb0
	s24 = ubo(48);
	s25 = ubo(49);
	s26 = ubo(50);
	// 398: v_mov_b32_e32 v11, 0xbe4ccccc
	if (ex) { v11 = 0xbe4cccccu; }
	// 400: v_mad_f32 v4, s10, v27, s11
	if (ex) { precise float r0 = F(s10) * F(v27); precise float r1 = r0 + F(s11); v4 = U(r1); }
	// 401: v_mad_f32 v5, s14, v27, s15
	if (ex) { precise float r0 = F(s14) * F(v27); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 402: v_mov_b32_e32 v8, vcc_lo
	if (ex) { v8 = s106; }
	// 403: v_mov_b32_e32 v39, s24
	if (ex) { v39 = s24; }
	// 404: v_mov_b32_e32 v50, s25
	if (ex) { v50 = s25; }
	// 405: v_mad_f32 v15, s9, v28, v4
	if (ex) { precise float r0 = F(s9) * F(v28); precise float r1 = r0 + F(v4); v15 = U(r1); }
	// 406: v_mad_f32 v4, s13, v28, v5
	if (ex) { precise float r0 = F(s13) * F(v28); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 407: v_mov_b32_e32 v38, s26
	if (ex) { v38 = s26; }
	// 408: v_mac_f32_e32 v15, s8, v26
	if (ex) { precise float r0 = F(s8) * F(v26); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 409: v_mac_f32_e32 v4, s12, v26
	if (ex) { precise float r0 = F(s12) * F(v26); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 410: image_sample v[4:5], [v4, v15], s[0:7], s[72:75] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v4), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 412: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 413: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 414: v_mul_f32_e32 v27, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v27 = U(r0); }
	// 415: v_mul_f32_e32 v26, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v26 = U(r0); }
	// 416: v_bfi_b32 v4, 0x80000000, v4, v27
	if (ex) { v4 = ((0x80000000u & v4) | (~0x80000000u & v27)); }
	// 417: v_bfi_b32 v5, 0x80000000, v5, v26
	if (ex) { v5 = ((0x80000000u & v5) | (~0x80000000u & v26)); }
	// 418: v_mul_f32_e32 v4, vcc_hi, v4
	if (ex) { float r0 = esc_fmul(F(s107), F(v4)); v4 = U(r0); }
	// 419: v_mul_f32_e32 v5, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v5 = U(r0); }
	// 420: v_mul_f32_e32 v26, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v26 = U(r0); }
	// 421: v_mac_f32_e32 v26, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 422: v_add_f32_e32 v26, 1.0, v26
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v26)); v26 = U(r0); }
	// 423: v_rsq_f32_e32 v43, v26
	if (ex) { v43 = U(inversesqrt(flush(F(v26)))); }
	// 424: v_mul_f32_e32 v47, v43, v4
	if (ex) { float r0 = esc_fmul(F(v43), F(v4)); v47 = U(r0); }
	// 425: v_mul_f32_e32 v42, v43, v5
	if (ex) { float r0 = esc_fmul(F(v43), F(v5)); v42 = U(r0); }
	ex = m28; // 426: s_mov_b64 exec, s[28:29]
	s106 = 0xbe800000u; // 427: s_mov_b32 vcc_lo, 0xbe800000
	s3 = 0x3f400000u; // 428: s_mov_b32 s3, 0x3f400000
	// 429: v_mad_f32 v26, 0x3fa00000, v40, vcc_lo clamp
	if (ex) { precise float r0 = F(0x3fa00000u) * F(v40); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v26 = U(cl); }
	// 430: v_mad_f32 v30, v47, v20, -v48
	if (ex) { precise float r0 = F(v47) * F(v20); precise float r1 = r0 + (-F(v48)); v30 = U(r1); }
	// 431: v_sub_f32_e32 v28, v45, v37
	if (ex) { float r0 = esc_fsub(F(v45), F(v37)); v28 = U(r0); }
	m0 = ex && (F(0x00000000u) >= F(v34)); // 432: v_cmp_ge_f32_sdwa s[0:1], 0, v34 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x3f800000u) <= F(v34)); // 433: v_cmp_le_f32_e32 vcc, 1.0, v34
	// 434: v_madak_f32 v35, s3, v26, 0x3e800000
	if (ex) { precise float r0 = F(s3) * F(v26); precise float r1 = r0 + F(0x3e800000u); v35 = U(r1); }
	// 435: v_mac_f32_e32 v30, v21, v43
	if (ex) { precise float r0 = F(v21) * F(v43); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 436: v_max_f32_e32 v4, 0, v28
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v28))); }
	// 437: v_mad_f32 v45, v47, v22, -v49
	if (ex) { precise float r0 = F(v47) * F(v22); precise float r1 = r0 + (-F(v49)); v45 = U(r1); }
	s3 = 0x42c80000u; // 438: s_mov_b32 s3, 0x42c80000
	// 439: v_mul_f32_e32 v35, s78, v35
	if (ex) { float r0 = esc_fmul(F(s78), F(v35)); v35 = U(r0); }
	// 440: v_mac_f32_e32 v30, v19, v42
	if (ex) { precise float r0 = F(v19) * F(v42); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 441: v_mul_f32_e32 v44, s65, v4
	if (ex) { float r0 = esc_fmul(F(s65), F(v4)); v44 = U(r0); }
	// 442: v_mul_f32_sdwa v27, s3, v28 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s3), F(v28)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	m0 = m0 || m106; // 443: s_or_b64 s[0:1], s[0:1], vcc
	// 444: v_max_f32_e32 v35, 0x3c23d70a, v35
	if (ex) { v35 = U(fmax_e(F(0x3c23d70au), F(v35))); }
	// 445: v_mad_f32 v5, v47, v18, -v14
	if (ex) { precise float r0 = F(v47) * F(v18); precise float r1 = r0 + (-F(v14)); v5 = U(r1); }
	// 446: v_mul_f32_e32 v44, 0xbfb8aa3b, v44
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v44)); v44 = U(r0); }
	// 447: v_cndmask_b32_e64 v4, v27, v34, s[0:1]
	if (ex) { v4 = (m0 ? v34 : v27); }
	// 448: v_mac_f32_e32 v45, v23, v43
	if (ex) { precise float r0 = F(v23) * F(v43); precise float r1 = r0 + F(v45); v45 = U(r1); }
	s107 = 0x3f866666u; // 449: s_mov_b32 vcc_hi, 0x3f866666
	// 450: v_mac_f32_e32 v5, v16, v43
	if (ex) { precise float r0 = F(v16) * F(v43); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 451: s_load_dword s2, s[54:55], 0xd8
	s2 = ubo(51);
	// 452: v_mac_f32_e32 v48, v30, v4
	if (ex) { precise float r0 = F(v30) * F(v4); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 453: v_rcp_f32_e32 v30, v35
	if (ex) { v30 = U((1.0 / flush(F(v35)))); }
	// 454: v_exp_f32_e32 v35, v44
	if (ex) { v35 = U(exp2(flush(F(v44)))); }
	// 455: v_mac_f32_e32 v45, v24, v42
	if (ex) { precise float r0 = F(v24) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 456: v_mac_f32_e32 v5, v17, v42
	if (ex) { precise float r0 = F(v17) * F(v42); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 457: v_mul_f32_e32 v41, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v41 = U(r0); }
	// 458: v_mul_f32_sdwa v30, -v28, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v28)), F(v30)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 459: v_sub_f32_sdwa v28, vcc_hi, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s107), F(v35)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 460: v_mac_f32_e32 v49, v45, v4
	if (ex) { precise float r0 = F(v45) * F(v4); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 461: s_load_dword vcc_lo, s[54:55], 0xe0
	s106 = ubo(52);
	// 462: v_mac_f32_e32 v14, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 463: v_mad_f32 v42, -v30, v30, 1.0
	if (ex) { precise float r0 = (-F(v30)) * F(v30); precise float r1 = r0 + F(0x3f800000u); v42 = U(r1); }
	// 465: v_add_f32_sdwa v30, -1.0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s2)); v30 = U(r0); }
	// 466: v_mul_f32_e32 v28, v27, v28
	if (ex) { float r0 = esc_fmul(F(v27), F(v28)); v28 = U(r0); }
	// 467: v_sub_f32_e32 v27, vcc_lo, v40
	if (ex) { float r0 = esc_fsub(F(s106), F(v40)); v27 = U(r0); }
	// 468: v_mac_f32_e32 v41, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 469: v_cndmask_b32_e64 v42, v42, v34, s[0:1]
	if (ex) { v42 = (m0 ? v34 : v42); }
	// 470: v_mad_f32 v45, v4, v11, 0.5
	if (ex) { precise float r0 = F(v4) * F(v11); precise float r1 = r0 + F(0x3f000000u); v45 = U(r1); }
	// 471: v_cndmask_b32_e64 v28, v28, v34, s[0:1]
	if (ex) { v28 = (m0 ? v34 : v28); }
	// 472: v_mad_f32 v46, v4, -v6, v6
	if (ex) { precise float r0 = F(v4) * (-F(v6)); precise float r1 = r0 + F(v6); v46 = U(r1); }
	// 473: v_mac_f32_e32 v41, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 474: v_mul_f32_e32 v42, v42, v26
	if (ex) { float r0 = esc_fmul(F(v42), F(v26)); v42 = U(r0); }
	// 475: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 476: v_add_f32_e32 v15, v28, v36
	if (ex) { float r0 = esc_fadd(F(v28), F(v36)); v15 = U(r0); }
	// 477: v_mov_b32_e32 v26, 0x3f4ccccd
	if (ex) { v26 = 0x3f4ccccdu; }
	// 478: v_rsq_f32_e32 v41, v41
	if (ex) { v41 = U(inversesqrt(flush(F(v41)))); }
	// 479: v_mad_f32 v30, v42, v30, 1.0
	if (ex) { precise float r0 = F(v42) * F(v30); precise float r1 = r0 + F(0x3f800000u); v30 = U(r1); }
	// 480: v_mac_f32_e32 v40, v27, v42
	if (ex) { precise float r0 = F(v27) * F(v42); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 481: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 482: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 483: v_mul_f32_e32 v42, v41, v49
	if (ex) { float r0 = esc_fmul(F(v41), F(v49)); v42 = U(r0); }
	// 484: v_mul_f32_e32 v43, v7, v30
	if (ex) { float r0 = esc_fmul(F(v7), F(v30)); v43 = U(r0); }
	// 485: v_mul_f32_e32 v44, v9, v30
	if (ex) { float r0 = esc_fmul(F(v9), F(v30)); v44 = U(r0); }
	// 486: v_mul_f32_e32 v27, v10, v30
	if (ex) { float r0 = esc_fmul(F(v10), F(v30)); v27 = U(r0); }
	// 487: v_sub_f32_e32 v8, v8, v40
	if (ex) { float r0 = esc_fsub(F(v8), F(v40)); v8 = U(r0); }
	// 488: v_mac_f32_e64 v39, v30, -v7
	if (ex) { precise float r0 = F(v30) * (-F(v7)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 489: v_mac_f32_e64 v50, v30, -v9
	if (ex) { precise float r0 = F(v30) * (-F(v9)); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 490: v_mac_f32_e64 v38, v30, -v10
	if (ex) { precise float r0 = F(v30) * (-F(v10)); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 491: v_mul_f32_e32 v37, v41, v14
	if (ex) { float r0 = esc_fmul(F(v41), F(v14)); v37 = U(r0); }
	// 492: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 493: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 494: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 495: v_mac_f32_e64 v15, -v36, v28
	if (ex) { precise float r0 = (-F(v36)) * F(v28); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 496: v_mac_f32_e32 v43, v39, v28
	if (ex) { precise float r0 = F(v39) * F(v28); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 497: v_mul_f32_e32 v39, v41, v48
	if (ex) { float r0 = esc_fmul(F(v41), F(v48)); v39 = U(r0); }
	// 498: v_mac_f32_e32 v44, v50, v28
	if (ex) { precise float r0 = F(v50) * F(v28); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 499: v_mac_f32_e32 v27, v38, v28
	if (ex) { precise float r0 = F(v38) * F(v28); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 500: v_mad_f32 v28, v4, v8, v40
	if (ex) { precise float r0 = F(v4) * F(v8); precise float r1 = r0 + F(v40); v28 = U(r1); }
	// 501: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	ex = ex && (F(0x3d4ccccdu) < F(v33)); // 502: v_cmpx_lt_f32_e32 0x3d4ccccd, v33
	// 504: s_load_dword vcc_lo, s[54:55], 0x10c
	s106 = ubo(53);
	// 507: image_sample v[7:9], v[12:13], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 510: image_sample v[4:6], v[12:13], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 511: v_mov_b32_e32 v26, vcc_lo
	if (ex) { v26 = s106; }
	// 513: v_mad_f32 v12, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v12 = U(r1); }
	// 514: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 515: v_mul_f32_e32 v33, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v33 = U(r0); }
	// 516: v_mul_f32_e32 v13, v20, v12
	if (ex) { float r0 = esc_fmul(F(v20), F(v12)); v13 = U(r0); }
	// 517: v_mul_f32_e32 v5, v22, v12
	if (ex) { float r0 = esc_fmul(F(v22), F(v12)); v5 = U(r0); }
	// 518: v_mul_f32_e32 v12, v18, v12
	if (ex) { float r0 = esc_fmul(F(v18), F(v12)); v12 = U(r0); }
	// 519: v_mac_f32_e32 v33, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 520: v_sub_f32_e32 v33, 1.0, v33
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v33)); v33 = U(r0); }
	// 521: v_max_f32_e32 v33, 0, v33
	if (ex) { v33 = U(fmax_e(F(0x00000000u), F(v33))); }
	// 522: v_sqrt_f32_e32 v33, v33
	if (ex) { v33 = U(sqrt(flush(F(v33)))); }
	// 523: v_mad_f32 v11, v33, v21, v13
	if (ex) { precise float r0 = F(v33) * F(v21); precise float r1 = r0 + F(v13); v11 = U(r1); }
	// 524: v_mad_f32 v10, v33, v16, v12
	if (ex) { precise float r0 = F(v33) * F(v16); precise float r1 = r0 + F(v12); v10 = U(r1); }
	// 525: v_mac_f32_e32 v5, v23, v33
	if (ex) { precise float r0 = F(v23) * F(v33); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 526: v_mac_f32_e64 v11, -v4, v19
	if (ex) { precise float r0 = (-F(v4)) * F(v19); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 527: v_mac_f32_e64 v10, -v4, v17
	if (ex) { precise float r0 = (-F(v4)) * F(v17); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 528: v_mac_f32_e64 v5, v24, -v4
	if (ex) { precise float r0 = F(v24) * (-F(v4)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	ex = m28; // 529: s_mov_b64 exec, s[28:29]
	// 530: s_load_dword vcc_lo, s[54:55], 0x50
	s106 = ubo(54);
	// 531: v_sub_f32_e32 v13, v11, v39
	if (ex) { float r0 = esc_fsub(F(v11), F(v39)); v13 = U(r0); }
	// 532: v_sub_f32_e32 v36, v5, v42
	if (ex) { float r0 = esc_fsub(F(v5), F(v42)); v36 = U(r0); }
	// 533: v_sub_f32_e32 v38, v10, v37
	if (ex) { float r0 = esc_fsub(F(v10), F(v37)); v38 = U(r0); }
	// 534: v_interp_p1_f32_e32 v34, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 536: v_mul_f32_e32 v5, vcc_lo, v53
	if (ex) { float r0 = esc_fmul(F(s106), F(v53)); v5 = U(r0); }
	// 537: v_mac_f32_e32 v39, v13, v29
	if (ex) { precise float r0 = F(v13) * F(v29); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 538: v_mac_f32_e32 v42, v36, v29
	if (ex) { precise float r0 = F(v36) * F(v29); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 539: v_mac_f32_e32 v37, v38, v29
	if (ex) { precise float r0 = F(v38) * F(v29); precise float r1 = r0 + F(v37); v37 = U(r1); }
	if (ex) v34 = iattr(0, 0); // 540: v_interp_p2_f32_e32 v34, v1, attr0.x
	// 541: v_mul_f32_e32 v12, vcc_lo, v32
	if (ex) { float r0 = esc_fmul(F(s106), F(v32)); v12 = U(r0); }
	// 542: v_mul_f32_e32 v4, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v4 = U(r0); }
	// 543: v_interp_p1_f32_e32 v33, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 544: v_interp_p1_f32_e32 v35, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 545: v_sub_f32_e32 v0, v7, v43
	if (ex) { float r0 = esc_fsub(F(v7), F(v43)); v0 = U(r0); }
	// 546: v_sub_f32_e32 v31, v8, v44
	if (ex) { float r0 = esc_fsub(F(v8), F(v44)); v31 = U(r0); }
	// 547: v_mac_f32_e32 v4, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v4); v4 = U(r1); }
	if (ex) v33 = iattr(0, 2); // 548: v_interp_p2_f32_e32 v33, v1, attr0.z
	if (ex) v35 = iattr(0, 1); // 549: v_interp_p2_f32_e32 v35, v1, attr0.y
	// 550: v_sub_f32_e32 v7, v9, v27
	if (ex) { float r0 = esc_fsub(F(v9), F(v27)); v7 = U(r0); }
	// 551: v_sub_f32_e32 v8, 0.5, v45
	if (ex) { float r0 = esc_fsub(F(0x3f000000u), F(v45)); v8 = U(r0); }
	// 552: v_mac_f32_e32 v4, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 553: v_rcp_f32_e32 v33, v33
	if (ex) { v33 = U((1.0 / flush(F(v33)))); }
	// 554: v_sub_f32_e32 v6, v6, v46
	if (ex) { float r0 = esc_fsub(F(v6), F(v46)); v6 = U(r0); }
	// 555: v_sub_f32_e32 v26, v26, v28
	if (ex) { float r0 = esc_fsub(F(v26), F(v28)); v26 = U(r0); }
	// 556: v_add_f32_e32 v36, v29, v15
	if (ex) { float r0 = esc_fadd(F(v29), F(v15)); v36 = U(r0); }
	// 557: s_load_dwordx2 vcc, s[52:53], 0x2a8
	s106 = ubo(55);
	s107 = ubo(56);
	// 558: v_mul_f32_e32 v1, v33, v35
	if (ex) { float r0 = esc_fmul(F(v33), F(v35)); v1 = U(r0); }
	// 559: v_mul_f32_e32 v35, v33, v34
	if (ex) { float r0 = esc_fmul(F(v33), F(v34)); v35 = U(r0); }
	// 560: v_rsq_f32_e32 v34, v4
	if (ex) { v34 = U(inversesqrt(flush(F(v4)))); }
	// 561: v_mac_f32_e32 v43, v0, v29
	if (ex) { precise float r0 = F(v0) * F(v29); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 562: v_mac_f32_e32 v44, v31, v29
	if (ex) { precise float r0 = F(v31) * F(v29); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 563: v_mad_f32 v33, -0.5, v1, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v33 = U(r1); }
	// 564: v_mad_f32 v1, 0.5, v35, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v35); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 565: v_mul_f32_e32 v4, v34, v39
	if (ex) { float r0 = esc_fmul(F(v34), F(v39)); v4 = U(r0); }
	// 566: v_mul_f32_e32 v30, v34, v42
	if (ex) { float r0 = esc_fmul(F(v34), F(v42)); v30 = U(r0); }
	// 567: v_mul_f32_e32 v32, v34, v37
	if (ex) { float r0 = esc_fmul(F(v34), F(v37)); v32 = U(r0); }
	// 569: v_mad_f32 v33, v3, vcc_hi, -v33
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v33)); v33 = U(r1); }
	// 570: v_mad_f32 v1, vcc_lo, v2, -v1
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 571: v_mac_f32_e32 v4, v5, v20
	if (ex) { precise float r0 = F(v5) * F(v20); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 572: v_mac_f32_e32 v30, v5, v22
	if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 573: v_mad_f32 v0, v18, v5, v32
	if (ex) { precise float r0 = F(v18) * F(v5); precise float r1 = r0 + F(v32); v0 = U(r1); }
	// 574: v_mac_f32_e32 v27, v7, v29
	if (ex) { precise float r0 = F(v7) * F(v29); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 575: v_mac_f32_e32 v45, v8, v29
	if (ex) { precise float r0 = F(v8) * F(v29); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 576: v_mac_f32_e32 v4, v12, v19
	if (ex) { precise float r0 = F(v12) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 577: v_mac_f32_e32 v30, v12, v24
	if (ex) { precise float r0 = F(v12) * F(v24); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 578: v_mac_f32_e32 v0, v12, v17
	if (ex) { precise float r0 = F(v12) * F(v17); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 579: v_mac_f32_e32 v46, v6, v29
	if (ex) { precise float r0 = F(v6) * F(v29); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 580: v_mac_f32_e32 v28, v26, v29
	if (ex) { precise float r0 = F(v26) * F(v29); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 581: v_mul_f32_e32 v2, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v2 = U(r0); }
	// 582: v_mac_f32_e64 v36, v29, -v15
	if (ex) { precise float r0 = F(v29) * (-F(v15)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 583: v_mac_f32_e32 v2, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 584: v_mac_f32_e32 v2, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 585: v_rsq_f32_e32 v9, v2
	if (ex) { v9 = U(inversesqrt(flush(F(v2)))); }
	// 586: v_mul_f32_e32 v11, v9, v4
	if (ex) { float r0 = esc_fmul(F(v9), F(v4)); v11 = U(r0); }
	// 587: v_mul_f32_e32 v10, v9, v30
	if (ex) { float r0 = esc_fmul(F(v9), F(v30)); v10 = U(r0); }
	// 588: v_mul_f32_e32 v9, v9, v0
	if (ex) { float r0 = esc_fmul(F(v9), F(v0)); v9 = U(r0); }
	// 589: v_mul_f32_e32 v12, v20, v11
	if (ex) { float r0 = esc_fmul(F(v20), F(v11)); v12 = U(r0); }
	// 590: v_mul_f32_e32 v13, v21, v11
	if (ex) { float r0 = esc_fmul(F(v21), F(v11)); v13 = U(r0); }
	// 591: v_mul_f32_e32 v0, v19, v11
	if (ex) { float r0 = esc_fmul(F(v19), F(v11)); v0 = U(r0); }
	// 592: v_mad_f32 v2, v22, v10, v12
	if (ex) { precise float r0 = F(v22) * F(v10); precise float r1 = r0 + F(v12); v2 = U(r1); }
	// 593: v_mad_f32 v3, v23, v10, v13
	if (ex) { precise float r0 = F(v23) * F(v10); precise float r1 = r0 + F(v13); v3 = U(r1); }
	// 594: v_mac_f32_e32 v0, v10, v24
	if (ex) { precise float r0 = F(v10) * F(v24); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 595: v_mac_f32_e32 v2, v9, v18
	if (ex) { precise float r0 = F(v9) * F(v18); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 596: v_mac_f32_e32 v3, v9, v16
	if (ex) { precise float r0 = F(v9) * F(v16); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 597: v_mac_f32_e32 v0, v9, v17
	if (ex) { precise float r0 = F(v9) * F(v17); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 598: v_mul_f32_e32 v12, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v12 = U(r0); }
	// 599: v_mac_f32_e32 v12, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 600: v_mac_f32_e32 v12, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 601: v_rsq_f32_e32 v14, v12
	if (ex) { v14 = U(inversesqrt(flush(F(v12)))); }
	// 602: v_mul_f32_e32 v12, v14, v2
	if (ex) { float r0 = esc_fmul(F(v14), F(v2)); v12 = U(r0); }
	// 603: v_mul_f32_e32 v13, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v13 = U(r0); }
	// 604: v_mul_f32_e32 v11, v14, v3
	if (ex) { float r0 = esc_fmul(F(v14), F(v3)); v11 = U(r0); }
	// 605: v_mad_f32 v2, |v14|, |v3|, |v12|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v3)); precise float r1 = r0 + abs(F(v12)); v2 = U(r1); }
	// 606: v_mac_f32_e64 v2, |v0|, |v14|
	if (ex) { precise float r0 = abs(F(v0)) * abs(F(v14)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 607: v_rcp_f32_e32 v9, v2
	if (ex) { v9 = U((1.0 / flush(F(v2)))); }
	// 608: v_mul_f32_e32 v10, v9, v13
	if (ex) { float r0 = esc_fmul(F(v9), F(v13)); v10 = U(r0); }
	// 609: v_mul_f32_e32 v12, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v12 = U(r0); }
	// 610: v_mul_f32_e32 v11, v9, v11
	if (ex) { float r0 = esc_fmul(F(v9), F(v11)); v11 = U(r0); }
	// 611: v_mov_b32_e32 v9, v12
	if (ex) { v9 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 612: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 614: v_cmp_le_f32_e32 vcc, 0, v12
	// 615: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 616: v_add_f32_sdwa v10, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v10 = U(r0); }
	// 617: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 618: v_cmp_le_f32_e32 vcc, 0, v11
	// 619: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	ex = m28; // 620: s_mov_b64 exec, s[28:29]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 621: s_bfm_b32 vcc_lo, 4, 20
	// 622: v_max_f32_sdwa v10, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v10 = U(cl); }
	// 623: v_fma_f32 v11, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 624: v_log_f32_sdwa v7, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v27))))); }
	// 625: v_max_f32_sdwa v8, 0, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v45)), 0.0, 1.0); v8 = U(cl); }
	// 626: v_log_f32_sdwa v5, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v44))))); }
	// 627: v_mad_f32 v10, 0x41700000, v10, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 628: v_mad_f32 v13, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 629: v_mul_f32_e32 v11, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v11 = U(r0); }
	// 630: v_add_f32_sdwa v7, |v18|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v16))); v7 = U(r0); }
	// 631: v_mad_f32 v8, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 632: v_cvt_u32_f32_e32 v12, v10
	if (ex) { v12 = cvt_u32(F(v10)); }
	// 633: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 634: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 635: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 636: v_mul_f32_e32 v6, 0x437f0000, v36
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v36)); v6 = U(r0); }
	// 637: v_lshl_or_b32 v13, v12, 4, 1
	if (ex) { v13 = ((v12 << (0x00000004u & 31u)) | 0x00000001u); }
	// 638: v_mul_f32_e32 v12, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v12 = U(r0); }
	// 639: v_log_f32_sdwa v4, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v43))))); }
	// 640: v_add_f32_sdwa v7, v7, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v17))); v7 = U(r0); }
	// 641: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 642: v_and_b32_e32 v13, 0xff0000f1, v13
	if (ex) { v13 = (0xff0000f1u & v13); }
	// 643: v_and_b32_e32 v10, 0xfff, v10
	if (ex) { v10 = (0x00000fffu & v10); }
	// 644: v_mad_f32 v9, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 645: v_mul_f32_e32 v5, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v5 = U(r0); }
	// 646: v_cvt_pk_u8_f32 v6, v6, 3, 0
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 647: v_exp_f32_e32 v11, v12
	if (ex) { v11 = U(exp2(flush(F(v12)))); }
	// 648: v_mul_f32_e32 v12, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v12 = U(r0); }
	// 649: v_rcp_f32_e32 v4, v7
	if (ex) { v4 = U((1.0 / flush(F(v7)))); }
	// 650: v_lshl_or_b32 v7, v8, 12, v13
	if (ex) { v7 = ((v8 << (0x0000000cu & 31u)) | v13); }
	// 651: v_max_f32_sdwa v3, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v3 = U(cl); }
	// 652: v_lshlrev_b32_e32 v8, 12, v10
	if (ex) { v8 = (v10 << (0x0000000cu & 31u)); }
	// 653: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 654: v_max_f32_sdwa v10, 0, v28 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v28)), 0.0, 1.0); v10 = U(cl); }
	// 655: v_cvt_pk_u8_f32 v5, v5, 2, v6
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v6); }
	// 656: v_mul_f32_e32 v6, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v6 = U(r0); }
	// 657: v_exp_f32_e32 v11, v12
	if (ex) { v11 = U(exp2(flush(F(v12)))); }
	// 658: v_mul_f32_e32 v2, v4, v17
	if (ex) { float r0 = esc_fmul(F(v4), F(v17)); v2 = U(r0); }
	// 659: v_and_or_b32 v7, 0xff00f0f1, v7, vcc_lo
	if (ex) { v7 = ((0xff00f0f1u & v7) | s106); }
	// 660: v_mul_f32_e32 v3, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v3 = U(r0); }
	// 661: v_and_or_b32 v8, 0xfff, v9, v8
	if (ex) { v8 = ((0x00000fffu & v9) | v8); }
	// 662: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 663: v_cvt_pk_u8_f32 v10, v6, 1, v5
	if (ex) { v10 = cvt_pk_u8(F(v6), 0x00000001u, v5); }
	// 664: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 665: v_mul_f32_e32 v6, v4, v18
	if (ex) { float r0 = esc_fmul(F(v4), F(v18)); v6 = U(r0); }
	// 666: v_cvt_pk_u8_f32 v3, v3, 3, v7
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000003u, v7); }
	// 667: v_cvt_pk_u8_f32 v5, v9, 3, v8
	if (ex) { v5 = cvt_pk_u8(F(v9), 0x00000003u, v8); }
	// 668: v_mul_f32_e32 v7, v4, v16
	if (ex) { float r0 = esc_fmul(F(v4), F(v16)); v7 = U(r0); }
	// 669: v_cvt_pk_u8_f32 v4, v11, 0, v10
	if (ex) { v4 = cvt_pk_u8(F(v11), 0x00000000u, v10); }
	// 670: v_mov_b32_e32 v8, v6
	if (ex) { v8 = v6; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 671: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v6)); // 673: v_cmp_le_f32_e32 vcc, 0, v6
	// 674: v_add_f32_sdwa v2, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v2 = U(r0); }
	// 675: v_cndmask_b32_sdwa v8, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 676: v_cmp_le_f32_e32 vcc, 0, v7
	// 677: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 678: v_cndmask_b32_sdwa v7, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v2))) : v2); }
	ex = m28; // 679: s_mov_b64 exec, s[28:29]
	// 680: v_fma_f32 v2, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 681: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 682: v_cvt_pkrtz_f16_f32_e32 v0, v1, v33
	if (ex) { v0 = pkrtz(F(v1), F(v33)); }
	// 683: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 684: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 685: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 686: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 687: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 688: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m56; // 689: s_mov_b64 exec, s[56:57]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 690: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 691: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 692: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 693: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 694: exp mrt4 v0, v0, off, off done compr
}
