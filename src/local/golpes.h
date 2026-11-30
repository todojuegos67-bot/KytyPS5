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
#include <mutex>
#include <set>
#include <tuple>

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


// (golpes4) Vigilancia de golpes del arma, solo lectura (KYTY_GOLPES=1). Ghidra 1.07:
//   DmgInsMan_Update(dt) 0x3cd2b0 -> DmgIns_UpdatePrevCur 0x3c6620 (prev +0x620 = cur +0x610) y DmgIns_CastPrevToCur
//   0x3c7340 (rdi = DmgIns; barre prev->cur; pone a 0 y cuenta candidatos +0x720 y golpes +0x728). Por cada personaje
//   candidato llama a DmgIns_HitChr 0x3c8a10 (rdi = DmgIns, rsi = receptor, id = [rsi+8]); esta descarta si el id ya
//   esta en las listas de "ya golpeado" [[DmgIns+0x668]+8] o [[DmgIns+0x670]+8] (nodo: id en +0x10).
// Ganchos de entrada: en la entrada de CastPrevToCur los contadores +0x720/+0x728 son los del barrido anterior de esa
// DmgIns. Sospechoso de atravesar: en ese barrido HitChr se llamo para un personaje que no estaba en las listas y no
// se registro ningun golpe (+0x728 == 0).
namespace Barrido {
// (golpes5) Ghidra: dentro de DmgIns_HitChr (0x3c8a10), en 0x3c935d se llama a FUN_003c3230(atacante, victima, trabajo),
// que decide el daño: con victima ChrIns (tipo 1) devuelve 0 si [v+0x57e] & 0x10000 (no golpeable), si & 0x20000 y
// FUN_00328560(v) == 0, si [v+0xc] != 2 o si [v+0x104] == -1; si no, el calculo del atacante (vtable). Solo si devuelve
// != 0 se envia el golpe (FUN_003ca320 a la DmgIns raiz). Pero en 0x3c93ee el id de la victima se anade SIEMPRE a la
// lista "ya golpeado" [DmgIns+0x670]: un solo fotograma rechazado deja a esa victima sin golpe el resto del ataque.
// KYTY_GOLPES_FIX=1 (apagado): en el siguiente barrido de esa DmgIns se quita ese id de la lista, asi se vuelve a evaluar
// (si sigue invencible se rechaza otra vez; si da golpe queda en la lista y no se repite). El nodo quitado no se libera.
// (golpes8) KYTY_GOLPES_FIX APAGADO por defecto (=1 lo enciende): con c3aeab2 el gancho de 0x3ca320 cerraba el juego (eboot+0x3ca33a).
// (golpes8) Sin gancho en DmgIns_SendHit (0x3ca320): con el, crash en eboot+0x3ca33a (build c3aeab2). Sin esa senal no se
// sabe si DecideDamage acepto el golpe, y reintentar sin saberlo duplicaria golpes: el FIX queda sin efecto hasta tener una
// senal segura del resultado (gancho de salida de 0x3c3230). KYTY_GOLPES_FIX=1 solo lo avisa.
inline bool FixOn() { return false; }
inline bool FixPedido() {
	static const bool on = [] { const char* t = std::getenv("KYTY_GOLPES_FIX"); return t != nullptr && t[0] == '1'; }();
	return on;
}
// (golpes6) KYTY_GOLPES_PROVOCAR=1: reproduce a proposito el fallo. En el primer contacto de cada ataque (DmgIns) con
// una victima que aun no esta en sus listas, la entrada de DmgIns_DecideDamage recibe victima = nullptr (rsi en el hueco
// del stub): la funcion devuelve 0 en su primera comprobacion sin tocar nada mas, y el juego mete a la victima en
// "ya golpeado" (+0x670) como en un rechazo real. Con KYTY_GOLPES_FIX=0 el arma la atraviesa el resto del ataque.
inline bool ProvocarOn() {
	static const bool on = [] { const char* t = std::getenv("KYTY_GOLPES_PROVOCAR"); return t != nullptr && t[0] == '1'; }();
	return on;
}
enum Mot : int { RNoGolpeable, R20000, REstado, R104, RCalculo, RCount };
inline const char* const kMot[RCount] {"no-golpeable(0x10000)", "0x20000(FUN_00328560)", "estado+0xc!=2", "+0x104=-1", "calculo-de-dano"};
inline std::atomic<uint64_t> n_cast {0}, n_cand {0}, n_hit {0}, n_chr {0}, n_l1 {0}, n_l2 {0}, n_eval {0}, n_ok {0}, n_fix {0},
    last_ms {0};
inline std::atomic<uint64_t> n_rej[RCount] {};
inline std::atomic<int>      n_lines {0};
struct Slot {
	uint64_t d;
	int32_t  pend;
	uint64_t prov; // DmgIns ya provocada (KYTY_GOLPES_PROVOCAR)
};
constexpr int kSlots = 512;
inline Slot   g_slot[kSlots] {};
inline Slot&  SlotOf(uint64_t d) { return g_slot[(d >> 4) % kSlots]; }
struct Cur {
	uint64_t d, v;
	int32_t  id, hp, st, x104;
	uint32_t fl;
	bool     eval, ok, prov;
};
// (golpes8) Sin thread_local: un hueco por hilo (LocalPlatform::ThreadId), sin hueco si hay choque.
struct CurT {
	std::atomic<uint32_t> tid;
	Cur                   c;
};
constexpr int kCurs = 128;
inline CurT   g_cur[kCurs] {};
inline Cur    g_cur_dummy {};
inline Cur&   CurOf() {
	const uint32_t tid = LocalPlatform::ThreadId();
	CurT&          e   = g_cur[(tid >> 2) % kCurs];
	uint32_t       v   = e.tid.load(std::memory_order_relaxed);
	if (v == tid) return e.c;
	if (v == 0 && e.tid.compare_exchange_strong(v, tid)) return e.c;
	g_cur_dummy = Cur {};
	return g_cur_dummy; // choque: este hilo no se sigue
}

inline uint64_t FindNode(uint64_t d, uint64_t off, int32_t id, uint64_t* list_out) {
	const uint64_t l = *reinterpret_cast<const uint64_t*>(d + off);
	if (l == 0) return 0;
	const uint64_t head = *reinterpret_cast<const uint64_t*>(l + 8);
	if (head == 0) return 0;
	if (list_out != nullptr) *list_out = l;
	uint64_t n = *reinterpret_cast<const uint64_t*>(head);
	for (int i = 0; n != head && n != 0 && i < 64; i++, n = *reinterpret_cast<const uint64_t*>(n))
		if (*reinterpret_cast<const int32_t*>(n + 0x10) == id) return n;
	return 0;
}

inline int MotOf(const Cur& c) {
	if ((c.fl & 0x10000) != 0) return RNoGolpeable;
	if (c.st != 2) return REstado;
	if ((c.fl & 0x20000) != 0) return R20000;
	if (c.x104 == -1) return R104;
	return RCalculo;
}

inline void Finish() {
	Cur& c = CurOf();
	// (golpes8) Sin la senal de envio solo se sabe que hubo rechazo si se provoco o si las banderas lo obligan.
	if (c.d != 0 && c.eval && (c.prov || MotOf(c) != RCalculo)) {
		const int m = c.prov ? RCalculo : MotOf(c);
		n_rej[m].fetch_add(1, std::memory_order_relaxed);
		Slot& s = SlotOf(c.d);
		s.d    = c.d;
		s.pend = c.id;
		if (On() && n_lines.fetch_add(1) < 100) {
			const uint64_t t0 = g_t0.load();
			const uint64_t t  = t0 != 0 ? (NowMs() - t0) / 1000 : 0;
			std::printf("[golpes] RECHAZADO (y metido en ya-golpeado): DmgIns 0x%llx victima id %d vida %d flags+0x57e 0x%x estado+0xc %d "
			            "+0x104 %d motivo %s%s%s, a los %llu min %02llu s\n",
			            (unsigned long long)c.d, c.id, c.hp, c.fl, c.st, c.x104, c.prov ? "" : kMot[m],
			            c.prov ? "PROVOCADO " : "", (!c.prov && m == RCalculo && c.hp > 0) ? " <- SOSPECHOSO de atravesar" : "", (unsigned long long)(t / 60),
			            (unsigned long long)(t % 60));
			std::fflush(stdout);
		}
	}
	c = Cur {};
}

inline void Report() {
	const uint64_t now  = NowMs();
	uint64_t       last = last_ms.load(std::memory_order_relaxed);
	if (last == 0) { last_ms.compare_exchange_strong(last, now); return; }
	if (now - last < 10000 || !last_ms.compare_exchange_strong(last, now)) return;
	const uint64_t c = n_cast.exchange(0), ca = n_cand.exchange(0), h = n_hit.exchange(0), ch = n_chr.exchange(0),
	               l1 = n_l1.exchange(0), l2 = n_l2.exchange(0), ev = n_eval.exchange(0), ok = n_ok.exchange(0), fx = n_fix.exchange(0);
	uint64_t r[RCount];
	for (int i = 0; i < RCount; i++) r[i] = n_rej[i].exchange(0);
	if (c == 0 || !On()) return;
	std::printf("[golpes] 10 s: barridos=%llu candidatos=%llu golpes=%llu | a personaje=%llu ya-golpeado lista1=%llu lista2=%llu | "
	            "evaluados=%llu aplicados=%llu | rechazados: no-golpeable=%llu 0x20000=%llu estado=%llu 104=%llu calculo=%llu | "
	            "reintentos FIX=%llu\n",
	            (unsigned long long)c, (unsigned long long)ca, (unsigned long long)h, (unsigned long long)ch, (unsigned long long)l1,
	            (unsigned long long)l2, (unsigned long long)ev, (unsigned long long)ok, (unsigned long long)r[0],
	            (unsigned long long)r[1], (unsigned long long)r[2], (unsigned long long)r[3], (unsigned long long)r[4],
	            (unsigned long long)fx);
	std::fflush(stdout);
}

__attribute__((sysv_abi, noinline)) inline void Cast(uint64_t d, uint64_t, uint64_t, uint64_t, uint64_t) {
	Finish();
	if (d != 0) {
		n_cast.fetch_add(1, std::memory_order_relaxed);
		n_cand.fetch_add(*reinterpret_cast<const uint32_t*>(d + 0x720), std::memory_order_relaxed);
		n_hit.fetch_add(*reinterpret_cast<const uint32_t*>(d + 0x728), std::memory_order_relaxed);
		Slot& s = SlotOf(d);
		if (s.d == d && s.pend != -1 && s.pend != 0 && FixOn()) {
			uint64_t       l = 0;
			const uint64_t n = FindNode(d, 0x670, s.pend, &l);
			if (n != 0) { // desenlazar: nodo {next, prev, id}; tamano en [lista+0x10]
				const uint64_t nx = *reinterpret_cast<const uint64_t*>(n);
				const uint64_t pv = *reinterpret_cast<const uint64_t*>(n + 8);
				*reinterpret_cast<uint64_t*>(pv)     = nx;
				*reinterpret_cast<uint64_t*>(nx + 8) = pv;
				*reinterpret_cast<uint64_t*>(l + 0x10) -= 1;
				n_fix.fetch_add(1, std::memory_order_relaxed);
			}
		}
		if (s.d == d) s.pend = -1;
	}
	Report();
}

__attribute__((sysv_abi, noinline)) inline void HitChr(uint64_t d, uint64_t tgt, uint64_t, uint64_t, uint64_t) {
	Finish();
	if (d == 0 || tgt == 0) return;
	n_chr.fetch_add(1, std::memory_order_relaxed);
	const int32_t id = *reinterpret_cast<const int32_t*>(tgt + 8);
	bool listed = false;
	if (id != -1) {
		if (FindNode(d, 0x668, id, nullptr) != 0) { n_l1.fetch_add(1, std::memory_order_relaxed); listed = true; }
		else if (FindNode(d, 0x670, id, nullptr) != 0) { n_l2.fetch_add(1, std::memory_order_relaxed); listed = true; }
	}
	bool prov_now = false;
	if (ProvocarOn() && !listed && id != -1) {
		Slot& s = SlotOf(d);
		if (s.prov != d) { s.prov = d; prov_now = true; }
	}
	Cur& c = CurOf();
	c.d  = d;
	c.v  = tgt;
	c.id = id;
	c.prov = prov_now;
}

// FUN_003c3230(atacante rdi, victima rsi, trabajo rdx): estado de la victima antes de decidir.
__attribute__((sysv_abi, noinline)) inline void Decide(uint64_t, uint64_t v, uint64_t, uint64_t, uint64_t hole) {
	Cur& c = CurOf();
	if (c.d == 0 || v == 0 || v != c.v) return;
	// hueco del stub: fxsave 512, luego r11 r10 r9 r8 rdi rsi rdx rcx flags -> rsi en +0x228
	if (c.prov) *reinterpret_cast<uint64_t*>(hole + 0x228) = 0;
	n_eval.fetch_add(1, std::memory_order_relaxed);
	c.eval = true;
	c.hp   = *reinterpret_cast<const int32_t*>(v + 0x710);
	c.fl   = *reinterpret_cast<const uint32_t*>(v + 0x57e);
	c.st   = *reinterpret_cast<const int32_t*>(v + 0xc);
	c.x104 = *reinterpret_cast<const int32_t*>(v + 0x104);
}

// FUN_003ca320: envio del golpe aceptado.
__attribute__((sysv_abi, noinline)) inline void Sent(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) {
	Cur& c = CurOf();
	if (c.d != 0 && c.eval && !c.ok) { c.ok = true; n_ok.fetch_add(1, std::memory_order_relaxed); }
}
} // namespace Barrido

// (golpes7) Se instala desde RuntimeLinker (como [inmortal]), solo con el eboot.bin de Demon's Souls cargado en 0x900000000.
inline void InstallOnce(uint64_t eboot_base) {
	if (eboot_base != RandoMsb::kEbootBase) { std::printf("[golpes] off (eboot en 0x%llx, no en 0x900000000)\n", (unsigned long long)eboot_base); std::fflush(stdout); return; }
	if (!On() && !Barrido::FixOn() && !Barrido::ProvocarOn()) { std::printf("[golpes] FIX apagado (KYTY_GOLPES_FIX=0), PROVOCAR apagado\n"); std::fflush(stdout); return; }
	static std::once_flag once;
	std::call_once(once, [] {
		g_t0.store(NowMs());
		if (On()) RandoMsb::InstallStub(0x3286c0, reinterpret_cast<uint64_t>(&CheckForExclude), "[golpes] contador BP_CheckForExclude");
		RandoMsb::InstallStub(0x3c7340, reinterpret_cast<uint64_t>(&Barrido::Cast), "[golpes] barrido DmgIns_CastPrevToCur");
		RandoMsb::InstallStub(0x3c8a10, reinterpret_cast<uint64_t>(&Barrido::HitChr), "[golpes] DmgIns_HitChr");
		static const uint8_t p_dec[15] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x20};
		RandoMsb::InstallStubBytes(0x3c3230, reinterpret_cast<uint64_t>(&Barrido::Decide), "[golpes] decision de dano FUN_003c3230", p_dec, sizeof(p_dec));
		std::printf("[golpes] FIX %s (KYTY_GOLPES_FIX=0 lo apaga), PROVOCAR %s\n", Barrido::FixPedido() ? "pedido pero sin efecto (falta una senal segura de si el golpe se acepto)" : "apagado",
		            Barrido::ProvocarOn() ? "activo: el primer contacto de cada ataque se rechaza a proposito" : "apagado");
		std::fflush(stdout); });
}

} // namespace Golpes
#else
namespace Golpes {
inline void InstallOnce(uint64_t) {}
} // namespace Golpes
#endif
