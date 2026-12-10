// GENERADO por tools/rn/escena/gen.py desde 16aa67b3f6be2168 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 5: s_load_dwordx2 s[58:59], s[56:57], 0xd8
	s58 = ubo(0);
	s59 = ubo(1);
	// 6: s_load_dword s64, s[56:57], 0xe0
	s64 = ubo(2);
	// 7: s_load_dwordx2 s[2:3], s[56:57], 0x30
	s2 = ubo(3);
	s3 = ubo(4);
	// 8: s_load_dwordx4 s[48:51], s[56:57], 0x20
	s48 = ubo(5);
	s49 = ubo(6);
	s50 = ubo(7);
	s51 = ubo(8);
	// 9: s_load_dwordx4 s[12:15], s[56:57], 0xc8
	s12 = ubo(9);
	s13 = ubo(10);
	s14 = ubo(11);
	s15 = ubo(12);
	// 17: s_load_dword vcc_lo, s[56:57], 0x60
	s106 = ubo(13);
	// 18: s_load_dword vcc_hi, s[56:57], 0x90
	s107 = ubo(14);
	// 20: s_load_dwordx2 s[0:1], s[44:45], null
	s0 = ubo(15);
	s1 = ubo(16);
	// 21: s_load_dwordx2 s[60:61], s[56:57], 0x58
	s60 = ubo(17);
	s61 = ubo(18);
	// 22: s_load_dwordx2 s[62:63], s[56:57], 0x88
	s62 = ubo(19);
	s63 = ubo(20);
	// 23: s_load_dword s66, s[56:57], 0x14
	s66 = ubo(21);
	s65 = 0x3f733333u; // 24: s_mov_b32 s65, 0x3f733333
	m54 = ex; // 25: s_mov_b64 s[54:55], exec
	ex = esc_exec_vivo(); // 26: s_wqm_b64 exec, exec
	if (ex) v5 = imov(4, 2, 2); // 28: v_interp_mov_f32_e32 v5, p0, attr4.z
	if (ex) v11 = imov(4, 2, 0); // 29: v_interp_mov_f32_e32 v11, p10, attr4.z
	if (ex) v9 = imov(4, 2, 1); // 30: v_interp_mov_f32_e32 v9, p20, attr4.z
	// 31: v_sub_f32_sdwa v6, s64, s59 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s64), F(s59)); v6 = U(r0); }
	// 32: v_interp_p1_f32_e32 v7, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 33: v_cvt_f32_u32_sdwa v8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v8 = U(float(((v5 >> 0u) & 0xffffu))); }
	// 34: v_cvt_f32_u32_sdwa v5, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v5 = U(float(((v5 >> 16u) & 0xffffu))); }
	// 35: v_cvt_f32_u32_sdwa v12, v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v12 = U(float(((v11 >> 0u) & 0xffffu))); }
	// 36: v_cvt_f32_u32_sdwa v14, v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v14 = U(float(((v11 >> 16u) & 0xffffu))); }
	// 37: v_cvt_f32_u32_sdwa v11, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v11 = U(float(((v9 >> 0u) & 0xffffu))); }
	// 38: v_mul_f32_e32 v16, 0x37800080, v8
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v8)); v16 = U(r0); }
	// 39: v_mul_f32_e32 v5, 0x37800080, v5
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v5)); v5 = U(r0); }
	// 40: v_interp_p1_f32_e32 v8, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	if (ex) v7 = iattr(0, 1); // 41: v_interp_p2_f32_e32 v7, v1, attr0.y
	if (ex) v19 = imov(4, 3, 2); // 42: v_interp_mov_f32_e32 v19, p0, attr4.w
	if (ex) v15 = imov(4, 3, 0); // 43: v_interp_mov_f32_e32 v15, p10, attr4.w
	// 44: v_mad_f32 v13, 0x37800080, v12, -v16
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v16)); v13 = U(r1); }
	// 45: v_cvt_f32_u32_sdwa v12, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v12 = U(float(((v9 >> 16u) & 0xffffu))); }
	// 46: v_mad_f32 v9, 0x37800080, v11, -v16
	if (ex) { precise float r0 = F(0x37800080u) * F(v11); precise float r1 = r0 + (-F(v16)); v9 = U(r1); }
	if (ex) v8 = iattr(0, 0); // 47: v_interp_p2_f32_e32 v8, v1, attr0.x
	// 48: v_mad_f32 v20, 0.5, v6, s59
	if (ex) { precise float r0 = F(0x3f000000u) * F(v6); precise float r1 = r0 + F(s59); v20 = U(r1); }
	// 49: v_mad_f32 v6, 0x37800080, v14, -v5
	if (ex) { precise float r0 = F(0x37800080u) * F(v14); precise float r1 = r0 + (-F(v5)); v6 = U(r1); }
	// 50: v_mad_f32 v12, 0x37800080, v12, -v5
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v5)); v12 = U(r1); }
	if (ex) v18 = imov(2, 1, 2); // 51: v_interp_mov_f32_e32 v18, p0, attr2.y
	if (ex) v11 = imov(2, 1, 0); // 52: v_interp_mov_f32_e32 v11, p10, attr2.y
	// 53: v_mad_f32 v22, s2, v8, s50
	if (ex) { precise float r0 = F(s2) * F(v8); precise float r1 = r0 + F(s50); v22 = U(r1); }
	// 54: v_mac_f32_e32 v5, v6, v0
	if (ex) { precise float r0 = F(v6) * F(v0); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 55: v_mad_f32 v23, s3, v7, s51
	if (ex) { precise float r0 = F(s3) * F(v7); precise float r1 = r0 + F(s51); v23 = U(r1); }
	// 56: v_cvt_f32_u32_sdwa v25, v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v25 = U(float(((v15 >> 0u) & 0xffffu))); }
	// 57: v_cvt_f32_u32_sdwa v15, v19 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v15 = U(float(((v19 >> 0u) & 0xffffu))); }
	if (ex) v17 = imov(4, 0, 1); // 58: v_interp_mov_f32_e32 v17, p20, attr4.x
	// 59: v_mac_f32_e32 v5, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 61: image_sample v6, v[22:23], s[4:11], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v22), F(v23))); if (ex) { v6 = U(r[2]); } }
	// 62: v_mac_f32_e32 v16, v13, v0
	if (ex) { precise float r0 = F(v13) * F(v0); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 63: v_mul_f32_e32 v26, 0x37800080, v15
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v15)); v26 = U(r0); }
	if (ex) v13 = imov(4, 3, 1); // 64: v_interp_mov_f32_e32 v13, p20, attr4.w
	// 65: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 66: v_mad_f32 v36, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 67: v_mac_f32_e32 v16, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 68: v_sub_f32_sdwa v9, s3, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s3), F(s2)); v9 = U(r0); }
	// 69: v_mad_f32 v25, 0x37800080, v25, -v26
	if (ex) { precise float r0 = F(0x37800080u) * F(v25); precise float r1 = r0 + (-F(v26)); v25 = U(r1); }
	// 70: v_cvt_f32_u32_sdwa v21, v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v21 = U(float(((v13 >> 0u) & 0xffffu))); }
	// 71: v_fma_mix_f32 v13, 1.0, v11, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v18))); v13 = U(r0); }
	// 72: v_fma_mix_f32 v11, 1.0, v11, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v18 >> 16u)))); v11 = U(r0); }
	// 73: v_mad_f32 v5, 0.5, v9, s2
	if (ex) { precise float r0 = F(0x3f000000u) * F(v9); precise float r1 = r0 + F(s2); v5 = U(r1); }
	// 74: v_mad_f32 v9, s0, v4, s1
	if (ex) { precise float r0 = F(s0) * F(v4); precise float r1 = r0 + F(s1); v9 = U(r1); }
	// 75: v_mad_f32 v38, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 76: v_fma_mix_f32 v28, v0, v13, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v18)); v28 = U(r0); }
	// 77: v_fma_mix_f32 v22, v0, v11, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v18 >> 16u))); v22 = U(r0); }
	// 78: v_rcp_f32_e32 v4, v5
	if (ex) { v4 = U((1.0 / flush(F(v5)))); }
	// 79: v_mad_f32 v5, s64, v7, s15
	if (ex) { precise float r0 = F(s64) * F(v7); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 80: image_sample v11, [v8, v7], s[24:31], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v8), F(v7))); if (ex) { v11 = U(r[2]); } }
	// 81: v_sub_f32_sdwa v24, 1.0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 82: image_sample v9, [v8, v7], s[32:39], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v8), F(v7))); if (ex) { v9 = U(r[2]); } }
	// 83: v_mul_f32_e32 v4, s49, v4
	if (ex) { float r0 = esc_fmul(F(s49), F(v4)); v4 = U(r0); }
	if (ex) v13 = imov(4, 1, 1); // 84: v_interp_mov_f32_e32 v13, p20, attr4.y
	// 85: v_rcp_f32_e32 v35, vcc_hi
	if (ex) { v35 = U((1.0 / flush(F(s107)))); }
	// 86: s_load_dwordx2 vcc, s[52:53], 0x2d0
	s106 = ubo(22);
	s107 = ubo(23);
	// 87: v_mul_f32_e32 v12, s61, v24
	if (ex) { float r0 = esc_fmul(F(s61), F(v24)); v12 = U(r0); }
	// 88: v_mul_f32_e32 v16, v4, v24
	if (ex) { float r0 = esc_fmul(F(v4), F(v24)); v16 = U(r0); }
	// 89: v_mad_f32 v4, s59, v8, s14
	if (ex) { precise float r0 = F(s59) * F(v8); precise float r1 = r0 + F(s14); v4 = U(r1); }
	// 90: v_mul_f32_e32 v14, s63, v24
	if (ex) { float r0 = esc_fmul(F(s63), F(v24)); v14 = U(r0); }
	// 91: v_rcp_f32_e32 v34, s58
	if (ex) { v34 = U((1.0 / flush(F(s58)))); }
	// 92: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 93: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 94: image_sample v4, v[4:5], s[16:23], s[40:43] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[2]); } }
	// 95: v_rcp_f32_e32 v5, v20
	if (ex) { v5 = U((1.0 / flush(F(v20)))); }
	if (ex) v20 = imov(2, 1, 1); // 96: v_interp_mov_f32_e32 v20, p20, attr2.y
	// 97: v_mov_b32_e32 v33, 1.0
	if (ex) { v33 = 0x3f800000u; }
	// 98: v_mul_f32_e32 v19, s13, v5
	if (ex) { float r0 = esc_fmul(F(s13), F(v5)); v19 = U(r0); }
	// 99: v_mul_f32_e32 v15, v19, v24
	if (ex) { float r0 = esc_fmul(F(v19), F(v24)); v15 = U(r0); }
	// 100: v_mad_f32 v19, 0x37800080, v21, -v26
	if (ex) { precise float r0 = F(0x37800080u) * F(v21); precise float r1 = r0 + (-F(v26)); v19 = U(r1); }
	if (ex) v24 = imov(2, 2, 2); // 101: v_interp_mov_f32_e32 v24, p0, attr2.z
	// 102: v_mac_f32_e32 v26, v25, v0
	if (ex) { precise float r0 = F(v25) * F(v0); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 103: v_fma_mix_f32 v21, 1.0, v20, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v18))); v21 = U(r0); }
	// 104: v_fma_mix_f32 v20, 1.0, v20, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v18 >> 16u)))); v20 = U(r0); }
	if (ex) v18 = imov(2, 2, 0); // 105: v_interp_mov_f32_e32 v18, p10, attr2.z
	if (ex) v25 = imov(4, 0, 2); // 106: v_interp_mov_f32_e32 v25, p0, attr4.x
	// 107: v_mad_f32 v27, v1, v19, v26
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v26); v27 = U(r1); }
	if (ex) v26 = imov(2, 2, 1); // 108: v_interp_mov_f32_e32 v26, p20, attr2.z
	// 109: v_mac_f32_e32 v28, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 110: v_mac_f32_e32 v22, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 111: v_fma_mix_f32 v20, 1.0, v18, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v24))); v20 = U(r0); }
	if (ex) v21 = imov(4, 1, 2); // 112: v_interp_mov_f32_e32 v21, p0, attr4.y
	// 113: v_fma_mix_f32 v30, 1.0, v26, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v24 >> 16u)))); v30 = U(r0); }
	// 115: v_add_f32_e32 v19, vcc_lo, v28
	if (ex) { float r0 = esc_fadd(F(s106), F(v28)); v19 = U(r0); }
	// 116: v_add_f32_e32 v23, vcc_hi, v22
	if (ex) { float r0 = esc_fadd(F(s107), F(v22)); v23 = U(r0); }
	// 117: v_fma_mix_f32 v40, v0, v20, v24 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v24)); v40 = U(r0); }
	if (ex) v22 = imov(4, 0, 0); // 118: v_interp_mov_f32_e32 v22, p10, attr4.x
	// 119: v_fma_mix_f32 v20, 1.0, v18, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v24 >> 16u)))); v20 = U(r0); }
	// 120: v_sub_f32_e32 v19, vcc_lo, v19
	if (ex) { float r0 = esc_fsub(F(s106), F(v19)); v19 = U(r0); }
	// 121: s_load_dword vcc_lo, s[52:53], 0x2d8
	s106 = ubo(24);
	// 122: v_sub_f32_e32 v18, vcc_hi, v23
	if (ex) { float r0 = esc_fsub(F(s107), F(v23)); v18 = U(r0); }
	// 123: v_fma_mix_f32 v28, 1.0, v22, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v25))); v28 = U(r0); }
	// 124: v_fma_mix_f32 v31, 1.0, v22, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v25 >> 16u)))); v31 = U(r0); }
	// 125: v_fma_mix_f32 v23, 1.0, v13, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v21))); v23 = U(r0); }
	// 126: v_fma_mix_f32 v29, v0, v20, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v24 >> 16u))); v29 = U(r0); }
	// 127: v_mul_f32_e32 v41, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v41 = U(r0); }
	// 128: v_fma_mix_f32 v28, v0, v28, v25 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v25)); v28 = U(r0); }
	// 130: v_sub_f32_e32 v5, v6, v38
	if (ex) { float r0 = esc_fsub(F(v6), F(v38)); v5 = U(r0); }
	// 131: v_subrev_f32_e32 v20, s48, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s48)); v20 = U(r0); }
	// 133: v_subrev_f32_e32 v42, s62, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s62)); v42 = U(r0); }
	// 134: v_mac_f32_e32 v41, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 135: v_mad_f32 v22, v1, v30, v29
	if (ex) { precise float r0 = F(v1) * F(v30); precise float r1 = r0 + F(v29); v22 = U(r1); }
	if (ex) v30 = imov(2, 3, 2); // 136: v_interp_mov_f32_e32 v30, p0, attr2.w
	// 137: v_fma_mix_f32 v29, v0, v31, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32((v25 >> 16u))); v29 = U(r0); }
	// 138: v_mad_f32 v5, -v37, v5, 1.0 clamp
	if (ex) { precise float r0 = (-F(v37)) * F(v5); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v5 = U(cl); }
	// 139: v_mul_f32_sdwa v16, v16, v20 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v16), F(v20)); float om = esc_fmul(r0, 2.0); v16 = U(om); }
	// 140: v_mad_f32 v39, 2.0, v27, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v27); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 141: v_fma_mix_f32 v27, 1.0, v26, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v24))); v27 = U(r0); }
	if (ex) v26 = imov(4, 1, 0); // 142: v_interp_mov_f32_e32 v26, p10, attr4.y
	// 143: v_fma_mix_f32 v24, 1.0, v17, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v25))); v24 = U(r0); }
	// 144: v_fma_mix_f32 v13, 1.0, v13, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v21 >> 16u)))); v13 = U(r0); }
	// 145: v_mac_f32_e32 v40, v27, v1
	if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 146: v_fma_mix_f32 v27, 1.0, v17, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v25 >> 16u)))); v27 = U(r0); }
	// 147: v_fma_mix_f32 v31, 1.0, v26, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v21 >> 16u)))); v31 = U(r0); }
	// 148: v_mad_f32 v25, v1, v24, v28
	if (ex) { precise float r0 = F(v1) * F(v24); precise float r1 = r0 + F(v28); v25 = U(r1); }
	if (ex) v24 = imov(2, 3, 1); // 149: v_interp_mov_f32_e32 v24, p20, attr2.w
	// 151: v_add_f32_e32 v17, vcc_lo, v40
	if (ex) { float r0 = esc_fadd(F(s106), F(v40)); v17 = U(r0); }
	// 152: v_fma_mix_f32 v40, 1.0, v26, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v21))); v40 = U(r0); }
	if (ex) v26 = imov(2, 3, 0); // 153: v_interp_mov_f32_e32 v26, p10, attr2.w
	// 154: v_mad_f32 v27, v1, v27, v29
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v29); v27 = U(r1); }
	// 155: v_fma_mix_f32 v29, 1.0, v24, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v30))); v29 = U(r0); }
	// 156: v_sub_f32_e32 v17, vcc_lo, v17
	if (ex) { float r0 = esc_fsub(F(s106), F(v17)); v17 = U(r0); }
	// 157: v_fma_mix_f32 v28, v0, v40, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32(v21)); v28 = U(r0); }
	// 159: v_subrev_f32_e32 v40, s12, v4
	if (ex) { float r0 = esc_fsub(F(v4), F(s12)); v40 = U(r0); }
	// 160: v_fma_mix_f32 v31, v0, v31, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32((v21 >> 16u))); v31 = U(r0); }
	// 161: v_fma_mix_f32 v21, 1.0, v24, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v30 >> 16u)))); v21 = U(r0); }
	// 162: v_mac_f32_e32 v41, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 163: v_mac_f32_e32 v28, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 164: v_fma_mix_f32 v23, 1.0, v26, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v30))); v23 = U(r0); }
	// 165: v_mul_f32_e32 v43, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v43 = U(r0); }
	// 166: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 167: v_rsq_f32_e32 v41, v41
	if (ex) { v41 = U(inversesqrt(flush(F(v41)))); }
	// 168: v_fma_mix_f32 v23, v0, v23, v30 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v30)); v23 = U(r0); }
	// 169: v_mul_f32_e32 v20, v41, v19
	if (ex) { float r0 = esc_fmul(F(v41), F(v19)); v20 = U(r0); }
	// 170: v_mul_f32_e32 v19, v41, v18
	if (ex) { float r0 = esc_fmul(F(v41), F(v18)); v19 = U(r0); }
	// 171: v_mac_f32_e32 v23, v29, v1
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 172: v_mul_f32_e32 v18, v14, v42
	if (ex) { float r0 = esc_fmul(F(v14), F(v42)); v18 = U(r0); }
	// 173: v_mul_f32_e32 v17, v41, v17
	if (ex) { float r0 = esc_fmul(F(v41), F(v17)); v17 = U(r0); }
	// 174: v_mul_f32_e32 v41, v25, v20
	if (ex) { float r0 = esc_fmul(F(v25), F(v20)); v41 = U(r0); }
	// 175: v_mul_f32_e32 v14, v15, v40
	if (ex) { float r0 = esc_fmul(F(v15), F(v40)); v14 = U(r0); }
	// 176: v_fma_mix_f32 v40, 1.0, v26, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v30 >> 16u)))); v40 = U(r0); }
	// 177: v_mul_f32_e32 v29, v23, v28
	if (ex) { float r0 = esc_fmul(F(v23), F(v28)); v29 = U(r0); }
	// 178: v_mac_f32_e64 v43, -v23, v25
	if (ex) { precise float r0 = (-F(v23)) * F(v25); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 179: v_mac_f32_e32 v41, v19, v27
	if (ex) { precise float r0 = F(v19) * F(v27); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 180: v_mul_f32_e32 v15, v22, v20
	if (ex) { float r0 = esc_fmul(F(v22), F(v20)); v15 = U(r0); }
	// 181: v_fma_mix_f32 v24, v0, v40, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v30 >> 16u))); v24 = U(r0); }
	if (ex) v30 = imov(3, 0, 2); // 182: v_interp_mov_f32_e32 v30, p0, attr3.x
	// 183: v_sub_f32_e32 v40, v11, v6
	if (ex) { float r0 = esc_fsub(F(v11), F(v6)); v40 = U(r0); }
	// 184: v_subrev_f32_e32 v11, s60, v11
	if (ex) { float r0 = esc_fsub(F(v11), F(s60)); v11 = U(r0); }
	// 185: v_mac_f32_e32 v15, v19, v23
	if (ex) { precise float r0 = F(v19) * F(v23); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 186: v_mac_f32_e32 v24, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 187: v_cvt_f32_i32_e32 v21, v30
	if (ex) { v21 = U(float(int(v30))); }
	// 188: v_mac_f32_e32 v6, v40, v5
	if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 189: v_mul_f32_e32 v42, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v42 = U(r0); }
	// 190: v_mad_f32 v26, v1, v13, v31
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v31); v26 = U(r1); }
	// 191: v_mul_f32_e32 v31, v24, v25
	if (ex) { float r0 = esc_fmul(F(v24), F(v25)); v31 = U(r0); }
	// 192: v_mac_f32_e64 v29, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 193: v_sub_f32_e32 v12, v6, v39
	if (ex) { float r0 = esc_fsub(F(v6), F(v39)); v12 = U(r0); }
	// 194: v_mad_f32 v13, v28, v17, v41
	if (ex) { precise float r0 = F(v28) * F(v17); precise float r1 = r0 + F(v41); v13 = U(r1); }
	// 195: v_mul_f32_e32 v30, v21, v43
	if (ex) { float r0 = esc_fmul(F(v21), F(v43)); v30 = U(r0); }
	// 196: v_mac_f32_e64 v31, -v22, v28
	if (ex) { precise float r0 = (-F(v22)) * F(v28); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 197: v_mul_f32_e32 v29, v21, v29
	if (ex) { float r0 = esc_fmul(F(v21), F(v29)); v29 = U(r0); }
	// 198: v_mac_f32_e32 v15, v17, v24
	if (ex) { precise float r0 = F(v17) * F(v24); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 199: v_mul_f32_e32 v11, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v11 = U(r0); }
	// 200: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 201: v_mul_f32_e32 v31, v21, v31
	if (ex) { float r0 = esc_fmul(F(v21), F(v31)); v31 = U(r0); }
	// 202: v_mad_f32 v21, 2.0, v42, -v16
	if (ex) { precise float r0 = F(0x40000000u) * F(v42); precise float r1 = r0 + (-F(v16)); v21 = U(r1); }
	// 203: v_mul_f32_e32 v43, v29, v20
	if (ex) { float r0 = esc_fmul(F(v29), F(v20)); v43 = U(r0); }
	// 204: v_sub_f32_e32 v20, v9, v6
	if (ex) { float r0 = esc_fsub(F(v9), F(v6)); v20 = U(r0); }
	// 205: v_sub_f32_e32 v6, v6, v36
	if (ex) { float r0 = esc_fsub(F(v6), F(v36)); v6 = U(r0); }
	// 206: v_mov_b32_e32 v41, 0x3f4ccccd
	if (ex) { v41 = 0x3f4ccccdu; }
	// 207: v_mad_f32 v9, v5, v21, v16
	if (ex) { precise float r0 = F(v5) * F(v21); precise float r1 = r0 + F(v16); v9 = U(r1); }
	// 208: v_mac_f32_e32 v43, v19, v31
	if (ex) { precise float r0 = F(v19) * F(v31); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 209: v_mul_f32_e32 v16, 2.0, v14
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v14)); v16 = U(r0); }
	// 210: v_mad_f32 v19, -v35, v6, 1.0 clamp
	if (ex) { precise float r0 = (-F(v35)) * F(v6); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
	// 211: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 212: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 213: v_mac_f32_e32 v43, v17, v30
	if (ex) { precise float r0 = F(v17) * F(v30); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 214: v_mad_f32 v17, 2.0, v18, -v9
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + (-F(v9)); v17 = U(r1); }
	// 215: v_mac_f32_e32 v12, v20, v19
	if (ex) { precise float r0 = F(v20) * F(v19); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 216: v_mac_f32_e32 v11, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 217: v_mac_f32_e32 v9, v17, v19
	if (ex) { precise float r0 = F(v17) * F(v19); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 218: v_mul_f32_sdwa v12, v34, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v34), F(v12)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 219: v_mac_f32_e32 v11, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 220: v_mad_f32 v9, 2.0, v14, -v9
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + (-F(v9)); v9 = U(r1); }
	// 221: v_rsq_f32_e32 v14, v11
	if (ex) { v14 = U(inversesqrt(flush(F(v11)))); }
	// 222: v_mac_f32_e64 v16, v9, -v12
	if (ex) { precise float r0 = F(v9) * (-F(v12)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 223: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 224: v_mul_f32_e32 v12, v14, v13
	if (ex) { float r0 = esc_fmul(F(v14), F(v13)); v12 = U(r0); }
	// 225: v_mul_f32_sdwa v13, s66, v16 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s66), F(v16)); float om = esc_fmul(r0, 0.5); v13 = U(om); }
	// 226: v_mul_f32_sdwa v14, v14, -v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v14), (-F(v13))); v14 = U(r0); }
	// 227: v_mad_f32 v18, v12, v13, v8
	if (ex) { precise float r0 = F(v12) * F(v13); precise float r1 = r0 + F(v8); v18 = U(r1); }
	// 228: v_mad_f32 v19, v14, v43, v7
	if (ex) { precise float r0 = F(v14) * F(v43); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 229: v_mad_f32 v20, s2, v18, s50
	if (ex) { precise float r0 = F(s2) * F(v18); precise float r1 = r0 + F(s50); v20 = U(r1); }
	// 230: v_mad_f32 v21, s3, v19, s51
	if (ex) { precise float r0 = F(s3) * F(v19); precise float r1 = r0 + F(s51); v21 = U(r1); }
	// 231: image_sample v[12:14], v[18:19], s[24:31], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v18), F(v19))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 232: image_sample v[7:9], v[18:19], s[32:39], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v18), F(v19))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 233: image_sample v[15:17], v[20:21], s[4:11], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v20), F(v21))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 235: v_sub_f32_e32 v38, v17, v38
	if (ex) { float r0 = esc_fsub(F(v17), F(v38)); v38 = U(r0); }
	// 236: v_sub_f32_e32 v42, v14, v17
	if (ex) { float r0 = esc_fsub(F(v14), F(v17)); v42 = U(r0); }
	// 237: v_mad_f32 v14, -v37, v38, 1.0 clamp
	if (ex) { precise float r0 = (-F(v37)) * F(v38); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v14 = U(cl); }
	// 238: v_mul_f32_e32 v37, v37, v38
	if (ex) { float r0 = esc_fmul(F(v37), F(v38)); v37 = U(r0); }
	// 239: v_mad_f32 v38, v14, v42, v17
	if (ex) { precise float r0 = F(v14) * F(v42); precise float r1 = r0 + F(v17); v38 = U(r1); }
	m0 = ex && (F(s65) <= F(v37)); // 240: v_cmp_le_f32_sdwa s[0:1], s65, v37 src0_sel:DWORD src1_sel:DWORD
	// 241: v_sub_f32_e32 v17, v38, v36
	if (ex) { float r0 = esc_fsub(F(v38), F(v36)); v17 = U(r0); }
	// 242: v_sub_f32_e32 v36, v38, v39
	if (ex) { float r0 = esc_fsub(F(v38), F(v39)); v36 = U(r0); }
	// 243: v_sub_f32_e32 v37, v9, v38
	if (ex) { float r0 = esc_fsub(F(v9), F(v38)); v37 = U(r0); }
	// 244: v_cndmask_b32_e64 v14, v14, 0, s[0:1]
	if (ex) { v14 = (m0 ? 0x00000000u : v14); }
	// 245: v_mad_f32 v9, -v35, v17, 1.0 clamp
	if (ex) { precise float r0 = (-F(v35)) * F(v17); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v9 = U(cl); }
	// 246: v_mul_f32_e32 v17, v35, v17
	if (ex) { float r0 = esc_fmul(F(v35), F(v17)); v17 = U(r0); }
	m2 = ex && (F(s65) <= F(v14)); // 247: v_cmp_le_f32_sdwa s[2:3], s65, v14 src0_sel:DWORD src1_sel:DWORD
	// 248: v_mac_f32_e32 v36, v37, v9
	if (ex) { precise float r0 = F(v37) * F(v9); precise float r1 = r0 + F(v36); v36 = U(r1); }
	m4 = ex && (F(s65) <= F(v17)); // 249: v_cmp_le_f32_sdwa s[4:5], s65, v17 src0_sel:DWORD src1_sel:DWORD
	// 250: v_cndmask_b32_e64 v37, v14, 1.0, s[2:3]
	if (ex) { v37 = (m2 ? 0x3f800000u : v14); }
	// 251: v_mul_f32_e32 v35, v34, v36
	if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v35 = U(r0); }
	// 252: v_mad_f32 v14, -v34, v36, 1.0 clamp
	if (ex) { precise float r0 = (-F(v34)) * F(v36); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v14 = U(cl); }
	// 253: v_cndmask_b32_e64 v9, v9, 0, s[4:5]
	if (ex) { v9 = (m4 ? 0x00000000u : v9); }
	m106 = ex && !(F(v35) >= F(s65)); // 254: v_cmp_nge_f32_sdwa vcc, v35, s65 src0_sel:DWORD src1_sel:DWORD
	m6 = ex && (F(s65) <= F(v9)); // 255: v_cmp_le_f32_sdwa s[6:7], s65, v9 src0_sel:DWORD src1_sel:DWORD
	// 256: v_cndmask_b32_e32 v14, 0, v14, vcc
	if (ex) { v14 = (m106 ? v14 : 0x00000000u); }
	// 257: v_cndmask_b32_e64 v9, v9, 1.0, s[6:7]
	if (ex) { v9 = (m6 ? 0x3f800000u : v9); }
	m8 = ex && (F(s65) <= F(v14)); // 258: v_cmp_le_f32_sdwa s[8:9], s65, v14 src0_sel:DWORD src1_sel:DWORD
	m10 = ex && (F(s65) <= F(v9)); // 259: v_cmp_le_f32_sdwa s[10:11], s65, v9 src0_sel:DWORD src1_sel:DWORD
	// 260: v_cndmask_b32_e64 v14, v14, 1.0, s[8:9]
	if (ex) { v14 = (m8 ? 0x3f800000u : v14); }
	// 261: v_cndmask_b32_e64 v34, v9, 1.0, s[10:11]
	if (ex) { v34 = (m10 ? 0x3f800000u : v9); }
	m12 = ex && (F(s65) <= F(v14)); // 262: v_cmp_le_f32_sdwa s[12:13], s65, v14 src0_sel:DWORD src1_sel:DWORD
	// 263: v_cndmask_b32_e64 v9, v14, 1.0, s[12:13]
	if (ex) { v9 = (m12 ? 0x3f800000u : v14); }
	m106 = ex && (F(0x3f733333u) <= F(v9)); // 264: v_cmp_le_f32_e32 vcc, 0x3f733333, v9
	// 265: v_cndmask_b32_sdwa v17, v9, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? 0x3f800000u : v9); }
	m106 = m106 || m4; // 266: s_or_b64 vcc, vcc, s[4:5]
	// 267: v_cndmask_b32_sdwa v36, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v36 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m10 || m0; // 268: s_or_b64 vcc, s[10:11], s[0:1]
	m106 = m12 || m106; // 269: s_or_b64 vcc, s[12:13], vcc
	// 270: v_cndmask_b32_sdwa v38, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m6 || m2; // 271: s_or_b64 vcc, s[6:7], s[2:3]
	m106 = !(m8 || m106); // 272: s_nor_b64 vcc, s[8:9], vcc
	m106 = ex; ex = ex && m106; // 273: s_and_saveexec_b64 vcc, vcc
	// 277: image_sample v[4:6], v[20:21], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 280: image_sample v[9:11], v[20:21], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v20), F(v21))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 281: v_mov_b32_e32 v40, v16
	if (ex) { v40 = v16; }
	// 282: v_mov_b32_e32 v41, v15
	if (ex) { v41 = v15; }
	// 284: v_mad_f32 v32, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 285: v_mad_f32 v10, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v10 = U(r1); }
	// 286: v_mul_f32_e32 v9, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v9 = U(r0); }
	// 287: v_mac_f32_e32 v9, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 288: v_sub_f32_e32 v9, 1.0, v9
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); v9 = U(r0); }
	// 289: v_max_f32_e32 v9, 0, v9
	if (ex) { v9 = U(fmax_e(F(0x00000000u), F(v9))); }
	// 290: v_sqrt_f32_e32 v33, v9
	if (ex) { v33 = U(sqrt(flush(F(v9)))); }
	ex = m106; // 291: s_mov_b64 exec, vcc
	// 292: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 293: v_mov_b32_e32 v20, 1.0
	if (ex) { v20 = 0x3f800000u; }
	// 294: v_mov_b32_e32 v21, 0x3f4ccccd
	if (ex) { v21 = 0x3f4ccccdu; }
	// 295: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 296: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 297: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 298: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 299: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 300: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	ex = ex && (0x00000000u != v38); // 301: v_cmpx_ne_u32_e32 0, v38
	// 303: s_load_dwordx4 s[8:11], s[56:57], 0x40
	s8 = ubo(25);
	s9 = ubo(26);
	s10 = ubo(27);
	// 306: image_sample v[14:16], v[18:19], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v18), F(v19))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 308: v_mul_f32_e32 v9, s8, v14
	if (ex) { float r0 = esc_fmul(F(s8), F(v14)); v9 = U(r0); }
	// 309: v_mul_f32_e32 v39, s9, v15
	if (ex) { float r0 = esc_fmul(F(s9), F(v15)); v39 = U(r0); }
	// 310: v_mul_f32_e32 v15, s10, v16
	if (ex) { float r0 = esc_fmul(F(s10), F(v16)); v15 = U(r0); }
	// 312: v_mov_b32_e32 v20, v13
	if (ex) { v20 = v13; }
	// 313: v_mov_b32_e32 v21, v12
	if (ex) { v21 = v12; }
	// 315: image_sample v[12:14], v[18:19], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v18), F(v19))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 317: v_mad_f32 v16, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	// 318: v_mad_f32 v42, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v42 = U(r1); }
	// 319: v_mul_f32_e32 v12, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v12 = U(r0); }
	// 320: v_mac_f32_e32 v12, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 321: v_sub_f32_e32 v12, 1.0, v12
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v12)); v12 = U(r0); }
	// 322: v_max_f32_e32 v12, 0, v12
	if (ex) { v12 = U(fmax_e(F(0x00000000u), F(v12))); }
	// 323: v_sqrt_f32_e32 v43, v12
	if (ex) { v43 = U(sqrt(flush(F(v12)))); }
	ex = m106; // 324: s_mov_b64 exec, vcc
	// 325: v_sub_f32_e32 v16, v16, v32
	if (ex) { float r0 = esc_fsub(F(v16), F(v32)); v16 = U(r0); }
	// 326: v_sub_f32_e32 v38, v42, v10
	if (ex) { float r0 = esc_fsub(F(v42), F(v10)); v38 = U(r0); }
	// 327: v_sub_f32_e32 v42, v43, v33
	if (ex) { float r0 = esc_fsub(F(v43), F(v33)); v42 = U(r0); }
	// 328: v_sub_f32_e32 v12, v9, v4
	if (ex) { float r0 = esc_fsub(F(v9), F(v4)); v12 = U(r0); }
	// 329: v_sub_f32_e32 v13, v39, v5
	if (ex) { float r0 = esc_fsub(F(v39), F(v5)); v13 = U(r0); }
	// 330: v_mad_f32 v9, v37, v16, v32
	if (ex) { precise float r0 = F(v37) * F(v16); precise float r1 = r0 + F(v32); v9 = U(r1); }
	// 331: v_mac_f32_e32 v10, v38, v37
	if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 332: v_mad_f32 v16, v37, v42, v33
	if (ex) { precise float r0 = F(v37) * F(v42); precise float r1 = r0 + F(v33); v16 = U(r1); }
	// 333: v_sub_f32_e32 v21, v21, v41
	if (ex) { float r0 = esc_fsub(F(v21), F(v41)); v21 = U(r0); }
	// 334: v_sub_f32_e32 v20, v20, v40
	if (ex) { float r0 = esc_fsub(F(v20), F(v40)); v20 = U(r0); }
	// 335: v_mad_f32 v12, v37, v12, v4
	if (ex) { precise float r0 = F(v37) * F(v12); precise float r1 = r0 + F(v4); v12 = U(r1); }
	// 336: v_mul_f32_e32 v4, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v4 = U(r0); }
	// 337: v_mad_f32 v13, v37, v13, v5
	if (ex) { precise float r0 = F(v37) * F(v13); precise float r1 = r0 + F(v5); v13 = U(r1); }
	// 338: v_sub_f32_e32 v5, v15, v6
	if (ex) { float r0 = esc_fsub(F(v15), F(v6)); v5 = U(r0); }
	// 339: v_sub_f32_e32 v15, v14, v11
	if (ex) { float r0 = esc_fsub(F(v14), F(v11)); v15 = U(r0); }
	// 340: v_mad_f32 v42, v37, v21, v41
	if (ex) { precise float r0 = F(v37) * F(v21); precise float r1 = r0 + F(v41); v42 = U(r1); }
	// 341: v_mac_f32_e32 v4, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 342: v_mad_f32 v43, v37, v20, v40
	if (ex) { precise float r0 = F(v37) * F(v20); precise float r1 = r0 + F(v40); v43 = U(r1); }
	// 343: v_mad_f32 v32, v37, v5, v6
	if (ex) { precise float r0 = F(v37) * F(v5); precise float r1 = r0 + F(v6); v32 = U(r1); }
	// 344: v_mad_f32 v20, v37, v15, v11
	if (ex) { precise float r0 = F(v37) * F(v15); precise float r1 = r0 + F(v11); v20 = U(r1); }
	// 345: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 346: v_mac_f32_e32 v4, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 347: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	// 348: v_mov_b32_e32 v33, 0x3f4ccccd
	if (ex) { v33 = 0x3f4ccccdu; }
	// 349: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 350: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 351: v_rsq_f32_e32 v38, v4
	if (ex) { v38 = U(inversesqrt(flush(F(v4)))); }
	// 352: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 353: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 354: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 355: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 356: v_mul_f32_e32 v37, v38, v9
	if (ex) { float r0 = esc_fmul(F(v38), F(v9)); v37 = U(r0); }
	// 357: v_mul_f32_e32 v16, v38, v16
	if (ex) { float r0 = esc_fmul(F(v38), F(v16)); v16 = U(r0); }
	// 358: v_mul_f32_e32 v38, v38, v10
	if (ex) { float r0 = esc_fmul(F(v38), F(v10)); v38 = U(r0); }
	ex = ex && (0x00000000u != v36); // 359: v_cmpx_ne_u32_e32 0, v36
	// 363: image_sample v[4:6], v[18:19], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v18), F(v19))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 366: image_sample v[9:11], v[18:19], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v18), F(v19))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 367: v_mov_b32_e32 v15, v8
	if (ex) { v15 = v8; }
	// 368: v_mov_b32_e32 v33, v7
	if (ex) { v33 = v7; }
	// 370: v_mad_f32 v39, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 371: v_mad_f32 v40, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 372: v_mul_f32_e32 v7, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v7 = U(r0); }
	// 373: v_mac_f32_e32 v7, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 374: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 375: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 376: v_sqrt_f32_e32 v41, v7
	if (ex) { v41 = U(sqrt(flush(F(v7)))); }
	ex = m106; // 377: s_mov_b64 exec, vcc
	m28 = m106; // 378: s_mov_b64 s[28:29], vcc
	// 379: v_sub_f32_e32 v7, v39, v37
	if (ex) { float r0 = esc_fsub(F(v39), F(v37)); v7 = U(r0); }
	// 380: v_sub_f32_e32 v9, v40, v38
	if (ex) { float r0 = esc_fsub(F(v40), F(v38)); v9 = U(r0); }
	// 381: v_sub_f32_e32 v36, v41, v16
	if (ex) { float r0 = esc_fsub(F(v41), F(v16)); v36 = U(r0); }
	// 382: v_sub_f32_e32 v8, v4, v12
	if (ex) { float r0 = esc_fsub(F(v4), F(v12)); v8 = U(r0); }
	// 383: v_sub_f32_e32 v4, v5, v13
	if (ex) { float r0 = esc_fsub(F(v5), F(v13)); v4 = U(r0); }
	// 384: v_mad_f32 v7, v34, v7, v37
	if (ex) { precise float r0 = F(v34) * F(v7); precise float r1 = r0 + F(v37); v7 = U(r1); }
	// 385: v_mad_f32 v10, v34, v9, v38
	if (ex) { precise float r0 = F(v34) * F(v9); precise float r1 = r0 + F(v38); v10 = U(r1); }
	// 386: v_mac_f32_e32 v16, v36, v34
	if (ex) { precise float r0 = F(v36) * F(v34); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 387: v_sub_f32_e32 v6, v6, v32
	if (ex) { float r0 = esc_fsub(F(v6), F(v32)); v6 = U(r0); }
	// 388: v_sub_f32_e32 v9, v11, v20
	if (ex) { float r0 = esc_fsub(F(v11), F(v20)); v9 = U(r0); }
	// 389: v_sub_f32_e32 v11, v33, v42
	if (ex) { float r0 = esc_fsub(F(v33), F(v42)); v11 = U(r0); }
	// 390: v_mul_f32_e32 v33, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v33 = U(r0); }
	// 391: v_sub_f32_e32 v5, v15, v43
	if (ex) { float r0 = esc_fsub(F(v15), F(v43)); v5 = U(r0); }
	// 392: v_mad_f32 v40, v34, v8, v12
	if (ex) { precise float r0 = F(v34) * F(v8); precise float r1 = r0 + F(v12); v40 = U(r1); }
	// 393: v_mad_f32 v41, v34, v4, v13
	if (ex) { precise float r0 = F(v34) * F(v4); precise float r1 = r0 + F(v13); v41 = U(r1); }
	// 394: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 395: v_mac_f32_e32 v33, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 396: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 397: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 398: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 399: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 400: v_mac_f32_e32 v33, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 401: v_mac_f32_e32 v32, v6, v34
	if (ex) { precise float r0 = F(v6) * F(v34); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 402: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 403: v_mac_f32_e32 v20, v9, v34
	if (ex) { precise float r0 = F(v9) * F(v34); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 404: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 405: v_mac_f32_e32 v42, v11, v34
	if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 406: v_rsq_f32_e32 v11, v33
	if (ex) { v11 = U(inversesqrt(flush(F(v33)))); }
	// 407: v_mac_f32_e32 v43, v5, v34
	if (ex) { precise float r0 = F(v5) * F(v34); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 408: v_mov_b32_e32 v5, 1.0
	if (ex) { v5 = 0x3f800000u; }
	// 409: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 410: v_mul_f32_e32 v39, v11, v7
	if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v39 = U(r0); }
	// 411: v_mul_f32_e32 v33, v11, v10
	if (ex) { float r0 = esc_fmul(F(v11), F(v10)); v33 = U(r0); }
	// 412: v_mul_f32_e32 v36, v11, v16
	if (ex) { float r0 = esc_fmul(F(v11), F(v16)); v36 = U(r0); }
	// 413: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	ex = ex && (F(0x3f733333u) > F(v35)); // 414: v_cmpx_gt_f32_e32 0x3f733333, v35
	// 416: v_mad_f32 v10, s59, v18, s14
	if (ex) { precise float r0 = F(s59) * F(v18); precise float r1 = r0 + F(s14); v10 = U(r1); }
	// 417: v_mad_f32 v11, s64, v19, s15
	if (ex) { precise float r0 = F(s64) * F(v19); precise float r1 = r0 + F(s15); v11 = U(r1); }
	// 419: s_load_dwordx4 s[24:27], s[56:57], 0xb0
	s24 = ubo(28);
	s25 = ubo(29);
	s26 = ubo(30);
	// 421: image_sample v[7:9], v[10:11], s[8:15], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 422: image_sample v[4:6], v[10:11], s[16:23], s[40:43] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	// 423: image_sample v[10:12], v[10:11], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v10), F(v11))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 425: v_mad_f32 v37, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 426: v_mad_f32 v38, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 428: v_mul_f32_e32 v8, s24, v10
	if (ex) { float r0 = esc_fmul(F(s24), F(v10)); v8 = U(r0); }
	// 429: v_mul_f32_e32 v34, s25, v11
	if (ex) { float r0 = esc_fmul(F(s25), F(v11)); v34 = U(r0); }
	// 430: v_mul_f32_e32 v7, s26, v12
	if (ex) { float r0 = esc_fmul(F(s26), F(v12)); v7 = U(r0); }
	// 431: v_mul_f32_e32 v10, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v10 = U(r0); }
	// 432: v_mac_f32_e32 v10, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 433: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 434: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 435: v_sqrt_f32_e32 v12, v10
	if (ex) { v12 = U(sqrt(flush(F(v10)))); }
	ex = m28; // 436: s_mov_b64 exec, s[28:29]
	// 437: s_load_dwordx2 vcc, s[52:53], 0x2a8
	s106 = ubo(31);
	s107 = ubo(32);
	// 438: v_sub_f32_e32 v10, v37, v39
	if (ex) { float r0 = esc_fsub(F(v37), F(v39)); v10 = U(r0); }
	// 439: v_sub_f32_e32 v19, v38, v33
	if (ex) { float r0 = esc_fsub(F(v38), F(v33)); v19 = U(r0); }
	// 440: v_sub_f32_e32 v37, v12, v36
	if (ex) { float r0 = esc_fsub(F(v12), F(v36)); v37 = U(r0); }
	// 441: v_sub_f32_e32 v5, v5, v43
	if (ex) { float r0 = esc_fsub(F(v5), F(v43)); v5 = U(r0); }
	// 442: v_interp_p1_f32_e32 v18, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 443: v_mac_f32_e32 v39, v10, v17
	if (ex) { precise float r0 = F(v10) * F(v17); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 444: v_mac_f32_e32 v33, v19, v17
	if (ex) { precise float r0 = F(v19) * F(v17); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 445: v_mac_f32_e32 v36, v37, v17
	if (ex) { precise float r0 = F(v37) * F(v17); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 446: v_sub_f32_e32 v8, v8, v40
	if (ex) { float r0 = esc_fsub(F(v8), F(v40)); v8 = U(r0); }
	if (ex) v18 = iattr(0, 2); // 447: v_interp_p2_f32_e32 v18, v1, attr0.z
	// 448: v_mul_f32_e32 v21, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v21 = U(r0); }
	// 449: v_sub_f32_e32 v10, v34, v41
	if (ex) { float r0 = esc_fsub(F(v34), F(v41)); v10 = U(r0); }
	// 450: v_sub_f32_e32 v35, v9, v20
	if (ex) { float r0 = esc_fsub(F(v9), F(v20)); v35 = U(r0); }
	// 451: v_interp_p1_f32_e32 v9, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 452: v_interp_p1_f32_e32 v0, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 453: v_mac_f32_e32 v21, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 454: v_sub_f32_e32 v16, v4, v42
	if (ex) { float r0 = esc_fsub(F(v4), F(v42)); v16 = U(r0); }
	// 455: v_mul_f32_e32 v4, v6, v17
	if (ex) { float r0 = esc_fmul(F(v6), F(v17)); v4 = U(r0); }
	if (ex) v9 = iattr(1, 0); // 456: v_interp_p2_f32_e32 v9, v1, attr1.x
	if (ex) v0 = iattr(0, 3); // 457: v_interp_p2_f32_e32 v0, v1, attr0.w
	// 458: v_mac_f32_e32 v21, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 459: v_sub_f32_e32 v1, v7, v32
	if (ex) { float r0 = esc_fsub(F(v7), F(v32)); v1 = U(r0); }
	// 460: v_mac_f32_e32 v40, v8, v17
	if (ex) { precise float r0 = F(v8) * F(v17); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 461: v_rcp_f32_e32 v15, v9
	if (ex) { v15 = U((1.0 / flush(F(v9)))); }
	// 462: v_mac_f32_e32 v41, v10, v17
	if (ex) { precise float r0 = F(v10) * F(v17); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 463: v_mac_f32_e32 v20, v35, v17
	if (ex) { precise float r0 = F(v35) * F(v17); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 464: v_mac_f32_e32 v42, v16, v17
	if (ex) { precise float r0 = F(v16) * F(v17); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 465: v_mac_f32_e32 v32, v1, v17
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 466: v_mul_f32_e32 v0, v15, v0
	if (ex) { float r0 = esc_fmul(F(v15), F(v0)); v0 = U(r0); }
	// 467: v_mul_f32_e32 v1, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v1 = U(r0); }
	// 468: v_rsq_f32_e32 v15, v21
	if (ex) { v15 = U(inversesqrt(flush(F(v21)))); }
	// 469: v_mac_f32_e32 v43, v5, v17
	if (ex) { precise float r0 = F(v5) * F(v17); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 470: v_mad_f32 v0, -0.5, v0, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 471: v_mad_f32 v1, 0.5, v1, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 472: v_mul_f32_e32 v11, v15, v39
	if (ex) { float r0 = esc_fmul(F(v15), F(v39)); v11 = U(r0); }
	// 473: v_mul_f32_e32 v12, v15, v33
	if (ex) { float r0 = esc_fmul(F(v15), F(v33)); v12 = U(r0); }
	// 474: v_mul_f32_e32 v6, v15, v36
	if (ex) { float r0 = esc_fmul(F(v15), F(v36)); v6 = U(r0); }
	// 476: v_mad_f32 v0, v3, vcc_hi, -v0
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 477: v_mad_f32 v1, vcc_lo, v2, -v1
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 478: v_mul_f32_e32 v5, v25, v11
	if (ex) { float r0 = esc_fmul(F(v25), F(v11)); v5 = U(r0); }
	// 479: v_mul_f32_e32 v13, v27, v11
	if (ex) { float r0 = esc_fmul(F(v27), F(v11)); v13 = U(r0); }
	// 480: v_mul_f32_e32 v2, v28, v11
	if (ex) { float r0 = esc_fmul(F(v28), F(v11)); v2 = U(r0); }
	// 481: v_mad_f32 v3, v29, v12, v5
	if (ex) { precise float r0 = F(v29) * F(v12); precise float r1 = r0 + F(v5); v3 = U(r1); }
	// 482: v_mad_f32 v5, v31, v12, v13
	if (ex) { precise float r0 = F(v31) * F(v12); precise float r1 = r0 + F(v13); v5 = U(r1); }
	// 483: v_mac_f32_e32 v2, v12, v30
	if (ex) { precise float r0 = F(v12) * F(v30); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 484: v_mac_f32_e32 v3, v6, v22
	if (ex) { precise float r0 = F(v6) * F(v22); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 485: v_mac_f32_e32 v5, v6, v23
	if (ex) { precise float r0 = F(v6) * F(v23); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 486: v_mac_f32_e32 v2, v6, v24
	if (ex) { precise float r0 = F(v6) * F(v24); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 487: v_mul_f32_e32 v12, v3, v3
	if (ex) { float r0 = esc_fmul(F(v3), F(v3)); v12 = U(r0); }
	// 488: v_mac_f32_e32 v12, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 489: v_mac_f32_e32 v12, v2, v2
	if (ex) { precise float r0 = F(v2) * F(v2); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 490: v_rsq_f32_e32 v14, v12
	if (ex) { v14 = U(inversesqrt(flush(F(v12)))); }
	// 491: v_mul_f32_e32 v12, v14, v3
	if (ex) { float r0 = esc_fmul(F(v14), F(v3)); v12 = U(r0); }
	// 492: v_mul_f32_e32 v13, v14, v2
	if (ex) { float r0 = esc_fmul(F(v14), F(v2)); v13 = U(r0); }
	// 493: v_mul_f32_e32 v11, v14, v5
	if (ex) { float r0 = esc_fmul(F(v14), F(v5)); v11 = U(r0); }
	// 494: v_mad_f32 v5, |v14|, |v5|, |v12|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v5)); precise float r1 = r0 + abs(F(v12)); v5 = U(r1); }
	// 495: v_mac_f32_e64 v5, |v2|, |v14|
	if (ex) { precise float r0 = abs(F(v2)) * abs(F(v14)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 496: v_rcp_f32_e32 v5, v5
	if (ex) { v5 = U((1.0 / flush(F(v5)))); }
	// 497: v_mul_f32_e32 v13, v5, v13
	if (ex) { float r0 = esc_fmul(F(v5), F(v13)); v13 = U(r0); }
	// 498: v_mul_f32_e32 v12, v5, v12
	if (ex) { float r0 = esc_fmul(F(v5), F(v12)); v12 = U(r0); }
	// 499: v_mul_f32_e32 v6, v5, v11
	if (ex) { float r0 = esc_fmul(F(v5), F(v11)); v6 = U(r0); }
	// 500: v_mov_b32_e32 v5, v12
	if (ex) { v5 = v12; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 501: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 503: v_cmp_le_f32_e32 vcc, 0, v12
	// 504: v_add_f32_sdwa v5, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v5 = U(r0); }
	// 505: v_add_f32_sdwa v11, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v11 = U(r0); }
	// 506: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 507: v_cmp_le_f32_e32 vcc, 0, v6
	// 508: v_cndmask_b32_sdwa v6, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v11))) : v11); }
	ex = m28; // 509: s_mov_b64 exec, s[28:29]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 510: s_bfm_b32 vcc_lo, 4, 20
	// 511: v_max_f32_sdwa v11, 0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v26)), 0.0, 1.0); v11 = U(cl); }
	// 512: v_fma_f32 v12, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 513: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 514: v_log_f32_sdwa v10, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v32))))); }
	// 515: v_log_f32_sdwa v6, |v41| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v41))))); }
	// 516: v_mad_f32 v13, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 517: v_mad_f32 v14, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 518: v_mad_f32 v4, 0x41700000, v4, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 519: v_mul_f32_e32 v11, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v11 = U(r0); }
	// 520: v_add_f32_sdwa v9, |v22|, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v23))); v9 = U(r0); }
	// 521: v_cvt_u32_f32_e32 v12, v13
	if (ex) { v12 = cvt_u32(F(v13)); }
	// 522: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 523: v_cvt_u32_f32_e32 v4, v4
	if (ex) { v4 = cvt_u32(F(v4)); }
	// 524: v_fma_f32 v5, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 525: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 526: v_lshl_or_b32 v15, v12, 4, 1
	if (ex) { v15 = ((v12 << (0x00000004u & 31u)) | 0x00000001u); }
	// 527: v_mul_f32_e32 v14, 0x437f0000, v43
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v43)); v14 = U(r0); }
	// 528: v_mul_f32_e32 v3, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v3 = U(r0); }
	// 529: v_log_f32_sdwa v12, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v40))))); }
	// 530: v_add_f32_sdwa v13, v9, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v9), abs(F(v24))); v13 = U(r0); }
	// 531: v_and_b32_e32 v15, 0xfffff0ff, v15
	if (ex) { v15 = (0xfffff0ffu & v15); }
	// 532: v_and_b32_e32 v6, 0xfff, v10
	if (ex) { v6 = (0x00000fffu & v10); }
	// 533: v_mad_f32 v8, 0x457ff000, v5, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 534: v_mul_f32_e32 v5, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v5 = U(r0); }
	// 535: v_cvt_pk_u8_f32 v9, v14, 3, 0
	if (ex) { v9 = cvt_pk_u8(F(v14), 0x00000003u, 0x00000000u); }
	// 536: v_lshl_or_b32 v14, v4, 8, v15
	if (ex) { v14 = ((v4 << (0x00000008u & 31u)) | v15); }
	// 537: v_exp_f32_e32 v10, v3
	if (ex) { v10 = U(exp2(flush(F(v3)))); }
	// 538: v_mul_f32_e32 v11, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v11 = U(r0); }
	// 539: v_rcp_f32_e32 v3, v13
	if (ex) { v3 = U((1.0 / flush(F(v13)))); }
	// 540: v_max_f32_sdwa v4, 0, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v20)), 0.0, 1.0); v4 = U(cl); }
	// 541: v_or_b32_e32 v7, 0x8000, v14
	if (ex) { v7 = (0x00008000u | v14); }
	// 542: v_lshlrev_b32_e32 v6, 12, v6
	if (ex) { v6 = (v6 << (0x0000000cu & 31u)); }
	// 543: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 544: v_max_f32_sdwa v12, 0, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v42)), 0.0, 1.0); v12 = U(cl); }
	// 545: v_cvt_pk_u8_f32 v5, v5, 2, v9
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v9); }
	// 546: v_mul_f32_e32 v9, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v9 = U(r0); }
	// 547: v_exp_f32_e32 v10, v11
	if (ex) { v10 = U(exp2(flush(F(v11)))); }
	// 548: v_mul_f32_e32 v2, v3, v24
	if (ex) { float r0 = esc_fmul(F(v3), F(v24)); v2 = U(r0); }
	// 549: v_and_or_b32 v7, 0xff008ff1, v7, vcc_lo
	if (ex) { v7 = ((0xff008ff1u & v7) | s106); }
	// 550: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 551: v_and_or_b32 v6, 0xfff, v8, v6
	if (ex) { v6 = ((0x00000fffu & v8) | v6); }
	// 552: v_mul_f32_e32 v11, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v11 = U(r0); }
	// 553: v_cvt_pk_u8_f32 v9, v9, 1, v5
	if (ex) { v9 = cvt_pk_u8(F(v9), 0x00000001u, v5); }
	// 554: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 555: v_mul_f32_e32 v8, v3, v22
	if (ex) { float r0 = esc_fmul(F(v3), F(v22)); v8 = U(r0); }
	// 556: v_cvt_pk_u8_f32 v4, v4, 3, v7
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000003u, v7); }
	// 557: v_cvt_pk_u8_f32 v5, v11, 3, v6
	if (ex) { v5 = cvt_pk_u8(F(v11), 0x00000003u, v6); }
	// 558: v_mul_f32_e32 v6, v3, v23
	if (ex) { float r0 = esc_fmul(F(v3), F(v23)); v6 = U(r0); }
	// 559: v_cvt_pk_u8_f32 v3, v10, 0, v9
	if (ex) { v3 = cvt_pk_u8(F(v10), 0x00000000u, v9); }
	// 560: v_mov_b32_e32 v7, v8
	if (ex) { v7 = v8; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 561: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 563: v_cmp_le_f32_e32 vcc, 0, v8
	// 564: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 565: v_cndmask_b32_sdwa v7, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 566: v_cmp_le_f32_e32 vcc, 0, v6
	// 567: v_add_f32_sdwa v2, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v2 = U(r0); }
	// 568: v_cndmask_b32_sdwa v6, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v2))) : v2); }
	ex = m28; // 569: s_mov_b64 exec, s[28:29]
	// 570: v_fma_f32 v2, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 571: v_fma_f32 v6, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 572: v_cvt_pkrtz_f16_f32_e32 v0, v1, v0
	if (ex) { v0 = pkrtz(F(v1), F(v0)); }
	// 573: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 574: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 575: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 576: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 577: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 578: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m54; // 579: s_mov_b64 exec, s[54:55]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 580: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 581: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 582: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 583: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 584: exp mrt4 v0, v0, off, off done compr
}
