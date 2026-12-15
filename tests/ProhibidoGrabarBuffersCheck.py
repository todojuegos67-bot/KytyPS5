#!/usr/bin/env python3
# (PROHIBIDO GRABAR, buferes) Comprobacion sobre el codigo REAL de bufferCache.cpp y streamBuffer.cpp:
#  1. Cada sitio del inventario (docs/MH-BUFFERS.md, "prohibido grabar") tiene su comprobacion como PRIMERA sentencia
#     del cuerpo (antes de cualquier efecto): `if (PGrab::Necesita(PGrab::Punto::X)) return ...;` o, en las consultas
#     puras (ObtainBuffer, FindBuffer, SynchronizeBuffer), un bloque `if (PGrab::Activo()) { ... Necesita ... }`.
#  2. Toda funcion de esos archivos que grabe directamente (copyBuffer, pipelineBarrier, fillBuffer, EndRendering,
#     CopyFrom, Flush/Finish del planificador, UploadPrologue, vkQueueBindSparse, cola de lecturas, SendCommandSync...)
#     esta en el inventario o en la lista de cubiertas (con su motivo).
#  3. Controles (sobre copias en memoria): quitar una comprobacion, moverla detras de una sentencia y anadir una
#     grabacion a una funcion sin comprobacion: los tres tienen que detectarse.
#  4. KYTY_MT=0 / modo apagado: quitando SOLO las lineas anadidas (include, alias, comprobaciones y bloques puros) el
#     archivo es byte a byte el de la base (`git show <base>:archivo`): nada mas cambio.
#  uso: python3 tests/ProhibidoGrabarBuffersCheck.py [raiz del repo] [base git, p. ej. origin/pg-api]
import re
import subprocess
import sys

RAIZ = sys.argv[1] if len(sys.argv) > 1 else '.'
BC = 'src/graphics/host_gpu/renderer/cache/bufferCache.cpp'
SB = 'src/graphics/host_gpu/renderer/cache/streamBuffer.cpp'

# (archivo, nombre calificado, Punto o 'PURA')
INVENTARIO = [
    (BC, 'BufferCache::ObtainBuffer', 'PURA'),
    (BC, 'BufferCache::FindBuffer', 'PURA'),
    (BC, 'BufferCache::SynchronizeBuffer', 'PURA'),
    (BC, 'BufferCache::CreateBuffer', 'Copia'),
    (BC, 'BufferCache::JoinOverlap', 'Copia'),
    (BC, 'BufferCache::UploadDirtyRanges', 'Subida'),
    (BC, 'BufferCache::UploadCopies', 'Subida'),
    (BC, 'BufferCache::WriteDataBuffer', 'Subida'),
    (BC, 'BufferCache::BeginGuestReadback', 'Copia'),
    (BC, 'BufferCache::FinishGuestReadback', 'Flush'),
    (BC, 'BufferCache::DownloadBufferMemory', 'Copia'),
    (BC, 'BufferCache::ReadMemory', 'Copia'),
    (BC, 'BufferCache::TryReportLodStatsOnGpu', 'Barrera'),
    (BC, 'BufferCache::ReportLodStats', 'Barrera'),
    (BC, 'BufferCache::GrowBdaTable', 'Copia'),
    (BC, 'BufferCache::SplitUnmappedBuffers', 'Copia'),
    (BC, 'BufferCache::PrefetchMarca', 'Flush'),
    (BC, 'BufferCache::FillBuffer', 'Limpieza'),
    (BC, 'BufferCache::CopyBuffer', 'Copia'),
    (BC, 'BufferCache::CopyLinear', 'Copia'),
    (BC, 'BufferCache::ScheduleCopyFeedback', 'Copia'),
    (BC, 'BufferCache::CopyGuestMemory', 'Copia'),
    (BC, 'BufferCache::Defragment', 'Copia'),
    (BC, 'BufferCache::BufRamPass', 'Copia'),
    (BC, 'BufferCache::MoveSpilledBufferBack', 'Copia'),
    (BC, 'BufferCache::RunGarbageCollector', 'Otro'),
    (BC, 'BufferCache::Trad1RenoteWritten', 'Otro'),
    (BC, 'BufferCache::ObtainMallaNativa', 'Subida'),
    (BC, 'BufferCache::ObtainBufferForImage', 'Subida'),
    (BC, 'BufferCache::StageImagePieces', 'Subida'),
    (BC, 'BufferCache::EnsureBdaReadable', 'Subida'),
    (BC, 'BufferCache::EnsureBufferContents', 'Subida'),
    (BC, 'BufferCache::InvalidateMemoryForWrite', 'Otro'),
    (BC, 'BufferCache::FlushFeedbackBatch', 'Copia'),
    (BC, 'BufferCache::FlushPrologueCopies', 'Copia'),
    (BC, 'BufferCache::SynchronizeRegionRequest', 'Subida'),
    (BC, 'BufferCache::SynchronizeBuffersInRange', 'Subida'),
    (SB, 'Buffer::Write', 'Subida'),
    (SB, 'Buffer::Flush', 'Flush'),
    (SB, 'Buffer::CopyFrom', 'Copia'),
    (SB, 'Buffer::CopyInRun', 'Copia'),
    (SB, 'Buffer::Fill', 'Limpieza'),
    (SB, 'Buffer::MakeResident', 'Otro'),
    (SB, 'StreamBuffer::Map', 'Subida'),
    (SB, 'StreamBuffer::Commit', 'Subida'),
    (SB, 'StreamBuffer::Copy', 'Subida'),
    (SB, 'StreamBuffer::WaitPendingOperations', 'Otro'),
    (SB, 'StreamBuffer::ResolvePendingTicks', 'Otro'),
    (SB, 'FlushBufferReclaimer', 'Flush'),
]

# Funciones que graban pero no necesitan comprobacion propia (motivo).
CUBIERTAS = {
    'BufferCache::BufferCache': 'constructor: nunca en la prevalidacion',
    'BufferCache::WriteBufferReport': 'informe de diagnostico (SendCommandSync), fuera del render',
    'BufferCache::PrefetchHelperRun': 'hilo de prefetch propio: sin Ambito',
    'Buffer::~Buffer': 'destructor',
    'BufferReclaimer::Flush': 'clase interna, la llama FlushBufferReclaimer (comprobada)',
}

GRABA = re.compile(r'copyBuffer|pipelineBarrier|fillBuffer|EndRendering\(|CopyFrom\(|CopyInRun\(|\.Flush\(\)|'
                   r'scheduler\.(Flush|Finish)\(|UploadPrologue|vkQueueBindSparse|m_readback_queue->Copy|'
                   r'SendCommandSync|PostCommand|Scheduler\(\)\.Wait\(')
DEF = re.compile(r'^(?:[\w:<>,\*&\s]+?\s)?[\*&]?((?:\w+::)*~?\w+)\s*\(')


def funciones(texto):
    """[(nombre, inicio del cuerpo '{', fin '}')] de las definiciones de primer nivel (columna 0)."""
    out = []
    lineas = texto.split('\n')
    pos = [0]
    for l in lineas:
        pos.append(pos[-1] + len(l) + 1)
    i = 0
    while i < len(lineas):
        l = lineas[i]
        m = DEF.match(l) if l and not l[0].isspace() and not l.startswith(('#', '//', 'namespace', '}', 'struct', 'class',
                                                                              'using', 'template', 'static_assert')) else None
        if m:
            # firma hasta '{' (o ';' -> declaracion)
            j = i
            fin = None
            while j < len(lineas) and j < i + 12:
                t = re.sub(r'//.*', '', lineas[j])
                if ';' in t and '{' not in t and ')' in t and not t.rstrip().endswith(','):
                    break
                if '{' in t:
                    fin = pos[j] + t.index('{')
                    break
                j += 1
            if fin is not None:
                k, prof = fin, 0
                while k < len(texto):
                    c = texto[k]
                    if texto.startswith('//', k):
                        k = texto.index('\n', k)
                        continue
                    if c == '"':
                        k += 1
                        while texto[k] != '"':
                            k += 2 if texto[k] == '\\' else 1
                    elif c == "'":
                        k += 1
                        while texto[k] != "'":
                            k += 2 if texto[k] == '\\' else 1
                    elif c == '{':
                        prof += 1
                    elif c == '}':
                        prof -= 1
                        if prof == 0:
                            break
                    k += 1
                out.append((m.group(1), fin, k))
                i = texto.count('\n', 0, k)
        i += 1
    return out


def primera_sentencia(cuerpo):
    s = re.sub(r'//[^\n]*', '', cuerpo[1:]).strip()
    return s


def comprueba(textos):
    errores = []
    defs = {f: funciones(t) for f, t in textos.items()}
    nombres = {f: {} for f in textos}
    for f, lst in defs.items():
        for n, a, b in lst:
            nombres[f].setdefault(n, []).append((a, b))
    inventario = set()
    for f, n, p in INVENTARIO:
        inventario.add(n)
        if n not in nombres[f]:
            errores.append(f'{n}: no encontrada')
            continue
        for a, b in nombres[f][n]:
            s = primera_sentencia(textos[f][a:b])
            if p == 'PURA':
                bloque = ''
                if s.startswith('if (PGrab::Activo()) {'):
                    prof = 0
                    for k, c in enumerate(s):
                        prof += (c == '{') - (c == '}')
                        if c == '}' and prof == 0:
                            bloque = s[:k + 1]
                            break
                if not bloque or 'PGrab::Necesita(' not in bloque:
                    errores.append(f'{n}: sin consulta pura al principio')
            else:
                if not re.match(r'if \(PGrab::Necesita\(PGrab::Punto::' + p + r'\)\) return[^;]*;', s):
                    errores.append(f'{n}: la primera sentencia no es la comprobacion ({p})')
    for f, lst in defs.items():
        for n, a, b in lst:
            if n in inventario or n in CUBIERTAS:
                continue
            m = GRABA.search(textos[f], a, b)
            if m:
                errores.append(f'{n}: graba ({m.group(0)}) sin comprobacion ni motivo')
    return errores, sum(len(v) for v in defs.values())


def reconstruye(texto):
    L = texto.split('\n')
    out, i = [], 0
    while i < len(L):
        l = L[i]
        if 'PROHIBIDO GRABAR' in l and (l.startswith('#include') or l.startswith('namespace PGrab') or 'PGrab::Necesita' in l):
            i += 1
            continue
        if 'PGrab::Activo()' in l and '(mt §24, pg4:' in l: # (pg4, integracion: llamantes de BeginGuestReadback)
            i += 1
            continue
        if l.strip().startswith('// (PROHIBIDO GRABAR)'):
            while not L[i].strip().startswith('if (PGrab::Activo())'):
                i += 1
            while L[i] != '\t}':
                i += 1
            i += 1
            continue
        out.append(l)
        i += 1
    return '\n'.join(out)


def main():
    textos = {f: open(f'{RAIZ}/{f}', encoding='utf-8').read() for f in (BC, SB)}
    errores, n = comprueba(textos)
    print(f'funciones {n}, inventario {len(INVENTARIO)} sitios, errores {len(errores)}')
    for e in errores:
        print('  ', e)
    malos = len(errores) != 0
    # Controles
    t = textos[BC]
    gate = 'if (PGrab::Necesita(PGrab::Punto::Copia)) return; // (PROHIBIDO GRABAR: antes de tocar estado)'
    i = t.index('void BufferCache::JoinOverlap(')
    j = t.index(gate, i)
    c1 = dict(textos, **{BC: t[:j] + t[j + len(gate):]})
    i2 = t.index('void BufferCache::Defragment(')
    j2 = t.index(gate, i2)
    c2 = dict(textos, **{BC: t[:j2] + 'LiveCounters::Add(LiveCounters::AsyncReadbacks);\n\t' + t[j2:]})
    i3 = t.index('void BufferCache::EraseRetired(')
    j3 = t.index('{', i3) + 1
    c3 = dict(textos, **{BC: t[:j3] + '\n\tm_scheduler.Flush();' + t[j3:]})
    ok = 0
    for nom, c in (('sin comprobacion (JoinOverlap)', c1), ('comprobacion tras un efecto (Defragment)', c2),
                   ('grabacion nueva sin comprobacion (EraseRetired)', c3)):
        e, _ = comprueba(c)
        print(f'control {nom}: {"detectado" if e else "NO detectado"} ({len(e)})')
        ok += bool(e)
    malos |= ok != 3
    if len(sys.argv) > 2:
        for f in (BC, SB):
            base = subprocess.run(['git', '-C', RAIZ, 'show', f'{sys.argv[2]}:{f}'], capture_output=True, text=True).stdout
            igual = reconstruye(textos[f]) == base
            print(f'{f}: sin lo anadido == {sys.argv[2]}: {igual}')
            malos |= not igual
        mal = reconstruye(textos[BC]).replace('return;', 'return ;', 1)
        print(f'control reconstruccion (un cambio mas): {"detectado" if mal != subprocess.run(["git", "-C", RAIZ, "show", f"{sys.argv[2]}:{BC}"], capture_output=True, text=True).stdout else "NO detectado"}')
    print('FALLO' if malos else 'OK')
    return 1 if malos else 0


if __name__ == '__main__':
    sys.exit(main())
