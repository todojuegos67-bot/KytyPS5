// GENERADO por tools/rn/escena/gen.py desde ec30e150854ffa60 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m66 = ex; // 8: s_mov_b64 s[66:67], exec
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
	// 33: image_sample v[4:6], v[7:8], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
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
	m2 = ex; // 61: s_mov_b64 s[2:3], exec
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
	// 94: v_mul_f32_e32 v12, v15, v12
	if (ex) { float r0 = esc_fmul(F(v15), F(v12)); v12 = U(r0); }
	// 95: v_mul_f32_e32 v14, v15, v9
	if (ex) { float r0 = esc_fmul(F(v15), F(v9)); v14 = U(r0); }
	// 96: v_mul_f32_e32 v5, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v5 = U(r0); }
	// 97: v_mad_f32 v4, |v15|, |v13|, |v12|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v13)); precise float r1 = r0 + abs(F(v12)); v4 = U(r1); }
	// 98: v_mac_f32_e64 v4, |v9|, |v15|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v15)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 99: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 100: v_mul_f32_e32 v13, v4, v14
	if (ex) { float r0 = esc_fmul(F(v4), F(v14)); v13 = U(r0); }
	// 101: v_mul_f32_e32 v12, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v12 = U(r0); }
	// 102: v_mul_f32_e32 v4, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v4 = U(r0); }
	// 103: v_mov_b32_e32 v5, v12
	if (ex) { v5 = v12; }
	ex = ex && !(F(v13) >= F(0x00000000u)); // 104: v_cmpx_nge_f32_sdwa v13, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 106: v_cmp_le_f32_e32 vcc, 0, v12
	// 107: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 108: v_add_f32_sdwa v12, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v12 = U(r0); }
	// 109: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 110: v_cmp_le_f32_e32 vcc, 0, v4
	// 111: v_cndmask_b32_sdwa v4, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v12))) : v12); }
	ex = m2; // 112: s_mov_b64 exec, s[2:3]
	// 113: v_add_f32_sdwa v12, |v11|, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v11)), abs(F(v10))); v12 = U(r0); }
	// 114: v_add_f32_sdwa v12, v12, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v23))); v12 = U(r0); }
	// 115: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	// 116: v_mul_f32_e32 v9, v12, v23
	if (ex) { float r0 = esc_fmul(F(v12), F(v23)); v9 = U(r0); }
	// 117: v_mul_f32_e32 v11, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v11 = U(r0); }
	// 118: v_mul_f32_e32 v12, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v12 = U(r0); }
	// 119: v_mov_b32_e32 v10, v11
	if (ex) { v10 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 120: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 122: v_cmp_le_f32_e32 vcc, 0, v11
	// 123: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 124: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 125: v_cmp_le_f32_e32 vcc, 0, v12
	// 126: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 127: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	ex = m2; // 128: s_mov_b64 exec, s[2:3]
	// 130: v_fma_f32 v12, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 131: v_fma_f32 v11, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	if (ex) v5 = imov(3, 1, 2); // 132: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 133: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 135: v_mad_f32 v12, 0x437f0000, v12, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 136: v_mad_f32 v11, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 137: s_load_dwordx4 s[56:59], s[64:65], 0x50
	s56 = ubo(0);
	s57 = ubo(1);
	s58 = ubo(2);
	s59 = ubo(3);
	// 140: v_cvt_u32_f32_sdwa v5, v12 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v5 = (v5 & 0xff00ffffu) | ((cvt_u32(F(v12)) & 0xffu) << 16u); }
	// 142: s_load_dword vcc_hi, s[68:69], 0x300
	s107 = ubo(4);
	// 144: s_load_dwordx2 s[70:71], s[68:69], 0x2a8
	s70 = ubo(5);
	s71 = ubo(6);
	// 145: s_load_dwordx2 s[72:73], s[64:65], 0x6c
	s72 = ubo(7);
	s73 = ubo(8);
	// 146: v_lshlrev_b32_sdwa v12, 8, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v12 = (((v5 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 148: v_mad_f32 v16, vcc_hi, s72, v7
	if (ex) { precise float r0 = F(s107) * F(s72); precise float r1 = r0 + F(v7); v16 = U(r1); }
	// 149: s_load_dwordx2 s[74:75], s[64:65], 0x60
	s74 = ubo(9);
	s75 = ubo(10);
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 150: s_bfm_b32 vcc_lo, 4, 20
	// 151: v_mov_b32_e32 v20, 0.5
	if (ex) { v20 = 0x3f000000u; }
	// 153: v_fma_f32 v9, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 154: v_fma_f32 v10, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	if (ex) v4 = imov(3, 1, 0); // 155: v_interp_mov_f32_e32 v4, p10, attr3.y
	// 156: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 157: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 158: v_fma_mix_f32 v13, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v13 = U(r0); }
	// 159: v_cvt_u32_f32_e32 v4, v11
	if (ex) { v4 = cvt_u32(F(v11)); }
	// 160: v_mul_f32_e32 v11, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v11 = U(r0); }
	// 161: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 162: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 163: v_fma_mix_f32 v15, v0, v13, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v5)); v15 = U(r0); }
	// 164: v_cvt_u32_f32_e32 v13, v10
	if (ex) { v13 = cvt_u32(F(v10)); }
	if (ex) v10 = imov(3, 1, 1); // 165: v_interp_mov_f32_e32 v10, p20, attr3.y
	if (ex) v6 = iattr(0, 1); // 166: v_interp_p2_f32_e32 v6, v1, attr0.y
	// 167: v_and_or_b32 v9, 0xff, v9, v12
	if (ex) { v9 = ((0x000000ffu & v9) | v12); }
	// 168: v_and_b32_e32 v13, 0xfff, v13
	if (ex) { v13 = (0x00000fffu & v13); }
	// 169: v_fma_mix_f32 v14, 1.0, v10, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v5))); v14 = U(r0); }
	// 170: v_lshlrev_b32_e32 v5, 12, v13
	if (ex) { v5 = (v13 << (0x0000000cu & 31u)); }
	// 171: v_interp_p1_f32_e32 v13, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 172: v_mac_f32_e64 v15, v14, v1 clamp
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v15); float cl = clamp(r1, 0.0, 1.0); v15 = U(cl); }
	// 173: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 174: v_mul_f32_e32 v14, s58, v7
	if (ex) { float r0 = esc_fmul(F(s58), F(v7)); v14 = U(r0); }
	if (ex) v13 = iattr(0, 2); // 175: v_interp_p2_f32_e32 v13, v1, attr0.z
	// 176: v_mad_f32 v12, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	if (ex) v0 = iattr(0, 0); // 177: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 178: v_cvt_u32_f32_e32 v1, v12
	if (ex) { v1 = cvt_u32(F(v12)); }
	// 179: v_and_or_b32 v12, 0xfff, v4, v5
	if (ex) { v12 = ((0x00000fffu & v4) | v5); }
	// 180: v_rcp_f32_e32 v4, v13
	if (ex) { v4 = U((1.0 / flush(F(v13)))); }
	// 181: image_sample v13, v[7:8], s[12:19], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v13 = U(r[0]); } }
	// 182: v_lshl_or_b32 v1, v1, 4, 0x8001
	if (ex) { v1 = ((v1 << (0x00000004u & 31u)) | 0x00008001u); }
	// 183: v_mul_f32_e32 v0, v4, v0
	if (ex) { float r0 = esc_fmul(F(v4), F(v0)); v0 = U(r0); }
	// 184: v_mul_f32_e32 v15, v4, v6
	if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v15 = U(r0); }
	// 185: image_sample v[4:6], v[7:8], s[4:11], s[52:55] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 186: v_and_or_b32 v18, 0xff0080f1, v1, vcc_lo
	if (ex) { v18 = ((0xff0080f1u & v1) | s106); }
	// 187: s_load_dword vcc_lo, s[64:65], 0x40
	s106 = ubo(11);
	// 188: v_mad_f32 v17, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 189: image_sample v[0:1], v[7:8], s[20:27], s[0:3] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); } }
	// 190: v_mad_f32 v19, -0.5, v15, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 192: v_mul_f32_sdwa v15, vcc_lo, s74 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s74)); v15 = U(r0); }
	// 193: s_load_dword vcc_lo, s[64:65], 0x80
	s106 = ubo(12);
	// 194: v_mad_f32 v17, s70, v2, -v17
	if (ex) { precise float r0 = F(s70) * F(v2); precise float r1 = r0 + (-F(v17)); v17 = U(r1); }
	// 195: v_mad_f32 v2, vcc_hi, s56, v14
	if (ex) { precise float r0 = F(s107) * F(s56); precise float r1 = r0 + F(v14); v2 = U(r1); }
	// 196: v_mad_f32 v14, vcc_hi, s73, v8
	if (ex) { precise float r0 = F(s107) * F(s73); precise float r1 = r0 + F(v8); v14 = U(r1); }
	// 197: v_mad_f32 v19, v3, s71, -v19
	if (ex) { precise float r0 = F(v3) * F(s71); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 198: v_mul_f32_e32 v3, s59, v8
	if (ex) { float r0 = esc_fmul(F(s59), F(v8)); v3 = U(r0); }
	// 199: v_cvt_pk_u8_f32 v11, v11, 3, v18
	if (ex) { v11 = cvt_pk_u8(F(v11), 0x00000003u, v18); }
	// 200: v_cvt_pkrtz_f16_f32_e32 v8, v17, v19
	if (ex) { v8 = pkrtz(F(v17), F(v19)); }
	// 201: v_mad_f32 v3, vcc_hi, s57, v3
	if (ex) { precise float r0 = F(s107) * F(s57); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 202: s_load_dword vcc_hi, s[68:69], 0x970
	s107 = ubo(13);
	// 204: v_mul_f32_sdwa v7, vcc_hi, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(s106)); v7 = U(r0); }
	// 205: image_sample v[2:3], v[2:3], s[36:43], s[0:3] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v2), F(v3))); if (ex) { v2 = U(r[0]); v3 = U(r[1]); } }
	// 207: v_log_f32_sdwa v6, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v6))))); }
	// 208: v_log_f32_sdwa v17, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v4))))); }
	// 209: v_log_f32_sdwa v4, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v5))))); }
	// 211: v_max_f32_sdwa v0, 0, v0 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v0)), 0.0, 1.0); v0 = U(cl); }
	// 212: v_mul_f32_e32 v5, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v5 = U(r0); }
	// 213: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 214: v_mul_f32_e32 v4, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v4 = U(r0); }
	// 215: v_mul_f32_e32 v6, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v6 = U(r0); }
	// 216: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 217: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 218: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 219: v_exp_f32_e32 v18, v6
	if (ex) { v18 = U(exp2(flush(F(v6)))); }
	// 220: v_cvt_pk_u8_f32 v6, v1, 3, 0
	if (ex) { v6 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 221: v_mul_f32_e32 v17, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v17 = U(r0); }
	// 222: v_mul_f32_e32 v5, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v5 = U(r0); }
	// 223: v_mul_f32_e32 v13, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v13 = U(r0); }
	// 224: v_mul_f32_e32 v1, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v1 = U(r0); }
	// 225: v_cvt_pk_u8_f32 v4, v0, 3, v12
	if (ex) { v4 = cvt_pk_u8(F(v0), 0x00000003u, v12); }
	// 226: v_cvt_pk_u8_f32 v0, v17, 2, v6
	if (ex) { v0 = cvt_pk_u8(F(v17), 0x00000002u, v6); }
	// 228: v_mac_f32_e32 v16, s75, v2
	if (ex) { precise float r0 = F(s75) * F(v2); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 229: v_mac_f32_e32 v14, s75, v3
	if (ex) { precise float r0 = F(s75) * F(v3); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 230: v_cvt_pk_u8_f32 v0, v13, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v13), 0x00000001u, v0); }
	// 231: v_cvt_pk_u8_f32 v3, v1, 0, v0
	if (ex) { v3 = cvt_pk_u8(F(v1), 0x00000000u, v0); }
	// 232: image_sample v0, [v16, v14], s[28:35], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v14))); if (ex) { v0 = U(r[0]); } }
	// 234: v_mul_f32_e32 v19, v5, v0
	if (ex) { float r0 = esc_fmul(F(v5), F(v0)); v19 = U(r0); }
	// 235: image_sample v[0:2], v[19:20], s[44:51], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 237: v_mul_f32_e32 v0, v7, v0
	if (ex) { float r0 = esc_fmul(F(v7), F(v0)); v0 = U(r0); }
	// 238: v_mul_f32_e32 v1, v7, v1
	if (ex) { float r0 = esc_fmul(F(v7), F(v1)); v1 = U(r0); }
	// 239: v_mul_f32_e32 v2, v7, v2
	if (ex) { float r0 = esc_fmul(F(v7), F(v2)); v2 = U(r0); }
	// 240: v_mul_f32_e32 v0, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v0 = U(r0); }
	// 241: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 242: v_mul_f32_e32 v2, 0x3a83126f, v2
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v2)); v2 = U(r0); }
	// 243: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 244: v_cvt_pkrtz_f16_f32_e64 v1, v2, 0
	if (ex) { v1 = pkrtz(F(v2), F(0x00000000u)); }
	ex = m66; // 245: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 246: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 247: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v11, 0u, 0u, 0u); // 248: exp mrt2 v11, off, off, off
	if (ex) mrt3 = uvec4(v9, 0u, 0u, 0u); // 249: exp mrt3 v9, off, off, off
	if (ex) mrt4 = uvec4(v8, 0u, 0u, 0u); // 250: exp mrt4 v8, v8, off, off compr
	if (ex) mrt5 = uvec4(v0, v1, 0u, 0u); // 251: exp mrt5 v0, v0, v1, v1 done compr
}
