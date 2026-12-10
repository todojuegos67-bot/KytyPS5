// GENERADO por tools/rn/escena/gen.py desde a8e4594efb9fe991 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 8: s_load_dwordx2 vcc, s[88:89], 0x9c
	s106 = ubo(0);
	s107 = ubo(1);
	// 12: s_load_dword s93, s[88:89], 0xb8
	s93 = ubo(2);
	// 14: s_load_dword s94, s[88:89], 0x68
	s94 = ubo(3);
	// 15: s_load_dword s95, s[88:89], 0xd8
	s95 = ubo(4);
	m90 = ex; // 16: s_mov_b64 s[90:91], exec
	ex = esc_exec_vivo(); // 17: s_wqm_b64 exec, exec
	s92 = 0x3f800000u; // 18: s_mov_b32 s92, 1.0
	if (ex) v4 = imov(1, 3, 2); // 19: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 20: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v26 = imov(1, 2, 2); // 21: v_interp_mov_f32_e32 v26, p0, attr1.z
	if (ex) v27 = imov(1, 2, 0); // 22: v_interp_mov_f32_e32 v27, p10, attr1.z
	if (ex) v6 = imov(1, 3, 1); // 23: v_interp_mov_f32_e32 v6, p20, attr1.w
	if (ex) v28 = imov(1, 2, 1); // 24: v_interp_mov_f32_e32 v28, p20, attr1.z
	// 25: v_fma_mix_f32 v10, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v10 = U(r0); }
	if (ex) v8 = imov(3, 1, 2); // 26: v_interp_mov_f32_e32 v8, p0, attr3.y
	// 27: v_fma_mix_f32 v7, 1.0, v27, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v26 >> 16u)))); v7 = U(r0); }
	// 28: v_fma_mix_f32 v13, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v13 = U(r0); }
	// 29: v_fma_mix_f32 v9, 1.0, v28, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v26 >> 16u)))); v9 = U(r0); }
	// 30: v_fma_mix_f32 v11, v0, v10, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v4)); v11 = U(r0); }
	if (ex) v10 = imov(3, 1, 0); // 31: v_interp_mov_f32_e32 v10, p10, attr3.y
	// 32: v_fma_mix_f32 v12, v0, v7, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v26 >> 16u))); v12 = U(r0); }
	// 33: v_fma_mix_f32 v7, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v7 = U(r0); }
	if (ex) v16 = imov(3, 0, 0); // 34: v_interp_mov_f32_e32 v16, p10, attr3.x
	// 35: v_mad_f32 v13, v1, v13, v11
	if (ex) { precise float r0 = F(v1) * F(v13); precise float r1 = r0 + F(v11); v13 = U(r1); }
	if (ex) v11 = imov(3, 0, 1); // 36: v_interp_mov_f32_e32 v11, p20, attr3.x
	// 37: v_fma_mix_f32 v15, 1.0, v10, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v8 >> 16u)))); v15 = U(r0); }
	// 38: v_mac_f32_e32 v12, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v12); v12 = U(r1); }
	if (ex) v9 = imov(3, 0, 2); // 39: v_interp_mov_f32_e32 v9, p0, attr3.x
	if (ex) v14 = imov(3, 1, 1); // 40: v_interp_mov_f32_e32 v14, p20, attr3.y
	// 41: v_fma_mix_f32 v6, 1.0, v10, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v8))); v6 = U(r0); }
	// 42: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	if (ex) v30 = imov(3, 2, 0); // 43: v_interp_mov_f32_e32 v30, p10, attr3.z
	// 44: v_fma_mix_f32 v19, 1.0, v16, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v16), (-f16tof32(v9))); v19 = U(r0); }
	// 45: v_fma_mix_f32 v10, 1.0, v14, -v8 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v14 >> 16u)), (-f16tof32((v8 >> 16u)))); v10 = U(r0); }
	// 46: v_fma_mix_f32 v16, 1.0, v16, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v16 >> 16u)), (-f16tof32((v9 >> 16u)))); v16 = U(r0); }
	// 47: v_fma_mix_f32 v17, 1.0, v14, -v8 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v14), (-f16tof32(v8))); v17 = U(r0); }
	if (ex) v29 = imov(3, 2, 2); // 48: v_interp_mov_f32_e32 v29, p0, attr3.z
	// 49: v_fma_mix_f32 v42, v0, v19, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v9)); v42 = U(r0); }
	// 50: v_fma_mix_f32 v32, 1.0, v11, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v11), (-f16tof32(v9))); v32 = U(r0); }
	// 51: v_fma_mix_f32 v23, v0, v16, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v9 >> 16u))); v23 = U(r0); }
	// 52: v_fma_mix_f32 v25, v0, v15, v8 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32((v8 >> 16u))); v25 = U(r0); }
	// 53: v_fma_mix_f32 v15, 1.0, v11, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v11 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 54: v_fma_mix_f32 v43, 1.0, v30, -v29 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v29))); v43 = U(r0); }
	// 55: v_fma_mix_f32 v24, v0, v6, v8 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32(v8)); v24 = U(r0); }
	// 56: v_fma_mix_f32 v22, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v22 = U(r0); }
	// 58: image_sample v[4:6], v[12:13], s[20:27], s[84:87] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v12), F(v13))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 59: s_load_dwordx4 s[24:27], s[88:89], 0xf8
	s24 = ubo(5);
	s25 = ubo(6);
	s26 = ubo(7);
	s27 = ubo(8);
	// 60: s_load_dwordx4 s[20:23], s[88:89], 0x168
	s20 = ubo(9);
	s21 = ubo(10);
	s22 = ubo(11);
	s23 = ubo(12);
	// 62: v_rcp_f32_e32 v35, s27
	if (ex) { v35 = U((1.0 / flush(F(s27)))); }
	// 63: v_rcp_f32_e32 v33, s23
	if (ex) { v33 = U((1.0 / flush(F(s23)))); }
	// 64: v_fma_mix_f32 v43, v0, v43, v29 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v43), f16tof32(v29)); v43 = U(r0); }
	// 65: v_mac_f32_e32 v42, v32, v1
	if (ex) { precise float r0 = F(v32) * F(v1); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 66: v_mac_f32_e32 v23, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 67: v_mac_f32_e32 v25, v10, v1
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 68: v_mac_f32_e32 v24, v17, v1
	if (ex) { precise float r0 = F(v17) * F(v1); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 69: v_mac_f32_e32 v22, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 70: image_sample v[7:9], v[12:13], s[36:43], s[84:87] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 72: v_fma_mix_f32 v31, 1.0, v30, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v29 >> 16u)))); v31 = U(r0); }
	// 74: s_load_dwordx4 s[0:3], s[88:89], 0x88
	s0 = ubo(13);
	s1 = ubo(14);
	s2 = ubo(15);
	s3 = ubo(16);
	// 76: v_mad_f32 v15, vcc_hi, v13, s2
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s2); v15 = U(r1); }
	// 77: v_mad_f32 v14, vcc_lo, v12, s1
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s1); v14 = U(r1); }
	// 78: s_load_dwordx2 vcc, s[88:89], 0x10c
	s106 = ubo(17);
	s107 = ubo(18);
	// 80: v_mad_f32 v11, vcc_hi, v13, s26
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s26); v11 = U(r1); }
	// 81: v_mad_f32 v10, vcc_lo, v12, s25
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s25); v10 = U(r1); }
	// 82: s_load_dwordx2 vcc, s[88:89], 0x17c
	s106 = ubo(19);
	s107 = ubo(20);
	// 83: image_sample v[18:19], v[14:15], s[4:11], s[84:87] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v14), F(v15))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); } }
	// 84: image_sample v37, v[14:15], s[12:19], s[36:39] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v37 = U(r[1]); } }
	// 86: v_mad_f32 v21, vcc_hi, v13, s22
	if (ex) { precise float r0 = F(s107) * F(v13); precise float r1 = r0 + F(s22); v21 = U(r1); }
	// 87: image_sample v[16:17], v[10:11], s[68:75], s[84:87] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v10), F(v11))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 88: v_mad_f32 v20, vcc_lo, v12, s21
	if (ex) { precise float r0 = F(s106) * F(v12); precise float r1 = r0 + F(s21); v20 = U(r1); }
	// 89: v_rcp_f32_e32 v39, s3
	if (ex) { v39 = U((1.0 / flush(F(s3)))); }
	// 90: s_load_dword vcc_lo, s[88:89], 0x128
	s106 = ubo(21);
	// 91: image_sample v34, v[10:11], s[76:83], s[36:39] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v10), F(v11))); if (ex) { v34 = U(r[1]); } }
	// 92: image_sample v[10:11], v[12:13], s[28:35], s[36:39] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v12), F(v13))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); } }
	// 93: image_sample v[14:15], v[20:21], s[52:59], s[84:87] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v20), F(v21))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	// 94: image_sample v20, v[20:21], s[60:67], s[36:39] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v20), F(v21))); if (ex) { v20 = U(r[1]); } }
	// 95: s_load_dword vcc_hi, s[88:89], 0x198
	s107 = ubo(22);
	// 96: v_fma_mix_f32 v31, v0, v31, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v31), f16tof32((v29 >> 16u))); v31 = U(r0); }
	// 98: v_mad_f32 v36, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 99: v_mad_f32 v21, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 100: v_mul_f32_e32 v38, v36, v36
	if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v38 = U(r0); }
	// 101: v_mac_f32_e32 v38, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 103: v_mad_f32 v9, 2.0, s93, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s93); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 105: v_mad_f32 v7, 2.0, vcc_lo, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 106: s_load_dword vcc_lo, s[88:89], 0x1fc
	s106 = ubo(23);
	// 107: v_add_f32_e32 v4, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v4 = U(r0); }
	// 108: v_mul_f32_sdwa v5, v39, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v39), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 110: v_mad_f32 v4, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 111: v_mad_f32 v9, 2.0, v19, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 112: v_sub_f32_e32 v39, 1.0, v38
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v38)); v39 = U(r0); }
	// 113: v_add_f32_e32 v38, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v38 = U(r0); }
	// 114: v_mul_f32_e32 v7, s0, v5
	if (ex) { float r0 = esc_fmul(F(s0), F(v5)); v7 = U(r0); }
	// 115: v_mul_f32_e32 v40, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v40 = U(r0); }
	// 117: v_mad_f32 v18, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v18 = U(r1); }
	// 118: v_max_f32_e32 v39, 0, v39
	if (ex) { v39 = U(fmax_e(F(0x00000000u), F(v39))); }
	// 119: v_mul_f32_e32 v5, s94, v5
	if (ex) { float r0 = esc_fmul(F(s94), F(v5)); v5 = U(r0); }
	// 120: v_mad_f32 v16, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v16 = U(r1); }
	// 121: v_mac_f32_e32 v40, v9, v9
	if (ex) { precise float r0 = F(v9) * F(v9); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 123: v_min_f32_e32 v17, v11, v37
	if (ex) { v17 = U(fmin_e(F(v11), F(v37))); }
	// 124: v_mul_f32_e32 v41, v18, v18
	if (ex) { float r0 = esc_fmul(F(v18), F(v18)); v41 = U(r0); }
	// 125: v_mul_f32_sdwa v35, v35, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v35), F(v38)); float cl = clamp(r0, 0.0, 1.0); v35 = U(cl); }
	// 126: v_mad_f32 v19, 2.0, vcc_hi, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s107); precise float r1 = r0 + F(v8); v19 = U(r1); }
	// 127: v_sub_f32_e32 v37, 1.0, v40
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v40)); v37 = U(r0); }
	// 128: v_sqrt_f32_e32 v8, v39
	if (ex) { v8 = U(sqrt(flush(F(v39)))); }
	// 129: v_sub_f32_e32 v39, v17, v11
	if (ex) { float r0 = esc_fsub(F(v17), F(v11)); v39 = U(r0); }
	// 130: v_mac_f32_e32 v41, v16, v16
	if (ex) { precise float r0 = F(v16) * F(v16); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 131: v_add_f32_e32 v19, -1.0, v19
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v19)); v19 = U(r0); }
	// 132: v_max_f32_e32 v40, 0, v37
	if (ex) { v40 = U(fmax_e(F(0x00000000u), F(v37))); }
	// 133: v_mul_f32_e32 v17, v8, v4
	if (ex) { float r0 = esc_fmul(F(v8), F(v4)); v17 = U(r0); }
	// 134: v_mul_f32_e32 v37, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v37 = U(r0); }
	// 136: v_mad_f32 v4, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 137: v_sub_f32_e32 v15, 1.0, v41
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v41)); v15 = U(r0); }
	// 138: v_sqrt_f32_e32 v38, v40
	if (ex) { v38 = U(sqrt(flush(F(v40)))); }
	// 139: v_mac_f32_e32 v11, v39, v5
	if (ex) { precise float r0 = F(v39) * F(v5); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 140: v_mad_f32 v5, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 141: v_mul_f32_e32 v14, s24, v35
	if (ex) { float r0 = esc_fmul(F(s24), F(v35)); v14 = U(r0); }
	// 142: v_mul_f32_e32 v9, s95, v35
	if (ex) { float r0 = esc_fmul(F(s95), F(v35)); v9 = U(r0); }
	// 143: v_mul_f32_e32 v39, v38, v36
	if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v39 = U(r0); }
	// 144: v_mul_f32_e32 v36, v38, v21
	if (ex) { float r0 = esc_fmul(F(v38), F(v21)); v36 = U(r0); }
	// 145: v_madak_f32 v8, v8, v38, 0x358637bd
	if (ex) { precise float r0 = F(v8) * F(v38); precise float r1 = r0 + F(0x358637bdu); v8 = U(r1); }
	// 146: v_max_f32_e32 v38, 0, v15
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v15))); }
	// 147: v_min_f32_e32 v34, v34, v11
	if (ex) { v34 = U(fmin_e(F(v34), F(v11))); }
	// 148: v_mac_f32_e32 v39, v7, v17
	if (ex) { precise float r0 = F(v7) * F(v17); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 149: v_mul_f32_e32 v17, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v17 = U(r0); }
	// 150: v_mac_f32_e32 v36, v7, v37
	if (ex) { precise float r0 = F(v7) * F(v37); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 151: v_sqrt_f32_e32 v35, v38
	if (ex) { v35 = U(sqrt(flush(F(v38)))); }
	// 152: v_sub_f32_e32 v34, v34, v11
	if (ex) { float r0 = esc_fsub(F(v34), F(v11)); v34 = U(r0); }
	// 153: v_mul_f32_e32 v37, v39, v39
	if (ex) { float r0 = esc_fmul(F(v39), F(v39)); v37 = U(r0); }
	// 154: v_mac_f32_e32 v17, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 155: v_mul_f32_sdwa v15, v33, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v33), F(v19)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	if (ex) v21 = imov(2, 0, 2); // 156: v_interp_mov_f32_e32 v21, p0, attr2.x
	// 157: v_mad_f32 v33, v9, v34, v11
	if (ex) { precise float r0 = F(v9) * F(v34); precise float r1 = r0 + F(v11); v33 = U(r1); }
	// 158: v_mac_f32_e32 v37, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 159: v_sub_f32_e32 v7, 1.0, v17
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v17)); v7 = U(r0); }
	// 160: v_mul_f32_e32 v19, s20, v15
	if (ex) { float r0 = esc_fmul(F(s20), F(v15)); v19 = U(r0); }
	// 161: v_cvt_f32_i32_e32 v21, v21
	if (ex) { v21 = U(float(int(v21))); }
	// 163: v_min_f32_e32 v20, v20, v33
	if (ex) { v20 = U(fmin_e(F(v20), F(v33))); }
	// 164: v_mac_f32_e32 v37, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 165: v_max_f32_e32 v34, 0, v7
	if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 166: v_mul_f32_e32 v40, v22, v25
	if (ex) { float r0 = esc_fmul(F(v22), F(v25)); v40 = U(r0); }
	// 167: v_sub_f32_e32 v32, v20, v33
	if (ex) { float r0 = esc_fsub(F(v20), F(v33)); v32 = U(r0); }
	// 168: v_rsq_f32_e32 v7, v37
	if (ex) { v7 = U(inversesqrt(flush(F(v37)))); }
	// 169: v_sqrt_f32_e32 v20, v34
	if (ex) { v20 = U(sqrt(flush(F(v34)))); }
	// 170: v_mac_f32_e64 v40, -v42, v24
	if (ex) { precise float r0 = (-F(v42)) * F(v24); precise float r1 = r0 + F(v40); v40 = U(r1); }
	// 171: v_mul_f32_e32 v38, v7, v35
	if (ex) { float r0 = esc_fmul(F(v7), F(v35)); v38 = U(r0); }
	// 172: v_mul_f32_e32 v37, v7, v8
	if (ex) { float r0 = esc_fmul(F(v7), F(v8)); v37 = U(r0); }
	// 173: image_sample v[7:9], v[12:13], s[44:51], s[84:87] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v12), F(v13))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 174: s_load_dwordx4 s[44:47], s[88:89], 0x50
	s44 = ubo(24);
	s45 = ubo(25);
	s46 = ubo(26);
	// 175: v_mul_f32_e32 v11, v38, v39
	if (ex) { float r0 = esc_fmul(F(v38), F(v39)); v11 = U(r0); }
	// 176: v_mul_f32_e32 v18, v37, v18
	if (ex) { float r0 = esc_fmul(F(v37), F(v18)); v18 = U(r0); }
	// 177: v_mul_f32_e32 v38, v38, v36
	if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v38 = U(r0); }
	// 178: v_madak_f32 v30, v35, v37, 0x358637bd
	if (ex) { precise float r0 = F(v35) * F(v37); precise float r1 = r0 + F(0x358637bdu); v30 = U(r1); }
	// 179: v_mul_f32_e32 v37, v37, v16
	if (ex) { float r0 = esc_fmul(F(v37), F(v16)); v37 = U(r0); }
	if (ex) v35 = imov(3, 2, 1); // 180: v_interp_mov_f32_e32 v35, p20, attr3.z
	// 181: v_mac_f32_e32 v11, v14, v18
	if (ex) { precise float r0 = F(v14) * F(v18); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 182: v_mac_f32_e32 v38, v14, v37
	if (ex) { precise float r0 = F(v14) * F(v37); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 183: v_fma_mix_f32 v17, 1.0, v35, -v29 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v29))); v17 = U(r0); }
	// 184: v_mul_f32_e32 v36, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v36 = U(r0); }
	// 185: v_fma_mix_f32 v14, 1.0, v35, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v29 >> 16u)))); v14 = U(r0); }
	// 187: v_rcp_f32_e32 v29, vcc_lo
	if (ex) { v29 = U((1.0 / flush(F(s106)))); }
	// 188: s_load_dwordx2 vcc, s[88:89], 0x210
	s106 = ubo(27);
	s107 = ubo(28);
	// 189: v_mad_f32 v39, v1, v17, v43
	if (ex) { precise float r0 = F(v1) * F(v17); precise float r1 = r0 + F(v43); v39 = U(r1); }
	// 190: v_mac_f32_e32 v36, v38, v38
	if (ex) { precise float r0 = F(v38) * F(v38); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 191: v_mul_f32_e32 v17, v23, v24
	if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v17 = U(r0); }
	// 193: v_mul_f32_sdwa v16, vcc_lo, v29 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v29)); float cl = clamp(r0, 0.0, 1.0); v16 = U(cl); }
	// 194: s_load_dword vcc_lo, s[88:89], 0x148
	s106 = ubo(29);
	// 196: v_mul_f32_e32 v15, vcc_lo, v15
	if (ex) { float r0 = esc_fmul(F(s106), F(v15)); v15 = U(r0); }
	// 197: v_mac_f32_e32 v36, v30, v30
	if (ex) { precise float r0 = F(v30) * F(v30); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 198: s_load_dword vcc_lo, s[88:89], 0x3c
	s106 = ubo(30);
	// 199: v_mul_f32_e32 v16, vcc_hi, v16
	if (ex) { float r0 = esc_fmul(F(s107), F(v16)); v16 = U(r0); }
	// 200: v_mac_f32_e64 v17, -v22, v39
	if (ex) { precise float r0 = (-F(v22)) * F(v39); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 201: v_mad_f32 v37, v15, v32, v33
	if (ex) { precise float r0 = F(v15) * F(v32); precise float r1 = r0 + F(v33); v37 = U(r1); }
	// 202: v_rsq_f32_e32 v33, v36
	if (ex) { v33 = U(inversesqrt(flush(F(v36)))); }
	// 203: v_mad_f32 v41, v1, v14, v31
	if (ex) { precise float r0 = F(v1) * F(v14); precise float r1 = r0 + F(v31); v41 = U(r1); }
	// 204: v_mul_f32_e32 v14, v42, v39
	if (ex) { float r0 = esc_fmul(F(v42), F(v39)); v14 = U(r0); }
	m40 = ex && !(F(v16) <= F(s106)); // 206: v_cmp_nle_f32_sdwa s[40:41], v16, vcc_lo src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(s106) < F(v16)); // 207: v_cmp_lt_f32_e32 vcc, vcc_lo, v16
	// 208: v_mul_f32_e32 v30, v33, v30
	if (ex) { float r0 = esc_fmul(F(v33), F(v30)); v30 = U(r0); }
	// 209: v_mul_f32_e32 v33, v33, v20
	if (ex) { float r0 = esc_fmul(F(v33), F(v20)); v33 = U(r0); }
	// 210: v_mac_f32_e64 v14, -v23, v25
	if (ex) { precise float r0 = (-F(v23)) * F(v25); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 211: v_mul_f32_e32 v18, v21, v17
	if (ex) { float r0 = esc_fmul(F(v21), F(v17)); v18 = U(r0); }
	// 212: v_cndmask_b32_e64 v16, 0, v16, s[40:41]
	if (ex) { v16 = (m40 ? v16 : 0x00000000u); }
	// 213: v_mul_f32_e32 v5, v30, v5
	if (ex) { float r0 = esc_fmul(F(v30), F(v5)); v5 = U(r0); }
	// 214: v_mul_f32_e32 v11, v33, v11
	if (ex) { float r0 = esc_fmul(F(v33), F(v11)); v11 = U(r0); }
	// 215: v_mul_f32_e32 v33, v33, v38
	if (ex) { float r0 = esc_fmul(F(v33), F(v38)); v33 = U(r0); }
	// 216: v_mul_f32_e32 v34, v30, v4
	if (ex) { float r0 = esc_fmul(F(v30), F(v4)); v34 = U(r0); }
	// 217: v_madak_f32 v4, v20, v30, 0x358637bd
	if (ex) { precise float r0 = F(v20) * F(v30); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
	// 218: v_mul_f32_e32 v20, v21, v14
	if (ex) { float r0 = esc_fmul(F(v21), F(v14)); v20 = U(r0); }
	// 219: v_mac_f32_e32 v11, v19, v5
	if (ex) { precise float r0 = F(v19) * F(v5); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 221: v_mul_f32_e32 v7, s44, v7
	if (ex) { float r0 = esc_fmul(F(s44), F(v7)); v7 = U(r0); }
	// 222: v_mac_f32_e32 v33, v19, v34
	if (ex) { precise float r0 = F(v19) * F(v34); precise float r1 = r0 + F(v33); v33 = U(r1); }
	// 223: v_mul_f32_e32 v19, v21, v40
	if (ex) { float r0 = esc_fmul(F(v21), F(v40)); v19 = U(r0); }
	// 224: v_mul_f32_e32 v8, s45, v8
	if (ex) { float r0 = esc_fmul(F(s45), F(v8)); v8 = U(r0); }
	// 225: v_mul_f32_e32 v15, v11, v11
	if (ex) { float r0 = esc_fmul(F(v11), F(v11)); v15 = U(r0); }
	// 226: v_mul_f32_e32 v9, s46, v9
	if (ex) { float r0 = esc_fmul(F(s46), F(v9)); v9 = U(r0); }
	// 227: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 228: v_mov_b32_e32 v5, 0
	if (ex) { v5 = 0x00000000u; }
	// 229: v_mov_b32_e32 v32, 0
	if (ex) { v32 = 0x00000000u; }
	// 230: v_mac_f32_e32 v15, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 231: v_mac_f32_e32 v15, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 232: v_rsq_f32_e32 v21, v15
	if (ex) { v21 = U(inversesqrt(flush(F(v15)))); }
	// 233: v_mul_f32_e32 v30, v21, v11
	if (ex) { float r0 = esc_fmul(F(v21), F(v11)); v30 = U(r0); }
	// 234: v_mul_f32_e32 v29, v21, v33
	if (ex) { float r0 = esc_fmul(F(v21), F(v33)); v29 = U(r0); }
	// 235: v_mul_f32_e32 v21, v21, v4
	if (ex) { float r0 = esc_fmul(F(v21), F(v4)); v21 = U(r0); }
	bool c235 = subgroupAny(m106); // 236: s_cbranch_vccz 143 (por carril: de la ola, como el emulador)
	if (c235) {
		// 237: v_fma_mix_f32 v27, 1.0, v27, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v26))); v27 = U(r0); }
		if (ex) v4 = imov(1, 1, 2); // 238: v_interp_mov_f32_e32 v4, p0, attr1.y
		// 239: v_fma_mix_f32 v5, 1.0, v28, -v26 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v26))); v5 = U(r0); }
		// 240: s_load_dword vcc_lo, s[96:97], 0x2d8
		s106 = ubo(31);
		// 241: s_load_dwordx2 s[12:13], s[88:89], 0x200
		s12 = ubo(32);
		s13 = ubo(33);
		if (ex) v31 = imov(1, 1, 0); // 243: v_interp_mov_f32_e32 v31, p10, attr1.y
		// 244: v_fma_mix_f32 v15, v0, v27, v26 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v27), f16tof32(v26)); v15 = U(r0); }
		if (ex) v27 = imov(1, 1, 1); // 245: v_interp_mov_f32_e32 v27, p20, attr1.y
		// 246: s_load_dwordx2 s[14:15], s[88:89], 0x1d0
		s14 = ubo(34);
		s15 = ubo(35);
		// 247: s_load_dwordx4 s[8:11], s[88:89], 0x1c0
		s8 = ubo(36);
		s9 = ubo(37);
		s10 = ubo(38);
		// 248: v_fma_mix_f32 v26, 1.0, v31, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v4))); v26 = U(r0); }
		// 249: v_fma_mix_f32 v28, 1.0, v31, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v4 >> 16u)))); v28 = U(r0); }
		// 250: v_mac_f32_e32 v15, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 251: v_fma_mix_f32 v5, 1.0, v27, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v4))); v5 = U(r0); }
		// 252: v_fma_mix_f32 v27, 1.0, v27, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v4 >> 16u)))); v27 = U(r0); }
		// 253: v_fma_mix_f32 v26, v0, v26, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v4)); v26 = U(r0); }
		// 254: v_fma_mix_f32 v28, v0, v28, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v28), f16tof32((v4 >> 16u))); v28 = U(r0); }
		// 256: v_add_f32_e32 v31, vcc_lo, v15
		if (ex) { float r0 = esc_fadd(F(s106), F(v15)); v31 = U(r0); }
		// 257: s_load_dword s92, s[88:89], 0x1f0
		s92 = ubo(39);
		// 258: v_mac_f32_e32 v26, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
		// 259: v_mac_f32_e32 v28, v27, v1
		if (ex) { precise float r0 = F(v27) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
		// 260: v_sub_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v31 = U(r0); }
		// 261: s_load_dword vcc_lo, s[96:97], 0x300
		s106 = ubo(40);
		// 263: v_mad_f32 v4, vcc_lo, s12, v12
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v12); v4 = U(r1); }
		// 264: v_mad_f32 v5, vcc_lo, s13, v13
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v13); v5 = U(r1); }
		// 265: s_load_dwordx2 vcc, s[96:97], 0x2d0
		s106 = ubo(41);
		s107 = ubo(42);
		// 267: v_add_f32_e32 v13, vcc_lo, v26
		if (ex) { float r0 = esc_fadd(F(s106), F(v26)); v13 = U(r0); }
		// 268: v_add_f32_e32 v12, vcc_hi, v28
		if (ex) { float r0 = esc_fadd(F(s107), F(v28)); v12 = U(r0); }
		// 269: image_sample v[4:5], v[4:5], s[0:7], s[84:87] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx10, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 270: v_sub_f32_e32 v32, vcc_lo, v13
		if (ex) { float r0 = esc_fsub(F(s106), F(v13)); v32 = U(r0); }
		// 271: v_sub_f32_e32 v28, vcc_hi, v12
		if (ex) { float r0 = esc_fsub(F(s107), F(v12)); v28 = U(r0); }
		// 272: s_load_dwordx2 vcc, s[88:89], 0x1e0
		s106 = ubo(43);
		s107 = ubo(44);
		// 274: v_mul_f32_e32 v33, vcc_lo, v21
		if (ex) { float r0 = esc_fmul(F(s106), F(v21)); v33 = U(r0); }
		// 275: s_load_dword vcc_lo, s[88:89], 0x1d8
		s106 = ubo(45);
		// 276: v_mul_f32_e32 v15, v32, v32
		if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v15 = U(r0); }
		// 278: v_sub_f32_sdwa v27, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v27 = U(r0); }
		// 279: s_load_dword vcc_lo, s[96:97], 0x970
		s106 = ubo(46);
		// 281: v_mul_f32_sdwa v13, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v13 = U(r0); }
		// 282: v_mul_f32_sdwa v12, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v12 = U(r0); }
		// 283: v_mac_f32_e32 v15, v28, v28
		if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 284: v_rcp_f32_e32 v27, v27
		if (ex) { v27 = U((1.0 / flush(F(v27)))); }
		// 285: v_mul_f32_sdwa v26, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v26 = U(r0); }
		// 286: v_mac_f32_e32 v15, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 287: v_rsq_f32_e32 v34, v15
		if (ex) { v34 = U(inversesqrt(flush(F(v15)))); }
		// 288: v_mul_f32_e32 v32, v34, v32
		if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v32 = U(r0); }
		// 289: v_mul_f32_e32 v28, v34, v28
		if (ex) { float r0 = esc_fmul(F(v34), F(v28)); v28 = U(r0); }
		// 290: v_mul_f32_e32 v31, v34, v31
		if (ex) { float r0 = esc_fmul(F(v34), F(v31)); v31 = U(r0); }
		// 292: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 293: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 294: v_mul_f32_e32 v34, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v34 = U(r0); }
		// 295: v_mac_f32_e32 v34, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 296: v_sub_f32_e32 v34, 1.0, v34
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
		// 297: v_max_f32_e32 v34, 0, v34
		if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
		// 298: v_sqrt_f32_e32 v34, v34
		if (ex) { v34 = U(sqrt(flush(F(v34)))); }
		// 299: v_mul_f32_e32 v15, v30, v34
		if (ex) { float r0 = esc_fmul(F(v30), F(v34)); v15 = U(r0); }
		// 300: v_mul_f32_e32 v36, v29, v34
		if (ex) { float r0 = esc_fmul(F(v29), F(v34)); v36 = U(r0); }
		// 301: v_madak_f32 v34, v21, v34, 0x358637bd
		if (ex) { precise float r0 = F(v21) * F(v34); precise float r1 = r0 + F(0x358637bdu); v34 = U(r1); }
		// 302: v_mac_f32_e32 v15, v4, v33
		if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 303: v_mac_f32_e32 v36, v5, v33
		if (ex) { precise float r0 = F(v5) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 304: v_mul_f32_e32 v5, v15, v15
		if (ex) { float r0 = esc_fmul(F(v15), F(v15)); v5 = U(r0); }
		// 305: v_mac_f32_e32 v5, v36, v36
		if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 306: v_mac_f32_e32 v5, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 307: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 308: v_mad_f32 v35, v34, v5, -1.0
		if (ex) { precise float r0 = F(v34) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
		// 309: v_mul_f32_e32 v34, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v34 = U(r0); }
		// 310: v_mad_f32 v5, vcc_hi, v35, 1.0
		if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 311: v_mul_f32_e32 v33, v34, v36
		if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v33 = U(r0); }
		// 312: v_mul_f32_e32 v34, v34, v15
		if (ex) { float r0 = esc_fmul(F(v34), F(v15)); v34 = U(r0); }
		// 313: v_mul_f32_e32 v35, v25, v34
		if (ex) { float r0 = esc_fmul(F(v25), F(v34)); v35 = U(r0); }
		// 314: v_mul_f32_e32 v4, v39, v34
		if (ex) { float r0 = esc_fmul(F(v39), F(v34)); v4 = U(r0); }
		// 315: v_mul_f32_e32 v34, v24, v34
		if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v34 = U(r0); }
		// 316: v_mad_f32 v15, v18, v33, v35
		if (ex) { precise float r0 = F(v18) * F(v33); precise float r1 = r0 + F(v35); v15 = U(r1); }
		// 317: v_mac_f32_e32 v4, v33, v19
		if (ex) { precise float r0 = F(v33) * F(v19); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 318: v_mac_f32_e32 v34, v33, v20
		if (ex) { precise float r0 = F(v33) * F(v20); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 319: v_mac_f32_e32 v15, v5, v42
		if (ex) { precise float r0 = F(v5) * F(v42); precise float r1 = r0 + F(v15); v15 = U(r1); }
		// 320: v_mac_f32_e32 v4, v5, v23
		if (ex) { precise float r0 = F(v5) * F(v23); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 321: v_mac_f32_e32 v34, v5, v22
		if (ex) { precise float r0 = F(v5) * F(v22); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 322: v_mul_f32_e32 v5, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v5 = U(r0); }
		// 323: v_mul_f32_e32 v32, v34, v32
		if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v32 = U(r0); }
		// 324: v_mac_f32_e32 v5, v15, v15
		if (ex) { precise float r0 = F(v15) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 325: v_mac_f32_e32 v32, v28, v15
		if (ex) { precise float r0 = F(v28) * F(v15); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 326: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 327: v_mac_f32_e32 v32, v31, v4
		if (ex) { precise float r0 = F(v31) * F(v4); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 328: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 329: v_mul_f32_e32 v4, v5, v32
		if (ex) { float r0 = esc_fmul(F(v5), F(v32)); v4 = U(r0); }
		// 330: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 331: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 332: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 333: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 334: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 335: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 336: v_mul_f32_sdwa v5, v27, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v27), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 337: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 338: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 339: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 340: v_mul_f32_e32 v31, v13, v4
		if (ex) { float r0 = esc_fmul(F(v13), F(v4)); v31 = U(r0); }
		// 341: v_mul_f32_e32 v5, v12, v4
		if (ex) { float r0 = esc_fmul(F(v12), F(v4)); v5 = U(r0); }
		// 342: v_mul_f32_e32 v32, v26, v4
		if (ex) { float r0 = esc_fmul(F(v26), F(v4)); v32 = U(r0); }
	}
	// 343: v_mul_f32_e32 v24, v30, v24
	if (ex) { float r0 = esc_fmul(F(v30), F(v24)); v24 = U(r0); }
	// 344: v_mul_f32_e32 v13, v30, v25
	if (ex) { float r0 = esc_fmul(F(v30), F(v25)); v13 = U(r0); }
	// 345: v_mul_f32_e32 v17, v30, v39
	if (ex) { float r0 = esc_fmul(F(v30), F(v39)); v17 = U(r0); }
	// 346: v_interp_p1_f32_e32 v12, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 347: s_load_dwordx2 vcc, s[96:97], 0x2a8
	s106 = ubo(47);
	s107 = ubo(48);
	// 348: v_mac_f32_e32 v24, v20, v29
	if (ex) { precise float r0 = F(v20) * F(v29); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 349: v_mac_f32_e32 v13, v18, v29
	if (ex) { precise float r0 = F(v18) * F(v29); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 350: v_mac_f32_e32 v17, v19, v29
	if (ex) { precise float r0 = F(v19) * F(v29); precise float r1 = r0 + F(v17); v17 = U(r1); }
	if (ex) v12 = iattr(0, 2); // 351: v_interp_p2_f32_e32 v12, v1, attr0.z
	// 352: v_interp_p1_f32_e32 v19, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 353: v_mac_f32_e32 v24, v22, v21
	if (ex) { precise float r0 = F(v22) * F(v21); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 354: v_mac_f32_e32 v13, v42, v21
	if (ex) { precise float r0 = F(v42) * F(v21); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 355: v_mac_f32_e32 v17, v23, v21
	if (ex) { precise float r0 = F(v23) * F(v21); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 356: v_rcp_f32_e32 v12, v12
	if (ex) { v12 = U((1.0 / flush(F(v12)))); }
	if (ex) v19 = iattr(0, 1); // 357: v_interp_p2_f32_e32 v19, v1, attr0.y
	// 358: v_mul_f32_e32 v18, v24, v24
	if (ex) { float r0 = esc_fmul(F(v24), F(v24)); v18 = U(r0); }
	// 359: v_interp_p1_f32_e32 v20, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 360: v_mul_f32_e32 v4, v31, v16
	if (ex) { float r0 = esc_fmul(F(v31), F(v16)); v4 = U(r0); }
	// 361: v_mul_f32_e32 v5, v5, v16
	if (ex) { float r0 = esc_fmul(F(v5), F(v16)); v5 = U(r0); }
	// 362: v_mul_f32_e32 v19, v12, v19
	if (ex) { float r0 = esc_fmul(F(v12), F(v19)); v19 = U(r0); }
	// 363: v_mac_f32_e32 v18, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v18); v18 = U(r1); }
	if (ex) v20 = iattr(0, 0); // 364: v_interp_p2_f32_e32 v20, v1, attr0.x
	// 365: v_mad_f32 v1, v37, s92, -v37
	if (ex) { precise float r0 = F(v37) * F(s92); precise float r1 = r0 + (-F(v37)); v1 = U(r1); }
	// 366: v_mul_f32_e32 v0, v32, v16
	if (ex) { float r0 = esc_fmul(F(v32), F(v16)); v0 = U(r0); }
	m0 = ex; // 367: s_mov_b64 s[0:1], exec
	// 368: v_mac_f32_e32 v18, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 369: v_mul_f32_e32 v20, v12, v20
	if (ex) { float r0 = esc_fmul(F(v12), F(v20)); v20 = U(r0); }
	// 370: v_mac_f32_e32 v37, v1, v16
	if (ex) { precise float r0 = F(v1) * F(v16); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 371: v_mad_f32 v1, -0.5, v19, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 372: v_rsq_f32_e32 v15, v18
	if (ex) { v15 = U(inversesqrt(flush(F(v18)))); }
	// 373: v_mad_f32 v21, 0.5, v20, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 375: v_mad_f32 v1, v3, vcc_hi, -v1
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 376: v_mul_f32_e32 v18, v15, v24
	if (ex) { float r0 = esc_fmul(F(v15), F(v24)); v18 = U(r0); }
	// 377: v_mul_f32_e32 v19, v15, v17
	if (ex) { float r0 = esc_fmul(F(v15), F(v17)); v19 = U(r0); }
	// 378: v_mul_f32_e32 v16, v15, v13
	if (ex) { float r0 = esc_fmul(F(v15), F(v13)); v16 = U(r0); }
	// 379: v_mad_f32 v21, vcc_lo, v2, -v21
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v21)); v21 = U(r1); }
	// 380: s_load_dword vcc_lo, s[88:89], 0x20
	s106 = ubo(49);
	// 381: v_mad_f32 v13, |v15|, |v13|, |v18|
	if (ex) { precise float r0 = abs(F(v15)) * abs(F(v13)); precise float r1 = r0 + abs(F(v18)); v13 = U(r1); }
	// 383: v_mul_f32_sdwa v3, 2.0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); float cl = clamp(r0, 0.0, 1.0); v3 = U(cl); }
	// 384: v_mac_f32_e64 v13, |v17|, |v15|
	if (ex) { precise float r0 = abs(F(v17)) * abs(F(v15)); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 385: v_rcp_f32_e32 v13, v13
	if (ex) { v13 = U((1.0 / flush(F(v13)))); }
	// 386: v_mul_f32_e32 v15, v13, v19
	if (ex) { float r0 = esc_fmul(F(v13), F(v19)); v15 = U(r0); }
	// 387: v_mul_f32_e32 v17, v13, v18
	if (ex) { float r0 = esc_fmul(F(v13), F(v18)); v17 = U(r0); }
	// 388: v_mul_f32_e32 v16, v13, v16
	if (ex) { float r0 = esc_fmul(F(v13), F(v16)); v16 = U(r0); }
	// 389: v_mov_b32_e32 v13, v17
	if (ex) { v13 = v17; }
	ex = ex && !(F(v15) >= F(0x00000000u)); // 390: v_cmpx_nge_f32_sdwa v15, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v17)); // 392: v_cmp_le_f32_e32 vcc, 0, v17
	// 393: v_add_f32_sdwa v13, -1.0, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v16))); v13 = U(r0); }
	// 394: v_add_f32_sdwa v15, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v15 = U(r0); }
	// 395: v_cndmask_b32_sdwa v13, v13, -v13, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v13 = (m106 ? U((-F(v13))) : v13); }
	m106 = ex && (F(0x00000000u) <= F(v16)); // 396: v_cmp_le_f32_e32 vcc, 0, v16
	// 397: v_cndmask_b32_sdwa v16, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v16 = (m106 ? U((-F(v15))) : v15); }
	ex = m0; // 398: s_mov_b64 exec, s[0:1]
	// 399: s_load_dword vcc_lo, s[88:89], 0x24
	s106 = ubo(50);
	// 400: v_max_f32_sdwa v14, 0, v41 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v41)), 0.0, 1.0); v14 = U(cl); }
	// 401: v_fma_f32 v17, 0.5, v16, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v16), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 402: v_log_f32_sdwa v9, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v9 = U(log2(flush(abs(F(v9))))); }
	// 403: v_log_f32_sdwa v15, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v15 = U(log2(flush(abs(F(v8))))); }
	// 404: v_add_f32_sdwa v8, |v22|, |v42| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v22)), abs(F(v42))); v8 = U(r0); }
	// 405: v_mad_f32 v16, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 406: v_mad_f32 v17, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 407: v_mul_f32_e32 v19, 0x3ee8ba2e, v9
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v9)); v19 = U(r0); }
	// 409: v_max_f32_sdwa v14, 0, vcc_lo clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s106)), 0.0, 1.0); v14 = U(cl); }
	// 410: v_fma_f32 v9, 0.5, v13, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v13), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 411: v_cvt_u32_f32_e32 v18, v16
	if (ex) { v18 = cvt_u32(F(v16)); }
	// 412: v_cvt_u32_f32_e32 v20, v17
	if (ex) { v20 = cvt_u32(F(v17)); }
	// 413: v_exp_f32_e32 v13, v19
	if (ex) { v13 = U(exp2(flush(F(v19)))); }
	// 414: v_mul_f32_e32 v16, 0x437f0000, v37
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v37)); v16 = U(r0); }
	// 415: v_mul_f32_e32 v15, 0x3ee8ba2e, v15
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v15)); v15 = U(r0); }
	// 416: v_log_f32_sdwa v7, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v7 = U(log2(flush(abs(F(v7))))); }
	// 417: v_add_f32_sdwa v17, v8, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v8), abs(F(v23))); v17 = U(r0); }
	// 418: v_lshl_or_b32 v18, v18, 4, 0x8001
	if (ex) { v18 = ((v18 << (0x00000004u & 31u)) | 0x00008001u); }
	// 419: v_mad_f32 v19, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 420: v_and_b32_e32 v12, 0xfff, v20
	if (ex) { v12 = (0x00000fffu & v20); }
	// 421: v_mad_f32 v9, 0x457ff000, v9, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 422: v_mul_f32_e32 v8, 0x437f0000, v13
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v13)); v8 = U(r0); }
	// 423: v_cvt_pk_u8_f32 v13, v16, 3, 0
	if (ex) { v13 = cvt_pk_u8(F(v16), 0x00000003u, 0x00000000u); }
	// 424: v_exp_f32_e32 v14, v15
	if (ex) { v14 = U(exp2(flush(F(v15)))); }
	// 425: v_mul_f32_e32 v15, 0x3ee8ba2e, v7
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v7)); v15 = U(r0); }
	// 426: v_rcp_f32_e32 v7, v17
	if (ex) { v7 = U((1.0 / flush(F(v17)))); }
	// 427: v_and_b32_e32 v16, 0xff0080f1, v18
	if (ex) { v16 = (0xff0080f1u & v18); }
	// 428: v_cvt_u32_f32_e32 v17, v19
	if (ex) { v17 = cvt_u32(F(v19)); }
	// 429: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 430: v_lshlrev_b32_e32 v12, 12, v12
	if (ex) { v12 = (v12 << (0x0000000cu & 31u)); }
	// 431: v_cvt_u32_f32_e32 v18, v9
	if (ex) { v18 = cvt_u32(F(v9)); }
	// 432: v_max_f32_sdwa v10, 0, v10 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v10)), 0.0, 1.0); v10 = U(cl); }
	// 433: v_cvt_pk_u8_f32 v8, v8, 2, v13
	if (ex) { v8 = cvt_pk_u8(F(v8), 0x00000002u, v13); }
	// 434: v_mul_f32_e32 v13, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v13 = U(r0); }
	// 435: v_exp_f32_e32 v14, v15
	if (ex) { v14 = U(exp2(flush(F(v15)))); }
	// 436: v_mul_f32_e32 v9, v7, v23
	if (ex) { float r0 = esc_fmul(F(v7), F(v23)); v9 = U(r0); }
	// 437: v_lshl_or_b32 v15, v17, 20, v16
	if (ex) { v15 = ((v17 << (0x00000014u & 31u)) | v16); }
	// 438: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 439: v_and_or_b32 v12, 0xfff, v18, v12
	if (ex) { v12 = ((0x00000fffu & v18) | v12); }
	// 440: v_mul_f32_e32 v16, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v16 = U(r0); }
	// 441: v_cvt_pk_u8_f32 v13, v13, 1, v8
	if (ex) { v13 = cvt_pk_u8(F(v13), 0x00000001u, v8); }
	// 442: v_mul_f32_e32 v14, 0x437f0000, v14
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v14)); v14 = U(r0); }
	// 443: v_mul_f32_e32 v10, v7, v22
	if (ex) { float r0 = esc_fmul(F(v7), F(v22)); v10 = U(r0); }
	// 444: v_cvt_pk_u8_f32 v6, v6, 3, v15
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, v15); }
	// 445: v_cvt_pk_u8_f32 v8, v16, 3, v12
	if (ex) { v8 = cvt_pk_u8(F(v16), 0x00000003u, v12); }
	// 446: v_mul_f32_e32 v11, v7, v42
	if (ex) { float r0 = esc_fmul(F(v7), F(v42)); v11 = U(r0); }
	// 447: v_cvt_pk_u8_f32 v7, v14, 0, v13
	if (ex) { v7 = cvt_pk_u8(F(v14), 0x00000000u, v13); }
	// 448: v_mov_b32_e32 v12, v10
	if (ex) { v12 = v10; }
	ex = ex && !(F(v9) >= F(0x00000000u)); // 449: v_cmpx_nge_f32_sdwa v9, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v10)); // 451: v_cmp_le_f32_e32 vcc, 0, v10
	// 452: v_add_f32_sdwa v9, -1.0, |v11| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v11))); v9 = U(r0); }
	// 453: v_cndmask_b32_sdwa v12, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v12 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v11)); // 454: v_cmp_le_f32_e32 vcc, 0, v11
	// 455: v_add_f32_sdwa v9, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v9 = U(r0); }
	// 456: v_cndmask_b32_sdwa v11, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v11 = (m106 ? U((-F(v9))) : v9); }
	ex = m0; // 457: s_mov_b64 exec, s[0:1]
	// 458: v_fma_f32 v9, 0.5, v11, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v11), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v9 = U(cl); }
	// 459: v_mul_f32_e32 v4, 0x3a83126f, v4
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v4)); v4 = U(r0); }
	// 460: v_fma_f32 v10, 0.5, v12, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v12), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v10 = U(cl); }
	// 461: v_mul_f32_e32 v5, 0x3a83126f, v5
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v5)); v5 = U(r0); }
	// 462: v_max_f32_sdwa v3, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v3 = U(cl); }
	// 463: v_mad_f32 v9, 0x437f0000, v9, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v9); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 464: v_mul_f32_e32 v11, 0x3a83126f, v0
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v0)); v11 = U(r0); }
	// 465: v_mad_f32 v10, 0x437f0000, v10, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 466: v_cvt_pkrtz_f16_f32_e32 v0, v4, v5
	if (ex) { v0 = pkrtz(F(v4), F(v5)); }
	// 467: v_mad_f32 v12, 0x41700000, v3, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v3); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 468: v_cvt_u32_f32_sdwa v4, v9 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v4 = (v4 & 0xff00ffffu) | ((cvt_u32(F(v9)) & 0xffu) << 16u); }
	// 469: v_cvt_pkrtz_f16_f32_e64 v3, v11, 0
	if (ex) { v3 = pkrtz(F(v11), F(0x00000000u)); }
	// 470: v_cvt_u32_f32_e32 v5, v10
	if (ex) { v5 = cvt_u32(F(v10)); }
	// 471: v_cvt_pkrtz_f16_f32_e32 v1, v21, v1
	if (ex) { v1 = pkrtz(F(v21), F(v1)); }
	// 472: v_cvt_u32_f32_e32 v9, v12
	if (ex) { v9 = cvt_u32(F(v12)); }
	// 473: v_lshlrev_b32_sdwa v2, 8, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v2 = (((v4 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 474: v_and_or_b32 v2, 0xff, v5, v2
	if (ex) { v2 = ((0x000000ffu & v5) | v2); }
	// 475: v_lshl_or_b32 v2, v9, 16, v2
	if (ex) { v2 = ((v9 << (0x00000010u & 31u)) | v2); }
	// 476: v_and_b32_e32 v2, 0xf0ffffff, v2
	if (ex) { v2 = (0xf0ffffffu & v2); }
	ex = m90; // 477: s_mov_b64 exec, s[90:91]
	if (ex) mrt0 = uvec4(v7, 0u, 0u, 0u); // 478: exp mrt0 v7, off, off, off vm
	if (ex) mrt1 = uvec4(v8, 0u, 0u, 0u); // 479: exp mrt1 v8, off, off, off
	if (ex) mrt2 = uvec4(v6, 0u, 0u, 0u); // 480: exp mrt2 v6, off, off, off
	if (ex) mrt3 = uvec4(v2, 0u, 0u, 0u); // 481: exp mrt3 v2, off, off, off
	if (ex) mrt4 = uvec4(v1, 0u, 0u, 0u); // 482: exp mrt4 v1, v1, off, off compr
	if (ex) mrt5 = uvec4(v0, v3, 0u, 0u); // 483: exp mrt5 v0, v0, v3, v3 done compr
}
