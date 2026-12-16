#!/usr/bin/env python3
# (traslado weave parte 1, tr-tabla) Con KYTY_WEAVE=0 (politica Serie = Weave::Ordered) table-xpr.inc y render.h son los
# de la base: quitando las lineas [MT-WEAVE] de ambos lados, iguales salvo EXACTAMENTE las lineas sustituidas de la lista
# (las firmas de TableTry/TableContinue/TableEvaluate/TableSet/TableGather, que pasan a envolver XxxT<Serie> con el
# cuerpo de antes, y las llamadas dentro de TableBlocksT/TableDrawT que pasan a XxxT<Pol>). Con Serie todas las ramas
# `if constexpr (Pol::worker)` se descartan. Las lineas [MT-WEAVE] ya existentes se comparan quitadas en los dos lados.
# Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): las plantillas de politica Weave::Ordered/Worker de su table-xpr.inc.
# Controles: --control mete una linea sin marca (render.h) y --control2 borra una linea sin marca de table-xpr.inc;
# los dos deben dar FALLO.
# uso: python3 -I tests/WeaveTr1Check.py <commit base> [raiz] [--render-base=<commit>] [--control|--control2]
import difflib, subprocess, sys
base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else '.'
archivos = ['src/local/table-xpr.inc', 'src/graphics/host_gpu/renderer/render.h', 'src/local/native-xpr.inc',
            'src/graphics/host_gpu/renderer/cache/textureCache.cpp', 'src/graphics/host_gpu/renderer/image/image.h',
            'src/graphics/host_gpu/renderer/image/image.cpp']
# render.h trae lineas sin marca de la parte 2 (tr-render, su propio check): se compara con su commit (--render-base=).
base_render = next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--render-base=')), base)
sustituidas = {'src/local/table-xpr.inc': ['RenderExecutor::TableResult RenderExecutor::TableTry(CommandBuffer& buffer, std::span<const uint64_t> commands,', '                                                     uint64_t index_base, uint64_t index_bytes,', '                                                     vk::IndexType index_type, const NativeXprDirectDraw* direct) {', "\tLiveCensus::Scope census(LiveCensus::DrawPhase, 0x7ab1e, 0); // census: the table path's phases (b)", 'bool RenderExecutor::TableContinue(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base,', '                                   uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct) {', 'bool RenderExecutor::TableEvaluate(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) {', 'RenderExecutor::TableImageSet* RenderExecutor::TableSet(CommandBuffer& buffer, TablePair& pair,', '                                                        const TableVariant*       variant,', '                                                        const NativeXprDrawState* draw_state) {', 'void RenderExecutor::TableGather(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) {', '\tif (table.gathered != &pair) TableGather(pair, user_data);', '\t\tconst bool evaluated          = prepared >= 0 ? prepared != 0 : TableEvaluate(pair, user_data);', '\t\tTableGather(pair, user_data);', '\tauto* set = TableSet(buffer, pair, &variant, &draw_state);']}
quita = lambda lineas: [l for l in lineas if '[MT-WEAVE]' not in l]
ok = True
for a in archivos:
    viejo = quita(subprocess.run(['git', '-C', raiz, 'show', f'{base_render if a.endswith("render.h") else base}:{a}'], capture_output=True, text=True, check=True).stdout.split('\n'))
    nuevo = quita(open(f'{raiz}/{a}', encoding='utf-8', errors='replace').read().split('\n'))
    if '--control' in sys.argv and a.endswith('render.h'): nuevo.insert(100, 'int sin_marca;')
    if '--control2' in sys.argv and a.endswith('.inc'): del nuevo[2000]
    d = list(difflib.unified_diff(viejo, nuevo, lineterm='', n=0))
    quitadas = [l[1:] for l in d if l.startswith('-') and not l.startswith('---')]
    puestas = [l[1:] for l in d if l.startswith('+') and not l.startswith('+++')]
    if puestas or sorted(quitadas) != sorted(sustituidas.get(a, [])):
        ok = False
        print(f'DIFERENTE {a}: anadidas sin marca {puestas[:3]}, quitadas {quitadas[:4]}')
print('OK' if ok else 'FALLO')
sys.exit(0 if ok else 1)
