// GENERADO por tools/rn/escena/gen.py desde 3fa7a31c4ecd9f62 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s72 = 0x3d4ccccdu; // 5: s_mov_b32 s72, 0x3d4ccccd
	// 7: s_load_dword s70, s[56:57], 0x38
	s70 = ubo(0);
	// 8: s_load_dword s71, s[56:57], 0x130
	s71 = ubo(1);
	// 9: s_load_dwordx2 s[2:3], s[56:57], 0x1e0
	s2 = ubo(2);
	s3 = ubo(3);
	// 12: s_load_dwordx2 s[68:69], s[56:57], 0x104
	s68 = ubo(4);
	s69 = ubo(5);
	// 13: s_load_dwordx2 s[66:67], s[56:57], 0x168
	s66 = ubo(6);
	s67 = ubo(7);
	// 16: s_load_dwordx2 s[0:1], s[56:57], 0xc8
	s0 = ubo(8);
	s1 = ubo(9);
	m58 = ex; // 19: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 20: s_wqm_b64 exec, exec
	// 22: s_load_dwordx2 s[64:65], s[60:61], 0x6b4
	s64 = ubo(10);
	s65 = ubo(11);
	if (ex) v9 = imov(1, 3, 2); // 23: v_interp_mov_f32_e32 v9, p0, attr1.w
	if (ex) v11 = imov(1, 3, 0); // 24: v_interp_mov_f32_e32 v11, p10, attr1.w
	if (ex) v10 = imov(1, 3, 1); // 25: v_interp_mov_f32_e32 v10, p20, attr1.w
	m106 = ex && (0x00000000u != v4); // 26: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v4 = imov(3, 0, 2); // 27: v_interp_mov_f32_e32 v4, p0, attr3.x
	if (ex) v6 = imov(3, 0, 0); // 28: v_interp_mov_f32_e32 v6, p10, attr3.x
	if (ex) v7 = imov(3, 0, 1); // 29: v_interp_mov_f32_e32 v7, p20, attr3.x
	// 30: v_fma_mix_f32 v12, 1.0, v11, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v9 >> 16u)))); v12 = U(r0); }
	// 31: v_fma_mix_f32 v8, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v8 = U(r0); }
	if (ex) v23 = imov(1, 2, 2); // 32: v_interp_mov_f32_e32 v23, p0, attr1.z
	if (ex) v25 = imov(1, 2, 0); // 33: v_interp_mov_f32_e32 v25, p10, attr1.z
	if (ex) v24 = imov(1, 2, 1); // 34: v_interp_mov_f32_e32 v24, p20, attr1.z
	// 35: v_fma_mix_f32 v16, v0, v12, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v9 >> 16u))); v16 = U(r0); }
	// 36: v_fma_mix_f32 v13, 1.0, v11, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v9))); v13 = U(r0); }
	// 37: v_fma_mix_f32 v11, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v11 = U(r0); }
	// 38: v_fma_mix_f32 v10, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v10 = U(r0); }
	// 39: v_fma_mix_f32 v5, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 40: v_fma_mix_f32 v6, 1.0, v7, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v4 >> 16u)))); v6 = U(r0); }
	// 41: v_fma_mix_f32 v7, 1.0, v7, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v4))); v7 = U(r0); }
	// 42: v_mac_f32_e32 v16, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 43: v_fma_mix_f32 v17, v0, v13, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v9)); v17 = U(r0); }
	if (ex) v9 = imov(2, 0, 2); // 44: v_interp_mov_f32_e32 v9, p0, attr2.x
	// 45: v_fma_mix_f32 v14, v0, v10, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v4)); v14 = U(r0); }
	if (ex) v15 = imov(3, 2, 0); // 46: v_interp_mov_f32_e32 v15, p10, attr3.z
	if (ex) v12 = imov(3, 2, 1); // 47: v_interp_mov_f32_e32 v12, p20, attr3.z
	// 48: v_mac_f32_e32 v17, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 49: v_sub_nc_u32_e32 v11, 0, v9
	if (ex) { v11 = (0x00000000u - v9); }
	// 50: v_mac_f32_e32 v14, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v7 = imov(3, 3, 0); // 51: v_interp_mov_f32_e32 v7, p10, attr3.w
	if (ex) v38 = imov(3, 1, 2); // 52: v_interp_mov_f32_e32 v38, p0, attr3.y
	if (ex) v27 = imov(3, 1, 0); // 53: v_interp_mov_f32_e32 v27, p10, attr3.y
	// 54: v_fma_mix_f32 v8, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v8 = U(r0); }
	// 55: v_max_f32_sdwa v4, s72, s68 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s72), F(s68))); }
	// 56: v_max_f32_sdwa v5, s72, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s72), F(s66))); }
	if (ex) v28 = imov(3, 1, 1); // 57: v_interp_mov_f32_e32 v28, p20, attr3.y
	// 58: v_fma_mix_f32 v50, 1.0, v27, -v38 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v38))); v50 = U(r0); }
	// 59: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	if (ex) v6 = imov(3, 3, 1); // 60: v_interp_mov_f32_e32 v6, p20, attr3.w
	// 61: v_rcp_f32_e32 v30, v5
	if (ex) { v30 = U((1.0 / flush(F(v5)))); }
	// 62: v_cndmask_b32_sdwa v19, -v16, v16, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? v16 : U((-F(v16)))); }
	// 63: v_cndmask_b32_sdwa v18, -v14, v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v14 : U((-F(v14)))); }
	if (ex) v14 = imov(3, 2, 2); // 64: v_interp_mov_f32_e32 v14, p0, attr3.z
	// 65: v_cndmask_b32_sdwa v20, -v8, v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? v8 : U((-F(v8)))); }
	// 66: v_cndmask_b32_e32 v13, v11, v9, vcc
	if (ex) { v13 = (m106 ? v9 : v11); }
	m106 = ex && !(F(s71) <= F(s70)); // 67: v_cmp_nle_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	if (ex) v11 = imov(3, 3, 2); // 68: v_interp_mov_f32_e32 v11, p0, attr3.w
	// 69: v_fma_mix_f32 v49, 1.0, v12, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v14 >> 16u)))); v49 = U(r0); }
	// 70: v_fma_mix_f32 v26, 1.0, v12, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v14))); v26 = U(r0); }
	// 71: v_cvt_f32_i32_e32 v13, v13
	if (ex) { v13 = U(float(int(v13))); }
	// 72: v_rcp_f32_e32 v29, v4
	if (ex) { v29 = U((1.0 / flush(F(v4)))); }
	// 73: v_fma_mix_f32 v22, 1.0, v7, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v11))); v22 = U(r0); }
	// 74: v_fma_mix_f32 v16, 1.0, v7, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v11 >> 16u)))); v16 = U(r0); }
	// 75: v_fma_mix_f32 v7, 1.0, v6, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v11 >> 16u)))); v7 = U(r0); }
	// 76: v_cndmask_b32_sdwa v33, 0, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v33 = (m106 ? s71 : 0x00000000u); }
	// 77: s_load_dword vcc_lo, s[56:57], 0x1cc
	s106 = ubo(12);
	// 78: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 80: v_rcp_f32_e32 v10, vcc_lo
	if (ex) { v10 = U((1.0 / flush(F(s106)))); }
	// 81: v_fma_mix_f32 v16, v0, v16, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v11 >> 16u))); v16 = U(r0); }
	// 82: v_mov_b32_e32 v44, 0x3f4ccccd
	if (ex) { v44 = 0x3f4ccccdu; }
	// 83: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 84: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 85: v_mul_f32_sdwa v10, s2, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v10)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 86: v_mac_f32_e32 v16, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 87: v_fma_mix_f32 v7, 1.0, v25, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v23 >> 16u)))); v7 = U(r0); }
	// 88: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 89: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 90: v_mul_f32_e32 v32, s3, v10
	if (ex) { float r0 = esc_fmul(F(s3), F(v10)); v32 = U(r0); }
	// 91: v_fma_mix_f32 v10, 1.0, v6, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v11))); v10 = U(r0); }
	// 92: v_fma_mix_f32 v11, v0, v22, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v11)); v11 = U(r0); }
	// 93: v_fma_mix_f32 v6, 1.0, v24, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v23 >> 16u)))); v6 = U(r0); }
	// 94: v_fma_mix_f32 v22, 1.0, v15, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v14))); v22 = U(r0); }
	m106 = ex && !(F(v32) <= F(s70)); // 95: v_cmp_nle_f32_sdwa vcc, v32, s70 src0_sel:DWORD src1_sel:DWORD
	// 96: v_fma_mix_f32 v15, 1.0, v15, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v14 >> 16u)))); v15 = U(r0); }
	// 97: v_mac_f32_e32 v11, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 98: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 99: v_fma_mix_f32 v42, v0, v22, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v14)); v42 = U(r0); }
	// 100: v_cndmask_b32_e32 v21, 0, v32, vcc
	if (ex) { v21 = (m106 ? v32 : 0x00000000u); }
	m106 = ex && (F(s65) >= F(0x00000000u)); // 101: v_cmp_ge_f32_sdwa vcc, s65, 0 src0_sel:DWORD src1_sel:DWORD
	// 102: image_sample v[10:11], [v11, v16], s[12:19], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v11), F(v16))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 103: v_fma_mix_f32 v16, v0, v7, v23 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v23 >> 16u))); v16 = U(r0); }
	// 104: v_max_f32_sdwa v7, s72, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s72), F(s0))); }
	// 105: v_fma_mix_f32 v15, v0, v15, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v14 >> 16u))); v15 = U(r0); }
	// 106: v_fma_mix_f32 v14, v0, v50, v38 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v50), f16tof32(v38)); v14 = U(r0); }
	// 107: v_mad_f32 v26, v1, v26, v42
	if (ex) { precise float r0 = F(v1) * F(v26); precise float r1 = r0 + F(v42); v26 = U(r1); }
	// 108: v_mac_f32_e32 v16, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 109: v_rcp_f32_e32 v31, v7
	if (ex) { v31 = U((1.0 / flush(F(v7)))); }
	// 110: v_mad_f32 v22, v1, v49, v15
	if (ex) { precise float r0 = F(v1) * F(v49); precise float r1 = r0 + F(v15); v22 = U(r1); }
	// 111: v_fma_mix_f32 v49, 1.0, v27, -v38 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v38 >> 16u)))); v49 = U(r0); }
	// 112: v_fma_mix_f32 v15, 1.0, v28, -v38 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v38))); v15 = U(r0); }
	// 113: image_sample v[4:7], v[16:17], s[4:11], s[52:55] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 114: image_sample v[52:54], v[16:17], s[28:35], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v16), F(v17))); if (ex) { v52 = U(r[0]); v53 = U(r[1]); v54 = U(r[2]); } }
	// 115: v_fma_mix_f32 v27, 1.0, v28, -v38 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v38 >> 16u)))); v27 = U(r0); }
	// 116: v_fma_mix_f32 v49, v0, v49, v38 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v49), f16tof32((v38 >> 16u))); v49 = U(r0); }
	// 117: v_mul_f32_e32 v28, v18, v26
	if (ex) { float r0 = esc_fmul(F(v18), F(v26)); v28 = U(r0); }
	m62 = ex; // 118: s_mov_b64 s[62:63], exec
	// 119: v_mad_f32 v27, v1, v27, v49
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v49); v27 = U(r1); }
	// 120: v_mul_f32_e32 v49, v19, v27
	if (ex) { float r0 = esc_fmul(F(v19), F(v27)); v49 = U(r0); }
	// 121: v_mac_f32_e64 v28, -v20, v27
	if (ex) { precise float r0 = (-F(v20)) * F(v27); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 123: v_cndmask_b32_sdwa v51, v10, s65, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v51 = (m106 ? s65 : v10); }
	m106 = ex && (F(s64) >= F(0x00000000u)); // 124: v_cmp_ge_f32_sdwa vcc, s64, 0 src0_sel:DWORD src1_sel:DWORD
	// 125: v_cndmask_b32_sdwa v10, v11, s64, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? s64 : v11); }
	m106 = ex && !(F(v51) <= F(s70)); // 126: v_cmp_nle_f32_sdwa vcc, v51, s70 src0_sel:DWORD src1_sel:DWORD
	// 128: v_mad_f32 v34, 2.0, s69, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v5); v34 = U(r1); }
	// 129: v_cndmask_b32_e32 v36, 0, v51, vcc
	if (ex) { v36 = (m106 ? v51 : 0x00000000u); }
	// 130: s_load_dword vcc_hi, s[56:57], 0x78
	s107 = ubo(13);
	// 131: s_load_dword vcc_lo, s[56:57], 0x68
	s106 = ubo(14);
	// 133: v_mad_f32 v35, 2.0, vcc_hi, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v4); v35 = U(r1); }
	// 134: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 135: v_mad_f32 v4, 2.0, s1, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s1); precise float r1 = r0 + F(v6); v4 = U(r1); }
	// 136: v_add_f32_e32 v6, -1.0, v35
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v35)); v6 = U(r0); }
	// 137: v_add_f32_e32 v5, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v5 = U(r0); }
	// 138: v_add_f32_e32 v4, -1.0, v34
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v34)); v4 = U(r0); }
	// 139: v_mul_f32_sdwa v6, v11, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 140: v_mul_f32_e32 v48, v10, v6
	if (ex) { float r0 = esc_fmul(F(v10), F(v6)); v48 = U(r0); }
	// 141: image_sample v[10:12], v[16:17], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v16), F(v17))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	m106 = ex && !(F(v48) <= F(s70)); // 142: v_cmp_nle_f32_sdwa vcc, v48, s70 src0_sel:DWORD src1_sel:DWORD
	// 143: v_cndmask_b32_e32 v45, 0, v48, vcc
	if (ex) { v45 = (m106 ? v48 : 0x00000000u); }
	// 144: s_load_dword vcc_lo, s[56:57], 0xb8
	s106 = ubo(15);
	// 146: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	// 147: v_mul_f32_sdwa v5, v6, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 148: v_add_f32_e32 v5, s0, v5
	if (ex) { float r0 = esc_fadd(F(s0), F(v5)); v5 = U(r0); }
	// 149: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 150: v_mul_f32_e32 v39, v31, v5
	if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v39 = U(r0); }
	// 151: v_mad_f32 v5, 2.0, s67, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v7); v5 = U(r1); }
	// 152: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	m106 = ex && !(F(v39) <= F(s70)); // 153: v_cmp_nle_f32_sdwa vcc, v39, s70 src0_sel:DWORD src1_sel:DWORD
	// 154: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 155: v_cndmask_b32_e32 v37, 0, v39, vcc
	if (ex) { v37 = (m106 ? v39 : 0x00000000u); }
	// 156: s_load_dword vcc_lo, s[56:57], 0x158
	s106 = ubo(16);
	// 158: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	// 159: v_mul_f32_sdwa v5, v6, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 160: v_add_f32_e32 v5, s66, v5
	if (ex) { float r0 = esc_fadd(F(s66), F(v5)); v5 = U(r0); }
	// 161: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 162: v_mul_f32_e32 v35, v30, v5
	if (ex) { float r0 = esc_fmul(F(v30), F(v5)); v35 = U(r0); }
	// 163: v_mad_f32 v30, v1, v15, v14
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v14); v30 = U(r1); }
	m106 = ex && !(F(v35) <= F(s70)); // 164: v_cmp_nle_f32_sdwa vcc, v35, s70 src0_sel:DWORD src1_sel:DWORD
	// 165: v_mul_f32_e32 v38, v20, v30
	if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v38 = U(r0); }
	// 166: v_mac_f32_e64 v49, -v18, v30
	if (ex) { precise float r0 = (-F(v18)) * F(v30); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 167: v_cndmask_b32_e32 v34, 0, v35, vcc
	if (ex) { v34 = (m106 ? v35 : 0x00000000u); }
	// 168: s_load_dword vcc_lo, s[56:57], 0xf8
	s106 = ubo(17);
	// 169: v_mac_f32_e64 v38, -v19, v26
	if (ex) { precise float r0 = (-F(v19)) * F(v26); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 171: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 172: v_mul_f32_e32 v31, v13, v38
	if (ex) { float r0 = esc_fmul(F(v13), F(v38)); v31 = U(r0); }
	// 173: v_mul_f32_sdwa v4, v5, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 175: v_mad_f32 v38, 2.0, v52, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v52); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 176: v_add_f32_e32 v4, s68, v4
	if (ex) { float r0 = esc_fadd(F(s68), F(v4)); v4 = U(r0); }
	// 177: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 178: v_mul_f32_e32 v41, v29, v4
	if (ex) { float r0 = esc_fmul(F(v29), F(v4)); v41 = U(r0); }
	// 179: image_sample v[4:6], v[16:17], s[44:51], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	// 180: v_mul_f32_e32 v29, v13, v28
	if (ex) { float r0 = esc_fmul(F(v13), F(v28)); v29 = U(r0); }
	// 181: v_mul_f32_e32 v28, v13, v49
	if (ex) { float r0 = esc_fmul(F(v13), F(v49)); v28 = U(r0); }
	// 182: v_mul_f32_e32 v49, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v49 = U(r0); }
	// 183: v_mad_f32 v13, 2.0, v53, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v53); precise float r1 = r0 + F(0xbf800000u); v13 = U(r1); }
	m106 = ex && !(F(v41) <= F(s70)); // 184: v_cmp_nle_f32_sdwa vcc, v41, s70 src0_sel:DWORD src1_sel:DWORD
	// 185: v_mac_f32_e32 v49, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 186: v_cndmask_b32_e32 v42, 0, v41, vcc
	if (ex) { v42 = (m106 ? v41 : 0x00000000u); }
	// 187: v_sub_f32_e32 v49, 1.0, v49
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v49)); v49 = U(r0); }
	// 188: v_max_f32_e32 v49, 0, v49
	if (ex) { v49 = U(fmax_e(F(0x00000000u), F(v49))); }
	// 189: v_sqrt_f32_e32 v14, v49
	if (ex) { v14 = U(sqrt(flush(F(v49)))); }
	ex = ex && (F(s70) < F(v48)); // 190: v_cmpx_lt_f32_e32 s70, v48
	// 192: s_load_dwordx4 s[8:11], s[56:57], 0x50
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	// 193: s_load_dword vcc_lo, s[56:57], 0x6c
	s106 = ubo(21);
	// 196: image_sample v[7:9], v[16:17], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v17))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 197: v_mov_b32_e32 v44, vcc_lo
	if (ex) { v44 = s106; }
	// 198: v_mov_b32_e32 v40, s8
	if (ex) { v40 = s8; }
	// 199: v_mov_b32_e32 v47, s9
	if (ex) { v47 = s9; }
	// 200: v_mov_b32_e32 v46, s10
	if (ex) { v46 = s10; }
	// 202: v_mad_f32 v43, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 203: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 204: v_mul_f32_e32 v7, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v7 = U(r0); }
	// 205: v_mac_f32_e32 v7, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 206: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 207: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 208: v_sqrt_f32_e32 v7, v7
	if (ex) { v7 = U(sqrt(flush(F(v7)))); }
	ex = m62; // 209: s_mov_b64 exec, s[62:63]
	// 210: v_sub_f32_e32 v48, v43, v38
	if (ex) { float r0 = esc_fsub(F(v43), F(v38)); v48 = U(r0); }
	// 211: v_sub_f32_e32 v8, v8, v13
	if (ex) { float r0 = esc_fsub(F(v8), F(v13)); v8 = U(r0); }
	// 212: v_sub_f32_e32 v7, v7, v14
	if (ex) { float r0 = esc_fsub(F(v7), F(v14)); v7 = U(r0); }
	// 214: v_sub_f32_e32 v40, v40, v10
	if (ex) { float r0 = esc_fsub(F(v40), F(v10)); v40 = U(r0); }
	// 215: v_sub_f32_e32 v46, v46, v12
	if (ex) { float r0 = esc_fsub(F(v46), F(v12)); v46 = U(r0); }
	// 216: v_mac_f32_e32 v38, v48, v45
	if (ex) { precise float r0 = F(v48) * F(v45); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 217: v_mac_f32_e32 v13, v8, v45
	if (ex) { precise float r0 = F(v8) * F(v45); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 218: v_mac_f32_e32 v14, v7, v45
	if (ex) { precise float r0 = F(v7) * F(v45); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 219: v_sub_f32_e32 v8, v47, v11
	if (ex) { float r0 = esc_fsub(F(v47), F(v11)); v8 = U(r0); }
	// 220: v_sub_f32_e32 v43, v9, v54
	if (ex) { float r0 = esc_fsub(F(v9), F(v54)); v43 = U(r0); }
	// 221: v_mul_f32_e32 v9, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v9 = U(r0); }
	// 223: v_sub_f32_e32 v44, v44, v4
	if (ex) { float r0 = esc_fsub(F(v44), F(v4)); v44 = U(r0); }
	// 224: v_mad_f32 v7, v45, v40, v10
	if (ex) { precise float r0 = F(v45) * F(v40); precise float r1 = r0 + F(v10); v7 = U(r1); }
	// 225: v_mad_f32 v49, v45, v8, v11
	if (ex) { precise float r0 = F(v45) * F(v8); precise float r1 = r0 + F(v11); v49 = U(r1); }
	// 226: v_mad_f32 v40, v45, v43, v54
	if (ex) { precise float r0 = F(v45) * F(v43); precise float r1 = r0 + F(v54); v40 = U(r1); }
	// 227: v_mac_f32_e32 v9, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 228: v_mad_f32 v50, v45, v44, v4
	if (ex) { precise float r0 = F(v45) * F(v44); precise float r1 = r0 + F(v4); v50 = U(r1); }
	// 229: v_mov_b32_e32 v43, 0x3f4ccccd
	if (ex) { v43 = 0x3f4ccccdu; }
	// 230: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 231: v_mac_f32_e32 v12, v46, v45
	if (ex) { precise float r0 = F(v46) * F(v45); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 232: v_mac_f32_e32 v9, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 233: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 234: v_mac_f32_e64 v6, v45, -v6
	if (ex) { precise float r0 = F(v45) * (-F(v6)); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 235: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 236: v_rsq_f32_e32 v4, v9
	if (ex) { v4 = U(inversesqrt(flush(F(v9)))); }
	// 237: v_mul_f32_e32 v47, v4, v38
	if (ex) { float r0 = esc_fmul(F(v4), F(v38)); v47 = U(r0); }
	// 238: v_mul_f32_e32 v48, v4, v13
	if (ex) { float r0 = esc_fmul(F(v4), F(v13)); v48 = U(r0); }
	// 239: v_mul_f32_e32 v4, v4, v14
	if (ex) { float r0 = esc_fmul(F(v4), F(v14)); v4 = U(r0); }
	ex = ex && (F(s70) < F(v51)); // 240: v_cmpx_lt_f32_e32 s70, v51
	// 242: v_mac_f32_e64 v51, v51, -v6
	if (ex) { precise float r0 = F(v51) * (-F(v6)); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 243: s_load_dwordx2 vcc, s[56:57], 0x90
	s106 = ubo(22);
	s107 = ubo(23);
	// 245: v_mad_f32 v43, vcc_hi, v50, -v50
	if (ex) { precise float r0 = F(s107) * F(v50); precise float r1 = r0 + (-F(v50)); v43 = U(r1); }
	// 246: v_mad_f32 v38, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v38 = U(r1); }
	// 247: v_mad_f32 v14, vcc_lo, v49, -v49
	if (ex) { precise float r0 = F(s106) * F(v49); precise float r1 = r0 + (-F(v49)); v14 = U(r1); }
	// 248: v_mad_f32 v13, vcc_lo, v12, -v12
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + (-F(v12)); v13 = U(r1); }
	// 249: v_mad_f32 v43, v51, v43, v50
	if (ex) { precise float r0 = F(v51) * F(v43); precise float r1 = r0 + F(v50); v43 = U(r1); }
	// 250: v_mad_f32 v44, v51, v38, v7
	if (ex) { precise float r0 = F(v51) * F(v38); precise float r1 = r0 + F(v7); v44 = U(r1); }
	// 251: v_mad_f32 v45, v51, v14, v49
	if (ex) { precise float r0 = F(v51) * F(v14); precise float r1 = r0 + F(v49); v45 = U(r1); }
	// 252: v_mad_f32 v46, v51, v13, v12
	if (ex) { precise float r0 = F(v51) * F(v13); precise float r1 = r0 + F(v12); v46 = U(r1); }
	ex = m62; // 253: s_mov_b64 exec, s[62:63]
	// 254: v_sub_f32_e32 v13, v44, v7
	if (ex) { float r0 = esc_fsub(F(v44), F(v7)); v13 = U(r0); }
	// 255: v_sub_f32_e32 v14, v45, v49
	if (ex) { float r0 = esc_fsub(F(v45), F(v49)); v14 = U(r0); }
	// 256: v_sub_f32_e32 v38, v46, v12
	if (ex) { float r0 = esc_fsub(F(v46), F(v12)); v38 = U(r0); }
	// 257: v_sub_f32_e32 v43, v43, v50
	if (ex) { float r0 = esc_fsub(F(v43), F(v50)); v43 = U(r0); }
	// 258: v_mov_b32_e32 v9, 0x3f4ccccd
	if (ex) { v9 = 0x3f4ccccdu; }
	// 259: v_mac_f32_e32 v7, v13, v36
	if (ex) { precise float r0 = F(v13) * F(v36); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 260: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 261: v_mac_f32_e32 v49, v14, v36
	if (ex) { precise float r0 = F(v14) * F(v36); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 262: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 263: v_mac_f32_e32 v12, v38, v36
	if (ex) { precise float r0 = F(v38) * F(v36); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 264: v_mac_f32_e32 v50, v43, v36
	if (ex) { precise float r0 = F(v43) * F(v36); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 265: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	ex = ex && (F(s70) < F(v39)); // 266: v_cmpx_lt_f32_e32 s70, v39
	// 268: s_load_dword vcc_lo, s[56:57], 0xbc
	s106 = ubo(24);
	// 269: s_load_dwordx4 s[0:3], s[56:57], 0xa0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 271: v_mov_b32_e32 v9, vcc_lo
	if (ex) { v9 = s106; }
	// 272: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 273: v_mov_b32_e32 v14, s1
	if (ex) { v14 = s1; }
	// 274: v_mov_b32_e32 v36, s2
	if (ex) { v36 = s2; }
	ex = m62; // 275: s_mov_b64 exec, s[62:63]
	m106 = m62; // 276: s_mov_b64 vcc, s[62:63]
	// 277: v_sub_f32_e32 v13, v13, v7
	if (ex) { float r0 = esc_fsub(F(v13), F(v7)); v13 = U(r0); }
	// 278: v_sub_f32_e32 v14, v14, v49
	if (ex) { float r0 = esc_fsub(F(v14), F(v49)); v14 = U(r0); }
	// 279: v_sub_f32_e32 v36, v36, v12
	if (ex) { float r0 = esc_fsub(F(v36), F(v12)); v36 = U(r0); }
	// 280: v_sub_f32_e32 v38, v9, v50
	if (ex) { float r0 = esc_fsub(F(v9), F(v50)); v38 = U(r0); }
	// 281: v_mad_f32 v15, -v6, v37, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v37); precise float r1 = r0 + F(v6); v15 = U(r1); }
	// 282: v_mad_f32 v43, v37, v13, v7
	if (ex) { precise float r0 = F(v37) * F(v13); precise float r1 = r0 + F(v7); v43 = U(r1); }
	// 283: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 284: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 285: v_mac_f32_e32 v49, v14, v37
	if (ex) { precise float r0 = F(v14) * F(v37); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 286: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 287: v_mac_f32_e32 v12, v36, v37
	if (ex) { precise float r0 = F(v36) * F(v37); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 288: v_mac_f32_e32 v50, v38, v37
	if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v50); v50 = U(r1); }
	ex = ex && (F(s70) < F(v41)); // 289: v_cmpx_lt_f32_e32 s70, v41
	// 291: s_load_dwordx4 s[0:3], s[56:57], 0xe0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 293: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 294: v_mov_b32_e32 v14, s1
	if (ex) { v14 = s1; }
	// 295: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 296: s_mov_b64 exec, vcc
	// 297: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(31);
	// 298: v_sub_f32_e32 v13, v13, v43
	if (ex) { float r0 = esc_fsub(F(v13), F(v43)); v13 = U(r0); }
	// 299: v_sub_f32_e32 v14, v14, v49
	if (ex) { float r0 = esc_fsub(F(v14), F(v49)); v14 = U(r0); }
	// 300: v_sub_f32_e32 v38, v11, v12
	if (ex) { float r0 = esc_fsub(F(v11), F(v12)); v38 = U(r0); }
	// 301: v_sub_f32_e32 v11, 0x3f4ccccd, v50
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v50)); v11 = U(r0); }
	m106 = ex && (F(s71) > F(s70)); // 302: v_cmp_gt_f32_sdwa vcc, s71, s70 src0_sel:DWORD src1_sel:DWORD
	// 303: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 304: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 305: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 306: v_mac_f32_e32 v43, v13, v42
	if (ex) { precise float r0 = F(v13) * F(v42); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 307: v_mac_f32_e32 v49, v14, v42
	if (ex) { precise float r0 = F(v14) * F(v42); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 308: v_mac_f32_e32 v12, v38, v42
	if (ex) { precise float r0 = F(v38) * F(v42); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 309: v_mac_f32_e32 v50, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 310: v_mac_f32_e64 v15, v42, -v15
	if (ex) { precise float r0 = F(v42) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 311: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(32);
	bool c311 = m106; // 312: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c311) {
		// 313: s_load_dwordx2 vcc, s[56:57], 0x128
		s106 = ubo(33);
		s107 = ubo(34);
		// 315: s_load_dword s18, s[56:57], 0x120
		s18 = ubo(35);
		// 317: v_mad_f32 v9, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v9 = U(r1); }
		// 318: v_mad_f32 v10, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v10 = U(r1); }
		// 319: image_sample v[6:8], v[16:17], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v16), F(v17))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 320: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 321: image_sample v9, v[9:10], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 323: v_mul_f32_e32 v10, v11, v6
		if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v10 = U(r0); }
		// 325: v_mul_f32_e32 v6, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v6 = U(r0); }
		// 326: v_mul_f32_e32 v9, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
		// 327: v_mul_f32_e32 v7, v6, v7
		if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v7 = U(r0); }
		// 328: v_mul_f32_e32 v6, v6, v8
		if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v6 = U(r0); }
	}
	// 329: v_mul_f32_e32 v44, v9, v33
	if (ex) { float r0 = esc_fmul(F(v9), F(v33)); v44 = U(r0); }
	// 330: v_mul_f32_e32 v45, v7, v33
	if (ex) { float r0 = esc_fmul(F(v7), F(v33)); v45 = U(r0); }
	// 331: v_mul_f32_e32 v46, v6, v33
	if (ex) { float r0 = esc_fmul(F(v6), F(v33)); v46 = U(r0); }
	// 332: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 333: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 334: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 335: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	m4 = ex; // 336: s_mov_b64 s[4:5], exec
	ex = ex && (F(s70) < F(v35)); // 337: v_cmpx_lt_f32_e32 s70, v35
	// 339: s_load_dword vcc_lo, s[56:57], 0x15c
	s106 = ubo(36);
	// 340: s_load_dwordx4 s[0:3], s[56:57], 0x140
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 342: v_mov_b32_e32 v6, vcc_lo
	if (ex) { v6 = s106; }
	// 343: v_mov_b32_e32 v8, s0
	if (ex) { v8 = s0; }
	// 344: v_mov_b32_e32 v9, s1
	if (ex) { v9 = s1; }
	// 345: v_mov_b32_e32 v7, s2
	if (ex) { v7 = s2; }
	ex = m4; // 346: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 347: s_mov_b32 s14, 1.0
	// 348: v_mac_f32_e64 v47, v34, -v47
	if (ex) { precise float r0 = F(v34) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 349: v_add_f32_e32 v11, v34, v4
	if (ex) { float r0 = esc_fadd(F(v34), F(v4)); v11 = U(r0); }
	// 350: v_mac_f32_e64 v48, v34, -v48
	if (ex) { precise float r0 = F(v34) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 351: v_sub_f32_e32 v8, v8, v43
	if (ex) { float r0 = esc_fsub(F(v8), F(v43)); v8 = U(r0); }
	// 352: v_sub_f32_e32 v10, v9, v49
	if (ex) { float r0 = esc_fsub(F(v9), F(v49)); v10 = U(r0); }
	// 353: v_mul_f32_e32 v13, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v13 = U(r0); }
	// 354: v_mac_f32_e64 v11, v34, -v4
	if (ex) { precise float r0 = F(v34) * (-F(v4)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 355: v_sub_f32_e32 v4, v7, v12
	if (ex) { float r0 = esc_fsub(F(v7), F(v12)); v4 = U(r0); }
	// 356: v_sub_f32_e32 v6, v6, v50
	if (ex) { float r0 = esc_fsub(F(v6), F(v50)); v6 = U(r0); }
	m106 = ex && (F(s70) < F(v32)); // 357: v_cmp_lt_f32_e32 vcc, s70, v32
	// 358: v_mac_f32_e32 v13, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 359: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 360: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 361: v_mac_f32_e32 v43, v8, v34
	if (ex) { precise float r0 = F(v8) * F(v34); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 362: v_mac_f32_e32 v49, v10, v34
	if (ex) { precise float r0 = F(v10) * F(v34); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 363: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 364: v_mac_f32_e32 v12, v4, v34
	if (ex) { precise float r0 = F(v4) * F(v34); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 365: v_mac_f32_e32 v50, v6, v34
	if (ex) { precise float r0 = F(v6) * F(v34); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 366: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 367: v_mac_f32_e64 v15, v34, -v15
	if (ex) { precise float r0 = F(v34) * (-F(v15)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 368: v_rsq_f32_e32 v32, v13
	if (ex) { v32 = U(inversesqrt(flush(F(v13)))); }
	// 369: v_mac_f32_e64 v40, v34, -v40
	if (ex) { precise float r0 = F(v34) * (-F(v40)); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 370: v_mul_f32_e32 v34, v32, v47
	if (ex) { float r0 = esc_fmul(F(v32), F(v47)); v34 = U(r0); }
	// 371: v_mul_f32_e32 v33, v32, v48
	if (ex) { float r0 = esc_fmul(F(v32), F(v48)); v33 = U(r0); }
	// 372: v_mul_f32_e32 v32, v32, v11
	if (ex) { float r0 = esc_fmul(F(v32), F(v11)); v32 = U(r0); }
	bool c372 = subgroupAny(m106); // 373: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c372) {
		// 374: v_fma_mix_f32 v36, 1.0, v25, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v23))); v36 = U(r0); }
		// 375: s_load_dwordx2 vcc, s[56:57], 0x1d0
		s106 = ubo(40);
		s107 = ubo(41);
		if (ex) v35 = imov(1, 1, 2); // 377: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 379: v_mad_f32 v6, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v6 = U(r1); }
		// 380: v_mad_f32 v7, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v7 = U(r1); }
		if (ex) v16 = imov(1, 1, 1); // 381: v_interp_mov_f32_e32 v16, p20, attr1.y
		if (ex) v17 = imov(1, 1, 0); // 382: v_interp_mov_f32_e32 v17, p10, attr1.y
		// 383: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(42);
		// 384: s_load_dwordx2 s[10:11], s[56:57], 0x1b0
		s10 = ubo(43);
		s11 = ubo(44);
		// 385: image_sample v[6:7], v[6:7], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 386: v_fma_mix_f32 v25, 1.0, v16, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v35 >> 16u)))); v25 = U(r0); }
		// 387: v_fma_mix_f32 v38, 1.0, v17, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v35 >> 16u)))); v38 = U(r0); }
		// 388: v_fma_mix_f32 v37, 1.0, v17, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v35))); v37 = U(r0); }
		// 389: v_fma_mix_f32 v17, 1.0, v16, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v35))); v17 = U(r0); }
		// 390: v_fma_mix_f32 v16, v0, v36, v23 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v23)); v16 = U(r0); }
		// 391: v_fma_mix_f32 v23, 1.0, v24, -v23 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v23))); v23 = U(r0); }
		// 392: v_fma_mix_f32 v13, v0, v38, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v35 >> 16u))); v13 = U(r0); }
		// 393: v_fma_mix_f32 v11, v0, v37, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v35)); v11 = U(r0); }
		// 394: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(45);
		s9 = ubo(46);
		// 396: v_mul_f32_e32 v37, s10, v32
		if (ex) { float r0 = esc_fmul(F(s10), F(v32)); v37 = U(r0); }
		// 397: v_mac_f32_e32 v16, v23, v1
		if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 398: v_mac_f32_e32 v13, v25, v1
		if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 399: v_mac_f32_e32 v11, v17, v1
		if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 400: s_load_dwordx2 s[12:13], s[56:57], 0x1a0
		s12 = ubo(47);
		s13 = ubo(48);
		// 401: s_load_dword vcc_lo, s[56:57], 0x1a8
		s106 = ubo(49);
		// 402: v_add_f32_e32 v24, vcc_hi, v16
		if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v24 = U(r0); }
		// 403: v_add_f32_e32 v23, s9, v13
		if (ex) { float r0 = esc_fadd(F(s9), F(v13)); v23 = U(r0); }
		// 404: v_add_f32_e32 v17, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v17 = U(r0); }
		// 406: v_sub_f32_sdwa v16, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v16 = U(r0); }
		// 407: s_load_dwordx4 s[20:23], s[56:57], 0x190
		s20 = ubo(50);
		s21 = ubo(51);
		s22 = ubo(52);
		// 408: v_sub_f32_e32 v38, vcc_hi, v24
		if (ex) { float r0 = esc_fsub(F(s107), F(v24)); v38 = U(r0); }
		// 409: v_sub_f32_e32 v35, s9, v23
		if (ex) { float r0 = esc_fsub(F(s9), F(v23)); v35 = U(r0); }
		// 410: v_sub_f32_e32 v25, s8, v17
		if (ex) { float r0 = esc_fsub(F(s8), F(v17)); v25 = U(r0); }
		// 411: v_rcp_f32_e32 v24, v16
		if (ex) { v24 = U((1.0 / flush(F(v16)))); }
		// 413: v_mul_f32_sdwa v23, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v23 = U(r0); }
		// 414: v_mul_f32_sdwa v17, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v17 = U(r0); }
		// 415: v_mul_f32_sdwa v16, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v16 = U(r0); }
		// 416: v_mul_f32_e32 v36, v25, v25
		if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v36 = U(r0); }
		// 417: s_load_dword s14, s[56:57], 0x1c0
		s14 = ubo(53);
		// 418: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 419: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 420: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 421: v_mul_f32_e32 v36, v39, v25
		if (ex) { float r0 = esc_fmul(F(v39), F(v25)); v36 = U(r0); }
		// 422: v_mul_f32_e32 v25, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v25 = U(r0); }
		// 423: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 425: v_mad_f32 v38, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 426: v_mad_f32 v7, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
		// 427: v_mul_f32_e32 v6, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v6 = U(r0); }
		// 428: v_mac_f32_e32 v6, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 429: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 430: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 431: v_sqrt_f32_e32 v6, v6
		if (ex) { v6 = U(sqrt(flush(F(v6)))); }
		// 432: v_mul_f32_e32 v11, v6, v34
		if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v11 = U(r0); }
		// 433: v_mul_f32_e32 v13, v6, v33
		if (ex) { float r0 = esc_fmul(F(v6), F(v33)); v13 = U(r0); }
		// 434: v_madak_f32 v6, v6, v32, 0x358637bd
		if (ex) { precise float r0 = F(v6) * F(v32); precise float r1 = r0 + F(0x358637bdu); v6 = U(r1); }
		// 435: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 436: v_mac_f32_e32 v13, v7, v37
		if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 437: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 438: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 439: v_mac_f32_e32 v37, v6, v6
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 440: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 441: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 442: v_mad_f32 v6, v6, v37, -1.0
		if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 443: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 444: v_mul_f32_e32 v7, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v7 = U(r0); }
		// 445: v_mad_f32 v6, s11, v6, 1.0
		if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(0x3f800000u); v6 = U(r1); }
		// 446: v_mul_f32_e32 v39, v30, v37
		if (ex) { float r0 = esc_fmul(F(v30), F(v37)); v39 = U(r0); }
		// 447: v_mul_f32_e32 v38, v27, v37
		if (ex) { float r0 = esc_fmul(F(v27), F(v37)); v38 = U(r0); }
		// 448: v_mul_f32_e32 v11, v26, v37
		if (ex) { float r0 = esc_fmul(F(v26), F(v37)); v11 = U(r0); }
		// 449: v_mad_f32 v13, v29, v7, v39
		if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 450: v_mad_f32 v14, v31, v7, v38
		if (ex) { precise float r0 = F(v31) * F(v7); precise float r1 = r0 + F(v38); v14 = U(r1); }
		// 451: v_mac_f32_e32 v11, v7, v28
		if (ex) { precise float r0 = F(v7) * F(v28); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 452: v_mac_f32_e32 v13, v6, v19
		if (ex) { precise float r0 = F(v6) * F(v19); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 453: v_mac_f32_e32 v14, v6, v18
		if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 454: v_mac_f32_e32 v11, v6, v20
		if (ex) { precise float r0 = F(v6) * F(v20); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 455: v_mul_f32_e32 v6, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v6 = U(r0); }
		// 456: v_mul_f32_e32 v7, v13, v36
		if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v7 = U(r0); }
		// 457: v_mac_f32_e32 v6, v14, v14
		if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 458: v_mac_f32_e32 v7, v25, v14
		if (ex) { precise float r0 = F(v25) * F(v14); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 459: v_mad_f32 v25, v11, v11, v6
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v6); v25 = U(r1); }
		// 460: v_mad_f32 v6, v11, v35, v7
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v7); v6 = U(r1); }
		// 461: v_rsq_f32_e32 v7, v25
		if (ex) { v7 = U(inversesqrt(flush(F(v25)))); }
		// 462: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 463: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 464: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 465: v_mul_f32_e32 v6, s12, v6
		if (ex) { float r0 = esc_fmul(F(s12), F(v6)); v6 = U(r0); }
		// 466: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 467: v_add_f32_sdwa v6, -s13, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v6))); v6 = U(r0); }
		// 468: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 469: v_mul_f32_sdwa v7, v24, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v24), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 470: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 471: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 472: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 473: v_mul_f32_e32 v7, v23, v6
		if (ex) { float r0 = esc_fmul(F(v23), F(v6)); v7 = U(r0); }
		// 474: v_mul_f32_e32 v35, v17, v6
		if (ex) { float r0 = esc_fmul(F(v17), F(v6)); v35 = U(r0); }
		// 475: v_mul_f32_e32 v6, v16, v6
		if (ex) { float r0 = esc_fmul(F(v16), F(v6)); v6 = U(r0); }
	}
	// 476: v_mul_f32_e32 v17, v30, v34
	if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v17 = U(r0); }
	// 477: v_mul_f32_e32 v23, v27, v34
	if (ex) { float r0 = esc_fmul(F(v27), F(v34)); v23 = U(r0); }
	// 478: v_mul_f32_e32 v26, v26, v34
	if (ex) { float r0 = esc_fmul(F(v26), F(v34)); v26 = U(r0); }
	// 479: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 480: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 481: v_mad_f32 v24, v29, v33, v17
	if (ex) { precise float r0 = F(v29) * F(v33); precise float r1 = r0 + F(v17); v24 = U(r1); }
	// 482: v_mad_f32 v17, v31, v33, v23
	if (ex) { precise float r0 = F(v31) * F(v33); precise float r1 = r0 + F(v23); v17 = U(r1); }
	// 483: v_mac_f32_e32 v26, v33, v28
	if (ex) { precise float r0 = F(v33) * F(v28); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v25 = iattr(0, 2); // 484: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 485: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 486: v_mac_f32_e32 v24, v32, v19
	if (ex) { precise float r0 = F(v32) * F(v19); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 487: v_mac_f32_e32 v17, v32, v18
	if (ex) { precise float r0 = F(v32) * F(v18); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 488: v_mad_f32 v23, v20, v32, v26
	if (ex) { precise float r0 = F(v20) * F(v32); precise float r1 = r0 + F(v26); v23 = U(r1); }
	// 489: v_rcp_f32_e32 v25, v25
	if (ex) { v25 = U((1.0 / flush(F(v25)))); }
	if (ex) v16 = iattr(0, 1); // 490: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 491: v_mul_f32_e32 v27, v24, v24
	if (ex) { float r0 = esc_fmul(F(v24), F(v24)); v27 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 492: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 494: v_mad_f32 v1, v5, s14, -v5
	if (ex) { precise float r0 = F(v5) * F(s14); precise float r1 = r0 + (-F(v5)); v1 = U(r1); }
	// 495: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(54);
	// 496: v_mul_f32_e32 v26, v25, v16
	if (ex) { float r0 = esc_fmul(F(v25), F(v16)); v26 = U(r0); }
	// 497: v_mac_f32_e32 v27, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 498: v_mul_f32_e32 v0, v25, v0
	if (ex) { float r0 = esc_fmul(F(v25), F(v0)); v0 = U(r0); }
	// 499: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(55);
	s1 = ubo(56);
	// 500: v_mad_f32 v16, v21, v1, v5
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v5); v16 = U(r1); }
	// 501: v_mad_f32 v1, -0.5, v26, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 502: v_mac_f32_e32 v27, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 503: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 504: v_mac_f32_e32 v44, v21, v7
	if (ex) { precise float r0 = F(v21) * F(v7); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 505: v_mac_f32_e32 v45, v21, v35
	if (ex) { precise float r0 = F(v21) * F(v35); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 507: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 508: v_rsq_f32_e32 v7, v27
	if (ex) { v7 = U(inversesqrt(flush(F(v27)))); }
	// 509: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 510: v_mac_f32_e32 v46, v21, v6
	if (ex) { precise float r0 = F(v21) * F(v6); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 511: v_mul_f32_sdwa v6, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m2 = ex; // 512: s_mov_b64 s[2:3], exec
	// 513: v_mul_f32_e32 v13, v7, v24
	if (ex) { float r0 = esc_fmul(F(v7), F(v24)); v13 = U(r0); }
	// 514: v_mul_f32_e32 v14, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v14 = U(r0); }
	// 515: v_mul_f32_e32 v11, v7, v17
	if (ex) { float r0 = esc_fmul(F(v7), F(v17)); v11 = U(r0); }
	// 516: v_mad_f32 v2, |v7|, |v17|, |v13|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v17)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 517: v_mac_f32_e64 v2, |v23|, |v7|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 518: v_rcp_f32_e32 v7, v2
	if (ex) { v7 = U((1.0 / flush(F(v2)))); }
	// 519: v_mul_f32_e32 v14, v7, v14
	if (ex) { float r0 = esc_fmul(F(v7), F(v14)); v14 = U(r0); }
	// 520: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 521: v_mul_f32_e32 v11, v7, v11
	if (ex) { float r0 = esc_fmul(F(v7), F(v11)); v11 = U(r0); }
	// 522: v_mov_b32_e32 v7, v13
	if (ex) { v7 = v13; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 523: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 525: v_cmp_le_f32_e32 vcc, 0, v13
	// 526: v_add_f32_sdwa v7, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v7 = U(r0); }
	// 527: v_add_f32_sdwa v13, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v13 = U(r0); }
	// 528: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 529: v_cmp_le_f32_e32 vcc, 0, v11
	// 530: v_cndmask_b32_sdwa v11, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v13))) : v13); }
	ex = m2; // 531: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 532: s_bfm_b32 vcc_lo, 4, 20
	// 533: v_max_f32_sdwa v13, 0, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v22)), 0.0, 1.0); v13 = U(cl); }
	// 534: v_max_f32_sdwa v14, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v14 = U(cl); }
	// 535: v_fma_f32 v15, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 536: v_log_f32_sdwa v12, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v12))))); }
	// 537: v_log_f32_sdwa v11, |v49| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v49))))); }
	// 538: v_mad_f32 v10, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 539: v_mad_f32 v13, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 540: v_mad_f32 v17, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 541: v_mul_f32_e32 v14, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v14 = U(r0); }
	// 542: v_add_f32_sdwa v12, |v19|, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v19)), abs(F(v18))); v12 = U(r0); }
	// 543: v_cvt_u32_f32_e32 v15, v10
	if (ex) { v15 = cvt_u32(F(v10)); }
	// 544: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 545: v_cvt_u32_f32_e32 v13, v17
	if (ex) { v13 = cvt_u32(F(v17)); }
	// 546: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 547: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 548: v_lshl_or_b32 v21, v15, 4, 1
	if (ex) { v21 = ((v15 << (0x00000004u & 31u)) | 0x00000001u); }
	// 549: v_mul_f32_e32 v17, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v17 = U(r0); }
	// 550: v_mul_f32_e32 v15, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v15 = U(r0); }
	// 551: v_log_f32_sdwa v9, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v43))))); }
	// 552: v_add_f32_sdwa v16, v12, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v20))); v16 = U(r0); }
	// 553: v_and_b32_e32 v21, 0xfffff0ff, v21
	if (ex) { v21 = (0xfffff0ffu & v21); }
	// 554: v_and_b32_e32 v11, 0xfff, v13
	if (ex) { v11 = (0x00000fffu & v13); }
	// 555: v_mad_f32 v12, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 556: v_mul_f32_e32 v7, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v7 = U(r0); }
	// 557: v_cvt_pk_u8_f32 v13, v17, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v17), 0x00000003u, 0x00000000u); }
	// 558: v_lshl_or_b32 v17, v10, 8, v21
	if (ex) { v17 = ((v10 << (0x00000008u & 31u)) | v21); }
	// 559: v_exp_f32_e32 v10, v15
	if (ex) { v10 = U(exp2(flush(F(v15)))); }
	// 560: v_mul_f32_e32 v14, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v14 = U(r0); }
	// 561: v_rcp_f32_e32 v9, v16
	if (ex) { v9 = U((1.0 / flush(F(v16)))); }
	// 562: v_max_f32_sdwa v8, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v8 = U(cl); }
	// 563: v_or_b32_e32 v15, 0x8000, v17
	if (ex) { v15 = (0x00008000u | v17); }
	// 564: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 565: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 566: v_max_f32_sdwa v4, 0, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v50)), 0.0, 1.0); v4 = U(cl); }
	// 567: v_cvt_pk_u8_f32 v7, v7, 2, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v13); }
	// 568: v_mul_f32_e32 v13, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v13 = U(r0); }
	// 569: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 570: v_mul_f32_e32 v10, v20, v9
	if (ex) { float r0 = esc_fmul(F(v20), F(v9)); v10 = U(r0); }
	// 571: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 572: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 573: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 574: v_mul_f32_e32 v16, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v16 = U(r0); }
	// 575: v_cvt_pk_u8_f32 v13, v13, 1, v7
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v7); }
	// 576: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 577: v_mul_f32_e32 v12, v9, v19
	if (ex) { float r0 = esc_fmul(F(v9), F(v19)); v12 = U(r0); }
	// 578: v_cvt_pk_u8_f32 v4, v8, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v15); }
	// 579: v_cvt_pk_u8_f32 v7, v16, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v16), 0x00000003u, v11); }
	// 580: v_mul_f32_e32 v9, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v9 = U(r0); }
	// 581: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 582: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 583: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 585: v_cmp_le_f32_e32 vcc, 0, v12
	// 586: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 587: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 588: v_cmp_le_f32_e32 vcc, 0, v9
	// 589: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 590: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 591: s_mov_b64 exec, s[2:3]
	// 592: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 593: v_mul_f32_e32 v5, 0x3a83126f, v45
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v45)); v5 = U(r0); }
	// 594: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 595: v_mul_f32_e32 v3, 0x3a83126f, v46
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v46)); v3 = U(r0); }
	// 596: v_max_f32_sdwa v11, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v11 = U(cl); }
	// 597: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 598: v_mul_f32_e32 v6, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v6 = U(r0); }
	// 599: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 600: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 601: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 602: v_cvt_pkrtz_f16_f32_e32 v1, v6, v5
	if (ex) { v1 = pkrtz(F(v6), F(v5)); }
	// 603: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 604: v_cvt_u32_f32_e32 v6, v2
	if (ex) { v6 = cvt_u32(F(v2)); }
	// 605: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 606: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 607: v_lshlrev_b32_sdwa v3, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 608: v_and_or_b32 v3, 0xff, v6, v3
	if (ex) { v3 = ((0x000000ffu & v6) | v3); }
	// 609: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 610: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 611: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 612: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 613: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 614: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 615: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 616: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 617: exp mrt5 v1, v1, v2, v2 done compr
}
