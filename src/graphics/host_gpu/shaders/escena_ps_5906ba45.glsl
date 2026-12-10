// GENERADO por tools/rn/escena/gen.py desde 5906ba4566e7bc03 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s72 = 0x3d4ccccdu; // 5: s_mov_b32 s72, 0x3d4ccccd
	// 8: s_load_dword vcc_lo, s[56:57], 0xd8
	s106 = ubo(0);
	// 11: s_load_dwordx2 s[62:63], s[56:57], 0xe8
	s62 = ubo(1);
	s63 = ubo(2);
	// 13: s_load_dwordx2 s[64:65], s[56:57], 0x124
	s64 = ubo(3);
	s65 = ubo(4);
	// 14: s_load_dword s73, s[56:57], 0x98
	s73 = ubo(5);
	// 17: s_load_dword s70, s[56:57], 0x3c
	s70 = ubo(6);
	// 18: s_load_dwordx2 s[66:67], s[56:57], 0x60
	s66 = ubo(7);
	s67 = ubo(8);
	// 19: s_load_dword s71, s[56:57], 0x150
	s71 = ubo(9);
	// 20: s_load_dwordx4 s[52:55], s[56:57], 0x50
	s52 = ubo(10);
	s53 = ubo(11);
	s54 = ubo(12);
	m58 = ex; // 21: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	// 24: s_load_dword s74, s[60:61], 0x6b8
	s74 = ubo(13);
	if (ex) v26 = imov(1, 2, 2); // 25: v_interp_mov_f32_e32 v26, p0, attr1.z
	if (ex) v28 = imov(1, 2, 0); // 26: v_interp_mov_f32_e32 v28, p10, attr1.z
	if (ex) v8 = imov(1, 3, 2); // 27: v_interp_mov_f32_e32 v8, p0, attr1.w
	if (ex) v4 = imov(1, 3, 0); // 28: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v7 = imov(3, 1, 2); // 29: v_interp_mov_f32_e32 v7, p0, attr3.y
	if (ex) v11 = imov(3, 1, 0); // 30: v_interp_mov_f32_e32 v11, p10, attr3.y
	// 31: v_fma_mix_f32 v18, 1.0, v28, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v26 >> 16u)))); v18 = U(r0); }
	if (ex) v27 = imov(1, 2, 1); // 32: v_interp_mov_f32_e32 v27, p20, attr1.z
	// 33: v_fma_mix_f32 v9, 1.0, v4, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v8))); v9 = U(r0); }
	if (ex) v5 = imov(1, 3, 1); // 34: v_interp_mov_f32_e32 v5, p20, attr1.w
	// 35: v_fma_mix_f32 v16, 1.0, v11, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v7))); v16 = U(r0); }
	// 36: v_fma_mix_f32 v13, 1.0, v11, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v7 >> 16u)))); v13 = U(r0); }
	if (ex) v15 = imov(3, 1, 1); // 37: v_interp_mov_f32_e32 v15, p20, attr3.y
	// 38: v_fma_mix_f32 v17, v0, v9, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v8)); v17 = U(r0); }
	// 39: v_fma_mix_f32 v12, 1.0, v4, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v8 >> 16u)))); v12 = U(r0); }
	// 40: v_fma_mix_f32 v4, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v4 = U(r0); }
	// 41: v_fma_mix_f32 v6, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v6 = U(r0); }
	// 42: v_fma_mix_f32 v5, 1.0, v27, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v26 >> 16u)))); v5 = U(r0); }
	// 43: v_fma_mix_f32 v14, 1.0, v15, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v7 >> 16u)))); v14 = U(r0); }
	// 44: v_fma_mix_f32 v12, v0, v12, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v8 >> 16u))); v12 = U(r0); }
	// 45: v_mac_f32_e32 v17, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v4 = imov(3, 3, 2); // 46: v_interp_mov_f32_e32 v4, p0, attr3.w
	// 47: v_fma_mix_f32 v11, 1.0, v15, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v7))); v11 = U(r0); }
	if (ex) v10 = imov(3, 0, 0); // 48: v_interp_mov_f32_e32 v10, p10, attr3.x
	if (ex) v20 = imov(3, 0, 2); // 49: v_interp_mov_f32_e32 v20, p0, attr3.x
	// 50: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 51: s_load_dword vcc_lo, s[56:57], 0x1ac
	s106 = ubo(14);
	m68 = ex && (F(s74) >= F(0x00000000u)); // 53: v_cmp_ge_f32_sdwa s[68:69], s74, 0 src0_sel:DWORD src1_sel:DWORD
	// 54: v_sub_f32_sdwa v9, s66, s67 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s66), F(s67)); v9 = U(r0); }
	// 55: v_fma_mix_f32 v22, 1.0, v10, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v20))); v22 = U(r0); }
	if (ex) v25 = imov(2, 0, 2); // 56: v_interp_mov_f32_e32 v25, p0, attr2.x
	// 57: v_fma_mix_f32 v21, v0, v13, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v7 >> 16u))); v21 = U(r0); }
	if (ex) v13 = imov(3, 3, 0); // 58: v_interp_mov_f32_e32 v13, p10, attr3.w
	// 59: v_fma_mix_f32 v23, v0, v16, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v7)); v23 = U(r0); }
	// 60: v_fma_mix_f32 v16, v0, v18, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v26 >> 16u))); v16 = U(r0); }
	if (ex) v7 = imov(3, 3, 1); // 61: v_interp_mov_f32_e32 v7, p20, attr3.w
	// 62: v_fma_mix_f32 v30, v0, v22, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v20)); v30 = U(r0); }
	// 63: v_fma_mix_f32 v19, 1.0, v13, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v4 >> 16u)))); v19 = U(r0); }
	// 64: v_fma_mix_f32 v22, 1.0, v10, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v20 >> 16u)))); v22 = U(r0); }
	// 65: v_mac_f32_e32 v16, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 66: v_fma_mix_f32 v5, 1.0, v7, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v4))); v5 = U(r0); }
	// 67: v_mad_f32 v18, v1, v6, v12
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v12); v18 = U(r1); }
	// 68: v_fma_mix_f32 v12, 1.0, v13, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v4))); v12 = U(r0); }
	// 69: v_fma_mix_f32 v19, v0, v19, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v4 >> 16u))); v19 = U(r0); }
	// 70: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	// 71: s_load_dwordx2 vcc, s[56:57], 0x1c0
	s106 = ubo(15);
	s107 = ubo(16);
	// 72: v_mac_f32_e32 v21, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 73: image_sample v[13:15], v[16:17], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v17))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 74: v_fma_mix_f32 v12, v0, v12, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v4)); v12 = U(r0); }
	// 76: v_mul_f32_sdwa v6, vcc_lo, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 77: s_load_dword vcc_lo, s[56:57], 0x118
	s106 = ubo(17);
	// 78: v_mac_f32_e32 v23, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 79: v_fma_mix_f32 v11, 1.0, v7, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v4 >> 16u)))); v11 = U(r0); }
	// 80: v_mad_f32 v4, v1, v5, v12
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v12); v4 = U(r1); }
	// 81: v_max_f32_sdwa v12, s72, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = U(fmax_e(F(s72), F(s62))); }
	// 82: image_sample v7, v[16:17], s[40:47], s[32:35] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v16), F(v17))); if (ex) { v7 = U(r[0]); } }
	// 84: v_rcp_f32_e32 v34, vcc_lo
	if (ex) { v34 = U((1.0 / flush(F(s106)))); }
	// 85: v_mad_f32 v5, v1, v11, v19
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v19); v5 = U(r1); }
	if (ex) v11 = imov(3, 0, 1); // 86: v_interp_mov_f32_e32 v11, p20, attr3.x
	// 87: s_load_dword vcc_lo, s[56:57], 0x88
	s106 = ubo(18);
	// 88: v_mul_f32_e32 v29, vcc_hi, v6
	if (ex) { float r0 = esc_fmul(F(s107), F(v6)); v29 = U(r0); }
	// 90: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 91: image_sample v33, v[4:5], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v4), F(v5))); if (ex) { v33 = U(r[0]); } }
	// 92: image_sample v[4:6], v[16:17], s[24:31], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 93: v_fma_mix_f32 v36, 1.0, v11, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v20 >> 16u)))); v36 = U(r0); }
	m106 = ex && !(F(v29) <= F(s70)); // 94: v_cmp_nle_f32_sdwa vcc, v29, s70 src0_sel:DWORD src1_sel:DWORD
	// 95: v_rcp_f32_e32 v32, v12
	if (ex) { v32 = U((1.0 / flush(F(v12)))); }
	// 96: v_fma_mix_f32 v19, 1.0, v11, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v20))); v19 = U(r0); }
	// 97: image_sample v[10:12], v[16:17], s[16:23], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 98: v_fma_mix_f32 v20, v0, v22, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v20 >> 16u))); v20 = U(r0); }
	if (ex) v22 = imov(3, 2, 2); // 99: v_interp_mov_f32_e32 v22, p0, attr3.z
	// 100: v_mul_f32_e32 v42, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v42 = U(r0); }
	// 101: v_mad_f32 v19, v1, v19, v30
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v30); v19 = U(r1); }
	if (ex) v30 = imov(3, 2, 1); // 102: v_interp_mov_f32_e32 v30, p20, attr3.z
	// 103: v_mac_f32_e32 v20, v36, v1
	if (ex) { precise float r0 = F(v36) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v36 = imov(3, 2, 0); // 104: v_interp_mov_f32_e32 v36, p10, attr3.z
	// 105: v_rcp_f32_e32 v31, v9
	if (ex) { v31 = U((1.0 / flush(F(v9)))); }
	// 106: v_max_f32_sdwa v9, s72, s64 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = U(fmax_e(F(s72), F(s64))); }
	// 107: v_cvt_f32_i32_e32 v41, v25
	if (ex) { v41 = U(float(int(v25))); }
	// 108: v_mul_f32_e32 v45, v20, v23
	if (ex) { float r0 = esc_fmul(F(v20), F(v23)); v45 = U(r0); }
	// 109: v_fma_mix_f32 v25, 1.0, v36, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v22))); v25 = U(r0); }
	// 110: v_fma_mix_f32 v36, 1.0, v36, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v22 >> 16u)))); v36 = U(r0); }
	// 111: v_rcp_f32_e32 v40, v9
	if (ex) { v40 = U((1.0 / flush(F(v9)))); }
	// 112: v_fma_mix_f32 v9, 1.0, v30, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v22))); v9 = U(r0); }
	// 113: v_fma_mix_f32 v24, 1.0, v30, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v22 >> 16u)))); v24 = U(r0); }
	// 114: v_fma_mix_f32 v25, v0, v25, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v22)); v25 = U(r0); }
	// 115: v_fma_mix_f32 v22, v0, v36, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v22 >> 16u))); v22 = U(r0); }
	// 116: v_mac_f32_e64 v42, -v19, v23
	if (ex) { precise float r0 = (-F(v19)) * F(v23); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 117: v_mov_b32_e32 v30, 0x3f4ccccd
	if (ex) { v30 = 0x3f4ccccdu; }
	// 118: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 119: v_mac_f32_e32 v25, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 120: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 121: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 122: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 123: v_mac_f32_e32 v22, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 124: v_mul_f32_e32 v46, v19, v25
	if (ex) { float r0 = esc_fmul(F(v19), F(v25)); v46 = U(r0); }
	// 125: v_mac_f32_e64 v45, -v18, v25
	if (ex) { precise float r0 = (-F(v18)) * F(v25); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 127: v_mad_f32 v15, 2.0, s63, v15
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 128: v_mad_f32 v43, 2.0, s65, v14
	if (ex) { precise float r0 = F(0x40000000u) * F(s65); precise float r1 = r0 + F(v14); v43 = U(r1); }
	// 129: v_mad_f32 v44, 2.0, s73, v13
	if (ex) { precise float r0 = F(0x40000000u) * F(s73); precise float r1 = r0 + F(v13); v44 = U(r1); }
	// 130: v_mac_f32_e64 v46, -v20, v21
	if (ex) { precise float r0 = (-F(v20)) * F(v21); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 131: v_mul_f32_e32 v13, v41, v45
	if (ex) { float r0 = esc_fmul(F(v41), F(v45)); v13 = U(r0); }
	// 132: v_add_f32_e32 v15, -1.0, v15
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); v15 = U(r0); }
	// 133: v_add_f32_e32 v39, -1.0, v43
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v43)); v39 = U(r0); }
	// 134: v_add_f32_e32 v43, -1.0, v44
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v44)); v43 = U(r0); }
	// 136: v_subrev_f32_e32 v7, s67, v7
	if (ex) { float r0 = esc_fsub(F(v7), F(s67)); v7 = U(r0); }
	// 137: v_mul_f32_e32 v14, v41, v46
	if (ex) { float r0 = esc_fmul(F(v41), F(v46)); v14 = U(r0); }
	// 138: v_mul_f32_sdwa v15, v8, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v8), F(v15)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 139: v_mul_f32_sdwa v34, v34, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v34), F(v39)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 140: v_mul_f32_sdwa v8, v35, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v43)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 141: v_mul_f32_e32 v31, v31, v7
	if (ex) { float r0 = esc_fmul(F(v31), F(v7)); v31 = U(r0); }
	// 142: v_cndmask_b32_e32 v24, 0, v29, vcc
	if (ex) { v24 = (m106 ? v29 : 0x00000000u); }
	// 143: v_add_f32_e32 v15, s62, v15
	if (ex) { float r0 = esc_fadd(F(s62), F(v15)); v15 = U(r0); }
	// 144: v_add_f32_e32 v34, s64, v34
	if (ex) { float r0 = esc_fadd(F(s64), F(v34)); v34 = U(r0); }
	m106 = ex && !(F(v8) <= F(s70)); // 145: v_cmp_nle_f32_sdwa vcc, v8, s70 src0_sel:DWORD src1_sel:DWORD
	// 147: v_mad_f32 v47, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 148: v_cndmask_b32_e64 v33, v33, s74, s[68:69]
	if (ex) { v33 = (m68 ? s74 : v33); }
	// 149: v_add_f32_sdwa v4, -1.0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 150: v_add_f32_sdwa v15, -1.0, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v34)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 151: v_mad_f32 v44, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 152: v_mul_f32_e32 v5, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v5 = U(r0); }
	// 153: v_cndmask_b32_e32 v39, 0, v8, vcc
	if (ex) { v39 = (m106 ? v8 : 0x00000000u); }
	// 154: v_mul_f32_e32 v32, v32, v4
	if (ex) { float r0 = esc_fmul(F(v32), F(v4)); v32 = U(r0); }
	m106 = ex && !(F(v33) <= F(s70)); // 155: v_cmp_nle_f32_sdwa vcc, v33, s70 src0_sel:DWORD src1_sel:DWORD
	// 156: v_mul_f32_e32 v4, v40, v15
	if (ex) { float r0 = esc_fmul(F(v40), F(v15)); v4 = U(r0); }
	// 157: v_mac_f32_e32 v5, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 158: v_mul_f32_e32 v15, v41, v42
	if (ex) { float r0 = esc_fmul(F(v41), F(v42)); v15 = U(r0); }
	// 160: v_mul_f32_e32 v40, s52, v10
	if (ex) { float r0 = esc_fmul(F(s52), F(v10)); v40 = U(r0); }
	// 161: v_cndmask_b32_e32 v35, 0, v33, vcc
	if (ex) { v35 = (m106 ? v33 : 0x00000000u); }
	m106 = ex && !(F(v32) <= F(s70)); // 162: v_cmp_nle_f32_sdwa vcc, v32, s70 src0_sel:DWORD src1_sel:DWORD
	// 163: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 164: v_mul_f32_e32 v43, s53, v11
	if (ex) { float r0 = esc_fmul(F(s53), F(v11)); v43 = U(r0); }
	// 165: v_mul_f32_e32 v12, s54, v12
	if (ex) { float r0 = esc_fmul(F(s54), F(v12)); v12 = U(r0); }
	// 166: v_mov_b32_e32 v45, 1.0
	if (ex) { v45 = 0x3f800000u; }
	// 167: v_cndmask_b32_e32 v10, 0, v32, vcc
	if (ex) { v10 = (m106 ? v32 : 0x00000000u); }
	m106 = ex && !(F(v4) <= F(s70)); // 168: v_cmp_nle_f32_sdwa vcc, v4, s70 src0_sel:DWORD src1_sel:DWORD
	// 169: v_max_f32_e32 v34, 0, v5
	if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 170: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 171: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	m76 = ex; // 172: s_mov_b64 s[76:77], exec
	// 173: v_cndmask_b32_e32 v5, 0, v4, vcc
	if (ex) { v5 = (m106 ? v4 : 0x00000000u); }
	m106 = ex && !(F(s71) <= F(s70)); // 174: v_cmp_nle_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	// 175: v_sqrt_f32_e32 v42, v34
	if (ex) { v42 = U(sqrt(flush(F(v34)))); }
	// 176: v_cndmask_b32_sdwa v34, 0, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s71 : 0x00000000u); }
	ex = ex && (F(s70) < F(v8)); // 177: v_cmpx_lt_f32_e32 s70, v8
	// 179: s_load_dwordx4 s[8:11], s[56:57], 0x70
	s8 = ubo(19);
	s9 = ubo(20);
	s10 = ubo(21);
	// 180: s_load_dword vcc_lo, s[56:57], 0x8c
	s106 = ubo(22);
	// 183: image_sample v[7:9], v[16:17], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v17))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 184: v_mov_b32_e32 v30, vcc_lo
	if (ex) { v30 = s106; }
	// 185: v_mov_b32_e32 v45, s8
	if (ex) { v45 = s8; }
	// 186: v_mov_b32_e32 v46, s9
	if (ex) { v46 = s9; }
	// 187: v_mov_b32_e32 v41, s10
	if (ex) { v41 = s10; }
	// 189: v_mad_f32 v36, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 190: v_mad_f32 v37, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 191: v_mul_f32_e32 v7, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v7 = U(r0); }
	// 192: v_mac_f32_e32 v7, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 193: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 194: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 195: v_sqrt_f32_e32 v38, v7
	if (ex) { v38 = U(sqrt(flush(F(v7)))); }
	ex = m76; // 196: s_mov_b64 exec, s[76:77]
	// 197: v_sub_f32_e32 v36, v36, v47
	if (ex) { float r0 = esc_fsub(F(v36), F(v47)); v36 = U(r0); }
	// 198: v_sub_f32_e32 v37, v37, v44
	if (ex) { float r0 = esc_fsub(F(v37), F(v44)); v37 = U(r0); }
	// 199: v_sub_f32_e32 v38, v38, v42
	if (ex) { float r0 = esc_fsub(F(v38), F(v42)); v38 = U(r0); }
	// 200: v_sub_f32_e32 v30, v30, v31
	if (ex) { float r0 = esc_fsub(F(v30), F(v31)); v30 = U(r0); }
	// 201: v_sub_f32_e32 v7, v45, v40
	if (ex) { float r0 = esc_fsub(F(v45), F(v40)); v7 = U(r0); }
	// 202: v_mac_f32_e32 v47, v36, v39
	if (ex) { precise float r0 = F(v36) * F(v39); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 203: v_mac_f32_e32 v44, v37, v39
	if (ex) { precise float r0 = F(v37) * F(v39); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 204: v_mad_f32 v38, v39, v38, v42
	if (ex) { precise float r0 = F(v39) * F(v38); precise float r1 = r0 + F(v42); v38 = U(r1); }
	// 205: v_sub_f32_e32 v8, v46, v43
	if (ex) { float r0 = esc_fsub(F(v46), F(v43)); v8 = U(r0); }
	// 206: v_sub_f32_e32 v11, v41, v12
	if (ex) { float r0 = esc_fsub(F(v41), F(v12)); v11 = U(r0); }
	// 207: v_mul_f32_e32 v36, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v36 = U(r0); }
	// 208: v_sub_f32_e32 v9, v9, v6
	if (ex) { float r0 = esc_fsub(F(v9), F(v6)); v9 = U(r0); }
	// 209: v_mad_f32 v7, v39, v7, v40
	if (ex) { precise float r0 = F(v39) * F(v7); precise float r1 = r0 + F(v40); v7 = U(r1); }
	// 210: v_mov_b32_e32 v40, 0x3f4ccccd
	if (ex) { v40 = 0x3f4ccccdu; }
	// 211: v_mad_f32 v11, v39, v11, v12
	if (ex) { precise float r0 = F(v39) * F(v11); precise float r1 = r0 + F(v12); v11 = U(r1); }
	// 212: v_mac_f32_e32 v36, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 213: v_mad_f32 v9, v39, v9, v6
	if (ex) { precise float r0 = F(v39) * F(v9); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 214: v_mad_f32 v6, v39, v30, v31
	if (ex) { precise float r0 = F(v39) * F(v30); precise float r1 = r0 + F(v31); v6 = U(r1); }
	// 215: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 216: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 217: v_mac_f32_e32 v36, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 218: v_mac_f32_e32 v43, v8, v39
	if (ex) { precise float r0 = F(v8) * F(v39); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 219: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 220: v_rsq_f32_e32 v30, v36
	if (ex) { v30 = U(inversesqrt(flush(F(v36)))); }
	// 221: v_mul_f32_e32 v31, v30, v47
	if (ex) { float r0 = esc_fmul(F(v30), F(v47)); v31 = U(r0); }
	// 222: v_mul_f32_e32 v12, v30, v38
	if (ex) { float r0 = esc_fmul(F(v30), F(v38)); v12 = U(r0); }
	// 223: v_mul_f32_e32 v30, v30, v44
	if (ex) { float r0 = esc_fmul(F(v30), F(v44)); v30 = U(r0); }
	ex = ex && (F(s70) < F(v33)); // 224: v_cmpx_lt_f32_e32 s70, v33
	// 226: s_load_dwordx2 vcc, s[56:57], 0xb0
	s106 = ubo(23);
	s107 = ubo(24);
	// 228: v_mad_f32 v39, vcc_hi, v6, -v6
	if (ex) { precise float r0 = F(s107) * F(v6); precise float r1 = r0 + (-F(v6)); v39 = U(r1); }
	// 229: v_mad_f32 v38, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v38 = U(r1); }
	// 230: v_mad_f32 v37, vcc_lo, v43, -v43
	if (ex) { precise float r0 = F(s106) * F(v43); precise float r1 = r0 + (-F(v43)); v37 = U(r1); }
	// 231: v_mad_f32 v36, vcc_lo, v11, -v11
	if (ex) { precise float r0 = F(s106) * F(v11); precise float r1 = r0 + (-F(v11)); v36 = U(r1); }
	// 232: v_mad_f32 v40, v33, v39, v6
	if (ex) { precise float r0 = F(v33) * F(v39); precise float r1 = r0 + F(v6); v40 = U(r1); }
	// 233: v_mad_f32 v39, v33, v38, v7
	if (ex) { precise float r0 = F(v33) * F(v38); precise float r1 = r0 + F(v7); v39 = U(r1); }
	// 234: v_mad_f32 v41, v33, v37, v43
	if (ex) { precise float r0 = F(v33) * F(v37); precise float r1 = r0 + F(v43); v41 = U(r1); }
	// 235: v_mad_f32 v42, v33, v36, v11
	if (ex) { precise float r0 = F(v33) * F(v36); precise float r1 = r0 + F(v11); v42 = U(r1); }
	ex = m76; // 236: s_mov_b64 exec, s[76:77]
	// 237: v_sub_f32_e32 v36, v39, v7
	if (ex) { float r0 = esc_fsub(F(v39), F(v7)); v36 = U(r0); }
	// 238: v_sub_f32_e32 v37, v41, v43
	if (ex) { float r0 = esc_fsub(F(v41), F(v43)); v37 = U(r0); }
	// 239: v_sub_f32_e32 v38, v42, v11
	if (ex) { float r0 = esc_fsub(F(v42), F(v11)); v38 = U(r0); }
	// 240: v_sub_f32_e32 v39, v40, v6
	if (ex) { float r0 = esc_fsub(F(v40), F(v6)); v39 = U(r0); }
	// 241: v_mov_b32_e32 v33, 0x3f4ccccd
	if (ex) { v33 = 0x3f4ccccdu; }
	// 242: v_mad_f32 v42, v35, v36, v7
	if (ex) { precise float r0 = F(v35) * F(v36); precise float r1 = r0 + F(v7); v42 = U(r1); }
	// 243: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 244: v_mad_f32 v7, v35, v38, v11
	if (ex) { precise float r0 = F(v35) * F(v38); precise float r1 = r0 + F(v11); v7 = U(r1); }
	// 245: v_mac_f32_e32 v43, v37, v35
	if (ex) { precise float r0 = F(v37) * F(v35); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 246: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 247: v_mac_f32_e32 v6, v39, v35
	if (ex) { precise float r0 = F(v39) * F(v35); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 248: v_mov_b32_e32 v35, 1.0
	if (ex) { v35 = 0x3f800000u; }
	ex = ex && (F(s70) < F(v32)); // 249: v_cmpx_lt_f32_e32 s70, v32
	// 251: s_load_dword vcc_lo, s[56:57], 0xdc
	s106 = ubo(25);
	// 252: s_load_dwordx4 s[0:3], s[56:57], 0xc0
	s0 = ubo(26);
	s1 = ubo(27);
	s2 = ubo(28);
	// 254: v_mov_b32_e32 v33, vcc_lo
	if (ex) { v33 = s106; }
	// 255: v_mov_b32_e32 v35, s0
	if (ex) { v35 = s0; }
	// 256: v_mov_b32_e32 v36, s1
	if (ex) { v36 = s1; }
	// 257: v_mov_b32_e32 v37, s2
	if (ex) { v37 = s2; }
	ex = m76; // 258: s_mov_b64 exec, s[76:77]
	m106 = m76; // 259: s_mov_b64 vcc, s[76:77]
	// 260: v_sub_f32_e32 v35, v35, v42
	if (ex) { float r0 = esc_fsub(F(v35), F(v42)); v35 = U(r0); }
	// 261: v_sub_f32_e32 v36, v36, v43
	if (ex) { float r0 = esc_fsub(F(v36), F(v43)); v36 = U(r0); }
	// 262: v_sub_f32_e32 v37, v37, v7
	if (ex) { float r0 = esc_fsub(F(v37), F(v7)); v37 = U(r0); }
	// 263: v_sub_f32_e32 v38, v33, v6
	if (ex) { float r0 = esc_fsub(F(v33), F(v6)); v38 = U(r0); }
	// 264: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 265: v_mac_f32_e32 v42, v35, v10
	if (ex) { precise float r0 = F(v35) * F(v10); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 266: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 267: v_mac_f32_e32 v43, v36, v10
	if (ex) { precise float r0 = F(v36) * F(v10); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 268: v_mad_f32 v38, v10, v38, v6
	if (ex) { precise float r0 = F(v10) * F(v38); precise float r1 = r0 + F(v6); v38 = U(r1); }
	// 269: v_mac_f32_e32 v7, v37, v10
	if (ex) { precise float r0 = F(v37) * F(v10); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 270: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	ex = ex && (F(s70) < F(v4)); // 271: v_cmpx_lt_f32_e32 s70, v4
	// 273: s_load_dwordx4 s[0:3], s[56:57], 0x100
	s0 = ubo(29);
	s1 = ubo(30);
	s2 = ubo(31);
	// 275: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 276: v_mov_b32_e32 v35, s1
	if (ex) { v35 = s1; }
	// 277: v_mov_b32_e32 v10, s2
	if (ex) { v10 = s2; }
	ex = m106; // 278: s_mov_b64 exec, vcc
	// 279: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(32);
	// 280: v_sub_f32_e32 v11, v32, v42
	if (ex) { float r0 = esc_fsub(F(v32), F(v42)); v11 = U(r0); }
	// 281: v_sub_f32_e32 v32, v35, v43
	if (ex) { float r0 = esc_fsub(F(v35), F(v43)); v32 = U(r0); }
	// 282: v_sub_f32_e32 v10, v10, v7
	if (ex) { float r0 = esc_fsub(F(v10), F(v7)); v10 = U(r0); }
	// 283: v_sub_f32_e32 v4, 0x3f4ccccd, v38
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v38)); v4 = U(r0); }
	m106 = ex && (F(s71) > F(s70)); // 284: v_cmp_gt_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	// 285: v_mac_f32_e32 v42, v11, v5
	if (ex) { precise float r0 = F(v11) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 286: v_mac_f32_e32 v43, v32, v5
	if (ex) { precise float r0 = F(v32) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 287: v_mad_f32 v33, v5, v10, v7
	if (ex) { precise float r0 = F(v5) * F(v10); precise float r1 = r0 + F(v7); v33 = U(r1); }
	// 288: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 289: v_mac_f32_e32 v38, v4, v5
	if (ex) { precise float r0 = F(v4) * F(v5); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 290: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 291: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 292: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(33);
	bool c292 = m106; // 293: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c292) {
		// 294: s_load_dwordx2 vcc, s[56:57], 0x148
		s106 = ubo(34);
		s107 = ubo(35);
		// 296: s_load_dword s18, s[56:57], 0x140
		s18 = ubo(36);
		// 298: v_mad_f32 v7, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v7 = U(r1); }
		// 299: v_mad_f32 v8, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v8 = U(r1); }
		// 300: image_sample v[4:6], v[16:17], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 301: v_mul_f32_sdwa v35, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v35 = U(r0); }
		// 302: image_sample v7, v[7:8], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 304: v_mul_f32_e32 v8, v35, v4
		if (ex) { float r0 = esc_fmul(F(v35), F(v4)); v8 = U(r0); }
		// 306: v_mul_f32_e32 v4, v35, v7
		if (ex) { float r0 = esc_fmul(F(v35), F(v7)); v4 = U(r0); }
		// 307: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 308: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 309: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	m106 = ex && (F(s70) < F(v29)); // 310: v_cmp_lt_f32_e32 vcc, s70, v29
	// 311: v_mul_f32_e32 v39, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v39 = U(r0); }
	// 312: v_mul_f32_e32 v40, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v40 = U(r0); }
	// 313: v_mul_f32_e32 v41, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v41 = U(r0); }
	// 314: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 315: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 316: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	s14 = 0x3f800000u; // 317: s_mov_b32 s14, 1.0
	bool c317 = subgroupAny(m106); // 318: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c317) {
		// 319: v_fma_mix_f32 v34, 1.0, v28, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v26))); v34 = U(r0); }
		// 320: s_load_dwordx2 vcc, s[56:57], 0x1b0
		s106 = ubo(37);
		s107 = ubo(38);
		if (ex) v29 = imov(1, 1, 2); // 322: v_interp_mov_f32_e32 v29, p0, attr1.y
		// 324: v_mad_f32 v4, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v4 = U(r1); }
		// 325: v_mad_f32 v5, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v5 = U(r1); }
		if (ex) v16 = imov(1, 1, 1); // 326: v_interp_mov_f32_e32 v16, p20, attr1.y
		if (ex) v17 = imov(1, 1, 0); // 327: v_interp_mov_f32_e32 v17, p10, attr1.y
		// 328: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(39);
		// 329: s_load_dwordx2 s[10:11], s[56:57], 0x190
		s10 = ubo(40);
		s11 = ubo(41);
		// 330: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 331: v_fma_mix_f32 v28, 1.0, v16, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v29 >> 16u)))); v28 = U(r0); }
		// 332: v_fma_mix_f32 v36, 1.0, v17, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v29 >> 16u)))); v36 = U(r0); }
		// 333: v_fma_mix_f32 v35, 1.0, v17, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v29))); v35 = U(r0); }
		// 334: v_fma_mix_f32 v17, 1.0, v16, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v29))); v17 = U(r0); }
		// 335: v_fma_mix_f32 v16, v0, v34, v26 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v26)); v16 = U(r0); }
		// 336: v_fma_mix_f32 v26, 1.0, v27, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v26))); v26 = U(r0); }
		// 337: v_fma_mix_f32 v7, v0, v36, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v29 >> 16u))); v7 = U(r0); }
		// 338: v_fma_mix_f32 v6, v0, v35, v29 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v29)); v6 = U(r0); }
		// 339: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(42);
		s9 = ubo(43);
		// 341: v_mul_f32_e32 v35, s10, v12
		if (ex) { float r0 = esc_fmul(F(s10), F(v12)); v35 = U(r0); }
		// 342: v_mac_f32_e32 v16, v26, v1
		if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 343: v_mac_f32_e32 v7, v28, v1
		if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 344: v_mac_f32_e32 v6, v17, v1
		if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 345: s_load_dwordx2 s[12:13], s[56:57], 0x180
		s12 = ubo(44);
		s13 = ubo(45);
		// 346: s_load_dword vcc_lo, s[56:57], 0x188
		s106 = ubo(46);
		// 347: v_add_f32_e32 v27, vcc_hi, v16
		if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v27 = U(r0); }
		// 348: v_add_f32_e32 v26, s9, v7
		if (ex) { float r0 = esc_fadd(F(s9), F(v7)); v26 = U(r0); }
		// 349: v_add_f32_e32 v17, s8, v6
		if (ex) { float r0 = esc_fadd(F(s8), F(v6)); v17 = U(r0); }
		// 351: v_sub_f32_sdwa v16, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v16 = U(r0); }
		// 352: s_load_dwordx4 s[20:23], s[56:57], 0x170
		s20 = ubo(47);
		s21 = ubo(48);
		s22 = ubo(49);
		// 353: v_sub_f32_e32 v36, vcc_hi, v27
		if (ex) { float r0 = esc_fsub(F(s107), F(v27)); v36 = U(r0); }
		// 354: v_sub_f32_e32 v29, s9, v26
		if (ex) { float r0 = esc_fsub(F(s9), F(v26)); v29 = U(r0); }
		// 355: v_sub_f32_e32 v28, s8, v17
		if (ex) { float r0 = esc_fsub(F(s8), F(v17)); v28 = U(r0); }
		// 356: v_rcp_f32_e32 v27, v16
		if (ex) { v27 = U((1.0 / flush(F(v16)))); }
		// 358: v_mul_f32_sdwa v26, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v26 = U(r0); }
		// 359: v_mul_f32_sdwa v17, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v17 = U(r0); }
		// 360: v_mul_f32_sdwa v16, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v16 = U(r0); }
		// 361: v_mul_f32_e32 v34, v28, v28
		if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v34 = U(r0); }
		// 362: s_load_dword s14, s[56:57], 0x1a0
		s14 = ubo(50);
		// 363: v_mac_f32_e32 v34, v29, v29
		if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 364: v_mac_f32_e32 v34, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 365: v_rsq_f32_e32 v37, v34
		if (ex) { v37 = U(inversesqrt(flush(F(v34)))); }
		// 366: v_mul_f32_e32 v34, v37, v28
		if (ex) { float r0 = esc_fmul(F(v37), F(v28)); v34 = U(r0); }
		// 367: v_mul_f32_e32 v28, v37, v29
		if (ex) { float r0 = esc_fmul(F(v37), F(v29)); v28 = U(r0); }
		// 369: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 370: v_mul_f32_e32 v29, v37, v36
		if (ex) { float r0 = esc_fmul(F(v37), F(v36)); v29 = U(r0); }
		// 371: v_mad_f32 v36, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
		// 372: v_mul_f32_e32 v4, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v4 = U(r0); }
		// 373: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 374: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 375: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 376: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 377: v_mul_f32_e32 v6, v4, v31
		if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v6 = U(r0); }
		// 378: v_mul_f32_e32 v7, v4, v30
		if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v7 = U(r0); }
		// 379: v_madak_f32 v4, v4, v12, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 380: v_mac_f32_e32 v6, v36, v35
		if (ex) { precise float r0 = F(v36) * F(v35); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 381: v_mac_f32_e32 v7, v5, v35
		if (ex) { precise float r0 = F(v5) * F(v35); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 382: v_mul_f32_e32 v35, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v35 = U(r0); }
		// 383: v_mac_f32_e32 v35, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 384: v_mac_f32_e32 v35, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 385: v_rsq_f32_e32 v35, v35
		if (ex) { v35 = U(inversesqrt(flush(F(v35)))); }
		// 386: v_mul_f32_e32 v37, s11, v35
		if (ex) { float r0 = esc_fmul(F(s11), F(v35)); v37 = U(r0); }
		// 387: v_mad_f32 v4, v4, v35, -1.0
		if (ex) { precise float r0 = F(v4) * F(v35); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 388: v_mul_f32_e32 v35, v37, v6
		if (ex) { float r0 = esc_fmul(F(v37), F(v6)); v35 = U(r0); }
		// 389: v_mul_f32_e32 v5, v37, v7
		if (ex) { float r0 = esc_fmul(F(v37), F(v7)); v5 = U(r0); }
		// 390: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 391: v_mul_f32_e32 v37, v23, v35
		if (ex) { float r0 = esc_fmul(F(v23), F(v35)); v37 = U(r0); }
		// 392: v_mul_f32_e32 v36, v21, v35
		if (ex) { float r0 = esc_fmul(F(v21), F(v35)); v36 = U(r0); }
		// 393: v_mul_f32_e32 v6, v25, v35
		if (ex) { float r0 = esc_fmul(F(v25), F(v35)); v6 = U(r0); }
		// 394: v_mad_f32 v7, v14, v5, v37
		if (ex) { precise float r0 = F(v14) * F(v5); precise float r1 = r0 + F(v37); v7 = U(r1); }
		// 395: v_mad_f32 v8, v13, v5, v36
		if (ex) { precise float r0 = F(v13) * F(v5); precise float r1 = r0 + F(v36); v8 = U(r1); }
		// 396: v_mac_f32_e32 v6, v5, v15
		if (ex) { precise float r0 = F(v5) * F(v15); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 397: v_mac_f32_e32 v7, v4, v18
		if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 398: v_mac_f32_e32 v8, v4, v19
		if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 399: v_mac_f32_e32 v6, v4, v20
		if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 400: v_mul_f32_e32 v4, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v4 = U(r0); }
		// 401: v_mul_f32_e32 v5, v7, v34
		if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v5 = U(r0); }
		// 402: v_mac_f32_e32 v4, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 403: v_mac_f32_e32 v5, v28, v8
		if (ex) { precise float r0 = F(v28) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 404: v_mad_f32 v28, v6, v6, v4
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v28 = U(r1); }
		// 405: v_mad_f32 v4, v6, v29, v5
		if (ex) { precise float r0 = F(v6) * F(v29); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 406: v_rsq_f32_e32 v5, v28
		if (ex) { v5 = U(inversesqrt(flush(F(v28)))); }
		// 407: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 408: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 409: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 410: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 411: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 412: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 413: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 414: v_mul_f32_sdwa v5, v27, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v27), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 415: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 416: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 417: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 418: v_mul_f32_e32 v4, v26, v5
		if (ex) { float r0 = esc_fmul(F(v26), F(v5)); v4 = U(r0); }
		// 419: v_mul_f32_e32 v29, v17, v5
		if (ex) { float r0 = esc_fmul(F(v17), F(v5)); v29 = U(r0); }
		// 420: v_mul_f32_e32 v5, v16, v5
		if (ex) { float r0 = esc_fmul(F(v16), F(v5)); v5 = U(r0); }
	}
	// 421: v_mul_f32_e32 v23, v23, v31
	if (ex) { float r0 = esc_fmul(F(v23), F(v31)); v23 = U(r0); }
	// 422: v_mul_f32_e32 v26, v21, v31
	if (ex) { float r0 = esc_fmul(F(v21), F(v31)); v26 = U(r0); }
	// 423: v_interp_p1_f32_e32 v17, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 424: v_mul_f32_e32 v21, v25, v31
	if (ex) { float r0 = esc_fmul(F(v25), F(v31)); v21 = U(r0); }
	// 425: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 426: v_mac_f32_e32 v23, v30, v14
	if (ex) { precise float r0 = F(v30) * F(v14); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 427: v_mac_f32_e32 v26, v30, v13
	if (ex) { precise float r0 = F(v30) * F(v13); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v17 = iattr(0, 2); // 428: v_interp_p2_f32_e32 v17, v1, attr0.z
	// 429: v_mac_f32_e32 v21, v30, v15
	if (ex) { precise float r0 = F(v30) * F(v15); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 430: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 431: v_mac_f32_e32 v23, v12, v18
	if (ex) { precise float r0 = F(v12) * F(v18); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 432: v_mac_f32_e32 v26, v12, v19
	if (ex) { precise float r0 = F(v12) * F(v19); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v16 = iattr(0, 1); // 433: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 434: v_mac_f32_e32 v21, v12, v20
	if (ex) { precise float r0 = F(v12) * F(v20); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 435: v_rcp_f32_e32 v12, v17
	if (ex) { v12 = U((1.0 / flush(F(v17)))); }
	// 436: v_mul_f32_e32 v17, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v17 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 437: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 439: v_add_f32_sdwa v1, -1.0, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s14)); v1 = U(r0); }
	// 440: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(51);
	// 441: v_mul_f32_e32 v16, v12, v16
	if (ex) { float r0 = esc_fmul(F(v12), F(v16)); v16 = U(r0); }
	// 442: v_mad_f32 v13, v26, v26, v17
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v17); v13 = U(r1); }
	// 443: v_mul_f32_e32 v0, v12, v0
	if (ex) { float r0 = esc_fmul(F(v12), F(v0)); v0 = U(r0); }
	// 444: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(52);
	s1 = ubo(53);
	// 445: v_mul_f32_e32 v12, v24, v1
	if (ex) { float r0 = esc_fmul(F(v24), F(v1)); v12 = U(r0); }
	// 446: v_mad_f32 v1, -0.5, v16, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 447: v_mac_f32_e32 v13, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 448: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 449: v_mac_f32_e32 v39, v24, v4
	if (ex) { precise float r0 = F(v24) * F(v4); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 450: v_mac_f32_e32 v40, v24, v29
	if (ex) { precise float r0 = F(v24) * F(v29); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 452: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 453: v_rsq_f32_e32 v7, v13
	if (ex) { v7 = U(inversesqrt(flush(F(v13)))); }
	// 454: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 455: v_mac_f32_e32 v41, v24, v5
	if (ex) { precise float r0 = F(v24) * F(v5); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 456: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 457: s_mov_b64 s[2:3], exec
	// 458: v_mul_f32_e32 v8, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v8 = U(r0); }
	// 459: v_mul_f32_e32 v15, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v15 = U(r0); }
	// 460: v_mul_f32_e32 v6, v7, v26
	if (ex) { float r0 = esc_fmul(F(v7), F(v26)); v6 = U(r0); }
	// 461: v_mad_f32 v2, |v7|, |v26|, |v8|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v26)); precise float r1 = r0 + abs(F(v8)); v2 = U(r1); }
	// 462: v_mac_f32_e64 v2, |v21|, |v7|
	if (ex) { precise float r0 = abs(F(v21)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 463: v_rcp_f32_e32 v13, v2
	if (ex) { v13 = U((1.0 / flush(F(v2)))); }
	// 464: v_mul_f32_e32 v7, v13, v15
	if (ex) { float r0 = esc_fmul(F(v13), F(v15)); v7 = U(r0); }
	// 465: v_mul_f32_e32 v8, v13, v8
	if (ex) { float r0 = esc_fmul(F(v13), F(v8)); v8 = U(r0); }
	// 466: v_mul_f32_e32 v13, v13, v6
	if (ex) { float r0 = esc_fmul(F(v13), F(v6)); v13 = U(r0); }
	// 467: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 468: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 470: v_cmp_le_f32_e32 vcc, 0, v8
	// 471: v_add_f32_sdwa v6, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v6 = U(r0); }
	// 472: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 473: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 474: v_cmp_le_f32_e32 vcc, 0, v13
	// 475: v_cndmask_b32_sdwa v13, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v7))) : v7); }
	ex = m2; // 476: s_mov_b64 exec, s[2:3]
	// 477: s_load_dword vcc_lo, s[56:57], 0x24
	s106 = ubo(54);
	// 478: v_max_f32_sdwa v8, 0, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v22)), 0.0, 1.0); v8 = U(cl); }
	// 479: v_fma_f32 v15, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 480: v_log_f32_sdwa v16, |v33| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v33))))); }
	// 481: v_log_f32_sdwa v13, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v43))))); }
	// 482: v_add_f32_sdwa v7, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v7 = U(r0); }
	// 483: v_mad_f32 v14, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 484: v_mad_f32 v15, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 485: v_mul_f32_e32 v17, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v17 = U(r0); }
	// 487: v_max_f32_sdwa v8, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v8 = U(cl); }
	// 488: v_fma_f32 v6, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 489: v_cvt_u32_f32_e32 v16, v14
	if (ex) { v16 = cvt_u32(F(v14)); }
	// 490: v_cvt_u32_f32_e32 v21, v15
	if (ex) { v21 = cvt_u32(F(v15)); }
	// 491: v_exp_f32_e32 v14, v17
	if (ex) { v14 = U(exp2(flush(F(v17)))); }
	// 492: v_fma_f32 v12, 0x437f0000, v12, 0x437f0000
	if (ex) { float r0 = fma(F(0x437f0000u), F(v12), F(0x437f0000u)); v12 = U(r0); }
	// 493: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 494: v_log_f32_sdwa v15, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v42))))); }
	// 495: v_add_f32_sdwa v7, v7, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v20))); v7 = U(r0); }
	// 496: v_lshl_or_b32 v16, v16, 4, 0x8001
	if (ex) { v16 = ((v16 << (0x00000004u & 31u)) | 0x00008001u); }
	// 497: v_mad_f32 v17, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 498: v_and_b32_e32 v8, 0xfff, v21
	if (ex) { v8 = (0x00000fffu & v21); }
	// 499: v_mad_f32 v11, 0x457ff000, v6, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 500: v_mul_f32_e32 v6, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v6 = U(r0); }
	// 501: v_cvt_pk_u8_f32 v12, v12, 3, 0
	if (ex) { v12 = cvt_pk_u8(F(v12), 0x00000003u, 0x00000000u); }
	// 502: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 503: v_mul_f32_e32 v14, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v14 = U(r0); }
	// 504: v_rcp_f32_e32 v7, v7
	if (ex) { v7 = U((1.0 / flush(F(v7)))); }
	// 505: v_and_b32_e32 v15, 0xff0080f1, v16
	if (ex) { v15 = (0xff0080f1u & v16); }
	// 506: v_cvt_u32_f32_e32 v16, v17
	if (ex) { v16 = cvt_u32(F(v17)); }
	// 507: v_max_f32_sdwa v17, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v17 = U(cl); }
	// 508: v_lshlrev_b32_e32 v8, 12, v8
	if (ex) { v8 = (v8 << (0x0000000cu & 31u)); }
	// 509: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 510: v_max_f32_sdwa v10, 0, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v38)), 0.0, 1.0); v10 = U(cl); }
	// 511: v_cvt_pk_u8_f32 v6, v6, 2, v12
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000002u, v12); }
	// 512: v_mul_f32_e32 v12, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v12 = U(r0); }
	// 513: v_exp_f32_e32 v13, v14
	if (ex) { v13 = U(exp2(flush(F(v14)))); }
	// 514: v_mul_f32_e32 v9, v7, v20
	if (ex) { float r0 = esc_fmul(F(v7), F(v20)); v9 = U(r0); }
	// 515: v_lshl_or_b32 v14, v16, 20, v15
	if (ex) { v14 = ((v16 << (0x00000014u & 31u)) | v15); }
	// 516: v_mul_f32_e32 v15, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v15 = U(r0); }
	// 517: v_and_or_b32 v8, 0xfff, v11, v8
	if (ex) { v8 = ((0x00000fffu & v11) | v8); }
	// 518: v_mul_f32_e32 v11, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v11 = U(r0); }
	// 519: v_cvt_pk_u8_f32 v12, v12, 1, v6
	if (ex) { v12 = cvt_pk_u8(F(v12), 0x00000001u, v6); }
	// 520: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	// 521: v_mul_f32_e32 v10, v7, v18
	if (ex) { float r0 = esc_fmul(F(v7), F(v18)); v10 = U(r0); }
	// 522: v_cvt_pk_u8_f32 v6, v15, 3, v14
	if (ex) { v6 = cvt_pk_u8(F(v15), 0x00000003u, v14); }
	// 523: v_cvt_pk_u8_f32 v8, v11, 3, v8
	if (ex) { v8 = cvt_pk_u8(F(v11), 0x00000003u, v8); }
	// 524: v_mul_f32_e32 v11, v7, v19
	if (ex) { float r0 = esc_fmul(F(v7), F(v19)); v11 = U(r0); }
	// 525: v_cvt_pk_u8_f32 v7, v13, 0, v12
	if (ex) { v7 = cvt_pk_u8(F(v13), 0x00000000u, v12); }
	// 526: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 527: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 529: v_cmp_le_f32_e32 vcc, 0, v10
	// 530: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 531: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 532: v_cmp_le_f32_e32 vcc, 0, v11
	// 533: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 534: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 535: s_mov_b64 exec, s[2:3]
	// 536: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 537: v_mul_f32_e32 v4, 0x3a83126f, v40
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v40)); v4 = U(r0); }
	// 538: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 539: v_mul_f32_e32 v3, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v3 = U(r0); }
	// 540: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 541: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 542: v_mul_f32_e32 v5, 0x3a83126f, v39
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v39)); v5 = U(r0); }
	// 543: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 544: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 545: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 546: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 547: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 548: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 549: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 550: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 551: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 552: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 553: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 554: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 555: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 556: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v8, 0u, 0u, 0u); // 557: exp mrt1 v8, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 558: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 559: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 560: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 561: exp mrt5 v1, v1, v2, v2 done compr
}
