// GENERADO por tools/rn/escena/gen.py desde e6e4a35883df6036 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s70 = 0x3d4ccccdu; // 4: s_mov_b32 s70, 0x3d4ccccd
	// 6: s_load_dword s68, s[54:55], 0x38
	s68 = ubo(0);
	// 7: s_load_dword s69, s[54:55], 0x160
	s69 = ubo(1);
	// 8: s_load_dwordx2 s[60:61], s[54:55], 0x1d0
	s60 = ubo(2);
	s61 = ubo(3);
	// 9: s_load_dwordx2 s[64:65], s[54:55], 0xf8
	s64 = ubo(4);
	s65 = ubo(5);
	// 13: s_load_dwordx2 s[62:63], s[54:55], 0x98
	s62 = ubo(6);
	s63 = ubo(7);
	// 14: s_load_dwordx2 s[66:67], s[54:55], 0x134
	s66 = ubo(8);
	s67 = ubo(9);
	// 17: s_load_dwordx4 s[48:51], s[54:55], 0x50
	s48 = ubo(10);
	s49 = ubo(11);
	s50 = ubo(12);
	m52 = ex; // 18: s_mov_b64 s[52:53], exec
	ex = esc_exec_vivo(); // 19: s_wqm_b64 exec, exec
	if (ex) v14 = imov(3, 0, 2); // 22: v_interp_mov_f32_e32 v14, p0, attr3.x
	if (ex) v7 = imov(3, 0, 1); // 23: v_interp_mov_f32_e32 v7, p20, attr3.x
	if (ex) v10 = imov(3, 1, 2); // 24: v_interp_mov_f32_e32 v10, p0, attr3.y
	if (ex) v6 = imov(3, 1, 0); // 25: v_interp_mov_f32_e32 v6, p10, attr3.y
	m106 = ex && (0x00000000u != v4); // 26: v_cmp_ne_u32_e32 vcc, 0, v4
	if (ex) v5 = imov(3, 1, 1); // 27: v_interp_mov_f32_e32 v5, p20, attr3.y
	// 28: v_fma_mix_f32 v12, 1.0, v7, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v14 >> 16u)))); v12 = U(r0); }
	if (ex) v8 = imov(3, 0, 0); // 29: v_interp_mov_f32_e32 v8, p10, attr3.x
	// 30: v_fma_mix_f32 v11, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v11 = U(r0); }
	if (ex) v4 = imov(2, 1, 2); // 31: v_interp_mov_f32_e32 v4, p0, attr2.y
	// 32: v_fma_mix_f32 v13, 1.0, v7, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v14))); v13 = U(r0); }
	// 33: v_rcp_f32_e32 v27, s63
	if (ex) { v27 = U((1.0 / flush(F(s63)))); }
	// 34: v_fma_mix_f32 v18, 1.0, v8, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v14 >> 16u)))); v18 = U(r0); }
	// 35: v_fma_mix_f32 v19, 1.0, v8, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v14))); v19 = U(r0); }
	if (ex) v17 = imov(1, 2, 2); // 36: v_interp_mov_f32_e32 v17, p0, attr1.z
	if (ex) v15 = imov(1, 2, 0); // 37: v_interp_mov_f32_e32 v15, p10, attr1.z
	// 38: v_max_f32_sdwa v7, s70, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = U(fmax_e(F(s70), F(s66))); }
	if (ex) v16 = imov(1, 2, 1); // 39: v_interp_mov_f32_e32 v16, p20, attr1.z
	if (ex) v8 = imov(3, 2, 0); // 40: v_interp_mov_f32_e32 v8, p10, attr3.z
	// 41: v_fma_mix_f32 v9, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 42: v_fma_mix_f32 v6, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v6 = U(r0); }
	// 43: v_fma_mix_f32 v5, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v5 = U(r0); }
	// 44: v_fma_mix_f32 v20, 1.0, v15, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v17))); v20 = U(r0); }
	// 45: v_fma_mix_f32 v21, 1.0, v15, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v17 >> 16u)))); v21 = U(r0); }
	// 46: v_fma_mix_f32 v15, 1.0, v16, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v17))); v15 = U(r0); }
	// 47: v_fma_mix_f32 v16, 1.0, v16, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v17 >> 16u)))); v16 = U(r0); }
	if (ex) v25 = imov(3, 3, 2); // 48: v_interp_mov_f32_e32 v25, p0, attr3.w
	// 49: v_fma_mix_f32 v23, v0, v9, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v10 >> 16u))); v23 = U(r0); }
	// 50: v_rcp_f32_e32 v9, v7
	if (ex) { v9 = U((1.0 / flush(F(v7)))); }
	if (ex) v7 = imov(3, 2, 1); // 51: v_interp_mov_f32_e32 v7, p20, attr3.z
	// 53: s_load_dword s71, s[56:57], 0x2d8
	s71 = ubo(13);
	// 54: v_mac_f32_e32 v23, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 55: v_fma_mix_f32 v5, v0, v18, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v14 >> 16u))); v5 = U(r0); }
	// 56: v_fma_mix_f32 v14, v0, v19, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v14)); v14 = U(r0); }
	// 57: v_fma_mix_f32 v19, v0, v20, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v17)); v19 = U(r0); }
	// 58: v_fma_mix_f32 v20, v0, v21, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v17 >> 16u))); v20 = U(r0); }
	// 59: v_cndmask_b32_sdwa v17, -v23, v23, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? v23 : U((-F(v23)))); }
	// 60: v_mac_f32_e32 v5, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 61: v_fma_mix_f32 v12, v0, v11, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v10)); v12 = U(r0); }
	// 62: v_sub_nc_u32_e32 v11, 0, v4
	if (ex) { v11 = (0x00000000u - v4); }
	if (ex) v10 = imov(1, 3, 2); // 63: v_interp_mov_f32_e32 v10, p0, attr1.w
	// 64: v_mac_f32_e32 v14, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 65: v_max_f32_sdwa v13, s70, s64 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = U(fmax_e(F(s70), F(s64))); }
	// 66: v_mac_f32_e32 v12, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 67: v_cndmask_b32_e32 v11, v11, v4, vcc
	if (ex) { v11 = (m106 ? v4 : v11); }
	if (ex) v4 = imov(1, 3, 1); // 68: v_interp_mov_f32_e32 v4, p20, attr1.w
	// 69: v_mac_f32_e32 v19, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 70: v_rcp_f32_e32 v30, v13
	if (ex) { v30 = U((1.0 / flush(F(v13)))); }
	// 71: v_mac_f32_e32 v20, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 72: v_cndmask_b32_sdwa v16, -v5, v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v5 : U((-F(v5)))); }
	// 73: v_fma_mix_f32 v13, 1.0, v4, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v10 >> 16u)))); v13 = U(r0); }
	// 74: v_fma_mix_f32 v4, 1.0, v4, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v10))); v4 = U(r0); }
	// 75: v_cndmask_b32_sdwa v15, -v12, v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? v12 : U((-F(v12)))); }
	m106 = ex && !(F(s69) <= F(s68)); // 76: v_cmp_nle_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	if (ex) v12 = imov(1, 3, 0); // 77: v_interp_mov_f32_e32 v12, p10, attr1.w
	// 78: v_cvt_f32_i32_e32 v6, v11
	if (ex) { v6 = U(float(int(v11))); }
	// 79: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 80: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 81: v_cndmask_b32_sdwa v23, 0, s69, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? s69 : 0x00000000u); }
	// 82: s_load_dword vcc_lo, s[54:55], 0x1bc
	s106 = ubo(14);
	// 83: v_fma_mix_f32 v11, 1.0, v12, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	// 85: v_rcp_f32_e32 v18, vcc_lo
	if (ex) { v18 = U((1.0 / flush(F(s106)))); }
	// 86: v_fma_mix_f32 v5, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v5 = U(r0); }
	// 87: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 88: v_fma_mix_f32 v11, v0, v11, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v10 >> 16u))); v11 = U(r0); }
	// 89: v_mul_f32_sdwa v18, s60, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s60), F(v18)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 90: v_fma_mix_f32 v22, v0, v5, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v10)); v22 = U(r0); }
	if (ex) v5 = imov(3, 3, 1); // 91: v_interp_mov_f32_e32 v5, p20, attr3.w
	// 92: v_mad_f32 v13, v1, v13, v11
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v11); v13 = U(r1); }
	// 93: v_mul_f32_e32 v26, s61, v18
	if (ex) { float r0 = esc_fmul(F(s61), F(v18)); v26 = U(r0); }
	if (ex) v18 = imov(3, 3, 0); // 94: v_interp_mov_f32_e32 v18, p10, attr3.w
	// 95: v_fma_mix_f32 v21, 1.0, v5, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v25))); v21 = U(r0); }
	// 96: v_fma_mix_f32 v28, 1.0, v5, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v25 >> 16u)))); v28 = U(r0); }
	// 97: image_sample v[10:12], v[13:14], s[12:19], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	m106 = ex && !(F(v26) <= F(s68)); // 98: v_cmp_nle_f32_sdwa vcc, v26, s68 src0_sel:DWORD src1_sel:DWORD
	// 99: v_fma_mix_f32 v29, 1.0, v18, -v25 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v25 >> 16u)))); v29 = U(r0); }
	// 100: v_fma_mix_f32 v24, 1.0, v18, -v25 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v25))); v24 = U(r0); }
	// 101: v_mac_f32_e32 v22, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 102: image_sample v[4:5], v[13:14], s[4:11], s[44:47] dmask:0x6 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[1]); v5 = U(r[2]); } }
	// 103: v_cndmask_b32_e32 v18, 0, v26, vcc
	if (ex) { v18 = (m106 ? v26 : 0x00000000u); }
	// 104: s_load_dword vcc_hi, s[54:55], 0xa0
	s107 = ubo(15);
	// 105: s_load_dword vcc_lo, s[54:55], 0xb8
	s106 = ubo(16);
	// 106: v_fma_mix_f32 v24, v0, v24, v25 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v25)); v24 = U(r0); }
	// 108: v_rcp_f32_e32 v31, vcc_hi
	if (ex) { v31 = U((1.0 / flush(F(s107)))); }
	// 109: v_mul_f32_sdwa v27, vcc_lo, v27 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v27)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 110: s_load_dwordx2 vcc, s[54:55], 0xb0
	s106 = ubo(17);
	s107 = ubo(18);
	// 111: v_fma_mix_f32 v25, v0, v29, v25 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v25 >> 16u))); v25 = U(r0); }
	// 113: v_mul_f32_e32 v34, vcc_hi, v14
	if (ex) { float r0 = esc_fmul(F(s107), F(v14)); v34 = U(r0); }
	// 114: v_mul_f32_e32 v33, vcc_lo, v13
	if (ex) { float r0 = esc_fmul(F(s106), F(v13)); v33 = U(r0); }
	// 115: v_mad_f32 v21, v1, v21, v24
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v24); v21 = U(r1); }
	// 116: v_add_f32_e32 v22, s71, v22
	if (ex) { float r0 = esc_fadd(F(s71), F(v22)); v22 = U(r0); }
	// 117: image_sample v32, v[33:34], s[36:43], s[44:47] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v33), F(v34))); if (ex) { v32 = U(r[0]); } }
	if (ex) v34 = imov(3, 2, 2); // 118: v_interp_mov_f32_e32 v34, p0, attr3.z
	// 119: v_mul_f32_e32 v24, v15, v21
	if (ex) { float r0 = esc_fmul(F(v15), F(v21)); v24 = U(r0); }
	// 120: v_fma_mix_f32 v39, 1.0, v8, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v34 >> 16u)))); v39 = U(r0); }
	// 121: v_fma_mix_f32 v40, 1.0, v7, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v34 >> 16u)))); v40 = U(r0); }
	// 122: v_fma_mix_f32 v8, 1.0, v8, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v34))); v8 = U(r0); }
	// 123: v_fma_mix_f32 v41, 1.0, v7, -v34 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v34))); v41 = U(r0); }
	// 124: v_fma_mix_f32 v7, v0, v39, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v34 >> 16u))); v7 = U(r0); }
	// 125: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 126: v_fma_mix_f32 v8, v0, v8, v34 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v34)); v8 = U(r0); }
	// 128: v_mul_f32_e32 v33, s49, v11
	if (ex) { float r0 = esc_fmul(F(s49), F(v11)); v33 = U(r0); }
	// 129: v_mul_f32_e32 v37, s50, v12
	if (ex) { float r0 = esc_fmul(F(s50), F(v12)); v37 = U(r0); }
	// 130: v_mad_f32 v12, v1, v28, v25
	if (ex) { precise float r0 = F(v1) * F(v28); precise float r1 = r0 + F(v25); v12 = U(r1); }
	// 132: v_mad_f32 v5, 2.0, s65, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s65); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 133: v_mad_f32 v4, 2.0, s67, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s67); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 134: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 135: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 137: v_subrev_f32_e32 v32, s62, v32
	if (ex) { float r0 = esc_fsub(F(v32), F(s62)); v32 = U(r0); }
	// 138: v_mul_f32_sdwa v31, v31, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v31), F(v32)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 139: v_mul_f32_e32 v38, v27, v31
	if (ex) { float r0 = esc_fmul(F(v27), F(v31)); v38 = U(r0); }
	m106 = ex && !(F(v38) <= F(s68)); // 140: v_cmp_nle_f32_sdwa vcc, v38, s68 src0_sel:DWORD src1_sel:DWORD
	// 141: v_cndmask_b32_e32 v31, 0, v38, vcc
	if (ex) { v31 = (m106 ? v38 : 0x00000000u); }
	// 142: s_load_dword vcc_lo, s[54:55], 0xe8
	s106 = ubo(19);
	// 144: v_rcp_f32_e32 v27, vcc_lo
	if (ex) { v27 = U((1.0 / flush(F(s106)))); }
	// 145: v_mul_f32_sdwa v5, v27, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v27), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 146: v_add_f32_e32 v5, s64, v5
	if (ex) { float r0 = esc_fadd(F(s64), F(v5)); v5 = U(r0); }
	// 147: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 148: v_mul_f32_e32 v32, v30, v5
	if (ex) { float r0 = esc_fmul(F(v30), F(v5)); v32 = U(r0); }
	m106 = ex && !(F(v32) <= F(s68)); // 149: v_cmp_nle_f32_sdwa vcc, v32, s68 src0_sel:DWORD src1_sel:DWORD
	// 150: v_cndmask_b32_e32 v11, 0, v32, vcc
	if (ex) { v11 = (m106 ? v32 : 0x00000000u); }
	// 151: s_load_dword vcc_lo, s[54:55], 0x128
	s106 = ubo(20);
	// 153: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 154: v_mul_f32_sdwa v4, v5, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 155: v_add_f32_e32 v4, s66, v4
	if (ex) { float r0 = esc_fadd(F(s66), F(v4)); v4 = U(r0); }
	// 156: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 157: v_mul_f32_e32 v30, v9, v4
	if (ex) { float r0 = esc_fmul(F(v9), F(v4)); v30 = U(r0); }
	m106 = ex && !(F(v30) <= F(s68)); // 158: v_cmp_nle_f32_sdwa vcc, v30, s68 src0_sel:DWORD src1_sel:DWORD
	// 159: v_cndmask_b32_e32 v34, 0, v30, vcc
	if (ex) { v34 = (m106 ? v30 : 0x00000000u); }
	// 160: s_load_dwordx2 vcc, s[56:57], 0x2d0
	s106 = ubo(21);
	s107 = ubo(22);
	// 162: v_add_f32_e32 v25, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v25 = U(r0); }
	// 163: v_mad_f32 v19, v1, v40, v7
	if (ex) { precise float r0 = F(v1) * F(v40); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 164: v_add_f32_e32 v9, vcc_hi, v20
	if (ex) { float r0 = esc_fadd(F(s107), F(v20)); v9 = U(r0); }
	// 165: v_mad_f32 v20, v1, v41, v8
	if (ex) { precise float r0 = F(v1) * F(v41); precise float r1 = r0 + F(v8); v20 = U(r1); }
	// 166: v_sub_f32_e32 v40, s71, v22
	if (ex) { float r0 = esc_fsub(F(s71), F(v22)); v40 = U(r0); }
	// 167: v_sub_f32_e32 v27, vcc_lo, v25
	if (ex) { float r0 = esc_fsub(F(s106), F(v25)); v27 = U(r0); }
	// 168: v_mul_f32_e32 v5, v16, v19
	if (ex) { float r0 = esc_fmul(F(v16), F(v19)); v5 = U(r0); }
	// 169: v_sub_f32_e32 v28, vcc_hi, v9
	if (ex) { float r0 = esc_fsub(F(s107), F(v9)); v28 = U(r0); }
	// 170: v_mul_f32_e32 v9, v17, v20
	if (ex) { float r0 = esc_fmul(F(v17), F(v20)); v9 = U(r0); }
	// 171: v_mad_f32 v8, v19, -v17, v24
	if (ex) { precise float r0 = F(v19) * (-F(v17)); precise float r1 = r0 + F(v24); v8 = U(r1); }
	// 172: v_mul_f32_e32 v7, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v7 = U(r0); }
	// 173: v_mac_f32_e64 v5, -v15, v20
	if (ex) { precise float r0 = (-F(v15)) * F(v20); precise float r1 = r0 + F(v5); v5 = U(r1); }
	m106 = ex; // 174: s_mov_b64 vcc, exec
	// 175: v_mac_f32_e64 v9, -v16, v21
	if (ex) { precise float r0 = (-F(v16)) * F(v21); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 176: v_mul_f32_e32 v24, v6, v8
	if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v24 = U(r0); }
	// 177: v_mac_f32_e32 v7, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 178: v_mul_f32_e32 v22, v6, v5
	if (ex) { float r0 = esc_fmul(F(v6), F(v5)); v22 = U(r0); }
	// 179: v_mul_f32_e32 v25, v6, v9
	if (ex) { float r0 = esc_fmul(F(v6), F(v9)); v25 = U(r0); }
	// 180: image_sample v[4:6], v[13:14], s[20:27], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 181: v_mad_f32 v29, v40, v40, v7
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v7); v29 = U(r1); }
	// 182: image_sample v[7:9], v[13:14], s[28:35], s[0:3] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[3]); } }
	// 183: v_rsq_f32_e32 v41, v29
	if (ex) { v41 = U(inversesqrt(flush(F(v29)))); }
	// 184: v_mul_f32_e32 v29, v41, v27
	if (ex) { float r0 = esc_fmul(F(v41), F(v27)); v29 = U(r0); }
	// 185: v_mul_f32_e32 v27, v41, v28
	if (ex) { float r0 = esc_fmul(F(v41), F(v28)); v27 = U(r0); }
	// 186: v_mul_f32_e32 v28, v41, v40
	if (ex) { float r0 = esc_fmul(F(v41), F(v40)); v28 = U(r0); }
	// 187: v_mul_f32_e32 v40, s48, v10
	if (ex) { float r0 = esc_fmul(F(s48), F(v10)); v40 = U(r0); }
	// 189: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 190: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 191: v_mul_f32_e32 v41, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v41 = U(r0); }
	// 192: v_mac_f32_e32 v41, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 193: v_sub_f32_e32 v10, 1.0, v41
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v41)); v10 = U(r0); }
	// 194: v_max_f32_e32 v42, 0, v10
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 195: v_sqrt_f32_e32 v10, v42
	if (ex) { v10 = U(sqrt(flush(F(v42)))); }
	ex = ex && (F(s68) < F(v38)); // 196: v_cmpx_lt_f32_e32 s68, v38
	// 198: v_mul_f32_e32 v35, v16, v29
	if (ex) { float r0 = esc_fmul(F(v16), F(v29)); v35 = U(r0); }
	// 199: s_load_dwordx8 s[0:7], s[54:55], 0x70
	s0 = ubo(23);
	s1 = ubo(24);
	s2 = ubo(25);
	s4 = ubo(26);
	s5 = ubo(27);
	s6 = ubo(28);
	// 200: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 201: v_mad_f32 v45, v15, v27, v35
	if (ex) { precise float r0 = F(v15) * F(v27); precise float r1 = r0 + F(v35); v45 = U(r1); }
	// 202: v_mac_f32_e64 v45, v28, v17 clamp
	if (ex) { precise float r0 = F(v28) * F(v17); precise float r1 = r0 + F(v45); float cl = clamp(r1, 0.0, 1.0); v45 = U(cl); }
	// 203: v_sub_f32_e32 v38, 1.0, v45
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v45)); v38 = U(r0); }
	// 205: v_add_f32_e32 v46, s6, v45
	if (ex) { float r0 = esc_fadd(F(s6), F(v45)); v46 = U(r0); }
	// 206: v_fma_f32 v35, 0x3ecccccd, -v45, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v45)), F(0x3ecccccdu)); v35 = U(r0); }
	// 207: v_add_f32_e32 v43, s4, v45
	if (ex) { float r0 = esc_fadd(F(s4), F(v45)); v43 = U(r0); }
	// 208: v_add_f32_e32 v44, s5, v45
	if (ex) { float r0 = esc_fadd(F(s5), F(v45)); v44 = U(r0); }
	// 209: v_log_f32_e32 v36, v38
	if (ex) { v36 = U(log2(flush(F(v38)))); }
	// 210: v_mul_f32_e32 v38, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v38 = U(r0); }
	// 211: v_mac_f32_e64 v43, -s4, v45 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v45); precise float r1 = r0 + F(v43); float cl = clamp(r1, 0.0, 1.0); v43 = U(cl); }
	// 212: v_mac_f32_e64 v44, -s5, v45 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v45); precise float r1 = r0 + F(v44); float cl = clamp(r1, 0.0, 1.0); v44 = U(cl); }
	// 213: v_mad_f32 v45, -s6, v45, v46 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v45); precise float r1 = r0 + F(v46); float cl = clamp(r1, 0.0, 1.0); v45 = U(cl); }
	// 214: v_mul_f32_e32 v46, 0x40a00000, v36
	if (ex) { float r0 = esc_fmul(F(0x40a00000u), F(v36)); v46 = U(r0); }
	// 215: v_log_f32_e32 v47, v38
	if (ex) { v47 = U(log2(flush(F(v38)))); }
	// 216: v_mul_f32_e32 v36, s0, v43
	if (ex) { float r0 = esc_fmul(F(s0), F(v43)); v36 = U(r0); }
	// 217: v_mul_f32_e32 v38, s1, v44
	if (ex) { float r0 = esc_fmul(F(s1), F(v44)); v38 = U(r0); }
	// 218: v_mul_f32_e32 v43, s2, v45
	if (ex) { float r0 = esc_fmul(F(s2), F(v45)); v43 = U(r0); }
	// 219: v_exp_f32_e32 v46, v46
	if (ex) { v46 = U(exp2(flush(F(v46)))); }
	// 220: v_fmac_f32_e32 v47, 4.0, v47
	if (ex) { precise float r0 = F(0x40800000u) * F(v47); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 221: v_sub_f32_e32 v35, v35, v46
	if (ex) { float r0 = esc_fsub(F(v35), F(v46)); v35 = U(r0); }
	// 222: v_exp_f32_sdwa v45, v47 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v47))), 0.0, 1.0); v45 = U(cl); }
	// 223: v_mac_f32_e32 v46, 0.5, v35
	if (ex) { precise float r0 = F(0x3f000000u) * F(v35); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 224: v_mul_f32_e32 v44, 0x3dcccccd, v45
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v45)); v44 = U(r0); }
	// 225: v_mad_f32 v36, v36, v46, v44
	if (ex) { precise float r0 = F(v36) * F(v46); precise float r1 = r0 + F(v44); v36 = U(r1); }
	// 226: v_mad_f32 v38, v38, v46, v44
	if (ex) { precise float r0 = F(v38) * F(v46); precise float r1 = r0 + F(v44); v38 = U(r1); }
	// 227: v_mac_f32_e32 v44, v46, v43
	if (ex) { precise float r0 = F(v46) * F(v43); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 228: v_add_f32_sdwa v43, v36, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v36), F(v40)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	// 229: v_add_f32_sdwa v35, v38, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v38), F(v33)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 230: v_add_f32_sdwa v36, v44, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v44), F(v37)); float cl = clamp(r0, 0.0, 1.0); v36 = U(cl); }
	ex = m106; // 231: s_mov_b64 exec, vcc
	m4 = m106; // 232: s_mov_b64 s[4:5], vcc
	// 233: v_add_f32_e32 v38, v42, v41
	if (ex) { float r0 = esc_fadd(F(v42), F(v41)); v38 = U(r0); }
	// 234: v_sub_f32_e32 v42, v43, v40
	if (ex) { float r0 = esc_fsub(F(v43), F(v40)); v42 = U(r0); }
	// 235: v_sub_f32_e32 v35, v35, v33
	if (ex) { float r0 = esc_fsub(F(v35), F(v33)); v35 = U(r0); }
	// 236: v_sub_f32_e32 v36, v36, v37
	if (ex) { float r0 = esc_fsub(F(v36), F(v37)); v36 = U(r0); }
	// 238: v_sub_f32_e32 v43, v39, v7
	if (ex) { float r0 = esc_fsub(F(v39), F(v7)); v43 = U(r0); }
	// 239: v_rsq_f32_e32 v41, v38
	if (ex) { v41 = U(inversesqrt(flush(F(v38)))); }
	// 240: v_mad_f32 v46, -v9, v31, v9
	if (ex) { precise float r0 = (-F(v9)) * F(v31); precise float r1 = r0 + F(v9); v46 = U(r1); }
	// 241: v_mad_f32 v44, v31, v35, v33
	if (ex) { precise float r0 = F(v31) * F(v35); precise float r1 = r0 + F(v33); v44 = U(r1); }
	// 242: v_mad_f32 v45, v31, v36, v37
	if (ex) { precise float r0 = F(v31) * F(v36); precise float r1 = r0 + F(v37); v45 = U(r1); }
	// 243: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 244: v_mul_f32_e32 v36, v41, v4
	if (ex) { float r0 = esc_fmul(F(v41), F(v4)); v36 = U(r0); }
	// 245: v_mul_f32_e32 v35, v41, v5
	if (ex) { float r0 = esc_fmul(F(v41), F(v5)); v35 = U(r0); }
	// 246: v_mul_f32_e32 v33, v41, v10
	if (ex) { float r0 = esc_fmul(F(v41), F(v10)); v33 = U(r0); }
	// 247: v_mov_b32_e32 v5, 0x3f4ccccd
	if (ex) { v5 = 0x3f4ccccdu; }
	// 248: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 249: v_mac_f32_e32 v40, v42, v31
	if (ex) { precise float r0 = F(v42) * F(v31); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 250: v_mac_f32_e32 v7, v43, v31
	if (ex) { precise float r0 = F(v43) * F(v31); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 251: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	ex = ex && (F(s68) < F(v32)); // 252: v_cmpx_lt_f32_e32 s68, v32
	// 254: s_load_dword vcc_lo, s[54:55], 0xec
	s106 = ubo(29);
	// 255: s_load_dwordx4 s[0:3], s[54:55], 0xd0
	s0 = ubo(30);
	s1 = ubo(31);
	s2 = ubo(32);
	// 257: v_mov_b32_e32 v5, vcc_lo
	if (ex) { v5 = s106; }
	// 258: v_mov_b32_e32 v9, s0
	if (ex) { v9 = s0; }
	// 259: v_mov_b32_e32 v10, s1
	if (ex) { v10 = s1; }
	// 260: v_mov_b32_e32 v31, s2
	if (ex) { v31 = s2; }
	ex = m4; // 261: s_mov_b64 exec, s[4:5]
	m106 = m4; // 262: s_mov_b64 vcc, s[4:5]
	// 263: v_sub_f32_e32 v9, v9, v40
	if (ex) { float r0 = esc_fsub(F(v9), F(v40)); v9 = U(r0); }
	// 264: v_sub_f32_e32 v10, v10, v44
	if (ex) { float r0 = esc_fsub(F(v10), F(v44)); v10 = U(r0); }
	// 265: v_sub_f32_e32 v31, v31, v45
	if (ex) { float r0 = esc_fsub(F(v31), F(v45)); v31 = U(r0); }
	// 266: v_sub_f32_e32 v32, v5, v7
	if (ex) { float r0 = esc_fsub(F(v5), F(v7)); v32 = U(r0); }
	// 267: v_mac_f32_e64 v46, v11, -v46
	if (ex) { precise float r0 = F(v11) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 268: v_mac_f32_e32 v40, v9, v11
	if (ex) { precise float r0 = F(v9) * F(v11); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 269: v_mac_f32_e32 v44, v10, v11
	if (ex) { precise float r0 = F(v10) * F(v11); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 270: v_mac_f32_e32 v45, v31, v11
	if (ex) { precise float r0 = F(v31) * F(v11); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 271: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 272: v_mac_f32_e32 v7, v32, v11
	if (ex) { precise float r0 = F(v32) * F(v11); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 273: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 274: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (F(s68) < F(v30)); // 275: v_cmpx_lt_f32_e32 s68, v30
	// 277: s_load_dwordx4 s[0:3], s[54:55], 0x110
	s0 = ubo(33);
	s1 = ubo(34);
	s2 = ubo(35);
	// 279: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 280: v_mov_b32_e32 v31, s1
	if (ex) { v31 = s1; }
	// 281: v_mov_b32_e32 v11, s2
	if (ex) { v11 = s2; }
	ex = m106; // 282: s_mov_b64 exec, vcc
	// 283: s_load_dword s20, s[56:57], 0x300
	s20 = ubo(36);
	// 284: v_sub_f32_e32 v30, v32, v40
	if (ex) { float r0 = esc_fsub(F(v32), F(v40)); v30 = U(r0); }
	// 285: v_sub_f32_e32 v31, v31, v44
	if (ex) { float r0 = esc_fsub(F(v31), F(v44)); v31 = U(r0); }
	// 286: v_sub_f32_e32 v32, v11, v45
	if (ex) { float r0 = esc_fsub(F(v11), F(v45)); v32 = U(r0); }
	// 287: v_sub_f32_e32 v11, 0x3f4ccccd, v7
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v7)); v11 = U(r0); }
	m106 = ex && (F(s69) > F(s68)); // 288: v_cmp_gt_f32_sdwa vcc, s69, s68 src0_sel:DWORD src1_sel:DWORD
	// 289: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 290: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 291: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 292: v_mac_f32_e32 v40, v30, v34
	if (ex) { precise float r0 = F(v30) * F(v34); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 293: v_mac_f32_e32 v44, v31, v34
	if (ex) { precise float r0 = F(v31) * F(v34); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 294: v_mac_f32_e32 v45, v32, v34
	if (ex) { precise float r0 = F(v32) * F(v34); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 295: v_mac_f32_e32 v7, v11, v34
	if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 296: v_mac_f32_e64 v46, v34, -v46
	if (ex) { precise float r0 = F(v34) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 297: s_load_dword s21, s[56:57], 0x970
	s21 = ubo(37);
	bool c297 = m106; // 298: s_cbranch_vccz 26 (uniforme: vcc de dos escalares)
	if (c297) {
		// 299: s_load_dwordx2 vcc, s[54:55], 0x158
		s106 = ubo(38);
		s107 = ubo(39);
		// 302: s_load_dword s22, s[54:55], 0x150
		s22 = ubo(40);
		// 304: v_mad_f32 v4, s20, vcc_lo, v13
		if (ex) { precise float r0 = F(s20) * F(s106); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 305: v_mad_f32 v5, s20, vcc_hi, v14
		if (ex) { precise float r0 = F(s20) * F(s107); precise float r1 = r0 + F(v14); v5 = U(r1); }
		// 306: image_sample v[9:11], v[13:14], s[0:7], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
		// 307: v_mul_f32_sdwa v37, s21, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s21), F(s22)); v37 = U(r0); }
		// 308: image_sample v4, v[4:5], s[8:15], s[16:19] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
		// 310: v_mul_f32_e32 v9, v37, v9
		if (ex) { float r0 = esc_fmul(F(v37), F(v9)); v9 = U(r0); }
		// 312: v_mul_f32_e32 v5, v37, v4
		if (ex) { float r0 = esc_fmul(F(v37), F(v4)); v5 = U(r0); }
		// 313: v_mul_f32_e32 v4, v9, v4
		if (ex) { float r0 = esc_fmul(F(v9), F(v4)); v4 = U(r0); }
		// 314: v_mul_f32_e32 v9, v5, v10
		if (ex) { float r0 = esc_fmul(F(v5), F(v10)); v9 = U(r0); }
		// 315: v_mul_f32_e32 v5, v5, v11
		if (ex) { float r0 = esc_fmul(F(v5), F(v11)); v5 = U(r0); }
	}
	m106 = ex && (F(s68) < F(v26)); // 316: v_cmp_lt_f32_e32 vcc, s68, v26
	// 317: v_mul_f32_e32 v41, v4, v23
	if (ex) { float r0 = esc_fmul(F(v4), F(v23)); v41 = U(r0); }
	// 318: v_mul_f32_e32 v42, v9, v23
	if (ex) { float r0 = esc_fmul(F(v9), F(v23)); v42 = U(r0); }
	// 319: v_mul_f32_e32 v43, v5, v23
	if (ex) { float r0 = esc_fmul(F(v5), F(v23)); v43 = U(r0); }
	// 320: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 321: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 322: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	s14 = 0x3f800000u; // 323: s_mov_b32 s14, 1.0
	bool c323 = subgroupAny(m106); // 324: s_cbranch_vccz 96 (por carril: de la ola, como el emulador)
	if (c323) {
		// 325: s_load_dwordx2 vcc, s[54:55], 0x1c0
		s106 = ubo(41);
		s107 = ubo(42);
		// 327: s_load_dwordx2 s[12:13], s[54:55], 0x190
		s12 = ubo(43);
		s13 = ubo(44);
		// 328: s_load_dwordx4 s[8:11], s[54:55], 0x180
		s8 = ubo(45);
		s9 = ubo(46);
		s10 = ubo(47);
		// 329: s_load_dword s14, s[54:55], 0x1b0
		s14 = ubo(48);
		// 331: v_mad_f32 v4, s20, vcc_lo, v13
		if (ex) { precise float r0 = F(s20) * F(s106); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 332: v_mad_f32 v5, s20, vcc_hi, v14
		if (ex) { precise float r0 = F(s20) * F(s107); precise float r1 = r0 + F(v14); v5 = U(r1); }
		// 333: s_load_dwordx2 vcc, s[54:55], 0x1a0
		s106 = ubo(49);
		s107 = ubo(50);
		// 334: v_mul_f32_sdwa v13, s21, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s21), F(s8)); v13 = U(r0); }
		// 336: v_mul_f32_e32 v37, vcc_lo, v33
		if (ex) { float r0 = esc_fmul(F(s106), F(v33)); v37 = U(r0); }
		// 337: s_load_dword vcc_lo, s[54:55], 0x198
		s106 = ubo(51);
		// 338: image_sample v[4:5], v[4:5], s[0:7], s[44:47] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 340: v_sub_f32_sdwa v26, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v26 = U(r0); }
		// 341: v_mul_f32_sdwa v23, s21, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s21), F(s9)); v23 = U(r0); }
		// 342: v_mul_f32_sdwa v14, s21, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s21), F(s10)); v14 = U(r0); }
		// 343: v_rcp_f32_e32 v26, v26
		if (ex) { v26 = U((1.0 / flush(F(v26)))); }
		// 345: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 346: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 347: v_mul_f32_e32 v38, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v38 = U(r0); }
		// 348: v_mac_f32_e32 v38, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 349: v_sub_f32_e32 v38, 1.0, v38
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v38 = U(r0); }
		// 350: v_max_f32_e32 v38, 0, v38
		if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v38))); }
		// 351: v_sqrt_f32_e32 v38, v38
		if (ex) { v38 = U(sqrt(flush(F(v38)))); }
		// 352: v_mul_f32_e32 v9, v38, v36
		if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v9 = U(r0); }
		// 353: v_mul_f32_e32 v10, v38, v35
		if (ex) { float r0 = esc_fmul(F(v38), F(v35)); v10 = U(r0); }
		// 354: v_madak_f32 v38, v38, v33, 0x358637bd
		if (ex) { precise float r0 = F(v38) * F(v33); precise float r1 = r0 + F(0x358637bdu); v38 = U(r1); }
		// 355: v_mac_f32_e32 v9, v4, v37
		if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 356: v_mac_f32_e32 v10, v5, v37
		if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 357: v_mul_f32_e32 v5, v9, v9
		if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v5 = U(r0); }
		// 358: v_mac_f32_e32 v5, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 359: v_mac_f32_e32 v5, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 360: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 361: v_mad_f32 v39, v38, v5, -1.0
		if (ex) { precise float r0 = F(v38) * F(v5); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
		// 362: v_mul_f32_e32 v38, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v38 = U(r0); }
		// 363: v_mad_f32 v5, vcc_hi, v39, 1.0
		if (ex) { precise float r0 = F(s107) * F(v39); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 364: v_mul_f32_e32 v37, v38, v10
		if (ex) { float r0 = esc_fmul(F(v38), F(v10)); v37 = U(r0); }
		// 365: v_mul_f32_e32 v38, v38, v9
		if (ex) { float r0 = esc_fmul(F(v38), F(v9)); v38 = U(r0); }
		// 366: v_mul_f32_e32 v39, v20, v38
		if (ex) { float r0 = esc_fmul(F(v20), F(v38)); v39 = U(r0); }
		// 367: v_mul_f32_e32 v4, v19, v38
		if (ex) { float r0 = esc_fmul(F(v19), F(v38)); v4 = U(r0); }
		// 368: v_mul_f32_e32 v38, v21, v38
		if (ex) { float r0 = esc_fmul(F(v21), F(v38)); v38 = U(r0); }
		// 369: v_mad_f32 v9, v24, v37, v39
		if (ex) { precise float r0 = F(v24) * F(v37); precise float r1 = r0 + F(v39); v9 = U(r1); }
		// 370: v_mac_f32_e32 v4, v37, v25
		if (ex) { precise float r0 = F(v37) * F(v25); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 371: v_mad_f32 v10, v22, v37, v38
		if (ex) { precise float r0 = F(v22) * F(v37); precise float r1 = r0 + F(v38); v10 = U(r1); }
		// 372: v_mac_f32_e32 v9, v5, v16
		if (ex) { precise float r0 = F(v5) * F(v16); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 373: v_mac_f32_e32 v4, v5, v15
		if (ex) { precise float r0 = F(v5) * F(v15); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 374: v_mac_f32_e32 v10, v5, v17
		if (ex) { precise float r0 = F(v5) * F(v17); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 375: v_mul_f32_e32 v5, v9, v9
		if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v5 = U(r0); }
		// 376: v_mul_f32_e32 v9, v9, v29
		if (ex) { float r0 = esc_fmul(F(v9), F(v29)); v9 = U(r0); }
		// 377: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 378: v_mac_f32_e32 v9, v27, v4
		if (ex) { precise float r0 = F(v27) * F(v4); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 379: v_mac_f32_e32 v5, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 380: v_mac_f32_e32 v9, v28, v10
		if (ex) { precise float r0 = F(v28) * F(v10); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 381: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 382: v_mul_f32_e32 v4, v5, v9
		if (ex) { float r0 = esc_fmul(F(v5), F(v9)); v4 = U(r0); }
		// 383: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 384: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 385: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 386: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 387: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 388: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 389: v_mul_f32_sdwa v5, v26, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v26), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 390: v_mul_f32_e32 v4, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v4 = U(r0); }
		// 391: v_madak_f32 v5, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v5 = U(r1); }
		// 392: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 393: v_mul_f32_e32 v4, v13, v5
		if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v4 = U(r0); }
		// 394: v_mul_f32_e32 v23, v23, v5
		if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v23 = U(r0); }
		// 395: v_mul_f32_e32 v5, v14, v5
		if (ex) { float r0 = esc_fmul(F(v14), F(v5)); v5 = U(r0); }
	}
	// 396: v_mul_f32_e32 v13, v20, v36
	if (ex) { float r0 = esc_fmul(F(v20), F(v36)); v13 = U(r0); }
	// 397: v_mul_f32_e32 v14, v19, v36
	if (ex) { float r0 = esc_fmul(F(v19), F(v36)); v14 = U(r0); }
	// 398: v_mul_f32_e32 v26, v21, v36
	if (ex) { float r0 = esc_fmul(F(v21), F(v36)); v26 = U(r0); }
	// 399: v_interp_p1_f32_e32 v21, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 400: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 401: v_mad_f32 v19, v24, v35, v13
	if (ex) { precise float r0 = F(v24) * F(v35); precise float r1 = r0 + F(v13); v19 = U(r1); }
	// 402: v_mad_f32 v13, v25, v35, v14
	if (ex) { precise float r0 = F(v25) * F(v35); precise float r1 = r0 + F(v14); v13 = U(r1); }
	// 403: v_mac_f32_e32 v26, v35, v22
	if (ex) { precise float r0 = F(v35) * F(v22); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v21 = iattr(0, 2); // 404: v_interp_p2_f32_e32 v21, v1, attr0.z
	// 405: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 406: v_mac_f32_e32 v19, v33, v16
	if (ex) { precise float r0 = F(v33) * F(v16); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 407: v_mac_f32_e32 v13, v33, v15
	if (ex) { precise float r0 = F(v33) * F(v15); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 408: v_mac_f32_e32 v26, v33, v17
	if (ex) { precise float r0 = F(v33) * F(v17); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 409: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	if (ex) v20 = iattr(0, 1); // 410: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 411: v_mul_f32_e32 v22, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v22 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 412: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 413: v_mad_f32 v1, v8, s14, -v8
	if (ex) { precise float r0 = F(v8) * F(s14); precise float r1 = r0 + (-F(v8)); v1 = U(r1); }
	// 414: s_load_dword vcc_lo, s[54:55], 0x20
	s106 = ubo(52);
	// 415: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	// 416: v_mad_f32 v14, v13, v13, v22
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v22); v14 = U(r1); }
	// 417: v_mul_f32_e32 v0, v21, v0
	if (ex) { float r0 = esc_fmul(F(v21), F(v0)); v0 = U(r0); }
	// 418: s_load_dwordx2 s[0:1], s[56:57], 0x2a8
	s0 = ubo(53);
	s1 = ubo(54);
	// 419: v_mac_f32_e32 v8, v1, v18
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 420: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 421: v_mac_f32_e32 v14, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 422: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 423: v_mac_f32_e32 v41, v18, v4
	if (ex) { precise float r0 = F(v18) * F(v4); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 424: v_mac_f32_e32 v42, v18, v23
	if (ex) { precise float r0 = F(v18) * F(v23); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 426: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 427: v_rsq_f32_e32 v10, v14
	if (ex) { v10 = U(inversesqrt(flush(F(v14)))); }
	// 428: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 429: v_mac_f32_e32 v43, v18, v5
	if (ex) { precise float r0 = F(v18) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 430: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 431: s_mov_b64 s[2:3], exec
	// 432: v_mul_f32_e32 v11, v10, v19
	if (ex) { float r0 = esc_fmul(F(v10), F(v19)); v11 = U(r0); }
	// 433: v_mul_f32_e32 v18, v10, v26
	if (ex) { float r0 = esc_fmul(F(v10), F(v26)); v18 = U(r0); }
	// 434: v_mul_f32_e32 v9, v10, v13
	if (ex) { float r0 = esc_fmul(F(v10), F(v13)); v9 = U(r0); }
	// 435: v_mad_f32 v2, |v10|, |v13|, |v11|
	if (ex) { precise float r0 = abs(F(v10)) * abs(F(v13)); precise float r1 = r0 + abs(F(v11)); v2 = U(r1); }
	// 436: v_mac_f32_e64 v2, |v26|, |v10|
	if (ex) { precise float r0 = abs(F(v26)) * abs(F(v10)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 437: v_rcp_f32_e32 v10, v2
	if (ex) { v10 = U((1.0 / flush(F(v2)))); }
	// 438: v_mul_f32_e32 v13, v10, v18
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); v13 = U(r0); }
	// 439: v_mul_f32_e32 v11, v10, v11
	if (ex) { float r0 = esc_fmul(F(v10), F(v11)); v11 = U(r0); }
	// 440: v_mul_f32_e32 v10, v10, v9
	if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v10 = U(r0); }
	// 441: v_mov_b32_e32 v9, v11
	if (ex) { v9 = v11; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 442: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 444: v_cmp_le_f32_e32 vcc, 0, v11
	// 445: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 446: v_add_f32_sdwa v11, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v11 = U(r0); }
	// 447: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 448: v_cmp_le_f32_e32 vcc, 0, v10
	// 449: v_cndmask_b32_sdwa v10, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v11))) : v11); }
	ex = m2; // 450: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 451: s_bfm_b32 vcc_lo, 4, 20
	// 452: v_max_f32_sdwa v12, 0, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v12)), 0.0, 1.0); v12 = U(cl); }
	// 453: v_max_f32_sdwa v13, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v13 = U(cl); }
	// 454: v_fma_f32 v10, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 455: v_log_f32_sdwa v14, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v45))))); }
	// 456: v_log_f32_sdwa v11, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v44))))); }
	// 457: v_mad_f32 v18, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 458: v_mad_f32 v13, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 459: v_mad_f32 v19, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 460: v_mul_f32_e32 v14, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v14 = U(r0); }
	// 461: v_add_f32_sdwa v12, |v16|, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v16)), abs(F(v15))); v12 = U(r0); }
	// 462: v_cvt_u32_f32_e32 v18, v18
	if (ex) { v18 = cvt_u32(F(v18)); }
	// 463: v_cvt_u32_f32_e32 v10, v13
	if (ex) { v10 = cvt_u32(F(v13)); }
	// 464: v_cvt_u32_f32_e32 v13, v19
	if (ex) { v13 = cvt_u32(F(v19)); }
	// 465: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 466: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 467: v_lshl_or_b32 v21, v18, 4, 1
	if (ex) { v21 = ((v18 << (0x00000004u & 31u)) | 0x00000001u); }
	// 468: v_mul_f32_e32 v20, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v20 = U(r0); }
	// 469: v_mul_f32_e32 v8, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v8 = U(r0); }
	// 470: v_log_f32_sdwa v18, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v40))))); }
	// 471: v_add_f32_sdwa v19, v12, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v17))); v19 = U(r0); }
	// 472: v_and_b32_e32 v21, 0xfffff0ff, v21
	if (ex) { v21 = (0xfffff0ffu & v21); }
	// 473: v_and_b32_e32 v11, 0xfff, v13
	if (ex) { v11 = (0x00000fffu & v13); }
	// 474: v_mad_f32 v12, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 475: v_mul_f32_e32 v9, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v9 = U(r0); }
	// 476: v_cvt_pk_u8_f32 v13, v20, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v20), 0x00000003u, 0x00000000u); }
	// 477: v_lshl_or_b32 v20, v10, 8, v21
	if (ex) { v20 = ((v10 << (0x00000008u & 31u)) | v21); }
	// 478: v_exp_f32_e32 v10, v8
	if (ex) { v10 = U(exp2(flush(F(v8)))); }
	// 479: v_mul_f32_e32 v14, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v14 = U(r0); }
	// 480: v_rcp_f32_e32 v8, v19
	if (ex) { v8 = U((1.0 / flush(F(v19)))); }
	// 481: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 482: v_or_b32_e32 v18, 0x8000, v20
	if (ex) { v18 = (0x00008000u | v20); }
	// 483: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 484: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 485: v_max_f32_sdwa v7, 0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v7)), 0.0, 1.0); v7 = U(cl); }
	// 486: v_cvt_pk_u8_f32 v13, v9, 2, v13
	if (ex) { v13 = cvt_pk_u8(F(v9), 0x00000002u, v13); }
	// 487: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 488: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 489: v_mul_f32_e32 v9, v17, v8
	if (ex) { float r0 = esc_fmul(F(v17), F(v8)); v9 = U(r0); }
	// 490: v_and_or_b32 v17, 0xff008ff1, v18, vcc_lo
	if (ex) { v17 = ((0xff008ff1u & v18) | s106); }
	// 491: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 492: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 493: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 494: v_cvt_pk_u8_f32 v12, v10, 1, v13
	if (ex) { v12 = cvt_pk_u8(F(v10), 0x00000001u, v13); }
	// 495: v_mul_f32_e32 v13, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v13 = U(r0); }
	// 496: v_mul_f32_e32 v10, v8, v16
	if (ex) { float r0 = esc_fmul(F(v8), F(v16)); v10 = U(r0); }
	// 497: v_cvt_pk_u8_f32 v6, v6, 3, v17
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, v17); }
	// 498: v_cvt_pk_u8_f32 v7, v7, 3, v11
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000003u, v11); }
	// 499: v_mul_f32_e32 v11, v15, v8
	if (ex) { float r0 = esc_fmul(F(v15), F(v8)); v11 = U(r0); }
	// 500: v_cvt_pk_u8_f32 v8, v13, 0, v12
	if (ex) { v8 = cvt_pk_u8(F(v13), 0x00000000u, v12); }
	// 501: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 502: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 504: v_cmp_le_f32_e32 vcc, 0, v10
	// 505: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 506: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 507: v_cmp_le_f32_e32 vcc, 0, v11
	// 508: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 509: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 510: s_mov_b64 exec, s[2:3]
	// 511: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 512: v_mul_f32_e32 v4, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v4 = U(r0); }
	// 513: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 514: v_mul_f32_e32 v3, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v3 = U(r0); }
	// 515: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 516: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 517: v_mul_f32_e32 v5, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v5 = U(r0); }
	// 518: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 519: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 520: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 521: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 522: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 523: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 524: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 525: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 526: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 527: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 528: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 529: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m52; // 530: s_mov_b64 exec, s[52:53]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 531: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 532: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 533: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 534: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 535: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 536: exp mrt5 v1, v1, v2, v2 done compr
}
