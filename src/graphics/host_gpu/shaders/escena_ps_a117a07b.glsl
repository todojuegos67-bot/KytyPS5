// GENERADO por tools/rn/escena/gen.py desde a117a07b1ea0c651 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 10: s_load_dword vcc_lo, s[44:45], 0x40
	s106 = ubo(0);
	m52 = ex; // 11: s_mov_b64 s[52:53], exec
	ex = esc_exec_vivo(); // 12: s_wqm_b64 exec, exec
	// 13: s_load_dword s50, s[32:33], 0x300
	s50 = ubo(1);
	if (ex) v10 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v10, p0, attr1.z
	if (ex) v6 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v6, p10, attr1.z
	if (ex) v5 = imov(1, 2, 1); // 16: v_interp_mov_f32_e32 v5, p20, attr1.z
	if (ex) v4 = imov(2, 0, 2); // 17: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 19: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 20: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 21: v_fma_mix_f32 v12, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v12 = U(r0); }
	// 22: v_fma_mix_f32 v14, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v14 = U(r0); }
	// 23: v_fma_mix_f32 v8, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v8 = U(r0); }
	// 24: v_fma_mix_f32 v9, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 25: buffer_load_dwordx4 v[4:7], v4, s[8:11], 0 idxen offset:112
	if (ex) v4 = ubo(54);
	if (ex) v5 = ubo(55);
	if (ex) v6 = ubo(56);
	if (ex) v7 = ubo(57);
	// 26: v_fma_mix_f32 v17, v0, v12, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v10)); v17 = U(r0); }
	// 27: v_fma_mix_f32 v18, v0, v14, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v10 >> 16u))); v18 = U(r0); }
	// 28: v_mov_b32_e32 v21, 0x3f4ccccd
	if (ex) { v21 = 0x3f4ccccdu; }
	// 29: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 30: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 31: v_mac_f32_e32 v17, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 32: v_mac_f32_e32 v18, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 33: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	// 34: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 35: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 36: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 37: image_sample v24, v[17:18], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v17), F(v18))); if (ex) { v24 = U(r[0]); } }
	// 38: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 39: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 40: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	m48 = ex; // 41: s_mov_b64 s[48:49], exec
	// 43: v_mad_f32 v4, 2.0, v4, v24
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(v24); v4 = U(r1); }
	// 44: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 45: v_mul_f32_e32 v26, v11, v4
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v26 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v26)); // 46: v_cmpx_lt_f32_e32 0x3d4ccccd, v26
	// 48: s_load_dword vcc_hi, s[44:45], 0x38
	s107 = ubo(2);
	// 49: s_load_dwordx4 s[24:27], s[44:45], 0x44
	s24 = ubo(3);
	s25 = ubo(4);
	s26 = ubo(5);
	s27 = ubo(6);
	// 50: s_load_dword vcc_lo, s[44:45], 0x54
	s106 = ubo(7);
	// 54: image_sample v[8:10], v[17:18], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v17), F(v18))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 57: image_sample v[11:13], v[17:18], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v17), F(v18))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 59: v_mad_f32 v27, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 60: v_mad_f32 v29, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 61: v_mul_f32_e32 v4, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v4 = U(r0); }
	// 62: v_mac_f32_e32 v4, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 63: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 64: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 65: v_sqrt_f32_e32 v28, v4
	if (ex) { v28 = U(sqrt(flush(F(v4)))); }
	// 67: v_mad_f32 v19, s50, s25, v17
	if (ex) { precise float r0 = F(s50) * F(s25); precise float r1 = r0 + F(v17); v19 = U(r1); }
	// 68: v_mad_f32 v20, s50, s27, v18
	if (ex) { precise float r0 = F(s50) * F(s27); precise float r1 = r0 + F(v18); v20 = U(r1); }
	// 69: v_mad_f32 v11, s50, s26, v17
	if (ex) { precise float r0 = F(s50) * F(s26); precise float r1 = r0 + F(v17); v11 = U(r1); }
	// 70: v_mad_f32 v12, s50, vcc_lo, v18
	if (ex) { precise float r0 = F(s50) * F(s106); precise float r1 = r0 + F(v18); v12 = U(r1); }
	// 72: image_sample v[14:16], v[17:18], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v17), F(v18))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 73: v_mov_b32_e32 v21, s24
	if (ex) { v21 = s24; }
	// 74: image_sample v4, v[19:20], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); } }
	// 75: image_sample v11, v[11:12], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v11), F(v12))); if (ex) { v11 = U(r[0]); } }
	// 77: v_mul_f32_e32 v14, vcc_hi, v14
	if (ex) { float r0 = esc_fmul(F(s107), F(v14)); v14 = U(r0); }
	// 79: v_mul_f32_e32 v12, vcc_hi, v4
	if (ex) { float r0 = esc_fmul(F(s107), F(v4)); v12 = U(r0); }
	// 80: v_mul_f32_e32 v14, v14, v4
	if (ex) { float r0 = esc_fmul(F(v14), F(v4)); v14 = U(r0); }
	// 82: v_mul_f32_e32 v4, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v4 = U(r0); }
	// 83: v_mul_f32_e32 v23, v14, v11
	if (ex) { float r0 = esc_fmul(F(v14), F(v11)); v23 = U(r0); }
	// 84: v_mul_f32_e32 v22, v4, v15
	if (ex) { float r0 = esc_fmul(F(v4), F(v15)); v22 = U(r0); }
	// 85: v_mul_f32_e32 v16, v4, v16
	if (ex) { float r0 = esc_fmul(F(v4), F(v16)); v16 = U(r0); }
	ex = m48; // 86: s_mov_b64 exec, s[48:49]
	// 87: s_load_dword vcc_lo, s[44:45], 0xa8
	s106 = ubo(8);
	// 88: v_mad_f32 v6, 2.0, v5, v24
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(v24); v6 = U(r1); }
	// 90: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 91: v_mov_b32_e32 v25, 0
	if (ex) { v25 = 0x00000000u; }
	// 92: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 93: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	// 94: v_add_f32_e32 v5, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v5 = U(r0); }
	// 95: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 96: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 97: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 99: v_mul_f32_e32 v19, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v19 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v19)); // 100: v_cmpx_lt_f32_e32 0x3d4ccccd, v19
	// 102: v_mov_b32_e32 v6, 0.5
	if (ex) { v6 = 0x3f000000u; }
	// 103: s_load_dwordx8 s[16:23], s[44:45], 0x70
	s16 = ubo(9);
	s17 = ubo(10);
	s18 = ubo(11);
	s20 = ubo(12);
	s21 = ubo(13);
	s22 = ubo(14);
	s23 = ubo(15);
	// 105: v_mul_f32_e32 v4, s22, v17
	if (ex) { float r0 = esc_fmul(F(s22), F(v17)); v4 = U(r0); }
	// 106: v_mul_f32_e32 v5, s23, v18
	if (ex) { float r0 = esc_fmul(F(s23), F(v18)); v5 = U(r0); }
	// 108: s_load_dwordx2 vcc, s[44:45], 0xac
	s106 = ubo(16);
	s107 = ubo(17);
	// 110: v_mad_f32 v30, s50, vcc_lo, v17
	if (ex) { precise float r0 = F(s50) * F(s106); precise float r1 = r0 + F(v17); v30 = U(r1); }
	// 111: v_mad_f32 v4, s50, s20, v4
	if (ex) { precise float r0 = F(s50) * F(s20); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 112: v_mad_f32 v5, s50, s21, v5
	if (ex) { precise float r0 = F(s50) * F(s21); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 113: v_mad_f32 v20, s50, vcc_hi, v18
	if (ex) { precise float r0 = F(s50) * F(s107); precise float r1 = r0 + F(v18); v20 = U(r1); }
	// 114: s_load_dwordx4 s[56:59], s[44:45], 0x98
	s56 = ubo(18);
	s57 = ubo(19);
	s58 = ubo(20);
	s59 = ubo(21);
	// 117: image_sample v[4:5], v[4:5], s[24:31], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 118: s_load_dword vcc_lo, s[32:33], 0x970
	s106 = ubo(22);
	// 120: v_mul_f32_sdwa v15, vcc_lo, s57 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s57)); v15 = U(r0); }
	// 121: v_mov_b32_e32 v11, s16
	if (ex) { v11 = s16; }
	// 122: v_mov_b32_e32 v12, s17
	if (ex) { v12 = s17; }
	// 123: v_mov_b32_e32 v14, s18
	if (ex) { v14 = s18; }
	// 125: v_mac_f32_e32 v30, s58, v4
	if (ex) { precise float r0 = F(s58) * F(v4); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 126: v_mac_f32_e32 v20, s58, v5
	if (ex) { precise float r0 = F(s58) * F(v5); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 127: image_sample v4, [v30, v20], s[0:7], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v30), F(v20))); if (ex) { v4 = U(r[0]); } }
	// 129: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 130: v_mul_f32_e32 v4, s59, v4
	if (ex) { float r0 = esc_fmul(F(s59), F(v4)); v4 = U(r0); }
	// 131: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 132: v_mul_f32_e32 v5, s56, v4
	if (ex) { float r0 = esc_fmul(F(s56), F(v4)); v5 = U(r0); }
	// 133: image_sample v[4:6], v[5:6], s[8:15], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v5), F(v6))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 135: v_mul_f32_e32 v25, v15, v4
	if (ex) { float r0 = esc_fmul(F(v15), F(v4)); v25 = U(r0); }
	// 136: v_mul_f32_e32 v24, v15, v5
	if (ex) { float r0 = esc_fmul(F(v15), F(v5)); v24 = U(r0); }
	// 137: v_mul_f32_e32 v20, v15, v6
	if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v20 = U(r0); }
	ex = m48; // 138: s_mov_b64 exec, s[48:49]
	// 141: image_sample v[4:6], v[17:18], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v17), F(v18))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	if (ex) v30 = imov(3, 0, 2); // 142: v_interp_mov_f32_e32 v30, p0, attr3.x
	if (ex) v34 = imov(3, 0, 1); // 143: v_interp_mov_f32_e32 v34, p20, attr3.x
	if (ex) v36 = imov(1, 3, 2); // 144: v_interp_mov_f32_e32 v36, p0, attr1.w
	if (ex) v32 = imov(1, 3, 0); // 145: v_interp_mov_f32_e32 v32, p10, attr1.w
	if (ex) v31 = imov(3, 1, 2); // 146: v_interp_mov_f32_e32 v31, p0, attr3.y
	if (ex) v33 = imov(3, 1, 0); // 147: v_interp_mov_f32_e32 v33, p10, attr3.y
	// 148: v_fma_mix_f32 v38, 1.0, v34, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v30))); v38 = U(r0); }
	if (ex) v37 = imov(3, 0, 0); // 149: v_interp_mov_f32_e32 v37, p10, attr3.x
	s106 = 0x3d4ccccdu; // 150: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 151: v_max_f32_sdwa v15, 0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v26)), 0.0, 1.0); v15 = U(cl); }
	m106 = ex && !(F(v26) <= F(s106)); // 152: v_cmp_nle_f32_sdwa vcc, v26, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 153: v_fma_mix_f32 v35, 1.0, v37, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v30 >> 16u)))); v35 = U(r0); }
	// 154: v_fma_mix_f32 v37, 1.0, v37, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v30))); v37 = U(r0); }
	// 155: v_cndmask_b32_e32 v15, 0, v15, vcc
	if (ex) { v15 = (m106 ? v15 : 0x00000000u); }
	// 156: v_fma_mix_f32 v26, v0, v35, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32((v30 >> 16u))); v26 = U(r0); }
	// 157: v_fma_mix_f32 v35, v0, v37, v30 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v30)); v35 = U(r0); }
	// 158: v_fma_mix_f32 v37, 1.0, v34, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v30 >> 16u)))); v37 = U(r0); }
	if (ex) v34 = imov(1, 3, 1); // 159: v_interp_mov_f32_e32 v34, p20, attr1.w
	// 160: v_mad_f32 v30, v1, v37, v26
	if (ex) { precise float r0 = F(v1) * F(v37); precise float r1 = r0 + F(v26); v30 = U(r1); }
	// 161: v_fma_mix_f32 v37, 1.0, v32, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v36 >> 16u)))); v37 = U(r0); }
	// 162: v_mad_f32 v26, v1, v38, v35
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v35); v26 = U(r1); }
	// 163: v_fma_mix_f32 v38, 1.0, v32, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v36))); v38 = U(r0); }
	// 164: v_fma_mix_f32 v35, 1.0, v34, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v36))); v35 = U(r0); }
	// 165: v_fma_mix_f32 v32, 1.0, v34, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v36 >> 16u)))); v32 = U(r0); }
	// 166: v_fma_mix_f32 v34, v0, v37, v36 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v36 >> 16u))); v34 = U(r0); }
	// 167: v_fma_mix_f32 v37, v0, v38, v36 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32(v36)); v37 = U(r0); }
	// 168: v_fma_mix_f32 v38, 1.0, v33, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v31 >> 16u)))); v38 = U(r0); }
	// 169: v_fma_mix_f32 v36, 1.0, v33, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v31))); v36 = U(r0); }
	// 170: v_mac_f32_e32 v37, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
	if (ex) v35 = imov(3, 1, 1); // 171: v_interp_mov_f32_e32 v35, p20, attr3.y
	// 172: v_fma_mix_f32 v33, v0, v38, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v31 >> 16u))); v33 = U(r0); }
	// 174: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 175: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 176: v_fma_mix_f32 v36, v0, v36, v31 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v31)); v36 = U(r0); }
	// 177: v_mul_f32_e32 v38, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v38 = U(r0); }
	// 178: v_sub_f32_e32 v39, v27, v4
	if (ex) { float r0 = esc_fsub(F(v27), F(v4)); v39 = U(r0); }
	// 179: v_sub_f32_e32 v29, v29, v5
	if (ex) { float r0 = esc_fsub(F(v29), F(v5)); v29 = U(r0); }
	// 180: v_mac_f32_e32 v38, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 181: v_mad_f32 v27, v15, v29, v5
	if (ex) { precise float r0 = F(v15) * F(v29); precise float r1 = r0 + F(v5); v27 = U(r1); }
	// 182: v_mad_f32 v5, v1, v32, v34
	if (ex) { precise float r0 = F(v1) * F(v32); precise float r1 = r0 + F(v34); v5 = U(r1); }
	// 183: v_mad_f32 v29, v15, v39, v4
	if (ex) { precise float r0 = F(v15) * F(v39); precise float r1 = r0 + F(v4); v29 = U(r1); }
	// 184: v_sub_f32_e32 v4, 1.0, v38
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v4 = U(r0); }
	// 185: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 186: v_sqrt_f32_e32 v4, v4
	if (ex) { v4 = U(sqrt(flush(F(v4)))); }
	// 187: v_sub_f32_e32 v28, v28, v4
	if (ex) { float r0 = esc_fsub(F(v28), F(v4)); v28 = U(r0); }
	// 188: v_mac_f32_e32 v4, v28, v15
	if (ex) { precise float r0 = F(v28) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 189: v_fma_mix_f32 v28, 1.0, v35, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v31 >> 16u)))); v28 = U(r0); }
	// 190: v_fma_mix_f32 v31, 1.0, v35, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v31))); v31 = U(r0); }
	// 191: v_mad_f32 v28, v1, v28, v33
	if (ex) { precise float r0 = F(v1) * F(v28); precise float r1 = r0 + F(v33); v28 = U(r1); }
	// 192: v_mad_f32 v32, v1, v31, v36
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v36); v32 = U(r1); }
	if (ex) v31 = imov(2, 1, 2); // 193: v_interp_mov_f32_e32 v31, p0, attr2.y
	// 194: v_mul_f32_e32 v33, v5, v28
	if (ex) { float r0 = esc_fmul(F(v5), F(v28)); v33 = U(r0); }
	// 195: v_mul_f32_e32 v35, v37, v32
	if (ex) { float r0 = esc_fmul(F(v37), F(v32)); v35 = U(r0); }
	// 196: v_cvt_f32_i32_e32 v31, v31
	if (ex) { v31 = U(float(int(v31))); }
	// 197: v_mac_f32_e64 v33, -v26, v32
	if (ex) { precise float r0 = (-F(v26)) * F(v32); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 198: v_mac_f32_e64 v35, -v5, v30
	if (ex) { precise float r0 = (-F(v5)) * F(v30); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 199: v_mul_f32_e32 v34, v31, v33
	if (ex) { float r0 = esc_fmul(F(v31), F(v33)); v34 = U(r0); }
	// 200: v_mul_f32_e32 v33, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v33 = U(r0); }
	// 201: v_mac_f32_e32 v33, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 202: v_mac_f32_e32 v33, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 203: v_rsq_f32_e32 v36, v33
	if (ex) { v36 = U(inversesqrt(flush(F(v33)))); }
	// 204: v_mul_f32_e32 v33, v36, v29
	if (ex) { float r0 = esc_fmul(F(v36), F(v29)); v33 = U(r0); }
	// 205: v_mul_f32_e32 v29, v36, v27
	if (ex) { float r0 = esc_fmul(F(v36), F(v27)); v29 = U(r0); }
	// 206: v_mul_f32_e32 v27, v36, v4
	if (ex) { float r0 = esc_fmul(F(v36), F(v4)); v27 = U(r0); }
	// 207: v_mul_f32_e32 v4, v30, v33
	if (ex) { float r0 = esc_fmul(F(v30), F(v33)); v4 = U(r0); }
	// 208: v_mul_f32_e32 v30, v26, v30
	if (ex) { float r0 = esc_fmul(F(v26), F(v30)); v30 = U(r0); }
	// 209: v_mul_f32_e32 v32, v32, v33
	if (ex) { float r0 = esc_fmul(F(v32), F(v33)); v32 = U(r0); }
	// 210: v_mac_f32_e32 v4, v29, v34
	if (ex) { precise float r0 = F(v29) * F(v34); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 211: v_mac_f32_e64 v30, -v37, v28
	if (ex) { precise float r0 = (-F(v37)) * F(v28); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 212: v_mul_f32_e32 v28, v28, v33
	if (ex) { float r0 = esc_fmul(F(v28), F(v33)); v28 = U(r0); }
	// 213: v_mul_f32_e32 v33, v31, v35
	if (ex) { float r0 = esc_fmul(F(v31), F(v35)); v33 = U(r0); }
	// 214: v_mac_f32_e32 v4, v27, v37
	if (ex) { precise float r0 = F(v27) * F(v37); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 215: v_mul_f32_e32 v31, v31, v30
	if (ex) { float r0 = esc_fmul(F(v31), F(v30)); v31 = U(r0); }
	// 216: v_mac_f32_e32 v28, v29, v33
	if (ex) { precise float r0 = F(v29) * F(v33); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 217: v_mul_f32_e32 v30, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v30 = U(r0); }
	// 218: v_mac_f32_e32 v32, v29, v31
	if (ex) { precise float r0 = F(v29) * F(v31); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 219: v_mac_f32_e32 v28, v27, v26
	if (ex) { precise float r0 = F(v27) * F(v26); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 220: v_mad_f32 v29, v5, v27, v32
	if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v32); v29 = U(r1); }
	// 221: v_mac_f32_e32 v30, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 222: v_mac_f32_e32 v30, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 223: v_rsq_f32_e32 v32, v30
	if (ex) { v32 = U(inversesqrt(flush(F(v30)))); }
	// 224: v_mul_f32_e32 v30, v32, v4
	if (ex) { float r0 = esc_fmul(F(v32), F(v4)); v30 = U(r0); }
	// 225: v_mul_f32_e32 v31, v32, v28
	if (ex) { float r0 = esc_fmul(F(v32), F(v28)); v31 = U(r0); }
	// 226: v_mul_f32_e32 v27, v32, v29
	if (ex) { float r0 = esc_fmul(F(v32), F(v29)); v27 = U(r0); }
	// 227: v_mad_f32 v4, |v32|, |v29|, |v30|
	if (ex) { precise float r0 = abs(F(v32)) * abs(F(v29)); precise float r1 = r0 + abs(F(v30)); v4 = U(r1); }
	// 228: v_mac_f32_e64 v4, |v28|, |v32|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v32)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 229: v_rcp_f32_e32 v28, v4
	if (ex) { v28 = U((1.0 / flush(F(v4)))); }
	// 230: v_mul_f32_e32 v29, v28, v31
	if (ex) { float r0 = esc_fmul(F(v28), F(v31)); v29 = U(r0); }
	// 231: v_mul_f32_e32 v30, v28, v30
	if (ex) { float r0 = esc_fmul(F(v28), F(v30)); v30 = U(r0); }
	// 232: v_mul_f32_e32 v28, v28, v27
	if (ex) { float r0 = esc_fmul(F(v28), F(v27)); v28 = U(r0); }
	// 233: v_mov_b32_e32 v27, v30
	if (ex) { v27 = v30; }
	ex = ex && !(F(v29) >= F(0x00000000u)); // 234: v_cmpx_nge_f32_sdwa v29, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v30)); // 236: v_cmp_le_f32_e32 vcc, 0, v30
	// 237: v_add_f32_sdwa v27, -1.0, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v28))); v27 = U(r0); }
	// 238: v_cndmask_b32_sdwa v27, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? U((-F(v27))) : v27); }
	m106 = ex && (F(0x00000000u) <= F(v28)); // 239: v_cmp_le_f32_e32 vcc, 0, v28
	// 240: v_add_f32_sdwa v28, -1.0, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v30))); v28 = U(r0); }
	// 241: v_cndmask_b32_sdwa v28, v28, -v28, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v28 = (m106 ? U((-F(v28))) : v28); }
	ex = m48; // 242: s_mov_b64 exec, s[48:49]
	// 243: v_add_f32_sdwa v29, |v37|, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v37)), abs(F(v5))); v29 = U(r0); }
	// 244: v_add_f32_sdwa v29, v29, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v29), abs(F(v26))); v29 = U(r0); }
	// 245: v_rcp_f32_e32 v29, v29
	if (ex) { v29 = U((1.0 / flush(F(v29)))); }
	// 246: v_mul_f32_e32 v26, v29, v26
	if (ex) { float r0 = esc_fmul(F(v29), F(v26)); v26 = U(r0); }
	// 247: v_mul_f32_e32 v4, v29, v37
	if (ex) { float r0 = esc_fmul(F(v29), F(v37)); v4 = U(r0); }
	// 248: v_mul_f32_e32 v29, v29, v5
	if (ex) { float r0 = esc_fmul(F(v29), F(v5)); v29 = U(r0); }
	// 249: v_mov_b32_e32 v5, v4
	if (ex) { v5 = v4; }
	ex = ex && !(F(v26) >= F(0x00000000u)); // 250: v_cmpx_nge_f32_sdwa v26, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v4)); // 252: v_cmp_le_f32_e32 vcc, 0, v4
	// 253: v_add_f32_sdwa v5, -1.0, |v29| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v29))); v5 = U(r0); }
	// 254: v_add_f32_sdwa v4, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v4 = U(r0); }
	// 255: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v29)); // 256: v_cmp_le_f32_e32 vcc, 0, v29
	// 257: v_cndmask_b32_sdwa v29, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = (m106 ? U((-F(v4))) : v4); }
	ex = m48; // 258: s_mov_b64 exec, s[48:49]
	// 259: s_load_dword vcc_lo, s[44:45], 0xd8
	s106 = ubo(23);
	// 260: v_fma_f32 v4, 0.5, v28, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v28), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 261: v_fma_f32 v30, 0.5, v27, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v27), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 263: v_rcp_f32_e32 v31, vcc_lo
	if (ex) { v31 = U((1.0 / flush(F(s106)))); }
	// 264: v_fma_f32 v26, 0.5, v29, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v29), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	s8 = 0x3d4ccccdu; // 265: s_mov_b32 s8, 0x3d4ccccd
	// 266: v_mad_f32 v28, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v28 = U(r1); }
	m106 = ex && !(F(v19) <= F(s8)); // 267: v_cmp_nle_f32_sdwa vcc, v19, s8 src0_sel:DWORD src1_sel:DWORD
	// 268: v_max_f32_sdwa v19, 0, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v19)), 0.0, 1.0); v19 = U(cl); }
	// 269: v_mad_f32 v26, 0x437f0000, v26, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 270: v_mac_f32_e64 v31, v31, -v7
	if (ex) { precise float r0 = F(v31) * (-F(v7)); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 271: v_mad_f32 v27, -v23, v15, v25
	if (ex) { precise float r0 = (-F(v23)) * F(v15); precise float r1 = r0 + F(v25); v27 = U(r1); }
	// 272: v_mad_f32 v25, 0x457ff000, v30, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v30); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 273: v_cndmask_b32_e32 v19, 0, v19, vcc
	if (ex) { v19 = (m106 ? v19 : 0x00000000u); }
	// 274: v_mul_f32_e32 v29, v23, v15
	if (ex) { float r0 = esc_fmul(F(v23), F(v15)); v29 = U(r0); }
	m106 = ex && !(F(v31) <= F(s8)); // 275: v_cmp_nle_f32_sdwa vcc, v31, s8 src0_sel:DWORD src1_sel:DWORD
	// 276: v_mad_f32 v23, -v22, v15, v24
	if (ex) { precise float r0 = (-F(v22)) * F(v15); precise float r1 = r0 + F(v24); v23 = U(r1); }
	// 277: v_fma_f32 v24, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 278: v_cvt_u32_f32_e32 v25, v25
	if (ex) { v25 = cvt_u32(F(v25)); }
	// 279: v_mul_f32_e32 v7, v22, v15
	if (ex) { float r0 = esc_fmul(F(v22), F(v15)); v7 = U(r0); }
	// 280: v_cvt_u32_f32_sdwa v26, v26 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v26 = (v26 & 0xff00ffffu) | ((cvt_u32(F(v26)) & 0xffu) << 16u); }
	// 281: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 282: v_interp_p1_f32_e32 v4, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 283: v_mac_f32_e32 v29, v27, v19
	if (ex) { precise float r0 = F(v27) * F(v19); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 284: v_mac_f32_e64 v20, v15, -v16
	if (ex) { precise float r0 = F(v15) * (-F(v16)); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 285: v_mac_f32_e32 v7, v23, v19
	if (ex) { precise float r0 = F(v23) * F(v19); precise float r1 = r0 + F(v7); v7 = U(r1); }
	if (ex) v5 = iattr(0, 1); // 286: v_interp_p2_f32_e32 v5, v1, attr0.y
	if (ex) v4 = iattr(0, 0); // 287: v_interp_p2_f32_e32 v4, v1, attr0.x
	// 290: v_cvt_u32_f32_e32 v30, v28
	if (ex) { v30 = cvt_u32(F(v28)); }
	// 291: v_mad_f32 v28, 0x437f0000, v24, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v28 = U(r1); }
	// 292: v_sub_f32_e32 v13, v13, v6
	if (ex) { float r0 = esc_fsub(F(v13), F(v6)); v13 = U(r0); }
	// 293: v_and_b32_e32 v27, 0xfff, v30
	if (ex) { v27 = (0x00000fffu & v30); }
	// 294: v_cvt_u32_f32_e32 v22, v28
	if (ex) { v22 = cvt_u32(F(v28)); }
	// 295: v_mad_f32 v13, v15, v13, v6 clamp
	if (ex) { precise float r0 = F(v15) * F(v13); precise float r1 = r0 + F(v6); float cl = clamp(r1, 0.0, 1.0); v13 = U(cl); }
	// 296: v_mul_f32_e32 v6, v16, v15
	if (ex) { float r0 = esc_fmul(F(v16), F(v15)); v6 = U(r0); }
	// 297: v_lshlrev_b32_e32 v27, 12, v27
	if (ex) { v27 = (v27 << (0x0000000cu & 31u)); }
	// 298: v_mul_f32_e32 v16, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v16 = U(r0); }
	// 299: v_mac_f32_e32 v6, v20, v19
	if (ex) { precise float r0 = F(v20) * F(v19); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 300: v_lshlrev_b32_sdwa v13, 8, v26 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v13 = (((v26 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 301: v_and_or_b32 v20, 0xfff, v25, v27
	if (ex) { v20 = ((0x00000fffu & v25) | v27); }
	// 302: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 303: v_and_or_b32 v13, 0xff, v22, v13
	if (ex) { v13 = ((0x000000ffu & v22) | v13); }
	// 304: v_max_f32_sdwa v22, 0, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v31)), 0.0, 1.0); v22 = U(cl); }
	if (ex) v25 = iattr(0, 2); // 305: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 306: v_cndmask_b32_e32 v24, 0, v22, vcc
	if (ex) { v24 = (m106 ? v22 : 0x00000000u); }
	// 307: v_rcp_f32_e32 v26, v25
	if (ex) { v26 = U((1.0 / flush(F(v25)))); }
	if (ex) v22 = imov(3, 2, 2); // 308: v_interp_mov_f32_e32 v22, p0, attr3.z
	// 309: s_load_dwordx2 vcc, s[32:33], 0x2a8
	s106 = ubo(24);
	s107 = ubo(25);
	// 310: v_mad_f32 v23, -v7, v24, v7
	if (ex) { precise float r0 = (-F(v7)) * F(v24); precise float r1 = r0 + F(v7); v23 = U(r1); }
	// 311: v_mac_f32_e64 v29, v24, -v29
	if (ex) { precise float r0 = F(v24) * (-F(v29)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 312: v_mul_f32_e32 v7, v26, v4
	if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v7 = U(r0); }
	// 313: v_mul_f32_e32 v27, v26, v5
	if (ex) { float r0 = esc_fmul(F(v26), F(v5)); v27 = U(r0); }
	if (ex) v26 = imov(3, 2, 0); // 314: v_interp_mov_f32_e32 v26, p10, attr3.z
	// 315: v_mul_f32_e32 v5, 0x3a83126f, v23
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v23)); v5 = U(r0); }
	// 316: v_mul_f32_e32 v4, 0x3a83126f, v29
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v29)); v4 = U(r0); }
	// 317: v_mad_f32 v23, -v6, v24, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v24); precise float r1 = r0 + F(v6); v23 = U(r1); }
	// 318: v_mad_f32 v24, -0.5, v27, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 319: v_fma_mix_f32 v6, 1.0, v26, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v22))); v6 = U(r0); }
	// 320: v_mad_f32 v26, 0.5, v7, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 321: v_mul_f32_e32 v23, 0x3a83126f, v23
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v23)); v23 = U(r0); }
	// 323: v_mad_f32 v24, v3, vcc_hi, -v24
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	if (ex) v3 = imov(3, 2, 1); // 324: v_interp_mov_f32_e32 v3, p20, attr3.z
	// 325: v_fma_mix_f32 v25, v0, v6, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v22)); v25 = U(r0); }
	// 326: v_mad_f32 v26, vcc_lo, v2, -v26
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v26)); v26 = U(r1); }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 327: s_bfm_b32 vcc_lo, 4, 20
	// 328: v_cvt_pkrtz_f16_f32_e32 v0, v4, v5
	if (ex) { v0 = pkrtz(F(v4), F(v5)); }
	// 329: image_sample v[5:7], v[17:18], s[0:7], s[40:43] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v17), F(v18))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[3]); } }
	// 330: v_fma_mix_f32 v22, 1.0, v3, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v3), (-f16tof32(v22))); v22 = U(r0); }
	// 331: image_sample v[2:4], v[17:18], s[16:23], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v17), F(v18))); if (ex) { v2 = U(r[0]); v3 = U(r[1]); v4 = U(r[2]); } }
	// 332: v_cvt_pkrtz_f16_f32_e64 v17, v23, 0
	if (ex) { v17 = pkrtz(F(v23), F(0x00000000u)); }
	// 333: v_cvt_pkrtz_f16_f32_e32 v18, v26, v24
	if (ex) { v18 = pkrtz(F(v26), F(v24)); }
	// 334: v_mac_f32_e64 v25, v22, v1 clamp
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v25); float cl = clamp(r1, 0.0, 1.0); v25 = U(cl); }
	// 335: v_mad_f32 v1, 0x41700000, v25, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 336: v_cvt_u32_f32_e32 v1, v1
	if (ex) { v1 = cvt_u32(F(v1)); }
	// 337: v_lshl_or_b32 v1, v1, 4, 1
	if (ex) { v1 = ((v1 << (0x00000004u & 31u)) | 0x00000001u); }
	// 338: v_and_b32_e32 v22, 0xfffff0ff, v1
	if (ex) { v22 = (0xfffff0ffu & v1); }
	// 340: v_mad_f32 v1, -v7, v15, v7 clamp
	if (ex) { precise float r0 = (-F(v7)) * F(v15); precise float r1 = r0 + F(v7); float cl = clamp(r1, 0.0, 1.0); v1 = U(cl); }
	// 341: v_sub_f32_e32 v7, v21, v5
	if (ex) { float r0 = esc_fsub(F(v21), F(v5)); v7 = U(r0); }
	// 343: v_sub_f32_e32 v10, v10, v4
	if (ex) { float r0 = esc_fsub(F(v10), F(v4)); v10 = U(r0); }
	// 344: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 345: v_sub_f32_e32 v9, v9, v3
	if (ex) { float r0 = esc_fsub(F(v9), F(v3)); v9 = U(r0); }
	// 346: v_mad_f32 v21, 0x41700000, v1, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 347: v_mad_f32 v7, v15, v7, v5 clamp
	if (ex) { precise float r0 = F(v15) * F(v7); precise float r1 = r0 + F(v5); float cl = clamp(r1, 0.0, 1.0); v7 = U(cl); }
	// 348: v_mac_f32_e32 v4, v10, v15
	if (ex) { precise float r0 = F(v10) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 349: v_cvt_pk_u8_f32 v1, v6, 3, 0
	if (ex) { v1 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 350: v_mad_f32 v5, v15, v9, v3
	if (ex) { precise float r0 = F(v15) * F(v9); precise float r1 = r0 + F(v3); v5 = U(r1); }
	// 351: v_cvt_u32_f32_e32 v3, v21
	if (ex) { v3 = cvt_u32(F(v21)); }
	// 352: v_mul_f32_e32 v9, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v9 = U(r0); }
	// 353: v_mad_f32 v7, v14, v4, -v4
	if (ex) { precise float r0 = F(v14) * F(v4); precise float r1 = r0 + (-F(v4)); v7 = U(r1); }
	// 354: v_sub_f32_e32 v6, v8, v2
	if (ex) { float r0 = esc_fsub(F(v8), F(v2)); v6 = U(r0); }
	// 355: v_lshl_or_b32 v8, v3, 8, v22
	if (ex) { v8 = ((v3 << (0x00000008u & 31u)) | v22); }
	// 356: v_cvt_pk_u8_f32 v3, v9, 3, v20
	if (ex) { v3 = cvt_pk_u8(F(v9), 0x00000003u, v20); }
	// 357: v_mad_f32 v9, v12, v5, -v5
	if (ex) { precise float r0 = F(v12) * F(v5); precise float r1 = r0 + (-F(v5)); v9 = U(r1); }
	// 358: v_mad_f32 v10, v15, v6, v2
	if (ex) { precise float r0 = F(v15) * F(v6); precise float r1 = r0 + F(v2); v10 = U(r1); }
	// 359: v_mac_f32_e32 v4, v7, v19
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 360: v_or_b32_e32 v6, 0x8000, v8
	if (ex) { v6 = (0x00008000u | v8); }
	// 361: v_mac_f32_e32 v5, v9, v19
	if (ex) { precise float r0 = F(v9) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 362: v_mad_f32 v7, v11, v10, -v10
	if (ex) { precise float r0 = F(v11) * F(v10); precise float r1 = r0 + (-F(v10)); v7 = U(r1); }
	// 363: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 364: v_and_or_b32 v6, 0xff008ff1, v6, vcc_lo
	if (ex) { v6 = ((0xff008ff1u & v6) | s106); }
	// 365: v_log_f32_sdwa v5, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v5))))); }
	// 366: v_mac_f32_e32 v10, v7, v19
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 367: v_mul_f32_e32 v4, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v4 = U(r0); }
	// 368: v_cvt_pk_u8_f32 v2, v16, 3, v6
	if (ex) { v2 = cvt_pk_u8(F(v16), 0x00000003u, v6); }
	// 369: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 370: v_log_f32_sdwa v6, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v10))))); }
	// 371: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 372: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 373: v_mul_f32_e32 v6, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v6 = U(r0); }
	// 374: v_mul_f32_e32 v7, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v7 = U(r0); }
	// 375: v_mul_f32_e32 v4, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v4 = U(r0); }
	// 376: v_exp_f32_e32 v5, v6
	if (ex) { v5 = U(exp2(flush(F(v6)))); }
	// 377: v_cvt_pk_u8_f32 v1, v7, 2, v1
	if (ex) { v1 = cvt_pk_u8(F(v7), 0x00000002u, v1); }
	// 378: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 379: v_cvt_pk_u8_f32 v1, v4, 1, v1
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000001u, v1); }
	// 380: v_cvt_pk_u8_f32 v1, v5, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000000u, v1); }
	ex = m52; // 381: s_mov_b64 exec, s[52:53]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 382: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 383: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 384: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v13, 0u, 0u, 0u); // 385: exp mrt3 v13, off, off, off
	if (ex) mrt4 = uvec4(v18, 0u, 0u, 0u); // 386: exp mrt4 v18, v18, off, off compr
	if (ex) mrt5 = uvec4(v0, v17, 0u, 0u); // 387: exp mrt5 v0, v0, v17, v17 done compr
}
