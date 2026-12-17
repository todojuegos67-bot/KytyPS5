// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (rando-esqueletos) The 4-1 skeletons (c4020 / c4021 / c4022, the ones that rise from the ground) placed by the
// randomizer in other maps stayed lying, never moving. Data (m03_01_00_00.lua, the game's script): in 4-1 each one is
// started "collapsed" and logic-off and woken by the MAP's own event when the player comes within 30 m:
//     OnPlayerDistanceInTargetAttribute(ActionID, 10000, SkeletonID, "OnEvent_"..ActionID, 30.0, ...)  ->  Move_Skeleton:
//     StopLoopAnimation(id); PlayAnimation(id, 7001); SetSpStayAndDamageAnimId(id, -1, -1); SetColiEnable(id, true);
//     EnableLogic(id, true)
// (their MSB typedata +0x30 = 7000, the collapsed stay animation, in all 30 of 4-1). Other maps have no such event, so
// nothing wakes them. Here, with the randomizer on and outside 4-1, the same calls are made on the game thread when the
// player comes within 30 m, with the game's own functions on the character (Ghidra, eboot 01.007.000). The Lua table
// (FUN_002455c0): each registration is "CALL [RAX+0x58]" with RSI = the function's descriptor and RDX = its name; the
// descriptor's function (+8) is stored BEFORE that call (the LEA after a call fills the NEXT descriptor):
//   StopLoopAnimation        desc 0x27b4020 -> 0x217930 -> FUN_001fa450(man, id): chr by entity, then FUN_00335120(chr)
//   PlayAnimation            desc 0x27b39d8 -> 0x2166d0 -> FUN_001fa010(man, id, anim, 0, 0, 0): if !FUN_00334440(chr):
//                            chr+0x57e bit 11 = 0, FUN_00324fa0(chr, anim, 0)
//   SetSpStayAndDamageAnimId desc 0x27b5be0 -> 0x21c0f0 -> FUN_00207d60(man, id, stay, damage, -1): ChrCtrl +0x250 stay,
//                            +0x254 damage, +0x258 -1, +0x260 = 1
//   EnableLogic              desc 0x27b3b88 -> 0x216bf0 -> FUN_001fa530(man, id, on): FUN_00331700(chr, on); then if
//                            vtable+0x120(chr) and FUN_00326a00(chr) != 0: its +0x50 / +0x58 = the 16 bytes at 0x2514450
// The same calls are made on the character itself (the entity of a randomizer slot may be -1), in the script's order:
// StopLoopAnimation, PlayAnimation 7001 (the rise), SetSpStayAndDamageAnimId(-1, -1), EnableLogic(true). The collision
// is left as is (outside 4-1 nobody turned it off). Each skeleton once per load. Logs [esqueletos].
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
			using Chr1  = uint64_t(KYTY_SYSV_ABI*)(uint64_t chr);
			using Anim  = void(KYTY_SYSV_ABI*)(uint64_t chr, int anim, int extra);
			using Logic = void(KYTY_SYSV_ABI*)(uint64_t chr, int on);
			constexpr uint64_t E = BossRush::kEb;
			if (BossRush::Rd64(c + 0x38) != ctrl || BossRush::Rd32s(c + 0x710) <= 0) return; // gone or dead meanwhile
			reinterpret_cast<Chr1>(E + 0x335120)(c); // StopLoopAnimation
			bool anim = false;
			if ((reinterpret_cast<Chr1>(E + 0x334440)(c) & 0xff) == 0) { // PlayAnimation(7001): the rise
				*reinterpret_cast<volatile uint32_t*>(c + 0x57e) &= ~0x800u;
				reinterpret_cast<Anim>(E + 0x324fa0)(c, 7001, 0);
				anim = true;
			}
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x250) = -1; // SetSpStayAndDamageAnimId(-1, -1)
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x254) = -1;
			*reinterpret_cast<volatile int32_t*>(ctrl + 0x258) = -1;
			*reinterpret_cast<volatile uint8_t*>(ctrl + 0x260) = 1;
			reinterpret_cast<Logic>(E + 0x331700)(c, 1); // EnableLogic(true)
			const uint64_t vt = BossRush::Rd64(c), f120 = vt ? BossRush::Rd64(vt + 0x120) : 0;
			if (f120 != 0 && (reinterpret_cast<Chr1>(f120)(c) & 0xff) != 0) {
				const uint64_t ai = reinterpret_cast<Chr1>(E + 0x326a00)(c);
				if (ai != 0) {
					std::memcpy(reinterpret_cast<void*>(ai + 0x50), reinterpret_cast<const void*>(E + 0x2514450), 16);
				}
			}
			std::printf("[esqueletos] esqueleto c%d (NpcParam %d) a %.1f m: parada la animacion de tumbado, %s, espera especial anulada, logica ON\n", model, npc,
			            d, anim ? "animacion 7001 de levantarse" : "sin animacion (ocupado)");
			std::fflush(stdout);
		});
	}
}
} // namespace Esqueletos
