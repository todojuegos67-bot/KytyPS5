// GENERADO por tools/rn/escena/gen.py desde 4ecdc9e367e9a07a (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 6: s_load_dwordx4 s[24:27], s[14:15], 0x28
	s24 = ubo(0);
	s25 = ubo(1);
	s26 = ubo(2);
	s27 = ubo(3);
	m28 = ex; // 11: s_mov_b64 s[28:29], exec
	ex = esc_exec_vivo(); // 12: s_wqm_b64 exec, exec
	if (ex) v7 = imov(2, 3, 2); // 13: v_interp_mov_f32_e32 v7, p0, attr2.w
	if (ex) v12 = imov(2, 3, 0); // 14: v_interp_mov_f32_e32 v12, p10, attr2.w
	if (ex) v9 = imov(4, 0, 2); // 15: v_interp_mov_f32_e32 v9, p0, attr4.x
	if (ex) v8 = imov(4, 0, 1); // 16: v_interp_mov_f32_e32 v8, p20, attr4.x
	if (ex) v6 = imov(4, 0, 0); // 17: v_interp_mov_f32_e32 v6, p10, attr4.x
	if (ex) v5 = imov(3, 2, 2); // 18: v_interp_mov_f32_e32 v5, p0, attr3.z
	// 19: v_fma_mix_f32 v13, 1.0, v12, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v7))); v13 = U(r0); }
	// 20: v_fma_mix_f32 v12, 1.0, v12, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v7 >> 16u)))); v12 = U(r0); }
	// 21: v_interp_p1_f32_e32 v4, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 22: v_fma_mix_f32 v10, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v10 = U(r0); }
	// 23: v_fma_mix_f32 v11, 1.0, v6, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v9 >> 16u)))); v11 = U(r0); }
	// 24: v_fma_mix_f32 v6, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v6 = U(r0); }
	// 25: v_fma_mix_f32 v8, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v8 = U(r0); }
	// 26: v_cvt_f32_i32_e32 v5, v5
	if (ex) { v5 = U(float(int(v5))); }
	// 27: v_fma_mix_f32 v14, v0, v10, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v9)); v14 = U(r0); }
	// 28: v_fma_mix_f32 v10, v0, v11, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v9 >> 16u))); v10 = U(r0); }
	// 29: v_fma_mix_f32 v11, v0, v13, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v7)); v11 = U(r0); }
	if (ex) v13 = imov(2, 3, 1); // 30: v_interp_mov_f32_e32 v13, p20, attr2.w
	if (ex) v4 = iattr(0, 0); // 31: v_interp_p2_f32_e32 v4, v1, attr0.x
	// 32: v_mad_f32 v9, v1, v8, v14
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v14); v9 = U(r1); }
	if (ex) v8 = imov(4, 1, 0); // 33: v_interp_mov_f32_e32 v8, p10, attr4.y
	// 34: v_fma_mix_f32 v14, v0, v12, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v7 >> 16u))); v14 = U(r0); }
	// 35: v_fma_mix_f32 v15, 1.0, v13, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v7 >> 16u)))); v15 = U(r0); }
	// 36: v_mad_f32 v12, v1, v6, v10
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v10); v12 = U(r1); }
	// 37: v_fma_mix_f32 v16, 1.0, v13, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v7))); v16 = U(r0); }
	if (ex) v7 = imov(4, 1, 2); // 38: v_interp_mov_f32_e32 v7, p0, attr4.y
	if (ex) v13 = imov(4, 1, 1); // 39: v_interp_mov_f32_e32 v13, p20, attr4.y
	// 40: v_mad_f32 v4, s26, v4, s24
	if (ex) { precise float r0 = F(s26) * F(v4); precise float r1 = r0 + F(s24); v4 = U(r1); }
	// 41: v_mul_f32_e32 v6, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v6 = U(r0); }
	// 42: v_mac_f32_e32 v11, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 43: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 44: v_mad_f32 v10, v1, v15, v14
	if (ex) { precise float r0 = F(v1) * F(v15); precise float r1 = r0 + F(v14); v10 = U(r1); }
	// 45: v_fma_mix_f32 v15, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v15 = U(r0); }
	// 46: v_fma_mix_f32 v14, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v14 = U(r0); }
	// 47: v_fma_mix_f32 v8, 1.0, v13, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	if (ex) v16 = iattr(0, 1); // 48: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 49: v_fma_mix_f32 v13, 1.0, v13, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v7))); v13 = U(r0); }
	m30 = ex; // 50: s_mov_b64 s[30:31], exec
	// 51: v_fma_mix_f32 v14, v0, v14, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v7)); v14 = U(r0); }
	// 52: v_fma_mix_f32 v7, v0, v15, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v7 >> 16u))); v7 = U(r0); }
	if (ex) v15 = imov(3, 1, 2); // 53: v_interp_mov_f32_e32 v15, p0, attr3.y
	// 54: v_mad_f32 v13, v1, v13, v14
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v14); v13 = U(r1); }
	// 55: v_mad_f32 v14, v1, v8, v7
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v7); v14 = U(r1); }
	// 56: buffer_load_dword v18, v15, s[20:23], 0 idxen
	if (ex) { g_ms = 0; uint ix = v15; v18 = bdw(8, ix, 0u); }
	// 57: buffer_load_dword v7, v15, s[20:23], 0 idxen offset:16
	if (ex) { g_ms = 0; uint ix = v15; v7 = bdw(8, ix, 16u); }
	// 58: buffer_load_dword v8, v15, s[20:23], 0 idxen offset:32
	if (ex) { g_ms = 0; uint ix = v15; v8 = bdw(8, ix, 32u); }
	// 59: v_mul_f32_e32 v19, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v19 = U(r0); }
	// 60: v_mac_f32_e64 v6, -v11, v14
	if (ex) { precise float r0 = (-F(v11)) * F(v14); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 61: v_mul_f32_e32 v17, v10, v14
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); v17 = U(r0); }
	// 62: v_mac_f32_e64 v19, -v10, v12
	if (ex) { precise float r0 = (-F(v10)) * F(v12); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 63: v_mul_f32_e32 v15, v5, v6
	if (ex) { float r0 = esc_fmul(F(v5), F(v6)); v15 = U(r0); }
	// 64: v_mad_f32 v6, s27, v16, s25
	if (ex) { precise float r0 = F(s27) * F(v16); precise float r1 = r0 + F(s25); v6 = U(r1); }
	// 65: v_mac_f32_e64 v17, -v9, v13
	if (ex) { precise float r0 = (-F(v9)) * F(v13); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 66: v_mul_f32_e32 v16, v5, v19
	if (ex) { float r0 = esc_fmul(F(v5), F(v19)); v16 = U(r0); }
	// 67: v_mul_f32_e32 v17, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v17 = U(r0); }
	// 69: v_mul_f32_e32 v5, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v5 = U(r0); }
	// 71: v_mac_f32_e32 v5, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 73: v_mac_f32_e32 v5, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 74: v_sqrt_f32_e32 v5, v5
	if (ex) { v5 = U(sqrt(flush(F(v5)))); }
	// 75: v_mul_f32_e32 v7, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v7 = U(r0); }
	// 76: v_mul_f32_e32 v8, v5, v6
	if (ex) { float r0 = esc_fmul(F(v5), F(v6)); v8 = U(r0); }
	// 78: image_sample v[4:6], v[7:8], s[4:11], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 80: v_mad_f32 v18, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 81: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 82: v_mul_f32_e32 v5, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v5 = U(r0); }
	// 83: v_mul_f32_e32 v12, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v12 = U(r0); }
	// 84: v_mul_f32_e32 v13, v13, v18
	if (ex) { float r0 = esc_fmul(F(v13), F(v18)); v13 = U(r0); }
	// 85: v_mul_f32_e32 v14, v14, v18
	if (ex) { float r0 = esc_fmul(F(v14), F(v18)); v14 = U(r0); }
	// 86: v_mad_f32 v17, v17, v4, v5
	if (ex) { precise float r0 = F(v17) * F(v4); precise float r1 = r0 + F(v5); v17 = U(r1); }
	// 87: v_mac_f32_e32 v12, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 88: v_mad_f32 v18, v15, v4, v13
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + F(v13); v18 = U(r1); }
	// 89: v_mad_f32 v5, v16, v4, v14
	if (ex) { precise float r0 = F(v16) * F(v4); precise float r1 = r0 + F(v14); v5 = U(r1); }
	// 90: v_sub_f32_e32 v4, 1.0, v12
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v12)); v4 = U(r0); }
	// 91: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 92: v_sqrt_f32_e32 v15, v4
	if (ex) { v15 = U(sqrt(flush(F(v4)))); }
	// 93: v_mac_f32_e32 v17, v11, v15
	if (ex) { precise float r0 = F(v11) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 94: v_mac_f32_e32 v18, v10, v15
	if (ex) { precise float r0 = F(v10) * F(v15); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 95: v_mac_f32_e32 v5, v9, v15
	if (ex) { precise float r0 = F(v9) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 96: v_mul_f32_e32 v13, v17, v17
	if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v13 = U(r0); }
	// 97: v_mac_f32_e32 v13, v18, v18
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 98: v_mac_f32_e32 v13, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 99: v_rsq_f32_e32 v15, v13
	if (ex) { v15 = U(inversesqrt(flush(F(v13)))); }
	// 100: v_mul_f32_e32 v13, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v13 = U(r0); }
	// 101: v_mul_f32_e32 v14, v15, v5
	if (ex) { float r0 = esc_fmul(F(v15), F(v5)); v14 = U(r0); }
	// 102: v_mul_f32_e32 v12, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v12 = U(r0); }
	// 103: v_mad_f32 v4, |v15|, |v18|, |v13|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v18)); precise float r1 = r0 + abs(F(v13)); v4 = U(r1); }
	// 104: v_mac_f32_e64 v4, |v5|, |v15|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v15)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 105: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 106: v_mul_f32_e32 v14, v4, v14
	if (ex) { float r0 = esc_fmul(F(v4), F(v14)); v14 = U(r0); }
	// 107: v_mul_f32_e32 v13, v4, v13
	if (ex) { float r0 = esc_fmul(F(v4), F(v13)); v13 = U(r0); }
	// 108: v_mul_f32_e32 v4, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v4 = U(r0); }
	// 109: v_mov_b32_e32 v5, v13
	if (ex) { v5 = v13; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 110: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 112: v_cmp_le_f32_e32 vcc, 0, v13
	// 113: v_add_f32_sdwa v5, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v5 = U(r0); }
	// 114: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 115: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 116: v_cmp_le_f32_e32 vcc, 0, v4
	// 117: v_cndmask_b32_sdwa v4, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v12))) : v12); }
	ex = m30; // 118: s_mov_b64 exec, s[30:31]
	// 119: v_add_f32_sdwa v12, |v11|, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v11)), abs(F(v10))); v12 = U(r0); }
	// 120: v_add_f32_sdwa v12, v12, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v9))); v12 = U(r0); }
	// 121: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	// 122: v_mul_f32_e32 v9, v12, v9
	if (ex) { float r0 = esc_fmul(F(v12), F(v9)); v9 = U(r0); }
	// 123: v_mul_f32_e32 v11, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v11 = U(r0); }
	// 124: v_mul_f32_e32 v12, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v12 = U(r0); }
	// 125: v_mov_b32_e32 v10, v11
	if (ex) { v10 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 126: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 128: v_cmp_le_f32_e32 vcc, 0, v11
	// 129: v_add_f32_sdwa v9, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v9 = U(r0); }
	// 130: v_add_f32_sdwa v11, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v11 = U(r0); }
	// 131: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v12)); // 132: v_cmp_le_f32_e32 vcc, 0, v12
	// 133: v_cndmask_b32_sdwa v12, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v11))) : v11); }
	ex = m30; // 134: s_mov_b64 exec, s[30:31]
	// 136: v_fma_f32 v9, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 137: v_fma_f32 v11, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 138: v_fma_f32 v13, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	if (ex) v4 = imov(4, 2, 0); // 139: v_interp_mov_f32_e32 v4, p10, attr4.z
	// 140: v_interp_p1_f32_e32 v10, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 141: v_fma_f32 v12, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 142: v_max_f32_sdwa v5, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v5 = U(cl); }
	// 143: v_mad_f32 v6, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 144: v_mad_f32 v13, 0x457ff000, v13, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	if (ex) v10 = iattr(0, 2); // 145: v_interp_p2_f32_e32 v10, v1, attr0.z
	// 146: v_mad_f32 v12, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 148: v_cvt_u32_f32_sdwa v4, v6 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v6)) & 0xffu) << 16u); }
	// 150: v_cvt_u32_f32_e32 v13, v13
	if (ex) { v13 = cvt_u32(F(v13)); }
	// 152: v_mad_f32 v6, 0x437f0000, v11, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 153: v_lshlrev_b32_sdwa v11, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v11 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 154: v_cvt_u32_f32_e32 v9, v12
	if (ex) { v9 = cvt_u32(F(v12)); }
	// 155: v_and_b32_e32 v13, 0xfff, v13
	if (ex) { v13 = (0x00000fffu & v13); }
	// 156: v_interp_p1_f32_e32 v12, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 157: v_cvt_u32_f32_e32 v15, v6
	if (ex) { v15 = cvt_u32(F(v6)); }
	// 158: v_mul_f32_e32 v6, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v6 = U(r0); }
	// 160: s_load_dwordx2 vcc, vcc, 0x2a8
	s106 = ubo(4);
	s107 = ubo(5);
	// 161: v_lshlrev_b32_e32 v14, 12, v13
	if (ex) { v14 = (v13 << (0x0000000cu & 31u)); }
	if (ex) v12 = iattr(1, 0); // 162: v_interp_p2_f32_e32 v12, v1, attr1.x
	// 163: v_interp_p1_f32_e32 v13, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 164: v_and_or_b32 v5, 0xff, v15, v11
	if (ex) { v5 = ((0x000000ffu & v15) | v11); }
	if (ex) v11 = imov(4, 2, 2); // 165: v_interp_mov_f32_e32 v11, p0, attr4.z
	// 166: v_and_or_b32 v9, 0xfff, v9, v14
	if (ex) { v9 = ((0x00000fffu & v9) | v14); }
	if (ex) v14 = imov(4, 2, 1); // 167: v_interp_mov_f32_e32 v14, p20, attr4.z
	// 168: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	if (ex) v13 = iattr(0, 3); // 169: v_interp_p2_f32_e32 v13, v1, attr0.w
	// 170: v_fma_mix_f32 v4, 1.0, v4, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v11))); v4 = U(r0); }
	// 171: v_mul_f32_e32 v15, v12, v10
	if (ex) { float r0 = esc_fmul(F(v12), F(v10)); v15 = U(r0); }
	// 172: v_fma_mix_f32 v10, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v10 = U(r0); }
	// 173: v_fma_mix_f32 v11, v0, v4, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v11)); v11 = U(r0); }
	// 174: v_mul_f32_e32 v12, v12, v13
	if (ex) { float r0 = esc_fmul(F(v12), F(v13)); v12 = U(r0); }
	// 175: v_mad_f32 v13, 0.5, v15, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 176: v_mac_f32_e64 v11, v10, v1 clamp
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v11); float cl = clamp(r1, 0.0, 1.0); v11 = U(cl); }
	// 177: image_sample v[0:1], v[7:8], s[8:15], s[20:23] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); } }
	// 178: v_mad_f32 v12, -0.5, v12, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 180: v_mad_f32 v13, vcc_lo, v2, -v13
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v13)); v13 = U(r1); }
	// 181: v_mad_f32 v12, v3, vcc_hi, -v12
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v12)); v12 = U(r1); }
	// 182: image_sample v[2:4], v[7:8], s[0:7], s[16:19] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v2 = U(r[0]); v3 = U(r[1]); v4 = U(r[2]); } }
	// 183: v_mad_f32 v8, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	s107 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 184: s_bfm_b32 vcc_hi, 4, 20
	// 185: v_cvt_pkrtz_f16_f32_e32 v7, v13, v12
	if (ex) { v7 = pkrtz(F(v13), F(v12)); }
	// 186: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 187: v_lshl_or_b32 v8, v8, 4, 0x8001
	if (ex) { v8 = ((v8 << (0x00000004u & 31u)) | 0x00008001u); }
	// 188: v_and_or_b32 v8, 0xff0080f1, v8, vcc_hi
	if (ex) { v8 = ((0xff0080f1u & v8) | s107); }
	// 190: v_max_f32_sdwa v0, 0, v0 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v0)), 0.0, 1.0); v0 = U(cl); }
	// 191: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 192: v_cvt_pk_u8_f32 v8, v6, 3, v8
	if (ex) { v8 = cvt_pk_u8(F(v6), 0x00000003u, v8); }
	// 194: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 195: v_log_f32_sdwa v3, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v3))))); }
	// 196: v_log_f32_sdwa v10, |v2| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v2))))); }
	// 197: v_mul_f32_e32 v2, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v2 = U(r0); }
	// 198: v_cvt_pk_u8_f32 v0, v1, 3, 0
	if (ex) { v0 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 199: v_mul_f32_e32 v4, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v4 = U(r0); }
	// 200: v_mul_f32_e32 v3, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v3 = U(r0); }
	// 201: v_mul_f32_e32 v10, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v10 = U(r0); }
	// 202: v_cvt_pk_u8_f32 v2, v2, 3, v9
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000003u, v9); }
	// 203: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 204: v_exp_f32_e32 v3, v3
	if (ex) { v3 = U(exp2(flush(F(v3)))); }
	// 205: v_exp_f32_e32 v6, v10
	if (ex) { v6 = U(exp2(flush(F(v10)))); }
	// 206: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 207: v_mul_f32_e32 v3, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v3 = U(r0); }
	// 208: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 209: v_cvt_pk_u8_f32 v0, v4, 2, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000002u, v0); }
	// 210: v_cvt_pk_u8_f32 v0, v3, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v3), 0x00000001u, v0); }
	// 211: v_cvt_pk_u8_f32 v0, v6, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v6), 0x00000000u, v0); }
	ex = m28; // 212: s_mov_b64 exec, s[28:29]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 213: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v2, 0u, 0u, 0u); // 214: exp mrt1 v2, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 215: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v5, 0u, 0u, 0u); // 216: exp mrt3 v5, off, off, off
	if (ex) mrt4 = uvec4(v7, 0u, 0u, 0u); // 217: exp mrt4 v7, v7, off, off done compr
}
