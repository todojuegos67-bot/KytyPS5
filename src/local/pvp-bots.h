#pragma once
// (pvp-bots1) KYTY_PVP_BOTS=1 (off by default; off = not one line of this runs): a hostile bot in 1-1, a black phantom
// of the game's own (Miralda la Negra: m02_00_00_00.msb part c0000_0008, entity 231, CharaInitParam 43, think 832002,
// npcPlayerDrawType 2), with a random class's equipment and a random face, standing in the first courtyard.
// Data (the game's files, read on the user's PC, not invented):
//  - m02_00_00_00.msb: c0000_0008 (part 595, type 2, model c0000, typedata +0x0C NpcParam 43, +0x18 charaInit 43, +0x1C
//    collision 764, entity 231); the 1-1 start (part 759, type 4, entity 999) at 17.55 21.23 -159.31; the courtyard's
//    soldier c2000_0000 at 9.1 21.2 -126.0 on collision 766.
//  - m02_00_00_00.lua: 231 is hidden by InvalidBackRead(231) unless the world tendency is black (QWC 20300) and event 62
//    is not done. So the bot gets a NEW entity id, 1231 (used by no part of the MSB and no line of the map's lua): the
//    script no longer hides it, and the port finds it (FUN_00350930's entity table) for its health bar.
//  - gameparam.parambnd CharaInitParam (paramdef): equip_Wep_Right +60, equip_Subwep_Right +64, equip_Wep_Left +68,
//    equip_Subwep_Left +72, equip_Helm +76, equip_Armer +80, equip_Gaunt +84, equip_Leg +88, npcPlayerFaceGenId +260,
//    npcPlayerThinkId +264 (kept: 832002, the black phantom's AI, already loaded by 1-1 for c0000_0008), npcPlayerType
//    +268, npcPlayerDrawType +269. The starting classes are rows 1000..1009 (think 0: no AI of their own, so only their
//    equipment is copied into row 43). Faces: FaceGenParam rows 3000..3999.
//  - In memory (Ghidra, rando-msb.h NpcParamRow: FUN_006e6080 / FUN_006e8420): the param repository *(eboot+0x2832f50),
//    type t at +t*0x48: count +0x10, resource +0x18, its table *(res+0x38) = the PARAM image (rows u16 +0xA, {id, off,
//    name} from +0x30, its type name at +0xC). CharaInitParam / FaceGenParam are found by that name
//    ("CHARACTER_INIT_PARAM" / "FACE_PARAM_ST"), not by a guessed index.
// What changes: only the bytes of that one part of the MSB as it is read (entity, position, collision) and row 43's
// equipment and face in memory. Nothing of the game's code. Safety net: any check that fails leaves the MSB original.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace PvpBots {
constexpr uint64_t kEb       = 0x900000000ull;
constexpr int32_t  kEntity   = 1231;
constexpr int32_t  kCharaRow = 43;

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PVP_BOTS");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
inline int Count() {
	const char* v = std::getenv("KYTY_PVP_BOTS_N");
	const int   n = v != nullptr ? std::atoi(v) : 1;
	return n < 1 ? 1 : n > 1 ? 1 : n; // one part exists to move: one bot (more need new parts and their Bluepoint visuals)
}
inline bool Ptr(uint64_t p) { return p >= 0x10000ull && p < 0x0000800000000000ull; }

// The PARAM image of a type by its name; 0 if not loaded.
inline uint64_t ParamTable(const char* type_name) {
	const uint64_t repo = *reinterpret_cast<const uint64_t*>(kEb + 0x2832f50);
	if (!Ptr(repo)) return 0;
	for (int t = 0; t < 64; t++) {
		if (*reinterpret_cast<const int32_t*>(repo + 0x10 + t * 0x48) < 1) continue;
		const uint64_t res = *reinterpret_cast<const uint64_t*>(repo + t * 0x48 + 0x18);
		if (!Ptr(res)) continue;
		const uint64_t tab = *reinterpret_cast<const uint64_t*>(res + 0x38);
		if (!Ptr(tab)) continue;
		if (std::strncmp(reinterpret_cast<const char*>(tab + 0xC), type_name, 32) == 0) return tab;
	}
	return 0;
}
inline uint64_t Row(uint64_t tab, int32_t id) {
	const uint16_t n = *reinterpret_cast<const uint16_t*>(tab + 10);
	for (uint32_t r = 0; r < n; r++)
		if (*reinterpret_cast<const int32_t*>(tab + 0x30 + r * 0xc) == id) return tab + *reinterpret_cast<const uint32_t*>(tab + 0x34 + r * 0xc);
	return 0;
}

// Row 43 gets a random starting class's equipment and a random face (the game reads it when it creates the bot).
inline void DressBot() {
	static std::mt19937 rng {std::random_device {}()};
	const uint64_t      ci = ParamTable("CHARACTER_INIT_PARAM");
	if (ci == 0) {
		std::printf("[pvp-bot] CharaInitParam aun no esta en memoria: el bot sale con el equipo de Miralda\n");
		return;
	}
	const uint64_t row = Row(ci, kCharaRow);
	const int      cls = 1000 + static_cast<int>(rng() % 10);
	const uint64_t src = Row(ci, cls);
	if (row == 0 || src == 0) {
		std::printf("[pvp-bot] filas CharaInit %d / %d no encontradas: equipo sin cambiar\n", kCharaRow, cls);
		return;
	}
	const int32_t think = *reinterpret_cast<const int32_t*>(row + 264);
	std::memcpy(reinterpret_cast<void*>(row + 60), reinterpret_cast<const void*>(src + 60), 32); // weapons, shields, armour
	int face = -1;
	if (const uint64_t fg = ParamTable("FACE_PARAM_ST"); fg != 0) {
		std::vector<int32_t> ids;
		const uint16_t       n = *reinterpret_cast<const uint16_t*>(fg + 10);
		for (uint32_t r = 0; r < n; r++) {
			const int32_t id = *reinterpret_cast<const int32_t*>(fg + 0x30 + r * 0xc);
			if (id >= 3000 && id < 4000) ids.push_back(id);
		}
		if (!ids.empty()) face = ids[rng() % ids.size()], *reinterpret_cast<int32_t*>(row + 260) = face;
	}
	static const char* kClases[10] = {"Soldado", "Caballero", "Cazador", "Sacerdote", "Mago", "Errante", "Barbaro", "Ladron", "Caballero del templo", "Realeza"};
	std::printf("[pvp-bot] fila CharaInit %d: equipo de la clase %d (%s: arma %d, escudo %d, armadura %d), cara %d, IA (think) %d\n", kCharaRow, cls,
	            kClases[cls - 1000], *reinterpret_cast<const int32_t*>(row + 60), *reinterpret_cast<const int32_t*>(row + 68),
	            *reinterpret_cast<const int32_t*>(row + 80), face, think);
}

// The MSB as it is read: true when the bot's part was set (bytes changed in place, same size).
inline bool Apply(const std::string& path, std::vector<uint8_t>& b) {
	if (!On()) return false;
	std::string low = path;
	for (auto& c: low) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
	if (low.find("m02_00_00_00.msb") == std::string::npos) return false;
	const auto I32 = [&](size_t o) { int32_t v = 0; if (o + 4 <= b.size()) std::memcpy(&v, b.data() + o, 4); return v; };
	const auto I64 = [&](size_t o) { int64_t v = 0; if (o + 8 <= b.size()) std::memcpy(&v, b.data() + o, 8); return v; };
	// the four tables (rando-msb.h ReadParams): find PARTS_PARAM_ST
	uint64_t off = 0, parts_hdr = 0;
	for (int t = 0; t < 5 && off + 0x18 < b.size(); t++) {
		const int64_t name_off = I64(off + 8);
		const int32_t count    = I32(off + 0x10);
		if (name_off <= 0 || static_cast<uint64_t>(name_off) + 15 > b.size() || count < 1 || count > 100000) break;
		if (std::memcmp(b.data() + name_off, "PARTS_PARAM_ST", 14) == 0) { parts_hdr = off; break; }
		const int64_t next = I64(off + 0x18 + static_cast<uint64_t>(count - 1) * 8);
		if (next <= static_cast<int64_t>(off)) break;
		off = static_cast<uint64_t>(next);
	}
	if (parts_hdr == 0) return std::printf("[pvp-bot] m02_00: tabla de partes no encontrada, MSB original\n"), false;
	const int32_t n = I32(parts_hdr + 0x10) - 1;
	for (int32_t i = 0; i < n; i++) {
		const int64_t p = I64(parts_hdr + 0x18 + static_cast<uint64_t>(i) * 8);
		if (p <= 0 || static_cast<uint64_t>(p) + 0x78 > b.size()) return false;
		const int64_t no = I64(p), eo = I64(p + 0x68), to = I64(p + 0x70);
		if (no <= 0 || eo <= 0 || to <= 0 || static_cast<uint64_t>(p + to + 0x20) > b.size() || static_cast<uint64_t>(p + eo + 4) > b.size()) continue;
		// the name (Shift-JIS / ASCII in this MSB, NUL-terminated)
		static const char kName[] = "c0000_0008";
		if (static_cast<uint64_t>(p + no) + sizeof(kName) > b.size() || std::memcmp(b.data() + p + no, kName, sizeof(kName)) != 0) continue;
		const size_t td = static_cast<size_t>(p + to);
		if (I32(static_cast<size_t>(p) + 8) != 2 || I32(static_cast<size_t>(p + eo)) != 231 || I32(td + 0x18) != kCharaRow) {
			std::printf("[pvp-bot] m02_00: c0000_0008 no es la esperada (tipo %d, entidad %d, charaInit %d), MSB original\n", I32(static_cast<size_t>(p) + 8),
			            I32(static_cast<size_t>(p + eo)), I32(td + 0x18));
			return false;
		}
		const float   pos[3] = {12.0f, 21.2f, -135.0f}; // between the 1-1 start (17.55 21.23 -159.31) and the first soldier
		const int32_t ent = kEntity, coll = 766;          // the courtyard floor (the soldier c2000_0000's)
		std::memcpy(b.data() + p + 0x20, pos, 12);
		// (its rotation, 0 180 0, is kept: it faces the start)
		std::memcpy(b.data() + p + eo, &ent, 4);
		std::memcpy(b.data() + td + 0x1C, &coll, 4);
		std::printf("[pvp-bot] m02_00: parte clonada del fantasma negro c0000_0008 (parte %d) -> entidad %d en %.1f %.1f %.1f, colision %d\n", i, ent,
		            pos[0], pos[1], pos[2], coll);
		DressBot();
		std::fflush(stdout);
		return true;
	}
	std::printf("[pvp-bot] m02_00: c0000_0008 no encontrada, MSB original\n");
	std::fflush(stdout);
	return false;
}
} // namespace PvpBots
