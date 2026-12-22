// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) Lo puro de src/local/memoria-ahorro.h y las clases nuevas de ram-emulador.h.
//   g++ -std=c++20 -O1 -fsanitize=address,undefined -I src tests/MemoriaAhorroTests.cpp -o /tmp/ma && /tmp/ma [fallo]
// 0 fallos sin error metido; con fallo 1..9 tiene que fallar:
//  1 el limite de la cache no se dobla (empezaria de cero cada pocas sesiones); 2 se aplica tambien con 32 GB; 3 y sin almacen;
//  4 el destile suelta uno usado hace poco; 5 baja de 64 MiB guardados; 6 la textura se mide sin sus mips; 7 un anillo pequeno
//  que sobrescribe lo que la GPU aun lee; 8 el pequeno acepta mas de medio anillo; 9 el bufer de copias de 16 MiB (a 4K, dos trozos).
#include "local/memoria-ahorro.h"
#include "local/ram-emulador.h"
#include <cstdio>
#include <deque>
#include <random>
#include <vector>
using namespace MemoriaAhorro;
static int g_fallo = 0;
static long g_mal = 0, g_casos = 0;
static void Mira(bool bien, const char* que) { g_casos++; if (!bien && g_mal++ < 5) std::printf("  mal: %s\n", que); }

static uint64_t Limite(uint64_t antes, uint64_t ram, bool alm, uint64_t base, uint32_t v) {
  if (g_fallo == 1) v = 0; if (g_fallo == 2 && ram >= (20ull << 30)) ram = 16ull << 30; if (g_fallo == 3) alm = true;
  return LimiteCache(antes, ram, alm, base, v);
}
static bool Sobra(uint64_t g, uint64_t c, uint64_t a, uint64_t u, uint64_t o) {
  if (g_fallo == 4) u = 0; if (g_fallo == 5) g += 64 * MiB; return DestileSobra(g, c, a, u, o);
}
// Un anillo como StreamBuffer (posicion, vuelta al principio, marcas por tick), sin esperas (TryCopy).
struct AnilloSim {
  uint64_t tam, pos = 0; struct M { uint64_t b, e, tick; }; std::deque<M> vivas;
  bool Copia(uint64_t n, uint64_t tick, uint64_t hecho) {
    while (!vivas.empty() && vivas.front().tick <= hecho) vivas.pop_front();
    if (n > tam) return false;
    uint64_t p = (pos + 15) & ~15ull; if (p > tam - n) p = 0;
    if (g_fallo != 7) for (auto& m: vivas) if (p < m.e && m.b < p + n) return false;
    for (auto& m: vivas) Mira(!(p < m.e && m.b < p + n), "el anillo pisa lo que la GPU aun lee");
    vivas.push_back({p, p + n, tick}); pos = p + n; return true;
  }
};
int main(int argc, char** argv) {
  g_fallo = argc > 1 ? std::atoi(argv[1]) : 0; std::mt19937_64 r(22);
  // Numeros de entorno.
  Mira(Numero(nullptr, 8, 1, 64) == 8 && Numero("", 8, 1, 64) == 8 && Numero("0", 8, 1, 64) == 0 && Numero("16", 8, 1, 64) == 16 &&
       Numero("999", 8, 1, 64) == 64 && Numero("-3", 8, 1, 64) == 8 && Numero("8x", 5, 1, 64) == 5 && Numero("2", 8, 4, 64) == 4, "Numero");
  Mira(FlujoBytes() == 0 && CopiaBytes() == 0 && TexturaBloque() == 0 && BloqueVideo(nullptr, 64 * MiB, 6451 * MiB) == 64 * MiB && BloqueVideo(nullptr, 64 * MiB, 10000 * MiB) == 64 * MiB && BloqueVideo(nullptr, 64 * MiB, 15000 * MiB) == 64 * MiB && BloqueVideo("0", 64 * MiB, 15000 * MiB) == 64 * MiB &&
       BloqueVideo("0", 64 * MiB, 6451 * MiB) == 64 * MiB && BloqueVideo("16", 64 * MiB, 6451 * MiB) == 16 * MiB && BloqueVideo("128", 64 * MiB, 6451 * MiB) == 64 * MiB && CacheDriver() == 0 && CuboGemela() == 1800 && DestileOcioMs() == 0, "por defecto");
  // (4) Sesiones: la cache crece hasta lo que el PC necesita; cuantas veces empieza de cero.
  for (int c = 0; c < 200000; ++c) {
    const uint64_t antes = 256 * MiB, base = 64 * MiB, ram = (r() % 40 + 4) << 30; const bool alm = r() % 4 != 0;
    const uint64_t necesita = r() % 400 * MiB, montones = r() % 30 * MiB; // lo que pide cada sesion y lo que se amontona
    uint64_t tam = r() % 256 * MiB; uint32_t veces = 0, ceros = 0, ceros_antes = 0; uint64_t tam_antes = tam;
    for (int s = 0; s < 40; ++s) {
      const uint64_t lim = Limite(antes, ram, alm, base, veces);
      Mira(lim <= antes && (base == 0 || lim >= std::min(base, antes)), "limite fuera de rango");
      if (!alm || ram >= (20ull << 30)) Mira(lim == antes, "no toca a este PC");
      if (tam > lim) { tam = 0; veces++; ceros++; }
      if (tam_antes > antes) { tam_antes = 0; ceros_antes++; }
      tam = std::max(tam, necesita) + montones / 8; tam_antes = std::max(tam_antes, necesita) + montones / 8;
    }
    // (Como mucho dos veces mas que con el limite de antes: 64 y 128.)
    Mira(ceros <= ceros_antes + 2, "empieza de cero demasiadas veces");
    if (necesita <= 60 * MiB && montones == 0) Mira(ceros <= 1, "una que cabe empieza de cero mas de una vez");
  }
  Mira(Limite(256 * MiB, 16ull << 30, true, 0, 0) == 256 * MiB, "KYTY_CACHE_DRIVER_MB=0 como antes");
  // (6)
  for (int c = 0; c < 500000; ++c) {
    const uint64_t ahora = 1000000 + r() % 1000000, uso = ahora - r() % 60000, ocio = r() % 3 == 0 ? 0 : (r() % 60) * 1000, cap = (1ull << (r() % 11)) * MiB / 16;
    const uint64_t g = cap + r() % 256 * MiB / 2;
    if (Sobra(g, cap, ahora, uso, ocio)) Mira(ocio != 0 && ahora - uso >= ocio && g - cap >= 64 * MiB, "el destile suelta de mas");
    else Mira(ocio == 0 || ahora - uso < ocio || g - cap < 64 * MiB, "el destile no suelta");
  }
  // (3) Bytes de una comprimida: nunca menos que sus niveles; una que va al pool cabe en su bloque.
  for (int c = 0; c < 200000; ++c) {
    const uint32_t w = 1u << (r() % 14), h = 1u << (r() % 14), n = 1 + r() % 14, l = 1 + r() % 6, b = r() % 2 ? 8 : 16;
    uint64_t ref = 0; for (uint32_t i = 0; i < n; ++i) ref += uint64_t((std::max(w >> i, 1u) + 3) / 4) * ((std::max(h >> i, 1u) + 3) / 4) * b * l;
    const uint64_t m = BytesComprimida(w, h, 1, g_fallo == 6 ? 1 : n, l, b);
    Mira(m >= ref && m <= ref + ref / 8 + 1, "bytes de la comprimida");
    if (!MemoriaPropia(m, 16 * MiB)) Mira(ref <= 8 * MiB, "no cabe en su bloque");
  }
  // (1) El anillo pequeno y el de siempre: nada pisado, nada perdido, y lo que no cabe va al grande.
  for (int s = 0; s < 300; ++s) {
    AnilloSim chico {8 * MiB}; uint64_t tick = 1, hecho = 0, grande = 0;
    for (int i = 0; i < 4000; ++i) {
      const uint64_t n = r() % 50 == 0 ? r() % (12 * MiB) + 1 : r() % 60000 + 1;
      const bool cabe = g_fallo == 8 ? n <= 8 * MiB : FlujoPequeno(n, 8 * MiB);
      Mira(!cabe || n <= 4 * MiB, "mas de medio anillo al pequeno");
      if (!cabe || !chico.Copia(n, tick, hecho)) grande++;
      if (r() % 20 == 0) tick++; if (tick > hecho + 3 && r() % 3 == 0) hecho = tick - 3;
    }
    Mira(grande > 0, "nunca usa el grande");
  }
  Mira(!FlujoPequeno(1, 0), "KYTY_FLUJO_MB=0 como antes");
  // (2) Trozos de CopyImageWithBuffer (CopyRows: filas enteras que caben): hasta 4K a 4 bytes, uno, como con 128 MiB.
  const auto filas = [](uint64_t fila, uint64_t alto, uint64_t buf) { return std::min(alto, buf / fila); };
  const uint64_t buf = g_fallo == 9 ? 16 * MiB : CopiaBytes() != 0 ? CopiaBytes() : 128 * MiB; // (0: el de siempre, CopyRing)
  for (uint64_t w = 64; w <= 3840; w += 64) for (uint64_t h = 36; h <= 2160; h += 36) for (uint64_t b: {1, 2, 4}) {
    Mira(filas(w * b, h, buf) == h && filas(w * b, h, 128 * MiB) == h, "hasta 4K, un trozo como antes");
  }
  for (uint64_t w: {3840, 8192, 16384}) for (uint64_t h: {2160, 8192, 16384}) for (uint64_t b: {4, 8, 16}) {
    uint64_t hechas = 0; const uint64_t f = filas(w * b, h, buf); Mira(f != 0, "ninguna fila cabe");
    while (f != 0 && hechas < h) hechas += std::min(f, h - hechas); Mira(hechas == h, "faltan filas");
  }
  // Clases de [ram-emulador].
  using namespace RamEmulador;
  Mira(ClaseDe(64 * MiB, true, true) == ClAnillosVideo && ClaseDe(64 * MiB, true) == ClAnillos && ClaseDe(2 * MiB, false, false) == ClMedianas, "ClaseDe");
  Mira(TipoDe(0x04, 0xFFEEFFEE) == TiMonton && TipoDe(0x04, 0xDDEEDDEE) == TiMonton && TipoDe(0x404, 0xFFEEFFEE) == TiGpu && TipoDe(0x40, 0) == TiCodigo &&
       TipoDe(0x04, 0) == TiResto && TipoDe(0, 0) == TiResto, "TipoDe");
  std::printf("fallo %d: %ld casos, %ld mal\n", g_fallo, g_casos, g_mal);
  return g_mal != 0;
}
