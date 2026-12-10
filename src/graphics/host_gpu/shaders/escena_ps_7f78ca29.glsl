// GENERADO por tools/rn/escena/gen.py desde 7f78ca292b70a29c (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx4 s[56:59], s[72:73], 0x88
	s56 = ubo(0);
	s57 = ubo(1);
	s58 = ubo(2);
	s59 = ubo(3);
	// 6: s_load_dwordx2 vcc, s[72:73], 0x9c
	s106 = ubo(4);
	s107 = ubo(5);
	// 12: s_load_dwordx4 s[60:63], s[72:73], 0xf8
	s60 = ubo(6);
	s61 = ubo(7);
	s62 = ubo(8);
	s63 = ubo(9);
	// 13: s_load_dwordx2 s[2:3], s[72:73], 0x10c
	s2 = ubo(10);
	s3 = ubo(11);
	// 16: s_load_dword s77, s[72:73], 0xb8
	s77 = ubo(12);
	// 17: s_load_dwordx4 s[64:67], s[72:73], 0x168
	s64 = ubo(13);
	s65 = ubo(14);
	s66 = ubo(15);
	s67 = ubo(16);
	// 18: s_load_dword s78, s[72:73], 0x128
	s78 = ubo(17);
	// 19: s_load_dword s80, s[72:73], 0x198
	s80 = ubo(18);
	// 20: s_load_dword s79, s[72:73], 0x68
	s79 = ubo(19);
	// 21: s_load_dword s81, s[72:73], 0xd8
	s81 = ubo(20);
	// 22: s_load_dword s82, s[72:73], 0x148
	s82 = ubo(21);
	// 23: s_load_dwordx4 s[88:91], s[72:73], 0x50
	s88 = ubo(22);
	s89 = ubo(23);
	s90 = ubo(24);
	m74 = ex; // 24: s_mov_b64 s[74:75], exec
	ex = esc_exec_vivo(); // 25: s_wqm_b64 exec, exec
	s76 = 0x3f800000u; // 26: s_mov_b32 s76, 1.0
	if (ex) v6 = imov(1, 3, 2); // 27: v_interp_mov_f32_e32 v6, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 28: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v23 = imov(1, 2, 2); // 29: v_interp_mov_f32_e32 v23, p0, attr1.z
	if (ex) v24 = imov(1, 2, 0); // 30: v_interp_mov_f32_e32 v24, p10, attr1.z
	if (ex) v4 = imov(1, 3, 1); // 31: v_interp_mov_f32_e32 v4, p20, attr1.w
	if (ex) v25 = imov(1, 2, 1); // 32: v_interp_mov_f32_e32 v25, p20, attr1.z
	// 33: v_fma_mix_f32 v13, 1.0, v5, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v6))); v13 = U(r0); }
	if (ex) v11 = imov(3, 0, 2); // 34: v_interp_mov_f32_e32 v11, p0, attr3.x
	// 35: v_fma_mix_f32 v8, 1.0, v24, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v23 >> 16u)))); v8 = U(r0); }
	if (ex) v14 = imov(3, 0, 0); // 36: v_interp_mov_f32_e32 v14, p10, attr3.x
	// 37: v_fma_mix_f32 v9, 1.0, v25, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v23 >> 16u)))); v9 = U(r0); }
	// 38: v_fma_mix_f32 v13, v0, v13, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v6)); v13 = U(r0); }
	// 39: v_fma_mix_f32 v7, 1.0, v5, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v6 >> 16u)))); v7 = U(r0); }
	// 40: v_fma_mix_f32 v5, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v5 = U(r0); }
	// 41: v_fma_mix_f32 v12, v0, v8, v23 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v23 >> 16u))); v12 = U(r0); }
	// 42: v_fma_mix_f32 v8, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v8 = U(r0); }
	if (ex) v18 = imov(3, 0, 1); // 43: v_interp_mov_f32_e32 v18, p20, attr3.x
	if (ex) v19 = imov(3, 2, 2); // 44: v_interp_mov_f32_e32 v19, p0, attr3.z
	// 45: v_mac_f32_e32 v13, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 46: v_mac_f32_e32 v12, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 47: v_fma_mix_f32 v4, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v4 = U(r0); }
	if (ex) v16 = imov(3, 2, 0); // 48: v_interp_mov_f32_e32 v16, p10, attr3.z
	// 49: v_fma_mix_f32 v32, v0, v8, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v11)); v32 = U(r0); }
	// 50: v_mad_f32 v8, vcc_hi, v13, s58
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s58); v8 = U(r1); }
	// 52: v_mad_f32 v10, s3, v13, s62
	if (ex) { precise float r0 = F(s3) * F(v13); precise float r1 = r0 + F(s62); v10 = U(r1); }
	// 53: v_mad_f32 v9, s2, v12, s61
	if (ex) { precise float r0 = F(s2) * F(v12); precise float r1 = r0 + F(s61); v9 = U(r1); }
	// 54: v_fma_mix_f32 v15, v0, v7, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v6 >> 16u))); v15 = U(r0); }
	// 55: v_mad_f32 v7, vcc_lo, v12, s57
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s57); v7 = U(r1); }
	// 56: s_load_dwordx2 vcc, s[72:73], 0x17c
	s106 = ubo(25);
	s107 = ubo(26);
	// 57: v_fma_mix_f32 v22, 1.0, v16, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v19))); v22 = U(r0); }
	if (ex) v21 = imov(3, 2, 1); // 58: v_interp_mov_f32_e32 v21, p20, attr3.z
	// 59: v_mac_f32_e32 v15, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 60: image_sample v[4:6], v[12:13], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 61: image_sample v28, v[9:10], s[44:51], s[68:71] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v9), F(v10))); if (ex) { v28 = U(r[1]); } }
	// 62: v_fma_mix_f32 v39, v0, v22, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v19)); v39 = U(r0); }
	// 63: v_fma_mix_f32 v41, 1.0, v21, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v19))); v41 = U(r0); }
	// 64: v_fma_mix_f32 v26, 1.0, v16, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v19 >> 16u)))); v26 = U(r0); }
	// 65: image_sample v[16:17], v[9:10], s[36:43], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v9), F(v10))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 67: v_fma_mix_f32 v9, 1.0, v18, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v11))); v9 = U(r0); }
	// 68: v_fma_mix_f32 v10, 1.0, v14, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v11 >> 16u)))); v10 = U(r0); }
	// 70: image_sample v31, v[7:8], s[44:51], s[68:71] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v31 = U(r[1]); } }
	// 71: v_fma_mix_f32 v36, 1.0, v21, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v19 >> 16u)))); v36 = U(r0); }
	// 72: v_mad_f32 v21, vcc_hi, v13, s66
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s66); v21 = U(r1); }
	// 73: v_mac_f32_e32 v32, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 74: v_fma_mix_f32 v20, v0, v10, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v11 >> 16u))); v20 = U(r0); }
	// 75: v_fma_mix_f32 v34, v0, v26, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32((v19 >> 16u))); v34 = U(r0); }
	// 76: v_rcp_f32_e32 v33, s59
	if (ex) { v33 = U((1.0 / flush(F(s59)))); }
	if (ex) v27 = imov(3, 3, 2); // 77: v_interp_mov_f32_e32 v27, p0, attr3.w
	// 78: image_sample v[14:15], [v15, v32], s[20:27], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v15), F(v32))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	// 79: v_rcp_f32_e32 v30, s63
	if (ex) { v30 = U((1.0 / flush(F(s63)))); }
	if (ex) v26 = imov(3, 1, 2); // 80: v_interp_mov_f32_e32 v26, p0, attr3.y
	// 81: v_rcp_f32_e32 v29, s67
	if (ex) { v29 = U((1.0 / flush(F(s67)))); }
	// 82: v_fma_mix_f32 v22, 1.0, v18, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v11 >> 16u)))); v22 = U(r0); }
	// 83: image_sample v[18:19], v[7:8], s[36:43], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v7), F(v8))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); } }
	// 84: image_sample v[10:11], v[12:13], s[12:19], s[68:71] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 86: image_sample v[7:9], v[12:13], s[28:35], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 87: v_mad_f32 v22, v1, v22, v20
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v20); v22 = U(r1); }
	// 88: v_mad_f32 v20, vcc_lo, v12, s65
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s65); v20 = U(r1); }
	// 89: s_load_dword vcc_lo, s[72:73], 0x1fc
	s106 = ubo(27);
	// 91: v_rcp_f32_e32 v32, vcc_lo
	if (ex) { v32 = U((1.0 / flush(F(s106)))); }
	// 92: s_load_dwordx2 vcc, s[72:73], 0x210
	s106 = ubo(28);
	s107 = ubo(29);
	// 95: v_mul_f32_sdwa v32, vcc_lo, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v32)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 96: s_load_dword vcc_lo, s[72:73], 0x3c
	s106 = ubo(30);
	// 97: v_mul_f32_e32 v38, vcc_hi, v32
	if (ex) { float r0 = esc_fmul(F(s107), F(v32)); v38 = U(r0); }
	if (ex) v32 = imov(3, 3, 0); // 98: v_interp_mov_f32_e32 v32, p10, attr3.w
	m0 = ex && (F(s106) < F(v38)); // 100: v_cmp_lt_f32_sdwa s[0:1], vcc_lo, v38 src0_sel:DWORD src1_sel:DWORD
	// 102: v_mad_f32 v37, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 103: v_mad_f32 v35, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
	// 104: image_sample v[4:5], v[20:21], s[36:43], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v20), F(v21))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 105: image_sample v21, v[20:21], s[44:51], s[68:71] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v20), F(v21))); if (ex) { v21 = U(r[1]); } }
	m106 = ex && !(F(v38) <= F(s106)); // 106: v_cmp_nle_f32_sdwa vcc, v38, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 107: v_mul_f32_e32 v42, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v42 = U(r0); }
	// 109: v_mad_f32 v17, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v17 = U(r1); }
	// 110: v_cndmask_b32_e32 v20, 0, v38, vcc
	if (ex) { v20 = (m106 ? v38 : 0x00000000u); }
	// 111: v_mac_f32_e32 v42, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v42); v42 = U(r1); }
	m106 = m0; // 112: s_mov_b64 vcc, s[0:1]
	// 114: v_mad_f32 v40, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 115: v_mad_f32 v38, 2.0, v19, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 116: v_mad_f32 v18, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 117: v_mad_f32 v19, 2.0, s78, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s78); precise float r1 = r0 + F(v14); v19 = U(r1); }
	// 119: v_min_f32_e32 v31, v11, v31
	if (ex) { v31 = U(fmin_e(F(v11), F(v31))); }
	// 120: v_mad_f32 v14, v1, v36, v34
	if (ex) { precise float r0 = F(v1) * F(v36); precise float r1 = r0 + F(v34); v14 = U(r1); }
	// 121: v_sub_f32_e32 v36, 1.0, v42
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v36 = U(r0); }
	// 122: v_mad_f32 v16, v1, v41, v39
	if (ex) { precise float r0 = F(v1) * F(v41); precise float r1 = r0 + F(v39); v16 = U(r1); }
	// 123: v_mul_f32_e32 v39, v40, v40
	if (ex) { float r0 = esc_fmul(F(v40), F(v40)); v39 = U(r0); }
	// 124: v_mul_f32_e32 v41, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v41 = U(r0); }
	// 126: v_mul_f32_e32 v7, s88, v7
	if (ex) { float r0 = esc_fmul(F(s88), F(v7)); v7 = U(r0); }
	// 127: v_max_f32_e32 v36, 0, v36
	if (ex) { v36 = U(fmax_e(F(0x00000000u), F(v36))); }
	// 128: v_mul_f32_e32 v8, s89, v8
	if (ex) { float r0 = esc_fmul(F(s89), F(v8)); v8 = U(r0); }
	// 129: v_mac_f32_e32 v39, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 130: v_mac_f32_e32 v41, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 131: v_mul_f32_e32 v9, s90, v9
	if (ex) { float r0 = esc_fmul(F(s90), F(v9)); v9 = U(r0); }
	// 132: v_sqrt_f32_e32 v42, v36
	if (ex) { v42 = U(sqrt(flush(F(v36)))); }
	// 133: v_sub_f32_e32 v39, 1.0, v39
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v39)); v39 = U(r0); }
	// 134: v_sub_f32_e32 v34, 1.0, v41
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v41)); v34 = U(r0); }
	// 135: v_mul_f32_e32 v36, v42, v40
	if (ex) { float r0 = esc_fmul(F(v42), F(v40)); v36 = U(r0); }
	// 136: v_mad_f32 v40, 2.0, s80, v15
	if (ex) { precise float r0 = F(0x40000000u) * F(s80); precise float r1 = r0 + F(v15); v40 = U(r1); }
	// 137: v_max_f32_e32 v41, 0, v39
	if (ex) { v41 = U(fmax_e(F(0x00000000u), F(v39))); }
	// 138: v_mad_f32 v39, 2.0, s77, v15
	if (ex) { precise float r0 = F(0x40000000u) * F(s77); precise float r1 = r0 + F(v15); v39 = U(r1); }
	// 139: v_max_f32_e32 v34, 0, v34
	if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
	// 141: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 142: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 143: v_sqrt_f32_e32 v41, v41
	if (ex) { v41 = U(sqrt(flush(F(v41)))); }
	// 144: v_add_f32_e32 v43, -1.0, v39
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); v43 = U(r0); }
	// 145: v_add_f32_e32 v39, -1.0, v19
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v19)); v39 = U(r0); }
	// 146: v_sqrt_f32_e32 v19, v34
	if (ex) { v19 = U(sqrt(flush(F(v34)))); }
	// 147: v_mul_f32_e32 v34, v41, v37
	if (ex) { float r0 = esc_fmul(F(v41), F(v37)); v34 = U(r0); }
	// 148: v_mul_f32_sdwa v43, v33, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v33), F(v43)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	// 149: v_mul_f32_e32 v35, v41, v35
	if (ex) { float r0 = esc_fmul(F(v41), F(v35)); v35 = U(r0); }
	// 150: v_madak_f32 v33, v42, v41, 0x358637bd
	if (ex) { precise float r0 = F(v42) * F(v41); precise float r1 = r0 + F(0x358637bdu); v33 = U(r1); }
	// 151: v_mul_f32_e32 v41, v42, v38
	if (ex) { float r0 = esc_fmul(F(v42), F(v38)); v41 = U(r0); }
	// 152: v_fma_mix_f32 v37, 1.0, v32, -v27 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v27))); v37 = U(r0); }
	// 153: v_mul_f32_e32 v38, s79, v43
	if (ex) { float r0 = esc_fmul(F(s79), F(v43)); v38 = U(r0); }
	// 154: v_mul_f32_sdwa v30, v30, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v39)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 155: v_mul_f32_e32 v39, s56, v43
	if (ex) { float r0 = esc_fmul(F(s56), F(v43)); v39 = U(r0); }
	// 156: v_mul_f32_e32 v42, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v42 = U(r0); }
	// 157: v_fma_mix_f32 v43, v0, v37, v27 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v27)); v43 = U(r0); }
	// 158: v_mul_f32_e32 v15, s60, v30
	if (ex) { float r0 = esc_fmul(F(s60), F(v30)); v15 = U(r0); }
	// 159: v_mac_f32_e32 v34, v39, v36
	if (ex) { precise float r0 = F(v39) * F(v36); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 160: v_mac_f32_e32 v35, v39, v41
	if (ex) { precise float r0 = F(v39) * F(v41); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 161: v_sub_f32_e32 v41, v31, v11
	if (ex) { float r0 = esc_fsub(F(v31), F(v11)); v41 = U(r0); }
	// 162: v_add_f32_e32 v39, -1.0, v40
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v40)); v39 = U(r0); }
	if (ex) v36 = imov(3, 1, 0); // 163: v_interp_mov_f32_e32 v36, p10, attr3.y
	// 164: v_mul_f32_e32 v40, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v40 = U(r0); }
	// 165: v_mac_f32_e32 v42, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 166: v_mad_f32 v41, v38, v41, v11
	if (ex) { precise float r0 = F(v38) * F(v41); precise float r1 = r0 + F(v11); v41 = U(r1); }
	// 167: v_mul_f32_e32 v31, s81, v30
	if (ex) { float r0 = esc_fmul(F(s81), F(v30)); v31 = U(r0); }
	// 168: v_fma_mix_f32 v38, 1.0, v36, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v26))); v38 = U(r0); }
	// 169: v_mac_f32_e32 v40, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 170: v_fma_mix_f32 v11, 1.0, v32, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v27 >> 16u)))); v11 = U(r0); }
	// 171: v_mul_f32_sdwa v30, v29, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v29), F(v39)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 172: v_min_f32_e32 v39, v28, v41
	if (ex) { v39 = U(fmin_e(F(v28), F(v41))); }
	// 173: v_mac_f32_e32 v40, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 174: v_fma_mix_f32 v29, v0, v11, v27 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v27 >> 16u))); v29 = U(r0); }
	// 175: v_mul_f32_e32 v28, s64, v30
	if (ex) { float r0 = esc_fmul(F(s64), F(v30)); v28 = U(r0); }
	// 176: v_mul_f32_e32 v30, s82, v30
	if (ex) { float r0 = esc_fmul(F(s82), F(v30)); v30 = U(r0); }
	// 177: v_rsq_f32_e32 v37, v40
	if (ex) { v37 = U(inversesqrt(flush(F(v40)))); }
	// 178: v_sub_f32_e32 v40, v39, v41
	if (ex) { float r0 = esc_fsub(F(v39), F(v41)); v40 = U(r0); }
	if (ex) v39 = imov(3, 3, 1); // 179: v_interp_mov_f32_e32 v39, p20, attr3.w
	// 180: v_mul_f32_e32 v33, v37, v33
	if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v33 = U(r0); }
	// 181: v_mac_f32_e32 v41, v40, v31
	if (ex) { precise float r0 = F(v40) * F(v31); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 182: v_mul_f32_e32 v40, v37, v19
	if (ex) { float r0 = esc_fmul(F(v37), F(v19)); v40 = U(r0); }
	// 183: v_fma_mix_f32 v31, v0, v38, v26 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32(v26)); v31 = U(r0); }
	// 184: v_fma_mix_f32 v37, 1.0, v39, -v27 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v27))); v37 = U(r0); }
	// 185: v_mul_f32_e32 v18, v33, v18
	if (ex) { float r0 = esc_fmul(F(v33), F(v18)); v18 = U(r0); }
	// 186: v_mul_f32_e32 v17, v33, v17
	if (ex) { float r0 = esc_fmul(F(v33), F(v17)); v17 = U(r0); }
	// 187: v_mul_f32_e32 v32, v40, v34
	if (ex) { float r0 = esc_fmul(F(v40), F(v34)); v32 = U(r0); }
	// 188: v_mul_f32_e32 v34, v40, v35
	if (ex) { float r0 = esc_fmul(F(v40), F(v35)); v34 = U(r0); }
	// 189: v_madak_f32 v33, v19, v33, 0x358637bd
	if (ex) { precise float r0 = F(v19) * F(v33); precise float r1 = r0 + F(0x358637bdu); v33 = U(r1); }
	// 190: v_fma_mix_f32 v19, 1.0, v36, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v26 >> 16u)))); v19 = U(r0); }
	// 191: v_mac_f32_e32 v43, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 192: v_mac_f32_e32 v32, v15, v18
	if (ex) { precise float r0 = F(v15) * F(v18); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 193: v_mac_f32_e32 v34, v15, v17
	if (ex) { precise float r0 = F(v15) * F(v17); precise float r1 = r0 + F(v34); v34 = U(r1); }
	if (ex) v17 = imov(3, 1, 1); // 194: v_interp_mov_f32_e32 v17, p20, attr3.y
	// 195: v_fma_mix_f32 v15, v0, v19, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v26 >> 16u))); v15 = U(r0); }
	// 196: v_mul_f32_e32 v19, v22, v14
	if (ex) { float r0 = esc_fmul(F(v22), F(v14)); v19 = U(r0); }
	// 197: v_mul_f32_e32 v36, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v36 = U(r0); }
	// 199: v_min_f32_e32 v21, v21, v41
	if (ex) { v21 = U(fmin_e(F(v21), F(v41))); }
	// 200: v_fma_mix_f32 v11, 1.0, v17, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v26))); v11 = U(r0); }
	// 201: v_fma_mix_f32 v37, 1.0, v17, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v26 >> 16u)))); v37 = U(r0); }
	if (ex) v17 = imov(2, 0, 2); // 202: v_interp_mov_f32_e32 v17, p0, attr2.x
	// 203: v_mad_f32 v18, v34, v34, v36
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v36); v18 = U(r1); }
	// 204: v_sub_f32_e32 v38, v21, v41
	if (ex) { float r0 = esc_fsub(F(v21), F(v41)); v38 = U(r0); }
	// 205: v_fma_mix_f32 v27, 1.0, v39, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v27 >> 16u)))); v27 = U(r0); }
	// 206: v_sub_f32_e32 v39, 1.0, v42
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v39 = U(r0); }
	// 207: v_mac_f32_e32 v15, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 208: v_mac_f32_e32 v18, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 209: v_cvt_f32_i32_e32 v36, v17
	if (ex) { v36 = U(float(int(v17))); }
	// 210: v_mad_f32 v38, v30, v38, v41
	if (ex) { precise float r0 = F(v30) * F(v38); precise float r1 = r0 + F(v41); v38 = U(r1); }
	// 211: v_max_f32_e32 v35, 0, v39
	if (ex) { v35 = U(fmax_e(F(0x00000000u), F(v39))); }
	// 212: v_mad_f32 v39, v1, v11, v31
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v31); v39 = U(r1); }
	// 213: v_rsq_f32_e32 v18, v18
	if (ex) { v18 = U(inversesqrt(flush(F(v18)))); }
	// 214: v_mad_f32 v17, v1, v27, v29
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v29); v17 = U(r1); }
	// 215: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 216: v_sqrt_f32_e32 v35, v35
	if (ex) { v35 = U(sqrt(flush(F(v35)))); }
	// 217: v_mad_f32 v11, v16, -v39, v19
	if (ex) { precise float r0 = F(v16) * (-F(v39)); precise float r1 = r0 + F(v19); v11 = U(r1); }
	// 218: v_mul_f32_e32 v29, v18, v33
	if (ex) { float r0 = esc_fmul(F(v18), F(v33)); v29 = U(r0); }
	// 219: v_mul_f32_e32 v26, v39, v43
	if (ex) { float r0 = esc_fmul(F(v39), F(v43)); v26 = U(r0); }
	// 220: v_mul_f32_e32 v19, v15, v16
	if (ex) { float r0 = esc_fmul(F(v15), F(v16)); v19 = U(r0); }
	// 221: v_mul_f32_e32 v30, v18, v35
	if (ex) { float r0 = esc_fmul(F(v18), F(v35)); v30 = U(r0); }
	// 222: v_mul_f32_e32 v21, v36, v11
	if (ex) { float r0 = esc_fmul(F(v36), F(v11)); v21 = U(r0); }
	// 223: v_mul_f32_e32 v33, v29, v5
	if (ex) { float r0 = esc_fmul(F(v29), F(v5)); v33 = U(r0); }
	// 224: v_madak_f32 v5, v35, v29, 0x358637bd
	if (ex) { precise float r0 = F(v35) * F(v29); precise float r1 = r0 + F(0x358637bdu); v5 = U(r1); }
	// 225: v_mac_f32_e64 v26, -v15, v14
	if (ex) { precise float r0 = (-F(v15)) * F(v14); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 226: v_mul_f32_e32 v11, v30, v32
	if (ex) { float r0 = esc_fmul(F(v30), F(v32)); v11 = U(r0); }
	// 227: v_mul_f32_e32 v32, v29, v4
	if (ex) { float r0 = esc_fmul(F(v29), F(v4)); v32 = U(r0); }
	// 228: v_mul_f32_e32 v18, v30, v34
	if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v18 = U(r0); }
	// 229: v_mac_f32_e64 v19, -v22, v43
	if (ex) { precise float r0 = (-F(v22)) * F(v43); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 230: v_mul_f32_e32 v26, v36, v26
	if (ex) { float r0 = esc_fmul(F(v36), F(v26)); v26 = U(r0); }
	// 231: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 232: v_mac_f32_e32 v11, v28, v32
	if (ex) { precise float r0 = F(v28) * F(v32); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 233: v_mac_f32_e32 v18, v28, v33
	if (ex) { precise float r0 = F(v28) * F(v33); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 234: v_mul_f32_e32 v27, v36, v19
	if (ex) { float r0 = esc_fmul(F(v36), F(v19)); v27 = U(r0); }
	// 235: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 236: v_mul_f32_e32 v28, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v28 = U(r0); }
	// 237: v_mac_f32_e32 v28, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 238: v_mac_f32_e32 v28, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 239: v_rsq_f32_e32 v34, v28
	if (ex) { v34 = U(inversesqrt(flush(F(v28)))); }
	// 240: v_mul_f32_e32 v30, v34, v11
	if (ex) { float r0 = esc_fmul(F(v34), F(v11)); v30 = U(r0); }
	// 241: v_mul_f32_e32 v29, v34, v18
	if (ex) { float r0 = esc_fmul(F(v34), F(v18)); v29 = U(r0); }
	// 242: v_mul_f32_e32 v28, v34, v5
	if (ex) { float r0 = esc_fmul(F(v34), F(v5)); v28 = U(r0); }
	bool c242 = subgroupAny(m106); // 243: s_cbranch_vccz 143 (por carril: de la ola, como el emulador)
	if (c242) {
		// 244: v_fma_mix_f32 v24, 1.0, v24, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v23))); v24 = U(r0); }
		if (ex) v4 = imov(1, 1, 2); // 245: v_interp_mov_f32_e32 v4, p0, attr1.y
		// 246: v_fma_mix_f32 v5, 1.0, v25, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v23))); v5 = U(r0); }
		// 247: s_load_dword vcc_lo, s[84:85], 0x2d8
		s106 = ubo(31);
		// 248: s_load_dwordx2 s[12:13], s[72:73], 0x200
		s12 = ubo(32);
		s13 = ubo(33);
		if (ex) v31 = imov(1, 1, 0); // 250: v_interp_mov_f32_e32 v31, p10, attr1.y
		// 251: v_fma_mix_f32 v19, v0, v24, v23 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v23)); v19 = U(r0); }
		if (ex) v24 = imov(1, 1, 1); // 252: v_interp_mov_f32_e32 v24, p20, attr1.y
		// 253: s_load_dwordx2 s[14:15], s[72:73], 0x1d0
		s14 = ubo(34);
		s15 = ubo(35);
		// 254: s_load_dwordx4 s[8:11], s[72:73], 0x1c0
		s8 = ubo(36);
		s9 = ubo(37);
		s10 = ubo(38);
		// 255: v_fma_mix_f32 v23, 1.0, v31, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v4))); v23 = U(r0); }
		// 256: v_fma_mix_f32 v25, 1.0, v31, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v4 >> 16u)))); v25 = U(r0); }
		// 257: v_mac_f32_e32 v19, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 258: v_fma_mix_f32 v5, 1.0, v24, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v4))); v5 = U(r0); }
		// 259: v_fma_mix_f32 v24, 1.0, v24, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v4 >> 16u)))); v24 = U(r0); }
		// 260: v_fma_mix_f32 v23, v0, v23, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v4)); v23 = U(r0); }
		// 261: v_fma_mix_f32 v25, v0, v25, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v4 >> 16u))); v25 = U(r0); }
		// 263: v_add_f32_e32 v31, vcc_lo, v19
		if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v31 = U(r0); }
		// 264: s_load_dword s76, s[72:73], 0x1f0
		s76 = ubo(39);
		// 265: v_mac_f32_e32 v23, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
		// 266: v_mac_f32_e32 v25, v24, v1
		if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
		// 267: v_sub_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v31 = U(r0); }
		// 268: s_load_dword vcc_lo, s[84:85], 0x300
		s106 = ubo(40);
		// 270: v_mad_f32 v4, vcc_lo, s12, v12
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v12); v4 = U(r1); }
		// 271: v_mad_f32 v5, vcc_lo, s13, v13
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v13); v5 = U(r1); }
		// 272: s_load_dwordx2 vcc, s[84:85], 0x2d0
		s106 = ubo(41);
		s107 = ubo(42);
		// 274: v_add_f32_e32 v13, vcc_lo, v23
		if (ex) { float r0 = esc_fadd(F(s106), F(v23)); v13 = U(r0); }
		// 275: v_add_f32_e32 v12, vcc_hi, v25
		if (ex) { float r0 = esc_fadd(F(s107), F(v25)); v12 = U(r0); }
		// 276: image_sample v[4:5], v[4:5], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx10, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 277: v_sub_f32_e32 v32, vcc_lo, v13
		if (ex) { float r0 = esc_fsub(F(s106), F(v13)); v32 = U(r0); }
		// 278: v_sub_f32_e32 v25, vcc_hi, v12
		if (ex) { float r0 = esc_fsub(F(s107), F(v12)); v25 = U(r0); }
		// 279: s_load_dwordx2 vcc, s[72:73], 0x1e0
		s106 = ubo(43);
		s107 = ubo(44);
		// 281: v_mul_f32_e32 v33, vcc_lo, v28
		if (ex) { float r0 = esc_fmul(F(s106), F(v28)); v33 = U(r0); }
		// 282: s_load_dword vcc_lo, s[72:73], 0x1d8
		s106 = ubo(45);
		// 283: v_mul_f32_e32 v19, v32, v32
		if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v19 = U(r0); }
		// 285: v_sub_f32_sdwa v24, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v24 = U(r0); }
		// 286: s_load_dword vcc_lo, s[84:85], 0x970
		s106 = ubo(46);
		// 288: v_mul_f32_sdwa v13, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v13 = U(r0); }
		// 289: v_mul_f32_sdwa v12, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v12 = U(r0); }
		// 290: v_mac_f32_e32 v19, v25, v25
		if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 291: v_rcp_f32_e32 v24, v24
		if (ex) { v24 = U((1.0 / flush(F(v24)))); }
		// 292: v_mul_f32_sdwa v23, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v23 = U(r0); }
		// 293: v_mac_f32_e32 v19, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 294: v_rsq_f32_e32 v34, v19
		if (ex) { v34 = U(inversesqrt(flush(F(v19)))); }
		// 295: v_mul_f32_e32 v32, v34, v32
		if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v32 = U(r0); }
		// 296: v_mul_f32_e32 v25, v34, v25
		if (ex) { float r0 = esc_fmul(F(v34), F(v25)); v25 = U(r0); }
		// 297: v_mul_f32_e32 v31, v34, v31
		if (ex) { float r0 = esc_fmul(F(v34), F(v31)); v31 = U(r0); }
		// 299: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 300: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 301: v_mul_f32_e32 v34, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v34 = U(r0); }
		// 302: v_mac_f32_e32 v34, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 303: v_sub_f32_e32 v34, 1.0, v34
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
		// 304: v_max_f32_e32 v34, 0, v34
		if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
		// 305: v_sqrt_f32_e32 v34, v34
		if (ex) { v34 = U(sqrt(flush(F(v34)))); }
		// 306: v_mul_f32_e32 v19, v30, v34
		if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v19 = U(r0); }
		// 307: v_mul_f32_e32 v36, v29, v34
		if (ex) { float r0 = esc_fmul(F(v29), F(v34)); v36 = U(r0); }
		// 308: v_madak_f32 v34, v28, v34, 0x358637bd
		if (ex) { precise float r0 = F(v28) * F(v34); precise float r1 = r0 + F(0x358637bdu); v34 = U(r1); }
		// 309: v_mac_f32_e32 v19, v4, v33
		if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 310: v_mac_f32_e32 v36, v5, v33
		if (ex) { precise float r0 = F(v5) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 311: v_mul_f32_e32 v5, v19, v19
		if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v5 = U(r0); }
		// 312: v_mac_f32_e32 v5, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 313: v_mac_f32_e32 v5, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 314: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 315: v_mad_f32 v35, v34, v5, -1.0
		if (ex) { precise float r0 = F(v34) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
		// 316: v_mul_f32_e32 v34, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v34 = U(r0); }
		// 317: v_mad_f32 v5, vcc_hi, v35, 1.0
		if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 318: v_mul_f32_e32 v33, v34, v36
		if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v33 = U(r0); }
		// 319: v_mul_f32_e32 v34, v34, v19
		if (ex) { float r0 = esc_fmul(F(v34), F(v19)); v34 = U(r0); }
		// 320: v_mul_f32_e32 v35, v14, v34
		if (ex) { float r0 = esc_fmul(F(v14), F(v34)); v35 = U(r0); }
		// 321: v_mul_f32_e32 v4, v43, v34
		if (ex) { float r0 = esc_fmul(F(v43), F(v34)); v4 = U(r0); }
		// 322: v_mul_f32_e32 v34, v16, v34
		if (ex) { float r0 = esc_fmul(F(v16), F(v34)); v34 = U(r0); }
		// 323: v_mad_f32 v19, v27, v33, v35
		if (ex) { precise float r0 = F(v27) * F(v33); precise float r1 = r0 + F(v35); v19 = U(r1); }
		// 324: v_mac_f32_e32 v4, v33, v21
		if (ex) { precise float r0 = F(v33) * F(v21); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 325: v_mac_f32_e32 v34, v33, v26
		if (ex) { precise float r0 = F(v33) * F(v26); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 326: v_mac_f32_e32 v19, v5, v39
		if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 327: v_mac_f32_e32 v4, v5, v15
		if (ex) { precise float r0 = F(v5) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 328: v_mac_f32_e32 v34, v5, v22
		if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 329: v_mul_f32_e32 v5, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v5 = U(r0); }
		// 330: v_mul_f32_e32 v32, v34, v32
		if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v32 = U(r0); }
		// 331: v_mac_f32_e32 v5, v19, v19
		if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 332: v_mac_f32_e32 v32, v25, v19
		if (ex) { precise float r0 = F(v25) * F(v19); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 333: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 334: v_mac_f32_e32 v32, v31, v4
		if (ex) { precise float r0 = F(v31) * F(v4); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 335: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 336: v_mul_f32_e32 v4, v5, v32
		if (ex) { float r0 = esc_fmul(F(v5), F(v32)); v4 = U(r0); }
		// 337: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 338: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 339: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 340: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 341: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 342: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 343: v_mul_f32_sdwa v5, v24, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v24), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 344: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 345: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 346: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 347: v_mul_f32_e32 v31, v13, v5
		if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v31 = U(r0); }
		// 348: v_mul_f32_e32 v37, v12, v5
		if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v37 = U(r0); }
		// 349: v_mul_f32_e32 v40, v23, v5
		if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v40 = U(r0); }
	}
	// 350: v_mul_f32_e32 v13, v30, v16
	if (ex) { float r0 = esc_fmul(F(v30), F(v16)); v13 = U(r0); }
	// 351: v_mul_f32_e32 v14, v30, v14
	if (ex) { float r0 = esc_fmul(F(v30), F(v14)); v14 = U(r0); }
	// 352: v_mul_f32_e32 v18, v30, v43
	if (ex) { float r0 = esc_fmul(F(v30), F(v43)); v18 = U(r0); }
	// 353: v_interp_p1_f32_e32 v12, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 354: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 355: v_mad_f32 v16, v29, v26, v13
	if (ex) { precise float r0 = F(v29) * F(v26); precise float r1 = r0 + F(v13); v16 = U(r1); }
	// 356: v_mad_f32 v13, v29, v27, v14
	if (ex) { precise float r0 = F(v29) * F(v27); precise float r1 = r0 + F(v14); v13 = U(r1); }
	// 357: v_mac_f32_e32 v18, v21, v29
	if (ex) { precise float r0 = F(v21) * F(v29); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v12 = iattr(0, 2); // 358: v_interp_p2_f32_e32 v12, v1, attr0.z
	// 359: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 360: v_mac_f32_e32 v16, v22, v28
	if (ex) { precise float r0 = F(v22) * F(v28); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 361: v_mac_f32_e32 v13, v39, v28
	if (ex) { precise float r0 = F(v39) * F(v28); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 362: v_mad_f32 v14, v28, v15, v18
	if (ex) { precise float r0 = F(v28) * F(v15); precise float r1 = r0 + F(v18); v14 = U(r1); }
	// 363: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	if (ex) v5 = iattr(0, 1); // 364: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 365: v_mul_f32_e32 v18, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v18 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 366: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 367: v_mad_f32 v1, v38, s76, -v38
	if (ex) { precise float r0 = F(v38) * F(s76); precise float r1 = r0 + (-F(v38)); v1 = U(r1); }
	// 368: s_load_dwordx2 vcc, s[84:85], 0x2a8
	s106 = ubo(47);
	s107 = ubo(48);
	// 369: v_mul_f32_e32 v5, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v5 = U(r0); }
	// 370: v_mac_f32_e32 v18, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 371: v_mul_f32_e32 v0, v12, v0
	if (ex) { float r0 = esc_fmul(F(v12), F(v0)); v0 = U(r0); }
	// 372: v_mul_f32_e32 v4, v40, v20
	if (ex) { float r0 = esc_fmul(F(v40), F(v20)); v4 = U(r0); }
	// 373: v_mac_f32_e32 v38, v1, v20
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 374: v_mad_f32 v23, -0.5, v5, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 375: v_mac_f32_e32 v18, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 376: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 377: v_mul_f32_e32 v1, v31, v20
	if (ex) { float r0 = esc_fmul(F(v31), F(v20)); v1 = U(r0); }
	// 378: v_mul_f32_e32 v5, v37, v20
	if (ex) { float r0 = esc_fmul(F(v37), F(v20)); v5 = U(r0); }
	// 380: v_mad_f32 v23, v3, vcc_hi, -v23
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v23)); v23 = U(r1); }
	// 381: v_rsq_f32_e32 v18, v18
	if (ex) { v18 = U(inversesqrt(flush(F(v18)))); }
	// 382: v_mad_f32 v0, vcc_lo, v2, -v0
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 383: s_load_dword vcc_lo, s[72:73], 0x20
	s106 = ubo(49);
	// 385: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	m0 = ex; // 386: s_mov_b64 s[0:1], exec
	// 387: v_mul_f32_e32 v19, v18, v16
	if (ex) { float r0 = esc_fmul(F(v18), F(v16)); v19 = U(r0); }
	// 388: v_mul_f32_e32 v20, v18, v14
	if (ex) { float r0 = esc_fmul(F(v18), F(v14)); v20 = U(r0); }
	// 389: v_mul_f32_e32 v16, v18, v13
	if (ex) { float r0 = esc_fmul(F(v18), F(v13)); v16 = U(r0); }
	// 390: v_mad_f32 v13, |v18|, |v13|, |v19|
	if (ex) { precise float r0 = abs(F(v18)) * abs(F(v13)); precise float r1 = r0 + abs(F(v19)); v13 = U(r1); }
	// 391: v_mac_f32_e64 v13, |v14|, |v18|
	if (ex) { precise float r0 = abs(F(v14)) * abs(F(v18)); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 392: v_rcp_f32_e32 v13, v13
	if (ex) { v13 = U((1.0 / flush(F(v13)))); }
	// 393: v_mul_f32_e32 v14, v13, v20
	if (ex) { float r0 = esc_fmul(F(v13), F(v20)); v14 = U(r0); }
	// 394: v_mul_f32_e32 v18, v13, v19
	if (ex) { float r0 = esc_fmul(F(v13), F(v19)); v18 = U(r0); }
	// 395: v_mul_f32_e32 v16, v13, v16
	if (ex) { float r0 = esc_fmul(F(v13), F(v16)); v16 = U(r0); }
	// 396: v_mov_b32_e32 v13, v18
	if (ex) { v13 = v18; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 397: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v18)); // 399: v_cmp_le_f32_e32 vcc, 0, v18
	// 400: v_add_f32_sdwa v13, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v13 = U(r0); }
	// 401: v_add_f32_sdwa v14, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v14 = U(r0); }
	// 402: v_cndmask_b32_sdwa v13, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v13))) : v13); }
	m106 = ex && (F(0x00000000u) <= F(v16)); // 403: v_cmp_le_f32_e32 vcc, 0, v16
	// 404: v_cndmask_b32_sdwa v16, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v14))) : v14); }
	ex = m0; // 405: s_mov_b64 exec, s[0:1]
	// 406: s_load_dword vcc_lo, s[72:73], 0x24
	s106 = ubo(50);
	// 407: v_max_f32_sdwa v14, 0, v17 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v17)), 0.0, 1.0); v14 = U(cl); }
	// 408: v_fma_f32 v18, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 409: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 410: v_log_f32_sdwa v16, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v8))))); }
	// 411: v_add_f32_sdwa v8, |v22|, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v39))); v8 = U(r0); }
	// 412: v_mad_f32 v17, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 413: v_mad_f32 v18, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 414: v_mul_f32_e32 v20, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v20 = U(r0); }
	// 416: v_max_f32_sdwa v14, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v14 = U(cl); }
	// 417: v_fma_f32 v9, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 418: v_cvt_u32_f32_e32 v19, v17
	if (ex) { v19 = cvt_u32(F(v17)); }
	// 419: v_cvt_u32_f32_e32 v21, v18
	if (ex) { v21 = cvt_u32(F(v18)); }
	// 420: v_exp_f32_e32 v13, v20
	if (ex) { v13 = U(exp2(flush(F(v20)))); }
	// 421: v_mul_f32_e32 v17, 0x437f0000, v38
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v38)); v17 = U(r0); }
	// 422: v_mul_f32_e32 v16, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v16 = U(r0); }
	// 423: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	// 424: v_add_f32_sdwa v18, v8, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v8), abs(F(v15))); v18 = U(r0); }
	// 425: v_lshl_or_b32 v19, v19, 4, 0x8001
	if (ex) { v19 = ((v19 << (0x00000004u & 31u)) | 0x00008001u); }
	// 426: v_mad_f32 v20, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 427: v_and_b32_e32 v12, 0xfff, v21
	if (ex) { v12 = (0x00000fffu & v21); }
	// 428: v_mad_f32 v9, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 429: v_mul_f32_e32 v8, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v8 = U(r0); }
	// 430: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 431: v_exp_f32_e32 v14, v16
	if (ex) { v14 = U(exp2(flush(F(v16)))); }
	// 432: v_mul_f32_e32 v16, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v16 = U(r0); }
	// 433: v_rcp_f32_e32 v7, v18
	if (ex) { v7 = U((1.0 / flush(F(v18)))); }
	// 434: v_and_b32_e32 v17, 0xff0080f1, v19
	if (ex) { v17 = (0xff0080f1u & v19); }
	// 435: v_cvt_u32_f32_e32 v18, v20
	if (ex) { v18 = cvt_u32(F(v20)); }
	// 436: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 437: v_lshlrev_b32_e32 v12, 12, v12
	if (ex) { v12 = (v12 << (0x0000000cu & 31u)); }
	// 438: v_cvt_u32_f32_e32 v19, v9
	if (ex) { v19 = cvt_u32(F(v9)); }
	// 439: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 440: v_cvt_pk_u8_f32 v8, v8, 2, v13
	if (ex) { v8 = cvt_pk_u8(F(v8), 0x00000002u, v13); }
	// 441: v_mul_f32_e32 v13, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v13 = U(r0); }
	// 442: v_exp_f32_e32 v14, v16
	if (ex) { v14 = U(exp2(flush(F(v16)))); }
	// 443: v_mul_f32_e32 v9, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v9 = U(r0); }
	// 444: v_lshl_or_b32 v15, v18, 20, v17
	if (ex) { v15 = ((v18 << (0x00000014u & 31u)) | v17); }
	// 445: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 446: v_and_or_b32 v12, 0xfff, v19, v12
	if (ex) { v12 = ((0x00000fffu & v19) | v12); }
	// 447: v_mul_f32_e32 v16, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v16 = U(r0); }
	// 448: v_cvt_pk_u8_f32 v13, v13, 1, v8
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v8); }
	// 449: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 450: v_mul_f32_e32 v10, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v10 = U(r0); }
	// 451: v_cvt_pk_u8_f32 v6, v6, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, v15); }
	// 452: v_cvt_pk_u8_f32 v8, v16, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v16), 0x00000003u, v12); }
	// 453: v_mul_f32_e32 v11, v7, v39
	if (ex) { float r0 = esc_fmul(F(v7), F(v39)); v11 = U(r0); }
	// 454: v_cvt_pk_u8_f32 v7, v14, 0, v13
	if (ex) { v7 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 455: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 456: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 458: v_cmp_le_f32_e32 vcc, 0, v10
	// 459: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 460: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 461: v_cmp_le_f32_e32 vcc, 0, v11
	// 462: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 463: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m0; // 464: s_mov_b64 exec, s[0:1]
	// 465: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 466: v_mul_f32_e32 v5, 0x3a83126f, v5
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v5)); v5 = U(r0); }
	// 467: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 468: v_mul_f32_e32 v4, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v4 = U(r0); }
	// 469: v_max_f32_sdwa v3, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v3 = U(cl); }
	// 470: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 471: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 472: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 473: v_cvt_pkrtz_f16_f32_e32 v0, v0, v23
	if (ex) { v0 = pkrtz(F(v0), F(v23)); }
	// 474: v_mad_f32 v11, 0x41700000, v3, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v3); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 475: v_cvt_pkrtz_f16_f32_e64 v3, v4, 0
	if (ex) { v3 = pkrtz(F(v4), F(0x00000000u)); }
	// 476: v_cvt_pkrtz_f16_f32_e32 v1, v1, v5
	if (ex) { v1 = pkrtz(F(v1), F(v5)); }
	// 477: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 478: v_cvt_u32_f32_e32 v4, v10
	if (ex) { v4 = cvt_u32(F(v10)); }
	// 479: v_cvt_u32_f32_e32 v9, v11
	if (ex) { v9 = cvt_u32(F(v11)); }
	// 480: v_lshlrev_b32_sdwa v2, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v2 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 481: v_and_or_b32 v2, 0xff, v4, v2
	if (ex) { v2 = ((0x000000ffu & v4) | v2); }
	// 482: v_lshl_or_b32 v2, v9, 16, v2
	if (ex) { v2 = ((v9 << (0x00000010u & 31u)) | v2); }
	// 483: v_and_b32_e32 v2, 0xf0ffffff, v2
	if (ex) { v2 = (0xf0ffffffu & v2); }
	ex = m74; // 484: s_mov_b64 exec, s[74:75]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 485: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v8, 0u, 0u, 0u); // 486: exp mrt1 v8, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 487: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 488: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 489: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v3, 0u, 0u); // 490: exp mrt5 v1, v1, v3, v3 done compr
}
