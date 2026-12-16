#!/usr/bin/env python3
# (int-weave2-b, docs §44; int-weave2-b3: tambien TableDraw -> TableDrawT<Serie>) Serie igual: quitando las lineas [MT-WEAVE], los archivos son los de la base salvo EXACTAMENTE
# las lineas sustituidas de la lista (la firma de TableBlocks, que pasa a TableBlocksT<Serie>, y la del anillo `upload`,
# que en la Serie es `false ? ... : GetTableUploadBuffer()`). Lo que la Serie compila de mas: nada (if constexpr
# descartados; TableBlocks llama a TableBlocksT<Serie> con el cuerpo de antes).
# Control: una linea anadida sin marca se detecta.
# uso: python3 -I tests/WeaveMt0Check.py <commit base> [raiz] [--control]
import difflib, subprocess, sys
base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else '.'
control = '--control' in sys.argv
archivos = ['src/local/table-xpr.inc', 'src/graphics/host_gpu/renderer/render.h',
            'src/graphics/host_gpu/renderer/renderDraw.cpp']
sustituidas = {
    'src/local/table-xpr.inc': [
        'bool RenderExecutor::TableBlocks(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data,',
        '                                 std::array<vk::DeviceAddress, 2>& blocks, bool* writes) {',
        '\tauto&      upload       = buffer_cache.GetTableUploadBuffer();',
        '\t\t\t\t\t\t\t\t\t\trange->coverage = buffer_cache.GpuCoverageEpoch();',
        '\t\t\t\t\t\t\tif (eligible) range->registration = buffer_cache.RegistrationEpoch(); // (bloques-rapido)',
        '\t\t\t\t\t\t\t\t\trange->used = ++table.trad1_clock;',
        '\t\t\t\t\t\t\t\t*range = {.address      = address,',
        '\t\t\t\t\t\t\t\t          .size         = size,',
        '\t\t\t\t\t\t\t\t          .device       = device,',
        '\t\t\t\t\t\t\t\t          .owner        = id,',
        '\t\t\t\t\t\t\t\t          .owner_buffer = owner,',
        '\t\t\t\t\t\t\t\t          .registration = buffer_cache.RegistrationEpoch(),',
        '\t\t\t\t\t\t\t\t          .coverage     = buffer_cache.GpuCoverageEpoch(),',
        '\t\t\t\t\t\t\t\t          .used         = ++table.trad1_clock};',
        'RenderExecutor::TableResult RenderExecutor::TableDraw(CommandBuffer& buffer, TablePair& pair, TableVariant& variant,',
        '                                                      const NativeXprDrawState& draw_state,',
        '                                                      std::span<const uint64_t> commands, uint64_t index_base,',
        '                                                      uint64_t index_bytes, vk::IndexType index_type,',
        '                                                      const NativeXprDirectDraw* direct) {',
],
}
ok = True
for a in archivos:
    viejo = subprocess.run(['git', '-C', raiz, 'show', f'{base}:{a}'], capture_output=True, text=True, check=True).stdout.split('\n')
    nuevo = [l for l in open(f'{raiz}/{a}', encoding='utf-8', errors='replace').read().split('\n') if '[MT-WEAVE]' not in l]
    if control and a.endswith('render.h'): nuevo.insert(100, 'int sin_marca;')
    quitadas = [l[1:] for l in difflib.unified_diff(viejo, nuevo, lineterm='', n=0) if l.startswith('-') and not l.startswith('---')]
    puestas = [l[1:] for l in difflib.unified_diff(viejo, nuevo, lineterm='', n=0) if l.startswith('+') and not l.startswith('+++')]
    esperado = sustituidas.get(a, [])
    if puestas or quitadas != esperado:
        ok = False
        print(f'DIFERENTE {a}: anadidas sin marca {puestas[:3]}, quitadas {quitadas[:4]}')
print('OK' if ok else 'FALLO')
sys.exit(0 if ok else 1)
