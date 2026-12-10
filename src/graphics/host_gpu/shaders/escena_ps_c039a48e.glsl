// GENERADO por tools/rn/escena/gen.py desde c039a48e10a4e023 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 10: s_load_dword vcc_lo, s[44:45], 0x40
	s106 = ubo(0);
	m52 = ex; // 11: s_mov_b64 s[52:53], exec
	ex = esc_exec_vivo(); // 12: s_wqm_b64 exec, exec
	// 13: s_load_dword s50, s[32:33], 0x300
	s50 = ubo(1);
	if (ex) v11 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v11, p0, attr1.z
	if (ex) v7 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v7, p10, attr1.z
	if (ex) v6 = imov(1, 2, 1); // 16: v_interp_mov_f32_e32 v6, p20, attr1.z
	if (ex) v5 = imov(2, 0, 2); // 17: v_interp_mov_f32_e32 v5, p0, attr2.x
	// 19: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 20: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 21: v_fma_mix_f32 v13, 1.0, v7, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v11))); v13 = U(r0); }
	// 22: v_fma_mix_f32 v15, 1.0, v7, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v11 >> 16u)))); v15 = U(r0); }
	// 23: v_fma_mix_f32 v9, 1.0, v6, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v11))); v9 = U(r0); }
	// 24: v_fma_mix_f32 v10, 1.0, v6, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v11 >> 16u)))); v10 = U(r0); }
	// 25: buffer_load_dwordx4 v[5:8], v5, s[8:11], 0 idxen offset:112
	if (ex) v5 = ubo(54);
	if (ex) v6 = ubo(55);
	if (ex) v7 = ubo(56);
	if (ex) v8 = ubo(57);
	// 26: v_fma_mix_f32 v18, v0, v13, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v11)); v18 = U(r0); }
	// 27: v_fma_mix_f32 v19, v0, v15, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v11 >> 16u))); v19 = U(r0); }
	// 28: v_mov_b32_e32 v22, 0x3f4ccccd
	if (ex) { v22 = 0x3f4ccccdu; }
	// 29: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 30: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 31: v_mac_f32_e32 v18, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 32: v_mac_f32_e32 v19, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 33: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	// 34: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 35: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 36: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 37: image_sample v25, v[18:19], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v18), F(v19))); if (ex) { v25 = U(r[0]); } }
	// 38: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 39: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 40: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	m48 = ex; // 41: s_mov_b64 s[48:49], exec
	// 43: v_mad_f32 v5, 2.0, v5, v25
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(v25); v5 = U(r1); }
	// 44: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 45: v_mul_f32_e32 v30, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v30 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v30)); // 46: v_cmpx_lt_f32_e32 0x3d4ccccd, v30
	// 48: s_load_dword vcc_hi, s[44:45], 0x38
	s107 = ubo(2);
	// 49: s_load_dwordx4 s[24:27], s[44:45], 0x44
	s24 = ubo(3);
	s25 = ubo(4);
	s26 = ubo(5);
	s27 = ubo(6);
	// 50: s_load_dword vcc_lo, s[44:45], 0x54
	s106 = ubo(7);
	// 54: image_sample v[9:11], v[18:19], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v18), F(v19))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 57: image_sample v[12:14], v[18:19], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v18), F(v19))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 59: v_mad_f32 v27, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 60: v_mad_f32 v29, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 61: v_mul_f32_e32 v5, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v5 = U(r0); }
	// 62: v_mac_f32_e32 v5, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 63: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 64: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 65: v_sqrt_f32_e32 v28, v5
	if (ex) { v28 = U(sqrt(flush(F(v5)))); }
	// 67: v_mad_f32 v20, s50, s25, v18
	if (ex) { precise float r0 = F(s50) * F(s25); precise float r1 = r0 + F(v18); v20 = U(r1); }
	// 68: v_mad_f32 v21, s50, s27, v19
	if (ex) { precise float r0 = F(s50) * F(s27); precise float r1 = r0 + F(v19); v21 = U(r1); }
	// 69: v_mad_f32 v12, s50, s26, v18
	if (ex) { precise float r0 = F(s50) * F(s26); precise float r1 = r0 + F(v18); v12 = U(r1); }
	// 70: v_mad_f32 v13, s50, vcc_lo, v19
	if (ex) { precise float r0 = F(s50) * F(s106); precise float r1 = r0 + F(v19); v13 = U(r1); }
	// 72: image_sample v[15:17], v[18:19], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v18), F(v19))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 73: v_mov_b32_e32 v22, s24
	if (ex) { v22 = s24; }
	// 74: image_sample v5, v[20:21], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v20), F(v21))); if (ex) { v5 = U(r[0]); } }
	// 75: image_sample v12, v[12:13], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v12), F(v13))); if (ex) { v12 = U(r[0]); } }
	// 77: v_mul_f32_e32 v15, vcc_hi, v15
	if (ex) { float r0 = esc_fmul(F(s107), F(v15)); v15 = U(r0); }
	// 79: v_mul_f32_e32 v13, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v13 = U(r0); }
	// 80: v_mul_f32_e32 v15, v15, v5
	if (ex) { float r0 = esc_fmul(F(v15), F(v5)); v15 = U(r0); }
	// 82: v_mul_f32_e32 v5, v13, v12
	if (ex) { float r0 = esc_fmul(F(v13), F(v12)); v5 = U(r0); }
	// 83: v_mul_f32_e32 v24, v15, v12
	if (ex) { float r0 = esc_fmul(F(v15), F(v12)); v24 = U(r0); }
	// 84: v_mul_f32_e32 v23, v5, v16
	if (ex) { float r0 = esc_fmul(F(v5), F(v16)); v23 = U(r0); }
	// 85: v_mul_f32_e32 v17, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v17 = U(r0); }
	ex = m48; // 86: s_mov_b64 exec, s[48:49]
	// 87: s_load_dword vcc_lo, s[44:45], 0xa8
	s106 = ubo(8);
	// 88: v_mad_f32 v7, 2.0, v6, v25
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(v25); v7 = U(r1); }
	// 90: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 91: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 92: v_mov_b32_e32 v25, 0
	if (ex) { v25 = 0x00000000u; }
	// 93: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 94: v_add_f32_e32 v6, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v6 = U(r0); }
	// 95: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 96: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 97: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 99: v_mul_f32_e32 v20, v5, v6
	if (ex) { float r0 = esc_fmul(F(v5), F(v6)); v20 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v20)); // 100: v_cmpx_lt_f32_e32 0x3d4ccccd, v20
	// 102: v_mov_b32_e32 v7, 0.5
	if (ex) { v7 = 0x3f000000u; }
	// 103: s_load_dwordx8 s[16:23], s[44:45], 0x70
	s16 = ubo(9);
	s17 = ubo(10);
	s18 = ubo(11);
	s20 = ubo(12);
	s21 = ubo(13);
	s22 = ubo(14);
	s23 = ubo(15);
	// 105: v_mul_f32_e32 v5, s22, v18
	if (ex) { float r0 = esc_fmul(F(s22), F(v18)); v5 = U(r0); }
	// 106: v_mul_f32_e32 v6, s23, v19
	if (ex) { float r0 = esc_fmul(F(s23), F(v19)); v6 = U(r0); }
	// 108: s_load_dwordx2 vcc, s[44:45], 0xac
	s106 = ubo(16);
	s107 = ubo(17);
	// 110: v_mad_f32 v26, s50, vcc_lo, v18
	if (ex) { precise float r0 = F(s50) * F(s106); precise float r1 = r0 + F(v18); v26 = U(r1); }
	// 111: v_mad_f32 v5, s50, s20, v5
	if (ex) { precise float r0 = F(s50) * F(s20); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 112: v_mad_f32 v6, s50, s21, v6
	if (ex) { precise float r0 = F(s50) * F(s21); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 113: v_mad_f32 v21, s50, vcc_hi, v19
	if (ex) { precise float r0 = F(s50) * F(s107); precise float r1 = r0 + F(v19); v21 = U(r1); }
	// 114: s_load_dwordx4 s[56:59], s[44:45], 0x98
	s56 = ubo(18);
	s57 = ubo(19);
	s58 = ubo(20);
	s59 = ubo(21);
	// 117: image_sample v[5:6], v[5:6], s[24:31], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v5), F(v6))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); } }
	// 118: s_load_dword vcc_lo, s[32:33], 0x970
	s106 = ubo(22);
	// 120: v_mul_f32_sdwa v16, vcc_lo, s57 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s57)); v16 = U(r0); }
	// 121: v_mov_b32_e32 v12, s16
	if (ex) { v12 = s16; }
	// 122: v_mov_b32_e32 v13, s17
	if (ex) { v13 = s17; }
	// 123: v_mov_b32_e32 v15, s18
	if (ex) { v15 = s18; }
	// 125: v_mac_f32_e32 v26, s58, v5
	if (ex) { precise float r0 = F(s58) * F(v5); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 126: v_mac_f32_e32 v21, s58, v6
	if (ex) { precise float r0 = F(s58) * F(v6); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 127: image_sample v5, [v26, v21], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v26), F(v21))); if (ex) { v5 = U(r[0]); } }
	// 129: v_log_f32_sdwa v5, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v5))))); }
	// 130: v_mul_f32_e32 v5, s59, v5
	if (ex) { float r0 = esc_fmul(F(s59), F(v5)); v5 = U(r0); }
	// 131: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 132: v_mul_f32_e32 v6, s56, v5
	if (ex) { float r0 = esc_fmul(F(s56), F(v5)); v6 = U(r0); }
	// 133: image_sample v[5:7], v[6:7], s[8:15], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v6), F(v7))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	// 135: v_mul_f32_e32 v39, v16, v5
	if (ex) { float r0 = esc_fmul(F(v16), F(v5)); v39 = U(r0); }
	// 136: v_mul_f32_e32 v25, v16, v6
	if (ex) { float r0 = esc_fmul(F(v16), F(v6)); v25 = U(r0); }
	// 137: v_mul_f32_e32 v21, v16, v7
	if (ex) { float r0 = esc_fmul(F(v16), F(v7)); v21 = U(r0); }
	ex = m48; // 138: s_mov_b64 exec, s[48:49]
	// 141: image_sample v[5:7], v[18:19], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v18), F(v19))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	if (ex) v34 = imov(3, 0, 2); // 142: v_interp_mov_f32_e32 v34, p0, attr3.x
	if (ex) v36 = imov(3, 0, 0); // 143: v_interp_mov_f32_e32 v36, p10, attr3.x
	if (ex) v33 = imov(1, 3, 2); // 144: v_interp_mov_f32_e32 v33, p0, attr1.w
	if (ex) v38 = imov(1, 3, 0); // 145: v_interp_mov_f32_e32 v38, p10, attr1.w
	if (ex) v31 = imov(3, 1, 2); // 146: v_interp_mov_f32_e32 v31, p0, attr3.y
	if (ex) v32 = imov(3, 1, 0); // 147: v_interp_mov_f32_e32 v32, p10, attr3.y
	// 148: v_fma_mix_f32 v35, 1.0, v36, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v34))); v35 = U(r0); }
	s106 = 0x3d4ccccdu; // 149: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 150: v_fma_mix_f32 v37, 1.0, v38, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v33 >> 16u)))); v37 = U(r0); }
	m106 = ex && !(F(v30) <= F(s106)); // 151: v_cmp_nle_f32_sdwa vcc, v30, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 152: v_fma_mix_f32 v36, 1.0, v36, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v34 >> 16u)))); v36 = U(r0); }
	// 153: v_max_f32_sdwa v16, 0, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v30)), 0.0, 1.0); v16 = U(cl); }
	// 154: v_fma_mix_f32 v30, 1.0, v38, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v33))); v30 = U(r0); }
	// 155: v_cndmask_b32_e32 v16, 0, v16, vcc
	if (ex) { v16 = (m106 ? v16 : 0x00000000u); }
	m106 = ex && (0x00000000u != v4); // 156: v_cmp_ne_u32_e32 vcc, 0, v4
	// 157: v_fma_mix_f32 v30, v0, v30, v33 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v33)); v30 = U(r0); }
	// 159: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	if (ex) v5 = imov(1, 3, 1); // 160: v_interp_mov_f32_e32 v5, p20, attr1.w
	// 161: v_mad_f32 v26, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 162: v_sub_f32_e32 v38, v27, v4
	if (ex) { float r0 = esc_fsub(F(v27), F(v4)); v38 = U(r0); }
	// 163: v_mul_f32_e32 v6, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v6 = U(r0); }
	// 164: v_sub_f32_e32 v29, v29, v26
	if (ex) { float r0 = esc_fsub(F(v29), F(v26)); v29 = U(r0); }
	// 165: v_mac_f32_e32 v6, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 166: v_mac_f32_e32 v26, v29, v16
	if (ex) { precise float r0 = F(v29) * F(v16); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 167: v_mad_f32 v29, v16, v38, v4
	if (ex) { precise float r0 = F(v16) * F(v38); precise float r1 = r0 + F(v4); v29 = U(r1); }
	// 168: v_fma_mix_f32 v4, v0, v37, v33 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v33 >> 16u))); v4 = U(r0); }
	// 169: v_fma_mix_f32 v38, 1.0, v5, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v33 >> 16u)))); v38 = U(r0); }
	// 170: v_fma_mix_f32 v5, 1.0, v5, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v33))); v5 = U(r0); }
	// 171: v_fma_mix_f32 v33, 1.0, v32, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v33 = U(r0); }
	// 172: v_sub_f32_e32 v6, 1.0, v6
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
	// 173: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 174: v_sqrt_f32_e32 v27, v6
	if (ex) { v27 = U(sqrt(flush(F(v6)))); }
	// 175: v_fma_mix_f32 v6, v0, v36, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v34 >> 16u))); v6 = U(r0); }
	// 176: v_fma_mix_f32 v36, v0, v35, v34 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v34)); v36 = U(r0); }
	if (ex) v35 = imov(3, 0, 1); // 177: v_interp_mov_f32_e32 v35, p20, attr3.x
	// 178: v_sub_f32_e32 v28, v28, v27
	if (ex) { float r0 = esc_fsub(F(v28), F(v27)); v28 = U(r0); }
	// 179: v_fma_mix_f32 v37, 1.0, v35, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v34))); v37 = U(r0); }
	// 180: v_fma_mix_f32 v35, 1.0, v35, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v34 >> 16u)))); v35 = U(r0); }
	// 181: v_fma_mix_f32 v34, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v34 = U(r0); }
	if (ex) v32 = imov(3, 1, 1); // 182: v_interp_mov_f32_e32 v32, p20, attr3.y
	// 183: v_mac_f32_e32 v27, v28, v16
	if (ex) { precise float r0 = F(v28) * F(v16); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 184: v_mac_f32_e32 v36, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 185: v_mad_f32 v37, v1, v38, v4
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v4); v37 = U(r1); }
	// 186: v_cndmask_b32_sdwa v4, -v36, v36, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? v36 : U((-F(v36)))); }
	// 187: v_mad_f32 v36, v1, v5, v30
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v30); v36 = U(r1); }
	// 188: v_cndmask_b32_sdwa v5, -v37, v37, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? v37 : U((-F(v37)))); }
	// 189: v_fma_mix_f32 v37, v0, v33, v31 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v31)); v37 = U(r0); }
	// 190: v_fma_mix_f32 v33, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v33 = U(r0); }
	// 191: v_fma_mix_f32 v32, 1.0, v32, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v32 = U(r0); }
	// 192: v_fma_mix_f32 v31, v0, v34, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v34), f16tof32((v31 >> 16u))); v31 = U(r0); }
	if (ex) v34 = imov(2, 1, 2); // 193: v_interp_mov_f32_e32 v34, p0, attr2.y
	// 194: v_mad_f32 v30, v1, v35, v6
	if (ex) { precise float r0 = F(v1) * F(v35); precise float r1 = r0 + F(v6); v30 = U(r1); }
	// 195: v_cndmask_b32_sdwa v6, -v36, v36, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? v36 : U((-F(v36)))); }
	// 196: v_mac_f32_e32 v37, v32, v1
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 197: v_mac_f32_e32 v31, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 198: v_sub_nc_u32_e32 v33, 0, v34
	if (ex) { v33 = (0x00000000u - v34); }
	// 199: v_cndmask_b32_e32 v33, v33, v34, vcc
	if (ex) { v33 = (m106 ? v34 : v33); }
	// 200: v_mul_f32_e32 v34, v5, v31
	if (ex) { float r0 = esc_fmul(F(v5), F(v31)); v34 = U(r0); }
	// 201: v_cvt_f32_i32_e32 v33, v33
	if (ex) { v33 = U(float(int(v33))); }
	// 202: v_mac_f32_e64 v34, -v4, v37
	if (ex) { precise float r0 = (-F(v4)) * F(v37); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 203: v_mul_f32_e32 v35, v33, v34
	if (ex) { float r0 = esc_fmul(F(v33), F(v34)); v35 = U(r0); }
	// 204: v_mul_f32_e32 v34, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v34 = U(r0); }
	// 205: v_mac_f32_e32 v34, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 206: v_mac_f32_e32 v34, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 207: v_rsq_f32_e32 v36, v34
	if (ex) { v36 = U(inversesqrt(flush(F(v34)))); }
	// 208: v_mul_f32_e32 v34, v36, v29
	if (ex) { float r0 = esc_fmul(F(v36), F(v29)); v34 = U(r0); }
	// 209: v_mul_f32_e32 v29, v36, v26
	if (ex) { float r0 = esc_fmul(F(v36), F(v26)); v29 = U(r0); }
	// 210: v_mul_f32_e32 v27, v36, v27
	if (ex) { float r0 = esc_fmul(F(v36), F(v27)); v27 = U(r0); }
	// 211: v_mul_f32_e32 v36, v6, v37
	if (ex) { float r0 = esc_fmul(F(v6), F(v37)); v36 = U(r0); }
	// 212: v_mul_f32_e32 v28, v30, v34
	if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v28 = U(r0); }
	// 213: v_mul_f32_e32 v26, v37, v34
	if (ex) { float r0 = esc_fmul(F(v37), F(v34)); v26 = U(r0); }
	// 214: v_mul_f32_e32 v32, v31, v34
	if (ex) { float r0 = esc_fmul(F(v31), F(v34)); v32 = U(r0); }
	// 215: v_mac_f32_e64 v36, -v5, v30
	if (ex) { precise float r0 = (-F(v5)) * F(v30); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 216: v_mul_f32_e32 v30, v4, v30
	if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v30 = U(r0); }
	// 217: v_mac_f32_e32 v28, v29, v35
	if (ex) { precise float r0 = F(v29) * F(v35); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 218: v_mul_f32_e32 v34, v33, v36
	if (ex) { float r0 = esc_fmul(F(v33), F(v36)); v34 = U(r0); }
	// 219: v_mac_f32_e64 v30, -v6, v31
	if (ex) { precise float r0 = (-F(v6)) * F(v31); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 220: v_mac_f32_e32 v28, v27, v6
	if (ex) { precise float r0 = F(v27) * F(v6); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 221: v_mul_f32_e32 v30, v33, v30
	if (ex) { float r0 = esc_fmul(F(v33), F(v30)); v30 = U(r0); }
	// 222: v_mad_f32 v33, v34, v29, v32
	if (ex) { precise float r0 = F(v34) * F(v29); precise float r1 = r0 + F(v32); v33 = U(r1); }
	// 223: v_mac_f32_e32 v26, v29, v30
	if (ex) { precise float r0 = F(v29) * F(v30); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 224: v_mul_f32_e32 v29, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v29 = U(r0); }
	// 225: v_mac_f32_e32 v33, v27, v4
	if (ex) { precise float r0 = F(v27) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 226: v_mac_f32_e32 v26, v27, v5
	if (ex) { precise float r0 = F(v27) * F(v5); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 227: v_mac_f32_e32 v29, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 228: v_mac_f32_e32 v29, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 229: v_rsq_f32_e32 v32, v29
	if (ex) { v32 = U(inversesqrt(flush(F(v29)))); }
	// 230: v_mul_f32_e32 v28, v32, v28
	if (ex) { float r0 = esc_fmul(F(v32), F(v28)); v28 = U(r0); }
	// 231: v_mul_f32_e32 v31, v32, v33
	if (ex) { float r0 = esc_fmul(F(v32), F(v33)); v31 = U(r0); }
	// 232: v_mul_f32_e32 v27, v32, v26
	if (ex) { float r0 = esc_fmul(F(v32), F(v26)); v27 = U(r0); }
	// 233: v_mad_f32 v26, |v32|, |v26|, |v28|
	if (ex) { precise float r0 = abs(F(v32)) * abs(F(v26)); precise float r1 = r0 + abs(F(v28)); v26 = U(r1); }
	// 234: v_mac_f32_e64 v26, |v33|, |v32|
	if (ex) { precise float r0 = abs(F(v33)) * abs(F(v32)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 235: v_rcp_f32_e32 v32, v26
	if (ex) { v32 = U((1.0 / flush(F(v26)))); }
	// 236: v_mul_f32_e32 v29, v32, v31
	if (ex) { float r0 = esc_fmul(F(v32), F(v31)); v29 = U(r0); }
	// 237: v_mul_f32_e32 v30, v32, v28
	if (ex) { float r0 = esc_fmul(F(v32), F(v28)); v30 = U(r0); }
	// 238: v_mul_f32_e32 v27, v32, v27
	if (ex) { float r0 = esc_fmul(F(v32), F(v27)); v27 = U(r0); }
	// 239: v_mov_b32_e32 v28, v30
	if (ex) { v28 = v30; }
	ex = ex && !(F(v29) >= F(0x00000000u)); // 240: v_cmpx_nge_f32_sdwa v29, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v30)); // 242: v_cmp_le_f32_e32 vcc, 0, v30
	// 243: v_add_f32_sdwa v28, -1.0, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v27))); v28 = U(r0); }
	// 244: v_add_f32_sdwa v29, -1.0, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v30))); v29 = U(r0); }
	// 245: v_cndmask_b32_sdwa v28, v28, -v28, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v28 = (m106 ? U((-F(v28))) : v28); }
	m106 = ex && (F(0x00000000u) <= F(v27)); // 246: v_cmp_le_f32_e32 vcc, 0, v27
	// 247: v_cndmask_b32_sdwa v27, v29, -v29, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? U((-F(v29))) : v29); }
	ex = m48; // 248: s_mov_b64 exec, s[48:49]
	// 249: v_add_f32_sdwa v29, |v6|, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v6)), abs(F(v5))); v29 = U(r0); }
	// 250: v_add_f32_sdwa v29, v29, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v29), abs(F(v4))); v29 = U(r0); }
	// 251: v_rcp_f32_e32 v30, v29
	if (ex) { v30 = U((1.0 / flush(F(v29)))); }
	// 252: v_mul_f32_e32 v4, v4, v30
	if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v4 = U(r0); }
	// 253: v_mul_f32_e32 v29, v30, v6
	if (ex) { float r0 = esc_fmul(F(v30), F(v6)); v29 = U(r0); }
	// 254: v_mul_f32_e32 v5, v5, v30
	if (ex) { float r0 = esc_fmul(F(v5), F(v30)); v5 = U(r0); }
	// 255: v_mov_b32_e32 v6, v29
	if (ex) { v6 = v29; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 256: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v29)); // 258: v_cmp_le_f32_e32 vcc, 0, v29
	// 259: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 260: v_cndmask_b32_sdwa v6, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 261: v_cmp_le_f32_e32 vcc, 0, v5
	// 262: v_add_f32_sdwa v4, -1.0, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v29))); v4 = U(r0); }
	// 263: v_cndmask_b32_sdwa v5, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v4))) : v4); }
	ex = m48; // 264: s_mov_b64 exec, s[48:49]
	// 265: s_load_dword vcc_lo, s[44:45], 0xd8
	s106 = ubo(23);
	// 266: v_fma_f32 v4, 0.5, v28, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v28), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 268: v_rcp_f32_e32 v26, vcc_lo
	if (ex) { v26 = U((1.0 / flush(F(s106)))); }
	s16 = 0x3d4ccccdu; // 269: s_mov_b32 s16, 0x3d4ccccd
	// 270: v_fma_f32 v5, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m106 = ex && !(F(v20) <= F(s16)); // 271: v_cmp_nle_f32_sdwa vcc, v20, s16 src0_sel:DWORD src1_sel:DWORD
	// 272: v_fma_f32 v27, 0.5, v27, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v27), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 273: v_mac_f32_e64 v26, v26, -v8
	if (ex) { precise float r0 = F(v26) * (-F(v8)); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 274: v_mad_f32 v8, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 275: v_mul_f32_e32 v28, v24, v16
	if (ex) { float r0 = esc_fmul(F(v24), F(v16)); v28 = U(r0); }
	// 276: v_mul_f32_e32 v29, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v29 = U(r0); }
	// 277: v_mad_f32 v5, 0x437f0000, v5, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 278: v_mac_f32_e64 v39, v16, -v24
	if (ex) { precise float r0 = F(v16) * (-F(v24)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 279: v_mac_f32_e64 v25, v16, -v23
	if (ex) { precise float r0 = F(v16) * (-F(v23)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 280: v_mad_f32 v27, 0x457ff000, v27, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v27 = U(r1); }
	// 281: v_interp_p1_f32_e32 v4, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 282: v_fma_f32 v31, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 285: v_cvt_u32_f32_e32 v27, v27
	if (ex) { v27 = cvt_u32(F(v27)); }
	if (ex) v4 = iattr(0, 0); // 286: v_interp_p2_f32_e32 v4, v1, attr0.x
	// 287: v_cvt_u32_f32_sdwa v24, v5 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v24 = (v24 & 0xff00ffffu) | ((cvt_u32(F(v5)) & 0xffu) << 16u); }
	// 288: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 289: v_cvt_u32_f32_e32 v23, v8
	if (ex) { v23 = cvt_u32(F(v8)); }
	// 290: v_max_f32_sdwa v8, 0, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v20)), 0.0, 1.0); v8 = U(cl); }
	// 291: v_and_b32_e32 v27, 0xfff, v27
	if (ex) { v27 = (0x00000fffu & v27); }
	// 292: v_mad_f32 v20, -v17, v16, v21
	if (ex) { precise float r0 = (-F(v17)) * F(v16); precise float r1 = r0 + F(v21); v20 = U(r1); }
	if (ex) v5 = iattr(0, 1); // 293: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 294: v_mul_f32_e32 v21, v17, v16
	if (ex) { float r0 = esc_fmul(F(v17), F(v16)); v21 = U(r0); }
	// 295: v_cndmask_b32_e32 v8, 0, v8, vcc
	if (ex) { v8 = (m106 ? v8 : 0x00000000u); }
	m106 = ex && !(F(v26) <= F(s16)); // 296: v_cmp_nle_f32_sdwa vcc, v26, s16 src0_sel:DWORD src1_sel:DWORD
	// 297: v_max_f32_sdwa v26, 0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v26)), 0.0, 1.0); v26 = U(cl); }
	// 298: v_mac_f32_e32 v28, v39, v8
	if (ex) { precise float r0 = F(v39) * F(v8); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 299: v_mac_f32_e32 v29, v25, v8
	if (ex) { precise float r0 = F(v25) * F(v8); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 300: v_mad_f32 v25, 0x437f0000, v31, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v31); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 301: v_mac_f32_e32 v21, v20, v8
	if (ex) { precise float r0 = F(v20) * F(v8); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 302: v_sub_f32_e32 v20, v14, v7
	if (ex) { float r0 = esc_fsub(F(v14), F(v7)); v20 = U(r0); }
	// 303: v_lshlrev_b32_sdwa v14, 8, v24 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v14 = (((v24 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 304: v_cvt_u32_f32_e32 v24, v25
	if (ex) { v24 = cvt_u32(F(v25)); }
	// 305: v_lshlrev_b32_e32 v25, 12, v27
	if (ex) { v25 = (v27 << (0x0000000cu & 31u)); }
	// 306: v_mad_f32 v20, v16, v20, v7 clamp
	if (ex) { precise float r0 = F(v16) * F(v20); precise float r1 = r0 + F(v7); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 307: v_cndmask_b32_e32 v7, 0, v26, vcc
	if (ex) { v7 = (m106 ? v26 : 0x00000000u); }
	// 308: s_load_dwordx2 vcc, s[32:33], 0x2a8
	s106 = ubo(24);
	s107 = ubo(25);
	// 309: v_and_or_b32 v14, 0xff, v24, v14
	if (ex) { v14 = ((0x000000ffu & v24) | v14); }
	// 310: v_and_or_b32 v23, 0xfff, v23, v25
	if (ex) { v23 = ((0x00000fffu & v23) | v25); }
	// 311: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 312: v_mac_f32_e64 v28, v7, -v28
	if (ex) { precise float r0 = F(v7) * (-F(v28)); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 313: v_mac_f32_e64 v29, v7, -v29
	if (ex) { precise float r0 = F(v7) * (-F(v29)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 314: v_mac_f32_e64 v21, v7, -v21
	if (ex) { precise float r0 = F(v7) * (-F(v21)); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 315: v_mul_f32_e32 v20, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v20 = U(r0); }
	if (ex) v25 = iattr(0, 2); // 316: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 317: v_mul_f32_e32 v6, 0x3a83126f, v28
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v28)); v6 = U(r0); }
	// 318: v_mul_f32_e32 v7, 0x3a83126f, v29
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v29)); v7 = U(r0); }
	// 319: v_mul_f32_e32 v24, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v24 = U(r0); }
	// 320: v_rcp_f32_e32 v21, v25
	if (ex) { v21 = U((1.0 / flush(F(v25)))); }
	// 321: v_cvt_pkrtz_f16_f32_e64 v17, v24, 0
	if (ex) { v17 = pkrtz(F(v24), F(0x00000000u)); }
	// 322: v_mul_f32_e32 v25, v21, v5
	if (ex) { float r0 = esc_fmul(F(v21), F(v5)); v25 = U(r0); }
	if (ex) v5 = imov(3, 2, 0); // 323: v_interp_mov_f32_e32 v5, p10, attr3.z
	// 324: v_mul_f32_e32 v24, v21, v4
	if (ex) { float r0 = esc_fmul(F(v21), F(v4)); v24 = U(r0); }
	if (ex) v4 = imov(3, 2, 2); // 325: v_interp_mov_f32_e32 v4, p0, attr3.z
	// 326: v_cvt_pkrtz_f16_f32_e32 v21, v6, v7
	if (ex) { v21 = pkrtz(F(v6), F(v7)); }
	// 327: v_mad_f32 v27, -0.5, v25, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v27 = U(r1); }
	// 328: v_mad_f32 v24, 0.5, v24, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 329: v_fma_mix_f32 v26, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v26 = U(r0); }
	// 331: image_sample v[5:7], v[18:19], s[0:7], s[40:43] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v18), F(v19))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[3]); } }
	// 332: v_mad_f32 v27, v3, vcc_hi, -v27
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v27)); v27 = U(r1); }
	// 333: v_mad_f32 v24, vcc_lo, v2, -v24
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	if (ex) v2 = imov(3, 2, 1); // 334: v_interp_mov_f32_e32 v2, p20, attr3.z
	// 335: v_fma_mix_f32 v26, v0, v26, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v4)); v26 = U(r0); }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 336: s_bfm_b32 vcc_lo, 4, 20
	// 337: v_cvt_pkrtz_f16_f32_e32 v0, v24, v27
	if (ex) { v0 = pkrtz(F(v24), F(v27)); }
	// 338: v_fma_mix_f32 v25, 1.0, v2, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v2), (-f16tof32(v4))); v25 = U(r0); }
	// 339: image_sample v[2:4], v[18:19], s[8:15], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v18), F(v19))); if (ex) { v2 = U(r[0]); v3 = U(r[1]); v4 = U(r[2]); } }
	// 340: v_mac_f32_e64 v26, v25, v1 clamp
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v26); float cl = clamp(r1, 0.0, 1.0); v26 = U(cl); }
	// 341: v_mad_f32 v1, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 342: v_cvt_u32_f32_e32 v1, v1
	if (ex) { v1 = cvt_u32(F(v1)); }
	// 343: v_lshl_or_b32 v1, v1, 4, 1
	if (ex) { v1 = ((v1 << (0x00000004u & 31u)) | 0x00000001u); }
	// 344: v_and_b32_e32 v18, 0xfffff0ff, v1
	if (ex) { v18 = (0xfffff0ffu & v1); }
	// 346: v_mad_f32 v1, -v7, v16, v7 clamp
	if (ex) { precise float r0 = (-F(v7)) * F(v16); precise float r1 = r0 + F(v7); float cl = clamp(r1, 0.0, 1.0); v1 = U(cl); }
	// 347: v_sub_f32_e32 v7, v22, v5
	if (ex) { float r0 = esc_fsub(F(v22), F(v5)); v7 = U(r0); }
	// 348: v_mul_f32_e32 v19, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v19 = U(r0); }
	// 349: v_mad_f32 v6, 0x41700000, v1, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 350: v_mac_f32_e64 v5, v7, v16 clamp
	if (ex) { precise float r0 = F(v7) * F(v16); precise float r1 = r0 + F(v5); float cl = clamp(r1, 0.0, 1.0); v5 = U(cl); }
	// 351: v_cvt_pk_u8_f32 v1, v19, 3, 0
	if (ex) { v1 = cvt_pk_u8(F(v19), 0x00000003u, 0x00000000u); }
	// 353: v_sub_f32_e32 v11, v11, v4
	if (ex) { float r0 = esc_fsub(F(v11), F(v4)); v11 = U(r0); }
	// 354: v_sub_f32_e32 v7, v10, v3
	if (ex) { float r0 = esc_fsub(F(v10), F(v3)); v7 = U(r0); }
	// 355: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 356: v_cvt_u32_f32_e32 v10, v6
	if (ex) { v10 = cvt_u32(F(v6)); }
	// 357: v_mac_f32_e32 v4, v11, v16
	if (ex) { precise float r0 = F(v11) * F(v16); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 358: v_mad_f32 v11, v16, v7, v3
	if (ex) { precise float r0 = F(v16) * F(v7); precise float r1 = r0 + F(v3); v11 = U(r1); }
	// 359: v_sub_f32_e32 v7, v9, v2
	if (ex) { float r0 = esc_fsub(F(v9), F(v2)); v7 = U(r0); }
	// 360: v_lshl_or_b32 v10, v10, 8, v18
	if (ex) { v10 = ((v10 << (0x00000008u & 31u)) | v18); }
	// 361: v_cvt_pk_u8_f32 v3, v5, 3, v23
	if (ex) { v3 = cvt_pk_u8(F(v5), 0x00000003u, v23); }
	// 362: v_mad_f32 v9, v15, v4, -v4
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + (-F(v4)); v9 = U(r1); }
	// 363: v_mad_f32 v5, v13, v11, -v11
	if (ex) { precise float r0 = F(v13) * F(v11); precise float r1 = r0 + (-F(v11)); v5 = U(r1); }
	// 364: v_mad_f32 v13, v16, v7, v2
	if (ex) { precise float r0 = F(v16) * F(v7); precise float r1 = r0 + F(v2); v13 = U(r1); }
	// 365: v_or_b32_e32 v7, 0x8000, v10
	if (ex) { v7 = (0x00008000u | v10); }
	// 366: v_mac_f32_e32 v4, v9, v8
	if (ex) { precise float r0 = F(v9) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 367: v_mac_f32_e32 v11, v5, v8
	if (ex) { precise float r0 = F(v5) * F(v8); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 368: v_mad_f32 v6, v12, v13, -v13
	if (ex) { precise float r0 = F(v12) * F(v13); precise float r1 = r0 + (-F(v13)); v6 = U(r1); }
	// 369: v_and_or_b32 v7, 0xff008ff1, v7, vcc_lo
	if (ex) { v7 = ((0xff008ff1u & v7) | s106); }
	// 370: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 371: v_log_f32_sdwa v5, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v11))))); }
	// 372: v_mac_f32_e32 v13, v6, v8
	if (ex) { precise float r0 = F(v6) * F(v8); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 373: v_cvt_pk_u8_f32 v2, v20, 3, v7
	if (ex) { v2 = cvt_pk_u8(F(v20), 0x00000003u, v7); }
	// 374: v_mul_f32_e32 v4, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v4 = U(r0); }
	// 375: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 376: v_log_f32_sdwa v6, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v13))))); }
	// 377: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 378: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 379: v_mul_f32_e32 v6, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v6 = U(r0); }
	// 380: v_mul_f32_e32 v7, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v7 = U(r0); }
	// 381: v_mul_f32_e32 v4, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v4 = U(r0); }
	// 382: v_exp_f32_e32 v5, v6
	if (ex) { v5 = U(exp2(flush(F(v6)))); }
	// 383: v_cvt_pk_u8_f32 v1, v7, 2, v1
	if (ex) { v1 = cvt_pk_u8(F(v7), 0x00000002u, v1); }
	// 384: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 385: v_cvt_pk_u8_f32 v1, v4, 1, v1
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000001u, v1); }
	// 386: v_cvt_pk_u8_f32 v1, v5, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000000u, v1); }
	ex = m52; // 387: s_mov_b64 exec, s[52:53]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 388: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 389: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 390: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v14, 0u, 0u, 0u); // 391: exp mrt3 v14, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 392: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v21, v17, 0u, 0u); // 393: exp mrt5 v21, v21, v17, v17 done compr
}
