// Copyright (C) Kyty project contributors. GPL-2.0. (mallas-nativas) Simulacion de local/mallas-nativas.h con un modelo
// de la cache de buffers (tabla de paginas, uniones, epoca de registro) y parcelas del weave en vuelo: el lector/worker
// resuelve por la misma tabla que el hilo GPU. Mutaciones (MUT=1..3) que la prueba debe cazar.
// g++ -std=c++20 -O2 -I src/local tools/mallas-nativas-sim.cpp && ./a.out <MUT: 0 normal, 9 apagado, 1-3 mutaciones> <pasos> <semilla>
// (KYTY_MALLAS_AHORRO) env KYTY_MALLAS_AHORRO=1: retirada en el flip. Mutaciones 4 (retira a mitad de fotograma sin
// mirar el uso), 5 (sin mirar mallas vivas encima), 6 (sin mirar que el buffer sea el creado: borra el que haya en lo).
#include "mallas-nativas.h"
#include <cassert>
#include <random>
#include <set>
#include <cstring>
static int MUT = 0;
constexpr uint64_t PG = 1 << 14;
struct Buf { uint64_t lo, hi; std::vector<uint8_t> data; bool deleted = false; uint64_t used = 0; };
uint64_t sim_tick = 0;
std::vector<Buf> bufs; std::map<uint64_t, int> live; uint64_t unreg_epoch = 0, reg_epoch = 0;
std::vector<uint8_t> guest(64ull << 20);
bool Overlap(uint64_t a, uint64_t b) { auto it = live.lower_bound(a); if (it != live.begin() && bufs[std::prev(it)->second].hi > a) return true; return it != live.end() && it->first < b; }
int Owner(uint64_t a, uint64_t s) { auto it = live.upper_bound(a); if (it == live.begin()) return -1; --it; auto& b = bufs[it->second]; return (a >= b.lo && a + s <= b.hi) ? it->second : -1; }
int Create(uint64_t lo, uint64_t hi) { // CreateBuffer: une lo que solapa
	lo &= ~(PG - 1); hi = (hi + PG - 1) & ~(PG - 1);
	for (bool again = true; again;) { again = false; auto it = live.lower_bound(lo); if (it != live.begin() && bufs[std::prev(it)->second].hi > lo) it = std::prev(it);
		if (it != live.end() && it->first < hi) { auto& o = bufs[it->second]; lo = std::min(lo, o.lo); hi = std::max(hi, o.hi); o.deleted = true; ++unreg_epoch; live.erase(it); again = true; } }
	Buf b{lo, hi, std::vector<uint8_t>(guest.begin() + lo, guest.begin() + hi)}; bufs.push_back(b); live[lo] = bufs.size() - 1; ++reg_epoch; return bufs.size() - 1; }
uint64_t sim_joins = 0;
int Find(uint64_t a, uint64_t s) {
	if (int o = Owner(a, s); o >= 0) return o;
	uint64_t bl, bh, lo, hi; uint32_t n;
	if (MUT != 9 && MallasNativas::Find(a, s, &bl, &bh, &n)) { // (MUT=9: apagado, la referencia)
		auto ov = [&](uint64_t x, uint64_t y) { return MUT == 1 ? false : Overlap(x, y); };
		if (MallasNativas::Decide(PG, a, s, bl, bh, ov, &lo, &hi)) { auto u = unreg_epoch; int id = Create(lo, hi); if (u != unreg_epoch) sim_joins++; MallasNativas::Get().widened++; MallasNativas::MarkWidened(bl, lo, hi); return id; }
	}
	return Create(a, a + s);
}
uint64_t retired_changed = 0, retire_epoch = 0, retired_over_live = 0, retired_recent = 0, retired_n = 0;
// (hilo GPU, colector) El mismo codigo que BufferCache::RunGarbageCollector con el modelo.
void RetireDead(bool ignore_recent) {
	std::vector<MallasNativas::Registry::Dead> dead; MallasNativas::TakeDead(&dead);
	for (auto d : dead) {
		auto it = live.find(d.lo); Buf* b = it != live.end() ? &bufs[it->second] : nullptr; bool lv = b && !b->deleted;
		bool reused = lv && MallasNativas::LiveOverlap(d.lo, d.hi);
		if (MUT == 5) reused = false;
		uint64_t blo = lv ? b->lo : 0, bsz = lv ? b->hi - b->lo : 0; if (MUT == 6 && lv) { blo = d.lo; bsz = d.hi - d.lo; }
		auto v = MallasNativas::DecideRetire(d, lv, blo, bsz, false, lv ? b->used : 0, ignore_recent ? UINT64_MAX / 2 : sim_tick, reused);
		if (v == MallasNativas::Retire::Yes) {
			if (MallasNativas::LiveOverlap(b->lo, b->hi)) retired_over_live++;
			if (b->lo != d.lo || b->hi != d.hi) retired_changed++;
			if (b->used + MallasNativas::RetireIdleTicks > sim_tick) retired_recent++;
			b->deleted = true; ++unreg_epoch; ++retire_epoch; MallasNativas::Get().retired_bytes += b->hi - b->lo; live.erase(it); retired_n++;
		} else if (v == MallasNativas::Retire::Recent) MallasNativas::Requeue(d);
	}
}
int main(int argc, char** argv) {
	MUT = argc > 1 ? atoi(argv[1]) : 0;
	std::mt19937_64 rng(1234 + (argc > 3 ? atoi(argv[3]) : 0));
	struct Mesh { uint64_t v, i; std::vector<MallasNativas::Section> s; };
	std::map<uint64_t, Mesh> meshes; uint64_t next = 1, cursor = PG;
	uint64_t refused_retire = 0; uint64_t diffs = 0, parcels = 0, refused = 0, wrongview = 0, regbad = 0, cases = 0;
	struct Parcel { uint64_t a, s, epoch; int id; uint64_t rep; };
	std::vector<Parcel> inflight; uint64_t mid_frame = 0;
	const int steps = argc > 2 ? atoi(argv[2]) : 20000;
	for (int step = 0; step < steps; step++) {
		int op = rng() % 10;
		if (op < 3 || meshes.empty()) { // alta
			uint64_t vb = cursor + (rng() % 4) * 256, vsz = 256 + rng() % 60000, ib = vb + vsz + (rng() % 2) * 512, isz = 64 + rng() % 20000;
			cursor = (ib + isz + PG * (1 + rng() % 3)) & ~(PG - 1); if (cursor > guest.size() - (1 << 20)) cursor = PG;
			Mesh m{vb, ib, {}}; uint64_t off = 0; int k = 1 + rng() % 6; for (int j = 0; j < k; j++) { uint64_t sz = vsz / k; m.s.push_back({vb + off, sz}); off += sz; }
			m.s.push_back({ib, isz});
			// (El juego solo reutiliza memoria ya liberada: las mallas vivas que pisa el nuevo rango se dan de baja antes.)
			for (auto o = meshes.begin(); o != meshes.end();) {
				uint64_t olo = o->second.v, ohi = o->second.i; for (auto& q : o->second.s) ohi = std::max(ohi, q.base + q.size);
				if (olo < ib + isz && vb < ohi) { if (MUT != 2) MallasNativas::Free(o->first); o = meshes.erase(o); } else ++o;
			}
			for (uint64_t x = vb; x < ib + isz; x++) guest[x] = rng();
			// (memoria reutilizada: la cache la vigila; el modelo marca sucio y resube: aqui se rehace la copia)
			for (auto& [lo, id] : live) { auto& b = bufs[id]; for (uint64_t x = std::max(b.lo, vb); x < std::min(b.hi, ib + isz); x++) b.data[x - b.lo] = guest[x]; }
			auto mesh_id = next++; auto mm = m; if (MUT == 3) for (auto& s : mm.s) s.base = vb; // (BlockEnd con otro bloque mezclado)
			MallasNativas::Build(mesh_id, vb, ib, MUT == 3 ? std::vector<MallasNativas::Section>{{vb, ib + isz - vb}} : m.s);
			meshes[mesh_id] = m;
		} else if (op < 4) { // baja
			auto it = meshes.begin(); std::advance(it, rng() % meshes.size());
			if (MUT != 2) MallasNativas::Free(it->first); meshes.erase(it);
		} else if (op < 8) { // dibujo: hilo GPU resuelve y una parcela del worker resuelve por la tabla
			auto it = meshes.begin(); std::advance(it, rng() % meshes.size()); auto& s = it->second.s[rng() % it->second.s.size()];
			cases++;
			int id = Find(s.base, s.size); auto& b = bufs[id]; b.used = sim_tick;
			if (memcmp(b.data.data() + (s.base - b.lo), guest.data() + s.base, s.size) != 0) diffs++;
			inflight.push_back({s.base, s.size, unreg_epoch, Owner(s.base, s.size), retire_epoch});
			if (MUT == 4 && MallasNativas::Ahorro() && rng() % 4 == 0) { auto u = unreg_epoch; RetireDead(true); if (u != unreg_epoch) mid_frame++; }
		} else { // empalme de parcelas
			for (auto& p : inflight) { parcels++; if (p.epoch != unreg_epoch) { refused++; if (p.rep != retire_epoch) refused_retire++; continue; } if (Owner(p.a, p.s) != p.id) wrongview++; }
			inflight.clear();
			// flip: ninguna parcela en vuelo; el colector retira (KYTY_MALLAS_AHORRO)
			sim_tick++; if (MallasNativas::Ahorro()) { uint64_t before = refused; RetireDead(false); (void)before; }
		}
		// invariante del registro: solo mallas vivas, y ningun bloque cubre datos de otra malla
		if (step % 997 == 0) { std::lock_guard l(MallasNativas::Get().mutex); if (MallasNativas::Get().by_owner.size() != meshes.size()) regbad++;
			for (auto& [st, bl] : MallasNativas::Get().blocks) { auto m = meshes.find(bl.owner); if (m == meshes.end()) { regbad++; continue; } if (st == m->second.v && bl.end > m->second.i && m->second.i > st) regbad++; } }
	}
	printf("MUT=%d casos %llu ensanches %llu uniones-por-ensanche %llu parcelas %llu descartadas %llu (ensanche) que-ven-otra %llu diferencias %llu registro-mal %llu\n", MUT,
	       (unsigned long long)cases, (unsigned long long)MallasNativas::Get().widened.load(), (unsigned long long)sim_joins, (unsigned long long)parcels,
	       (unsigned long long)refused, (unsigned long long)wrongview, (unsigned long long)diffs, (unsigned long long)regbad);
	auto& R = MallasNativas::Get();
	printf("  ahorro=%d retirados %llu (bytes %llu) desconfiadas-por-retirada %llu retirados-sobre-malla-viva %llu retirados-con-uso-reciente %llu a-mitad %llu cambiados %llu\n", (int)MallasNativas::Ahorro(),
	       (unsigned long long)retired_n, (unsigned long long)R.retired_bytes.load(), (unsigned long long)refused_retire, (unsigned long long)retired_over_live, (unsigned long long)retired_recent, (unsigned long long)mid_frame, (unsigned long long)retired_changed);
	bool ok = sim_joins == 0 && wrongview == 0 && diffs == 0 && regbad == 0 && refused_retire == 0 && retired_over_live == 0 && retired_recent == 0 && mid_frame == 0 && retired_changed == 0;
	return ok ? 0 : 1;
}
