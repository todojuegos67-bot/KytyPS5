// GENERADO por tools/rn/escena/gen.py desde 8cf9ce26d7042fca (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 vcc, s[34:35], 0xa0
	s106 = ubo(0);
	s107 = ubo(1);
	// 11: s_load_dwordx2 s[42:43], s[34:35], 0x124
	s42 = ubo(2);
	s43 = ubo(3);
	// 14: s_load_dwordx2 s[40:41], s[34:35], 0xe8
	s40 = ubo(4);
	s41 = ubo(5);
	// 15: s_load_dword s47, s[34:35], 0xa8
	s47 = ubo(6);
	// 16: s_load_dwordx2 s[44:45], s[34:35], 0x88
	s44 = ubo(7);
	s45 = ubo(8);
	// 17: s_load_dword s20, s[34:35], 0x38
	s20 = ubo(9);
	// 18: s_load_dword s46, s[34:35], 0x150
	s46 = ubo(10);
	m32 = ex; // 19: s_mov_b64 s[32:33], exec
	ex = esc_exec_vivo(); // 20: s_wqm_b64 exec, exec
	if (ex) v32 = imov(1, 2, 2); // 22: v_interp_mov_f32_e32 v32, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 23: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 24: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v9 = imov(1, 3, 0); // 25: v_interp_mov_f32_e32 v9, p10, attr1.w
	if (ex) v33 = imov(1, 2, 1); // 26: v_interp_mov_f32_e32 v33, p20, attr1.z
	if (ex) v5 = imov(1, 3, 1); // 27: v_interp_mov_f32_e32 v5, p20, attr1.w
	// 28: v_fma_mix_f32 v7, 1.0, v34, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v32 >> 16u)))); v7 = U(r0); }
	if (ex) v23 = imov(3, 2, 1); // 29: v_interp_mov_f32_e32 v23, p20, attr3.z
	// 30: v_fma_mix_f32 v8, 1.0, v9, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v4))); v8 = U(r0); }
	// 31: v_fma_mix_f32 v6, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v6 = U(r0); }
	// 32: v_fma_mix_f32 v10, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v10 = U(r0); }
	// 33: v_fma_mix_f32 v13, v0, v7, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v32 >> 16u))); v13 = U(r0); }
	// 34: v_fma_mix_f32 v7, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v7 = U(r0); }
	// 35: v_fma_mix_f32 v14, v0, v8, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v4)); v14 = U(r0); }
	if (ex) v5 = imov(3, 0, 0); // 36: v_interp_mov_f32_e32 v5, p10, attr3.x
	// 37: v_fma_mix_f32 v9, 1.0, v9, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v4 >> 16u)))); v9 = U(r0); }
	// 38: v_mac_f32_e32 v13, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v6 = imov(3, 0, 1); // 39: v_interp_mov_f32_e32 v6, p20, attr3.x
	// 40: v_mac_f32_e32 v14, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v18 = imov(3, 2, 0); // 41: v_interp_mov_f32_e32 v18, p10, attr3.z
	// 42: v_fma_mix_f32 v15, v0, v9, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v4 >> 16u))); v15 = U(r0); }
	// 44: v_mul_f32_e32 v11, vcc_lo, v13
	if (ex) { float r0 = esc_fmul(F(s106), F(v13)); v11 = U(r0); }
	if (ex) v4 = imov(3, 1, 0); // 45: v_interp_mov_f32_e32 v4, p10, attr3.y
	// 46: image_sample v[7:8], v[13:14], s[12:19], s[24:27] dmask:0x6 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[1]); v8 = U(r[2]); } }
	// 47: v_mul_f32_e32 v12, vcc_hi, v14
	if (ex) { float r0 = esc_fmul(F(s107), F(v14)); v12 = U(r0); }
	// 48: s_load_dword vcc_hi, s[34:35], 0x90
	s107 = ubo(11);
	// 49: v_mac_f32_e32 v15, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v10 = imov(3, 0, 2); // 50: v_interp_mov_f32_e32 v10, p0, attr3.x
	// 51: s_load_dword vcc_lo, s[34:35], 0x118
	s106 = ubo(12);
	// 52: image_sample v9, v[11:12], s[4:11], s[24:27] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v11), F(v12))); if (ex) { v9 = U(r[0]); } }
	// 54: v_rcp_f32_e32 v29, vcc_lo
	if (ex) { v29 = U((1.0 / flush(F(s106)))); }
	// 55: s_load_dword vcc_lo, s[34:35], 0xd8
	s106 = ubo(13);
	// 56: v_fma_mix_f32 v11, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v11 = U(r0); }
	// 57: v_fma_mix_f32 v12, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v12 = U(r0); }
	// 58: v_fma_mix_f32 v5, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v5 = U(r0); }
	// 59: v_fma_mix_f32 v16, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v16 = U(r0); }
	if (ex) v6 = imov(3, 1, 1); // 60: v_interp_mov_f32_e32 v6, p20, attr3.y
	// 62: v_rcp_f32_e32 v30, vcc_lo
	if (ex) { v30 = U((1.0 / flush(F(s106)))); }
	// 63: v_rcp_f32_e32 v31, s45
	if (ex) { v31 = U((1.0 / flush(F(s45)))); }
	// 64: v_rcp_f32_e32 v35, vcc_hi
	if (ex) { v35 = U((1.0 / flush(F(s107)))); }
	s107 = 0x3d4ccccdu; // 65: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 66: v_fma_mix_f32 v17, v0, v12, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v10 >> 16u))); v17 = U(r0); }
	// 67: v_max_f32_sdwa v12, vcc_hi, s42 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = U(fmax_e(F(s107), F(s42))); }
	// 68: v_max_f32_sdwa v28, vcc_hi, s40 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v28 = U(fmax_e(F(s107), F(s40))); }
	// 69: v_mov_b32_e32 v26, 0x3f4ccccd
	if (ex) { v26 = 0x3f4ccccdu; }
	// 70: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 71: v_mac_f32_e32 v17, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 72: v_fma_mix_f32 v16, v0, v11, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v10)); v16 = U(r0); }
	if (ex) v11 = imov(3, 1, 2); // 73: v_interp_mov_f32_e32 v11, p0, attr3.y
	if (ex) v10 = imov(3, 2, 2); // 74: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 75: v_rcp_f32_e32 v25, v12
	if (ex) { v25 = U((1.0 / flush(F(v12)))); }
	// 76: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 77: v_mac_f32_e32 v16, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 78: v_fma_mix_f32 v5, 1.0, v4, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v11 >> 16u)))); v5 = U(r0); }
	// 79: v_fma_mix_f32 v19, 1.0, v6, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v11 >> 16u)))); v19 = U(r0); }
	// 80: v_fma_mix_f32 v12, 1.0, v6, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v11))); v12 = U(r0); }
	// 81: v_fma_mix_f32 v21, 1.0, v18, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v10))); v21 = U(r0); }
	// 82: v_fma_mix_f32 v41, 1.0, v23, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v10))); v41 = U(r0); }
	// 83: v_fma_mix_f32 v22, v0, v5, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v11 >> 16u))); v22 = U(r0); }
	// 84: v_fma_mix_f32 v20, 1.0, v4, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v11))); v20 = U(r0); }
	// 85: image_sample v[4:6], v[13:14], s[52:59], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 86: v_fma_mix_f32 v21, v0, v21, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v10)); v21 = U(r0); }
	// 87: v_fma_mix_f32 v18, 1.0, v18, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v10 >> 16u)))); v18 = U(r0); }
	// 88: v_mad_f32 v19, v1, v19, v22
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v22); v19 = U(r1); }
	// 89: v_fma_mix_f32 v20, v0, v20, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v11)); v20 = U(r0); }
	if (ex) v11 = imov(2, 0, 2); // 90: v_interp_mov_f32_e32 v11, p0, attr2.x
	// 91: v_mac_f32_e32 v21, v41, v1
	if (ex) { precise float r0 = F(v41) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 92: v_fma_mix_f32 v18, v0, v18, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v10 >> 16u))); v18 = U(r0); }
	// 94: v_mad_f32 v22, 2.0, s41, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s41); precise float r1 = r0 + F(v8); v22 = U(r1); }
	// 95: v_mad_f32 v24, 2.0, s43, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s43); precise float r1 = r0 + F(v7); v24 = U(r1); }
	// 96: v_mad_f32 v27, 2.0, s47, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s47); precise float r1 = r0 + F(v7); v27 = U(r1); }
	// 97: v_fma_mix_f32 v7, 1.0, v23, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v10 >> 16u)))); v7 = U(r0); }
	// 98: v_mul_f32_e32 v41, v16, v21
	if (ex) { float r0 = esc_fmul(F(v16), F(v21)); v41 = U(r0); }
	// 99: v_add_f32_e32 v42, -1.0, v22
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v22)); v42 = U(r0); }
	// 100: v_add_f32_e32 v36, -1.0, v24
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v24)); v36 = U(r0); }
	// 101: v_add_f32_e32 v37, -1.0, v27
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v27)); v37 = U(r0); }
	// 103: v_subrev_f32_e32 v43, s44, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s44)); v43 = U(r0); }
	// 104: v_cvt_f32_i32_e32 v27, v11
	if (ex) { v27 = U(float(int(v11))); }
	// 105: v_mul_f32_sdwa v30, v30, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v30), F(v42)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 106: v_mac_f32_e32 v20, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 107: v_mul_f32_e32 v12, v15, v19
	if (ex) { float r0 = esc_fmul(F(v15), F(v19)); v12 = U(r0); }
	// 108: v_mad_f32 v22, v19, -v17, v41
	if (ex) { precise float r0 = F(v19) * (-F(v17)); precise float r1 = r0 + F(v41); v22 = U(r1); }
	// 109: v_rcp_f32_e32 v41, v28
	if (ex) { v41 = U((1.0 / flush(F(v28)))); }
	// 110: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 111: v_mul_f32_e32 v23, v17, v20
	if (ex) { float r0 = esc_fmul(F(v17), F(v20)); v23 = U(r0); }
	// 112: v_mad_f32 v24, v20, -v16, v12
	if (ex) { precise float r0 = F(v20) * (-F(v16)); precise float r1 = r0 + F(v12); v24 = U(r1); }
	// 113: image_sample v[10:12], v[13:14], s[68:75], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 114: v_mul_f32_e32 v22, v27, v22
	if (ex) { float r0 = esc_fmul(F(v27), F(v22)); v22 = U(r0); }
	// 115: v_mac_f32_e32 v18, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 116: image_sample v[7:9], v[13:14], s[60:67], s[28:31] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[3]); } }
	// 117: v_mac_f32_e64 v23, -v15, v21
	if (ex) { precise float r0 = (-F(v15)) * F(v21); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 118: v_mul_f32_e32 v24, v27, v24
	if (ex) { float r0 = esc_fmul(F(v27), F(v24)); v24 = U(r0); }
	m48 = ex; // 119: s_mov_b64 s[48:49], exec
	// 120: v_mul_f32_e32 v23, v27, v23
	if (ex) { float r0 = esc_fmul(F(v27), F(v23)); v23 = U(r0); }
	// 122: v_mad_f32 v27, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 123: v_mul_f32_sdwa v4, v35, v43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v43)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 124: v_mad_f32 v28, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 125: v_mul_f32_sdwa v5, v31, v37 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v31), F(v37)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 126: v_mul_f32_sdwa v31, v29, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v29), F(v36)); float cl = clamp(r0, 0.0, 1.0); v31 = U(cl); }
	// 127: v_mul_f32_e32 v36, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v36 = U(r0); }
	// 128: v_mul_f32_e32 v42, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v42 = U(r0); }
	// 129: v_add_f32_e32 v4, s40, v30
	if (ex) { float r0 = esc_fadd(F(s40), F(v30)); v4 = U(r0); }
	// 130: v_add_f32_e32 v5, s42, v31
	if (ex) { float r0 = esc_fadd(F(s42), F(v31)); v5 = U(r0); }
	// 131: v_mac_f32_e32 v36, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v36); v36 = U(r1); }
	m106 = ex && !(F(v42) <= F(s20)); // 132: v_cmp_nle_f32_sdwa vcc, v42, s20 src0_sel:DWORD src1_sel:DWORD
	// 133: v_add_f32_sdwa v4, -1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 134: v_add_f32_sdwa v5, -1.0, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 135: v_sub_f32_e32 v29, 1.0, v36
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v36)); v29 = U(r0); }
	// 136: v_cndmask_b32_e32 v30, 0, v42, vcc
	if (ex) { v30 = (m106 ? v42 : 0x00000000u); }
	// 137: v_mul_f32_e32 v31, v41, v4
	if (ex) { float r0 = esc_fmul(F(v41), F(v4)); v31 = U(r0); }
	// 138: v_mul_f32_e32 v5, v25, v5
	if (ex) { float r0 = esc_fmul(F(v25), F(v5)); v5 = U(r0); }
	// 139: v_max_f32_e32 v37, 0, v29
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v29))); }
	m106 = ex && !(F(s46) <= F(s20)); // 140: v_cmp_nle_f32_sdwa vcc, s46, s20 src0_sel:DWORD src1_sel:DWORD
	m2 = ex && !(F(v31) <= F(s20)); // 141: v_cmp_nle_f32_sdwa s[2:3], v31, s20 src0_sel:DWORD src1_sel:DWORD
	m0 = ex && !(F(v5) <= F(s20)); // 142: v_cmp_nle_f32_sdwa s[0:1], v5, s20 src0_sel:DWORD src1_sel:DWORD
	// 143: v_sqrt_f32_e32 v35, v37
	if (ex) { v35 = U(sqrt(flush(F(v37)))); }
	// 144: v_cndmask_b32_sdwa v25, 0, s46, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? s46 : 0x00000000u); }
	// 145: v_cndmask_b32_e64 v29, 0, v31, s[2:3]
	if (ex) { v29 = (m2 ? v31 : 0x00000000u); }
	// 146: v_cndmask_b32_e64 v4, 0, v5, s[0:1]
	if (ex) { v4 = (m0 ? v5 : 0x00000000u); }
	ex = ex && (F(s20) < F(v42)); // 147: v_cmpx_lt_f32_e32 s20, v42
	if (ex) v38 = imov(1, 1, 2); // 149: v_interp_mov_f32_e32 v38, p0, attr1.y
	if (ex) v26 = imov(1, 1, 0); // 150: v_interp_mov_f32_e32 v26, p10, attr1.y
	// 151: v_fma_mix_f32 v39, 1.0, v34, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v32))); v39 = U(r0); }
	if (ex) v34 = imov(1, 1, 1); // 152: v_interp_mov_f32_e32 v34, p20, attr1.y
	// 153: v_fma_mix_f32 v33, 1.0, v33, -v32 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v33 = U(r0); }
	// 154: v_mul_f32_e32 v43, v27, v20
	if (ex) { float r0 = esc_fmul(F(v27), F(v20)); v43 = U(r0); }
	// 155: v_fma_mix_f32 v41, 1.0, v26, -v38 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v38))); v41 = U(r0); }
	// 156: s_load_dwordx2 vcc, s[36:37], 0x2d0
	s106 = ubo(14);
	s107 = ubo(15);
	// 157: v_fma_mix_f32 v42, v0, v39, v32 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32(v32)); v42 = U(r0); }
	// 158: v_fma_mix_f32 v39, 1.0, v26, -v38 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v38 >> 16u)))); v39 = U(r0); }
	// 159: v_mul_f32_e32 v26, v27, v19
	if (ex) { float r0 = esc_fmul(F(v27), F(v19)); v26 = U(r0); }
	// 160: v_fma_mix_f32 v40, v0, v41, v38 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v41), f16tof32(v38)); v40 = U(r0); }
	// 161: v_fma_mix_f32 v41, 1.0, v34, -v38 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v38))); v41 = U(r0); }
	// 162: v_mac_f32_e32 v43, v22, v28
	if (ex) { precise float r0 = F(v22) * F(v28); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 163: v_mac_f32_e32 v42, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 164: v_fma_mix_f32 v33, v0, v39, v38 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32((v38 >> 16u))); v33 = U(r0); }
	// 165: v_fma_mix_f32 v38, 1.0, v34, -v38 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v38 >> 16u)))); v38 = U(r0); }
	// 166: v_mac_f32_e32 v40, v41, v1
	if (ex) { precise float r0 = F(v41) * F(v1); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 167: v_mad_f32 v32, v35, v15, v43
	if (ex) { precise float r0 = F(v35) * F(v15); precise float r1 = r0 + F(v43); v32 = U(r1); }
	// 168: v_mul_f32_e32 v34, v27, v21
	if (ex) { float r0 = esc_fmul(F(v27), F(v21)); v34 = U(r0); }
	// 169: v_mac_f32_e32 v26, v23, v28
	if (ex) { precise float r0 = F(v23) * F(v28); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 170: v_mac_f32_e32 v33, v38, v1
	if (ex) { precise float r0 = F(v38) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 172: v_add_f32_e32 v38, vcc_lo, v40
	if (ex) { float r0 = esc_fadd(F(s106), F(v40)); v38 = U(r0); }
	// 173: v_mul_f32_e32 v43, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v43 = U(r0); }
	// 174: v_mac_f32_e32 v34, v24, v28
	if (ex) { precise float r0 = F(v24) * F(v28); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 175: s_load_dwordx8 s[0:7], s[34:35], 0x60
	s0 = ubo(16);
	s1 = ubo(17);
	s2 = ubo(18);
	s4 = ubo(19);
	s5 = ubo(20);
	s6 = ubo(21);
	// 176: v_add_f32_e32 v39, vcc_hi, v33
	if (ex) { float r0 = esc_fadd(F(s107), F(v33)); v39 = U(r0); }
	// 177: v_sub_f32_e32 v38, vcc_lo, v38
	if (ex) { float r0 = esc_fsub(F(s106), F(v38)); v38 = U(r0); }
	// 178: s_load_dword vcc_lo, s[36:37], 0x2d8
	s106 = ubo(22);
	// 180: v_add_f32_e32 v41, vcc_lo, v42
	if (ex) { float r0 = esc_fadd(F(s106), F(v42)); v41 = U(r0); }
	// 181: v_mad_f32 v33, v35, v16, v26
	if (ex) { precise float r0 = F(v35) * F(v16); precise float r1 = r0 + F(v26); v33 = U(r1); }
	// 182: v_sub_f32_e32 v39, vcc_hi, v39
	if (ex) { float r0 = esc_fsub(F(s107), F(v39)); v39 = U(r0); }
	// 183: v_mul_f32_e32 v42, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v42 = U(r0); }
	// 184: v_mac_f32_e32 v34, v17, v35
	if (ex) { precise float r0 = F(v17) * F(v35); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 185: v_sub_f32_e32 v40, vcc_lo, v41
	if (ex) { float r0 = esc_fsub(F(s106), F(v41)); v40 = U(r0); }
	// 186: v_mac_f32_e32 v43, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 187: v_mov_b32_e32 v26, 1.0
	if (ex) { v26 = 0x3f800000u; }
	// 188: v_mad_f32 v41, v39, v39, v42
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v42); v41 = U(r1); }
	// 189: v_mad_f32 v42, v34, v34, v43
	if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v43); v42 = U(r1); }
	// 190: v_mad_f32 v43, v40, v40, v41
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v41); v43 = U(r1); }
	// 191: v_rsq_f32_e32 v41, v42
	if (ex) { v41 = U(inversesqrt(flush(F(v42)))); }
	// 192: v_rsq_f32_e32 v42, v43
	if (ex) { v42 = U(inversesqrt(flush(F(v43)))); }
	// 193: v_mul_f32_e32 v38, v42, v38
	if (ex) { float r0 = esc_fmul(F(v42), F(v38)); v38 = U(r0); }
	// 194: v_mul_f32_e32 v39, v42, v39
	if (ex) { float r0 = esc_fmul(F(v42), F(v39)); v39 = U(r0); }
	// 195: v_mul_f32_e32 v40, v42, v40
	if (ex) { float r0 = esc_fmul(F(v42), F(v40)); v40 = U(r0); }
	// 196: v_mul_f32_e32 v32, v32, v38
	if (ex) { float r0 = esc_fmul(F(v32), F(v38)); v32 = U(r0); }
	// 197: v_mac_f32_e32 v32, v39, v33
	if (ex) { precise float r0 = F(v39) * F(v33); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 198: v_mac_f32_e32 v32, v40, v34
	if (ex) { precise float r0 = F(v40) * F(v34); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 199: v_mul_f32_sdwa v40, v41, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v41), F(v32)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 200: v_sub_f32_e32 v34, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v34 = U(r0); }
	// 201: v_fma_f32 v32, 0x3ecccccd, -v40, 0x3ecccccd
	if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v40)), F(0x3ecccccdu)); v32 = U(r0); }
	// 202: v_add_f32_e32 v38, s4, v40
	if (ex) { float r0 = esc_fadd(F(s4), F(v40)); v38 = U(r0); }
	// 203: v_add_f32_e32 v39, s5, v40
	if (ex) { float r0 = esc_fadd(F(s5), F(v40)); v39 = U(r0); }
	// 204: v_add_f32_e32 v43, s6, v40
	if (ex) { float r0 = esc_fadd(F(s6), F(v40)); v43 = U(r0); }
	// 205: v_log_f32_e32 v41, v34
	if (ex) { v41 = U(log2(flush(F(v34)))); }
	// 206: v_mul_f32_e32 v34, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v34 = U(r0); }
	// 207: v_mac_f32_e64 v38, -s4, v40 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v40); precise float r1 = r0 + F(v38); float cl = clamp(r1, 0.0, 1.0); v38 = U(cl); }
	// 208: v_mac_f32_e64 v39, -s5, v40 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v40); precise float r1 = r0 + F(v39); float cl = clamp(r1, 0.0, 1.0); v39 = U(cl); }
	// 209: v_mac_f32_e64 v43, -s6, v40 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v40); precise float r1 = r0 + F(v43); float cl = clamp(r1, 0.0, 1.0); v43 = U(cl); }
	// 210: v_fmac_f32_e32 v41, 4.0, v41
	if (ex) { precise float r0 = F(0x40800000u) * F(v41); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 211: v_log_f32_e32 v40, v34
	if (ex) { v40 = U(log2(flush(F(v34)))); }
	// 212: v_mul_f32_e32 v33, s0, v38
	if (ex) { float r0 = esc_fmul(F(s0), F(v38)); v33 = U(r0); }
	// 213: v_mul_f32_e32 v34, s1, v39
	if (ex) { float r0 = esc_fmul(F(s1), F(v39)); v34 = U(r0); }
	// 214: v_mul_f32_e32 v38, s2, v43
	if (ex) { float r0 = esc_fmul(F(s2), F(v43)); v38 = U(r0); }
	// 215: v_exp_f32_e32 v41, v41
	if (ex) { v41 = U(exp2(flush(F(v41)))); }
	// 216: v_fmac_f32_e32 v40, 4.0, v40
	if (ex) { precise float r0 = F(0x40800000u) * F(v40); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 217: v_sub_f32_e32 v32, v32, v41
	if (ex) { float r0 = esc_fsub(F(v32), F(v41)); v32 = U(r0); }
	// 218: v_exp_f32_sdwa v40, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v40))), 0.0, 1.0); v40 = U(cl); }
	// 219: v_mac_f32_e32 v41, 0.5, v32
	if (ex) { precise float r0 = F(0x3f000000u) * F(v32); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 220: v_mul_f32_e32 v32, 0x3dcccccd, v40
	if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v40)); v32 = U(r0); }
	// 221: v_mad_f32 v33, v33, v41, v32
	if (ex) { precise float r0 = F(v33) * F(v41); precise float r1 = r0 + F(v32); v33 = U(r1); }
	// 222: v_mad_f32 v34, v34, v41, v32
	if (ex) { precise float r0 = F(v34) * F(v41); precise float r1 = r0 + F(v32); v34 = U(r1); }
	// 223: v_mac_f32_e32 v32, v41, v38
	if (ex) { precise float r0 = F(v41) * F(v38); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 225: v_add_f32_sdwa v38, v33, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v33), F(v10)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 226: v_add_f32_sdwa v39, v34, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v34), F(v11)); float cl = clamp(r0, 0.0, 1.0); v39 = U(cl); }
	// 227: v_add_f32_sdwa v40, v32, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v32), F(v12)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	ex = m48; // 228: s_mov_b64 exec, s[48:49]
	// 229: v_add_f32_e32 v32, v37, v36
	if (ex) { float r0 = esc_fadd(F(v37), F(v36)); v32 = U(r0); }
	// 231: v_sub_f32_e32 v33, v38, v10
	if (ex) { float r0 = esc_fsub(F(v38), F(v10)); v33 = U(r0); }
	// 232: v_sub_f32_e32 v34, v39, v11
	if (ex) { float r0 = esc_fsub(F(v39), F(v11)); v34 = U(r0); }
	// 233: v_sub_f32_e32 v36, v40, v12
	if (ex) { float r0 = esc_fsub(F(v40), F(v12)); v36 = U(r0); }
	// 235: v_sub_f32_e32 v37, v26, v7
	if (ex) { float r0 = esc_fsub(F(v26), F(v7)); v37 = U(r0); }
	// 236: v_rsq_f32_e32 v26, v32
	if (ex) { v26 = U(inversesqrt(flush(F(v32)))); }
	// 237: v_mac_f32_e32 v10, v33, v30
	if (ex) { precise float r0 = F(v33) * F(v30); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 238: v_mac_f32_e32 v11, v34, v30
	if (ex) { precise float r0 = F(v34) * F(v30); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 239: v_mad_f32 v38, v30, v36, v12
	if (ex) { precise float r0 = F(v30) * F(v36); precise float r1 = r0 + F(v12); v38 = U(r1); }
	// 240: v_mad_f32 v36, -v9, v30, v9
	if (ex) { precise float r0 = (-F(v9)) * F(v30); precise float r1 = r0 + F(v9); v36 = U(r1); }
	// 241: v_mul_f32_e32 v33, v26, v27
	if (ex) { float r0 = esc_fmul(F(v26), F(v27)); v33 = U(r0); }
	// 242: v_mul_f32_e32 v32, v26, v28
	if (ex) { float r0 = esc_fmul(F(v26), F(v28)); v32 = U(r0); }
	// 243: v_mul_f32_e32 v28, v26, v35
	if (ex) { float r0 = esc_fmul(F(v26), F(v35)); v28 = U(r0); }
	// 244: v_mov_b32_e32 v26, 0x3f4ccccd
	if (ex) { v26 = 0x3f4ccccdu; }
	// 245: v_mov_b32_e32 v27, 1.0
	if (ex) { v27 = 0x3f800000u; }
	// 246: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 247: v_mac_f32_e32 v7, v37, v30
	if (ex) { precise float r0 = F(v37) * F(v30); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 248: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	ex = ex && (F(s20) < F(v31)); // 249: v_cmpx_lt_f32_e32 s20, v31
	// 251: s_load_dword vcc_lo, s[34:35], 0xdc
	s106 = ubo(23);
	// 252: s_load_dwordx4 s[0:3], s[34:35], 0xc0
	s0 = ubo(24);
	s1 = ubo(25);
	s2 = ubo(26);
	// 254: v_mov_b32_e32 v26, vcc_lo
	if (ex) { v26 = s106; }
	// 255: v_mov_b32_e32 v27, s0
	if (ex) { v27 = s0; }
	// 256: v_mov_b32_e32 v30, s1
	if (ex) { v30 = s1; }
	// 257: v_mov_b32_e32 v34, s2
	if (ex) { v34 = s2; }
	ex = m48; // 258: s_mov_b64 exec, s[48:49]
	m106 = m48; // 259: s_mov_b64 vcc, s[48:49]
	// 260: v_sub_f32_e32 v27, v27, v10
	if (ex) { float r0 = esc_fsub(F(v27), F(v10)); v27 = U(r0); }
	// 261: v_sub_f32_e32 v30, v30, v11
	if (ex) { float r0 = esc_fsub(F(v30), F(v11)); v30 = U(r0); }
	// 262: v_sub_f32_e32 v31, v34, v38
	if (ex) { float r0 = esc_fsub(F(v34), F(v38)); v31 = U(r0); }
	// 263: v_sub_f32_e32 v26, v26, v7
	if (ex) { float r0 = esc_fsub(F(v26), F(v7)); v26 = U(r0); }
	// 264: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 265: v_mad_f32 v34, v29, v27, v10
	if (ex) { precise float r0 = F(v29) * F(v27); precise float r1 = r0 + F(v10); v34 = U(r1); }
	// 266: v_mad_f32 v35, v29, v30, v11
	if (ex) { precise float r0 = F(v29) * F(v30); precise float r1 = r0 + F(v11); v35 = U(r1); }
	// 267: v_mac_f32_e64 v36, v29, -v36
	if (ex) { precise float r0 = F(v29) * (-F(v36)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 268: v_mac_f32_e32 v38, v31, v29
	if (ex) { precise float r0 = F(v31) * F(v29); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 269: v_mac_f32_e32 v7, v26, v29
	if (ex) { precise float r0 = F(v26) * F(v29); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 270: v_mov_b32_e32 v26, 1.0
	if (ex) { v26 = 0x3f800000u; }
	// 271: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	ex = ex && (F(s20) < F(v5)); // 272: v_cmpx_lt_f32_e32 s20, v5
	// 274: s_load_dwordx4 s[0:3], s[34:35], 0x100
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	// 276: v_mov_b32_e32 v26, s0
	if (ex) { v26 = s0; }
	// 277: v_mov_b32_e32 v29, s1
	if (ex) { v29 = s1; }
	// 278: v_mov_b32_e32 v12, s2
	if (ex) { v12 = s2; }
	ex = m106; // 279: s_mov_b64 exec, vcc
	// 280: v_sub_f32_e32 v26, v26, v34
	if (ex) { float r0 = esc_fsub(F(v26), F(v34)); v26 = U(r0); }
	// 281: v_sub_f32_e32 v29, v29, v35
	if (ex) { float r0 = esc_fsub(F(v29), F(v35)); v29 = U(r0); }
	// 282: v_sub_f32_e32 v30, v12, v38
	if (ex) { float r0 = esc_fsub(F(v12), F(v38)); v30 = U(r0); }
	// 283: v_sub_f32_e32 v5, 0x3f4ccccd, v7
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v7)); v5 = U(r0); }
	m106 = ex && (F(s46) > F(s20)); // 284: v_cmp_gt_f32_sdwa vcc, s46, s20 src0_sel:DWORD src1_sel:DWORD
	// 285: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 286: v_mac_f32_e32 v34, v26, v4
	if (ex) { precise float r0 = F(v26) * F(v4); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 287: v_mad_f32 v27, v4, v30, v38
	if (ex) { precise float r0 = F(v4) * F(v30); precise float r1 = r0 + F(v38); v27 = U(r1); }
	// 288: v_mac_f32_e32 v35, v29, v4
	if (ex) { precise float r0 = F(v29) * F(v4); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 289: v_mac_f32_e32 v7, v5, v4
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 290: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 291: v_mac_f32_e64 v36, v4, -v36
	if (ex) { precise float r0 = F(v4) * (-F(v36)); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 292: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	bool c292 = m106; // 293: s_cbranch_vccz 32 (uniforme: vcc de dos escalares)
	if (c292) {
		// 294: s_load_dword s20, s[36:37], 0x300
		s20 = ubo(30);
		// 295: s_load_dwordx2 vcc, s[34:35], 0x148
		s106 = ubo(31);
		s107 = ubo(32);
		// 297: v_mad_f32 v4, s20, vcc_lo, v13
		if (ex) { precise float r0 = F(s20) * F(s106); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 298: v_mad_f32 v5, s20, vcc_hi, v14
		if (ex) { precise float r0 = F(s20) * F(s107); precise float r1 = r0 + F(v14); v5 = U(r1); }
		// 302: image_sample v[9:11], v[13:14], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
		// 303: s_load_dword s21, s[36:37], 0x970
		s21 = ubo(33);
		// 304: image_sample v4, v[4:5], s[8:15], s[16:19] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
		// 305: s_load_dword vcc_lo, s[34:35], 0x140
		s106 = ubo(34);
		// 307: v_mul_f32_sdwa v5, s21, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s21), F(s106)); v5 = U(r0); }
		// 309: v_mul_f32_e32 v13, v5, v9
		if (ex) { float r0 = esc_fmul(F(v5), F(v9)); v13 = U(r0); }
		// 311: v_mul_f32_e32 v9, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v9 = U(r0); }
		// 312: v_mul_f32_e32 v4, v13, v4
		if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v4 = U(r0); }
		// 313: v_mul_f32_e32 v5, v9, v10
		if (ex) { float r0 = esc_fmul(F(v9), F(v10)); v5 = U(r0); }
		// 314: v_mul_f32_e32 v10, v9, v11
		if (ex) { float r0 = esc_fmul(F(v9), F(v11)); v10 = U(r0); }
	}
	// 315: v_mul_f32_e32 v11, v20, v33
	if (ex) { float r0 = esc_fmul(F(v20), F(v33)); v11 = U(r0); }
	// 316: v_mul_f32_e32 v13, v19, v33
	if (ex) { float r0 = esc_fmul(F(v19), F(v33)); v13 = U(r0); }
	// 317: v_interp_p1_f32_e32 v19, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 318: v_mul_f32_e32 v20, v21, v33
	if (ex) { float r0 = esc_fmul(F(v21), F(v33)); v20 = U(r0); }
	// 319: v_interp_p1_f32_e32 v9, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 320: v_mad_f32 v14, v22, v32, v11
	if (ex) { precise float r0 = F(v22) * F(v32); precise float r1 = r0 + F(v11); v14 = U(r1); }
	// 321: v_mad_f32 v11, v23, v32, v13
	if (ex) { precise float r0 = F(v23) * F(v32); precise float r1 = r0 + F(v13); v11 = U(r1); }
	if (ex) v19 = iattr(0, 2); // 322: v_interp_p2_f32_e32 v19, v1, attr0.z
	// 323: v_mac_f32_e32 v20, v32, v24
	if (ex) { precise float r0 = F(v32) * F(v24); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 324: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 325: v_mac_f32_e32 v14, v28, v15
	if (ex) { precise float r0 = F(v28) * F(v15); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 326: v_mac_f32_e32 v11, v28, v16
	if (ex) { precise float r0 = F(v28) * F(v16); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v9 = iattr(0, 1); // 327: v_interp_p2_f32_e32 v9, v1, attr0.y
	// 328: v_mad_f32 v13, v17, v28, v20
	if (ex) { precise float r0 = F(v17) * F(v28); precise float r1 = r0 + F(v20); v13 = U(r1); }
	// 329: v_rcp_f32_e32 v20, v19
	if (ex) { v20 = U((1.0 / flush(F(v19)))); }
	// 330: v_mul_f32_e32 v19, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v19 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 331: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 332: s_load_dword vcc_lo, s[34:35], 0x20
	s106 = ubo(35);
	// 333: s_load_dwordx2 s[0:1], s[36:37], 0x2a8
	s0 = ubo(36);
	s1 = ubo(37);
	// 334: v_mul_f32_e32 v9, v20, v9
	if (ex) { float r0 = esc_fmul(F(v20), F(v9)); v9 = U(r0); }
	// 335: v_mac_f32_e32 v19, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 336: v_mul_f32_e32 v20, v20, v0
	if (ex) { float r0 = esc_fmul(F(v20), F(v0)); v20 = U(r0); }
	// 338: v_mul_f32_sdwa v1, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 339: v_mul_f32_e32 v4, v4, v25
	if (ex) { float r0 = esc_fmul(F(v4), F(v25)); v4 = U(r0); }
	// 340: v_mad_f32 v0, -0.5, v9, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 341: v_mac_f32_e32 v19, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 342: v_mad_f32 v23, 0.5, v20, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 343: v_mul_f32_e32 v9, v5, v25
	if (ex) { float r0 = esc_fmul(F(v5), F(v25)); v9 = U(r0); }
	// 344: v_mul_f32_e32 v5, v10, v25
	if (ex) { float r0 = esc_fmul(F(v10), F(v25)); v5 = U(r0); }
	// 345: v_mad_f32 v0, v3, s1, -v0
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 346: v_rsq_f32_e32 v10, v19
	if (ex) { v10 = U(inversesqrt(flush(F(v19)))); }
	// 347: v_mad_f32 v23, s0, v2, -v23
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v23)); v23 = U(r1); }
	m2 = ex; // 348: s_mov_b64 s[2:3], exec
	// 349: v_mul_f32_e32 v14, v10, v14
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); v14 = U(r0); }
	// 350: v_mul_f32_e32 v19, v10, v13
	if (ex) { float r0 = esc_fmul(F(v10), F(v13)); v19 = U(r0); }
	// 351: v_mul_f32_e32 v3, v10, v11
	if (ex) { float r0 = esc_fmul(F(v10), F(v11)); v3 = U(r0); }
	// 352: v_mad_f32 v2, |v10|, |v11|, |v14|
	if (ex) { precise float r0 = abs(F(v10)) * abs(F(v11)); precise float r1 = r0 + abs(F(v14)); v2 = U(r1); }
	// 353: v_mac_f32_e64 v2, |v13|, |v10|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v10)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 354: v_rcp_f32_e32 v10, v2
	if (ex) { v10 = U((1.0 / flush(F(v2)))); }
	// 355: v_mul_f32_e32 v11, v10, v19
	if (ex) { float r0 = esc_fmul(F(v10), F(v19)); v11 = U(r0); }
	// 356: v_mul_f32_e32 v13, v10, v14
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); v13 = U(r0); }
	// 357: v_mul_f32_e32 v10, v10, v3
	if (ex) { float r0 = esc_fmul(F(v10), F(v3)); v10 = U(r0); }
	// 358: v_mov_b32_e32 v3, v13
	if (ex) { v3 = v13; }
	ex = ex && !(F(v11) >= F(0x00000000u)); // 359: v_cmpx_nge_f32_sdwa v11, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 361: v_cmp_le_f32_e32 vcc, 0, v13
	// 362: v_add_f32_sdwa v3, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v3 = U(r0); }
	// 363: v_add_f32_sdwa v11, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v11 = U(r0); }
	// 364: v_cndmask_b32_sdwa v3, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v3 = (m106 ? U((-F(v3))) : v3); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 365: v_cmp_le_f32_e32 vcc, 0, v10
	// 366: v_cndmask_b32_sdwa v10, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v11))) : v11); }
	ex = m2; // 367: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 368: s_bfm_b32 vcc_lo, 4, 20
	// 369: v_max_f32_sdwa v13, 0, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v18)), 0.0, 1.0); v13 = U(cl); }
	// 370: v_max_f32_sdwa v14, 0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v36)), 0.0, 1.0); v14 = U(cl); }
	// 371: v_fma_f32 v10, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 372: v_log_f32_sdwa v18, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v27))))); }
	// 373: v_log_f32_sdwa v11, |v35| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v35))))); }
	// 374: v_mad_f32 v19, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 375: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 376: v_mad_f32 v20, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 377: v_mul_f32_e32 v18, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v18 = U(r0); }
	// 378: v_add_f32_sdwa v13, |v15|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v15)), abs(F(v16))); v13 = U(r0); }
	// 379: v_cvt_u32_f32_e32 v19, v19
	if (ex) { v19 = cvt_u32(F(v19)); }
	// 380: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 381: v_cvt_u32_f32_e32 v14, v20
	if (ex) { v14 = cvt_u32(F(v20)); }
	// 382: v_fma_f32 v3, 0.5, v3, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v3), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 383: v_exp_f32_e32 v18, v18
	if (ex) { v18 = U(exp2(flush(F(v18)))); }
	// 384: v_lshl_or_b32 v22, v19, 4, 1
	if (ex) { v22 = ((v19 << (0x00000004u & 31u)) | 0x00000001u); }
	// 385: v_mul_f32_e32 v21, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v21 = U(r0); }
	// 386: v_mul_f32_e32 v8, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v8 = U(r0); }
	// 387: v_log_f32_sdwa v19, |v34| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v34))))); }
	// 388: v_add_f32_sdwa v20, v13, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v13), abs(F(v17))); v20 = U(r0); }
	// 389: v_and_b32_e32 v22, 0xfffff0ff, v22
	if (ex) { v22 = (0xfffff0ffu & v22); }
	// 390: v_and_b32_e32 v11, 0xfff, v14
	if (ex) { v11 = (0x00000fffu & v14); }
	// 391: v_mad_f32 v12, 0x457ff000, v3, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v3); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 392: v_mul_f32_e32 v3, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v3 = U(r0); }
	// 393: v_cvt_pk_u8_f32 v13, v21, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v21), 0x00000003u, 0x00000000u); }
	// 394: v_lshl_or_b32 v18, v10, 8, v22
	if (ex) { v18 = ((v10 << (0x00000008u & 31u)) | v22); }
	// 395: v_exp_f32_e32 v10, v8
	if (ex) { v10 = U(exp2(flush(F(v8)))); }
	// 396: v_mul_f32_e32 v14, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v14 = U(r0); }
	// 397: v_rcp_f32_e32 v8, v20
	if (ex) { v8 = U((1.0 / flush(F(v20)))); }
	// 398: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 399: v_or_b32_e32 v18, 0x8000, v18
	if (ex) { v18 = (0x00008000u | v18); }
	// 400: v_lshlrev_b32_e32 v11, 12, v11
	if (ex) { v11 = (v11 << (0x0000000cu & 31u)); }
	// 401: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 402: v_max_f32_sdwa v7, 0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v7)), 0.0, 1.0); v7 = U(cl); }
	// 403: v_cvt_pk_u8_f32 v3, v3, 2, v13
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000002u, v13); }
	// 404: v_mul_f32_e32 v13, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v13 = U(r0); }
	// 405: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 406: v_mul_f32_e32 v10, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v10 = U(r0); }
	// 407: v_and_or_b32 v17, 0xff008ff1, v18, vcc_lo
	if (ex) { v17 = ((0xff008ff1u & v18) | s106); }
	// 408: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 409: v_and_or_b32 v11, 0xfff, v12, v11
	if (ex) { v11 = ((0x00000fffu & v12) | v11); }
	// 410: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 411: v_cvt_pk_u8_f32 v13, v13, 1, v3
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v3); }
	// 412: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 413: v_mul_f32_e32 v12, v8, v15
	if (ex) { float r0 = esc_fmul(F(v8), F(v15)); v12 = U(r0); }
	// 414: v_cvt_pk_u8_f32 v3, v6, 3, v17
	if (ex) { v3 = cvt_pk_u8(F(v6), 0x00000003u, v17); }
	// 415: v_cvt_pk_u8_f32 v6, v7, 3, v11
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v11); }
	// 416: v_mul_f32_e32 v8, v8, v16
	if (ex) { float r0 = esc_fmul(F(v8), F(v16)); v8 = U(r0); }
	// 417: v_cvt_pk_u8_f32 v7, v14, 0, v13
	if (ex) { v7 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 418: v_mov_b32_e32 v11, v12
	if (ex) { v11 = v12; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 419: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 421: v_cmp_le_f32_e32 vcc, 0, v12
	// 422: v_add_f32_sdwa v10, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v10 = U(r0); }
	// 423: v_cndmask_b32_sdwa v11, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v8)); // 424: v_cmp_le_f32_e32 vcc, 0, v8
	// 425: v_add_f32_sdwa v8, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v8 = U(r0); }
	// 426: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	ex = m2; // 427: s_mov_b64 exec, s[2:3]
	// 428: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 429: v_fma_f32 v10, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 430: v_max_f32_sdwa v11, 0, v1 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v1)), 0.0, 1.0); v11 = U(cl); }
	// 431: v_mul_f32_e32 v1, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v1 = U(r0); }
	// 432: v_mul_f32_e32 v4, 0x3a83126f, v9
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v9)); v4 = U(r0); }
	// 433: v_mad_f32 v8, 0x437f0000, v8, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 434: v_mad_f32 v9, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 435: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 436: v_mul_f32_e32 v5, 0x3a83126f, v5
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v5)); v5 = U(r0); }
	// 437: v_cvt_pkrtz_f16_f32_e32 v1, v1, v4
	if (ex) { v1 = pkrtz(F(v1), F(v4)); }
	// 438: v_cvt_u32_f32_sdwa v8, v8 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v8 = (v8 & 0xff00ffffu) | ((cvt_u32(F(v8)) & 0xffu) << 16u); }
	// 439: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 440: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 441: v_cvt_pkrtz_f16_f32_e64 v4, v5, 0
	if (ex) { v4 = pkrtz(F(v5), F(0x00000000u)); }
	// 442: v_cvt_pkrtz_f16_f32_e32 v0, v23, v0
	if (ex) { v0 = pkrtz(F(v23), F(v0)); }
	// 443: v_lshlrev_b32_sdwa v2, 8, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v2 = (((v8 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 444: v_and_or_b32 v2, 0xff, v9, v2
	if (ex) { v2 = ((0x000000ffu & v9) | v2); }
	// 445: v_lshl_or_b32 v2, v10, 16, v2
	if (ex) { v2 = ((v10 << (0x00000010u & 31u)) | v2); }
	// 446: v_and_b32_e32 v2, 0xf0ffffff, v2
	if (ex) { v2 = (0xf0ffffffu & v2); }
	ex = m32; // 447: s_mov_b64 exec, s[32:33]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 448: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 449: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 450: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 451: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 452: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v4, 0u, 0u); // 453: exp mrt5 v1, v1, v4, v4 done compr
}
