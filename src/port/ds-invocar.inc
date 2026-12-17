// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (invocar1) KYTY_INVOCAR=1 (off by default): F3 in the game opens the list of the players who are in the game right now
// (same server as the chat: only account names, never an IP); Enter invites the chosen one. The other player gets a
// notice "<name> te pide ayuda en su mundo. ¿Aceptas?  Sí / No" that stays until answered. The answer comes back to the
// inviter as a notice. (invocar6) Phase 2: on "Sí" a 5 s countdown, then the guest's game puts down an INVISIBLE blue
// sign (no stone, no effect) that the server gives only to that host; the host's emulator touches it through the game's
// own functions (below, GameThreadTick): the game creates the session, invites, and the guest enters with its fog.
// Included by ds-menu.cpp after ChatUi (uses its Toast, the account in g_saved and the overlay's fonts).
// (f3-solo) Opens ONLY by F3 (keyboard) or the pad's Select / touch pad + R3 held 1 s; never by itself (an invitation is a
// toast; its Si/No card is inside the list). Keys: F3 list (always, also over the game's menu: the native panel moved to F4), Up/Down choose, Enter
// invite, Supr cancel your invitation, Esc/F3 close. Notice: Left/Right + Enter, or S / N (pad: D-pad + A).
// (mando1) Pad: (f3-solo) Select / touch pad + R3 held 1 s opens / closes the list (START + Cross no more); D-pad / left stick choose, X accept, Triangle (Y)
// withdraw, Circle (B) close.
namespace Pvp { // (pvp1) ds-pvp.inc (included after ds-bossrush.inc)
size_t      RowCount();
std::string RowText(size_t i);
bool        RowFull(size_t i);
void        Choose(size_t i);
void        OnState(const Port::Online::InvokeState::Pvp& st, const std::string& me);
bool        Showing();
void        Draw(float width, float height);
} // namespace Pvp
namespace Invocar {
namespace On = Port::Online;

std::mutex                     g_m;
std::vector<std::string>       g_online;          // in the game now (others)
std::map<std::string, long long> g_levels;        // (nivel1) their online points
long long                      g_my_points = -1;  // (nivel1) mine
// (ronda1) The round's cup: when a summon session ends the server names the winner(s); shown 5 s to everyone in it.
std::deque<Port::Online::InvokeState::Cup> g_cups;
std::chrono::steady_clock::time_point      g_cup_start {};
bool                                       g_cup_on = false;
std::deque<On::Invitation>     g_inbox;           // invitations waiting for my answer (the first one is shown)
std::string                    g_sent_id, g_sent_to; // my invitation waiting for an answer
std::deque<std::array<std::string, 3>> g_ops;     // op, to/id, "1"/"0"
std::string                    g_error;
std::atomic<bool>              g_panel {false}, g_started {false}, g_have_list {false};
int                            g_sel = 0, g_choice = 0; // the list's row; the notice's button (0 Sí, 1 No)

// ---- (invocar6) Phase 2: the game itself does the summon, through its own sign path, without any visible sign.
// Ghidra (eboot 01.007.000, run time +0x900000000):
//  guest: FUN_0037b9a0 (Blue Eye Stone used) -> FUN_006798f0(wrapper, signType 2) puts the sign down: SosSignMan
//         FUN_006639d0 stores the type at +0x250 and DSNetworkClient's poll (@0x65d190 -> @0x6632a0) sends
//         addSummonSign; wrapper = FUN_0067eb70() (singleton 0x282fa40): *(w+0x20) if set and *(u8)(w+0x30), else w+8.
//         Called here WITHOUT FUN_00208a20 / the "OnEvent_SendSoulSign_White" event / FUN_0064c500: no animation, no
//         sign effect, no stone used. The server keeps that sign for the inviting host only (getSummonSigns "para").
//  host:  the touch (FUN_0028de90, the action prompt): signMan = *(*(0x27b27a0)+0x28); FUN_003faae0(signMan, accountId)
//         finds the sign (key +8 = the accountId of SetSummonSigns @0x671580); FUN_003fa0c0(signMan, sign) starts the
//         summon (FUN_00643590 creates the session, FUN_003fabf0 queues the invite -> member/players RESERVED);
//         FUN_003fbb60(signMan) clears the prompt. The sign comes 500 below the guest's spot (unseen); before the touch
//         it is moved to the host (+0x18/+0x1c/+0x20; the player's position: FUN_00325bb0(*(*(0x27cf378)+0x258)),
//         returned in rax (x, y) and rdx (z)).
//  Both run on the game's matching thread: sceNpCheckCallback (CrossgenMatchingSystem::Update @0x13a4ef0).
constexpr uint64_t kEb = 0x900000000ull;
void Queue(const char* op, const std::string& arg, bool yes); // (below)
std::atomic<bool>     g_place_sign {false};
// (duelo1) The "Invasion" tab: a duel. The challenger (inviter) enters the acceptor's world as a RED phantom: the same
// invisible-sign path with signType 1 (Ghidra: FUN_0037b9a0, the eye stones, calls FUN_006798f0(wrapper, type) with
// 1 for "OnEvent_SendSoulSign_Black" = the red sign; FUN_006798f0 then FUN_00672f50 for type 1), the acceptor's emulator
// touches it as the host (FUN_003fa0c0). The death of either ends it the game's own way (the red goes home).
std::atomic<int>      g_mode {0};      // the list's tab: 0 Cooperativo (blue), 1 Invasion (red duel)
std::atomic<int>      g_sign_type {2}; // the next invisible sign: 2 blue, 1 red
// (duelo2) In a duel (my red sign went down, or I accepted one as its host): my own death in its session is reported
// (op "duelo_muerte"); the server gives the win to the other one. HP: chr+0x710 (demonsSoulsInmortal.cpp).
std::atomic<bool>     g_in_duel {false};
std::map<std::string, long long> g_duel_wins; // (g_m) duel wins of the players listed and mine
std::atomic<bool>     g_need_spot {false};                 // (invocar7) host: send my spot (a guest accepted)
std::chrono::steady_clock::time_point g_sign_since {};     // (invocar7) guest: when the invisible sign went down
bool                  g_sign_check = false;
std::deque<std::pair<std::string, std::string>> g_notices; // (invocar7) who, text: shown by Draw (g_m)
std::atomic<bool> g_sala_visit {false}; // (rando-visita) the host's sala key is in use (libs/network.cpp SetSalaVisit)
void              EndSalaVisit(const char* why);
std::deque<std::pair<std::string, std::chrono::steady_clock::time_point>> g_to_summon; // host: guests' accountIds (g_m)
std::string           g_join_host;                         // guest: who I accepted (for the countdown text)
std::string           g_dest;                              // (invocar11) guest: the host's spot "x,y,z" (server, "destino"), g_m
std::chrono::steady_clock::time_point g_count_start {};    // guest: the 5 s countdown after "Sí"
bool                  g_counting = false, g_waiting = false;
int                   g_last_beep = 0; // (invocar8) the countdown number already ticked
// (salir1) "Volver a tu mundo" / "Despedir a los invitados" (F3 list, top row). Ghidra (eboot 01.007.000):
//  the session manager = *(0x282aa30); its state +0x74: 6 = client (IsClient, Lua proxy @0x213bd0 -> FUN_006469d0),
//  3 = host (IsHost @0x213bb0 -> FUN_006469e0).
//  guest: FUN_00644e90(net) is the game's own irregular leave (the one DsSessionManagerImp::Send @0x646da0 takes when the
//         host is lost): it calls the map's Lua "OnIrregularLeaveSession" (FUN_001ffba0) and leaves the room (+0x74 = 7,
//         FUN_00644a10). The map script then does the white phantom's return as when the host goes:
//         OnIrregularLeaveSession_1 (SetFlagInitState(2), the "room gone" notice) and 5 s later OnLeave_Limit
//         (SetSummonedPos, SetDefaultMapUid(-1), WarpNextStageKick: back to its own world, as a phantom).
//  host:  FUN_006449a0(net) is Lua LeaveSession (proxy @0x21abc0), the "room demolition" of SoloBlockClear after a boss:
//         the room closes and each guest gets the irregular leave above.
std::atomic<int>      g_net_state {0};   // the session state +0x74 (game thread)
std::atomic<bool>     g_leave {false};   // the top row was chosen: GameThreadTick leaves

// (souls-ui) The countdown's sound: SoulsUi::Bell (deep bells for 5..1 and a stronger one at zero, one WAV made at
// start), played whole when it begins; the old 90 ms tick per number (Beep) is gone.
std::chrono::steady_clock::time_point g_wait_until {};

uint64_t Rd64(uint64_t a) {
	uint64_t v = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(a), 8) ? v : 0;
}
uint32_t Rd32(uint64_t a) {
	uint32_t v = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(a), 4) ? v : 0;
}
uint8_t Rd8(uint64_t a) {
	uint8_t v = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(a), 1) ? v : 0;
}

// ---- (invfall1) The guest fell into the void in the host's world (log NINJA25 20261202-204724: the guest in block 20070
// at the 1-1 start, the host zakariaot in 20073; the guest appeared at the host's x,z and fell to y=-1500).
// Ghidra (eboot 01.007.000): the "summon sign load info" is THREE things that go together, in the game data
// gd = *(0x27bf378): +0xb40 position (FUN_002f1480), +0xb50 facing (FUN_002f1530) and +0x50 the MAP UID string
// (FUN_002f1570(ptr, len) -> FUN_007f4790 copies it: {char* data, len, cap, refcount*}). SetSosSignPos (FUN_0021afd0)
// takes the uid from the player's current section (FUN_008dec70(world, key 0x753d3013:0x25257a2) -> FUN_00f0a1e0: the
// first linked entity with a name, its +0x278), and the other writer, FUN_0021c290, takes all three from ONE MSB point
// of the player's zone (FUN_003ec500: entity 4000 + zone % 1000, +0x14 pos, +0x20 rot, +0x50 uid). When the game loads
// as a guest (FUN_00784680, FUN_0064ad90(net) = client) it makes +0x50 the default map uid (FUN_002f0f80 -> gd+0x30)
// and loads THAT section's area first, then puts the player at +0xb40. Before: the guest's own uid (its section, 20070)
// with the HOST's position (section 20073): the player was put where nothing of its section is -> no ground, a fall.
// Now the host sends its own three (it runs the same SetSosSignPos on itself, what a blue eye stone does anywhere:
// only its own sign info changes) and the guest puts all three. Format of "posicion" / "destino":
// "x,y,z;r=a,b,c,d;u=<uid hex>;b=<zone>" (an older server / host keeps only "x,y,z": then the safety net below).
std::string ReadUid(uint64_t at) { // a game string {data, len, cap, refcount} at |at|
	const uint64_t data = Rd64(at), len = Rd64(at + 8);
	std::string    s;
	if (data == 0 || len == 0 || len > 512) return s;
	s.resize(len);
	if (!Libs::LibKernel::Memory::NativeGuardedRead(s.data(), reinterpret_cast<const void*>(data), len)) s.clear();
	return s;
}
std::string Hex(const std::string& s) {
	static const char* d = "0123456789abcdef";
	std::string        h;
	for (unsigned char c: s) h += d[c >> 4], h += d[c & 15];
	return h;
}
std::string Unhex(const std::string& h) {
	std::string s;
	const auto  v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
	for (size_t i = 0; i + 1 < h.size(); i += 2) {
		const int a = v(h[i]), b = v(h[i + 1]);
		if (a < 0 || b < 0) return {};
		s += static_cast<char>(a * 16 + b);
	}
	return s;
}
std::string Printable(const std::string& s) {
	std::string p;
	for (unsigned char c: s) p += (c >= 32 && c < 127) ? static_cast<char>(c) : '?';
	return p;
}
std::string Field(const std::string& text, const char* key) { // ";key=value" of the "posicion" text
	const std::string k = std::string(";") + key + "=";
	const size_t      a = text.find(k);
	if (a == std::string::npos) return {};
	const size_t b = text.find(';', a + k.size());
	return text.substr(a + k.size(), b == std::string::npos ? std::string::npos : b - a - k.size());
}
int PlayerZone() {
	const uint64_t world = Rd64(kEb + 0x27cf378), chr = world ? Rd64(world + 0x258) : 0;
	return chr ? static_cast<int>(Rd32(chr + 0x674)) : -9;
}
// Host, game thread: its spot, facing, map uid and zone, as the game itself stores them for a sign (SetSosSignPos).
bool HostLoadInfo(std::string* out) {
	const uint64_t gd = Rd64(kEb + 0x27bf378);
	if (gd == 0 || !reinterpret_cast<bool(KYTY_SYSV_ABI*)()>(kEb + 0x21afd0)()) return false;
	float p[3] {}, r[4] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(p, reinterpret_cast<const void*>(gd + 0xb40), sizeof(p)) ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(r, reinterpret_cast<const void*>(gd + 0xb50), sizeof(r)))
		return false;
	const std::string uid = ReadUid(gd + 0x50);
	char              b[160];
	std::snprintf(b, sizeof(b), "%.4f,%.4f,%.4f;r=%.5f,%.5f,%.5f,%.5f", p[0], p[1], p[2], r[0], r[1], r[2], r[3]);
	*out = std::string(b) + (uid.empty() ? "" : ";u=" + Hex(uid)) + ";b=" + std::to_string(PlayerZone());
	std::printf("[invocar] anfitrion: sitio de aparicion para tus invitados (%.2f,%.2f,%.2f), mapa '%s', bloque %d (SetSosSignPos del juego)\n", p[0], p[1],
	            p[2], Printable(uid).c_str(), PlayerZone());
	return true;
}

// ---- (invfall1) Safety net, guest: after entering the host's world, if the player falls (more than 25 m in 2 s, or
// below 60 m under the spot it was put at, or under y -400) during its first 120 s there (the void anytime in the
// session), it is put back by the game's own warp request (ChrCtrl = chr+0x38: +0x100 position, +0x110 angles,
// +0xfc = 1, applied by the game the next frame: loader/demonsSoulsWarp.cpp WarpPlayer / Glide) next to the host:
// the host's PlayerIns in this world (ChrInsMan *(0x27cf378): +0x18 array, +0x20 count; PlayerIns vtable 0x2583030,
// golpes.h; position FUN_00325bb0) or, without it, the spot the host sent. The request is repeated every 16 ms for a
// few seconds (the player held there while the game streams that part of the map in), then let go; up to 4 times.
struct Rescue {
	std::mutex                            m;
	bool                                  armed = false;     // a summon of mine is on (until the session ends)
	std::chrono::steady_clock::time_point armed_at {};
	bool                                  in    = false;     // in the host's world (state 6 seen)
	std::chrono::steady_clock::time_point since {};          // state 6 since
	float                                 dest[3] {};        // the spot the host sent
	bool                                  have_dest = false;
	std::deque<std::pair<std::chrono::steady_clock::time_point, float>> ys; // the last 2 s of the player's y
	int                                   tries = 0;
	std::chrono::steady_clock::time_point quiet {};          // no new check before (a hold running)
};
Rescue           g_rescue;
std::atomic<int> g_hold_gen {0};

bool ChrPos(uint64_t chr, float out[3]) { // FUN_00325bb0: x, y in rax, z in rdx (as HostSpot)
	struct Ret {
		uint64_t xy, z;
	};
	if (chr == 0) return false;
	const Ret r = reinterpret_cast<Ret(KYTY_SYSV_ABI*)(uint64_t)>(kEb + 0x325bb0)(chr);
	out[0] = std::bit_cast<float>(static_cast<uint32_t>(r.xy)), out[1] = std::bit_cast<float>(static_cast<uint32_t>(r.xy >> 32));
	out[2] = std::bit_cast<float>(static_cast<uint32_t>(r.z));
	return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
}
// The host's PlayerIns in this world: another PlayerIns (vtable 0x2583030) not falling, the closest to |near|.
bool HostChrPos(const float near_to[3], float out[3]) {
	const uint64_t man = Rd64(kEb + 0x27cf378), me = man ? Rd64(man + 0x258) : 0, arr = man ? Rd64(man + 0x18) : 0;
	const int      n   = man ? static_cast<int>(Rd32(man + 0x20)) : 0;
	float          best = 1e30f;
	bool           ok   = false;
	for (int i = 0; arr != 0 && i < n && i < 4096; i++) {
		const uint64_t c = Rd64(arr + 8ull * static_cast<uint64_t>(i));
		if (c == 0 || c == me || Rd64(c) != kEb + 0x2583030) continue;
		float p[3];
		if (!ChrPos(c, p) || p[1] < -300.0f) continue;
		const float d = near_to ? (p[0] - near_to[0]) * (p[0] - near_to[0]) + (p[2] - near_to[2]) * (p[2] - near_to[2]) : 0.0f;
		if (d < best) best = d, out[0] = p[0], out[1] = p[1], out[2] = p[2], ok = true;
	}
	return ok;
}
void HoldAt(const float at[3], double seconds) { // the game's warp request every 16 ms (its own thread, as Glide)
	const int gen = ++g_hold_gen;
	const float x = at[0], y = at[1], z = at[2];
	std::thread([gen, x, y, z, seconds] {
		const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
		while (std::chrono::steady_clock::now() < end && g_hold_gen.load() == gen) {
			const uint64_t man = Rd64(kEb + 0x27cf378), chr = man ? Rd64(man + 0x258) : 0, ctrl = chr ? Rd64(chr + 0x38) : 0;
			const uint64_t body = ctrl ? Rd64(ctrl + 0x20) : 0;
			float          ang[4] {};
			if (body != 0 && Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), sizeof(ang))) {
				const float pos[4] = {x, y, z, 1.0f};
				auto*       req    = reinterpret_cast<uint8_t*>(ctrl);
				std::memcpy(req + 0x100, pos, sizeof(pos));
				std::memcpy(req + 0x110, ang, sizeof(ang));
				std::atomic_signal_fence(std::memory_order_seq_cst);
				*reinterpret_cast<volatile uint16_t*>(req + 0xfc) = 1;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(16));
		}
	}).detach();
}
void RescueTick(int st, std::chrono::steady_clock::time_point now) { // game thread, every 250 ms
	std::lock_guard lock(g_rescue.m);
	if (!g_rescue.armed) return;
	if (st != 6) {
		if (!g_rescue.in && now - g_rescue.armed_at > std::chrono::minutes(3)) g_rescue.armed = false; // never summoned
		if (g_rescue.in && (st == 0 || st == 7)) { // the session is over: off
			g_rescue.armed = g_rescue.in = false;
			++g_hold_gen;
			std::printf("[invocar] red de seguridad: sesion terminada (%d recolocaciones)\n", g_rescue.tries);
			std::fflush(stdout);
		}
		return;
	}
	if (!g_rescue.in) {
		g_rescue.in = true, g_rescue.since = now, g_rescue.ys.clear();
		std::printf("[invocar] red de seguridad: en el mundo del anfitrion, vigilando caidas\n");
		std::fflush(stdout);
	}
	const uint64_t man = Rd64(kEb + 0x27cf378), chr = man ? Rd64(man + 0x258) : 0;
	float          p[3];
	if (!ChrPos(chr, p) || now < g_rescue.quiet) return;
	auto& ys = g_rescue.ys;
	static uint64_t last_chr = 0;
	static float    last_x = 0, last_z = 0;
	if (chr != last_chr || std::fabs(p[0] - last_x) + std::fabs(p[2] - last_z) > 30.0f) ys.clear(); // a load / warp, not a fall
	last_chr = chr, last_x = p[0], last_z = p[2];
	ys.emplace_back(now, p[1]);
	while (!ys.empty() && now - ys.front().first > std::chrono::seconds(2)) ys.pop_front();
	const bool  early = now - g_rescue.since < std::chrono::seconds(120);
	const float drop  = ys.front().second - p[1];
	const char* why   = p[1] < -400.0f                                             ? "bajo el mundo (y < -400)"
	                    : early && drop > 25.0f                                    ? "cae mas de 25 m en 2 s"
	                    : early && g_rescue.have_dest && p[1] < g_rescue.dest[1] - 60.0f ? "60 m por debajo del sitio del anfitrion"
	                                                                               : nullptr;
	if (why == nullptr) return;
	if (g_rescue.tries >= 4) {
		static auto told = std::chrono::steady_clock::time_point {};
		if (now - told > std::chrono::seconds(10)) {
			told = now;
			std::printf("[invocar] red de seguridad: sigue cayendo (y=%.1f) tras 4 recolocaciones: no se insiste\n", p[1]);
			std::fflush(stdout);
		}
		return;
	}
	float       at[3];
	const char* from = "su PlayerIns en este mundo";
	// (rescate2) Log 20261204-034002-869 (invitado NINJA25): the host's PlayerIns "in this world" read (0.0,0.5,0.0) and
	// (0.0,2.7,0.1): not loaded / not the host in this map, and the guest was put at the origin three times. A spot near
	// the origin (|x|,|z| < 2 and |y| < 5) or not finite is never a place to go: no PlayerIns spot -> the host's sent spot;
	// no valid one either -> nothing is moved.
	const auto valid = [](const float* v) {
		return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]) && !(std::fabs(v[0]) < 2.0f && std::fabs(v[2]) < 2.0f && std::fabs(v[1]) < 5.0f);
	};
	const bool chr_ok = HostChrPos(g_rescue.have_dest ? g_rescue.dest : nullptr, at) && valid(at);
	if (!chr_ok && g_rescue.have_dest && !valid(g_rescue.dest)) {
		std::printf("[invocar] red de seguridad: %s (%.1f,%.1f,%.1f) pero ni el PlayerIns del anfitrion ni su sitio son validos (cerca del origen): no se recoloca\n",
		            why, p[0], p[1], p[2]);
		std::fflush(stdout);
		g_rescue.quiet = now + std::chrono::seconds(2);
		return;
	}
	if (!chr_ok) {
		if (!g_rescue.have_dest) {
			std::printf("[invocar] red de seguridad: %s (%.1f,%.1f,%.1f) pero sin posicion del anfitrion\n", why, p[0], p[1], p[2]);
			std::fflush(stdout);
			g_rescue.quiet = now + std::chrono::seconds(2);
			return;
		}
		at[0] = g_rescue.dest[0], at[1] = g_rescue.dest[1], at[2] = g_rescue.dest[2], from = "el sitio que envio";
	}
	at[1] += 0.5f; // just above its feet
	g_rescue.tries++;
	const double hold = 3.0 + 2.0 * g_rescue.tries; // 5, 7, 9, 11 s
	HoldAt(at, hold);
	g_rescue.quiet = now + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(hold + 1.0));
	ys.clear();
	std::printf("[invocar] red de seguridad: %s en (%.1f,%.1f,%.1f), bloque %d -> recolocado junto al anfitrion (%s) en (%.1f,%.1f,%.1f), "
	            "sujeto %.0f s por la peticion de warp del juego (intento %d de 4)\n",
	            why, p[0], p[1], p[2], PlayerZone(), from, at[0], at[1], at[2], hold, g_rescue.tries);
	std::fflush(stdout);
}

void PlaceInvisibleSign() { // guest, game thread
	using GetW  = uint64_t(KYTY_SYSV_ABI*)();
	using Place = void(KYTY_SYSV_ABI*)(uint64_t, char);
	const uint64_t w = reinterpret_cast<GetW>(kEb + 0x67eb70)();
	if (w == 0) {
		std::printf("[invocar] no se pudo poner la senal invisible (sin SosSignMan)\n");
		return;
	}
	uint64_t lv2 = Rd64(w + 0x20);
	if (lv2 == 0 || Rd8(w + 0x30) == 0) lv2 = w + 8;
	// (invocar11) The guest fell into the void when summoned (log A 20261201-005029): a phantom enters the host's world
	// where its own sign was, the "summon sign load info" that DsEventProxy::SetSosSignPos (FUN_0021afd0, run by the
	// stone's event) stores in the game data *(0x27bf378): +0xb40 position (FUN_002f1480), +0xb50 rotation
	// (FUN_002f1530), +0x50 the map (FUN_002f1570). Without the stone it was never set (0,0,0). Now: SetSosSignPos as the
	// stone does (this player's map, spot and facing), then the spot replaced by the host's (where the server put the
	// sign and the host stands: solid ground).
	const bool load_info = reinterpret_cast<bool(KYTY_SYSV_ABI*)()>(kEb + 0x21afd0)();
	float       dest[3] {};
	std::string dest_text;
	{
		std::lock_guard lock(g_m);
		dest_text = g_dest;
	}
	const bool have_dest = std::sscanf(dest_text.c_str(), "%f,%f,%f", &dest[0], &dest[1], &dest[2]) == 3;
	const uint64_t gd = Rd64(kEb + 0x27bf378);
	// (invfall1) the three together: the host's position, facing and map uid (see HostLoadInfo)
	const std::string my_uid  = gd != 0 ? ReadUid(gd + 0x50) : std::string();
	const std::string host_uid = Unhex(Field(dest_text, "u"));
	const std::string host_zone = Field(dest_text, "b");
	float             rot[4] {};
	const bool        have_rot = std::sscanf(Field(dest_text, "r").c_str(), "%f,%f,%f,%f", &rot[0], &rot[1], &rot[2], &rot[3]) == 4;
	const char*       how      = "propio (posicion, orientacion y mapa del invitado)";
	const bool old_host = have_dest && host_uid.empty() && host_zone.empty(); // (rescate2) an older host: only "x,y,z"
	if (old_host) {
		// (rescate2) Log 20261204-034002-869: the host sent only "1.85,479.31,-24.08" (no ";u=" map, no ";b=" zone: an older
		// port), the guest used that position with ITS OWN map (block 20070) and fell; then the safety net put it at the
		// origin. Without the host's map the spot cannot be trusted: the guest keeps its own sign place (the game's own way)
		// and both are told to update.
		std::printf("[invocar] aparicion: el anfitrion tiene una version antigua del port (no envia su mapa): no se usa su posicion; actualizad los dos\n");
		std::lock_guard tl(ChatUi::g_cm);
		ChatUi::Toast(g_join_host, I18n::T("El anfitrion tiene una version antigua del port: actualizadla para entrar bien en su mundo"), false);
	}
	if (load_info && have_dest && gd != 0 && !old_host) {
		auto* f = reinterpret_cast<float*>(gd + 0xb40);
		f[0] = dest[0], f[1] = dest[1], f[2] = dest[2];
		how = "posicion del anfitrion con el mapa del invitado (anfitrion sin version nueva: la red de seguridad vigila)";
		if (!host_uid.empty()) {
			if (have_rot) std::memcpy(reinterpret_cast<void*>(gd + 0xb50), rot, sizeof(rot));
			reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t, uint64_t)>(kEb + 0x2f1570)(reinterpret_cast<uint64_t>(host_uid.data()), host_uid.size());
			how = ReadUid(gd + 0x50) == host_uid ? "del anfitrion entero (posicion, orientacion y mapa, FUN_002f1570)" : "del anfitrion, pero el mapa NO quedo puesto";
		}
	}
	std::printf("[invocar] aparicion: SetSosSignPos %s, sitio %s (%s)\n", load_info ? "ok" : "FALLO", have_dest ? "del anfitrion" : "propio",
	            dest_text.empty() ? "sin destino del servidor" : dest_text.c_str());
	std::printf("[invocar] aparicion: invitado bloque %d mapa '%s' | anfitrion bloque %s mapa '%s' (%s) -> se usa: %s\n", PlayerZone(), Printable(my_uid).c_str(),
	            host_zone.empty() ? "?" : host_zone.c_str(), Printable(host_uid).c_str(),
	            host_uid.empty() ? "sin mapa" : host_uid == my_uid ? "mismo mapa" : "OTRO mapa/bloque", how);
	{ // (invfall1) the safety net, from now until this summon's session ends
		std::lock_guard lock(g_rescue.m);
		g_rescue.armed = true, g_rescue.in = false, g_rescue.tries = 0, g_rescue.ys.clear();
		g_rescue.armed_at = std::chrono::steady_clock::now();
		g_rescue.have_dest = have_dest && !old_host; // (rescate2) an older host's spot is not watched
		if (have_dest) std::memcpy(g_rescue.dest, dest, sizeof(dest));
	}
	{ // (repetir3) a sign of an earlier F3 summon still down (log B 20261201-030321: "propia=1" when the duel's red
	  // sign went down): taken away first, as the game does (FUN_00679970: deleteSummonSign, +0x11c 0)
		const uint64_t m = Rd64(lv2 + 8);
		if (m != 0 && Rd8(m + 0x11c) == 1) {
			reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t)>(kEb + 0x679970)(lv2);
			std::printf("[invocar] senal anterior retirada antes de poner la nueva\n");
		}
		const uint64_t wz = Rd64(kEb + 0x27cf378), cz = wz ? Rd64(wz + 0x258) : 0; // and a "no signs" zone as above
		const int      rz = cz ? static_cast<int>(Rd32(cz + 0x674)) : -1;
		if (m != 0 && rz < -1 && static_cast<int>(Rd32(m + 0x26c)) != -rz) {
			reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t, int)>(kEb + 0x67ad60)(lv2, -rz);
			std::printf("[invocar] zona sin senales (%d): la senal F3 se pone con %d\n", rz, -rz);
		}
	}
	{ // (repetir2) the guards of FUN_006798f0 right before it: why a sign may not go down ("estado 0")
		const uint64_t m = Rd64(lv2 + 8);
		std::printf("[invocar] antes de poner la senal: on=%u mgr28=%d zona=%d propia=%u\n", Rd8(lv2 + 0x12), m ? static_cast<int>(Rd32(m + 0x28)) : -9,
		            m ? static_cast<int>(Rd32(m + 0x26c)) : -9, m ? Rd8(m + 0x11c) : 0u);
	}
	const int type = g_sign_type.load();
	reinterpret_cast<Place>(kEb + 0x6798f0)(lv2, static_cast<char>(type));
	if (type == 1) {
		std::printf("[duelo] senal roja invisible puesta para %s\n", g_join_host.c_str());
		g_in_duel = true;
	}
	const uint64_t mgr = Rd64(lv2 + 8);
	std::printf("[invocar] senal invisible puesta para %s (estado %u): el anfitrion la tocara solo\n", g_join_host.c_str(),
	            mgr != 0 ? Rd8(mgr + 0x11c) : 0u);
	std::fflush(stdout);
}

// (invocar7) The host's spot for its guests (the server puts their invisible signs there): FUN_00325bb0(chr) returns
// x, y in rax and z in rdx (Ghidra @0x3fa8e0, the caller reads them so). false: no player now.
bool HostSpot(std::string* out) {
	struct Ret {
		uint64_t xy, z;
	};
	using PosFn          = Ret(KYTY_SYSV_ABI*)(uint64_t);
	const uint64_t world = Rd64(kEb + 0x27cf378);
	const uint64_t chr   = world != 0 ? Rd64(world + 0x258) : 0;
	if (chr == 0) return false;
	const Ret r = reinterpret_cast<PosFn>(kEb + 0x325bb0)(chr);
	const auto f = [](uint32_t bits) { return std::bit_cast<float>(bits); };
	char       b[96];
	std::snprintf(b, sizeof(b), "%.4f,%.4f,%.4f", f(static_cast<uint32_t>(r.xy)), f(static_cast<uint32_t>(r.xy >> 32)), f(static_cast<uint32_t>(r.z)));
	*out = b;
	return true;
}

// (invocar7) Approved by the user (30/11): only in memory, only with KYTY_INVOCAR=1 online, nothing on disk or in the
// save. Three of the game's form rules (3: approved 01/12), so that host and guest can be in body or soul form:
//  1. DSNetworkClient's poll (@0x65fac0): "cmp [rbp-0xd8],0 ; jne" at 0x65fc6f/0x65fc76 skips getSummonSigns when
//     *(*(0x27e6948)+0x10)+0x94 != 0 (soul form): the jne (75 51) becomes two nops -> a host in soul form gets signs.
//  2. DsSessionManagerImp::Update (@0x647960): at 0x647f81 "cmp [rax+0x94],0 ; jne +0x1aa" -> when 0 (body form) it
//     leaves the session ("How did we summon a live player as a Blue Phantom!"): the jne (0f 85 aa 01 00 00) becomes
//     jmp (e9 ab 01 00 00 90) -> a guest in body form stays. One aligned 8-byte exchange each; the bytes are checked
//     first (not as expected: nothing is written, a log line says so).
void FormRules() {
	struct Change {
		uint64_t    at;      // the aligned qword
		uint8_t     old[8], now[8];
		const char* what;
	};
	static const Change changes[] = {
	    {0x65fc70, {0xbd, 0x28, 0xff, 0xff, 0xff, 0x00, 0x75, 0x51}, {0xbd, 0x28, 0xff, 0xff, 0xff, 0x00, 0x90, 0x90}, "anfitrion en forma de alma"},
	    {0x647f88, {0x0f, 0x85, 0xaa, 0x01, 0x00, 0x00, 0x48, 0x8b}, {0xe9, 0xab, 0x01, 0x00, 0x00, 0x90, 0x48, 0x8b}, "invitado en forma humana"},
	    // 3. (invocar10, approved by the user 01/12) SosSignMan::Update (@0x3f8b30): "cmp [rax+0x94],0 ; sete dl" at
	    //    0x3f8e95 / 0x3f8e9c: a blue or red sign is put in the world only if the host is in body form (else dropped:
	    //    log B 20261201-001718, a host in soul form got the sign 8 times and never had it). sete dl (0f 94 c2) ->
	    //    mov dl,1 ; nop (b2 01 90): the qword at 0x3f8e98 (its first 4 bytes, the cmp's, and the last one stay).
	    {0x3f8e98, {0x00, 0x00, 0x00, 0x00, 0x0f, 0x94, 0xc2, 0x48}, {0x00, 0x00, 0x00, 0x00, 0xb2, 0x01, 0x90, 0x48}, "senales con el anfitrion en forma de alma"},
	};
	for (const auto& c: changes) {
		auto*   p   = reinterpret_cast<volatile long long*>(kEb + c.at);
		uint8_t cur[8] {};
		if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, reinterpret_cast<const void*>(kEb + c.at), 8)) {
			std::printf("[invocar] forma: no se pudo leer 0x%llx (%s): sin cambio\n", static_cast<unsigned long long>(c.at), c.what);
			continue;
		}
		if (std::memcmp(cur, c.now, 8) == 0) continue; // already
		if (std::memcmp(cur, c.old, 8) != 0) {
			std::printf("[invocar] forma: bytes distintos en 0x%llx (%s): sin cambio\n", static_cast<unsigned long long>(c.at), c.what);
			continue;
		}
		DWORD prev = 0;
		if (VirtualProtect(const_cast<long long*>(p), 8, PAGE_EXECUTE_READWRITE, &prev) == 0) {
			std::printf("[invocar] forma: VirtualProtect fallo en 0x%llx (%s)\n", static_cast<unsigned long long>(c.at), c.what);
			continue;
		}
		long long o = 0, n = 0;
		std::memcpy(&o, c.old, 8);
		std::memcpy(&n, c.now, 8);
		const bool ok = InterlockedCompareExchange64(p, n, o) == o;
		VirtualProtect(const_cast<long long*>(p), 8, prev, &prev);
		FlushInstructionCache(GetCurrentProcess(), const_cast<long long*>(p), 8);
		std::printf("[invocar] forma: %s %s (0x%llx, solo en memoria)\n", c.what, ok ? "permitido" : "NO cambiado", static_cast<unsigned long long>(c.at));
	}
	std::fflush(stdout);
}

// (invocar9) The host's world signs: SosSignMan::Update (@0x3f8b30) takes the signs of DSNetworkDataBase one by one
// (FUN_00679280) and files each as a 0xe0-byte copy in the map at signMan+8 (header at +0x10; node: [0] left,
// [1] parent, [2] right, +0x19 nil, +0x20 key = the entry's first qword, +0x28 the sign; FUN_003fc620). The touch
// (FUN_0028de90) keys FUN_003faae0 by the sign's +8 ("SOSID", @0x3fb1a0's debug line), not by the accountId, so the
// sign is found here by walking the map: the accountId at +0 or +8, else the only type-2 sign there. Every 5 s a log
// line says what the world holds.
uint64_t FindSign(uint64_t signs, uint64_t id, bool log) {
	const uint64_t header = Rd64(signs + 0x10);
	if (header == 0) return 0;
	const auto  nil = [](uint64_t n) { return n == 0 || Rd8(n + 0x19) != 0; };
	uint64_t    n = Rd64(header), found = 0, by_type = 0;
	int         count = 0, type2 = 0;
	std::string seen;
	for (int guard = 0; n != 0 && n != header && guard < 64; guard++) {
		const uint64_t v = Rd64(n + 0x28);
		if (v != 0) {
			const uint64_t k0 = Rd64(v), k8 = Rd64(v + 8);
			const uint8_t  t  = Rd8(v + 0x24);
			count++;
			if (seen.size() < 400) seen += " [" + std::to_string(k0) + "/" + std::to_string(k8) + " t" + std::to_string(t) + "]";
			if (k0 == id || k8 == id) found = v;
			if (t == 2) {
				type2++;
				by_type = v;
			}
		}
		const uint64_t r = Rd64(n + 0x10);
		if (!nil(r)) {
			n = r;
			for (int g = 0; g < 64 && !nil(Rd64(n)); g++) n = Rd64(n);
		} else {
			uint64_t p = Rd64(n + 8);
			for (int g = 0; g < 64 && p != 0 && p != header && n == Rd64(p + 0x10); g++) {
				n = p;
				p = Rd64(p + 8);
			}
			n = p;
		}
	}
	if (found == 0 && type2 == 1) found = by_type;
	if (log) {
		std::printf("[invocar] buscando la senal de %llu: %d senales en el mundo (%d azules)%s -> %s\n", static_cast<unsigned long long>(id), count, type2,
		            seen.c_str(), found != 0 ? "encontrada" : "no esta");
		std::fflush(stdout);
	}
	return found;
}

bool TrySummon(const std::string& acc) { // host, game thread: true when done (or impossible)
	using Touch  = void(KYTY_SYSV_ABI*)(uint64_t, uint64_t);
	using Clear  = void(KYTY_SYSV_ABI*)(uint64_t);
	static auto last_log = std::chrono::steady_clock::now() - std::chrono::seconds(10);
	const auto  t_now    = std::chrono::steady_clock::now();
	const bool  log      = t_now - last_log > std::chrono::seconds(5);
	if (log) last_log = t_now;
	const uint64_t ev    = Rd64(kEb + 0x27b27a0);
	const uint64_t signs = ev != 0 ? Rd64(ev + 0x28) : 0;
	if (signs == 0) {
		if (log) std::printf("[invocar] buscando la senal de %s: sin gestor de senales ahora\n", acc.c_str());
		return false;
	}
	const uint64_t sign = FindSign(signs, std::strtoull(acc.c_str(), nullptr, 10), log);
	if (sign == 0) return false; // not here yet: the next getSummonSigns (5-10 s)
	// (invocar7) the sign is NOT moved: its position goes into customData1 and the guest compares it with its own
	// (the server already put both at the host's spot, op "posicion")
	reinterpret_cast<Touch>(kEb + 0x3fa0c0)(signs, sign);
	reinterpret_cast<Clear>(kEb + 0x3fbb60)(signs);
	std::printf("[invocar] invocando a %s (su senal invisible, tocada por el emulador)\n", acc.c_str());
	std::fflush(stdout);
	return true;
}

void GameThreadTick() { // (Libs::Network::Online::SetGameThreadHook) the game's matching thread, every Update
	static auto last = std::chrono::steady_clock::now();
	const auto  now  = std::chrono::steady_clock::now();
	if (now - last < std::chrono::milliseconds(250)) return;
	last = now;
	{ // (repetir1) After a session (summoned, died, back home) the player could not summon nor be summoned again
	  // (logs A 20261201-021821 / B 20261201-022032: B asked getSummonSigns once and never again; its next sign "estado 0").
	  // Ghidra: the sign query FUN_0065fac0 skips while the sign manager's region *(mgr+0x26c) < 0, and FUN_006798f0 puts no
	  // sign then either. That region is set only by DsSessionManagerImp::Update (@0x647c53) -> FUN_0067ad60(wrapper,
	  // *(chr+0x674)) when the player's region CHANGES from the one it cached (net+0x1ec); the wrapper's manager is
	  // *(w+0x20) (when *(w+0x30)) or w+8, and a manager that became the active one after the session still has the -1 of
	  // its constructor (@0x66c4a3) while the region did not change. So: when the active manager's region differs from
	  // the player's, the game's own FUN_0067ad60 sets it (it also clears that manager's own sign state, as the game does).
		const uint64_t w   = reinterpret_cast<uint64_t(KYTY_SYSV_ABI*)()>(kEb + 0x67eb70)();
		uint64_t       lv2 = w != 0 ? Rd64(w + 0x20) : 0;
		if (w != 0 && (lv2 == 0 || Rd8(w + 0x30) == 0)) lv2 = w + 8;
		const uint64_t mgr   = lv2 != 0 ? Rd64(lv2 + 8) : 0;
		const uint64_t world = Rd64(kEb + 0x27cf378);
		const uint64_t chr   = world != 0 ? Rd64(world + 0x258) : 0;
		{ // (repetir2) what the sign path sees, logged when it changes: FUN_006798f0 needs wrapper+0x12 == 1,
		  // mgr+0x28 != -1 and mgr+0x26c < 1000001; FUN_0065fac0 needs mgr+0x26c >= 0, no own sign (+0x11c) ...
			static std::string last;
			char b[200];
			std::snprintf(b, sizeof(b), "w=%llx lv2=%s on=%u mgr28=%d zona=%d propia=%u jugador_zona=%d sesion=%d",
			              static_cast<unsigned long long>(w), lv2 == w + 8 ? "w+8" : "w+20", lv2 ? Rd8(lv2 + 0x12) : 0u,
			              mgr ? static_cast<int>(Rd32(mgr + 0x28)) : -9, mgr ? static_cast<int>(Rd32(mgr + 0x26c)) : -9, mgr ? Rd8(mgr + 0x11c) : 0u,
			              chr ? static_cast<int>(Rd32(chr + 0x674)) : -9, g_net_state.load());
			if (last != b) {
				last = b;
				std::printf("[invocar] senales: %s\n", b);
				std::fflush(stdout);
			}
		}
		if (mgr != 0 && chr != 0 && Rd8(lv2 + 0x12) == 1) {
			const int region = static_cast<int>(Rd32(chr + 0x674));
			const int have   = static_cast<int>(Rd32(mgr + 0x26c));
			// (repetir3) a NEGATIVE zone (log A 20261201-030226: "jugador_zona=-20079" by Phalanx's room) is the game's
			// "no signs here": FUN_0065fac0 does not ask for signs while it is < 0, so the 3rd summon never saw the
			// guest's sign. While an F3 summon waits (host: a sign to touch; guest: about to put its own) the manager
			// gets the same zone as a positive number, so the F3 sign is asked for / put down there too.
			bool f3_wait = false;
			{
				std::lock_guard lock(g_m);
				f3_wait = !g_to_summon.empty() || g_counting || g_place_sign.load();
			}
			if (region < -1 && f3_wait && have != -region && Rd8(mgr + 0x11c) == 0) {
				reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t, int)>(kEb + 0x67ad60)(lv2, -region);
				std::printf("[invocar] zona sin senales (%d): para la invocacion F3 se usa %d (FUN_0067ad60)\n", region, -region);
				std::fflush(stdout);
			} else if (region >= 0 && have != region && Rd8(mgr + 0x11c) == 0 && g_net_state.load() != 6) {
				reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t, int)>(kEb + 0x67ad60)(lv2, region);
				std::printf("[invocar] gestor de senales sin zona (%d): puesta la del jugador %d (FUN_0067ad60), ya puede invocar y ser invocado\n", have, region);
				std::fflush(stdout);
			}
		}
	}
	{ // (salir1)
		const uint64_t net = Rd64(kEb + 0x282aa30);
		const int      st  = net != 0 ? static_cast<int>(Rd32(net + 0x74)) : 0;
		g_net_state        = st;
		RescueTick(st, now); // (invfall1)
		{ // (flags1) The world's event flags, to see whose world state a guest plays with: a bit array at *(0x27bf328)
		  // (IsCompleteEvent @0x213ab0 -> FUN_002a7550: bit N of byte N >> 3, N < 0x4680). Logged on entering a session
		  // (host or guest) and every 30 s in it. 0: castle gate lever; 240-242: the 1-1 host-only light fogs; 4096:
		  // Phalanx dead; 670: the 1-2 host-only light fog (the tunnel past Phalanx's archstone, the dragon's road).
			static int  last_st   = 0;
			static auto next_flags = std::chrono::steady_clock::time_point {};
			const bool  in_session = st == 3 || st == 6;
			if (in_session && (last_st != st || now >= next_flags)) {
				next_flags        = now + std::chrono::seconds(10);
				const uint64_t ef = Rd64(kEb + 0x27bf328);
				const auto     fl = [ef](int n) { return ef != 0 && n < 0x4680 ? (Rd8(ef + static_cast<uint64_t>(n >> 3)) >> (n & 7)) & 1 : -1; };
				std::string spot;
				HostSpot(&spot); // (pos1) where this player stands: to place the fog the user sees against the map
				std::printf("[invocar] flags mundo (%s): 670=%d 4096=%d 0=%d 240=%d 241=%d 242=%d 110=%d 4224=%d pos=%s\n", st == 6 ? "invitado" : "anfitrion",
				            fl(670), fl(4096), fl(0), fl(240), fl(241), fl(242), fl(110), fl(4224), spot.c_str());
				std::fflush(stdout);
			}
			last_st = st;
		}
		{ // (rando-visita) back to my own sala key when the visit's session is over (guest 4/6/7 -> 0)
			static bool visit_in = false;
			if (!g_sala_visit.load()) visit_in = false;
			else if (st != 0 && st != 3) visit_in = true;
			else if (visit_in && st == 0) {
				visit_in = false;
				EndSalaVisit("sesion del invitado cerrada");
			}
		}
		{ // (duelo2) my death in a duel
			static bool was_in = false, dead_sent = false;
			const bool  in_session = st == 3 || st == 6;
			if (g_in_duel.load() && in_session) {
				was_in = true;
				const uint64_t wd = Rd64(kEb + 0x27cf378), cd = wd ? Rd64(wd + 0x258) : 0;
				const int      hp = cd ? static_cast<int>(Rd32(cd + 0x710)) : 1;
				if (hp < 1 && !dead_sent) {
					dead_sent = true;
					std::lock_guard lock(g_m);
					Queue("duelo_muerte", "", false);
					std::printf("[duelo] has muerto en el duelo: se avisa al servidor\n");
					std::fflush(stdout);
				}
			} else if (was_in && !in_session) { // the duel's session is over
				if (!dead_sent) { // (duelo4) left without dying (back home, dismissed, cut): the duel closes, no win
					std::lock_guard lock(g_m);
					Queue("duelo_fin", "", false);
					std::printf("[duelo] sesion del duelo terminada sin morir: se cierra sin victoria\n");
					std::fflush(stdout);
				}
				was_in = false, dead_sent = false;
				g_in_duel = false;
			}
		}
		// (grupo2) The game's Network > Password: a bpe string at net+0x2e8 (+0 bytes, +8 length), used while the byte
		// net+0x308 is on (the sign query FUN_0065fac0 @0x65fd7f: "*(net+0x2f0) != 0 & *(net+0x308)", then
		// r8 = net+0x2e8 -> FUN_00662ca0 writes "password":"p<it>"). Off or empty: the public group.
		if (net != 0) {
			std::string    group = On::kPublicGroup;
			const uint64_t data = Rd64(net + 0x2e8), len = Rd64(net + 0x2f0);
			if (Rd8(net + 0x308) != 0 && data != 0 && len > 0 && len <= 64) {
				char buf[65] {};
				if (Libs::LibKernel::Memory::NativeGuardedRead(buf, reinterpret_cast<const void*>(data), len)) group.assign(buf, len);
			}
			if (group != On::InvokeGroup()) {
				On::SetInvokeGroup(group);
				std::printf("[invocar] contrasena de grupo: %s\n", group == On::kPublicGroup ? "todojuegos67 (publica)" : "propia (Ajustes > Red)");
				std::fflush(stdout);
			}
		}
		if (g_leave.exchange(false)) {
			using Leave = void(KYTY_SYSV_ABI*)(uint64_t);
			if (st == 6) {
				std::printf("[invocar] volver a tu mundo: salida de la sesion del invitado (FUN_00644e90)\n");
				reinterpret_cast<Leave>(kEb + 0x644e90)(net);
			} else if (st == 3) {
				std::printf("[invocar] despedir a los invitados: el anfitrion cierra la sala (LeaveSession FUN_006449a0)\n");
				reinterpret_cast<Leave>(kEb + 0x6449a0)(net);
			} else {
				std::printf("[invocar] salir: no estas en una sesion (estado %d)\n", st);
			}
			std::fflush(stdout);
		}
	}
	static bool rules = false;
	if (!rules) {
		rules = true;
		FormRules();
	}
	bool place = g_place_sign.load();
	if (place) { // (destino1) the host's spot comes from the server a few seconds after "Si" (the host sends it when it
	             // sees the answer, polling every 2 s; log A 20261201-015034: "sitio propio (sin destino del servidor)"):
	             // up to 10 s more for it, then the sign goes down anyway (own spot)
		std::lock_guard lock(g_m);
		if (g_dest.empty() && now - g_count_start < std::chrono::seconds(15)) place = false;
	}
	if (place && g_place_sign.exchange(false)) {
		PlaceInvisibleSign();
		std::lock_guard lock(g_m);
		g_sign_since = now;
		g_sign_check = true;
	}
	if (g_need_spot.exchange(false)) { // (invocar7) a guest accepted: where it will appear
		std::string spot;
		if (HostLoadInfo(&spot) || HostSpot(&spot)) { // (invfall1) position + facing + map uid + zone; else only x,y,z
			std::lock_guard lock(g_m);
			Queue("posicion", spot, false);
			std::printf("[invocar] tus invitados apareceran en %s\n", spot.c_str());
		} else {
			g_need_spot = true; // no player yet: the next tick
		}
	}
	std::string acc;
	{
		std::lock_guard lock(g_m);
		while (!g_to_summon.empty() && now > g_to_summon.front().second) {
			std::printf("[invocar] la senal de %s no llego en 90 s: invocacion cancelada\n", g_to_summon.front().first.c_str());
			g_in_duel = false; // (duelo2) a duel that never started: a later co-op death is not a duel's
			g_notices.push_back({g_to_summon.front().first, I18n::T("No ha llegado su señal en 90 s: invocación cancelada")});
			g_to_summon.pop_front();
		}
		if (!g_to_summon.empty()) acc = g_to_summon.front().first;
		if (g_sign_check && now - g_sign_since > std::chrono::seconds(90)) { // (invocar7) the guest side
			g_sign_check = false;
			uint64_t w = reinterpret_cast<uint64_t(KYTY_SYSV_ABI*)()>(kEb + 0x67eb70)();
			uint64_t lv2 = w != 0 ? Rd64(w + 0x20) : 0;
			if (w != 0 && (lv2 == 0 || Rd8(w + 0x30) == 0)) lv2 = w + 8;
			const uint64_t mgr = lv2 != 0 ? Rd64(lv2 + 8) : 0;
			if (mgr != 0 && Rd8(mgr + 0x11c) == 1) { // its sign is still waiting: nobody summoned it
				// (invocar9) taken away as the game does (FUN_00679970: FUN_006639e0 type 4 -> deleteSummonSign, +0x11c
				// 0); else this player could never host: its own sign stops its getSummonSigns (@0x65fac0)
				reinterpret_cast<void(KYTY_SYSV_ABI*)(uint64_t)>(kEb + 0x679970)(lv2);
				std::printf("[invocar] en 90 s %s no te ha invocado: senal invisible retirada\n", g_join_host.c_str());
				RandoMsb::ClearVisit("no te ha invocado en 90 s"); // (rando-visita)
				EndSalaVisit("no te ha invocado en 90 s");
				g_in_duel = false; // (duelo2)
				g_notices.push_back({g_join_host, I18n::T("No ha podido invocarte en 90 s")});
			} else {
				std::printf("[invocar] 90 s: tu senal para %s ya no esta (invocado o retirada)\n", g_join_host.c_str());
			}
		}
	}
	if (!acc.empty() && TrySummon(acc)) {
		std::lock_guard lock(g_m);
		if (!g_to_summon.empty() && g_to_summon.front().first == acc) g_to_summon.pop_front();
	}
}

bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_INVOCAR"); // (release1) on by default online; KYTY_INVOCAR=0 turns it off
		return v == nullptr || v[0] != '0';
	}();
	return on && g_saved.multiplayer && !g_saved.online_name.empty() && !g_saved.online_password.empty();
}
bool Prompting() {
	std::lock_guard lock(g_m);
	return !g_inbox.empty();
}
bool Joining() { // (invocar6) the countdown or the "entrando" card after it
	std::lock_guard lock(g_m);
	return g_counting || (g_waiting && std::chrono::steady_clock::now() < g_wait_until);
}
bool CupShowing() { // (ronda1)
	std::lock_guard lock(g_m);
	return g_cup_on || !g_cups.empty();
}
bool Visible() { return Enabled() && (g_panel.load() || Joining() || CupShowing() || Regalo::Showing() || Pvp::Showing()); }

// (ronda1) The cup: gold, drawn (bowl, handles, stem, base, a star), with a glow behind.
void DrawCup(ImDrawList* dl, ImVec2 c, float s, float glow) {
	const ImU32 gold = IM_COL32(236, 190, 80, 255), dark = IM_COL32(150, 105, 30, 255), lite = IM_COL32(255, 236, 170, 255);
	for (int k = 6; k >= 1; k--) dl->AddCircleFilled(c, s * (0.9f + 0.12f * k), IM_COL32(255, 210, 110, static_cast<int>(14 * glow)), 48);
	const ImVec2 b0 {c.x - s * 0.55f, c.y - s * 0.75f}, b1 {c.x + s * 0.55f, c.y - s * 0.75f};
	dl->PathClear(); // the bowl
	dl->PathLineTo(b0);
	dl->PathBezierCubicCurveTo({c.x - s * 0.55f, c.y + s * 0.05f}, {c.x - s * 0.25f, c.y + s * 0.25f}, {c.x, c.y + s * 0.25f}, 16);
	dl->PathBezierCubicCurveTo({c.x + s * 0.25f, c.y + s * 0.25f}, {c.x + s * 0.55f, c.y + s * 0.05f}, b1, 16);
	dl->PathFillConvex(gold);
	dl->AddRectFilled({b0.x - s * 0.04f, b0.y - s * 0.06f}, {b1.x + s * 0.04f, b1.y + s * 0.04f}, dark, s * 0.03f); // the rim
	dl->AddBezierCubic({b0.x, c.y - s * 0.62f}, {c.x - s * 0.95f, c.y - s * 0.62f}, {c.x - s * 0.95f, c.y - s * 0.05f}, {c.x - s * 0.38f, c.y + s * 0.05f}, gold, s * 0.08f, 20);
	dl->AddBezierCubic({b1.x, c.y - s * 0.62f}, {c.x + s * 0.95f, c.y - s * 0.62f}, {c.x + s * 0.95f, c.y - s * 0.05f}, {c.x + s * 0.38f, c.y + s * 0.05f}, gold, s * 0.08f, 20);
	dl->AddRectFilled({c.x - s * 0.07f, c.y + s * 0.22f}, {c.x + s * 0.07f, c.y + s * 0.55f}, dark); // the stem
	dl->AddRectFilled({c.x - s * 0.38f, c.y + s * 0.55f}, {c.x + s * 0.38f, c.y + s * 0.68f}, gold, s * 0.03f); // the base
	dl->AddRectFilled({c.x - s * 0.48f, c.y + s * 0.68f}, {c.x + s * 0.48f, c.y + s * 0.8f}, dark, s * 0.03f);
	// a star on the bowl
	ImVec2 pts[10];
	for (int i = 0; i < 10; i++) {
		const float a = -1.5707963f + i * 0.6283185f, r = (i % 2 == 0 ? 0.2f : 0.09f) * s;
		pts[i] = {c.x + std::cos(a) * r, c.y - s * 0.32f + std::sin(a) * r};
	}
	dl->AddConcavePolyFilled(pts, 10, lite);
	dl->AddLine({c.x - s * 0.4f, c.y - s * 0.6f}, {c.x - s * 0.3f, c.y - s * 0.05f}, IM_COL32(255, 255, 255, static_cast<int>(90 * glow)), s * 0.04f); // the shine
}

void Queue(const char* op, const std::string& arg, bool yes) { // (g_m held)
	g_ops.push_back({op, arg, yes ? "1" : "0"});
}

// (rando-visita) Entering |host|'s world: its randomizer world "<seed>|<difficulty>|<worlds>" ("" = none) goes to
// local/rando-msb.h, which serves it at the load the game makes on joining and serves mine again when I come back.
void VisitHost(const std::string& host, const std::string& world, bool known, const std::string& key) {
	if (!known) return; // an older server: same sala only, my own world is the host's
	if (!RandoMsb::VisitReady()) {
		if (!world.empty()) std::printf("[invocar] %s tiene randomizer y tu partida no puede usarlo en vivo (sin randomizer online)\n", host.c_str());
		return;
	}
	const char* mine = std::getenv("KYTY_DS_SALA_MUNDO");
	if (mine != nullptr && world == mine) {
		std::printf("[rando] %s tiene tu mismo randomizer (%s): nada que cambiar\n", host.c_str(), mine);
		std::fflush(stdout);
		return;
	}
	if (world.empty() && !RandoMsb::Enabled()) return; // (rando-pasivo) los dos sin randomizer: nada que cambiar
	std::string seed;
	int         diff  = 2;
	bool        cross = false;
	if (!world.empty()) {
		const auto a = world.find('|'), b = a == std::string::npos ? a : world.find('|', a + 1);
		if (a == std::string::npos || b == std::string::npos) {
			std::printf("[rando] mundo de %s no reconocido (%s): sigues con el tuyo\n", host.c_str(), world.c_str());
			std::fflush(stdout);
			return;
		}
		seed  = world.substr(0, a);
		diff  = std::atoi(world.substr(a + 1, b - a - 1).c_str());
		cross = world.substr(b + 1) == "1";
	}
	RandoMsb::SetVisit(host, seed, diff, cross);
	// The game's own matching (signs, session) goes by block XOR sala key: the guest's sign must be in the host's blocks.
	Libs::Network::Online::SetSalaVisit(true, key.empty() ? 0u : static_cast<uint32_t>(std::strtoul(key.c_str(), nullptr, 16)));
	g_sala_visit = true;
}
void EndSalaVisit(const char* why) { // (rando-visita)
	if (!g_sala_visit.exchange(false)) return;
	Libs::Network::Online::SetSalaVisit(false, 0);
	std::printf("[rando] visita terminada (%s): tu sala y tu randomizer\n", why);
	std::fflush(stdout);
}

// The worker: one call every 2 s ("lista"), or at once for an invitation / an answer.
void Start() {
	if (!Enabled() || g_started.exchange(true)) return;
	const std::string name = g_saved.online_name, pass = g_saved.online_password;
	std::printf("[invocar] activo (KYTY_INVOCAR=1): F3 lista de jugadores en el juego, cuenta %s\n", name.c_str());
	Libs::Network::Online::SetGameThreadHook(&GameThreadTick); // (invocar6)
	On::SetRandoAdopta(RandoMsb::VisitReady()); // (rando-visita)
	if (RandoMsb::VisitReady()) std::printf("[rando] online: puedes entrar en mundos con otro randomizer o sin el (se usa el del anfitrion mientras estas alli)%s\n",
	                                        RandoMsb::Enabled() ? "" : " [pasivo: tu mundo, original]");
	SoulsUi::Bell::Prepare(); // (souls-ui) the countdown's bells made now, on a worker thread (never at the countdown)
	::Port::Ping::Start(+[] { return On::ServerHost(); }, +[] { return ::Libs::Network::Online::Token(); }); // (ping1)
	std::fflush(stdout);
	std::thread([name, pass] {
		const std::string host = On::ServerHost() + ":" + std::to_string(On::kDefaultPort);
		size_t            last_count = static_cast<size_t>(-1);
		for (;;) {
			std::array<std::string, 3> op {"lista", "", "0"};
			{
				std::lock_guard lock(g_m);
				if (!g_ops.empty()) {
					op = g_ops.front();
					g_ops.pop_front();
				} else if (std::string arg; Regalo::TakeOp(&arg)) { // (regalo1) a gift given: tell the server
					op = {"regalo", arg, "0"};
				}
			}
			const bool        invite = op[0] == "invitar";
			On::InvokeState   st;
			std::string       err;
			const std::string inv_id = invite ? (op[2] == "1" ? std::string("invasion") : std::string()) : op[1]; // (duelo1)
			const bool        ok = On::Invoke(host, name, OnlinePass::Get(pass), op[0], invite ? op[1] : std::string(), inv_id, op[2] == "1", &st, &err);
			bool              more = false;
			{
				std::lock_guard lock(g_m);
				if (!ok) {
					g_error = I18n::T(err.c_str()); // (invocar8) the server's answer in the menu's language
					if (invite) g_sent_id.clear(), g_sent_to.clear();
					std::printf("[invocar] %s: %s\n", op[0].c_str(), err.c_str());
				} else {
					g_error.clear();
					g_online = st.online;
					g_levels = st.levels; // (nivel1)
					g_duel_wins = st.duel_wins; // (duelo2)
					{ // (ping1) the players' pings (ds-ping.cpp): who to echo end to end, their RTT to the relay, the session
						std::vector<::Port::Ping::PeerInfo> pi;
						for (const auto& [pn, pp]: st.pings)
							pi.push_back({pn, std::strtoull(pp.account.c_str(), nullptr, 10), pp.ms, pp.jitter, pp.loss, pp.session});
						::Port::Ping::SetPeers(pi);
					}
					if (!st.dest.empty()) g_dest = st.dest; // (invocar11)
					Pvp::OnState(st.pvp, name); // (pvp1)
					for (const auto& c: st.cups) { // (ronda1)
						std::string names;
						for (const auto& n: c.winners) names += (names.empty() ? "" : ", ") + n;
						std::printf("[ronda] copa: %s%s con %lld puntos\n", c.winners.size() > 1 ? "empate entre " : "gana ", names.c_str(), c.points);
						g_cups.push_back(c);
						if (std::find(c.winners.begin(), c.winners.end(), name) != c.winners.end()) Regalo::CupWon(); // (regalo1)
					}
					if (st.points >= 0) g_my_points = st.points;
					g_have_list = true;
					if (invite) {
						g_sent_id = st.id;
						std::printf("[invocar] invitacion enviada a %s\n", op[1].c_str());
					}
					if (op[0] == "cancelar") g_sent_id.clear(), g_sent_to.clear();
					if (op[0] == "responder" && !st.invader.empty()) { // (duelo1) I accepted a duel: I am the host of it
						g_to_summon.emplace_back(st.invader, std::chrono::steady_clock::now() + std::chrono::seconds(90));
						g_need_spot = true;
						g_in_duel   = true; // (duelo2)
						std::printf("[duelo] esperando la senal roja de %s para traerlo\n", st.invader.c_str());
					}
					// the inbox: the server's list (an answered one is gone there too); keep the order of arrival
					std::deque<On::Invitation> next;
					for (const auto& i: st.invitations) {
						bool known = false;
						for (const auto& o: g_inbox) known = known || o.id == i.id;
						if (!known) {
							std::printf(i.invasion ? "[duelo] %s te desafia a un duelo (aviso en pantalla hasta que contestes)\n"
							                       : "[invocar] %s te pide ayuda (aviso no modal; se contesta abriendo la lista: F3 o Select+R3 1 s)\n", i.from.c_str());
							std::lock_guard tl(ChatUi::g_cm);
							ChatUi::Chime(false);
							// (f3-solo) a toast that takes no input; the Si/No card is drawn (and takes the pad) only in the list
							ChatUi::Toast(i.from, I18n::T(i.invasion ? "Te desafía a un duelo · F3 o Select + R3 (1 s) para contestar"
							                                         : "Te pide ayuda · F3 o Select + R3 (1 s) para contestar"), true);
						}
					}
					for (const auto& o: g_inbox)
						for (const auto& i: st.invitations)
							if (o.id == i.id) next.push_back(o);
					for (const auto& i: st.invitations) {
						bool have = false;
						for (const auto& o: next) have = have || o.id == i.id;
						if (!have) next.push_back(i);
					}
					g_inbox = std::move(next);
					for (const auto& a: st.answers) {
						std::printf(a.invasion ? "[duelo] %s %s tu duelo\n" : "[invocar] %s %s tu invocacion\n", a.who.c_str(), a.yes ? "acepta" : "rechaza");
						{
							std::lock_guard tl(ChatUi::g_cm);
							ChatUi::Toast(a.who, a.invasion ? (a.yes ? I18n::T("Ha aceptado tu duelo") : I18n::T("Ha rechazado tu duelo"))
							                                : (a.yes ? I18n::T("Ha aceptado tu invocación") : I18n::T("Ha rechazado tu invocación")), a.yes);
						}
						if (a.id == g_sent_id) g_sent_id.clear(), g_sent_to.clear();
						if (a.yes) g_panel = false; // (f3-cierra1) accepted: the summon / duel starts with the list closed
						if (a.yes && a.invasion) { // (duelo1) I am the red: 5 s, then my red sign for that host
							VisitHost(a.who, a.world, a.world_known, a.world_key); // (rando-visita)
							g_join_host   = a.who;
							g_dest.clear();
							g_sign_type   = 1;
							g_count_start = std::chrono::steady_clock::now();
							g_counting    = true;
							g_last_beep   = 0;
							SoulsUi::Bell::Play(); // (souls-ui) the countdown's bells, whole
							g_waiting     = false;
							std::printf("[duelo] entrando en el mundo de %s como fantasma rojo\n", a.who.c_str());
						} else if (a.yes && !a.account.empty()) {
							g_in_duel = false; // (duelo2) a co-op summon // (invocar6) its invisible sign comes; summoned on arrival
							g_to_summon.emplace_back(a.account, std::chrono::steady_clock::now() + std::chrono::seconds(90));
							g_need_spot = true; // (invocar7) before its countdown ends (5 s)
							std::printf("[invocar] esperando la senal invisible de %s para invocarlo\n", a.who.c_str());
						}
					}
					if (st.online.size() != last_count) {
						last_count = st.online.size();
						std::string names;
						for (const auto& n: st.online) names += (names.empty() ? "" : ", ") + n;
						std::printf("[invocar] en el juego ahora: %zu (%s)\n", st.online.size(), names.c_str());
					}
				}
				std::fflush(stdout);
				more = !g_ops.empty();
			}
			if (ok) Regalo::OnState(st, op[0]); // (regalo1) what is owed / confirmed (outside g_m)
			else Regalo::OnFail(op[0]);
			Bump();
			std::this_thread::sleep_for(std::chrono::milliseconds(more ? 100 : 2000));
		}
	}).detach();
}

// (tutorial1) In the tutorial the game has no online area: its /dsgame requests carry block 0xFFFFFFFF (-1; a player,
// 12-02: the server took the invitation and "invoca", but no phantom can come). The last block the game sent says it
// (libs/network.cpp); none sent yet (0) or a real block: as always.
constexpr const char* kTutorialText = "En el tutorial no se puede jugar online. Llega al Nexo y a Boletaria para invocar.";
bool InTutorial() {
	return Libs::Network::Online::LastGameBlock() == 0xFFFFFFFFu;
}

void Answer(bool yes) { // (g_m held)
	if (g_inbox.empty()) return;
	const On::Invitation i = g_inbox.front();
	g_inbox.pop_front();
	g_choice = 0;
	g_panel  = false; // (f3-cierra1) answering closes the list too: it is not drawn again under the countdown / the cup
	if (yes && InTutorial()) { // (tutorial1) a notice instead of going: the inviter gets a "no" (not left waiting)
		Queue("responder", i.id, false);
		std::printf("[invocar] bloqueado: aceptar a %s desde el tutorial (sin area online, bloque -1); se responde NO\n", i.from.c_str());
		std::fflush(stdout);
		std::lock_guard tl(ChatUi::g_cm);
		ChatUi::Toast(i.from, I18n::T(kTutorialText), false);
		return;
	}
	Queue("responder", i.id, yes);
	std::printf("[invocar] respondes %s a %s\n", yes ? "SI" : "NO", i.from.c_str());
	std::fflush(stdout);
	if (yes && i.invasion) return; // (duelo1) a duel: the challenger comes to my world (its red sign; the server says whose)
	if (yes) { // (invocar6) 5, 4, 3, 2, 1 on screen; then the invisible sign (the game thread), then the host's fog
		g_sign_type   = 2;
		g_in_duel     = false; // (duelo2) a co-op summon
		VisitHost(i.from, i.world, i.world_known, i.world_key); // (rando-visita)
		g_join_host   = i.from;
		g_dest.clear(); // (destino1) a spot from an earlier summon is not this host's
		g_count_start = std::chrono::steady_clock::now();
		g_counting    = true;
		g_last_beep   = 0;
		g_waiting     = false;
		SoulsUi::Bell::Play(); // (souls-ui) the countdown's bells, whole
	}
}

// (salir1) The top row of the list: guest "Volver a tu mundo", host "Despedir a los invitados", else none.
int LeaveRow() {
	const int st = g_net_state.load();
	return st == 6 ? 1 : st == 3 ? 2 : 0;
}

// (mando1) START + X (Cross / A) on the pad opens / closes the list. START is kept back while held: with X it was the
// combo (the game sees neither); released alone, it is given to the game then (down now, up 100 ms later, so the game's
// pad read sees the press). Those copies go through: counted in g_pass_* (mando2: not a mark in the event's padding,
// which SDL leaves uninitialised in its own pad events, so a real press could look like a copy).
std::atomic<int> g_pass_start {0}, g_pass_axis {0};
void GiveStart(SDL_JoystickID which) { // (SDL's timers are not initialised here: a short thread for the release)
	SDL_Event down {};
	down.type             = SDL_CONTROLLERBUTTONDOWN;
	down.cbutton.type     = SDL_CONTROLLERBUTTONDOWN;
	down.cbutton.which    = which;
	down.cbutton.button   = SDL_CONTROLLER_BUTTON_START;
	down.cbutton.state    = SDL_PRESSED;
	g_pass_start += 2;
	SDL_PushEvent(&down);
	std::thread([down] {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		SDL_Event up       = down;
		up.type            = SDL_CONTROLLERBUTTONUP;
		up.cbutton.type    = SDL_CONTROLLERBUTTONUP;
		up.cbutton.state   = SDL_RELEASED;
		SDL_PushEvent(&up);
	}).detach();
}
// Opening the list from the pad: the game is told the left stick is at rest (the list takes the stick while open).
void StickRest(SDL_JoystickID which) {
	for (const auto axis: {SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY}) {
		SDL_Event ev {};
		ev.type           = SDL_CONTROLLERAXISMOTION;
		ev.caxis.type     = SDL_CONTROLLERAXISMOTION;
		ev.caxis.which    = which;
		ev.caxis.axis     = static_cast<Uint8>(axis);
		ev.caxis.value    = 0;
		g_pass_axis++;
		SDL_PushEvent(&ev);
	}
}

// (pvp1) The rows of players (or, in the Sala PVP tab, of salas) the list shows. g_m held.
size_t ListCount() { return g_mode.load() == 2 ? Pvp::RowCount() : g_online.size(); }
// The list's action keys, keyboard and pad alike (g_m held). dir: -1 up, +1 down; 'e' Enter / X; 'd' Supr; 'c' close.
void ListKey(int dir, char act) {
	const int lr   = LeaveRow() != 0 ? 1 : 0;
	const int n    = static_cast<int>(ListCount());
	const int rows = n + lr + 3 + (BossRush::Enabled() ? 1 : 0); // (voz1) + the "Micro" row; (voz-vol) + the two volume rows; (bossrush3) + the "Boss Rush" row, last
	if (dir != 0) g_sel = rows > 0 ? (g_sel + rows + dir) % rows : 0;
	if (act == 'e' && g_mode.load() == 2 && g_sel - lr >= 0 && g_sel - lr < n) { // (pvp1) the Sala PVP tab's rows
		Pvp::Choose(static_cast<size_t>(g_sel - lr));
		return;
	}
	if (act == 'm' && g_mode.load() != 2 && g_sel - lr >= 0 && g_sel - lr < n) VozUi::ToggleMute(g_online[static_cast<size_t>(g_sel - lr)]); // (voz1)
	if (act == 'e') {
		if (g_sel == lr + n) { // (voz2) my microphone Silenciado <-> Activo (saved in settings.ini)
			VozUi::ToggleMic();
		} else if (lr == 1 && g_sel == 0) {
			g_leave = true;
			g_panel = false;
			std::printf("[invocar] elegido: %s\n", LeaveRow() == 1 ? "volver a tu mundo" : "despedir a los invitados");
			std::fflush(stdout);
		} else if (g_sent_id.empty() && g_sent_to.empty() && g_sel - lr >= 0 && g_sel - lr < n && InTutorial()) {
			// (tutorial1) nothing is sent; the list stays open with its notice (Draw)
			std::printf("[invocar] bloqueado: invitar a %s desde el tutorial (sin area online, bloque -1)\n", g_online[static_cast<size_t>(g_sel - lr)].c_str());
			std::fflush(stdout);
		} else if (g_sent_id.empty() && g_sent_to.empty() && g_sel - lr >= 0 && g_sel - lr < n) {
			g_sent_to = g_online[static_cast<size_t>(g_sel - lr)];
			Queue("invitar", g_sent_to, g_mode.load() == 1); // (duelo1) the Invasion tab: a duel
			g_panel = false; // (f3-cierra1) the list closes as soon as the invitation goes (F3 again to withdraw it)
			std::printf("[invocar] lista cerrada: invitacion enviada a %s\n", g_sent_to.c_str());
			std::fflush(stdout);
		}
	}
	if (act == 'd' && !g_sent_id.empty()) Queue("cancelar", g_sent_id, false);
	if (act == 'c') g_panel = false;
}

// (bossrush3) The "Boss Rush" row (last, under the Micro row and the (voz-vol) two volume rows) is chosen:
// BossRush::OnEvent (before ours) opens its panel.
bool BossRowSelected() {
	std::lock_guard lock(g_m);
	return BossRush::Enabled() && g_panel.load() && g_inbox.empty() && g_sel == (LeaveRow() != 0 ? 1 : 0) + static_cast<int>(ListCount()) + 3;
}

// (voz-vol) Left / Right (D-pad left / right) on the "Volumen del juego" / "Volumen de las voces" rows (under Micro):
// that volume -/+ 10 %. true: done (elsewhere Left / Right still change the tab). g_m held.
bool VolumeKey(int dir) {
	const int micro = (LeaveRow() != 0 ? 1 : 0) + static_cast<int>(ListCount());
	if (g_sel == micro + 1) VozUi::StepGameVolume(dir);
	else if (g_sel == micro + 2) VozUi::StepVoiceVolume(dir);
	else return false;
	return true;
}

// (f3-solo) The ONLY way the list opens (g_panel = true nowhere else): F3 on the keyboard, or the pad's Select / touch
// pad + R3 held 1 s (BossRush::Tick -> PadToggle). Each opening / closing is logged with the path that did it. Before,
// START + Cross (A) opened it too: both are the game's buttons (START its menu, Cross attack / use), so pressed together
// while playing the list could appear without wanting it. g_m held.
void TogglePanel(const char* how) {
	g_panel = !g_panel.load();
	g_sel   = 0;
	std::printf("[invocar] lista %s (por: %s)\n", g_panel.load() ? "abierta" : "cerrada", how);
	std::fflush(stdout);
}
// (f3-solo) The pad's way (BossRush::Tick, after Select / touch pad + R3 held 1 s; that R3 never reached the game).
void PadToggle(int pad) {
	{
		std::lock_guard lock(g_m);
		TogglePanel("mando: Select/panel tactil + R3 mantenidos 1 s");
		if (g_panel.load() && pad >= 0) StickRest(static_cast<SDL_JoystickID>(pad));
	}
	Bump();
}

// Window thread. true: the event is ours (it does not reach the game).
// (voz-mute) The F3 list's mic buttons (one per player row), in the overlay's pixels, as last drawn (under g_m): a left
// click on one mutes / unmutes that player (only with the mouse free: F7). Drawn and read under g_m.
struct MicHit {
	float       x0, y0, x1, y1;
	std::string name;
};
std::vector<MicHit> g_mic_hits;
bool SameName(const std::string& a, const std::string& b) {
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); i++)
		if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
	return true;
}
bool OnEvent(const SDL_Event& e) {
	if (!Enabled()) return false;
	static bool           start_held = false, start_used = false, a_eaten = false, x_talk = false;
	static SDL_JoystickID start_pad  = 0;
	static int            stick_dir  = 0;
	std::lock_guard lock(g_m);
	const bool prompt = !g_inbox.empty();
	if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT && g_panel.load() && !prompt && g_mode.load() != 2 &&
	    SDL_GetRelativeMouseMode() == SDL_FALSE) { // (voz-mute) a click on a player's mic: Silenciar / Quitar silencio
		const float mx = static_cast<float>(e.button.x), my = static_cast<float>(e.button.y);
		for (const auto& h: g_mic_hits)
			if (mx >= h.x0 && mx <= h.x1 && my >= h.y0 && my <= h.y1) {
				VozUi::ToggleMute(h.name);
				Bump();
				return true;
			}
		return false;
	}
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (prompt && g_panel.load()) { // the notice first (f3-solo: only inside the list the player opened; S / N / Enter are
			                               // the game's keys too, so with the list closed they stay the game's)
			if (e.key.repeat != 0 && (k == SDLK_s || k == SDLK_y || k == SDLK_n || k == SDLK_RETURN)) return true;
			if (k == SDLK_s || k == SDLK_y) { Answer(true); Bump(); return true; }
			if (k == SDLK_n) { Answer(false); Bump(); return true; }
			if (k == SDLK_LEFT || k == SDLK_RIGHT) { g_choice ^= 1; Bump(); return true; }
			if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { Answer(g_choice == 0); Bump(); return true; }
		}
		if (k == SDLK_F3) {
			if (e.key.repeat == 0) TogglePanel("teclado F3");
			Bump();
			return true;
		}
		if (!g_panel.load() || prompt) return false;
		switch (k) {
			case SDLK_UP: ListKey(-1, 0); break;
			case SDLK_DOWN: ListKey(+1, 0); break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
				if (e.key.repeat == 0) ListKey(0, 'e');
				break;
			case SDLK_DELETE: ListKey(0, 'd'); break;
			case SDLK_m: ListKey(0, 'm'); break; // (voz1) mute / unmute the chosen player
			case SDLK_LEFT:
			case SDLK_RIGHT:
				if (!VolumeKey(k == SDLK_LEFT ? -1 : 1)) g_mode = (g_mode.load() + (k == SDLK_LEFT ? 2 : 1)) % 3, g_sel = 0; // (duelo1) the tab; (voz-vol) a volume row: its volume
				break;
			case SDLK_ESCAPE: ListKey(0, 'c'); break;
			default: return false;
		}
		Bump();
		return true;
	}
	// (mando2) the pad. With the list or the Si/No notice on screen none of these buttons reaches the game.
	const auto start_down = [](SDL_JoystickID which) {
		SDL_GameController* pad = SDL_GameControllerFromInstanceID(which);
		return pad != nullptr && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START) == 1;
	};
	if ((e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_CONTROLLERBUTTONUP) && e.cbutton.button == SDL_CONTROLLER_BUTTON_START &&
	    g_pass_start.load() > 0) { // our own copy of a plain START (GiveStart): the game's
		g_pass_start--;
		return false;
	}
	if (e.type == SDL_CONTROLLERBUTTONDOWN) {
		const auto b = e.cbutton.button;
		if (b == SDL_CONTROLLER_BUTTON_START) {
			// R3 + OPTIONS is the F1 menu's combo (ds-menu.cpp): left to it
			SDL_GameController* pad = SDL_GameControllerFromInstanceID(e.cbutton.which);
			if (pad != nullptr && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSTICK) == 1) return false;
			start_held = true;
			start_used = false;
			start_pad  = e.cbutton.which;
			return true;
		}
		// (f3-solo) START + Cross no longer opens the list (both are the game's buttons): Select / touch pad + R3 held 1 s
		// (voz2) START held + Square (X): my microphone Silenciado <-> Activo (neither reaches the game)
		if (b == SDL_CONTROLLER_BUTTON_X && start_held && start_down(e.cbutton.which)) {
			start_used = true;
			x_talk     = true;
			VozUi::ToggleMic();
			return true;
		}
		if (start_held && !start_down(e.cbutton.which)) start_held = false; // (its release went elsewhere)
		if (prompt && g_panel.load()) { // the notice (f3-solo: only with the list open; closed, the pad is the game's): D-pad left / right move, X = the chosen one (Si first), Circle = No
			switch (b) {
				case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
				case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: g_choice ^= 1; break;
				case SDL_CONTROLLER_BUTTON_A: a_eaten = true; Answer(g_choice == 0); break;
				case SDL_CONTROLLER_BUTTON_B: Answer(false); break;
				case SDL_CONTROLLER_BUTTON_DPAD_UP:
				case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
				case SDL_CONTROLLER_BUTTON_X:
				case SDL_CONTROLLER_BUTTON_Y: break;
				default: return false;
			}
			std::printf("[invocar] mando en el aviso: boton %d\n", static_cast<int>(b));
			std::fflush(stdout);
			Bump();
			return true;
		}
		if (!g_panel.load()) return false;
		switch (b) {
			case SDL_CONTROLLER_BUTTON_DPAD_UP: ListKey(-1, 0); break;
			case SDL_CONTROLLER_BUTTON_DPAD_DOWN: ListKey(+1, 0); break;
			case SDL_CONTROLLER_BUTTON_A:
				a_eaten = true;
				std::printf("[invocar] mando: Cruz en la fila %d\n", g_sel);
				std::fflush(stdout);
				ListKey(0, 'e');
				break;
			case SDL_CONTROLLER_BUTTON_Y: ListKey(0, 'd'); break; // Triangle / Y: withdraw my invitation
			case SDL_CONTROLLER_BUTTON_B: ListKey(0, 'c'); break;
			case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
			case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: // (voz-vol) on a volume row: its volume; elsewhere the tab
				if (VolumeKey(b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? -1 : 1)) break;
				[[fallthrough]];
			case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
			case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: g_mode = (g_mode.load() + (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? 2 : 1)) % 3, g_sel = 0; break; // (duelo1) the tab; (pvp1) three
			case SDL_CONTROLLER_BUTTON_X: ListKey(0, 'm'); break; // (voz1) Square: mute / unmute the chosen player
			default: return false;
		}
		Bump();
		return true;
	}
	if (e.type == SDL_CONTROLLERBUTTONUP) {
		const auto b = e.cbutton.button;
		if (b == SDL_CONTROLLER_BUTTON_START && start_held) {
			start_held = false;
			if (!start_used) GiveStart(start_pad); // START alone: the game's own menu, as before
			return true;
		}
		if (b == SDL_CONTROLLER_BUTTON_A && a_eaten) {
			a_eaten = false;
			return true;
		}
		if (b == SDL_CONTROLLER_BUTTON_X && x_talk) { // (voz1) the end of START + Square (its release is not the game's)
			x_talk = false;
			return true;
		}
		if (g_panel.load()) { // (f3-solo) a pending notice alone takes nothing (the list is closed)
			return b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_X || b == SDL_CONTROLLER_BUTTON_Y ||
			       b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN || b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ||
			       b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT || (g_panel.load() && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
		}
		return false;
	}
	if (e.type == SDL_CONTROLLERAXISMOTION && g_pass_axis.load() > 0 && e.caxis.value == 0 &&
	    (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)) {
		g_pass_axis--; // StickRest's copy: the game's
		return false;
	}
	if (e.type == SDL_CONTROLLERAXISMOTION && g_panel.load() && !prompt &&
	    (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)) {
		// the left stick moves the choice (once per push past half), not the character
		if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
			const int d = e.caxis.value < -16000 ? -1 : e.caxis.value > 16000 ? 1 : 0;
			if (d != 0 && d != stick_dir) {
				stick_dir = d;
				ListKey(d, 0);
				Bump();
			} else if (d == 0 && std::abs(static_cast<int>(e.caxis.value)) < 8000) {
				stick_dir = 0;
			}
		}
		return true;
	}
	return false;
}

// (souls-ui) The cards: SoulsUi::Panel (dark semi-transparent stone, bone and gold hairlines, corner brackets and rhombi,
// a crest on the top edge, the light running along the edges). `since`: seconds since it appeared.
void Card(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float unit, float since = 99.0f) {
	SoulsUi::Panel(dl, p0, p1, unit, 1.0f, static_cast<float>(Anim::Now()), since);
}

// (souls-ui) The round's end, as the games' "VICTORY ACHIEVED" / "YOU DIED" (6.5 s). Won: the screen dims at its edges
// (a vignette: the HUD stays readable), slow thin rays and a halo behind the gold cup rising into place, the central black
// band, "¡VICTORIA EN DUELO!" / "COPA GANADOR RONDA" in Cinzel shaded gold with a glow, a short flash and its spacing
// opening slowly, a rule growing from the centre, the winners and points in Palatino, the reward ("¡Has obtenido 200
// almas!") in pale soul light, embers and soul motes rising. Lost: the same band in dried blood, "HAS PERDIDO" in deep red
// Cinzel, who won, and the round's table between rules. All by real time, fixed font sizes.
void DrawRoundEnd(float width, float height, const Port::Online::InvokeState::Cup& cup, float t, float kLen) {
	const bool  won  = std::find(cup.winners.begin(), cup.winners.end(), g_saved.online_name) != cup.winners.end();
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const float a    = SoulsUi::Smooth(0.0f, 0.6f, t) * (1.0f - SoulsUi::Smooth(kLen - 0.8f, kLen, t));
	const float tm   = static_cast<float>(Anim::Now());
	const float open = SoulsUi::Ease(t / kLen);
	auto*       dl   = ImGui::GetForegroundDrawList();
	DsStyle::Vignette(dl, {0, 0}, {width, height}, a * 0.55f);
	std::string names;
	for (const auto& n: cup.winners) names += (names.empty() ? "" : ", ") + n;
	const float cx = std::round(width * 0.5f);
	if (!won) { // (perder1) the loser: sober, no cup, no rays
		const float       cy    = std::round(height * 0.42f);
		const std::string title = SoulsUi::Caps(I18n::T("HAS PERDIDO"));
		ImFont*           tf    = SoulsUi::TitleFor(title);
		const float       ts    = std::round(66 * unit);
		SoulsUi::Band(dl, cx, cy, std::min(width, 1500 * unit), std::round(92 * unit), a * 0.80f, {24, 4, 4});
		SoulsUi::Ash(dl, {cx - 520 * unit, cy - 160 * unit}, {cx + 520 * unit, cy + 60 * unit}, a * 0.6f, tm, 18, unit, true);
		SoulsUi::BannerTitle(dl, tf, ts, cx, std::round(cy - ts * 0.72f), title, a, t, open, SoulsUi::kBloodHi, SoulsUi::kBlood);
		float y = cy + ts * 0.42f;
		char  pts[64];
		std::snprintf(pts, sizeof(pts), " (%lld %s)", cup.points, cup.duel ? I18n::T("victorias") : I18n::T("pts"));
		const std::string who = std::string(cup.winners.size() > 1 ? I18n::T("Ganadores: ") : I18n::T("Ganador: ")) + names + pts;
		ImFont*           f   = SoulsUi::TextFor(who + names);
		const float       ws  = std::round(30 * unit);
		const float       wrap = width * 0.8f;
		const ImVec2      wsz = f->CalcTextSizeA(ws, FLT_MAX, wrap, who.c_str());
		y += 22 * unit;
		SoulsUi::Ink(dl, f, ws, {cx - wsz.x * 0.5f, y}, DsStyle::C(DsStyle::kBone, a), who, wrap);
		y += wsz.y + 18 * unit;
		// the round's table: everybody by points (ties share the place), between two rules
		const float rs = std::round(25 * unit), cw = std::round(440 * unit), x0 = cx - cw * 0.5f;
		const size_t rows = std::min<size_t>(cup.all.size(), 6);
		if (rows > 0) {
			DsStyle::DiamondRule(dl, x0 - 30 * unit, x0 + cw + 30 * unit, y, a * 0.8f, unit);
			y += 16 * unit;
			dl->AddRectFilledMultiColor({x0 - 24 * unit, y - 6 * unit}, {x0 + cw + 24 * unit, y + rows * (rs + 8 * unit) + 4 * unit}, IM_COL32(0, 0, 0, static_cast<int>(120 * a)),
			                            IM_COL32(0, 0, 0, static_cast<int>(120 * a)), IM_COL32(0, 0, 0, static_cast<int>(60 * a)), IM_COL32(0, 0, 0, static_cast<int>(60 * a)));
		}
		int       place = 0;
		long long prev  = -1;
		for (size_t k = 0; k < rows; k++) {
			const auto& [n, v] = cup.all[k];
			if (v != prev) place = static_cast<int>(k) + 1, prev = v;
			const bool  me  = n == g_saved.online_name;
			const ImU32 col = me ? DsStyle::C(DsStyle::kGoldHi, a) : DsStyle::C(DsStyle::kBone, a * 0.92f);
			char        a1[16], a3[48];
			std::snprintf(a1, sizeof(a1), "%d", place);
			std::snprintf(a3, sizeof(a3), "%lld %s", v, I18n::T("pts"));
			ImFont*      rf = SoulsUi::TextFor(n);
			const ImVec2 s3 = rf->CalcTextSizeA(rs, FLT_MAX, 0, a3);
			SoulsUi::Ink(dl, SoulsUi::Display(), rs, {x0, y}, DsStyle::C(DsStyle::kGold, a), a1);
			SoulsUi::Ink(dl, rf, rs, {x0 + 50 * unit, y}, col, n);
			SoulsUi::Ink(dl, rf, rs, {x0 + cw - s3.x, y}, col, a3);
			y += rs + 8 * unit;
		}
		if (rows > 0) DsStyle::DiamondRule(dl, x0 - 30 * unit, x0 + cw + 30 * unit, y + 4 * unit, a * 0.8f, unit);
		Bump();
		return;
	}
	// Won: the cup rises into place over the band.
	const float rise = SoulsUi::Ease(t / 1.0f);
	const float pop  = 0.92f + 0.08f * SoulsUi::Ease(t / 0.6f);
	const float glow = (0.6f + 0.4f * std::sin(t * 3.0f)) * a;
	const float cy   = std::round(height * 0.50f);
	const ImVec2 c {cx, height * (0.36f - 0.05f * rise)};
	const float  s = 92 * unit * pop;
	// slow thin rays turning behind the cup
	const int   kRays = 14;
	const float spin  = t * 0.18f, len = s * 3.0f;
	for (int i = 0; i < kRays; i++) {
		const float ang = spin + i * 6.2831853f / kRays, half = (i % 2 == 0 ? 0.045f : 0.028f);
		const int   ra  = static_cast<int>((i % 2 == 0 ? 34 : 20) * a * (0.75f + 0.25f * std::sin(t * 1.6f + i)));
		dl->AddTriangleFilled(c, {c.x + std::cos(ang - half) * len, c.y + std::sin(ang - half) * len},
		                      {c.x + std::cos(ang + half) * len, c.y + std::sin(ang + half) * len}, IM_COL32(255, 214, 140, ra));
	}
	for (int k = 6; k >= 1; k--) // a soft halo
		dl->AddCircleFilled(c, s * (0.45f + 0.22f * k) * (1.0f + 0.04f * glow), IM_COL32(255, 210, 130, static_cast<int>(14 * a * glow)), 48);
	SoulsUi::Band(dl, cx, cy + 20 * unit, std::min(width, 1500 * unit), std::round(100 * unit), a * 0.72f);
	SoulsUi::Ash(dl, {cx - 560 * unit, c.y - s * 1.6f}, {cx + 560 * unit, cy + 120 * unit}, a, tm, 30, unit);
	DrawCup(dl, c, s, glow);
	const std::string title = SoulsUi::Caps(cup.duel ? I18n::T("¡VICTORIA EN DUELO!") : I18n::T("COPA GANADOR RONDA"));
	ImFont*           tf    = SoulsUi::TitleFor(title);
	const float       ts    = std::round(58 * unit);
	float             y     = std::round(cy - ts * 0.45f);
	const float       tw    = SoulsUi::BannerTitle(dl, tf, ts, cx, y, title, a, t, open, SoulsUi::kGoldLight, DsStyle::kGold);
	y += ts + 6 * unit;
	const float grow = SoulsUi::Ease((t - 0.15f) / 0.9f);
	const float half = (tw * 0.5f + 90 * unit) * grow;
	DsStyle::DiamondRule(dl, cx - half, cx + half, y, a, unit);
	y += 14 * unit;
	const auto line = [&](const std::string& str, ImFont* f, float size, ImU32 col) {
		const float  wrap = width * 0.8f;
		const ImVec2 sz   = f->CalcTextSizeA(size, FLT_MAX, wrap, str.c_str());
		SoulsUi::Ink(dl, f, size, {cx - sz.x * 0.5f, y}, col, str, wrap);
		y += sz.y + 6 * unit;
	};
	const float na = a * SoulsUi::Smooth(0.35f, 0.9f, t);
	if (cup.winners.size() > 1) {
		const std::string tie = SoulsUi::Caps(I18n::T("EMPATE"));
		line(tie, SoulsUi::TitleFor(tie), std::round(24 * unit), DsStyle::C(DsStyle::kGoldHi, na));
	}
	line(names, SoulsUi::TextFor(names), std::round(34 * unit), DsStyle::C(DsStyle::kBone, na));
	char pts[64];
	std::snprintf(pts, sizeof(pts), "%lld %s", cup.points, cup.duel ? I18n::T("victorias") : I18n::T("pts"));
	line(pts, SoulsUi::Text(), std::round(24 * unit), DsStyle::C(DsStyle::kBoneDim, na));
	// (regalo1) the reward, in soul light, breathing
	const float       ra     = a * SoulsUi::Smooth(0.9f, 1.5f, t);
	const std::string reward = I18n::T("¡Has obtenido 200 almas!");
	ImFont*           rf     = SoulsUi::TextFor(reward);
	const float       rs     = std::round(30 * unit);
	const ImVec2      rsz    = rf->CalcTextSizeA(rs, FLT_MAX, 0, reward.c_str());
	y += 6 * unit;
	for (int k = 3; k >= 1; k--)
		dl->AddEllipseFilled({cx, y + rsz.y * 0.5f}, {rsz.x * 0.5f + 30.0f * unit * k, rsz.y * 0.5f + 6.0f * unit * k},
		                     DsStyle::C(DsStyle::kSoul, ra * 0.035f * (0.7f + 0.3f * DsStyle::Breath(tm, 2.4f))), 0.0f, 40);
	SoulsUi::Ink(dl, rf, rs, {cx - rsz.x * 0.5f, y}, DsStyle::C({214, 228, 255}, ra), reward);
	Bump();
}

// (souls-ui) A summon list / tab / prompt state that eases (Anim::Hot: real time).
float Ease01(const char* key, int k, bool on) { return Anim::Hot(ImHashStr(key, 0, static_cast<ImGuiID>(k + 1)), on); }

// (ping1) A ping's colour from its level (ds-ping.h Level): 0 green, 1 yellow, 2 orange, 3 red, interpolated.
ImU32 PingColor(float level, float alpha) {
	static const float k[4][3] = {{110, 220, 120}, {235, 215, 90}, {240, 150, 60}, {225, 70, 60}};
	const float        l = std::clamp(level, 0.0f, 3.0f);
	const int          i = std::min(2, static_cast<int>(l));
	const float        f = l - static_cast<float>(i);
	return IM_COL32(static_cast<int>(k[i][0] + (k[i + 1][0] - k[i][0]) * f), static_cast<int>(k[i][1] + (k[i + 1][1] - k[i][1]) * f),
	                static_cast<int>(k[i][2] + (k[i + 1][2] - k[i][2]) * f), static_cast<int>(255 * std::clamp(alpha, 0.0f, 1.0f)));
}

void Draw(float width, float height) {
	if (Enabled()) Pvp::Draw(width, height); // (pvp1) the round's counter and its final screen
	if (Enabled()) { // (ronda1, regalo1) the round's cup: 6.5 s (souls-ui: DrawRoundEnd; no sound)
		std::lock_guard lock(g_m);
		const auto now = std::chrono::steady_clock::now();
		if (!g_cup_on && !g_cups.empty()) {
			g_cup_on    = true;
			g_cup_start = now;
		}
		if (g_cup_on) {
			constexpr float kLen = 6.5f;
			const float     t    = std::chrono::duration<float>(now - g_cup_start).count();
			if (t > kLen) {
				g_cup_on = false;
				g_cups.pop_front();
			} else {
				DrawRoundEnd(width, height, g_cups.front(), t, kLen);
			}
		}
	}
	if (Enabled()) { // (invocar7) the 90 s notices, as the chat's toasts
		std::lock_guard lock(g_m);
		while (!g_notices.empty()) {
			const auto n = g_notices.front();
			g_notices.pop_front();
			std::lock_guard tl(ChatUi::g_cm);
			ChatUi::Toast(n.first, n.second, false);
		}
		std::string note; // (rando-visita) whose randomizer this world uses (local/rando-msb.h GuestLoad)
		while (RandoMsb::PopVisitNote(&note)) {
			const std::string who = note.substr(1);
			std::lock_guard tl(ChatUi::g_cm);
			if (note[0] == 'h') ChatUi::Toast(who, std::string(I18n::T("Usando el randomizer de ")) + who, true);
			else if (note[0] == 'n') ChatUi::Toast(who, I18n::T("Mundo sin randomizer: enemigos originales"), true);
			else if (note[0] == 'f') ChatUi::Toast(who, I18n::T("Su randomizer no cabe en tu partida: ves el tuyo"), false);
			else if (note[0] == 'w') ChatUi::Toast("Randomizer", I18n::T("De vuelta en tu mundo: enemigos originales"), true);
			else ChatUi::Toast("Randomizer", I18n::T("De vuelta en tu mundo: tu randomizer"), true);
		}
	}
	// (souls-ui) When the list / the notice appeared (their entrance), by real time.
	static double      s_list_at = 0.0, s_prompt_at = 0.0;
	static bool        s_list_was = false;
	static std::string s_prompt_was;
	const double       now_s = Anim::Now();
	const float        tm    = static_cast<float>(now_s);
	if (!Visible()) {
		s_list_was = false;
		s_prompt_was.clear();
		return;
	}
	std::lock_guard lock(g_m);
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = SoulsUi::Text();
	ImFont*     cz   = SoulsUi::Display();
	auto*       dl   = ImGui::GetForegroundDrawList();
	const ImU32 gold = DsStyle::C(DsStyle::kGoldHi, 1), dim = DsStyle::C(DsStyle::kBoneDim, 0.92f);
	const float ts = std::round(30 * unit), bs = std::round(23 * unit), pad = std::round(24 * unit);
	if (!g_inbox.empty() && g_panel.load()) { // the notice, centred: stays until answered (f3-solo: only inside the list
		                                       // the player opened; closed, the invitation is a toast and the pad is the game's)
		const On::Invitation& i     = g_inbox.front();
		const std::string     title = i.from + (i.invasion ? I18n::T(" te desafía a un duelo.") : I18n::T(" te pide ayuda en su mundo."));
		if (s_prompt_was != i.id + title) s_prompt_was = i.id + title, s_prompt_at = now_s;
		const float           since = static_cast<float>(now_s - s_prompt_at);
		ImFont*               tf    = SoulsUi::TextFor(title);
		const float           w     = std::round(780 * unit);
		const float           th    = tf->CalcTextSizeA(ts, FLT_MAX, w - pad * 2, title.c_str()).y; // (ayuda1) wrapped title
		const std::string     ask   = SoulsUi::Caps(I18n::T("¿Aceptas?"));
		ImFont*               af    = SoulsUi::TitleFor(ask);
		const float           qs    = std::round(21 * unit), qh = qs;
		const char*           hint  = I18n::T("Mando: cruceta elegir · Cruz (A) aceptar · Círculo (B) No");
		const float           hh    = f->CalcTextSizeA(bs * 0.8f, FLT_MAX, w - pad * 2, hint).y; // (mando2) the pad's keys
		const float           bw = std::round(230 * unit), bh = std::round(56 * unit);
		const float           h  = std::round(pad + 8 * unit + th + 18 * unit + qh + 26 * unit + bh + 18 * unit + hh + pad);
		const ImVec2          p0 {std::round((width - w) * 0.5f), std::round(height * 0.30f)}, p1 {p0.x + w, p0.y + h};
		const int             first = dl->VtxBuffer.Size;
		const float           a     = SoulsUi::Smooth(0.0f, 0.35f, since);
		// a red (duel) or pale (help) aura breathing behind the card
		const DsStyle::Rgb aura = i.invasion ? DsStyle::Rgb {200, 50, 40} : DsStyle::kSoul;
		for (int k = 4; k >= 1; k--) {
			const float e = k * 9.0f * unit;
			dl->AddRectFilled({p0.x - e, p0.y - e}, {p1.x + e, p1.y + e}, DsStyle::C(aura, a * 0.018f * (0.7f + 0.3f * DsStyle::Breath(tm, 1.8f))), e);
		}
		SoulsUi::Panel(dl, p0, p1, unit, a, tm, since);
		float y = p0.y + pad + 8 * unit;
		SoulsUi::Ink(dl, tf, ts, {p0.x + pad, y}, DsStyle::C(DsStyle::kBone, a), title, w - pad * 2);
		y += th + 10 * unit;
		DsStyle::DiamondRule(dl, p0.x + pad * 2, p1.x - pad * 2, y, a * 0.85f, unit);
		y += 8 * unit;
		const float aw = SoulsUi::Heading(nullptr, af, qs, {0, 0}, ask, 1, std::round(qs * 0.14f));
		SoulsUi::Heading(dl, af, qs, {std::round(p0.x + (w - aw) * 0.5f), y}, ask, a, std::round(qs * 0.14f));
		const float by = p1.y - pad - hh - 18 * unit - bh;
		SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad, p1.y - pad - hh}, DsStyle::C(DsStyle::kBoneDim, a * 0.9f), hint, w - pad * 2);
		for (int k = 0; k < 2; k++) {
			const ImVec2 b0 {std::round(p0.x + w * 0.5f + (k == 0 ? -bw - 22 * unit : 22 * unit)), by}, b1 {b0.x + bw, by + bh};
			const float  hot = Ease01("invocar-si-no", k, g_choice == k);
			DsStyle::CandlePlate(dl, b0, b1, hot, hot, a, tm, unit);
			const std::string t  = SoulsUi::Caps(I18n::T(k == 0 ? "Sí (S)" : "No (N)"));
			ImFont*           bf = SoulsUi::TitleFor(t);
			const float       bfs = std::round(22 * unit), btr = std::round(bfs * 0.10f);
			const float       tw  = SoulsUi::Heading(nullptr, bf, bfs, {0, 0}, t, 1, btr);
			const ImVec2      at {std::round(b0.x + (bw - tw) * 0.5f), std::round(b0.y + (bh - bfs) * 0.5f)};
			if (hot > 0.01f) SoulsUi::Heading(dl, bf, bfs, at, t, a, btr, SoulsUi::kGoldLight, DsStyle::kGold);
			if (hot < 0.99f) DsStyle::TrackedText(dl, bf, bfs, at, DsStyle::C(DsStyle::kBoneDim, a * (1.0f - hot)), t.c_str(), btr);
		}
		// the entrance: 96 % -> 100 % and a short rise (the vertices: no new glyph size)
		const float e = SoulsUi::Ease(since / 0.4f);
		Anim::ScaleVertices(dl, first, {(p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f}, 0.96f + 0.04f * e, (1.0f - e) * 14.0f * unit);
		Bump();
		return;
	}
	s_prompt_was.clear();
	if (g_counting || g_waiting) { // (invocar6) the guest after "Sí": 5, 4, 3, 2, 1, then the host's fog
		const auto  now  = std::chrono::steady_clock::now();
		const float secs = std::chrono::duration<float>(now - g_count_start).count();
		if (g_counting && secs >= 5.0f) {
			g_counting   = false;
			g_waiting    = true;
			g_wait_until = now + std::chrono::seconds(30);
			g_place_sign = true; // GameThreadTick puts the invisible sign down
			std::printf("[invocar] cuenta atras terminada: entrando en el mundo de %s\n", g_join_host.c_str());
			std::fflush(stdout);
		}
		if (g_waiting && now >= g_wait_until) g_waiting = false;
		if (g_counting || g_waiting) {
			// (souls-ui) The countdown: the stone card, the host in Palatino, and a ring of gold that empties through each
			// second around the number in Cinzel (each new number flashes in and settles; the bells: SoulsUi::Bell, the
			// whole countdown started with it). Then "Esperando al anfitrión..." breathing, a soul turning slowly.
			const bool        red   = g_sign_type.load() == 1;
			const float       w     = std::round(640 * unit);
			const std::string title = std::string(I18n::T("Entrando en el mundo de ")) + g_join_host;
			ImFont*           tf    = SoulsUi::TextFor(title);
			const float       th    = tf->CalcTextSizeA(ts, FLT_MAX, w - pad * 2, title.c_str()).y; // (ayuda1) wrapped title
			const float       wh    = f->CalcTextSizeA(bs, FLT_MAX, w - pad * 2, I18n::T("Esperando al anfitrión...")).y;
			const float       ring  = std::round(66 * unit);
			const float       h     = std::round(pad + 6 * unit + th + 14 * unit + (g_counting ? ring * 2 + 30 * unit : 24 * unit + wh + 12 * unit) + pad);
			const ImVec2      p0 {std::round((width - w) * 0.5f), std::round(height * 0.30f)}, p1 {p0.x + w, p0.y + h};
			const DsStyle::Rgb hue = red ? DsStyle::Rgb {226, 86, 66} : DsStyle::kSoul;
			SoulsUi::Panel(dl, p0, p1, unit, 1.0f, tm, secs);
			float y = p0.y + pad + 6 * unit;
			SoulsUi::Ink(dl, tf, ts, {p0.x + pad, y}, DsStyle::C(DsStyle::kGoldHi, 1), title, w - pad * 2);
			y += th + 8 * unit;
			DsStyle::DiamondRule(dl, p0.x + pad * 2, p1.x - pad * 2, y, 0.85f, unit);
			y += 6 * unit;
			if (g_counting) {
				const int    shown = std::clamp(5 - static_cast<int>(secs), 1, 5);
				const float  frac  = secs - std::floor(secs); // through this second
				const ImVec2 c {std::round(p0.x + w * 0.5f), std::round(y + 14 * unit + ring)};
				for (int k = 4; k >= 1; k--) dl->AddCircleFilled(c, ring * (0.55f + 0.16f * k), DsStyle::C(hue, 0.035f * (1.2f - frac)), 48);
				dl->AddCircleFilled(c, ring * 0.86f, DsStyle::C(DsStyle::kInk, 0.92f), 48);
				dl->AddCircle(c, ring, DsStyle::C(DsStyle::kGold, 0.30f), 64, std::max(1.0f, 3.0f * unit));
				const float a0 = -1.5707963f, a1 = a0 + 6.2831853f * (1.0f - frac);
				dl->PathArcTo(c, ring, a0, a1, 64);
				dl->PathStroke(DsStyle::C(DsStyle::kGoldHi, 0.18f), 0, 9.0f * unit);
				dl->PathArcTo(c, ring, a0, a1, 64);
				dl->PathStroke(DsStyle::C(SoulsUi::kGoldLight, 0.95f), 0, std::max(1.5f, 3.0f * unit));
				DsStyle::Rhombus(dl, {c.x + std::cos(a1) * ring, c.y + std::sin(a1) * ring}, 5 * unit, DsStyle::C(SoulsUi::kGoldLight, 1));
				for (int k = 0; k < 5; k++) { // the five seconds as rhombi under the ring (spent ones dark)
					const float  x  = c.x + (k - 2) * 22 * unit;
					const bool   on = k < shown;
					DsStyle::Rhombus(dl, {x, c.y + ring + 20 * unit}, 5 * unit, on ? DsStyle::C(DsStyle::kGoldHi, 0.95f) : DsStyle::C(DsStyle::kBoneDim, 0.25f));
				}
				char num[8];
				std::snprintf(num, sizeof(num), "%d", shown);
				const float  big   = std::round(84 * unit);
				const int    first = dl->VtxBuffer.Size;
				const ImVec2 sz    = cz->CalcTextSizeA(big, FLT_MAX, 0, num);
				const ImVec2 at {std::round(c.x - sz.x * 0.5f), std::round(c.y - sz.y * 0.52f)};
				SoulsUi::Heading(dl, cz, big, at, num, 1.0f, 0.0f, SoulsUi::kGoldLight, DsStyle::kGold);
				const float flash = std::exp(-frac * 6.0f);
				if (flash > 0.02f) dl->AddText(cz, big, at, IM_COL32(255, 250, 235, static_cast<int>(150 * flash)), num);
				const float e = SoulsUi::Ease(frac / 0.25f); // each number: in from 118 % to 100 %
				Anim::ScaleVertices(dl, first, c, 1.18f - 0.18f * e, 0.0f);
				SoulsUi::Ash(dl, {c.x - ring * 2.0f, c.y - ring * 1.6f}, {c.x + ring * 2.0f, c.y + ring}, 0.8f, tm, 14, unit, red);
			} else {
				const ImVec2 c {std::round(p0.x + pad + 14 * unit), std::round(y + 24 * unit + wh * 0.5f)};
				for (int k = 3; k >= 1; k--) dl->AddCircleFilled(c, 12 * unit * (0.6f + 0.3f * k), DsStyle::C(hue, 0.06f * DsStyle::Breath(tm, 2.2f)), 24);
				DsStyle::Rhombus(dl, c, 6 * unit, DsStyle::C(hue, 0.9f));
				const float ang = tm * 1.4f;
				for (int k = 0; k < 3; k++) {
					const float an = ang + k * 2.0943951f;
					dl->AddCircleFilled({c.x + std::cos(an) * 13 * unit, c.y + std::sin(an) * 13 * unit}, 2.0f * unit, DsStyle::C(DsStyle::kGoldHi, 0.8f), 8);
				}
				SoulsUi::Ink(dl, f, bs, {p0.x + pad + 40 * unit, y + 24 * unit}, DsStyle::C(DsStyle::kBone, 0.55f + 0.4f * DsStyle::Breath(tm, 2.2f)),
				             I18n::T("Esperando al anfitrión..."), w - pad * 2 - 40 * unit);
			}
			Bump();
			if (!g_panel.load()) return;
		}
	}
	// (copa-lista1) the cup, the gift notices and the countdown keep this overlay "visible" (Visible()): the list itself
	// only when it was opened (F3 / START + X). Before, the round's cup drew the list as if F3 had been pressed.
	if (!g_panel.load()) {
		s_list_was = false;
		return;
	}
	if (!s_list_was) s_list_was = true, s_list_at = now_s;
	const float since = static_cast<float>(now_s - s_list_at);
	// (souls-ui) The list, top left (where it was): the stone panel sliding in from the left, INVOCAR A UN JUGADOR in
	// tracked Cinzel shaded gold, the group under it, my level and medal on the right, a rule; the two tabs as plates
	// (Cooperativo: a pale soul light, Invasión: a red one); rows on candle-lit plates when chosen; each player's state as
	// a small glowing soul; the help under a rule.
	const float w = std::round(700 * unit), row = std::round(42 * unit); // (nivel1) 520 -> 680: the points on the right
	const size_t n  = ListCount(); // (pvp1) players, or the Sala PVP rows
	const bool   pvp_tab = g_mode.load() == 2;
	const int    lv = LeaveRow(); // (salir1) 1 guest, 2 host: a top row to leave / end the session
	const size_t lr = lv != 0 ? 1 : 0;
	// (ayuda1) The help under the list: keyboard and pad on lines of their own (and the server's error first), each
	// measured with its real wrapped height at the card's width, so none is drawn over another in any language.
	struct HelpLine {
		std::string text;
		float       size;
		ImU32       col;
		float       height;
	};
	std::vector<HelpLine> help;
	const float           help_w   = w - pad * 2;
	const auto            add_help = [&](const std::string& t, float size, ImU32 col) {
		help.push_back({t, size, col, f->CalcTextSizeA(size, FLT_MAX, help_w, t.c_str()).y});
	};
	if (InTutorial()) add_help(I18n::T(kTutorialText), bs * 0.9f, IM_COL32(240, 150, 120, 255)); // (tutorial1)
	if (!g_error.empty()) add_help(g_error, bs * 0.9f, IM_COL32(240, 150, 120, 255));
	if (!pvp_tab && g_sel - static_cast<int>(lr) >= 0 && g_sel - static_cast<int>(lr) < static_cast<int>(n)) { // (ping1) the chosen player's ping, in full
		const std::string&       who = g_online[static_cast<size_t>(g_sel - static_cast<int>(lr))];
		const ::Port::Ping::Stat ps  = ::Port::Ping::Get(who);
		std::string              t   = std::string(I18n::T("Ping con ")) + who + ": ";
		if (ps.ms < 0) t += I18n::T("sin datos (versión antigua o aún midiendo)");
		else
			t += std::to_string(ps.ms) + " ms · " + I18n::T("variación ") + std::to_string(std::max(0, ps.jitter)) + " ms · " + I18n::T("pérdida ") +
			     std::to_string(std::max(0, ps.loss)) + " %" + I18n::T(ps.direct ? "  (medido de extremo a extremo)" : "  (estimado: tu ping al servidor + el suyo)");
		add_help(t, bs * 0.8f, ps.ms < 0 ? dim : PingColor(::Port::Ping::Level(ps), 0.95f));
		// (voz-mute) the chosen player's voice: Silenciar / Quitar silencio, with its keys, pad button and the mouse
		add_help(std::string(I18n::T(::Port::Voz::IsMuted(who) ? "Quitar silencio a " : "Silenciar a ")) + who +
		             I18n::T(":  M · Cuadrado (X) · clic en su micro (F7 suelta el ratón)"),
		         bs * 0.8f, gold);
	}
	if (!g_sent_to.empty()) {
		add_help(I18n::T("Teclado: Supr retirar la invitación · Esc / F3 cerrar"), bs * 0.8f, dim);
		add_help(I18n::T("Mando: Triángulo (Y) retirar la invitación · Círculo (B) cerrar"), bs * 0.8f, dim);
	} else {
		if (pvp_tab) { // (pvp1)
			add_help(I18n::T("Sala PVP: el anfitrión contra todos, hasta 6 jugadores, escenario al azar. Ronda de 5 minutos: gana quien más bajas haga."), bs * 0.8f, dim);
			add_help(I18n::T("Premio del ganador: 200 almas y un objeto que se multiplica x2 con cada baja (máximo x16)."), bs * 0.8f, gold);
			add_help(I18n::T("Bot aleatorio: un fantasma negro en un mundo al azar; cada victoria da más almas y un objeto mejor, y te lleva a otro. F6 abandona."), bs * 0.8f, dim);
		}
		add_help(pvp_tab ? I18n::T("Intro / Cruz (A): crear sala, bot aleatorio o pedir entrar · Izquierda / Derecha, L1 / R1: pestaña") : g_mode.load() == 1 ? I18n::T("Intro / Cruz (A): desafiar a duelo · Izquierda / Derecha, L1 / R1: pestaña")
		                            : I18n::T("Intro / Cruz (A): invitar · Izquierda / Derecha, L1 / R1: pestaña"), bs * 0.82f, gold);
		add_help(I18n::T("Teclado: Arriba / Abajo elegir · Intro aceptar · Esc / F3 cerrar"), bs * 0.8f, dim);
		add_help(I18n::T("Mando: Select + R3 mantenidos 1 s abrir / cerrar · Cruz (A) aceptar · Círculo (B) cerrar"), bs * 0.8f, dim); // (f3-solo)
		if (BossRush::Enabled()) add_help(I18n::T("Boss Rush: su fila de esta lista"), bs * 0.8f, gold); // (bossrush1)
	}
	add_help(I18n::T("Voz: silenciar / activar tu micro V / botón del micro / START + Cuadrado · M / Cuadrado (X) silenciar al jugador elegido"), bs * 0.8f, dim); // (voz2)
	add_help(I18n::T("Volumen del juego / de las voces: Izquierda / Derecha (mando: cruceta izquierda / derecha) en su fila"), bs * 0.8f, dim); // (voz-vol)
	float help_h = 0;
	for (const auto& l: help) help_h += l.height + 6 * unit;
	const std::string head  = SoulsUi::Caps(I18n::T("Invocar a un jugador"));
	ImFont*           hf    = SoulsUi::TitleFor(head);
	const float       hs    = std::round(28 * unit), htr = std::round(hs * 0.10f);
	const float       tab_h = std::round(bs * 1.75f); // (duelo1) the two tabs
	const float       h     = pad * 2 + hs + 10 * unit + bs * 0.9f + 22 * unit + tab_h + 8 * unit + (std::max<size_t>(n, 1) + lr + 3 + (BossRush::Enabled() ? 1 : 0)) * row + 22 * unit + help_h; // (voz1) + the voice row; (voz-vol) + the two volume rows
	const float       ein   = SoulsUi::Ease(since / 0.35f), a = SoulsUi::Smooth(0.0f, 0.25f, since);
	const ImVec2      p0 {std::round(40 * unit - (1.0f - ein) * 36 * unit), std::round(96 * unit)}, p1 {p0.x + w, p0.y + h};
	SoulsUi::Panel(dl, p0, p1, unit, a, tm, since);
	float y = p0.y + pad;
	SoulsUi::Heading(dl, hf, hs, {p0.x + pad, y}, head, a, htr);
	{ // (grupo2) the group password this list is for, under the title
		const std::string g  = On::InvokeGroup().empty() ? std::string(On::kPublicGroup) : On::InvokeGroup();
		const std::string pw = std::string(I18n::T("Contraseña grupal:")) + " " + g;
		SoulsUi::Ink(dl, SoulsUi::TextFor(pw), bs * 0.8f, {p0.x + pad, y + hs + 8 * unit}, DsStyle::C(DsStyle::kBoneDim, a * 0.9f), pw);
	}
	if (g_my_points >= 0) { // (nivel1) my level, top right of the card
		const std::string mine = std::string(I18n::T("Tu nivel: ")) + Nivel::Label(g_my_points);
		const ImVec2      sz   = f->CalcTextSizeA(bs * 0.85f, FLT_MAX, 0, mine.c_str());
		const int         m    = Nivel::Medal(g_my_points);
		SoulsUi::Ink(dl, f, bs * 0.85f, {p1.x - pad - sz.x - (m > 0 ? 26 * unit : 0), y + (hs - bs * 0.85f)}, DsStyle::C(DsStyle::kBoneDim, a), mine);
		Nivel::DrawMedal(dl, {p1.x - pad - 9 * unit, y + hs * 0.6f}, 9 * unit, m);
	}
	y += hs + 10 * unit + bs * 0.9f + 8 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, a * 0.85f, unit);
	y += 14 * unit;
	{ // (duelo1) the tabs: Cooperativo / Invasion (Left / Right, pad L1 / R1 or D-pad)
		const char* names[3] = {I18n::T("Cooperativo"), I18n::T("Invasión"), I18n::T("Sala PVP")}; // (pvp1) the third tab
		float       x        = p0.x + pad;
		for (int k = 0; k < 3; k++) {
			const bool         on  = g_mode.load() == k;
			const float        hot = Ease01("invocar-tab", k, on);
			const std::string  nm  = SoulsUi::Caps(names[k]);
			ImFont*            nf  = SoulsUi::TitleFor(nm);
			const float        ns  = std::round(19 * unit), ntr = std::round(ns * 0.12f);
			const float        nw  = SoulsUi::Heading(nullptr, nf, ns, {0, 0}, nm, 1, ntr);
			const ImVec2       t0 {x, y}, t1 {x + nw + 64 * unit, y + tab_h - 6 * unit};
			const DsStyle::Rgb hue = k == 1 ? DsStyle::Rgb {214, 70, 54} : k == 2 ? DsStyle::kGoldHi : DsStyle::kSoul;
			DsStyle::CandlePlate(dl, t0, t1, 0.0f, hot, a, tm, unit);
			dl->AddRectFilledMultiColor(t0, t1, DsStyle::C(hue, 0), DsStyle::C(hue, 0), DsStyle::C(hue, a * 0.16f * hot), DsStyle::C(hue, a * 0.16f * hot));
			const ImVec2 sc {t0.x + 20 * unit, (t0.y + t1.y) * 0.5f};
			for (int g = 3; g >= 1; g--) dl->AddCircleFilled(sc, 4.5f * unit * (0.7f + 0.45f * g), DsStyle::C(hue, a * (0.04f + 0.06f * hot)), 16);
			DsStyle::Rhombus(dl, sc, 4.5f * unit, DsStyle::C(hue, a * (0.45f + 0.55f * hot)));
			const ImVec2 at {t0.x + 36 * unit, std::round((t0.y + t1.y - ns) * 0.5f)};
			if (hot > 0.01f) SoulsUi::Heading(dl, nf, ns, at, nm, a * hot, ntr);
			if (hot < 0.99f) DsStyle::TrackedText(dl, nf, ns, at, DsStyle::C(DsStyle::kBoneDim, a * (1.0f - hot)), nm.c_str(), ntr);
			x = t1.x + 12 * unit;
		}
		y += tab_h + 8 * unit;
	}
	const auto plate = [&](int index, bool sel) { // a row's plate: candle-lit when chosen
		const float hot = Ease01("invocar-fila", index, sel);
		if (hot > 0.005f) DsStyle::CandlePlate(dl, {p0.x + pad * 0.6f, y - 5 * unit}, {p1.x - pad * 0.6f, y + row - 7 * unit}, hot, hot, a, tm, unit);
		return hot;
	};
	if (lr != 0) {
		const bool  sel = g_sel == 0;
		const float hot = plate(0, sel);
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f}; // a small door-ish arrow: back home
		const ImU32 ac = DsStyle::C(DsStyle::kGoldHi, a);
		dl->AddTriangleFilled({c.x - 6 * unit, c.y}, {c.x + 2 * unit, c.y - 6 * unit}, {c.x + 2 * unit, c.y + 6 * unit}, ac);
		dl->AddRectFilled({c.x + 1 * unit, c.y - 2.5f * unit}, {c.x + 8 * unit, c.y + 2.5f * unit}, ac);
		const std::string t = I18n::T(lv == 1 ? "Volver a tu mundo" : "Despedir a los invitados");
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {p0.x + pad + 26 * unit, y}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), t);
		y += row;
	}
	if (!g_have_list) {
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f};
		for (int k = 0; k < 3; k++) {
			const float an = tm * 2.0f + k * 2.0943951f;
			dl->AddCircleFilled({c.x + std::cos(an) * 7 * unit, c.y + std::sin(an) * 7 * unit}, 2.0f * unit, DsStyle::C(DsStyle::kGoldHi, a * 0.85f), 8);
		}
		SoulsUi::Ink(dl, f, bs, {p0.x + pad + 26 * unit, y}, DsStyle::C(DsStyle::kBoneDim, a * (0.6f + 0.35f * DsStyle::Breath(tm, 2.2f))), I18n::T("Conectando con el servidor..."));
		y += row;
	} else if (n == 0) {
		SoulsUi::Ink(dl, f, bs, {p0.x + pad, y}, DsStyle::C(DsStyle::kBoneDim, a), I18n::T("No hay nadie más en el juego ahora."));
		y += row;
	}
	g_mic_hits.clear(); // (voz-mute) rebuilt below with this frame's rows
	std::vector<std::string>             voz_peers;
	std::vector<::Port::Voz::Talker>     voz_talk;
	if (!pvp_tab && n > 0 && ::Port::Voz::GetMode() != ::Port::Voz::kOff) voz_peers = ::Port::Voz::Peers(), voz_talk = ::Port::Voz::Talkers();
	const float mic_w = 24 * unit; // (voz-mute) the mic button's column, between the soul and the name
	for (size_t k = 0; k < n; k++) {
		const bool  sel = static_cast<int>(k + lr) == g_sel;
		const float hot = plate(static_cast<int>(k + lr), sel);
		if (pvp_tab) { // (pvp1) a sala: two crossed blades (red for the salas, gold for mine / create)
			const ImVec2       c {p0.x + pad + 8 * unit, y + bs * 0.6f};
			const DsStyle::Rgb hue = k == 0 ? DsStyle::kGoldHi : Pvp::RowFull(k) ? DsStyle::kBoneDim : DsStyle::Rgb {214, 70, 54};
			for (int g = 3; g >= 1; g--) dl->AddCircleFilled(c, 4.0f * unit * (0.8f + 0.5f * g), DsStyle::C(hue, a * 0.05f * (0.7f + 0.3f * DsStyle::Breath(tm, 2.0f, k * 1.3f))), 16);
			dl->AddLine({c.x - 6 * unit, c.y + 6 * unit}, {c.x + 6 * unit, c.y - 6 * unit}, DsStyle::C(hue, a), 2 * unit);
			dl->AddLine({c.x - 6 * unit, c.y - 6 * unit}, {c.x + 6 * unit, c.y + 6 * unit}, DsStyle::C(hue, a), 2 * unit);
			std::string t  = Pvp::RowText(k);
			ImFont*     tf = SoulsUi::TextFor(t);
			const float aw = p1.x - pad - (p0.x + pad + 26 * unit); // (cadena2) the row always fits: smaller, then cut with "..."
			float       ts = bs;
			while (ts > bs * 0.75f && tf->CalcTextSizeA(ts, FLT_MAX, 0, t.c_str()).x > aw) ts -= 1.0f;
			while (t.size() > 4 && tf->CalcTextSizeA(ts, FLT_MAX, 0, (t + "...").c_str()).x > aw) {
				t.pop_back();
				while (!t.empty() && (static_cast<unsigned char>(t.back()) & 0xC0) == 0x80) t.pop_back(); // whole UTF-8 characters
			}
			if (t != Pvp::RowText(k)) t += "...";
			SoulsUi::Ink(dl, tf, ts, {p0.x + pad + 26 * unit, y + (bs - ts) * 0.5f}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), t);
			y += row;
			continue;
		}
		// the player's state: a small soul, glowing (green: in the game now)
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f};
		for (int g = 3; g >= 1; g--) dl->AddCircleFilled(c, 4.0f * unit * (0.8f + 0.5f * g), DsStyle::C({120, 230, 140}, a * 0.06f * (0.7f + 0.3f * DsStyle::Breath(tm, 2.0f, k * 1.3f))), 16);
		dl->AddCircleFilled(c, 4.5f * unit, DsStyle::C({150, 240, 165}, a), 16);
		std::string line = g_online[k];
		if (line == g_sent_to) line += I18n::T("  (esperando respuesta...)");
		const bool muted = ::Port::Voz::IsMuted(g_online[k]);
		if (muted) line += I18n::T("  (voz silenciada)"); // (voz1)
		{ // (voz-mute) the mic: bone when the player has voice on, a gold glow that breathes with its voice while it speaks,
		  // red and struck through when muted (its voice is dropped here); dim when it has no voice. Click: mute / unmute.
			const bool has_voice = std::any_of(voz_peers.begin(), voz_peers.end(), [&](const std::string& p) { return SameName(p, g_online[k]); });
			float      level     = -1.0f;
			for (const auto& tk: voz_talk)
				if (!tk.me && SameName(tk.name, g_online[k])) level = std::max(level, tk.level);
			const float  mx = std::round(p0.x + pad + 26 * unit + mic_w * 0.4f), my = std::round(y + bs * 0.55f);
			const ImU32  ink = muted ? DsStyle::C({214, 70, 54}, a) : level >= 0 ? DsStyle::C(DsStyle::kGoldHi, a) : has_voice ? DsStyle::C(DsStyle::kBone, a * 0.9f) : DsStyle::C(DsStyle::kBoneDim, a * 0.4f);
			if (level >= 0 && !muted)
				for (int g = 3; g >= 1; g--) dl->AddCircleFilled({mx, my}, 5.0f * unit * (0.8f + 0.45f * g) * (0.8f + 0.5f * std::min(1.0f, level * 3)), DsStyle::C(DsStyle::kGoldHi, a * 0.07f), 20);
			dl->AddRectFilled({mx - 2.6f * unit, my - 7 * unit}, {mx + 2.6f * unit, my + 1.5f * unit}, ink, 2.6f * unit); // the capsule
			dl->PathArcTo({mx, my - 1.5f * unit}, 5.0f * unit, 0.0f, 3.14159265f, 12);                                   // its cradle
			dl->PathStroke(ink, 0, 1.4f * unit);
			dl->AddLine({mx, my + 3.5f * unit}, {mx, my + 6.5f * unit}, ink, 1.4f * unit);
			dl->AddLine({mx - 3.5f * unit, my + 6.5f * unit}, {mx + 3.5f * unit, my + 6.5f * unit}, ink, 1.4f * unit);
			if (muted) dl->AddLine({mx - 7 * unit, my - 8 * unit}, {mx + 7 * unit, my + 8 * unit}, ink, 2.0f * unit);
			g_mic_hits.push_back({mx - 11 * unit, y - 4 * unit, mx + 11 * unit, y + row - 8 * unit, g_online[k]});
		}
		SoulsUi::Ink(dl, SoulsUi::TextFor(line), bs, {p0.x + pad + 26 * unit + mic_w, y}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), line);
		{ // (ping1) the ping, right of the name: four bars and "NN ms", green (<= 60 ms) .. red (>= 200 ms); "—" grey: no data
			const ::Port::Ping::Stat ps  = ::Port::Ping::Get(g_online[k]);
			const float              lvl = ::Port::Ping::Level(ps);
			const float              nw  = SoulsUi::TextFor(line)->CalcTextSizeA(bs, FLT_MAX, 0, line.c_str()).x;
			const float              x0  = std::round(std::max(p0.x + pad + 26 * unit + mic_w + 190 * unit, p0.x + pad + 26 * unit + mic_w + nw + 16 * unit)); // (voz-mute) + the mic
			const float              by  = std::round(y + bs * 0.95f);
			const int                lit = lvl < 0 ? 0 : std::max(1, 4 - static_cast<int>(std::lround(lvl)));
			const ImU32              on  = lvl < 0 ? dim : PingColor(lvl, a);
			for (int b = 0; b < 4; b++) {
				const float bx = x0 + b * 5 * unit, bh = (4 + 3 * b) * unit;
				dl->AddRectFilled({bx, by - bh}, {bx + 3.5f * unit, by}, b < lit ? on : DsStyle::C(DsStyle::kBoneDim, a * 0.25f), 1.0f * unit);
			}
			const std::string pt = ps.ms < 0 ? std::string("\xE2\x80\x94") : std::to_string(ps.ms) + " ms";
			SoulsUi::Ink(dl, f, bs * 0.8f, {x0 + 24 * unit, y + bs * 0.15f}, ps.ms < 0 ? DsStyle::C(DsStyle::kBoneDim, a * 0.7f) : on, pt);
		}
		if (auto dw = g_duel_wins.find(g_online[k]); dw != g_duel_wins.end() && dw->second > 0) { // (duelo2) its duel wins
			char vt[48];
			std::snprintf(vt, sizeof(vt), "%lld %s", dw->second, I18n::T("vict."));
			const ImVec2 vs = f->CalcTextSizeA(bs * 0.8f, FLT_MAX, 0, vt);
			SoulsUi::Ink(dl, f, bs * 0.8f, {p1.x - pad - 230 * unit - vs.x, y + bs * 0.15f}, DsStyle::C({230, 150, 130}, a * 0.92f), vt);
		}
		if (auto lvl = g_levels.find(g_online[k]); lvl != g_levels.end()) { // (nivel1) its points and medal, right side
			const std::string t  = Nivel::Label(lvl->second);
			const ImVec2      sz = f->CalcTextSizeA(bs * 0.85f, FLT_MAX, 0, t.c_str());
			const int         m  = Nivel::Medal(lvl->second);
			SoulsUi::Ink(dl, f, bs * 0.85f, {p1.x - pad - sz.x - (m > 0 ? 26 * unit : 0), y + bs * 0.1f}, DsStyle::C(DsStyle::kBoneDim, a), t);
			Nivel::DrawMedal(dl, {p1.x - pad - 9 * unit, y + bs * 0.55f}, 9 * unit, m);
		}
		y += row;
	}
	{ // (voz2) the "Micro" row: Enter / Cross toggles my microphone Silenciado <-> Activo (the voice chat on / off: the launcher)
		const int   idx = static_cast<int>(lr + n);
		const bool  sel = g_sel == idx;
		const float hot = plate(idx, sel);
		const int   vm  = ::Port::Voz::GetMode();
		const bool  mic = vm != ::Port::Voz::kOff && ::Port::Voz::MicOn();
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f};
		const ImU32  mc = !mic ? DsStyle::C(DsStyle::kBoneDim, a * 0.8f) : DsStyle::C(DsStyle::kSoul, a);
		VozUi::MicGlyph(dl, c, 15 * unit, mc);
		if (!mic) dl->AddLine({c.x - 8 * unit, c.y + 8 * unit}, {c.x + 8 * unit, c.y - 8 * unit}, IM_COL32(230, 120, 100, static_cast<int>(230 * a)), 2 * unit);
		std::string t = vm == ::Port::Voz::kOff ? std::string(I18n::T("Chat de voz desactivado (actívalo en el lanzador)"))
		                                        : std::string(I18n::T("Micro: ")) + VozUi::MicName(mic) + " (" + VozUi::KeyLabel() + ")";
		if (vm != ::Port::Voz::kOff && !::Port::Voz::ServerHasVoice()) t += I18n::T("  (el servidor no tiene voz)");
		else if (vm != ::Port::Voz::kOff) {
			const auto peers = ::Port::Voz::Peers();
			if (!peers.empty()) t += "  · " + std::to_string(peers.size()) + " " + I18n::T("con voz");
		}
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {p0.x + pad + 26 * unit, y}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), t);
		y += row;
	}
	for (int v = 0; v < 2; v++) { // (voz-vol) "Volumen del juego" / "Volumen de las voces": Left / Right (D-pad) -/+ 10 %
		const int    idx = static_cast<int>(lr + n) + 1 + v;
		const bool   sel = g_sel == idx;
		const float  hot = plate(idx, sel);
		const int    val = v == 0 ? VozUi::GameVolume() : VozUi::VoiceVolume();
		const int    lo = v == 0 ? 50 : 0, hi = 300;
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f};
		if (v == 0) { // a small speaker
			const ImU32 sc = DsStyle::C(DsStyle::kGoldHi, a * 0.9f);
			dl->AddRectFilled({c.x - 7 * unit, c.y - 3 * unit}, {c.x - 3 * unit, c.y + 3 * unit}, sc);
			dl->AddTriangleFilled({c.x - 3 * unit, c.y - 3 * unit}, {c.x + 3 * unit, c.y - 8 * unit}, {c.x + 3 * unit, c.y + 8 * unit}, sc);
			dl->AddTriangleFilled({c.x - 3 * unit, c.y - 3 * unit}, {c.x + 3 * unit, c.y + 8 * unit}, {c.x - 3 * unit, c.y + 3 * unit}, sc);
			dl->PathArcTo({c.x + 4 * unit, c.y}, 6 * unit, -0.9f, 0.9f, 8);
			dl->PathStroke(sc, 0, std::max(1.0f, 1.4f * unit));
		} else {
			VozUi::MicGlyph(dl, c, 15 * unit, DsStyle::C(DsStyle::kSoul, a));
		}
		const std::string t = std::string(I18n::T(v == 0 ? "Volumen del juego: " : "Volumen de las voces: ")) + std::to_string(val) + " %";
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {p0.x + pad + 26 * unit, y}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), t);
		const float bx1 = p1.x - pad - 8 * unit, bx0 = bx1 - std::round(220 * unit);
		const float by  = y + bs * 0.6f;
		if (sel) { // the arrows: Left / Right change it
			const ImU32 ac = DsStyle::C(DsStyle::kGoldHi, a);
			dl->AddTriangleFilled({bx0 - 16 * unit, by}, {bx0 - 9 * unit, by - 5 * unit}, {bx0 - 9 * unit, by + 5 * unit}, ac);
		}
		VozUi::LevelBar(dl, {bx0, by - 4 * unit}, {bx1 - (sel ? 14 * unit : 0), by + 4 * unit}, val, lo, hi, a, unit, sel);
		if (sel) {
			const ImU32 ac = DsStyle::C(DsStyle::kGoldHi, a);
			dl->AddTriangleFilled({bx1 + 2 * unit, by}, {bx1 - 5 * unit, by - 5 * unit}, {bx1 - 5 * unit, by + 5 * unit}, ac);
		}
		y += row;
	}
	if (BossRush::Enabled()) { // (bossrush3) the "Boss Rush" row: Enter / Cross opens its panel (choose any boss)
		const int    idx = static_cast<int>(lr + n) + 3; // (voz-vol) under the two volume rows
		const bool   sel = g_sel == idx;
		const float  hot = plate(idx, sel);
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.6f};
		dl->AddNgonFilled(c, 7 * unit, DsStyle::C(SoulsUi::kGoldLight, a * 0.9f), 4); // a small gold diamond
		const std::string t = std::string(I18n::T("Boss Rush: elegir jefe")) + " (Intro / Cruz)";
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {p0.x + pad + 26 * unit, y}, sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * (0.85f + 0.15f * hot)), t);
		y += row;
	}
	y += 6 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, a * 0.6f, unit);
	y += 16 * unit;
	for (const auto& l: help) {
		const ImU32 col = (l.col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(((l.col >> IM_COL32_A_SHIFT) & 0xFF) * a) << IM_COL32_A_SHIFT);
		SoulsUi::Ink(dl, SoulsUi::TextFor(l.text), l.size, {p0.x + pad, y}, col, l.text, help_w);
		y += l.height + 6 * unit;
	}
	Bump();
}

} // namespace Invocar
