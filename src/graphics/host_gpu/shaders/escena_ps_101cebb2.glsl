// GENERADO por tools/rn/escena/gen.py desde 101cebb271aafb5a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 5: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 9: s_load_dwordx2 s[72:73], s[64:65], 0x124
	s72 = ubo(0);
	s73 = ubo(1);
	// 10: s_load_dwordx2 s[70:71], s[64:65], 0xe8
	s70 = ubo(2);
	s71 = ubo(3);
	// 13: s_load_dword s81, s[64:65], 0x98
	s81 = ubo(4);
	// 15: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(5);
	// 16: s_load_dwordx2 s[74:75], s[64:65], 0x1c0
	s74 = ubo(6);
	s75 = ubo(7);
	// 18: s_load_dword s78, s[64:65], 0x3c
	s78 = ubo(8);
	// 19: s_load_dword s79, s[64:65], 0x150
	s79 = ubo(9);
	// 20: s_load_dwordx4 s[0:3], s[64:65], 0x50
	s0 = ubo(10);
	s1 = ubo(11);
	s2 = ubo(12);
	s3 = ubo(13);
	// 21: s_load_dword s80, s[64:65], 0x64
	s80 = ubo(14);
	m66 = ex; // 22: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 23: s_wqm_b64 exec, exec
	// 25: s_load_dwordx2 s[76:77], s[68:69], 0x6b4
	s76 = ubo(15);
	s77 = ubo(16);
	if (ex) v28 = imov(1, 2, 2); // 26: v_interp_mov_f32_e32 v28, p0, attr1.z
	if (ex) v30 = imov(1, 2, 0); // 27: v_interp_mov_f32_e32 v30, p10, attr1.z
	if (ex) v6 = imov(1, 3, 2); // 28: v_interp_mov_f32_e32 v6, p0, attr1.w
	if (ex) v10 = imov(1, 3, 0); // 29: v_interp_mov_f32_e32 v10, p10, attr1.w
	if (ex) v29 = imov(1, 2, 1); // 30: v_interp_mov_f32_e32 v29, p20, attr1.z
	if (ex) v11 = imov(1, 3, 1); // 31: v_interp_mov_f32_e32 v11, p20, attr1.w
	// 32: v_fma_mix_f32 v8, 1.0, v30, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v28 >> 16u)))); v8 = U(r0); }
	if (ex) v7 = imov(3, 3, 0); // 33: v_interp_mov_f32_e32 v7, p10, attr3.w
	// 34: v_fma_mix_f32 v9, 1.0, v10, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v6))); v9 = U(r0); }
	// 35: v_fma_mix_f32 v5, 1.0, v29, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v28 >> 16u)))); v5 = U(r0); }
	if (ex) v20 = imov(3, 2, 0); // 36: v_interp_mov_f32_e32 v20, p10, attr3.z
	// 37: v_fma_mix_f32 v13, v0, v8, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v28 >> 16u))); v13 = U(r0); }
	// 38: v_fma_mix_f32 v8, 1.0, v11, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v6))); v8 = U(r0); }
	// 39: v_fma_mix_f32 v14, v0, v9, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v6)); v14 = U(r0); }
	if (ex) v4 = imov(3, 2, 1); // 40: v_interp_mov_f32_e32 v4, p20, attr3.z
	// 41: v_max_f32_sdwa v16, vcc_hi, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = U(fmax_e(F(s107), F(s70))); }
	// 42: v_mac_f32_e32 v13, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v5 = imov(3, 3, 2); // 43: v_interp_mov_f32_e32 v5, p0, attr3.w
	// 44: v_mac_f32_e32 v14, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v15 = imov(3, 1, 0); // 45: v_interp_mov_f32_e32 v15, p10, attr3.y
	if (ex) v23 = imov(3, 0, 1); // 46: v_interp_mov_f32_e32 v23, p20, attr3.x
	// 47: v_rcp_f32_e32 v26, vcc_lo
	if (ex) { v26 = U((1.0 / flush(F(s106)))); }
	// 48: v_fma_mix_f32 v17, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v17 = U(r0); }
	// 49: image_sample v[7:9], v[13:14], s[4:11], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 50: image_sample v21, v[13:14], s[44:51], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v21 = U(r[0]); } }
	// 51: s_load_dword vcc_lo, s[64:65], 0x118
	s106 = ubo(17);
	// 52: v_fma_mix_f32 v12, 1.0, v11, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v6 >> 16u)))); v12 = U(r0); }
	// 53: v_fma_mix_f32 v11, 1.0, v10, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v6 >> 16u)))); v11 = U(r0); }
	if (ex) v10 = imov(3, 0, 0); // 54: v_interp_mov_f32_e32 v10, p10, attr3.x
	// 56: v_rcp_f32_e32 v27, vcc_lo
	if (ex) { v27 = U((1.0 / flush(F(s106)))); }
	// 57: s_load_dword vcc_lo, s[64:65], 0x88
	s106 = ubo(18);
	m6 = ex && (F(s76) >= F(0x00000000u)); // 58: v_cmp_ge_f32_sdwa s[6:7], s76, 0 src0_sel:DWORD src1_sel:DWORD
	// 59: v_fma_mix_f32 v18, v0, v11, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v6 >> 16u))); v18 = U(r0); }
	if (ex) v6 = imov(3, 2, 2); // 60: v_interp_mov_f32_e32 v6, p0, attr3.z
	// 61: v_fma_mix_f32 v11, v0, v17, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v5)); v11 = U(r0); }
	// 63: v_rcp_f32_e32 v25, vcc_lo
	if (ex) { v25 = U((1.0 / flush(F(s106)))); }
	// 64: s_load_dword vcc_lo, s[64:65], 0x1ac
	s106 = ubo(19);
	// 65: v_mad_f32 v17, v1, v12, v18
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v18); v17 = U(r1); }
	// 66: v_fma_mix_f32 v19, 1.0, v20, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v6 >> 16u)))); v19 = U(r0); }
	// 67: v_fma_mix_f32 v18, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v18 = U(r0); }
	// 68: v_fma_mix_f32 v4, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v4 = U(r0); }
	// 70: v_rcp_f32_e32 v43, vcc_lo
	if (ex) { v43 = U((1.0 / flush(F(s106)))); }
	// 71: v_rcp_f32_e32 v12, v16
	if (ex) { v12 = U((1.0 / flush(F(v16)))); }
	// 72: v_fma_mix_f32 v19, v0, v19, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v6 >> 16u))); v19 = U(r0); }
	// 73: v_fma_mix_f32 v16, 1.0, v20, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v6))); v16 = U(r0); }
	// 74: v_max_f32_sdwa v20, vcc_hi, s72 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = U(fmax_e(F(s107), F(s72))); }
	// 75: v_mul_f32_sdwa v43, s74, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s74), F(v43)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	m106 = ex && !(F(s79) <= F(s78)); // 76: v_cmp_nle_f32_sdwa vcc, s79, s78 src0_sel:DWORD src1_sel:DWORD
	// 77: v_mad_f32 v33, v1, v18, v19
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v19); v33 = U(r1); }
	// 78: v_fma_mix_f32 v22, v0, v16, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v6)); v22 = U(r0); }
	if (ex) v16 = imov(3, 0, 2); // 79: v_interp_mov_f32_e32 v16, p0, attr3.x
	// 80: v_rcp_f32_e32 v24, v20
	if (ex) { v24 = U((1.0 / flush(F(v20)))); }
	if (ex) v20 = imov(3, 3, 1); // 81: v_interp_mov_f32_e32 v20, p20, attr3.w
	m4 = ex && (F(s77) >= F(0x00000000u)); // 82: v_cmp_ge_f32_sdwa s[4:5], s77, 0 src0_sel:DWORD src1_sel:DWORD
	// 83: v_mad_f32 v18, v1, v4, v22
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v22); v18 = U(r1); }
	// 84: v_fma_mix_f32 v22, 1.0, v10, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v16))); v22 = U(r0); }
	// 85: v_fma_mix_f32 v35, 1.0, v23, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v16 >> 16u)))); v35 = U(r0); }
	// 86: v_fma_mix_f32 v20, 1.0, v20, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v5))); v20 = U(r0); }
	// 87: image_sample v[4:6], v[13:14], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 88: v_sub_f32_sdwa v32, s1, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s1), F(s3)); v32 = U(r0); }
	// 89: v_fma_mix_f32 v19, v0, v22, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v16)); v19 = U(r0); }
	if (ex) v22 = imov(3, 1, 2); // 90: v_interp_mov_f32_e32 v22, p0, attr3.y
	// 91: v_mad_f32 v34, v1, v20, v11
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v11); v34 = U(r1); }
	// 92: v_fma_mix_f32 v20, 1.0, v10, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v16 >> 16u)))); v20 = U(r0); }
	// 93: v_sub_f32_sdwa v37, s0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s0), F(s2)); v37 = U(r0); }
	// 94: v_mov_b32_e32 v31, 0x3f4ccccd
	if (ex) { v31 = 0x3f4ccccdu; }
	// 95: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 96: image_sample v[10:11], v[33:34], s[12:19], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v33), F(v34))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 97: v_fma_mix_f32 v33, 1.0, v15, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v22))); v33 = U(r0); }
	// 98: v_fma_mix_f32 v20, v0, v20, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v16 >> 16u))); v20 = U(r0); }
	// 99: v_fma_mix_f32 v34, 1.0, v23, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v16))); v34 = U(r0); }
	if (ex) v16 = imov(3, 1, 1); // 100: v_interp_mov_f32_e32 v16, p20, attr3.y
	// 101: v_fma_mix_f32 v23, 1.0, v15, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v22 >> 16u)))); v23 = U(r0); }
	// 102: v_mov_b32_e32 v48, 1.0
	if (ex) { v48 = 0x3f800000u; }
	// 103: v_mac_f32_e32 v20, v35, v1
	if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 104: v_mac_f32_e32 v19, v34, v1
	if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 105: v_fma_mix_f32 v15, 1.0, v16, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v22 >> 16u)))); v15 = U(r0); }
	// 106: v_fma_mix_f32 v16, 1.0, v16, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v22))); v16 = U(r0); }
	// 108: v_mad_f32 v9, 2.0, s71, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 109: v_mad_f32 v8, 2.0, s73, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s73); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 110: v_mad_f32 v7, 2.0, s81, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s81); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 111: v_fma_mix_f32 v35, v0, v23, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v22 >> 16u))); v35 = U(r0); }
	// 112: v_fma_mix_f32 v23, v0, v33, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v22)); v23 = U(r0); }
	// 113: v_add_f32_e32 v9, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v9 = U(r0); }
	// 114: v_add_f32_e32 v38, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v38 = U(r0); }
	// 115: v_add_f32_e32 v39, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v39 = U(r0); }
	if (ex) v33 = imov(2, 0, 2); // 116: v_interp_mov_f32_e32 v33, p0, attr2.x
	// 117: v_mac_f32_e32 v23, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 118: v_mul_f32_e32 v42, v19, v18
	if (ex) { float r0 = esc_fmul(F(v19), F(v18)); v42 = U(r0); }
	// 119: v_mul_f32_sdwa v40, v27, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v27), F(v38)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 120: v_mul_f32_sdwa v38, v26, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v26), F(v9)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 121: image_sample v[7:9], v[13:14], s[36:43], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 122: v_mad_f32 v22, v1, v15, v35
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v35); v22 = U(r1); }
	// 123: image_sample v[15:16], v[13:14], s[28:35], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); } }
	// 124: v_mul_f32_e32 v35, v20, v23
	if (ex) { float r0 = esc_fmul(F(v20), F(v23)); v35 = U(r0); }
	// 125: v_add_f32_e32 v34, s72, v40
	if (ex) { float r0 = esc_fadd(F(s72), F(v40)); v34 = U(r0); }
	// 126: v_add_f32_e32 v40, s70, v38
	if (ex) { float r0 = esc_fadd(F(s70), F(v38)); v40 = U(r0); }
	// 127: v_cvt_f32_i32_e32 v33, v33
	if (ex) { v33 = U(float(int(v33))); }
	// 128: v_mul_f32_sdwa v38, v25, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v25), F(v39)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 129: v_mac_f32_e64 v35, -v17, v18
	if (ex) { precise float r0 = (-F(v17)) * F(v18); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 130: v_add_f32_sdwa v34, -1.0, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v34)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 131: v_add_f32_sdwa v40, -1.0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v40)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 132: v_mac_f32_e64 v42, -v20, v22
	if (ex) { precise float r0 = (-F(v20)) * F(v22); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 133: v_mul_f32_e32 v41, v17, v22
	if (ex) { float r0 = esc_fmul(F(v17), F(v22)); v41 = U(r0); }
	// 134: v_mul_f32_e32 v27, v33, v35
	if (ex) { float r0 = esc_fmul(F(v33), F(v35)); v27 = U(r0); }
	// 135: v_mul_f32_e32 v35, s75, v43
	if (ex) { float r0 = esc_fmul(F(s75), F(v43)); v35 = U(r0); }
	// 137: v_mul_f32_e32 v21, s80, v21
	if (ex) { float r0 = esc_fmul(F(s80), F(v21)); v21 = U(r0); }
	// 138: v_mul_f32_e32 v25, v33, v42
	if (ex) { float r0 = esc_fmul(F(v33), F(v42)); v25 = U(r0); }
	// 139: v_mac_f32_e64 v41, -v19, v23
	if (ex) { precise float r0 = (-F(v19)) * F(v23); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 140: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 141: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 142: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	m82 = ex; // 143: s_mov_b64 s[82:83], exec
	// 145: v_mad_f32 v50, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	// 146: v_mad_f32 v51, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 147: v_mul_f32_e32 v5, v24, v34
	if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v5 = U(r0); }
	// 148: v_mul_f32_e32 v26, v33, v41
	if (ex) { float r0 = esc_fmul(F(v33), F(v41)); v26 = U(r0); }
	// 149: v_mul_f32_e32 v33, v12, v40
	if (ex) { float r0 = esc_fmul(F(v12), F(v40)); v33 = U(r0); }
	// 150: v_mul_f32_e32 v39, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v39 = U(r0); }
	// 151: v_cndmask_b32_sdwa v34, 0, s79, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s79 : 0x00000000u); }
	m106 = ex && !(F(v35) <= F(s78)); // 152: v_cmp_nle_f32_sdwa vcc, v35, s78 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v5) <= F(s78)); // 153: v_cmp_nle_f32_sdwa s[0:1], v5, s78 src0_sel:DWORD src1_sel:DWORD
	// 155: v_cndmask_b32_e64 v11, v11, s76, s[6:7]
	if (ex) { v11 = (m6 ? s76 : v11); }
	// 156: v_mac_f32_e32 v39, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 157: v_cndmask_b32_e64 v40, v10, s77, s[4:5]
	if (ex) { v40 = (m4 ? s77 : v10); }
	// 158: v_cndmask_b32_e32 v24, 0, v35, vcc
	if (ex) { v24 = (m106 ? v35 : 0x00000000u); }
	m106 = ex && !(F(v33) <= F(s78)); // 159: v_cmp_nle_f32_sdwa vcc, v33, s78 src0_sel:DWORD src1_sel:DWORD
	// 160: v_mul_f32_e32 v11, v11, v38
	if (ex) { float r0 = esc_fmul(F(v11), F(v38)); v11 = U(r0); }
	// 161: v_sub_f32_e32 v42, 1.0, v39
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v39)); v42 = U(r0); }
	// 162: v_cndmask_b32_e64 v4, 0, v5, s[0:1]
	if (ex) { v4 = (m0 ? v5 : 0x00000000u); }
	m0 = ex && !(F(v40) <= F(s78)); // 163: v_cmp_nle_f32_sdwa s[0:1], v40, s78 src0_sel:DWORD src1_sel:DWORD
	// 164: v_cndmask_b32_e32 v38, 0, v33, vcc
	if (ex) { v38 = (m106 ? v33 : 0x00000000u); }
	m106 = ex && !(F(v11) <= F(s78)); // 165: v_cmp_nle_f32_sdwa vcc, v11, s78 src0_sel:DWORD src1_sel:DWORD
	// 166: v_max_f32_e32 v45, 0, v42
	if (ex) { v45 = U(fmax_e(F(0x00000000u), F(v42))); }
	// 167: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 168: v_cndmask_b32_e64 v39, 0, v40, s[0:1]
	if (ex) { v39 = (m0 ? v40 : 0x00000000u); }
	// 169: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 170: v_cndmask_b32_e32 v42, 0, v11, vcc
	if (ex) { v42 = (m106 ? v11 : 0x00000000u); }
	// 171: v_sqrt_f32_e32 v45, v45
	if (ex) { v45 = U(sqrt(flush(F(v45)))); }
	// 173: v_mad_f32 v32, v15, v32, s3
	if (ex) { precise float r0 = F(v15) * F(v32); precise float r1 = r0 + F(s3); v32 = U(r1); }
	// 174: v_mad_f32 v49, v16, v37, s2
	if (ex) { precise float r0 = F(v16) * F(v37); precise float r1 = r0 + F(s2); v49 = U(r1); }
	ex = ex && (F(s78) < F(v11)); // 175: v_cmpx_lt_f32_e32 s78, v11
	// 177: s_load_dwordx4 s[8:11], s[64:65], 0x70
	s8 = ubo(20);
	s9 = ubo(21);
	s10 = ubo(22);
	// 178: s_load_dword vcc_lo, s[64:65], 0x8c
	s106 = ubo(23);
	// 181: image_sample v[10:12], v[13:14], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 182: v_mov_b32_e32 v31, vcc_lo
	if (ex) { v31 = s106; }
	// 183: v_mov_b32_e32 v46, s8
	if (ex) { v46 = s8; }
	// 184: v_mov_b32_e32 v47, s9
	if (ex) { v47 = s9; }
	// 185: v_mov_b32_e32 v44, s10
	if (ex) { v44 = s10; }
	// 187: v_mad_f32 v36, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 188: v_mad_f32 v10, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v10 = U(r1); }
	// 189: v_mul_f32_e32 v11, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v11 = U(r0); }
	// 190: v_mac_f32_e32 v11, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 191: v_sub_f32_e32 v11, 1.0, v11
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v11)); v11 = U(r0); }
	// 192: v_max_f32_e32 v11, 0, v11
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v11))); }
	// 193: v_sqrt_f32_e32 v48, v11
	if (ex) { v48 = U(sqrt(flush(F(v11)))); }
	ex = m82; // 194: s_mov_b64 exec, s[82:83]
	// 195: v_sub_f32_e32 v11, v36, v50
	if (ex) { float r0 = esc_fsub(F(v36), F(v50)); v11 = U(r0); }
	// 196: v_sub_f32_e32 v16, v10, v51
	if (ex) { float r0 = esc_fsub(F(v10), F(v51)); v16 = U(r0); }
	// 197: v_sub_f32_e32 v48, v48, v45
	if (ex) { float r0 = esc_fsub(F(v48), F(v45)); v48 = U(r0); }
	// 198: v_sub_f32_e32 v31, v31, v32
	if (ex) { float r0 = esc_fsub(F(v31), F(v32)); v31 = U(r0); }
	// 199: v_sub_f32_e32 v37, v46, v7
	if (ex) { float r0 = esc_fsub(F(v46), F(v7)); v37 = U(r0); }
	// 200: v_mac_f32_e32 v50, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 201: v_mac_f32_e32 v51, v16, v42
	if (ex) { precise float r0 = F(v16) * F(v42); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 202: v_mac_f32_e32 v45, v48, v42
	if (ex) { precise float r0 = F(v48) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 203: v_sub_f32_e32 v10, v47, v8
	if (ex) { float r0 = esc_fsub(F(v47), F(v8)); v10 = U(r0); }
	// 204: v_sub_f32_e32 v41, v44, v9
	if (ex) { float r0 = esc_fsub(F(v44), F(v9)); v41 = U(r0); }
	// 205: v_mul_f32_e32 v11, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v11 = U(r0); }
	// 206: v_sub_f32_e32 v12, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v12 = U(r0); }
	// 207: v_mac_f32_e32 v7, v37, v42
	if (ex) { precise float r0 = F(v37) * F(v42); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 208: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 209: v_mad_f32 v44, v42, v41, v9
	if (ex) { precise float r0 = F(v42) * F(v41); precise float r1 = r0 + F(v9); v44 = U(r1); }
	// 210: v_mac_f32_e32 v11, v51, v51
	if (ex) { precise float r0 = F(v51) * F(v51); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 211: v_mad_f32 v9, v42, v12, v6
	if (ex) { precise float r0 = F(v42) * F(v12); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 212: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 213: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 214: v_mac_f32_e32 v8, v10, v42
	if (ex) { precise float r0 = F(v10) * F(v42); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 215: v_mac_f32_e32 v11, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 216: v_mad_f32 v10, v42, v31, v32
	if (ex) { precise float r0 = F(v42) * F(v31); precise float r1 = r0 + F(v32); v10 = U(r1); }
	// 217: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 218: v_rsq_f32_e32 v31, v11
	if (ex) { v31 = U(inversesqrt(flush(F(v11)))); }
	// 219: v_mul_f32_e32 v32, v31, v50
	if (ex) { float r0 = esc_fmul(F(v31), F(v50)); v32 = U(r0); }
	// 220: v_mul_f32_e32 v16, v31, v45
	if (ex) { float r0 = esc_fmul(F(v31), F(v45)); v16 = U(r0); }
	// 221: v_mul_f32_e32 v31, v31, v51
	if (ex) { float r0 = esc_fmul(F(v31), F(v51)); v31 = U(r0); }
	ex = ex && (F(s78) < F(v40)); // 222: v_cmpx_lt_f32_e32 s78, v40
	// 224: s_load_dwordx2 vcc, s[64:65], 0xb0
	s106 = ubo(24);
	s107 = ubo(25);
	// 226: v_mad_f32 v12, vcc_hi, v10, -v10
	if (ex) { precise float r0 = F(s107) * F(v10); precise float r1 = r0 + (-F(v10)); v12 = U(r1); }
	// 227: v_mad_f32 v37, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v37 = U(r1); }
	// 228: v_mad_f32 v36, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v36 = U(r1); }
	// 229: v_mad_f32 v11, vcc_lo, v44, -v44
	if (ex) { precise float r0 = F(s106) * F(v44); precise float r1 = r0 + (-F(v44)); v11 = U(r1); }
	// 230: v_mad_f32 v12, v40, v12, v10
	if (ex) { precise float r0 = F(v40) * F(v12); precise float r1 = r0 + F(v10); v12 = U(r1); }
	// 231: v_mad_f32 v37, v40, v37, v7
	if (ex) { precise float r0 = F(v40) * F(v37); precise float r1 = r0 + F(v7); v37 = U(r1); }
	// 232: v_mad_f32 v41, v40, v36, v8
	if (ex) { precise float r0 = F(v40) * F(v36); precise float r1 = r0 + F(v8); v41 = U(r1); }
	// 233: v_mad_f32 v42, v40, v11, v44
	if (ex) { precise float r0 = F(v40) * F(v11); precise float r1 = r0 + F(v44); v42 = U(r1); }
	ex = m82; // 234: s_mov_b64 exec, s[82:83]
	// 235: v_sub_f32_e32 v36, v37, v7
	if (ex) { float r0 = esc_fsub(F(v37), F(v7)); v36 = U(r0); }
	// 236: v_sub_f32_e32 v37, v41, v8
	if (ex) { float r0 = esc_fsub(F(v41), F(v8)); v37 = U(r0); }
	// 237: v_sub_f32_e32 v40, v42, v44
	if (ex) { float r0 = esc_fsub(F(v42), F(v44)); v40 = U(r0); }
	// 238: v_sub_f32_e32 v12, v12, v10
	if (ex) { float r0 = esc_fsub(F(v12), F(v10)); v12 = U(r0); }
	// 239: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 240: v_mac_f32_e32 v7, v36, v39
	if (ex) { precise float r0 = F(v36) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 241: v_mad_f32 v43, v39, v37, v8
	if (ex) { precise float r0 = F(v39) * F(v37); precise float r1 = r0 + F(v8); v43 = U(r1); }
	// 242: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 243: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 244: v_mac_f32_e32 v44, v40, v39
	if (ex) { precise float r0 = F(v40) * F(v39); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 245: v_mac_f32_e32 v10, v12, v39
	if (ex) { precise float r0 = F(v12) * F(v39); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 246: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	ex = ex && (F(s78) < F(v33)); // 247: v_cmpx_lt_f32_e32 s78, v33
	// 249: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(26);
	// 250: s_load_dwordx4 s[0:3], s[64:65], 0xc0
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	// 252: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 253: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 254: v_mov_b32_e32 v37, s1
	if (ex) { v37 = s1; }
	// 255: v_mov_b32_e32 v36, s2
	if (ex) { v36 = s2; }
	ex = m82; // 256: s_mov_b64 exec, s[82:83]
	m106 = m82; // 257: s_mov_b64 vcc, s[82:83]
	// 258: v_sub_f32_e32 v12, v12, v7
	if (ex) { float r0 = esc_fsub(F(v12), F(v7)); v12 = U(r0); }
	// 259: v_sub_f32_e32 v33, v37, v43
	if (ex) { float r0 = esc_fsub(F(v37), F(v43)); v33 = U(r0); }
	// 260: v_sub_f32_e32 v36, v36, v44
	if (ex) { float r0 = esc_fsub(F(v36), F(v44)); v36 = U(r0); }
	// 261: v_sub_f32_e32 v37, v11, v10
	if (ex) { float r0 = esc_fsub(F(v11), F(v10)); v37 = U(r0); }
	// 262: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 263: v_mad_f32 v39, v38, v12, v7
	if (ex) { precise float r0 = F(v38) * F(v12); precise float r1 = r0 + F(v7); v39 = U(r1); }
	// 264: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 265: v_mac_f32_e32 v43, v33, v38
	if (ex) { precise float r0 = F(v33) * F(v38); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 266: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 267: v_mac_f32_e32 v44, v36, v38
	if (ex) { precise float r0 = F(v36) * F(v38); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 268: v_mac_f32_e32 v10, v37, v38
	if (ex) { precise float r0 = F(v37) * F(v38); precise float r1 = r0 + F(v10); v10 = U(r1); }
	ex = ex && (F(s78) < F(v5)); // 269: v_cmpx_lt_f32_e32 s78, v5
	// 271: s_load_dwordx4 s[0:3], s[64:65], 0x100
	s0 = ubo(30);
	s1 = ubo(31);
	s2 = ubo(32);
	// 273: v_mov_b32_e32 v11, s0
	if (ex) { v11 = s0; }
	// 274: v_mov_b32_e32 v33, s1
	if (ex) { v33 = s1; }
	// 275: v_mov_b32_e32 v12, s2
	if (ex) { v12 = s2; }
	ex = m106; // 276: s_mov_b64 exec, vcc
	// 277: s_load_dword s17, s[68:69], 0x300
	s17 = ubo(33);
	// 278: v_sub_f32_e32 v11, v11, v39
	if (ex) { float r0 = esc_fsub(F(v11), F(v39)); v11 = U(r0); }
	// 279: v_sub_f32_e32 v33, v33, v43
	if (ex) { float r0 = esc_fsub(F(v33), F(v43)); v33 = U(r0); }
	// 280: v_sub_f32_e32 v36, v12, v44
	if (ex) { float r0 = esc_fsub(F(v12), F(v44)); v36 = U(r0); }
	// 281: v_sub_f32_e32 v5, 0x3f4ccccd, v10
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v10)); v5 = U(r0); }
	m106 = ex && (F(s79) > F(s78)); // 282: v_cmp_gt_f32_sdwa vcc, s79, s78 src0_sel:DWORD src1_sel:DWORD
	// 283: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 284: v_mac_f32_e32 v39, v11, v4
	if (ex) { precise float r0 = F(v11) * F(v4); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 285: v_mac_f32_e32 v43, v33, v4
	if (ex) { precise float r0 = F(v33) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 286: v_mac_f32_e32 v44, v36, v4
	if (ex) { precise float r0 = F(v36) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 287: v_mac_f32_e32 v10, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 288: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 289: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 290: s_load_dword s16, s[68:69], 0x970
	s16 = ubo(34);
	bool c290 = m106; // 291: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c290) {
		// 292: s_load_dwordx2 vcc, s[64:65], 0x148
		s106 = ubo(35);
		s107 = ubo(36);
		// 294: s_load_dword s18, s[64:65], 0x140
		s18 = ubo(37);
		// 296: v_mad_f32 v7, s17, vcc_lo, v13
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v13); v7 = U(r1); }
		// 297: v_mad_f32 v8, s17, vcc_hi, v14
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v14); v8 = U(r1); }
		// 298: image_sample v[4:6], v[13:14], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 299: v_mul_f32_sdwa v36, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v36 = U(r0); }
		// 300: image_sample v7, v[7:8], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 302: v_mul_f32_e32 v8, v36, v4
		if (ex) { float r0 = esc_fmul(F(v36), F(v4)); v8 = U(r0); }
		// 304: v_mul_f32_e32 v4, v36, v7
		if (ex) { float r0 = esc_fmul(F(v36), F(v7)); v4 = U(r0); }
		// 305: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 306: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 307: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	m106 = ex && (F(s78) < F(v35)); // 308: v_cmp_lt_f32_e32 vcc, s78, v35
	// 309: v_mul_f32_e32 v40, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v40 = U(r0); }
	// 310: v_mul_f32_e32 v41, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v41 = U(r0); }
	// 311: v_mul_f32_e32 v42, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v42 = U(r0); }
	// 312: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 313: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 314: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	s14 = 0x3f800000u; // 315: s_mov_b32 s14, 1.0
	bool c315 = subgroupAny(m106); // 316: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c315) {
		// 317: v_fma_mix_f32 v35, 1.0, v30, -v28 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v28))); v35 = U(r0); }
		// 318: s_load_dwordx2 vcc, s[64:65], 0x1b0
		s106 = ubo(38);
		s107 = ubo(39);
		if (ex) v34 = imov(1, 1, 2); // 320: v_interp_mov_f32_e32 v34, p0, attr1.y
		// 322: v_mad_f32 v4, s17, vcc_lo, v13
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 323: v_mad_f32 v5, s17, vcc_hi, v14
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v14); v5 = U(r1); }
		if (ex) v13 = imov(1, 1, 1); // 324: v_interp_mov_f32_e32 v13, p20, attr1.y
		if (ex) v14 = imov(1, 1, 0); // 325: v_interp_mov_f32_e32 v14, p10, attr1.y
		// 326: s_load_dword vcc_hi, s[68:69], 0x2d8
		s107 = ubo(40);
		// 327: s_load_dwordx2 s[10:11], s[64:65], 0x190
		s10 = ubo(41);
		s11 = ubo(42);
		// 328: image_sample v[4:5], v[4:5], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 329: v_fma_mix_f32 v30, 1.0, v13, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v34 >> 16u)))); v30 = U(r0); }
		// 330: v_fma_mix_f32 v37, 1.0, v14, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v34 >> 16u)))); v37 = U(r0); }
		// 331: v_fma_mix_f32 v36, 1.0, v14, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v34))); v36 = U(r0); }
		// 332: v_fma_mix_f32 v14, 1.0, v13, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v34))); v14 = U(r0); }
		// 333: v_fma_mix_f32 v13, v0, v35, v28 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v28)); v13 = U(r0); }
		// 334: v_fma_mix_f32 v28, 1.0, v29, -v28 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v28))); v28 = U(r0); }
		// 335: v_fma_mix_f32 v7, v0, v37, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v34 >> 16u))); v7 = U(r0); }
		// 336: v_fma_mix_f32 v6, v0, v36, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v34)); v6 = U(r0); }
		// 337: s_load_dwordx2 s[8:9], s[68:69], 0x2d0
		s8 = ubo(43);
		s9 = ubo(44);
		// 339: v_mul_f32_e32 v36, s10, v16
		if (ex) { float r0 = esc_fmul(F(s10), F(v16)); v36 = U(r0); }
		// 340: v_mac_f32_e32 v13, v28, v1
		if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 341: v_mac_f32_e32 v7, v30, v1
		if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 342: v_mac_f32_e32 v6, v14, v1
		if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 343: s_load_dwordx2 s[12:13], s[64:65], 0x180
		s12 = ubo(45);
		s13 = ubo(46);
		// 344: s_load_dword vcc_lo, s[64:65], 0x188
		s106 = ubo(47);
		// 345: v_add_f32_e32 v29, vcc_hi, v13
		if (ex) { float r0 = esc_fadd(F(s107), F(v13)); v29 = U(r0); }
		// 346: v_add_f32_e32 v28, s9, v7
		if (ex) { float r0 = esc_fadd(F(s9), F(v7)); v28 = U(r0); }
		// 347: v_add_f32_e32 v14, s8, v6
		if (ex) { float r0 = esc_fadd(F(s8), F(v6)); v14 = U(r0); }
		// 349: v_sub_f32_sdwa v13, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v13 = U(r0); }
		// 350: s_load_dwordx4 s[20:23], s[64:65], 0x170
		s20 = ubo(48);
		s21 = ubo(49);
		s22 = ubo(50);
		// 351: v_sub_f32_e32 v37, vcc_hi, v29
		if (ex) { float r0 = esc_fsub(F(s107), F(v29)); v37 = U(r0); }
		// 352: v_sub_f32_e32 v34, s9, v28
		if (ex) { float r0 = esc_fsub(F(s9), F(v28)); v34 = U(r0); }
		// 353: v_sub_f32_e32 v30, s8, v14
		if (ex) { float r0 = esc_fsub(F(s8), F(v14)); v30 = U(r0); }
		// 354: v_rcp_f32_e32 v29, v13
		if (ex) { v29 = U((1.0 / flush(F(v13)))); }
		// 356: v_mul_f32_sdwa v28, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v28 = U(r0); }
		// 357: v_mul_f32_sdwa v14, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v14 = U(r0); }
		// 358: v_mul_f32_sdwa v13, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v13 = U(r0); }
		// 359: v_mul_f32_e32 v35, v30, v30
		if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v35 = U(r0); }
		// 360: s_load_dword s14, s[64:65], 0x1a0
		s14 = ubo(51);
		// 361: v_mac_f32_e32 v35, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 362: v_mac_f32_e32 v35, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 363: v_rsq_f32_e32 v38, v35
		if (ex) { v38 = U(inversesqrt(flush(F(v35)))); }
		// 364: v_mul_f32_e32 v35, v38, v30
		if (ex) { float r0 = esc_fmul(F(v38), F(v30)); v35 = U(r0); }
		// 365: v_mul_f32_e32 v30, v38, v34
		if (ex) { float r0 = esc_fmul(F(v38), F(v34)); v30 = U(r0); }
		// 366: v_mul_f32_e32 v34, v38, v37
		if (ex) { float r0 = esc_fmul(F(v38), F(v37)); v34 = U(r0); }
		// 368: v_mad_f32 v37, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 369: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 370: v_mul_f32_e32 v4, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
		// 371: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 372: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 373: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 374: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 375: v_mul_f32_e32 v6, v4, v32
		if (ex) { float r0 = esc_fmul(F(v4), F(v32)); v6 = U(r0); }
		// 376: v_mul_f32_e32 v7, v4, v31
		if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v7 = U(r0); }
		// 377: v_madak_f32 v4, v4, v16, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 378: v_mac_f32_e32 v6, v37, v36
		if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 379: v_mac_f32_e32 v7, v5, v36
		if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 380: v_mul_f32_e32 v36, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v36 = U(r0); }
		// 381: v_mac_f32_e32 v36, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 382: v_mac_f32_e32 v36, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 383: v_rsq_f32_e32 v36, v36
		if (ex) { v36 = U(inversesqrt(flush(F(v36)))); }
		// 384: v_mul_f32_e32 v38, s11, v36
		if (ex) { float r0 = esc_fmul(F(s11), F(v36)); v38 = U(r0); }
		// 385: v_mad_f32 v4, v4, v36, -1.0
		if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 386: v_mul_f32_e32 v36, v38, v6
		if (ex) { float r0 = esc_fmul(F(v38), F(v6)); v36 = U(r0); }
		// 387: v_mul_f32_e32 v5, v38, v7
		if (ex) { float r0 = esc_fmul(F(v38), F(v7)); v5 = U(r0); }
		// 388: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 389: v_mul_f32_e32 v38, v23, v36
		if (ex) { float r0 = esc_fmul(F(v23), F(v36)); v38 = U(r0); }
		// 390: v_mul_f32_e32 v37, v22, v36
		if (ex) { float r0 = esc_fmul(F(v22), F(v36)); v37 = U(r0); }
		// 391: v_mul_f32_e32 v6, v18, v36
		if (ex) { float r0 = esc_fmul(F(v18), F(v36)); v6 = U(r0); }
		// 392: v_mad_f32 v7, v25, v5, v38
		if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v38); v7 = U(r1); }
		// 393: v_mad_f32 v8, v27, v5, v37
		if (ex) { precise float r0 = F(v27) * F(v5); precise float r1 = r0 + F(v37); v8 = U(r1); }
		// 394: v_mac_f32_e32 v6, v5, v26
		if (ex) { precise float r0 = F(v5) * F(v26); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 395: v_mac_f32_e32 v7, v4, v17
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 396: v_mac_f32_e32 v8, v4, v19
		if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 397: v_mac_f32_e32 v6, v4, v20
		if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 398: v_mul_f32_e32 v4, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v4 = U(r0); }
		// 399: v_mul_f32_e32 v5, v7, v35
		if (ex) { float r0 = esc_fmul(F(v7), F(v35)); v5 = U(r0); }
		// 400: v_mac_f32_e32 v4, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 401: v_mac_f32_e32 v5, v30, v8
		if (ex) { precise float r0 = F(v30) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 402: v_mad_f32 v30, v6, v6, v4
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v30 = U(r1); }
		// 403: v_mad_f32 v4, v6, v34, v5
		if (ex) { precise float r0 = F(v6) * F(v34); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 404: v_rsq_f32_e32 v5, v30
		if (ex) { v5 = U(inversesqrt(flush(F(v30)))); }
		// 405: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 406: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 407: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 408: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 409: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 410: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 411: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 412: v_mul_f32_sdwa v5, v29, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v29), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 413: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 414: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 415: v_mul_f32_e32 v29, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v29 = U(r0); }
		// 416: v_mul_f32_e32 v4, v28, v29
		if (ex) { float r0 = esc_fmul(F(v28), F(v29)); v4 = U(r0); }
		// 417: v_mul_f32_e32 v5, v14, v29
		if (ex) { float r0 = esc_fmul(F(v14), F(v29)); v5 = U(r0); }
		// 418: v_mul_f32_e32 v34, v13, v29
		if (ex) { float r0 = esc_fmul(F(v13), F(v29)); v34 = U(r0); }
	}
	// 419: v_mul_f32_e32 v14, v23, v32
	if (ex) { float r0 = esc_fmul(F(v23), F(v32)); v14 = U(r0); }
	// 420: v_mul_f32_e32 v22, v22, v32
	if (ex) { float r0 = esc_fmul(F(v22), F(v32)); v22 = U(r0); }
	// 421: v_mul_f32_e32 v23, v18, v32
	if (ex) { float r0 = esc_fmul(F(v18), F(v32)); v23 = U(r0); }
	// 422: v_interp_p1_f32_e32 v13, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 423: v_interp_p1_f32_e32 v18, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 424: v_mad_f32 v25, v25, v31, v14
	if (ex) { precise float r0 = F(v25) * F(v31); precise float r1 = r0 + F(v14); v25 = U(r1); }
	// 425: v_mad_f32 v14, v27, v31, v22
	if (ex) { precise float r0 = F(v27) * F(v31); precise float r1 = r0 + F(v22); v14 = U(r1); }
	// 426: v_mad_f32 v22, v26, v31, v23
	if (ex) { precise float r0 = F(v26) * F(v31); precise float r1 = r0 + F(v23); v22 = U(r1); }
	if (ex) v13 = iattr(0, 1); // 427: v_interp_p2_f32_e32 v13, v1, attr0.y
	if (ex) v18 = iattr(0, 2); // 428: v_interp_p2_f32_e32 v18, v1, attr0.z
	// 429: v_mac_f32_e32 v25, v16, v17
	if (ex) { precise float r0 = F(v16) * F(v17); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 430: v_mac_f32_e32 v14, v16, v19
	if (ex) { precise float r0 = F(v16) * F(v19); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 431: v_mac_f32_e32 v22, v16, v20
	if (ex) { precise float r0 = F(v16) * F(v20); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 432: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 433: v_rcp_f32_e32 v18, v18
	if (ex) { v18 = U((1.0 / flush(F(v18)))); }
	// 434: v_mul_f32_e32 v20, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v20 = U(r0); }
	// 435: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(52);
	// 436: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(53);
	s1 = ubo(54);
	if (ex) v0 = iattr(0, 0); // 437: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 439: v_mad_f32 v1, v49, s14, -v49
	if (ex) { precise float r0 = F(v49) * F(s14); precise float r1 = r0 + (-F(v49)); v1 = U(r1); }
	// 440: v_mul_f32_e32 v19, v18, v13
	if (ex) { float r0 = esc_fmul(F(v18), F(v13)); v19 = U(r0); }
	// 441: v_mad_f32 v13, v14, v14, v20
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v20); v13 = U(r1); }
	// 442: v_mac_f32_e32 v40, v24, v4
	if (ex) { precise float r0 = F(v24) * F(v4); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 443: v_mul_f32_e32 v0, v18, v0
	if (ex) { float r0 = esc_fmul(F(v18), F(v0)); v0 = U(r0); }
	// 444: v_mac_f32_e32 v49, v1, v24
	if (ex) { precise float r0 = F(v1) * F(v24); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 445: v_mad_f32 v19, -0.5, v19, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 446: v_mac_f32_e32 v13, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 447: v_mac_f32_e32 v41, v24, v5
	if (ex) { precise float r0 = F(v24) * F(v5); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 448: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 449: v_mac_f32_e32 v42, v24, v34
	if (ex) { precise float r0 = F(v24) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 450: v_mad_f32 v19, v3, s1, -v19
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 451: v_rsq_f32_e32 v7, v13
	if (ex) { v7 = U(inversesqrt(flush(F(v13)))); }
	// 452: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 453: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	m2 = ex; // 454: s_mov_b64 s[2:3], exec
	// 455: v_mul_f32_e32 v8, v7, v25
	if (ex) { float r0 = esc_fmul(F(v7), F(v25)); v8 = U(r0); }
	// 456: v_mul_f32_e32 v15, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v15 = U(r0); }
	// 457: v_mul_f32_e32 v6, v7, v14
	if (ex) { float r0 = esc_fmul(F(v7), F(v14)); v6 = U(r0); }
	// 458: v_mad_f32 v1, |v7|, |v14|, |v8|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v14)); precise float r1 = r0 + abs(F(v8)); v1 = U(r1); }
	// 459: v_mac_f32_e64 v1, |v22|, |v7|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v7)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 460: v_rcp_f32_e32 v7, v1
	if (ex) { v7 = U((1.0 / flush(F(v1)))); }
	// 461: v_mul_f32_e32 v14, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v14 = U(r0); }
	// 462: v_mul_f32_e32 v8, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v8 = U(r0); }
	// 463: v_mul_f32_e32 v7, v7, v6
	if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v7 = U(r0); }
	// 464: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 465: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 467: v_cmp_le_f32_e32 vcc, 0, v8
	// 468: v_add_f32_sdwa v6, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v6 = U(r0); }
	// 469: v_add_f32_sdwa v8, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v8 = U(r0); }
	// 470: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 471: v_cmp_le_f32_e32 vcc, 0, v7
	// 472: v_cndmask_b32_sdwa v7, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v8))) : v8); }
	ex = m2; // 473: s_mov_b64 exec, s[2:3]
	// 474: s_load_dword vcc_lo, s[64:65], 0x68
	s106 = ubo(55);
	// 475: v_max_f32_sdwa v14, 0, v21 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v21)), 0.0, 1.0); v14 = U(cl); }
	// 476: v_fma_f32 v15, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 478: v_max_f32_sdwa v8, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v8 = U(cl); }
	// 479: v_log_f32_sdwa v7, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v44))))); }
	// 480: s_load_dword vcc_lo, s[64:65], 0x60
	s106 = ubo(56);
	// 481: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 482: v_mad_f32 v18, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 483: v_mad_f32 v17, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 485: v_max_f32_sdwa v8, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v8 = U(cl); }
	// 486: v_mul_f32_e32 v15, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v15 = U(r0); }
	// 487: v_cvt_u32_f32_e32 v16, v14
	if (ex) { v16 = cvt_u32(F(v14)); }
	// 488: v_mul_f32_e32 v13, 0x437f0000, v49
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v49)); v13 = U(r0); }
	// 489: v_cvt_u32_f32_e32 v7, v17
	if (ex) { v7 = cvt_u32(F(v17)); }
	// 490: v_cvt_u32_f32_e32 v17, v18
	if (ex) { v17 = cvt_u32(F(v18)); }
	// 491: v_mad_f32 v14, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 492: v_lshl_or_b32 v18, v16, 4, 4
	if (ex) { v18 = ((v16 << (0x00000004u & 31u)) | 0x00000004u); }
	// 493: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 494: v_log_f32_sdwa v16, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v43))))); }
	// 495: s_load_dword vcc_lo, s[64:65], 0x2c
	s106 = ubo(57);
	// 496: v_fma_f32 v12, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 497: v_and_b32_e32 v18, 0xfffff0ff, v18
	if (ex) { v18 = (0xfffff0ffu & v18); }
	// 498: v_and_b32_e32 v8, 0xfff, v17
	if (ex) { v8 = (0x00000fffu & v17); }
	// 499: v_cvt_u32_f32_e32 v17, v14
	if (ex) { v17 = cvt_u32(F(v14)); }
	// 500: v_mul_f32_e32 v14, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v14 = U(r0); }
	// 501: v_log_f32_sdwa v16, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v39))))); }
	// 502: v_mad_f32 v11, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 503: v_max_f32_sdwa v12, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v12 = U(cl); }
	// 504: v_mul_f32_e32 v6, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v6 = U(r0); }
	// 505: v_lshl_or_b32 v15, v7, 8, v18
	if (ex) { v15 = ((v7 << (0x00000008u & 31u)) | v18); }
	// 506: v_lshlrev_b32_e32 v7, 16, v17
	if (ex) { v7 = (v17 << (0x00000010u & 31u)); }
	// 507: v_lshlrev_b32_e32 v3, 12, v8
	if (ex) { v3 = (v8 << (0x0000000cu & 31u)); }
	// 508: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 509: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 510: v_and_b32_e32 v17, 0xf0000ff4, v15
	if (ex) { v17 = (0xf0000ff4u & v15); }
	// 511: v_cvt_pk_u8_f32 v15, v13, 3, 0
	if (ex) { v15 = cvt_pk_u8(F(v13), 0x00000003u, 0x00000000u); }
	// 512: v_exp_f32_e32 v13, v14
	if (ex) { v13 = U(exp2(flush(F(v14)))); }
	// 513: v_mul_f32_e32 v14, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v14 = U(r0); }
	// 514: v_mad_f32 v12, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 516: v_lshl_or_b32 v16, vcc_lo, 12, v17
	if (ex) { v16 = ((s106 << (0x0000000cu & 31u)) | v17); }
	// 517: v_max_f32_sdwa v8, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v8 = U(cl); }
	// 518: v_cvt_pk_u8_f32 v6, v6, 2, v15
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000002u, v15); }
	// 519: v_mul_f32_e32 v10, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v10 = U(r0); }
	// 520: v_exp_f32_e32 v13, v14
	if (ex) { v13 = U(exp2(flush(F(v14)))); }
	// 521: v_and_b32_e32 v15, 0xf000fff4, v16
	if (ex) { v15 = (0xf000fff4u & v16); }
	// 522: v_mul_f32_e32 v4, 0x3a83126f, v40
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v40)); v4 = U(r0); }
	// 523: v_mul_f32_e32 v5, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v5 = U(r0); }
	// 524: v_and_or_b32 v2, 0xfff, v11, v3
	if (ex) { v2 = ((0x00000fffu & v11) | v3); }
	// 525: v_mul_f32_e32 v3, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v3 = U(r0); }
	// 526: v_or3_b32 v14, 0xf00000, v7, v15
	if (ex) { v14 = (0x00f00000u | v7 | v15); }
	// 527: v_mul_f32_e32 v7, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v7 = U(r0); }
	// 528: v_cvt_u32_f32_e32 v9, v12
	if (ex) { v9 = cvt_u32(F(v12)); }
	// 529: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 530: v_cvt_pk_u8_f32 v6, v10, 1, v6
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000001u, v6); }
	// 531: v_and_b32_e32 v11, 0xf0fffff4, v14
	if (ex) { v11 = (0xf0fffff4u & v14); }
	// 532: v_mul_f32_e32 v10, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v10 = U(r0); }
	// 533: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 534: v_cvt_pkrtz_f16_f32_e64 v5, v7, 0
	if (ex) { v5 = pkrtz(F(v7), F(0x00000000u)); }
	// 535: v_cvt_pkrtz_f16_f32_e32 v0, v0, v19
	if (ex) { v0 = pkrtz(F(v0), F(v19)); }
	// 536: v_cvt_pk_u8_f32 v1, v3, 3, v2
	if (ex) { v1 = cvt_pk_u8(F(v3), 0x00000003u, v2); }
	// 537: v_lshl_or_b32 v3, v9, 24, v11
	if (ex) { v3 = ((v9 << (0x00000018u & 31u)) | v11); }
	// 538: v_cvt_pk_u8_f32 v2, v8, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v8), 0x00000003u, v2); }
	// 539: v_cvt_pk_u8_f32 v6, v10, 0, v6
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000000u, v6); }
	ex = m66; // 540: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 541: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 542: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 543: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 544: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 545: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 546: exp mrt5 v4, v4, v5, v5 done compr
}
