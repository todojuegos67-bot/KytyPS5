// GENERADO por tools/rn/escena/gen.py desde 7811cd55ff656e70 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 s[2:3], s[16:17], 0x74
	s2 = ubo(0);
	s3 = ubo(1);
	// 9: s_load_dword vcc_lo, s[16:17], 0x68
	s106 = ubo(2);
	s107 = 0x3d4ccccdu; // 10: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 11: s_load_dword s28, s[16:17], 0x40
	s28 = ubo(3);
	m18 = ex; // 12: s_mov_b64 s[18:19], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	if (ex) v29 = imov(1, 2, 2); // 14: v_interp_mov_f32_e32 v29, p0, attr1.z
	if (ex) v31 = imov(1, 2, 0); // 15: v_interp_mov_f32_e32 v31, p10, attr1.z
	if (ex) v5 = imov(1, 3, 2); // 16: v_interp_mov_f32_e32 v5, p0, attr1.w
	if (ex) v6 = imov(1, 3, 0); // 17: v_interp_mov_f32_e32 v6, p10, attr1.w
	if (ex) v30 = imov(1, 2, 1); // 18: v_interp_mov_f32_e32 v30, p20, attr1.z
	if (ex) v4 = imov(1, 3, 1); // 19: v_interp_mov_f32_e32 v4, p20, attr1.w
	// 20: v_fma_mix_f32 v7, 1.0, v31, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v29 >> 16u)))); v7 = U(r0); }
	// 22: v_max_f32_sdwa v8, vcc_hi, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = U(fmax_e(F(s107), F(s2))); }
	// 23: v_fma_mix_f32 v11, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v11 = U(r0); }
	// 24: v_fma_mix_f32 v10, 1.0, v30, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v29 >> 16u)))); v10 = U(r0); }
	// 25: v_fma_mix_f32 v9, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v9 = U(r0); }
	// 26: v_fma_mix_f32 v14, v0, v7, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v29 >> 16u))); v14 = U(r0); }
	// 27: v_rcp_f32_e32 v7, vcc_lo
	if (ex) { v7 = U((1.0 / flush(F(s106)))); }
	// 28: v_fma_mix_f32 v11, v0, v11, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v11), f16tof32(v5)); v11 = U(r0); }
	// 29: v_rcp_f32_e32 v8, v8
	if (ex) { v8 = U((1.0 / flush(F(v8)))); }
	// 30: v_mov_b32_e32 v13, 1.0
	if (ex) { v13 = 0x3f800000u; }
	// 31: v_mad_f32 v10, v1, v10, v14
	if (ex) { precise float r0 = F(v1) * F(v10); precise float r1 = r0 + F(v14); v10 = U(r1); }
	// 32: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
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
	// 46: s_load_dwordx4 s[4:7], s[16:17], 0x50
	s4 = ubo(4);
	s5 = ubo(5);
	s6 = ubo(6);
	// 48: v_mov_b32_e32 v13, s4
	if (ex) { v13 = s4; }
	// 49: v_mov_b32_e32 v12, s5
	if (ex) { v12 = s5; }
	// 50: v_mov_b32_e32 v14, s6
	if (ex) { v14 = s6; }
	ex = m106; // 51: s_mov_b64 exec, vcc
	// 52: s_load_dword vcc_lo, s[16:17], 0xdc
	s106 = ubo(7);
	if (ex) v16 = imov(3, 2, 1); // 53: v_interp_mov_f32_e32 v16, p20, attr3.z
	if (ex) v20 = imov(3, 1, 2); // 54: v_interp_mov_f32_e32 v20, p0, attr3.y
	if (ex) v7 = imov(3, 1, 0); // 55: v_interp_mov_f32_e32 v7, p10, attr3.y
	if (ex) v18 = imov(3, 1, 1); // 56: v_interp_mov_f32_e32 v18, p20, attr3.y
	if (ex) v8 = imov(3, 0, 0); // 57: v_interp_mov_f32_e32 v8, p10, attr3.x
	if (ex) v9 = imov(3, 2, 0); // 58: v_interp_mov_f32_e32 v9, p10, attr3.z
	if (ex) v17 = imov(3, 0, 1); // 59: v_interp_mov_f32_e32 v17, p20, attr3.x
	// 60: v_fma_mix_f32 v21, 1.0, v7, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v20))); v21 = U(r0); }
	// 61: v_fma_mix_f32 v19, 1.0, v18, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v20 >> 16u)))); v19 = U(r0); }
	// 62: v_fma_mix_f32 v22, 1.0, v7, -v20 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v20 >> 16u)))); v22 = U(r0); }
	// 63: v_fma_mix_f32 v7, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v7 = U(r0); }
	if (ex) v4 = imov(2, 0, 2); // 64: v_interp_mov_f32_e32 v4, p0, attr2.x
	// 65: v_fma_mix_f32 v18, 1.0, v18, -v20 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v20))); v18 = U(r0); }
	// 66: v_fma_mix_f32 v23, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v23 = U(r0); }
	if (ex) v6 = imov(3, 0, 2); // 67: v_interp_mov_f32_e32 v6, p0, attr3.x
	// 68: v_fma_mix_f32 v39, v0, v21, v20 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v20)); v39 = U(r0); }
	// 69: v_mov_b32_e32 v26, 0
	if (ex) { v26 = 0x00000000u; }
	// 70: v_mov_b32_e32 v24, 0
	if (ex) { v24 = 0x00000000u; }
	// 71: v_fma_mix_f32 v38, v0, v23, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32((v5 >> 16u))); v38 = U(r0); }
	if (ex) v5 = imov(3, 2, 2); // 72: v_interp_mov_f32_e32 v5, p0, attr3.z
	// 73: v_fma_mix_f32 v21, 1.0, v8, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v6))); v21 = U(r0); }
	// 74: v_mac_f32_e32 v39, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 75: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 76: v_mac_f32_e32 v38, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 77: v_fma_mix_f32 v7, v0, v22, v20 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32((v20 >> 16u))); v7 = U(r0); }
	// 78: v_fma_mix_f32 v21, v0, v21, v6 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32(v6)); v21 = U(r0); }
	// 79: v_fma_mix_f32 v22, 1.0, v17, -v6 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v6))); v22 = U(r0); }
	// 80: v_fma_mix_f32 v20, 1.0, v8, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v6 >> 16u)))); v20 = U(r0); }
	s29 = 0x3f800000u; // 81: s_mov_b32 s29, 1.0
	// 82: v_mac_f32_e32 v7, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 83: v_fma_mix_f32 v19, 1.0, v9, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v5))); v19 = U(r0); }
	// 86: v_fma_mix_f32 v18, v0, v20, v6 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32((v6 >> 16u))); v18 = U(r0); }
	// 87: v_fma_mix_f32 v20, 1.0, v17, -v6 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v6 >> 16u)))); v20 = U(r0); }
	// 88: v_fma_mix_f32 v6, 1.0, v16, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v5))); v6 = U(r0); }
	// 89: v_fma_mix_f32 v8, v0, v19, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v5)); v8 = U(r0); }
	// 90: v_mad_f32 v17, v1, v22, v21
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v21); v17 = U(r1); }
	// 91: v_mul_f32_e32 v9, v38, v7
	if (ex) { float r0 = esc_fmul(F(v38), F(v7)); v9 = U(r0); }
	// 92: v_mac_f32_e32 v18, v20, v1
	if (ex) { precise float r0 = F(v20) * F(v1); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 93: v_cvt_f32_i32_e32 v22, v4
	if (ex) { v22 = U(float(int(v4))); }
	// 95: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	// 96: v_mac_f32_e32 v8, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 97: s_load_dwordx2 vcc, s[16:17], 0xf0
	s106 = ubo(8);
	s107 = ubo(9);
	// 98: v_mul_f32_e32 v19, v18, v39
	if (ex) { float r0 = esc_fmul(F(v18), F(v39)); v19 = U(r0); }
	// 99: v_mac_f32_e64 v9, -v17, v39
	if (ex) { precise float r0 = (-F(v17)) * F(v39); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 101: v_mul_f32_sdwa v21, vcc_lo, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v4)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 102: image_sample v[4:6], v[10:11], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 103: v_mul_f32_e32 v25, v17, v8
	if (ex) { float r0 = esc_fmul(F(v17), F(v8)); v25 = U(r0); }
	// 104: v_mac_f32_e64 v19, -v38, v8
	if (ex) { precise float r0 = (-F(v38)) * F(v8); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 105: v_mul_f32_e32 v20, v22, v9
	if (ex) { float r0 = esc_fmul(F(v22), F(v9)); v20 = U(r0); }
	// 106: v_mul_f32_e32 v16, vcc_hi, v21
	if (ex) { float r0 = esc_fmul(F(s107), F(v21)); v16 = U(r0); }
	// 107: v_mac_f32_e64 v25, -v18, v7
	if (ex) { precise float r0 = (-F(v18)) * F(v7); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 108: v_mul_f32_e32 v21, v22, v19
	if (ex) { float r0 = esc_fmul(F(v22), F(v19)); v21 = U(r0); }
	m106 = ex && (F(s28) < F(v16)); // 109: v_cmp_lt_f32_e32 vcc, s28, v16
	// 110: v_mul_f32_e32 v22, v22, v25
	if (ex) { float r0 = esc_fmul(F(v22), F(v25)); v22 = U(r0); }
	// 112: v_mad_f32 v25, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v25 = U(r1); }
	// 113: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 114: v_mul_f32_e32 v5, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v5 = U(r0); }
	// 115: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 116: v_sub_f32_e32 v27, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v27 = U(r0); }
	// 117: v_max_f32_e32 v27, 0, v27
	if (ex) { v27 = U(fmax_e(F(0x00000000u), F(v27))); }
	// 118: v_add_f32_e32 v28, v27, v5
	if (ex) { float r0 = esc_fadd(F(v27), F(v5)); v28 = U(r0); }
	// 119: v_sqrt_f32_e32 v5, v27
	if (ex) { v5 = U(sqrt(flush(F(v27)))); }
	// 120: v_rsq_f32_e32 v28, v28
	if (ex) { v28 = U(inversesqrt(flush(F(v28)))); }
	// 121: v_mul_f32_e32 v27, v28, v25
	if (ex) { float r0 = esc_fmul(F(v28), F(v25)); v27 = U(r0); }
	// 122: v_mul_f32_e32 v25, v28, v5
	if (ex) { float r0 = esc_fmul(F(v28), F(v5)); v25 = U(r0); }
	// 123: v_mul_f32_e32 v28, v28, v4
	if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v28 = U(r0); }
	bool c123 = subgroupAny(m106); // 124: s_cbranch_vccz 142 (por carril: de la ola, como el emulador)
	if (c123) {
		if (ex) v4 = imov(1, 1, 2); // 125: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v5 = imov(1, 1, 0); // 126: v_interp_mov_f32_e32 v5, p10, attr1.y
		// 127: v_fma_mix_f32 v23, 1.0, v31, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v29))); v23 = U(r0); }
		// 128: v_fma_mix_f32 v26, 1.0, v30, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v29))); v26 = U(r0); }
		// 129: s_load_dword vcc_lo, s[22:23], 0x2d8
		s106 = ubo(10);
		// 130: s_load_dwordx2 s[24:25], s[16:17], 0xe0
		s24 = ubo(11);
		s25 = ubo(12);
		// 131: v_fma_mix_f32 v24, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v24 = U(r0); }
		// 133: v_fma_mix_f32 v30, v0, v23, v29 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v29)); v30 = U(r0); }
		if (ex) v23 = imov(1, 1, 1); // 134: v_interp_mov_f32_e32 v23, p20, attr1.y
		// 135: v_fma_mix_f32 v29, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v29 = U(r0); }
		// 136: s_load_dwordx2 s[26:27], s[16:17], 0xb0
		s26 = ubo(13);
		s27 = ubo(14);
		// 137: s_load_dwordx4 s[8:11], s[16:17], 0xa0
		s8 = ubo(15);
		s9 = ubo(16);
		s10 = ubo(17);
		// 138: v_mac_f32_e32 v30, v26, v1
		if (ex) { precise float r0 = F(v26) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
		// 139: v_fma_mix_f32 v5, 1.0, v23, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v4))); v5 = U(r0); }
		// 140: v_fma_mix_f32 v26, v0, v29, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v4 >> 16u))); v26 = U(r0); }
		// 141: v_fma_mix_f32 v23, 1.0, v23, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v4 >> 16u)))); v23 = U(r0); }
		// 142: v_fma_mix_f32 v4, v0, v24, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v4)); v4 = U(r0); }
		// 144: v_add_f32_e32 v24, vcc_lo, v30
		if (ex) { float r0 = esc_fadd(F(s106), F(v30)); v24 = U(r0); }
		// 145: s_load_dword s29, s[16:17], 0xd0
		s29 = ubo(18);
		// 146: v_mac_f32_e32 v26, v23, v1
		if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 147: v_mac_f32_e32 v4, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 148: v_sub_f32_e32 v23, vcc_lo, v24
		if (ex) { float r0 = esc_fsub(F(s106), F(v24)); v23 = U(r0); }
		// 149: s_load_dwordx2 vcc, s[22:23], 0x2d0
		s106 = ubo(19);
		s107 = ubo(20);
		// 151: v_add_f32_e32 v5, vcc_hi, v26
		if (ex) { float r0 = esc_fadd(F(s107), F(v26)); v5 = U(r0); }
		// 152: v_add_f32_e32 v4, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v4 = U(r0); }
		// 153: v_sub_f32_e32 v24, vcc_hi, v5
		if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v24 = U(r0); }
		// 154: v_sub_f32_e32 v26, vcc_lo, v4
		if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v26 = U(r0); }
		// 155: s_load_dword vcc_lo, s[22:23], 0x300
		s106 = ubo(21);
		// 157: v_mad_f32 v4, vcc_lo, s24, v10
		if (ex) { precise float r0 = F(s106) * F(s24); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 158: v_mad_f32 v5, vcc_lo, s25, v11
		if (ex) { precise float r0 = F(s106) * F(s25); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 159: s_load_dwordx2 vcc, s[16:17], 0xc0
		s106 = ubo(22);
		s107 = ubo(23);
		// 161: v_mul_f32_e32 v33, vcc_lo, v25
		if (ex) { float r0 = esc_fmul(F(s106), F(v25)); v33 = U(r0); }
		// 162: v_mul_f32_e32 v29, v26, v26
		if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v29 = U(r0); }
		// 163: s_load_dword vcc_lo, s[16:17], 0xb8
		s106 = ubo(24);
		// 164: image_sample v[4:5], v[4:5], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx2, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 165: v_mac_f32_e32 v29, v24, v24
		if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 166: v_mac_f32_e32 v29, v23, v23
		if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v29); v29 = U(r1); }
		// 167: v_rsq_f32_e32 v32, v29
		if (ex) { v32 = U(inversesqrt(flush(F(v29)))); }
		// 169: v_sub_f32_sdwa v29, vcc_lo, s27 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s27)); v29 = U(r0); }
		// 170: s_load_dword vcc_lo, s[22:23], 0x970
		s106 = ubo(25);
		// 171: v_mul_f32_e32 v31, v32, v26
		if (ex) { float r0 = esc_fmul(F(v32), F(v26)); v31 = U(r0); }
		// 172: v_mul_f32_e32 v30, v32, v23
		if (ex) { float r0 = esc_fmul(F(v32), F(v23)); v30 = U(r0); }
		// 173: v_mul_f32_e32 v32, v32, v24
		if (ex) { float r0 = esc_fmul(F(v32), F(v24)); v32 = U(r0); }
		// 174: v_rcp_f32_e32 v29, v29
		if (ex) { v29 = U((1.0 / flush(F(v29)))); }
		// 176: v_mul_f32_sdwa v26, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v26 = U(r0); }
		// 177: v_mul_f32_sdwa v23, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v23 = U(r0); }
		// 178: v_mul_f32_sdwa v24, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v24 = U(r0); }
		// 180: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 181: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 182: v_mul_f32_e32 v34, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v34 = U(r0); }
		// 183: v_mac_f32_e32 v34, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 184: v_sub_f32_e32 v34, 1.0, v34
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
		// 185: v_max_f32_e32 v34, 0, v34
		if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
		// 186: v_sqrt_f32_e32 v34, v34
		if (ex) { v34 = U(sqrt(flush(F(v34)))); }
		// 187: v_mul_f32_e32 v36, v34, v27
		if (ex) { float r0 = esc_fmul(F(v34), F(v27)); v36 = U(r0); }
		// 188: v_mul_f32_e32 v37, v34, v28
		if (ex) { float r0 = esc_fmul(F(v34), F(v28)); v37 = U(r0); }
		// 189: v_madak_f32 v34, v34, v25, 0x358637bd
		if (ex) { precise float r0 = F(v34) * F(v25); precise float r1 = r0 + F(0x358637bdu); v34 = U(r1); }
		// 190: v_mac_f32_e32 v36, v4, v33
		if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 191: v_mac_f32_e32 v37, v5, v33
		if (ex) { precise float r0 = F(v5) * F(v33); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 192: v_mul_f32_e32 v5, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v5 = U(r0); }
		// 193: v_mac_f32_e32 v5, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 194: v_mac_f32_e32 v5, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 195: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 196: v_mad_f32 v35, v34, v5, -1.0
		if (ex) { precise float r0 = F(v34) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
		// 197: v_mul_f32_e32 v34, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v34 = U(r0); }
		// 198: v_mad_f32 v5, vcc_hi, v35, 1.0
		if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 199: v_mul_f32_e32 v33, v34, v37
		if (ex) { float r0 = esc_fmul(F(v34), F(v37)); v33 = U(r0); }
		// 200: v_mul_f32_e32 v34, v34, v36
		if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v34 = U(r0); }
		// 201: v_mul_f32_e32 v35, v7, v34
		if (ex) { float r0 = esc_fmul(F(v7), F(v34)); v35 = U(r0); }
		// 202: v_mul_f32_e32 v4, v8, v34
		if (ex) { float r0 = esc_fmul(F(v8), F(v34)); v4 = U(r0); }
		// 203: v_mul_f32_e32 v34, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v34 = U(r0); }
		// 204: v_mac_f32_e32 v35, v33, v21
		if (ex) { precise float r0 = F(v33) * F(v21); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 205: v_mac_f32_e32 v4, v33, v20
		if (ex) { precise float r0 = F(v33) * F(v20); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 206: v_mac_f32_e32 v34, v33, v22
		if (ex) { precise float r0 = F(v33) * F(v22); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 207: v_mac_f32_e32 v35, v5, v17
		if (ex) { precise float r0 = F(v5) * F(v17); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 208: v_mac_f32_e32 v4, v5, v18
		if (ex) { precise float r0 = F(v5) * F(v18); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 209: v_mac_f32_e32 v34, v5, v38
		if (ex) { precise float r0 = F(v5) * F(v38); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 210: v_mul_f32_e32 v5, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v5 = U(r0); }
		// 211: v_mul_f32_e32 v31, v34, v31
		if (ex) { float r0 = esc_fmul(F(v34), F(v31)); v31 = U(r0); }
		// 212: v_mac_f32_e32 v5, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 213: v_mac_f32_e32 v31, v32, v35
		if (ex) { precise float r0 = F(v32) * F(v35); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 214: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 215: v_mac_f32_e32 v31, v30, v4
		if (ex) { precise float r0 = F(v30) * F(v4); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 216: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 217: v_mul_f32_e32 v4, v5, v31
		if (ex) { float r0 = esc_fmul(F(v5), F(v31)); v4 = U(r0); }
		// 218: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 219: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 220: v_mul_f32_e32 v4, s26, v4
		if (ex) { float r0 = esc_fmul(F(s26), F(v4)); v4 = U(r0); }
		// 221: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 222: v_add_f32_sdwa v4, -s27, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s27)), (-F(v4))); v4 = U(r0); }
		// 223: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 224: v_mul_f32_sdwa v5, v29, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v29), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 225: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 226: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 227: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 228: v_mul_f32_e32 v26, v26, v4
		if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v26 = U(r0); }
		// 229: v_mul_f32_e32 v23, v23, v4
		if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v23 = U(r0); }
		// 230: v_mul_f32_e32 v24, v24, v4
		if (ex) { float r0 = esc_fmul(F(v24), F(v4)); v24 = U(r0); }
	}
	// 231: v_mul_f32_e32 v4, v39, v27
	if (ex) { float r0 = esc_fmul(F(v39), F(v27)); v4 = U(r0); }
	// 232: v_mul_f32_e32 v9, v7, v27
	if (ex) { float r0 = esc_fmul(F(v7), F(v27)); v9 = U(r0); }
	// 233: v_mul_f32_e32 v8, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v8 = U(r0); }
	m0 = ex; // 234: s_mov_b64 s[0:1], exec
	// 235: v_mad_f32 v5, v22, v28, v4
	if (ex) { precise float r0 = F(v22) * F(v28); precise float r1 = r0 + F(v4); v5 = U(r1); }
	// 236: v_mac_f32_e32 v9, v28, v21
	if (ex) { precise float r0 = F(v28) * F(v21); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 237: v_mad_f32 v19, v20, v28, v8
	if (ex) { precise float r0 = F(v20) * F(v28); precise float r1 = r0 + F(v8); v19 = U(r1); }
	// 238: v_mac_f32_e32 v5, v25, v38
	if (ex) { precise float r0 = F(v25) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 239: v_mad_f32 v4, v17, v25, v9
	if (ex) { precise float r0 = F(v17) * F(v25); precise float r1 = r0 + F(v9); v4 = U(r1); }
	// 240: v_mac_f32_e32 v19, v25, v18
	if (ex) { precise float r0 = F(v25) * F(v18); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 241: v_mul_f32_e32 v8, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v8 = U(r0); }
	// 242: v_mac_f32_e32 v8, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 243: v_mac_f32_e32 v8, v19, v19
	if (ex) { precise float r0 = F(v19) * F(v19); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 244: v_rsq_f32_e32 v17, v8
	if (ex) { v17 = U(inversesqrt(flush(F(v8)))); }
	// 245: v_mul_f32_e32 v8, v17, v5
	if (ex) { float r0 = esc_fmul(F(v17), F(v5)); v8 = U(r0); }
	// 246: v_mul_f32_e32 v9, v17, v19
	if (ex) { float r0 = esc_fmul(F(v17), F(v19)); v9 = U(r0); }
	// 247: v_mul_f32_e32 v5, v17, v4
	if (ex) { float r0 = esc_fmul(F(v17), F(v4)); v5 = U(r0); }
	// 248: v_mad_f32 v4, |v17|, |v4|, |v8|
	if (ex) { precise float r0 = abs(F(v17)) * abs(F(v4)); precise float r1 = r0 + abs(F(v8)); v4 = U(r1); }
	// 249: v_mac_f32_e64 v4, |v19|, |v17|
	if (ex) { precise float r0 = abs(F(v19)) * abs(F(v17)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 250: v_rcp_f32_e32 v17, v4
	if (ex) { v17 = U((1.0 / flush(F(v4)))); }
	// 251: v_mul_f32_e32 v4, v17, v9
	if (ex) { float r0 = esc_fmul(F(v17), F(v9)); v4 = U(r0); }
	// 252: v_mul_f32_e32 v7, v17, v8
	if (ex) { float r0 = esc_fmul(F(v17), F(v8)); v7 = U(r0); }
	// 253: v_mul_f32_e32 v18, v17, v5
	if (ex) { float r0 = esc_fmul(F(v17), F(v5)); v18 = U(r0); }
	// 254: v_mov_b32_e32 v17, v7
	if (ex) { v17 = v7; }
	ex = ex && !(F(v4) >= F(0x00000000u)); // 255: v_cmpx_nge_f32_sdwa v4, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 257: v_cmp_le_f32_e32 vcc, 0, v7
	// 258: v_add_f32_sdwa v4, -1.0, |v18| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v18))); v4 = U(r0); }
	// 259: v_add_f32_sdwa v5, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v5 = U(r0); }
	// 260: v_cndmask_b32_sdwa v17, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v18)); // 261: v_cmp_le_f32_e32 vcc, 0, v18
	// 262: v_cndmask_b32_sdwa v18, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 263: s_mov_b64 exec, s[0:1]
	// 268: image_sample v[4:5], v[10:11], s[32:39], s[8:11] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 269: image_sample v[7:9], v[10:11], s[0:7], s[12:15] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	m106 = ex && !(F(v16) <= F(s28)); // 270: v_cmp_nle_f32_sdwa vcc, v16, s28 src0_sel:DWORD src1_sel:DWORD
	// 271: v_fma_f32 v20, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	m20 = ex && !(F(v15) <= F(s28)); // 272: v_cmp_nle_f32_sdwa s[20:21], v15, s28 src0_sel:DWORD src1_sel:DWORD
	// 273: v_interp_p1_f32_e32 v19, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 274: v_interp_p1_f32_e32 v18, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 275: v_cndmask_b32_e32 v10, 0, v16, vcc
	if (ex) { v10 = (m106 ? v16 : 0x00000000u); }
	// 276: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 277: s_load_dwordx2 vcc, s[16:17], 0x20
	s106 = ubo(26);
	s107 = ubo(27);
	// 278: v_cndmask_b32_e64 v11, 0, v15, s[20:21]
	if (ex) { v11 = (m20 ? v15 : 0x00000000u); }
	// 280: v_max_f32_sdwa v15, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v15 = U(cl); }
	if (ex) v19 = iattr(0, 2); // 281: v_interp_p2_f32_e32 v19, v1, attr0.z
	if (ex) v18 = iattr(0, 1); // 282: v_interp_p2_f32_e32 v18, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 283: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 284: v_fma_f32 v1, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v1 = U(cl); }
	// 285: v_mad_f32 v17, 0x41700000, v15, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 286: v_rcp_f32_e32 v16, v19
	if (ex) { v16 = U((1.0 / flush(F(v19)))); }
	// 287: v_mad_f32 v19, 0x457ff000, v20, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 288: v_mul_f32_sdwa v20, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v20 = U(r0); }
	// 289: s_load_dword vcc_lo, s[16:17], 0x30
	s106 = ubo(28);
	s106 = (s106 << (0x0000000cu & 31u)); // 291: s_lshl_b32 vcc_lo, vcc_lo, 12
	// 292: v_cvt_u32_f32_e32 v17, v17
	if (ex) { v17 = cvt_u32(F(v17)); }
	s106 = (s106 | 0x000f0f84u); // 293: s_or_b32 vcc_lo, vcc_lo, 0xf0f84
	// 294: v_cvt_u32_f32_e32 v19, v19
	if (ex) { v19 = cvt_u32(F(v19)); }
	s106 = (s106 & 0xf00fff84u); // 295: s_and_b32 vcc_lo, vcc_lo, 0xf00fff84
	// 296: v_mul_f32_e32 v15, v16, v18
	if (ex) { float r0 = esc_fmul(F(v16), F(v18)); v15 = U(r0); }
	// 297: v_lshl_or_b32 v17, v17, 20, vcc_lo
	if (ex) { v17 = ((v17 << (0x00000014u & 31u)) | s106); }
	// 298: v_mul_f32_e32 v16, v16, v0
	if (ex) { float r0 = esc_fmul(F(v16), F(v0)); v16 = U(r0); }
	// 299: v_and_b32_e32 v18, 0xfff, v19
	if (ex) { v18 = (0x00000fffu & v19); }
	// 300: v_mad_f32 v19, 0x457ff000, v1, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 301: v_med3_f32 v0, 1.0, v20, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v20), F(0x00000000u)), 0.0, 1.0); v0 = U(cl); }
	// 302: v_mul_f32_e32 v20, v26, v10
	if (ex) { float r0 = esc_fmul(F(v26), F(v10)); v20 = U(r0); }
	// 303: v_mul_f32_e32 v21, v24, v10
	if (ex) { float r0 = esc_fmul(F(v24), F(v10)); v21 = U(r0); }
	// 304: v_mad_f32 v22, -0.5, v15, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v22 = U(r1); }
	// 305: v_mad_f32 v15, 0.5, v16, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 306: v_lshlrev_b32_e32 v24, 12, v18
	if (ex) { v24 = (v18 << (0x0000000cu & 31u)); }
	// 307: v_cvt_u32_f32_e32 v16, v19
	if (ex) { v16 = cvt_u32(F(v19)); }
	// 308: v_max_f32_sdwa v18, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v18 = U(cl); }
	// 309: v_mad_f32 v0, 0x41700000, v0, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 310: s_load_dwordx2 vcc, s[22:23], 0x2a8
	s106 = ubo(29);
	s107 = ubo(30);
	// 311: v_mul_f32_e32 v1, 0x3a83126f, v20
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v20)); v1 = U(r0); }
	// 312: v_mul_f32_e32 v20, v23, v10
	if (ex) { float r0 = esc_fmul(F(v23), F(v10)); v20 = U(r0); }
	// 314: v_sub_f32_e32 v23, v14, v9
	if (ex) { float r0 = esc_fsub(F(v14), F(v9)); v23 = U(r0); }
	// 315: v_mul_f32_e32 v6, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v6 = U(r0); }
	// 317: v_mad_f32 v22, v3, vcc_hi, -v22
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v22)); v22 = U(r1); }
	// 318: v_mad_f32 v15, vcc_lo, v2, -v15
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v15)); v15 = U(r1); }
	// 319: v_mul_f32_e32 v19, 0x3a83126f, v20
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v20)); v19 = U(r0); }
	// 320: v_mac_f32_e32 v9, v23, v11
	if (ex) { precise float r0 = F(v23) * F(v11); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 321: v_and_or_b32 v16, 0xfff, v16, v24
	if (ex) { v16 = ((0x00000fffu & v16) | v24); }
	// 322: v_mul_f32_e32 v18, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v18 = U(r0); }
	// 323: v_and_b32_e32 v21, 0xf0ffff84, v17
	if (ex) { v21 = (0xf0ffff84u & v17); }
	// 324: v_sub_f32_e32 v17, v13, v7
	if (ex) { float r0 = esc_fsub(F(v13), F(v7)); v17 = U(r0); }
	// 325: v_sub_f32_e32 v13, 0x3f4ccccd, v4
	if (ex) { float r0 = esc_fsub(F(0x3f4ccccdu), F(v4)); v13 = U(r0); }
	// 326: v_log_f32_sdwa v20, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v20 = U(log2(flush(abs(F(v9))))); }
	// 327: v_cvt_u32_f32_e32 v0, v0
	if (ex) { v0 = cvt_u32(F(v0)); }
	// 328: v_cvt_pkrtz_f16_f32_e32 v1, v1, v19
	if (ex) { v1 = pkrtz(F(v1), F(v19)); }
	// 329: v_mac_f32_e32 v7, v17, v11
	if (ex) { precise float r0 = F(v17) * F(v11); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 330: v_mac_f32_e64 v4, v13, v11 clamp
	if (ex) { precise float r0 = F(v13) * F(v11); precise float r1 = r0 + F(v4); float cl = clamp(r1, 0.0, 1.0); v4 = U(cl); }
	// 331: v_sub_f32_e32 v13, v12, v8
	if (ex) { float r0 = esc_fsub(F(v12), F(v8)); v13 = U(r0); }
	// 332: v_mad_f32 v12, v5, s29, -v5
	if (ex) { precise float r0 = F(v5) * F(s29); precise float r1 = r0 + (-F(v5)); v12 = U(r1); }
	// 333: v_mul_f32_e32 v14, 0x3ee8ba2e, v20
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v20)); v14 = U(r0); }
	// 334: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	// 335: v_mul_f32_e32 v4, 0x437f0000, v4
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v4)); v4 = U(r0); }
	// 336: v_mac_f32_e32 v8, v13, v11
	if (ex) { precise float r0 = F(v13) * F(v11); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 337: v_mac_f32_e32 v5, v12, v10
	if (ex) { precise float r0 = F(v12) * F(v10); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 338: v_exp_f32_e32 v9, v14
	if (ex) { v9 = U(exp2(flush(F(v14)))); }
	// 339: v_mul_f32_e32 v7, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v7 = U(r0); }
	// 340: v_cvt_pkrtz_f16_f32_e64 v2, v6, 0
	if (ex) { v2 = pkrtz(F(v6), F(0x00000000u)); }
	// 341: v_log_f32_sdwa v8, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v8))))); }
	// 342: v_mul_f32_e32 v10, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v10 = U(r0); }
	// 343: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 344: v_exp_f32_e32 v5, v7
	if (ex) { v5 = U(exp2(flush(F(v7)))); }
	// 345: v_cvt_pkrtz_f16_f32_e32 v3, v15, v22
	if (ex) { v3 = pkrtz(F(v15), F(v22)); }
	// 346: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 347: v_cvt_pk_u8_f32 v7, v10, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v10), 0x00000003u, 0x00000000u); }
	// 348: v_cvt_pk_u8_f32 v6, v18, 3, v16
	if (ex) { v6 = cvt_pk_u8(F(v18), 0x00000003u, v16); }
	// 349: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 350: v_lshl_or_b32 v0, v0, 24, v21
	if (ex) { v0 = ((v0 << (0x00000018u & 31u)) | v21); }
	// 351: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 352: v_cvt_pk_u8_f32 v7, v9, 2, v7
	if (ex) { v7 = cvt_pk_u8(F(v9), 0x00000002u, v7); }
	// 353: v_cvt_pk_u8_f32 v4, v4, 3, v16
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000003u, v16); }
	// 354: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 355: v_cvt_pk_u8_f32 v7, v8, 1, v7
	if (ex) { v7 = cvt_pk_u8(F(v8), 0x00000001u, v7); }
	// 356: v_cvt_pk_u8_f32 v5, v5, 0, v7
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000000u, v7); }
	ex = m18; // 357: s_mov_b64 exec, s[18:19]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 358: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v4, 0u, 0u, 0u); // 359: exp mrt1 v4, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 360: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v6, 0u, 0u, 0u); // 361: exp mrt3 v6, off, off, off
	if (ex) mrt4 = uvec4(v3, 0u, 0u, 0u); // 362: exp mrt4 v3, v3, off, off compr
	if (ex) mrt5 = uvec4(v1, v2, 0u, 0u); // 363: exp mrt5 v1, v1, v2, v2 done compr
}
