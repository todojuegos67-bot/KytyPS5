// GENERADO por tools/rn/escena/gen.py desde 1bd3f3bddd8f484e (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	m74 = ex; // 3: s_mov_b64 s[74:75], exec
	ex = esc_exec_vivo(); // 4: s_wqm_b64 exec, exec
	// 6: s_load_dword vcc_lo, s[72:73], 0x1d8
	s106 = ubo(0);
	// 7: s_load_dwordx2 s[4:5], s[72:73], 0x1e4
	s4 = ubo(1);
	s5 = ubo(2);
	// 8: s_load_dword s80, s[72:73], 0x3c
	s80 = ubo(3);
	s56 = 0x00000000u; // 9: s_mov_b32 s56, 0
	// 11: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s57 = 0x00000000u; // 12: s_mov_b32 s57, 0
	s58 = 0x00000000u; // 13: s_mov_b32 s58, 0
	// 14: v_mul_f32_sdwa v4, s4, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s4), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 15: v_mul_f32_e32 v25, s5, v4
	if (ex) { float r0 = esc_fmul(F(s5), F(v4)); v25 = U(r0); }
	m106 = ex && (F(s80) < F(v25)); // 16: v_cmp_lt_f32_e32 vcc, s80, v25
	bool c16 = subgroupAny(m106); // 17: s_cbranch_vccz 2 (por carril: de la ola, como el emulador)
	if (c16) {
		// 18: s_load_dwordx4 s[56:59], s[72:73], 0x1c0
		s56 = ubo(4);
		s57 = ubo(5);
		s58 = ubo(6);
	}
	// 20: s_load_dwordx4 s[44:47], s[72:73], 0x98
	s44 = ubo(7);
	s45 = ubo(8);
	s46 = ubo(9);
	s47 = ubo(10);
	if (ex) v5 = imov(1, 3, 2); // 21: v_interp_mov_f32_e32 v5, p0, attr1.w
	if (ex) v6 = imov(1, 3, 0); // 22: v_interp_mov_f32_e32 v6, p10, attr1.w
	if (ex) v4 = imov(1, 3, 1); // 23: v_interp_mov_f32_e32 v4, p20, attr1.w
	if (ex) v37 = imov(1, 2, 2); // 24: v_interp_mov_f32_e32 v37, p0, attr1.z
	if (ex) v39 = imov(1, 2, 0); // 25: v_interp_mov_f32_e32 v39, p10, attr1.z
	if (ex) v38 = imov(1, 2, 1); // 26: v_interp_mov_f32_e32 v38, p20, attr1.z
	// 27: v_fma_mix_f32 v9, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v9 = U(r0); }
	// 28: v_fma_mix_f32 v7, 1.0, v4, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v5))); v7 = U(r0); }
	if (ex) v28 = imov(3, 0, 2); // 29: v_interp_mov_f32_e32 v28, p0, attr3.x
	// 30: v_fma_mix_f32 v8, 1.0, v39, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v39 >> 16u)), (-f16tof32((v37 >> 16u)))); v8 = U(r0); }
	// 31: v_fma_mix_f32 v6, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v6 = U(r0); }
	// 32: v_fma_mix_f32 v14, v0, v9, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32(v5)); v14 = U(r0); }
	// 33: s_load_dwordx2 vcc, s[72:73], 0xac
	s106 = ubo(11);
	s107 = ubo(12);
	// 34: v_fma_mix_f32 v4, 1.0, v4, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v5 >> 16u)))); v4 = U(r0); }
	// 35: v_fma_mix_f32 v13, v0, v8, v37 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v37 >> 16u))); v13 = U(r0); }
	if (ex) v8 = imov(3, 0, 0); // 36: v_interp_mov_f32_e32 v8, p10, attr3.x
	// 37: v_mac_f32_e32 v14, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 38: v_fma_mix_f32 v7, 1.0, v38, -v37 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v38 >> 16u)), (-f16tof32((v37 >> 16u)))); v7 = U(r0); }
	// 39: v_fma_mix_f32 v5, v0, v6, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v6), f16tof32((v5 >> 16u))); v5 = U(r0); }
	// 43: v_mad_f32 v11, vcc_hi, v14, s46
	if (ex) { precise float r0 = F(s107) * F(v14); precise float r1 = r0 + F(s46); v11 = U(r1); }
	// 44: v_mac_f32_e32 v13, v7, v1
	if (ex) { precise float r0 = F(v7) * F(v1); precise float r1 = r0 + F(v13); v13 = U(r1); }
	if (ex) v7 = imov(3, 0, 1); // 45: v_interp_mov_f32_e32 v7, p20, attr3.x
	// 49: v_mad_f32 v10, vcc_lo, v13, s45
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + F(s45); v10 = U(r1); }
	// 50: s_load_dwordx4 s[48:51], s[72:73], 0x108
	s48 = ubo(13);
	s49 = ubo(14);
	s50 = ubo(15);
	s51 = ubo(16);
	// 51: s_load_dwordx2 vcc, s[72:73], 0x11c
	s106 = ubo(17);
	s107 = ubo(18);
	// 53: s_load_dwordx4 s[52:55], s[72:73], 0x178
	s52 = ubo(19);
	s53 = ubo(20);
	s54 = ubo(21);
	s55 = ubo(22);
	// 55: image_sample v[23:24], v[10:11], s[20:27], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v23 = U(r[0]); v24 = U(r[1]); } }
	// 56: v_mad_f32 v18, vcc_hi, v14, s50
	if (ex) { precise float r0 = F(s107) * F(v14); precise float r1 = r0 + F(s50); v18 = U(r1); }
	// 57: v_mad_f32 v17, vcc_lo, v13, s49
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + F(s49); v17 = U(r1); }
	// 58: s_load_dwordx2 vcc, s[72:73], 0x18c
	s106 = ubo(23);
	s107 = ubo(24);
	if (ex) v26 = imov(3, 2, 2); // 60: v_interp_mov_f32_e32 v26, p0, attr3.z
	// 62: v_mad_f32 v16, vcc_hi, v14, s54
	if (ex) { precise float r0 = F(s107) * F(v14); precise float r1 = r0 + F(s54); v16 = U(r1); }
	// 63: image_sample v[21:22], v[17:18], s[28:35], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v17), F(v18))); if (ex) { v21 = U(r[0]); v22 = U(r[1]); } }
	// 64: v_mad_f32 v15, vcc_lo, v13, s53
	if (ex) { precise float r0 = F(s106) * F(v13); precise float r1 = r0 + F(s53); v15 = U(r1); }
	if (ex) v27 = imov(3, 2, 0); // 65: v_interp_mov_f32_e32 v27, p10, attr3.z
	if (ex) v31 = imov(3, 1, 2); // 66: v_interp_mov_f32_e32 v31, p0, attr3.y
	if (ex) v41 = imov(3, 1, 1); // 67: v_interp_mov_f32_e32 v41, p20, attr3.y
	// 68: v_fma_mix_f32 v30, 1.0, v8, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v28))); v30 = U(r0); }
	// 69: v_fma_mix_f32 v8, 1.0, v8, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v28 >> 16u)))); v8 = U(r0); }
	// 70: image_sample v[19:20], v[15:16], s[36:43], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v15), F(v16))); if (ex) { v19 = U(r[0]); v20 = U(r[1]); } }
	// 71: v_fma_mix_f32 v29, 1.0, v27, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v26))); v29 = U(r0); }
	// 72: v_fma_mix_f32 v44, 1.0, v41, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v41 >> 16u)), (-f16tof32((v31 >> 16u)))); v44 = U(r0); }
	// 73: v_rcp_f32_e32 v46, s47
	if (ex) { v46 = U((1.0 / flush(F(s47)))); }
	// 74: v_fma_mix_f32 v33, v0, v8, v28 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v28 >> 16u))); v33 = U(r0); }
	// 75: s_load_dword s2, s[72:73], 0xc8
	s2 = ubo(25);
	// 76: v_fma_mix_f32 v36, v0, v29, v26 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32(v26)); v36 = U(r0); }
	// 77: s_load_dword vcc_lo, s[72:73], 0x1a8
	s106 = ubo(26);
	// 78: v_fma_mix_f32 v34, v0, v30, v28 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v28)); v34 = U(r0); }
	// 79: v_mad_f32 v30, v1, v4, v5
	if (ex) { precise float r0 = F(v1) * F(v4); precise float r1 = r0 + F(v5); v30 = U(r1); }
	// 80: image_sample v[4:6], v[13:14], s[4:11], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 81: v_fma_mix_f32 v32, 1.0, v7, -v28 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v7), (-f16tof32(v28))); v32 = U(r0); }
	// 82: v_fma_mix_f32 v12, 1.0, v7, -v28 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v7 >> 16u)), (-f16tof32((v28 >> 16u)))); v12 = U(r0); }
	// 83: image_sample v[7:9], v[13:14], s[12:19], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	if (ex) v28 = imov(3, 2, 1); // 84: v_interp_mov_f32_e32 v28, p20, attr3.z
	// 85: v_fma_mix_f32 v43, 1.0, v41, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v41), (-f16tof32(v31))); v43 = U(r0); }
	// 86: v_mad_f32 v32, v1, v32, v34
	if (ex) { precise float r0 = F(v1) * F(v32); precise float r1 = r0 + F(v34); v32 = U(r1); }
	// 87: v_mad_f32 v12, v1, v12, v33
	if (ex) { precise float r0 = F(v1) * F(v12); precise float r1 = r0 + F(v33); v12 = U(r1); }
	if (ex) v33 = imov(3, 1, 0); // 88: v_interp_mov_f32_e32 v33, p10, attr3.y
	// 89: v_fma_mix_f32 v34, 1.0, v28, -v26 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v26))); v34 = U(r0); }
	// 90: v_rcp_f32_e32 v45, s51
	if (ex) { v45 = U((1.0 / flush(F(s51)))); }
	// 91: v_rcp_f32_e32 v40, s55
	if (ex) { v40 = U((1.0 / flush(F(s55)))); }
	// 92: v_mov_b32_e32 v29, 0
	if (ex) { v29 = 0x00000000u; }
	// 93: v_fma_mix_f32 v35, 1.0, v33, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v31 >> 16u)))); v35 = U(r0); }
	// 94: v_fma_mix_f32 v42, 1.0, v33, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v31))); v42 = U(r0); }
	// 95: v_mad_f32 v34, v1, v34, v36
	if (ex) { precise float r0 = F(v1) * F(v34); precise float r1 = r0 + F(v36); v34 = U(r1); }
	// 97: s_load_dword s0, s[72:73], 0x138
	s0 = ubo(27);
	// 98: v_fma_mix_f32 v36, v0, v35, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32((v31 >> 16u))); v36 = U(r0); }
	// 99: v_fma_mix_f32 v33, v0, v42, v31 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v42), f16tof32(v31)); v33 = U(r0); }
	if (ex) v42 = imov(2, 0, 2); // 100: v_interp_mov_f32_e32 v42, p0, attr2.x
	// 101: v_mov_b32_e32 v31, 0
	if (ex) { v31 = 0x00000000u; }
	// 103: s_load_dword s59, s[76:77], 0x970
	s59 = ubo(28);
	// 104: v_mac_f32_e32 v36, v44, v1
	if (ex) { precise float r0 = F(v44) * F(v1); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 105: v_mad_f32 v35, v1, v43, v33
	if (ex) { precise float r0 = F(v1) * F(v43); precise float r1 = r0 + F(v33); v35 = U(r1); }
	// 106: v_cvt_f32_i32_e32 v41, v42
	if (ex) { v41 = U(float(int(v42))); }
	// 107: v_mul_f32_e32 v42, v32, v34
	if (ex) { float r0 = esc_fmul(F(v32), F(v34)); v42 = U(r0); }
	// 108: v_mov_b32_e32 v33, 0
	if (ex) { v33 = 0x00000000u; }
	// 109: v_mul_f32_e32 v47, v30, v36
	if (ex) { float r0 = esc_fmul(F(v30), F(v36)); v47 = U(r0); }
	// 110: v_mul_f32_e32 v44, v12, v35
	if (ex) { float r0 = esc_fmul(F(v12), F(v35)); v44 = U(r0); }
	s81 = 0x3f800000u; // 111: s_mov_b32 s81, 1.0
	// 113: v_mad_f32 v49, 2.0, v24, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v24); precise float r1 = r0 + F(0xbf800000u); v49 = U(r1); }
	// 114: v_mad_f32 v43, v36, -v12, v42
	if (ex) { precise float r0 = F(v36) * (-F(v12)); precise float r1 = r0 + F(v42); v43 = U(r1); }
	// 115: v_mad_f32 v42, v34, -v30, v44
	if (ex) { precise float r0 = F(v34) * (-F(v30)); precise float r1 = r0 + F(v44); v42 = U(r1); }
	// 116: v_mad_f32 v44, v35, -v32, v47
	if (ex) { precise float r0 = F(v35) * (-F(v32)); precise float r1 = r0 + F(v47); v44 = U(r1); }
	// 117: v_mul_f32_e32 v52, v41, v43
	if (ex) { float r0 = esc_fmul(F(v41), F(v43)); v52 = U(r0); }
	// 118: v_mul_f32_e32 v53, v41, v42
	if (ex) { float r0 = esc_fmul(F(v41), F(v42)); v53 = U(r0); }
	// 119: v_mul_f32_e32 v54, v41, v44
	if (ex) { float r0 = esc_fmul(F(v41), F(v44)); v54 = U(r0); }
	// 121: v_mad_f32 v47, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v47 = U(r1); }
	// 122: v_mad_f32 v48, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v48 = U(r1); }
	// 124: v_mad_f32 v4, 2.0, s0, v7
	if (ex) { precise float r0 = F(0x40000000u) * F(s0); precise float r1 = r0 + F(v7); v4 = U(r1); }
	// 125: v_mad_f32 v5, 2.0, s2, v9
	if (ex) { precise float r0 = F(0x40000000u) * F(s2); precise float r1 = r0 + F(v9); v5 = U(r1); }
	// 126: v_mad_f32 v9, 2.0, v23, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v23); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 127: v_mul_f32_e32 v51, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v51 = U(r0); }
	// 128: v_mad_f32 v23, 2.0, vcc_lo, v8
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v8); v23 = U(r1); }
	// 129: s_load_dword vcc_lo, s[72:73], 0x24c
	s106 = ubo(29);
	// 130: v_add_f32_e32 v24, -1.0, v5
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v5)); v24 = U(r0); }
	// 131: v_add_f32_e32 v5, -1.0, v4
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v4)); v5 = U(r0); }
	// 132: v_mul_f32_e32 v4, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v4 = U(r0); }
	// 133: v_mac_f32_e32 v51, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 134: v_add_f32_e32 v50, -1.0, v23
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v23)); v50 = U(r0); }
	// 135: v_mul_f32_sdwa v7, v46, v24 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v46), F(v24)); float cl = clamp(r0, 0.0, 1.0); v7 = U(cl); }
	// 136: v_mad_f32 v23, 2.0, v21, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v21); precise float r1 = r0 + F(0xbf800000u); v23 = U(r1); }
	// 137: v_mac_f32_e32 v4, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 138: v_sub_f32_e32 v46, 1.0, v51
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v51)); v46 = U(r0); }
	// 139: v_mad_f32 v24, 2.0, v22, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + F(0xbf800000u); v24 = U(r1); }
	// 140: v_mul_f32_e32 v8, s44, v7
	if (ex) { float r0 = esc_fmul(F(s44), F(v7)); v8 = U(r0); }
	// 141: v_mul_f32_e32 v51, v23, v23
	if (ex) { float r0 = esc_fmul(F(v23), F(v23)); v51 = U(r0); }
	// 142: v_sub_f32_e32 v21, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v21 = U(r0); }
	// 143: v_max_f32_e32 v46, 0, v46
	if (ex) { v46 = U(fmax_e(F(0x00000000u), F(v46))); }
	// 145: v_rcp_f32_e32 v55, vcc_lo
	if (ex) { v55 = U((1.0 / flush(F(s106)))); }
	// 146: s_load_dwordx2 vcc, s[72:73], 0x260
	s106 = ubo(30);
	s107 = ubo(31);
	// 147: v_mac_f32_e32 v51, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 148: v_mad_f32 v4, 2.0, v20, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v20); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 149: v_sqrt_f32_e32 v22, v46
	if (ex) { v22 = U(sqrt(flush(F(v46)))); }
	// 150: v_mul_f32_sdwa v20, v45, v5 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v45), F(v5)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 152: v_mul_f32_sdwa v44, vcc_lo, v55 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v55)); float cl = clamp(r0, 0.0, 1.0); v44 = U(cl); }
	// 153: v_mad_f32 v5, 2.0, v19, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 154: v_max_f32_e32 v19, 0, v21
	if (ex) { v19 = U(fmax_e(F(0x00000000u), F(v21))); }
	// 155: v_mul_f32_e32 v9, v22, v9
	if (ex) { float r0 = esc_fmul(F(v22), F(v9)); v9 = U(r0); }
	// 156: v_mul_f32_e32 v49, v22, v49
	if (ex) { float r0 = esc_fmul(F(v22), F(v49)); v49 = U(r0); }
	// 157: v_sub_f32_e32 v21, 1.0, v51
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v51)); v21 = U(r0); }
	// 158: v_mul_f32_e32 v45, s48, v20
	if (ex) { float r0 = esc_fmul(F(s48), F(v20)); v45 = U(r0); }
	// 159: v_sqrt_f32_e32 v46, v19
	if (ex) { v46 = U(sqrt(flush(F(v19)))); }
	// 160: v_mul_f32_e32 v51, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v51 = U(r0); }
	// 161: v_mul_f32_sdwa v19, v40, v50 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v40), F(v50)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 162: v_max_f32_e32 v21, 0, v21
	if (ex) { v21 = U(fmax_e(F(0x00000000u), F(v21))); }
	// 163: v_mul_f32_e32 v55, vcc_hi, v44
	if (ex) { float r0 = esc_fmul(F(s107), F(v44)); v55 = U(r0); }
	// 164: v_mul_f32_e32 v47, v46, v47
	if (ex) { float r0 = esc_fmul(F(v46), F(v47)); v47 = U(r0); }
	// 165: v_mul_f32_e32 v48, v46, v48
	if (ex) { float r0 = esc_fmul(F(v46), F(v48)); v48 = U(r0); }
	// 166: v_madak_f32 v46, v22, v46, 0x358637bd
	if (ex) { precise float r0 = F(v22) * F(v46); precise float r1 = r0 + F(0x358637bdu); v46 = U(r1); }
	// 167: v_mac_f32_e32 v51, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 168: v_mul_f32_e32 v40, s52, v19
	if (ex) { float r0 = esc_fmul(F(s52), F(v19)); v40 = U(r0); }
	// 169: v_mac_f32_e32 v47, v8, v9
	if (ex) { precise float r0 = F(v8) * F(v9); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 170: v_mac_f32_e32 v48, v8, v49
	if (ex) { precise float r0 = F(v8) * F(v49); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 171: v_sqrt_f32_e32 v49, v21
	if (ex) { v49 = U(sqrt(flush(F(v21)))); }
	// 172: v_sub_f32_e32 v8, 1.0, v51
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v51)); v8 = U(r0); }
	m106 = ex && (F(s80) < F(v55)); // 173: v_cmp_lt_f32_e32 vcc, s80, v55
	// 174: v_mul_f32_e32 v50, v47, v47
	if (ex) { float r0 = esc_fmul(F(v47), F(v47)); v50 = U(r0); }
	// 175: v_max_f32_e32 v22, 0, v8
	if (ex) { v22 = U(fmax_e(F(0x00000000u), F(v8))); }
	// 176: v_mac_f32_e32 v50, v48, v48
	if (ex) { precise float r0 = F(v48) * F(v48); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 177: v_sqrt_f32_e32 v43, v22
	if (ex) { v43 = U(sqrt(flush(F(v22)))); }
	// 178: v_mac_f32_e32 v50, v46, v46
	if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 179: v_rsq_f32_e32 v42, v50
	if (ex) { v42 = U(inversesqrt(flush(F(v50)))); }
	// 180: v_mul_f32_e32 v41, v42, v49
	if (ex) { float r0 = esc_fmul(F(v42), F(v49)); v41 = U(r0); }
	// 181: v_mul_f32_e32 v42, v42, v46
	if (ex) { float r0 = esc_fmul(F(v42), F(v46)); v42 = U(r0); }
	// 182: v_mul_f32_e32 v44, v41, v47
	if (ex) { float r0 = esc_fmul(F(v41), F(v47)); v44 = U(r0); }
	// 183: v_mul_f32_e32 v23, v42, v23
	if (ex) { float r0 = esc_fmul(F(v42), F(v23)); v23 = U(r0); }
	// 184: v_mul_f32_e32 v41, v41, v48
	if (ex) { float r0 = esc_fmul(F(v41), F(v48)); v41 = U(r0); }
	// 185: v_mul_f32_e32 v46, v42, v24
	if (ex) { float r0 = esc_fmul(F(v42), F(v24)); v46 = U(r0); }
	// 186: v_madak_f32 v24, v49, v42, 0x358637bd
	if (ex) { precise float r0 = F(v49) * F(v42); precise float r1 = r0 + F(0x358637bdu); v24 = U(r1); }
	// 187: v_mac_f32_e32 v44, v45, v23
	if (ex) { precise float r0 = F(v45) * F(v23); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 188: v_mac_f32_e32 v41, v45, v46
	if (ex) { precise float r0 = F(v45) * F(v46); precise float r1 = r0 + F(v41); v41 = U(r1); }
	// 189: v_mul_f32_e32 v42, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v42 = U(r0); }
	// 190: v_mac_f32_e32 v42, v41, v41
	if (ex) { precise float r0 = F(v41) * F(v41); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 191: v_mac_f32_e32 v42, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v42); v42 = U(r1); }
	// 192: v_rsq_f32_e32 v42, v42
	if (ex) { v42 = U(inversesqrt(flush(F(v42)))); }
	// 193: v_mul_f32_e32 v24, v42, v24
	if (ex) { float r0 = esc_fmul(F(v42), F(v24)); v24 = U(r0); }
	// 194: v_mul_f32_e32 v42, v42, v43
	if (ex) { float r0 = esc_fmul(F(v42), F(v43)); v42 = U(r0); }
	// 195: v_mul_f32_e32 v5, v24, v5
	if (ex) { float r0 = esc_fmul(F(v24), F(v5)); v5 = U(r0); }
	// 196: v_mul_f32_e32 v44, v42, v44
	if (ex) { float r0 = esc_fmul(F(v42), F(v44)); v44 = U(r0); }
	// 197: v_mul_f32_e32 v45, v42, v41
	if (ex) { float r0 = esc_fmul(F(v42), F(v41)); v45 = U(r0); }
	// 198: v_mul_f32_e32 v42, v24, v4
	if (ex) { float r0 = esc_fmul(F(v24), F(v4)); v42 = U(r0); }
	// 199: v_madak_f32 v4, v43, v24, 0x358637bd
	if (ex) { precise float r0 = F(v43) * F(v24); precise float r1 = r0 + F(0x358637bdu); v4 = U(r1); }
	// 200: v_mac_f32_e32 v44, v40, v5
	if (ex) { precise float r0 = F(v40) * F(v5); precise float r1 = r0 + F(v44); v44 = U(r1); }
	// 201: v_mac_f32_e32 v45, v40, v42
	if (ex) { precise float r0 = F(v40) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
	// 202: v_mul_f32_e32 v23, v44, v44
	if (ex) { float r0 = esc_fmul(F(v44), F(v44)); v23 = U(r0); }
	// 203: v_mac_f32_e32 v23, v45, v45
	if (ex) { precise float r0 = F(v45) * F(v45); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 204: v_mac_f32_e32 v23, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 205: v_rsq_f32_e32 v41, v23
	if (ex) { v41 = U(inversesqrt(flush(F(v23)))); }
	// 206: v_mul_f32_e32 v24, v41, v44
	if (ex) { float r0 = esc_fmul(F(v41), F(v44)); v24 = U(r0); }
	// 207: v_mul_f32_e32 v40, v41, v45
	if (ex) { float r0 = esc_fmul(F(v41), F(v45)); v40 = U(r0); }
	// 208: v_mul_f32_e32 v23, v41, v4
	if (ex) { float r0 = esc_fmul(F(v41), F(v4)); v23 = U(r0); }
	bool c208 = subgroupAny(m106); // 209: s_cbranch_vccz 140 (por carril: de la ola, como el emulador)
	if (c208) {
		if (ex) v4 = imov(1, 1, 2); // 210: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v29 = imov(1, 1, 0); // 211: v_interp_mov_f32_e32 v29, p10, attr1.y
		// 212: v_fma_mix_f32 v33, 1.0, v39, -v37 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v39), (-f16tof32(v37))); v33 = U(r0); }
		if (ex) v5 = imov(1, 1, 1); // 213: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 214: v_fma_mix_f32 v31, 1.0, v38, -v37 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v38), (-f16tof32(v37))); v31 = U(r0); }
		// 215: s_load_dword vcc_lo, s[76:77], 0x2d8
		s106 = ubo(32);
		// 216: s_load_dwordx2 s[12:13], s[72:73], 0x250
		s12 = ubo(33);
		s13 = ubo(34);
		// 217: v_fma_mix_f32 v39, v0, v33, v37 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32(v37)); v39 = U(r0); }
		// 218: v_fma_mix_f32 v37, 1.0, v29, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v4))); v37 = U(r0); }
		// 219: v_fma_mix_f32 v33, 1.0, v29, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v4 >> 16u)))); v33 = U(r0); }
		// 221: s_load_dwordx2 s[14:15], s[72:73], 0x220
		s14 = ubo(35);
		s15 = ubo(36);
		// 222: v_mac_f32_e32 v39, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
		// 223: v_fma_mix_f32 v38, v0, v37, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v37), f16tof32(v4)); v38 = U(r0); }
		// 224: v_fma_mix_f32 v31, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v31 = U(r0); }
		// 225: v_fma_mix_f32 v41, v0, v33, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v33), f16tof32((v4 >> 16u))); v41 = U(r0); }
		// 226: v_fma_mix_f32 v4, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v4 = U(r0); }
		// 228: v_add_f32_e32 v5, vcc_lo, v39
		if (ex) { float r0 = esc_fadd(F(s106), F(v39)); v5 = U(r0); }
		// 229: s_load_dwordx4 s[8:11], s[72:73], 0x210
		s8 = ubo(37);
		s9 = ubo(38);
		s10 = ubo(39);
		// 230: v_mac_f32_e32 v38, v31, v1
		if (ex) { precise float r0 = F(v31) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
		// 232: v_mul_f32_sdwa v29, s59, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s59), F(s8)); v29 = U(r0); }
		// 233: v_mac_f32_e32 v41, v4, v1
		if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 234: v_sub_f32_e32 v39, vcc_lo, v5
		if (ex) { float r0 = esc_fsub(F(s106), F(v5)); v39 = U(r0); }
		// 235: s_load_dwordx2 vcc, s[76:77], 0x2d0
		s106 = ubo(40);
		s107 = ubo(41);
		// 236: v_mul_f32_sdwa v33, s59, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s59), F(s9)); v33 = U(r0); }
		// 238: v_add_f32_e32 v5, vcc_lo, v38
		if (ex) { float r0 = esc_fadd(F(s106), F(v38)); v5 = U(r0); }
		// 239: v_add_f32_e32 v4, vcc_hi, v41
		if (ex) { float r0 = esc_fadd(F(s107), F(v41)); v4 = U(r0); }
		// 240: v_mul_f32_sdwa v37, s59, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s59), F(s10)); v37 = U(r0); }
		// 241: s_load_dword s81, s[72:73], 0x240
		s81 = ubo(42);
		// 242: v_sub_f32_e32 v38, vcc_lo, v5
		if (ex) { float r0 = esc_fsub(F(s106), F(v5)); v38 = U(r0); }
		// 243: s_load_dword vcc_lo, s[76:77], 0x300
		s106 = ubo(43);
		// 244: v_sub_f32_e32 v43, vcc_hi, v4
		if (ex) { float r0 = esc_fsub(F(s107), F(v4)); v43 = U(r0); }
		// 246: v_mad_f32 v4, vcc_lo, s12, v13
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v13); v4 = U(r1); }
		// 247: v_mad_f32 v5, vcc_lo, s13, v14
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v14); v5 = U(r1); }
		// 248: s_load_dwordx2 vcc, s[72:73], 0x230
		s106 = ubo(44);
		s107 = ubo(45);
		// 249: v_mul_f32_e32 v41, v38, v38
		if (ex) { float r0 = esc_fmul(F(v38), F(v38)); v41 = U(r0); }
		// 251: v_mul_f32_e32 v42, vcc_lo, v23
		if (ex) { float r0 = esc_fmul(F(s106), F(v23)); v42 = U(r0); }
		// 252: s_load_dword vcc_lo, s[72:73], 0x228
		s106 = ubo(46);
		// 253: image_sample v[4:5], v[4:5], s[0:7], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx5, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 255: v_sub_f32_sdwa v31, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v31 = U(r0); }
		// 256: v_mac_f32_e32 v41, v43, v43
		if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 257: v_rcp_f32_e32 v31, v31
		if (ex) { v31 = U((1.0 / flush(F(v31)))); }
		// 258: v_mac_f32_e32 v41, v39, v39
		if (ex) { precise float r0 = F(v39) * F(v39); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 259: v_rsq_f32_e32 v44, v41
		if (ex) { v44 = U(inversesqrt(flush(F(v41)))); }
		// 260: v_mul_f32_e32 v41, v44, v38
		if (ex) { float r0 = esc_fmul(F(v44), F(v38)); v41 = U(r0); }
		// 261: v_mul_f32_e32 v38, v44, v43
		if (ex) { float r0 = esc_fmul(F(v44), F(v43)); v38 = U(r0); }
		// 262: v_mul_f32_e32 v39, v44, v39
		if (ex) { float r0 = esc_fmul(F(v44), F(v39)); v39 = U(r0); }
		// 264: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 265: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 266: v_mul_f32_e32 v43, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v43 = U(r0); }
		// 267: v_mac_f32_e32 v43, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 268: v_sub_f32_e32 v43, 1.0, v43
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v43)); v43 = U(r0); }
		// 269: v_max_f32_e32 v43, 0, v43
		if (ex) { v43 = U(fmax_e(F(0x00000000u), F(v43))); }
		// 270: v_sqrt_f32_e32 v43, v43
		if (ex) { v43 = U(sqrt(flush(F(v43)))); }
		// 271: v_mul_f32_e32 v45, v24, v43
		if (ex) { float r0 = esc_fmul(F(v24), F(v43)); v45 = U(r0); }
		// 272: v_mul_f32_e32 v46, v40, v43
		if (ex) { float r0 = esc_fmul(F(v40), F(v43)); v46 = U(r0); }
		// 273: v_madak_f32 v43, v23, v43, 0x358637bd
		if (ex) { precise float r0 = F(v23) * F(v43); precise float r1 = r0 + F(0x358637bdu); v43 = U(r1); }
		// 274: v_mac_f32_e32 v45, v4, v42
		if (ex) { precise float r0 = F(v4) * F(v42); precise float r1 = r0 + F(v45); v45 = U(r1); }
		// 275: v_mac_f32_e32 v46, v5, v42
		if (ex) { precise float r0 = F(v5) * F(v42); precise float r1 = r0 + F(v46); v46 = U(r1); }
		// 276: v_mul_f32_e32 v5, v45, v45
		if (ex) { float r0 = esc_fmul(F(v45), F(v45)); v5 = U(r0); }
		// 277: v_mac_f32_e32 v5, v46, v46
		if (ex) { precise float r0 = F(v46) * F(v46); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 278: v_mac_f32_e32 v5, v43, v43
		if (ex) { precise float r0 = F(v43) * F(v43); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 279: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 280: v_mad_f32 v44, v43, v5, -1.0
		if (ex) { precise float r0 = F(v43) * F(v5); precise float r1 = r0 + F(0xbf800000u); v44 = U(r1); }
		// 281: v_mul_f32_e32 v43, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v43 = U(r0); }
		// 282: v_mad_f32 v5, vcc_hi, v44, 1.0
		if (ex) { precise float r0 = F(s107) * F(v44); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 283: v_mul_f32_e32 v42, v43, v46
		if (ex) { float r0 = esc_fmul(F(v43), F(v46)); v42 = U(r0); }
		// 284: v_mul_f32_e32 v43, v43, v45
		if (ex) { float r0 = esc_fmul(F(v43), F(v45)); v43 = U(r0); }
		// 285: v_mul_f32_e32 v44, v36, v43
		if (ex) { float r0 = esc_fmul(F(v36), F(v43)); v44 = U(r0); }
		// 286: v_mul_f32_e32 v4, v34, v43
		if (ex) { float r0 = esc_fmul(F(v34), F(v43)); v4 = U(r0); }
		// 287: v_mul_f32_e32 v43, v35, v43
		if (ex) { float r0 = esc_fmul(F(v35), F(v43)); v43 = U(r0); }
		// 288: v_mac_f32_e32 v44, v42, v53
		if (ex) { precise float r0 = F(v42) * F(v53); precise float r1 = r0 + F(v44); v44 = U(r1); }
		// 289: v_mac_f32_e32 v4, v42, v54
		if (ex) { precise float r0 = F(v42) * F(v54); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 290: v_mac_f32_e32 v43, v42, v52
		if (ex) { precise float r0 = F(v42) * F(v52); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 291: v_mac_f32_e32 v44, v5, v32
		if (ex) { precise float r0 = F(v5) * F(v32); precise float r1 = r0 + F(v44); v44 = U(r1); }
		// 292: v_mac_f32_e32 v4, v5, v12
		if (ex) { precise float r0 = F(v5) * F(v12); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 293: v_mac_f32_e32 v43, v5, v30
		if (ex) { precise float r0 = F(v5) * F(v30); precise float r1 = r0 + F(v43); v43 = U(r1); }
		// 294: v_mul_f32_e32 v5, v43, v43
		if (ex) { float r0 = esc_fmul(F(v43), F(v43)); v5 = U(r0); }
		// 295: v_mul_f32_e32 v41, v43, v41
		if (ex) { float r0 = esc_fmul(F(v43), F(v41)); v41 = U(r0); }
		// 296: v_mac_f32_e32 v5, v44, v44
		if (ex) { precise float r0 = F(v44) * F(v44); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 297: v_mac_f32_e32 v41, v38, v44
		if (ex) { precise float r0 = F(v38) * F(v44); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 298: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 299: v_mac_f32_e32 v41, v39, v4
		if (ex) { precise float r0 = F(v39) * F(v4); precise float r1 = r0 + F(v41); v41 = U(r1); }
		// 300: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 301: v_mul_f32_e32 v4, v5, v41
		if (ex) { float r0 = esc_fmul(F(v5), F(v41)); v4 = U(r0); }
		// 302: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 303: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 304: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 305: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 306: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 307: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 308: v_mul_f32_sdwa v5, v31, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v31), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 309: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 310: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 311: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 312: v_mul_f32_e32 v31, v29, v4
		if (ex) { float r0 = esc_fmul(F(v29), F(v4)); v31 = U(r0); }
		// 313: v_mul_f32_e32 v29, v33, v4
		if (ex) { float r0 = esc_fmul(F(v33), F(v4)); v29 = U(r0); }
		// 314: v_mul_f32_e32 v33, v37, v4
		if (ex) { float r0 = esc_fmul(F(v37), F(v4)); v33 = U(r0); }
	}
	// 315: v_mul_f32_e32 v4, v24, v35
	if (ex) { float r0 = esc_fmul(F(v24), F(v35)); v4 = U(r0); }
	// 316: v_mul_f32_e32 v5, v24, v36
	if (ex) { float r0 = esc_fmul(F(v24), F(v36)); v5 = U(r0); }
	// 317: v_mul_f32_e32 v24, v24, v34
	if (ex) { float r0 = esc_fmul(F(v24), F(v34)); v24 = U(r0); }
	m0 = ex; // 318: s_mov_b64 s[0:1], exec
	// 319: v_mad_f32 v8, v40, v52, v4
	if (ex) { precise float r0 = F(v40) * F(v52); precise float r1 = r0 + F(v4); v8 = U(r1); }
	// 320: v_mad_f32 v4, v40, v53, v5
	if (ex) { precise float r0 = F(v40) * F(v53); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 321: v_mac_f32_e32 v24, v54, v40
	if (ex) { precise float r0 = F(v54) * F(v40); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 322: v_mac_f32_e32 v8, v30, v23
	if (ex) { precise float r0 = F(v30) * F(v23); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 323: v_mac_f32_e32 v4, v32, v23
	if (ex) { precise float r0 = F(v32) * F(v23); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 324: v_mac_f32_e32 v24, v12, v23
	if (ex) { precise float r0 = F(v12) * F(v23); precise float r1 = r0 + F(v24); v24 = U(r1); }
	// 325: v_mul_f32_e32 v9, v8, v8
	if (ex) { float r0 = esc_fmul(F(v8), F(v8)); v9 = U(r0); }
	// 326: v_mac_f32_e32 v9, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 327: v_mac_f32_e32 v9, v24, v24
	if (ex) { precise float r0 = F(v24) * F(v24); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 328: v_rsq_f32_e32 v23, v9
	if (ex) { v23 = U(inversesqrt(flush(F(v9)))); }
	// 329: v_mul_f32_e32 v9, v23, v8
	if (ex) { float r0 = esc_fmul(F(v23), F(v8)); v9 = U(r0); }
	// 330: v_mul_f32_e32 v22, v23, v24
	if (ex) { float r0 = esc_fmul(F(v23), F(v24)); v22 = U(r0); }
	// 331: v_mul_f32_e32 v8, v23, v4
	if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v8 = U(r0); }
	// 332: v_mad_f32 v4, |v23|, |v4|, |v9|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v4)); precise float r1 = r0 + abs(F(v9)); v4 = U(r1); }
	// 333: v_mac_f32_e64 v4, |v24|, |v23|
	if (ex) { precise float r0 = abs(F(v24)) * abs(F(v23)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 334: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 335: v_mul_f32_e32 v5, v4, v22
	if (ex) { float r0 = esc_fmul(F(v4), F(v22)); v5 = U(r0); }
	// 336: v_mul_f32_e32 v9, v4, v9
	if (ex) { float r0 = esc_fmul(F(v4), F(v9)); v9 = U(r0); }
	// 337: v_mul_f32_e32 v34, v4, v8
	if (ex) { float r0 = esc_fmul(F(v4), F(v8)); v34 = U(r0); }
	// 338: v_mov_b32_e32 v4, v9
	if (ex) { v4 = v9; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 339: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v9)); // 341: v_cmp_le_f32_e32 vcc, 0, v9
	// 342: v_add_f32_sdwa v4, -1.0, |v34| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v34))); v4 = U(r0); }
	// 343: v_add_f32_sdwa v5, -1.0, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v9))); v5 = U(r0); }
	// 344: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v34)); // 345: v_cmp_le_f32_e32 vcc, 0, v34
	// 346: v_cndmask_b32_sdwa v34, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v34 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 347: s_mov_b64 exec, s[0:1]
	// 348: v_add_f32_sdwa v5, |v30|, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v30)), abs(F(v32))); v5 = U(r0); }
	// 349: v_add_f32_sdwa v5, v5, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v5), abs(F(v12))); v5 = U(r0); }
	// 350: v_rcp_f32_e32 v9, v5
	if (ex) { v9 = U((1.0 / flush(F(v5)))); }
	// 351: v_mul_f32_e32 v5, v9, v12
	if (ex) { float r0 = esc_fmul(F(v9), F(v12)); v5 = U(r0); }
	// 352: v_mul_f32_e32 v8, v9, v30
	if (ex) { float r0 = esc_fmul(F(v9), F(v30)); v8 = U(r0); }
	// 353: v_mul_f32_e32 v35, v9, v32
	if (ex) { float r0 = esc_fmul(F(v9), F(v32)); v35 = U(r0); }
	// 354: v_mov_b32_e32 v32, v8
	if (ex) { v32 = v8; }
	ex = ex && !(F(v5) >= F(0x00000000u)); // 355: v_cmpx_nge_f32_sdwa v5, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v8)); // 357: v_cmp_le_f32_e32 vcc, 0, v8
	// 358: v_add_f32_sdwa v5, -1.0, |v35| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v35))); v5 = U(r0); }
	// 359: v_cndmask_b32_sdwa v32, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v32 = (m106 ? U((-F(v5))) : v5); }
	m106 = ex && (F(0x00000000u) <= F(v35)); // 360: v_cmp_le_f32_e32 vcc, 0, v35
	// 361: v_add_f32_sdwa v5, -1.0, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v8))); v5 = U(r0); }
	// 362: v_cndmask_b32_sdwa v35, v5, -v5, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v35 = (m106 ? U((-F(v5))) : v5); }
	ex = m0; // 363: s_mov_b64 exec, s[0:1]
	// 370: s_load_dwordx2 s[78:79], s[72:73], 0x20
	s78 = ubo(47);
	s79 = ubo(48);
	// 371: s_load_dword vcc_lo, s[72:73], 0x78
	s106 = ubo(49);
	// 372: v_fma_f32 v30, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v30 = U(cl); }
	// 374: image_sample v[4:5], v[13:14], s[0:7], s[64:67] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v13), F(v14))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 375: image_sample v23, v[10:11], s[32:39], s[64:67] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v10), F(v11))); if (ex) { v23 = U(r[1]); } }
	// 376: image_sample v24, v[13:14], s[8:15], s[60:63] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v13), F(v14))); if (ex) { v24 = U(r[0]); } }
	// 377: image_sample v17, v[17:18], s[40:47], s[64:67] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v17), F(v18))); if (ex) { v17 = U(r[1]); } }
	// 378: image_sample v[10:12], v[13:14], s[16:23], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v13), F(v14))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 379: image_sample v15, v[15:16], s[48:55], s[64:67] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v15), F(v16))); if (ex) { v15 = U(r[1]); } }
	// 380: v_fma_f32 v18, 0.5, v35, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v35), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v18 = U(cl); }
	// 381: v_mul_f32_e32 v22, vcc_lo, v7
	if (ex) { float r0 = esc_fmul(F(s106), F(v7)); v22 = U(r0); }
	// 382: image_sample v[7:9], v[13:14], s[24:31], s[60:63] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx12, vec2(F(v13), F(v14))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 383: v_fma_mix_f32 v13, 1.0, v28, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v26 >> 16u)))); v13 = U(r0); }
	// 384: v_interp_p1_f32_e32 v28, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 385: s_load_dwordx4 s[68:71], s[72:73], 0x50
	s68 = ubo(50);
	s69 = ubo(51);
	s70 = ubo(52);
	// 386: v_fma_mix_f32 v16, 1.0, v27, -v26 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v26 >> 16u)))); v16 = U(r0); }
	// 387: v_fma_f32 v27, 0.5, v32, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v32), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v27 = U(cl); }
	// 388: v_interp_p1_f32_e32 v32, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	if (ex) v28 = iattr(0, 0); // 389: v_interp_p2_f32_e32 v28, v1, attr0.x
	// 390: s_load_dword vcc_lo, s[72:73], 0xe8
	s106 = ubo(53);
	// 391: v_fma_mix_f32 v26, v0, v16, v26 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v16), f16tof32((v26 >> 16u))); v26 = U(r0); }
	// 393: v_mul_f32_e32 v16, vcc_lo, v20
	if (ex) { float r0 = esc_fmul(F(s106), F(v20)); v16 = U(r0); }
	// 394: v_interp_p1_f32_e32 v20, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	if (ex) v32 = iattr(0, 1); // 395: v_interp_p2_f32_e32 v32, v1, attr0.y
	// 396: s_load_dword vcc_lo, s[72:73], 0x158
	s106 = ubo(54);
	// 397: v_mac_f32_e64 v26, v13, v1 clamp
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v26); float cl = clamp(r1, 0.0, 1.0); v26 = U(cl); }
	// 398: v_mad_f32 v13, 0x437f0000, v18, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	if (ex) v20 = iattr(0, 2); // 399: v_interp_p2_f32_e32 v20, v1, attr0.z
	// 400: v_mad_f32 v18, 0x437f0000, v27, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v27); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 402: v_mul_f32_e32 v14, vcc_lo, v19
	if (ex) { float r0 = esc_fmul(F(s106), F(v19)); v14 = U(r0); }
	m106 = ex && !(F(v55) <= F(s80)); // 403: v_cmp_nle_f32_sdwa vcc, v55, s80 src0_sel:DWORD src1_sel:DWORD
	// 404: v_cvt_u32_f32_sdwa v27, v13 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v27 = (v27 & 0xff00ffffu) | ((cvt_u32(F(v13)) & 0xffu) << 16u); }
	// 405: v_rcp_f32_e32 v20, v20
	if (ex) { v20 = U((1.0 / flush(F(v20)))); }
	// 406: v_mad_f32 v21, 0x41700000, v26, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v26); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 407: v_fma_f32 v19, 0.5, v34, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v34), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 408: v_mul_f32_sdwa v34, 2.0, s78 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s78)); v34 = U(r0); }
	// 409: v_lshlrev_b32_sdwa v27, 8, v27 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v27 = (((v27 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 410: v_mul_f32_e32 v32, v20, v32
	if (ex) { float r0 = esc_fmul(F(v20), F(v32)); v32 = U(r0); }
	// 411: v_cndmask_b32_e32 v13, 0, v55, vcc
	if (ex) { v13 = (m106 ? v55 : 0x00000000u); }
	// 412: v_cvt_u32_f32_e32 v35, v21
	if (ex) { v35 = cvt_u32(F(v21)); }
	// 413: s_load_dword vcc_lo, s[72:73], 0x60
	s106 = ubo(55);
	// 414: v_mad_f32 v0, 0x457ff000, v19, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 416: v_mul_f32_sdwa v26, s59, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s59), F(s106)); v26 = U(r0); }
	m106 = ex && !(F(v25) <= F(s80)); // 417: v_cmp_nle_f32_sdwa vcc, v25, s80 src0_sel:DWORD src1_sel:DWORD
	// 418: v_mad_f32 v1, 0x457ff000, v30, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v30); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 419: v_mad_f32 v36, -0.5, v32, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v32); precise float r1 = r0 + F(0x3f000000u); v36 = U(r1); }
	// 420: v_cvt_u32_f32_e32 v21, v0
	if (ex) { v21 = cvt_u32(F(v0)); }
	// 421: v_max_f32_sdwa v0, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v0 = U(cl); }
	// 422: v_med3_f32 v6, 1.0, v34, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v34), F(0x00000000u)), 0.0, 1.0); v6 = U(cl); }
	// 423: v_max_f32_sdwa v34, 0, s79 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s79)), 0.0, 1.0); v34 = U(cl); }
	// 424: v_cndmask_b32_e32 v19, 0, v25, vcc
	if (ex) { v19 = (m106 ? v25 : 0x00000000u); }
	// 425: v_lshl_or_b32 v25, v35, 4, 0x8001
	if (ex) { v25 = ((v35 << (0x00000004u & 31u)) | 0x00008001u); }
	// 426: v_mul_f32_e32 v35, v20, v28
	if (ex) { float r0 = esc_fmul(F(v20), F(v28)); v35 = U(r0); }
	// 427: v_cvt_u32_f32_e32 v28, v18
	if (ex) { v28 = cvt_u32(F(v18)); }
	// 428: v_mad_f32 v30, 0x41700000, v6, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v30 = U(r1); }
	// 429: v_mad_f32 v20, 0x41700000, v34, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v34); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 430: v_and_b32_e32 v25, 0xff0080f1, v25
	if (ex) { v25 = (0xff0080f1u & v25); }
	// 431: v_and_b32_e32 v21, 0xfff, v21
	if (ex) { v21 = (0x00000fffu & v21); }
	// 432: v_and_or_b32 v6, 0xff, v28, v27
	if (ex) { v6 = ((0x000000ffu & v28) | v27); }
	// 434: v_min_f32_e32 v34, v5, v23
	if (ex) { v34 = U(fmin_e(F(v5), F(v23))); }
	// 436: v_log_f32_sdwa v24, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v24 = U(log2(flush(abs(F(v24))))); }
	// 437: v_cvt_u32_f32_e32 v37, v30
	if (ex) { v37 = cvt_u32(F(v30)); }
	// 439: v_mul_f32_e32 v32, s70, v12
	if (ex) { float r0 = esc_fmul(F(s70), F(v12)); v32 = U(r0); }
	// 440: v_mul_f32_e32 v23, s69, v11
	if (ex) { float r0 = esc_fmul(F(s69), F(v11)); v23 = U(r0); }
	// 441: v_sub_f32_e32 v34, v34, v5
	if (ex) { float r0 = esc_fsub(F(v34), F(v5)); v34 = U(r0); }
	// 442: v_mul_f32_e32 v27, 0x3ee8ba2e, v24
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v24)); v27 = U(r0); }
	// 443: v_mul_f32_e32 v12, s68, v10
	if (ex) { float r0 = esc_fmul(F(s68), F(v10)); v12 = U(r0); }
	// 444: v_log_f32_sdwa v30, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v30 = U(log2(flush(abs(F(v32))))); }
	// 445: v_log_f32_sdwa v24, |v23| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v24 = U(log2(flush(abs(F(v23))))); }
	// 446: v_mad_f32 v34, v22, v34, v5
	if (ex) { precise float r0 = F(v22) * F(v34); precise float r1 = r0 + F(v5); v34 = U(r1); }
	// 447: v_exp_f32_sdwa v23, v27 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v27))), 0.0, 1.0); v23 = U(cl); }
	// 449: v_mad_f32 v5, -v26, v7, s56
	if (ex) { precise float r0 = (-F(v26)) * F(v7); precise float r1 = r0 + F(s56); v5 = U(r1); }
	// 450: v_mul_f32_e32 v27, 0x3ee8ba2e, v30
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v30)); v27 = U(r0); }
	// 451: v_log_f32_sdwa v12, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v12))))); }
	// 452: v_min_f32_e32 v28, v17, v34
	if (ex) { v28 = U(fmin_e(F(v17), F(v34))); }
	// 453: v_mad_f32 v30, 0x41700000, v23, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v23); precise float r1 = r0 + F(0x3f000000u); v30 = U(r1); }
	// 454: v_mad_f32 v23, -v26, v9, s58
	if (ex) { precise float r0 = (-F(v26)) * F(v9); precise float r1 = r0 + F(s58); v23 = U(r1); }
	// 455: v_mad_f32 v18, 0.5, v35, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v35); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 456: v_mul_f32_e32 v35, v26, v7
	if (ex) { float r0 = esc_fmul(F(v26), F(v7)); v35 = U(r0); }
	// 457: v_sub_f32_e32 v32, v28, v34
	if (ex) { float r0 = esc_fsub(F(v28), F(v34)); v32 = U(r0); }
	// 458: v_cvt_u32_f32_e32 v22, v30
	if (ex) { v22 = cvt_u32(F(v30)); }
	// 459: v_mad_f32 v7, -v26, v8, s57
	if (ex) { precise float r0 = (-F(v26)) * F(v8); precise float r1 = r0 + F(s57); v7 = U(r1); }
	// 460: v_mul_f32_e32 v8, v26, v8
	if (ex) { float r0 = esc_fmul(F(v26), F(v8)); v8 = U(r0); }
	// 461: v_mul_f32_e32 v26, v26, v9
	if (ex) { float r0 = esc_fmul(F(v26), F(v9)); v26 = U(r0); }
	// 462: v_mac_f32_e32 v34, v32, v16
	if (ex) { precise float r0 = F(v32) * F(v16); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 463: v_mul_f32_e32 v9, 0x3ee8ba2e, v24
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v24)); v9 = U(r0); }
	// 464: v_exp_f32_e32 v24, v27
	if (ex) { v24 = U(exp2(flush(F(v27)))); }
	// 465: v_mul_f32_e32 v12, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v12 = U(r0); }
	// 466: v_mac_f32_e32 v35, v5, v19
	if (ex) { precise float r0 = F(v5) * F(v19); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 467: v_min_f32_e32 v17, v15, v34
	if (ex) { v17 = U(fmin_e(F(v15), F(v34))); }
	// 468: v_exp_f32_e32 v9, v9
	if (ex) { v9 = U(exp2(flush(F(v9)))); }
	// 469: v_mul_f32_e32 v5, 0x437f0000, v24
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v24)); v5 = U(r0); }
	// 470: v_mac_f32_e32 v8, v7, v19
	if (ex) { precise float r0 = F(v7) * F(v19); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 471: v_mac_f32_e32 v26, v23, v19
	if (ex) { precise float r0 = F(v23) * F(v19); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 472: v_lshl_or_b32 v19, v22, 16, v25
	if (ex) { v19 = ((v22 << (0x00000010u & 31u)) | v25); }
	// 473: v_sub_f32_e32 v22, v17, v34
	if (ex) { float r0 = esc_fsub(F(v17), F(v34)); v22 = U(r0); }
	// 474: v_lshl_or_b32 v6, v37, 16, v6
	if (ex) { v6 = ((v37 << (0x00000010u & 31u)) | v6); }
	// 475: v_mad_f32 v17, v29, v13, v8
	if (ex) { precise float r0 = F(v29) * F(v13); precise float r1 = r0 + F(v8); v17 = U(r1); }
	// 476: v_cvt_u32_f32_e32 v38, v20
	if (ex) { v38 = cvt_u32(F(v20)); }
	// 477: v_and_b32_e32 v8, 0xff0f80f1, v19
	if (ex) { v8 = (0xff0f80f1u & v19); }
	// 478: v_mac_f32_e32 v34, v22, v14
	if (ex) { precise float r0 = F(v22) * F(v14); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 479: v_lshlrev_b32_e32 v21, 12, v21
	if (ex) { v21 = (v21 << (0x0000000cu & 31u)); }
	// 480: v_cvt_u32_f32_e32 v1, v1
	if (ex) { v1 = cvt_u32(F(v1)); }
	// 481: v_max_f32_sdwa v15, 0, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v4)), 0.0, 1.0); v15 = U(cl); }
	// 482: v_mul_f32_e32 v4, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v4 = U(r0); }
	// 483: v_mad_f32 v20, v34, s81, -v34
	if (ex) { precise float r0 = F(v34) * F(s81); precise float r1 = r0 + (-F(v34)); v20 = U(r1); }
	// 484: v_exp_f32_e32 v9, v12
	if (ex) { v9 = U(exp2(flush(F(v12)))); }
	// 485: v_mac_f32_e32 v35, v13, v31
	if (ex) { precise float r0 = F(v13) * F(v31); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 486: v_mac_f32_e32 v26, v13, v33
	if (ex) { precise float r0 = F(v13) * F(v33); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 487: s_load_dwordx2 vcc, s[76:77], 0x2a8
	s106 = ubo(56);
	s107 = ubo(57);
	// 488: v_mac_f32_e32 v34, v20, v13
	if (ex) { precise float r0 = F(v20) * F(v13); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 489: v_mul_f32_e32 v13, 0x3a83126f, v17
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v17)); v13 = U(r0); }
	// 490: v_mul_f32_e32 v12, 0x3a83126f, v35
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v35)); v12 = U(r0); }
	// 492: v_mad_f32 v36, v3, vcc_hi, -v36
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v36)); v36 = U(r1); }
	// 493: v_mad_f32 v18, vcc_lo, v2, -v18
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 494: v_mul_f32_e32 v11, 0x437f0000, v34
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v34)); v11 = U(r0); }
	// 495: v_lshl_or_b32 v8, v38, 20, v8
	if (ex) { v8 = ((v38 << (0x00000014u & 31u)) | v8); }
	// 496: v_mul_f32_e32 v0, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v0 = U(r0); }
	// 497: v_and_or_b32 v1, 0xfff, v1, v21
	if (ex) { v1 = ((0x00000fffu & v1) | v21); }
	// 498: v_mul_f32_e32 v10, 0x437f0000, v15
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v15)); v10 = U(r0); }
	// 499: v_cvt_pk_u8_f32 v14, v11, 3, 0
	if (ex) { v14 = cvt_pk_u8(F(v11), 0x00000003u, 0x00000000u); }
	// 500: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 501: v_cvt_pkrtz_f16_f32_e32 v11, v12, v13
	if (ex) { v11 = pkrtz(F(v12), F(v13)); }
	// 502: v_cvt_pkrtz_f16_f32_e32 v2, v18, v36
	if (ex) { v2 = pkrtz(F(v18), F(v36)); }
	// 503: v_and_b32_e32 v3, 0xf0ffffff, v6
	if (ex) { v3 = (0xf0ffffffu & v6); }
	// 504: v_cvt_pk_u8_f32 v5, v5, 2, v14
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000002u, v14); }
	// 505: v_mul_f32_e32 v6, 0x3a83126f, v26
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v26)); v6 = U(r0); }
	// 506: v_cvt_pk_u8_f32 v0, v0, 3, v8
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000003u, v8); }
	// 507: v_cvt_pk_u8_f32 v1, v10, 3, v1
	if (ex) { v1 = cvt_pk_u8(F(v10), 0x00000003u, v1); }
	// 508: v_cvt_pk_u8_f32 v4, v4, 1, v5
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000001u, v5); }
	// 509: v_cvt_pkrtz_f16_f32_e64 v5, v6, 0
	if (ex) { v5 = pkrtz(F(v6), F(0x00000000u)); }
	// 510: v_cvt_pk_u8_f32 v4, v9, 0, v4
	if (ex) { v4 = cvt_pk_u8(F(v9), 0x00000000u, v4); }
	ex = m74; // 511: s_mov_b64 exec, s[74:75]
	if (ex) mrt0 = uvec4(v4, 0u, 0u, 0u); // 512: exp mrt0 v4, off, off, off vm
	if (ex) mrt1 = uvec4(v1, 0u, 0u, 0u); // 513: exp mrt1 v1, off, off, off
	if (ex) mrt2 = uvec4(v0, 0u, 0u, 0u); // 514: exp mrt2 v0, off, off, off
	if (ex) mrt3 = uvec4(v3, 0u, 0u, 0u); // 515: exp mrt3 v3, off, off, off
	if (ex) mrt4 = uvec4(v2, 0u, 0u, 0u); // 516: exp mrt4 v2, v2, off, off compr
	if (ex) mrt5 = uvec4(v11, v5, 0u, 0u); // 517: exp mrt5 v11, v11, v5, v5 done compr
}
