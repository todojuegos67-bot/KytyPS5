// GENERADO por tools/rn/escena/gen.py desde bb485db62595e4d7 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s8 = 0x41300001u; // 6: s_mov_b32 s8, 0x41300001
	// 8: s_load_dwordx2 s[34:35], s[28:29], 0x50
	s34 = ubo(0);
	s35 = ubo(1);
	// 11: s_load_dwordx2 vcc, s[30:31], 0x2d0
	s106 = ubo(2);
	s107 = ubo(3);
	m32 = ex; // 12: s_mov_b64 s[32:33], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	// 14: s_load_dword s42, s[28:29], 0x20
	s42 = ubo(4);
	if (ex) v8 = imov(1, 3, 2); // 15: v_interp_mov_f32_e32 v8, p0, attr1.w
	if (ex) v15 = imov(1, 3, 0); // 16: v_interp_mov_f32_e32 v15, p10, attr1.w
	if (ex) v5 = imov(1, 2, 2); // 17: v_interp_mov_f32_e32 v5, p0, attr1.z
	if (ex) v9 = imov(1, 2, 0); // 18: v_interp_mov_f32_e32 v9, p10, attr1.z
	if (ex) v12 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v12, p20, attr1.w
	if (ex) v6 = imov(1, 2, 1); // 20: v_interp_mov_f32_e32 v6, p20, attr1.z
	// 21: v_fma_mix_f32 v7, 1.0, v15, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v8))); v7 = U(r0); }
	// 22: v_fma_mix_f32 v15, 1.0, v15, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v8 >> 16u)))); v15 = U(r0); }
	// 23: v_fma_mix_f32 v4, 1.0, v9, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v5 >> 16u)))); v4 = U(r0); }
	// 24: v_fma_mix_f32 v16, 1.0, v12, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v8))); v16 = U(r0); }
	if (ex) v11 = imov(1, 1, 0); // 25: v_interp_mov_f32_e32 v11, p10, attr1.y
	if (ex) v14 = imov(1, 1, 1); // 26: v_interp_mov_f32_e32 v14, p20, attr1.y
	// 27: v_fma_mix_f32 v17, v0, v15, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v8 >> 16u))); v17 = U(r0); }
	// 28: v_fma_mix_f32 v15, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v15 = U(r0); }
	// 29: v_fma_mix_f32 v10, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v10 = U(r0); }
	// 30: v_fma_mix_f32 v9, v0, v7, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v8)); v9 = U(r0); }
	// 31: v_fma_mix_f32 v7, v0, v4, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32((v5 >> 16u))); v7 = U(r0); }
	if (ex) v13 = imov(3, 0, 1); // 32: v_interp_mov_f32_e32 v13, p20, attr3.x
	if (ex) v36 = imov(3, 2, 2); // 33: v_interp_mov_f32_e32 v36, p0, attr3.z
	// 34: v_fma_mix_f32 v24, v0, v10, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v5)); v24 = U(r0); }
	// 35: v_fma_mix_f32 v5, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v5 = U(r0); }
	// 36: v_mac_f32_e32 v7, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	if (ex) v10 = imov(3, 2, 0); // 37: v_interp_mov_f32_e32 v10, p10, attr3.z
	if (ex) v39 = imov(3, 2, 1); // 38: v_interp_mov_f32_e32 v39, p20, attr3.z
	// 39: v_fma_mix_f32 v12, 1.0, v12, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v8 >> 16u)))); v12 = U(r0); }
	// 40: v_mad_f32 v8, v1, v16, v9
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v9); v8 = U(r1); }
	// 41: v_add_f32_e32 v4, -0.5, v7
	if (ex) { float r0 = esc_fadd(F(0xbf000000u), F(v7)); v4 = U(r0); }
	if (ex) v16 = imov(1, 1, 2); // 42: v_interp_mov_f32_e32 v16, p0, attr1.y
	// 43: v_mac_f32_e32 v24, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 44: v_mad_f32 v12, v1, v12, v17
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v17); v12 = U(r1); }
	// 45: v_add_f32_e32 v6, -0.5, v8
	if (ex) { float r0 = esc_fadd(F(0xbf000000u), F(v8)); v6 = U(r0); }
	// 47: v_mul_f32_e32 v9, s34, v4
	if (ex) { float r0 = esc_fmul(F(s34), F(v4)); v9 = U(r0); }
	// 48: v_fma_mix_f32 v5, 1.0, v11, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v16))); v5 = U(r0); }
	// 49: v_fma_mix_f32 v23, 1.0, v14, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v16))); v23 = U(r0); }
	// 50: v_fma_mix_f32 v11, 1.0, v11, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v16 >> 16u)))); v11 = U(r0); }
	// 51: v_mul_f32_e32 v6, s34, v6
	if (ex) { float r0 = esc_fmul(F(s34), F(v6)); v6 = U(r0); }
	// 52: v_mad_f32 v21, 0x3ec28f5c, v9, 0.5
	if (ex) { precise float r0 = F(0x3ec28f5cu) * F(v9); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 53: v_mul_f32_e32 v15, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v15 = U(r0); }
	// 54: v_fma_mix_f32 v20, v0, v5, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v16)); v20 = U(r0); }
	// 55: v_fma_mix_f32 v17, 1.0, v14, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v16 >> 16u)))); v17 = U(r0); }
	// 56: v_mad_f32 v22, 0x3ec28f5c, v6, 0.5
	if (ex) { precise float r0 = F(0x3ec28f5cu) * F(v6); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	// 57: v_fma_mix_f32 v16, v0, v11, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v16 >> 16u))); v16 = U(r0); }
	// 58: v_mac_f32_e32 v15, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 59: v_mac_f32_e32 v20, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	if (ex) v14 = imov(3, 0, 2); // 60: v_interp_mov_f32_e32 v14, p0, attr3.x
	// 61: image_sample v[4:5], v[21:22], s[0:7], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v21), F(v22))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	if (ex) v21 = imov(3, 0, 0); // 62: v_interp_mov_f32_e32 v21, p10, attr3.x
	// 63: v_sqrt_f32_e32 v37, v15
	if (ex) { v37 = U(sqrt(flush(F(v15)))); }
	// 64: v_add_f32_e32 v22, vcc_lo, v20
	if (ex) { float r0 = esc_fadd(F(s106), F(v20)); v22 = U(r0); }
	// 65: v_mac_f32_e32 v16, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	if (ex) v15 = imov(3, 1, 2); // 66: v_interp_mov_f32_e32 v15, p0, attr3.y
	// 67: v_fma_mix_f32 v17, 1.0, v21, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v14 >> 16u)))); v17 = U(r0); }
	// 68: v_mul_f32_e32 v38, 2.0, v37
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v37)); v38 = U(r0); }
	// 69: v_fma_mix_f32 v26, 1.0, v13, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v14 >> 16u)))); v26 = U(r0); }
	// 70: v_add_f32_e32 v20, vcc_hi, v16
	if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v20 = U(r0); }
	// 71: v_sub_f32_e32 v16, vcc_lo, v22
	if (ex) { float r0 = esc_fsub(F(s106), F(v22)); v16 = U(r0); }
	// 72: s_load_dword vcc_lo, s[30:31], 0x2d8
	s106 = ubo(5);
	// 73: v_fma_mix_f32 v11, 1.0, v21, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v14))); v11 = U(r0); }
	// 74: v_mad_f32 v21, 0xc133c679, v38, s8 clamp
	if (ex) { precise float r0 = F(0xc133c679u) * F(v38); precise float r1 = r0 + F(s8); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
	// 76: v_add_f32_e32 v22, vcc_lo, v24
	if (ex) { float r0 = esc_fadd(F(s106), F(v24)); v22 = U(r0); }
	// 77: v_mul_f32_e32 v25, v16, v16
	if (ex) { float r0 = esc_fmul(F(v16), F(v16)); v25 = U(r0); }
	// 78: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 79: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 80: v_madak_f32 v23, -2.0, v21, 0x40400000
	if (ex) { precise float r0 = F(0xc0000000u) * F(v21); precise float r1 = r0 + F(0x40400000u); v23 = U(r1); }
	// 81: v_sub_f32_e32 v22, vcc_lo, v22
	if (ex) { float r0 = esc_fsub(F(s106), F(v22)); v22 = U(r0); }
	// 82: v_mul_f32_e32 v24, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v24 = U(r0); }
	// 83: v_sub_f32_e32 v21, vcc_hi, v20
	if (ex) { float r0 = esc_fsub(F(s107), F(v20)); v21 = U(r0); }
	// 84: v_fma_mix_f32 v20, v0, v11, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v14)); v20 = U(r0); }
	// 85: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	m38 = ex; // 86: s_mov_b64 s[38:39], exec
	// 87: v_mul_f32_e32 v11, v24, v23
	if (ex) { float r0 = esc_fmul(F(v24), F(v23)); v11 = U(r0); }
	// 88: v_mac_f32_e32 v25, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 89: v_fma_mix_f32 v23, 1.0, v13, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v14))); v23 = U(r0); }
	// 90: v_fma_mix_f32 v24, v0, v17, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v14 >> 16u))); v24 = U(r0); }
	// 91: v_fma_mix_f32 v14, 1.0, v10, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v36))); v14 = U(r0); }
	// 92: v_fma_mix_f32 v13, 1.0, v39, -v36 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v36))); v13 = U(r0); }
	// 93: v_mac_f32_e32 v25, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 94: v_mad_f32 v17, v1, v23, v20
	if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v20); v17 = U(r1); }
	// 95: v_mad_f32 v20, v1, v26, v24
	if (ex) { precise float r0 = F(v1) * F(v26); precise float r1 = r0 + F(v24); v20 = U(r1); }
	if (ex) v26 = imov(3, 1, 0); // 96: v_interp_mov_f32_e32 v26, p10, attr3.y
	// 97: v_fma_mix_f32 v24, v0, v14, v36 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v36)); v24 = U(r0); }
	// 98: v_rsq_f32_e32 v23, v25
	if (ex) { v23 = U(inversesqrt(flush(F(v25)))); }
	if (ex) v25 = imov(3, 1, 1); // 99: v_interp_mov_f32_e32 v25, p20, attr3.y
	// 100: v_mul_f32_e32 v34, v23, v16
	if (ex) { float r0 = esc_fmul(F(v23), F(v16)); v34 = U(r0); }
	// 101: v_fma_mix_f32 v14, 1.0, v25, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v15 >> 16u)))); v14 = U(r0); }
	// 102: v_fma_mix_f32 v16, 1.0, v25, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v15))); v16 = U(r0); }
	// 103: v_fma_mix_f32 v25, 1.0, v26, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v15))); v25 = U(r0); }
	// 104: v_mul_f32_e32 v33, v23, v21
	if (ex) { float r0 = esc_fmul(F(v23), F(v21)); v33 = U(r0); }
	// 105: v_mad_f32 v21, v1, v13, v24
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v24); v21 = U(r1); }
	// 106: v_mul_f32_e32 v35, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v35 = U(r0); }
	// 107: v_fma_mix_f32 v23, 1.0, v26, -v15 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v15 >> 16u)))); v23 = U(r0); }
	// 108: v_fma_mix_f32 v24, v0, v25, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v15)); v24 = U(r0); }
	// 110: v_mad_f32 v22, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v22 = U(r1); }
	// 111: v_mul_f32_e32 v26, v17, v21
	if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v26 = U(r0); }
	// 112: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 113: v_fma_mix_f32 v23, v0, v23, v15 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v15 >> 16u))); v23 = U(r0); }
	if (ex) v15 = imov(2, 0, 2); // 114: v_interp_mov_f32_e32 v15, p0, attr2.x
	// 115: v_mac_f32_e32 v24, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 116: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 117: v_mac_f32_e32 v23, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 118: v_cvt_f32_i32_e32 v29, v15
	if (ex) { v29 = U(float(int(v15))); }
	// 119: v_mul_f32_e32 v27, v20, v24
	if (ex) { float r0 = esc_fmul(F(v20), F(v24)); v27 = U(r0); }
	// 120: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 121: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 122: v_mul_f32_e32 v25, v12, v23
	if (ex) { float r0 = esc_fmul(F(v12), F(v23)); v25 = U(r0); }
	// 123: v_mac_f32_e64 v26, -v20, v23
	if (ex) { precise float r0 = (-F(v20)) * F(v23); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 124: v_mac_f32_e64 v27, -v12, v21
	if (ex) { precise float r0 = (-F(v12)) * F(v21); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 125: v_mac_f32_e64 v25, -v17, v24
	if (ex) { precise float r0 = (-F(v17)) * F(v24); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 126: v_mul_f32_e32 v26, v29, v26
	if (ex) { float r0 = esc_fmul(F(v29), F(v26)); v26 = U(r0); }
	// 127: v_mul_f32_e32 v27, v29, v27
	if (ex) { float r0 = esc_fmul(F(v29), F(v27)); v27 = U(r0); }
	// 128: v_mul_f32_e32 v25, v29, v25
	if (ex) { float r0 = esc_fmul(F(v29), F(v25)); v25 = U(r0); }
	// 129: v_mad_f32 v29, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 130: v_mul_f32_e32 v31, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v31 = U(r0); }
	// 131: v_mac_f32_e32 v31, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 132: v_sub_f32_e32 v4, 1.0, v31
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v31)); v4 = U(r0); }
	// 133: v_max_f32_e32 v32, 0, v4
	if (ex) { v32 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 134: v_sqrt_f32_e32 v30, v32
	if (ex) { v30 = U(sqrt(flush(F(v32)))); }
	ex = ex && (F(0x00000000u) < F(v11)); // 135: v_cmpx_lt_f32_e32 0, v11
	// 137: s_load_dwordx8 s[0:7], s[28:29], 0x60
	s0 = ubo(6);
	s1 = ubo(7);
	s2 = ubo(8);
	s3 = ubo(9);
	s4 = ubo(10);
	s5 = ubo(11);
	s6 = ubo(12);
	s7 = ubo(13);
	s106 = 0x3fb6db6eu; // 139: s_mov_b32 vcc_lo, 0x3fb6db6e
	s43 = 0x40490fdbu; // 140: s_mov_b32 s43, 0x40490fdb
	s34 = 0x3f3981dbu; // 141: s_mov_b32 s34, 0x3f3981db
	m40 = ex; // 142: s_mov_b64 s[40:41], exec
	ex = esc_wqm(ex); // 143: s_wqm_b64 exec, exec
	// 145: v_cvt_f32_ubyte2_e32 v41, v36
	if (ex) { v41 = U(float((v36 >> 16u) & 0xffu)); }
	// 146: v_mul_f32_e32 v42, v24, v29
	if (ex) { float r0 = esc_fmul(F(v24), F(v29)); v42 = U(r0); }
	// 147: v_cvt_f32_ubyte2_e32 v46, v10
	if (ex) { v46 = U(float((v10 >> 16u) & 0xffu)); }
	// 148: v_mul_f32_e32 v40, v21, v29
	if (ex) { float r0 = esc_fmul(F(v21), F(v29)); v40 = U(r0); }
	// 149: v_cvt_f32_ubyte3_e32 v5, v36
	if (ex) { v5 = U(float((v36 >> 24u) & 0xffu)); }
	// 150: v_mul_f32_e32 v44, 0x3b808081, v41
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v41)); v44 = U(r0); }
	// 151: v_mac_f32_e32 v42, v22, v26
	if (ex) { precise float r0 = F(v22) * F(v26); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 152: v_cvt_f32_ubyte3_e32 v41, v10
	if (ex) { v41 = U(float((v10 >> 24u) & 0xffu)); }
	// 153: v_mac_f32_e32 v40, v22, v25
	if (ex) { precise float r0 = F(v22) * F(v25); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 154: v_mul_f32_e32 v5, 0x3b808081, v5
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v5)); v5 = U(r0); }
	// 155: v_mad_f32 v46, 0x3b808081, v46, -v44
	if (ex) { precise float r0 = F(0x3b808081u) * F(v46); precise float r1 = r0 + (-F(v44)); v46 = U(r1); }
	// 156: v_mad_f32 v36, v30, v12, v42
	if (ex) { precise float r0 = F(v30) * F(v12); precise float r1 = r0 + F(v42); v36 = U(r1); }
	if (ex) v43 = imov(3, 3, 2); // 157: v_interp_mov_f32_e32 v43, p0, attr3.w
	// 158: v_cvt_f32_ubyte3_e32 v42, v39
	if (ex) { v42 = U(float((v39 >> 24u) & 0xffu)); }
	// 159: v_mad_f32 v45, 0x3b808081, v41, -v5
	if (ex) { precise float r0 = F(0x3b808081u) * F(v41); precise float r1 = r0 + (-F(v5)); v45 = U(r1); }
	// 160: v_mul_f32_e32 v41, 0x400fd1fa, v37
	if (ex) { float r0 = esc_fmul(F(0x400fd1fau), F(v37)); v41 = U(r0); }
	if (ex) v37 = imov(3, 3, 1); // 161: v_interp_mov_f32_e32 v37, p20, attr3.w
	// 162: v_cvt_f32_ubyte0_e32 v47, v43
	if (ex) { v47 = U(float((v43 >> 0u) & 0xffu)); }
	// 163: v_mad_f32 v42, 0x3b808081, v42, -v5
	if (ex) { precise float r0 = F(0x3b808081u) * F(v42); precise float r1 = r0 + (-F(v5)); v42 = U(r1); }
	// 164: v_mad_f32 v45, v0, v45, v5
	if (ex) { precise float r0 = F(v0) * F(v45); precise float r1 = r0 + F(v5); v45 = U(r1); }
	// 165: v_log_f32_e32 v41, v41
	if (ex) { v41 = U(log2(flush(F(v41)))); }
	// 166: v_cvt_f32_ubyte0_e32 v37, v37
	if (ex) { v37 = U(float((v37 >> 0u) & 0xffu)); }
	// 167: v_mul_f32_e32 v47, 0x3b808081, v47
	if (ex) { float r0 = esc_fmul(F(0x3b808081u), F(v47)); v47 = U(r0); }
	// 168: v_cvt_f32_ubyte2_e32 v4, v39
	if (ex) { v4 = U(float((v39 >> 16u) & 0xffu)); }
	// 169: v_mad_f32 v39, v30, v20, v40
	if (ex) { precise float r0 = F(v30) * F(v20); precise float r1 = r0 + F(v40); v39 = U(r1); }
	// 170: v_mul_f32_e32 v40, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v40 = U(r0); }
	// 171: v_mad_f32 v37, 0x3b808081, v37, -v47
	if (ex) { precise float r0 = F(0x3b808081u) * F(v37); precise float r1 = r0 + (-F(v47)); v37 = U(r1); }
	// 172: v_mad_f32 v10, 0x3b808081, v4, -v44
	if (ex) { precise float r0 = F(0x3b808081u) * F(v4); precise float r1 = r0 + (-F(v44)); v10 = U(r1); }
	// 173: v_mac_f32_e32 v44, v46, v0
	if (ex) { precise float r0 = F(v46) * F(v0); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 174: v_mad_f32 v4, 0xbfcd751d, v38, vcc_lo clamp
	if (ex) { precise float r0 = F(0xbfcd751du) * F(v38); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v4 = U(cl); }
	// 175: v_mul_f32_e32 v38, v23, v29
	if (ex) { float r0 = esc_fmul(F(v23), F(v29)); v38 = U(r0); }
	// 176: s_load_dwordx2 vcc, s[28:29], 0x90
	s106 = ubo(14);
	s107 = ubo(15);
	// 178: v_mul_f32_e32 v41, vcc_lo, v41
	if (ex) { float r0 = esc_fmul(F(s106), F(v41)); v41 = U(r0); }
	// 179: s_load_dword vcc_lo, s[30:31], 0x974
	s106 = ubo(16);
	// 180: v_mad_f32 v46, v27, v22, v38
	if (ex) { precise float r0 = F(v27) * F(v22); precise float r1 = r0 + F(v38); v46 = U(r1); }
	if (ex) v38 = imov(3, 3, 0); // 181: v_interp_mov_f32_e32 v38, p10, attr3.w
	// 182: v_mad_f32 v5, v1, v10, v44
	if (ex) { precise float r0 = F(v1) * F(v10); precise float r1 = r0 + F(v44); v5 = U(r1); }
	// 183: v_exp_f32_e32 v41, v41
	if (ex) { v41 = U(exp2(flush(F(v41)))); }
	// 184: v_mad_f32 v10, v1, v42, v45
	if (ex) { precise float r0 = F(v1) * F(v42); precise float r1 = r0 + F(v45); v10 = U(r1); }
	// 185: v_mac_f32_e32 v46, v17, v30
	if (ex) { precise float r0 = F(v17) * F(v30); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 186: v_cvt_f32_ubyte0_e32 v44, v38
	if (ex) { v44 = U(float((v38 >> 0u) & 0xffu)); }
	// 188: v_mul_f32_sdwa v42, s43, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s43), F(s106)); v42 = U(r0); }
	// 189: v_mac_f32_e32 v40, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 190: v_mad_f32 v43, 0x3b808081, v44, -v47
	if (ex) { precise float r0 = F(0x3b808081u) * F(v44); precise float r1 = r0 + (-F(v47)); v43 = U(r1); }
	// 191: v_mac_f32_e32 v40, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 192: v_mac_f32_e32 v47, v43, v0
	if (ex) { precise float r0 = F(v43) * F(v0); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 193: v_rsq_f32_e32 v45, v40
	if (ex) { v45 = U(inversesqrt(flush(F(v40)))); }
	// 194: v_mac_f32_e32 v47, v37, v1
	if (ex) { precise float r0 = F(v37) * F(v1); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 195: v_mul_f32_e32 v38, v45, v36
	if (ex) { float r0 = esc_fmul(F(v45), F(v36)); v38 = U(r0); }
	// 196: v_mul_f32_e32 v40, v45, v46
	if (ex) { float r0 = esc_fmul(F(v45), F(v46)); v40 = U(r0); }
	// 197: v_mul_f32_e32 v39, v45, v39
	if (ex) { float r0 = esc_fmul(F(v45), F(v39)); v39 = U(r0); }
	// 198: v_sub_f32_sdwa v36, 1.0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v41)); float cl = clamp(r0, 0.0, 1.0); v36 = U(cl); }
	// 199: v_mul_f32_e32 v44, v34, v38
	if (ex) { float r0 = esc_fmul(F(v34), F(v38)); v44 = U(r0); }
	// 200: v_mac_f32_e32 v44, v40, v33
	if (ex) { precise float r0 = F(v40) * F(v33); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 201: v_mad_f32 v41, v35, v39, v44
	if (ex) { precise float r0 = F(v35) * F(v39); precise float r1 = r0 + F(v44); v41 = U(r1); }
	// 202: v_rcp_f32_e32 v44, v42
	if (ex) { v44 = U((1.0 / flush(F(v42)))); }
	// 203: v_madak_f32 v42, s34, v41, 0xbf3981db
	if (ex) { precise float r0 = F(s34) * F(v41); precise float r1 = r0 + F(0xbf3981dbu); v42 = U(r1); }
	// 204: v_mad_f32 v43, 0x3f3981db, v41, 0x3f3981db
	if (ex) { precise float r0 = F(0x3f3981dbu) * F(v41); precise float r1 = r0 + F(0x3f3981dbu); v43 = U(r1); }
	// 205: v_mul_f32_e32 v44, 0x41200000, v44
	if (ex) { float r0 = esc_fmul(F(0x41200000u), F(v44)); v44 = U(r0); }
	// 206: v_mad_f32 v42, v43, v42, 1.0
	if (ex) { precise float r0 = F(v43) * F(v42); precise float r1 = r0 + F(0x3f800000u); v42 = U(r1); }
	// 207: v_sqrt_f32_sdwa v43, v44 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(sqrt(flush(F(v44))), 0.0, 1.0); v43 = U(cl); }
	// 208: v_sqrt_f32_e32 v37, v42
	if (ex) { v37 = U(sqrt(flush(F(v42)))); }
	// 209: v_mad_f32 v4, -v43, v4, 1.0
	if (ex) { precise float r0 = (-F(v43)) * F(v4); precise float r1 = r0 + F(0x3f800000u); v4 = U(r1); }
	// 210: v_mad_f32 v37, 0x3f3981db, v41, -v37
	if (ex) { precise float r0 = F(0x3f3981dbu) * F(v41); precise float r1 = r0 + (-F(v37)); v37 = U(r1); }
	// 211: v_mul_f32_e32 v38, v38, v37
	if (ex) { float r0 = esc_fmul(F(v38), F(v37)); v38 = U(r0); }
	// 212: v_mul_f32_e32 v40, v40, v37
	if (ex) { float r0 = esc_fmul(F(v40), F(v37)); v40 = U(r0); }
	// 213: v_mul_f32_e32 v39, v39, v37
	if (ex) { float r0 = esc_fmul(F(v39), F(v37)); v39 = U(r0); }
	// 214: v_madmk_f32 v38, v34, 0xbf3981db, v38
	if (ex) { precise float r0 = F(v34) * F(0xbf3981dbu); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 215: v_madmk_f32 v40, v33, 0xbf3981db, v40
	if (ex) { precise float r0 = F(v33) * F(0xbf3981dbu); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 216: v_madmk_f32 v39, v35, 0xbf3981db, v39
	if (ex) { precise float r0 = F(v35) * F(0xbf3981dbu); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 217: v_mul_f32_e32 v37, v38, v5
	if (ex) { float r0 = esc_fmul(F(v38), F(v5)); v37 = U(r0); }
	// 218: v_add_f32_sdwa v5, -v38, -v40 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd((-F(v38)), (-F(v40))); v5 = U(r0); }
	// 219: v_mac_f32_e32 v37, v10, v40
	if (ex) { precise float r0 = F(v10) * F(v40); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 220: v_sub_f32_e32 v5, v5, v39
	if (ex) { float r0 = esc_fsub(F(v5), F(v39)); v5 = U(r0); }
	// 221: v_mac_f32_e32 v37, v47, v39
	if (ex) { precise float r0 = F(v47) * F(v39); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 222: v_mac_f32_e32 v5, 2.0, v37
	if (ex) { precise float r0 = F(0x40000000u) * F(v37); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 223: v_rcp_f32_sdwa v5, -v5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U((1.0 / flush((-F(v5))))); }
	// 224: v_mul_f32_e32 v5, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v5 = U(r0); }
	// 225: v_mul_f32_e32 v36, v5, v36
	if (ex) { float r0 = esc_fmul(F(v5), F(v36)); v36 = U(r0); }
	// 226: v_mul_f32_e32 v10, v38, v36
	if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v10 = U(r0); }
	// 227: v_mul_f32_e32 v5, v39, v36
	if (ex) { float r0 = esc_fmul(F(v39), F(v36)); v5 = U(r0); }
	// 228: v_mul_f32_e32 v36, v40, v36
	if (ex) { float r0 = esc_fmul(F(v40), F(v36)); v36 = U(r0); }
	// 229: v_mac_f32_e32 v9, v10, v24
	if (ex) { precise float r0 = F(v10) * F(v24); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 230: v_mul_f32_e32 v10, v26, v10
	if (ex) { float r0 = esc_fmul(F(v26), F(v10)); v10 = U(r0); }
	// 231: v_mac_f32_e32 v9, v36, v23
	if (ex) { precise float r0 = F(v36) * F(v23); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 232: v_mac_f32_e32 v10, v36, v27
	if (ex) { precise float r0 = F(v36) * F(v27); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 233: v_mac_f32_e32 v9, v5, v21
	if (ex) { precise float r0 = F(v5) * F(v21); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 234: v_mac_f32_e32 v10, v5, v25
	if (ex) { precise float r0 = F(v5) * F(v25); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 235: v_mad_f32 v9, v9, v4, 0.5
	if (ex) { precise float r0 = F(v9) * F(v4); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 236: v_sub_f32_e32 v5, v6, v10
	if (ex) { float r0 = esc_fsub(F(v6), F(v10)); v5 = U(r0); }
	// 237: v_mad_f32 v10, v5, v4, 0.5
	if (ex) { precise float r0 = F(v5) * F(v4); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	ex = m40; // 238: s_mov_b64 exec, s[40:41]
	// 239: image_sample v[4:5], v[9:10], s[16:23], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v9), F(v10))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 240: image_sample v[9:10], v[9:10], s[8:15], s[24:27] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v9), F(v10))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); } }
	// 241: v_sub_f32_sdwa v13, s0, s4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s0), F(s4)); v13 = U(r0); }
	// 242: v_sub_f32_sdwa v16, s1, s5 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s1), F(s5)); v16 = U(r0); }
	// 243: v_sub_f32_sdwa v15, s2, s6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s2), F(s6)); v15 = U(r0); }
	// 244: v_sub_f32_sdwa v14, s3, s7 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s3), F(s7)); v14 = U(r0); }
	// 245: v_mad_f32 v6, -2.0, s42, 1.0 clamp
	if (ex) { precise float r0 = F(0xc0000000u) * F(s42); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v6 = U(cl); }
	// 247: v_mad_f32 v13, v4, v13, s4
	if (ex) { precise float r0 = F(v4) * F(v13); precise float r1 = r0 + F(s4); v13 = U(r1); }
	// 249: v_mad_f32 v18, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 250: v_mad_f32 v9, v4, v16, s5
	if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(s5); v9 = U(r1); }
	// 251: v_mad_f32 v19, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v19 = U(r1); }
	// 252: v_mad_f32 v10, v4, v15, s6
	if (ex) { precise float r0 = F(v4) * F(v15); precise float r1 = r0 + F(s6); v10 = U(r1); }
	// 253: v_mul_f32_e32 v16, 0x3e99999a, v13
	if (ex) { float r0 = esc_fmul(F(0x3e99999au), F(v13)); v16 = U(r0); }
	// 254: v_mul_f32_e32 v18, v11, v18
	if (ex) { float r0 = esc_fmul(F(v11), F(v18)); v18 = U(r0); }
	// 255: v_mad_f32 v15, v4, v14, s7
	if (ex) { precise float r0 = F(v4) * F(v14); precise float r1 = r0 + F(s7); v15 = U(r1); }
	// 256: v_mul_f32_e32 v19, v11, v19
	if (ex) { float r0 = esc_fmul(F(v11), F(v19)); v19 = U(r0); }
	// 257: v_add_f32_e32 v4, -0.5, v5
	if (ex) { float r0 = esc_fadd(F(0xbf000000u), F(v5)); v4 = U(r0); }
	// 258: v_madmk_f32 v14, v9, 0x3f170a3d, v16
	if (ex) { precise float r0 = F(v9) * F(0x3f170a3du); precise float r1 = r0 + F(v16); v14 = U(r1); }
	// 259: v_mul_f32_e32 v28, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v28 = U(r0); }
	// 260: v_mul_f32_e32 v15, v5, v15
	if (ex) { float r0 = esc_fmul(F(v5), F(v15)); v15 = U(r0); }
	// 261: v_add_f32_sdwa v4, 1.0, -|v4| clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), (-abs(F(v4)))); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 262: v_madmk_f32 v36, v10, 0x3de147ae, v14
	if (ex) { precise float r0 = F(v10) * F(0x3de147aeu); precise float r1 = r0 + F(v14); v36 = U(r1); }
	// 263: v_mac_f32_e32 v28, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 264: v_mul_f32_e32 v16, v15, v6
	if (ex) { float r0 = esc_fmul(F(v15), F(v6)); v16 = U(r0); }
	// 265: v_sub_f32_e32 v13, v13, v36
	if (ex) { float r0 = esc_fsub(F(v13), F(v36)); v13 = U(r0); }
	// 266: v_sub_f32_e32 v9, v9, v36
	if (ex) { float r0 = esc_fsub(F(v9), F(v36)); v9 = U(r0); }
	// 267: v_sub_f32_e32 v10, v10, v36
	if (ex) { float r0 = esc_fsub(F(v10), F(v36)); v10 = U(r0); }
	// 268: v_sub_f32_e32 v6, 1.0, v28
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v28)); v6 = U(r0); }
	// 269: v_mad_f32 v15, v4, v13, v36
	if (ex) { precise float r0 = F(v4) * F(v13); precise float r1 = r0 + F(v36); v15 = U(r1); }
	// 270: v_mad_f32 v10, v4, v10, v36
	if (ex) { precise float r0 = F(v4) * F(v10); precise float r1 = r0 + F(v36); v10 = U(r1); }
	// 271: v_max_f32_e32 v6, 0, v6
	if (ex) { v6 = U(fmax_e(F(0x00000000u), F(v6))); }
	// 272: v_mac_f32_e32 v36, v9, v4
	if (ex) { precise float r0 = F(v9) * F(v4); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 273: v_mul_f32_e32 v14, v5, v15
	if (ex) { float r0 = esc_fmul(F(v5), F(v15)); v14 = U(r0); }
	// 274: v_mul_f32_e32 v13, v5, v10
	if (ex) { float r0 = esc_fmul(F(v5), F(v10)); v13 = U(r0); }
	// 275: v_sqrt_f32_e32 v28, v6
	if (ex) { v28 = U(sqrt(flush(F(v6)))); }
	// 276: v_mul_f32_e32 v15, v5, v36
	if (ex) { float r0 = esc_fmul(F(v5), F(v36)); v15 = U(r0); }
	ex = m38; // 277: s_mov_b64 exec, s[38:39]
	m106 = m38; // 278: s_mov_b64 vcc, s[38:39]
	// 279: v_mov_b32_e32 v45, 0
	if (ex) { v45 = 0x00000000u; }
	// 280: v_mov_b32_e32 v44, 0
	if (ex) { v44 = 0x00000000u; }
	// 281: v_mov_b32_e32 v43, 0
	if (ex) { v43 = 0x00000000u; }
	ex = ex && (F(0x3f800000u) > F(v11)); // 282: v_cmpx_gt_f32_e32 1.0, v11
	// 284: s_load_dwordx4 s[8:11], s[28:29], 0x80
	s8 = ubo(17);
	s9 = ubo(18);
	s10 = ubo(19);
	// 288: image_sample v[4:6], v[7:8], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 290: v_mul_f32_e32 v45, s8, v4
	if (ex) { float r0 = esc_fmul(F(s8), F(v4)); v45 = U(r0); }
	// 291: v_mul_f32_e32 v44, s9, v5
	if (ex) { float r0 = esc_fmul(F(s9), F(v5)); v44 = U(r0); }
	// 292: v_mul_f32_e32 v43, s10, v6
	if (ex) { float r0 = esc_fmul(F(s10), F(v6)); v43 = U(r0); }
	ex = m106; // 293: s_mov_b64 exec, vcc
	// 294: s_load_dword vcc_lo, s[28:29], 0xfc
	s106 = ubo(20);
	// 295: s_load_dword s20, s[28:29], 0x40
	s20 = ubo(21);
	// 296: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 298: v_rcp_f32_e32 v36, vcc_lo
	if (ex) { v36 = U((1.0 / flush(F(s106)))); }
	// 299: s_load_dwordx2 vcc, s[28:29], 0x110
	s106 = ubo(22);
	s107 = ubo(23);
	// 300: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 301: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	s21 = 0x3f800000u; // 302: s_mov_b32 s21, 1.0
	// 304: v_mul_f32_sdwa v36, vcc_lo, v36 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v36)); float cl = clamp(r0, 0.0, 1.0); v36 = U(cl); }
	// 305: v_mul_f32_e32 v36, vcc_hi, v36
	if (ex) { float r0 = esc_fmul(F(s107), F(v36)); v36 = U(r0); }
	m106 = ex && (F(s20) < F(v36)); // 306: v_cmp_lt_f32_e32 vcc, s20, v36
	bool c306 = subgroupAny(m106); // 307: s_cbranch_vccz 103 (por carril: de la ola, como el emulador)
	if (c306) {
		// 308: s_load_dword vcc_lo, s[30:31], 0x300
		s106 = ubo(24);
		// 309: s_load_dwordx2 s[16:17], s[28:29], 0x100
		s16 = ubo(25);
		s17 = ubo(26);
		// 312: s_load_dwordx2 s[18:19], s[28:29], 0xd0
		s18 = ubo(27);
		s19 = ubo(28);
		// 313: s_load_dwordx4 s[12:15], s[28:29], 0xc0
		s12 = ubo(29);
		s13 = ubo(30);
		s14 = ubo(31);
		// 314: s_load_dword s21, s[28:29], 0xf0
		s21 = ubo(32);
		// 316: v_mad_f32 v4, vcc_lo, s16, v7
		if (ex) { precise float r0 = F(s106) * F(s16); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 317: v_mad_f32 v5, vcc_lo, s17, v8
		if (ex) { precise float r0 = F(s106) * F(s17); precise float r1 = r0 + F(v8); v5 = U(r1); }
		// 318: s_load_dwordx2 vcc, s[28:29], 0xe0
		s106 = ubo(33);
		s107 = ubo(34);
		// 320: v_mul_f32_e32 v39, vcc_lo, v28
		if (ex) { float r0 = esc_fmul(F(s106), F(v28)); v39 = U(r0); }
		// 321: s_load_dword vcc_lo, s[28:29], 0xd8
		s106 = ubo(35);
		// 322: image_sample v[4:5], v[4:5], s[0:7], s[8:11] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx4, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 324: v_sub_f32_sdwa v8, vcc_lo, s19 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s19)); v8 = U(r0); }
		// 325: s_load_dword vcc_lo, s[30:31], 0x970
		s106 = ubo(36);
		// 327: v_mul_f32_sdwa v37, vcc_lo, s12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s12)); v37 = U(r0); }
		// 328: v_mul_f32_sdwa v7, vcc_lo, s13 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s13)); v7 = U(r0); }
		// 329: v_rcp_f32_e32 v38, v8
		if (ex) { v38 = U((1.0 / flush(F(v8)))); }
		// 330: v_mul_f32_sdwa v8, vcc_lo, s14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s14)); v8 = U(r0); }
		// 332: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 333: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 334: v_mul_f32_e32 v40, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v40 = U(r0); }
		// 335: v_mac_f32_e32 v40, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v40); v40 = U(r1); }
		// 336: v_sub_f32_e32 v40, 1.0, v40
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v40 = U(r0); }
		// 337: v_max_f32_e32 v40, 0, v40
		if (ex) { v40 = U(fmax_e(F(0x00000000u), F(v40))); }
		// 338: v_sqrt_f32_e32 v40, v40
		if (ex) { v40 = U(sqrt(flush(F(v40)))); }
		// 339: v_mul_f32_e32 v6, v18, v40
		if (ex) { float r0 = esc_fmul(F(v18), F(v40)); v6 = U(r0); }
		// 340: v_mul_f32_e32 v9, v19, v40
		if (ex) { float r0 = esc_fmul(F(v19), F(v40)); v9 = U(r0); }
		// 341: v_madak_f32 v40, v28, v40, 0x358637bd
		if (ex) { precise float r0 = F(v28) * F(v40); precise float r1 = r0 + F(0x358637bdu); v40 = U(r1); }
		// 342: v_mac_f32_e32 v6, v4, v39
		if (ex) { precise float r0 = F(v4) * F(v39); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 343: v_mac_f32_e32 v9, v5, v39
		if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 344: v_mul_f32_e32 v5, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v5 = U(r0); }
		// 345: v_mac_f32_e32 v5, v9, v9
		if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 346: v_mac_f32_e32 v5, v40, v40
		if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 347: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 348: v_mad_f32 v41, v40, v5, -1.0
		if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
		// 349: v_mul_f32_e32 v40, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v40 = U(r0); }
		// 350: v_mad_f32 v5, vcc_hi, v41, 1.0
		if (ex) { precise float r0 = F(s107) * F(v41); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 351: v_mul_f32_e32 v39, v40, v9
		if (ex) { float r0 = esc_fmul(F(v40), F(v9)); v39 = U(r0); }
		// 352: v_mul_f32_e32 v40, v40, v6
		if (ex) { float r0 = esc_fmul(F(v40), F(v6)); v40 = U(r0); }
		// 353: v_mul_f32_e32 v41, v24, v40
		if (ex) { float r0 = esc_fmul(F(v24), F(v40)); v41 = U(r0); }
		// 354: v_mul_f32_e32 v4, v23, v40
		if (ex) { float r0 = esc_fmul(F(v23), F(v40)); v4 = U(r0); }
		// 355: v_mul_f32_e32 v40, v21, v40
		if (ex) { float r0 = esc_fmul(F(v21), F(v40)); v40 = U(r0); }
		// 356: v_mad_f32 v6, v26, v39, v41
		if (ex) { precise float r0 = F(v26) * F(v39); precise float r1 = r0 + F(v41); v6 = U(r1); }
		// 357: v_mac_f32_e32 v4, v39, v27
		if (ex) { precise float r0 = F(v39) * F(v27); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 358: v_mad_f32 v9, v25, v39, v40
		if (ex) { precise float r0 = F(v25) * F(v39); precise float r1 = r0 + F(v40); v9 = U(r1); }
		// 359: v_mac_f32_e32 v6, v5, v12
		if (ex) { precise float r0 = F(v5) * F(v12); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 360: v_mac_f32_e32 v4, v5, v17
		if (ex) { precise float r0 = F(v5) * F(v17); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 361: v_mac_f32_e32 v9, v5, v20
		if (ex) { precise float r0 = F(v5) * F(v20); precise float r1 = r0 + F(v9); v9 = U(r1); }
		// 362: v_mul_f32_e32 v5, v6, v6
		if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v5 = U(r0); }
		// 363: v_mul_f32_e32 v6, v6, v34
		if (ex) { float r0 = esc_fmul(F(v6), F(v34)); v6 = U(r0); }
		// 364: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 365: v_mac_f32_e32 v6, v33, v4
		if (ex) { precise float r0 = F(v33) * F(v4); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 366: v_mac_f32_e32 v5, v9, v9
		if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 367: v_mac_f32_e32 v6, v35, v9
		if (ex) { precise float r0 = F(v35) * F(v9); precise float r1 = r0 + F(v6); v6 = U(r1); }
		// 368: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 369: v_mul_f32_e32 v4, v5, v6
		if (ex) { float r0 = esc_fmul(F(v5), F(v6)); v4 = U(r0); }
		// 370: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 371: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 372: v_mul_f32_e32 v4, s18, v4
		if (ex) { float r0 = esc_fmul(F(s18), F(v4)); v4 = U(r0); }
		// 373: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 374: v_add_f32_sdwa v4, -s19, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s19)), (-F(v4))); v4 = U(r0); }
		// 375: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 376: v_mul_f32_sdwa v5, v38, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v38), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 377: v_mul_f32_e32 v4, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v4 = U(r0); }
		// 378: v_madak_f32 v5, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v5 = U(r1); }
		// 379: v_mul_f32_e32 v33, v4, v5
		if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v33 = U(r0); }
		// 380: v_mul_f32_e32 v4, v37, v33
		if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v4 = U(r0); }
		// 381: v_mul_f32_e32 v5, v7, v33
		if (ex) { float r0 = esc_fmul(F(v7), F(v33)); v5 = U(r0); }
		// 382: v_mul_f32_e32 v37, v8, v33
		if (ex) { float r0 = esc_fmul(F(v8), F(v33)); v37 = U(r0); }
	}
	// 383: v_mul_f32_e32 v7, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v7 = U(r0); }
	m0 = ex; // 384: s_mov_b64 s[0:1], exec
	// 385: v_mac_f32_e32 v7, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 386: v_mac_f32_e32 v7, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 387: v_rsq_f32_e32 v33, v7
	if (ex) { v33 = U(inversesqrt(flush(F(v7)))); }
	// 388: v_mul_f32_e32 v8, v33, v18
	if (ex) { float r0 = esc_fmul(F(v33), F(v18)); v8 = U(r0); }
	// 389: v_mul_f32_e32 v18, v33, v19
	if (ex) { float r0 = esc_fmul(F(v33), F(v19)); v18 = U(r0); }
	// 390: v_mul_f32_e32 v7, v33, v28
	if (ex) { float r0 = esc_fmul(F(v33), F(v28)); v7 = U(r0); }
	// 391: v_mul_f32_e32 v28, v24, v8
	if (ex) { float r0 = esc_fmul(F(v24), F(v8)); v28 = U(r0); }
	// 392: v_mul_f32_e32 v19, v23, v8
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); v19 = U(r0); }
	// 393: v_mul_f32_e32 v6, v21, v8
	if (ex) { float r0 = esc_fmul(F(v21), F(v8)); v6 = U(r0); }
	// 394: v_mad_f32 v9, v26, v18, v28
	if (ex) { precise float r0 = F(v26) * F(v18); precise float r1 = r0 + F(v28); v9 = U(r1); }
	// 395: v_mad_f32 v8, v27, v18, v19
	if (ex) { precise float r0 = F(v27) * F(v18); precise float r1 = r0 + F(v19); v8 = U(r1); }
	// 396: v_mac_f32_e32 v6, v18, v25
	if (ex) { precise float r0 = F(v18) * F(v25); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 397: v_mac_f32_e32 v9, v7, v12
	if (ex) { precise float r0 = F(v7) * F(v12); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 398: v_mac_f32_e32 v8, v7, v17
	if (ex) { precise float r0 = F(v7) * F(v17); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 399: v_mac_f32_e32 v6, v7, v20
	if (ex) { precise float r0 = F(v7) * F(v20); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 400: v_mul_f32_e32 v19, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v19 = U(r0); }
	// 401: v_mac_f32_e32 v19, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 402: v_mac_f32_e32 v19, v6, v6
	if (ex) { precise float r0 = F(v6) * F(v6); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 403: v_rsq_f32_e32 v33, v19
	if (ex) { v33 = U(inversesqrt(flush(F(v19)))); }
	// 404: v_mul_f32_e32 v19, v33, v9
	if (ex) { float r0 = esc_fmul(F(v33), F(v9)); v19 = U(r0); }
	// 405: v_mul_f32_e32 v28, v33, v6
	if (ex) { float r0 = esc_fmul(F(v33), F(v6)); v28 = U(r0); }
	// 406: v_mul_f32_e32 v18, v33, v8
	if (ex) { float r0 = esc_fmul(F(v33), F(v8)); v18 = U(r0); }
	// 407: v_mad_f32 v7, |v33|, |v8|, |v19|
	if (ex) { precise float r0 = abs(F(v33)) * abs(F(v8)); precise float r1 = r0 + abs(F(v19)); v7 = U(r1); }
	// 408: v_mac_f32_e64 v7, |v6|, |v33|
	if (ex) { precise float r0 = abs(F(v6)) * abs(F(v33)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 409: v_rcp_f32_e32 v7, v7
	if (ex) { v7 = U((1.0 / flush(F(v7)))); }
	// 410: v_mul_f32_e32 v28, v7, v28
	if (ex) { float r0 = esc_fmul(F(v7), F(v28)); v28 = U(r0); }
	// 411: v_mul_f32_e32 v19, v7, v19
	if (ex) { float r0 = esc_fmul(F(v7), F(v19)); v19 = U(r0); }
	// 412: v_mul_f32_e32 v8, v7, v18
	if (ex) { float r0 = esc_fmul(F(v7), F(v18)); v8 = U(r0); }
	// 413: v_mov_b32_e32 v7, v19
	if (ex) { v7 = v19; }
	ex = ex && !(F(v28) >= F(0x00000000u)); // 414: v_cmpx_nge_f32_sdwa v28, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v19)); // 416: v_cmp_le_f32_e32 vcc, 0, v19
	// 417: v_add_f32_sdwa v7, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v7 = U(r0); }
	// 418: v_add_f32_sdwa v18, -1.0, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v19))); v18 = U(r0); }
	// 419: v_cndmask_b32_sdwa v7, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v7 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v8)); // 420: v_cmp_le_f32_e32 vcc, 0, v8
	// 421: v_cndmask_b32_sdwa v8, v18, -v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v18))) : v18); }
	ex = m0; // 422: s_mov_b64 exec, s[0:1]
	// 423: v_add_f32_e32 v18, v32, v31
	if (ex) { float r0 = esc_fadd(F(v32), F(v31)); v18 = U(r0); }
	// 424: v_rsq_f32_e32 v18, v18
	if (ex) { v18 = U(inversesqrt(flush(F(v18)))); }
	// 425: v_mul_f32_e32 v28, v18, v29
	if (ex) { float r0 = esc_fmul(F(v18), F(v29)); v28 = U(r0); }
	// 426: v_mul_f32_e32 v19, v18, v22
	if (ex) { float r0 = esc_fmul(F(v18), F(v22)); v19 = U(r0); }
	// 427: v_mul_f32_e32 v18, v18, v30
	if (ex) { float r0 = esc_fmul(F(v18), F(v30)); v18 = U(r0); }
	// 428: v_mul_f32_e32 v22, v24, v28
	if (ex) { float r0 = esc_fmul(F(v24), F(v28)); v22 = U(r0); }
	// 429: v_mul_f32_e32 v23, v23, v28
	if (ex) { float r0 = esc_fmul(F(v23), F(v28)); v23 = U(r0); }
	// 430: v_mul_f32_e32 v21, v21, v28
	if (ex) { float r0 = esc_fmul(F(v21), F(v28)); v21 = U(r0); }
	// 431: v_mad_f32 v6, v26, v19, v22
	if (ex) { precise float r0 = F(v26) * F(v19); precise float r1 = r0 + F(v22); v6 = U(r1); }
	// 432: v_mad_f32 v9, v27, v19, v23
	if (ex) { precise float r0 = F(v27) * F(v19); precise float r1 = r0 + F(v23); v9 = U(r1); }
	// 433: v_mad_f32 v10, v25, v19, v21
	if (ex) { precise float r0 = F(v25) * F(v19); precise float r1 = r0 + F(v21); v10 = U(r1); }
	// 434: v_mac_f32_e32 v6, v18, v12
	if (ex) { precise float r0 = F(v18) * F(v12); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 435: v_mac_f32_e32 v9, v18, v17
	if (ex) { precise float r0 = F(v18) * F(v17); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 436: v_mac_f32_e32 v10, v18, v20
	if (ex) { precise float r0 = F(v18) * F(v20); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 437: v_mul_f32_e32 v18, v6, v6
	if (ex) { float r0 = esc_fmul(F(v6), F(v6)); v18 = U(r0); }
	// 438: v_mac_f32_e32 v18, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 439: v_mac_f32_e32 v18, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 440: v_rsq_f32_e32 v21, v18
	if (ex) { v21 = U(inversesqrt(flush(F(v18)))); }
	// 441: v_mul_f32_e32 v19, v21, v6
	if (ex) { float r0 = esc_fmul(F(v21), F(v6)); v19 = U(r0); }
	// 442: v_mul_f32_e32 v20, v21, v10
	if (ex) { float r0 = esc_fmul(F(v21), F(v10)); v20 = U(r0); }
	// 443: v_mul_f32_e32 v18, v21, v9
	if (ex) { float r0 = esc_fmul(F(v21), F(v9)); v18 = U(r0); }
	// 444: v_mad_f32 v12, |v21|, |v9|, |v19|
	if (ex) { precise float r0 = abs(F(v21)) * abs(F(v9)); precise float r1 = r0 + abs(F(v19)); v12 = U(r1); }
	// 445: v_mac_f32_e64 v12, |v10|, |v21|
	if (ex) { precise float r0 = abs(F(v10)) * abs(F(v21)); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 446: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	// 447: v_mul_f32_e32 v17, v12, v20
	if (ex) { float r0 = esc_fmul(F(v12), F(v20)); v17 = U(r0); }
	// 448: v_mul_f32_e32 v20, v12, v19
	if (ex) { float r0 = esc_fmul(F(v12), F(v19)); v20 = U(r0); }
	// 449: v_mul_f32_e32 v19, v12, v18
	if (ex) { float r0 = esc_fmul(F(v12), F(v18)); v19 = U(r0); }
	// 450: v_mov_b32_e32 v12, v20
	if (ex) { v12 = v20; }
	ex = ex && !(F(v17) >= F(0x00000000u)); // 451: v_cmpx_nge_f32_sdwa v17, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 453: v_cmp_le_f32_e32 vcc, 0, v20
	// 454: v_add_f32_sdwa v12, -1.0, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v19))); v12 = U(r0); }
	// 455: v_add_f32_sdwa v17, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v17 = U(r0); }
	// 456: v_cndmask_b32_sdwa v12, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v12))) : v12); }
	m106 = ex && (F(0x00000000u) <= F(v19)); // 457: v_cmp_le_f32_e32 vcc, 0, v19
	// 458: v_cndmask_b32_sdwa v19, v17, -v17, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? U((-F(v17))) : v17); }
	ex = m0; // 459: s_mov_b64 exec, s[0:1]
	// 460: s_load_dwordx2 s[0:1], s[28:29], 0x9c
	s0 = ubo(37);
	s1 = ubo(38);
	// 461: s_load_dword vcc_lo, s[28:29], 0xa4
	s106 = ubo(39);
	// 462: v_add_f32_sdwa v20, -1.0, s35 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s35)); v20 = U(r0); }
	// 464: v_max_f32_sdwa v17, 0, s1 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s1)), 0.0, 1.0); v17 = U(cl); }
	// 465: v_mul_f32_e32 v22, vcc_lo, v11
	if (ex) { float r0 = esc_fmul(F(s106), F(v11)); v22 = U(r0); }
	// 466: v_sub_f32_e32 v21, v13, v43
	if (ex) { float r0 = esc_fsub(F(v13), F(v43)); v21 = U(r0); }
	m2 = ex && !(F(v36) <= F(s20)); // 467: v_cmp_nle_f32_sdwa s[2:3], v36, s20 src0_sel:DWORD src1_sel:DWORD
	// 468: v_sub_f32_e32 v18, v15, v44
	if (ex) { float r0 = esc_fsub(F(v15), F(v44)); v18 = U(r0); }
	// 469: v_mad_f32 v17, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 470: v_mad_f32 v20, v22, v20, vcc_lo clamp
	if (ex) { precise float r0 = F(v22) * F(v20); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 471: v_mac_f32_e32 v43, v21, v11
	if (ex) { precise float r0 = F(v21) * F(v11); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 472: s_load_dword vcc_lo, s[28:29], 0x30
	s106 = ubo(40);
	// 473: v_cndmask_b32_e64 v6, 0, v36, s[2:3]
	if (ex) { v6 = (m2 ? v36 : 0x00000000u); }
	// 474: v_cvt_u32_f32_e32 v23, v17
	if (ex) { v23 = cvt_u32(F(v17)); }
	s106 = (s106 << (0x0000000cu & 31u)); // 476: s_lshl_b32 vcc_lo, vcc_lo, 12
	// 477: v_interp_p1_f32_e32 v17, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 478: v_fma_f32 v22, 0.5, v19, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v19), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 479: v_mad_f32 v20, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 480: v_lshl_or_b32 v23, v23, 4, 0xf04
	if (ex) { v23 = ((v23 << (0x00000004u & 31u)) | 0x00000f04u); }
	// 481: v_fma_f32 v26, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 482: v_add_f32_sdwa v19, -1.0, s21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s21)); v19 = U(r0); }
	// 483: v_log_f32_sdwa v21, |v43| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v21 = U(log2(flush(abs(F(v43))))); }
	// 484: v_sub_f32_e32 v28, v14, v45
	if (ex) { float r0 = esc_fsub(F(v14), F(v45)); v28 = U(r0); }
	// 485: v_and_or_b32 v10, 0xf0000ff4, v23, vcc_lo
	if (ex) { v10 = ((0xf0000ff4u & v23) | s106); }
	// 486: v_mac_f32_e32 v44, v18, v11
	if (ex) { precise float r0 = F(v18) * F(v11); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 487: s_load_dword vcc_lo, s[28:29], 0x24
	s106 = ubo(41);
	if (ex) v17 = iattr(0, 2); // 488: v_interp_p2_f32_e32 v17, v1, attr0.z
	// 489: v_interp_p1_f32_e32 v8, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 490: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 491: v_mad_f32 v24, 0x457ff000, v22, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 492: v_and_b32_e32 v22, 0xf000fff4, v10
	if (ex) { v22 = (0xf000fff4u & v10); }
	// 493: v_cvt_u32_f32_e32 v25, v20
	if (ex) { v25 = cvt_u32(F(v20)); }
	// 495: v_max_f32_sdwa v23, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v23 = U(cl); }
	// 496: v_mad_f32 v20, 0x457ff000, v26, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 497: v_mad_f32 v10, v6, v19, 1.0
	if (ex) { precise float r0 = F(v6) * F(v19); precise float r1 = r0 + F(0x3f800000u); v10 = U(r1); }
	// 498: v_mul_f32_e32 v18, 0x3ee8ba2e, v21
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v21)); v18 = U(r0); }
	// 499: v_log_f32_sdwa v19, |v44| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v44))))); }
	// 500: v_mac_f32_e32 v45, v28, v11
	if (ex) { precise float r0 = F(v28) * F(v11); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 501: v_mul_f32_e32 v11, v16, v11
	if (ex) { float r0 = esc_fmul(F(v16), F(v11)); v11 = U(r0); }
	// 502: v_rcp_f32_e32 v9, v17
	if (ex) { v9 = U((1.0 / flush(F(v17)))); }
	if (ex) v8 = iattr(0, 1); // 503: v_interp_p2_f32_e32 v8, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 504: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 505: v_cvt_u32_f32_e32 v1, v24
	if (ex) { v1 = cvt_u32(F(v24)); }
	// 506: v_fma_f32 v12, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 507: v_lshl_or_b32 v22, v25, 16, v22
	if (ex) { v22 = ((v25 << (0x00000010u & 31u)) | v22); }
	// 508: v_mad_f32 v23, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 509: v_mul_f32_sdwa v16, 2.0, s42 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s42)); v16 = U(r0); }
	// 510: v_cvt_u32_f32_e32 v17, v20
	if (ex) { v17 = cvt_u32(F(v20)); }
	// 511: v_fma_f32 v7, 0.5, v7, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v7), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 512: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 513: v_exp_f32_e32 v18, v18
	if (ex) { v18 = U(exp2(flush(F(v18)))); }
	// 514: v_mul_f32_e32 v19, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v19 = U(r0); }
	// 515: v_log_f32_sdwa v20, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v20 = U(log2(flush(abs(F(v45))))); }
	// 516: v_mul_f32_e32 v24, v14, v11
	if (ex) { float r0 = esc_fmul(F(v14), F(v11)); v24 = U(r0); }
	// 517: v_mul_f32_e32 v25, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v25 = U(r0); }
	// 518: v_mul_f32_e32 v26, v13, v11
	if (ex) { float r0 = esc_fmul(F(v13), F(v11)); v26 = U(r0); }
	// 519: v_mul_f32_e32 v8, v9, v8
	if (ex) { float r0 = esc_fmul(F(v9), F(v8)); v8 = U(r0); }
	// 520: v_mul_f32_e32 v0, v9, v0
	if (ex) { float r0 = esc_fmul(F(v9), F(v0)); v0 = U(r0); }
	// 521: v_and_b32_e32 v1, 0xfff, v1
	if (ex) { v1 = (0x00000fffu & v1); }
	// 522: v_mad_f32 v9, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 523: v_and_b32_e32 v12, 0xf00ffff4, v22
	if (ex) { v12 = (0xf00ffff4u & v22); }
	// 524: v_cvt_u32_f32_e32 v13, v23
	if (ex) { v13 = cvt_u32(F(v23)); }
	// 525: v_med3_f32 v16, 1.0, v16, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v16), F(0x00000000u)), 0.0, 1.0); v16 = U(cl); }
	// 526: v_and_b32_e32 v17, 0xfff, v17
	if (ex) { v17 = (0x00000fffu & v17); }
	// 527: v_mad_f32 v21, 0x457ff000, v7, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v7); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 528: v_cvt_pk_u8_f32 v7, v10, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v10), 0x00000003u, 0x00000000u); }
	// 529: v_mul_f32_e32 v10, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v10 = U(r0); }
	// 530: v_exp_f32_e32 v18, v19
	if (ex) { v18 = U(exp2(flush(F(v19)))); }
	// 531: v_mul_f32_e32 v19, 0x3ee8ba2e, v20
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v20)); v19 = U(r0); }
	// 532: v_mad_f32 v20, -0.5, v8, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 533: v_mad_f32 v0, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 534: v_lshlrev_b32_e32 v1, 12, v1
	if (ex) { v1 = (v1 << (0x0000000cu & 31u)); }
	// 535: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 536: v_lshl_or_b32 v11, v13, 20, v12
	if (ex) { v11 = ((v13 << (0x00000014u & 31u)) | v12); }
	// 537: v_mad_f32 v12, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 538: v_lshlrev_b32_e32 v13, 12, v17
	if (ex) { v13 = (v17 << (0x0000000cu & 31u)); }
	// 539: v_cvt_u32_f32_e32 v15, v21
	if (ex) { v15 = cvt_u32(F(v21)); }
	// 540: v_max_f32_sdwa v14, 0, s0 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s0)), 0.0, 1.0); v14 = U(cl); }
	// 541: v_cvt_pk_u8_f32 v7, v10, 2, v7
	if (ex) { v7 = cvt_pk_u8(F(v10), 0x00000002u, v7); }
	// 542: v_mul_f32_e32 v10, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v10 = U(r0); }
	// 543: v_exp_f32_e32 v16, v19
	if (ex) { v16 = U(exp2(flush(F(v19)))); }
	// 544: v_mac_f32_e32 v24, v6, v4
	if (ex) { precise float r0 = F(v6) * F(v4); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 545: v_mac_f32_e32 v25, v6, v5
	if (ex) { precise float r0 = F(v6) * F(v5); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 546: v_mac_f32_e32 v26, v6, v37
	if (ex) { precise float r0 = F(v6) * F(v37); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 547: s_load_dwordx2 vcc, s[30:31], 0x2a8
	s106 = ubo(42);
	s107 = ubo(43);
	// 548: v_and_or_b32 v1, 0xfff, v9, v1
	if (ex) { v1 = ((0x00000fffu & v9) | v1); }
	// 549: v_mul_f32_e32 v4, 0x3a83126f, v24
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v24)); v4 = U(r0); }
	// 550: v_mul_f32_e32 v5, 0x3a83126f, v25
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v25)); v5 = U(r0); }
	// 551: v_mul_f32_e32 v6, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v6 = U(r0); }
	// 553: v_mad_f32 v20, v3, vcc_hi, -v20
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 554: v_mad_f32 v0, vcc_lo, v2, -v0
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 555: v_and_b32_e32 v2, 0xf0fffff4, v11
	if (ex) { v2 = (0xf0fffff4u & v11); }
	// 556: v_cvt_u32_f32_e32 v8, v12
	if (ex) { v8 = cvt_u32(F(v12)); }
	// 557: v_and_or_b32 v9, 0xfff, v15, v13
	if (ex) { v9 = ((0x00000fffu & v15) | v13); }
	// 558: v_mul_f32_e32 v11, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v11 = U(r0); }
	// 559: v_cvt_pk_u8_f32 v7, v10, 1, v7
	if (ex) { v7 = cvt_pk_u8(F(v10), 0x00000001u, v7); }
	// 560: v_mul_f32_e32 v10, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v10 = U(r0); }
	// 561: v_cvt_pkrtz_f16_f32_e32 v4, v4, v5
	if (ex) { v4 = pkrtz(F(v4), F(v5)); }
	// 562: v_cvt_pkrtz_f16_f32_e64 v5, v6, 0
	if (ex) { v5 = pkrtz(F(v6), F(0x00000000u)); }
	// 563: v_cvt_pkrtz_f16_f32_e32 v0, v0, v20
	if (ex) { v0 = pkrtz(F(v0), F(v20)); }
	// 564: v_cvt_pk_u8_f32 v1, 0, 3, v1
	if (ex) { v1 = cvt_pk_u8(F(0x00000000u), 0x00000003u, v1); }
	// 565: v_lshl_or_b32 v2, v8, 24, v2
	if (ex) { v2 = ((v8 << (0x00000018u & 31u)) | v2); }
	// 566: v_cvt_pk_u8_f32 v3, v11, 3, v9
	if (ex) { v3 = cvt_pk_u8(F(v11), 0x00000003u, v9); }
	// 567: v_cvt_pk_u8_f32 v6, v10, 0, v7
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000000u, v7); }
	ex = m32; // 568: s_mov_b64 exec, s[32:33]
	if (ex) mrt0 = uvec4(v6, 0u, 0u, 0u); // 569: exp mrt0 v6, off, off, off vm
	if (ex) mrt1 = uvec4(v3, 0u, 0u, 0u); // 570: exp mrt1 v3, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 571: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 572: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 573: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v4, v5, 0u, 0u); // 574: exp mrt5 v4, v4, v5, v5 done compr
}
