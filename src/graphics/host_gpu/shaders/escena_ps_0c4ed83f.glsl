// GENERADO por tools/rn/escena/gen.py desde 0c4ed83f78366139 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m2 = ex; // 8: s_mov_b64 s[2:3], exec
	ex = esc_exec_vivo(); // 9: s_wqm_b64 exec, exec
	if (ex) v6 = imov(1, 1, 2); // 10: v_interp_mov_f32_e32 v6, p0, attr1.y
	if (ex) v4 = imov(1, 1, 0); // 11: v_interp_mov_f32_e32 v4, p10, attr1.y
	if (ex) v5 = imov(1, 1, 1); // 12: v_interp_mov_f32_e32 v5, p20, attr1.y
	if (ex) v10 = imov(1, 3, 2); // 13: v_interp_mov_f32_e32 v10, p0, attr1.w
	if (ex) v16 = imov(1, 2, 0); // 14: v_interp_mov_f32_e32 v16, p10, attr1.z
	if (ex) v12 = imov(1, 3, 1); // 15: v_interp_mov_f32_e32 v12, p20, attr1.w
	// 16: v_fma_mix_f32 v7, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v7 = U(r0); }
	// 17: v_fma_mix_f32 v8, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v8 = U(r0); }
	// 18: v_fma_mix_f32 v4, 1.0, v5, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v6))); v4 = U(r0); }
	// 19: v_fma_mix_f32 v5, 1.0, v5, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v6 >> 16u)))); v5 = U(r0); }
	if (ex) v11 = imov(1, 2, 2); // 20: v_interp_mov_f32_e32 v11, p0, attr1.z
	// 21: v_fma_mix_f32 v7, v0, v7, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v6)); v7 = U(r0); }
	// 22: v_fma_mix_f32 v8, v0, v8, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v6 >> 16u))); v8 = U(r0); }
	if (ex) v6 = imov(1, 3, 0); // 23: v_interp_mov_f32_e32 v6, p10, attr1.w
	if (ex) v15 = imov(3, 0, 0); // 24: v_interp_mov_f32_e32 v15, p10, attr3.x
	if (ex) v13 = imov(1, 2, 1); // 25: v_interp_mov_f32_e32 v13, p20, attr1.z
	// 26: v_mac_f32_e32 v7, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 27: v_mac_f32_e32 v8, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 28: v_fma_mix_f32 v17, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v17 = U(r0); }
	if (ex) v19 = imov(3, 0, 1); // 29: v_interp_mov_f32_e32 v19, p20, attr3.x
	// 30: v_fma_mix_f32 v9, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v9 = U(r0); }
	// 31: v_fma_mix_f32 v18, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v18 = U(r0); }
	// 33: image_sample v[4:6], v[7:8], s[4:11], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 34: v_fma_mix_f32 v22, v0, v17, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v10 >> 16u))); v22 = U(r0); }
	// 35: v_fma_mix_f32 v17, 1.0, v16, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v11 >> 16u)))); v17 = U(r0); }
	// 36: v_fma_mix_f32 v12, 1.0, v12, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v10 >> 16u)))); v12 = U(r0); }
	// 37: v_fma_mix_f32 v14, 1.0, v13, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v11 >> 16u)))); v14 = U(r0); }
	if (ex) v21 = imov(2, 0, 2); // 38: v_interp_mov_f32_e32 v21, p0, attr2.x
	// 39: v_fma_mix_f32 v23, v0, v18, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v10)); v23 = U(r0); }
	// 40: v_fma_mix_f32 v10, 1.0, v16, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v11))); v10 = U(r0); }
	if (ex) v16 = imov(3, 0, 2); // 41: v_interp_mov_f32_e32 v16, p0, attr3.x
	// 42: v_fma_mix_f32 v18, v0, v17, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v11 >> 16u))); v18 = U(r0); }
	// 43: v_mac_f32_e32 v22, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 44: v_mac_f32_e32 v23, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 45: v_fma_mix_f32 v17, v0, v10, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v11)); v17 = U(r0); }
	// 46: v_fma_mix_f32 v20, 1.0, v15, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v16))); v20 = U(r0); }
	// 47: v_fma_mix_f32 v11, 1.0, v13, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v11))); v11 = U(r0); }
	// 48: v_mad_f32 v10, v1, v14, v18
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v18); v10 = U(r1); }
	// 49: v_fma_mix_f32 v13, 1.0, v15, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v16 >> 16u)))); v13 = U(r0); }
	// 50: v_fma_mix_f32 v15, 1.0, v19, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v16 >> 16u)))); v15 = U(r0); }
	// 51: v_fma_mix_f32 v9, v0, v20, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v16)); v9 = U(r0); }
	// 52: v_fma_mix_f32 v20, 1.0, v19, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v16))); v20 = U(r0); }
	// 53: v_mad_f32 v11, v1, v11, v17
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v17); v11 = U(r1); }
	// 54: v_mul_f32_e32 v12, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v12 = U(r0); }
	// 55: v_cvt_f32_i32_e32 v14, v21
	if (ex) { v14 = U(float(int(v21))); }
	// 56: v_fma_mix_f32 v21, v0, v13, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v16 >> 16u))); v21 = U(r0); }
	// 57: v_mac_f32_e32 v9, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 59: v_mad_f32 v13, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v13 = U(r1); }
	// 60: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	m18 = ex; // 61: s_mov_b64 s[18:19], exec
	// 62: v_mac_f32_e32 v21, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 63: v_mul_f32_e32 v18, v11, v9
	if (ex) { float r0 = esc_fmul(F(v11), F(v9)); v18 = U(r0); }
	// 64: v_mul_f32_e32 v15, v10, v21
	if (ex) { float r0 = esc_fmul(F(v10), F(v21)); v15 = U(r0); }
	// 65: v_mac_f32_e64 v18, -v10, v22
	if (ex) { precise float r0 = (-F(v10)) * F(v22); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 66: v_mac_f32_e64 v12, -v11, v21
	if (ex) { precise float r0 = (-F(v11)) * F(v21); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 67: v_mac_f32_e64 v15, -v23, v9
	if (ex) { precise float r0 = (-F(v23)) * F(v9); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 68: v_mul_f32_e32 v16, v14, v12
	if (ex) { float r0 = esc_fmul(F(v14), F(v12)); v16 = U(r0); }
	// 69: v_mul_f32_e32 v17, v14, v15
	if (ex) { float r0 = esc_fmul(F(v14), F(v15)); v17 = U(r0); }
	// 70: v_mul_f32_e32 v14, v14, v18
	if (ex) { float r0 = esc_fmul(F(v14), F(v18)); v14 = U(r0); }
	// 71: v_mul_f32_e32 v18, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v18 = U(r0); }
	// 72: v_mac_f32_e32 v18, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 73: v_sub_f32_e32 v19, 1.0, v18
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v18)); v19 = U(r0); }
	// 74: v_max_f32_e32 v19, 0, v19
	if (ex) { v19 = U(fmax_e(F(0x00000000u), F(v19))); }
	// 75: v_add_f32_e32 v18, v18, v19
	if (ex) { float r0 = esc_fadd(F(v18), F(v19)); v18 = U(r0); }
	// 76: v_sqrt_f32_e32 v19, v19
	if (ex) { v19 = U(sqrt(flush(F(v19)))); }
	// 77: v_rsq_f32_e32 v20, v18
	if (ex) { v20 = U(inversesqrt(flush(F(v18)))); }
	// 78: v_mul_f32_e32 v18, v20, v13
	if (ex) { float r0 = esc_fmul(F(v20), F(v13)); v18 = U(r0); }
	// 79: v_mul_f32_e32 v13, v20, v5
	if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v13 = U(r0); }
	// 80: v_mul_f32_e32 v5, v20, v19
	if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v5 = U(r0); }
	// 81: v_mul_f32_e32 v12, v22, v18
	if (ex) { float r0 = esc_fmul(F(v22), F(v18)); v12 = U(r0); }
	// 82: v_mul_f32_e32 v15, v9, v18
	if (ex) { float r0 = esc_fmul(F(v9), F(v18)); v15 = U(r0); }
	// 83: v_mul_f32_e32 v9, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v9 = U(r0); }
	// 84: v_mac_f32_e32 v12, v13, v17
	if (ex) { precise float r0 = F(v13) * F(v17); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 85: v_mac_f32_e32 v15, v13, v16
	if (ex) { precise float r0 = F(v13) * F(v16); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 86: v_mac_f32_e32 v9, v13, v14
	if (ex) { precise float r0 = F(v13) * F(v14); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 87: v_mac_f32_e32 v12, v5, v11
	if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 88: v_mad_f32 v13, v10, v5, v15
	if (ex) { precise float r0 = F(v10) * F(v5); precise float r1 = r0 + F(v15); v13 = U(r1); }
	// 89: v_mac_f32_e32 v9, v5, v23
	if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 90: v_mul_f32_e32 v5, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v5 = U(r0); }
	// 91: v_mac_f32_e32 v5, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 92: v_mac_f32_e32 v5, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 93: v_rsq_f32_e32 v15, v5
	if (ex) { v15 = U(inversesqrt(flush(F(v5)))); }
	// 94: v_mul_f32_e32 v14, v15, v12
	if (ex) { float r0 = esc_fmul(F(v15), F(v12)); v14 = U(r0); }
	// 95: v_mul_f32_e32 v12, v15, v9
	if (ex) { float r0 = esc_fmul(F(v15), F(v9)); v12 = U(r0); }
	// 96: v_mul_f32_e32 v5, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v5 = U(r0); }
	// 97: v_mad_f32 v4, |v15|, |v13|, |v14|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v13)); precise float r1 = r0 + abs(F(v14)); v4 = U(r1); }
	// 98: v_mac_f32_e64 v4, |v9|, |v15|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v15)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 99: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 100: v_mul_f32_e32 v12, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v12 = U(r0); }
	// 101: v_mul_f32_e32 v13, v4, v14
	if (ex) { float r0 = esc_fmul(F(v4), F(v14)); v13 = U(r0); }
	// 102: v_mul_f32_e32 v5, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
	// 103: v_mov_b32_e32 v4, v13
	if (ex) { v4 = v13; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 104: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 106: v_cmp_le_f32_e32 vcc, 0, v13
	// 107: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 108: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 109: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 110: v_cmp_le_f32_e32 vcc, 0, v5
	// 111: v_cndmask_b32_sdwa v5, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v12))) : v12); }
	ex = m18; // 112: s_mov_b64 exec, s[18:19]
	// 113: v_add_f32_sdwa v12, |v11|, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v11)), abs(F(v10))); v12 = U(r0); }
	// 114: v_add_f32_sdwa v12, v12, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v23))); v12 = U(r0); }
	// 115: v_rcp_f32_e32 v13, v12
	if (ex) { v13 = U((1.0 / flush(F(v12)))); }
	// 116: v_mul_f32_e32 v9, v13, v23
	if (ex) { float r0 = esc_fmul(F(v13), F(v23)); v9 = U(r0); }
	// 117: v_mul_f32_e32 v12, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v12 = U(r0); }
	// 118: v_mul_f32_e32 v11, v13, v10
	if (ex) { float r0 = esc_fmul(F(v13), F(v10)); v11 = U(r0); }
	// 119: v_mov_b32_e32 v10, v12
	if (ex) { v10 = v12; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 120: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 122: v_cmp_le_f32_e32 vcc, 0, v12
	// 123: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 124: v_add_f32_sdwa v12, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v12 = U(r0); }
	// 125: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 126: v_cmp_le_f32_e32 vcc, 0, v11
	// 127: v_cndmask_b32_sdwa v11, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v12))) : v12); }
	ex = m18; // 128: s_mov_b64 exec, s[18:19]
	// 130: v_interp_p1_f32_e32 v12, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 132: image_sample v[7:9], v[7:8], s[4:11], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v13 = imov(3, 1, 2); // 133: v_interp_mov_f32_e32 v13, p0, attr3.y
	if (ex) v16 = imov(3, 1, 0); // 134: v_interp_mov_f32_e32 v16, p10, attr3.y
	// 135: v_fma_f32 v15, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	if (ex) v12 = iattr(0, 2); // 136: v_interp_p2_f32_e32 v12, v1, attr0.z
	if (ex) v14 = imov(3, 1, 1); // 137: v_interp_mov_f32_e32 v14, p20, attr3.y
	// 138: v_fma_f32 v5, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 139: v_fma_mix_f32 v16, 1.0, v16, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v13))); v16 = U(r0); }
	// 140: v_mad_f32 v15, 0x457ff000, v15, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 141: s_load_dword vcc_lo, s[16:17], 0x40
	s106 = ubo(0);
	// 142: v_fma_mix_f32 v14, 1.0, v14, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v13))); v14 = U(r0); }
	// 143: v_mad_f32 v5, 0x457ff000, v5, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 144: v_fma_mix_f32 v17, v0, v16, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v13)); v17 = U(r0); }
	// 145: v_fma_f32 v16, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 146: v_rcp_f32_e32 v11, v12
	if (ex) { v11 = U((1.0 / flush(F(v12)))); }
	// 147: v_cvt_u32_f32_e32 v12, v15
	if (ex) { v12 = cvt_u32(F(v15)); }
	// 148: v_cvt_u32_f32_e32 v5, v5
	if (ex) { v5 = cvt_u32(F(v5)); }
	// 149: v_mac_f32_e64 v17, v14, v1 clamp
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	// 150: v_interp_p1_f32_e32 v13, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 151: v_fma_f32 v10, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 152: v_max_f32_sdwa v4, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v4 = U(cl); }
	// 153: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 154: v_mad_f32 v14, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 155: v_mad_f32 v0, 0x437f0000, v16, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	if (ex) v13 = iattr(0, 0); // 156: v_interp_p2_f32_e32 v13, v1, attr0.x
	// 158: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	if (ex) v6 = iattr(0, 1); // 159: v_interp_p2_f32_e32 v6, v1, attr0.y
	// 160: v_and_b32_e32 v1, 0xfff, v12
	if (ex) { v1 = (0x00000fffu & v12); }
	// 161: v_cvt_u32_f32_e32 v12, v14
	if (ex) { v12 = cvt_u32(F(v14)); }
	// 162: v_log_f32_sdwa v14, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v8))))); }
	// 163: v_cvt_u32_f32_sdwa v0, v0 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v0 = (v0 & 0xff00ffffu) | ((cvt_u32(F(v0)) & 0xffu) << 16u); }
	// 164: v_mul_f32_e32 v6, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v6 = U(r0); }
	// 165: v_lshlrev_b32_e32 v1, 12, v1
	if (ex) { v1 = (v1 << (0x0000000cu & 31u)); }
	// 166: v_mul_f32_e32 v13, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v13 = U(r0); }
	// 167: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 168: v_lshl_or_b32 v15, v12, 4, 0x8001
	if (ex) { v15 = ((v12 << (0x00000004u & 31u)) | 0x00008001u); }
	// 169: v_mul_f32_e32 v12, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v12 = U(r0); }
	// 170: v_and_or_b32 v5, 0xfff, v5, v1
	if (ex) { v5 = ((0x00000fffu & v5) | v1); }
	// 171: v_mad_f32 v11, -0.5, v6, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 173: v_max_f32_sdwa v6, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v6 = U(cl); }
	// 174: v_mad_f32 v13, 0.5, v13, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	s0 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 176: s_bfm_b32 s0, 4, 20
	// 178: s_load_dwordx2 vcc, vcc, 0x2a8
	s106 = ubo(1);
	s107 = ubo(2);
	// 179: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 181: v_mad_f32 v11, v3, vcc_hi, -v11
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v11)); v11 = U(r1); }
	// 182: v_mad_f32 v13, vcc_lo, v2, -v13
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v13)); v13 = U(r1); }
	// 183: v_lshlrev_b32_sdwa v3, 8, v0 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v0 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 184: v_exp_f32_e32 v0, v12
	if (ex) { v0 = U(exp2(flush(F(v12)))); }
	// 185: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 186: v_and_or_b32 v15, 0xff0080f1, v15, s0
	if (ex) { v15 = ((0xff0080f1u & v15) | s0); }
	// 187: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 188: v_cvt_pkrtz_f16_f32_e32 v1, v13, v11
	if (ex) { v1 = pkrtz(F(v13), F(v11)); }
	// 189: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 190: v_and_or_b32 v2, 0xff, v10, v3
	if (ex) { v2 = ((0x000000ffu & v10) | v3); }
	// 191: v_cvt_pk_u8_f32 v10, v6, 3, v5
	if (ex) { v10 = cvt_pk_u8(F(v6), 0x00000003u, v5); }
	// 192: v_mul_f32_e32 v6, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v6 = U(r0); }
	// 193: v_log_f32_sdwa v5, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v7))))); }
	// 194: v_cvt_pk_u8_f32 v3, v4, 3, v15
	if (ex) { v3 = cvt_pk_u8(F(v4), 0x00000003u, v15); }
	// 195: v_exp_f32_e32 v6, v6
	if (ex) { v6 = U(exp2(flush(F(v6)))); }
	// 196: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 197: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 198: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 199: v_cvt_pk_u8_f32 v6, v6, 2, 0xff000000
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000002u, 0xff000000u); }
	// 200: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 201: v_cvt_pk_u8_f32 v0, v0, 1, v6
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000001u, v6); }
	// 202: v_cvt_pk_u8_f32 v0, v5, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v5), 0x00000000u, v0); }
	ex = m2; // 203: s_mov_b64 exec, s[2:3]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 204: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v10, 0u, 0u, 0u); // 205: exp mrt1 v10, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 206: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 207: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v1, 0u, 0u, 0u); // 208: exp mrt4 v1, v1, off, off done compr
}
