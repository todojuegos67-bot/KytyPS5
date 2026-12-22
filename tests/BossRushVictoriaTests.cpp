// (br-victoria 22/12) The Boss Rush's victory rule and way out (src/port/ds-bossrush-victoria.h, the code Tick runs) against
// a model of the game taken from its own scripts, for the 17 bosses, with random timings.
//   g++ -std=c++20 -O2 -I src tests/BossRushVictoriaTests.cpp -o t && ./t [cases] [seed]
// tools/bossrush-mutantes.sh breaks the header on purpose and checks that this test notices.
#include "port/ds-bossrush-victoria.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace DsBossVictoria;
constexpr int64_t kNever = int64_t {1} << 50;
namespace {
struct Spec {
	const char* name;
	uint32_t    flag;
	int         ents;     // 2: Maneater
	int         after_ms; // the flag after the (last) death: 0 the handler itself, 1000 Maneater (OnEvent_5251_1)
	bool        prisoner; // the flag only with 390 on (Fool's Idol)
	bool        cine;     // a cinematic of the game may start after the death (Fool's Idol 410)
};
constexpr Spec kSpec[17] = {
    {"Falange", 4096, 1, 0, false, false},      {"Caballero de la Torre", 4224, 1, 0, false, false}, {"Penetrador", 4360, 1, 0, false, false},
    {"Falso Rey", 4480, 1, 0, false, false},    {"Arana Acorazada", 6174, 1, 0, false, false},       {"Acechador de Fuego", 6272, 1, 0, false, false},
    {"Dios Dragon", 6400, 1, 0, false, false},  {"Idolo Necio", 5123, 1, 0, true, true},             {"Devorahombres", 5251, 2, 1000, false, false},
    {"Viejo Monje", 5380, 1, 0, false, false},  {"Juez", 4756, 1, 0, false, false},                  {"Viejo Heroe", 4895, 1, 0, false, false},
    {"Rey de las Tormentas", 4992, 1, 0, false, false}, {"Monstruo Sanguijuela", 5650, 1, 0, false, false},
    {"Coloso Sucio", 5770, 1, 0, false, false}, {"Doncella Astraea", 5889, 1, 0, false, false},      {"Rey Allant", 16952, 1, 0, false, false},
};
std::mt19937_64 g_rng;
int  R(int a, int b) { return a + static_cast<int>(g_rng() % static_cast<uint64_t>(b - a + 1)); }
bool P(int pct) { return R(0, 99) < pct; }
[[noreturn]] void Fail(const char* what, int boss, int kind, long long n) {
	std::printf("FALLO: %s (jefe %s, caso tipo %d, numero %lld)\n", what, boss >= 0 ? kSpec[boss].name : "-", kind, n);
	std::exit(1);
}
#define CHECK(c, what) do { if (!(c)) Fail(what, b, kind, n); } while (0)

// The old rule (KYTY_BOSSRUSH_VICTORIA=0): flag seen at 0 by Tick, then 1 + every entity HP 0 or gone + in the arena.
struct Old {
	bool seen0 = false, won = false;
	void Step(const FightIn& in, bool in_arena) {
		if (in.flag == 0) seen0 = true;
		else if (in.flag == 1 && seen0) {
			bool dead = true;
			for (const auto& e: in.e)
				if (e.used && e.present && e.hp != 0) dead = false;
			if (dead && in_arena) won = true;
		}
	}
};

enum Kind { Kill, KillAndDie, IdolAlive, OneOfTwo, Unload, SaveLoaded, Flicker, NoKill, Kinds };
long long g_old_fail[17][Kinds] {}, g_cases[17][Kinds] {}, g_max_accept = 0, g_max_exit = 0;

// One fight. Returns the verdict and (kill) the ms from the death to it.
Verdict RunFight(int b, int kind, long long n, int64_t* won_ms, bool* player_dead) {
	const Spec& sp = kSpec[b];
	Fight       f;
	Old         old;
	int64_t     t = 0;
	f.Arm(t);
	const int64_t death  = R(0, 40000);                          // from the arming on (0: dead before Tick's first look)
	const int64_t first  = sp.ents == 2 ? std::max<int64_t>(0, death - R(0, 20000)) : death;
	const bool    killed = kind == Kill || kind == KillAndDie || kind == IdolAlive;
	const bool    flag_comes = killed && kind != IdolAlive;
	const int64_t flag_at = death + sp.after_ms + R(0, 40);
	const int64_t hp_late = P(10) ? R(0, 700) : 0;                // the body's HP seen at 0 a little after the flag
	const int64_t gone_at = P(40) ? death + R(kind == IdolAlive ? 1000 : 200, 30000) : kNever; // the game takes the body away (she lies there: no flag, nobody removes her)
	const int64_t pdies   = kind == KillAndDie ? death + R(-300, 300) : kNever;
	const int64_t ev      = R(2000, 30000);                       // Unload / SaveLoaded / Flicker
	const int64_t ev_len  = kind == Flicker ? R(100, 5400) : R(2200, 12000);
	const int64_t blip_at = P(30) ? R(0, 60000) : -1;
	const int     blip    = R(0, 2);                              // 0 the place, 1 the flags, 2 the HP not readable, one look
	bool          blipped = false;
	const int64_t limit   = 90000;
	Verdict       v       = Verdict::None;
	while (t < limit) {
		t += R(230, 420); // (Tick: 4 times a second, plus the frame)
		FightIn in;
		in.ms          = t;
		in.here        = true;
		in.flag        = flag_comes && t >= flag_at ? 1 : 0;
		in.player_dead = t >= pdies;
		for (int i = 0; i < sp.ents; i++) {
			auto&         e  = in.e[i];
			const int64_t at = (i == 0 ? first : death) + hp_late;
			e.used           = true;
			e.present        = true;
			e.hp             = killed && t >= at ? 0 : 1000;
			if (killed && t >= gone_at + hp_late) e.present = false, e.hp = -1;
			if (kind == OneOfTwo && i == 0 && t >= first) e.hp = 0;
			if (kind == Flicker && t >= ev && t < ev + ev_len) e.hp = 0;
			if (kind == Unload && t >= ev && t < ev + ev_len) e.present = false, e.hp = -1, in.here = P(20) && t > ev + 300 ? false : in.here;
		}
		bool in_arena = true;
		if (kind == SaveLoaded && t >= ev) { // the game loaded a save in the middle: the boss's flag is the save's (1), no boss
			const bool loading = t < ev + ev_len;
			in.here  = !loading;
			in.flag  = loading ? (P(50) ? -1 : 1) : 1;
			for (auto& e: in.e) e.present = false, e.hp = -1;
			in_arena = !loading;
		}
		if (blip_at >= 0 && !blipped && t >= blip_at) {
			blipped = true;
			if (blip == 0) in.here = false;
			if (blip == 1) in.flag = -1;
			if (blip == 2) for (auto& e: in.e) e.hp = e.used ? -1 : e.hp;
		}
		if (!old.won) old.Step(in, in_arena && in.here);
		v = f.Step(in);
		if (v != Verdict::None) {
			*won_ms      = t - death;
			*player_dead = in.player_dead;
			CHECK(!f.On(), "sigue vigilando tras decidir");
			FightIn again = in;
			again.ms += 300;
			CHECK(f.Step(again) == Verdict::None, "dos victorias en un combate");
			break;
		}
	}
	g_cases[b][kind]++;
	if (killed && !old.won) g_old_fail[b][kind]++;
	return v;
}

// The way out after a victory. Orders may not be taken; returns true if it went on to the next boss.
bool RunExit(int b, int kind, long long n, bool queued, bool dead_already) {
	const bool    last = b == 16;
	Exit          x;
	int64_t       t = 1000000 + R(0, 1000000), t0 = t;
	x.Start(t, last);
	const int64_t dies     = dead_already ? t0 : P(10) ? t0 + R(0, 16000) : kNever;
	const bool    death_ok = P(90); // the death's own way back works (6..9 s after)
	const int64_t death_go = dies == kNever ? kNever : dies + R(4000, 9000);
	const bool    souls_mad = P(20);
	const int64_t bonus    = t0 + R(0, 12000);
	const bool    has_cine = kSpec[b].cine ? P(60) : P(5);
	const int64_t c0 = t0 + R(0, 16000), c1 = P(10) ? kNever : c0 + R(1000, 50000);
	const int64_t ending = last && P(10) ? t0 + R(0, 12000) : kNever;
	int           deaf   = P(80) ? 0 : R(1, 12); // orders not taken before one is
	int64_t       ordered_at = -1;
	bool          ended = false, next = false, safe = false;
	int           nexts = 0, orders = 0;
	while (true) {
		t += R(230, 420);
		if (t - t0 > 200000) CHECK(false, "la salida no sale nunca");
		ExitIn in;
		in.ms          = t;
		in.souls       = souls_mad ? static_cast<int>(t) : t >= bonus ? 5000 : 100;
		in.cine        = has_cine && t >= c0 && t < c1;
		in.player_dead = t >= dies;
		in.queued      = queued;
		in.ending      = t >= ending;
		if (in.player_dead && death_ok && t >= death_go && ordered_at < 0) { // Tick's death branch: End("Has caido")
			x.Stop();
			return false;
		}
		const Order o = x.Step(in);
		if (o == Order::None) {
			if (last && in.ending && ordered_at < 0) CHECK(false, "final del juego a la vista y no se vuelve en el acto");
			continue;
		}
		const int64_t dt = t - t0;
		if (ordered_at < 0) {
			if (!in.ending && !(last && in.cine)) CHECK(dt >= kSeeMs, "sale antes de ver el letrero");
			if (!in.cine && !in.player_dead && dies == kNever && !has_cine) CHECK(dt <= kTopMs + 500, "tarda mas del tope");
			if (last) CHECK(dt <= kSeeMs + 500 || in.player_dead || dies != kNever, "Allant se queda esperando");
			if (in.player_dead && !in.ending) CHECK(t - dies >= kDeadMs - 1000, "corta la muerte del jugador");
			g_max_exit = std::max<long long>(g_max_exit, dt);
		} else {
			CHECK(t - ordered_at >= kRetryMs, "orden repetida antes de tiempo");
		}
		ordered_at = t;
		if (o == Order::Next) {
			nexts++;
			CHECK(nexts <= kNextMax, "insiste sin limite en el siguiente jefe");
			CHECK(queued, "al siguiente sin haberlo");
			CHECK(!in.player_dead, "viaja con el jugador muerto");
			CHECK(!last, "un jefe detras de Allant");
			CHECK(!in.ending, "siguiente jefe con el final a la vista");
		} else {
			CHECK(!queued || in.player_dead || in.ending || last || nexts == kNextMax, "se deja jefes sin luchar");
			CHECK((o == Order::EndLost) == in.player_dead || o == Order::Safe, "vuelta de muerto / de vivo cambiada");
		}
		CHECK(++orders <= kNextMax + kEndMax + 1, "ordenes sin fin y sin la via segura");
		if (deaf > 0 && o != Order::Safe) {
			deaf--;
			continue; // not taken
		}
		next = o == Order::Next, safe = o == Order::Safe, ended = true;
		ExitIn done = in;
		done.ms += 250, done.left = true;
		CHECK(x.Step(done) == Order::None && !x.On(), "sigue mandando despues de salir");
		done.ms += 100000, done.left = false;
		CHECK(x.Step(done) == Order::None, "orden despues de salir");
		break;
	}
	(void)ended, (void)safe;
	return next;
}

// The event flags: the game's map change over the header's offsets.
struct Flags {
	std::vector<uint8_t> v = std::vector<uint8_t>(0x3d10);
	int                  cur = 1;
	void Change(int w) { // FUN_002a7230
		std::memcpy(&v[0x8d0 + 400u * (cur - 1u)], &v[0], 400);
		std::memcpy(&v[0x2b1c + 0x200u * (cur - 1u)], &v[0x400], 0x200);
		std::memcpy(&v[0], &v[0x8d0 + 400u * (w - 1u)], 400);
		std::memcpy(&v[0x400], &v[0x2b1c + 0x200u * (w - 1u)], 0x200);
		cur = w;
	}
	bool Get(uint32_t f) const { return f < 0x4680 && ((v[f >> 3u] >> (f & 7u)) & 1); } // FUN_002a7550
};
void TestFlags(long long rounds) {
	const int b = -1, kind = -1;
	for (long long n = 0; n < rounds; n++) {
		Flags g;
		for (auto& x: g.v) x = static_cast<uint8_t>(g_rng());
		g.cur = R(1, 8);
		const int      w  = R(1, 8);
		const uint32_t fs[] = {390, 391, 71, 80, 81, 9997, 9998, static_cast<uint32_t>(R(0, 3199)), static_cast<uint32_t>(R(8192, 12287))};
		const uint32_t f  = fs[R(0, 8)];
		const bool     on = P(50);
		const auto     put = [&](uint32_t at) { g.v[at] = static_cast<uint8_t>(on ? g.v[at] | (1u << (f & 7u)) : g.v[at] & ~(1u << (f & 7u))); };
		Flags before = g;
		if (g.cur == w) put(LoadedAt(f)); // (PrepWorld)
		CHECK(CopyAt(w, f) != 0, "bandera de ventana sin copia");
		put(CopyAt(w, f));
		if (g.cur != w) { // nothing of the loaded world changed
			CHECK(std::memcmp(&g.v[0], &before.v[0], 0x8d0) == 0, "toca el mundo cargado");
		}
		g.Change(w);
		CHECK(g.Get(f) == on, "la bandera escrita antes del viaje no llega al mundo");
		before.Change(w);
		int diff = 0;
		for (size_t i = 0; i < 0x8d0; i++) diff += __builtin_popcount(static_cast<uint8_t>(before.v[i] ^ g.v[i]));
		CHECK(diff <= 1, "toca otras banderas");
		for (const auto& s: kSpec) CHECK(CopyAt(w, s.flag) == 0 && before.Get(s.flag) == g.Get(s.flag), "la bandera de un jefe no es global");
	}
}
} // namespace

int main(int argc, char** argv) {
	const long long cases = argc > 1 ? std::atoll(argv[1]) : 2000000;
	g_rng.seed(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 22);
	long long wins = 0, exits = 0, body = 0, confirmed = 0;
	for (long long n = 0; n < cases; n++) {
		const int b    = static_cast<int>(n % 17);
		int       kind = R(0, Kinds - 1);
		if (kind == IdolAlive && !kSpec[b].prisoner) kind = Kill;
		if (kind == OneOfTwo && kSpec[b].ents != 2) kind = NoKill;
		int64_t       ms   = 0;
		bool          dead = false;
		const Verdict v    = RunFight(b, kind, n, &ms, &dead);
		const bool    won  = v == Verdict::Flag || v == Verdict::FlagConfirmed || v == Verdict::Body;
		switch (kind) {
			case Kill:
			case KillAndDie:
			case IdolAlive:
				CHECK(won, "jefe muerto y el Boss Rush no sigue");
				CHECK(ms <= (kind == IdolAlive ? kBodyMs + 2500 : 4000), "la victoria tarda demasiado");
				CHECK(ms >= -500, "victoria antes de la muerte");
				g_max_accept = std::max<long long>(g_max_accept, ms);
				break;
			case SaveLoaded: CHECK(v == Verdict::Broken, "partida cargada a mitad: ni victoria ni quedarse"); break;
			default: CHECK(v == Verdict::None, "victoria falsa"); break;
		}
		body += v == Verdict::Body, confirmed += v == Verdict::FlagConfirmed;
		if (won) {
			wins++;
			RunExit(b, kind, n, P(50), dead);
			exits++;
		}
	}
	// The whole rush: the queue in order, King Allant last, every boss reached unless a death or an order never taken ends it.
	long long whole = 0;
	for (long long n = 0; n < cases / 200; n++) {
		std::vector<int> q;
		for (int i = 0; i < 16; i++)
			if (P(60)) q.push_back(i);
		if (!q.empty()) q.push_back(16);
		int prev = -1;
		for (size_t i = 0; i < q.size(); i++) {
			const int b = q[i], kind = Kill;
			CHECK(b > prev, "orden");
			prev = b;
			int64_t ms   = 0;
			bool    dead = false;
			CHECK(RunFight(b, kind, n, &ms, &dead) != Verdict::None, "jefe muerto y el Boss Rush no sigue");
			if (!RunExit(b, kind, n, i + 1 < q.size(), dead)) break;
			if (i + 2 == q.size()) CHECK(q.back() == 16, "Allant no es el ultimo");
			if (i + 1 == q.size() - 1) whole++;
		}
	}
	TestFlags(cases / 10);
	std::printf("combates %lld, victorias %lld (cuerpo sin bandera %lld, bandera confirmada %lld), salidas %lld, rondas enteras hasta Allant %lld: 0 errores\n", cases, wins, body,
	            confirmed, exits, whole);
	std::printf("de la muerte a la victoria: max %lld ms; de la victoria a la primera orden: max %lld ms\n", g_max_accept, g_max_exit);
	std::printf("la REGLA ANTIGUA en los mismos combates ganados (sin contar / total): matar | morir a la vez | preso vivo\n");
	for (int i = 0; i < 17; i++)
		std::printf("  %-22s %lld/%lld | %lld/%lld | %lld/%lld\n", kSpec[i].name, g_old_fail[i][Kill], g_cases[i][Kill], g_old_fail[i][KillAndDie], g_cases[i][KillAndDie],
		            g_old_fail[i][IdolAlive], g_cases[i][IdolAlive]);
	return 0;
}
