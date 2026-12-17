#ifndef EMULATOR_SRC_LOCAL_HWRT_PURO_H_
#define EMULATOR_SRC_LOCAL_HWRT_PURO_H_
// (fork-weave-rt2, trozo 1) La parte de hwrt-scene.cpp que no toca Vulkan, aparte para probarla en Linux
// (tests/rt/hwrt-prueba.cpp): el parcheo SPIR-V del vertex shader (portado tal cual de kyty-base-multihilo), la
// inversa 4x4, la clave de malla y los indices de una malla nueva (CreateEntry).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <vector>

namespace Libs::Graphics::HwScene::Puro {

constexpr uint32_t CursorDwordPuro = 31; // (= HwScene::CursorDword; comprobado con static_assert en hwrt-scene.cpp)

// ---- The SPIR-V patch -------------------------------------------------------------------------------------------
// Before each OpReturn of the vertex entry point:
//   d = pc.dwords[31] + DrawIndex; rec = records[d] (by address); local = VertexIndex - BaseVertex;
//   inst = InstanceIndex - BaseInstance; if (d < cap && local < rec.window && inst < rec.instances)
//       capture[rec.base + inst * rec.window + local] = gl_Position;
struct SpirvPatcher {
	const std::vector<uint32_t>& in;
	uint32_t                     bound = 0;
	struct Inst {
		size_t   at;
		uint32_t op, count;
	};
	std::vector<Inst>     insts;
	std::vector<uint32_t> new_types, new_decorations, new_interface;
	std::string           error;

	explicit SpirvPatcher(const std::vector<uint32_t>& spirv): in(spirv) {}
	uint32_t Id() { return bound++; }
	static void Emit(std::vector<uint32_t>& out, uint32_t op, std::initializer_list<uint32_t> operands) {
		out.push_back((static_cast<uint32_t>(operands.size() + 1) << 16u) | op);
		out.insert(out.end(), operands.begin(), operands.end());
	}
	const uint32_t* W(const Inst& i) const { return in.data() + i.at; }

	uint32_t FindType(uint32_t op, std::initializer_list<uint32_t> operands) {
		for (const auto& i: insts) {
			if (i.op != op || i.count != operands.size() + 2) continue;
			const uint32_t* w = W(i);
			if (std::equal(operands.begin(), operands.end(), w + 2)) return w[1];
		}
		for (size_t k = 0; k < new_types.size();) {
			const uint32_t n = new_types[k] >> 16u, o = new_types[k] & 0xffffu;
			if (o == op && n == operands.size() + 2 && std::equal(operands.begin(), operands.end(), new_types.begin() + static_cast<long>(k) + 2))
				return new_types[k + 1];
			k += n;
		}
		const uint32_t        id = Id();
		std::vector<uint32_t> ops {id};
		ops.insert(ops.end(), operands.begin(), operands.end());
		new_types.push_back((static_cast<uint32_t>(ops.size() + 1) << 16u) | op);
		new_types.insert(new_types.end(), ops.begin(), ops.end());
		return id;
	}
	uint32_t Const32(uint32_t type, uint32_t value) {
		const uint32_t id = Id();
		Emit(new_types, 43, {type, id, value});
		return id;
	}
	uint32_t Const64(uint32_t type, uint64_t value) {
		const uint32_t id = Id();
		Emit(new_types, 43, {type, id, static_cast<uint32_t>(value), static_cast<uint32_t>(value >> 32u)});
		return id;
	}

	// (hwrt3) uv_address != 0: also store a vertex output's two components (the record's pad selects: location + 1 | c0 << 8
	// | c1 << 10; 0 none) as a vec2 at uv_address[the same element].
	bool Run(std::vector<uint32_t>& out, uint64_t capture_address, uint64_t records_address, uint32_t record_cap, uint32_t capture_cap,
	         uint64_t uv_address = 0) {
		if (in.size() < 5 || in[0] != 0x07230203u) return error = "not SPIR-V", false;
		const uint32_t version = in[1];
		bound                  = in[3];
		for (size_t at = 5; at < in.size();) {
			const uint32_t count = in[at] >> 16u, op = in[at] & 0xffffu;
			if (count == 0 || at + count > in.size()) return error = "malformed", false;
			insts.push_back({at, op, count});
			at += count;
		}
		uint32_t entry = 0;
		size_t   entry_inst = SIZE_MAX;
		for (size_t k = 0; k < insts.size(); ++k)
			if (insts[k].op == 15 && W(insts[k])[1] == 0) {
				if (entry != 0) return error = "several vertex entry points", false;
				entry = W(insts[k])[2], entry_inst = k;
			}
		if (entry == 0) return error = "no vertex entry point", false;
		bool     has_int64 = false, has_psb = false, has_ext_psb = false, has_dp = false, has_ext_dp = false;
		uint32_t pos_var = 0, pos_struct = 0, pos_member = 0;
		// Built-in input variables by built-in (VertexIndex 42, InstanceIndex 43, BaseVertex 4424, BaseInstance 4425,
		// DrawIndex 4426).
		std::unordered_map<uint32_t, uint32_t> builtin_var;
		for (const auto& i: insts) {
			const uint32_t* w = W(i);
			if (i.op == 17 && w[1] == 11) has_int64 = true;
			if (i.op == 17 && w[1] == 5347) has_psb = true;
			if (i.op == 17 && w[1] == 4427) has_dp = true;
			if (i.op == 10) {
				const auto* name = reinterpret_cast<const char*>(w + 1);
				const auto  len  = static_cast<size_t>(i.count - 1) * 4;
				if (std::strncmp(name, "SPV_KHR_physical_storage_buffer", len) == 0) has_ext_psb = true;
				if (std::strncmp(name, "SPV_KHR_shader_draw_parameters", len) == 0) has_ext_dp = true;
			}
			if (i.op == 71 && i.count >= 4 && w[2] == 11) {
				if (w[3] == 0) pos_var = w[1];
				else builtin_var[w[3]] = w[1];
			}
			if (i.op == 72 && i.count >= 5 && w[3] == 11 && w[4] == 0) pos_struct = w[1], pos_member = w[2];
		}
		std::unordered_map<uint32_t, std::pair<uint32_t, uint32_t>> pointers; // id -> (storage, pointee)
		std::unordered_map<uint32_t, uint32_t>                      var_type; // var id -> pointer type
		std::unordered_map<uint32_t, uint32_t>                      var_storage;
		std::unordered_map<uint32_t, const uint32_t*>               types;
		for (const auto& i: insts) {
			const uint32_t* w = W(i);
			if (i.op == 32) pointers[w[1]] = {w[2], w[3]};
			if (i.op == 59) var_type[w[2]] = w[1], var_storage[w[2]] = w[3];
			if ((i.op >= 19 && i.op <= 30) || i.op == 32) types[w[1]] = w;
		}
		uint32_t vec4 = 0, pos_struct_var = 0;
		if (pos_var != 0) {
			const auto p = pointers.find(var_type[pos_var]);
			if (p == pointers.end() || p->second.first != 3) return error = "Position is not an Output variable", false;
			vec4 = p->second.second;
		} else if (pos_struct != 0) {
			for (const auto& [var, ptype]: var_type) {
				const auto p = pointers.find(ptype);
				if (p != pointers.end() && p->second.first == 3 && p->second.second == pos_struct) pos_struct_var = var;
			}
			const auto s = types.find(pos_struct);
			if (pos_struct_var == 0 || s == types.end() || (s->second[0] >> 16u) < 3 + pos_member)
				return error = "no gl_PerVertex output variable", false;
			vec4 = s->second[2 + pos_member];
		} else {
			return error = "no Position output", false;
		}
		const auto v4 = types.find(vec4);
		if (v4 == types.end() || (v4->second[0] & 0xffffu) != 23 || v4->second[3] != 4) return error = "Position is not a vec4", false;
		// The push constant block (the translator's: struct { uint dwords[32]; }), else a new one.
		uint32_t push_var = 0, push_struct = 0;
		for (const auto& [var, storage]: var_storage)
			if (storage == 9) {
				if (push_var != 0) return error = "several push constant variables", false;
				push_var = var;
			}
		const uint32_t t_bool = FindType(20, {});
		const uint32_t t_u32  = FindType(21, {32, 0});
		const uint32_t t_u64  = FindType(21, {64, 0});
		const uint32_t t_pu32 = FindType(32, {5349, t_u32});
		const uint32_t t_pv4  = FindType(32, {5349, vec4});
		const uint32_t c_0    = Const32(t_u32, 0);
		const uint32_t c_31   = Const32(t_u32, CursorDwordPuro);
		bool           push_new = false;
		if (push_var != 0) {
			const auto p = pointers.find(var_type[push_var]);
			if (p == pointers.end()) return error = "push constant pointer", false;
			push_struct      = p->second.second;
			const auto s     = types.find(push_struct);
			if (s == types.end() || (s->second[0] & 0xffffu) != 30 || (s->second[0] >> 16u) != 3)
				return error = "push constant block is not the translator's", false;
			const auto a = types.find(s->second[2]);
			if (a == types.end() || (a->second[0] & 0xffffu) != 28) return error = "push constant block is not an array", false;
			const auto elem = types.find(a->second[2]);
			if (elem == types.end() || (elem->second[0] & 0xffffu) != 21 || elem->second[2] != 32)
				return error = "push constant array is not of 32-bit integers", false;
		} else {
			const uint32_t c_32  = Const32(t_u32, 32);
			const uint32_t arr   = Id();
			Emit(new_types, 28, {arr, t_u32, c_32});
			push_struct = Id();
			Emit(new_types, 30, {push_struct, arr});
			Emit(new_decorations, 71, {arr, 6, 4});              // ArrayStride 4
			Emit(new_decorations, 72, {push_struct, 0, 35, 0});  // member 0 Offset 0
			Emit(new_decorations, 71, {push_struct, 2});         // Block
			const uint32_t t_ppush = FindType(32, {9, push_struct});
			push_var               = Id();
			Emit(new_types, 59, {t_ppush, push_var, 9});
			push_new = true;
			if (version >= 0x00010400u) new_interface.push_back(push_var);
		}
		// The push array's element type is the module's (an existing u32: FindType returned it, or the one made above).
		const uint32_t t_ppc = FindType(32, {9, t_u32});
		// Built-ins.
		struct Builtin {
			uint32_t builtin, var = 0, type = 0;
			bool     is_signed = false;
		};
		std::array<Builtin, 5> bi {{{42}, {43}, {4424}, {4425}, {4426}}};
		for (auto& b: bi) {
			const auto found = builtin_var.find(b.builtin);
			if (found != builtin_var.end()) {
				b.var  = found->second;
				const auto p = pointers.find(var_type[b.var]);
				if (p == pointers.end() || p->second.first != 1) return error = "a built-in is not an Input variable", false;
				b.type = p->second.second;
				const auto t = types.find(b.type);
				if (t == types.end() || (t->second[0] & 0xffffu) != 21 || t->second[2] != 32) return error = "a built-in's type", false;
				b.is_signed = t->second[3] != 0;
			} else {
				const uint32_t t_pin = FindType(32, {1, t_u32});
				b.var  = Id();
				b.type = t_u32;
				Emit(new_types, 59, {t_pin, b.var, 1});
				Emit(new_decorations, 71, {b.var, 11, b.builtin});
				new_interface.push_back(b.var);
			}
		}
		uint32_t t_pout = 0, c_member = 0;
		if (pos_var == 0) {
			t_pout   = FindType(32, {3, vec4});
			c_member = Const32(t_u32, pos_member);
		}
		const uint32_t c_rec  = Const64(t_u64, records_address);
		const uint32_t c_cap  = Const64(t_u64, capture_address);
		const uint32_t c_16   = Const64(t_u64, 16);
		const uint32_t c_4    = Const64(t_u64, 4);
		const uint32_t c_8    = Const64(t_u64, 8);
		const uint32_t c_rcap = Const32(t_u32, record_cap);
		const uint32_t c_ccap = Const32(t_u32, capture_cap);
		// (hwrt3) The vertex outputs a texcoord may be (vec4 Output variables with a Location), and the constants.
		std::vector<std::pair<uint32_t, uint32_t>> uv_outs; // (location, variable)
		uint32_t t_f32 = 0, t_v2 = 0, t_pv2 = 0, c_uv = 0, c_12 = 0, c_ff = 0, c_s8 = 0, c_s10 = 0, c_3 = 0;
		std::vector<uint32_t> c_locs;
		if (uv_address != 0) {
			std::unordered_map<uint32_t, uint32_t> locations;
			for (const auto& i: insts)
				if (i.op == 71 && i.count >= 4 && W(i)[2] == 30) locations[W(i)[1]] = W(i)[3];
			for (const auto& [var, storage]: var_storage) {
				if (storage != 3) continue;
				const auto l = locations.find(var);
				const auto p = pointers.find(var_type[var]);
				if (l == locations.end() || p == pointers.end() || p->second.second != vec4 || l->second >= 32) continue;
				uv_outs.emplace_back(l->second, var);
			}
			std::sort(uv_outs.begin(), uv_outs.end());
			if (uv_outs.size() > 16) uv_outs.resize(16);
			if (!uv_outs.empty()) {
				t_f32 = v4->second[2];
				t_v2  = FindType(23, {t_f32, 2});
				t_pv2 = FindType(32, {5349, t_v2});
				c_uv  = Const64(t_u64, uv_address);
				c_12  = Const64(t_u64, 12);
				c_ff  = Const32(t_u32, 0xff);
				c_s8  = Const32(t_u32, 8);
				c_s10 = Const32(t_u32, 10);
				c_3   = Const32(t_u32, 3);
				for (const auto& o: uv_outs) c_locs.push_back(Const32(t_u32, o.first + 1));
			}
		}

		size_t first_function = SIZE_MAX;
		for (size_t k = 0; k < insts.size(); ++k)
			if (insts[k].op == 54) {
				first_function = k;
				break;
			}
		size_t types_start = SIZE_MAX;
		for (size_t k = 0; k < insts.size(); ++k) {
			const uint32_t op = insts[k].op;
			if ((op >= 19 && op <= 39) || (op >= 41 && op <= 52) || op == 59 || op == 1 || op == 54) {
				types_start = k;
				break;
			}
		}
		if (first_function == SIZE_MAX || types_start == SIZE_MAX) return error = "no function", false;
		(void)push_new;

		out.clear();
		out.reserve(in.size() + 512);
		out.insert(out.end(), in.begin(), in.begin() + 5);
		bool   in_entry = false, caps_done = false;
		size_t returns  = 0;
		for (size_t k = 0; k < insts.size(); ++k) {
			const auto&     i = insts[k];
			const uint32_t* w = W(i);
			if (!caps_done && i.op != 17) {
				caps_done = true;
				if (!has_int64) Emit(out, 17, {11});
				if (!has_psb) Emit(out, 17, {5347});
				if (!has_dp) Emit(out, 17, {4427});
				const auto extension = [&](const char* name) {
					std::array<uint32_t, 16> words {};
					const size_t             len = std::strlen(name);
					std::memcpy(words.data(), name, len);
					const uint32_t n = static_cast<uint32_t>(len / 4 + 1);
					out.push_back(((n + 1) << 16u) | 10u);
					out.insert(out.end(), words.begin(), words.begin() + n);
				};
				if (!has_ext_psb && version < 0x00010500u) extension("SPV_KHR_physical_storage_buffer");
				if (!has_ext_dp && version < 0x00010300u) extension("SPV_KHR_shader_draw_parameters");
			}
			if (k == types_start) out.insert(out.end(), new_decorations.begin(), new_decorations.end());
			if (k == first_function) out.insert(out.end(), new_types.begin(), new_types.end());
			if (i.op == 14) { // OpMemoryModel: PhysicalStorageBuffer64 addressing
				out.push_back(w[0]);
				out.push_back(5348);
				out.insert(out.end(), w + 2, w + i.count);
				continue;
			}
			if (k == entry_inst && !new_interface.empty()) {
				out.push_back(((i.count + static_cast<uint32_t>(new_interface.size())) << 16u) | 15u);
				out.insert(out.end(), w + 1, w + i.count);
				out.insert(out.end(), new_interface.begin(), new_interface.end());
				continue;
			}
			if (i.op == 54) in_entry = w[2] == entry;
			if (i.op == 56) in_entry = false;
			if (in_entry && i.op == 253) {
				++returns;
				uint32_t ptr = pos_var;
				if (ptr == 0) {
					ptr = Id();
					Emit(out, 65, {t_pout, ptr, pos_struct_var, c_member});
				}
				// The built-ins as u32.
				std::array<uint32_t, 5> v {};
				for (size_t b = 0; b < bi.size(); ++b) {
					const uint32_t loaded = Id();
					Emit(out, 61, {bi[b].type, loaded, bi[b].var});
					if (bi[b].is_signed) {
						v[b] = Id();
						Emit(out, 124, {t_u32, v[b], loaded}); // OpBitcast
					} else {
						v[b] = loaded;
					}
				}
				const uint32_t pc_p = Id(), pc = Id(), d = Id(), d_ok = Id();
				Emit(out, 65, {t_ppc, pc_p, push_var, c_0, c_31});
				Emit(out, 61, {t_u32, pc, pc_p});
				Emit(out, 128, {t_u32, d, pc, v[4]});
				Emit(out, 176, {t_bool, d_ok, d, c_rcap}); // ULessThan
				const uint32_t then1 = Id(), merge1 = Id();
				Emit(out, 247, {merge1, 0});
				Emit(out, 250, {d_ok, then1, merge1});
				Emit(out, 248, {then1});
				// The record.
				const uint32_t d64 = Id(), roff = Id(), raddr = Id();
				Emit(out, 113, {t_u64, d64, d});
				Emit(out, 132, {t_u64, roff, d64, c_16});
				Emit(out, 128, {t_u64, raddr, c_rec, roff});
				const auto load_u32 = [&](uint32_t address) {
					const uint32_t p = Id(), r = Id();
					Emit(out, 120, {t_pu32, p, address}); // OpConvertUToPtr
					Emit(out, 61, {t_u32, r, p, 2, 4});   // Aligned 4
					return r;
				};
				const uint32_t a1 = Id(), a2 = Id();
				const uint32_t base = load_u32(raddr);
				Emit(out, 128, {t_u64, a1, raddr, c_4});
				const uint32_t window = load_u32(a1);
				Emit(out, 128, {t_u64, a2, raddr, c_8});
				const uint32_t count = load_u32(a2);
				const uint32_t local = Id(), inst = Id(), ok_l = Id(), ok_i = Id(), ok = Id();
				Emit(out, 130, {t_u32, local, v[0], v[2]}); // OpISub
				Emit(out, 130, {t_u32, inst, v[1], v[3]});
				Emit(out, 176, {t_bool, ok_l, local, window});
				Emit(out, 176, {t_bool, ok_i, inst, count});
				Emit(out, 167, {t_bool, ok, ok_l, ok_i}); // OpLogicalAnd
				const uint32_t then2 = Id(), merge2 = Id();
				Emit(out, 247, {merge2, 0});
				Emit(out, 250, {ok, then2, merge2});
				Emit(out, 248, {then2});
				const uint32_t m = Id(), e1 = Id(), e = Id(), ok_e = Id();
				Emit(out, 132, {t_u32, m, inst, window});   // OpIMul
				Emit(out, 128, {t_u32, e1, m, local});
				Emit(out, 128, {t_u32, e, e1, base});
				Emit(out, 176, {t_bool, ok_e, e, c_ccap});
				const uint32_t then3 = Id(), merge3 = Id();
				Emit(out, 247, {merge3, 0});
				Emit(out, 250, {ok_e, then3, merge3});
				Emit(out, 248, {then3});
				const uint32_t pos = Id(), e64 = Id(), off = Id(), addr = Id(), dst = Id();
				Emit(out, 61, {vec4, pos, ptr});
				Emit(out, 113, {t_u64, e64, e});
				Emit(out, 132, {t_u64, off, e64, c_16});
				Emit(out, 128, {t_u64, addr, c_cap, off});
				Emit(out, 120, {t_pv4, dst, addr});
				Emit(out, 62, {dst, pos, 2, 16});
				if (!uv_outs.empty()) {
					// (hwrt3) The record's texcoord selection; the selected output's two components to uv[e].
					const uint32_t a3 = Id();
					Emit(out, 128, {t_u64, a3, raddr, c_12});
					const uint32_t pad = load_u32(a3);
					const uint32_t sel = Id(), s0 = Id(), k0 = Id(), s1 = Id(), k1 = Id(), has = Id();
					Emit(out, 199, {t_u32, sel, pad, c_ff});
					Emit(out, 194, {t_u32, s0, pad, c_s8});
					Emit(out, 199, {t_u32, k0, s0, c_3});
					Emit(out, 194, {t_u32, s1, pad, c_s10});
					Emit(out, 199, {t_u32, k1, s1, c_3});
					Emit(out, 171, {t_bool, has, sel, c_0});
					const uint32_t then4 = Id(), merge4 = Id();
					Emit(out, 247, {merge4, 0});
					Emit(out, 250, {has, then4, merge4});
					Emit(out, 248, {then4});
					uint32_t x = 0, y = 0;
					for (size_t o = 0; o < uv_outs.size(); ++o) {
						const uint32_t l = Id(), xo = Id(), yo = Id();
						Emit(out, 61, {vec4, l, uv_outs[o].second});
						Emit(out, 77, {t_f32, xo, l, k0}); // OpVectorExtractDynamic
						Emit(out, 77, {t_f32, yo, l, k1});
						if (o == 0) {
							x = xo, y = yo;
							continue;
						}
						const uint32_t eq = Id(), nx = Id(), ny = Id();
						Emit(out, 170, {t_bool, eq, sel, c_locs[o]});
						Emit(out, 169, {t_f32, nx, eq, xo, x}); // OpSelect
						Emit(out, 169, {t_f32, ny, eq, yo, y});
						x = nx, y = ny;
					}
					const uint32_t uv = Id(), uoff = Id(), uaddr = Id(), udst = Id();
					Emit(out, 80, {t_v2, uv, x, y});
					Emit(out, 132, {t_u64, uoff, e64, c_8});
					Emit(out, 128, {t_u64, uaddr, c_uv, uoff});
					Emit(out, 120, {t_pv2, udst, uaddr});
					Emit(out, 62, {udst, uv, 2, 8});
					Emit(out, 249, {merge4});
					Emit(out, 248, {merge4});
				}
				Emit(out, 249, {merge3});
				Emit(out, 248, {merge3});
				Emit(out, 249, {merge2});
				Emit(out, 248, {merge2});
				Emit(out, 249, {merge1});
				Emit(out, 248, {merge1});
				Emit(out, 253, {});
				continue;
			}
			out.insert(out.end(), w, w + i.count);
		}
		if (returns == 0) return error = "no return in the entry point", false;
		out[3] = bound;
		if (out[1] < 0x00010300u) out[1] = 0x00010300u;
		return true;
	}
};

inline bool Invert4(const std::array<double, 16>& m, std::array<double, 16>& r) {
	std::array<double, 16> inv {};
	inv[0]  = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
	inv[4]  = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
	inv[8]  = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
	inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
	inv[1]  = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
	inv[5]  = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
	inv[9]  = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
	inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
	inv[2]  = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
	inv[6]  = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
	inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
	inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
	inv[3]  = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
	inv[7]  = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
	inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
	inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
	const double det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
	if (!(std::abs(det) > 1e-30) || !std::isfinite(det)) return false;
	for (int i = 0; i < 16; ++i) r[i] = inv[i] / det;
	return true;
}

inline uint64_t Mix(uint64_t h, uint64_t v) {
	h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6u) + (h >> 2u);
	h *= 0xff51afd7ed558ccdULL;
	return h ^ (h >> 33u);
}

// La clave de una malla (lo que dibuja la misma malla): VS, direccion del primer indice, indices e instancias, el
// vertex offset y el tamano de indice.
inline uint64_t MeshKey(uint64_t vs, uint64_t index_address, uint32_t index_count, uint32_t instance_count, int32_t vertex_offset,
                        uint32_t index_size) {
	return Mix(Mix(Mix(Mix(Mix(vs, index_address), uint64_t {index_count} << 32u | instance_count), static_cast<uint32_t>(vertex_offset)),
	               index_size),
	           0x5eedULL);
}

// Los limites de una malla (CreateEntry): por instancia tantos vertices como el indice maximo + 1 (la ventana).
constexpr uint32_t MaxMeshVertices = 1u << 20u; // ventana * instancias
constexpr uint32_t MaxMeshIndices  = 3u << 20u; // indices * instancias

struct MeshShape {
	uint32_t window = 0, indices = 0, tris = 0; // indices: por instancia (multiplo de 3)
};
// False: no se puede capturar (demasiados vertices o indices).
inline bool ShapeOf(const void* index_data, uint32_t index_size, uint32_t index_count, uint32_t instance_count, MeshShape& out) {
	const uint32_t count = index_count - index_count % 3;
	uint32_t       hi    = 0;
	if (index_size == 2) {
		const auto* src = static_cast<const uint16_t*>(index_data);
		for (uint32_t i = 0; i < count; ++i) hi = std::max<uint32_t>(hi, src[i]);
	} else {
		const auto* src = static_cast<const uint32_t*>(index_data);
		for (uint32_t i = 0; i < count; ++i) hi = std::max<uint32_t>(hi, src[i]);
	}
	const uint64_t window = uint64_t {hi} + 1;
	if (window * instance_count > MaxMeshVertices || uint64_t {count} * instance_count > MaxMeshIndices) return false;
	out.window  = static_cast<uint32_t>(window);
	out.indices = count;
	out.tris    = count / 3 * instance_count;
	return true;
}
// Los indices de 32 bits de todas las instancias (la instancia k suma k * ventana): count * instancias palabras.
inline void FillIndices(const void* index_data, uint32_t index_size, const MeshShape& s, uint32_t instance_count, uint32_t* dst) {
	for (uint32_t inst = 0; inst < instance_count; ++inst) {
		const uint32_t add = inst * s.window;
		if (index_size == 2) {
			const auto* src = static_cast<const uint16_t*>(index_data);
			for (uint32_t i = 0; i < s.indices; ++i) *dst++ = uint32_t {src[i]} + add;
		} else {
			const auto* src = static_cast<const uint32_t*>(index_data);
			for (uint32_t i = 0; i < s.indices; ++i) *dst++ = src[i] + add;
		}
	}
}

} // namespace Libs::Graphics::HwScene::Puro

#endif
