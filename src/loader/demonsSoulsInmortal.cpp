// (inmortal1) Read-only diagnostic of enemies that take no damage. eboot 01.007.000 (vaddr = Ghidra address, objdump
// of the text segment):
//   0x32cf20 (apply hit, vtable 0x25814d0 + 0x390): 0x32cf77 call 0x32d090 (damage calc), then
//   0x32cf8a e8 a1 06 00 00  call 0x32d630 (rdi chr, rsi, rdx hit, ecx 0, r8d no-subtract flag).
//   0x32d630 skips the HP subtraction (chr+0x710) when: chr+0x7d8 & 0x40; convar 0x27cbd50 == 1 and virtual +0x120 true;
//   allNoDamage 0x27cc200 != 0; r8b != 0; damage hit+0x16c <= 0 (nothing to take); chr+0x580 & 0x40 (dword 0x57e bit 22);
//   virtual +0x400 (0x336500: 0x57e bits 23 / 16 / 17 (unless (*(chr+0x38))->+0x40 ->+0x170 == 1), 0x582 & 0x10,
//   else (*(chr+0x38))->+0x40 ->+0xb7).
// The call at 0x32cf8a goes to a cave that reads those fields (registers, flags and FP state kept) and jumps to 0x32d630
// with the call's own return address. Nothing is written to the game. Logged once per (chr, flags), at most 20 lines.
// Player: *(*(0x27cf378) + 0x258) (demonsSoulsInventory.cpp).
#include "loader/demonsSoulsInmortal.h"

#include "common/abi.h"
#include "common/virtualMemory.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "kernel/memory.h"
#include "loader/runtimeLinker.h"
#include "local/rando-msb.h" // (inmortal3) RandoMsb::InmortalOrigin: si el enemigo salio del randomizer

#include <xbyak/xbyak.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <algorithm>

namespace Loader::DemonsSoulsInmortal {
namespace {

constexpr uint64_t CavePage = 0x4000, CaveOffset = 0x8000000 + 28 * 0x4000; // (inventory +24, gpu pages +32)
constexpr uint64_t Site = 0x32cf8a, Target = 0x32d630, Params = 0x27cf378, NoDamage = 0x27cc200, Convar120 = 0x27cbd50;

uint64_t         g_base = 0;
std::atomic<int> g_lines {0};
std::atomic<int> g_zero_cases {0}; // (golpe-origen) casos de golpe con daño 0 dichos (tope 16, aparte de g_lines)
std::mutex       g_mutex;
struct Seen {
	uint64_t chr;
	uint32_t key;
};
Seen g_seen[64] {};
int  g_seen_count = 0;

template <typename T>
T Rd(uint64_t a) {
	T v {};
	std::memcpy(&v, reinterpret_cast<const void*>(a), sizeof(T));
	return v;
}

// (nivel1) The enemies the local player has hit while alive: their HP is checked by PollKills.
struct Hit {
	uint64_t chr;
	int32_t  max_hp, id;
	uint64_t when_ms;
};
std::mutex       g_hits_mutex;
Hit              g_hits[64] {};
int              g_hits_count = 0;
std::atomic<uint64_t> g_last_hit_ms {0}; // (regalo2) the local player's last hit on a living enemy (steady ms)

uint64_t NowMs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

void RememberHit(uint64_t chr, uint64_t attacker) {
	if (chr == 0 || attacker == 0) return;
	uint64_t player = 0;
	if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) player = Rd<uint64_t>(p + 0x258);
	if (player == 0 || attacker != player || chr == player) return;
	if (Rd<int32_t>(chr + 0x710) < 1) return; // already dead
	g_last_hit_ms.store(NowMs(), std::memory_order_relaxed); // (regalo2) the boss flags count only in a fight
	std::scoped_lock lock(g_hits_mutex);
	for (int i = 0; i < g_hits_count; i++)
		if (g_hits[i].chr == chr) {
			g_hits[i].when_ms = NowMs();
			return;
		}
	if (g_hits_count == 64) { // the oldest goes
		std::memmove(&g_hits[0], &g_hits[1], sizeof(Hit) * 63);
		g_hits_count = 63;
	}
	g_hits[g_hits_count++] = {chr, Rd<int32_t>(chr + 0x718), Rd<int32_t>(chr + 0xac), NowMs()};
}

// (inmortal3) DETECTOR de "enemigos que no mueren", encendido siempre, solo lectura, solo escribe en el log.
// Ghidra (eboot 01.007.000):
//   FUN_0032d630 (restar vida, la llama el golpe 0x32cf8a): vida chr+0x710; si queda < 1 y chr+0x57e bit 20 (NoDead) o
//     el global "All - No Dead" 0x27cc110 == 1, la vida vuelve a 1 (FUN_00325890(chr, 1)): el enemigo no puede morir.
//   FUN_00325890 (poner vida): con 0x57e bit 20 la deja en 1; al pasar de > 0 a < 1 marca chr+0x111 |= 8.
//   FUN_00328570 (matar): vida 0, 0x57e |= 0x2000000 (muerte pedida), y o muere ya (FUN_00330240) o pide la animacion de
//     muerte ([[chr+0x38]+0x40]+0x1c8 = 2 / 9); FUN_00325ff0 (actualizar ChrIns) termina la muerte pedida.
//   FUN_00330300 (muerto): vida 0 y la marca de muerto [[chr+0x38]+0x40]+0x170 = 1. FUN_003306c0 "StartingOffDead"
//     (aparece ya muerto, chr+0x5d0 = 1). FUN_00336600 / FUN_003308e0 (revivir): marca 0x170 = 0 (vida a la maxima).
//   FUN_003286c0 BP_CheckForExclude: el propio juego llama "ZeroHp not dead" a vida < 1 con la marca 0x170 == 0.
//   NetworkManipulator::Update (FUN_003a7140): en partida online la vida de un personaje de red llega por la red
//     (FUN_00325890 + FUN_00328570 al llegar a 0); FUN_00330300 mira IsClient (FUN_006469d0 en *(0x282aa30)).
// Casos (una linea por enemigo y caso, como mucho 120 lineas):
//   "vida 0 sin morir" : vida < 1 y marca 0x170 == 0 durante 3 s seguidos.
//   "inmune"           : 3 golpes con daño >= 1 sin que la vida baje (incluye la vida fijada en 1 por NoDead).
//   "revive"           : estaba muerto (marca 0x170 o vida < 1) y a los <= 20 s vuelve a tener vida (mismo ChrIns), o
//                        un ChrIns nuevo con el mismo c/id recibe golpes a los <= 20 s de morir el anterior.
// Los enemigos se apuntan al recibir golpes (gancho 0x32cf8a, de cualquier atacante salvo el jugador como victima);
// un hilo propio los mira cada 250 ms con lecturas protegidas. Sin enemigos apuntados no hace nada.
namespace Det {
constexpr uint64_t kWorldMap = 0x27bf378, kNet = 0x282aa30, kAllNoDead = 0x27cc110, kPlayerVt = 0x2583030;
struct Track {
	uint64_t chr;
	int32_t  model, id, max_hp;
	int32_t  hp_ref;        // vida tras la ultima bajada (o al primer golpe)
	int32_t  hits, hits_since_drop;
	uint64_t first_ms, last_hit_ms, zero_since_ms, dead_ms;
	bool     dead_seen;
	int      last_attacker; // 0 jugador, 1 otro jugador, 2 otro personaje
	uint32_t reported;      // bits: 1 vida0, 2 inmune, 4 revive
	float    reborn_s;      // > 0: ChrIns nuevo con el mismo c/id a tantos s de morir el anterior (lo dice el hilo)
};
struct Death {
	int32_t  model, id;
	uint64_t ms;
};
std::mutex       g_m;
Track            g_t[96] {};
int              g_n = 0;
Death            g_deaths[32] {};
int              g_deaths_n = 0;
std::atomic<int> g_lines {0};
std::mutex       g_rep_m;
uint64_t         g_rep[256] {}; // (model, id, caso) ya dichos
int              g_rep_n = 0;
std::atomic<bool> g_thread {false};

template <typename T>
bool Gr(uint64_t a, T* v) {
	return a >= 0x10000 && Libs::LibKernel::Memory::NativeGuardedRead(v, reinterpret_cast<const void*>(a), sizeof(T));
}
uint64_t Gp(uint64_t a) {
	uint64_t v = 0;
	return Gr(a, &v) ? v : 0;
}

bool Once(int32_t model, int32_t id, int caso) {
	const uint64_t k = (static_cast<uint64_t>(static_cast<uint32_t>(model)) << 32) ^ (static_cast<uint64_t>(static_cast<uint32_t>(id)) << 3) ^
	                   static_cast<uint64_t>(caso);
	std::scoped_lock lock(g_rep_m);
	for (int i = 0; i < g_rep_n; i++)
		if (g_rep[i] == k) return false;
	if (g_rep_n < 256) g_rep[g_rep_n++] = k;
	return g_lines.fetch_add(1) < 120;
}

// Linea completa de un caso (hilo del detector, fuera del candado de la tabla).
void Report(const char* caso, const Track& t, const char* extra) {
	const uint64_t chr = t.chr;
	int32_t        hp = -1, max_hp = -1, model = -1, id = -1, s0c = -1, s104 = -1, anim = -1;
	uint32_t       f57e = 0;
	uint8_t        f111 = 0, f581 = 0, f582 = 0, start_dead = 0, marker = 0xff, all_nodead = 0, all_nodmg = 0;
	float          pos[4] {};
	Gr(chr + 0x710, &hp);
	Gr(chr + 0x718, &max_hp);
	Gr(chr + 0xa0, &model);
	Gr(chr + 0xac, &id);
	Gr(chr + 0xc, &s0c);
	Gr(chr + 0x104, &s104);
	Gr(chr + 0x57e, &f57e);
	Gr(chr + 0x111, &f111);
	Gr(chr + 0x581, &f581);
	Gr(chr + 0x582, &f582);
	Gr(chr + 0x5d0, &start_dead);
	const uint64_t ctrl = Gp(chr + 0x38);
	if (const uint64_t st = Gp(ctrl + 0x40); st != 0) {
		Gr(st + 0x170, &marker);
		Gr(st + 0x1c8, &anim);
	}
	if (const uint64_t body = Gp(ctrl + 0x20); body != 0) Gr(body + 0x20, &pos);
	Gr(g_base + kAllNoDead, &all_nodead);
	Gr(g_base + NoDamage, &all_nodmg);
	// mapa pedido: *(*(0x27bf378)+0xc), id 0xAABBCCDD = mAA_BB_CC_DD (0x63646464 ninguno)
	uint32_t map_id = 0;
	Gr(Gp(g_base + kWorldMap) + 0xc, &map_id);
	char map[24] = "m??";
	if (map_id != 0 && map_id != 0x63646464u)
		std::snprintf(map, sizeof(map), "m%02u_%02u_%02u_%02u", map_id >> 24u, (map_id >> 16u) & 0xffu, (map_id >> 8u) & 0xffu, map_id & 0xffu);
	// online: estado de la sesion *(*(0x282aa30)+0x74): 3 anfitrion, 6 invitado (ds-invocar.inc)
	int32_t net = -1;
	Gr(Gp(g_base + kNet) + 0x74, &net);
	int players = 0;
	if (const uint64_t wcm = Gp(g_base + Params); wcm != 0) {
		int32_t n = 0;
		const uint64_t arr = Gp(wcm + 0x18);
		if (Gr(wcm + 0x20, &n) && arr != 0 && n > 0 && n < 64)
			for (int i = 0; i < n; i++)
				if (const uint64_t c = Gp(arr + static_cast<uint64_t>(i) * 8); c != 0 && Gp(c) == g_base + kPlayerVt) players++;
	}
	char rando[192] = "no";
	if (map_id != 0 && map_id != 0x63646464u) {
		char world[4];
		std::snprintf(world, sizeof(world), "m%02u", map_id >> 24u);
		RandoMsb::InmortalOrigin(model, world, pos[0], pos[1], pos[2], rando, sizeof(rando));
	}
	static const char* const who[3] {"jugador", "otro jugador", "otro personaje"};
	std::printf("[inmortal] %s: %s c%04d id %d chr 0x%llx vida %d/%d (al primer golpe %d) pos (%.1f, %.1f, %.1f) golpes %d (ultimo de: %s) "
	            "%s| rando: %s | online: %s (jugadores en el mundo %d) | estado: muerto(0x170)=%d anim-muerte(0x1c8)=%d 0x111=0x%02x "
	            "0x57e=0x%08x (nodead b20=%d, muerte-pedida b25=%d, sin-daño b16=%d b17=%d b22=%d b23=%d) 0x581=0x%02x (forcedead=%d) "
	            "0x582=0x%02x inicio-muerto=%d +0xc=%d +0x104=%d allNoDead=%d allNoDamage=%d\n",
	            caso, map, model, id, static_cast<unsigned long long>(chr), hp, max_hp, t.hp_ref, static_cast<double>(pos[0]),
	            static_cast<double>(pos[1]), static_cast<double>(pos[2]), t.hits, who[t.last_attacker < 0 || t.last_attacker > 2 ? 2 : t.last_attacker],
	            extra != nullptr ? extra : "", rando, net == 3 ? "anfitrion" : net == 6 ? "invitado" : "no", players, marker == 0xff ? -1 : marker,
	            anim, f111, f57e, (f57e >> 20) & 1, (f57e >> 25) & 1, (f57e >> 16) & 1, (f57e >> 17) & 1, (f57e >> 22) & 1, (f57e >> 23) & 1, f581,
	            (f581 >> 1) & 1, f582, start_dead, s0c, s104, all_nodead, all_nodmg);
	std::fflush(stdout);
}

void Poll() {
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
		struct Out {
			int   caso;
			Track t;
			char  extra[96];
		};
		Out out[8];
		int n_out = 0;
		{
			std::scoped_lock lock(g_m);
			if (g_n == 0) continue;
			const uint64_t now  = NowMs();
			// El mundo se reinicia al morir el jugador o al cambiar de mapa (los enemigos vuelven): eso no es un fallo.
			static uint64_t reset_ms = 0;
			static uint32_t last_map = 0;
			{
				int32_t  php = 1;
				uint32_t map_id = 0;
				if (const uint64_t wcm = Gp(g_base + Params); wcm != 0)
					if (const uint64_t pl = Gp(wcm + 0x258); pl != 0 && Gr(pl + 0x710, &php) && php < 1) reset_ms = now;
				if (Gr(Gp(g_base + kWorldMap) + 0xc, &map_id) && map_id != last_map) last_map = map_id, reset_ms = now;
			}
			const bool world_reset = reset_ms != 0 && now - reset_ms < 30000;
			int        keep        = 0;
			for (int i = 0; i < g_n; i++) {
				Track&  t  = g_t[i];
				int32_t hp = 0, model = 0, id = 0;
				uint8_t marker = 0;
				const uint64_t st = Gp(Gp(t.chr + 0x38) + 0x40);
				if (!Gr(t.chr + 0x710, &hp) || !Gr(t.chr + 0xa0, &model) || !Gr(t.chr + 0xac, &id) || model != t.model || id != t.id || st == 0 ||
				    !Gr(st + 0x170, &marker))
					continue; // ya no existe (o es otro): fuera
				const bool dead = marker != 0;
				if (t.reborn_s > 0.0f) {
					if (!world_reset && (t.reported & 4) == 0 && n_out < 8) {
						t.reported |= 4;
						out[n_out] = {2, t, {}};
						std::snprintf(out[n_out].extra, sizeof(out[n_out].extra), "ChrIns nuevo (mismo c/id) a los %.1f s de morir el anterior ",
						              static_cast<double>(t.reborn_s));
						n_out++;
					}
					t.reborn_s = 0.0f;
				}
				// vida 0 sin morir
				if (hp < 1 && !dead) {
					if (t.zero_since_ms == 0) t.zero_since_ms = now;
					else if (now - t.zero_since_ms >= 3000 && (t.reported & 1) == 0 && n_out < 8) {
						t.reported |= 1;
						out[n_out] = {0, t, {}};
						std::snprintf(out[n_out].extra, sizeof(out[n_out].extra), "%.1f s con vida 0 ", static_cast<double>(now - t.zero_since_ms) / 1000.0);
						n_out++;
					}
				} else {
					t.zero_since_ms = 0;
				}
				// muerto / revive
				if (dead || hp < 1) {
					if (!t.dead_seen) {
						t.dead_seen = true;
						t.dead_ms   = now;
						if (g_deaths_n == 32) {
							std::memmove(&g_deaths[0], &g_deaths[1], sizeof(Death) * 31);
							g_deaths_n = 31;
						}
						g_deaths[g_deaths_n++] = {t.model, t.id, now};
					}
				} else if (t.dead_seen) {
					if (!world_reset && now - t.dead_ms <= 20000 && (t.reported & 4) == 0 && n_out < 8) {
						t.reported |= 4;
						out[n_out] = {2, t, {}};
						std::snprintf(out[n_out].extra, sizeof(out[n_out].extra), "revive el mismo ChrIns a los %.1f s de morir ",
						              static_cast<double>(now - t.dead_ms) / 1000.0);
						n_out++;
					}
					t.dead_seen = false;
					t.hp_ref = hp, t.hits_since_drop = 0;
				}
				// inmune: la vida no baja con golpes de daño >= 1
				if (hp < t.hp_ref) t.hp_ref = hp, t.hits_since_drop = 0;
				if (hp > 0 && !dead && t.hits_since_drop >= 3 && now - t.last_hit_ms >= 500 && (t.reported & 2) == 0 && n_out < 8) {
					t.reported |= 2;
					out[n_out] = {1, t, {}};
					std::snprintf(out[n_out].extra, sizeof(out[n_out].extra), "%d golpes con daño sin bajar la vida ", t.hits_since_drop);
					n_out++;
				}
				// se olvida: sin golpes 60 s (y no pendiente de nada), o muerto hace mas de 20 s
				if (t.dead_seen ? now - t.dead_ms > 20000 : (now - t.last_hit_ms > 60000 && t.zero_since_ms == 0)) continue;
				g_t[keep++] = t;
			}
			g_n = keep;
		}
		static const char* const casos[3] {"VIDA 0 SIN MORIR", "INMUNE", "REVIVE"};
		for (int i = 0; i < n_out; i++)
			if (Once(out[i].t.model, out[i].t.id, out[i].caso)) Report(casos[out[i].caso], out[i].t, out[i].extra);
	}
}

// Golpe (gancho 0x32cf8a, antes de restar): apunta a la victima (no el jugador local).
void TrackHit(uint64_t chr, uint64_t attacker, uint64_t player, int32_t damage) {
	if (chr == 0 || chr == player || attacker == 0) return;
	if (Rd<uint64_t>(chr) == g_base + kPlayerVt) return; // otro jugador (fantasma): no es un enemigo
	const int32_t  model = Rd<int32_t>(chr + 0xa0), id = Rd<int32_t>(chr + 0xac), hp = Rd<int32_t>(chr + 0x710);
	const uint64_t now   = NowMs();
	const int      who   = attacker == player ? 0 : (Rd<uint64_t>(attacker) == g_base + kPlayerVt ? 1 : 2);
	{
		std::scoped_lock lock(g_m);
		for (int i = 0; i < g_n; i++)
			if (g_t[i].chr == chr) {
				Track& t = g_t[i];
				if (t.model != model || t.id != id) { // otro personaje en la misma memoria: de nuevo
					t = {chr, model, id, Rd<int32_t>(chr + 0x718), hp, 0, 0, now, now, 0, 0, false, who, 0, 0.0f};
				}
				t.hits++;
				if (damage >= 1 && hp > 0) t.hits_since_drop++;
				t.last_hit_ms   = now;
				t.last_attacker = who;
				return;
			}
		if (hp < 1) return; // golpe a un cuerpo: nada que vigilar
		if (g_n == 96) { // el mas viejo sin golpes se va
			int old = 0;
			for (int i = 1; i < g_n; i++)
				if (g_t[i].last_hit_ms < g_t[old].last_hit_ms) old = i;
			g_t[old] = g_t[--g_n];
		}
		Track& t = g_t[g_n++];
		t        = {chr, model, id, Rd<int32_t>(chr + 0x718), hp, 1, damage >= 1 ? 1 : 0, now, now, 0, 0, false, who, 0, 0.0f};
		for (int i = 0; i < g_deaths_n; i++)
			if (g_deaths[i].model == model && g_deaths[i].id == id && now - g_deaths[i].ms <= 20000) { // reaparece como ChrIns nuevo
				t.reborn_s  = std::max(0.001f, static_cast<float>(now - g_deaths[i].ms) / 1000.0f);
				g_deaths[i] = g_deaths[--g_deaths_n];
				break;
			}
	}
	if (!g_thread.exchange(true)) std::thread(Poll).detach(); // el hilo del detector, al primer golpe
}
} // namespace Det

// (brjuez) The local player's hits per ChrIns (PlayerHitsOn).
struct PStat {
	uint64_t chr;
	HitStat  s;
	uint64_t ms;
};
std::mutex g_pstat_m;
PStat      g_pstat[16] {};
void CountPlayerHit(uint64_t chr, uint64_t hit, uint64_t r8, uint64_t attacker) {
	if (chr == 0 || hit == 0 || attacker == 0) return;
	uint64_t player = 0;
	if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) player = Rd<uint64_t>(p + 0x258);
	if (player == 0 || attacker != player || chr == player) return;
	const int32_t damage = Rd<int32_t>(hit + 0x16c), part = Rd<int32_t>(hit + 0xf0);
	const bool    applied = damage >= 1 && (r8 & 0xff) == 0;
	std::scoped_lock lock(g_pstat_m);
	int slot = -1, old = 0;
	for (int i = 0; i < 16; i++) {
		if (g_pstat[i].chr == chr) { slot = i; break; }
		if (g_pstat[i].ms < g_pstat[old].ms) old = i;
	}
	if (slot < 0) {
		slot          = old;
		g_pstat[slot] = {chr, {0, 0, 0, 0, -1, -1}, 0};
	}
	PStat& e = g_pstat[slot];
	e.ms     = NowMs();
	e.s.hits++;
	e.s.last_part = part;
	if (applied) {
		e.s.with_damage++;
		e.s.damage_sum += damage;
	} else {
		e.s.zero++;
		e.s.last_zero_part = part;
	}
}

// (pvp-bots12) The random bot's strength as damage taken (SetBotScale): the game's own HP is never rewritten.
std::atomic<uint64_t> g_bot_chr {0};
std::atomic<float>    g_bot_mul {1.0f};
std::atomic<int>      g_bot_lines {0};
// (golpe0, 05/12) The bot's c/id when SetBotScale was called: a normal enemy later created at the same ChrIns address
// (the bot unloaded, run not ended yet) is NOT the bot and its damage is never scaled.
std::atomic<int32_t>  g_bot_model {0}, g_bot_id {0};
bool IsBot(uint64_t chr) {
	return chr != 0 && chr == g_bot_chr.load(std::memory_order_relaxed) && Rd<int32_t>(chr + 0xa0) == g_bot_model.load(std::memory_order_relaxed) &&
	       Rd<int32_t>(chr + 0xac) == g_bot_id.load(std::memory_order_relaxed);
}

void BotHit(uint64_t chr, uint64_t hit, uint64_t r8) {
	const int32_t damage = Rd<int32_t>(hit + 0x16c);
	const bool    nosub  = (r8 & 0xff) != 0;
	const float   mul    = g_bot_mul.load(std::memory_order_relaxed);
	int32_t       out    = damage;
	if (!nosub && damage >= 1 && mul < 0.999f && mul > 0.0f) { // (golpe0) mul <= 0 / NaN never scales
		out = std::max(1, static_cast<int32_t>(static_cast<float>(damage) * mul + 0.5f));
		*reinterpret_cast<volatile int32_t*>(hit + 0x16c) = out; // read next by 0x32d630 (the HP subtraction)
	}
	if (g_bot_lines.fetch_add(1) >= 80) return;
	const int32_t hp = Rd<int32_t>(chr + 0x710), mx = Rd<int32_t>(chr + 0x718);
	const uint32_t f57e = Rd<uint32_t>(chr + 0x57e);
	std::printf("[pvp-bot] golpe al bot: dano %d -> %d (x%.3f), vida %d -> %d / %d, tipo chr %d, sin-restar r8=%d, inmune 7d8&40=%d 57e=0x%08x "
	            "(b16 %u b17 %u b22 %u b23 %u) 582&10=%d allNoDamage=%d\n",
	            damage, out, mul, hp, nosub ? hp : std::max(0, hp - out), mx, Rd<int32_t>(chr + 0xa4), nosub ? 1 : 0, (Rd<uint8_t>(chr + 0x7d8) & 0x40) ? 1 : 0, f57e,
	            (f57e >> 16) & 1u, (f57e >> 17) & 1u, (f57e >> 22) & 1u, (f57e >> 23) & 1u, (Rd<uint16_t>(chr + 0x582) & 0x10) ? 1 : 0,
	            Rd<uint8_t>(g_base + NoDamage));
	std::fflush(stdout);
}

// (golpe-origen, 08/12) De donde sale el ataque del golpe (hit+0/4/8). Ghidra 01.007.000:
//   DmgIns_HitChr 0x3c8a10 arma el golpe en su pila con valores por defecto (ataque 0, escala 100/100, +0x160 = -1,
//   +0x64 = 1.0) y copia encima la descripcion del ataque guardada en la DmgIns: hit+0x00.. = DmgIns+0x550.. (copiada en
//   0x3c5713 por 0x3c56c0 al crear la DmgIns). Esa descripcion la llena FUN_006e2d10 (via FUN_006e3270 / FUN_006e2b50):
//   +0x28 tipo, +0x30 AtkParam id, +0x34 clase (0 = AtkParam_Pc, tabla 5; 1 = AtkParam_Npc, tabla 6; FUN_006e2880:
//   clase >= 2 o id < 0 = sin fila), +0x40/+0x44 armas (info+0x40/+0x48), y el ataque con FUN_002fa910 -> vtable+0x160
//   del atacante (jugador 0x37baf0 -> FUN_002faba0). Caminos con ataque 0:
//   1) atacante con tipo chr+0xa4 en {3,4,10,11}: 0x37baf0 sale sin escribir (se queda el 0 de la descripcion);
//   2) sin fila de AtkParam: correccion fisica (fila+0x30) = 0 -> ataque 0;
//   3) sin fila de EquipParamWeapon (tabla 0) del arma: base (fila+0x2c) = 0 -> ataque 0;
//   4) la fila de AtkParam pone 0 a proposito (correcciones 0: p. ej. golpes de empuje/parada sin daño);
//   5) fila+0x35 == 4 -> tipo 0x42 y ataque 1.0 (no es este caso).
// Solo lectura con lecturas protegidas.
uint64_t ParamRow(int table, int32_t id) {
	if (id < 0 || table < 0 || table >= 0x1e) return 0;
	const uint64_t repo = Det::Gp(g_base + 0x2832f50);
	int32_t        n    = 0;
	if (repo == 0 || !Det::Gr(repo + 0x10 + static_cast<uint64_t>(table) * 0x48, &n) || n < 1) return 0;
	const uint64_t res = Det::Gp(repo + static_cast<uint64_t>(table) * 0x48 + 0x18);
	const uint64_t tab = res != 0 ? Det::Gp(res + 0x38) : 0;
	uint16_t       rows = 0;
	if (tab == 0 || !Det::Gr(tab + 10, &rows)) return 0;
	for (uint32_t r = 0; r < rows; r++) {
		int32_t  rid = 0;
		uint32_t off = 0;
		if (!Det::Gr(tab + 0x30 + r * 0xc, &rid) || !Det::Gr(tab + 0x34 + r * 0xc, &off)) return 0;
		if (rid == id) return tab + off;
	}
	return 0;
}
void ZeroOrigin(uint64_t hit, uint64_t attacker, uint64_t player) {
	const int32_t atk_id = Rd<int32_t>(hit + 0x30), kind = Rd<int32_t>(hit + 0x34), w0 = Rd<int32_t>(hit + 0x40), w1 = Rd<int32_t>(hit + 0x44);
	int32_t       atype = -1, amodel = -1;
	Det::Gr(attacker + 0xa4, &atype);
	Det::Gr(attacker + 0xa0, &amodel);
	const uint64_t row = (kind >= 0 && kind < 2) ? ParamRow(5 + kind, atk_id) : 0;
	uint16_t       a8 = 0, aa = 0, ac = 0;
	float          c30 = 0, c34 = 0, c38 = 0;
	uint8_t        b35 = 0, b36 = 0;
	if (row != 0) {
		Det::Gr(row + 8, &a8), Det::Gr(row + 0xa, &aa), Det::Gr(row + 0xc, &ac);
		Det::Gr(row + 0x30, &c30), Det::Gr(row + 0x34, &c34), Det::Gr(row + 0x38, &c38);
		Det::Gr(row + 0x35, &b35), Det::Gr(row + 0x36, &b36);
	}
	auto weapon = [](int32_t id, char* out, size_t n) {
		const uint64_t r = ParamRow(0, id);
		uint16_t       ph = 0, mg = 0;
		if (r != 0) Det::Gr(r + 0x2c, &ph), Det::Gr(r + 0x2e, &mg);
		if (id < 0) std::snprintf(out, n, "%d (ninguna)", id);
		else if (r == 0) std::snprintf(out, n, "%d SIN FILA en EquipParamWeapon", id);
		else std::snprintf(out, n, "%d base %u/%u", id, ph, mg);
	};
	char wa[96], wb[96];
	weapon(w0, wa, sizeof(wa));
	weapon(w1, wb, sizeof(wb));
	const bool type_skip = atype == 3 || atype == 4 || atype == 10 || atype == 11;
	const char* why = type_skip ? "1) tipo de atacante 3/4/10/11 (0x37baf0 no calcula)"
	                  : (kind < 0 || kind >= 2 || atk_id < 0) ? "2) golpe sin AtkParam (id/clase no validos)"
	                  : row == 0 ? "2) AtkParam SIN FILA en la tabla cargada"
	                  : (w0 >= 0 && ParamRow(0, w0) == 0) ? "3) arma SIN FILA en EquipParamWeapon"
	                  : (c30 == 0.0f && c34 == 0.0f && c38 == 0.0f) ? "4) la fila de AtkParam no da daño (correcciones 0: del juego)"
	                  : "otro (ver valores)";
	std::printf("[inmortal]   origen: atacante %s c%d tipo(+a4) %d | AtkParam_%s %d %s (base %u/%u/%u corr %.2f/%.2f/%.2f +35=%u +36=%u) | "
	            "armas %s ; %s | +48=%d | causa probable: %s\n",
	            attacker == player && player != 0 ? "JUGADOR" : "otro", amodel, atype, kind == 0 ? "Pc" : kind == 1 ? "Npc" : "?", atk_id,
	            row != 0 ? "fila ok" : "SIN FILA", a8, aa, ac, static_cast<double>(c30), static_cast<double>(c34), static_cast<double>(c38), b35, b36,
	            wa, wb, Rd<int32_t>(hit + 0x48), why);
}

void KYTY_SYSV_ABI Observe(uint64_t chr, uint64_t hit, uint64_t r8, uint64_t attacker) {
	if (hit != 0 && IsBot(chr)) BotHit(chr, hit, r8); // (pvp-bots12; golpe0: same c/id, not only the address)
	RememberHit(chr, attacker); // (nivel1)
	CountPlayerHit(chr, hit, r8, attacker); // (brjuez)
	if (chr != 0 && hit != 0) { // (inmortal3) el detector
		uint64_t pl = 0;
		if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) pl = Rd<uint64_t>(p + 0x258);
		Det::TrackHit(chr, attacker, pl, (r8 & 0xff) != 0 ? 0 : Rd<int32_t>(hit + 0x16c));
	}
	if (chr == 0 || hit == 0) return;
	const int32_t damage = Rd<int32_t>(hit + 0x16c);
	const bool    nosub  = (r8 & 0xff) != 0;
	if (damage >= 1 || nosub) {
		if (g_lines.load(std::memory_order_relaxed) >= 20) return;
	} else if (g_zero_cases.load(std::memory_order_relaxed) >= 16) {
		return;
	}
	if (damage < 1 && !nosub) {
		// (inmortal2) A hit whose computed damage (FUN_0032d090: FUN_002fa190 * *(*0x27c4520), then FUN_00204950, the
		// per-entity damage rates of the event list at 0x27b27a0+0x110) is < 1 never subtracts HP: said once per chr
		// (enemies only), with the global multiplier, so "golpes sin vida" without a line above can be told apart.
		uint64_t player = 0;
		if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) player = Rd<uint64_t>(p + 0x258);
		if (chr == player) return;
		float mult = -1.0f;
		if (const uint64_t m = Rd<uint64_t>(g_base + 0x27c4520); m != 0) mult = Rd<float>(m);
		{
			std::scoped_lock lock(g_mutex);
			// (golpe-origen) una vez por (chr, AtkParam del golpe): el mismo enemigo con otro ataque sale otra vez
			const uint32_t key = 0x80000000u | (Rd<uint32_t>(hit + 0x30) & 0x7fffffffu);
			for (int i = 0; i < g_seen_count; i++)
				if (g_seen[i].chr == chr && g_seen[i].key == key) return;
			if (g_seen_count < 64) g_seen[g_seen_count++] = {chr, key};
		}
		if (g_zero_cases.fetch_add(1) >= 16) return;
		std::printf("[inmortal] golpe con daño 0: chr 0x%llx c%d id %d vida %d/%d daño %d multiplicador global %.3f\n",
		            static_cast<unsigned long long>(chr), Rd<int32_t>(chr + 0xa0), Rd<int32_t>(chr + 0xac), Rd<int32_t>(chr + 0x710),
		            Rd<int32_t>(chr + 0x718), damage, mult);
		// (golpes12, 07/12) Ghidra: FUN_0032d090 -> FUN_00204950 busca en el gestor de eventos *(0x27b27a0)+0x110 (20
		// cuerpos de evento) el primero cuyo +0x14 (entidad) == la entidad del chr (vtable+0x3d8) y cuya parte coincide
		// con la del golpe (hit+0xf0, FUN_0028f8a0); entonces el daño lo da FUN_0028fb00: 0 si el cuerpo esta apagado
		// (+0x11d/+0x11e), si su chr (FUN_001fa6b0(entidad, +0x18)) no existe o tiene vida <= 0, o por las tasas +0x110/
		// +0x118. Un cuerpo de evento que quede de otro sitio (p. ej. del Boss Rush) deja inmune a quien coincida.
		// Se apuntan aqui los cuerpos vivos, el atacante y la parte, para ver cual es.
		{
			const uint64_t mgr = Rd<uint64_t>(g_base + 0x27b27a0);
			char           s[1024];
			int            n = 0;
			for (int i = 0; mgr != 0 && i < 20 && n < 900; i++) {
				const uint64_t b = Rd<uint64_t>(mgr + 0x110 + 8u * static_cast<uint64_t>(i));
				if (b == 0) continue;
				n += std::snprintf(s + n, sizeof(s) - n, " [%d: ev %d ent %d blq 0x%x vida %.0f/%.0f tasas %.2f/%.2f apagado %d%d]", i,
				                   Rd<int32_t>(b + 0x10), Rd<int32_t>(b + 0x14), Rd<uint32_t>(b + 0x18), Rd<float>(b + 4), Rd<float>(b),
				                   Rd<float>(b + 0x110), Rd<float>(b + 0x118), Rd<uint8_t>(b + 0x11d), Rd<uint8_t>(b + 0x11e));
			}
			uint64_t pl = 0;
			if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) pl = Rd<uint64_t>(p + 0x258);
			std::printf("[inmortal]   daño 0 de %s, parte del golpe %d, sin-restar %d; cuerpos de evento:%s\n", attacker != 0 && attacker == pl ? "el JUGADOR" : "otro",
			            Rd<int32_t>(hit + 0xf0), (r8 & 0xff) != 0 ? 1 : 0, n == 0 ? " ninguno" : s);
			// (dano0, 07/12) Ghidra FUN_0032d090 (hit = param_3): caminos que dejan hit+0x16c en 0 para un chr vivo:
			//  A) hit+0x28 == 0x40 -> no calcula nada (0x32d0..: 'if (param_3[10] != 0x40)').
			//  B) FUN_002fa190(ataque hit+0/4/8, defensas vtable+0x1a0 por parte hit+0x160 y guardia hit+0xf4, mult. de
			//     parte vtable+0x1a8 (hit+0x64), escala shorts hit+0xc/0xe x floats hit+0x104/0x108, factor hit+0xa4) <= 0.
			//     Sus parciales quedan en hit+0x17c/0x180 (int).
			//  C) byte 0x27cbb70 == 1 y atacante vtable+0x120 cierto -> daño x1e-5 (=> 0).
			//  D) *(*0x27c4520) == 0 (multiplicador global, ya en la linea de arriba).
			//  E) FUN_00204950 cuerpo de evento (la lista de arriba).
			// hit+0xf0 ("parte 12") solo se usa en E; la parte que decide la defensa es hit+0x160.
			uint32_t ab = 0;
			int      c181 = -1;
			if (const uint64_t a = Rd<uint64_t>(chr + 0x38); a != 0)
				if (const uint64_t b = Rd<uint64_t>(a + 0x40); b != 0) c181 = Rd<uint8_t>(b + 0x181);
			ab = Rd<uint8_t>(g_base + 0x27cbb70);
			std::printf("[inmortal]   calculo: tipo(+28)=0x%x%s ataque %.1f/%.1f/%.1f escala %d/%d x %.3f/%.3f factor(+a4) %.3f parte-def(+160) %d "
			            "guardia(+f4) %d aguante(+170) %d rotura %d/%d flags fc/fd %d/%d chr+181 %d parciales %d/%d tasas %.3f/%.3f "
			            "0x27cbb70=%u (C) +64=%d\n",
			            Rd<uint32_t>(hit + 0x28), Rd<uint32_t>(hit + 0x28) == 0x40 ? " (CAMINO A)" : "", Rd<float>(hit), Rd<float>(hit + 4),
			            Rd<float>(hit + 8), Rd<int16_t>(hit + 0xc), Rd<int16_t>(hit + 0xe), Rd<float>(hit + 0x104), Rd<float>(hit + 0x108),
			            Rd<float>(hit + 0xa4), Rd<int32_t>(hit + 0x160), Rd<uint8_t>(hit + 0xf4), Rd<int32_t>(hit + 0x170),
			            Rd<uint8_t>(hit + 0x154), Rd<uint8_t>(hit + 0x155), Rd<uint8_t>(hit + 0xfc), Rd<uint8_t>(hit + 0xfd), c181,
			            Rd<int32_t>(hit + 0x17c), Rd<int32_t>(hit + 0x180), Rd<float>(hit + 0x164), Rd<float>(hit + 0x168), ab,
			            Rd<int32_t>(hit + 0x64));
			ZeroOrigin(hit, attacker, pl);
			std::fflush(stdout);
		}
		return;
	}
	const uint32_t f7d8 = Rd<uint8_t>(chr + 0x7d8) & 0x40, f57e = Rd<uint32_t>(chr + 0x57e), f582 = Rd<uint16_t>(chr + 0x582) & 0x10;
	const uint8_t  all  = Rd<uint8_t>(g_base + NoDamage), c120 = Rd<uint8_t>(g_base + Convar120);
	int            b7 = -1, s170 = -1;
	if (const uint64_t a = Rd<uint64_t>(chr + 0x38); a != 0)
		if (const uint64_t b = Rd<uint64_t>(a + 0x40); b != 0) {
			b7   = Rd<uint8_t>(b + 0xb7);
			s170 = Rd<uint8_t>(b + 0x170);
		}
	const bool b22 = (f57e >> 22) & 1, b23 = (f57e >> 23) & 1, b16 = (f57e >> 16) & 1, b17 = (f57e >> 17) & 1;
	const bool blocked = f7d8 || all || nosub || b22 || b23 || b16 || (b17 && s170 != 1) || f582 || b7 == 1;
	if (!blocked) return;
	uint64_t player = 0;
	if (const uint64_t p = Rd<uint64_t>(g_base + Params); p != 0) player = Rd<uint64_t>(p + 0x258);
	if (chr == player) return;
	const uint32_t key = (f7d8 ? 1u : 0) | (all ? 2u : 0) | (nosub ? 4u : 0) | (b22 ? 8u : 0) | (b23 ? 16u : 0) | (b16 ? 32u : 0) |
	                     (b17 ? 64u : 0) | (f582 ? 128u : 0) | (b7 == 1 ? 256u : 0);
	{
		std::scoped_lock lock(g_mutex);
		for (int i = 0; i < g_seen_count; i++)
			if (g_seen[i].chr == chr && g_seen[i].key == key) return;
		if (g_seen_count < 64) g_seen[g_seen_count++] = {chr, key};
	}
	if (g_lines.fetch_add(1) >= 20) return;
	std::printf("[inmortal] golpe sin daño: chr 0x%llx vida %d/%d daño %d; flags: 0x7d8&0x40=%d, 0x57e=0x%08x (b22=%d b23=%d b16=%d "
	            "b17=%d s170=%d), 0x582&0x10=%d, b7=%d, allNoDamage=%d, nosub(r8)=%d, cvar0x27cbd50=%d\n",
	            static_cast<unsigned long long>(chr), Rd<int32_t>(chr + 0x710), Rd<int32_t>(chr + 0x718), damage, f7d8 ? 1 : 0, f57e,
	            b22, b23, b16, b17, s170, f582 ? 1 : 0, b7, all, nosub ? 1 : 0, c120);
	std::fflush(stdout);
}

// (cuerpo-evento, 07/12) ARREGLO de "golpe con daño 0" a un enemigo normal. Ghidra (eboot 01.007.000):
//   FUN_0032d090 (calcular daño) -> FUN_00204950(daño, *(0x27b27a0), victima, golpe): recorre 20 "cuerpos de evento"
//     (*(0x27b27a0)+0x110) y coge el primero con cuerpo+0x14 == victima->vfunc 0x3d8 (id de entidad) y cuya parte
//     (FUN_0028f8a0, llamada en 0x2049d1: rdi cuerpo = r12, victima = r14, golpe = rbx) es golpe+0xf0.
//   FUN_0028fb00 da daño 0 si el cuerpo esta apagado (+0x11d / +0x11e) o si su dueño FUN_001fa6b0(gestor, +0x14, +0x18)
//     no existe o tiene vida (+0x710) <= 0. FUN_001fa6b0: con asa +0x18 != -1 -> FUN_0034f680(*(0x27cf378), asa) (tabla
//     +0x18, cuenta +0x20, valida la generacion: ChrIns+8 == asa; si falla pone +0x18 = -1 y da 0); con -1 -> por id:
//     < 10000 FUN_00350930 (busqueda binaria en +0x200 / +0x1f8), 10000 el jugador (+0x258), otros FUN_0034e6d0.
//   El cuerpo NO guarda bloque de mapa: solo id de entidad y asa del dueño. Fallo: el asa es de un ChrIns que ya no
//   existe (recargado) o el id coincide con otro personaje muerto/inexistente -> daño 0 a un enemigo vivo.
// Arreglo: la llamada de 0x2049d1 pasa por aqui. Si el cuerpo no esta apagado, el dueño que vera FUN_0028fb00 no es la
// victima y ese dueño no existe o esta muerto (vida <= 0) mientras la victima vive, el cuerpo se ignora (parte "no
// coincide": el juego sigue buscando y, si no hay otro, usa el daño normal). Asa caducada cuyo id lleva a la victima:
// +0x18 = -1 (lo mismo que hace el juego al fallar) y el cuerpo se usa normal. Mismo ChrIns (jefes y sus partes):
// intacto. KYTY_CUERPO_EVENTO_FIX=0 lo apaga.
namespace Cuerpo {
constexpr uint64_t Site = 0x2049d1, Target = 0x28f8a0;
std::atomic<int> g_lines {0};

uint64_t ByHandle(uint64_t mgr, int32_t h) {
	const uint32_t idx = static_cast<uint32_t>(h) & 0xfffffu;
	int32_t        n   = 0;
	uint64_t       tab = 0, p = 0;
	uint32_t       hh  = 0;
	if (!Det::Gr(mgr + 0x20, &n) || static_cast<int32_t>(idx) >= n || !Det::Gr(mgr + 0x18, &tab) || !Det::Gr(tab + idx * 8ull, &p) || p == 0 ||
	    !Det::Gr(p + 8, &hh) || hh != static_cast<uint32_t>(h))
		return 0;
	return p;
}

// Como FUN_001fa6b0 con asa -1; *known = false si no se sabe imitar (ids > 10000).
uint64_t ByEntity(uint64_t mgr, int32_t ent, bool* known) {
	*known = true;
	if (ent < 0) return 0;
	uint64_t p = 0;
	if (ent == 10000) return Det::Gr(mgr + 0x258, &p) ? p : 0;
	if (ent > 10000) {
		*known = false;
		return 0;
	}
	int32_t  cnt = 0;
	uint64_t arr = 0;
	if (!Det::Gr(mgr + 0x1f8, &cnt) || !Det::Gr(mgr + 0x200, &arr)) return 0;
	int lo = 0, hi = cnt - 1;
	while (lo <= hi) {
		const uint32_t mid = static_cast<uint32_t>(lo + hi) >> 1;
		int32_t        key = 0;
		if (!Det::Gr(arr + mid * 8ull, &key)) return 0;
		if (key == ent) {
			uint32_t slot = 0, n = 0;
			uint64_t tab = 0;
			if (!Det::Gr(arr + mid * 8ull + 4, &slot) || !Det::Gr(mgr + 0x20, &n) || slot >= n || !Det::Gr(mgr + 0x18, &tab) || !Det::Gr(tab + slot * 8ull, &p))
				return 0;
			return p;
		}
		if (key < ent) lo = static_cast<int>(mid) + 1;
		else hi = static_cast<int>(mid) - 1;
	}
	return 0;
}

void Say(const char* why, uint64_t body, uint64_t victim, uint64_t owner, int32_t h) {
	if (g_lines.fetch_add(1) >= 20) return;
	int32_t ohp = -1;
	if (owner != 0) Det::Gr(owner + 0x710, &ohp);
	std::printf("[inmortal] cuerpo de evento %s: cuerpo 0x%llx entidad %d asa 0x%x dueño 0x%llx (vida %d) | golpeado 0x%llx c%d id %d vida %d/%d\n", why,
	            static_cast<unsigned long long>(body), Rd<int32_t>(body + 0x14), static_cast<uint32_t>(h), static_cast<unsigned long long>(owner), ohp,
	            static_cast<unsigned long long>(victim), Rd<int32_t>(victim + 0xa0), Rd<int32_t>(victim + 0xac), Rd<int32_t>(victim + 0x710),
	            Rd<int32_t>(victim + 0x718));
	std::fflush(stdout);
}

// 1 = ignorar el cuerpo (la parte "no coincide"), 0 = seguir con FUN_0028f8a0.
uint64_t KYTY_SYSV_ABI Filter(uint64_t body, uint64_t victim) {
	if (body == 0 || victim == 0 || g_base == 0) return 0;
	uint8_t off1 = 0, off2 = 0;
	int32_t h = -1, ent = -1, vhp = 0;
	if (!Det::Gr(body + 0x11d, &off1) || !Det::Gr(body + 0x11e, &off2) || !Det::Gr(body + 0x18, &h) || !Det::Gr(body + 0x14, &ent) ||
	    !Det::Gr(victim + 0x710, &vhp))
		return 0;
	if (off1 != 0 || off2 != 0 || vhp < 1) return 0; // apagado a proposito / victima ya muerta: como el juego
	const uint64_t mgr = Rd<uint64_t>(g_base + Params);
	if (mgr == 0) return 0;
	bool     known = true;
	uint64_t owner = 0;
	if (h != -1) {
		owner = ByHandle(mgr, h);
		if (owner == 0) { // asa caducada
			const uint64_t e = ByEntity(mgr, ent, &known);
			if (!known) return 0;
			if (e == victim) {
				*reinterpret_cast<volatile int32_t*>(body + 0x18) = -1; // como FUN_001fa6b0 al fallar: se vuelve a buscar por id
				Say("con asa caducada (reparada, se usa)", body, victim, e, h);
				return 0;
			}
			Say("ignorado: asa caducada y su id no es el golpeado", body, victim, e, h);
			return 1;
		}
	} else {
		owner = ByEntity(mgr, ent, &known);
		if (!known) return 0;
	}
	if (owner == victim) return 0; // el caso legitimo (jefes, partes del mismo ChrIns)
	int32_t ohp = 0;
	if (owner != 0 && Det::Gr(owner + 0x710, &ohp) && ohp > 0) return 0; // dueño vivo distinto: el juego no da 0, no se toca
	Say(owner == 0 ? "ignorado: su dueño no existe" : "ignorado: su dueño es otro personaje y esta muerto", body, victim, owner, h);
	return 1;
}
} // namespace Cuerpo

} // namespace

void SetBotScale(unsigned long long chr, float damage_mul) {
	g_bot_model.store(chr != 0 ? Rd<int32_t>(chr + 0xa0) : 0, std::memory_order_relaxed);
	g_bot_id.store(chr != 0 ? Rd<int32_t>(chr + 0xac) : 0, std::memory_order_relaxed);
	g_bot_mul.store(damage_mul, std::memory_order_relaxed);
	if (g_bot_chr.exchange(chr) != chr) g_bot_lines.store(0);
}

bool PlayerHitsOn(unsigned long long chr, HitStat* out) {
	if (chr == 0 || out == nullptr) return false;
	std::scoped_lock lock(g_pstat_m);
	for (const auto& e: g_pstat)
		if (e.chr == chr) {
			*out = e.s;
			return true;
		}
	return false;
}

unsigned long long MsSinceLastHit() {
	const uint64_t t = g_last_hit_ms.load(std::memory_order_relaxed);
	return t == 0 ? ~0ull : NowMs() - t;
}

int PollKills(Kill* out, int max) {
	if (g_base == 0 || out == nullptr || max <= 0) return 0;
	std::scoped_lock lock(g_hits_mutex);
	const uint64_t now = NowMs();
	int            n = 0, keep = 0;
	for (int i = 0; i < g_hits_count; i++) {
		const Hit& h  = g_hits[i];
		int32_t    hp = 1;
		const bool ok = Libs::LibKernel::Memory::NativeGuardedRead(&hp, reinterpret_cast<const void*>(h.chr + 0x710), 4);
		if (ok && hp < 1) { // dead: ours if our last hit was within 5 s ("counts for whoever kills it")
			if (now - h.when_ms <= 5000 && n < max) out[n++] = {h.chr, h.max_hp, h.id};
			continue; // counted once (or not ours)
		}
		if (!ok || now - h.when_ms > 60000) continue; // gone, or not hit by us for a minute: forgotten
		g_hits[keep++] = h;
	}
	g_hits_count = keep;
	return n;
}

void Install(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin") return;
	const uint64_t base = program->base_vaddr;
	// The game's bytes as expected (01.007.000): mov r8d, r13d; xor ecx, ecx; call 0x32d630; and the callee's prologue
	// push rbp; mov rbp, rsp; push r15; push r14; push r13; push r12; push rbx; sub rsp, 0x38.
	static constexpr uint8_t site_bytes[] {0x45, 0x89, 0xe8, 0x31, 0xc9, 0xe8, 0xa1, 0x06, 0x00, 0x00};
	static constexpr uint8_t prologue[] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x38};
	if (program->mapped_size < Params + 8 || std::memcmp(reinterpret_cast<const void*>(base + Site - 5), site_bytes, sizeof(site_bytes)) != 0 ||
	    std::memcmp(reinterpret_cast<const void*>(base + Target), prologue, sizeof(prologue)) != 0) {
		std::printf("[inmortal] off (the game's bytes differ from 01.007.000)\n");
		return;
	}
	const uint64_t cave = Libs::LibKernel::Memory::AllocateRuntimeMemory(base + CaveOffset, CavePage, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                     "demons_souls_inmortal", true);
	const int64_t distance = static_cast<int64_t>(base + Site) - static_cast<int64_t>(cave);
	if (cave == 0 || distance <= -0x70000000LL || distance >= 0x70000000LL) {
		if (cave != 0) Libs::LibKernel::Memory::FreeGuestMemory(cave, CavePage);
		std::printf("[inmortal] off (no executable memory near the eboot)\n");
		return;
	}
	using namespace Xbyak::util;
	Xbyak::ClearError();
	Xbyak::CodeGenerator c(CavePage, reinterpret_cast<void*>(cave));
	constexpr uint8_t   save_fp[] {0x48, 0x0f, 0xae, 0x04, 0x24}; // FXSAVE64 [rsp]
	const uint8_t*      entry = c.getCurr();
	c.lea(rsp, ptr[rsp - 128]);
	c.pushfq();
	for (const auto& reg: {rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11, rbx})
		c.push(reg);
	c.mov(rbx, rsp);
	c.and_(rsp, -16);
	c.sub(rsp, 512);
	c.db(save_fp, sizeof(save_fp));
	c.mov(rcx, rsi); // (nivel1) the attacker (FUN_0032cf20's rsi, kept for 0x32d630 by the pops)
	c.mov(rsi, rdx); // Observe(chr = rdi, hit = rdx, r8, attacker = rcx)
	c.mov(rdx, r8);
	c.mov(rax, reinterpret_cast<uint64_t>(&Observe));
	c.call(rax);
	c.fxrstor64(ptr[rsp]);
	c.mov(rsp, rbx);
	for (const auto& reg: {rbx, r11, r10, r9, r8, rdi, rsi, rdx, rcx, rax})
		c.pop(reg);
	c.popfq();
	c.lea(rsp, ptr[rsp + 128]);
	c.jmp(reinterpret_cast<const void*>(base + Target), Xbyak::CodeGenerator::T_NEAR); // (the return address is the call site's)
	// (cuerpo-evento) 0x2049c8: mov esi, [rbx+0xf0]; mov rdi, r12; call 0x28f8a0 -> Cuerpo::Filter(rdi cuerpo, r14 victima).
	static constexpr uint8_t body_site[] {0x8b, 0xb3, 0xf0, 0x00, 0x00, 0x00, 0x4c, 0x89, 0xe7, 0xe8, 0xca, 0xae, 0x08, 0x00};
	static constexpr uint8_t body_target[] {0x48, 0x8b, 0x4f, 0x20, 0x48, 0x85, 0xc9, 0x74};
	const char*    body_env = std::getenv("KYTY_CUERPO_EVENTO_FIX");
	const bool     body_on  = !(body_env != nullptr && body_env[0] == '0') &&
	                     std::memcmp(reinterpret_cast<const void*>(base + Cuerpo::Site - 9), body_site, sizeof(body_site)) == 0 &&
	                     std::memcmp(reinterpret_cast<const void*>(base + Cuerpo::Target), body_target, sizeof(body_target)) == 0;
	const uint8_t* body_entry = nullptr;
	if (body_on) {
		Xbyak::Label use;
		body_entry = c.getCurr();
		c.lea(rsp, ptr[rsp - 128]);
		c.pushfq();
		for (const auto& reg: {rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11, rbx})
			c.push(reg);
		c.mov(rbx, rsp);
		c.and_(rsp, -16);
		c.sub(rsp, 512);
		c.db(save_fp, sizeof(save_fp));
		c.mov(rsi, r14); // Filter(cuerpo = rdi, victima = r14)
		c.mov(rax, reinterpret_cast<uint64_t>(&Cuerpo::Filter));
		c.call(rax);
		c.fxrstor64(ptr[rsp]);
		c.mov(ptr[rbx + 72], rax); // the saved rax slot (rax is scratch across the call) carries the answer
		c.mov(rsp, rbx);
		for (const auto& reg: {rbx, r11, r10, r9, r8, rdi, rsi, rdx, rcx, rax})
			c.pop(reg);
		c.popfq();
		c.lea(rsp, ptr[rsp + 128]);
		c.test(al, al);
		c.jz(use, Xbyak::CodeGenerator::T_NEAR);
		c.xor_(eax, eax); // FUN_0028f8a0 "part does not match": FUN_00204950 goes on to the next body
		c.ret();
		c.L(use);
		c.jmp(reinterpret_cast<const void*>(base + Cuerpo::Target), Xbyak::CodeGenerator::T_NEAR);
	}
	c.ready();
	if (Xbyak::GetError() || !Common::VirtualMemory::FlushInstructionCache(cave, c.getSize())) {
		Libs::LibKernel::Memory::FreeGuestMemory(cave, CavePage);
		std::printf("[inmortal] off (hook code not generated)\n");
		return;
	}
	g_base = base;
	uint8_t       j[5] {0xe8, 0, 0, 0, 0};
	const int32_t rel = static_cast<int32_t>(reinterpret_cast<int64_t>(entry) - static_cast<int64_t>(base + Site + 5));
	std::memcpy(j + 1, &rel, 4);
	std::memcpy(reinterpret_cast<void*>(base + Site), j, 5);
	Common::VirtualMemory::FlushInstructionCache(base + Site, 5);
	if (body_entry != nullptr) {
		const int32_t brel = static_cast<int32_t>(reinterpret_cast<int64_t>(body_entry) - static_cast<int64_t>(base + Cuerpo::Site + 5));
		std::memcpy(reinterpret_cast<void*>(base + Cuerpo::Site + 1), &brel, 4); // the call's rel32 only
		Common::VirtualMemory::FlushInstructionCache(base + Cuerpo::Site, 5);
		std::printf("[inmortal] arreglo cuerpo de evento activo (eboot+0x%llx; KYTY_CUERPO_EVENTO_FIX=0 lo apaga)\n", static_cast<unsigned long long>(Cuerpo::Site));
	} else {
		std::printf("[inmortal] arreglo cuerpo de evento apagado (KYTY_CUERPO_EVENTO_FIX=0 o bytes distintos)\n");
	}
	std::printf("[inmortal] diagnostico activo: call at eboot+0x%llx (golpe -> 0x%llx), solo lectura\n", static_cast<unsigned long long>(Site),
	            static_cast<unsigned long long>(Target));
#else
	(void)program;
#endif
}

} // namespace Loader::DemonsSoulsInmortal
