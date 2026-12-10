// GENERADO por tools/rn/escena/gen.py desde 43169f2c2550ccd7 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 6: s_load_dwordx2 vcc, s[16:17], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 9: s_load_dwordx4 s[24:27], s[32:33], 0x30
	s24 = ubo(2);
	s25 = ubo(3);
	s26 = ubo(4);
	s27 = ubo(5);
	// 10: s_load_dwordx2 s[34:35], s[32:33], 0x40
	s34 = ubo(6);
	s35 = ubo(7);
	m38 = ex; // 16: s_mov_b64 s[38:39], exec
	ex = esc_exec_vivo(); // 17: s_wqm_b64 exec, exec
	if (ex) v9 = imov(2, 3, 2); // 18: v_interp_mov_f32_e32 v9, p0, attr2.w
	if (ex) v7 = imov(2, 3, 0); // 19: v_interp_mov_f32_e32 v7, p10, attr2.w
	if (ex) v14 = imov(2, 3, 1); // 20: v_interp_mov_f32_e32 v14, p20, attr2.w
	if (ex) v6 = imov(3, 1, 2); // 21: v_interp_mov_f32_e32 v6, p0, attr3.y
	if (ex) v8 = imov(4, 1, 2); // 22: v_interp_mov_f32_e32 v8, p0, attr4.y
	if (ex) v19 = imov(4, 1, 0); // 23: v_interp_mov_f32_e32 v19, p10, attr4.y
	// 24: v_fma_mix_f32 v15, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 25: v_fma_mix_f32 v12, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v12 = U(r0); }
	if (ex) v5 = imov(4, 0, 0); // 26: v_interp_mov_f32_e32 v5, p10, attr4.x
	if (ex) v17 = imov(4, 1, 1); // 27: v_interp_mov_f32_e32 v17, p20, attr4.y
	// 28: v_fma_mix_f32 v23, 1.0, v19, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v8 >> 16u)))); v23 = U(r0); }
	// 29: v_fma_mix_f32 v16, v0, v15, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v9 >> 16u))); v16 = U(r0); }
	// 30: v_fma_mix_f32 v15, 1.0, v14, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 31: v_fma_mix_f32 v20, v0, v12, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v9)); v20 = U(r0); }
	// 32: v_fma_mix_f32 v10, 1.0, v14, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v9))); v10 = U(r0); }
	if (ex) v9 = imov(4, 0, 2); // 33: v_interp_mov_f32_e32 v9, p0, attr4.x
	if (ex) v14 = imov(4, 0, 1); // 34: v_interp_mov_f32_e32 v14, p20, attr4.x
	// 35: v_mac_f32_e32 v16, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 36: v_fma_mix_f32 v24, 1.0, v19, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v8))); v24 = U(r0); }
	// 37: v_mac_f32_e32 v20, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 38: v_fma_mix_f32 v12, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v12 = U(r0); }
	// 39: v_fma_mix_f32 v15, 1.0, v14, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v9))); v15 = U(r0); }
	// 40: v_add_f32_e32 v18, vcc_hi, v16
	if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v18 = U(r0); }
	// 41: buffer_load_dword v7, v6, s[28:31], 0 idxen
	if (ex) { g_ms = 0; uint ix = v6; v7 = bdw(20, ix, 0u); }
	// 42: buffer_load_dword v11, v6, s[28:31], 0 idxen offset:16
	if (ex) { g_ms = 0; uint ix = v6; v11 = bdw(20, ix, 16u); }
	// 43: buffer_load_dword v16, v6, s[28:31], 0 idxen offset:32
	if (ex) { g_ms = 0; uint ix = v6; v16 = bdw(20, ix, 32u); }
	// 44: v_interp_p1_f32_e32 v6, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 45: v_fma_mix_f32 v22, v0, v12, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v9)); v22 = U(r0); }
	// 46: v_add_f32_e32 v10, vcc_lo, v20
	if (ex) { float r0 = esc_fadd(F(s106), F(v20)); v10 = U(r0); }
	if (ex) v12 = imov(4, 3, 0); // 47: v_interp_mov_f32_e32 v12, p10, attr4.w
	// 48: v_fma_mix_f32 v13, 1.0, v5, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v9 >> 16u)))); v13 = U(r0); }
	// 49: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 50: v_mac_f32_e32 v22, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v15 = imov(4, 2, 0); // 51: v_interp_mov_f32_e32 v15, p10, attr4.z
	if (ex) v6 = iattr(0, 0); // 52: v_interp_p2_f32_e32 v6, v1, attr0.x
	// 53: v_sub_f32_e32 v10, vcc_lo, v10
	if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v10 = U(r0); }
	// 54: s_load_dword vcc_lo, s[16:17], 0x2d8
	s106 = ubo(8);
	if (ex) v5 = iattr(0, 1); // 55: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 57: v_add_f32_e32 v25, vcc_lo, v22
	if (ex) { float r0 = esc_fadd(F(s106), F(v22)); v25 = U(r0); }
	// 58: v_mad_f32 v28, s34, v6, s26
	if (ex) { precise float r0 = F(s34) * F(v6); precise float r1 = r0 + F(s26); v28 = U(r1); }
	// 59: v_mul_f32_e32 v27, v10, v10
	if (ex) { float r0 = esc_fmul(F(v10), F(v10)); v27 = U(r0); }
	// 60: v_sub_f32_e32 v20, vcc_hi, v18
	if (ex) { float r0 = esc_fsub(F(s107), F(v18)); v20 = U(r0); }
	if (ex) v26 = imov(4, 2, 1); // 61: v_interp_mov_f32_e32 v26, p20, attr4.z
	// 62: v_sub_f32_e32 v18, vcc_lo, v25
	if (ex) { float r0 = esc_fsub(F(s106), F(v25)); v18 = U(r0); }
	// 63: v_fma_mix_f32 v19, 1.0, v17, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v8))); v19 = U(r0); }
	// 64: v_fma_mix_f32 v22, 1.0, v17, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v8 >> 16u)))); v22 = U(r0); }
	// 65: v_fma_mix_f32 v17, 1.0, v14, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v9 >> 16u)))); v17 = U(r0); }
	if (ex) v14 = imov(4, 3, 2); // 66: v_interp_mov_f32_e32 v14, p0, attr4.w
	// 67: v_mac_f32_e32 v27, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 68: v_fma_mix_f32 v31, v0, v23, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v8 >> 16u))); v31 = U(r0); }
	// 69: v_fma_mix_f32 v8, v0, v24, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v8)); v8 = U(r0); }
	// 70: v_fma_mix_f32 v30, v0, v13, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v9 >> 16u))); v30 = U(r0); }
	// 71: v_fma_mix_f32 v25, 1.0, v12, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v14))); v25 = U(r0); }
	if (ex) v13 = imov(4, 3, 1); // 72: v_interp_mov_f32_e32 v13, p20, attr4.w
	// 73: v_mac_f32_e32 v31, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 74: s_load_dwordx2 vcc, s[36:37], null
	s106 = ubo(9);
	s107 = ubo(10);
	// 76: v_mul_f32_e32 v23, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v23 = U(r0); }
	// 77: v_fma_mix_f32 v25, v0, v25, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v14)); v25 = U(r0); }
	// 78: v_fma_mix_f32 v21, 1.0, v13, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v14))); v21 = U(r0); }
	// 79: v_mad_f32 v7, v1, v19, v8
	if (ex) { precise float r0 = F(v1) * F(v19); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 80: v_mac_f32_e32 v30, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	if (ex) v17 = imov(4, 2, 2); // 81: v_interp_mov_f32_e32 v17, p0, attr4.z
	// 83: v_mad_f32 v9, v11, v11, v23
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v23); v9 = U(r1); }
	// 84: v_mad_f32 v8, v1, v21, v25
	if (ex) { precise float r0 = F(v1) * F(v21); precise float r1 = r0 + F(v25); v8 = U(r1); }
	// 85: v_mad_f32 v21, v18, v18, v27
	if (ex) { precise float r0 = F(v18) * F(v18); precise float r1 = r0 + F(v27); v21 = U(r1); }
	// 87: v_mad_f32 v4, vcc_lo, v4, vcc_hi clamp
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); float cl = clamp(r1, 0.0, 1.0); v4 = U(cl); }
	// 88: v_fma_mix_f32 v23, 1.0, v15, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v17))); v23 = U(r0); }
	// 90: v_mac_f32_e32 v9, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 91: v_fma_mix_f32 v24, 1.0, v15, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v17 >> 16u)))); v24 = U(r0); }
	// 92: v_fma_mix_f32 v22, 1.0, v26, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v17))); v22 = U(r0); }
	// 93: v_fma_mix_f32 v29, 1.0, v26, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v17 >> 16u)))); v29 = U(r0); }
	// 94: v_fma_mix_f32 v15, v0, v23, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v17)); v15 = U(r0); }
	// 95: v_sqrt_f32_e32 v11, v9
	if (ex) { v11 = U(sqrt(flush(F(v9)))); }
	// 96: v_mad_f32 v23, s35, v5, s27
	if (ex) { precise float r0 = F(s35) * F(v5); precise float r1 = r0 + F(s27); v23 = U(r1); }
	// 97: v_fma_mix_f32 v17, v0, v24, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v17 >> 16u))); v17 = U(r0); }
	// 98: v_rsq_f32_e32 v27, v9
	if (ex) { v27 = U(inversesqrt(flush(F(v9)))); }
	// 99: v_sub_f32_sdwa v26, s35, s34 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s35), F(s34)); v26 = U(r0); }
	// 100: v_mul_f32_e32 v24, v11, v28
	if (ex) { float r0 = esc_fmul(F(v11), F(v28)); v24 = U(r0); }
	// 101: v_mul_f32_e32 v23, v11, v23
	if (ex) { float r0 = esc_fmul(F(v11), F(v23)); v23 = U(r0); }
	// 102: v_rsq_f32_e32 v28, v21
	if (ex) { v28 = U(inversesqrt(flush(F(v21)))); }
	// 103: v_mul_f32_e32 v16, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v16 = U(r0); }
	// 104: v_mad_f32 v26, 0.5, v26, s34
	if (ex) { precise float r0 = F(0x3f000000u) * F(v26); precise float r1 = r0 + F(s34); v26 = U(r1); }
	// 105: v_mac_f32_e32 v15, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 106: image_sample v23, [v24, v23], s[8:15], s[20:23] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v24), F(v23))); if (ex) { v23 = U(r[2]); } }
	// 107: v_mac_f32_e32 v17, v29, v1
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 108: v_mul_f32_e32 v10, v28, v10
	if (ex) { float r0 = esc_fmul(F(v28), F(v10)); v10 = U(r0); }
	// 109: v_rcp_f32_e32 v26, v26
	if (ex) { v26 = U((1.0 / flush(F(v26)))); }
	// 110: v_mul_f32_e32 v9, v31, v15
	if (ex) { float r0 = esc_fmul(F(v31), F(v15)); v9 = U(r0); }
	// 111: v_mul_f32_e32 v24, v28, v20
	if (ex) { float r0 = esc_fmul(F(v28), F(v20)); v24 = U(r0); }
	// 112: v_mac_f32_e64 v16, -v31, v17
	if (ex) { precise float r0 = (-F(v31)) * F(v17); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 113: v_mul_f32_e32 v22, s25, v27
	if (ex) { float r0 = esc_fmul(F(s25), F(v27)); v22 = U(r0); }
	if (ex) v27 = imov(3, 2, 2); // 114: v_interp_mov_f32_e32 v27, p0, attr3.z
	// 115: v_mac_f32_e64 v9, -v30, v8
	if (ex) { precise float r0 = (-F(v30)) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 116: s_load_dword vcc_lo, s[32:33], 0x14
	s106 = ubo(11);
	m36 = ex; // 117: s_mov_b64 s[36:37], exec
	// 118: v_mul_f32_e32 v22, v22, v26
	if (ex) { float r0 = esc_fmul(F(v22), F(v26)); v22 = U(r0); }
	// 119: v_cvt_f32_i32_e32 v25, v27
	if (ex) { v25 = U(float(int(v27))); }
	// 120: v_mul_f32_e32 v26, v15, v10
	if (ex) { float r0 = esc_fmul(F(v15), F(v10)); v26 = U(r0); }
	// 121: v_mul_f32_e32 v27, v30, v17
	if (ex) { float r0 = esc_fmul(F(v30), F(v17)); v27 = U(r0); }
	// 122: v_mul_f32_e32 v19, v25, v16
	if (ex) { float r0 = esc_fmul(F(v25), F(v16)); v19 = U(r0); }
	// 123: v_mul_f32_e32 v20, v25, v9
	if (ex) { float r0 = esc_fmul(F(v25), F(v9)); v20 = U(r0); }
	// 124: v_mac_f32_e64 v27, -v7, v15
	if (ex) { precise float r0 = (-F(v7)) * F(v15); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 125: v_mul_f32_e32 v16, v30, v10
	if (ex) { float r0 = esc_fmul(F(v30), F(v10)); v16 = U(r0); }
	// 126: v_mul_f32_e32 v9, v19, v10
	if (ex) { float r0 = esc_fmul(F(v19), F(v10)); v9 = U(r0); }
	// 127: v_mul_f32_e32 v21, v25, v27
	if (ex) { float r0 = esc_fmul(F(v25), F(v27)); v21 = U(r0); }
	// 128: v_mul_f32_e32 v25, v28, v18
	if (ex) { float r0 = esc_fmul(F(v28), F(v18)); v25 = U(r0); }
	// 129: v_mad_f32 v18, v17, v24, v26
	if (ex) { precise float r0 = F(v17) * F(v24); precise float r1 = r0 + F(v26); v18 = U(r1); }
	// 130: v_mac_f32_e32 v9, v24, v20
	if (ex) { precise float r0 = F(v24) * F(v20); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 131: v_mac_f32_e32 v16, v24, v7
	if (ex) { precise float r0 = F(v24) * F(v7); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 133: v_subrev_f32_e32 v23, s24, v23
	if (ex) { float r0 = esc_fsub(F(v23), F(s24)); v23 = U(r0); }
	// 134: v_mac_f32_e32 v18, v25, v8
	if (ex) { precise float r0 = F(v25) * F(v8); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 135: v_mac_f32_e32 v9, v25, v21
	if (ex) { precise float r0 = F(v25) * F(v21); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 136: v_mac_f32_e32 v16, v25, v31
	if (ex) { precise float r0 = F(v25) * F(v31); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 137: v_mul_f32_sdwa v23, v22, v23 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v22), F(v23)); float om = esc_fmul(r0, 2.0); v23 = U(om); }
	// 138: v_mul_f32_e32 v25, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v25 = U(r0); }
	// 139: v_mac_f32_e64 v23, v23, -v4
	if (ex) { precise float r0 = F(v23) * (-F(v4)); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 140: v_mad_f32 v10, v9, v9, v25
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v25); v10 = U(r1); }
	// 141: v_mac_f32_e32 v10, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 142: v_rsq_f32_e32 v10, v10
	if (ex) { v10 = U(inversesqrt(flush(F(v10)))); }
	// 143: v_mul_f32_e32 v16, v10, v18
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); v16 = U(r0); }
	// 145: v_mul_f32_sdwa v18, vcc_lo, v23 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v23)); float om = esc_fmul(r0, 0.5); v18 = U(om); }
	// 146: v_mul_f32_sdwa v22, v10, -v18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v10), (-F(v18))); v22 = U(r0); }
	// 147: v_mac_f32_e32 v6, v18, v16
	if (ex) { precise float r0 = F(v18) * F(v16); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 148: v_mac_f32_e32 v5, v9, v22
	if (ex) { precise float r0 = F(v9) * F(v22); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 149: v_mad_f32 v4, s34, v6, s26
	if (ex) { precise float r0 = F(s34) * F(v6); precise float r1 = r0 + F(s26); v4 = U(r1); }
	// 150: v_mad_f32 v5, s35, v5, s27
	if (ex) { precise float r0 = F(s35) * F(v5); precise float r1 = r0 + F(s27); v5 = U(r1); }
	// 151: v_mul_f32_e32 v10, v11, v4
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v10 = U(r0); }
	// 152: v_mul_f32_e32 v11, v11, v5
	if (ex) { float r0 = esc_fmul(F(v11), F(v5)); v11 = U(r0); }
	// 153: image_sample v[4:6], v[10:11], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 155: v_mad_f32 v18, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 156: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 157: v_mul_f32_e32 v9, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v9 = U(r0); }
	// 158: v_mul_f32_e32 v5, v15, v18
	if (ex) { float r0 = esc_fmul(F(v15), F(v18)); v5 = U(r0); }
	// 159: v_mul_f32_e32 v16, v17, v18
	if (ex) { float r0 = esc_fmul(F(v17), F(v18)); v16 = U(r0); }
	// 160: v_mul_f32_e32 v8, v8, v18
	if (ex) { float r0 = esc_fmul(F(v8), F(v18)); v8 = U(r0); }
	// 161: v_mac_f32_e32 v9, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 162: v_mac_f32_e32 v5, v4, v19
	if (ex) { precise float r0 = F(v4) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 163: v_mac_f32_e32 v16, v4, v20
	if (ex) { precise float r0 = F(v4) * F(v20); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 164: v_mac_f32_e32 v8, v4, v21
	if (ex) { precise float r0 = F(v4) * F(v21); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 165: v_sub_f32_e32 v4, 1.0, v9
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); v4 = U(r0); }
	// 166: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 167: v_sqrt_f32_e32 v18, v4
	if (ex) { v18 = U(sqrt(flush(F(v4)))); }
	// 168: v_mad_f32 v15, v18, v30, v5
	if (ex) { precise float r0 = F(v18) * F(v30); precise float r1 = r0 + F(v5); v15 = U(r1); }
	// 169: v_mad_f32 v4, v18, v7, v16
	if (ex) { precise float r0 = F(v18) * F(v7); precise float r1 = r0 + F(v16); v4 = U(r1); }
	// 170: v_mac_f32_e32 v8, v31, v18
	if (ex) { precise float r0 = F(v31) * F(v18); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 171: v_mul_f32_e32 v16, v15, v15
	if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v16 = U(r0); }
	// 172: v_mac_f32_e32 v16, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 173: v_mac_f32_e32 v16, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 174: v_rsq_f32_e32 v18, v16
	if (ex) { v18 = U(inversesqrt(flush(F(v16)))); }
	// 175: v_mul_f32_e32 v16, v18, v15
	if (ex) { float r0 = esc_fmul(F(v18), F(v15)); v16 = U(r0); }
	// 176: v_mul_f32_e32 v17, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v17 = U(r0); }
	// 177: v_mul_f32_e32 v15, v18, v4
	if (ex) { float r0 = esc_fmul(F(v18), F(v4)); v15 = U(r0); }
	// 178: v_mad_f32 v4, |v18|, |v4|, |v16|
	if (ex) { precise float r0 = abs(F(v18)) * abs(F(v4)); precise float r1 = r0 + abs(F(v16)); v4 = U(r1); }
	// 179: v_mac_f32_e64 v4, |v8|, |v18|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v18)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 180: v_rcp_f32_e32 v18, v4
	if (ex) { v18 = U((1.0 / flush(F(v4)))); }
	// 181: v_mul_f32_e32 v4, v18, v17
	if (ex) { float r0 = esc_fmul(F(v18), F(v17)); v4 = U(r0); }
	// 182: v_mul_f32_e32 v5, v18, v16
	if (ex) { float r0 = esc_fmul(F(v18), F(v16)); v5 = U(r0); }
	// 183: v_mul_f32_e32 v17, v18, v15
	if (ex) { float r0 = esc_fmul(F(v18), F(v15)); v17 = U(r0); }
	// 184: v_mov_b32_e32 v15, v5
	if (ex) { v15 = v5; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 185: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v5)); // 187: v_cmp_le_f32_e32 vcc, 0, v5
	// 188: v_add_f32_sdwa v4, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v4 = U(r0); }
	// 189: v_add_f32_sdwa v5, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v5 = U(r0); }
	// 190: v_cndmask_b32_sdwa v15, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v17)); // 191: v_cmp_le_f32_e32 vcc, 0, v17
	// 192: v_cndmask_b32_sdwa v17, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v5))) : v5); }
	ex = m36; // 193: s_mov_b64 exec, s[36:37]
	// 194: v_add_f32_sdwa v4, |v30|, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v30)), abs(F(v7))); v4 = U(r0); }
	// 195: v_add_f32_sdwa v4, v4, |v31| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v31))); v4 = U(r0); }
	// 196: v_rcp_f32_e32 v16, v4
	if (ex) { v16 = U((1.0 / flush(F(v4)))); }
	// 197: v_mul_f32_e32 v4, v16, v31
	if (ex) { float r0 = esc_fmul(F(v16), F(v31)); v4 = U(r0); }
	// 198: v_mul_f32_e32 v5, v16, v30
	if (ex) { float r0 = esc_fmul(F(v16), F(v30)); v5 = U(r0); }
	// 199: v_mul_f32_e32 v18, v16, v7
	if (ex) { float r0 = esc_fmul(F(v16), F(v7)); v18 = U(r0); }
	// 200: v_mov_b32_e32 v16, v5
	if (ex) { v16 = v5; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 201: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v5)); // 203: v_cmp_le_f32_e32 vcc, 0, v5
	// 204: v_add_f32_sdwa v4, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v4 = U(r0); }
	// 205: v_cndmask_b32_sdwa v16, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v18)); // 206: v_cmp_le_f32_e32 vcc, 0, v18
	// 207: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 208: v_cndmask_b32_sdwa v18, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v4))) : v4); }
	ex = m36; // 209: s_mov_b64 exec, s[36:37]
	// 212: image_sample v[7:9], v[10:11], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 213: image_sample v[4:5], v[10:11], s[8:15], s[20:23] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 214: v_fma_mix_f32 v12, 1.0, v12, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v14 >> 16u)))); v12 = U(r0); }
	// 215: v_fma_mix_f32 v13, 1.0, v13, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v14 >> 16u)))); v13 = U(r0); }
	// 216: v_interp_p1_f32_e32 v11, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 217: s_load_dwordx4 s[8:11], s[32:33], 0x20
	s8 = ubo(12);
	s9 = ubo(13);
	s10 = ubo(14);
	// 218: v_interp_p1_f32_e32 v10, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 219: v_fma_mix_f32 v20, v0, v12, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32((v14 >> 16u))); v20 = U(r0); }
	// 220: v_fma_f32 v19, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	if (ex) v11 = iattr(1, 0); // 221: v_interp_p2_f32_e32 v11, v1, attr1.x
	// 222: v_fma_f32 v17, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	if (ex) v10 = iattr(0, 3); // 223: v_interp_p2_f32_e32 v10, v1, attr0.w
	// 224: v_mac_f32_e64 v20, v13, v1 clamp
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v20); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 225: v_mad_f32 v19, 0x457ff000, v19, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 226: v_rcp_f32_e32 v14, v11
	if (ex) { v14 = U((1.0 / flush(F(v11)))); }
	// 227: v_interp_p1_f32_e32 v12, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 228: v_mad_f32 v11, 0x437f0000, v17, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 229: v_fma_f32 v0, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v0 = U(cl); }
	// 230: v_mad_f32 v15, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 231: v_cvt_u32_f32_e32 v13, v19
	if (ex) { v13 = cvt_u32(F(v19)); }
	if (ex) v12 = iattr(0, 2); // 232: v_interp_p2_f32_e32 v12, v1, attr0.z
	// 233: v_fma_f32 v1, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 234: v_mul_f32_e32 v16, v14, v10
	if (ex) { float r0 = esc_fmul(F(v14), F(v10)); v16 = U(r0); }
	// 235: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 236: v_max_f32_sdwa v19, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v19 = U(cl); }
	// 237: v_mul_f32_e32 v12, v14, v12
	if (ex) { float r0 = esc_fmul(F(v14), F(v12)); v12 = U(r0); }
	// 238: v_and_b32_e32 v14, 0xfff, v13
	if (ex) { v14 = (0x00000fffu & v13); }
	// 239: v_mad_f32 v13, 0x457ff000, v0, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 240: v_mad_f32 v0, 0x437f0000, v1, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 241: v_lshl_or_b32 v1, v15, 4, 0x8001
	if (ex) { v1 = ((v15 << (0x00000004u & 31u)) | 0x00008001u); }
	// 242: v_mad_f32 v18, 0.5, v12, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 244: v_mul_f32_e32 v9, s10, v9
	if (ex) { float r0 = esc_fmul(F(s10), F(v9)); v9 = U(r0); }
	// 246: v_mul_f32_e32 v15, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v15 = U(r0); }
	// 247: v_mul_f32_e32 v8, s9, v8
	if (ex) { float r0 = esc_fmul(F(s9), F(v8)); v8 = U(r0); }
	// 248: v_mul_f32_e32 v7, s8, v7
	if (ex) { float r0 = esc_fmul(F(s8), F(v7)); v7 = U(r0); }
	// 249: v_mad_f32 v12, -0.5, v16, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 250: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 251: v_lshlrev_b32_e32 v6, 12, v14
	if (ex) { v6 = (v14 << (0x0000000cu & 31u)); }
	// 252: v_log_f32_sdwa v8, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v8))))); }
	// 253: v_log_f32_sdwa v16, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v7))))); }
	// 254: v_cvt_pk_u8_f32 v7, v15, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v15), 0x00000003u, 0x00000000u); }
	// 255: v_mul_f32_e32 v15, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v15 = U(r0); }
	// 256: v_cvt_u32_f32_sdwa v9, v11 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v9 = (v9 & 0xff00ffffu) | ((cvt_u32(F(v11)) & 0xffu) << 16u); }
	// 257: v_mul_f32_e32 v17, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v17 = U(r0); }
	// 258: v_mul_f32_e32 v14, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v14 = U(r0); }
	// 259: v_cvt_u32_f32_e32 v20, v13
	if (ex) { v20 = cvt_u32(F(v13)); }
	// 260: v_exp_f32_e32 v11, v15
	if (ex) { v11 = U(exp2(flush(F(v15)))); }
	// 261: v_max_f32_sdwa v4, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v4 = U(cl); }
	// 262: v_exp_f32_e32 v13, v17
	if (ex) { v13 = U(exp2(flush(F(v17)))); }
	s12 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 263: s_bfm_b32 s12, 4, 20
	// 264: s_load_dwordx2 vcc, s[16:17], 0x2a8
	s106 = ubo(15);
	s107 = ubo(16);
	// 265: v_mul_f32_e32 v15, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v15 = U(r0); }
	// 267: v_mad_f32 v12, v3, vcc_hi, -v12
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v12)); v12 = U(r1); }
	// 268: v_mul_f32_e32 v11, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v11 = U(r0); }
	// 269: v_exp_f32_e32 v13, v14
	if (ex) { v13 = U(exp2(flush(F(v14)))); }
	// 270: v_mad_f32 v18, vcc_lo, v2, -v18
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 271: v_cvt_pk_u8_f32 v10, v15, 2, v7
	if (ex) { v10 = cvt_pk_u8(F(v15), 0x00000002u, v7); }
	// 272: v_lshlrev_b32_sdwa v7, 8, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v7 = (((v9 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 273: v_cvt_u32_f32_e32 v0, v0
	if (ex) { v0 = cvt_u32(F(v0)); }
	// 274: v_and_or_b32 v1, 0xff0080f1, v1, s12
	if (ex) { v1 = ((0xff0080f1u & v1) | s12); }
	// 275: v_mul_f32_e32 v3, 0x437f0000, v19
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v19)); v3 = U(r0); }
	// 276: v_and_or_b32 v6, 0xfff, v20, v6
	if (ex) { v6 = ((0x00000fffu & v20) | v6); }
	// 277: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 278: v_cvt_pk_u8_f32 v8, v11, 1, v10
	if (ex) { v8 = cvt_pk_u8(F(v11), 0x00000001u, v10); }
	// 279: v_mul_f32_e32 v9, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v9 = U(r0); }
	// 280: v_cvt_pkrtz_f16_f32_e32 v2, v18, v12
	if (ex) { v2 = pkrtz(F(v18), F(v12)); }
	// 281: v_and_or_b32 v0, 0xff, v0, v7
	if (ex) { v0 = ((0x000000ffu & v0) | v7); }
	// 282: v_cvt_pk_u8_f32 v1, v3, 3, v1
	if (ex) { v1 = cvt_pk_u8(F(v3), 0x00000003u, v1); }
	// 283: v_cvt_pk_u8_f32 v3, v4, 3, v6
	if (ex) { v3 = cvt_pk_u8(F(v4), 0x00000003u, v6); }
	// 284: v_cvt_pk_u8_f32 v4, v9, 0, v8
	if (ex) { v4 = cvt_pk_u8(F(v9), 0x00000000u, v8); }
	ex = m38; // 285: s_mov_b64 exec, s[38:39]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 286: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 287: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v1, 0u, 0u, 0u); // 288: exp mrt2 v1, off, off, off
	if (ex) mrt3 = uvec4(v0, 0u, 0u, 0u); // 289: exp mrt3 v0, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 290: exp mrt4 v2, v2, off, off done compr
}
