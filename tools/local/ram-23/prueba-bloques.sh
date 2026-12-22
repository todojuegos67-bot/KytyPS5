#!/usr/bin/env bash
# (ram-23) tests/BloquesLibresTests.cpp: sin errores (ASan y UBSan), y con cada error metido a proposito tiene que fallar.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/../../.."; W="${1:-$(mktemp -d)}"; mkdir -p "$W/m/local"; H=src/local/bloques-libres.h; T=tests/BloquesLibresTests.cpp
g++ -std=c++20 -O2 -fsanitize=undefined,address -I src $T -o "$W/b" && "$W/b"
caza() { if "$W/b" > "$W/b.txt"; then echo "NO CAZADO: $1"; exit 1; else echo "cazado: $1 ($(tail -1 "$W/b.txt"))"; fi; }
for n in 1 2 3; do g++ -std=c++20 -O2 -DFALLO=$n -I src $T -o "$W/b"; caza "bucle $n"; done
muta() { # nombre, expresion de sed
	sed "$2" $H > "$W/m/local/bloques-libres.h"; cmp -s $H "$W/m/local/bloques-libres.h" && { echo "no muta: $1"; exit 1; }
	g++ -std=c++20 -O2 -I "$W/m" $T -o "$W/b"; caza "$1"
}
muta "no se apaga aunque vuelva todo" 's/m_vuelto \* 4 >= m_pronto) m_pronto_no = true/m_vuelto * 4 > m_pronto * 99) m_pronto_no = true/'
muta "juntado con el vecino cuenta como vuelto" 's/if (!Cubierto(clave.first, clave.second)) //'
muta "la edad con poca RAM, 3 pasadas" 's/EdadPresion  = 5;/EdadPresion  = 3;/'
muta "nada tiene en cuenta el tamano del bloque" 's/const auto clave = std::make_pair(b.dir, b.tam);/const auto clave = std::make_pair(b.dir, uint64_t {1});/'
muta "se da por devuelto con un trozo de menos" 's/if (v.hecho >= m_libres\[i\].tam) v.dado/if (v.hecho + 65536 >= m_libres[i].tam) v.dado/'
muta "el orden al reves con lentos" 's/return m_de\[b\]->lento;/return m_de[a]->lento;/'
muta "aprieta sin dato de RAM" 's/if (queda == 0) return false;/if (queda == 0) return true;/'
echo "todos los errores, cazados"
