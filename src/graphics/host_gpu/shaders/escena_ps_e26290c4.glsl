// GENERADO por tools/rn/escena/gen.py desde e26290c499bf27e5 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s71 = 0x3d4ccccdu; // 4: s_mov_b32 s71, 0x3d4ccccd
	// 6: s_load_dword s68, s[56:57], 0x38
	s68 = ubo(0);
	// 7: s_load_dword s70, s[56:57], 0x60
	s70 = ubo(1);
	// 8: s_load_dword s69, s[56:57], 0x150
	s69 = ubo(2);
	// 9: s_load_dwordx2 s[2:3], s[56:57], 0x200
	s2 = ubo(3);
	s3 = ubo(4);
	// 12: s_load_dwordx2 s[64:65], s[56:57], 0x124
	s64 = ubo(5);
	s65 = ubo(6);
	// 13: s_load_dwordx2 s[66:67], s[56:57], 0x188
	s66 = ubo(7);
	s67 = ubo(8);
	// 15: s_load_dwordx2 s[0:1], s[56:57], 0xe8
	s0 = ubo(9);
	s1 = ubo(10);
	m58 = ex; // 17: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 18: s_wqm_b64 exec, exec
	m106 = ex && (0x00000000u != v4); // 21: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v6 = imov(1, 3, 2); // 22: v_interp_mov_f32_e32 v6, p0, attr1.w
	if (ex) v11 = imov(1, 3, 0); // 23: v_interp_mov_f32_e32 v11, p10, attr1.w
	if (ex) v7 = imov(3, 0, 2); // 24: v_interp_mov_f32_e32 v7, p0, attr3.x
	if (ex) v8 = imov(3, 0, 0); // 25: v_interp_mov_f32_e32 v8, p10, attr3.x
	if (ex) v9 = imov(3, 0, 1); // 26: v_interp_mov_f32_e32 v9, p20, attr3.x
	if (ex) v4 = imov(1, 3, 1); // 27: v_interp_mov_f32_e32 v4, p20, attr1.w
	// 28: v_fma_mix_f32 v10, 1.0, v11, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 29: v_fma_mix_f32 v11, 1.0, v11, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v6))); v11 = U(r0); }
	// 30: v_fma_mix_f32 v12, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v12 = U(r0); }
	// 31: v_fma_mix_f32 v13, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v13 = U(r0); }
	// 32: v_fma_mix_f32 v8, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v8 = U(r0); }
	// 33: v_fma_mix_f32 v9, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	// 34: v_fma_mix_f32 v10, v0, v10, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v6 >> 16u))); v10 = U(r0); }
	// 35: v_fma_mix_f32 v5, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v5 = U(r0); }
	// 36: v_fma_mix_f32 v12, v0, v12, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v7)); v12 = U(r0); }
	if (ex) v22 = imov(1, 2, 2); // 37: v_interp_mov_f32_e32 v22, p0, attr1.z
	if (ex) v26 = imov(1, 2, 0); // 38: v_interp_mov_f32_e32 v26, p10, attr1.z
	// 39: v_fma_mix_f32 v14, v0, v13, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v7 >> 16u))); v14 = U(r0); }
	if (ex) v7 = imov(2, 0, 2); // 40: v_interp_mov_f32_e32 v7, p0, attr2.x
	// 41: v_mac_f32_e32 v10, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 42: v_mac_f32_e32 v12, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	if (ex) v23 = imov(1, 2, 1); // 43: v_interp_mov_f32_e32 v23, p20, attr1.z
	// 44: v_mac_f32_e32 v14, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 45: v_max_f32_sdwa v9, s71, s0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = U(fmax_e(F(s71), F(s0))); }
	// 46: v_sub_nc_u32_e32 v8, 0, v7
	if (ex) { v8 = (0x00000000u - v7); }
	// 47: v_fma_mix_f32 v15, v0, v11, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v6)); v15 = U(r0); }
	// 48: v_fma_mix_f32 v4, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v4 = U(r0); }
	if (ex) v6 = imov(3, 3, 1); // 49: v_interp_mov_f32_e32 v6, p20, attr3.w
	// 50: v_max_f32_sdwa v5, s71, s64 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = U(fmax_e(F(s71), F(s64))); }
	// 52: s_load_dwordx2 s[62:63], s[60:61], 0x6b4
	s62 = ubo(11);
	s63 = ubo(12);
	// 53: v_mac_f32_e32 v15, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 54: v_max_f32_sdwa v4, s71, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s71), F(s66))); }
	if (ex) v27 = imov(3, 2, 2); // 55: v_interp_mov_f32_e32 v27, p0, attr3.z
	if (ex) v39 = imov(3, 2, 0); // 56: v_interp_mov_f32_e32 v39, p10, attr3.z
	// 58: v_rcp_f32_e32 v24, v9
	if (ex) { v24 = U((1.0 / flush(F(v9)))); }
	if (ex) v9 = imov(3, 3, 2); // 59: v_interp_mov_f32_e32 v9, p0, attr3.w
	if (ex) v40 = imov(3, 1, 2); // 60: v_interp_mov_f32_e32 v40, p0, attr3.y
	// 61: v_fma_mix_f32 v42, 1.0, v39, -v27 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v27))); v42 = U(r0); }
	if (ex) v21 = imov(3, 1, 0); // 62: v_interp_mov_f32_e32 v21, p10, attr3.y
	if (ex) v25 = imov(3, 1, 1); // 63: v_interp_mov_f32_e32 v25, p20, attr3.y
	if (ex) v28 = imov(3, 2, 1); // 64: v_interp_mov_f32_e32 v28, p20, attr3.z
	// 65: v_cndmask_b32_sdwa v18, -v14, v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? v14 : U((-F(v14)))); }
	// 66: v_fma_mix_f32 v47, v0, v42, v27 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v42), f16tof32(v27)); v47 = U(r0); }
	// 67: v_fma_mix_f32 v44, 1.0, v21, -v40 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v40))); v44 = U(r0); }
	// 68: v_fma_mix_f32 v43, 1.0, v21, -v40 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v40 >> 16u)))); v43 = U(r0); }
	// 69: v_fma_mix_f32 v29, 1.0, v28, -v27 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v27))); v29 = U(r0); }
	// 70: v_cndmask_b32_sdwa v17, -v10, v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? v10 : U((-F(v10)))); }
	// 71: v_fma_mix_f32 v46, 1.0, v25, -v40 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v40 >> 16u)))); v46 = U(r0); }
	// 72: v_fma_mix_f32 v25, 1.0, v25, -v40 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v40))); v25 = U(r0); }
	// 73: v_rcp_f32_e32 v33, v5
	if (ex) { v33 = U((1.0 / flush(F(v5)))); }
	// 74: v_mad_f32 v21, v1, v29, v47
	if (ex) { precise float r0 = F(v1) * F(v29); precise float r1 = r0 + F(v47); v21 = U(r1); }
	// 75: v_fma_mix_f32 v39, 1.0, v39, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v27 >> 16u)))); v39 = U(r0); }
	// 76: v_fma_mix_f32 v48, v0, v43, v40 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v43), f16tof32((v40 >> 16u))); v48 = U(r0); }
	// 77: v_fma_mix_f32 v40, v0, v44, v40 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v44), f16tof32(v40)); v40 = U(r0); }
	// 78: v_rcp_f32_e32 v13, v4
	if (ex) { v13 = U((1.0 / flush(F(v4)))); }
	// 79: v_cndmask_b32_sdwa v16, -v12, v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v12 : U((-F(v12)))); }
	// 80: v_cndmask_b32_e32 v20, v8, v7, vcc
	if (ex) { v20 = (m106 ? v7 : v8); }
	m106 = ex && !(F(s70) <= F(s68)); // 81: v_cmp_nle_f32_sdwa vcc, s70, s68 src0_sel:DWORD src1_sel:DWORD
	if (ex) v7 = imov(3, 3, 0); // 82: v_interp_mov_f32_e32 v7, p10, attr3.w
	// 83: v_mad_f32 v25, v1, v25, v40
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v40); v25 = U(r1); }
	// 84: v_mul_f32_e32 v29, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v29 = U(r0); }
	// 85: v_cvt_f32_i32_e32 v45, v20
	if (ex) { v45 = U(float(int(v20))); }
	// 86: v_fma_mix_f32 v20, 1.0, v28, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v27 >> 16u)))); v20 = U(r0); }
	// 87: v_fma_mix_f32 v10, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v10 = U(r0); }
	// 88: v_fma_mix_f32 v11, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v11 = U(r0); }
	// 89: v_fma_mix_f32 v7, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v7 = U(r0); }
	// 90: v_mul_f32_e32 v28, v18, v25
	if (ex) { float r0 = esc_fmul(F(v18), F(v25)); v28 = U(r0); }
	// 91: v_cndmask_b32_sdwa v41, 0, s70, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v41 = (m106 ? s70 : 0x00000000u); }
	m106 = ex && !(F(s69) <= F(s68)); // 92: v_cmp_nle_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 93: v_fma_mix_f32 v10, v0, v10, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v9)); v10 = U(r0); }
	// 94: v_mad_f32 v40, v21, -v17, v28
	if (ex) { precise float r0 = F(v21) * (-F(v17)); precise float r1 = r0 + F(v28); v40 = U(r1); }
	// 95: v_cndmask_b32_sdwa v31, 0, s69, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v31 = (m106 ? s69 : 0x00000000u); }
	// 96: s_load_dword vcc_lo, s[56:57], 0x1ec
	s106 = ubo(13);
	// 97: v_mac_f32_e32 v10, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 99: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 100: v_fma_mix_f32 v7, 1.0, v26, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v22 >> 16u)))); v7 = U(r0); }
	// 101: v_mul_f32_sdwa v8, s2, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v8)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 102: v_fma_mix_f32 v14, v0, v7, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v22 >> 16u))); v14 = U(r0); }
	// 103: v_mul_f32_e32 v30, s3, v8
	if (ex) { float r0 = esc_fmul(F(s3), F(v8)); v30 = U(r0); }
	// 104: v_fma_mix_f32 v8, 1.0, v6, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v9 >> 16u)))); v8 = U(r0); }
	// 105: v_fma_mix_f32 v9, v0, v11, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v9 >> 16u))); v9 = U(r0); }
	// 106: v_fma_mix_f32 v6, 1.0, v23, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v22 >> 16u)))); v6 = U(r0); }
	m106 = ex && !(F(v30) <= F(s68)); // 107: v_cmp_nle_f32_sdwa vcc, v30, s68 src0_sel:DWORD src1_sel:DWORD
	// 108: v_mac_f32_e32 v9, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 109: v_mac_f32_e32 v14, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 110: v_cndmask_b32_e32 v19, 0, v30, vcc
	if (ex) { v19 = (m106 ? v30 : 0x00000000u); }
	m106 = ex && (F(s62) >= F(0x00000000u)); // 111: v_cmp_ge_f32_sdwa vcc, s62, 0 src0_sel:DWORD src1_sel:DWORD
	// 112: image_sample v[11:12], [v10, v9], s[12:19], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v9))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); } }
	// 113: image_sample v[4:7], v[14:15], s[4:11], s[52:55] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 114: image_sample v[8:10], v[14:15], s[28:35], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v14), F(v15))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 115: image_sample v[49:51], v[14:15], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v49 = U(r[0]); v50 = U(r[1]); v51 = U(r[2]); } }
	// 116: image_sample v[52:54], v[14:15], s[44:51], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v15))); if (ex) { v52 = U(r[0]); v53 = U(r[1]); v54 = U(r[3]); } }
	// 118: v_cndmask_b32_sdwa v37, v12, s62, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v37 = (m106 ? s62 : v12); }
	m106 = ex && (F(s63) >= F(0x00000000u)); // 119: v_cmp_ge_f32_sdwa vcc, s63, 0 src0_sel:DWORD src1_sel:DWORD
	// 121: v_mad_f32 v5, 2.0, s65, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s65); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 123: v_mad_f32 v43, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 124: v_mad_f32 v44, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 125: v_mad_f32 v7, 2.0, s67, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 126: v_cndmask_b32_sdwa v34, v11, s63, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s63 : v11); }
	// 127: v_mad_f32 v11, 2.0, s1, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s1); precise float r1 = r0 + F(v6); v11 = U(r1); }
	// 128: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	m106 = ex && !(F(v34) <= F(s68)); // 129: v_cmp_nle_f32_sdwa vcc, v34, s68 src0_sel:DWORD src1_sel:DWORD
	// 130: v_add_f32_e32 v35, -1.0, v11
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v11)); v35 = U(r0); }
	// 131: v_cndmask_b32_e32 v32, 0, v34, vcc
	if (ex) { v32 = (m106 ? v34 : 0x00000000u); }
	// 132: s_load_dword vcc_hi, s[56:57], 0x98
	s107 = ubo(14);
	// 133: s_load_dword vcc_lo, s[56:57], 0x88
	s106 = ubo(15);
	// 135: v_mad_f32 v36, 2.0, vcc_hi, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v4); v36 = U(r1); }
	// 136: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 137: v_add_f32_e32 v4, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v4 = U(r0); }
	// 138: v_fma_mix_f32 v5, v0, v39, v27 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v27 >> 16u))); v5 = U(r0); }
	// 139: v_add_f32_e32 v38, -1.0, v36
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v36)); v38 = U(r0); }
	// 140: v_mad_f32 v20, v1, v20, v5
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v5); v20 = U(r1); }
	// 141: v_mul_f32_sdwa v38, v12, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v12), F(v38)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 142: v_mul_f32_e32 v42, v37, v38
	if (ex) { float r0 = esc_fmul(F(v37), F(v38)); v42 = U(r0); }
	m106 = ex && !(F(v42) <= F(s68)); // 143: v_cmp_nle_f32_sdwa vcc, v42, s68 src0_sel:DWORD src1_sel:DWORD
	// 144: v_cndmask_b32_e32 v39, 0, v42, vcc
	if (ex) { v39 = (m106 ? v42 : 0x00000000u); }
	// 145: s_load_dword vcc_lo, s[56:57], 0xd8
	s106 = ubo(16);
	// 147: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 148: v_mul_f32_sdwa v35, v37, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v35)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 149: v_add_f32_e32 v35, s0, v35
	if (ex) { float r0 = esc_fadd(F(s0), F(v35)); v35 = U(r0); }
	// 150: v_add_f32_sdwa v35, -1.0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v35)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 151: v_mul_f32_e32 v35, v24, v35
	if (ex) { float r0 = esc_fmul(F(v24), F(v35)); v35 = U(r0); }
	// 152: v_mad_f32 v24, v1, v46, v48
	if (ex) { precise float r0 = F(v1) * F(v46); precise float r1 = r0 + F(v48); v24 = U(r1); }
	// 153: v_mul_f32_e32 v46, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v46 = U(r0); }
	m106 = ex && !(F(v35) <= F(s68)); // 154: v_cmp_nle_f32_sdwa vcc, v35, s68 src0_sel:DWORD src1_sel:DWORD
	// 155: v_mul_f32_e32 v9, v17, v24
	if (ex) { float r0 = esc_fmul(F(v17), F(v24)); v9 = U(r0); }
	// 156: v_mac_f32_e32 v46, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 157: v_mac_f32_e64 v29, -v18, v24
	if (ex) { precise float r0 = (-F(v18)) * F(v24); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 158: v_cndmask_b32_e32 v37, 0, v35, vcc
	if (ex) { v37 = (m106 ? v35 : 0x00000000u); }
	// 159: s_load_dword vcc_lo, s[56:57], 0x118
	s106 = ubo(17);
	// 160: v_sub_f32_e32 v5, 1.0, v46
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v46)); v5 = U(r0); }
	// 162: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 163: v_mac_f32_e64 v9, -v16, v25
	if (ex) { precise float r0 = (-F(v16)) * F(v25); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 164: v_mul_f32_e32 v27, v45, v29
	if (ex) { float r0 = esc_fmul(F(v45), F(v29)); v27 = U(r0); }
	// 165: v_mul_f32_e32 v29, v45, v40
	if (ex) { float r0 = esc_fmul(F(v45), F(v40)); v29 = U(r0); }
	// 166: v_max_f32_e32 v47, 0, v5
	if (ex) { v47 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 167: v_mul_f32_sdwa v11, v11, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 168: v_add_f32_e32 v4, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v4 = U(r0); }
	// 169: v_mul_f32_e32 v28, v45, v9
	if (ex) { float r0 = esc_fmul(F(v45), F(v9)); v28 = U(r0); }
	// 170: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 171: v_sqrt_f32_e32 v45, v47
	if (ex) { v45 = U(sqrt(flush(F(v47)))); }
	// 172: v_add_f32_e32 v6, s64, v11
	if (ex) { float r0 = esc_fadd(F(s64), F(v11)); v6 = U(r0); }
	// 173: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 174: v_add_f32_sdwa v6, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 175: v_mul_f32_e32 v40, v33, v6
	if (ex) { float r0 = esc_fmul(F(v33), F(v6)); v40 = U(r0); }
	m106 = ex && !(F(v40) <= F(s68)); // 176: v_cmp_nle_f32_sdwa vcc, v40, s68 src0_sel:DWORD src1_sel:DWORD
	// 177: v_cndmask_b32_e32 v38, 0, v40, vcc
	if (ex) { v38 = (m106 ? v40 : 0x00000000u); }
	// 178: s_load_dword vcc_lo, s[56:57], 0x178
	s106 = ubo(18);
	// 180: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 181: v_mul_f32_sdwa v4, v5, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 182: v_add_f32_e32 v4, s66, v4
	if (ex) { float r0 = esc_fadd(F(s66), F(v4)); v4 = U(r0); }
	// 183: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 184: v_mul_f32_e32 v36, v13, v4
	if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v36 = U(r0); }
	m106 = ex && !(F(v36) <= F(s68)); // 185: v_cmp_nle_f32_sdwa vcc, v36, s68 src0_sel:DWORD src1_sel:DWORD
	// 186: v_cndmask_b32_e32 v33, 0, v36, vcc
	if (ex) { v33 = (m106 ? v36 : 0x00000000u); }
	m106 = ex && (F(s70) > F(s68)); // 187: v_cmp_gt_f32_sdwa vcc, s70, s68 src0_sel:DWORD src1_sel:DWORD
	bool c187 = m106; // 188: s_cbranch_vccz 5 (uniforme: vcc de dos escalares)
	if (c187) {
		// 191: image_sample v[7:9], v[14:15], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	}
	// 192: v_add_f32_e32 v46, v47, v46
	if (ex) { float r0 = esc_fadd(F(v47), F(v46)); v46 = U(r0); }
	// 194: v_sub_f32_e32 v7, v7, v49
	if (ex) { float r0 = esc_fsub(F(v7), F(v49)); v7 = U(r0); }
	// 195: v_sub_f32_e32 v47, v8, v50
	if (ex) { float r0 = esc_fsub(F(v8), F(v50)); v47 = U(r0); }
	// 196: v_sub_f32_e32 v48, v9, v51
	if (ex) { float r0 = esc_fsub(F(v9), F(v51)); v48 = U(r0); }
	// 197: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 198: v_rsq_f32_e32 v8, v46
	if (ex) { v8 = U(inversesqrt(flush(F(v46)))); }
	// 199: v_mad_f32 v11, v41, v7, v49
	if (ex) { precise float r0 = F(v41) * F(v7); precise float r1 = r0 + F(v49); v11 = U(r1); }
	// 200: v_mad_f32 v12, v41, v47, v50
	if (ex) { precise float r0 = F(v41) * F(v47); precise float r1 = r0 + F(v50); v12 = U(r1); }
	// 201: v_mad_f32 v13, v41, v48, v51
	if (ex) { precise float r0 = F(v41) * F(v48); precise float r1 = r0 + F(v51); v13 = U(r1); }
	// 202: v_mov_b32_e32 v41, 0x3f4ccccd
	if (ex) { v41 = 0x3f4ccccdu; }
	// 203: v_mul_f32_e32 v51, v8, v43
	if (ex) { float r0 = esc_fmul(F(v8), F(v43)); v51 = U(r0); }
	// 204: v_mul_f32_e32 v43, v8, v44
	if (ex) { float r0 = esc_fmul(F(v8), F(v44)); v43 = U(r0); }
	// 205: v_mul_f32_e32 v44, v8, v45
	if (ex) { float r0 = esc_fmul(F(v8), F(v45)); v44 = U(r0); }
	// 206: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 207: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 208: v_mov_b32_e32 v50, 1.0
	if (ex) { v50 = 0x3f800000u; }
	// 209: v_mov_b32_e32 v48, 1.0
	if (ex) { v48 = 0x3f800000u; }
	// 210: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 211: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	m12 = ex; // 212: s_mov_b64 s[12:13], exec
	ex = ex && (F(s68) < F(v42)); // 213: v_cmpx_lt_f32_e32 s68, v42
	// 215: s_load_dwordx4 s[8:11], s[56:57], 0x70
	s8 = ubo(19);
	s9 = ubo(20);
	s10 = ubo(21);
	// 216: s_load_dword vcc_lo, s[56:57], 0x8c
	s106 = ubo(22);
	// 219: image_sample v[7:9], v[14:15], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v14), F(v15))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 220: v_mov_b32_e32 v41, vcc_lo
	if (ex) { v41 = s106; }
	// 221: v_mov_b32_e32 v48, s8
	if (ex) { v48 = s8; }
	// 222: v_mov_b32_e32 v47, s9
	if (ex) { v47 = s9; }
	// 223: v_mov_b32_e32 v45, s10
	if (ex) { v45 = s10; }
	// 225: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 226: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 227: v_mul_f32_e32 v42, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v42 = U(r0); }
	// 228: v_mac_f32_e32 v42, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 229: v_sub_f32_e32 v42, 1.0, v42
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v42 = U(r0); }
	// 230: v_max_f32_e32 v42, 0, v42
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v42))); }
	// 231: v_sqrt_f32_e32 v50, v42
	if (ex) { v50 = U(sqrt(flush(F(v42)))); }
	ex = m12; // 232: s_mov_b64 exec, s[12:13]
	// 233: v_sub_f32_e32 v42, v7, v51
	if (ex) { float r0 = esc_fsub(F(v7), F(v51)); v42 = U(r0); }
	// 234: v_sub_f32_e32 v49, v8, v43
	if (ex) { float r0 = esc_fsub(F(v8), F(v43)); v49 = U(r0); }
	// 235: v_sub_f32_e32 v50, v50, v44
	if (ex) { float r0 = esc_fsub(F(v50), F(v44)); v50 = U(r0); }
	// 236: v_sub_f32_e32 v7, v48, v11
	if (ex) { float r0 = esc_fsub(F(v48), F(v11)); v7 = U(r0); }
	// 237: v_sub_f32_e32 v8, v47, v12
	if (ex) { float r0 = esc_fsub(F(v47), F(v12)); v8 = U(r0); }
	// 238: v_mac_f32_e32 v51, v42, v39
	if (ex) { precise float r0 = F(v42) * F(v39); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 239: v_mac_f32_e32 v43, v49, v39
	if (ex) { precise float r0 = F(v49) * F(v39); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 240: v_mac_f32_e32 v44, v50, v39
	if (ex) { precise float r0 = F(v50) * F(v39); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 241: v_sub_f32_e32 v47, v45, v13
	if (ex) { float r0 = esc_fsub(F(v45), F(v13)); v47 = U(r0); }
	// 242: v_sub_f32_e32 v45, v9, v10
	if (ex) { float r0 = esc_fsub(F(v9), F(v10)); v45 = U(r0); }
	// 243: v_mul_f32_e32 v42, v51, v51
	if (ex) { float r0 = esc_fmul(F(v51), F(v51)); v42 = U(r0); }
	// 244: v_sub_f32_e32 v46, v41, v52
	if (ex) { float r0 = esc_fsub(F(v41), F(v52)); v46 = U(r0); }
	// 245: v_mad_f32 v7, v39, v7, v11
	if (ex) { precise float r0 = F(v39) * F(v7); precise float r1 = r0 + F(v11); v7 = U(r1); }
	// 246: v_mad_f32 v8, v39, v8, v12
	if (ex) { precise float r0 = F(v39) * F(v8); precise float r1 = r0 + F(v12); v8 = U(r1); }
	// 247: v_mad_f32 v9, v39, v47, v13
	if (ex) { precise float r0 = F(v39) * F(v47); precise float r1 = r0 + F(v13); v9 = U(r1); }
	// 248: v_mac_f32_e32 v42, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 249: v_mad_f32 v41, v39, v45, v10
	if (ex) { precise float r0 = F(v39) * F(v45); precise float r1 = r0 + F(v10); v41 = U(r1); }
	// 250: v_mad_f32 v10, v39, v46, v52
	if (ex) { precise float r0 = F(v39) * F(v46); precise float r1 = r0 + F(v52); v10 = U(r1); }
	// 251: v_mad_f32 v6, -v54, v39, v54
	if (ex) { precise float r0 = (-F(v54)) * F(v39); precise float r1 = r0 + F(v54); v6 = U(r1); }
	// 252: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 253: v_mac_f32_e32 v42, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 254: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 255: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 256: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 257: v_rsq_f32_e32 v4, v42
	if (ex) { v4 = U(inversesqrt(flush(F(v42)))); }
	// 258: v_mul_f32_e32 v47, v4, v51
	if (ex) { float r0 = esc_fmul(F(v4), F(v51)); v47 = U(r0); }
	// 259: v_mul_f32_e32 v48, v4, v43
	if (ex) { float r0 = esc_fmul(F(v4), F(v43)); v48 = U(r0); }
	// 260: v_mul_f32_e32 v4, v4, v44
	if (ex) { float r0 = esc_fmul(F(v4), F(v44)); v4 = U(r0); }
	ex = ex && (F(s68) < F(v34)); // 261: v_cmpx_lt_f32_e32 s68, v34
	// 263: v_mac_f32_e64 v34, v34, -v6
	if (ex) { precise float r0 = F(v34) * (-F(v6)); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 264: s_load_dwordx2 vcc, s[56:57], 0xb0
	s106 = ubo(23);
	s107 = ubo(24);
	// 266: v_mad_f32 v11, vcc_hi, v10, -v10
	if (ex) { precise float r0 = F(s107) * F(v10); precise float r1 = r0 + (-F(v10)); v11 = U(r1); }
	// 267: v_mad_f32 v13, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v13 = U(r1); }
	// 268: v_mad_f32 v43, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v43 = U(r1); }
	// 269: v_mad_f32 v42, vcc_lo, v9, -v9
	if (ex) { precise float r0 = F(s106) * F(v9); precise float r1 = r0 + (-F(v9)); v42 = U(r1); }
	// 270: v_mad_f32 v11, v34, v11, v10
	if (ex) { precise float r0 = F(v34) * F(v11); precise float r1 = r0 + F(v10); v11 = U(r1); }
	// 271: v_mad_f32 v13, v34, v13, v7
	if (ex) { precise float r0 = F(v34) * F(v13); precise float r1 = r0 + F(v7); v13 = U(r1); }
	// 272: v_mad_f32 v45, v34, v43, v8
	if (ex) { precise float r0 = F(v34) * F(v43); precise float r1 = r0 + F(v8); v45 = U(r1); }
	// 273: v_mad_f32 v46, v34, v42, v9
	if (ex) { precise float r0 = F(v34) * F(v42); precise float r1 = r0 + F(v9); v46 = U(r1); }
	ex = m12; // 274: s_mov_b64 exec, s[12:13]
	// 275: v_sub_f32_e32 v13, v13, v7
	if (ex) { float r0 = esc_fsub(F(v13), F(v7)); v13 = U(r0); }
	// 276: v_sub_f32_e32 v34, v45, v8
	if (ex) { float r0 = esc_fsub(F(v45), F(v8)); v34 = U(r0); }
	// 277: v_sub_f32_e32 v42, v46, v9
	if (ex) { float r0 = esc_fsub(F(v46), F(v9)); v42 = U(r0); }
	// 278: v_sub_f32_e32 v43, v11, v10
	if (ex) { float r0 = esc_fsub(F(v11), F(v10)); v43 = U(r0); }
	// 279: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 280: v_mad_f32 v44, v32, v13, v7
	if (ex) { precise float r0 = F(v32) * F(v13); precise float r1 = r0 + F(v7); v44 = U(r1); }
	// 281: v_mad_f32 v45, v32, v34, v8
	if (ex) { precise float r0 = F(v32) * F(v34); precise float r1 = r0 + F(v8); v45 = U(r1); }
	// 282: v_mad_f32 v12, v32, v42, v9
	if (ex) { precise float r0 = F(v32) * F(v42); precise float r1 = r0 + F(v9); v12 = U(r1); }
	// 283: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 284: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 285: v_mac_f32_e32 v10, v43, v32
	if (ex) { precise float r0 = F(v43) * F(v32); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 286: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	ex = ex && (F(s68) < F(v35)); // 287: v_cmpx_lt_f32_e32 s68, v35
	// 289: s_load_dword vcc_lo, s[56:57], 0xdc
	s106 = ubo(25);
	// 290: s_load_dwordx4 s[0:3], s[56:57], 0xc0
	s0 = ubo(26);
	s1 = ubo(27);
	s2 = ubo(28);
	// 292: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 293: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 294: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 295: v_mov_b32_e32 v34, s2
	if (ex) { v34 = s2; }
	ex = m12; // 296: s_mov_b64 exec, s[12:13]
	m106 = m12; // 297: s_mov_b64 vcc, s[12:13]
	// 298: v_sub_f32_e32 v13, v13, v44
	if (ex) { float r0 = esc_fsub(F(v13), F(v44)); v13 = U(r0); }
	// 299: v_sub_f32_e32 v32, v32, v45
	if (ex) { float r0 = esc_fsub(F(v32), F(v45)); v32 = U(r0); }
	// 300: v_sub_f32_e32 v34, v34, v12
	if (ex) { float r0 = esc_fsub(F(v34), F(v12)); v34 = U(r0); }
	// 301: v_sub_f32_e32 v11, v11, v10
	if (ex) { float r0 = esc_fsub(F(v11), F(v10)); v11 = U(r0); }
	// 302: v_mad_f32 v46, -v6, v37, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v37); precise float r1 = r0 + F(v6); v46 = U(r1); }
	// 303: v_mac_f32_e32 v44, v13, v37
	if (ex) { precise float r0 = F(v13) * F(v37); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 304: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 305: v_mac_f32_e32 v45, v32, v37
	if (ex) { precise float r0 = F(v32) * F(v37); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 306: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 307: v_mac_f32_e32 v12, v34, v37
	if (ex) { precise float r0 = F(v34) * F(v37); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 308: v_mac_f32_e32 v10, v11, v37
	if (ex) { precise float r0 = F(v11) * F(v37); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 309: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (F(s68) < F(v40)); // 310: v_cmpx_lt_f32_e32 s68, v40
	// 312: s_load_dwordx4 s[0:3], s[56:57], 0x100
	s0 = ubo(29);
	s1 = ubo(30);
	s2 = ubo(31);
	// 314: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 315: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 316: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 317: s_mov_b64 exec, vcc
	// 318: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(32);
	// 319: v_sub_f32_e32 v13, v13, v44
	if (ex) { float r0 = esc_fsub(F(v13), F(v44)); v13 = U(r0); }
	// 320: v_sub_f32_e32 v32, v32, v45
	if (ex) { float r0 = esc_fsub(F(v32), F(v45)); v32 = U(r0); }
	// 321: v_sub_f32_e32 v37, v11, v12
	if (ex) { float r0 = esc_fsub(F(v11), F(v12)); v37 = U(r0); }
	// 322: v_sub_f32_e32 v11, 0x3f4ccccd, v10
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v10)); v11 = U(r0); }
	m106 = ex && (F(s69) > F(s68)); // 323: v_cmp_gt_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 324: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 325: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 326: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 327: v_mad_f32 v40, v38, v11, v10
	if (ex) { precise float r0 = F(v38) * F(v11); precise float r1 = r0 + F(v10); v40 = U(r1); }
	// 328: v_mac_f32_e32 v44, v13, v38
	if (ex) { precise float r0 = F(v13) * F(v38); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 329: v_mac_f32_e32 v45, v32, v38
	if (ex) { precise float r0 = F(v32) * F(v38); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 330: v_mac_f32_e32 v12, v37, v38
	if (ex) { precise float r0 = F(v37) * F(v38); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 331: v_mac_f32_e64 v46, v38, -v46
	if (ex) { precise float r0 = F(v38) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 332: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(33);
	bool c332 = m106; // 333: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c332) {
		// 334: s_load_dwordx2 vcc, s[56:57], 0x148
		s106 = ubo(34);
		s107 = ubo(35);
		// 336: s_load_dword s18, s[56:57], 0x140
		s18 = ubo(36);
		// 338: v_mad_f32 v9, s17, vcc_lo, v14
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v14); v9 = U(r1); }
		// 339: v_mad_f32 v10, s17, vcc_hi, v15
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v15); v10 = U(r1); }
		// 340: image_sample v[6:8], v[14:15], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v14), F(v15))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 341: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 342: image_sample v9, v[9:10], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 344: v_mul_f32_e32 v10, v11, v6
		if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v10 = U(r0); }
		// 346: v_mul_f32_e32 v6, v11, v9
		if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v6 = U(r0); }
		// 347: v_mul_f32_e32 v9, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
		// 348: v_mul_f32_e32 v7, v6, v7
		if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v7 = U(r0); }
		// 349: v_mul_f32_e32 v6, v6, v8
		if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v6 = U(r0); }
	}
	// 350: v_mul_f32_e32 v42, v9, v31
	if (ex) { float r0 = esc_fmul(F(v9), F(v31)); v42 = U(r0); }
	// 351: v_mul_f32_e32 v32, v7, v31
	if (ex) { float r0 = esc_fmul(F(v7), F(v31)); v32 = U(r0); }
	// 352: v_mul_f32_e32 v43, v6, v31
	if (ex) { float r0 = esc_fmul(F(v6), F(v31)); v43 = U(r0); }
	// 353: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 354: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 355: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 356: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	m4 = ex; // 357: s_mov_b64 s[4:5], exec
	ex = ex && (F(s68) < F(v36)); // 358: v_cmpx_lt_f32_e32 s68, v36
	// 360: s_load_dword vcc_lo, s[56:57], 0x17c
	s106 = ubo(37);
	// 361: s_load_dwordx4 s[0:3], s[56:57], 0x160
	s0 = ubo(38);
	s1 = ubo(39);
	s2 = ubo(40);
	// 363: v_mov_b32_e32 v6, vcc_lo
	if (ex) { v6 = s106; }
	// 364: v_mov_b32_e32 v8, s0
	if (ex) { v8 = s0; }
	// 365: v_mov_b32_e32 v9, s1
	if (ex) { v9 = s1; }
	// 366: v_mov_b32_e32 v7, s2
	if (ex) { v7 = s2; }
	ex = m4; // 367: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 368: s_mov_b32 s14, 1.0
	// 369: v_mac_f32_e64 v47, v33, -v47
	if (ex) { precise float r0 = F(v33) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 370: v_add_f32_e32 v39, v33, v4
	if (ex) { float r0 = esc_fadd(F(v33), F(v4)); v39 = U(r0); }
	// 371: v_mac_f32_e64 v48, v33, -v48
	if (ex) { precise float r0 = F(v33) * (-F(v48)); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 372: v_sub_f32_e32 v8, v8, v44
	if (ex) { float r0 = esc_fsub(F(v8), F(v44)); v8 = U(r0); }
	// 373: v_sub_f32_e32 v10, v9, v45
	if (ex) { float r0 = esc_fsub(F(v9), F(v45)); v10 = U(r0); }
	// 374: v_mul_f32_e32 v11, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v11 = U(r0); }
	// 375: v_mac_f32_e64 v39, v33, -v4
	if (ex) { precise float r0 = F(v33) * (-F(v4)); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 376: v_sub_f32_e32 v4, v7, v12
	if (ex) { float r0 = esc_fsub(F(v7), F(v12)); v4 = U(r0); }
	// 377: v_sub_f32_e32 v6, v6, v40
	if (ex) { float r0 = esc_fsub(F(v6), F(v40)); v6 = U(r0); }
	m106 = ex && (F(s68) < F(v30)); // 378: v_cmp_lt_f32_e32 vcc, s68, v30
	// 379: v_mac_f32_e32 v11, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 380: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 381: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 382: v_mac_f32_e32 v44, v8, v33
	if (ex) { precise float r0 = F(v8) * F(v33); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 383: v_mac_f32_e32 v45, v10, v33
	if (ex) { precise float r0 = F(v10) * F(v33); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 384: v_mac_f32_e32 v11, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 385: v_mac_f32_e32 v12, v4, v33
	if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 386: v_mac_f32_e32 v40, v6, v33
	if (ex) { precise float r0 = F(v6) * F(v33); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 387: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 388: v_mac_f32_e64 v46, v33, -v46
	if (ex) { precise float r0 = F(v33) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 389: v_rsq_f32_e32 v37, v11
	if (ex) { v37 = U(inversesqrt(flush(F(v11)))); }
	// 390: v_mac_f32_e64 v41, v33, -v41
	if (ex) { precise float r0 = F(v33) * (-F(v41)); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 391: v_mul_f32_e32 v34, v37, v47
	if (ex) { float r0 = esc_fmul(F(v37), F(v47)); v34 = U(r0); }
	// 392: v_mul_f32_e32 v33, v37, v48
	if (ex) { float r0 = esc_fmul(F(v37), F(v48)); v33 = U(r0); }
	// 393: v_mul_f32_e32 v31, v37, v39
	if (ex) { float r0 = esc_fmul(F(v37), F(v39)); v31 = U(r0); }
	bool c393 = subgroupAny(m106); // 394: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c393) {
		// 395: v_fma_mix_f32 v36, 1.0, v26, -v22 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v22))); v36 = U(r0); }
		// 396: s_load_dwordx2 vcc, s[56:57], 0x1f0
		s106 = ubo(41);
		s107 = ubo(42);
		if (ex) v35 = imov(1, 1, 2); // 398: v_interp_mov_f32_e32 v35, p0, attr1.y
		// 400: v_mad_f32 v6, s17, vcc_lo, v14
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v14); v6 = U(r1); }
		// 401: v_mad_f32 v7, s17, vcc_hi, v15
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v15); v7 = U(r1); }
		if (ex) v14 = imov(1, 1, 1); // 402: v_interp_mov_f32_e32 v14, p20, attr1.y
		if (ex) v15 = imov(1, 1, 0); // 403: v_interp_mov_f32_e32 v15, p10, attr1.y
		// 404: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(43);
		// 405: s_load_dwordx2 s[10:11], s[56:57], 0x1d0
		s10 = ubo(44);
		s11 = ubo(45);
		// 406: image_sample v[6:7], v[6:7], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 407: v_fma_mix_f32 v26, 1.0, v14, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v35 >> 16u)))); v26 = U(r0); }
		// 408: v_fma_mix_f32 v38, 1.0, v15, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v35 >> 16u)))); v38 = U(r0); }
		// 409: v_fma_mix_f32 v37, 1.0, v15, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v35))); v37 = U(r0); }
		// 410: v_fma_mix_f32 v15, 1.0, v14, -v35 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v35))); v15 = U(r0); }
		// 411: v_fma_mix_f32 v14, v0, v36, v22 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v22)); v14 = U(r0); }
		// 412: v_fma_mix_f32 v22, 1.0, v23, -v22 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v22))); v22 = U(r0); }
		// 413: v_fma_mix_f32 v13, v0, v38, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v35 >> 16u))); v13 = U(r0); }
		// 414: v_fma_mix_f32 v11, v0, v37, v35 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v35)); v11 = U(r0); }
		// 415: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(46);
		s9 = ubo(47);
		// 417: v_mul_f32_e32 v37, s10, v31
		if (ex) { float r0 = esc_fmul(F(s10), F(v31)); v37 = U(r0); }
		// 418: v_mac_f32_e32 v14, v22, v1
		if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 419: v_mac_f32_e32 v13, v26, v1
		if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 420: v_mac_f32_e32 v11, v15, v1
		if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 421: s_load_dwordx2 s[12:13], s[56:57], 0x1c0
		s12 = ubo(48);
		s13 = ubo(49);
		// 422: s_load_dword vcc_lo, s[56:57], 0x1c8
		s106 = ubo(50);
		// 423: v_add_f32_e32 v23, vcc_hi, v14
		if (ex) { float r0 = esc_fadd(F(s107), F(v14)); v23 = U(r0); }
		// 424: v_add_f32_e32 v22, s9, v13
		if (ex) { float r0 = esc_fadd(F(s9), F(v13)); v22 = U(r0); }
		// 425: v_add_f32_e32 v15, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v15 = U(r0); }
		// 427: v_sub_f32_sdwa v14, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v14 = U(r0); }
		// 428: s_load_dwordx4 s[20:23], s[56:57], 0x1b0
		s20 = ubo(51);
		s21 = ubo(52);
		s22 = ubo(53);
		// 429: v_sub_f32_e32 v38, vcc_hi, v23
		if (ex) { float r0 = esc_fsub(F(s107), F(v23)); v38 = U(r0); }
		// 430: v_sub_f32_e32 v35, s9, v22
		if (ex) { float r0 = esc_fsub(F(s9), F(v22)); v35 = U(r0); }
		// 431: v_sub_f32_e32 v26, s8, v15
		if (ex) { float r0 = esc_fsub(F(s8), F(v15)); v26 = U(r0); }
		// 432: v_rcp_f32_e32 v23, v14
		if (ex) { v23 = U((1.0 / flush(F(v14)))); }
		// 434: v_mul_f32_sdwa v22, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v22 = U(r0); }
		// 435: v_mul_f32_sdwa v15, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v15 = U(r0); }
		// 436: v_mul_f32_sdwa v14, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v14 = U(r0); }
		// 437: v_mul_f32_e32 v36, v26, v26
		if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v36 = U(r0); }
		// 438: s_load_dword s14, s[56:57], 0x1e0
		s14 = ubo(54);
		// 439: v_mac_f32_e32 v36, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 440: v_mac_f32_e32 v36, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 441: v_rsq_f32_e32 v39, v36
		if (ex) { v39 = U(inversesqrt(flush(F(v36)))); }
		// 442: v_mul_f32_e32 v36, v39, v26
		if (ex) { float r0 = esc_fmul(F(v39), F(v26)); v36 = U(r0); }
		// 443: v_mul_f32_e32 v26, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v26 = U(r0); }
		// 444: v_mul_f32_e32 v35, v39, v38
		if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v35 = U(r0); }
		// 446: v_mad_f32 v38, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 447: v_mad_f32 v7, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
		// 448: v_mul_f32_e32 v6, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v6 = U(r0); }
		// 449: v_mac_f32_e32 v6, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 450: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 451: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 452: v_sqrt_f32_e32 v6, v6
		if (ex) { v6 = U(sqrt(flush(F(v6)))); }
		// 453: v_mul_f32_e32 v11, v6, v34
		if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v11 = U(r0); }
		// 454: v_mul_f32_e32 v13, v6, v33
		if (ex) { float r0 = esc_fmul(F(v6), F(v33)); v13 = U(r0); }
		// 455: v_madak_f32 v6, v6, v31, 0x358637bd
		if (ex) { precise float r0 = F(v6) * F(v31); precise float r1 = r0 + F(0x358637bdu); v6 = U(r1); }
		// 456: v_mac_f32_e32 v11, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 457: v_mac_f32_e32 v13, v7, v37
		if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 458: v_mul_f32_e32 v37, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v37 = U(r0); }
		// 459: v_mac_f32_e32 v37, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 460: v_mac_f32_e32 v37, v6, v6
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 461: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 462: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 463: v_mad_f32 v6, v6, v37, -1.0
		if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 464: v_mul_f32_e32 v37, v39, v11
		if (ex) { float r0 = esc_fmul(F(v39), F(v11)); v37 = U(r0); }
		// 465: v_mul_f32_e32 v7, v39, v13
		if (ex) { float r0 = esc_fmul(F(v39), F(v13)); v7 = U(r0); }
		// 466: v_mad_f32 v6, s11, v6, 1.0
		if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(0x3f800000u); v6 = U(r1); }
		// 467: v_mul_f32_e32 v39, v25, v37
		if (ex) { float r0 = esc_fmul(F(v25), F(v37)); v39 = U(r0); }
		// 468: v_mul_f32_e32 v38, v24, v37
		if (ex) { float r0 = esc_fmul(F(v24), F(v37)); v38 = U(r0); }
		// 469: v_mul_f32_e32 v11, v21, v37
		if (ex) { float r0 = esc_fmul(F(v21), F(v37)); v11 = U(r0); }
		// 470: v_mad_f32 v13, v27, v7, v39
		if (ex) { precise float r0 = F(v27) * F(v7); precise float r1 = r0 + F(v39); v13 = U(r1); }
		// 471: v_mad_f32 v39, v29, v7, v38
		if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v38); v39 = U(r1); }
		// 472: v_mac_f32_e32 v11, v7, v28
		if (ex) { precise float r0 = F(v7) * F(v28); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 473: v_mac_f32_e32 v13, v6, v17
		if (ex) { precise float r0 = F(v6) * F(v17); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 474: v_mac_f32_e32 v39, v6, v16
		if (ex) { precise float r0 = F(v6) * F(v16); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 475: v_mac_f32_e32 v11, v6, v18
		if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 476: v_mul_f32_e32 v6, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v6 = U(r0); }
		// 477: v_mul_f32_e32 v7, v13, v36
		if (ex) { float r0 = esc_fmul(F(v13), F(v36)); v7 = U(r0); }
		// 478: v_mac_f32_e32 v6, v39, v39
		if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 479: v_mac_f32_e32 v7, v26, v39
		if (ex) { precise float r0 = F(v26) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 480: v_mad_f32 v26, v11, v11, v6
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v6); v26 = U(r1); }
		// 481: v_mad_f32 v6, v11, v35, v7
		if (ex) { precise float r0 = F(v11) * F(v35); precise float r1 = r0 + F(v7); v6 = U(r1); }
		// 482: v_rsq_f32_e32 v7, v26
		if (ex) { v7 = U(inversesqrt(flush(F(v26)))); }
		// 483: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 484: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 485: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 486: v_mul_f32_e32 v6, s12, v6
		if (ex) { float r0 = esc_fmul(F(s12), F(v6)); v6 = U(r0); }
		// 487: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 488: v_add_f32_sdwa v6, -s13, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v6))); v6 = U(r0); }
		// 489: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 490: v_mul_f32_sdwa v7, v23, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v23), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 491: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 492: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 493: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 494: v_mul_f32_e32 v7, v22, v6
		if (ex) { float r0 = esc_fmul(F(v22), F(v6)); v7 = U(r0); }
		// 495: v_mul_f32_e32 v35, v15, v6
		if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v35 = U(r0); }
		// 496: v_mul_f32_e32 v6, v14, v6
		if (ex) { float r0 = esc_fmul(F(v14), F(v6)); v6 = U(r0); }
	}
	// 497: v_mul_f32_e32 v15, v25, v34
	if (ex) { float r0 = esc_fmul(F(v25), F(v34)); v15 = U(r0); }
	// 498: v_mul_f32_e32 v24, v24, v34
	if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v24 = U(r0); }
	// 499: v_mul_f32_e32 v21, v21, v34
	if (ex) { float r0 = esc_fmul(F(v21), F(v34)); v21 = U(r0); }
	// 500: v_interp_p1_f32_e32 v23, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 501: v_interp_p1_f32_e32 v14, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 502: v_mad_f32 v22, v27, v33, v15
	if (ex) { precise float r0 = F(v27) * F(v33); precise float r1 = r0 + F(v15); v22 = U(r1); }
	// 503: v_mac_f32_e32 v24, v33, v29
	if (ex) { precise float r0 = F(v33) * F(v29); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 504: v_mac_f32_e32 v21, v33, v28
	if (ex) { precise float r0 = F(v33) * F(v28); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v23 = iattr(0, 2); // 505: v_interp_p2_f32_e32 v23, v1, attr0.z
	// 506: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 507: v_mac_f32_e32 v22, v31, v17
	if (ex) { precise float r0 = F(v31) * F(v17); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 508: v_mad_f32 v15, v16, v31, v24
	if (ex) { precise float r0 = F(v16) * F(v31); precise float r1 = r0 + F(v24); v15 = U(r1); }
	// 509: v_mac_f32_e32 v21, v31, v18
	if (ex) { precise float r0 = F(v31) * F(v18); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 510: v_rcp_f32_e32 v23, v23
	if (ex) { v23 = U((1.0 / flush(F(v23)))); }
	if (ex) v14 = iattr(0, 1); // 511: v_interp_p2_f32_e32 v14, v1, attr0.y
	// 512: v_mul_f32_e32 v25, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v25 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 513: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 515: v_mad_f32 v1, v53, s14, -v53
	if (ex) { precise float r0 = F(v53) * F(s14); precise float r1 = r0 + (-F(v53)); v1 = U(r1); }
	// 516: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(55);
	// 517: v_mul_f32_e32 v24, v23, v14
	if (ex) { float r0 = esc_fmul(F(v23), F(v14)); v24 = U(r0); }
	// 518: v_mac_f32_e32 v25, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 519: v_mul_f32_e32 v0, v23, v0
	if (ex) { float r0 = esc_fmul(F(v23), F(v0)); v0 = U(r0); }
	// 520: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(56);
	s1 = ubo(57);
	// 521: v_mad_f32 v14, v19, v1, v53
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v53); v14 = U(r1); }
	// 522: v_mad_f32 v1, -0.5, v24, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 523: v_mac_f32_e32 v25, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 524: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 525: v_mac_f32_e32 v42, v19, v7
	if (ex) { precise float r0 = F(v19) * F(v7); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 526: v_mac_f32_e32 v32, v19, v35
	if (ex) { precise float r0 = F(v19) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 528: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 529: v_rsq_f32_e32 v7, v25
	if (ex) { v7 = U(inversesqrt(flush(F(v25)))); }
	// 530: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 531: v_mac_f32_e32 v43, v19, v6
	if (ex) { precise float r0 = F(v19) * F(v6); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 532: v_mul_f32_sdwa v6, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m2 = ex; // 533: s_mov_b64 s[2:3], exec
	// 534: v_mul_f32_e32 v13, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v13 = U(r0); }
	// 535: v_mul_f32_e32 v19, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v19 = U(r0); }
	// 536: v_mul_f32_e32 v11, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v11 = U(r0); }
	// 537: v_mad_f32 v2, |v7|, |v15|, |v13|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v15)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 538: v_mac_f32_e64 v2, |v21|, |v7|
	if (ex) { precise float r0 = abs(F(v21)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 539: v_rcp_f32_e32 v7, v2
	if (ex) { v7 = U((1.0 / flush(F(v2)))); }
	// 540: v_mul_f32_e32 v15, v7, v19
	if (ex) { float r0 = esc_fmul(F(v7), F(v19)); v15 = U(r0); }
	// 541: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 542: v_mul_f32_e32 v11, v7, v11
	if (ex) { float r0 = esc_fmul(F(v7), F(v11)); v11 = U(r0); }
	// 543: v_mov_b32_e32 v7, v13
	if (ex) { v7 = v13; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 544: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 546: v_cmp_le_f32_e32 vcc, 0, v13
	// 547: v_add_f32_sdwa v7, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v7 = U(r0); }
	// 548: v_add_f32_sdwa v13, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v13 = U(r0); }
	// 549: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 550: v_cmp_le_f32_e32 vcc, 0, v11
	// 551: v_cndmask_b32_sdwa v11, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v13))) : v13); }
	ex = m2; // 552: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 553: s_bfm_b32 vcc_lo, 4, 20
	// 554: v_max_f32_sdwa v13, 0, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v20)), 0.0, 1.0); v13 = U(cl); }
	// 555: v_fma_f32 v19, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 556: v_max_f32_sdwa v15, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v15 = U(cl); }
	// 557: v_log_f32_sdwa v12, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v12))))); }
	// 558: v_log_f32_sdwa v11, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v45))))); }
	// 559: v_mad_f32 v10, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 560: v_mad_f32 v20, 0x457ff000, v19, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 561: v_mad_f32 v13, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 562: v_mul_f32_e32 v15, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v15 = U(r0); }
	// 563: v_add_f32_sdwa v12, |v17|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v17)), abs(F(v16))); v12 = U(r0); }
	// 564: v_cvt_u32_f32_e32 v19, v10
	if (ex) { v19 = cvt_u32(F(v10)); }
	// 565: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 566: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 567: v_cvt_u32_f32_e32 v13, v20
	if (ex) { v13 = cvt_u32(F(v20)); }
	// 568: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 569: v_lshl_or_b32 v21, v19, 4, 1
	if (ex) { v21 = ((v19 << (0x00000004u & 31u)) | 0x00000001u); }
	// 570: v_mul_f32_e32 v20, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v20 = U(r0); }
	// 571: v_mul_f32_e32 v14, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v14 = U(r0); }
	// 572: v_log_f32_sdwa v9, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v44))))); }
	// 573: v_add_f32_sdwa v19, v12, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v18))); v19 = U(r0); }
	// 574: v_and_b32_e32 v21, 0xfffff0ff, v21
	if (ex) { v21 = (0xfffff0ffu & v21); }
	// 575: v_and_b32_e32 v11, 0xfff, v13
	if (ex) { v11 = (0x00000fffu & v13); }
	// 576: v_mad_f32 v12, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 577: v_mul_f32_e32 v7, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v7 = U(r0); }
	// 578: v_cvt_pk_u8_f32 v13, v20, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v20), 0x00000003u, 0x00000000u); }
	// 579: v_lshl_or_b32 v15, v10, 8, v21
	if (ex) { v15 = ((v10 << (0x00000008u & 31u)) | v21); }
	// 580: v_exp_f32_e32 v10, v14
	if (ex) { v10 = U(exp2(flush(F(v14)))); }
	// 581: v_mul_f32_e32 v14, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v14 = U(r0); }
	// 582: v_rcp_f32_e32 v9, v19
	if (ex) { v9 = U((1.0 / flush(F(v19)))); }
	// 583: v_max_f32_sdwa v8, 0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v41)), 0.0, 1.0); v8 = U(cl); }
	// 584: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 585: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 586: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 587: v_max_f32_sdwa v4, 0, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v40)), 0.0, 1.0); v4 = U(cl); }
	// 588: v_cvt_pk_u8_f32 v7, v7, 2, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v13); }
	// 589: v_mul_f32_e32 v13, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v13 = U(r0); }
	// 590: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 591: v_mul_f32_e32 v10, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v10 = U(r0); }
	// 592: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 593: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 594: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 595: v_mul_f32_e32 v18, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v18 = U(r0); }
	// 596: v_cvt_pk_u8_f32 v13, v13, 1, v7
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v7); }
	// 597: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 598: v_mul_f32_e32 v12, v9, v17
	if (ex) { float r0 = esc_fmul(F(v9), F(v17)); v12 = U(r0); }
	// 599: v_cvt_pk_u8_f32 v4, v8, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v8), 0x00000003u, v15); }
	// 600: v_cvt_pk_u8_f32 v7, v18, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v18), 0x00000003u, v11); }
	// 601: v_mul_f32_e32 v9, v16, v9
	if (ex) { float r0 = esc_fmul(F(v16), F(v9)); v9 = U(r0); }
	// 602: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 603: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 604: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 606: v_cmp_le_f32_e32 vcc, 0, v12
	// 607: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 608: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 609: v_cmp_le_f32_e32 vcc, 0, v9
	// 610: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 611: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 612: s_mov_b64 exec, s[2:3]
	// 613: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 614: v_mul_f32_e32 v5, 0x3a83126f, v32
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v32)); v5 = U(r0); }
	// 615: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 616: v_mul_f32_e32 v3, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v3 = U(r0); }
	// 617: v_max_f32_sdwa v11, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v11 = U(cl); }
	// 618: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 619: v_mul_f32_e32 v6, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v6 = U(r0); }
	// 620: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 621: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 622: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 623: v_cvt_pkrtz_f16_f32_e32 v1, v6, v5
	if (ex) { v1 = pkrtz(F(v6), F(v5)); }
	// 624: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 625: v_cvt_u32_f32_e32 v6, v2
	if (ex) { v6 = cvt_u32(F(v2)); }
	// 626: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 627: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 628: v_lshlrev_b32_sdwa v3, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 629: v_and_or_b32 v3, 0xff, v6, v3
	if (ex) { v3 = ((0x000000ffu & v6) | v3); }
	// 630: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 631: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 632: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 633: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 634: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 635: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 636: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 637: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 638: exp mrt5 v1, v1, v2, v2 done compr
}
