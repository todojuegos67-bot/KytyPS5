// GENERADO por tools/rn/escena/gen.py desde 5ce352f6230a9c09 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s82 = 0x3d4ccccdu; // 4: s_mov_b32 s82, 0x3d4ccccd
	// 6: s_load_dwordx2 s[74:75], s[64:65], 0x174
	s74 = ubo(0);
	s75 = ubo(1);
	// 7: s_load_dword s80, s[64:65], 0x38
	s80 = ubo(2);
	// 8: s_load_dword s81, s[64:65], 0x1a0
	s81 = ubo(3);
	// 9: s_load_dwordx2 s[2:3], s[64:65], 0x210
	s2 = ubo(4);
	s3 = ubo(5);
	// 12: s_load_dwordx2 s[70:71], s[64:65], 0x138
	s70 = ubo(6);
	s71 = ubo(7);
	// 13: s_load_dwordx2 s[72:73], s[64:65], 0xa0
	s72 = ubo(8);
	s73 = ubo(9);
	// 16: s_load_dwordx2 s[0:1], s[64:65], 0x88
	s0 = ubo(10);
	s1 = ubo(11);
	m66 = ex; // 18: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 19: s_wqm_b64 exec, exec
	if (ex) v5 = imov(1, 3, 1); // 22: v_interp_mov_f32_e32 v5, p20, attr1.w
	if (ex) v10 = imov(3, 3, 2); // 23: v_interp_mov_f32_e32 v10, p0, attr3.w
	// 24: v_max_f32_sdwa v20, s82, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = U(fmax_e(F(s82), F(s74))); }
	if (ex) v8 = imov(1, 3, 2); // 25: v_interp_mov_f32_e32 v8, p0, attr1.w
	if (ex) v12 = imov(3, 0, 2); // 26: v_interp_mov_f32_e32 v12, p0, attr3.x
	if (ex) v7 = imov(3, 0, 0); // 27: v_interp_mov_f32_e32 v7, p10, attr3.x
	if (ex) v6 = imov(3, 0, 1); // 28: v_interp_mov_f32_e32 v6, p20, attr3.x
	m106 = ex && (0x00000000u != v4); // 29: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v4 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v21 = imov(3, 1, 1); // 31: v_interp_mov_f32_e32 v21, p20, attr3.y
	// 32: v_fma_mix_f32 v16, 1.0, v7, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v12 >> 16u)))); v16 = U(r0); }
	// 33: v_fma_mix_f32 v9, 1.0, v6, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v12))); v9 = U(r0); }
	// 34: v_fma_mix_f32 v11, 1.0, v6, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v12 >> 16u)))); v11 = U(r0); }
	// 35: v_fma_mix_f32 v17, 1.0, v4, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v8))); v17 = U(r0); }
	// 36: v_fma_mix_f32 v13, 1.0, v7, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v12))); v13 = U(r0); }
	// 37: v_fma_mix_f32 v7, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v7 = U(r0); }
	if (ex) v32 = imov(3, 2, 2); // 38: v_interp_mov_f32_e32 v32, p0, attr3.z
	if (ex) v24 = imov(2, 0, 2); // 39: v_interp_mov_f32_e32 v24, p0, attr2.x
	if (ex) v19 = imov(1, 1, 2); // 40: v_interp_mov_f32_e32 v19, p0, attr1.y
	if (ex) v23 = imov(3, 1, 0); // 42: v_interp_mov_f32_e32 v23, p10, attr3.y
	// 43: v_fma_mix_f32 v6, 1.0, v4, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v8 >> 16u)))); v6 = U(r0); }
	if (ex) v4 = imov(3, 3, 0); // 44: v_interp_mov_f32_e32 v4, p10, attr3.w
	// 46: v_rcp_f32_e32 v22, v20
	if (ex) { v22 = U((1.0 / flush(F(v20)))); }
	// 47: s_load_dwordx2 s[76:77], s[68:69], 0x6b4
	s76 = ubo(12);
	s77 = ubo(13);
	// 48: v_rcp_f32_e32 v25, s1
	if (ex) { v25 = U((1.0 / flush(F(s1)))); }
	// 49: v_fma_mix_f32 v14, 1.0, v4, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v10))); v14 = U(r0); }
	// 50: v_fma_mix_f32 v15, 1.0, v4, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v10 >> 16u)))); v15 = U(r0); }
	// 51: v_fma_mix_f32 v18, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v18 = U(r0); }
	if (ex) v5 = imov(3, 3, 1); // 52: v_interp_mov_f32_e32 v5, p20, attr3.w
	// 53: s_load_dwordx2 s[78:79], s[68:69], 0x2d0
	s78 = ubo(14);
	s79 = ubo(15);
	// 54: v_fma_mix_f32 v20, v0, v14, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v10)); v20 = U(r0); }
	if (ex) v14 = imov(1, 1, 0); // 55: v_interp_mov_f32_e32 v14, p10, attr1.y
	// 56: v_fma_mix_f32 v15, v0, v15, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v10 >> 16u))); v15 = U(r0); }
	// 57: v_fma_mix_f32 v4, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v4 = U(r0); }
	// 58: v_fma_mix_f32 v5, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v5 = U(r0); }
	if (ex) v10 = imov(1, 1, 1); // 59: v_interp_mov_f32_e32 v10, p20, attr1.y
	// 60: v_fma_mix_f32 v31, 1.0, v14, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v19))); v31 = U(r0); }
	// 61: v_fma_mix_f32 v37, v0, v6, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v8 >> 16u))); v37 = U(r0); }
	// 62: v_mac_f32_e32 v20, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 63: v_fma_mix_f32 v4, 1.0, v14, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v19 >> 16u)))); v4 = U(r0); }
	// 64: v_mac_f32_e32 v15, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v5 = imov(3, 2, 0); // 65: v_interp_mov_f32_e32 v5, p10, attr3.z
	// 66: v_fma_mix_f32 v36, v0, v31, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32(v19)); v36 = U(r0); }
	// 67: v_fma_mix_f32 v29, 1.0, v10, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v19))); v29 = U(r0); }
	// 68: v_fma_mix_f32 v10, 1.0, v10, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v19 >> 16u)))); v10 = U(r0); }
	// 70: image_sample v[14:15], [v20, v15], s[12:19], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v20), F(v15))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	if (ex) v20 = imov(3, 2, 1); // 71: v_interp_mov_f32_e32 v20, p20, attr3.z
	// 72: v_fma_mix_f32 v38, 1.0, v5, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v32 >> 16u)))); v38 = U(r0); }
	// 73: v_fma_mix_f32 v28, v0, v4, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32((v19 >> 16u))); v28 = U(r0); }
	if (ex) v4 = imov(3, 1, 2); // 74: v_interp_mov_f32_e32 v4, p0, attr3.y
	// 75: v_mac_f32_e32 v36, v29, v1
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 76: v_mac_f32_e32 v37, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 77: v_fma_mix_f32 v38, v0, v38, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v32 >> 16u))); v38 = U(r0); }
	// 78: v_mac_f32_e32 v28, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 79: v_fma_mix_f32 v6, 1.0, v23, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v4 >> 16u)))); v6 = U(r0); }
	// 80: v_fma_mix_f32 v33, 1.0, v21, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v4))); v33 = U(r0); }
	// 81: v_fma_mix_f32 v10, 1.0, v21, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v4 >> 16u)))); v10 = U(r0); }
	// 82: v_add_f32_e32 v29, s78, v36
	if (ex) { float r0 = esc_fadd(F(s78), F(v36)); v29 = U(r0); }
	// 83: v_fma_mix_f32 v18, v0, v13, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v12)); v18 = U(r0); }
	// 84: v_fma_mix_f32 v12, v0, v16, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v12 >> 16u))); v12 = U(r0); }
	// 85: v_fma_mix_f32 v13, v0, v17, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v8)); v13 = U(r0); }
	if (ex) v8 = imov(1, 2, 1); // 86: v_interp_mov_f32_e32 v8, p20, attr1.z
	// 87: v_max_f32_sdwa v17, s82, s70 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = U(fmax_e(F(s82), F(s70))); }
	// 88: v_sub_f32_e32 v29, s78, v29
	if (ex) { float r0 = esc_fsub(F(s78), F(v29)); v29 = U(r0); }
	// 89: v_mac_f32_e32 v12, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 90: v_mac_f32_e32 v13, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v7 = imov(1, 2, 2); // 91: v_interp_mov_f32_e32 v7, p0, attr1.z
	// 92: v_rcp_f32_e32 v35, v17
	if (ex) { v35 = U((1.0 / flush(F(v17)))); }
	// 93: v_fma_mix_f32 v11, 1.0, v20, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v32))); v11 = U(r0); }
	// 94: v_add_f32_e32 v34, s79, v28
	if (ex) { float r0 = esc_fadd(F(s79), F(v28)); v34 = U(r0); }
	// 95: v_mul_f32_e32 v40, s73, v13
	if (ex) { float r0 = esc_fmul(F(s73), F(v13)); v40 = U(r0); }
	// 96: v_fma_mix_f32 v23, 1.0, v23, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v4))); v23 = U(r0); }
	// 97: v_mac_f32_e32 v18, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v9 = imov(1, 2, 0); // 98: v_interp_mov_f32_e32 v9, p10, attr1.z
	// 99: v_mul_f32_e32 v43, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v43 = U(r0); }
	// 100: v_sub_f32_e32 v41, s79, v34
	if (ex) { float r0 = esc_fsub(F(s79), F(v34)); v41 = U(r0); }
	// 101: v_fma_mix_f32 v30, v0, v23, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v4)); v30 = U(r0); }
	// 102: v_cndmask_b32_sdwa v16, -v18, v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v18 : U((-F(v18)))); }
	// 103: v_cndmask_b32_sdwa v18, -v12, v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v12 : U((-F(v12)))); }
	// 104: v_fma_mix_f32 v12, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v12 = U(r0); }
	// 105: v_sub_nc_u32_e32 v26, 0, v24
	if (ex) { v26 = (0x00000000u - v24); }
	// 106: v_mad_f32 v55, v1, v33, v30
	if (ex) { precise float r0 = F(v1) * F(v33); precise float r1 = r0 + F(v30); v55 = U(r1); }
	// 107: v_cndmask_b32_sdwa v17, -v37, v37, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? v37 : U((-F(v37)))); }
	// 108: v_mac_f32_e32 v43, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 109: v_fma_mix_f32 v28, v0, v12, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v7)); v28 = U(r0); }
	// 110: v_cndmask_b32_e32 v26, v26, v24, vcc
	if (ex) { v26 = (m106 ? v24 : v26); }
	m106 = ex && !(F(s81) <= F(s80)); // 111: v_cmp_nle_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 112: v_mul_f32_e32 v45, v18, v55
	if (ex) { float r0 = esc_fmul(F(v18), F(v55)); v45 = U(r0); }
	// 113: v_fma_mix_f32 v27, 1.0, v20, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v32 >> 16u)))); v27 = U(r0); }
	// 114: v_fma_mix_f32 v20, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v20 = U(r0); }
	// 115: v_cvt_f32_i32_e32 v26, v26
	if (ex) { v26 = U(float(int(v26))); }
	// 116: v_cndmask_b32_sdwa v23, 0, s81, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? s81 : 0x00000000u); }
	// 117: s_load_dword vcc_lo, s[64:65], 0x1fc
	s106 = ubo(16);
	// 118: v_mov_b32_e32 v34, 0x3f4ccccd
	if (ex) { v34 = 0x3f4ccccdu; }
	// 120: v_rcp_f32_e32 v21, vcc_lo
	if (ex) { v21 = U((1.0 / flush(F(s106)))); }
	// 121: v_fma_mix_f32 v9, v0, v20, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v7 >> 16u))); v9 = U(r0); }
	// 122: v_mov_b32_e32 v50, 1.0
	if (ex) { v50 = 0x3f800000u; }
	// 123: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 124: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 125: v_mul_f32_sdwa v20, s2, v21 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v21)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 126: v_fma_mix_f32 v21, v0, v6, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v4 >> 16u))); v21 = U(r0); }
	// 127: v_mul_f32_e32 v24, s3, v20
	if (ex) { float r0 = esc_fmul(F(s3), F(v20)); v24 = U(r0); }
	// 128: v_fma_mix_f32 v20, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v20 = U(r0); }
	// 129: v_fma_mix_f32 v8, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v8 = U(r0); }
	// 130: v_fma_mix_f32 v7, 1.0, v5, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v32))); v7 = U(r0); }
	// 131: v_mac_f32_e32 v21, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	m106 = ex && !(F(v24) <= F(s80)); // 132: v_cmp_nle_f32_sdwa vcc, v24, s80 src0_sel:DWORD src1_sel:DWORD
	// 133: v_mad_f32 v12, v1, v20, v9
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v9); v12 = U(r1); }
	// 134: v_mac_f32_e32 v28, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 135: v_fma_mix_f32 v20, v0, v7, v32 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v32)); v20 = U(r0); }
	// 136: v_mul_f32_e32 v46, v17, v21
	if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v46 = U(r0); }
	// 137: v_cndmask_b32_e32 v19, 0, v24, vcc
	if (ex) { v19 = (m106 ? v24 : 0x00000000u); }
	// 138: image_sample v[7:9], v[12:13], s[4:11], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 139: s_load_dword vcc_lo, s[64:65], 0x128
	s106 = ubo(17);
	// 140: v_mul_f32_e32 v39, s72, v12
	if (ex) { float r0 = esc_fmul(F(s72), F(v12)); v39 = U(r0); }
	// 142: v_rcp_f32_e32 v31, vcc_lo
	if (ex) { v31 = U((1.0 / flush(F(s106)))); }
	// 143: image_sample v[4:6], v[12:13], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 144: image_sample v[52:54], v[12:13], s[52:59], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v12), F(v13))); if (ex) { v52 = U(r[0]); v53 = U(r[1]); v54 = U(r[2]); } }
	// 145: v_mac_f32_e32 v20, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 146: image_sample v39, v[39:40], s[44:51], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v39), F(v40))); if (ex) { v39 = U(r[0]); } }
	// 147: image_sample v[10:11], v[12:13], s[28:35], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 148: v_mac_f32_e64 v46, -v16, v55
	if (ex) { precise float r0 = (-F(v16)) * F(v55); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 149: v_mul_f32_e32 v42, v16, v20
	if (ex) { float r0 = esc_fmul(F(v16), F(v20)); v42 = U(r0); }
	// 150: v_mac_f32_e64 v45, -v17, v20
	if (ex) { precise float r0 = (-F(v17)) * F(v20); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 151: v_mac_f32_e64 v42, -v18, v21
	if (ex) { precise float r0 = (-F(v18)) * F(v21); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 153: v_mad_f32 v9, 2.0, s71, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s71); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 155: v_mad_f32 v36, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 156: v_add_f32_e32 v9, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v9 = U(r0); }
	// 157: v_mad_f32 v37, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 159: v_subrev_f32_e32 v39, s0, v39
	if (ex) { float r0 = esc_fsub(F(v39), F(s0)); v39 = U(r0); }
	// 160: v_mul_f32_e32 v40, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v40 = U(r0); }
	// 161: v_mul_f32_sdwa v31, v31, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v31), F(v9)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 162: v_mad_f32 v9, 2.0, s75, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v8); v9 = U(r1); }
	// 163: v_mac_f32_e32 v40, v37, v37
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 164: v_add_f32_e32 v32, s70, v31
	if (ex) { float r0 = esc_fadd(F(s70), F(v31)); v32 = U(r0); }
	// 165: v_add_f32_e32 v31, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v31 = U(r0); }
	// 166: v_sub_f32_e32 v49, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v49 = U(r0); }
	// 167: v_add_f32_sdwa v9, -1.0, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v32)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 168: v_mul_f32_e32 v32, v35, v9
	if (ex) { float r0 = esc_fmul(F(v35), F(v9)); v32 = U(r0); }
	m106 = ex && !(F(v32) <= F(s80)); // 169: v_cmp_nle_f32_sdwa vcc, v32, s80 src0_sel:DWORD src1_sel:DWORD
	// 170: v_cndmask_b32_e32 v4, 0, v32, vcc
	if (ex) { v4 = (m106 ? v32 : 0x00000000u); }
	// 171: s_load_dword vcc_lo, s[64:65], 0x168
	s106 = ubo(18);
	// 173: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 174: v_mul_f32_sdwa v31, v35, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v31)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 175: v_add_f32_e32 v31, s74, v31
	if (ex) { float r0 = esc_fadd(F(s74), F(v31)); v31 = U(r0); }
	// 176: v_add_f32_sdwa v31, -1.0, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 177: v_mul_f32_e32 v31, v22, v31
	if (ex) { float r0 = esc_fmul(F(v22), F(v31)); v31 = U(r0); }
	m106 = ex && !(F(v31) <= F(s80)); // 178: v_cmp_nle_f32_sdwa vcc, v31, s80 src0_sel:DWORD src1_sel:DWORD
	// 179: v_cndmask_b32_e32 v30, 0, v31, vcc
	if (ex) { v30 = (m106 ? v31 : 0x00000000u); }
	m106 = ex && (F(s76) >= F(0x00000000u)); // 180: v_cmp_ge_f32_sdwa vcc, s76, 0 src0_sel:DWORD src1_sel:DWORD
	// 181: v_cndmask_b32_sdwa v35, v15, s76, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v35 = (m106 ? s76 : v15); }
	// 182: s_load_dword vcc_hi, s[64:65], 0xa8
	s107 = ubo(19);
	// 183: s_load_dword vcc_lo, s[64:65], 0x90
	s106 = ubo(20);
	// 185: v_mad_f32 v15, 2.0, vcc_hi, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v8); v15 = U(r1); }
	// 186: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 187: v_add_f32_e32 v15, -1.0, v15
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); v15 = U(r0); }
	// 188: v_mul_f32_sdwa v8, v8, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v8), F(v39)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 189: v_mul_f32_sdwa v5, v25, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v25), F(v15)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 190: v_mul_f32_e32 v25, v26, v42
	if (ex) { float r0 = esc_fmul(F(v26), F(v42)); v25 = U(r0); }
	// 191: v_max_f32_e32 v42, 0, v49
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v49))); }
	// 192: v_mad_f32 v15, v1, v27, v38
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v38); v15 = U(r1); }
	// 193: v_mul_f32_e32 v48, v5, v8
	if (ex) { float r0 = esc_fmul(F(v5), F(v8)); v48 = U(r0); }
	m106 = ex && !(F(v48) <= F(s80)); // 194: v_cmp_nle_f32_sdwa vcc, v48, s80 src0_sel:DWORD src1_sel:DWORD
	// 195: v_cndmask_b32_e32 v39, 0, v48, vcc
	if (ex) { v39 = (m106 ? v48 : 0x00000000u); }
	m106 = ex && (F(s77) >= F(0x00000000u)); // 196: v_cmp_ge_f32_sdwa vcc, s77, 0 src0_sel:DWORD src1_sel:DWORD
	// 197: v_cndmask_b32_sdwa v33, v14, s77, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v33 = (m106 ? s77 : v14); }
	// 198: v_mul_f32_e32 v14, v26, v46
	if (ex) { float r0 = esc_fmul(F(v26), F(v46)); v14 = U(r0); }
	// 199: v_mul_f32_e32 v26, v26, v45
	if (ex) { float r0 = esc_fmul(F(v26), F(v45)); v26 = U(r0); }
	m106 = ex && !(F(v33) <= F(s80)); // 200: v_cmp_nle_f32_sdwa vcc, v33, s80 src0_sel:DWORD src1_sel:DWORD
	// 201: v_cndmask_b32_e32 v5, 0, v33, vcc
	if (ex) { v5 = (m106 ? v33 : 0x00000000u); }
	// 202: s_load_dword vcc_hi, s[64:65], 0xe8
	s107 = ubo(21);
	// 203: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(22);
	// 205: v_mad_f32 v8, 2.0, vcc_hi, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v7); v8 = U(r1); }
	// 206: v_rcp_f32_e32 v7, vcc_lo
	if (ex) { v7 = U((1.0 / flush(F(s106)))); }
	// 207: v_add_f32_e32 v8, -1.0, v8
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v8)); v8 = U(r0); }
	// 208: v_mul_f32_sdwa v7, v7, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 209: v_mul_f32_e32 v38, v35, v7
	if (ex) { float r0 = esc_fmul(F(v35), F(v7)); v38 = U(r0); }
	m106 = ex && !(F(v38) <= F(s80)); // 210: v_cmp_nle_f32_sdwa vcc, v38, s80 src0_sel:DWORD src1_sel:DWORD
	// 211: v_cndmask_b32_e32 v35, 0, v38, vcc
	if (ex) { v35 = (m106 ? v38 : 0x00000000u); }
	// 212: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(23);
	// 214: v_add_f32_e32 v7, vcc_lo, v28
	if (ex) { float r0 = esc_fadd(F(s106), F(v28)); v7 = U(r0); }
	// 215: v_sub_f32_e32 v7, vcc_lo, v7
	if (ex) { float r0 = esc_fsub(F(s106), F(v7)); v7 = U(r0); }
	m106 = ex; // 216: s_mov_b64 vcc, exec
	// 217: v_mac_f32_e32 v43, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 218: v_rsq_f32_e32 v8, v43
	if (ex) { v8 = U(inversesqrt(flush(F(v43)))); }
	// 219: v_mul_f32_e32 v29, v8, v29
	if (ex) { float r0 = esc_fmul(F(v8), F(v29)); v29 = U(r0); }
	// 220: v_mul_f32_e32 v27, v8, v41
	if (ex) { float r0 = esc_fmul(F(v8), F(v41)); v27 = U(r0); }
	// 221: v_sqrt_f32_e32 v41, v42
	if (ex) { v41 = U(sqrt(flush(F(v42)))); }
	// 222: v_mul_f32_e32 v28, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v28 = U(r0); }
	ex = ex && (F(s80) < F(v48)); // 223: v_cmpx_lt_f32_e32 s80, v48
	// 225: v_mul_f32_e32 v44, v36, v55
	if (ex) { float r0 = esc_fmul(F(v36), F(v55)); v44 = U(r0); }
	// 226: v_mul_f32_e32 v46, v36, v21
	if (ex) { float r0 = esc_fmul(F(v36), F(v21)); v46 = U(r0); }
	// 227: v_mul_f32_e32 v43, v36, v20
	if (ex) { float r0 = esc_fmul(F(v36), F(v20)); v43 = U(r0); }
	// 228: s_load_dwordx8 s[0:7], s[64:65], 0x60
	s0 = ubo(24);
	s1 = ubo(25);
	s2 = ubo(26);
	s4 = ubo(27);
	s5 = ubo(28);
	s6 = ubo(29);
	// 229: v_mov_b32_e32 v34, 1.0
	if (ex) { v34 = 0x3f800000u; }
	// 230: v_mad_f32 v45, v37, v25, v44
	if (ex) { precise float r0 = F(v37) * F(v25); precise float r1 = r0 + F(v44); v45 = U(r1); }
	// 231: v_mac_f32_e32 v46, v26, v37
	if (ex) { precise float r0 = F(v26) * F(v37); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 232: v_mac_f32_e32 v43, v14, v37
	if (ex) { precise float r0 = F(v14) * F(v37); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 233: v_mac_f32_e32 v45, v17, v41
	if (ex) { precise float r0 = F(v17) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 234: v_mad_f32 v44, v16, v41, v46
	if (ex) { precise float r0 = F(v16) * F(v41); precise float r1 = r0 + F(v46); v44 = U(r1); }
	// 235: v_mac_f32_e32 v43, v41, v18
	if (ex) { precise float r0 = F(v41) * F(v18); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 236: v_mul_f32_e32 v46, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v46 = U(r0); }
	// 237: v_mul_f32_e32 v47, v45, v29
	if (ex) { float r0 = esc_fmul(F(v45), F(v29)); v47 = U(r0); }
	// 238: v_mad_f32 v45, v44, v44, v46
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v46); v45 = U(r1); }
	// 239: v_mac_f32_e32 v47, v27, v44
	if (ex) { precise float r0 = F(v27) * F(v44); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 240: v_mac_f32_e32 v45, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 241: v_mac_f32_e32 v47, v28, v43
	if (ex) { precise float r0 = F(v28) * F(v43); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 242: v_rsq_f32_e32 v44, v45
	if (ex) { v44 = U(inversesqrt(flush(F(v45)))); }
	// 243: v_mul_f32_sdwa v48, v44, v47 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v44), F(v47)); float cl = clamp(r0, 0.0, 1.0); v48 = U(cl); }
	// 244: v_sub_f32_e32 v45, 1.0, v48
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v48)); v45 = U(r0); }
	// 245: v_fma_f32 v43, 0x3ecccccd, -v48, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v48)), F(0x3ecccccdu)); v43 = U(r0); }
	// 247: v_add_f32_e32 v46, s4, v48
	if (ex) { float r0 = esc_fadd(F(s4), F(v48)); v46 = U(r0); }
	// 248: v_add_f32_e32 v47, s5, v48
	if (ex) { float r0 = esc_fadd(F(s5), F(v48)); v47 = U(r0); }
	// 249: v_add_f32_e32 v51, s6, v48
	if (ex) { float r0 = esc_fadd(F(s6), F(v48)); v51 = U(r0); }
	// 250: v_log_f32_e32 v49, v45
	if (ex) { v49 = U(log2(flush(F(v45)))); }
	// 251: v_mul_f32_e32 v45, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v45 = U(r0); }
	// 252: v_mac_f32_e64 v46, -s4, v48 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v48); precise float r1 = r0 + F(v46); float cl = clamp(r1, 0.0, 1.0); v46 = U(cl); }
	// 253: v_mac_f32_e64 v47, -s5, v48 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v48); precise float r1 = r0 + F(v47); float cl = clamp(r1, 0.0, 1.0); v47 = U(cl); }
	// 254: v_mac_f32_e64 v51, -s6, v48 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v48); precise float r1 = r0 + F(v51); float cl = clamp(r1, 0.0, 1.0); v51 = U(cl); }
	// 255: v_fmac_f32_e32 v49, 4.0, v49
	if (ex) { precise float r0 = F(0x40800000u) * F(v49); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 256: v_log_f32_e32 v48, v45
	if (ex) { v48 = U(log2(flush(F(v45)))); }
	// 257: v_mul_f32_e32 v44, s0, v46
	if (ex) { float r0 = esc_fmul(F(s0), F(v46)); v44 = U(r0); }
	// 258: v_mul_f32_e32 v45, s1, v47
	if (ex) { float r0 = esc_fmul(F(s1), F(v47)); v45 = U(r0); }
	// 259: v_mul_f32_e32 v46, s2, v51
	if (ex) { float r0 = esc_fmul(F(s2), F(v51)); v46 = U(r0); }
	// 260: v_exp_f32_e32 v49, v49
	if (ex) { v49 = U(exp2(flush(F(v49)))); }
	// 261: v_fmac_f32_e32 v48, 4.0, v48
	if (ex) { precise float r0 = F(0x40800000u) * F(v48); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 262: v_sub_f32_e32 v43, v43, v49
	if (ex) { float r0 = esc_fsub(F(v43), F(v49)); v43 = U(r0); }
	// 263: v_exp_f32_sdwa v48, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v48))), 0.0, 1.0); v48 = U(cl); }
	// 264: v_mac_f32_e32 v49, 0.5, v43
	if (ex) { precise float r0 = F(0x3f000000u) * F(v43); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 265: v_mul_f32_e32 v47, 0x3dcccccd, v48
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v48)); v47 = U(r0); }
	// 266: v_mad_f32 v44, v44, v49, v47
	if (ex) { precise float r0 = F(v44) * F(v49); precise float r1 = r0 + F(v47); v44 = U(r1); }
	// 267: v_mad_f32 v45, v45, v49, v47
	if (ex) { precise float r0 = F(v45) * F(v49); precise float r1 = r0 + F(v47); v45 = U(r1); }
	// 268: v_mac_f32_e32 v47, v49, v46
	if (ex) { precise float r0 = F(v49) * F(v46); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 269: v_add_f32_sdwa v50, v44, v52 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v44), F(v52)); float cl = clamp(r0, 0.0, 1.0); v50 = U(cl); }
	// 270: v_add_f32_sdwa v44, v45, v53 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v45), F(v53)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 271: v_add_f32_sdwa v47, v47, v54 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v47), F(v54)); float cl = clamp(r0, 0.0, 1.0); v47 = U(cl); }
	ex = m106; // 272: s_mov_b64 exec, vcc
	m12 = m106; // 273: s_mov_b64 s[12:13], vcc
	// 274: v_add_f32_e32 v40, v42, v40
	if (ex) { float r0 = esc_fadd(F(v42), F(v40)); v40 = U(r0); }
	// 275: v_sub_f32_e32 v42, v50, v52
	if (ex) { float r0 = esc_fsub(F(v50), F(v52)); v42 = U(r0); }
	// 276: v_sub_f32_e32 v44, v44, v53
	if (ex) { float r0 = esc_fsub(F(v44), F(v53)); v44 = U(r0); }
	// 277: v_sub_f32_e32 v45, v47, v54
	if (ex) { float r0 = esc_fsub(F(v47), F(v54)); v45 = U(r0); }
	// 279: v_sub_f32_e32 v46, v34, v10
	if (ex) { float r0 = esc_fsub(F(v34), F(v10)); v46 = U(r0); }
	// 280: v_rsq_f32_e32 v43, v40
	if (ex) { v43 = U(inversesqrt(flush(F(v40)))); }
	// 281: v_mad_f32 v49, v39, v42, v52
	if (ex) { precise float r0 = F(v39) * F(v42); precise float r1 = r0 + F(v52); v49 = U(r1); }
	// 282: v_mad_f32 v50, v39, v44, v53
	if (ex) { precise float r0 = F(v39) * F(v44); precise float r1 = r0 + F(v53); v50 = U(r1); }
	// 283: v_mad_f32 v42, v39, v45, v54
	if (ex) { precise float r0 = F(v39) * F(v45); precise float r1 = r0 + F(v54); v42 = U(r1); }
	// 284: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 285: v_mul_f32_e32 v48, v43, v36
	if (ex) { float r0 = esc_fmul(F(v43), F(v36)); v48 = U(r0); }
	// 286: v_mov_b32_e32 v36, 0x3f4ccccd
	if (ex) { v36 = 0x3f4ccccdu; }
	// 287: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 288: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 289: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 290: v_mov_b32_e32 v45, 1.0
	if (ex) { v45 = 0x3f800000u; }
	// 291: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 292: v_mac_f32_e32 v10, v46, v39
	if (ex) { precise float r0 = F(v46) * F(v39); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 293: v_mul_f32_e32 v39, v43, v37
	if (ex) { float r0 = esc_fmul(F(v43), F(v37)); v39 = U(r0); }
	// 294: v_mul_f32_e32 v43, v43, v41
	if (ex) { float r0 = esc_fmul(F(v43), F(v41)); v43 = U(r0); }
	// 295: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	ex = ex && (F(s80) < F(v38)); // 296: v_cmpx_lt_f32_e32 s80, v38
	// 298: s_load_dwordx4 s[8:11], s[64:65], 0xc0
	s8 = ubo(30);
	s9 = ubo(31);
	s10 = ubo(32);
	// 299: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(33);
	// 302: image_sample v[7:9], v[12:13], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 303: v_mov_b32_e32 v36, vcc_lo
	if (ex) { v36 = s106; }
	// 304: v_mov_b32_e32 v45, s8
	if (ex) { v45 = s8; }
	// 305: v_mov_b32_e32 v44, s9
	if (ex) { v44 = s9; }
	// 306: v_mov_b32_e32 v41, s10
	if (ex) { v41 = s10; }
	// 308: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 309: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 310: v_mul_f32_e32 v38, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v38 = U(r0); }
	// 311: v_mac_f32_e32 v38, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 312: v_sub_f32_e32 v38, 1.0, v38
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v38 = U(r0); }
	// 313: v_max_f32_e32 v38, 0, v38
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v38))); }
	// 314: v_sqrt_f32_e32 v47, v38
	if (ex) { v47 = U(sqrt(flush(F(v38)))); }
	ex = m12; // 315: s_mov_b64 exec, s[12:13]
	// 316: v_sub_f32_e32 v38, v7, v48
	if (ex) { float r0 = esc_fsub(F(v7), F(v48)); v38 = U(r0); }
	// 317: v_sub_f32_e32 v46, v8, v39
	if (ex) { float r0 = esc_fsub(F(v8), F(v39)); v46 = U(r0); }
	// 318: v_sub_f32_e32 v47, v47, v43
	if (ex) { float r0 = esc_fsub(F(v47), F(v43)); v47 = U(r0); }
	// 319: v_sub_f32_e32 v7, v45, v49
	if (ex) { float r0 = esc_fsub(F(v45), F(v49)); v7 = U(r0); }
	// 320: v_sub_f32_e32 v8, v44, v50
	if (ex) { float r0 = esc_fsub(F(v44), F(v50)); v8 = U(r0); }
	// 321: v_mac_f32_e32 v48, v38, v35
	if (ex) { precise float r0 = F(v38) * F(v35); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 322: v_mac_f32_e32 v39, v46, v35
	if (ex) { precise float r0 = F(v46) * F(v35); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 323: v_mac_f32_e32 v43, v47, v35
	if (ex) { precise float r0 = F(v47) * F(v35); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 324: v_sub_f32_e32 v37, v41, v42
	if (ex) { float r0 = esc_fsub(F(v41), F(v42)); v37 = U(r0); }
	// 325: v_sub_f32_e32 v9, v9, v6
	if (ex) { float r0 = esc_fsub(F(v9), F(v6)); v9 = U(r0); }
	// 326: v_mul_f32_e32 v34, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v34 = U(r0); }
	// 327: v_sub_f32_e32 v36, v36, v10
	if (ex) { float r0 = esc_fsub(F(v36), F(v10)); v36 = U(r0); }
	// 328: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 329: v_mad_f32 v44, v35, v37, v42
	if (ex) { precise float r0 = F(v35) * F(v37); precise float r1 = r0 + F(v42); v44 = U(r1); }
	// 330: v_mad_f32 v9, v35, v9, v6
	if (ex) { precise float r0 = F(v35) * F(v9); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 331: v_mac_f32_e32 v34, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 332: v_mad_f32 v45, v35, v36, v10
	if (ex) { precise float r0 = F(v35) * F(v36); precise float r1 = r0 + F(v10); v45 = U(r1); }
	// 333: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 334: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 335: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 336: v_mac_f32_e32 v34, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 337: v_mac_f32_e32 v49, v7, v35
	if (ex) { precise float r0 = F(v7) * F(v35); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 338: v_mac_f32_e32 v50, v8, v35
	if (ex) { precise float r0 = F(v8) * F(v35); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 339: v_rsq_f32_e32 v34, v34
	if (ex) { v34 = U(inversesqrt(flush(F(v34)))); }
	// 340: v_mul_f32_e32 v36, v34, v48
	if (ex) { float r0 = esc_fmul(F(v34), F(v48)); v36 = U(r0); }
	// 341: v_mul_f32_e32 v35, v34, v39
	if (ex) { float r0 = esc_fmul(F(v34), F(v39)); v35 = U(r0); }
	// 342: v_mul_f32_e32 v34, v34, v43
	if (ex) { float r0 = esc_fmul(F(v34), F(v43)); v34 = U(r0); }
	ex = ex && (F(s80) < F(v33)); // 343: v_cmpx_lt_f32_e32 s80, v33
	// 345: s_load_dwordx2 vcc, s[64:65], 0x100
	s106 = ubo(34);
	s107 = ubo(35);
	// 347: v_mad_f32 v10, vcc_hi, v45, -v45
	if (ex) { precise float r0 = F(s107) * F(v45); precise float r1 = r0 + (-F(v45)); v10 = U(r1); }
	// 348: v_mad_f32 v40, vcc_lo, v49, -v49
	if (ex) { precise float r0 = F(s106) * F(v49); precise float r1 = r0 + (-F(v49)); v40 = U(r1); }
	// 349: v_mad_f32 v39, vcc_lo, v50, -v50
	if (ex) { precise float r0 = F(s106) * F(v50); precise float r1 = r0 + (-F(v50)); v39 = U(r1); }
	// 350: v_mad_f32 v38, vcc_lo, v44, -v44
	if (ex) { precise float r0 = F(s106) * F(v44); precise float r1 = r0 + (-F(v44)); v38 = U(r1); }
	// 351: v_mad_f32 v10, v33, v10, v45
	if (ex) { precise float r0 = F(v33) * F(v10); precise float r1 = r0 + F(v45); v10 = U(r1); }
	// 352: v_mad_f32 v40, v33, v40, v49
	if (ex) { precise float r0 = F(v33) * F(v40); precise float r1 = r0 + F(v49); v40 = U(r1); }
	// 353: v_mad_f32 v41, v33, v39, v50
	if (ex) { precise float r0 = F(v33) * F(v39); precise float r1 = r0 + F(v50); v41 = U(r1); }
	// 354: v_mad_f32 v42, v33, v38, v44
	if (ex) { precise float r0 = F(v33) * F(v38); precise float r1 = r0 + F(v44); v42 = U(r1); }
	ex = m12; // 355: s_mov_b64 exec, s[12:13]
	// 356: v_sub_f32_e32 v33, v40, v49
	if (ex) { float r0 = esc_fsub(F(v40), F(v49)); v33 = U(r0); }
	// 357: v_sub_f32_e32 v38, v41, v50
	if (ex) { float r0 = esc_fsub(F(v41), F(v50)); v38 = U(r0); }
	// 358: v_sub_f32_e32 v39, v42, v44
	if (ex) { float r0 = esc_fsub(F(v42), F(v44)); v39 = U(r0); }
	// 359: v_sub_f32_e32 v40, v10, v45
	if (ex) { float r0 = esc_fsub(F(v10), F(v45)); v40 = U(r0); }
	// 360: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 361: v_mad_f32 v7, v5, v33, v49
	if (ex) { precise float r0 = F(v5) * F(v33); precise float r1 = r0 + F(v49); v7 = U(r1); }
	// 362: v_mad_f32 v43, v5, v38, v50
	if (ex) { precise float r0 = F(v5) * F(v38); precise float r1 = r0 + F(v50); v43 = U(r1); }
	// 363: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 364: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 365: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 366: v_mac_f32_e32 v44, v39, v5
	if (ex) { precise float r0 = F(v39) * F(v5); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 367: v_mac_f32_e32 v45, v40, v5
	if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(v45); v45 = U(r1); }
	ex = ex && (F(s80) < F(v32)); // 368: v_cmpx_lt_f32_e32 s80, v32
	// 370: s_load_dword vcc_lo, s[64:65], 0x12c
	s106 = ubo(36);
	// 371: s_load_dwordx4 s[0:3], s[64:65], 0x110
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 373: v_mov_b32_e32 v10, vcc_lo
	if (ex) { v10 = s106; }
	// 374: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 375: v_mov_b32_e32 v38, s1
	if (ex) { v38 = s1; }
	// 376: v_mov_b32_e32 v37, s2
	if (ex) { v37 = s2; }
	ex = m12; // 377: s_mov_b64 exec, s[12:13]
	m106 = m12; // 378: s_mov_b64 vcc, s[12:13]
	// 379: v_sub_f32_e32 v6, v6, v7
	if (ex) { float r0 = esc_fsub(F(v6), F(v7)); v6 = U(r0); }
	// 380: v_sub_f32_e32 v32, v38, v43
	if (ex) { float r0 = esc_fsub(F(v38), F(v43)); v32 = U(r0); }
	// 381: v_sub_f32_e32 v37, v37, v44
	if (ex) { float r0 = esc_fsub(F(v37), F(v44)); v37 = U(r0); }
	// 382: v_sub_f32_e32 v38, v10, v45
	if (ex) { float r0 = esc_fsub(F(v10), F(v45)); v38 = U(r0); }
	// 383: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 384: v_mad_f32 v39, v4, v6, v7
	if (ex) { precise float r0 = F(v4) * F(v6); precise float r1 = r0 + F(v7); v39 = U(r1); }
	// 385: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 386: v_mac_f32_e32 v43, v32, v4
	if (ex) { precise float r0 = F(v32) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 387: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 388: v_mac_f32_e32 v44, v37, v4
	if (ex) { precise float r0 = F(v37) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 389: v_mac_f32_e32 v45, v38, v4
	if (ex) { precise float r0 = F(v38) * F(v4); precise float r1 = r0 + F(v45); v45 = U(r1); }
	ex = ex && (F(s80) < F(v31)); // 390: v_cmpx_lt_f32_e32 s80, v31
	// 392: s_load_dwordx4 s[0:3], s[64:65], 0x150
	s0 = ubo(40);
	s1 = ubo(41);
	s2 = ubo(42);
	// 394: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 395: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 396: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m106; // 397: s_mov_b64 exec, vcc
	// 398: s_load_dword s18, s[68:69], 0x300
	s18 = ubo(43);
	// 399: v_mad_f32 v10, v10, v39, -v39
	if (ex) { precise float r0 = F(v10) * F(v39); precise float r1 = r0 + (-F(v39)); v10 = U(r1); }
	// 400: v_mad_f32 v32, v32, v43, -v43
	if (ex) { precise float r0 = F(v32) * F(v43); precise float r1 = r0 + (-F(v43)); v32 = U(r1); }
	// 401: v_mad_f32 v33, v5, v44, -v44
	if (ex) { precise float r0 = F(v5) * F(v44); precise float r1 = r0 + (-F(v44)); v33 = U(r1); }
	// 402: v_sub_f32_e32 v5, 0x3f4ccccd, v45
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v45)); v5 = U(r0); }
	m106 = ex && (F(s81) > F(s80)); // 403: v_cmp_gt_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 404: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 405: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 406: v_mac_f32_e32 v39, v10, v30
	if (ex) { precise float r0 = F(v10) * F(v30); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 407: v_mac_f32_e32 v43, v32, v30
	if (ex) { precise float r0 = F(v32) * F(v30); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 408: v_mac_f32_e32 v44, v33, v30
	if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 409: v_mac_f32_e32 v45, v5, v30
	if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 410: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 411: s_load_dword s19, s[68:69], 0x970
	s19 = ubo(44);
	bool c411 = m106; // 412: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c411) {
		// 413: s_load_dwordx2 vcc, s[64:65], 0x198
		s106 = ubo(45);
		s107 = ubo(46);
		// 415: s_load_dword s16, s[64:65], 0x190
		s16 = ubo(47);
		// 417: v_mad_f32 v7, s18, vcc_lo, v12
		if (ex) { precise float r0 = F(s18) * F(s106); precise float r1 = r0 + F(v12); v7 = U(r1); }
		// 418: v_mad_f32 v8, s18, vcc_hi, v13
		if (ex) { precise float r0 = F(s18) * F(s107); precise float r1 = r0 + F(v13); v8 = U(r1); }
		// 419: image_sample v[4:6], v[12:13], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 420: v_mul_f32_sdwa v30, s19, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s16)); v30 = U(r0); }
		// 421: image_sample v7, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 423: v_mul_f32_e32 v8, v30, v4
		if (ex) { float r0 = esc_fmul(F(v30), F(v4)); v8 = U(r0); }
		// 425: v_mul_f32_e32 v4, v30, v7
		if (ex) { float r0 = esc_fmul(F(v30), F(v7)); v4 = U(r0); }
		// 426: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 427: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 428: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	m106 = ex && (F(s80) < F(v24)); // 429: v_cmp_lt_f32_e32 vcc, s80, v24
	// 430: v_mul_f32_e32 v40, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v40 = U(r0); }
	// 431: v_mul_f32_e32 v41, v5, v23
	if (ex) { float r0 = esc_fmul(F(v5), F(v23)); v41 = U(r0); }
	// 432: v_mul_f32_e32 v42, v4, v23
	if (ex) { float r0 = esc_fmul(F(v4), F(v23)); v42 = U(r0); }
	// 433: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 434: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 435: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	s20 = 0x3f800000u; // 436: s_mov_b32 s20, 1.0
	bool c436 = subgroupAny(m106); // 437: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c436) {
		// 438: s_load_dwordx2 s[12:13], s[64:65], 0x200
		s12 = ubo(48);
		s13 = ubo(49);
		// 440: s_load_dwordx2 s[14:15], s[64:65], 0x1e0
		s14 = ubo(50);
		s15 = ubo(51);
		// 441: s_load_dwordx2 s[16:17], s[64:65], 0x1d0
		s16 = ubo(52);
		s17 = ubo(53);
		// 442: s_load_dword vcc_lo, s[64:65], 0x1d8
		s106 = ubo(54);
		// 443: s_load_dwordx4 s[8:11], s[64:65], 0x1c0
		s8 = ubo(55);
		s9 = ubo(56);
		s10 = ubo(57);
		// 444: s_load_dword s20, s[64:65], 0x1f0
		s20 = ubo(58);
		// 446: v_mad_f32 v4, s18, s12, v12
		if (ex) { precise float r0 = F(s18) * F(s12); precise float r1 = r0 + F(v12); v4 = U(r1); }
		// 447: v_mad_f32 v5, s18, s13, v13
		if (ex) { precise float r0 = F(s18) * F(s13); precise float r1 = r0 + F(v13); v5 = U(r1); }
		// 448: v_mul_f32_e32 v30, s14, v34
		if (ex) { float r0 = esc_fmul(F(s14), F(v34)); v30 = U(r0); }
		// 449: v_sub_f32_sdwa v24, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v24 = U(r0); }
		// 450: v_mul_f32_sdwa v13, s19, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s8)); v13 = U(r0); }
		// 451: v_mul_f32_sdwa v12, s19, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s9)); v12 = U(r0); }
		// 452: image_sample v[4:5], v[4:5], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 453: v_mul_f32_sdwa v23, s19, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s10)); v23 = U(r0); }
		// 454: v_rcp_f32_e32 v24, v24
		if (ex) { v24 = U((1.0 / flush(F(v24)))); }
		// 456: v_mad_f32 v37, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 457: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 458: v_mul_f32_e32 v4, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
		// 459: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 460: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 461: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 462: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 463: v_mul_f32_e32 v6, v4, v36
		if (ex) { float r0 = esc_fmul(F(v4), F(v36)); v6 = U(r0); }
		// 464: v_mul_f32_e32 v7, v4, v35
		if (ex) { float r0 = esc_fmul(F(v4), F(v35)); v7 = U(r0); }
		// 465: v_madak_f32 v4, v4, v34, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v34); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 466: v_mac_f32_e32 v6, v37, v30
		if (ex) { precise float r0 = F(v37) * F(v30); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 467: v_mac_f32_e32 v7, v5, v30
		if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 468: v_mul_f32_e32 v30, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v30 = U(r0); }
		// 469: v_mac_f32_e32 v30, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 470: v_mac_f32_e32 v30, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 471: v_rsq_f32_e32 v30, v30
		if (ex) { v30 = U(inversesqrt(flush(F(v30)))); }
		// 472: v_mul_f32_e32 v38, s15, v30
		if (ex) { float r0 = esc_fmul(F(s15), F(v30)); v38 = U(r0); }
		// 473: v_mad_f32 v4, v4, v30, -1.0
		if (ex) { precise float r0 = F(v4) * F(v30); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 474: v_mul_f32_e32 v30, v38, v6
		if (ex) { float r0 = esc_fmul(F(v38), F(v6)); v30 = U(r0); }
		// 475: v_mul_f32_e32 v5, v38, v7
		if (ex) { float r0 = esc_fmul(F(v38), F(v7)); v5 = U(r0); }
		// 476: v_mad_f32 v4, s15, v4, 1.0
		if (ex) { precise float r0 = F(s15) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 477: v_mul_f32_e32 v38, v55, v30
		if (ex) { float r0 = esc_fmul(F(v55), F(v30)); v38 = U(r0); }
		// 478: v_mul_f32_e32 v37, v21, v30
		if (ex) { float r0 = esc_fmul(F(v21), F(v30)); v37 = U(r0); }
		// 479: v_mul_f32_e32 v6, v20, v30
		if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v6 = U(r0); }
		// 480: v_mad_f32 v7, v25, v5, v38
		if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v38); v7 = U(r1); }
		// 481: v_mad_f32 v8, v26, v5, v37
		if (ex) { precise float r0 = F(v26) * F(v5); precise float r1 = r0 + F(v37); v8 = U(r1); }
		// 482: v_mac_f32_e32 v6, v5, v14
		if (ex) { precise float r0 = F(v5) * F(v14); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 483: v_mac_f32_e32 v7, v4, v17
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 484: v_mac_f32_e32 v8, v4, v16
		if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 485: v_mac_f32_e32 v6, v4, v18
		if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 486: v_mul_f32_e32 v4, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v4 = U(r0); }
		// 487: v_mul_f32_e32 v5, v7, v29
		if (ex) { float r0 = esc_fmul(F(v7), F(v29)); v5 = U(r0); }
		// 488: v_mac_f32_e32 v4, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 489: v_mac_f32_e32 v5, v27, v8
		if (ex) { precise float r0 = F(v27) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 490: v_mad_f32 v27, v6, v6, v4
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v27 = U(r1); }
		// 491: v_mad_f32 v4, v6, v28, v5
		if (ex) { precise float r0 = F(v6) * F(v28); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 492: v_rsq_f32_e32 v5, v27
		if (ex) { v5 = U(inversesqrt(flush(F(v27)))); }
		// 493: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 494: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 495: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 496: v_mul_f32_e32 v4, s16, v4
		if (ex) { float r0 = esc_fmul(F(s16), F(v4)); v4 = U(r0); }
		// 497: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 498: v_add_f32_sdwa v4, -s17, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v4))); v4 = U(r0); }
		// 499: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 500: v_mul_f32_sdwa v5, v24, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v24), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 501: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 502: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 503: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 504: v_mul_f32_e32 v4, v13, v5
		if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v4 = U(r0); }
		// 505: v_mul_f32_e32 v24, v12, v5
		if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v24 = U(r0); }
		// 506: v_mul_f32_e32 v5, v23, v5
		if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v5 = U(r0); }
	}
	// 507: v_mul_f32_e32 v12, v55, v36
	if (ex) { float r0 = esc_fmul(F(v55), F(v36)); v12 = U(r0); }
	// 508: v_mul_f32_e32 v13, v21, v36
	if (ex) { float r0 = esc_fmul(F(v21), F(v36)); v13 = U(r0); }
	// 509: v_mul_f32_e32 v22, v20, v36
	if (ex) { float r0 = esc_fmul(F(v20), F(v36)); v22 = U(r0); }
	// 510: v_interp_p1_f32_e32 v21, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 511: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 512: v_mad_f32 v23, v25, v35, v12
	if (ex) { precise float r0 = F(v25) * F(v35); precise float r1 = r0 + F(v12); v23 = U(r1); }
	// 513: v_mad_f32 v12, v26, v35, v13
	if (ex) { precise float r0 = F(v26) * F(v35); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 514: v_mad_f32 v13, v14, v35, v22
	if (ex) { precise float r0 = F(v14) * F(v35); precise float r1 = r0 + F(v22); v13 = U(r1); }
	if (ex) v21 = iattr(0, 2); // 515: v_interp_p2_f32_e32 v21, v1, attr0.z
	// 516: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 517: v_mac_f32_e32 v23, v34, v17
	if (ex) { precise float r0 = F(v34) * F(v17); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 518: v_mac_f32_e32 v12, v34, v16
	if (ex) { precise float r0 = F(v34) * F(v16); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 519: v_mac_f32_e32 v13, v34, v18
	if (ex) { precise float r0 = F(v34) * F(v18); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 520: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	if (ex) v20 = iattr(0, 1); // 521: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 522: v_mul_f32_e32 v22, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v22 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 523: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 524: v_mad_f32 v1, v11, s20, -v11
	if (ex) { precise float r0 = F(v11) * F(s20); precise float r1 = r0 + (-F(v11)); v1 = U(r1); }
	// 525: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(59);
	// 526: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	// 527: v_mad_f32 v14, v12, v12, v22
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v22); v14 = U(r1); }
	// 528: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 529: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(60);
	s1 = ubo(61);
	// 530: v_mac_f32_e32 v11, v1, v19
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 531: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 532: v_mac_f32_e32 v14, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 533: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 534: v_mac_f32_e32 v40, v19, v4
	if (ex) { precise float r0 = F(v19) * F(v4); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 535: v_mac_f32_e32 v41, v19, v24
	if (ex) { precise float r0 = F(v19) * F(v24); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 537: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 538: v_rsq_f32_e32 v7, v14
	if (ex) { v7 = U(inversesqrt(flush(F(v14)))); }
	// 539: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 540: v_mac_f32_e32 v42, v19, v5
	if (ex) { precise float r0 = F(v19) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 541: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 542: s_mov_b64 s[2:3], exec
	// 543: v_mul_f32_e32 v8, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v8 = U(r0); }
	// 544: v_mul_f32_e32 v14, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v14 = U(r0); }
	// 545: v_mul_f32_e32 v6, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v6 = U(r0); }
	// 546: v_mad_f32 v2, |v7|, |v12|, |v8|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v12)); precise float r1 = r0 + abs(F(v8)); v2 = U(r1); }
	// 547: v_mac_f32_e64 v2, |v13|, |v7|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 548: v_rcp_f32_e32 v12, v2
	if (ex) { v12 = U((1.0 / flush(F(v2)))); }
	// 549: v_mul_f32_e32 v7, v12, v14
	if (ex) { float r0 = esc_fmul(F(v12), F(v14)); v7 = U(r0); }
	// 550: v_mul_f32_e32 v8, v12, v8
	if (ex) { float r0 = esc_fmul(F(v12), F(v8)); v8 = U(r0); }
	// 551: v_mul_f32_e32 v12, v12, v6
	if (ex) { float r0 = esc_fmul(F(v12), F(v6)); v12 = U(r0); }
	// 552: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 553: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 555: v_cmp_le_f32_e32 vcc, 0, v8
	// 556: v_add_f32_sdwa v6, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v6 = U(r0); }
	// 557: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 558: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 559: v_cmp_le_f32_e32 vcc, 0, v12
	// 560: v_cndmask_b32_sdwa v12, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v7))) : v7); }
	ex = m2; // 561: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 562: s_bfm_b32 vcc_lo, 4, 20
	// 563: v_fma_f32 v13, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 564: v_log_f32_sdwa v19, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v44))))); }
	// 565: v_log_f32_sdwa v8, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v43))))); }
	// 566: v_max_f32_sdwa v12, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v12 = U(cl); }
	// 567: v_add_f32_sdwa v7, |v17|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v17)), abs(F(v16))); v7 = U(r0); }
	// 568: v_mad_f32 v14, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 569: v_mul_f32_e32 v15, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v15 = U(r0); }
	// 570: v_fma_f32 v13, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 571: v_mul_f32_e32 v6, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v6 = U(r0); }
	// 572: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 573: v_cvt_u32_f32_e32 v20, v14
	if (ex) { v20 = cvt_u32(F(v14)); }
	// 574: v_exp_f32_e32 v19, v15
	if (ex) { v19 = U(exp2(flush(F(v15)))); }
	// 575: v_log_f32_sdwa v11, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v39))))); }
	// 576: v_mad_f32 v12, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 577: v_add_f32_sdwa v14, v7, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v18))); v14 = U(r0); }
	// 578: v_and_b32_e32 v15, 0xfff, v20
	if (ex) { v15 = (0x00000fffu & v20); }
	// 579: v_mad_f32 v13, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 580: v_mul_f32_e32 v7, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v7 = U(r0); }
	// 581: v_cvt_pk_u8_f32 v19, v6, 3, 0
	if (ex) { v19 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 582: v_exp_f32_e32 v20, v8
	if (ex) { v20 = U(exp2(flush(F(v8)))); }
	// 583: v_mul_f32_e32 v11, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v11 = U(r0); }
	// 584: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 585: v_rcp_f32_e32 v8, v14
	if (ex) { v8 = U((1.0 / flush(F(v14)))); }
	// 586: v_lshlrev_b32_e32 v6, 12, v15
	if (ex) { v6 = (v15 << (0x0000000cu & 31u)); }
	// 587: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 588: v_max_f32_sdwa v10, 0, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v45)), 0.0, 1.0); v10 = U(cl); }
	// 589: v_cvt_pk_u8_f32 v7, v7, 2, v19
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v19); }
	// 590: v_mul_f32_e32 v14, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v14 = U(r0); }
	// 591: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 592: v_lshl_or_b32 v12, v12, 4, 0x8001
	if (ex) { v12 = ((v12 << (0x00000004u & 31u)) | 0x00008001u); }
	// 593: v_max_f32_sdwa v15, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v15 = U(cl); }
	// 594: v_mul_f32_e32 v9, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v9 = U(r0); }
	// 595: v_and_or_b32 v6, 0xfff, v13, v6
	if (ex) { v6 = ((0x00000fffu & v13) | v6); }
	// 596: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 597: v_cvt_pk_u8_f32 v7, v14, 1, v7
	if (ex) { v7 = cvt_pk_u8(F(v14), 0x00000001u, v7); }
	// 598: v_mul_f32_e32 v13, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v13 = U(r0); }
	// 599: v_and_or_b32 v12, 0xff0080f1, v12, vcc_lo
	if (ex) { v12 = ((0xff0080f1u & v12) | s106); }
	// 600: v_mul_f32_e32 v14, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v14 = U(r0); }
	// 601: v_mul_f32_e32 v11, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v11 = U(r0); }
	// 602: v_cvt_pk_u8_f32 v6, v10, 3, v6
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000003u, v6); }
	// 603: v_cvt_pk_u8_f32 v7, v13, 0, v7
	if (ex) { v7 = cvt_pk_u8(F(v13), 0x00000000u, v7); }
	// 604: v_mul_f32_e32 v10, v16, v8
	if (ex) { float r0 = esc_fmul(F(v16), F(v8)); v10 = U(r0); }
	// 605: v_cvt_pk_u8_f32 v8, v14, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000003u, v12); }
	// 606: v_mov_b32_e32 v12, v11
	if (ex) { v12 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 607: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 609: v_cmp_le_f32_e32 vcc, 0, v11
	// 610: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 611: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 612: v_cmp_le_f32_e32 vcc, 0, v10
	// 613: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 614: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 615: s_mov_b64 exec, s[2:3]
	// 616: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 617: v_mul_f32_e32 v4, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v4 = U(r0); }
	// 618: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 619: v_mul_f32_e32 v3, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v3 = U(r0); }
	// 620: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 621: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 622: v_mul_f32_e32 v5, 0x3a83126f, v40
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v40)); v5 = U(r0); }
	// 623: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 624: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 625: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 626: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 627: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 628: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 629: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 630: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 631: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 632: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 633: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 634: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m66; // 635: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 636: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 637: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 638: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 639: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 640: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 641: exp mrt5 v1, v1, v2, v2 done compr
}
