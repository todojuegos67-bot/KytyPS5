// GENERADO por tools/rn/escena/gen.py desde 6149f4b7d4592cfe (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m36 = ex; // 8: s_mov_b64 s[36:37], exec
	ex = esc_exec_vivo(); // 9: s_wqm_b64 exec, exec
	if (ex) v4 = imov(1, 1, 2); // 10: v_interp_mov_f32_e32 v4, p0, attr1.y
	if (ex) v5 = imov(1, 1, 0); // 11: v_interp_mov_f32_e32 v5, p10, attr1.y
	if (ex) v6 = imov(1, 1, 1); // 12: v_interp_mov_f32_e32 v6, p20, attr1.y
	if (ex) v14 = imov(1, 3, 2); // 13: v_interp_mov_f32_e32 v14, p0, attr1.w
	if (ex) v11 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v11, p0, attr1.z
	if (ex) v9 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v9, p10, attr1.z
	// 16: v_fma_mix_f32 v7, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v7 = U(r0); }
	// 17: v_fma_mix_f32 v8, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v8 = U(r0); }
	// 18: v_fma_mix_f32 v5, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v5 = U(r0); }
	// 19: v_fma_mix_f32 v6, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v6 = U(r0); }
	if (ex) v12 = imov(1, 3, 1); // 20: v_interp_mov_f32_e32 v12, p20, attr1.w
	// 21: v_fma_mix_f32 v7, v0, v7, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v4)); v7 = U(r0); }
	// 22: v_fma_mix_f32 v8, v0, v8, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v4 >> 16u))); v8 = U(r0); }
	if (ex) v4 = imov(1, 3, 0); // 23: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v15 = imov(3, 0, 0); // 24: v_interp_mov_f32_e32 v15, p10, attr3.x
	if (ex) v13 = imov(1, 2, 1); // 25: v_interp_mov_f32_e32 v13, p20, attr1.z
	// 26: v_mac_f32_e32 v7, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 27: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 28: v_fma_mix_f32 v18, 1.0, v4, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v14 >> 16u)))); v18 = U(r0); }
	// 29: v_fma_mix_f32 v17, 1.0, v4, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v14))); v17 = U(r0); }
	if (ex) v19 = imov(3, 0, 1); // 30: v_interp_mov_f32_e32 v19, p20, attr3.x
	// 31: v_fma_mix_f32 v10, 1.0, v13, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v11 >> 16u)))); v10 = U(r0); }
	// 33: image_sample v[4:6], v[7:8], s[4:11], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 34: v_fma_mix_f32 v13, 1.0, v13, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v11))); v13 = U(r0); }
	// 35: v_fma_mix_f32 v21, v0, v18, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v14 >> 16u))); v21 = U(r0); }
	// 36: v_fma_mix_f32 v18, 1.0, v9, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v11 >> 16u)))); v18 = U(r0); }
	// 37: v_fma_mix_f32 v16, 1.0, v12, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v14))); v16 = U(r0); }
	// 38: v_fma_mix_f32 v12, 1.0, v12, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v14 >> 16u)))); v12 = U(r0); }
	if (ex) v20 = imov(2, 0, 2); // 39: v_interp_mov_f32_e32 v20, p0, attr2.x
	// 40: v_fma_mix_f32 v22, v0, v17, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v14)); v22 = U(r0); }
	if (ex) v14 = imov(3, 0, 2); // 41: v_interp_mov_f32_e32 v14, p0, attr3.x
	// 42: v_fma_mix_f32 v17, 1.0, v9, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v11))); v17 = U(r0); }
	// 43: v_fma_mix_f32 v9, v0, v18, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v11 >> 16u))); v9 = U(r0); }
	// 44: v_mac_f32_e32 v21, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 45: v_mac_f32_e32 v22, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 46: v_fma_mix_f32 v18, 1.0, v15, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v14))); v18 = U(r0); }
	// 47: v_fma_mix_f32 v11, v0, v17, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v11)); v11 = U(r0); }
	// 48: v_mac_f32_e32 v9, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 49: v_fma_mix_f32 v16, 1.0, v15, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v14 >> 16u)))); v16 = U(r0); }
	// 50: v_cvt_f32_i32_e32 v15, v20
	if (ex) { v15 = U(float(int(v20))); }
	// 51: v_fma_mix_f32 v12, v0, v18, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v14)); v12 = U(r0); }
	// 52: v_mac_f32_e32 v11, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 53: v_fma_mix_f32 v20, 1.0, v19, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v14 >> 16u)))); v20 = U(r0); }
	// 54: v_fma_mix_f32 v10, v0, v16, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v14 >> 16u))); v10 = U(r0); }
	// 55: v_fma_mix_f32 v14, 1.0, v19, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v14))); v14 = U(r0); }
	// 56: v_mul_f32_e32 v16, v22, v21
	if (ex) { float r0 = esc_fmul(F(v22), F(v21)); v16 = U(r0); }
	m12 = ex; // 57: s_mov_b64 s[12:13], exec
	// 59: v_mad_f32 v13, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v13 = U(r1); }
	// 60: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 61: v_mac_f32_e32 v12, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 62: v_mac_f32_e32 v10, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 63: v_mul_f32_e32 v18, v11, v12
	if (ex) { float r0 = esc_fmul(F(v11), F(v12)); v18 = U(r0); }
	// 64: v_mul_f32_e32 v14, v9, v10
	if (ex) { float r0 = esc_fmul(F(v9), F(v10)); v14 = U(r0); }
	// 65: v_mac_f32_e64 v16, -v11, v10
	if (ex) { precise float r0 = (-F(v11)) * F(v10); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 66: v_mac_f32_e64 v18, -v9, v21
	if (ex) { precise float r0 = (-F(v9)) * F(v21); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 67: v_mad_f32 v17, v12, -v22, v14
	if (ex) { precise float r0 = F(v12) * (-F(v22)); precise float r1 = r0 + F(v14); v17 = U(r1); }
	// 68: v_mul_f32_e32 v14, v15, v16
	if (ex) { float r0 = esc_fmul(F(v15), F(v16)); v14 = U(r0); }
	// 69: v_mul_f32_e32 v23, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v23 = U(r0); }
	// 70: v_mul_f32_e32 v18, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v18 = U(r0); }
	// 71: v_mul_f32_e32 v17, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v17 = U(r0); }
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
	// 81: v_mul_f32_e32 v16, v21, v18
	if (ex) { float r0 = esc_fmul(F(v21), F(v18)); v16 = U(r0); }
	// 82: v_mul_f32_e32 v19, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v19 = U(r0); }
	// 83: v_mul_f32_e32 v4, v10, v18
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); v4 = U(r0); }
	// 84: v_mac_f32_e32 v16, v13, v17
	if (ex) { precise float r0 = F(v13) * F(v17); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 85: v_mac_f32_e32 v19, v13, v14
	if (ex) { precise float r0 = F(v13) * F(v14); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 86: v_mac_f32_e32 v4, v13, v23
	if (ex) { precise float r0 = F(v13) * F(v23); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 87: v_mac_f32_e32 v16, v5, v11
	if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 88: v_mac_f32_e32 v19, v5, v9
	if (ex) { precise float r0 = F(v5) * F(v9); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 89: v_mac_f32_e32 v4, v5, v22
	if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 90: v_mul_f32_e32 v5, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v5 = U(r0); }
	// 91: v_mac_f32_e32 v5, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 92: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 93: v_rsq_f32_e32 v15, v5
	if (ex) { v15 = U(inversesqrt(flush(F(v5)))); }
	// 94: v_mul_f32_e32 v12, v15, v16
	if (ex) { float r0 = esc_fmul(F(v15), F(v16)); v12 = U(r0); }
	// 95: v_mul_f32_e32 v14, v15, v4
	if (ex) { float r0 = esc_fmul(F(v15), F(v4)); v14 = U(r0); }
	// 96: v_mul_f32_e32 v5, v15, v19
	if (ex) { float r0 = esc_fmul(F(v15), F(v19)); v5 = U(r0); }
	// 97: v_mad_f32 v10, |v15|, |v19|, |v12|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v19)); precise float r1 = r0 + abs(F(v12)); v10 = U(r1); }
	// 98: v_mac_f32_e64 v10, |v4|, |v15|
	if (ex) { precise float r0 = abs(F(v4)) * abs(F(v15)); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 99: v_rcp_f32_e32 v4, v10
	if (ex) { v4 = U((1.0 / flush(F(v10)))); }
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
	ex = m12; // 112: s_mov_b64 exec, s[12:13]
	// 113: v_add_f32_sdwa v12, |v11|, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v11)), abs(F(v9))); v12 = U(r0); }
	// 114: v_add_f32_sdwa v12, v12, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v22))); v12 = U(r0); }
	// 115: v_rcp_f32_e32 v13, v12
	if (ex) { v13 = U((1.0 / flush(F(v12)))); }
	// 116: v_mul_f32_e32 v12, v13, v22
	if (ex) { float r0 = esc_fmul(F(v13), F(v22)); v12 = U(r0); }
	// 117: v_mul_f32_e32 v11, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v11 = U(r0); }
	// 118: v_mul_f32_e32 v9, v13, v9
	if (ex) { float r0 = esc_fmul(F(v13), F(v9)); v9 = U(r0); }
	// 119: v_mov_b32_e32 v10, v11
	if (ex) { v10 = v11; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 120: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 122: v_cmp_le_f32_e32 vcc, 0, v11
	// 123: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 124: v_add_f32_sdwa v11, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v11 = U(r0); }
	// 125: v_cndmask_b32_sdwa v10, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 126: v_cmp_le_f32_e32 vcc, 0, v9
	// 127: v_cndmask_b32_sdwa v9, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v11))) : v11); }
	ex = m12; // 128: s_mov_b64 exec, s[12:13]
	// 130: v_fma_f32 v12, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 131: v_fma_f32 v11, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 132: v_fma_f32 v10, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 133: v_interp_p1_f32_e32 v9, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 134: v_fma_f32 v4, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 135: v_mad_f32 v14, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 136: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 137: v_mad_f32 v16, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	if (ex) v9 = iattr(0, 2); // 138: v_interp_p2_f32_e32 v9, v1, attr0.z
	// 139: v_mad_f32 v11, 0x437f0000, v11, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 140: v_cvt_u32_f32_e32 v17, v14
	if (ex) { v17 = cvt_u32(F(v14)); }
	// 141: v_interp_p1_f32_e32 v14, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	if (ex) v5 = iattr(0, 1); // 142: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 143: v_mad_f32 v12, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	if (ex) v4 = imov(3, 1, 1); // 144: v_interp_mov_f32_e32 v4, p20, attr3.y
	if (ex) v14 = iattr(0, 0); // 146: v_interp_p2_f32_e32 v14, v1, attr0.x
	// 148: s_load_dwordx2 s[38:39], s[20:21], 0x40
	s38 = ubo(0);
	s39 = ubo(1);
	// 149: v_cvt_u32_f32_sdwa v4, v16 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v16)) & 0xffu) << 16u); }
	// 150: v_rcp_f32_e32 v16, v9
	if (ex) { v16 = U((1.0 / flush(F(v9)))); }
	// 151: v_and_b32_e32 v9, 0xfff, v17
	if (ex) { v9 = (0x00000fffu & v17); }
	// 152: v_mov_b32_e32 v19, 0.5
	if (ex) { v19 = 0x3f000000u; }
	// 153: v_cvt_u32_f32_e32 v15, v11
	if (ex) { v15 = cvt_u32(F(v11)); }
	if (ex) v11 = imov(3, 1, 2); // 154: v_interp_mov_f32_e32 v11, p0, attr3.y
	// 155: v_lshlrev_b32_sdwa v18, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v18 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 156: v_lshlrev_b32_e32 v17, 12, v9
	if (ex) { v17 = (v9 << (0x0000000cu & 31u)); }
	// 161: s_load_dwordx2 vcc, vcc, 0x2a8
	s106 = ubo(2);
	s107 = ubo(3);
	// 162: v_cvt_u32_f32_e32 v10, v12
	if (ex) { v10 = cvt_u32(F(v12)); }
	// 163: image_sample v12, v[7:8], s[12:19], s[28:31] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v12 = U(r[0]); } }
	// 164: v_and_or_b32 v9, 0xff, v15, v18
	if (ex) { v9 = ((0x000000ffu & v15) | v18); }
	// 165: v_mul_f32_e32 v15, v16, v5
	if (ex) { float r0 = esc_fmul(F(v16), F(v5)); v15 = U(r0); }
	// 166: v_mul_f32_e32 v5, v16, v14
	if (ex) { float r0 = esc_fmul(F(v16), F(v14)); v5 = U(r0); }
	if (ex) v14 = imov(3, 1, 0); // 167: v_interp_mov_f32_e32 v14, p10, attr3.y
	// 168: v_and_or_b32 v10, 0xfff, v10, v17
	if (ex) { v10 = ((0x00000fffu & v10) | v17); }
	// 169: v_mad_f32 v15, -0.5, v15, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 170: v_mad_f32 v16, 0.5, v5, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 171: v_fma_mix_f32 v17, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v17 = U(r0); }
	// 172: v_fma_mix_f32 v14, 1.0, v4, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v11))); v14 = U(r0); }
	// 174: v_mad_f32 v15, v3, vcc_hi, -v15
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v15)); v15 = U(r1); }
	// 175: image_sample v[3:5], v[7:8], s[4:11], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 176: v_fma_mix_f32 v17, v0, v17, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v11)); v17 = U(r0); }
	// 177: v_mad_f32 v16, vcc_lo, v2, -v16
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 178: v_max_f32_sdwa v2, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v2 = U(cl); }
	// 179: image_sample v[6:8], v[7:8], s[40:47], s[32:35] dmask:0xb dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[3]); } }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 180: s_bfm_b32 vcc_lo, 4, 20
	// 181: v_mac_f32_e64 v17, v14, v1 clamp
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	// 182: v_cvt_pkrtz_f16_f32_e32 v11, v16, v15
	if (ex) { v11 = pkrtz(F(v16), F(v15)); }
	// 183: v_mul_f32_e32 v16, 0x437f0000, v2
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v2)); v16 = U(r0); }
	// 184: v_mad_f32 v1, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 186: v_mul_f32_e32 v18, s38, v12
	if (ex) { float r0 = esc_fmul(F(s38), F(v12)); v18 = U(r0); }
	// 187: v_cvt_u32_f32_e32 v1, v1
	if (ex) { v1 = cvt_u32(F(v1)); }
	// 188: v_lshl_or_b32 v1, v1, 4, 1
	if (ex) { v1 = ((v1 << (0x00000004u & 31u)) | 0x00000001u); }
	// 190: v_log_f32_sdwa v5, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v5))))); }
	// 191: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 192: v_log_f32_sdwa v3, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v3))))); }
	// 193: v_and_b32_e32 v14, 0xfffff0ff, v1
	if (ex) { v14 = (0xfffff0ffu & v1); }
	// 194: image_sample v[0:2], v[18:19], s[20:27], s[0:3] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v18), F(v19))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 195: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 197: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 198: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 199: v_mul_f32_e32 v13, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v13 = U(r0); }
	// 200: v_max_f32_sdwa v4, 0, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v8)), 0.0, 1.0); v4 = U(cl); }
	// 201: v_mul_f32_e32 v15, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v15 = U(r0); }
	// 202: v_exp_f32_e32 v3, v5
	if (ex) { v3 = U(exp2(flush(F(v5)))); }
	// 203: v_cvt_pk_u8_f32 v7, v7, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000003u, 0x00000000u); }
	// 204: v_exp_f32_e32 v5, v13
	if (ex) { v5 = U(exp2(flush(F(v13)))); }
	// 205: v_mad_f32 v4, 0x41700000, v4, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 206: v_exp_f32_e32 v13, v15
	if (ex) { v13 = U(exp2(flush(F(v15)))); }
	// 207: v_mul_f32_e32 v8, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v8 = U(r0); }
	// 208: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 209: v_mul_f32_e32 v3, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v3 = U(r0); }
	// 210: v_mul_f32_e32 v13, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v13 = U(r0); }
	// 211: v_cvt_pk_u8_f32 v6, v8, 2, v7
	if (ex) { v6 = cvt_pk_u8(F(v8), 0x00000002u, v7); }
	// 212: v_cvt_u32_f32_e32 v7, v4
	if (ex) { v7 = cvt_u32(F(v4)); }
	// 213: v_cvt_pk_u8_f32 v4, v13, 3, v10
	if (ex) { v4 = cvt_pk_u8(F(v13), 0x00000003u, v10); }
	// 214: v_cvt_pk_u8_f32 v5, v5, 1, v6
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000001u, v6); }
	// 215: v_lshl_or_b32 v6, v7, 8, v14
	if (ex) { v6 = ((v7 << (0x00000008u & 31u)) | v14); }
	// 217: v_mul_f32_e32 v0, s39, v0
	if (ex) { float r0 = esc_fmul(F(s39), F(v0)); v0 = U(r0); }
	// 218: v_mul_f32_e32 v1, s39, v1
	if (ex) { float r0 = esc_fmul(F(s39), F(v1)); v1 = U(r0); }
	// 219: v_mul_f32_e32 v2, s39, v2
	if (ex) { float r0 = esc_fmul(F(s39), F(v2)); v2 = U(r0); }
	// 220: v_cvt_pk_u8_f32 v5, v3, 0, v5
	if (ex) { v5 = cvt_pk_u8(F(v3), 0x00000000u, v5); }
	// 221: v_or_b32_e32 v6, 0x8000, v6
	if (ex) { v6 = (0x00008000u | v6); }
	// 222: v_mul_f32_e32 v7, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v7 = U(r0); }
	// 223: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 224: v_mul_f32_e32 v2, 0x3a83126f, v2
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v2)); v2 = U(r0); }
	// 225: v_and_or_b32 v3, 0xff008ff1, v6, vcc_lo
	if (ex) { v3 = ((0xff008ff1u & v6) | s106); }
	// 226: v_cvt_pkrtz_f16_f32_e32 v1, v7, v1
	if (ex) { v1 = pkrtz(F(v7), F(v1)); }
	// 227: v_cvt_pkrtz_f16_f32_e64 v2, v2, 0
	if (ex) { v2 = pkrtz(F(v2), F(0x00000000u)); }
	// 228: v_cvt_pk_u8_f32 v3, v16, 3, v3
	if (ex) { v3 = cvt_pk_u8(F(v16), 0x00000003u, v3); }
	ex = m36; // 229: s_mov_b64 exec, s[36:37]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 230: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 231: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 232: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v9, 0u, 0u, 0u); // 233: exp mrt3 v9, off, off, off
	if (ex) mrt4 = uvec4(v11, 0u, 0u, 0u); // 234: exp mrt4 v11, v11, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 235: exp mrt5 v1, v1, v2, v2 done compr
}
