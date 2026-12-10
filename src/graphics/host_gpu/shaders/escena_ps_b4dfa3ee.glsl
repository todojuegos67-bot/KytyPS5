// GENERADO por tools/rn/escena/gen.py desde b4dfa3ee6cfb710d (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 6: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 11: s_load_dword vcc_lo, s[56:57], 0xb8
	s106 = ubo(0);
	// 13: s_load_dwordx2 s[2:3], s[56:57], 0xc8
	s2 = ubo(1);
	s3 = ubo(2);
	// 14: s_load_dwordx2 s[62:63], s[56:57], 0x104
	s62 = ubo(3);
	s63 = ubo(4);
	// 15: s_load_dword s68, s[56:57], 0x78
	s68 = ubo(5);
	// 16: s_load_dwordx2 s[0:1], s[60:61], 0x6b4
	s0 = ubo(6);
	s1 = ubo(7);
	// 18: s_load_dwordx2 s[64:65], s[56:57], 0x1a0
	s64 = ubo(8);
	s65 = ubo(9);
	// 19: s_load_dword s66, s[56:57], 0x38
	s66 = ubo(10);
	// 20: s_load_dword s67, s[56:57], 0x130
	s67 = ubo(11);
	m58 = ex; // 21: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	if (ex) v26 = imov(1, 2, 2); // 23: v_interp_mov_f32_e32 v26, p0, attr1.z
	if (ex) v31 = imov(1, 2, 0); // 24: v_interp_mov_f32_e32 v31, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 25: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 26: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v27 = imov(1, 2, 1); // 27: v_interp_mov_f32_e32 v27, p20, attr1.z
	if (ex) v8 = imov(1, 3, 1); // 28: v_interp_mov_f32_e32 v8, p20, attr1.w
	// 29: v_fma_mix_f32 v6, 1.0, v31, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v26 >> 16u)))); v6 = U(r0); }
	if (ex) v10 = imov(3, 3, 0); // 30: v_interp_mov_f32_e32 v10, p10, attr3.w
	// 31: v_fma_mix_f32 v9, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v9 = U(r0); }
	// 32: v_fma_mix_f32 v7, 1.0, v27, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v26 >> 16u)))); v7 = U(r0); }
	// 33: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 34: v_fma_mix_f32 v16, v0, v6, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v26 >> 16u))); v16 = U(r0); }
	// 35: v_fma_mix_f32 v6, 1.0, v8, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v4))); v6 = U(r0); }
	// 36: v_fma_mix_f32 v17, v0, v9, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v4)); v17 = U(r0); }
	if (ex) v9 = imov(3, 3, 1); // 37: v_interp_mov_f32_e32 v9, p20, attr3.w
	// 38: v_fma_mix_f32 v8, 1.0, v8, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v4 >> 16u)))); v8 = U(r0); }
	// 39: v_mac_f32_e32 v16, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v7 = imov(3, 3, 2); // 40: v_interp_mov_f32_e32 v7, p0, attr3.w
	// 41: v_mac_f32_e32 v17, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v24 = imov(3, 0, 1); // 42: v_interp_mov_f32_e32 v24, p20, attr3.x
	// 44: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 45: s_load_dword vcc_lo, s[56:57], 0xf8
	s106 = ubo(12);
	// 46: v_fma_mix_f32 v11, 1.0, v10, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v7))); v11 = U(r0); }
	// 47: v_fma_mix_f32 v10, 1.0, v10, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v7 >> 16u)))); v10 = U(r0); }
	// 49: v_rcp_f32_e32 v23, vcc_lo
	if (ex) { v23 = U((1.0 / flush(F(s106)))); }
	// 50: s_load_dword vcc_lo, s[56:57], 0x68
	s106 = ubo(13);
	if (ex) v28 = imov(3, 2, 1); // 51: v_interp_mov_f32_e32 v28, p20, attr3.z
	// 52: v_fma_mix_f32 v11, v0, v11, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v7)); v11 = U(r0); }
	// 53: v_fma_mix_f32 v10, v0, v10, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v7 >> 16u))); v10 = U(r0); }
	// 55: v_rcp_f32_e32 v25, vcc_lo
	if (ex) { v25 = U((1.0 / flush(F(s106)))); }
	// 56: s_load_dword vcc_lo, s[56:57], 0x18c
	s106 = ubo(14);
	// 57: v_fma_mix_f32 v18, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v18 = U(r0); }
	// 58: image_sample v[4:6], v[16:17], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 60: v_rcp_f32_e32 v30, vcc_lo
	if (ex) { v30 = U((1.0 / flush(F(s106)))); }
	m20 = ex && (F(s0) >= F(0x00000000u)); // 61: v_cmp_ge_f32_sdwa s[20:21], s0, 0 src0_sel:DWORD src1_sel:DWORD
	// 62: v_max_f32_sdwa v13, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = U(fmax_e(F(s107), F(s2))); }
	// 63: v_mac_f32_e32 v18, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 64: v_fma_mix_f32 v8, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 65: v_fma_mix_f32 v9, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v9 = U(r0); }
	if (ex) v7 = imov(3, 1, 2); // 66: v_interp_mov_f32_e32 v7, p0, attr3.y
	// 67: v_mul_f32_sdwa v33, s64, v30 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s64), F(v30)); float cl = clamp(r0, 0.0, 1.0); v33 = U(cl); }
	if (ex) v30 = imov(3, 2, 2); // 68: v_interp_mov_f32_e32 v30, p0, attr3.z
	// 69: v_mad_f32 v20, v1, v8, v10
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v10); v20 = U(r1); }
	// 70: v_mad_f32 v19, v1, v9, v11
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v11); v19 = U(r1); }
	if (ex) v9 = imov(3, 1, 0); // 71: v_interp_mov_f32_e32 v9, p10, attr3.y
	if (ex) v8 = imov(3, 1, 1); // 72: v_interp_mov_f32_e32 v8, p20, attr3.y
	// 73: v_mul_f32_e32 v34, s65, v33
	if (ex) { float r0 = esc_fmul(F(s65), F(v33)); v34 = U(r0); }
	// 74: v_rcp_f32_e32 v15, v13
	if (ex) { v15 = U((1.0 / flush(F(v13)))); }
	// 75: image_sample v[10:11], v[19:20], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v19), F(v20))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 76: v_fma_mix_f32 v20, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v20 = U(r0); }
	// 77: v_fma_mix_f32 v19, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v19 = U(r0); }
	// 78: v_fma_mix_f32 v8, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 79: v_fma_mix_f32 v22, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v22 = U(r0); }
	if (ex) v9 = imov(3, 0, 0); // 80: v_interp_mov_f32_e32 v9, p10, attr3.x
	// 81: v_fma_mix_f32 v21, v0, v20, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v7)); v21 = U(r0); }
	// 82: v_max_f32_sdwa v20, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = U(fmax_e(F(s107), F(s62))); }
	m22 = ex && (F(s1) >= F(0x00000000u)); // 83: v_cmp_ge_f32_sdwa s[22:23], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 84: v_fma_mix_f32 v22, v0, v22, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v7 >> 16u))); v22 = U(r0); }
	if (ex) v7 = imov(3, 0, 2); // 85: v_interp_mov_f32_e32 v7, p0, attr3.x
	// 86: v_mac_f32_e32 v21, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 87: v_rcp_f32_e32 v29, v20
	if (ex) { v29 = U((1.0 / flush(F(v20)))); }
	m106 = ex && !(F(v34) <= F(s66)); // 88: v_cmp_nle_f32_sdwa vcc, v34, s66 src0_sel:DWORD src1_sel:DWORD
	// 89: v_mac_f32_e32 v22, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 90: v_fma_mix_f32 v8, 1.0, v24, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v7))); v8 = U(r0); }
	// 91: v_fma_mix_f32 v19, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v19 = U(r0); }
	// 92: v_fma_mix_f32 v20, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v20 = U(r0); }
	// 93: v_fma_mix_f32 v9, 1.0, v24, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	if (ex) v24 = imov(3, 2, 0); // 94: v_interp_mov_f32_e32 v24, p10, attr3.z
	if (ex) v41 = imov(2, 0, 2); // 95: v_interp_mov_f32_e32 v41, p0, attr2.x
	// 96: v_fma_mix_f32 v19, v0, v19, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v7)); v19 = U(r0); }
	// 97: v_fma_mix_f32 v20, v0, v20, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v7 >> 16u))); v20 = U(r0); }
	// 98: v_mul_f32_e32 v42, v18, v22
	if (ex) { float r0 = esc_fmul(F(v18), F(v22)); v42 = U(r0); }
	// 99: v_fma_mix_f32 v35, 1.0, v24, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v30))); v35 = U(r0); }
	// 100: v_fma_mix_f32 v33, 1.0, v24, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v30 >> 16u)))); v33 = U(r0); }
	// 101: v_fma_mix_f32 v24, 1.0, v28, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v30))); v24 = U(r0); }
	// 102: v_mac_f32_e32 v19, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 103: v_mac_f32_e32 v20, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 104: image_sample v[7:9], v[16:17], s[12:19], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v16), F(v17))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 105: v_fma_mix_f32 v38, v0, v35, v30 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v30)); v38 = U(r0); }
	// 106: v_fma_mix_f32 v43, v0, v33, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v33), f16tof32((v30 >> 16u))); v43 = U(r0); }
	// 107: v_fma_mix_f32 v46, 1.0, v28, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v30 >> 16u)))); v46 = U(r0); }
	// 108: v_cvt_f32_i32_e32 v30, v41
	if (ex) { v30 = U(float(int(v41))); }
	// 110: v_mad_f32 v6, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 111: v_mad_f32 v5, 2.0, s63, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 112: v_mad_f32 v36, 2.0, s68, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s68); precise float r1 = r0 + F(v4); v36 = U(r1); }
	// 113: v_mad_f32 v24, v1, v24, v38
	if (ex) { precise float r0 = F(v1) * F(v24); precise float r1 = r0 + F(v38); v24 = U(r1); }
	// 114: v_mul_f32_e32 v38, v20, v21
	if (ex) { float r0 = esc_fmul(F(v20), F(v21)); v38 = U(r0); }
	// 115: v_add_f32_e32 v4, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v4 = U(r0); }
	// 116: v_add_f32_e32 v6, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v6 = U(r0); }
	// 117: v_add_f32_e32 v35, -1.0, v36
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v36)); v35 = U(r0); }
	// 118: v_mul_f32_e32 v44, v19, v24
	if (ex) { float r0 = esc_fmul(F(v19), F(v24)); v44 = U(r0); }
	// 119: v_mad_f32 v47, v24, -v18, v38
	if (ex) { precise float r0 = F(v24) * (-F(v18)); precise float r1 = r0 + F(v38); v47 = U(r1); }
	// 120: v_mul_f32_sdwa v12, v12, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v12), F(v4)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 121: v_mul_f32_sdwa v23, v23, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v23), F(v6)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 122: v_mul_f32_sdwa v4, v25, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v25), F(v35)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 123: v_mac_f32_e64 v44, -v20, v22
	if (ex) { precise float r0 = (-F(v20)) * F(v22); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 124: v_mac_f32_e64 v42, -v19, v21
	if (ex) { precise float r0 = (-F(v19)) * F(v21); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 125: v_add_f32_e32 v12, s2, v12
	if (ex) { float r0 = esc_fadd(F(s2), F(v12)); v12 = U(r0); }
	// 126: v_add_f32_e32 v25, s62, v23
	if (ex) { float r0 = esc_fadd(F(s62), F(v23)); v25 = U(r0); }
	// 128: v_cndmask_b32_e64 v11, v11, s0, s[20:21]
	if (ex) { v11 = (m20 ? s0 : v11); }
	// 129: v_cndmask_b32_e64 v40, v10, s1, s[22:23]
	if (ex) { v40 = (m22 ? s1 : v10); }
	// 130: v_mul_f32_e32 v28, v30, v47
	if (ex) { float r0 = esc_fmul(F(v30), F(v47)); v28 = U(r0); }
	// 131: v_add_f32_sdwa v5, -1.0, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v12)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 132: v_add_f32_sdwa v6, -1.0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v25)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 133: v_mul_f32_e32 v45, v11, v4
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v45 = U(r0); }
	// 134: image_sample v[10:12], v[16:17], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v16), F(v17))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	m0 = ex && !(F(v40) <= F(s66)); // 135: v_cmp_nle_f32_sdwa s[0:1], v40, s66 src0_sel:DWORD src1_sel:DWORD
	// 136: v_mul_f32_e32 v38, v15, v5
	if (ex) { float r0 = esc_fmul(F(v15), F(v5)); v38 = U(r0); }
	// 137: v_mul_f32_e32 v33, v29, v6
	if (ex) { float r0 = esc_fmul(F(v29), F(v6)); v33 = U(r0); }
	// 138: image_sample v[4:6], v[16:17], s[44:51], s[36:39] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[3]); } }
	m4 = ex && !(F(v45) <= F(s66)); // 139: v_cmp_nle_f32_sdwa s[4:5], v45, s66 src0_sel:DWORD src1_sel:DWORD
	// 140: v_cndmask_b32_e64 v39, 0, v40, s[0:1]
	if (ex) { v39 = (m0 ? v40 : 0x00000000u); }
	// 141: v_mul_f32_e32 v29, v30, v42
	if (ex) { float r0 = esc_fmul(F(v30), F(v42)); v29 = U(r0); }
	m2 = ex && !(F(v33) <= F(s66)); // 142: v_cmp_nle_f32_sdwa s[2:3], v33, s66 src0_sel:DWORD src1_sel:DWORD
	// 143: v_mul_f32_e32 v30, v30, v44
	if (ex) { float r0 = esc_fmul(F(v30), F(v44)); v30 = U(r0); }
	// 144: v_cndmask_b32_e64 v41, 0, v45, s[4:5]
	if (ex) { v41 = (m4 ? v45 : 0x00000000u); }
	// 145: v_cndmask_b32_e32 v25, 0, v34, vcc
	if (ex) { v25 = (m106 ? v34 : 0x00000000u); }
	m106 = ex && !(F(s67) <= F(s66)); // 146: v_cmp_nle_f32_sdwa vcc, s67, s66 src0_sel:DWORD src1_sel:DWORD
	// 147: v_cndmask_b32_e64 v35, 0, v33, s[2:3]
	if (ex) { v35 = (m2 ? v33 : 0x00000000u); }
	// 148: v_mad_f32 v23, v1, v46, v43
	if (ex) { precise float r0 = F(v1) * F(v46); precise float r1 = r0 + F(v43); v23 = U(r1); }
	// 149: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 150: v_mov_b32_e32 v32, 0x3f4ccccd
	if (ex) { v32 = 0x3f4ccccdu; }
	// 151: v_cndmask_b32_sdwa v36, 0, s67, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v36 = (m106 ? s67 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s66)); // 152: v_cmp_nle_f32_sdwa vcc, v38, s66 src0_sel:DWORD src1_sel:DWORD
	// 153: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 154: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 155: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 157: v_mad_f32 v44, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 158: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 159: v_cndmask_b32_e32 v7, 0, v38, vcc
	if (ex) { v7 = (m106 ? v38 : 0x00000000u); }
	// 160: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	// 161: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 162: v_mul_f32_e32 v47, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v47 = U(r0); }
	// 163: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	m70 = ex; // 164: s_mov_b64 s[70:71], exec
	// 165: v_mac_f32_e32 v47, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 166: v_sub_f32_e32 v47, 1.0, v47
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v47)); v47 = U(r0); }
	// 167: v_max_f32_e32 v47, 0, v47
	if (ex) { v47 = U(fmax_e(F(0x00000000u), F(v47))); }
	// 168: v_sqrt_f32_e32 v47, v47
	if (ex) { v47 = U(sqrt(flush(F(v47)))); }
	ex = ex && (F(s66) < F(v45)); // 169: v_cmpx_lt_f32_e32 s66, v45
	// 171: s_load_dwordx4 s[8:11], s[56:57], 0x50
	s8 = ubo(15);
	s9 = ubo(16);
	s10 = ubo(17);
	// 172: s_load_dword vcc_lo, s[56:57], 0x6c
	s106 = ubo(18);
	// 175: image_sample v[13:15], v[16:17], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v17))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 176: v_mov_b32_e32 v32, vcc_lo
	if (ex) { v32 = s106; }
	// 177: v_mov_b32_e32 v46, s8
	if (ex) { v46 = s8; }
	// 178: v_mov_b32_e32 v43, s9
	if (ex) { v43 = s9; }
	// 179: v_mov_b32_e32 v42, s10
	if (ex) { v42 = s10; }
	// 181: v_mad_f32 v13, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v13 = U(r1); }
	// 182: v_mad_f32 v14, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v14 = U(r1); }
	// 183: v_mul_f32_e32 v37, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v37 = U(r0); }
	// 184: v_mac_f32_e32 v37, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 185: v_sub_f32_e32 v37, 1.0, v37
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v37)); v37 = U(r0); }
	// 186: v_max_f32_e32 v37, 0, v37
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v37))); }
	// 187: v_sqrt_f32_e32 v37, v37
	if (ex) { v37 = U(sqrt(flush(F(v37)))); }
	ex = m70; // 188: s_mov_b64 exec, s[70:71]
	// 189: v_sub_f32_e32 v13, v13, v44
	if (ex) { float r0 = esc_fsub(F(v13), F(v44)); v13 = U(r0); }
	// 190: v_sub_f32_e32 v14, v14, v8
	if (ex) { float r0 = esc_fsub(F(v14), F(v8)); v14 = U(r0); }
	// 191: v_sub_f32_e32 v37, v37, v47
	if (ex) { float r0 = esc_fsub(F(v37), F(v47)); v37 = U(r0); }
	// 193: v_sub_f32_e32 v43, v43, v11
	if (ex) { float r0 = esc_fsub(F(v43), F(v11)); v43 = U(r0); }
	// 194: v_sub_f32_e32 v45, v46, v10
	if (ex) { float r0 = esc_fsub(F(v46), F(v10)); v45 = U(r0); }
	// 195: v_mad_f32 v13, v41, v13, v44
	if (ex) { precise float r0 = F(v41) * F(v13); precise float r1 = r0 + F(v44); v13 = U(r1); }
	// 196: v_mad_f32 v14, v41, v14, v8
	if (ex) { precise float r0 = F(v41) * F(v14); precise float r1 = r0 + F(v8); v14 = U(r1); }
	// 197: v_mac_f32_e32 v47, v37, v41
	if (ex) { precise float r0 = F(v37) * F(v41); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 198: v_sub_f32_e32 v42, v42, v12
	if (ex) { float r0 = esc_fsub(F(v42), F(v12)); v42 = U(r0); }
	// 199: v_sub_f32_e32 v44, v15, v9
	if (ex) { float r0 = esc_fsub(F(v15), F(v9)); v44 = U(r0); }
	// 201: v_sub_f32_e32 v15, v32, v4
	if (ex) { float r0 = esc_fsub(F(v32), F(v4)); v15 = U(r0); }
	// 202: v_mul_f32_e32 v32, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v32 = U(r0); }
	// 203: v_mad_f32 v8, v41, v45, v10
	if (ex) { precise float r0 = F(v41) * F(v45); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 204: v_mad_f32 v10, v41, v43, v11
	if (ex) { precise float r0 = F(v41) * F(v43); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 205: v_mad_f32 v45, v41, v42, v12
	if (ex) { precise float r0 = F(v41) * F(v42); precise float r1 = r0 + F(v12); v45 = U(r1); }
	// 206: v_mad_f32 v11, v41, v44, v9
	if (ex) { precise float r0 = F(v41) * F(v44); precise float r1 = r0 + F(v9); v11 = U(r1); }
	// 207: v_mad_f32 v9, v14, v14, v32
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v32); v9 = U(r1); }
	// 208: v_mad_f32 v46, -v6, v41, v6
	if (ex) { precise float r0 = (-F(v6)) * F(v41); precise float r1 = r0 + F(v6); v46 = U(r1); }
	// 209: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 210: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 211: v_mov_b32_e32 v42, 0
	if (ex) { v42 = 0x00000000u; }
	// 212: v_mac_f32_e32 v9, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 213: v_mac_f32_e32 v4, v15, v41
	if (ex) { precise float r0 = F(v15) * F(v41); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 214: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 215: v_rsq_f32_e32 v43, v9
	if (ex) { v43 = U(inversesqrt(flush(F(v9)))); }
	// 216: v_mul_f32_e32 v15, v43, v13
	if (ex) { float r0 = esc_fmul(F(v43), F(v13)); v15 = U(r0); }
	// 217: v_mul_f32_e32 v14, v43, v14
	if (ex) { float r0 = esc_fmul(F(v43), F(v14)); v14 = U(r0); }
	// 218: v_mul_f32_e32 v13, v43, v47
	if (ex) { float r0 = esc_fmul(F(v43), F(v47)); v13 = U(r0); }
	ex = ex && (F(s66) < F(v40)); // 219: v_cmpx_lt_f32_e32 s66, v40
	// 221: v_mad_f32 v37, -v46, v40, v40
	if (ex) { precise float r0 = (-F(v46)) * F(v40); precise float r1 = r0 + F(v40); v37 = U(r1); }
	// 222: s_load_dwordx2 vcc, s[56:57], 0x90
	s106 = ubo(19);
	s107 = ubo(20);
	// 224: v_mad_f32 v6, vcc_hi, v4, -v4
	if (ex) { precise float r0 = F(s107) * F(v4); precise float r1 = r0 + (-F(v4)); v6 = U(r1); }
	// 225: v_mad_f32 v32, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v32 = U(r1); }
	// 226: v_mad_f32 v41, vcc_lo, v10, -v10
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + (-F(v10)); v41 = U(r1); }
	// 227: v_mad_f32 v40, vcc_lo, v45, -v45
	if (ex) { precise float r0 = F(s106) * F(v45); precise float r1 = r0 + (-F(v45)); v40 = U(r1); }
	// 228: v_mad_f32 v6, v37, v6, v4
	if (ex) { precise float r0 = F(v37) * F(v6); precise float r1 = r0 + F(v4); v6 = U(r1); }
	// 229: v_mad_f32 v32, v37, v32, v8
	if (ex) { precise float r0 = F(v37) * F(v32); precise float r1 = r0 + F(v8); v32 = U(r1); }
	// 230: v_mad_f32 v41, v37, v41, v10
	if (ex) { precise float r0 = F(v37) * F(v41); precise float r1 = r0 + F(v10); v41 = U(r1); }
	// 231: v_mad_f32 v42, v37, v40, v45
	if (ex) { precise float r0 = F(v37) * F(v40); precise float r1 = r0 + F(v45); v42 = U(r1); }
	ex = m70; // 232: s_mov_b64 exec, s[70:71]
	// 233: v_sub_f32_e32 v32, v32, v8
	if (ex) { float r0 = esc_fsub(F(v32), F(v8)); v32 = U(r0); }
	// 234: v_sub_f32_e32 v37, v41, v10
	if (ex) { float r0 = esc_fsub(F(v41), F(v10)); v37 = U(r0); }
	// 235: v_sub_f32_e32 v40, v42, v45
	if (ex) { float r0 = esc_fsub(F(v42), F(v45)); v40 = U(r0); }
	// 236: v_sub_f32_e32 v41, v6, v4
	if (ex) { float r0 = esc_fsub(F(v6), F(v4)); v41 = U(r0); }
	// 237: v_mov_b32_e32 v6, 0x3f4ccccd
	if (ex) { v6 = 0x3f4ccccdu; }
	// 238: v_mac_f32_e32 v8, v32, v39
	if (ex) { precise float r0 = F(v32) * F(v39); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 239: v_mad_f32 v44, v39, v37, v10
	if (ex) { precise float r0 = F(v39) * F(v37); precise float r1 = r0 + F(v10); v44 = U(r1); }
	// 240: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 241: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 242: v_mac_f32_e32 v45, v40, v39
	if (ex) { precise float r0 = F(v40) * F(v39); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 243: v_mac_f32_e32 v4, v41, v39
	if (ex) { precise float r0 = F(v41) * F(v39); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 244: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	ex = ex && (F(s66) < F(v38)); // 245: v_cmpx_lt_f32_e32 s66, v38
	// 247: s_load_dword vcc_lo, s[56:57], 0xbc
	s106 = ubo(21);
	// 248: s_load_dwordx4 s[0:3], s[56:57], 0xa0
	s0 = ubo(22);
	s1 = ubo(23);
	s2 = ubo(24);
	// 250: v_mov_b32_e32 v6, vcc_lo
	if (ex) { v6 = s106; }
	// 251: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 252: v_mov_b32_e32 v37, s1
	if (ex) { v37 = s1; }
	// 253: v_mov_b32_e32 v39, s2
	if (ex) { v39 = s2; }
	ex = m70; // 254: s_mov_b64 exec, s[70:71]
	m106 = m70; // 255: s_mov_b64 vcc, s[70:71]
	// 256: v_sub_f32_e32 v32, v32, v8
	if (ex) { float r0 = esc_fsub(F(v32), F(v8)); v32 = U(r0); }
	// 257: v_sub_f32_e32 v37, v37, v44
	if (ex) { float r0 = esc_fsub(F(v37), F(v44)); v37 = U(r0); }
	// 258: v_sub_f32_e32 v38, v39, v45
	if (ex) { float r0 = esc_fsub(F(v39), F(v45)); v38 = U(r0); }
	// 259: v_sub_f32_e32 v39, v6, v4
	if (ex) { float r0 = esc_fsub(F(v6), F(v4)); v39 = U(r0); }
	// 260: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 261: v_mad_f32 v40, v7, v32, v8
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 262: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 263: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 264: v_mac_f32_e64 v46, v7, -v46
	if (ex) { precise float r0 = F(v7) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 265: v_mac_f32_e32 v44, v37, v7
	if (ex) { precise float r0 = F(v37) * F(v7); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 266: v_mac_f32_e32 v45, v38, v7
	if (ex) { precise float r0 = F(v38) * F(v7); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 267: v_mac_f32_e32 v4, v39, v7
	if (ex) { precise float r0 = F(v39) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	ex = ex && (F(s66) < F(v33)); // 268: v_cmpx_lt_f32_e32 s66, v33
	// 270: s_load_dwordx4 s[0:3], s[56:57], 0xe0
	s0 = ubo(25);
	s1 = ubo(26);
	s2 = ubo(27);
	// 272: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 273: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 274: v_mov_b32_e32 v9, s2
	if (ex) { v9 = s2; }
	ex = m106; // 275: s_mov_b64 exec, vcc
	// 276: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(28);
	// 277: v_mad_f32 v12, v12, v40, -v40
	if (ex) { precise float r0 = F(v12) * F(v40); precise float r1 = r0 + (-F(v40)); v12 = U(r1); }
	// 278: v_mad_f32 v32, v32, v44, -v44
	if (ex) { precise float r0 = F(v32) * F(v44); precise float r1 = r0 + (-F(v44)); v32 = U(r1); }
	// 279: v_mad_f32 v33, v9, v45, -v45
	if (ex) { precise float r0 = F(v9) * F(v45); precise float r1 = r0 + (-F(v45)); v33 = U(r1); }
	// 280: v_sub_f32_e32 v9, 0x3f4ccccd, v4
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v4)); v9 = U(r0); }
	m106 = ex && (F(s67) > F(s66)); // 281: v_cmp_gt_f32_sdwa vcc, s67, s66 src0_sel:DWORD src1_sel:DWORD
	// 282: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 283: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 284: v_mac_f32_e32 v40, v12, v35
	if (ex) { precise float r0 = F(v12) * F(v35); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 285: v_mac_f32_e32 v44, v32, v35
	if (ex) { precise float r0 = F(v32) * F(v35); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 286: v_mac_f32_e32 v45, v33, v35
	if (ex) { precise float r0 = F(v33) * F(v35); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 287: v_mac_f32_e32 v4, v9, v35
	if (ex) { precise float r0 = F(v9) * F(v35); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 288: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 289: v_mac_f32_e64 v46, v35, -v46
	if (ex) { precise float r0 = F(v35) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 290: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(29);
	bool c290 = m106; // 291: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c290) {
		// 292: s_load_dwordx2 vcc, s[56:57], 0x128
		s106 = ubo(30);
		s107 = ubo(31);
		// 294: s_load_dword s18, s[56:57], 0x120
		s18 = ubo(32);
		// 296: v_mad_f32 v9, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v9 = U(r1); }
		// 297: v_mad_f32 v10, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v10 = U(r1); }
		// 298: image_sample v[6:8], v[16:17], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v16), F(v17))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
		// 299: v_mul_f32_sdwa v37, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v37 = U(r0); }
		// 300: image_sample v9, v[9:10], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); } }
		// 302: v_mul_f32_e32 v10, v37, v6
		if (ex) { float r0 = esc_fmul(F(v37), F(v6)); v10 = U(r0); }
		// 304: v_mul_f32_e32 v6, v37, v9
		if (ex) { float r0 = esc_fmul(F(v37), F(v9)); v6 = U(r0); }
		// 305: v_mul_f32_e32 v9, v10, v9
		if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
		// 306: v_mul_f32_e32 v7, v6, v7
		if (ex) { float r0 = esc_fmul(F(v6), F(v7)); v7 = U(r0); }
		// 307: v_mul_f32_e32 v6, v6, v8
		if (ex) { float r0 = esc_fmul(F(v6), F(v8)); v6 = U(r0); }
	}
	m106 = ex && (F(s66) < F(v34)); // 308: v_cmp_lt_f32_e32 vcc, s66, v34
	// 309: v_mul_f32_e32 v41, v9, v36
	if (ex) { float r0 = esc_fmul(F(v9), F(v36)); v41 = U(r0); }
	// 310: v_mul_f32_e32 v42, v7, v36
	if (ex) { float r0 = esc_fmul(F(v7), F(v36)); v42 = U(r0); }
	// 311: v_mul_f32_e32 v43, v6, v36
	if (ex) { float r0 = esc_fmul(F(v6), F(v36)); v43 = U(r0); }
	// 312: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 313: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 314: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	s9 = 0x3f800000u; // 315: s_mov_b32 s9, 1.0
	bool c315 = subgroupAny(m106); // 316: s_cbranch_vccz 139 (por carril: de la ola, como el emulador)
	if (c315) {
		if (ex) v34 = imov(1, 1, 2); // 317: v_interp_mov_f32_e32 v34, p0, attr1.y
		// 318: s_load_dwordx2 vcc, s[56:57], 0x190
		s106 = ubo(33);
		s107 = ubo(34);
		// 320: s_load_dword s8, s[60:61], 0x2d8
		s8 = ubo(35);
		// 321: s_load_dwordx2 s[10:11], s[56:57], 0x170
		s10 = ubo(36);
		s11 = ubo(37);
		// 322: s_load_dwordx2 s[12:13], s[56:57], 0x160
		s12 = ubo(38);
		s13 = ubo(39);
		// 323: s_load_dwordx4 s[20:23], s[56:57], 0x150
		s20 = ubo(40);
		s21 = ubo(41);
		s22 = ubo(42);
		// 324: s_load_dword s9, s[56:57], 0x180
		s9 = ubo(43);
		// 326: v_mad_f32 v6, s17, vcc_lo, v16
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v16); v6 = U(r1); }
		// 327: v_mad_f32 v7, s17, vcc_hi, v17
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v17); v7 = U(r1); }
		if (ex) v17 = imov(1, 1, 0); // 328: v_interp_mov_f32_e32 v17, p10, attr1.y
		// 329: v_fma_mix_f32 v16, 1.0, v31, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v26))); v16 = U(r0); }
		if (ex) v31 = imov(1, 1, 1); // 330: v_interp_mov_f32_e32 v31, p20, attr1.y
		// 331: s_load_dwordx2 vcc, s[60:61], 0x2d0
		s106 = ubo(44);
		s107 = ubo(45);
		// 332: image_sample v[6:7], v[6:7], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v6), F(v7))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
		// 333: v_fma_mix_f32 v37, 1.0, v17, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v34))); v37 = U(r0); }
		// 334: v_fma_mix_f32 v36, 1.0, v17, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v34 >> 16u)))); v36 = U(r0); }
		// 335: v_fma_mix_f32 v17, 1.0, v31, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v34))); v17 = U(r0); }
		// 336: v_fma_mix_f32 v31, 1.0, v31, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v34 >> 16u)))); v31 = U(r0); }
		// 337: v_fma_mix_f32 v16, v0, v16, v26 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v26)); v16 = U(r0); }
		// 338: v_fma_mix_f32 v9, v0, v37, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v34)); v9 = U(r0); }
		// 339: v_fma_mix_f32 v8, v0, v36, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v34 >> 16u))); v8 = U(r0); }
		// 340: v_fma_mix_f32 v26, 1.0, v27, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v26))); v26 = U(r0); }
		// 341: v_mul_f32_e32 v37, s10, v13
		if (ex) { float r0 = esc_fmul(F(s10), F(v13)); v37 = U(r0); }
		// 342: v_mac_f32_e32 v9, v17, v1
		if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 343: v_mac_f32_e32 v8, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 344: v_mac_f32_e32 v16, v26, v1
		if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 346: v_add_f32_e32 v17, vcc_lo, v9
		if (ex) { float r0 = esc_fadd(F(s106), F(v9)); v17 = U(r0); }
		// 347: v_add_f32_e32 v26, vcc_hi, v8
		if (ex) { float r0 = esc_fadd(F(s107), F(v8)); v26 = U(r0); }
		// 348: v_add_f32_e32 v16, s8, v16
		if (ex) { float r0 = esc_fadd(F(s8), F(v16)); v16 = U(r0); }
		// 349: v_sub_f32_e32 v36, vcc_lo, v17
		if (ex) { float r0 = esc_fsub(F(s106), F(v17)); v36 = U(r0); }
		// 350: v_sub_f32_e32 v31, vcc_hi, v26
		if (ex) { float r0 = esc_fsub(F(s107), F(v26)); v31 = U(r0); }
		// 351: v_sub_f32_e32 v34, s8, v16
		if (ex) { float r0 = esc_fsub(F(s8), F(v16)); v34 = U(r0); }
		// 352: s_load_dword vcc_lo, s[56:57], 0x168
		s106 = ubo(46);
		// 353: v_mul_f32_sdwa v26, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v26 = U(r0); }
		// 354: v_mul_f32_e32 v38, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v38 = U(r0); }
		// 356: v_sub_f32_sdwa v27, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v27 = U(r0); }
		// 357: v_mul_f32_sdwa v17, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v17 = U(r0); }
		// 358: v_mul_f32_sdwa v16, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v16 = U(r0); }
		// 359: v_mac_f32_e32 v38, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 360: v_rcp_f32_e32 v27, v27
		if (ex) { v27 = U((1.0 / flush(F(v27)))); }
		// 361: v_mac_f32_e32 v38, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 362: v_rsq_f32_e32 v38, v38
		if (ex) { v38 = U(inversesqrt(flush(F(v38)))); }
		// 363: v_mul_f32_e32 v36, v38, v36
		if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v36 = U(r0); }
		// 364: v_mul_f32_e32 v31, v38, v31
		if (ex) { float r0 = esc_fmul(F(v38), F(v31)); v31 = U(r0); }
		// 365: v_mul_f32_e32 v34, v38, v34
		if (ex) { float r0 = esc_fmul(F(v38), F(v34)); v34 = U(r0); }
		// 367: v_mad_f32 v38, 2.0, v6, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 368: v_mad_f32 v7, 2.0, v7, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
		// 369: v_mul_f32_e32 v6, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v6 = U(r0); }
		// 370: v_mac_f32_e32 v6, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 371: v_sub_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 372: v_max_f32_e32 v6, 0, v6
		if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
		// 373: v_sqrt_f32_e32 v6, v6
		if (ex) { v6 = U(sqrt(flush(F(v6)))); }
		// 374: v_mul_f32_e32 v8, v6, v15
		if (ex) { float r0 = esc_fmul(F(v6), F(v15)); v8 = U(r0); }
		// 375: v_mul_f32_e32 v9, v6, v14
		if (ex) { float r0 = esc_fmul(F(v6), F(v14)); v9 = U(r0); }
		// 376: v_madak_f32 v6, v6, v13, 0x358637bd
		if (ex) { precise float r0 = F(v6) * F(v13); precise float r1 = r0 + F(0x358637bdu); v6 = U(r1); }
		// 377: v_mac_f32_e32 v8, v38, v37
		if (ex) { precise float r0 = F(v38) * F(v37); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 378: v_mac_f32_e32 v9, v7, v37
		if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 379: v_mul_f32_e32 v37, v8, v8
		if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v37 = U(r0); }
		// 380: v_mac_f32_e32 v37, v9, v9
		if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 381: v_mac_f32_e32 v37, v6, v6
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 382: v_rsq_f32_e32 v37, v37
		if (ex) { v37 = U(inversesqrt(flush(F(v37)))); }
		// 383: v_mul_f32_e32 v39, s11, v37
		if (ex) { float r0 = esc_fmul(F(s11), F(v37)); v39 = U(r0); }
		// 384: v_mad_f32 v6, v6, v37, -1.0
		if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(0xbf800000u); v6 = U(r1); }
		// 385: v_mul_f32_e32 v37, v39, v8
		if (ex) { float r0 = esc_fmul(F(v39), F(v8)); v37 = U(r0); }
		// 386: v_mul_f32_e32 v7, v39, v9
		if (ex) { float r0 = esc_fmul(F(v39), F(v9)); v7 = U(r0); }
		// 387: v_mad_f32 v6, s11, v6, 1.0
		if (ex) { precise float r0 = F(s11) * F(v6); precise float r1 = r0 + F(0x3f800000u); v6 = U(r1); }
		// 388: v_mul_f32_e32 v39, v21, v37
		if (ex) { float r0 = esc_fmul(F(v21), F(v37)); v39 = U(r0); }
		// 389: v_mul_f32_e32 v38, v22, v37
		if (ex) { float r0 = esc_fmul(F(v22), F(v37)); v38 = U(r0); }
		// 390: v_mul_f32_e32 v8, v24, v37
		if (ex) { float r0 = esc_fmul(F(v24), F(v37)); v8 = U(r0); }
		// 391: v_mad_f32 v9, v30, v7, v39
		if (ex) { precise float r0 = F(v30) * F(v7); precise float r1 = r0 + F(v39); v9 = U(r1); }
		// 392: v_mad_f32 v10, v28, v7, v38
		if (ex) { precise float r0 = F(v28) * F(v7); precise float r1 = r0 + F(v38); v10 = U(r1); }
		// 393: v_mac_f32_e32 v8, v7, v29
		if (ex) { precise float r0 = F(v7) * F(v29); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 394: v_mac_f32_e32 v9, v6, v18
		if (ex) { precise float r0 = F(v6) * F(v18); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 395: v_mac_f32_e32 v10, v6, v19
		if (ex) { precise float r0 = F(v6) * F(v19); precise float r1 = r0 + F(v10); v10 = U(r1); }
		// 396: v_mac_f32_e32 v8, v6, v20
		if (ex) { precise float r0 = F(v6) * F(v20); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 397: v_mul_f32_e32 v6, v9, v9
		if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v6 = U(r0); }
		// 398: v_mul_f32_e32 v7, v9, v36
		if (ex) { float r0 = esc_fmul(F(v9), F(v36)); v7 = U(r0); }
		// 399: v_mac_f32_e32 v6, v10, v10
		if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 400: v_mac_f32_e32 v7, v31, v10
		if (ex) { precise float r0 = F(v31) * F(v10); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 401: v_mad_f32 v31, v8, v8, v6
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v6); v31 = U(r1); }
		// 402: v_mad_f32 v6, v8, v34, v7
		if (ex) { precise float r0 = F(v8) * F(v34); precise float r1 = r0 + F(v7); v6 = U(r1); }
		// 403: v_rsq_f32_e32 v7, v31
		if (ex) { v7 = U(inversesqrt(flush(F(v31)))); }
		// 404: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 405: v_med3_f32 v6, 1.0, |v6|, 0
		if (ex) { v6 = U(fmed3_e(F(0x3f800000u), abs(F(v6)), F(0x00000000u))); }
		// 406: v_log_f32_e32 v6, v6
		if (ex) { v6 = U(log2(flush(F(v6)))); }
		// 407: v_mul_f32_e32 v6, s12, v6
		if (ex) { float r0 = esc_fmul(F(s12), F(v6)); v6 = U(r0); }
		// 408: v_exp_f32_e32 v6, v6
		if (ex) { v6 = U(exp2(flush(F(v6)))); }
		// 409: v_add_f32_sdwa v6, -s13, -v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v6))); v6 = U(r0); }
		// 410: v_add_f32_e32 v6, 1.0, v6
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v6)); v6 = U(r0); }
		// 411: v_mul_f32_sdwa v7, v27, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v27), F(v6)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
		// 412: v_madak_f32 v6, -2.0, v7, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v7); precise float r1 = r0 + F(0x40400000u); v6 = U(r1); }
		// 413: v_mul_f32_e32 v7, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
		// 414: v_mul_f32_e32 v6, v7, v6
		if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v6 = U(r0); }
		// 415: v_mul_f32_e32 v34, v26, v6
		if (ex) { float r0 = esc_fmul(F(v26), F(v6)); v34 = U(r0); }
		// 416: v_mul_f32_e32 v36, v17, v6
		if (ex) { float r0 = esc_fmul(F(v17), F(v6)); v36 = U(r0); }
		// 417: v_mul_f32_e32 v6, v16, v6
		if (ex) { float r0 = esc_fmul(F(v16), F(v6)); v6 = U(r0); }
	}
	// 418: v_mul_f32_e32 v17, v21, v15
	if (ex) { float r0 = esc_fmul(F(v21), F(v15)); v17 = U(r0); }
	// 419: v_mul_f32_e32 v21, v22, v15
	if (ex) { float r0 = esc_fmul(F(v22), F(v15)); v21 = U(r0); }
	// 420: v_mul_f32_e32 v22, v24, v15
	if (ex) { float r0 = esc_fmul(F(v24), F(v15)); v22 = U(r0); }
	// 421: v_interp_p1_f32_e32 v16, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 422: v_interp_p1_f32_e32 v7, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 423: v_mad_f32 v15, v30, v14, v17
	if (ex) { precise float r0 = F(v30) * F(v14); precise float r1 = r0 + F(v17); v15 = U(r1); }
	// 424: v_mad_f32 v24, v28, v14, v21
	if (ex) { precise float r0 = F(v28) * F(v14); precise float r1 = r0 + F(v21); v24 = U(r1); }
	// 425: v_mac_f32_e32 v22, v14, v29
	if (ex) { precise float r0 = F(v14) * F(v29); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v16 = iattr(0, 2); // 426: v_interp_p2_f32_e32 v16, v1, attr0.z
	// 427: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 428: v_mac_f32_e32 v15, v13, v18
	if (ex) { precise float r0 = F(v13) * F(v18); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 429: v_mac_f32_e32 v24, v13, v19
	if (ex) { precise float r0 = F(v13) * F(v19); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 430: v_mac_f32_e32 v22, v13, v20
	if (ex) { precise float r0 = F(v13) * F(v20); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 431: v_rcp_f32_e32 v16, v16
	if (ex) { v16 = U((1.0 / flush(F(v16)))); }
	if (ex) v7 = iattr(0, 1); // 432: v_interp_p2_f32_e32 v7, v1, attr0.y
	// 433: v_mul_f32_e32 v21, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v21 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 434: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 435: v_mad_f32 v1, v5, s9, -v5
	if (ex) { precise float r0 = F(v5) * F(s9); precise float r1 = r0 + (-F(v5)); v1 = U(r1); }
	// 436: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(47);
	// 437: v_mul_f32_e32 v17, v16, v7
	if (ex) { float r0 = esc_fmul(F(v16), F(v7)); v17 = U(r0); }
	// 438: v_mad_f32 v13, v24, v24, v21
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v21); v13 = U(r1); }
	// 439: v_mul_f32_e32 v0, v16, v0
	if (ex) { float r0 = esc_fmul(F(v16), F(v0)); v0 = U(r0); }
	// 440: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(48);
	s1 = ubo(49);
	// 441: v_mad_f32 v7, v25, v1, v5
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v5); v7 = U(r1); }
	// 442: v_mad_f32 v1, -0.5, v17, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 443: v_mac_f32_e32 v13, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 444: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 445: v_mac_f32_e32 v41, v25, v34
	if (ex) { precise float r0 = F(v25) * F(v34); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 446: v_mac_f32_e32 v42, v25, v36
	if (ex) { precise float r0 = F(v25) * F(v36); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 448: v_mad_f32 v1, v3, s1, -v1
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 449: v_rsq_f32_e32 v9, v13
	if (ex) { v9 = U(inversesqrt(flush(F(v13)))); }
	// 450: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 451: v_mac_f32_e32 v43, v25, v6
	if (ex) { precise float r0 = F(v25) * F(v6); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 452: v_mul_f32_sdwa v6, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	m2 = ex; // 453: s_mov_b64 s[2:3], exec
	// 454: v_mul_f32_e32 v10, v9, v15
	if (ex) { float r0 = esc_fmul(F(v9), F(v15)); v10 = U(r0); }
	// 455: v_mul_f32_e32 v15, v9, v22
	if (ex) { float r0 = esc_fmul(F(v9), F(v22)); v15 = U(r0); }
	// 456: v_mul_f32_e32 v8, v9, v24
	if (ex) { float r0 = esc_fmul(F(v9), F(v24)); v8 = U(r0); }
	// 457: v_mad_f32 v2, |v9|, |v24|, |v10|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v24)); precise float r1 = r0 + abs(F(v10)); v2 = U(r1); }
	// 458: v_mac_f32_e64 v2, |v22|, |v9|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v9)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 459: v_rcp_f32_e32 v9, v2
	if (ex) { v9 = U((1.0 / flush(F(v2)))); }
	// 460: v_mul_f32_e32 v13, v9, v15
	if (ex) { float r0 = esc_fmul(F(v9), F(v15)); v13 = U(r0); }
	// 461: v_mul_f32_e32 v10, v9, v10
	if (ex) { float r0 = esc_fmul(F(v9), F(v10)); v10 = U(r0); }
	// 462: v_mul_f32_e32 v9, v9, v8
	if (ex) { float r0 = esc_fmul(F(v9), F(v8)); v9 = U(r0); }
	// 463: v_mov_b32_e32 v8, v10
	if (ex) { v8 = v10; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 464: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 466: v_cmp_le_f32_e32 vcc, 0, v10
	// 467: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 468: v_add_f32_sdwa v10, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v10 = U(r0); }
	// 469: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 470: v_cmp_le_f32_e32 vcc, 0, v9
	// 471: v_cndmask_b32_sdwa v9, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v10))) : v10); }
	ex = m2; // 472: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 473: s_bfm_b32 vcc_lo, 4, 20
	// 474: v_max_f32_sdwa v13, 0, v23 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v23)), 0.0, 1.0); v13 = U(cl); }
	// 475: v_max_f32_sdwa v14, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v14 = U(cl); }
	// 476: v_fma_f32 v9, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 477: v_log_f32_sdwa v15, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v45))))); }
	// 478: v_log_f32_sdwa v10, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v44))))); }
	// 479: v_mad_f32 v16, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 480: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 481: v_mad_f32 v17, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 482: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 483: v_add_f32_sdwa v13, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v13 = U(r0); }
	// 484: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 485: v_cvt_u32_f32_e32 v9, v14
	if (ex) { v9 = cvt_u32(F(v14)); }
	// 486: v_cvt_u32_f32_e32 v14, v17
	if (ex) { v14 = cvt_u32(F(v17)); }
	// 487: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 488: v_exp_f32_e32 v15, v15
	if (ex) { v15 = U(exp2(flush(F(v15)))); }
	// 489: v_lshl_or_b32 v23, v16, 4, 1
	if (ex) { v23 = ((v16 << (0x00000004u & 31u)) | 0x00000001u); }
	// 490: v_mul_f32_e32 v22, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v22 = U(r0); }
	// 491: v_mul_f32_e32 v16, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v16 = U(r0); }
	// 492: v_log_f32_sdwa v17, |v40| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v40))))); }
	// 493: v_add_f32_sdwa v21, v13, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v20))); v21 = U(r0); }
	// 494: v_and_b32_e32 v23, 0xfffff0ff, v23
	if (ex) { v23 = (0xfffff0ffu & v23); }
	// 495: v_and_b32_e32 v10, 0xfff, v14
	if (ex) { v10 = (0x00000fffu & v14); }
	// 496: v_mad_f32 v12, 0x457ff000, v8, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 497: v_mul_f32_e32 v7, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v7 = U(r0); }
	// 498: v_cvt_pk_u8_f32 v13, v22, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v22), 0x00000003u, 0x00000000u); }
	// 499: v_lshl_or_b32 v15, v9, 8, v23
	if (ex) { v15 = ((v9 << (0x00000008u & 31u)) | v23); }
	// 500: v_exp_f32_e32 v9, v16
	if (ex) { v9 = U(exp2(flush(F(v16)))); }
	// 501: v_mul_f32_e32 v14, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v14 = U(r0); }
	// 502: v_rcp_f32_e32 v8, v21
	if (ex) { v8 = U((1.0 / flush(F(v21)))); }
	// 503: v_max_f32_sdwa v11, 0, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v11)), 0.0, 1.0); v11 = U(cl); }
	// 504: v_or_b32_e32 v15, 0x8000, v15
	if (ex) { v15 = (0x00008000u | v15); }
	// 505: v_lshlrev_b32_e32 v10, 12, v10
	if (ex) { v10 = (v10 << (0x0000000cu & 31u)); }
	// 506: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 507: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 508: v_cvt_pk_u8_f32 v7, v7, 2, v13
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000002u, v13); }
	// 509: v_mul_f32_e32 v13, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v13 = U(r0); }
	// 510: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 511: v_mul_f32_e32 v9, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v9 = U(r0); }
	// 512: v_and_or_b32 v15, 0xff008ff1, v15, vcc_lo
	if (ex) { v15 = ((0xff008ff1u & v15) | s106); }
	// 513: v_mul_f32_e32 v11, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v11 = U(r0); }
	// 514: v_and_or_b32 v10, 0xfff, v12, v10
	if (ex) { v10 = ((0x00000fffu & v12) | v10); }
	// 515: v_mul_f32_e32 v16, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v16 = U(r0); }
	// 516: v_cvt_pk_u8_f32 v13, v13, 1, v7
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v7); }
	// 517: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 518: v_mul_f32_e32 v12, v8, v18
	if (ex) { float r0 = esc_fmul(F(v8), F(v18)); v12 = U(r0); }
	// 519: v_cvt_pk_u8_f32 v4, v11, 3, v15
	if (ex) { v4 = cvt_pk_u8(F(v11), 0x00000003u, v15); }
	// 520: v_cvt_pk_u8_f32 v7, v16, 3, v10
	if (ex) { v7 = cvt_pk_u8(F(v16), 0x00000003u, v10); }
	// 521: v_mul_f32_e32 v10, v8, v19
	if (ex) { float r0 = esc_fmul(F(v8), F(v19)); v10 = U(r0); }
	// 522: v_cvt_pk_u8_f32 v8, v14, 0, v13
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 523: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 524: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 526: v_cmp_le_f32_e32 vcc, 0, v12
	// 527: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 528: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 529: v_cmp_le_f32_e32 vcc, 0, v10
	// 530: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 531: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 532: s_mov_b64 exec, s[2:3]
	// 533: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 534: v_mul_f32_e32 v5, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v5 = U(r0); }
	// 535: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 536: v_mul_f32_e32 v3, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v3 = U(r0); }
	// 537: v_max_f32_sdwa v11, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v11 = U(cl); }
	// 538: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 539: v_mul_f32_e32 v6, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v6 = U(r0); }
	// 540: v_mad_f32 v2, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 541: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 542: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 543: v_cvt_pkrtz_f16_f32_e32 v1, v6, v5
	if (ex) { v1 = pkrtz(F(v6), F(v5)); }
	// 544: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 545: v_cvt_u32_f32_e32 v6, v2
	if (ex) { v6 = cvt_u32(F(v2)); }
	// 546: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 547: v_cvt_pkrtz_f16_f32_e64 v2, v3, 0
	if (ex) { v2 = pkrtz(F(v3), F(0x00000000u)); }
	// 548: v_lshlrev_b32_sdwa v3, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 549: v_and_or_b32 v3, 0xff, v6, v3
	if (ex) { v3 = ((0x000000ffu & v6) | v3); }
	// 550: v_lshl_or_b32 v3, v9, 16, v3
	if (ex) { v3 = ((v9 << (0x00000010u & 31u)) | v3); }
	// 551: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 552: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v8, 0u, 0u, 0u); // 553: exp mrt0 v8, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 554: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 555: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 556: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 557: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 558: exp mrt5 v1, v1, v2, v2 done compr
}
