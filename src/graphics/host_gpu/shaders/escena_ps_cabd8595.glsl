// GENERADO por tools/rn/escena/gen.py desde cabd8595c1990a77 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s82 = 0x3d4ccccdu; // 5: s_mov_b32 s82, 0x3d4ccccd
	// 7: s_load_dword s80, s[64:65], 0x38
	s80 = ubo(0);
	// 8: s_load_dword s81, s[64:65], 0x1a0
	s81 = ubo(1);
	// 9: s_load_dwordx2 s[2:3], s[64:65], 0x250
	s2 = ubo(2);
	s3 = ubo(3);
	// 12: s_load_dwordx2 s[72:73], s[64:65], 0x174
	s72 = ubo(4);
	s73 = ubo(5);
	// 13: s_load_dwordx2 s[74:75], s[64:65], 0x1d8
	s74 = ubo(6);
	s75 = ubo(7);
	// 16: s_load_dwordx2 s[0:1], s[64:65], 0x138
	s0 = ubo(8);
	s1 = ubo(9);
	// 18: s_load_dwordx2 s[76:77], s[64:65], 0x88
	s76 = ubo(10);
	s77 = ubo(11);
	m66 = ex; // 21: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	// 24: s_load_dwordx2 s[70:71], s[68:69], 0x6b4
	s70 = ubo(12);
	s71 = ubo(13);
	if (ex) v12 = imov(3, 0, 2); // 25: v_interp_mov_f32_e32 v12, p0, attr3.x
	if (ex) v6 = imov(3, 0, 1); // 26: v_interp_mov_f32_e32 v6, p20, attr3.x
	m106 = ex && (0x00000000u != v4); // 27: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v14 = imov(1, 3, 2); // 28: v_interp_mov_f32_e32 v14, p0, attr1.w
	if (ex) v4 = imov(1, 3, 1); // 29: v_interp_mov_f32_e32 v4, p20, attr1.w
	if (ex) v7 = imov(3, 0, 0); // 30: v_interp_mov_f32_e32 v7, p10, attr3.x
	// 31: v_fma_mix_f32 v15, 1.0, v6, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v12 >> 16u)))); v15 = U(r0); }
	// 32: v_fma_mix_f32 v9, 1.0, v6, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v12))); v9 = U(r0); }
	if (ex) v11 = imov(1, 2, 2); // 33: v_interp_mov_f32_e32 v11, p0, attr1.z
	// 34: v_fma_mix_f32 v8, 1.0, v4, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v14 >> 16u)))); v8 = U(r0); }
	if (ex) v5 = imov(1, 2, 0); // 35: v_interp_mov_f32_e32 v5, p10, attr1.z
	if (ex) v19 = imov(1, 3, 0); // 36: v_interp_mov_f32_e32 v19, p10, attr1.w
	// 37: v_fma_mix_f32 v18, 1.0, v7, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v12 >> 16u)))); v18 = U(r0); }
	// 38: v_fma_mix_f32 v13, 1.0, v4, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v14))); v13 = U(r0); }
	// 39: v_max_f32_sdwa v6, s82, s72 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = U(fmax_e(F(s82), F(s72))); }
	// 40: v_max_f32_sdwa v4, s82, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s82), F(s74))); }
	// 41: v_fma_mix_f32 v31, 1.0, v5, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v11))); v31 = U(r0); }
	// 42: v_fma_mix_f32 v20, v0, v18, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v12 >> 16u))); v20 = U(r0); }
	// 43: v_max_f32_sdwa v10, s82, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = U(fmax_e(F(s82), F(s0))); }
	// 44: v_rcp_f32_e32 v29, v6
	if (ex) { v29 = U((1.0 / flush(F(v6)))); }
	// 45: v_rcp_f32_e32 v28, v4
	if (ex) { v28 = U((1.0 / flush(F(v4)))); }
	if (ex) v44 = imov(1, 1, 1); // 46: v_interp_mov_f32_e32 v44, p20, attr1.y
	// 47: v_mac_f32_e32 v20, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 48: v_rcp_f32_e32 v10, v10
	if (ex) { v10 = U((1.0 / flush(F(v10)))); }
	if (ex) v22 = imov(3, 1, 2); // 49: v_interp_mov_f32_e32 v22, p0, attr3.y
	if (ex) v47 = imov(3, 1, 0); // 50: v_interp_mov_f32_e32 v47, p10, attr3.y
	// 51: v_fma_mix_f32 v16, 1.0, v19, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v14 >> 16u)))); v16 = U(r0); }
	// 52: v_fma_mix_f32 v19, 1.0, v19, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v14))); v19 = U(r0); }
	// 53: v_fma_mix_f32 v17, 1.0, v7, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v12))); v17 = U(r0); }
	if (ex) v7 = imov(1, 2, 1); // 54: v_interp_mov_f32_e32 v7, p20, attr1.z
	if (ex) v27 = imov(3, 1, 1); // 55: v_interp_mov_f32_e32 v27, p20, attr3.y
	// 56: s_load_dwordx2 s[78:79], s[68:69], 0x2d0
	s78 = ubo(14);
	s79 = ubo(15);
	// 57: v_fma_mix_f32 v18, v0, v19, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v14)); v18 = U(r0); }
	// 58: v_fma_mix_f32 v14, v0, v16, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v14 >> 16u))); v14 = U(r0); }
	// 59: v_rcp_f32_e32 v23, s77
	if (ex) { v23 = U((1.0 / flush(F(s77)))); }
	// 60: v_fma_mix_f32 v26, 1.0, v7, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v11))); v26 = U(r0); }
	// 61: v_fma_mix_f32 v21, v0, v17, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v12)); v21 = U(r0); }
	if (ex) v12 = imov(2, 0, 2); // 62: v_interp_mov_f32_e32 v12, p0, attr2.x
	// 63: v_mad_f32 v13, v1, v13, v18
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v18); v13 = U(r1); }
	if (ex) v18 = imov(1, 1, 0); // 64: v_interp_mov_f32_e32 v18, p10, attr1.y
	// 65: v_mac_f32_e32 v14, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v8 = imov(3, 3, 1); // 66: v_interp_mov_f32_e32 v8, p20, attr3.w
	// 67: v_sub_nc_u32_e32 v15, 0, v12
	if (ex) { v15 = (0x00000000u - v12); }
	// 68: v_fma_mix_f32 v50, 1.0, v27, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v22))); v50 = U(r0); }
	// 69: v_mac_f32_e32 v21, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v9 = imov(3, 3, 0); // 70: v_interp_mov_f32_e32 v9, p10, attr3.w
	// 71: v_fma_mix_f32 v51, v0, v31, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32(v11)); v51 = U(r0); }
	// 72: v_cndmask_b32_e32 v12, v15, v12, vcc
	if (ex) { v12 = (m106 ? v12 : v15); }
	// 73: v_cndmask_b32_sdwa v15, -v14, v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? v14 : U((-F(v14)))); }
	// 74: v_cndmask_b32_sdwa v14, -v21, v21, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? v21 : U((-F(v21)))); }
	// 75: v_cndmask_b32_sdwa v16, -v20, v20, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v20 : U((-F(v20)))); }
	m106 = ex && !(F(s81) <= F(s80)); // 76: v_cmp_nle_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 77: v_mac_f32_e32 v51, v26, v1
	if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v51); v51 = U(r1); }
	if (ex) v26 = imov(3, 2, 2); // 78: v_interp_mov_f32_e32 v26, p0, attr3.z
	// 79: v_cvt_f32_i32_e32 v19, v12
	if (ex) { v19 = U(float(int(v12))); }
	// 80: v_mov_b32_e32 v38, 0x3f4ccccd
	if (ex) { v38 = 0x3f4ccccdu; }
	// 81: v_cndmask_b32_sdwa v21, 0, s81, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? s81 : 0x00000000u); }
	// 82: s_load_dword vcc_lo, s[64:65], 0x23c
	s106 = ubo(16);
	// 83: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 85: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 86: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 87: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 88: v_mul_f32_sdwa v12, s2, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v12)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 89: v_mul_f32_e32 v20, s3, v12
	if (ex) { float r0 = esc_fmul(F(s3), F(v12)); v20 = U(r0); }
	if (ex) v12 = imov(3, 3, 2); // 90: v_interp_mov_f32_e32 v12, p0, attr3.w
	m106 = ex && !(F(v20) <= F(s80)); // 91: v_cmp_nle_f32_sdwa vcc, v20, s80 src0_sel:DWORD src1_sel:DWORD
	// 92: v_fma_mix_f32 v24, 1.0, v9, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v12))); v24 = U(r0); }
	// 93: v_fma_mix_f32 v25, 1.0, v9, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v12 >> 16u)))); v25 = U(r0); }
	// 94: v_fma_mix_f32 v9, 1.0, v8, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v12))); v9 = U(r0); }
	// 95: v_fma_mix_f32 v8, 1.0, v8, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v12 >> 16u)))); v8 = U(r0); }
	// 96: v_cndmask_b32_e32 v17, 0, v20, vcc
	if (ex) { v17 = (m106 ? v20 : 0x00000000u); }
	// 97: v_fma_mix_f32 v24, v0, v24, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v12)); v24 = U(r0); }
	// 98: v_fma_mix_f32 v25, v0, v25, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v12 >> 16u))); v25 = U(r0); }
	// 99: v_fma_mix_f32 v12, 1.0, v7, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v11 >> 16u)))); v12 = U(r0); }
	// 100: v_fma_mix_f32 v7, 1.0, v5, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v11 >> 16u)))); v7 = U(r0); }
	m106 = ex && (F(s70) >= F(0x00000000u)); // 101: v_cmp_ge_f32_sdwa vcc, s70, 0 src0_sel:DWORD src1_sel:DWORD
	// 102: v_mac_f32_e32 v24, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 103: v_mac_f32_e32 v25, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 104: v_fma_mix_f32 v5, v0, v7, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v11 >> 16u))); v5 = U(r0); }
	// 105: v_fma_mix_f32 v11, 1.0, v47, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v47 >> 16u)), (-f16tof32((v22 >> 16u)))); v11 = U(r0); }
	// 106: image_sample v[8:9], v[24:25], s[12:19], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v24), F(v25))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); } }
	if (ex) v24 = imov(1, 1, 2); // 107: v_interp_mov_f32_e32 v24, p0, attr1.y
	// 108: v_mad_f32 v12, v1, v12, v5
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v5); v12 = U(r1); }
	// 109: v_fma_mix_f32 v54, v0, v11, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v22 >> 16u))); v54 = U(r0); }
	// 110: v_fma_mix_f32 v11, 1.0, v27, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v22 >> 16u)))); v11 = U(r0); }
	// 111: v_fma_mix_f32 v25, 1.0, v18, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v24))); v25 = U(r0); }
	// 112: image_sample v[4:7], v[12:13], s[4:11], s[60:63] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 113: v_fma_mix_f32 v18, 1.0, v18, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v24 >> 16u)))); v18 = U(r0); }
	// 114: v_mac_f32_e32 v54, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 115: v_fma_mix_f32 v45, v0, v25, v24 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v24)); v45 = U(r0); }
	// 116: v_fma_mix_f32 v25, 1.0, v44, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v24))); v25 = U(r0); }
	// 117: v_fma_mix_f32 v46, v0, v18, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v24 >> 16u))); v46 = U(r0); }
	// 118: v_fma_mix_f32 v24, 1.0, v44, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v24 >> 16u)))); v24 = U(r0); }
	if (ex) v44 = imov(3, 2, 0); // 119: v_interp_mov_f32_e32 v44, p10, attr3.z
	// 120: v_mac_f32_e32 v45, v25, v1
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v45); v45 = U(r1); }
	if (ex) v25 = imov(3, 2, 1); // 121: v_interp_mov_f32_e32 v25, p20, attr3.z
	// 122: v_mac_f32_e32 v46, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 123: v_add_f32_e32 v45, s78, v45
	if (ex) { float r0 = esc_fadd(F(s78), F(v45)); v45 = U(r0); }
	// 124: v_fma_mix_f32 v24, 1.0, v25, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v26))); v24 = U(r0); }
	// 125: v_add_f32_e32 v48, s79, v46
	if (ex) { float r0 = esc_fadd(F(s79), F(v46)); v48 = U(r0); }
	// 126: v_fma_mix_f32 v46, 1.0, v47, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v47), (-f16tof32(v22))); v46 = U(r0); }
	// 127: v_fma_mix_f32 v47, 1.0, v44, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v26))); v47 = U(r0); }
	// 128: v_sub_f32_e32 v27, s78, v45
	if (ex) { float r0 = esc_fsub(F(s78), F(v45)); v27 = U(r0); }
	// 129: v_fma_mix_f32 v44, 1.0, v44, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v26 >> 16u)))); v44 = U(r0); }
	// 130: v_sub_f32_e32 v49, s79, v48
	if (ex) { float r0 = esc_fsub(F(s79), F(v48)); v49 = U(r0); }
	// 131: v_fma_mix_f32 v48, v0, v46, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v46), f16tof32(v22)); v48 = U(r0); }
	// 132: v_fma_mix_f32 v55, v0, v47, v26 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v47), f16tof32(v26)); v55 = U(r0); }
	// 133: v_mul_f32_e32 v45, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v45 = U(r0); }
	// 134: v_fma_mix_f32 v52, v0, v44, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v44), f16tof32((v26 >> 16u))); v52 = U(r0); }
	// 135: v_fma_mix_f32 v46, 1.0, v25, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v26 >> 16u)))); v46 = U(r0); }
	// 136: v_mad_f32 v22, v1, v50, v48
	if (ex) { precise float r0 = F(v1) * F(v50); precise float r1 = r0 + F(v48); v22 = U(r1); }
	// 137: v_mul_f32_e32 v26, v15, v54
	if (ex) { float r0 = esc_fmul(F(v15), F(v54)); v26 = U(r0); }
	// 138: v_mac_f32_e32 v45, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 139: v_mac_f32_e32 v55, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 140: v_mul_f32_e32 v25, v16, v22
	if (ex) { float r0 = esc_fmul(F(v16), F(v22)); v25 = U(r0); }
	// 141: v_mac_f32_e64 v26, -v14, v22
	if (ex) { precise float r0 = (-F(v14)) * F(v22); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 142: v_mul_f32_e32 v24, v14, v55
	if (ex) { float r0 = esc_fmul(F(v14), F(v55)); v24 = U(r0); }
	// 143: v_mad_f32 v47, v55, -v15, v25
	if (ex) { precise float r0 = F(v55) * (-F(v15)); precise float r1 = r0 + F(v25); v47 = U(r1); }
	// 144: v_mad_f32 v44, v54, -v16, v24
	if (ex) { precise float r0 = F(v54) * (-F(v16)); precise float r1 = r0 + F(v24); v44 = U(r1); }
	// 145: v_mul_f32_e32 v24, v19, v26
	if (ex) { float r0 = esc_fmul(F(v19), F(v26)); v24 = U(r0); }
	// 146: v_mul_f32_e32 v25, v19, v44
	if (ex) { float r0 = esc_fmul(F(v19), F(v44)); v25 = U(r0); }
	// 148: v_cndmask_b32_sdwa v30, v9, s70, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? s70 : v9); }
	m106 = ex && (F(s71) >= F(0x00000000u)); // 149: v_cmp_ge_f32_sdwa vcc, s71, 0 src0_sel:DWORD src1_sel:DWORD
	// 150: v_cndmask_b32_sdwa v33, v8, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v33 = (m106 ? s71 : v8); }
	// 152: v_mad_f32 v6, 2.0, s1, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 153: v_mad_f32 v5, 2.0, s73, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s73); precise float r1 = r0 + F(v5); v5 = U(r1); }
	m106 = ex && !(F(v33) <= F(s80)); // 154: v_cmp_nle_f32_sdwa vcc, v33, s80 src0_sel:DWORD src1_sel:DWORD
	// 155: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 156: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 157: v_cndmask_b32_e32 v32, 0, v33, vcc
	if (ex) { v32 = (m106 ? v33 : 0x00000000u); }
	// 158: s_load_dword vcc_hi, s[64:65], 0xe8
	s107 = ubo(17);
	// 159: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(18);
	// 161: v_mad_f32 v18, 2.0, vcc_hi, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v4); v18 = U(r1); }
	// 162: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 163: v_add_f32_e32 v31, -1.0, v18
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v18)); v31 = U(r0); }
	// 164: v_mul_f32_sdwa v4, v4, v31 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v31)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 165: v_mul_f32_e32 v40, v30, v4
	if (ex) { float r0 = esc_fmul(F(v30), F(v4)); v40 = U(r0); }
	m106 = ex && !(F(v40) <= F(s80)); // 166: v_cmp_nle_f32_sdwa vcc, v40, s80 src0_sel:DWORD src1_sel:DWORD
	// 167: v_cndmask_b32_e32 v39, 0, v40, vcc
	if (ex) { v39 = (m106 ? v40 : 0x00000000u); }
	// 168: s_load_dword vcc_lo, s[64:65], 0x128
	s106 = ubo(19);
	// 170: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 171: v_mul_f32_sdwa v4, v4, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v4), F(v6)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 172: v_add_f32_e32 v4, s0, v4
	if (ex) { float r0 = esc_fadd(F(s0), F(v4)); v4 = U(r0); }
	// 173: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 174: v_mul_f32_e32 v37, v10, v4
	if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v37 = U(r0); }
	// 175: v_mad_f32 v4, 2.0, s75, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v7); v4 = U(r1); }
	m106 = ex && !(F(v37) <= F(s80)); // 176: v_cmp_nle_f32_sdwa vcc, v37, s80 src0_sel:DWORD src1_sel:DWORD
	// 177: v_add_f32_e32 v7, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v7 = U(r0); }
	// 178: v_cndmask_b32_e32 v35, 0, v37, vcc
	if (ex) { v35 = (m106 ? v37 : 0x00000000u); }
	// 179: s_load_dword vcc_lo, s[64:65], 0x168
	s106 = ubo(20);
	// 181: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	// 182: v_mul_f32_sdwa v10, v6, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 183: image_sample v[4:6], v[12:13], s[52:59], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 184: v_add_f32_e32 v10, s72, v10
	if (ex) { float r0 = esc_fadd(F(s72), F(v10)); v10 = U(r0); }
	// 185: v_add_f32_sdwa v10, -1.0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v10)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 186: v_mul_f32_e32 v36, v29, v10
	if (ex) { float r0 = esc_fmul(F(v29), F(v10)); v36 = U(r0); }
	m106 = ex && !(F(v36) <= F(s80)); // 187: v_cmp_nle_f32_sdwa vcc, v36, s80 src0_sel:DWORD src1_sel:DWORD
	// 188: v_cndmask_b32_e32 v34, 0, v36, vcc
	if (ex) { v34 = (m106 ? v36 : 0x00000000u); }
	// 189: s_load_dword vcc_lo, s[64:65], 0x1c8
	s106 = ubo(21);
	// 191: v_rcp_f32_e32 v10, vcc_lo
	if (ex) { v10 = U((1.0 / flush(F(s106)))); }
	// 192: v_mul_f32_sdwa v7, v10, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v10), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 193: image_sample v[10:11], v[12:13], s[28:35], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 194: v_add_f32_e32 v7, s74, v7
	if (ex) { float r0 = esc_fadd(F(s74), F(v7)); v7 = U(r0); }
	// 195: v_add_f32_sdwa v7, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 196: v_mul_f32_e32 v31, v28, v7
	if (ex) { float r0 = esc_fmul(F(v28), F(v7)); v31 = U(r0); }
	m106 = ex && !(F(v31) <= F(s80)); // 197: v_cmp_nle_f32_sdwa vcc, v31, s80 src0_sel:DWORD src1_sel:DWORD
	// 198: v_cndmask_b32_e32 v30, 0, v31, vcc
	if (ex) { v30 = (m106 ? v31 : 0x00000000u); }
	// 199: s_load_dwordx2 vcc, s[64:65], 0xa0
	s106 = ubo(22);
	s107 = ubo(23);
	// 201: v_mul_f32_e32 v29, vcc_hi, v13
	if (ex) { float r0 = esc_fmul(F(s107), F(v13)); v29 = U(r0); }
	// 202: v_mul_f32_e32 v28, vcc_lo, v12
	if (ex) { float r0 = esc_fmul(F(s106), F(v12)); v28 = U(r0); }
	// 203: s_load_dword vcc_lo, s[64:65], 0x90
	s106 = ubo(24);
	// 204: s_load_dword vcc_hi, s[64:65], 0xa8
	s107 = ubo(25);
	// 206: v_rcp_f32_e32 v7, vcc_lo
	if (ex) { v7 = U((1.0 / flush(F(s106)))); }
	// 207: image_sample v29, v[28:29], s[44:51], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v28), F(v29))); if (ex) { v29 = U(r[0]); } }
	// 208: v_mul_f32_sdwa v28, vcc_hi, v23 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v23)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 210: v_subrev_f32_e32 v8, s76, v29
	if (ex) { float r0 = esc_fsub(F(v29), F(s76)); v8 = U(r0); }
	// 211: v_mul_f32_sdwa v7, v7, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 212: v_mul_f32_e32 v48, v28, v7
	if (ex) { float r0 = esc_fmul(F(v28), F(v7)); v48 = U(r0); }
	// 213: image_sample v[7:9], v[12:13], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	m106 = ex && !(F(v48) <= F(s80)); // 214: v_cmp_nle_f32_sdwa vcc, v48, s80 src0_sel:DWORD src1_sel:DWORD
	// 215: v_cndmask_b32_e32 v44, 0, v48, vcc
	if (ex) { v44 = (m106 ? v48 : 0x00000000u); }
	// 216: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(26);
	// 218: v_add_f32_e32 v26, vcc_lo, v51
	if (ex) { float r0 = esc_fadd(F(s106), F(v51)); v26 = U(r0); }
	// 219: v_sub_f32_e32 v26, vcc_lo, v26
	if (ex) { float r0 = esc_fsub(F(s106), F(v26)); v26 = U(r0); }
	m106 = ex; // 220: s_mov_b64 vcc, exec
	// 221: v_mad_f32 v18, v26, v26, v45
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v45); v18 = U(r1); }
	// 222: v_rsq_f32_e32 v28, v18
	if (ex) { v28 = U(inversesqrt(flush(F(v18)))); }
	// 223: v_mul_f32_e32 v29, v28, v27
	if (ex) { float r0 = esc_fmul(F(v28), F(v27)); v29 = U(r0); }
	// 224: v_mul_f32_e32 v27, v28, v49
	if (ex) { float r0 = esc_fmul(F(v28), F(v49)); v27 = U(r0); }
	// 225: v_mul_f32_e32 v28, v28, v26
	if (ex) { float r0 = esc_fmul(F(v28), F(v26)); v28 = U(r0); }
	// 226: v_mul_f32_e32 v26, v19, v47
	if (ex) { float r0 = esc_fmul(F(v19), F(v47)); v26 = U(r0); }
	// 227: v_mad_f32 v19, v1, v46, v52
	if (ex) { precise float r0 = F(v1) * F(v46); precise float r1 = r0 + F(v52); v19 = U(r1); }
	// 229: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 230: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 231: v_mul_f32_e32 v18, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v18 = U(r0); }
	// 232: v_mac_f32_e32 v18, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 233: v_sub_f32_e32 v45, 1.0, v18
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v18)); v45 = U(r0); }
	// 234: v_max_f32_e32 v47, 0, v45
	if (ex) { v47 = U(fmax_e(F(0x00000000u), F(v45))); }
	// 235: v_sqrt_f32_e32 v45, v47
	if (ex) { v45 = U(sqrt(flush(F(v47)))); }
	ex = ex && (F(s80) < F(v48)); // 236: v_cmpx_lt_f32_e32 s80, v48
	// 238: v_mul_f32_e32 v41, v15, v29
	if (ex) { float r0 = esc_fmul(F(v15), F(v29)); v41 = U(r0); }
	// 239: s_load_dwordx8 s[0:7], s[64:65], 0x60
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	s4 = ubo(30);
	s5 = ubo(31);
	s6 = ubo(32);
	// 240: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 241: v_mad_f32 v50, v14, v27, v41
	if (ex) { precise float r0 = F(v14) * F(v27); precise float r1 = r0 + F(v41); v50 = U(r1); }
	// 242: v_mac_f32_e64 v50, v28, v16 clamp
	if (ex) { precise float r0 = F(v28) * F(v16); precise float r1 = r0 + F(v50); float cl = clamp(r1, 0.0, 1.0); v50 = U(cl); }
	// 243: v_sub_f32_e32 v43, 1.0, v50
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v50)); v43 = U(r0); }
	// 244: v_fma_f32 v41, 0x3ecccccd, -v50, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v50)), F(0x3ecccccdu)); v41 = U(r0); }
	// 246: v_add_f32_e32 v48, s4, v50
	if (ex) { float r0 = esc_fadd(F(s4), F(v50)); v48 = U(r0); }
	// 247: v_add_f32_e32 v49, s5, v50
	if (ex) { float r0 = esc_fadd(F(s5), F(v50)); v49 = U(r0); }
	// 248: v_add_f32_e32 v53, s6, v50
	if (ex) { float r0 = esc_fadd(F(s6), F(v50)); v53 = U(r0); }
	// 249: v_log_f32_e32 v51, v43
	if (ex) { v51 = U(log2(flush(F(v43)))); }
	// 250: v_mul_f32_e32 v43, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v43 = U(r0); }
	// 251: v_mac_f32_e64 v48, -s4, v50 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v50); precise float r1 = r0 + F(v48); float cl = clamp(r1, 0.0, 1.0); v48 = U(cl); }
	// 252: v_mac_f32_e64 v49, -s5, v50 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v50); precise float r1 = r0 + F(v49); float cl = clamp(r1, 0.0, 1.0); v49 = U(cl); }
	// 253: v_mac_f32_e64 v53, -s6, v50 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v50); precise float r1 = r0 + F(v53); float cl = clamp(r1, 0.0, 1.0); v53 = U(cl); }
	// 254: v_fmac_f32_e32 v51, 4.0, v51
	if (ex) { precise float r0 = F(0x40800000u) * F(v51); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 255: v_log_f32_e32 v50, v43
	if (ex) { v50 = U(log2(flush(F(v43)))); }
	// 256: v_mul_f32_e32 v42, s0, v48
	if (ex) { float r0 = esc_fmul(F(s0), F(v48)); v42 = U(r0); }
	// 257: v_mul_f32_e32 v43, s1, v49
	if (ex) { float r0 = esc_fmul(F(s1), F(v49)); v43 = U(r0); }
	// 258: v_mul_f32_e32 v48, s2, v53
	if (ex) { float r0 = esc_fmul(F(s2), F(v53)); v48 = U(r0); }
	// 259: v_exp_f32_e32 v51, v51
	if (ex) { v51 = U(exp2(flush(F(v51)))); }
	// 260: v_fmac_f32_e32 v50, 4.0, v50
	if (ex) { precise float r0 = F(0x40800000u) * F(v50); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 261: v_sub_f32_e32 v41, v41, v51
	if (ex) { float r0 = esc_fsub(F(v41), F(v51)); v41 = U(r0); }
	// 262: v_exp_f32_sdwa v50, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v50))), 0.0, 1.0); v50 = U(cl); }
	// 263: v_mac_f32_e32 v51, 0.5, v41
	if (ex) { precise float r0 = F(0x3f000000u) * F(v41); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 264: v_mul_f32_e32 v49, 0x3dcccccd, v50
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v50)); v49 = U(r0); }
	// 265: v_mad_f32 v42, v42, v51, v49
	if (ex) { precise float r0 = F(v42) * F(v51); precise float r1 = r0 + F(v49); v42 = U(r1); }
	// 266: v_mad_f32 v43, v43, v51, v49
	if (ex) { precise float r0 = F(v43) * F(v51); precise float r1 = r0 + F(v49); v43 = U(r1); }
	// 267: v_mac_f32_e32 v49, v51, v48
	if (ex) { precise float r0 = F(v51) * F(v48); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 268: v_add_f32_sdwa v41, v42, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v42), F(v4)); float cl = clamp(r0, 0.0, 1.0); v41 = U(cl); }
	// 269: v_add_f32_sdwa v42, v43, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v43), F(v5)); float cl = clamp(r0, 0.0, 1.0); v42 = U(cl); }
	// 270: v_add_f32_sdwa v43, v49, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v49), F(v6)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	ex = m106; // 271: s_mov_b64 exec, vcc
	m12 = m106; // 272: s_mov_b64 s[12:13], vcc
	// 273: v_add_f32_e32 v46, v47, v18
	if (ex) { float r0 = esc_fadd(F(v47), F(v18)); v46 = U(r0); }
	// 274: v_sub_f32_e32 v41, v41, v4
	if (ex) { float r0 = esc_fsub(F(v41), F(v4)); v41 = U(r0); }
	// 275: v_sub_f32_e32 v42, v42, v5
	if (ex) { float r0 = esc_fsub(F(v42), F(v5)); v42 = U(r0); }
	// 276: v_sub_f32_e32 v47, v43, v6
	if (ex) { float r0 = esc_fsub(F(v43), F(v6)); v47 = U(r0); }
	// 277: v_sub_f32_e32 v48, v38, v10
	if (ex) { float r0 = esc_fsub(F(v38), F(v10)); v48 = U(r0); }
	// 278: v_rsq_f32_e32 v43, v46
	if (ex) { v43 = U(inversesqrt(flush(F(v46)))); }
	// 279: v_mad_f32 v38, v44, v41, v4
	if (ex) { precise float r0 = F(v44) * F(v41); precise float r1 = r0 + F(v4); v38 = U(r1); }
	// 280: v_mad_f32 v51, v44, v42, v5
	if (ex) { precise float r0 = F(v44) * F(v42); precise float r1 = r0 + F(v5); v51 = U(r1); }
	// 281: v_mad_f32 v52, v44, v47, v6
	if (ex) { precise float r0 = F(v44) * F(v47); precise float r1 = r0 + F(v6); v52 = U(r1); }
	// 282: v_mad_f32 v53, v44, v48, v10
	if (ex) { precise float r0 = F(v44) * F(v48); precise float r1 = r0 + F(v10); v53 = U(r1); }
	// 283: v_mul_f32_e32 v50, v43, v7
	if (ex) { float r0 = esc_fmul(F(v43), F(v7)); v50 = U(r0); }
	// 284: v_mul_f32_e32 v44, v43, v8
	if (ex) { float r0 = esc_fmul(F(v43), F(v8)); v44 = U(r0); }
	// 285: v_mul_f32_e32 v46, v43, v45
	if (ex) { float r0 = esc_fmul(F(v43), F(v45)); v46 = U(r0); }
	// 286: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 287: v_mov_b32_e32 v7, 0x3f4ccccd
	if (ex) { v7 = 0x3f4ccccdu; }
	// 288: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 289: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 290: v_mov_b32_e32 v49, 1.0
	if (ex) { v49 = 0x3f800000u; }
	// 291: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 292: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 293: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	ex = ex && (F(s80) < F(v40)); // 294: v_cmpx_lt_f32_e32 s80, v40
	// 296: s_load_dwordx4 s[8:11], s[64:65], 0xc0
	s8 = ubo(33);
	s9 = ubo(34);
	s10 = ubo(35);
	// 297: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(36);
	// 300: image_sample v[4:6], v[12:13], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 301: v_mov_b32_e32 v7, vcc_lo
	if (ex) { v7 = s106; }
	// 302: v_mov_b32_e32 v8, s8
	if (ex) { v8 = s8; }
	// 303: v_mov_b32_e32 v45, s9
	if (ex) { v45 = s9; }
	// 304: v_mov_b32_e32 v43, s10
	if (ex) { v43 = s10; }
	// 306: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 307: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 308: v_mul_f32_e32 v40, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v40 = U(r0); }
	// 309: v_mac_f32_e32 v40, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 310: v_sub_f32_e32 v40, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v40 = U(r0); }
	// 311: v_max_f32_e32 v40, 0, v40
	if (ex) { v40 = U(fmax_e(F(0x00000000u), F(v40))); }
	// 312: v_sqrt_f32_e32 v49, v40
	if (ex) { v49 = U(sqrt(flush(F(v40)))); }
	ex = m12; // 313: s_mov_b64 exec, s[12:13]
	// 314: v_sub_f32_e32 v48, v4, v50
	if (ex) { float r0 = esc_fsub(F(v4), F(v50)); v48 = U(r0); }
	// 315: v_sub_f32_e32 v5, v5, v44
	if (ex) { float r0 = esc_fsub(F(v5), F(v44)); v5 = U(r0); }
	// 316: v_sub_f32_e32 v49, v49, v46
	if (ex) { float r0 = esc_fsub(F(v49), F(v46)); v49 = U(r0); }
	// 317: v_sub_f32_e32 v4, v8, v38
	if (ex) { float r0 = esc_fsub(F(v8), F(v38)); v4 = U(r0); }
	// 318: v_sub_f32_e32 v40, v6, v9
	if (ex) { float r0 = esc_fsub(F(v6), F(v9)); v40 = U(r0); }
	// 319: v_mac_f32_e32 v50, v48, v39
	if (ex) { precise float r0 = F(v48) * F(v39); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 320: v_mac_f32_e32 v44, v5, v39
	if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 321: v_mac_f32_e32 v46, v49, v39
	if (ex) { precise float r0 = F(v49) * F(v39); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 322: v_sub_f32_e32 v5, v45, v51
	if (ex) { float r0 = esc_fsub(F(v45), F(v51)); v5 = U(r0); }
	// 323: v_sub_f32_e32 v6, v43, v52
	if (ex) { float r0 = esc_fsub(F(v43), F(v52)); v6 = U(r0); }
	// 324: v_mul_f32_e32 v8, v50, v50
	if (ex) { float r0 = esc_fmul(F(v50), F(v50)); v8 = U(r0); }
	// 325: v_sub_f32_e32 v7, v7, v53
	if (ex) { float r0 = esc_fsub(F(v7), F(v53)); v7 = U(r0); }
	// 326: v_mad_f32 v47, v39, v40, v9
	if (ex) { precise float r0 = F(v39) * F(v40); precise float r1 = r0 + F(v9); v47 = U(r1); }
	// 327: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 328: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 329: v_mac_f32_e32 v8, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 330: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 331: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 332: v_mac_f32_e32 v38, v4, v39
	if (ex) { precise float r0 = F(v4) * F(v39); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 333: v_mac_f32_e32 v51, v5, v39
	if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 334: v_mac_f32_e32 v8, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 335: v_mac_f32_e32 v52, v6, v39
	if (ex) { precise float r0 = F(v6) * F(v39); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 336: v_mac_f32_e32 v53, v7, v39
	if (ex) { precise float r0 = F(v7) * F(v39); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 337: v_rsq_f32_e32 v9, v8
	if (ex) { v9 = U(inversesqrt(flush(F(v8)))); }
	// 338: v_mul_f32_e32 v45, v9, v50
	if (ex) { float r0 = esc_fmul(F(v9), F(v50)); v45 = U(r0); }
	// 339: v_mul_f32_e32 v39, v9, v44
	if (ex) { float r0 = esc_fmul(F(v9), F(v44)); v39 = U(r0); }
	// 340: v_mul_f32_e32 v9, v9, v46
	if (ex) { float r0 = esc_fmul(F(v9), F(v46)); v9 = U(r0); }
	ex = ex && (F(s80) < F(v33)); // 341: v_cmpx_lt_f32_e32 s80, v33
	// 343: s_load_dwordx2 vcc, s[64:65], 0x100
	s106 = ubo(37);
	s107 = ubo(38);
	// 345: v_mad_f32 v10, vcc_hi, v53, -v53
	if (ex) { precise float r0 = F(s107) * F(v53); precise float r1 = r0 + (-F(v53)); v10 = U(r1); }
	// 346: v_mad_f32 v41, vcc_lo, v38, -v38
	if (ex) { precise float r0 = F(s106) * F(v38); precise float r1 = r0 + (-F(v38)); v41 = U(r1); }
	// 347: v_mad_f32 v42, vcc_lo, v51, -v51
	if (ex) { precise float r0 = F(s106) * F(v51); precise float r1 = r0 + (-F(v51)); v42 = U(r1); }
	// 348: v_mad_f32 v8, vcc_lo, v52, -v52
	if (ex) { precise float r0 = F(s106) * F(v52); precise float r1 = r0 + (-F(v52)); v8 = U(r1); }
	// 349: v_mad_f32 v10, v33, v10, v53
	if (ex) { precise float r0 = F(v33) * F(v10); precise float r1 = r0 + F(v53); v10 = U(r1); }
	// 350: v_mad_f32 v41, v33, v41, v38
	if (ex) { precise float r0 = F(v33) * F(v41); precise float r1 = r0 + F(v38); v41 = U(r1); }
	// 351: v_mad_f32 v42, v33, v42, v51
	if (ex) { precise float r0 = F(v33) * F(v42); precise float r1 = r0 + F(v51); v42 = U(r1); }
	// 352: v_mad_f32 v43, v33, v8, v52
	if (ex) { precise float r0 = F(v33) * F(v8); precise float r1 = r0 + F(v52); v43 = U(r1); }
	ex = m12; // 353: s_mov_b64 exec, s[12:13]
	// 354: v_sub_f32_e32 v33, v41, v38
	if (ex) { float r0 = esc_fsub(F(v41), F(v38)); v33 = U(r0); }
	// 355: v_sub_f32_e32 v41, v42, v51
	if (ex) { float r0 = esc_fsub(F(v42), F(v51)); v41 = U(r0); }
	// 356: v_sub_f32_e32 v42, v43, v52
	if (ex) { float r0 = esc_fsub(F(v43), F(v52)); v42 = U(r0); }
	// 357: v_sub_f32_e32 v10, v10, v53
	if (ex) { float r0 = esc_fsub(F(v10), F(v53)); v10 = U(r0); }
	// 358: v_mov_b32_e32 v8, 0x3f4ccccd
	if (ex) { v8 = 0x3f4ccccdu; }
	// 359: v_mad_f32 v40, v32, v33, v38
	if (ex) { precise float r0 = F(v32) * F(v33); precise float r1 = r0 + F(v38); v40 = U(r1); }
	// 360: v_mad_f32 v5, v32, v41, v51
	if (ex) { precise float r0 = F(v32) * F(v41); precise float r1 = r0 + F(v51); v5 = U(r1); }
	// 361: v_mad_f32 v43, v32, v42, v52
	if (ex) { precise float r0 = F(v32) * F(v42); precise float r1 = r0 + F(v52); v43 = U(r1); }
	// 362: v_mad_f32 v44, v32, v10, v53
	if (ex) { precise float r0 = F(v32) * F(v10); precise float r1 = r0 + F(v53); v44 = U(r1); }
	// 363: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 364: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 365: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	ex = ex && (F(s80) < F(v37)); // 366: v_cmpx_lt_f32_e32 s80, v37
	// 368: s_load_dword vcc_lo, s[64:65], 0x12c
	s106 = ubo(39);
	// 369: s_load_dwordx4 s[0:3], s[64:65], 0x110
	s0 = ubo(40);
	s1 = ubo(41);
	s2 = ubo(42);
	// 371: v_mov_b32_e32 v8, vcc_lo
	if (ex) { v8 = s106; }
	// 372: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 373: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 374: v_mov_b32_e32 v33, s2
	if (ex) { v33 = s2; }
	ex = m12; // 375: s_mov_b64 exec, s[12:13]
	m106 = m12; // 376: s_mov_b64 vcc, s[12:13]
	// 377: v_sub_f32_e32 v10, v10, v40
	if (ex) { float r0 = esc_fsub(F(v10), F(v40)); v10 = U(r0); }
	// 378: v_sub_f32_e32 v32, v32, v5
	if (ex) { float r0 = esc_fsub(F(v32), F(v5)); v32 = U(r0); }
	// 379: v_sub_f32_e32 v33, v33, v43
	if (ex) { float r0 = esc_fsub(F(v33), F(v43)); v33 = U(r0); }
	// 380: v_sub_f32_e32 v37, v8, v44
	if (ex) { float r0 = esc_fsub(F(v8), F(v44)); v37 = U(r0); }
	// 381: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 382: v_mac_f32_e32 v40, v10, v35
	if (ex) { precise float r0 = F(v10) * F(v35); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 383: v_mad_f32 v42, v35, v32, v5
	if (ex) { precise float r0 = F(v35) * F(v32); precise float r1 = r0 + F(v5); v42 = U(r1); }
	// 384: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 385: v_mac_f32_e32 v43, v33, v35
	if (ex) { precise float r0 = F(v33) * F(v35); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 386: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 387: v_mac_f32_e32 v44, v37, v35
	if (ex) { precise float r0 = F(v37) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	ex = ex && (F(s80) < F(v36)); // 388: v_cmpx_lt_f32_e32 s80, v36
	// 390: s_load_dwordx4 s[0:3], s[64:65], 0x150
	s0 = ubo(43);
	s1 = ubo(44);
	s2 = ubo(45);
	// 392: v_mov_b32_e32 v8, s0
	if (ex) { v8 = s0; }
	// 393: v_mov_b32_e32 v33, s1
	if (ex) { v33 = s1; }
	// 394: v_mov_b32_e32 v10, s2
	if (ex) { v10 = s2; }
	ex = m106; // 395: s_mov_b64 exec, vcc
	// 396: s_load_dword s18, s[68:69], 0x300
	s18 = ubo(46);
	// 397: v_sub_f32_e32 v32, v8, v40
	if (ex) { float r0 = esc_fsub(F(v8), F(v40)); v32 = U(r0); }
	// 398: v_sub_f32_e32 v33, v33, v42
	if (ex) { float r0 = esc_fsub(F(v33), F(v42)); v33 = U(r0); }
	// 399: v_sub_f32_e32 v10, v10, v43
	if (ex) { float r0 = esc_fsub(F(v10), F(v43)); v10 = U(r0); }
	// 400: v_sub_f32_e32 v8, 0x3f4ccccd, v44
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v44)); v8 = U(r0); }
	m106 = ex && (F(s81) > F(s80)); // 401: v_cmp_gt_f32_sdwa vcc, s81, s80 src0_sel:DWORD src1_sel:DWORD
	// 402: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 403: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 404: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 405: v_mac_f32_e32 v40, v32, v34
	if (ex) { precise float r0 = F(v32) * F(v34); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 406: v_mac_f32_e32 v42, v33, v34
	if (ex) { precise float r0 = F(v33) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 407: v_mac_f32_e32 v43, v10, v34
	if (ex) { precise float r0 = F(v10) * F(v34); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 408: v_mac_f32_e32 v44, v8, v34
	if (ex) { precise float r0 = F(v8) * F(v34); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 409: s_load_dword s19, s[68:69], 0x970
	s19 = ubo(47);
	bool c409 = m106; // 410: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c409) {
		// 411: s_load_dwordx2 vcc, s[64:65], 0x198
		s106 = ubo(48);
		s107 = ubo(49);
		// 413: s_load_dword s16, s[64:65], 0x190
		s16 = ubo(50);
		// 415: v_mad_f32 v7, s18, vcc_lo, v12
		if (ex) { precise float r0 = F(s18) * F(s106); precise float r1 = r0 + F(v12); v7 = U(r1); }
		// 416: v_mad_f32 v8, s18, vcc_hi, v13
		if (ex) { precise float r0 = F(s18) * F(s107); precise float r1 = r0 + F(v13); v8 = U(r1); }
		// 417: image_sample v[4:6], v[12:13], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 418: v_mul_f32_sdwa v10, s19, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s16)); v10 = U(r0); }
		// 419: image_sample v7, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 421: v_mul_f32_e32 v8, v10, v4
		if (ex) { float r0 = esc_fmul(F(v10), F(v4)); v8 = U(r0); }
		// 423: v_mul_f32_e32 v4, v10, v7
		if (ex) { float r0 = esc_fmul(F(v10), F(v7)); v4 = U(r0); }
		// 424: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 425: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 426: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 427: v_mul_f32_e32 v32, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v32 = U(r0); }
	// 428: v_mul_f32_e32 v33, v5, v21
	if (ex) { float r0 = esc_fmul(F(v5), F(v21)); v33 = U(r0); }
	// 429: v_mul_f32_e32 v41, v4, v21
	if (ex) { float r0 = esc_fmul(F(v4), F(v21)); v41 = U(r0); }
	// 430: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 431: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 432: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 433: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 434: s_mov_b64 s[4:5], exec
	ex = ex && (F(s80) < F(v31)); // 435: v_cmpx_lt_f32_e32 s80, v31
	// 437: s_load_dword vcc_lo, s[64:65], 0x1cc
	s106 = ubo(51);
	// 438: s_load_dwordx4 s[0:3], s[64:65], 0x1b0
	s0 = ubo(52);
	s1 = ubo(53);
	s2 = ubo(54);
	// 440: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 441: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 442: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 443: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 444: s_mov_b64 exec, s[4:5]
	s20 = 0x3f800000u; // 445: s_mov_b32 s20, 1.0
	// 446: v_mac_f32_e64 v45, v30, -v45
	if (ex) { precise float r0 = F(v30) * (-F(v45)); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 447: v_add_f32_e32 v10, v30, v9
	if (ex) { float r0 = esc_fadd(F(v30), F(v9)); v10 = U(r0); }
	// 448: v_mac_f32_e64 v39, v30, -v39
	if (ex) { precise float r0 = F(v30) * (-F(v39)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 449: v_sub_f32_e32 v6, v6, v40
	if (ex) { float r0 = esc_fsub(F(v6), F(v40)); v6 = U(r0); }
	// 450: v_sub_f32_e32 v7, v7, v42
	if (ex) { float r0 = esc_fsub(F(v7), F(v42)); v7 = U(r0); }
	// 451: v_mul_f32_e32 v31, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v31 = U(r0); }
	// 452: v_mac_f32_e64 v10, v30, -v9
	if (ex) { precise float r0 = F(v30) * (-F(v9)); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 453: v_sub_f32_e32 v5, v5, v43
	if (ex) { float r0 = esc_fsub(F(v5), F(v43)); v5 = U(r0); }
	// 454: v_sub_f32_e32 v4, v4, v44
	if (ex) { float r0 = esc_fsub(F(v4), F(v44)); v4 = U(r0); }
	m106 = ex && (F(s80) < F(v20)); // 455: v_cmp_lt_f32_e32 vcc, s80, v20
	// 456: v_mac_f32_e32 v31, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 457: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 458: v_mac_f32_e32 v40, v6, v30
	if (ex) { precise float r0 = F(v6) * F(v30); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 459: v_mac_f32_e32 v42, v7, v30
	if (ex) { precise float r0 = F(v7) * F(v30); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 460: v_mac_f32_e32 v43, v5, v30
	if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 461: v_mac_f32_e32 v31, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 462: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 463: v_mac_f32_e32 v44, v4, v30
	if (ex) { precise float r0 = F(v4) * F(v30); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 464: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 465: v_mac_f32_e64 v47, v30, -v47
	if (ex) { precise float r0 = F(v30) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 466: v_rsq_f32_e32 v34, v31
	if (ex) { v34 = U(inversesqrt(flush(F(v31)))); }
	// 467: v_mul_f32_e32 v31, v34, v45
	if (ex) { float r0 = esc_fmul(F(v34), F(v45)); v31 = U(r0); }
	// 468: v_mul_f32_e32 v30, v34, v39
	if (ex) { float r0 = esc_fmul(F(v34), F(v39)); v30 = U(r0); }
	// 469: v_mul_f32_e32 v21, v34, v10
	if (ex) { float r0 = esc_fmul(F(v34), F(v10)); v21 = U(r0); }
	bool c469 = subgroupAny(m106); // 470: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c469) {
		// 471: s_load_dwordx2 s[12:13], s[64:65], 0x240
		s12 = ubo(55);
		s13 = ubo(56);
		// 473: s_load_dwordx2 s[14:15], s[64:65], 0x220
		s14 = ubo(57);
		s15 = ubo(58);
		// 474: s_load_dwordx2 s[16:17], s[64:65], 0x210
		s16 = ubo(59);
		s17 = ubo(60);
		// 475: s_load_dword vcc_lo, s[64:65], 0x218
		s106 = ubo(61);
		// 476: s_load_dwordx4 s[8:11], s[64:65], 0x200
		s8 = ubo(62);
		s9 = ubo(63);
		s10 = ubo(64);
		// 477: s_load_dword s20, s[64:65], 0x230
		s20 = ubo(65);
		// 479: v_mad_f32 v4, s18, s12, v12
		if (ex) { precise float r0 = F(s18) * F(s12); precise float r1 = r0 + F(v12); v4 = U(r1); }
		// 480: v_mad_f32 v5, s18, s13, v13
		if (ex) { precise float r0 = F(s18) * F(s13); precise float r1 = r0 + F(v13); v5 = U(r1); }
		// 481: v_mul_f32_e32 v36, s14, v21
		if (ex) { float r0 = esc_fmul(F(s14), F(v21)); v36 = U(r0); }
		// 482: v_sub_f32_sdwa v35, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v35 = U(r0); }
		// 483: v_mul_f32_sdwa v13, s19, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s8)); v13 = U(r0); }
		// 484: v_mul_f32_sdwa v12, s19, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s9)); v12 = U(r0); }
		// 485: image_sample v[4:5], v[4:5], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 486: v_mul_f32_sdwa v34, s19, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s19), F(s10)); v34 = U(r0); }
		// 487: v_rcp_f32_e32 v35, v35
		if (ex) { v35 = U((1.0 / flush(F(v35)))); }
		// 489: v_mad_f32 v37, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 490: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 491: v_mul_f32_e32 v4, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
		// 492: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 493: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 494: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 495: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 496: v_mul_f32_e32 v10, v4, v31
		if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v10 = U(r0); }
		// 497: v_mul_f32_e32 v39, v4, v30
		if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v39 = U(r0); }
		// 498: v_madak_f32 v4, v4, v21, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 499: v_mac_f32_e32 v10, v37, v36
		if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 500: v_mac_f32_e32 v39, v5, v36
		if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 501: v_mul_f32_e32 v36, v10, v10
		if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v36 = U(r0); }
		// 502: v_mac_f32_e32 v36, v39, v39
		if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 503: v_mac_f32_e32 v36, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 504: v_rsq_f32_e32 v36, v36
		if (ex) { v36 = U(inversesqrt(flush(F(v36)))); }
		// 505: v_mul_f32_e32 v38, s15, v36
		if (ex) { float r0 = esc_fmul(F(s15), F(v36)); v38 = U(r0); }
		// 506: v_mad_f32 v4, v4, v36, -1.0
		if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 507: v_mul_f32_e32 v36, v38, v10
		if (ex) { float r0 = esc_fmul(F(v38), F(v10)); v36 = U(r0); }
		// 508: v_mul_f32_e32 v5, v38, v39
		if (ex) { float r0 = esc_fmul(F(v38), F(v39)); v5 = U(r0); }
		// 509: v_mad_f32 v4, s15, v4, 1.0
		if (ex) { precise float r0 = F(s15) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 510: v_mul_f32_e32 v38, v22, v36
		if (ex) { float r0 = esc_fmul(F(v22), F(v36)); v38 = U(r0); }
		// 511: v_mul_f32_e32 v37, v54, v36
		if (ex) { float r0 = esc_fmul(F(v54), F(v36)); v37 = U(r0); }
		// 512: v_mul_f32_e32 v10, v55, v36
		if (ex) { float r0 = esc_fmul(F(v55), F(v36)); v10 = U(r0); }
		// 513: v_mad_f32 v36, v25, v5, v38
		if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v38); v36 = U(r1); }
		// 514: v_mad_f32 v38, v26, v5, v37
		if (ex) { precise float r0 = F(v26) * F(v5); precise float r1 = r0 + F(v37); v38 = U(r1); }
		// 515: v_mac_f32_e32 v10, v5, v24
		if (ex) { precise float r0 = F(v5) * F(v24); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 516: v_mac_f32_e32 v36, v4, v15
		if (ex) { precise float r0 = F(v4) * F(v15); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 517: v_mac_f32_e32 v38, v4, v14
		if (ex) { precise float r0 = F(v4) * F(v14); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 518: v_mac_f32_e32 v10, v4, v16
		if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 519: v_mul_f32_e32 v4, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v4 = U(r0); }
		// 520: v_mul_f32_e32 v5, v36, v29
		if (ex) { float r0 = esc_fmul(F(v36), F(v29)); v5 = U(r0); }
		// 521: v_mac_f32_e32 v4, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 522: v_mac_f32_e32 v5, v27, v38
		if (ex) { precise float r0 = F(v27) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 523: v_mad_f32 v27, v10, v10, v4
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v4); v27 = U(r1); }
		// 524: v_mad_f32 v4, v10, v28, v5
		if (ex) { precise float r0 = F(v10) * F(v28); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 525: v_rsq_f32_e32 v5, v27
		if (ex) { v5 = U(inversesqrt(flush(F(v27)))); }
		// 526: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 527: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 528: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 529: v_mul_f32_e32 v4, s16, v4
		if (ex) { float r0 = esc_fmul(F(s16), F(v4)); v4 = U(r0); }
		// 530: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 531: v_add_f32_sdwa v4, -s17, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v4))); v4 = U(r0); }
		// 532: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 533: v_mul_f32_sdwa v5, v35, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v35), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 534: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 535: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 536: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 537: v_mul_f32_e32 v4, v13, v5
		if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v4 = U(r0); }
		// 538: v_mul_f32_e32 v35, v12, v5
		if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v35 = U(r0); }
		// 539: v_mul_f32_e32 v5, v34, v5
		if (ex) { float r0 = esc_fmul(F(v34), F(v5)); v5 = U(r0); }
	}
	// 540: v_mul_f32_e32 v12, v22, v31
	if (ex) { float r0 = esc_fmul(F(v22), F(v31)); v12 = U(r0); }
	// 541: v_mul_f32_e32 v13, v54, v31
	if (ex) { float r0 = esc_fmul(F(v54), F(v31)); v13 = U(r0); }
	// 542: v_mul_f32_e32 v23, v55, v31
	if (ex) { float r0 = esc_fmul(F(v55), F(v31)); v23 = U(r0); }
	// 543: v_interp_p1_f32_e32 v27, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 544: v_interp_p1_f32_e32 v22, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 545: v_mad_f32 v18, v25, v30, v12
	if (ex) { precise float r0 = F(v25) * F(v30); precise float r1 = r0 + F(v12); v18 = U(r1); }
	// 546: v_mad_f32 v12, v26, v30, v13
	if (ex) { precise float r0 = F(v26) * F(v30); precise float r1 = r0 + F(v13); v12 = U(r1); }
	// 547: v_mac_f32_e32 v23, v30, v24
	if (ex) { precise float r0 = F(v30) * F(v24); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v27 = iattr(0, 2); // 548: v_interp_p2_f32_e32 v27, v1, attr0.z
	// 549: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 550: v_mac_f32_e32 v18, v21, v15
	if (ex) { precise float r0 = F(v21) * F(v15); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 551: v_mac_f32_e32 v12, v21, v14
	if (ex) { precise float r0 = F(v21) * F(v14); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 552: v_mad_f32 v13, v16, v21, v23
	if (ex) { precise float r0 = F(v16) * F(v21); precise float r1 = r0 + F(v23); v13 = U(r1); }
	// 553: v_rcp_f32_e32 v21, v27
	if (ex) { v21 = U((1.0 / flush(F(v27)))); }
	if (ex) v22 = iattr(0, 1); // 554: v_interp_p2_f32_e32 v22, v1, attr0.y
	// 555: v_mul_f32_e32 v23, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v23 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 556: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 557: v_mad_f32 v1, v11, s20, -v11
	if (ex) { precise float r0 = F(v11) * F(s20); precise float r1 = r0 + (-F(v11)); v1 = U(r1); }
	// 558: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(66);
	// 559: v_mul_f32_e32 v22, v21, v22
	if (ex) { float r0 = esc_fmul(F(v21), F(v22)); v22 = U(r0); }
	// 560: v_mac_f32_e32 v23, v12, v12
	if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 561: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 562: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(67);
	s1 = ubo(68);
	// 563: v_mac_f32_e32 v11, v1, v17
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 564: v_mad_f32 v1, -0.5, v22, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 565: v_mac_f32_e32 v23, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 566: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 567: v_mac_f32_e32 v32, v17, v4
	if (ex) { precise float r0 = F(v17) * F(v4); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 568: v_mac_f32_e32 v33, v17, v35
	if (ex) { precise float r0 = F(v17) * F(v35); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 570: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 571: v_rsq_f32_e32 v21, v23
	if (ex) { v21 = U(inversesqrt(flush(F(v23)))); }
	// 572: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 573: v_mac_f32_e32 v41, v17, v5
	if (ex) { precise float r0 = F(v17) * F(v5); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 574: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 575: s_mov_b64 s[2:3], exec
	// 576: v_mul_f32_e32 v17, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v17 = U(r0); }
	// 577: v_mul_f32_e32 v18, v21, v13
	if (ex) { float r0 = esc_fmul(F(v21), F(v13)); v18 = U(r0); }
	// 578: v_mul_f32_e32 v10, v21, v12
	if (ex) { float r0 = esc_fmul(F(v21), F(v12)); v10 = U(r0); }
	// 579: v_mad_f32 v12, |v21|, |v12|, |v17|
	if (ex) { precise float r0 = abs(F(v21)) * abs(F(v12)); precise float r1 = r0 + abs(F(v17)); v12 = U(r1); }
	// 580: v_mac_f32_e64 v12, |v13|, |v21|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v21)); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 581: v_rcp_f32_e32 v21, v12
	if (ex) { v21 = U((1.0 / flush(F(v12)))); }
	// 582: v_mul_f32_e32 v12, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v12 = U(r0); }
	// 583: v_mul_f32_e32 v13, v21, v17
	if (ex) { float r0 = esc_fmul(F(v21), F(v17)); v13 = U(r0); }
	// 584: v_mul_f32_e32 v17, v21, v10
	if (ex) { float r0 = esc_fmul(F(v21), F(v10)); v17 = U(r0); }
	// 585: v_mov_b32_e32 v10, v13
	if (ex) { v10 = v13; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 586: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 588: v_cmp_le_f32_e32 vcc, 0, v13
	// 589: v_add_f32_sdwa v10, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v10 = U(r0); }
	// 590: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 591: v_cndmask_b32_sdwa v10, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v17)); // 592: v_cmp_le_f32_e32 vcc, 0, v17
	// 593: v_cndmask_b32_sdwa v17, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v12))) : v12); }
	ex = m2; // 594: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 595: s_bfm_b32 vcc_lo, 4, 20
	// 596: v_fma_f32 v13, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 597: v_log_f32_sdwa v20, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v20 = U(log2(flush(abs(F(v43))))); }
	// 598: v_log_f32_sdwa v17, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v42))))); }
	// 599: v_max_f32_sdwa v12, 0, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v19)), 0.0, 1.0); v12 = U(cl); }
	// 600: v_add_f32_sdwa v9, |v15|, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v15)), abs(F(v14))); v9 = U(r0); }
	// 601: v_mad_f32 v18, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 602: v_mul_f32_e32 v19, 0x3ee8ba2e, v20
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v20)); v19 = U(r0); }
	// 603: v_fma_f32 v13, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 604: v_mul_f32_e32 v10, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v10 = U(r0); }
	// 605: v_mul_f32_e32 v11, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v11 = U(r0); }
	// 606: v_cvt_u32_f32_e32 v18, v18
	if (ex) { v18 = cvt_u32(F(v18)); }
	// 607: v_exp_f32_e32 v19, v19
	if (ex) { v19 = U(exp2(flush(F(v19)))); }
	// 608: v_log_f32_sdwa v8, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v40))))); }
	// 609: v_mad_f32 v12, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 610: v_add_f32_sdwa v17, v9, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v9), abs(F(v16))); v17 = U(r0); }
	// 611: v_and_b32_e32 v18, 0xfff, v18
	if (ex) { v18 = (0x00000fffu & v18); }
	// 612: v_mad_f32 v13, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 613: v_mul_f32_e32 v9, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v9 = U(r0); }
	// 614: v_cvt_pk_u8_f32 v19, v10, 3, 0
	if (ex) { v19 = cvt_pk_u8(F(v10), 0x00000003u, 0x00000000u); }
	// 615: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 616: v_mul_f32_e32 v20, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v20 = U(r0); }
	// 617: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 618: v_rcp_f32_e32 v8, v17
	if (ex) { v8 = U((1.0 / flush(F(v17)))); }
	// 619: v_lshlrev_b32_e32 v10, 12, v18
	if (ex) { v10 = (v18 << (0x0000000cu & 31u)); }
	// 620: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 621: v_max_f32_sdwa v7, 0, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v44)), 0.0, 1.0); v7 = U(cl); }
	// 622: v_cvt_pk_u8_f32 v17, v9, 2, v19
	if (ex) { v17 = cvt_pk_u8(F(v9), 0x00000002u, v19); }
	// 623: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 624: v_exp_f32_e32 v18, v20
	if (ex) { v18 = U(exp2(flush(F(v20)))); }
	// 625: v_lshl_or_b32 v12, v12, 4, 0x8001
	if (ex) { v12 = ((v12 << (0x00000004u & 31u)) | 0x00008001u); }
	// 626: v_max_f32_sdwa v6, 0, v47 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v47)), 0.0, 1.0); v6 = U(cl); }
	// 627: v_mul_f32_e32 v9, v16, v8
	if (ex) { float r0 = esc_fmul(F(v16), F(v8)); v9 = U(r0); }
	// 628: v_and_or_b32 v10, 0xfff, v13, v10
	if (ex) { v10 = ((0x00000fffu & v13) | v10); }
	// 629: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 630: v_cvt_pk_u8_f32 v13, v11, 1, v17
	if (ex) { v13 = cvt_pk_u8(F(v11), 0x00000001u, v17); }
	// 631: v_mul_f32_e32 v16, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v16 = U(r0); }
	// 632: v_and_or_b32 v12, 0xff0080f1, v12, vcc_lo
	if (ex) { v12 = ((0xff0080f1u & v12) | s106); }
	// 633: v_mul_f32_e32 v17, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v17 = U(r0); }
	// 634: v_mul_f32_e32 v11, v8, v15
	if (ex) { float r0 = esc_fmul(F(v8), F(v15)); v11 = U(r0); }
	// 635: v_cvt_pk_u8_f32 v6, v7, 3, v10
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v10); }
	// 636: v_cvt_pk_u8_f32 v7, v16, 0, v13
	if (ex) { v7 = cvt_pk_u8(F(v16), 0x00000000u, v13); }
	// 637: v_mul_f32_e32 v10, v14, v8
	if (ex) { float r0 = esc_fmul(F(v14), F(v8)); v10 = U(r0); }
	// 638: v_cvt_pk_u8_f32 v8, v17, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v17), 0x00000003u, v12); }
	// 639: v_mov_b32_e32 v12, v11
	if (ex) { v12 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 640: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 642: v_cmp_le_f32_e32 vcc, 0, v11
	// 643: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 644: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 645: v_cmp_le_f32_e32 vcc, 0, v10
	// 646: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 647: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 648: s_mov_b64 exec, s[2:3]
	// 649: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 650: v_mul_f32_e32 v4, 0x3a83126f, v33
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v33)); v4 = U(r0); }
	// 651: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 652: v_mul_f32_e32 v3, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v3 = U(r0); }
	// 653: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 654: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 655: v_mul_f32_e32 v5, 0x3a83126f, v32
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v32)); v5 = U(r0); }
	// 656: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 657: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 658: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 659: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 660: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 661: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 662: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 663: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 664: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 665: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 666: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 667: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m66; // 668: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 669: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 670: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 671: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 672: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 673: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 674: exp mrt5 v1, v1, v2, v2 done compr
}
