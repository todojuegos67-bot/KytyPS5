#pragma once
// (golpes) Enemigos que no reciben golpes / no mueren. Solo medicion, no cambia nada del juego. (golpes2) Siempre
// encendido (KYTY_GOLPES=0 lo apaga), en silencio: [golpes] ALERTA una vez por chr/id/motivo y resumen cada 60 s solo si hay algo.
//
// Ghidra: FUN_003286c0 = DemonsSoul::ChrIns::BP_CheckForExclude(dl_float32 dt [xmm0], dl_bool) const, rdi = ChrIns,
// esi = bool. Llamada desde FUN_00349410 (0x34951d). Es el detector propio de Bluepoint ("BUG TO TED! %d
// BP_CheckForExclude: c%d: %d: %s"); con bool == 0 comprueba, en este orden:
//   ZeroHp not dead          : [chr+0x710] < 1 y [[[chr+0x38]+0x40]+0x170] == 0 (sin vida y sin marca de muerto)
//   ForceDead                : [chr+0x581] & 2
//   SpEffectNeedUpdatePause  : [[chr+0x560]+0x10] == 1
//   m_bAfterWarpResetRequest : [chr+0x582] & 8 (tambien con bool != 0)
// y si alguno se cumple llama a FUN_003282f0 (excluir al personaje). [chr+0xa0] = chr (c%d), [chr+0xac] = id.
// Aqui, a la entrada, se repiten esas mismas lecturas (las mismas que hace el juego en las mismas condiciones) y se
// cuentan por motivo; cada 5 s una linea [golpes] con llamadas, motivos y los chr con "ZeroHp not dead".
// GIScene::GetOcclusionResult (FUN_009a4c20) es de luces (GI), no de personajes: no se mide.

#include "local/local-platform.h"
#include "local/rando-msb.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <mutex>
#include <set>
#include <tuple>
#include <vector>

#if defined(_WIN32) && (defined(__clang__) || defined(__GNUC__))
#include <chrono>
#include <cmath>
#include <ctime>

namespace Golpes {

// (golpes11) KYTY_GOLPES=1: medicion completa (linea de 10 s, contadores, BP_CheckForExclude). Sin la variable: solo
// la CAZA (Caza()), encendida por defecto; KYTY_GOLPES=0 apaga todo.
inline bool On() {
	static const bool on = [] {
		const char* t = std::getenv("KYTY_GOLPES");
		return t != nullptr && t[0] == '1';
	}();
	return on;
}
inline bool Caza() {
	static const bool on = [] {
		const char* t = std::getenv("KYTY_GOLPES");
		return !(t != nullptr && t[0] == '0'); // (golpe0, 05/12) ENCENDIDA otra vez por defecto: el usuario quiere que la
		// proxima vez que un golpe atraviese a un enemigo el log diga por que (lineas [golpes] SIN DANO; KYTY_GOLPES=0 la apaga)
	}();
	return on;
}

enum Motivo : int { MCalls, MCheck, MZeroHp, MForceDead, MSpPause, MWarp, MCount };
inline std::atomic<uint64_t> g_n[MCount] {};
inline std::atomic<uint64_t> g_last_ms {0};
constexpr int                kIds = 8;
inline std::atomic<int32_t>  g_zero_ids[kIds] {};
inline std::atomic<int>      g_zero_next {0};

inline uint64_t NowMs() {
	return static_cast<uint64_t>(
	           std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) + 1;
}
inline std::atomic<uint64_t> g_t0 {0};
// (golpes2) Una linea por chr (+0xa0), id (+0xac) y motivo, la primera vez; como mucho 300 en total.
inline void Alert(const uint8_t* b, int motivo) {
	static const char* const names[MCount] {"", "", "ZeroHp-no-muerto (sin vida y no muere)", "ForceDead", "SpEffectPausa", "WarpReset"};
	static std::mutex                                  m;
	static std::set<std::tuple<int32_t, int32_t, int>> seen;
	const int32_t                                      chr = *reinterpret_cast<const int32_t*>(b + 0xa0);
	const int32_t                                      id  = *reinterpret_cast<const int32_t*>(b + 0xac);
	{
		std::lock_guard<std::mutex> lock(m);
		if (seen.size() >= 300 || !seen.insert({chr, id, motivo}).second) return;
	}
	const uint64_t t0 = g_t0.load();
	const uint64_t s  = t0 != 0 ? (NowMs() - t0) / 1000 : 0;
	std::printf("[golpes] ALERTA: c%d id %d motivo %s a los %llu min %02llu s de juego\n", chr, id, names[motivo],
	            (unsigned long long)(s / 60), (unsigned long long)(s % 60));
	std::fflush(stdout);
}

inline void Report() {
	const uint64_t now  = NowMs();
	uint64_t       last = g_last_ms.load(std::memory_order_relaxed);
	if (last == 0) {
		g_last_ms.compare_exchange_strong(last, now);
		return;
	}
	if (now - last < 60000 || !g_last_ms.compare_exchange_strong(last, now)) return;
	uint64_t v[MCount];
	for (int i = 0; i < MCount; i++) v[i] = g_n[i].exchange(0);
	char ids[128];
	int  p = 0;
	ids[0] = '\0';
	for (int i = 0; i < kIds; i++) {
		const int32_t c = g_zero_ids[i].exchange(0);
		if (c != 0 && p < 110) p += std::snprintf(ids + p, sizeof(ids) - p, " c%d", c);
	}
	g_zero_next.store(0);
	if (v[MZeroHp] + v[MForceDead] + v[MSpPause] + v[MWarp] == 0) return; // (golpes2) en silencio si no pasa nada
	std::printf("[golpes] 60 s: BP_CheckForExclude llamadas=%llu comprobadas=%llu | ZeroHp-no-muerto=%llu ForceDead=%llu "
	            "SpEffectPausa=%llu WarpReset=%llu | chr sin vida y no muertos:%s\n",
	            (unsigned long long)v[MCalls], (unsigned long long)v[MCheck], (unsigned long long)v[MZeroHp],
	            (unsigned long long)v[MForceDead], (unsigned long long)v[MSpPause], (unsigned long long)v[MWarp],
	            p == 0 ? " ninguno" : ids);
	std::fflush(stdout);
}

__attribute__((sysv_abi, noinline)) inline void CheckForExclude(uint64_t chr, uint64_t flag, uint64_t, uint64_t, uint64_t) {
	g_n[MCalls].fetch_add(1, std::memory_order_relaxed);
	if (chr != 0) {
		const auto* b = reinterpret_cast<const uint8_t*>(chr);
		if ((flag & 0xff) == 0) {
			g_n[MCheck].fetch_add(1, std::memory_order_relaxed);
			if (*reinterpret_cast<const int32_t*>(b + 0x710) < 1) {
				const uint64_t p1 = *reinterpret_cast<const uint64_t*>(b + 0x38);
				const uint64_t p2 = p1 != 0 ? *reinterpret_cast<const uint64_t*>(p1 + 0x40) : 0;
				if (p2 != 0 && *reinterpret_cast<const uint8_t*>(p2 + 0x170) == 0) {
					{ g_n[MZeroHp].fetch_add(1, std::memory_order_relaxed); Alert(b, MZeroHp); }
					const int i = g_zero_next.fetch_add(1);
					if (i < kIds) g_zero_ids[i].store(*reinterpret_cast<const int32_t*>(b + 0xa0));
				}
			}
			if ((b[0x581] & 2) != 0) { g_n[MForceDead].fetch_add(1, std::memory_order_relaxed); Alert(b, MForceDead); }
			const uint64_t sp = *reinterpret_cast<const uint64_t*>(b + 0x560);
			if (sp != 0 && *reinterpret_cast<const uint8_t*>(sp + 0x10) == 1) { g_n[MSpPause].fetch_add(1, std::memory_order_relaxed); Alert(b, MSpPause); }
		}
		if ((b[0x582] & 8) != 0) { g_n[MWarp].fetch_add(1, std::memory_order_relaxed); Alert(b, MWarp); }
	}
	Report();
}


// (golpes9) Ghidra 1.07, ruta REAL del golpe del arma:
//   DmgInsMan_Update 0x3cd2b0: en 0x3cd604 lee *[0x27de288] = cp11_damage_newCollision (encendido en el juego).
//   - newCollision != 0 (la que se usa): por cada DmgIns DmgIns_NC_PrepareWork 0x3c8270 (prepara el barrido prev->cur,
//     pone a 0 +0x720/+0x728), trabajos en paralelo "BP_DmgInsHitWork" -> DmgIns_NC_HitWorkJob 0x3c7e40 (shapecast,
//     resultados en +0x70, cuantos en +0x4c) y luego, en el hilo del gestor, DmgIns_NC_ApplyHits 0x3c8450: por cada
//     resultado tipo 1/2 llama a DmgIns_HitChr 0x3c8a10 (0x3c877c; con objetivo fijo +0x30 en 0x3c7cd3), tipo 0 a
//     DmgIns_HitMapObj 0x3c9690 (mapa/objetos, decide FUN_003c3680).
//   - newCollision == 0: DmgIns_CastPrevToCur 0x3c7340 (la vieja, no se usa).
//   DmgIns_HitChr: si el id de la victima ([v+8]) esta en +0x668 o +0x670 sale; si no, en 0x3c9382 llama a
//   DmgIns_DecideDamage 0x3c3230(atacante, victima, trabajo); si da != 0 envia el golpe (DmgIns_SendHit 0x3ca320 a la
//   raiz); en los dos casos mete el id en +0x670 (0x3c93ee).
// (golpes10) Ghidra: las dos listas NO son lo que se creia.
//   - +0x670 es solo "ya mirado en ESTE fotograma": DmgIns_UpdatePrevCur 0x3c6620 (llamada para cada DmgIns activa
//     antes de cada barrido, tambien en la ruta nueva) la VACIA cada fotograma (+0x664 != 0). Un rechazo de un
//     fotograma NO bloquea el resto del ataque: al fotograma siguiente se vuelve a decidir. (Por eso el PROVOCAR de
//     golpes9, un rechazo por DmgIns, no hacia atravesar.)
//   - +0x668 es el "ya golpeado" de verdad: DmgIns_SendHit llama al mensaje (vtable 0x2585020, +0x10 = 0x3cb740), que
//     mete el id en +0x668 de la DmgIns raiz y, recursivo por la lista +0x688..+0x690, en todas las DmgIns del mismo
//     ataque. Solo se llena cuando el golpe se acepta.
//   Asi que el arma solo atraviesa si en TODOS los fotogramas de contacto DecideDamage devuelve 0, o si el barrido no
//   da contacto (HitChr ni se llama). KYTY_GOLPES_FIX no tiene nada que arreglar en las listas: queda sin efecto.
//   La mayoria de rechazos "calculo" son el arma tocando a su propio dueno o a aliados (atacante == victima o mismo
//   bando): el calculo del atacante (vtable +0x30 del ayudante) devuelve 0.
namespace Barrido {
inline bool FixPedido() {
	static const bool on = [] { const char* t = std::getenv("KYTY_GOLPES_FIX"); return t != nullptr && t[0] == '1'; }();
	return on;
}
// (golpes10) KYTY_GOLPES_PROVOCAR=1: reproduce el sintoma de verdad. TODAS las decisiones de cualquier atacante contra
// otro personaje reciben victima nula: DecideDamage devuelve 0 en su primera comprobacion, sin efectos, nunca se llega a
// SendHit, la victima no entra en +0x668 y el arma la atraviesa entera (las del jugador y las de los enemigos).
inline bool ProvocarOn() {
	static const bool on = [] { const char* t = std::getenv("KYTY_GOLPES_PROVOCAR"); return t != nullptr && t[0] == '1'; }();
	return on;
}
enum Mot : int { RNoGolpeable, R20000, REstado, R104, RCalculo, RCount };
inline const char* const kMot[RCount] {"no-golpeable(0x10000)", "0x20000-y-no-muerto", "estado+0xc!=2", "+0x104=-1", "calculo-del-atacante"};
enum Cnt : int { CUpd, CUpdNueva, CCast, CApply, CHitChr, CL1, CL2, CDec, COk, CRej, CRejChr, CProv, CCount };
inline std::atomic<uint64_t> g_c[CCount] {};
inline std::atomic<uint64_t> g_rej[RCount] {};
inline std::atomic<uint64_t> last_ms {0};
inline std::atomic<int>      n_lines {0};
inline void Inc(int i) { if (On()) g_c[i].fetch_add(1, std::memory_order_relaxed); } // (golpes11) solo con KYTY_GOLPES=1

inline void Report() {
	const uint64_t now  = NowMs();
	uint64_t       last = last_ms.load(std::memory_order_relaxed);
	if (last == 0) { last_ms.compare_exchange_strong(last, now); return; }
	if (now - last < 10000 || !last_ms.compare_exchange_strong(last, now)) return;
	uint64_t v[CCount], r[RCount];
	for (int i = 0; i < CCount; i++) v[i] = g_c[i].exchange(0);
	for (int i = 0; i < RCount; i++) r[i] = g_rej[i].exchange(0);
	if (!On()) return;
	std::printf("[golpes] 10 s: DmgInsMan_Update=%llu (ruta nueva newCollision en %llu) | vieja CastPrevToCur=%llu | nueva ApplyHits=%llu | "
	            "HitChr=%llu (ya-golpeado +0x668=%llu, ya-mirado-este-fotograma +0x670=%llu) | DecideDamage=%llu aceptados=%llu rechazados=%llu "
	            "(a otro personaje %llu: no-golpeable=%llu 0x20000=%llu estado=%llu 104=%llu calculo=%llu) | PROVOCADOS=%llu\n",
	            (unsigned long long)v[CUpd], (unsigned long long)v[CUpdNueva], (unsigned long long)v[CCast], (unsigned long long)v[CApply],
	            (unsigned long long)v[CHitChr], (unsigned long long)v[CL1], (unsigned long long)v[CL2], (unsigned long long)v[CDec],
	            (unsigned long long)v[COk], (unsigned long long)v[CRej], (unsigned long long)v[CRejChr], (unsigned long long)r[0],
	            (unsigned long long)r[1], (unsigned long long)r[2], (unsigned long long)r[3], (unsigned long long)r[4],
	            (unsigned long long)v[CProv]);
	std::fflush(stdout);
}

inline bool ListHas(uint64_t d, uint64_t off, int32_t id) {
	const uint64_t l = *reinterpret_cast<const uint64_t*>(d + off);
	if (!RandoMsb::GuestPtrOk(l)) return false;
	const uint64_t head = *reinterpret_cast<const uint64_t*>(l + 8);
	if (!RandoMsb::GuestPtrOk(head)) return false;
	uint64_t n = *reinterpret_cast<const uint64_t*>(head);
	for (int i = 0; n != head && RandoMsb::GuestPtrOk(n) && i < 64; i++, n = *reinterpret_cast<const uint64_t*>(n))
		if (*reinterpret_cast<const int32_t*>(n + 0x10) == id) return true;
	return false;
}

// (golpes11) CAZA del golpe que atraviesa, en un solo sentido (jugador -> enemigo). Ghidra:
//   - PlayerIns: FUN_0034efd0 reserva 0xc30 y FUN_0037ffb0 pone la vtable 0x2583030 (EnemyIns: 0x860, FUN_0034ae50).
//   - Personaje por handle (FUN_002ecaf0 / FUN_0034f680): handle >> 28 == 1, tabla [0x27cf378]: +0x18 punteros, +0x20
//     cuantos, indice = handle & 0xfffff, y [chr+8] == handle. El dueno de la DmgIns es el handle [DmgIns+0x28].
//   - En HitChr, antes de DecideDamage (0x3c9309..0x3c935d): si el AtkParam ([DmgIns+0x584]/[+0x580], FUN_006e2880)
//     tiene +0xbb != 0 y el ataque ya golpeo a algun personaje vivo de +0x668 (o a un objeto, lista +0x20), salta a
//     0x3c93ee SIN decidir: golpe unico. Aqui sale como "sin decidir".
// Un "ataque del jugador" es el tiempo en que DmgIns_NC_ApplyHits (0x3c8450) se llama para DmgIns suyas; termina tras
// 300 ms sin llamadas. Por ataque: pasadas, pasadas con resultados del barrido (+0x4c) y, por personaje tocado (HitChr),
// contactos, ya-golpeado (+0x668) / ya-mirado (+0x670), sin decidir, decididos, aceptados y motivos. Al terminar:
//   [golpes] SIN DANO ... por cada personaje tocado sin ningun golpe aceptado;
//   [golpes] ataques del jugador SIN TOCAR a ningun personaje ... (agrupados) cuando el barrido no dio contacto.
// Solo observa: no cambia ningun resultado. Tope 300 lineas por partida.
constexpr uint64_t kPlayerVt = RandoMsb::kEbootBase + 0x2583030;
inline std::atomic<uint32_t> g_player {0};
inline uint64_t ChrOf(uint32_t h) {
	if ((h >> 28) != 1) return 0;
	const uint64_t tb = *reinterpret_cast<const uint64_t*>(RandoMsb::kEbootBase + 0x27cf378);
	if (!RandoMsb::GuestPtrOk(tb)) return 0;
	const uint32_t idx = h & 0xfffff;
	if (static_cast<int32_t>(idx) >= *reinterpret_cast<const int32_t*>(tb + 0x20)) return 0;
	const uint64_t arr = *reinterpret_cast<const uint64_t*>(tb + 0x18);
	if (!RandoMsb::GuestPtrOk(arr)) return 0;
	const uint64_t c = *reinterpret_cast<const uint64_t*>(arr + static_cast<uint64_t>(idx) * 8);
	if (!RandoMsb::GuestPtrOk(c) || *reinterpret_cast<const uint32_t*>(c + 8) != h) return 0;
	return c;
}
inline bool IsPlayer(uint32_t h) {
	if (h != 0 && h == g_player.load(std::memory_order_relaxed)) return true;
	const uint64_t c = ChrOf(h);
	if (c == 0 || *reinterpret_cast<const uint64_t*>(c) != kPlayerVt) return false;
	g_player.store(h, std::memory_order_relaxed);
	return true;
}
struct Tgt {
	int32_t  id;
	uint32_t con, l668, l670, dec, ok;
	uint32_t rej[RCount];
	int32_t  hp0, hp1, st;
	uint32_t fl;
	uint8_t  b581, b582, dead;
};
constexpr int kTgt = 8;
struct PAtk {
	uint32_t h;
	uint64_t t0, tl;
	uint32_t pas, pas_res, res;
	int32_t  p580, p584;
	int32_t  s664;  // (golpe2) DmgIns+0x664 (ApplyHits/PrepareWork solo siguen si < 0)
	uint64_t s30;   // (golpe2) DmgIns+0x30 (objetivo fijo: ApplyHits no mira el barrido)
	int      nt;
	Tgt      t[kTgt];
};
inline PAtk                g_pa {};
inline std::atomic<bool>   g_pa_open {false};
inline std::atomic<int>    g_caza_lines {0};
inline std::mutex&         PaMutex() { static std::mutex m; return m; }
// ataques sin contacto, agrupados en una linea
inline char                g_whiff[512] {};
inline int                 g_whiff_len = 0, g_whiff_n = 0;
inline uint64_t            g_whiff_t0  = 0;

inline void MinSec(uint64_t ms, unsigned long long* m, unsigned long long* sec) {
	const uint64_t g0 = g_t0.load();
	const uint64_t t  = (g0 != 0 && ms >= g0) ? (ms - g0) / 1000 : 0;
	*m   = t / 60;
	*sec = t % 60;
}
inline void WhiffFlush() { // con PaMutex
	if (g_whiff_n == 0) return;
	if (On() && g_caza_lines.fetch_add(1) < 300) { // (golpe0) ataques al aire: solo con KYTY_GOLPES=1 (ruido)
		std::printf("[golpes] ataques del jugador SIN TOCAR a ningun personaje (el barrido no dio contacto con nadie): %d, a los%s\n",
		            g_whiff_n, g_whiff);
		std::fflush(stdout);
	}
	g_whiff_len = 0;
	g_whiff_n   = 0;
	g_whiff[0]  = '\0';
}
// (golpe1, 05/12) Log 20261205-035840-656: golpes que atraviesan sin ninguna linea SIN DANO: el barrido no dio
// contacto (HitChr ni se llama) y esa linea ("SIN TOCAR") solo salia con KYTY_GOLPES=1. Ahora, por defecto, al cerrar un
// ataque del jugador sin contacto con nadie se mira la tabla de personajes ([0x27cf378]: +0x18 punteros, +0x20 cuantos;
// posicion [[[chr+0x38]+0x20]+0x20]) y por cada personaje vivo a menos de 4 m del jugador se apunta: c/id, distancia,
// vida, flags +0x57e (b16 no-golpeable 0x10000, b17 0x20000), estado +0xc (DecideDamage pide 2), +0x104, +0x581/+0x582,
// ChrCtrl+0x20 (cuerpo fisico; 0 = sin capsula) y la hora. Solo lectura; 1 linea por ataque, tope 120 por partida.
inline bool ChrPos(uint64_t c, float* p) {
	const uint64_t ctrl = *reinterpret_cast<const uint64_t*>(c + 0x38);
	if (!RandoMsb::GuestPtrOk(ctrl)) return false;
	const uint64_t body = *reinterpret_cast<const uint64_t*>(ctrl + 0x20);
	if (!RandoMsb::GuestPtrOk(body)) return false;
	std::memcpy(p, reinterpret_cast<const void*>(body + 0x20), 12);
	return true;
}
inline void Hora(char* out, size_t n) {
	const std::time_t t = std::time(nullptr);
	std::tm           tm {};
	localtime_s(&tm, &t);
	std::snprintf(out, n, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
}
inline std::atomic<int> g_near_lines {0};
inline void WhiffNear(const PAtk& a) { // con PaMutex
	if (g_near_lines.load(std::memory_order_relaxed) >= 120) return;
	const uint64_t pl = ChrOf(a.h);
	float          pp[3];
	if (pl == 0 || !ChrPos(pl, pp)) return;
	const uint64_t tb = *reinterpret_cast<const uint64_t*>(RandoMsb::kEbootBase + 0x27cf378);
	if (!RandoMsb::GuestPtrOk(tb)) return;
	const int32_t  n   = *reinterpret_cast<const int32_t*>(tb + 0x20);
	const uint64_t arr = *reinterpret_cast<const uint64_t*>(tb + 0x18);
	if (!RandoMsb::GuestPtrOk(arr) || n <= 0 || n > 4096) return;
	char buf[2048];
	int  len = 0, found = 0;
	buf[0] = '\0';
	for (int32_t i = 0; i < n && len < 1700; i++) {
		const uint64_t c = *reinterpret_cast<const uint64_t*>(arr + static_cast<uint64_t>(i) * 8);
		if (!RandoMsb::GuestPtrOk(c) || c == pl) continue;
		const int32_t hp = *reinterpret_cast<const int32_t*>(c + 0x710);
		float         cp[3];
		if (hp < 1 || !ChrPos(c, cp)) continue;
		const float dx = cp[0] - pp[0], dy = cp[1] - pp[1], dz = cp[2] - pp[2];
		const float d2 = dx * dx + dy * dy + dz * dz;
		if (!(d2 < 16.0f)) continue;
		const uint64_t ctrl = *reinterpret_cast<const uint64_t*>(c + 0x38);
		const uint32_t fl   = *reinterpret_cast<const uint32_t*>(c + 0x57e);
		// (golpe2) Ghidra 01.007.000: FUN_0032c400 (lo llama 0x321d40, slot +0x30 de la vtable 0x25813b0 que DecideDamage
		// 0x3c3230 usa con atacante ChrIns) rechaza si 0x57e b16; b17 y [[c+0x38]+0x40]+0x170 != 1; +0xc != 2;
		// [[c+0x38]+0x40]+0xb7 != 0; [[c+0x38]+0x40]+0x30b != 0; o FUN_002fa110: tabla 14x14 en 0x2724740
		// [equipo atacante +0xa8][equipo victima +0xa8] == 0 (jugador equipo 1 solo puede pegar a 3,7..13).
		const uint64_t st40 = RandoMsb::GuestPtrOk(ctrl) ? *reinterpret_cast<const uint64_t*>(ctrl + 0x40) : 0;
		const bool     s40  = RandoMsb::GuestPtrOk(st40);
		const uint32_t tv = *reinterpret_cast<const uint32_t*>(c + 0xa8), ta = *reinterpret_cast<const uint32_t*>(pl + 0xa8);
		const int      mx = (ta < 14 && tv < 14) ? *reinterpret_cast<const uint8_t*>(RandoMsb::kEbootBase + 0x2724740 + ta * 14 + tv) : -1;
		found++;
		len += std::snprintf(buf + len, sizeof(buf) - len,
		                     " | c%04d id %d a %.1f m vida %d/%d 57e=0x%08x(b16 %u b17 %u) estado+0xc %d +0x104 %d 581=0x%x 582=0x%x cuerpo 0x%llx"
		                     " equipo+0xa8 %u (jugador %u, tabla %d) +0xa4 %d st40 b7=%d 30b=%d 170=%d",
		                     *reinterpret_cast<const int32_t*>(c + 0xa0), *reinterpret_cast<const int32_t*>(c + 0xac),
		                     static_cast<double>(std::sqrt(d2)), hp, *reinterpret_cast<const int32_t*>(c + 0x718), fl, (fl >> 16) & 1u,
		                     (fl >> 17) & 1u, *reinterpret_cast<const int32_t*>(c + 0xc), *reinterpret_cast<const int32_t*>(c + 0x104),
		                     *reinterpret_cast<const uint8_t*>(c + 0x581), *reinterpret_cast<const uint8_t*>(c + 0x582),
		                     static_cast<unsigned long long>(RandoMsb::GuestPtrOk(ctrl) ? *reinterpret_cast<const uint64_t*>(ctrl + 0x20) : 0), tv, ta, mx,
		                     *reinterpret_cast<const int32_t*>(c + 0xa4), s40 ? *reinterpret_cast<const uint8_t*>(st40 + 0xb7) : -1,
		                     s40 ? *reinterpret_cast<const uint8_t*>(st40 + 0x30b) : -1, s40 ? *reinterpret_cast<const uint8_t*>(st40 + 0x170) : -1);
	}
	if (found == 0 || g_near_lines.fetch_add(1) >= 120) return;
	char h[16];
	Hora(h, sizeof(h));
	std::printf("[golpes] SIN TOCAR a las %s: ataque del jugador (param %d/%d, %u pasadas, %u resultados de barrido, DmgIns+0x664 %d +0x30 %s) "
	            "sin contacto con %d personaje(s) a menos de 4 m%s\n",
	            h, a.p580, a.p584, a.pas, a.res, a.s664, a.s30 != 0 ? "fijo" : "0", found, buf);
	std::fflush(stdout);
}
inline void PaClose(uint64_t now) { // con PaMutex
	if (!g_pa_open.load(std::memory_order_relaxed)) return;
	const PAtk& a = g_pa;
	unsigned long long m = 0, sec = 0;
	MinSec(a.t0, &m, &sec);
	bool any_ok = false;
	for (int i = 0; i < a.nt; i++) any_ok = any_ok || a.t[i].ok != 0;
	if (a.nt == 0) {
		if (Caza()) WhiffNear(a); // (golpe1) por defecto: personajes cerca del jugador que el barrido no toco
		if (g_whiff_n == 0) g_whiff_t0 = now;
		if (g_whiff_len < 440)
			g_whiff_len += std::snprintf(g_whiff + g_whiff_len, sizeof(g_whiff) - g_whiff_len, " %llu:%02llu(%u res)", m, sec, a.res);
		g_whiff_n++;
	}
	for (int i = 0; i < a.nt; i++) {
		const Tgt& x = a.t[i];
		if (x.ok != 0 || x.con == 0) continue;
		if (g_caza_lines.fetch_add(1) >= 300) break;
		const uint32_t sin = x.con > x.l668 + x.l670 + x.dec ? x.con - x.l668 - x.l670 - x.dec : 0;
		char hora[16];
		Hora(hora, sizeof(hora));
		std::printf("[golpes] SIN DANO a las %s (%llu:%02llu de juego): jugador 0x%x -> victima 0x%x (vida %d -> %d, flags+0x57e 0x%x estado+0xc %d "
		            "+0x581 0x%x +0x582 0x%x muerto %u): contactos %u = ya-golpeado-antes(+0x668) %u + ya-mirado(+0x670) %u + "
		            "sin-decidir(golpe-unico) %u + decididos %u (aceptados 0; rechazos no-golpeable=%u 0x20000=%u estado=%u 104=%u calculo=%u) | "
		            "ataque: param %d/%d, %u pasadas, %u con resultados de barrido (%u resultados), otros personajes golpeados: %s\n",
		            hora, m, sec, a.h, static_cast<uint32_t>(x.id), x.hp0, x.hp1, x.fl, x.st, x.b581, x.b582, x.dead, x.con, x.l668, x.l670, sin, x.dec,
		            x.rej[0], x.rej[1], x.rej[2], x.rej[3], x.rej[4], a.p580, a.p584, a.pas, a.pas_res, a.res, any_ok ? "si" : "no");
		std::fflush(stdout);
	}
	g_pa_open.store(false, std::memory_order_relaxed);
	if (g_whiff_n >= 12 || (g_whiff_n > 0 && now - g_whiff_t0 > 60000)) WhiffFlush();
}
inline void PaOpen(uint32_t h, uint64_t now) { // con PaMutex
	if (g_pa_open.load(std::memory_order_relaxed) && (g_pa.h != h || now - g_pa.tl > 300)) PaClose(now);
	if (!g_pa_open.load(std::memory_order_relaxed)) {
		g_pa    = PAtk {};
		g_pa.h  = h;
		g_pa.t0 = now;
		g_pa.tl = now;
		g_pa_open.store(true, std::memory_order_relaxed);
	}
}
inline Tgt* PaTgt(int32_t id, bool make) { // con PaMutex
	for (int i = 0; i < g_pa.nt; i++)
		if (g_pa.t[i].id == id) return &g_pa.t[i];
	if (!make || g_pa.nt >= kTgt) return nullptr;
	Tgt& x = g_pa.t[g_pa.nt++];
	x      = Tgt {};
	x.id   = id;
	return &x;
}

// Entradas: DmgInsMan_Update (cierra el ataque: una carga si no hay ninguno abierto), CastPrevToCur, ApplyHits, HitChr.
__attribute__((sysv_abi, noinline)) inline void Upd(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) {
	if (g_pa_open.load(std::memory_order_relaxed) || g_whiff_n != 0) {
		const uint64_t now = NowMs();
		std::lock_guard<std::mutex> lock(PaMutex());
		if (g_pa_open.load(std::memory_order_relaxed) && now - g_pa.tl > 300) PaClose(now);
		if (g_whiff_n > 0 && now - g_whiff_t0 > 60000) WhiffFlush();
	}
	if (!On()) return;
	Inc(CUpd);
	const uint64_t p = *reinterpret_cast<const uint64_t*>(RandoMsb::kEbootBase + 0x27de288);
	if (p >= 0x10000ull && p < 0x0000800000000000ull && *reinterpret_cast<const uint8_t*>(p) != 0) Inc(CUpdNueva);
	Report();
}
__attribute__((sysv_abi, noinline)) inline void Cast(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) { Inc(CCast); }
// DmgIns_NC_ApplyHits(dt xmm0, DmgIns rdi)
__attribute__((sysv_abi, noinline)) inline void Apply(uint64_t d, uint64_t, uint64_t, uint64_t, uint64_t) {
	Inc(CApply);
	if (d == 0) return;
	const uint32_t h = *reinterpret_cast<const uint32_t*>(d + 0x28);
	if (!IsPlayer(h)) return;
	const uint64_t now = NowMs();
	std::lock_guard<std::mutex> lock(PaMutex());
	PaOpen(h, now);
	g_pa.tl = now;
	g_pa.pas++;
	const int32_t r = *reinterpret_cast<const int32_t*>(d + 0x4c);
	if (r > 0) { g_pa.pas_res++; g_pa.res += static_cast<uint32_t>(r); }
	g_pa.p580 = *reinterpret_cast<const int32_t*>(d + 0x580);
	g_pa.p584 = *reinterpret_cast<const int32_t*>(d + 0x584);
	g_pa.s664 = *reinterpret_cast<const int32_t*>(d + 0x664);
	g_pa.s30  = *reinterpret_cast<const uint64_t*>(d + 0x30);
}
__attribute__((sysv_abi, noinline)) inline void HitChr(uint64_t d, uint64_t tgt, uint64_t, uint64_t, uint64_t) {
	Inc(CHitChr);
	if (d == 0 || tgt == 0) return;
	const int32_t id = *reinterpret_cast<const int32_t*>(tgt + 8);
	if (id == -1) return;
	const bool l1 = ListHas(d, 0x668, id);
	const bool l2 = !l1 && ListHas(d, 0x670, id);
	if (l1) Inc(CL1);
	else if (l2) Inc(CL2);
	const uint32_t h = *reinterpret_cast<const uint32_t*>(d + 0x28);
	if ((static_cast<uint32_t>(id) >> 28) != 1 || static_cast<uint32_t>(id) == h || !IsPlayer(h)) return;
	const uint64_t now = NowMs();
	std::lock_guard<std::mutex> lock(PaMutex());
	PaOpen(h, now);
	g_pa.tl = now;
	Tgt* x = PaTgt(id, true);
	if (x == nullptr) return;
	x->con++;
	if (l1) x->l668++;
	else if (l2) x->l670++;
}

// Codigo de Pre: bit 0 provocar, bit 1 victima ChrIns (otra que el atacante) con atacante 1..4, bit 3 atacante jugador,
// bits 8..15 motivo (las comprobaciones de DecideDamage, lecturas puras de los mismos campos).
__attribute__((sysv_abi, noinline)) inline uint64_t Pre(uint64_t atk, uint64_t v, uint64_t d, uint64_t vtype, uint64_t atype) {
	Inc(CDec);
	uint64_t code = 0;
	const uint32_t vt = static_cast<uint32_t>(vtype), at = static_cast<uint32_t>(atype);
	if (vt == 1 && at >= 1 && at <= 4 && v != 0 && v != atk) {
		code |= 2;
		const uint32_t fl   = *reinterpret_cast<const uint32_t*>(v + 0x57e);
		const int32_t  st   = *reinterpret_cast<const int32_t*>(v + 0xc);
		const int32_t  x104 = *reinterpret_cast<const int32_t*>(v + 0x104);
		bool           dead = false;
		const uint64_t p1   = *reinterpret_cast<const uint64_t*>(v + 0x38);
		const uint64_t p2   = RandoMsb::GuestPtrOk(p1) ? *reinterpret_cast<const uint64_t*>(p1 + 0x40) : 0;
		if (RandoMsb::GuestPtrOk(p2)) dead = *reinterpret_cast<const uint8_t*>(p2 + 0x170) != 0;
		int m = RCalculo;
		if ((fl & 0x10000) != 0) m = RNoGolpeable;
		else if ((fl & 0x20000) != 0 && !dead) m = R20000;
		else if (st != 2) m = REstado;
		else if (x104 == -1) m = R104;
		code |= static_cast<uint64_t>(m) << 8;
		const int32_t  vid = *reinterpret_cast<const int32_t*>(v + 8);
		const uint32_t h   = d != 0 ? *reinterpret_cast<const uint32_t*>(d + 0x28) : 0;
		if (Caza() && h != 0 && IsPlayer(h)) {
			code |= 8;
			const uint64_t now = NowMs();
			std::lock_guard<std::mutex> lock(PaMutex());
			PaOpen(h, now);
			g_pa.tl = now;
			Tgt* x = PaTgt(vid, true);
			if (x != nullptr) {
				if (x->dec == 0) x->hp0 = *reinterpret_cast<const int32_t*>(v + 0x710);
				x->dec++;
				x->hp1  = *reinterpret_cast<const int32_t*>(v + 0x710);
				x->fl   = fl;
				x->st   = st;
				x->b581 = *reinterpret_cast<const uint8_t*>(v + 0x581);
				x->b582 = *reinterpret_cast<const uint8_t*>(v + 0x582);
				x->dead = dead ? 1 : 0;
			}
		}
		if (ProvocarOn()) { // todas las decisiones contra otro personaje: el arma lo atraviesa mientras dure el contacto
			code |= 1;
			Inc(CProv);
		}
	}
	if (On()) Report();
	return code;
}

// Devuelve 1 = aceptado (sigue en 0x3c9392), 0 = rechazado como el juego (0x3c93ee). Solo observa: devuelve siempre lo
// que dio DecideDamage. (2 = saltar a 0x3c9494 queda en el trozo pero no se usa.)
__attribute__((sysv_abi, noinline)) inline uint64_t Post(uint64_t d, uint64_t result, uint64_t code, uint64_t v, uint64_t) {
	const bool ok = (result & 0xff) != 0;
	Inc(ok ? COk : CRej);
	if ((code & 2) == 0) return ok ? 1 : 0; // no es otro personaje: como el juego
	const int  m   = static_cast<int>((code >> 8) & 0xff) < RCount ? static_cast<int>((code >> 8) & 0xff) : RCalculo;
	const bool pro = (code & 1) != 0;
	if ((code & 8) != 0 && d != 0) {
		std::lock_guard<std::mutex> lock(PaMutex());
		if (g_pa_open.load(std::memory_order_relaxed) && g_pa.h == *reinterpret_cast<const uint32_t*>(d + 0x28)) {
			Tgt* x = PaTgt(*reinterpret_cast<const int32_t*>(v + 8), false);
			if (x != nullptr) {
				if (ok) x->ok++;
				else if (!pro) x->rej[m]++;
			}
		}
	}
	if (!ok) {
		Inc(CRejChr);
		if (!pro && On()) g_rej[m].fetch_add(1, std::memory_order_relaxed);
	}
	return ok ? 1 : 0;
}

// Trozo propio en la llamada 0x3c9382. Entrada con rsp alineado a 16 (era un call); se pueden pisar los registros
// volatiles (lo hace la llamada original); se conservan rbx rbp r12-r15 (r14 = DmgIns, r15 = victima, rbp = marco).
inline bool InstallDecideCall() {
	const uint64_t site = RandoMsb::kEbootBase + 0x3c9382;
	static const uint8_t orig[16] {0xe8, 0xa9, 0x9e, 0xff, 0xff, 0x84, 0xc0, 0x74, 0x63, 0x48, 0x8b, 0x85, 0x60, 0xff, 0xff, 0xff};
	auto* at = reinterpret_cast<uint8_t*>(site);
	if (std::memcmp(at, orig, sizeof(orig)) != 0) {
		std::printf("[golpes] llamada a DecideDamage en eboot+0x3c9382 no es la de 01.007.000; no se instala\n");
		std::fflush(stdout);
		return false;
	}
	auto* stub = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, 0x3000, 0x40));
	if (stub == nullptr) return false;
	std::vector<uint8_t> c;
	auto b   = [&](std::initializer_list<uint8_t> x) { c.insert(c.end(), x.begin(), x.end()); };
	auto i64 = [&](uint64_t x) { for (int i = 0; i < 8; i++) c.push_back(static_cast<uint8_t>(x >> (8 * i))); };
	auto jabs = [&](uint64_t x) { b({0xff, 0x25, 0x00, 0x00, 0x00, 0x00}); i64(x); }; // jmp [rip+0]: no pisa registros
	b({0x48, 0x83, 0xec, 0x40});                   // sub rsp,0x40
	b({0x48, 0x89, 0x3c, 0x24});                   // [rsp] = atacante
	b({0x48, 0x89, 0x74, 0x24, 0x08});             // [rsp+8] = victima
	b({0x48, 0x89, 0x54, 0x24, 0x10});             // [rsp+0x10] = trabajo
	b({0x48, 0x89, 0x74, 0x24, 0x38});             // [rsp+0x38] = victima para DecideDamage
	b({0x48, 0x89, 0xf7, 0x48, 0x8b, 0x06, 0xff, 0x50, 0x18}); // tipo de la victima: vtable +0x18
	b({0x48, 0x89, 0x44, 0x24, 0x18});
	b({0x48, 0x8b, 0x3c, 0x24, 0x48, 0x8b, 0x07, 0xff, 0x50, 0x18}); // tipo del atacante
	b({0x48, 0x89, 0x44, 0x24, 0x20});
	b({0x48, 0x8b, 0x3c, 0x24, 0x48, 0x8b, 0x74, 0x24, 0x08, 0x4c, 0x89, 0xf2, 0x48, 0x8b, 0x4c, 0x24, 0x18, 0x4c, 0x8b, 0x44, 0x24, 0x20});
	b({0x48, 0xb8}); i64(reinterpret_cast<uint64_t>(&Pre)); b({0xff, 0xd0}); // Pre
	b({0x48, 0x89, 0x44, 0x24, 0x28});             // [rsp+0x28] = codigo
	b({0xa8, 0x01, 0x74, 0x09});                   // test al,1; jz +9
	b({0x48, 0xc7, 0x44, 0x24, 0x38, 0x00, 0x00, 0x00, 0x00}); // provocar: victima nula
	b({0x48, 0x8b, 0x3c, 0x24, 0x48, 0x8b, 0x74, 0x24, 0x38, 0x48, 0x8b, 0x54, 0x24, 0x10});
	b({0x48, 0xb8}); i64(RandoMsb::kEbootBase + 0x3c3230); b({0xff, 0xd0}); // DmgIns_DecideDamage de verdad
	b({0x4c, 0x89, 0xf7, 0x48, 0x89, 0xc6, 0x48, 0x8b, 0x54, 0x24, 0x28, 0x48, 0x8b, 0x4c, 0x24, 0x08, 0x4c, 0x8b, 0x04, 0x24}); // Post(DmgIns, resultado, codigo, victima, atacante)
	b({0x48, 0xb8}); i64(reinterpret_cast<uint64_t>(&Post)); b({0xff, 0xd0}); // Post
	b({0x48, 0x83, 0xc4, 0x40});                   // add rsp,0x40
	b({0x83, 0xf8, 0x01, 0x74, 0x13});             // cmp eax,1; je aceptado (+19)
	b({0x83, 0xf8, 0x02, 0x74, 0x23});             // cmp eax,2; je fix (+35)
	jabs(RandoMsb::kEbootBase + 0x3c93ee);         // rechazado: como el juego (14)
	b({0x48, 0x8b, 0x85, 0x60, 0xff, 0xff, 0xff}); // aceptado: mov rax,[rbp-0xa0] (la instruccion movida)
	jabs(RandoMsb::kEbootBase + 0x3c9392);         // (7 + 14 = 21)
	jabs(RandoMsb::kEbootBase + 0x3c9494);         // FIX: sin meter en ya-golpeado
	std::memcpy(stub, c.data(), c.size());
	FlushInstructionCache(GetCurrentProcess(), stub, c.size());
	uint8_t patch[16];
	patch[0] = 0xff; patch[1] = 0x25; patch[2] = patch[3] = patch[4] = patch[5] = 0;
	const uint64_t target = reinterpret_cast<uint64_t>(stub);
	std::memcpy(patch + 6, &target, 8);
	patch[14] = patch[15] = 0x90;
	unsigned long old = 0;
	if (VirtualProtect(at, sizeof(patch), 0x40, &old) == 0) return false;
	std::memcpy(at, patch, sizeof(patch));
	unsigned long dummy = 0;
	VirtualProtect(at, sizeof(patch), old, &dummy);
	FlushInstructionCache(GetCurrentProcess(), at, sizeof(patch));
	std::printf("[golpes] llamada a DmgIns_DecideDamage enganchada en eboot+0x3c9382\n");
	std::fflush(stdout);
	return true;
}
} // namespace Barrido

// (golpes7) Se instala desde RuntimeLinker (como [inmortal]), solo con el eboot.bin de Demon's Souls cargado en 0x900000000.
// (golpes11) Por defecto: la CAZA (solo observa): llamada a DecideDamage 0x3c9382, HitChr 0x3c8a10, ApplyHits 0x3c8450 y
// DmgInsMan_Update 0x3cd2b0. KYTY_GOLPES=1 anade la medicion completa (10 s, CastPrevToCur, BP_CheckForExclude);
// KYTY_GOLPES=0 no instala nada. Cada gancho compara antes sus bytes con los de 01.007.000; si no coinciden no se
// instala y se apunta en el log.
inline void InstallOnce(uint64_t eboot_base) {
	if (eboot_base != RandoMsb::kEbootBase) { std::printf("[golpes] off (eboot en 0x%llx, no en 0x900000000)\n", (unsigned long long)eboot_base); std::fflush(stdout); return; }
	if (!Caza() && !Barrido::ProvocarOn()) { std::printf("[golpes] apagado (KYTY_GOLPES=0)\n"); std::fflush(stdout); return; }
	static std::once_flag once;
	std::call_once(once, [] {
		g_t0.store(NowMs());
		if (On()) {
			RandoMsb::InstallStub(0x3286c0, reinterpret_cast<uint64_t>(&CheckForExclude), "[golpes] contador BP_CheckForExclude");
			RandoMsb::InstallStub(0x3c7340, reinterpret_cast<uint64_t>(&Barrido::Cast), "[golpes] contador DmgIns_CastPrevToCur (ruta vieja)");
		}
		const bool u = RandoMsb::InstallStub(0x3cd2b0, reinterpret_cast<uint64_t>(&Barrido::Upd), "[golpes] DmgInsMan_Update");
		const bool a = RandoMsb::InstallStub(0x3c8450, reinterpret_cast<uint64_t>(&Barrido::Apply), "[golpes] DmgIns_NC_ApplyHits (ruta nueva)");
		const bool h = RandoMsb::InstallStub(0x3c8a10, reinterpret_cast<uint64_t>(&Barrido::HitChr), "[golpes] DmgIns_HitChr");
		const bool ok = Barrido::InstallDecideCall();
		std::printf("[golpes] CAZA %s (solo observa; KYTY_GOLPES=0 la apaga; lineas SIN DANO / SIN TOCAR del jugador, tope 300)%s, medicion completa %s, "
		            "FIX %s, PROVOCAR %s\n",
		            (u && a && h && ok) ? "ENCENDIDA" : "INCOMPLETA (algun gancho no coincide con 01.007.000, ver arriba)",
		            Caza() ? "" : " [KYTY_GOLPES=0: solo PROVOCAR]", On() ? "encendida (KYTY_GOLPES=1)" : "apagada",
		            Barrido::FixPedido() ? "pedido pero SIN EFECTO (Ghidra: +0x670 se vacia cada fotograma)" : "sin efecto",
		            !ok ? "no instalado" : Barrido::ProvocarOn() ? "activo: todo contacto de un atacante con otro personaje se rechaza mientras dure (el arma lo atraviesa)" : "apagado");
		std::fflush(stdout); });
}

} // namespace Golpes
#else
namespace Golpes {
inline void InstallOnce(uint64_t) {}
} // namespace Golpes
#endif
