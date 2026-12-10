// GENERADO por tools/rn/escena/gen.py desde a0e0c6606da95f57 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s84 = 0x3d4ccccdu; // 5: s_mov_b32 s84, 0x3d4ccccd
	// 10: s_load_dwordx2 s[74:75], s[64:65], 0x188
	s74 = ubo(0);
	s75 = ubo(1);
	// 13: s_load_dword vcc_hi, s[64:65], 0x178
	s107 = ubo(2);
	// 14: s_load_dwordx2 s[76:77], s[64:65], 0xe8
	s76 = ubo(3);
	s77 = ubo(4);
	// 15: s_load_dwordx2 s[78:79], s[64:65], 0x124
	s78 = ubo(5);
	s79 = ubo(6);
	// 16: s_load_dword s85, s[64:65], 0x98
	s85 = ubo(7);
	// 17: s_load_dwordx2 s[80:81], s[64:65], 0x200
	s80 = ubo(8);
	s81 = ubo(9);
	// 18: s_load_dword vcc_lo, s[64:65], 0x118
	s106 = ubo(10);
	// 20: s_load_dwordx4 s[0:3], s[64:65], 0x50
	s0 = ubo(11);
	s1 = ubo(12);
	s2 = ubo(13);
	s3 = ubo(14);
	// 21: s_load_dword s82, s[64:65], 0x3c
	s82 = ubo(15);
	// 22: s_load_dword s83, s[64:65], 0x150
	s83 = ubo(16);
	m66 = ex; // 23: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	// 26: s_load_dwordx2 s[70:71], s[68:69], 0x6b4
	s70 = ubo(17);
	s71 = ubo(18);
	if (ex) v8 = imov(1, 3, 2); // 27: v_interp_mov_f32_e32 v8, p0, attr1.w
	if (ex) v6 = imov(1, 3, 0); // 28: v_interp_mov_f32_e32 v6, p10, attr1.w
	if (ex) v27 = imov(1, 2, 2); // 29: v_interp_mov_f32_e32 v27, p0, attr1.z
	if (ex) v30 = imov(1, 2, 0); // 30: v_interp_mov_f32_e32 v30, p10, attr1.z
	if (ex) v28 = imov(1, 2, 1); // 31: v_interp_mov_f32_e32 v28, p20, attr1.z
	if (ex) v5 = imov(1, 3, 1); // 32: v_interp_mov_f32_e32 v5, p20, attr1.w
	// 33: v_fma_mix_f32 v4, 1.0, v6, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v8))); v4 = U(r0); }
	// 34: v_fma_mix_f32 v10, 1.0, v6, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 35: v_fma_mix_f32 v6, 1.0, v30, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v27 >> 16u)))); v6 = U(r0); }
	if (ex) v12 = imov(3, 0, 0); // 36: v_interp_mov_f32_e32 v12, p10, attr3.x
	// 37: v_fma_mix_f32 v11, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v11 = U(r0); }
	// 38: v_fma_mix_f32 v15, v0, v4, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v8)); v15 = U(r0); }
	if (ex) v4 = imov(3, 2, 0); // 39: v_interp_mov_f32_e32 v4, p10, attr3.z
	// 40: v_fma_mix_f32 v14, v0, v6, v27 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v27 >> 16u))); v14 = U(r0); }
	if (ex) v9 = imov(3, 0, 1); // 41: v_interp_mov_f32_e32 v9, p20, attr3.x
	// 42: v_fma_mix_f32 v7, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v7 = U(r0); }
	if (ex) v5 = imov(3, 2, 1); // 43: v_interp_mov_f32_e32 v5, p20, attr3.z
	// 44: v_mac_f32_e32 v15, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 45: v_fma_mix_f32 v18, v0, v10, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v8 >> 16u))); v18 = U(r0); }
	if (ex) v10 = imov(3, 2, 2); // 46: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 47: v_fma_mix_f32 v8, 1.0, v28, -v27 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v27 >> 16u)))); v8 = U(r0); }
	// 48: v_rcp_f32_e32 v26, vcc_lo
	if (ex) { v26 = U((1.0 / flush(F(s106)))); }
	// 49: s_load_dword vcc_lo, s[64:65], 0xd8
	s106 = ubo(19);
	// 50: v_rcp_f32_e32 v25, vcc_hi
	if (ex) { v25 = U((1.0 / flush(F(s107)))); }
	// 51: v_fma_mix_f32 v16, 1.0, v4, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v10 >> 16u)))); v16 = U(r0); }
	// 52: v_mac_f32_e32 v14, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 53: v_fma_mix_f32 v17, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	if (ex) v8 = imov(3, 3, 2); // 54: v_interp_mov_f32_e32 v8, p0, attr3.w
	// 55: v_fma_mix_f32 v11, 1.0, v4, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v10))); v11 = U(r0); }
	// 56: v_fma_mix_f32 v40, v0, v16, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v10 >> 16u))); v40 = U(r0); }
	if (ex) v16 = imov(3, 0, 2); // 57: v_interp_mov_f32_e32 v16, p0, attr3.x
	// 58: image_sample v35, v[14:15], s[44:51], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v14), F(v15))); if (ex) { v35 = U(r[0]); } }
	// 59: image_sample v[52:54], v[14:15], s[36:43], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v14), F(v15))); if (ex) { v52 = U(r[0]); v53 = U(r[1]); v54 = U(r[2]); } }
	// 60: v_fma_mix_f32 v19, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v19 = U(r0); }
	// 61: v_mac_f32_e32 v40, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 62: v_fma_mix_f32 v22, 1.0, v9, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v16))); v22 = U(r0); }
	// 63: v_fma_mix_f32 v17, 1.0, v9, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v16 >> 16u)))); v17 = U(r0); }
	if (ex) v9 = imov(3, 1, 0); // 64: v_interp_mov_f32_e32 v9, p10, attr3.y
	// 65: s_load_dword vcc_hi, s[64:65], 0x88
	s107 = ubo(20);
	// 66: v_fma_mix_f32 v20, v0, v11, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v10)); v20 = U(r0); }
	if (ex) v10 = imov(3, 1, 2); // 67: v_interp_mov_f32_e32 v10, p0, attr3.y
	// 69: v_rcp_f32_e32 v13, vcc_lo
	if (ex) { v13 = U((1.0 / flush(F(s106)))); }
	if (ex) v42 = imov(2, 0, 2); // 70: v_interp_mov_f32_e32 v42, p0, attr2.x
	// 71: v_mac_f32_e32 v18, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 72: image_sample v[4:7], v[14:15], s[4:11], s[60:63] dmask:0xf dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); v7 = U(r[3]); } }
	// 73: v_fma_mix_f32 v23, 1.0, v9, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v10))); v23 = U(r0); }
	// 74: v_mac_f32_e32 v20, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 75: v_fma_mix_f32 v19, 1.0, v12, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v16 >> 16u)))); v19 = U(r0); }
	// 76: v_fma_mix_f32 v12, 1.0, v12, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v16))); v12 = U(r0); }
	// 77: v_rcp_f32_e32 v24, vcc_hi
	if (ex) { v24 = U((1.0 / flush(F(s107)))); }
	// 78: s_load_dword vcc_hi, s[64:65], 0x1ec
	s107 = ubo(21);
	// 79: v_fma_mix_f32 v23, v0, v23, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v10)); v23 = U(r0); }
	// 81: v_rcp_f32_e32 v34, vcc_hi
	if (ex) { v34 = U((1.0 / flush(F(s107)))); }
	// 82: v_fma_mix_f32 v21, v0, v12, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v16)); v21 = U(r0); }
	if (ex) v12 = imov(3, 1, 1); // 83: v_interp_mov_f32_e32 v12, p20, attr3.y
	// 84: v_fma_mix_f32 v19, v0, v19, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v16 >> 16u))); v19 = U(r0); }
	if (ex) v16 = imov(3, 3, 0); // 85: v_interp_mov_f32_e32 v16, p10, attr3.w
	// 86: v_mul_f32_sdwa v43, s80, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s80), F(v34)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	// 87: v_mac_f32_e32 v21, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 88: v_max_f32_sdwa v41, s84, s76 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v41 = U(fmax_e(F(s84), F(s76))); }
	// 89: v_mac_f32_e32 v19, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 90: v_fma_mix_f32 v22, 1.0, v16, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v8))); v22 = U(r0); }
	if (ex) v16 = imov(3, 3, 1); // 91: v_interp_mov_f32_e32 v16, p20, attr3.w
	// 92: v_fma_mix_f32 v17, 1.0, v9, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	// 93: v_fma_mix_f32 v9, 1.0, v12, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 94: v_fma_mix_f32 v12, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v12 = U(r0); }
	// 95: v_fma_mix_f32 v11, v0, v22, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v8)); v11 = U(r0); }
	// 96: v_fma_mix_f32 v8, 1.0, v16, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v8))); v8 = U(r0); }
	// 97: v_fma_mix_f32 v17, v0, v17, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v10 >> 16u))); v17 = U(r0); }
	// 98: v_mul_f32_e32 v47, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v47 = U(r0); }
	// 99: v_mad_f32 v22, v1, v12, v23
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v23); v22 = U(r1); }
	// 100: v_max_f32_sdwa v12, s84, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = U(fmax_e(F(s84), F(s74))); }
	// 101: v_mac_f32_e32 v11, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 102: v_mad_f32 v23, v1, v9, v17
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v17); v23 = U(r1); }
	// 103: image_sample v[8:10], v[14:15], s[20:27], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 104: v_max_f32_sdwa v29, s84, s78 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v29 = U(fmax_e(F(s84), F(s78))); }
	m72 = ex && (F(s70) >= F(0x00000000u)); // 105: v_cmp_ge_f32_sdwa s[72:73], s70, 0 src0_sel:DWORD src1_sel:DWORD
	// 106: image_sample v[16:17], [v40, v11], s[12:19], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v40), F(v11))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 107: v_mul_f32_e32 v40, v18, v23
	if (ex) { float r0 = esc_fmul(F(v18), F(v23)); v40 = U(r0); }
	// 108: v_mac_f32_e64 v47, -v19, v23
	if (ex) { precise float r0 = (-F(v19)) * F(v23); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 109: v_rcp_f32_e32 v41, v41
	if (ex) { v41 = U((1.0 / flush(F(v41)))); }
	// 110: v_rcp_f32_e32 v32, v29
	if (ex) { v32 = U((1.0 / flush(F(v29)))); }
	// 111: v_rcp_f32_e32 v33, v12
	if (ex) { v33 = U((1.0 / flush(F(v12)))); }
	// 112: image_sample v[11:12], v[14:15], s[28:35], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v14), F(v15))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); } }
	// 113: v_mac_f32_e64 v40, -v21, v22
	if (ex) { precise float r0 = (-F(v21)) * F(v22); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 114: v_mul_f32_e32 v31, s81, v43
	if (ex) { float r0 = esc_fmul(F(s81), F(v43)); v31 = U(r0); }
	// 115: v_mul_f32_e32 v29, v19, v22
	if (ex) { float r0 = esc_fmul(F(v19), F(v22)); v29 = U(r0); }
	m4 = ex && !(F(s83) <= F(s82)); // 116: v_cmp_nle_f32_sdwa s[4:5], s83, s82 src0_sel:DWORD src1_sel:DWORD
	// 117: v_cvt_f32_i32_e32 v48, v42
	if (ex) { v48 = U(float(int(v42))); }
	// 118: v_sub_f32_sdwa v39, s1, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s1), F(s3)); v39 = U(r0); }
	m106 = ex && !(F(v31) <= F(s82)); // 119: v_cmp_nle_f32_sdwa vcc, v31, s82 src0_sel:DWORD src1_sel:DWORD
	// 120: v_sub_f32_sdwa v36, s0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s0), F(s2)); v36 = U(r0); }
	m0 = ex && (F(s71) >= F(0x00000000u)); // 121: v_cmp_ge_f32_sdwa s[0:1], s71, 0 src0_sel:DWORD src1_sel:DWORD
	// 122: v_mac_f32_e64 v29, -v18, v20
	if (ex) { precise float r0 = (-F(v18)) * F(v20); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 123: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 124: v_cndmask_b32_e32 v55, 0, v31, vcc
	if (ex) { v55 = (m106 ? v31 : 0x00000000u); }
	// 125: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 126: s_load_dword vcc_lo, s[64:65], 0x64
	s106 = ubo(22);
	// 127: v_mul_f32_e32 v29, v48, v29
	if (ex) { float r0 = esc_fmul(F(v48), F(v29)); v29 = U(r0); }
	// 129: v_mad_f32 v6, 2.0, s77, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s77); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 130: v_mad_f32 v5, 2.0, s79, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s79); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 131: v_mad_f32 v7, 2.0, s75, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s75); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 132: v_mad_f32 v4, 2.0, s85, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s85); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 133: v_mov_b32_e32 v50, 1.0
	if (ex) { v50 = 0x3f800000u; }
	// 134: v_add_f32_e32 v43, -1.0, v6
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v6)); v43 = U(r0); }
	// 135: v_add_f32_e32 v44, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v44 = U(r0); }
	// 136: v_add_f32_e32 v45, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v45 = U(r0); }
	// 137: v_add_f32_e32 v46, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v46 = U(r0); }
	// 138: v_mov_b32_e32 v49, 0
	if (ex) { v49 = 0x00000000u; }
	// 139: v_mul_f32_sdwa v13, v13, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v13), F(v43)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 140: v_mul_f32_sdwa v26, v26, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v26), F(v44)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 141: v_mul_f32_sdwa v42, v25, v45 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v25), F(v45)); float cl = clamp(r0, 0.0, 1.0); v42 = U(cl); }
	// 142: v_mul_f32_sdwa v45, v24, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v24), F(v46)); float cl = clamp(r0, 0.0, 1.0); v45 = U(cl); }
	// 143: v_mul_f32_e32 v25, v48, v47
	if (ex) { float r0 = esc_fmul(F(v48), F(v47)); v25 = U(r0); }
	// 144: v_add_f32_e32 v13, s76, v13
	if (ex) { float r0 = esc_fadd(F(s76), F(v13)); v13 = U(r0); }
	// 145: v_add_f32_e32 v24, s78, v26
	if (ex) { float r0 = esc_fadd(F(s78), F(v26)); v24 = U(r0); }
	// 146: v_add_f32_e32 v34, s74, v42
	if (ex) { float r0 = esc_fadd(F(s74), F(v42)); v34 = U(r0); }
	// 147: v_mul_f32_e32 v26, v48, v40
	if (ex) { float r0 = esc_fmul(F(v48), F(v40)); v26 = U(r0); }
	// 148: v_mov_b32_e32 v43, 0x3f4ccccd
	if (ex) { v43 = 0x3f4ccccdu; }
	// 149: v_add_f32_sdwa v7, -1.0, v13 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v13)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 150: v_add_f32_sdwa v40, -1.0, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v24)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 151: v_add_f32_sdwa v34, -1.0, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v34)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 152: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 153: v_mov_b32_e32 v48, 1.0
	if (ex) { v48 = 0x3f800000u; }
	// 154: v_mul_f32_e32 v42, v41, v7
	if (ex) { float r0 = esc_fmul(F(v41), F(v7)); v42 = U(r0); }
	// 155: v_mul_f32_e32 v40, v32, v40
	if (ex) { float r0 = esc_fmul(F(v32), F(v40)); v40 = U(r0); }
	// 156: v_mul_f32_e32 v33, v33, v34
	if (ex) { float r0 = esc_fmul(F(v33), F(v34)); v33 = U(r0); }
	// 157: v_cndmask_b32_e64 v34, 0, s83, s[4:5]
	if (ex) { v34 = (m4 ? s83 : 0x00000000u); }
	// 158: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 160: v_mad_f32 v46, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 161: v_mad_f32 v47, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	m8 = ex && !(F(v42) <= F(s82)); // 162: v_cmp_nle_f32_sdwa s[8:9], v42, s82 src0_sel:DWORD src1_sel:DWORD
	// 164: v_cndmask_b32_e64 v17, v17, s70, s[72:73]
	if (ex) { v17 = (m72 ? s70 : v17); }
	// 165: v_cndmask_b32_e64 v8, v16, s71, s[0:1]
	if (ex) { v8 = (m0 ? s71 : v16); }
	// 166: v_mul_f32_e32 v9, v46, v46
	if (ex) { float r0 = esc_fmul(F(v46), F(v46)); v9 = U(r0); }
	m4 = ex && !(F(v40) <= F(s82)); // 167: v_cmp_nle_f32_sdwa s[4:5], v40, s82 src0_sel:DWORD src1_sel:DWORD
	m6 = ex && !(F(v33) <= F(s82)); // 168: v_cmp_nle_f32_sdwa s[6:7], v33, s82 src0_sel:DWORD src1_sel:DWORD
	// 169: v_cndmask_b32_e64 v41, 0, v42, s[8:9]
	if (ex) { v41 = (m8 ? v42 : 0x00000000u); }
	m0 = ex && !(F(v8) <= F(s82)); // 170: v_cmp_nle_f32_sdwa s[0:1], v8, s82 src0_sel:DWORD src1_sel:DWORD
	// 171: v_mac_f32_e32 v9, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 172: v_cndmask_b32_e64 v7, 0, v40, s[4:5]
	if (ex) { v7 = (m4 ? v40 : 0x00000000u); }
	// 173: v_cndmask_b32_e64 v32, 0, v33, s[6:7]
	if (ex) { v32 = (m6 ? v33 : 0x00000000u); }
	// 175: v_mad_f32 v39, v11, v39, s3
	if (ex) { precise float r0 = F(v11) * F(v39); precise float r1 = r0 + F(s3); v39 = U(r1); }
	// 176: v_mul_f32_e32 v11, v17, v45
	if (ex) { float r0 = esc_fmul(F(v17), F(v45)); v11 = U(r0); }
	// 177: v_sub_f32_e32 v9, 1.0, v9
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); v9 = U(r0); }
	// 178: v_cndmask_b32_e64 v17, 0, v8, s[0:1]
	if (ex) { v17 = (m0 ? v8 : 0x00000000u); }
	// 179: v_mad_f32 v51, v12, v36, s2
	if (ex) { precise float r0 = F(v12) * F(v36); precise float r1 = r0 + F(s2); v51 = U(r1); }
	m86 = ex; // 180: s_mov_b64 s[86:87], exec
	m2 = ex && !(F(v11) <= F(s82)); // 181: v_cmp_nle_f32_sdwa s[2:3], v11, s82 src0_sel:DWORD src1_sel:DWORD
	// 182: v_max_f32_e32 v9, 0, v9
	if (ex) { v9 = U(fmax_e(F(0x00000000u), F(v9))); }
	// 183: v_cndmask_b32_e64 v36, 0, v11, s[2:3]
	if (ex) { v36 = (m2 ? v11 : 0x00000000u); }
	// 184: v_sqrt_f32_e32 v45, v9
	if (ex) { v45 = U(sqrt(flush(F(v9)))); }
	// 186: v_mul_f32_e32 v9, vcc_lo, v35
	if (ex) { float r0 = esc_fmul(F(s106), F(v35)); v9 = U(r0); }
	ex = ex && (F(s82) < F(v11)); // 187: v_cmpx_lt_f32_e32 s82, v11
	// 189: s_load_dwordx4 s[8:11], s[64:65], 0x70
	s8 = ubo(23);
	s9 = ubo(24);
	s10 = ubo(25);
	// 190: s_load_dword vcc_lo, s[64:65], 0x8c
	s106 = ubo(26);
	// 193: image_sample v[11:13], v[14:15], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v14), F(v15))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 194: v_mov_b32_e32 v43, vcc_lo
	if (ex) { v43 = s106; }
	// 195: v_mov_b32_e32 v48, s8
	if (ex) { v48 = s8; }
	// 196: v_mov_b32_e32 v49, s9
	if (ex) { v49 = s9; }
	// 197: v_mov_b32_e32 v44, s10
	if (ex) { v44 = s10; }
	// 199: v_mad_f32 v37, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 200: v_mad_f32 v38, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 201: v_mul_f32_e32 v11, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v11 = U(r0); }
	// 202: v_mac_f32_e32 v11, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 203: v_sub_f32_e32 v11, 1.0, v11
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v11)); v11 = U(r0); }
	// 204: v_max_f32_e32 v11, 0, v11
	if (ex) { v11 = U(fmax_e(F(0x00000000u), F(v11))); }
	// 205: v_sqrt_f32_e32 v50, v11
	if (ex) { v50 = U(sqrt(flush(F(v11)))); }
	ex = m86; // 206: s_mov_b64 exec, s[86:87]
	// 207: v_sub_f32_e32 v11, v37, v46
	if (ex) { float r0 = esc_fsub(F(v37), F(v46)); v11 = U(r0); }
	// 208: v_sub_f32_e32 v37, v38, v47
	if (ex) { float r0 = esc_fsub(F(v38), F(v47)); v37 = U(r0); }
	// 209: v_sub_f32_e32 v12, v48, v52
	if (ex) { float r0 = esc_fsub(F(v48), F(v52)); v12 = U(r0); }
	// 210: v_sub_f32_e32 v38, v50, v45
	if (ex) { float r0 = esc_fsub(F(v50), F(v45)); v38 = U(r0); }
	// 211: v_sub_f32_e32 v35, v49, v53
	if (ex) { float r0 = esc_fsub(F(v49), F(v53)); v35 = U(r0); }
	// 212: v_mad_f32 v11, v36, v11, v46
	if (ex) { precise float r0 = F(v36) * F(v11); precise float r1 = r0 + F(v46); v11 = U(r1); }
	// 213: v_mac_f32_e32 v47, v37, v36
	if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 214: v_sub_f32_e32 v44, v44, v54
	if (ex) { float r0 = esc_fsub(F(v44), F(v54)); v44 = U(r0); }
	// 215: v_mad_f32 v38, v36, v38, v45
	if (ex) { precise float r0 = F(v36) * F(v38); precise float r1 = r0 + F(v45); v38 = U(r1); }
	// 216: v_sub_f32_e32 v13, v13, v10
	if (ex) { float r0 = esc_fsub(F(v13), F(v10)); v13 = U(r0); }
	// 217: v_sub_f32_e32 v43, v43, v39
	if (ex) { float r0 = esc_fsub(F(v43), F(v39)); v43 = U(r0); }
	// 218: v_mad_f32 v4, v36, v12, v52
	if (ex) { precise float r0 = F(v36) * F(v12); precise float r1 = r0 + F(v52); v4 = U(r1); }
	// 219: v_mul_f32_e32 v12, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v12 = U(r0); }
	// 220: v_mad_f32 v5, v36, v35, v53
	if (ex) { precise float r0 = F(v36) * F(v35); precise float r1 = r0 + F(v53); v5 = U(r1); }
	// 221: v_mad_f32 v6, v36, v44, v54
	if (ex) { precise float r0 = F(v36) * F(v44); precise float r1 = r0 + F(v54); v6 = U(r1); }
	// 222: v_mad_f32 v46, v36, v13, v10
	if (ex) { precise float r0 = F(v36) * F(v13); precise float r1 = r0 + F(v10); v46 = U(r1); }
	// 223: v_mad_f32 v13, v36, v43, v39
	if (ex) { precise float r0 = F(v36) * F(v43); precise float r1 = r0 + F(v39); v13 = U(r1); }
	// 224: v_mac_f32_e32 v12, v47, v47
	if (ex) { precise float r0 = F(v47) * F(v47); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 225: v_mov_b32_e32 v39, 0x3f4ccccd
	if (ex) { v39 = 0x3f4ccccdu; }
	// 226: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 227: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 228: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 229: v_mac_f32_e32 v12, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 230: v_rsq_f32_e32 v36, v12
	if (ex) { v36 = U(inversesqrt(flush(F(v12)))); }
	// 231: v_mul_f32_e32 v16, v36, v11
	if (ex) { float r0 = esc_fmul(F(v36), F(v11)); v16 = U(r0); }
	// 232: v_mul_f32_e32 v10, v36, v38
	if (ex) { float r0 = esc_fmul(F(v36), F(v38)); v10 = U(r0); }
	// 233: v_mul_f32_e32 v36, v36, v47
	if (ex) { float r0 = esc_fmul(F(v36), F(v47)); v36 = U(r0); }
	ex = ex && (F(s82) < F(v8)); // 234: v_cmpx_lt_f32_e32 s82, v8
	// 236: s_load_dwordx2 vcc, s[64:65], 0xb0
	s106 = ubo(27);
	s107 = ubo(28);
	// 238: v_mad_f32 v39, vcc_hi, v13, -v13
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + (-F(v13)); v39 = U(r1); }
	// 239: v_mad_f32 v38, vcc_lo, v4, -v4
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + (-F(v4)); v38 = U(r1); }
	// 240: v_mad_f32 v37, vcc_lo, v5, -v5
	if (ex) { precise float r0 = F(s106) * F(v5); precise float r1 = r0 + (-F(v5)); v37 = U(r1); }
	// 241: v_mad_f32 v11, vcc_lo, v6, -v6
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + (-F(v6)); v11 = U(r1); }
	// 242: v_mad_f32 v39, v8, v39, v13
	if (ex) { precise float r0 = F(v8) * F(v39); precise float r1 = r0 + F(v13); v39 = U(r1); }
	// 243: v_mad_f32 v43, v8, v38, v4
	if (ex) { precise float r0 = F(v8) * F(v38); precise float r1 = r0 + F(v4); v43 = U(r1); }
	// 244: v_mad_f32 v44, v8, v37, v5
	if (ex) { precise float r0 = F(v8) * F(v37); precise float r1 = r0 + F(v5); v44 = U(r1); }
	// 245: v_mad_f32 v45, v8, v11, v6
	if (ex) { precise float r0 = F(v8) * F(v11); precise float r1 = r0 + F(v6); v45 = U(r1); }
	ex = m86; // 246: s_mov_b64 exec, s[86:87]
	// 247: v_sub_f32_e32 v11, v43, v4
	if (ex) { float r0 = esc_fsub(F(v43), F(v4)); v11 = U(r0); }
	// 248: v_sub_f32_e32 v37, v44, v5
	if (ex) { float r0 = esc_fsub(F(v44), F(v5)); v37 = U(r0); }
	// 249: v_sub_f32_e32 v38, v45, v6
	if (ex) { float r0 = esc_fsub(F(v45), F(v6)); v38 = U(r0); }
	// 250: v_sub_f32_e32 v39, v39, v13
	if (ex) { float r0 = esc_fsub(F(v39), F(v13)); v39 = U(r0); }
	// 251: v_mov_b32_e32 v8, 0x3f4ccccd
	if (ex) { v8 = 0x3f4ccccdu; }
	// 252: v_mac_f32_e32 v4, v11, v17
	if (ex) { precise float r0 = F(v11) * F(v17); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 253: v_mad_f32 v45, v17, v37, v5
	if (ex) { precise float r0 = F(v17) * F(v37); precise float r1 = r0 + F(v5); v45 = U(r1); }
	// 254: v_mad_f32 v12, v17, v38, v6
	if (ex) { precise float r0 = F(v17) * F(v38); precise float r1 = r0 + F(v6); v12 = U(r1); }
	// 255: v_mad_f32 v39, v17, v39, v13
	if (ex) { precise float r0 = F(v17) * F(v39); precise float r1 = r0 + F(v13); v39 = U(r1); }
	// 256: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 257: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 258: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	ex = ex && (F(s82) < F(v42)); // 259: v_cmpx_lt_f32_e32 s82, v42
	// 261: s_load_dword vcc_lo, s[64:65], 0xdc
	s106 = ubo(29);
	// 262: s_load_dwordx4 s[0:3], s[64:65], 0xc0
	s0 = ubo(30);
	s1 = ubo(31);
	s2 = ubo(32);
	// 264: v_mov_b32_e32 v8, vcc_lo
	if (ex) { v8 = s106; }
	// 265: v_mov_b32_e32 v13, s0
	if (ex) { v13 = s0; }
	// 266: v_mov_b32_e32 v17, s1
	if (ex) { v17 = s1; }
	// 267: v_mov_b32_e32 v37, s2
	if (ex) { v37 = s2; }
	ex = m86; // 268: s_mov_b64 exec, s[86:87]
	m106 = m86; // 269: s_mov_b64 vcc, s[86:87]
	// 270: v_sub_f32_e32 v13, v13, v4
	if (ex) { float r0 = esc_fsub(F(v13), F(v4)); v13 = U(r0); }
	// 271: v_sub_f32_e32 v17, v17, v45
	if (ex) { float r0 = esc_fsub(F(v17), F(v45)); v17 = U(r0); }
	// 272: v_sub_f32_e32 v37, v37, v12
	if (ex) { float r0 = esc_fsub(F(v37), F(v12)); v37 = U(r0); }
	// 273: v_sub_f32_e32 v38, v8, v39
	if (ex) { float r0 = esc_fsub(F(v8), F(v39)); v38 = U(r0); }
	// 274: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 275: v_mac_f32_e32 v4, v13, v41
	if (ex) { precise float r0 = F(v13) * F(v41); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 276: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 277: v_mac_f32_e32 v45, v17, v41
	if (ex) { precise float r0 = F(v17) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 278: v_mac_f32_e32 v12, v37, v41
	if (ex) { precise float r0 = F(v37) * F(v41); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 279: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 280: v_mac_f32_e32 v39, v38, v41
	if (ex) { precise float r0 = F(v38) * F(v41); precise float r1 = r0 + F(v39); v39 = U(r1); }
	ex = ex && (F(s82) < F(v40)); // 281: v_cmpx_lt_f32_e32 s82, v40
	// 283: s_load_dwordx4 s[0:3], s[64:65], 0x100
	s0 = ubo(33);
	s1 = ubo(34);
	s2 = ubo(35);
	// 285: v_mov_b32_e32 v8, s0
	if (ex) { v8 = s0; }
	// 286: v_mov_b32_e32 v37, s1
	if (ex) { v37 = s1; }
	// 287: v_mov_b32_e32 v13, s2
	if (ex) { v13 = s2; }
	ex = m106; // 288: s_mov_b64 exec, vcc
	// 289: s_load_dword s17, s[68:69], 0x300
	s17 = ubo(36);
	// 290: v_sub_f32_e32 v17, v8, v4
	if (ex) { float r0 = esc_fsub(F(v8), F(v4)); v17 = U(r0); }
	// 291: v_sub_f32_e32 v38, v37, v45
	if (ex) { float r0 = esc_fsub(F(v37), F(v45)); v38 = U(r0); }
	// 292: v_sub_f32_e32 v13, v13, v12
	if (ex) { float r0 = esc_fsub(F(v13), F(v12)); v13 = U(r0); }
	// 293: v_sub_f32_e32 v8, 0x3f4ccccd, v39
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v39)); v8 = U(r0); }
	m106 = ex && (F(s83) > F(s82)); // 294: v_cmp_gt_f32_sdwa vcc, s83, s82 src0_sel:DWORD src1_sel:DWORD
	// 295: v_mad_f32 v41, v7, v17, v4
	if (ex) { precise float r0 = F(v7) * F(v17); precise float r1 = r0 + F(v4); v41 = U(r1); }
	// 296: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 297: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 298: v_mac_f32_e32 v45, v38, v7
	if (ex) { precise float r0 = F(v38) * F(v7); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 299: v_mac_f32_e32 v12, v13, v7
	if (ex) { precise float r0 = F(v13) * F(v7); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 300: v_mac_f32_e32 v39, v8, v7
	if (ex) { precise float r0 = F(v8) * F(v7); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 301: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 302: s_load_dword s16, s[68:69], 0x970
	s16 = ubo(37);
	bool c302 = m106; // 303: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c302) {
		// 304: s_load_dwordx2 vcc, s[64:65], 0x148
		s106 = ubo(38);
		s107 = ubo(39);
		// 306: s_load_dword s18, s[64:65], 0x140
		s18 = ubo(40);
		// 308: v_mad_f32 v7, s17, vcc_lo, v14
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v14); v7 = U(r1); }
		// 309: v_mad_f32 v8, s17, vcc_hi, v15
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v15); v8 = U(r1); }
		// 310: image_sample v[4:6], v[14:15], s[0:7], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v14), F(v15))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 311: v_mul_f32_sdwa v11, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v11 = U(r0); }
		// 312: image_sample v7, v[7:8], s[8:15], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 314: v_mul_f32_e32 v8, v11, v4
		if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v8 = U(r0); }
		// 316: v_mul_f32_e32 v4, v11, v7
		if (ex) { float r0 = esc_fmul(F(v11), F(v7)); v4 = U(r0); }
		// 317: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 318: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 319: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	// 320: v_mul_f32_e32 v42, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v42 = U(r0); }
	// 321: v_mul_f32_e32 v43, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v43 = U(r0); }
	// 322: v_mul_f32_e32 v44, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v44 = U(r0); }
	// 323: v_mov_b32_e32 v4, 0x3f4ccccd
	if (ex) { v4 = 0x3f4ccccdu; }
	// 324: v_mov_b32_e32 v6, 1.0
	if (ex) { v6 = 0x3f800000u; }
	// 325: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 326: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	m4 = ex; // 327: s_mov_b64 s[4:5], exec
	ex = ex && (F(s82) < F(v33)); // 328: v_cmpx_lt_f32_e32 s82, v33
	// 330: s_load_dword vcc_lo, s[64:65], 0x17c
	s106 = ubo(41);
	// 331: s_load_dwordx4 s[0:3], s[64:65], 0x160
	s0 = ubo(42);
	s1 = ubo(43);
	s2 = ubo(44);
	// 333: v_mov_b32_e32 v4, vcc_lo
	if (ex) { v4 = s106; }
	// 334: v_mov_b32_e32 v6, s0
	if (ex) { v6 = s0; }
	// 335: v_mov_b32_e32 v7, s1
	if (ex) { v7 = s1; }
	// 336: v_mov_b32_e32 v5, s2
	if (ex) { v5 = s2; }
	ex = m4; // 337: s_mov_b64 exec, s[4:5]
	s14 = 0x3f800000u; // 338: s_mov_b32 s14, 1.0
	// 339: v_mac_f32_e64 v16, v32, -v16
	if (ex) { precise float r0 = F(v32) * (-F(v16)); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 340: v_add_f32_e32 v11, v32, v10
	if (ex) { float r0 = esc_fadd(F(v32), F(v10)); v11 = U(r0); }
	// 341: v_mac_f32_e64 v36, v32, -v36
	if (ex) { precise float r0 = F(v32) * (-F(v36)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 342: v_sub_f32_e32 v6, v6, v41
	if (ex) { float r0 = esc_fsub(F(v6), F(v41)); v6 = U(r0); }
	// 343: v_sub_f32_e32 v7, v7, v45
	if (ex) { float r0 = esc_fsub(F(v7), F(v45)); v7 = U(r0); }
	// 344: v_mul_f32_e32 v13, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v13 = U(r0); }
	// 345: v_mac_f32_e64 v11, v32, -v10
	if (ex) { precise float r0 = F(v32) * (-F(v10)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 346: v_sub_f32_e32 v5, v5, v12
	if (ex) { float r0 = esc_fsub(F(v5), F(v12)); v5 = U(r0); }
	// 347: v_sub_f32_e32 v4, v4, v39
	if (ex) { float r0 = esc_fsub(F(v4), F(v39)); v4 = U(r0); }
	m106 = ex && (F(s82) < F(v31)); // 348: v_cmp_lt_f32_e32 vcc, s82, v31
	// 349: v_mac_f32_e32 v13, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 350: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 351: v_mac_f32_e32 v41, v6, v32
	if (ex) { precise float r0 = F(v6) * F(v32); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 352: v_mac_f32_e32 v45, v7, v32
	if (ex) { precise float r0 = F(v7) * F(v32); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 353: v_mac_f32_e32 v12, v5, v32
	if (ex) { precise float r0 = F(v5) * F(v32); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 354: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 355: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 356: v_mac_f32_e32 v39, v4, v32
	if (ex) { precise float r0 = F(v4) * F(v32); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 357: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 358: v_mac_f32_e64 v46, v32, -v46
	if (ex) { precise float r0 = F(v32) * (-F(v46)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 359: v_rsq_f32_e32 v31, v13
	if (ex) { v31 = U(inversesqrt(flush(F(v13)))); }
	// 360: v_mul_f32_e32 v33, v31, v16
	if (ex) { float r0 = esc_fmul(F(v31), F(v16)); v33 = U(r0); }
	// 361: v_mul_f32_e32 v32, v31, v36
	if (ex) { float r0 = esc_fmul(F(v31), F(v36)); v32 = U(r0); }
	// 362: v_mul_f32_e32 v31, v31, v11
	if (ex) { float r0 = esc_fmul(F(v31), F(v11)); v31 = U(r0); }
	bool c362 = subgroupAny(m106); // 363: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c362) {
		// 364: v_fma_mix_f32 v35, 1.0, v30, -v27 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v27))); v35 = U(r0); }
		// 365: s_load_dwordx2 vcc, s[64:65], 0x1f0
		s106 = ubo(45);
		s107 = ubo(46);
		if (ex) v34 = imov(1, 1, 2); // 367: v_interp_mov_f32_e32 v34, p0, attr1.y
		// 369: v_mad_f32 v4, s17, vcc_lo, v14
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v14); v4 = U(r1); }
		// 370: v_mad_f32 v5, s17, vcc_hi, v15
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v15); v5 = U(r1); }
		if (ex) v14 = imov(1, 1, 1); // 371: v_interp_mov_f32_e32 v14, p20, attr1.y
		if (ex) v15 = imov(1, 1, 0); // 372: v_interp_mov_f32_e32 v15, p10, attr1.y
		// 373: s_load_dword vcc_hi, s[68:69], 0x2d8
		s107 = ubo(47);
		// 374: s_load_dwordx2 s[10:11], s[64:65], 0x1d0
		s10 = ubo(48);
		s11 = ubo(49);
		// 375: image_sample v[4:5], v[4:5], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx9, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 376: v_fma_mix_f32 v30, 1.0, v14, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v34 >> 16u)))); v30 = U(r0); }
		// 377: v_fma_mix_f32 v37, 1.0, v15, -v34 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v34 >> 16u)))); v37 = U(r0); }
		// 378: v_fma_mix_f32 v36, 1.0, v15, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v34))); v36 = U(r0); }
		// 379: v_fma_mix_f32 v15, 1.0, v14, -v34 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v34))); v15 = U(r0); }
		// 380: v_fma_mix_f32 v14, v0, v35, v27 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v27)); v14 = U(r0); }
		// 381: v_fma_mix_f32 v27, 1.0, v28, -v27 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v27))); v27 = U(r0); }
		// 382: v_fma_mix_f32 v13, v0, v37, v34 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v34 >> 16u))); v13 = U(r0); }
		// 383: v_fma_mix_f32 v11, v0, v36, v34 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32(v34)); v11 = U(r0); }
		// 384: s_load_dwordx2 s[8:9], s[68:69], 0x2d0
		s8 = ubo(50);
		s9 = ubo(51);
		// 386: v_mul_f32_e32 v36, s10, v31
		if (ex) { float r0 = esc_fmul(F(s10), F(v31)); v36 = U(r0); }
		// 387: v_mac_f32_e32 v14, v27, v1
		if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
		// 388: v_mac_f32_e32 v13, v30, v1
		if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 389: v_mac_f32_e32 v11, v15, v1
		if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 390: s_load_dwordx2 s[12:13], s[64:65], 0x1c0
		s12 = ubo(52);
		s13 = ubo(53);
		// 391: s_load_dword vcc_lo, s[64:65], 0x1c8
		s106 = ubo(54);
		// 392: v_add_f32_e32 v28, vcc_hi, v14
		if (ex) { float r0 = esc_fadd(F(s107), F(v14)); v28 = U(r0); }
		// 393: v_add_f32_e32 v27, s9, v13
		if (ex) { float r0 = esc_fadd(F(s9), F(v13)); v27 = U(r0); }
		// 394: v_add_f32_e32 v15, s8, v11
		if (ex) { float r0 = esc_fadd(F(s8), F(v11)); v15 = U(r0); }
		// 396: v_sub_f32_sdwa v14, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v14 = U(r0); }
		// 397: s_load_dwordx4 s[20:23], s[64:65], 0x1b0
		s20 = ubo(55);
		s21 = ubo(56);
		s22 = ubo(57);
		// 398: v_sub_f32_e32 v37, vcc_hi, v28
		if (ex) { float r0 = esc_fsub(F(s107), F(v28)); v37 = U(r0); }
		// 399: v_sub_f32_e32 v34, s9, v27
		if (ex) { float r0 = esc_fsub(F(s9), F(v27)); v34 = U(r0); }
		// 400: v_sub_f32_e32 v30, s8, v15
		if (ex) { float r0 = esc_fsub(F(s8), F(v15)); v30 = U(r0); }
		// 401: v_rcp_f32_e32 v28, v14
		if (ex) { v28 = U((1.0 / flush(F(v14)))); }
		// 403: v_mul_f32_sdwa v27, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v27 = U(r0); }
		// 404: v_mul_f32_sdwa v15, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v15 = U(r0); }
		// 405: v_mul_f32_sdwa v14, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v14 = U(r0); }
		// 406: v_mul_f32_e32 v35, v30, v30
		if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v35 = U(r0); }
		// 407: s_load_dword s14, s[64:65], 0x1e0
		s14 = ubo(58);
		// 408: v_mac_f32_e32 v35, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 409: v_mac_f32_e32 v35, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 410: v_rsq_f32_e32 v38, v35
		if (ex) { v38 = U(inversesqrt(flush(F(v35)))); }
		// 411: v_mul_f32_e32 v35, v38, v30
		if (ex) { float r0 = esc_fmul(F(v38), F(v30)); v35 = U(r0); }
		// 412: v_mul_f32_e32 v30, v38, v34
		if (ex) { float r0 = esc_fmul(F(v38), F(v34)); v30 = U(r0); }
		// 413: v_mul_f32_e32 v34, v38, v37
		if (ex) { float r0 = esc_fmul(F(v38), F(v37)); v34 = U(r0); }
		// 415: v_mad_f32 v37, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
		// 416: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 417: v_mul_f32_e32 v4, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v4 = U(r0); }
		// 418: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 419: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 420: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 421: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 422: v_mul_f32_e32 v11, v4, v33
		if (ex) { float r0 = esc_fmul(F(v4), F(v33)); v11 = U(r0); }
		// 423: v_mul_f32_e32 v13, v4, v32
		if (ex) { float r0 = esc_fmul(F(v4), F(v32)); v13 = U(r0); }
		// 424: v_madak_f32 v4, v4, v31, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v31); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 425: v_mac_f32_e32 v11, v37, v36
		if (ex) { precise float r0 = F(v37) * F(v36); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 426: v_mac_f32_e32 v13, v5, v36
		if (ex) { precise float r0 = F(v5) * F(v36); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 427: v_mul_f32_e32 v36, v11, v11
		if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v36 = U(r0); }
		// 428: v_mac_f32_e32 v36, v13, v13
		if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 429: v_mac_f32_e32 v36, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 430: v_rsq_f32_e32 v36, v36
		if (ex) { v36 = U(inversesqrt(flush(F(v36)))); }
		// 431: v_mul_f32_e32 v38, s11, v36
		if (ex) { float r0 = esc_fmul(F(s11), F(v36)); v38 = U(r0); }
		// 432: v_mad_f32 v4, v4, v36, -1.0
		if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 433: v_mul_f32_e32 v36, v38, v11
		if (ex) { float r0 = esc_fmul(F(v38), F(v11)); v36 = U(r0); }
		// 434: v_mul_f32_e32 v5, v38, v13
		if (ex) { float r0 = esc_fmul(F(v38), F(v13)); v5 = U(r0); }
		// 435: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 436: v_mul_f32_e32 v38, v22, v36
		if (ex) { float r0 = esc_fmul(F(v22), F(v36)); v38 = U(r0); }
		// 437: v_mul_f32_e32 v37, v23, v36
		if (ex) { float r0 = esc_fmul(F(v23), F(v36)); v37 = U(r0); }
		// 438: v_mul_f32_e32 v11, v20, v36
		if (ex) { float r0 = esc_fmul(F(v20), F(v36)); v11 = U(r0); }
		// 439: v_mad_f32 v13, v25, v5, v38
		if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v38); v13 = U(r1); }
		// 440: v_mad_f32 v16, v29, v5, v37
		if (ex) { precise float r0 = F(v29) * F(v5); precise float r1 = r0 + F(v37); v16 = U(r1); }
		// 441: v_mac_f32_e32 v11, v5, v26
		if (ex) { precise float r0 = F(v5) * F(v26); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 442: v_mac_f32_e32 v13, v4, v18
		if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v13); v13 = U(r1); }
		// 443: v_mac_f32_e32 v16, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v16); v16 = U(r1); }
		// 444: v_mac_f32_e32 v11, v4, v19
		if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 445: v_mul_f32_e32 v4, v13, v13
		if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v4 = U(r0); }
		// 446: v_mul_f32_e32 v5, v13, v35
		if (ex) { float r0 = esc_fmul(F(v13), F(v35)); v5 = U(r0); }
		// 447: v_mac_f32_e32 v4, v16, v16
		if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 448: v_mac_f32_e32 v5, v30, v16
		if (ex) { precise float r0 = F(v30) * F(v16); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 449: v_mad_f32 v30, v11, v11, v4
		if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v4); v30 = U(r1); }
		// 450: v_mad_f32 v4, v11, v34, v5
		if (ex) { precise float r0 = F(v11) * F(v34); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 451: v_rsq_f32_e32 v5, v30
		if (ex) { v5 = U(inversesqrt(flush(F(v30)))); }
		// 452: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 453: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 454: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 455: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 456: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 457: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 458: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 459: v_mul_f32_sdwa v5, v28, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v28), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 460: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 461: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 462: v_mul_f32_e32 v28, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v28 = U(r0); }
		// 463: v_mul_f32_e32 v4, v27, v28
		if (ex) { float r0 = esc_fmul(F(v27), F(v28)); v4 = U(r0); }
		// 464: v_mul_f32_e32 v5, v15, v28
		if (ex) { float r0 = esc_fmul(F(v15), F(v28)); v5 = U(r0); }
		// 465: v_mul_f32_e32 v34, v14, v28
		if (ex) { float r0 = esc_fmul(F(v14), F(v28)); v34 = U(r0); }
	}
	// 466: v_mul_f32_e32 v15, v22, v33
	if (ex) { float r0 = esc_fmul(F(v22), F(v33)); v15 = U(r0); }
	// 467: v_mul_f32_e32 v22, v23, v33
	if (ex) { float r0 = esc_fmul(F(v23), F(v33)); v22 = U(r0); }
	// 468: v_mul_f32_e32 v23, v20, v33
	if (ex) { float r0 = esc_fmul(F(v20), F(v33)); v23 = U(r0); }
	// 469: v_interp_p1_f32_e32 v14, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 470: v_interp_p1_f32_e32 v20, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 471: v_mad_f32 v25, v25, v32, v15
	if (ex) { precise float r0 = F(v25) * F(v32); precise float r1 = r0 + F(v15); v25 = U(r1); }
	// 472: v_mad_f32 v15, v29, v32, v22
	if (ex) { precise float r0 = F(v29) * F(v32); precise float r1 = r0 + F(v22); v15 = U(r1); }
	// 473: v_mac_f32_e32 v23, v32, v26
	if (ex) { precise float r0 = F(v32) * F(v26); precise float r1 = r0 + F(v23); v23 = U(r1); }
	if (ex) v14 = iattr(0, 1); // 474: v_interp_p2_f32_e32 v14, v1, attr0.y
	if (ex) v20 = iattr(0, 2); // 475: v_interp_p2_f32_e32 v20, v1, attr0.z
	// 476: v_mac_f32_e32 v25, v31, v18
	if (ex) { precise float r0 = F(v31) * F(v18); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 477: v_mac_f32_e32 v15, v31, v21
	if (ex) { precise float r0 = F(v31) * F(v21); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 478: v_mac_f32_e32 v23, v31, v19
	if (ex) { precise float r0 = F(v31) * F(v19); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 479: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 480: v_rcp_f32_e32 v20, v20
	if (ex) { v20 = U((1.0 / flush(F(v20)))); }
	// 481: v_mul_f32_e32 v22, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v22 = U(r0); }
	// 482: s_load_dword vcc_lo, s[64:65], 0x20
	s106 = ubo(59);
	// 483: s_load_dwordx2 s[0:1], s[68:69], 0x2a8
	s0 = ubo(60);
	s1 = ubo(61);
	if (ex) v0 = iattr(0, 0); // 484: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 486: v_mad_f32 v1, v51, s14, -v51
	if (ex) { precise float r0 = F(v51) * F(s14); precise float r1 = r0 + (-F(v51)); v1 = U(r1); }
	// 487: v_mul_f32_e32 v21, v20, v14
	if (ex) { float r0 = esc_fmul(F(v20), F(v14)); v21 = U(r0); }
	// 488: v_mad_f32 v14, v15, v15, v22
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v22); v14 = U(r1); }
	// 489: v_mac_f32_e32 v42, v55, v4
	if (ex) { precise float r0 = F(v55) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 490: v_mul_f32_e32 v0, v20, v0
	if (ex) { float r0 = esc_fmul(F(v20), F(v0)); v0 = U(r0); }
	// 491: v_mac_f32_e32 v51, v1, v55
	if (ex) { precise float r0 = F(v1) * F(v55); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 492: v_mad_f32 v19, -0.5, v21, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 493: v_mac_f32_e32 v14, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 494: v_mac_f32_e32 v43, v55, v5
	if (ex) { precise float r0 = F(v55) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 495: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 496: v_mac_f32_e32 v44, v55, v34
	if (ex) { precise float r0 = F(v55) * F(v34); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 497: v_mad_f32 v19, v3, s1, -v19
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 498: v_rsq_f32_e32 v13, v14
	if (ex) { v13 = U(inversesqrt(flush(F(v14)))); }
	// 499: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 500: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	m2 = ex; // 501: s_mov_b64 s[2:3], exec
	// 502: v_mul_f32_e32 v16, v13, v25
	if (ex) { float r0 = esc_fmul(F(v13), F(v25)); v16 = U(r0); }
	// 503: v_mul_f32_e32 v17, v13, v23
	if (ex) { float r0 = esc_fmul(F(v13), F(v23)); v17 = U(r0); }
	// 504: v_mul_f32_e32 v11, v13, v15
	if (ex) { float r0 = esc_fmul(F(v13), F(v15)); v11 = U(r0); }
	// 505: v_mad_f32 v1, |v13|, |v15|, |v16|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v15)); precise float r1 = r0 + abs(F(v16)); v1 = U(r1); }
	// 506: v_mac_f32_e64 v1, |v23|, |v13|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v13)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 507: v_rcp_f32_e32 v18, v1
	if (ex) { v18 = U((1.0 / flush(F(v1)))); }
	// 508: v_mul_f32_e32 v13, v18, v17
	if (ex) { float r0 = esc_fmul(F(v18), F(v17)); v13 = U(r0); }
	// 509: v_mul_f32_e32 v15, v18, v16
	if (ex) { float r0 = esc_fmul(F(v18), F(v16)); v15 = U(r0); }
	// 510: v_mul_f32_e32 v16, v18, v11
	if (ex) { float r0 = esc_fmul(F(v18), F(v11)); v16 = U(r0); }
	// 511: v_mov_b32_e32 v11, v15
	if (ex) { v11 = v15; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 512: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v15)); // 514: v_cmp_le_f32_e32 vcc, 0, v15
	// 515: v_add_f32_sdwa v11, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v11 = U(r0); }
	// 516: v_add_f32_sdwa v13, -1.0, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v15))); v13 = U(r0); }
	// 517: v_cndmask_b32_sdwa v11, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v16)); // 518: v_cmp_le_f32_e32 vcc, 0, v16
	// 519: v_cndmask_b32_sdwa v16, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v13))) : v13); }
	ex = m2; // 520: s_mov_b64 exec, s[2:3]
	// 521: s_load_dword vcc_lo, s[64:65], 0x68
	s106 = ubo(62);
	// 522: v_max_f32_sdwa v13, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v13 = U(cl); }
	// 523: v_fma_f32 v15, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 524: v_log_f32_sdwa v9, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v12))))); }
	// 526: v_max_f32_sdwa v12, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v12 = U(cl); }
	// 527: s_load_dword vcc_lo, s[64:65], 0x60
	s106 = ubo(63);
	// 528: v_mad_f32 v16, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 529: v_mad_f32 v17, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 531: v_max_f32_sdwa v13, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v13 = U(cl); }
	// 532: v_mad_f32 v15, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 533: v_mul_f32_e32 v12, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v12 = U(r0); }
	// 534: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 535: s_load_dword vcc_lo, s[64:65], 0x2c
	s106 = ubo(64);
	// 536: v_cvt_u32_f32_e32 v9, v17
	if (ex) { v9 = cvt_u32(F(v17)); }
	// 537: v_mad_f32 v17, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 538: v_cvt_u32_f32_e32 v13, v15
	if (ex) { v13 = cvt_u32(F(v15)); }
	// 539: v_lshl_or_b32 v10, v16, 4, 4
	if (ex) { v10 = ((v16 << (0x00000004u & 31u)) | 0x00000004u); }
	// 540: v_fma_f32 v16, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 541: v_log_f32_sdwa v15, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v45))))); }
	// 542: v_cvt_u32_f32_e32 v11, v17
	if (ex) { v11 = cvt_u32(F(v17)); }
	// 543: v_mul_f32_e32 v14, 0x437f0000, v51
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v51)); v14 = U(r0); }
	// 544: v_and_b32_e32 v17, 0xfffff0ff, v10
	if (ex) { v17 = (0xfffff0ffu & v10); }
	// 545: v_and_b32_e32 v9, 0xfff, v9
	if (ex) { v9 = (0x00000fffu & v9); }
	// 546: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 547: v_mad_f32 v10, 0x457ff000, v16, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 548: v_exp_f32_e32 v16, v12
	if (ex) { v16 = U(exp2(flush(F(v12)))); }
	// 549: v_lshl_or_b32 v13, v13, 8, v17
	if (ex) { v13 = ((v13 << (0x00000008u & 31u)) | v17); }
	// 550: v_log_f32_sdwa v17, |v41| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v41))))); }
	// 551: v_lshlrev_b32_e32 v8, 16, v11
	if (ex) { v8 = (v11 << (0x00000010u & 31u)); }
	// 552: v_max_f32_sdwa v12, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v12 = U(cl); }
	// 553: v_mul_f32_e32 v11, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v11 = U(r0); }
	// 554: v_and_b32_e32 v16, 0xf0000ff4, v13
	if (ex) { v16 = (0xf0000ff4u & v13); }
	// 555: v_cvt_pk_u8_f32 v13, v14, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v14), 0x00000003u, 0x00000000u); }
	// 556: v_exp_f32_e32 v14, v15
	if (ex) { v14 = U(exp2(flush(F(v15)))); }
	// 557: v_mul_f32_e32 v15, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v15 = U(r0); }
	// 558: v_lshlrev_b32_e32 v3, 12, v9
	if (ex) { v3 = (v9 << (0x0000000cu & 31u)); }
	// 560: v_lshl_or_b32 v16, vcc_lo, 12, v16
	if (ex) { v16 = ((s106 << (0x0000000cu & 31u)) | v16); }
	// 561: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 562: v_max_f32_sdwa v10, 0, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v46)), 0.0, 1.0); v10 = U(cl); }
	// 563: v_mad_f32 v7, 0x41700000, v12, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 564: v_max_f32_sdwa v6, 0, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v39)), 0.0, 1.0); v6 = U(cl); }
	// 565: v_and_b32_e32 v16, 0xf000fff4, v16
	if (ex) { v16 = (0xf000fff4u & v16); }
	// 566: v_cvt_pk_u8_f32 v11, v11, 2, v13
	if (ex) { v11 = cvt_pk_u8(F(v11), 0x00000002u, v13); }
	// 567: v_mul_f32_e32 v12, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v12 = U(r0); }
	// 568: v_exp_f32_e32 v13, v15
	if (ex) { v13 = U(exp2(flush(F(v15)))); }
	// 569: v_mul_f32_e32 v4, 0x3a83126f, v42
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v42)); v4 = U(r0); }
	// 570: v_or3_b32 v14, 0xf00000, v8, v16
	if (ex) { v14 = (0x00f00000u | v8 | v16); }
	// 571: v_mul_f32_e32 v5, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v5 = U(r0); }
	// 572: v_mul_f32_e32 v8, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v8 = U(r0); }
	// 573: v_and_or_b32 v2, 0xfff, v9, v3
	if (ex) { v2 = ((0x00000fffu & v9) | v3); }
	// 574: v_mul_f32_e32 v3, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v3 = U(r0); }
	// 575: v_and_b32_e32 v9, 0xf0fffff4, v14
	if (ex) { v9 = (0xf0fffff4u & v14); }
	// 576: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 577: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 578: v_cvt_pk_u8_f32 v10, v12, 1, v11
	if (ex) { v10 = cvt_pk_u8(F(v12), 0x00000001u, v11); }
	// 579: v_mul_f32_e32 v11, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v11 = U(r0); }
	// 580: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 581: v_cvt_pkrtz_f16_f32_e64 v5, v8, 0
	if (ex) { v5 = pkrtz(F(v8), F(0x00000000u)); }
	// 582: v_cvt_pkrtz_f16_f32_e32 v0, v0, v19
	if (ex) { v0 = pkrtz(F(v0), F(v19)); }
	// 583: v_cvt_pk_u8_f32 v1, v3, 3, v2
	if (ex) { v1 = cvt_pk_u8(F(v3), 0x00000003u, v2); }
	// 584: v_lshl_or_b32 v3, v7, 24, v9
	if (ex) { v3 = ((v7 << (0x00000018u & 31u)) | v9); }
	// 585: v_cvt_pk_u8_f32 v2, v6, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v6), 0x00000003u, v2); }
	// 586: v_cvt_pk_u8_f32 v6, v11, 0, v10
	if (ex) { v6 = cvt_pk_u8(F(v11), 0x00000000u, v10); }
	ex = m66; // 587: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 588: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 589: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 590: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 591: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 592: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 593: exp mrt5 v4, v4, v5, v5 done compr
}
