// GENERADO por tools/rn/escena/gen.py desde 184e45e3e92e6ac7 (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.
void esc_main() {
	uint v0 = 0u, v1 = 0u, v2 = 0u, v3 = 0u, v4 = 0u, v5 = 0u, v6 = 0u, v7 = 0u, v8 = 0u, v9 = 0u, v10 = 0u, v11 = 0u, v12 = 0u, v13 = 0u, v14 = 0u, v15 = 0u, v16 = 0u, v17 = 0u, v18 = 0u, v19 = 0u, v20 = 0u, v21 = 0u, v22 = 0u, v23 = 0u, v24 = 0u, v25 = 0u, v26 = 0u, v27 = 0u, v28 = 0u, v29 = 0u, v30 = 0u, v31 = 0u, v32 = 0u, v33 = 0u, v34 = 0u, v35 = 0u, v36 = 0u, v37 = 0u, v38 = 0u, v39 = 0u, v40 = 0u, v41 = 0u, v42 = 0u, v43 = 0u, v44 = 0u, v45 = 0u, v46 = 0u, v47 = 0u, v48 = 0u, v49 = 0u, v50 = 0u, v51 = 0u, v52 = 0u, v53 = 0u, v54 = 0u, v55 = 0u, v56 = 0u, v57 = 0u, v58 = 0u, v59 = 0u, v60 = 0u, v61 = 0u, v62 = 0u, v63 = 0u, v64 = 0u, v65 = 0u, v66 = 0u, v67 = 0u, v68 = 0u, v69 = 0u, v70 = 0u, v71 = 0u, v72 = 0u, v73 = 0u, v74 = 0u, v75 = 0u, v76 = 0u, v77 = 0u, v78 = 0u, v79 = 0u;
	uint s0 = 0u, s1 = 0u, s2 = 0u, s3 = 0u, s4 = 0u, s5 = 0u, s6 = 0u, s7 = 0u, s8 = 0u, s9 = 0u, s10 = 0u, s11 = 0u, s12 = 0u, s13 = 0u, s14 = 0u, s15 = 0u, s16 = 0u, s17 = 0u, s18 = 0u, s19 = 0u, s20 = 0u, s21 = 0u, s22 = 0u, s23 = 0u, s24 = 0u, s25 = 0u, s26 = 0u, s27 = 0u, s28 = 0u, s29 = 0u, s30 = 0u, s31 = 0u, s32 = 0u, s33 = 0u, s34 = 0u, s35 = 0u, s36 = 0u, s37 = 0u, s38 = 0u, s39 = 0u, s40 = 0u, s41 = 0u, s42 = 0u, s43 = 0u, s44 = 0u, s45 = 0u, s46 = 0u, s47 = 0u, s48 = 0u, s49 = 0u, s50 = 0u, s51 = 0u, s52 = 0u, s53 = 0u, s54 = 0u, s55 = 0u, s56 = 0u, s57 = 0u, s58 = 0u, s59 = 0u, s60 = 0u, s61 = 0u, s62 = 0u, s63 = 0u, s64 = 0u, s65 = 0u, s66 = 0u, s67 = 0u, s68 = 0u, s69 = 0u, s70 = 0u, s71 = 0u, s72 = 0u, s73 = 0u, s74 = 0u, s75 = 0u, s76 = 0u, s77 = 0u, s78 = 0u, s79 = 0u, s80 = 0u, s81 = 0u, s82 = 0u, s83 = 0u, s84 = 0u, s85 = 0u, s86 = 0u, s87 = 0u, s88 = 0u, s89 = 0u, s90 = 0u, s91 = 0u, s92 = 0u, s93 = 0u, s94 = 0u, s95 = 0u, s96 = 0u, s97 = 0u, s98 = 0u, s99 = 0u, s100 = 0u, s101 = 0u, s102 = 0u, s103 = 0u, s104 = 0u, s105 = 0u, s106 = 0u, s107 = 0u;
	bool ex = true;
	bool m0 = false, m2 = false, m4 = false, m6 = false, m8 = false, m10 = false, m12 = false, m14 = false, m16 = false, m18 = false, m20 = false, m22 = false, m24 = false, m26 = false, m28 = false, m30 = false, m32 = false, m34 = false, m36 = false, m38 = false, m40 = false, m42 = false, m44 = false, m46 = false, m48 = false, m50 = false, m52 = false, m54 = false, m56 = false, m58 = false, m60 = false, m62 = false, m64 = false, m66 = false, m68 = false, m70 = false, m72 = false, m74 = false, m76 = false, m78 = false, m80 = false, m82 = false, m84 = false, m86 = false, m88 = false, m90 = false, m92 = false, m94 = false, m96 = false, m98 = false, m100 = false, m102 = false, m104 = false, m106 = false;
	v0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);
	s66 = 0x3f733333u; // 5: s_mov_b32 s66, 0x3f733333
	// 10: s_load_dwordx2 s[2:3], s[52:53], 0x78
	s2 = ubo(0);
	s3 = ubo(1);
	// 11: s_load_dwordx4 s[48:51], s[52:53], 0x68
	s48 = ubo(2);
	s49 = ubo(3);
	s50 = ubo(4);
	s51 = ubo(5);
	// 12: s_load_dword vcc_lo, s[52:53], 0x80
	s106 = ubo(6);
	// 14: s_load_dwordx2 s[58:59], s[52:53], 0xb8
	s58 = ubo(7);
	s59 = ubo(8);
	// 15: s_load_dwordx4 s[40:43], s[52:53], 0xa8
	s40 = ubo(9);
	s41 = ubo(10);
	s42 = ubo(11);
	s43 = ubo(12);
	// 16: s_load_dword vcc_hi, s[52:53], 0xc0
	s107 = ubo(13);
	// 18: s_load_dwordx2 s[60:61], s[52:53], 0x38
	s60 = ubo(14);
	s61 = ubo(15);
	// 19: s_load_dwordx2 s[62:63], s[52:53], 0x20
	s62 = ubo(16);
	s63 = ubo(17);
	// 20: s_load_dword s65, s[52:53], 0xf0
	s65 = ubo(18);
	// 21: s_load_dword s64, s[52:53], 0x10c
	s64 = ubo(19);
	s67 = 0xbf666666u; // 22: s_mov_b32 s67, 0xbf666666
	m54 = ex; // 23: s_mov_b64 s[54:55], exec
	ex = esc_exec_vivo(); // 24: s_wqm_b64 exec, exec
	// 26: v_interp_p1_f32_e32 v28, v0, attr0.x  (v_interp_p1: nada, como el emulador)
	// 27: v_interp_p1_f32_e32 v29, v0, attr0.y  (v_interp_p1: nada, como el emulador)
	if (ex) v4 = imov(4, 2, 2); // 28: v_interp_mov_f32_e32 v4, p0, attr4.z
	if (ex) v20 = imov(4, 2, 0); // 29: v_interp_mov_f32_e32 v20, p10, attr4.z
	if (ex) v17 = imov(4, 2, 1); // 30: v_interp_mov_f32_e32 v17, p20, attr4.z
	if (ex) v28 = iattr(0, 0); // 31: v_interp_p2_f32_e32 v28, v1, attr0.x
	if (ex) v29 = iattr(0, 1); // 32: v_interp_p2_f32_e32 v29, v1, attr0.y
	// 33: v_cvt_f32_u32_sdwa v5, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v5 = U(float(((v4 >> 0u) & 0xffffu))); }
	// 34: v_cvt_f32_u32_sdwa v16, v20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v16 = U(float(((v20 >> 0u) & 0xffffu))); }
	// 35: v_cvt_f32_u32_sdwa v22, v4 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v22 = U(float(((v4 >> 16u) & 0xffffu))); }
	// 37: v_mad_f32 v26, s3, v28, s50
	if (ex) { precise float r0 = F(s3) * F(v28); precise float r1 = r0 + F(s50); v26 = U(r1); }
	// 38: image_sample v[13:15], v[28:29], s[4:11], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx0, vec2(F(v28), F(v29))); if (ex) { v13 = U(r[0]); v14 = U(r[1]); v15 = U(r[2]); } }
	// 39: image_sample v[10:12], v[28:29], s[12:19], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx1, vec2(F(v28), F(v29))); if (ex) { v10 = U(r[0]); v11 = U(r[1]); v12 = U(r[2]); } }
	// 40: v_mad_f32 v27, vcc_lo, v29, s51
	if (ex) { precise float r0 = F(s106) * F(v29); precise float r1 = r0 + F(s51); v27 = U(r1); }
	// 41: v_mul_f32_e32 v18, 0x37800080, v5
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v5)); v18 = U(r0); }
	// 42: v_mad_f32 v25, vcc_hi, v29, s43
	if (ex) { precise float r0 = F(s107) * F(v29); precise float r1 = r0 + F(s43); v25 = U(r1); }
	// 43: v_mad_f32 v24, s59, v28, s42
	if (ex) { precise float r0 = F(s59) * F(v28); precise float r1 = r0 + F(s42); v24 = U(r1); }
	if (ex) v21 = imov(4, 3, 2); // 44: v_interp_mov_f32_e32 v21, p0, attr4.w
	// 45: image_sample v[7:9], v[26:27], s[20:27], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx2, vec2(F(v26), F(v27))); if (ex) { v7 = U(r[0]); v8 = U(r[1]); v9 = U(r[2]); } }
	// 46: v_mad_f32 v23, 0x37800080, v16, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v16); precise float r1 = r0 + (-F(v18)); v23 = U(r1); }
	// 47: v_cvt_f32_u32_sdwa v19, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v19 = U(float(((v17 >> 0u) & 0xffffu))); }
	// 48: image_sample v[4:6], v[24:25], s[28:35], s[44:47] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx3, vec2(F(v24), F(v25))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); v6 = U(r[2]); } }
	// 49: v_mul_f32_e32 v33, 0x37800080, v22
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v22)); v33 = U(r0); }
	// 50: v_cvt_f32_u32_sdwa v22, v20 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v22 = U(float(((v20 >> 16u) & 0xffffu))); }
	// 51: v_cvt_f32_u32_sdwa v20, v21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v20 = U(float(((v21 >> 0u) & 0xffffu))); }
	// 52: v_mad_f32 v19, 0x37800080, v19, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v19); precise float r1 = r0 + (-F(v18)); v19 = U(r1); }
	// 53: v_cvt_f32_u32_sdwa v17, v17 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_1
	if (ex) { v17 = U(float(((v17 >> 16u) & 0xffffu))); }
	if (ex) v21 = imov(4, 3, 1); // 54: v_interp_mov_f32_e32 v21, p20, attr4.w
	// 55: v_mad_f32 v22, 0x37800080, v22, -v33
	if (ex) { precise float r0 = F(0x37800080u) * F(v22); precise float r1 = r0 + (-F(v33)); v22 = U(r1); }
	// 56: v_mad_f32 v32, v0, v23, v18
	if (ex) { precise float r0 = F(v0) * F(v23); precise float r1 = r0 + F(v18); v32 = U(r1); }
	if (ex) v23 = imov(4, 3, 0); // 57: v_interp_mov_f32_e32 v23, p10, attr4.w
	// 58: v_mul_f32_e32 v18, 0x37800080, v20
	if (ex) { float r0 = esc_fmul(F(0x37800080u), F(v20)); v18 = U(r0); }
	// 59: v_sub_f32_sdwa v31, vcc_lo, s3 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s106), F(s3)); v31 = U(r0); }
	// 60: v_mad_f32 v22, v0, v22, v33
	if (ex) { precise float r0 = F(v0) * F(v22); precise float r1 = r0 + F(v33); v22 = U(r1); }
	// 61: v_mad_f32 v33, 0x37800080, v17, -v33
	if (ex) { precise float r0 = F(0x37800080u) * F(v17); precise float r1 = r0 + (-F(v33)); v33 = U(r1); }
	// 62: v_cvt_f32_u32_sdwa v30, v23 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v30 = U(float(((v23 >> 0u) & 0xffffu))); }
	if (ex) v35 = imov(2, 3, 0); // 63: v_interp_mov_f32_e32 v35, p10, attr2.w
	if (ex) v37 = imov(4, 1, 0); // 64: v_interp_mov_f32_e32 v37, p10, attr4.y
	// 65: v_mac_f32_e32 v32, v19, v1
	if (ex) { precise float r0 = F(v19) * F(v1); precise float r1 = r0 + F(v32); v32 = U(r1); }
	// 66: v_cvt_f32_u32_sdwa v19, v21 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:WORD_0
	if (ex) { v19 = U(float(((v21 >> 0u) & 0xffffu))); }
	// 67: v_mad_f32 v30, 0x37800080, v30, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v30); precise float r1 = r0 + (-F(v18)); v30 = U(r1); }
	// 68: v_mac_f32_e32 v22, v33, v1
	if (ex) { precise float r0 = F(v33) * F(v1); precise float r1 = r0 + F(v22); v22 = U(r1); }
	if (ex) v33 = imov(4, 1, 1); // 69: v_interp_mov_f32_e32 v33, p20, attr4.y
	if (ex) v44 = imov(4, 0, 0); // 70: v_interp_mov_f32_e32 v44, p10, attr4.x
	// 71: v_mad_f32 v20, 2.0, v32, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v32); precise float r1 = r0 + F(0xbf800000u); v20 = U(r1); }
	// 72: v_mad_f32 v30, v0, v30, v18
	if (ex) { precise float r0 = F(v0) * F(v30); precise float r1 = r0 + F(v18); v30 = U(r1); }
	// 73: v_mad_f32 v18, 0x37800080, v19, -v18
	if (ex) { precise float r0 = F(0x37800080u) * F(v19); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	if (ex) v32 = imov(2, 3, 1); // 74: v_interp_mov_f32_e32 v32, p20, attr2.w
	// 75: v_mad_f32 v34, 2.0, v22, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v22); precise float r1 = r0 + F(0xbf800000u); v34 = U(r1); }
	if (ex) v22 = imov(4, 1, 2); // 76: v_interp_mov_f32_e32 v22, p0, attr4.y
	if (ex) v51 = imov(4, 0, 1); // 77: v_interp_mov_f32_e32 v51, p20, attr4.x
	// 78: v_mac_f32_e32 v30, v18, v1
	if (ex) { precise float r0 = F(v18) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	if (ex) v41 = imov(2, 2, 2); // 79: v_interp_mov_f32_e32 v41, p0, attr2.z
	if (ex) v42 = imov(2, 2, 0); // 80: v_interp_mov_f32_e32 v42, p10, attr2.z
	// 81: v_fma_mix_f32 v39, 1.0, v37, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v37), (-f16tof32(v22))); v39 = U(r0); }
	// 82: v_fma_mix_f32 v54, 1.0, v33, -v22 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v33), (-f16tof32(v22))); v54 = U(r0); }
	// 83: s_load_dword vcc_lo, s[52:53], 0x40
	s106 = ubo(20);
	// 84: v_mad_f32 v16, 0.5, v31, s3
	if (ex) { precise float r0 = F(0x3f000000u) * F(v31); precise float r1 = r0 + F(s3); v16 = U(r1); }
	if (ex) v31 = imov(2, 3, 2); // 85: v_interp_mov_f32_e32 v31, p0, attr2.w
	// 86: v_fma_mix_f32 v39, v0, v39, v22 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v39), f16tof32(v22)); v39 = U(r0); }
	// 87: v_fma_mix_f32 v53, 1.0, v42, -v41 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v42 >> 16u)), (-f16tof32((v41 >> 16u)))); v53 = U(r0); }
	// 89: v_rcp_f32_e32 v23, vcc_lo
	if (ex) { v23 = U((1.0 / flush(F(s106)))); }
	// 90: v_rcp_f32_e32 v16, v16
	if (ex) { v16 = U((1.0 / flush(F(v16)))); }
	// 91: v_fma_mix_f32 v45, 1.0, v35, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v35), (-f16tof32(v31))); v45 = U(r0); }
	// 92: v_fma_mix_f32 v35, 1.0, v35, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v35 >> 16u)), (-f16tof32((v31 >> 16u)))); v35 = U(r0); }
	// 93: v_sub_f32_sdwa v21, vcc_hi, s59 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s107), F(s59)); v21 = U(r0); }
	// 94: v_rcp_f32_e32 v17, s2
	if (ex) { v17 = U((1.0 / flush(F(s2)))); }
	// 95: v_mul_f32_e32 v43, s49, v16
	if (ex) { float r0 = esc_fmul(F(s49), F(v16)); v43 = U(r0); }
	// 96: v_fma_mix_f32 v63, v0, v45, v31 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v45), f16tof32(v31)); v63 = U(r0); }
	// 97: v_fma_mix_f32 v45, 1.0, v32, -v31 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v32), (-f16tof32(v31))); v45 = U(r0); }
	// 98: v_fma_mix_f32 v35, v0, v35, v31 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v35), f16tof32((v31 >> 16u))); v35 = U(r0); }
	// 99: v_fma_mix_f32 v31, 1.0, v32, -v31 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v32 >> 16u)), (-f16tof32((v31 >> 16u)))); v31 = U(r0); }
	// 100: v_mad_f32 v19, 0.5, v21, s59
	if (ex) { precise float r0 = F(0x3f000000u) * F(v21); precise float r1 = r0 + F(s59); v19 = U(r1); }
	// 102: v_sub_f32_e32 v46, v15, v20
	if (ex) { float r0 = esc_fsub(F(v15), F(v20)); v46 = U(r0); }
	// 103: v_mac_f32_e32 v63, v45, v1
	if (ex) { precise float r0 = F(v45) * F(v1); precise float r1 = r0 + F(v63); v63 = U(r1); }
	// 105: v_subrev_f32_e32 v38, s60, v12
	if (ex) { float r0 = esc_fsub(F(v12), F(s60)); v38 = U(r0); }
	// 106: v_subrev_f32_e32 v48, s62, v15
	if (ex) { float r0 = esc_fsub(F(v15), F(s62)); v48 = U(r0); }
	// 107: v_mad_f32 v32, v1, v31, v35
	if (ex) { precise float r0 = F(v1) * F(v31); precise float r1 = r0 + F(v35); v32 = U(r1); }
	// 108: v_mad_f32 v20, -v23, v46, 1.0 clamp
	if (ex) { precise float r0 = (-F(v23)) * F(v46); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 109: v_sub_f32_e32 v47, v12, v15
	if (ex) { float r0 = esc_fsub(F(v12), F(v15)); v47 = U(r0); }
	// 110: v_mul_f32_e32 v38, s61, v38
	if (ex) { float r0 = esc_fmul(F(s61), F(v38)); v38 = U(r0); }
	// 111: v_mul_f32_sdwa v12, s63, v48 mul:2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s63), F(v48)); float om = esc_fmul(r0, 2.0); v12 = U(om); }
	// 113: v_subrev_f32_e32 v48, s48, v9
	if (ex) { float r0 = esc_fsub(F(v9), F(s48)); v48 = U(r0); }
	// 114: v_fma_mix_f32 v45, 1.0, v37, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v37 >> 16u)), (-f16tof32((v22 >> 16u)))); v45 = U(r0); }
	// 115: v_mad_f32 v21, 2.0, v30, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v30); precise float r1 = r0 + F(0xbf800000u); v21 = U(r1); }
	// 116: v_rcp_f32_e32 v19, v19
	if (ex) { v19 = U((1.0 / flush(F(v19)))); }
	// 118: v_subrev_f32_e32 v6, s40, v6
	if (ex) { float r0 = esc_fsub(F(v6), F(s40)); v6 = U(r0); }
	// 119: v_rcp_f32_e32 v18, s58
	if (ex) { v18 = U((1.0 / flush(F(s58)))); }
	// 120: v_fma_mix_f32 v45, v0, v45, v22 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v45), f16tof32((v22 >> 16u))); v45 = U(r0); }
	// 121: s_load_dwordx2 vcc, s[52:53], 0xfc
	s106 = ubo(21);
	s107 = ubo(22);
	// 122: v_mul_f32_e32 v19, s41, v19
	if (ex) { float r0 = esc_fmul(F(s41), F(v19)); v19 = U(r0); }
	// 124: v_mad_f32 v40, vcc_hi, v30, vcc_lo
	if (ex) { precise float r0 = F(s107) * F(v30); precise float r1 = r0 + F(s106); v40 = U(r1); }
	if (ex) v30 = imov(4, 0, 2); // 125: v_interp_mov_f32_e32 v30, p0, attr4.x
	// 126: v_fma_mix_f32 v22, 1.0, v33, -v22 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v33 >> 16u)), (-f16tof32((v22 >> 16u)))); v22 = U(r0); }
	// 127: v_rcp_f32_e32 v16, s64
	if (ex) { v16 = U((1.0 / flush(F(s64)))); }
	// 128: v_mul_f32_e32 v19, v19, v6
	if (ex) { float r0 = esc_fmul(F(v19), F(v6)); v19 = U(r0); }
	// 129: v_mul_f32_e32 v49, v23, v46
	if (ex) { float r0 = esc_fmul(F(v23), F(v46)); v49 = U(r0); }
	// 130: v_fma_mix_f32 v36, 1.0, v44, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v30 >> 16u)))); v36 = U(r0); }
	// 131: v_fma_mix_f32 v52, 1.0, v44, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v30))); v52 = U(r0); }
	// 132: v_fma_mix_f32 v50, 1.0, v51, -v30 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v51 >> 16u)), (-f16tof32((v30 >> 16u)))); v50 = U(r0); }
	// 133: v_fma_mix_f32 v51, 1.0, v51, -v30 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v51), (-f16tof32(v30))); v51 = U(r0); }
	if (ex) v44 = imov(2, 2, 1); // 134: v_interp_mov_f32_e32 v44, p20, attr2.z
	// 135: v_fma_mix_f32 v36, v0, v36, v30 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v36), f16tof32((v30 >> 16u))); v36 = U(r0); }
	// 136: v_fma_mix_f32 v52, v0, v52, v30 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v52), f16tof32(v30)); v52 = U(r0); }
	// 137: v_fma_mix_f32 v30, v0, v53, v41 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v53), f16tof32((v41 >> 16u))); v30 = U(r0); }
	// 138: v_mad_f32 v23, v20, v47, v15
	if (ex) { precise float r0 = F(v20) * F(v47); precise float r1 = r0 + F(v15); v23 = U(r1); }
	// 139: v_fma_mix_f32 v55, 1.0, v44, -v41 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v44 >> 16u)), (-f16tof32((v41 >> 16u)))); v55 = U(r0); }
	// 140: v_mad_f32 v35, v1, v50, v36
	if (ex) { precise float r0 = F(v1) * F(v50); precise float r1 = r0 + F(v36); v35 = U(r1); }
	// 141: v_mad_f32 v36, v1, v51, v52
	if (ex) { precise float r0 = F(v1) * F(v51); precise float r1 = r0 + F(v52); v36 = U(r1); }
	// 142: v_mul_f32_e32 v15, v43, v48
	if (ex) { float r0 = esc_fmul(F(v43), F(v48)); v15 = U(r0); }
	// 143: v_sub_f32_e32 v43, v23, v34
	if (ex) { float r0 = esc_fsub(F(v23), F(v34)); v43 = U(r0); }
	// 144: v_mad_f32 v34, v1, v54, v39
	if (ex) { precise float r0 = F(v1) * F(v54); precise float r1 = r0 + F(v39); v34 = U(r1); }
	// 145: v_mac_f32_e32 v30, v55, v1
	if (ex) { precise float r0 = F(v55) * F(v1); precise float r1 = r0 + F(v30); v30 = U(r1); }
	// 146: v_mul_f32_e32 v31, v32, v36
	if (ex) { float r0 = esc_fmul(F(v32), F(v36)); v31 = U(r0); }
	// 147: v_sub_f32_e32 v21, v23, v21
	if (ex) { float r0 = esc_fsub(F(v23), F(v21)); v21 = U(r0); }
	// 148: v_sub_f32_e32 v23, v9, v23
	if (ex) { float r0 = esc_fsub(F(v9), F(v23)); v23 = U(r0); }
	// 149: v_mul_f32_e32 v46, v63, v34
	if (ex) { float r0 = esc_fmul(F(v63), F(v34)); v46 = U(r0); }
	// 150: v_mad_f32 v9, -v17, v43, 1.0 clamp
	if (ex) { precise float r0 = (-F(v17)) * F(v43); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v9 = U(cl); }
	// 151: v_mac_f32_e64 v31, -v30, v34
	if (ex) { precise float r0 = (-F(v30)) * F(v34); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 152: v_mul_f32_e32 v43, v17, v43
	if (ex) { float r0 = esc_fmul(F(v17), F(v43)); v43 = U(r0); }
	m4 = ex && (F(s66) <= F(v49)); // 153: v_cmp_le_f32_sdwa s[4:5], s66, v49 src0_sel:DWORD src1_sel:DWORD
	// 154: v_mac_f32_e64 v46, -v32, v35
	if (ex) { precise float r0 = (-F(v32)) * F(v35); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 155: v_mac_f32_e32 v21, v23, v9
	if (ex) { precise float r0 = F(v23) * F(v9); precise float r1 = r0 + F(v21); v21 = U(r1); }
	if (ex) v56 = imov(3, 0, 2); // 156: v_interp_mov_f32_e32 v56, p0, attr3.x
	m2 = ex && (F(s66) <= F(v43)); // 157: v_cmp_le_f32_sdwa s[2:3], s66, v43 src0_sel:DWORD src1_sel:DWORD
	// 158: v_cndmask_b32_e64 v17, v20, 0, s[4:5]
	if (ex) { v17 = (m4 ? 0x00000000u : v20); }
	// 159: v_mul_f32_e32 v37, v30, v35
	if (ex) { float r0 = esc_fmul(F(v30), F(v35)); v37 = U(r0); }
	// 160: v_mad_f32 v6, -v18, v21, 1.0 clamp
	if (ex) { precise float r0 = (-F(v18)) * F(v21); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v6 = U(cl); }
	// 161: v_mul_f32_e32 v21, v18, v21
	if (ex) { float r0 = esc_fmul(F(v18), F(v21)); v21 = U(r0); }
	// 162: v_cvt_f32_i32_e32 v53, v56
	if (ex) { v53 = U(float(int(v56))); }
	m6 = ex && (F(s66) <= F(v17)); // 163: v_cmp_le_f32_sdwa s[6:7], s66, v17 src0_sel:DWORD src1_sel:DWORD
	// 164: v_mad_f32 v33, v36, -v63, v37
	if (ex) { precise float r0 = F(v36) * (-F(v63)); precise float r1 = r0 + F(v37); v33 = U(r1); }
	// 165: v_mul_f32_e32 v49, 2.0, v15
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v15)); v49 = U(r0); }
	// 166: v_mul_f32_e32 v47, 2.0, v19
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v19)); v47 = U(r0); }
	// 167: v_mul_f32_e32 v37, v53, v46
	if (ex) { float r0 = esc_fmul(F(v53), F(v46)); v37 = U(r0); }
	// 168: v_mad_f32 v46, 2.0, v38, -v12
	if (ex) { precise float r0 = F(0x40000000u) * F(v38); precise float r1 = r0 + (-F(v12)); v46 = U(r1); }
	// 169: v_mul_f32_e32 v39, v53, v33
	if (ex) { float r0 = esc_fmul(F(v53), F(v33)); v39 = U(r0); }
	// 170: v_mul_f32_e32 v50, 2.0, v38
	if (ex) { float r0 = esc_fmul(F(0x40000000u), F(v38)); v50 = U(r0); }
	// 171: v_mul_f32_e32 v38, v53, v31
	if (ex) { float r0 = esc_fmul(F(v53), F(v31)); v38 = U(r0); }
	// 172: v_mad_f32 v33, v1, v22, v45
	if (ex) { precise float r0 = F(v1) * F(v22); precise float r1 = r0 + F(v45); v33 = U(r1); }
	// 173: v_mad_f32 v31, v20, v46, v12
	if (ex) { precise float r0 = F(v20) * F(v46); precise float r1 = r0 + F(v12); v31 = U(r1); }
	// 174: v_cndmask_b32_e64 v22, v9, 0, s[2:3]
	if (ex) { v22 = (m2 ? 0x00000000u : v9); }
	// 175: v_mov_b32_e32 v62, 1.0
	if (ex) { v62 = 0x3f800000u; }
	// 176: v_mov_b32_e32 v53, 0x3f4ccccd
	if (ex) { v53 = 0x3f4ccccdu; }
	// 177: v_mov_b32_e32 v51, 0
	if (ex) { v51 = 0x00000000u; }
	// 178: v_mad_f32 v45, 2.0, v15, -v31
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + (-F(v31)); v45 = U(r1); }
	m106 = ex && (F(s66) <= F(v22)); // 179: v_cmp_le_f32_e32 vcc, s66, v22
	// 180: v_mov_b32_e32 v61, 0
	if (ex) { v61 = 0x00000000u; }
	// 181: v_mov_b32_e32 v55, 0
	if (ex) { v55 = 0x00000000u; }
	// 182: v_mov_b32_e32 v56, 1.0
	if (ex) { v56 = 0x3f800000u; }
	// 183: v_mac_f32_e32 v31, v45, v9
	if (ex) { precise float r0 = F(v45) * F(v9); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 184: v_cndmask_b32_e64 v9, v17, 1.0, s[6:7]
	if (ex) { v9 = (m6 ? 0x3f800000u : v17); }
	m6 = m106 || m6; // 185: s_or_b64 s[6:7], vcc, s[6:7]
	// 186: v_mov_b32_e32 v17, 0
	if (ex) { v17 = 0x00000000u; }
	// 187: v_mov_b32_e32 v18, 1.0
	if (ex) { v18 = 0x3f800000u; }
	// 188: v_mad_f32 v15, 2.0, v19, -v31
	if (ex) { precise float r0 = F(0x40000000u) * F(v19); precise float r1 = r0 + (-F(v31)); v15 = U(r1); }
	// 189: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 190: v_mov_b32_e32 v20, 0
	if (ex) { v20 = 0x00000000u; }
	m0 = ex && (F(s66) <= F(v21)); // 192: v_cmp_le_f32_sdwa s[0:1], s66, v21 src0_sel:DWORD src1_sel:DWORD
	// 193: v_mac_f32_e32 v31, v15, v6
	if (ex) { precise float r0 = F(v15) * F(v6); precise float r1 = r0 + F(v31); v31 = U(r1); }
	// 194: v_cndmask_b32_sdwa v21, v22, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v21 = (m106 ? 0x3f800000u : v22); }
	// 195: v_cndmask_b32_e64 v6, v6, 0, s[0:1]
	if (ex) { v6 = (m0 ? 0x00000000u : v6); }
	// 196: v_sub_f32_e32 v43, v40, v31
	if (ex) { float r0 = esc_fsub(F(v40), F(v31)); v43 = U(r0); }
	m106 = ex && (F(s66) <= F(v21)); // 197: v_cmp_le_f32_e32 vcc, s66, v21
	m8 = ex && (F(s66) <= F(v6)); // 198: v_cmp_le_f32_sdwa s[8:9], s66, v6 src0_sel:DWORD src1_sel:DWORD
	// 199: v_max_f32_e32 v23, 0, v43
	if (ex) { v23 = U(fmax_e(F(0x00000000u), F(v43))); }
	// 200: v_mad_f32 v16, v16, v43, 1.0 clamp
	if (ex) { precise float r0 = F(v16) * F(v43); precise float r1 = r0 + F(0x3f800000u); float cl = clamp(r1, 0.0, 1.0); v16 = U(cl); }
	// 201: v_cndmask_b32_sdwa v48, v21, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v48 = (m106 ? 0x3f800000u : v21); }
	m10 = m106 || m4; // 202: s_or_b64 s[10:11], vcc, s[4:5]
	// 203: v_cndmask_b32_e64 v6, v6, 1.0, s[8:9]
	if (ex) { v6 = (m8 ? 0x3f800000u : v6); }
	// 204: v_mul_f32_e32 v22, s65, v23
	if (ex) { float r0 = esc_fmul(F(s65), F(v23)); v22 = U(r0); }
	m4 = m8 || m6; // 205: s_or_b64 s[4:5], s[8:9], s[6:7]
	m106 = ex && (F(s66) <= F(v6)); // 206: v_cmp_le_f32_e32 vcc, s66, v6
	// 207: v_mul_f32_e32 v22, 0xbfb8aa3b, v22
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v22)); v22 = U(r0); }
	// 208: v_cndmask_b32_sdwa v6, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? 0x3f800000u : v6); }
	// 209: v_exp_f32_e32 v21, v22
	if (ex) { v21 = U(exp2(flush(F(v22)))); }
	m8 = m106 || m10; // 210: s_or_b64 s[8:9], vcc, s[10:11]
	// 211: v_sub_f32_e32 v45, v16, v21
	if (ex) { float r0 = esc_fsub(F(v16), F(v21)); v45 = U(r0); }
	m106 = ex && !(F(v45) <= F(s67)); // 212: v_cmp_nle_f32_sdwa vcc, v45, s67 src0_sel:DWORD src1_sel:DWORD
	// 213: v_fma_f32 v16, 0.5, v45, 0.5
	if (ex) { float r0 = fma(F(0x3f000000u), F(v45), F(0x3f000000u)); v16 = U(r0); }
	// 214: v_cndmask_b32_e32 v16, 0, v16, vcc
	if (ex) { v16 = (m106 ? v16 : 0x00000000u); }
	m106 = ex && (F(0x3f733333u) <= F(v6)); // 215: v_cmp_le_f32_e32 vcc, 0x3f733333, v6
	m6 = ex && (F(s66) <= F(v16)); // 216: v_cmp_le_f32_sdwa s[6:7], s66, v16 src0_sel:DWORD src1_sel:DWORD
	// 217: v_cndmask_b32_sdwa v46, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v46 = (m106 ? 0x3f800000u : v6); }
	m106 = m106 || m2; // 218: s_or_b64 vcc, vcc, s[2:3]
	// 219: v_cndmask_b32_e64 v6, v16, 1.0, s[6:7]
	if (ex) { v6 = (m6 ? 0x3f800000u : v16); }
	m2 = ex && (F(s66) <= F(v6)); // 220: v_cmp_le_f32_sdwa s[2:3], s66, v6 src0_sel:DWORD src1_sel:DWORD
	// 221: v_cndmask_b32_e64 v6, v6, 1.0, s[2:3]
	if (ex) { v6 = (m2 ? 0x3f800000u : v6); }
	m2 = m2 || m8; // 222: s_or_b64 s[2:3], s[2:3], s[8:9]
	// 223: v_cndmask_b32_e64 v59, 1, 0, s[2:3]
	if (ex) { v59 = (m2 ? 0x00000000u : 0x00000001u); }
	m2 = ex && (F(s66) <= F(v6)); // 224: v_cmp_le_f32_sdwa s[2:3], s66, v6 src0_sel:DWORD src1_sel:DWORD
	// 225: v_cndmask_b32_e64 v6, v6, 1.0, s[2:3]
	if (ex) { v6 = (m2 ? 0x3f800000u : v6); }
	m106 = m2 || m106; // 226: s_or_b64 vcc, s[2:3], vcc
	// 227: v_cndmask_b32_sdwa v54, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v54 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = ex && (F(s66) <= F(v6)); // 228: v_cmp_le_f32_e32 vcc, s66, v6
	// 229: v_cndmask_b32_sdwa v43, v6, 1.0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v43 = (m106 ? 0x3f800000u : v6); }
	m106 = m106 || m0; // 230: s_or_b64 vcc, vcc, s[0:1]
	// 231: v_cndmask_b32_sdwa v6, 1, 0, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? 0x00000000u : 0x00000001u); }
	m106 = !(m6 || m4); // 232: s_nor_b64 vcc, s[6:7], s[4:5]
	m106 = ex; ex = ex && m106; // 233: s_and_saveexec_b64 vcc, vcc
	// 237: image_sample v[18:20], v[28:29], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx4, vec2(F(v28), F(v29))); if (ex) { v18 = U(r[0]); v19 = U(r[1]); v20 = U(r[2]); } }
	// 240: image_sample v[15:17], v[28:29], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx5, vec2(F(v28), F(v29))); if (ex) { v15 = U(r[0]); v16 = U(r[1]); v17 = U(r[2]); } }
	// 241: v_mov_b32_e32 v62, v14
	if (ex) { v62 = v14; }
	// 242: v_mov_b32_e32 v53, v13
	if (ex) { v53 = v13; }
	// 243: v_mov_b32_e32 v51, v12
	if (ex) { v51 = v12; }
	// 245: v_mad_f32 v61, 2.0, v15, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v15); precise float r1 = r0 + F(0xbf800000u); v61 = U(r1); }
	// 246: v_mad_f32 v55, 2.0, v16, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v16); precise float r1 = r0 + F(0xbf800000u); v55 = U(r1); }
	// 247: v_mul_f32_e32 v12, v61, v61
	if (ex) { float r0 = esc_fmul(F(v61), F(v61)); v12 = U(r0); }
	// 248: v_mac_f32_e32 v12, v55, v55
	if (ex) { precise float r0 = F(v55) * F(v55); precise float r1 = r0 + F(v12); v12 = U(r1); }
	// 249: v_sub_f32_e32 v12, 1.0, v12
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v12)); v12 = U(r0); }
	// 250: v_max_f32_e32 v12, 0, v12
	if (ex) { v12 = U(fmax_e(F(0x00000000u), F(v12))); }
	// 251: v_sqrt_f32_e32 v56, v12
	if (ex) { v56 = U(sqrt(flush(F(v12)))); }
	ex = m106; // 252: s_mov_b64 exec, vcc
	// 253: v_mov_b32_e32 v16, 0
	if (ex) { v16 = 0x00000000u; }
	// 254: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	// 255: v_mov_b32_e32 v58, 1.0
	if (ex) { v58 = 0x3f800000u; }
	// 256: v_mov_b32_e32 v57, 0x3f4ccccd
	if (ex) { v57 = 0x3f4ccccdu; }
	// 257: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 258: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 259: v_mov_b32_e32 v60, 1.0
	if (ex) { v60 = 0x3f800000u; }
	// 260: v_mov_b32_e32 v21, 1.0
	if (ex) { v21 = 0x3f800000u; }
	// 261: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 262: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	ex = ex && (0x00000000u != v59); // 263: v_cmpx_ne_u32_e32 0, v59
	// 267: image_sample v[21:23], v[28:29], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx6, vec2(F(v28), F(v29))); if (ex) { v21 = U(r[0]); v22 = U(r[1]); v23 = U(r[2]); } }
	// 270: image_sample v[12:14], v[28:29], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx7, vec2(F(v28), F(v29))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 271: v_mov_b32_e32 v16, v50
	if (ex) { v16 = v50; }
	// 272: v_mov_b32_e32 v58, v11
	if (ex) { v58 = v11; }
	// 273: v_mov_b32_e32 v57, v10
	if (ex) { v57 = v10; }
	// 275: v_mad_f32 v12, 2.0, v12, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v12); precise float r1 = r0 + F(0xbf800000u); v12 = U(r1); }
	// 276: v_mad_f32 v13, 2.0, v13, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v13); precise float r1 = r0 + F(0xbf800000u); v13 = U(r1); }
	// 277: v_mul_f32_e32 v10, v12, v12
	if (ex) { float r0 = esc_fmul(F(v12), F(v12)); v10 = U(r0); }
	// 278: v_mac_f32_e32 v10, v13, v13
	if (ex) { precise float r0 = F(v13) * F(v13); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 279: v_sub_f32_e32 v10, 1.0, v10
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v10)); v10 = U(r0); }
	// 280: v_max_f32_e32 v10, 0, v10
	if (ex) { v10 = U(fmax_e(F(0x00000000u), F(v10))); }
	// 281: v_sqrt_f32_e32 v60, v10
	if (ex) { v60 = U(sqrt(flush(F(v10)))); }
	ex = m106; // 282: s_mov_b64 exec, vcc
	// 283: v_sub_f32_e32 v10, v12, v61
	if (ex) { float r0 = esc_fsub(F(v12), F(v61)); v10 = U(r0); }
	// 284: v_sub_f32_e32 v12, v13, v55
	if (ex) { float r0 = esc_fsub(F(v13), F(v55)); v12 = U(r0); }
	// 285: v_sub_f32_e32 v13, v60, v56
	if (ex) { float r0 = esc_fsub(F(v60), F(v56)); v13 = U(r0); }
	// 286: v_sub_f32_e32 v21, v21, v18
	if (ex) { float r0 = esc_fsub(F(v21), F(v18)); v21 = U(r0); }
	// 287: v_sub_f32_e32 v11, v22, v19
	if (ex) { float r0 = esc_fsub(F(v22), F(v19)); v11 = U(r0); }
	// 288: v_mac_f32_e32 v61, v10, v9
	if (ex) { precise float r0 = F(v10) * F(v9); precise float r1 = r0 + F(v61); v61 = U(r1); }
	// 289: v_mac_f32_e32 v55, v12, v9
	if (ex) { precise float r0 = F(v12) * F(v9); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 290: v_mac_f32_e32 v56, v13, v9
	if (ex) { precise float r0 = F(v13) * F(v9); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 291: v_sub_f32_e32 v23, v23, v20
	if (ex) { float r0 = esc_fsub(F(v23), F(v20)); v23 = U(r0); }
	// 292: v_sub_f32_e32 v28, v14, v17
	if (ex) { float r0 = esc_fsub(F(v14), F(v17)); v28 = U(r0); }
	// 293: v_mul_f32_e32 v10, v61, v61
	if (ex) { float r0 = esc_fmul(F(v61), F(v61)); v10 = U(r0); }
	// 294: v_sub_f32_e32 v14, v58, v62
	if (ex) { float r0 = esc_fsub(F(v58), F(v62)); v14 = U(r0); }
	// 295: v_sub_f32_e32 v29, v57, v53
	if (ex) { float r0 = esc_fsub(F(v57), F(v53)); v29 = U(r0); }
	// 296: v_sub_f32_e32 v22, v16, v51
	if (ex) { float r0 = esc_fsub(F(v16), F(v51)); v22 = U(r0); }
	// 297: v_mad_f32 v15, v9, v21, v18
	if (ex) { precise float r0 = F(v9) * F(v21); precise float r1 = r0 + F(v18); v15 = U(r1); }
	// 298: v_mac_f32_e32 v10, v55, v55
	if (ex) { precise float r0 = F(v55) * F(v55); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 299: v_mad_f32 v18, v9, v23, v20
	if (ex) { precise float r0 = F(v9) * F(v23); precise float r1 = r0 + F(v20); v18 = U(r1); }
	// 300: v_mad_f32 v57, v9, v28, v17
	if (ex) { precise float r0 = F(v9) * F(v28); precise float r1 = r0 + F(v17); v57 = U(r1); }
	// 301: v_mad_f32 v17, v9, v22, v51
	if (ex) { precise float r0 = F(v9) * F(v22); precise float r1 = r0 + F(v51); v17 = U(r1); }
	// 302: v_mov_b32_e32 v22, 0
	if (ex) { v22 = 0x00000000u; }
	// 303: v_mac_f32_e32 v10, v56, v56
	if (ex) { precise float r0 = F(v56) * F(v56); precise float r1 = r0 + F(v10); v10 = U(r1); }
	// 304: v_mov_b32_e32 v28, 1.0
	if (ex) { v28 = 0x3f800000u; }
	// 305: v_mov_b32_e32 v23, 0x3f4ccccd
	if (ex) { v23 = 0x3f4ccccdu; }
	// 306: v_mov_b32_e32 v52, 0
	if (ex) { v52 = 0x00000000u; }
	// 307: v_mov_b32_e32 v12, 1.0
	if (ex) { v12 = 0x3f800000u; }
	// 308: v_mov_b32_e32 v13, 0
	if (ex) { v13 = 0x00000000u; }
	// 309: v_mac_f32_e32 v19, v11, v9
	if (ex) { precise float r0 = F(v11) * F(v9); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 310: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	// 311: v_mac_f32_e32 v53, v29, v9
	if (ex) { precise float r0 = F(v29) * F(v9); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 312: v_mac_f32_e32 v62, v14, v9
	if (ex) { precise float r0 = F(v14) * F(v9); precise float r1 = r0 + F(v62); v62 = U(r1); }
	// 313: v_rsq_f32_e32 v14, v10
	if (ex) { v14 = U(inversesqrt(flush(F(v10)))); }
	// 314: v_mov_b32_e32 v9, 0
	if (ex) { v9 = 0x00000000u; }
	// 315: v_mov_b32_e32 v10, 1.0
	if (ex) { v10 = 0x3f800000u; }
	// 316: v_mul_f32_e32 v29, v14, v61
	if (ex) { float r0 = esc_fmul(F(v14), F(v61)); v29 = U(r0); }
	// 317: v_mul_f32_e32 v55, v14, v55
	if (ex) { float r0 = esc_fmul(F(v14), F(v55)); v55 = U(r0); }
	// 318: v_mul_f32_e32 v56, v14, v56
	if (ex) { float r0 = esc_fmul(F(v14), F(v56)); v56 = U(r0); }
	// 319: v_mov_b32_e32 v14, 0
	if (ex) { v14 = 0x00000000u; }
	ex = ex && (0x00000000u != v54); // 320: v_cmpx_ne_u32_e32 0, v54
	// 324: image_sample v[12:14], v[26:27], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx8, vec2(F(v26), F(v27))); if (ex) { v12 = U(r[0]); v13 = U(r[1]); v14 = U(r[2]); } }
	// 327: image_sample v[9:11], v[26:27], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx9, vec2(F(v26), F(v27))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 328: v_mov_b32_e32 v22, v49
	if (ex) { v22 = v49; }
	// 329: v_mov_b32_e32 v28, v8
	if (ex) { v28 = v8; }
	// 330: v_mov_b32_e32 v23, v7
	if (ex) { v23 = v7; }
	// 332: v_mad_f32 v9, 2.0, v9, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v9); precise float r1 = r0 + F(0xbf800000u); v9 = U(r1); }
	// 333: v_mad_f32 v52, 2.0, v10, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v10); precise float r1 = r0 + F(0xbf800000u); v52 = U(r1); }
	// 334: v_mul_f32_e32 v7, v9, v9
	if (ex) { float r0 = esc_fmul(F(v9), F(v9)); v7 = U(r0); }
	// 335: v_mac_f32_e32 v7, v52, v52
	if (ex) { precise float r0 = F(v52) * F(v52); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 336: v_sub_f32_e32 v7, 1.0, v7
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v7)); v7 = U(r0); }
	// 337: v_max_f32_e32 v7, 0, v7
	if (ex) { v7 = U(fmax_e(F(0x00000000u), F(v7))); }
	// 338: v_sqrt_f32_e32 v10, v7
	if (ex) { v10 = U(sqrt(flush(F(v7)))); }
	ex = m106; // 339: s_mov_b64 exec, vcc
	// 340: v_sub_f32_e32 v7, v9, v29
	if (ex) { float r0 = esc_fsub(F(v9), F(v29)); v7 = U(r0); }
	// 341: v_sub_f32_e32 v9, v52, v55
	if (ex) { float r0 = esc_fsub(F(v52), F(v55)); v9 = U(r0); }
	// 342: v_sub_f32_e32 v10, v10, v56
	if (ex) { float r0 = esc_fsub(F(v10), F(v56)); v10 = U(r0); }
	// 343: v_sub_f32_e32 v12, v12, v15
	if (ex) { float r0 = esc_fsub(F(v12), F(v15)); v12 = U(r0); }
	// 344: v_sub_f32_e32 v8, v13, v19
	if (ex) { float r0 = esc_fsub(F(v13), F(v19)); v8 = U(r0); }
	// 345: v_mac_f32_e32 v29, v7, v48
	if (ex) { precise float r0 = F(v7) * F(v48); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 346: v_mac_f32_e32 v55, v9, v48
	if (ex) { precise float r0 = F(v9) * F(v48); precise float r1 = r0 + F(v55); v55 = U(r1); }
	// 347: v_mac_f32_e32 v56, v10, v48
	if (ex) { precise float r0 = F(v10) * F(v48); precise float r1 = r0 + F(v56); v56 = U(r1); }
	// 348: v_sub_f32_e32 v14, v14, v18
	if (ex) { float r0 = esc_fsub(F(v14), F(v18)); v14 = U(r0); }
	// 349: v_sub_f32_e32 v26, v11, v57
	if (ex) { float r0 = esc_fsub(F(v11), F(v57)); v26 = U(r0); }
	// 350: v_mul_f32_e32 v7, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v7 = U(r0); }
	// 351: v_sub_f32_e32 v11, v28, v62
	if (ex) { float r0 = esc_fsub(F(v28), F(v62)); v11 = U(r0); }
	// 352: v_sub_f32_e32 v23, v23, v53
	if (ex) { float r0 = esc_fsub(F(v23), F(v53)); v23 = U(r0); }
	// 353: v_sub_f32_e32 v22, v22, v17
	if (ex) { float r0 = esc_fsub(F(v22), F(v17)); v22 = U(r0); }
	// 354: v_mad_f32 v50, v48, v12, v15
	if (ex) { precise float r0 = F(v48) * F(v12); precise float r1 = r0 + F(v15); v50 = U(r1); }
	// 355: v_mac_f32_e32 v7, v55, v55
	if (ex) { precise float r0 = F(v55) * F(v55); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 356: v_mad_f32 v51, v48, v8, v19
	if (ex) { precise float r0 = F(v48) * F(v8); precise float r1 = r0 + F(v19); v51 = U(r1); }
	// 357: v_mad_f32 v52, v48, v14, v18
	if (ex) { precise float r0 = F(v48) * F(v14); precise float r1 = r0 + F(v18); v52 = U(r1); }
	// 358: v_mad_f32 v54, v48, v11, v62
	if (ex) { precise float r0 = F(v48) * F(v11); precise float r1 = r0 + F(v62); v54 = U(r1); }
	// 359: v_mov_b32_e32 v19, 0
	if (ex) { v19 = 0x00000000u; }
	// 360: v_mac_f32_e32 v7, v56, v56
	if (ex) { precise float r0 = F(v56) * F(v56); precise float r1 = r0 + F(v7); v7 = U(r1); }
	// 361: v_mov_b32_e32 v8, 0
	if (ex) { v8 = 0x00000000u; }
	// 362: v_mov_b32_e32 v20, 1.0
	if (ex) { v20 = 0x3f800000u; }
	// 363: v_mov_b32_e32 v21, 0x3f4ccccd
	if (ex) { v21 = 0x3f4ccccdu; }
	// 364: v_mov_b32_e32 v27, 0
	if (ex) { v27 = 0x00000000u; }
	// 365: v_rsq_f32_e32 v11, v7
	if (ex) { v11 = U(inversesqrt(flush(F(v7)))); }
	// 366: v_mov_b32_e32 v28, 0
	if (ex) { v28 = 0x00000000u; }
	// 367: v_mov_b32_e32 v7, 1.0
	if (ex) { v7 = 0x3f800000u; }
	// 368: v_mov_b32_e32 v9, 1.0
	if (ex) { v9 = 0x3f800000u; }
	// 369: v_mov_b32_e32 v10, 0
	if (ex) { v10 = 0x00000000u; }
	// 370: v_mul_f32_e32 v29, v11, v29
	if (ex) { float r0 = esc_fmul(F(v11), F(v29)); v29 = U(r0); }
	// 371: v_mul_f32_e32 v49, v11, v55
	if (ex) { float r0 = esc_fmul(F(v11), F(v55)); v49 = U(r0); }
	// 372: v_mac_f32_e32 v57, v26, v48
	if (ex) { precise float r0 = F(v26) * F(v48); precise float r1 = r0 + F(v57); v57 = U(r1); }
	// 373: v_mac_f32_e32 v53, v23, v48
	if (ex) { precise float r0 = F(v23) * F(v48); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 374: v_mac_f32_e32 v17, v22, v48
	if (ex) { precise float r0 = F(v22) * F(v48); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 375: v_mul_f32_e32 v22, v11, v56
	if (ex) { float r0 = esc_fmul(F(v11), F(v56)); v22 = U(r0); }
	// 376: v_mov_b32_e32 v11, 0
	if (ex) { v11 = 0x00000000u; }
	ex = ex && (0x00000000u != v6); // 377: v_cmpx_ne_u32_e32 0, v6
	// 381: image_sample v[9:11], v[24:25], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx10, vec2(F(v24), F(v25))); if (ex) { v9 = U(r[0]); v10 = U(r[1]); v11 = U(r[2]); } }
	// 384: image_sample v[6:8], v[24:25], s[0:7], s[36:39] dmask:0x7 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx11, vec2(F(v24), F(v25))); if (ex) { v6 = U(r[0]); v7 = U(r[1]); v8 = U(r[2]); } }
	// 385: v_mov_b32_e32 v19, v47
	if (ex) { v19 = v47; }
	// 386: v_mov_b32_e32 v20, v5
	if (ex) { v20 = v5; }
	// 387: v_mov_b32_e32 v21, v4
	if (ex) { v21 = v4; }
	// 389: v_mad_f32 v27, 2.0, v6, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v6); precise float r1 = r0 + F(0xbf800000u); v27 = U(r1); }
	// 390: v_mad_f32 v28, 2.0, v7, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v7); precise float r1 = r0 + F(0xbf800000u); v28 = U(r1); }
	// 391: v_mul_f32_e32 v4, v27, v27
	if (ex) { float r0 = esc_fmul(F(v27), F(v27)); v4 = U(r0); }
	// 392: v_mac_f32_e32 v4, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 393: v_sub_f32_e32 v4, 1.0, v4
	if (ex) { float r0 = esc_fsub(F(0x3f800000u), F(v4)); v4 = U(r0); }
	// 394: v_max_f32_e32 v4, 0, v4
	if (ex) { v4 = U(fmax_e(F(0x00000000u), F(v4))); }
	// 395: v_sqrt_f32_e32 v7, v4
	if (ex) { v7 = U(sqrt(flush(F(v4)))); }
	ex = m106; // 396: s_mov_b64 exec, vcc
	m26 = m106; // 397: s_mov_b64 s[26:27], vcc
	// 398: v_sub_f32_e32 v4, v27, v29
	if (ex) { float r0 = esc_fsub(F(v27), F(v29)); v4 = U(r0); }
	// 399: v_sub_f32_e32 v5, v28, v49
	if (ex) { float r0 = esc_fsub(F(v28), F(v49)); v5 = U(r0); }
	// 400: v_sub_f32_e32 v24, v7, v22
	if (ex) { float r0 = esc_fsub(F(v7), F(v22)); v24 = U(r0); }
	// 401: v_sub_f32_e32 v7, v9, v50
	if (ex) { float r0 = esc_fsub(F(v9), F(v50)); v7 = U(r0); }
	// 402: v_sub_f32_e32 v6, v10, v51
	if (ex) { float r0 = esc_fsub(F(v10), F(v51)); v6 = U(r0); }
	// 403: v_mac_f32_e32 v29, v4, v46
	if (ex) { precise float r0 = F(v4) * F(v46); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 404: v_mac_f32_e32 v49, v5, v46
	if (ex) { precise float r0 = F(v5) * F(v46); precise float r1 = r0 + F(v49); v49 = U(r1); }
	// 405: v_mac_f32_e32 v22, v24, v46
	if (ex) { precise float r0 = F(v24) * F(v46); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 406: v_sub_f32_e32 v9, v11, v52
	if (ex) { float r0 = esc_fsub(F(v11), F(v52)); v9 = U(r0); }
	// 407: v_sub_f32_e32 v11, v8, v57
	if (ex) { float r0 = esc_fsub(F(v8), F(v57)); v11 = U(r0); }
	// 408: v_mul_f32_e32 v4, v29, v29
	if (ex) { float r0 = esc_fmul(F(v29), F(v29)); v4 = U(r0); }
	// 409: v_sub_f32_e32 v21, v21, v53
	if (ex) { float r0 = esc_fsub(F(v21), F(v53)); v21 = U(r0); }
	// 410: v_sub_f32_e32 v20, v20, v54
	if (ex) { float r0 = esc_fsub(F(v20), F(v54)); v20 = U(r0); }
	// 411: v_sub_f32_e32 v19, v19, v17
	if (ex) { float r0 = esc_fsub(F(v19), F(v17)); v19 = U(r0); }
	// 412: v_mad_f32 v48, v46, v11, v57
	if (ex) { precise float r0 = F(v46) * F(v11); precise float r1 = r0 + F(v57); v48 = U(r1); }
	// 413: v_mac_f32_e32 v4, v49, v49
	if (ex) { precise float r0 = F(v49) * F(v49); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 414: v_mov_b32_e32 v12, 0
	if (ex) { v12 = 0x00000000u; }
	// 415: v_mov_b32_e32 v13, 0x3f4ccccd
	if (ex) { v13 = 0x3f4ccccdu; }
	// 416: v_mov_b32_e32 v25, 0
	if (ex) { v25 = 0x00000000u; }
	// 417: v_mov_b32_e32 v23, 0
	if (ex) { v23 = 0x00000000u; }
	// 418: v_mac_f32_e32 v4, v22, v22
	if (ex) { precise float r0 = F(v22) * F(v22); precise float r1 = r0 + F(v4); v4 = U(r1); }
	// 419: v_mov_b32_e32 v24, 1.0
	if (ex) { v24 = 0x3f800000u; }
	// 420: v_mov_b32_e32 v15, 0
	if (ex) { v15 = 0x00000000u; }
	// 421: v_mov_b32_e32 v47, 0
	if (ex) { v47 = 0x00000000u; }
	// 422: v_mac_f32_e32 v50, v7, v46
	if (ex) { precise float r0 = F(v7) * F(v46); precise float r1 = r0 + F(v50); v50 = U(r1); }
	// 423: v_rsq_f32_e32 v14, v4
	if (ex) { v14 = U(inversesqrt(flush(F(v4)))); }
	// 424: v_mac_f32_e32 v51, v6, v46
	if (ex) { precise float r0 = F(v6) * F(v46); precise float r1 = r0 + F(v51); v51 = U(r1); }
	// 425: v_mac_f32_e32 v52, v9, v46
	if (ex) { precise float r0 = F(v9) * F(v46); precise float r1 = r0 + F(v52); v52 = U(r1); }
	// 426: v_mac_f32_e32 v53, v21, v46
	if (ex) { precise float r0 = F(v21) * F(v46); precise float r1 = r0 + F(v53); v53 = U(r1); }
	// 427: v_mov_b32_e32 v21, 0
	if (ex) { v21 = 0x00000000u; }
	// 428: v_mul_f32_e32 v28, v14, v49
	if (ex) { float r0 = esc_fmul(F(v14), F(v49)); v28 = U(r0); }
	// 429: v_mac_f32_e32 v54, v20, v46
	if (ex) { precise float r0 = F(v20) * F(v46); precise float r1 = r0 + F(v54); v54 = U(r1); }
	// 430: v_mac_f32_e32 v17, v19, v46
	if (ex) { precise float r0 = F(v19) * F(v46); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 431: v_mul_f32_e32 v19, v14, v29
	if (ex) { float r0 = esc_fmul(F(v14), F(v29)); v19 = U(r0); }
	// 432: v_mul_f32_e32 v29, v14, v22
	if (ex) { float r0 = esc_fmul(F(v14), F(v22)); v29 = U(r0); }
	// 433: v_mov_b32_e32 v46, 1.0
	if (ex) { v46 = 0x3f800000u; }
	ex = ex && (F(0xbf666666u) < F(v45)); // 434: v_cmpx_lt_f32_e32 0xbf666666, v45
	// 436: v_fma_mix_f32 v14, 1.0, v42, -v41 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v42), (-f16tof32(v41))); v14 = U(r0); }
	if (ex) v4 = imov(2, 1, 2); // 437: v_interp_mov_f32_e32 v4, p0, attr2.y
	if (ex) v5 = imov(2, 1, 0); // 438: v_interp_mov_f32_e32 v5, p10, attr2.y
	// 439: v_fma_mix_f32 v13, 1.0, v44, -v41 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v44), (-f16tof32(v41))); v13 = U(r0); }
	if (ex) v12 = imov(2, 1, 1); // 440: v_interp_mov_f32_e32 v12, p20, attr2.y
	// 441: v_fma_mix_f32 v6, v0, v14, v41 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32(v41)); v6 = U(r0); }
	// 443: s_load_dword vcc_lo, s[68:69], 0x2d8
	s106 = ubo(23);
	// 444: v_fma_mix_f32 v14, 1.0, v5, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v5 >> 16u)), (-f16tof32((v4 >> 16u)))); v14 = U(r0); }
	// 445: v_fma_mix_f32 v15, 1.0, v5, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v5), (-f16tof32(v4))); v15 = U(r0); }
	// 446: v_fma_mix_f32 v5, 1.0, v12, -v4 op_sel:[0,1,1] op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32((v12 >> 16u)), (-f16tof32((v4 >> 16u)))); v5 = U(r0); }
	// 447: v_mac_f32_e32 v6, v13, v1
	if (ex) { precise float r0 = F(v13) * F(v1); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 448: v_fma_mix_f32 v12, 1.0, v12, -v4 op_sel_hi:[0,1,1]
	if (ex) { float r0 = fma(F(0x3f800000u), f16tof32(v12), (-f16tof32(v4))); v12 = U(r0); }
	// 449: v_fma_mix_f32 v16, v0, v14, v4 op_sel:[0,0,1] op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v14), f16tof32((v4 >> 16u))); v16 = U(r0); }
	// 450: v_fma_mix_f32 v14, v0, v15, v4 op_sel_hi:[0,0,1]
	if (ex) { float r0 = fma(F(v0), F(v15), f16tof32(v4)); v14 = U(r0); }
	// 451: s_load_dwordx4 s[8:11], s[68:69], 0x660
	s8 = ubo(24);
	s9 = ubo(25);
	s10 = ubo(26);
	s11 = ubo(27);
	// 453: v_add_f32_e32 v4, vcc_lo, v6
	if (ex) { float r0 = esc_fadd(F(s106), F(v6)); v4 = U(r0); }
	// 454: s_load_dwordx2 vcc, s[68:69], 0x2d0
	s106 = ubo(28);
	s107 = ubo(29);
	// 455: v_mac_f32_e32 v16, v5, v1
	if (ex) { precise float r0 = F(v5) * F(v1); precise float r1 = r0 + F(v16); v16 = U(r1); }
	// 456: s_load_dwordx4 s[12:15], s[68:69], 0x640
	s12 = ubo(30);
	s13 = ubo(31);
	s14 = ubo(32);
	s15 = ubo(33);
	// 457: v_mac_f32_e32 v14, v12, v1
	if (ex) { precise float r0 = F(v12) * F(v1); precise float r1 = r0 + F(v14); v14 = U(r1); }
	// 458: v_mad_f32 v5, s10, v4, s11
	if (ex) { precise float r0 = F(s10) * F(v4); precise float r1 = r0 + F(s11); v5 = U(r1); }
	// 460: v_mad_f32 v6, s14, v4, s15
	if (ex) { precise float r0 = F(s14) * F(v4); precise float r1 = r0 + F(s15); v6 = U(r1); }
	// 461: v_add_f32_e32 v15, vcc_hi, v16
	if (ex) { float r0 = esc_fadd(F(s107), F(v16)); v15 = U(r0); }
	// 463: v_add_f32_e32 v4, vcc_lo, v14
	if (ex) { float r0 = esc_fadd(F(s106), F(v14)); v4 = U(r0); }
	// 465: s_load_dwordx2 vcc, s[52:53], 0xf4
	s106 = ubo(34);
	s107 = ubo(35);
	// 466: v_mac_f32_e32 v5, s9, v15
	if (ex) { precise float r0 = F(s9) * F(v15); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 467: v_mac_f32_e32 v6, s13, v15
	if (ex) { precise float r0 = F(s13) * F(v15); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 468: s_load_dwordx4 s[20:23], s[52:53], 0xe0
	s20 = ubo(36);
	s21 = ubo(37);
	s22 = ubo(38);
	// 470: v_mov_b32_e32 v13, vcc_lo
	if (ex) { v13 = s106; }
	// 471: v_mov_b32_e32 v46, s20
	if (ex) { v46 = s20; }
	// 472: v_mac_f32_e32 v5, s8, v4
	if (ex) { precise float r0 = F(s8) * F(v4); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 473: v_mac_f32_e32 v6, s12, v4
	if (ex) { precise float r0 = F(s12) * F(v4); precise float r1 = r0 + F(v6); v6 = U(r1); }
	// 474: v_mov_b32_e32 v15, s21
	if (ex) { v15 = s21; }
	// 475: v_mov_b32_e32 v47, s22
	if (ex) { v47 = s22; }
	// 476: v_mov_b32_e32 v21, v40
	if (ex) { v21 = v40; }
	// 477: v_mov_b32_e32 v12, 0xbe4ccccc
	if (ex) { v12 = 0xbe4cccccu; }
	// 478: image_sample v[4:5], [v6, v5], s[0:7], s[16:19] dmask:0x3 dim:SQ_RSRC_IMG_2D
	{ vec4 r = texture(tx12, vec2(F(v6), F(v5))); if (ex) { v4 = U(r[0]); v5 = U(r[1]); } }
	// 480: v_mad_f32 v4, 2.0, v4, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v4); precise float r1 = r0 + F(0xbf800000u); v4 = U(r1); }
	// 481: v_mad_f32 v5, 2.0, v5, -1.0
	if (ex) { precise float r0 = F(0x40000000u) * F(v5); precise float r1 = r0 + F(0xbf800000u); v5 = U(r1); }
	// 482: v_mul_f32_e32 v23, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v23 = U(r0); }
	// 483: v_mul_f32_e32 v22, v5, v5
	if (ex) { float r0 = esc_fmul(F(v5), F(v5)); v22 = U(r0); }
	// 484: v_bfi_b32 v4, 0x80000000, v4, v23
	if (ex) { v4 = ((0x80000000u & v4) | (~0x80000000u & v23)); }
	// 485: v_bfi_b32 v5, 0x80000000, v5, v22
	if (ex) { v5 = ((0x80000000u & v5) | (~0x80000000u & v22)); }
	// 486: v_mul_f32_e32 v4, vcc_hi, v4
	if (ex) { float r0 = esc_fmul(F(s107), F(v4)); v4 = U(r0); }
	// 487: v_mul_f32_e32 v5, vcc_hi, v5
	if (ex) { float r0 = esc_fmul(F(s107), F(v5)); v5 = U(r0); }
	// 488: v_mul_f32_e32 v22, v4, v4
	if (ex) { float r0 = esc_fmul(F(v4), F(v4)); v22 = U(r0); }
	// 489: v_mac_f32_e32 v22, v5, v5
	if (ex) { precise float r0 = F(v5) * F(v5); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 490: v_add_f32_e32 v22, 1.0, v22
	if (ex) { float r0 = esc_fadd(F(0x3f800000u), F(v22)); v22 = U(r0); }
	// 491: v_rsq_f32_e32 v24, v22
	if (ex) { v24 = U(inversesqrt(flush(F(v22)))); }
	// 492: v_mul_f32_e32 v25, v24, v4
	if (ex) { float r0 = esc_fmul(F(v24), F(v4)); v25 = U(r0); }
	// 493: v_mul_f32_e32 v23, v24, v5
	if (ex) { float r0 = esc_fmul(F(v24), F(v5)); v23 = U(r0); }
	ex = m26; // 494: s_mov_b64 exec, s[26:27]
	s2 = 0x42c80000u; // 495: s_mov_b32 s2, 0x42c80000
	// 496: v_mad_f32 v22, v25, v36, -v19
	if (ex) { precise float r0 = F(v25) * F(v36); precise float r1 = r0 + (-F(v19)); v22 = U(r1); }
	// 497: v_sub_f32_e32 v21, v21, v17
	if (ex) { float r0 = esc_fsub(F(v21), F(v17)); v21 = U(r0); }
	m0 = ex && (F(0x00000000u) >= F(v43)); // 498: v_cmp_ge_f32_sdwa s[0:1], 0, v43 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x3f800000u) <= F(v43)); // 499: v_cmp_le_f32_e32 vcc, 1.0, v43
	// 500: v_mad_f32 v26, v25, v37, -v28
	if (ex) { precise float r0 = F(v25) * F(v37); precise float r1 = r0 + (-F(v28)); v26 = U(r1); }
	// 501: v_mac_f32_e32 v22, v35, v24
	if (ex) { precise float r0 = F(v35) * F(v24); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 502: v_mul_f32_sdwa v5, s2, v21 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul(F(s2), F(v21)); float cl = clamp(r0, 0.0, 1.0); v5 = U(cl); }
	// 503: v_mad_f32 v27, v25, v30, -v29
	if (ex) { precise float r0 = F(v25) * F(v30); precise float r1 = r0 + (-F(v29)); v27 = U(r1); }
	m0 = m0 || m106; // 504: s_or_b64 s[0:1], s[0:1], vcc
	// 505: v_mac_f32_e32 v26, v38, v24
	if (ex) { precise float r0 = F(v38) * F(v24); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 506: v_mac_f32_e32 v22, v34, v23
	if (ex) { precise float r0 = F(v34) * F(v23); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 507: v_cndmask_b32_e64 v4, v5, v43, s[0:1]
	if (ex) { v4 = (m0 ? v43 : v5); }
	s106 = 0xbe800000u; // 508: s_mov_b32 vcc_lo, 0xbe800000
	// 509: v_mac_f32_e32 v27, v63, v24
	if (ex) { precise float r0 = F(v63) * F(v24); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 510: v_mad_f32 v20, 0x3fa00000, v53, vcc_lo clamp
	if (ex) { precise float r0 = F(0x3fa00000u) * F(v53); precise float r1 = r0 + F(s106); float cl = clamp(r1, 0.0, 1.0); v20 = U(cl); }
	// 511: v_mac_f32_e32 v26, v39, v23
	if (ex) { precise float r0 = F(v39) * F(v23); precise float r1 = r0 + F(v26); v26 = U(r1); }
	// 512: v_mac_f32_e32 v19, v22, v4
	if (ex) { precise float r0 = F(v22) * F(v4); precise float r1 = r0 + F(v19); v19 = U(r1); }
	s106 = 0x3f400000u; // 513: s_mov_b32 vcc_lo, 0x3f400000
	// 514: v_mac_f32_e32 v27, v32, v23
	if (ex) { precise float r0 = F(v32) * F(v23); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 515: v_madak_f32 v25, vcc_lo, v20, 0x3e800000
	if (ex) { precise float r0 = F(s106) * F(v20); precise float r1 = r0 + F(0x3e800000u); v25 = U(r1); }
	// 516: v_mac_f32_e32 v28, v26, v4
	if (ex) { precise float r0 = F(v26) * F(v4); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 517: v_mul_f32_e32 v22, v19, v19
	if (ex) { float r0 = esc_fmul(F(v19), F(v19)); v22 = U(r0); }
	// 518: v_max_f32_e32 v18, 0, v21
	if (ex) { v18 = U(fmax_e(F(0x00000000u), F(v21))); }
	// 519: v_mac_f32_e32 v29, v27, v4
	if (ex) { precise float r0 = F(v27) * F(v4); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 520: v_mul_f32_e32 v25, s64, v25
	if (ex) { float r0 = esc_fmul(F(s64), F(v25)); v25 = U(r0); }
	// 521: v_interp_p1_f32_e32 v17, v0, attr1.x  (v_interp_p1: nada, como el emulador)
	// 522: v_mac_f32_e32 v22, v28, v28
	if (ex) { precise float r0 = F(v28) * F(v28); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 523: v_mul_f32_e32 v18, s65, v18
	if (ex) { float r0 = esc_fmul(F(s65), F(v18)); v18 = U(r0); }
	s2 = 0x3f866666u; // 524: s_mov_b32 s2, 0x3f866666
	// 525: v_max_f32_e32 v24, 0x3c23d70a, v25
	if (ex) { v24 = U(fmax_e(F(0x3c23d70au), F(v25))); }
	if (ex) v17 = iattr(1, 0); // 526: v_interp_p2_f32_e32 v17, v1, attr1.x
	// 527: v_mac_f32_e32 v22, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 528: v_mul_f32_e32 v26, 0xbfb8aa3b, v18
	if (ex) { float r0 = esc_fmul(F(0xbfb8aa3bu), F(v18)); v26 = U(r0); }
	// 529: v_interp_p1_f32_e32 v18, v0, attr0.w  (v_interp_p1: nada, como el emulador)
	// 530: v_rcp_f32_e32 v27, v24
	if (ex) { v27 = U((1.0 / flush(F(v24)))); }
	// 531: v_interp_p1_f32_e32 v0, v0, attr0.z  (v_interp_p1: nada, como el emulador)
	// 532: v_rsq_f32_e32 v24, v22
	if (ex) { v24 = U(inversesqrt(flush(F(v22)))); }
	// 533: v_exp_f32_e32 v25, v26
	if (ex) { v25 = U(exp2(flush(F(v26)))); }
	// 534: s_load_dword vcc_hi, s[52:53], 0x108
	s107 = ubo(39);
	// 535: v_mul_f32_sdwa v26, -v21, v27 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fmul((-F(v21)), F(v27)); float cl = clamp(r0, 0.0, 1.0); v26 = U(cl); }
	// 536: s_load_dword vcc_lo, s[52:53], 0x110
	s106 = ubo(40);
	// 537: v_mul_f32_e32 v21, v24, v19
	if (ex) { float r0 = esc_fmul(F(v24), F(v19)); v21 = U(r0); }
	// 538: v_mul_f32_e32 v22, v24, v28
	if (ex) { float r0 = esc_fmul(F(v24), F(v28)); v22 = U(r0); }
	// 539: v_mul_f32_e32 v19, v24, v29
	if (ex) { float r0 = esc_fmul(F(v24), F(v29)); v19 = U(r0); }
	// 540: v_mad_f32 v24, -v26, v26, 1.0
	if (ex) { precise float r0 = (-F(v26)) * F(v26); precise float r1 = r0 + F(0x3f800000u); v24 = U(r1); }
	// 541: v_sub_f32_sdwa v23, s2, v25 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fsub(F(s2), F(v25)); float cl = clamp(r0, 0.0, 1.0); v23 = U(cl); }
	// 542: v_mul_f32_e32 v25, v36, v21
	if (ex) { float r0 = esc_fmul(F(v36), F(v21)); v25 = U(r0); }
	// 543: v_mul_f32_e32 v26, v35, v21
	if (ex) { float r0 = esc_fmul(F(v35), F(v21)); v26 = U(r0); }
	// 544: v_mul_f32_e32 v27, v34, v21
	if (ex) { float r0 = esc_fmul(F(v34), F(v21)); v27 = U(r0); }
	// 545: v_cndmask_b32_e64 v24, v24, v43, s[0:1]
	if (ex) { v24 = (m0 ? v43 : v24); }
	// 547: v_add_f32_sdwa v21, -1.0, vcc_hi dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), F(s107)); v21 = U(r0); }
	// 548: v_mad_f32 v28, v37, v22, v25
	if (ex) { precise float r0 = F(v37) * F(v22); precise float r1 = r0 + F(v25); v28 = U(r1); }
	// 549: v_mad_f32 v29, v38, v22, v26
	if (ex) { precise float r0 = F(v38) * F(v22); precise float r1 = r0 + F(v26); v29 = U(r1); }
	// 550: v_mac_f32_e32 v27, v22, v39
	if (ex) { precise float r0 = F(v22) * F(v39); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 551: v_mul_f32_e32 v22, v5, v23
	if (ex) { float r0 = esc_fmul(F(v5), F(v23)); v22 = U(r0); }
	// 552: v_mul_f32_e32 v23, v24, v20
	if (ex) { float r0 = esc_fmul(F(v24), F(v20)); v23 = U(r0); }
	// 553: v_mac_f32_e32 v28, v19, v30
	if (ex) { precise float r0 = F(v19) * F(v30); precise float r1 = r0 + F(v28); v28 = U(r1); }
	// 554: v_mac_f32_e32 v29, v19, v63
	if (ex) { precise float r0 = F(v19) * F(v63); precise float r1 = r0 + F(v29); v29 = U(r1); }
	// 555: v_mac_f32_e32 v27, v19, v32
	if (ex) { precise float r0 = F(v19) * F(v32); precise float r1 = r0 + F(v27); v27 = U(r1); }
	// 556: v_sub_f32_e32 v25, vcc_lo, v53
	if (ex) { float r0 = esc_fsub(F(s106), F(v53)); v25 = U(r0); }
	// 557: v_rcp_f32_e32 v24, v17
	if (ex) { v24 = U((1.0 / flush(F(v17)))); }
	// 558: v_mul_f32_e32 v5, v28, v28
	if (ex) { float r0 = esc_fmul(F(v28), F(v28)); v5 = U(r0); }
	if (ex) v18 = iattr(0, 3); // 559: v_interp_p2_f32_e32 v18, v1, attr0.w
	if (ex) v0 = iattr(0, 2); // 560: v_interp_p2_f32_e32 v0, v1, attr0.z
	// 561: v_mad_f32 v17, v23, v21, 1.0
	if (ex) { precise float r0 = F(v23) * F(v21); precise float r1 = r0 + F(0x3f800000u); v17 = U(r1); }
	// 562: v_cndmask_b32_e64 v1, v22, v43, s[0:1]
	if (ex) { v1 = (m0 ? v43 : v22); }
	// 563: v_mac_f32_e32 v5, v29, v29
	if (ex) { precise float r0 = F(v29) * F(v29); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 564: v_mad_f32 v22, v23, v25, v53
	if (ex) { precise float r0 = F(v23) * F(v25); precise float r1 = r0 + F(v53); v22 = U(r1); }
	// 565: v_mul_f32_e32 v21, v24, v18
	if (ex) { float r0 = esc_fmul(F(v24), F(v18)); v21 = U(r0); }
	// 566: v_mul_f32_e32 v18, v24, v0
	if (ex) { float r0 = esc_fmul(F(v24), F(v0)); v18 = U(r0); }
	// 567: v_mul_f32_e32 v8, v50, v17
	if (ex) { float r0 = esc_fmul(F(v50), F(v17)); v8 = U(r0); }
	// 568: v_mac_f32_e32 v5, v27, v27
	if (ex) { precise float r0 = F(v27) * F(v27); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 569: v_mul_f32_e32 v19, v51, v17
	if (ex) { float r0 = esc_fmul(F(v51), F(v17)); v19 = U(r0); }
	// 570: v_mul_f32_e32 v9, v52, v17
	if (ex) { float r0 = esc_fmul(F(v52), F(v17)); v9 = U(r0); }
	// 571: v_sub_f32_e32 v25, v13, v22
	if (ex) { float r0 = esc_fsub(F(v13), F(v22)); v25 = U(r0); }
	// 572: v_mad_f32 v0, -0.5, v21, 0.5
	if (ex) { precise float r0 = F(0xbf000000u) * F(v21); precise float r1 = r0 + F(0x3f000000u); v0 = U(r1); }
	// 573: v_rsq_f32_e32 v16, v5
	if (ex) { v16 = U(inversesqrt(flush(F(v5)))); }
	// 574: v_mad_f32 v18, 0.5, v18, 0.5
	if (ex) { precise float r0 = F(0x3f000000u) * F(v18); precise float r1 = r0 + F(0x3f000000u); v18 = U(r1); }
	// 575: v_mac_f32_e64 v46, v17, -v50
	if (ex) { precise float r0 = F(v17) * (-F(v50)); precise float r1 = r0 + F(v46); v46 = U(r1); }
	// 576: v_mac_f32_e64 v15, v17, -v51
	if (ex) { precise float r0 = F(v17) * (-F(v51)); precise float r1 = r0 + F(v15); v15 = U(r1); }
	// 577: v_mac_f32_e64 v47, v17, -v52
	if (ex) { precise float r0 = F(v17) * (-F(v52)); precise float r1 = r0 + F(v47); v47 = U(r1); }
	// 578: v_mul_f32_e32 v13, v16, v28
	if (ex) { float r0 = esc_fmul(F(v16), F(v28)); v13 = U(r0); }
	// 579: v_mul_f32_e32 v14, v16, v27
	if (ex) { float r0 = esc_fmul(F(v16), F(v27)); v14 = U(r0); }
	// 580: v_mul_f32_e32 v10, v16, v29
	if (ex) { float r0 = esc_fmul(F(v16), F(v29)); v10 = U(r0); }
	// 581: v_add_f32_e32 v17, v1, v54
	if (ex) { float r0 = esc_fadd(F(v1), F(v54)); v17 = U(r0); }
	// 582: s_load_dwordx2 vcc, s[68:69], 0x2a8
	s106 = ubo(41);
	s107 = ubo(42);
	// 583: v_mad_f32 v5, |v16|, |v29|, |v13|
	if (ex) { precise float r0 = abs(F(v16)) * abs(F(v29)); precise float r1 = r0 + abs(F(v13)); v5 = U(r1); }
	// 585: v_mad_f32 v0, v3, vcc_hi, -v0
	if (ex) { precise float r0 = F(v3) * F(s107); precise float r1 = r0 + (-F(v0)); v0 = U(r1); }
	// 586: v_mad_f32 v3, v4, v12, 0.5
	if (ex) { precise float r0 = F(v4) * F(v12); precise float r1 = r0 + F(0x3f000000u); v3 = U(r1); }
	// 587: v_mad_f32 v18, vcc_lo, v2, -v18
	if (ex) { precise float r0 = F(s106) * F(v2); precise float r1 = r0 + (-F(v18)); v18 = U(r1); }
	// 588: v_mac_f32_e32 v8, v46, v1
	if (ex) { precise float r0 = F(v46) * F(v1); precise float r1 = r0 + F(v8); v8 = U(r1); }
	// 589: v_mac_f32_e64 v5, |v27|, |v16|
	if (ex) { precise float r0 = abs(F(v27)) * abs(F(v16)); precise float r1 = r0 + F(v5); v5 = U(r1); }
	// 590: v_mac_f32_e32 v19, v15, v1
	if (ex) { precise float r0 = F(v15) * F(v1); precise float r1 = r0 + F(v19); v19 = U(r1); }
	// 591: v_mac_f32_e32 v9, v47, v1
	if (ex) { precise float r0 = F(v47) * F(v1); precise float r1 = r0 + F(v9); v9 = U(r1); }
	// 592: v_mac_f32_e32 v22, v25, v4
	if (ex) { precise float r0 = F(v25) * F(v4); precise float r1 = r0 + F(v22); v22 = U(r1); }
	// 593: v_mac_f32_e64 v17, -v54, v1
	if (ex) { precise float r0 = (-F(v54)) * F(v1); precise float r1 = r0 + F(v17); v17 = U(r1); }
	// 594: v_rcp_f32_e32 v11, v5
	if (ex) { v11 = U((1.0 / flush(F(v5)))); }
	// 595: v_mac_f32_e64 v48, -v48, v4
	if (ex) { precise float r0 = (-F(v48)) * F(v4); precise float r1 = r0 + F(v48); v48 = U(r1); }
	// 596: v_mul_f32_e32 v6, v11, v14
	if (ex) { float r0 = esc_fmul(F(v11), F(v14)); v6 = U(r0); }
	// 597: v_mul_f32_e32 v12, v11, v13
	if (ex) { float r0 = esc_fmul(F(v11), F(v13)); v12 = U(r0); }
	// 598: v_mul_f32_e32 v10, v11, v10
	if (ex) { float r0 = esc_fmul(F(v11), F(v10)); v10 = U(r0); }
	// 599: v_mov_b32_e32 v4, v12
	if (ex) { v4 = v12; }
	ex = ex && !(F(v6) >= F(0x00000000u)); // 600: v_cmpx_nge_f32_sdwa v6, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v12)); // 602: v_cmp_le_f32_e32 vcc, 0, v12
	// 603: v_add_f32_sdwa v4, -1.0, |v10| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v10))); v4 = U(r0); }
	// 604: v_add_f32_sdwa v6, -1.0, |v12| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v12))); v6 = U(r0); }
	// 605: v_cndmask_b32_sdwa v4, v4, -v4, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v4 = (m106 ? U((-F(v4))) : v4); }
	m106 = ex && (F(0x00000000u) <= F(v10)); // 606: v_cmp_le_f32_e32 vcc, 0, v10
	// 607: v_cndmask_b32_sdwa v10, v6, -v6, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v10 = (m106 ? U((-F(v6))) : v6); }
	ex = m26; // 608: s_mov_b64 exec, s[26:27]
	s106 = (((1u << (0x00000004u & 31u)) - 1u) << (0x00000014u & 31u)); // 609: s_bfm_b32 vcc_lo, 4, 20
	// 610: v_max_f32_sdwa v6, 0, v33 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v33)), 0.0, 1.0); v6 = U(cl); }
	// 611: v_fma_f32 v11, 0.5, v10, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v10), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v11 = U(cl); }
	// 612: v_log_f32_sdwa v12, |v9| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v12 = U(log2(flush(abs(F(v9))))); }
	// 613: v_max_f32_sdwa v10, 0, v3 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v3)), 0.0, 1.0); v10 = U(cl); }
	// 614: v_log_f32_sdwa v3, |v19| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v3 = U(log2(flush(abs(F(v19))))); }
	// 615: v_mad_f32 v13, 0x41700000, v6, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v13 = U(r1); }
	// 616: v_mad_f32 v14, 0x457ff000, v11, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v11); precise float r1 = r0 + F(0x3f000000u); v14 = U(r1); }
	// 617: v_mul_f32_e32 v11, 0x3ee8ba2e, v12
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v12)); v11 = U(r0); }
	// 618: v_add_f32_sdwa v6, |v30|, |v63| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(abs(F(v30)), abs(F(v63))); v6 = U(r0); }
	// 619: v_mad_f32 v9, 0x41700000, v10, 0.5
	if (ex) { precise float r0 = F(0x41700000u) * F(v10); precise float r1 = r0 + F(0x3f000000u); v9 = U(r1); }
	// 620: v_cvt_u32_f32_e32 v12, v13
	if (ex) { v12 = cvt_u32(F(v13)); }
	// 621: v_cvt_u32_f32_e32 v10, v14
	if (ex) { v10 = cvt_u32(F(v14)); }
	// 622: v_fma_f32 v4, 0.5, v4, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v4), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v4 = U(cl); }
	// 623: v_exp_f32_e32 v11, v11
	if (ex) { v11 = U(exp2(flush(F(v11)))); }
	// 624: v_mul_f32_e32 v7, 0x437f0000, v17
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v17)); v7 = U(r0); }
	// 625: v_lshl_or_b32 v12, v12, 4, 1
	if (ex) { v12 = ((v12 << (0x00000004u & 31u)) | 0x00000001u); }
	// 626: v_mul_f32_e32 v3, 0x3ee8ba2e, v3
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v3)); v3 = U(r0); }
	// 627: v_log_f32_sdwa v8, |v8| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD
	if (ex) { v8 = U(log2(flush(abs(F(v8))))); }
	// 628: v_add_f32_sdwa v6, v6, |v32| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(v6), abs(F(v32))); v6 = U(r0); }
	// 629: v_cvt_u32_f32_e32 v9, v9
	if (ex) { v9 = cvt_u32(F(v9)); }
	// 630: v_and_b32_e32 v13, 0xff0000f1, v12
	if (ex) { v13 = (0xff0000f1u & v12); }
	// 631: v_and_b32_e32 v10, 0xfff, v10
	if (ex) { v10 = (0x00000fffu & v10); }
	// 632: v_mad_f32 v12, 0x457ff000, v4, 0.5
	if (ex) { precise float r0 = F(0x457ff000u) * F(v4); precise float r1 = r0 + F(0x3f000000u); v12 = U(r1); }
	// 633: v_mul_f32_e32 v4, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v4 = U(r0); }
	// 634: v_cvt_pk_u8_f32 v7, v7, 3, 0
	if (ex) { v7 = cvt_pk_u8(F(v7), 0x00000003u, 0x00000000u); }
	// 635: v_exp_f32_e32 v11, v3
	if (ex) { v11 = U(exp2(flush(F(v3)))); }
	// 636: v_mul_f32_e32 v8, 0x3ee8ba2e, v8
	if (ex) { float r0 = esc_fmul(F(0x3ee8ba2eu), F(v8)); v8 = U(r0); }
	// 637: v_rcp_f32_e32 v3, v6
	if (ex) { v3 = U((1.0 / flush(F(v6)))); }
	// 638: v_lshl_or_b32 v6, v9, 12, v13
	if (ex) { v6 = ((v9 << (0x0000000cu & 31u)) | v13); }
	// 639: v_max_f32_sdwa v9, 0, v48 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v48)), 0.0, 1.0); v9 = U(cl); }
	// 640: v_lshlrev_b32_e32 v10, 12, v10
	if (ex) { v10 = (v10 << (0x0000000cu & 31u)); }
	// 641: v_cvt_u32_f32_e32 v12, v12
	if (ex) { v12 = cvt_u32(F(v12)); }
	// 642: v_max_f32_sdwa v5, 0, v22 clamp dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float cl = clamp(fmax_e(F(0x00000000u), F(v22)), 0.0, 1.0); v5 = U(cl); }
	// 643: v_cvt_pk_u8_f32 v4, v4, 2, v7
	if (ex) { v4 = cvt_pk_u8(F(v4), 0x00000002u, v7); }
	// 644: v_mul_f32_e32 v7, 0x437f0000, v11
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v11)); v7 = U(r0); }
	// 645: v_exp_f32_e32 v8, v8
	if (ex) { v8 = U(exp2(flush(F(v8)))); }
	// 646: v_mul_f32_e32 v2, v3, v32
	if (ex) { float r0 = esc_fmul(F(v3), F(v32)); v2 = U(r0); }
	// 647: v_and_or_b32 v6, 0xff00f0f1, v6, vcc_lo
	if (ex) { v6 = ((0xff00f0f1u & v6) | s106); }
	// 648: v_mul_f32_e32 v9, 0x437f0000, v9
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v9)); v9 = U(r0); }
	// 649: v_and_or_b32 v10, 0xfff, v12, v10
	if (ex) { v10 = ((0x00000fffu & v12) | v10); }
	// 650: v_mul_f32_e32 v5, 0x437f0000, v5
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v5)); v5 = U(r0); }
	// 651: v_cvt_pk_u8_f32 v11, v7, 1, v4
	if (ex) { v11 = cvt_pk_u8(F(v7), 0x00000001u, v4); }
	// 652: v_mul_f32_e32 v8, 0x437f0000, v8
	if (ex) { float r0 = esc_fmul(F(0x437f0000u), F(v8)); v8 = U(r0); }
	// 653: v_mul_f32_e32 v7, v3, v30
	if (ex) { float r0 = esc_fmul(F(v3), F(v30)); v7 = U(r0); }
	// 654: v_cvt_pk_u8_f32 v4, v9, 3, v6
	if (ex) { v4 = cvt_pk_u8(F(v9), 0x00000003u, v6); }
	// 655: v_cvt_pk_u8_f32 v5, v5, 3, v10
	if (ex) { v5 = cvt_pk_u8(F(v5), 0x00000003u, v10); }
	// 656: v_mul_f32_e32 v6, v3, v63
	if (ex) { float r0 = esc_fmul(F(v3), F(v63)); v6 = U(r0); }
	// 657: v_cvt_pk_u8_f32 v3, v8, 0, v11
	if (ex) { v3 = cvt_pk_u8(F(v8), 0x00000000u, v11); }
	// 658: v_mov_b32_e32 v8, v7
	if (ex) { v8 = v7; }
	ex = ex && !(F(v2) >= F(0x00000000u)); // 659: v_cmpx_nge_f32_sdwa v2, 0 src0_sel:DWORD src1_sel:DWORD
	m106 = ex && (F(0x00000000u) <= F(v7)); // 661: v_cmp_le_f32_e32 vcc, 0, v7
	// 662: v_add_f32_sdwa v2, -1.0, |v6| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v6))); v2 = U(r0); }
	// 663: v_cndmask_b32_sdwa v8, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v8 = (m106 ? U((-F(v2))) : v2); }
	m106 = ex && (F(0x00000000u) <= F(v6)); // 664: v_cmp_le_f32_e32 vcc, 0, v6
	// 665: v_add_f32_sdwa v2, -1.0, |v7| dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { float r0 = esc_fadd(F(0xbf800000u), abs(F(v7))); v2 = U(r0); }
	// 666: v_cndmask_b32_sdwa v6, v2, -v2, vcc dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:DWORD
	if (ex) { v6 = (m106 ? U((-F(v2))) : v2); }
	ex = m26; // 667: s_mov_b64 exec, s[26:27]
	// 668: v_fma_f32 v2, 0.5, v6, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v6), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v2 = U(cl); }
	// 669: v_fma_f32 v6, 0.5, v8, 0.5 clamp
	if (ex) { float r0 = fma(F(0x3f000000u), F(v8), F(0x3f000000u)); float cl = clamp(r0, 0.0, 1.0); v6 = U(cl); }
	// 670: v_cvt_pkrtz_f16_f32_e32 v0, v18, v0
	if (ex) { v0 = pkrtz(F(v18), F(v0)); }
	// 671: v_mad_f32 v1, 0x437f0000, v2, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v2); precise float r1 = r0 + F(0x3f000000u); v1 = U(r1); }
	// 672: v_mad_f32 v2, 0x437f0000, v6, 0.5
	if (ex) { precise float r0 = F(0x437f0000u) * F(v6); precise float r1 = r0 + F(0x3f000000u); v2 = U(r1); }
	// 673: v_cvt_u32_f32_sdwa v1, v1 dst_sel:BYTE_2 dst_unused:UNUSED_PRESERVE src0_sel:DWORD
	if (ex) { v1 = (v1 & 0xff00ffffu) | ((cvt_u32(F(v1)) & 0xffu) << 16u); }
	// 674: v_cvt_u32_f32_e32 v2, v2
	if (ex) { v2 = cvt_u32(F(v2)); }
	// 675: v_lshlrev_b32_sdwa v1, 8, v1 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:DWORD src1_sel:BYTE_2
	if (ex) { v1 = (((v1 >> 16u) & 0xffu) << (0x00000008u & 31u)); }
	// 676: v_and_or_b32 v1, 0xff, v2, v1
	if (ex) { v1 = ((0x000000ffu & v2) | v1); }
	ex = m54; // 677: s_mov_b64 exec, s[54:55]
	if (ex) mrt0 = uvec4(v3, 0u, 0u, 0u); // 678: exp mrt0 v3, off, off, off vm
	if (ex) mrt1 = uvec4(v5, 0u, 0u, 0u); // 679: exp mrt1 v5, off, off, off
	if (ex) mrt2 = uvec4(v4, 0u, 0u, 0u); // 680: exp mrt2 v4, off, off, off
	if (ex) mrt3 = uvec4(v1, 0u, 0u, 0u); // 681: exp mrt3 v1, off, off, off
	if (ex) mrt4 = uvec4(v0, 0u, 0u, 0u); // 682: exp mrt4 v0, v0, off, off done compr
}
