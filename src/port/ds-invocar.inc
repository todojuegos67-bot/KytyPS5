// (invocar1) KYTY_INVOCAR=1 (off by default): F3 in the game opens the list of the players who are in the game right now
// (same server as the chat: only account names, never an IP); Enter invites the chosen one. The other player gets a
// notice "<name> te pide ayuda en su mundo. ¿Aceptas?  Sí / No" that stays until answered. The answer comes back to the
// inviter as a notice. (invocar6) Phase 2: on "Sí" a 5 s countdown, then the guest's game puts down an INVISIBLE blue
// sign (no stone, no effect) that the server gives only to that host; the host's emulator touches it through the game's
// own functions (below, GameThreadTick): the game creates the session, invites, and the guest enters with its fog.
// Included by ds-menu.cpp after ChatUi (uses its Toast, the account in g_saved and the overlay's fonts).
// Keys: F3 list (always, also over the game's menu: the native panel moved to F4), Up/Down choose, Enter
// invite, Supr cancel your invitation, Esc/F3 close. Notice: Left/Right + Enter, or S / N (pad: D-pad + A).
// (mando1) Pad: START + X (Cross / A) opens / closes the list; D-pad / left stick choose, X accept, Triangle (Y)
// withdraw, Circle (B) close.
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

// (invocar8) The countdown's tick: 90 ms, a soft bell (A5; C6 on the last one), as ChatUi::Chime (PlaySoundW, memory).
void Beep(bool last) {
#if defined(_WIN32)
	static std::vector<uint8_t> wav[2];
	auto& w = wav[last ? 1 : 0];
	if (w.empty()) {
		const int            rate = 44100, n = rate * 18 / 100;
		const float          f    = last ? 1046.5f : 880.0f;
		std::vector<int16_t> pcm(n);
		for (int i = 0; i < n; i++) {
			const float t = static_cast<float>(i) / rate;
			const float a = std::min(1.0f, t * 300.0f) * std::exp(-t * 22.0f);
			pcm[i]        = static_cast<int16_t>(std::clamp(a * (std::sin(6.2831853f * f * t) + 0.2f * std::sin(6.2831853f * f * 3 * t)) * 0.22f, -1.0f, 1.0f) * 32767);
		}
		auto put32 = [&](uint32_t v) { for (int k = 0; k < 4; k++) w.push_back(static_cast<uint8_t>(v >> (8 * k))); };
		auto put16 = [&](uint16_t v) { w.push_back(static_cast<uint8_t>(v)); w.push_back(static_cast<uint8_t>(v >> 8)); };
		const uint32_t bytes = static_cast<uint32_t>(n * 2);
		for (char c: std::string("RIFF")) w.push_back(static_cast<uint8_t>(c));
		put32(36 + bytes);
		for (char c: std::string("WAVEfmt ")) w.push_back(static_cast<uint8_t>(c));
		put32(16); put16(1); put16(1); put32(rate); put32(rate * 2); put16(2); put16(16);
		for (char c: std::string("data")) w.push_back(static_cast<uint8_t>(c));
		put32(bytes);
		const auto* b = reinterpret_cast<const uint8_t*>(pcm.data());
		w.insert(w.end(), b, b + bytes);
	}
	PlaySoundW(reinterpret_cast<LPCWSTR>(w.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
	(void)last;
#endif
}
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
	if (load_info && have_dest && gd != 0) {
		auto* f = reinterpret_cast<float*>(gd + 0xb40);
		f[0] = dest[0], f[1] = dest[1], f[2] = dest[2];
	}
	std::printf("[invocar] aparicion: SetSosSignPos %s, sitio %s (%s)\n", load_info ? "ok" : "FALLO", have_dest ? "del anfitrion" : "propio",
	            dest_text.empty() ? "sin destino del servidor" : dest_text.c_str());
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
		if (HostSpot(&spot)) {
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
bool Visible() { return Enabled() && (g_panel.load() || Prompting() || Joining() || CupShowing() || Regalo::Showing()); }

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

// The worker: one call every 2 s ("lista"), or at once for an invitation / an answer.
void Start() {
	if (!Enabled() || g_started.exchange(true)) return;
	const std::string name = g_saved.online_name, pass = g_saved.online_password;
	std::printf("[invocar] activo (KYTY_INVOCAR=1): F3 lista de jugadores en el juego, cuenta %s\n", name.c_str());
	Libs::Network::Online::SetGameThreadHook(&GameThreadTick); // (invocar6)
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
			const bool        ok = On::Invoke(host, name, pass, op[0], invite ? op[1] : std::string(), inv_id, op[2] == "1", &st, &err);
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
					if (!st.dest.empty()) g_dest = st.dest; // (invocar11)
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
							                       : "[invocar] %s te pide ayuda (aviso en pantalla hasta que contestes)\n", i.from.c_str());
							std::lock_guard tl(ChatUi::g_cm);
							ChatUi::Chime(false);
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
						if (a.yes && a.invasion) { // (duelo1) I am the red: 5 s, then my red sign for that host
							g_join_host   = a.who;
							g_dest.clear();
							g_sign_type   = 1;
							g_count_start = std::chrono::steady_clock::now();
							g_counting    = true;
							g_last_beep   = 0;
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

void Answer(bool yes) { // (g_m held)
	if (g_inbox.empty()) return;
	const On::Invitation i = g_inbox.front();
	g_inbox.pop_front();
	g_choice = 0;
	Queue("responder", i.id, yes);
	std::printf("[invocar] respondes %s a %s\n", yes ? "SI" : "NO", i.from.c_str());
	std::fflush(stdout);
	if (yes && i.invasion) return; // (duelo1) a duel: the challenger comes to my world (its red sign; the server says whose)
	if (yes) { // (invocar6) 5, 4, 3, 2, 1 on screen; then the invisible sign (the game thread), then the host's fog
		g_sign_type   = 2;
		g_in_duel     = false; // (duelo2) a co-op summon
		g_join_host   = i.from;
		g_dest.clear(); // (destino1) a spot from an earlier summon is not this host's
		g_count_start = std::chrono::steady_clock::now();
		g_counting    = true;
		g_last_beep   = 0;
		g_waiting     = false;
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

// The list's action keys, keyboard and pad alike (g_m held). dir: -1 up, +1 down; 'e' Enter / X; 'd' Supr; 'c' close.
void ListKey(int dir, char act) {
	const int lr   = LeaveRow() != 0 ? 1 : 0;
	const int n    = static_cast<int>(g_online.size());
	const int rows = n + lr;
	if (dir != 0) g_sel = rows > 0 ? (g_sel + rows + dir) % rows : 0;
	if (act == 'e') {
		if (lr == 1 && g_sel == 0) {
			g_leave = true;
			g_panel = false;
			std::printf("[invocar] elegido: %s\n", LeaveRow() == 1 ? "volver a tu mundo" : "despedir a los invitados");
			std::fflush(stdout);
		} else if (g_sent_id.empty() && g_sent_to.empty() && g_sel - lr >= 0 && g_sel - lr < n) {
			g_sent_to = g_online[static_cast<size_t>(g_sel - lr)];
			Queue("invitar", g_sent_to, g_mode.load() == 1); // (duelo1) the Invasion tab: a duel
		}
	}
	if (act == 'd' && !g_sent_id.empty()) Queue("cancelar", g_sent_id, false);
	if (act == 'c') g_panel = false;
}

void TogglePanel() {
	g_panel = !g_panel.load();
	g_sel   = 0;
	std::printf("[invocar] lista %s\n", g_panel.load() ? "abierta" : "cerrada");
	std::fflush(stdout);
}

// Window thread. true: the event is ours (it does not reach the game).
bool OnEvent(const SDL_Event& e) {
	if (!Enabled()) return false;
	static bool           start_held = false, start_used = false, a_eaten = false;
	static SDL_JoystickID start_pad  = 0;
	static int            stick_dir  = 0;
	std::lock_guard lock(g_m);
	const bool prompt = !g_inbox.empty();
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (prompt) { // the notice first: it stays until answered
			if (e.key.repeat != 0 && (k == SDLK_s || k == SDLK_y || k == SDLK_n || k == SDLK_RETURN)) return true;
			if (k == SDLK_s || k == SDLK_y) { Answer(true); Bump(); return true; }
			if (k == SDLK_n) { Answer(false); Bump(); return true; }
			if (k == SDLK_LEFT || k == SDLK_RIGHT) { g_choice ^= 1; Bump(); return true; }
			if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { Answer(g_choice == 0); Bump(); return true; }
		}
		if (k == SDLK_F3) {
			if (e.key.repeat == 0) TogglePanel();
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
			case SDLK_LEFT:
			case SDLK_RIGHT: g_mode = g_mode.load() ^ 1; break; // (duelo1) the tab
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
		// the combo: START held (really held now: a release we never saw cannot leave it on) + X
		if (b == SDL_CONTROLLER_BUTTON_A && start_held && start_down(e.cbutton.which)) {
			start_used = true;
			a_eaten    = true;
			TogglePanel();
			if (g_panel.load()) StickRest(e.cbutton.which);
			Bump();
			return true;
		}
		if (start_held && !start_down(e.cbutton.which)) start_held = false; // (its release went elsewhere)
		if (prompt) { // the notice: D-pad left / right move, X = the chosen one (Si first), Circle = No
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
			case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
			case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
			case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: g_mode = g_mode.load() ^ 1; break; // (duelo1) the tab
			case SDL_CONTROLLER_BUTTON_X: break;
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
		if (g_panel.load() || prompt) {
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

// A dark stone card with a gold edge (the chat notices' look), drawn on the foreground list: no ImGui input needed.
void Card(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float unit) {
	const float r = 12 * unit;
	for (int k = 3; k >= 1; k--)
		dl->AddRectFilled({p0.x - k * 3 * unit, p0.y - k * 2 * unit}, {p1.x + k * 3 * unit, p1.y + k * 5 * unit}, IM_COL32(0, 0, 0, 40), r + k * 3 * unit);
	dl->AddRectFilledMultiColor(p0, p1, IM_COL32(30, 28, 34, 240), IM_COL32(22, 21, 26, 240), IM_COL32(14, 14, 18, 240), IM_COL32(20, 19, 24, 240));
	dl->AddRect(p0, p1, IM_COL32(222, 196, 140, 210), r, 0, std::max(1.0f, 1.6f * unit));
	dl->AddRect({p0.x + 4 * unit, p0.y + 4 * unit}, {p1.x - 4 * unit, p1.y - 4 * unit}, IM_COL32(222, 196, 140, 60), r * 0.7f, 0, 1.0f);
}

void Draw(float width, float height) {
	if (Enabled()) { // (ronda1, regalo1) the round's cup: 6.5 s; it rises with a glow, light rays turning behind it,
		              // sparks flying out, a short fanfare (the port's own sound); the winners also read "200 almas"
		std::lock_guard lock(g_m);
		const auto now = std::chrono::steady_clock::now();
		if (!g_cup_on && !g_cups.empty()) {
			g_cup_on    = true;
			g_cup_start = now;
			const auto& w = g_cups.front().winners;
			if (std::find(w.begin(), w.end(), g_saved.online_name) != w.end()) Regalo::Fanfare();
			else Regalo::Lost(); // (perder1)
		}
		if (g_cup_on) {
			constexpr float kLen = 6.5f;
			const float     t    = std::chrono::duration<float>(now - g_cup_start).count();
			if (t > kLen) {
				g_cup_on = false;
				g_cups.pop_front();
			} else {
				const auto& cup  = g_cups.front();
				const bool  won  = std::find(cup.winners.begin(), cup.winners.end(), g_saved.online_name) != cup.winners.end();
				const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
				if (!won) { // (perder1) the loser: "HAS PERDIDO" and who won, sober (no rays, no sparks), fading in and out
					const float in = std::clamp(t / 0.6f, 0.0f, 1.0f), out = std::clamp((kLen - t) / 0.6f, 0.0f, 1.0f), a = std::min(in, out);
					auto*       dl = ImGui::GetForegroundDrawList();
					ImFont*     f  = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
					dl->AddRectFilled({0, 0}, {width, height}, IM_COL32(0, 0, 0, static_cast<int>(130 * a)));
					const float cy = height * 0.38f - (1.0f - in) * 30 * unit;
					dl->AddRectFilled({0, cy - 20 * unit}, {width, cy + 190 * unit + cup.all.size() * 32 * unit}, IM_COL32(40, 8, 8, static_cast<int>(120 * a)));
					const auto line = [&](const std::string& str, float size, float y, ImU32 col) {
						const float  wrap = width * 0.8f;
						const ImVec2 sz   = f->CalcTextSizeA(size, FLT_MAX, wrap, str.c_str());
						dl->AddText(f, size, {(width - sz.x) * 0.5f + 2, y + 2}, IM_COL32(0, 0, 0, static_cast<int>(220 * a)), str.c_str(), nullptr, wrap);
						dl->AddText(f, size, {(width - sz.x) * 0.5f, y}, col, str.c_str(), nullptr, wrap);
						return sz.y;
					};
					std::string names;
					for (const auto& n: cup.winners) names += (names.empty() ? "" : ", ") + n;
					char pts[64];
					std::snprintf(pts, sizeof(pts), " (%lld %s)", cup.points, cup.duel ? I18n::T("victorias") : I18n::T("pts"));
					const int alpha = static_cast<int>(255 * a);
					float     y     = cy;
					y += line(I18n::T("HAS PERDIDO"), std::round(64 * unit), y, IM_COL32(220, 70, 60, alpha)) + 12 * unit;
					y += line(std::string(cup.winners.size() > 1 ? I18n::T("Ganadores: ") : I18n::T("Ganador: ")) + names + pts, std::round(34 * unit), y,
					          IM_COL32(236, 226, 214, alpha)) + 16 * unit;
					// the round's table: everybody by points (ties share the place)
					const float rs = std::round(26 * unit), cw = 420 * unit, x0 = (width - cw) * 0.5f;
					int         place = 0;
					long long   prev  = -1;
					for (size_t k = 0; k < cup.all.size() && k < 6; k++) {
						const auto& [n, v] = cup.all[k];
						if (v != prev) place = static_cast<int>(k) + 1, prev = v;
						const bool me  = n == g_saved.online_name;
						const ImU32 col = me ? IM_COL32(250, 220, 150, alpha) : IM_COL32(236, 226, 214, alpha);
						char a1[16], a3[48];
						std::snprintf(a1, sizeof(a1), "%d.", place);
						std::snprintf(a3, sizeof(a3), "%lld %s", v, I18n::T("pts"));
						const ImVec2 s3 = f->CalcTextSizeA(rs, FLT_MAX, 0, a3);
						dl->AddText(f, rs, {x0, y}, col, a1);
						dl->AddText(f, rs, {x0 + 50 * unit, y}, col, n.c_str());
						dl->AddText(f, rs, {x0 + cw - s3.x, y}, col, a3);
						y += rs + 6 * unit;
					}
					Bump();
					return;
				}
				const float in   = std::clamp(t / 0.45f, 0.0f, 1.0f), out = std::clamp((kLen - t) / 0.6f, 0.0f, 1.0f);
				const float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
				const float pop  = ease * (1.0f + 0.12f * std::sin(std::min(t, 0.9f) * 7.0f) * (1.0f - std::min(t / 0.9f, 1.0f)));
				const float a    = std::min(in, out), glow = (0.6f + 0.4f * std::sin(t * 4.0f)) * a;
				const float rise = 1.0f - std::pow(1.0f - std::clamp(t / 0.9f, 0.0f, 1.0f), 3.0f); // the cup rises into place
				auto*       dl   = ImGui::GetForegroundDrawList();
				ImFont*     f    = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
				const ImVec2 c {width * 0.5f, height * (0.46f - 0.11f * rise)};
				const float  s = 120 * unit * pop;
				dl->AddRectFilled({0, 0}, {width, height}, IM_COL32(0, 0, 0, static_cast<int>(120 * a)));
				// light rays turning slowly behind the cup
				const int   kRays = 18;
				const float spin  = t * 0.35f, len = s * 3.4f;
				for (int i = 0; i < kRays; i++) {
					const float ang = spin + i * 6.2831853f / kRays, half = (i % 2 == 0 ? 0.075f : 0.045f);
					const int   ra  = static_cast<int>((i % 2 == 0 ? 70 : 40) * a * (0.75f + 0.25f * std::sin(t * 2.0f + i)));
					dl->AddTriangleFilled(c, {c.x + std::cos(ang - half) * len, c.y + std::sin(ang - half) * len},
					                      {c.x + std::cos(ang + half) * len, c.y + std::sin(ang + half) * len}, IM_COL32(255, 214, 120, ra));
				}
				for (int k = 6; k >= 1; k--) // a soft halo
					dl->AddCircleFilled(c, s * (0.45f + 0.22f * k) * (1.0f + 0.04f * glow), IM_COL32(255, 210, 120, static_cast<int>(18 * a * glow)), 48);
				// sparks: each flies out from the cup, fades, and starts again (fixed pseudo-random paths)
				for (int i = 0; i < 46; i++) {
					const uint32_t hsh  = static_cast<uint32_t>(i) * 2654435761u;
					const float    r0   = static_cast<float>(hsh & 0xffff) / 65535.0f, r1 = static_cast<float>(hsh >> 16) / 65535.0f;
					const float    per  = 1.4f + r1 * 1.2f, ph = std::fmod(t + r0 * per, per) / per;
					const float    ang  = r0 * 6.2831853f, dist = s * (0.3f + ph * (1.6f + r1 * 1.4f));
					const ImVec2   p    {c.x + std::cos(ang) * dist, c.y + std::sin(ang) * dist - ph * ph * s * 0.4f};
					const float    sz   = unit * (2.0f + 3.5f * r1) * (1.0f - ph * 0.6f);
					const int      sa   = static_cast<int>(255 * a * (1.0f - ph) * std::min(1.0f, t * 2.0f));
					dl->AddLine({p.x - sz * 2, p.y}, {p.x + sz * 2, p.y}, IM_COL32(255, 240, 190, sa), std::max(1.0f, sz * 0.5f));
					dl->AddLine({p.x, p.y - sz * 2}, {p.x, p.y + sz * 2}, IM_COL32(255, 240, 190, sa), std::max(1.0f, sz * 0.5f));
					dl->AddCircleFilled(p, sz * 0.7f, IM_COL32(255, 226, 150, sa));
				}
				DrawCup(dl, c, s, glow);
				const auto text = [&](const std::string& str, float size, float y, ImU32 col) {
					const float  wrap = width * 0.8f;
					const ImVec2 sz   = f->CalcTextSizeA(size, FLT_MAX, wrap, str.c_str());
					dl->AddText(f, size, {c.x - sz.x * 0.5f + 2, y + 2}, IM_COL32(0, 0, 0, static_cast<int>(200 * a)), str.c_str(), nullptr, wrap);
					dl->AddText(f, size, {c.x - sz.x * 0.5f, y}, col, str.c_str(), nullptr, wrap);
					return sz.y;
				};
				const int   alpha = static_cast<int>(255 * a);
				std::string names;
				for (const auto& n: cup.winners) names += (names.empty() ? "" : ", ") + n;
				float y = c.y + s * 0.95f;
				y += text(cup.duel ? I18n::T("¡VICTORIA EN DUELO!") : I18n::T("COPA GANADOR RONDA"), std::round(46 * unit), y, IM_COL32(240, 206, 120, alpha)) + 8 * unit;
				if (cup.winners.size() > 1) y += text(I18n::T("EMPATE"), std::round(34 * unit), y, IM_COL32(232, 226, 214, alpha)) + 6 * unit;
				y += text(names, std::round(38 * unit), y, IM_COL32(255, 255, 255, alpha)) + 6 * unit;
				char pts[64];
				std::snprintf(pts, sizeof(pts), "%lld %s", cup.points, cup.duel ? I18n::T("victorias") : I18n::T("pts"));
				y += text(pts, std::round(28 * unit), y, IM_COL32(200, 194, 180, alpha)) + 12 * unit;
				if (won) { // (regalo1) the reward, with a little pulse
					const float pulse = 1.0f + 0.05f * std::sin(t * 6.0f);
					text(I18n::T("¡Has obtenido 200 almas!"), std::round(34 * unit * pulse), y, IM_COL32(255, 222, 140, alpha));
				}
				Bump();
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
	}
	if (!Visible()) return;
	std::lock_guard lock(g_m);
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
	auto*       dl   = ImGui::GetForegroundDrawList();
	const ImU32 gold = IM_COL32(236, 206, 140, 255), ink = IM_COL32(232, 226, 214, 235), dim = IM_COL32(170, 164, 150, 220);
	const float ts = std::round(30 * unit), bs = std::round(23 * unit), pad = std::round(22 * unit);
	if (!g_inbox.empty()) { // the notice, centred: stays until answered
		const On::Invitation& i = g_inbox.front();
		const std::string     title = i.from + (i.invasion ? I18n::T(" te desafía a un duelo.") : I18n::T(" te pide ayuda en su mundo."));
		const float           w = std::round(760 * unit);
		const float           th = f->CalcTextSizeA(ts, FLT_MAX, w - pad * 2, title.c_str()).y; // (ayuda1) wrapped title
		const float           qh = f->CalcTextSizeA(bs, FLT_MAX, w - pad * 2, I18n::T("¿Aceptas?")).y;
		const char*           hint = I18n::T("Mando: cruceta elegir · Cruz (A) aceptar · Círculo (B) No");
		const float           hh = f->CalcTextSizeA(bs * 0.8f, FLT_MAX, w - pad * 2, hint).y; // (mando2) the pad's keys
		const float           bw = std::round(220 * unit), bh = std::round(56 * unit);
		const float           h  = std::round(pad + th + 10 * unit + qh + 24 * unit + bh + 14 * unit + hh + pad);
		const ImVec2          p0 {std::round((width - w) * 0.5f), std::round(height * 0.30f)}, p1 {p0.x + w, p0.y + h};
		Card(dl, p0, p1, unit);
		dl->AddText(f, ts, {p0.x + pad, p0.y + pad}, gold, title.c_str(), nullptr, w - pad * 2);
		dl->AddText(f, bs, {p0.x + pad, p0.y + pad + th + 10 * unit}, ink, I18n::T("¿Aceptas?"), nullptr, w - pad * 2);
		const float by = p1.y - pad - hh - 14 * unit - bh;
		dl->AddText(f, bs * 0.8f, {p0.x + pad, p1.y - pad - hh}, dim, hint, nullptr, w - pad * 2);
		for (int k = 0; k < 2; k++) {
			const ImVec2 b0 {p0.x + w * 0.5f + (k == 0 ? -bw - 20 * unit : 20 * unit), by}, b1 {b0.x + bw, by + bh};
			const bool   hot = g_choice == k;
			dl->AddRectFilled(b0, b1, hot ? IM_COL32(120, 98, 58, 235) : IM_COL32(40, 37, 44, 235), 8 * unit);
			dl->AddRect(b0, b1, hot ? gold : IM_COL32(222, 196, 140, 110), 8 * unit, 0, std::max(1.0f, 1.4f * unit));
			const char*  t  = k == 0 ? I18n::T("Sí (S)") : I18n::T("No (N)");
			const ImVec2 sz = f->CalcTextSizeA(bs, FLT_MAX, 0, t);
			dl->AddText(f, bs, {b0.x + (bw - sz.x) * 0.5f, b0.y + (bh - sz.y) * 0.5f}, hot ? gold : ink, t);
		}
		Bump();
		return;
	}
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
			const float       w     = std::round(620 * unit);
			const std::string title = std::string(I18n::T("Entrando en el mundo de ")) + g_join_host;
			const float       th    = f->CalcTextSizeA(ts, FLT_MAX, w - pad * 2, title.c_str()).y; // (ayuda1) wrapped title
			const float       wh    = f->CalcTextSizeA(bs, FLT_MAX, w - pad * 2, I18n::T("Esperando al anfitrión...")).y;
			const float       h     = std::round(pad + th + (g_counting ? 6 * unit + 120 * unit : 10 * unit + wh) + pad);
			const ImVec2      p0 {std::round((width - w) * 0.5f), std::round(height * 0.30f)}, p1 {p0.x + w, p0.y + h};
			Card(dl, p0, p1, unit);
			dl->AddText(f, ts, {p0.x + pad, p0.y + pad}, gold, title.c_str(), nullptr, w - pad * 2);
			if (g_counting) {
				const int    shown = std::clamp(5 - static_cast<int>(secs), 1, 5);
				if (shown != g_last_beep) { // (invocar8) a short tick on each number (the port's own sound: the game's
					g_last_beep = shown;     // sounds would need a call into its sound engine)
					Beep(shown == 1);
				}
				char         num[8];
				std::snprintf(num, sizeof(num), "%d", shown);
				const float  big = std::round(110 * unit);
				const ImVec2 sz  = f->CalcTextSizeA(big, FLT_MAX, 0, num);
				dl->AddText(f, big, {p0.x + (w - sz.x) * 0.5f, p0.y + pad + th + 6 * unit}, ink, num);
			} else {
				dl->AddText(f, bs, {p0.x + pad, p0.y + pad + th + 10 * unit}, dim, I18n::T("Esperando al anfitrión..."), nullptr, w - pad * 2);
			}
			Bump();
			if (!g_panel.load()) return;
		}
	}
	// (copa-lista1) the cup, the gift notices and the countdown keep this overlay "visible" (Visible()): the list itself
	// only when it was opened (F3 / START + X). Before, the round's cup drew the list as if F3 had been pressed.
	if (!g_panel.load()) return;
	// the list, top left
	const float w = std::round(680 * unit), row = std::round(40 * unit); // (nivel1) 520 -> 680: the points on the right
	const size_t n  = g_online.size();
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
	const float           help_w = w - pad * 2;
	const auto            add_help = [&](const std::string& t, float size, ImU32 col) {
		help.push_back({t, size, col, f->CalcTextSizeA(size, FLT_MAX, help_w, t.c_str()).y});
	};
	if (!g_error.empty()) add_help(g_error, bs * 0.9f, IM_COL32(240, 150, 120, 255));
	if (!g_sent_to.empty()) {
		add_help(I18n::T("Teclado: Supr retirar la invitación · Esc / F3 cerrar"), bs * 0.85f, dim);
		add_help(I18n::T("Mando: Triángulo (Y) retirar la invitación · Círculo (B) cerrar"), bs * 0.85f, dim);
	} else {
		add_help(g_mode.load() == 1 ? I18n::T("Intro / Cruz (A): desafiar a duelo · Izquierda / Derecha, L1 / R1: pestaña")
		                            : I18n::T("Intro / Cruz (A): invitar · Izquierda / Derecha, L1 / R1: pestaña"), bs * 0.85f, gold);
		add_help(I18n::T("Teclado: Arriba / Abajo elegir · Intro aceptar · Esc / F3 cerrar"), bs * 0.85f, dim);
		add_help(I18n::T("Mando: START + Cruz (A) abrir / cerrar · Cruz (A) aceptar · Círculo (B) cerrar"), bs * 0.85f, dim);
	}
	float help_h = 0;
	for (const auto& l: help) help_h += l.height + 6 * unit;
	const float  tab_h = std::round(bs * 1.6f); // (duelo1) the two tabs
	const float  h  = pad * 2 + ts + 14 * unit + bs * 0.9f + tab_h + (std::max<size_t>(n, 1) + lr) * row + 14 * unit + help_h;
	const ImVec2 p0 {std::round(40 * unit), std::round(96 * unit)}, p1 {p0.x + w, p0.y + h};
	Card(dl, p0, p1, unit);
	float y = p0.y + pad;
	dl->AddText(f, ts, {p0.x + pad, y}, gold, I18n::T("Invocar a un jugador"));
	{ // (grupo2) the group password this list is for, under the title
		const std::string g  = On::InvokeGroup().empty() ? std::string(On::kPublicGroup) : On::InvokeGroup();
		const std::string pw = std::string(I18n::T("Contraseña grupal:")) + " " + g;
		dl->AddText(f, bs * 0.8f, {p0.x + pad, y + ts + 2 * unit}, dim, pw.c_str());
	}
	if (g_my_points >= 0) { // (nivel1) my level, top right of the card
		const std::string mine = std::string(I18n::T("Tu nivel: ")) + Nivel::Label(g_my_points);
		const ImVec2      sz   = f->CalcTextSizeA(bs * 0.85f, FLT_MAX, 0, mine.c_str());
		const int         m    = Nivel::Medal(g_my_points);
		dl->AddText(f, bs * 0.85f, {p1.x - pad - sz.x - (m > 0 ? 26 * unit : 0), y + (ts - bs * 0.85f)}, dim, mine.c_str());
		Nivel::DrawMedal(dl, {p1.x - pad - 9 * unit, y + ts * 0.6f}, 9 * unit, m);
	}
	y += ts + 14 * unit + bs * 0.9f;
	{ // (duelo1) the tabs: Cooperativo / Invasion (Left / Right, pad L1 / R1 or D-pad)
		const char* names[2] = {I18n::T("Cooperativo"), I18n::T("Invasión")};
		float       x        = p0.x + pad;
		for (int k = 0; k < 2; k++) {
			const bool   on = g_mode.load() == k;
			const ImVec2 sz = f->CalcTextSizeA(bs, FLT_MAX, 0, names[k]);
			const ImVec2 t0 {x, y}, t1 {x + sz.x + 24 * unit, y + tab_h - 6 * unit};
			dl->AddRectFilled(t0, t1, on ? (k == 1 ? IM_COL32(120, 40, 34, 230) : IM_COL32(48, 70, 120, 230)) : IM_COL32(40, 37, 44, 200), 6 * unit);
			dl->AddRect(t0, t1, on ? gold : IM_COL32(222, 196, 140, 90), 6 * unit, 0, std::max(1.0f, 1.2f * unit));
			dl->AddText(f, bs, {x + 12 * unit, y + (tab_h - 6 * unit - sz.y) * 0.5f}, on ? gold : dim, names[k]);
			x = t1.x + 10 * unit;
		}
		y += tab_h;
	}
	if (lr != 0) {
		const bool sel = g_sel == 0;
		if (sel) dl->AddRectFilled({p0.x + pad * 0.5f, y - 4 * unit}, {p1.x - pad * 0.5f, y + row - 6 * unit}, IM_COL32(120, 98, 58, 150), 6 * unit);
		const ImVec2 c {p0.x + pad + 8 * unit, y + bs * 0.55f}; // a small door-ish arrow: back home
		dl->AddTriangleFilled({c.x - 6 * unit, c.y}, {c.x + 2 * unit, c.y - 6 * unit}, {c.x + 2 * unit, c.y + 6 * unit}, IM_COL32(222, 196, 140, 255));
		dl->AddRectFilled({c.x + 1 * unit, c.y - 2.5f * unit}, {c.x + 8 * unit, c.y + 2.5f * unit}, IM_COL32(222, 196, 140, 255));
		dl->AddText(f, bs, {p0.x + pad + 26 * unit, y}, sel ? gold : ink, I18n::T(lv == 1 ? "Volver a tu mundo" : "Despedir a los invitados"));
		y += row;
	}
	if (!g_have_list) {
		dl->AddText(f, bs, {p0.x + pad, y}, dim, I18n::T("Conectando con el servidor..."));
		y += row;
	} else if (n == 0) {
		dl->AddText(f, bs, {p0.x + pad, y}, dim, I18n::T("No hay nadie más en el juego ahora."));
		y += row;
	}
	for (size_t k = 0; k < n; k++) {
		const bool sel = static_cast<int>(k + lr) == g_sel;
		if (sel) dl->AddRectFilled({p0.x + pad * 0.5f, y - 4 * unit}, {p1.x - pad * 0.5f, y + row - 6 * unit}, IM_COL32(120, 98, 58, 150), 6 * unit);
		dl->AddCircleFilled({p0.x + pad + 8 * unit, y + bs * 0.55f}, 6 * unit, IM_COL32(120, 230, 140, 255));
		std::string line = g_online[k];
		if (line == g_sent_to) line += I18n::T("  (esperando respuesta...)");
		dl->AddText(f, bs, {p0.x + pad + 26 * unit, y}, sel ? gold : ink, line.c_str());
		if (auto dw = g_duel_wins.find(g_online[k]); dw != g_duel_wins.end() && dw->second > 0) { // (duelo2) its duel wins
			char vt[48];
			std::snprintf(vt, sizeof(vt), "%lld %s", dw->second, I18n::T("vict."));
			const ImVec2 vs = f->CalcTextSizeA(bs * 0.8f, FLT_MAX, 0, vt);
			dl->AddText(f, bs * 0.8f, {p1.x - pad - 230 * unit - vs.x, y + bs * 0.15f}, IM_COL32(230, 150, 130, 230), vt);
		}
		if (auto lv = g_levels.find(g_online[k]); lv != g_levels.end()) { // (nivel1) its points and medal, right side
			const std::string t  = Nivel::Label(lv->second);
			const ImVec2      sz = f->CalcTextSizeA(bs * 0.85f, FLT_MAX, 0, t.c_str());
			const int         m  = Nivel::Medal(lv->second);
			dl->AddText(f, bs * 0.85f, {p1.x - pad - sz.x - (m > 0 ? 26 * unit : 0), y + bs * 0.1f}, dim, t.c_str());
			Nivel::DrawMedal(dl, {p1.x - pad - 9 * unit, y + bs * 0.55f}, 9 * unit, m);
		}
		y += row;
	}
	y += 14 * unit;
	for (const auto& l: help) {
		dl->AddText(f, l.size, {p0.x + pad, y}, l.col, l.text.c_str(), nullptr, help_w);
		y += l.height + 6 * unit;
	}
	Bump();
}

} // namespace Invocar
