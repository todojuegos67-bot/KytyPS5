"""Lector del archivo `toc` de Marvel's Wolverine (motor de Insomniac), solo lectura, sin datos del juego.

Formato comprobado con el toc del juego (40 120 328 bytes) y el eboot (FUN_03c8fb10 lee DAT1):
  toc +0: u32 0x34E89035, u32 tamano del DAT1 que sigue; +8: DAT1
  DAT1 +0 bytes '1TAD', +4 u32 hash de tipo, +0xC u16 n secciones, +0x10 n x {u32 id, u32 offset, u32 tamano} (offsets desde DAT1)
  secciones del toc:
    0x398ABFF0 archivos: entradas de 66 bytes {char ruta[64] ("d\\0\\config"), u16 marca}
    0x506D7B8A ids de asset: u64 cada uno
    0x65BCF461 ubicacion: {u32 tamano, u32 indice de archivo, u32 offset, u32 ?} por asset (mismo orden que los ids)
  Los assets estan sin comprimir: cada uno empieza por los bytes '1TAD' (u32 'DAT1') en su offset y la suma de tamanos de d/0/config
  (22 066 804) cuadra con el archivo (22 069 248, relleno de alineacion).
Uso: python -I wolvtoc.py <carpeta del juego> [filtro de archivo]  -> TSV id, archivo, offset, tamano, tipo
"""
import struct, sys
from pathlib import Path

SEC_ARCHIVES, SEC_IDS, SEC_LOC = 0x398ABFF0, 0x506D7B8A, 0x65BCF461


def sections(d):
    if d[:4] != b'1TAD':  # u32 0x44415431 'DAT1' (eboot: cmp 0x31544144)
        raise ValueError('no es DAT1')
    n = struct.unpack_from('<H', d, 12)[0]
    return {s: (o, z) for s, o, z in (struct.unpack_from('<III', d, 16 + 12 * i) for i in range(n))}


def read_toc(game):
    raw = (Path(game) / 'toc').read_bytes()
    if struct.unpack_from('<I', raw, 0)[0] != 0x34E89035:
        raise ValueError('toc: magic desconocido')
    d = raw[8:8 + struct.unpack_from('<I', raw, 4)[0]]
    s = sections(d)
    o, z = s[SEC_ARCHIVES]
    archives = [d[o + 66 * i:o + 66 * i + 64].split(b'\0')[0].decode().replace('\\', '/') for i in range(z // 66)]
    o, z = s[SEC_IDS]
    ids = struct.unpack_from('<%dQ' % (z // 8), d, o)
    o, z = s[SEC_LOC]
    if z // 16 != len(ids):
        raise ValueError('toc: ids y ubicaciones no cuadran')
    for i, aid in enumerate(ids):
        size, arch, off, _ = struct.unpack_from('<IIII', d, o + 16 * i)
        yield aid, archives[arch], off, size


def main():
    game, filt = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else '')
    files = {}
    for aid, arch, off, size in read_toc(game):
        if filt not in arch:
            continue
        f = files.get(arch) or files.setdefault(arch, open(Path(game) / arch, 'rb'))
        f.seek(off)
        head = f.read(8)
        kind = '%08x' % struct.unpack_from('<I', head, 4)[0] if head[:4] == b'1TAD' else '-'
        print('%016x\t%s\t%d\t%d\t%s' % (aid, arch, off, size, kind))


if __name__ == '__main__':
    main()
