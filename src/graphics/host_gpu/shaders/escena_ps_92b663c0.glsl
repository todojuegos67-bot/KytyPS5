// GENERADO por tools/rn/escena/gen.py desde 92b663c0e5fd53f8 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 4: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 6: s_load_dwordx2 s[2:3], s[56:57], 0x114
	s2 = ubo(0);
	s3 = ubo(1);
	// 10: s_load_dwordx2 s[62:63], s[56:57], 0xd8
	s62 = ubo(2);
	s63 = ubo(3);
	// 15: s_load_dword vcc_lo, s[56:57], 0x108
	s106 = ubo(4);
	// 16: s_load_dword s66, s[56:57], 0x88
	s66 = ubo(5);
	// 17: s_load_dword s64, s[56:57], 0x38
	s64 = ubo(6);
	// 20: s_load_dwordx2 s[0:1], s[60:61], 0x6b4
	s0 = ubo(7);
	s1 = ubo(8);
	// 21: s_load_dword s65, s[56:57], 0x140
	s65 = ubo(9);
	m58 = ex; // 22: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 23: s_wqm_b64 exec, exec
	if (ex) v7 = imov(1, 1, 2); // 24: v_interp_mov_f32_e32 v7, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 25: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v6 = imov(1, 1, 1); // 26: v_interp_mov_f32_e32 v6, p20, attr1.y
	// 27: v_max_f32_sdwa v4, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = U(fmax_e(F(s107), F(s2))); }
	if (ex) v12 = imov(3, 2, 1); // 28: v_interp_mov_f32_e32 v12, p20, attr3.z
	if (ex) v15 = imov(1, 2, 2); // 29: v_interp_mov_f32_e32 v15, p0, attr1.z
	// 30: v_fma_mix_f32 v10, 1.0, v5, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v7))); v10 = U(r0); }
	// 31: v_fma_mix_f32 v11, 1.0, v5, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v7 >> 16u)))); v11 = U(r0); }
	// 32: v_fma_mix_f32 v5, 1.0, v6, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v7))); v5 = U(r0); }
	// 33: v_fma_mix_f32 v6, 1.0, v6, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v7 >> 16u)))); v6 = U(r0); }
	if (ex) v18 = imov(1, 2, 0); // 34: v_interp_mov_f32_e32 v18, p10, attr1.z
	// 35: v_fma_mix_f32 v13, v0, v10, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v7)); v13 = U(r0); }
	// 36: v_fma_mix_f32 v14, v0, v11, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v7 >> 16u))); v14 = U(r0); }
	if (ex) v8 = imov(3, 1, 2); // 37: v_interp_mov_f32_e32 v8, p0, attr3.y
	if (ex) v10 = imov(3, 2, 2); // 38: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 39: v_fma_mix_f32 v20, 1.0, v18, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v15 >> 16u)))); v20 = U(r0); }
	// 40: v_mac_f32_e32 v13, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 41: v_mac_f32_e32 v14, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v7 = imov(3, 2, 0); // 42: v_interp_mov_f32_e32 v7, p10, attr3.z
	// 43: v_fma_mix_f32 v16, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v16 = U(r0); }
	if (ex) v12 = imov(1, 2, 1); // 44: v_interp_mov_f32_e32 v12, p20, attr1.z
	// 45: v_fma_mix_f32 v22, 1.0, v18, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v15))); v22 = U(r0); }
	if (ex) v18 = imov(3, 0, 0); // 46: v_interp_mov_f32_e32 v18, p10, attr3.x
	// 47: v_fma_mix_f32 v17, 1.0, v7, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v10))); v17 = U(r0); }
	// 48: image_sample v21, v[13:14], s[44:51], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v21 = U(r[0]); } }
	// 49: v_fma_mix_f32 v19, 1.0, v12, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v15 >> 16u)))); v19 = U(r0); }
	// 50: v_rcp_f32_e32 v9, vcc_lo
	if (ex) { v9 = U((1.0 / flush(F(s106)))); }
	// 51: s_load_dword vcc_lo, s[56:57], 0xc8
	s106 = ubo(10);
	// 52: v_fma_mix_f32 v10, v0, v17, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v10)); v10 = U(r0); }
	// 54: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 55: v_rcp_f32_e32 v7, v4
	if (ex) { v7 = U((1.0 / flush(F(v4)))); }
	// 56: image_sample v[4:6], v[13:14], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	if (ex) v35 = imov(1, 3, 2); // 57: v_interp_mov_f32_e32 v35, p0, attr1.w
	// 58: v_mac_f32_e32 v10, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	if (ex) v37 = imov(1, 3, 0); // 59: v_interp_mov_f32_e32 v37, p10, attr1.w
	// 60: v_fma_mix_f32 v16, 1.0, v12, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v15))); v16 = U(r0); }
	if (ex) v12 = imov(3, 0, 2); // 61: v_interp_mov_f32_e32 v12, p0, attr3.x
	if (ex) v40 = imov(1, 3, 1); // 62: v_interp_mov_f32_e32 v40, p20, attr1.w
	// 63: v_fma_mix_f32 v43, v0, v22, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v15)); v43 = U(r0); }
	// 64: v_fma_mix_f32 v15, v0, v20, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v15 >> 16u))); v15 = U(r0); }
	if (ex) v20 = imov(3, 0, 1); // 65: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 66: v_fma_mix_f32 v23, 1.0, v18, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v12 >> 16u)))); v23 = U(r0); }
	// 67: v_fma_mix_f32 v22, 1.0, v18, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v12))); v22 = U(r0); }
	if (ex) v18 = imov(3, 1, 1); // 68: v_interp_mov_f32_e32 v18, p20, attr3.y
	// 69: v_mac_f32_e32 v43, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 70: s_load_dword vcc_lo, s[56:57], 0x78
	s106 = ubo(11);
	// 71: v_mac_f32_e32 v15, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 72: v_fma_mix_f32 v19, 1.0, v20, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v12))); v19 = U(r0); }
	// 73: v_fma_mix_f32 v16, v0, v22, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v12)); v16 = U(r0); }
	// 74: v_fma_mix_f32 v22, v0, v23, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v12 >> 16u))); v22 = U(r0); }
	// 75: v_fma_mix_f32 v23, 1.0, v18, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v8 >> 16u)))); v23 = U(r0); }
	// 76: v_fma_mix_f32 v20, 1.0, v20, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v12 >> 16u)))); v20 = U(r0); }
	if (ex) v12 = imov(3, 1, 0); // 77: v_interp_mov_f32_e32 v12, p10, attr3.y
	// 78: v_mac_f32_e32 v16, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 80: v_rcp_f32_e32 v17, vcc_lo
	if (ex) { v17 = U((1.0 / flush(F(s106)))); }
	m22 = ex && (F(s0) >= F(0x00000000u)); // 81: v_cmp_ge_f32_sdwa s[22:23], s0, 0 src0_sel:DWORD src1_sel:DWORD
	m20 = ex && (F(s1) >= F(0x00000000u)); // 82: v_cmp_ge_f32_sdwa s[20:21], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 83: v_fma_mix_f32 v24, 1.0, v12, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v8 >> 16u)))); v24 = U(r0); }
	// 84: v_mul_f32_e32 v33, v43, v16
	if (ex) { float r0 = esc_fmul(F(v43), F(v16)); v33 = U(r0); }
	// 85: v_mad_f32 v20, v1, v20, v22
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v22); v20 = U(r1); }
	// 86: v_fma_mix_f32 v22, 1.0, v12, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v8))); v22 = U(r0); }
	// 87: v_fma_mix_f32 v42, 1.0, v40, -v35 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v40), (-f16tof32(v35))); v42 = U(r0); }
	// 88: v_fma_mix_f32 v19, v0, v24, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v8 >> 16u))); v19 = U(r0); }
	// 89: v_fma_mix_f32 v40, 1.0, v40, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v40 >> 16u)), (-f16tof32((v35 >> 16u)))); v40 = U(r0); }
	// 90: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 91: v_fma_mix_f32 v41, v0, v22, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v8)); v41 = U(r0); }
	// 92: v_fma_mix_f32 v8, 1.0, v18, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v8))); v8 = U(r0); }
	// 93: v_mac_f32_e32 v19, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 94: v_max_f32_sdwa v23, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = U(fmax_e(F(s107), F(s62))); }
	// 95: v_fma_mix_f32 v22, 1.0, v37, -v35 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v35))); v22 = U(r0); }
	// 96: v_fma_mix_f32 v37, 1.0, v37, -v35 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v35 >> 16u)))); v37 = U(r0); }
	// 97: s_load_dwordx2 vcc, s[56:57], 0x50
	s106 = ubo(12);
	s107 = ubo(13);
	// 98: image_sample v[38:39], [v19, v10], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v10))); if (ex) { v38 = U(r[0]); v39 = U(r[1]); } }
	// 99: v_rcp_f32_e32 v12, v23
	if (ex) { v12 = U((1.0 / flush(F(v23)))); }
	// 100: v_mul_f32_e32 v10, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v10 = U(r0); }
	if (ex) v19 = imov(2, 0, 2); // 101: v_interp_mov_f32_e32 v19, p0, attr2.x
	// 103: v_mad_f32 v6, 2.0, s63, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 104: v_mad_f32 v25, 2.0, s66, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s66); precise float r1 = r0 + F(v4); v25 = U(r1); }
	// 105: v_mad_f32 v24, 2.0, s3, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v5); v24 = U(r1); }
	// 107: v_sub_f32_sdwa v36, vcc_lo, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s106), F(s107)); v36 = U(r0); }
	// 108: v_mad_f32 v18, v1, v8, v41
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v41); v18 = U(r1); }
	// 109: v_add_f32_e32 v29, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v29 = U(r0); }
	// 110: image_sample v[4:6], v[13:14], s[12:19], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 111: v_add_f32_e32 v26, -1.0, v25
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v25)); v26 = U(r0); }
	// 112: v_add_f32_e32 v24, -1.0, v24
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v24)); v24 = U(r0); }
	// 113: v_fma_mix_f32 v41, v0, v22, v35 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v35)); v41 = U(r0); }
	// 114: v_mul_f32_sdwa v23, v11, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v29)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 115: v_fma_mix_f32 v22, v0, v37, v35 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v35 >> 16u))); v22 = U(r0); }
	// 116: v_mul_f32_sdwa v34, v17, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v17), F(v26)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 117: v_mul_f32_sdwa v25, v9, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v9), F(v24)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	// 118: v_mad_f32 v17, v1, v42, v41
	if (ex) { precise float r0 = F(v1) * F(v42); precise float r1 = r0 + F(v41); v17 = U(r1); }
	// 119: v_add_f32_e32 v26, s62, v23
	if (ex) { float r0 = esc_fadd(F(s62), F(v23)); v26 = U(r0); }
	// 120: v_mac_f32_e32 v22, v40, v1
	if (ex) { precise float r0 = F(v40) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 121: v_rcp_f32_e32 v36, v36
	if (ex) { v36 = U((1.0 / flush(F(v36)))); }
	// 122: v_add_f32_e32 v25, s2, v25
	if (ex) { float r0 = esc_fadd(F(s2), F(v25)); v25 = U(r0); }
	// 123: v_cvt_f32_i32_e32 v37, v19
	if (ex) { v37 = U(float(int(v19))); }
	// 124: v_add_f32_sdwa v24, -1.0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v26)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 125: v_mac_f32_e64 v33, -v15, v22
	if (ex) { precise float r0 = (-F(v15)) * F(v22); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 126: v_mul_f32_e32 v19, v17, v22
	if (ex) { float r0 = esc_fmul(F(v17), F(v22)); v19 = U(r0); }
	// 127: v_add_f32_sdwa v25, -1.0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v25)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	// 128: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 129: v_mul_f32_e32 v29, v12, v24
	if (ex) { float r0 = esc_fmul(F(v12), F(v24)); v29 = U(r0); }
	// 130: v_mad_f32 v24, v16, -v17, v10
	if (ex) { precise float r0 = F(v16) * (-F(v17)); precise float r1 = r0 + F(v10); v24 = U(r1); }
	// 131: v_mac_f32_e64 v19, -v43, v20
	if (ex) { precise float r0 = (-F(v43)) * F(v20); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 132: v_mul_f32_e32 v26, v7, v25
	if (ex) { float r0 = esc_fmul(F(v7), F(v25)); v26 = U(r0); }
	// 133: image_sample v[7:9], v[13:14], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 134: v_mul_f32_e32 v25, v37, v33
	if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v25 = U(r0); }
	// 135: v_mul_f32_e32 v23, v37, v24
	if (ex) { float r0 = esc_fmul(F(v37), F(v24)); v23 = U(r0); }
	// 136: v_mul_f32_e32 v24, v37, v19
	if (ex) { float r0 = esc_fmul(F(v37), F(v19)); v24 = U(r0); }
	// 137: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 138: v_mov_b32_e32 v37, 0x3f4ccccd
	if (ex) { v37 = 0x3f4ccccdu; }
	// 139: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 140: v_mov_b32_e32 v31, 1.0
	if (ex) { v31 = 0x3f800000u; }
	// 141: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 142: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	m68 = ex; // 143: s_mov_b64 s[68:69], exec
	// 145: v_cndmask_b32_e64 v11, v39, s0, s[22:23]
	if (ex) { v11 = (m22 ? s0 : v39); }
	// 146: v_cndmask_b32_e64 v33, v38, s1, s[20:21]
	if (ex) { v33 = (m20 ? s1 : v38); }
	// 147: v_mul_f32_e32 v10, v11, v34
	if (ex) { float r0 = esc_fmul(F(v11), F(v34)); v10 = U(r0); }
	// 148: v_subrev_f32_e32 v11, vcc_hi, v21
	if (ex) { float r0 = esc_fsub(F(v21), F(s107)); v11 = U(r0); }
	m106 = ex && !(F(v29) <= F(s64)); // 149: v_cmp_nle_f32_sdwa vcc, v29, s64 src0_sel:DWORD src1_sel:DWORD
	// 151: v_mad_f32 v39, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v39 = U(r1); }
	// 152: v_mad_f32 v40, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 153: v_cndmask_b32_e32 v19, 0, v29, vcc
	if (ex) { v19 = (m106 ? v29 : 0x00000000u); }
	m106 = ex && !(F(s65) <= F(s64)); // 154: v_cmp_nle_f32_sdwa vcc, s65, s64 src0_sel:DWORD src1_sel:DWORD
	// 155: v_mul_f32_e32 v42, v36, v11
	if (ex) { float r0 = esc_fmul(F(v36), F(v11)); v42 = U(r0); }
	// 156: v_mul_f32_e32 v4, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v4 = U(r0); }
	// 157: v_cndmask_b32_sdwa v21, 0, s65, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? s65 : 0x00000000u); }
	m106 = ex && !(F(v26) <= F(s64)); // 158: v_cmp_nle_f32_sdwa vcc, v26, s64 src0_sel:DWORD src1_sel:DWORD
	// 159: v_mac_f32_e32 v4, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 160: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 161: v_max_f32_e32 v11, 0, v4
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 162: v_cndmask_b32_e32 v4, 0, v26, vcc
	if (ex) { v4 = (m106 ? v26 : 0x00000000u); }
	m106 = ex && !(F(v33) <= F(s64)); // 163: v_cmp_nle_f32_sdwa vcc, v33, s64 src0_sel:DWORD src1_sel:DWORD
	// 164: v_sqrt_f32_e32 v41, v11
	if (ex) { v41 = U(sqrt(flush(F(v11)))); }
	// 165: v_cndmask_b32_e32 v34, 0, v33, vcc
	if (ex) { v34 = (m106 ? v33 : 0x00000000u); }
	m106 = ex && !(F(v10) <= F(s64)); // 166: v_cmp_nle_f32_sdwa vcc, v10, s64 src0_sel:DWORD src1_sel:DWORD
	// 167: v_cndmask_b32_e32 v38, 0, v10, vcc
	if (ex) { v38 = (m106 ? v10 : 0x00000000u); }
	ex = ex && (F(s64) < F(v10)); // 168: v_cmpx_lt_f32_e32 s64, v10
	// 170: s_load_dwordx4 s[8:11], s[56:57], 0x60
	s8 = ubo(14);
	s9 = ubo(15);
	s10 = ubo(16);
	// 171: s_load_dword vcc_lo, s[56:57], 0x7c
	s106 = ubo(17);
	// 174: image_sample v[10:12], v[13:14], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 175: v_mov_b32_e32 v37, vcc_lo
	if (ex) { v37 = s106; }
	// 176: v_mov_b32_e32 v31, s8
	if (ex) { v31 = s8; }
	// 177: v_mov_b32_e32 v28, s9
	if (ex) { v28 = s9; }
	// 178: v_mov_b32_e32 v35, s10
	if (ex) { v35 = s10; }
	// 180: v_mad_f32 v27, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 181: v_mad_f32 v30, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 182: v_mul_f32_e32 v10, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v10 = U(r0); }
	// 183: v_mac_f32_e32 v10, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 184: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 185: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 186: v_sqrt_f32_e32 v32, v10
	if (ex) { v32 = U(sqrt(flush(F(v10)))); }
	ex = m68; // 187: s_mov_b64 exec, s[68:69]
	// 188: v_sub_f32_e32 v11, v27, v39
	if (ex) { float r0 = esc_fsub(F(v27), F(v39)); v11 = U(r0); }
	// 189: v_sub_f32_e32 v27, v30, v40
	if (ex) { float r0 = esc_fsub(F(v30), F(v40)); v27 = U(r0); }
	// 190: v_sub_f32_e32 v30, v32, v41
	if (ex) { float r0 = esc_fsub(F(v32), F(v41)); v30 = U(r0); }
	// 192: v_sub_f32_e32 v10, v31, v7
	if (ex) { float r0 = esc_fsub(F(v31), F(v7)); v10 = U(r0); }
	// 193: v_sub_f32_e32 v28, v28, v8
	if (ex) { float r0 = esc_fsub(F(v28), F(v8)); v28 = U(r0); }
	// 194: v_mac_f32_e32 v39, v11, v38
	if (ex) { precise float r0 = F(v11) * F(v38); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 195: v_mac_f32_e32 v40, v27, v38
	if (ex) { precise float r0 = F(v27) * F(v38); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 196: v_mac_f32_e32 v41, v30, v38
	if (ex) { precise float r0 = F(v30) * F(v38); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 197: v_sub_f32_e32 v32, v35, v9
	if (ex) { float r0 = esc_fsub(F(v35), F(v9)); v32 = U(r0); }
	// 198: v_sub_f32_e32 v12, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v12 = U(r0); }
	// 199: v_mul_f32_e32 v11, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v11 = U(r0); }
	// 200: v_sub_f32_e32 v31, v37, v42
	if (ex) { float r0 = esc_fsub(F(v37), F(v42)); v31 = U(r0); }
	// 201: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 202: v_mac_f32_e32 v7, v10, v38
	if (ex) { precise float r0 = F(v10) * F(v38); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 203: v_mad_f32 v10, v38, v32, v9
	if (ex) { precise float r0 = F(v38) * F(v32); precise float r1 = r0 + F(v9); v10 = U(r1); }
	// 204: v_mac_f32_e32 v11, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 205: v_mad_f32 v9, v38, v12, v6
	if (ex) { precise float r0 = F(v38) * F(v12); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 206: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 207: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 208: v_mac_f32_e32 v8, v28, v38
	if (ex) { precise float r0 = F(v28) * F(v38); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 209: v_mac_f32_e32 v11, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 210: v_mac_f32_e32 v42, v31, v38
	if (ex) { precise float r0 = F(v31) * F(v38); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 211: v_mov_b32_e32 v31, 1.0
	if (ex) { v31 = 0x3f800000u; }
	// 212: v_rsq_f32_e32 v36, v11
	if (ex) { v36 = U(inversesqrt(flush(F(v11)))); }
	// 213: v_mul_f32_e32 v28, v36, v39
	if (ex) { float r0 = esc_fmul(F(v36), F(v39)); v28 = U(r0); }
	// 214: v_mul_f32_e32 v27, v36, v40
	if (ex) { float r0 = esc_fmul(F(v36), F(v40)); v27 = U(r0); }
	// 215: v_mul_f32_e32 v11, v36, v41
	if (ex) { float r0 = esc_fmul(F(v36), F(v41)); v11 = U(r0); }
	ex = ex && (F(s64) < F(v33)); // 216: v_cmpx_lt_f32_e32 s64, v33
	// 218: s_load_dwordx2 vcc, s[56:57], 0xa0
	s106 = ubo(18);
	s107 = ubo(19);
	// 220: v_mad_f32 v12, vcc_hi, v42, -v42
	if (ex) { precise float r0 = F(s107) * F(v42); precise float r1 = r0 + (-F(v42)); v12 = U(r1); }
	// 221: v_mad_f32 v31, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v31 = U(r1); }
	// 222: v_mad_f32 v32, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v32 = U(r1); }
	// 223: v_mad_f32 v30, vcc_lo, v10, -v10
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + (-F(v10)); v30 = U(r1); }
	// 224: v_mad_f32 v12, v33, v12, v42
	if (ex) { precise float r0 = F(v33) * F(v12); precise float r1 = r0 + F(v42); v12 = U(r1); }
	// 225: v_mad_f32 v31, v33, v31, v7
	if (ex) { precise float r0 = F(v33) * F(v31); precise float r1 = r0 + F(v7); v31 = U(r1); }
	// 226: v_mad_f32 v32, v33, v32, v8
	if (ex) { precise float r0 = F(v33) * F(v32); precise float r1 = r0 + F(v8); v32 = U(r1); }
	// 227: v_mad_f32 v35, v33, v30, v10
	if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v10); v35 = U(r1); }
	ex = m68; // 228: s_mov_b64 exec, s[68:69]
	// 229: v_sub_f32_e32 v30, v31, v7
	if (ex) { float r0 = esc_fsub(F(v31), F(v7)); v30 = U(r0); }
	// 230: v_sub_f32_e32 v31, v32, v8
	if (ex) { float r0 = esc_fsub(F(v32), F(v8)); v31 = U(r0); }
	// 231: v_sub_f32_e32 v32, v35, v10
	if (ex) { float r0 = esc_fsub(F(v35), F(v10)); v32 = U(r0); }
	// 232: v_sub_f32_e32 v33, v12, v42
	if (ex) { float r0 = esc_fsub(F(v12), F(v42)); v33 = U(r0); }
	// 233: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 234: v_mac_f32_e32 v7, v30, v34
	if (ex) { precise float r0 = F(v30) * F(v34); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 235: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 236: v_mac_f32_e32 v8, v31, v34
	if (ex) { precise float r0 = F(v31) * F(v34); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 237: v_mad_f32 v6, v34, v33, v42
	if (ex) { precise float r0 = F(v34) * F(v33); precise float r1 = r0 + F(v42); v6 = U(r1); }
	// 238: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 239: v_mac_f32_e32 v10, v32, v34
	if (ex) { precise float r0 = F(v32) * F(v34); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 240: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	ex = ex && (F(s64) < F(v29)); // 241: v_cmpx_lt_f32_e32 s64, v29
	// 243: s_load_dword vcc_lo, s[56:57], 0xcc
	s106 = ubo(20);
	// 244: s_load_dwordx4 s[0:3], s[56:57], 0xb0
	s0 = ubo(21);
	s1 = ubo(22);
	s2 = ubo(23);
	// 246: v_mov_b32_e32 v12, vcc_lo
	if (ex) { v12 = s106; }
	// 247: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 248: v_mov_b32_e32 v30, s1
	if (ex) { v30 = s1; }
	// 249: v_mov_b32_e32 v31, s2
	if (ex) { v31 = s2; }
	ex = m68; // 250: s_mov_b64 exec, s[68:69]
	m106 = m68; // 251: s_mov_b64 vcc, s[68:69]
	// 252: v_sub_f32_e32 v29, v32, v7
	if (ex) { float r0 = esc_fsub(F(v32), F(v7)); v29 = U(r0); }
	// 253: v_sub_f32_e32 v30, v30, v8
	if (ex) { float r0 = esc_fsub(F(v30), F(v8)); v30 = U(r0); }
	// 254: v_sub_f32_e32 v31, v31, v10
	if (ex) { float r0 = esc_fsub(F(v31), F(v10)); v31 = U(r0); }
	// 255: v_sub_f32_e32 v32, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v32 = U(r0); }
	// 256: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 257: v_mad_f32 v33, v19, v29, v7
	if (ex) { precise float r0 = F(v19) * F(v29); precise float r1 = r0 + F(v7); v33 = U(r1); }
	// 258: v_mad_f32 v30, v19, v30, v8
	if (ex) { precise float r0 = F(v19) * F(v30); precise float r1 = r0 + F(v8); v30 = U(r1); }
	// 259: v_mad_f32 v31, v19, v31, v10
	if (ex) { precise float r0 = F(v19) * F(v31); precise float r1 = r0 + F(v10); v31 = U(r1); }
	// 260: v_mad_f32 v10, v19, v32, v6
	if (ex) { precise float r0 = F(v19) * F(v32); precise float r1 = r0 + F(v6); v10 = U(r1); }
	// 261: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 262: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	ex = ex && (F(s64) < F(v26)); // 263: v_cmpx_lt_f32_e32 s64, v26
	// 265: s_load_dwordx4 s[0:3], s[56:57], 0xf0
	s0 = ubo(24);
	s1 = ubo(25);
	s2 = ubo(26);
	// 267: v_mov_b32_e32 v12, s0
	if (ex) { v12 = s0; }
	// 268: v_mov_b32_e32 v29, s1
	if (ex) { v29 = s1; }
	// 269: v_mov_b32_e32 v6, s2
	if (ex) { v6 = s2; }
	ex = m106; // 270: s_mov_b64 exec, vcc
	// 271: v_sub_f32_e32 v12, v12, v33
	if (ex) { float r0 = esc_fsub(F(v12), F(v33)); v12 = U(r0); }
	// 272: v_sub_f32_e32 v26, v29, v30
	if (ex) { float r0 = esc_fsub(F(v29), F(v30)); v26 = U(r0); }
	// 273: v_sub_f32_e32 v29, v6, v31
	if (ex) { float r0 = esc_fsub(F(v6), F(v31)); v29 = U(r0); }
	// 274: v_sub_f32_e32 v6, 0x3f4ccccd, v10
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v10)); v6 = U(r0); }
	m106 = ex && (F(s65) > F(s64)); // 275: v_cmp_gt_f32_sdwa vcc, s65, s64 src0_sel:DWORD src1_sel:DWORD
	// 276: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 277: v_mac_f32_e32 v33, v12, v4
	if (ex) { precise float r0 = F(v12) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 278: v_mac_f32_e32 v30, v26, v4
	if (ex) { precise float r0 = F(v26) * F(v4); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 279: v_mac_f32_e32 v31, v29, v4
	if (ex) { precise float r0 = F(v29) * F(v4); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 280: v_mac_f32_e32 v10, v6, v4
	if (ex) { precise float r0 = F(v6) * F(v4); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 281: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 282: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	bool c282 = m106; // 283: s_cbranch_vccz 30 (uniforme: vcc de dos escalares)
	if (c282) {
		// 284: s_load_dword s0, s[60:61], 0x300
		s0 = ubo(27);
		// 285: s_load_dwordx2 vcc, s[56:57], 0x138
		s106 = ubo(28);
		s107 = ubo(29);
		// 287: v_mad_f32 v7, s0, vcc_lo, v13
		if (ex) { precise float r0 = F(s0) * F(s106); precise float r1 = r0 + F(v13); v7 = U(r1); }
		// 288: v_mad_f32 v8, s0, vcc_hi, v14
		if (ex) { precise float r0 = F(s0) * F(s107); precise float r1 = r0 + F(v14); v8 = U(r1); }
		// 291: image_sample v[4:6], v[13:14], s[16:23], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 292: s_load_dword s2, s[60:61], 0x970
		s2 = ubo(30);
		// 293: s_load_dword s1, s[56:57], 0x130
		s1 = ubo(31);
		// 294: image_sample v7, v[7:8], s[24:31], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 296: v_mul_f32_sdwa v8, s2, s1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s2), F(s1)); v8 = U(r0); }
		// 298: v_mul_f32_e32 v4, v8, v4
		if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v4 = U(r0); }
		// 300: v_mul_f32_e32 v8, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v8 = U(r0); }
		// 301: v_mul_f32_e32 v7, v4, v7
		if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v7 = U(r0); }
		// 302: v_mul_f32_e32 v4, v8, v5
		if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v4 = U(r0); }
		// 303: v_mul_f32_e32 v6, v8, v6
		if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v6 = U(r0); }
	}
	// 304: v_mul_f32_e32 v8, v22, v28
	if (ex) { float r0 = esc_fmul(F(v22), F(v28)); v8 = U(r0); }
	// 305: v_mul_f32_e32 v22, v16, v28
	if (ex) { float r0 = esc_fmul(F(v16), F(v28)); v22 = U(r0); }
	// 306: v_mul_f32_e32 v19, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v19 = U(r0); }
	// 307: v_interp_p1_f32_e32 v14, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 308: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 309: v_mad_f32 v13, v23, v27, v8
	if (ex) { precise float r0 = F(v23) * F(v27); precise float r1 = r0 + F(v8); v13 = U(r1); }
	// 310: v_mac_f32_e32 v22, v27, v24
	if (ex) { precise float r0 = F(v27) * F(v24); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 311: v_mad_f32 v23, v25, v27, v19
	if (ex) { precise float r0 = F(v25) * F(v27); precise float r1 = r0 + F(v19); v23 = U(r1); }
	if (ex) v14 = iattr(0, 2); // 312: v_interp_p2_f32_e32 v14, v1, attr0.z
	// 313: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 314: v_mac_f32_e32 v13, v11, v43
	if (ex) { precise float r0 = F(v11) * F(v43); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 315: v_mac_f32_e32 v22, v11, v15
	if (ex) { precise float r0 = F(v11) * F(v15); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 316: v_mac_f32_e32 v23, v11, v17
	if (ex) { precise float r0 = F(v11) * F(v17); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 317: v_rcp_f32_e32 v14, v14
	if (ex) { v14 = U((1.0 / flush(F(v14)))); }
	if (ex) v5 = iattr(0, 1); // 318: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 319: v_mul_f32_e32 v19, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v19 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 320: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 321: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(32);
	// 322: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(33);
	s1 = ubo(34);
	// 323: v_mul_f32_e32 v5, v14, v5
	if (ex) { float r0 = esc_fmul(F(v14), F(v5)); v5 = U(r0); }
	// 324: v_mad_f32 v8, v22, v22, v19
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v19); v8 = U(r1); }
	// 325: v_mul_f32_e32 v20, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v20 = U(r0); }
	// 327: v_mul_f32_sdwa v1, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 328: v_mul_f32_e32 v0, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v0 = U(r0); }
	// 329: v_mad_f32 v24, -0.5, v5, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 330: v_mac_f32_e32 v8, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 331: v_mad_f32 v25, 0.5, v20, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 332: v_mul_f32_e32 v5, v4, v21
	if (ex) { float r0 = esc_fmul(F(v4), F(v21)); v5 = U(r0); }
	// 333: v_mul_f32_e32 v4, v6, v21
	if (ex) { float r0 = esc_fmul(F(v6), F(v21)); v4 = U(r0); }
	// 334: v_mad_f32 v24, v3, s1, -v24
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	// 335: v_rsq_f32_e32 v7, v8
	if (ex) { v7 = U(inversesqrt(flush(F(v8)))); }
	// 336: v_mad_f32 v25, s0, v2, -v25
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v25)); v25 = U(r1); }
	m2 = ex; // 337: s_mov_b64 s[2:3], exec
	// 338: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 339: v_mul_f32_e32 v14, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v14 = U(r0); }
	// 340: v_mul_f32_e32 v6, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v6 = U(r0); }
	// 341: v_mad_f32 v2, |v7|, |v22|, |v13|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v22)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 342: v_mac_f32_e64 v2, |v23|, |v7|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 343: v_rcp_f32_e32 v11, v2
	if (ex) { v11 = U((1.0 / flush(F(v2)))); }
	// 344: v_mul_f32_e32 v7, v11, v14
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); v7 = U(r0); }
	// 345: v_mul_f32_e32 v8, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v8 = U(r0); }
	// 346: v_mul_f32_e32 v11, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v11 = U(r0); }
	// 347: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 348: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 350: v_cmp_le_f32_e32 vcc, 0, v8
	// 351: v_add_f32_sdwa v6, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v6 = U(r0); }
	// 352: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 353: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 354: v_cmp_le_f32_e32 vcc, 0, v11
	// 355: v_cndmask_b32_sdwa v11, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v7))) : v7); }
	ex = m2; // 356: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 357: s_bfm_b32 vcc_lo, 4, 20
	// 358: v_fma_f32 v13, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 359: v_log_f32_sdwa v19, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v31))))); }
	// 360: v_log_f32_sdwa v8, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v30))))); }
	// 361: v_max_f32_sdwa v11, 0, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v18)), 0.0, 1.0); v11 = U(cl); }
	// 362: v_add_f32_sdwa v7, |v43|, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v43)), abs(F(v15))); v7 = U(r0); }
	// 363: v_mad_f32 v14, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 364: v_mul_f32_e32 v18, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v18 = U(r0); }
	// 365: v_fma_f32 v13, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 366: v_mul_f32_e32 v6, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v6 = U(r0); }
	// 367: v_log_f32_sdwa v8, |v33| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v33))))); }
	// 368: v_cvt_u32_f32_e32 v12, v14
	if (ex) { v12 = cvt_u32(F(v14)); }
	// 369: v_exp_f32_e32 v20, v18
	if (ex) { v20 = U(exp2(flush(F(v18)))); }
	// 370: v_mad_f32 v14, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 371: v_add_f32_sdwa v18, v7, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v17))); v18 = U(r0); }
	// 372: v_mad_f32 v7, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 373: v_and_b32_e32 v19, 0xfff, v12
	if (ex) { v19 = (0x00000fffu & v12); }
	// 374: v_mul_f32_e32 v11, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v11 = U(r0); }
	// 375: v_exp_f32_e32 v12, v6
	if (ex) { v12 = U(exp2(flush(F(v6)))); }
	// 376: v_mul_f32_e32 v13, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v13 = U(r0); }
	// 377: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 378: v_rcp_f32_e32 v8, v18
	if (ex) { v8 = U((1.0 / flush(F(v18)))); }
	// 379: v_lshlrev_b32_e32 v6, 12, v19
	if (ex) { v6 = (v19 << (0x0000000cu & 31u)); }
	// 380: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 381: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 382: v_cvt_pk_u8_f32 v11, v11, 2, 0xff000000
	if (ex) { v11 = cvt_pk_u8(F(v11), 0x00000002u, 0xff000000u); }
	// 383: v_mul_f32_e32 v12, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v12 = U(r0); }
	// 384: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 385: v_lshl_or_b32 v14, v14, 4, 0x8001
	if (ex) { v14 = ((v14 << (0x00000004u & 31u)) | 0x00008001u); }
	// 386: v_max_f32_sdwa v18, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v18 = U(cl); }
	// 387: v_mul_f32_e32 v9, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v9 = U(r0); }
	// 388: v_and_or_b32 v6, 0xfff, v7, v6
	if (ex) { v6 = ((0x00000fffu & v7) | v6); }
	// 389: v_mul_f32_e32 v7, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v7 = U(r0); }
	// 390: v_cvt_pk_u8_f32 v11, v12, 1, v11
	if (ex) { v11 = cvt_pk_u8(F(v12), 0x00000001u, v11); }
	// 391: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	// 392: v_and_or_b32 v12, 0xff0080f1, v14, vcc_lo
	if (ex) { v12 = ((0xff0080f1u & v14) | s106); }
	// 393: v_mul_f32_e32 v14, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v14 = U(r0); }
	// 394: v_mul_f32_e32 v10, v8, v43
	if (ex) { float r0 = esc_fmul(F(v8), F(v43)); v10 = U(r0); }
	// 395: v_cvt_pk_u8_f32 v6, v7, 3, v6
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v6); }
	// 396: v_cvt_pk_u8_f32 v7, v13, 0, v11
	if (ex) { v7 = cvt_pk_u8(F(v13), 0x00000000u, v11); }
	// 397: v_mul_f32_e32 v11, v8, v15
	if (ex) { float r0 = esc_fmul(F(v8), F(v15)); v11 = U(r0); }
	// 398: v_cvt_pk_u8_f32 v8, v14, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000003u, v12); }
	// 399: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 400: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 402: v_cmp_le_f32_e32 vcc, 0, v10
	// 403: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 404: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 405: v_cmp_le_f32_e32 vcc, 0, v11
	// 406: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 407: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 408: s_mov_b64 exec, s[2:3]
	// 409: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 410: v_mul_f32_e32 v5, 0x3a83126f, v5
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v5)); v5 = U(r0); }
	// 411: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 412: v_max_f32_sdwa v11, 0, v1 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v1)), 0.0, 1.0); v11 = U(cl); }
	// 413: v_mul_f32_e32 v0, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v0 = U(r0); }
	// 414: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 415: v_mul_f32_e32 v1, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v1 = U(r0); }
	// 416: v_mad_f32 v4, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 417: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 418: v_cvt_pkrtz_f16_f32_e32 v0, v0, v5
	if (ex) { v0 = pkrtz(F(v0), F(v5)); }
	// 419: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 420: v_cvt_pkrtz_f16_f32_e64 v1, v1, 0
	if (ex) { v1 = pkrtz(F(v1), F(0x00000000u)); }
	// 421: v_cvt_u32_f32_e32 v3, v4
	if (ex) { v3 = cvt_u32(F(v4)); }
	// 422: v_cvt_u32_f32_e32 v4, v10
	if (ex) { v4 = cvt_u32(F(v10)); }
	// 423: v_cvt_pkrtz_f16_f32_e32 v2, v25, v24
	if (ex) { v2 = pkrtz(F(v25), F(v24)); }
	// 424: v_lshlrev_b32_sdwa v5, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v5 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 425: v_and_or_b32 v3, 0xff, v3, v5
	if (ex) { v3 = ((0x000000ffu & v3) | v5); }
	// 426: v_lshl_or_b32 v3, v4, 16, v3
	if (ex) { v3 = ((v4 << (0x00000010u & 31u)) | v3); }
	// 427: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 428: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 429: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 430: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 431: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 432: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 433: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v0, v1, 0u, 0u); // 434: exp mrt5 v0, v0, v1, v1 done compr
}
