// GENERADO por tools/rn/escena/gen.py desde 63c585b3e739c989 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m58 = ex; // 5: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 6: s_wqm_b64 exec, exec
	// 8: s_load_dwordx4 s[28:31], s[56:57], 0x88
	s28 = ubo(0);
	s29 = ubo(1);
	s30 = ubo(2);
	s31 = ubo(3);
	if (ex) v7 = imov(1, 3, 2); // 9: v_interp_mov_f32_e32 v7, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 10: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v36 = imov(1, 2, 2); // 11: v_interp_mov_f32_e32 v36, p0, attr1.z
	if (ex) v38 = imov(1, 2, 0); // 12: v_interp_mov_f32_e32 v38, p10, attr1.z
	if (ex) v12 = imov(3, 0, 2); // 13: v_interp_mov_f32_e32 v12, p0, attr3.x
	if (ex) v14 = imov(3, 0, 0); // 14: v_interp_mov_f32_e32 v14, p10, attr3.x
	// 15: v_fma_mix_f32 v6, 1.0, v5, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v7))); v6 = U(r0); }
	if (ex) v4 = imov(1, 3, 1); // 16: v_interp_mov_f32_e32 v4, p20, attr1.w
	if (ex) v37 = imov(1, 2, 1); // 17: v_interp_mov_f32_e32 v37, p20, attr1.z
	// 18: v_fma_mix_f32 v8, 1.0, v5, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 19: s_load_dwordx2 vcc, s[56:57], 0x9c
	s106 = ubo(4);
	s107 = ubo(5);
	// 20: v_fma_mix_f32 v10, v0, v6, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v7)); v10 = U(r0); }
	// 21: v_fma_mix_f32 v6, 1.0, v14, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v6 = U(r0); }
	// 22: v_fma_mix_f32 v5, 1.0, v4, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v7))); v5 = U(r0); }
	// 23: v_fma_mix_f32 v4, 1.0, v4, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v7 >> 16u)))); v4 = U(r0); }
	// 24: v_fma_mix_f32 v28, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v28 = U(r0); }
	if (ex) v13 = imov(3, 0, 1); // 28: v_interp_mov_f32_e32 v13, p20, attr3.x
	if (ex) v20 = imov(3, 2, 1); // 29: v_interp_mov_f32_e32 v20, p20, attr3.z
	// 30: v_fma_mix_f32 v19, v0, v6, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v12)); v19 = U(r0); }
	// 31: v_fma_mix_f32 v6, 1.0, v37, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v36 >> 16u)))); v6 = U(r0); }
	// 32: v_fma_mix_f32 v11, v0, v8, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v7 >> 16u))); v11 = U(r0); }
	// 33: v_fma_mix_f32 v7, 1.0, v38, -v36 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v36 >> 16u)))); v7 = U(r0); }
	// 34: v_mad_f32 v8, v1, v5, v10
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 35: v_fma_mix_f32 v14, 1.0, v13, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v12))); v14 = U(r0); }
	// 36: v_fma_mix_f32 v13, 1.0, v13, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v12 >> 16u)))); v13 = U(r0); }
	// 37: s_load_dwordx4 s[32:35], s[56:57], 0xf8
	s32 = ubo(6);
	s33 = ubo(7);
	s34 = ubo(8);
	s35 = ubo(9);
	// 38: v_fma_mix_f32 v7, v0, v7, v36 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v36 >> 16u))); v7 = U(r0); }
	// 40: v_mad_f32 v10, vcc_hi, v8, s30
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + F(s30); v10 = U(r1); }
	if (ex) v15 = imov(3, 1, 2); // 41: v_interp_mov_f32_e32 v15, p0, attr3.y
	if (ex) v16 = imov(3, 1, 1); // 42: v_interp_mov_f32_e32 v16, p20, attr3.y
	// 43: v_mac_f32_e32 v19, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 44: v_mac_f32_e32 v7, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 45: v_mac_f32_e32 v11, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v4 = imov(3, 1, 0); // 46: v_interp_mov_f32_e32 v4, p10, attr3.y
	// 49: v_mad_f32 v9, vcc_lo, v7, s29
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + F(s29); v9 = U(r1); }
	// 50: s_load_dwordx2 vcc, s[56:57], 0x10c
	s106 = ubo(10);
	s107 = ubo(11);
	// 51: v_fma_mix_f32 v23, 1.0, v4, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v15))); v23 = U(r0); }
	// 53: v_mad_f32 v14, vcc_hi, v8, s34
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + F(s34); v14 = U(r1); }
	if (ex) v21 = imov(3, 3, 2); // 54: v_interp_mov_f32_e32 v21, p0, attr3.w
	// 55: image_sample v[17:18], v[9:10], s[12:19], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v9), F(v10))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	if (ex) v22 = imov(3, 3, 0); // 56: v_interp_mov_f32_e32 v22, p10, attr3.w
	// 57: v_fma_mix_f32 v33, 1.0, v16, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v15 >> 16u)))); v33 = U(r0); }
	if (ex) v26 = imov(3, 2, 0); // 58: v_interp_mov_f32_e32 v26, p10, attr3.z
	// 59: v_fma_mix_f32 v51, v0, v23, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v15)); v51 = U(r0); }
	if (ex) v23 = imov(3, 3, 1); // 60: v_interp_mov_f32_e32 v23, p20, attr3.w
	// 61: v_fma_mix_f32 v24, 1.0, v22, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v21))); v24 = U(r0); }
	// 62: v_fma_mix_f32 v31, 1.0, v16, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v15))); v31 = U(r0); }
	// 63: v_fma_mix_f32 v25, 1.0, v4, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v15 >> 16u)))); v25 = U(r0); }
	// 64: image_sample v[4:6], v[7:8], s[20:27], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 65: s_load_dwordx4 s[52:55], s[56:57], 0x168
	s52 = ubo(12);
	s53 = ubo(13);
	s54 = ubo(14);
	s55 = ubo(15);
	// 66: v_fma_mix_f32 v27, v0, v24, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v21)); v27 = U(r0); }
	// 67: v_mac_f32_e32 v51, v31, v1
	if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 68: v_fma_mix_f32 v25, v0, v25, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v15 >> 16u))); v25 = U(r0); }
	// 69: s_load_dwordx2 s[2:3], s[56:57], 0x17c
	s2 = ubo(16);
	s3 = ubo(17);
	// 71: s_load_dword s38, s[56:57], 0xb8
	s38 = ubo(18);
	// 72: v_rcp_f32_e32 v41, s31
	if (ex) { v41 = U((1.0 / flush(F(s31)))); }
	// 73: v_mac_f32_e32 v25, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 74: v_fma_mix_f32 v33, 1.0, v23, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v21))); v33 = U(r0); }
	// 75: s_load_dword s39, s[56:57], 0x128
	s39 = ubo(19);
	// 76: v_rcp_f32_e32 v40, s35
	if (ex) { v40 = U((1.0 / flush(F(s35)))); }
	// 78: v_rcp_f32_e32 v39, s55
	if (ex) { v39 = U((1.0 / flush(F(s55)))); }
	// 79: v_fma_mix_f32 v24, v0, v28, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v12 >> 16u))); v24 = U(r0); }
	if (ex) v28 = imov(3, 2, 2); // 80: v_interp_mov_f32_e32 v28, p0, attr3.z
	// 81: v_mac_f32_e32 v27, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 82: v_mad_f32 v12, s3, v8, s54
	if (ex) { precise float r0 = F(s3) * F(v8); precise float r1 = r0 + F(s54); v12 = U(r1); }
	// 83: s_load_dword s62, s[56:57], 0x3c
	s62 = ubo(20);
	// 84: v_mac_f32_e32 v24, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 85: v_mad_f32 v13, vcc_lo, v7, s33
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + F(s33); v13 = U(r1); }
	// 86: v_fma_mix_f32 v32, 1.0, v26, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v28 >> 16u)))); v32 = U(r0); }
	// 87: v_fma_mix_f32 v31, 1.0, v20, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v28 >> 16u)))); v31 = U(r0); }
	// 88: v_fma_mix_f32 v20, 1.0, v20, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v28))); v20 = U(r0); }
	// 89: s_load_dword vcc_lo, s[56:57], 0x198
	s106 = ubo(21);
	// 90: image_sample v[15:16], v[13:14], s[4:11], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v13), F(v14))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); } }
	// 91: v_fma_mix_f32 v30, 1.0, v26, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v28))); v30 = U(r0); }
	// 92: v_fma_mix_f32 v26, v0, v32, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v32), f16tof32((v28 >> 16u))); v26 = U(r0); }
	// 93: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 94: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 96: v_fma_mix_f32 v29, v0, v30, v28 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v28)); v29 = U(r0); }
	// 97: v_mul_f32_e32 v28, v51, v27
	if (ex) { float r0 = esc_fmul(F(v51), F(v27)); v28 = U(r0); }
	// 98: v_mac_f32_e32 v26, v31, v1
	if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 99: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	s63 = 0x3f800000u; // 100: s_mov_b32 s63, 1.0
	// 101: v_mac_f32_e32 v29, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	if (ex) v20 = imov(2, 0, 2); // 102: v_interp_mov_f32_e32 v20, p0, attr2.x
	// 103: v_mac_f32_e64 v28, -v25, v26
	if (ex) { precise float r0 = (-F(v25)) * F(v26); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 104: v_mul_f32_e32 v30, v24, v26
	if (ex) { float r0 = esc_fmul(F(v24), F(v26)); v30 = U(r0); }
	// 105: v_mul_f32_e32 v35, v25, v29
	if (ex) { float r0 = esc_fmul(F(v25), F(v29)); v35 = U(r0); }
	// 106: v_cvt_f32_i32_e32 v42, v20
	if (ex) { v42 = U(float(int(v20))); }
	// 107: image_sample v[19:20], [v11, v19], s[40:47], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v11), F(v19))); if (ex) { v19 = U(r[0]); v20 = U(r[1]); } }
	// 108: v_mad_f32 v11, s2, v7, s53
	if (ex) { precise float r0 = F(s2) * F(v7); precise float r1 = r0 + F(s53); v11 = U(r1); }
	// 109: v_mac_f32_e64 v30, -v51, v29
	if (ex) { precise float r0 = (-F(v51)) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 111: v_mad_f32 v43, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 112: v_mad_f32 v44, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 113: v_mac_f32_e64 v35, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 114: image_sample v[17:18], v[11:12], s[64:71], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v11), F(v12))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); } }
	// 115: v_mul_f32_e32 v32, v42, v28
	if (ex) { float r0 = esc_fmul(F(v42), F(v28)); v32 = U(r0); }
	// 116: v_mul_f32_e32 v28, v43, v43
	if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v28 = U(r0); }
	// 117: v_mul_f32_e32 v30, v42, v30
	if (ex) { float r0 = esc_fmul(F(v42), F(v30)); v30 = U(r0); }
	// 118: v_mul_f32_e32 v35, v42, v35
	if (ex) { float r0 = esc_fmul(F(v42), F(v35)); v35 = U(r0); }
	// 120: v_mad_f32 v45, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 121: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 122: v_mac_f32_e32 v28, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 123: v_mul_f32_e32 v42, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v42 = U(r0); }
	// 124: v_sub_f32_e32 v46, 1.0, v28
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v28)); v46 = U(r0); }
	// 125: v_mac_f32_e32 v42, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 126: v_max_f32_e32 v47, 0, v46
	if (ex) { v47 = U(fmax_e(F(0x00000000u), F(v46))); }
	// 127: v_sqrt_f32_e32 v47, v47
	if (ex) { v47 = U(sqrt(flush(F(v47)))); }
	// 128: v_mul_f32_e32 v49, v47, v45
	if (ex) { float r0 = esc_fmul(F(v47), F(v45)); v49 = U(r0); }
	// 129: v_mul_f32_e32 v50, v47, v5
	if (ex) { float r0 = esc_fmul(F(v47), F(v5)); v50 = U(r0); }
	// 131: v_mad_f32 v4, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 132: v_sub_f32_e32 v16, 1.0, v42
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v16 = U(r0); }
	// 133: v_max_f32_e32 v16, 0, v16
	if (ex) { v16 = U(fmax_e(F(0x00000000u), F(v16))); }
	// 134: v_sqrt_f32_e32 v48, v16
	if (ex) { v48 = U(sqrt(flush(F(v16)))); }
	// 135: v_mul_f32_e32 v43, v48, v43
	if (ex) { float r0 = esc_fmul(F(v48), F(v43)); v43 = U(r0); }
	// 137: v_mad_f32 v42, 2.0, s38, v20
	if (ex) { precise float r0 = F(0x40000000u) * F(s38); precise float r1 = r0 + F(v20); v42 = U(r1); }
	// 139: v_mad_f32 v46, 2.0, vcc_lo, v20
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v20); v46 = U(r1); }
	// 140: v_mad_f32 v20, 2.0, s39, v19
	if (ex) { precise float r0 = F(0x40000000u) * F(s39); precise float r1 = r0 + F(v19); v20 = U(r1); }
	// 141: s_load_dword vcc_lo, s[56:57], 0x1fc
	s106 = ubo(22);
	// 142: v_add_f32_e32 v19, -1.0, v42
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v42)); v19 = U(r0); }
	// 144: v_mad_f32 v5, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 145: v_add_f32_e32 v20, -1.0, v20
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v20)); v20 = U(r0); }
	// 146: v_add_f32_e32 v46, -1.0, v46
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v46)); v46 = U(r0); }
	// 148: v_rcp_f32_e32 v42, vcc_lo
	if (ex) { v42 = U((1.0 / flush(F(s106)))); }
	// 149: v_mul_f32_sdwa v16, v41, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v41), F(v19)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 150: v_mad_f32 v19, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v19 = U(r1); }
	// 151: v_mul_f32_e32 v15, v48, v44
	if (ex) { float r0 = esc_fmul(F(v48), F(v44)); v15 = U(r0); }
	// 152: v_madak_f32 v41, v48, v47, 0x358637bd
	if (ex) { precise float r0 = F(v48) * F(v47); precise float r1 = r0 + F(0x358637bdu); v41 = U(r1); }
	// 153: v_mul_f32_sdwa v47, v40, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v40), F(v20)); float cl = clamp(r0, 0.0, 1.0); v47 = U(cl); }
	// 154: v_mul_f32_e32 v44, s28, v16
	if (ex) { float r0 = esc_fmul(F(s28), F(v16)); v44 = U(r0); }
	// 155: v_mul_f32_e32 v28, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v28 = U(r0); }
	// 156: v_mad_f32 v20, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v20 = U(r1); }
	// 157: s_load_dwordx2 vcc, s[56:57], 0x210
	s106 = ubo(23);
	s107 = ubo(24);
	// 158: v_mul_f32_e32 v40, s32, v47
	if (ex) { float r0 = esc_fmul(F(s32), F(v47)); v40 = U(r0); }
	// 159: v_mac_f32_e32 v49, v44, v43
	if (ex) { precise float r0 = F(v44) * F(v43); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 160: v_mac_f32_e32 v50, v44, v15
	if (ex) { precise float r0 = F(v44) * F(v15); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 161: v_mac_f32_e32 v28, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 162: v_mul_f32_e32 v43, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v43 = U(r0); }
	// 164: v_mul_f32_sdwa v42, vcc_lo, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v42)); float cl = clamp(r0, 0.0, 1.0); v42 = U(cl); }
	// 165: v_mul_f32_e32 v44, v49, v49
	if (ex) { float r0 = esc_fmul(F(v49), F(v49)); v44 = U(r0); }
	// 166: v_mul_f32_sdwa v15, v39, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v39), F(v46)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 167: v_sub_f32_e32 v45, 1.0, v28
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v28)); v45 = U(r0); }
	// 168: v_mac_f32_e32 v43, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 169: v_mul_f32_e32 v18, vcc_hi, v42
	if (ex) { float r0 = esc_fmul(F(s107), F(v42)); v18 = U(r0); }
	// 170: v_mac_f32_e32 v44, v50, v50
	if (ex) { precise float r0 = F(v50) * F(v50); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 171: v_mul_f32_e32 v39, s52, v15
	if (ex) { float r0 = esc_fmul(F(s52), F(v15)); v39 = U(r0); }
	// 172: v_max_f32_e32 v28, 0, v45
	if (ex) { v28 = U(fmax_e(F(0x00000000u), F(v45))); }
	// 173: v_sub_f32_e32 v46, 1.0, v43
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v43)); v46 = U(r0); }
	m106 = ex && (F(s62) < F(v18)); // 174: v_cmp_lt_f32_e32 vcc, s62, v18
	// 175: v_mac_f32_e32 v44, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 176: v_sqrt_f32_e32 v45, v28
	if (ex) { v45 = U(sqrt(flush(F(v28)))); }
	// 177: v_max_f32_e32 v48, 0, v46
	if (ex) { v48 = U(fmax_e(F(0x00000000u), F(v46))); }
	// 178: v_rsq_f32_e32 v44, v44
	if (ex) { v44 = U(inversesqrt(flush(F(v44)))); }
	// 179: v_sqrt_f32_e32 v42, v48
	if (ex) { v42 = U(sqrt(flush(F(v48)))); }
	// 180: v_mul_f32_e32 v28, v44, v45
	if (ex) { float r0 = esc_fmul(F(v44), F(v45)); v28 = U(r0); }
	// 181: v_mul_f32_e32 v41, v44, v41
	if (ex) { float r0 = esc_fmul(F(v44), F(v41)); v41 = U(r0); }
	// 182: v_mul_f32_e32 v44, v28, v50
	if (ex) { float r0 = esc_fmul(F(v28), F(v50)); v44 = U(r0); }
	// 183: v_mul_f32_e32 v28, v28, v49
	if (ex) { float r0 = esc_fmul(F(v28), F(v49)); v28 = U(r0); }
	// 184: v_mul_f32_e32 v19, v41, v19
	if (ex) { float r0 = esc_fmul(F(v41), F(v19)); v19 = U(r0); }
	// 185: v_mul_f32_e32 v4, v41, v4
	if (ex) { float r0 = esc_fmul(F(v41), F(v4)); v4 = U(r0); }
	// 186: v_madak_f32 v41, v45, v41, 0x358637bd
	if (ex) { precise float r0 = F(v45) * F(v41); precise float r1 = r0 + F(0x358637bdu); v41 = U(r1); }
	// 187: v_mac_f32_e32 v28, v40, v19
	if (ex) { precise float r0 = F(v40) * F(v19); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 188: v_mac_f32_e32 v44, v40, v4
	if (ex) { precise float r0 = F(v40) * F(v4); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 189: v_mul_f32_e32 v40, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v40 = U(r0); }
	// 190: v_mac_f32_e32 v40, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 191: v_mac_f32_e32 v40, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 192: v_rsq_f32_e32 v4, v40
	if (ex) { v4 = U(inversesqrt(flush(F(v40)))); }
	// 193: v_mul_f32_e32 v40, v4, v41
	if (ex) { float r0 = esc_fmul(F(v4), F(v41)); v40 = U(r0); }
	// 194: v_mul_f32_e32 v41, v4, v42
	if (ex) { float r0 = esc_fmul(F(v4), F(v42)); v41 = U(r0); }
	// 195: v_mul_f32_e32 v5, v40, v5
	if (ex) { float r0 = esc_fmul(F(v40), F(v5)); v5 = U(r0); }
	// 196: v_mul_f32_e32 v28, v41, v28
	if (ex) { float r0 = esc_fmul(F(v41), F(v28)); v28 = U(r0); }
	// 197: v_mul_f32_e32 v19, v41, v44
	if (ex) { float r0 = esc_fmul(F(v41), F(v44)); v19 = U(r0); }
	// 198: v_mul_f32_e32 v20, v40, v20
	if (ex) { float r0 = esc_fmul(F(v40), F(v20)); v20 = U(r0); }
	// 199: v_madak_f32 v4, v42, v40, 0x358637bd
	if (ex) { precise float r0 = F(v42) * F(v40); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
	// 200: v_mac_f32_e32 v28, v39, v5
	if (ex) { precise float r0 = F(v39) * F(v5); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 201: v_mac_f32_e32 v19, v39, v20
	if (ex) { precise float r0 = F(v39) * F(v20); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 202: v_mul_f32_e32 v20, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v20 = U(r0); }
	// 203: v_mac_f32_e32 v20, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 204: v_mac_f32_e32 v20, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 205: v_rsq_f32_e32 v40, v20
	if (ex) { v40 = U(inversesqrt(flush(F(v20)))); }
	// 206: v_mul_f32_e32 v39, v40, v28
	if (ex) { float r0 = esc_fmul(F(v40), F(v28)); v39 = U(r0); }
	// 207: v_mul_f32_e32 v20, v40, v19
	if (ex) { float r0 = esc_fmul(F(v40), F(v19)); v20 = U(r0); }
	// 208: v_mul_f32_e32 v19, v40, v4
	if (ex) { float r0 = esc_fmul(F(v40), F(v4)); v19 = U(r0); }
	bool c208 = subgroupAny(m106); // 209: s_cbranch_vccz 142 (por carril: de la ola, como el emulador)
	if (c208) {
		if (ex) v4 = imov(1, 1, 2); // 210: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v31 = imov(1, 1, 0); // 211: v_interp_mov_f32_e32 v31, p10, attr1.y
		// 212: v_fma_mix_f32 v33, 1.0, v38, -v36 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v36))); v33 = U(r0); }
		if (ex) v5 = imov(1, 1, 1); // 213: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 214: v_fma_mix_f32 v34, 1.0, v37, -v36 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v36))); v34 = U(r0); }
		// 215: s_load_dword vcc_lo, s[60:61], 0x2d8
		s106 = ubo(25);
		// 216: s_load_dwordx2 s[12:13], s[56:57], 0x200
		s12 = ubo(26);
		s13 = ubo(27);
		// 218: v_fma_mix_f32 v37, v0, v33, v36 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v36)); v37 = U(r0); }
		// 219: v_fma_mix_f32 v33, 1.0, v31, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v4))); v33 = U(r0); }
		// 220: v_fma_mix_f32 v36, 1.0, v31, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v4 >> 16u)))); v36 = U(r0); }
		// 221: v_fma_mix_f32 v31, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v31 = U(r0); }
		// 222: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 223: v_mac_f32_e32 v37, v34, v1
		if (ex) { precise float r0 = F(v34) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 224: s_load_dwordx2 s[14:15], s[56:57], 0x1d0
		s14 = ubo(28);
		s15 = ubo(29);
		// 225: v_fma_mix_f32 v34, v0, v36, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v4 >> 16u))); v34 = U(r0); }
		// 226: v_fma_mix_f32 v4, v0, v33, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v4)); v4 = U(r0); }
		// 227: s_load_dwordx4 s[8:11], s[56:57], 0x1c0
		s8 = ubo(30);
		s9 = ubo(31);
		s10 = ubo(32);
		// 229: v_add_f32_e32 v33, vcc_lo, v37
		if (ex) { float r0 = esc_fadd(F(s106), F(v37)); v33 = U(r0); }
		// 230: s_load_dword s63, s[56:57], 0x1f0
		s63 = ubo(33);
		// 231: v_mac_f32_e32 v34, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 232: v_mac_f32_e32 v4, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 233: v_sub_f32_e32 v31, vcc_lo, v33
		if (ex) { float r0 = esc_fsub(F(s106), F(v33)); v31 = U(r0); }
		// 234: s_load_dwordx2 vcc, s[60:61], 0x2d0
		s106 = ubo(34);
		s107 = ubo(35);
		// 236: v_add_f32_e32 v4, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v4 = U(r0); }
		// 237: v_add_f32_e32 v5, vcc_hi, v34
		if (ex) { float r0 = esc_fadd(F(s107), F(v34)); v5 = U(r0); }
		// 238: v_sub_f32_e32 v34, vcc_lo, v4
		if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v34 = U(r0); }
		// 239: s_load_dword vcc_lo, s[60:61], 0x300
		s106 = ubo(36);
		// 240: v_sub_f32_e32 v33, vcc_hi, v5
		if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v33 = U(r0); }
		// 242: v_mad_f32 v4, vcc_lo, s12, v7
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 243: v_mad_f32 v5, vcc_lo, s13, v8
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v8); v5 = U(r1); }
		// 244: s_load_dwordx2 vcc, s[56:57], 0x1e0
		s106 = ubo(37);
		s107 = ubo(38);
		// 245: v_mul_f32_e32 v36, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v36 = U(r0); }
		// 247: v_mul_f32_e32 v41, vcc_lo, v19
		if (ex) { float r0 = esc_fmul(F(s106), F(v19)); v41 = U(r0); }
		// 248: s_load_dword vcc_lo, s[56:57], 0x1d8
		s106 = ubo(39);
		// 249: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 250: v_mac_f32_e32 v36, v33, v33
		if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 251: v_mac_f32_e32 v36, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 252: v_rsq_f32_e32 v40, v36
		if (ex) { v40 = U(inversesqrt(flush(F(v36)))); }
		// 254: v_sub_f32_sdwa v36, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v36 = U(r0); }
		// 255: s_load_dword vcc_lo, s[60:61], 0x970
		s106 = ubo(40);
		// 256: v_mul_f32_e32 v38, v40, v34
		if (ex) { float r0 = esc_fmul(F(v40), F(v34)); v38 = U(r0); }
		// 257: v_mul_f32_e32 v37, v40, v31
		if (ex) { float r0 = esc_fmul(F(v40), F(v31)); v37 = U(r0); }
		// 258: v_mul_f32_e32 v40, v40, v33
		if (ex) { float r0 = esc_fmul(F(v40), F(v33)); v40 = U(r0); }
		// 259: v_rcp_f32_e32 v36, v36
		if (ex) { v36 = U((1.0 / flush(F(v36)))); }
		// 261: v_mul_f32_sdwa v31, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v31 = U(r0); }
		// 262: v_mul_f32_sdwa v33, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v33 = U(r0); }
		// 263: v_mul_f32_sdwa v34, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v34 = U(r0); }
		// 265: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 266: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 267: v_mul_f32_e32 v42, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v42 = U(r0); }
		// 268: v_mac_f32_e32 v42, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 269: v_sub_f32_e32 v42, 1.0, v42
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v42 = U(r0); }
		// 270: v_max_f32_e32 v42, 0, v42
		if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v42))); }
		// 271: v_sqrt_f32_e32 v42, v42
		if (ex) { v42 = U(sqrt(flush(F(v42)))); }
		// 272: v_mul_f32_e32 v44, v39, v42
		if (ex) { float r0 = esc_fmul(F(v39), F(v42)); v44 = U(r0); }
		// 273: v_mul_f32_e32 v45, v20, v42
		if (ex) { float r0 = esc_fmul(F(v20), F(v42)); v45 = U(r0); }
		// 274: v_madak_f32 v42, v19, v42, 0x358637bd
		if (ex) { precise float r0 = F(v19) * F(v42); precise float r1 = r0 + F(0x358637bdu); v42 = U(r1); }
		// 275: v_mac_f32_e32 v44, v4, v41
		if (ex) { precise float r0 = F(v4) * F(v41); precise float r1 = r0 + F(v44); v44 = U(r1); }
		// 276: v_mac_f32_e32 v45, v5, v41
		if (ex) { precise float r0 = F(v5) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 277: v_mul_f32_e32 v5, v44, v44
		if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v5 = U(r0); }
		// 278: v_mac_f32_e32 v5, v45, v45
		if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 279: v_mac_f32_e32 v5, v42, v42
		if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 280: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 281: v_mad_f32 v43, v42, v5, -1.0
		if (ex) { precise float r0 = F(v42) * F(v5); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
		// 282: v_mul_f32_e32 v42, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v42 = U(r0); }
		// 283: v_mad_f32 v5, vcc_hi, v43, 1.0
		if (ex) { precise float r0 = F(s107) * F(v43); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 284: v_mul_f32_e32 v41, v42, v45
		if (ex) { float r0 = esc_fmul(F(v42), F(v45)); v41 = U(r0); }
		// 285: v_mul_f32_e32 v42, v42, v44
		if (ex) { float r0 = esc_fmul(F(v42), F(v44)); v42 = U(r0); }
		// 286: v_mul_f32_e32 v43, v26, v42
		if (ex) { float r0 = esc_fmul(F(v26), F(v42)); v43 = U(r0); }
		// 287: v_mul_f32_e32 v4, v27, v42
		if (ex) { float r0 = esc_fmul(F(v27), F(v42)); v4 = U(r0); }
		// 288: v_mul_f32_e32 v42, v29, v42
		if (ex) { float r0 = esc_fmul(F(v29), F(v42)); v42 = U(r0); }
		// 289: v_mac_f32_e32 v43, v41, v35
		if (ex) { precise float r0 = F(v41) * F(v35); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 290: v_mac_f32_e32 v4, v41, v30
		if (ex) { precise float r0 = F(v41) * F(v30); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 291: v_mac_f32_e32 v42, v41, v32
		if (ex) { precise float r0 = F(v41) * F(v32); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 292: v_mac_f32_e32 v43, v5, v51
		if (ex) { precise float r0 = F(v5) * F(v51); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 293: v_mac_f32_e32 v4, v5, v25
		if (ex) { precise float r0 = F(v5) * F(v25); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 294: v_mac_f32_e32 v42, v5, v24
		if (ex) { precise float r0 = F(v5) * F(v24); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 295: v_mul_f32_e32 v5, v42, v42
		if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v5 = U(r0); }
		// 296: v_mul_f32_e32 v38, v42, v38
		if (ex) { float r0 = esc_fmul(F(v42), F(v38)); v38 = U(r0); }
		// 297: v_mac_f32_e32 v5, v43, v43
		if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 298: v_mac_f32_e32 v38, v40, v43
		if (ex) { precise float r0 = F(v40) * F(v43); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 299: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 300: v_mac_f32_e32 v38, v37, v4
		if (ex) { precise float r0 = F(v37) * F(v4); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 301: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 302: v_mul_f32_e32 v4, v5, v38
		if (ex) { float r0 = esc_fmul(F(v5), F(v38)); v4 = U(r0); }
		// 303: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 304: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 305: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 306: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 307: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 308: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 309: v_mul_f32_sdwa v5, v36, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v36), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 310: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 311: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 312: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 313: v_mul_f32_e32 v31, v31, v4
		if (ex) { float r0 = esc_fmul(F(v31), F(v4)); v31 = U(r0); }
		// 314: v_mul_f32_e32 v33, v33, v4
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); v33 = U(r0); }
		// 315: v_mul_f32_e32 v34, v34, v4
		if (ex) { float r0 = esc_fmul(F(v34), F(v4)); v34 = U(r0); }
	}
	// 316: v_mul_f32_e32 v4, v39, v29
	if (ex) { float r0 = esc_fmul(F(v39), F(v29)); v4 = U(r0); }
	// 317: v_mul_f32_e32 v5, v39, v26
	if (ex) { float r0 = esc_fmul(F(v39), F(v26)); v5 = U(r0); }
	// 318: v_mul_f32_e32 v27, v39, v27
	if (ex) { float r0 = esc_fmul(F(v39), F(v27)); v27 = U(r0); }
	m0 = ex; // 319: s_mov_b64 s[0:1], exec
	// 320: v_mad_f32 v29, v20, v32, v4
	if (ex) { precise float r0 = F(v20) * F(v32); precise float r1 = r0 + F(v4); v29 = U(r1); }
	// 321: v_mad_f32 v4, v20, v35, v5
	if (ex) { precise float r0 = F(v20) * F(v35); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 322: v_mad_f32 v5, v20, v30, v27
	if (ex) { precise float r0 = F(v20) * F(v30); precise float r1 = r0 + F(v27); v5 = U(r1); }
	// 323: v_mac_f32_e32 v29, v24, v19
	if (ex) { precise float r0 = F(v24) * F(v19); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 324: v_mac_f32_e32 v4, v51, v19
	if (ex) { precise float r0 = F(v51) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 325: v_mac_f32_e32 v5, v25, v19
	if (ex) { precise float r0 = F(v25) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 326: v_mul_f32_e32 v19, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v19 = U(r0); }
	// 327: v_mac_f32_e32 v19, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 328: v_mac_f32_e32 v19, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 329: v_rsq_f32_e32 v28, v19
	if (ex) { v28 = U(inversesqrt(flush(F(v19)))); }
	// 330: v_mul_f32_e32 v20, v28, v29
	if (ex) { float r0 = esc_fmul(F(v28), F(v29)); v20 = U(r0); }
	// 331: v_mul_f32_e32 v27, v28, v5
	if (ex) { float r0 = esc_fmul(F(v28), F(v5)); v27 = U(r0); }
	// 332: v_mul_f32_e32 v19, v28, v4
	if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v19 = U(r0); }
	// 333: v_mad_f32 v4, |v28|, |v4|, |v20|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v4)); precise float r1 = r0 + abs(F(v20)); v4 = U(r1); }
	// 334: v_mac_f32_e64 v4, |v5|, |v28|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v28)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 335: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 336: v_mul_f32_e32 v5, v4, v27
	if (ex) { float r0 = esc_fmul(F(v4), F(v27)); v5 = U(r0); }
	// 337: v_mul_f32_e32 v20, v4, v20
	if (ex) { float r0 = esc_fmul(F(v4), F(v20)); v20 = U(r0); }
	// 338: v_mul_f32_e32 v27, v4, v19
	if (ex) { float r0 = esc_fmul(F(v4), F(v19)); v27 = U(r0); }
	// 339: v_mov_b32_e32 v4, v20
	if (ex) { v4 = v20; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 340: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 342: v_cmp_le_f32_e32 vcc, 0, v20
	// 343: v_add_f32_sdwa v4, -1.0, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v27))); v4 = U(r0); }
	// 344: v_add_f32_sdwa v5, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v5 = U(r0); }
	// 345: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v27)); // 346: v_cmp_le_f32_e32 vcc, 0, v27
	// 347: v_cndmask_b32_sdwa v27, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 348: s_mov_b64 exec, s[0:1]
	// 349: v_add_f32_sdwa v5, |v24|, |v51| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v24)), abs(F(v51))); v5 = U(r0); }
	// 350: v_add_f32_sdwa v5, v5, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v5), abs(F(v25))); v5 = U(r0); }
	// 351: v_rcp_f32_e32 v20, v5
	if (ex) { v20 = U((1.0 / flush(F(v5)))); }
	// 352: v_mul_f32_e32 v5, v20, v25
	if (ex) { float r0 = esc_fmul(F(v20), F(v25)); v5 = U(r0); }
	// 353: v_mul_f32_e32 v19, v20, v24
	if (ex) { float r0 = esc_fmul(F(v20), F(v24)); v19 = U(r0); }
	// 354: v_mul_f32_e32 v25, v20, v51
	if (ex) { float r0 = esc_fmul(F(v20), F(v51)); v25 = U(r0); }
	// 355: v_mov_b32_e32 v24, v19
	if (ex) { v24 = v19; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 356: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v19)); // 358: v_cmp_le_f32_e32 vcc, 0, v19
	// 359: v_add_f32_sdwa v5, -1.0, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v25))); v5 = U(r0); }
	// 360: v_cndmask_b32_sdwa v24, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v25)); // 361: v_cmp_le_f32_e32 vcc, 0, v25
	// 362: v_add_f32_sdwa v5, -1.0, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v19))); v5 = U(r0); }
	// 363: v_cndmask_b32_sdwa v25, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 364: s_mov_b64 exec, s[0:1]
	// 370: v_fma_mix_f32 v22, 1.0, v22, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v21 >> 16u)))); v22 = U(r0); }
	// 372: image_sample v20, v[9:10], s[16:23], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v9), F(v10))); if (ex) { v20 = U(r[1]); } }
	// 373: image_sample v13, v[13:14], s[32:39], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v13), F(v14))); if (ex) { v13 = U(r[1]); } }
	// 374: v_fma_f32 v26, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 375: image_sample v[4:5], v[7:8], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 376: image_sample v10, v[11:12], s[40:47], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v11), F(v12))); if (ex) { v10 = U(r[1]); } }
	// 377: v_fma_mix_f32 v12, 1.0, v23, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v21 >> 16u)))); v12 = U(r0); }
	// 378: image_sample v19, v[7:8], s[8:15], s[48:51] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v7), F(v8))); if (ex) { v19 = U(r[0]); } }
	// 379: s_load_dword vcc_lo, s[56:57], 0x68
	s106 = ubo(41);
	// 381: v_fma_f32 v17, 0.5, v25, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v25), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 382: v_fma_f32 v25, 0.5, v27, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v27), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	// 384: image_sample v[7:9], v[7:8], s[24:31], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 385: v_interp_p1_f32_e32 v23, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 386: v_mad_f32 v11, 0x457ff000, v26, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 387: v_fma_mix_f32 v26, v0, v22, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v21 >> 16u))); v26 = U(r0); }
	// 388: v_mul_f32_e32 v14, vcc_lo, v16
	if (ex) { float r0 = esc_fmul(F(s106), F(v16)); v14 = U(r0); }
	// 389: s_load_dword vcc_lo, s[56:57], 0xd8
	s106 = ubo(42);
	if (ex) v23 = iattr(0, 2); // 390: v_interp_p2_f32_e32 v23, v1, attr0.z
	// 391: v_cvt_u32_f32_e32 v16, v11
	if (ex) { v16 = cvt_u32(F(v11)); }
	// 392: v_mac_f32_e64 v26, v12, v1 clamp
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v26); float cl = clamp(r1, 0.0, 1.0); v26 = U(cl); }
	// 393: v_fma_f32 v22, 0.5, v24, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v24), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 394: v_mad_f32 v24, 0x437f0000, v17, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 395: v_rcp_f32_e32 v23, v23
	if (ex) { v23 = U((1.0 / flush(F(v23)))); }
	// 396: v_interp_p1_f32_e32 v17, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 398: v_mul_f32_e32 v11, vcc_lo, v47
	if (ex) { float r0 = esc_fmul(F(s106), F(v47)); v11 = U(r0); }
	// 399: s_load_dword vcc_lo, s[56:57], 0x148
	s106 = ubo(43);
	// 400: s_load_dwordx4 s[64:67], s[56:57], 0x50
	s64 = ubo(44);
	s65 = ubo(45);
	s66 = ubo(46);
	// 401: v_interp_p1_f32_e32 v21, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	if (ex) v17 = iattr(0, 1); // 402: v_interp_p2_f32_e32 v17, v1, attr0.y
	// 404: v_mul_f32_e32 v0, vcc_lo, v15
	if (ex) { float r0 = esc_fmul(F(s106), F(v15)); v0 = U(r0); }
	m106 = ex && !(F(v18) <= F(s62)); // 405: v_cmp_nle_f32_sdwa vcc, v18, s62 src0_sel:DWORD src1_sel:DWORD
	// 406: v_mad_f32 v15, 0x457ff000, v25, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 407: v_mad_f32 v25, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	if (ex) v21 = iattr(0, 0); // 408: v_interp_p2_f32_e32 v21, v1, attr0.x
	// 409: v_cvt_u32_f32_sdwa v1, v24 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v24)) & 0xffu) << 16u); }
	// 410: v_cndmask_b32_e32 v12, 0, v18, vcc
	if (ex) { v12 = (m106 ? v18 : 0x00000000u); }
	// 411: s_load_dwordx2 vcc, s[56:57], 0x20
	s106 = ubo(47);
	s107 = ubo(48);
	// 412: v_cvt_u32_f32_e32 v18, v25
	if (ex) { v18 = cvt_u32(F(v25)); }
	// 414: v_mul_f32_sdwa v24, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v24 = U(r0); }
	// 415: v_mad_f32 v26, 0x437f0000, v22, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 416: v_max_f32_sdwa v22, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v22 = U(cl); }
	// 417: v_mul_f32_e32 v28, v31, v12
	if (ex) { float r0 = esc_fmul(F(v31), F(v12)); v28 = U(r0); }
	// 418: v_lshl_or_b32 v25, v18, 4, 0x8001
	if (ex) { v25 = ((v18 << (0x00000004u & 31u)) | 0x00008001u); }
	// 419: v_med3_f32 v27, 1.0, v24, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v24), F(0x00000000u)), 0.0, 1.0); v27 = U(cl); }
	// 420: v_cvt_u32_f32_e32 v18, v15
	if (ex) { v18 = cvt_u32(F(v15)); }
	// 421: v_mul_f32_e32 v15, v23, v17
	if (ex) { float r0 = esc_fmul(F(v23), F(v17)); v15 = U(r0); }
	// 422: v_mul_f32_e32 v17, v33, v12
	if (ex) { float r0 = esc_fmul(F(v33), F(v12)); v17 = U(r0); }
	// 423: v_mul_f32_e32 v21, v23, v21
	if (ex) { float r0 = esc_fmul(F(v23), F(v21)); v21 = U(r0); }
	// 424: v_mad_f32 v27, 0x41700000, v27, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v27 = U(r1); }
	// 425: v_and_b32_e32 v23, 0xfff, v18
	if (ex) { v23 = (0x00000fffu & v18); }
	// 426: v_lshlrev_b32_sdwa v24, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v24 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 427: v_and_b32_e32 v1, 0xff0080f1, v25
	if (ex) { v1 = (0xff0080f1u & v25); }
	// 428: v_mad_f32 v25, 0x41700000, v22, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 429: v_cvt_u32_f32_e32 v26, v26
	if (ex) { v26 = cvt_u32(F(v26)); }
	// 430: v_mul_f32_e32 v22, v34, v12
	if (ex) { float r0 = esc_fmul(F(v34), F(v12)); v22 = U(r0); }
	// 431: v_mad_f32 v29, -0.5, v15, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v29 = U(r1); }
	// 432: v_mul_f32_e32 v15, 0x3a83126f, v28
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v28)); v15 = U(r0); }
	// 433: v_mad_f32 v21, 0.5, v21, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 435: v_min_f32_e32 v20, v5, v20
	if (ex) { v20 = U(fmin_e(F(v5), F(v20))); }
	// 436: v_and_or_b32 v24, 0xff, v26, v24
	if (ex) { v24 = ((0x000000ffu & v26) | v24); }
	// 437: v_cvt_u32_f32_e32 v26, v27
	if (ex) { v26 = cvt_u32(F(v27)); }
	// 438: v_lshlrev_b32_e32 v27, 12, v23
	if (ex) { v27 = (v23 << (0x0000000cu & 31u)); }
	// 440: v_log_f32_sdwa v19, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v19))))); }
	// 441: v_sub_f32_e32 v20, v20, v5
	if (ex) { float r0 = esc_fsub(F(v20), F(v5)); v20 = U(r0); }
	// 442: v_cvt_u32_f32_e32 v30, v25
	if (ex) { v30 = cvt_u32(F(v25)); }
	// 443: v_max_f32_sdwa v25, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v25 = U(cl); }
	// 444: v_and_or_b32 v16, 0xfff, v16, v27
	if (ex) { v16 = ((0x00000fffu & v16) | v27); }
	// 445: v_mul_f32_e32 v19, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v19 = U(r0); }
	// 446: v_mad_f32 v14, v14, v20, v5
	if (ex) { precise float r0 = F(v14) * F(v20); precise float r1 = r0 + F(v5); v14 = U(r1); }
	// 448: v_mul_f32_e32 v28, s66, v9
	if (ex) { float r0 = esc_fmul(F(s66), F(v9)); v28 = U(r0); }
	// 449: v_mul_f32_e32 v9, s65, v8
	if (ex) { float r0 = esc_fmul(F(s65), F(v8)); v9 = U(r0); }
	// 450: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 451: v_exp_f32_sdwa v19, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v19))), 0.0, 1.0); v19 = U(cl); }
	// 452: v_min_f32_e32 v13, v13, v14
	if (ex) { v13 = U(fmin_e(F(v13), F(v14))); }
	// 453: v_log_f32_sdwa v6, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v28))))); }
	// 454: v_log_f32_sdwa v5, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v9))))); }
	// 455: s_load_dwordx2 vcc, s[60:61], 0x2a8
	s106 = ubo(49);
	s107 = ubo(50);
	// 456: v_mad_f32 v19, 0x41700000, v19, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 457: v_mul_f32_e32 v23, 0x3a83126f, v17
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v17)); v23 = U(r0); }
	// 458: v_mul_f32_e32 v17, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v17 = U(r0); }
	// 459: v_mul_f32_e32 v22, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v22 = U(r0); }
	// 461: v_mad_f32 v29, v3, vcc_hi, -v29
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v29)); v29 = U(r1); }
	// 462: v_mul_f32_e32 v3, 0x437f0000, v25
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v25)); v3 = U(r0); }
	// 463: v_mad_f32 v21, vcc_lo, v2, -v21
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 464: v_exp_f32_e32 v9, v17
	if (ex) { v9 = U(exp2(flush(F(v17)))); }
	// 465: v_mul_f32_e32 v17, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v17 = U(r0); }
	// 466: v_lshl_or_b32 v24, v26, 16, v24
	if (ex) { v24 = ((v26 << (0x00000010u & 31u)) | v24); }
	// 467: v_mul_f32_e32 v18, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v18 = U(r0); }
	// 468: v_cvt_pkrtz_f16_f32_e32 v2, v15, v23
	if (ex) { v2 = pkrtz(F(v15), F(v23)); }
	// 469: v_mul_f32_e32 v15, s64, v7
	if (ex) { float r0 = esc_fmul(F(s64), F(v7)); v15 = U(r0); }
	// 470: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 471: v_exp_f32_e32 v17, v17
	if (ex) { v17 = U(exp2(flush(F(v17)))); }
	// 472: v_cvt_pkrtz_f16_f32_e64 v22, v22, 0
	if (ex) { v22 = pkrtz(F(v22), F(0x00000000u)); }
	// 473: v_cvt_pkrtz_f16_f32_e32 v21, v21, v29
	if (ex) { v21 = pkrtz(F(v21), F(v29)); }
	// 474: v_log_f32_sdwa v15, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v15))))); }
	// 475: v_and_b32_e32 v23, 0xf0ffffff, v24
	if (ex) { v23 = (0xf0ffffffu & v24); }
	// 476: v_cvt_pk_u8_f32 v5, v18, 3, v16
	if (ex) { v5 = cvt_pk_u8(F(v18), 0x00000003u, v16); }
	// 477: v_sub_f32_e32 v16, v13, v14
	if (ex) { float r0 = esc_fsub(F(v13), F(v14)); v16 = U(r0); }
	// 478: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 479: v_mac_f32_e32 v14, v16, v11
	if (ex) { precise float r0 = F(v16) * F(v11); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 480: v_mul_f32_e32 v11, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v11 = U(r0); }
	// 481: v_exp_f32_e32 v13, v15
	if (ex) { v13 = U(exp2(flush(F(v15)))); }
	// 482: v_cvt_u32_f32_e32 v15, v19
	if (ex) { v15 = cvt_u32(F(v19)); }
	// 483: v_min_f32_e32 v10, v10, v14
	if (ex) { v10 = U(fmin_e(F(v10), F(v14))); }
	// 484: v_lshl_or_b32 v15, v15, 16, v1
	if (ex) { v15 = ((v15 << (0x00000010u & 31u)) | v1); }
	// 485: v_mul_f32_e32 v1, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v1 = U(r0); }
	// 486: v_sub_f32_e32 v10, v10, v14
	if (ex) { float r0 = esc_fsub(F(v10), F(v14)); v10 = U(r0); }
	// 487: v_and_b32_e32 v13, 0xff0f80f1, v15
	if (ex) { v13 = (0xff0f80f1u & v15); }
	// 488: v_mac_f32_e32 v14, v10, v0
	if (ex) { precise float r0 = F(v10) * F(v0); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 489: v_lshl_or_b32 v8, v30, 20, v13
	if (ex) { v8 = ((v30 << (0x00000014u & 31u)) | v13); }
	// 490: v_cvt_pk_u8_f32 v0, v3, 3, v8
	if (ex) { v0 = cvt_pk_u8(F(v3), 0x00000003u, v8); }
	// 491: v_mad_f32 v3, v14, s63, -v14
	if (ex) { precise float r0 = F(v14) * F(s63); precise float r1 = r0 + (-F(v14)); v3 = U(r1); }
	// 492: v_mac_f32_e32 v14, v3, v12
	if (ex) { precise float r0 = F(v3) * F(v12); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 493: v_mul_f32_e32 v3, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v3 = U(r0); }
	// 494: v_cvt_pk_u8_f32 v3, v3, 3, 0
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000003u, 0x00000000u); }
	// 495: v_cvt_pk_u8_f32 v3, v9, 2, v3
	if (ex) { v3 = cvt_pk_u8(F(v9), 0x00000002u, v3); }
	// 496: v_cvt_pk_u8_f32 v3, v11, 1, v3
	if (ex) { v3 = cvt_pk_u8(F(v11), 0x00000001u, v3); }
	// 497: v_cvt_pk_u8_f32 v1, v1, 0, v3
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000000u, v3); }
	ex = m58; // 498: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 499: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 500: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 501: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v23, 0u, 0u, 0u); // 502: exp mrt3 v23, off, off, off
	if (ex) mrt4 = uvec4(v21, 0u, 0u, 0u); // 503: exp mrt4 v21, v21, off, off compr
	if (ex) mrt5 = uvec4(v2, v22, 0u, 0u); // 504: exp mrt5 v2, v2, v22, v22 done compr
}
