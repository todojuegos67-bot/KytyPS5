// GENERADO por tools/rn/escena/gen.py desde c345553b8e046eac (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s85 = 0x3d4ccccdu; // 4: s_mov_b32 s85, 0x3d4ccccd
	// 6: s_load_dwordx2 s[74:75], s[64:65], 0x188
	s74 = ubo(0);
	s75 = ubo(1);
	// 9: s_load_dwordx2 s[70:71], s[64:65], 0x124
	s70 = ubo(2);
	s71 = ubo(3);
	// 11: s_load_dwordx2 s[72:73], s[64:65], 0xe8
	s72 = ubo(4);
	s73 = ubo(5);
	// 13: s_load_dwordx2 s[76:77], s[64:65], 0x200
	s76 = ubo(6);
	s77 = ubo(7);
	// 14: s_load_dword s84, s[64:65], 0xa0
	s84 = ubo(8);
	// 16: s_load_dword s82, s[64:65], 0x40
	s82 = ubo(9);
	// 17: s_load_dword s83, s[64:65], 0x150
	s83 = ubo(10);
	// 18: s_load_dwordx4 s[0:3], s[64:65], 0x50
	s0 = ubo(11);
	s1 = ubo(12);
	s2 = ubo(13);
	m66 = ex; // 19: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 20: s_wqm_b64 exec, exec
	if (ex) v8 = imov(3, 3, 2); // 23: v_interp_mov_f32_e32 v8, p0, attr3.w
	if (ex) v6 = imov(3, 3, 0); // 24: v_interp_mov_f32_e32 v6, p10, attr3.w
	// 25: v_max_f32_sdwa v18, s85, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = U(fmax_e(F(s85), F(s74))); }
	if (ex) v14 = imov(3, 3, 1); // 26: v_interp_mov_f32_e32 v14, p20, attr3.w
	if (ex) v12 = imov(1, 3, 0); // 27: v_interp_mov_f32_e32 v12, p10, attr1.w
	if (ex) v10 = imov(3, 2, 2); // 28: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 29: v_fma_mix_f32 v15, 1.0, v6, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v8))); v15 = U(r0); }
	if (ex) v4 = imov(3, 2, 0); // 30: v_interp_mov_f32_e32 v4, p10, attr3.z
	if (ex) v30 = imov(1, 2, 2); // 31: v_interp_mov_f32_e32 v30, p0, attr1.z
	if (ex) v32 = imov(1, 2, 0); // 32: v_interp_mov_f32_e32 v32, p10, attr1.z
	if (ex) v5 = imov(3, 2, 1); // 33: v_interp_mov_f32_e32 v5, p20, attr3.z
	if (ex) v9 = imov(3, 1, 0); // 34: v_interp_mov_f32_e32 v9, p10, attr3.y
	// 35: v_fma_mix_f32 v17, 1.0, v4, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v10))); v17 = U(r0); }
	if (ex) v31 = imov(1, 2, 1); // 36: v_interp_mov_f32_e32 v31, p20, attr1.z
	// 37: v_fma_mix_f32 v6, 1.0, v4, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v10 >> 16u)))); v6 = U(r0); }
	if (ex) v13 = imov(3, 0, 2); // 38: v_interp_mov_f32_e32 v13, p0, attr3.x
	// 39: v_fma_mix_f32 v7, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v7 = U(r0); }
	if (ex) v16 = imov(3, 0, 1); // 40: v_interp_mov_f32_e32 v16, p20, attr3.x
	// 41: v_fma_mix_f32 v4, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v4 = U(r0); }
	if (ex) v5 = imov(3, 0, 0); // 42: v_interp_mov_f32_e32 v5, p10, attr3.x
	// 43: v_fma_mix_f32 v11, v0, v6, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v10 >> 16u))); v11 = U(r0); }
	// 44: v_fma_mix_f32 v22, v0, v15, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v8)); v22 = U(r0); }
	if (ex) v15 = imov(1, 3, 2); // 45: v_interp_mov_f32_e32 v15, p0, attr1.w
	// 47: v_fma_mix_f32 v6, 1.0, v5, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v13))); v6 = U(r0); }
	// 48: v_fma_mix_f32 v5, 1.0, v5, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v13 >> 16u)))); v5 = U(r0); }
	// 49: v_mac_f32_e32 v11, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 50: v_fma_mix_f32 v20, 1.0, v12, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v15 >> 16u)))); v20 = U(r0); }
	// 51: v_fma_mix_f32 v7, 1.0, v16, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v13))); v7 = U(r0); }
	// 52: v_fma_mix_f32 v6, v0, v6, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v13)); v6 = U(r0); }
	// 53: v_fma_mix_f32 v5, v0, v5, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v13 >> 16u))); v5 = U(r0); }
	// 54: s_load_dword vcc_lo, s[64:65], 0x88
	s106 = ubo(14);
	// 55: v_fma_mix_f32 v13, 1.0, v16, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v13 >> 16u)))); v13 = U(r0); }
	// 56: s_load_dword vcc_hi, s[64:65], 0x178
	s107 = ubo(15);
	// 57: s_load_dwordx2 s[78:79], s[68:69], 0x6b4
	s78 = ubo(16);
	s79 = ubo(17);
	// 58: v_rcp_f32_e32 v35, v18
	if (ex) { v35 = U((1.0 / flush(F(v18)))); }
	// 59: v_fma_mix_f32 v18, 1.0, v14, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v8))); v18 = U(r0); }
	if (ex) v14 = imov(3, 1, 2); // 60: v_interp_mov_f32_e32 v14, p0, attr3.y
	// 62: v_rcp_f32_e32 v39, vcc_hi
	if (ex) { v39 = U((1.0 / flush(F(s107)))); }
	// 63: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 64: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(18);
	// 65: v_mac_f32_e32 v22, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 66: v_fma_mix_f32 v18, 1.0, v12, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v15))); v18 = U(r0); }
	// 67: v_fma_mix_f32 v19, 1.0, v9, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v14 >> 16u)))); v19 = U(r0); }
	// 69: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	// 70: s_load_dword vcc_lo, s[64:65], 0x118
	s106 = ubo(19);
	m80 = ex && (F(s79) >= F(0x00000000u)); // 71: v_cmp_ge_f32_sdwa s[80:81], s79, 0 src0_sel:DWORD src1_sel:DWORD
	// 72: v_fma_mix_f32 v21, v0, v18, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v15)); v21 = U(r0); }
	// 74: v_rcp_f32_e32 v40, vcc_lo
	if (ex) { v40 = U((1.0 / flush(F(s106)))); }
	// 75: v_fma_mix_f32 v18, 1.0, v9, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v14))); v18 = U(r0); }
	// 76: v_fma_mix_f32 v23, v0, v17, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v10)); v23 = U(r0); }
	if (ex) v17 = imov(1, 3, 1); // 77: v_interp_mov_f32_e32 v17, p20, attr1.w
	// 78: v_max_f32_sdwa v10, s85, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = U(fmax_e(F(s85), F(s70))); }
	// 79: s_load_dword vcc_lo, s[64:65], 0x1ec
	s106 = ubo(20);
	// 80: v_fma_mix_f32 v25, v0, v19, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v14 >> 16u))); v25 = U(r0); }
	// 81: v_fma_mix_f32 v26, v0, v18, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v14)); v26 = U(r0); }
	// 82: v_fma_mix_f32 v12, 1.0, v17, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v15))); v12 = U(r0); }
	// 83: v_fma_mix_f32 v8, 1.0, v17, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v15 >> 16u)))); v8 = U(r0); }
	if (ex) v17 = imov(3, 1, 1); // 84: v_interp_mov_f32_e32 v17, p20, attr3.y
	// 85: v_rcp_f32_e32 v54, v10
	if (ex) { v54 = U((1.0 / flush(F(v10)))); }
	// 86: v_fma_mix_f32 v24, v0, v20, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v15 >> 16u))); v24 = U(r0); }
	// 87: v_fma_mix_f32 v15, 1.0, v31, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v30 >> 16u)))); v15 = U(r0); }
	// 88: v_mad_f32 v20, v1, v12, v21
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v21); v20 = U(r1); }
	// 89: v_fma_mix_f32 v21, 1.0, v32, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v30 >> 16u)))); v21 = U(r0); }
	// 90: image_sample v[11:12], [v11, v22], s[12:19], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v11), F(v22))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); } }
	// 91: v_fma_mix_f32 v16, 1.0, v17, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v14 >> 16u)))); v16 = U(r0); }
	// 92: v_fma_mix_f32 v17, 1.0, v17, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v14))); v17 = U(r0); }
	// 93: v_max_f32_sdwa v14, s85, s72 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = U(fmax_e(F(s85), F(s72))); }
	// 94: v_fma_mix_f32 v19, v0, v21, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v30 >> 16u))); v19 = U(r0); }
	m12 = ex && (F(s78) >= F(0x00000000u)); // 95: v_cmp_ge_f32_sdwa s[12:13], s78, 0 src0_sel:DWORD src1_sel:DWORD
	// 96: v_mad_f32 v21, v1, v7, v6
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v6); v21 = U(r1); }
	// 97: v_mad_f32 v22, v1, v13, v5
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v5); v22 = U(r1); }
	// 99: v_rcp_f32_e32 v13, vcc_lo
	if (ex) { v13 = U((1.0 / flush(F(s106)))); }
	// 100: v_mac_f32_e32 v19, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	m106 = ex && !(F(s83) <= F(s82)); // 101: v_cmp_nle_f32_sdwa vcc, s83, s82 src0_sel:DWORD src1_sel:DWORD
	// 102: v_rcp_f32_e32 v48, v14
	if (ex) { v48 = U((1.0 / flush(F(v14)))); }
	// 103: v_mac_f32_e32 v23, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 104: v_mac_f32_e32 v25, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 105: image_sample v[4:7], v[19:20], s[4:11], s[60:63] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 106: image_sample v[14:16], v[19:20], s[36:43], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v20))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 107: image_sample v44, v[19:20], s[28:35], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v19), F(v20))); if (ex) { v44 = U(r[0]); } }
	// 108: v_mac_f32_e32 v26, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 109: v_mul_f32_sdwa v17, s76, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s76), F(v13)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 110: v_mac_f32_e32 v24, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 111: image_sample v[8:10], v[19:20], s[44:51], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v19), F(v20))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 112: v_mul_f32_e32 v27, v21, v23
	if (ex) { float r0 = esc_fmul(F(v21), F(v23)); v27 = U(r0); }
	if (ex) v13 = imov(2, 0, 2); // 113: v_interp_mov_f32_e32 v13, p0, attr2.x
	// 114: v_mul_f32_e32 v33, s77, v17
	if (ex) { float r0 = esc_fmul(F(s77), F(v17)); v33 = U(r0); }
	// 115: image_sample v[17:18], v[19:20], s[20:27], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v19), F(v20))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	// 116: v_mul_f32_e32 v29, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v29 = U(r0); }
	// 117: v_mul_f32_e32 v34, v24, v25
	if (ex) { float r0 = esc_fmul(F(v24), F(v25)); v34 = U(r0); }
	// 118: v_cvt_f32_i32_e32 v13, v13
	if (ex) { v13 = U(float(int(v13))); }
	// 119: v_mac_f32_e64 v27, -v22, v25
	if (ex) { precise float r0 = (-F(v22)) * F(v25); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 120: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 121: v_mac_f32_e64 v29, -v24, v23
	if (ex) { precise float r0 = (-F(v24)) * F(v23); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 122: v_mac_f32_e64 v34, -v21, v26
	if (ex) { precise float r0 = (-F(v21)) * F(v26); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 123: v_mov_b32_e32 v42, 1.0
	if (ex) { v42 = 0x3f800000u; }
	// 124: v_mul_f32_e32 v27, v13, v27
	if (ex) { float r0 = esc_fmul(F(v13), F(v27)); v27 = U(r0); }
	// 125: v_mov_b32_e32 v41, 0x3f4ccccd
	if (ex) { v41 = 0x3f4ccccdu; }
	// 126: v_mul_f32_e32 v28, v13, v29
	if (ex) { float r0 = esc_fmul(F(v13), F(v29)); v28 = U(r0); }
	// 127: v_mul_f32_e32 v29, v13, v34
	if (ex) { float r0 = esc_fmul(F(v13), F(v34)); v29 = U(r0); }
	// 128: v_cndmask_b32_sdwa v34, 0, s83, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s83 : 0x00000000u); }
	// 129: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 130: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 131: v_mov_b32_e32 v50, 0
	if (ex) { v50 = 0x00000000u; }
	// 132: v_mov_b32_e32 v52, 1.0
	if (ex) { v52 = 0x3f800000u; }
	// 133: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 134: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 135: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	m86 = ex; // 136: s_mov_b64 s[86:87], exec
	// 138: v_cndmask_b32_e64 v12, v12, s78, s[12:13]
	if (ex) { v12 = (m12 ? s78 : v12); }
	// 139: v_cndmask_b32_e64 v36, v11, s79, s[80:81]
	if (ex) { v36 = (m80 ? s79 : v11); }
	// 141: v_mad_f32 v5, 2.0, s71, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 142: v_mad_f32 v11, 2.0, s84, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s84); precise float r1 = r0 + F(v4); v11 = U(r1); }
	// 143: v_mad_f32 v4, 2.0, s73, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s73); precise float r1 = r0 + F(v6); v4 = U(r1); }
	// 144: v_mad_f32 v6, 2.0, s75, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v7); v6 = U(r1); }
	// 146: v_mul_f32_e32 v55, s0, v14
	if (ex) { float r0 = esc_fmul(F(s0), F(v14)); v55 = U(r0); }
	// 147: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 148: v_add_f32_e32 v7, -1.0, v11
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); v7 = U(r0); }
	// 149: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 150: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 152: v_mad_f32 v51, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v51 = U(r1); }
	// 153: v_mad_f32 v53, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v53 = U(r1); }
	// 154: v_mul_f32_sdwa v9, v40, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v40), F(v5)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 155: v_mul_f32_sdwa v5, v38, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 156: v_mul_f32_sdwa v6, v39, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v39), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 157: v_mul_f32_sdwa v8, v37, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v7)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 158: v_mul_f32_e32 v7, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v7 = U(r0); }
	// 159: v_mul_f32_e32 v15, s1, v15
	if (ex) { float r0 = esc_fmul(F(s1), F(v15)); v15 = U(r0); }
	// 160: v_add_f32_e32 v5, s72, v5
	if (ex) { float r0 = esc_fadd(F(s72), F(v5)); v5 = U(r0); }
	// 161: v_add_f32_e32 v4, s74, v6
	if (ex) { float r0 = esc_fadd(F(s74), F(v6)); v4 = U(r0); }
	// 162: v_add_f32_e32 v6, s70, v9
	if (ex) { float r0 = esc_fadd(F(s70), F(v9)); v6 = U(r0); }
	// 163: v_mac_f32_e32 v7, v53, v53
	if (ex) { precise float r0 = F(v53) * F(v53); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 164: v_mul_f32_e32 v11, v12, v8
	if (ex) { float r0 = esc_fmul(F(v12), F(v8)); v11 = U(r0); }
	// 165: v_add_f32_sdwa v8, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 166: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 167: v_add_f32_sdwa v6, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 168: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 169: v_mul_f32_e32 v38, s2, v16
	if (ex) { float r0 = esc_fmul(F(s2), F(v16)); v38 = U(r0); }
	// 170: v_mul_f32_e32 v16, v35, v4
	if (ex) { float r0 = esc_fmul(F(v35), F(v4)); v16 = U(r0); }
	// 171: v_mul_f32_e32 v5, v54, v6
	if (ex) { float r0 = esc_fmul(F(v54), F(v6)); v5 = U(r0); }
	// 172: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	m106 = ex && !(F(v5) <= F(s82)); // 173: v_cmp_nle_f32_sdwa vcc, v5, s82 src0_sel:DWORD src1_sel:DWORD
	// 174: v_sqrt_f32_e32 v54, v7
	if (ex) { v54 = U(sqrt(flush(F(v7)))); }
	// 175: v_mul_f32_e32 v7, v48, v8
	if (ex) { float r0 = esc_fmul(F(v48), F(v8)); v7 = U(r0); }
	// 176: v_cndmask_b32_e32 v4, 0, v5, vcc
	if (ex) { v4 = (m106 ? v5 : 0x00000000u); }
	m106 = ex && !(F(v16) <= F(s82)); // 177: v_cmp_nle_f32_sdwa vcc, v16, s82 src0_sel:DWORD src1_sel:DWORD
	// 178: v_cndmask_b32_e32 v14, 0, v16, vcc
	if (ex) { v14 = (m106 ? v16 : 0x00000000u); }
	m106 = ex && !(F(v11) <= F(s82)); // 179: v_cmp_nle_f32_sdwa vcc, v11, s82 src0_sel:DWORD src1_sel:DWORD
	// 180: v_cndmask_b32_e32 v39, 0, v11, vcc
	if (ex) { v39 = (m106 ? v11 : 0x00000000u); }
	m106 = ex && !(F(v36) <= F(s82)); // 181: v_cmp_nle_f32_sdwa vcc, v36, s82 src0_sel:DWORD src1_sel:DWORD
	// 182: v_cndmask_b32_e32 v8, 0, v36, vcc
	if (ex) { v8 = (m106 ? v36 : 0x00000000u); }
	m106 = ex && !(F(v7) <= F(s82)); // 183: v_cmp_nle_f32_sdwa vcc, v7, s82 src0_sel:DWORD src1_sel:DWORD
	// 184: v_cndmask_b32_e32 v6, 0, v7, vcc
	if (ex) { v6 = (m106 ? v7 : 0x00000000u); }
	m106 = ex && !(F(v33) <= F(s82)); // 185: v_cmp_nle_f32_sdwa vcc, v33, s82 src0_sel:DWORD src1_sel:DWORD
	// 186: v_cndmask_b32_e32 v9, 0, v33, vcc
	if (ex) { v9 = (m106 ? v33 : 0x00000000u); }
	// 187: s_load_dword vcc_lo, s[64:65], 0x60
	s106 = ubo(21);
	// 189: v_mul_f32_e32 v40, vcc_lo, v44
	if (ex) { float r0 = esc_fmul(F(s106), F(v44)); v40 = U(r0); }
	ex = ex && (F(s82) < F(v11)); // 190: v_cmpx_lt_f32_e32 s82, v11
	// 192: s_load_dwordx4 s[8:11], s[64:65], 0x70
	s8 = ubo(22);
	s9 = ubo(23);
	s10 = ubo(24);
	// 193: s_load_dwordx2 s[12:13], s[64:65], 0x8c
	s12 = ubo(25);
	s13 = ubo(26);
	// 194: s_load_dword vcc_lo, s[64:65], 0x94
	s106 = ubo(27);
	// 197: image_sample v[11:13], v[19:20], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 198: v_mov_b32_e32 v46, s13
	if (ex) { v46 = s13; }
	// 199: v_mov_b32_e32 v42, vcc_lo
	if (ex) { v42 = s106; }
	// 200: v_mov_b32_e32 v41, s12
	if (ex) { v41 = s12; }
	// 201: v_mov_b32_e32 v47, s8
	if (ex) { v47 = s8; }
	// 202: v_mov_b32_e32 v43, s9
	if (ex) { v43 = s9; }
	// 203: v_mov_b32_e32 v45, s10
	if (ex) { v45 = s10; }
	// 205: v_mad_f32 v49, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 206: v_mad_f32 v50, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v50 = U(r1); }
	// 207: v_mul_f32_e32 v11, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v11 = U(r0); }
	// 208: v_mac_f32_e32 v11, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 209: v_sub_f32_e32 v11, 1.0, v11
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v11)); v11 = U(r0); }
	// 210: v_max_f32_e32 v11, 0, v11
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v11))); }
	// 211: v_sqrt_f32_e32 v52, v11
	if (ex) { v52 = U(sqrt(flush(F(v11)))); }
	ex = m86; // 212: s_mov_b64 exec, s[86:87]
	// 213: v_sub_f32_e32 v35, v49, v51
	if (ex) { float r0 = esc_fsub(F(v49), F(v51)); v35 = U(r0); }
	// 214: v_sub_f32_e32 v48, v50, v53
	if (ex) { float r0 = esc_fsub(F(v50), F(v53)); v48 = U(r0); }
	// 215: v_sub_f32_e32 v49, v52, v54
	if (ex) { float r0 = esc_fsub(F(v52), F(v54)); v49 = U(r0); }
	// 216: v_sub_f32_e32 v12, v47, v55
	if (ex) { float r0 = esc_fsub(F(v47), F(v55)); v12 = U(r0); }
	// 217: v_sub_f32_e32 v42, v42, v40
	if (ex) { float r0 = esc_fsub(F(v42), F(v40)); v42 = U(r0); }
	// 218: v_mac_f32_e32 v51, v35, v39
	if (ex) { precise float r0 = F(v35) * F(v39); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 219: v_mac_f32_e32 v53, v48, v39
	if (ex) { precise float r0 = F(v48) * F(v39); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 220: v_mac_f32_e32 v54, v49, v39
	if (ex) { precise float r0 = F(v49) * F(v39); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 221: v_sub_f32_e32 v48, v43, v15
	if (ex) { float r0 = esc_fsub(F(v43), F(v15)); v48 = U(r0); }
	// 222: v_sub_f32_e32 v35, v45, v38
	if (ex) { float r0 = esc_fsub(F(v45), F(v38)); v35 = U(r0); }
	// 223: v_mul_f32_e32 v37, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v37 = U(r0); }
	// 224: v_sub_f32_e32 v43, v13, v10
	if (ex) { float r0 = esc_fsub(F(v13), F(v10)); v43 = U(r0); }
	// 225: v_sub_f32_e32 v11, v46, v40
	if (ex) { float r0 = esc_fsub(F(v46), F(v40)); v11 = U(r0); }
	// 226: v_mad_f32 v13, v39, v48, v15
	if (ex) { precise float r0 = F(v39) * F(v48); precise float r1 = r0 + F(v15); v13 = U(r1); }
	// 227: v_mad_f32 v15, v39, v35, v38
	if (ex) { precise float r0 = F(v39) * F(v35); precise float r1 = r0 + F(v38); v15 = U(r1); }
	// 228: v_mac_f32_e32 v37, v53, v53
	if (ex) { precise float r0 = F(v53) * F(v53); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 230: v_sub_f32_e32 v38, v41, v17
	if (ex) { float r0 = esc_fsub(F(v41), F(v17)); v38 = U(r0); }
	// 231: v_mad_f32 v48, v39, v43, v10
	if (ex) { precise float r0 = F(v39) * F(v43); precise float r1 = r0 + F(v10); v48 = U(r1); }
	// 232: v_mad_f32 v10, v39, v11, v40
	if (ex) { precise float r0 = F(v39) * F(v11); precise float r1 = r0 + F(v40); v10 = U(r1); }
	// 233: v_mad_f32 v11, v39, v42, v40
	if (ex) { precise float r0 = F(v39) * F(v42); precise float r1 = r0 + F(v40); v11 = U(r1); }
	// 234: v_mac_f32_e32 v37, v54, v54
	if (ex) { precise float r0 = F(v54) * F(v54); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 235: v_mad_f32 v35, v39, v38, v17
	if (ex) { precise float r0 = F(v39) * F(v38); precise float r1 = r0 + F(v17); v35 = U(r1); }
	// 236: v_mov_b32_e32 v40, 0x3f4ccccd
	if (ex) { v40 = 0x3f4ccccdu; }
	// 237: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 238: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 239: v_rsq_f32_e32 v17, v37
	if (ex) { v17 = U(inversesqrt(flush(F(v37)))); }
	// 240: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 241: v_mac_f32_e32 v55, v12, v39
	if (ex) { precise float r0 = F(v12) * F(v39); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 242: v_mul_f32_e32 v38, v17, v51
	if (ex) { float r0 = esc_fmul(F(v17), F(v51)); v38 = U(r0); }
	// 243: v_mul_f32_e32 v44, v17, v53
	if (ex) { float r0 = esc_fmul(F(v17), F(v53)); v44 = U(r0); }
	// 244: v_mul_f32_e32 v17, v17, v54
	if (ex) { float r0 = esc_fmul(F(v17), F(v54)); v17 = U(r0); }
	ex = ex && (F(s82) < F(v36)); // 245: v_cmpx_lt_f32_e32 s82, v36
	// 247: s_load_dwordx2 vcc, s[64:65], 0xb0
	s106 = ubo(28);
	s107 = ubo(29);
	// 249: v_mad_f32 v40, vcc_hi, v35, -v35
	if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + (-F(v35)); v40 = U(r1); }
	// 250: v_mad_f32 v41, vcc_lo, v55, -v55
	if (ex) { precise float r0 = F(s106) * F(v55); precise float r1 = r0 + (-F(v55)); v41 = U(r1); }
	// 251: v_mad_f32 v42, vcc_lo, v13, -v13
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + (-F(v13)); v42 = U(r1); }
	// 252: v_mad_f32 v43, vcc_lo, v15, -v15
	if (ex) { precise float r0 = F(s106) * F(v15); precise float r1 = r0 + (-F(v15)); v43 = U(r1); }
	// 253: v_mad_f32 v40, v36, v40, v35
	if (ex) { precise float r0 = F(v36) * F(v40); precise float r1 = r0 + F(v35); v40 = U(r1); }
	// 254: v_mad_f32 v41, v36, v41, v55
	if (ex) { precise float r0 = F(v36) * F(v41); precise float r1 = r0 + F(v55); v41 = U(r1); }
	// 255: v_mad_f32 v42, v36, v42, v13
	if (ex) { precise float r0 = F(v36) * F(v42); precise float r1 = r0 + F(v13); v42 = U(r1); }
	// 256: v_mad_f32 v43, v36, v43, v15
	if (ex) { precise float r0 = F(v36) * F(v43); precise float r1 = r0 + F(v15); v43 = U(r1); }
	ex = m86; // 257: s_mov_b64 exec, s[86:87]
	// 258: v_sub_f32_e32 v41, v41, v55
	if (ex) { float r0 = esc_fsub(F(v41), F(v55)); v41 = U(r0); }
	// 259: v_sub_f32_e32 v42, v42, v13
	if (ex) { float r0 = esc_fsub(F(v42), F(v13)); v42 = U(r0); }
	// 260: v_sub_f32_e32 v43, v43, v15
	if (ex) { float r0 = esc_fsub(F(v43), F(v15)); v43 = U(r0); }
	// 261: v_sub_f32_e32 v40, v40, v35
	if (ex) { float r0 = esc_fsub(F(v40), F(v35)); v40 = U(r0); }
	// 262: v_mov_b32_e32 v36, 0x3f4ccccd
	if (ex) { v36 = 0x3f4ccccdu; }
	// 263: v_mad_f32 v45, v8, v41, v55
	if (ex) { precise float r0 = F(v8) * F(v41); precise float r1 = r0 + F(v55); v45 = U(r1); }
	// 264: v_mad_f32 v12, v8, v42, v13
	if (ex) { precise float r0 = F(v8) * F(v42); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 265: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 266: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 267: v_mac_f32_e32 v15, v43, v8
	if (ex) { precise float r0 = F(v43) * F(v8); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 268: v_mac_f32_e32 v35, v40, v8
	if (ex) { precise float r0 = F(v40) * F(v8); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 269: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	ex = ex && (F(s82) < F(v7)); // 270: v_cmpx_lt_f32_e32 s82, v7
	// 272: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(30);
	// 273: s_load_dwordx4 s[0:3], s[64:65], 0xc0
	s0 = ubo(31);
	s1 = ubo(32);
	s2 = ubo(33);
	// 275: v_mov_b32_e32 v36, vcc_lo
	if (ex) { v36 = s106; }
	// 276: v_mov_b32_e32 v41, s0
	if (ex) { v41 = s0; }
	// 277: v_mov_b32_e32 v39, s1
	if (ex) { v39 = s1; }
	// 278: v_mov_b32_e32 v40, s2
	if (ex) { v40 = s2; }
	ex = m86; // 279: s_mov_b64 exec, s[86:87]
	m106 = m86; // 280: s_mov_b64 vcc, s[86:87]
	// 281: v_sub_f32_e32 v7, v41, v45
	if (ex) { float r0 = esc_fsub(F(v41), F(v45)); v7 = U(r0); }
	// 282: v_sub_f32_e32 v39, v39, v12
	if (ex) { float r0 = esc_fsub(F(v39), F(v12)); v39 = U(r0); }
	// 283: v_sub_f32_e32 v40, v40, v15
	if (ex) { float r0 = esc_fsub(F(v40), F(v15)); v40 = U(r0); }
	// 284: v_sub_f32_e32 v41, v36, v35
	if (ex) { float r0 = esc_fsub(F(v36), F(v35)); v41 = U(r0); }
	// 285: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 286: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 287: v_mac_f32_e32 v45, v7, v6
	if (ex) { precise float r0 = F(v7) * F(v6); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 288: v_mad_f32 v40, v6, v40, v15
	if (ex) { precise float r0 = F(v6) * F(v40); precise float r1 = r0 + F(v15); v40 = U(r1); }
	// 289: v_mad_f32 v41, v6, v41, v35
	if (ex) { precise float r0 = F(v6) * F(v41); precise float r1 = r0 + F(v35); v41 = U(r1); }
	// 290: v_mac_f32_e32 v12, v39, v6
	if (ex) { precise float r0 = F(v39) * F(v6); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 291: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	ex = ex && (F(s82) < F(v5)); // 292: v_cmpx_lt_f32_e32 s82, v5
	// 294: s_load_dwordx4 s[0:3], s[64:65], 0x100
	s0 = ubo(34);
	s1 = ubo(35);
	s2 = ubo(36);
	// 296: v_mov_b32_e32 v36, s0
	if (ex) { v36 = s0; }
	// 297: v_mov_b32_e32 v39, s1
	if (ex) { v39 = s1; }
	// 298: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m106; // 299: s_mov_b64 exec, vcc
	// 300: s_load_dword s16, s[68:69], 0x970
	s16 = ubo(37);
	// 301: v_sub_f32_e32 v15, v36, v45
	if (ex) { float r0 = esc_fsub(F(v36), F(v45)); v15 = U(r0); }
	// 302: v_sub_f32_e32 v39, v39, v12
	if (ex) { float r0 = esc_fsub(F(v39), F(v12)); v39 = U(r0); }
	// 303: v_sub_f32_e32 v8, v8, v40
	if (ex) { float r0 = esc_fsub(F(v8), F(v40)); v8 = U(r0); }
	// 304: v_sub_f32_e32 v5, 0x3f4ccccd, v41
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v41)); v5 = U(r0); }
	m106 = ex && (F(s83) > F(s82)); // 305: v_cmp_gt_f32_sdwa vcc, s83, s82 src0_sel:DWORD src1_sel:DWORD
	// 306: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 307: v_mad_f32 v39, v4, v39, v12
	if (ex) { precise float r0 = F(v4) * F(v39); precise float r1 = r0 + F(v12); v39 = U(r1); }
	// 308: v_mac_f32_e32 v45, v15, v4
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 309: v_mac_f32_e32 v40, v8, v4
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 310: v_mac_f32_e32 v41, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 311: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 312: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	bool c312 = m106; // 313: s_cbranch_vccz 26 (uniforme: vcc de dos escalares)
	if (c312) {
		// 314: s_load_dword s17, s[68:69], 0x300
		s17 = ubo(38);
		// 315: s_load_dwordx2 vcc, s[64:65], 0x148
		s106 = ubo(39);
		s107 = ubo(40);
		// 317: s_load_dword s18, s[64:65], 0x140
		s18 = ubo(41);
		// 319: v_mad_f32 v7, s17, vcc_lo, v19
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v19); v7 = U(r1); }
		// 320: v_mad_f32 v8, s17, vcc_hi, v20
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v20); v8 = U(r1); }
		// 321: image_sample v[4:6], v[19:20], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 322: v_mul_f32_sdwa v12, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v12 = U(r0); }
		// 323: image_sample v7, v[7:8], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 325: v_mul_f32_e32 v4, v12, v4
		if (ex) { float r0 = esc_fmul(F(v12), F(v4)); v4 = U(r0); }
		// 327: v_mul_f32_e32 v8, v12, v7
		if (ex) { float r0 = esc_fmul(F(v12), F(v7)); v8 = U(r0); }
		// 328: v_mul_f32_e32 v4, v4, v7
		if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v4 = U(r0); }
		// 329: v_mul_f32_e32 v5, v8, v5
		if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v5 = U(r0); }
		// 330: v_mul_f32_e32 v6, v8, v6
		if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v6 = U(r0); }
	}
	// 331: v_mul_f32_e32 v13, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v13 = U(r0); }
	// 332: v_mul_f32_e32 v42, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v42 = U(r0); }
	// 333: v_mul_f32_e32 v43, v6, v34
	if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v43 = U(r0); }
	// 334: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 335: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 336: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 337: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 338: s_mov_b64 s[4:5], exec
	ex = ex && (F(s82) < F(v16)); // 339: v_cmpx_lt_f32_e32 s82, v16
	// 341: s_load_dword vcc_lo, s[64:65], 0x17c
	s106 = ubo(42);
	// 342: s_load_dwordx4 s[0:3], s[64:65], 0x160
	s0 = ubo(43);
	s1 = ubo(44);
	s2 = ubo(45);
	// 344: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 345: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 346: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 347: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 348: s_mov_b64 exec, s[4:5]
	s2 = 0x3f800000u; // 349: s_mov_b32 s2, 1.0
	// 350: v_mac_f32_e64 v38, v14, -v38
	if (ex) { precise float r0 = F(v14) * (-F(v38)); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 351: v_add_f32_e32 v12, v14, v17
	if (ex) { float r0 = esc_fadd(F(v14), F(v17)); v12 = U(r0); }
	// 352: v_mac_f32_e64 v44, v14, -v44
	if (ex) { precise float r0 = F(v14) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 353: v_sub_f32_e32 v6, v6, v45
	if (ex) { float r0 = esc_fsub(F(v6), F(v45)); v6 = U(r0); }
	// 354: v_sub_f32_e32 v7, v7, v39
	if (ex) { float r0 = esc_fsub(F(v7), F(v39)); v7 = U(r0); }
	// 355: v_mul_f32_e32 v19, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v19 = U(r0); }
	// 356: v_mac_f32_e64 v12, v14, -v17
	if (ex) { precise float r0 = F(v14) * (-F(v17)); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 357: v_sub_f32_e32 v17, v5, v40
	if (ex) { float r0 = esc_fsub(F(v5), F(v40)); v17 = U(r0); }
	// 358: v_sub_f32_e32 v4, v4, v41
	if (ex) { float r0 = esc_fsub(F(v4), F(v41)); v4 = U(r0); }
	m106 = ex && (F(s82) < F(v33)); // 359: v_cmp_lt_f32_e32 vcc, s82, v33
	// 360: v_mad_f32 v5, v44, v44, v19
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v19); v5 = U(r1); }
	// 361: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	// 362: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 363: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 364: v_mac_f32_e32 v45, v6, v14
	if (ex) { precise float r0 = F(v6) * F(v14); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 365: v_mac_f32_e32 v5, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 366: v_mac_f32_e32 v39, v7, v14
	if (ex) { precise float r0 = F(v7) * F(v14); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 367: v_mac_f32_e32 v40, v17, v14
	if (ex) { precise float r0 = F(v17) * F(v14); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 368: v_mac_f32_e32 v41, v4, v14
	if (ex) { precise float r0 = F(v4) * F(v14); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 369: v_mac_f32_e64 v48, v14, -v48
	if (ex) { precise float r0 = F(v14) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 370: v_rsq_f32_e32 v14, v5
	if (ex) { v14 = U(inversesqrt(flush(F(v5)))); }
	// 371: v_mul_f32_e32 v17, v14, v38
	if (ex) { float r0 = esc_fmul(F(v14), F(v38)); v17 = U(r0); }
	// 372: v_mul_f32_e32 v16, v14, v44
	if (ex) { float r0 = esc_fmul(F(v14), F(v44)); v16 = U(r0); }
	// 373: v_mul_f32_e32 v14, v14, v12
	if (ex) { float r0 = esc_fmul(F(v14), F(v12)); v14 = U(r0); }
	bool c373 = subgroupAny(m106); // 374: s_cbranch_vccz 112 (por carril: de la ola, como el emulador)
	if (c373) {
		if (ex) v34 = imov(1, 1, 2); // 375: v_interp_mov_f32_e32 v34, p0, attr1.y
		if (ex) v36 = imov(1, 1, 0); // 376: v_interp_mov_f32_e32 v36, p10, attr1.y
		if (ex) v33 = imov(1, 1, 1); // 377: v_interp_mov_f32_e32 v33, p20, attr1.y
		// 378: v_mul_f32_e32 v37, v17, v17
		if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v37 = U(r0); }
		// 379: v_add_f32_e32 v19, 0x358637bd, v14
		if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v14)); v19 = U(r0); }
		// 380: v_fma_mix_f32 v32, 1.0, v32, -v30 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v30))); v32 = U(r0); }
		// 381: v_fma_mix_f32 v35, 1.0, v36, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v34))); v35 = U(r0); }
		// 382: v_fma_mix_f32 v20, 1.0, v33, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v34))); v20 = U(r0); }
		// 383: v_fma_mix_f32 v36, 1.0, v36, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v34 >> 16u)))); v36 = U(r0); }
		// 384: v_mad_f32 v12, v16, v16, v37
		if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v37); v12 = U(r1); }
		// 385: v_fma_mix_f32 v33, 1.0, v33, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v34 >> 16u)))); v33 = U(r0); }
		// 386: v_fma_mix_f32 v15, v0, v35, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v34)); v15 = U(r0); }
		// 387: s_load_dwordx2 s[0:1], s[68:69], 0x2d0
		s0 = ubo(46);
		s1 = ubo(47);
		// 388: v_fma_mix_f32 v34, v0, v36, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v34 >> 16u))); v34 = U(r0); }
		// 389: v_mac_f32_e32 v12, v19, v19
		if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 390: v_fma_mix_f32 v32, v0, v32, v30 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v32), f16tof32(v30)); v32 = U(r0); }
		// 391: v_mac_f32_e32 v15, v20, v1
		if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 392: v_fma_mix_f32 v30, 1.0, v31, -v30 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v30))); v30 = U(r0); }
		// 393: v_mac_f32_e32 v34, v33, v1
		if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 394: v_rsq_f32_e32 v31, v12
		if (ex) { v31 = U(inversesqrt(flush(F(v12)))); }
		// 395: s_load_dword vcc_hi, s[64:65], 0x1d4
		s107 = ubo(48);
		// 397: v_add_f32_e32 v20, s0, v15
		if (ex) { float r0 = esc_fadd(F(s0), F(v15)); v20 = U(r0); }
		// 398: v_mac_f32_e32 v32, v30, v1
		if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 399: v_add_f32_e32 v33, s1, v34
		if (ex) { float r0 = esc_fadd(F(s1), F(v34)); v33 = U(r0); }
		// 400: s_load_dword vcc_lo, s[68:69], 0x2d8
		s106 = ubo(49);
		// 401: v_mad_f32 v30, v19, v31, -1.0
		if (ex) { precise float r0 = F(v19) * F(v31); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
		// 402: v_sub_f32_e32 v19, s0, v20
		if (ex) { float r0 = esc_fsub(F(s0), F(v20)); v19 = U(r0); }
		// 403: v_mul_f32_e32 v31, vcc_hi, v31
		if (ex) { float r0 = esc_fmul(F(s107), F(v31)); v31 = U(r0); }
		// 404: v_sub_f32_e32 v20, s1, v33
		if (ex) { float r0 = esc_fsub(F(s1), F(v33)); v20 = U(r0); }
		// 406: v_add_f32_e32 v35, vcc_lo, v32
		if (ex) { float r0 = esc_fadd(F(s106), F(v32)); v35 = U(r0); }
		// 407: s_load_dwordx2 s[4:5], s[64:65], 0x1c0
		s4 = ubo(50);
		s5 = ubo(51);
		// 408: v_mul_f32_e32 v12, v19, v19
		if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v12 = U(r0); }
		// 409: v_mul_f32_e32 v33, v31, v17
		if (ex) { float r0 = esc_fmul(F(v31), F(v17)); v33 = U(r0); }
		// 410: v_mul_f32_e32 v32, v31, v16
		if (ex) { float r0 = esc_fmul(F(v31), F(v16)); v32 = U(r0); }
		// 411: v_mad_f32 v31, vcc_hi, v30, 1.0
		if (ex) { precise float r0 = F(s107) * F(v30); precise float r1 = r0 + F(0x3f800000u); v31 = U(r1); }
		// 412: v_sub_f32_e32 v30, vcc_lo, v35
		if (ex) { float r0 = esc_fsub(F(s106), F(v35)); v30 = U(r0); }
		// 413: v_mac_f32_e32 v12, v20, v20
		if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 414: v_mul_f32_e32 v15, v26, v33
		if (ex) { float r0 = esc_fmul(F(v26), F(v33)); v15 = U(r0); }
		// 415: v_mul_f32_e32 v35, v25, v33
		if (ex) { float r0 = esc_fmul(F(v25), F(v33)); v35 = U(r0); }
		// 416: v_mul_f32_e32 v33, v23, v33
		if (ex) { float r0 = esc_fmul(F(v23), F(v33)); v33 = U(r0); }
		// 417: s_load_dword vcc_lo, s[64:65], 0x1c8
		s106 = ubo(52);
		// 418: v_mac_f32_e32 v12, v30, v30
		if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 419: v_mac_f32_e32 v15, v32, v27
		if (ex) { precise float r0 = F(v32) * F(v27); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 420: v_mac_f32_e32 v35, v32, v28
		if (ex) { precise float r0 = F(v32) * F(v28); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 421: v_mac_f32_e32 v33, v32, v29
		if (ex) { precise float r0 = F(v32) * F(v29); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 422: s_load_dwordx4 s[8:11], s[64:65], 0x1b0
		s8 = ubo(53);
		s9 = ubo(54);
		s10 = ubo(55);
		// 423: v_rsq_f32_e32 v36, v12
		if (ex) { v36 = U(inversesqrt(flush(F(v12)))); }
		// 424: v_mac_f32_e32 v15, v31, v24
		if (ex) { precise float r0 = F(v31) * F(v24); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 425: v_mad_f32 v32, v21, v31, v35
		if (ex) { precise float r0 = F(v21) * F(v31); precise float r1 = r0 + F(v35); v32 = U(r1); }
		// 426: v_mac_f32_e32 v33, v31, v22
		if (ex) { precise float r0 = F(v31) * F(v22); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 428: v_sub_f32_sdwa v31, vcc_lo, s5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s5)); v31 = U(r0); }
		// 429: v_mul_f32_e32 v37, v36, v19
		if (ex) { float r0 = esc_fmul(F(v36), F(v19)); v37 = U(r0); }
		// 430: v_mul_f32_e32 v12, v15, v15
		if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v12 = U(r0); }
		// 431: v_mul_f32_e32 v35, v36, v20
		if (ex) { float r0 = esc_fmul(F(v36), F(v20)); v35 = U(r0); }
		// 432: v_mul_f32_e32 v36, v36, v30
		if (ex) { float r0 = esc_fmul(F(v36), F(v30)); v36 = U(r0); }
		// 433: v_rcp_f32_e32 v31, v31
		if (ex) { v31 = U((1.0 / flush(F(v31)))); }
		// 434: v_mul_f32_e32 v15, v15, v37
		if (ex) { float r0 = esc_fmul(F(v15), F(v37)); v15 = U(r0); }
		// 435: v_mac_f32_e32 v12, v32, v32
		if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 436: v_mul_f32_sdwa v20, s16, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s8)); v20 = U(r0); }
		// 437: v_mul_f32_sdwa v30, s16, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s9)); v30 = U(r0); }
		// 438: v_mul_f32_sdwa v19, s16, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s10)); v19 = U(r0); }
		// 439: v_mac_f32_e32 v15, v35, v32
		if (ex) { precise float r0 = F(v35) * F(v32); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 440: v_mac_f32_e32 v12, v33, v33
		if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 441: s_load_dword s2, s[64:65], 0x1e0
		s2 = ubo(56);
		// 442: v_mac_f32_e32 v15, v36, v33
		if (ex) { precise float r0 = F(v36) * F(v33); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 443: v_rsq_f32_e32 v33, v12
		if (ex) { v33 = U(inversesqrt(flush(F(v12)))); }
		// 444: v_mul_f32_e32 v32, v33, v15
		if (ex) { float r0 = esc_fmul(F(v33), F(v15)); v32 = U(r0); }
		// 445: v_med3_f32 v32, 1.0, |v32|, 0
		if (ex) { v32 = U(fmed3_e(F(0x3f800000u), abs(F(v32)), F(0x00000000u))); }
		// 446: v_log_f32_e32 v32, v32
		if (ex) { v32 = U(log2(flush(F(v32)))); }
		// 447: v_mul_f32_e32 v32, s4, v32
		if (ex) { float r0 = esc_fmul(F(s4), F(v32)); v32 = U(r0); }
		// 448: v_exp_f32_e32 v32, v32
		if (ex) { v32 = U(exp2(flush(F(v32)))); }
		// 449: v_add_f32_sdwa v32, -s5, -v32 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s5)), (-F(v32))); v32 = U(r0); }
		// 450: v_add_f32_e32 v32, 1.0, v32
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v32)); v32 = U(r0); }
		// 451: v_mul_f32_sdwa v32, v31, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v31), F(v32)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
		// 452: v_madak_f32 v31, -2.0, v32, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v32); precise float r1 = r0 + F(0x40400000u); v31 = U(r1); }
		// 453: v_mul_f32_e32 v32, v32, v32
		if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v32 = U(r0); }
		// 454: v_mul_f32_e32 v31, v32, v31
		if (ex) { float r0 = esc_fmul(F(v32), F(v31)); v31 = U(r0); }
		// 455: v_mul_f32_e32 v20, v20, v31
		if (ex) { float r0 = esc_fmul(F(v20), F(v31)); v20 = U(r0); }
		// 456: v_mul_f32_e32 v33, v30, v31
		if (ex) { float r0 = esc_fmul(F(v30), F(v31)); v33 = U(r0); }
		// 457: v_mul_f32_e32 v19, v19, v31
		if (ex) { float r0 = esc_fmul(F(v19), F(v31)); v19 = U(r0); }
	}
	// 458: v_mul_f32_e32 v30, v26, v17
	if (ex) { float r0 = esc_fmul(F(v26), F(v17)); v30 = U(r0); }
	// 459: v_mul_f32_e32 v31, v25, v17
	if (ex) { float r0 = esc_fmul(F(v25), F(v17)); v31 = U(r0); }
	// 460: v_mul_f32_e32 v32, v23, v17
	if (ex) { float r0 = esc_fmul(F(v23), F(v17)); v32 = U(r0); }
	// 461: v_interp_p1_f32_e32 v26, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 462: v_interp_p1_f32_e32 v25, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 463: v_mac_f32_e32 v30, v16, v27
	if (ex) { precise float r0 = F(v16) * F(v27); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 464: v_mac_f32_e32 v31, v16, v28
	if (ex) { precise float r0 = F(v16) * F(v28); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 465: v_mac_f32_e32 v32, v16, v29
	if (ex) { precise float r0 = F(v16) * F(v29); precise float r1 = r0 + F(v32); v32 = U(r1); }
	if (ex) v26 = iattr(0, 2); // 466: v_interp_p2_f32_e32 v26, v1, attr0.z
	// 467: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 468: v_mac_f32_e32 v30, v14, v24
	if (ex) { precise float r0 = F(v14) * F(v24); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 469: v_mac_f32_e32 v31, v14, v21
	if (ex) { precise float r0 = F(v14) * F(v21); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 470: v_mac_f32_e32 v32, v14, v22
	if (ex) { precise float r0 = F(v14) * F(v22); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 471: v_rcp_f32_e32 v14, v26
	if (ex) { v14 = U((1.0 / flush(F(v26)))); }
	if (ex) v25 = iattr(0, 1); // 472: v_interp_p2_f32_e32 v25, v1, attr0.y
	// 473: v_mul_f32_e32 v17, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v17 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 474: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 476: v_mad_f32 v1, v18, s2, -v18
	if (ex) { precise float r0 = F(v18) * F(s2); precise float r1 = r0 + (-F(v18)); v1 = U(r1); }
	// 477: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(57);
	// 478: v_mul_f32_e32 v22, v14, v25
	if (ex) { float r0 = esc_fmul(F(v14), F(v25)); v22 = U(r0); }
	// 479: v_mac_f32_e32 v17, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 480: v_mul_f32_e32 v0, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v0 = U(r0); }
	// 481: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(58);
	s1 = ubo(59);
	// 482: v_mad_f32 v16, v9, v1, v18
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v16 = U(r1); }
	// 483: v_mad_f32 v21, -0.5, v22, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 484: v_mac_f32_e32 v17, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 485: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 486: v_mac_f32_e32 v13, v9, v20
	if (ex) { precise float r0 = F(v9) * F(v20); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 487: v_mac_f32_e32 v42, v9, v33
	if (ex) { precise float r0 = F(v9) * F(v33); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 489: v_mad_f32 v21, v3, s1, -v21
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 490: v_rsq_f32_e32 v15, v17
	if (ex) { v15 = U(inversesqrt(flush(F(v17)))); }
	// 491: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 492: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 493: v_mac_f32_e32 v43, v9, v19
	if (ex) { precise float r0 = F(v9) * F(v19); precise float r1 = r0 + F(v43); v43 = U(r1); }
	m2 = ex; // 494: s_mov_b64 s[2:3], exec
	// 495: v_mul_f32_e32 v12, v15, v30
	if (ex) { float r0 = esc_fmul(F(v15), F(v30)); v12 = U(r0); }
	// 496: v_mul_f32_e32 v18, v15, v32
	if (ex) { float r0 = esc_fmul(F(v15), F(v32)); v18 = U(r0); }
	// 497: v_mul_f32_e32 v9, v15, v31
	if (ex) { float r0 = esc_fmul(F(v15), F(v31)); v9 = U(r0); }
	// 498: v_mad_f32 v1, |v15|, |v31|, |v12|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v31)); precise float r1 = r0 + abs(F(v12)); v1 = U(r1); }
	// 499: v_mac_f32_e64 v1, |v32|, |v15|
	if (ex) { precise float r0 = abs(F(v32)) * abs(F(v15)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 500: v_rcp_f32_e32 v19, v1
	if (ex) { v19 = U((1.0 / flush(F(v1)))); }
	// 501: v_mul_f32_e32 v15, v19, v18
	if (ex) { float r0 = esc_fmul(F(v19), F(v18)); v15 = U(r0); }
	// 502: v_mul_f32_e32 v17, v19, v12
	if (ex) { float r0 = esc_fmul(F(v19), F(v12)); v17 = U(r0); }
	// 503: v_mul_f32_e32 v12, v19, v9
	if (ex) { float r0 = esc_fmul(F(v19), F(v9)); v12 = U(r0); }
	// 504: v_mov_b32_e32 v9, v17
	if (ex) { v9 = v17; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 505: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v17)); // 507: v_cmp_le_f32_e32 vcc, 0, v17
	// 508: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 509: v_add_f32_sdwa v15, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v15 = U(r0); }
	// 510: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 511: v_cmp_le_f32_e32 vcc, 0, v12
	// 512: v_cndmask_b32_sdwa v12, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v15))) : v15); }
	ex = m2; // 513: s_mov_b64 exec, s[2:3]
	// 514: s_load_dword vcc_lo, s[64:65], 0x64
	s106 = ubo(60);
	// 515: v_fma_f32 v8, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 516: v_max_f32_sdwa v15, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v15 = U(cl); }
	// 517: v_max_f32_sdwa v17, 0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v11)), 0.0, 1.0); v17 = U(cl); }
	// 519: v_max_f32_sdwa v11, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v11 = U(cl); }
	// 520: s_load_dword vcc_lo, s[64:65], 0x24
	s106 = ubo(61);
	// 521: v_mul_f32_e32 v16, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v16 = U(r0); }
	// 522: v_mad_f32 v12, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 523: v_mad_f32 v15, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 524: v_mad_f32 v11, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 525: v_mad_f32 v17, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 526: s_load_dword vcc_hi, s[64:65], 0x30
	s107 = ubo(62);
	// 527: v_cvt_pk_u8_f32 v16, v16, 3, 0
	if (ex) { v16 = cvt_pk_u8(F(v16), 0x00000003u, 0x00000000u); }
	// 528: v_cvt_u32_f32_e32 v7, v12
	if (ex) { v7 = cvt_u32(F(v12)); }
	// 529: v_cvt_u32_f32_e32 v18, v11
	if (ex) { v18 = cvt_u32(F(v11)); }
	// 530: v_cvt_u32_f32_e32 v8, v17
	if (ex) { v8 = cvt_u32(F(v17)); }
	// 532: v_max_f32_sdwa v12, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v12 = U(cl); }
	// 533: v_log_f32_sdwa v17, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v40))))); }
	// 534: v_fma_f32 v11, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 535: v_cvt_u32_f32_e32 v9, v15
	if (ex) { v9 = cvt_u32(F(v15)); }
	// 536: v_lshl_or_b32 v15, v18, 4, 4
	if (ex) { v15 = ((v18 << (0x00000004u & 31u)) | 0x00000004u); }
	// 537: v_mad_f32 v18, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 538: v_mul_f32_e32 v17, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v17 = U(r0); }
	// 539: v_mad_f32 v11, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 540: v_and_b32_e32 v9, 0xfff, v9
	if (ex) { v9 = (0x00000fffu & v9); }
	// 541: v_and_b32_e32 v15, 0xfffff0ff, v15
	if (ex) { v15 = (0xfffff0ffu & v15); }
	// 542: v_log_f32_sdwa v10, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v39))))); }
	// 543: v_exp_f32_e32 v19, v17
	if (ex) { v19 = U(exp2(flush(F(v17)))); }
	// 544: v_log_f32_sdwa v17, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v45))))); }
	// 545: v_max_f32_sdwa v12, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v12 = U(cl); }
	// 546: v_lshl_or_b32 v6, v8, 8, v15
	if (ex) { v6 = ((v8 << (0x00000008u & 31u)) | v15); }
	// 547: v_mul_f32_e32 v10, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v10 = U(r0); }
	// 548: v_mul_f32_e32 v15, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v15 = U(r0); }
	// 549: v_cvt_u32_f32_e32 v3, v18
	if (ex) { v3 = cvt_u32(F(v18)); }
	// 550: v_mul_f32_e32 v17, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v17 = U(r0); }
	// 551: v_and_b32_e32 v18, 0xf0000ff4, v6
	if (ex) { v18 = (0xf0000ff4u & v6); }
	// 552: v_exp_f32_e32 v10, v10
	if (ex) { v10 = U(exp2(flush(F(v10)))); }
	// 553: v_lshlrev_b32_e32 v8, 12, v9
	if (ex) { v8 = (v9 << (0x0000000cu & 31u)); }
	// 554: v_cvt_u32_f32_e32 v9, v11
	if (ex) { v9 = cvt_u32(F(v11)); }
	// 555: v_cvt_pk_u8_f32 v11, v15, 2, v16
	if (ex) { v11 = cvt_pk_u8(F(v15), 0x00000002u, v16); }
	// 556: v_lshl_or_b32 v18, vcc_hi, 12, v18
	if (ex) { v18 = ((s107 << (0x0000000cu & 31u)) | v18); }
	// 557: v_max_f32_sdwa v5, 0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v48)), 0.0, 1.0); v5 = U(cl); }
	// 558: v_max_f32_sdwa v4, 0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v41)), 0.0, 1.0); v4 = U(cl); }
	// 559: v_mul_f32_e32 v6, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v6 = U(r0); }
	// 560: v_mad_f32 v10, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 561: v_and_b32_e32 v16, 0xf000fff4, v18
	if (ex) { v16 = (0xf000fff4u & v18); }
	// 562: v_exp_f32_e32 v12, v17
	if (ex) { v12 = U(exp2(flush(F(v17)))); }
	// 563: v_mul_f32_e32 v13, 0x3a83126f, v13
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v13)); v13 = U(r0); }
	// 564: v_mul_f32_e32 v14, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v14 = U(r0); }
	// 565: v_mul_f32_e32 v15, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v15 = U(r0); }
	// 566: v_and_or_b32 v2, 0xfff, v9, v8
	if (ex) { v2 = ((0x00000fffu & v9) | v8); }
	// 567: v_lshl_or_b32 v9, v7, 16, v16
	if (ex) { v9 = ((v7 << (0x00000010u & 31u)) | v16); }
	// 568: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 569: v_cvt_u32_f32_e32 v7, v10
	if (ex) { v7 = cvt_u32(F(v10)); }
	// 570: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 571: v_cvt_pk_u8_f32 v6, v6, 1, v11
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000001u, v11); }
	// 572: v_and_b32_e32 v11, 0xf00ffff4, v9
	if (ex) { v11 = (0xf00ffff4u & v9); }
	// 573: v_mul_f32_e32 v8, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v8 = U(r0); }
	// 574: v_cvt_pkrtz_f16_f32_e32 v9, v13, v14
	if (ex) { v9 = pkrtz(F(v13), F(v14)); }
	// 575: v_cvt_pkrtz_f16_f32_e64 v10, v15, 0
	if (ex) { v10 = pkrtz(F(v15), F(0x00000000u)); }
	// 576: v_cvt_pkrtz_f16_f32_e32 v0, v0, v21
	if (ex) { v0 = pkrtz(F(v0), F(v21)); }
	// 577: v_lshl_or_b32 v3, v3, 20, v11
	if (ex) { v3 = ((v3 << (0x00000014u & 31u)) | v11); }
	// 578: v_cvt_pk_u8_f32 v1, v5, 3, v2
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000003u, v2); }
	// 579: v_cvt_pk_u8_f32 v2, v4, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v4), 0x00000003u, v2); }
	// 580: v_cvt_pk_u8_f32 v4, v8, 0, v6
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000000u, v6); }
	// 581: v_and_b32_e32 v3, 0xf0fffff4, v3
	if (ex) { v3 = (0xf0fffff4u & v3); }
	// 582: v_lshl_or_b32 v3, v7, 24, v3
	if (ex) { v3 = ((v7 << (0x00000018u & 31u)) | v3); }
	ex = m66; // 583: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 584: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 585: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 586: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 587: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 588: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v9, v10, 0u, 0u); // 589: exp mrt5 v9, v9, v10, v10 done compr
}
