// GENERADO por tools/rn/escena/gen.py desde e951a81af977f43e (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	v4 = gl_FrontFacing ? 1u : 0u;
	// 10: s_load_dword s26, s[22:23], 0x6b8
	s26 = ubo(0);
	// 11: s_load_dword s30, s[20:21], 0x44
	s30 = ubo(1);
	m24 = ex; // 12: s_mov_b64 s[24:25], exec
	ex = esc_exec_vivo(); // 13: s_wqm_b64 exec, exec
	// 14: s_load_dwordx4 s[8:11], s[20:21], 0x50
	s8 = ubo(2);
	s9 = ubo(3);
	s10 = ubo(4);
	if (ex) v7 = imov(3, 2, 2); // 15: v_interp_mov_f32_e32 v7, p0, attr3.z
	if (ex) v17 = imov(3, 2, 0); // 16: v_interp_mov_f32_e32 v17, p10, attr3.z
	if (ex) v9 = imov(3, 3, 2); // 17: v_interp_mov_f32_e32 v9, p0, attr3.w
	if (ex) v5 = imov(3, 3, 0); // 18: v_interp_mov_f32_e32 v5, p10, attr3.w
	if (ex) v8 = imov(3, 2, 1); // 19: v_interp_mov_f32_e32 v8, p20, attr3.z
	if (ex) v6 = imov(3, 3, 1); // 20: v_interp_mov_f32_e32 v6, p20, attr3.w
	// 21: v_fma_mix_f32 v10, 1.0, v17, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v7 >> 16u)))); v10 = U(r0); }
	m106 = ex && (F(s26) >= F(0x00000000u)); // 23: v_cmp_ge_f32_sdwa vcc, s26, 0 src0_sel:DWORD src1_sel:DWORD
	// 24: v_fma_mix_f32 v12, 1.0, v5, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v9))); v12 = U(r0); }
	// 25: v_fma_mix_f32 v5, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v5 = U(r0); }
	// 26: v_fma_mix_f32 v6, 1.0, v6, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v9))); v6 = U(r0); }
	// 27: v_fma_mix_f32 v10, v0, v10, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v7 >> 16u))); v10 = U(r0); }
	// 28: v_mov_b32_e32 v11, 1.0
	if (ex) { v11 = 0x3f800000u; }
	// 29: v_fma_mix_f32 v9, v0, v12, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v9)); v9 = U(r0); }
	// 30: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 31: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 32: v_mac_f32_e32 v10, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	m16 = ex; // 33: s_mov_b64 s[16:17], exec
	// 34: v_mac_f32_e32 v9, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 35: image_sample v5, [v10, v9], s[0:7], s[12:15] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v9))); if (ex) { v5 = U(r[0]); } }
	// 37: v_cndmask_b32_sdwa v15, v5, s26, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? s26 : v5); }
	ex = ex && (F(s30) < F(v15)); // 38: v_cmpx_lt_f32_e32 s30, v15
	// 40: s_load_dword vcc_lo, s[20:21], 0x90
	s106 = ubo(5);
	// 42: v_mad_f32 v9, s8, vcc_lo, -s8
	if (ex) { precise float r0 = F(s8) * F(s106); precise float r1 = r0 + (-F(s8)); v9 = U(r1); }
	// 43: v_mad_f32 v6, vcc_lo, s9, -s9
	if (ex) { precise float r0 = F(s106) * F(s9); precise float r1 = r0 + (-F(s9)); v6 = U(r1); }
	// 44: v_mad_f32 v5, vcc_lo, s10, -s10
	if (ex) { precise float r0 = F(s106) * F(s10); precise float r1 = r0 + (-F(s10)); v5 = U(r1); }
	// 45: v_mad_f32 v11, v15, v9, s8
	if (ex) { precise float r0 = F(v15) * F(v9); precise float r1 = r0 + F(s8); v11 = U(r1); }
	// 46: v_mad_f32 v13, v15, v6, s9
	if (ex) { precise float r0 = F(v15) * F(v6); precise float r1 = r0 + F(s9); v13 = U(r1); }
	// 47: v_mad_f32 v14, v15, v5, s10
	if (ex) { precise float r0 = F(v15) * F(v5); precise float r1 = r0 + F(s10); v14 = U(r1); }
	ex = m16; // 48: s_mov_b64 exec, s[16:17]
	if (ex) v30 = imov(1, 2, 2); // 50: v_interp_mov_f32_e32 v30, p0, attr1.z
	if (ex) v32 = imov(1, 2, 0); // 51: v_interp_mov_f32_e32 v32, p10, attr1.z
	if (ex) v10 = imov(1, 3, 2); // 52: v_interp_mov_f32_e32 v10, p0, attr1.w
	if (ex) v19 = imov(1, 3, 0); // 53: v_interp_mov_f32_e32 v19, p10, attr1.w
	if (ex) v31 = imov(1, 2, 1); // 54: v_interp_mov_f32_e32 v31, p20, attr1.z
	if (ex) v18 = imov(1, 3, 1); // 55: v_interp_mov_f32_e32 v18, p20, attr1.w
	// 56: v_fma_mix_f32 v9, 1.0, v32, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v30 >> 16u)))); v9 = U(r0); }
	// 58: v_fma_mix_f32 v12, 1.0, v19, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v10))); v12 = U(r0); }
	// 59: v_fma_mix_f32 v5, 1.0, v31, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v30 >> 16u)))); v5 = U(r0); }
	// 60: v_fma_mix_f32 v6, 1.0, v18, -v10 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v10))); v6 = U(r0); }
	// 61: v_fma_mix_f32 v9, v0, v9, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v30 >> 16u))); v9 = U(r0); }
	// 62: s_load_dwordx2 s[18:19], s[20:21], 0xc8
	s18 = ubo(6);
	s19 = ubo(7);
	// 63: v_fma_mix_f32 v12, v0, v12, v10 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v10)); v12 = U(r0); }
	// 64: s_load_dword vcc_lo, s[20:21], 0xb8
	s106 = ubo(8);
	// 66: v_rcp_f32_e32 v20, vcc_lo
	if (ex) { v20 = U((1.0 / flush(F(s106)))); }
	// 67: v_mad_f32 v5, v1, v5, v9
	if (ex) { precise float r0 = F(v1) * F(v5); precise float r1 = r0 + F(v9); v5 = U(r1); }
	s107 = 0x3d4ccccdu; // 68: s_mov_b32 vcc_hi, 0x3d4ccccd
	// 69: v_mad_f32 v6, v1, v6, v12
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v12); v6 = U(r1); }
	// 70: v_max_f32_sdwa v21, vcc_hi, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = U(fmax_e(F(s107), F(s18))); }
	// 71: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 72: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 73: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 74: image_sample v22, v[5:6], s[0:7], s[12:15] dmask:0x8 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v5), F(v6))); if (ex) { v22 = U(r[3]); } }
	// 75: v_rcp_f32_e32 v21, v21
	if (ex) { v21 = U((1.0 / flush(F(v21)))); }
	m106 = m16; // 76: s_mov_b64 vcc, s[16:17]
	// 78: v_mad_f32 v22, 2.0, s19, v22
	if (ex) { precise float r0 = F(0x40000000u) * F(s19); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 79: v_add_f32_e32 v22, -1.0, v22
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v22)); v22 = U(r0); }
	// 80: v_mul_f32_sdwa v20, v20, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v20), F(v22)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 81: v_add_f32_e32 v20, s18, v20
	if (ex) { float r0 = esc_fadd(F(s18), F(v20)); v20 = U(r0); }
	// 82: v_add_f32_sdwa v20, -1.0, v20 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v20)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 83: v_mul_f32_e32 v20, v21, v20
	if (ex) { float r0 = esc_fmul(F(v21), F(v20)); v20 = U(r0); }
	ex = ex && (F(s30) < F(v20)); // 84: v_cmpx_lt_f32_e32 s30, v20
	// 86: s_load_dwordx4 s[0:3], s[20:21], 0xa0
	s0 = ubo(9);
	s1 = ubo(10);
	s2 = ubo(11);
	// 88: v_mov_b32_e32 v9, s0
	if (ex) { v9 = s0; }
	// 89: v_mov_b32_e32 v12, s1
	if (ex) { v12 = s1; }
	// 90: v_mov_b32_e32 v16, s2
	if (ex) { v16 = s2; }
	ex = m106; // 91: s_mov_b64 exec, vcc
	// 93: v_fma_mix_f32 v24, 1.0, v19, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v10 >> 16u)))); v24 = U(r0); }
	if (ex) v21 = imov(3, 0, 2); // 94: v_interp_mov_f32_e32 v21, p0, attr3.x
	if (ex) v22 = imov(3, 0, 0); // 95: v_interp_mov_f32_e32 v22, p10, attr3.x
	// 96: v_fma_mix_f32 v19, 1.0, v18, -v10 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v10 >> 16u)))); v19 = U(r0); }
	if (ex) v23 = imov(3, 0, 1); // 97: v_interp_mov_f32_e32 v23, p20, attr3.x
	m106 = ex && !(F(v20) <= F(s30)); // 98: v_cmp_nle_f32_sdwa vcc, v20, s30 src0_sel:DWORD src1_sel:DWORD
	if (ex) v18 = imov(2, 0, 2); // 99: v_interp_mov_f32_e32 v18, p0, attr2.x
	// 100: v_fma_mix_f32 v26, v0, v24, v10 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v10 >> 16u))); v26 = U(r0); }
	// 101: v_fma_mix_f32 v24, 1.0, v22, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v21 >> 16u)))); v24 = U(r0); }
	// 102: v_fma_mix_f32 v25, 1.0, v22, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v21))); v25 = U(r0); }
	// 103: v_fma_mix_f32 v22, 1.0, v23, -v21 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v23), (-f16tof32(v21))); v22 = U(r0); }
	// 104: v_fma_mix_f32 v23, 1.0, v23, -v21 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v23 >> 16u)), (-f16tof32((v21 >> 16u)))); v23 = U(r0); }
	// 105: v_mac_f32_e32 v26, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 106: v_fma_mix_f32 v19, v0, v24, v21 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32((v21 >> 16u))); v19 = U(r0); }
	// 107: v_sub_nc_u32_e32 v24, 0, v18
	if (ex) { v24 = (0x00000000u - v18); }
	// 108: v_fma_mix_f32 v25, v0, v25, v21 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v25), f16tof32(v21)); v25 = U(r0); }
	// 109: v_fma_mix_f32 v21, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v21 = U(r0); }
	// 110: v_cndmask_b32_e32 v10, 0, v20, vcc
	if (ex) { v10 = (m106 ? v20 : 0x00000000u); }
	m106 = ex && (0x00000000u != v4); // 111: v_cmp_ne_u32_e32 vcc, 0, v4
	// 112: v_mac_f32_e32 v19, v23, v1
	if (ex) { precise float r0 = F(v23) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	if (ex) v4 = imov(3, 1, 1); // 113: v_interp_mov_f32_e32 v4, p20, attr3.y
	// 114: v_mac_f32_e32 v25, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 115: v_fma_mix_f32 v20, 1.0, v17, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v7))); v20 = U(r0); }
	// 116: v_cndmask_b32_sdwa v27, -v26, v26, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? v26 : U((-F(v26)))); }
	// 117: v_cndmask_b32_sdwa v26, -v19, v19, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v26 = (m106 ? v19 : U((-F(v19)))); }
	if (ex) v19 = imov(3, 1, 0); // 118: v_interp_mov_f32_e32 v19, p10, attr3.y
	// 119: v_cndmask_b32_sdwa v28, -v25, v25, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v28 = (m106 ? v25 : U((-F(v25)))); }
	// 120: v_fma_mix_f32 v20, v0, v20, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v20), f16tof32(v7)); v20 = U(r0); }
	// 122: image_sample v[7:8], v[5:6], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v5), F(v6))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); } }
	// 123: v_cndmask_b32_e32 v17, v24, v18, vcc
	if (ex) { v17 = (m106 ? v18 : v24); }
	// 124: s_load_dword vcc_lo, s[20:21], 0x12c
	s106 = ubo(12);
	if (ex) v18 = imov(3, 1, 2); // 125: v_interp_mov_f32_e32 v18, p0, attr3.y
	// 127: v_rcp_f32_e32 v22, vcc_lo
	if (ex) { v22 = U((1.0 / flush(F(s106)))); }
	// 128: s_load_dwordx2 vcc, s[20:21], 0x140
	s106 = ubo(13);
	s107 = ubo(14);
	// 129: v_mac_f32_e32 v20, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 130: v_cvt_f32_i32_e32 v25, v17
	if (ex) { v25 = U(float(int(v17))); }
	// 131: v_fma_mix_f32 v29, 1.0, v19, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v19 >> 16u)), (-f16tof32((v18 >> 16u)))); v29 = U(r0); }
	// 133: v_mul_f32_sdwa v22, vcc_lo, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v22)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 134: v_fma_mix_f32 v24, 1.0, v19, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v19), (-f16tof32(v18))); v24 = U(r0); }
	// 135: v_fma_mix_f32 v19, 1.0, v4, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v18 >> 16u)))); v19 = U(r0); }
	// 136: v_fma_mix_f32 v21, 1.0, v4, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v18))); v21 = U(r0); }
	// 137: v_mul_f32_e32 v23, v28, v20
	if (ex) { float r0 = esc_fmul(F(v28), F(v20)); v23 = U(r0); }
	// 138: v_mul_f32_e32 v17, vcc_hi, v22
	if (ex) { float r0 = esc_fmul(F(s107), F(v22)); v17 = U(r0); }
	// 139: v_fma_mix_f32 v22, v0, v29, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v18 >> 16u))); v22 = U(r0); }
	// 140: v_fma_mix_f32 v39, v0, v24, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v18)); v39 = U(r0); }
	// 141: v_mov_b32_e32 v4, 0
	if (ex) { v4 = 0x00000000u; }
	// 142: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	m106 = ex && (F(s30) < F(v17)); // 143: v_cmp_lt_f32_e32 vcc, s30, v17
	// 144: v_mac_f32_e32 v22, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 145: v_mac_f32_e32 v39, v21, v1
	if (ex) { precise float r0 = F(v21) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 146: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	s11 = 0x3f800000u; // 147: s_mov_b32 s11, 1.0
	// 148: v_mul_f32_e32 v29, v27, v22
	if (ex) { float r0 = esc_fmul(F(v27), F(v22)); v29 = U(r0); }
	// 149: v_mul_f32_e32 v24, v26, v39
	if (ex) { float r0 = esc_fmul(F(v26), F(v39)); v24 = U(r0); }
	// 150: v_mac_f32_e64 v23, -v26, v22
	if (ex) { precise float r0 = (-F(v26)) * F(v22); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 151: v_mac_f32_e64 v29, -v28, v39
	if (ex) { precise float r0 = (-F(v28)) * F(v39); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 152: v_mac_f32_e64 v24, -v27, v20
	if (ex) { precise float r0 = (-F(v27)) * F(v20); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 153: v_mul_f32_e32 v23, v25, v23
	if (ex) { float r0 = esc_fmul(F(v25), F(v23)); v23 = U(r0); }
	// 154: v_mul_f32_e32 v24, v25, v24
	if (ex) { float r0 = esc_fmul(F(v25), F(v24)); v24 = U(r0); }
	// 155: v_mul_f32_e32 v25, v25, v29
	if (ex) { float r0 = esc_fmul(F(v25), F(v29)); v25 = U(r0); }
	// 157: v_mad_f32 v7, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 158: v_mad_f32 v8, 2.0, v8, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v8); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 159: v_mul_f32_e32 v29, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v29 = U(r0); }
	// 160: v_mac_f32_e32 v29, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 161: v_sub_f32_e32 v33, 1.0, v29
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v29)); v33 = U(r0); }
	// 162: v_max_f32_e32 v33, 0, v33
	if (ex) { v33 = U(fmax_e(F(0x00000000u), F(v33))); }
	// 163: v_add_f32_e32 v34, v33, v29
	if (ex) { float r0 = esc_fadd(F(v33), F(v29)); v34 = U(r0); }
	// 164: v_sqrt_f32_e32 v29, v33
	if (ex) { v29 = U(sqrt(flush(F(v33)))); }
	// 165: v_rsq_f32_e32 v34, v34
	if (ex) { v34 = U(inversesqrt(flush(F(v34)))); }
	// 166: v_mul_f32_e32 v7, v34, v7
	if (ex) { float r0 = esc_fmul(F(v34), F(v7)); v7 = U(r0); }
	// 167: v_mul_f32_e32 v8, v34, v8
	if (ex) { float r0 = esc_fmul(F(v34), F(v8)); v8 = U(r0); }
	// 168: v_mad_f32 v33, v34, v29, v10
	if (ex) { precise float r0 = F(v34) * F(v29); precise float r1 = r0 + F(v10); v33 = U(r1); }
	// 169: v_mul_f32_e32 v29, v34, v29
	if (ex) { float r0 = esc_fmul(F(v34), F(v29)); v29 = U(r0); }
	// 170: v_mac_f32_e64 v7, v10, -v7
	if (ex) { precise float r0 = F(v10) * (-F(v7)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 171: v_mac_f32_e64 v8, v10, -v8
	if (ex) { precise float r0 = F(v10) * (-F(v8)); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 172: v_mac_f32_e64 v33, v10, -v29
	if (ex) { precise float r0 = F(v10) * (-F(v29)); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 173: v_mul_f32_e32 v29, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v29 = U(r0); }
	// 174: v_mac_f32_e32 v29, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 175: v_mac_f32_e32 v29, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 176: v_rsq_f32_e32 v34, v29
	if (ex) { v34 = U(inversesqrt(flush(F(v29)))); }
	// 177: v_mul_f32_e32 v29, v34, v7
	if (ex) { float r0 = esc_fmul(F(v34), F(v7)); v29 = U(r0); }
	// 178: v_mul_f32_e32 v8, v34, v8
	if (ex) { float r0 = esc_fmul(F(v34), F(v8)); v8 = U(r0); }
	// 179: v_mul_f32_e32 v7, v34, v33
	if (ex) { float r0 = esc_fmul(F(v34), F(v33)); v7 = U(r0); }
	bool c179 = subgroupAny(m106); // 180: s_cbranch_vccz 142 (por carril: de la ola, como el emulador)
	if (c179) {
		if (ex) v4 = imov(1, 1, 2); // 181: v_interp_mov_f32_e32 v4, p0, attr1.y
		// 182: s_load_dword vcc_lo, s[22:23], 0x2d8
		s106 = ubo(15);
		// 183: s_load_dwordx2 s[26:27], s[20:21], 0x130
		s26 = ubo(16);
		s27 = ubo(17);
		if (ex) v18 = imov(1, 1, 0); // 184: v_interp_mov_f32_e32 v18, p10, attr1.y
		// 186: v_fma_mix_f32 v19, 1.0, v32, -v30 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v30))); v19 = U(r0); }
		if (ex) v32 = imov(1, 1, 1); // 187: v_interp_mov_f32_e32 v32, p20, attr1.y
		// 188: v_fma_mix_f32 v31, 1.0, v31, -v30 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v30))); v31 = U(r0); }
		// 189: v_fma_mix_f32 v33, 1.0, v18, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v18), (-f16tof32(v4))); v33 = U(r0); }
		// 190: s_load_dwordx2 s[28:29], s[20:21], 0x100
		s28 = ubo(18);
		s29 = ubo(19);
		// 191: v_fma_mix_f32 v34, v0, v19, v30 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v30)); v34 = U(r0); }
		// 192: v_fma_mix_f32 v30, 1.0, v32, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v4))); v30 = U(r0); }
		// 193: v_fma_mix_f32 v19, 1.0, v18, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v18 >> 16u)), (-f16tof32((v4 >> 16u)))); v19 = U(r0); }
		// 194: v_fma_mix_f32 v18, 1.0, v32, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v4 >> 16u)))); v18 = U(r0); }
		// 195: v_fma_mix_f32 v32, v0, v33, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v4)); v32 = U(r0); }
		// 196: v_mac_f32_e32 v34, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 197: s_load_dwordx4 s[16:19], s[20:21], 0xf0
		s16 = ubo(20);
		s17 = ubo(21);
		s18 = ubo(22);
		// 198: v_fma_mix_f32 v19, v0, v19, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v4 >> 16u))); v19 = U(r0); }
		// 199: s_load_dword s11, s[20:21], 0x120
		s11 = ubo(23);
		// 200: v_mac_f32_e32 v32, v30, v1
		if (ex) { precise float r0 = F(v30) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 202: v_add_f32_e32 v31, vcc_lo, v34
		if (ex) { float r0 = esc_fadd(F(s106), F(v34)); v31 = U(r0); }
		// 203: v_mac_f32_e32 v19, v18, v1
		if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
		// 204: v_sub_f32_e32 v30, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v30 = U(r0); }
		// 205: s_load_dword vcc_lo, s[22:23], 0x300
		s106 = ubo(24);
		// 207: v_mad_f32 v4, vcc_lo, s26, v5
		if (ex) { precise float r0 = F(s106) * F(s26); precise float r1 = r0 + F(v5); v4 = U(r1); }
		// 208: v_mad_f32 v5, vcc_lo, s27, v6
		if (ex) { precise float r0 = F(s106) * F(s27); precise float r1 = r0 + F(v6); v5 = U(r1); }
		// 209: s_load_dwordx2 vcc, s[22:23], 0x2d0
		s106 = ubo(25);
		s107 = ubo(26);
		// 211: v_add_f32_e32 v6, vcc_lo, v32
		if (ex) { float r0 = esc_fadd(F(s106), F(v32)); v6 = U(r0); }
		// 212: v_add_f32_e32 v18, vcc_hi, v19
		if (ex) { float r0 = esc_fadd(F(s107), F(v19)); v18 = U(r0); }
		// 213: image_sample v[4:5], v[4:5], s[0:7], s[12:15] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx3, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 214: v_sub_f32_e32 v31, vcc_lo, v6
		if (ex) { float r0 = esc_fsub(F(s106), F(v6)); v31 = U(r0); }
		// 215: v_sub_f32_e32 v32, vcc_hi, v18
		if (ex) { float r0 = esc_fsub(F(s107), F(v18)); v32 = U(r0); }
		// 216: s_load_dwordx2 vcc, s[20:21], 0x110
		s106 = ubo(27);
		s107 = ubo(28);
		// 218: v_mul_f32_e32 v34, vcc_lo, v7
		if (ex) { float r0 = esc_fmul(F(s106), F(v7)); v34 = U(r0); }
		// 219: s_load_dword vcc_lo, s[20:21], 0x108
		s106 = ubo(29);
		// 220: v_mul_f32_e32 v18, v31, v31
		if (ex) { float r0 = esc_fmul(F(v31), F(v31)); v18 = U(r0); }
		// 222: v_sub_f32_sdwa v6, vcc_lo, s29 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s29)); v6 = U(r0); }
		// 223: s_load_dword vcc_lo, s[22:23], 0x970
		s106 = ubo(30);
		// 224: v_mac_f32_e32 v18, v32, v32
		if (ex) { precise float r0 = F(v32) * F(v32); precise float r1 = r0 + F(v18); v18 = U(r1); }
		// 225: v_rcp_f32_e32 v19, v6
		if (ex) { v19 = U((1.0 / flush(F(v6)))); }
		// 227: v_mul_f32_sdwa v6, vcc_lo, s16 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s16)); v6 = U(r0); }
		// 228: v_mac_f32_e32 v18, v30, v30
		if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v18); v18 = U(r1); }
		// 229: v_rsq_f32_e32 v35, v18
		if (ex) { v35 = U(inversesqrt(flush(F(v18)))); }
		// 230: v_mul_f32_sdwa v18, vcc_lo, s17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s17)); v18 = U(r0); }
		// 231: v_mul_f32_e32 v33, v35, v31
		if (ex) { float r0 = esc_fmul(F(v35), F(v31)); v33 = U(r0); }
		// 232: v_mul_f32_e32 v31, v35, v32
		if (ex) { float r0 = esc_fmul(F(v35), F(v32)); v31 = U(r0); }
		// 233: v_mul_f32_e32 v32, v35, v30
		if (ex) { float r0 = esc_fmul(F(v35), F(v30)); v32 = U(r0); }
		// 234: v_mul_f32_sdwa v30, vcc_lo, s18 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s18)); v30 = U(r0); }
		// 236: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 237: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 238: v_mul_f32_e32 v35, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v35 = U(r0); }
		// 239: v_mac_f32_e32 v35, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 240: v_sub_f32_e32 v35, 1.0, v35
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v35)); v35 = U(r0); }
		// 241: v_max_f32_e32 v35, 0, v35
		if (ex) { v35 = U(fmax_e(F(0x00000000u), F(v35))); }
		// 242: v_sqrt_f32_e32 v35, v35
		if (ex) { v35 = U(sqrt(flush(F(v35)))); }
		// 243: v_mul_f32_e32 v37, v35, v29
		if (ex) { float r0 = esc_fmul(F(v35), F(v29)); v37 = U(r0); }
		// 244: v_mul_f32_e32 v38, v35, v8
		if (ex) { float r0 = esc_fmul(F(v35), F(v8)); v38 = U(r0); }
		// 245: v_madak_f32 v35, v35, v7, 0x358637bd
		if (ex) { precise float r0 = F(v35) * F(v7); precise float r1 = r0 + F(0x358637bdu); v35 = U(r1); }
		// 246: v_mac_f32_e32 v37, v4, v34
		if (ex) { precise float r0 = F(v4) * F(v34); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 247: v_mac_f32_e32 v38, v5, v34
		if (ex) { precise float r0 = F(v5) * F(v34); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 248: v_mul_f32_e32 v5, v37, v37
		if (ex) { float r0 = esc_fmul(F(v37), F(v37)); v5 = U(r0); }
		// 249: v_mac_f32_e32 v5, v38, v38
		if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 250: v_mac_f32_e32 v5, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 251: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 252: v_mad_f32 v36, v35, v5, -1.0
		if (ex) { precise float r0 = F(v35) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
		// 253: v_mul_f32_e32 v35, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v35 = U(r0); }
		// 254: v_mad_f32 v5, vcc_hi, v36, 1.0
		if (ex) { precise float r0 = F(s107) * F(v36); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 255: v_mul_f32_e32 v34, v35, v38
		if (ex) { float r0 = esc_fmul(F(v35), F(v38)); v34 = U(r0); }
		// 256: v_mul_f32_e32 v35, v35, v37
		if (ex) { float r0 = esc_fmul(F(v35), F(v37)); v35 = U(r0); }
		// 257: v_mul_f32_e32 v36, v22, v35
		if (ex) { float r0 = esc_fmul(F(v22), F(v35)); v36 = U(r0); }
		// 258: v_mul_f32_e32 v4, v20, v35
		if (ex) { float r0 = esc_fmul(F(v20), F(v35)); v4 = U(r0); }
		// 259: v_mul_f32_e32 v35, v39, v35
		if (ex) { float r0 = esc_fmul(F(v39), F(v35)); v35 = U(r0); }
		// 260: v_mac_f32_e32 v36, v34, v24
		if (ex) { precise float r0 = F(v34) * F(v24); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 261: v_mac_f32_e32 v4, v34, v25
		if (ex) { precise float r0 = F(v34) * F(v25); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 262: v_mac_f32_e32 v35, v34, v23
		if (ex) { precise float r0 = F(v34) * F(v23); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 263: v_mac_f32_e32 v36, v5, v28
		if (ex) { precise float r0 = F(v5) * F(v28); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 264: v_mac_f32_e32 v4, v5, v26
		if (ex) { precise float r0 = F(v5) * F(v26); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 265: v_mac_f32_e32 v35, v5, v27
		if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 266: v_mul_f32_e32 v5, v35, v35
		if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v5 = U(r0); }
		// 267: v_mul_f32_e32 v33, v35, v33
		if (ex) { float r0 = esc_fmul(F(v35), F(v33)); v33 = U(r0); }
		// 268: v_mac_f32_e32 v5, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 269: v_mac_f32_e32 v33, v31, v36
		if (ex) { precise float r0 = F(v31) * F(v36); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 270: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 271: v_mac_f32_e32 v33, v32, v4
		if (ex) { precise float r0 = F(v32) * F(v4); precise float r1 = r0 + F(v33); v33 = U(r1); }
		// 272: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 273: v_mul_f32_e32 v4, v5, v33
		if (ex) { float r0 = esc_fmul(F(v5), F(v33)); v4 = U(r0); }
		// 274: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 275: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 276: v_mul_f32_e32 v4, s28, v4
		if (ex) { float r0 = esc_fmul(F(s28), F(v4)); v4 = U(r0); }
		// 277: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 278: v_add_f32_sdwa v4, -s29, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s29)), (-F(v4))); v4 = U(r0); }
		// 279: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 280: v_mul_f32_sdwa v5, v19, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v19), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 281: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 282: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 283: v_mul_f32_e32 v5, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v5 = U(r0); }
		// 284: v_mul_f32_e32 v4, v6, v5
		if (ex) { float r0 = esc_fmul(F(v6), F(v5)); v4 = U(r0); }
		// 285: v_mul_f32_e32 v19, v18, v5
		if (ex) { float r0 = esc_fmul(F(v18), F(v5)); v19 = U(r0); }
		// 286: v_mul_f32_e32 v18, v30, v5
		if (ex) { float r0 = esc_fmul(F(v30), F(v5)); v18 = U(r0); }
	}
	// 287: v_mul_f32_e32 v30, v39, v29
	if (ex) { float r0 = esc_fmul(F(v39), F(v29)); v30 = U(r0); }
	// 288: v_mul_f32_e32 v5, v22, v29
	if (ex) { float r0 = esc_fmul(F(v22), F(v29)); v5 = U(r0); }
	// 289: v_mul_f32_e32 v29, v20, v29
	if (ex) { float r0 = esc_fmul(F(v20), F(v29)); v29 = U(r0); }
	m0 = ex; // 290: s_mov_b64 s[0:1], exec
	// 291: v_mac_f32_e32 v30, v8, v23
	if (ex) { precise float r0 = F(v8) * F(v23); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 292: v_mac_f32_e32 v5, v8, v24
	if (ex) { precise float r0 = F(v8) * F(v24); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 293: v_mac_f32_e32 v29, v8, v25
	if (ex) { precise float r0 = F(v8) * F(v25); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 294: v_mac_f32_e32 v30, v7, v27
	if (ex) { precise float r0 = F(v7) * F(v27); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 295: v_mac_f32_e32 v5, v7, v28
	if (ex) { precise float r0 = F(v7) * F(v28); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 296: v_mac_f32_e32 v29, v7, v26
	if (ex) { precise float r0 = F(v7) * F(v26); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 297: v_mul_f32_e32 v7, v30, v30
	if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v7 = U(r0); }
	// 298: v_mac_f32_e32 v7, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 299: v_mac_f32_e32 v7, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 300: v_rsq_f32_e32 v28, v7
	if (ex) { v28 = U(inversesqrt(flush(F(v7)))); }
	// 301: v_mul_f32_e32 v7, v28, v30
	if (ex) { float r0 = esc_fmul(F(v28), F(v30)); v7 = U(r0); }
	// 302: v_mul_f32_e32 v8, v28, v29
	if (ex) { float r0 = esc_fmul(F(v28), F(v29)); v8 = U(r0); }
	// 303: v_mul_f32_e32 v26, v28, v5
	if (ex) { float r0 = esc_fmul(F(v28), F(v5)); v26 = U(r0); }
	// 304: v_mad_f32 v5, |v28|, |v5|, |v7|
	if (ex) { precise float r0 = abs(F(v28)) * abs(F(v5)); precise float r1 = r0 + abs(F(v7)); v5 = U(r1); }
	// 305: v_mac_f32_e64 v5, |v29|, |v28|
	if (ex) { precise float r0 = abs(F(v29)) * abs(F(v28)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 306: v_rcp_f32_e32 v5, v5
	if (ex) { v5 = U((1.0 / flush(F(v5)))); }
	// 307: v_mul_f32_e32 v28, v5, v8
	if (ex) { float r0 = esc_fmul(F(v5), F(v8)); v28 = U(r0); }
	// 308: v_mul_f32_e32 v27, v5, v7
	if (ex) { float r0 = esc_fmul(F(v5), F(v7)); v27 = U(r0); }
	// 309: v_mul_f32_e32 v6, v5, v26
	if (ex) { float r0 = esc_fmul(F(v5), F(v26)); v6 = U(r0); }
	// 310: v_mov_b32_e32 v5, v27
	if (ex) { v5 = v27; }
	ex = ex && !(F(v28) >= F(0x00000000u)); // 311: v_cmpx_nge_f32_sdwa v28, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v27)); // 313: v_cmp_le_f32_e32 vcc, 0, v27
	// 314: v_add_f32_sdwa v5, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v5 = U(r0); }
	// 315: v_add_f32_sdwa v27, -1.0, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v27))); v27 = U(r0); }
	// 316: v_cndmask_b32_sdwa v5, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 317: v_cmp_le_f32_e32 vcc, 0, v6
	// 318: v_cndmask_b32_sdwa v6, v27, -v27, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v27))) : v27); }
	ex = m0; // 319: s_mov_b64 exec, s[0:1]
	// 320: v_mul_f32_e32 v29, v24, v8
	if (ex) { float r0 = esc_fmul(F(v24), F(v8)); v29 = U(r0); }
	// 321: v_mul_f32_e32 v27, v25, v7
	if (ex) { float r0 = esc_fmul(F(v25), F(v7)); v27 = U(r0); }
	// 322: v_mul_f32_sdwa v28, -v23, v26 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v23)), F(v26)); v28 = U(r0); }
	// 323: v_mac_f32_e64 v29, v26, -v25
	if (ex) { precise float r0 = F(v26) * (-F(v25)); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 324: v_mac_f32_e64 v27, v8, -v23
	if (ex) { precise float r0 = F(v8) * (-F(v23)); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 325: v_mac_f32_e32 v28, v7, v24
	if (ex) { precise float r0 = F(v7) * F(v24); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 326: v_mul_f32_e32 v21, v39, v29
	if (ex) { float r0 = esc_fmul(F(v39), F(v29)); v21 = U(r0); }
	// 327: v_mul_f32_e32 v20, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v20 = U(r0); }
	// 328: v_mac_f32_e32 v21, v27, v22
	if (ex) { precise float r0 = F(v27) * F(v22); precise float r1 = r0 + F(v21); v21 = U(r1); }
	m106 = ex && (F(v21) >= F(v20)); // 329: v_cmp_ge_f32_e32 vcc, v21, v20
	// 330: v_cndmask_b32_sdwa v20, -v24, v24, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? v24 : U((-F(v24)))); }
	// 331: v_cndmask_b32_sdwa v21, -v25, v25, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? v25 : U((-F(v25)))); }
	// 332: v_cndmask_b32_sdwa v23, -v23, v23, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v23 = (m106 ? v23 : U((-F(v23)))); }
	// 333: v_mul_f32_e32 v25, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v25 = U(r0); }
	// 334: v_mul_f32_e32 v24, v7, v21
	if (ex) { float r0 = esc_fmul(F(v7), F(v21)); v24 = U(r0); }
	// 335: v_mul_f32_e32 v22, v26, v23
	if (ex) { float r0 = esc_fmul(F(v26), F(v23)); v22 = U(r0); }
	// 336: v_mac_f32_e64 v25, v26, -v21
	if (ex) { precise float r0 = F(v26) * (-F(v21)); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 337: v_mac_f32_e64 v24, v8, -v23
	if (ex) { precise float r0 = F(v8) * (-F(v23)); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 338: v_mac_f32_e64 v22, v7, -v20
	if (ex) { precise float r0 = F(v7) * (-F(v20)); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 339: v_mul_f32_e32 v7, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v7 = U(r0); }
	// 340: v_mac_f32_e32 v7, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 341: v_mac_f32_e32 v7, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 342: v_rsq_f32_e32 v23, v7
	if (ex) { v23 = U(inversesqrt(flush(F(v7)))); }
	// 343: v_mul_f32_e32 v20, v23, v25
	if (ex) { float r0 = esc_fmul(F(v23), F(v25)); v20 = U(r0); }
	// 344: v_mul_f32_e32 v7, v23, v24
	if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v7 = U(r0); }
	// 345: v_mul_f32_e32 v8, v23, v22
	if (ex) { float r0 = esc_fmul(F(v23), F(v22)); v8 = U(r0); }
	// 346: v_mul_f32_e32 v21, v20, v20
	if (ex) { float r0 = esc_fmul(F(v20), F(v20)); v21 = U(r0); }
	// 347: v_mac_f32_e32 v21, v7, v7
	if (ex) { precise float r0 = F(v7) * F(v7); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 348: v_mac_f32_e32 v21, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 349: v_rsq_f32_e32 v23, v21
	if (ex) { v23 = U(inversesqrt(flush(F(v21)))); }
	// 350: v_mul_f32_e32 v22, v23, v20
	if (ex) { float r0 = esc_fmul(F(v23), F(v20)); v22 = U(r0); }
	// 351: v_mul_f32_e32 v21, v23, v8
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); v21 = U(r0); }
	// 352: v_mul_f32_e32 v20, v23, v7
	if (ex) { float r0 = esc_fmul(F(v23), F(v7)); v20 = U(r0); }
	// 353: v_mad_f32 v7, |v23|, |v7|, |v22|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v7)); precise float r1 = r0 + abs(F(v22)); v7 = U(r1); }
	// 354: v_mac_f32_e64 v7, |v8|, |v23|
	if (ex) { precise float r0 = abs(F(v8)) * abs(F(v23)); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 355: v_rcp_f32_e32 v8, v7
	if (ex) { v8 = U((1.0 / flush(F(v7)))); }
	// 356: v_mul_f32_e32 v21, v8, v21
	if (ex) { float r0 = esc_fmul(F(v8), F(v21)); v21 = U(r0); }
	// 357: v_mul_f32_e32 v7, v8, v22
	if (ex) { float r0 = esc_fmul(F(v8), F(v22)); v7 = U(r0); }
	// 358: v_mul_f32_e32 v20, v8, v20
	if (ex) { float r0 = esc_fmul(F(v8), F(v20)); v20 = U(r0); }
	// 359: v_mov_b32_e32 v8, v7
	if (ex) { v8 = v7; }
	ex = ex && !(F(v21) >= F(0x00000000u)); // 360: v_cmpx_nge_f32_sdwa v21, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 362: v_cmp_le_f32_e32 vcc, 0, v7
	// 363: v_add_f32_sdwa v8, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v8 = U(r0); }
	// 364: v_add_f32_sdwa v7, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v7 = U(r0); }
	// 365: v_cndmask_b32_sdwa v8, v8, -v8, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v8))) : v8); }
	m106 = ex && (F(0x00000000u) <= F(v20)); // 366: v_cmp_le_f32_e32 vcc, 0, v20
	// 367: v_cndmask_b32_sdwa v20, v7, -v7, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? U((-F(v7))) : v7); }
	ex = m0; // 368: s_mov_b64 exec, s[0:1]
	// 369: s_load_dwordx2 s[0:1], s[20:21], 0x7c
	s0 = ubo(31);
	s1 = ubo(32);
	m106 = ex && !(F(v15) <= F(s30)); // 370: v_cmp_nle_f32_sdwa vcc, v15, s30 src0_sel:DWORD src1_sel:DWORD
	// 371: v_subrev_f32_e32 v14, s10, v14
	if (ex) { float r0 = esc_fsub(F(v14), F(s10)); v14 = U(r0); }
	// 372: v_subrev_f32_e32 v13, s9, v13
	if (ex) { float r0 = esc_fsub(F(v13), F(s9)); v13 = U(r0); }
	// 373: v_fma_f32 v22, 0.5, v20, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v20), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 375: v_fma_f32 v20, 0.5, s0, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(s0), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 376: v_cndmask_b32_e32 v7, 0, v15, vcc
	if (ex) { v7 = (m106 ? v15 : 0x00000000u); }
	// 377: v_fma_f32 v21, 0.5, s1, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(s1), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 378: v_subrev_f32_e32 v11, s8, v11
	if (ex) { float r0 = esc_fsub(F(v11), F(s8)); v11 = U(r0); }
	// 379: s_load_dwordx2 s[2:3], s[20:21], 0x20
	s2 = ubo(33);
	s3 = ubo(34);
	// 380: v_mad_f32 v23, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 381: v_mad_f32 v24, v7, v14, s10
	if (ex) { precise float r0 = F(v7) * F(v14); precise float r1 = r0 + F(s10); v24 = U(r1); }
	// 382: v_mad_f32 v13, v7, v13, s9
	if (ex) { precise float r0 = F(v7) * F(v13); precise float r1 = r0 + F(s9); v13 = U(r1); }
	m106 = ex && !(F(v17) <= F(s30)); // 383: v_cmp_nle_f32_sdwa vcc, v17, s30 src0_sel:DWORD src1_sel:DWORD
	// 384: v_mad_f32 v14, 0x437f0000, v22, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 385: v_fma_f32 v15, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 386: v_cvt_u32_f32_e32 v8, v23
	if (ex) { v8 = cvt_u32(F(v23)); }
	// 387: v_sub_f32_e32 v23, v16, v24
	if (ex) { float r0 = esc_fsub(F(v16), F(v24)); v23 = U(r0); }
	// 388: v_mad_f32 v21, 0x41700000, v21, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 390: v_mul_f32_sdwa v16, 2.0, s2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s2)); v16 = U(r0); }
	// 391: v_sub_f32_e32 v12, v12, v13
	if (ex) { float r0 = esc_fsub(F(v12), F(v13)); v12 = U(r0); }
	// 392: v_lshl_or_b32 v22, v8, 4, 8
	if (ex) { v22 = ((v8 << (0x00000004u & 31u)) | 0x00000008u); }
	// 393: v_mad_f32 v27, v7, v11, s8
	if (ex) { precise float r0 = F(v7) * F(v11); precise float r1 = r0 + F(s8); v27 = U(r1); }
	// 394: v_mac_f32_e32 v24, v23, v10
	if (ex) { precise float r0 = F(v23) * F(v10); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 395: v_cndmask_b32_e32 v7, 0, v17, vcc
	if (ex) { v7 = (m106 ? v17 : 0x00000000u); }
	// 396: v_interp_p1_f32_e32 v11, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 397: v_cvt_u32_f32_sdwa v17, v14 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v17 = (v17 & 0xff00ffffu) | ((cvt_u32(F(v14)) & 0xffu) << 16u); }
	// 398: v_mad_f32 v20, 0x437f0000, v15, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 399: v_max_f32_sdwa v14, 0, s3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s3)), 0.0, 1.0); v14 = U(cl); }
	// 400: v_and_b32_e32 v15, 0xfffff0ff, v22
	if (ex) { v15 = (0xfffff0ffu & v22); }
	// 401: v_cvt_u32_f32_e32 v21, v21
	if (ex) { v21 = cvt_u32(F(v21)); }
	// 402: v_med3_f32 v22, 1.0, v16, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v16), F(0x00000000u)), 0.0, 1.0); v22 = U(cl); }
	// 403: v_fma_f32 v23, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 404: v_log_f32_sdwa v24, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v24 = U(log2(flush(abs(F(v24))))); }
	// 405: v_add_f32_sdwa v16, -1.0, s11 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s11)); v16 = U(r0); }
	// 406: v_sub_f32_e32 v25, v9, v27
	if (ex) { float r0 = esc_fsub(F(v9), F(v27)); v25 = U(r0); }
	// 407: v_mac_f32_e32 v13, v12, v10
	if (ex) { precise float r0 = F(v12) * F(v10); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v11 = iattr(0, 2); // 408: v_interp_p2_f32_e32 v11, v1, attr0.z
	// 409: v_interp_p1_f32_e32 v6, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 410: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 411: v_lshlrev_b32_sdwa v17, 8, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v17 = (((v17 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 412: v_cvt_u32_f32_e32 v20, v20
	if (ex) { v20 = cvt_u32(F(v20)); }
	// 413: v_mad_f32 v26, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 414: v_lshl_or_b32 v15, v21, 8, v15
	if (ex) { v15 = ((v21 << (0x00000008u & 31u)) | v15); }
	// 415: v_mad_f32 v21, 0x41700000, v22, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 416: v_mad_f32 v14, 0x457ff000, v23, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 417: v_mul_f32_e32 v9, 0x3ee8ba2e, v24
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v24)); v9 = U(r0); }
	// 418: v_mad_f32 v12, v7, v16, 1.0
	if (ex) { precise float r0 = F(v7) * F(v16); precise float r1 = r0 + F(0x3f800000u); v12 = U(r1); }
	// 419: v_log_f32_sdwa v13, |v13| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v13 = U(log2(flush(abs(F(v13))))); }
	// 420: v_mac_f32_e32 v27, v25, v10
	if (ex) { precise float r0 = F(v25) * F(v10); precise float r1 = r0 + F(v27); v27 = U(r1); }
	s4 = 0x3e800000u; // 421: s_mov_b32 s4, 0x3e800000
	// 422: s_load_dword vcc_lo, s[20:21], 0x28
	s106 = ubo(35);
	// 423: s_load_dwordx4 s[8:11], s[20:21], 0x60
	s8 = ubo(36);
	s9 = ubo(37);
	s10 = ubo(38);
	s11 = ubo(39);
	// 424: v_rcp_f32_e32 v8, v11
	if (ex) { v8 = U((1.0 / flush(F(v11)))); }
	if (ex) v6 = iattr(0, 1); // 425: v_interp_p2_f32_e32 v6, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 426: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 427: v_and_or_b32 v20, 0xff, v20, v17
	if (ex) { v20 = ((0x000000ffu & v20) | v17); }
	// 428: v_cvt_u32_f32_e32 v25, v26
	if (ex) { v25 = cvt_u32(F(v26)); }
	// 430: v_max_f32_sdwa v23, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v23 = U(cl); }
	// 431: v_and_b32_e32 v24, 0xff000ff8, v15
	if (ex) { v24 = (0xff000ff8u & v15); }
	// 432: v_cvt_u32_f32_e32 v26, v21
	if (ex) { v26 = cvt_u32(F(v21)); }
	// 433: v_mul_f32_sdwa v17, s4, s8 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s4), F(s8)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 434: v_cvt_u32_f32_e32 v21, v14
	if (ex) { v21 = cvt_u32(F(v14)); }
	// 435: v_fma_f32 v22, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v22 = U(cl); }
	// 436: v_exp_f32_e32 v5, v9
	if (ex) { v5 = U(exp2(flush(F(v9)))); }
	// 437: v_mul_f32_e32 v10, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v10 = U(r0); }
	// 438: v_mul_f32_e32 v11, 0x3ee8ba2e, v13
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v13)); v11 = U(r0); }
	// 439: v_log_f32_sdwa v12, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v27))))); }
	// 440: s_load_dwordx2 vcc, s[20:21], 0x70
	s106 = ubo(40);
	s107 = ubo(41);
	// 441: v_mul_f32_e32 v1, v8, v6
	if (ex) { float r0 = esc_fmul(F(v8), F(v6)); v1 = U(r0); }
	// 442: v_mul_f32_e32 v6, v8, v0
	if (ex) { float r0 = esc_fmul(F(v8), F(v0)); v6 = U(r0); }
	// 443: v_lshl_or_b32 v14, v25, 16, v20
	if (ex) { v14 = ((v25 << (0x00000010u & 31u)) | v20); }
	// 444: v_mad_f32 v15, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 446: v_sub_f32_sdwa v20, s11, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s11), F(s107)); v20 = U(r0); }
	// 447: v_lshl_or_b32 v16, v26, 12, v24
	if (ex) { v16 = ((v26 << (0x0000000cu & 31u)) | v24); }
	// 448: v_mad_f32 v17, 0x41700000, v17, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 449: v_and_b32_e32 v8, 0xfff, v21
	if (ex) { v8 = (0x00000fffu & v21); }
	// 450: v_mad_f32 v9, 0x457ff000, v22, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v22); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 451: v_sub_f32_sdwa v0, s10, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s10), F(s106)); v0 = U(r0); }
	// 452: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 453: v_cvt_pk_u8_f32 v10, v10, 3, 0
	if (ex) { v10 = cvt_pk_u8(F(v10), 0x00000003u, 0x00000000u); }
	// 454: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 455: v_mul_f32_e32 v12, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v12 = U(r0); }
	// 456: v_mul_f32_e32 v4, v4, v7
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v4 = U(r0); }
	// 457: v_mul_f32_e32 v13, v19, v7
	if (ex) { float r0 = esc_fmul(F(v19), F(v7)); v13 = U(r0); }
	// 458: v_mul_f32_e32 v7, v18, v7
	if (ex) { float r0 = esc_fmul(F(v18), F(v7)); v7 = U(r0); }
	// 459: v_mad_f32 v1, -0.5, v1, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v1); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 460: v_mad_f32 v21, 0.5, v6, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 461: v_and_b32_e32 v14, 0xff0fffff, v14
	if (ex) { v14 = (0xff0fffffu & v14); }
	// 462: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 463: v_mad_f32 v18, 0x3f4ccccd, v20, vcc_hi clamp
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v20); precise float r1 = r0 + F(s107); float cl = clamp(r1, 0.0, 1.0); v18 = U(cl); }
	// 464: v_and_b32_e32 v16, 0xff00fff8, v16
	if (ex) { v16 = (0xff00fff8u & v16); }
	// 465: v_cvt_u32_f32_e32 v19, v17
	if (ex) { v19 = cvt_u32(F(v17)); }
	// 466: v_mul_f32_sdwa v17, s4, s9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s4), F(s9)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 467: v_lshlrev_b32_e32 v8, 12, v8
	if (ex) { v8 = (v8 << (0x0000000cu & 31u)); }
	// 468: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 469: v_mad_f32 v0, 0x3f4ccccd, v0, vcc_lo clamp
	if (ex) { precise float r0 = F(0x3f4ccccdu) * F(v0); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v0 = U(cl); }
	// 470: v_cvt_pk_u8_f32 v5, v5, 2, v10
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v10); }
	// 471: v_mul_f32_e32 v10, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v10 = U(r0); }
	// 472: v_exp_f32_e32 v11, v12
	if (ex) { v11 = U(exp2(flush(F(v12)))); }
	// 473: s_load_dwordx2 vcc, s[22:23], 0x2a8
	s106 = ubo(42);
	s107 = ubo(43);
	// 474: v_mul_f32_e32 v4, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v4 = U(r0); }
	// 475: v_mul_f32_e32 v12, 0x3a83126f, v13
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v13)); v12 = U(r0); }
	// 476: v_mul_f32_e32 v7, 0x3a83126f, v7
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v7)); v7 = U(r0); }
	// 478: v_mad_f32 v1, v3, vcc_hi, -v1
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 479: v_mad_f32 v21, vcc_lo, v2, -v21
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 480: v_lshl_or_b32 v3, v15, 20, v14
	if (ex) { v3 = ((v15 << (0x00000014u & 31u)) | v14); }
	// 481: v_mul_f32_e32 v6, 0x437f0000, v18
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v18)); v6 = U(r0); }
	// 482: v_lshl_or_b32 v13, v19, 20, v16
	if (ex) { v13 = ((v19 << (0x00000014u & 31u)) | v16); }
	// 483: v_mul_f32_e32 v14, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v14 = U(r0); }
	// 484: v_and_or_b32 v8, 0xfff, v9, v8
	if (ex) { v8 = ((0x00000fffu & v9) | v8); }
	// 485: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 486: v_cvt_pk_u8_f32 v5, v10, 1, v5
	if (ex) { v5 = cvt_pk_u8(F(v10), 0x00000001u, v5); }
	// 487: v_mul_f32_e32 v9, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v9 = U(r0); }
	// 488: v_cvt_pkrtz_f16_f32_e32 v4, v4, v12
	if (ex) { v4 = pkrtz(F(v4), F(v12)); }
	// 489: v_cvt_pkrtz_f16_f32_e64 v7, v7, 0
	if (ex) { v7 = pkrtz(F(v7), F(0x00000000u)); }
	// 490: v_cvt_pkrtz_f16_f32_e32 v1, v21, v1
	if (ex) { v1 = pkrtz(F(v21), F(v1)); }
	// 491: v_cvt_pk_u8_f32 v2, v6, 3, v3
	if (ex) { v2 = cvt_pk_u8(F(v6), 0x00000003u, v3); }
	// 492: v_cvt_pk_u8_f32 v3, v14, 3, v13
	if (ex) { v3 = cvt_pk_u8(F(v14), 0x00000003u, v13); }
	// 493: v_cvt_pk_u8_f32 v0, v0, 3, v8
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v8); }
	// 494: v_cvt_pk_u8_f32 v5, v9, 0, v5
	if (ex) { v5 = cvt_pk_u8(F(v9), 0x00000000u, v5); }
	ex = m24; // 495: s_mov_b64 exec, s[24:25]
	if (ex) mrt0 = uvec4(v5, 0u, 0u, 0u); // 496: exp mrt0 v5, off, off, off vm
	if (ex) mrt1 = uvec4(v0, 0u, 0u, 0u); // 497: exp mrt1 v0, off, off, off
	if (ex) mrt2 = uvec4(v3, 0u, 0u, 0u); // 498: exp mrt2 v3, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 499: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v1, 0u, 0u, 0u); // 500: exp mrt4 v1, v1, off, off compr
	if (ex) mrt5 = uvec4(v4, v7, 0u, 0u); // 501: exp mrt5 v4, v4, v7, v7 done compr
}
