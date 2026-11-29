#!/usr/bin/env python3
"""Bluepoint .cgpr (GameObjectProperties, 'PRPG' v0x86) reader / writer. Demon's Souls PS5 (PPSA01341 01.007.000).

Layout [Ghidra, eboot 01.007.000]: resource type 'cgpr' (0x63677072) registered by FUN_00ba3490 (loader FUN_00ba35c0 ->
FUN_00ba29b0):
  components:  u32 N; N x { u32 class_hash; LEB128 size; body[size] }        (FUN_008e2850; body: FUN_008e4520 / class)
  nodes:       u32 M; M x node                                               (FUN_008e32d0)
    node:      GUID[16]; LEB128 len + name; u32 flags;                       (FUN_008e2bd0: FUN_00843980, FUN_008137c0)
               u32 K; K x { GUID[16]; u32 component_index }                  (FUN_008e2ab0)
               u32 C; C x node                                               (children, recursive)
  footer:      'PRPG' u32 version (0x86) u32 offset_of_footer
Component bodies hold property lists: u16 count; count x { u32 property_hash; LEB128 size; payload } (FUN_00813990,
FUN_00813a40, FUN_00813ba0; e.g. FUN_00fa4a00 for CCPLdrUIBehaviorSettingsItemConfig). Strings: LEB128 length + bytes.
Names / keys hash with FNV-1a over upper-cased bytes (FUN_00dd45d0).
"""
import struct, sys

def fnv(s):
    v = 0x811c9dc5
    for ch in s.encode():
        c = ch - 0x20 if 0x61 <= ch <= 0x7a else ch
        v = ((c ^ v) * 0x1000193) & 0xffffffff
    return v

def leb_enc(v):
    out = bytearray()
    while True:
        b = v & 0x7f; v >>= 7
        if v: out.append(b | 0x80)
        else: out.append(b); return bytes(out)

class Reader:
    def __init__(self, d): self.d, self.o = d, 0
    def u32(self):
        v = struct.unpack_from('<I', self.d, self.o)[0]; self.o += 4; return v
    def leb(self):
        v = s = 0
        while True:
            b = self.d[self.o]; self.o += 1; v |= (b & 0x7f) << s; s += 7
            if b < 0x80: return v
    def take(self, n):
        b = self.d[self.o:self.o + n]
        if len(b) != n: raise ValueError('truncated')
        self.o += n; return b

class Node:
    def __init__(self, guid, name, flags, comps, kids):
        self.guid, self.name, self.flags, self.comps, self.kids = guid, name, flags, comps, kids

class Cgpr:
    def __init__(self, data):
        r = Reader(data)
        self.components = [(r.u32(), r.take(r.leb())) for _ in range(r.u32())]
        self.nodes = [self._node(r) for _ in range(r.u32())]
        if r.take(4) != b'PRPG': raise ValueError('no PRPG footer')
        self.version = r.u32()
        if r.u32() != r.o - 12: raise ValueError('footer offset')
        if r.o != len(data): raise ValueError('trailing bytes')

    def _node(self, r):
        guid = r.take(16); name = r.take(r.leb()); flags = r.u32()
        comps = [(r.take(16), r.u32()) for _ in range(r.u32())]
        kids = [self._node(r) for _ in range(r.u32())]
        return Node(guid, name, flags, comps, kids)

    def _wnode(self, out, n):
        out += n.guid + leb_enc(len(n.name)) + n.name + struct.pack('<I', n.flags)
        out += struct.pack('<I', len(n.comps))
        for g, i in n.comps: out += g + struct.pack('<I', i)
        out += struct.pack('<I', len(n.kids))
        for k in n.kids: self._wnode(out, k)

    def write(self):
        out = bytearray(struct.pack('<I', len(self.components)))
        for t, b in self.components: out += struct.pack('<I', t) + leb_enc(len(b)) + b
        out += struct.pack('<I', len(self.nodes))
        for n in self.nodes: self._wnode(out, n)
        off = len(out)
        out += b'PRPG' + struct.pack('<II', self.version, off)
        return bytes(out)

    def walk(self, nodes=None, depth=0):
        for n in (self.nodes if nodes is None else nodes):
            yield n, depth
            yield from self.walk(n.kids, depth + 1)

if __name__ == '__main__':
    if sys.argv[1] == 'roundtrip':
        ok = True
        for p in sys.argv[2:]:
            d = open(p, 'rb').read(); c = Cgpr(d); w = c.write()
            same = w == d; ok &= same
            print(f'{p}: {len(c.components)} componentes, {sum(1 for _ in c.walk())} nodos, ida y vuelta {"IDENTICA" if same else "DISTINTA"}')
        sys.exit(0 if ok else 1)
    if sys.argv[1] == 'tree':
        c = Cgpr(open(sys.argv[2], 'rb').read())
        for n, dep in c.walk():
            print('  ' * dep + n.name.decode('latin1'), [hex(c.components[i][0]) for _, i in n.comps])
