// GENERADO por tools/rn/escena/gen.py desde 4961813ef7eac284 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s81 = 0x3d4ccccdu; // 6: s_mov_b32 s81, 0x3d4ccccd
	// 8: s_load_dword vcc_lo, s[62:63], 0x108
	s106 = ubo(0);
	// 9: s_load_dwordx2 s[76:77], s[60:61], 0x2d0
	s76 = ubo(1);
	s77 = ubo(2);
	// 15: s_load_dwordx2 s[66:67], s[62:63], 0x178
	s66 = ubo(3);
	s67 = ubo(4);
	// 16: s_load_dwordx2 s[68:69], s[62:63], 0xd8
	s68 = ubo(5);
	s69 = ubo(6);
	// 17: s_load_dwordx2 s[74:75], s[62:63], 0x114
	s74 = ubo(7);
	s75 = ubo(8);
	// 18: s_load_dword s79, s[62:63], 0x38
	s79 = ubo(9);
	// 19: s_load_dwordx2 s[70:71], s[62:63], 0x50
	s70 = ubo(10);
	s71 = ubo(11);
	// 20: s_load_dword s78, s[60:61], 0x970
	s78 = ubo(12);
	// 21: s_load_dwordx2 s[72:73], s[60:61], 0x6b4
	s72 = ubo(13);
	s73 = ubo(14);
	// 22: s_load_dword s80, s[62:63], 0x140
	s80 = ubo(15);
	m64 = ex; // 23: s_mov_b64 s[64:65], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	if (ex) v6 = imov(1, 1, 2); // 25: v_interp_mov_f32_e32 v6, p0, attr1.y
	if (ex) v8 = imov(1, 1, 0); // 26: v_interp_mov_f32_e32 v8, p10, attr1.y
	if (ex) v5 = imov(1, 2, 2); // 27: v_interp_mov_f32_e32 v5, p0, attr1.z
	if (ex) v4 = imov(1, 2, 0); // 28: v_interp_mov_f32_e32 v4, p10, attr1.z
	if (ex) v9 = imov(1, 2, 1); // 29: v_interp_mov_f32_e32 v9, p20, attr1.z
	if (ex) v7 = imov(1, 1, 1); // 30: v_interp_mov_f32_e32 v7, p20, attr1.y
	// 31: v_fma_mix_f32 v10, 1.0, v8, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v6))); v10 = U(r0); }
	// 32: v_fma_mix_f32 v13, 1.0, v8, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v6 >> 16u)))); v13 = U(r0); }
	// 33: v_fma_mix_f32 v11, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v11 = U(r0); }
	// 34: v_fma_mix_f32 v12, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v12 = U(r0); }
	// 35: v_fma_mix_f32 v4, 1.0, v9, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v5 >> 16u)))); v4 = U(r0); }
	// 36: v_fma_mix_f32 v8, 1.0, v7, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v6))); v8 = U(r0); }
	// 37: v_fma_mix_f32 v7, 1.0, v7, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v6 >> 16u)))); v7 = U(r0); }
	// 38: v_fma_mix_f32 v22, v0, v11, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v5)); v22 = U(r0); }
	// 39: v_fma_mix_f32 v11, v0, v10, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v6)); v11 = U(r0); }
	// 40: v_fma_mix_f32 v6, v0, v13, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v6 >> 16u))); v6 = U(r0); }
	// 41: v_fma_mix_f32 v9, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v9 = U(r0); }
	// 42: v_fma_mix_f32 v14, v0, v12, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v5 >> 16u))); v14 = U(r0); }
	if (ex) v5 = imov(1, 3, 0); // 43: v_interp_mov_f32_e32 v5, p10, attr1.w
	// 44: v_mac_f32_e32 v11, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v8 = imov(1, 3, 1); // 45: v_interp_mov_f32_e32 v8, p20, attr1.w
	// 46: v_mac_f32_e32 v6, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 47: v_mac_f32_e32 v22, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 48: v_mac_f32_e32 v14, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v4 = imov(1, 3, 2); // 49: v_interp_mov_f32_e32 v4, p0, attr1.w
	// 51: v_add_f32_e32 v9, s76, v11
	if (ex) { float r0 = esc_fadd(F(s76), F(v11)); v9 = U(r0); }
	// 52: v_add_f32_e32 v10, s77, v6
	if (ex) { float r0 = esc_fadd(F(s77), F(v6)); v10 = U(r0); }
	if (ex) v19 = imov(3, 1, 2); // 53: v_interp_mov_f32_e32 v19, p0, attr3.y
	if (ex) v35 = imov(3, 0, 0); // 54: v_interp_mov_f32_e32 v35, p10, attr3.x
	// 55: v_fma_mix_f32 v7, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v7 = U(r0); }
	// 56: v_fma_mix_f32 v11, 1.0, v8, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v4))); v11 = U(r0); }
	// 57: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 58: v_fma_mix_f32 v8, 1.0, v8, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v4 >> 16u)))); v8 = U(r0); }
	if (ex) v36 = imov(3, 0, 1); // 59: v_interp_mov_f32_e32 v36, p20, attr3.x
	// 60: v_fma_mix_f32 v15, v0, v7, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v4)); v15 = U(r0); }
	if (ex) v7 = imov(3, 1, 0); // 61: v_interp_mov_f32_e32 v7, p10, attr3.y
	if (ex) v16 = imov(3, 3, 2); // 62: v_interp_mov_f32_e32 v16, p0, attr3.w
	if (ex) v17 = imov(3, 3, 1); // 63: v_interp_mov_f32_e32 v17, p20, attr3.w
	// 64: v_sub_f32_e32 v25, s76, v9
	if (ex) { float r0 = esc_fsub(F(s76), F(v9)); v25 = U(r0); }
	// 65: v_mac_f32_e32 v15, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 66: v_fma_mix_f32 v28, 1.0, v7, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v19 >> 16u)))); v28 = U(r0); }
	// 67: v_fma_mix_f32 v18, 1.0, v7, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v19))); v18 = U(r0); }
	// 68: v_sub_f32_e32 v26, s77, v10
	if (ex) { float r0 = esc_fsub(F(s77), F(v10)); v26 = U(r0); }
	// 69: v_mul_f32_e32 v46, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v46 = U(r0); }
	// 70: image_sample v[11:13], v[14:15], s[24:31], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v14), F(v15))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 71: v_fma_mix_f32 v39, v0, v28, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v19 >> 16u))); v39 = U(r0); }
	if (ex) v20 = imov(3, 1, 1); // 72: v_interp_mov_f32_e32 v20, p20, attr3.y
	if (ex) v32 = imov(3, 2, 2); // 73: v_interp_mov_f32_e32 v32, p0, attr3.z
	// 74: v_mac_f32_e32 v46, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 75: v_max_f32_sdwa v21, s81, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = U(fmax_e(F(s81), F(s66))); }
	// 76: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 77: s_load_dword vcc_lo, s[62:63], 0x168
	s106 = ubo(16);
	// 78: v_mul_f32_sdwa v27, s78, s71 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s78), F(s71)); v27 = U(r0); }
	// 80: v_rcp_f32_e32 v23, vcc_lo
	if (ex) { v23 = U((1.0 / flush(F(s106)))); }
	// 81: s_load_dword vcc_lo, s[60:61], 0x2d8
	s106 = ubo(17);
	// 82: v_rcp_f32_e32 v24, v21
	if (ex) { v24 = U((1.0 / flush(F(v21)))); }
	// 84: v_add_f32_e32 v6, vcc_lo, v22
	if (ex) { float r0 = esc_fadd(F(s106), F(v22)); v6 = U(r0); }
	// 85: v_max_f32_sdwa v29, s81, s68 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = U(fmax_e(F(s81), F(s68))); }
	if (ex) v38 = imov(3, 2, 0); // 86: v_interp_mov_f32_e32 v38, p10, attr3.z
	if (ex) v33 = imov(3, 2, 1); // 87: v_interp_mov_f32_e32 v33, p20, attr3.z
	// 88: v_fma_mix_f32 v22, v0, v18, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v19)); v22 = U(r0); }
	// 89: v_fma_mix_f32 v18, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v18 = U(r0); }
	// 90: v_sub_f32_e32 v31, vcc_lo, v6
	if (ex) { float r0 = esc_fsub(F(s106), F(v6)); v31 = U(r0); }
	// 91: image_sample v[4:7], v[14:15], s[32:39], s[56:59] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 92: s_load_dword vcc_lo, s[62:63], 0x1dc
	s106 = ubo(18);
	// 93: v_rcp_f32_e32 v34, v29
	if (ex) { v34 = U((1.0 / flush(F(v29)))); }
	// 94: v_mac_f32_e32 v18, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 95: image_sample v[8:10], v[14:15], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v14), F(v15))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 96: v_mac_f32_e32 v46, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v46); v46 = U(r1); }
	m0 = ex && (F(s72) >= F(0x00000000u)); // 97: v_cmp_ge_f32_sdwa s[0:1], s72, 0 src0_sel:DWORD src1_sel:DWORD
	// 98: v_max_f32_sdwa v29, s81, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = U(fmax_e(F(s81), F(s74))); }
	// 99: v_mul_f32_e32 v45, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v45 = U(r0); }
	m2 = ex && (F(s73) >= F(0x00000000u)); // 100: v_cmp_ge_f32_sdwa s[2:3], s73, 0 src0_sel:DWORD src1_sel:DWORD
	// 101: v_rsq_f32_e32 v46, v46
	if (ex) { v46 = U(inversesqrt(flush(F(v46)))); }
	// 102: v_fma_mix_f32 v30, 1.0, v38, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v32))); v30 = U(r0); }
	// 103: v_fma_mix_f32 v21, 1.0, v20, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v19 >> 16u)))); v21 = U(r0); }
	// 104: v_fma_mix_f32 v20, 1.0, v20, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v19))); v20 = U(r0); }
	if (ex) v19 = imov(3, 0, 2); // 105: v_interp_mov_f32_e32 v19, p0, attr3.x
	// 106: v_mul_f32_e32 v25, v46, v25
	if (ex) { float r0 = esc_fmul(F(v46), F(v25)); v25 = U(r0); }
	// 107: v_mul_f32_e32 v26, v46, v26
	if (ex) { float r0 = esc_fmul(F(v46), F(v26)); v26 = U(r0); }
	// 108: v_fma_mix_f32 v28, v0, v30, v32 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v32)); v28 = U(r0); }
	// 109: v_fma_mix_f32 v30, 1.0, v33, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v30 = U(r0); }
	// 110: v_fma_mix_f32 v41, 1.0, v35, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v19))); v41 = U(r0); }
	// 111: v_fma_mix_f32 v40, 1.0, v36, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v19))); v40 = U(r0); }
	// 112: v_mul_f32_e32 v50, v25, v18
	if (ex) { float r0 = esc_fmul(F(v25), F(v18)); v50 = U(r0); }
	// 113: v_fma_mix_f32 v38, 1.0, v38, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v32 >> 16u)))); v38 = U(r0); }
	// 114: v_mac_f32_e32 v22, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 115: v_fma_mix_f32 v42, v0, v41, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v41), f16tof32(v19)); v42 = U(r0); }
	if (ex) v41 = imov(3, 3, 0); // 116: v_interp_mov_f32_e32 v41, p10, attr3.w
	// 117: v_fma_mix_f32 v20, 1.0, v36, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v19 >> 16u)))); v20 = U(r0); }
	// 118: v_mad_f32 v21, v1, v21, v39
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v39); v21 = U(r1); }
	// 119: v_fma_mix_f32 v39, 1.0, v35, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v19 >> 16u)))); v39 = U(r0); }
	// 120: v_fma_mix_f32 v51, v0, v38, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v32 >> 16u))); v51 = U(r0); }
	// 121: v_fma_mix_f32 v49, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v49 = U(r0); }
	// 122: v_mov_b32_e32 v53, 0
	if (ex) { v53 = 0x00000000u; }
	// 123: v_mul_f32_e32 v35, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v35 = U(r0); }
	// 124: v_fma_mix_f32 v36, v0, v39, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v19 >> 16u))); v36 = U(r0); }
	// 125: v_mad_f32 v19, v1, v40, v42
	if (ex) { precise float r0 = F(v1) * F(v40); precise float r1 = r0 + F(v42); v19 = U(r1); }
	// 126: v_fma_mix_f32 v40, 1.0, v41, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v41), (-f16tof32(v16))); v40 = U(r0); }
	// 127: v_fma_mix_f32 v42, 1.0, v41, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v41 >> 16u)), (-f16tof32((v16 >> 16u)))); v42 = U(r0); }
	// 128: v_fma_mix_f32 v41, 1.0, v17, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v16))); v41 = U(r0); }
	// 129: v_fma_mix_f32 v17, 1.0, v17, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v16 >> 16u)))); v17 = U(r0); }
	// 131: v_rcp_f32_e32 v39, vcc_lo
	if (ex) { v39 = U((1.0 / flush(F(s106)))); }
	// 132: v_fma_mix_f32 v43, v0, v40, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v40), f16tof32(v16)); v43 = U(r0); }
	// 133: v_fma_mix_f32 v16, v0, v42, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v42), f16tof32((v16 >> 16u))); v16 = U(r0); }
	// 134: s_load_dwordx2 vcc, s[62:63], 0x1f0
	s106 = ubo(19);
	s107 = ubo(20);
	// 135: v_mac_f32_e32 v45, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 137: v_mul_f32_sdwa v39, vcc_lo, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v39)); float cl = clamp(r0, 0.0, 1.0); v39 = U(cl); }
	// 138: v_mac_f32_e32 v43, v41, v1
	if (ex) { precise float r0 = F(v41) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 139: v_mac_f32_e32 v16, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 140: s_load_dword vcc_lo, s[62:63], 0xc8
	s106 = ubo(21);
	// 141: v_mad_f32 v20, v1, v20, v36
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v36); v20 = U(r1); }
	// 143: v_rcp_f32_e32 v40, vcc_lo
	if (ex) { v40 = U((1.0 / flush(F(s106)))); }
	// 144: s_load_dword vcc_lo, s[62:63], 0x88
	s106 = ubo(22);
	// 145: image_sample v[16:17], [v43, v16], s[40:47], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v43), F(v16))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 146: v_mac_f32_e32 v50, v19, v26
	if (ex) { precise float r0 = F(v19) * F(v26); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 147: v_mad_f32 v41, v20, v20, v45
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v45); v41 = U(r1); }
	// 149: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 151: v_mad_f32 v7, 2.0, s67, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 152: v_mad_f32 v45, 2.0, s69, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v6); v45 = U(r1); }
	// 153: v_rcp_f32_e32 v42, v29
	if (ex) { v42 = U((1.0 / flush(F(v29)))); }
	// 154: v_rsq_f32_e32 v48, v41
	if (ex) { v48 = U(inversesqrt(flush(F(v41)))); }
	// 156: v_mad_f32 v55, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v55 = U(r1); }
	// 157: v_add_f32_e32 v8, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v8 = U(r0); }
	// 158: v_add_f32_e32 v45, -1.0, v45
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v45)); v45 = U(r0); }
	// 159: v_mad_f32 v41, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 160: v_mul_f32_e32 v36, v20, v22
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); v36 = U(r0); }
	if (ex) v43 = imov(2, 0, 2); // 161: v_interp_mov_f32_e32 v43, p0, attr2.x
	// 162: v_mul_f32_sdwa v8, v23, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 163: v_mul_f32_e32 v29, vcc_hi, v39
	if (ex) { float r0 = esc_fmul(F(s107), F(v39)); v29 = U(r0); }
	// 164: v_mad_f32 v39, 2.0, s75, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v5); v39 = U(r1); }
	// 165: s_load_dword vcc_hi, s[62:63], 0x78
	s107 = ubo(23);
	// 166: v_log_f32_sdwa v5, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v12))))); }
	// 167: v_add_f32_e32 v32, s66, v8
	if (ex) { float r0 = esc_fadd(F(s66), F(v8)); v32 = U(r0); }
	// 169: v_rcp_f32_e32 v47, vcc_hi
	if (ex) { v47 = U((1.0 / flush(F(s107)))); }
	// 170: v_add_f32_e32 v44, -1.0, v39
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); v44 = U(r0); }
	// 171: v_mad_f32 v39, 2.0, vcc_lo, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v4); v39 = U(r1); }
	// 172: v_log_f32_sdwa v12, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v11))))); }
	// 173: v_add_f32_sdwa v32, -1.0, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v32)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 174: v_mul_f32_e32 v4, v55, v55
	if (ex) { float r0 = esc_fmul(F(v55), F(v55)); v4 = U(r0); }
	// 175: v_mul_f32_sdwa v37, v37, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v44)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 176: v_mul_f32_sdwa v44, v40, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v40), F(v45)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 177: v_add_f32_e32 v39, -1.0, v39
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); v39 = U(r0); }
	// 178: v_mul_f32_e32 v32, v24, v32
	if (ex) { float r0 = esc_fmul(F(v24), F(v32)); v32 = U(r0); }
	// 179: v_mul_f32_e32 v24, v46, v31
	if (ex) { float r0 = esc_fmul(F(v46), F(v31)); v24 = U(r0); }
	// 180: v_add_f32_e32 v11, s74, v37
	if (ex) { float r0 = esc_fadd(F(s74), F(v37)); v11 = U(r0); }
	// 181: v_add_f32_e32 v31, s68, v44
	if (ex) { float r0 = esc_fadd(F(s68), F(v44)); v31 = U(r0); }
	// 182: v_mul_f32_sdwa v6, v47, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v47), F(v39)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m106 = ex && !(F(v32) <= F(s79)); // 183: v_cmp_nle_f32_sdwa vcc, v32, s79 src0_sel:DWORD src1_sel:DWORD
	// 184: v_mad_f32 v40, v24, v20, v50
	if (ex) { precise float r0 = F(v24) * F(v20); precise float r1 = r0 + F(v50); v40 = U(r1); }
	// 185: v_mac_f32_e32 v4, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 186: v_add_f32_sdwa v9, -1.0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 187: v_cvt_f32_i32_e32 v11, v43
	if (ex) { v11 = U(float(int(v43))); }
	m4 = ex && !(F(v29) <= F(s79)); // 188: v_cmp_nle_f32_sdwa s[4:5], v29, s79 src0_sel:DWORD src1_sel:DWORD
	// 189: v_mac_f32_e64 v35, -v19, v22
	if (ex) { precise float r0 = (-F(v19)) * F(v22); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 190: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 191: v_mul_f32_e32 v33, v42, v9
	if (ex) { float r0 = esc_fmul(F(v42), F(v9)); v33 = U(r0); }
	// 192: image_sample v[7:9], v[14:15], s[16:23], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v15))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 193: v_cndmask_b32_e64 v23, 0, v29, s[4:5]
	if (ex) { v23 = (m4 ? v29 : 0x00000000u); }
	// 194: v_mov_b32_e32 v46, 0x3f4ccccd
	if (ex) { v46 = 0x3f4ccccdu; }
	// 195: v_max_f32_e32 v37, 0, v4
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 196: v_mov_b32_e32 v52, 1.0
	if (ex) { v52 = 0x3f800000u; }
	// 197: v_mov_b32_e32 v50, 0
	if (ex) { v50 = 0x00000000u; }
	m82 = ex; // 198: s_mov_b64 s[82:83], exec
	// 199: v_sqrt_f32_e32 v42, v37
	if (ex) { v42 = U(sqrt(flush(F(v37)))); }
	// 201: v_cndmask_b32_e64 v17, v17, s72, s[0:1]
	if (ex) { v17 = (m0 ? s72 : v17); }
	// 202: v_cndmask_b32_e64 v54, v16, s73, s[2:3]
	if (ex) { v54 = (m2 ? s73 : v16); }
	// 203: v_add_f32_sdwa v16, -1.0, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 204: v_cndmask_b32_e32 v31, 0, v32, vcc
	if (ex) { v31 = (m106 ? v32 : 0x00000000u); }
	// 205: s_load_dword vcc_lo, s[62:63], 0x58
	s106 = ubo(24);
	// 207: v_mul_f32_e32 v39, vcc_lo, v12
	if (ex) { float r0 = esc_fmul(F(s106), F(v12)); v39 = U(r0); }
	// 208: v_mul_f32_e32 v12, vcc_lo, v13
	if (ex) { float r0 = esc_fmul(F(s106), F(v13)); v12 = U(r0); }
	// 209: v_mul_f32_e32 v44, vcc_lo, v5
	if (ex) { float r0 = esc_fmul(F(s106), F(v5)); v44 = U(r0); }
	// 210: v_mul_f32_e32 v38, v34, v16
	if (ex) { float r0 = esc_fmul(F(v34), F(v16)); v38 = U(r0); }
	// 211: v_exp_f32_e32 v16, v39
	if (ex) { v16 = U(exp2(flush(F(v39)))); }
	// 212: v_exp_f32_e32 v13, v12
	if (ex) { v13 = U(exp2(flush(F(v12)))); }
	// 213: v_mul_f32_e32 v12, v17, v6
	if (ex) { float r0 = esc_fmul(F(v17), F(v6)); v12 = U(r0); }
	// 214: v_mul_f32_sdwa v6, v48, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v48), F(v40)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 215: v_exp_f32_e32 v34, v44
	if (ex) { v34 = U(exp2(flush(F(v44)))); }
	// 216: v_mul_f32_e32 v5, v27, v16
	if (ex) { float r0 = esc_fmul(F(v27), F(v16)); v5 = U(r0); }
	// 217: v_mad_f32 v17, v1, v30, v28
	if (ex) { precise float r0 = F(v1) * F(v30); precise float r1 = r0 + F(v28); v17 = U(r1); }
	m106 = ex && !(F(v12) <= F(s79)); // 218: v_cmp_nle_f32_sdwa vcc, v12, s79 src0_sel:DWORD src1_sel:DWORD
	// 219: v_log_f32_e32 v6, v6
	if (ex) { v6 = U(log2(flush(F(v6)))); }
	// 220: v_mul_f32_e32 v30, v27, v34
	if (ex) { float r0 = esc_fmul(F(v27), F(v34)); v30 = U(r0); }
	// 221: v_mul_f32_e32 v13, v27, v13
	if (ex) { float r0 = esc_fmul(F(v27), F(v13)); v13 = U(r0); }
	// 222: v_mac_f32_e64 v36, -v18, v17
	if (ex) { precise float r0 = (-F(v18)) * F(v17); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 223: v_cndmask_b32_e32 v45, 0, v12, vcc
	if (ex) { v45 = (m106 ? v12 : 0x00000000u); }
	// 224: v_mul_f32_e32 v6, s70, v6
	if (ex) { float r0 = esc_fmul(F(s70), F(v6)); v6 = U(r0); }
	m106 = ex && !(F(v33) <= F(s79)); // 225: v_cmp_nle_f32_sdwa vcc, v33, s79 src0_sel:DWORD src1_sel:DWORD
	// 226: v_mul_f32_e32 v28, v11, v35
	if (ex) { float r0 = esc_fmul(F(v11), F(v35)); v28 = U(r0); }
	// 227: v_mul_f32_e32 v27, v11, v36
	if (ex) { float r0 = esc_fmul(F(v11), F(v36)); v27 = U(r0); }
	// 228: v_mad_f32 v16, v1, v49, v51
	if (ex) { precise float r0 = F(v1) * F(v49); precise float r1 = r0 + F(v51); v16 = U(r1); }
	// 229: v_exp_f32_e32 v36, v6
	if (ex) { v36 = U(exp2(flush(F(v6)))); }
	// 230: v_cndmask_b32_e32 v39, 0, v33, vcc
	if (ex) { v39 = (m106 ? v33 : 0x00000000u); }
	m106 = ex && !(F(v54) <= F(s79)); // 231: v_cmp_nle_f32_sdwa vcc, v54, s79 src0_sel:DWORD src1_sel:DWORD
	// 232: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 233: v_mov_b32_e32 v51, 1.0
	if (ex) { v51 = 0x3f800000u; }
	// 234: v_mul_f32_e32 v34, v5, v36
	if (ex) { float r0 = esc_fmul(F(v5), F(v36)); v34 = U(r0); }
	// 235: image_sample v[4:6], v[14:15], s[8:15], s[48:51] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	// 236: v_mul_f32_e32 v35, v30, v36
	if (ex) { float r0 = esc_fmul(F(v30), F(v36)); v35 = U(r0); }
	// 237: v_mul_f32_e32 v30, v19, v17
	if (ex) { float r0 = esc_fmul(F(v19), F(v17)); v30 = U(r0); }
	// 238: v_mul_f32_e32 v36, v13, v36
	if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v36 = U(r0); }
	// 239: v_cndmask_b32_e32 v44, 0, v54, vcc
	if (ex) { v44 = (m106 ? v54 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s79)); // 240: v_cmp_nle_f32_sdwa vcc, v38, s79 src0_sel:DWORD src1_sel:DWORD
	// 241: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 242: v_mac_f32_e64 v30, -v20, v21
	if (ex) { precise float r0 = (-F(v20)) * F(v21); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 243: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	// 244: v_cndmask_b32_e32 v43, 0, v38, vcc
	if (ex) { v43 = (m106 ? v38 : 0x00000000u); }
	m106 = ex && !(F(s80) <= F(s79)); // 245: v_cmp_nle_f32_sdwa vcc, s80, s79 src0_sel:DWORD src1_sel:DWORD
	// 246: v_mul_f32_e32 v30, v11, v30
	if (ex) { float r0 = esc_fmul(F(v11), F(v30)); v30 = U(r0); }
	// 247: v_cndmask_b32_sdwa v37, 0, s80, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v37 = (m106 ? s80 : 0x00000000u); }
	ex = ex && (F(s79) < F(v12)); // 248: v_cmpx_lt_f32_e32 s79, v12
	// 250: s_load_dwordx4 s[8:11], s[62:63], 0x60
	s8 = ubo(25);
	s9 = ubo(26);
	s10 = ubo(27);
	// 251: s_load_dword vcc_lo, s[62:63], 0x7c
	s106 = ubo(28);
	// 254: image_sample v[11:13], v[14:15], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v14), F(v15))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 255: v_mov_b32_e32 v46, vcc_lo
	if (ex) { v46 = s106; }
	// 256: v_mov_b32_e32 v51, s8
	if (ex) { v51 = s8; }
	// 257: v_mov_b32_e32 v50, s9
	if (ex) { v50 = s9; }
	// 258: v_mov_b32_e32 v48, s10
	if (ex) { v48 = s10; }
	// 260: v_mad_f32 v49, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 261: v_mad_f32 v53, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v53 = U(r1); }
	// 262: v_mul_f32_e32 v11, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v11 = U(r0); }
	// 263: v_mac_f32_e32 v11, v53, v53
	if (ex) { precise float r0 = F(v53) * F(v53); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 264: v_sub_f32_e32 v11, 1.0, v11
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v11)); v11 = U(r0); }
	// 265: v_max_f32_e32 v11, 0, v11
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v11))); }
	// 266: v_sqrt_f32_e32 v52, v11
	if (ex) { v52 = U(sqrt(flush(F(v11)))); }
	ex = m82; // 267: s_mov_b64 exec, s[82:83]
	// 268: v_sub_f32_e32 v11, v49, v55
	if (ex) { float r0 = esc_fsub(F(v49), F(v55)); v11 = U(r0); }
	// 269: v_sub_f32_e32 v12, v53, v41
	if (ex) { float r0 = esc_fsub(F(v53), F(v41)); v12 = U(r0); }
	// 270: v_sub_f32_e32 v52, v52, v42
	if (ex) { float r0 = esc_fsub(F(v52), F(v42)); v52 = U(r0); }
	// 272: v_sub_f32_e32 v49, v51, v7
	if (ex) { float r0 = esc_fsub(F(v51), F(v7)); v49 = U(r0); }
	// 273: v_sub_f32_e32 v50, v50, v8
	if (ex) { float r0 = esc_fsub(F(v50), F(v8)); v50 = U(r0); }
	// 274: v_mac_f32_e32 v55, v11, v45
	if (ex) { precise float r0 = F(v11) * F(v45); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 275: v_mad_f32 v12, v45, v12, v41
	if (ex) { precise float r0 = F(v45) * F(v12); precise float r1 = r0 + F(v41); v12 = U(r1); }
	// 276: v_mac_f32_e32 v42, v52, v45
	if (ex) { precise float r0 = F(v52) * F(v45); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 277: v_sub_f32_e32 v40, v48, v9
	if (ex) { float r0 = esc_fsub(F(v48), F(v9)); v40 = U(r0); }
	// 278: v_sub_f32_e32 v13, v13, v10
	if (ex) { float r0 = esc_fsub(F(v13), F(v10)); v13 = U(r0); }
	// 279: v_mul_f32_e32 v47, v55, v55
	if (ex) { float r0 = esc_fmul(F(v55), F(v55)); v47 = U(r0); }
	// 281: v_sub_f32_e32 v46, v46, v4
	if (ex) { float r0 = esc_fsub(F(v46), F(v4)); v46 = U(r0); }
	// 282: v_mov_b32_e32 v48, 0
	if (ex) { v48 = 0x00000000u; }
	// 283: v_mac_f32_e32 v7, v49, v45
	if (ex) { precise float r0 = F(v49) * F(v45); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 284: v_mac_f32_e32 v8, v50, v45
	if (ex) { precise float r0 = F(v50) * F(v45); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 285: v_mad_f32 v11, v12, v12, v47
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v47); v11 = U(r1); }
	// 286: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 287: v_mac_f32_e32 v9, v40, v45
	if (ex) { precise float r0 = F(v40) * F(v45); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 288: v_mad_f32 v40, v45, v13, v10
	if (ex) { precise float r0 = F(v45) * F(v13); precise float r1 = r0 + F(v10); v40 = U(r1); }
	// 289: v_mad_f32 v10, v45, v46, v4
	if (ex) { precise float r0 = F(v45) * F(v46); precise float r1 = r0 + F(v4); v10 = U(r1); }
	// 290: v_mac_f32_e32 v11, v42, v42
	if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 291: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 292: v_mac_f32_e64 v6, v45, -v6
	if (ex) { precise float r0 = F(v45) * (-F(v6)); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 293: v_mov_b32_e32 v45, 0x3f4ccccd
	if (ex) { v45 = 0x3f4ccccdu; }
	// 294: v_rsq_f32_e32 v49, v11
	if (ex) { v49 = U(inversesqrt(flush(F(v11)))); }
	// 295: v_mul_f32_e32 v50, v49, v55
	if (ex) { float r0 = esc_fmul(F(v49), F(v55)); v50 = U(r0); }
	// 296: v_mul_f32_e32 v41, v49, v12
	if (ex) { float r0 = esc_fmul(F(v49), F(v12)); v41 = U(r0); }
	// 297: v_mul_f32_e32 v4, v49, v42
	if (ex) { float r0 = esc_fmul(F(v49), F(v42)); v4 = U(r0); }
	ex = ex && (F(s79) < F(v54)); // 298: v_cmpx_lt_f32_e32 s79, v54
	// 300: v_mac_f32_e64 v54, v54, -v6
	if (ex) { precise float r0 = F(v54) * (-F(v6)); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 301: s_load_dwordx2 vcc, s[62:63], 0xa0
	s106 = ubo(29);
	s107 = ubo(30);
	// 303: v_mad_f32 v45, vcc_hi, v10, -v10
	if (ex) { precise float r0 = F(s107) * F(v10); precise float r1 = r0 + (-F(v10)); v45 = U(r1); }
	// 304: v_mad_f32 v46, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v46 = U(r1); }
	// 305: v_mad_f32 v42, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v42 = U(r1); }
	// 306: v_mad_f32 v12, vcc_lo, v9, -v9
	if (ex) { precise float r0 = F(s106) * F(v9); precise float r1 = r0 + (-F(v9)); v12 = U(r1); }
	// 307: v_mad_f32 v45, v54, v45, v10
	if (ex) { precise float r0 = F(v54) * F(v45); precise float r1 = r0 + F(v10); v45 = U(r1); }
	// 308: v_mad_f32 v46, v54, v46, v7
	if (ex) { precise float r0 = F(v54) * F(v46); precise float r1 = r0 + F(v7); v46 = U(r1); }
	// 309: v_mad_f32 v47, v54, v42, v8
	if (ex) { precise float r0 = F(v54) * F(v42); precise float r1 = r0 + F(v8); v47 = U(r1); }
	// 310: v_mad_f32 v48, v54, v12, v9
	if (ex) { precise float r0 = F(v54) * F(v12); precise float r1 = r0 + F(v9); v48 = U(r1); }
	ex = m82; // 311: s_mov_b64 exec, s[82:83]
	// 312: v_sub_f32_e32 v12, v46, v7
	if (ex) { float r0 = esc_fsub(F(v46), F(v7)); v12 = U(r0); }
	// 313: v_sub_f32_e32 v42, v47, v8
	if (ex) { float r0 = esc_fsub(F(v47), F(v8)); v42 = U(r0); }
	// 314: v_sub_f32_e32 v46, v48, v9
	if (ex) { float r0 = esc_fsub(F(v48), F(v9)); v46 = U(r0); }
	// 315: v_sub_f32_e32 v45, v45, v10
	if (ex) { float r0 = esc_fsub(F(v45), F(v10)); v45 = U(r0); }
	// 316: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 317: v_mad_f32 v47, v44, v12, v7
	if (ex) { precise float r0 = F(v44) * F(v12); precise float r1 = r0 + F(v7); v47 = U(r1); }
	// 318: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 319: v_mad_f32 v13, v44, v46, v9
	if (ex) { precise float r0 = F(v44) * F(v46); precise float r1 = r0 + F(v9); v13 = U(r1); }
	// 320: v_mac_f32_e32 v8, v42, v44
	if (ex) { precise float r0 = F(v42) * F(v44); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 321: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 322: v_mac_f32_e32 v10, v45, v44
	if (ex) { precise float r0 = F(v45) * F(v44); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 323: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	ex = ex && (F(s79) < F(v38)); // 324: v_cmpx_lt_f32_e32 s79, v38
	// 326: s_load_dword vcc_lo, s[62:63], 0xcc
	s106 = ubo(31);
	// 327: s_load_dwordx4 s[0:3], s[62:63], 0xb0
	s0 = ubo(32);
	s1 = ubo(33);
	s2 = ubo(34);
	// 329: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 330: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 331: v_mov_b32_e32 v44, s1
	if (ex) { v44 = s1; }
	// 332: v_mov_b32_e32 v42, s2
	if (ex) { v42 = s2; }
	ex = m82; // 333: s_mov_b64 exec, s[82:83]
	m106 = m82; // 334: s_mov_b64 vcc, s[82:83]
	// 335: v_sub_f32_e32 v12, v12, v47
	if (ex) { float r0 = esc_fsub(F(v12), F(v47)); v12 = U(r0); }
	// 336: v_sub_f32_e32 v38, v44, v8
	if (ex) { float r0 = esc_fsub(F(v44), F(v8)); v38 = U(r0); }
	// 337: v_sub_f32_e32 v42, v42, v13
	if (ex) { float r0 = esc_fsub(F(v42), F(v13)); v42 = U(r0); }
	// 338: v_sub_f32_e32 v11, v11, v10
	if (ex) { float r0 = esc_fsub(F(v11), F(v10)); v11 = U(r0); }
	// 339: v_mad_f32 v44, -v6, v43, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v43); precise float r1 = r0 + F(v6); v44 = U(r1); }
	// 340: v_mac_f32_e32 v47, v12, v43
	if (ex) { precise float r0 = F(v12) * F(v43); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 341: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 342: v_mac_f32_e32 v8, v38, v43
	if (ex) { precise float r0 = F(v38) * F(v43); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 343: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 344: v_mac_f32_e32 v13, v42, v43
	if (ex) { precise float r0 = F(v42) * F(v43); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 345: v_mac_f32_e32 v10, v11, v43
	if (ex) { precise float r0 = F(v11) * F(v43); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 346: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (F(s79) < F(v33)); // 347: v_cmpx_lt_f32_e32 s79, v33
	// 349: s_load_dwordx4 s[0:3], s[62:63], 0xf0
	s0 = ubo(35);
	s1 = ubo(36);
	s2 = ubo(37);
	// 351: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 352: v_mov_b32_e32 v38, s1
	if (ex) { v38 = s1; }
	// 353: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 354: s_mov_b64 exec, vcc
	// 355: s_load_dword s18, s[60:61], 0x300
	s18 = ubo(38);
	// 356: v_sub_f32_e32 v12, v12, v47
	if (ex) { float r0 = esc_fsub(F(v12), F(v47)); v12 = U(r0); }
	// 357: v_sub_f32_e32 v33, v38, v8
	if (ex) { float r0 = esc_fsub(F(v38), F(v8)); v33 = U(r0); }
	// 358: v_sub_f32_e32 v43, v11, v13
	if (ex) { float r0 = esc_fsub(F(v11), F(v13)); v43 = U(r0); }
	// 359: v_sub_f32_e32 v11, 0x3f4ccccd, v10
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v10)); v11 = U(r0); }
	m106 = ex && (F(s80) > F(s79)); // 360: v_cmp_gt_f32_sdwa vcc, s80, s79 src0_sel:DWORD src1_sel:DWORD
	// 361: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 362: v_mad_f32 v42, v39, v33, v8
	if (ex) { precise float r0 = F(v39) * F(v33); precise float r1 = r0 + F(v8); v42 = U(r1); }
	// 363: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 364: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 365: v_mac_f32_e32 v47, v12, v39
	if (ex) { precise float r0 = F(v12) * F(v39); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 366: v_mac_f32_e32 v13, v43, v39
	if (ex) { precise float r0 = F(v43) * F(v39); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 367: v_mad_f32 v43, v39, v11, v10
	if (ex) { precise float r0 = F(v39) * F(v11); precise float r1 = r0 + F(v10); v43 = U(r1); }
	// 368: v_mac_f32_e64 v44, v39, -v44
	if (ex) { precise float r0 = F(v39) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	bool c368 = m106; // 369: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c368) {
		// 370: s_load_dwordx2 vcc, s[62:63], 0x138
		s106 = ubo(39);
		s107 = ubo(40);
		// 372: s_load_dword s16, s[62:63], 0x130
		s16 = ubo(41);
		// 374: v_mad_f32 v9, s18, vcc_lo, v14
		if (ex) { precise float r0 = F(s18) * F(s106); precise float r1 = r0 + F(v14); v9 = U(r1); }
		// 375: v_mad_f32 v10, s18, vcc_hi, v15
		if (ex) { precise float r0 = F(s18) * F(s107); precise float r1 = r0 + F(v15); v10 = U(r1); }
		// 376: image_sample v[6:8], v[14:15], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 377: v_mul_f32_sdwa v11, s78, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s78), F(s16)); v11 = U(r0); }
		// 378: image_sample v9, v[9:10], s[8:15], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 380: v_mul_f32_e32 v10, v11, v6
		if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v10 = U(r0); }
		// 382: v_mul_f32_e32 v6, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v6 = U(r0); }
		// 383: v_mul_f32_e32 v9, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
		// 384: v_mul_f32_e32 v7, v6, v7
		if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v7 = U(r0); }
		// 385: v_mul_f32_e32 v6, v6, v8
		if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v6 = U(r0); }
	}
	// 386: v_sub_f32_e32 v8, v9, v34
	if (ex) { float r0 = esc_fsub(F(v9), F(v34)); v8 = U(r0); }
	// 387: v_sub_f32_e32 v9, v7, v35
	if (ex) { float r0 = esc_fsub(F(v7), F(v35)); v9 = U(r0); }
	// 388: v_sub_f32_e32 v10, v6, v36
	if (ex) { float r0 = esc_fsub(F(v6), F(v36)); v10 = U(r0); }
	// 389: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 390: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 391: v_mad_f32 v45, v37, v8, v34
	if (ex) { precise float r0 = F(v37) * F(v8); precise float r1 = r0 + F(v34); v45 = U(r1); }
	// 392: v_mad_f32 v33, v37, v9, v35
	if (ex) { precise float r0 = F(v37) * F(v9); precise float r1 = r0 + F(v35); v33 = U(r1); }
	// 393: v_mad_f32 v46, v37, v10, v36
	if (ex) { precise float r0 = F(v37) * F(v10); precise float r1 = r0 + F(v36); v46 = U(r1); }
	// 394: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 395: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	m4 = ex; // 396: s_mov_b64 s[4:5], exec
	ex = ex && (F(s79) < F(v32)); // 397: v_cmpx_lt_f32_e32 s79, v32
	// 399: s_load_dword vcc_lo, s[62:63], 0x16c
	s106 = ubo(42);
	// 400: s_load_dwordx4 s[0:3], s[62:63], 0x150
	s0 = ubo(43);
	s1 = ubo(44);
	s2 = ubo(45);
	// 402: v_mov_b32_e32 v6, vcc_lo
	if (ex) { v6 = s106; }
	// 403: v_mov_b32_e32 v7, s0
	if (ex) { v7 = s0; }
	// 404: v_mov_b32_e32 v9, s1
	if (ex) { v9 = s1; }
	// 405: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m4; // 406: s_mov_b64 exec, s[4:5]
	s19 = 0x3f800000u; // 407: s_mov_b32 s19, 1.0
	// 408: v_mac_f32_e64 v50, v31, -v50
	if (ex) { precise float r0 = F(v31) * (-F(v50)); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 409: v_add_f32_e32 v11, v31, v4
	if (ex) { float r0 = esc_fadd(F(v31), F(v4)); v11 = U(r0); }
	// 410: v_mac_f32_e64 v41, v31, -v41
	if (ex) { precise float r0 = F(v31) * (-F(v41)); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 411: v_sub_f32_e32 v7, v7, v47
	if (ex) { float r0 = esc_fsub(F(v7), F(v47)); v7 = U(r0); }
	// 412: v_sub_f32_e32 v10, v9, v42
	if (ex) { float r0 = esc_fsub(F(v9), F(v42)); v10 = U(r0); }
	// 413: v_mul_f32_e32 v12, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v12 = U(r0); }
	// 414: v_mac_f32_e64 v11, v31, -v4
	if (ex) { precise float r0 = F(v31) * (-F(v4)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 415: v_sub_f32_e32 v4, v8, v13
	if (ex) { float r0 = esc_fsub(F(v8), F(v13)); v4 = U(r0); }
	// 416: v_sub_f32_e32 v6, v6, v43
	if (ex) { float r0 = esc_fsub(F(v6), F(v43)); v6 = U(r0); }
	m106 = ex && (F(s79) < F(v29)); // 417: v_cmp_lt_f32_e32 vcc, s79, v29
	// 418: v_mac_f32_e32 v12, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 419: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 420: v_mac_f32_e32 v47, v7, v31
	if (ex) { precise float r0 = F(v7) * F(v31); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 421: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 422: v_mac_f32_e32 v42, v10, v31
	if (ex) { precise float r0 = F(v10) * F(v31); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 423: v_mac_f32_e32 v12, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 424: v_mac_f32_e32 v13, v4, v31
	if (ex) { precise float r0 = F(v4) * F(v31); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 425: v_mac_f32_e32 v43, v6, v31
	if (ex) { precise float r0 = F(v6) * F(v31); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 426: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 427: v_mac_f32_e64 v44, v31, -v44
	if (ex) { precise float r0 = F(v31) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 428: v_mac_f32_e64 v40, v31, -v40
	if (ex) { precise float r0 = F(v31) * (-F(v40)); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 429: v_rsq_f32_e32 v31, v12
	if (ex) { v31 = U(inversesqrt(flush(F(v12)))); }
	// 430: v_mul_f32_e32 v34, v31, v50
	if (ex) { float r0 = esc_fmul(F(v31), F(v50)); v34 = U(r0); }
	// 431: v_mul_f32_e32 v32, v31, v41
	if (ex) { float r0 = esc_fmul(F(v31), F(v41)); v32 = U(r0); }
	// 432: v_mul_f32_e32 v31, v31, v11
	if (ex) { float r0 = esc_fmul(F(v31), F(v11)); v31 = U(r0); }
	bool c432 = subgroupAny(m106); // 433: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c432) {
		// 434: s_load_dwordx2 s[12:13], s[62:63], 0x1e0
		s12 = ubo(46);
		s13 = ubo(47);
		// 436: s_load_dwordx2 s[14:15], s[62:63], 0x1c0
		s14 = ubo(48);
		s15 = ubo(49);
		// 437: s_load_dwordx2 s[16:17], s[62:63], 0x1b0
		s16 = ubo(50);
		s17 = ubo(51);
		// 438: s_load_dword vcc_lo, s[62:63], 0x1b8
		s106 = ubo(52);
		// 439: s_load_dwordx4 s[8:11], s[62:63], 0x1a0
		s8 = ubo(53);
		s9 = ubo(54);
		s10 = ubo(55);
		// 440: s_load_dword s19, s[62:63], 0x1d0
		s19 = ubo(56);
		// 442: v_mad_f32 v6, s18, s12, v14
		if (ex) { precise float r0 = F(s18) * F(s12); precise float r1 = r0 + F(v14); v6 = U(r1); }
		// 443: v_mad_f32 v7, s18, s13, v15
		if (ex) { precise float r0 = F(s18) * F(s13); precise float r1 = r0 + F(v15); v7 = U(r1); }
		// 444: v_mul_f32_e32 v37, s14, v31
		if (ex) { float r0 = esc_fmul(F(s14), F(v31)); v37 = U(r0); }
		// 445: v_sub_f32_sdwa v36, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v36 = U(r0); }
		// 446: v_mul_f32_sdwa v15, s78, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s78), F(s8)); v15 = U(r0); }
		// 447: v_mul_f32_sdwa v14, s78, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s78), F(s9)); v14 = U(r0); }
		// 448: image_sample v[6:7], v[6:7], s[0:7], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 449: v_mul_f32_sdwa v35, s78, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s78), F(s10)); v35 = U(r0); }
		// 450: v_rcp_f32_e32 v36, v36
		if (ex) { v36 = U((1.0 / flush(F(v36)))); }
		// 452: v_mad_f32 v38, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 453: v_mad_f32 v7, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
		// 454: v_mul_f32_e32 v6, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v6 = U(r0); }
		// 455: v_mac_f32_e32 v6, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 456: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 457: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 458: v_sqrt_f32_e32 v6, v6
		if (ex) { v6 = U(sqrt(flush(F(v6)))); }
		// 459: v_mul_f32_e32 v11, v6, v34
		if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v11 = U(r0); }
		// 460: v_mul_f32_e32 v12, v6, v32
		if (ex) { float r0 = esc_fmul(F(v6), F(v32)); v12 = U(r0); }
		// 461: v_madak_f32 v6, v6, v31, 0x358637bd
		if (ex) { precise float r0 = F(v6) * F(v31); precise float r1 = r0 + F(0x358637bdu); v6 = U(r1); }
		// 462: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 463: v_mac_f32_e32 v12, v7, v37
		if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 464: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 465: v_mac_f32_e32 v37, v12, v12
		if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 466: v_mac_f32_e32 v37, v6, v6
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 467: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 468: v_mul_f32_e32 v39, s15, v37
		if (ex) { float r0 = esc_fmul(F(s15), F(v37)); v39 = U(r0); }
		// 469: v_mad_f32 v6, v6, v37, -1.0
		if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 470: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 471: v_mul_f32_e32 v7, v39, v12
		if (ex) { float r0 = esc_fmul(F(v39), F(v12)); v7 = U(r0); }
		// 472: v_mad_f32 v6, s15, v6, 1.0
		if (ex) { precise float r0 = F(s15) * F(v6); precise float r1 = r0 + F(0x3f800000u); v6 = U(r1); }
		// 473: v_mul_f32_e32 v39, v22, v37
		if (ex) { float r0 = esc_fmul(F(v22), F(v37)); v39 = U(r0); }
		// 474: v_mul_f32_e32 v38, v21, v37
		if (ex) { float r0 = esc_fmul(F(v21), F(v37)); v38 = U(r0); }
		// 475: v_mul_f32_e32 v11, v17, v37
		if (ex) { float r0 = esc_fmul(F(v17), F(v37)); v11 = U(r0); }
		// 476: v_mad_f32 v12, v30, v7, v39
		if (ex) { precise float r0 = F(v30) * F(v7); precise float r1 = r0 + F(v39); v12 = U(r1); }
		// 477: v_mad_f32 v39, v27, v7, v38
		if (ex) { precise float r0 = F(v27) * F(v7); precise float r1 = r0 + F(v38); v39 = U(r1); }
		// 478: v_mac_f32_e32 v11, v7, v28
		if (ex) { precise float r0 = F(v7) * F(v28); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 479: v_mac_f32_e32 v12, v6, v18
		if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 480: v_mac_f32_e32 v39, v6, v19
		if (ex) { precise float r0 = F(v6) * F(v19); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 481: v_mac_f32_e32 v11, v6, v20
		if (ex) { precise float r0 = F(v6) * F(v20); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 482: v_mul_f32_e32 v6, v12, v12
		if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v6 = U(r0); }
		// 483: v_mul_f32_e32 v7, v12, v25
		if (ex) { float r0 = esc_fmul(F(v12), F(v25)); v7 = U(r0); }
		// 484: v_mac_f32_e32 v6, v39, v39
		if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 485: v_mac_f32_e32 v7, v26, v39
		if (ex) { precise float r0 = F(v26) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 486: v_mad_f32 v25, v11, v11, v6
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v6); v25 = U(r1); }
		// 487: v_mad_f32 v6, v11, v24, v7
		if (ex) { precise float r0 = F(v11) * F(v24); precise float r1 = r0 + F(v7); v6 = U(r1); }
		// 488: v_rsq_f32_e32 v7, v25
		if (ex) { v7 = U(inversesqrt(flush(F(v25)))); }
		// 489: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 490: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 491: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 492: v_mul_f32_e32 v6, s16, v6
		if (ex) { float r0 = esc_fmul(F(s16), F(v6)); v6 = U(r0); }
		// 493: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 494: v_add_f32_sdwa v6, -s17, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v6))); v6 = U(r0); }
		// 495: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 496: v_mul_f32_sdwa v7, v36, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v36), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 497: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 498: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 499: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 500: v_mul_f32_e32 v7, v15, v6
		if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v7 = U(r0); }
		// 501: v_mul_f32_e32 v36, v14, v6
		if (ex) { float r0 = esc_fmul(F(v14), F(v6)); v36 = U(r0); }
		// 502: v_mul_f32_e32 v6, v35, v6
		if (ex) { float r0 = esc_fmul(F(v35), F(v6)); v6 = U(r0); }
	}
	// 503: v_mul_f32_e32 v15, v22, v34
	if (ex) { float r0 = esc_fmul(F(v22), F(v34)); v15 = U(r0); }
	// 504: v_mul_f32_e32 v24, v21, v34
	if (ex) { float r0 = esc_fmul(F(v21), F(v34)); v24 = U(r0); }
	// 505: v_mul_f32_e32 v17, v17, v34
	if (ex) { float r0 = esc_fmul(F(v17), F(v34)); v17 = U(r0); }
	// 506: v_interp_p1_f32_e32 v22, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 507: v_interp_p1_f32_e32 v14, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 508: v_mad_f32 v21, v30, v32, v15
	if (ex) { precise float r0 = F(v30) * F(v32); precise float r1 = r0 + F(v15); v21 = U(r1); }
	// 509: v_mac_f32_e32 v24, v32, v27
	if (ex) { precise float r0 = F(v32) * F(v27); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 510: v_mac_f32_e32 v17, v32, v28
	if (ex) { precise float r0 = F(v32) * F(v28); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v22 = iattr(0, 2); // 511: v_interp_p2_f32_e32 v22, v1, attr0.z
	// 512: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 513: v_mac_f32_e32 v21, v31, v18
	if (ex) { precise float r0 = F(v31) * F(v18); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 514: v_mad_f32 v15, v19, v31, v24
	if (ex) { precise float r0 = F(v19) * F(v31); precise float r1 = r0 + F(v24); v15 = U(r1); }
	// 515: v_mac_f32_e32 v17, v31, v20
	if (ex) { precise float r0 = F(v31) * F(v20); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 516: v_rcp_f32_e32 v22, v22
	if (ex) { v22 = U((1.0 / flush(F(v22)))); }
	if (ex) v14 = iattr(0, 1); // 517: v_interp_p2_f32_e32 v14, v1, attr0.y
	// 518: v_mul_f32_e32 v25, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v25 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 519: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 520: v_mad_f32 v1, v5, s19, -v5
	if (ex) { precise float r0 = F(v5) * F(s19); precise float r1 = r0 + (-F(v5)); v1 = U(r1); }
	// 521: s_load_dword vcc_lo, s[62:63], 0x20
	s106 = ubo(57);
	// 522: v_mul_f32_e32 v24, v22, v14
	if (ex) { float r0 = esc_fmul(F(v22), F(v14)); v24 = U(r0); }
	// 523: v_mac_f32_e32 v25, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 524: v_mul_f32_e32 v0, v22, v0
	if (ex) { float r0 = esc_fmul(F(v22), F(v0)); v0 = U(r0); }
	// 525: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(58);
	s1 = ubo(59);
	// 526: v_mad_f32 v14, v23, v1, v5
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v5); v14 = U(r1); }
	// 527: v_mad_f32 v1, -0.5, v24, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 528: v_mac_f32_e32 v25, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 529: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 530: v_mac_f32_e32 v45, v23, v7
	if (ex) { precise float r0 = F(v23) * F(v7); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 531: v_mac_f32_e32 v33, v23, v36
	if (ex) { precise float r0 = F(v23) * F(v36); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 533: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 534: v_rsq_f32_e32 v7, v25
	if (ex) { v7 = U(inversesqrt(flush(F(v25)))); }
	// 535: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 536: v_mac_f32_e32 v46, v23, v6
	if (ex) { precise float r0 = F(v23) * F(v6); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 537: v_mul_f32_sdwa v6, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m2 = ex; // 538: s_mov_b64 s[2:3], exec
	// 539: v_mul_f32_e32 v12, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v12 = U(r0); }
	// 540: v_mul_f32_e32 v21, v7, v17
	if (ex) { float r0 = esc_fmul(F(v7), F(v17)); v21 = U(r0); }
	// 541: v_mul_f32_e32 v11, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v11 = U(r0); }
	// 542: v_mad_f32 v2, |v7|, |v15|, |v12|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v15)); precise float r1 = r0 + abs(F(v12)); v2 = U(r1); }
	// 543: v_mac_f32_e64 v2, |v17|, |v7|
	if (ex) { precise float r0 = abs(F(v17)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 544: v_rcp_f32_e32 v7, v2
	if (ex) { v7 = U((1.0 / flush(F(v2)))); }
	// 545: v_mul_f32_e32 v15, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v15 = U(r0); }
	// 546: v_mul_f32_e32 v12, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v12 = U(r0); }
	// 547: v_mul_f32_e32 v11, v7, v11
	if (ex) { float r0 = esc_fmul(F(v7), F(v11)); v11 = U(r0); }
	// 548: v_mov_b32_e32 v7, v12
	if (ex) { v7 = v12; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 549: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 551: v_cmp_le_f32_e32 vcc, 0, v12
	// 552: v_add_f32_sdwa v7, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v7 = U(r0); }
	// 553: v_add_f32_sdwa v12, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v12 = U(r0); }
	// 554: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 555: v_cmp_le_f32_e32 vcc, 0, v11
	// 556: v_cndmask_b32_sdwa v11, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v12))) : v12); }
	ex = m2; // 557: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 558: s_bfm_b32 vcc_lo, 4, 20
	// 559: v_max_f32_sdwa v12, 0, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v16)), 0.0, 1.0); v12 = U(cl); }
	// 560: v_max_f32_sdwa v16, 0, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v44)), 0.0, 1.0); v16 = U(cl); }
	// 561: v_fma_f32 v15, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 562: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 563: v_log_f32_sdwa v11, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v42))))); }
	// 564: v_mad_f32 v10, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 565: v_mad_f32 v21, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 566: v_mad_f32 v17, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 567: v_mul_f32_e32 v15, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v15 = U(r0); }
	// 568: v_add_f32_sdwa v12, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v12 = U(r0); }
	// 569: v_cvt_u32_f32_e32 v16, v10
	if (ex) { v16 = cvt_u32(F(v10)); }
	// 570: v_cvt_u32_f32_e32 v10, v21
	if (ex) { v10 = cvt_u32(F(v21)); }
	// 571: v_cvt_u32_f32_e32 v13, v17
	if (ex) { v13 = cvt_u32(F(v17)); }
	// 572: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 573: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 574: v_lshl_or_b32 v21, v16, 4, 1
	if (ex) { v21 = ((v16 << (0x00000004u & 31u)) | 0x00000001u); }
	// 575: v_mul_f32_e32 v17, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v17 = U(r0); }
	// 576: v_mul_f32_e32 v14, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v14 = U(r0); }
	// 577: v_log_f32_sdwa v9, |v47| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v47))))); }
	// 578: v_add_f32_sdwa v16, v12, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v20))); v16 = U(r0); }
	// 579: v_and_b32_e32 v21, 0xfffff0ff, v21
	if (ex) { v21 = (0xfffff0ffu & v21); }
	// 580: v_and_b32_e32 v11, 0xfff, v13
	if (ex) { v11 = (0x00000fffu & v13); }
	// 581: v_mad_f32 v12, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 582: v_mul_f32_e32 v7, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v7 = U(r0); }
	// 583: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 584: v_lshl_or_b32 v15, v10, 8, v21
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v21); }
	// 585: v_exp_f32_e32 v10, v14
	if (ex) { v10 = U(exp2(flush(F(v14)))); }
	// 586: v_mul_f32_e32 v14, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v14 = U(r0); }
	// 587: v_rcp_f32_e32 v9, v16
	if (ex) { v9 = U((1.0 / flush(F(v16)))); }
	// 588: v_max_f32_sdwa v8, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v8 = U(cl); }
	// 589: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 590: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 591: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 592: v_max_f32_sdwa v4, 0, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v43)), 0.0, 1.0); v4 = U(cl); }
	// 593: v_cvt_pk_u8_f32 v7, v7, 2, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v13); }
	// 594: v_mul_f32_e32 v13, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v13 = U(r0); }
	// 595: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 596: v_mul_f32_e32 v10, v9, v20
	if (ex) { float r0 = esc_fmul(F(v9), F(v20)); v10 = U(r0); }
	// 597: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 598: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 599: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 600: v_mul_f32_e32 v16, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v16 = U(r0); }
	// 601: v_cvt_pk_u8_f32 v13, v13, 1, v7
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v7); }
	// 602: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 603: v_mul_f32_e32 v12, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v12 = U(r0); }
	// 604: v_cvt_pk_u8_f32 v4, v8, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v15); }
	// 605: v_cvt_pk_u8_f32 v7, v16, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v16), 0x00000003u, v11); }
	// 606: v_mul_f32_e32 v9, v9, v19
	if (ex) { float r0 = esc_fmul(F(v9), F(v19)); v9 = U(r0); }
	// 607: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 608: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 609: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 611: v_cmp_le_f32_e32 vcc, 0, v12
	// 612: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 613: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 614: v_cmp_le_f32_e32 vcc, 0, v9
	// 615: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 616: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 617: s_mov_b64 exec, s[2:3]
	// 618: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 619: v_mul_f32_e32 v5, 0x3a83126f, v33
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v33)); v5 = U(r0); }
	// 620: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 621: v_mul_f32_e32 v3, 0x3a83126f, v46
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v46)); v3 = U(r0); }
	// 622: v_max_f32_sdwa v11, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v11 = U(cl); }
	// 623: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 624: v_mul_f32_e32 v6, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v6 = U(r0); }
	// 625: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 626: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 627: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 628: v_cvt_pkrtz_f16_f32_e32 v1, v6, v5
	if (ex) { v1 = pkrtz(F(v6), F(v5)); }
	// 629: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 630: v_cvt_u32_f32_e32 v6, v2
	if (ex) { v6 = cvt_u32(F(v2)); }
	// 631: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 632: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 633: v_lshlrev_b32_sdwa v3, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 634: v_and_or_b32 v3, 0xff, v6, v3
	if (ex) { v3 = ((0x000000ffu & v6) | v3); }
	// 635: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 636: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m64; // 637: s_mov_b64 exec, s[64:65]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 638: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 639: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 640: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 641: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 642: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 643: exp mrt5 v1, v1, v2, v2 done compr
}
