// GENERADO por tools/rn/escena/gen.py desde 24794912975b02e5 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s90 = 0x3d4ccccdu; // 5: s_mov_b32 s90, 0x3d4ccccd
	// 12: s_load_dwordx2 s[78:79], s[72:73], 0x188
	s78 = ubo(0);
	s79 = ubo(1);
	// 13: s_load_dword vcc_lo, s[72:73], 0x164
	s106 = ubo(2);
	// 14: s_load_dwordx2 s[82:83], s[72:73], 0x1c4
	s82 = ubo(3);
	s83 = ubo(4);
	// 15: s_load_dwordx2 s[84:85], s[72:73], 0x248
	s84 = ubo(5);
	s85 = ubo(6);
	// 17: s_load_dwordx4 s[0:3], s[72:73], 0x50
	s0 = ubo(7);
	s1 = ubo(8);
	s2 = ubo(9);
	// 18: s_load_dword s88, s[72:73], 0x40
	s88 = ubo(10);
	// 19: s_load_dwordx2 s[86:87], s[72:73], 0x2c0
	s86 = ubo(11);
	s87 = ubo(12);
	// 20: s_load_dwordx8 s[60:67], s[72:73], 0x70
	s60 = ubo(13);
	s61 = ubo(14);
	s62 = ubo(15);
	s63 = ubo(16);
	s64 = ubo(17);
	s65 = ubo(18);
	s66 = ubo(19);
	s67 = ubo(20);
	// 21: s_load_dword s91, s[72:73], 0x9c
	s91 = ubo(21);
	// 22: s_load_dword s89, s[72:73], 0x1f0
	s89 = ubo(22);
	m76 = ex; // 23: s_mov_b64 s[76:77], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	// 26: s_load_dwordx2 s[80:81], s[74:75], 0x6b4
	s80 = ubo(23);
	s81 = ubo(24);
	if (ex) v21 = imov(2, 1, 2); // 27: v_interp_mov_f32_e32 v21, p0, attr2.y
	if (ex) v25 = imov(2, 1, 0); // 28: v_interp_mov_f32_e32 v25, p10, attr2.y
	if (ex) v6 = imov(2, 2, 2); // 29: v_interp_mov_f32_e32 v6, p0, attr2.z
	if (ex) v4 = imov(2, 2, 1); // 30: v_interp_mov_f32_e32 v4, p20, attr2.z
	if (ex) v7 = imov(2, 2, 0); // 31: v_interp_mov_f32_e32 v7, p10, attr2.z
	if (ex) v22 = imov(2, 1, 1); // 32: v_interp_mov_f32_e32 v22, p20, attr2.y
	// 33: v_fma_mix_f32 v5, 1.0, v25, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v21 >> 16u)))); v5 = U(r0); }
	if (ex) v14 = imov(3, 2, 2); // 34: v_interp_mov_f32_e32 v14, p0, attr3.z
	if (ex) v12 = imov(3, 2, 0); // 35: v_interp_mov_f32_e32 v12, p10, attr3.z
	// 36: v_fma_mix_f32 v10, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 37: v_fma_mix_f32 v8, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v8 = U(r0); }
	// 38: v_fma_mix_f32 v11, v0, v5, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v21 >> 16u))); v11 = U(r0); }
	// 39: v_fma_mix_f32 v5, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v5 = U(r0); }
	// 40: v_fma_mix_f32 v4, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v4 = U(r0); }
	// 41: v_fma_mix_f32 v10, v0, v10, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v6 >> 16u))); v10 = U(r0); }
	// 42: v_fma_mix_f32 v7, 1.0, v22, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v21 >> 16u)))); v7 = U(r0); }
	// 43: v_fma_mix_f32 v9, v0, v8, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v6)); v9 = U(r0); }
	if (ex) v6 = imov(2, 3, 0); // 44: v_interp_mov_f32_e32 v6, p10, attr2.w
	if (ex) v15 = imov(3, 3, 2); // 45: v_interp_mov_f32_e32 v15, p0, attr3.w
	// 46: v_mac_f32_e32 v10, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	if (ex) v4 = imov(2, 3, 1); // 47: v_interp_mov_f32_e32 v4, p20, attr2.w
	// 48: v_mad_f32 v8, v1, v7, v11
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v11); v8 = U(r1); }
	// 49: v_mac_f32_e32 v9, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	if (ex) v5 = imov(2, 3, 2); // 50: v_interp_mov_f32_e32 v5, p0, attr2.w
	if (ex) v13 = imov(3, 3, 0); // 51: v_interp_mov_f32_e32 v13, p10, attr3.w
	// 52: v_fma_mix_f32 v24, 1.0, v12, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v14 >> 16u)))); v24 = U(r0); }
	if (ex) v18 = imov(3, 2, 1); // 53: v_interp_mov_f32_e32 v18, p20, attr3.z
	// 54: image_sample v37, v[8:9], s[28:35], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v8), F(v9))); if (ex) { v37 = U(r[0]); } }
	// 55: v_fma_mix_f32 v11, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v11 = U(r0); }
	// 56: v_fma_mix_f32 v7, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v7 = U(r0); }
	// 57: v_fma_mix_f32 v6, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v6 = U(r0); }
	// 58: v_fma_mix_f32 v4, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v4 = U(r0); }
	// 59: v_fma_mix_f32 v19, 1.0, v13, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v15))); v19 = U(r0); }
	// 60: v_fma_mix_f32 v11, v0, v11, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v5)); v11 = U(r0); }
	if (ex) v20 = imov(3, 3, 1); // 61: v_interp_mov_f32_e32 v20, p20, attr3.w
	// 62: image_sample v[16:17], v[8:9], s[20:27], s[68:71] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v8), F(v9))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 63: v_fma_mix_f32 v28, 1.0, v18, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v14 >> 16u)))); v28 = U(r0); }
	// 64: v_fma_mix_f32 v34, v0, v19, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v15)); v34 = U(r0); }
	// 65: v_mac_f32_e32 v11, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 66: v_fma_mix_f32 v15, 1.0, v20, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v15))); v15 = U(r0); }
	if (ex) v27 = imov(3, 0, 0); // 67: v_interp_mov_f32_e32 v27, p10, attr3.x
	if (ex) v20 = imov(3, 1, 2); // 68: v_interp_mov_f32_e32 v20, p0, attr3.y
	// 69: image_sample v30, v[8:9], s[36:43], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v8), F(v9))); if (ex) { v30 = U(r[1]); } }
	// 70: v_rcp_f32_e32 v32, vcc_lo
	if (ex) { v32 = U((1.0 / flush(F(s106)))); }
	// 71: v_mac_f32_e32 v34, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 72: s_load_dword vcc_lo, s[72:73], 0x1b8
	s106 = ubo(25);
	// 73: v_max_f32_sdwa v33, s90, s78 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v33 = U(fmax_e(F(s90), F(s78))); }
	// 75: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 76: s_load_dword vcc_lo, s[72:73], 0xd4
	s106 = ubo(26);
	// 77: v_fma_mix_f32 v23, 1.0, v12, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v14))); v23 = U(r0); }
	// 78: image_sample v[12:13], v[8:9], s[44:51], s[68:71] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v8), F(v9))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); } }
	// 79: v_max_f32_sdwa v31, s90, s82 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v31 = U(fmax_e(F(s90), F(s82))); }
	if (ex) v26 = imov(3, 1, 1); // 80: v_interp_mov_f32_e32 v26, p20, attr3.y
	if (ex) v19 = imov(3, 0, 1); // 81: v_interp_mov_f32_e32 v19, p20, attr3.x
	// 82: v_fma_mix_f32 v29, v0, v23, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v14)); v29 = U(r0); }
	// 83: v_rcp_f32_e32 v23, v33
	if (ex) { v23 = U((1.0 / flush(F(v33)))); }
	// 84: v_rcp_f32_e32 v33, v31
	if (ex) { v33 = U((1.0 / flush(F(v31)))); }
	// 85: v_fma_mix_f32 v49, 1.0, v26, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v20 >> 16u)))); v49 = U(r0); }
	// 86: v_fma_mix_f32 v18, 1.0, v18, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v14))); v18 = U(r0); }
	// 87: v_fma_mix_f32 v14, v0, v24, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v14 >> 16u))); v14 = U(r0); }
	// 88: v_fma_mix_f32 v41, 1.0, v26, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v20))); v41 = U(r0); }
	// 90: v_rcp_f32_e32 v24, vcc_lo
	if (ex) { v24 = U((1.0 / flush(F(s106)))); }
	// 91: s_load_dword vcc_lo, s[72:73], 0x224
	s106 = ubo(27);
	// 92: v_mad_f32 v18, v1, v18, v29
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v29); v18 = U(r1); }
	// 93: v_mac_f32_e32 v14, v28, v1
	if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v28 = imov(3, 0, 2); // 94: v_interp_mov_f32_e32 v28, p0, attr3.x
	// 96: v_rcp_f32_e32 v36, vcc_lo
	if (ex) { v36 = U((1.0 / flush(F(s106)))); }
	s106 = 0x3e99999au; // 97: s_mov_b32 vcc_lo, 0x3e99999a
	// 98: v_sub_f32_sdwa v31, s64, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s64), F(s66)); v31 = U(r0); }
	// 99: image_sample v[14:15], [v14, v34], s[12:19], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v34))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	// 100: v_fma_mix_f32 v40, 1.0, v27, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v28))); v40 = U(r0); }
	if (ex) v34 = imov(3, 1, 0); // 101: v_interp_mov_f32_e32 v34, p10, attr3.y
	// 102: v_mul_f32_sdwa v39, vcc_lo, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s0)); v39 = U(r0); }
	m106 = ex && (F(s80) >= F(0x00000000u)); // 103: v_cmp_ge_f32_sdwa vcc, s80, 0 src0_sel:DWORD src1_sel:DWORD
	// 104: v_fma_mix_f32 v29, 1.0, v27, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v28 >> 16u)))); v29 = U(r0); }
	// 105: v_fma_mix_f32 v27, 1.0, v19, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v28))); v27 = U(r0); }
	// 106: v_fma_mix_f32 v19, 1.0, v19, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v28 >> 16u)))); v19 = U(r0); }
	// 107: v_sub_f32_sdwa v46, s65, s67 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s65), F(s67)); v46 = U(r0); }
	// 108: v_mad_f32 v31, 0x3f4ccccd, v31, s66
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v31); precise float r1 = r0 + F(s66); v31 = U(r1); }
	// 109: v_fma_mix_f32 v38, v0, v29, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v28 >> 16u))); v38 = U(r0); }
	// 110: v_fma_mix_f32 v29, v0, v40, v28 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32(v28)); v29 = U(r0); }
	// 111: v_fma_mix_f32 v40, 1.0, v34, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v20 >> 16u)))); v40 = U(r0); }
	// 112: v_madmk_f32 v28, s1, 0x3f170a3d, v39
	if (ex) { precise float r0 = F(s1) * F(0x3f170a3du); precise float r1 = r0 + F(v39); v28 = U(r1); }
	// 113: v_fma_mix_f32 v39, 1.0, v34, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v20))); v39 = U(r0); }
	// 114: v_max_f32_sdwa v34, s90, s84 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = U(fmax_e(F(s90), F(s84))); }
	// 115: v_mad_f32 v19, v1, v19, v38
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v38); v19 = U(r1); }
	// 116: v_fma_mix_f32 v48, v0, v40, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32((v20 >> 16u))); v48 = U(r0); }
	// 117: v_madmk_f32 v53, s2, 0x3de147ae, v28
	if (ex) { precise float r0 = F(s2) * F(0x3de147aeu); precise float r1 = r0 + F(v28); v53 = U(r1); }
	// 118: v_fma_mix_f32 v38, v0, v39, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32(v20)); v38 = U(r0); }
	// 119: v_fma_mix_f32 v20, v0, v7, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v5 >> 16u))); v20 = U(r0); }
	// 120: v_rcp_f32_e32 v39, v34
	if (ex) { v39 = U((1.0 / flush(F(v34)))); }
	if (ex) v40 = imov(1, 3, 2); // 121: v_interp_mov_f32_e32 v40, p0, attr1.w
	// 122: v_sub_f32_e32 v42, s2, v53
	if (ex) { float r0 = esc_fsub(F(s2), F(v53)); v42 = U(r0); }
	// 123: v_sub_f32_e32 v45, s0, v53
	if (ex) { float r0 = esc_fsub(F(s0), F(v53)); v45 = U(r0); }
	// 124: v_mac_f32_e32 v20, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 125: image_sample v[4:7], v[10:11], s[4:11], s[68:71] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 126: v_sub_f32_e32 v44, s1, v53
	if (ex) { float r0 = esc_fsub(F(s1), F(v53)); v44 = U(r0); }
	// 128: v_mad_f32 v26, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 129: v_mad_f32 v28, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 130: v_mad_f32 v17, v1, v27, v29
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v29); v17 = U(r1); }
	// 131: v_mad_f32 v16, v1, v41, v38
	if (ex) { precise float r0 = F(v1) * F(v41); precise float r1 = r0 + F(v38); v16 = U(r1); }
	// 132: v_mad_f32 v41, 2.0, v37, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v37); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 133: v_mul_f32_e32 v55, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v55 = U(r0); }
	// 134: v_mul_f32_e32 v38, s63, v26
	if (ex) { float r0 = esc_fmul(F(s63), F(v26)); v38 = U(r0); }
	// 135: v_mul_f32_e32 v50, v17, v18
	if (ex) { float r0 = esc_fmul(F(v17), F(v18)); v50 = U(r0); }
	// 136: v_cvt_f32_i32_e32 v43, v40
	if (ex) { v43 = U(float(int(v40))); }
	// 137: v_sub_f32_sdwa v34, s60, s61 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s60), F(s61)); v34 = U(r0); }
	// 138: v_mac_f32_e32 v55, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 139: v_mul_f32_sdwa v47, -v28, v38 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v28)), F(v38)); v47 = U(r0); }
	m0 = ex && !(F(s89) <= F(s88)); // 140: v_cmp_nle_f32_sdwa s[0:1], s89, s88 src0_sel:DWORD src1_sel:DWORD
	// 141: v_mov_b32_e32 v61, 0
	if (ex) { v61 = 0x00000000u; }
	// 142: v_mov_b32_e32 v54, 0
	if (ex) { v54 = 0x00000000u; }
	// 143: v_mov_b32_e32 v62, 0
	if (ex) { v62 = 0x00000000u; }
	// 144: v_mov_b32_e32 v56, 0
	if (ex) { v56 = 0x00000000u; }
	// 145: v_mov_b32_e32 v58, 0
	if (ex) { v58 = 0x00000000u; }
	// 146: v_mov_b32_e32 v59, 1.0
	if (ex) { v59 = 0x3f800000u; }
	// 147: v_mov_b32_e32 v60, 0
	if (ex) { v60 = 0x00000000u; }
	// 148: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 149: v_mov_b32_e32 v29, 1.0
	if (ex) { v29 = 0x3f800000u; }
	// 150: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 151: v_mov_b32_e32 v57, 0
	if (ex) { v57 = 0x00000000u; }
	// 152: s_load_dwordx2 s[94:95], s[72:73], 0x94
	s94 = ubo(28);
	s95 = ubo(29);
	m92 = ex; // 153: s_mov_b64 s[92:93], exec
	// 155: v_cndmask_b32_sdwa v15, v15, s80, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? s80 : v15); }
	// 156: s_load_dword vcc_lo, s[72:73], 0xf8
	s106 = ubo(30);
	// 158: v_mad_f32 v6, 2.0, s79, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s79); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 159: v_mad_f32 v5, 2.0, s83, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s83); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 160: v_mad_f32 v37, 2.0, s85, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s85); precise float r1 = r0 + F(v7); v37 = U(r1); }
	// 162: v_mad_f32 v4, 2.0, vcc_lo, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 163: s_load_dword vcc_lo, s[72:73], 0x2ac
	s106 = ubo(31);
	// 164: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 166: v_rcp_f32_e32 v51, vcc_lo
	if (ex) { v51 = U((1.0 / flush(F(s106)))); }
	// 167: v_add_f32_e32 v37, -1.0, v37
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v37)); v37 = U(r0); }
	// 168: v_mad_f32 v7, v1, v49, v48
	if (ex) { precise float r0 = F(v1) * F(v49); precise float r1 = r0 + F(v48); v7 = U(r1); }
	// 169: v_add_f32_e32 v48, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v48 = U(r0); }
	// 170: v_mul_f32_sdwa v6, v32, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v32), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 171: v_mul_f32_sdwa v51, s86, v51 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s86), F(v51)); float cl = clamp(r0, 0.0, 1.0); v51 = U(cl); }
	// 172: v_mul_f32_sdwa v32, v36, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v36), F(v37)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 173: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 174: v_mul_f32_sdwa v35, v35, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v48)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 175: v_add_f32_e32 v37, s78, v6
	if (ex) { float r0 = esc_fadd(F(s78), F(v6)); v37 = U(r0); }
	// 176: v_mul_f32_e32 v49, v20, v7
	if (ex) { float r0 = esc_fmul(F(v20), F(v7)); v49 = U(r0); }
	// 177: v_add_f32_e32 v48, s84, v32
	if (ex) { float r0 = esc_fadd(F(s84), F(v32)); v48 = U(r0); }
	// 178: v_mul_f32_e32 v32, s87, v51
	if (ex) { float r0 = esc_fmul(F(s87), F(v51)); v32 = U(r0); }
	// 179: v_add_f32_e32 v35, s82, v35
	if (ex) { float r0 = esc_fadd(F(s82), F(v35)); v35 = U(r0); }
	// 180: v_add_f32_sdwa v37, -1.0, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v37)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 181: v_mul_f32_sdwa v4, v24, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v24), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 182: v_add_f32_sdwa v48, -1.0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v48)); float cl = clamp(r0, 0.0, 1.0); v48 = U(cl); }
	// 183: v_sub_f32_e32 v51, 1.0, v55
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v55)); v51 = U(r0); }
	// 184: v_add_f32_sdwa v6, -1.0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v35)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 185: v_mul_f32_e32 v37, v23, v37
	if (ex) { float r0 = esc_fmul(F(v23), F(v37)); v37 = U(r0); }
	// 186: v_mac_f32_e64 v49, -v17, v16
	if (ex) { precise float r0 = (-F(v17)) * F(v16); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 187: v_mul_f32_e32 v4, v15, v4
	if (ex) { float r0 = esc_fmul(F(v15), F(v4)); v4 = U(r0); }
	// 188: v_add_f32_e32 v5, s91, v41
	if (ex) { float r0 = esc_fadd(F(s91), F(v41)); v5 = U(r0); }
	// 189: v_mul_f32_e32 v6, v33, v6
	if (ex) { float r0 = esc_fmul(F(v33), F(v6)); v6 = U(r0); }
	m106 = ex && !(F(v37) <= F(s88)); // 190: v_cmp_nle_f32_sdwa vcc, v37, s88 src0_sel:DWORD src1_sel:DWORD
	// 191: v_mul_f32_e32 v33, v39, v48
	if (ex) { float r0 = esc_fmul(F(v39), F(v48)); v33 = U(r0); }
	// 192: v_mul_f32_e32 v48, 2.0, v13
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v13)); v48 = U(r0); }
	// 193: v_mul_f32_e32 v23, v19, v16
	if (ex) { float r0 = esc_fmul(F(v19), F(v16)); v23 = U(r0); }
	// 194: v_mac_f32_e64 v50, -v19, v7
	if (ex) { precise float r0 = (-F(v19)) * F(v7); precise float r1 = r0 + F(v50); v50 = U(r1); }
	m2 = ex && !(F(v4) <= F(s88)); // 195: v_cmp_nle_f32_sdwa s[2:3], v4, s88 src0_sel:DWORD src1_sel:DWORD
	// 196: v_mul_f32_e32 v5, s62, v5
	if (ex) { float r0 = esc_fmul(F(s62), F(v5)); v5 = U(r0); }
	// 197: v_cndmask_b32_e32 v36, 0, v37, vcc
	if (ex) { v36 = (m106 ? v37 : 0x00000000u); }
	m106 = ex && !(F(v6) <= F(s88)); // 198: v_cmp_nle_f32_sdwa vcc, v6, s88 src0_sel:DWORD src1_sel:DWORD
	// 199: v_mac_f32_e64 v23, -v20, v18
	if (ex) { precise float r0 = (-F(v20)) * F(v18); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 200: v_cndmask_b32_e64 v39, 0, v4, s[2:3]
	if (ex) { v39 = (m2 ? v4 : 0x00000000u); }
	// 201: v_mul_f32_e32 v15, v43, v50
	if (ex) { float r0 = esc_fmul(F(v43), F(v50)); v15 = U(r0); }
	// 202: v_mul_f32_e32 v50, v26, v38
	if (ex) { float r0 = esc_fmul(F(v26), F(v38)); v50 = U(r0); }
	// 203: v_cndmask_b32_e32 v13, 0, v6, vcc
	if (ex) { v13 = (m106 ? v6 : 0x00000000u); }
	m106 = ex && (F(s81) >= F(0x00000000u)); // 204: v_cmp_ge_f32_sdwa vcc, s81, 0 src0_sel:DWORD src1_sel:DWORD
	// 205: v_mul_f32_e32 v23, v43, v23
	if (ex) { float r0 = esc_fmul(F(v43), F(v23)); v23 = U(r0); }
	// 206: v_mul_f32_e32 v24, v43, v49
	if (ex) { float r0 = esc_fmul(F(v43), F(v49)); v24 = U(r0); }
	// 207: v_mul_f32_e32 v49, 2.0, v12
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v12)); v49 = U(r0); }
	// 208: v_mad_f32 v43, v30, v34, s61
	if (ex) { precise float r0 = F(v30) * F(v34); precise float r1 = r0 + F(s61); v43 = U(r1); }
	// 209: v_cndmask_b32_sdwa v38, v14, s81, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? s81 : v14); }
	m106 = ex && !(F(v32) <= F(s88)); // 210: v_cmp_nle_f32_sdwa vcc, v32, s88 src0_sel:DWORD src1_sel:DWORD
	// 211: v_cndmask_b32_e64 v35, 0, s89, s[0:1]
	if (ex) { v35 = (m0 ? s89 : 0x00000000u); }
	// 212: v_mad_f32 v45, v49, v45, v53
	if (ex) { precise float r0 = F(v49) * F(v45); precise float r1 = r0 + F(v53); v45 = U(r1); }
	// 213: v_mad_f32 v44, v49, v44, v53
	if (ex) { precise float r0 = F(v49) * F(v44); precise float r1 = r0 + F(v53); v44 = U(r1); }
	// 214: v_mac_f32_e32 v53, v42, v49
	if (ex) { precise float r0 = F(v42) * F(v49); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 215: v_max_f32_e32 v42, 0, v51
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v51))); }
	// 216: v_cndmask_b32_e32 v14, 0, v32, vcc
	if (ex) { v14 = (m106 ? v32 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s88)); // 217: v_cmp_nle_f32_sdwa vcc, v38, s88 src0_sel:DWORD src1_sel:DWORD
	// 218: v_mul_f32_e32 v52, v48, v45
	if (ex) { float r0 = esc_fmul(F(v48), F(v45)); v52 = U(r0); }
	// 219: v_mul_f32_e32 v51, v48, v44
	if (ex) { float r0 = esc_fmul(F(v48), F(v44)); v51 = U(r0); }
	// 220: v_mul_f32_e32 v53, v48, v53
	if (ex) { float r0 = esc_fmul(F(v48), F(v53)); v53 = U(r0); }
	// 221: v_sqrt_f32_e32 v48, v42
	if (ex) { v48 = U(sqrt(flush(F(v42)))); }
	// 222: v_cndmask_b32_e32 v12, 0, v38, vcc
	if (ex) { v12 = (m106 ? v38 : 0x00000000u); }
	m106 = ex && !(F(v33) <= F(s88)); // 223: v_cmp_nle_f32_sdwa vcc, v33, s88 src0_sel:DWORD src1_sel:DWORD
	// 224: v_mad_f32 v30, 0x3f4ccccd, v46, s67
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v46); precise float r1 = r0 + F(s67); v30 = U(r1); }
	// 225: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 226: v_mad_f32 v45, v48, v5, 1.0
	if (ex) { precise float r0 = F(v48) * F(v5); precise float r1 = r0 + F(0x3f800000u); v45 = U(r1); }
	// 227: v_mac_f32_e32 v47, v5, v26
	if (ex) { precise float r0 = F(v5) * F(v26); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 228: v_cndmask_b32_e32 v34, 0, v33, vcc
	if (ex) { v34 = (m106 ? v33 : 0x00000000u); }
	// 229: s_load_dword vcc_lo, s[72:73], 0x60
	s106 = ubo(32);
	// 230: v_mac_f32_e32 v50, v5, v28
	if (ex) { precise float r0 = F(v5) * F(v28); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 232: v_mul_f32_e32 v63, vcc_lo, v41
	if (ex) { float r0 = esc_fmul(F(s106), F(v41)); v63 = U(r0); }
	// 233: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	ex = ex && (F(s88) < F(v4)); // 234: v_cmpx_lt_f32_e32 s88, v4
	// 236: s_load_dwordx4 s[8:11], s[72:73], 0xb0
	s8 = ubo(33);
	s9 = ubo(34);
	s10 = ubo(35);
	// 237: s_load_dword s16, s[72:73], 0xc0
	s16 = ubo(36);
	// 238: s_load_dwordx2 s[20:21], s[72:73], 0xcc
	s20 = ubo(37);
	s21 = ubo(38);
	// 239: s_load_dwordx4 s[12:15], s[72:73], 0xd8
	s12 = ubo(39);
	s13 = ubo(40);
	s14 = ubo(41);
	s15 = ubo(42);
	// 240: s_load_dwordx2 vcc, s[72:73], 0xe8
	s106 = ubo(43);
	s107 = ubo(44);
	// 243: image_sample v[4:5], v[8:9], s[0:7], s[68:71] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v8), F(v9))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 244: v_sub_f32_sdwa v27, s13, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s13), F(s15)); v27 = U(r0); }
	// 245: v_sub_f32_sdwa v29, s12, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s12), F(s14)); v29 = U(r0); }
	// 246: v_mov_b32_e32 v61, s21
	if (ex) { v61 = s21; }
	// 247: v_mov_b32_e32 v62, vcc_hi
	if (ex) { v62 = s107; }
	// 248: v_mov_b32_e32 v44, s20
	if (ex) { v44 = s20; }
	// 249: v_mad_f32 v54, 0x3f4ccccd, v27, s15
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v27); precise float r1 = r0 + F(s15); v54 = U(r1); }
	// 250: v_mad_f32 v56, 0x3f4ccccd, v29, s14
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v29); precise float r1 = r0 + F(s14); v56 = U(r1); }
	// 251: v_mov_b32_e32 v58, vcc_lo
	if (ex) { v58 = s106; }
	// 252: v_mov_b32_e32 v59, s16
	if (ex) { v59 = s16; }
	// 253: v_mov_b32_e32 v29, s8
	if (ex) { v29 = s8; }
	// 254: v_mov_b32_e32 v27, s9
	if (ex) { v27 = s9; }
	// 255: v_mov_b32_e32 v57, s10
	if (ex) { v57 = s10; }
	// 257: v_mad_f32 v60, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v60 = U(r1); }
	// 258: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 259: v_mul_f32_e32 v4, v60, v60
	if (ex) { float r0 = esc_fmul(F(v60), F(v60)); v4 = U(r0); }
	// 260: v_mac_f32_e32 v4, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 261: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 262: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 263: v_sqrt_f32_e32 v40, v4
	if (ex) { v40 = U(sqrt(flush(F(v4)))); }
	ex = m92; // 264: s_mov_b64 exec, s[92:93]
	// 265: s_load_dwordx2 vcc, s[72:73], 0x68
	s106 = ubo(45);
	s107 = ubo(46);
	// 266: v_sub_f32_e32 v60, v60, v47
	if (ex) { float r0 = esc_fsub(F(v60), F(v47)); v60 = U(r0); }
	// 267: v_sub_f32_e32 v5, v5, v50
	if (ex) { float r0 = esc_fsub(F(v5), F(v50)); v5 = U(r0); }
	// 268: v_sub_f32_e32 v40, v40, v45
	if (ex) { float r0 = esc_fsub(F(v40), F(v45)); v40 = U(r0); }
	// 269: v_add_f32_e32 v4, v42, v55
	if (ex) { float r0 = esc_fadd(F(v42), F(v55)); v4 = U(r0); }
	// 270: v_add_f32_e32 v55, s94, v63
	if (ex) { float r0 = esc_fadd(F(s94), F(v63)); v55 = U(r0); }
	// 271: v_sub_f32_e32 v27, v27, v51
	if (ex) { float r0 = esc_fsub(F(v27), F(v51)); v27 = U(r0); }
	// 272: v_mad_f32 v42, v39, v5, v50
	if (ex) { precise float r0 = F(v39) * F(v5); precise float r1 = r0 + F(v50); v42 = U(r1); }
	// 273: v_mad_f32 v50, v39, v60, v47
	if (ex) { precise float r0 = F(v39) * F(v60); precise float r1 = r0 + F(v47); v50 = U(r1); }
	// 274: v_mac_f32_e32 v45, v40, v39
	if (ex) { precise float r0 = F(v40) * F(v39); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 275: v_sub_f32_e32 v47, v58, v55
	if (ex) { float r0 = esc_fsub(F(v58), F(v55)); v47 = U(r0); }
	// 276: v_sub_f32_e32 v5, v29, v52
	if (ex) { float r0 = esc_fsub(F(v29), F(v52)); v5 = U(r0); }
	// 277: v_sub_f32_e32 v29, v56, v31
	if (ex) { float r0 = esc_fsub(F(v56), F(v31)); v29 = U(r0); }
	// 278: v_sub_f32_e32 v40, v57, v53
	if (ex) { float r0 = esc_fsub(F(v57), F(v53)); v40 = U(r0); }
	// 279: v_rsq_f32_e32 v57, v4
	if (ex) { v57 = U(inversesqrt(flush(F(v4)))); }
	// 280: v_sub_f32_e32 v59, v59, v43
	if (ex) { float r0 = esc_fsub(F(v59), F(v43)); v59 = U(r0); }
	// 281: v_mad_f32 v46, v39, v47, v55
	if (ex) { precise float r0 = F(v39) * F(v47); precise float r1 = r0 + F(v55); v46 = U(r1); }
	// 282: v_mad_f32 v4, v39, v5, v52
	if (ex) { precise float r0 = F(v39) * F(v5); precise float r1 = r0 + F(v52); v4 = U(r1); }
	// 283: v_add_f32_e32 v52, s95, v63
	if (ex) { float r0 = esc_fadd(F(s95), F(v63)); v52 = U(r0); }
	// 284: v_mad_f32 v5, v39, v40, v53
	if (ex) { precise float r0 = F(v39) * F(v40); precise float r1 = r0 + F(v53); v5 = U(r1); }
	// 286: v_subrev_f32_e32 v53, vcc_lo, v44
	if (ex) { float r0 = esc_fsub(F(v44), F(s106)); v53 = U(r0); }
	// 287: v_mad_f32 v40, v39, v27, v51
	if (ex) { precise float r0 = F(v39) * F(v27); precise float r1 = r0 + F(v51); v40 = U(r1); }
	// 288: v_sub_f32_e32 v51, v54, v30
	if (ex) { float r0 = esc_fsub(F(v54), F(v30)); v51 = U(r0); }
	// 289: v_sub_f32_e32 v49, v62, v52
	if (ex) { float r0 = esc_fsub(F(v62), F(v52)); v49 = U(r0); }
	// 290: v_subrev_f32_e32 v54, vcc_hi, v61
	if (ex) { float r0 = esc_fsub(F(v61), F(s107)); v54 = U(r0); }
	// 291: v_mad_f32 v61, v39, v53, vcc_lo
	if (ex) { precise float r0 = F(v39) * F(v53); precise float r1 = r0 + F(s106); v61 = U(r1); }
	// 292: v_mul_f32_e32 v27, v57, v26
	if (ex) { float r0 = esc_fmul(F(v57), F(v26)); v27 = U(r0); }
	// 293: v_mul_f32_e32 v28, v57, v28
	if (ex) { float r0 = esc_fmul(F(v57), F(v28)); v28 = U(r0); }
	// 294: v_mad_f32 v44, v39, v49, v52
	if (ex) { precise float r0 = F(v39) * F(v49); precise float r1 = r0 + F(v52); v44 = U(r1); }
	// 295: v_mad_f32 v62, v39, v54, vcc_hi
	if (ex) { precise float r0 = F(v39) * F(v54); precise float r1 = r0 + F(s107); v62 = U(r1); }
	// 296: v_mul_f32_e32 v26, v57, v48
	if (ex) { float r0 = esc_fmul(F(v57), F(v48)); v26 = U(r0); }
	// 297: v_mad_f32 v60, v39, v29, v31
	if (ex) { precise float r0 = F(v39) * F(v29); precise float r1 = r0 + F(v31); v60 = U(r1); }
	// 298: v_mul_f32_e32 v29, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v29 = U(r0); }
	// 299: v_mad_f32 v51, v39, v51, v30
	if (ex) { precise float r0 = F(v39) * F(v51); precise float r1 = r0 + F(v30); v51 = U(r1); }
	// 300: v_mov_b32_e32 v52, 0
	if (ex) { v52 = 0x00000000u; }
	// 301: v_mov_b32_e32 v53, 0
	if (ex) { v53 = 0x00000000u; }
	// 302: v_mov_b32_e32 v54, 0
	if (ex) { v54 = 0x00000000u; }
	// 303: v_mac_f32_e32 v29, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 304: v_mov_b32_e32 v58, 0
	if (ex) { v58 = 0x00000000u; }
	// 305: v_mov_b32_e32 v55, 1.0
	if (ex) { v55 = 0x3f800000u; }
	// 306: v_mov_b32_e32 v56, 0
	if (ex) { v56 = 0x00000000u; }
	// 307: v_mov_b32_e32 v57, 0
	if (ex) { v57 = 0x00000000u; }
	// 308: v_mac_f32_e32 v29, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 309: v_mac_f32_e32 v43, v59, v39
	if (ex) { precise float r0 = F(v59) * F(v39); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 310: v_mov_b32_e32 v59, 1.0
	if (ex) { v59 = 0x3f800000u; }
	// 311: v_rsq_f32_e32 v30, v29
	if (ex) { v30 = U(inversesqrt(flush(F(v29)))); }
	// 312: v_mul_f32_e32 v31, v30, v50
	if (ex) { float r0 = esc_fmul(F(v30), F(v50)); v31 = U(r0); }
	// 313: v_mul_f32_e32 v29, v30, v45
	if (ex) { float r0 = esc_fmul(F(v30), F(v45)); v29 = U(r0); }
	// 314: v_mul_f32_e32 v30, v30, v42
	if (ex) { float r0 = esc_fmul(F(v30), F(v42)); v30 = U(r0); }
	// 315: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 316: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	ex = ex && (F(s88) < F(v38)); // 317: v_cmpx_lt_f32_e32 s88, v38
	// 319: v_mac_f32_e64 v63, v39, -v63
	if (ex) { precise float r0 = F(v39) * (-F(v63)); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 320: s_load_dwordx2 s[8:9], s[72:73], 0x130
	s8 = ubo(47);
	s9 = ubo(48);
	s106 = 0x3f4ccccdu; // 321: s_mov_b32 vcc_lo, 0x3f4ccccd
	// 323: v_mov_b32_e32 v45, s8
	if (ex) { v45 = s8; }
	// 324: s_load_dwordx8 s[0:7], s[72:73], 0x110
	s0 = ubo(49);
	s1 = ubo(50);
	s2 = ubo(51);
	s3 = ubo(52);
	s4 = ubo(53);
	s5 = ubo(54);
	s6 = ubo(55);
	s7 = ubo(56);
	// 325: v_add_f32_e32 v58, s9, v63
	if (ex) { float r0 = esc_fadd(F(s9), F(v63)); v58 = U(r0); }
	// 327: v_sub_f32_sdwa v42, s5, s7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s5), F(s7)); v42 = U(r0); }
	// 328: v_sub_f32_sdwa v41, s4, s6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s4), F(s6)); v41 = U(r0); }
	// 329: v_madak_f32 v50, vcc_lo, v45, 0xbf4ccccd
	if (ex) { precise float r0 = F(s106) * F(v45); precise float r1 = r0 + F(0xbf4ccccdu); v50 = U(r1); }
	// 330: v_mad_f32 v53, s0, v4, -v4
	if (ex) { precise float r0 = F(s0) * F(v4); precise float r1 = r0 + (-F(v4)); v53 = U(r1); }
	// 331: v_mad_f32 v52, s0, v40, -v40
	if (ex) { precise float r0 = F(s0) * F(v40); precise float r1 = r0 + (-F(v40)); v52 = U(r1); }
	// 332: v_mad_f32 v45, s0, v5, -v5
	if (ex) { precise float r0 = F(s0) * F(v5); precise float r1 = r0 + (-F(v5)); v45 = U(r1); }
	// 333: s_load_dword vcc_lo, s[72:73], 0x138
	s106 = ubo(57);
	// 334: v_madak_f32 v50, v38, v50, 0x3f4ccccd
	if (ex) { precise float r0 = F(v38) * F(v50); precise float r1 = r0 + F(0x3f4ccccdu); v50 = U(r1); }
	// 335: v_mad_f32 v55, v38, v53, v4
	if (ex) { precise float r0 = F(v38) * F(v53); precise float r1 = r0 + F(v4); v55 = U(r1); }
	// 336: v_mad_f32 v56, v38, v52, v40
	if (ex) { precise float r0 = F(v38) * F(v52); precise float r1 = r0 + F(v40); v56 = U(r1); }
	// 337: v_mad_f32 v57, v38, v45, v5
	if (ex) { precise float r0 = F(v38) * F(v45); precise float r1 = r0 + F(v5); v57 = U(r1); }
	// 339: v_add_f32_e32 v45, vcc_lo, v63
	if (ex) { float r0 = esc_fadd(F(s106), F(v63)); v45 = U(r0); }
	// 340: v_mad_f32 v42, v50, v42, s7
	if (ex) { precise float r0 = F(v50) * F(v42); precise float r1 = r0 + F(s7); v42 = U(r1); }
	// 341: v_mad_f32 v54, v50, v41, s6
	if (ex) { precise float r0 = F(v50) * F(v41); precise float r1 = r0 + F(s6); v54 = U(r1); }
	// 342: v_mov_b32_e32 v52, s3
	if (ex) { v52 = s3; }
	// 343: v_mov_b32_e32 v53, s2
	if (ex) { v53 = s2; }
	// 344: v_mov_b32_e32 v59, s1
	if (ex) { v59 = s1; }
	ex = m92; // 345: s_mov_b64 exec, s[92:93]
	// 346: v_sub_f32_e32 v38, v55, v4
	if (ex) { float r0 = esc_fsub(F(v55), F(v4)); v38 = U(r0); }
	// 347: v_sub_f32_e32 v39, v56, v40
	if (ex) { float r0 = esc_fsub(F(v56), F(v40)); v39 = U(r0); }
	// 348: v_sub_f32_e32 v41, v57, v5
	if (ex) { float r0 = esc_fsub(F(v57), F(v5)); v41 = U(r0); }
	// 349: v_sub_f32_e32 v50, v59, v43
	if (ex) { float r0 = esc_fsub(F(v59), F(v43)); v50 = U(r0); }
	// 350: v_sub_f32_e32 v55, v58, v46
	if (ex) { float r0 = esc_fsub(F(v58), F(v46)); v55 = U(r0); }
	// 351: v_sub_f32_e32 v54, v54, v60
	if (ex) { float r0 = esc_fsub(F(v54), F(v60)); v54 = U(r0); }
	// 352: v_sub_f32_e32 v53, v53, v61
	if (ex) { float r0 = esc_fsub(F(v53), F(v61)); v53 = U(r0); }
	// 353: v_sub_f32_e32 v45, v45, v44
	if (ex) { float r0 = esc_fsub(F(v45), F(v44)); v45 = U(r0); }
	// 354: v_sub_f32_e32 v56, v42, v51
	if (ex) { float r0 = esc_fsub(F(v42), F(v51)); v56 = U(r0); }
	// 355: v_sub_f32_e32 v52, v52, v62
	if (ex) { float r0 = esc_fsub(F(v52), F(v62)); v52 = U(r0); }
	// 356: v_mad_f32 v59, v12, v50, v43
	if (ex) { precise float r0 = F(v12) * F(v50); precise float r1 = r0 + F(v43); v59 = U(r1); }
	// 357: v_mad_f32 v55, v12, v55, v46
	if (ex) { precise float r0 = F(v12) * F(v55); precise float r1 = r0 + F(v46); v55 = U(r1); }
	// 358: v_mad_f32 v57, v12, v45, v44
	if (ex) { precise float r0 = F(v12) * F(v45); precise float r1 = r0 + F(v44); v57 = U(r1); }
	// 359: v_mad_f32 v58, v12, v56, v51
	if (ex) { precise float r0 = F(v12) * F(v56); precise float r1 = r0 + F(v51); v58 = U(r1); }
	// 360: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 361: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 362: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	// 363: v_mov_b32_e32 v51, 1.0
	if (ex) { v51 = 0x3f800000u; }
	// 364: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 365: v_mov_b32_e32 v50, 0
	if (ex) { v50 = 0x00000000u; }
	// 366: v_mac_f32_e32 v4, v38, v12
	if (ex) { precise float r0 = F(v38) * F(v12); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 367: v_mac_f32_e32 v40, v39, v12
	if (ex) { precise float r0 = F(v39) * F(v12); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 368: v_mac_f32_e32 v5, v41, v12
	if (ex) { precise float r0 = F(v41) * F(v12); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 369: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 370: v_mac_f32_e32 v60, v54, v12
	if (ex) { precise float r0 = F(v54) * F(v12); precise float r1 = r0 + F(v60); v60 = U(r1); }
	// 371: v_mov_b32_e32 v54, 1.0
	if (ex) { v54 = 0x3f800000u; }
	// 372: v_mac_f32_e32 v61, v53, v12
	if (ex) { precise float r0 = F(v53) * F(v12); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 373: v_mov_b32_e32 v53, 0
	if (ex) { v53 = 0x00000000u; }
	// 374: v_mac_f32_e32 v62, v52, v12
	if (ex) { precise float r0 = F(v52) * F(v12); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 375: v_mov_b32_e32 v52, 0
	if (ex) { v52 = 0x00000000u; }
	ex = ex && (F(s88) < F(v37)); // 376: v_cmpx_lt_f32_e32 s88, v37
	// 378: s_load_dwordx4 s[0:3], s[72:73], 0x168
	s0 = ubo(58);
	s1 = ubo(59);
	s2 = ubo(60);
	s3 = ubo(61);
	// 379: s_load_dwordx2 vcc, s[72:73], 0x15c
	s106 = ubo(62);
	s107 = ubo(63);
	// 380: s_load_dwordx2 s[8:9], s[72:73], 0x178
	s8 = ubo(64);
	s9 = ubo(65);
	// 381: s_load_dword s10, s[72:73], 0x150
	s10 = ubo(66);
	// 382: s_load_dwordx4 s[4:7], s[72:73], 0x140
	s4 = ubo(67);
	s5 = ubo(68);
	s6 = ubo(69);
	// 384: v_sub_f32_sdwa v46, s1, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s1), F(s3)); v46 = U(r0); }
	// 385: v_sub_f32_sdwa v37, s0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s0), F(s2)); v37 = U(r0); }
	// 386: v_mov_b32_e32 v41, vcc_hi
	if (ex) { v41 = s107; }
	// 387: v_mov_b32_e32 v47, s9
	if (ex) { v47 = s9; }
	// 388: v_mov_b32_e32 v48, vcc_lo
	if (ex) { v48 = s106; }
	// 389: v_mad_f32 v46, 0x3f4ccccd, v46, s3
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v46); precise float r1 = r0 + F(s3); v46 = U(r1); }
	// 390: v_mad_f32 v53, 0x3f4ccccd, v37, s2
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v37); precise float r1 = r0 + F(s2); v53 = U(r1); }
	// 391: v_mov_b32_e32 v52, s8
	if (ex) { v52 = s8; }
	// 392: v_mov_b32_e32 v51, s10
	if (ex) { v51 = s10; }
	// 393: v_mov_b32_e32 v54, s4
	if (ex) { v54 = s4; }
	// 394: v_mov_b32_e32 v49, s5
	if (ex) { v49 = s5; }
	// 395: v_mov_b32_e32 v50, s6
	if (ex) { v50 = s6; }
	ex = m92; // 396: s_mov_b64 exec, s[92:93]
	m106 = m92; // 397: s_mov_b64 vcc, s[92:93]
	// 398: v_sub_f32_e32 v37, v54, v4
	if (ex) { float r0 = esc_fsub(F(v54), F(v4)); v37 = U(r0); }
	// 399: v_sub_f32_e32 v49, v49, v40
	if (ex) { float r0 = esc_fsub(F(v49), F(v40)); v49 = U(r0); }
	// 400: v_sub_f32_e32 v50, v50, v5
	if (ex) { float r0 = esc_fsub(F(v50), F(v5)); v50 = U(r0); }
	// 401: v_sub_f32_e32 v51, v51, v59
	if (ex) { float r0 = esc_fsub(F(v51), F(v59)); v51 = U(r0); }
	// 402: v_sub_f32_e32 v52, v52, v55
	if (ex) { float r0 = esc_fsub(F(v52), F(v55)); v52 = U(r0); }
	// 403: v_sub_f32_e32 v53, v53, v60
	if (ex) { float r0 = esc_fsub(F(v53), F(v60)); v53 = U(r0); }
	// 404: v_sub_f32_e32 v48, v48, v61
	if (ex) { float r0 = esc_fsub(F(v48), F(v61)); v48 = U(r0); }
	// 405: v_sub_f32_e32 v47, v47, v57
	if (ex) { float r0 = esc_fsub(F(v47), F(v57)); v47 = U(r0); }
	// 406: v_sub_f32_e32 v46, v46, v58
	if (ex) { float r0 = esc_fsub(F(v46), F(v58)); v46 = U(r0); }
	// 407: v_sub_f32_e32 v54, v41, v62
	if (ex) { float r0 = esc_fsub(F(v41), F(v62)); v54 = U(r0); }
	// 408: v_mad_f32 v38, v36, v49, v40
	if (ex) { precise float r0 = F(v36) * F(v49); precise float r1 = r0 + F(v40); v38 = U(r1); }
	// 409: v_mad_f32 v53, v36, v53, v60
	if (ex) { precise float r0 = F(v36) * F(v53); precise float r1 = r0 + F(v60); v53 = U(r1); }
	// 410: v_mad_f32 v56, v36, v48, v61
	if (ex) { precise float r0 = F(v36) * F(v48); precise float r1 = r0 + F(v61); v56 = U(r1); }
	// 411: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 412: v_mad_f32 v54, v36, v54, v62
	if (ex) { precise float r0 = F(v36) * F(v54); precise float r1 = r0 + F(v62); v54 = U(r1); }
	// 413: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 414: v_mac_f32_e32 v4, v37, v36
	if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 415: v_mac_f32_e32 v5, v50, v36
	if (ex) { precise float r0 = F(v50) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 416: v_mac_f32_e32 v59, v51, v36
	if (ex) { precise float r0 = F(v51) * F(v36); precise float r1 = r0 + F(v59); v59 = U(r1); }
	// 417: v_mac_f32_e32 v55, v52, v36
	if (ex) { precise float r0 = F(v52) * F(v36); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 418: v_mac_f32_e32 v57, v47, v36
	if (ex) { precise float r0 = F(v47) * F(v36); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 419: v_mac_f32_e32 v58, v46, v36
	if (ex) { precise float r0 = F(v46) * F(v36); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 420: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	ex = ex && (F(s88) < F(v6)); // 421: v_cmpx_lt_f32_e32 s88, v6
	// 423: s_load_dwordx4 s[0:3], s[72:73], 0x1a0
	s0 = ubo(70);
	s1 = ubo(71);
	s2 = ubo(72);
	// 425: v_mov_b32_e32 v39, s0
	if (ex) { v39 = s0; }
	// 426: v_mov_b32_e32 v36, s1
	if (ex) { v36 = s1; }
	// 427: v_mov_b32_e32 v12, s2
	if (ex) { v12 = s2; }
	ex = m106; // 428: s_mov_b64 exec, vcc
	// 429: s_load_dword s17, s[74:75], 0x300
	s17 = ubo(73);
	// 430: v_sub_f32_e32 v6, v39, v4
	if (ex) { float r0 = esc_fsub(F(v39), F(v4)); v6 = U(r0); }
	// 431: v_sub_f32_e32 v39, v36, v38
	if (ex) { float r0 = esc_fsub(F(v36), F(v38)); v39 = U(r0); }
	// 432: v_sub_f32_e32 v40, v12, v5
	if (ex) { float r0 = esc_fsub(F(v12), F(v5)); v40 = U(r0); }
	m106 = ex && (F(s89) > F(s88)); // 433: v_cmp_gt_f32_sdwa vcc, s89, s88 src0_sel:DWORD src1_sel:DWORD
	// 434: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 435: v_mad_f32 v52, v13, v6, v4
	if (ex) { precise float r0 = F(v13) * F(v6); precise float r1 = r0 + F(v4); v52 = U(r1); }
	// 436: v_mad_f32 v47, v13, v39, v38
	if (ex) { precise float r0 = F(v13) * F(v39); precise float r1 = r0 + F(v38); v47 = U(r1); }
	// 437: v_mad_f32 v48, v13, v40, v5
	if (ex) { precise float r0 = F(v13) * F(v40); precise float r1 = r0 + F(v5); v48 = U(r1); }
	// 438: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 439: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 440: s_load_dword s16, s[74:75], 0x970
	s16 = ubo(74);
	bool c440 = m106; // 441: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c440) {
		// 442: s_load_dwordx2 vcc, s[72:73], 0x1e8
		s106 = ubo(75);
		s107 = ubo(76);
		// 444: s_load_dword s18, s[72:73], 0x1e0
		s18 = ubo(77);
		// 446: v_mad_f32 v12, s17, vcc_lo, v10
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v10); v12 = U(r1); }
		// 447: v_mad_f32 v13, s17, vcc_hi, v11
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v11); v13 = U(r1); }
		// 448: image_sample v[4:6], v[10:11], s[0:7], s[68:71] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 449: v_mul_f32_sdwa v10, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v10 = U(r0); }
		// 450: image_sample v11, v[12:13], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v12), F(v13))); if (ex) { v11 = U(r[0]); } }
		// 452: v_mul_f32_e32 v4, v10, v4
		if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v4 = U(r0); }
		// 454: v_mul_f32_e32 v10, v10, v11
		if (ex) { float r0 = esc_fmul(F(v10), F(v11)); v10 = U(r0); }
		// 455: v_mul_f32_e32 v12, v4, v11
		if (ex) { float r0 = esc_fmul(F(v4), F(v11)); v12 = U(r0); }
		// 456: v_mul_f32_e32 v4, v10, v5
		if (ex) { float r0 = esc_fmul(F(v10), F(v5)); v4 = U(r0); }
		// 457: v_mul_f32_e32 v5, v10, v6
		if (ex) { float r0 = esc_fmul(F(v10), F(v6)); v5 = U(r0); }
	}
	// 458: v_mul_f32_e32 v39, v12, v35
	if (ex) { float r0 = esc_fmul(F(v12), F(v35)); v39 = U(r0); }
	// 459: v_mul_f32_e32 v40, v4, v35
	if (ex) { float r0 = esc_fmul(F(v4), F(v35)); v40 = U(r0); }
	// 460: v_mul_f32_e32 v38, v5, v35
	if (ex) { float r0 = esc_fmul(F(v5), F(v35)); v38 = U(r0); }
	// 461: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 462: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 463: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 464: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 465: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 466: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 467: v_mov_b32_e32 v35, 1.0
	if (ex) { v35 = 0x3f800000u; }
	// 468: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 469: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 470: v_mov_b32_e32 v50, 0
	if (ex) { v50 = 0x00000000u; }
	m8 = ex; // 471: s_mov_b64 s[8:9], exec
	ex = ex && (F(s88) < F(v33)); // 472: v_cmpx_lt_f32_e32 s88, v33
	// 474: s_load_dwordx4 s[0:3], s[72:73], 0x228
	s0 = ubo(78);
	s1 = ubo(79);
	s2 = ubo(80);
	s3 = ubo(81);
	// 475: s_load_dwordx2 vcc, s[72:73], 0x21c
	s106 = ubo(82);
	s107 = ubo(83);
	// 476: s_load_dwordx2 s[10:11], s[72:73], 0x238
	s10 = ubo(84);
	s11 = ubo(85);
	// 477: s_load_dword s12, s[72:73], 0x210
	s12 = ubo(86);
	// 478: s_load_dwordx4 s[4:7], s[72:73], 0x200
	s4 = ubo(87);
	s5 = ubo(88);
	s6 = ubo(89);
	// 480: v_sub_f32_sdwa v5, s1, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s1), F(s3)); v5 = U(r0); }
	// 481: v_sub_f32_sdwa v11, s0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s0), F(s2)); v11 = U(r0); }
	// 482: v_mov_b32_e32 v4, vcc_hi
	if (ex) { v4 = s107; }
	// 483: v_mov_b32_e32 v6, s11
	if (ex) { v6 = s11; }
	// 484: v_mov_b32_e32 v10, vcc_lo
	if (ex) { v10 = s106; }
	// 485: v_mad_f32 v5, 0x3f4ccccd, v5, s3
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v5); precise float r1 = r0 + F(s3); v5 = U(r1); }
	// 486: v_mad_f32 v13, 0x3f4ccccd, v11, s2
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v11); precise float r1 = r0 + F(s2); v13 = U(r1); }
	// 487: v_mov_b32_e32 v49, s10
	if (ex) { v49 = s10; }
	// 488: v_mov_b32_e32 v35, s12
	if (ex) { v35 = s12; }
	// 489: v_mov_b32_e32 v11, s4
	if (ex) { v11 = s4; }
	// 490: v_mov_b32_e32 v12, s5
	if (ex) { v12 = s5; }
	// 491: v_mov_b32_e32 v50, s6
	if (ex) { v50 = s6; }
	ex = m8; // 492: s_mov_b64 exec, s[8:9]
	s14 = 0x3f800000u; // 493: s_mov_b32 s14, 1.0
	// 494: v_sub_f32_e32 v11, v11, v52
	if (ex) { float r0 = esc_fsub(F(v11), F(v52)); v11 = U(r0); }
	// 495: v_sub_f32_e32 v12, v12, v47
	if (ex) { float r0 = esc_fsub(F(v12), F(v47)); v12 = U(r0); }
	// 496: v_sub_f32_e32 v33, v50, v48
	if (ex) { float r0 = esc_fsub(F(v50), F(v48)); v33 = U(r0); }
	// 497: v_sub_f32_e32 v35, v35, v59
	if (ex) { float r0 = esc_fsub(F(v35), F(v59)); v35 = U(r0); }
	// 498: v_sub_f32_e32 v49, v49, v55
	if (ex) { float r0 = esc_fsub(F(v49), F(v55)); v49 = U(r0); }
	// 499: v_sub_f32_e32 v50, v13, v53
	if (ex) { float r0 = esc_fsub(F(v13), F(v53)); v50 = U(r0); }
	// 500: v_sub_f32_e32 v51, v10, v56
	if (ex) { float r0 = esc_fsub(F(v10), F(v56)); v51 = U(r0); }
	// 501: v_sub_f32_e32 v6, v6, v57
	if (ex) { float r0 = esc_fsub(F(v6), F(v57)); v6 = U(r0); }
	// 502: v_sub_f32_e32 v5, v5, v58
	if (ex) { float r0 = esc_fsub(F(v5), F(v58)); v5 = U(r0); }
	// 503: v_sub_f32_e32 v4, v4, v54
	if (ex) { float r0 = esc_fsub(F(v4), F(v54)); v4 = U(r0); }
	m106 = ex && (F(s88) < F(v32)); // 504: v_cmp_lt_f32_e32 vcc, s88, v32
	// 505: v_mad_f32 v37, v34, v35, v59
	if (ex) { precise float r0 = F(v34) * F(v35); precise float r1 = r0 + F(v59); v37 = U(r1); }
	// 506: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 507: v_mac_f32_e32 v52, v11, v34
	if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 508: v_mac_f32_e32 v47, v12, v34
	if (ex) { precise float r0 = F(v12) * F(v34); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 509: v_mac_f32_e32 v48, v33, v34
	if (ex) { precise float r0 = F(v33) * F(v34); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 510: v_mac_f32_e32 v55, v49, v34
	if (ex) { precise float r0 = F(v49) * F(v34); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 511: v_mac_f32_e32 v53, v50, v34
	if (ex) { precise float r0 = F(v50) * F(v34); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 512: v_mac_f32_e32 v56, v51, v34
	if (ex) { precise float r0 = F(v51) * F(v34); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 513: v_mac_f32_e32 v57, v6, v34
	if (ex) { precise float r0 = F(v6) * F(v34); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 514: v_mac_f32_e32 v58, v5, v34
	if (ex) { precise float r0 = F(v5) * F(v34); precise float r1 = r0 + F(v58); v58 = U(r1); }
	// 515: v_mac_f32_e32 v54, v4, v34
	if (ex) { precise float r0 = F(v4) * F(v34); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 516: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 517: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	bool c517 = subgroupAny(m106); // 518: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c517) {
		// 519: v_fma_mix_f32 v41, 1.0, v25, -v21 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v21))); v41 = U(r0); }
		// 520: s_load_dwordx2 vcc, s[72:73], 0x2b0
		s106 = ubo(90);
		s107 = ubo(91);
		if (ex) v34 = imov(2, 0, 2); // 522: v_interp_mov_f32_e32 v34, p0, attr2.x
		// 524: v_mad_f32 v4, s17, vcc_lo, v8
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v8); v4 = U(r1); }
		// 525: v_mad_f32 v5, s17, vcc_hi, v9
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v9); v5 = U(r1); }
		if (ex) v8 = imov(2, 0, 1); // 526: v_interp_mov_f32_e32 v8, p20, attr2.x
		if (ex) v9 = imov(2, 0, 0); // 527: v_interp_mov_f32_e32 v9, p10, attr2.x
		// 528: s_load_dword vcc_hi, s[74:75], 0x2d8
		s107 = ubo(92);
		// 529: s_load_dwordx2 s[10:11], s[72:73], 0x290
		s10 = ubo(93);
		s11 = ubo(94);
		// 530: image_sample v[4:5], v[4:5], s[0:7], s[68:71] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 531: v_fma_mix_f32 v25, 1.0, v8, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v34 >> 16u)))); v25 = U(r0); }
		// 532: v_fma_mix_f32 v43, 1.0, v9, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v34 >> 16u)))); v43 = U(r0); }
		// 533: v_fma_mix_f32 v42, 1.0, v9, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v34))); v42 = U(r0); }
		// 534: v_fma_mix_f32 v9, 1.0, v8, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v34))); v9 = U(r0); }
		// 535: v_fma_mix_f32 v8, v0, v41, v21 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v41), f16tof32(v21)); v8 = U(r0); }
		// 536: v_fma_mix_f32 v21, 1.0, v22, -v21 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v21))); v21 = U(r0); }
		// 537: s_load_dwordx2 s[8:9], s[74:75], 0x2d0
		s8 = ubo(95);
		s9 = ubo(96);
		// 538: v_fma_mix_f32 v41, v0, v42, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v42), f16tof32(v34)); v41 = U(r0); }
		// 539: v_fma_mix_f32 v34, v0, v43, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v43), f16tof32((v34 >> 16u))); v34 = U(r0); }
		// 541: v_mul_f32_e32 v42, s10, v29
		if (ex) { float r0 = esc_fmul(F(s10), F(v29)); v42 = U(r0); }
		// 542: v_mac_f32_e32 v8, v21, v1
		if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 543: s_load_dwordx2 s[12:13], s[72:73], 0x280
		s12 = ubo(97);
		s13 = ubo(98);
		// 544: v_mac_f32_e32 v41, v9, v1
		if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 545: v_mac_f32_e32 v34, v25, v1
		if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 546: s_load_dword vcc_lo, s[72:73], 0x288
		s106 = ubo(99);
		// 547: v_add_f32_e32 v22, vcc_hi, v8
		if (ex) { float r0 = esc_fadd(F(s107), F(v8)); v22 = U(r0); }
		// 549: v_sub_f32_sdwa v8, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v8 = U(r0); }
		// 550: v_add_f32_e32 v9, s8, v41
		if (ex) { float r0 = esc_fadd(F(s8), F(v41)); v9 = U(r0); }
		// 551: v_add_f32_e32 v21, s9, v34
		if (ex) { float r0 = esc_fadd(F(s9), F(v34)); v21 = U(r0); }
		// 552: s_load_dwordx4 s[20:23], s[72:73], 0x270
		s20 = ubo(100);
		s21 = ubo(101);
		s22 = ubo(102);
		// 553: v_sub_f32_e32 v43, vcc_hi, v22
		if (ex) { float r0 = esc_fsub(F(s107), F(v22)); v43 = U(r0); }
		// 554: v_rcp_f32_e32 v22, v8
		if (ex) { v22 = U((1.0 / flush(F(v8)))); }
		// 555: v_sub_f32_e32 v25, s8, v9
		if (ex) { float r0 = esc_fsub(F(s8), F(v9)); v25 = U(r0); }
		// 556: v_sub_f32_e32 v34, s9, v21
		if (ex) { float r0 = esc_fsub(F(s9), F(v21)); v34 = U(r0); }
		// 558: v_mul_f32_sdwa v21, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v21 = U(r0); }
		// 559: v_mul_f32_sdwa v9, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v9 = U(r0); }
		// 560: v_mul_f32_sdwa v8, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v8 = U(r0); }
		// 561: v_mul_f32_e32 v41, v25, v25
		if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v41 = U(r0); }
		// 562: s_load_dword s14, s[72:73], 0x2a0
		s14 = ubo(103);
		// 563: v_mac_f32_e32 v41, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 564: v_mac_f32_e32 v41, v43, v43
		if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 565: v_rsq_f32_e32 v44, v41
		if (ex) { v44 = U(inversesqrt(flush(F(v41)))); }
		// 566: v_mul_f32_e32 v41, v44, v25
		if (ex) { float r0 = esc_fmul(F(v44), F(v25)); v41 = U(r0); }
		// 567: v_mul_f32_e32 v25, v44, v34
		if (ex) { float r0 = esc_fmul(F(v44), F(v34)); v25 = U(r0); }
		// 568: v_mul_f32_e32 v34, v44, v43
		if (ex) { float r0 = esc_fmul(F(v44), F(v43)); v34 = U(r0); }
		// 570: v_mad_f32 v43, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
		// 571: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 572: v_mul_f32_e32 v4, v43, v43
		if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v4 = U(r0); }
		// 573: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 574: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 575: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 576: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 577: v_mul_f32_e32 v45, v4, v31
		if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v45 = U(r0); }
		// 578: v_mul_f32_e32 v46, v4, v30
		if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v46 = U(r0); }
		// 579: v_madak_f32 v4, v4, v29, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v29); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 580: v_mac_f32_e32 v45, v43, v42
		if (ex) { precise float r0 = F(v43) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 581: v_mac_f32_e32 v46, v5, v42
		if (ex) { precise float r0 = F(v5) * F(v42); precise float r1 = r0 + F(v46); v46 = U(r1); }
		// 582: v_mul_f32_e32 v42, v45, v45
		if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v42 = U(r0); }
		// 583: v_mac_f32_e32 v42, v46, v46
		if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 584: v_mac_f32_e32 v42, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 585: v_rsq_f32_e32 v42, v42
		if (ex) { v42 = U(inversesqrt(flush(F(v42)))); }
		// 586: v_mul_f32_e32 v44, s11, v42
		if (ex) { float r0 = esc_fmul(F(s11), F(v42)); v44 = U(r0); }
		// 587: v_mad_f32 v4, v4, v42, -1.0
		if (ex) { precise float r0 = F(v4) * F(v42); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 588: v_mul_f32_e32 v42, v44, v45
		if (ex) { float r0 = esc_fmul(F(v44), F(v45)); v42 = U(r0); }
		// 589: v_mul_f32_e32 v5, v44, v46
		if (ex) { float r0 = esc_fmul(F(v44), F(v46)); v5 = U(r0); }
		// 590: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 591: v_mul_f32_e32 v44, v16, v42
		if (ex) { float r0 = esc_fmul(F(v16), F(v42)); v44 = U(r0); }
		// 592: v_mul_f32_e32 v43, v7, v42
		if (ex) { float r0 = esc_fmul(F(v7), F(v42)); v43 = U(r0); }
		// 593: v_mul_f32_e32 v45, v18, v42
		if (ex) { float r0 = esc_fmul(F(v18), F(v42)); v45 = U(r0); }
		// 594: v_mad_f32 v42, v15, v5, v44
		if (ex) { precise float r0 = F(v15) * F(v5); precise float r1 = r0 + F(v44); v42 = U(r1); }
		// 595: v_mad_f32 v44, v23, v5, v43
		if (ex) { precise float r0 = F(v23) * F(v5); precise float r1 = r0 + F(v43); v44 = U(r1); }
		// 596: v_mac_f32_e32 v45, v5, v24
		if (ex) { precise float r0 = F(v5) * F(v24); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 597: v_mac_f32_e32 v42, v4, v20
		if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 598: v_mac_f32_e32 v44, v4, v17
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v44); v44 = U(r1); }
		// 599: v_mac_f32_e32 v45, v4, v19
		if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 600: v_mul_f32_e32 v4, v42, v42
		if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v4 = U(r0); }
		// 601: v_mul_f32_e32 v5, v42, v41
		if (ex) { float r0 = esc_fmul(F(v42), F(v41)); v5 = U(r0); }
		// 602: v_mac_f32_e32 v4, v44, v44
		if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 603: v_mac_f32_e32 v5, v25, v44
		if (ex) { precise float r0 = F(v25) * F(v44); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 604: v_mad_f32 v25, v45, v45, v4
		if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v4); v25 = U(r1); }
		// 605: v_mad_f32 v4, v45, v34, v5
		if (ex) { precise float r0 = F(v45) * F(v34); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 606: v_rsq_f32_e32 v5, v25
		if (ex) { v5 = U(inversesqrt(flush(F(v25)))); }
		// 607: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 608: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 609: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 610: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 611: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 612: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 613: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 614: v_mul_f32_sdwa v5, v22, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v22), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 615: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 616: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 617: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 618: v_mul_f32_e32 v4, v21, v5
		if (ex) { float r0 = esc_fmul(F(v21), F(v5)); v4 = U(r0); }
		// 619: v_mul_f32_e32 v41, v9, v5
		if (ex) { float r0 = esc_fmul(F(v9), F(v5)); v41 = U(r0); }
		// 620: v_mul_f32_e32 v34, v8, v5
		if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v34 = U(r0); }
	}
	// 621: v_mul_f32_e32 v21, v16, v31
	if (ex) { float r0 = esc_fmul(F(v16), F(v31)); v21 = U(r0); }
	// 622: v_mul_f32_e32 v5, v7, v31
	if (ex) { float r0 = esc_fmul(F(v7), F(v31)); v5 = U(r0); }
	// 623: v_mul_f32_e32 v9, v18, v31
	if (ex) { float r0 = esc_fmul(F(v18), F(v31)); v9 = U(r0); }
	// 624: v_mac_f32_e32 v39, v14, v4
	if (ex) { precise float r0 = F(v14) * F(v4); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 625: v_mac_f32_e32 v40, v14, v41
	if (ex) { precise float r0 = F(v14) * F(v41); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 626: v_mad_f32 v4, v15, v30, v21
	if (ex) { precise float r0 = F(v15) * F(v30); precise float r1 = r0 + F(v21); v4 = U(r1); }
	// 627: v_mac_f32_e32 v5, v30, v23
	if (ex) { precise float r0 = F(v30) * F(v23); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 628: v_mad_f32 v8, v24, v30, v9
	if (ex) { precise float r0 = F(v24) * F(v30); precise float r1 = r0 + F(v9); v8 = U(r1); }
	// 629: v_mac_f32_e32 v38, v14, v34
	if (ex) { precise float r0 = F(v14) * F(v34); precise float r1 = r0 + F(v38); v38 = U(r1); }
	m0 = ex; // 630: s_mov_b64 s[0:1], exec
	// 631: v_mac_f32_e32 v4, v29, v20
	if (ex) { precise float r0 = F(v29) * F(v20); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 632: v_mac_f32_e32 v5, v29, v17
	if (ex) { precise float r0 = F(v29) * F(v17); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 633: v_mac_f32_e32 v8, v29, v19
	if (ex) { precise float r0 = F(v29) * F(v19); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 634: v_mul_f32_e32 v9, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v9 = U(r0); }
	// 635: v_mac_f32_e32 v9, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 636: v_mac_f32_e32 v9, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 637: v_rsq_f32_e32 v22, v9
	if (ex) { v22 = U(inversesqrt(flush(F(v9)))); }
	// 638: v_mul_f32_e32 v9, v22, v8
	if (ex) { float r0 = esc_fmul(F(v22), F(v8)); v9 = U(r0); }
	// 639: v_mul_f32_e32 v17, v22, v5
	if (ex) { float r0 = esc_fmul(F(v22), F(v5)); v17 = U(r0); }
	// 640: v_mul_f32_e32 v19, v22, v4
	if (ex) { float r0 = esc_fmul(F(v22), F(v4)); v19 = U(r0); }
	// 641: v_mul_f32_e32 v29, v23, v9
	if (ex) { float r0 = esc_fmul(F(v23), F(v9)); v29 = U(r0); }
	// 642: v_mul_f32_sdwa v30, -v15, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v15)), F(v17)); v30 = U(r0); }
	// 643: v_mul_f32_e32 v25, v24, v19
	if (ex) { float r0 = esc_fmul(F(v24), F(v19)); v25 = U(r0); }
	// 644: v_mad_f32 v5, |v22|, |v5|, |v19|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v5)); precise float r1 = r0 + abs(F(v19)); v5 = U(r1); }
	// 645: v_mac_f32_e64 v29, v17, -v24
	if (ex) { precise float r0 = F(v17) * (-F(v24)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 646: v_mac_f32_e32 v30, v19, v23
	if (ex) { precise float r0 = F(v19) * F(v23); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 647: v_mac_f32_e64 v25, v9, -v15
	if (ex) { precise float r0 = F(v9) * (-F(v15)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 648: v_mac_f32_e64 v5, |v8|, |v22|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v22)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 649: v_mul_f32_e32 v4, v16, v29
	if (ex) { float r0 = esc_fmul(F(v16), F(v29)); v4 = U(r0); }
	// 650: v_mul_f32_e32 v16, v18, v30
	if (ex) { float r0 = esc_fmul(F(v18), F(v30)); v16 = U(r0); }
	// 651: v_interp_p1_f32_e32 v18, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 652: v_mac_f32_e32 v4, v25, v7
	if (ex) { precise float r0 = F(v25) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 653: v_interp_p1_f32_e32 v7, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	if (ex) v18 = iattr(0, 2); // 654: v_interp_p2_f32_e32 v18, v1, attr0.z
	// 656: v_mad_f32 v25, s14, v37, -v37
	if (ex) { precise float r0 = F(s14) * F(v37); precise float r1 = r0 + (-F(v37)); v25 = U(r1); }
	// 657: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	m106 = ex && (F(v4) >= F(v16)); // 658: v_cmp_ge_f32_e32 vcc, v4, v16
	if (ex) v7 = iattr(0, 1); // 659: v_interp_p2_f32_e32 v7, v1, attr0.y
	// 660: v_mac_f32_e32 v37, v25, v14
	if (ex) { precise float r0 = F(v25) * F(v14); precise float r1 = r0 + F(v37); v37 = U(r1); }
	if (ex) v0 = iattr(0, 0); // 661: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 662: v_cndmask_b32_sdwa v16, -v23, v23, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v23 : U((-F(v23)))); }
	// 663: v_cndmask_b32_sdwa v1, -v15, v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v1 = (m106 ? v15 : U((-F(v15)))); }
	// 664: v_rcp_f32_e32 v23, v18
	if (ex) { v23 = U((1.0 / flush(F(v18)))); }
	// 665: v_cndmask_b32_sdwa v18, -v24, v24, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v24 : U((-F(v24)))); }
	// 666: v_cndmask_b32_sdwa v15, -v28, v28, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? v28 : U((-F(v28)))); }
	// 667: s_load_dwordx2 vcc, s[74:75], 0x2a8
	s106 = ubo(104);
	s107 = ubo(105);
	// 668: v_mul_f32_e32 v4, v17, v1
	if (ex) { float r0 = esc_fmul(F(v17), F(v1)); v4 = U(r0); }
	// 669: v_mul_f32_e32 v0, v23, v0
	if (ex) { float r0 = esc_fmul(F(v23), F(v0)); v0 = U(r0); }
	// 670: v_mul_f32_e32 v23, v23, v7
	if (ex) { float r0 = esc_fmul(F(v23), F(v7)); v23 = U(r0); }
	// 671: v_mul_f32_e32 v7, v19, v18
	if (ex) { float r0 = esc_fmul(F(v19), F(v18)); v7 = U(r0); }
	// 672: v_mac_f32_e64 v4, v19, -v16
	if (ex) { precise float r0 = F(v19) * (-F(v16)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 673: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 674: v_mad_f32 v30, -0.5, v23, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v30 = U(r1); }
	// 675: v_mac_f32_e64 v7, v9, -v1
	if (ex) { precise float r0 = F(v9) * (-F(v1)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 676: v_mul_f32_e32 v1, v9, v16
	if (ex) { float r0 = esc_fmul(F(v9), F(v16)); v1 = U(r0); }
	// 678: v_mad_f32 v0, vcc_lo, v2, -v0
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 679: s_load_dword vcc_lo, s[72:73], 0x20
	s106 = ubo(106);
	// 680: v_mad_f32 v30, v3, vcc_hi, -v30
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v30)); v30 = U(r1); }
	// 681: v_mac_f32_e64 v1, v17, -v18
	if (ex) { precise float r0 = F(v17) * (-F(v18)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 682: v_rcp_f32_e32 v3, v5
	if (ex) { v3 = U((1.0 / flush(F(v5)))); }
	// 684: v_mul_f32_sdwa v16, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 685: v_mul_f32_e32 v2, v1, v1
	if (ex) { float r0 = esc_fmul(F(v1), F(v1)); v2 = U(r0); }
	// 686: v_mul_f32_e32 v21, v3, v9
	if (ex) { float r0 = esc_fmul(F(v3), F(v9)); v21 = U(r0); }
	// 687: v_mul_f32_e32 v20, v3, v19
	if (ex) { float r0 = esc_fmul(F(v3), F(v19)); v20 = U(r0); }
	// 688: v_mul_f32_e32 v18, v3, v17
	if (ex) { float r0 = esc_fmul(F(v3), F(v17)); v18 = U(r0); }
	// 689: v_mac_f32_e32 v2, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 690: v_mov_b32_e32 v14, v20
	if (ex) { v14 = v20; }
	// 691: v_mac_f32_e32 v2, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 692: v_rsq_f32_e32 v24, v2
	if (ex) { v24 = U(inversesqrt(flush(F(v2)))); }
	// 693: v_mul_f32_e32 v3, v24, v4
	if (ex) { float r0 = esc_fmul(F(v24), F(v4)); v3 = U(r0); }
	// 694: v_mul_f32_e32 v25, v24, v7
	if (ex) { float r0 = esc_fmul(F(v24), F(v7)); v25 = U(r0); }
	// 695: v_mul_f32_e32 v23, v24, v1
	if (ex) { float r0 = esc_fmul(F(v24), F(v1)); v23 = U(r0); }
	// 696: v_mul_f32_e32 v29, v17, v3
	if (ex) { float r0 = esc_fmul(F(v17), F(v3)); v29 = U(r0); }
	// 697: v_mul_f32_e32 v5, v27, v25
	if (ex) { float r0 = esc_fmul(F(v27), F(v25)); v5 = U(r0); }
	// 698: v_mul_f32_e32 v22, v27, v23
	if (ex) { float r0 = esc_fmul(F(v27), F(v23)); v22 = U(r0); }
	// 699: v_mul_f32_e32 v1, v9, v23
	if (ex) { float r0 = esc_fmul(F(v9), F(v23)); v1 = U(r0); }
	// 700: v_mul_f32_e32 v4, v19, v25
	if (ex) { float r0 = esc_fmul(F(v19), F(v25)); v4 = U(r0); }
	// 701: v_mac_f32_e64 v29, v25, -v9
	if (ex) { precise float r0 = F(v25) * (-F(v9)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 702: v_mul_f32_e32 v7, v27, v3
	if (ex) { float r0 = esc_fmul(F(v27), F(v3)); v7 = U(r0); }
	// 703: v_mac_f32_e64 v1, v3, -v19
	if (ex) { precise float r0 = F(v3) * (-F(v19)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 704: v_mac_f32_e64 v4, v23, -v17
	if (ex) { precise float r0 = F(v23) * (-F(v17)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 705: v_mad_f32 v2, v15, v29, v22
	if (ex) { precise float r0 = F(v15) * F(v29); precise float r1 = r0 + F(v22); v2 = U(r1); }
	// 706: v_mac_f32_e32 v5, v1, v15
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 707: v_mac_f32_e32 v7, v4, v15
	if (ex) { precise float r0 = F(v4) * F(v15); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 708: v_mac_f32_e32 v2, v19, v26
	if (ex) { precise float r0 = F(v19) * F(v26); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 709: v_mac_f32_e32 v5, v17, v26
	if (ex) { precise float r0 = F(v17) * F(v26); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 710: v_mac_f32_e32 v7, v9, v26
	if (ex) { precise float r0 = F(v9) * F(v26); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 711: v_mul_f32_e32 v3, v2, v2
	if (ex) { float r0 = esc_fmul(F(v2), F(v2)); v3 = U(r0); }
	// 712: v_mac_f32_e32 v3, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 713: v_mac_f32_e32 v3, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 714: v_rsq_f32_e32 v17, v3
	if (ex) { v17 = U(inversesqrt(flush(F(v3)))); }
	// 715: v_mul_f32_e32 v3, v17, v2
	if (ex) { float r0 = esc_fmul(F(v17), F(v2)); v3 = U(r0); }
	// 716: v_mul_f32_e32 v2, v17, v5
	if (ex) { float r0 = esc_fmul(F(v17), F(v5)); v2 = U(r0); }
	// 717: v_mul_f32_e32 v9, v17, v7
	if (ex) { float r0 = esc_fmul(F(v17), F(v7)); v9 = U(r0); }
	ex = ex && !(F(v21) >= F(0x00000000u)); // 718: v_cmpx_nge_f32_sdwa v21, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 720: v_cmp_le_f32_e32 vcc, 0, v20
	// 721: v_add_f32_sdwa v14, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v14 = U(r0); }
	// 722: v_add_f32_sdwa v15, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v15 = U(r0); }
	// 723: v_cndmask_b32_sdwa v14, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? U((-F(v14))) : v14); }
	m106 = ex && (F(0x00000000u) <= F(v18)); // 724: v_cmp_le_f32_e32 vcc, 0, v18
	// 725: v_cndmask_b32_sdwa v18, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v15))) : v15); }
	ex = m0; // 726: s_mov_b64 exec, s[0:1]
	// 727: s_load_dword vcc_lo, s[72:73], 0x64
	s106 = ubo(107);
	// 728: v_fma_f32 v17, 0.5, v55, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v55), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 729: v_fma_f32 v19, 0.5, v57, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v57), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 731: v_log_f32_sdwa v15, |vcc_lo| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(s106))))); }
	// 732: v_max_f32_sdwa v20, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v20 = U(cl); }
	// 733: v_fma_f32 v16, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 734: v_mad_f32 v17, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 735: v_mad_f32 v19, 0x41700000, v19, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 736: v_mul_f32_e32 v22, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v22 = U(r0); }
	// 737: v_mad_f32 v20, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 738: v_log_f32_sdwa v18, |v48| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v48))))); }
	// 739: v_cvt_u32_f32_e32 v21, v17
	if (ex) { v21 = cvt_u32(F(v17)); }
	// 740: v_cvt_u32_f32_e32 v17, v19
	if (ex) { v17 = cvt_u32(F(v19)); }
	// 741: v_exp_f32_sdwa v22, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v22))), 0.0, 1.0); v22 = U(cl); }
	// 742: v_cvt_u32_f32_e32 v15, v20
	if (ex) { v15 = cvt_u32(F(v20)); }
	// 743: v_mad_f32 v20, 0x457ff000, v16, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 744: v_lshl_or_b32 v16, v21, 4, 8
	if (ex) { v16 = ((v21 << (0x00000004u & 31u)) | 0x00000008u); }
	// 745: v_log_f32_sdwa v21, |v47| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v21 = U(log2(flush(abs(F(v47))))); }
	// 746: v_mad_f32 v22, 0x41700000, v22, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	s106 = 0x3e800000u; // 747: s_mov_b32 vcc_lo, 0x3e800000
	// 748: v_cvt_u32_f32_e32 v20, v20
	if (ex) { v20 = cvt_u32(F(v20)); }
	// 749: v_and_b32_e32 v24, 0xfffff0ff, v16
	if (ex) { v24 = (0xfffff0ffu & v16); }
	// 750: v_mul_f32_sdwa v23, vcc_lo, v56 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v56)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 751: v_mul_f32_e32 v19, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v19 = U(r0); }
	// 752: v_mul_f32_e32 v21, 0x3ee8ba2e, v21
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v21)); v21 = U(r0); }
	// 753: v_add_f32_sdwa v18, |v3|, |v2| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v3)), abs(F(v2))); v18 = U(r0); }
	// 754: v_lshl_or_b32 v17, v17, 8, v24
	if (ex) { v17 = ((v17 << (0x00000008u & 31u)) | v24); }
	// 755: v_cvt_u32_f32_e32 v13, v22
	if (ex) { v13 = cvt_u32(F(v22)); }
	// 756: v_fma_f32 v22, 0.5, v14, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v14), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 757: v_exp_f32_e32 v14, v19
	if (ex) { v14 = U(exp2(flush(F(v19)))); }
	// 758: v_mul_f32_e32 v19, 0x437f0000, v37
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v37)); v19 = U(r0); }
	// 759: v_and_b32_e32 v24, 0xff000ff8, v17
	if (ex) { v24 = (0xff000ff8u & v17); }
	// 760: v_and_b32_e32 v17, 0xfff, v20
	if (ex) { v17 = (0x00000fffu & v20); }
	// 761: v_add_f32_sdwa v11, v18, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v18), abs(F(v9))); v11 = U(r0); }
	// 762: v_mad_f32 v16, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 763: v_log_f32_sdwa v23, |v52| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v23 = U(log2(flush(abs(F(v52))))); }
	// 764: v_mad_f32 v7, 0x457ff000, v22, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 765: v_lshl_or_b32 v22, v15, 12, v24
	if (ex) { v22 = ((v15 << (0x0000000cu & 31u)) | v24); }
	// 766: v_mul_f32_e32 v15, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v15 = U(r0); }
	// 767: v_cvt_pk_u8_f32 v19, v19, 3, 0
	if (ex) { v19 = cvt_pk_u8(F(v19), 0x00000003u, 0x00000000u); }
	// 768: v_exp_f32_e32 v20, v21
	if (ex) { v20 = U(exp2(flush(F(v21)))); }
	// 769: v_mul_f32_e32 v18, 0x3ee8ba2e, v23
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v23)); v18 = U(r0); }
	// 770: v_and_b32_e32 v21, 0xff00fff8, v22
	if (ex) { v21 = (0xff00fff8u & v22); }
	// 771: v_rcp_f32_e32 v11, v11
	if (ex) { v11 = U((1.0 / flush(F(v11)))); }
	// 772: v_cvt_u32_f32_e32 v14, v16
	if (ex) { v14 = cvt_u32(F(v16)); }
	// 773: v_mul_f32_sdwa v12, vcc_lo, v54 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v54)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 774: v_lshlrev_b32_e32 v16, 12, v17
	if (ex) { v16 = (v17 << (0x0000000cu & 31u)); }
	// 775: v_lshl_or_b32 v17, v13, 16, v21
	if (ex) { v17 = ((v13 << (0x00000010u & 31u)) | v21); }
	// 776: v_cvt_u32_f32_e32 v13, v7
	if (ex) { v13 = cvt_u32(F(v7)); }
	// 777: v_max_f32_sdwa v7, 0, v53 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v53)), 0.0, 1.0); v7 = U(cl); }
	// 778: v_cvt_pk_u8_f32 v10, v15, 2, v19
	if (ex) { v10 = cvt_pk_u8(F(v15), 0x00000002u, v19); }
	// 779: v_mul_f32_e32 v15, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v15 = U(r0); }
	// 780: v_and_b32_e32 v19, 0xff0ffff8, v17
	if (ex) { v19 = (0xff0ffff8u & v17); }
	// 781: v_exp_f32_e32 v17, v18
	if (ex) { v17 = U(exp2(flush(F(v18)))); }
	// 782: v_mul_f32_e32 v9, v11, v9
	if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v9 = U(r0); }
	// 783: v_mul_f32_e32 v12, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v12 = U(r0); }
	// 784: v_and_or_b32 v13, 0xfff, v13, v16
	if (ex) { v13 = ((0x00000fffu & v13) | v16); }
	// 785: v_lshl_or_b32 v14, v14, 20, v19
	if (ex) { v14 = ((v14 << (0x00000014u & 31u)) | v19); }
	// 786: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 787: v_cvt_pk_u8_f32 v15, v15, 1, v10
	if (ex) { v15 = cvt_pk_u8(F(v15), 0x00000001u, v10); }
	// 788: v_mul_f32_e32 v16, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v16 = U(r0); }
	// 789: v_mul_f32_e32 v10, v11, v3
	if (ex) { float r0 = esc_fmul(F(v11), F(v3)); v10 = U(r0); }
	// 790: v_cvt_pk_u8_f32 v3, v12, 3, v14
	if (ex) { v3 = cvt_pk_u8(F(v12), 0x00000003u, v14); }
	// 791: v_cvt_pk_u8_f32 v7, v7, 3, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000003u, v13); }
	// 792: v_mul_f32_e32 v11, v11, v2
	if (ex) { float r0 = esc_fmul(F(v11), F(v2)); v11 = U(r0); }
	// 793: v_cvt_pk_u8_f32 v2, v16, 0, v15
	if (ex) { v2 = cvt_pk_u8(F(v16), 0x00000000u, v15); }
	// 794: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 795: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 797: v_cmp_le_f32_e32 vcc, 0, v10
	// 798: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 799: v_add_f32_sdwa v10, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v10 = U(r0); }
	// 800: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 801: v_cmp_le_f32_e32 vcc, 0, v11
	// 802: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	ex = m0; // 803: s_mov_b64 exec, s[0:1]
	// 804: s_load_dwordx2 vcc, s[72:73], 0x24
	s106 = ubo(108);
	s107 = ubo(109);
	// 805: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 806: v_fma_f32 v11, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 808: v_max_f32_sdwa v9, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v9 = U(cl); }
	// 809: v_mul_f32_e32 v8, 0x3a83126f, v38
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v38)); v8 = U(r0); }
	// 810: v_max_f32_sdwa v12, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v12 = U(cl); }
	// 811: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 812: v_mad_f32 v11, 0x437f0000, v11, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 813: v_mad_f32 v13, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 814: v_mul_f32_e32 v9, 0x3a83126f, v39
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v39)); v9 = U(r0); }
	// 815: v_mad_f32 v12, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 816: v_cvt_u32_f32_sdwa v14, v10 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v14 = (v14 & 0xff00ffffu) | ((cvt_u32(F(v10)) & 0xffu) << 16u); }
	// 817: v_cvt_u32_f32_e32 v10, v11
	if (ex) { v10 = cvt_u32(F(v11)); }
	// 818: v_cvt_u32_f32_e32 v11, v13
	if (ex) { v11 = cvt_u32(F(v13)); }
	// 819: v_max_f32_sdwa v6, 0, v58 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v58)), 0.0, 1.0); v6 = U(cl); }
	// 820: v_cvt_u32_f32_e32 v5, v12
	if (ex) { v5 = cvt_u32(F(v12)); }
	// 821: v_lshlrev_b32_sdwa v13, 8, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v13 = (((v14 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 822: v_mul_f32_e32 v12, 0x3a83126f, v40
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v40)); v12 = U(r0); }
	// 823: v_cvt_pkrtz_f16_f32_e32 v0, v0, v30
	if (ex) { v0 = pkrtz(F(v0), F(v30)); }
	// 824: v_mul_f32_e32 v4, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v4 = U(r0); }
	// 825: v_cvt_pkrtz_f16_f32_e64 v6, v8, 0
	if (ex) { v6 = pkrtz(F(v8), F(0x00000000u)); }
	// 826: v_cvt_pkrtz_f16_f32_e32 v1, v9, v12
	if (ex) { v1 = pkrtz(F(v9), F(v12)); }
	// 827: v_and_or_b32 v9, 0xff, v10, v13
	if (ex) { v9 = ((0x000000ffu & v10) | v13); }
	// 828: v_lshl_or_b32 v8, v11, 16, v9
	if (ex) { v8 = ((v11 << (0x00000010u & 31u)) | v9); }
	// 829: v_and_b32_e32 v8, 0xff0fffff, v8
	if (ex) { v8 = (0xff0fffffu & v8); }
	// 830: v_lshl_or_b32 v5, v5, 20, v8
	if (ex) { v5 = ((v5 << (0x00000014u & 31u)) | v8); }
	// 831: v_cvt_pk_u8_f32 v4, v4, 3, v5
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000003u, v5); }
	ex = m76; // 832: s_mov_b64 exec, s[76:77]
	if (ex) mrt0 = uvec4(v2, 0u, 0u, 0u); // 833: exp mrt0 v2, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 834: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 835: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v4, 0u, 0u, 0u); // 836: exp mrt3 v4, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 837: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v6, 0u, 0u); // 838: exp mrt5 v1, v1, v6, v6 done compr
}
