// GENERADO por tools/rn/escena/gen.py desde 7750b0ace46d81e3 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 5: s_load_dwordx2 s[32:33], s[28:29], 0x60
	s32 = ubo(0);
	s33 = ubo(1);
	// 10: s_load_dwordx2 s[2:3], s[28:29], 0x48
	s2 = ubo(2);
	s3 = ubo(3);
	// 12: s_load_dword vcc_lo, s[28:29], 0x50
	s106 = ubo(4);
	// 13: s_load_dword vcc_hi, s[28:29], 0x68
	s107 = ubo(5);
	m24 = ex; // 14: s_mov_b64 s[24:25], exec
	ex = esc_exec_vivo(); // 15: s_wqm_b64 exec, exec
	if (ex) v14 = imov(1, 3, 2); // 17: v_interp_mov_f32_e32 v14, p0, attr1.w
	if (ex) v4 = imov(1, 3, 0); // 18: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v7 = imov(1, 2, 2); // 19: v_interp_mov_f32_e32 v7, p0, attr1.z
	if (ex) v9 = imov(1, 2, 0); // 20: v_interp_mov_f32_e32 v9, p10, attr1.z
	if (ex) v15 = imov(1, 3, 1); // 21: v_interp_mov_f32_e32 v15, p20, attr1.w
	if (ex) v8 = imov(1, 2, 1); // 22: v_interp_mov_f32_e32 v8, p20, attr1.z
	// 23: v_fma_mix_f32 v6, 1.0, v4, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v14))); v6 = U(r0); }
	// 25: v_rcp_f32_e32 v13, vcc_lo
	if (ex) { v13 = U((1.0 / flush(F(s106)))); }
	// 26: v_fma_mix_f32 v10, 1.0, v9, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v7 >> 16u)))); v10 = U(r0); }
	// 27: v_fma_mix_f32 v11, 1.0, v15, -v14 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v14))); v11 = U(r0); }
	// 28: v_fma_mix_f32 v5, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v5 = U(r0); }
	// 29: v_fma_mix_f32 v16, v0, v6, v14 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v14)); v16 = U(r0); }
	// 30: v_rcp_f32_e32 v6, s3
	if (ex) { v6 = U((1.0 / flush(F(s3)))); }
	// 31: v_fma_mix_f32 v10, v0, v10, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v7 >> 16u))); v10 = U(r0); }
	if (ex) v12 = imov(3, 0, 2); // 32: v_interp_mov_f32_e32 v12, p0, attr3.x
	if (ex) v17 = imov(3, 0, 0); // 33: v_interp_mov_f32_e32 v17, p10, attr3.x
	// 34: v_mad_f32 v11, v1, v11, v16
	if (ex) { precise float r0 = F(v1) * F(v11); precise float r1 = r0 + F(v16); v11 = U(r1); }
	// 35: v_mul_f32_sdwa v21, vcc_hi, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s107), F(v6)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 36: v_mac_f32_e32 v10, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 37: v_fma_mix_f32 v23, 1.0, v4, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v14 >> 16u)))); v23 = U(r0); }
	// 38: v_fma_mix_f32 v19, 1.0, v17, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v12))); v19 = U(r0); }
	// 39: v_mul_f32_e32 v25, s33, v11
	if (ex) { float r0 = esc_fmul(F(s33), F(v11)); v25 = U(r0); }
	if (ex) v16 = imov(3, 0, 1); // 40: v_interp_mov_f32_e32 v16, p20, attr3.x
	// 41: v_mul_f32_e32 v24, s32, v10
	if (ex) { float r0 = esc_fmul(F(s32), F(v10)); v24 = U(r0); }
	// 42: image_sample v[4:6], v[10:11], s[4:11], s[20:23] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 43: v_fma_mix_f32 v18, 1.0, v17, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v12 >> 16u)))); v18 = U(r0); }
	// 44: v_fma_mix_f32 v17, v0, v23, v14 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v14 >> 16u))); v17 = U(r0); }
	// 45: v_fma_mix_f32 v14, 1.0, v15, -v14 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v14 >> 16u)))); v14 = U(r0); }
	// 46: image_sample v22, v[24:25], s[12:19], s[20:23] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v24), F(v25))); if (ex) { v22 = U(r[0]); } }
	// 47: v_fma_mix_f32 v19, v0, v19, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v12)); v19 = U(r0); }
	// 48: v_fma_mix_f32 v20, 1.0, v16, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v12))); v20 = U(r0); }
	// 49: v_fma_mix_f32 v18, v0, v18, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32((v12 >> 16u))); v18 = U(r0); }
	// 50: v_fma_mix_f32 v23, 1.0, v16, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v12 >> 16u)))); v23 = U(r0); }
	// 51: v_mad_f32 v15, v1, v14, v17
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v17); v15 = U(r1); }
	// 52: v_mov_b32_e32 v12, 0x3f4ccccd
	if (ex) { v12 = 0x3f4ccccdu; }
	// 53: v_mad_f32 v16, v1, v20, v19
	if (ex) { precise float r0 = F(v1) * F(v20); precise float r1 = r0 + F(v19); v16 = U(r1); }
	// 54: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 55: v_mad_f32 v17, v1, v23, v18
	if (ex) { precise float r0 = F(v1) * F(v23); precise float r1 = r0 + F(v18); v17 = U(r1); }
	// 56: v_mov_b32_e32 v33, 1.0
	if (ex) { v33 = 0x3f800000u; }
	// 57: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 58: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	m34 = ex; // 59: s_mov_b64 s[34:35], exec
	// 61: v_subrev_f32_e32 v22, s2, v22
	if (ex) { float r0 = esc_fsub(F(v22), F(s2)); v22 = U(r0); }
	// 62: v_mul_f32_sdwa v13, v13, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v13), F(v22)); float cl = clamp(r0, 0.0, 1.0); v13 = U(cl); }
	// 63: v_mul_f32_e32 v13, v21, v13
	if (ex) { float r0 = esc_fmul(F(v21), F(v13)); v13 = U(r0); }
	ex = ex && (F(0x3d4ccccdu) < F(v13)); // 64: v_cmpx_lt_f32_e32 0x3d4ccccd, v13
	if (ex) v12 = imov(1, 1, 2); // 66: v_interp_mov_f32_e32 v12, p0, attr1.y
	if (ex) v20 = imov(1, 1, 0); // 67: v_interp_mov_f32_e32 v20, p10, attr1.y
	if (ex) v14 = imov(1, 1, 1); // 68: v_interp_mov_f32_e32 v14, p20, attr1.y
	// 69: v_fma_mix_f32 v18, 1.0, v9, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v7))); v18 = U(r0); }
	// 70: s_load_dwordx2 s[10:11], s[26:27], 0x2d0
	s10 = ubo(6);
	s11 = ubo(7);
	// 71: v_fma_mix_f32 v9, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v9 = U(r0); }
	// 72: v_fma_mix_f32 v19, 1.0, v20, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v20), (-f16tof32(v12))); v19 = U(r0); }
	// 73: v_fma_mix_f32 v8, 1.0, v14, -v12 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v12))); v8 = U(r0); }
	// 74: v_fma_mix_f32 v20, 1.0, v20, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v20 >> 16u)), (-f16tof32((v12 >> 16u)))); v20 = U(r0); }
	// 75: v_fma_mix_f32 v14, 1.0, v14, -v12 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v12 >> 16u)))); v14 = U(r0); }
	// 76: v_fma_mix_f32 v7, v0, v18, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v7)); v7 = U(r0); }
	// 77: v_fma_mix_f32 v18, v0, v19, v12 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v12)); v18 = U(r0); }
	// 78: s_load_dword vcc_lo, s[26:27], 0x2d8
	s106 = ubo(8);
	// 79: v_fma_mix_f32 v12, v0, v20, v12 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v12 >> 16u))); v12 = U(r0); }
	// 80: s_load_dwordx8 s[0:7], s[28:29], 0x20
	s0 = ubo(9);
	s1 = ubo(10);
	s2 = ubo(11);
	s4 = ubo(12);
	s5 = ubo(13);
	s6 = ubo(14);
	// 81: v_mac_f32_e32 v7, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 82: v_mac_f32_e32 v18, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	s8 = 0xbecccccdu; // 83: s_mov_b32 s8, 0xbecccccd
	// 84: v_mac_f32_e32 v12, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 85: s_load_dword vcc_hi, s[28:29], 0x54
	s107 = ubo(15);
	// 87: v_add_f32_e32 v7, vcc_lo, v7
	if (ex) { float r0 = esc_fadd(F(s106), F(v7)); v7 = U(r0); }
	// 88: v_add_f32_e32 v8, s10, v18
	if (ex) { float r0 = esc_fadd(F(s10), F(v18)); v8 = U(r0); }
	// 89: v_mov_b32_e32 v14, 0x3f59999a
	if (ex) { v14 = 0x3f59999au; }
	// 90: v_add_f32_e32 v9, s11, v12
	if (ex) { float r0 = esc_fadd(F(s11), F(v12)); v9 = U(r0); }
	// 91: v_mov_b32_e32 v12, vcc_hi
	if (ex) { v12 = s107; }
	// 92: v_sub_f32_e32 v7, vcc_lo, v7
	if (ex) { float r0 = esc_fsub(F(s106), F(v7)); v7 = U(r0); }
	// 93: v_sub_f32_e32 v8, s10, v8
	if (ex) { float r0 = esc_fsub(F(s10), F(v8)); v8 = U(r0); }
	// 94: v_sub_f32_e32 v9, s11, v9
	if (ex) { float r0 = esc_fsub(F(s11), F(v9)); v9 = U(r0); }
	// 95: v_mul_f32_e32 v18, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v18 = U(r0); }
	// 96: v_mac_f32_e32 v18, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 97: v_mac_f32_e32 v18, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 98: v_rsq_f32_e32 v18, v18
	if (ex) { v18 = U(inversesqrt(flush(F(v18)))); }
	// 99: v_mul_f32_e32 v8, v18, v8
	if (ex) { float r0 = esc_fmul(F(v18), F(v8)); v8 = U(r0); }
	// 100: v_mul_f32_e32 v9, v18, v9
	if (ex) { float r0 = esc_fmul(F(v18), F(v9)); v9 = U(r0); }
	// 101: v_mul_f32_e32 v7, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v7 = U(r0); }
	// 102: v_mul_f32_e32 v8, v15, v8
	if (ex) { float r0 = esc_fmul(F(v15), F(v8)); v8 = U(r0); }
	// 103: v_mad_f32 v20, v16, v9, v8
	if (ex) { precise float r0 = F(v16) * F(v9); precise float r1 = r0 + F(v8); v20 = U(r1); }
	// 104: v_mac_f32_e64 v20, v7, v17 clamp
	if (ex) { precise float r0 = F(v7) * F(v17); precise float r1 = r0 + F(v20); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 105: v_mad_f32 v8, -0.5, v20, 1.0
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f800000u); v8 = U(r1); }
	// 106: v_add_f32_e32 v18, s4, v20
	if (ex) { float r0 = esc_fadd(F(s4), F(v20)); v18 = U(r0); }
	// 107: v_add_f32_e32 v19, s5, v20
	if (ex) { float r0 = esc_fadd(F(s5), F(v20)); v19 = U(r0); }
	// 108: v_add_f32_e32 v21, s6, v20
	if (ex) { float r0 = esc_fadd(F(s6), F(v20)); v21 = U(r0); }
	// 109: v_madak_f32 v7, s8, v20, 0x3ecccccd
	if (ex) { precise float r0 = F(s8) * F(v20); precise float r1 = r0 + F(0x3ecccccdu); v7 = U(r1); }
	// 110: v_mul_f32_e32 v9, 0x3f1eb852, v8
	if (ex) { float r0 = esc_fmul(F(0x3f1eb852u), F(v8)); v9 = U(r0); }
	// 111: v_mac_f32_e64 v18, -s4, v20 clamp
	if (ex) { precise float r0 = (-F(s4)) * F(v20); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 112: v_mac_f32_e64 v19, -s5, v20 clamp
	if (ex) { precise float r0 = (-F(s5)) * F(v20); precise float r1 = r0 + F(v19); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
	// 113: v_mac_f32_e64 v21, -s6, v20 clamp
	if (ex) { precise float r0 = (-F(s6)) * F(v20); precise float r1 = r0 + F(v21); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
	// 114: v_mad_f32 v8, v9, v8, -1.0
	if (ex) { precise float r0 = F(v9) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 115: v_mul_f32_e32 v9, s0, v18
	if (ex) { float r0 = esc_fmul(F(s0), F(v18)); v9 = U(r0); }
	// 116: v_mul_f32_e32 v18, s1, v19
	if (ex) { float r0 = esc_fmul(F(s1), F(v19)); v18 = U(r0); }
	// 117: v_mul_f32_e32 v19, s2, v21
	if (ex) { float r0 = esc_fmul(F(s2), F(v21)); v19 = U(r0); }
	// 118: v_mad_f32 v8, vcc_hi, v8, 1.0 clamp
	if (ex) { precise float r0 = F(s107) * F(v8); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v8 = U(cl); }
	// 119: v_mul_f32_e32 v33, v9, v7
	if (ex) { float r0 = esc_fmul(F(v9), F(v7)); v33 = U(r0); }
	// 120: v_mul_f32_e32 v18, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v18 = U(r0); }
	// 121: v_mul_f32_e32 v19, v19, v7
	if (ex) { float r0 = esc_fmul(F(v19), F(v7)); v19 = U(r0); }
	// 122: v_mac_f32_e64 v33, v8, v4 clamp
	if (ex) { precise float r0 = F(v8) * F(v4); precise float r1 = r0 + F(v33); float cl = clamp(r1, 0.0, 1.0); v33 = U(cl); }
	// 123: v_mac_f32_e64 v18, v8, v5 clamp
	if (ex) { precise float r0 = F(v8) * F(v5); precise float r1 = r0 + F(v18); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 124: v_mac_f32_e64 v19, v8, v6 clamp
	if (ex) { precise float r0 = F(v8) * F(v6); precise float r1 = r0 + F(v19); float cl = clamp(r1, 0.0, 1.0); v19 = U(cl); }
	ex = m34; // 125: s_mov_b64 exec, s[34:35]
	// 128: image_sample v[7:9], v[10:11], s[0:7], s[20:23] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v23 = imov(3, 1, 2); // 129: v_interp_mov_f32_e32 v23, p0, attr3.y
	if (ex) v24 = imov(3, 1, 0); // 130: v_interp_mov_f32_e32 v24, p10, attr3.y
	if (ex) v21 = imov(3, 2, 2); // 131: v_interp_mov_f32_e32 v21, p0, attr3.z
	// 132: s_load_dword s8, s[28:29], 0x10
	s8 = ubo(16);
	// 134: v_add_f32_sdwa v28, -1.0, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s8)); v28 = U(r0); }
	m106 = ex && (F(s8) <= F(0x3f800000u)); // 135: v_cmp_le_f32_sdwa vcc, s8, 1.0 src0_sel:DWORD src1_sel:DWORD
	// 136: v_fma_mix_f32 v27, 1.0, v24, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v24 >> 16u)), (-f16tof32((v23 >> 16u)))); v27 = U(r0); }
	if (ex) v22 = imov(3, 1, 1); // 137: v_interp_mov_f32_e32 v22, p20, attr3.y
	// 138: v_fma_mix_f32 v26, 1.0, v24, -v23 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v24), (-f16tof32(v23))); v26 = U(r0); }
	// 139: v_fma_mix_f32 v34, v0, v27, v23 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v23 >> 16u))); v34 = U(r0); }
	if (ex) v27 = imov(2, 0, 2); // 140: v_interp_mov_f32_e32 v27, p0, attr2.x
	// 141: v_fma_mix_f32 v24, 1.0, v22, -v23 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v23 >> 16u)))); v24 = U(r0); }
	// 142: v_fma_mix_f32 v35, v0, v26, v23 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v23)); v35 = U(r0); }
	// 143: v_fma_mix_f32 v25, 1.0, v22, -v23 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v23))); v25 = U(r0); }
	if (ex) v23 = imov(3, 2, 1); // 144: v_interp_mov_f32_e32 v23, p20, attr3.z
	// 145: v_cvt_f32_i32_e32 v31, v27
	if (ex) { v31 = U(float(int(v27))); }
	if (ex) v22 = imov(3, 2, 0); // 146: v_interp_mov_f32_e32 v22, p10, attr3.z
	// 147: v_mac_f32_e32 v34, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 148: v_mac_f32_e32 v35, v25, v1
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 149: v_fma_mix_f32 v29, 1.0, v23, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v21))); v29 = U(r0); }
	// 150: v_fma_mix_f32 v26, 1.0, v22, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v21))); v26 = U(r0); }
	// 151: v_mul_f32_e32 v24, v15, v34
	if (ex) { float r0 = esc_fmul(F(v15), F(v34)); v24 = U(r0); }
	// 152: v_mul_f32_e32 v25, v17, v35
	if (ex) { float r0 = esc_fmul(F(v17), F(v35)); v25 = U(r0); }
	// 153: v_fma_mix_f32 v26, v0, v26, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v21)); v26 = U(r0); }
	// 154: v_mac_f32_e64 v24, -v16, v35
	if (ex) { precise float r0 = (-F(v16)) * F(v35); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 155: v_mac_f32_e32 v26, v29, v1
	if (ex) { precise float r0 = F(v29) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 157: v_mad_f32 v29, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 158: v_mad_f32 v30, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v30 = U(r1); }
	// 159: v_mul_f32_e32 v27, v31, v24
	if (ex) { float r0 = esc_fmul(F(v31), F(v24)); v27 = U(r0); }
	// 160: v_mul_f32_e32 v32, v16, v26
	if (ex) { float r0 = esc_fmul(F(v16), F(v26)); v32 = U(r0); }
	// 161: v_mac_f32_e64 v25, -v15, v26
	if (ex) { precise float r0 = (-F(v15)) * F(v26); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 162: v_mac_f32_e64 v32, -v17, v34
	if (ex) { precise float r0 = (-F(v17)) * F(v34); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 163: v_mul_f32_e32 v24, v31, v25
	if (ex) { float r0 = esc_fmul(F(v31), F(v25)); v24 = U(r0); }
	// 164: v_mul_f32_e32 v20, v31, v32
	if (ex) { float r0 = esc_fmul(F(v31), F(v32)); v20 = U(r0); }
	// 165: v_mul_f32_e32 v31, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v31 = U(r0); }
	// 166: v_mac_f32_e32 v31, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 167: v_sqrt_f32_e32 v31, v31
	if (ex) { v31 = U(sqrt(flush(F(v31)))); }
	// 168: v_max_f32_e32 v31, 0x3a83126f, v31
	if (ex) { v31 = U(fmax_e(F(0x3a83126fu), F(v31))); }
	// 169: v_rcp_f32_e32 v31, v31
	if (ex) { v31 = U((1.0 / flush(F(v31)))); }
	// 170: v_add_f32_e32 v31, -1.0, v31
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); v31 = U(r0); }
	// 171: v_mad_f32 v28, v28, v31, 1.0
	if (ex) { precise float r0 = F(v28) * F(v31); precise float r1 = r0 + F(0x3f800000u); v28 = U(r1); }
	// 172: v_cndmask_b32_sdwa v31, v28, s8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v31 = (m106 ? s8 : v28); }
	// 173: v_mul_f32_e32 v28, v31, v29
	if (ex) { float r0 = esc_fmul(F(v31), F(v29)); v28 = U(r0); }
	// 174: v_mul_f32_e32 v29, v31, v30
	if (ex) { float r0 = esc_fmul(F(v31), F(v30)); v29 = U(r0); }
	// 175: v_mul_f32_e32 v30, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v30 = U(r0); }
	// 176: v_mac_f32_e32 v30, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 177: v_sub_f32_e32 v31, 1.0, v30
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v30)); v31 = U(r0); }
	// 178: v_max_f32_e32 v31, 0, v31
	if (ex) { v31 = U(fmax_e(F(0x00000000u), F(v31))); }
	// 179: v_add_f32_e32 v30, v31, v30
	if (ex) { float r0 = esc_fadd(F(v31), F(v30)); v30 = U(r0); }
	// 180: v_sqrt_f32_e32 v31, v31
	if (ex) { v31 = U(sqrt(flush(F(v31)))); }
	// 181: v_rsq_f32_e32 v32, v30
	if (ex) { v32 = U(inversesqrt(flush(F(v30)))); }
	// 182: v_mul_f32_e32 v30, v32, v28
	if (ex) { float r0 = esc_fmul(F(v32), F(v28)); v30 = U(r0); }
	// 183: v_mul_f32_e32 v29, v32, v29
	if (ex) { float r0 = esc_fmul(F(v32), F(v29)); v29 = U(r0); }
	// 184: v_mul_f32_e32 v28, v32, v31
	if (ex) { float r0 = esc_fmul(F(v32), F(v31)); v28 = U(r0); }
	// 185: v_mul_f32_e32 v31, v35, v30
	if (ex) { float r0 = esc_fmul(F(v35), F(v30)); v31 = U(r0); }
	// 186: v_mul_f32_e32 v32, v34, v30
	if (ex) { float r0 = esc_fmul(F(v34), F(v30)); v32 = U(r0); }
	// 187: v_mul_f32_e32 v25, v26, v30
	if (ex) { float r0 = esc_fmul(F(v26), F(v30)); v25 = U(r0); }
	// 188: v_mac_f32_e32 v31, v29, v20
	if (ex) { precise float r0 = F(v29) * F(v20); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 189: v_mac_f32_e32 v32, v29, v24
	if (ex) { precise float r0 = F(v29) * F(v24); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 190: v_mac_f32_e32 v25, v29, v27
	if (ex) { precise float r0 = F(v29) * F(v27); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 191: v_mac_f32_e32 v31, v28, v15
	if (ex) { precise float r0 = F(v28) * F(v15); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 192: v_mac_f32_e32 v32, v28, v16
	if (ex) { precise float r0 = F(v28) * F(v16); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 193: v_mad_f32 v8, v17, v28, v25
	if (ex) { precise float r0 = F(v17) * F(v28); precise float r1 = r0 + F(v25); v8 = U(r1); }
	// 194: v_mul_f32_e32 v25, v31, v31
	if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v25 = U(r0); }
	// 195: v_mac_f32_e32 v25, v32, v32
	if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 196: v_mac_f32_e32 v25, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 197: v_rsq_f32_e32 v27, v25
	if (ex) { v27 = U(inversesqrt(flush(F(v25)))); }
	// 198: v_mul_f32_e32 v26, v27, v31
	if (ex) { float r0 = esc_fmul(F(v27), F(v31)); v26 = U(r0); }
	// 199: v_mul_f32_e32 v25, v27, v8
	if (ex) { float r0 = esc_fmul(F(v27), F(v8)); v25 = U(r0); }
	// 200: v_mul_f32_e32 v24, v27, v32
	if (ex) { float r0 = esc_fmul(F(v27), F(v32)); v24 = U(r0); }
	// 201: v_mad_f32 v7, |v27|, |v32|, |v26|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v32)); precise float r1 = r0 + abs(F(v26)); v7 = U(r1); }
	// 202: v_mac_f32_e64 v7, |v8|, |v27|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v27)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 203: v_rcp_f32_e32 v8, v7
	if (ex) { v8 = U((1.0 / flush(F(v7)))); }
	// 204: v_mul_f32_e32 v7, v8, v26
	if (ex) { float r0 = esc_fmul(F(v8), F(v26)); v7 = U(r0); }
	// 205: v_mul_f32_e32 v26, v8, v25
	if (ex) { float r0 = esc_fmul(F(v8), F(v25)); v26 = U(r0); }
	// 206: v_mul_f32_e32 v25, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v25 = U(r0); }
	// 207: v_mov_b32_e32 v24, v7
	if (ex) { v24 = v7; }
	ex = ex && !(F(v26) >= F(0x00000000u)); // 208: v_cmpx_nge_f32_sdwa v26, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 210: v_cmp_le_f32_e32 vcc, 0, v7
	// 211: v_add_f32_sdwa v8, -1.0, |v25| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v25))); v8 = U(r0); }
	// 212: v_add_f32_sdwa v7, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v7 = U(r0); }
	// 213: v_cndmask_b32_sdwa v24, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v24 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v25)); // 214: v_cmp_le_f32_e32 vcc, 0, v25
	// 215: v_cndmask_b32_sdwa v25, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v25 = (m106 ? U((-F(v7))) : v7); }
	ex = m34; // 216: s_mov_b64 exec, s[34:35]
	// 217: v_add_f32_sdwa v7, |v15|, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v15)), abs(F(v16))); v7 = U(r0); }
	// 218: v_add_f32_sdwa v7, v7, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v7), abs(F(v17))); v7 = U(r0); }
	// 219: v_rcp_f32_e32 v26, v7
	if (ex) { v26 = U((1.0 / flush(F(v7)))); }
	// 220: v_mul_f32_e32 v7, v26, v17
	if (ex) { float r0 = esc_fmul(F(v26), F(v17)); v7 = U(r0); }
	// 221: v_mul_f32_e32 v8, v26, v15
	if (ex) { float r0 = esc_fmul(F(v26), F(v15)); v8 = U(r0); }
	// 222: v_mul_f32_e32 v16, v26, v16
	if (ex) { float r0 = esc_fmul(F(v26), F(v16)); v16 = U(r0); }
	// 223: v_mov_b32_e32 v15, v8
	if (ex) { v15 = v8; }
	ex = ex && !(F(v7) >= F(0x00000000u)); // 224: v_cmpx_nge_f32_sdwa v7, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 226: v_cmp_le_f32_e32 vcc, 0, v8
	// 227: v_add_f32_sdwa v7, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v7 = U(r0); }
	// 228: v_add_f32_sdwa v8, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v8 = U(r0); }
	// 229: v_cndmask_b32_sdwa v15, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v7))) : v7); }
	m106 = ex && (F(0x00000000u) <= F(v16)); // 230: v_cmp_le_f32_e32 vcc, 0, v16
	// 231: v_cndmask_b32_sdwa v16, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v8))) : v8); }
	ex = m34; // 232: s_mov_b64 exec, s[34:35]
	// 236: image_sample v[7:8], v[10:11], s[0:7], s[8:11] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); } }
	// 237: v_fma_mix_f32 v10, 1.0, v22, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v21 >> 16u)))); v10 = U(r0); }
	s106 = 0x3d4ccccdu; // 238: s_mov_b32 vcc_lo, 0x3d4ccccd
	// 239: v_interp_p1_f32_e32 v11, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 240: v_fma_mix_f32 v22, 1.0, v23, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v21 >> 16u)))); v22 = U(r0); }
	m106 = ex && !(F(v13) <= F(s106)); // 241: v_cmp_nle_f32_sdwa vcc, v13, vcc_lo src0_sel:DWORD src1_sel:DWORD
	// 242: v_fma_mix_f32 v21, v0, v10, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v21 >> 16u))); v21 = U(r0); }
	// 243: v_sub_f32_e32 v20, v19, v6
	if (ex) { float r0 = esc_fsub(F(v19), F(v6)); v20 = U(r0); }
	if (ex) v11 = iattr(0, 2); // 244: v_interp_p2_f32_e32 v11, v1, attr0.z
	// 245: v_sub_f32_e32 v19, v18, v5
	if (ex) { float r0 = esc_fsub(F(v18), F(v5)); v19 = U(r0); }
	// 246: v_cndmask_b32_e32 v10, 0, v13, vcc
	if (ex) { v10 = (m106 ? v13 : 0x00000000u); }
	// 247: v_mac_f32_e64 v21, v22, v1 clamp
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v21); float cl = clamp(r1, 0.0, 1.0); v21 = U(cl); }
	// 248: v_fma_f32 v17, 0.5, v25, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v25), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 249: v_sub_f32_e32 v13, v33, v4
	if (ex) { float r0 = esc_fsub(F(v33), F(v4)); v13 = U(r0); }
	s12 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 250: s_bfm_b32 s12, 4, 20
	// 251: v_mac_f32_e32 v6, v20, v10
	if (ex) { precise float r0 = F(v20) * F(v10); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 252: v_mad_f32 v20, 0x41700000, v21, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 253: v_mul_f32_sdwa v18, v10, v14 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v10), F(v14)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 254: v_mad_f32 v14, v10, v19, v5
	if (ex) { precise float r0 = F(v10) * F(v19); precise float r1 = r0 + F(v5); v14 = U(r1); }
	// 255: v_interp_p1_f32_e32 v5, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 256: v_log_f32_sdwa v19, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v6))))); }
	// 257: v_cvt_u32_f32_e32 v20, v20
	if (ex) { v20 = cvt_u32(F(v20)); }
	// 258: v_interp_p1_f32_e32 v6, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 259: v_mad_f32 v0, 0x41700000, v18, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	if (ex) v5 = iattr(0, 1); // 260: v_interp_p2_f32_e32 v5, v1, attr0.y
	// 261: v_max_f32_sdwa v18, 0, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v9)), 0.0, 1.0); v18 = U(cl); }
	// 262: v_mad_f32 v17, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 263: v_mul_f32_e32 v9, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v9 = U(r0); }
	// 264: v_lshl_or_b32 v19, v20, 4, 1
	if (ex) { v19 = ((v20 << (0x00000004u & 31u)) | 0x00000001u); }
	// 265: v_log_f32_sdwa v14, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v14 = U(log2(flush(abs(F(v14))))); }
	// 266: v_mad_f32 v13, v10, v13, v4
	if (ex) { precise float r0 = F(v10) * F(v13); precise float r1 = r0 + F(v4); v13 = U(r1); }
	// 267: v_rcp_f32_e32 v4, v11
	if (ex) { v4 = U((1.0 / flush(F(v11)))); }
	// 268: v_fma_f32 v11, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	if (ex) v6 = iattr(0, 0); // 269: v_interp_p2_f32_e32 v6, v1, attr0.x
	// 270: v_and_b32_e32 v1, 0xfffff0ff, v19
	if (ex) { v1 = (0xfffff0ffu & v19); }
	// 271: v_cvt_u32_f32_e32 v16, v0
	if (ex) { v16 = cvt_u32(F(v0)); }
	// 272: v_mul_f32_e32 v5, v4, v5
	if (ex) { float r0 = esc_fmul(F(v4), F(v5)); v5 = U(r0); }
	// 273: v_cvt_u32_f32_e32 v17, v17
	if (ex) { v17 = cvt_u32(F(v17)); }
	// 274: v_exp_f32_e32 v9, v9
	if (ex) { v9 = U(exp2(flush(F(v9)))); }
	// 276: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 277: v_mul_f32_e32 v14, 0x3ee8ba2e, v14
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v14)); v14 = U(r0); }
	// 278: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 279: v_mul_f32_e32 v4, v4, v6
	if (ex) { float r0 = esc_fmul(F(v4), F(v6)); v4 = U(r0); }
	// 280: v_mad_f32 v6, 0x437f0000, v11, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 281: v_fma_f32 v11, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 282: v_lshl_or_b32 v1, v16, 8, v1
	if (ex) { v1 = ((v16 << (0x00000008u & 31u)) | v1); }
	// 283: v_and_b32_e32 v15, 0xfff, v17
	if (ex) { v15 = (0x00000fffu & v17); }
	// 284: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 285: v_cvt_pk_u8_f32 v8, v8, 3, 0
	if (ex) { v8 = cvt_pk_u8(F(v8), 0x00000003u, 0x00000000u); }
	// 286: v_mad_f32 v11, 0x437f0000, v11, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 287: v_exp_f32_e32 v14, v14
	if (ex) { v14 = U(exp2(flush(F(v14)))); }
	// 288: v_mul_f32_e32 v13, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v13 = U(r0); }
	// 289: v_mad_f32 v17, -0.5, v5, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 290: v_cvt_u32_f32_sdwa v6, v6 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v6 = (v6 & 0xff00ffffu) | ((cvt_u32(F(v6)) & 0xffu) << 16u); }
	// 291: v_cvt_u32_f32_e32 v5, v11
	if (ex) { v5 = cvt_u32(F(v11)); }
	// 292: v_or_b32_e32 v1, 0x8000, v1
	if (ex) { v1 = (0x00008000u | v1); }
	// 293: v_lshlrev_b32_e32 v15, 12, v15
	if (ex) { v15 = (v15 << (0x0000000cu & 31u)); }
	// 294: v_cvt_pk_u8_f32 v8, v9, 2, v8
	if (ex) { v8 = cvt_pk_u8(F(v9), 0x00000002u, v8); }
	// 295: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 296: v_exp_f32_e32 v13, v13
	if (ex) { v13 = U(exp2(flush(F(v13)))); }
	// 297: s_load_dwordx2 vcc, s[26:27], 0x2a8
	s106 = ubo(17);
	s107 = ubo(18);
	// 299: v_mad_f32 v17, v3, vcc_hi, -v17
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v17)); v17 = U(r1); }
	// 300: v_mul_f32_e32 v0, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v0 = U(r0); }
	// 301: v_fma_f32 v18, 0.5, v24, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v24), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 302: v_cvt_pk_u8_f32 v8, v14, 1, v8
	if (ex) { v8 = cvt_pk_u8(F(v14), 0x00000001u, v8); }
	// 303: v_mul_f32_e32 v11, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v11 = U(r0); }
	// 304: v_mad_f32 v16, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 305: v_mad_f32 v18, 0.5, v4, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 306: v_lshlrev_b32_sdwa v4, 8, v6 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v4 = (((v6 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 307: v_and_or_b32 v6, 0xff008ff1, v1, s12
	if (ex) { v6 = ((0xff008ff1u & v1) | s12); }
	// 308: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 309: v_mad_f32 v18, vcc_lo, v2, -v18
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 310: v_and_or_b32 v3, 0xff, v5, v4
	if (ex) { v3 = ((0x000000ffu & v5) | v4); }
	// 311: v_sub_f32_e32 v5, v12, v7
	if (ex) { float r0 = esc_fsub(F(v12), F(v7)); v5 = U(r0); }
	// 312: v_cvt_pk_u8_f32 v0, v0, 3, v6
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v6); }
	// 313: v_and_or_b32 v1, 0xfff, v16, v15
	if (ex) { v1 = ((0x00000fffu & v16) | v15); }
	// 314: v_cvt_pkrtz_f16_f32_e32 v2, v18, v17
	if (ex) { v2 = pkrtz(F(v18), F(v17)); }
	// 315: v_cvt_pk_u8_f32 v4, v11, 0, v8
	if (ex) { v4 = cvt_pk_u8(F(v11), 0x00000000u, v8); }
	// 316: v_mac_f32_e64 v7, v5, v10 clamp
	if (ex) { precise float r0 = F(v5) * F(v10); precise float r1 = r0 + F(v7); float cl = clamp(r1, 0.0, 1.0); v7 = U(cl); }
	// 317: v_mul_f32_e32 v5, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v5 = U(r0); }
	// 318: v_cvt_pk_u8_f32 v1, v5, 3, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000003u, v1); }
	ex = m24; // 319: s_mov_b64 exec, s[24:25]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 320: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v1, 0u, 0u, 0u); // 321: exp mrt1 v1, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 322: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 323: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 324: exp mrt4 v2, v2, off, off done compr
}
