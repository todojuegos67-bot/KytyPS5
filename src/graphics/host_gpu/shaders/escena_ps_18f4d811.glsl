// GENERADO por tools/rn/escena/gen.py desde 18f4d81108c7d018 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 4: s_load_dword s12, s[16:17], 0x3c
	s12 = ubo(0);
	// 5: s_load_dword s44, s[16:17], 0x80
	s44 = ubo(1);
	m36 = ex; // 6: s_mov_b64 s[36:37], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	s24 = 0x00000000u; // 8: s_mov_b32 s24, 0
	m106 = ex && (F(s44) > F(s12)); // 10: v_cmp_gt_f32_sdwa vcc, s44, s12 src0_sel:DWORD src1_sel:DWORD
	s25 = 0x00000000u; // 11: s_mov_b32 s25, 0
	s26 = 0x00000000u; // 12: s_mov_b32 s26, 0
	bool c12 = m106; // 13: s_cbranch_vccz 2 (uniforme: vcc de dos escalares)
	if (c12) {
		// 14: s_load_dwordx4 s[24:27], s[16:17], 0x70
		s24 = ubo(2);
		s25 = ubo(3);
		s26 = ubo(4);
	}
	if (ex) v5 = imov(1, 1, 2); // 17: v_interp_mov_f32_e32 v5, p0, attr1.y
	if (ex) v6 = imov(1, 1, 0); // 18: v_interp_mov_f32_e32 v6, p10, attr1.y
	if (ex) v4 = imov(1, 1, 1); // 19: v_interp_mov_f32_e32 v4, p20, attr1.y
	if (ex) v12 = imov(1, 3, 2); // 20: v_interp_mov_f32_e32 v12, p0, attr1.w
	if (ex) v8 = imov(1, 2, 2); // 21: v_interp_mov_f32_e32 v8, p0, attr1.z
	if (ex) v13 = imov(1, 2, 1); // 22: v_interp_mov_f32_e32 v13, p20, attr1.z
	// 23: v_fma_mix_f32 v7, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v7 = U(r0); }
	// 24: v_fma_mix_f32 v11, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v11 = U(r0); }
	// 25: v_fma_mix_f32 v6, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v6 = U(r0); }
	// 26: v_fma_mix_f32 v9, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v9 = U(r0); }
	if (ex) v4 = imov(1, 3, 0); // 27: v_interp_mov_f32_e32 v4, p10, attr1.w
	// 28: v_fma_mix_f32 v10, v0, v7, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v5)); v10 = U(r0); }
	// 29: v_fma_mix_f32 v11, v0, v11, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v5 >> 16u))); v11 = U(r0); }
	if (ex) v5 = imov(1, 3, 1); // 30: v_interp_mov_f32_e32 v5, p20, attr1.w
	if (ex) v7 = imov(1, 2, 0); // 31: v_interp_mov_f32_e32 v7, p10, attr1.z
	// 34: v_mac_f32_e32 v10, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 35: v_mac_f32_e32 v11, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 36: v_fma_mix_f32 v17, 1.0, v5, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v12 >> 16u)))); v17 = U(r0); }
	// 38: v_fma_mix_f32 v18, 1.0, v7, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v8))); v18 = U(r0); }
	// 39: v_fma_mix_f32 v20, 1.0, v7, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v8 >> 16u)))); v20 = U(r0); }
	// 40: v_fma_mix_f32 v9, 1.0, v4, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v12))); v9 = U(r0); }
	// 41: v_fma_mix_f32 v15, 1.0, v5, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v12))); v15 = U(r0); }
	// 42: v_fma_mix_f32 v16, 1.0, v4, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v12 >> 16u)))); v16 = U(r0); }
	// 44: image_sample v[4:6], v[10:11], s[4:11], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	if (ex) v21 = imov(2, 0, 2); // 45: v_interp_mov_f32_e32 v21, p0, attr2.x
	// 46: v_fma_mix_f32 v22, v0, v9, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v12)); v22 = U(r0); }
	// 47: v_fma_mix_f32 v9, 1.0, v13, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v8 >> 16u)))); v9 = U(r0); }
	// 48: v_fma_mix_f32 v12, v0, v16, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v12 >> 16u))); v12 = U(r0); }
	// 49: v_fma_mix_f32 v23, v0, v18, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v8)); v23 = U(r0); }
	if (ex) v18 = imov(3, 0, 1); // 50: v_interp_mov_f32_e32 v18, p20, attr3.x
	// 51: v_mac_f32_e32 v22, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 52: v_fma_mix_f32 v14, 1.0, v13, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v8))); v14 = U(r0); }
	if (ex) v13 = imov(3, 0, 2); // 53: v_interp_mov_f32_e32 v13, p0, attr3.x
	// 54: v_fma_mix_f32 v8, v0, v20, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v8 >> 16u))); v8 = U(r0); }
	// 55: v_mac_f32_e32 v12, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	if (ex) v17 = imov(3, 0, 0); // 56: v_interp_mov_f32_e32 v17, p10, attr3.x
	// 57: v_cvt_f32_i32_e32 v16, v21
	if (ex) { v16 = U(float(int(v21))); }
	// 58: v_mac_f32_e32 v23, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 59: v_mac_f32_e32 v8, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 60: v_mul_f32_e32 v15, v22, v12
	if (ex) { float r0 = esc_fmul(F(v22), F(v12)); v15 = U(r0); }
	// 61: v_fma_mix_f32 v19, 1.0, v17, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v13 >> 16u)))); v19 = U(r0); }
	// 62: v_fma_mix_f32 v20, 1.0, v17, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v13))); v20 = U(r0); }
	// 63: v_fma_mix_f32 v17, 1.0, v18, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v13 >> 16u)))); v17 = U(r0); }
	// 64: v_fma_mix_f32 v18, 1.0, v18, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v13))); v18 = U(r0); }
	m2 = ex; // 65: s_mov_b64 s[2:3], exec
	// 66: v_fma_mix_f32 v7, v0, v19, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v13 >> 16u))); v7 = U(r0); }
	// 67: v_fma_mix_f32 v9, v0, v20, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v13)); v9 = U(r0); }
	// 69: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 70: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 71: v_mac_f32_e32 v7, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 72: v_mac_f32_e32 v9, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 73: v_mul_f32_e32 v18, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v18 = U(r0); }
	// 74: v_mul_f32_e32 v13, v23, v9
	if (ex) { float r0 = esc_fmul(F(v23), F(v9)); v13 = U(r0); }
	// 75: v_mac_f32_e64 v15, -v23, v7
	if (ex) { precise float r0 = (-F(v23)) * F(v7); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 76: v_mac_f32_e64 v18, -v22, v9
	if (ex) { precise float r0 = (-F(v22)) * F(v9); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 77: v_mac_f32_e64 v13, -v8, v12
	if (ex) { precise float r0 = (-F(v8)) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 78: v_mul_f32_e32 v15, v16, v15
	if (ex) { float r0 = esc_fmul(F(v16), F(v15)); v15 = U(r0); }
	// 79: v_mul_f32_e32 v17, v16, v18
	if (ex) { float r0 = esc_fmul(F(v16), F(v18)); v17 = U(r0); }
	// 80: v_mul_f32_e32 v18, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v18 = U(r0); }
	// 81: v_mul_f32_e32 v16, v16, v13
	if (ex) { float r0 = esc_fmul(F(v16), F(v13)); v16 = U(r0); }
	// 82: v_mac_f32_e32 v18, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 83: v_sub_f32_e32 v19, 1.0, v18
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v18)); v19 = U(r0); }
	// 84: v_max_f32_e32 v19, 0, v19
	if (ex) { v19 = U(fmax_e(F(0x00000000u), F(v19))); }
	// 85: v_add_f32_e32 v18, v19, v18
	if (ex) { float r0 = esc_fadd(F(v19), F(v18)); v18 = U(r0); }
	// 86: v_sqrt_f32_e32 v19, v19
	if (ex) { v19 = U(sqrt(flush(F(v19)))); }
	// 87: v_rsq_f32_e32 v20, v18
	if (ex) { v20 = U(inversesqrt(flush(F(v18)))); }
	// 88: v_mul_f32_e32 v18, v20, v4
	if (ex) { float r0 = esc_fmul(F(v20), F(v4)); v18 = U(r0); }
	// 89: v_mul_f32_e32 v5, v20, v5
	if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v5 = U(r0); }
	// 90: v_mul_f32_e32 v4, v20, v19
	if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v4 = U(r0); }
	// 91: v_mul_f32_e32 v14, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v14 = U(r0); }
	// 92: v_mul_f32_e32 v9, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v9 = U(r0); }
	// 93: v_mul_f32_e32 v13, v7, v18
	if (ex) { float r0 = esc_fmul(F(v7), F(v18)); v13 = U(r0); }
	// 94: v_mac_f32_e32 v14, v5, v17
	if (ex) { precise float r0 = F(v5) * F(v17); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 95: v_mac_f32_e32 v9, v5, v15
	if (ex) { precise float r0 = F(v5) * F(v15); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 96: v_mad_f32 v7, v16, v5, v13
	if (ex) { precise float r0 = F(v16) * F(v5); precise float r1 = r0 + F(v13); v7 = U(r1); }
	// 97: v_mac_f32_e32 v14, v4, v23
	if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 98: v_mac_f32_e32 v9, v4, v8
	if (ex) { precise float r0 = F(v4) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 99: v_mac_f32_e32 v7, v4, v22
	if (ex) { precise float r0 = F(v4) * F(v22); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 100: v_mul_f32_e32 v4, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v4 = U(r0); }
	// 101: v_mac_f32_e32 v4, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 102: v_mac_f32_e32 v4, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 103: v_rsq_f32_e32 v15, v4
	if (ex) { v15 = U(inversesqrt(flush(F(v4)))); }
	// 104: v_mul_f32_e32 v14, v15, v14
	if (ex) { float r0 = esc_fmul(F(v15), F(v14)); v14 = U(r0); }
	// 105: v_mul_f32_e32 v12, v15, v7
	if (ex) { float r0 = esc_fmul(F(v15), F(v7)); v12 = U(r0); }
	// 106: v_mul_f32_e32 v4, v15, v9
	if (ex) { float r0 = esc_fmul(F(v15), F(v9)); v4 = U(r0); }
	// 107: v_mad_f32 v5, |v15|, |v9|, |v14|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v9)); precise float r1 = r0 + abs(F(v14)); v5 = U(r1); }
	// 108: v_mac_f32_e64 v5, |v7|, |v15|
	if (ex) { precise float r0 = abs(F(v7)) * abs(F(v15)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 109: v_rcp_f32_e32 v5, v5
	if (ex) { v5 = U((1.0 / flush(F(v5)))); }
	// 110: v_mul_f32_e32 v12, v5, v12
	if (ex) { float r0 = esc_fmul(F(v5), F(v12)); v12 = U(r0); }
	// 111: v_mul_f32_e32 v13, v5, v14
	if (ex) { float r0 = esc_fmul(F(v5), F(v14)); v13 = U(r0); }
	// 112: v_mul_f32_e32 v5, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
	// 113: v_mov_b32_e32 v4, v13
	if (ex) { v4 = v13; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 114: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 116: v_cmp_le_f32_e32 vcc, 0, v13
	// 117: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 118: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 119: v_cmp_le_f32_e32 vcc, 0, v5
	// 120: v_add_f32_sdwa v5, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v5 = U(r0); }
	// 121: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	ex = m2; // 122: s_mov_b64 exec, s[2:3]
	// 123: v_add_f32_sdwa v12, |v23|, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v23)), abs(F(v8))); v12 = U(r0); }
	// 124: v_add_f32_sdwa v12, v12, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v22))); v12 = U(r0); }
	// 125: v_rcp_f32_e32 v13, v12
	if (ex) { v13 = U((1.0 / flush(F(v12)))); }
	// 126: v_mul_f32_e32 v12, v13, v22
	if (ex) { float r0 = esc_fmul(F(v13), F(v22)); v12 = U(r0); }
	// 127: v_mul_f32_e32 v9, v13, v23
	if (ex) { float r0 = esc_fmul(F(v13), F(v23)); v9 = U(r0); }
	// 128: v_mul_f32_e32 v7, v13, v8
	if (ex) { float r0 = esc_fmul(F(v13), F(v8)); v7 = U(r0); }
	// 129: v_mov_b32_e32 v8, v9
	if (ex) { v8 = v9; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 130: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 132: v_cmp_le_f32_e32 vcc, 0, v9
	// 133: v_add_f32_sdwa v8, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v8 = U(r0); }
	// 134: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v7)); // 135: v_cmp_le_f32_e32 vcc, 0, v7
	// 136: v_add_f32_sdwa v7, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v7 = U(r0); }
	// 137: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	ex = m2; // 138: s_mov_b64 exec, s[2:3]
	// 139: s_load_dwordx2 s[42:43], s[16:17], 0x20
	s42 = ubo(5);
	s43 = ubo(6);
	// 140: v_fma_f32 v12, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 141: v_fma_f32 v8, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	if (ex) v14 = imov(3, 1, 0); // 142: v_interp_mov_f32_e32 v14, p10, attr3.y
	// 143: v_fma_f32 v13, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	if (ex) v4 = imov(3, 1, 2); // 144: v_interp_mov_f32_e32 v4, p0, attr3.y
	if (ex) v16 = imov(3, 1, 1); // 145: v_interp_mov_f32_e32 v16, p20, attr3.y
	// 146: v_mad_f32 v9, 0x437f0000, v8, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 147: v_fma_f32 v5, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 148: v_mad_f32 v7, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v7 = U(r1); }
	// 149: v_fma_mix_f32 v14, 1.0, v14, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v4))); v14 = U(r0); }
	// 150: v_mad_f32 v12, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 151: v_cvt_u32_f32_e32 v15, v9
	if (ex) { v15 = cvt_u32(F(v9)); }
	// 152: v_fma_mix_f32 v16, 1.0, v16, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v4))); v16 = U(r0); }
	// 153: v_cvt_u32_f32_e32 v7, v7
	if (ex) { v7 = cvt_u32(F(v7)); }
	// 154: v_fma_mix_f32 v19, v0, v14, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v4)); v19 = U(r0); }
	// 155: v_cvt_u32_f32_e32 v9, v12
	if (ex) { v9 = cvt_u32(F(v12)); }
	// 156: v_mad_f32 v5, 0x437f0000, v5, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	m40 = ex && !(F(s44) <= F(s12)); // 157: v_cmp_nle_f32_sdwa s[40:41], s44, s12 src0_sel:DWORD src1_sel:DWORD
	// 158: v_and_b32_e32 v8, 0xfff, v7
	if (ex) { v8 = (0x00000fffu & v7); }
	// 159: v_interp_p1_f32_e32 v7, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 160: v_mac_f32_e64 v19, v16, v1 clamp
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v19); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
	// 161: v_cvt_u32_f32_sdwa v4, v5 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v5)) & 0xffu) << 16u); }
	// 162: v_mov_b32_e32 v16, s25
	if (ex) { v16 = s25; }
	// 163: v_lshlrev_b32_e32 v8, 12, v8
	if (ex) { v8 = (v8 << (0x0000000cu & 31u)); }
	if (ex) v7 = iattr(0, 2); // 164: v_interp_p2_f32_e32 v7, v1, attr0.z
	// 165: v_mad_f32 v18, 0x41700000, v19, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 168: s_load_dwordx8 s[8:15], s[16:17], 0x50
	s8 = ubo(7);
	s9 = ubo(8);
	s10 = ubo(9);
	s12 = ubo(10);
	s13 = ubo(11);
	s14 = ubo(12);
	// 169: v_rcp_f32_e32 v17, v7
	if (ex) { v17 = U((1.0 / flush(F(v7)))); }
	// 172: v_lshlrev_b32_sdwa v12, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v12 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 174: v_max_f32_sdwa v14, 0, s43 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s43)), 0.0, 1.0); v14 = U(cl); }
	// 175: v_mov_b32_e32 v5, s24
	if (ex) { v5 = s24; }
	// 176: v_and_or_b32 v4, 0xfff, v9, v8
	if (ex) { v4 = ((0x00000fffu & v9) | v8); }
	// 177: image_sample v[7:9], v[10:11], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 178: v_and_or_b32 v12, 0xff, v15, v12
	if (ex) { v12 = ((0x000000ffu & v15) | v12); }
	// 179: v_interp_p1_f32_e32 v15, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 180: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 181: v_mad_f32 v14, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 182: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 183: s_load_dwordx2 s[38:39], vcc, 0x2a8
	s38 = ubo(13);
	s39 = ubo(14);
	if (ex) v15 = iattr(0, 1); // 184: v_interp_p2_f32_e32 v15, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 185: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 186: s_load_dword vcc_lo, vcc, 0x970
	s106 = ubo(15);
	// 188: v_mad_f32 v16, -vcc_lo, s13, v16
	if (ex) { precise float r0 = (-F(s106)) * F(s13); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 189: v_mul_f32_sdwa v22, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s13)); v22 = U(r0); }
	// 190: v_mul_f32_e32 v1, v17, v15
	if (ex) { float r0 = esc_fmul(F(v17), F(v15)); v1 = U(r0); }
	// 191: v_mul_f32_e32 v0, v17, v0
	if (ex) { float r0 = esc_fmul(F(v17), F(v0)); v0 = U(r0); }
	// 192: v_cndmask_b32_e64 v15, 0, s44, s[40:41]
	if (ex) { v15 = (m40 ? s44 : 0x00000000u); }
	// 193: v_cvt_u32_f32_e32 v14, v14
	if (ex) { v14 = cvt_u32(F(v14)); }
	// 194: v_mad_f32 v5, -vcc_lo, s12, v5
	if (ex) { precise float r0 = (-F(s106)) * F(s12); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 195: v_mul_f32_sdwa v19, vcc_lo, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s14)); v19 = U(r0); }
	// 196: v_mad_f32 v20, -0.5, v1, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 197: v_mac_f32_e32 v22, v16, v15
	if (ex) { precise float r0 = F(v16) * F(v15); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 198: v_mad_f32 v21, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 199: image_sample v[0:1], v[10:11], s[16:23], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); } }
	// 200: v_mul_f32_sdwa v10, 2.0, s42 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s42)); v10 = U(r0); }
	// 201: v_mad_f32 v20, v3, s39, -v20
	if (ex) { precise float r0 = F(v3) * F(s39); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 202: v_mul_f32_e32 v11, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v11 = U(r0); }
	// 204: v_mul_f32_e32 v3, s10, v9
	if (ex) { float r0 = esc_fmul(F(s10), F(v9)); v3 = U(r0); }
	// 205: v_mul_f32_e32 v8, s9, v8
	if (ex) { float r0 = esc_fmul(F(s9), F(v8)); v8 = U(r0); }
	// 206: v_med3_f32 v17, 1.0, v10, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v10), F(0x00000000u)), 0.0, 1.0); v17 = U(cl); }
	// 207: v_cvt_u32_f32_e32 v10, v18
	if (ex) { v10 = cvt_u32(F(v18)); }
	// 208: v_mul_f32_e32 v7, s8, v7
	if (ex) { float r0 = esc_fmul(F(s8), F(v7)); v7 = U(r0); }
	// 209: v_mov_b32_e32 v18, s26
	if (ex) { v18 = s26; }
	// 210: v_mad_f32 v21, s38, v2, -v21
	if (ex) { precise float r0 = F(s38) * F(v2); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 211: v_mad_f32 v17, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 212: v_log_f32_sdwa v13, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v7))))); }
	// 213: v_mad_f32 v18, -vcc_lo, s14, v18
	if (ex) { precise float r0 = (-F(s106)) * F(s14); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 214: v_cvt_pkrtz_f16_f32_e32 v2, v21, v20
	if (ex) { v2 = pkrtz(F(v21), F(v20)); }
	// 215: v_cvt_u32_f32_e32 v16, v17
	if (ex) { v16 = cvt_u32(F(v17)); }
	// 216: v_mul_f32_sdwa v17, vcc_lo, s12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s12)); v17 = U(r0); }
	// 217: v_mac_f32_e32 v19, v18, v15
	if (ex) { precise float r0 = F(v18) * F(v15); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 218: v_lshl_or_b32 v16, v16, 16, v12
	if (ex) { v16 = ((v16 << (0x00000010u & 31u)) | v12); }
	// 219: v_mac_f32_e32 v17, v5, v15
	if (ex) { precise float r0 = F(v5) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 220: v_lshl_or_b32 v15, v10, 4, 0x8001
	if (ex) { v15 = ((v10 << (0x00000004u & 31u)) | 0x00008001u); }
	// 221: v_mul_f32_e32 v18, 0x3a83126f, v19
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v19)); v18 = U(r0); }
	// 223: v_max_f32_sdwa v5, 0, v0 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v0)), 0.0, 1.0); v5 = U(cl); }
	// 224: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 225: v_mul_f32_e32 v0, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v0 = U(r0); }
	// 226: v_and_b32_e32 v12, 0xff0080f1, v15
	if (ex) { v12 = (0xff0080f1u & v15); }
	// 227: v_mul_f32_e32 v17, 0x3a83126f, v17
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v17)); v17 = U(r0); }
	// 228: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 229: v_cvt_pk_u8_f32 v1, v1, 3, 0
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 230: v_exp_f32_e32 v10, v0
	if (ex) { v10 = U(exp2(flush(F(v0)))); }
	// 231: v_mul_f32_e32 v19, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v19 = U(r0); }
	// 232: v_cvt_pkrtz_f16_f32_e32 v17, v17, v11
	if (ex) { v17 = pkrtz(F(v17), F(v11)); }
	// 233: v_lshl_or_b32 v11, v14, 20, v12
	if (ex) { v11 = ((v14 << (0x00000014u & 31u)) | v12); }
	// 234: v_cvt_pkrtz_f16_f32_e64 v15, v18, 0
	if (ex) { v15 = pkrtz(F(v18), F(0x00000000u)); }
	// 235: v_mul_f32_e32 v6, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v6 = U(r0); }
	// 236: v_and_b32_e32 v16, 0xf0ffffff, v16
	if (ex) { v16 = (0xf0ffffffu & v16); }
	// 237: v_cvt_pk_u8_f32 v12, v19, 3, v11
	if (ex) { v12 = cvt_pk_u8(F(v19), 0x00000003u, v11); }
	// 238: v_log_f32_sdwa v11, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v3))))); }
	// 239: v_log_f32_sdwa v3, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v8))))); }
	// 240: v_mul_f32_e32 v8, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v8 = U(r0); }
	// 241: v_mul_f32_e32 v11, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v11 = U(r0); }
	// 242: v_cvt_pk_u8_f32 v3, v5, 3, v4
	if (ex) { v3 = cvt_pk_u8(F(v5), 0x00000003u, v4); }
	// 243: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 244: v_exp_f32_e32 v4, v11
	if (ex) { v4 = U(exp2(flush(F(v11)))); }
	// 245: v_mul_f32_e32 v5, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v5 = U(r0); }
	// 246: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 247: v_cvt_pk_u8_f32 v1, v5, 2, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000002u, v1); }
	// 248: v_cvt_pk_u8_f32 v1, v4, 1, v1
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000001u, v1); }
	// 249: v_cvt_pk_u8_f32 v1, v6, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v6), 0x00000000u, v1); }
	ex = m36; // 250: s_mov_b64 exec, s[36:37]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 251: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 252: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v12, 0u, 0u, 0u); // 253: exp mrt2 v12, off, off, off
	if (ex) mrt3 = uvec4(v16, 0u, 0u, 0u); // 254: exp mrt3 v16, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 255: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v17, v15, 0u, 0u); // 256: exp mrt5 v17, v17, v15, v15 done compr
}
