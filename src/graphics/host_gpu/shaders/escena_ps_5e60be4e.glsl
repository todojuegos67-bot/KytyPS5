// GENERADO por tools/rn/escena/gen.py desde 5e60be4edcf58ef6 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dword vcc_lo, s[34:35], 0xac
	s106 = ubo(0);
	// 9: s_load_dword s38, s[34:35], 0x38
	s38 = ubo(1);
	m32 = ex; // 10: s_mov_b64 s[32:33], exec
	ex = esc_exec_vivo(); // 11: s_wqm_b64 exec, exec
	if (ex) v28 = imov(1, 2, 2); // 13: v_interp_mov_f32_e32 v28, p0, attr1.z
	if (ex) v30 = imov(1, 2, 0); // 14: v_interp_mov_f32_e32 v30, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 15: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 16: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v29 = imov(1, 2, 1); // 17: v_interp_mov_f32_e32 v29, p20, attr1.z
	if (ex) v9 = imov(1, 3, 1); // 18: v_interp_mov_f32_e32 v9, p20, attr1.w
	// 19: v_fma_mix_f32 v6, 1.0, v30, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v28 >> 16u)))); v6 = U(r0); }
	if (ex) v11 = imov(3, 0, 2); // 20: v_interp_mov_f32_e32 v11, p0, attr3.x
	// 21: v_fma_mix_f32 v8, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v8 = U(r0); }
	// 22: v_fma_mix_f32 v7, 1.0, v29, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v28 >> 16u)))); v7 = U(r0); }
	// 23: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 24: v_fma_mix_f32 v10, v0, v6, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v28 >> 16u))); v10 = U(r0); }
	// 25: v_fma_mix_f32 v6, 1.0, v9, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v4))); v6 = U(r0); }
	// 26: v_fma_mix_f32 v8, v0, v8, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v4)); v8 = U(r0); }
	if (ex) v14 = imov(3, 0, 0); // 27: v_interp_mov_f32_e32 v14, p10, attr3.x
	// 28: v_fma_mix_f32 v9, 1.0, v9, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v4 >> 16u)))); v9 = U(r0); }
	// 29: v_mad_f32 v7, v1, v7, v10
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v10); v7 = U(r1); }
	if (ex) v13 = imov(3, 2, 2); // 30: v_interp_mov_f32_e32 v13, p0, attr3.z
	// 31: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 32: v_fma_mix_f32 v16, 1.0, v14, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v11))); v16 = U(r0); }
	if (ex) v12 = imov(3, 0, 1); // 33: v_interp_mov_f32_e32 v12, p20, attr3.x
	if (ex) v15 = imov(3, 1, 0); // 34: v_interp_mov_f32_e32 v15, p10, attr3.y
	if (ex) v18 = imov(3, 1, 1); // 35: v_interp_mov_f32_e32 v18, p20, attr3.y
	// 36: v_fma_mix_f32 v10, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v10 = U(r0); }
	// 38: image_sample v[4:6], v[7:8], s[4:11], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 39: v_fma_mix_f32 v39, v0, v16, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v11)); v39 = U(r0); }
	if (ex) v16 = imov(3, 1, 2); // 40: v_interp_mov_f32_e32 v16, p0, attr3.y
	// 41: v_fma_mix_f32 v17, 1.0, v12, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v11))); v17 = U(r0); }
	// 42: v_fma_mix_f32 v12, 1.0, v12, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v11 >> 16u)))); v12 = U(r0); }
	// 43: v_mac_f32_e32 v10, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	if (ex) v9 = imov(3, 2, 0); // 44: v_interp_mov_f32_e32 v9, p10, attr3.z
	// 45: v_fma_mix_f32 v22, 1.0, v18, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v16 >> 16u)))); v22 = U(r0); }
	// 46: v_fma_mix_f32 v20, 1.0, v15, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v16))); v20 = U(r0); }
	// 47: v_fma_mix_f32 v23, 1.0, v18, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v16))); v23 = U(r0); }
	// 48: v_fma_mix_f32 v14, 1.0, v14, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v11 >> 16u)))); v14 = U(r0); }
	// 49: v_fma_mix_f32 v19, 1.0, v9, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v13))); v19 = U(r0); }
	// 50: v_mac_f32_e32 v39, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 51: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 52: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 53: v_fma_mix_f32 v11, v0, v14, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v11 >> 16u))); v11 = U(r0); }
	if (ex) v14 = imov(3, 2, 1); // 54: v_interp_mov_f32_e32 v14, p20, attr3.z
	// 55: v_fma_mix_f32 v17, v0, v19, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v13)); v17 = U(r0); }
	// 56: v_fma_mix_f32 v19, 1.0, v15, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v16 >> 16u)))); v19 = U(r0); }
	if (ex) v15 = imov(2, 0, 2); // 57: v_interp_mov_f32_e32 v15, p0, attr2.x
	// 58: v_mac_f32_e32 v11, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 59: v_fma_mix_f32 v21, 1.0, v14, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v13))); v21 = U(r0); }
	s39 = 0x3f800000u; // 60: s_mov_b32 s39, 1.0
	// 61: v_fma_mix_f32 v12, v0, v19, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v16 >> 16u))); v12 = U(r0); }
	// 62: v_fma_mix_f32 v19, v0, v20, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v16)); v19 = U(r0); }
	// 63: v_rcp_f32_e32 v16, vcc_lo
	if (ex) { v16 = U((1.0 / flush(F(s106)))); }
	// 64: s_load_dwordx2 vcc, s[34:35], 0xc0
	s106 = ubo(2);
	s107 = ubo(3);
	// 65: v_mac_f32_e32 v17, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 66: v_mac_f32_e32 v12, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 67: v_mac_f32_e32 v19, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 69: v_mul_f32_sdwa v24, vcc_lo, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v16)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 70: v_cvt_f32_i32_e32 v22, v15
	if (ex) { v22 = U(float(int(v15))); }
	// 71: v_mul_f32_e32 v20, v39, v17
	if (ex) { float r0 = esc_fmul(F(v39), F(v17)); v20 = U(r0); }
	// 72: v_mul_f32_e32 v18, v10, v12
	if (ex) { float r0 = esc_fmul(F(v10), F(v12)); v18 = U(r0); }
	// 73: v_mul_f32_e32 v21, v11, v19
	if (ex) { float r0 = esc_fmul(F(v11), F(v19)); v21 = U(r0); }
	// 74: v_mul_f32_e32 v15, vcc_hi, v24
	if (ex) { float r0 = esc_fmul(F(s107), F(v24)); v15 = U(r0); }
	// 75: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 76: v_mac_f32_e64 v20, -v11, v12
	if (ex) { precise float r0 = (-F(v11)) * F(v12); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 77: v_mac_f32_e64 v18, -v39, v19
	if (ex) { precise float r0 = (-F(v39)) * F(v19); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 78: v_mac_f32_e64 v21, -v10, v17
	if (ex) { precise float r0 = (-F(v10)) * F(v17); precise float r1 = r0 + F(v21); v21 = U(r1); }
	m106 = ex && (F(s38) < F(v15)); // 79: v_cmp_lt_f32_e32 vcc, s38, v15
	// 81: v_mad_f32 v23, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v23 = U(r1); }
	// 82: v_mad_f32 v24, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v24 = U(r1); }
	// 83: v_mul_f32_e32 v20, v22, v20
	if (ex) { float r0 = esc_fmul(F(v22), F(v20)); v20 = U(r0); }
	// 84: v_mul_f32_e32 v21, v22, v21
	if (ex) { float r0 = esc_fmul(F(v22), F(v21)); v21 = U(r0); }
	// 85: v_mul_f32_e32 v22, v22, v18
	if (ex) { float r0 = esc_fmul(F(v22), F(v18)); v22 = U(r0); }
	// 86: v_mul_f32_e32 v18, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v18 = U(r0); }
	// 87: s_load_dword s40, s[36:37], 0x970
	s40 = ubo(4);
	// 88: v_mac_f32_e32 v18, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 89: v_sub_f32_e32 v25, 1.0, v18
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v18)); v25 = U(r0); }
	// 90: v_max_f32_e32 v27, 0, v25
	if (ex) { v27 = U(fmax_e(F(0x00000000u), F(v25))); }
	// 91: v_sqrt_f32_e32 v25, v27
	if (ex) { v25 = U(sqrt(flush(F(v27)))); }
	bool c91 = subgroupAny(m106); // 92: s_cbranch_vccz 139 (por carril: de la ola, como el emulador)
	if (c91) {
		if (ex) v4 = imov(1, 1, 2); // 93: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v16 = imov(1, 1, 0); // 94: v_interp_mov_f32_e32 v16, p10, attr1.y
		if (ex) v5 = imov(1, 1, 1); // 95: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 96: v_fma_mix_f32 v29, 1.0, v29, -v28 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v28))); v29 = U(r0); }
		// 97: s_load_dword vcc_lo, s[36:37], 0x2d8
		s106 = ubo(5);
		// 98: s_load_dwordx2 s[14:15], s[34:35], 0xb0
		s14 = ubo(6);
		s15 = ubo(7);
		// 100: s_load_dwordx2 s[16:17], s[34:35], 0x80
		s16 = ubo(8);
		s17 = ubo(9);
		// 101: v_fma_mix_f32 v30, 1.0, v30, -v28 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v28))); v30 = U(r0); }
		// 102: s_load_dwordx4 s[8:11], s[34:35], 0x70
		s8 = ubo(10);
		s9 = ubo(11);
		s10 = ubo(12);
		// 103: s_load_dword s39, s[34:35], 0xa0
		s39 = ubo(13);
		// 104: v_fma_mix_f32 v31, v0, v30, v28 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v28)); v31 = U(r0); }
		// 105: v_fma_mix_f32 v28, 1.0, v16, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v4 >> 16u)))); v28 = U(r0); }
		// 106: v_fma_mix_f32 v16, 1.0, v16, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v4))); v16 = U(r0); }
		// 107: v_mac_f32_e32 v31, v29, v1
		if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 108: v_fma_mix_f32 v29, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v29 = U(r0); }
		// 109: v_fma_mix_f32 v33, v0, v28, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v4 >> 16u))); v33 = U(r0); }
		// 110: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 111: v_fma_mix_f32 v4, v0, v16, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v4)); v4 = U(r0); }
		// 113: v_add_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fadd(F(s106), F(v31)); v31 = U(r0); }
		// 114: v_mul_f32_sdwa v28, s40, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s40), F(s9)); v28 = U(r0); }
		// 115: v_mul_f32_sdwa v16, s40, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s40), F(s10)); v16 = U(r0); }
		// 116: v_mac_f32_e32 v33, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 117: v_mac_f32_e32 v4, v29, v1
		if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 118: v_sub_f32_e32 v30, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v30 = U(r0); }
		// 119: s_load_dwordx2 vcc, s[36:37], 0x2d0
		s106 = ubo(14);
		s107 = ubo(15);
		// 120: v_mul_f32_sdwa v29, s40, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s40), F(s8)); v29 = U(r0); }
		// 122: v_add_f32_e32 v5, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v5 = U(r0); }
		// 123: v_add_f32_e32 v4, vcc_hi, v33
		if (ex) { float r0 = esc_fadd(F(s107), F(v33)); v4 = U(r0); }
		// 124: v_sub_f32_e32 v31, vcc_lo, v5
		if (ex) { float r0 = esc_fsub(F(s106), F(v5)); v31 = U(r0); }
		// 125: s_load_dword vcc_lo, s[36:37], 0x300
		s106 = ubo(16);
		// 127: v_mad_f32 v5, vcc_lo, s15, v8
		if (ex) { precise float r0 = F(s106) * F(s15); precise float r1 = r0 + F(v8); v5 = U(r1); }
		// 128: v_sub_f32_e32 v32, vcc_hi, v4
		if (ex) { float r0 = esc_fsub(F(s107), F(v4)); v32 = U(r0); }
		// 129: v_mad_f32 v4, vcc_lo, s14, v7
		if (ex) { precise float r0 = F(s106) * F(s14); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 130: s_load_dwordx2 vcc, s[34:35], 0x90
		s106 = ubo(17);
		s107 = ubo(18);
		// 132: v_mul_f32_e32 v34, vcc_lo, v25
		if (ex) { float r0 = esc_fmul(F(s106), F(v25)); v34 = U(r0); }
		// 133: s_load_dword vcc_lo, s[34:35], 0x88
		s106 = ubo(19);
		// 135: v_sub_f32_sdwa v35, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s17)); v35 = U(r0); }
		// 136: image_sample v[4:5], v[4:5], s[0:7], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 137: v_mul_f32_e32 v33, v31, v31
		if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v33 = U(r0); }
		// 138: v_mac_f32_e32 v33, v32, v32
		if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 139: v_mac_f32_e32 v33, v30, v30
		if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 140: v_rsq_f32_e32 v36, v33
		if (ex) { v36 = U(inversesqrt(flush(F(v33)))); }
		// 141: v_mul_f32_e32 v33, v36, v31
		if (ex) { float r0 = esc_fmul(F(v36), F(v31)); v33 = U(r0); }
		// 142: v_mul_f32_e32 v31, v36, v32
		if (ex) { float r0 = esc_fmul(F(v36), F(v32)); v31 = U(r0); }
		// 143: v_mul_f32_e32 v32, v36, v30
		if (ex) { float r0 = esc_fmul(F(v36), F(v30)); v32 = U(r0); }
		// 144: v_rcp_f32_e32 v30, v35
		if (ex) { v30 = U((1.0 / flush(F(v35)))); }
		// 146: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 147: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 148: v_mul_f32_e32 v35, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v35 = U(r0); }
		// 149: v_mac_f32_e32 v35, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 150: v_sub_f32_e32 v35, 1.0, v35
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v35)); v35 = U(r0); }
		// 151: v_max_f32_e32 v35, 0, v35
		if (ex) { v35 = U(fmax_e(F(0x00000000u), F(v35))); }
		// 152: v_sqrt_f32_e32 v35, v35
		if (ex) { v35 = U(sqrt(flush(F(v35)))); }
		// 153: v_mul_f32_e32 v37, v23, v35
		if (ex) { float r0 = esc_fmul(F(v23), F(v35)); v37 = U(r0); }
		// 154: v_mul_f32_e32 v38, v24, v35
		if (ex) { float r0 = esc_fmul(F(v24), F(v35)); v38 = U(r0); }
		// 155: v_madak_f32 v35, v25, v35, 0x358637bd
		if (ex) { precise float r0 = F(v25) * F(v35); precise float r1 = r0 + F(0x358637bdu); v35 = U(r1); }
		// 156: v_mac_f32_e32 v37, v4, v34
		if (ex) { precise float r0 = F(v4) * F(v34); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 157: v_mac_f32_e32 v38, v5, v34
		if (ex) { precise float r0 = F(v5) * F(v34); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 158: v_mul_f32_e32 v5, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v5 = U(r0); }
		// 159: v_mac_f32_e32 v5, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 160: v_mac_f32_e32 v5, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 161: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 162: v_mad_f32 v36, v35, v5, -1.0
		if (ex) { precise float r0 = F(v35) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
		// 163: v_mul_f32_e32 v35, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v35 = U(r0); }
		// 164: v_mad_f32 v5, vcc_hi, v36, 1.0
		if (ex) { precise float r0 = F(s107) * F(v36); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 165: v_mul_f32_e32 v34, v35, v38
		if (ex) { float r0 = esc_fmul(F(v35), F(v38)); v34 = U(r0); }
		// 166: v_mul_f32_e32 v35, v35, v37
		if (ex) { float r0 = esc_fmul(F(v35), F(v37)); v35 = U(r0); }
		// 167: v_mul_f32_e32 v36, v12, v35
		if (ex) { float r0 = esc_fmul(F(v12), F(v35)); v36 = U(r0); }
		// 168: v_mul_f32_e32 v4, v17, v35
		if (ex) { float r0 = esc_fmul(F(v17), F(v35)); v4 = U(r0); }
		// 169: v_mul_f32_e32 v35, v19, v35
		if (ex) { float r0 = esc_fmul(F(v19), F(v35)); v35 = U(r0); }
		// 170: v_mac_f32_e32 v36, v34, v21
		if (ex) { precise float r0 = F(v34) * F(v21); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 171: v_mac_f32_e32 v4, v34, v22
		if (ex) { precise float r0 = F(v34) * F(v22); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 172: v_mac_f32_e32 v35, v34, v20
		if (ex) { precise float r0 = F(v34) * F(v20); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 173: v_mac_f32_e32 v36, v5, v39
		if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 174: v_mac_f32_e32 v4, v5, v11
		if (ex) { precise float r0 = F(v5) * F(v11); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 175: v_mac_f32_e32 v35, v5, v10
		if (ex) { precise float r0 = F(v5) * F(v10); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 176: v_mul_f32_e32 v5, v35, v35
		if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v5 = U(r0); }
		// 177: v_mul_f32_e32 v33, v35, v33
		if (ex) { float r0 = esc_fmul(F(v35), F(v33)); v33 = U(r0); }
		// 178: v_mac_f32_e32 v5, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 179: v_mac_f32_e32 v33, v31, v36
		if (ex) { precise float r0 = F(v31) * F(v36); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 180: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 181: v_mac_f32_e32 v33, v32, v4
		if (ex) { precise float r0 = F(v32) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 182: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 183: v_mul_f32_e32 v4, v5, v33
		if (ex) { float r0 = esc_fmul(F(v5), F(v33)); v4 = U(r0); }
		// 184: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 185: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 186: v_mul_f32_e32 v4, s16, v4
		if (ex) { float r0 = esc_fmul(F(s16), F(v4)); v4 = U(r0); }
		// 187: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 188: v_add_f32_sdwa v4, -s17, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s17)), (-F(v4))); v4 = U(r0); }
		// 189: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 190: v_mul_f32_sdwa v5, v30, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v30), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 191: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 192: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 193: v_mul_f32_e32 v30, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v30 = U(r0); }
		// 194: v_mul_f32_e32 v31, v29, v30
		if (ex) { float r0 = esc_fmul(F(v29), F(v30)); v31 = U(r0); }
		// 195: v_mul_f32_e32 v32, v28, v30
		if (ex) { float r0 = esc_fmul(F(v28), F(v30)); v32 = U(r0); }
		// 196: v_mul_f32_e32 v16, v16, v30
		if (ex) { float r0 = esc_fmul(F(v16), F(v30)); v16 = U(r0); }
	}
	// 197: v_add_f32_e32 v26, v27, v18
	if (ex) { float r0 = esc_fadd(F(v27), F(v18)); v26 = U(r0); }
	m0 = ex; // 198: s_mov_b64 s[0:1], exec
	// 199: v_rsq_f32_e32 v27, v26
	if (ex) { v27 = U(inversesqrt(flush(F(v26)))); }
	// 200: v_mul_f32_e32 v26, v27, v23
	if (ex) { float r0 = esc_fmul(F(v27), F(v23)); v26 = U(r0); }
	// 201: v_mul_f32_e32 v24, v27, v24
	if (ex) { float r0 = esc_fmul(F(v27), F(v24)); v24 = U(r0); }
	// 202: v_mul_f32_e32 v23, v27, v25
	if (ex) { float r0 = esc_fmul(F(v27), F(v25)); v23 = U(r0); }
	// 203: v_mul_f32_e32 v19, v19, v26
	if (ex) { float r0 = esc_fmul(F(v19), F(v26)); v19 = U(r0); }
	// 204: v_mul_f32_e32 v18, v12, v26
	if (ex) { float r0 = esc_fmul(F(v12), F(v26)); v18 = U(r0); }
	// 205: v_mul_f32_e32 v25, v17, v26
	if (ex) { float r0 = esc_fmul(F(v17), F(v26)); v25 = U(r0); }
	// 206: v_mac_f32_e32 v19, v24, v20
	if (ex) { precise float r0 = F(v24) * F(v20); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 207: v_mad_f32 v17, v21, v24, v18
	if (ex) { precise float r0 = F(v21) * F(v24); precise float r1 = r0 + F(v18); v17 = U(r1); }
	// 208: v_mac_f32_e32 v25, v24, v22
	if (ex) { precise float r0 = F(v24) * F(v22); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 209: v_mac_f32_e32 v19, v23, v10
	if (ex) { precise float r0 = F(v23) * F(v10); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 210: v_mac_f32_e32 v17, v23, v39
	if (ex) { precise float r0 = F(v23) * F(v39); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 211: v_mac_f32_e32 v25, v23, v11
	if (ex) { precise float r0 = F(v23) * F(v11); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 212: v_mul_f32_e32 v20, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v20 = U(r0); }
	// 213: v_mac_f32_e32 v20, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 214: v_mac_f32_e32 v20, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 215: v_rsq_f32_e32 v22, v20
	if (ex) { v22 = U(inversesqrt(flush(F(v20)))); }
	// 216: v_mul_f32_e32 v20, v22, v19
	if (ex) { float r0 = esc_fmul(F(v22), F(v19)); v20 = U(r0); }
	// 217: v_mul_f32_e32 v21, v22, v25
	if (ex) { float r0 = esc_fmul(F(v22), F(v25)); v21 = U(r0); }
	// 218: v_mul_f32_e32 v19, v22, v17
	if (ex) { float r0 = esc_fmul(F(v22), F(v17)); v19 = U(r0); }
	// 219: v_mad_f32 v17, |v22|, |v17|, |v20|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v17)); precise float r1 = r0 + abs(F(v20)); v17 = U(r1); }
	// 220: v_mac_f32_e64 v17, |v25|, |v22|
	if (ex) { precise float r0 = abs(F(v25)) * abs(F(v22)); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 221: v_rcp_f32_e32 v18, v17
	if (ex) { v18 = U((1.0 / flush(F(v17)))); }
	// 222: v_mul_f32_e32 v17, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v17 = U(r0); }
	// 223: v_mul_f32_e32 v20, v18, v20
	if (ex) { float r0 = esc_fmul(F(v18), F(v20)); v20 = U(r0); }
	// 224: v_mul_f32_e32 v19, v18, v19
	if (ex) { float r0 = esc_fmul(F(v18), F(v19)); v19 = U(r0); }
	// 225: v_mov_b32_e32 v18, v20
	if (ex) { v18 = v20; }
	ex = ex && !(F(v17) >= F(0x00000000u)); // 226: v_cmpx_nge_f32_sdwa v17, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 228: v_cmp_le_f32_e32 vcc, 0, v20
	// 229: v_add_f32_sdwa v17, -1.0, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v19))); v17 = U(r0); }
	// 230: v_cndmask_b32_sdwa v18, v17, -v17, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v17))) : v17); }
	m106 = ex && (F(0x00000000u) <= F(v19)); // 231: v_cmp_le_f32_e32 vcc, 0, v19
	// 232: v_add_f32_sdwa v17, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v17 = U(r0); }
	// 233: v_cndmask_b32_sdwa v19, v17, -v17, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? U((-F(v17))) : v17); }
	ex = m0; // 234: s_mov_b64 exec, s[0:1]
	// 235: v_add_f32_sdwa v17, |v10|, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v10)), abs(F(v39))); v17 = U(r0); }
	// 236: v_add_f32_sdwa v17, v17, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v17), abs(F(v11))); v17 = U(r0); }
	// 237: v_rcp_f32_e32 v17, v17
	if (ex) { v17 = U((1.0 / flush(F(v17)))); }
	// 238: v_mul_f32_e32 v12, v17, v11
	if (ex) { float r0 = esc_fmul(F(v17), F(v11)); v12 = U(r0); }
	// 239: v_mul_f32_e32 v10, v17, v10
	if (ex) { float r0 = esc_fmul(F(v17), F(v10)); v10 = U(r0); }
	// 240: v_mul_f32_e32 v20, v17, v39
	if (ex) { float r0 = esc_fmul(F(v17), F(v39)); v20 = U(r0); }
	// 241: v_mov_b32_e32 v21, v10
	if (ex) { v21 = v10; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 242: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 244: v_cmp_le_f32_e32 vcc, 0, v10
	// 245: v_add_f32_sdwa v11, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v11 = U(r0); }
	// 246: v_add_f32_sdwa v10, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v10 = U(r0); }
	// 247: v_cndmask_b32_sdwa v21, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v11))) : v11); }
	m106 = ex && (F(0x00000000u) <= F(v20)); // 248: v_cmp_le_f32_e32 vcc, 0, v20
	// 249: v_cndmask_b32_sdwa v20, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? U((-F(v10))) : v10); }
	ex = m0; // 250: s_mov_b64 exec, s[0:1]
	// 254: image_sample v[10:12], v[7:8], s[8:15], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 257: image_sample v17, v[7:8], s[16:23], s[28:31] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v17 = U(r[1]); } }
	m106 = ex && !(F(v15) <= F(s38)); // 258: v_cmp_nle_f32_sdwa vcc, v15, s38 src0_sel:DWORD src1_sel:DWORD
	// 259: v_interp_p1_f32_e32 v22, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 260: v_fma_f32 v23, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 261: v_interp_p1_f32_e32 v25, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 262: v_fma_f32 v20, 0.5, v20, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v20), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 263: v_fma_mix_f32 v21, 1.0, v9, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v13 >> 16u)))); v21 = U(r0); }
	// 264: image_sample v[7:9], v[7:8], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v22 = iattr(0, 2); // 265: v_interp_p2_f32_e32 v22, v1, attr0.z
	// 266: v_mad_f32 v24, 0x437f0000, v23, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	if (ex) v25 = iattr(0, 0); // 267: v_interp_p2_f32_e32 v25, v1, attr0.x
	// 268: v_mad_f32 v20, 0x437f0000, v20, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 269: v_fma_mix_f32 v23, 1.0, v14, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v13 >> 16u)))); v23 = U(r0); }
	// 270: v_rcp_f32_e32 v22, v22
	if (ex) { v22 = U((1.0 / flush(F(v22)))); }
	// 271: v_interp_p1_f32_e32 v14, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 272: v_fma_f32 v18, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 273: v_fma_mix_f32 v26, v0, v21, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v13 >> 16u))); v26 = U(r0); }
	// 274: v_fma_f32 v0, 0.5, v19, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v19), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v0 = U(cl); }
	// 275: v_cvt_u32_f32_sdwa v21, v20 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v21 = (v21 & 0xff00ffffu) | ((cvt_u32(F(v20)) & 0xffu) << 16u); }
	if (ex) v14 = iattr(0, 1); // 276: v_interp_p2_f32_e32 v14, v1, attr0.y
	// 277: v_cvt_u32_f32_e32 v13, v24
	if (ex) { v13 = cvt_u32(F(v24)); }
	// 278: v_mad_f32 v18, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 279: v_cndmask_b32_e32 v15, 0, v15, vcc
	if (ex) { v15 = (m106 ? v15 : 0x00000000u); }
	// 280: s_load_dword vcc_lo, s[34:35], 0x20
	s106 = ubo(20);
	// 282: v_mul_f32_sdwa v19, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v19 = U(r0); }
	// 283: v_mul_f32_e32 v14, v22, v14
	if (ex) { float r0 = esc_fmul(F(v22), F(v14)); v14 = U(r0); }
	// 284: s_load_dwordx2 vcc, s[36:37], 0x2a8
	s106 = ubo(21);
	s107 = ubo(22);
	// 285: s_load_dwordx2 s[34:35], s[34:35], 0x50
	s34 = ubo(23);
	s35 = ubo(24);
	// 286: v_mac_f32_e64 v26, v23, v1 clamp
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v26); float cl = clamp(r1, 0.0, 1.0); v26 = U(cl); }
	// 287: v_med3_f32 v24, 1.0, v19, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v19), F(0x00000000u)), 0.0, 1.0); v24 = U(cl); }
	// 288: v_mul_f32_e32 v19, v22, v25
	if (ex) { float r0 = esc_fmul(F(v22), F(v25)); v19 = U(r0); }
	// 289: v_lshlrev_b32_sdwa v23, 8, v21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v23 = (((v21 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	s38 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 290: s_bfm_b32 s38, 4, 20
	// 291: v_mad_f32 v20, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 292: v_mad_f32 v22, 0x41700000, v24, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	// 293: v_mad_f32 v24, 0x457ff000, v0, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 294: v_and_or_b32 v13, 0xff, v13, v23
	if (ex) { v13 = ((0x000000ffu & v13) | v23); }
	// 296: v_mul_f32_sdwa v0, s40, s34 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s40), F(s34)); v0 = U(r0); }
	// 297: v_mad_f32 v1, -0.5, v14, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 298: v_mad_f32 v14, 0.5, v19, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 299: v_cvt_u32_f32_e32 v19, v22
	if (ex) { v19 = cvt_u32(F(v22)); }
	// 300: v_cvt_u32_f32_e32 v21, v24
	if (ex) { v21 = cvt_u32(F(v24)); }
	// 302: v_log_f32_sdwa v10, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v10))))); }
	// 303: v_log_f32_sdwa v11, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v11))))); }
	// 304: v_mad_f32 v14, vcc_lo, v2, -v14
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v14)); v14 = U(r1); }
	// 305: v_lshl_or_b32 v13, v19, 16, v13
	if (ex) { v13 = ((v19 << (0x00000010u & 31u)) | v13); }
	// 306: v_and_b32_e32 v19, 0xfff, v21
	if (ex) { v19 = (0x00000fffu & v21); }
	// 307: v_cvt_u32_f32_e32 v2, v20
	if (ex) { v2 = cvt_u32(F(v20)); }
	// 309: v_log_f32_sdwa v20, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v20 = U(log2(flush(abs(F(v7))))); }
	// 310: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 311: v_mad_f32 v1, v3, vcc_hi, -v1
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 312: v_lshl_or_b32 v4, v2, 4, 0x8001
	if (ex) { v4 = ((v2 << (0x00000004u & 31u)) | 0x00008001u); }
	// 313: v_lshlrev_b32_e32 v2, 12, v19
	if (ex) { v2 = (v19 << (0x0000000cu & 31u)); }
	// 314: v_cvt_u32_f32_e32 v19, v18
	if (ex) { v19 = cvt_u32(F(v18)); }
	// 315: v_mul_f32_e32 v20, 0x3ee8ba2e, v20
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v20)); v20 = U(r0); }
	// 316: v_mul_f32_e32 v18, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v18 = U(r0); }
	// 317: v_and_or_b32 v4, 0xff0080f1, v4, s38
	if (ex) { v4 = ((0xff0080f1u & v4) | s38); }
	// 318: v_cvt_pkrtz_f16_f32_e32 v1, v14, v1
	if (ex) { v1 = pkrtz(F(v14), F(v1)); }
	// 319: v_log_f32_sdwa v14, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v9))))); }
	// 320: v_mul_f32_e32 v9, s35, v11
	if (ex) { float r0 = esc_fmul(F(s35), F(v11)); v9 = U(r0); }
	// 321: v_and_or_b32 v2, 0xfff, v19, v2
	if (ex) { v2 = ((0x00000fffu & v19) | v2); }
	// 322: v_mul_f32_e32 v19, s35, v10
	if (ex) { float r0 = esc_fmul(F(s35), F(v10)); v19 = U(r0); }
	// 323: v_exp_f32_e32 v3, v20
	if (ex) { v3 = U(exp2(flush(F(v20)))); }
	// 324: v_mul_f32_e32 v10, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v10 = U(r0); }
	// 325: v_exp_f32_e32 v9, v9
	if (ex) { v9 = U(exp2(flush(F(v9)))); }
	// 326: v_and_b32_e32 v6, 0xf0ffffff, v13
	if (ex) { v6 = (0xf0ffffffu & v13); }
	// 327: v_log_f32_sdwa v13, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v12))))); }
	// 328: v_mad_f32 v12, v17, s39, -v17
	if (ex) { precise float r0 = F(v17) * F(s39); precise float r1 = r0 + (-F(v17)); v12 = U(r1); }
	// 329: v_exp_f32_e32 v11, v19
	if (ex) { v11 = U(exp2(flush(F(v19)))); }
	// 330: v_exp_f32_e32 v10, v10
	if (ex) { v10 = U(exp2(flush(F(v10)))); }
	// 331: v_mul_f32_e32 v3, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v3 = U(r0); }
	// 332: v_mul_f32_e32 v13, s35, v13
	if (ex) { float r0 = esc_fmul(F(s35), F(v13)); v13 = U(r0); }
	// 333: v_mac_f32_e32 v17, v12, v15
	if (ex) { precise float r0 = F(v12) * F(v15); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 334: v_log_f32_sdwa v12, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v8))))); }
	// 335: v_mul_f32_e32 v14, v0, v11
	if (ex) { float r0 = esc_fmul(F(v0), F(v11)); v14 = U(r0); }
	// 336: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 337: v_exp_f32_e32 v11, v13
	if (ex) { v11 = U(exp2(flush(F(v13)))); }
	// 338: v_mul_f32_e32 v13, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v13 = U(r0); }
	// 339: v_mul_f32_e32 v12, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v12 = U(r0); }
	// 340: v_mul_f32_e32 v17, v0, v9
	if (ex) { float r0 = esc_fmul(F(v0), F(v9)); v17 = U(r0); }
	// 341: v_mac_f32_e32 v14, v15, v31
	if (ex) { precise float r0 = F(v15) * F(v31); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 342: v_mul_f32_e32 v0, v0, v11
	if (ex) { float r0 = esc_fmul(F(v0), F(v11)); v0 = U(r0); }
	// 343: v_cvt_pk_u8_f32 v11, v13, 3, 0
	if (ex) { v11 = cvt_pk_u8(F(v13), 0x00000003u, 0x00000000u); }
	// 344: v_exp_f32_e32 v12, v12
	if (ex) { v12 = U(exp2(flush(F(v12)))); }
	// 345: v_mac_f32_e32 v17, v15, v32
	if (ex) { precise float r0 = F(v15) * F(v32); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 346: v_cvt_pk_u8_f32 v18, v18, 3, v4
	if (ex) { v18 = cvt_pk_u8(F(v18), 0x00000003u, v4); }
	// 347: v_mac_f32_e32 v0, v15, v16
	if (ex) { precise float r0 = F(v15) * F(v16); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 348: v_cvt_pk_u8_f32 v8, v10, 2, v11
	if (ex) { v8 = cvt_pk_u8(F(v10), 0x00000002u, v11); }
	// 349: v_mul_f32_e32 v9, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v9 = U(r0); }
	// 350: v_mul_f32_e32 v4, 0x3a83126f, v14
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v14)); v4 = U(r0); }
	// 351: v_mul_f32_e32 v5, 0x3a83126f, v17
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v17)); v5 = U(r0); }
	// 352: v_mul_f32_e32 v10, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v10 = U(r0); }
	// 353: v_cvt_pk_u8_f32 v21, 0x434c0000, 3, v2
	if (ex) { v21 = cvt_pk_u8(F(0x434c0000u), 0x00000003u, v2); }
	// 354: v_cvt_pk_u8_f32 v2, v9, 1, v8
	if (ex) { v2 = cvt_pk_u8(F(v9), 0x00000001u, v8); }
	// 355: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 356: v_cvt_pkrtz_f16_f32_e64 v5, v10, 0
	if (ex) { v5 = pkrtz(F(v10), F(0x00000000u)); }
	// 357: v_cvt_pk_u8_f32 v2, v3, 0, v2
	if (ex) { v2 = cvt_pk_u8(F(v3), 0x00000000u, v2); }
	ex = m32; // 358: s_mov_b64 exec, s[32:33]
	if (ex) mrt0 = uvec4(v2, 0u, 0u, 0u); // 359: exp mrt0 v2, off, off, off vm
	if (ex) mrt1 = uvec4(v21, 0u, 0u, 0u); // 360: exp mrt1 v21, off, off, off
	if (ex) mrt2 = uvec4(v18, 0u, 0u, 0u); // 361: exp mrt2 v18, off, off, off
	if (ex) mrt3 = uvec4(v6, 0u, 0u, 0u); // 362: exp mrt3 v6, off, off, off
	if (ex) mrt4 = uvec4(v1, 0u, 0u, 0u); // 363: exp mrt4 v1, v1, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 364: exp mrt5 v4, v4, v5, v5 done compr
}
