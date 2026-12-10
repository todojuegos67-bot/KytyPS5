// GENERADO por tools/rn/escena/gen.py desde d648c07528912fff (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx4 s[32:35], s[68:69], 0x70
	s32 = ubo(0);
	s33 = ubo(1);
	s34 = ubo(2);
	s35 = ubo(3);
	// 8: s_load_dword vcc_hi, s[70:71], 0x300
	s107 = ubo(4);
	// 13: s_load_dwordx2 s[80:81], s[70:71], 0x2d0
	s80 = ubo(5);
	s81 = ubo(6);
	// 14: s_load_dword vcc_lo, s[70:71], 0x2d8
	s106 = ubo(7);
	// 15: s_load_dwordx2 s[72:73], s[68:69], 0x80
	s72 = ubo(8);
	s73 = ubo(9);
	// 18: s_load_dwordx8 s[36:43], s[68:69], 0x20
	s36 = ubo(10);
	s37 = ubo(11);
	s38 = ubo(12);
	s39 = ubo(13);
	s40 = ubo(14);
	s41 = ubo(15);
	s42 = ubo(16);
	s43 = ubo(17);
	// 20: s_load_dwordx4 s[60:63], s[68:69], 0x40
	s60 = ubo(18);
	s61 = ubo(19);
	s62 = ubo(20);
	s63 = ubo(21);
	// 21: s_load_dwordx2 s[74:75], s[68:69], 0x58
	s74 = ubo(22);
	s75 = ubo(23);
	// 24: s_load_dwordx2 s[76:77], s[70:71], 0x2a8
	s76 = ubo(24);
	s77 = ubo(25);
	m78 = ex; // 25: s_mov_b64 s[78:79], exec
	ex = esc_exec_vivo(); // 26: s_wqm_b64 exec, exec
	if (ex) v4 = imov(1, 2, 2); // 27: v_interp_mov_f32_e32 v4, p0, attr1.z
	if (ex) v8 = imov(1, 2, 0); // 28: v_interp_mov_f32_e32 v8, p10, attr1.z
	if (ex) v10 = imov(1, 3, 2); // 29: v_interp_mov_f32_e32 v10, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 30: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v6 = imov(1, 3, 1); // 31: v_interp_mov_f32_e32 v6, p20, attr1.w
	if (ex) v14 = imov(1, 2, 1); // 32: v_interp_mov_f32_e32 v14, p20, attr1.z
	// 33: v_fma_mix_f32 v13, 1.0, v8, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v4))); v13 = U(r0); }
	if (ex) v7 = imov(3, 1, 0); // 34: v_interp_mov_f32_e32 v7, p10, attr3.y
	// 35: v_fma_mix_f32 v12, 1.0, v5, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v10))); v12 = U(r0); }
	// 36: v_fma_mix_f32 v9, 1.0, v6, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v10))); v9 = U(r0); }
	// 37: v_fma_mix_f32 v6, 1.0, v6, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v10 >> 16u)))); v6 = U(r0); }
	// 38: v_fma_mix_f32 v11, 1.0, v5, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v10 >> 16u)))); v11 = U(r0); }
	// 39: v_fma_mix_f32 v5, 1.0, v8, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 40: v_fma_mix_f32 v15, v0, v12, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v10)); v15 = U(r0); }
	if (ex) v8 = imov(1, 1, 2); // 41: v_interp_mov_f32_e32 v8, p0, attr1.y
	if (ex) v12 = imov(1, 1, 0); // 42: v_interp_mov_f32_e32 v12, p10, attr1.y
	if (ex) v24 = imov(3, 2, 0); // 43: v_interp_mov_f32_e32 v24, p10, attr3.z
	// 44: v_fma_mix_f32 v18, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v18 = U(r0); }
	// 45: v_mac_f32_e32 v15, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v9 = imov(3, 0, 1); // 46: v_interp_mov_f32_e32 v9, p20, attr3.x
	// 47: v_fma_mix_f32 v34, v0, v11, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v10 >> 16u))); v34 = U(r0); }
	// 48: v_fma_mix_f32 v11, 1.0, v12, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v8 >> 16u)))); v11 = U(r0); }
	// 49: v_fma_mix_f32 v12, 1.0, v12, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v8))); v12 = U(r0); }
	// 50: v_mul_f32_e32 v5, s35, v15
	if (ex) { float r0 = esc_fmul(F(s35), F(v15)); v5 = U(r0); }
	// 51: v_fma_mix_f32 v10, v0, v13, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v4)); v10 = U(r0); }
	// 52: v_mac_f32_e32 v34, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 53: v_fma_mix_f32 v6, 1.0, v14, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v4 >> 16u)))); v6 = U(r0); }
	// 54: v_fma_mix_f32 v4, 1.0, v14, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v4))); v4 = U(r0); }
	// 55: v_mad_f32 v5, vcc_hi, s33, v5
	if (ex) { precise float r0 = F(s107) * F(s33); precise float r1 = r0 + F(v5); v5 = U(r1); }
	if (ex) v14 = imov(1, 1, 1); // 56: v_interp_mov_f32_e32 v14, p20, attr1.y
	// 57: v_fma_mix_f32 v17, v0, v12, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v8)); v17 = U(r0); }
	// 58: v_mac_f32_e32 v18, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 59: v_fma_mix_f32 v13, v0, v11, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32((v8 >> 16u))); v13 = U(r0); }
	if (ex) v12 = imov(3, 0, 0); // 60: v_interp_mov_f32_e32 v12, p10, attr3.x
	// 61: v_fma_mix_f32 v19, 1.0, v14, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v8))); v19 = U(r0); }
	// 62: v_fma_mix_f32 v20, 1.0, v14, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v8 >> 16u)))); v20 = U(r0); }
	if (ex) v14 = imov(3, 0, 2); // 63: v_interp_mov_f32_e32 v14, p0, attr3.x
	// 64: v_mac_f32_e32 v10, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 65: v_mul_f32_e32 v4, s34, v18
	if (ex) { float r0 = esc_fmul(F(s34), F(v18)); v4 = U(r0); }
	// 66: v_mac_f32_e32 v17, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 67: v_mac_f32_e32 v13, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 68: v_fma_mix_f32 v21, 1.0, v12, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v14))); v21 = U(r0); }
	if (ex) v8 = imov(3, 2, 2); // 69: v_interp_mov_f32_e32 v8, p0, attr3.z
	// 70: v_mad_f32 v4, vcc_hi, s32, v4
	if (ex) { precise float r0 = F(s107) * F(s32); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 72: v_add_f32_e32 v22, s80, v17
	if (ex) { float r0 = esc_fadd(F(s80), F(v17)); v22 = U(r0); }
	// 73: v_add_f32_e32 v20, s81, v13
	if (ex) { float r0 = esc_fadd(F(s81), F(v13)); v20 = U(r0); }
	// 74: v_fma_mix_f32 v17, 1.0, v12, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v14 >> 16u)))); v17 = U(r0); }
	// 75: v_add_f32_e32 v10, vcc_lo, v10
	if (ex) { float r0 = esc_fadd(F(s106), F(v10)); v10 = U(r0); }
	// 76: image_sample v[4:5], v[4:5], s[44:51], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 77: v_sub_f32_e32 v12, s80, v22
	if (ex) { float r0 = esc_fsub(F(s80), F(v22)); v12 = U(r0); }
	// 78: v_sub_f32_e32 v22, s81, v20
	if (ex) { float r0 = esc_fsub(F(s81), F(v20)); v22 = U(r0); }
	// 79: v_fma_mix_f32 v16, 1.0, v9, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v14))); v16 = U(r0); }
	if (ex) v23 = imov(3, 2, 1); // 80: v_interp_mov_f32_e32 v23, p20, attr3.z
	// 81: v_fma_mix_f32 v13, v0, v17, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v14 >> 16u))); v13 = U(r0); }
	// 82: v_mul_f32_e32 v20, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v20 = U(r0); }
	if (ex) v17 = imov(3, 1, 1); // 83: v_interp_mov_f32_e32 v17, p20, attr3.y
	// 84: v_fma_mix_f32 v19, 1.0, v9, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v14 >> 16u)))); v19 = U(r0); }
	if (ex) v9 = imov(3, 1, 2); // 85: v_interp_mov_f32_e32 v9, p0, attr3.y
	// 86: v_fma_mix_f32 v14, v0, v21, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v14)); v14 = U(r0); }
	// 87: v_sub_f32_e32 v21, vcc_lo, v10
	if (ex) { float r0 = esc_fsub(F(s106), F(v10)); v21 = U(r0); }
	// 88: v_mul_f32_e32 v11, v34, v34
	if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v11 = U(r0); }
	// 89: v_mac_f32_e32 v13, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 90: v_fma_mix_f32 v25, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v25 = U(r0); }
	// 91: v_fma_mix_f32 v26, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v26 = U(r0); }
	// 92: v_mac_f32_e32 v14, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 93: v_fma_mix_f32 v19, 1.0, v17, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v9))); v19 = U(r0); }
	// 94: v_mul_f32_e32 v6, s38, v18
	if (ex) { float r0 = esc_fmul(F(s38), F(v18)); v6 = U(r0); }
	// 95: v_fma_mix_f32 v7, v0, v25, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v9 >> 16u))); v7 = U(r0); }
	// 96: v_fma_mix_f32 v25, 1.0, v17, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v9 >> 16u)))); v25 = U(r0); }
	// 97: v_fma_mix_f32 v35, v0, v26, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v9)); v35 = U(r0); }
	// 98: v_mad_f32 v26, v22, v22, v20
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v20); v26 = U(r1); }
	// 99: v_fma_mix_f32 v20, 1.0, v23, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v8))); v20 = U(r0); }
	// 100: v_mac_f32_e32 v11, v14, v14
	if (ex) { precise float r0 = F(v14) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 101: v_mad_f32 v6, vcc_hi, s36, v6
	if (ex) { precise float r0 = F(s107) * F(s36); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 102: v_mac_f32_e32 v35, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 103: v_mac_f32_e32 v26, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 104: v_mad_f32 v19, v1, v25, v7
	if (ex) { precise float r0 = F(v1) * F(v25); precise float r1 = r0 + F(v7); v19 = U(r1); }
	// 105: v_fma_mix_f32 v7, 1.0, v24, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v8))); v7 = U(r0); }
	// 106: v_mac_f32_e32 v11, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v24 = imov(2, 0, 2); // 107: v_interp_mov_f32_e32 v24, p0, attr2.x
	// 108: v_rsq_f32_e32 v25, v26
	if (ex) { v25 = U(inversesqrt(flush(F(v26)))); }
	// 109: v_mul_f32_e32 v23, v13, v35
	if (ex) { float r0 = esc_fmul(F(v13), F(v35)); v23 = U(r0); }
	// 110: v_fma_mix_f32 v16, v0, v7, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32(v8)); v16 = U(r0); }
	// 112: v_mad_f32 v7, s73, v4, v18
	if (ex) { precise float r0 = F(s73) * F(v4); precise float r1 = r0 + F(v18); v7 = U(r1); }
	// 113: v_mad_f32 v8, s73, v5, v15
	if (ex) { precise float r0 = F(s73) * F(v5); precise float r1 = r0 + F(v15); v8 = U(r1); }
	// 114: v_mul_f32_e32 v12, v25, v12
	if (ex) { float r0 = esc_fmul(F(v25), F(v12)); v12 = U(r0); }
	// 115: v_mul_f32_e32 v22, v25, v22
	if (ex) { float r0 = esc_fmul(F(v25), F(v22)); v22 = U(r0); }
	// 116: v_mul_f32_e32 v29, v25, v21
	if (ex) { float r0 = esc_fmul(F(v25), F(v21)); v29 = U(r0); }
	// 117: v_mac_f32_e32 v16, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 118: image_sample v[9:10], v[7:8], s[8:15], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); } }
	// 119: v_mul_f32_e32 v25, v34, v12
	if (ex) { float r0 = esc_fmul(F(v34), F(v12)); v25 = U(r0); }
	// 120: v_rsq_f32_e32 v11, v11
	if (ex) { v11 = U(inversesqrt(flush(F(v11)))); }
	// 121: v_cvt_f32_i32_e32 v24, v24
	if (ex) { v24 = U(float(int(v24))); }
	// 122: v_mul_f32_e32 v20, v14, v16
	if (ex) { float r0 = esc_fmul(F(v14), F(v16)); v20 = U(r0); }
	// 123: v_mac_f32_e64 v23, -v34, v16
	if (ex) { precise float r0 = (-F(v34)) * F(v16); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 124: v_mac_f32_e32 v25, v22, v14
	if (ex) { precise float r0 = F(v22) * F(v14); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 125: v_mul_f32_e32 v17, v34, v19
	if (ex) { float r0 = esc_fmul(F(v34), F(v19)); v17 = U(r0); }
	// 126: v_mul_f32_e32 v26, v35, v12
	if (ex) { float r0 = esc_fmul(F(v35), F(v12)); v26 = U(r0); }
	// 127: v_mac_f32_e64 v20, -v13, v19
	if (ex) { precise float r0 = (-F(v13)) * F(v19); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 128: v_mul_f32_e32 v28, s39, v15
	if (ex) { float r0 = esc_fmul(F(s39), F(v15)); v28 = U(r0); }
	// 129: v_mac_f32_e32 v25, v29, v13
	if (ex) { precise float r0 = F(v29) * F(v13); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 130: v_interp_p1_f32_e32 v30, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 131: v_mul_f32_e32 v21, v24, v23
	if (ex) { float r0 = esc_fmul(F(v24), F(v23)); v21 = U(r0); }
	// 132: v_mul_f32_e32 v23, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v23 = U(r0); }
	// 133: v_mac_f32_e64 v17, -v14, v35
	if (ex) { precise float r0 = (-F(v14)) * F(v35); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 134: v_mac_f32_e32 v26, v22, v19
	if (ex) { precise float r0 = F(v22) * F(v19); precise float r1 = r0 + F(v26); v26 = U(r1); }
	if (ex) v30 = iattr(0, 2); // 135: v_interp_p2_f32_e32 v30, v1, attr0.z
	// 136: s_load_dword vcc_lo, s[68:69], 0x50
	s106 = ubo(26);
	// 137: v_mul_f32_e32 v12, v23, v12
	if (ex) { float r0 = esc_fmul(F(v23), F(v12)); v12 = U(r0); }
	// 138: v_mul_f32_e32 v24, v24, v17
	if (ex) { float r0 = esc_fmul(F(v24), F(v17)); v24 = U(r0); }
	// 139: v_mad_f32 v17, vcc_hi, s37, v28
	if (ex) { precise float r0 = F(s107) * F(s37); precise float r1 = r0 + F(v28); v17 = U(r1); }
	// 140: v_mac_f32_e32 v26, v29, v16
	if (ex) { precise float r0 = F(v29) * F(v16); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 141: v_rcp_f32_e32 v32, v30
	if (ex) { v32 = U((1.0 / flush(F(v30)))); }
	// 142: v_mad_f32 v20, v21, v22, v12
	if (ex) { precise float r0 = F(v21) * F(v22); precise float r1 = r0 + F(v12); v20 = U(r1); }
	// 143: v_mul_f32_sdwa v22, v11, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v11), F(v25)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 144: image_sample v[11:12], [v6, v17], s[16:23], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v6), F(v17))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); } }
	// 145: v_mul_f32_e32 v27, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v27 = U(r0); }
	m82 = ex; // 146: s_mov_b64 s[82:83], exec
	// 147: v_mac_f32_e32 v20, v29, v24
	if (ex) { precise float r0 = F(v29) * F(v24); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 148: v_log_f32_e32 v6, v22
	if (ex) { v6 = U(log2(flush(F(v22)))); }
	// 149: v_interp_p1_f32_e32 v29, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 150: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 151: v_mov_b32_e32 v22, 0.5
	if (ex) { v22 = 0x3f000000u; }
	// 152: v_mac_f32_e32 v27, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 154: v_mad_f32 v9, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 155: v_mul_f32_e32 v28, s40, v6
	if (ex) { float r0 = esc_fmul(F(s40), F(v6)); v28 = U(r0); }
	if (ex) v29 = iattr(0, 1); // 156: v_interp_p2_f32_e32 v29, v1, attr0.y
	// 157: image_sample v[4:6], v[7:8], s[24:31], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 158: v_mac_f32_e32 v27, v25, v25
	if (ex) { precise float r0 = F(v25) * F(v25); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 159: v_mul_f32_e32 v30, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v30 = U(r0); }
	// 160: v_exp_f32_e32 v25, v28
	if (ex) { v25 = U(exp2(flush(F(v28)))); }
	// 161: v_mad_f32 v28, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 162: v_mul_f32_e32 v17, v32, v29
	if (ex) { float r0 = esc_fmul(F(v32), F(v29)); v17 = U(r0); }
	// 163: v_rsq_f32_e32 v31, v27
	if (ex) { v31 = U(inversesqrt(flush(F(v27)))); }
	if (ex) v0 = iattr(0, 0); // 164: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 166: v_mac_f32_e32 v30, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 168: v_mul_f32_e32 v31, vcc_lo, v31
	if (ex) { float r0 = esc_fmul(F(s106), F(v31)); v31 = U(r0); }
	// 169: s_load_dword vcc_lo, s[70:71], 0x970
	s106 = ubo(27);
	// 171: v_mul_f32_sdwa v33, vcc_lo, s42 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s42)); v33 = U(r0); }
	// 172: v_sub_f32_e32 v29, 1.0, v30
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v30)); v29 = U(r0); }
	// 173: v_mul_f32_e32 v0, v32, v0
	if (ex) { float r0 = esc_fmul(F(v32), F(v0)); v0 = U(r0); }
	// 174: v_mad_f32 v1, v31, v26, v18
	if (ex) { precise float r0 = F(v31) * F(v26); precise float r1 = r0 + F(v18); v1 = U(r1); }
	// 175: v_mad_f32 v20, v31, -v20, v15
	if (ex) { precise float r0 = F(v31) * (-F(v20)); precise float r1 = r0 + F(v15); v20 = U(r1); }
	// 176: v_sub_f32_sdwa v15, s60, s61 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s60), F(s61)); v15 = U(r0); }
	// 177: v_max_f32_e32 v18, 0, v29
	if (ex) { v18 = U(fmax_e(F(0x00000000u), F(v29))); }
	// 178: v_mad_f32 v31, -0.5, v17, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v31 = U(r1); }
	// 179: v_mad_f32 v1, s74, v1, s62
	if (ex) { precise float r0 = F(s74) * F(v1); precise float r1 = r0 + F(s62); v1 = U(r1); }
	// 180: v_mad_f32 v20, s75, v20, s63
	if (ex) { precise float r0 = F(s75) * F(v20); precise float r1 = r0 + F(s63); v20 = U(r1); }
	// 181: v_mad_f32 v32, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v32 = U(r1); }
	// 182: v_mad_f32 v31, v3, s77, -v31
	if (ex) { precise float r0 = F(v3) * F(s77); precise float r1 = r0 + (-F(v31)); v31 = U(r1); }
	// 184: v_mad_f32 v17, s43, v11, v1
	if (ex) { precise float r0 = F(s43) * F(v11); precise float r1 = r0 + F(v1); v17 = U(r1); }
	// 185: v_mac_f32_e32 v20, s43, v12
	if (ex) { precise float r0 = F(s43) * F(v12); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 186: v_mul_f32_e32 v12, s72, v33
	if (ex) { float r0 = esc_fmul(F(s72), F(v33)); v12 = U(r0); }
	// 187: v_mad_f32 v32, s76, v2, -v32
	if (ex) { precise float r0 = F(s76) * F(v2); precise float r1 = r0 + (-F(v32)); v32 = U(r1); }
	// 188: image_sample v[0:2], v[7:8], s[0:7], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 189: v_sqrt_f32_e32 v7, v18
	if (ex) { v7 = U(sqrt(flush(F(v18)))); }
	// 190: image_sample v29, [v17, v20], s[92:99], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v17), F(v20))); if (ex) { v29 = U(r[0]); } }
	// 191: image_sample v18, [v17, v20], s[32:39], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v17), F(v20))); if (ex) { v18 = U(r[0]); } }
	// 193: v_sub_f32_e32 v3, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v3 = U(r0); }
	// 194: v_add_f32_e32 v7, 0x358637bd, v7
	if (ex) { float r0 = esc_fadd(F(0x358637bdu), F(v7)); v7 = U(r0); }
	// 195: v_sub_f32_e32 v27, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v27 = U(r0); }
	// 196: v_sub_f32_e32 v26, 1.0, v6
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v6)); v26 = U(r0); }
	// 197: v_mac_f32_e32 v30, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 198: v_rsq_f32_e32 v8, v30
	if (ex) { v8 = U(inversesqrt(flush(F(v30)))); }
	// 199: v_mul_f32_e32 v33, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v33 = U(r0); }
	// 200: v_mul_f32_e32 v30, v8, v28
	if (ex) { float r0 = esc_fmul(F(v8), F(v28)); v30 = U(r0); }
	// 201: v_mul_f32_e32 v28, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v28 = U(r0); }
	// 202: image_sample v[7:9], [v17, v20], s[84:91], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v17), F(v20))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 203: v_mul_f32_e32 v17, v35, v33
	if (ex) { float r0 = esc_fmul(F(v35), F(v33)); v17 = U(r0); }
	// 204: v_mul_f32_e32 v10, v19, v33
	if (ex) { float r0 = esc_fmul(F(v19), F(v33)); v10 = U(r0); }
	// 205: v_mul_f32_e32 v20, v16, v33
	if (ex) { float r0 = esc_fmul(F(v16), F(v33)); v20 = U(r0); }
	// 206: v_mac_f32_e32 v17, v30, v23
	if (ex) { precise float r0 = F(v30) * F(v23); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 207: v_mac_f32_e32 v10, v30, v21
	if (ex) { precise float r0 = F(v30) * F(v21); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 208: v_mad_f32 v11, v24, v30, v20
	if (ex) { precise float r0 = F(v24) * F(v30); precise float r1 = r0 + F(v20); v11 = U(r1); }
	// 209: v_mac_f32_e32 v17, v28, v34
	if (ex) { precise float r0 = F(v28) * F(v34); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 210: v_mac_f32_e32 v10, v28, v14
	if (ex) { precise float r0 = F(v28) * F(v14); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 211: v_mac_f32_e32 v11, v28, v13
	if (ex) { precise float r0 = F(v28) * F(v13); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 212: v_mul_f32_e32 v13, v17, v17
	if (ex) { float r0 = esc_fmul(F(v17), F(v17)); v13 = U(r0); }
	// 213: v_mac_f32_e32 v13, v10, v10
	if (ex) { precise float r0 = F(v10) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 214: v_mac_f32_e32 v13, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 215: v_rsq_f32_e32 v20, v13
	if (ex) { v20 = U(inversesqrt(flush(F(v13)))); }
	m106 = ex && (F(0x3f000000u) > F(v7)); // 217: v_cmp_gt_f32_e32 vcc, 0.5, v7
	// 218: v_mad_f32 v16, 2.0, v7, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xc0000000u); v16 = U(r1); }
	// 219: v_mul_f32_e32 v17, v20, v17
	if (ex) { float r0 = esc_fmul(F(v20), F(v17)); v17 = U(r0); }
	// 220: v_mul_f32_e32 v24, v20, v11
	if (ex) { float r0 = esc_fmul(F(v20), F(v11)); v24 = U(r0); }
	// 221: v_mul_f32_sdwa v13, v7, v4 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v4)); float om = esc_fmul(r0, 2.0); v13 = U(om); }
	// 222: v_mad_f32 v21, 2.0, v8, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xc0000000u); v21 = U(r1); }
	// 223: v_mul_f32_e32 v14, v20, v10
	if (ex) { float r0 = esc_fmul(F(v20), F(v10)); v14 = U(r0); }
	// 224: v_mad_f32 v10, |v20|, |v10|, |v17|
	if (ex) { precise float r0 = abs(F(v20)) * abs(F(v10)); precise float r1 = r0 + abs(F(v17)); v10 = U(r1); }
	// 225: v_mul_f32_sdwa v19, v8, v5 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v8), F(v5)); float om = esc_fmul(r0, 2.0); v19 = U(om); }
	// 226: v_mad_f32 v21, v27, v21, 1.0
	if (ex) { precise float r0 = F(v27) * F(v21); precise float r1 = r0 + F(0x3f800000u); v21 = U(r1); }
	// 227: v_mac_f32_e64 v10, |v11|, |v20|
	if (ex) { precise float r0 = abs(F(v11)) * abs(F(v20)); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 228: v_mul_f32_e32 v20, s41, v29
	if (ex) { float r0 = esc_fmul(F(s41), F(v29)); v20 = U(r0); }
	// 229: v_rcp_f32_e32 v10, v10
	if (ex) { v10 = U((1.0 / flush(F(v10)))); }
	// 230: v_mul_f32_e32 v23, v20, v25
	if (ex) { float r0 = esc_fmul(F(v20), F(v25)); v23 = U(r0); }
	// 231: v_mad_f32 v20, v3, v16, 1.0
	if (ex) { precise float r0 = F(v3) * F(v16); precise float r1 = r0 + F(0x3f800000u); v20 = U(r1); }
	// 232: v_mul_f32_e32 v11, v10, v24
	if (ex) { float r0 = esc_fmul(F(v10), F(v24)); v11 = U(r0); }
	// 233: image_sample v[3:5], [v23, v22], s[24:31], s[64:67] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v23), F(v22))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 234: v_mad_f32 v23, 2.0, v9, -2.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xc0000000u); v23 = U(r1); }
	// 235: v_mul_f32_e32 v17, v10, v17
	if (ex) { float r0 = esc_fmul(F(v10), F(v17)); v17 = U(r0); }
	// 236: v_mul_f32_sdwa v22, v9, v6 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v9), F(v6)); float om = esc_fmul(r0, 2.0); v22 = U(om); }
	// 237: v_mul_f32_e32 v14, v10, v14
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); v14 = U(r0); }
	// 238: v_cndmask_b32_e32 v7, v20, v13, vcc
	if (ex) { v7 = (m106 ? v13 : v20); }
	m106 = ex && (F(0x3f000000u) > F(v9)); // 239: v_cmp_gt_f32_e32 vcc, 0.5, v9
	// 240: v_mad_f32 v13, v26, v23, 1.0
	if (ex) { precise float r0 = F(v26) * F(v23); precise float r1 = r0 + F(0x3f800000u); v13 = U(r1); }
	// 241: v_mov_b32_e32 v10, v17
	if (ex) { v10 = v17; }
	// 242: v_mad_f32 v6, v18, v15, s61
	if (ex) { precise float r0 = F(v18) * F(v15); precise float r1 = r0 + F(s61); v6 = U(r1); }
	// 243: v_cndmask_b32_e32 v13, v13, v22, vcc
	if (ex) { v13 = (m106 ? v22 : v13); }
	m106 = ex && (F(0x3f000000u) > F(v8)); // 244: v_cmp_gt_f32_e32 vcc, 0.5, v8
	// 245: v_cndmask_b32_e32 v8, v21, v19, vcc
	if (ex) { v8 = (m106 ? v19 : v21); }
	// 247: v_mul_f32_e32 v3, v12, v3
	if (ex) { float r0 = esc_fmul(F(v12), F(v3)); v3 = U(r0); }
	// 248: v_mul_f32_e32 v4, v12, v4
	if (ex) { float r0 = esc_fmul(F(v12), F(v4)); v4 = U(r0); }
	// 249: v_mul_f32_e32 v5, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v5 = U(r0); }
	// 250: v_mul_f32_e32 v0, v3, v0
	if (ex) { float r0 = esc_fmul(F(v3), F(v0)); v0 = U(r0); }
	// 251: v_mul_f32_e32 v1, v4, v1
	if (ex) { float r0 = esc_fmul(F(v4), F(v1)); v1 = U(r0); }
	// 252: v_mul_f32_e32 v2, v5, v2
	if (ex) { float r0 = esc_fmul(F(v5), F(v2)); v2 = U(r0); }
	ex = ex && !(F(v11) >= F(0x00000000u)); // 253: v_cmpx_nge_f32_sdwa v11, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v17)); // 255: v_cmp_le_f32_e32 vcc, 0, v17
	// 256: v_add_f32_sdwa v3, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v3 = U(r0); }
	// 257: v_cndmask_b32_sdwa v10, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v3))) : v3); }
	m106 = ex && (F(0x00000000u) <= F(v14)); // 258: v_cmp_le_f32_e32 vcc, 0, v14
	// 259: v_add_f32_sdwa v3, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v3 = U(r0); }
	// 260: v_cndmask_b32_sdwa v14, v3, -v3, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? U((-F(v3))) : v3); }
	ex = m82; // 261: s_mov_b64 exec, s[82:83]
	// 262: s_load_dwordx2 vcc, s[68:69], 0x60
	s106 = ubo(28);
	s107 = ubo(29);
	// 263: v_fma_f32 v12, 0.5, v14, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v14), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 265: v_max_f32_sdwa v4, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v4 = U(cl); }
	// 266: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 267: v_max_f32_sdwa v5, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v5 = U(cl); }
	// 268: v_log_f32_sdwa v3, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v8))))); }
	// 269: v_mad_f32 v8, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 270: v_mad_f32 v12, 0x41700000, v4, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 271: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 272: v_fma_f32 v4, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 273: v_mad_f32 v5, 0x41700000, v5, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 274: v_cvt_u32_f32_e32 v9, v8
	if (ex) { v9 = cvt_u32(F(v8)); }
	// 275: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 276: v_exp_f32_e32 v8, v13
	if (ex) { v8 = U(exp2(flush(F(v13)))); }
	// 277: v_mul_f32_e32 v3, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v3 = U(r0); }
	// 278: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	// 279: s_load_dword vcc_lo, s[68:69], 0x10
	s106 = ubo(30);
	// 280: v_lshl_or_b32 v12, v12, 8, 0x84
	if (ex) { v12 = ((v12 << (0x00000008u & 31u)) | 0x00000084u); }
	s106 = (s106 << (0x0000000cu & 31u)); // 282: s_lshl_b32 vcc_lo, vcc_lo, 12
	// 283: v_and_b32_e32 v14, 0xfff, v9
	if (ex) { v14 = (0x00000fffu & v9); }
	// 284: v_mad_f32 v4, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v4 = U(r1); }
	// 285: v_cvt_u32_f32_e32 v9, v5
	if (ex) { v9 = cvt_u32(F(v5)); }
	// 286: v_and_or_b32 v5, 0xf0000f84, v12, vcc_lo
	if (ex) { v5 = ((0xf0000f84u & v12) | s106); }
	// 287: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 288: v_exp_f32_e32 v12, v3
	if (ex) { v12 = U(exp2(flush(F(v3)))); }
	// 289: v_mul_f32_e32 v13, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v13 = U(r0); }
	// 290: v_lshlrev_b32_e32 v3, 12, v14
	if (ex) { v3 = (v14 << (0x0000000cu & 31u)); }
	// 291: v_cvt_u32_f32_e32 v4, v4
	if (ex) { v4 = cvt_u32(F(v4)); }
	// 292: v_and_b32_e32 v5, 0xf000ff84, v5
	if (ex) { v5 = (0xf000ff84u & v5); }
	// 293: v_lshlrev_b32_e32 v7, 16, v9
	if (ex) { v7 = (v9 << (0x00000010u & 31u)); }
	// 294: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 295: v_cvt_pk_u8_f32 v8, v8, 2, 0xff000000
	if (ex) { v8 = cvt_pk_u8(F(v8), 0x00000002u, 0xff000000u); }
	// 296: v_mul_f32_e32 v9, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v9 = U(r0); }
	// 297: v_exp_f32_e32 v12, v13
	if (ex) { v12 = U(exp2(flush(F(v13)))); }
	// 298: v_mul_f32_e32 v13, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v13 = U(r0); }
	// 299: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 300: v_mul_f32_e32 v2, 0x3a83126f, v2
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v2)); v2 = U(r0); }
	// 301: v_and_or_b32 v0, 0xfff, v4, v3
	if (ex) { v0 = ((0x00000fffu & v4) | v3); }
	// 302: v_or3_b32 v3, 0xf00000, v7, v5
	if (ex) { v3 = (0x00f00000u | v7 | v5); }
	// 303: v_mul_f32_e32 v4, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v4 = U(r0); }
	// 304: v_cvt_pk_u8_f32 v5, v9, 1, v8
	if (ex) { v5 = cvt_pk_u8(F(v9), 0x00000001u, v8); }
	// 305: v_mul_f32_e32 v6, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v6 = U(r0); }
	// 306: v_cvt_pkrtz_f16_f32_e32 v1, v13, v1
	if (ex) { v1 = pkrtz(F(v13), F(v1)); }
	// 307: v_cvt_pkrtz_f16_f32_e64 v2, v2, 0
	if (ex) { v2 = pkrtz(F(v2), F(0x00000000u)); }
	// 308: v_cvt_pkrtz_f16_f32_e32 v7, v32, v31
	if (ex) { v7 = pkrtz(F(v32), F(v31)); }
	// 309: v_cvt_pk_u8_f32 v8, 0, 3, v0
	if (ex) { v8 = cvt_pk_u8(F(0x00000000u), 0x00000003u, v0); }
	// 310: v_and_b32_e32 v3, 0xf0ffff84, v3
	if (ex) { v3 = (0xf0ffff84u & v3); }
	// 311: v_cvt_pk_u8_f32 v0, v4, 3, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000003u, v0); }
	// 312: v_cvt_pk_u8_f32 v4, v6, 0, v5
	if (ex) { v4 = cvt_pk_u8(F(v6), 0x00000000u, v5); }
	ex = m78; // 313: s_mov_b64 exec, s[78:79]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 314: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 315: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 316: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v8, 0u, 0u, 0u); // 317: exp mrt3 v8, off, off, off
	if (ex) mrt4 = uvec4(v7, 0u, 0u, 0u); // 318: exp mrt4 v7, v7, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 319: exp mrt5 v1, v1, v2, v2 done compr
}
