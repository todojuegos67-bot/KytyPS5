"""--make-seeds para Marvel's Wolverine (PPSA03671): el seed file (formato KytyShaderSeeds2 de DS, precompile.py
SeedFile) con TODOS los programas de shader del juego instalado del jugador, leidos de sus propios archivos.
No contiene ni publica nada del juego: se genera en cada PC.

Donde estan los shaders (comprobado con los archivos del juego):
  - Cada shader es un ELF pequeno de Sony con secciones .shader_text (codigo), .shader_header (cabecera AGC
    '1234' v0x18), .metadata, .cfg, .shstrtab.
  - Van dentro de los assets DAT1 de los archivos d/N/materialgraph (seccion 0xBBFC8900 del asset): 7642 ELF en
    d/0/materialgraph y 2920 en d/1/materialgraph; y 1126 ELF embebidos en eboot.bin (eboot.elf).
  - El hash que usa Frank (shader_hash, "[zero-compile] translation") es XXH3-64 de los primeros shader_size
    bytes (cabecera +68) del codigo (src/graphics/shader/shader.cpp:73); asi casan 38 de los 51 del log de prueba.
Los archivos se leen con el toc (wolvtoc.py): solo los assets de los archivos materialgraph, en streaming.
Uso: python -I wolvseeds.py <carpeta del juego (con toc, d/, eboot.bin)> <salida.seeds> [eboot ELF plano]
"""
import collections, mmap, struct, sys, types
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'static-precompile')]
try:
    import compression.zstd  # noqa: F401  (gamefs lo importa; aqui no se usa)
except ImportError:
    sys.modules['compression'] = types.ModuleType('compression')
    sys.modules['compression'].zstd = None
import agc, keys, warmfile, xxh3, wolvtoc  # noqa: E402

SEED_IDENTITY = b'KytyShaderSeeds2:PPSA03671\n'
HOST_SUBGROUP_SIZE, LOD_STATS_SUBGROUP = 32, 1  # los mismos que precompile.py (DS)
ELF_MAGIC = b'\x7fELF\x02\x01\x01'


def shader_elf(buf, base):
    """(codigo, cabecera) del ELF de shader en buf[base:], o None."""
    shoff = struct.unpack_from('<Q', buf, base + 0x28)[0]
    shnum, shstrndx = struct.unpack_from('<HH', buf, base + 0x3c)
    if not 0 < shnum <= 64 or shstrndx >= shnum or base + shoff + 64 * shnum > len(buf):
        return None
    sh = [struct.unpack_from('<IIQQQQIIQQ', buf, base + shoff + 64 * i) for i in range(shnum)]
    names = buf[base + sh[shstrndx][4]:base + sh[shstrndx][4] + sh[shstrndx][5]]
    sec = {}
    for s in sh:
        end = names.find(b'\0', s[0])
        sec[bytes(names[s[0]:end])] = (base + s[4], s[5])
    if b'.shader_text' not in sec or b'.shader_header' not in sec:
        return None
    ho, hz = sec[b'.shader_header']
    header = bytes(buf[ho:ho + hz])
    if header[:8] != agc.HEADER_MAGIC:
        return None
    to, tz = sec[b'.shader_text']
    size = struct.unpack_from('<I', header, 68)[0]
    if size > tz:
        return None
    return bytes(buf[to:to + size]), header


def scan(buf, start=0, end=None):
    end = len(buf) if end is None else end
    pos = buf.find(ELF_MAGIC, start, end)
    while pos >= 0:
        found = shader_elf(buf, pos)
        if found:
            yield found
        pos = buf.find(ELF_MAGIC, pos + 4, end)


def programs(game, eboot):
    """[(origen, codigo, agc)] en orden de archivo (un PS se empareja con el GS anterior de su origen)."""
    if eboot:  # primero: sus GS sirven de pareja a los PS de materialgraph
        with open(eboot, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
            for code, header in scan(m, 1):  # (el propio eboot es un ELF: se salta)
                yield ('eboot', 0), code, header
    by_archive = collections.defaultdict(list)
    for _, arch, off, size in wolvtoc.read_toc(game):
        if arch.rsplit('/', 1)[-1] == 'materialgraph':
            by_archive[arch].append((off, size))
    for arch, spans in sorted(by_archive.items()):
        with open(Path(game) / arch, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
            for off, size in sorted(spans):
                for code, header in scan(m, off, off + size):
                    yield (arch, off), code, header


def make(game, out, eboot=None):
    records, index = [], {}
    counts = collections.Counter()
    seen, last_gs = set(), {}

    def add(rec):
        if not warmfile.valid_key(rec):
            raise ValueError('static key')
        blob = struct.pack('<%dI' % len(w), *w) if (w := warmfile.encode_record(rec)) else b''
        if blob not in index:
            index[blob] = len(records)
            records.append(blob)

    for origin, code, header in programs(game, eboot):
        a = agc.parse_agc(header)
        if a['type'] == agc.GS:
            last_gs[origin] = last_gs[None] = a
        key = (code, header)
        if key in seen:
            continue
        seen.add(key)
        try:
            if a['type'] == agc.CS:
                add(keys.compute_record(code, a, HOST_SUBGROUP_SIZE))
            elif a['type'] == agc.GS:
                for rec in keys.vertex_records(code, a):
                    add(rec)
            elif a['type'] == agc.PS:
                # materialgraph lleva casi solo PS: sin GS en su asset se usa el ultimo GS visto (la cabecera del
                # GS solo decide los interpoladores del registro; --apply-hints toma de aqui solo el codigo).
                vs = last_gs.get(origin) or last_gs.get(None)
                if vs is None:
                    counts['PS sin GS en su asset'] += 1
                    continue
                add(keys.pixel_record(code, a, vs, LOD_STATS_SUBGROUP))
            else:
                counts['tipo %d sin registro' % a['type']] += 1
                continue
            counts['programas tipo %d' % a['type']] += 1
        except (ValueError, KeyError, agc.AgcError) as error:
            counts['no soportados: %s' % type(error).__name__] += 1
    parts = [struct.pack('<I', len(records))]
    for blob in records:
        parts += [struct.pack('<I', len(blob) // 4), blob]
    parts.append(struct.pack('<I', 0))  # recetas de pipeline: las ponen los hints (--apply-hints)
    body = b''.join(parts)
    Path(out).write_bytes(SEED_IDENTITY + struct.pack('<Q', xxh3.xxh3_64(body)) + body)
    print('%s: %d registros de %d programas distintos, %.1f MiB' % (out, len(records), len(seen), len(body) / 2**20))
    for k, v in sorted(counts.items()):
        print('  %s: %d' % (k, v))


if __name__ == '__main__':
    make(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
