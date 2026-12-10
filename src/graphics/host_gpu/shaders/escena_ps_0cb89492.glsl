// GENERADO por tools/rn/escena/gen.py desde 0cb89492df90bdb2 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 5: s_load_dwordx2 vcc, s[32:33], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 12: s_load_dwordx2 s[20:21], s[16:17], 0x38
	s20 = ubo(2);
	s21 = ubo(3);
	// 13: s_load_dwordx2 s[22:23], s[16:17], 0x20
	s22 = ubo(4);
	s23 = ubo(5);
	s36 = 0x3f733333u; // 14: s_mov_b32 s36, 0x3f733333
	m34 = ex; // 15: s_mov_b64 s[34:35], exec
	ex = esc_exec_vivo(); // 16: s_wqm_b64 exec, exec
	if (ex) v8 = imov(4, 3, 2); // 18: v_interp_mov_f32_e32 v8, p0, attr4.w
	if (ex) v7 = imov(4, 3, 0); // 19: v_interp_mov_f32_e32 v7, p10, attr4.w
	if (ex) v9 = imov(4, 3, 1); // 20: v_interp_mov_f32_e32 v9, p20, attr4.w
	if (ex) v5 = imov(2, 2, 2); // 21: v_interp_mov_f32_e32 v5, p0, attr2.z
	if (ex) v6 = imov(2, 2, 0); // 22: v_interp_mov_f32_e32 v6, p10, attr2.z
	// 23: v_cvt_f32_u32_sdwa v10, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v10 = U(float(((v8 >> 0u) & 0xffffu))); }
	// 24: v_cvt_f32_u32_sdwa v13, v8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v13 = U(float(((v8 >> 16u) & 0xffffu))); }
	// 25: v_cvt_f32_u32_sdwa v8, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v8 = U(float(((v7 >> 0u) & 0xffffu))); }
	// 26: v_cvt_f32_u32_sdwa v12, v7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v12 = U(float(((v7 >> 16u) & 0xffffu))); }
	// 27: v_fma_mix_f32 v14, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v14 = U(r0); }
	// 28: v_mul_f32_e32 v17, 0x37800080, v10
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v10)); v17 = U(r0); }
	// 29: v_mul_f32_e32 v10, 0x37800080, v13
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v13)); v10 = U(r0); }
	// 30: v_cvt_f32_u32_sdwa v7, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v7 = U(float(((v9 >> 16u) & 0xffffu))); }
	// 31: v_fma_mix_f32 v15, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v15 = U(r0); }
	// 32: v_cvt_f32_u32_sdwa v13, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v13 = U(float(((v9 >> 0u) & 0xffffu))); }
	// 33: v_mad_f32 v16, 0x37800080, v8, -v17
	if (ex) { precise float r0 = F(0x37800080u) * F(v8); precise float r1 = r0 + (-F(v17)); v16 = U(r1); }
	if (ex) v9 = imov(2, 3, 2); // 34: v_interp_mov_f32_e32 v9, p0, attr2.w
	if (ex) v6 = imov(4, 1, 0); // 35: v_interp_mov_f32_e32 v6, p10, attr4.y
	// 36: v_fma_mix_f32 v8, v0, v15, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v5)); v8 = U(r0); }
	// 37: v_mad_f32 v13, 0x37800080, v13, -v17
	if (ex) { precise float r0 = F(0x37800080u) * F(v13); precise float r1 = r0 + (-F(v17)); v13 = U(r1); }
	// 38: v_mad_f32 v15, 0x37800080, v12, -v10
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v10)); v15 = U(r1); }
	// 39: v_mad_f32 v12, 0x37800080, v7, -v10
	if (ex) { precise float r0 = F(0x37800080u) * F(v7); precise float r1 = r0 + (-F(v10)); v12 = U(r1); }
	if (ex) v7 = imov(2, 3, 0); // 40: v_interp_mov_f32_e32 v7, p10, attr2.w
	// 41: v_mac_f32_e32 v17, v16, v0
	if (ex) { precise float r0 = F(v16) * F(v0); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 42: v_fma_mix_f32 v16, v0, v14, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v5 >> 16u))); v16 = U(r0); }
	if (ex) v14 = imov(2, 2, 1); // 43: v_interp_mov_f32_e32 v14, p20, attr2.z
	// 44: v_mad_f32 v15, v0, v15, v10
	if (ex) { precise float r0 = F(v0) * F(v15); precise float r1 = r0 + F(v10); v15 = U(r1); }
	if (ex) v10 = imov(2, 3, 1); // 45: v_interp_mov_f32_e32 v10, p20, attr2.w
	// 46: v_mac_f32_e32 v17, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 47: v_mov_b32_e32 v25, 1.0
	if (ex) { v25 = 0x3f800000u; }
	// 48: v_mov_b32_e32 v26, 0x3f4ccccd
	if (ex) { v26 = 0x3f4ccccdu; }
	// 49: v_mac_f32_e32 v15, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 50: v_fma_mix_f32 v12, 1.0, v14, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v5))); v12 = U(r0); }
	// 51: v_fma_mix_f32 v5, 1.0, v14, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v5 >> 16u)))); v5 = U(r0); }
	// 52: v_fma_mix_f32 v11, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v11 = U(r0); }
	// 53: v_fma_mix_f32 v14, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 54: v_mad_f32 v34, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	// 55: v_mac_f32_e32 v8, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 56: v_fma_mix_f32 v12, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v12 = U(r0); }
	// 57: v_mac_f32_e32 v16, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v5 = imov(3, 1, 2); // 58: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 59: v_fma_mix_f32 v18, v0, v14, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v9 >> 16u))); v18 = U(r0); }
	// 60: v_add_f32_e32 v8, vcc_lo, v8
	if (ex) { float r0 = esc_fadd(F(s106), F(v8)); v8 = U(r0); }
	// 61: v_mad_f32 v33, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 62: v_add_f32_e32 v13, vcc_hi, v16
	if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v13 = U(r0); }
	// 63: v_fma_mix_f32 v16, v0, v12, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v9)); v16 = U(r0); }
	// 64: v_fma_mix_f32 v15, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 65: v_sub_f32_e32 v8, vcc_lo, v8
	if (ex) { float r0 = esc_fsub(F(s106), F(v8)); v8 = U(r0); }
	// 66: s_load_dword vcc_lo, s[32:33], 0x2d8
	s106 = ubo(6);
	// 67: v_sub_f32_e32 v7, vcc_hi, v13
	if (ex) { float r0 = esc_fsub(F(s107), F(v13)); v7 = U(r0); }
	// 68: v_mac_f32_e32 v16, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v9 = imov(4, 1, 2); // 69: v_interp_mov_f32_e32 v9, p0, attr4.y
	// 70: v_mul_f32_e32 v13, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v13 = U(r0); }
	if (ex) v10 = imov(4, 1, 1); // 71: v_interp_mov_f32_e32 v10, p20, attr4.y
	if (ex) v12 = imov(4, 2, 0); // 72: v_interp_mov_f32_e32 v12, p10, attr4.z
	// 74: v_add_f32_e32 v11, vcc_lo, v16
	if (ex) { float r0 = esc_fadd(F(s106), F(v16)); v11 = U(r0); }
	// 75: v_fma_mix_f32 v16, 1.0, v6, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 76: v_mad_f32 v17, v7, v7, v13
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v13); v17 = U(r1); }
	// 77: v_fma_mix_f32 v14, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 78: v_cvt_f32_i32_e32 v5, v5
	if (ex) { v5 = U(float(int(v5))); }
	// 79: v_sub_f32_e32 v11, vcc_lo, v11
	if (ex) { float r0 = esc_fsub(F(s106), F(v11)); v11 = U(r0); }
	// 80: s_load_dword vcc_lo, s[16:17], 0x40
	s106 = ubo(7);
	// 81: v_fma_mix_f32 v23, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v23 = U(r0); }
	// 82: v_mac_f32_e32 v18, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 83: v_fma_mix_f32 v15, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v15 = U(r0); }
	// 84: v_mac_f32_e32 v17, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 85: v_fma_mix_f32 v6, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v6 = U(r0); }
	if (ex) v10 = imov(4, 0, 0); // 86: v_interp_mov_f32_e32 v10, p10, attr4.x
	// 87: v_mac_f32_e32 v23, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 88: v_fma_mix_f32 v22, v0, v15, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v9)); v22 = U(r0); }
	if (ex) v9 = imov(4, 2, 2); // 89: v_interp_mov_f32_e32 v9, p0, attr4.z
	// 90: v_rsq_f32_e32 v15, v17
	if (ex) { v15 = U(inversesqrt(flush(F(v17)))); }
	if (ex) v14 = imov(4, 2, 1); // 91: v_interp_mov_f32_e32 v14, p20, attr4.z
	// 92: v_mul_f32_e32 v17, v18, v23
	if (ex) { float r0 = esc_fmul(F(v18), F(v23)); v17 = U(r0); }
	// 93: v_mac_f32_e32 v22, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 94: v_fma_mix_f32 v13, 1.0, v12, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v9))); v13 = U(r0); }
	// 95: v_fma_mix_f32 v16, 1.0, v12, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 96: v_fma_mix_f32 v6, 1.0, v14, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v9))); v6 = U(r0); }
	// 97: v_fma_mix_f32 v14, 1.0, v14, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 99: v_rcp_f32_e32 v35, vcc_lo
	if (ex) { v35 = U((1.0 / flush(F(s106)))); }
	// 100: s_load_dwordx2 vcc, s[18:19], null
	s106 = ubo(8);
	s107 = ubo(9);
	// 102: v_mad_f32 v4, vcc_lo, v4, vcc_hi
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); v4 = U(r1); }
	// 103: v_fma_mix_f32 v24, v0, v13, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v9)); v24 = U(r0); }
	if (ex) v13 = imov(4, 0, 1); // 104: v_interp_mov_f32_e32 v13, p20, attr4.x
	// 105: s_load_dword vcc_hi, s[16:17], 0x14
	s107 = ubo(10);
	// 106: s_load_dword vcc_lo, s[16:17], 0x78
	s106 = ubo(11);
	// 108: v_rcp_f32_e32 v36, vcc_lo
	if (ex) { v36 = U((1.0 / flush(F(s106)))); }
	// 109: v_mac_f32_e32 v24, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 110: v_sub_f32_sdwa v6, 1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	if (ex) v4 = imov(4, 0, 2); // 111: v_interp_mov_f32_e32 v4, p0, attr4.x
	// 112: v_fma_mix_f32 v21, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v21 = U(r0); }
	// 113: v_mul_f32_e32 v9, v15, v8
	if (ex) { float r0 = esc_fmul(F(v15), F(v8)); v9 = U(r0); }
	// 114: v_mul_f32_e32 v8, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v8 = U(r0); }
	// 115: v_mul_f32_e32 v11, v15, v7
	if (ex) { float r0 = esc_fmul(F(v15), F(v7)); v11 = U(r0); }
	// 116: v_fma_mix_f32 v15, 1.0, v10, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v4 >> 16u)))); v15 = U(r0); }
	// 117: v_fma_mix_f32 v10, 1.0, v10, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v4))); v10 = U(r0); }
	// 118: v_mul_f32_e32 v16, v22, v9
	if (ex) { float r0 = esc_fmul(F(v22), F(v9)); v16 = U(r0); }
	// 119: v_mul_f32_e32 v7, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v7 = U(r0); }
	// 120: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 121: v_fma_mix_f32 v20, v0, v15, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v4 >> 16u))); v20 = U(r0); }
	// 122: v_fma_mix_f32 v19, v0, v10, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v4)); v19 = U(r0); }
	// 123: v_mad_f32 v12, v23, v11, v16
	if (ex) { precise float r0 = F(v23) * F(v11); precise float r1 = r0 + F(v16); v12 = U(r1); }
	// 124: v_mul_f32_sdwa v10, -s23, v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(s23)), F(v6)); v10 = U(r0); }
	// 125: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 126: v_mov_b32_e32 v32, 1.0
	if (ex) { v32 = 0x3f800000u; }
	// 127: v_mac_f32_e32 v21, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 128: v_fma_mix_f32 v14, 1.0, v13, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v4))); v14 = U(r0); }
	// 129: v_fma_mix_f32 v13, 1.0, v13, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v4 >> 16u)))); v13 = U(r0); }
	// 130: v_interp_p1_f32_e32 v4, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 131: v_mac_f32_e32 v12, v8, v24
	if (ex) { precise float r0 = F(v8) * F(v24); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 132: v_mac_f32_e32 v19, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 133: v_mac_f32_e32 v20, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v4 = iattr(0, 0); // 134: v_interp_p2_f32_e32 v4, v1, attr0.x
	// 135: v_mul_f32_e32 v15, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v15 = U(r0); }
	// 136: v_mac_f32_e64 v17, -v19, v22
	if (ex) { precise float r0 = (-F(v19)) * F(v22); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 137: v_mul_f32_e32 v16, v20, v22
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); v16 = U(r0); }
	// 138: v_mul_f32_e32 v13, v19, v24
	if (ex) { float r0 = esc_fmul(F(v19), F(v24)); v13 = U(r0); }
	// 139: v_mad_f32 v14, v19, v11, v7
	if (ex) { precise float r0 = F(v19) * F(v11); precise float r1 = r0 + F(v7); v14 = U(r1); }
	// 140: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 141: v_mul_f32_e32 v27, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v27 = U(r0); }
	// 142: v_mac_f32_e64 v16, -v18, v24
	if (ex) { precise float r0 = (-F(v18)) * F(v24); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 143: v_mac_f32_e64 v13, -v20, v23
	if (ex) { precise float r0 = (-F(v20)) * F(v23); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 144: v_mac_f32_e32 v14, v8, v20
	if (ex) { precise float r0 = F(v8) * F(v20); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 145: v_mul_f32_e32 v28, v5, v16
	if (ex) { float r0 = esc_fmul(F(v5), F(v16)); v28 = U(r0); }
	// 146: v_mul_f32_e32 v29, v5, v13
	if (ex) { float r0 = esc_fmul(F(v5), F(v13)); v29 = U(r0); }
	// 147: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 148: v_mul_f32_e32 v13, s21, v6
	if (ex) { float r0 = esc_fmul(F(s21), F(v6)); v13 = U(r0); }
	// 149: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 150: v_mul_f32_e32 v37, v29, v9
	if (ex) { float r0 = esc_fmul(F(v29), F(v9)); v37 = U(r0); }
	if (ex) v5 = iattr(0, 1); // 151: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 152: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 153: v_mac_f32_e32 v37, v11, v28
	if (ex) { precise float r0 = F(v11) * F(v28); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 154: image_sample v16, v[4:5], s[0:7], s[24:27] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v4), F(v5))); if (ex) { v16 = U(r[2]); } }
	// 155: image_sample v17, v[4:5], s[8:15], s[24:27] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v4), F(v5))); if (ex) { v17 = U(r[2]); } }
	// 156: v_mac_f32_e32 v37, v8, v27
	if (ex) { precise float r0 = F(v8) * F(v27); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 157: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 158: v_mad_f32 v11, v37, v37, v15
	if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v15); v11 = U(r1); }
	// 159: v_mac_f32_e32 v11, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 160: v_rsq_f32_e32 v14, v11
	if (ex) { v14 = U(inversesqrt(flush(F(v11)))); }
	// 161: v_mul_f32_e32 v12, v14, v12
	if (ex) { float r0 = esc_fmul(F(v14), F(v12)); v12 = U(r0); }
	// 163: v_subrev_f32_e32 v15, s22, v16
	if (ex) { float r0 = esc_fsub(F(v16), F(s22)); v15 = U(r0); }
	// 165: v_subrev_f32_e32 v17, s20, v17
	if (ex) { float r0 = esc_fsub(F(v17), F(s20)); v17 = U(r0); }
	// 166: v_sub_f32_e32 v16, v16, v34
	if (ex) { float r0 = esc_fsub(F(v16), F(v34)); v16 = U(r0); }
	// 167: v_mul_f32_e32 v10, v10, v15
	if (ex) { float r0 = esc_fmul(F(v10), F(v15)); v10 = U(r0); }
	// 168: v_mul_f32_sdwa v11, v13, v17 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v13), F(v17)); float om = esc_fmul(r0, 2.0); v11 = U(om); }
	// 169: v_mul_f32_sdwa v15, v35, v16 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v16)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 170: v_mad_f32 v10, 2.0, v10, v11
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 171: v_mac_f32_e64 v11, v10, -v15
	if (ex) { precise float r0 = F(v10) * (-F(v15)); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 172: v_mul_f32_sdwa v10, vcc_hi, v11 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v11)); float om = esc_fmul(r0, 0.5); v10 = U(om); }
	// 173: v_mad_f32 v16, v12, v10, v4
	if (ex) { precise float r0 = F(v12) * F(v10); precise float r1 = r0 + F(v4); v16 = U(r1); }
	// 174: v_mul_f32_sdwa v4, v14, -v10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v14), (-F(v10))); v4 = U(r0); }
	// 175: v_mad_f32 v17, v4, v37, v5
	if (ex) { precise float r0 = F(v4) * F(v37); precise float r1 = r0 + F(v5); v17 = U(r1); }
	// 176: image_sample v[10:12], v[16:17], s[8:15], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v16), F(v17))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 177: image_sample v[13:15], v[16:17], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v16), F(v17))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 179: v_sub_f32_e32 v5, v15, v34
	if (ex) { float r0 = esc_fsub(F(v15), F(v34)); v5 = U(r0); }
	// 180: v_sub_f32_e32 v12, v12, v15
	if (ex) { float r0 = esc_fsub(F(v12), F(v15)); v12 = U(r0); }
	// 181: v_sub_f32_e32 v15, v15, v33
	if (ex) { float r0 = esc_fsub(F(v15), F(v33)); v15 = U(r0); }
	// 182: v_mad_f32 v4, -v35, v5, 1.0 clamp
	if (ex) { precise float r0 = (-F(v35)) * F(v5); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v4 = U(cl); }
	// 183: v_mul_f32_e32 v37, v35, v5
	if (ex) { float r0 = esc_fmul(F(v35), F(v5)); v37 = U(r0); }
	// 184: v_mac_f32_e32 v15, v12, v4
	if (ex) { precise float r0 = F(v12) * F(v4); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 185: v_mul_f32_e32 v34, v36, v15
	if (ex) { float r0 = esc_fmul(F(v36), F(v15)); v34 = U(r0); }
	// 186: v_mad_f32 v5, -v36, v15, 1.0 clamp
	if (ex) { precise float r0 = (-F(v36)) * F(v15); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v5 = U(cl); }
	m106 = ex && !(F(v34) >= F(s36)); // 187: v_cmp_nge_f32_sdwa vcc, v34, s36 src0_sel:DWORD src1_sel:DWORD
	// 188: v_cndmask_b32_e32 v33, 0, v5, vcc
	if (ex) { v33 = (m106 ? v5 : 0x00000000u); }
	m106 = ex && !(F(v37) >= F(s36)); // 189: v_cmp_nge_f32_sdwa vcc, v37, s36 src0_sel:DWORD src1_sel:DWORD
	// 190: v_cndmask_b32_e32 v4, 0, v4, vcc
	if (ex) { v4 = (m106 ? v4 : 0x00000000u); }
	m106 = ex && !(F(v4) >= F(s36)); // 191: v_cmp_nge_f32_sdwa vcc, v4, s36 src0_sel:DWORD src1_sel:DWORD
	// 192: v_cndmask_b32_e32 v35, 1.0, v4, vcc
	if (ex) { v35 = (m106 ? v4 : 0x3f800000u); }
	m106 = ex; // 193: s_mov_b64 vcc, exec
	ex = ex && (F(0x3f733333u) > F(v4)); // 194: v_cmpx_gt_f32_e32 0x3f733333, v4
	// 198: image_sample v[7:9], v[16:17], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v16), F(v17))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 201: image_sample v[4:6], v[16:17], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v16), F(v17))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 202: v_mov_b32_e32 v25, v14
	if (ex) { v25 = v14; }
	// 203: v_mov_b32_e32 v26, v13
	if (ex) { v26 = v13; }
	// 205: v_mad_f32 v30, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 206: v_mad_f32 v31, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v31 = U(r1); }
	// 207: v_mul_f32_e32 v4, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v4 = U(r0); }
	// 208: v_mac_f32_e32 v4, v31, v31
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 209: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 210: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 211: v_sqrt_f32_e32 v32, v4
	if (ex) { v32 = U(sqrt(flush(F(v4)))); }
	ex = m106; // 212: s_mov_b64 exec, vcc
	// 213: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 214: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 215: v_mov_b32_e32 v5, 0x3f4ccccd
	if (ex) { v5 = 0x3f4ccccdu; }
	// 216: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 217: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 218: v_mov_b32_e32 v39, 1.0
	if (ex) { v39 = 0x3f800000u; }
	// 219: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 220: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 221: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	ex = ex && (F(0x3f733333u) > F(v37)); // 222: v_cmpx_gt_f32_e32 0x3f733333, v37
	// 226: image_sample v[13:15], v[16:17], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 228: v_mov_b32_e32 v4, v11
	if (ex) { v4 = v11; }
	// 229: v_mov_b32_e32 v5, v10
	if (ex) { v5 = v10; }
	// 231: image_sample v[10:12], v[16:17], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v16), F(v17))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 233: v_mad_f32 v36, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 234: v_mad_f32 v38, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 235: v_mul_f32_e32 v10, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v10 = U(r0); }
	// 236: v_mac_f32_e32 v10, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 237: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 238: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 239: v_sqrt_f32_e32 v39, v10
	if (ex) { v39 = U(sqrt(flush(F(v10)))); }
	ex = m106; // 240: s_mov_b64 exec, vcc
	m36 = m106; // 241: s_mov_b64 s[36:37], vcc
	// 242: v_sub_f32_e32 v36, v36, v30
	if (ex) { float r0 = esc_fsub(F(v36), F(v30)); v36 = U(r0); }
	// 243: v_sub_f32_e32 v37, v38, v31
	if (ex) { float r0 = esc_fsub(F(v38), F(v31)); v37 = U(r0); }
	// 244: v_sub_f32_e32 v38, v39, v32
	if (ex) { float r0 = esc_fsub(F(v39), F(v32)); v38 = U(r0); }
	// 245: v_sub_f32_e32 v4, v4, v25
	if (ex) { float r0 = esc_fsub(F(v4), F(v25)); v4 = U(r0); }
	// 246: v_sub_f32_e32 v11, v13, v7
	if (ex) { float r0 = esc_fsub(F(v13), F(v7)); v11 = U(r0); }
	// 247: v_mad_f32 v13, v35, v36, v30
	if (ex) { precise float r0 = F(v35) * F(v36); precise float r1 = r0 + F(v30); v13 = U(r1); }
	// 248: v_mad_f32 v36, v35, v37, v31
	if (ex) { precise float r0 = F(v35) * F(v37); precise float r1 = r0 + F(v31); v36 = U(r1); }
	// 249: v_mac_f32_e32 v32, v38, v35
	if (ex) { precise float r0 = F(v38) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 250: v_sub_f32_e32 v10, v14, v8
	if (ex) { float r0 = esc_fsub(F(v14), F(v8)); v10 = U(r0); }
	// 251: v_sub_f32_e32 v30, v15, v9
	if (ex) { float r0 = esc_fsub(F(v15), F(v9)); v30 = U(r0); }
	// 252: v_sub_f32_e32 v5, v5, v26
	if (ex) { float r0 = esc_fsub(F(v5), F(v26)); v5 = U(r0); }
	// 253: v_mad_f32 v39, v35, v11, v7
	if (ex) { precise float r0 = F(v35) * F(v11); precise float r1 = r0 + F(v7); v39 = U(r1); }
	// 254: v_mul_f32_e32 v7, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v7 = U(r0); }
	// 255: v_mad_f32 v38, v35, v10, v8
	if (ex) { precise float r0 = F(v35) * F(v10); precise float r1 = r0 + F(v8); v38 = U(r1); }
	// 256: v_sub_f32_e32 v8, v12, v6
	if (ex) { float r0 = esc_fsub(F(v12), F(v6)); v8 = U(r0); }
	// 257: v_mad_f32 v30, v35, v30, v9
	if (ex) { precise float r0 = F(v35) * F(v30); precise float r1 = r0 + F(v9); v30 = U(r1); }
	// 258: v_mad_f32 v31, v35, v4, v25
	if (ex) { precise float r0 = F(v35) * F(v4); precise float r1 = r0 + F(v25); v31 = U(r1); }
	// 259: v_mac_f32_e32 v7, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 260: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 261: v_mad_f32 v25, v35, v8, v6
	if (ex) { precise float r0 = F(v35) * F(v8); precise float r1 = r0 + F(v6); v25 = U(r1); }
	// 262: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 263: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 264: v_mad_f32 v4, v32, v32, v7
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v7); v4 = U(r1); }
	// 265: v_mov_b32_e32 v7, 0
	if (ex) { v7 = 0x00000000u; }
	// 266: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 267: v_mov_b32_e32 v37, 1.0
	if (ex) { v37 = 0x3f800000u; }
	// 268: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 269: v_rsq_f32_e32 v12, v4
	if (ex) { v12 = U(inversesqrt(flush(F(v4)))); }
	// 270: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 271: v_mac_f32_e32 v26, v5, v35
	if (ex) { precise float r0 = F(v5) * F(v35); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 272: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 273: v_mul_f32_e32 v35, v12, v13
	if (ex) { float r0 = esc_fmul(F(v12), F(v13)); v35 = U(r0); }
	// 274: v_mul_f32_e32 v36, v12, v36
	if (ex) { float r0 = esc_fmul(F(v12), F(v36)); v36 = U(r0); }
	// 275: v_mul_f32_e32 v32, v12, v32
	if (ex) { float r0 = esc_fmul(F(v12), F(v32)); v32 = U(r0); }
	ex = ex && (F(0x3f733333u) > F(v34)); // 276: v_cmpx_gt_f32_e32 0x3f733333, v34
	// 278: s_load_dwordx2 vcc, s[16:17], 0x70
	s106 = ubo(12);
	s107 = ubo(13);
	// 279: s_load_dwordx2 s[0:1], s[16:17], 0x7c
	s0 = ubo(14);
	s1 = ubo(15);
	// 281: v_mad_f32 v12, s0, v16, vcc_lo
	if (ex) { precise float r0 = F(s0) * F(v16); precise float r1 = r0 + F(s106); v12 = U(r1); }
	// 282: v_mad_f32 v13, s1, v17, vcc_hi
	if (ex) { precise float r0 = F(s1) * F(v17); precise float r1 = r0 + F(s107); v13 = U(r1); }
	// 286: image_sample v[7:9], v[12:13], s[48:55], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 287: image_sample v[10:11], v[12:13], s[16:23], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 288: image_sample v[4:6], v[12:13], s[40:47], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 290: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 291: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 292: v_mul_f32_e32 v12, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v12 = U(r0); }
	// 293: v_mac_f32_e32 v12, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 294: v_sub_f32_e32 v12, 1.0, v12
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v12)); v12 = U(r0); }
	// 295: v_max_f32_e32 v12, 0, v12
	if (ex) { v12 = U(fmax_e(F(0x00000000u), F(v12))); }
	// 296: v_sqrt_f32_e32 v37, v12
	if (ex) { v37 = U(sqrt(flush(F(v12)))); }
	ex = m36; // 297: s_mov_b64 exec, s[36:37]
	// 298: s_load_dwordx2 vcc, s[32:33], 0x2a8
	s106 = ubo(16);
	s107 = ubo(17);
	// 299: v_sub_f32_e32 v12, v7, v35
	if (ex) { float r0 = esc_fsub(F(v7), F(v35)); v12 = U(r0); }
	// 300: v_sub_f32_e32 v13, v8, v36
	if (ex) { float r0 = esc_fsub(F(v8), F(v36)); v13 = U(r0); }
	// 301: v_sub_f32_e32 v16, v37, v32
	if (ex) { float r0 = esc_fsub(F(v37), F(v32)); v16 = U(r0); }
	// 302: v_interp_p1_f32_e32 v14, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 304: v_mad_f32 v7, v11, v31, -v31
	if (ex) { precise float r0 = F(v11) * F(v31); precise float r1 = r0 + (-F(v31)); v7 = U(r1); }
	// 305: v_mac_f32_e32 v35, v12, v33
	if (ex) { precise float r0 = F(v12) * F(v33); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 306: v_mac_f32_e32 v36, v13, v33
	if (ex) { precise float r0 = F(v13) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 307: v_mac_f32_e32 v32, v16, v33
	if (ex) { precise float r0 = F(v16) * F(v33); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 308: v_sub_f32_e32 v13, v9, v25
	if (ex) { float r0 = esc_fsub(F(v9), F(v25)); v13 = U(r0); }
	if (ex) v14 = iattr(1, 0); // 309: v_interp_p2_f32_e32 v14, v1, attr1.x
	// 310: v_mul_f32_e32 v15, v35, v35
	if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v15 = U(r0); }
	// 312: v_sub_f32_e32 v16, v5, v38
	if (ex) { float r0 = esc_fsub(F(v5), F(v38)); v16 = U(r0); }
	// 313: v_sub_f32_e32 v17, v6, v30
	if (ex) { float r0 = esc_fsub(F(v6), F(v30)); v17 = U(r0); }
	// 314: v_sub_f32_e32 v8, v10, v26
	if (ex) { float r0 = esc_fsub(F(v10), F(v26)); v8 = U(r0); }
	// 315: v_rcp_f32_e32 v14, v14
	if (ex) { v14 = U((1.0 / flush(F(v14)))); }
	// 316: v_mac_f32_e32 v15, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 317: v_mac_f32_e32 v38, v16, v33
	if (ex) { precise float r0 = F(v16) * F(v33); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 318: v_mac_f32_e32 v30, v17, v33
	if (ex) { precise float r0 = F(v17) * F(v33); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 319: v_mac_f32_e32 v25, v13, v33
	if (ex) { precise float r0 = F(v13) * F(v33); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 320: v_interp_p1_f32_e32 v13, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 321: v_interp_p1_f32_e32 v0, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 322: v_mac_f32_e32 v15, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 323: v_mac_f32_e32 v26, v8, v33
	if (ex) { precise float r0 = F(v8) * F(v33); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 324: v_mac_f32_e32 v31, v7, v33
	if (ex) { precise float r0 = F(v7) * F(v33); precise float r1 = r0 + F(v31); v31 = U(r1); }
	if (ex) v13 = iattr(0, 3); // 325: v_interp_p2_f32_e32 v13, v1, attr0.w
	if (ex) v0 = iattr(0, 2); // 326: v_interp_p2_f32_e32 v0, v1, attr0.z
	// 327: v_rsq_f32_e32 v1, v15
	if (ex) { v1 = U(inversesqrt(flush(F(v15)))); }
	// 328: v_sub_f32_e32 v7, v4, v39
	if (ex) { float r0 = esc_fsub(F(v4), F(v39)); v7 = U(r0); }
	// 329: v_mul_f32_e32 v13, v14, v13
	if (ex) { float r0 = esc_fmul(F(v14), F(v13)); v13 = U(r0); }
	// 330: v_mul_f32_e32 v14, v14, v0
	if (ex) { float r0 = esc_fmul(F(v14), F(v0)); v14 = U(r0); }
	// 331: v_mul_f32_e32 v0, v1, v35
	if (ex) { float r0 = esc_fmul(F(v1), F(v35)); v0 = U(r0); }
	// 332: v_mul_f32_e32 v11, v1, v36
	if (ex) { float r0 = esc_fmul(F(v1), F(v36)); v11 = U(r0); }
	// 333: v_mul_f32_e32 v10, v1, v32
	if (ex) { float r0 = esc_fmul(F(v1), F(v32)); v10 = U(r0); }
	// 334: v_mad_f32 v16, -0.5, v13, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v13); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 335: v_mad_f32 v1, 0.5, v14, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 336: v_mul_f32_e32 v4, v22, v0
	if (ex) { float r0 = esc_fmul(F(v22), F(v0)); v4 = U(r0); }
	// 337: v_mul_f32_e32 v5, v24, v0
	if (ex) { float r0 = esc_fmul(F(v24), F(v0)); v5 = U(r0); }
	// 338: v_mul_f32_e32 v0, v23, v0
	if (ex) { float r0 = esc_fmul(F(v23), F(v0)); v0 = U(r0); }
	// 340: v_mad_f32 v16, v3, vcc_hi, -v16
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 341: v_mad_f32 v1, vcc_lo, v2, -v1
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 342: v_mac_f32_e32 v4, v11, v29
	if (ex) { precise float r0 = F(v11) * F(v29); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 343: v_mac_f32_e32 v5, v11, v27
	if (ex) { precise float r0 = F(v11) * F(v27); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 344: v_mac_f32_e32 v0, v11, v28
	if (ex) { precise float r0 = F(v11) * F(v28); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 345: v_mac_f32_e32 v39, v7, v33
	if (ex) { precise float r0 = F(v7) * F(v33); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 346: v_mac_f32_e32 v4, v10, v18
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 347: v_mac_f32_e32 v5, v10, v20
	if (ex) { precise float r0 = F(v10) * F(v20); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 348: v_mac_f32_e32 v0, v10, v19
	if (ex) { precise float r0 = F(v10) * F(v19); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 349: v_mul_f32_e32 v11, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v11 = U(r0); }
	// 350: v_mac_f32_e32 v11, v0, v0
	if (ex) { precise float r0 = F(v0) * F(v0); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 351: v_mac_f32_e32 v11, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 352: v_rsq_f32_e32 v13, v11
	if (ex) { v13 = U(inversesqrt(flush(F(v11)))); }
	// 353: v_mul_f32_e32 v11, v13, v4
	if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v11 = U(r0); }
	// 354: v_mul_f32_e32 v12, v13, v5
	if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v12 = U(r0); }
	// 355: v_mul_f32_e32 v3, v13, v0
	if (ex) { float r0 = esc_fmul(F(v13), F(v0)); v3 = U(r0); }
	// 356: v_mad_f32 v0, |v13|, |v0|, |v11|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v0)); precise float r1 = r0 + abs(F(v11)); v0 = U(r1); }
	// 357: v_mac_f32_e64 v0, |v5|, |v13|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v13)); precise float r1 = r0 + F(v0); v0 = U(r1); }
	// 358: v_rcp_f32_e32 v2, v0
	if (ex) { v2 = U((1.0 / flush(F(v0)))); }
	// 359: v_mul_f32_e32 v10, v2, v12
	if (ex) { float r0 = esc_fmul(F(v2), F(v12)); v10 = U(r0); }
	// 360: v_mul_f32_e32 v11, v2, v11
	if (ex) { float r0 = esc_fmul(F(v2), F(v11)); v11 = U(r0); }
	// 361: v_mul_f32_e32 v3, v2, v3
	if (ex) { float r0 = esc_fmul(F(v2), F(v3)); v3 = U(r0); }
	// 362: v_mov_b32_e32 v2, v11
	if (ex) { v2 = v11; }
	ex = ex && !(F(v10) >= F(0x00000000u)); // 363: v_cmpx_nge_f32_sdwa v10, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 365: v_cmp_le_f32_e32 vcc, 0, v11
	// 366: v_add_f32_sdwa v2, -1.0, |v3| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v3))); v2 = U(r0); }
	// 367: v_add_f32_sdwa v10, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v10 = U(r0); }
	// 368: v_cndmask_b32_sdwa v2, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v2 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v3)); // 369: v_cmp_le_f32_e32 vcc, 0, v3
	// 370: v_cndmask_b32_sdwa v3, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v3 = (m106 ? U((-F(v10))) : v10); }
	ex = m36; // 371: s_mov_b64 exec, s[36:37]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 372: s_bfm_b32 vcc_lo, 4, 20
	// 373: v_fma_f32 v11, 0.5, v3, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v3), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 374: v_log_f32_sdwa v9, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v30))))); }
	// 375: v_log_f32_sdwa v10, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v38))))); }
	// 376: v_max_f32_sdwa v8, 0, v21 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v21)), 0.0, 1.0); v8 = U(cl); }
	// 377: v_add_f32_sdwa v3, |v18|, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v18)), abs(F(v19))); v3 = U(r0); }
	// 378: v_mad_f32 v11, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 379: v_mul_f32_e32 v12, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v12 = U(r0); }
	// 380: v_fma_f32 v9, 0.5, v2, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v2), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 381: v_mul_f32_e32 v2, 0x437f0000, v31
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v31)); v2 = U(r0); }
	// 382: v_mul_f32_e32 v6, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v6 = U(r0); }
	// 383: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 384: v_exp_f32_e32 v12, v12
	if (ex) { v12 = U(exp2(flush(F(v12)))); }
	// 385: v_log_f32_sdwa v7, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v39))))); }
	// 386: v_mad_f32 v8, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 387: v_add_f32_sdwa v10, v3, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v3), abs(F(v20))); v10 = U(r0); }
	// 388: v_and_b32_e32 v11, 0xfff, v11
	if (ex) { v11 = (0x00000fffu & v11); }
	// 389: v_mad_f32 v9, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 390: v_mul_f32_e32 v3, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v3 = U(r0); }
	// 391: v_cvt_pk_u8_f32 v12, v2, 3, 0
	if (ex) { v12 = cvt_pk_u8(F(v2), 0x00000003u, 0x00000000u); }
	// 392: v_exp_f32_e32 v13, v6
	if (ex) { v13 = U(exp2(flush(F(v6)))); }
	// 393: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 394: v_cvt_u32_f32_e32 v8, v8
	if (ex) { v8 = cvt_u32(F(v8)); }
	// 395: v_rcp_f32_e32 v2, v10
	if (ex) { v2 = U((1.0 / flush(F(v10)))); }
	// 396: v_lshlrev_b32_e32 v6, 12, v11
	if (ex) { v6 = (v11 << (0x0000000cu & 31u)); }
	// 397: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 398: v_max_f32_sdwa v5, 0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v26)), 0.0, 1.0); v5 = U(cl); }
	// 399: v_cvt_pk_u8_f32 v10, v3, 2, v12
	if (ex) { v10 = cvt_pk_u8(F(v3), 0x00000002u, v12); }
	// 400: v_mul_f32_e32 v11, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v11 = U(r0); }
	// 401: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 402: v_lshl_or_b32 v8, v8, 4, 0x8001
	if (ex) { v8 = ((v8 << (0x00000004u & 31u)) | 0x00008001u); }
	// 403: v_max_f32_sdwa v4, 0, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v25)), 0.0, 1.0); v4 = U(cl); }
	// 404: v_mul_f32_e32 v3, v2, v20
	if (ex) { float r0 = esc_fmul(F(v2), F(v20)); v3 = U(r0); }
	// 405: v_and_or_b32 v6, 0xfff, v9, v6
	if (ex) { v6 = ((0x00000fffu & v9) | v6); }
	// 406: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 407: v_cvt_pk_u8_f32 v9, v11, 1, v10
	if (ex) { v9 = cvt_pk_u8(F(v11), 0x00000001u, v10); }
	// 408: v_mul_f32_e32 v10, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v10 = U(r0); }
	// 409: v_and_or_b32 v8, 0xff0080f1, v8, vcc_lo
	if (ex) { v8 = ((0xff0080f1u & v8) | s106); }
	// 410: v_mul_f32_e32 v11, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v11 = U(r0); }
	// 411: v_mul_f32_e32 v7, v2, v18
	if (ex) { float r0 = esc_fmul(F(v2), F(v18)); v7 = U(r0); }
	// 412: v_cvt_pk_u8_f32 v4, v5, 3, v6
	if (ex) { v4 = cvt_pk_u8(F(v5), 0x00000003u, v6); }
	// 413: v_cvt_pk_u8_f32 v5, v10, 0, v9
	if (ex) { v5 = cvt_pk_u8(F(v10), 0x00000000u, v9); }
	// 414: v_mul_f32_e32 v6, v2, v19
	if (ex) { float r0 = esc_fmul(F(v2), F(v19)); v6 = U(r0); }
	// 415: v_cvt_pk_u8_f32 v2, v11, 3, v8
	if (ex) { v2 = cvt_pk_u8(F(v11), 0x00000003u, v8); }
	// 416: v_mov_b32_e32 v8, v7
	if (ex) { v8 = v7; }
	ex = ex && !(F(v3) >= F(0x00000000u)); // 417: v_cmpx_nge_f32_sdwa v3, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 419: v_cmp_le_f32_e32 vcc, 0, v7
	// 420: v_add_f32_sdwa v3, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v3 = U(r0); }
	// 421: v_cndmask_b32_sdwa v8, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v3))) : v3); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 422: v_cmp_le_f32_e32 vcc, 0, v6
	// 423: v_add_f32_sdwa v3, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v3 = U(r0); }
	// 424: v_cndmask_b32_sdwa v6, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v3))) : v3); }
	ex = m36; // 425: s_mov_b64 exec, s[36:37]
	// 426: v_fma_f32 v3, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 427: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 428: v_cvt_pkrtz_f16_f32_e32 v0, v1, v16
	if (ex) { v0 = pkrtz(F(v1), F(v16)); }
	// 429: v_mad_f32 v1, 0x437f0000, v3, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v3); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 430: v_mad_f32 v3, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 431: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 432: v_cvt_u32_f32_e32 v3, v3
	if (ex) { v3 = cvt_u32(F(v3)); }
	// 433: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 434: v_and_or_b32 v1, 0xff, v3, v1
	if (ex) { v1 = ((0x000000ffu & v3) | v1); }
	ex = m34; // 435: s_mov_b64 exec, s[34:35]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 436: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 437: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 438: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 439: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 440: exp mrt4 v0, v0, off, off done compr
}
