// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (pvp-bots1) available by default (KYTY_PVP_BOTS=0 off); acts only during a Bot aleatorio run (g_run, pvp-bots14): a hostile bot in 1-1, a black phantom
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
#include "local/juego-fs.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <random>
#include <string>
#include <vector>

namespace PvpBots {
constexpr uint64_t kEb       = 0x900000000ull;
constexpr int32_t  kEntity   = 231; // (pvp-bots2) her own (1231 was not enough: see ApplyScript)
constexpr int32_t  kCharaRow = 43;
// (pvp-bots8) The game's own black phantoms used as bots (the game's files: MSB parts, CharaInit rows, map scripts):
//  1-1 m02_00 c0000_0008 entity 231 CharaInit 43 (Miralda la Negra; hidden unless black tendency: QWC 20300, event 62)
//  3-1 m04_00 c0000_0006 entity 550 CharaInit 61 (the black phantom before the association; hidden once killed: 195)
//  4-1 m03_01 c0000_0006 entity 420 CharaInit 45 (Satsuki la Negra; hidden unless QWC 30120 and alive: 711)
// Each spot: about 5 m from its map's start (the player part with entity 999): 1-1 start 17.55 21.23 -159.31, 3-1 start
// 0.38 0.06 -9.24 (yaw 0), 4-1 start 7.97 94.04 -284.70 (yaw 5); the script lines that hide each one become "always".
struct Spec {
	const char* map;    // MSB file name
	const char* part;   // its part
	int32_t     ent, row;
	float       pos[3];
	int         area, block;
	const char* world;
	const char* anchor;      // the script line that hides it
	const char* tests[2];    // the tests before it (made always-false / always-true)
	const char* reps[2];
	int32_t     ev   = 999;  // (pvp-bots11) the archstone spot (gBPWarpSpots mEventId: the MSB player part with that entity)
	uint32_t    need = 0;    // (pvp-bots11) the boss flag that opens that archstone (BossRush::kBosses; 0: the world's first)
	const char* far_find = nullptr, *far_rep = nullptr; // (pvp-bots11) one more line anywhere in the script (unique)
};
// (pvp-bots11) EVERY ARCHSTONE where the game's files give a black phantom to reuse (gBPWarpSpots in global_event.lua:
// X-1 = mEventId 999, then one spot per boss: 998/997/996 in the map of that section; the arrival = the MSB player part
// (type 4) with that entity). Only black phantoms (c0000 parts whose NpcParam talk id is 0, hidden by the map's lua only
// when killed / by tendency); friendly NPCs (talk id != 0: Ostrava, Biorr, ...) are never used. Spots: on the floor of
// parts of the same height around the arrival, on the far side of the archstone object (o0300/o0400), +0.2 m.
//  1-2 m02_00 998 (17.50 30.46 5.90; archstone 17.5 6.95; bridge floor 30.46: soldiers c5000_0026..34 at z 3.26 and
//      -3.47, the dragon c5001): Miralda (231 / 43) at 16.5 30.66 0.5. Opens with the Phalanx (4096).
//  2-3 m06_01 997 (139.53 -83.00 -81.45; archstone 138.73 -79.64; c4050_0000 at 138.61 -83.45 -74.78): the barbarian
//      black phantom c0000_0005 (500 / CharaInit 63; lua: InvalidCharactor only once killed, event 800) at 140.0 -83.1
//      -76.5. Opens with the Flamelurker (6272).
//  4-2 m03_01 997 (-6.20 80.05 -463.92; archstone -6.25 -465.23; floor o3160_1000..1004 at 79.99, x -9..-2 z -465..-451):
//      Satsuki (420 / 45) at -5.5 80.2 -458.5. Opens with the Adjudicator (4756).
//  4-3 m03_02 996 (-5.62 5.43 -435.22; archstone -5.05 -433.31; o3200_2002 / o3522_2000 at -4.85 5.37 -439.53): the
//      black phantom of the skill shop NPC c0000_0003 (355 / CharaInit 8; lua: InvalidBackRead once he is saved, event
//      1250; its logic off until region 1143: "proxy:EnableLogic(355,false);" made true) at -5.3 5.6 -438.0. Opens with
//      the Old Hero (4895).
//  5-3 m05_01 997 (96.70 -28.93 -462.06; archstone 95.67 -464.07; o5993_1003 106.1 -28.02 -461.72): the "meat grill"
//      black phantom c0000_0002 (470 / CharaInit 62; lua: InvalidCharactor only once killed, event 842) at 100.5 -28.4
//      -461.9. Opens with the Dirty Colossus (5770).
// Left out (checked in the MSB and the lua): 1-3 m02_01, 1-4 m02_02, 3-2/3-3 m04_01, 5-1/5-2 m05_00: no black phantom
// in that map (only friendly NPCs or none); 2-1/2-2 m06_00: its only c0000 without talk (664, NpcParam 211000) is a
// scripted body the lua keeps without logic, gravity or drawing, not a phantom.
// (pvp-bots13) Latria 3-1 (m04_00, entity 550) removed: log 20261204-053416-945 (12c4e93), warped + ACTIVADO and
// re-activated 8 times, it never moved nor lost HP (QUIETO 0.00 m, 8/8). Its Lua (m04_00_00_00.lua) only arms
// OnCharacterDead(195, 550) / AddCorpseEvent(15500, 550): no proven cause found, so the site is out.
constexpr Spec kSpecs[] = {
    {"m02_00_00_00", "c0000_0008", 231, 43, {14.5f, 21.23f, -155.0f}, 2, 0, "Boletaria 1-1", "InvalidBackRead( proxy, 231 );",
     {"proxy:IsCompleteEvent(62) == true", "proxy:IsSuccessQWC(20300) == false"}, {"false", "false"}},
    {"m03_01_00_00", "c0000_0006", 420, 45, {7.6f, 94.3f, -289.7f}, 3, 1, "Santuario de las Tormentas 4-1", "InvalidBackRead(proxy, 420);",
     {"proxy:IsCompleteEvent(711) == false", "proxy:IsSuccessQWC(30120) == true"}, {"true", "true"}},
    {"m02_00_00_00", "c0000_0008", 231, 43, {16.5f, 30.66f, 0.5f}, 2, 0, "Boletaria 1-2", "InvalidBackRead( proxy, 231 );",
     {"proxy:IsCompleteEvent(62) == true", "proxy:IsSuccessQWC(20300) == false"}, {"false", "false"}, 998, 4096},
    {"m06_01_00_00", "c0000_0005", 500, 63, {140.0f, -83.1f, -76.5f}, 6, 1, "Colmillo de Piedra 2-3", "InvalidCharactor( proxy, 500 );",
     {"proxy:IsCompleteEvent( 800 ) == false", nullptr}, {"true", nullptr}, 997, 6272},
    {"m03_01_00_00", "c0000_0006", 420, 45, {-5.5f, 80.2f, -458.5f}, 3, 1, "Santuario de las Tormentas 4-2", "InvalidBackRead(proxy, 420);",
     {"proxy:IsCompleteEvent(711) == false", "proxy:IsSuccessQWC(30120) == true"}, {"true", "true"}, 997, 4756},
    {"m03_02_00_00", "c0000_0003", 355, 8, {-5.3f, 5.6f, -438.0f}, 3, 2, "Santuario de las Tormentas 4-3", "InvalidBackRead(proxy,355);",
     {"proxy:IsCompleteEvent(1250) == false", nullptr}, {"true", nullptr}, 996, 4895, "proxy:EnableLogic(355,false);", "proxy:EnableLogic(355,true);"},
    {"m05_01_00_00", "c0000_0002", 470, 62, {100.5f, -28.4f, -461.9f}, 5, 1, "Valle de la Corrupcion 5-3", "InvalidCharactor(proxy,470 );",
     {"proxy:IsCompleteEvent( 842 ) == false", nullptr}, {"true", nullptr}, 997, 5770},
};
constexpr int kSpecCount = static_cast<int>(sizeof(kSpecs) / sizeof(kSpecs[0]));
// (pvp-sitio1) OPEN SITES: after the archstone warp the player is moved to an open place of the same map chosen at random
// and the bot is put 4.5 m from him, both facing each other (ds-pvp.inc Pvp::SitioAbierto). KYTY_PVP_SITIO_ABIERTO=0:
// the old way (the bot about 5 m from the archstone arrival). Data: the game's MSBs (dvdroot/map/mapstudio), read with
// the same layout as rando-msb.h: candidates = enemy parts (type 2, model c2xxx/c3xxx/c4xxx) with a valid collision
// (CollOk: typedata +0x1C names a type-5 part) and no boss part (c5xxx/c6xxx) within 40 m; scored by openness: sectors
// (of 8 around) holding parts of types 1/2/4 at 4..20 m and the same height (|dy| < 0.8 m), their count, minus objects
// (type 1) within 3.5 m and parts 2.5..8 m above within 4 m (a roof / ledge). The best ones, >= 15 m apart. The bot's
// spot: 4.5 m from the site toward the nearest same-height part at >= 4.5 m ("toward"), i.e. between two floor points of
// that height (its y interpolated). Both raised 0.2 m (as kSpecs). The player's spot is the enemy's own spot: that enemy
// stands there when the map loads (accepted: the site is open, not empty).
//  m03_02 (4-3): left out: its 8 Storm King parts c5031_0000..7 (collision -1) cover the whole beach (every candidate
//  within 40 m), the c3071 rays' beach at y -6 is his arena.
struct OpenSite {
	const char* map;    // MSB file name (kSpecs::map)
	const char* part;   // the enemy part whose spot it is
	const char* toward; // the part the bot's spot is taken toward
	float       player[3], bot[3];
};
constexpr OpenSite kOpenSites[] = {
    {"m02_00_00_00", "c2000_0050", "o2400_0009", {-36.95f, 51.40f, 20.70f}, {-41.27f, 51.36f, 21.95f}},       // part 640, coll h0023B0, toward at 5.0 m; 15 parts / 6 sectors
    {"m02_00_00_00", "c2010_0010", "o2402_0040", {-106.63f, 67.96f, -55.96f}, {-103.49f, 67.51f, -52.73f}},   // part 671, coll h0012B0, 4.8 m; 13 / 5
    {"m02_00_00_00", "c2010_0020", "c2010_0017", {-43.00f, 59.40f, -18.00f}, {-45.26f, 59.52f, -21.89f}},     // part 678, coll h0021B0, 10.4 m; 19 / 4
    {"m02_00_00_00", "c2010_0005", "o2401_0003", {-61.29f, 36.04f, -62.02f}, {-63.27f, 36.02f, -66.06f}},     // part 666, coll h0010B0, 8.4 m; 12 / 5
    {"m03_01_00_00", "c4021_0004", "o3440_1007", {-26.37f, 105.54f, -369.00f}, {-30.53f, 105.60f, -367.29f}}, // part 448, coll h0001B1, 4.6 m; 22 / 6
    {"m03_01_00_00", "c4021_0014", "o3471_1006", {4.37f, 114.58f, -401.15f}, {2.46f, 114.81f, -405.22f}},     // part 458, coll h0011B1, 4.8 m; 14 / 3
    {"m03_01_00_00", "c4021_0015", "o3432_1015", {26.10f, 105.53f, -406.00f}, {26.37f, 105.58f, -410.49f}},   // part 459, coll h0025B1, 5.4 m; 19 / 3
    {"m05_01_00_00", "c3080_0031", "c3080_0030", {201.27f, -29.84f, -141.42f}, {200.52f, -29.84f, -136.99f}}, // part 763, coll h0010B1, 6.1 m; 38 / 8
    {"m05_01_00_00", "c3070_0014", "c3070_0013", {210.14f, -28.96f, -300.07f}, {205.65f, -28.98f, -299.79f}}, // part 683, coll h0020B1, 6.9 m; 28 / 7
    {"m05_01_00_00", "c3080_0005", "o5700_1040", {144.83f, -29.84f, -152.92f}, {147.77f, -29.27f, -156.32f}}, // part 737, coll h0008B1, 5.5 m; 36 / 7
    {"m05_01_00_00", "c3080_0009", "o5164_1010", {223.73f, -29.84f, -86.85f}, {225.34f, -29.87f, -82.65f}},   // part 741, coll h0011B1, 5.1 m; 19 / 7
    {"m06_01_00_00", "c3100_0005", "c3133_0005", {310.09f, -74.09f, -26.80f}, {311.68f, -74.22f, -31.01f}},   // part 754, coll h0010B1, 4.6 m; 45 / 7
    {"m06_01_00_00", "c3100_0002", "c3100_0003", {122.66f, -83.30f, 28.21f}, {126.55f, -83.30f, 25.95f}},     // part 751, coll h1506B1, 4.7 m; 16 / 5
    {"m06_01_00_00", "c2110_0028", "c2110_0029", {155.03f, 0.00f, 58.93f}, {158.33f, 0.00f, 61.99f}},         // part 739, coll h0005B1, 4.7 m; 11 / 5
    {"m06_01_00_00", "c3130_0006", "o6272_1100", {227.32f, -79.30f, 80.89f}, {226.74f, -79.20f, 76.43f}},     // part 788, coll h0015B1, 4.8 m; 74 / 7
};
constexpr int kOpenSiteCount = static_cast<int>(sizeof(kOpenSites) / sizeof(kOpenSites[0]));
inline std::atomic<int> g_open_site {-1}; // the site in use (-1: none, the bot goes to its kSpecs spot)
inline std::atomic<int> g_open_gen {0};   // bumped at each new site (the bot's warp counter restarts)
inline bool SitioAbiertoOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_PVP_SITIO_ABIERTO"); return v == nullptr || v[0] != '0'; }();
	return on;
}
// (pvp-bots11) The spot the chain travels to (index into kSpecs; -1: none). Two spots can share a map (1-1 / 1-2,
// 4-1 / 4-2): the MSB part is placed at this one's spot when its map loads, and the bar finds this one.
inline std::atomic<int> g_target {-1};
inline const Spec* SpecFor(int area, int block) {
	if (const int t = g_target.load(); t >= 0 && t < kSpecCount && kSpecs[t].area == area && kSpecs[t].block == block) return &kSpecs[t];
	for (const auto& sp: kSpecs)
		if (sp.area == area && sp.block == block) return &sp;
	return nullptr;
}

// (pvp-bots14) Available by default (KYTY_PVP_BOTS=0 turns the feature off). Nothing of the game is touched unless a
// Bot aleatorio run is active (g_run: set by Cadena::Start, cleared when the run ends or is abandoned), so a normal
// playthrough loads the original MSBs / scripts / params and no hook acts.
inline bool Available() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PVP_BOTS");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}
inline std::atomic<bool> g_run {false};
inline bool On() { return Available() && g_run.load(); }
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

// (pvp-bots10) The chain's strength: victories so far (Cadena sets it before each travel). Bot N+1 = +9 % per victory
// of toughness (pvp-bots12: damage taken / factor, inmortal hook; its HP is never written) and of attack stats (CharaInit baseStr/Dex/Mag/Fai +12/+16/+20/+24, from which
// the game computes an NPC player's attack rating), at most x2. Victory 0 = the bot as it was (factor 1).
inline std::atomic<int> g_level {0};
inline std::atomic<int> g_arch {-1}; // (pvp-bots17) the last bot's archetype (log)
inline const char* ArchName(int a) { static const char* n[5] = {"fuerza", "destreza", "magia", "fe", "mixto"}; return a >= 0 && a < 5 ? n[a] : "?"; }
inline float Strength() { return std::min(1.0f + 0.09f * static_cast<float>(std::max(g_level.load(), 0)), 2.0f); }
// (pvp-bots10) What DressBot chose, read by the bar (ds-pvp.inc): the sex (1 = male, see below) for the name.
inline std::atomic<int> g_sex {1};

// Row 43 gets a random starting class's equipment and a random face (the game reads it when it creates the bot).
// (pvp-bots8) Row `row` of CharaInitParam: a class's equipment not used by the last bots (all 10 before repeating), and
// its own face (npcPlayerFaceGenId +260, the row the game gives this phantom) made new: FaceGenParam (paramdef:
// faceGeoData00..49 +0..49, faceTexData00..49 +50..99, hairStyle +100, hairColor_Base +101, hairColor_R/G/B +102..104;
// rows of 128 bytes) — geometry and texture bytes drawn around a random existing face (+-48), hair style and base colour
// from another existing face, hair colour random.
// (pvp-bots10) SEX AND VOICE. Ghidra 01.007.000: FUN_00447a20 reads CharaInit +0x10e (npcPlayerSex) and stores
// (sex == 1) in chr +0xba / +0xbb; chr +0xba == 1 picks the "_m_" body parts (FUN_00089160: hd_m_/bd_m_/am_m_/lg_m_ vs
// _f_; FUN_000bdc70: Tex_InvIcon_*_m_* vs _f_), so 1 = male, 0 = female (the game's rows agree: 43 Miralda 0, 45 Satsuki
// 1). The voice is NOT in any param (CharaInit/NpcParam/FaceGen have no voice field): Bluepoint's own instance of each
// phantom (scripts/worlds/<map>/_cmn/<map>_legacy_instances.cgpr: c0000_0008_blackphantom_miralda,
// c0000_0006_blackphantom_crossbow, c0000_0006_satsuki_blackphantom) carries it, with the avatar banks vo_avt01/04/09/
// 12/18/19 that every map loads (property key "Player_VoiceType", hashed by FUN_00dd4690). So the bot keeps its row's
// own sex (the one its voice was recorded for): voice and body always match. Variety comes from the world (1-1 and 3-1
// female voices, 4-1 male), the class, the face and the name.
// (pvp-bots10) SPELLS AND ITEMS. The whole class loadout is copied (equipment +60..+91, arrows/bolts +92..+107, rings
// +108..+127, skills/spells +128..+167, items +180..+259), and the AI (npcPlayerThinkId +264) follows it. The game's AI
// battle scripts (script/mXX.luabnd ai/out/<goal>_battle.lua; NpcThinkParam logicId 10000, battleGoalID = row): only
// the goals loaded by that area's luabnd can be used:
//   area 2 (1-1): 832000 (Miralda) melee only; 821000 casts (Magic_Comb, NPC_ATK_MagicR, catalyst in the right hand:
//                 CharaInit 26 Wep_Right 90000)
//   area 3 (4-1): 830000 (Satsuki) melee + GOAL_COMMON_UseItem at >= 10 m; 814000 casts (ChangeEquipMagic,
//                 NPC_ATK_Magic, talisman in the left hand: CharaInit 12 Wep_Left 90400) and heals itself
//   area 4 (3-1): 836000 melee; 817000 casts 70 % (Magic_Attack / Magic_Comb, ChangeEquipMagic(0..3), NPC_ATK_MagicR,
//                 catalyst right: CharaInit 22 Wep_Right 90000) and uses items (MP potion 1006 x99 in item_01)
// A class with spells and a catalyst/talisman (Temple Knight/Priest 1003/1008: talisman 90400 + 2010/2011; Magician
// 1004: catalyst 90000 + 1001 Soul Arrow/1015; Royalty 1009: catalyst 90100 + 1000) gets its area's caster goal, the
// catalyst moved to the hand that goal casts with, and extra offensive spells (Soul Arrow 1001, Firebolt 1002, Poison
// Cloud 1007, Fireball 1009, Soul Ray 1011, Homing 1018 for catalysts; God's Wrath 2001, Heal 2011 for talismans) plus
// MP potions in item_01. Melee classes keep their own goal and get a throwable in item_01 (Throwing knife 1012, Poison
// knife 1013 or Firebomb 1014: EquipParamGoods).
// (pvp-bots15) One generator for every bot choice, seeded per run AND per bot: random_device mixed with the steady
// clock, a run counter and an address (ASLR), so no two runs or bots share a seed. Seed() returns the bot's seed (log).
inline std::mt19937_64& RngRaw() {
	static std::mt19937_64 r;
	return r;
}
inline uint64_t         Reseed();
inline std::mt19937_64& Rng() {
	static std::mt19937_64& r = RngRaw();
	static const bool      seeded = (Reseed(), true); // (pvp-sitio2) never the default seed 5489 (the sala's first site was
	(void)seeded;                                       // picked before any Reseed: the same site every boot)
	return r;
}
inline uint64_t Reseed() {
	std::mt19937_64& r = RngRaw();
	static std::atomic<uint64_t> counter {0};
	std::random_device rd;
	const uint64_t t = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
	const uint64_t c = counter.fetch_add(1) + 1;
	std::seed_seq  sq {rd(), rd(), rd(), rd(), static_cast<uint32_t>(t), static_cast<uint32_t>(t >> 32u), static_cast<uint32_t>(c),
                      static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&counter))};
	uint32_t       v[2];
	sq.generate(v, v + 2);
	const uint64_t seed = (static_cast<uint64_t>(v[0]) << 32u) | v[1];
	r.seed(seed);
	return seed;
}
// (pvp-sitio2) A random open site of this map, from a bag: no site repeats until every site of the map was used
// (then the bag refills, never starting with the last one). -1: none.
inline int PickOpenSite(const char* map) {
	static int              last = -1;
	static std::vector<int> used;
	std::vector<int>        all, c;
	for (int i = 0; i < kOpenSiteCount; i++)
		if (std::strcmp(kOpenSites[i].map, map) == 0) all.push_back(i);
	if (all.empty()) return -1;
	for (int i: all)
		if (std::find(used.begin(), used.end(), i) == used.end()) c.push_back(i);
	if (c.empty()) {
		for (int i: all) used.erase(std::remove(used.begin(), used.end(), i), used.end());
		for (int i: all)
			if (i != last || all.size() == 1) c.push_back(i);
	}
	last = c[std::uniform_int_distribution<size_t>(0, c.size() - 1)(Rng())];
	used.push_back(last);
	return last;
}
// (pvp-sitio2) The bot is placed from the player's REAL position (read after his warp), not from the site's stored
// spot: 4.5 m along a direction, his height + 0.2 m. Direction k: 0 = toward the site's "toward" part (a same-height
// floor point of the MSB), 1 = the player's facing, then +-45, +-90, +-135, 180 deg from that facing. A spot counts
// as valid when, 2 s after the game's warp, the bot stands 3..6.5 m from the player and within 1.5 m of his height
// (on floor, not fallen / pushed into a wall); else the next direction.
constexpr int   kNearDirs = 9;
constexpr float kNearDist = 4.5f;
inline void NearSpot(const float me[3], float face_yaw, const OpenSite* os, int k, float out[3]) {
	float a = face_yaw;
	if (k == 0 && os != nullptr) a = std::atan2(os->bot[0] - os->player[0], os->bot[2] - os->player[2]);
	else if (k >= 2) {
		static constexpr float kOff[] = {0.785f, -0.785f, 1.571f, -1.571f, 2.356f, -2.356f, 3.1416f};
		a = face_yaw + kOff[std::min(k - 2, 6)];
	}
	out[0] = me[0] + kNearDist * std::sin(a), out[1] = me[1] + 0.2f, out[2] = me[2] + kNearDist * std::cos(a);
}
struct Orig {
	int32_t stats[4], think, w[4];
	uint8_t sex;
};
inline void DressBot(int32_t row_id, const char* who) {
	const uint64_t seed = Reseed();
	auto&          rng  = Rng();
	static std::vector<int> used; // classes of the last bots
	const uint64_t      ci = ParamTable("CHARACTER_INIT_PARAM");
	if (ci == 0) {
		std::printf("[pvp-bot] CharaInitParam aun no esta en memoria: el bot sale con su equipo original\n");
		return;
	}
	const uint64_t row = Row(ci, row_id);
	static int last_cls = 0;
	if (used.size() >= 10) used.clear();
	// (pvp-bots17) ARCHETYPE first (never the last bot's): it picks the class (its spells/AI), the weapons, the shield and
	// how the base stats (CharaInit +12..+24 baseStr/Dex/Mag/Fai, from which the game computes the NPC player's attack
	// rating) are spread. Classes (rows 1000..1009): 0 Soldado 1 Caballero 2 Cazador 3 Sacerdote 4 Mago 5 Errante
	// 6 Barbaro 7 Ladron 8 Caballero del templo 9 Realeza.
	static int last_arch = -1;
	int        arch      = static_cast<int>(rng() % 5);
	if (arch == last_arch) arch = (arch + 1 + static_cast<int>(rng() % 4)) % 5;
	last_arch = arch;
	g_arch    = arch;
	static const std::vector<int> kArchCls[5] = {{1000, 1001, 1006}, {1002, 1005, 1007}, {1004, 1009}, {1003, 1008}, {1000, 1001, 1002, 1005, 1006, 1007}};
	const auto&                   pool_cls = kArchCls[arch];
	int                           cls      = 0;
	for (int t = 0; t < 32; t++) {
		cls = pool_cls[rng() % pool_cls.size()];
		if (cls != last_cls && (std::find(used.begin(), used.end(), cls) == used.end() || t > 16)) break;
	}
	last_cls = cls;
	used.push_back(cls);
	const uint64_t src = Row(ci, cls);
	if (row == 0 || src == 0) {
		std::printf("[pvp-bot] filas CharaInit %d / %d no encontradas: equipo sin cambiar\n", row_id, cls);
		return;
	}
	static std::map<int32_t, Orig> orig; // the row as the game has it (first seen)
	if (orig.count(row_id) == 0) {
		Orig o {};
		for (int k = 0; k < 4; k++) o.stats[k] = *reinterpret_cast<const int32_t*>(row + 12 + k * 4);
		o.think = *reinterpret_cast<const int32_t*>(row + 264);
		o.sex   = *reinterpret_cast<const uint8_t*>(row + 270);
		orig[row_id] = o;
	}
	const Orig& og = orig[row_id];
	auto        W  = [&](int off) -> int32_t& { return *reinterpret_cast<int32_t*>(row + off); };
	std::memcpy(reinterpret_cast<void*>(row + 60), reinterpret_cast<const void*>(src + 60), 108);  // equipment .. spells (+60..+167)
	std::memcpy(reinterpret_cast<void*>(row + 180), reinterpret_cast<const void*>(src + 180), 80); // items (+180..+259)
	// (pvp-bots15) not the class's fixed set: each armour piece (+76 head, +80 body, +84 arms, +88 legs) from a random
	// class, and a melee class's left hand (+68 shield) from another melee class, so two bots of one class still differ.
	int armour_from[4];
	// (pvp-bots17) a WHOLE set of one class of the archetype (a mage in a mage's robes, a strength bot in heavy armour),
	// never loose pieces of different sets. The sex variant (_m_/_f_ parts) is chosen by the game itself from chr +0xba
	// (FUN_00089160), so the same armour ids fit both sexes.
	const int set_cls = pool_cls[rng() % pool_cls.size()];
	for (int k = 0; k < 4; k++) {
		armour_from[k] = set_cls;
		if (const uint64_t a = Row(ci, armour_from[k]); a != 0) W(76 + k * 4) = *reinterpret_cast<const int32_t*>(a + 76 + k * 4);
	}
	if (!(W(68) >= 90000 && W(68) < 91000) && !(W(60) >= 90000 && W(60) < 91000)) {
		const int o = 1000 + static_cast<int>(rng() % 10);
		if (const uint64_t a = Row(ci, o); a != 0) {
			const int32_t l = *reinterpret_cast<const int32_t*>(a + 68);
			if (l > 0 && !(l >= 90000 && l < 91000)) W(68) = l;
		}
	}
	// (pvp-bots16) a melee bot's right-hand weapon from any melee class (not a catalyst/talisman), so the 1-1 bot is not
	// always the axe woman: weapon, armour, shield, class and sex are all drawn per bot.
	auto IsCat = [](int32_t w) { return w >= 90000 && w < 91000; };
	int  weapon_from = cls;
	if (!IsCat(W(60)) && !IsCat(W(68))) {
		for (int t = 0; t < 10; t++) {
			const int o = 1000 + static_cast<int>(rng() % 10);
			if (const uint64_t a = Row(ci, o); a != 0) {
				const int32_t r = *reinterpret_cast<const int32_t*>(a + 60), l = *reinterpret_cast<const int32_t*>(a + 68);
				if (r > 0 && !IsCat(r) && !IsCat(l)) {
					W(60) = r, weapon_from = o;
					break;
				}
			}
		}
	}
	// (pvp-bots17) weapons coherent with the archetype (EquipParamWeapon ids of the game's own gift table,
	// ds-regalos-tabla.inc): melee archetypes draw the right hand (and left hand) from their pool; casters keep their
	// class catalyst/talisman and get a sidearm of their school in the right/left slot the goal does not cast with.
	{
		static const std::vector<int32_t> kStr = {50000, 50200, 50300, 50400, 60000, 60100, 60200, 60300, 20500, 20600, 80100, 80200, 60600};
		static const std::vector<int32_t> kDex = {30000, 30100, 30300, 40000, 40100, 40200, 40300, 40400, 100100, 70000, 10200, 10000};
		static const std::vector<int32_t> kMix = {20100, 20200, 20400, 21300, 20300, 70100, 50000, 80000, 60100, 20000};
		static const std::vector<int32_t> kShield = {150000, 150100, 150200, 150300, 150500, 150800, 150900, 151000, 151300, 151400, 151500};
		static const std::vector<int32_t> kOff = {10100, 10000, 10200, 100000};
		static const std::vector<int32_t> kSide = {10000, 20000, 30000, 60000, 60100, 70000};
		auto Pick = [&](const std::vector<int32_t>& v) { return v[rng() % v.size()]; };
		auto Cat  = [](int32_t w) { return w >= 90000 && w < 91000; };
		if (arch == 0 || arch == 1 || arch == 4) {
			W(60) = Pick(arch == 0 ? kStr : arch == 1 ? kDex : kMix);
			W(68) = arch == 1 && rng() % 2 ? Pick(kOff) : Pick(kShield);
			if (W(64) > 0 && Cat(W(64))) W(64) = -1;
			if (W(72) > 0 && Cat(W(72))) W(72) = -1;
			weapon_from = 0;
		} else {
			for (int s2: {60, 68})
				if (!Cat(W(s2))) W(s2) = s2 == 60 ? Pick(kSide) : (rng() % 2 ? Pick(kShield) : W(s2));
		}
	}
	// the catalyst / talisman of the class (weapons 90000..90999), if any
	int cat_slot = -1;
	for (int k = 0; k < 4; k++)
		if (W(60 + k * 4) >= 90000 && W(60 + k * 4) < 91000) cat_slot = k;
	const bool talisman = cat_slot >= 0 && W(60 + cat_slot * 4) >= 90400;
	int        area     = 0;
	for (const auto& sp: kSpecs)
		if (sp.row == row_id) area = sp.area;
	int32_t     think = og.think;
	const char* style = "cuerpo a cuerpo";
	if (cat_slot >= 0) {
		// (pvp-bots11) area 5 (m05.luabnd): 820000 (ChangeEquipMagic, NPC_ATK_Magic: left hand); area 6 (m06.luabnd): 815000
		// (ChangeEquipMagic, NPC_ATK_Magic, Magic_Comb_Cure: left hand). NpcThinkParam rows 815000/820000: logicId 10000,
		// battleGoalID = the row, as 814000/817000/821000.
		const int32_t goal = area == 2 ? 821000 : area == 3 ? 814000 : area == 4 ? 817000 : area == 5 ? 820000 : area == 6 ? 815000 : 0;
		if (goal != 0) {
			think          = goal;
			const int hand = area == 3 || area == 5 || area == 6 ? 2 : 0; // NPC_ATK_Magic casts with the left hand, NPC_ATK_MagicR with the right
			std::swap(W(60 + hand * 4), W(60 + cat_slot * 4));
			// spells: the class's, then extra ones of its school, without repeats (7 slots +140..+164)
			static const int32_t kMag[] = {1001, 1002, 1007, 1009, 1011, 1018}, kMir[] = {2001, 2011};
			std::vector<int32_t> sp;
			for (int k = 0; k < 7; k++)
				if (W(140 + k * 4) > 0) sp.push_back(W(140 + k * 4));
			const int32_t* pool = talisman ? kMir : kMag;
			const int      np   = talisman ? 2 : 6;
			for (int tries = 0; tries < 12 && sp.size() < 4; tries++) {
				const int32_t s = pool[rng() % np];
				if (std::find(sp.begin(), sp.end(), s) == sp.end()) sp.push_back(s);
			}
			for (int k = 0; k < 7; k++) W(140 + k * 4) = k < static_cast<int>(sp.size()) ? sp[k] : -1;
			W(180) = 1006, W(184) = 20; // MP potions (the casters' own item: CharaInit 22/26 item_01 1006)
			style  = talisman ? "milagros" : "hechizos";
		}
	}
	if (cat_slot < 0 || think == og.think) { // melee: a throwable first
		static const int32_t kThrow[] = {1012, 1013, 1014};
		W(180) = kThrow[rng() % 3], W(184) = 10;
	}
	W(264) = think;
	// (pvp-bots16) the sex drawn per bot (CharaInit +0x10e, read by FUN_00447a20 into chr +0xba/+0xbb: body parts _m_/_f_).
	// The voice stays the phantom instance's (Player_VoiceType, not a param), so a bot of the other sex may speak with it.
	// Never the same bot twice in a row: same class+weapon+sex as the last one flips the sex.
	static uint64_t last_sig = 0;
	uint8_t         sex      = static_cast<uint8_t>(rng() & 1u);
	if ((static_cast<uint64_t>(cls) << 40u | static_cast<uint64_t>(static_cast<uint32_t>(W(60))) << 8u | sex) == last_sig) sex ^= 1u;
	last_sig = static_cast<uint64_t>(cls) << 40u | static_cast<uint64_t>(static_cast<uint32_t>(W(60))) << 8u | sex;
	*reinterpret_cast<uint8_t*>(row + 270) = sex;
	g_sex = sex;
	const float k = Strength();
	// (pvp-bots17) the row's own total of base stats, spread by the archetype's weights (+-25 % per stat), then x Strength
	{
		static const float kW[5][4] = {{0.45f, 0.25f, 0.12f, 0.18f}, {0.25f, 0.45f, 0.12f, 0.18f}, {0.15f, 0.20f, 0.50f, 0.15f}, {0.22f, 0.15f, 0.13f, 0.50f}, {0.30f, 0.30f, 0.20f, 0.20f}};
		float total = 0;
		for (int i = 0; i < 4; i++) total += static_cast<float>(std::max(og.stats[i], 1));
		total *= 0.85f + static_cast<float>(rng() % 31) / 100.0f; // 85..115 %
		for (int i = 0; i < 4; i++) {
			const float j = 0.75f + static_cast<float>(rng() % 51) / 100.0f;
			W(12 + i * 4) = std::max<int32_t>(1, static_cast<int32_t>(std::lround(total * kW[arch][i] * j * k)));
		}
	}
	static std::map<int32_t, int32_t> own_face; // the row's own face id (kept: the first one seen)
	if (own_face.count(row_id) == 0) own_face[row_id] = *reinterpret_cast<const int32_t*>(row + 260);
	const int32_t face = own_face[row_id];
	char          desc[160] = "sin cambios";
	if (const uint64_t fg = ParamTable("FACE_PARAM_ST"); fg != 0 && face > 0) {
		std::vector<uint64_t> faces;
		const uint16_t        n = *reinterpret_cast<const uint16_t*>(fg + 10);
		for (uint32_t r = 0; r < n; r++) {
			const int32_t id = *reinterpret_cast<const int32_t*>(fg + 0x30 + r * 0xc);
			if (id >= 3000 && id < 4000) faces.push_back(fg + *reinterpret_cast<const uint32_t*>(fg + 0x34 + r * 0xc));
		}
		const uint64_t mine = Row(fg, face);
		if (mine != 0 && faces.size() >= 2) {
			const uint64_t base = faces[rng() % faces.size()], hair = faces[rng() % faces.size()];
			uint8_t        out[105];
			std::memcpy(out, reinterpret_cast<const void*>(base), 100);
			for (int q = 0; q < 100; q++) out[q] = static_cast<uint8_t>(std::clamp(static_cast<int>(out[q]) + static_cast<int>(rng() % 97) - 48, 0, 255));
			out[100] = *reinterpret_cast<const uint8_t*>(hair + 100);
			out[101] = *reinterpret_cast<const uint8_t*>(hair + 101);
			out[102] = static_cast<uint8_t>(rng() % 256), out[103] = static_cast<uint8_t>(rng() % 256), out[104] = static_cast<uint8_t>(rng() % 256);
			std::memcpy(reinterpret_cast<void*>(mine), out, sizeof(out));
			std::snprintf(desc, sizeof(desc), "cara %d nueva (geo0 %u, tex0 %u), pelo %u color base %u RGB %u/%u/%u", face, out[0], out[50], out[100], out[101], out[102],
			              out[103], out[104]);
		}
	}
	static const char* kClases[10] = {"Soldado", "Caballero", "Cazador", "Sacerdote", "Mago", "Errante", "Barbaro", "Ladron", "Caballero del templo", "Realeza"};
	std::printf("[pvp-bot] semilla %016llx: arma derecha de la clase %d, armadura de las clases %d/%d/%d/%d (casco %d, cuerpo %d, brazos %d, piernas %d)\n", static_cast<unsigned long long>(seed), weapon_from,
	            armour_from[0], armour_from[1], armour_from[2], armour_from[3], W(76), W(80), W(84), W(88));
	std::printf("[pvp-bot] %s: arquetipo %s, fila CharaInit %d con la clase %d (%s: arma %d, izq %d, armadura %d), %s (IA %d), hechizos %d %d %d %d, objeto %d, sexo %s, "
	            "fuerza x%.2f (victorias %d: fue/des/mag/fe %d/%d/%d/%d), %s\n",
	            who, ArchName(arch), row_id, cls, kClases[cls - 1000], W(60), W(68), W(80), style, think, W(140), W(144), W(148), W(152), W(180), sex ? "hombre" : "mujer", k,
	            g_level.load(), W(12), W(16), W(20), W(24), desc);
}

// (pvp-bots10) The bot's name: a first name of its sex and an epithet that agrees with it ("el Desterrado" / "la
// Desterrada"), soulslike, Spanish. At most 34 characters, so it always fits above the 560-unit health bar (20-unit font).
inline std::string EpicName(bool male) {
	auto& rng = Rng();
	static const char* kM[] = {"Aldric", "Vael", "Orven", "Garrick", "Thorne", "Bardolf", "Caedmon", "Edrik", "Halvard", "Ivar", "Jorund", "Kael", "Leoric",
	                           "Malric", "Norvin", "Osric", "Percival", "Ragnar", "Sigurd", "Tarvos", "Ulric", "Varric", "Wulfric", "Yorick", "Zarek", "Bram",
	                           "Corvin", "Draven", "Eamon", "Fenrick", "Gideon", "Hrothgar", "Isembard", "Lothar", "Morcant", "Oswin", "Rodrik", "Severin",
	                           "Torvald", "Alaric", "Benedikt", "Cassius", "Dunstan", "Galahad", "Hector"};
	static const char* kF[] = {"Morwen", "Vaela", "Isolde", "Elspeth", "Rowena", "Brynja", "Cyrene", "Darya", "Eirlys", "Freya", "Gwendolyn", "Helewise", "Ilse",
	                           "Jorunn", "Kaelin", "Liriel", "Maelis", "Nimue", "Oriana", "Perenelle", "Ragna", "Seraphine", "Thalia", "Ursula", "Vesna",
	                           "Wenna", "Ysolde", "Astrid", "Brunhild", "Ceridwen", "Delphine", "Edda", "Fiora", "Gisela", "Hilde", "Idris", "Lenora",
	                           "Mirela", "Ondine", "Sigrun", "Talia", "Aveline", "Berenice", "Selene"};
	// {male, female}: epithets that change with the sex, and ones that do not (the same text twice)
	static const char* kE[][2] = {
	    {"el Desterrado", "la Desterrada"}, {"el Sin Alma", "la Sin Alma"}, {"el Maldito", "la Maldita"}, {"el Hueco", "la Hueca"},
	    {"el Errante", "la Errante"}, {"el Perjuro", "la Perjura"}, {"el Olvidado", "la Olvidada"}, {"el Penitente", "la Penitente"},
	    {"el Ciego", "la Ciega"}, {"el Silencioso", "la Silenciosa"}, {"el Carmesí", "la Carmesí"}, {"el Ceniciento", "la Cenicienta"},
	    {"el Profanador", "la Profanadora"}, {"el Devorador", "la Devoradora"}, {"el Corrompido", "la Corrompida"}, {"el Juramentado", "la Juramentada"},
	    {"el Insomne", "la Insomne"}, {"el Inmortal", "la Inmortal"}, {"el Mudo", "la Muda"}, {"el Proscrito", "la Proscrita"},
	    {"el Sombrío", "la Sombría"}, {"el Paciente", "la Paciente"}, {"el Cazador de Almas", "la Cazadora de Almas"}, {"el Verdugo", "la Verduga"},
	    {"de la Llama Negra", "de la Llama Negra"}, {"del Velo Tormentoso", "del Velo Tormentoso"}, {"de la Niebla", "de la Niebla"},
	    {"de Boletaria", "de Boletaria"}, {"de Latria", "de Latria"}, {"del Abismo", "del Abismo"}, {"de la Ceniza", "de la Ceniza"},
	    {"del Nexo Caído", "del Nexo Caído"}, {"de la Luna Pálida", "de la Luna Pálida"}, {"del Pantano", "del Pantano"},
	    {"de las Mil Cicatrices", "de las Mil Cicatrices"}, {"del Fuego Eterno", "del Fuego Eterno"}, {"de la Torre Hendida", "de la Torre Hendida"},
	    {", Azote de Latria", ", Azote de Latria"}, {", Azote de Boletaria", ", Azote de Boletaria"}, {", Heraldo del Antiguo", ", Heraldo del Antiguo"},
	    {", Sangre de Reyes", ", Sangre de Reyes"}, {", Espada del Vacío", ", Espada del Vacío"}, {", Hijo de la Niebla", ", Hija de la Niebla"},
	    {", Portador de Plaga", ", Portadora de Plaga"}, {", Caballero Negro", ", Dama Negra"}, {", Último de su Estirpe", ", Última de su Estirpe"},
	};
	constexpr int nm = sizeof(kM) / sizeof(kM[0]), nf = sizeof(kF) / sizeof(kF[0]), ne = sizeof(kE) / sizeof(kE[0]);
	for (int tries = 0;; tries++) {
		std::string n = male ? kM[rng() % nm] : kF[rng() % nf];
		if (male && rng() % 6 == 0) n = "Sir " + n;
		if (!male && rng() % 8 == 0) n = "Dama " + n;
		const char* e = kE[rng() % ne][male ? 0 : 1];
		n += (e[0] == ',' ? "" : " ");
		n += e;
		static std::vector<std::string> last; // (pvp-sitio2) none of the last 8 names again
		if ((n.size() <= 34 && std::find(last.begin(), last.end(), n) == last.end()) || tries > 40) {
			last.push_back(n);
			if (last.size() > 8) last.erase(last.begin());
			return n;
		}
	}
}

// The MSB as it is read: true when the bot's part was set (bytes changed in place, same size).
inline bool Apply(const std::string& path, std::vector<uint8_t>& b) {
	if (!On()) return false;
	std::string low = path;
	for (auto& c: low) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
	const Spec* sp = nullptr;
	for (const auto& k: kSpecs)
		if (sp == nullptr && low.find(std::string(k.map) + ".msb") != std::string::npos) sp = &k;
	if (const int t = g_target.load(); sp != nullptr && t >= 0 && t < kSpecCount && std::strcmp(kSpecs[t].map, sp->map) == 0) sp = &kSpecs[t];
	if (sp == nullptr) return false;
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
	if (parts_hdr == 0) return std::printf("[pvp-bot] %s: tabla de partes no encontrada, MSB original\n", sp->map), false;
	const int32_t n = I32(parts_hdr + 0x10) - 1;
	for (int32_t i = 0; i < n; i++) {
		const int64_t p = I64(parts_hdr + 0x18 + static_cast<uint64_t>(i) * 8);
		if (p <= 0 || static_cast<uint64_t>(p) + 0x78 > b.size()) return false;
		const int64_t no = I64(p), eo = I64(p + 0x68), to = I64(p + 0x70);
		if (no <= 0 || eo <= 0 || to <= 0 || static_cast<uint64_t>(p + to + 0x20) > b.size() || static_cast<uint64_t>(p + eo + 4) > b.size()) continue;
		// the name (Shift-JIS / ASCII in this MSB, NUL-terminated)
		const size_t nl = std::strlen(sp->part) + 1;
		if (static_cast<uint64_t>(p + no) + nl > b.size() || std::memcmp(b.data() + p + no, sp->part, nl) != 0) continue;
		const size_t td = static_cast<size_t>(p + to);
		if (I32(static_cast<size_t>(p) + 8) != 2 || I32(static_cast<size_t>(p + eo)) != sp->ent || I32(td + 0x18) != sp->row) {
			std::printf("[pvp-bot] %s: %s no es la esperada (tipo %d, entidad %d, charaInit %d), MSB original\n", sp->map, sp->part, I32(static_cast<size_t>(p) + 8),
			            I32(static_cast<size_t>(p + eo)), I32(td + 0x18));
			return false;
		}
		// (pvp-bots2) right out of the archstone: 5 m in front of the 1-1 start (entity 999, 17.55 21.23 -159.31), toward
		// the archstone o0301_0000 (18.5 21.5 -150.4) and the courtyard, beside the stone (14.5, -155.0: no object there;
		// the nearest objects o0105_0011 8.5 -156.8 and o0106_0023 8.6 -152.0); floor height 21.23 (the start's, the
		// objects' 21.2). Collision 766 (h0003B0, the courtyard soldiers' c2000_0000..2: the nearest enemies' floor).
		// Entity 231 KEPT: the 1-1 script's own lines for her (her death event 62, her corpse) still work; what hid her
		// (InvalidBackRead(231) unless the world tendency is black) is taken out of the script in memory (ApplyScript).
		const float* pos = sp->pos;
		// (pvp-bots5) Log 20261204-020831-820: at the spot (Warp_forEvent) but never drawn and never moving: out of the
		// active draw groups. Ghidra FUN_006c0df0 (0x6c1d1c..0x6c1db3): at load each character takes the DrawGroups
		// (+0x44, 16 bytes) of the collision part its typedata +0x1C names (h0003B0 = part 766: draw 0xf/0x8, disp 0x8),
		// and only the groups of the collision the player stands on are drawn and updated (her original 764 was the
		// execution-ground's, 766 the courtyard's: neither is the archstone's floor). Now: collision -1 (she keeps her
		// own groups) and her own DrawGroups (+0x44) and DispGroups (+0x54, 16 bytes each) all set: drawn and updated in
		// every group of 1-1, wherever the player stands.
		const int32_t coll   = -1;
		std::memcpy(b.data() + p + 0x20, pos, 12);
		std::memcpy(b.data() + td + 0x1C, &coll, 4);
		std::memset(b.data() + p + 0x44, 0xFF, 32);
		std::printf("[pvp-bot] %s: fantasma negro %s (parte %d, entidad %d) movido a %.1f %.1f %.1f (junto a la llegada), colision %d\n", sp->map, sp->part, i, sp->ent,
		            pos[0], pos[1], pos[2], coll);
		std::printf("[pvp-bot] %s: grupos de dibujo (+0x44) y de visualizacion (+0x54) del bot: todos (activo en cualquier zona del mapa)\n", sp->world);
		DressBot(sp->row, sp->world);
		std::fflush(stdout);
		return true;
	}
	std::printf("[pvp-bot] %s: %s no encontrada, MSB original\n", sp->map, sp->part);
	std::fflush(stdout);
	return false;
}

// (pvp-bots2) Log 20261204-014453-271: the part was changed (entity 1231) but no character ever had entity 1231, and
// Bluepoint's own instance list (scripts/worlds/m02_00_00_00/_cmn/m02_00_00_00_legacy_instances.cgpr) names her
// "c0000_0008_blackphantom_miralda" apart from the MSB. What decides whether she is there is the map script
// (m02_00_00_00.lua, "appearance judgment of Miralda Black"):
//     if proxy:IsCompleteEvent(62) == true or proxy:IsSuccessQWC(20300) == false then ... InvalidBackRead( proxy, 231 )
// i.e. hidden unless the world tendency is black (QWC 20300) and she was never killed (62). In memory only (the read
// buffer, as niebla-multi.h edits the fog walls; same length, so the BND's offsets hold), both tests become "false":
// she always comes, alive.
struct ScriptEdit {
	uint64_t    at;
	std::string bytes;
};
inline std::vector<ScriptEdit> PlanScript(const std::string& d) {
	std::vector<ScriptEdit> out;
	std::vector<int32_t>    done;
	for (const auto& sp: kSpecs) { // (pvp-bots8) each bot's hiding lines
		if (std::find(done.begin(), done.end(), sp.ent * 100 + sp.area * 10 + sp.block) != done.end()) continue; // (pvp-bots11) 1-2 / 4-2: same lines
		const size_t inv = d.find(sp.anchor);
		if (inv == std::string::npos) continue;
		std::vector<ScriptEdit> mine;
		bool                    ok = true;
		for (int k = 0; k < 2 && sp.tests[k] != nullptr; k++) {
			const size_t at = d.rfind(sp.tests[k], inv);
			if (at == std::string::npos || inv - at > 900) { ok = false; break; }
			std::string rep = sp.reps[k];
			rep.resize(std::strlen(sp.tests[k]), ' ');
			mine.push_back({at, rep});
		}
		if (ok && sp.far_find != nullptr) { // (pvp-bots11) e.g. 355's logic, switched off far from its hiding line
			const size_t at = d.find(sp.far_find);
			if (at == std::string::npos || d.find(sp.far_find, at + 1) != std::string::npos) ok = false;
			else {
				std::string rep = sp.far_rep;
				rep.resize(std::strlen(sp.far_find), ' ');
				mine.push_back({at, rep});
			}
		}
		if (ok) out.insert(out.end(), mine.begin(), mine.end());
		done.push_back(sp.ent * 100 + sp.area * 10 + sp.block);
		std::printf("[pvp-bot] script: %s (entidad %d) %s\n", sp.world, sp.ent, ok ? "ya no se oculta (lineas cambiadas en memoria)" : "NO: lineas no encontradas");
	}
	return out;
}
inline bool IsMapScript(const std::string& path) {
	std::string l = path;
	for (auto& c: l) c = static_cast<char>(c == '\\' ? '/' : (c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c));
	return l.find("/script/") != std::string::npos &&
	       ((l.size() > 7 && l.compare(l.size() - 7, 7, ".luabnd") == 0) || (l.size() > 4 && l.compare(l.size() - 4, 4, ".lua") == 0));
}
inline void ApplyScript(const std::string& path, int64_t offset, void* buf, uint32_t got) {
	if (!On() || got == 0 || offset < 0 || !IsMapScript(path)) return;
	static std::mutex                                     mu;
	static std::map<std::string, std::vector<ScriptEdit>> plans;
	std::vector<ScriptEdit>                               edits;
	{
		std::lock_guard lock(mu);
		auto            it = plans.find(path);
		if (it == plans.end()) {
			std::string data;
			if (const auto native = Common::PathFromUtf8(path); JuegoFs::InImage(native)) { // (exfat) the game from an image
				std::vector<uint8_t> d;
				if (JuegoFs::ReadImageFile(native, &d)) data.assign(d.begin(), d.end());
			} else {
				std::ifstream f(path, std::ios::binary);
				data.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
			}
			if (data.empty() && offset == 0) data.assign(static_cast<const char*>(buf), got);
			it = plans.emplace(path, PlanScript(data)).first;
			if (!it->second.empty()) {
				std::printf("[pvp-bot] script %s: %zu cambios en memoria\n", path.c_str(), it->second.size());
				std::fflush(stdout);
			}
		}
		edits = it->second;
	}
	const uint64_t from = static_cast<uint64_t>(offset), to = from + got;
	for (const auto& e: edits) {
		const uint64_t a = std::max(from, e.at), b = std::min(to, e.at + e.bytes.size());
		if (a < b) std::memcpy(static_cast<uint8_t*>(buf) + (a - from), e.bytes.data() + (a - e.at), b - a);
	}
}
} // namespace PvpBots
