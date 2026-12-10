// GENERADO por tools/rn/escena/gen.py desde eb05d697a9a397ba (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s107 = 0x3d4ccccdu; // 4: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 6: s_load_dwordx2 s[62:63], s[56:57], 0xd8
	s62 = ubo(0);
	s63 = ubo(1);
	// 8: s_load_dword vcc_lo, s[56:57], 0x108
	s106 = ubo(2);
	// 10: s_load_dwordx2 s[2:3], s[56:57], 0x114
	s2 = ubo(3);
	s3 = ubo(4);
	// 11: s_load_dwordx2 s[64:65], s[56:57], 0x1b0
	s64 = ubo(5);
	s65 = ubo(6);
	// 13: s_load_dword s68, s[56:57], 0x88
	s68 = ubo(7);
	// 15: s_load_dword s66, s[56:57], 0x38
	s66 = ubo(8);
	// 16: s_load_dword s67, s[56:57], 0x140
	s67 = ubo(9);
	m58 = ex; // 17: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 18: s_wqm_b64 exec, exec
	if (ex) v24 = imov(1, 2, 2); // 21: v_interp_mov_f32_e32 v24, p0, attr1.z
	if (ex) v28 = imov(1, 2, 0); // 22: v_interp_mov_f32_e32 v28, p10, attr1.z
	if (ex) v9 = imov(1, 3, 2); // 23: v_interp_mov_f32_e32 v9, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 24: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v7 = imov(1, 3, 1); // 25: v_interp_mov_f32_e32 v7, p20, attr1.w
	if (ex) v25 = imov(1, 2, 1); // 26: v_interp_mov_f32_e32 v25, p20, attr1.z
	// 27: v_fma_mix_f32 v11, 1.0, v28, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v24 >> 16u)))); v11 = U(r0); }
	// 28: v_max_f32_sdwa v13, vcc_hi, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = U(fmax_e(F(s107), F(s62))); }
	// 29: v_fma_mix_f32 v10, 1.0, v5, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v9 >> 16u)))); v10 = U(r0); }
	// 30: v_fma_mix_f32 v4, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v4 = U(r0); }
	// 31: v_fma_mix_f32 v5, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v5 = U(r0); }
	// 32: v_fma_mix_f32 v15, v0, v11, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v24 >> 16u))); v15 = U(r0); }
	if (ex) v11 = imov(3, 2, 0); // 33: v_interp_mov_f32_e32 v11, p10, attr3.z
	if (ex) v6 = imov(3, 3, 0); // 34: v_interp_mov_f32_e32 v6, p10, attr3.w
	// 35: v_fma_mix_f32 v16, v0, v4, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v9)); v16 = U(r0); }
	// 36: v_fma_mix_f32 v8, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v8 = U(r0); }
	// 37: v_fma_mix_f32 v7, 1.0, v25, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v24 >> 16u)))); v7 = U(r0); }
	if (ex) v4 = imov(3, 0, 1); // 39: v_interp_mov_f32_e32 v4, p20, attr3.x
	// 40: v_mac_f32_e32 v16, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v5 = imov(3, 3, 2); // 41: v_interp_mov_f32_e32 v5, p0, attr3.w
	// 42: v_mac_f32_e32 v15, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 44: v_fma_mix_f32 v17, v0, v10, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v9 >> 16u))); v17 = U(r0); }
	if (ex) v10 = imov(3, 2, 2); // 45: v_interp_mov_f32_e32 v10, p0, attr3.z
	// 46: v_fma_mix_f32 v6, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v6 = U(r0); }
	if (ex) v9 = imov(2, 0, 2); // 47: v_interp_mov_f32_e32 v9, p0, attr2.x
	// 48: s_load_dwordx2 s[0:1], s[60:61], 0x6b4
	s0 = ubo(10);
	s1 = ubo(11);
	// 49: v_mac_f32_e32 v17, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 50: v_fma_mix_f32 v14, 1.0, v11, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v10))); v14 = U(r0); }
	// 51: v_fma_mix_f32 v19, 1.0, v11, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v10 >> 16u)))); v19 = U(r0); }
	// 52: v_fma_mix_f32 v21, v0, v6, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v5)); v21 = U(r0); }
	// 53: v_max_f32_sdwa v6, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = U(fmax_e(F(s107), F(s2))); }
	// 54: v_rcp_f32_e32 v12, vcc_lo
	if (ex) { v12 = U((1.0 / flush(F(s106)))); }
	// 55: s_load_dword vcc_lo, s[56:57], 0x19c
	s106 = ubo(12);
	// 56: v_fma_mix_f32 v20, v0, v14, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v10)); v20 = U(r0); }
	if (ex) v14 = imov(3, 3, 1); // 57: v_interp_mov_f32_e32 v14, p20, attr3.w
	// 58: v_rcp_f32_e32 v26, v13
	if (ex) { v26 = U((1.0 / flush(F(v13)))); }
	if (ex) v13 = imov(3, 2, 1); // 59: v_interp_mov_f32_e32 v13, p20, attr3.z
	// 60: v_rcp_f32_e32 v36, v6
	if (ex) { v36 = U((1.0 / flush(F(v6)))); }
	if (ex) v6 = imov(3, 1, 0); // 61: v_interp_mov_f32_e32 v6, p10, attr3.y
	// 62: v_fma_mix_f32 v5, 1.0, v14, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v5))); v5 = U(r0); }
	// 63: v_cvt_f32_i32_e32 v27, v9
	if (ex) { v27 = U(float(int(v9))); }
	// 65: image_sample v[7:9], v[15:16], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v15), F(v16))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 66: v_fma_mix_f32 v11, 1.0, v13, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	m22 = ex && (F(s0) >= F(0x00000000u)); // 67: v_cmp_ge_f32_sdwa s[22:23], s0, 0 src0_sel:DWORD src1_sel:DWORD
	// 68: v_mac_f32_e32 v21, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v5 = imov(3, 1, 2); // 69: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 70: v_fma_mix_f32 v18, 1.0, v13, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v10))); v18 = U(r0); }
	// 71: v_fma_mix_f32 v10, v0, v19, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v10 >> 16u))); v10 = U(r0); }
	// 72: v_rcp_f32_e32 v19, vcc_lo
	if (ex) { v19 = U((1.0 / flush(F(s106)))); }
	if (ex) v13 = imov(3, 0, 2); // 73: v_interp_mov_f32_e32 v13, p0, attr3.x
	// 74: v_fma_mix_f32 v14, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v14 = U(r0); }
	// 75: s_load_dword vcc_lo, s[56:57], 0x78
	s106 = ubo(13);
	// 76: v_mac_f32_e32 v10, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 77: v_mul_f32_sdwa v11, s64, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s64), F(v19)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 79: v_rcp_f32_e32 v23, vcc_lo
	if (ex) { v23 = U((1.0 / flush(F(s106)))); }
	// 80: s_load_dword vcc_lo, s[56:57], 0xc8
	s106 = ubo(14);
	// 81: v_mad_f32 v18, v1, v18, v20
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v20); v18 = U(r1); }
	// 82: v_fma_mix_f32 v20, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v20 = U(r0); }
	// 84: v_rcp_f32_e32 v37, vcc_lo
	if (ex) { v37 = U((1.0 / flush(F(s106)))); }
	// 85: s_load_dwordx2 vcc, s[56:57], 0x50
	s106 = ubo(15);
	s107 = ubo(16);
	// 86: v_mul_f32_e32 v29, s65, v11
	if (ex) { float r0 = esc_fmul(F(s65), F(v11)); v29 = U(r0); }
	// 87: image_sample v[10:11], [v10, v21], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v21))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	if (ex) v21 = imov(3, 1, 1); // 88: v_interp_mov_f32_e32 v21, p20, attr3.y
	// 90: v_sub_f32_sdwa v22, vcc_lo, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s106), F(s107)); v22 = U(r0); }
	m24 = ex && (F(s1) >= F(0x00000000u)); // 91: v_cmp_ge_f32_sdwa s[24:25], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 92: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 93: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 94: v_fma_mix_f32 v6, 1.0, v21, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v5))); v6 = U(r0); }
	// 95: v_fma_mix_f32 v19, 1.0, v21, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v5 >> 16u)))); v19 = U(r0); }
	// 96: v_fma_mix_f32 v21, v0, v20, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v5 >> 16u))); v21 = U(r0); }
	// 97: v_fma_mix_f32 v5, v0, v14, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v5)); v5 = U(r0); }
	if (ex) v20 = imov(3, 0, 0); // 98: v_interp_mov_f32_e32 v20, p10, attr3.x
	// 99: v_fma_mix_f32 v14, 1.0, v4, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v13))); v14 = U(r0); }
	// 100: v_rcp_f32_e32 v34, v22
	if (ex) { v34 = U((1.0 / flush(F(v22)))); }
	// 101: v_fma_mix_f32 v22, 1.0, v4, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v13 >> 16u)))); v22 = U(r0); }
	// 102: v_mad_f32 v19, v1, v19, v21
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v21); v19 = U(r1); }
	// 103: v_fma_mix_f32 v21, 1.0, v20, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v13 >> 16u)))); v21 = U(r0); }
	// 104: v_fma_mix_f32 v42, 1.0, v20, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v13))); v42 = U(r0); }
	// 105: v_mad_f32 v20, v1, v6, v5
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v5); v20 = U(r1); }
	// 106: image_sample v[4:6], v[15:16], s[12:19], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v15), F(v16))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 107: v_mul_f32_e32 v44, v17, v19
	if (ex) { float r0 = esc_fmul(F(v17), F(v19)); v44 = U(r0); }
	// 108: v_mov_b32_e32 v35, 1.0
	if (ex) { v35 = 0x3f800000u; }
	// 109: v_fma_mix_f32 v42, v0, v42, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v42), f16tof32(v13)); v42 = U(r0); }
	// 110: v_fma_mix_f32 v13, v0, v21, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v13 >> 16u))); v13 = U(r0); }
	// 111: v_mov_b32_e32 v31, 1.0
	if (ex) { v31 = 0x3f800000u; }
	// 112: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	m70 = ex; // 113: s_mov_b64 s[70:71], exec
	// 114: v_mad_f32 v21, v1, v14, v42
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v42); v21 = U(r1); }
	// 115: v_mad_f32 v22, v1, v22, v13
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v13); v22 = U(r1); }
	// 116: image_sample v[13:14], v[15:16], s[44:51], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v15), F(v16))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); } }
	// 118: v_mad_f32 v39, 2.0, s63, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v9); v39 = U(r1); }
	// 119: v_mad_f32 v41, 2.0, s68, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s68); precise float r1 = r0 + F(v7); v41 = U(r1); }
	// 120: v_mad_f32 v40, 2.0, s3, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 121: image_sample v[7:9], v[15:16], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v15), F(v16))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 122: v_mul_f32_e32 v45, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v45 = U(r0); }
	// 123: v_add_f32_e32 v39, -1.0, v39
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v39)); v39 = U(r0); }
	// 124: v_add_f32_e32 v41, -1.0, v41
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v41)); v41 = U(r0); }
	// 125: v_add_f32_e32 v40, -1.0, v40
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v40)); v40 = U(r0); }
	// 126: v_mul_f32_e32 v38, v22, v20
	if (ex) { float r0 = esc_fmul(F(v22), F(v20)); v38 = U(r0); }
	// 127: v_mac_f32_e64 v44, -v21, v20
	if (ex) { precise float r0 = (-F(v21)) * F(v20); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 128: v_mul_f32_sdwa v37, v37, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v39)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 129: v_mul_f32_sdwa v39, v23, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v23), F(v41)); float cl = clamp(r0, 0.0, 1.0); v39 = U(cl); }
	// 130: v_mul_f32_sdwa v40, v12, v40 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v12), F(v40)); float cl = clamp(r0, 0.0, 1.0); v40 = U(cl); }
	// 131: v_mac_f32_e64 v45, -v22, v19
	if (ex) { precise float r0 = (-F(v22)) * F(v19); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 132: v_mad_f32 v46, v18, -v17, v38
	if (ex) { precise float r0 = F(v18) * (-F(v17)); precise float r1 = r0 + F(v38); v46 = U(r1); }
	// 133: v_add_f32_e32 v23, s62, v37
	if (ex) { float r0 = esc_fadd(F(s62), F(v37)); v23 = U(r0); }
	// 134: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 135: v_add_f32_e32 v42, s2, v40
	if (ex) { float r0 = esc_fadd(F(s2), F(v40)); v42 = U(r0); }
	// 136: v_mov_b32_e32 v40, 0x3f4ccccd
	if (ex) { v40 = 0x3f4ccccdu; }
	// 137: v_add_f32_sdwa v43, -1.0, v23 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v23)); float cl = clamp(r0, 0.0, 1.0); v43 = U(cl); }
	// 139: v_cndmask_b32_e64 v38, v10, s1, s[24:25]
	if (ex) { v38 = (m24 ? s1 : v10); }
	// 140: v_cndmask_b32_e64 v10, v11, s0, s[22:23]
	if (ex) { v10 = (m22 ? s0 : v11); }
	// 141: v_add_f32_sdwa v42, -1.0, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v42)); float cl = clamp(r0, 0.0, 1.0); v42 = U(cl); }
	// 142: v_mul_f32_e32 v23, v27, v45
	if (ex) { float r0 = esc_fmul(F(v27), F(v45)); v23 = U(r0); }
	// 143: v_mul_f32_e32 v37, v26, v43
	if (ex) { float r0 = esc_fmul(F(v26), F(v43)); v37 = U(r0); }
	// 144: v_mul_f32_e32 v26, v27, v46
	if (ex) { float r0 = esc_fmul(F(v27), F(v46)); v26 = U(r0); }
	// 145: v_mul_f32_e32 v10, v10, v39
	if (ex) { float r0 = esc_fmul(F(v10), F(v39)); v10 = U(r0); }
	// 146: v_mul_f32_e32 v36, v36, v42
	if (ex) { float r0 = esc_fmul(F(v36), F(v42)); v36 = U(r0); }
	// 147: v_mul_f32_e32 v27, v27, v44
	if (ex) { float r0 = esc_fmul(F(v27), F(v44)); v27 = U(r0); }
	// 148: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	// 150: v_mad_f32 v44, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 151: v_mad_f32 v45, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 152: v_mul_f32_e32 v4, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v4 = U(r0); }
	// 153: v_mac_f32_e32 v4, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 155: v_subrev_f32_e32 v5, vcc_hi, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s107)); v5 = U(r0); }
	m106 = ex && !(F(v29) <= F(s66)); // 156: v_cmp_nle_f32_sdwa vcc, v29, s66 src0_sel:DWORD src1_sel:DWORD
	// 157: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 158: v_mul_f32_e32 v47, v34, v5
	if (ex) { float r0 = esc_fmul(F(v34), F(v5)); v47 = U(r0); }
	// 159: v_cndmask_b32_e32 v13, 0, v29, vcc
	if (ex) { v13 = (m106 ? v29 : 0x00000000u); }
	m106 = ex && !(F(v10) <= F(s66)); // 160: v_cmp_nle_f32_sdwa vcc, v10, s66 src0_sel:DWORD src1_sel:DWORD
	// 161: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 162: v_cndmask_b32_e32 v42, 0, v10, vcc
	if (ex) { v42 = (m106 ? v10 : 0x00000000u); }
	m106 = ex && !(F(v38) <= F(s66)); // 163: v_cmp_nle_f32_sdwa vcc, v38, s66 src0_sel:DWORD src1_sel:DWORD
	// 164: v_sqrt_f32_e32 v46, v4
	if (ex) { v46 = U(sqrt(flush(F(v4)))); }
	// 165: v_cndmask_b32_e32 v39, 0, v38, vcc
	if (ex) { v39 = (m106 ? v38 : 0x00000000u); }
	m106 = ex && !(F(v37) <= F(s66)); // 166: v_cmp_nle_f32_sdwa vcc, v37, s66 src0_sel:DWORD src1_sel:DWORD
	// 167: v_cndmask_b32_e32 v5, 0, v37, vcc
	if (ex) { v5 = (m106 ? v37 : 0x00000000u); }
	m106 = ex && !(F(v36) <= F(s66)); // 168: v_cmp_nle_f32_sdwa vcc, v36, s66 src0_sel:DWORD src1_sel:DWORD
	// 169: v_cndmask_b32_e32 v4, 0, v36, vcc
	if (ex) { v4 = (m106 ? v36 : 0x00000000u); }
	m106 = ex && !(F(s67) <= F(s66)); // 170: v_cmp_nle_f32_sdwa vcc, s67, s66 src0_sel:DWORD src1_sel:DWORD
	// 171: v_cndmask_b32_sdwa v34, 0, s67, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? s67 : 0x00000000u); }
	ex = ex && (F(s66) < F(v10)); // 172: v_cmpx_lt_f32_e32 s66, v10
	// 174: s_load_dwordx4 s[8:11], s[56:57], 0x60
	s8 = ubo(17);
	s9 = ubo(18);
	s10 = ubo(19);
	// 175: s_load_dword vcc_lo, s[56:57], 0x7c
	s106 = ubo(20);
	// 178: image_sample v[10:12], v[15:16], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v15), F(v16))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 179: v_mov_b32_e32 v40, vcc_lo
	if (ex) { v40 = s106; }
	// 180: v_mov_b32_e32 v31, s8
	if (ex) { v31 = s8; }
	// 181: v_mov_b32_e32 v30, s9
	if (ex) { v30 = s9; }
	// 182: v_mov_b32_e32 v43, s10
	if (ex) { v43 = s10; }
	// 184: v_mad_f32 v32, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 185: v_mad_f32 v33, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 186: v_mul_f32_e32 v10, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v10 = U(r0); }
	// 187: v_mac_f32_e32 v10, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 188: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 189: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 190: v_sqrt_f32_e32 v35, v10
	if (ex) { v35 = U(sqrt(flush(F(v10)))); }
	ex = m70; // 191: s_mov_b64 exec, s[70:71]
	// 192: v_sub_f32_e32 v11, v32, v44
	if (ex) { float r0 = esc_fsub(F(v32), F(v44)); v11 = U(r0); }
	// 193: v_sub_f32_e32 v32, v33, v45
	if (ex) { float r0 = esc_fsub(F(v33), F(v45)); v32 = U(r0); }
	// 194: v_sub_f32_e32 v33, v35, v46
	if (ex) { float r0 = esc_fsub(F(v35), F(v46)); v33 = U(r0); }
	// 196: v_sub_f32_e32 v10, v31, v7
	if (ex) { float r0 = esc_fsub(F(v31), F(v7)); v10 = U(r0); }
	// 197: v_sub_f32_e32 v31, v30, v8
	if (ex) { float r0 = esc_fsub(F(v30), F(v8)); v31 = U(r0); }
	// 198: v_mac_f32_e32 v44, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 199: v_mac_f32_e32 v45, v32, v42
	if (ex) { precise float r0 = F(v32) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 200: v_mac_f32_e32 v46, v33, v42
	if (ex) { precise float r0 = F(v33) * F(v42); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 201: v_sub_f32_e32 v35, v43, v9
	if (ex) { float r0 = esc_fsub(F(v43), F(v9)); v35 = U(r0); }
	// 202: v_sub_f32_e32 v12, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v12 = U(r0); }
	// 203: v_mul_f32_e32 v11, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v11 = U(r0); }
	// 204: v_sub_f32_e32 v33, v40, v47
	if (ex) { float r0 = esc_fsub(F(v40), F(v47)); v33 = U(r0); }
	// 205: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 206: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 207: v_mac_f32_e32 v7, v10, v42
	if (ex) { precise float r0 = F(v10) * F(v42); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 208: v_mac_f32_e32 v11, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 209: v_mad_f32 v10, v42, v35, v9
	if (ex) { precise float r0 = F(v42) * F(v35); precise float r1 = r0 + F(v9); v10 = U(r1); }
	// 210: v_mad_f32 v9, v42, v12, v6
	if (ex) { precise float r0 = F(v42) * F(v12); precise float r1 = r0 + F(v6); v9 = U(r1); }
	// 211: v_mov_b32_e32 v35, 1.0
	if (ex) { v35 = 0x3f800000u; }
	// 212: v_mac_f32_e32 v8, v31, v42
	if (ex) { precise float r0 = F(v31) * F(v42); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 213: v_mac_f32_e32 v11, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 214: v_mac_f32_e32 v47, v33, v42
	if (ex) { precise float r0 = F(v33) * F(v42); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 215: v_mov_b32_e32 v33, 0x3f4ccccd
	if (ex) { v33 = 0x3f4ccccdu; }
	// 216: v_rsq_f32_e32 v42, v11
	if (ex) { v42 = U(inversesqrt(flush(F(v11)))); }
	// 217: v_mul_f32_e32 v31, v42, v44
	if (ex) { float r0 = esc_fmul(F(v42), F(v44)); v31 = U(r0); }
	// 218: v_mul_f32_e32 v30, v42, v45
	if (ex) { float r0 = esc_fmul(F(v42), F(v45)); v30 = U(r0); }
	// 219: v_mul_f32_e32 v12, v42, v46
	if (ex) { float r0 = esc_fmul(F(v42), F(v46)); v12 = U(r0); }
	ex = ex && (F(s66) < F(v38)); // 220: v_cmpx_lt_f32_e32 s66, v38
	// 222: s_load_dwordx2 vcc, s[56:57], 0xa0
	s106 = ubo(21);
	s107 = ubo(22);
	// 224: v_mad_f32 v33, vcc_hi, v47, -v47
	if (ex) { precise float r0 = F(s107) * F(v47); precise float r1 = r0 + (-F(v47)); v33 = U(r1); }
	// 225: v_mad_f32 v35, vcc_lo, v7, -v7
	if (ex) { precise float r0 = F(s106) * F(v7); precise float r1 = r0 + (-F(v7)); v35 = U(r1); }
	// 226: v_mad_f32 v32, vcc_lo, v8, -v8
	if (ex) { precise float r0 = F(s106) * F(v8); precise float r1 = r0 + (-F(v8)); v32 = U(r1); }
	// 227: v_mad_f32 v11, vcc_lo, v10, -v10
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + (-F(v10)); v11 = U(r1); }
	// 228: v_mad_f32 v33, v38, v33, v47
	if (ex) { precise float r0 = F(v38) * F(v33); precise float r1 = r0 + F(v47); v33 = U(r1); }
	// 229: v_mad_f32 v35, v38, v35, v7
	if (ex) { precise float r0 = F(v38) * F(v35); precise float r1 = r0 + F(v7); v35 = U(r1); }
	// 230: v_mad_f32 v40, v38, v32, v8
	if (ex) { precise float r0 = F(v38) * F(v32); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 231: v_mad_f32 v41, v38, v11, v10
	if (ex) { precise float r0 = F(v38) * F(v11); precise float r1 = r0 + F(v10); v41 = U(r1); }
	ex = m70; // 232: s_mov_b64 exec, s[70:71]
	// 233: v_sub_f32_e32 v32, v35, v7
	if (ex) { float r0 = esc_fsub(F(v35), F(v7)); v32 = U(r0); }
	// 234: v_sub_f32_e32 v35, v40, v8
	if (ex) { float r0 = esc_fsub(F(v40), F(v8)); v35 = U(r0); }
	// 235: v_sub_f32_e32 v38, v41, v10
	if (ex) { float r0 = esc_fsub(F(v41), F(v10)); v38 = U(r0); }
	// 236: v_sub_f32_e32 v33, v33, v47
	if (ex) { float r0 = esc_fsub(F(v33), F(v47)); v33 = U(r0); }
	// 237: v_mov_b32_e32 v11, 0x3f4ccccd
	if (ex) { v11 = 0x3f4ccccdu; }
	// 238: v_mac_f32_e32 v7, v32, v39
	if (ex) { precise float r0 = F(v32) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 239: v_mad_f32 v42, v39, v35, v8
	if (ex) { precise float r0 = F(v39) * F(v35); precise float r1 = r0 + F(v8); v42 = U(r1); }
	// 240: v_mad_f32 v43, v39, v38, v10
	if (ex) { precise float r0 = F(v39) * F(v38); precise float r1 = r0 + F(v10); v43 = U(r1); }
	// 241: v_mad_f32 v10, v39, v33, v47
	if (ex) { precise float r0 = F(v39) * F(v33); precise float r1 = r0 + F(v47); v10 = U(r1); }
	// 242: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 243: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 244: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	ex = ex && (F(s66) < F(v37)); // 245: v_cmpx_lt_f32_e32 s66, v37
	// 247: s_load_dword vcc_lo, s[56:57], 0xcc
	s106 = ubo(23);
	// 248: s_load_dwordx4 s[0:3], s[56:57], 0xb0
	s0 = ubo(24);
	s1 = ubo(25);
	s2 = ubo(26);
	// 250: v_mov_b32_e32 v11, vcc_lo
	if (ex) { v11 = s106; }
	// 251: v_mov_b32_e32 v32, s0
	if (ex) { v32 = s0; }
	// 252: v_mov_b32_e32 v33, s1
	if (ex) { v33 = s1; }
	// 253: v_mov_b32_e32 v35, s2
	if (ex) { v35 = s2; }
	ex = m70; // 254: s_mov_b64 exec, s[70:71]
	m106 = m70; // 255: s_mov_b64 vcc, s[70:71]
	// 256: v_sub_f32_e32 v32, v32, v7
	if (ex) { float r0 = esc_fsub(F(v32), F(v7)); v32 = U(r0); }
	// 257: v_sub_f32_e32 v33, v33, v42
	if (ex) { float r0 = esc_fsub(F(v33), F(v42)); v33 = U(r0); }
	// 258: v_sub_f32_e32 v35, v35, v43
	if (ex) { float r0 = esc_fsub(F(v35), F(v43)); v35 = U(r0); }
	// 259: v_sub_f32_e32 v37, v11, v10
	if (ex) { float r0 = esc_fsub(F(v11), F(v10)); v37 = U(r0); }
	// 260: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 261: v_mad_f32 v38, v5, v32, v7
	if (ex) { precise float r0 = F(v5) * F(v32); precise float r1 = r0 + F(v7); v38 = U(r1); }
	// 262: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 263: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 264: v_mac_f32_e32 v42, v33, v5
	if (ex) { precise float r0 = F(v33) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 265: v_mac_f32_e32 v43, v35, v5
	if (ex) { precise float r0 = F(v35) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 266: v_mac_f32_e32 v10, v37, v5
	if (ex) { precise float r0 = F(v37) * F(v5); precise float r1 = r0 + F(v10); v10 = U(r1); }
	ex = ex && (F(s66) < F(v36)); // 267: v_cmpx_lt_f32_e32 s66, v36
	// 269: s_load_dwordx4 s[0:3], s[56:57], 0xf0
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	// 271: v_mov_b32_e32 v11, s0
	if (ex) { v11 = s0; }
	// 272: v_mov_b32_e32 v32, s1
	if (ex) { v32 = s1; }
	// 273: v_mov_b32_e32 v6, s2
	if (ex) { v6 = s2; }
	ex = m106; // 274: s_mov_b64 exec, vcc
	// 275: s_load_dword s17, s[60:61], 0x300
	s17 = ubo(30);
	// 276: v_mad_f32 v11, v11, v38, -v38
	if (ex) { precise float r0 = F(v11) * F(v38); precise float r1 = r0 + (-F(v38)); v11 = U(r1); }
	// 277: v_mad_f32 v32, v32, v42, -v42
	if (ex) { precise float r0 = F(v32) * F(v42); precise float r1 = r0 + (-F(v42)); v32 = U(r1); }
	// 278: v_mad_f32 v33, v6, v43, -v43
	if (ex) { precise float r0 = F(v6) * F(v43); precise float r1 = r0 + (-F(v43)); v33 = U(r1); }
	// 279: v_sub_f32_e32 v6, 0x3f4ccccd, v10
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v10)); v6 = U(r0); }
	m106 = ex && (F(s67) > F(s66)); // 280: v_cmp_gt_f32_sdwa vcc, s67, s66 src0_sel:DWORD src1_sel:DWORD
	// 281: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 282: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 283: v_mac_f32_e32 v38, v11, v4
	if (ex) { precise float r0 = F(v11) * F(v4); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 284: v_mac_f32_e32 v42, v32, v4
	if (ex) { precise float r0 = F(v32) * F(v4); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 285: v_mac_f32_e32 v43, v33, v4
	if (ex) { precise float r0 = F(v33) * F(v4); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 286: v_mac_f32_e32 v10, v6, v4
	if (ex) { precise float r0 = F(v6) * F(v4); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 287: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 288: s_load_dword s16, s[60:61], 0x970
	s16 = ubo(31);
	bool c288 = m106; // 289: s_cbranch_vccz 24 (uniforme: vcc de dos escalares)
	if (c288) {
		// 290: s_load_dwordx2 vcc, s[56:57], 0x138
		s106 = ubo(32);
		s107 = ubo(33);
		// 292: s_load_dword s18, s[56:57], 0x130
		s18 = ubo(34);
		// 294: v_mad_f32 v7, s17, vcc_lo, v15
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v15); v7 = U(r1); }
		// 295: v_mad_f32 v8, s17, vcc_hi, v16
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v16); v8 = U(r1); }
		// 296: image_sample v[4:6], v[15:16], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v15), F(v16))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 297: v_mul_f32_sdwa v35, s16, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s18)); v35 = U(r0); }
		// 298: image_sample v7, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 300: v_mul_f32_e32 v8, v35, v4
		if (ex) { float r0 = esc_fmul(F(v35), F(v4)); v8 = U(r0); }
		// 302: v_mul_f32_e32 v4, v35, v7
		if (ex) { float r0 = esc_fmul(F(v35), F(v7)); v4 = U(r0); }
		// 303: v_mul_f32_e32 v7, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v7 = U(r0); }
		// 304: v_mul_f32_e32 v5, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
		// 305: v_mul_f32_e32 v4, v4, v6
		if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	}
	m106 = ex && (F(s66) < F(v29)); // 306: v_cmp_lt_f32_e32 vcc, s66, v29
	// 307: v_mul_f32_e32 v39, v7, v34
	if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v39 = U(r0); }
	// 308: v_mul_f32_e32 v40, v5, v34
	if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v40 = U(r0); }
	// 309: v_mul_f32_e32 v41, v4, v34
	if (ex) { float r0 = esc_fmul(F(v4), F(v34)); v41 = U(r0); }
	// 310: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 311: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 312: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	s14 = 0x3f800000u; // 313: s_mov_b32 s14, 1.0
	bool c313 = subgroupAny(m106); // 314: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c313) {
		// 315: v_fma_mix_f32 v34, 1.0, v28, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v24))); v34 = U(r0); }
		// 316: s_load_dwordx2 vcc, s[56:57], 0x1a0
		s106 = ubo(35);
		s107 = ubo(36);
		if (ex) v29 = imov(1, 1, 2); // 318: v_interp_mov_f32_e32 v29, p0, attr1.y
		// 320: v_mad_f32 v4, s17, vcc_lo, v15
		if (ex) { precise float r0 = F(s17) * F(s106); precise float r1 = r0 + F(v15); v4 = U(r1); }
		// 321: v_mad_f32 v5, s17, vcc_hi, v16
		if (ex) { precise float r0 = F(s17) * F(s107); precise float r1 = r0 + F(v16); v5 = U(r1); }
		if (ex) v15 = imov(1, 1, 1); // 322: v_interp_mov_f32_e32 v15, p20, attr1.y
		if (ex) v16 = imov(1, 1, 0); // 323: v_interp_mov_f32_e32 v16, p10, attr1.y
		// 324: s_load_dword vcc_hi, s[60:61], 0x2d8
		s107 = ubo(37);
		// 325: s_load_dwordx2 s[10:11], s[56:57], 0x180
		s10 = ubo(38);
		s11 = ubo(39);
		// 326: image_sample v[4:5], v[4:5], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 327: v_fma_mix_f32 v28, 1.0, v15, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v29 >> 16u)))); v28 = U(r0); }
		// 328: v_fma_mix_f32 v36, 1.0, v16, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v29 >> 16u)))); v36 = U(r0); }
		// 329: v_fma_mix_f32 v35, 1.0, v16, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v29))); v35 = U(r0); }
		// 330: v_fma_mix_f32 v16, 1.0, v15, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v29))); v16 = U(r0); }
		// 331: v_fma_mix_f32 v15, v0, v34, v24 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v24)); v15 = U(r0); }
		// 332: v_fma_mix_f32 v24, 1.0, v25, -v24 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v24))); v24 = U(r0); }
		// 333: v_fma_mix_f32 v7, v0, v36, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v29 >> 16u))); v7 = U(r0); }
		// 334: v_fma_mix_f32 v6, v0, v35, v29 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v35), f16tof32(v29)); v6 = U(r0); }
		// 335: s_load_dwordx2 s[8:9], s[60:61], 0x2d0
		s8 = ubo(40);
		s9 = ubo(41);
		// 337: v_mul_f32_e32 v35, s10, v12
		if (ex) { float r0 = esc_fmul(F(s10), F(v12)); v35 = U(r0); }
		// 338: v_mac_f32_e32 v15, v24, v1
		if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 339: v_mac_f32_e32 v7, v28, v1
		if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 340: v_mac_f32_e32 v6, v16, v1
		if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 341: s_load_dwordx2 s[12:13], s[56:57], 0x170
		s12 = ubo(42);
		s13 = ubo(43);
		// 342: s_load_dword vcc_lo, s[56:57], 0x178
		s106 = ubo(44);
		// 343: v_add_f32_e32 v25, vcc_hi, v15
		if (ex) { float r0 = esc_fadd(F(s107), F(v15)); v25 = U(r0); }
		// 344: v_add_f32_e32 v24, s9, v7
		if (ex) { float r0 = esc_fadd(F(s9), F(v7)); v24 = U(r0); }
		// 345: v_add_f32_e32 v16, s8, v6
		if (ex) { float r0 = esc_fadd(F(s8), F(v6)); v16 = U(r0); }
		// 347: v_sub_f32_sdwa v15, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s13)); v15 = U(r0); }
		// 348: s_load_dwordx4 s[20:23], s[56:57], 0x160
		s20 = ubo(45);
		s21 = ubo(46);
		s22 = ubo(47);
		// 349: v_sub_f32_e32 v36, vcc_hi, v25
		if (ex) { float r0 = esc_fsub(F(s107), F(v25)); v36 = U(r0); }
		// 350: v_sub_f32_e32 v29, s9, v24
		if (ex) { float r0 = esc_fsub(F(s9), F(v24)); v29 = U(r0); }
		// 351: v_sub_f32_e32 v28, s8, v16
		if (ex) { float r0 = esc_fsub(F(s8), F(v16)); v28 = U(r0); }
		// 352: v_rcp_f32_e32 v25, v15
		if (ex) { v25 = U((1.0 / flush(F(v15)))); }
		// 354: v_mul_f32_sdwa v24, s16, s20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s20)); v24 = U(r0); }
		// 355: v_mul_f32_sdwa v16, s16, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s21)); v16 = U(r0); }
		// 356: v_mul_f32_sdwa v15, s16, s22 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s16), F(s22)); v15 = U(r0); }
		// 357: v_mul_f32_e32 v34, v28, v28
		if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v34 = U(r0); }
		// 358: s_load_dword s14, s[56:57], 0x190
		s14 = ubo(48);
		// 359: v_mac_f32_e32 v34, v29, v29
		if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 360: v_mac_f32_e32 v34, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 361: v_rsq_f32_e32 v37, v34
		if (ex) { v37 = U(inversesqrt(flush(F(v34)))); }
		// 362: v_mul_f32_e32 v34, v37, v28
		if (ex) { float r0 = esc_fmul(F(v37), F(v28)); v34 = U(r0); }
		// 363: v_mul_f32_e32 v28, v37, v29
		if (ex) { float r0 = esc_fmul(F(v37), F(v29)); v28 = U(r0); }
		// 365: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 366: v_mul_f32_e32 v29, v37, v36
		if (ex) { float r0 = esc_fmul(F(v37), F(v36)); v29 = U(r0); }
		// 367: v_mad_f32 v36, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
		// 368: v_mul_f32_e32 v4, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v4 = U(r0); }
		// 369: v_mac_f32_e32 v4, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 370: v_sub_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 371: v_max_f32_e32 v4, 0, v4
		if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
		// 372: v_sqrt_f32_e32 v4, v4
		if (ex) { v4 = U(sqrt(flush(F(v4)))); }
		// 373: v_mul_f32_e32 v6, v4, v31
		if (ex) { float r0 = esc_fmul(F(v4), F(v31)); v6 = U(r0); }
		// 374: v_mul_f32_e32 v7, v4, v30
		if (ex) { float r0 = esc_fmul(F(v4), F(v30)); v7 = U(r0); }
		// 375: v_madak_f32 v4, v4, v12, 0x358637bd
		if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
		// 376: v_mac_f32_e32 v6, v36, v35
		if (ex) { precise float r0 = F(v36) * F(v35); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 377: v_mac_f32_e32 v7, v5, v35
		if (ex) { precise float r0 = F(v5) * F(v35); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 378: v_mul_f32_e32 v35, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v35 = U(r0); }
		// 379: v_mac_f32_e32 v35, v7, v7
		if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 380: v_mac_f32_e32 v35, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 381: v_rsq_f32_e32 v35, v35
		if (ex) { v35 = U(inversesqrt(flush(F(v35)))); }
		// 382: v_mul_f32_e32 v37, s11, v35
		if (ex) { float r0 = esc_fmul(F(s11), F(v35)); v37 = U(r0); }
		// 383: v_mad_f32 v4, v4, v35, -1.0
		if (ex) { precise float r0 = F(v4) * F(v35); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 384: v_mul_f32_e32 v35, v37, v6
		if (ex) { float r0 = esc_fmul(F(v37), F(v6)); v35 = U(r0); }
		// 385: v_mul_f32_e32 v5, v37, v7
		if (ex) { float r0 = esc_fmul(F(v37), F(v7)); v5 = U(r0); }
		// 386: v_mad_f32 v4, s11, v4, 1.0
		if (ex) { precise float r0 = F(s11) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
		// 387: v_mul_f32_e32 v37, v20, v35
		if (ex) { float r0 = esc_fmul(F(v20), F(v35)); v37 = U(r0); }
		// 388: v_mul_f32_e32 v36, v19, v35
		if (ex) { float r0 = esc_fmul(F(v19), F(v35)); v36 = U(r0); }
		// 389: v_mul_f32_e32 v6, v18, v35
		if (ex) { float r0 = esc_fmul(F(v18), F(v35)); v6 = U(r0); }
		// 390: v_mad_f32 v7, v23, v5, v37
		if (ex) { precise float r0 = F(v23) * F(v5); precise float r1 = r0 + F(v37); v7 = U(r1); }
		// 391: v_mad_f32 v8, v26, v5, v36
		if (ex) { precise float r0 = F(v26) * F(v5); precise float r1 = r0 + F(v36); v8 = U(r1); }
		// 392: v_mac_f32_e32 v6, v5, v27
		if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 393: v_mac_f32_e32 v7, v4, v17
		if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v7); v7 = U(r1); }
		// 394: v_mac_f32_e32 v8, v4, v21
		if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v8); v8 = U(r1); }
		// 395: v_mac_f32_e32 v6, v4, v22
		if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 396: v_mul_f32_e32 v4, v7, v7
		if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v4 = U(r0); }
		// 397: v_mul_f32_e32 v5, v7, v34
		if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v5 = U(r0); }
		// 398: v_mac_f32_e32 v4, v8, v8
		if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 399: v_mac_f32_e32 v5, v28, v8
		if (ex) { precise float r0 = F(v28) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 400: v_mad_f32 v28, v6, v6, v4
		if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v4); v28 = U(r1); }
		// 401: v_mad_f32 v4, v6, v29, v5
		if (ex) { precise float r0 = F(v6) * F(v29); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 402: v_rsq_f32_e32 v5, v28
		if (ex) { v5 = U(inversesqrt(flush(F(v28)))); }
		// 403: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 404: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 405: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 406: v_mul_f32_e32 v4, s12, v4
		if (ex) { float r0 = esc_fmul(F(s12), F(v4)); v4 = U(r0); }
		// 407: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 408: v_add_f32_sdwa v4, -s13, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s13)), (-F(v4))); v4 = U(r0); }
		// 409: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 410: v_mul_f32_sdwa v5, v25, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v25), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 411: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 412: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 413: v_mul_f32_e32 v25, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v25 = U(r0); }
		// 414: v_mul_f32_e32 v4, v24, v25
		if (ex) { float r0 = esc_fmul(F(v24), F(v25)); v4 = U(r0); }
		// 415: v_mul_f32_e32 v5, v16, v25
		if (ex) { float r0 = esc_fmul(F(v16), F(v25)); v5 = U(r0); }
		// 416: v_mul_f32_e32 v29, v15, v25
		if (ex) { float r0 = esc_fmul(F(v15), F(v25)); v29 = U(r0); }
	}
	// 417: v_mul_f32_e32 v15, v20, v31
	if (ex) { float r0 = esc_fmul(F(v20), F(v31)); v15 = U(r0); }
	// 418: v_mul_f32_e32 v24, v19, v31
	if (ex) { float r0 = esc_fmul(F(v19), F(v31)); v24 = U(r0); }
	// 419: v_interp_p1_f32_e32 v19, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 420: v_mul_f32_e32 v20, v18, v31
	if (ex) { float r0 = esc_fmul(F(v18), F(v31)); v20 = U(r0); }
	// 421: v_interp_p1_f32_e32 v18, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 422: v_mad_f32 v16, v23, v30, v15
	if (ex) { precise float r0 = F(v23) * F(v30); precise float r1 = r0 + F(v15); v16 = U(r1); }
	// 423: v_mac_f32_e32 v24, v30, v26
	if (ex) { precise float r0 = F(v30) * F(v26); precise float r1 = r0 + F(v24); v24 = U(r1); }
	if (ex) v19 = iattr(0, 2); // 424: v_interp_p2_f32_e32 v19, v1, attr0.z
	// 425: v_mad_f32 v15, v27, v30, v20
	if (ex) { precise float r0 = F(v27) * F(v30); precise float r1 = r0 + F(v20); v15 = U(r1); }
	// 426: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 427: v_mac_f32_e32 v16, v12, v17
	if (ex) { precise float r0 = F(v12) * F(v17); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 428: v_mac_f32_e32 v24, v12, v21
	if (ex) { precise float r0 = F(v12) * F(v21); precise float r1 = r0 + F(v24); v24 = U(r1); }
	if (ex) v18 = iattr(0, 1); // 429: v_interp_p2_f32_e32 v18, v1, attr0.y
	// 430: v_mac_f32_e32 v15, v12, v22
	if (ex) { precise float r0 = F(v12) * F(v22); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 431: v_rcp_f32_e32 v12, v19
	if (ex) { v12 = U((1.0 / flush(F(v19)))); }
	// 432: v_mul_f32_e32 v19, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v19 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 433: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 435: v_mad_f32 v1, v14, s14, -v14
	if (ex) { precise float r0 = F(v14) * F(s14); precise float r1 = r0 + (-F(v14)); v1 = U(r1); }
	// 436: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(49);
	// 437: v_mul_f32_e32 v18, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v18 = U(r0); }
	// 438: v_mad_f32 v17, v24, v24, v19
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v19); v17 = U(r1); }
	// 439: v_mul_f32_e32 v0, v12, v0
	if (ex) { float r0 = esc_fmul(F(v12), F(v0)); v0 = U(r0); }
	// 440: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(50);
	s1 = ubo(51);
	// 441: v_mad_f32 v12, v13, v1, v14
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v14); v12 = U(r1); }
	// 442: v_mad_f32 v20, -0.5, v18, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 443: v_mac_f32_e32 v17, v15, v15
	if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 444: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 445: v_mac_f32_e32 v39, v13, v4
	if (ex) { precise float r0 = F(v13) * F(v4); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 446: v_mac_f32_e32 v40, v13, v5
	if (ex) { precise float r0 = F(v13) * F(v5); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 448: v_mad_f32 v20, v3, s1, -v20
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 449: v_rsq_f32_e32 v7, v17
	if (ex) { v7 = U(inversesqrt(flush(F(v17)))); }
	// 450: v_mad_f32 v0, s0, v2, -v0
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 451: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 452: v_mac_f32_e32 v41, v13, v29
	if (ex) { precise float r0 = F(v13) * F(v29); precise float r1 = r0 + F(v41); v41 = U(r1); }
	m2 = ex; // 453: s_mov_b64 s[2:3], exec
	// 454: v_mul_f32_e32 v8, v7, v16
	if (ex) { float r0 = esc_fmul(F(v7), F(v16)); v8 = U(r0); }
	// 455: v_mul_f32_e32 v13, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v13 = U(r0); }
	// 456: v_mul_f32_e32 v6, v7, v24
	if (ex) { float r0 = esc_fmul(F(v7), F(v24)); v6 = U(r0); }
	// 457: v_mad_f32 v1, |v7|, |v24|, |v8|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v24)); precise float r1 = r0 + abs(F(v8)); v1 = U(r1); }
	// 458: v_mac_f32_e64 v1, |v15|, |v7|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v7)); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 459: v_rcp_f32_e32 v7, v1
	if (ex) { v7 = U((1.0 / flush(F(v1)))); }
	// 460: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 461: v_mul_f32_e32 v8, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v8 = U(r0); }
	// 462: v_mul_f32_e32 v7, v7, v6
	if (ex) { float r0 = esc_fmul(F(v7), F(v6)); v7 = U(r0); }
	// 463: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 464: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 466: v_cmp_le_f32_e32 vcc, 0, v8
	// 467: v_add_f32_sdwa v6, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v6 = U(r0); }
	// 468: v_add_f32_sdwa v8, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v8 = U(r0); }
	// 469: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 470: v_cmp_le_f32_e32 vcc, 0, v7
	// 471: v_cndmask_b32_sdwa v7, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v8))) : v8); }
	ex = m2; // 472: s_mov_b64 exec, s[2:3]
	// 473: s_load_dwordx2 vcc, s[56:57], 0x58
	s106 = ubo(52);
	s107 = ubo(53);
	// 474: v_fma_f32 v15, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 476: v_max_f32_sdwa v14, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v14 = U(cl); }
	// 477: v_max_f32_sdwa v13, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v13 = U(cl); }
	// 478: v_log_f32_sdwa v16, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v43))))); }
	// 479: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 480: v_mad_f32 v15, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 481: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 482: v_log_f32_sdwa v11, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v38))))); }
	// 483: v_mul_f32_e32 v7, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v7 = U(r0); }
	// 484: v_mad_f32 v16, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 485: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 486: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 487: v_fma_f32 v13, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 488: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 489: v_mul_f32_e32 v6, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v6 = U(r0); }
	// 490: v_cvt_u32_f32_e32 v12, v16
	if (ex) { v12 = cvt_u32(F(v16)); }
	// 491: v_lshl_or_b32 v14, v14, 8, 0x84
	if (ex) { v14 = ((v14 << (0x00000008u & 31u)) | 0x00000084u); }
	// 492: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 493: v_and_b32_e32 v15, 0xfff, v15
	if (ex) { v15 = (0x00000fffu & v15); }
	// 494: v_mad_f32 v16, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 495: v_lshlrev_b32_e32 v12, 16, v12
	if (ex) { v12 = (v12 << (0x00000010u & 31u)); }
	// 496: v_and_b32_e32 v19, 0xf0000f84, v14
	if (ex) { v19 = (0xf0000f84u & v14); }
	// 497: v_max_f32_sdwa v13, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v13 = U(cl); }
	// 498: v_mul_f32_e32 v14, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v14 = U(r0); }
	// 499: v_cvt_pk_u8_f32 v17, v6, 3, 0
	if (ex) { v17 = cvt_pk_u8(F(v6), 0x00000003u, 0x00000000u); }
	// 500: v_exp_f32_e32 v18, v8
	if (ex) { v18 = U(exp2(flush(F(v8)))); }
	// 501: v_mul_f32_e32 v11, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v11 = U(r0); }
	// 502: v_lshlrev_b32_e32 v3, 12, v15
	if (ex) { v3 = (v15 << (0x0000000cu & 31u)); }
	// 503: v_cvt_u32_f32_e32 v6, v16
	if (ex) { v6 = cvt_u32(F(v16)); }
	// 504: v_max_f32_sdwa v7, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v7 = U(cl); }
	// 505: v_or3_b32 v8, 0xf00000, v12, v19
	if (ex) { v8 = (0x00f00000u | v12 | v19); }
	// 506: v_mad_f32 v9, 0x41700000, v13, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 507: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 508: v_cvt_pk_u8_f32 v12, v14, 2, v17
	if (ex) { v12 = cvt_pk_u8(F(v14), 0x00000002u, v17); }
	// 509: v_mul_f32_e32 v13, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v13 = U(r0); }
	// 510: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 511: v_mul_f32_e32 v4, 0x3a83126f, v39
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v39)); v4 = U(r0); }
	// 512: v_mul_f32_e32 v5, 0x3a83126f, v40
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v40)); v5 = U(r0); }
	// 513: v_mul_f32_e32 v14, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v14 = U(r0); }
	// 514: v_and_or_b32 v2, 0xfff, v6, v3
	if (ex) { v2 = ((0x00000fffu & v6) | v3); }
	// 515: v_mul_f32_e32 v3, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v3 = U(r0); }
	// 516: v_and_b32_e32 v6, 0xf0ff0f84, v8
	if (ex) { v6 = (0xf0ff0f84u & v8); }
	// 517: v_cvt_u32_f32_e32 v7, v9
	if (ex) { v7 = cvt_u32(F(v9)); }
	// 518: v_mul_f32_e32 v8, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v8 = U(r0); }
	// 519: v_cvt_pk_u8_f32 v9, v13, 1, v12
	if (ex) { v9 = cvt_pk_u8(F(v13), 0x00000001u, v12); }
	// 520: v_mul_f32_e32 v10, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v10 = U(r0); }
	// 521: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 522: v_cvt_pkrtz_f16_f32_e64 v5, v14, 0
	if (ex) { v5 = pkrtz(F(v14), F(0x00000000u)); }
	// 523: v_cvt_pkrtz_f16_f32_e32 v0, v0, v20
	if (ex) { v0 = pkrtz(F(v0), F(v20)); }
	// 524: v_cvt_pk_u8_f32 v1, v3, 3, v2
	if (ex) { v1 = cvt_pk_u8(F(v3), 0x00000003u, v2); }
	// 525: v_lshl_or_b32 v3, v7, 24, v6
	if (ex) { v3 = ((v7 << (0x00000018u & 31u)) | v6); }
	// 526: v_cvt_pk_u8_f32 v2, v8, 3, v2
	if (ex) { v2 = cvt_pk_u8(F(v8), 0x00000003u, v2); }
	// 527: v_cvt_pk_u8_f32 v6, v10, 0, v9
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000000u, v9); }
	ex = m58; // 528: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 529: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 530: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 531: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 532: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 533: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 534: exp mrt5 v4, v4, v5, v5 done compr
}
