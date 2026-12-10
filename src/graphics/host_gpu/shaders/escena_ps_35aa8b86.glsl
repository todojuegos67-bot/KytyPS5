// GENERADO por tools/rn/escena/gen.py desde 35aa8b863dbcae32 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 4: s_load_dword vcc_lo, s[64:65], 0x1d8
	s106 = ubo(0);
	// 5: s_load_dwordx2 s[4:5], s[64:65], 0x1e4
	s4 = ubo(1);
	s5 = ubo(2);
	// 6: s_load_dword s68, s[64:65], 0x3c
	s68 = ubo(3);
	m66 = ex; // 7: s_mov_b64 s[66:67], exec
	ex = esc_exec_vivo(); // 8: s_wqm_b64 exec, exec
	s52 = 0x00000000u; // 9: s_mov_b32 s52, 0
	// 11: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s53 = 0x00000000u; // 12: s_mov_b32 s53, 0
	s54 = 0x00000000u; // 13: s_mov_b32 s54, 0
	// 14: v_mul_f32_sdwa v4, s4, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s4), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 15: v_mul_f32_e32 v22, s5, v4
	if (ex) { float r0 = esc_fmul(F(s5), F(v4)); v22 = U(r0); }
	m106 = ex && (F(s68) < F(v22)); // 16: v_cmp_lt_f32_e32 vcc, s68, v22
	bool c16 = subgroupAny(m106); // 17: s_cbranch_vccz 2 (por carril: de la ola, como el emulador)
	if (c16) {
		// 18: s_load_dwordx4 s[52:55], s[64:65], 0x1c0
		s52 = ubo(4);
		s53 = ubo(5);
		s54 = ubo(6);
	}
	// 20: s_load_dwordx4 s[20:23], s[64:65], 0x98
	s20 = ubo(7);
	s21 = ubo(8);
	s22 = ubo(9);
	s23 = ubo(10);
	if (ex) v5 = imov(1, 1, 2); // 21: v_interp_mov_f32_e32 v5, p0, attr1.y
	if (ex) v6 = imov(1, 1, 0); // 22: v_interp_mov_f32_e32 v6, p10, attr1.y
	if (ex) v8 = imov(1, 1, 1); // 23: v_interp_mov_f32_e32 v8, p20, attr1.y
	// 24: s_load_dwordx2 vcc, s[64:65], 0xac
	s106 = ubo(11);
	s107 = ubo(12);
	if (ex) v7 = imov(1, 2, 2); // 25: v_interp_mov_f32_e32 v7, p0, attr1.z
	if (ex) v4 = imov(1, 2, 0); // 26: v_interp_mov_f32_e32 v4, p10, attr1.z
	// 27: v_fma_mix_f32 v9, 1.0, v6, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v5 >> 16u)))); v9 = U(r0); }
	// 28: v_fma_mix_f32 v10, 1.0, v6, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v5))); v10 = U(r0); }
	// 29: v_fma_mix_f32 v6, 1.0, v8, -v5 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v5 >> 16u)))); v6 = U(r0); }
	// 30: v_fma_mix_f32 v8, 1.0, v8, -v5 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v5))); v8 = U(r0); }
	// 32: v_fma_mix_f32 v11, v0, v9, v5 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v5 >> 16u))); v11 = U(r0); }
	// 33: v_fma_mix_f32 v10, v0, v10, v5 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v5)); v10 = U(r0); }
	// 38: v_mac_f32_e32 v11, v6, v1
	if (ex) { precise float r0 = F(v6) * F(v1); precise float r1 = r0 + F(v11); v11 = U(r1); }
	// 39: v_mac_f32_e32 v10, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 40: v_fma_mix_f32 v9, 1.0, v4, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v4 >> 16u)), (-f16tof32((v7 >> 16u)))); v9 = U(r0); }
	if (ex) v8 = imov(1, 2, 1); // 41: v_interp_mov_f32_e32 v8, p20, attr1.z
	// 42: v_fma_mix_f32 v17, 1.0, v4, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v4), (-f16tof32(v7))); v17 = U(r0); }
	// 43: v_mad_f32 v13, vcc_hi, v11, s22
	if (ex) { precise float r0 = F(s107) * F(v11); precise float r1 = r0 + F(s22); v13 = U(r1); }
	// 44: v_mad_f32 v12, vcc_lo, v10, s21
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + F(s21); v12 = U(r1); }
	// 46: image_sample v[4:6], v[10:11], s[12:19], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v10), F(v11))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 47: v_fma_mix_f32 v19, v0, v9, v7 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v9), f16tof32((v7 >> 16u))); v19 = U(r0); }
	// 48: v_fma_mix_f32 v16, 1.0, v8, -v7 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v8 >> 16u)), (-f16tof32((v7 >> 16u)))); v16 = U(r0); }
	// 49: v_fma_mix_f32 v8, 1.0, v8, -v7 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v8), (-f16tof32(v7))); v8 = U(r0); }
	// 50: image_sample v[14:15], v[12:13], s[4:11], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v12), F(v13))); if (ex) { v14 = U(r[0]); v15 = U(r[1]); } }
	// 51: v_fma_mix_f32 v7, v0, v17, v7 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v7)); v7 = U(r0); }
	if (ex) v24 = imov(3, 0, 2); // 52: v_interp_mov_f32_e32 v24, p0, attr3.x
	if (ex) v17 = imov(3, 0, 0); // 53: v_interp_mov_f32_e32 v17, p10, attr3.x
	if (ex) v9 = imov(1, 3, 2); // 54: v_interp_mov_f32_e32 v9, p0, attr1.w
	if (ex) v25 = imov(1, 3, 0); // 55: v_interp_mov_f32_e32 v25, p10, attr1.w
	// 56: v_mac_f32_e32 v19, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 57: v_mac_f32_e32 v7, v8, v1
	if (ex) { precise float r0 = F(v8) * F(v1); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 58: v_fma_mix_f32 v29, 1.0, v17, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v24 >> 16u)))); v29 = U(r0); }
	if (ex) v27 = imov(3, 0, 1); // 59: v_interp_mov_f32_e32 v27, p20, attr3.x
	// 60: v_fma_mix_f32 v26, 1.0, v25, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v25), (-f16tof32(v9))); v26 = U(r0); }
	// 63: image_sample v[20:21], [v7, v19], s[24:31], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v19))); if (ex) { v20 = U(r[0]); v21 = U(r[1]); } }
	if (ex) v16 = imov(3, 1, 2); // 64: v_interp_mov_f32_e32 v16, p0, attr3.y
	// 65: v_fma_mix_f32 v28, 1.0, v27, -v24 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v27 >> 16u)), (-f16tof32((v24 >> 16u)))); v28 = U(r0); }
	// 66: v_fma_mix_f32 v30, v0, v26, v9 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v26), f16tof32(v9)); v30 = U(r0); }
	// 67: v_fma_mix_f32 v18, 1.0, v17, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v24))); v18 = U(r0); }
	if (ex) v17 = imov(3, 1, 0); // 68: v_interp_mov_f32_e32 v17, p10, attr3.y
	// 69: s_load_dwordx4 s[32:35], s[64:65], 0x108
	s32 = ubo(13);
	s33 = ubo(14);
	s34 = ubo(15);
	s35 = ubo(16);
	// 70: s_load_dwordx2 vcc, s[64:65], 0x11c
	s106 = ubo(17);
	s107 = ubo(18);
	// 72: v_mad_f32 v8, vcc_hi, v11, s34
	if (ex) { precise float r0 = F(s107) * F(v11); precise float r1 = r0 + F(s34); v8 = U(r1); }
	// 73: v_mad_f32 v7, vcc_lo, v10, s33
	if (ex) { precise float r0 = F(s106) * F(v10); precise float r1 = r0 + F(s33); v7 = U(r1); }
	// 74: v_fma_mix_f32 v23, v0, v18, v24 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v18), f16tof32(v24)); v23 = U(r0); }
	// 76: v_fma_mix_f32 v39, v0, v29, v24 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v24 >> 16u))); v39 = U(r0); }
	if (ex) v29 = imov(1, 3, 1); // 77: v_interp_mov_f32_e32 v29, p20, attr1.w
	// 79: image_sample v[18:19], v[7:8], s[36:43], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); } }
	// 80: v_fma_mix_f32 v24, 1.0, v27, -v24 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v27), (-f16tof32(v24))); v24 = U(r0); }
	// 81: v_fma_mix_f32 v27, 1.0, v25, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v25 >> 16u)), (-f16tof32((v9 >> 16u)))); v27 = U(r0); }
	// 82: v_mac_f32_e32 v39, v28, v1
	if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 83: v_fma_mix_f32 v26, 1.0, v29, -v9 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v29 >> 16u)), (-f16tof32((v9 >> 16u)))); v26 = U(r0); }
	if (ex) v28 = imov(3, 1, 1); // 84: v_interp_mov_f32_e32 v28, p20, attr3.y
	// 85: v_fma_mix_f32 v31, 1.0, v29, -v9 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v29), (-f16tof32(v9))); v31 = U(r0); }
	// 86: v_fma_mix_f32 v29, v0, v27, v9 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v27), f16tof32((v9 >> 16u))); v29 = U(r0); }
	// 87: v_rcp_f32_e32 v37, s35
	if (ex) { v37 = U((1.0 / flush(F(s35)))); }
	if (ex) v38 = imov(2, 0, 2); // 88: v_interp_mov_f32_e32 v38, p0, attr2.x
	// 89: s_load_dword s44, s[64:65], 0xc8
	s44 = ubo(19);
	// 91: v_mad_f32 v32, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v32 = U(r1); }
	// 92: v_fma_mix_f32 v27, 1.0, v28, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v28 >> 16u)), (-f16tof32((v16 >> 16u)))); v27 = U(r0); }
	// 93: v_fma_mix_f32 v28, 1.0, v28, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v28), (-f16tof32(v16))); v28 = U(r0); }
	// 94: v_mad_f32 v9, v1, v24, v23
	if (ex) { precise float r0 = F(v1) * F(v24); precise float r1 = r0 + F(v23); v9 = U(r1); }
	// 95: v_mad_f32 v23, v1, v31, v30
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v30); v23 = U(r1); }
	// 96: v_fma_mix_f32 v30, 1.0, v17, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v16))); v30 = U(r0); }
	// 97: v_mad_f32 v24, v1, v26, v29
	if (ex) { precise float r0 = F(v1) * F(v26); precise float r1 = r0 + F(v29); v24 = U(r1); }
	// 99: v_mad_f32 v29, 2.0, v14, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v14); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 100: v_mad_f32 v33, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v33 = U(r1); }
	// 101: v_fma_mix_f32 v17, 1.0, v17, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v16 >> 16u)))); v17 = U(r0); }
	// 102: v_fma_mix_f32 v26, v0, v30, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v30), f16tof32(v16)); v26 = U(r0); }
	// 103: v_cvt_f32_i32_e32 v38, v38
	if (ex) { v38 = U(float(int(v38))); }
	// 104: s_load_dwordx4 s[48:51], s[64:65], 0x178
	s48 = ubo(20);
	s49 = ubo(21);
	s50 = ubo(22);
	s51 = ubo(23);
	// 105: s_load_dwordx2 s[46:47], s[64:65], 0x18c
	s46 = ubo(24);
	s47 = ubo(25);
	// 106: v_fma_mix_f32 v16, v0, v17, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32((v16 >> 16u))); v16 = U(r0); }
	// 107: v_mac_f32_e32 v26, v28, v1
	if (ex) { precise float r0 = F(v28) * F(v1); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 109: v_mad_f32 v28, 2.0, s44, v21
	if (ex) { precise float r0 = F(0x40000000u) * F(s44); precise float r1 = r0 + F(v21); v28 = U(r1); }
	// 110: v_mad_f32 v15, s47, v11, s50
	if (ex) { precise float r0 = F(s47) * F(v11); precise float r1 = r0 + F(s50); v15 = U(r1); }
	// 111: v_mad_f32 v14, s46, v10, s49
	if (ex) { precise float r0 = F(s46) * F(v10); precise float r1 = r0 + F(s49); v14 = U(r1); }
	// 112: v_rcp_f32_e32 v34, s23
	if (ex) { v34 = U((1.0 / flush(F(s23)))); }
	// 113: v_mul_f32_e32 v36, v23, v26
	if (ex) { float r0 = esc_fmul(F(v23), F(v26)); v36 = U(r0); }
	// 114: v_add_f32_e32 v35, -1.0, v28
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v28)); v35 = U(r0); }
	// 115: v_mad_f32 v27, v1, v27, v16
	if (ex) { precise float r0 = F(v1) * F(v27); precise float r1 = r0 + F(v16); v27 = U(r1); }
	// 116: v_mul_f32_e32 v25, v9, v39
	if (ex) { float r0 = esc_fmul(F(v9), F(v39)); v25 = U(r0); }
	// 118: v_mac_f32_e64 v36, -v24, v39
	if (ex) { precise float r0 = (-F(v24)) * F(v39); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 120: image_sample v[16:17], v[14:15], s[72:79], s[56:59] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v14), F(v15))); if (ex) { v16 = U(r[0]); v17 = U(r[1]); } }
	// 121: s_load_dword s45, s[64:65], 0x138
	s45 = ubo(26);
	// 122: v_mac_f32_e64 v25, -v23, v27
	if (ex) { precise float r0 = (-F(v23)) * F(v27); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 124: v_mad_f32 v31, 2.0, s45, v20
	if (ex) { precise float r0 = F(0x40000000u) * F(s45); precise float r1 = r0 + F(v20); v31 = U(r1); }
	// 126: v_mad_f32 v28, 2.0, v18, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v18); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 127: s_load_dword vcc_lo, s[64:65], 0x1a8
	s106 = ubo(27);
	// 129: v_mad_f32 v30, 2.0, vcc_lo, v21
	if (ex) { precise float r0 = F(0x40000000u) * F(s106); precise float r1 = r0 + F(v21); v30 = U(r1); }
	// 130: v_mad_f32 v21, 2.0, v19, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 131: v_add_f32_e32 v18, -1.0, v31
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v31)); v18 = U(r0); }
	// 132: v_rcp_f32_e32 v31, s51
	if (ex) { v31 = U((1.0 / flush(F(s51)))); }
	// 133: v_mul_f32_e32 v19, v24, v27
	if (ex) { float r0 = esc_fmul(F(v24), F(v27)); v19 = U(r0); }
	// 134: v_mul_f32_e32 v20, v38, v36
	if (ex) { float r0 = esc_fmul(F(v38), F(v36)); v20 = U(r0); }
	// 135: v_mad_f32 v36, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v36 = U(r1); }
	// 136: v_mul_f32_e32 v5, v32, v32
	if (ex) { float r0 = esc_fmul(F(v32), F(v32)); v5 = U(r0); }
	// 137: v_mul_f32_sdwa v4, v37, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v37), F(v18)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 138: v_mul_f32_e32 v37, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v37 = U(r0); }
	// 139: v_mac_f32_e64 v19, -v9, v26
	if (ex) { precise float r0 = (-F(v9)) * F(v26); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 140: v_mul_f32_e32 v18, v38, v25
	if (ex) { float r0 = esc_fmul(F(v38), F(v25)); v18 = U(r0); }
	// 141: v_mac_f32_e32 v5, v36, v36
	if (ex) { precise float r0 = F(v36) * F(v36); precise float r1 = r0 + F(v5); v5 = U(r1); }
	m60 = ex; // 142: s_mov_b64 s[60:61], exec
	// 143: v_mac_f32_e32 v37, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v37); v37 = U(r1); }
	// 144: v_mul_f32_e32 v19, v38, v19
	if (ex) { float r0 = esc_fmul(F(v38), F(v19)); v19 = U(r0); }
	// 145: v_sub_f32_e32 v5, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v5 = U(r0); }
	// 146: v_sub_f32_e32 v37, 1.0, v37
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v37)); v37 = U(r0); }
	// 147: v_max_f32_e32 v38, 0, v5
	if (ex) { v38 = U(fmax_e(F(0x00000000u), F(v5))); }
	// 148: v_mul_f32_sdwa v5, v34, v35 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v34), F(v35)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 149: v_max_f32_e32 v37, 0, v37
	if (ex) { v37 = U(fmax_e(F(0x00000000u), F(v37))); }
	// 150: v_sqrt_f32_e32 v34, v38
	if (ex) { v34 = U(sqrt(flush(F(v38)))); }
	// 151: v_mul_f32_e32 v35, s20, v5
	if (ex) { float r0 = esc_fmul(F(s20), F(v5)); v35 = U(r0); }
	// 152: v_sqrt_f32_e32 v37, v37
	if (ex) { v37 = U(sqrt(flush(F(v37)))); }
	// 153: v_mul_f32_e32 v29, v34, v29
	if (ex) { float r0 = esc_fmul(F(v34), F(v29)); v29 = U(r0); }
	// 154: v_mul_f32_e32 v38, v34, v33
	if (ex) { float r0 = esc_fmul(F(v34), F(v33)); v38 = U(r0); }
	// 155: v_mul_f32_e32 v25, v37, v32
	if (ex) { float r0 = esc_fmul(F(v37), F(v32)); v25 = U(r0); }
	// 156: v_madak_f32 v33, v34, v37, 0x358637bd
	if (ex) { precise float r0 = F(v34) * F(v37); precise float r1 = r0 + F(0x358637bdu); v33 = U(r1); }
	// 157: v_mul_f32_e32 v37, v37, v36
	if (ex) { float r0 = esc_fmul(F(v37), F(v36)); v37 = U(r0); }
	// 158: v_mul_f32_e32 v36, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v36 = U(r0); }
	// 159: v_mul_f32_e32 v32, s32, v4
	if (ex) { float r0 = esc_fmul(F(s32), F(v4)); v32 = U(r0); }
	// 160: v_mac_f32_e32 v25, v35, v29
	if (ex) { precise float r0 = F(v35) * F(v29); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 162: v_mad_f32 v29, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v29 = U(r1); }
	// 163: v_mad_f32 v35, v38, v35, v37
	if (ex) { precise float r0 = F(v38) * F(v35); precise float r1 = r0 + F(v37); v35 = U(r1); }
	// 164: v_mac_f32_e32 v36, v21, v21
	if (ex) { precise float r0 = F(v21) * F(v21); precise float r1 = r0 + F(v36); v36 = U(r1); }
	// 165: v_mad_f32 v17, 2.0, v17, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v17); precise float r1 = r0 + F(0xbf800000u); v17 = U(r1); }
	// 166: v_mul_f32_e32 v34, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v34 = U(r0); }
	// 167: v_add_f32_e32 v38, -1.0, v30
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(v30)); v38 = U(r0); }
	// 168: v_mul_f32_e32 v30, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v30 = U(r0); }
	// 169: v_sub_f32_e32 v36, 1.0, v36
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v36)); v36 = U(r0); }
	// 170: v_mac_f32_e32 v34, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 171: v_mul_f32_sdwa v38, v31, v38 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(v31), F(v38)); float cl = clamp(r0, 0.0, 1.0); v38 = U(cl); }
	// 172: v_mad_f32 v31, v17, v17, v30
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v30); v31 = U(r1); }
	// 173: v_max_f32_e32 v36, 0, v36
	if (ex) { v36 = U(fmax_e(F(0x00000000u), F(v36))); }
	// 174: v_mac_f32_e32 v34, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v34); v34 = U(r1); }
	// 175: v_mul_f32_e32 v30, s48, v38
	if (ex) { float r0 = esc_fmul(F(s48), F(v38)); v30 = U(r0); }
	// 176: v_sub_f32_e32 v31, 1.0, v31
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v31)); v31 = U(r0); }
	// 177: v_sqrt_f32_e32 v36, v36
	if (ex) { v36 = U(sqrt(flush(F(v36)))); }
	// 178: v_rsq_f32_e32 v37, v34
	if (ex) { v37 = U(inversesqrt(flush(F(v34)))); }
	// 179: v_max_f32_e32 v31, 0, v31
	if (ex) { v31 = U(fmax_e(F(0x00000000u), F(v31))); }
	// 180: v_mul_f32_e32 v33, v37, v33
	if (ex) { float r0 = esc_fmul(F(v37), F(v33)); v33 = U(r0); }
	// 181: v_mul_f32_e32 v37, v37, v36
	if (ex) { float r0 = esc_fmul(F(v37), F(v36)); v37 = U(r0); }
	// 182: v_sqrt_f32_e32 v31, v31
	if (ex) { v31 = U(sqrt(flush(F(v31)))); }
	// 183: v_mul_f32_e32 v28, v33, v28
	if (ex) { float r0 = esc_fmul(F(v33), F(v28)); v28 = U(r0); }
	// 184: v_mul_f32_e32 v25, v37, v25
	if (ex) { float r0 = esc_fmul(F(v37), F(v25)); v25 = U(r0); }
	// 185: v_mul_f32_e32 v35, v37, v35
	if (ex) { float r0 = esc_fmul(F(v37), F(v35)); v35 = U(r0); }
	// 186: v_mul_f32_e32 v37, v33, v21
	if (ex) { float r0 = esc_fmul(F(v33), F(v21)); v37 = U(r0); }
	// 187: v_madak_f32 v33, v36, v33, 0x358637bd
	if (ex) { precise float r0 = F(v36) * F(v33); precise float r1 = r0 + F(0x358637bdu); v33 = U(r1); }
	// 188: v_mac_f32_e32 v25, v32, v28
	if (ex) { precise float r0 = F(v32) * F(v28); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 189: v_mac_f32_e32 v35, v32, v37
	if (ex) { precise float r0 = F(v32) * F(v37); precise float r1 = r0 + F(v35); v35 = U(r1); }
	// 190: v_mul_f32_e32 v32, v25, v25
	if (ex) { float r0 = esc_fmul(F(v25), F(v25)); v32 = U(r0); }
	// 191: v_mac_f32_e32 v32, v35, v35
	if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 192: v_mac_f32_e32 v32, v33, v33
	if (ex) { precise float r0 = F(v33) * F(v33); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 193: v_rsq_f32_e32 v34, v32
	if (ex) { v34 = U(inversesqrt(flush(F(v32)))); }
	// 194: v_mul_f32_e32 v32, v34, v33
	if (ex) { float r0 = esc_fmul(F(v34), F(v33)); v32 = U(r0); }
	// 195: v_mul_f32_e32 v33, v34, v31
	if (ex) { float r0 = esc_fmul(F(v34), F(v31)); v33 = U(r0); }
	// 196: v_mul_f32_e32 v29, v32, v29
	if (ex) { float r0 = esc_fmul(F(v32), F(v29)); v29 = U(r0); }
	// 197: v_mul_f32_e32 v21, v33, v25
	if (ex) { float r0 = esc_fmul(F(v33), F(v25)); v21 = U(r0); }
	// 198: v_mul_f32_e32 v28, v33, v35
	if (ex) { float r0 = esc_fmul(F(v33), F(v35)); v28 = U(r0); }
	// 199: v_mul_f32_e32 v33, v32, v17
	if (ex) { float r0 = esc_fmul(F(v32), F(v17)); v33 = U(r0); }
	// 200: v_madak_f32 v17, v31, v32, 0x358637bd
	if (ex) { precise float r0 = F(v31) * F(v32); precise float r1 = r0 + F(0x358637bdu); v17 = U(r1); }
	// 201: v_mac_f32_e32 v21, v30, v29
	if (ex) { precise float r0 = F(v30) * F(v29); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 202: v_mac_f32_e32 v28, v30, v33
	if (ex) { precise float r0 = F(v30) * F(v33); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 203: v_mul_f32_e32 v29, v21, v21
	if (ex) { float r0 = esc_fmul(F(v21), F(v21)); v29 = U(r0); }
	// 204: v_mac_f32_e32 v29, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 205: v_mac_f32_e32 v29, v17, v17
	if (ex) { precise float r0 = F(v17) * F(v17); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 206: v_rsq_f32_e32 v30, v29
	if (ex) { v30 = U(inversesqrt(flush(F(v29)))); }
	// 207: v_mul_f32_e32 v29, v30, v21
	if (ex) { float r0 = esc_fmul(F(v30), F(v21)); v29 = U(r0); }
	// 208: v_mul_f32_e32 v21, v30, v28
	if (ex) { float r0 = esc_fmul(F(v30), F(v28)); v21 = U(r0); }
	// 209: v_mul_f32_e32 v17, v30, v17
	if (ex) { float r0 = esc_fmul(F(v30), F(v17)); v17 = U(r0); }
	// 210: v_mul_f32_e32 v25, v29, v39
	if (ex) { float r0 = esc_fmul(F(v29), F(v39)); v25 = U(r0); }
	// 211: v_mul_f32_e32 v26, v29, v26
	if (ex) { float r0 = esc_fmul(F(v29), F(v26)); v26 = U(r0); }
	// 212: v_mul_f32_e32 v27, v29, v27
	if (ex) { float r0 = esc_fmul(F(v29), F(v27)); v27 = U(r0); }
	// 213: v_mac_f32_e32 v25, v19, v21
	if (ex) { precise float r0 = F(v19) * F(v21); precise float r1 = r0 + F(v25); v25 = U(r1); }
	// 214: v_mac_f32_e32 v26, v18, v21
	if (ex) { precise float r0 = F(v18) * F(v21); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 215: v_mac_f32_e32 v27, v20, v21
	if (ex) { precise float r0 = F(v20) * F(v21); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 216: v_mad_f32 v19, v17, v23, v25
	if (ex) { precise float r0 = F(v17) * F(v23); precise float r1 = r0 + F(v25); v19 = U(r1); }
	// 217: v_mac_f32_e32 v26, v24, v17
	if (ex) { precise float r0 = F(v24) * F(v17); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 218: v_mac_f32_e32 v27, v9, v17
	if (ex) { precise float r0 = F(v9) * F(v17); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 219: v_mul_f32_e32 v20, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v20 = U(r0); }
	// 220: v_mac_f32_e32 v20, v26, v26
	if (ex) { precise float r0 = F(v26) * F(v26); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 221: v_mac_f32_e32 v20, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 222: v_rsq_f32_e32 v25, v20
	if (ex) { v25 = U(inversesqrt(flush(F(v20)))); }
	// 223: v_mul_f32_e32 v20, v25, v19
	if (ex) { float r0 = esc_fmul(F(v25), F(v19)); v20 = U(r0); }
	// 224: v_mul_f32_e32 v21, v25, v27
	if (ex) { float r0 = esc_fmul(F(v25), F(v27)); v21 = U(r0); }
	// 225: v_mul_f32_e32 v19, v25, v26
	if (ex) { float r0 = esc_fmul(F(v25), F(v26)); v19 = U(r0); }
	// 226: v_mad_f32 v17, |v25|, |v26|, |v20|
	if (ex) { precise float r0 = abs(F(v25)) * abs(F(v26)); precise float r1 = r0 + abs(F(v20)); v17 = U(r1); }
	// 227: v_mac_f32_e64 v17, |v27|, |v25|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v25)); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 228: v_rcp_f32_e32 v17, v17
	if (ex) { v17 = U((1.0 / flush(F(v17)))); }
	// 229: v_mul_f32_e32 v21, v17, v21
	if (ex) { float r0 = esc_fmul(F(v17), F(v21)); v21 = U(r0); }
	// 230: v_mul_f32_e32 v20, v17, v20
	if (ex) { float r0 = esc_fmul(F(v17), F(v20)); v20 = U(r0); }
	// 231: v_mul_f32_e32 v17, v17, v19
	if (ex) { float r0 = esc_fmul(F(v17), F(v19)); v17 = U(r0); }
	// 232: v_mov_b32_e32 v18, v20
	if (ex) { v18 = v20; }
	ex = ex && !(F(v21) >= F(0x00000000u)); // 233: v_cmpx_nge_f32_sdwa v21, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 235: v_cmp_le_f32_e32 vcc, 0, v20
	// 236: v_add_f32_sdwa v18, -1.0, |v17| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v17))); v18 = U(r0); }
	// 237: v_add_f32_sdwa v19, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v19 = U(r0); }
	// 238: v_cndmask_b32_sdwa v18, v18, -v18, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v18 = (m106 ? U((-F(v18))) : v18); }
	m106 = ex && (F(0x00000000u) <= F(v17)); // 239: v_cmp_le_f32_e32 vcc, 0, v17
	// 240: v_cndmask_b32_sdwa v17, v19, -v19, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v17 = (m106 ? U((-F(v19))) : v19); }
	ex = m60; // 241: s_mov_b64 exec, s[60:61]
	// 242: v_add_f32_sdwa v19, |v23|, |v24| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v23)), abs(F(v24))); v19 = U(r0); }
	// 243: v_add_f32_sdwa v19, v19, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v19), abs(F(v9))); v19 = U(r0); }
	// 244: v_rcp_f32_e32 v21, v19
	if (ex) { v21 = U((1.0 / flush(F(v19)))); }
	// 245: v_mul_f32_e32 v19, v21, v9
	if (ex) { float r0 = esc_fmul(F(v21), F(v9)); v19 = U(r0); }
	// 246: v_mul_f32_e32 v20, v21, v23
	if (ex) { float r0 = esc_fmul(F(v21), F(v23)); v20 = U(r0); }
	// 247: v_mul_f32_e32 v21, v21, v24
	if (ex) { float r0 = esc_fmul(F(v21), F(v24)); v21 = U(r0); }
	// 248: v_mov_b32_e32 v9, v20
	if (ex) { v9 = v20; }
	ex = ex && !(F(v19) >= F(0x00000000u)); // 249: v_cmpx_nge_f32_sdwa v19, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v20)); // 251: v_cmp_le_f32_e32 vcc, 0, v20
	// 252: v_add_f32_sdwa v9, -1.0, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v21))); v9 = U(r0); }
	// 253: v_add_f32_sdwa v19, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v19 = U(r0); }
	// 254: v_cndmask_b32_sdwa v9, v9, -v9, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v9 = (m106 ? U((-F(v9))) : v9); }
	m106 = ex && (F(0x00000000u) <= F(v21)); // 255: v_cmp_le_f32_e32 vcc, 0, v21
	// 256: v_cndmask_b32_sdwa v21, v19, -v19, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? U((-F(v19))) : v19); }
	ex = m60; // 257: s_mov_b64 exec, s[60:61]
	// 259: v_fma_f32 v19, 0.5, v21, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v21), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v19 = U(cl); }
	// 260: v_fma_f32 v17, 0.5, v17, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v17), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v17 = U(cl); }
	// 261: v_fma_f32 v20, 0.5, v18, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v18), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 264: v_mad_f32 v18, 0x437f0000, v19, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v19); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 265: v_mad_f32 v21, 0x457ff000, v17, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v17); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 267: image_sample v17, v[12:13], s[44:51], s[60:63] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v12), F(v13))); if (ex) { v17 = U(r[1]); } }
	if (ex) v12 = imov(3, 2, 0); // 268: v_interp_mov_f32_e32 v12, p10, attr3.z
	// 270: v_mad_f32 v19, 0x457ff000, v20, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v19 = U(r1); }
	// 271: v_fma_f32 v20, 0.5, v9, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v9), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v20 = U(cl); }
	// 272: v_interp_p1_f32_e32 v9, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 273: v_cvt_u32_f32_e32 v13, v21
	if (ex) { v13 = cvt_u32(F(v21)); }
	// 274: v_cvt_u32_f32_sdwa v12, v18 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v12 = (v12 & 0xff00ffffu) | ((cvt_u32(F(v18)) & 0xffu) << 16u); }
	// 275: s_load_dword vcc_lo, s[64:65], 0x78
	s106 = ubo(28);
	// 276: v_mad_f32 v18, 0x437f0000, v20, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	if (ex) v9 = iattr(0, 1); // 277: v_interp_p2_f32_e32 v9, v1, attr0.y
	// 278: v_and_b32_e32 v20, 0xfff, v13
	if (ex) { v20 = (0x00000fffu & v13); }
	// 281: v_cvt_u32_f32_e32 v13, v18
	if (ex) { v13 = cvt_u32(F(v18)); }
	// 283: s_load_dwordx2 s[2:3], s[0:1], 0x2a8
	s2 = ubo(29);
	s3 = ubo(30);
	// 284: v_lshlrev_b32_e32 v20, 12, v20
	if (ex) { v20 = (v20 << (0x0000000cu & 31u)); }
	// 287: image_sample v14, v[14:15], s[72:79], s[60:63] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v14), F(v15))); if (ex) { v14 = U(r[1]); } }
	// 288: v_lshlrev_b32_sdwa v21, 8, v12 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v21 = (((v12 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 289: s_load_dwordx4 s[80:83], s[64:65], 0x50
	s80 = ubo(31);
	s81 = ubo(32);
	s82 = ubo(33);
	// 290: v_mul_f32_e32 v18, vcc_lo, v5
	if (ex) { float r0 = esc_fmul(F(s106), F(v5)); v18 = U(r0); }
	// 291: s_load_dword vcc_lo, s[64:65], 0xe8
	s106 = ubo(34);
	// 292: v_cvt_u32_f32_e32 v5, v19
	if (ex) { v5 = cvt_u32(F(v19)); }
	// 293: image_sample v19, v[7:8], s[36:43], s[60:63] dmask:0x2 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v7), F(v8))); if (ex) { v19 = U(r[1]); } }
	// 294: v_interp_p1_f32_e32 v8, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 295: v_interp_p1_f32_e32 v7, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 296: v_and_or_b32 v21, 0xff, v13, v21
	if (ex) { v21 = ((0x000000ffu & v13) | v21); }
	// 298: v_mul_f32_e32 v15, vcc_lo, v4
	if (ex) { float r0 = esc_fmul(F(s106), F(v4)); v15 = U(r0); }
	if (ex) v4 = imov(3, 2, 2); // 299: v_interp_mov_f32_e32 v4, p0, attr3.z
	if (ex) v8 = iattr(0, 2); // 300: v_interp_p2_f32_e32 v8, v1, attr0.z
	if (ex) v7 = iattr(0, 0); // 301: v_interp_p2_f32_e32 v7, v1, attr0.x
	// 302: s_load_dword vcc_lo, s[64:65], 0x158
	s106 = ubo(35);
	// 303: v_and_or_b32 v23, 0xfff, v5, v20
	if (ex) { v23 = ((0x00000fffu & v5) | v20); }
	// 304: v_fma_mix_f32 v24, 1.0, v12, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v4))); v24 = U(r0); }
	// 305: v_rcp_f32_e32 v8, v8
	if (ex) { v8 = U((1.0 / flush(F(v8)))); }
	// 306: image_sample v[12:13], v[10:11], s[4:11], s[60:63] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v10), F(v11))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); } }
	// 307: v_fma_mix_f32 v25, v0, v24, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v24), f16tof32(v4)); v25 = U(r0); }
	// 308: v_mul_f32_e32 v20, v8, v9
	if (ex) { float r0 = esc_fmul(F(v8), F(v9)); v20 = U(r0); }
	if (ex) v9 = imov(3, 2, 1); // 309: v_interp_mov_f32_e32 v9, p20, attr3.z
	// 310: v_mul_f32_e32 v16, v8, v7
	if (ex) { float r0 = esc_fmul(F(v8), F(v7)); v16 = U(r0); }
	// 312: v_mul_f32_e32 v0, vcc_lo, v38
	if (ex) { float r0 = esc_fmul(F(s106), F(v38)); v0 = U(r0); }
	m106 = ex && !(F(v22) <= F(s68)); // 313: v_cmp_nle_f32_sdwa vcc, v22, s68 src0_sel:DWORD src1_sel:DWORD
	// 314: v_mad_f32 v24, -0.5, v20, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 315: v_fma_mix_f32 v4, 1.0, v9, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v9), (-f16tof32(v4))); v4 = U(r0); }
	// 316: image_sample v[7:9], v[10:11], s[20:27], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v10), F(v11))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 317: v_mad_f32 v24, v3, s3, -v24
	if (ex) { precise float r0 = F(v3) * F(s3); precise float r1 = r0 + (-F(v24)); v24 = U(r1); }
	// 318: v_mac_f32_e64 v25, v4, v1 clamp
	if (ex) { precise float r0 = F(v4) * F(v1); precise float r1 = r0 + F(v25); float cl = clamp(r1, 0.0, 1.0); v25 = U(cl); }
	// 319: image_sample v[3:5], v[10:11], s[28:35], s[56:59] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v10), F(v11))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 320: v_mad_f32 v1, 0.5, v16, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 321: v_cndmask_b32_e32 v16, 0, v22, vcc
	if (ex) { v16 = (m106 ? v22 : 0x00000000u); }
	// 322: s_load_dword vcc_lo, s[0:1], 0x970
	s106 = ubo(36);
	// 323: s_load_dword vcc_hi, s[64:65], 0x60
	s107 = ubo(37);
	// 324: image_sample v22, v[10:11], s[12:19], s[56:59] dmask:0x1 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v10), F(v11))); if (ex) { v22 = U(r[0]); } }
	// 325: v_mad_f32 v11, 0x41700000, v25, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v25); precise float r1 = r0 + F(0x3f000000u); v11 = U(r1); }
	// 326: v_max_f32_sdwa v10, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v10 = U(cl); }
	// 328: v_mul_f32_sdwa v20, vcc_lo, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(s107)); v20 = U(r0); }
	// 329: s_load_dwordx2 vcc, s[64:65], 0x20
	s106 = ubo(38);
	s107 = ubo(39);
	// 330: v_mad_f32 v1, s2, v2, -v1
	if (ex) { precise float r0 = F(s2) * F(v2); precise float r1 = r0 + (-F(v1)); v1 = U(r1); }
	// 331: v_cvt_u32_f32_e32 v11, v11
	if (ex) { v11 = cvt_u32(F(v11)); }
	// 333: v_max_f32_sdwa v2, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v2 = U(cl); }
	// 334: v_cvt_pkrtz_f16_f32_e32 v1, v1, v24
	if (ex) { v1 = pkrtz(F(v1), F(v24)); }
	// 335: v_mul_f32_sdwa v24, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v24 = U(r0); }
	// 336: v_mad_f32 v6, 0x41700000, v2, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 337: v_mul_f32_e32 v2, 0x437f0000, v10
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v10)); v2 = U(r0); }
	// 338: v_lshl_or_b32 v10, v11, 4, 0x8001
	if (ex) { v10 = ((v11 << (0x00000004u & 31u)) | 0x00008001u); }
	// 339: v_and_b32_e32 v11, 0xff0080f1, v10
	if (ex) { v11 = (0xff0080f1u & v10); }
	// 340: v_med3_f32 v10, 1.0, v24, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v24), F(0x00000000u)), 0.0, 1.0); v10 = U(cl); }
	// 342: v_min_f32_e32 v17, v13, v17
	if (ex) { v17 = U(fmin_e(F(v13), F(v17))); }
	// 343: v_max_f32_sdwa v12, 0, v12 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v12)), 0.0, 1.0); v12 = U(cl); }
	// 344: v_mad_f32 v24, 0x41700000, v10, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v24 = U(r1); }
	// 345: v_cvt_u32_f32_e32 v10, v6
	if (ex) { v10 = cvt_u32(F(v6)); }
	// 346: v_mul_f32_e32 v6, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v6 = U(r0); }
	// 347: v_cvt_u32_f32_e32 v24, v24
	if (ex) { v24 = cvt_u32(F(v24)); }
	// 349: v_mul_f32_e32 v12, s82, v9
	if (ex) { float r0 = esc_fmul(F(s82), F(v9)); v12 = U(r0); }
	// 350: v_mul_f32_e32 v9, s81, v8
	if (ex) { float r0 = esc_fmul(F(s81), F(v8)); v9 = U(r0); }
	// 351: v_cvt_pk_u8_f32 v6, v6, 3, v23
	if (ex) { v6 = cvt_pk_u8(F(v6), 0x00000003u, v23); }
	// 352: v_lshl_or_b32 v21, v24, 16, v21
	if (ex) { v21 = ((v24 << (0x00000010u & 31u)) | v21); }
	// 353: v_and_b32_e32 v24, 0xf0ffffff, v21
	if (ex) { v24 = (0xf0ffffffu & v21); }
	// 354: v_sub_f32_e32 v21, v17, v13
	if (ex) { float r0 = esc_fsub(F(v17), F(v13)); v21 = U(r0); }
	// 355: v_log_f32_sdwa v17, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v9))))); }
	// 356: v_mad_f32 v9, v18, v21, v13
	if (ex) { precise float r0 = F(v18) * F(v21); precise float r1 = r0 + F(v13); v9 = U(r1); }
	// 358: v_log_f32_sdwa v18, |v22| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v18 = U(log2(flush(abs(F(v22))))); }
	// 359: v_mul_f32_e32 v17, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v17 = U(r0); }
	// 360: v_mul_f32_e32 v21, s80, v7
	if (ex) { float r0 = esc_fmul(F(s80), F(v7)); v21 = U(r0); }
	// 361: v_mul_f32_e32 v13, v20, v3
	if (ex) { float r0 = esc_fmul(F(v20), F(v3)); v13 = U(r0); }
	// 362: v_min_f32_e32 v19, v19, v9
	if (ex) { v19 = U(fmin_e(F(v19), F(v9))); }
	// 363: v_mul_f32_e32 v18, 0x3ee8ba2e, v18
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v18)); v18 = U(r0); }
	// 364: v_mad_f32 v3, -v20, v3, s52
	if (ex) { precise float r0 = (-F(v20)) * F(v3); precise float r1 = r0 + F(s52); v3 = U(r1); }
	// 365: v_mul_f32_e32 v22, v20, v5
	if (ex) { float r0 = esc_fmul(F(v20), F(v5)); v22 = U(r0); }
	// 366: v_exp_f32_e32 v7, v17
	if (ex) { v7 = U(exp2(flush(F(v17)))); }
	// 367: v_sub_f32_e32 v19, v19, v9
	if (ex) { float r0 = esc_fsub(F(v19), F(v9)); v19 = U(r0); }
	// 368: v_exp_f32_sdwa v18, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { float cl = clamp(exp2(flush(F(v18))), 0.0, 1.0); v18 = U(cl); }
	// 369: v_log_f32_sdwa v17, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v17 = U(log2(flush(abs(F(v12))))); }
	// 370: v_log_f32_sdwa v12, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v21))))); }
	// 371: v_mac_f32_e32 v13, v3, v16
	if (ex) { precise float r0 = F(v3) * F(v16); precise float r1 = r0 + F(v13); v13 = U(r1); }
	// 372: v_mac_f32_e32 v9, v19, v15
	if (ex) { precise float r0 = F(v19) * F(v15); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 373: v_mad_f32 v18, 0x41700000, v18, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 374: v_mul_f32_e32 v21, 0x3ee8ba2e, v17
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v17)); v21 = U(r0); }
	// 375: v_mad_f32 v17, -v20, v4, s53
	if (ex) { precise float r0 = (-F(v20)) * F(v4); precise float r1 = r0 + F(s53); v17 = U(r1); }
	// 376: v_mad_f32 v19, -v20, v5, s54
	if (ex) { precise float r0 = (-F(v20)) * F(v5); precise float r1 = r0 + F(s54); v19 = U(r1); }
	// 377: v_mul_f32_e32 v12, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v12 = U(r0); }
	// 378: v_cvt_u32_f32_e32 v15, v18
	if (ex) { v15 = cvt_u32(F(v18)); }
	// 379: v_exp_f32_e32 v3, v21
	if (ex) { v3 = U(exp2(flush(F(v21)))); }
	// 380: v_mul_f32_e32 v21, v20, v4
	if (ex) { float r0 = esc_fmul(F(v20), F(v4)); v21 = U(r0); }
	// 381: v_min_f32_e32 v20, v14, v9
	if (ex) { v20 = U(fmin_e(F(v14), F(v9))); }
	// 382: v_mul_f32_e32 v4, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v4 = U(r0); }
	// 383: v_lshl_or_b32 v11, v15, 16, v11
	if (ex) { v11 = ((v15 << (0x00000010u & 31u)) | v11); }
	// 384: v_mul_f32_e32 v3, 0x437f0000, v3
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v3)); v3 = U(r0); }
	// 385: v_exp_f32_e32 v12, v12
	if (ex) { v12 = U(exp2(flush(F(v12)))); }
	// 386: v_mac_f32_e32 v22, v19, v16
	if (ex) { precise float r0 = F(v19) * F(v16); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 387: v_mac_f32_e32 v21, v17, v16
	if (ex) { precise float r0 = F(v17) * F(v16); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 388: v_sub_f32_e32 v16, v20, v9
	if (ex) { float r0 = esc_fsub(F(v20), F(v9)); v16 = U(r0); }
	// 389: v_and_b32_e32 v11, 0xff0f80f1, v11
	if (ex) { v11 = (0xff0f80f1u & v11); }
	// 390: v_mul_f32_e32 v7, 0x3a83126f, v13
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v13)); v7 = U(r0); }
	// 391: v_mul_f32_e32 v13, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v13 = U(r0); }
	// 392: v_mul_f32_e32 v5, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v5 = U(r0); }
	// 393: v_mac_f32_e32 v9, v16, v0
	if (ex) { precise float r0 = F(v16) * F(v0); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 394: v_lshl_or_b32 v10, v10, 20, v11
	if (ex) { v10 = ((v10 << (0x00000014u & 31u)) | v11); }
	// 395: v_mul_f32_e32 v0, 0x437f0000, v12
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v12)); v0 = U(r0); }
	// 396: v_cvt_pkrtz_f16_f32_e32 v5, v7, v5
	if (ex) { v5 = pkrtz(F(v7), F(v5)); }
	// 397: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 398: v_cvt_pkrtz_f16_f32_e64 v7, v13, 0
	if (ex) { v7 = pkrtz(F(v13), F(0x00000000u)); }
	// 399: v_cvt_pk_u8_f32 v2, v2, 3, v10
	if (ex) { v2 = cvt_pk_u8(F(v2), 0x00000003u, v10); }
	// 400: v_cvt_pk_u8_f32 v9, v9, 3, 0
	if (ex) { v9 = cvt_pk_u8(F(v9), 0x00000003u, 0x00000000u); }
	// 401: v_cvt_pk_u8_f32 v3, v3, 2, v9
	if (ex) { v3 = cvt_pk_u8(F(v3), 0x00000002u, v9); }
	// 402: v_cvt_pk_u8_f32 v3, v4, 1, v3
	if (ex) { v3 = cvt_pk_u8(F(v4), 0x00000001u, v3); }
	// 403: v_cvt_pk_u8_f32 v0, v0, 0, v3
	if (ex) { v0 = cvt_pk_u8(F(v0), 0x00000000u, v3); }
	ex = m66; // 404: s_mov_b64 exec, s[66:67]
	if (ex) mrt0 = uvec4(v0, 0u, 0u, 0u); // 405: exp mrt0 v0, off, off, off vm
	if (ex) mrt1 = uvec4(v6, 0u, 0u, 0u); // 406: exp mrt1 v6, off, off, off
	if (ex) mrt2 = uvec4(v2, 0u, 0u, 0u); // 407: exp mrt2 v2, off, off, off
	if (ex) mrt3 = uvec4(v24, 0u, 0u, 0u); // 408: exp mrt3 v24, off, off, off
	if (ex) mrt4 = uvec4(v1, 0u, 0u, 0u); // 409: exp mrt4 v1, v1, off, off compr
	if (ex) mrt5 = uvec4(v5, v7, 0u, 0u); // 410: exp mrt5 v5, v5, v7, v7 done compr
}
