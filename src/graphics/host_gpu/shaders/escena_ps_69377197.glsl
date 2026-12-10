// GENERADO por tools/rn/escena/gen.py desde 693771979822e702 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s57 = 0x3d4ccccdu; // 6: s_mov_b32 s57, 0x3d4ccccd
	// 8: s_load_dwordx2 vcc, s[32:33], 0x2d0
	s106 = ubo(0);
	s107 = ubo(1);
	// 11: s_load_dwordx2 s[54:55], s[50:51], 0x40
	s54 = ubo(2);
	s55 = ubo(3);
	// 12: s_load_dword s52, s[50:51], 0x20
	s52 = ubo(4);
	// 16: s_load_dword s53, s[50:51], 0x60
	s53 = ubo(5);
	// 17: s_load_dword s58, s[50:51], 0xc8
	s58 = ubo(6);
	m60 = ex; // 18: s_mov_b64 s[60:61], exec
	ex = esc_exec_vivo(); // 19: s_wqm_b64 exec, exec
	// 20: s_load_dword s56, s[32:33], 0x300
	s56 = ubo(7);
	if (ex) v12 = imov(1, 2, 1); // 21: v_interp_mov_f32_e32 v12, p20, attr1.z
	if (ex) v7 = imov(1, 3, 2); // 22: v_interp_mov_f32_e32 v7, p0, attr1.w
	if (ex) v14 = imov(1, 3, 1); // 23: v_interp_mov_f32_e32 v14, p20, attr1.w
	if (ex) v10 = imov(1, 2, 2); // 24: v_interp_mov_f32_e32 v10, p0, attr1.z
	if (ex) v4 = imov(1, 2, 0); // 25: v_interp_mov_f32_e32 v4, p10, attr1.z
	if (ex) v6 = imov(3, 0, 2); // 26: v_interp_mov_f32_e32 v6, p0, attr3.x
	if (ex) v5 = imov(1, 3, 0); // 27: v_interp_mov_f32_e32 v5, p10, attr1.w
	// 28: v_fma_mix_f32 v13, 1.0, v14, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v7))); v13 = U(r0); }
	// 29: v_fma_mix_f32 v15, 1.0, v12, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v10 >> 16u)))); v15 = U(r0); }
	// 30: v_fma_mix_f32 v11, 1.0, v4, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v10))); v11 = U(r0); }
	// 31: v_fma_mix_f32 v9, 1.0, v4, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v10 >> 16u)))); v9 = U(r0); }
	// 32: v_fma_mix_f32 v4, 1.0, v12, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v10))); v4 = U(r0); }
	// 33: v_fma_mix_f32 v12, 1.0, v14, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v7 >> 16u)))); v12 = U(r0); }
	// 34: v_fma_mix_f32 v8, 1.0, v5, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 35: v_fma_mix_f32 v19, v0, v11, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v10)); v19 = U(r0); }
	if (ex) v11 = imov(3, 2, 2); // 36: v_interp_mov_f32_e32 v11, p0, attr3.z
	// 37: v_fma_mix_f32 v20, v0, v9, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v10 >> 16u))); v20 = U(r0); }
	if (ex) v9 = imov(3, 2, 0); // 38: v_interp_mov_f32_e32 v9, p10, attr3.z
	if (ex) v10 = imov(3, 2, 1); // 39: v_interp_mov_f32_e32 v10, p20, attr3.z
	// 40: v_fma_mix_f32 v5, 1.0, v5, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v7))); v5 = U(r0); }
	// 41: v_mac_f32_e32 v19, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 42: v_fma_mix_f32 v31, v0, v8, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v7 >> 16u))); v31 = U(r0); }
	// 43: v_fma_mix_f32 v14, 1.0, v9, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v11))); v14 = U(r0); }
	// 44: v_fma_mix_f32 v16, 1.0, v9, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v11 >> 16u)))); v16 = U(r0); }
	// 45: v_fma_mix_f32 v21, v0, v5, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v7)); v21 = U(r0); }
	if (ex) v7 = imov(3, 3, 2); // 46: v_interp_mov_f32_e32 v7, p0, attr3.w
	// 47: v_fma_mix_f32 v9, 1.0, v10, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v11))); v9 = U(r0); }
	// 48: v_mac_f32_e32 v20, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 49: v_mac_f32_e32 v31, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	if (ex) v12 = imov(3, 3, 0); // 50: v_interp_mov_f32_e32 v12, p10, attr3.w
	// 51: v_mac_f32_e32 v21, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 52: v_fma_mix_f32 v13, 1.0, v10, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v11 >> 16u)))); v13 = U(r0); }
	// 54: v_add_f32_e32 v5, vcc_hi, v20
	if (ex) { float r0 = esc_fadd(F(s107), F(v20)); v5 = U(r0); }
	// 55: v_fma_mix_f32 v29, v0, v14, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v11)); v29 = U(r0); }
	if (ex) v14 = imov(3, 3, 1); // 56: v_interp_mov_f32_e32 v14, p20, attr3.w
	// 57: v_fma_mix_f32 v28, v0, v16, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v11 >> 16u))); v28 = U(r0); }
	if (ex) v11 = imov(3, 1, 2); // 58: v_interp_mov_f32_e32 v11, p0, attr3.y
	// 59: v_fma_mix_f32 v16, 1.0, v12, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v7))); v16 = U(r0); }
	// 60: v_fma_mix_f32 v10, 1.0, v12, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v7 >> 16u)))); v10 = U(r0); }
	if (ex) v12 = imov(3, 1, 0); // 61: v_interp_mov_f32_e32 v12, p10, attr3.y
	// 62: v_mac_f32_e32 v29, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 63: v_fma_mix_f32 v9, 1.0, v14, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	// 64: v_fma_mix_f32 v30, v0, v16, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v7)); v30 = U(r0); }
	if (ex) v16 = imov(3, 1, 1); // 65: v_interp_mov_f32_e32 v16, p20, attr3.y
	// 66: v_fma_mix_f32 v18, 1.0, v12, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v11 >> 16u)))); v18 = U(r0); }
	// 67: v_fma_mix_f32 v17, 1.0, v12, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v11))); v17 = U(r0); }
	if (ex) v12 = imov(3, 0, 0); // 68: v_interp_mov_f32_e32 v12, p10, attr3.x
	// 69: v_mac_f32_e32 v28, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 70: v_fma_mix_f32 v13, 1.0, v14, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v7))); v13 = U(r0); }
	// 71: v_fma_mix_f32 v26, v0, v18, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v11 >> 16u))); v26 = U(r0); }
	// 72: v_fma_mix_f32 v24, v0, v17, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v11)); v24 = U(r0); }
	// 73: v_fma_mix_f32 v15, 1.0, v12, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v6 >> 16u)))); v15 = U(r0); }
	// 74: v_fma_mix_f32 v12, 1.0, v12, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v6))); v12 = U(r0); }
	// 75: v_mac_f32_e32 v30, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 76: v_fma_mix_f32 v13, 1.0, v16, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v11))); v13 = U(r0); }
	// 77: v_fma_mix_f32 v27, v0, v10, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v7 >> 16u))); v27 = U(r0); }
	// 78: v_fma_mix_f32 v7, 1.0, v16, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v11 >> 16u)))); v7 = U(r0); }
	if (ex) v11 = imov(3, 0, 1); // 79: v_interp_mov_f32_e32 v11, p20, attr3.x
	// 80: v_fma_mix_f32 v37, v0, v12, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v6)); v37 = U(r0); }
	// 81: v_sub_f32_e32 v16, vcc_hi, v5
	if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v16 = U(r0); }
	// 82: v_mac_f32_e32 v24, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 83: v_fma_mix_f32 v25, v0, v15, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v6 >> 16u))); v25 = U(r0); }
	// 84: v_fma_mix_f32 v15, 1.0, v11, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v6))); v15 = U(r0); }
	// 85: v_fma_mix_f32 v14, 1.0, v11, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v6 >> 16u)))); v14 = U(r0); }
	if (ex) v6 = imov(2, 1, 2); // 86: v_interp_mov_f32_e32 v6, p0, attr2.y
	// 87: v_mul_f32_e32 v12, v24, v30
	if (ex) { float r0 = esc_fmul(F(v24), F(v30)); v12 = U(r0); }
	// 88: v_mac_f32_e32 v26, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 89: v_mac_f32_e32 v37, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 90: v_add_f32_e32 v15, vcc_lo, v19
	if (ex) { float r0 = esc_fadd(F(s106), F(v19)); v15 = U(r0); }
	// 91: v_cvt_f32_i32_e32 v7, v6
	if (ex) { v7 = U(float(int(v6))); }
	// 92: v_mac_f32_e32 v25, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 93: v_mul_f32_e32 v11, v26, v29
	if (ex) { float r0 = esc_fmul(F(v26), F(v29)); v11 = U(r0); }
	// 94: image_sample v13, [v31, v37], s[8:15], s[36:39] dmask:0x4 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v31), F(v37))); if (ex) { v13 = U(r[2]); } }
	// 95: v_sub_f32_e32 v18, vcc_lo, v15
	if (ex) { float r0 = esc_fsub(F(s106), F(v15)); v18 = U(r0); }
	// 96: s_load_dword vcc_lo, s[32:33], 0x2d8
	s106 = ubo(8);
	// 97: v_mac_f32_e64 v12, -v26, v28
	if (ex) { precise float r0 = (-F(v26)) * F(v28); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 99: v_add_f32_e32 v8, vcc_lo, v21
	if (ex) { float r0 = esc_fadd(F(s106), F(v21)); v8 = U(r0); }
	// 100: v_mul_f32_e32 v4, v25, v28
	if (ex) { float r0 = esc_fmul(F(v25), F(v28)); v4 = U(r0); }
	// 101: v_mac_f32_e64 v11, -v25, v30
	if (ex) { precise float r0 = (-F(v25)) * F(v30); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 102: v_mul_f32_sdwa v14, s52, s55 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s52), F(s55)); v14 = U(r0); }
	// 103: v_mul_f32_e32 v33, v7, v12
	if (ex) { float r0 = esc_fmul(F(v7), F(v12)); v33 = U(r0); }
	// 104: v_sub_f32_e32 v8, vcc_lo, v8
	if (ex) { float r0 = esc_fsub(F(s106), F(v8)); v8 = U(r0); }
	// 105: v_mac_f32_e64 v4, -v24, v29
	if (ex) { precise float r0 = (-F(v24)) * F(v29); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 106: v_mul_f32_e32 v34, v7, v11
	if (ex) { float r0 = esc_fmul(F(v7), F(v11)); v34 = U(r0); }
	if (ex) v6 = imov(2, 0, 2); // 107: v_interp_mov_f32_e32 v6, p0, attr2.x
	// 108: image_sample v43, [v31, v37], s[16:23], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v31), F(v37))); if (ex) { v43 = U(r[0]); } }
	// 109: v_rcp_f32_e32 v11, s53
	if (ex) { v11 = U((1.0 / flush(F(s53)))); }
	// 110: v_mul_f32_e32 v35, v7, v4
	if (ex) { float r0 = esc_fmul(F(v7), F(v4)); v35 = U(r0); }
	// 111: v_rcp_f32_e32 v12, s58
	if (ex) { v12 = U((1.0 / flush(F(s58)))); }
	// 112: buffer_load_dwordx4 v[4:7], v6, s[44:47], 0 idxen offset:112
	if (ex) v4 = ubo(60);
	if (ex) v5 = ubo(61);
	if (ex) v6 = ubo(62);
	if (ex) v7 = ubo(63);
	// 113: s_load_dword vcc_hi, s[50:51], 0xf8
	s107 = ubo(9);
	// 114: v_mov_b32_e32 v32, 0x3f4ccccd
	if (ex) { v32 = 0x3f4ccccdu; }
	// 116: v_rcp_f32_e32 v42, vcc_hi
	if (ex) { v42 = U((1.0 / flush(F(s107)))); }
	// 117: v_mov_b32_e32 v36, 0
	if (ex) { v36 = 0x00000000u; }
	// 118: v_mov_b32_e32 v40, 0
	if (ex) { v40 = 0x00000000u; }
	// 119: v_mov_b32_e32 v41, 1.0
	if (ex) { v41 = 0x3f800000u; }
	// 120: v_mov_b32_e32 v39, 0
	if (ex) { v39 = 0x00000000u; }
	// 121: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 122: v_mac_f32_e32 v27, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 123: v_mul_f32_e32 v9, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v9 = U(r0); }
	m34 = ex; // 124: s_mov_b64 s[34:35], exec
	// 125: v_mac_f32_e32 v9, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 126: v_mac_f32_e32 v9, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 127: v_rsq_f32_e32 v10, v9
	if (ex) { v10 = U(inversesqrt(flush(F(v9)))); }
	// 128: v_mul_f32_e32 v9, v10, v18
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); v9 = U(r0); }
	// 129: v_mul_f32_e32 v16, v10, v16
	if (ex) { float r0 = esc_fmul(F(v10), F(v16)); v16 = U(r0); }
	// 130: v_mul_f32_e32 v19, v10, v8
	if (ex) { float r0 = esc_fmul(F(v10), F(v8)); v19 = U(r0); }
	// 132: v_subrev_f32_e32 v23, s54, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s54)); v23 = U(r0); }
	// 133: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 134: v_mul_f32_e32 v20, v29, v9
	if (ex) { float r0 = esc_fmul(F(v29), F(v9)); v20 = U(r0); }
	// 135: v_mul_f32_e32 v22, v33, v9
	if (ex) { float r0 = esc_fmul(F(v33), F(v9)); v22 = U(r0); }
	// 136: v_mul_f32_e32 v21, v25, v9
	if (ex) { float r0 = esc_fmul(F(v25), F(v9)); v21 = U(r0); }
	// 137: v_mul_f32_e32 v14, v14, v23
	if (ex) { float r0 = esc_fmul(F(v14), F(v23)); v14 = U(r0); }
	// 138: v_mov_b32_e32 v8, 1.0
	if (ex) { v8 = 0x3f800000u; }
	// 139: v_mad_f32 v38, v28, v16, v20
	if (ex) { precise float r0 = F(v28) * F(v16); precise float r1 = r0 + F(v20); v38 = U(r1); }
	// 140: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 141: v_mad_f32 v20, v24, v16, v21
	if (ex) { precise float r0 = F(v24) * F(v16); precise float r1 = r0 + F(v21); v20 = U(r1); }
	// 142: v_mad_f32 v16, v34, v16, v22
	if (ex) { precise float r0 = F(v34) * F(v16); precise float r1 = r0 + F(v22); v16 = U(r1); }
	// 143: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 144: v_mac_f32_e32 v38, v19, v30
	if (ex) { precise float r0 = F(v19) * F(v30); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 145: v_mac_f32_e32 v20, v19, v26
	if (ex) { precise float r0 = F(v19) * F(v26); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 146: v_mac_f32_e32 v16, v19, v35
	if (ex) { precise float r0 = F(v19) * F(v35); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 147: v_mul_f32_e32 v19, v38, v38
	if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v19 = U(r0); }
	// 149: v_mac_f32_e64 v42, v42, -v7
	if (ex) { precise float r0 = F(v42) * (-F(v7)); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 150: v_mad_f32 v4, 2.0, v4, v43
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(v43); v4 = U(r1); }
	// 151: v_mac_f32_e32 v43, 2.0, v5
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 152: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 153: v_mac_f32_e32 v19, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v19); v19 = U(r1); }
	m106 = ex && !(F(v42) <= F(s57)); // 154: v_cmp_nle_f32_sdwa vcc, v42, s57 src0_sel:DWORD src1_sel:DWORD
	// 155: v_add_f32_e32 v4, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v4 = U(r0); }
	// 156: v_add_f32_e32 v5, -1.0, v43
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v43)); v5 = U(r0); }
	// 157: v_max_f32_sdwa v7, 0, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v42)), 0.0, 1.0); v7 = U(cl); }
	// 158: v_mac_f32_e32 v19, v20, v20
	if (ex) { precise float r0 = F(v20) * F(v20); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 159: v_mul_f32_e32 v4, v11, v4
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v4 = U(r0); }
	// 160: v_mul_f32_e32 v42, v12, v5
	if (ex) { float r0 = esc_fmul(F(v12), F(v5)); v42 = U(r0); }
	// 161: v_cndmask_b32_e32 v7, 0, v7, vcc
	if (ex) { v7 = (m106 ? v7 : 0x00000000u); }
	// 162: v_rsq_f32_e32 v19, v19
	if (ex) { v19 = U(inversesqrt(flush(F(v19)))); }
	m106 = ex && !(F(v4) <= F(s57)); // 163: v_cmp_nle_f32_sdwa vcc, v4, s57 src0_sel:DWORD src1_sel:DWORD
	// 164: v_max_f32_sdwa v5, 0, v42 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v42)), 0.0, 1.0); v5 = U(cl); }
	// 165: v_mul_f32_e32 v15, v19, v38
	if (ex) { float r0 = esc_fmul(F(v19), F(v38)); v15 = U(r0); }
	// 166: v_mad_f32 v22, v15, v14, v31
	if (ex) { precise float r0 = F(v15) * F(v14); precise float r1 = r0 + F(v31); v22 = U(r1); }
	// 167: v_mul_f32_sdwa v14, v19, -v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v19), (-F(v14))); v14 = U(r0); }
	// 168: v_max_f32_sdwa v19, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v19 = U(cl); }
	// 169: v_mad_f32 v23, v14, v16, v37
	if (ex) { precise float r0 = F(v14) * F(v16); precise float r1 = r0 + F(v37); v23 = U(r1); }
	// 170: v_cndmask_b32_e32 v43, 0, v19, vcc
	if (ex) { v43 = (m106 ? v19 : 0x00000000u); }
	m106 = ex && !(F(v42) <= F(s57)); // 171: v_cmp_nle_f32_sdwa vcc, v42, s57 src0_sel:DWORD src1_sel:DWORD
	// 172: image_sample v[11:13], v[22:23], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v22), F(v23))); if (ex) { v11 = U(r[0]); v12 = U(r[1]); v13 = U(r[2]); } }
	// 173: image_sample v[14:16], v[22:23], s[24:31], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v22), F(v23))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); v16 = U(r[2]); } }
	// 174: image_sample v[20:21], v[22:23], s[8:15], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v22), F(v23))); if (ex) { v20 = U(r[0]); v21 = U(r[1]); } }
	// 175: v_cndmask_b32_e32 v38, 0, v5, vcc
	if (ex) { v38 = (m106 ? v5 : 0x00000000u); }
	// 177: v_mad_f32 v47, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 178: v_mad_f32 v45, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v45 = U(r1); }
	// 179: v_mul_f32_e32 v5, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v5 = U(r0); }
	// 180: v_mac_f32_e32 v5, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 181: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 182: v_max_f32_e32 v5, 0, v5
	if (ex) { v5 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 183: v_sqrt_f32_e32 v46, v5
	if (ex) { v46 = U(sqrt(flush(F(v5)))); }
	ex = ex && (F(0x3d4ccccdu) < F(v4)); // 184: v_cmpx_lt_f32_e32 0x3d4ccccd, v4
	// 186: s_load_dword vcc_lo, s[50:51], 0x58
	s106 = ubo(10);
	// 187: s_load_dwordx4 s[24:27], s[50:51], 0x64
	s24 = ubo(11);
	s25 = ubo(12);
	s26 = ubo(13);
	s27 = ubo(14);
	// 188: s_load_dword vcc_hi, s[50:51], 0x74
	s107 = ubo(15);
	// 192: image_sample v[8:10], v[22:23], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v22), F(v23))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	// 195: image_sample v[4:6], v[22:23], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v22), F(v23))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 197: v_mad_f32 v36, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 198: v_mad_f32 v40, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v40 = U(r1); }
	// 199: v_mul_f32_e32 v4, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v4 = U(r0); }
	// 200: v_mac_f32_e32 v4, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 201: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 202: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 203: v_sqrt_f32_e32 v41, v4
	if (ex) { v41 = U(sqrt(flush(F(v4)))); }
	// 205: v_mad_f32 v11, s56, s25, v22
	if (ex) { precise float r0 = F(s56) * F(s25); precise float r1 = r0 + F(v22); v11 = U(r1); }
	// 206: v_mad_f32 v12, s56, s27, v23
	if (ex) { precise float r0 = F(s56) * F(s27); precise float r1 = r0 + F(v23); v12 = U(r1); }
	// 207: v_mad_f32 v4, s56, s26, v22
	if (ex) { precise float r0 = F(s56) * F(s26); precise float r1 = r0 + F(v22); v4 = U(r1); }
	// 208: v_mad_f32 v5, s56, vcc_hi, v23
	if (ex) { precise float r0 = F(s56) * F(s107); precise float r1 = r0 + F(v23); v5 = U(r1); }
	// 210: image_sample v[17:19], v[22:23], s[16:23], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v22), F(v23))); if (ex) { v17 = U(r[0]); v18 = U(r[1]); v19 = U(r[2]); } }
	// 211: v_mov_b32_e32 v32, s24
	if (ex) { v32 = s24; }
	// 212: image_sample v11, v[11:12], s[0:7], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v11), F(v12))); if (ex) { v11 = U(r[0]); } }
	// 213: image_sample v4, v[4:5], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); } }
	// 215: v_mul_f32_e32 v12, vcc_lo, v17
	if (ex) { float r0 = esc_fmul(F(s106), F(v17)); v12 = U(r0); }
	// 217: v_mul_f32_e32 v5, vcc_lo, v11
	if (ex) { float r0 = esc_fmul(F(s106), F(v11)); v5 = U(r0); }
	// 218: v_mul_f32_e32 v11, v12, v11
	if (ex) { float r0 = esc_fmul(F(v12), F(v11)); v11 = U(r0); }
	// 220: v_mul_f32_e32 v5, v5, v4
	if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
	// 221: v_mul_f32_e32 v39, v11, v4
	if (ex) { float r0 = esc_fmul(F(v11), F(v4)); v39 = U(r0); }
	// 222: v_mul_f32_e32 v17, v5, v18
	if (ex) { float r0 = esc_fmul(F(v5), F(v18)); v17 = U(r0); }
	// 223: v_mul_f32_e32 v18, v5, v19
	if (ex) { float r0 = esc_fmul(F(v5), F(v19)); v18 = U(r0); }
	ex = m34; // 224: s_mov_b64 exec, s[34:35]
	// 225: v_sub_f32_e32 v5, v36, v47
	if (ex) { float r0 = esc_fsub(F(v36), F(v47)); v5 = U(r0); }
	// 226: v_sub_f32_e32 v11, v40, v45
	if (ex) { float r0 = esc_fsub(F(v40), F(v45)); v11 = U(r0); }
	// 227: v_sub_f32_e32 v12, v41, v46
	if (ex) { float r0 = esc_fsub(F(v41), F(v46)); v12 = U(r0); }
	// 229: v_sub_f32_e32 v4, v9, v15
	if (ex) { float r0 = esc_fsub(F(v9), F(v15)); v4 = U(r0); }
	// 230: v_sub_f32_e32 v8, v8, v14
	if (ex) { float r0 = esc_fsub(F(v8), F(v14)); v8 = U(r0); }
	// 231: v_mac_f32_e32 v47, v5, v43
	if (ex) { precise float r0 = F(v5) * F(v43); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 232: v_mad_f32 v19, v43, v11, v45
	if (ex) { precise float r0 = F(v43) * F(v11); precise float r1 = r0 + F(v45); v19 = U(r1); }
	// 233: v_mad_f32 v40, v43, v12, v46
	if (ex) { precise float r0 = F(v43) * F(v12); precise float r1 = r0 + F(v46); v40 = U(r1); }
	// 234: v_sub_f32_e32 v9, v10, v16
	if (ex) { float r0 = esc_fsub(F(v10), F(v16)); v9 = U(r0); }
	// 235: v_sub_f32_e32 v6, v6, v13
	if (ex) { float r0 = esc_fsub(F(v6), F(v13)); v6 = U(r0); }
	// 236: v_mul_f32_e32 v5, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v5 = U(r0); }
	// 237: v_mad_f32 v45, v43, v8, v14
	if (ex) { precise float r0 = F(v43) * F(v8); precise float r1 = r0 + F(v14); v45 = U(r1); }
	// 238: v_mad_f32 v46, v43, v4, v15
	if (ex) { precise float r0 = F(v43) * F(v4); precise float r1 = r0 + F(v15); v46 = U(r1); }
	// 240: v_sub_f32_e32 v4, v32, v20
	if (ex) { float r0 = esc_fsub(F(v32), F(v20)); v4 = U(r0); }
	// 241: v_mad_f32 v10, v43, v9, v16
	if (ex) { precise float r0 = F(v43) * F(v9); precise float r1 = r0 + F(v16); v10 = U(r1); }
	// 242: v_mac_f32_e32 v5, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 243: v_mad_f32 v8, v43, v6, v13
	if (ex) { precise float r0 = F(v43) * F(v6); precise float r1 = r0 + F(v13); v8 = U(r1); }
	// 244: v_mul_f32_e32 v41, v39, v43
	if (ex) { float r0 = esc_fmul(F(v39), F(v43)); v41 = U(r0); }
	// 245: v_mad_f32 v9, v43, v4, v20
	if (ex) { precise float r0 = F(v43) * F(v4); precise float r1 = r0 + F(v20); v9 = U(r1); }
	// 246: v_mul_f32_e32 v44, v17, v43
	if (ex) { float r0 = esc_fmul(F(v17), F(v43)); v44 = U(r0); }
	// 247: v_mac_f32_e32 v5, v40, v40
	if (ex) { precise float r0 = F(v40) * F(v40); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 248: v_mul_f32_e32 v43, v18, v43
	if (ex) { float r0 = esc_fmul(F(v18), F(v43)); v43 = U(r0); }
	// 249: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 250: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 251: v_mov_b32_e32 v6, 0
	if (ex) { v6 = 0x00000000u; }
	// 252: v_rsq_f32_e32 v39, v5
	if (ex) { v39 = U(inversesqrt(flush(F(v5)))); }
	// 253: v_mov_b32_e32 v17, 1.0
	if (ex) { v17 = 0x3f800000u; }
	// 254: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 255: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 256: v_mul_f32_e32 v36, v39, v47
	if (ex) { float r0 = esc_fmul(F(v39), F(v47)); v36 = U(r0); }
	// 257: v_mul_f32_e32 v20, v39, v19
	if (ex) { float r0 = esc_fmul(F(v39), F(v19)); v20 = U(r0); }
	// 258: v_mul_f32_e32 v19, v39, v40
	if (ex) { float r0 = esc_fmul(F(v39), F(v40)); v19 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v42)); // 259: v_cmpx_lt_f32_e32 0x3d4ccccd, v42
	// 261: v_mov_b32_e32 v6, 0.5
	if (ex) { v6 = 0x3f000000u; }
	// 262: s_load_dwordx8 s[16:23], s[50:51], 0x90
	s16 = ubo(16);
	s17 = ubo(17);
	s18 = ubo(18);
	s20 = ubo(19);
	s21 = ubo(20);
	s22 = ubo(21);
	s23 = ubo(22);
	// 264: s_load_dwordx2 vcc, s[50:51], 0xcc
	s106 = ubo(23);
	s107 = ubo(24);
	// 265: s_load_dwordx4 s[44:47], s[50:51], 0xb8
	s44 = ubo(25);
	s45 = ubo(26);
	s46 = ubo(27);
	s47 = ubo(28);
	// 268: s_load_dword s52, s[32:33], 0x970
	s52 = ubo(29);
	// 270: v_mul_f32_e32 v5, s22, v31
	if (ex) { float r0 = esc_fmul(F(s22), F(v31)); v5 = U(r0); }
	// 271: v_mul_f32_e32 v4, s23, v37
	if (ex) { float r0 = esc_fmul(F(s23), F(v37)); v4 = U(r0); }
	// 272: v_mad_f32 v31, s56, vcc_lo, v22
	if (ex) { precise float r0 = F(s56) * F(s106); precise float r1 = r0 + F(v22); v31 = U(r1); }
	// 273: v_mad_f32 v23, s56, vcc_hi, v23
	if (ex) { precise float r0 = F(s56) * F(s107); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 274: v_mul_f32_sdwa v22, s52, s45 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s52), F(s45)); v22 = U(r0); }
	// 275: v_mad_f32 v5, s56, s20, v5
	if (ex) { precise float r0 = F(s56) * F(s20); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 276: v_mad_f32 v4, s56, s21, v4
	if (ex) { precise float r0 = F(s56) * F(s21); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 277: v_mov_b32_e32 v17, s16
	if (ex) { v17 = s16; }
	// 278: v_mov_b32_e32 v15, s17
	if (ex) { v15 = s17; }
	// 279: v_mov_b32_e32 v16, s18
	if (ex) { v16 = s18; }
	// 280: image_sample v[4:5], [v5, v4], s[24:31], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v5), F(v4))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 282: v_mac_f32_e32 v31, s46, v4
	if (ex) { precise float r0 = F(s46) * F(v4); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 283: v_mac_f32_e32 v23, s46, v5
	if (ex) { precise float r0 = F(s46) * F(v5); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 284: image_sample v4, [v31, v23], s[0:7], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v31), F(v23))); if (ex) { v4 = U(r[0]); } }
	// 286: v_log_f32_sdwa v4, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v4))))); }
	// 287: v_mul_f32_e32 v4, s47, v4
	if (ex) { float r0 = esc_fmul(F(s47), F(v4)); v4 = U(r0); }
	// 288: v_exp_f32_e32 v4, v4
	if (ex) { v4 = U(exp2(flush(F(v4)))); }
	// 289: v_mul_f32_e32 v5, s44, v4
	if (ex) { float r0 = esc_fmul(F(s44), F(v4)); v5 = U(r0); }
	// 290: image_sample v[4:6], v[5:6], s[8:15], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v5), F(v6))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 292: v_mul_f32_e32 v32, v22, v4
	if (ex) { float r0 = esc_fmul(F(v22), F(v4)); v32 = U(r0); }
	// 293: v_mul_f32_e32 v4, v22, v5
	if (ex) { float r0 = esc_fmul(F(v22), F(v5)); v4 = U(r0); }
	// 294: v_mul_f32_e32 v6, v22, v6
	if (ex) { float r0 = esc_fmul(F(v22), F(v6)); v6 = U(r0); }
	ex = m34; // 295: s_mov_b64 exec, s[34:35]
	// 296: s_load_dwordx2 vcc, s[32:33], 0x2a8
	s106 = ubo(30);
	s107 = ubo(31);
	// 297: v_mul_f32_e32 v5, v29, v36
	if (ex) { float r0 = esc_fmul(F(v29), F(v36)); v5 = U(r0); }
	// 298: v_mul_f32_e32 v31, v28, v36
	if (ex) { float r0 = esc_fmul(F(v28), F(v36)); v31 = U(r0); }
	// 299: v_mul_f32_e32 v29, v30, v36
	if (ex) { float r0 = esc_fmul(F(v30), F(v36)); v29 = U(r0); }
	// 300: v_interp_p1_f32_e32 v28, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 301: v_interp_p1_f32_e32 v23, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 302: v_mad_f32 v22, v33, v20, v5
	if (ex) { precise float r0 = F(v33) * F(v20); precise float r1 = r0 + F(v5); v22 = U(r1); }
	// 303: v_mac_f32_e32 v31, v20, v34
	if (ex) { precise float r0 = F(v20) * F(v34); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 304: v_mad_f32 v5, v35, v20, v29
	if (ex) { precise float r0 = F(v35) * F(v20); precise float r1 = r0 + F(v29); v5 = U(r1); }
	if (ex) v28 = iattr(0, 2); // 305: v_interp_p2_f32_e32 v28, v1, attr0.z
	// 306: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 307: v_mac_f32_e32 v22, v19, v25
	if (ex) { precise float r0 = F(v19) * F(v25); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 308: v_mac_f32_e32 v31, v19, v24
	if (ex) { precise float r0 = F(v19) * F(v24); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 309: v_mac_f32_e32 v5, v19, v26
	if (ex) { precise float r0 = F(v19) * F(v26); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 310: v_rcp_f32_e32 v19, v28
	if (ex) { v19 = U((1.0 / flush(F(v28)))); }
	if (ex) v0 = iattr(0, 0); // 311: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 312: v_mul_f32_e32 v30, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v30 = U(r0); }
	if (ex) v23 = iattr(0, 1); // 313: v_interp_p2_f32_e32 v23, v1, attr0.y
	// 314: v_sub_f32_e32 v28, v32, v41
	if (ex) { float r0 = esc_fsub(F(v32), F(v41)); v28 = U(r0); }
	// 315: v_sub_f32_e32 v1, v4, v44
	if (ex) { float r0 = esc_fsub(F(v4), F(v44)); v1 = U(r0); }
	// 316: v_sub_f32_e32 v29, v6, v43
	if (ex) { float r0 = esc_fsub(F(v6), F(v43)); v29 = U(r0); }
	// 317: v_mad_f32 v6, v31, v31, v30
	if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v30); v6 = U(r1); }
	// 318: v_mul_f32_e32 v23, v19, v23
	if (ex) { float r0 = esc_fmul(F(v19), F(v23)); v23 = U(r0); }
	// 319: v_mul_f32_e32 v19, v19, v0
	if (ex) { float r0 = esc_fmul(F(v19), F(v0)); v19 = U(r0); }
	// 320: v_mad_f32 v14, v17, v45, -v45
	if (ex) { precise float r0 = F(v17) * F(v45); precise float r1 = r0 + (-F(v45)); v14 = U(r1); }
	// 321: v_mad_f32 v15, v15, v46, -v46
	if (ex) { precise float r0 = F(v15) * F(v46); precise float r1 = r0 + (-F(v46)); v15 = U(r1); }
	// 322: v_mac_f32_e32 v6, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 323: v_mad_f32 v0, -0.5, v23, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 324: v_mad_f32 v16, v16, v10, -v10
	if (ex) { precise float r0 = F(v16) * F(v10); precise float r1 = r0 + (-F(v10)); v16 = U(r1); }
	// 325: v_mac_f32_e32 v41, v28, v38
	if (ex) { precise float r0 = F(v28) * F(v38); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 326: v_mac_f32_e32 v44, v1, v38
	if (ex) { precise float r0 = F(v1) * F(v38); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 327: v_rsq_f32_e32 v13, v6
	if (ex) { v13 = U(inversesqrt(flush(F(v6)))); }
	// 328: v_mad_f32 v1, 0.5, v19, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 329: v_mac_f32_e32 v43, v29, v38
	if (ex) { precise float r0 = F(v29) * F(v38); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 331: v_mad_f32 v0, v3, vcc_hi, -v0
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 332: v_mac_f32_e64 v41, v7, -v41
	if (ex) { precise float r0 = F(v7) * (-F(v41)); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 333: v_mul_f32_e32 v19, v13, v22
	if (ex) { float r0 = esc_fmul(F(v13), F(v22)); v19 = U(r0); }
	// 334: v_mul_f32_e32 v22, v13, v5
	if (ex) { float r0 = esc_fmul(F(v13), F(v5)); v22 = U(r0); }
	// 335: v_mul_f32_e32 v17, v13, v31
	if (ex) { float r0 = esc_fmul(F(v13), F(v31)); v17 = U(r0); }
	// 336: v_mad_f32 v1, vcc_lo, v2, -v1
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 337: v_mac_f32_e64 v44, v7, -v44
	if (ex) { precise float r0 = F(v7) * (-F(v44)); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 338: v_mad_f32 v2, |v13|, |v31|, |v19|
	if (ex) { precise float r0 = abs(F(v13)) * abs(F(v31)); precise float r1 = r0 + abs(F(v19)); v2 = U(r1); }
	// 339: v_mac_f32_e64 v43, v7, -v43
	if (ex) { precise float r0 = F(v7) * (-F(v43)); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 340: v_mac_f32_e32 v45, v14, v38
	if (ex) { precise float r0 = F(v14) * F(v38); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 341: v_mac_f32_e32 v46, v15, v38
	if (ex) { precise float r0 = F(v15) * F(v38); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 342: v_mac_f32_e32 v10, v16, v38
	if (ex) { precise float r0 = F(v16) * F(v38); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 343: v_mac_f32_e64 v2, |v5|, |v13|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v13)); precise float r1 = r0 + F(v2); v2 = U(r1); }
	// 344: v_rcp_f32_e32 v5, v2
	if (ex) { v5 = U((1.0 / flush(F(v2)))); }
	// 345: v_mul_f32_e32 v11, v5, v22
	if (ex) { float r0 = esc_fmul(F(v5), F(v22)); v11 = U(r0); }
	// 346: v_mul_f32_e32 v12, v5, v19
	if (ex) { float r0 = esc_fmul(F(v5), F(v19)); v12 = U(r0); }
	// 347: v_mul_f32_e32 v13, v5, v17
	if (ex) { float r0 = esc_fmul(F(v5), F(v17)); v13 = U(r0); }
	// 348: v_mov_b32_e32 v5, v12
	if (ex) { v5 = v12; }
	ex = ex && !(F(v11) >= F(0x00000000u)); // 349: v_cmpx_nge_f32_sdwa v11, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 351: v_cmp_le_f32_e32 vcc, 0, v12
	// 352: v_add_f32_sdwa v5, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v5 = U(r0); }
	// 353: v_add_f32_sdwa v11, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v11 = U(r0); }
	// 354: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v13)); // 355: v_cmp_le_f32_e32 vcc, 0, v13
	// 356: v_cndmask_b32_sdwa v13, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v11))) : v11); }
	ex = m34; // 357: s_mov_b64 exec, s[34:35]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 358: s_bfm_b32 vcc_lo, 4, 20
	// 359: v_fma_f32 v12, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 360: v_log_f32_sdwa v14, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v10))))); }
	// 361: v_log_f32_sdwa v10, |v46| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v10 = U(log2(flush(abs(F(v46))))); }
	// 362: v_max_f32_sdwa v11, 0, v27 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v27)), 0.0, 1.0); v11 = U(cl); }
	// 363: v_add_f32_sdwa v7, |v25|, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v25)), abs(F(v24))); v7 = U(r0); }
	// 364: v_mad_f32 v13, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 365: v_mul_f32_e32 v14, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v14 = U(r0); }
	// 366: v_fma_f32 v12, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 367: v_mul_f32_e32 v5, 0x437f0000, v21
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v21)); v5 = U(r0); }
	// 368: v_mul_f32_e32 v10, 0x3ee8ba2e, v10
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v10)); v10 = U(r0); }
	// 369: v_cvt_u32_f32_e32 v16, v13
	if (ex) { v16 = cvt_u32(F(v13)); }
	// 370: v_exp_f32_e32 v15, v14
	if (ex) { v15 = U(exp2(flush(F(v14)))); }
	// 371: v_log_f32_sdwa v13, |v45| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v45))))); }
	// 372: v_mad_f32 v11, 0x41700000, v11, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 373: v_add_f32_sdwa v7, v7, |v26| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v26))); v7 = U(r0); }
	// 374: v_and_b32_e32 v14, 0xfff, v16
	if (ex) { v14 = (0x00000fffu & v16); }
	// 375: v_mad_f32 v12, 0x457ff000, v12, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 376: v_mul_f32_e32 v6, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v6 = U(r0); }
	// 377: v_cvt_pk_u8_f32 v15, v5, 3, 0
	if (ex) { v15 = cvt_pk_u8(F(v5), 0x00000003u, 0x00000000u); }
	// 378: v_exp_f32_e32 v10, v10
	if (ex) { v10 = U(exp2(flush(F(v10)))); }
	// 379: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 380: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 381: v_rcp_f32_e32 v5, v7
	if (ex) { v5 = U((1.0 / flush(F(v7)))); }
	// 382: v_lshlrev_b32_e32 v7, 12, v14
	if (ex) { v7 = (v14 << (0x0000000cu & 31u)); }
	// 383: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 384: v_max_f32_sdwa v9, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v9 = U(cl); }
	// 385: v_cvt_pk_u8_f32 v6, v6, 2, v15
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000002u, v15); }
	// 386: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 387: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 388: v_lshl_or_b32 v11, v11, 4, 0x8001
	if (ex) { v11 = ((v11 << (0x00000004u & 31u)) | 0x00008001u); }
	// 389: v_max_f32_sdwa v14, 0, v8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v8)), 0.0, 1.0); v14 = U(cl); }
	// 390: v_mul_f32_e32 v8, v5, v26
	if (ex) { float r0 = esc_fmul(F(v5), F(v26)); v8 = U(r0); }
	// 391: v_and_or_b32 v7, 0xfff, v12, v7
	if (ex) { v7 = ((0x00000fffu & v12) | v7); }
	// 392: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 393: v_cvt_pk_u8_f32 v12, v10, 1, v6
	if (ex) { v12 = cvt_pk_u8(F(v10), 0x00000001u, v6); }
	// 394: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	// 395: v_and_or_b32 v11, 0xff0080f1, v11, vcc_lo
	if (ex) { v11 = ((0xff0080f1u & v11) | s106); }
	// 396: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 397: v_mul_f32_e32 v10, v5, v25
	if (ex) { float r0 = esc_fmul(F(v5), F(v25)); v10 = U(r0); }
	// 398: v_cvt_pk_u8_f32 v6, v9, 3, v7
	if (ex) { v6 = cvt_pk_u8(F(v9), 0x00000003u, v7); }
	// 399: v_cvt_pk_u8_f32 v7, v13, 0, v12
	if (ex) { v7 = cvt_pk_u8(F(v13), 0x00000000u, v12); }
	// 400: v_mul_f32_e32 v9, v5, v24
	if (ex) { float r0 = esc_fmul(F(v5), F(v24)); v9 = U(r0); }
	// 401: v_cvt_pk_u8_f32 v5, v14, 3, v11
	if (ex) { v5 = cvt_pk_u8(F(v14), 0x00000003u, v11); }
	// 402: v_mov_b32_e32 v11, v10
	if (ex) { v11 = v10; }
	ex = ex && !(F(v8) >= F(0x00000000u)); // 403: v_cmpx_nge_f32_sdwa v8, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 405: v_cmp_le_f32_e32 vcc, 0, v10
	// 406: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 407: v_cndmask_b32_sdwa v11, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 408: v_cmp_le_f32_e32 vcc, 0, v9
	// 409: v_add_f32_sdwa v8, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v8 = U(r0); }
	// 410: v_cndmask_b32_sdwa v9, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v8))) : v8); }
	ex = m34; // 411: s_mov_b64 exec, s[34:35]
	// 412: v_fma_f32 v8, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v8 = U(cl); }
	// 413: v_mul_f32_e32 v3, 0x3a83126f, v44
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v44)); v3 = U(r0); }
	// 414: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 415: v_mul_f32_e32 v4, 0x3a83126f, v43
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v43)); v4 = U(r0); }
	// 416: v_mul_f32_e32 v2, 0x3a83126f, v41
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v41)); v2 = U(r0); }
	// 417: v_mad_f32 v8, 0x437f0000, v8, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v8 = U(r1); }
	// 418: v_cvt_pkrtz_f16_f32_e32 v0, v1, v0
	if (ex) { v0 = pkrtz(F(v1), F(v0)); }
	// 419: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 420: v_cvt_pkrtz_f16_f32_e32 v1, v2, v3
	if (ex) { v1 = pkrtz(F(v2), F(v3)); }
	// 421: v_cvt_u32_f32_sdwa v3, v8 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v3 = (v3 & 0xff00ffffu) | ((cvt_u32(F(v8)) & 0xffu) << 16u); }
	// 422: v_cvt_pkrtz_f16_f32_e64 v2, v4, 0
	if (ex) { v2 = pkrtz(F(v4), F(0x00000000u)); }
	// 423: v_cvt_u32_f32_e32 v4, v9
	if (ex) { v4 = cvt_u32(F(v9)); }
	// 424: v_lshlrev_b32_sdwa v3, 8, v3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v3 = (((v3 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 425: v_and_or_b32 v3, 0xff, v4, v3
	if (ex) { v3 = ((0x000000ffu & v4) | v3); }
	ex = m60; // 426: s_mov_b64 exec, s[60:61]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 427: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 428: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v5, 0u, 0u, 0u); // 429: exp mrt2 v5, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 430: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 431: exp mrt4 v0, v0, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 432: exp mrt5 v1, v1, v2, v2 done compr
}
