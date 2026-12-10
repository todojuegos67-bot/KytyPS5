// GENERADO por tools/rn/escena/gen.py desde cbe32b144e402536 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dword s12, s[60:61], 0x2c
	s12 = ubo(0);
	m62 = ex; // 9: s_mov_b64 s[62:63], exec
	ex = esc_exec_vivo(); // 10: s_wqm_b64 exec, exec
	if (ex) v6 = imov(1, 2, 2); // 11: v_interp_mov_f32_e32 v6, p0, attr1.z
	if (ex) v4 = imov(1, 2, 0); // 12: v_interp_mov_f32_e32 v4, p10, attr1.z
	if (ex) v5 = imov(1, 2, 1); // 13: v_interp_mov_f32_e32 v5, p20, attr1.z
	if (ex) v7 = imov(3, 0, 1); // 14: v_interp_mov_f32_e32 v7, p20, attr3.x
	if (ex) v9 = imov(3, 0, 2); // 15: v_interp_mov_f32_e32 v9, p0, attr3.x
	if (ex) v13 = imov(3, 1, 2); // 16: v_interp_mov_f32_e32 v13, p0, attr3.y
	// 17: v_fma_mix_f32 v8, 1.0, v4, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v6))); v8 = U(r0); }
	// 18: v_fma_mix_f32 v10, 1.0, v4, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v6 >> 16u)))); v10 = U(r0); }
	// 19: v_fma_mix_f32 v4, 1.0, v5, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v6 >> 16u)))); v4 = U(r0); }
	// 20: v_fma_mix_f32 v5, 1.0, v5, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v6))); v5 = U(r0); }
	// 21: v_fma_mix_f32 v12, 1.0, v7, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v9 >> 16u)))); v12 = U(r0); }
	// 22: v_fma_mix_f32 v14, v0, v8, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32(v6)); v14 = U(r0); }
	// 23: v_fma_mix_f32 v8, v0, v10, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v6 >> 16u))); v8 = U(r0); }
	if (ex) v6 = imov(3, 0, 0); // 24: v_interp_mov_f32_e32 v6, p10, attr3.x
	if (ex) v10 = imov(1, 3, 2); // 25: v_interp_mov_f32_e32 v10, p0, attr1.w
	// 26: v_fma_mix_f32 v11, 1.0, v7, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v9))); v11 = U(r0); }
	// 27: v_mad_f32 v7, v1, v5, v14
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v14); v7 = U(r1); }
	// 28: v_mac_f32_e32 v8, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	if (ex) v14 = imov(1, 3, 0); // 29: v_interp_mov_f32_e32 v14, p10, attr1.w
	// 30: v_fma_mix_f32 v15, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v15 = U(r0); }
	// 31: v_fma_mix_f32 v16, 1.0, v6, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	m106 = ex && (F(s12) <= F(0x3f800000u)); // 33: v_cmp_le_f32_sdwa vcc, s12, 1.0 src0_sel:DWORD src1_sel:DWORD
	// 34: image_sample v[4:6], v[7:8], s[4:11], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 35: v_fma_mix_f32 v17, 1.0, v14, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v10))); v17 = U(r0); }
	// 36: v_fma_mix_f32 v19, 1.0, v14, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v10 >> 16u)))); v19 = U(r0); }
	// 37: v_fma_mix_f32 v22, v0, v15, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v9)); v22 = U(r0); }
	if (ex) v15 = imov(1, 3, 1); // 38: v_interp_mov_f32_e32 v15, p20, attr1.w
	// 39: v_fma_mix_f32 v9, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v9 = U(r0); }
	if (ex) v16 = imov(3, 1, 1); // 40: v_interp_mov_f32_e32 v16, p20, attr3.y
	// 41: v_fma_mix_f32 v23, v0, v19, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v10 >> 16u))); v23 = U(r0); }
	// 42: v_mac_f32_e32 v22, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 43: v_fma_mix_f32 v18, 1.0, v15, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v10 >> 16u)))); v18 = U(r0); }
	// 44: v_fma_mix_f32 v11, 1.0, v15, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v10))); v11 = U(r0); }
	// 45: v_fma_mix_f32 v10, v0, v17, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v10)); v10 = U(r0); }
	if (ex) v17 = imov(3, 1, 0); // 46: v_interp_mov_f32_e32 v17, p10, attr3.y
	// 47: v_mac_f32_e32 v9, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 48: v_fma_mix_f32 v15, 1.0, v16, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v13))); v15 = U(r0); }
	// 49: v_fma_mix_f32 v16, 1.0, v16, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v13 >> 16u)))); v16 = U(r0); }
	// 50: v_mac_f32_e32 v23, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 51: v_fma_mix_f32 v18, 1.0, v17, -v13 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v13 >> 16u)))); v18 = U(r0); }
	// 52: v_fma_mix_f32 v17, 1.0, v17, -v13 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v13))); v17 = U(r0); }
	// 53: v_mul_f32_e32 v20, v22, v9
	if (ex) { float r0 = esc_fmul(F(v22), F(v9)); v20 = U(r0); }
	// 54: v_mac_f32_e32 v10, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 55: v_add_f32_sdwa v14, -1.0, s12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s12)); v14 = U(r0); }
	// 56: v_fma_mix_f32 v11, v0, v18, v13 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v13 >> 16u))); v11 = U(r0); }
	// 57: v_fma_mix_f32 v13, v0, v17, v13 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v13)); v13 = U(r0); }
	if (ex) v18 = imov(2, 1, 2); // 58: v_interp_mov_f32_e32 v18, p0, attr2.y
	// 60: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 61: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 62: v_mac_f32_e32 v11, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 63: v_mac_f32_e32 v13, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 64: v_cvt_f32_i32_e32 v18, v18
	if (ex) { v18 = U(float(int(v18))); }
	// 65: v_mul_f32_e32 v12, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v12 = U(r0); }
	m2 = ex; // 66: s_mov_b64 s[2:3], exec
	// 67: v_mul_f32_e32 v19, v23, v11
	if (ex) { float r0 = esc_fmul(F(v23), F(v11)); v19 = U(r0); }
	// 68: v_mac_f32_e64 v20, -v10, v11
	if (ex) { precise float r0 = (-F(v10)) * F(v11); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 69: v_mul_f32_e32 v17, v10, v13
	if (ex) { float r0 = esc_fmul(F(v10), F(v13)); v17 = U(r0); }
	// 70: v_mac_f32_e32 v12, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 71: v_mac_f32_e64 v19, -v22, v13
	if (ex) { precise float r0 = (-F(v22)) * F(v13); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 72: v_mac_f32_e64 v17, -v23, v9
	if (ex) { precise float r0 = (-F(v23)) * F(v9); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 73: v_sqrt_f32_e32 v16, v12
	if (ex) { v16 = U(sqrt(flush(F(v12)))); }
	// 74: v_mul_f32_e32 v15, v18, v19
	if (ex) { float r0 = esc_fmul(F(v18), F(v19)); v15 = U(r0); }
	// 75: v_mul_f32_e32 v17, v18, v17
	if (ex) { float r0 = esc_fmul(F(v18), F(v17)); v17 = U(r0); }
	// 76: v_max_f32_e32 v21, 0x3a83126f, v16
	if (ex) { v21 = U(fmax_e(F(0x3a83126fu), F(v16))); }
	// 77: v_mul_f32_e32 v16, v18, v20
	if (ex) { float r0 = esc_fmul(F(v18), F(v20)); v16 = U(r0); }
	// 78: v_rcp_f32_e32 v20, v21
	if (ex) { v20 = U((1.0 / flush(F(v21)))); }
	// 79: v_add_f32_e32 v19, -1.0, v20
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v20)); v19 = U(r0); }
	// 80: v_mad_f32 v14, v14, v19, 1.0
	if (ex) { precise float r0 = F(v14) * F(v19); precise float r1 = r0 + F(0x3f800000u); v14 = U(r1); }
	// 81: v_cndmask_b32_sdwa v19, v14, s12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v19 = (m106 ? s12 : v14); }
	// 82: v_mul_f32_e32 v14, v19, v4
	if (ex) { float r0 = esc_fmul(F(v19), F(v4)); v14 = U(r0); }
	// 83: v_mul_f32_e32 v4, v19, v5
	if (ex) { float r0 = esc_fmul(F(v19), F(v5)); v4 = U(r0); }
	// 84: v_mul_f32_e32 v5, v9, v14
	if (ex) { float r0 = esc_fmul(F(v9), F(v14)); v5 = U(r0); }
	// 85: v_mul_f32_e32 v9, v14, v14
	if (ex) { float r0 = esc_fmul(F(v14), F(v14)); v9 = U(r0); }
	// 86: v_mul_f32_e32 v12, v13, v14
	if (ex) { float r0 = esc_fmul(F(v13), F(v14)); v12 = U(r0); }
	// 87: v_mul_f32_e32 v11, v11, v14
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); v11 = U(r0); }
	// 88: v_mad_f32 v13, v15, v4, v5
	if (ex) { precise float r0 = F(v15) * F(v4); precise float r1 = r0 + F(v5); v13 = U(r1); }
	// 89: v_mac_f32_e32 v9, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 90: v_mac_f32_e32 v12, v4, v16
	if (ex) { precise float r0 = F(v4) * F(v16); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 91: v_mac_f32_e32 v11, v4, v17
	if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 92: v_sub_f32_e32 v4, 1.0, v9
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v9)); v4 = U(r0); }
	// 93: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 94: v_sqrt_f32_e32 v14, v4
	if (ex) { v14 = U(sqrt(flush(F(v4)))); }
	// 95: v_mac_f32_e32 v13, v10, v14
	if (ex) { precise float r0 = F(v10) * F(v14); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 96: v_mad_f32 v4, v14, v23, v12
	if (ex) { precise float r0 = F(v14) * F(v23); precise float r1 = r0 + F(v12); v4 = U(r1); }
	// 97: v_mac_f32_e32 v11, v22, v14
	if (ex) { precise float r0 = F(v22) * F(v14); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 98: v_mul_f32_e32 v12, v13, v13
	if (ex) { float r0 = esc_fmul(F(v13), F(v13)); v12 = U(r0); }
	// 99: v_mac_f32_e32 v12, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 100: v_mac_f32_e32 v12, v11, v11
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 101: v_rsq_f32_e32 v15, v12
	if (ex) { v15 = U(inversesqrt(flush(F(v12)))); }
	// 102: v_mul_f32_e32 v13, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v13 = U(r0); }
	// 103: v_mul_f32_e32 v14, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v14 = U(r0); }
	// 104: v_mul_f32_e32 v12, v15, v4
	if (ex) { float r0 = esc_fmul(F(v15), F(v4)); v12 = U(r0); }
	// 105: v_mad_f32 v4, |v15|, |v4|, |v13|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v4)); precise float r1 = r0 + abs(F(v13)); v4 = U(r1); }
	// 106: v_mac_f32_e64 v4, |v11|, |v15|
	if (ex) { precise float r0 = abs(F(v11)) * abs(F(v15)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 107: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 108: v_mul_f32_e32 v14, v4, v14
	if (ex) { float r0 = esc_fmul(F(v4), F(v14)); v14 = U(r0); }
	// 109: v_mul_f32_e32 v13, v4, v13
	if (ex) { float r0 = esc_fmul(F(v4), F(v13)); v13 = U(r0); }
	// 110: v_mul_f32_e32 v5, v4, v12
	if (ex) { float r0 = esc_fmul(F(v4), F(v12)); v5 = U(r0); }
	// 111: v_mov_b32_e32 v4, v13
	if (ex) { v4 = v13; }
	ex = ex && !(F(v14) >= F(0x00000000u)); // 112: v_cmpx_nge_f32_sdwa v14, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v13)); // 114: v_cmp_le_f32_e32 vcc, 0, v13
	// 115: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 116: v_add_f32_sdwa v12, -1.0, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v13))); v12 = U(r0); }
	// 117: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 118: v_cmp_le_f32_e32 vcc, 0, v5
	// 119: v_cndmask_b32_sdwa v5, v12, -v12, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v12))) : v12); }
	ex = m2; // 120: s_mov_b64 exec, s[2:3]
	// 121: v_add_f32_sdwa v12, |v10|, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v10)), abs(F(v23))); v12 = U(r0); }
	// 122: v_add_f32_sdwa v12, v12, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v12), abs(F(v22))); v12 = U(r0); }
	// 123: v_rcp_f32_e32 v13, v12
	if (ex) { v13 = U((1.0 / flush(F(v12)))); }
	// 124: v_mul_f32_e32 v12, v13, v22
	if (ex) { float r0 = esc_fmul(F(v13), F(v22)); v12 = U(r0); }
	// 125: v_mul_f32_e32 v11, v13, v10
	if (ex) { float r0 = esc_fmul(F(v13), F(v10)); v11 = U(r0); }
	// 126: v_mul_f32_e32 v9, v13, v23
	if (ex) { float r0 = esc_fmul(F(v13), F(v23)); v9 = U(r0); }
	// 127: v_mov_b32_e32 v10, v11
	if (ex) { v10 = v11; }
	ex = ex && !(F(v12) >= F(0x00000000u)); // 128: v_cmpx_nge_f32_sdwa v12, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v11)); // 130: v_cmp_le_f32_e32 vcc, 0, v11
	// 131: v_add_f32_sdwa v10, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v10 = U(r0); }
	// 132: v_add_f32_sdwa v11, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v11 = U(r0); }
	// 133: v_cndmask_b32_sdwa v10, v10, -v10, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v10))) : v10); }
	m106 = ex && (F(0x00000000u) <= F(v9)); // 134: v_cmp_le_f32_e32 vcc, 0, v9
	// 135: v_cndmask_b32_sdwa v9, v11, -v11, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v11))) : v11); }
	ex = m2; // 136: s_mov_b64 exec, s[2:3]
	if (ex) v14 = imov(3, 2, 0); // 138: v_interp_mov_f32_e32 v14, p10, attr3.z
	// 139: v_fma_f32 v12, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	if (ex) v15 = imov(3, 2, 2); // 140: v_interp_mov_f32_e32 v15, p0, attr3.z
	// 141: v_fma_f32 v10, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 142: v_fma_f32 v5, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 143: v_fma_f32 v9, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	if (ex) v4 = imov(2, 0, 2); // 144: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 147: v_mad_f32 v10, 0x457ff000, v10, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 148: v_mad_f32 v13, 0x437f0000, v5, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 149: v_mad_f32 v5, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 150: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 152: v_cvt_u32_f32_e32 v9, v10
	if (ex) { v9 = cvt_u32(F(v10)); }
	// 154: v_cvt_u32_f32_e32 v10, v5
	if (ex) { v10 = cvt_u32(F(v5)); }
	if (ex) v16 = iattr(0, 1); // 155: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 157: v_and_b32_e32 v5, 0xfff, v9
	if (ex) { v5 = (0x00000fffu & v9); }
	// 158: s_load_dword vcc_hi, s[16:17], 0x300
	s107 = ubo(1);
	// 159: s_load_dwordx2 s[66:67], s[60:61], 0x20
	s66 = ubo(2);
	s67 = ubo(3);
	// 160: s_load_dwordx2 s[64:65], s[16:17], 0x2a8
	s64 = ubo(4);
	s65 = ubo(5);
	// 161: s_load_dwordx4 s[48:51], s[60:61], 0x10
	s48 = ubo(6);
	s49 = ubo(7);
	s50 = ubo(8);
	// 162: v_mov_b32_e32 v19, 0.5
	if (ex) { v19 = 0x3f000000u; }
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 165: s_bfm_b32 vcc_lo, 4, 20
	// 166: v_lshlrev_b32_e32 v11, 12, v5
	if (ex) { v11 = (v5 << (0x0000000cu & 31u)); }
	// 167: v_mad_f32 v5, 0x437f0000, v12, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v12); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 168: v_fma_mix_f32 v12, 1.0, v14, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v15))); v12 = U(r0); }
	if (ex) v14 = imov(3, 2, 1); // 169: v_interp_mov_f32_e32 v14, p20, attr3.z
	// 170: v_and_or_b32 v11, 0xfff, v10, v11
	if (ex) { v11 = ((0x00000fffu & v10) | v11); }
	// 171: v_cvt_u32_f32_e32 v5, v5
	if (ex) { v5 = cvt_u32(F(v5)); }
	// 172: v_fma_mix_f32 v17, v0, v12, v15 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v15)); v17 = U(r0); }
	// 173: v_cvt_u32_f32_sdwa v14, v13 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v14 = (v14 & 0xff00ffffu) | ((cvt_u32(F(v13)) & 0xffu) << 16u); }
	// 174: v_fma_mix_f32 v15, 1.0, v14, -v15 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v15))); v15 = U(r0); }
	// 175: v_max_f32_sdwa v13, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v13 = U(cl); }
	// 176: v_lshlrev_b32_sdwa v6, 8, v14 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v6 = (((v14 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 177: v_interp_p1_f32_e32 v14, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 178: v_mac_f32_e64 v17, v15, v1 clamp
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v17); float cl = clamp(r1, 0.0, 1.0); v17 = U(cl); }
	// 179: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 180: v_mul_f32_e32 v13, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v13 = U(r0); }
	if (ex) v14 = iattr(0, 2); // 181: v_interp_p2_f32_e32 v14, v1, attr0.z
	// 182: v_mad_f32 v10, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	if (ex) v0 = iattr(0, 0); // 183: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 184: v_rcp_f32_e32 v1, v14
	if (ex) { v1 = U((1.0 / flush(F(v14)))); }
	// 186: buffer_load_dword v14, v4, s[44:47], 0 idxen offset:28
	if (ex) v14 = ubo(17);
	// 187: buffer_load_dword v15, v4, s[44:47], 0 idxen offset:12
	if (ex) v15 = ubo(13);
	// 188: buffer_load_dword v12, v4, s[44:47], 0 idxen offset:44
	if (ex) v12 = ubo(21);
	// 189: v_cvt_u32_f32_e32 v17, v10
	if (ex) { v17 = cvt_u32(F(v10)); }
	// 190: v_and_or_b32 v10, 0xff, v5, v6
	if (ex) { v10 = ((0x000000ffu & v5) | v6); }
	// 191: v_mul_f32_e32 v4, v1, v16
	if (ex) { float r0 = esc_fmul(F(v1), F(v16)); v4 = U(r0); }
	// 192: v_mul_f32_e32 v1, v1, v0
	if (ex) { float r0 = esc_fmul(F(v1), F(v0)); v1 = U(r0); }
	// 193: v_lshl_or_b32 v5, v17, 4, 0x8001
	if (ex) { v5 = ((v17 << (0x00000004u & 31u)) | 0x00008001u); }
	// 194: v_mad_f32 v16, -0.5, v4, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 195: v_mad_f32 v18, 0.5, v1, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 196: image_sample v[0:1], v[7:8], s[32:39], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); } }
	// 197: v_and_or_b32 v17, 0xff0080f1, v5, vcc_lo
	if (ex) { v17 = ((0xff0080f1u & v5) | s106); }
	// 198: image_sample v[4:6], v[7:8], s[0:7], s[40:43] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 199: s_load_dword vcc_lo, s[60:61], 0x28
	s106 = ubo(9);
	// 200: v_mad_f32 v18, s64, v2, -v18
	if (ex) { precise float r0 = F(s64) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 201: image_sample v2, v[7:8], s[8:15], s[40:43] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v2 = U(r[0]); } }
	// 202: v_mul_f32_sdwa v8, vcc_hi, s66 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(s66)); v8 = U(r0); }
	// 203: v_mad_f32 v16, v3, s65, -v16
	if (ex) { precise float r0 = F(v3) * F(s65); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 204: v_cvt_pk_u8_f32 v3, v13, 3, v17
	if (ex) { v3 = cvt_pk_u8(F(v13), 0x00000003u, v17); }
	// 205: v_fract_f32_e32 v8, v8
	if (ex) { v8 = U(fract(F(v8))); }
	// 206: v_cvt_pkrtz_f16_f32_e32 v7, v18, v16
	if (ex) { v7 = pkrtz(F(v18), F(v16)); }
	// 208: v_add_f32_e32 v13, v15, v14
	if (ex) { float r0 = esc_fadd(F(v15), F(v14)); v13 = U(r0); }
	// 210: v_add_f32_e32 v12, v13, v12
	if (ex) { float r0 = esc_fadd(F(v13), F(v12)); v12 = U(r0); }
	// 211: v_fract_f32_e32 v12, v12
	if (ex) { v12 = U(fract(F(v12))); }
	// 213: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 215: v_mul_f32_e32 v6, s50, v6
	if (ex) { float r0 = esc_fmul(F(s50), F(v6)); v6 = U(r0); }
	// 216: v_mul_f32_e32 v13, s49, v5
	if (ex) { float r0 = esc_fmul(F(s49), F(v5)); v13 = U(r0); }
	// 217: v_add_f32_e32 v18, v8, v12
	if (ex) { float r0 = esc_fadd(F(v8), F(v12)); v18 = U(r0); }
	// 218: v_max_f32_sdwa v12, 0, v0 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v0)), 0.0, 1.0); v12 = U(cl); }
	// 220: v_mul_f32_e32 v0, s67, v2
	if (ex) { float r0 = esc_fmul(F(s67), F(v2)); v0 = U(r0); }
	// 221: v_log_f32_sdwa v6, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v6 = U(log2(flush(abs(F(v6))))); }
	// 222: v_log_f32_sdwa v8, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v13))))); }
	// 223: v_cvt_pk_u8_f32 v2, v1, 3, 0
	if (ex) { v2 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 224: image_sample v1, v[18:19], s[76:83], s[52:55] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v18), F(v19))); if (ex) { v1 = U(r[0]); } }
	// 225: v_mul_f32_e32 v4, s48, v4
	if (ex) { float r0 = esc_fmul(F(s48), F(v4)); v4 = U(r0); }
	// 226: v_mul_f32_e32 v13, 0x3ee8ba2e, v6
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v6)); v13 = U(r0); }
	// 227: v_mul_f32_e32 v6, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v6 = U(r0); }
	// 228: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 229: v_exp_f32_e32 v12, v13
	if (ex) { v12 = U(exp2(flush(F(v13)))); }
	// 230: v_exp_f32_e32 v5, v8
	if (ex) { v5 = U(exp2(flush(F(v8)))); }
	// 231: v_log_f32_sdwa v8, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v4))))); }
	// 232: v_cvt_pk_u8_f32 v4, v6, 3, v11
	if (ex) { v4 = cvt_pk_u8(F(v6), 0x00000003u, v11); }
	// 233: v_mul_f32_e32 v6, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v6 = U(r0); }
	// 234: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 235: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 236: v_cvt_pk_u8_f32 v2, v6, 2, v2
	if (ex) { v2 = cvt_pk_u8(F(v6), 0x00000002u, v2); }
	// 237: v_exp_f32_e32 v6, v8
	if (ex) { v6 = U(exp2(flush(F(v8)))); }
	// 238: v_cvt_pk_u8_f32 v2, v5, 1, v2
	if (ex) { v2 = cvt_pk_u8(F(v5), 0x00000001u, v2); }
	// 240: v_mul_f32_e32 v0, v0, v1
	if (ex) { float r0 = esc_fmul(F(v0), F(v1)); v0 = U(r0); }
	// 241: v_mul_f32_e32 v5, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v5 = U(r0); }
	// 242: v_cvt_pk_u8_f32 v5, v5, 0, v2
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000000u, v2); }
	// 243: image_sample v[0:2], [v0, v19], s[68:75], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v0), F(v19))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 245: v_mul_f32_e32 v0, vcc_lo, v0
	if (ex) { float r0 = esc_fmul(F(s106), F(v0)); v0 = U(r0); }
	// 246: v_mul_f32_e32 v1, vcc_lo, v1
	if (ex) { float r0 = esc_fmul(F(s106), F(v1)); v1 = U(r0); }
	// 247: v_mul_f32_e32 v2, vcc_lo, v2
	if (ex) { float r0 = esc_fmul(F(s106), F(v2)); v2 = U(r0); }
	// 248: v_mul_f32_e32 v0, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v0 = U(r0); }
	// 249: v_mul_f32_e32 v1, 0x3a83126f, v1
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v1)); v1 = U(r0); }
	// 250: v_mul_f32_e32 v2, 0x3a83126f, v2
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v2)); v2 = U(r0); }
	// 251: v_cvt_pkrtz_f16_f32_e32 v0, v0, v1
	if (ex) { v0 = pkrtz(F(v0), F(v1)); }
	// 252: v_cvt_pkrtz_f16_f32_e64 v1, v2, 0
	if (ex) { v1 = pkrtz(F(v2), F(0x00000000u)); }
	ex = m62; // 253: s_mov_b64 exec, s[62:63]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 254: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 255: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 256: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v10, 0u, 0u, 0u); // 257: exp mrt3 v10, off, off, off
	if (ex) mrt4 = uvec4(v7, 0u, 0u, 0u); // 258: exp mrt4 v7, v7, off, off compr
	if (ex) mrt5 = uvec4(v0, v1, 0u, 0u); // 259: exp mrt5 v0, v0, v1, v1 done compr
}
