// GENERADO por tools/rn/escena/gen.py desde 2aeba283bac38704 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 s[2:3], s[18:19], 0x74
	s2 = ubo(0);
	s3 = ubo(1);
	// 9: s_load_dword vcc_lo, s[18:19], 0x68
	s106 = ubo(2);
	s107 = 0x3d4ccccdu; // 10: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 11: s_load_dword s28, s[18:19], 0x38
	s28 = ubo(3);
	m16 = ex; // 12: s_mov_b64 s[16:17], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	if (ex) v32 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v32, p0, attr1.z
	if (ex) v34 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v34, p10, attr1.z
	if (ex) v5 = imov(1, 3, 2); // 16: v_interp_mov_f32_e32 v5, p0, attr1.w
	if (ex) v4 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v4, p10, attr1.w
	if (ex) v33 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v33, p20, attr1.z
	if (ex) v6 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v6, p20, attr1.w
	// 20: v_fma_mix_f32 v7, 1.0, v34, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v34 >> 16u)), (-f16tof32((v32 >> 16u)))); v7 = U(r0); }
	// 22: v_max_f32_sdwa v8, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = U(fmax_e(F(s107), F(s2))); }
	// 23: v_fma_mix_f32 v11, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v11 = U(r0); }
	// 24: v_fma_mix_f32 v10, 1.0, v33, -v32 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v32 >> 16u)))); v10 = U(r0); }
	// 25: v_fma_mix_f32 v9, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v9 = U(r0); }
	// 26: v_fma_mix_f32 v14, v0, v7, v32 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v32 >> 16u))); v14 = U(r0); }
	// 27: v_rcp_f32_e32 v7, vcc_lo
	if (ex) { v7 = U((1.0 / flush(F(s106)))); }
	// 28: v_fma_mix_f32 v11, v0, v11, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v5)); v11 = U(r0); }
	// 29: v_rcp_f32_e32 v8, v8
	if (ex) { v8 = U((1.0 / flush(F(v8)))); }
	// 30: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 31: v_mad_f32 v10, v1, v10, v14
	if (ex) { precise float r0 = F(v1) * F(v10); precise float r1 = r0 + F(v14); v10 = U(r1); }
	// 32: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 33: v_mac_f32_e32 v11, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 34: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	m106 = ex; // 35: s_mov_b64 vcc, exec
	// 36: image_sample v9, v[10:11], s[4:11], s[12:15] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v9 = U(r[1]); } }
	// 38: v_mad_f32 v9, 2.0, s3, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s3); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 39: v_add_f32_e32 v9, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v9 = U(r0); }
	// 40: v_mul_f32_sdwa v7, v7, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v7), F(v9)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 41: v_add_f32_e32 v7, s2, v7
	if (ex) { float r0 = esc_fadd(F(s2), F(v7)); v7 = U(r0); }
	// 42: v_add_f32_sdwa v7, -1.0, v7 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 43: v_mul_f32_e32 v15, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v15 = U(r0); }
	ex = ex && (F(s28) < F(v15)); // 44: v_cmpx_lt_f32_e32 s28, v15
	// 46: s_load_dwordx4 s[4:7], s[18:19], 0x50
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	// 48: v_mov_b32_e32 v12, s4
	if (ex) { v12 = s4; }
	// 49: v_mov_b32_e32 v13, s5
	if (ex) { v13 = s5; }
	// 50: v_mov_b32_e32 v14, s6
	if (ex) { v14 = s6; }
	ex = m106; // 51: s_mov_b64 exec, vcc
	// 52: s_load_dword vcc_lo, s[18:19], 0xdc
	s106 = ubo(7);
	// 53: v_fma_mix_f32 v16, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v16 = U(r0); }
	if (ex) v8 = imov(3, 1, 2); // 54: v_interp_mov_f32_e32 v8, p0, attr3.y
	if (ex) v9 = imov(3, 1, 0); // 55: v_interp_mov_f32_e32 v9, p10, attr3.y
	if (ex) v4 = imov(3, 0, 2); // 56: v_interp_mov_f32_e32 v4, p0, attr3.x
	if (ex) v7 = imov(3, 1, 1); // 57: v_interp_mov_f32_e32 v7, p20, attr3.y
	// 58: v_fma_mix_f32 v16, v0, v16, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v5 >> 16u))); v16 = U(r0); }
	// 59: v_fma_mix_f32 v17, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v17 = U(r0); }
	// 60: v_fma_mix_f32 v18, 1.0, v9, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v8))); v18 = U(r0); }
	// 61: v_fma_mix_f32 v6, 1.0, v9, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v9 >> 16u)), (-f16tof32((v8 >> 16u)))); v6 = U(r0); }
	// 62: v_fma_mix_f32 v5, 1.0, v7, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v8))); v5 = U(r0); }
	// 63: v_fma_mix_f32 v9, 1.0, v7, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v8 >> 16u)))); v9 = U(r0); }
	// 64: v_mad_f32 v7, v1, v17, v16
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v16); v7 = U(r1); }
	if (ex) v16 = imov(3, 0, 0); // 65: v_interp_mov_f32_e32 v16, p10, attr3.x
	if (ex) v17 = imov(3, 0, 1); // 66: v_interp_mov_f32_e32 v17, p20, attr3.x
	// 67: v_fma_mix_f32 v20, v0, v6, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v8 >> 16u))); v20 = U(r0); }
	if (ex) v6 = imov(2, 0, 2); // 68: v_interp_mov_f32_e32 v6, p0, attr2.x
	// 69: v_fma_mix_f32 v22, v0, v18, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v8)); v22 = U(r0); }
	// 70: v_fma_mix_f32 v18, 1.0, v16, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v4))); v18 = U(r0); }
	// 71: v_fma_mix_f32 v24, 1.0, v17, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v4))); v24 = U(r0); }
	// 72: v_fma_mix_f32 v19, 1.0, v16, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v4 >> 16u)))); v19 = U(r0); }
	if (ex) v16 = imov(3, 2, 2); // 73: v_interp_mov_f32_e32 v16, p0, attr3.z
	// 74: v_mac_f32_e32 v20, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 75: v_fma_mix_f32 v8, v0, v18, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v4)); v8 = U(r0); }
	if (ex) v18 = imov(3, 2, 0); // 76: v_interp_mov_f32_e32 v18, p10, attr3.z
	// 77: v_fma_mix_f32 v9, v0, v19, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v4 >> 16u))); v9 = U(r0); }
	// 78: v_fma_mix_f32 v4, 1.0, v17, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v4 >> 16u)))); v4 = U(r0); }
	if (ex) v17 = imov(3, 2, 1); // 79: v_interp_mov_f32_e32 v17, p20, attr3.z
	// 80: v_mac_f32_e32 v8, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 81: v_mul_f32_e32 v19, v7, v20
	if (ex) { float r0 = esc_fmul(F(v7), F(v20)); v19 = U(r0); }
	// 82: v_mac_f32_e32 v22, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 83: v_fma_mix_f32 v5, 1.0, v18, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v16))); v5 = U(r0); }
	// 84: v_fma_mix_f32 v23, 1.0, v17, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v16))); v23 = U(r0); }
	// 85: v_mac_f32_e32 v9, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 86: v_cvt_f32_i32_e32 v27, v6
	if (ex) { v27 = U(float(int(v6))); }
	// 87: v_mac_f32_e64 v19, -v8, v22
	if (ex) { precise float r0 = (-F(v8)) * F(v22); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 88: v_fma_mix_f32 v24, v0, v5, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v16)); v24 = U(r0); }
	// 90: v_rcp_f32_e32 v5, vcc_lo
	if (ex) { v5 = U((1.0 / flush(F(s106)))); }
	// 91: s_load_dwordx2 vcc, s[18:19], 0xf0
	s106 = ubo(8);
	s107 = ubo(9);
	// 92: v_mul_f32_e32 v25, v9, v22
	if (ex) { float r0 = esc_fmul(F(v9), F(v22)); v25 = U(r0); }
	// 93: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 94: v_mac_f32_e32 v24, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 95: v_mul_f32_e32 v23, v27, v19
	if (ex) { float r0 = esc_fmul(F(v27), F(v19)); v23 = U(r0); }
	// 97: v_mul_f32_sdwa v19, vcc_lo, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v5)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 98: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 99: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	// 100: v_mul_f32_e32 v29, v8, v24
	if (ex) { float r0 = esc_fmul(F(v8), F(v24)); v29 = U(r0); }
	// 101: v_mac_f32_e64 v25, -v7, v24
	if (ex) { precise float r0 = (-F(v7)) * F(v24); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 102: v_mul_f32_e32 v19, vcc_hi, v19
	if (ex) { float r0 = esc_fmul(F(s107), F(v19)); v19 = U(r0); }
	s29 = 0x3f800000u; // 103: s_mov_b32 s29, 1.0
	// 107: image_sample v[4:6], v[10:11], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 108: v_mac_f32_e64 v29, -v9, v20
	if (ex) { precise float r0 = (-F(v9)) * F(v20); precise float r1 = r0 + F(v29); v29 = U(r1); }
	m106 = ex && (F(s28) < F(v19)); // 109: v_cmp_lt_f32_e32 vcc, s28, v19
	// 110: v_mul_f32_e32 v25, v27, v25
	if (ex) { float r0 = esc_fmul(F(v27), F(v25)); v25 = U(r0); }
	// 111: v_mul_f32_e32 v27, v27, v29
	if (ex) { float r0 = esc_fmul(F(v27), F(v29)); v27 = U(r0); }
	// 113: v_mad_f32 v29, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 114: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 115: v_mul_f32_e32 v5, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v5 = U(r0); }
	// 116: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 117: v_sub_f32_e32 v30, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v30 = U(r0); }
	// 118: v_max_f32_e32 v30, 0, v30
	if (ex) { v30 = U(fmax_e(F(0x00000000u), F(v30))); }
	// 119: v_add_f32_e32 v31, v30, v5
	if (ex) { float r0 = esc_fadd(F(v30), F(v5)); v31 = U(r0); }
	// 120: v_sqrt_f32_e32 v5, v30
	if (ex) { v5 = U(sqrt(flush(F(v30)))); }
	// 121: v_rsq_f32_e32 v31, v31
	if (ex) { v31 = U(inversesqrt(flush(F(v31)))); }
	// 122: v_mul_f32_e32 v30, v31, v29
	if (ex) { float r0 = esc_fmul(F(v31), F(v29)); v30 = U(r0); }
	// 123: v_mul_f32_e32 v29, v31, v5
	if (ex) { float r0 = esc_fmul(F(v31), F(v5)); v29 = U(r0); }
	// 124: v_mul_f32_e32 v31, v31, v4
	if (ex) { float r0 = esc_fmul(F(v31), F(v4)); v31 = U(r0); }
	bool c124 = subgroupAny(m106); // 125: s_cbranch_vccz 143 (por carril: de la ola, como el emulador)
	if (c124) {
		if (ex) v4 = imov(1, 1, 2); // 126: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v21 = imov(1, 1, 0); // 127: v_interp_mov_f32_e32 v21, p10, attr1.y
		// 128: v_fma_mix_f32 v26, 1.0, v34, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v34), (-f16tof32(v32))); v26 = U(r0); }
		if (ex) v5 = imov(1, 1, 1); // 129: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 130: v_fma_mix_f32 v28, 1.0, v33, -v32 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v32))); v28 = U(r0); }
		// 131: s_load_dword vcc_lo, s[22:23], 0x2d8
		s106 = ubo(10);
		// 132: s_load_dwordx2 s[24:25], s[18:19], 0xe0
		s24 = ubo(11);
		s25 = ubo(12);
		// 134: v_fma_mix_f32 v33, v0, v26, v32 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v32)); v33 = U(r0); }
		// 135: v_fma_mix_f32 v26, 1.0, v21, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v4))); v26 = U(r0); }
		// 136: v_fma_mix_f32 v32, 1.0, v21, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v4 >> 16u)))); v32 = U(r0); }
		// 137: v_fma_mix_f32 v21, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v21 = U(r0); }
		// 138: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 139: v_mac_f32_e32 v33, v28, v1
		if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 140: s_load_dwordx2 s[26:27], s[18:19], 0xb0
		s26 = ubo(13);
		s27 = ubo(14);
		// 141: v_fma_mix_f32 v28, v0, v32, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v32), f16tof32((v4 >> 16u))); v28 = U(r0); }
		// 142: v_fma_mix_f32 v4, v0, v26, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v4)); v4 = U(r0); }
		// 143: s_load_dwordx4 s[8:11], s[18:19], 0xa0
		s8 = ubo(15);
		s9 = ubo(16);
		s10 = ubo(17);
		// 145: v_add_f32_e32 v26, vcc_lo, v33
		if (ex) { float r0 = esc_fadd(F(s106), F(v33)); v26 = U(r0); }
		// 146: s_load_dword s29, s[18:19], 0xd0
		s29 = ubo(18);
		// 147: v_mac_f32_e32 v28, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
		// 148: v_mac_f32_e32 v4, v21, v1
		if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 149: v_sub_f32_e32 v21, vcc_lo, v26
		if (ex) { float r0 = esc_fsub(F(s106), F(v26)); v21 = U(r0); }
		// 150: s_load_dwordx2 vcc, s[22:23], 0x2d0
		s106 = ubo(19);
		s107 = ubo(20);
		// 152: v_add_f32_e32 v5, vcc_hi, v28
		if (ex) { float r0 = esc_fadd(F(s107), F(v28)); v5 = U(r0); }
		// 153: v_add_f32_e32 v4, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v4 = U(r0); }
		// 154: v_sub_f32_e32 v26, vcc_hi, v5
		if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v26 = U(r0); }
		// 155: v_sub_f32_e32 v28, vcc_lo, v4
		if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v28 = U(r0); }
		// 156: s_load_dword vcc_lo, s[22:23], 0x300
		s106 = ubo(21);
		// 158: v_mad_f32 v4, vcc_lo, s24, v10
		if (ex) { precise float r0 = F(s106) * F(s24); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 159: v_mad_f32 v5, vcc_lo, s25, v11
		if (ex) { precise float r0 = F(s106) * F(s25); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 160: s_load_dwordx2 vcc, s[18:19], 0xc0
		s106 = ubo(22);
		s107 = ubo(23);
		// 162: v_mul_f32_e32 v36, vcc_lo, v29
		if (ex) { float r0 = esc_fmul(F(s106), F(v29)); v36 = U(r0); }
		// 163: v_mul_f32_e32 v32, v28, v28
		if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v32 = U(r0); }
		// 164: s_load_dword vcc_lo, s[18:19], 0xb8
		s106 = ubo(24);
		// 165: image_sample v[4:5], v[4:5], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 166: v_mac_f32_e32 v32, v26, v26
		if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 167: v_mac_f32_e32 v32, v21, v21
		if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 168: v_rsq_f32_e32 v35, v32
		if (ex) { v35 = U(inversesqrt(flush(F(v32)))); }
		// 170: v_sub_f32_sdwa v32, vcc_lo, s27 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s27)); v32 = U(r0); }
		// 171: s_load_dword vcc_lo, s[22:23], 0x970
		s106 = ubo(25);
		// 172: v_mul_f32_e32 v34, v35, v28
		if (ex) { float r0 = esc_fmul(F(v35), F(v28)); v34 = U(r0); }
		// 173: v_mul_f32_e32 v33, v35, v21
		if (ex) { float r0 = esc_fmul(F(v35), F(v21)); v33 = U(r0); }
		// 174: v_mul_f32_e32 v35, v35, v26
		if (ex) { float r0 = esc_fmul(F(v35), F(v26)); v35 = U(r0); }
		// 175: v_rcp_f32_e32 v32, v32
		if (ex) { v32 = U((1.0 / flush(F(v32)))); }
		// 177: v_mul_f32_sdwa v21, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v21 = U(r0); }
		// 178: v_mul_f32_sdwa v28, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v28 = U(r0); }
		// 179: v_mul_f32_sdwa v26, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v26 = U(r0); }
		// 181: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 182: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 183: v_mul_f32_e32 v37, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v37 = U(r0); }
		// 184: v_mac_f32_e32 v37, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 185: v_sub_f32_e32 v37, 1.0, v37
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v37)); v37 = U(r0); }
		// 186: v_max_f32_e32 v37, 0, v37
		if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v37))); }
		// 187: v_sqrt_f32_e32 v37, v37
		if (ex) { v37 = U(sqrt(flush(F(v37)))); }
		// 188: v_mul_f32_e32 v39, v37, v30
		if (ex) { float r0 = esc_fmul(F(v37), F(v30)); v39 = U(r0); }
		// 189: v_mul_f32_e32 v38, v37, v31
		if (ex) { float r0 = esc_fmul(F(v37), F(v31)); v38 = U(r0); }
		// 190: v_madak_f32 v37, v37, v29, 0x358637bd
		if (ex) { precise float r0 = F(v37) * F(v29); precise float r1 = r0 + F(0x358637bdu); v37 = U(r1); }
		// 191: v_mac_f32_e32 v39, v4, v36
		if (ex) { precise float r0 = F(v4) * F(v36); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 192: v_mad_f32 v36, v36, v5, v38
		if (ex) { precise float r0 = F(v36) * F(v5); precise float r1 = r0 + F(v38); v36 = U(r1); }
		// 193: v_mul_f32_e32 v5, v39, v39
		if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v5 = U(r0); }
		// 194: v_mac_f32_e32 v5, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 195: v_mac_f32_e32 v5, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 196: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 197: v_mad_f32 v38, v37, v5, -1.0
		if (ex) { precise float r0 = F(v37) * F(v5); precise float r1 = r0 + F(0xbf800000u); v38 = U(r1); }
		// 198: v_mul_f32_e32 v37, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v37 = U(r0); }
		// 199: v_mad_f32 v5, vcc_hi, v38, 1.0
		if (ex) { precise float r0 = F(s107) * F(v38); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 200: v_mul_f32_e32 v36, v37, v36
		if (ex) { float r0 = esc_fmul(F(v37), F(v36)); v36 = U(r0); }
		// 201: v_mul_f32_e32 v37, v37, v39
		if (ex) { float r0 = esc_fmul(F(v37), F(v39)); v37 = U(r0); }
		// 202: v_mul_f32_e32 v38, v20, v37
		if (ex) { float r0 = esc_fmul(F(v20), F(v37)); v38 = U(r0); }
		// 203: v_mul_f32_e32 v4, v24, v37
		if (ex) { float r0 = esc_fmul(F(v24), F(v37)); v4 = U(r0); }
		// 204: v_mul_f32_e32 v37, v22, v37
		if (ex) { float r0 = esc_fmul(F(v22), F(v37)); v37 = U(r0); }
		// 205: v_mac_f32_e32 v38, v36, v25
		if (ex) { precise float r0 = F(v36) * F(v25); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 206: v_mac_f32_e32 v4, v36, v23
		if (ex) { precise float r0 = F(v36) * F(v23); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 207: v_mac_f32_e32 v37, v36, v27
		if (ex) { precise float r0 = F(v36) * F(v27); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 208: v_mac_f32_e32 v38, v5, v8
		if (ex) { precise float r0 = F(v5) * F(v8); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 209: v_mac_f32_e32 v4, v5, v9
		if (ex) { precise float r0 = F(v5) * F(v9); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 210: v_mac_f32_e32 v37, v5, v7
		if (ex) { precise float r0 = F(v5) * F(v7); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 211: v_mul_f32_e32 v5, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v5 = U(r0); }
		// 212: v_mul_f32_e32 v34, v37, v34
		if (ex) { float r0 = esc_fmul(F(v37), F(v34)); v34 = U(r0); }
		// 213: v_mac_f32_e32 v5, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 214: v_mac_f32_e32 v34, v35, v38
		if (ex) { precise float r0 = F(v35) * F(v38); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 215: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 216: v_mac_f32_e32 v34, v33, v4
		if (ex) { precise float r0 = F(v33) * F(v4); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 217: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 218: v_mul_f32_e32 v4, v5, v34
		if (ex) { float r0 = esc_fmul(F(v5), F(v34)); v4 = U(r0); }
		// 219: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 220: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 221: v_mul_f32_e32 v4, s26, v4
		if (ex) { float r0 = esc_fmul(F(s26), F(v4)); v4 = U(r0); }
		// 222: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 223: v_add_f32_sdwa v4, -s27, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s27)), (-F(v4))); v4 = U(r0); }
		// 224: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 225: v_mul_f32_sdwa v5, v32, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v32), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 226: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 227: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 228: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 229: v_mul_f32_e32 v21, v21, v4
		if (ex) { float r0 = esc_fmul(F(v21), F(v4)); v21 = U(r0); }
		// 230: v_mul_f32_e32 v28, v28, v4
		if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v28 = U(r0); }
		// 231: v_mul_f32_e32 v26, v26, v4
		if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v26 = U(r0); }
	}
	// 232: v_mul_f32_e32 v4, v22, v30
	if (ex) { float r0 = esc_fmul(F(v22), F(v30)); v4 = U(r0); }
	// 233: v_mul_f32_e32 v5, v20, v30
	if (ex) { float r0 = esc_fmul(F(v20), F(v30)); v5 = U(r0); }
	// 234: v_mul_f32_e32 v22, v24, v30
	if (ex) { float r0 = esc_fmul(F(v24), F(v30)); v22 = U(r0); }
	m0 = ex; // 235: s_mov_b64 s[0:1], exec
	// 236: v_mad_f32 v20, v27, v31, v4
	if (ex) { precise float r0 = F(v27) * F(v31); precise float r1 = r0 + F(v4); v20 = U(r1); }
	// 237: v_mad_f32 v4, v25, v31, v5
	if (ex) { precise float r0 = F(v25) * F(v31); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 238: v_mac_f32_e32 v22, v31, v23
	if (ex) { precise float r0 = F(v31) * F(v23); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 239: v_mac_f32_e32 v20, v29, v7
	if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 240: v_mac_f32_e32 v4, v29, v8
	if (ex) { precise float r0 = F(v29) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 241: v_mad_f32 v5, v9, v29, v22
	if (ex) { precise float r0 = F(v9) * F(v29); precise float r1 = r0 + F(v22); v5 = U(r1); }
	// 242: v_mul_f32_e32 v22, v20, v20
	if (ex) { float r0 = esc_fmul(F(v20), F(v20)); v22 = U(r0); }
	// 243: v_mac_f32_e32 v22, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 244: v_mac_f32_e32 v22, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 245: v_rsq_f32_e32 v24, v22
	if (ex) { v24 = U(inversesqrt(flush(F(v22)))); }
	// 246: v_mul_f32_e32 v23, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v23 = U(r0); }
	// 247: v_mul_f32_e32 v22, v24, v5
	if (ex) { float r0 = esc_fmul(F(v24), F(v5)); v22 = U(r0); }
	// 248: v_mul_f32_e32 v20, v24, v4
	if (ex) { float r0 = esc_fmul(F(v24), F(v4)); v20 = U(r0); }
	// 249: v_mad_f32 v4, |v24|, |v4|, |v23|
	if (ex) { precise float r0 = abs(F(v24)) * abs(F(v4)); precise float r1 = r0 + abs(F(v23)); v4 = U(r1); }
	// 250: v_mac_f32_e64 v4, |v5|, |v24|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v24)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 251: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 252: v_mul_f32_e32 v22, v4, v22
	if (ex) { float r0 = esc_fmul(F(v4), F(v22)); v22 = U(r0); }
	// 253: v_mul_f32_e32 v5, v4, v23
	if (ex) { float r0 = esc_fmul(F(v4), F(v23)); v5 = U(r0); }
	// 254: v_mul_f32_e32 v4, v4, v20
	if (ex) { float r0 = esc_fmul(F(v4), F(v20)); v4 = U(r0); }
	// 255: v_mov_b32_e32 v20, v5
	if (ex) { v20 = v5; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 256: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v5)); // 258: v_cmp_le_f32_e32 vcc, 0, v5
	// 259: v_add_f32_sdwa v20, -1.0, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v4))); v20 = U(r0); }
	// 260: v_add_f32_sdwa v5, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v5 = U(r0); }
	// 261: v_cndmask_b32_sdwa v20, v20, -v20, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? U((-F(v20))) : v20); }
	m106 = ex && (F(0x00000000u) <= F(v4)); // 262: v_cmp_le_f32_e32 vcc, 0, v4
	// 263: v_cndmask_b32_sdwa v4, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 264: s_mov_b64 exec, s[0:1]
	// 265: v_add_f32_sdwa v5, |v7|, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v7)), abs(F(v8))); v5 = U(r0); }
	// 266: v_add_f32_sdwa v5, v5, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v5), abs(F(v9))); v5 = U(r0); }
	// 267: v_rcp_f32_e32 v5, v5
	if (ex) { v5 = U((1.0 / flush(F(v5)))); }
	// 268: v_mul_f32_e32 v9, v5, v9
	if (ex) { float r0 = esc_fmul(F(v5), F(v9)); v9 = U(r0); }
	// 269: v_mul_f32_e32 v7, v5, v7
	if (ex) { float r0 = esc_fmul(F(v5), F(v7)); v7 = U(r0); }
	// 270: v_mul_f32_e32 v22, v5, v8
	if (ex) { float r0 = esc_fmul(F(v5), F(v8)); v22 = U(r0); }
	// 271: v_mov_b32_e32 v5, v7
	if (ex) { v5 = v7; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 272: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 274: v_cmp_le_f32_e32 vcc, 0, v7
	// 275: v_add_f32_sdwa v5, -1.0, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v22))); v5 = U(r0); }
	// 276: v_add_f32_sdwa v7, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v7 = U(r0); }
	// 277: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v22)); // 278: v_cmp_le_f32_e32 vcc, 0, v22
	// 279: v_cndmask_b32_sdwa v22, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v22 = (m106 ? U((-F(v7))) : v7); }
	ex = m0; // 280: s_mov_b64 exec, s[0:1]
	// 283: image_sample v[7:9], v[10:11], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 286: v_fma_f32 v24, 0.5, v22, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v22), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v24 = U(cl); }
	// 287: v_fma_f32 v22, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	m106 = ex && !(F(v19) <= F(s28)); // 288: v_cmp_nle_f32_sdwa vcc, v19, s28 src0_sel:DWORD src1_sel:DWORD
	m24 = ex && !(F(v15) <= F(s28)); // 289: v_cmp_nle_f32_sdwa s[24:25], v15, s28 src0_sel:DWORD src1_sel:DWORD
	// 290: v_interp_p1_f32_e32 v25, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 291: v_fma_mix_f32 v23, 1.0, v18, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v16 >> 16u)))); v23 = U(r0); }
	// 292: v_fma_f32 v18, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 294: image_sample v4, v[10:11], s[32:39], s[8:11] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); } }
	// 295: v_mad_f32 v11, 0x437f0000, v24, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v24); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 296: v_cndmask_b32_e64 v5, 0, v15, s[24:25]
	if (ex) { v5 = (m24 ? v15 : 0x00000000u); }
	if (ex) v25 = iattr(0, 2); // 297: v_interp_p2_f32_e32 v25, v1, attr0.z
	// 298: v_mad_f32 v18, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 299: v_cndmask_b32_e32 v10, 0, v19, vcc
	if (ex) { v10 = (m106 ? v19 : 0x00000000u); }
	// 300: s_load_dword vcc_lo, s[18:19], 0x20
	s106 = ubo(26);
	// 302: v_mul_f32_sdwa v19, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v19 = U(r0); }
	// 303: v_fma_mix_f32 v23, v0, v23, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v16 >> 16u))); v23 = U(r0); }
	// 304: v_fma_mix_f32 v24, 1.0, v17, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v16 >> 16u)))); v24 = U(r0); }
	// 305: v_cvt_u32_f32_sdwa v16, v11 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v16 = (v16 & 0xff00ffffu) | ((cvt_u32(F(v11)) & 0xffu) << 16u); }
	// 306: v_interp_p1_f32_e32 v11, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 307: v_med3_f32 v19, 1.0, v19, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v19), F(0x00000000u)), 0.0, 1.0); v19 = U(cl); }
	// 308: v_rcp_f32_e32 v15, v25
	if (ex) { v15 = U((1.0 / flush(F(v25)))); }
	// 309: v_add_f32_sdwa v25, -1.0, s29 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s29)); v25 = U(r0); }
	// 310: v_mac_f32_e64 v23, v24, v1 clamp
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v23); float cl = clamp(r1, 0.0, 1.0); v23 = U(cl); }
	if (ex) v11 = iattr(0, 1); // 311: v_interp_p2_f32_e32 v11, v1, attr0.y
	// 312: v_mad_f32 v19, 0x41700000, v19, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 313: v_mad_f32 v17, 0x437f0000, v22, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 314: v_interp_p1_f32_e32 v22, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 315: v_mad_f32 v0, v10, v25, 1.0
	if (ex) { precise float r0 = F(v10) * F(v25); precise float r1 = r0 + F(0x3f800000u); v0 = U(r1); }
	// 316: v_mad_f32 v23, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 317: v_cvt_u32_f32_e32 v19, v19
	if (ex) { v19 = cvt_u32(F(v19)); }
	// 318: v_mul_f32_e32 v11, v15, v11
	if (ex) { float r0 = esc_fmul(F(v15), F(v11)); v11 = U(r0); }
	if (ex) v22 = iattr(0, 0); // 319: v_interp_p2_f32_e32 v22, v1, attr0.x
	// 320: v_cvt_u32_f32_e32 v1, v18
	if (ex) { v1 = cvt_u32(F(v18)); }
	// 321: v_fma_f32 v18, 0.5, v20, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v20), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 322: v_lshlrev_b32_sdwa v20, 8, v16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v20 = (((v16 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 323: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 324: v_mul_f32_e32 v15, v15, v22
	if (ex) { float r0 = esc_fmul(F(v15), F(v22)); v15 = U(r0); }
	// 325: v_cvt_u32_f32_e32 v17, v17
	if (ex) { v17 = cvt_u32(F(v17)); }
	// 327: v_sub_f32_e32 v14, v14, v9
	if (ex) { float r0 = esc_fsub(F(v14), F(v9)); v14 = U(r0); }
	// 328: v_sub_f32_e32 v22, v13, v8
	if (ex) { float r0 = esc_fsub(F(v13), F(v8)); v22 = U(r0); }
	// 329: v_sub_f32_e32 v13, v12, v7
	if (ex) { float r0 = esc_fsub(F(v12), F(v7)); v13 = U(r0); }
	// 330: v_cvt_u32_f32_e32 v16, v23
	if (ex) { v16 = cvt_u32(F(v23)); }
	// 331: v_and_b32_e32 v23, 0xfff, v1
	if (ex) { v23 = (0x00000fffu & v1); }
	// 332: v_mad_f32 v1, v5, v14, v9
	if (ex) { precise float r0 = F(v5) * F(v14); precise float r1 = r0 + F(v9); v1 = U(r1); }
	// 333: v_mad_f32 v24, 0x457ff000, v18, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 334: v_mac_f32_e32 v7, v13, v5
	if (ex) { precise float r0 = F(v13) * F(v5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 335: v_cvt_pk_u8_f32 v0, v0, 3, 0
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, 0x00000000u); }
	// 336: v_mul_f32_e32 v25, v21, v10
	if (ex) { float r0 = esc_fmul(F(v21), F(v10)); v25 = U(r0); }
	// 338: v_sub_f32_e32 v12, 0x3f4ccccd, v4
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v4)); v12 = U(r0); }
	// 339: v_log_f32_sdwa v1, |v1| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v1 = U(log2(flush(abs(F(v1))))); }
	// 340: v_mul_f32_e32 v27, v28, v10
	if (ex) { float r0 = esc_fmul(F(v28), F(v10)); v27 = U(r0); }
	// 341: v_mul_f32_e32 v10, v26, v10
	if (ex) { float r0 = esc_fmul(F(v26), F(v10)); v10 = U(r0); }
	// 342: v_mad_f32 v11, -0.5, v11, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 343: v_mac_f32_e64 v4, v12, v5 clamp
	if (ex) { precise float r0 = F(v12) * F(v5); precise float r1 = r0 + F(v4); float cl = clamp(r1, 0.0, 1.0); v4 = U(cl); }
	// 344: v_mad_f32 v21, 0.5, v15, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 345: v_and_or_b32 v17, 0xff, v17, v20
	if (ex) { v17 = ((0x000000ffu & v17) | v20); }
	// 346: v_mad_f32 v20, v5, v22, v8
	if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v8); v20 = U(r1); }
	// 347: v_log_f32_sdwa v5, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v7))))); }
	// 348: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 349: v_mul_f32_e32 v7, 0x3ee8ba2e, v1
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v1)); v7 = U(r0); }
	// 350: v_lshl_or_b32 v16, v16, 4, 0x8001
	if (ex) { v16 = ((v16 << (0x00000004u & 31u)) | 0x00008001u); }
	// 351: v_log_f32_sdwa v18, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v20))))); }
	// 352: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 353: v_max_f32_sdwa v15, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v15 = U(cl); }
	// 354: v_lshlrev_b32_e32 v23, 12, v23
	if (ex) { v23 = (v23 << (0x0000000cu & 31u)); }
	// 355: v_cvt_u32_f32_e32 v24, v24
	if (ex) { v24 = cvt_u32(F(v24)); }
	s18 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 356: s_bfm_b32 s18, 4, 20
	// 357: v_exp_f32_e32 v5, v5
	if (ex) { v5 = U(exp2(flush(F(v5)))); }
	// 358: s_load_dwordx2 vcc, s[22:23], 0x2a8
	s106 = ubo(27);
	s107 = ubo(28);
	// 359: v_mul_f32_e32 v25, 0x3a83126f, v25
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v25)); v25 = U(r0); }
	// 360: v_mul_f32_e32 v26, 0x3a83126f, v10
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v10)); v26 = U(r0); }
	// 362: v_mad_f32 v11, v3, vcc_hi, -v11
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v11)); v11 = U(r1); }
	// 363: v_mad_f32 v21, vcc_lo, v2, -v21
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 364: v_lshl_or_b32 v29, v19, 16, v17
	if (ex) { v29 = ((v19 << (0x00000010u & 31u)) | v17); }
	// 365: v_mul_f32_e32 v19, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v19 = U(r0); }
	// 366: v_mul_f32_e32 v17, 0x3a83126f, v27
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v27)); v17 = U(r0); }
	// 367: v_and_or_b32 v16, 0xff0080f1, v16, s18
	if (ex) { v16 = ((0xff0080f1u & v16) | s18); }
	// 368: v_mul_f32_e32 v15, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v15 = U(r0); }
	// 369: v_and_or_b32 v10, 0xfff, v24, v23
	if (ex) { v10 = ((0x00000fffu & v24) | v23); }
	// 370: v_exp_f32_e32 v6, v19
	if (ex) { v6 = U(exp2(flush(F(v19)))); }
	// 371: v_cvt_pkrtz_f16_f32_e32 v2, v25, v17
	if (ex) { v2 = pkrtz(F(v25), F(v17)); }
	// 372: v_cvt_pkrtz_f16_f32_e64 v3, v26, 0
	if (ex) { v3 = pkrtz(F(v26), F(0x00000000u)); }
	// 373: v_cvt_pkrtz_f16_f32_e32 v11, v21, v11
	if (ex) { v11 = pkrtz(F(v21), F(v11)); }
	// 374: v_and_b32_e32 v26, 0xf0ffffff, v29
	if (ex) { v26 = (0xf0ffffffu & v29); }
	// 375: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 376: v_cvt_pk_u8_f32 v15, v15, 3, v16
	if (ex) { v15 = cvt_pk_u8(F(v15), 0x00000003u, v16); }
	// 377: v_cvt_pk_u8_f32 v1, v4, 3, v10
	if (ex) { v1 = cvt_pk_u8(F(v4), 0x00000003u, v10); }
	// 378: v_exp_f32_e32 v4, v7
	if (ex) { v4 = U(exp2(flush(F(v7)))); }
	// 379: v_mul_f32_e32 v7, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v7 = U(r0); }
	// 380: v_mul_f32_e32 v4, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v4 = U(r0); }
	// 381: v_cvt_pk_u8_f32 v0, v7, 2, v0
	if (ex) { v0 = cvt_pk_u8(F(v7), 0x00000002u, v0); }
	// 382: v_cvt_pk_u8_f32 v0, v6, 1, v0
	if (ex) { v0 = cvt_pk_u8(F(v6), 0x00000001u, v0); }
	// 383: v_cvt_pk_u8_f32 v0, v4, 0, v0
	if (ex) { v0 = cvt_pk_u8(F(v4), 0x00000000u, v0); }
	ex = m16; // 384: s_mov_b64 exec, s[16:17]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 385: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v1, 0u, 0u, 0u); // 386: exp mrt1 v1, off, off, off
	if (ex) mrt2 = uvec4(v15, 0u, 0u, 0u); // 387: exp mrt2 v15, off, off, off
	if (ex) mrt3 = uvec4(v26, 0u, 0u, 0u); // 388: exp mrt3 v26, off, off, off
	if (ex) mrt4 = uvec4(v11, 0u, 0u, 0u); // 389: exp mrt4 v11, v11, off, off compr
	if (ex) mrt5 = uvec4(v2, v3, 0u, 0u); // 390: exp mrt5 v2, v2, v3, v3 done compr
}
