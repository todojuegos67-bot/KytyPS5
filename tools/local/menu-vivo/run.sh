#!/usr/bin/env bash
# (menu-22) Pruebas de los ajustes en vivo: normal (millones de cambios), TSan, ASan/UBSan y mutantes (cada fallo metido a
# proposito tiene que saltar). Uso: tools/local/menu-vivo/run.sh [cambios]     (sin GPU; CXX=g++ por defecto)
set -u
aqui=$(cd "$(dirname "$0")" && pwd); src=$(cd "$aqui/../../../src" && pwd)
cxx=${CXX:-g++}; n=${1:-5000000}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
compila() { "$cxx" -std=c++20 -Wall -Wextra -pthread "$@"; }
mal=0
compila -O2 -I "$src" "$aqui/prueba.cpp" -o "$tmp/p" || exit 1
for semilla in 1 2 3; do "$tmp/p" "$n" $semilla || mal=1; done
compila -O1 -g -fsanitize=thread -I "$src" "$aqui/prueba.cpp" -o "$tmp/t" && "$tmp/t" 200000 7 >"$tmp/t.txt" 2>&1 && echo "TSan: limpio" || { cat "$tmp/t.txt" | head -40; mal=1; }
compila -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I "$src" "$aqui/prueba.cpp" -o "$tmp/a" && "$tmp/a" 200000 9 >"$tmp/a.txt" 2>&1 && echo "ASan/UBSan: limpio" || { head -40 "$tmp/a.txt"; mal=1; }
# De extremo a extremo, con el BuildLaunch y el ds-ajuste-vivo.inc de verdad (JSON: nlohmann, de 3rdparty).
json=${JSON:-$src/../3rdparty/nlohmann_json/single_include}
extremo() { "$cxx" -std=c++20 -O1 -w -pthread -include "$aqui/compat.h" -I "$1" -I "$src" -I "$src/local" -I "$src/port" -I "$json" "$src/port/ds-settings.cpp" "$aqui/extremo.cpp" -o "$2" 2>"$tmp/err"; }
if extremo "$src" "$tmp/e"; then
	for semilla in 1 2 3; do "$tmp/e" "${SERIES:-1000}" $semilla lista 2>"$tmp/e.txt" >/dev/null || mal=1; head -1 "$tmp/e.txt" | cut -c1-300; done
	grep '  reinicio:' "$tmp/e.txt" | cut -c1-120
else grep -m5 error "$tmp/err"; echo "extremo.cpp no compila (JSON=<carpeta con nlohmann/json.hpp>)"; mal=1; fi
mutante_e() { # <nombre> <perl>, en ds-ajuste-vivo.inc
	rm -rf "$tmp/me"; mkdir -p "$tmp/me/port"; cp "$src/port/ds-ajuste-vivo.inc" "$tmp/me/port/"; perl -0pi -e "$2" "$tmp/me/port/ds-ajuste-vivo.inc"
	if cmp -s "$tmp/me/port/ds-ajuste-vivo.inc" "$src/port/ds-ajuste-vivo.inc"; then echo "MUTANTE SIN CAMBIO: $1"; mal=1; return; fi
	if ! extremo "$tmp/me" "$tmp/me/e"; then echo "mutante que no compila: $1"; grep -m3 error "$tmp/err"; mal=1; return; fi
	if timeout 100 "$tmp/me/e" 400 5 >/dev/null 2>"$tmp/me/sal"; then echo "MUTANTE VIVO: $1"; mal=1; else echo "mutante cazado: $1  ($(sed 's/.*prueba.cpp//;s/.*extremo.cpp/extremo.cpp/' "$tmp/me/sal" | cut -c1-110 | head -1))"; fi
}
mutante_e "vuelve a lo pedido antes, no a lo ultimo firme" 's/CopiarFg\(&bien, g_firme\);//'
mutante_e "la resolucion que fallo se queda en los ajustes" 's/CopiarTamano\(&bien, g_firme\);//;s/if \(c\.vueltas_tamano <= 4\) Volver\(bien\);//'
mutante_e "un cambio nuevo olvida el anterior sin contestar" 's/c\.espera_fg     = sin_acabar\.espera_fg, c\.pedido = sin_acabar\.pedido;//'
mutante_e "un Modo Souls que vuelve no trae su salida" 's/if \(PonerTamano\(plan, &por_que\) && RS::LiveSizePending\(\)\) g_curso\.espera_tamano = true;//'
mutante_e "no reintenta tras quedarse en lo mas simple" 's/g_reintentos = 5, g_reintento_en = 0;//'
mutante_e "el reescalador no vuelve atras" 's/if \(h\.reescalado != 0\) \{ /if (h.reescalado != 0 \&\& SettingsText(s) == SettingsText(g_edit)) { /'
mutante_e "falta el tope de fps entre las claves vivas" 's/"KYTY_FPS_CAP", //;s/"KYTY_FLIP_FPS", //'
# mutante <nombre> <cabecera> <perl: s{}{}> [flags]
mutante() {
	local nombre=$1 cab=$2 cambio=$3; shift 3
	rm -rf "$tmp/m"; mkdir -p "$tmp/m/local"; cp "$src"/local/{fg-vivo,tamano-vivo,ajuste-vivo}.h "$tmp/m/local/"
	perl -0pi -e "$cambio" "$tmp/m/local/$cab"
	if cmp -s "$tmp/m/local/$cab" "$src/local/$cab"; then echo "MUTANTE SIN CAMBIO: $nombre"; mal=1; return; fi
	if ! compila -O1 "$@" -I "$tmp/m" "$aqui/prueba.cpp" -o "$tmp/m/p" 2>"$tmp/m/err"; then echo "mutante que no compila: $nombre"; head -5 "$tmp/m/err"; mal=1; return; fi
	if timeout 60 "$tmp/m/p" 100000 3 >"$tmp/m/sal" 2>&1; then echo "MUTANTE VIVO: $nombre"; mal=1; else echo "mutante cazado: $nombre  ($(grep -m1 -oE 'FALLO.*|WARNING: Thread.*' "$tmp/m/sal" | cut -c1-110 | sed 's/.*prueba.cpp/prueba.cpp/'))"; fi
}
mutante "no para la FG antes de soltar el swapchain" fg-vivo.h 's/\t\tops\.Parar\(m_activo\);\n//'
mutante "no destruye el swapchain viejo" fg-vivo.h 's/(ops\.Parar\(m_activo\);\n)\t\tops\.DestruirSwapchain\(\);\n/$1/'
mutante "no suelta el motor viejo" fg-vivo.h 's/\t\tops\.Soltar\(m_activo\.motor\);\n//'
mutante "suelta el motor antes que el swapchain" fg-vivo.h 's/ops\.DestruirSwapchain\(\);\n\t\tops\.Soltar\(m_activo\.motor\);/ops.Soltar(m_activo.motor);\n\t\tops.DestruirSwapchain();/'
mutante "un swapchain a medio crear se queda" fg-vivo.h 's/(\t\t\t)ops\.DestruirSwapchain\(\);\n\t\t\tops\.Soltar\(modo\.motor\);/$1ops.Soltar(modo.motor);/'
mutante "un motor que fallo no se suelta" fg-vivo.h 's/\t\t\tops\.Soltar\(modo\.motor\);\n//'
mutante "DLSS-G rehecho sin mirar el VSync" fg-vivo.h 's/ && a\.presentar == b\.presentar//'
mutante "se queda sin swapchain al reanudar" fg-vivo.h 's/m_sin    = false;//'
mutante "da por hecho lo que fallo" fg-vivo.h 's/m_activo = modo;/m_activo = pedido;/'
mutante "no espera a la ventana" fg-vivo.h 's/if \(!ops\.VentanaLista\(\)\) return Resultado::Aplazado;//'
mutante "resolucion a medias si falla" tamano-vivo.h 's/hay\.salida == 0 \|\| Poner\(ops, hay\)/true/'
mutante "un alias nuevo por cambio" tamano-vivo.h 's/\t\tm_alias\.push_back\(a\);\n\t\treturn ops\.Escribir\(tamano, m_alias\.back\(\)\.dos\);/\t\treturn ops.Escribir(tamano, a.dos);/'
mutante "el arranque que falla se da por hecho" tamano-vivo.h 's/hay\.salida == 0 && m_reintentos < ReintentosInicio/false/'
mutante "el arranque se repite para siempre" tamano-vivo.h 's/\+\+m_reintentos;//'
mutante "pierde el fallo" tamano-vivo.h 's/m_fallos\.fetch_add\(1, std::memory_order_release\);//'
mutante "la GPU por detras cuenta como en uso" tamano-vivo.h 's/ultimo_uso > cambio \+ Gracia/ultimo_uso > cambio/'
mutante "en uso solo si es muy reciente" tamano-vivo.h 's/Gracia = 8/Gracia = 80/'
mutante "Publicar no avisa" ajuste-vivo.h 's/if \(distintos != 0\) detalle::g_gen\.fetch_add\(1, std::memory_order_acq_rel\);//'
mutante "Publicar avisa sin cambios" ajuste-vivo.h 's/if \(distintos != 0\) detalle/if (true) detalle/'
mutante "la generacion se lee despues del valor" ajuste-vivo.h 's/const uint64_t gen = Generacion\(\);\n\tif \(cache\.gen\.load\(std::memory_order_acquire\) == gen\) return cache\.valor\.load\(std::memory_order_relaxed\);\n\tconst T         nuevo = f\(\);/if (cache.gen.load(std::memory_order_acquire) == Generacion()) return cache.valor.load(std::memory_order_relaxed);\n\tconst T nuevo = f();\n\tconst uint64_t gen = Generacion();/'
mutante "foto sin cerrojo (TSan)" ajuste-vivo.h 's/(return std::getenv\(clave\); [^\n]*\n)\tstd::lock_guard lock\(detalle::g_mutex\);/$1/' -g -fsanitize=thread
mutante "pedido de resolucion sin cerrojo (TSan)" tamano-vivo.h 's/(uint64_t Pedir\(const Tamano& tamano\) \{\n)\t\tstd::lock_guard lock\(m_mutex\);/$1/' -g -fsanitize=thread
# Con Vulkan de verdad si hay lavapipe (sin tarjeta).
lvp=${LVP:-/usr/share/vulkan/icd.d/lvp_icd.json}; vk=${VK:-$(ls /usr/lib/x86_64-linux-gnu/libvulkan.so.1 2>/dev/null)}
if [ -f "$lvp" ] && [ -n "$vk" ] && compila -O1 -I "$src" -I "$json/../../Vulkan-Headers/include" "$aqui/lavapipe.cpp" -o "$tmp/l" "$vk" 2>"$tmp/err"; then
	VK_ICD_FILENAMES="$lvp" timeout 300 "$tmp/l" "${LVP_CAMBIOS:-600}" || mal=1
else echo "lavapipe: no esta (o no compila); no probado"; fi
[ $mal = 0 ] && echo "TODO BIEN" || echo "HAY FALLOS"
exit $mal
