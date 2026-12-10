// GENERADO por tools/rn/escena/gen.py desde 78a2a08b044c7d8a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dword vcc_lo, s[56:57], 0xf8
	s106 = ubo(0);
	// 9: s_load_dword s66, s[56:57], 0x78
	s66 = ubo(1);
	// 12: s_load_dwordx2 s[2:3], s[56:57], 0xc8
	s2 = ubo(2);
	s3 = ubo(3);
	// 13: s_load_dwordx2 s[62:63], s[56:57], 0x104
	s62 = ubo(4);
	s63 = ubo(5);
	// 17: s_load_dwordx2 s[0:1], s[60:61], 0x6b4
	s0 = ubo(6);
	s1 = ubo(7);
	// 18: s_load_dword s64, s[56:57], 0x38
	s64 = ubo(8);
	// 19: s_load_dword s65, s[56:57], 0x130
	s65 = ubo(9);
	m58 = ex; // 20: s_mov_b64 s[58:59], exec
	ex = esc_exec_vivo(); // 21: s_wqm_b64 exec, exec
	if (ex) v9 = imov(1, 1, 2); // 22: v_interp_mov_f32_e32 v9, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 23: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v8 = imov(1, 1, 1); // 24: v_interp_mov_f32_e32 v8, p20, attr1.y
	if (ex) v4 = imov(3, 2, 0); // 25: v_interp_mov_f32_e32 v4, p10, attr3.z
	if (ex) v12 = imov(1, 3, 2); // 26: v_interp_mov_f32_e32 v12, p0, attr1.w
	if (ex) v16 = imov(1, 3, 0); // 27: v_interp_mov_f32_e32 v16, p10, attr1.w
	// 28: v_fma_mix_f32 v6, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v6 = U(r0); }
	// 29: v_fma_mix_f32 v10, 1.0, v5, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v9 >> 16u)))); v10 = U(r0); }
	// 30: v_fma_mix_f32 v11, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v11 = U(r0); }
	// 31: v_fma_mix_f32 v5, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v5 = U(r0); }
	// 32: v_fma_mix_f32 v18, 1.0, v16, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v12 >> 16u)))); v18 = U(r0); }
	// 33: v_fma_mix_f32 v13, v0, v6, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v9)); v13 = U(r0); }
	// 34: v_fma_mix_f32 v14, v0, v10, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v9 >> 16u))); v14 = U(r0); }
	if (ex) v6 = imov(3, 2, 1); // 35: v_interp_mov_f32_e32 v6, p20, attr3.z
	if (ex) v9 = imov(3, 2, 2); // 36: v_interp_mov_f32_e32 v9, p0, attr3.z
	if (ex) v10 = imov(3, 1, 2); // 37: v_interp_mov_f32_e32 v10, p0, attr3.y
	// 38: v_mac_f32_e32 v13, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 39: v_mac_f32_e32 v14, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 40: v_rcp_f32_e32 v7, vcc_lo
	if (ex) { v7 = U((1.0 / flush(F(s106)))); }
	// 41: v_fma_mix_f32 v17, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v17 = U(r0); }
	// 42: s_load_dword vcc_lo, s[56:57], 0xb8
	s106 = ubo(10);
	// 44: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 45: v_fma_mix_f32 v11, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v11 = U(r0); }
	// 46: image_sample v[4:6], v[13:14], s[20:27], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 47: v_fma_mix_f32 v26, v0, v17, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v9)); v26 = U(r0); }
	// 48: v_fma_mix_f32 v17, 1.0, v16, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v12))); v17 = U(r0); }
	if (ex) v9 = imov(1, 2, 0); // 49: v_interp_mov_f32_e32 v9, p10, attr1.z
	// 50: image_sample v23, v[13:14], s[44:51], s[36:39] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v13), F(v14))); if (ex) { v23 = U(r[0]); } }
	if (ex) v15 = imov(1, 3, 1); // 51: v_interp_mov_f32_e32 v15, p20, attr1.w
	// 52: v_mac_f32_e32 v26, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	s106 = 0x3d4ccccdu; // 53: s_mov_b32 vcc_lo, 0x3d4ccccd
	m22 = ex && (F(s0) >= F(0x00000000u)); // 54: v_cmp_ge_f32_sdwa s[22:23], s0, 0 src0_sel:DWORD src1_sel:DWORD
	// 55: v_fma_mix_f32 v42, v0, v17, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v12)); v42 = U(r0); }
	if (ex) v17 = imov(3, 1, 1); // 56: v_interp_mov_f32_e32 v17, p20, attr3.y
	// 57: v_fma_mix_f32 v16, 1.0, v15, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v12 >> 16u)))); v16 = U(r0); }
	// 58: v_fma_mix_f32 v15, 1.0, v15, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v12))); v15 = U(r0); }
	// 59: v_fma_mix_f32 v19, v0, v18, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v12 >> 16u))); v19 = U(r0); }
	if (ex) v18 = imov(3, 1, 0); // 60: v_interp_mov_f32_e32 v18, p10, attr3.y
	// 61: v_fma_mix_f32 v21, 1.0, v17, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v10 >> 16u)))); v21 = U(r0); }
	m24 = ex && (F(s1) >= F(0x00000000u)); // 62: v_cmp_ge_f32_sdwa s[24:25], s1, 0 src0_sel:DWORD src1_sel:DWORD
	// 63: v_mac_f32_e32 v42, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 64: v_mac_f32_e32 v19, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 65: v_fma_mix_f32 v20, 1.0, v18, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v10 >> 16u)))); v20 = U(r0); }
	// 66: v_fma_mix_f32 v16, 1.0, v17, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v10))); v16 = U(r0); }
	if (ex) v17 = imov(3, 0, 2); // 67: v_interp_mov_f32_e32 v17, p0, attr3.x
	// 68: v_fma_mix_f32 v22, 1.0, v18, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v10))); v22 = U(r0); }
	if (ex) v18 = imov(3, 0, 0); // 69: v_interp_mov_f32_e32 v18, p10, attr3.x
	// 70: v_fma_mix_f32 v11, v0, v20, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v10 >> 16u))); v11 = U(r0); }
	if (ex) v20 = imov(3, 0, 1); // 71: v_interp_mov_f32_e32 v20, p20, attr3.x
	// 72: v_mul_f32_e32 v39, v42, v19
	if (ex) { float r0 = esc_fmul(F(v42), F(v19)); v39 = U(r0); }
	// 73: v_fma_mix_f32 v15, v0, v22, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v10)); v15 = U(r0); }
	// 74: v_fma_mix_f32 v24, 1.0, v18, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v17 >> 16u)))); v24 = U(r0); }
	// 75: v_mac_f32_e32 v11, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 76: v_fma_mix_f32 v21, 1.0, v18, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v17))); v21 = U(r0); }
	// 77: v_fma_mix_f32 v18, 1.0, v20, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v17))); v18 = U(r0); }
	// 78: v_fma_mix_f32 v20, 1.0, v20, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v17 >> 16u)))); v20 = U(r0); }
	if (ex) v22 = imov(2, 0, 2); // 79: v_interp_mov_f32_e32 v22, p0, attr2.x
	// 80: image_sample v[10:11], [v11, v26], s[28:35], s[40:43] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v11), F(v26))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 81: v_fma_mix_f32 v21, v0, v21, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v17)); v21 = U(r0); }
	// 82: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 83: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 84: v_cvt_f32_i32_e32 v22, v22
	if (ex) { v22 = U(float(int(v22))); }
	// 85: v_mov_b32_e32 v33, 1.0
	if (ex) { v33 = 0x3f800000u; }
	// 86: v_mac_f32_e32 v21, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v18 = imov(1, 2, 1); // 87: v_interp_mov_f32_e32 v18, p20, attr1.z
	// 88: v_mov_b32_e32 v30, 1.0
	if (ex) { v30 = 0x3f800000u; }
	// 89: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 90: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 92: v_mad_f32 v32, 2.0, s3, v6
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v6); v32 = U(r1); }
	// 93: v_mad_f32 v4, 2.0, s66, v4
	if (ex) { precise float r0 = F(0x40000000u) * F(s66); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 94: v_mad_f32 v5, 2.0, s63, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(s63); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 95: v_mac_f32_e32 v15, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 96: v_fma_mix_f32 v16, v0, v24, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v17 >> 16u))); v16 = U(r0); }
	// 97: v_add_f32_e32 v32, -1.0, v32
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v32)); v32 = U(r0); }
	if (ex) v17 = imov(1, 2, 2); // 98: v_interp_mov_f32_e32 v17, p0, attr1.z
	// 99: v_add_f32_e32 v5, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v5 = U(r0); }
	// 100: v_max_f32_sdwa v24, vcc_lo, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = U(fmax_e(F(s106), F(s2))); }
	// 101: v_mac_f32_e32 v16, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 102: v_max_f32_sdwa v20, vcc_lo, s62 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = U(fmax_e(F(s106), F(s62))); }
	// 103: v_fma_mix_f32 v12, 1.0, v9, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v17 >> 16u)))); v12 = U(r0); }
	// 104: v_fma_mix_f32 v34, 1.0, v9, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v17))); v34 = U(r0); }
	// 105: v_fma_mix_f32 v36, 1.0, v18, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v17 >> 16u)))); v36 = U(r0); }
	// 106: v_fma_mix_f32 v37, 1.0, v18, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v17))); v37 = U(r0); }
	// 107: s_load_dword vcc_lo, s[56:57], 0x68
	s106 = ubo(11);
	// 108: v_fma_mix_f32 v9, v0, v12, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v17 >> 16u))); v9 = U(r0); }
	// 109: v_rcp_f32_e32 v26, v24
	if (ex) { v26 = U((1.0 / flush(F(v24)))); }
	// 110: v_rcp_f32_e32 v25, v20
	if (ex) { v25 = U((1.0 / flush(F(v20)))); }
	// 111: v_add_f32_e32 v24, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v24 = U(r0); }
	// 112: v_mul_f32_sdwa v4, v8, v32 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v8), F(v32)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 114: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 115: v_fma_mix_f32 v43, v0, v34, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v34), f16tof32(v17)); v43 = U(r0); }
	// 116: v_mul_f32_sdwa v34, v7, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v5)); float cl = clamp(r0, 0.0, 1.0); v34 = U(cl); }
	// 117: v_mad_f32 v17, v1, v36, v9
	if (ex) { precise float r0 = F(v1) * F(v36); precise float r1 = r0 + F(v9); v17 = U(r1); }
	// 118: v_add_f32_e32 v7, s2, v4
	if (ex) { float r0 = esc_fadd(F(s2), F(v4)); v7 = U(r0); }
	// 119: image_sample v[4:6], v[13:14], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 120: v_mul_f32_sdwa v24, v35, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v24)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 121: v_add_f32_e32 v36, s62, v34
	if (ex) { float r0 = esc_fadd(F(s62), F(v34)); v36 = U(r0); }
	m106 = ex && !(F(s65) <= F(s64)); // 122: v_cmp_nle_f32_sdwa vcc, s65, s64 src0_sel:DWORD src1_sel:DWORD
	// 123: v_add_f32_sdwa v32, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v32 = U(cl); }
	// 124: image_sample v[7:9], v[13:14], s[12:19], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 125: v_mac_f32_e32 v43, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 126: v_add_f32_sdwa v37, -1.0, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v36)); float cl = clamp(r0, 0.0, 1.0); v37 = U(cl); }
	// 128: v_cndmask_b32_e64 v11, v11, s0, s[22:23]
	if (ex) { v11 = (m22 ? s0 : v11); }
	// 129: v_mul_f32_e32 v32, v26, v32
	if (ex) { float r0 = esc_fmul(F(v26), F(v32)); v32 = U(r0); }
	// 130: v_cndmask_b32_e64 v38, v10, s1, s[24:25]
	if (ex) { v38 = (m24 ? s1 : v10); }
	// 131: v_mul_f32_e32 v12, v17, v16
	if (ex) { float r0 = esc_fmul(F(v17), F(v16)); v12 = U(r0); }
	// 132: v_mul_f32_e32 v34, v25, v37
	if (ex) { float r0 = esc_fmul(F(v25), F(v37)); v34 = U(r0); }
	// 133: v_mul_f32_e32 v11, v11, v24
	if (ex) { float r0 = esc_fmul(F(v11), F(v24)); v11 = U(r0); }
	// 134: v_mul_f32_e32 v18, v43, v21
	if (ex) { float r0 = esc_fmul(F(v43), F(v21)); v18 = U(r0); }
	// 135: v_mac_f32_e64 v39, -v43, v16
	if (ex) { precise float r0 = (-F(v43)) * F(v16); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 136: v_mad_f32 v40, v21, -v42, v12
	if (ex) { precise float r0 = F(v21) * (-F(v42)); precise float r1 = r0 + F(v12); v40 = U(r1); }
	m0 = ex && !(F(v34) <= F(s64)); // 137: v_cmp_nle_f32_sdwa s[0:1], v34, s64 src0_sel:DWORD src1_sel:DWORD
	// 138: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 139: v_mac_f32_e64 v18, -v17, v19
	if (ex) { precise float r0 = (-F(v17)) * F(v19); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 140: v_mul_f32_e32 v20, v22, v39
	if (ex) { float r0 = esc_fmul(F(v22), F(v39)); v20 = U(r0); }
	// 141: v_mul_f32_e32 v25, v22, v40
	if (ex) { float r0 = esc_fmul(F(v22), F(v40)); v25 = U(r0); }
	// 142: v_cndmask_b32_e64 v35, 0, v34, s[0:1]
	if (ex) { v35 = (m0 ? v34 : 0x00000000u); }
	m0 = ex && !(F(v38) <= F(s64)); // 143: v_cmp_nle_f32_sdwa s[0:1], v38, s64 src0_sel:DWORD src1_sel:DWORD
	// 144: v_mul_f32_e32 v18, v22, v18
	if (ex) { float r0 = esc_fmul(F(v22), F(v18)); v18 = U(r0); }
	// 145: v_cndmask_b32_sdwa v22, 0, s65, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v22 = (m106 ? s65 : 0x00000000u); }
	m106 = ex && !(F(v32) <= F(s64)); // 146: v_cmp_nle_f32_sdwa vcc, v32, s64 src0_sel:DWORD src1_sel:DWORD
	// 147: v_mov_b32_e32 v40, 0x3f4ccccd
	if (ex) { v40 = 0x3f4ccccdu; }
	// 148: v_cndmask_b32_e64 v37, 0, v38, s[0:1]
	if (ex) { v37 = (m0 ? v38 : 0x00000000u); }
	m68 = ex; // 149: s_mov_b64 s[68:69], exec
	// 150: v_cndmask_b32_e32 v36, 0, v32, vcc
	if (ex) { v36 = (m106 ? v32 : 0x00000000u); }
	m106 = ex && !(F(v11) <= F(s64)); // 151: v_cmp_nle_f32_sdwa vcc, v11, s64 src0_sel:DWORD src1_sel:DWORD
	// 152: v_cndmask_b32_e32 v39, 0, v11, vcc
	if (ex) { v39 = (m106 ? v11 : 0x00000000u); }
	// 154: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 155: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 156: v_mul_f32_e32 v10, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v10 = U(r0); }
	// 157: v_mac_f32_e32 v10, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 158: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 159: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 160: v_sqrt_f32_e32 v41, v10
	if (ex) { v41 = U(sqrt(flush(F(v10)))); }
	ex = ex && (F(s64) < F(v11)); // 161: v_cmpx_lt_f32_e32 s64, v11
	// 163: s_load_dwordx4 s[8:11], s[56:57], 0x50
	s8 = ubo(12);
	s9 = ubo(13);
	s10 = ubo(14);
	// 164: s_load_dword vcc_lo, s[56:57], 0x6c
	s106 = ubo(15);
	// 167: image_sample v[10:12], v[13:14], s[0:7], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 168: v_mov_b32_e32 v40, vcc_lo
	if (ex) { v40 = s106; }
	// 169: v_mov_b32_e32 v30, s8
	if (ex) { v30 = s8; }
	// 170: v_mov_b32_e32 v29, s9
	if (ex) { v29 = s9; }
	// 171: v_mov_b32_e32 v28, s10
	if (ex) { v28 = s10; }
	// 173: v_mad_f32 v27, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 174: v_mad_f32 v31, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 175: v_mul_f32_e32 v10, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v10 = U(r0); }
	// 176: v_mac_f32_e32 v10, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 177: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 178: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 179: v_sqrt_f32_e32 v33, v10
	if (ex) { v33 = U(sqrt(flush(F(v10)))); }
	ex = m68; // 180: s_mov_b64 exec, s[68:69]
	// 181: v_sub_f32_e32 v11, v27, v7
	if (ex) { float r0 = esc_fsub(F(v27), F(v7)); v11 = U(r0); }
	// 182: v_sub_f32_e32 v27, v31, v8
	if (ex) { float r0 = esc_fsub(F(v31), F(v8)); v27 = U(r0); }
	// 183: v_sub_f32_e32 v31, v33, v41
	if (ex) { float r0 = esc_fsub(F(v33), F(v41)); v31 = U(r0); }
	// 184: v_sub_f32_e32 v10, v30, v4
	if (ex) { float r0 = esc_fsub(F(v30), F(v4)); v10 = U(r0); }
	// 185: v_sub_f32_e32 v29, v29, v5
	if (ex) { float r0 = esc_fsub(F(v29), F(v5)); v29 = U(r0); }
	// 186: v_mac_f32_e32 v7, v11, v39
	if (ex) { precise float r0 = F(v11) * F(v39); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 187: v_mac_f32_e32 v8, v27, v39
	if (ex) { precise float r0 = F(v27) * F(v39); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 188: v_mac_f32_e32 v41, v31, v39
	if (ex) { precise float r0 = F(v31) * F(v39); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 189: v_sub_f32_e32 v30, v28, v6
	if (ex) { float r0 = esc_fsub(F(v28), F(v6)); v30 = U(r0); }
	// 190: v_sub_f32_e32 v12, v12, v9
	if (ex) { float r0 = esc_fsub(F(v12), F(v9)); v12 = U(r0); }
	// 191: v_mul_f32_e32 v11, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v11 = U(r0); }
	// 192: v_sub_f32_e32 v27, v40, v23
	if (ex) { float r0 = esc_fsub(F(v40), F(v23)); v27 = U(r0); }
	// 193: v_mad_f32 v31, v39, v29, v5
	if (ex) { precise float r0 = F(v39) * F(v29); precise float r1 = r0 + F(v5); v31 = U(r1); }
	// 194: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	// 195: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 196: v_mac_f32_e32 v11, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 197: v_mad_f32 v5, v39, v27, v23
	if (ex) { precise float r0 = F(v39) * F(v27); precise float r1 = r0 + F(v23); v5 = U(r1); }
	// 198: v_mac_f32_e32 v4, v10, v39
	if (ex) { precise float r0 = F(v10) * F(v39); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 199: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 200: v_mac_f32_e32 v6, v30, v39
	if (ex) { precise float r0 = F(v30) * F(v39); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 201: v_mac_f32_e32 v11, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 202: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 203: v_mac_f32_e32 v9, v12, v39
	if (ex) { precise float r0 = F(v12) * F(v39); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 204: v_rsq_f32_e32 v23, v11
	if (ex) { v23 = U(inversesqrt(flush(F(v11)))); }
	// 205: v_mul_f32_e32 v27, v23, v7
	if (ex) { float r0 = esc_fmul(F(v23), F(v7)); v27 = U(r0); }
	// 206: v_mul_f32_e32 v11, v23, v41
	if (ex) { float r0 = esc_fmul(F(v23), F(v41)); v11 = U(r0); }
	// 207: v_mul_f32_e32 v23, v23, v8
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); v23 = U(r0); }
	ex = ex && (F(s64) < F(v38)); // 208: v_cmpx_lt_f32_e32 s64, v38
	// 210: s_load_dwordx2 vcc, s[56:57], 0x90
	s106 = ubo(16);
	s107 = ubo(17);
	// 212: v_mad_f32 v10, vcc_hi, v5, -v5
	if (ex) { precise float r0 = F(s107) * F(v5); precise float r1 = r0 + (-F(v5)); v10 = U(r1); }
	// 213: v_mad_f32 v28, vcc_lo, v4, -v4
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + (-F(v4)); v28 = U(r1); }
	// 214: v_mad_f32 v8, vcc_lo, v31, -v31
	if (ex) { precise float r0 = F(s106) * F(v31); precise float r1 = r0 + (-F(v31)); v8 = U(r1); }
	// 215: v_mad_f32 v7, vcc_lo, v6, -v6
	if (ex) { precise float r0 = F(s106) * F(v6); precise float r1 = r0 + (-F(v6)); v7 = U(r1); }
	// 216: v_mad_f32 v10, v38, v10, v5
	if (ex) { precise float r0 = F(v38) * F(v10); precise float r1 = r0 + F(v5); v10 = U(r1); }
	// 217: v_mad_f32 v28, v38, v28, v4
	if (ex) { precise float r0 = F(v38) * F(v28); precise float r1 = r0 + F(v4); v28 = U(r1); }
	// 218: v_mad_f32 v29, v38, v8, v31
	if (ex) { precise float r0 = F(v38) * F(v8); precise float r1 = r0 + F(v31); v29 = U(r1); }
	// 219: v_mad_f32 v30, v38, v7, v6
	if (ex) { precise float r0 = F(v38) * F(v7); precise float r1 = r0 + F(v6); v30 = U(r1); }
	ex = m68; // 220: s_mov_b64 exec, s[68:69]
	// 221: v_sub_f32_e32 v8, v28, v4
	if (ex) { float r0 = esc_fsub(F(v28), F(v4)); v8 = U(r0); }
	// 222: v_sub_f32_e32 v28, v29, v31
	if (ex) { float r0 = esc_fsub(F(v29), F(v31)); v28 = U(r0); }
	// 223: v_sub_f32_e32 v29, v30, v6
	if (ex) { float r0 = esc_fsub(F(v30), F(v6)); v29 = U(r0); }
	// 224: v_sub_f32_e32 v10, v10, v5
	if (ex) { float r0 = esc_fsub(F(v10), F(v5)); v10 = U(r0); }
	// 225: v_mov_b32_e32 v7, 0x3f4ccccd
	if (ex) { v7 = 0x3f4ccccdu; }
	// 226: v_mad_f32 v30, v37, v8, v4
	if (ex) { precise float r0 = F(v37) * F(v8); precise float r1 = r0 + F(v4); v30 = U(r1); }
	// 227: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 228: v_mac_f32_e32 v31, v28, v37
	if (ex) { precise float r0 = F(v28) * F(v37); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 229: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 230: v_mac_f32_e32 v6, v29, v37
	if (ex) { precise float r0 = F(v29) * F(v37); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 231: v_mac_f32_e32 v5, v10, v37
	if (ex) { precise float r0 = F(v10) * F(v37); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 232: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	ex = ex && (F(s64) < F(v32)); // 233: v_cmpx_lt_f32_e32 s64, v32
	// 235: s_load_dword vcc_lo, s[56:57], 0xbc
	s106 = ubo(18);
	// 236: s_load_dwordx4 s[0:3], s[56:57], 0xa0
	s0 = ubo(19);
	s1 = ubo(20);
	s2 = ubo(21);
	// 238: v_mov_b32_e32 v7, vcc_lo
	if (ex) { v7 = s106; }
	// 239: v_mov_b32_e32 v10, s0
	if (ex) { v10 = s0; }
	// 240: v_mov_b32_e32 v12, s1
	if (ex) { v12 = s1; }
	// 241: v_mov_b32_e32 v28, s2
	if (ex) { v28 = s2; }
	ex = m68; // 242: s_mov_b64 exec, s[68:69]
	m106 = m68; // 243: s_mov_b64 vcc, s[68:69]
	// 244: v_sub_f32_e32 v10, v10, v30
	if (ex) { float r0 = esc_fsub(F(v10), F(v30)); v10 = U(r0); }
	// 245: v_sub_f32_e32 v12, v12, v31
	if (ex) { float r0 = esc_fsub(F(v12), F(v31)); v12 = U(r0); }
	// 246: v_sub_f32_e32 v28, v28, v6
	if (ex) { float r0 = esc_fsub(F(v28), F(v6)); v28 = U(r0); }
	// 247: v_sub_f32_e32 v29, v7, v5
	if (ex) { float r0 = esc_fsub(F(v7), F(v5)); v29 = U(r0); }
	// 248: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 249: v_mac_f32_e32 v30, v10, v36
	if (ex) { precise float r0 = F(v10) * F(v36); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 250: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 251: v_mad_f32 v32, v36, v28, v6
	if (ex) { precise float r0 = F(v36) * F(v28); precise float r1 = r0 + F(v6); v32 = U(r1); }
	// 252: v_mad_f32 v29, v36, v29, v5
	if (ex) { precise float r0 = F(v36) * F(v29); precise float r1 = r0 + F(v5); v29 = U(r1); }
	// 253: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 254: v_mac_f32_e32 v31, v12, v36
	if (ex) { precise float r0 = F(v12) * F(v36); precise float r1 = r0 + F(v31); v31 = U(r1); }
	ex = ex && (F(s64) < F(v34)); // 255: v_cmpx_lt_f32_e32 s64, v34
	// 257: s_load_dwordx4 s[0:3], s[56:57], 0xe0
	s0 = ubo(22);
	s1 = ubo(23);
	s2 = ubo(24);
	// 259: v_mov_b32_e32 v7, s0
	if (ex) { v7 = s0; }
	// 260: v_mov_b32_e32 v28, s1
	if (ex) { v28 = s1; }
	// 261: v_mov_b32_e32 v10, s2
	if (ex) { v10 = s2; }
	ex = m106; // 262: s_mov_b64 exec, vcc
	// 263: v_sub_f32_e32 v12, v7, v30
	if (ex) { float r0 = esc_fsub(F(v7), F(v30)); v12 = U(r0); }
	// 264: v_sub_f32_e32 v28, v28, v31
	if (ex) { float r0 = esc_fsub(F(v28), F(v31)); v28 = U(r0); }
	// 265: v_sub_f32_e32 v10, v10, v32
	if (ex) { float r0 = esc_fsub(F(v10), F(v32)); v10 = U(r0); }
	// 266: v_sub_f32_e32 v7, 0x3f4ccccd, v29
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v29)); v7 = U(r0); }
	m106 = ex && (F(s65) > F(s64)); // 267: v_cmp_gt_f32_sdwa vcc, s65, s64 src0_sel:DWORD src1_sel:DWORD
	// 268: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 269: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 270: v_mac_f32_e32 v30, v12, v35
	if (ex) { precise float r0 = F(v12) * F(v35); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 271: v_mac_f32_e32 v31, v28, v35
	if (ex) { precise float r0 = F(v28) * F(v35); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 272: v_mac_f32_e32 v32, v10, v35
	if (ex) { precise float r0 = F(v10) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 273: v_mac_f32_e32 v29, v7, v35
	if (ex) { precise float r0 = F(v7) * F(v35); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 274: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	bool c274 = m106; // 275: s_cbranch_vccz 30 (uniforme: vcc de dos escalares)
	if (c274) {
		// 276: s_load_dword s0, s[60:61], 0x300
		s0 = ubo(25);
		// 277: s_load_dwordx2 vcc, s[56:57], 0x128
		s106 = ubo(26);
		s107 = ubo(27);
		// 279: v_mad_f32 v7, s0, vcc_lo, v13
		if (ex) { precise float r0 = F(s0) * F(s106); precise float r1 = r0 + F(v13); v7 = U(r1); }
		// 280: v_mad_f32 v8, s0, vcc_hi, v14
		if (ex) { precise float r0 = F(s0) * F(s107); precise float r1 = r0 + F(v14); v8 = U(r1); }
		// 283: image_sample v[4:6], v[13:14], s[16:23], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx6, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
		// 284: s_load_dword s2, s[60:61], 0x970
		s2 = ubo(28);
		// 285: s_load_dword s1, s[56:57], 0x120
		s1 = ubo(29);
		// 286: image_sample v7, v[7:8], s[24:31], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); } }
		// 288: v_mul_f32_sdwa v8, s2, s1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s2), F(s1)); v8 = U(r0); }
		// 290: v_mul_f32_e32 v4, v8, v4
		if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v4 = U(r0); }
		// 292: v_mul_f32_e32 v8, v8, v7
		if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v8 = U(r0); }
		// 293: v_mul_f32_e32 v7, v4, v7
		if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v7 = U(r0); }
		// 294: v_mul_f32_e32 v4, v8, v5
		if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v4 = U(r0); }
		// 295: v_mul_f32_e32 v6, v8, v6
		if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v6 = U(r0); }
	}
	// 296: v_mul_f32_e32 v8, v19, v27
	if (ex) { float r0 = esc_fmul(F(v19), F(v27)); v8 = U(r0); }
	// 297: v_mul_f32_e32 v21, v21, v27
	if (ex) { float r0 = esc_fmul(F(v21), F(v27)); v21 = U(r0); }
	// 298: v_mul_f32_e32 v19, v16, v27
	if (ex) { float r0 = esc_fmul(F(v16), F(v27)); v19 = U(r0); }
	// 299: v_interp_p1_f32_e32 v14, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 300: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 301: v_mad_f32 v13, v25, v23, v8
	if (ex) { precise float r0 = F(v25) * F(v23); precise float r1 = r0 + F(v8); v13 = U(r1); }
	// 302: v_mac_f32_e32 v21, v23, v20
	if (ex) { precise float r0 = F(v23) * F(v20); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 303: v_mad_f32 v23, v18, v23, v19
	if (ex) { precise float r0 = F(v18) * F(v23); precise float r1 = r0 + F(v19); v23 = U(r1); }
	if (ex) v14 = iattr(0, 2); // 304: v_interp_p2_f32_e32 v14, v1, attr0.z
	// 305: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 306: v_mac_f32_e32 v13, v11, v43
	if (ex) { precise float r0 = F(v11) * F(v43); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 307: v_mac_f32_e32 v21, v11, v17
	if (ex) { precise float r0 = F(v11) * F(v17); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 308: v_mac_f32_e32 v23, v11, v42
	if (ex) { precise float r0 = F(v11) * F(v42); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 309: v_rcp_f32_e32 v14, v14
	if (ex) { v14 = U((1.0 / flush(F(v14)))); }
	if (ex) v5 = iattr(0, 1); // 310: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 311: v_mul_f32_e32 v19, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v19 = U(r0); }
	if (ex) v0 = iattr(0, 0); // 312: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 313: s_load_dword vcc_lo, s[56:57], 0x20
	s106 = ubo(30);
	// 314: s_load_dwordx2 s[0:1], s[60:61], 0x2a8
	s0 = ubo(31);
	s1 = ubo(32);
	// 315: v_mul_f32_e32 v5, v14, v5
	if (ex) { float r0 = esc_fmul(F(v14), F(v5)); v5 = U(r0); }
	// 316: v_mad_f32 v8, v21, v21, v19
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v19); v8 = U(r1); }
	// 317: v_mul_f32_e32 v20, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v20 = U(r0); }
	// 319: v_mul_f32_sdwa v1, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 320: v_mul_f32_e32 v0, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v0 = U(r0); }
	// 321: v_mad_f32 v24, -0.5, v5, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 322: v_mac_f32_e32 v8, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 323: v_mad_f32 v25, 0.5, v20, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 324: v_mul_f32_e32 v5, v4, v22
	if (ex) { float r0 = esc_fmul(F(v4), F(v22)); v5 = U(r0); }
	// 325: v_mul_f32_e32 v4, v6, v22
	if (ex) { float r0 = esc_fmul(F(v6), F(v22)); v4 = U(r0); }
	// 326: v_mad_f32 v24, v3, s1, -v24
	if (ex) { precise float r0 = F(v3) * F(s1); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	// 327: v_rsq_f32_e32 v7, v8
	if (ex) { v7 = U(inversesqrt(flush(F(v8)))); }
	// 328: v_mad_f32 v25, s0, v2, -v25
	if (ex) { precise float r0 = F(s0) * F(v2); precise float r1 = r0 + (-F(v25)); v25 = U(r1); }
	m2 = ex; // 329: s_mov_b64 s[2:3], exec
	// 330: v_mul_f32_e32 v13, v7, v13
	if (ex) { float r0 = esc_fmul(F(v7), F(v13)); v13 = U(r0); }
	// 331: v_mul_f32_e32 v14, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v14 = U(r0); }
	// 332: v_mul_f32_e32 v6, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v6 = U(r0); }
	// 333: v_mad_f32 v2, |v7|, |v21|, |v13|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v21)); precise float r1 = r0 + abs(F(v13)); v2 = U(r1); }
	// 334: v_mac_f32_e64 v2, |v23|, |v7|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v7)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 335: v_rcp_f32_e32 v11, v2
	if (ex) { v11 = U((1.0 / flush(F(v2)))); }
	// 336: v_mul_f32_e32 v7, v11, v14
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); v7 = U(r0); }
	// 337: v_mul_f32_e32 v8, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v8 = U(r0); }
	// 338: v_mul_f32_e32 v11, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v11 = U(r0); }
	// 339: v_mov_b32_e32 v6, v8
	if (ex) { v6 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 340: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 342: v_cmp_le_f32_e32 vcc, 0, v8
	// 343: v_add_f32_sdwa v6, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v6 = U(r0); }
	// 344: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 345: v_cndmask_b32_sdwa v6, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v6))) : v6); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 346: v_cmp_le_f32_e32 vcc, 0, v11
	// 347: v_cndmask_b32_sdwa v11, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v7))) : v7); }
	ex = m2; // 348: s_mov_b64 exec, s[2:3]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 349: s_bfm_b32 vcc_lo, 4, 20
	// 350: v_fma_f32 v13, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 351: v_log_f32_sdwa v19, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v32))))); }
	// 352: v_log_f32_sdwa v8, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v31))))); }
	// 353: v_max_f32_sdwa v11, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v11 = U(cl); }
	// 354: v_add_f32_sdwa v7, |v43|, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v43)), abs(F(v17))); v7 = U(r0); }
	// 355: v_mad_f32 v14, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 356: v_mul_f32_e32 v16, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v16 = U(r0); }
	// 357: v_fma_f32 v13, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 358: v_mul_f32_e32 v6, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v6 = U(r0); }
	// 359: v_log_f32_sdwa v8, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v30))))); }
	// 360: v_cvt_u32_f32_e32 v12, v14
	if (ex) { v12 = cvt_u32(F(v14)); }
	// 361: v_exp_f32_e32 v20, v16
	if (ex) { v20 = U(exp2(flush(F(v16)))); }
	// 362: v_mad_f32 v14, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 363: v_add_f32_sdwa v16, v7, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v42))); v16 = U(r0); }
	// 364: v_mad_f32 v7, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 365: v_and_b32_e32 v19, 0xfff, v12
	if (ex) { v19 = (0x00000fffu & v12); }
	// 366: v_mul_f32_e32 v11, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v11 = U(r0); }
	// 367: v_exp_f32_e32 v12, v6
	if (ex) { v12 = U(exp2(flush(F(v6)))); }
	// 368: v_mul_f32_e32 v13, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v13 = U(r0); }
	// 369: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 370: v_rcp_f32_e32 v8, v16
	if (ex) { v8 = U((1.0 / flush(F(v16)))); }
	// 371: v_lshlrev_b32_e32 v6, 12, v19
	if (ex) { v6 = (v19 << (0x0000000cu & 31u)); }
	// 372: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 373: v_max_f32_sdwa v10, 0, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v29)), 0.0, 1.0); v10 = U(cl); }
	// 374: v_cvt_pk_u8_f32 v11, v11, 2, 0xff000000
	if (ex) { v11 = cvt_pk_u8(F(v11), 0x00000002u, 0xff000000u); }
	// 375: v_mul_f32_e32 v12, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v12 = U(r0); }
	// 376: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 377: v_lshl_or_b32 v14, v14, 4, 0x8001
	if (ex) { v14 = ((v14 << (0x00000004u & 31u)) | 0x00008001u); }
	// 378: v_max_f32_sdwa v16, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v16 = U(cl); }
	// 379: v_mul_f32_e32 v9, v8, v42
	if (ex) { float r0 = esc_fmul(F(v8), F(v42)); v9 = U(r0); }
	// 380: v_and_or_b32 v6, 0xfff, v7, v6
	if (ex) { v6 = ((0x00000fffu & v7) | v6); }
	// 381: v_mul_f32_e32 v7, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v7 = U(r0); }
	// 382: v_cvt_pk_u8_f32 v11, v12, 1, v11
	if (ex) { v11 = cvt_pk_u8(F(v12), 0x00000001u, v11); }
	// 383: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	// 384: v_and_or_b32 v12, 0xff0080f1, v14, vcc_lo
	if (ex) { v12 = ((0xff0080f1u & v14) | s106); }
	// 385: v_mul_f32_e32 v14, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v14 = U(r0); }
	// 386: v_mul_f32_e32 v10, v8, v43
	if (ex) { float r0 = esc_fmul(F(v8), F(v43)); v10 = U(r0); }
	// 387: v_cvt_pk_u8_f32 v6, v7, 3, v6
	if (ex) { v6 = cvt_pk_u8(F(v7), 0x00000003u, v6); }
	// 388: v_cvt_pk_u8_f32 v7, v13, 0, v11
	if (ex) { v7 = cvt_pk_u8(F(v13), 0x00000000u, v11); }
	// 389: v_mul_f32_e32 v11, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v11 = U(r0); }
	// 390: v_cvt_pk_u8_f32 v8, v14, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000003u, v12); }
	// 391: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 392: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 394: v_cmp_le_f32_e32 vcc, 0, v10
	// 395: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 396: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 397: v_cmp_le_f32_e32 vcc, 0, v11
	// 398: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 399: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 400: s_mov_b64 exec, s[2:3]
	// 401: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 402: v_mul_f32_e32 v5, 0x3a83126f, v5
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v5)); v5 = U(r0); }
	// 403: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 404: v_max_f32_sdwa v11, 0, v1 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v1)), 0.0, 1.0); v11 = U(cl); }
	// 405: v_mul_f32_e32 v0, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v0 = U(r0); }
	// 406: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 407: v_mul_f32_e32 v1, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v1 = U(r0); }
	// 408: v_mad_f32 v4, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 409: v_mad_f32 v10, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 410: v_cvt_pkrtz_f16_f32_e32 v0, v0, v5
	if (ex) { v0 = pkrtz(F(v0), F(v5)); }
	// 411: v_cvt_u32_f32_sdwa v5, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 412: v_cvt_pkrtz_f16_f32_e64 v1, v1, 0
	if (ex) { v1 = pkrtz(F(v1), F(0x00000000u)); }
	// 413: v_cvt_u32_f32_e32 v3, v4
	if (ex) { v3 = cvt_u32(F(v4)); }
	// 414: v_cvt_u32_f32_e32 v4, v10
	if (ex) { v4 = cvt_u32(F(v10)); }
	// 415: v_cvt_pkrtz_f16_f32_e32 v2, v25, v24
	if (ex) { v2 = pkrtz(F(v25), F(v24)); }
	// 416: v_lshlrev_b32_sdwa v5, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v5 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 417: v_and_or_b32 v3, 0xff, v3, v5
	if (ex) { v3 = ((0x000000ffu & v3) | v5); }
	// 418: v_lshl_or_b32 v3, v4, 16, v3
	if (ex) { v3 = ((v4 << (0x00000010u & 31u)) | v3); }
	// 419: v_and_b32_e32 v3, 0xf0ffffff, v3
	if (ex) { v3 = (0xf0ffffffu & v3); }
	ex = m58; // 420: s_mov_b64 exec, s[58:59]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 421: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 422: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 423: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 424: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 425: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v0, v1, 0u, 0u); // 426: exp mrt5 v0, v0, v1, v1 done compr
}
