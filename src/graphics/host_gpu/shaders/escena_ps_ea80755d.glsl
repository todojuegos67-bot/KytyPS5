// GENERADO por tools/rn/escena/gen.py desde ea80755d93bde018 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m62 = ex; // 5: s_mov_b64 s[62:63], exec
	ex = esc_exec_vivo(); // 6: s_wqm_b64 exec, exec
	// 8: s_load_dwordx4 s[44:47], s[60:61], 0x88
	s44 = ubo(0);
	s45 = ubo(1);
	s46 = ubo(2);
	s47 = ubo(3);
	if (ex) v7 = imov(1, 3, 2); // 9: v_interp_mov_f32_e32 v7, p0, attr1.w
	if (ex) v4 = imov(1, 3, 1); // 10: v_interp_mov_f32_e32 v4, p20, attr1.w
	if (ex) v6 = imov(1, 3, 0); // 11: v_interp_mov_f32_e32 v6, p10, attr1.w
	if (ex) v39 = imov(1, 2, 2); // 12: v_interp_mov_f32_e32 v39, p0, attr1.z
	if (ex) v41 = imov(1, 2, 0); // 13: v_interp_mov_f32_e32 v41, p10, attr1.z
	if (ex) v40 = imov(1, 2, 1); // 14: v_interp_mov_f32_e32 v40, p20, attr1.z
	// 15: v_fma_mix_f32 v9, 1.0, v4, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v7))); v9 = U(r0); }
	// 16: v_fma_mix_f32 v5, 1.0, v6, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v7))); v5 = U(r0); }
	if (ex) v24 = imov(3, 2, 2); // 17: v_interp_mov_f32_e32 v24, p0, attr3.z
	if (ex) v26 = imov(3, 2, 1); // 18: v_interp_mov_f32_e32 v26, p20, attr3.z
	if (ex) v10 = imov(3, 1, 0); // 19: v_interp_mov_f32_e32 v10, p10, attr3.y
	// 20: s_load_dwordx2 vcc, s[60:61], 0x9c
	s106 = ubo(4);
	s107 = ubo(5);
	// 21: v_fma_mix_f32 v11, v0, v5, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32(v7)); v11 = U(r0); }
	if (ex) v15 = imov(3, 0, 1); // 22: v_interp_mov_f32_e32 v15, p20, attr3.x
	// 26: v_mac_f32_e32 v11, v9, v1
	if (ex) { precise float r0 = F(v9) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	if (ex) v9 = imov(3, 0, 2); // 27: v_interp_mov_f32_e32 v9, p0, attr3.x
	// 28: v_fma_mix_f32 v8, 1.0, v6, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v7 >> 16u)))); v8 = U(r0); }
	// 29: v_fma_mix_f32 v6, 1.0, v4, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v7 >> 16u)))); v6 = U(r0); }
	if (ex) v4 = imov(3, 0, 0); // 30: v_interp_mov_f32_e32 v4, p10, attr3.x
	// 32: v_mad_f32 v13, vcc_hi, v11, s46
	if (ex) { precise float r0 = F(s107) * F(v11); precise float r1 = r0 + F(s46); v13 = U(r1); }
	// 33: v_fma_mix_f32 v14, 1.0, v15, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v9))); v14 = U(r0); }
	if (ex) v25 = imov(3, 2, 0); // 34: v_interp_mov_f32_e32 v25, p10, attr3.z
	// 35: v_fma_mix_f32 v15, 1.0, v15, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v9 >> 16u)))); v15 = U(r0); }
	// 36: v_fma_mix_f32 v12, 1.0, v4, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v9))); v12 = U(r0); }
	// 37: v_fma_mix_f32 v5, 1.0, v4, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v9 >> 16u)))); v5 = U(r0); }
	if (ex) v4 = imov(3, 1, 1); // 38: v_interp_mov_f32_e32 v4, p20, attr3.y
	// 40: s_load_dwordx4 s[52:55], s[60:61], 0xf8
	s52 = ubo(6);
	s53 = ubo(7);
	s54 = ubo(8);
	s55 = ubo(9);
	// 41: v_fma_mix_f32 v16, 1.0, v25, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v24))); v16 = U(r0); }
	// 43: v_fma_mix_f32 v27, v0, v12, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v12), f16tof32(v9)); v27 = U(r0); }
	// 44: v_fma_mix_f32 v12, 1.0, v26, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v26), (-f16tof32(v24))); v12 = U(r0); }
	// 45: v_fma_mix_f32 v29, v0, v8, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v7 >> 16u))); v29 = U(r0); }
	// 46: v_fma_mix_f32 v7, 1.0, v41, -v39 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v41 >> 16u)), (-f16tof32((v39 >> 16u)))); v7 = U(r0); }
	// 47: v_fma_mix_f32 v30, v0, v16, v24 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32(v24)); v30 = U(r0); }
	// 48: v_fma_mix_f32 v28, v0, v5, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v9 >> 16u))); v28 = U(r0); }
	if (ex) v5 = imov(3, 1, 2); // 49: v_interp_mov_f32_e32 v5, p0, attr3.y
	// 50: v_mac_f32_e32 v27, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 51: v_fma_mix_f32 v7, v0, v7, v39 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v7), f16tof32((v39 >> 16u))); v7 = U(r0); }
	// 52: v_mac_f32_e32 v30, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 53: v_mac_f32_e32 v29, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 54: v_fma_mix_f32 v6, 1.0, v40, -v39 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v40 >> 16u)), (-f16tof32((v39 >> 16u)))); v6 = U(r0); }
	// 55: v_fma_mix_f32 v8, 1.0, v10, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v5 >> 16u)))); v8 = U(r0); }
	// 56: v_fma_mix_f32 v14, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v14 = U(r0); }
	// 57: v_fma_mix_f32 v9, 1.0, v10, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v5))); v9 = U(r0); }
	// 58: v_fma_mix_f32 v16, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v16 = U(r0); }
	// 59: v_mad_f32 v10, v1, v6, v7
	if (ex) { precise float r0 = F(v1) * F(v6); precise float r1 = r0 + F(v7); v10 = U(r1); }
	// 60: v_fma_mix_f32 v31, v0, v8, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v5 >> 16u))); v31 = U(r0); }
	// 61: v_mul_f32_e32 v18, v27, v30
	if (ex) { float r0 = esc_fmul(F(v27), F(v30)); v18 = U(r0); }
	// 62: v_fma_mix_f32 v32, v0, v9, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v5)); v32 = U(r0); }
	// 63: v_mac_f32_e32 v28, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 64: v_mad_f32 v12, vcc_lo, v10, s45
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + F(s45); v12 = U(r1); }
	// 65: image_sample v[4:6], v[10:11], s[28:35], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 66: s_load_dwordx2 vcc, s[60:61], 0x10c
	s106 = ubo(10);
	s107 = ubo(11);
	// 68: image_sample v[7:9], v[10:11], s[36:43], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 69: v_mad_f32 v15, vcc_hi, v11, s54
	if (ex) { precise float r0 = F(s107) * F(v11); precise float r1 = r0 + F(s54); v15 = U(r1); }
	// 70: image_sample v[22:23], v[12:13], s[20:27], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v12), F(v13))); if (ex) { v22 = U(r[0]); v23 = U(r[1]); } }
	// 71: v_mac_f32_e32 v31, v14, v1
	if (ex) { precise float r0 = F(v14) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 72: v_mad_f32 v14, vcc_lo, v10, s53
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + F(s53); v14 = U(r1); }
	// 73: v_mac_f32_e32 v32, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
	if (ex) v16 = imov(2, 0, 2); // 74: v_interp_mov_f32_e32 v16, p0, attr2.x
	// 75: s_load_dwordx2 s[58:59], s[60:61], 0x17c
	s58 = ubo(12);
	s59 = ubo(13);
	// 76: v_mul_f32_e32 v19, v29, v31
	if (ex) { float r0 = esc_fmul(F(v29), F(v31)); v19 = U(r0); }
	// 77: image_sample v[20:21], v[14:15], s[12:19], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v14), F(v15))); if (ex) { v20 = U(r[0]); v21 = U(r[1]); } }
	// 78: v_mac_f32_e64 v18, -v28, v31
	if (ex) { precise float r0 = (-F(v28)) * F(v31); precise float r1 = r0 + F(v18); v18 = U(r1); }
	// 80: v_cvt_f32_i32_e32 v43, v16
	if (ex) { v43 = U(float(int(v16))); }
	// 81: v_mac_f32_e64 v19, -v27, v32
	if (ex) { precise float r0 = (-F(v27)) * F(v32); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 82: s_load_dword s68, s[60:61], 0xb8
	s68 = ubo(14);
	// 83: s_load_dword vcc_lo, s[60:61], 0x198
	s106 = ubo(15);
	// 84: v_rcp_f32_e32 v46, s47
	if (ex) { v46 = U((1.0 / flush(F(s47)))); }
	// 85: s_load_dword s69, s[60:61], 0x128
	s69 = ubo(16);
	// 86: v_rcp_f32_e32 v45, s55
	if (ex) { v45 = U((1.0 / flush(F(s55)))); }
	// 87: v_mul_f32_e32 v36, v28, v32
	if (ex) { float r0 = esc_fmul(F(v28), F(v32)); v36 = U(r0); }
	// 88: s_load_dword s66, s[60:61], 0x3c
	s66 = ubo(17);
	// 89: v_mul_f32_e32 v34, v43, v18
	if (ex) { float r0 = esc_fmul(F(v43), F(v18)); v34 = U(r0); }
	// 90: v_mul_f32_e32 v33, v43, v19
	if (ex) { float r0 = esc_fmul(F(v43), F(v19)); v33 = U(r0); }
	// 91: v_mov_b32_e32 v38, 0
	if (ex) { v38 = 0x00000000u; }
	// 92: v_mac_f32_e64 v36, -v29, v30
	if (ex) { precise float r0 = (-F(v29)) * F(v30); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 93: v_mov_b32_e32 v35, 0
	if (ex) { v35 = 0x00000000u; }
	// 94: v_mov_b32_e32 v37, 0
	if (ex) { v37 = 0x00000000u; }
	// 96: s_load_dwordx4 s[0:3], s[60:61], 0x168
	s0 = ubo(18);
	s1 = ubo(19);
	s2 = ubo(20);
	s3 = ubo(21);
	// 97: v_mul_f32_e32 v36, v43, v36
	if (ex) { float r0 = esc_fmul(F(v43), F(v36)); v36 = U(r0); }
	// 99: v_mad_f32 v17, s59, v11, s2
	if (ex) { precise float r0 = F(s59) * F(v11); precise float r1 = r0 + F(s2); v17 = U(r1); }
	// 100: v_mad_f32 v16, s58, v10, s1
	if (ex) { precise float r0 = F(s58) * F(v10); precise float r1 = r0 + F(s1); v16 = U(r1); }
	// 101: v_rcp_f32_e32 v42, s3
	if (ex) { v42 = U((1.0 / flush(F(s3)))); }
	s67 = 0x3f800000u; // 102: s_mov_b32 s67, 1.0
	// 103: image_sample v[18:19], v[16:17], s[4:11], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v16), F(v17))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); } }
	// 105: v_mad_f32 v44, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
	// 106: v_mad_f32 v43, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
	// 108: v_mad_f32 v9, 2.0, s68, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s68); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 109: v_mad_f32 v7, 2.0, s69, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s69); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 111: v_mad_f32 v22, 2.0, v22, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + F(0xbf800000u); v22 = U(r1); }
	// 112: v_mad_f32 v23, 2.0, v23, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v23); precise float r1 = r0 + F(0xbf800000u); v23 = U(r1); }
	// 113: v_mul_f32_e32 v49, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v49 = U(r0); }
	// 114: v_add_f32_e32 v47, -1.0, v9
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v9)); v47 = U(r0); }
	// 115: v_add_f32_e32 v9, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v9 = U(r0); }
	// 116: v_mul_f32_e32 v48, v22, v22
	if (ex) { float r0 = esc_fmul(F(v22), F(v22)); v48 = U(r0); }
	// 117: v_mad_f32 v7, 2.0, vcc_lo, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v8); v7 = U(r1); }
	// 118: v_mac_f32_e32 v49, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 120: v_mad_f32 v4, 2.0, v20, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v20); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 121: s_load_dword vcc_lo, s[60:61], 0x1fc
	s106 = ubo(22);
	// 122: v_mac_f32_e32 v48, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 123: v_mad_f32 v5, 2.0, v21, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v21); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 124: v_sub_f32_e32 v8, 1.0, v49
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v49)); v8 = U(r0); }
	// 126: v_rcp_f32_e32 v50, vcc_lo
	if (ex) { v50 = U((1.0 / flush(F(s106)))); }
	// 127: s_load_dwordx2 vcc, s[60:61], 0x210
	s106 = ubo(23);
	s107 = ubo(24);
	// 128: v_sub_f32_e32 v48, 1.0, v48
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v48)); v48 = U(r0); }
	// 129: v_mul_f32_sdwa v20, v46, v47 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v46), F(v47)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 130: v_max_f32_e32 v8, 0, v8
	if (ex) { v8 = U(fmax_e(F(0x00000000u), F(v8))); }
	// 131: v_mul_f32_e32 v47, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v47 = U(r0); }
	// 133: v_mul_f32_sdwa v50, vcc_lo, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v50)); float cl = clamp(r0, 0.0, 1.0); v50 = U(cl); }
	// 134: v_max_f32_e32 v49, 0, v48
	if (ex) { v49 = U(fmax_e(F(0x00000000u), F(v48))); }
	// 135: v_add_f32_e32 v46, -1.0, v7
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v7)); v46 = U(r0); }
	// 136: v_sqrt_f32_e32 v48, v8
	if (ex) { v48 = U(sqrt(flush(F(v8)))); }
	// 137: v_mac_f32_e32 v47, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 138: v_mul_f32_sdwa v21, v45, v9 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v45), F(v9)); float cl = clamp(r0, 0.0, 1.0); v21 = U(cl); }
	// 139: v_sqrt_f32_e32 v49, v49
	if (ex) { v49 = U(sqrt(flush(F(v49)))); }
	// 140: v_mul_f32_e32 v45, s44, v20
	if (ex) { float r0 = esc_fmul(F(s44), F(v20)); v45 = U(r0); }
	// 141: v_mul_f32_e32 v51, vcc_hi, v50
	if (ex) { float r0 = esc_fmul(F(s107), F(v50)); v51 = U(r0); }
	// 142: v_mul_f32_e32 v50, v48, v22
	if (ex) { float r0 = esc_fmul(F(v48), F(v22)); v50 = U(r0); }
	// 143: v_sub_f32_e32 v47, 1.0, v47
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v47)); v47 = U(r0); }
	// 144: v_mul_f32_e32 v44, v49, v44
	if (ex) { float r0 = esc_fmul(F(v49), F(v44)); v44 = U(r0); }
	// 145: v_mul_f32_e32 v43, v49, v43
	if (ex) { float r0 = esc_fmul(F(v49), F(v43)); v43 = U(r0); }
	// 146: v_mul_f32_e32 v22, v48, v23
	if (ex) { float r0 = esc_fmul(F(v48), F(v23)); v22 = U(r0); }
	// 147: v_madak_f32 v23, v48, v49, 0x358637bd
	if (ex) { precise float r0 = F(v48) * F(v49); precise float r1 = r0 + F(0x358637bdu); v23 = U(r1); }
	// 149: v_mad_f32 v7, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v7 = U(r1); }
	// 150: v_mac_f32_e32 v44, v45, v50
	if (ex) { precise float r0 = F(v45) * F(v50); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 151: v_mad_f32 v8, 2.0, v19, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + F(0xbf800000u); v8 = U(r1); }
	// 152: v_mac_f32_e32 v43, v45, v22
	if (ex) { precise float r0 = F(v45) * F(v22); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 153: v_mul_f32_e32 v9, s52, v21
	if (ex) { float r0 = esc_fmul(F(s52), F(v21)); v9 = U(r0); }
	// 154: v_mul_f32_sdwa v19, v42, v46 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v42), F(v46)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 155: v_max_f32_e32 v42, 0, v47
	if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v47))); }
	// 156: v_mul_f32_e32 v46, v7, v7
	if (ex) { float r0 = esc_fmul(F(v7), F(v7)); v46 = U(r0); }
	m106 = ex && (F(s66) < F(v51)); // 157: v_cmp_lt_f32_e32 vcc, s66, v51
	// 158: v_mul_f32_e32 v22, s0, v19
	if (ex) { float r0 = esc_fmul(F(s0), F(v19)); v22 = U(r0); }
	// 159: v_sqrt_f32_e32 v45, v42
	if (ex) { v45 = U(sqrt(flush(F(v42)))); }
	// 160: v_mul_f32_e32 v42, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v42 = U(r0); }
	// 161: v_mac_f32_e32 v46, v8, v8
	if (ex) { precise float r0 = F(v8) * F(v8); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 162: v_mac_f32_e32 v42, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 163: v_sub_f32_e32 v46, 1.0, v46
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v46)); v46 = U(r0); }
	// 164: v_mac_f32_e32 v42, v23, v23
	if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 165: v_max_f32_e32 v46, 0, v46
	if (ex) { v46 = U(fmax_e(F(0x00000000u), F(v46))); }
	// 166: v_rsq_f32_e32 v47, v42
	if (ex) { v47 = U(inversesqrt(flush(F(v42)))); }
	// 167: v_sqrt_f32_e32 v42, v46
	if (ex) { v42 = U(sqrt(flush(F(v46)))); }
	// 168: v_mul_f32_e32 v46, v47, v45
	if (ex) { float r0 = esc_fmul(F(v47), F(v45)); v46 = U(r0); }
	// 169: v_mul_f32_e32 v47, v47, v23
	if (ex) { float r0 = esc_fmul(F(v47), F(v23)); v47 = U(r0); }
	// 170: v_mul_f32_e32 v48, v46, v44
	if (ex) { float r0 = esc_fmul(F(v46), F(v44)); v48 = U(r0); }
	// 171: v_mul_f32_e32 v4, v47, v4
	if (ex) { float r0 = esc_fmul(F(v47), F(v4)); v4 = U(r0); }
	// 172: v_mul_f32_e32 v43, v46, v43
	if (ex) { float r0 = esc_fmul(F(v46), F(v43)); v43 = U(r0); }
	// 173: v_mul_f32_e32 v44, v47, v5
	if (ex) { float r0 = esc_fmul(F(v47), F(v5)); v44 = U(r0); }
	// 174: v_madak_f32 v5, v45, v47, 0x358637bd
	if (ex) { precise float r0 = F(v45) * F(v47); precise float r1 = r0 + F(0x358637bdu); v5 = U(r1); }
	// 175: v_mac_f32_e32 v48, v9, v4
	if (ex) { precise float r0 = F(v9) * F(v4); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 176: v_mac_f32_e32 v43, v9, v44
	if (ex) { precise float r0 = F(v9) * F(v44); precise float r1 = r0 + F(v43); v43 = U(r1); }
	// 177: v_mul_f32_e32 v23, v48, v48
	if (ex) { float r0 = esc_fmul(F(v48), F(v48)); v23 = U(r0); }
	// 178: v_mac_f32_e32 v23, v43, v43
	if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 179: v_mac_f32_e32 v23, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 180: v_rsq_f32_e32 v23, v23
	if (ex) { v23 = U(inversesqrt(flush(F(v23)))); }
	// 181: v_mul_f32_e32 v5, v23, v5
	if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v5 = U(r0); }
	// 182: v_mul_f32_e32 v23, v23, v42
	if (ex) { float r0 = esc_fmul(F(v23), F(v42)); v23 = U(r0); }
	// 183: v_mul_f32_e32 v7, v5, v7
	if (ex) { float r0 = esc_fmul(F(v5), F(v7)); v7 = U(r0); }
	// 184: v_mul_f32_e32 v4, v23, v43
	if (ex) { float r0 = esc_fmul(F(v23), F(v43)); v4 = U(r0); }
	// 185: v_mul_f32_e32 v23, v23, v48
	if (ex) { float r0 = esc_fmul(F(v23), F(v48)); v23 = U(r0); }
	// 186: v_mul_f32_e32 v8, v5, v8
	if (ex) { float r0 = esc_fmul(F(v5), F(v8)); v8 = U(r0); }
	// 187: v_madak_f32 v5, v42, v5, 0x358637bd
	if (ex) { precise float r0 = F(v42) * F(v5); precise float r1 = r0 + F(0x358637bdu); v5 = U(r1); }
	// 188: v_mac_f32_e32 v23, v22, v7
	if (ex) { precise float r0 = F(v22) * F(v7); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 189: v_mac_f32_e32 v4, v22, v8
	if (ex) { precise float r0 = F(v22) * F(v8); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 190: v_mul_f32_e32 v8, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v8 = U(r0); }
	// 191: v_mac_f32_e32 v8, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 192: v_mac_f32_e32 v8, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 193: v_rsq_f32_e32 v9, v8
	if (ex) { v9 = U(inversesqrt(flush(F(v8)))); }
	// 194: v_mul_f32_e32 v8, v9, v23
	if (ex) { float r0 = esc_fmul(F(v9), F(v23)); v8 = U(r0); }
	// 195: v_mul_f32_e32 v7, v9, v5
	if (ex) { float r0 = esc_fmul(F(v9), F(v5)); v7 = U(r0); }
	// 196: v_mul_f32_e32 v9, v9, v4
	if (ex) { float r0 = esc_fmul(F(v9), F(v4)); v9 = U(r0); }
	bool c196 = subgroupAny(m106); // 197: s_cbranch_vccz 142 (por carril: de la ola, como el emulador)
	if (c196) {
		if (ex) v4 = imov(1, 1, 2); // 198: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v22 = imov(1, 1, 0); // 199: v_interp_mov_f32_e32 v22, p10, attr1.y
		// 200: v_fma_mix_f32 v23, 1.0, v41, -v39 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v41), (-f16tof32(v39))); v23 = U(r0); }
		if (ex) v5 = imov(1, 1, 1); // 201: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 202: v_fma_mix_f32 v35, 1.0, v40, -v39 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v40), (-f16tof32(v39))); v35 = U(r0); }
		// 203: s_load_dword vcc_lo, s[64:65], 0x2d8
		s106 = ubo(25);
		// 204: v_fma_mix_f32 v37, 1.0, v22, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v22 >> 16u)), (-f16tof32((v4 >> 16u)))); v37 = U(r0); }
		// 205: s_load_dwordx2 s[12:13], s[60:61], 0x200
		s12 = ubo(26);
		s13 = ubo(27);
		// 207: v_fma_mix_f32 v38, v0, v23, v39 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v39)); v38 = U(r0); }
		// 208: v_fma_mix_f32 v23, 1.0, v22, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v22), (-f16tof32(v4))); v23 = U(r0); }
		// 209: v_fma_mix_f32 v22, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v22 = U(r0); }
		// 210: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 211: s_load_dwordx2 s[14:15], s[60:61], 0x1d0
		s14 = ubo(28);
		s15 = ubo(29);
		// 212: v_mac_f32_e32 v38, v35, v1
		if (ex) { precise float r0 = F(v35) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 213: v_fma_mix_f32 v35, v0, v37, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32((v4 >> 16u))); v35 = U(r0); }
		// 214: v_fma_mix_f32 v4, v0, v23, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v4)); v4 = U(r0); }
		// 215: s_load_dwordx4 s[8:11], s[60:61], 0x1c0
		s8 = ubo(30);
		s9 = ubo(31);
		s10 = ubo(32);
		// 216: s_load_dword s67, s[60:61], 0x1f0
		s67 = ubo(33);
		// 218: v_add_f32_e32 v23, vcc_lo, v38
		if (ex) { float r0 = esc_fadd(F(s106), F(v38)); v23 = U(r0); }
		// 219: v_mac_f32_e32 v35, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 220: v_mac_f32_e32 v4, v22, v1
		if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 221: v_sub_f32_e32 v22, vcc_lo, v23
		if (ex) { float r0 = esc_fsub(F(s106), F(v23)); v22 = U(r0); }
		// 222: s_load_dwordx2 vcc, s[64:65], 0x2d0
		s106 = ubo(34);
		s107 = ubo(35);
		// 224: v_add_f32_e32 v4, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v4 = U(r0); }
		// 225: v_add_f32_e32 v5, vcc_hi, v35
		if (ex) { float r0 = esc_fadd(F(s107), F(v35)); v5 = U(r0); }
		// 226: v_sub_f32_e32 v35, vcc_lo, v4
		if (ex) { float r0 = esc_fsub(F(s106), F(v4)); v35 = U(r0); }
		// 227: s_load_dword vcc_lo, s[64:65], 0x300
		s106 = ubo(36);
		// 228: v_sub_f32_e32 v23, vcc_hi, v5
		if (ex) { float r0 = esc_fsub(F(s107), F(v5)); v23 = U(r0); }
		// 230: v_mad_f32 v4, vcc_lo, s12, v10
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v10); v4 = U(r1); }
		// 231: v_mad_f32 v5, vcc_lo, s13, v11
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v11); v5 = U(r1); }
		// 232: s_load_dwordx2 vcc, s[60:61], 0x1e0
		s106 = ubo(37);
		s107 = ubo(38);
		// 233: v_mul_f32_e32 v37, v35, v35
		if (ex) { float r0 = esc_fmul(F(v35), F(v35)); v37 = U(r0); }
		// 235: v_mul_f32_e32 v41, vcc_lo, v7
		if (ex) { float r0 = esc_fmul(F(s106), F(v7)); v41 = U(r0); }
		// 236: s_load_dword vcc_lo, s[60:61], 0x1d8
		s106 = ubo(39);
		// 237: image_sample v[4:5], v[4:5], s[0:7], s[48:51] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 238: v_mac_f32_e32 v37, v23, v23
		if (ex) { precise float r0 = F(v23) * F(v23); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 239: v_mac_f32_e32 v37, v22, v22
		if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 240: v_rsq_f32_e32 v40, v37
		if (ex) { v40 = U(inversesqrt(flush(F(v37)))); }
		// 242: v_sub_f32_sdwa v37, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v37 = U(r0); }
		// 243: s_load_dword vcc_lo, s[64:65], 0x970
		s106 = ubo(40);
		// 244: v_mul_f32_e32 v39, v40, v35
		if (ex) { float r0 = esc_fmul(F(v40), F(v35)); v39 = U(r0); }
		// 245: v_mul_f32_e32 v38, v40, v22
		if (ex) { float r0 = esc_fmul(F(v40), F(v22)); v38 = U(r0); }
		// 246: v_mul_f32_e32 v40, v40, v23
		if (ex) { float r0 = esc_fmul(F(v40), F(v23)); v40 = U(r0); }
		// 247: v_rcp_f32_e32 v37, v37
		if (ex) { v37 = U((1.0 / flush(F(v37)))); }
		// 249: v_mul_f32_sdwa v23, vcc_lo, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s8)); v23 = U(r0); }
		// 250: v_mul_f32_sdwa v35, vcc_lo, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s9)); v35 = U(r0); }
		// 251: v_mul_f32_sdwa v22, vcc_lo, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s106), F(s10)); v22 = U(r0); }
		// 253: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 254: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 255: v_mul_f32_e32 v42, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v42 = U(r0); }
		// 256: v_mac_f32_e32 v42, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 257: v_sub_f32_e32 v42, 1.0, v42
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v42)); v42 = U(r0); }
		// 258: v_max_f32_e32 v42, 0, v42
		if (ex) { v42 = U(fmax_e(F(0x00000000u), F(v42))); }
		// 259: v_sqrt_f32_e32 v42, v42
		if (ex) { v42 = U(sqrt(flush(F(v42)))); }
		// 260: v_mul_f32_e32 v44, v8, v42
		if (ex) { float r0 = esc_fmul(F(v8), F(v42)); v44 = U(r0); }
		// 261: v_mul_f32_e32 v45, v9, v42
		if (ex) { float r0 = esc_fmul(F(v9), F(v42)); v45 = U(r0); }
		// 262: v_madak_f32 v42, v7, v42, 0x358637bd
		if (ex) { precise float r0 = F(v7) * F(v42); precise float r1 = r0 + F(0x358637bdu); v42 = U(r1); }
		// 263: v_mac_f32_e32 v44, v4, v41
		if (ex) { precise float r0 = F(v4) * F(v41); precise float r1 = r0 + F(v44); v44 = U(r1); }
		// 264: v_mac_f32_e32 v45, v5, v41
		if (ex) { precise float r0 = F(v5) * F(v41); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 265: v_mul_f32_e32 v5, v44, v44
		if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v5 = U(r0); }
		// 266: v_mac_f32_e32 v5, v45, v45
		if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 267: v_mac_f32_e32 v5, v42, v42
		if (ex) { precise float r0 = F(v42) * F(v42); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 268: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 269: v_mad_f32 v43, v42, v5, -1.0
		if (ex) { precise float r0 = F(v42) * F(v5); precise float r1 = r0 + F(0xbf800000u); v43 = U(r1); }
		// 270: v_mul_f32_e32 v42, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v42 = U(r0); }
		// 271: v_mad_f32 v5, vcc_hi, v43, 1.0
		if (ex) { precise float r0 = F(s107) * F(v43); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 272: v_mul_f32_e32 v41, v42, v45
		if (ex) { float r0 = esc_fmul(F(v42), F(v45)); v41 = U(r0); }
		// 273: v_mul_f32_e32 v42, v42, v44
		if (ex) { float r0 = esc_fmul(F(v42), F(v44)); v42 = U(r0); }
		// 274: v_mul_f32_e32 v43, v31, v42
		if (ex) { float r0 = esc_fmul(F(v31), F(v42)); v43 = U(r0); }
		// 275: v_mul_f32_e32 v4, v30, v42
		if (ex) { float r0 = esc_fmul(F(v30), F(v42)); v4 = U(r0); }
		// 276: v_mul_f32_e32 v42, v32, v42
		if (ex) { float r0 = esc_fmul(F(v32), F(v42)); v42 = U(r0); }
		// 277: v_mac_f32_e32 v43, v41, v36
		if (ex) { precise float r0 = F(v41) * F(v36); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 278: v_mac_f32_e32 v4, v41, v33
		if (ex) { precise float r0 = F(v41) * F(v33); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 279: v_mac_f32_e32 v42, v41, v34
		if (ex) { precise float r0 = F(v41) * F(v34); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 280: v_mac_f32_e32 v43, v5, v27
		if (ex) { precise float r0 = F(v5) * F(v27); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 281: v_mac_f32_e32 v4, v5, v28
		if (ex) { precise float r0 = F(v5) * F(v28); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 282: v_mac_f32_e32 v42, v5, v29
		if (ex) { precise float r0 = F(v5) * F(v29); precise float r1 = r0 + F(v42); v42 = U(r1); }
		// 283: v_mul_f32_e32 v5, v42, v42
		if (ex) { float r0 = esc_fmul(F(v42), F(v42)); v5 = U(r0); }
		// 284: v_mul_f32_e32 v39, v42, v39
		if (ex) { float r0 = esc_fmul(F(v42), F(v39)); v39 = U(r0); }
		// 285: v_mac_f32_e32 v5, v43, v43
		if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 286: v_mac_f32_e32 v39, v40, v43
		if (ex) { precise float r0 = F(v40) * F(v43); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 287: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 288: v_mac_f32_e32 v39, v38, v4
		if (ex) { precise float r0 = F(v38) * F(v4); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 289: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 290: v_mul_f32_e32 v4, v5, v39
		if (ex) { float r0 = esc_fmul(F(v5), F(v39)); v4 = U(r0); }
		// 291: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 292: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 293: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 294: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 295: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 296: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 297: v_mul_f32_sdwa v5, v37, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v37), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 298: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 299: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 300: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 301: v_mul_f32_e32 v38, v23, v4
		if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v38 = U(r0); }
		// 302: v_mul_f32_e32 v35, v35, v4
		if (ex) { float r0 = esc_fmul(F(v35), F(v4)); v35 = U(r0); }
		// 303: v_mul_f32_e32 v37, v22, v4
		if (ex) { float r0 = esc_fmul(F(v22), F(v4)); v37 = U(r0); }
	}
	// 304: v_mul_f32_e32 v4, v8, v32
	if (ex) { float r0 = esc_fmul(F(v8), F(v32)); v4 = U(r0); }
	// 305: v_mul_f32_e32 v5, v8, v31
	if (ex) { float r0 = esc_fmul(F(v8), F(v31)); v5 = U(r0); }
	// 306: v_mul_f32_e32 v22, v8, v30
	if (ex) { float r0 = esc_fmul(F(v8), F(v30)); v22 = U(r0); }
	m0 = ex; // 307: s_mov_b64 s[0:1], exec
	// 308: v_mad_f32 v8, v9, v34, v4
	if (ex) { precise float r0 = F(v9) * F(v34); precise float r1 = r0 + F(v4); v8 = U(r1); }
	// 309: v_mad_f32 v4, v9, v36, v5
	if (ex) { precise float r0 = F(v9) * F(v36); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 310: v_mac_f32_e32 v22, v33, v9
	if (ex) { precise float r0 = F(v33) * F(v9); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 311: v_mac_f32_e32 v8, v29, v7
	if (ex) { precise float r0 = F(v29) * F(v7); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 312: v_mac_f32_e32 v4, v27, v7
	if (ex) { precise float r0 = F(v27) * F(v7); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 313: v_mad_f32 v5, v7, v28, v22
	if (ex) { precise float r0 = F(v7) * F(v28); precise float r1 = r0 + F(v22); v5 = U(r1); }
	// 314: v_mul_f32_e32 v7, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v7 = U(r0); }
	// 315: v_mac_f32_e32 v7, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 316: v_mac_f32_e32 v7, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 317: v_rsq_f32_e32 v22, v7
	if (ex) { v22 = U(inversesqrt(flush(F(v7)))); }
	// 318: v_mul_f32_e32 v8, v22, v8
	if (ex) { float r0 = esc_fmul(F(v22), F(v8)); v8 = U(r0); }
	// 319: v_mul_f32_e32 v9, v22, v5
	if (ex) { float r0 = esc_fmul(F(v22), F(v5)); v9 = U(r0); }
	// 320: v_mul_f32_e32 v7, v22, v4
	if (ex) { float r0 = esc_fmul(F(v22), F(v4)); v7 = U(r0); }
	// 321: v_mad_f32 v4, |v22|, |v4|, |v8|
	if (ex) { precise float r0 = abs(F(v22)) * abs(F(v4)); precise float r1 = r0 + abs(F(v8)); v4 = U(r1); }
	// 322: v_mac_f32_e64 v4, |v5|, |v22|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v22)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 323: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 324: v_mul_f32_e32 v5, v4, v9
	if (ex) { float r0 = esc_fmul(F(v4), F(v9)); v5 = U(r0); }
	// 325: v_mul_f32_e32 v8, v4, v8
	if (ex) { float r0 = esc_fmul(F(v4), F(v8)); v8 = U(r0); }
	// 326: v_mul_f32_e32 v30, v4, v7
	if (ex) { float r0 = esc_fmul(F(v4), F(v7)); v30 = U(r0); }
	// 327: v_mov_b32_e32 v4, v8
	if (ex) { v4 = v8; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 328: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 330: v_cmp_le_f32_e32 vcc, 0, v8
	// 331: v_add_f32_sdwa v4, -1.0, |v30| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v30))); v4 = U(r0); }
	// 332: v_add_f32_sdwa v5, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v5 = U(r0); }
	// 333: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v30)); // 334: v_cmp_le_f32_e32 vcc, 0, v30
	// 335: v_cndmask_b32_sdwa v30, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v30 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 336: s_mov_b64 exec, s[0:1]
	// 337: v_add_f32_sdwa v5, |v29|, |v27| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v29)), abs(F(v27))); v5 = U(r0); }
	// 338: v_add_f32_sdwa v5, v5, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v5), abs(F(v28))); v5 = U(r0); }
	// 339: v_rcp_f32_e32 v8, v5
	if (ex) { v8 = U((1.0 / flush(F(v5)))); }
	// 340: v_mul_f32_e32 v5, v8, v28
	if (ex) { float r0 = esc_fmul(F(v8), F(v28)); v5 = U(r0); }
	// 341: v_mul_f32_e32 v7, v8, v29
	if (ex) { float r0 = esc_fmul(F(v8), F(v29)); v7 = U(r0); }
	// 342: v_mul_f32_e32 v28, v8, v27
	if (ex) { float r0 = esc_fmul(F(v8), F(v27)); v28 = U(r0); }
	// 343: v_mov_b32_e32 v27, v7
	if (ex) { v27 = v7; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 344: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 346: v_cmp_le_f32_e32 vcc, 0, v7
	// 347: v_add_f32_sdwa v5, -1.0, |v28| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v28))); v5 = U(r0); }
	// 348: v_cndmask_b32_sdwa v27, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v27 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v28)); // 349: v_cmp_le_f32_e32 vcc, 0, v28
	// 350: v_add_f32_sdwa v5, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v5 = U(r0); }
	// 351: v_cndmask_b32_sdwa v28, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v28 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 352: s_mov_b64 exec, s[0:1]
	// 357: s_load_dword vcc_lo, s[60:61], 0x68
	s106 = ubo(41);
	// 360: s_load_dwordx4 s[56:59], s[60:61], 0x50
	s56 = ubo(42);
	s57 = ubo(43);
	s58 = ubo(44);
	// 361: v_fma_f32 v23, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 363: image_sample v[4:5], v[10:11], s[0:7], s[52:55] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 364: image_sample v22, v[12:13], s[16:23], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v12), F(v13))); if (ex) { v22 = U(r[1]); } }
	// 365: image_sample v13, v[14:15], s[32:39], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v14), F(v15))); if (ex) { v13 = U(r[1]); } }
	// 366: v_fma_mix_f32 v14, 1.0, v25, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v24 >> 16u)))); v14 = U(r0); }
	// 367: v_fma_f32 v25, 0.5, v28, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v28), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v25 = U(cl); }
	// 368: image_sample v12, v[16:17], s[40:47], s[52:55] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v16), F(v17))); if (ex) { v12 = U(r[1]); } }
	// 369: image_sample v[7:9], v[10:11], s[24:31], s[48:51] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 370: image_sample v15, v[10:11], s[8:15], s[48:51] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v10), F(v11))); if (ex) { v15 = U(r[0]); } }
	// 371: v_fma_mix_f32 v16, v0, v14, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v24 >> 16u))); v16 = U(r0); }
	// 372: v_fma_mix_f32 v10, 1.0, v26, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v26 >> 16u)), (-f16tof32((v24 >> 16u)))); v10 = U(r0); }
	// 373: v_mad_f32 v14, 0x437f0000, v25, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 374: v_fma_f32 v17, 0.5, v30, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v30), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 375: v_mul_f32_e32 v11, vcc_lo, v20
	if (ex) { float r0 = esc_fmul(F(s106), F(v20)); v11 = U(r0); }
	// 376: s_load_dword vcc_lo, s[60:61], 0xd8
	s106 = ubo(45);
	// 377: v_interp_p1_f32_e32 v20, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 378: v_mac_f32_e64 v16, v10, v1 clamp
	if (ex) { precise float r0 = F(v10) * F(v1); precise float r1 = r0 + F(v16); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
	// 379: v_cvt_u32_f32_sdwa v25, v14 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v25 = (v25 & 0xff00ffffu) | ((cvt_u32(F(v14)) & 0xffu) << 16u); }
	// 380: v_mad_f32 v17, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v17 = U(r1); }
	// 381: v_interp_p1_f32_e32 v24, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	if (ex) v20 = iattr(0, 0); // 382: v_interp_p2_f32_e32 v20, v1, attr0.x
	// 384: v_mul_f32_e32 v10, vcc_lo, v21
	if (ex) { float r0 = esc_fmul(F(s106), F(v21)); v10 = U(r0); }
	// 385: s_load_dword vcc_lo, s[60:61], 0x148
	s106 = ubo(46);
	// 386: v_cvt_u32_f32_e32 v18, v17
	if (ex) { v18 = cvt_u32(F(v17)); }
	if (ex) v24 = iattr(0, 2); // 387: v_interp_p2_f32_e32 v24, v1, attr0.z
	// 388: v_mad_f32 v21, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 389: v_interp_p1_f32_e32 v16, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 391: v_mul_f32_e32 v0, vcc_lo, v19
	if (ex) { float r0 = esc_fmul(F(s106), F(v19)); v0 = U(r0); }
	m106 = ex && !(F(v51) <= F(s66)); // 392: v_cmp_nle_f32_sdwa vcc, v51, s66 src0_sel:DWORD src1_sel:DWORD
	// 393: v_fma_f32 v19, 0.5, v27, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v27), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 394: v_rcp_f32_e32 v24, v24
	if (ex) { v24 = U((1.0 / flush(F(v24)))); }
	if (ex) v16 = iattr(0, 1); // 395: v_interp_p2_f32_e32 v16, v1, attr0.y
	// 396: v_cvt_u32_f32_e32 v21, v21
	if (ex) { v21 = cvt_u32(F(v21)); }
	// 397: v_cndmask_b32_e32 v1, 0, v51, vcc
	if (ex) { v1 = (m106 ? v51 : 0x00000000u); }
	// 398: s_load_dwordx2 vcc, s[60:61], 0x20
	s106 = ubo(47);
	s107 = ubo(48);
	// 399: v_mad_f32 v26, 0x437f0000, v19, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 401: v_mul_f32_sdwa v27, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v27 = U(r0); }
	// 402: v_mul_f32_e32 v19, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v19 = U(r0); }
	// 403: v_mul_f32_e32 v17, v24, v16
	if (ex) { float r0 = esc_fmul(F(v24), F(v16)); v17 = U(r0); }
	// 404: v_lshlrev_b32_sdwa v16, 8, v25 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v16 = (((v25 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 405: v_cvt_u32_f32_e32 v25, v26
	if (ex) { v25 = cvt_u32(F(v26)); }
	// 406: v_med3_f32 v20, 1.0, v27, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v27), F(0x00000000u)), 0.0, 1.0); v20 = U(cl); }
	// 407: v_and_b32_e32 v27, 0xfff, v18
	if (ex) { v27 = (0x00000fffu & v18); }
	// 408: v_mul_f32_e32 v26, v38, v1
	if (ex) { float r0 = esc_fmul(F(v38), F(v1)); v26 = U(r0); }
	// 409: v_lshl_or_b32 v21, v21, 4, 0x8001
	if (ex) { v21 = ((v21 << (0x00000004u & 31u)) | 0x00008001u); }
	// 410: v_and_or_b32 v25, 0xff, v25, v16
	if (ex) { v25 = ((0x000000ffu & v25) | v16); }
	// 411: v_mad_f32 v20, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 412: v_max_f32_sdwa v14, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v14 = U(cl); }
	// 413: v_mul_f32_e32 v16, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v16 = U(r0); }
	// 414: v_mad_f32 v26, 0x457ff000, v23, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v26 = U(r1); }
	// 415: v_mad_f32 v23, -0.5, v17, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v23 = U(r1); }
	// 416: v_cvt_u32_f32_e32 v28, v20
	if (ex) { v28 = cvt_u32(F(v20)); }
	// 417: v_mul_f32_e32 v20, v35, v1
	if (ex) { float r0 = esc_fmul(F(v35), F(v1)); v20 = U(r0); }
	// 418: v_mad_f32 v24, 0x41700000, v14, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 419: v_and_b32_e32 v14, 0xff0080f1, v21
	if (ex) { v14 = (0xff0080f1u & v21); }
	// 420: v_mul_f32_e32 v21, v37, v1
	if (ex) { float r0 = esc_fmul(F(v37), F(v1)); v21 = U(r0); }
	// 421: v_lshl_or_b32 v18, v28, 16, v25
	if (ex) { v18 = ((v28 << (0x00000010u & 31u)) | v25); }
	// 422: v_mul_f32_e32 v20, 0x3a83126f, v20
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v20)); v20 = U(r0); }
	// 423: v_mad_f32 v25, 0.5, v19, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v25 = U(r1); }
	// 424: v_cvt_u32_f32_e32 v28, v24
	if (ex) { v28 = cvt_u32(F(v24)); }
	// 425: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 426: v_lshlrev_b32_e32 v29, 12, v27
	if (ex) { v29 = (v27 << (0x0000000cu & 31u)); }
	// 428: v_mul_f32_e32 v19, s58, v9
	if (ex) { float r0 = esc_fmul(F(s58), F(v9)); v19 = U(r0); }
	// 430: v_log_f32_sdwa v27, |v15| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v27 = U(log2(flush(abs(F(v15))))); }
	// 431: v_mul_f32_e32 v17, s57, v8
	if (ex) { float r0 = esc_fmul(F(s57), F(v8)); v17 = U(r0); }
	// 432: v_cvt_u32_f32_e32 v24, v26
	if (ex) { v24 = cvt_u32(F(v26)); }
	// 433: v_max_f32_sdwa v26, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v26 = U(cl); }
	// 434: v_log_f32_sdwa v19, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v19 = U(log2(flush(abs(F(v19))))); }
	// 435: s_load_dwordx2 vcc, s[64:65], 0x2a8
	s106 = ubo(49);
	s107 = ubo(50);
	// 436: v_log_f32_sdwa v17, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v17))))); }
	// 437: v_mul_f32_e32 v21, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v21 = U(r0); }
	// 439: v_mad_f32 v23, v3, vcc_hi, -v23
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v23)); v23 = U(r1); }
	// 440: v_mul_f32_e32 v15, 0x3ee8ba2e, v19
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v19)); v15 = U(r0); }
	// 441: v_mul_f32_e32 v19, 0x3ee8ba2e, v27
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v27)); v19 = U(r0); }
	// 442: v_mul_f32_e32 v17, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v17 = U(r0); }
	// 443: v_mad_f32 v25, vcc_lo, v2, -v25
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v25)); v25 = U(r1); }
	// 444: v_mul_f32_e32 v30, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v30 = U(r0); }
	// 445: v_and_or_b32 v24, 0xfff, v24, v29
	if (ex) { v24 = ((0x00000fffu & v24) | v29); }
	// 446: v_mul_f32_e32 v26, 0x437f0000, v26
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v26)); v26 = U(r0); }
	// 447: v_cvt_pkrtz_f16_f32_e32 v2, v16, v20
	if (ex) { v2 = pkrtz(F(v16), F(v20)); }
	// 448: v_mul_f32_e32 v16, s56, v7
	if (ex) { float r0 = esc_fmul(F(s56), F(v7)); v16 = U(r0); }
	// 449: v_cvt_pkrtz_f16_f32_e64 v3, v21, 0
	if (ex) { v3 = pkrtz(F(v21), F(0x00000000u)); }
	// 450: v_cvt_pkrtz_f16_f32_e32 v6, v25, v23
	if (ex) { v6 = pkrtz(F(v25), F(v23)); }
	// 451: v_and_b32_e32 v21, 0xf0ffffff, v18
	if (ex) { v21 = (0xf0ffffffu & v18); }
	// 452: v_min_f32_e32 v18, v5, v22
	if (ex) { v18 = U(fmin_e(F(v5), F(v22))); }
	// 453: v_log_f32_sdwa v16, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v16 = U(log2(flush(abs(F(v16))))); }
	// 454: v_cvt_pk_u8_f32 v7, v26, 3, v24
	if (ex) { v7 = cvt_pk_u8(F(v26), 0x00000003u, v24); }
	// 455: v_sub_f32_e32 v18, v18, v5
	if (ex) { float r0 = esc_fsub(F(v18), F(v5)); v18 = U(r0); }
	// 456: v_mad_f32 v20, v11, v18, v5
	if (ex) { precise float r0 = F(v11) * F(v18); precise float r1 = r0 + F(v5); v20 = U(r1); }
	// 457: v_exp_f32_sdwa v18, v19 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v19))), 0.0, 1.0); v18 = U(cl); }
	// 458: v_exp_f32_e32 v5, v15
	if (ex) { v5 = U(exp2(flush(F(v15)))); }
	// 459: v_min_f32_e32 v13, v13, v20
	if (ex) { v13 = U(fmin_e(F(v13), F(v20))); }
	// 460: v_mad_f32 v15, 0x41700000, v18, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 461: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 462: v_mul_f32_e32 v18, 0x3ee8ba2e, v16
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v16)); v18 = U(r0); }
	// 463: v_exp_f32_e32 v16, v17
	if (ex) { v16 = U(exp2(flush(F(v17)))); }
	// 464: v_sub_f32_e32 v13, v13, v20
	if (ex) { float r0 = esc_fsub(F(v13), F(v20)); v13 = U(r0); }
	// 465: v_cvt_u32_f32_e32 v15, v15
	if (ex) { v15 = cvt_u32(F(v15)); }
	// 466: v_exp_f32_e32 v17, v18
	if (ex) { v17 = U(exp2(flush(F(v18)))); }
	// 467: v_mac_f32_e32 v20, v13, v10
	if (ex) { precise float r0 = F(v13) * F(v10); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 468: v_lshl_or_b32 v14, v15, 16, v14
	if (ex) { v14 = ((v15 << (0x00000010u & 31u)) | v14); }
	// 469: v_mul_f32_e32 v10, 0x437f0000, v16
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v16)); v10 = U(r0); }
	// 470: v_mul_f32_e32 v11, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v11 = U(r0); }
	// 471: v_min_f32_e32 v12, v12, v20
	if (ex) { v12 = U(fmin_e(F(v12), F(v20))); }
	// 472: v_and_b32_e32 v14, 0xff0f80f1, v14
	if (ex) { v14 = (0xff0f80f1u & v14); }
	// 473: v_sub_f32_e32 v12, v12, v20
	if (ex) { float r0 = esc_fsub(F(v12), F(v20)); v12 = U(r0); }
	// 474: v_lshl_or_b32 v8, v28, 20, v14
	if (ex) { v8 = ((v28 << (0x00000014u & 31u)) | v14); }
	// 475: v_mac_f32_e32 v20, v12, v0
	if (ex) { precise float r0 = F(v12) * F(v0); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 476: v_cvt_pk_u8_f32 v0, v30, 3, v8
	if (ex) { v0 = cvt_pk_u8(F(v30), 0x00000003u, v8); }
	// 477: v_mad_f32 v4, v20, s67, -v20
	if (ex) { precise float r0 = F(v20) * F(s67); precise float r1 = r0 + (-F(v20)); v4 = U(r1); }
	// 478: v_mac_f32_e32 v20, v4, v1
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 479: v_mul_f32_e32 v1, 0x437f0000, v20
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v20)); v1 = U(r0); }
	// 480: v_cvt_pk_u8_f32 v1, v1, 3, 0
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000003u, 0x00000000u); }
	// 481: v_cvt_pk_u8_f32 v1, v5, 2, v1
	if (ex) { v1 = cvt_pk_u8(F(v5), 0x00000002u, v1); }
	// 482: v_cvt_pk_u8_f32 v1, v10, 1, v1
	if (ex) { v1 = cvt_pk_u8(F(v10), 0x00000001u, v1); }
	// 483: v_cvt_pk_u8_f32 v1, v11, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v11), 0x00000000u, v1); }
	ex = m62; // 484: s_mov_b64 exec, s[62:63]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 485: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v7, 0u, 0u, 0u); // 486: exp mrt1 v7, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 487: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v21, 0u, 0u, 0u); // 488: exp mrt3 v21, off, off, off
	if (ex) mrt4 = uvec4(v6, 0u, 0u, 0u); // 489: exp mrt4 v6, v6, off, off compr
	if (ex) mrt5 = uvec4(v2, v3, 0u, 0u); // 490: exp mrt5 v2, v2, v3, v3 done compr
}
