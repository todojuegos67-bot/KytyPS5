// GENERADO por tools/rn/escena/gen.py desde 479feb8210f1c377 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	// 4: s_load_dword vcc_lo, s[40:41], 0x88
	s106 = ubo(0);
	// 5: s_load_dwordx2 s[4:5], s[40:41], 0x94
	s4 = ubo(1);
	s5 = ubo(2);
	// 6: s_load_dword s36, s[40:41], 0x3c
	s36 = ubo(3);
	m42 = ex; // 7: s_mov_b64 s[42:43], exec
	ex = esc_exec_vivo(); // 8: s_wqm_b64 exec, exec
	s24 = 0x00000000u; // 9: s_mov_b32 s24, 0
	// 11: v_rcp_f32_e32 v4, vcc_lo
	if (ex) { v4 = U((1.0 / flush(F(s106)))); }
	s25 = 0x00000000u; // 12: s_mov_b32 s25, 0
	s26 = 0x00000000u; // 13: s_mov_b32 s26, 0
	// 14: v_mul_f32_sdwa v4, s4, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s4), F(v4)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 15: v_mul_f32_e32 v9, s5, v4
	if (ex) { float r0 = esc_fmul(F(s5), F(v4)); v9 = U(r0); }
	m106 = ex && (F(s36) < F(v9)); // 16: v_cmp_lt_f32_e32 vcc, s36, v9
	bool c16 = subgroupAny(m106); // 17: s_cbranch_vccz 2 (por carril: de la ola, como el emulador)
	if (c16) {
		// 18: s_load_dwordx4 s[24:27], s[40:41], 0x70
		s24 = ubo(4);
		s25 = ubo(5);
		s26 = ubo(6);
	}
	if (ex) v29 = imov(1, 2, 2); // 21: v_interp_mov_f32_e32 v29, p0, attr1.z
	if (ex) v31 = imov(1, 2, 0); // 22: v_interp_mov_f32_e32 v31, p10, attr1.z
	if (ex) v4 = imov(1, 3, 2); // 23: v_interp_mov_f32_e32 v4, p0, attr1.w
	if (ex) v5 = imov(1, 3, 0); // 24: v_interp_mov_f32_e32 v5, p10, attr1.w
	if (ex) v30 = imov(1, 2, 1); // 25: v_interp_mov_f32_e32 v30, p20, attr1.z
	if (ex) v6 = imov(1, 3, 1); // 26: v_interp_mov_f32_e32 v6, p20, attr1.w
	// 27: v_fma_mix_f32 v8, 1.0, v31, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v31 >> 16u)), (-f16tof32((v29 >> 16u)))); v8 = U(r0); }
	// 30: v_fma_mix_f32 v10, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v10 = U(r0); }
	// 31: v_fma_mix_f32 v7, 1.0, v30, -v29 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v30 >> 16u)), (-f16tof32((v29 >> 16u)))); v7 = U(r0); }
	// 32: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 33: v_fma_mix_f32 v11, v0, v8, v29 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v8), f16tof32((v29 >> 16u))); v11 = U(r0); }
	// 34: v_fma_mix_f32 v8, 1.0, v6, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v6), (-f16tof32(v4))); v8 = U(r0); }
	// 35: v_fma_mix_f32 v10, v0, v10, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32(v4)); v10 = U(r0); }
	if (ex) v16 = imov(3, 0, 2); // 37: v_interp_mov_f32_e32 v16, p0, attr3.x
	// 38: v_mad_f32 v7, v1, v7, v11
	if (ex) { precise float r0 = F(v1) * F(v7); precise float r1 = r0 + F(v11); v7 = U(r1); }
	if (ex) v15 = imov(3, 0, 0); // 39: v_interp_mov_f32_e32 v15, p10, attr3.x
	// 40: v_mad_f32 v8, v1, v8, v10
	if (ex) { precise float r0 = F(v1) * F(v8); precise float r1 = r0 + F(v10); v8 = U(r1); }
	// 41: v_fma_mix_f32 v11, 1.0, v6, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v6 >> 16u)), (-f16tof32((v4 >> 16u)))); v11 = U(r0); }
	if (ex) v13 = imov(3, 0, 1); // 42: v_interp_mov_f32_e32 v13, p20, attr3.x
	if (ex) v10 = imov(3, 2, 0); // 43: v_interp_mov_f32_e32 v10, p10, attr3.z
	// 44: v_fma_mix_f32 v17, 1.0, v15, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v15), (-f16tof32(v16))); v17 = U(r0); }
	if (ex) v18 = imov(3, 1, 2); // 45: v_interp_mov_f32_e32 v18, p0, attr3.y
	// 46: v_fma_mix_f32 v19, 1.0, v15, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v15 >> 16u)), (-f16tof32((v16 >> 16u)))); v19 = U(r0); }
	// 47: v_fma_mix_f32 v15, 1.0, v13, -v16 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v16))); v15 = U(r0); }
	// 48: v_fma_mix_f32 v14, v0, v5, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v5), f16tof32((v4 >> 16u))); v14 = U(r0); }
	// 50: image_sample v[4:6], v[7:8], s[4:11], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v7), F(v8))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 51: v_fma_mix_f32 v38, v0, v17, v16 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v16)); v38 = U(r0); }
	if (ex) v17 = imov(3, 1, 0); // 52: v_interp_mov_f32_e32 v17, p10, attr3.y
	// 53: v_fma_mix_f32 v39, v0, v19, v16 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v19), f16tof32((v16 >> 16u))); v39 = U(r0); }
	// 54: v_fma_mix_f32 v16, 1.0, v13, -v16 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v16 >> 16u)))); v16 = U(r0); }
	if (ex) v13 = imov(3, 2, 1); // 55: v_interp_mov_f32_e32 v13, p20, attr3.z
	// 56: s_load_dword vcc_lo, s[40:41], 0xfc
	s106 = ubo(7);
	// 57: v_fma_mix_f32 v21, 1.0, v17, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v18 >> 16u)))); v21 = U(r0); }
	// 58: v_fma_mix_f32 v23, 1.0, v17, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v18))); v23 = U(r0); }
	if (ex) v12 = imov(2, 0, 2); // 59: v_interp_mov_f32_e32 v12, p0, attr2.x
	// 60: v_mac_f32_e32 v38, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v38); v38 = U(r1); }
	// 61: v_mac_f32_e32 v39, v16, v1
	if (ex) { precise float r0 = F(v16) * F(v1); precise float r1 = r0 + F(v39); v39 = U(r1); }
	// 62: v_fma_mix_f32 v15, v0, v21, v18 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v21), f16tof32((v18 >> 16u))); v15 = U(r0); }
	if (ex) v21 = imov(3, 1, 1); // 63: v_interp_mov_f32_e32 v21, p20, attr3.y
	// 64: v_mac_f32_e32 v14, v11, v1
	if (ex) { precise float r0 = F(v11) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	if (ex) v11 = imov(3, 2, 2); // 65: v_interp_mov_f32_e32 v11, p0, attr3.z
	// 66: v_cvt_f32_i32_e32 v19, v12
	if (ex) { v19 = U(float(int(v12))); }
	// 67: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 68: v_fma_mix_f32 v24, 1.0, v21, -v18 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v21 >> 16u)), (-f16tof32((v18 >> 16u)))); v24 = U(r0); }
	// 69: v_fma_mix_f32 v25, 1.0, v21, -v18 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v21), (-f16tof32(v18))); v25 = U(r0); }
	// 70: v_fma_mix_f32 v22, 1.0, v10, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v10), (-f16tof32(v11))); v22 = U(r0); }
	s46 = 0x3f800000u; // 72: s_mov_b32 s46, 1.0
	// 73: v_mac_f32_e32 v15, v24, v1
	if (ex) { precise float r0 = F(v24) * F(v1); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 75: s_load_dword s27, s[18:19], 0x970
	s27 = ubo(8);
	// 76: v_fma_mix_f32 v20, v0, v22, v11 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v22), f16tof32(v11)); v20 = U(r0); }
	// 77: v_fma_mix_f32 v22, 1.0, v13, -v11 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v13), (-f16tof32(v11))); v22 = U(r0); }
	// 78: v_mul_f32_e32 v16, v14, v15
	if (ex) { float r0 = esc_fmul(F(v14), F(v15)); v16 = U(r0); }
	// 79: v_mac_f32_e32 v20, v22, v1
	if (ex) { precise float r0 = F(v22) * F(v1); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 80: v_fma_mix_f32 v22, v0, v23, v18 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v23), f16tof32(v18)); v22 = U(r0); }
	// 81: v_rcp_f32_e32 v18, vcc_lo
	if (ex) { v18 = U((1.0 / flush(F(s106)))); }
	// 82: s_load_dwordx2 vcc, s[40:41], 0x110
	s106 = ubo(9);
	s107 = ubo(10);
	// 83: v_mul_f32_e32 v23, v38, v20
	if (ex) { float r0 = esc_fmul(F(v38), F(v20)); v23 = U(r0); }
	// 84: v_mac_f32_e32 v22, v25, v1
	if (ex) { precise float r0 = F(v25) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 86: v_mul_f32_sdwa v12, vcc_lo, v18 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s106), F(v18)); float cl = clamp(r0, 0.0, 1.0); v12 = U(cl); }
	// 87: v_mov_b32_e32 v18, 0
	if (ex) { v18 = 0x00000000u; }
	// 89: v_mad_f32 v26, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v26 = U(r1); }
	// 90: v_mad_f32 v4, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 91: v_mul_f32_e32 v25, v39, v22
	if (ex) { float r0 = esc_fmul(F(v39), F(v22)); v25 = U(r0); }
	// 92: v_mul_f32_e32 v12, vcc_hi, v12
	if (ex) { float r0 = esc_fmul(F(s107), F(v12)); v12 = U(r0); }
	// 93: v_mac_f32_e64 v23, -v39, v15
	if (ex) { precise float r0 = (-F(v39)) * F(v15); precise float r1 = r0 + F(v23); v23 = U(r1); }
	// 94: v_mul_f32_e32 v5, v26, v26
	if (ex) { float r0 = esc_fmul(F(v26), F(v26)); v5 = U(r0); }
	// 95: v_mac_f32_e64 v16, -v38, v22
	if (ex) { precise float r0 = (-F(v38)) * F(v22); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 96: v_mac_f32_e64 v25, -v14, v20
	if (ex) { precise float r0 = (-F(v14)) * F(v20); precise float r1 = r0 + F(v25); v25 = U(r1); }
	m106 = ex && (F(s36) < F(v12)); // 97: v_cmp_lt_f32_e32 vcc, s36, v12
	// 98: v_mul_f32_e32 v23, v19, v23
	if (ex) { float r0 = esc_fmul(F(v19), F(v23)); v23 = U(r0); }
	// 99: v_mac_f32_e32 v5, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 100: v_mul_f32_e32 v24, v19, v25
	if (ex) { float r0 = esc_fmul(F(v19), F(v25)); v24 = U(r0); }
	// 101: v_mul_f32_e32 v25, v19, v16
	if (ex) { float r0 = esc_fmul(F(v19), F(v16)); v25 = U(r0); }
	// 102: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 103: v_sub_f32_e32 v27, 1.0, v5
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v5)); v27 = U(r0); }
	// 104: v_max_f32_e32 v27, 0, v27
	if (ex) { v27 = U(fmax_e(F(0x00000000u), F(v27))); }
	// 105: v_add_f32_e32 v28, v27, v5
	if (ex) { float r0 = esc_fadd(F(v27), F(v5)); v28 = U(r0); }
	// 106: v_sqrt_f32_e32 v5, v27
	if (ex) { v5 = U(sqrt(flush(F(v27)))); }
	// 107: v_rsq_f32_e32 v28, v28
	if (ex) { v28 = U(inversesqrt(flush(F(v28)))); }
	// 108: v_mul_f32_e32 v27, v28, v26
	if (ex) { float r0 = esc_fmul(F(v28), F(v26)); v27 = U(r0); }
	// 109: v_mul_f32_e32 v26, v28, v5
	if (ex) { float r0 = esc_fmul(F(v28), F(v5)); v26 = U(r0); }
	// 110: v_mul_f32_e32 v28, v28, v4
	if (ex) { float r0 = esc_fmul(F(v28), F(v4)); v28 = U(r0); }
	bool c110 = subgroupAny(m106); // 111: s_cbranch_vccz 139 (por carril: de la ola, como el emulador)
	if (c110) {
		if (ex) v4 = imov(1, 1, 2); // 112: v_interp_mov_f32_e32 v4, p0, attr1.y
		if (ex) v17 = imov(1, 1, 0); // 113: v_interp_mov_f32_e32 v17, p10, attr1.y
		if (ex) v5 = imov(1, 1, 1); // 114: v_interp_mov_f32_e32 v5, p20, attr1.y
		// 115: v_fma_mix_f32 v19, 1.0, v31, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v31), (-f16tof32(v29))); v19 = U(r0); }
		// 116: s_load_dword vcc_lo, s[18:19], 0x2d8
		s106 = ubo(11);
		// 117: s_load_dwordx2 s[12:13], s[40:41], 0x100
		s12 = ubo(12);
		s13 = ubo(13);
		// 119: s_load_dwordx2 s[14:15], s[40:41], 0xd0
		s14 = ubo(14);
		s15 = ubo(15);
		// 120: v_fma_mix_f32 v31, v0, v19, v29 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v19), f16tof32(v29)); v31 = U(r0); }
		// 121: v_fma_mix_f32 v19, 1.0, v5, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v19 = U(r0); }
		// 122: v_fma_mix_f32 v5, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
		// 123: v_fma_mix_f32 v18, 1.0, v30, -v29 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v30), (-f16tof32(v29))); v18 = U(r0); }
		// 124: v_fma_mix_f32 v29, 1.0, v17, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v17 >> 16u)), (-f16tof32((v4 >> 16u)))); v29 = U(r0); }
		// 125: v_fma_mix_f32 v17, 1.0, v17, -v4 op_sel_hi:[0,1,1]
		if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v17), (-f16tof32(v4))); v17 = U(r0); }
		// 126: s_load_dwordx4 s[8:11], s[40:41], 0xc0
		s8 = ubo(16);
		s9 = ubo(17);
		s10 = ubo(18);
		// 127: s_load_dword s46, s[40:41], 0xf0
		s46 = ubo(19);
		// 128: v_mac_f32_e32 v31, v18, v1
		if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v31); v31 = U(r1); }
		// 129: v_fma_mix_f32 v32, v0, v29, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v29), f16tof32((v4 >> 16u))); v32 = U(r0); }
		// 130: v_fma_mix_f32 v4, v0, v17, v4 op_sel_hi:[0,0,1]
		if (ex) { float r0 = fma(F(v0), F(v17), f16tof32(v4)); v4 = U(r0); }
		// 132: v_mul_f32_sdwa v17, s27, s9 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s27), F(s9)); v17 = U(r0); }
		// 133: v_mul_f32_sdwa v18, s27, s10 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s27), F(s10)); v18 = U(r0); }
		// 134: v_add_f32_e32 v31, vcc_lo, v31
		if (ex) { float r0 = esc_fadd(F(s106), F(v31)); v31 = U(r0); }
		// 135: v_mac_f32_e32 v32, v5, v1
		if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 136: v_mac_f32_e32 v4, v19, v1
		if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 137: v_mul_f32_sdwa v19, s27, s8 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(s27), F(s8)); v19 = U(r0); }
		// 138: v_sub_f32_e32 v29, vcc_lo, v31
		if (ex) { float r0 = esc_fsub(F(s106), F(v31)); v29 = U(r0); }
		// 139: s_load_dwordx2 vcc, s[18:19], 0x2d0
		s106 = ubo(20);
		s107 = ubo(21);
		// 141: v_add_f32_e32 v5, vcc_lo, v4
		if (ex) { float r0 = esc_fadd(F(s106), F(v4)); v5 = U(r0); }
		// 142: v_add_f32_e32 v4, vcc_hi, v32
		if (ex) { float r0 = esc_fadd(F(s107), F(v32)); v4 = U(r0); }
		// 143: v_sub_f32_e32 v30, vcc_lo, v5
		if (ex) { float r0 = esc_fsub(F(s106), F(v5)); v30 = U(r0); }
		// 144: s_load_dword vcc_lo, s[18:19], 0x300
		s106 = ubo(22);
		// 146: v_mad_f32 v5, vcc_lo, s13, v8
		if (ex) { precise float r0 = F(s106) * F(s13); precise float r1 = r0 + F(v8); v5 = U(r1); }
		// 147: v_sub_f32_e32 v31, vcc_hi, v4
		if (ex) { float r0 = esc_fsub(F(s107), F(v4)); v31 = U(r0); }
		// 148: v_mad_f32 v4, vcc_lo, s12, v7
		if (ex) { precise float r0 = F(s106) * F(s12); precise float r1 = r0 + F(v7); v4 = U(r1); }
		// 149: s_load_dwordx2 vcc, s[40:41], 0xe0
		s106 = ubo(23);
		s107 = ubo(24);
		// 151: v_mul_f32_e32 v33, vcc_lo, v26
		if (ex) { float r0 = esc_fmul(F(s106), F(v26)); v33 = U(r0); }
		// 152: s_load_dword vcc_lo, s[40:41], 0xd8
		s106 = ubo(25);
		// 154: v_sub_f32_sdwa v34, vcc_lo, s15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fsub(F(s106), F(s15)); v34 = U(r0); }
		// 155: image_sample v[4:5], v[4:5], s[0:7], s[28:31] dmask:0x3 dim:SQ_RSRC_IMG_2D
		{ vec4 r = texture(tx1, vec2(F(v4), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
		// 156: v_mul_f32_e32 v32, v30, v30
		if (ex) { float r0 = esc_fmul(F(v30), F(v30)); v32 = U(r0); }
		// 157: v_mac_f32_e32 v32, v31, v31
		if (ex) { precise float r0 = F(v31) * F(v31); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 158: v_mac_f32_e32 v32, v29, v29
		if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 159: v_rsq_f32_e32 v35, v32
		if (ex) { v35 = U(inversesqrt(flush(F(v32)))); }
		// 160: v_mul_f32_e32 v32, v35, v30
		if (ex) { float r0 = esc_fmul(F(v35), F(v30)); v32 = U(r0); }
		// 161: v_mul_f32_e32 v30, v35, v31
		if (ex) { float r0 = esc_fmul(F(v35), F(v31)); v30 = U(r0); }
		// 162: v_mul_f32_e32 v31, v35, v29
		if (ex) { float r0 = esc_fmul(F(v35), F(v29)); v31 = U(r0); }
		// 163: v_rcp_f32_e32 v29, v34
		if (ex) { v29 = U((1.0 / flush(F(v34)))); }
		// 165: v_mad_f32 v4, 2.0, v4, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
		// 166: v_mad_f32 v5, 2.0, v5, -1.0
		if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
		// 167: v_mul_f32_e32 v34, v4, v4
		if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v34 = U(r0); }
		// 168: v_mac_f32_e32 v34, v5, v5
		if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 169: v_sub_f32_e32 v34, 1.0, v34
		if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v34)); v34 = U(r0); }
		// 170: v_max_f32_e32 v34, 0, v34
		if (ex) { v34 = U(fmax_e(F(0x00000000u), F(v34))); }
		// 171: v_sqrt_f32_e32 v34, v34
		if (ex) { v34 = U(sqrt(flush(F(v34)))); }
		// 172: v_mul_f32_e32 v36, v34, v27
		if (ex) { float r0 = esc_fmul(F(v34), F(v27)); v36 = U(r0); }
		// 173: v_mul_f32_e32 v37, v34, v28
		if (ex) { float r0 = esc_fmul(F(v34), F(v28)); v37 = U(r0); }
		// 174: v_madak_f32 v34, v34, v26, 0x358637bd
		if (ex) { precise float r0 = F(v34) * F(v26); precise float r1 = r0 + F(0x358637bdu); v34 = U(r1); }
		// 175: v_mac_f32_e32 v36, v4, v33
		if (ex) { precise float r0 = F(v4) * F(v33); precise float r1 = r0 + F(v36); v36 = U(r1); }
		// 176: v_mac_f32_e32 v37, v5, v33
		if (ex) { precise float r0 = F(v5) * F(v33); precise float r1 = r0 + F(v37); v37 = U(r1); }
		// 177: v_mul_f32_e32 v5, v36, v36
		if (ex) { float r0 = esc_fmul(F(v36), F(v36)); v5 = U(r0); }
		// 178: v_mac_f32_e32 v5, v37, v37
		if (ex) { precise float r0 = F(v37) * F(v37); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 179: v_mac_f32_e32 v5, v34, v34
		if (ex) { precise float r0 = F(v34) * F(v34); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 180: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 181: v_mad_f32 v35, v34, v5, -1.0
		if (ex) { precise float r0 = F(v34) * F(v5); precise float r1 = r0 + F(0xbf800000u); v35 = U(r1); }
		// 182: v_mul_f32_e32 v34, vcc_hi, v5
		if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v34 = U(r0); }
		// 183: v_mad_f32 v5, vcc_hi, v35, 1.0
		if (ex) { precise float r0 = F(s107) * F(v35); precise float r1 = r0 + F(0x3f800000u); v5 = U(r1); }
		// 184: v_mul_f32_e32 v33, v34, v37
		if (ex) { float r0 = esc_fmul(F(v34), F(v37)); v33 = U(r0); }
		// 185: v_mul_f32_e32 v34, v34, v36
		if (ex) { float r0 = esc_fmul(F(v34), F(v36)); v34 = U(r0); }
		// 186: v_mul_f32_e32 v35, v15, v34
		if (ex) { float r0 = esc_fmul(F(v15), F(v34)); v35 = U(r0); }
		// 187: v_mul_f32_e32 v4, v20, v34
		if (ex) { float r0 = esc_fmul(F(v20), F(v34)); v4 = U(r0); }
		// 188: v_mul_f32_e32 v34, v22, v34
		if (ex) { float r0 = esc_fmul(F(v22), F(v34)); v34 = U(r0); }
		// 189: v_mac_f32_e32 v35, v33, v24
		if (ex) { precise float r0 = F(v33) * F(v24); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 190: v_mac_f32_e32 v4, v33, v25
		if (ex) { precise float r0 = F(v33) * F(v25); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 191: v_mac_f32_e32 v34, v33, v23
		if (ex) { precise float r0 = F(v33) * F(v23); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 192: v_mac_f32_e32 v35, v5, v38
		if (ex) { precise float r0 = F(v5) * F(v38); precise float r1 = r0 + F(v35); v35 = U(r1); }
		// 193: v_mac_f32_e32 v4, v5, v39
		if (ex) { precise float r0 = F(v5) * F(v39); precise float r1 = r0 + F(v4); v4 = U(r1); }
		// 194: v_mac_f32_e32 v34, v5, v14
		if (ex) { precise float r0 = F(v5) * F(v14); precise float r1 = r0 + F(v34); v34 = U(r1); }
		// 195: v_mul_f32_e32 v5, v34, v34
		if (ex) { float r0 = esc_fmul(F(v34), F(v34)); v5 = U(r0); }
		// 196: v_mul_f32_e32 v32, v34, v32
		if (ex) { float r0 = esc_fmul(F(v34), F(v32)); v32 = U(r0); }
		// 197: v_mac_f32_e32 v5, v35, v35
		if (ex) { precise float r0 = F(v35) * F(v35); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 198: v_mac_f32_e32 v32, v30, v35
		if (ex) { precise float r0 = F(v30) * F(v35); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 199: v_mac_f32_e32 v5, v4, v4
		if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
		// 200: v_mac_f32_e32 v32, v31, v4
		if (ex) { precise float r0 = F(v31) * F(v4); precise float r1 = r0 + F(v32); v32 = U(r1); }
		// 201: v_rsq_f32_e32 v5, v5
		if (ex) { v5 = U(inversesqrt(flush(F(v5)))); }
		// 202: v_mul_f32_e32 v4, v5, v32
		if (ex) { float r0 = esc_fmul(F(v5), F(v32)); v4 = U(r0); }
		// 203: v_med3_f32 v4, 1.0, |v4|, 0
		if (ex) { v4 = U(fmed3_e(F(0x3f800000u), abs(F(v4)), F(0x00000000u))); }
		// 204: v_log_f32_e32 v4, v4
		if (ex) { v4 = U(log2(flush(F(v4)))); }
		// 205: v_mul_f32_e32 v4, s14, v4
		if (ex) { float r0 = esc_fmul(F(s14), F(v4)); v4 = U(r0); }
		// 206: v_exp_f32_e32 v4, v4
		if (ex) { v4 = U(exp2(flush(F(v4)))); }
		// 207: v_add_f32_sdwa v4, -s15, -v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fadd((-F(s15)), (-F(v4))); v4 = U(r0); }
		// 208: v_add_f32_e32 v4, 1.0, v4
		if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v4)); v4 = U(r0); }
		// 209: v_mul_f32_sdwa v5, v29, v4 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
		if (ex) { float r0 = esc_fmul(F(v29), F(v4)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
		// 210: v_madak_f32 v4, -2.0, v5, 0x40400000
		if (ex) { precise float r0 = F(0xc0000000u) * F(v5); precise float r1 = r0 + F(0x40400000u); v4 = U(r1); }
		// 211: v_mul_f32_e32 v5, v5, v5
		if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v5 = U(r0); }
		// 212: v_mul_f32_e32 v4, v5, v4
		if (ex) { float r0 = esc_fmul(F(v5), F(v4)); v4 = U(r0); }
		// 213: v_mul_f32_e32 v19, v19, v4
		if (ex) { float r0 = esc_fmul(F(v19), F(v4)); v19 = U(r0); }
		// 214: v_mul_f32_e32 v17, v17, v4
		if (ex) { float r0 = esc_fmul(F(v17), F(v4)); v17 = U(r0); }
		// 215: v_mul_f32_e32 v18, v18, v4
		if (ex) { float r0 = esc_fmul(F(v18), F(v4)); v18 = U(r0); }
	}
	// 216: v_mul_f32_e32 v4, v22, v27
	if (ex) { float r0 = esc_fmul(F(v22), F(v27)); v4 = U(r0); }
	// 217: v_mul_f32_e32 v5, v15, v27
	if (ex) { float r0 = esc_fmul(F(v15), F(v27)); v5 = U(r0); }
	// 218: v_mul_f32_e32 v21, v20, v27
	if (ex) { float r0 = esc_fmul(F(v20), F(v27)); v21 = U(r0); }
	m0 = ex; // 219: s_mov_b64 s[0:1], exec
	// 220: v_mad_f32 v20, v23, v28, v4
	if (ex) { precise float r0 = F(v23) * F(v28); precise float r1 = r0 + F(v4); v20 = U(r1); }
	// 221: v_mad_f32 v4, v24, v28, v5
	if (ex) { precise float r0 = F(v24) * F(v28); precise float r1 = r0 + F(v5); v4 = U(r1); }
	// 222: v_mac_f32_e32 v21, v28, v25
	if (ex) { precise float r0 = F(v28) * F(v25); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 223: v_mac_f32_e32 v20, v26, v14
	if (ex) { precise float r0 = F(v26) * F(v14); precise float r1 = r0 + F(v20); v20 = U(r1); }
	// 224: v_mac_f32_e32 v4, v26, v38
	if (ex) { precise float r0 = F(v26) * F(v38); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 225: v_mad_f32 v5, v39, v26, v21
	if (ex) { precise float r0 = F(v39) * F(v26); precise float r1 = r0 + F(v21); v5 = U(r1); }
	// 226: v_mul_f32_e32 v21, v20, v20
	if (ex) { float r0 = esc_fmul(F(v20), F(v20)); v21 = U(r0); }
	// 227: v_mac_f32_e32 v21, v4, v4
	if (ex) { precise float r0 = F(v4) * F(v4); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 228: v_mac_f32_e32 v21, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 229: v_rsq_f32_e32 v23, v21
	if (ex) { v23 = U(inversesqrt(flush(F(v21)))); }
	// 230: v_mul_f32_e32 v21, v23, v20
	if (ex) { float r0 = esc_fmul(F(v23), F(v20)); v21 = U(r0); }
	// 231: v_mul_f32_e32 v22, v23, v5
	if (ex) { float r0 = esc_fmul(F(v23), F(v5)); v22 = U(r0); }
	// 232: v_mul_f32_e32 v20, v23, v4
	if (ex) { float r0 = esc_fmul(F(v23), F(v4)); v20 = U(r0); }
	// 233: v_mad_f32 v4, |v23|, |v4|, |v21|
	if (ex) { precise float r0 = abs(F(v23)) * abs(F(v4)); precise float r1 = r0 + abs(F(v21)); v4 = U(r1); }
	// 234: v_mac_f32_e64 v4, |v5|, |v23|
	if (ex) { precise float r0 = abs(F(v5)) * abs(F(v23)); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 235: v_rcp_f32_e32 v4, v4
	if (ex) { v4 = U((1.0 / flush(F(v4)))); }
	// 236: v_mul_f32_e32 v22, v4, v22
	if (ex) { float r0 = esc_fmul(F(v4), F(v22)); v22 = U(r0); }
	// 237: v_mul_f32_e32 v21, v4, v21
	if (ex) { float r0 = esc_fmul(F(v4), F(v21)); v21 = U(r0); }
	// 238: v_mul_f32_e32 v5, v4, v20
	if (ex) { float r0 = esc_fmul(F(v4), F(v20)); v5 = U(r0); }
	// 239: v_mov_b32_e32 v4, v21
	if (ex) { v4 = v21; }
	ex = ex && !(F(v22) >= F(0x00000000u)); // 240: v_cmpx_nge_f32_sdwa v22, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v21)); // 242: v_cmp_le_f32_e32 vcc, 0, v21
	// 243: v_add_f32_sdwa v4, -1.0, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v5))); v4 = U(r0); }
	// 244: v_add_f32_sdwa v20, -1.0, |v21| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v21))); v20 = U(r0); }
	// 245: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v5)); // 246: v_cmp_le_f32_e32 vcc, 0, v5
	// 247: v_cndmask_b32_sdwa v5, v20, -v20, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v5 = (m106 ? U((-F(v20))) : v20); }
	ex = m0; // 248: s_mov_b64 exec, s[0:1]
	// 249: v_add_f32_sdwa v20, |v14|, |v38| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v14)), abs(F(v38))); v20 = U(r0); }
	// 250: v_add_f32_sdwa v20, v20, |v39| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v20), abs(F(v39))); v20 = U(r0); }
	// 251: v_rcp_f32_e32 v20, v20
	if (ex) { v20 = U((1.0 / flush(F(v20)))); }
	// 252: v_mul_f32_e32 v16, v20, v39
	if (ex) { float r0 = esc_fmul(F(v20), F(v39)); v16 = U(r0); }
	// 253: v_mul_f32_e32 v14, v20, v14
	if (ex) { float r0 = esc_fmul(F(v20), F(v14)); v14 = U(r0); }
	// 254: v_mul_f32_e32 v20, v20, v38
	if (ex) { float r0 = esc_fmul(F(v20), F(v38)); v20 = U(r0); }
	// 255: v_mov_b32_e32 v15, v14
	if (ex) { v15 = v14; }
	ex = ex && !(F(v16) >= F(0x00000000u)); // 256: v_cmpx_nge_f32_sdwa v16, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v14)); // 258: v_cmp_le_f32_e32 vcc, 0, v14
	// 259: v_add_f32_sdwa v15, -1.0, |v20| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v20))); v15 = U(r0); }
	// 260: v_add_f32_sdwa v14, -1.0, |v14| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v14))); v14 = U(r0); }
	// 261: v_cndmask_b32_sdwa v15, v15, -v15, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v15 = (m106 ? U((-F(v15))) : v15); }
	m106 = ex && (F(0x00000000u) <= F(v20)); // 262: v_cmp_le_f32_e32 vcc, 0, v20
	// 263: v_cndmask_b32_sdwa v20, v14, -v14, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v20 = (m106 ? U((-F(v14))) : v14); }
	ex = m0; // 264: s_mov_b64 exec, s[0:1]
	// 265: s_load_dwordx2 s[44:45], s[18:19], 0x2a8
	s44 = ubo(26);
	s45 = ubo(27);
	// 266: v_fma_mix_f32 v10, 1.0, v10, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v10 >> 16u)), (-f16tof32((v11 >> 16u)))); v10 = U(r0); }
	// 267: v_fma_mix_f32 v13, 1.0, v13, -v11 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v13 >> 16u)), (-f16tof32((v11 >> 16u)))); v13 = U(r0); }
	// 268: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 269: v_fma_f32 v14, 0.5, v20, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v20), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 270: v_fma_f32 v5, 0.5, v5, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v5), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 271: v_fma_mix_f32 v16, v0, v10, v11 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v10), f16tof32((v11 >> 16u))); v16 = U(r0); }
	// 272: v_interp_p1_f32_e32 v11, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 273: v_fma_f32 v15, 0.5, v15, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v15), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v15 = U(cl); }
	// 276: v_mac_f32_e64 v16, v13, v1 clamp
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v16); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
	if (ex) v11 = iattr(0, 2); // 277: v_interp_p2_f32_e32 v11, v1, attr0.z
	// 278: v_mad_f32 v13, 0x437f0000, v14, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 279: v_mad_f32 v15, 0x437f0000, v15, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v15); precise float r1 = r0 + F(0x3f000000u); v15 = U(r1); }
	// 281: v_fma_f32 v14, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v14 = U(cl); }
	// 282: v_rcp_f32_e32 v4, v11
	if (ex) { v4 = U((1.0 / flush(F(v11)))); }
	// 283: v_mad_f32 v10, 0x457ff000, v5, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v5); precise float r1 = r0 + F(0x3f000000u); v10 = U(r1); }
	// 284: v_mad_f32 v5, 0x41700000, v16, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v16); precise float r1 = r0 + F(0x3f000000u); v5 = U(r1); }
	// 285: v_cvt_u32_f32_e32 v11, v15
	if (ex) { v11 = cvt_u32(F(v15)); }
	// 286: v_mad_f32 v14, 0x457ff000, v14, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v14); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	m106 = ex && !(F(v9) <= F(s36)); // 287: v_cmp_nle_f32_sdwa vcc, v9, s36 src0_sel:DWORD src1_sel:DWORD
	// 288: v_cvt_u32_f32_e32 v10, v10
	if (ex) { v10 = cvt_u32(F(v10)); }
	// 289: v_cvt_u32_f32_sdwa v15, v13 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v15 = (v15 & 0xff00ffffu) | ((cvt_u32(F(v13)) & 0xffu) << 16u); }
	// 290: v_interp_p1_f32_e32 v13, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	// 291: v_interp_p1_f32_e32 v0, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	m36 = ex && !(F(v12) <= F(s36)); // 292: v_cmp_nle_f32_sdwa s[36:37], v12, s36 src0_sel:DWORD src1_sel:DWORD
	// 293: v_and_b32_e32 v10, 0xfff, v10
	if (ex) { v10 = (0x00000fffu & v10); }
	// 294: v_lshlrev_b32_sdwa v15, 8, v15 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v15 = (((v15 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	if (ex) v13 = iattr(0, 1); // 295: v_interp_p2_f32_e32 v13, v1, attr0.y
	if (ex) v0 = iattr(0, 0); // 296: v_interp_p2_f32_e32 v0, v1, attr0.x
	// 297: v_cvt_u32_f32_e32 v1, v14
	if (ex) { v1 = cvt_u32(F(v14)); }
	// 298: v_and_or_b32 v14, 0xff, v11, v15
	if (ex) { v14 = ((0x000000ffu & v11) | v15); }
	// 299: v_mul_f32_e32 v11, v4, v13
	if (ex) { float r0 = esc_fmul(F(v4), F(v13)); v11 = U(r0); }
	// 300: v_mul_f32_e32 v0, v4, v0
	if (ex) { float r0 = esc_fmul(F(v4), F(v0)); v0 = U(r0); }
	// 301: v_lshlrev_b32_e32 v15, 12, v10
	if (ex) { v15 = (v10 << (0x0000000cu & 31u)); }
	// 302: v_cvt_u32_f32_e32 v10, v5
	if (ex) { v10 = cvt_u32(F(v5)); }
	// 303: v_cndmask_b32_e32 v13, 0, v9, vcc
	if (ex) { v13 = (m106 ? v9 : 0x00000000u); }
	// 304: v_mad_f32 v20, -0.5, v11, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v20 = U(r1); }
	// 305: s_load_dword vcc_lo, s[40:41], 0x60
	s106 = ubo(28);
	// 306: v_cndmask_b32_e64 v9, 0, v12, s[36:37]
	if (ex) { v9 = (m36 ? v12 : 0x00000000u); }
	// 307: v_lshl_or_b32 v16, v10, 4, 0x8001
	if (ex) { v16 = ((v10 << (0x00000004u & 31u)) | 0x00008001u); }
	// 308: s_load_dwordx4 s[36:39], s[40:41], 0x50
	s36 = ubo(29);
	s37 = ubo(30);
	s38 = ubo(31);
	// 310: v_mad_f32 v20, v3, s45, -v20
	if (ex) { precise float r0 = F(v3) * F(s45); precise float r1 = r0 + (-F(v20)); v20 = U(r1); }
	// 311: image_sample v[3:5], v[7:8], s[0:7], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v7), F(v8))); if (ex) { v3 = U(r[0]); v4 = U(r[1]); v5 = U(r[2]); } }
	// 312: v_mul_f32_e32 v12, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v12 = U(r0); }
	// 313: v_mad_f32 v6, 0.5, v0, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v0); precise float r1 = r0 + F(0x3f000000u); v6 = U(r1); }
	// 314: v_and_or_b32 v11, 0xfff, v1, v15
	if (ex) { v11 = ((0x00000fffu & v1) | v15); }
	// 315: v_mul_f32_sdwa v15, s27, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s27), F(s106)); v15 = U(r0); }
	// 316: s_load_dwordx2 vcc, s[40:41], 0x20
	s106 = ubo(32);
	s107 = ubo(33);
	// 317: v_mad_f32 v6, s44, v2, -v6
	if (ex) { precise float r0 = F(s44) * F(v2); precise float r1 = r0 + (-F(v6)); v6 = U(r1); }
	// 318: image_sample v[0:2], v[7:8], s[8:15], s[28:31] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v7), F(v8))); if (ex) { v0 = U(r[0]); v1 = U(r[1]); v2 = U(r[2]); } }
	// 319: v_cvt_pkrtz_f16_f32_e32 v10, v6, v20
	if (ex) { v10 = pkrtz(F(v6), F(v20)); }
	// 320: image_sample v[6:7], v[7:8], s[16:23], s[32:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v7), F(v8))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); } }
	// 322: v_mul_f32_sdwa v20, 2.0, vcc_lo dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(s106)); v20 = U(r0); }
	// 323: v_max_f32_sdwa v8, 0, vcc_hi clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(s107)), 0.0, 1.0); v8 = U(cl); }
	// 324: v_med3_f32 v20, 1.0, v20, 0 clamp
	if (ex) { float cl = clamp(fmed3_e(F(0x3f800000u), F(v20), F(0x00000000u)), 0.0, 1.0); v20 = U(cl); }
	// 325: v_mad_f32 v21, 0x41700000, v8, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v8); precise float r1 = r0 + F(0x3f000000u); v21 = U(r1); }
	// 326: v_and_b32_e32 v8, 0xff0080f1, v16
	if (ex) { v8 = (0xff0080f1u & v16); }
	// 327: v_mad_f32 v16, 0x41700000, v20, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v20); precise float r1 = r0 + F(0x3f000000u); v16 = U(r1); }
	// 328: v_cvt_u32_f32_e32 v20, v21
	if (ex) { v20 = cvt_u32(F(v21)); }
	// 329: v_cvt_u32_f32_e32 v16, v16
	if (ex) { v16 = cvt_u32(F(v16)); }
	// 330: v_lshl_or_b32 v8, v20, 20, v8
	if (ex) { v8 = ((v20 << (0x00000014u & 31u)) | v8); }
	// 331: v_lshl_or_b32 v14, v16, 16, v14
	if (ex) { v14 = ((v16 << (0x00000010u & 31u)) | v14); }
	// 332: v_cvt_pk_u8_f32 v8, v12, 3, v8
	if (ex) { v8 = cvt_pk_u8(F(v12), 0x00000003u, v8); }
	// 333: v_and_b32_e32 v23, 0xf0ffffff, v14
	if (ex) { v23 = (0xf0ffffffu & v14); }
	// 335: v_mul_f32_e32 v5, s38, v5
	if (ex) { float r0 = esc_fmul(F(s38), F(v5)); v5 = U(r0); }
	// 336: v_mul_f32_e32 v4, s37, v4
	if (ex) { float r0 = esc_fmul(F(s37), F(v4)); v4 = U(r0); }
	// 337: v_mul_f32_e32 v16, s36, v3
	if (ex) { float r0 = esc_fmul(F(s36), F(v3)); v16 = U(r0); }
	// 338: v_log_f32_sdwa v12, |v5| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v5))))); }
	// 339: v_log_f32_sdwa v5, |v4| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v5 = U(log2(flush(abs(F(v4))))); }
	// 340: v_log_f32_sdwa v4, |v16| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v4 = U(log2(flush(abs(F(v16))))); }
	// 342: v_mul_f32_e32 v14, v15, v0
	if (ex) { float r0 = esc_fmul(F(v15), F(v0)); v14 = U(r0); }
	// 343: v_mad_f32 v20, -v15, v1, s25
	if (ex) { precise float r0 = (-F(v15)) * F(v1); precise float r1 = r0 + F(s25); v20 = U(r1); }
	// 344: v_mul_f32_e32 v16, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v16 = U(r0); }
	// 345: v_mul_f32_e32 v5, 0x3ee8ba2e, v5
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v5)); v5 = U(r0); }
	// 346: v_mad_f32 v12, -v15, v0, s24
	if (ex) { precise float r0 = (-F(v15)) * F(v0); precise float r1 = r0 + F(s24); v12 = U(r1); }
	// 347: v_mul_f32_e32 v21, v15, v1
	if (ex) { float r0 = esc_fmul(F(v15), F(v1)); v21 = U(r0); }
	// 348: v_mul_f32_e32 v22, v15, v2
	if (ex) { float r0 = esc_fmul(F(v15), F(v2)); v22 = U(r0); }
	// 349: v_mad_f32 v2, -v15, v2, s26
	if (ex) { precise float r0 = (-F(v15)) * F(v2); precise float r1 = r0 + F(s26); v2 = U(r1); }
	// 351: v_mad_f32 v15, v7, s46, -v7
	if (ex) { precise float r0 = F(v7) * F(s46); precise float r1 = r0 + (-F(v7)); v15 = U(r1); }
	// 352: v_exp_f32_e32 v0, v16
	if (ex) { v0 = U(exp2(flush(F(v16)))); }
	// 353: v_max_f32_sdwa v6, 0, v6 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v6)), 0.0, 1.0); v6 = U(cl); }
	// 354: v_exp_f32_e32 v1, v5
	if (ex) { v1 = U(exp2(flush(F(v5)))); }
	// 355: v_mac_f32_e32 v14, v12, v13
	if (ex) { precise float r0 = F(v12) * F(v13); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 356: v_mac_f32_e32 v7, v15, v9
	if (ex) { precise float r0 = F(v15) * F(v9); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 357: v_mac_f32_e32 v21, v20, v13
	if (ex) { precise float r0 = F(v20) * F(v13); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 358: v_mac_f32_e32 v22, v2, v13
	if (ex) { precise float r0 = F(v2) * F(v13); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 359: v_mul_f32_e32 v6, 0x437f0000, v6
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v6)); v6 = U(r0); }
	// 360: v_mul_f32_e32 v1, 0x437f0000, v1
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v1)); v1 = U(r0); }
	// 361: v_mul_f32_e32 v5, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v5 = U(r0); }
	// 362: v_mul_f32_e32 v7, 0x3ee8ba2e, v4
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v4)); v7 = U(r0); }
	// 363: v_mac_f32_e32 v14, v9, v19
	if (ex) { precise float r0 = F(v9) * F(v19); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 364: v_mac_f32_e32 v21, v9, v17
	if (ex) { precise float r0 = F(v9) * F(v17); precise float r1 = r0 + F(v21); v21 = U(r1); }
	// 365: v_mac_f32_e32 v22, v9, v18
	if (ex) { precise float r0 = F(v9) * F(v18); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 366: v_cvt_pk_u8_f32 v4, v5, 3, 0
	if (ex) { v4 = cvt_pk_u8(F(v5), 0x00000003u, 0x00000000u); }
	// 367: v_exp_f32_e32 v7, v7
	if (ex) { v7 = U(exp2(flush(F(v7)))); }
	// 368: v_mul_f32_e32 v12, 0x3a83126f, v14
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v14)); v12 = U(r0); }
	// 369: v_mul_f32_e32 v2, 0x3a83126f, v21
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v21)); v2 = U(r0); }
	// 370: v_mul_f32_e32 v9, 0x3a83126f, v22
	if (ex) { float r0 = esc_fmul(F(0x3a83126fu), F(v22)); v9 = U(r0); }
	// 371: v_cvt_pk_u8_f32 v5, v6, 3, v11
	if (ex) { v5 = cvt_pk_u8(F(v6), 0x00000003u, v11); }
	// 372: v_mul_f32_e32 v6, 0x437f0000, v7
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v7)); v6 = U(r0); }
	// 373: v_mul_f32_e32 v7, 0x437f0000, v0
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v0)); v7 = U(r0); }
	// 374: v_cvt_pkrtz_f16_f32_e32 v2, v12, v2
	if (ex) { v2 = pkrtz(F(v12), F(v2)); }
	// 375: v_cvt_pkrtz_f16_f32_e64 v0, v9, 0
	if (ex) { v0 = pkrtz(F(v9), F(0x00000000u)); }
	// 376: v_cvt_pk_u8_f32 v4, v7, 2, v4
	if (ex) { v4 = cvt_pk_u8(F(v7), 0x00000002u, v4); }
	// 377: v_cvt_pk_u8_f32 v1, v1, 1, v4
	if (ex) { v1 = cvt_pk_u8(F(v1), 0x00000001u, v4); }
	// 378: v_cvt_pk_u8_f32 v1, v6, 0, v1
	if (ex) { v1 = cvt_pk_u8(F(v6), 0x00000000u, v1); }
	ex = m42; // 379: s_mov_b64 exec, s[42:43]
	if (ex) mrt0 = uvec4(v1, 0u, 0u, 0u); // 380: exp mrt0 v1, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 381: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v8, 0u, 0u, 0u); // 382: exp mrt2 v8, off, off, off
	if (ex) mrt3 = uvec4(v23, 0u, 0u, 0u); // 383: exp mrt3 v23, off, off, off
	if (ex) mrt4 = uvec4(v10, 0u, 0u, 0u); // 384: exp mrt4 v10, v10, off, off compr
	if (ex) mrt5 = uvec4(v2, v0, 0u, 0u); // 385: exp mrt5 v2, v2, v0, v0 done compr
}
