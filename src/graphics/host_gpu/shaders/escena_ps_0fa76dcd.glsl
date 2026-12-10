// GENERADO por tools/rn/escena/gen.py desde 0fa76dcdd446b76d (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m52 = ex; // 6: s_mov_b64 s[52:53], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	if (ex) v12 = imov(1, 3, 2); // 10: v_interp_mov_f32_e32 v12, p0, attr1.w
	if (ex) v5 = imov(1, 3, 1); // 11: v_interp_mov_f32_e32 v5, p20, attr1.w
	if (ex) v31 = imov(1, 2, 2); // 12: v_interp_mov_f32_e32 v31, p0, attr1.z
	if (ex) v33 = imov(1, 2, 0); // 13: v_interp_mov_f32_e32 v33, p10, attr1.z
	if (ex) v4 = imov(1, 3, 0); // 14: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v32 = imov(1, 2, 1); // 15: v_interp_mov_f32_e32 v32, p20, attr1.z
	// 16: v_fma_mix_f32 v6, 1.0, v5, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v12))); v6 = U(r0); }
	if (ex) v7 = imov(3, 3, 1); // 17: v_interp_mov_f32_e32 v7, p20, attr3.w
	// 19: v_fma_mix_f32 v13, 1.0, v4, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v12 >> 16u)))); v13 = U(r0); }
	// 20: v_fma_mix_f32 v4, 1.0, v4, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v12))); v4 = U(r0); }
	if (ex) v8 = imov(3, 3, 2); // 21: v_interp_mov_f32_e32 v8, p0, attr3.w
	if (ex) v11 = imov(3, 3, 0); // 22: v_interp_mov_f32_e32 v11, p10, attr3.w
	if (ex) v15 = imov(3, 1, 0); // 23: v_interp_mov_f32_e32 v15, p10, attr3.y
	// 24: v_fma_mix_f32 v9, 1.0, v5, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v12 >> 16u)))); v9 = U(r0); }
	// 25: v_fma_mix_f32 v20, v0, v4, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v12)); v20 = U(r0); }
	if (ex) v4 = imov(3, 1, 2); // 26: v_interp_mov_f32_e32 v4, p0, attr3.y
	if (ex) v5 = imov(3, 1, 1); // 27: v_interp_mov_f32_e32 v5, p20, attr3.y
	// 28: v_fma_mix_f32 v14, 1.0, v11, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v8))); v14 = U(r0); }
	// 29: v_fma_mix_f32 v10, 1.0, v11, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 30: v_mac_f32_e32 v20, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 31: v_fma_mix_f32 v6, 1.0, v33, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v31 >> 16u)))); v6 = U(r0); }
	// 32: v_fma_mix_f32 v11, 1.0, v7, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v8))); v11 = U(r0); }
	// 33: v_fma_mix_f32 v16, v0, v14, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v8)); v16 = U(r0); }
	// 34: v_fma_mix_f32 v10, v0, v10, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v8 >> 16u))); v10 = U(r0); }
	// 35: v_fma_mix_f32 v14, 1.0, v15, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v4 >> 16u)))); v14 = U(r0); }
	// 36: v_fma_mix_f32 v19, v0, v6, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v31 >> 16u))); v19 = U(r0); }
	// 37: s_load_dwordx2 s[60:61], s[54:55], 0x104
	s60 = ubo(0);
	s61 = ubo(1);
	// 38: v_mac_f32_e32 v16, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	s107 = 0x3d4ccccdu; // 40: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 42: s_load_dwordx2 s[58:59], s[54:55], 0xc8
	s58 = ubo(2);
	s59 = ubo(3);
	// 43: s_load_dword vcc_lo, s[54:55], 0xb8
	s106 = ubo(4);
	// 44: s_load_dwordx2 s[62:63], s[54:55], 0x168
	s62 = ubo(5);
	s63 = ubo(6);
	// 45: s_load_dword s69, s[54:55], 0x78
	s69 = ubo(7);
	if (ex) v18 = imov(3, 2, 0); // 46: v_interp_mov_f32_e32 v18, p10, attr3.z
	// 48: v_rcp_f32_e32 v36, vcc_lo
	if (ex) { v36 = U((1.0 / flush(F(s106)))); }
	// 49: s_load_dword vcc_lo, s[54:55], 0xf8
	s106 = ubo(8);
	// 50: v_fma_mix_f32 v17, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v17 = U(r0); }
	// 52: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 53: s_load_dword vcc_lo, s[54:55], 0x158
	s106 = ubo(9);
	// 55: s_load_dword s68, s[54:55], 0x38
	s68 = ubo(10);
	// 56: s_load_dwordx2 s[64:65], s[56:57], 0x6b4
	s64 = ubo(11);
	s65 = ubo(12);
	// 57: s_load_dword s70, s[54:55], 0x1cc
	s70 = ubo(13);
	// 58: s_load_dwordx2 s[66:67], s[54:55], 0x1e0
	s66 = ubo(14);
	s67 = ubo(15);
	if (ex) v22 = imov(3, 0, 1); // 59: v_interp_mov_f32_e32 v22, p20, attr3.x
	// 61: v_rcp_f32_e32 v38, vcc_lo
	if (ex) { v38 = U((1.0 / flush(F(s106)))); }
	// 62: v_rcp_f32_e32 v29, s70
	if (ex) { v29 = U((1.0 / flush(F(s70)))); }
	// 63: v_fma_mix_f32 v25, v0, v14, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v4 >> 16u))); v25 = U(r0); }
	// 64: v_fma_mix_f32 v21, v0, v13, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v12 >> 16u))); v21 = U(r0); }
	// 65: v_fma_mix_f32 v13, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v13 = U(r0); }
	// 66: v_fma_mix_f32 v12, 1.0, v7, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v8 >> 16u)))); v12 = U(r0); }
	if (ex) v7 = imov(3, 0, 0); // 67: v_interp_mov_f32_e32 v7, p10, attr3.x
	// 68: v_fma_mix_f32 v8, 1.0, v15, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v4))); v8 = U(r0); }
	// 69: v_mul_f32_sdwa v34, s66, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s66), F(v29)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 70: v_mac_f32_e32 v19, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 71: v_mac_f32_e32 v10, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 72: v_max_f32_sdwa v12, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = U(fmax_e(F(s107), F(s62))); }
	// 73: v_fma_mix_f32 v26, v0, v8, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v4)); v26 = U(r0); }
	// 74: v_mul_f32_e32 v34, s67, v34
	if (ex) { float r0 = esc_fmul(F(s67), F(v34)); v34 = U(r0); }
	// 75: v_mac_f32_e32 v25, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 76: image_sample v[14:15], [v16, v10], s[24:31], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v10))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	// 77: v_fma_mix_f32 v10, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v10 = U(r0); }
	// 78: v_max_f32_sdwa v16, vcc_hi, s58 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = U(fmax_e(F(s107), F(s58))); }
	// 79: v_rcp_f32_e32 v35, v12
	if (ex) { v35 = U((1.0 / flush(F(v12)))); }
	if (ex) v12 = imov(3, 2, 2); // 80: v_interp_mov_f32_e32 v12, p0, attr3.z
	// 81: v_mac_f32_e32 v21, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v9 = imov(3, 0, 2); // 82: v_interp_mov_f32_e32 v9, p0, attr3.x
	// 83: v_rcp_f32_e32 v39, v16
	if (ex) { v39 = U((1.0 / flush(F(v16)))); }
	// 84: v_mac_f32_e32 v26, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 85: v_fma_mix_f32 v24, 1.0, v18, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v12))); v24 = U(r0); }
	// 86: v_fma_mix_f32 v27, 1.0, v18, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v12 >> 16u)))); v27 = U(r0); }
	// 87: v_fma_mix_f32 v11, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v11 = U(r0); }
	// 88: v_fma_mix_f32 v13, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v13 = U(r0); }
	// 89: image_sample v[4:7], v[19:20], s[16:23], s[48:51] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 90: v_fma_mix_f32 v24, v0, v24, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v12)); v24 = U(r0); }
	// 91: v_fma_mix_f32 v16, 1.0, v22, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 92: v_fma_mix_f32 v51, v0, v11, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v9)); v51 = U(r0); }
	if (ex) v11 = imov(3, 2, 1); // 93: v_interp_mov_f32_e32 v11, p20, attr3.z
	// 94: v_fma_mix_f32 v22, 1.0, v22, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v9))); v22 = U(r0); }
	// 95: v_fma_mix_f32 v23, v0, v13, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v9 >> 16u))); v23 = U(r0); }
	// 96: v_max_f32_sdwa v9, vcc_hi, s60 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = U(fmax_e(F(s107), F(s60))); }
	// 97: s_load_dword vcc_hi, s[54:55], 0x68
	s107 = ubo(16);
	// 98: v_fma_mix_f32 v18, 1.0, v11, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v12))); v18 = U(r0); }
	// 100: v_rcp_f32_e32 v48, vcc_hi
	if (ex) { v48 = U((1.0 / flush(F(s107)))); }
	// 101: v_fma_mix_f32 v17, 1.0, v11, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v12 >> 16u)))); v17 = U(r0); }
	// 102: v_rcp_f32_e32 v46, v9
	if (ex) { v46 = U((1.0 / flush(F(v9)))); }
	// 103: image_sample v[8:10], v[19:20], s[8:15], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v20))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 104: v_mac_f32_e32 v51, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 105: v_mac_f32_e32 v23, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v28 = imov(2, 0, 2); // 106: v_interp_mov_f32_e32 v28, p0, attr2.x
	// 107: v_mul_f32_e32 v22, v21, v25
	if (ex) { float r0 = esc_fmul(F(v21), F(v25)); v22 = U(r0); }
	// 108: s_load_dword s71, s[54:55], 0x130
	s71 = ubo(17);
	// 109: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 110: v_mul_f32_e32 v40, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v40 = U(r0); }
	// 111: v_cvt_f32_i32_e32 v30, v28
	if (ex) { v30 = U(float(int(v28))); }
	// 112: v_fma_mix_f32 v28, v0, v27, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v12 >> 16u))); v28 = U(r0); }
	// 113: image_sample v[11:13], v[19:20], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v19), F(v20))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	m0 = ex && (F(s64) >= F(0x00000000u)); // 114: v_cmp_ge_f32_sdwa s[0:1], s64, 0 src0_sel:DWORD src1_sel:DWORD
	// 115: v_mad_f32 v27, v1, v18, v24
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v24); v27 = U(r1); }
	// 116: v_mac_f32_e64 v22, -v51, v26
	if (ex) { precise float r0 = (-F(v51)) * F(v26); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 117: v_mad_f32 v24, v1, v17, v28
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v28); v24 = U(r1); }
	// 118: image_sample v[17:18], v[19:20], s[40:47], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v19), F(v20))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	// 119: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 120: v_mul_f32_e32 v41, v51, v27
	if (ex) { float r0 = esc_fmul(F(v51), F(v27)); v41 = U(r0); }
	// 121: v_mac_f32_e64 v40, -v21, v27
	if (ex) { precise float r0 = (-F(v21)) * F(v27); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 122: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 123: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 124: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 125: v_mac_f32_e64 v41, -v23, v25
	if (ex) { precise float r0 = (-F(v23)) * F(v25); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 126: v_mul_f32_e32 v28, v30, v40
	if (ex) { float r0 = esc_fmul(F(v30), F(v40)); v28 = U(r0); }
	// 127: v_mov_b32_e32 v40, 0x3f4ccccd
	if (ex) { v40 = 0x3f4ccccdu; }
	// 128: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	m72 = ex; // 129: s_mov_b64 s[72:73], exec
	// 130: v_mul_f32_e32 v29, v30, v41
	if (ex) { float r0 = esc_fmul(F(v30), F(v41)); v29 = U(r0); }
	// 131: v_mul_f32_e32 v30, v30, v22
	if (ex) { float r0 = esc_fmul(F(v30), F(v22)); v30 = U(r0); }
	// 133: v_cndmask_b32_e64 v15, v15, s64, s[0:1]
	if (ex) { v15 = (m0 ? s64 : v15); }
	// 134: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 136: v_mad_f32 v6, 2.0, s59, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s59); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 137: v_mad_f32 v7, 2.0, s63, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 138: v_mad_f32 v4, 2.0, s69, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 139: v_mad_f32 v5, 2.0, s61, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s61); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 140: v_add_f32_e32 v6, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v6 = U(r0); }
	// 141: v_add_f32_e32 v7, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v7 = U(r0); }
	// 142: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 143: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 144: v_mul_f32_sdwa v6, v36, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v36), F(v6)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 145: v_mul_f32_sdwa v7, v38, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v38), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 146: v_mul_f32_sdwa v4, v48, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v48), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 147: v_mul_f32_sdwa v5, v37, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 149: v_mad_f32 v48, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 150: v_add_f32_e32 v6, s58, v6
	if (ex) { float r0 = esc_fadd(F(s58), F(v6)); v6 = U(r0); }
	// 151: v_add_f32_e32 v7, s62, v7
	if (ex) { float r0 = esc_fadd(F(s62), F(v7)); v7 = U(r0); }
	// 152: v_mul_f32_e32 v15, v15, v4
	if (ex) { float r0 = esc_fmul(F(v15), F(v4)); v15 = U(r0); }
	// 153: v_add_f32_e32 v5, s60, v5
	if (ex) { float r0 = esc_fadd(F(s60), F(v5)); v5 = U(r0); }
	// 154: v_mad_f32 v49, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 155: v_add_f32_sdwa v4, -1.0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 156: v_add_f32_sdwa v8, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 157: v_add_f32_sdwa v6, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 158: v_mul_f32_e32 v5, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v5 = U(r0); }
	// 159: v_mul_f32_e32 v7, v39, v4
	if (ex) { float r0 = esc_fmul(F(v39), F(v4)); v7 = U(r0); }
	// 160: v_mul_f32_e32 v36, v35, v8
	if (ex) { float r0 = esc_fmul(F(v35), F(v8)); v36 = U(r0); }
	// 161: v_mul_f32_e32 v4, v46, v6
	if (ex) { float r0 = esc_fmul(F(v46), F(v6)); v4 = U(r0); }
	// 162: v_mac_f32_e32 v5, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v5); v5 = U(r1); }
	m106 = ex && !(F(v7) <= F(s68)); // 163: v_cmp_nle_f32_sdwa vcc, v7, s68 src0_sel:DWORD src1_sel:DWORD
	// 164: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 165: v_cndmask_b32_e32 v6, 0, v7, vcc
	if (ex) { v6 = (m106 ? v7 : 0x00000000u); }
	m106 = ex && (F(s65) >= F(0x00000000u)); // 166: v_cmp_ge_f32_sdwa vcc, s65, 0 src0_sel:DWORD src1_sel:DWORD
	// 167: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 168: v_cndmask_b32_sdwa v38, v14, s65, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? s65 : v14); }
	m106 = ex && !(F(v4) <= F(s68)); // 169: v_cmp_nle_f32_sdwa vcc, v4, s68 src0_sel:DWORD src1_sel:DWORD
	// 170: v_sqrt_f32_e32 v50, v5
	if (ex) { v50 = U(sqrt(flush(F(v5)))); }
	// 171: v_cndmask_b32_e32 v5, 0, v4, vcc
	if (ex) { v5 = (m106 ? v4 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s68)); // 172: v_cmp_nle_f32_sdwa vcc, v38, s68 src0_sel:DWORD src1_sel:DWORD
	// 173: v_cndmask_b32_e32 v8, 0, v38, vcc
	if (ex) { v8 = (m106 ? v38 : 0x00000000u); }
	m106 = ex && !(F(v34) <= F(s68)); // 174: v_cmp_nle_f32_sdwa vcc, v34, s68 src0_sel:DWORD src1_sel:DWORD
	// 175: v_cndmask_b32_e32 v9, 0, v34, vcc
	if (ex) { v9 = (m106 ? v34 : 0x00000000u); }
	m106 = ex && !(F(v15) <= F(s68)); // 176: v_cmp_nle_f32_sdwa vcc, v15, s68 src0_sel:DWORD src1_sel:DWORD
	// 177: v_cndmask_b32_e32 v39, 0, v15, vcc
	if (ex) { v39 = (m106 ? v15 : 0x00000000u); }
	m106 = ex && !(F(v36) <= F(s68)); // 178: v_cmp_nle_f32_sdwa vcc, v36, s68 src0_sel:DWORD src1_sel:DWORD
	// 179: v_cndmask_b32_e32 v35, 0, v36, vcc
	if (ex) { v35 = (m106 ? v36 : 0x00000000u); }
	m106 = ex && !(F(s71) <= F(s68)); // 181: v_cmp_nle_f32_sdwa vcc, s71, s68 src0_sel:DWORD src1_sel:DWORD
	// 182: v_cndmask_b32_sdwa v37, 0, s71, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v37 = (m106 ? s71 : 0x00000000u); }
	ex = ex && (F(s68) < F(v15)); // 183: v_cmpx_lt_f32_e32 s68, v15
	// 185: s_load_dwordx4 s[8:11], s[54:55], 0x50
	s8 = ubo(18);
	s9 = ubo(19);
	s10 = ubo(20);
	// 186: s_load_dword vcc_lo, s[54:55], 0x6c
	s106 = ubo(21);
	// 189: image_sample v[14:16], v[19:20], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v19), F(v20))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 190: v_mov_b32_e32 v40, vcc_lo
	if (ex) { v40 = s106; }
	// 191: v_mov_b32_e32 v43, s8
	if (ex) { v43 = s8; }
	// 192: v_mov_b32_e32 v44, s9
	if (ex) { v44 = s9; }
	// 193: v_mov_b32_e32 v41, s10
	if (ex) { v41 = s10; }
	// 195: v_mad_f32 v42, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v42 = U(r1); }
	// 196: v_mad_f32 v45, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 197: v_mul_f32_e32 v14, v42, v42
	if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v14 = U(r0); }
	// 198: v_mac_f32_e32 v14, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 199: v_sub_f32_e32 v14, 1.0, v14
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v14)); v14 = U(r0); }
	// 200: v_max_f32_e32 v14, 0, v14
	if (ex) { v14 = U(fmax_e(F(0x00000000u), F(v14))); }
	// 201: v_sqrt_f32_e32 v47, v14
	if (ex) { v47 = U(sqrt(flush(F(v14)))); }
	ex = m72; // 202: s_mov_b64 exec, s[72:73]
	// 203: v_sub_f32_e32 v14, v42, v48
	if (ex) { float r0 = esc_fsub(F(v42), F(v48)); v14 = U(r0); }
	// 204: v_sub_f32_e32 v42, v45, v49
	if (ex) { float r0 = esc_fsub(F(v45), F(v49)); v42 = U(r0); }
	// 205: v_sub_f32_e32 v45, v47, v50
	if (ex) { float r0 = esc_fsub(F(v47), F(v50)); v45 = U(r0); }
	// 207: v_sub_f32_e32 v44, v44, v12
	if (ex) { float r0 = esc_fsub(F(v44), F(v12)); v44 = U(r0); }
	// 208: v_sub_f32_e32 v43, v43, v11
	if (ex) { float r0 = esc_fsub(F(v43), F(v11)); v43 = U(r0); }
	// 209: v_mac_f32_e32 v48, v14, v39
	if (ex) { precise float r0 = F(v14) * F(v39); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 210: v_mac_f32_e32 v49, v42, v39
	if (ex) { precise float r0 = F(v42) * F(v39); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 211: v_mac_f32_e32 v50, v45, v39
	if (ex) { precise float r0 = F(v45) * F(v39); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 212: v_sub_f32_e32 v45, v41, v13
	if (ex) { float r0 = esc_fsub(F(v41), F(v13)); v45 = U(r0); }
	// 213: v_sub_f32_e32 v15, v16, v10
	if (ex) { float r0 = esc_fsub(F(v16), F(v10)); v15 = U(r0); }
	// 214: v_mul_f32_e32 v41, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v41 = U(r0); }
	// 216: v_sub_f32_e32 v40, v40, v17
	if (ex) { float r0 = esc_fsub(F(v40), F(v17)); v40 = U(r0); }
	// 217: v_mad_f32 v46, v39, v44, v12
	if (ex) { precise float r0 = F(v39) * F(v44); precise float r1 = r0 + F(v12); v46 = U(r1); }
	// 218: v_mac_f32_e32 v11, v43, v39
	if (ex) { precise float r0 = F(v43) * F(v39); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 219: v_mad_f32 v47, v39, v15, v10
	if (ex) { precise float r0 = F(v39) * F(v15); precise float r1 = r0 + F(v10); v47 = U(r1); }
	// 220: v_mad_f32 v14, v49, v49, v41
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v41); v14 = U(r1); }
	// 221: v_mad_f32 v12, v39, v40, v17
	if (ex) { precise float r0 = F(v39) * F(v40); precise float r1 = r0 + F(v17); v12 = U(r1); }
	// 222: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 223: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 224: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 225: v_mac_f32_e32 v14, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 226: v_mac_f32_e32 v13, v45, v39
	if (ex) { precise float r0 = F(v45) * F(v39); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 227: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 228: v_rsq_f32_e32 v44, v14
	if (ex) { v44 = U(inversesqrt(flush(F(v14)))); }
	// 229: v_mul_f32_e32 v45, v44, v48
	if (ex) { float r0 = esc_fmul(F(v44), F(v48)); v45 = U(r0); }
	// 230: v_mul_f32_e32 v16, v44, v49
	if (ex) { float r0 = esc_fmul(F(v44), F(v49)); v16 = U(r0); }
	// 231: v_mul_f32_e32 v10, v44, v50
	if (ex) { float r0 = esc_fmul(F(v44), F(v50)); v10 = U(r0); }
	ex = ex && (F(s68) < F(v38)); // 232: v_cmpx_lt_f32_e32 s68, v38
	// 234: s_load_dwordx2 vcc, s[54:55], 0x90
	s106 = ubo(22);
	s107 = ubo(23);
	// 236: v_mad_f32 v39, vcc_hi, v12, -v12
	if (ex) { precise float r0 = F(s107) * F(v12); precise float r1 = r0 + (-F(v12)); v39 = U(r1); }
	// 237: v_mad_f32 v40, vcc_lo, v11, -v11
	if (ex) { precise float r0 = F(s106) * F(v11); precise float r1 = r0 + (-F(v11)); v40 = U(r1); }
	// 238: v_mad_f32 v41, vcc_lo, v46, -v46
	if (ex) { precise float r0 = F(s106) * F(v46); precise float r1 = r0 + (-F(v46)); v41 = U(r1); }
	// 239: v_mad_f32 v42, vcc_lo, v13, -v13
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + (-F(v13)); v42 = U(r1); }
	// 240: v_mad_f32 v39, v38, v39, v12
	if (ex) { precise float r0 = F(v38) * F(v39); precise float r1 = r0 + F(v12); v39 = U(r1); }
	// 241: v_mad_f32 v40, v38, v40, v11
	if (ex) { precise float r0 = F(v38) * F(v40); precise float r1 = r0 + F(v11); v40 = U(r1); }
	// 242: v_mad_f32 v41, v38, v41, v46
	if (ex) { precise float r0 = F(v38) * F(v41); precise float r1 = r0 + F(v46); v41 = U(r1); }
	// 243: v_mad_f32 v43, v38, v42, v13
	if (ex) { precise float r0 = F(v38) * F(v42); precise float r1 = r0 + F(v13); v43 = U(r1); }
	ex = m72; // 244: s_mov_b64 exec, s[72:73]
	// 245: v_sub_f32_e32 v40, v40, v11
	if (ex) { float r0 = esc_fsub(F(v40), F(v11)); v40 = U(r0); }
	// 246: v_sub_f32_e32 v41, v41, v46
	if (ex) { float r0 = esc_fsub(F(v41), F(v46)); v41 = U(r0); }
	// 247: v_sub_f32_e32 v42, v43, v13
	if (ex) { float r0 = esc_fsub(F(v43), F(v13)); v42 = U(r0); }
	// 248: v_sub_f32_e32 v39, v39, v12
	if (ex) { float r0 = esc_fsub(F(v39), F(v12)); v39 = U(r0); }
	// 249: v_mov_b32_e32 v38, 0x3f4ccccd
	if (ex) { v38 = 0x3f4ccccdu; }
	// 250: v_mad_f32 v44, v8, v40, v11
	if (ex) { precise float r0 = F(v8) * F(v40); precise float r1 = r0 + F(v11); v44 = U(r1); }
	// 251: v_mov_b32_e32 v40, 1.0
	if (ex) { v40 = 0x3f800000u; }
	// 252: v_mad_f32 v14, v8, v42, v13
	if (ex) { precise float r0 = F(v8) * F(v42); precise float r1 = r0 + F(v13); v14 = U(r1); }
	// 253: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 254: v_mac_f32_e32 v46, v41, v8
	if (ex) { precise float r0 = F(v41) * F(v8); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 255: v_mac_f32_e32 v12, v39, v8
	if (ex) { precise float r0 = F(v39) * F(v8); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 256: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	ex = ex && (F(s68) < F(v7)); // 257: v_cmpx_lt_f32_e32 s68, v7
	// 259: s_load_dword vcc_lo, s[54:55], 0xbc
	s106 = ubo(24);
	// 260: s_load_dwordx4 s[0:3], s[54:55], 0xa0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 262: v_mov_b32_e32 v38, vcc_lo
	if (ex) { v38 = s106; }
	// 263: v_mov_b32_e32 v40, s0
	if (ex) { v40 = s0; }
	// 264: v_mov_b32_e32 v39, s1
	if (ex) { v39 = s1; }
	// 265: v_mov_b32_e32 v17, s2
	if (ex) { v17 = s2; }
	ex = m72; // 266: s_mov_b64 exec, s[72:73]
	m106 = m72; // 267: s_mov_b64 vcc, s[72:73]
	// 268: v_sub_f32_e32 v7, v40, v44
	if (ex) { float r0 = esc_fsub(F(v40), F(v44)); v7 = U(r0); }
	// 269: v_sub_f32_e32 v39, v39, v46
	if (ex) { float r0 = esc_fsub(F(v39), F(v46)); v39 = U(r0); }
	// 270: v_sub_f32_e32 v40, v17, v14
	if (ex) { float r0 = esc_fsub(F(v17), F(v14)); v40 = U(r0); }
	// 271: v_sub_f32_e32 v38, v38, v12
	if (ex) { float r0 = esc_fsub(F(v38), F(v12)); v38 = U(r0); }
	// 272: v_mov_b32_e32 v17, 1.0
	if (ex) { v17 = 0x3f800000u; }
	// 273: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 274: v_mac_f32_e32 v44, v7, v6
	if (ex) { precise float r0 = F(v7) * F(v6); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 275: v_mac_f32_e32 v46, v39, v6
	if (ex) { precise float r0 = F(v39) * F(v6); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 276: v_mad_f32 v39, v6, v38, v12
	if (ex) { precise float r0 = F(v6) * F(v38); precise float r1 = r0 + F(v12); v39 = U(r1); }
	// 277: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 278: v_mac_f32_e32 v14, v40, v6
	if (ex) { precise float r0 = F(v40) * F(v6); precise float r1 = r0 + F(v14); v14 = U(r1); }
	ex = ex && (F(s68) < F(v4)); // 279: v_cmpx_lt_f32_e32 s68, v4
	// 281: s_load_dwordx4 s[0:3], s[54:55], 0xe0
	s0 = ubo(28);
	s1 = ubo(29);
	s2 = ubo(30);
	// 283: v_mov_b32_e32 v17, s0
	if (ex) { v17 = s0; }
	// 284: v_mov_b32_e32 v38, s1
	if (ex) { v38 = s1; }
	// 285: v_mov_b32_e32 v8, s2
	if (ex) { v8 = s2; }
	ex = m106; // 286: s_mov_b64 exec, vcc
	// 287: s_load_dword s17, s[56:57], 0x300
	s17 = ubo(31);
	// 288: v_sub_f32_e32 v13, v17, v44
	if (ex) { float r0 = esc_fsub(F(v17), F(v44)); v13 = U(r0); }
	// 289: v_sub_f32_e32 v38, v38, v46
	if (ex) { float r0 = esc_fsub(F(v38), F(v46)); v38 = U(r0); }
	// 290: v_sub_f32_e32 v8, v8, v14
	if (ex) { float r0 = esc_fsub(F(v8), F(v14)); v8 = U(r0); }
	// 291: v_sub_f32_e32 v4, 0x3f4ccccd, v39
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v39)); v4 = U(r0); }
	m106 = ex && (F(s71) > F(s68)); // 292: v_cmp_gt_f32_sdwa vcc, s71, s68 src0_sel:DWORD src1_sel:DWORD
	// 293: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 294: v_mac_f32_e32 v44, v13, v5
	if (ex) { precise float r0 = F(v13) * F(v5); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 295: v_mac_f32_e32 v46, v38, v5
	if (ex) { precise float r0 = F(v38) * F(v5); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 296: v_mac_f32_e32 v14, v8, v5
	if (ex) { precise float r0 = F(v8) * F(v5); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 297: v_mac_f32_e32 v39, v4, v5
	if (ex) { precise float r0 = F(v4) * F(v5); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 298: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 299: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 300: s_load_dword s16, s[56:57], 0x970
	s16 = ubo(32);
	bool c300 = m106; // 301: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c300) {
		// 302: s_load_dwordx2 vcc, s[54:55], 0x128
		s106 = ubo(33);
		s107 = ubo(34);
		// 304: s_load_dword s18, s[54:55], 0x120
		s18 = ubo(35);
		// 306: v_mad_f32 v7, s17, vcc_lo, v19
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v19); v7 = U(r1); }
		// 307: v_mad_f32 v8, s17, vcc_hi, v20
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v20); v8 = U(r1); }
		// 308: image_sample v[4:6], v[19:20], s[0:7], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 309: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 310: image_sample v7, v[7:8], s[8:15], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 312: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 314: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 315: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 316: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 317: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 318: v_mul_f32_e32 v41, v7, v37
	if (ex) { float r0 = esc_fmul(F(v7), F(v37)); v41 = U(r0); }
	// 319: v_mul_f32_e32 v42, v5, v37
	if (ex) { float r0 = esc_fmul(F(v5), F(v37)); v42 = U(r0); }
	// 320: v_mul_f32_e32 v43, v4, v37
	if (ex) { float r0 = esc_fmul(F(v4), F(v37)); v43 = U(r0); }
	// 321: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 322: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 323: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 324: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 325: s_mov_b64 s[4:5], exec
	ex = ex && (F(s68) < F(v36)); // 326: v_cmpx_lt_f32_e32 s68, v36
	// 328: s_load_dword vcc_lo, s[54:55], 0x15c
	s106 = ubo(36);
	// 329: s_load_dwordx4 s[0:3], s[54:55], 0x140
	s0 = ubo(37);
	s1 = ubo(38);
	s2 = ubo(39);
	// 331: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 332: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 333: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 334: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 335: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 336: s_mov_b32 s14, 1.0
	// 337: v_mac_f32_e64 v45, v35, -v45
	if (ex) { precise float r0 = F(v35) * (-F(v45)); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 338: v_add_f32_e32 v11, v35, v10
	if (ex) { float r0 = esc_fadd(F(v35), F(v10)); v11 = U(r0); }
	// 339: v_mac_f32_e64 v16, v35, -v16
	if (ex) { precise float r0 = F(v35) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 340: v_sub_f32_e32 v6, v6, v44
	if (ex) { float r0 = esc_fsub(F(v6), F(v44)); v6 = U(r0); }
	// 341: v_sub_f32_e32 v7, v7, v46
	if (ex) { float r0 = esc_fsub(F(v7), F(v46)); v7 = U(r0); }
	// 342: v_mul_f32_e32 v12, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v12 = U(r0); }
	// 343: v_mac_f32_e64 v11, v35, -v10
	if (ex) { precise float r0 = F(v35) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 344: v_sub_f32_e32 v5, v5, v14
	if (ex) { float r0 = esc_fsub(F(v5), F(v14)); v5 = U(r0); }
	// 345: v_sub_f32_e32 v4, v4, v39
	if (ex) { float r0 = esc_fsub(F(v4), F(v39)); v4 = U(r0); }
	m106 = ex && (F(s68) < F(v34)); // 346: v_cmp_lt_f32_e32 vcc, s68, v34
	// 347: v_mac_f32_e32 v12, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 348: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 349: v_mac_f32_e32 v44, v6, v35
	if (ex) { precise float r0 = F(v6) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 350: v_mac_f32_e32 v46, v7, v35
	if (ex) { precise float r0 = F(v7) * F(v35); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 351: v_mac_f32_e32 v14, v5, v35
	if (ex) { precise float r0 = F(v5) * F(v35); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 352: v_mac_f32_e32 v12, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 353: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 354: v_mac_f32_e32 v39, v4, v35
	if (ex) { precise float r0 = F(v4) * F(v35); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 355: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 356: v_mac_f32_e64 v47, v35, -v47
	if (ex) { precise float r0 = F(v35) * (-F(v47)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 357: v_rsq_f32_e32 v15, v12
	if (ex) { v15 = U(inversesqrt(flush(F(v12)))); }
	// 358: v_mul_f32_e32 v17, v15, v45
	if (ex) { float r0 = esc_fmul(F(v15), F(v45)); v17 = U(r0); }
	// 359: v_mul_f32_e32 v16, v15, v16
	if (ex) { float r0 = esc_fmul(F(v15), F(v16)); v16 = U(r0); }
	// 360: v_mul_f32_e32 v15, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v15 = U(r0); }
	bool c360 = subgroupAny(m106); // 361: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c360) {
		// 362: v_fma_mix_f32 v35, 1.0, v33, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v31))); v35 = U(r0); }
		// 363: s_load_dwordx2 vcc, s[54:55], 0x1d0
		s106 = ubo(40);
		s107 = ubo(41);
		if (ex) v34 = imov(1, 1, 2); // 365: v_interp_mov_f32_e32 v34, p0, attr1.y
		// 367: v_mad_f32 v4, s17, vcc_lo, v19
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v19); v4 = U(r1); }
		// 368: v_mad_f32 v5, s17, vcc_hi, v20
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v20); v5 = U(r1); }
		if (ex) v19 = imov(1, 1, 1); // 369: v_interp_mov_f32_e32 v19, p20, attr1.y
		if (ex) v20 = imov(1, 1, 0); // 370: v_interp_mov_f32_e32 v20, p10, attr1.y
		// 371: s_load_dword vcc_hi, s[56:57], 0x2d8
		s107 = ubo(42);
		// 372: s_load_dwordx2 s[10:11], s[54:55], 0x1b0
		s10 = ubo(43);
		s11 = ubo(44);
		// 373: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 374: v_fma_mix_f32 v33, 1.0, v19, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v34 >> 16u)))); v33 = U(r0); }
		// 375: v_fma_mix_f32 v37, 1.0, v20, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v34 >> 16u)))); v37 = U(r0); }
		// 376: v_fma_mix_f32 v36, 1.0, v20, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v34))); v36 = U(r0); }
		// 377: v_fma_mix_f32 v20, 1.0, v19, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v34))); v20 = U(r0); }
		// 378: v_fma_mix_f32 v19, v0, v35, v31 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v31)); v19 = U(r0); }
		// 379: v_fma_mix_f32 v31, 1.0, v32, -v31 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v31 = U(r0); }
		// 380: v_fma_mix_f32 v12, v0, v37, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v34 >> 16u))); v12 = U(r0); }
		// 381: v_fma_mix_f32 v11, v0, v36, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v34)); v11 = U(r0); }
		// 382: s_load_dwordx2 s[8:9], s[56:57], 0x2d0
		s8 = ubo(45);
		s9 = ubo(46);
		// 384: v_mul_f32_e32 v36, s10, v15
		if (ex) { float r0 = esc_fmul(F(s10), F(v15)); v36 = U(r0); }
		// 385: v_mac_f32_e32 v19, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 386: v_mac_f32_e32 v12, v33, v1
		if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 387: v_mac_f32_e32 v11, v20, v1
		if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 388: s_load_dwordx2 s[12:13], s[54:55], 0x1a0
		s12 = ubo(47);
		s13 = ubo(48);
		// 389: s_load_dword vcc_lo, s[54:55], 0x1a8
		s106 = ubo(49);
		// 390: v_add_f32_e32 v32, vcc_hi, v19
		if (ex) { float r0 = esc_fadd(F(s107), F(v19)); v32 = U(r0); }
		// 391: v_add_f32_e32 v31, s9, v12
		if (ex) { float r0 = esc_fadd(F(s9), F(v12)); v31 = U(r0); }
		// 392: v_add_f32_e32 v20, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v20 = U(r0); }
		// 394: v_sub_f32_sdwa v19, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v19 = U(r0); }
		// 395: s_load_dwordx4 s[20:23], s[54:55], 0x190
		s20 = ubo(50);
		s21 = ubo(51);
		s22 = ubo(52);
		// 396: v_sub_f32_e32 v37, vcc_hi, v32
		if (ex) { float r0 = esc_fsub(F(s107), F(v32)); v37 = U(r0); }
		// 397: v_sub_f32_e32 v34, s9, v31
		if (ex) { float r0 = esc_fsub(F(s9), F(v31)); v34 = U(r0); }
		// 398: v_sub_f32_e32 v33, s8, v20
		if (ex) { float r0 = esc_fsub(F(s8), F(v20)); v33 = U(r0); }
		// 399: v_rcp_f32_e32 v32, v19
		if (ex) { v32 = U((1.0 / flush(F(v19)))); }
		// 401: v_mul_f32_sdwa v31, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v31 = U(r0); }
		// 402: v_mul_f32_sdwa v20, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v20 = U(r0); }
		// 403: v_mul_f32_sdwa v19, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v19 = U(r0); }
		// 404: v_mul_f32_e32 v35, v33, v33
		if (ex) { float r0 = esc_fmul(F(v33), F(v33)); v35 = U(r0); }
		// 405: s_load_dword s14, s[54:55], 0x1c0
		s14 = ubo(53);
		// 406: v_mac_f32_e32 v35, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 407: v_mac_f32_e32 v35, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 408: v_rsq_f32_e32 v38, v35
		if (ex) { v38 = U(inversesqrt(flush(F(v35)))); }
		// 409: v_mul_f32_e32 v35, v38, v33
		if (ex) { float r0 = esc_fmul(F(v38), F(v33)); v35 = U(r0); }
		// 410: v_mul_f32_e32 v33, v38, v34
		if (ex) { float r0 = esc_fmul(F(v38), F(v34)); v33 = U(r0); }
		// 411: v_mul_f32_e32 v34, v38, v37
		if (ex) { float r0 = esc_fmul(F(v38), F(v37)); v34 = U(r0); }
		// 413: v_mad_f32 v37, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 414: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 415: v_mul_f32_e32 v4, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
		// 416: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 417: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 418: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 419: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 420: v_mul_f32_e32 v11, v4, v17
		if (ex) { float r0 = esc_fmul(F(v4), F(v17)); v11 = U(r0); }
		// 421: v_mul_f32_e32 v12, v4, v16
		if (ex) { float r0 = esc_fmul(F(v4), F(v16)); v12 = U(r0); }
		// 422: v_madak_f32 v4, v4, v15, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v15); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 423: v_mac_f32_e32 v11, v37, v36
		if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 424: v_mac_f32_e32 v12, v5, v36
		if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 425: v_mul_f32_e32 v36, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v36 = U(r0); }
		// 426: v_mac_f32_e32 v36, v12, v12
		if (ex) { precise float r0 = F(v12) * F(v12); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 427: v_mac_f32_e32 v36, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 428: v_rsq_f32_e32 v36, v36
		if (ex) { v36 = U(inversesqrt(flush(F(v36)))); }
		// 429: v_mul_f32_e32 v38, s11, v36
		if (ex) { float r0 = esc_fmul(F(s11), F(v36)); v38 = U(r0); }
		// 430: v_mad_f32 v4, v4, v36, -1.0
		if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 431: v_mul_f32_e32 v36, v38, v11
		if (ex) { float r0 = esc_fmul(F(v38), F(v11)); v36 = U(r0); }
		// 432: v_mul_f32_e32 v5, v38, v12
		if (ex) { float r0 = esc_fmul(F(v38), F(v12)); v5 = U(r0); }
		// 433: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 434: v_mul_f32_e32 v38, v26, v36
		if (ex) { float r0 = esc_fmul(F(v26), F(v36)); v38 = U(r0); }
		// 435: v_mul_f32_e32 v37, v25, v36
		if (ex) { float r0 = esc_fmul(F(v25), F(v36)); v37 = U(r0); }
		// 436: v_mul_f32_e32 v11, v27, v36
		if (ex) { float r0 = esc_fmul(F(v27), F(v36)); v11 = U(r0); }
		// 437: v_mad_f32 v12, v29, v5, v38
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v38); v12 = U(r1); }
		// 438: v_mad_f32 v13, v28, v5, v37
		if (ex) { precise float r0 = F(v28) * F(v5); precise float r1 = r0 + F(v37); v13 = U(r1); }
		// 439: v_mac_f32_e32 v11, v5, v30
		if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 440: v_mac_f32_e32 v12, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v12); v12 = U(r1); }
		// 441: v_mac_f32_e32 v13, v4, v51
		if (ex) { precise float r0 = F(v4) * F(v51); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 442: v_mac_f32_e32 v11, v4, v23
		if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 443: v_mul_f32_e32 v4, v12, v12
		if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v4 = U(r0); }
		// 444: v_mul_f32_e32 v5, v12, v35
		if (ex) { float r0 = esc_fmul(F(v12), F(v35)); v5 = U(r0); }
		// 445: v_mac_f32_e32 v4, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 446: v_mac_f32_e32 v5, v33, v13
		if (ex) { precise float r0 = F(v33) * F(v13); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 447: v_mad_f32 v33, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v33 = U(r1); }
		// 448: v_mad_f32 v4, v11, v34, v5
		if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 449: v_rsq_f32_e32 v5, v33
		if (ex) { v5 = U(inversesqrt(flush(F(v33)))); }
		// 450: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 451: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 452: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 453: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 454: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 455: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 456: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 457: v_mul_f32_sdwa v5, v32, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 458: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 459: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 460: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 461: v_mul_f32_e32 v4, v31, v5
		if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v4 = U(r0); }
		// 462: v_mul_f32_e32 v34, v20, v5
		if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v34 = U(r0); }
		// 463: v_mul_f32_e32 v5, v19, v5
		if (ex) { float r0 = esc_fmul(F(v19), F(v5)); v5 = U(r0); }
	}
	// 464: v_mul_f32_e32 v19, v26, v17
	if (ex) { float r0 = esc_fmul(F(v26), F(v17)); v19 = U(r0); }
	// 465: v_mul_f32_e32 v26, v25, v17
	if (ex) { float r0 = esc_fmul(F(v25), F(v17)); v26 = U(r0); }
	// 466: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 467: v_mul_f32_e32 v17, v27, v17
	if (ex) { float r0 = esc_fmul(F(v27), F(v17)); v17 = U(r0); }
	// 468: v_interp_p1_f32_e32 v20, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 469: v_mac_f32_e32 v19, v16, v29
	if (ex) { precise float r0 = F(v16) * F(v29); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 470: v_mac_f32_e32 v26, v16, v28
	if (ex) { precise float r0 = F(v16) * F(v28); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v25 = iattr(0, 2); // 471: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 472: v_mac_f32_e32 v17, v16, v30
	if (ex) { precise float r0 = F(v16) * F(v30); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 473: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 474: v_mac_f32_e32 v19, v15, v21
	if (ex) { precise float r0 = F(v15) * F(v21); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 475: v_mac_f32_e32 v26, v15, v51
	if (ex) { precise float r0 = F(v15) * F(v51); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v20 = iattr(0, 1); // 476: v_interp_p2_f32_e32 v20, v1, attr0.y
	// 477: v_mac_f32_e32 v17, v15, v23
	if (ex) { precise float r0 = F(v15) * F(v23); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 478: v_rcp_f32_e32 v15, v25
	if (ex) { v15 = U((1.0 / flush(F(v25)))); }
	// 479: v_mul_f32_e32 v25, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v25 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 480: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 482: v_mad_f32 v1, v18, s14, -v18
	if (ex) { precise float r0 = F(v18) * F(s14); precise float r1 = r0 + (-F(v18)); v1 = U(r1); }
	// 483: s_load_dword vcc_lo, s[54:55], 0x20
	s106 = ubo(54);
	// 484: v_mul_f32_e32 v20, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v20 = U(r0); }
	// 485: v_mad_f32 v16, v26, v26, v25
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v25); v16 = U(r1); }
	// 486: v_mul_f32_e32 v0, v15, v0
	if (ex) { float r0 = esc_fmul(F(v15), F(v0)); v0 = U(r0); }
	// 487: s_load_dwordx2 s[0:1], s[56:57], 0x2a8
	s0 = ubo(55);
	s1 = ubo(56);
	// 488: v_mad_f32 v15, v9, v1, v18
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v18); v15 = U(r1); }
	// 489: v_mad_f32 v1, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 490: v_mac_f32_e32 v16, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 491: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 492: v_mac_f32_e32 v41, v9, v4
	if (ex) { precise float r0 = F(v9) * F(v4); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 493: v_mac_f32_e32 v42, v9, v34
	if (ex) { precise float r0 = F(v9) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 495: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 496: v_rsq_f32_e32 v12, v16
	if (ex) { v12 = U(inversesqrt(flush(F(v16)))); }
	// 497: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 498: v_mac_f32_e32 v43, v9, v5
	if (ex) { precise float r0 = F(v9) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 499: v_mul_f32_sdwa v5, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	m2 = ex; // 500: s_mov_b64 s[2:3], exec
	// 501: v_mul_f32_e32 v11, v12, v19
	if (ex) { float r0 = esc_fmul(F(v12), F(v19)); v11 = U(r0); }
	// 502: v_mul_f32_e32 v13, v12, v17
	if (ex) { float r0 = esc_fmul(F(v12), F(v17)); v13 = U(r0); }
	// 503: v_mul_f32_e32 v9, v12, v26
	if (ex) { float r0 = esc_fmul(F(v12), F(v26)); v9 = U(r0); }
	// 504: v_mad_f32 v2, |v12|, |v26|, |v11|
	if (ex) { precise float r0 = abs(F(v12)) * abs(F(v26)); precise float r1 = r0 + abs(F(v11)); v2 = U(r1); }
	// 505: v_mac_f32_e64 v2, |v17|, |v12|
	if (ex) { precise float r0 = abs(F(v17)) * abs(F(v12)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 506: v_rcp_f32_e32 v16, v2
	if (ex) { v16 = U((1.0 / flush(F(v2)))); }
	// 507: v_mul_f32_e32 v12, v16, v13
	if (ex) { float r0 = esc_fmul(F(v16), F(v13)); v12 = U(r0); }
	// 508: v_mul_f32_e32 v11, v16, v11
	if (ex) { float r0 = esc_fmul(F(v16), F(v11)); v11 = U(r0); }
	// 509: v_mul_f32_e32 v13, v16, v9
	if (ex) { float r0 = esc_fmul(F(v16), F(v9)); v13 = U(r0); }
	// 510: v_mov_b32_e32 v9, v11
	if (ex) { v9 = v11; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 511: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 513: v_cmp_le_f32_e32 vcc, 0, v11
	// 514: v_add_f32_sdwa v9, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v9 = U(r0); }
	// 515: v_add_f32_sdwa v11, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v11 = U(r0); }
	// 516: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 517: v_cmp_le_f32_e32 vcc, 0, v13
	// 518: v_cndmask_b32_sdwa v13, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v11))) : v11); }
	ex = m2; // 519: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 520: s_bfm_b32 vcc_lo, 4, 20
	// 521: v_fma_f32 v13, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 522: v_log_f32_sdwa v16, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v14))))); }
	// 523: v_log_f32_sdwa v11, |v46| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v46))))); }
	// 524: v_max_f32_sdwa v12, 0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v24)), 0.0, 1.0); v12 = U(cl); }
	// 525: v_add_f32_sdwa v10, |v21|, |v51| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v21)), abs(F(v51))); v10 = U(r0); }
	// 526: v_mad_f32 v14, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 527: v_mul_f32_e32 v16, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v16 = U(r0); }
	// 528: v_fma_f32 v13, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 529: v_mul_f32_e32 v9, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v9 = U(r0); }
	// 530: v_mul_f32_e32 v11, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v11 = U(r0); }
	// 531: v_cvt_u32_f32_e32 v15, v14
	if (ex) { v15 = cvt_u32(F(v14)); }
	// 532: v_exp_f32_e32 v16, v16
	if (ex) { v16 = U(exp2(flush(F(v16)))); }
	// 533: v_log_f32_sdwa v8, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v44))))); }
	// 534: v_mad_f32 v12, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 535: v_add_f32_sdwa v14, v10, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v10), abs(F(v23))); v14 = U(r0); }
	// 536: v_and_b32_e32 v15, 0xfff, v15
	if (ex) { v15 = (0x00000fffu & v15); }
	// 537: v_mad_f32 v13, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 538: v_mul_f32_e32 v10, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v10 = U(r0); }
	// 539: v_cvt_pk_u8_f32 v9, v9, 3, 0
	if (ex) { v9 = cvt_pk_u8(F(v9), 0x00000003u, 0x00000000u); }
	// 540: v_exp_f32_e32 v16, v11
	if (ex) { v16 = U(exp2(flush(F(v11)))); }
	// 541: v_mul_f32_e32 v17, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v17 = U(r0); }
	// 542: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 543: v_rcp_f32_e32 v8, v14
	if (ex) { v8 = U((1.0 / flush(F(v14)))); }
	// 544: v_lshlrev_b32_e32 v11, 12, v15
	if (ex) { v11 = (v15 << (0x0000000cu & 31u)); }
	// 545: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 546: v_max_f32_sdwa v7, 0, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v39)), 0.0, 1.0); v7 = U(cl); }
	// 547: v_cvt_pk_u8_f32 v10, v10, 2, v9
	if (ex) { v10 = cvt_pk_u8(F(v10), 0x00000002u, v9); }
	// 548: v_mul_f32_e32 v14, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v14 = U(r0); }
	// 549: v_exp_f32_e32 v15, v17
	if (ex) { v15 = U(exp2(flush(F(v17)))); }
	// 550: v_lshl_or_b32 v12, v12, 4, 0x8001
	if (ex) { v12 = ((v12 << (0x00000004u & 31u)) | 0x00008001u); }
	// 551: v_max_f32_sdwa v6, 0, v47 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v47)), 0.0, 1.0); v6 = U(cl); }
	// 552: v_mul_f32_e32 v9, v8, v23
	if (ex) { float r0 = esc_fmul(F(v8), F(v23)); v9 = U(r0); }
	// 553: v_and_or_b32 v11, 0xfff, v13, v11
	if (ex) { v11 = ((0x00000fffu & v13) | v11); }
	// 554: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 555: v_cvt_pk_u8_f32 v13, v14, 1, v10
	if (ex) { v13 = cvt_pk_u8(F(v14), 0x00000001u, v10); }
	// 556: v_mul_f32_e32 v14, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v14 = U(r0); }
	// 557: v_and_or_b32 v12, 0xff0080f1, v12, vcc_lo
	if (ex) { v12 = ((0xff0080f1u & v12) | s106); }
	// 558: v_mul_f32_e32 v15, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v15 = U(r0); }
	// 559: v_mul_f32_e32 v10, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v10 = U(r0); }
	// 560: v_cvt_pk_u8_f32 v6, v7, 3, v11
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v11); }
	// 561: v_cvt_pk_u8_f32 v7, v14, 0, v13
	if (ex) { v7 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 562: v_mul_f32_e32 v11, v8, v51
	if (ex) { float r0 = esc_fmul(F(v8), F(v51)); v11 = U(r0); }
	// 563: v_cvt_pk_u8_f32 v8, v15, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v15), 0x00000003u, v12); }
	// 564: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 565: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 567: v_cmp_le_f32_e32 vcc, 0, v10
	// 568: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 569: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 570: v_cmp_le_f32_e32 vcc, 0, v11
	// 571: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 572: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 573: s_mov_b64 exec, s[2:3]
	// 574: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 575: v_mul_f32_e32 v4, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v4 = U(r0); }
	// 576: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 577: v_mul_f32_e32 v3, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v3 = U(r0); }
	// 578: v_max_f32_sdwa v11, 0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v5)), 0.0, 1.0); v11 = U(cl); }
	// 579: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 580: v_mul_f32_e32 v5, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v5 = U(r0); }
	// 581: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 582: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 583: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 584: v_cvt_pkrtz_f16_f32_e32 v1, v5, v4
	if (ex) { v1 = pkrtz(F(v5), F(v4)); }
	// 585: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 586: v_cvt_u32_f32_e32 v5, v2
	if (ex) { v5 = cvt_u32(F(v2)); }
	// 587: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 588: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 589: v_lshlrev_b32_sdwa v3, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 590: v_and_or_b32 v3, 0xff, v5, v3
	if (ex) { v3 = ((0x000000ffu & v5) | v3); }
	// 591: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 592: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m52; // 593: s_mov_b64 exec, s[52:53]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 594: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 595: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 596: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 597: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 598: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 599: exp mrt5 v1, v1, v2, v2 done compr
}
