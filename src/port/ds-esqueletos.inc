// (rando-esqueletos) The 4-1 skeletons (c4020 / c4021 / c4022, the ones that rise from the ground) placed by the
// randomizer in other maps stayed lying, never moving. Data (m03_01_00_00.lua, the game's script): in 4-1 each one is
// started "collapsed" and logic-off and woken by the MAP's own event when the player comes within 30 m:
//     OnPlayerDistanceInTargetAttribute(ActionID, 10000, SkeletonID, "OnEvent_"..ActionID, 30.0, ...)  ->  Move_Skeleton:
//     StopLoopAnimation(id); PlayAnimation(id, 7001); SetSpStayAndDamageAnimId(id, -1, -1); SetColiEnable(id, true);
//     EnableLogic(id, true)
// (their MSB typedata +0x30 = 7000, the collapsed stay animation, in all 30 of 4-1). Other maps have no such event, so
// nothing wakes them. Here, with the randomizer on and outside 4-1, the same calls are made on the game thread when the
// player comes within 30 m, through the game's own functions on the character (Ghidra, eboot 01.007.000; the Lua
// table built by FUN_002455c0, each name followed by its function):
//   StopLoopAnimation  0x217950 -> FUN_001fc8a0: chr by entity, FUN_00335290(chr) then FUN_0038ac70(chr+0x38 ChrCtrl);
//   SetSpStayAndDamageAnimId 0x21c110 -> FUN_00207d60: ChrCtrl +0x250 stay, +0x254 damage, +0x258 the third, +0x260 = 1;
//   EnableLogic 0x216c10 -> FUN_001fa5e0: chr by entity, then its vtable +800 (chr, on, 0).
// The character itself is used (the entity of a randomizer slot may be -1), so the same functions are called past
// their entity lookup. The rise animation 7001 is not played (its call needs the event manager's id path): the AI
// stands it up. Each skeleton once per load. Logs [esqueletos].
namespace Esqueletos {
namespace Inv = Loader::DemonsSoulsInventory;

bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_DS_RANDOMIZER"); return v != nullptr && v[0] == '1'; }();
	return on;
}
bool IsSkeleton(int32_t model) { return model == 4020 || model == 4021 || model == 4022; }

void Tick() {
	if (!On() || !Inv::Ready()) return;
	static auto last = std::chrono::steady_clock::now();
	if (std::chrono::steady_clock::now() - last < std::chrono::milliseconds(500)) return;
	last = std::chrono::steady_clock::now();
	const uint32_t uid = BossRush::MapUid();
	static uint32_t  seen_uid = 0;
	static std::set<uint64_t> woken;
	if (uid != seen_uid) seen_uid = uid, woken.clear(); // another load: the characters are new
	if ((uid >> 24u) == 3u && ((uid >> 16u) & 0xffu) == 1u) return; // 4-1: its own script wakes them
	const uint64_t man = BossRush::Rd64(BossRush::kEb + 0x27cf378);
	if (man == 0) return;
	const uint64_t me = BossRush::Rd64(man + 0x258);
	float          pp[3] {}, yaw = 0;
	if (me == 0 || !Loader::DemonsSoulsWarp::PlayerPlace(pp, &yaw)) return;
	const int32_t  n = BossRush::Rd32s(man + 0x24);
	const uint64_t arr = BossRush::Rd64(man + 0x18);
	for (int32_t i = 0; i < n && i < 4096 && arr != 0; i++) {
		const uint64_t c = BossRush::Rd64(arr + 8u * static_cast<uint64_t>(i));
		if (c == 0 || c == me || woken.count(c) != 0) continue;
		const int32_t model = BossRush::Rd32s(c + 0xa0);
		if (!IsSkeleton(model) || BossRush::Rd32s(c + 0x710) <= 0) continue;
		const uint64_t ctrl = BossRush::Rd64(c + 0x38), body = ctrl ? BossRush::Rd64(ctrl + 0x20) : 0;
		float          p[3] {};
		if (body == 0 || !BossRush::Gr(body + 0x20, p, 12)) continue;
		const float d = std::sqrt((p[0] - pp[0]) * (p[0] - pp[0]) + (p[1] - pp[1]) * (p[1] - pp[1]) + (p[2] - pp[2]) * (p[2] - pp[2]));
		if (d > 30.0f) continue;
		woken.insert(c);
		const int32_t npc = BossRush::Rd32s(c + 0xac);
		Inv::Post([c, ctrl, model, npc, d] {
			using Check = bool(KYTY_SYSV_ABI*)(uint64_t chr);
			using Stop  = void(KYTY_SYSV_ABI*)(uint64_t ctrl);
			using Logic = void(KYTY_SYSV_ABI*)(uint64_t chr, int on, int extra);
			if (BossRush::Rd64(c + 0x38) != ctrl) return; // gone meanwhile
			if (reinterpret_cast<Check>(BossRush::kEb + 0x335290)(c)) reinterpret_cast<Stop>(BossRush::kEb + 0x38ac70)(ctrl); // StopLoopAnimation
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x250) = -1;                                                         // SetSpStayAndDamageAnimId(-1, -1)
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x254) = -1;
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x258) = -1;
			*reinterpret_cast<volatile uint8_t*>(ctrl + 0x260) = 1;
			const uint64_t vt = BossRush::Rd64(c);
			const uint64_t fn = vt ? BossRush::Rd64(vt + 800) : 0;
			if (fn != 0) reinterpret_cast<Logic>(fn)(c, 1, 0); // EnableLogic(true)
			std::printf("[esqueletos] esqueleto c%d (NpcParam %d) a %.1f m: animacion de tumbado parada, espera especial anulada, logica %s\n", model, npc, d,
			            fn != 0 ? "ON" : "sin funcion");
			std::fflush(stdout);
		});
	}
}
} // namespace Esqueletos
