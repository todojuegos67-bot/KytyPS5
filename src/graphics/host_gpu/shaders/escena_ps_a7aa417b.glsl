// GENERADO por tools/rn/escena/gen.py desde a7aa417bbee55ea8 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s59 = 0x42c80000u; // 6: s_mov_b32 s59, 0x42c80000
	// 8: s_load_dwordx4 s[28:31], s[36:37], 0x48
	s28 = ubo(0);
	s29 = ubo(1);
	s30 = ubo(2);
	s31 = ubo(3);
	// 9: s_load_dwordx2 s[44:45], s[36:37], 0x58
	s44 = ubo(4);
	s45 = ubo(5);
	// 10: s_load_dword s56, s[36:37], 0x60
	s56 = ubo(6);
	// 15: s_load_dword vcc_lo, s[36:37], 0xa0
	s106 = ubo(7);
	// 16: s_load_dword s60, s[38:39], 0x2d8
	s60 = ubo(8);
	// 17: s_load_dwordx2 s[46:47], s[36:37], 0x30
	s46 = ubo(9);
	s47 = ubo(10);
	// 18: s_load_dwordx2 s[48:49], s[36:37], 0x98
	s48 = ubo(11);
	s49 = ubo(12);
	// 19: s_load_dwordx2 s[50:51], s[36:37], 0xdc
	s50 = ubo(13);
	s51 = ubo(14);
	// 20: s_load_dword s52, s[36:37], 0xd0
	s52 = ubo(15);
	// 21: s_load_dword s53, s[36:37], 0xec
	s53 = ubo(16);
	// 22: s_load_dword s57, s[36:37], 0x14
	s57 = ubo(17);
	s54 = 0x3f733333u; // 23: s_mov_b32 s54, 0x3f733333
	s55 = 0xbf666666u; // 24: s_mov_b32 s55, 0xbf666666
	s58 = 0x3d4ccccdu; // 25: s_mov_b32 s58, 0x3d4ccccd
	m40 = ex; // 26: s_mov_b64 s[40:41], exec
	ex = esc_exec_vivo(); // 27: s_wqm_b64 exec, exec
	if (ex) v7 = imov(4, 2, 2); // 29: v_interp_mov_f32_e32 v7, p0, attr4.z
	if (ex) v9 = imov(4, 2, 1); // 30: v_interp_mov_f32_e32 v9, p20, attr4.z
	if (ex) v11 = imov(4, 2, 0); // 31: v_interp_mov_f32_e32 v11, p10, attr4.z
	// 32: v_interp_p1_f32_e32 v50, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 33: v_interp_p1_f32_e32 v51, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 34: v_cvt_f32_u32_sdwa v10, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v10 = U(float(((v7 >> 0u) & 0xffffu))); }
	// 35: v_cvt_f32_u32_sdwa v14, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v14 = U(float(((v9 >> 16u) & 0xffffu))); }
	// 36: v_cvt_f32_u32_sdwa v8, v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v8 = U(float(((v11 >> 0u) & 0xffffu))); }
	// 37: v_cvt_f32_u32_sdwa v7, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v7 = U(float(((v7 >> 16u) & 0xffffu))); }
	// 38: v_cvt_f32_u32_sdwa v12, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v12 = U(float(((v9 >> 0u) & 0xffffu))); }
	// 39: v_mul_f32_e32 v10, 0x37800080, v10
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v10)); v10 = U(r0); }
	if (ex) v50 = iattr(0, 0); // 40: v_interp_p2_f32_e32 v50, v1, attr0.x
	// 41: v_cvt_f32_u32_sdwa v11, v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v11 = U(float(((v11 >> 16u) & 0xffffu))); }
	// 42: v_mul_f32_e32 v7, 0x37800080, v7
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v7)); v7 = U(r0); }
	// 44: v_sub_f32_sdwa v15, s56, s45 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s56), F(s45)); v15 = U(r0); }
	// 45: v_mad_f32 v13, 0x37800080, v8, -v10
	if (ex) { precise float r0 = F(0x37800080u) * F(v8); precise float r1 = r0 + (-F(v10)); v13 = U(r1); }
	// 46: v_mad_f32 v5, s45, v50, s30
	if (ex) { precise float r0 = F(s45) * F(v50); precise float r1 = r0 + F(s30); v5 = U(r1); }
	if (ex) v51 = iattr(0, 1); // 47: v_interp_p2_f32_e32 v51, v1, attr0.y
	// 48: v_mad_f32 v11, 0x37800080, v11, -v7
	if (ex) { precise float r0 = F(0x37800080u) * F(v11); precise float r1 = r0 + (-F(v7)); v11 = U(r1); }
	// 49: v_mad_f32 v15, 0.5, v15, s45
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(s45); v15 = U(r1); }
	// 50: v_mad_f32 v9, 0x37800080, v12, -v10
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v10)); v9 = U(r1); }
	// 51: v_mad_f32 v12, 0x37800080, v14, -v7
	if (ex) { precise float r0 = F(0x37800080u) * F(v14); precise float r1 = r0 + (-F(v7)); v12 = U(r1); }
	if (ex) v14 = imov(4, 3, 0); // 52: v_interp_mov_f32_e32 v14, p10, attr4.w
	// 53: v_mad_f32 v6, s56, v51, s31
	if (ex) { precise float r0 = F(s56) * F(v51); precise float r1 = r0 + F(s31); v6 = U(r1); }
	// 54: v_rcp_f32_e32 v18, v15
	if (ex) { v18 = U((1.0 / flush(F(v15)))); }
	if (ex) v27 = imov(2, 3, 0); // 55: v_interp_mov_f32_e32 v27, p10, attr2.w
	// 56: v_mad_f32 v16, v0, v13, v10
	if (ex) { precise float r0 = F(v0) * F(v13); precise float r1 = r0 + F(v10); v16 = U(r1); }
	if (ex) v13 = imov(4, 3, 1); // 57: v_interp_mov_f32_e32 v13, p20, attr4.w
	// 58: image_sample v8, v[5:6], s[0:7], s[32:35] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v5), F(v6))); if (ex) { v8 = U(r[2]); } }
	// 59: image_sample v10, v[50:51], s[16:23], s[32:35] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v50), F(v51))); if (ex) { v10 = U(r[2]); } }
	if (ex) v40 = imov(3, 0, 2); // 60: v_interp_mov_f32_e32 v40, p0, attr3.x
	// 61: v_mac_f32_e32 v16, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 62: v_cvt_f32_u32_sdwa v13, v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v13 = U(float(((v13 >> 0u) & 0xffffu))); }
	// 63: image_sample v9, v[50:51], s[8:15], s[32:35] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v50), F(v51))); if (ex) { v9 = U(r[2]); } }
	// 64: v_mac_f32_e32 v7, v11, v0
	if (ex) { precise float r0 = F(v11) * F(v0); precise float r1 = r0 + F(v7); v7 = U(r1); }
	if (ex) v11 = imov(2, 1, 2); // 65: v_interp_mov_f32_e32 v11, p0, attr2.y
	// 66: v_mad_f32 v35, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
	// 67: v_mul_f32_e32 v38, s29, v18
	if (ex) { float r0 = esc_fmul(F(s29), F(v18)); v38 = U(r0); }
	// 68: v_rcp_f32_e32 v16, s44
	if (ex) { v16 = U((1.0 / flush(F(s44)))); }
	// 69: v_mac_f32_e32 v7, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 70: v_cvt_f32_u32_sdwa v12, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v12 = U(float(((v14 >> 0u) & 0xffffu))); }
	if (ex) v14 = imov(4, 3, 2); // 71: v_interp_mov_f32_e32 v14, p0, attr4.w
	// 72: v_rcp_f32_e32 v15, vcc_lo
	if (ex) { v15 = U((1.0 / flush(F(s106)))); }
	// 73: s_load_dwordx2 vcc, s[42:43], null
	s106 = ubo(18);
	s107 = ubo(19);
	// 74: v_mad_f32 v39, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 76: v_mad_f32 v4, vcc_lo, v4, vcc_hi
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); v4 = U(r1); }
	// 77: v_cvt_f32_u32_sdwa v17, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v17 = U(float(((v14 >> 0u) & 0xffffu))); }
	if (ex) v14 = imov(2, 1, 0); // 78: v_interp_mov_f32_e32 v14, p10, attr2.y
	// 79: s_load_dwordx2 vcc, s[38:39], 0x2d0
	s106 = ubo(20);
	s107 = ubo(21);
	// 80: v_rcp_f32_e32 v7, s53
	if (ex) { v7 = U((1.0 / flush(F(s53)))); }
	// 81: v_sub_f32_sdwa v4, 1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 82: v_mul_f32_e32 v5, 0x37800080, v17
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v17)); v5 = U(r0); }
	if (ex) v17 = imov(2, 1, 1); // 83: v_interp_mov_f32_e32 v17, p20, attr2.y
	// 84: v_fma_mix_f32 v18, 1.0, v14, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v11 >> 16u)))); v18 = U(r0); }
	// 85: v_fma_mix_f32 v21, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v21 = U(r0); }
	// 86: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 87: v_mad_f32 v20, 0x37800080, v12, -v5
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v5)); v20 = U(r1); }
	// 88: v_mad_f32 v12, 0x37800080, v13, -v5
	if (ex) { precise float r0 = F(0x37800080u) * F(v13); precise float r1 = r0 + (-F(v5)); v12 = U(r1); }
	// 89: v_fma_mix_f32 v14, 1.0, v17, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v11))); v14 = U(r0); }
	// 90: v_fma_mix_f32 v17, 1.0, v17, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v11 >> 16u)))); v17 = U(r0); }
	if (ex) v13 = imov(2, 2, 1); // 91: v_interp_mov_f32_e32 v13, p20, attr2.z
	// 92: v_mac_f32_e32 v5, v20, v0
	if (ex) { precise float r0 = F(v20) * F(v0); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 93: v_fma_mix_f32 v19, v0, v21, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v11)); v19 = U(r0); }
	// 94: v_fma_mix_f32 v6, v0, v18, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v11 >> 16u))); v6 = U(r0); }
	if (ex) v11 = imov(4, 0, 1); // 95: v_interp_mov_f32_e32 v11, p20, attr4.x
	// 96: v_mov_b32_e32 v46, 0x3f4ccccd
	if (ex) { v46 = 0x3f4ccccdu; }
	// 97: v_mac_f32_e32 v5, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	if (ex) v12 = imov(2, 2, 2); // 98: v_interp_mov_f32_e32 v12, p0, attr2.z
	// 99: v_mac_f32_e32 v19, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 100: v_mac_f32_e32 v6, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	if (ex) v17 = imov(2, 2, 0); // 101: v_interp_mov_f32_e32 v17, p10, attr2.z
	// 102: v_mad_f32 v32, s51, v5, s50
	if (ex) { precise float r0 = F(s51) * F(v5); precise float r1 = r0 + F(s50); v32 = U(r1); }
	// 103: v_fma_mix_f32 v14, 1.0, v13, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v12))); v14 = U(r0); }
	// 105: v_add_f32_e32 v31, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v31 = U(r0); }
	// 106: v_add_f32_e32 v30, vcc_hi, v6
	if (ex) { float r0 = esc_fadd(F(s107), F(v6)); v30 = U(r0); }
	// 107: v_fma_mix_f32 v18, 1.0, v17, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v12))); v18 = U(r0); }
	// 108: v_fma_mix_f32 v17, 1.0, v17, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v12 >> 16u)))); v17 = U(r0); }
	// 109: v_fma_mix_f32 v19, 1.0, v13, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v12 >> 16u)))); v19 = U(r0); }
	if (ex) v13 = imov(4, 0, 2); // 110: v_interp_mov_f32_e32 v13, p0, attr4.x
	// 111: v_sub_f32_e32 v20, vcc_hi, v30
	if (ex) { float r0 = esc_fsub(F(s107), F(v30)); v20 = U(r0); }
	// 112: v_fma_mix_f32 v5, v0, v18, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v12)); v5 = U(r0); }
	if (ex) v18 = imov(4, 0, 0); // 113: v_interp_mov_f32_e32 v18, p10, attr4.x
	// 114: v_fma_mix_f32 v21, v0, v17, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v12 >> 16u))); v21 = U(r0); }
	if (ex) v17 = imov(4, 1, 2); // 115: v_interp_mov_f32_e32 v17, p0, attr4.y
	// 116: v_sub_f32_e32 v12, vcc_lo, v31
	if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v12 = U(r0); }
	// 117: v_mac_f32_e32 v5, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 118: v_fma_mix_f32 v23, 1.0, v18, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v13 >> 16u)))); v23 = U(r0); }
	// 119: v_fma_mix_f32 v18, 1.0, v18, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v13))); v18 = U(r0); }
	if (ex) v14 = imov(2, 3, 2); // 120: v_interp_mov_f32_e32 v14, p0, attr2.w
	// 121: v_mul_f32_e32 v6, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v6 = U(r0); }
	// 122: v_add_f32_e32 v34, s60, v5
	if (ex) { float r0 = esc_fadd(F(s60), F(v5)); v34 = U(r0); }
	// 123: v_fma_mix_f32 v23, v0, v23, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v13 >> 16u))); v23 = U(r0); }
	// 124: v_fma_mix_f32 v26, v0, v18, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v13)); v26 = U(r0); }
	if (ex) v18 = imov(4, 1, 1); // 125: v_interp_mov_f32_e32 v18, p20, attr4.y
	// 126: v_mac_f32_e32 v6, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 127: v_sub_f32_e32 v22, s60, v34
	if (ex) { float r0 = esc_fsub(F(s60), F(v34)); v22 = U(r0); }
	// 128: v_fma_mix_f32 v25, 1.0, v11, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v13 >> 16u)))); v25 = U(r0); }
	// 129: v_mac_f32_e32 v21, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 130: v_fma_mix_f32 v29, 1.0, v18, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v17))); v29 = U(r0); }
	// 131: v_fma_mix_f32 v19, 1.0, v11, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v13))); v19 = U(r0); }
	if (ex) v13 = imov(4, 1, 0); // 132: v_interp_mov_f32_e32 v13, p10, attr4.y
	// 133: v_mac_f32_e32 v6, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 134: v_mad_f32 v25, v1, v25, v23
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v23); v25 = U(r1); }
	// 135: v_fma_mix_f32 v33, 1.0, v18, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v17 >> 16u)))); v33 = U(r0); }
	// 136: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 137: v_fma_mix_f32 v28, 1.0, v13, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v17))); v28 = U(r0); }
	// 138: v_fma_mix_f32 v23, 1.0, v13, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v17 >> 16u)))); v23 = U(r0); }
	// 139: v_rsq_f32_e32 v24, v6
	if (ex) { v24 = U(inversesqrt(flush(F(v6)))); }
	// 141: v_subrev_f32_e32 v11, s28, v8
	if (ex) { float r0 = esc_fsub(F(v8), F(s28)); v11 = U(r0); }
	// 142: v_mul_f32_e32 v6, v21, v25
	if (ex) { float r0 = esc_fmul(F(v21), F(v25)); v6 = U(r0); }
	// 143: v_fma_mix_f32 v28, v0, v28, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32(v17)); v28 = U(r0); }
	// 144: v_fma_mix_f32 v23, v0, v23, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v17 >> 16u))); v23 = U(r0); }
	// 145: v_mul_f32_e32 v18, v24, v12
	if (ex) { float r0 = esc_fmul(F(v24), F(v12)); v18 = U(r0); }
	// 146: v_mul_f32_e32 v17, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v17 = U(r0); }
	// 147: v_fma_mix_f32 v20, 1.0, v27, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v14 >> 16u)))); v20 = U(r0); }
	// 148: v_add_f32_e32 v13, v8, v35
	if (ex) { float r0 = esc_fadd(F(v8), F(v35)); v13 = U(r0); }
	// 150: v_sub_f32_e32 v48, v8, v9
	if (ex) { float r0 = esc_fsub(F(v8), F(v9)); v48 = U(r0); }
	// 151: v_mul_f32_e32 v5, v26, v18
	if (ex) { float r0 = esc_fmul(F(v26), F(v18)); v5 = U(r0); }
	// 152: v_mul_f32_e32 v11, v38, v11
	if (ex) { float r0 = esc_fmul(F(v38), F(v11)); v11 = U(r0); }
	// 153: v_mul_f32_e32 v12, v24, v22
	if (ex) { float r0 = esc_fmul(F(v24), F(v22)); v12 = U(r0); }
	// 154: v_fma_mix_f32 v22, 1.0, v27, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v14))); v22 = U(r0); }
	// 155: v_mad_f32 v27, v1, v29, v28
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v28); v27 = U(r1); }
	if (ex) v29 = imov(2, 3, 1); // 156: v_interp_mov_f32_e32 v29, p20, attr2.w
	// 157: v_mac_f32_e32 v5, v17, v25
	if (ex) { precise float r0 = F(v17) * F(v25); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 158: v_mul_f32_sdwa v8, v16, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v16), F(v13)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 159: v_fma_mix_f32 v22, v0, v22, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v14)); v22 = U(r0); }
	// 160: v_subrev_f32_e32 v10, s48, v10
	if (ex) { float r0 = esc_fsub(F(v10), F(s48)); v10 = U(r0); }
	// 161: v_fma_mix_f32 v28, 1.0, v29, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v14))); v28 = U(r0); }
	// 162: v_fma_mix_f32 v29, 1.0, v29, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v14 >> 16u)))); v29 = U(r0); }
	// 163: v_mac_f32_e32 v5, v12, v27
	if (ex) { precise float r0 = F(v12) * F(v27); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 164: v_mul_f32_e32 v47, 2.0, v11
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v11)); v47 = U(r0); }
	// 165: v_mul_f32_e32 v13, s49, v10
	if (ex) { float r0 = esc_fmul(F(s49), F(v10)); v13 = U(r0); }
	// 166: v_mac_f32_e32 v22, v28, v1
	if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 167: v_mad_f32 v24, v1, v33, v23
	if (ex) { precise float r0 = F(v1) * F(v33); precise float r1 = r0 + F(v23); v24 = U(r1); }
	// 168: v_fma_mix_f32 v23, v0, v20, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v14 >> 16u))); v23 = U(r0); }
	// 169: v_cvt_f32_i32_e32 v33, v40
	if (ex) { v33 = U(float(int(v40))); }
	// 170: v_mul_f32_e32 v20, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v20 = U(r0); }
	// 171: v_mul_f32_e32 v14, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v14 = U(r0); }
	// 172: v_mac_f32_e64 v6, -v22, v26
	if (ex) { precise float r0 = (-F(v22)) * F(v26); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 173: v_mac_f32_e32 v23, v29, v1
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 174: v_mul_f32_e32 v19, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v19 = U(r0); }
	// 175: v_mac_f32_e32 v20, v17, v22
	if (ex) { precise float r0 = F(v17) * F(v22); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 176: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 177: v_mul_f32_e32 v28, v33, v6
	if (ex) { float r0 = esc_fmul(F(v33), F(v6)); v28 = U(r0); }
	// 178: v_mul_f32_e32 v29, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v29 = U(r0); }
	// 179: v_mac_f32_e64 v14, -v23, v25
	if (ex) { precise float r0 = (-F(v23)) * F(v25); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 180: v_sub_f32_e32 v6, v9, v39
	if (ex) { float r0 = esc_fsub(F(v9), F(v39)); v6 = U(r0); }
	// 181: v_subrev_f32_e32 v9, s46, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s46)); v9 = U(r0); }
	// 182: v_mac_f32_e32 v20, v12, v23
	if (ex) { precise float r0 = F(v12) * F(v23); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 183: v_mac_f32_e64 v29, -v21, v27
	if (ex) { precise float r0 = (-F(v21)) * F(v27); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 184: v_mov_b32_e32 v54, 0
	if (ex) { v54 = 0x00000000u; }
	// 185: v_mac_f32_e32 v6, v48, v8
	if (ex) { precise float r0 = F(v48) * F(v8); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 186: v_mul_f32_sdwa v42, s47, v9 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s47), F(v9)); float om = esc_fmul(r0, 2.0); v42 = U(om); }
	// 187: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 188: v_mul_f32_e32 v29, v33, v29
	if (ex) { float r0 = esc_fmul(F(v33), F(v29)); v29 = U(r0); }
	// 189: v_mul_f32_e32 v33, v33, v14
	if (ex) { float r0 = esc_fmul(F(v33), F(v14)); v33 = U(r0); }
	// 190: v_mad_f32 v10, -v15, v6, 1.0 clamp
	if (ex) { precise float r0 = (-F(v15)) * F(v6); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v10 = U(cl); }
	// 191: v_mad_f32 v48, 2.0, v11, -v42
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + (-F(v42)); v48 = U(r1); }
	// 192: v_mul_f32_e32 v11, v4, v42
	if (ex) { float r0 = esc_fmul(F(v4), F(v42)); v11 = U(r0); }
	// 193: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 194: v_mul_f32_e32 v14, v33, v18
	if (ex) { float r0 = esc_fmul(F(v33), F(v18)); v14 = U(r0); }
	// 195: v_mov_b32_e32 v55, 1.0
	if (ex) { v55 = 0x3f800000u; }
	// 196: v_mac_f32_e32 v42, v48, v8
	if (ex) { precise float r0 = F(v48) * F(v8); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 197: v_mad_f32 v18, v4, v47, -v11
	if (ex) { precise float r0 = F(v4) * F(v47); precise float r1 = r0 + (-F(v11)); v18 = U(r1); }
	// 198: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 199: v_mac_f32_e32 v14, v17, v29
	if (ex) { precise float r0 = F(v17) * F(v29); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 200: v_mul_f32_e32 v17, 2.0, v13
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v13)); v17 = U(r0); }
	// 201: v_mad_f32 v13, 2.0, v13, -v42
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + (-F(v42)); v13 = U(r1); }
	// 202: v_mac_f32_e32 v11, v18, v8
	if (ex) { precise float r0 = F(v18) * F(v8); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 203: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 204: v_mad_f32 v45, v28, v12, v14
	if (ex) { precise float r0 = F(v28) * F(v12); precise float r1 = r0 + F(v14); v45 = U(r1); }
	// 205: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 206: v_mac_f32_e32 v42, v13, v10
	if (ex) { precise float r0 = F(v13) * F(v10); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 207: v_mad_f32 v13, v4, v17, -v11
	if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + (-F(v11)); v13 = U(r1); }
	// 208: v_mad_f32 v12, v45, v45, v19
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v19); v12 = U(r1); }
	// 209: v_mac_f32_e32 v11, v13, v10
	if (ex) { precise float r0 = F(v13) * F(v10); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 210: v_mac_f32_e32 v12, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 211: v_rsq_f32_e32 v19, v12
	if (ex) { v19 = U(inversesqrt(flush(F(v12)))); }
	// 212: v_sub_f32_e32 v12, v32, v42
	if (ex) { float r0 = esc_fsub(F(v32), F(v42)); v12 = U(r0); }
	// 213: v_mul_f32_e32 v5, v19, v5
	if (ex) { float r0 = esc_fmul(F(v19), F(v5)); v5 = U(r0); }
	// 214: v_max_f32_e32 v13, 0, v12
	if (ex) { v13 = U(fmax_e(F(0x00000000u), F(v12))); }
	// 215: v_mad_f32 v14, v7, v12, 1.0 clamp
	if (ex) { precise float r0 = F(v7) * F(v12); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v14 = U(cl); }
	// 216: v_mul_f32_sdwa v12, s59, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s59), F(v12)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 217: v_mul_f32_e32 v17, s52, v13
	if (ex) { float r0 = esc_fmul(F(s52), F(v13)); v17 = U(r0); }
	// 218: v_mad_f32 v13, -0.5, v13, -v11
	if (ex) { precise float r0 = F(0xbf000000u) * F(v13); precise float r1 = r0 + (-F(v11)); v13 = U(r1); }
	// 219: v_mul_f32_e32 v17, 0xbfb8aa3b, v17
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v17)); v17 = U(r0); }
	// 220: v_exp_f32_e32 v17, v17
	if (ex) { v17 = U(exp2(flush(F(v17)))); }
	// 221: v_sub_f32_e32 v14, v14, v17
	if (ex) { float r0 = esc_fsub(F(v14), F(v17)); v14 = U(r0); }
	m106 = ex && (F(0xbf800000u) >= F(v14)); // 222: v_cmp_ge_f32_e32 vcc, -1.0, v14
	m50 = ex && (F(0x3f800000u) <= F(v14)); // 223: v_cmp_le_f32_sdwa s[50:51], 1.0, v14 src0_sel:DWORD src1_sel:DWORD
	// 224: v_fma_f32 v14, 0.5, v14, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v14), F(0x3f000000u)); v14 = U(r0); }
	m106 = m106 || m50; // 225: s_or_b64 vcc, vcc, s[50:51]
	// 226: v_cndmask_b32_e32 v12, v12, v14, vcc
	if (ex) { v12 = (m106 ? v14 : v12); }
	// 227: v_mac_f32_e32 v11, v13, v12
	if (ex) { precise float r0 = F(v13) * F(v12); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 228: v_mul_f32_sdwa v11, s57, v11 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s57), F(v11)); float om = esc_fmul(r0, 0.5); v11 = U(om); }
	// 229: v_mul_f32_sdwa v4, v19, -v11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v19), (-F(v11))); v4 = U(r0); }
	// 230: v_mad_f32 v17, v5, v11, v50
	if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v50); v17 = U(r1); }
	// 231: v_mad_f32 v18, v4, v45, v51
	if (ex) { precise float r0 = F(v4) * F(v45); precise float r1 = r0 + F(v51); v18 = U(r1); }
	// 232: v_mad_f32 v19, s45, v17, s30
	if (ex) { precise float r0 = F(s45) * F(v17); precise float r1 = r0 + F(s30); v19 = U(r1); }
	// 233: image_sample v[12:14], v[17:18], s[8:15], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v17), F(v18))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 234: v_mad_f32 v20, s56, v18, s31
	if (ex) { precise float r0 = F(s56) * F(v18); precise float r1 = r0 + F(s31); v20 = U(r1); }
	// 235: image_sample v[4:6], v[17:18], s[16:23], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v17), F(v18))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 236: image_sample v[9:11], v[19:20], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v19), F(v20))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 238: v_subrev_f32_e32 v47, s46, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s46)); v47 = U(r0); }
	// 239: v_sub_f32_e32 v39, v14, v39
	if (ex) { float r0 = esc_fsub(F(v14), F(v39)); v39 = U(r0); }
	// 241: v_subrev_f32_e32 v6, s48, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s48)); v6 = U(r0); }
	// 243: v_add_f32_e32 v48, v11, v35
	if (ex) { float r0 = esc_fadd(F(v11), F(v35)); v48 = U(r0); }
	// 244: v_subrev_f32_e32 v35, s28, v11
	if (ex) { float r0 = esc_fsub(F(v11), F(s28)); v35 = U(r0); }
	// 245: v_sub_f32_e32 v14, v11, v14
	if (ex) { float r0 = esc_fsub(F(v11), F(v14)); v14 = U(r0); }
	// 246: v_mul_f32_sdwa v11, s47, v47 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s47), F(v47)); float om = esc_fmul(r0, 2.0); v11 = U(om); }
	// 247: v_mul_f32_e32 v6, s49, v6
	if (ex) { float r0 = esc_fmul(F(s49), F(v6)); v6 = U(r0); }
	// 248: v_mul_f32_e32 v48, v16, v48
	if (ex) { float r0 = esc_fmul(F(v16), F(v48)); v48 = U(r0); }
	// 249: v_mul_f32_e32 v38, v38, v35
	if (ex) { float r0 = esc_fmul(F(v38), F(v35)); v38 = U(r0); }
	// 250: v_mul_f32_e32 v47, 2.0, v6
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v6)); v47 = U(r0); }
	// 251: v_max_f32_sdwa v16, 0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v48)), 0.0, 1.0); v16 = U(cl); }
	// 252: v_mad_f32 v35, 2.0, v38, -v11
	if (ex) { precise float r0 = F(0x40000000u) * F(v38); precise float r1 = r0 + (-F(v11)); v35 = U(r1); }
	m0 = ex && (F(s58) >= F(v48)); // 253: v_cmp_ge_f32_sdwa s[0:1], s58, v48 src0_sel:DWORD src1_sel:DWORD
	// 254: v_mul_f32_e32 v50, 2.0, v38
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v38)); v50 = U(r0); }
	// 255: v_mac_f32_e32 v39, v14, v16
	if (ex) { precise float r0 = F(v14) * F(v16); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 256: v_mad_f32 v35, v16, v35, v11
	if (ex) { precise float r0 = F(v16) * F(v35); precise float r1 = r0 + F(v11); v35 = U(r1); }
	// 257: v_cndmask_b32_e64 v16, v16, 0, s[0:1]
	if (ex) { v16 = (m0 ? 0x00000000u : v16); }
	// 258: v_mad_f32 v14, -v15, v39, 1.0 clamp
	if (ex) { precise float r0 = (-F(v15)) * F(v39); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v14 = U(cl); }
	// 259: v_mad_f32 v6, 2.0, v6, -v35
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + (-F(v35)); v6 = U(r1); }
	// 260: v_mul_f32_e32 v15, v15, v39
	if (ex) { float r0 = esc_fmul(F(v15), F(v39)); v15 = U(r0); }
	m2 = ex && (F(s54) <= F(v16)); // 261: v_cmp_le_f32_sdwa s[2:3], s54, v16 src0_sel:DWORD src1_sel:DWORD
	// 262: v_mac_f32_e32 v35, v6, v14
	if (ex) { precise float r0 = F(v6) * F(v14); precise float r1 = r0 + F(v35); v35 = U(r1); }
	m4 = ex && (F(s54) <= F(v15)); // 263: v_cmp_le_f32_sdwa s[4:5], s54, v15 src0_sel:DWORD src1_sel:DWORD
	// 264: v_cndmask_b32_e64 v48, v16, 1.0, s[2:3]
	if (ex) { v48 = (m2 ? 0x3f800000u : v16); }
	// 265: v_sub_f32_e32 v15, v32, v35
	if (ex) { float r0 = esc_fsub(F(v32), F(v35)); v15 = U(r0); }
	// 266: v_cndmask_b32_e64 v14, v14, 0, s[4:5]
	if (ex) { v14 = (m4 ? 0x00000000u : v14); }
	// 267: v_mad_f32 v6, v7, v15, 1.0 clamp
	if (ex) { precise float r0 = F(v7) * F(v15); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v6 = U(cl); }
	// 268: v_max_f32_e32 v15, 0, v15
	if (ex) { v15 = U(fmax_e(F(0x00000000u), F(v15))); }
	m6 = ex && (F(s54) <= F(v14)); // 269: v_cmp_le_f32_sdwa s[6:7], s54, v14 src0_sel:DWORD src1_sel:DWORD
	// 270: v_cndmask_b32_e64 v7, v14, 1.0, s[6:7]
	if (ex) { v7 = (m6 ? 0x3f800000u : v14); }
	// 271: v_mul_f32_e32 v14, s52, v15
	if (ex) { float r0 = esc_fmul(F(s52), F(v15)); v14 = U(r0); }
	m8 = ex && (F(s54) <= F(v7)); // 272: v_cmp_le_f32_sdwa s[8:9], s54, v7 src0_sel:DWORD src1_sel:DWORD
	// 273: v_mul_f32_e32 v14, 0xbfb8aa3b, v14
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v14)); v14 = U(r0); }
	// 274: v_cndmask_b32_e64 v39, v7, 1.0, s[8:9]
	if (ex) { v39 = (m8 ? 0x3f800000u : v7); }
	// 275: v_exp_f32_e32 v7, v14
	if (ex) { v7 = U(exp2(flush(F(v14)))); }
	// 276: v_sub_f32_e32 v38, v6, v7
	if (ex) { float r0 = esc_fsub(F(v6), F(v7)); v38 = U(r0); }
	m106 = ex && !(F(v38) <= F(s55)); // 277: v_cmp_nle_f32_sdwa vcc, v38, s55 src0_sel:DWORD src1_sel:DWORD
	// 278: v_fma_f32 v6, 0.5, v38, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v38), F(0x3f000000u)); v6 = U(r0); }
	// 279: v_cndmask_b32_e32 v6, 0, v6, vcc
	if (ex) { v6 = (m106 ? v6 : 0x00000000u); }
	m10 = ex && (F(s54) <= F(v6)); // 280: v_cmp_le_f32_sdwa s[10:11], s54, v6 src0_sel:DWORD src1_sel:DWORD
	// 281: v_cndmask_b32_e64 v6, v6, 1.0, s[10:11]
	if (ex) { v6 = (m10 ? 0x3f800000u : v6); }
	m12 = ex && (F(s54) <= F(v6)); // 282: v_cmp_le_f32_sdwa s[12:13], s54, v6 src0_sel:DWORD src1_sel:DWORD
	// 283: v_cndmask_b32_e64 v6, v6, 1.0, s[12:13]
	if (ex) { v6 = (m12 ? 0x3f800000u : v6); }
	m106 = ex && (F(0x3f733333u) <= F(v6)); // 284: v_cmp_le_f32_e32 vcc, 0x3f733333, v6
	// 285: v_cndmask_b32_sdwa v35, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v35 = (m106 ? 0x3f800000u : v6); }
	m106 = m106 || m4; // 286: s_or_b64 vcc, vcc, s[4:5]
	// 287: v_cndmask_b32_sdwa v49, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v49 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m8 || m0; // 288: s_or_b64 vcc, s[8:9], s[0:1]
	m106 = m12 || m106; // 289: s_or_b64 vcc, s[12:13], vcc
	// 290: v_cndmask_b32_sdwa v52, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v52 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m6 || m2; // 291: s_or_b64 vcc, s[6:7], s[2:3]
	m106 = !(m10 || m106); // 292: s_nor_b64 vcc, s[10:11], vcc
	m106 = ex; ex = ex && m106; // 293: s_and_saveexec_b64 vcc, vcc
	// 295: s_load_dwordx4 s[8:11], s[36:37], 0x20
	s8 = ubo(22);
	s9 = ubo(23);
	s10 = ubo(24);
	// 298: image_sample v[6:8], v[17:18], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v17), F(v18))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 300: v_mul_f32_e32 v55, s8, v6
	if (ex) { float r0 = esc_fmul(F(s8), F(v6)); v55 = U(r0); }
	// 301: v_mul_f32_e32 v40, s9, v7
	if (ex) { float r0 = esc_fmul(F(s9), F(v7)); v40 = U(r0); }
	// 302: v_mul_f32_e32 v44, s10, v8
	if (ex) { float r0 = esc_fmul(F(s10), F(v8)); v44 = U(r0); }
	// 305: image_sample v[6:8], v[17:18], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v17), F(v18))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 306: v_mov_b32_e32 v37, v13
	if (ex) { v37 = v13; }
	// 307: v_mov_b32_e32 v46, v12
	if (ex) { v46 = v12; }
	// 308: v_mov_b32_e32 v36, v11
	if (ex) { v36 = v11; }
	// 310: v_mad_f32 v54, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v54 = U(r1); }
	// 311: v_mad_f32 v43, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 312: v_mul_f32_e32 v6, v54, v54
	if (ex) { float r0 = esc_fmul(F(v54), F(v54)); v6 = U(r0); }
	// 313: v_mac_f32_e32 v6, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 314: v_sub_f32_e32 v6, 1.0, v6
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
	// 315: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 316: v_sqrt_f32_e32 v41, v6
	if (ex) { v41 = U(sqrt(flush(F(v6)))); }
	ex = m106; // 317: s_mov_b64 exec, vcc
	// 318: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 319: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 320: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 321: v_mov_b32_e32 v51, 0x3f4ccccd
	if (ex) { v51 = 0x3f4ccccdu; }
	// 322: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 323: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 324: v_mov_b32_e32 v53, 1.0
	if (ex) { v53 = 0x3f800000u; }
	// 325: v_mov_b32_e32 v14, 1.0
	if (ex) { v14 = 0x3f800000u; }
	// 326: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 327: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	ex = ex && (0x00000000u != v52); // 328: v_cmpx_ne_u32_e32 0, v52
	// 332: image_sample v[14:16], v[19:20], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v19), F(v20))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 335: image_sample v[11:13], v[19:20], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 336: v_mov_b32_e32 v6, v50
	if (ex) { v6 = v50; }
	// 337: v_mov_b32_e32 v7, v10
	if (ex) { v7 = v10; }
	// 338: v_mov_b32_e32 v51, v9
	if (ex) { v51 = v9; }
	// 340: v_mad_f32 v11, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v11 = U(r1); }
	// 341: v_mad_f32 v12, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v12 = U(r1); }
	// 342: v_mul_f32_e32 v9, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v9 = U(r0); }
	// 343: v_mac_f32_e32 v9, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 344: v_sub_f32_e32 v9, 1.0, v9
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); v9 = U(r0); }
	// 345: v_max_f32_e32 v9, 0, v9
	if (ex) { v9 = U(fmax_e(F(0x00000000u), F(v9))); }
	// 346: v_sqrt_f32_e32 v53, v9
	if (ex) { v53 = U(sqrt(flush(F(v9)))); }
	ex = m106; // 347: s_mov_b64 exec, vcc
	// 348: v_sub_f32_e32 v11, v11, v54
	if (ex) { float r0 = esc_fsub(F(v11), F(v54)); v11 = U(r0); }
	// 349: v_sub_f32_e32 v12, v12, v43
	if (ex) { float r0 = esc_fsub(F(v12), F(v43)); v12 = U(r0); }
	// 350: v_sub_f32_e32 v19, v53, v41
	if (ex) { float r0 = esc_fsub(F(v53), F(v41)); v19 = U(r0); }
	// 351: v_sub_f32_e32 v9, v14, v55
	if (ex) { float r0 = esc_fsub(F(v14), F(v55)); v9 = U(r0); }
	// 352: v_sub_f32_e32 v10, v15, v40
	if (ex) { float r0 = esc_fsub(F(v15), F(v40)); v10 = U(r0); }
	// 353: v_mac_f32_e32 v54, v11, v48
	if (ex) { precise float r0 = F(v11) * F(v48); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 354: v_mac_f32_e32 v43, v12, v48
	if (ex) { precise float r0 = F(v12) * F(v48); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 355: v_mac_f32_e32 v41, v19, v48
	if (ex) { precise float r0 = F(v19) * F(v48); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 356: v_sub_f32_e32 v12, v16, v44
	if (ex) { float r0 = esc_fsub(F(v16), F(v44)); v12 = U(r0); }
	// 357: v_sub_f32_e32 v13, v13, v8
	if (ex) { float r0 = esc_fsub(F(v13), F(v8)); v13 = U(r0); }
	// 358: v_mul_f32_e32 v15, v54, v54
	if (ex) { float r0 = esc_fmul(F(v54), F(v54)); v15 = U(r0); }
	// 359: v_sub_f32_e32 v14, v51, v46
	if (ex) { float r0 = esc_fsub(F(v51), F(v46)); v14 = U(r0); }
	// 360: v_sub_f32_e32 v7, v7, v37
	if (ex) { float r0 = esc_fsub(F(v7), F(v37)); v7 = U(r0); }
	// 361: v_sub_f32_e32 v6, v6, v36
	if (ex) { float r0 = esc_fsub(F(v6), F(v36)); v6 = U(r0); }
	// 362: v_mad_f32 v50, v48, v10, v40
	if (ex) { precise float r0 = F(v48) * F(v10); precise float r1 = r0 + F(v40); v50 = U(r1); }
	// 363: v_mad_f32 v10, v48, v12, v44
	if (ex) { precise float r0 = F(v48) * F(v12); precise float r1 = r0 + F(v44); v10 = U(r1); }
	// 364: v_mad_f32 v13, v48, v13, v8
	if (ex) { precise float r0 = F(v48) * F(v13); precise float r1 = r0 + F(v8); v13 = U(r1); }
	// 365: v_mad_f32 v51, v48, v14, v46
	if (ex) { precise float r0 = F(v48) * F(v14); precise float r1 = r0 + F(v46); v51 = U(r1); }
	// 366: v_mad_f32 v52, v48, v7, v37
	if (ex) { precise float r0 = F(v48) * F(v7); precise float r1 = r0 + F(v37); v52 = U(r1); }
	// 367: v_mad_f32 v53, v48, v6, v36
	if (ex) { precise float r0 = F(v48) * F(v6); precise float r1 = r0 + F(v36); v53 = U(r1); }
	// 368: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 369: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 370: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 371: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 372: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 373: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 374: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 375: v_mov_b32_e32 v42, 1.0
	if (ex) { v42 = 0x3f800000u; }
	// 376: v_mac_f32_e32 v55, v9, v48
	if (ex) { precise float r0 = F(v9) * F(v48); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 377: v_mad_f32 v9, v43, v43, v15
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v15); v9 = U(r1); }
	// 378: v_mac_f32_e32 v9, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 379: v_rsq_f32_e32 v40, v9
	if (ex) { v40 = U(inversesqrt(flush(F(v9)))); }
	// 380: v_mul_f32_e32 v45, v40, v54
	if (ex) { float r0 = esc_fmul(F(v40), F(v54)); v45 = U(r0); }
	// 381: v_mul_f32_e32 v46, v40, v43
	if (ex) { float r0 = esc_fmul(F(v40), F(v43)); v46 = U(r0); }
	// 382: v_mul_f32_e32 v48, v40, v41
	if (ex) { float r0 = esc_fmul(F(v40), F(v41)); v48 = U(r0); }
	// 383: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 384: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	ex = ex && (0x00000000u != v49); // 385: v_cmpx_ne_u32_e32 0, v49
	// 387: s_load_dwordx4 s[8:11], s[36:37], 0x80
	s8 = ubo(25);
	s9 = ubo(26);
	s10 = ubo(27);
	// 390: image_sample v[6:8], v[17:18], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v17), F(v18))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 392: v_mul_f32_e32 v42, s8, v6
	if (ex) { float r0 = esc_fmul(F(s8), F(v6)); v42 = U(r0); }
	// 393: v_mul_f32_e32 v43, s9, v7
	if (ex) { float r0 = esc_fmul(F(s9), F(v7)); v43 = U(r0); }
	// 394: v_mul_f32_e32 v41, s10, v8
	if (ex) { float r0 = esc_fmul(F(s10), F(v8)); v41 = U(r0); }
	// 397: image_sample v[6:8], v[17:18], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v17), F(v18))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 398: v_mov_b32_e32 v19, v47
	if (ex) { v19 = v47; }
	// 399: v_mov_b32_e32 v36, v5
	if (ex) { v36 = v5; }
	// 400: v_mov_b32_e32 v37, v4
	if (ex) { v37 = v4; }
	// 402: v_mad_f32 v6, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
	// 403: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 404: v_mul_f32_e32 v4, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v4 = U(r0); }
	// 405: v_mac_f32_e32 v4, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 406: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 407: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 408: v_sqrt_f32_e32 v44, v4
	if (ex) { v44 = U(sqrt(flush(F(v4)))); }
	ex = m106; // 409: s_mov_b64 exec, vcc
	m24 = m106; // 410: s_mov_b64 s[24:25], vcc
	// 411: v_sub_f32_e32 v4, v6, v45
	if (ex) { float r0 = esc_fsub(F(v6), F(v45)); v4 = U(r0); }
	// 412: v_sub_f32_e32 v5, v7, v46
	if (ex) { float r0 = esc_fsub(F(v7), F(v46)); v5 = U(r0); }
	// 413: v_sub_f32_e32 v17, v44, v48
	if (ex) { float r0 = esc_fsub(F(v44), F(v48)); v17 = U(r0); }
	// 414: v_sub_f32_e32 v7, v42, v55
	if (ex) { float r0 = esc_fsub(F(v42), F(v55)); v7 = U(r0); }
	// 415: v_sub_f32_e32 v6, v43, v50
	if (ex) { float r0 = esc_fsub(F(v43), F(v50)); v6 = U(r0); }
	// 416: v_mac_f32_e32 v45, v4, v39
	if (ex) { precise float r0 = F(v4) * F(v39); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 417: v_mac_f32_e32 v46, v5, v39
	if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 418: v_mac_f32_e32 v48, v17, v39
	if (ex) { precise float r0 = F(v17) * F(v39); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 419: v_sub_f32_e32 v20, v41, v10
	if (ex) { float r0 = esc_fsub(F(v41), F(v10)); v20 = U(r0); }
	// 420: v_sub_f32_e32 v40, v8, v13
	if (ex) { float r0 = esc_fsub(F(v8), F(v13)); v40 = U(r0); }
	// 421: v_mul_f32_e32 v4, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v4 = U(r0); }
	// 422: v_sub_f32_e32 v37, v37, v51
	if (ex) { float r0 = esc_fsub(F(v37), F(v51)); v37 = U(r0); }
	// 423: v_sub_f32_e32 v8, v36, v52
	if (ex) { float r0 = esc_fsub(F(v36), F(v52)); v8 = U(r0); }
	// 424: v_sub_f32_e32 v18, v19, v53
	if (ex) { float r0 = esc_fsub(F(v19), F(v53)); v18 = U(r0); }
	// 425: v_mad_f32 v9, v39, v7, v55
	if (ex) { precise float r0 = F(v39) * F(v7); precise float r1 = r0 + F(v55); v9 = U(r1); }
	// 426: v_mac_f32_e32 v4, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 427: v_mad_f32 v44, v39, v40, v13
	if (ex) { precise float r0 = F(v39) * F(v40); precise float r1 = r0 + F(v13); v44 = U(r1); }
	// 428: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 429: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 430: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 431: v_mac_f32_e32 v4, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 432: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 433: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 434: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 435: v_mac_f32_e32 v50, v6, v39
	if (ex) { precise float r0 = F(v6) * F(v39); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 436: v_rsq_f32_e32 v14, v4
	if (ex) { v14 = U(inversesqrt(flush(F(v4)))); }
	// 437: v_mac_f32_e32 v10, v20, v39
	if (ex) { precise float r0 = F(v20) * F(v39); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 438: v_mac_f32_e32 v51, v37, v39
	if (ex) { precise float r0 = F(v37) * F(v39); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 439: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 440: v_mac_f32_e32 v52, v8, v39
	if (ex) { precise float r0 = F(v8) * F(v39); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 441: v_mul_f32_e32 v19, v14, v45
	if (ex) { float r0 = esc_fmul(F(v14), F(v45)); v19 = U(r0); }
	// 442: v_mul_f32_e32 v41, v14, v46
	if (ex) { float r0 = esc_fmul(F(v14), F(v46)); v41 = U(r0); }
	// 443: v_mul_f32_e32 v42, v14, v48
	if (ex) { float r0 = esc_fmul(F(v14), F(v48)); v42 = U(r0); }
	// 444: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 445: v_mac_f32_e32 v53, v18, v39
	if (ex) { precise float r0 = F(v18) * F(v39); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 446: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	ex = ex && (F(0xbf666666u) < F(v38)); // 447: v_cmpx_lt_f32_e32 0xbf666666, v38
	// 449: v_mov_b32_e32 v36, v32
	if (ex) { v36 = v32; }
	// 450: s_load_dwordx4 s[8:11], s[38:39], 0x660
	s8 = ubo(28);
	s9 = ubo(29);
	s10 = ubo(30);
	s11 = ubo(31);
	// 451: s_load_dwordx4 s[12:15], s[38:39], 0x640
	s12 = ubo(32);
	s13 = ubo(33);
	s14 = ubo(34);
	s15 = ubo(35);
	// 454: s_load_dwordx2 vcc, s[36:37], 0xd4
	s106 = ubo(36);
	s107 = ubo(37);
	// 455: s_load_dwordx4 s[20:23], s[36:37], 0xc0
	s20 = ubo(38);
	s21 = ubo(39);
	s22 = ubo(40);
	// 456: v_mov_b32_e32 v8, 0xbe4ccccc
	if (ex) { v8 = 0xbe4cccccu; }
	// 458: v_mad_f32 v4, s10, v34, s11
	if (ex) { precise float r0 = F(s10) * F(v34); precise float r1 = r0 + F(s11); v4 = U(r1); }
	// 459: v_mad_f32 v5, s14, v34, s15
	if (ex) { precise float r0 = F(s14) * F(v34); precise float r1 = r0 + F(s15); v5 = U(r1); }
	// 460: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 461: v_mov_b32_e32 v43, s20
	if (ex) { v43 = s20; }
	// 462: v_mov_b32_e32 v16, s21
	if (ex) { v16 = s21; }
	// 463: v_mad_f32 v6, s9, v30, v4
	if (ex) { precise float r0 = F(s9) * F(v30); precise float r1 = r0 + F(v4); v6 = U(r1); }
	// 464: v_mad_f32 v4, s13, v30, v5
	if (ex) { precise float r0 = F(s13) * F(v30); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 465: v_mov_b32_e32 v15, s22
	if (ex) { v15 = s22; }
	// 466: v_mac_f32_e32 v6, s8, v31
	if (ex) { precise float r0 = F(s8) * F(v31); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 467: v_mac_f32_e32 v4, s12, v31
	if (ex) { precise float r0 = F(s12) * F(v31); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 468: image_sample v[4:5], [v4, v6], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v4), F(v6))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 470: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 471: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 472: v_mul_f32_e32 v31, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v31 = U(r0); }
	// 473: v_mul_f32_e32 v30, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v30 = U(r0); }
	// 474: v_bfi_b32 v4, 0x80000000, v4, v31
	if (ex) { v4 = ((0x80000000u & v4) | (~0x80000000u & v31)); }
	// 475: v_bfi_b32 v5, 0x80000000, v5, v30
	if (ex) { v5 = ((0x80000000u & v5) | (~0x80000000u & v30)); }
	// 476: v_mul_f32_e32 v4, vcc_hi, v4
	if (ex) { float r0 = esc_fmul(F(s107), F(v4)); v4 = U(r0); }
	// 477: v_mul_f32_e32 v5, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v5 = U(r0); }
	// 478: v_mul_f32_e32 v30, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v30 = U(r0); }
	// 479: v_mac_f32_e32 v30, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 480: v_add_f32_e32 v30, 1.0, v30
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v30)); v30 = U(r0); }
	// 481: v_rsq_f32_e32 v39, v30
	if (ex) { v39 = U(inversesqrt(flush(F(v30)))); }
	// 482: v_mul_f32_e32 v40, v39, v4
	if (ex) { float r0 = esc_fmul(F(v39), F(v4)); v40 = U(r0); }
	// 483: v_mul_f32_e32 v37, v39, v5
	if (ex) { float r0 = esc_fmul(F(v39), F(v5)); v37 = U(r0); }
	ex = m24; // 484: s_mov_b64 exec, s[24:25]
	s2 = 0x42c80000u; // 485: s_mov_b32 s2, 0x42c80000
	// 486: v_mad_f32 v31, v40, v26, -v19
	if (ex) { precise float r0 = F(v40) * F(v26); precise float r1 = r0 + (-F(v19)); v31 = U(r1); }
	// 487: v_sub_f32_e32 v30, v36, v53
	if (ex) { float r0 = esc_fsub(F(v36), F(v53)); v30 = U(r0); }
	m0 = ex && (F(0x00000000u) >= F(v35)); // 488: v_cmp_ge_f32_sdwa s[0:1], 0, v35 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x3f800000u) <= F(v35)); // 489: v_cmp_le_f32_e32 vcc, 1.0, v35
	// 490: v_mad_f32 v32, v40, v33, -v41
	if (ex) { precise float r0 = F(v40) * F(v33); precise float r1 = r0 + (-F(v41)); v32 = U(r1); }
	// 491: v_mac_f32_e32 v31, v25, v39
	if (ex) { precise float r0 = F(v25) * F(v39); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 492: v_mul_f32_sdwa v5, s2, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v30)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 493: v_mad_f32 v34, v40, v21, -v42
	if (ex) { precise float r0 = F(v40) * F(v21); precise float r1 = r0 + (-F(v42)); v34 = U(r1); }
	m0 = m0 || m106; // 494: s_or_b64 s[0:1], s[0:1], vcc
	// 495: v_mac_f32_e32 v32, v29, v39
	if (ex) { precise float r0 = F(v29) * F(v39); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 496: v_mac_f32_e32 v31, v27, v37
	if (ex) { precise float r0 = F(v27) * F(v37); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 497: v_cndmask_b32_e64 v4, v5, v35, s[0:1]
	if (ex) { v4 = (m0 ? v35 : v5); }
	s106 = 0xbe800000u; // 498: s_mov_b32 vcc_lo, 0xbe800000
	// 499: v_mac_f32_e32 v34, v22, v39
	if (ex) { precise float r0 = F(v22) * F(v39); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 500: v_mad_f32 v20, 0x3fa00000, v51, vcc_lo clamp
	if (ex) { precise float r0 = F(0x3fa00000u) * F(v51); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 501: v_mac_f32_e32 v32, v28, v37
	if (ex) { precise float r0 = F(v28) * F(v37); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 502: v_mac_f32_e32 v19, v31, v4
	if (ex) { precise float r0 = F(v31) * F(v4); precise float r1 = r0 + F(v19); v19 = U(r1); }
	s106 = 0x3f400000u; // 503: s_mov_b32 vcc_lo, 0x3f400000
	// 504: v_mac_f32_e32 v34, v23, v37
	if (ex) { precise float r0 = F(v23) * F(v37); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 505: v_madak_f32 v37, vcc_lo, v20, 0x3e800000
	if (ex) { precise float r0 = F(s106) * F(v20); precise float r1 = r0 + F(0x3e800000u); v37 = U(r1); }
	// 506: v_mac_f32_e32 v41, v32, v4
	if (ex) { precise float r0 = F(v32) * F(v4); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 507: v_mul_f32_e32 v36, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v36 = U(r0); }
	// 508: v_max_f32_e32 v18, 0, v30
	if (ex) { v18 = U(fmax_e(F(0x00000000u), F(v30))); }
	// 509: v_mac_f32_e32 v42, v34, v4
	if (ex) { precise float r0 = F(v34) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 510: v_mul_f32_e32 v17, s53, v37
	if (ex) { float r0 = esc_fmul(F(s53), F(v37)); v17 = U(r0); }
	// 511: s_load_dword vcc_hi, s[36:37], 0xe8
	s107 = ubo(41);
	// 512: v_mac_f32_e32 v36, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 513: v_mul_f32_e32 v37, s52, v18
	if (ex) { float r0 = esc_fmul(F(s52), F(v18)); v37 = U(r0); }
	// 514: v_interp_p1_f32_e32 v18, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 515: v_max_f32_e32 v34, 0x3c23d70a, v17
	if (ex) { v34 = U(fmax_e(F(0x3c23d70au), F(v17))); }
	s2 = 0x3f866666u; // 516: s_mov_b32 s2, 0x3f866666
	// 517: v_mac_f32_e32 v36, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 518: v_mul_f32_e32 v38, 0xbfb8aa3b, v37
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v37)); v38 = U(r0); }
	if (ex) v18 = iattr(1, 0); // 519: v_interp_p2_f32_e32 v18, v1, attr1.x
	// 520: v_rcp_f32_e32 v37, v34
	if (ex) { v37 = U((1.0 / flush(F(v34)))); }
	// 521: v_interp_p1_f32_e32 v17, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 522: v_rsq_f32_e32 v34, v36
	if (ex) { v34 = U(inversesqrt(flush(F(v36)))); }
	// 523: v_exp_f32_e32 v36, v38
	if (ex) { v36 = U(exp2(flush(F(v38)))); }
	// 524: v_interp_p1_f32_e32 v0, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 525: v_mul_f32_sdwa v38, -v30, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v30)), F(v37)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 526: s_load_dword vcc_lo, s[36:37], 0xf0
	s106 = ubo(42);
	// 527: v_mul_f32_e32 v37, v34, v19
	if (ex) { float r0 = esc_fmul(F(v34), F(v19)); v37 = U(r0); }
	// 528: v_mul_f32_e32 v30, v34, v41
	if (ex) { float r0 = esc_fmul(F(v34), F(v41)); v30 = U(r0); }
	// 529: v_mul_f32_e32 v19, v34, v42
	if (ex) { float r0 = esc_fmul(F(v34), F(v42)); v19 = U(r0); }
	// 530: v_mad_f32 v32, -v38, v38, 1.0
	if (ex) { precise float r0 = (-F(v38)) * F(v38); precise float r1 = r0 + F(0x3f800000u); v32 = U(r1); }
	// 531: v_sub_f32_sdwa v31, s2, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s2), F(v36)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 532: v_mul_f32_e32 v26, v26, v37
	if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v26 = U(r0); }
	// 533: v_mul_f32_e32 v34, v25, v37
	if (ex) { float r0 = esc_fmul(F(v25), F(v37)); v34 = U(r0); }
	// 534: v_mul_f32_e32 v36, v27, v37
	if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v36 = U(r0); }
	// 536: v_add_f32_sdwa v25, -1.0, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s107)); v25 = U(r0); }
	// 537: v_cndmask_b32_e64 v27, v32, v35, s[0:1]
	if (ex) { v27 = (m0 ? v35 : v32); }
	// 538: v_mad_f32 v32, v33, v30, v26
	if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v26); v32 = U(r1); }
	// 539: v_mac_f32_e32 v34, v30, v29
	if (ex) { precise float r0 = F(v30) * F(v29); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 540: v_mac_f32_e32 v36, v30, v28
	if (ex) { precise float r0 = F(v30) * F(v28); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 541: v_mul_f32_e32 v28, v5, v31
	if (ex) { float r0 = esc_fmul(F(v5), F(v31)); v28 = U(r0); }
	// 542: v_mul_f32_e32 v27, v27, v20
	if (ex) { float r0 = esc_fmul(F(v27), F(v20)); v27 = U(r0); }
	// 543: v_mac_f32_e32 v32, v19, v21
	if (ex) { precise float r0 = F(v19) * F(v21); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 544: v_mac_f32_e32 v34, v19, v22
	if (ex) { precise float r0 = F(v19) * F(v22); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 545: v_mac_f32_e32 v36, v19, v23
	if (ex) { precise float r0 = F(v19) * F(v23); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 546: v_sub_f32_e32 v26, vcc_lo, v51
	if (ex) { float r0 = esc_fsub(F(s106), F(v51)); v26 = U(r0); }
	// 547: v_rcp_f32_e32 v29, v18
	if (ex) { v29 = U((1.0 / flush(F(v18)))); }
	// 548: v_mul_f32_e32 v5, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v5 = U(r0); }
	if (ex) v17 = iattr(0, 3); // 549: v_interp_p2_f32_e32 v17, v1, attr0.w
	if (ex) v0 = iattr(0, 2); // 550: v_interp_p2_f32_e32 v0, v1, attr0.z
	// 551: v_mad_f32 v18, v27, v25, 1.0
	if (ex) { precise float r0 = F(v27) * F(v25); precise float r1 = r0 + F(0x3f800000u); v18 = U(r1); }
	// 552: v_cndmask_b32_e64 v1, v28, v35, s[0:1]
	if (ex) { v1 = (m0 ? v35 : v28); }
	// 553: v_mac_f32_e32 v5, v34, v34
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 554: v_mad_f32 v27, v27, v26, v51
	if (ex) { precise float r0 = F(v27) * F(v26); precise float r1 = r0 + F(v51); v27 = U(r1); }
	// 555: v_mul_f32_e32 v26, v29, v17
	if (ex) { float r0 = esc_fmul(F(v29), F(v17)); v26 = U(r0); }
	// 556: v_mul_f32_e32 v17, v29, v0
	if (ex) { float r0 = esc_fmul(F(v29), F(v0)); v17 = U(r0); }
	// 557: v_mul_f32_e32 v19, v50, v18
	if (ex) { float r0 = esc_fmul(F(v50), F(v18)); v19 = U(r0); }
	// 558: v_mac_f32_e32 v5, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 559: v_sub_f32_e32 v29, v12, v27
	if (ex) { float r0 = esc_fsub(F(v12), F(v27)); v29 = U(r0); }
	// 560: v_mad_f32 v0, -0.5, v26, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 561: v_mad_f32 v17, 0.5, v17, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 562: v_mac_f32_e64 v43, v18, -v9
	if (ex) { precise float r0 = F(v18) * (-F(v9)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 563: v_rsq_f32_e32 v25, v5
	if (ex) { v25 = U(inversesqrt(flush(F(v5)))); }
	// 564: v_mul_f32_e32 v9, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v9 = U(r0); }
	// 565: v_mac_f32_e64 v16, v18, -v50
	if (ex) { precise float r0 = F(v18) * (-F(v50)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 566: v_mac_f32_e64 v15, v18, -v10
	if (ex) { precise float r0 = F(v18) * (-F(v10)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 567: v_mul_f32_e32 v10, v10, v18
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); v10 = U(r0); }
	// 568: v_mul_f32_e32 v12, v25, v32
	if (ex) { float r0 = esc_fmul(F(v25), F(v32)); v12 = U(r0); }
	// 569: v_mul_f32_e32 v14, v25, v36
	if (ex) { float r0 = esc_fmul(F(v25), F(v36)); v14 = U(r0); }
	// 570: v_mul_f32_e32 v11, v25, v34
	if (ex) { float r0 = esc_fmul(F(v25), F(v34)); v11 = U(r0); }
	// 571: v_add_f32_e32 v18, v1, v52
	if (ex) { float r0 = esc_fadd(F(v1), F(v52)); v18 = U(r0); }
	// 572: s_load_dwordx2 vcc, s[38:39], 0x2a8
	s106 = ubo(43);
	s107 = ubo(44);
	// 573: v_mad_f32 v5, |v25|, |v34|, |v12|
	if (ex) { precise float r0 = abs(F(v25)) * abs(F(v34)); precise float r1 = r0 + abs(F(v12)); v5 = U(r1); }
	// 575: v_mad_f32 v0, v3, vcc_hi, -v0
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 576: v_mad_f32 v3, v4, v8, 0.5
	if (ex) { precise float r0 = F(v4) * F(v8); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 577: v_mad_f32 v17, vcc_lo, v2, -v17
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v17)); v17 = U(r1); }
	// 578: v_mac_f32_e32 v9, v43, v1
	if (ex) { precise float r0 = F(v43) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 579: v_mac_f32_e64 v5, |v36|, |v25|
	if (ex) { precise float r0 = abs(F(v36)) * abs(F(v25)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 580: v_mac_f32_e32 v19, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 581: v_mac_f32_e32 v10, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 582: v_mac_f32_e32 v27, v29, v4
	if (ex) { precise float r0 = F(v29) * F(v4); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 583: v_mac_f32_e64 v18, -v52, v1
	if (ex) { precise float r0 = (-F(v52)) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 584: v_rcp_f32_e32 v8, v5
	if (ex) { v8 = U((1.0 / flush(F(v5)))); }
	// 585: v_mac_f32_e64 v44, -v44, v4
	if (ex) { precise float r0 = (-F(v44)) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 586: v_mul_f32_e32 v6, v8, v14
	if (ex) { float r0 = esc_fmul(F(v8), F(v14)); v6 = U(r0); }
	// 587: v_mul_f32_e32 v12, v8, v12
	if (ex) { float r0 = esc_fmul(F(v8), F(v12)); v12 = U(r0); }
	// 588: v_mul_f32_e32 v8, v8, v11
	if (ex) { float r0 = esc_fmul(F(v8), F(v11)); v8 = U(r0); }
	// 589: v_mov_b32_e32 v4, v12
	if (ex) { v4 = v12; }
	ex = ex && !(F(v6) >= F(0x00000000u)); // 590: v_cmpx_nge_f32_sdwa v6, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 592: v_cmp_le_f32_e32 vcc, 0, v12
	// 593: v_add_f32_sdwa v4, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v4 = U(r0); }
	// 594: v_add_f32_sdwa v6, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v6 = U(r0); }
	// 595: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v8)); // 596: v_cmp_le_f32_e32 vcc, 0, v8
	// 597: v_cndmask_b32_sdwa v8, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v6))) : v6); }
	ex = m24; // 598: s_mov_b64 exec, s[24:25]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 599: s_bfm_b32 vcc_lo, 4, 20
	// 600: v_max_f32_sdwa v6, 0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v24)), 0.0, 1.0); v6 = U(cl); }
	// 601: v_fma_f32 v11, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 602: v_log_f32_sdwa v12, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v10))))); }
	// 603: v_max_f32_sdwa v8, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v8 = U(cl); }
	// 604: v_log_f32_sdwa v3, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v19))))); }
	// 605: v_mad_f32 v10, 0x41700000, v6, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 606: v_mad_f32 v13, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 607: v_mul_f32_e32 v11, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v11 = U(r0); }
	// 608: v_add_f32_sdwa v6, |v21|, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v21)), abs(F(v22))); v6 = U(r0); }
	// 609: v_mad_f32 v8, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 610: v_cvt_u32_f32_e32 v12, v10
	if (ex) { v12 = cvt_u32(F(v10)); }
	// 611: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 612: v_fma_f32 v4, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 613: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 614: v_mul_f32_e32 v7, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v7 = U(r0); }
	// 615: v_lshl_or_b32 v12, v12, 4, 1
	if (ex) { v12 = ((v12 << (0x00000004u & 31u)) | 0x00000001u); }
	// 616: v_mul_f32_e32 v3, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v3 = U(r0); }
	// 617: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 618: v_add_f32_sdwa v6, v6, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v6), abs(F(v23))); v6 = U(r0); }
	// 619: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 620: v_and_b32_e32 v13, 0xff0000f1, v12
	if (ex) { v13 = (0xff0000f1u & v12); }
	// 621: v_and_b32_e32 v10, 0xfff, v10
	if (ex) { v10 = (0x00000fffu & v10); }
	// 622: v_mad_f32 v12, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 623: v_mul_f32_e32 v4, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v4 = U(r0); }
	// 624: v_cvt_pk_u8_f32 v7, v7, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000003u, 0x00000000u); }
	// 625: v_exp_f32_e32 v11, v3
	if (ex) { v11 = U(exp2(flush(F(v3)))); }
	// 626: v_mul_f32_e32 v9, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v9 = U(r0); }
	// 627: v_rcp_f32_e32 v3, v6
	if (ex) { v3 = U((1.0 / flush(F(v6)))); }
	// 628: v_lshl_or_b32 v6, v8, 12, v13
	if (ex) { v6 = ((v8 << (0x0000000cu & 31u)) | v13); }
	// 629: v_max_f32_sdwa v8, 0, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v44)), 0.0, 1.0); v8 = U(cl); }
	// 630: v_lshlrev_b32_e32 v10, 12, v10
	if (ex) { v10 = (v10 << (0x0000000cu & 31u)); }
	// 631: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 632: v_max_f32_sdwa v5, 0, v27 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v27)), 0.0, 1.0); v5 = U(cl); }
	// 633: v_cvt_pk_u8_f32 v4, v4, 2, v7
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, v7); }
	// 634: v_mul_f32_e32 v7, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v7 = U(r0); }
	// 635: v_exp_f32_e32 v9, v9
	if (ex) { v9 = U(exp2(flush(F(v9)))); }
	// 636: v_mul_f32_e32 v2, v3, v23
	if (ex) { float r0 = esc_fmul(F(v3), F(v23)); v2 = U(r0); }
	// 637: v_and_or_b32 v6, 0xff00f0f1, v6, vcc_lo
	if (ex) { v6 = ((0xff00f0f1u & v6) | s106); }
	// 638: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 639: v_and_or_b32 v10, 0xfff, v12, v10
	if (ex) { v10 = ((0x00000fffu & v12) | v10); }
	// 640: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 641: v_cvt_pk_u8_f32 v11, v7, 1, v4
	if (ex) { v11 = cvt_pk_u8(F(v7), 0x00000001u, v4); }
	// 642: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 643: v_mul_f32_e32 v7, v3, v21
	if (ex) { float r0 = esc_fmul(F(v3), F(v21)); v7 = U(r0); }
	// 644: v_cvt_pk_u8_f32 v4, v8, 3, v6
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v6); }
	// 645: v_cvt_pk_u8_f32 v5, v5, 3, v10
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000003u, v10); }
	// 646: v_mul_f32_e32 v6, v3, v22
	if (ex) { float r0 = esc_fmul(F(v3), F(v22)); v6 = U(r0); }
	// 647: v_cvt_pk_u8_f32 v3, v9, 0, v11
	if (ex) { v3 = cvt_pk_u8(F(v9), 0x00000000u, v11); }
	// 648: v_mov_b32_e32 v8, v7
	if (ex) { v8 = v7; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 649: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 651: v_cmp_le_f32_e32 vcc, 0, v7
	// 652: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 653: v_cndmask_b32_sdwa v8, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 654: v_cmp_le_f32_e32 vcc, 0, v6
	// 655: v_add_f32_sdwa v2, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v2 = U(r0); }
	// 656: v_cndmask_b32_sdwa v6, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v2))) : v2); }
	ex = m24; // 657: s_mov_b64 exec, s[24:25]
	// 658: v_fma_f32 v2, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 659: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 660: v_cvt_pkrtz_f16_f32_e32 v0, v17, v0
	if (ex) { v0 = pkrtz(F(v17), F(v0)); }
	// 661: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 662: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 663: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 664: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 665: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 666: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m40; // 667: s_mov_b64 exec, s[40:41]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 668: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 669: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 670: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 671: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 672: exp mrt4 v0, v0, off, off done compr
}
