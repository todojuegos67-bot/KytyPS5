// GENERADO por tools/rn/escena/gen.py desde b0e40dae1aa29344 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	s65 = 0x3f733333u; // 6: s_mov_b32 s65, 0x3f733333
	// 8: s_load_dwordx2 vcc, s[52:53], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 9: s_load_dwordx2 s[60:61], s[56:57], 0x30
	s60 = ubo(2);
	s61 = ubo(3);
	// 10: s_load_dwordx2 s[58:59], s[56:57], 0x108
	s58 = ubo(4);
	s59 = ubo(5);
	// 11: s_load_dword s64, s[56:57], 0x110
	s64 = ubo(6);
	// 12: s_load_dwordx4 s[40:43], s[56:57], 0xf8
	s40 = ubo(7);
	s41 = ubo(8);
	s42 = ubo(9);
	s43 = ubo(10);
	// 13: s_load_dwordx4 s[44:47], s[56:57], 0x20
	s44 = ubo(11);
	s45 = ubo(12);
	s46 = ubo(13);
	s47 = ubo(14);
	// 18: s_load_dwordx2 s[62:63], s[56:57], 0x58
	s62 = ubo(15);
	s63 = ubo(16);
	// 19: s_load_dwordx4 s[48:51], s[56:57], 0xb0
	s48 = ubo(17);
	s49 = ubo(18);
	s50 = ubo(19);
	s51 = ubo(20);
	m54 = ex; // 21: s_mov_b64 s[54:55], exec
	ex = esc_exec_vivo(); // 22: s_wqm_b64 exec, exec
	if (ex) v6 = imov(4, 2, 2); // 23: v_interp_mov_f32_e32 v6, p0, attr4.z
	if (ex) v9 = imov(4, 2, 0); // 24: v_interp_mov_f32_e32 v9, p10, attr4.z
	if (ex) v13 = imov(4, 2, 1); // 25: v_interp_mov_f32_e32 v13, p20, attr4.z
	if (ex) v5 = imov(2, 1, 2); // 26: v_interp_mov_f32_e32 v5, p0, attr2.y
	if (ex) v11 = imov(2, 1, 0); // 27: v_interp_mov_f32_e32 v11, p10, attr2.y
	// 28: v_cvt_f32_u32_sdwa v7, v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v7 = U(float(((v6 >> 0u) & 0xffffu))); }
	// 29: v_cvt_f32_u32_sdwa v8, v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v8 = U(float(((v6 >> 16u) & 0xffffu))); }
	// 30: v_cvt_f32_u32_sdwa v12, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v12 = U(float(((v9 >> 16u) & 0xffffu))); }
	// 31: v_cvt_f32_u32_sdwa v9, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v9 = U(float(((v9 >> 0u) & 0xffffu))); }
	// 32: v_fma_mix_f32 v14, 1.0, v11, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v5))); v14 = U(r0); }
	// 33: v_mul_f32_e32 v17, 0x37800080, v7
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v7)); v17 = U(r0); }
	// 34: v_fma_mix_f32 v15, 1.0, v11, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v5 >> 16u)))); v15 = U(r0); }
	// 35: v_mul_f32_e32 v18, 0x37800080, v8
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v8)); v18 = U(r0); }
	if (ex) v8 = imov(2, 1, 1); // 36: v_interp_mov_f32_e32 v8, p20, attr2.y
	// 37: v_cvt_f32_u32_sdwa v6, v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v6 = U(float(((v13 >> 16u) & 0xffffu))); }
	// 38: v_mad_f32 v16, 0x37800080, v9, -v17
	if (ex) { precise float r0 = F(0x37800080u) * F(v9); precise float r1 = r0 + (-F(v17)); v16 = U(r1); }
	// 39: v_cvt_f32_u32_sdwa v13, v13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v13 = U(float(((v13 >> 0u) & 0xffffu))); }
	// 40: v_fma_mix_f32 v14, v0, v14, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v5)); v14 = U(r0); }
	// 41: v_mad_f32 v12, 0x37800080, v12, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v12); precise float r1 = r0 + (-F(v18)); v12 = U(r1); }
	// 42: v_mad_f32 v11, 0x37800080, v6, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v6); precise float r1 = r0 + (-F(v18)); v11 = U(r1); }
	// 43: v_fma_mix_f32 v21, v0, v15, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v5 >> 16u))); v21 = U(r0); }
	// 44: v_mad_f32 v13, 0x37800080, v13, -v17
	if (ex) { precise float r0 = F(0x37800080u) * F(v13); precise float r1 = r0 + (-F(v17)); v13 = U(r1); }
	// 45: v_fma_mix_f32 v15, 1.0, v8, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v5))); v15 = U(r0); }
	// 46: v_mac_f32_e32 v17, v16, v0
	if (ex) { precise float r0 = F(v16) * F(v0); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v7 = imov(2, 2, 1); // 47: v_interp_mov_f32_e32 v7, p20, attr2.z
	if (ex) v6 = imov(4, 0, 0); // 48: v_interp_mov_f32_e32 v6, p10, attr4.x
	// 49: v_mac_f32_e32 v18, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 50: v_mac_f32_e32 v14, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 51: v_mac_f32_e32 v17, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v9 = imov(4, 0, 1); // 52: v_interp_mov_f32_e32 v9, p20, attr4.x
	// 53: v_interp_p1_f32_e32 v19, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 54: v_interp_p1_f32_e32 v20, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 56: v_add_f32_e32 v10, vcc_lo, v14
	if (ex) { float r0 = esc_fadd(F(s106), F(v14)); v10 = U(r0); }
	// 57: v_mad_f32 v37, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 58: v_rcp_f32_e32 v34, s58
	if (ex) { v34 = U((1.0 / flush(F(s58)))); }
	if (ex) v19 = iattr(0, 2); // 59: v_interp_p2_f32_e32 v19, v1, attr0.z
	if (ex) v20 = iattr(0, 3); // 60: v_interp_p2_f32_e32 v20, v1, attr0.w
	// 61: v_mad_f32 v36, v1, v11, v18
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v18); v36 = U(r1); }
	// 62: v_fma_mix_f32 v11, 1.0, v8, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v5 >> 16u)))); v11 = U(r0); }
	if (ex) v8 = imov(2, 2, 2); // 63: v_interp_mov_f32_e32 v8, p0, attr2.z
	if (ex) v5 = imov(2, 2, 0); // 64: v_interp_mov_f32_e32 v5, p10, attr2.z
	// 65: v_rcp_f32_e32 v35, s50
	if (ex) { v35 = U((1.0 / flush(F(s50)))); }
	// 66: v_mov_b32_e32 v33, 0x3f4ccccd
	if (ex) { v33 = 0x3f4ccccdu; }
	// 67: v_mac_f32_e32 v21, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 68: v_fma_mix_f32 v11, 1.0, v7, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v8))); v11 = U(r0); }
	// 69: v_fma_mix_f32 v12, 1.0, v5, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v8))); v12 = U(r0); }
	// 70: v_fma_mix_f32 v13, 1.0, v5, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v8 >> 16u)))); v13 = U(r0); }
	// 71: v_sub_f32_e32 v5, vcc_lo, v10
	if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v5 = U(r0); }
	// 72: v_add_f32_e32 v15, vcc_hi, v21
	if (ex) { float r0 = esc_fadd(F(s107), F(v21)); v15 = U(r0); }
	if (ex) v10 = imov(4, 0, 2); // 73: v_interp_mov_f32_e32 v10, p0, attr4.x
	// 74: v_fma_mix_f32 v17, v0, v12, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v8)); v17 = U(r0); }
	// 75: s_load_dword vcc_lo, s[52:53], 0x2d8
	s106 = ubo(21);
	// 76: v_mul_f32_e32 v18, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v18 = U(r0); }
	// 77: v_fma_mix_f32 v23, v0, v13, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32((v8 >> 16u))); v23 = U(r0); }
	// 78: v_fma_mix_f32 v16, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v16 = U(r0); }
	// 79: v_mac_f32_e32 v17, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 80: v_fma_mix_f32 v11, 1.0, v9, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	// 81: v_fma_mix_f32 v13, 1.0, v7, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v8 >> 16u)))); v13 = U(r0); }
	// 82: v_sub_f32_e32 v7, vcc_hi, v15
	if (ex) { float r0 = esc_fsub(F(s107), F(v15)); v7 = U(r0); }
	// 83: v_fma_mix_f32 v15, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v15 = U(r0); }
	// 85: v_add_f32_e32 v12, vcc_lo, v17
	if (ex) { float r0 = esc_fadd(F(s106), F(v17)); v12 = U(r0); }
	if (ex) v8 = imov(4, 1, 1); // 86: v_interp_mov_f32_e32 v8, p20, attr4.y
	// 87: v_fma_mix_f32 v6, 1.0, v9, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v10))); v6 = U(r0); }
	if (ex) v9 = imov(4, 1, 2); // 88: v_interp_mov_f32_e32 v9, p0, attr4.y
	// 89: v_mac_f32_e32 v18, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 90: v_fma_mix_f32 v27, v0, v15, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v10)); v27 = U(r0); }
	if (ex) v15 = imov(4, 1, 0); // 91: v_interp_mov_f32_e32 v15, p10, attr4.y
	// 92: v_fma_mix_f32 v28, v0, v16, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v10 >> 16u))); v28 = U(r0); }
	// 93: v_sub_f32_e32 v10, vcc_lo, v12
	if (ex) { float r0 = esc_fsub(F(s106), F(v12)); v10 = U(r0); }
	if (ex) v12 = imov(2, 3, 0); // 94: v_interp_mov_f32_e32 v12, p10, attr2.w
	if (ex) v16 = imov(3, 0, 2); // 95: v_interp_mov_f32_e32 v16, p0, attr3.x
	// 96: v_fma_mix_f32 v14, 1.0, v15, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 97: v_fma_mix_f32 v15, 1.0, v15, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v9))); v15 = U(r0); }
	// 98: v_mac_f32_e32 v18, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 99: v_mac_f32_e32 v27, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 100: v_mac_f32_e32 v28, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 101: v_fma_mix_f32 v11, 1.0, v8, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v9))); v11 = U(r0); }
	// 102: v_fma_mix_f32 v29, v0, v15, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v9)); v29 = U(r0); }
	// 103: v_mac_f32_e32 v23, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 104: v_fma_mix_f32 v13, 1.0, v8, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v9 >> 16u)))); v13 = U(r0); }
	// 105: v_rsq_f32_e32 v8, v18
	if (ex) { v8 = U(inversesqrt(flush(F(v18)))); }
	// 106: s_load_dword vcc_lo, s[56:57], 0x68
	s106 = ubo(22);
	// 107: v_mac_f32_e32 v29, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 108: v_mul_f32_e32 v17, v23, v28
	if (ex) { float r0 = esc_fmul(F(v23), F(v28)); v17 = U(r0); }
	// 110: v_rcp_f32_e32 v43, vcc_lo
	if (ex) { v43 = U((1.0 / flush(F(s106)))); }
	// 111: s_load_dwordx2 vcc, s[36:37], null
	s106 = ubo(23);
	s107 = ubo(24);
	// 112: v_fma_mix_f32 v26, v0, v14, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v9 >> 16u))); v26 = U(r0); }
	if (ex) v14 = imov(2, 3, 1); // 113: v_interp_mov_f32_e32 v14, p20, attr2.w
	// 114: v_mul_f32_e32 v9, v8, v5
	if (ex) { float r0 = esc_fmul(F(v8), F(v5)); v9 = U(r0); }
	// 115: v_mul_f32_e32 v5, v8, v10
	if (ex) { float r0 = esc_fmul(F(v8), F(v10)); v5 = U(r0); }
	// 116: v_mul_f32_e32 v10, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v10 = U(r0); }
	if (ex) v7 = imov(2, 3, 2); // 117: v_interp_mov_f32_e32 v7, p0, attr2.w
	// 118: v_cvt_f32_i32_e32 v8, v16
	if (ex) { v8 = U(float(int(v16))); }
	// 119: v_mul_f32_e32 v11, v23, v9
	if (ex) { float r0 = esc_fmul(F(v23), F(v9)); v11 = U(r0); }
	// 121: v_mad_f32 v4, vcc_lo, v4, vcc_hi
	if (ex) { precise float r0 = F(s106) * F(v4); precise float r1 = r0 + F(s107); v4 = U(r1); }
	// 122: s_load_dword vcc_hi, s[56:57], 0x14
	s107 = ubo(25);
	// 123: v_fma_mix_f32 v15, 1.0, v12, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v7))); v15 = U(r0); }
	// 124: v_fma_mix_f32 v16, 1.0, v12, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v7 >> 16u)))); v16 = U(r0); }
	// 125: v_fma_mix_f32 v12, 1.0, v14, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v7))); v12 = U(r0); }
	// 126: v_fma_mix_f32 v14, 1.0, v14, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v7 >> 16u)))); v14 = U(r0); }
	// 127: v_sub_f32_sdwa v4, 1.0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 128: v_fma_mix_f32 v24, v0, v15, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v7)); v24 = U(r0); }
	// 129: v_mul_f32_e32 v15, v27, v9
	if (ex) { float r0 = esc_fmul(F(v27), F(v9)); v15 = U(r0); }
	// 130: v_fma_mix_f32 v25, v0, v16, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v7 >> 16u))); v25 = U(r0); }
	// 131: v_interp_p1_f32_e32 v7, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 132: s_load_dword vcc_lo, s[56:57], 0xc0
	s106 = ubo(26);
	// 133: v_mac_f32_e32 v24, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 134: v_mad_f32 v6, v28, v10, v15
	if (ex) { precise float r0 = F(v28) * F(v10); precise float r1 = r0 + F(v15); v6 = U(r1); }
	// 135: v_mac_f32_e32 v25, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	if (ex) v7 = iattr(0, 0); // 136: v_interp_p2_f32_e32 v7, v1, attr0.x
	// 137: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 138: v_mul_f32_e32 v15, v24, v29
	if (ex) { float r0 = esc_fmul(F(v24), F(v29)); v15 = U(r0); }
	// 139: v_mac_f32_e64 v17, -v24, v27
	if (ex) { precise float r0 = (-F(v24)) * F(v27); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 140: v_mul_f32_e32 v14, v25, v27
	if (ex) { float r0 = esc_fmul(F(v25), F(v27)); v14 = U(r0); }
	// 141: v_mac_f32_e32 v6, v5, v29
	if (ex) { precise float r0 = F(v5) * F(v29); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 142: v_mac_f32_e32 v11, v10, v24
	if (ex) { precise float r0 = F(v10) * F(v24); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 143: v_mac_f32_e64 v15, -v25, v28
	if (ex) { precise float r0 = (-F(v25)) * F(v28); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 144: v_mul_f32_e32 v30, v8, v17
	if (ex) { float r0 = esc_fmul(F(v8), F(v17)); v30 = U(r0); }
	// 145: v_mac_f32_e64 v14, -v23, v29
	if (ex) { precise float r0 = (-F(v23)) * F(v29); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 146: v_mul_f32_e32 v12, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v12 = U(r0); }
	// 147: v_mad_f32 v39, s59, v7, s42
	if (ex) { precise float r0 = F(s59) * F(v7); precise float r1 = r0 + F(s42); v39 = U(r1); }
	// 148: v_mul_f32_e32 v32, v8, v15
	if (ex) { float r0 = esc_fmul(F(v8), F(v15)); v32 = U(r0); }
	// 149: v_mac_f32_e32 v11, v5, v25
	if (ex) { precise float r0 = F(v5) * F(v25); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 150: v_mul_f32_e32 v31, v8, v14
	if (ex) { float r0 = esc_fmul(F(v8), F(v14)); v31 = U(r0); }
	// 151: v_interp_p1_f32_e32 v8, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 152: v_mad_f32 v21, s60, v7, s46
	if (ex) { precise float r0 = F(s60) * F(v7); precise float r1 = r0 + F(s46); v21 = U(r1); }
	// 153: v_mul_f32_e32 v18, v32, v9
	if (ex) { float r0 = esc_fmul(F(v32), F(v9)); v18 = U(r0); }
	if (ex) v9 = imov(4, 3, 0); // 154: v_interp_mov_f32_e32 v9, p10, attr4.w
	// 155: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	if (ex) v8 = iattr(0, 1); // 156: v_interp_p2_f32_e32 v8, v1, attr0.y
	// 157: v_mov_b32_e32 v42, 1.0
	if (ex) { v42 = 0x3f800000u; }
	// 158: v_mac_f32_e32 v18, v10, v31
	if (ex) { precise float r0 = F(v10) * F(v31); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 159: v_cvt_f32_u32_sdwa v9, v9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v9 = U(float(((v9 >> 0u) & 0xffffu))); }
	// 160: v_mac_f32_e32 v26, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 161: v_sub_f32_sdwa v13, s61, s60 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s61), F(s60)); v13 = U(r0); }
	// 162: v_mad_f32 v40, s64, v8, s43
	if (ex) { precise float r0 = F(s64) * F(v8); precise float r1 = r0 + F(s43); v40 = U(r1); }
	// 163: v_mad_f32 v22, s61, v8, s47
	if (ex) { precise float r0 = F(s61) * F(v8); precise float r1 = r0 + F(s47); v22 = U(r1); }
	// 165: v_mad_f32 v17, 0.5, v13, s60
	if (ex) { precise float r0 = F(0x3f000000u) * F(v13); precise float r1 = r0 + F(s60); v17 = U(r1); }
	// 166: v_mad_f32 v13, v30, v5, v18
	if (ex) { precise float r0 = F(v30) * F(v5); precise float r1 = r0 + F(v18); v13 = U(r1); }
	// 167: image_sample v18, v[39:40], s[16:23], s[32:35] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v39), F(v40))); if (ex) { v18 = U(r[2]); } }
	// 168: image_sample v15, v[21:22], s[0:7], s[32:35] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v21), F(v22))); if (ex) { v15 = U(r[2]); } }
	// 169: v_rcp_f32_e32 v5, v17
	if (ex) { v5 = U((1.0 / flush(F(v17)))); }
	// 170: v_mac_f32_e32 v12, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 171: v_mul_f32_e32 v17, s63, v4
	if (ex) { float r0 = esc_fmul(F(s63), F(v4)); v17 = U(r0); }
	// 172: v_mul_f32_e32 v5, s45, v5
	if (ex) { float r0 = esc_fmul(F(s45), F(v5)); v5 = U(r0); }
	// 173: v_mac_f32_e32 v12, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 174: v_mul_f32_e32 v21, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v21 = U(r0); }
	// 175: v_sub_f32_sdwa v5, s64, s59 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s64), F(s59)); v5 = U(r0); }
	// 176: v_rsq_f32_e32 v14, v12
	if (ex) { v14 = U(inversesqrt(flush(F(v12)))); }
	// 177: image_sample v[10:12], v[19:20], s[8:15], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v19), F(v20))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 178: v_mad_f32 v22, 0.5, v5, s59
	if (ex) { precise float r0 = F(0x3f000000u) * F(v5); precise float r1 = r0 + F(s59); v22 = U(r1); }
	if (ex) v5 = imov(4, 3, 1); // 179: v_interp_mov_f32_e32 v5, p20, attr4.w
	// 180: v_mul_f32_e32 v16, v14, v6
	if (ex) { float r0 = esc_fmul(F(v14), F(v6)); v16 = U(r0); }
	if (ex) v6 = imov(4, 3, 2); // 181: v_interp_mov_f32_e32 v6, p0, attr4.w
	// 182: v_rcp_f32_e32 v22, v22
	if (ex) { v22 = U((1.0 / flush(F(v22)))); }
	// 183: v_cvt_f32_u32_sdwa v5, v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v5 = U(float(((v5 >> 0u) & 0xffffu))); }
	// 184: v_cvt_f32_u32_sdwa v6, v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v6 = U(float(((v6 >> 0u) & 0xffffu))); }
	// 185: v_mul_f32_e32 v22, s41, v22
	if (ex) { float r0 = esc_fmul(F(s41), F(v22)); v22 = U(r0); }
	// 186: v_mul_f32_e32 v39, 0x37800080, v6
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v6)); v39 = U(r0); }
	// 187: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 188: v_mul_f32_e32 v22, v22, v4
	if (ex) { float r0 = esc_fmul(F(v22), F(v4)); v22 = U(r0); }
	// 189: v_mov_b32_e32 v4, 1.0
	if (ex) { v4 = 0x3f800000u; }
	// 190: v_mad_f32 v9, 0x37800080, v9, -v39
	if (ex) { precise float r0 = F(0x37800080u) * F(v9); precise float r1 = r0 + (-F(v39)); v9 = U(r1); }
	// 191: v_mad_f32 v40, 0x37800080, v5, -v39
	if (ex) { precise float r0 = F(0x37800080u) * F(v5); precise float r1 = r0 + (-F(v39)); v40 = U(r1); }
	// 192: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 193: v_mad_f32 v44, v0, v9, v39
	if (ex) { precise float r0 = F(v0) * F(v9); precise float r1 = r0 + F(v39); v44 = U(r1); }
	// 194: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 195: v_mac_f32_e32 v44, v40, v1
	if (ex) { precise float r0 = F(v40) * F(v1); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 197: v_subrev_f32_e32 v40, s40, v18
	if (ex) { float r0 = esc_fsub(F(v18), F(s40)); v40 = U(r0); }
	// 199: v_subrev_f32_e32 v46, s44, v15
	if (ex) { float r0 = esc_fsub(F(v15), F(s44)); v46 = U(r0); }
	// 200: v_sub_f32_e32 v39, v15, v37
	if (ex) { float r0 = esc_fsub(F(v15), F(v37)); v39 = U(r0); }
	// 201: v_mad_f32 v45, 2.0, v44, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v44); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 202: v_mov_b32_e32 v44, 1.0
	if (ex) { v44 = 0x3f800000u; }
	// 203: v_mul_f32_e32 v22, v22, v40
	if (ex) { float r0 = esc_fmul(F(v22), F(v40)); v22 = U(r0); }
	// 204: v_mul_f32_sdwa v18, v21, v46 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v21), F(v46)); float om = esc_fmul(r0, 2.0); v18 = U(om); }
	// 205: v_mad_f32 v21, -v43, v39, 1.0 clamp
	if (ex) { precise float r0 = (-F(v43)) * F(v39); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
	// 206: v_sub_f32_e32 v39, v15, v45
	if (ex) { float r0 = esc_fsub(F(v15), F(v45)); v39 = U(r0); }
	// 208: v_subrev_f32_e32 v40, s62, v12
	if (ex) { float r0 = esc_fsub(F(v12), F(s62)); v40 = U(r0); }
	// 209: v_sub_f32_e32 v15, v12, v15
	if (ex) { float r0 = esc_fsub(F(v12), F(v15)); v15 = U(r0); }
	// 210: v_mul_f32_e32 v17, v17, v40
	if (ex) { float r0 = esc_fmul(F(v17), F(v40)); v17 = U(r0); }
	// 211: v_mac_f32_e32 v39, v15, v21
	if (ex) { precise float r0 = F(v15) * F(v21); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 212: v_mad_f32 v17, 2.0, v17, -v18
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + (-F(v18)); v17 = U(r1); }
	// 213: v_mul_f32_sdwa v15, v34, v39 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v34), F(v39)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 214: v_mac_f32_e32 v18, v17, v21
	if (ex) { precise float r0 = F(v17) * F(v21); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 215: v_mul_f32_e32 v17, 2.0, v22
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v22)); v17 = U(r0); }
	// 216: v_mad_f32 v18, 2.0, v22, -v18
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 217: v_mac_f32_e64 v17, v18, -v15
	if (ex) { precise float r0 = F(v18) * (-F(v15)); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 219: v_mul_f32_sdwa v15, vcc_hi, v17 div:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v17)); float om = esc_fmul(r0, 0.5); v15 = U(om); }
	// 220: v_mul_f32_sdwa v14, v14, -v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v14), (-F(v15))); v14 = U(r0); }
	// 221: v_mad_f32 v39, v16, v15, v7
	if (ex) { precise float r0 = F(v16) * F(v15); precise float r1 = r0 + F(v7); v39 = U(r1); }
	// 222: v_mad_f32 v40, v14, v13, v8
	if (ex) { precise float r0 = F(v14) * F(v13); precise float r1 = r0 + F(v8); v40 = U(r1); }
	// 223: v_mad_f32 v7, s60, v39, s46
	if (ex) { precise float r0 = F(s60) * F(v39); precise float r1 = r0 + F(s46); v7 = U(r1); }
	// 224: v_mad_f32 v21, s51, v39, s48
	if (ex) { precise float r0 = F(s51) * F(v39); precise float r1 = r0 + F(s48); v21 = U(r1); }
	// 225: v_mad_f32 v8, s61, v40, s47
	if (ex) { precise float r0 = F(s61) * F(v40); precise float r1 = r0 + F(s47); v8 = U(r1); }
	// 226: v_mad_f32 v22, vcc_lo, v40, s49
	if (ex) { precise float r0 = F(s106) * F(v40); precise float r1 = r0 + F(s49); v22 = U(r1); }
	// 227: image_sample v[16:18], v[7:8], s[0:7], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); v18 = U(r[2]); } }
	// 228: image_sample v[13:15], v[21:22], s[24:31], s[32:35] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v21), F(v22))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 230: v_sub_f32_e32 v46, v18, v37
	if (ex) { float r0 = esc_fsub(F(v18), F(v37)); v46 = U(r0); }
	// 231: v_sub_f32_e32 v37, v18, v45
	if (ex) { float r0 = esc_fsub(F(v18), F(v45)); v37 = U(r0); }
	// 232: v_sub_f32_e32 v18, v12, v18
	if (ex) { float r0 = esc_fsub(F(v12), F(v18)); v18 = U(r0); }
	// 234: v_mac_f32_e32 v15, 2.0, v36
	if (ex) { precise float r0 = F(0x40000000u) * F(v36); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 235: v_mad_f32 v12, -v43, v46, 1.0 clamp
	if (ex) { precise float r0 = (-F(v43)) * F(v46); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v12 = U(cl); }
	// 236: v_mul_f32_e32 v36, v43, v46
	if (ex) { float r0 = esc_fmul(F(v43), F(v46)); v36 = U(r0); }
	// 237: v_add_f32_e32 v15, -1.0, v15
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v15)); v15 = U(r0); }
	// 238: v_mac_f32_e32 v37, v18, v12
	if (ex) { precise float r0 = F(v18) * F(v12); precise float r1 = r0 + F(v37); v37 = U(r1); }
	m0 = ex && (F(s65) <= F(v36)); // 239: v_cmp_le_f32_sdwa s[0:1], s65, v36 src0_sel:DWORD src1_sel:DWORD
	// 240: v_mul_f32_e32 v15, v35, v15
	if (ex) { float r0 = esc_fmul(F(v35), F(v15)); v15 = U(r0); }
	// 241: v_mul_f32_e32 v35, v34, v37
	if (ex) { float r0 = esc_fmul(F(v34), F(v37)); v35 = U(r0); }
	// 242: v_mad_f32 v18, -v34, v37, 1.0 clamp
	if (ex) { precise float r0 = (-F(v34)) * F(v37); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 243: v_cndmask_b32_e64 v12, v12, 0, s[0:1]
	if (ex) { v12 = (m0 ? 0x00000000u : v12); }
	m106 = ex && (F(0x3d4ccccdu) >= F(v15)); // 244: v_cmp_ge_f32_e32 vcc, 0x3d4ccccd, v15
	// 245: v_max_f32_sdwa v15, 0, v15 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v15)), 0.0, 1.0); v15 = U(cl); }
	m4 = ex && !(F(v35) >= F(s65)); // 246: v_cmp_nge_f32_sdwa s[4:5], v35, s65 src0_sel:DWORD src1_sel:DWORD
	m2 = ex && (F(s65) <= F(v12)); // 247: v_cmp_le_f32_sdwa s[2:3], s65, v12 src0_sel:DWORD src1_sel:DWORD
	// 248: v_cndmask_b32_sdwa v34, v15, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? 0x00000000u : v15); }
	// 249: v_cndmask_b32_e64 v15, 0, v18, s[4:5]
	if (ex) { v15 = (m4 ? v18 : 0x00000000u); }
	// 250: v_cndmask_b32_e64 v37, v12, 1.0, s[2:3]
	if (ex) { v37 = (m2 ? 0x3f800000u : v12); }
	m4 = ex && (F(s65) <= F(v15)); // 251: v_cmp_le_f32_sdwa s[4:5], s65, v15 src0_sel:DWORD src1_sel:DWORD
	// 252: v_cndmask_b32_e64 v12, v15, 1.0, s[4:5]
	if (ex) { v12 = (m4 ? 0x3f800000u : v15); }
	m6 = ex && (F(s65) <= F(v12)); // 253: v_cmp_le_f32_sdwa s[6:7], s65, v12 src0_sel:DWORD src1_sel:DWORD
	// 254: v_cndmask_b32_e64 v12, v12, 1.0, s[6:7]
	if (ex) { v12 = (m6 ? 0x3f800000u : v12); }
	m8 = ex && (F(s65) <= F(v12)); // 255: v_cmp_le_f32_sdwa s[8:9], s65, v12 src0_sel:DWORD src1_sel:DWORD
	m106 = m8 || m106; // 256: s_or_b64 vcc, s[8:9], vcc
	// 257: v_cndmask_b32_e64 v18, v12, 1.0, s[8:9]
	if (ex) { v18 = (m8 ? 0x3f800000u : v12); }
	// 258: v_cndmask_b32_sdwa v36, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v36 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = m6 || m0; // 259: s_or_b64 vcc, s[6:7], s[0:1]
	// 260: v_cndmask_b32_sdwa v45, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v45 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = !(m4 || m2); // 261: s_nor_b64 vcc, s[4:5], s[2:3]
	m106 = ex; ex = ex && m106; // 262: s_and_saveexec_b64 vcc, vcc
	// 266: image_sample v[4:6], v[7:8], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 269: image_sample v[7:9], v[7:8], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v7), F(v8))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 270: v_mov_b32_e32 v44, v17
	if (ex) { v44 = v17; }
	// 271: v_mov_b32_e32 v33, v16
	if (ex) { v33 = v16; }
	// 273: v_mad_f32 v38, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 274: v_mad_f32 v41, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 275: v_mul_f32_e32 v7, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v7 = U(r0); }
	// 276: v_mac_f32_e32 v7, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 277: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 278: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 279: v_sqrt_f32_e32 v42, v7
	if (ex) { v42 = U(sqrt(flush(F(v7)))); }
	ex = m106; // 280: s_mov_b64 exec, vcc
	// 281: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 282: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	// 283: v_mov_b32_e32 v7, 0x3f4ccccd
	if (ex) { v7 = 0x3f4ccccdu; }
	// 284: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 285: v_mov_b32_e32 v46, 0
	if (ex) { v46 = 0x00000000u; }
	// 286: v_mov_b32_e32 v47, 1.0
	if (ex) { v47 = 0x3f800000u; }
	// 287: v_mov_b32_e32 v43, 1.0
	if (ex) { v43 = 0x3f800000u; }
	// 288: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 289: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	ex = ex && (0x00000000u != v45); // 290: v_cmpx_ne_u32_e32 0, v45
	// 292: s_load_dwordx4 s[8:11], s[56:57], 0x40
	s8 = ubo(27);
	s9 = ubo(28);
	s10 = ubo(29);
	// 295: image_sample v[15:17], v[19:20], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v19), F(v20))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 297: v_mul_f32_e32 v43, s8, v15
	if (ex) { float r0 = esc_fmul(F(s8), F(v15)); v43 = U(r0); }
	// 298: v_mul_f32_e32 v16, s9, v16
	if (ex) { float r0 = esc_fmul(F(s9), F(v16)); v16 = U(r0); }
	// 299: v_mul_f32_e32 v8, s10, v17
	if (ex) { float r0 = esc_fmul(F(s10), F(v17)); v8 = U(r0); }
	// 301: v_mov_b32_e32 v15, v11
	if (ex) { v15 = v11; }
	// 302: v_mov_b32_e32 v7, v10
	if (ex) { v7 = v10; }
	// 304: image_sample v[10:12], v[19:20], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v19), F(v20))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 306: v_mad_f32 v17, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v17 = U(r1); }
	// 307: v_mad_f32 v46, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v46 = U(r1); }
	// 308: v_mul_f32_e32 v10, v17, v17
	if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v10 = U(r0); }
	// 309: v_mac_f32_e32 v10, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 310: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 311: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 312: v_sqrt_f32_e32 v47, v10
	if (ex) { v47 = U(sqrt(flush(F(v10)))); }
	ex = m106; // 313: s_mov_b64 exec, vcc
	// 314: v_sub_f32_e32 v17, v17, v38
	if (ex) { float r0 = esc_fsub(F(v17), F(v38)); v17 = U(r0); }
	// 315: v_sub_f32_e32 v19, v46, v41
	if (ex) { float r0 = esc_fsub(F(v46), F(v41)); v19 = U(r0); }
	// 316: v_sub_f32_e32 v20, v47, v42
	if (ex) { float r0 = esc_fsub(F(v47), F(v42)); v20 = U(r0); }
	// 317: v_sub_f32_e32 v11, v43, v4
	if (ex) { float r0 = esc_fsub(F(v43), F(v4)); v11 = U(r0); }
	// 318: v_sub_f32_e32 v10, v16, v5
	if (ex) { float r0 = esc_fsub(F(v16), F(v5)); v10 = U(r0); }
	// 319: v_mad_f32 v16, v37, v17, v38
	if (ex) { precise float r0 = F(v37) * F(v17); precise float r1 = r0 + F(v38); v16 = U(r1); }
	// 320: v_mad_f32 v17, v37, v19, v41
	if (ex) { precise float r0 = F(v37) * F(v19); precise float r1 = r0 + F(v41); v17 = U(r1); }
	// 321: v_sub_f32_e32 v38, v8, v6
	if (ex) { float r0 = esc_fsub(F(v8), F(v6)); v38 = U(r0); }
	// 322: v_mad_f32 v19, v37, v20, v42
	if (ex) { precise float r0 = F(v37) * F(v20); precise float r1 = r0 + F(v42); v19 = U(r1); }
	// 323: v_sub_f32_e32 v20, v7, v33
	if (ex) { float r0 = esc_fsub(F(v7), F(v33)); v20 = U(r0); }
	// 324: v_mad_f32 v7, v37, v11, v4
	if (ex) { precise float r0 = F(v37) * F(v11); precise float r1 = r0 + F(v4); v7 = U(r1); }
	// 325: v_mul_f32_e32 v4, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v4 = U(r0); }
	// 326: v_mad_f32 v8, v37, v10, v5
	if (ex) { precise float r0 = F(v37) * F(v10); precise float r1 = r0 + F(v5); v8 = U(r1); }
	// 327: v_sub_f32_e32 v5, v12, v9
	if (ex) { float r0 = esc_fsub(F(v12), F(v9)); v5 = U(r0); }
	// 328: v_sub_f32_e32 v12, v15, v44
	if (ex) { float r0 = esc_fsub(F(v15), F(v44)); v12 = U(r0); }
	// 329: v_mad_f32 v10, v37, v38, v6
	if (ex) { precise float r0 = F(v37) * F(v38); precise float r1 = r0 + F(v6); v10 = U(r1); }
	// 330: v_mad_f32 v38, v17, v17, v4
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v4); v38 = U(r1); }
	// 331: v_mad_f32 v11, v37, v20, v33
	if (ex) { precise float r0 = F(v37) * F(v20); precise float r1 = r0 + F(v33); v11 = U(r1); }
	// 332: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 333: v_mad_f32 v12, v37, v12, v44
	if (ex) { precise float r0 = F(v37) * F(v12); precise float r1 = r0 + F(v44); v12 = U(r1); }
	// 334: v_mov_b32_e32 v15, 1.0
	if (ex) { v15 = 0x3f800000u; }
	// 335: v_mac_f32_e32 v38, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 336: v_mov_b32_e32 v20, 0x3f4ccccd
	if (ex) { v20 = 0x3f4ccccdu; }
	// 337: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 338: v_mov_b32_e32 v42, 1.0
	if (ex) { v42 = 0x3f800000u; }
	// 339: v_mov_b32_e32 v41, 0
	if (ex) { v41 = 0x00000000u; }
	// 340: v_rsq_f32_e32 v43, v38
	if (ex) { v43 = U(inversesqrt(flush(F(v38)))); }
	// 341: v_mov_b32_e32 v38, 1.0
	if (ex) { v38 = 0x3f800000u; }
	// 342: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 343: v_mac_f32_e32 v9, v5, v37
	if (ex) { precise float r0 = F(v5) * F(v37); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 344: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 345: v_mul_f32_e32 v37, v43, v16
	if (ex) { float r0 = esc_fmul(F(v43), F(v16)); v37 = U(r0); }
	// 346: v_mul_f32_e32 v45, v43, v17
	if (ex) { float r0 = esc_fmul(F(v43), F(v17)); v45 = U(r0); }
	// 347: v_mul_f32_e32 v46, v43, v19
	if (ex) { float r0 = esc_fmul(F(v43), F(v19)); v46 = U(r0); }
	ex = ex && (0x00000000u != v36); // 348: v_cmpx_ne_u32_e32 0, v36
	// 350: s_load_dwordx4 s[8:11], s[56:57], 0x90
	s8 = ubo(30);
	s9 = ubo(31);
	s10 = ubo(32);
	// 353: image_sample v[4:6], v[21:22], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v21), F(v22))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 355: v_mul_f32_e32 v38, s8, v4
	if (ex) { float r0 = esc_fmul(F(s8), F(v4)); v38 = U(r0); }
	// 356: v_mul_f32_e32 v41, s9, v5
	if (ex) { float r0 = esc_fmul(F(s9), F(v5)); v41 = U(r0); }
	// 357: v_mul_f32_e32 v33, s10, v6
	if (ex) { float r0 = esc_fmul(F(s10), F(v6)); v33 = U(r0); }
	// 360: image_sample v[4:6], v[21:22], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v21), F(v22))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 361: v_mov_b32_e32 v15, v14
	if (ex) { v15 = v14; }
	// 362: v_mov_b32_e32 v20, v13
	if (ex) { v20 = v13; }
	// 364: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 365: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 366: v_mul_f32_e32 v13, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v13 = U(r0); }
	// 367: v_mac_f32_e32 v13, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 368: v_sub_f32_e32 v13, 1.0, v13
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v13)); v13 = U(r0); }
	// 369: v_max_f32_e32 v13, 0, v13
	if (ex) { v13 = U(fmax_e(F(0x00000000u), F(v13))); }
	// 370: v_sqrt_f32_e32 v42, v13
	if (ex) { v42 = U(sqrt(flush(F(v13)))); }
	ex = m106; // 371: s_mov_b64 exec, vcc
	m28 = m106; // 372: s_mov_b64 s[28:29], vcc
	// 373: v_sub_f32_e32 v13, v4, v37
	if (ex) { float r0 = esc_fsub(F(v4), F(v37)); v13 = U(r0); }
	// 374: v_sub_f32_e32 v19, v5, v45
	if (ex) { float r0 = esc_fsub(F(v5), F(v45)); v19 = U(r0); }
	// 375: v_sub_f32_e32 v21, v42, v46
	if (ex) { float r0 = esc_fsub(F(v42), F(v46)); v21 = U(r0); }
	// 376: v_sub_f32_e32 v4, v38, v7
	if (ex) { float r0 = esc_fsub(F(v38), F(v7)); v4 = U(r0); }
	// 377: v_sub_f32_e32 v14, v41, v8
	if (ex) { float r0 = esc_fsub(F(v41), F(v8)); v14 = U(r0); }
	// 378: v_mac_f32_e32 v37, v13, v34
	if (ex) { precise float r0 = F(v13) * F(v34); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 379: v_mac_f32_e32 v45, v19, v34
	if (ex) { precise float r0 = F(v19) * F(v34); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 380: v_mac_f32_e32 v46, v21, v34
	if (ex) { precise float r0 = F(v21) * F(v34); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 381: v_sub_f32_e32 v16, v33, v10
	if (ex) { float r0 = esc_fsub(F(v33), F(v10)); v16 = U(r0); }
	// 382: v_sub_f32_e32 v6, v6, v9
	if (ex) { float r0 = esc_fsub(F(v6), F(v9)); v6 = U(r0); }
	// 383: v_mul_f32_e32 v5, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v5 = U(r0); }
	// 384: v_sub_f32_e32 v22, v20, v11
	if (ex) { float r0 = esc_fsub(F(v20), F(v11)); v22 = U(r0); }
	// 385: v_sub_f32_e32 v15, v15, v12
	if (ex) { float r0 = esc_fsub(F(v15), F(v12)); v15 = U(r0); }
	// 386: v_mad_f32 v42, v34, v4, v7
	if (ex) { precise float r0 = F(v34) * F(v4); precise float r1 = r0 + F(v7); v42 = U(r1); }
	// 387: v_mad_f32 v43, v34, v14, v8
	if (ex) { precise float r0 = F(v34) * F(v14); precise float r1 = r0 + F(v8); v43 = U(r1); }
	// 388: v_mac_f32_e32 v5, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 389: v_mad_f32 v44, v34, v16, v10
	if (ex) { precise float r0 = F(v34) * F(v16); precise float r1 = r0 + F(v10); v44 = U(r1); }
	// 390: v_mad_f32 v17, v34, v6, v9
	if (ex) { precise float r0 = F(v34) * F(v6); precise float r1 = r0 + F(v9); v17 = U(r1); }
	// 391: v_mad_f32 v14, v34, v22, v11
	if (ex) { precise float r0 = F(v34) * F(v22); precise float r1 = r0 + F(v11); v14 = U(r1); }
	// 392: v_mad_f32 v15, v34, v15, v12
	if (ex) { precise float r0 = F(v34) * F(v15); precise float r1 = r0 + F(v12); v15 = U(r1); }
	// 393: v_mac_f32_e32 v5, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 394: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 395: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 396: v_mov_b32_e32 v10, 0x3f4ccccd
	if (ex) { v10 = 0x3f4ccccdu; }
	// 397: v_mov_b32_e32 v34, 0
	if (ex) { v34 = 0x00000000u; }
	// 398: v_rsq_f32_e32 v9, v5
	if (ex) { v9 = U(inversesqrt(flush(F(v5)))); }
	// 399: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 400: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 401: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 402: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 403: v_mul_f32_e32 v37, v9, v37
	if (ex) { float r0 = esc_fmul(F(v9), F(v37)); v37 = U(r0); }
	// 404: v_mul_f32_e32 v38, v9, v45
	if (ex) { float r0 = esc_fmul(F(v9), F(v45)); v38 = U(r0); }
	// 405: v_mul_f32_e32 v41, v9, v46
	if (ex) { float r0 = esc_fmul(F(v9), F(v46)); v41 = U(r0); }
	// 406: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	ex = ex && (F(0x3f733333u) > F(v35)); // 407: v_cmpx_gt_f32_e32 0x3f733333, v35
	// 409: v_mad_f32 v12, s59, v39, s42
	if (ex) { precise float r0 = F(s59) * F(v39); precise float r1 = r0 + F(s42); v12 = U(r1); }
	// 410: v_mad_f32 v13, s64, v40, s43
	if (ex) { precise float r0 = F(s64) * F(v40); precise float r1 = r0 + F(s43); v13 = U(r1); }
	// 412: s_load_dwordx4 s[24:27], s[56:57], 0xe0
	s24 = ubo(33);
	s25 = ubo(34);
	s26 = ubo(35);
	// 414: image_sample v[4:6], v[12:13], s[8:15], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 415: image_sample v[7:9], v[12:13], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 416: image_sample v[10:11], v[12:13], s[16:23], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 418: v_mad_f32 v34, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	// 419: v_mad_f32 v36, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 421: v_mul_f32_e32 v7, s24, v7
	if (ex) { float r0 = esc_fmul(F(s24), F(v7)); v7 = U(r0); }
	// 422: v_mul_f32_e32 v4, s25, v8
	if (ex) { float r0 = esc_fmul(F(s25), F(v8)); v4 = U(r0); }
	// 423: v_mul_f32_e32 v5, s26, v9
	if (ex) { float r0 = esc_fmul(F(s26), F(v9)); v5 = U(r0); }
	// 424: v_mul_f32_e32 v8, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v8 = U(r0); }
	// 425: v_mac_f32_e32 v8, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 426: v_sub_f32_e32 v8, 1.0, v8
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v8)); v8 = U(r0); }
	// 427: v_max_f32_e32 v8, 0, v8
	if (ex) { v8 = U(fmax_e(F(0x00000000u), F(v8))); }
	// 428: v_sqrt_f32_e32 v8, v8
	if (ex) { v8 = U(sqrt(flush(F(v8)))); }
	ex = m28; // 429: s_mov_b64 exec, s[28:29]
	// 430: s_load_dwordx2 vcc, s[52:53], 0x2a8
	s106 = ubo(36);
	s107 = ubo(37);
	// 431: v_sub_f32_e32 v9, v34, v37
	if (ex) { float r0 = esc_fsub(F(v34), F(v37)); v9 = U(r0); }
	// 432: v_sub_f32_e32 v12, v36, v38
	if (ex) { float r0 = esc_fsub(F(v36), F(v38)); v12 = U(r0); }
	// 433: v_sub_f32_e32 v34, v8, v41
	if (ex) { float r0 = esc_fsub(F(v8), F(v41)); v34 = U(r0); }
	// 434: v_interp_p1_f32_e32 v13, v0, attr1.y  (v_interp_p1: nada, como el emulador)
	// 435: v_interp_p1_f32_e32 v21, v0, attr1.z  (v_interp_p1: nada, como el emulador)
	// 436: v_mac_f32_e32 v37, v9, v18
	if (ex) { precise float r0 = F(v9) * F(v18); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 437: v_mac_f32_e32 v38, v12, v18
	if (ex) { precise float r0 = F(v12) * F(v18); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 438: v_mac_f32_e32 v41, v34, v18
	if (ex) { precise float r0 = F(v34) * F(v18); precise float r1 = r0 + F(v41); v41 = U(r1); }
	if (ex) v13 = iattr(1, 1); // 439: v_interp_p2_f32_e32 v13, v1, attr1.y
	if (ex) v21 = iattr(1, 2); // 440: v_interp_p2_f32_e32 v21, v1, attr1.z
	// 441: v_mul_f32_e32 v22, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v22 = U(r0); }
	// 442: v_interp_p1_f32_e32 v0, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 444: v_sub_f32_e32 v10, v10, v14
	if (ex) { float r0 = esc_fsub(F(v10), F(v14)); v10 = U(r0); }
	// 445: v_sub_f32_e32 v7, v7, v42
	if (ex) { float r0 = esc_fsub(F(v7), F(v42)); v7 = U(r0); }
	// 446: v_sub_f32_e32 v33, v4, v43
	if (ex) { float r0 = esc_fsub(F(v4), F(v43)); v33 = U(r0); }
	// 447: v_mad_f32 v9, v38, v38, v22
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v22); v9 = U(r1); }
	// 448: v_sub_f32_e32 v4, v5, v44
	if (ex) { float r0 = esc_fsub(F(v5), F(v44)); v4 = U(r0); }
	if (ex) v0 = iattr(1, 0); // 449: v_interp_p2_f32_e32 v0, v1, attr1.x
	// 450: v_rcp_f32_e32 v1, v21
	if (ex) { v1 = U((1.0 / flush(F(v21)))); }
	// 451: v_sub_f32_e32 v20, v6, v17
	if (ex) { float r0 = esc_fsub(F(v6), F(v17)); v20 = U(r0); }
	// 452: v_mac_f32_e32 v9, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 453: v_sub_f32_e32 v8, v11, v15
	if (ex) { float r0 = esc_fsub(F(v11), F(v15)); v8 = U(r0); }
	// 454: v_mac_f32_e32 v42, v7, v18
	if (ex) { precise float r0 = F(v7) * F(v18); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 455: v_mul_f32_e32 v19, v1, v13
	if (ex) { float r0 = esc_fmul(F(v1), F(v13)); v19 = U(r0); }
	// 456: v_mul_f32_e32 v0, v1, v0
	if (ex) { float r0 = esc_fmul(F(v1), F(v0)); v0 = U(r0); }
	// 457: v_rsq_f32_e32 v13, v9
	if (ex) { v13 = U(inversesqrt(flush(F(v9)))); }
	// 458: v_mac_f32_e32 v43, v33, v18
	if (ex) { precise float r0 = F(v33) * F(v18); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 459: v_mac_f32_e32 v44, v4, v18
	if (ex) { precise float r0 = F(v4) * F(v18); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 460: v_mad_f32 v19, -0.5, v19, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 461: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 462: v_mul_f32_e32 v16, v13, v38
	if (ex) { float r0 = esc_fmul(F(v13), F(v38)); v16 = U(r0); }
	// 463: v_mul_f32_e32 v11, v13, v41
	if (ex) { float r0 = esc_fmul(F(v13), F(v41)); v11 = U(r0); }
	// 464: v_mac_f32_e32 v17, v20, v18
	if (ex) { precise float r0 = F(v20) * F(v18); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 466: v_mad_f32 v19, v3, vcc_hi, -v19
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v19)); v19 = U(r1); }
	// 467: v_mad_f32 v0, vcc_lo, v2, -v0
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 468: v_mul_f32_e32 v2, v13, v37
	if (ex) { float r0 = esc_fmul(F(v13), F(v37)); v2 = U(r0); }
	// 469: v_mac_f32_e32 v14, v10, v18
	if (ex) { precise float r0 = F(v10) * F(v18); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 470: v_mac_f32_e32 v15, v8, v18
	if (ex) { precise float r0 = F(v8) * F(v18); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 471: v_mul_f32_e32 v9, v27, v2
	if (ex) { float r0 = esc_fmul(F(v27), F(v2)); v9 = U(r0); }
	// 472: v_mul_f32_e32 v1, v28, v2
	if (ex) { float r0 = esc_fmul(F(v28), F(v2)); v1 = U(r0); }
	// 473: v_mul_f32_e32 v3, v29, v2
	if (ex) { float r0 = esc_fmul(F(v29), F(v2)); v3 = U(r0); }
	// 474: v_mad_f32 v4, v32, v16, v9
	if (ex) { precise float r0 = F(v32) * F(v16); precise float r1 = r0 + F(v9); v4 = U(r1); }
	// 475: v_mac_f32_e32 v1, v16, v31
	if (ex) { precise float r0 = F(v16) * F(v31); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 476: v_mac_f32_e32 v3, v16, v30
	if (ex) { precise float r0 = F(v16) * F(v30); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 477: v_mac_f32_e32 v4, v11, v23
	if (ex) { precise float r0 = F(v11) * F(v23); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 478: v_mac_f32_e32 v1, v11, v24
	if (ex) { precise float r0 = F(v11) * F(v24); precise float r1 = r0 + F(v1); v1 = U(r1); }
	// 479: v_mac_f32_e32 v3, v11, v25
	if (ex) { precise float r0 = F(v11) * F(v25); precise float r1 = r0 + F(v3); v3 = U(r1); }
	// 480: v_mul_f32_e32 v11, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v11 = U(r0); }
	// 481: v_mac_f32_e32 v11, v1, v1
	if (ex) { precise float r0 = F(v1) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 482: v_mac_f32_e32 v11, v3, v3
	if (ex) { precise float r0 = F(v3) * F(v3); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 483: v_rsq_f32_e32 v13, v11
	if (ex) { v13 = U(inversesqrt(flush(F(v11)))); }
	// 484: v_mul_f32_e32 v11, v13, v4
	if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v11 = U(r0); }
	// 485: v_mul_f32_e32 v12, v13, v3
	if (ex) { float r0 = esc_fmul(F(v13), F(v3)); v12 = U(r0); }
	// 486: v_mul_f32_e32 v10, v13, v1
	if (ex) { float r0 = esc_fmul(F(v13), F(v1)); v10 = U(r0); }
	// 487: v_mad_f32 v2, |v13|, |v1|, |v11|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v1)); precise float r1 = r0 + abs(F(v11)); v2 = U(r1); }
	// 488: v_mac_f32_e64 v2, |v3|, |v13|
	if (ex) { precise float r0 = abs(F(v3)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 489: v_rcp_f32_e32 v2, v2
	if (ex) { v2 = U((1.0 / flush(F(v2)))); }
	// 490: v_mul_f32_e32 v9, v2, v12
	if (ex) { float r0 = esc_fmul(F(v2), F(v12)); v9 = U(r0); }
	// 491: v_mul_f32_e32 v11, v2, v11
	if (ex) { float r0 = esc_fmul(F(v2), F(v11)); v11 = U(r0); }
	// 492: v_mul_f32_e32 v10, v2, v10
	if (ex) { float r0 = esc_fmul(F(v2), F(v10)); v10 = U(r0); }
	// 493: v_mov_b32_e32 v2, v11
	if (ex) { v2 = v11; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 494: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 496: v_cmp_le_f32_e32 vcc, 0, v11
	// 497: v_add_f32_sdwa v2, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v2 = U(r0); }
	// 498: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 499: v_cndmask_b32_sdwa v2, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v2 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 500: v_cmp_le_f32_e32 vcc, 0, v10
	// 501: v_cndmask_b32_sdwa v10, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v9))) : v9); }
	ex = m28; // 502: s_mov_b64 exec, s[28:29]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 503: s_bfm_b32 vcc_lo, 4, 20
	// 504: v_fma_f32 v10, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 505: v_log_f32_sdwa v12, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v44))))); }
	// 506: v_log_f32_sdwa v7, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v43))))); }
	// 507: v_max_f32_sdwa v9, 0, v26 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v26)), 0.0, 1.0); v9 = U(cl); }
	// 508: v_add_f32_sdwa v6, |v23|, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v23)), abs(F(v24))); v6 = U(r0); }
	// 509: v_mad_f32 v11, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 510: v_mul_f32_e32 v12, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v12 = U(r0); }
	// 511: v_fma_f32 v10, 0.5, v2, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v2), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 512: v_mul_f32_e32 v2, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v2 = U(r0); }
	// 513: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 514: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 515: v_exp_f32_e32 v12, v12
	if (ex) { v12 = U(exp2(flush(F(v12)))); }
	// 516: v_log_f32_sdwa v8, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v42))))); }
	// 517: v_mad_f32 v9, 0x41700000, v9, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 518: v_add_f32_sdwa v6, v6, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v6), abs(F(v25))); v6 = U(r0); }
	// 519: v_and_b32_e32 v11, 0xfff, v11
	if (ex) { v11 = (0x00000fffu & v11); }
	// 520: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 521: v_mul_f32_e32 v5, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v5 = U(r0); }
	// 522: v_cvt_pk_u8_f32 v12, v2, 3, 0
	if (ex) { v12 = cvt_pk_u8(F(v2), 0x00000003u, 0x00000000u); }
	// 523: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 524: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 525: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 526: v_rcp_f32_e32 v2, v6
	if (ex) { v2 = U((1.0 / flush(F(v6)))); }
	// 527: v_lshlrev_b32_e32 v6, 12, v11
	if (ex) { v6 = (v11 << (0x0000000cu & 31u)); }
	// 528: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 529: v_max_f32_sdwa v11, 0, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v14)), 0.0, 1.0); v11 = U(cl); }
	// 530: v_cvt_pk_u8_f32 v5, v5, 2, v12
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v12); }
	// 531: v_mul_f32_e32 v7, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v7 = U(r0); }
	// 532: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 533: v_lshl_or_b32 v9, v9, 4, 0x8001
	if (ex) { v9 = ((v9 << (0x00000004u & 31u)) | 0x00008001u); }
	// 534: v_max_f32_sdwa v4, 0, v17 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v17)), 0.0, 1.0); v4 = U(cl); }
	// 535: v_mul_f32_e32 v3, v2, v25
	if (ex) { float r0 = esc_fmul(F(v2), F(v25)); v3 = U(r0); }
	// 536: v_and_or_b32 v6, 0xfff, v10, v6
	if (ex) { v6 = ((0x00000fffu & v10) | v6); }
	// 537: v_mul_f32_e32 v10, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v10 = U(r0); }
	// 538: v_cvt_pk_u8_f32 v5, v7, 1, v5
	if (ex) { v5 = cvt_pk_u8(F(v7), 0x00000001u, v5); }
	// 539: v_mul_f32_e32 v11, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v11 = U(r0); }
	// 540: v_and_or_b32 v8, 0xff0080f1, v9, vcc_lo
	if (ex) { v8 = ((0xff0080f1u & v9) | s106); }
	// 541: v_mul_f32_e32 v9, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v9 = U(r0); }
	// 542: v_mul_f32_e32 v7, v2, v23
	if (ex) { float r0 = esc_fmul(F(v2), F(v23)); v7 = U(r0); }
	// 543: v_cvt_pk_u8_f32 v4, v10, 3, v6
	if (ex) { v4 = cvt_pk_u8(F(v10), 0x00000003u, v6); }
	// 544: v_cvt_pk_u8_f32 v5, v11, 0, v5
	if (ex) { v5 = cvt_pk_u8(F(v11), 0x00000000u, v5); }
	// 545: v_mul_f32_e32 v6, v2, v24
	if (ex) { float r0 = esc_fmul(F(v2), F(v24)); v6 = U(r0); }
	// 546: v_cvt_pk_u8_f32 v2, v9, 3, v8
	if (ex) { v2 = cvt_pk_u8(F(v9), 0x00000003u, v8); }
	// 547: v_mov_b32_e32 v8, v7
	if (ex) { v8 = v7; }
	ex = ex && !(F(v3) >= F(0x00000000u)); // 548: v_cmpx_nge_f32_sdwa v3, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 550: v_cmp_le_f32_e32 vcc, 0, v7
	// 551: v_add_f32_sdwa v3, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v3 = U(r0); }
	// 552: v_cndmask_b32_sdwa v8, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v3))) : v3); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 553: v_cmp_le_f32_e32 vcc, 0, v6
	// 554: v_add_f32_sdwa v3, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v3 = U(r0); }
	// 555: v_cndmask_b32_sdwa v6, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v3))) : v3); }
	ex = m28; // 556: s_mov_b64 exec, s[28:29]
	// 557: v_fma_f32 v3, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 558: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 559: v_cvt_pkrtz_f16_f32_e32 v0, v0, v19
	if (ex) { v0 = pkrtz(F(v0), F(v19)); }
	// 560: v_mad_f32 v1, 0x437f0000, v3, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v3); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 561: v_mad_f32 v3, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 562: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 563: v_cvt_u32_f32_e32 v3, v3
	if (ex) { v3 = cvt_u32(F(v3)); }
	// 564: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 565: v_and_or_b32 v1, 0xff, v3, v1
	if (ex) { v1 = ((0x000000ffu & v3) | v1); }
	ex = m54; // 566: s_mov_b64 exec, s[54:55]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 567: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 568: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 569: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 570: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 571: exp mrt4 v0, v0, off, off done compr
}
