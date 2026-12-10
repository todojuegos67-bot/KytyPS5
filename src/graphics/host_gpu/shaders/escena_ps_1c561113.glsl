// GENERADO por tools/rn/escena/gen.py desde 1c56111301df75c3 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	m20 = ex; // 6: s_mov_b64 s[20:21], exec
	ex = esc_exec_vivo(); // 7: s_wqm_b64 exec, exec
	if (ex) v9 = imov(4, 0, 2); // 10: v_interp_mov_f32_e32 v9, p0, attr4.x
	if (ex) v18 = imov(4, 0, 0); // 11: v_interp_mov_f32_e32 v18, p10, attr4.x
	if (ex) v12 = imov(4, 1, 2); // 12: v_interp_mov_f32_e32 v12, p0, attr4.y
	if (ex) v5 = imov(4, 1, 0); // 13: v_interp_mov_f32_e32 v5, p10, attr4.y
	if (ex) v19 = imov(2, 2, 2); // 14: v_interp_mov_f32_e32 v19, p0, attr2.z
	if (ex) v6 = imov(2, 2, 0); // 15: v_interp_mov_f32_e32 v6, p10, attr2.z
	// 16: v_fma_mix_f32 v17, 1.0, v18, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v9 >> 16u)))); v17 = U(r0); }
	if (ex) v11 = imov(2, 3, 0); // 17: v_interp_mov_f32_e32 v11, p10, attr2.w
	if (ex) v13 = imov(4, 1, 1); // 18: v_interp_mov_f32_e32 v13, p20, attr4.y
	// 19: v_fma_mix_f32 v16, 1.0, v5, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v12 >> 16u)))); v16 = U(r0); }
	if (ex) v20 = imov(2, 2, 1); // 20: v_interp_mov_f32_e32 v20, p20, attr2.z
	// 21: v_fma_mix_f32 v21, 1.0, v6, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v19 >> 16u)))); v21 = U(r0); }
	if (ex) v8 = imov(2, 3, 1); // 22: v_interp_mov_f32_e32 v8, p20, attr2.w
	if (ex) v10 = imov(4, 0, 1); // 23: v_interp_mov_f32_e32 v10, p20, attr4.x
	// 24: v_fma_mix_f32 v7, 1.0, v13, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v12))); v7 = U(r0); }
	// 25: v_fma_mix_f32 v22, v0, v17, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v9 >> 16u))); v22 = U(r0); }
	if (ex) v17 = imov(2, 3, 2); // 26: v_interp_mov_f32_e32 v17, p0, attr2.w
	// 28: v_fma_mix_f32 v14, 1.0, v10, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v9 >> 16u)))); v14 = U(r0); }
	// 29: v_fma_mix_f32 v25, v0, v16, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v12 >> 16u))); v25 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 30: v_cmp_ne_u32_e32 vcc, 0, v4
	// 31: v_fma_mix_f32 v16, 1.0, v11, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v17))); v16 = U(r0); }
	// 32: v_fma_mix_f32 v23, 1.0, v8, -v17 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v17))); v23 = U(r0); }
	// 33: v_mac_f32_e32 v22, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 34: v_fma_mix_f32 v15, 1.0, v5, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v12))); v15 = U(r0); }
	if (ex) v5 = imov(2, 1, 2); // 35: v_interp_mov_f32_e32 v5, p0, attr2.y
	// 36: v_fma_mix_f32 v24, v0, v16, v17 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v17)); v24 = U(r0); }
	// 37: s_load_dword s2, s[18:19], 0x2d8
	s2 = ubo(0);
	// 38: v_fma_mix_f32 v8, 1.0, v8, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v17 >> 16u)))); v8 = U(r0); }
	// 39: v_fma_mix_f32 v15, v0, v15, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v12)); v15 = U(r0); }
	// 40: v_fma_mix_f32 v12, 1.0, v13, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v12 >> 16u)))); v12 = U(r0); }
	// 41: v_fma_mix_f32 v13, 1.0, v6, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v19))); v13 = U(r0); }
	// 42: v_fma_mix_f32 v6, v0, v21, v19 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v19 >> 16u))); v6 = U(r0); }
	// 43: v_cndmask_b32_sdwa v14, -v22, v22, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? v22 : U((-F(v22)))); }
	if (ex) v22 = imov(2, 1, 0); // 44: v_interp_mov_f32_e32 v22, p10, attr2.y
	// 45: v_mac_f32_e32 v25, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 46: v_fma_mix_f32 v12, 1.0, v20, -v19 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v19 >> 16u)))); v12 = U(r0); }
	// 47: v_fma_mix_f32 v26, v0, v13, v19 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v13), f16tof32(v19)); v26 = U(r0); }
	// 48: v_mad_f32 v13, v1, v23, v24
	if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v24); v13 = U(r1); }
	// 49: v_fma_mix_f32 v24, 1.0, v22, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v5))); v24 = U(r0); }
	// 50: v_fma_mix_f32 v19, 1.0, v20, -v19 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v19))); v19 = U(r0); }
	// 51: v_mad_f32 v12, v1, v12, v6
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v6); v12 = U(r1); }
	// 52: v_fma_mix_f32 v20, 1.0, v18, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v9))); v20 = U(r0); }
	// 53: v_mac_f32_e32 v15, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	if (ex) v7 = imov(2, 1, 1); // 54: v_interp_mov_f32_e32 v7, p20, attr2.y
	// 55: v_fma_mix_f32 v24, v0, v24, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v5)); v24 = U(r0); }
	// 56: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 57: v_fma_mix_f32 v20, v0, v20, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v9)); v20 = U(r0); }
	// 58: v_fma_mix_f32 v9, 1.0, v10, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v9))); v9 = U(r0); }
	// 59: v_fma_mix_f32 v23, 1.0, v7, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v5))); v23 = U(r0); }
	// 60: v_cndmask_b32_sdwa v15, -v15, v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? v15 : U((-F(v15)))); }
	// 61: v_cndmask_b32_sdwa v16, -v25, v25, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? v25 : U((-F(v25)))); }
	// 62: v_fma_mix_f32 v25, 1.0, v22, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v5 >> 16u)))); v25 = U(r0); }
	// 63: v_fma_mix_f32 v22, 1.0, v7, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v5 >> 16u)))); v22 = U(r0); }
	// 64: v_mac_f32_e32 v24, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 65: s_load_dwordx2 vcc, s[18:19], 0x2d0
	s106 = ubo(1);
	s107 = ubo(2);
	// 66: v_fma_mix_f32 v23, 1.0, v11, -v17 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v17 >> 16u)))); v23 = U(r0); }
	// 67: v_fma_mix_f32 v25, v0, v25, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32((v5 >> 16u))); v25 = U(r0); }
	// 69: image_sample v[5:7], v[12:13], s[4:11], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v5 = U(r[0]); v6 = U(r[1]); v7 = U(r[2]); } }
	// 70: v_add_f32_e32 v19, vcc_lo, v24
	if (ex) { float r0 = esc_fadd(F(s106), F(v24)); v19 = U(r0); }
	// 71: v_mad_f32 v9, v1, v9, v20
	if (ex) { precise float r0 = F(v1) * F(v9); precise float r1 = r0 + F(v20); v9 = U(r1); }
	// 72: v_fma_mix_f32 v10, v0, v23, v17 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v17 >> 16u))); v10 = U(r0); }
	// 73: v_mac_f32_e32 v25, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 74: v_add_f32_e32 v22, s2, v26
	if (ex) { float r0 = esc_fadd(F(s2), F(v26)); v22 = U(r0); }
	// 75: v_sub_f32_e32 v18, vcc_lo, v19
	if (ex) { float r0 = esc_fsub(F(s106), F(v19)); v18 = U(r0); }
	// 76: s_load_dword vcc_lo, s[16:17], 0x58
	s106 = ubo(3);
	// 77: v_mad_f32 v8, v1, v8, v10
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 78: v_add_f32_e32 v21, vcc_hi, v25
	if (ex) { float r0 = esc_fadd(F(s107), F(v25)); v21 = U(r0); }
	// 80: v_rcp_f32_e32 v20, vcc_lo
	if (ex) { v20 = U((1.0 / flush(F(s106)))); }
	// 81: v_sub_f32_e32 v11, s2, v22
	if (ex) { float r0 = esc_fsub(F(s2), F(v22)); v11 = U(r0); }
	// 82: v_mov_b32_e32 v25, 1.0
	if (ex) { v25 = 0x3f800000u; }
	// 83: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	// 84: v_sub_f32_e32 v19, vcc_hi, v21
	if (ex) { float r0 = esc_fsub(F(s107), F(v21)); v19 = U(r0); }
	// 85: v_mul_f32_e32 v21, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v21 = U(r0); }
	// 86: s_load_dword vcc_hi, s[16:17], 0x68
	s107 = ubo(4);
	// 87: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 89: v_mul_f32_e32 v17, vcc_hi, v20
	if (ex) { float r0 = esc_fmul(F(s107), F(v20)); v17 = U(r0); }
	s26 = 0x3f4ccccdu; // 90: s_mov_b32 s26, 0x3f4ccccd
	// 91: v_mac_f32_e32 v21, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v21); v21 = U(r1); }
	m106 = ex && (F(0x3d4ccccdu) < F(v17)); // 92: v_cmp_lt_f32_e32 vcc, 0x3d4ccccd, v17
	// 93: v_mad_f32 v10, v11, v11, v21
	if (ex) { precise float r0 = F(v11) * F(v11); precise float r1 = r0 + F(v21); v10 = U(r1); }
	bool c93 = subgroupAny(m106); // 94: s_cbranch_vccz 53 (por carril: de la ola, como el emulador)
	if (c93) {
		// 95: v_rsq_f32_e32 v20, v10
		if (ex) { v20 = U(inversesqrt(flush(F(v10)))); }
		// 96: s_load_dwordx8 s[4:11], s[16:17], 0x30
		s4 = ubo(5);
		s5 = ubo(6);
		s6 = ubo(7);
		s8 = ubo(8);
		s9 = ubo(9);
		s10 = ubo(10);
		s26 = 0x3f800000u; // 97: s_mov_b32 s26, 1.0
		// 98: v_mul_f32_e32 v18, v20, v18
		if (ex) { float r0 = esc_fmul(F(v20), F(v18)); v18 = U(r0); }
		// 99: v_mul_f32_e32 v19, v20, v19
		if (ex) { float r0 = esc_fmul(F(v20), F(v19)); v19 = U(r0); }
		// 100: v_mul_f32_e32 v11, v20, v11
		if (ex) { float r0 = esc_fmul(F(v20), F(v11)); v11 = U(r0); }
		// 101: v_mul_f32_e32 v18, v14, v18
		if (ex) { float r0 = esc_fmul(F(v14), F(v18)); v18 = U(r0); }
		// 102: v_mad_f32 v22, v15, v19, v18
		if (ex) { precise float r0 = F(v15) * F(v19); precise float r1 = r0 + F(v18); v22 = U(r1); }
		// 103: v_mac_f32_e64 v22, v11, v16 clamp
		if (ex) { precise float r0 = F(v11) * F(v16); precise float r1 = r0 + F(v22); float cl = clamp(r1, 0.0, 1.0); v22 = U(cl); }
		// 104: v_sub_f32_e32 v19, 1.0, v22
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v22)); v19 = U(r0); }
		// 105: v_fma_f32 v11, 0x3ecccccd, -v22, 0x3ecccccd
		if (ex) { float r0 = fma(F(0x3ecccccdu), (-F(v22)), F(0x3ecccccdu)); v11 = U(r0); }
		// 107: v_add_f32_e32 v20, s8, v22
		if (ex) { float r0 = esc_fadd(F(s8), F(v22)); v20 = U(r0); }
		// 108: v_add_f32_e32 v21, s9, v22
		if (ex) { float r0 = esc_fadd(F(s9), F(v22)); v21 = U(r0); }
		// 109: v_add_f32_e32 v25, s10, v22
		if (ex) { float r0 = esc_fadd(F(s10), F(v22)); v25 = U(r0); }
		// 110: v_log_f32_e32 v23, v19
		if (ex) { v23 = U(log2(flush(F(v19)))); }
		// 111: v_mul_f32_e32 v19, v19, v19
		if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v19 = U(r0); }
		// 112: v_mac_f32_e64 v20, -s8, v22 clamp
		if (ex) { precise float r0 = (-F(s8)) * F(v22); precise float r1 = r0 + F(v20); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
		// 113: v_mac_f32_e64 v21, -s9, v22 clamp
		if (ex) { precise float r0 = (-F(s9)) * F(v22); precise float r1 = r0 + F(v21); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
		// 114: v_mac_f32_e64 v25, -s10, v22 clamp
		if (ex) { precise float r0 = (-F(s10)) * F(v22); precise float r1 = r0 + F(v25); float cl = clamp(r1, 0.0, 1.0); v25 = U(cl); }
		// 115: v_fmac_f32_e32 v23, 4.0, v23
		if (ex) { precise float r0 = F(0x40800000u) * F(v23); precise float r1 = r0 + F(v23); v23 = U(r1); }
		// 116: v_log_f32_e32 v22, v19
		if (ex) { v22 = U(log2(flush(F(v19)))); }
		// 117: v_mul_f32_e32 v18, s4, v20
		if (ex) { float r0 = esc_fmul(F(s4), F(v20)); v18 = U(r0); }
		// 118: v_mul_f32_e32 v19, s5, v21
		if (ex) { float r0 = esc_fmul(F(s5), F(v21)); v19 = U(r0); }
		// 119: v_mul_f32_e32 v20, s6, v25
		if (ex) { float r0 = esc_fmul(F(s6), F(v25)); v20 = U(r0); }
		// 120: v_exp_f32_e32 v23, v23
		if (ex) { v23 = U(exp2(flush(F(v23)))); }
		// 121: v_fmac_f32_e32 v22, 4.0, v22
		if (ex) { precise float r0 = F(0x40800000u) * F(v22); precise float r1 = r0 + F(v22); v22 = U(r1); }
		// 122: v_sub_f32_e32 v11, v11, v23
		if (ex) { float r0 = esc_fsub(F(v11), F(v23)); v11 = U(r0); }
		// 123: v_exp_f32_sdwa v22, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
		if (ex) { float cl = clamp(exp2(flush(F(v22))), 0.0, 1.0); v22 = U(cl); }
		// 124: v_mac_f32_e32 v23, 0.5, v11
		if (ex) { precise float r0 = F(0x3f000000u) * F(v11); precise float r1 = r0 + F(v23); v23 = U(r1); }
		// 125: v_mul_f32_e32 v11, 0x3dcccccd, v22
		if (ex) { float r0 = esc_fmul(F(0x3dcccccdu), F(v22)); v11 = U(r0); }
		// 126: v_mad_f32 v18, v18, v23, v11
		if (ex) { precise float r0 = F(v18) * F(v23); precise float r1 = r0 + F(v11); v18 = U(r1); }
		// 127: v_mad_f32 v19, v19, v23, v11
		if (ex) { precise float r0 = F(v19) * F(v23); precise float r1 = r0 + F(v11); v19 = U(r1); }
		// 128: v_mac_f32_e32 v11, v23, v20
		if (ex) { precise float r0 = F(v23) * F(v20); precise float r1 = r0 + F(v11); v11 = U(r1); }
		// 130: v_add_f32_sdwa v25, v18, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v18), F(v5)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
		// 131: v_add_f32_sdwa v26, v19, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v19), F(v6)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
		// 132: v_add_f32_sdwa v24, v11, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd(F(v11), F(v7)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	}
	// 133: v_sqrt_f32_e32 v18, v10
	if (ex) { v18 = U(sqrt(flush(F(v10)))); }
	// 134: s_load_dwordx2 s[2:3], s[16:17], 0x80
	s2 = ubo(11);
	s3 = ubo(12);
	// 135: s_load_dword vcc_lo, s[16:17], 0x90
	s106 = ubo(13);
	// 136: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 138: v_sub_f32_sdwa v10, s2, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s2), F(s3)); v10 = U(r0); }
	// 139: v_subrev_f32_e32 v18, s3, v18
	if (ex) { float r0 = esc_fsub(F(v18), F(s3)); v18 = U(r0); }
	// 140: v_rcp_f32_e32 v11, vcc_lo
	if (ex) { v11 = U((1.0 / flush(F(s106)))); }
	// 141: s_load_dword vcc_lo, s[16:17], 0xa4
	s106 = ubo(14);
	// 142: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 143: v_rcp_f32_e32 v10, v10
	if (ex) { v10 = U((1.0 / flush(F(v10)))); }
	// 144: v_mov_b32_e32 v36, 1.0
	if (ex) { v36 = 0x3f800000u; }
	// 146: v_mul_f32_sdwa v11, vcc_lo, v11 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v11)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	m24 = ex; // 147: s_mov_b64 s[24:25], exec
	// 148: v_mul_f32_sdwa v10, v10, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v10), F(v18)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 149: v_mul_f32_e32 v39, v11, v10
	if (ex) { float r0 = esc_fmul(F(v11), F(v10)); v39 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v39)); // 150: v_cmpx_lt_f32_e32 0x3d4ccccd, v39
	// 152: s_load_dwordx2 s[2:3], s[16:17], 0x88
	s2 = ubo(15);
	s3 = ubo(16);
	// 153: s_load_dwordx2 vcc, s[16:17], 0x94
	s106 = ubo(17);
	s107 = ubo(18);
	// 156: v_mad_f32 v10, vcc_lo, v12, s2
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s2); v10 = U(r1); }
	// 157: v_mad_f32 v11, vcc_hi, v13, s3
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s3); v11 = U(r1); }
	// 158: image_sample v[10:11], v[10:11], s[4:11], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 160: v_mad_f32 v37, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v37 = U(r1); }
	// 161: v_mad_f32 v38, 2.0, v11, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v11); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
	// 162: v_mul_f32_e32 v10, v37, v37
	if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v10 = U(r0); }
	// 163: v_mac_f32_e32 v10, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 164: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 165: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 166: v_sqrt_f32_e32 v36, v10
	if (ex) { v36 = U(sqrt(flush(F(v10)))); }
	ex = m24; // 167: s_mov_b64 exec, s[24:25]
	if (ex) v10 = imov(1, 3, 2); // 169: v_interp_mov_f32_e32 v10, p0, attr1.w
	// 173: s_load_dword vcc_lo, s[16:17], 0xdc
	s106 = ubo(19);
	// 174: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 176: image_sample v27, v[8:9], s[0:7], s[12:15] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v8), F(v9))); if (ex) { v27 = U(r[0]); } }
	// 177: buffer_load_dwordx3 v[9:11], v10, s[8:11], 0 idxen offset:112
	if (ex) { g_ms = 0; uint ix = v10; v9 = bdw(40, ix, 112u); v10 = bdw(40, ix, 116u); v11 = bdw(40, ix, 120u); }
	// 178: v_rcp_f32_e32 v18, vcc_lo
	if (ex) { v18 = U((1.0 / flush(F(s106)))); }
	// 179: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 180: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 181: v_mov_b32_e32 v29, 1.0
	if (ex) { v29 = 0x3f800000u; }
	// 182: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 183: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 185: v_mad_f32 v9, 2.0, v9, v27
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(v27); v9 = U(r1); }
	// 186: v_add_f32_e32 v9, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v9 = U(r0); }
	// 187: v_mul_f32_e32 v35, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v35 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v35)); // 188: v_cmpx_lt_f32_e32 0x3d4ccccd, v35
	// 190: s_load_dwordx8 s[0:7], s[16:17], 0xb0
	s0 = ubo(20);
	s1 = ubo(21);
	s2 = ubo(22);
	s4 = ubo(23);
	s5 = ubo(24);
	s6 = ubo(25);
	// 192: v_mov_b32_e32 v21, s4
	if (ex) { v21 = s4; }
	// 193: v_mov_b32_e32 v23, s5
	if (ex) { v23 = s5; }
	// 194: v_mov_b32_e32 v22, s6
	if (ex) { v22 = s6; }
	// 195: v_mov_b32_e32 v29, s0
	if (ex) { v29 = s0; }
	// 196: v_mov_b32_e32 v31, s1
	if (ex) { v31 = s1; }
	// 197: v_mov_b32_e32 v32, s2
	if (ex) { v32 = s2; }
	ex = m24; // 198: s_mov_b64 exec, s[24:25]
	// 199: s_load_dword vcc_lo, s[16:17], 0x12c
	s106 = ubo(26);
	// 200: v_mac_f32_e32 v27, 2.0, v10
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 202: v_rcp_f32_e32 v8, vcc_lo
	if (ex) { v8 = U((1.0 / flush(F(s106)))); }
	// 203: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	// 204: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 205: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 206: v_add_f32_e32 v9, -1.0, v27
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v27)); v9 = U(r0); }
	// 207: v_mov_b32_e32 v27, 1.0
	if (ex) { v27 = 0x3f800000u; }
	// 208: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 209: v_mov_b32_e32 v30, 0
	if (ex) { v30 = 0x00000000u; }
	// 210: v_mul_f32_e32 v34, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v34 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v34)); // 211: v_cmpx_lt_f32_e32 0x3d4ccccd, v34
	// 213: s_load_dwordx8 s[0:7], s[16:17], 0x100
	s0 = ubo(27);
	s1 = ubo(28);
	s2 = ubo(29);
	s4 = ubo(30);
	s5 = ubo(31);
	s6 = ubo(32);
	// 215: v_mov_b32_e32 v20, s4
	if (ex) { v20 = s4; }
	// 216: v_mov_b32_e32 v19, s5
	if (ex) { v19 = s5; }
	// 217: v_mov_b32_e32 v18, s6
	if (ex) { v18 = s6; }
	// 218: v_mov_b32_e32 v27, s0
	if (ex) { v27 = s0; }
	// 219: v_mov_b32_e32 v28, s1
	if (ex) { v28 = s1; }
	// 220: v_mov_b32_e32 v30, s2
	if (ex) { v30 = s2; }
	ex = m24; // 221: s_mov_b64 exec, s[24:25]
	if (ex) v42 = imov(4, 2, 2); // 223: v_interp_mov_f32_e32 v42, p0, attr4.z
	// 225: image_sample v[8:10], v[12:13], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v12), F(v13))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); v10 = U(r[2]); } }
	if (ex) v41 = imov(3, 0, 2); // 226: v_interp_mov_f32_e32 v41, p0, attr3.x
	if (ex) v43 = imov(4, 2, 1); // 227: v_interp_mov_f32_e32 v43, p20, attr4.z
	if (ex) v44 = imov(4, 2, 0); // 228: v_interp_mov_f32_e32 v44, p10, attr4.z
	s106 = 0x3d4ccccdu; // 229: s_mov_b32 vcc_lo, 0x3d4ccccd
	if (ex) v33 = imov(4, 3, 2); // 230: v_interp_mov_f32_e32 v33, p0, attr4.w
	m106 = ex && !(F(v39) <= F(s106)); // 231: v_cmp_nle_f32_sdwa vcc, v39, vcc_lo src0_sel:DWORD src1_sel:DWORD
	if (ex) v47 = imov(4, 3, 0); // 232: v_interp_mov_f32_e32 v47, p10, attr4.w
	// 233: v_cndmask_b32_e32 v39, 0, v39, vcc
	if (ex) { v39 = (m106 ? v39 : 0x00000000u); }
	// 234: v_fma_mix_f32 v45, 1.0, v47, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v47), (-f16tof32(v33))); v45 = U(r0); }
	m106 = ex && (0x00000000u != v4); // 235: v_cmp_ne_u32_e32 vcc, 0, v4
	// 236: v_fma_mix_f32 v4, 1.0, v44, -v42 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v42))); v4 = U(r0); }
	// 237: v_mul_f32_e32 v37, v37, v39
	if (ex) { float r0 = esc_fmul(F(v37), F(v39)); v37 = U(r0); }
	// 238: v_mul_f32_e32 v40, v38, v39
	if (ex) { float r0 = esc_fmul(F(v38), F(v39)); v40 = U(r0); }
	// 239: v_fma_mix_f32 v38, 1.0, v44, -v42 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v42 >> 16u)))); v38 = U(r0); }
	// 240: v_fma_mix_f32 v39, 1.0, v43, -v42 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v43), (-f16tof32(v42))); v39 = U(r0); }
	// 241: v_fma_mix_f32 v43, 1.0, v43, -v42 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v43 >> 16u)), (-f16tof32((v42 >> 16u)))); v43 = U(r0); }
	// 242: v_fma_mix_f32 v45, v0, v45, v33 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v45), f16tof32(v33)); v45 = U(r0); }
	// 243: v_fma_mix_f32 v4, v0, v4, v42 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v4), f16tof32(v42)); v4 = U(r0); }
	// 244: v_fma_mix_f32 v46, v0, v38, v42 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v38), f16tof32((v42 >> 16u))); v46 = U(r0); }
	// 245: v_sub_nc_u32_e32 v42, 0, v41
	if (ex) { v42 = (0x00000000u - v41); }
	// 246: v_mac_f32_e32 v4, v39, v1
	if (ex) { precise float r0 = F(v39) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 247: v_mac_f32_e32 v46, v43, v1
	if (ex) { precise float r0 = F(v43) * F(v1); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 248: v_cndmask_b32_e32 v38, v42, v41, vcc
	if (ex) { v38 = (m106 ? v41 : v42); }
	// 249: v_mul_f32_e32 v39, v14, v46
	if (ex) { float r0 = esc_fmul(F(v14), F(v46)); v39 = U(r0); }
	// 250: v_cvt_f32_i32_e32 v38, v38
	if (ex) { v38 = U(float(int(v38))); }
	// 252: v_mad_f32 v41, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v41 = U(r1); }
	// 253: v_mad_f32 v9, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 254: v_mad_f32 v8, v4, -v15, v39
	if (ex) { precise float r0 = F(v4) * (-F(v15)); precise float r1 = r0 + F(v39); v8 = U(r1); }
	// 255: v_mul_f32_e32 v42, v41, v41
	if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v42 = U(r0); }
	// 256: v_mul_f32_e32 v8, v38, v8
	if (ex) { float r0 = esc_fmul(F(v38), F(v8)); v8 = U(r0); }
	// 257: v_mac_f32_e32 v42, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 258: v_sub_f32_e32 v43, 1.0, v42
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v43 = U(r0); }
	// 259: v_max_f32_e32 v43, 0, v43
	if (ex) { v43 = U(fmax_e(F(0x00000000u), F(v43))); }
	// 260: v_add_f32_e32 v42, v43, v42
	if (ex) { float r0 = esc_fadd(F(v43), F(v42)); v42 = U(r0); }
	// 261: v_sqrt_f32_e32 v44, v43
	if (ex) { v44 = U(sqrt(flush(F(v43)))); }
	// 262: v_rsq_f32_e32 v43, v42
	if (ex) { v43 = U(inversesqrt(flush(F(v42)))); }
	// 263: v_mul_f32_e32 v41, v43, v41
	if (ex) { float r0 = esc_fmul(F(v43), F(v41)); v41 = U(r0); }
	// 264: v_mul_f32_e32 v42, v43, v44
	if (ex) { float r0 = esc_fmul(F(v43), F(v44)); v42 = U(r0); }
	// 265: v_mul_f32_e32 v43, v43, v9
	if (ex) { float r0 = esc_fmul(F(v43), F(v9)); v43 = U(r0); }
	// 266: v_mul_f32_e32 v41, v36, v41
	if (ex) { float r0 = esc_fmul(F(v36), F(v41)); v41 = U(r0); }
	// 267: v_madak_f32 v9, v36, v42, 0x358637bd
	if (ex) { precise float r0 = F(v36) * F(v42); precise float r1 = r0 + F(0x358637bdu); v9 = U(r1); }
	// 268: v_mul_f32_e32 v39, v36, v43
	if (ex) { float r0 = esc_fmul(F(v36), F(v43)); v39 = U(r0); }
	if (ex) v36 = imov(4, 3, 1); // 269: v_interp_mov_f32_e32 v36, p20, attr4.w
	// 270: v_mac_f32_e32 v41, v42, v37
	if (ex) { precise float r0 = F(v42) * F(v37); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 271: v_mac_f32_e32 v39, v42, v40
	if (ex) { precise float r0 = F(v42) * F(v40); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 272: v_fma_mix_f32 v43, 1.0, v36, -v33 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v36), (-f16tof32(v33))); v43 = U(r0); }
	// 273: v_mul_f32_e32 v44, v41, v41
	if (ex) { float r0 = esc_fmul(F(v41), F(v41)); v44 = U(r0); }
	// 274: v_mad_f32 v40, v1, v43, v45
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v45); v40 = U(r1); }
	// 275: v_mac_f32_e32 v44, v39, v39
	if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 276: v_mul_f32_e32 v43, v15, v40
	if (ex) { float r0 = esc_fmul(F(v15), F(v40)); v43 = U(r0); }
	// 277: v_mac_f32_e32 v44, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 278: v_mac_f32_e64 v43, -v16, v46
	if (ex) { precise float r0 = (-F(v16)) * F(v46); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 279: v_rsq_f32_e32 v45, v44
	if (ex) { v45 = U(inversesqrt(flush(F(v44)))); }
	// 280: v_mul_f32_e32 v43, v38, v43
	if (ex) { float r0 = esc_fmul(F(v38), F(v43)); v43 = U(r0); }
	// 281: v_mul_f32_e32 v44, v45, v41
	if (ex) { float r0 = esc_fmul(F(v45), F(v41)); v44 = U(r0); }
	// 282: v_mul_f32_e32 v41, v45, v39
	if (ex) { float r0 = esc_fmul(F(v45), F(v39)); v41 = U(r0); }
	// 283: v_mul_f32_e32 v9, v45, v9
	if (ex) { float r0 = esc_fmul(F(v45), F(v9)); v9 = U(r0); }
	// 284: v_mul_f32_e32 v45, v4, v44
	if (ex) { float r0 = esc_fmul(F(v4), F(v44)); v45 = U(r0); }
	// 285: v_mul_f32_e32 v4, v16, v4
	if (ex) { float r0 = esc_fmul(F(v16), F(v4)); v4 = U(r0); }
	// 286: v_mul_f32_e32 v39, v40, v44
	if (ex) { float r0 = esc_fmul(F(v40), F(v44)); v39 = U(r0); }
	// 287: v_mul_f32_e32 v44, v46, v44
	if (ex) { float r0 = esc_fmul(F(v46), F(v44)); v44 = U(r0); }
	// 288: v_mac_f32_e32 v45, v41, v43
	if (ex) { precise float r0 = F(v41) * F(v43); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 289: v_mac_f32_e64 v4, -v14, v40
	if (ex) { precise float r0 = (-F(v14)) * F(v40); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 290: v_mac_f32_e32 v39, v41, v8
	if (ex) { precise float r0 = F(v41) * F(v8); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 291: v_mac_f32_e32 v45, v9, v14
	if (ex) { precise float r0 = F(v9) * F(v14); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 292: v_mul_f32_e32 v40, v38, v4
	if (ex) { float r0 = esc_fmul(F(v38), F(v4)); v40 = U(r0); }
	// 293: v_mul_f32_e32 v38, v45, v45
	if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v38 = U(r0); }
	// 294: v_mac_f32_e32 v44, v41, v40
	if (ex) { precise float r0 = F(v41) * F(v40); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 295: v_mac_f32_e32 v44, v9, v15
	if (ex) { precise float r0 = F(v9) * F(v15); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 296: v_mad_f32 v9, v16, v9, v39
	if (ex) { precise float r0 = F(v16) * F(v9); precise float r1 = r0 + F(v39); v9 = U(r1); }
	// 297: v_mac_f32_e32 v38, v44, v44
	if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 298: v_mac_f32_e32 v38, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 299: v_rsq_f32_e32 v39, v38
	if (ex) { v39 = U(inversesqrt(flush(F(v38)))); }
	// 300: v_mul_f32_e32 v38, v39, v45
	if (ex) { float r0 = esc_fmul(F(v39), F(v45)); v38 = U(r0); }
	// 301: v_mul_f32_e32 v4, v39, v44
	if (ex) { float r0 = esc_fmul(F(v39), F(v44)); v4 = U(r0); }
	// 302: v_mad_f32 v8, |v39|, |v44|, |v38|
	if (ex) { precise float r0 = abs(F(v39)) * abs(F(v44)); precise float r1 = r0 + abs(F(v38)); v8 = U(r1); }
	// 303: v_mac_f32_e64 v8, |v9|, |v39|
	if (ex) { precise float r0 = abs(F(v9)) * abs(F(v39)); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 304: v_mul_f32_e32 v9, v39, v9
	if (ex) { float r0 = esc_fmul(F(v39), F(v9)); v9 = U(r0); }
	// 305: v_rcp_f32_e32 v39, v8
	if (ex) { v39 = U((1.0 / flush(F(v8)))); }
	// 306: v_mul_f32_e32 v8, v39, v9
	if (ex) { float r0 = esc_fmul(F(v39), F(v9)); v8 = U(r0); }
	// 307: v_mul_f32_e32 v9, v39, v38
	if (ex) { float r0 = esc_fmul(F(v39), F(v38)); v9 = U(r0); }
	// 308: v_mul_f32_e32 v39, v39, v4
	if (ex) { float r0 = esc_fmul(F(v39), F(v4)); v39 = U(r0); }
	// 309: v_mov_b32_e32 v38, v9
	if (ex) { v38 = v9; }
	ex = ex && !(F(v8) >= F(0x00000000u)); // 310: v_cmpx_nge_f32_sdwa v8, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 312: v_cmp_le_f32_e32 vcc, 0, v9
	// 313: v_add_f32_sdwa v4, -1.0, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v39))); v4 = U(r0); }
	// 314: v_add_f32_sdwa v8, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v8 = U(r0); }
	// 315: v_cndmask_b32_sdwa v38, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v38 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v39)); // 316: v_cmp_le_f32_e32 vcc, 0, v39
	// 317: v_cndmask_b32_sdwa v39, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v39 = (m106 ? U((-F(v8))) : v8); }
	ex = m24; // 318: s_mov_b64 exec, s[24:25]
	// 319: v_add_f32_sdwa v4, |v14|, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v14)), abs(F(v15))); v4 = U(r0); }
	// 320: v_add_f32_sdwa v4, v4, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v4), abs(F(v16))); v4 = U(r0); }
	// 321: v_rcp_f32_e32 v9, v4
	if (ex) { v9 = U((1.0 / flush(F(v4)))); }
	// 322: v_mul_f32_e32 v4, v16, v9
	if (ex) { float r0 = esc_fmul(F(v16), F(v9)); v4 = U(r0); }
	// 323: v_mul_f32_e32 v8, v9, v14
	if (ex) { float r0 = esc_fmul(F(v9), F(v14)); v8 = U(r0); }
	// 324: v_mul_f32_e32 v15, v15, v9
	if (ex) { float r0 = esc_fmul(F(v15), F(v9)); v15 = U(r0); }
	// 325: v_mov_b32_e32 v14, v8
	if (ex) { v14 = v8; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 326: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 328: v_cmp_le_f32_e32 vcc, 0, v8
	// 329: v_add_f32_sdwa v4, -1.0, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v15))); v4 = U(r0); }
	// 330: v_add_f32_sdwa v8, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v8 = U(r0); }
	// 331: v_cndmask_b32_sdwa v14, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v14 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v15)); // 332: v_cmp_le_f32_e32 vcc, 0, v15
	// 333: v_cndmask_b32_sdwa v15, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v8))) : v8); }
	ex = m24; // 334: s_mov_b64 exec, s[24:25]
	s12 = 0x3d4ccccdu; // 337: s_mov_b32 s12, 0x3d4ccccd
	// 339: image_sample v[8:9], v[12:13], s[0:7], s[8:11] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v12), F(v13))); if (ex) { v8 = U(r[0]); v9 = U(r[1]); } }
	m14 = ex && !(F(v17) <= F(s12)); // 340: v_cmp_nle_f32_sdwa s[14:15], v17, s12 src0_sel:DWORD src1_sel:DWORD
	// 341: v_max_f32_sdwa v4, 0, v17 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v17)), 0.0, 1.0); v4 = U(cl); }
	// 342: v_sub_f32_e32 v13, v24, v7
	if (ex) { float r0 = esc_fsub(F(v24), F(v7)); v13 = U(r0); }
	m106 = ex && !(F(v35) <= F(s12)); // 343: v_cmp_nle_f32_sdwa vcc, v35, s12 src0_sel:DWORD src1_sel:DWORD
	// 344: v_max_f32_sdwa v12, 0, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v35)), 0.0, 1.0); v12 = U(cl); }
	// 345: v_sub_f32_e32 v17, v26, v6
	if (ex) { float r0 = esc_fsub(F(v26), F(v6)); v17 = U(r0); }
	// 346: v_cndmask_b32_e64 v4, 0, v4, s[14:15]
	if (ex) { v4 = (m14 ? v4 : 0x00000000u); }
	// 347: v_sub_f32_e32 v24, v25, v5
	if (ex) { float r0 = esc_fsub(F(v25), F(v5)); v24 = U(r0); }
	m22 = ex && !(F(v34) <= F(s12)); // 348: v_cmp_nle_f32_sdwa s[22:23], v34, s12 src0_sel:DWORD src1_sel:DWORD
	// 349: v_cndmask_b32_e32 v12, 0, v12, vcc
	if (ex) { v12 = (m106 ? v12 : 0x00000000u); }
	// 350: v_max_f32_sdwa v16, 0, v34 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v34)), 0.0, 1.0); v16 = U(cl); }
	// 351: v_mac_f32_e32 v7, v13, v4
	if (ex) { precise float r0 = F(v13) * F(v4); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 352: v_mad_f32 v34, v4, v17, v6
	if (ex) { precise float r0 = F(v4) * F(v17); precise float r1 = r0 + F(v6); v34 = U(r1); }
	// 353: v_mad_f32 v13, v4, v24, v5
	if (ex) { precise float r0 = F(v4) * F(v24); precise float r1 = r0 + F(v5); v13 = U(r1); }
	// 354: v_fma_mix_f32 v17, 1.0, v47, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v47 >> 16u)), (-f16tof32((v33 >> 16u)))); v17 = U(r0); }
	// 355: v_cndmask_b32_e64 v5, 0, v16, s[22:23]
	if (ex) { v5 = (m22 ? v16 : 0x00000000u); }
	// 356: v_sub_f32_e32 v24, v32, v7
	if (ex) { float r0 = esc_fsub(F(v32), F(v7)); v24 = U(r0); }
	// 357: v_sub_f32_e32 v26, v31, v34
	if (ex) { float r0 = esc_fsub(F(v31), F(v34)); v26 = U(r0); }
	// 358: v_sub_f32_e32 v25, v29, v13
	if (ex) { float r0 = esc_fsub(F(v29), F(v13)); v25 = U(r0); }
	// 359: s_load_dword vcc_lo, s[16:17], 0x20
	s106 = ubo(33);
	// 360: v_fma_mix_f32 v16, v0, v17, v33 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v33 >> 16u))); v16 = U(r0); }
	// 361: v_mad_f32 v24, v12, v24, v7
	if (ex) { precise float r0 = F(v12) * F(v24); precise float r1 = r0 + F(v7); v24 = U(r1); }
	// 362: v_mac_f32_e32 v34, v26, v12
	if (ex) { precise float r0 = F(v26) * F(v12); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 363: v_fma_mix_f32 v29, 1.0, v36, -v33 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v36 >> 16u)), (-f16tof32((v33 >> 16u)))); v29 = U(r0); }
	// 365: v_log_f32_sdwa v26, |vcc_lo| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v26 = U(log2(flush(abs(F(s106))))); }
	// 366: v_mac_f32_e32 v13, v25, v12
	if (ex) { precise float r0 = F(v25) * F(v12); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 367: v_sub_f32_e32 v25, v30, v24
	if (ex) { float r0 = esc_fsub(F(v30), F(v24)); v25 = U(r0); }
	// 368: v_sub_f32_e32 v28, v28, v34
	if (ex) { float r0 = esc_fsub(F(v28), F(v34)); v28 = U(r0); }
	// 369: s_load_dword vcc_lo, s[16:17], 0x158
	s106 = ubo(34);
	// 370: v_interp_p1_f32_e32 v7, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 372: v_rcp_f32_e32 v6, vcc_lo
	if (ex) { v6 = U((1.0 / flush(F(s106)))); }
	// 373: v_mac_f32_e32 v24, v25, v5
	if (ex) { precise float r0 = F(v25) * F(v5); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 374: v_mul_f32_e32 v25, 0x3ee8ba2e, v26
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v26)); v25 = U(r0); }
	// 375: v_fma_f32 v26, 0.5, v39, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v39), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 376: v_sub_f32_e32 v27, v27, v13
	if (ex) { float r0 = esc_fsub(F(v27), F(v13)); v27 = U(r0); }
	// 377: v_mac_f32_e64 v16, v29, v1 clamp
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v16); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
	// 378: v_mac_f32_e32 v34, v28, v5
	if (ex) { precise float r0 = F(v28) * F(v5); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 379: v_log_f32_sdwa v28, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v28 = U(log2(flush(abs(F(v24))))); }
	// 380: v_mul_f32_e32 v29, v11, v6
	if (ex) { float r0 = esc_fmul(F(v11), F(v6)); v29 = U(r0); }
	if (ex) v7 = iattr(0, 2); // 381: v_interp_p2_f32_e32 v7, v1, attr0.z
	// 382: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 383: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 384: v_mad_f32 v24, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 385: v_exp_f32_sdwa v25, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v25))), 0.0, 1.0); v25 = U(cl); }
	// 386: v_mad_f32 v26, 0x457ff000, v26, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 387: v_mul_f32_e32 v16, 0x3ee8ba2e, v28
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v28)); v16 = U(r0); }
	// 388: v_log_f32_sdwa v11, |v34| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v11 = U(log2(flush(abs(F(v34))))); }
	// 389: v_mac_f32_e32 v13, v27, v5
	if (ex) { precise float r0 = F(v27) * F(v5); precise float r1 = r0 + F(v13); v13 = U(r1); }
	m106 = ex && !(F(v29) <= F(s12)); // 390: v_cmp_nle_f32_sdwa vcc, v29, s12 src0_sel:DWORD src1_sel:DWORD
	// 391: v_max_f32_sdwa v17, 0, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v29)), 0.0, 1.0); v17 = U(cl); }
	// 392: v_mul_f32_e32 v29, v21, v12
	if (ex) { float r0 = esc_fmul(F(v21), F(v12)); v29 = U(r0); }
	// 393: v_mul_f32_e32 v23, v23, v12
	if (ex) { float r0 = esc_fmul(F(v23), F(v12)); v23 = U(r0); }
	// 394: v_mul_f32_e32 v27, v22, v12
	if (ex) { float r0 = esc_fmul(F(v22), F(v12)); v27 = U(r0); }
	// 395: v_rcp_f32_e32 v22, v7
	if (ex) { v22 = U((1.0 / flush(F(v7)))); }
	if (ex) v6 = iattr(0, 1); // 396: v_interp_p2_f32_e32 v6, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 397: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 398: v_fma_f32 v28, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v28 = U(cl); }
	// 399: v_cvt_u32_f32_e32 v15, v24
	if (ex) { v15 = cvt_u32(F(v24)); }
	// 400: v_mad_f32 v24, 0x41700000, v25, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 401: v_cvt_u32_f32_e32 v25, v26
	if (ex) { v25 = cvt_u32(F(v26)); }
	// 402: v_fma_f32 v26, 0.5, v38, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v38), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 403: v_exp_f32_e32 v7, v16
	if (ex) { v7 = U(exp2(flush(F(v16)))); }
	// 405: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 406: v_mul_f32_e32 v11, 0x3ee8ba2e, v11
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v11)); v11 = U(r0); }
	// 407: v_log_f32_sdwa v12, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v13))))); }
	// 408: v_cndmask_b32_e32 v1, 0, v17, vcc
	if (ex) { v1 = (m106 ? v17 : 0x00000000u); }
	// 409: v_mul_f32_e32 v6, v22, v6
	if (ex) { float r0 = esc_fmul(F(v22), F(v6)); v6 = U(r0); }
	// 410: v_lshl_or_b32 v21, v15, 4, 0x8001
	if (ex) { v21 = ((v15 << (0x00000004u & 31u)) | 0x00008001u); }
	// 411: v_mad_f32 v15, 0x457ff000, v26, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 412: v_exp_f32_e32 v13, v11
	if (ex) { v13 = U(exp2(flush(F(v11)))); }
	// 413: v_mul_f32_e32 v11, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v11 = U(r0); }
	// 414: v_mac_f32_e32 v29, v5, v20
	if (ex) { precise float r0 = F(v5) * F(v20); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 415: v_fma_f32 v20, 0.5, v14, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v14), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 416: v_and_b32_e32 v14, 0xfff, v25
	if (ex) { v14 = (0x00000fffu & v25); }
	// 417: v_mac_f32_e32 v23, v5, v19
	if (ex) { precise float r0 = F(v5) * F(v19); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 418: v_mad_f32 v19, 0x437f0000, v28, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v28); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 419: v_mac_f32_e32 v27, v5, v18
	if (ex) { precise float r0 = F(v5) * F(v18); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 420: v_mul_f32_e32 v18, v22, v0
	if (ex) { float r0 = esc_fmul(F(v22), F(v0)); v18 = U(r0); }
	// 421: v_cvt_u32_f32_e32 v22, v24
	if (ex) { v22 = cvt_u32(F(v24)); }
	// 422: v_sub_f32_e32 v0, s26, v8
	if (ex) { float r0 = esc_fsub(F(s26), F(v8)); v0 = U(r0); }
	// 423: v_mul_f32_e32 v5, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v5 = U(r0); }
	// 424: v_cvt_pk_u8_f32 v7, v9, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v9), 0x00000003u, 0x00000000u); }
	// 425: v_mad_f32 v24, -0.5, v6, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 426: v_mad_f32 v16, 0.5, v18, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 427: v_cvt_u32_f32_sdwa v17, v19 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v17 = (v17 & 0xff00ffffu) | ((cvt_u32(F(v19)) & 0xffu) << 16u); }
	// 428: v_mad_f32 v18, 0x437f0000, v20, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 429: v_and_b32_e32 v19, 0xff0080f1, v21
	if (ex) { v19 = (0xff0080f1u & v21); }
	// 430: v_lshlrev_b32_e32 v20, 16, v22
	if (ex) { v20 = (v22 << (0x00000010u & 31u)); }
	// 431: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 432: v_lshlrev_b32_e32 v14, 12, v14
	if (ex) { v14 = (v14 << (0x0000000cu & 31u)); }
	// 433: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 434: v_mad_f32 v0, v4, v0, v8 clamp
	if (ex) { precise float r0 = F(v4) * F(v0); precise float r1 = r0 + F(v8); float cl = clamp(r1, 0.0, 1.0); v0 = U(cl); }
	// 435: v_cvt_pk_u8_f32 v4, v5, 2, v7
	if (ex) { v4 = cvt_pk_u8(F(v5), 0x00000002u, v7); }
	// 436: v_mul_f32_e32 v25, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v25 = U(r0); }
	// 437: v_exp_f32_e32 v21, v11
	if (ex) { v21 = U(exp2(flush(F(v11)))); }
	// 438: v_mac_f32_e64 v29, v1, -v29
	if (ex) { precise float r0 = F(v1) * (-F(v29)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 439: v_mac_f32_e64 v23, v1, -v23
	if (ex) { precise float r0 = F(v1) * (-F(v23)); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 440: v_mac_f32_e64 v27, v1, -v27
	if (ex) { precise float r0 = F(v1) * (-F(v27)); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 441: s_load_dwordx2 vcc, s[18:19], 0x2a8
	s106 = ubo(35);
	s107 = ubo(36);
	// 442: v_lshlrev_b32_sdwa v6, 8, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v6 = (((v17 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 443: v_mul_f32_e32 v22, 0x3a83126f, v29
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v29)); v22 = U(r0); }
	// 444: v_mul_f32_e32 v23, 0x3a83126f, v23
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v23)); v23 = U(r0); }
	// 445: v_mul_f32_e32 v1, 0x3a83126f, v27
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v27)); v1 = U(r0); }
	// 447: v_mad_f32 v24, v3, vcc_hi, -v24
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	// 448: v_mad_f32 v16, vcc_lo, v2, -v16
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v16)); v16 = U(r1); }
	// 449: v_cvt_u32_f32_e32 v11, v18
	if (ex) { v11 = cvt_u32(F(v18)); }
	// 450: v_or3_b32 v12, 0xf00000, v20, v19
	if (ex) { v12 = (0x00f00000u | v20 | v19); }
	// 451: v_mul_f32_e32 v10, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v10 = U(r0); }
	// 452: v_and_or_b32 v13, 0xfff, v15, v14
	if (ex) { v13 = ((0x00000fffu & v15) | v14); }
	// 453: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 454: v_cvt_pk_u8_f32 v4, v25, 1, v4
	if (ex) { v4 = cvt_pk_u8(F(v25), 0x00000001u, v4); }
	// 455: v_mul_f32_e32 v14, 0x437f0000, v21
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v21)); v14 = U(r0); }
	// 456: v_cvt_pkrtz_f16_f32_e32 v15, v22, v23
	if (ex) { v15 = pkrtz(F(v22), F(v23)); }
	// 457: v_cvt_pkrtz_f16_f32_e64 v1, v1, 0
	if (ex) { v1 = pkrtz(F(v1), F(0x00000000u)); }
	// 458: v_cvt_pkrtz_f16_f32_e32 v2, v16, v24
	if (ex) { v2 = pkrtz(F(v16), F(v24)); }
	// 459: v_and_or_b32 v3, 0xff, v11, v6
	if (ex) { v3 = ((0x000000ffu & v11) | v6); }
	// 460: v_cvt_pk_u8_f32 v6, v10, 3, v12
	if (ex) { v6 = cvt_pk_u8(F(v10), 0x00000003u, v12); }
	// 461: v_cvt_pk_u8_f32 v0, v0, 3, v13
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v13); }
	// 462: v_cvt_pk_u8_f32 v4, v14, 0, v4
	if (ex) { v4 = cvt_pk_u8(F(v14), 0x00000000u, v4); }
	ex = m20; // 463: s_mov_b64 exec, s[20:21]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 464: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 465: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 466: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 467: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 468: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v15, v1, 0u, 0u); // 469: exp mrt5 v15, v15, v1, v1 done compr
}
