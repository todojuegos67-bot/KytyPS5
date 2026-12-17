// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (niebla1) The "light fog / magic walls" (光の霧 / 魔法壁) that only the host may cross, passable by everyone while
// playing online with the F3 summons (KYTY_ONLINE=1 and KYTY_INVOCAR=1; approved by the user 01/12). Only in memory:
// the game's script files are edited in the read buffer, never on disk, never in the save.
//
// Data (the game's own scripts, cp11demonssouls/dvdroot/script: m02_00_00_00.lua and m01..m06.luabnd, BND3, plain text):
// each such wall is an event N with
//   proxy:LuaCall( N , 1 , "OnEvent_N_delete_wall" , once );                      (the removal, synced to every player)
//   proxy:OnDistanceActionAttribute( N , ... , HELPID_GO_TO_IN , ... , <mask>, everytime );   (the "enter" prompt)
// and <mask> is `possible_chr_type` (= ATTR_HOST + ATTR_LIVE + ATTR_GREY, event_define.lua: 4 + 16 + 32) or that sum
// written out: host in body or soul form only, never a phantom (ATTR_CLIENT 8, ATTR_WHITE 64). Found: m02 240-242
// (Boletaria 1-1), 670, 1260; m03 644-646, 1111-1113; m06 121-123, 570-572. The boss fogs use other calls
// (OnPlayerActionInRegionAttribute, eventboss.lua) and have no _delete_wall: untouched.
// The edit: <mask> -> "116" padded with spaces to the same length, so the file keeps its size and the BND's offsets
// stay right. (niebla3) The engine's test is an OR of the bits (FUN_002ad010: 1 session, 2 no session, 4 IsHost
// FUN_006469e0, 8 IsClient FUN_006469d0, 16 body, 32 soul, 64 white phantom FUN_00219120, 128 black phantom): niebla1's
// 124 had 8 (any client) and so let invaders through too; 116 = 4 + 16 + 32 + 64: the host, body or soul form, or a
// white (summoned) phantom; black phantoms still not.
#include "local/juego-fs.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace NieblaMulti {

inline bool On() {
	static const bool on = [] {
		const char* a  = std::getenv("KYTY_ONLINE");
		const char* b  = std::getenv("KYTY_INVOCAR");
		const bool  ok = a != nullptr && a[0] == '1' && (b == nullptr || b[0] != '0'); // (release1) on by default online
		// (niebla2) said once, at the first file read: whether the walls will be opened at all
		std::printf("[niebla] %s (KYTY_ONLINE=%s, KYTY_INVOCAR=%s): scripts de mapa leidos por read/pread y por AMPR\n",
		            ok ? "activo" : "apagado", a != nullptr ? a : "-", b != nullptr ? b : "-");
		std::fflush(stdout);
		return ok;
	}();
	return on;
}

struct Edit {
	uint64_t    at;
	std::string bytes;
};

inline bool IsScript(const std::string& path) {
	std::string l = path;
	for (auto& c: l) c = static_cast<char>(c == '\\' ? '/' : (c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c));
	if (l.find("/script/") == std::string::npos) return false;
	return (l.size() > 7 && l.compare(l.size() - 7, 7, ".luabnd") == 0) || (l.size() > 4 && l.compare(l.size() - 4, 4, ".lua") == 0);
}

// The edits of one file (its whole text, from the disk).
inline std::vector<Edit> Plan(const std::string& data, std::string* events) {
	std::vector<Edit> out;
	const std::string call = "OnDistanceActionAttribute(";
	for (size_t at = data.find(call); at != std::string::npos; at = data.find(call, at + call.size())) {
		const size_t end = data.find(';', at);
		const size_t eol = data.find('\n', at);
		if (end == std::string::npos || (eol != std::string::npos && eol < end)) continue;
		const std::string stmt = data.substr(at, end - at);
		if (stmt.find("HELPID_GO_TO_IN") == std::string::npos) continue;
		size_t p = call.size();
		while (p < stmt.size() && stmt[p] == ' ') p++;
		size_t q = p;
		while (q < stmt.size() && stmt[q] >= '0' && stmt[q] <= '9') q++;
		if (q == p) continue;
		const std::string n = stmt.substr(p, q - p);
		if (data.find("\"OnEvent_" + n + "_delete_wall\"") == std::string::npos) continue; // not a host-only light fog
		for (const char* mask: {"possible_chr_type", "ATTR_HOST + ATTR_LIVE + ATTR_GREY"}) {
			const size_t m = stmt.find(mask);
			if (m == std::string::npos) continue;
			std::string rep = "116";
			rep.resize(std::strlen(mask), ' ');
			out.push_back({static_cast<uint64_t>(at + m), rep});
			if (events->find(" " + n + " ") == std::string::npos) *events += n + " ";
			break;
		}
	}
	// (niebla6) THE fog the guest saw (log A 20261201-032309, capture at Phalanx's door; never in single play): the
	// "multi walls" of global_event.lua. On a session start, OnEvent_4034 (4034 "multi wall magic wall, session was
	// connected") turns on, for every boss ALREADY DEAD in the host's world (BossEvents), the wall 1996 - idx with its
	// SFX (Lua_MultiWall: SetColiEnable / SetDrawEnable true, ValidSfx): phantoms kept out of the areas past a
	// defeated boss (m02: 1995 behind Phalanx, 1994, 1993). The guest now follows the host anywhere (the user's rule):
	// inside Lua_MultiWall those three calls become comments ("pr" -> "--", same length). The bosses' own doors (alive
	// boss) are other objects and calls: untouched; OnEvent_4035 (session cut) still turns the walls off.
	for (size_t at = data.find("function Lua_MultiWall("); at != std::string::npos; at = data.find("function Lua_MultiWall(", at + 20)) {
		const size_t end = data.find("\nend", at);
		if (end == std::string::npos) continue;
		for (const char* call: {"proxy:SetColiEnable( id, true );", "proxy:SetDrawEnable( id, true );", "proxy:ValidSfx( MultiSfx );"}) {
			const size_t c = data.find(call, at);
			if (c == std::string::npos || c > end) continue;
			out.push_back({static_cast<uint64_t>(c), std::string("--")});
		}
		*events += "MultiWall ";
	}
	// (niebla5) The boss walls kept while in a party: after a boss dies the map script removes the fog walls before and
	// after its room only once the party is gone (OnRegistFunc(N, "Check_N_PT", "OnEvent_N_PT"): Check_N_PT returns
	// IsInParty() == false; m02_00 4096 Phalanx 1999/1995, m02_01 4224 1998/1994, ...): with a phantom the way on (the
	// tunnel past Phalanx's archstone) stays a fog wall with no action. The check becomes "~= nil" (always true, same
	// length): the walls go as in single play, for everybody.
	for (size_t at = data.find("function Check_"); at != std::string::npos; at = data.find("function Check_", at + 15)) {
		const size_t eol = data.find('\n', at);
		if (eol == std::string::npos || data.substr(at, eol - at).find("_PT(proxy)") == std::string::npos) continue;
		const std::string cond = "proxy:IsInParty() == false";
		const size_t      c    = data.find(cond, eol);
		if (c == std::string::npos || c - eol > 160) continue;
		out.push_back({static_cast<uint64_t>(c + 18), std::string("~= nil  ")});
		*events += "PT@" + data.substr(at + 15, data.find("_PT", at) - at - 15) + " ";
	}
	return out;
}

// After a read of `got` bytes at `offset` of `path` into `buf`: the edits that fall in it.
inline void Apply(const std::string& path, int64_t offset, void* buf, uint32_t got) {
	if (!On() || got == 0 || offset < 0 || !IsScript(path)) return;
	static std::mutex                               m;
	static std::map<std::string, std::vector<Edit>> plans;
	std::vector<Edit>                               edits;
	{
		std::lock_guard lock(m);
		auto it = plans.find(path);
		if (it == plans.end()) {
			std::string data;
			if (const auto native = Common::PathFromUtf8(path); JuegoFs::InImage(native)) { // (exfat) the game from an image
				std::vector<uint8_t> d;
				if (JuegoFs::ReadImageFile(native, &d)) data.assign(d.begin(), d.end());
			} else {
				std::ifstream f(path, std::ios::binary);
				data.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
			}
			if (data.empty() && offset == 0) data.assign(static_cast<const char*>(buf), got); // (niebla2) not a plain file
			                                                                                   // (a packed one): the read itself
			std::string   events = " ";
			it = plans.emplace(path, Plan(data, &events)).first;
			const auto slash = path.find_last_of("/\\");
			std::printf("[niebla] script %s (%zu bytes): %zu muros de luz solo-anfitrion pasan a anfitrion e invitados (eventos%s)\n",
			            (slash == std::string::npos ? path : path.substr(slash + 1)).c_str(), data.size(), it->second.size(),
			            it->second.empty() ? " ninguno" : events.c_str());
			std::fflush(stdout);
		}
		edits = it->second;
	}
	const uint64_t from = static_cast<uint64_t>(offset), to = from + got;
	int            hit  = 0;
	for (const auto& e: edits) {
		const uint64_t a = std::max(from, e.at), b = std::min(to, e.at + e.bytes.size());
		if (a >= b) continue;
		std::memcpy(static_cast<uint8_t*>(buf) + (a - from), e.bytes.data() + (a - e.at), b - a);
		hit++;
	}
	{ // (niebla4) every read of a script with walls, the first 60: when it is read and how many edits it carried
		static std::mutex lm;
		static int        logged = 0;
		std::lock_guard   lock(lm);
		if (!edits.empty() && logged < 60) {
			logged++;
			const auto slash = path.find_last_of("/\\");
			std::printf("[niebla] lectura %s @%llu +%u: %d cambios aplicados\n", (slash == std::string::npos ? path : path.substr(slash + 1)).c_str(),
			            static_cast<unsigned long long>(from), got, hit);
			std::fflush(stdout);
		}
	}
}

} // namespace NieblaMulti
