#!/usr/bin/env python3
# (int-traslado-final) KYTY_WEAVE=0 identico a la base (a55321c1a) en TODOS los archivos tocados por el traslado del weave
# (DevList1454/KytyPS5-DSW, GPL-2).
# Reglas, archivo a archivo, quitando comentarios de linea y lineas en blanco:
#  1. Las lineas de la base que desaparecen o cambian deben ser EXACTAMENTE las de QUITADAS (revisadas una a una: cada
#     sustituta solo cambia algo con el weave encendido: Weave::Enabled()/Active()/OffGpuThread(), LockToAsk/ReadToAsk,
#     o es la firma XxxT<Serie> que envuelve el cuerpo de antes).
#  2. Las lineas nuevas sin marca [MT-WEAVE] fuera de archivos nuevos del weave deben ser las revisadas: su huella
#     (sha256 de las lineas nuevas ordenadas) es la de HUELLAS. Cualquier linea anadida o quitada despues da FALLO.
#  3. Los archivos solo del weave (weave*.inc/.cpp/.h, weave-sin-mt.h, write-guard.h) no se compilan en ningun camino
#     de la base o solo se llaman con el weave encendido (ver el informe); no se comparan.
# Controles: --control mete una linea sin marca en bufferCache.cpp; --control2 borra una linea de la base de
# pipelineCache.cpp; los dos deben dar FALLO.
# uso: python3 -I tests/WeaveFinalCheck.py <commit base> [raiz] [--control|--control2] [--huellas]
import hashlib, re, subprocess, sys, difflib
base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else '.'
solo_weave = re.compile(r'src/local/(weave[^/]*|write-guard\.h)$|^tests/')
archivos = [l for l in subprocess.run(['git', '-C', raiz, 'diff', '--name-only', base], capture_output=True, text=True,
                                      check=True).stdout.split('\n') if l and not solo_weave.search(l)]

def limpia(texto):
    out = []
    for l in texto.split('\n'):
        s = l.strip()
        if not s or s.startswith('//'):
            continue
        out.append(l.rstrip())
    return out

QUITADAS = {
    # (pipelineCache.cpp: la cuenta de desalojos sumada antes, con el mismo total; release en vez de relaxed)
    'src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp': [
        '\tif (evicted == left) {', '\t\t(void)g_pipeline_evictions.evicted.fetch_add(evicted, std::memory_order_relaxed);',
        '\t\treturn;', '\t}',
        '\tconst auto total = g_pipeline_evictions.evicted.fetch_add(evicted, std::memory_order_relaxed) + evicted;'],
    'src/graphics/shader/shader.cpp': ['\tg_shader_map_generation.fetch_add(1, std::memory_order_release);'],
    'src/kernel/memory.cpp': ['\t\tif (!Graphics::GuestGpu::IsTranslatingThread() ||'],
}
ok = True
huellas = {}
for a in archivos:
    try:
        viejo = limpia(subprocess.run(['git', '-C', raiz, 'show', f'{base}:{a}'], capture_output=True, text=True,
                                      check=True).stdout)
    except subprocess.CalledProcessError:
        viejo = []
    nuevo = limpia(open(f'{raiz}/{a}', encoding='utf-8', errors='replace').read())
    if '--control' in sys.argv and a.endswith('bufferCache.cpp'): nuevo.insert(500, '\tm_sin_marca = 1;')
    if '--control2' in sys.argv and a.endswith('pipelineCache.cpp'): del nuevo[800]
    d = list(difflib.unified_diff(viejo, nuevo, lineterm='', n=0))
    quitadas = [l[1:] for l in d if l.startswith('-') and not l.startswith('---') and '[MT-WEAVE]' not in l]
    puestas = sorted(l[1:] for l in d if l.startswith('+') and not l.startswith('+++') and '[MT-WEAVE]' not in l)
    huellas[a] = hashlib.sha256('\n'.join(puestas).encode()).hexdigest()[:16]
    huellas[a + ':quitadas'] = hashlib.sha256('\n'.join(sorted(quitadas)).encode()).hexdigest()[:16]
    permitidas = QUITADAS.get(a)
    if permitidas is not None and sorted(quitadas) != sorted(permitidas):
        ok = False
        print(f'DIFERENTE {a}: quitadas {[q for q in quitadas if q not in permitidas][:4]}')
if '--huellas' in sys.argv:
    for k, v in sorted(huellas.items()): print(f"    '{k}': '{v}',")
    sys.exit(0)
HUELLAS = {
    # (int-traslado-worker, bufferes) sello por pagina tambien con KYTY_WEAVE=1: solo lineas [MT-WEAVE] y comentarios.
    'src/local/mh-gen-pagina.h': 'e3b0c44298fc1c14',
    'src/local/mh-gen-pagina.h:quitadas': 'e3b0c44298fc1c14',
    'CMakeLists.txt': 'bfbb72da0e384b34',
    'CMakeLists.txt:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/guest_gpu/command_processor/commandProcessor.h': '8c0991aae7350bed',
    'src/graphics/guest_gpu/command_processor/commandProcessor.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/guest_gpu/command_processor/pm4Handlers.cpp': '733bb0d9cafe67f0',
    'src/graphics/guest_gpu/command_processor/pm4Handlers.cpp:quitadas': 'e3b0c44298fc1c14',
    # ([weave-desconfia] ampliada / [mem]) solo lineas [MT-WEAVE]: nada sin marca
    'src/graphics/guest_gpu/hardwareContext.h': 'e3b0c44298fc1c14',
    'src/graphics/guest_gpu/hardwareContext.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/vma.cpp': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/vma.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/local/ram-guard.cpp': 'e3b0c44298fc1c14',
    'src/local/ram-guard.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/guest_gpu/graphicsRun.cpp': '01fc295d9692eeb4', # (int-traslado-worker: quitado el stub sin marca de WeaveGuardedBacking, ahora [MT-WEAVE] con la vista del backing)
    'src/graphics/guest_gpu/graphicsRun.cpp:quitadas': 'daf42ad4b885567b',
    'src/graphics/guest_gpu/graphicsRun.h': '59262284fd54f189',
    'src/graphics/guest_gpu/graphicsRun.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/regionManager.h': '1579d6cfabe209d1',
    'src/graphics/host_gpu/regionManager.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/cache/bufferCache.cpp': '88a7ab3d8688e672',
    'src/graphics/host_gpu/renderer/cache/bufferCache.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/cache/bufferCache.h': '0378f2678f79691a',
    'src/graphics/host_gpu/renderer/cache/bufferCache.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/cache/gpuResourceManager.cpp': '837e0d97b56d4bba',
    'src/graphics/host_gpu/renderer/cache/gpuResourceManager.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/cache/gpuResourceManager.h': 'ef7f79bd784744fe',
    'src/graphics/host_gpu/renderer/cache/gpuResourceManager.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/cache/textureCache.cpp': '9357d6299366d0b2',
    'src/graphics/host_gpu/renderer/cache/textureCache.cpp:quitadas': '59e838a633445ea7',
    'src/graphics/host_gpu/renderer/cache/textureCache.h': '3cd83c362fb0dda6',
    'src/graphics/host_gpu/renderer/cache/textureCache.h:quitadas': '4096adf99841647f',
    'src/graphics/host_gpu/renderer/depthRenderTarget.h': '2b5833483ab8e80b',
    'src/graphics/host_gpu/renderer/depthRenderTarget.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/context.cpp': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/context.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/image/image.cpp': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/image/image.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/image/image.h': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/image/image.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp': 'c709e4fc4d4fa313',
    'src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp:quitadas': '03b6c49b6752a2d8',
    'src/graphics/host_gpu/renderer/pipeline/pipelineCache.h': '7e7cabdec1091977',
    'src/graphics/host_gpu/renderer/pipeline/pipelineCache.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/render.h': '9cbfd62abd9e983c',
    'src/graphics/host_gpu/renderer/render.h:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/host_gpu/renderer/renderDraw.cpp': 'fd39d320e8741eaa',
    'src/graphics/host_gpu/renderer/renderDraw.cpp:quitadas': 'e3b0c44298fc1c14',
    'src/graphics/shader/shader.cpp': '7db18c53302e2c41',
    'src/graphics/shader/shader.cpp:quitadas': 'ec6ba5533bceec28',
    'src/graphics/shader/shader.h': 'd1590768ff8752c6',
    'src/graphics/shader/shader.h:quitadas': 'e3b0c44298fc1c14',
    'src/kernel/memory.cpp': '2d0197656ad55305',
    'src/kernel/memory.cpp:quitadas': '71e06d2f84217ef6',
    'src/kernel/memory.h': '910a91973831c61d',
    'src/kernel/memory.h:quitadas': 'e3b0c44298fc1c14',
    'src/kernel/memoryAddressSpace.inc': '16c78ad4cad8fcd2',
    'src/kernel/memoryAddressSpace.inc:quitadas': 'e3b0c44298fc1c14',
    'src/local/draw-state-observer.h': '2b1b8b5f0a2581e2',
    'src/local/draw-state-observer.h:quitadas': '35002de2b39492c1',
    'src/local/hud-anchor.h': 'a92e6aa12e54848d',
    'src/local/hud-anchor.h:quitadas': 'e3b0c44298fc1c14',
    'src/local/live-counters.h': '5865d5eb322d9b98',
    'src/local/live-counters.h:quitadas': 'e3b0c44298fc1c14',
    'src/local/native-xpr.inc': 'e3b0c44298fc1c14',
    'src/local/native-xpr.inc:quitadas': 'e3b0c44298fc1c14',
    'src/local/performance-switches.h': '8e826d31ff6a5a5c',
    'src/local/performance-switches.h:quitadas': 'e3b0c44298fc1c14',
    'src/local/table-xpr.inc': 'e3b0c44298fc1c14',
    # (int-traslado-worker) +1 quitada revisada: 'pair.generation[Role()] = generation;' en TableTryT<Serie> pasa a
    # atomic_ref<uint64_t>(...).store(relaxed) (mismo mov en x86; el worker del weave la lee con atomic_ref).
    'src/local/table-xpr.inc:quitadas': 'c937e8806793498f',
    'src/local/buffercache-mh.h': 'e3b0c44298fc1c14',
    'src/local/buffercache-mh.h:quitadas': 'e3b0c44298fc1c14',
    'src/main.cpp': '52c38d60bd1c6146',
    'src/main.cpp:quitadas': 'e3b0c44298fc1c14',
}
for k, v in huellas.items():
    if HUELLAS.get(k) != v:
        ok = False
        print(f'DIFERENTE {k}: huella {v}, revisada {HUELLAS.get(k)}')
print('OK' if ok else 'FALLO')
sys.exit(0 if ok else 1)
