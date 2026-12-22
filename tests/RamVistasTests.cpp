// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) local/ram-vistas.h (cuanta RAM cuenta Windows dos veces, por muestreo) y
// RamMargen::LastreTrozos (el lastre de la RAM simulada, a trozos), con el codigo de verdad.
//   g++ -std=c++20 -O2 -I src tests/RamVistasTests.cpp -o /tmp/rv && /tmp/rv [fallo]
// 0 fallos sin error metido; con 1..8 tiene que fallar: 1 el principio del muestreo siempre al inicio de cada rango (sesgo);
//  2 muestras de menos (512); 3 cuenta las que estan en una sola vista; 4 el lote no baja cuando tarda; 5 el trozo no baja; 6 cede sin parar
//  aunque ya haya margen; 7 crece aunque el juego pida la RAM; 8 suelta por el principio del bloque y no por el final.
#include "local/ram-margen.h"
#include "local/ram-vistas.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <random>
static int g_fallo = 0; static long g_mal = 0, g_casos = 0;
static void Mira(bool bien, const char* que) { g_casos++; if (!bien && g_mal++ < 6) std::printf("  mal: %s\n", que); }
constexpr uint64_t M = 1ull << 20;

// --- El muestreo. Memoria del juego de mentira: rangos como los del log (~5800, 10,9 GiB, de 64 KiB a cientos de MiB) y,
// dentro, tramos de paginas dobles en rachas (una textura subida, un monton de la CPU).
static void Muestreo() {
  std::mt19937_64 r(22); double peor = 0, suma2 = 0; int vueltas = 0;
  for (int c = 0; c < 400; ++c) {
    std::vector<RamVistas::Tramo> tr; uint64_t total = 0, dir = 0x800000000ull; const uint64_t meta = (6000 + r() % 5500) * M;
    while (total < meta) { uint64_t t = (1ull << (r() % 9)) * 65536 * (1 + r() % 8); if (r() % 700 == 0) t = (64 + r() % 300) * M; t = std::min(t, meta - total + 65535) & ~65535ull; if (!t) t = 65536;
      tr.push_back({dir, t, 1}); dir += t + (r() % 3) * 65536; total += t; }
    // Dobles: del 0 al 20 %, en rachas de 64 KiB a 8 MiB.
    const double p = (r() % 200) / 1000.0; std::vector<std::vector<std::pair<uint64_t, uint64_t>>> dob(tr.size()); uint64_t dobles = 0, una = 0;
    for (size_t i = 0; i < tr.size(); ++i) for (uint64_t at = 0; at < tr[i].tam;) { uint64_t n = std::min<uint64_t>(tr[i].tam - at, (1 + r() % 128) * 65536);
      const double x = (r() % 100000) / 100000.0; if (x < p) { dob[i].push_back({at, at + n}); dobles += n; } else if (x < p + 0.4) una += n; at += n; }
    for (int k = 0; k < 5; ++k) {
      RamVistas::Vuelta v; auto copia = tr; v.Empieza(std::move(copia), g_fallo == 2 ? 512 : RamVistas::Muestras, r()); size_t t; uint64_t d, n = 0, ult = 0;
      while (v.Siguiente(&t, &d)) { n++; Mira(t < tr.size() && d < tr[t].tam, "muestra fuera de su rango"); const uint64_t abs = tr[t].inicio + d; Mira(abs >= ult, "muestras desordenadas"); ult = abs;
        if (g_fallo == 1) d = 0; bool es = false; for (auto& q: dob[t]) es |= d >= q.first && d < q.second; if (g_fallo == 3 && !es) es = r() % 100 < 40; v.Nota(es); }
      Mira(n == (g_fallo == 2 ? 512 : RamVistas::Muestras), "numero de muestras"); Mira(v.Total() == total, "total");
      const double e = (double(v.Dobles()) - double(dobles)) / M; peor = std::max(peor, std::fabs(e)); suma2 += e * e; vueltas++; Mira(std::fabs(e) < 150, "error de 150 MiB o mas");
    }
  }
  std::printf("muestreo: %d vueltas, error tipico %.0f MiB, peor %.0f MiB\n", vueltas, std::sqrt(suma2 / vueltas), peor);
  RamVistas::Vuelta v; v.Empieza({}, RamVistas::Muestras, 7); size_t t; uint64_t d; Mira(!v.Siguiente(&t, &d) && v.Dobles() == 0, "sin rangos");
  v.Empieza({{0x1000, 4096, 0}}, RamVistas::Muestras, 7); int n = 0; while (v.Siguiente(&t, &d)) { n++; Mira(d < 4096, "un rango minimo"); v.Nota(true); } Mira(n == int(RamVistas::Muestras) && v.Dobles() == 4096, "todo doble");
  // El lote: con una maquina que tarda `x` us por direccion, acaba en lotes de 100 us o menos (o de 1).
  for (int c = 0; c < 20000; ++c) { const double x = 0.05 * (1 + r() % 2000); size_t lote = 16; for (int i = 0; i < 40; ++i) { const auto us = uint64_t(lote * 2 * x); const auto s = RamVistas::LoteSiguiente(lote, us, 16); if (g_fallo != 4) lote = s; Mira(lote >= 1 && lote <= 16, "lote fuera"); }
    Mira(lote == 1 || lote * 2 * x <= 201, "el lote sigue tardando"); }
}

// --- El lastre. Un PC de 64 GB con el juego pidiendo y soltando RAM; cada pagina de 128 KiB apuntada.
struct Pc {
  int64_t libre = 0; uint64_t us = 0, siestas = 0, siguiente = 1ull << 46, por_mib = 60, mayor_us = 0, cuenta = 0; std::map<uint64_t, uint64_t> res; // base -> fin de lo puesto
  std::mt19937_64* r = nullptr; int64_t juego = 0; uint64_t ultimo_dir = 0;
  uint64_t congelado = 0; // (fallo 6: la RAM libre, mirada una sola vez)
  uint64_t Disponible() { return congelado != 0 ? congelado : libre > 0 ? uint64_t(libre) : 0; }
  uint64_t Reserva() { siguiente -= 256 * M; res[siguiente] = siguiente; return siguiente; }
  void Libera(uint64_t b) { Mira(res.count(b) && res[b] == b, "libera un bloque con paginas"); res.erase(b); }
  void Gasta(uint64_t n) { const uint64_t t = std::max<uint64_t>(1, n * por_mib / M); us += t; if (n > 128 * 1024) mayor_us = std::max(mayor_us, t); }
  bool Pon(uint64_t d, uint64_t n) { auto it = std::prev(res.upper_bound(d)); Mira(d == it->second && d + n <= it->first + 256 * M && n != 0 && n <= M, "pone fuera de sitio"); it->second += n; libre -= n; Gasta(n); return true; }
  void Quita(uint64_t d, uint64_t n) { auto it = std::prev(res.upper_bound(d)); if (g_fallo == 8) d = it->first; Mira(d >= it->first && d + n == it->second && n != 0 && n <= M, "quita fuera de sitio"); it->second -= std::min(n, it->second - it->first); libre += n; Gasta(n); }
  uint64_t Us() { return us; }
  void Siesta() { siestas++; us += 1000; libre -= juego; }
  void Cambia(uint64_t, uint64_t, int64_t dif) { cuenta += uint64_t(dif); }
  uint64_t Puesto() const { uint64_t t = 0; for (auto& [b, f]: res) t += f - b; return t; }
};
static void Lastre() {
  std::mt19937_64 r(7); uint64_t peor_urgente = 0;
  for (int c = 0; c < 300; ++c) {
    Pc pc; pc.r = &r; pc.por_mib = 20 + r() % 3000; pc.libre = int64_t((2 + r() % 6) * 1024 * M); RamMargen::LastreTrozos<Pc> t(pc, 256 * M);
    for (int i = 0; i < 40; ++i) { const uint64_t b = pc.Reserva(); pc.res[b] = b + 256 * M; pc.cuenta += 256 * M; t.Entero(b); }
    const RamMargen::LastreCfg l {};
    for (int paso = 0; paso < 60; ++paso) {
      pc.libre += int64_t(r() % 1500 * M) - int64_t(700 * M); pc.juego = 0;
      if (const auto n = RamMargen::BloquesACeder(l, pc.Disponible(), t.Bloques()); n != 0) {
        const auto antes = pc.Disponible(); const auto us0 = pc.us; const uint64_t pide = n * 256 * M; if (g_fallo == 6) pc.congelado = std::max<uint64_t>(antes, 1); const auto h = t.Suelta(pide); pc.congelado = 0;
        Mira(h <= pide, "suelta de mas"); Mira(h == pide || pc.Disponible() >= l.alto || t.Bloques() == 0, "deja de ceder sin margen");
        Mira(pc.Disponible() <= l.alto + 9 * M, "cede mas de lo que hace falta");
        if (antes < 512 * M) peor_urgente = std::max(peor_urgente, pc.us - us0);
      } else if (const auto k = RamMargen::BloquesACrecer(l, pc.Disponible(), t.Bloques(), 60, 1000); k != 0) {
        pc.juego = r() % 3 == 0 ? int64_t(r() % 6 * M) : 0; // (el juego pide mientras crece)
        const bool vigila = g_fallo != 7; const auto h = t.Crece(k * 256 * M, vigila); Mira(h <= k * 256 * M, "crece de mas");
        Mira(pc.Disponible() + 8 * (M + uint64_t(pc.juego)) >= l.alto, "crece quitandole la RAM al juego"); pc.juego = 0;
      }
      Mira(pc.Puesto() == pc.cuenta, "la cuenta no cuadra"); Mira(pc.res.size() == t.Bloques(), "bloques");
      int medias = 0; for (auto& [b, f]: pc.res) medias += f != b + 256 * M; Mira(medias <= 1, "mas de un bloque a medias");
    }
  }
  // El trozo: con una maquina que tarda x us por MiB, tras unos pasos ninguna llamada de mas de 128 KiB pasa de 200 us.
  for (uint64_t x = 10; x < 5000; x += 10) { uint64_t tr = 128 * 1024; for (int i = 0; i < 20; ++i) { const auto s = RamMargen::TrozoSiguiente({}, tr, tr * x / M); if (g_fallo == 5) tr = M; else tr = s; } 
    uint64_t alto = 0; for (int i = 0; i < 20; ++i) { alto = std::max(alto, tr * x / M); if (g_fallo != 5) tr = RamMargen::TrozoSiguiente({}, tr, tr * x / M); } Mira(tr >= 128 * 1024 && tr <= M && (alto <= 400 || tr == 128 * 1024), "trozo lento"); }
  std::printf("lastre: 300 PCs; con menos de 512 MiB libres, ceder tardo como mucho %.0f ms\n", peor_urgente / 1000.0);
}
int main(int argc, char** argv) { g_fallo = argc > 1 ? std::atoi(argv[1]) : 0; Muestreo(); Lastre(); std::printf("fallo %d: %ld casos, %ld mal\n", g_fallo, g_casos, g_mal); return g_mal != 0; }
