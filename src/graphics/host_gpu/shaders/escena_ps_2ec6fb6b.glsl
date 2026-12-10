// GENERADO por tools/rn/escena/gen.py desde 2ec6fb6b79e0fd33 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 5: s_load_dwordx2 vcc, s[16:17], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 8: s_load_dwordx2 s[38:39], s[36:37], 0x40
	s38 = ubo(2);
	s39 = ubo(3);
	// 10: s_load_dwordx4 s[32:35], s[36:37], 0x30
	s32 = ubo(4);
	s33 = ubo(5);
	s34 = ubo(6);
	s35 = ubo(7);
	m42 = ex; // 15: s_mov_b64 s[42:43], exec
	ex = esc_exec_vivo(); // 16: s_wqm_b64 exec, exec
	if (ex) v8 = imov(2, 3, 2); // 17: v_interp_mov_f32_e32 v8, p0, attr2.w
	if (ex) v5 = imov(2, 3, 0); // 18: v_interp_mov_f32_e32 v5, p10, attr2.w
	if (ex) v15 = imov(2, 3, 1); // 19: v_interp_mov_f32_e32 v15, p20, attr2.w
	if (ex) v7 = imov(4, 0, 2); // 20: v_interp_mov_f32_e32 v7, p0, attr4.x
	if (ex) v6 = imov(4, 0, 0); // 21: v_interp_mov_f32_e32 v6, p10, attr4.x
	if (ex) v17 = imov(4, 0, 1); // 22: v_interp_mov_f32_e32 v17, p20, attr4.x
	// 23: v_fma_mix_f32 v11, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v11 = U(r0); }
	// 24: v_fma_mix_f32 v16, 1.0, v15, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v8))); v16 = U(r0); }
	// 25: v_fma_mix_f32 v9, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v9 = U(r0); }
	if (ex) v10 = imov(4, 1, 0); // 26: v_interp_mov_f32_e32 v10, p10, attr4.y
	// 27: v_fma_mix_f32 v5, 1.0, v6, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v7 >> 16u)))); v5 = U(r0); }
	// 28: v_fma_mix_f32 v20, v0, v11, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v8)); v20 = U(r0); }
	if (ex) v11 = imov(4, 1, 1); // 29: v_interp_mov_f32_e32 v11, p20, attr4.y
	if (ex) v25 = imov(3, 1, 2); // 30: v_interp_mov_f32_e32 v25, p0, attr3.y
	// 31: v_fma_mix_f32 v19, 1.0, v15, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v8 >> 16u)))); v19 = U(r0); }
	if (ex) v15 = imov(4, 1, 2); // 32: v_interp_mov_f32_e32 v15, p0, attr4.y
	// 33: v_mac_f32_e32 v20, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 34: v_fma_mix_f32 v18, 1.0, v6, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v7))); v18 = U(r0); }
	if (ex) v6 = imov(4, 2, 2); // 35: v_interp_mov_f32_e32 v6, p0, attr4.z
	if (ex) v12 = imov(4, 3, 2); // 36: v_interp_mov_f32_e32 v12, p0, attr4.w
	// 37: v_fma_mix_f32 v14, 1.0, v10, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v15))); v14 = U(r0); }
	// 38: v_fma_mix_f32 v10, 1.0, v10, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v15 >> 16u)))); v10 = U(r0); }
	// 39: v_fma_mix_f32 v24, v0, v18, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v7)); v24 = U(r0); }
	// 40: v_fma_mix_f32 v23, v0, v9, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v8 >> 16u))); v23 = U(r0); }
	// 41: v_fma_mix_f32 v9, 1.0, v17, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	// 42: v_fma_mix_f32 v8, v0, v5, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v7 >> 16u))); v8 = U(r0); }
	// 43: v_fma_mix_f32 v18, v0, v10, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v15 >> 16u))); v18 = U(r0); }
	if (ex) v10 = imov(4, 2, 1); // 44: v_interp_mov_f32_e32 v10, p20, attr4.z
	if (ex) v13 = imov(4, 3, 1); // 45: v_interp_mov_f32_e32 v13, p20, attr4.w
	// 46: v_fma_mix_f32 v16, 1.0, v11, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v15 >> 16u)))); v16 = U(r0); }
	// 47: v_fma_mix_f32 v11, 1.0, v11, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v15))); v11 = U(r0); }
	// 48: v_mac_f32_e32 v23, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 49: v_fma_mix_f32 v19, 1.0, v17, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v7))); v19 = U(r0); }
	// 50: v_mad_f32 v17, v1, v9, v8
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v8); v17 = U(r1); }
	if (ex) v9 = imov(4, 2, 0); // 51: v_interp_mov_f32_e32 v9, p10, attr4.z
	// 52: v_mad_f32 v16, v1, v16, v18
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v18); v16 = U(r1); }
	// 53: v_fma_mix_f32 v18, 1.0, v10, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v6))); v18 = U(r0); }
	// 54: v_mac_f32_e32 v24, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 55: v_fma_mix_f32 v19, v0, v14, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v15)); v19 = U(r0); }
	// 56: v_fma_mix_f32 v8, 1.0, v9, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v6))); v8 = U(r0); }
	// 57: v_fma_mix_f32 v9, 1.0, v9, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v6 >> 16u)))); v9 = U(r0); }
	if (ex) v14 = imov(4, 3, 0); // 58: v_interp_mov_f32_e32 v14, p10, attr4.w
	m40 = ex; // 59: s_mov_b64 s[40:41], exec
	// 60: v_mad_f32 v15, v1, v11, v19
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v19); v15 = U(r1); }
	// 61: v_add_f32_e32 v11, vcc_lo, v20
	if (ex) { float r0 = esc_fadd(F(s106), F(v20)); v11 = U(r0); }
	// 62: v_fma_mix_f32 v22, v0, v9, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v6 >> 16u))); v22 = U(r0); }
	// 63: v_fma_mix_f32 v19, 1.0, v10, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v6 >> 16u)))); v19 = U(r0); }
	// 64: v_fma_mix_f32 v21, v0, v8, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v6)); v21 = U(r0); }
	// 65: v_fma_mix_f32 v5, 1.0, v14, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v5 = U(r0); }
	// 66: v_fma_mix_f32 v6, 1.0, v13, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v12))); v6 = U(r0); }
	if (ex) v20 = imov(3, 2, 2); // 67: v_interp_mov_f32_e32 v20, p0, attr3.z
	// 68: v_mad_f32 v19, v1, v19, v22
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v22); v19 = U(r1); }
	// 69: v_mad_f32 v18, v1, v18, v21
	if (ex) { precise float r0 = F(v1) * F(v18); precise float r1 = r0 + F(v21); v18 = U(r1); }
	// 70: v_fma_mix_f32 v22, v0, v5, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v12)); v22 = U(r0); }
	// 71: v_add_f32_e32 v5, vcc_hi, v23
	if (ex) { float r0 = esc_fadd(F(s107), F(v23)); v5 = U(r0); }
	// 72: v_sub_f32_e32 v26, vcc_lo, v11
	if (ex) { float r0 = esc_fsub(F(s106), F(v11)); v26 = U(r0); }
	// 73: v_sub_f32_sdwa v11, s39, s38 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s39), F(s38)); v11 = U(r0); }
	// 74: s_load_dword vcc_lo, s[16:17], 0x2d8
	s106 = ubo(8);
	// 76: v_add_f32_e32 v7, vcc_lo, v24
	if (ex) { float r0 = esc_fadd(F(s106), F(v24)); v7 = U(r0); }
	// 77: v_mul_f32_e32 v21, v16, v18
	if (ex) { float r0 = esc_fmul(F(v16), F(v18)); v21 = U(r0); }
	// 78: v_mul_f32_e32 v23, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v23 = U(r0); }
	// 79: v_sub_f32_e32 v29, vcc_hi, v5
	if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v29 = U(r0); }
	// 80: v_mad_f32 v27, 0.5, v11, s38
	if (ex) { precise float r0 = F(0x3f000000u) * F(v11); precise float r1 = r0 + F(s38); v27 = U(r1); }
	// 81: buffer_load_dwordx4 v[8:11], v25, s[28:31], 0 idxen
	if (ex) { g_ms = 0; uint ix = v25; v8 = bdw(20, ix, 0u); v9 = bdw(20, ix, 4u); v10 = bdw(20, ix, 8u); v11 = bdw(20, ix, 12u); }
	// 82: v_sub_f32_e32 v28, vcc_lo, v7
	if (ex) { float r0 = esc_fsub(F(s106), F(v7)); v28 = U(r0); }
	// 83: v_mul_f32_e32 v7, v17, v19
	if (ex) { float r0 = esc_fmul(F(v17), F(v19)); v7 = U(r0); }
	// 84: v_mac_f32_e32 v23, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 85: s_load_dwordx2 vcc, s[24:25], null
	s106 = ubo(9);
	s107 = ubo(10);
	// 87: v_mad_f32 v24, vcc_lo, v4, vcc_hi clamp
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); float cl = clamp(r1, 0.0, 1.0); v24 = U(cl); }
	// 88: s_load_dword vcc_lo, s[36:37], 0x14
	s106 = ubo(11);
	// 89: v_mac_f32_e64 v7, -v15, v18
	if (ex) { precise float r0 = (-F(v15)) * F(v18); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 90: v_mac_f32_e32 v23, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 92: v_rsq_f32_e32 v31, v23
	if (ex) { v31 = U(inversesqrt(flush(F(v23)))); }
	// 93: v_mul_f32_e32 v26, v31, v26
	if (ex) { float r0 = esc_fmul(F(v31), F(v26)); v26 = U(r0); }
	// 94: v_mul_f32_e32 v29, v31, v29
	if (ex) { float r0 = esc_fmul(F(v31), F(v29)); v29 = U(r0); }
	// 96: v_cvt_f32_i32_e32 v9, v20
	if (ex) { v9 = U(float(int(v20))); }
	// 97: v_mad_f32 v20, v1, v6, v22
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v22); v20 = U(r1); }
	// 98: v_mul_f32_e32 v30, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v30 = U(r0); }
	// 99: v_mad_f32 v10, v20, -v17, v21
	if (ex) { precise float r0 = F(v20) * (-F(v17)); precise float r1 = r0 + F(v21); v10 = U(r1); }
	// 100: v_mul_f32_e32 v22, v15, v20
	if (ex) { float r0 = esc_fmul(F(v15), F(v20)); v22 = U(r0); }
	// 101: v_mul_f32_e32 v21, v9, v7
	if (ex) { float r0 = esc_fmul(F(v9), F(v7)); v21 = U(r0); }
	// 102: buffer_load_dwordx4 v[4:7], v25, s[28:31], 0 idxen offset:16
	if (ex) { g_ms = 0; uint ix = v25; v4 = bdw(20, ix, 16u); v5 = bdw(20, ix, 20u); v6 = bdw(20, ix, 24u); v7 = bdw(20, ix, 28u); }
	// 103: v_mul_f32_e32 v23, v9, v10
	if (ex) { float r0 = esc_fmul(F(v9), F(v10)); v23 = U(r0); }
	// 104: v_mac_f32_e64 v22, -v16, v19
	if (ex) { precise float r0 = (-F(v16)) * F(v19); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 105: v_mul_f32_e32 v22, v9, v22
	if (ex) { float r0 = esc_fmul(F(v9), F(v22)); v22 = U(r0); }
	// 107: v_mul_f32_e32 v6, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v6 = U(r0); }
	// 108: buffer_load_dwordx4 v[8:11], v25, s[28:31], 0 idxen offset:32
	if (ex) { g_ms = 0; uint ix = v25; v8 = bdw(20, ix, 32u); v9 = bdw(20, ix, 36u); v10 = bdw(20, ix, 40u); v11 = bdw(20, ix, 44u); }
	// 109: v_mul_f32_e32 v25, v17, v26
	if (ex) { float r0 = esc_fmul(F(v17), F(v26)); v25 = U(r0); }
	// 110: v_mac_f32_e32 v30, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 111: v_rcp_f32_e32 v5, v27
	if (ex) { v5 = U((1.0 / flush(F(v27)))); }
	// 112: v_mad_f32 v27, v4, v4, v6
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v6); v27 = U(r1); }
	// 113: v_interp_p1_f32_e32 v6, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 114: v_interp_p1_f32_e32 v4, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 115: v_mac_f32_e32 v25, v29, v15
	if (ex) { precise float r0 = F(v29) * F(v15); precise float r1 = r0 + F(v25); v25 = U(r1); }
	if (ex) v6 = iattr(0, 0); // 116: v_interp_p2_f32_e32 v6, v1, attr0.x
	if (ex) v4 = iattr(0, 1); // 117: v_interp_p2_f32_e32 v4, v1, attr0.y
	// 119: v_mul_f32_e32 v10, v31, v28
	if (ex) { float r0 = esc_fmul(F(v31), F(v28)); v10 = U(r0); }
	// 120: v_mul_f32_e32 v28, v18, v26
	if (ex) { float r0 = esc_fmul(F(v18), F(v26)); v28 = U(r0); }
	// 121: v_mac_f32_e32 v30, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 122: v_mul_f32_e32 v31, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v31 = U(r0); }
	// 123: v_mad_f32 v26, v8, v8, v27
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v27); v26 = U(r1); }
	// 124: v_mad_f32 v27, s38, v6, s34
	if (ex) { precise float r0 = F(s38) * F(v6); precise float r1 = r0 + F(s34); v27 = U(r1); }
	// 125: v_mac_f32_e32 v28, v29, v19
	if (ex) { precise float r0 = F(v29) * F(v19); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 126: v_sqrt_f32_e32 v11, v30
	if (ex) { v11 = U(sqrt(flush(F(v30)))); }
	// 127: v_mac_f32_e32 v31, v29, v23
	if (ex) { precise float r0 = F(v29) * F(v23); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 128: v_sqrt_f32_e32 v8, v26
	if (ex) { v8 = U(sqrt(flush(F(v26)))); }
	// 129: v_mad_f32 v9, v20, v10, v28
	if (ex) { precise float r0 = F(v20) * F(v10); precise float r1 = r0 + F(v28); v9 = U(r1); }
	// 130: v_rsq_f32_e32 v28, v26
	if (ex) { v28 = U(inversesqrt(flush(F(v26)))); }
	// 131: v_mac_f32_e32 v31, v10, v21
	if (ex) { precise float r0 = F(v10) * F(v21); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 132: v_mad_f32 v10, v16, v10, v25
	if (ex) { precise float r0 = F(v16) * F(v10); precise float r1 = r0 + F(v25); v10 = U(r1); }
	// 133: v_mad_f32 v25, s39, v4, s35
	if (ex) { precise float r0 = F(s39) * F(v4); precise float r1 = r0 + F(s35); v25 = U(r1); }
	// 134: v_mul_f32_e32 v29, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v29 = U(r0); }
	// 135: v_mad_f32 v30, v8, v25, v11
	if (ex) { precise float r0 = F(v8) * F(v25); precise float r1 = r0 + F(v11); v30 = U(r1); }
	// 136: v_mad_f32 v7, v31, v31, v29
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v29); v7 = U(r1); }
	// 137: v_mad_f32 v29, v8, v27, v11
	if (ex) { precise float r0 = F(v8) * F(v27); precise float r1 = r0 + F(v11); v29 = U(r1); }
	// 138: v_mul_f32_e32 v27, s33, v28
	if (ex) { float r0 = esc_fmul(F(s33), F(v28)); v27 = U(r0); }
	// 139: v_mac_f32_e32 v7, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 140: image_sample v25, v[29:30], s[8:15], s[20:23] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v29), F(v30))); if (ex) { v25 = U(r[2]); } }
	// 141: v_mul_f32_e32 v5, v27, v5
	if (ex) { float r0 = esc_fmul(F(v27), F(v5)); v5 = U(r0); }
	// 142: v_rsq_f32_e32 v10, v7
	if (ex) { v10 = U(inversesqrt(flush(F(v7)))); }
	// 143: v_mul_f32_e32 v9, v10, v9
	if (ex) { float r0 = esc_fmul(F(v10), F(v9)); v9 = U(r0); }
	// 145: v_subrev_f32_e32 v25, s32, v25
	if (ex) { float r0 = esc_fsub(F(v25), F(s32)); v25 = U(r0); }
	// 146: v_mul_f32_sdwa v5, v5, v25 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v5), F(v25)); float om = esc_fmul(r0, 2.0); v5 = U(om); }
	// 147: v_mac_f32_e64 v5, v5, -v24
	if (ex) { precise float r0 = F(v5) * (-F(v24)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 149: v_mul_f32_sdwa v5, vcc_lo, v5 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v5)); float om = esc_fmul(r0, 0.5); v5 = U(om); }
	// 150: v_mul_f32_sdwa v10, v10, -v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v10), (-F(v5))); v10 = U(r0); }
	// 151: v_mac_f32_e32 v6, v5, v9
	if (ex) { precise float r0 = F(v5) * F(v9); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 152: v_mac_f32_e32 v4, v31, v10
	if (ex) { precise float r0 = F(v31) * F(v10); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 153: v_mad_f32 v5, s38, v6, s34
	if (ex) { precise float r0 = F(s38) * F(v6); precise float r1 = r0 + F(s34); v5 = U(r1); }
	// 154: v_mad_f32 v4, s39, v4, s35
	if (ex) { precise float r0 = F(s39) * F(v4); precise float r1 = r0 + F(s35); v4 = U(r1); }
	// 155: v_mad_f32 v10, v8, v5, v11
	if (ex) { precise float r0 = F(v8) * F(v5); precise float r1 = r0 + F(v11); v10 = U(r1); }
	// 156: v_mac_f32_e32 v11, v4, v8
	if (ex) { precise float r0 = F(v4) * F(v8); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 157: image_sample v[4:6], v[10:11], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 159: v_mad_f32 v7, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 160: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 161: v_mul_f32_e32 v5, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v5 = U(r0); }
	// 162: v_mul_f32_e32 v19, v19, v7
	if (ex) { float r0 = esc_fmul(F(v19), F(v7)); v19 = U(r0); }
	// 163: v_mul_f32_e32 v8, v20, v7
	if (ex) { float r0 = esc_fmul(F(v20), F(v7)); v8 = U(r0); }
	// 164: v_mul_f32_e32 v7, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v7 = U(r0); }
	// 165: v_mad_f32 v9, v22, v4, v5
	if (ex) { precise float r0 = F(v22) * F(v4); precise float r1 = r0 + F(v5); v9 = U(r1); }
	// 166: v_mac_f32_e32 v19, v4, v23
	if (ex) { precise float r0 = F(v4) * F(v23); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 167: v_mac_f32_e32 v8, v4, v21
	if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 168: v_mac_f32_e32 v7, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 169: v_sub_f32_e32 v4, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v4 = U(r0); }
	// 170: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 171: v_sqrt_f32_e32 v18, v4
	if (ex) { v18 = U(sqrt(flush(F(v4)))); }
	// 172: v_mac_f32_e32 v9, v17, v18
	if (ex) { precise float r0 = F(v17) * F(v18); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 173: v_mac_f32_e32 v19, v15, v18
	if (ex) { precise float r0 = F(v15) * F(v18); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 174: v_mad_f32 v5, v18, v16, v8
	if (ex) { precise float r0 = F(v18) * F(v16); precise float r1 = r0 + F(v8); v5 = U(r1); }
	// 175: v_mul_f32_e32 v7, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v7 = U(r0); }
	// 176: v_mac_f32_e32 v7, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 177: v_mac_f32_e32 v7, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 178: v_rsq_f32_e32 v18, v7
	if (ex) { v18 = U(inversesqrt(flush(F(v7)))); }
	// 179: v_mul_f32_e32 v8, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v8 = U(r0); }
	// 180: v_mul_f32_e32 v9, v18, v5
	if (ex) { float r0 = esc_fmul(F(v18), F(v5)); v9 = U(r0); }
	// 181: v_mul_f32_e32 v7, v18, v19
	if (ex) { float r0 = esc_fmul(F(v18), F(v19)); v7 = U(r0); }
	// 182: v_mad_f32 v4, |v18|, |v19|, |v8|
	if (ex) { precise float r0 = abs(F(v18)) * abs(F(v19)); precise float r1 = r0 + abs(F(v8)); v4 = U(r1); }
	// 183: v_mac_f32_e64 v4, |v5|, |v18|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v18)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 184: v_rcp_f32_e32 v18, v4
	if (ex) { v18 = U((1.0 / flush(F(v4)))); }
	// 185: v_mul_f32_e32 v4, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v4 = U(r0); }
	// 186: v_mul_f32_e32 v5, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v5 = U(r0); }
	// 187: v_mul_f32_e32 v19, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v19 = U(r0); }
	// 188: v_mov_b32_e32 v18, v5
	if (ex) { v18 = v5; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 189: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v5)); // 191: v_cmp_le_f32_e32 vcc, 0, v5
	// 192: v_add_f32_sdwa v4, -1.0, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v19))); v4 = U(r0); }
	// 193: v_cndmask_b32_sdwa v18, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v19)); // 194: v_cmp_le_f32_e32 vcc, 0, v19
	// 195: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 196: v_cndmask_b32_sdwa v19, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? U((-F(v4))) : v4); }
	ex = m40; // 197: s_mov_b64 exec, s[40:41]
	// 198: v_add_f32_sdwa v4, |v17|, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v17)), abs(F(v15))); v4 = U(r0); }
	// 199: v_add_f32_sdwa v4, v4, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v16))); v4 = U(r0); }
	// 200: v_rcp_f32_e32 v7, v4
	if (ex) { v7 = U((1.0 / flush(F(v4)))); }
	// 201: v_mul_f32_e32 v4, v7, v16
	if (ex) { float r0 = esc_fmul(F(v7), F(v16)); v4 = U(r0); }
	// 202: v_mul_f32_e32 v5, v7, v17
	if (ex) { float r0 = esc_fmul(F(v7), F(v17)); v5 = U(r0); }
	// 203: v_mul_f32_e32 v16, v7, v15
	if (ex) { float r0 = esc_fmul(F(v7), F(v15)); v16 = U(r0); }
	// 204: v_mov_b32_e32 v15, v5
	if (ex) { v15 = v5; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 205: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v5)); // 207: v_cmp_le_f32_e32 vcc, 0, v5
	// 208: v_add_f32_sdwa v4, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v4 = U(r0); }
	// 209: v_cndmask_b32_sdwa v15, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v16)); // 210: v_cmp_le_f32_e32 vcc, 0, v16
	// 211: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 212: v_cndmask_b32_sdwa v16, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v4))) : v4); }
	ex = m40; // 213: s_mov_b64 exec, s[40:41]
	// 216: image_sample v[7:9], v[10:11], s[0:7], s[24:27] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 217: image_sample v[4:5], v[10:11], s[8:15], s[20:23] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 218: v_fma_mix_f32 v14, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v14 = U(r0); }
	// 219: s_load_dwordx4 s[8:11], s[36:37], 0x20
	s8 = ubo(12);
	s9 = ubo(13);
	s10 = ubo(14);
	// 220: v_fma_mix_f32 v13, 1.0, v13, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v12 >> 16u)))); v13 = U(r0); }
	// 221: v_fma_f32 v17, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 222: v_interp_p1_f32_e32 v10, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 223: v_fma_mix_f32 v20, v0, v14, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v12 >> 16u))); v20 = U(r0); }
	// 224: v_interp_p1_f32_e32 v14, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 225: v_fma_f32 v19, 0.5, v19, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v19), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 226: v_interp_p1_f32_e32 v11, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	if (ex) v10 = iattr(1, 0); // 227: v_interp_p2_f32_e32 v10, v1, attr1.x
	// 228: v_mac_f32_e64 v20, v13, v1 clamp
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v20); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	if (ex) v14 = iattr(0, 2); // 229: v_interp_p2_f32_e32 v14, v1, attr0.z
	// 230: v_fma_f32 v16, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 231: v_mad_f32 v19, 0x457ff000, v19, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 232: v_rcp_f32_e32 v12, v10
	if (ex) { v12 = U((1.0 / flush(F(v10)))); }
	if (ex) v11 = iattr(0, 3); // 233: v_interp_p2_f32_e32 v11, v1, attr0.w
	// 234: v_fma_f32 v0, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v0 = U(cl); }
	// 235: v_mad_f32 v15, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 236: v_mad_f32 v10, 0x437f0000, v16, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 237: v_cvt_u32_f32_e32 v13, v19
	if (ex) { v13 = cvt_u32(F(v19)); }
	// 238: v_mul_f32_e32 v16, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v16 = U(r0); }
	// 239: v_mul_f32_e32 v1, v12, v14
	if (ex) { float r0 = esc_fmul(F(v12), F(v14)); v1 = U(r0); }
	// 240: v_mad_f32 v14, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 241: v_cvt_u32_f32_sdwa v10, v10 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v10 = (v10 & 0xff00ffffu) | ((cvt_u32(F(v10)) & 0xffu) << 16u); }
	// 242: v_mad_f32 v11, 0x437f0000, v0, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 243: v_and_b32_e32 v12, 0xfff, v13
	if (ex) { v12 = (0x00000fffu & v13); }
	// 244: v_mad_f32 v16, -0.5, v16, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 245: v_cvt_u32_f32_e32 v17, v14
	if (ex) { v17 = cvt_u32(F(v14)); }
	// 246: v_mad_f32 v18, 0.5, v1, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 248: v_mul_f32_e32 v9, s10, v9
	if (ex) { float r0 = esc_fmul(F(s10), F(v9)); v9 = U(r0); }
	// 249: v_mul_f32_e32 v8, s9, v8
	if (ex) { float r0 = esc_fmul(F(s9), F(v8)); v8 = U(r0); }
	// 250: v_mul_f32_e32 v7, s8, v7
	if (ex) { float r0 = esc_fmul(F(s8), F(v7)); v7 = U(r0); }
	// 252: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 253: v_max_f32_sdwa v1, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v1 = U(cl); }
	// 254: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 255: v_lshlrev_b32_e32 v0, 12, v12
	if (ex) { v0 = (v12 << (0x0000000cu & 31u)); }
	// 256: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	// 257: v_cvt_pk_u8_f32 v5, v5, 3, 0
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000003u, 0x00000000u); }
	// 258: v_lshl_or_b32 v12, v17, 4, 0x8001
	if (ex) { v12 = ((v17 << (0x00000004u & 31u)) | 0x00008001u); }
	// 259: v_cvt_u32_f32_e32 v6, v15
	if (ex) { v6 = cvt_u32(F(v15)); }
	// 260: v_log_f32_sdwa v15, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v8))))); }
	// 261: v_mul_f32_e32 v8, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v8 = U(r0); }
	// 262: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 263: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	s12 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 264: s_bfm_b32 s12, 4, 20
	// 265: v_mul_f32_e32 v9, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v9 = U(r0); }
	// 266: v_exp_f32_e32 v14, v8
	if (ex) { v14 = U(exp2(flush(F(v8)))); }
	// 267: s_load_dwordx2 vcc, s[16:17], 0x2a8
	s106 = ubo(15);
	s107 = ubo(16);
	// 269: v_mad_f32 v16, v3, vcc_hi, -v16
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 270: v_mad_f32 v18, vcc_lo, v2, -v18
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 271: v_exp_f32_e32 v15, v9
	if (ex) { v15 = U(exp2(flush(F(v9)))); }
	// 272: v_mul_f32_e32 v13, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v13 = U(r0); }
	// 273: v_lshlrev_b32_sdwa v2, 8, v10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v2 = (((v10 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 274: v_cvt_u32_f32_e32 v17, v11
	if (ex) { v17 = cvt_u32(F(v11)); }
	// 275: v_exp_f32_e32 v11, v7
	if (ex) { v11 = U(exp2(flush(F(v7)))); }
	// 276: v_mul_f32_e32 v10, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v10 = U(r0); }
	// 277: v_cvt_pk_u8_f32 v5, v13, 2, v5
	if (ex) { v5 = cvt_pk_u8(F(v13), 0x00000002u, v5); }
	// 278: v_and_or_b32 v12, 0xff0080f1, v12, s12
	if (ex) { v12 = ((0xff0080f1u & v12) | s12); }
	// 279: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 280: v_and_or_b32 v0, 0xfff, v6, v0
	if (ex) { v0 = ((0x00000fffu & v6) | v0); }
	// 281: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 282: v_cvt_pk_u8_f32 v5, v10, 1, v5
	if (ex) { v5 = cvt_pk_u8(F(v10), 0x00000001u, v5); }
	// 283: v_mul_f32_e32 v6, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v6 = U(r0); }
	// 284: v_cvt_pkrtz_f16_f32_e32 v3, v18, v16
	if (ex) { v3 = pkrtz(F(v18), F(v16)); }
	// 285: v_and_or_b32 v2, 0xff, v17, v2
	if (ex) { v2 = ((0x000000ffu & v17) | v2); }
	// 286: v_cvt_pk_u8_f32 v1, v1, 3, v12
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000003u, v12); }
	// 287: v_cvt_pk_u8_f32 v0, v4, 3, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000003u, v0); }
	// 288: v_cvt_pk_u8_f32 v4, v6, 0, v5
	if (ex) { v4 = cvt_pk_u8(F(v6), 0x00000000u, v5); }
	ex = m42; // 289: s_mov_b64 exec, s[42:43]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 290: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 291: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v1, 0u, 0u, 0u); // 292: exp mrt2 v1, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 293: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v3, 0u, 0u, 0u); // 294: exp mrt4 v3, v3, off, off done compr
}
