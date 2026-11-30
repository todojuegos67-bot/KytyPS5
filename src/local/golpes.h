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

namespace Golpes {

inline bool On() {
	static const bool on = [] {
		const char* t = std::getenv("KYTY_GOLPES"); // (golpes3) apagado por defecto (gancho en el codigo del juego); =1 lo enciende
		return t != nullptr && t[0] == '1';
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
// (golpes10) KYTY_GOLPES_PROVOCAR=1: reproduce el sintoma de verdad. Un "contacto" es cada atacante (puntero) contra un
// personaje victima (id) que no es el mismo; empieza con su primer fotograma de contacto y termina tras 400 ms sin
// contacto. Durante el contacto TODAS las decisiones de ese par (de cualquier DmgIns del ataque) reciben victima nula:
// DecideDamage devuelve 0 en su primera comprobacion, sin efectos, y nunca se llega a SendHit, asi que la victima no
// entra en +0x668 y el arma la atraviesa entera, aunque se solapen varios fotogramas o varias DmgIns.
inline bool ProvocarOn() {
	static const bool on = [] { const char* t = std::getenv("KYTY_GOLPES_PROVOCAR"); return t != nullptr && t[0] == '1'; }();
	return on;
}
enum Mot : int { RNoGolpeable, R20000, REstado, R104, RCalculo, RCount };
inline const char* const kMot[RCount] {"no-golpeable(0x10000)", "0x20000-y-no-muerto", "estado+0xc!=2", "+0x104=-1", "calculo-del-atacante"};
enum Cnt : int { CUpd, CUpdNueva, CCast, CApply, CHitChr, CL1, CL2, CDec, COk, CRej, CRejChr, CProv, CEpi, CEpiOk, CEpiSin, CEpiProv, CCount };
inline std::atomic<uint64_t> g_c[CCount] {};
inline std::atomic<uint64_t> g_rej[RCount] {};
inline std::atomic<uint64_t> last_ms {0};
inline std::atomic<int>      n_lines {0};
inline void Inc(int i) { g_c[i].fetch_add(1, std::memory_order_relaxed); }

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
	            "(a otro personaje %llu: no-golpeable=%llu 0x20000=%llu estado=%llu 104=%llu calculo=%llu) | PROVOCADOS=%llu | "
	            "contactos atacante->personaje terminados=%llu con-dano=%llu SIN-DANO=%llu (provocados %llu)\n",
	            (unsigned long long)v[CUpd], (unsigned long long)v[CUpdNueva], (unsigned long long)v[CCast], (unsigned long long)v[CApply],
	            (unsigned long long)v[CHitChr], (unsigned long long)v[CL1], (unsigned long long)v[CL2], (unsigned long long)v[CDec],
	            (unsigned long long)v[COk], (unsigned long long)v[CRej], (unsigned long long)v[CRejChr], (unsigned long long)r[0],
	            (unsigned long long)r[1], (unsigned long long)r[2], (unsigned long long)r[3], (unsigned long long)r[4],
	            (unsigned long long)v[CProv], (unsigned long long)v[CEpi], (unsigned long long)v[CEpiOk], (unsigned long long)v[CEpiSin],
	            (unsigned long long)v[CEpiProv]);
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

// (golpes10) Contactos atacante -> personaje: cuantos fotogramas decididos, aceptados y motivos.
struct Epi {
	uint64_t atk;
	int32_t  aid, vid;
	uint64_t t0, tl;
	uint32_t dec, ok, prov;
	uint32_t rej[RCount];
	int32_t  hp0, hp1;
};
constexpr int kEpi = 64;
inline Epi        g_epi[kEpi] {};
inline std::mutex& EpiMutex() { static std::mutex m; return m; }

inline void EpiClose(Epi& e) { // con EpiMutex
	Inc(CEpi);
	if (e.ok != 0) Inc(CEpiOk);
	else {
		Inc(CEpiSin);
		if (e.prov != 0) Inc(CEpiProv);
		if (On() && n_lines.fetch_add(1) < 300) {
			const uint64_t g0 = g_t0.load();
			const uint64_t t  = g0 != 0 ? (e.t0 - g0) / 1000 : 0;
			std::printf("[golpes] SIN DANO%s: atacante id %d -> victima id %d (vida %d -> %d), %u fotogramas de contacto en %llu ms, "
			            "aceptados 0, rechazos: no-golpeable=%u 0x20000=%u estado=%u 104=%u calculo=%u provocados=%u, a los %llu min %02llu s\n",
			            e.prov != 0 ? " (PROVOCADO)" : "", e.aid, e.vid, e.hp0, e.hp1, e.dec, (unsigned long long)(e.tl - e.t0), e.rej[0],
			            e.rej[1], e.rej[2], e.rej[3], e.rej[4], e.prov, (unsigned long long)(t / 60), (unsigned long long)(t % 60));
			std::fflush(stdout);
		}
	}
	e = Epi {};
}
inline void EpiSweep(uint64_t now) {
	std::lock_guard<std::mutex> lock(EpiMutex());
	for (auto& e : g_epi)
		if (e.atk != 0 && now - e.tl > 400) EpiClose(e);
}
inline Epi* EpiFind(uint64_t atk, int32_t vid, uint64_t now, bool make) { // con EpiMutex
	Epi* freep = nullptr;
	for (auto& e : g_epi) {
		if (e.atk == atk && e.vid == vid) {
			if (now - e.tl > 400) { EpiClose(e); freep = &e; break; }
			return &e;
		}
		if (e.atk == 0 && freep == nullptr) freep = &e;
	}
	if (!make) return nullptr;
	if (freep == nullptr) { // lleno: se cierra el mas viejo
		freep = &g_epi[0];
		for (auto& e : g_epi) if (e.tl < freep->tl) freep = &e;
		EpiClose(*freep);
	}
	return freep;
}

// Entradas (solo cuentan): DmgInsMan_Update, CastPrevToCur, ApplyHits, HitChr.
__attribute__((sysv_abi, noinline)) inline void Upd(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) {
	Inc(CUpd);
	const uint64_t p = *reinterpret_cast<const uint64_t*>(RandoMsb::kEbootBase + 0x27de288);
	if (p >= 0x10000ull && p < 0x0000800000000000ull && *reinterpret_cast<const uint8_t*>(p) != 0) Inc(CUpdNueva);
	EpiSweep(NowMs());
	Report();
}
__attribute__((sysv_abi, noinline)) inline void Cast(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) { Inc(CCast); }
__attribute__((sysv_abi, noinline)) inline void Apply(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) { Inc(CApply); }
__attribute__((sysv_abi, noinline)) inline void HitChr(uint64_t d, uint64_t tgt, uint64_t, uint64_t, uint64_t) {
	Inc(CHitChr);
	if (d == 0 || tgt == 0) return;
	const int32_t id = *reinterpret_cast<const int32_t*>(tgt + 8);
	if (id == -1) return;
	if (ListHas(d, 0x668, id)) Inc(CL1);
	else if (ListHas(d, 0x670, id)) Inc(CL2);
}

// Codigo de Pre: bit 0 provocar, bit 1 victima ChrIns (otra que el atacante) con atacante 1..4, bits 8..15 motivo
// (las comprobaciones de DecideDamage, lecturas puras de los mismos campos).
__attribute__((sysv_abi, noinline)) inline uint64_t Pre(uint64_t atk, uint64_t v, uint64_t, uint64_t vtype, uint64_t atype) {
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
		const uint64_t now = NowMs();
		std::lock_guard<std::mutex> lock(EpiMutex());
		Epi* e = EpiFind(atk, vid, now, true);
		if (e->atk == 0) {
			*e     = Epi {};
			e->atk = atk;
			e->aid = at == 1 ? *reinterpret_cast<const int32_t*>(atk + 8) : -1;
			e->vid = vid;
			e->t0  = now;
			e->hp0 = *reinterpret_cast<const int32_t*>(v + 0x710);
		}
		e->tl  = now;
		e->hp1 = *reinterpret_cast<const int32_t*>(v + 0x710);
		e->dec++;
		if (ProvocarOn()) {
			code |= 1;
			e->prov++;
			Inc(CProv);
		}
	}
	Report();
	return code;
}

// Devuelve 1 = aceptado (sigue en 0x3c9392), 0 = rechazado como el juego (0x3c93ee). (2 = saltar a 0x3c9494 queda en el
// trozo pero no se usa: con +0x670 vaciada cada fotograma no hace falta.)
__attribute__((sysv_abi, noinline)) inline uint64_t Post(uint64_t d, uint64_t result, uint64_t code, uint64_t v, uint64_t atk) {
	const bool ok = (result & 0xff) != 0;
	Inc(ok ? COk : CRej);
	if ((code & 2) == 0) return ok ? 1 : 0; // no es otro personaje: como el juego
	const int  m   = static_cast<int>((code >> 8) & 0xff) < RCount ? static_cast<int>((code >> 8) & 0xff) : RCalculo;
	const bool pro = (code & 1) != 0;
	{
		std::lock_guard<std::mutex> lock(EpiMutex());
		Epi* e = EpiFind(atk, *reinterpret_cast<const int32_t*>(v + 8), NowMs(), false);
		if (e != nullptr) {
			if (ok) e->ok++;
			else if (!pro) e->rej[m]++;
		}
	}
	if (!ok) {
		Inc(CRejChr);
		if (!pro) g_rej[m].fetch_add(1, std::memory_order_relaxed);
	}
	(void)d;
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
// (golpes10) Sin KYTY_GOLPES ni KYTY_GOLPES_PROVOCAR no se instala nada (el juego tal cual); KYTY_GOLPES_FIX ya no hace nada.
inline void InstallOnce(uint64_t eboot_base) {
	if (eboot_base != RandoMsb::kEbootBase) { std::printf("[golpes] off (eboot en 0x%llx, no en 0x900000000)\n", (unsigned long long)eboot_base); std::fflush(stdout); return; }
	if (!On() && !Barrido::ProvocarOn()) { std::printf("[golpes] apagado (KYTY_GOLPES=1 mide, KYTY_GOLPES_PROVOCAR=1 provoca)\n"); std::fflush(stdout); return; }
	static std::once_flag once;
	std::call_once(once, [] {
		g_t0.store(NowMs());
		if (On()) {
			RandoMsb::InstallStub(0x3286c0, reinterpret_cast<uint64_t>(&CheckForExclude), "[golpes] contador BP_CheckForExclude");
			RandoMsb::InstallStub(0x3cd2b0, reinterpret_cast<uint64_t>(&Barrido::Upd), "[golpes] contador DmgInsMan_Update");
			RandoMsb::InstallStub(0x3c7340, reinterpret_cast<uint64_t>(&Barrido::Cast), "[golpes] contador DmgIns_CastPrevToCur (ruta vieja)");
			RandoMsb::InstallStub(0x3c8450, reinterpret_cast<uint64_t>(&Barrido::Apply), "[golpes] contador DmgIns_NC_ApplyHits (ruta nueva)");
			RandoMsb::InstallStub(0x3c8a10, reinterpret_cast<uint64_t>(&Barrido::HitChr), "[golpes] contador DmgIns_HitChr");
		}
		const bool ok = Barrido::InstallDecideCall();
		std::printf("[golpes] FIX %s, PROVOCAR %s\n",
		            !ok ? "no instalado" : Barrido::FixPedido() ? "pedido pero SIN EFECTO (Ghidra: +0x670 se vacia cada fotograma; un rechazo no bloquea el ataque)" : "sin efecto",
		            !ok ? "no instalado" : Barrido::ProvocarOn() ? "activo: todo contacto de un atacante con otro personaje se rechaza mientras dure (el arma lo atraviesa)" : "apagado");
		std::fflush(stdout); });
}

} // namespace Golpes
#else
namespace Golpes {
inline void InstallOnce(uint64_t) {}
} // namespace Golpes
#endif
