#!/usr/bin/env python3
"""Adds the port's settings to the game's Options > Display page (uistartmenu.cgpr) by cloning its own items:
FilmGrain (bool: Settings_Int + BooleanDataSource + UISetting_bool) and VisualMode (int with named options:
IntegerDataSource + UISetting_int). Same-length key strings; new GUIDs; components that hold a replaced string or a GUID
of the cloned subtree are duplicated, the rest shared by index (as the file already does)."""
import struct, sys, os, hashlib, copy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cgpr import Cgpr, Node, leb_enc, Reader

def f1(s):
    v = 0x811c9dc5
    for ch in s.encode(): v = ((ch ^ v) * 0x1000193) & 0xffffffff
    return v
H = {n: f1(n) for n in ['Key', 'Value', 'Description', 'MinValue', 'MaxValue', 'DefaultValue', 'Const_int', 'Const_bool',
                        'Loc_string', 'UISetting_int', 'UIKey_int']}
NAME = 0xeb93826d          # the UIKey_int name property
P_STEP, P_SETTING = 0x8d03b720, 0xc1277787
P_SETTING_SUB = 0x709828bc
P_OPTIONS = 0xbe5e3fad
P_LOC_A, P_LOC_B = 0x9ea8be9e, 0xc7771387
P_INTS = 0x3b8e9522        # IntegerDataSource's list

def lstr(s): b = s.encode(); return leb_enc(len(b)) + b
def props(lst):
    out = bytearray(struct.pack('<H', len(lst)))
    for h, p in lst: out += struct.pack('<I', h) + leb_enc(len(p)) + p
    return bytes(out)
def typed(t, lst): return struct.pack('<I', t) + props(lst)
def const_int(v): return typed(H['Const_int'], [(H['Value'], struct.pack('<i', v))])
def uikey(name): return typed(H['UIKey_int'], [(NAME, lstr(name))])
def loc(key, b_val): return typed(H['Loc_string'], [(H['Key'], lstr(key)), (P_LOC_A, b'\0\0\0\0'), (P_LOC_B, b_val)])

def parse_props(b):
    n = struct.unpack_from('<H', b, 0)[0]; r = Reader(b); r.o = 2; out = []
    for _ in range(n):
        h = r.u32(); out.append((h, r.take(r.leb())))
    if r.o != len(b): raise ValueError('props')
    return out

def comp_split(b):  # u32 subclass, LEB size, props, tail
    r = Reader(b); sub = r.u32(); sz = r.leb(); body = r.take(sz); return sub, body, b[r.o:]
def comp_join(sub, body, tail): return struct.pack('<I', sub) + leb_enc(len(body)) + body + tail

def int_datasource(old_body, key, default, labels, loc_b):
    """IntegerDataSource body: the template's entry with our key, default, range and option labels."""
    top = parse_props(old_body)
    assert len(top) == 1 and top[0][0] == P_INTS
    entries = top[0][1]
    n = struct.unpack_from('<H', entries, 0)[0]; assert n == 1
    entry = parse_props(entries[2:])
    out = []
    for h, p in entry:
        if h == H['Key']: p = uikey(key)
        elif h == P_SETTING:
            p = typed(H['UISetting_int'], [(H['Key'], uikey(key)), (P_SETTING_SUB, b'\0\0\0\0'), (H['DefaultValue'], const_int(default))])
        elif h == H['MinValue']: p = const_int(0)
        elif h == H['MaxValue']: p = const_int(len(labels) - 1)
        elif h == P_OPTIONS:
            arr = bytearray(struct.pack('<H', len(labels)))
            for i, l in enumerate(labels): arr += props([(H['Value'], const_int(i)), (H['Description'], loc(l, loc_b))])
            p = bytes(arr)
        out.append((h, p))
    return props([(P_INTS, struct.pack('<H', 1) + props(out))])

def walk(n):
    yield n
    for k in n.kids: yield from walk(k)

def find(nodes, name):
    for n in nodes:
        for x in walk(n):
            if x.name == name: return x

def find_parent(nodes, child):
    for n in nodes:
        for x in walk(n):
            if child in x.kids: return x

class Cloner:
    def __init__(self, c, seed=b'kyty-port-menu'):
        self.c, self.seed, self.n = c, seed, 0
    def guid(self, old):
        self.n += 1
        return hashlib.md5(self.seed + old + struct.pack('<I', self.n)).digest()
    def clone(self, tmpl, new_name, strings, edit=None):
        """strings: {old: new} (same length). edit(comp_index, sub, body) -> new body or None."""
        for o, nw in strings.items(): assert len(o) == len(nw), (o, nw)
        gmap = {}
        for x in walk(tmpl):
            gmap[x.guid] = self.guid(x.guid)
            for g, _ in x.comps: gmap[g] = self.guid(g)
        cmap = {}
        def comp(i):
            if i in cmap: return cmap[i]
            t, b = self.c.components[i]
            nb = b
            for o, nw in strings.items(): nb = nb.replace(lstr(o), lstr(nw))
            for o, nw in gmap.items(): nb = nb.replace(o, nw)
            if edit:
                sub, body, tail = comp_split(nb)
                e = edit(i, sub, body)
                if e is not None: nb = comp_join(sub, e, tail)
            if nb == b: cmap[i] = i
            else:
                self.c.components.append((t, nb)); cmap[i] = len(self.c.components) - 1
            return cmap[i]
        def cl(x):
            name = new_name if x is tmpl else x.name
            return Node(gmap[x.guid], name, x.flags, [(gmap[g], comp(i)) for g, i in x.comps], [cl(k) for k in x.kids])
        return cl(tmpl)

def pad(s, n):
    assert len(s) <= n, (s, n)
    return s + '_' * (n - len(s))

# The port's rows: (id, kind, label key base, options or None, default)
ROWS = [
    ('TEXTURAS', 'int', 5), ('DISTANCIA', 'int', 5), ('SOMBRAS', 'int', 4), ('DETALLE', 'int', 5),
    ('FILTRADO16', 'bool', 0), ('TEXNITIDAS', 'int', 3), ('REFLEJOS', 'int', 4), ('DESVANECER', 'int', 4),
    ('NITIDEZAA', 'int', 5), ('DESENFOQUE', 'bool', 0), ('BLOOM', 'bool', 0), ('PROFUNDIDAD', 'bool', 0),
    ('VINETA', 'bool', 0), ('ADAPTACION', 'bool', 0), ('IBL', 'int', 2), ('TESELADO', 'int', 5),
]

def setting_key(rid, n): return pad('SP_' + rid, n)          # the store key (FNV-1a of it is what the port looks up)

def apply(data, defaults=None):
    defaults = defaults or {}
    c = Cgpr(data)
    cl = Cloner(c)
    page_item = find(c.nodes, b'FilmGrain')
    menu = find_parent(c.nodes, page_item)
    assert menu is not None and menu.name == b'MenuContents'
    tb, ti = find(c.nodes, b'FilmGrain'), find(c.nodes, b'VisualMode')
    keys = {}
    for rid, kind, nopt in ROWS:
        if kind == 'bool':
            k = setting_key(rid, len('Setting_GameplayFilmGrain'))
            strings = {'Setting_GameplayFilmGrain': k,
                       'SETTINGS_TOOLTIP_DISPLAY_FILM_GRAIN': pad('SP_T_' + rid, 35),
                       'UI_PHOTO_MODE_FILTER_FILM_GRAIN': pad('SP_E_' + rid, 31)}
            dflt = 1 if defaults.get(rid, 1) else 0
            def edit(i, sub, body, dflt=dflt):
                cb = struct.pack('<I', H['Const_bool'])
                # the BooleanDataSource's DefaultValue: Const_bool Value 00 -> ours
                at = body.find(cb + struct.pack('<H', 1) + struct.pack('<I', H['Value']) + b'\x01')
                if sub == f1('BooleanDataSource') and at >= 0:
                    j = at + 4 + 2 + 4 + 1
                    return body[:j] + bytes([dflt]) + body[j + 1:]
                return None
            node = cl.clone(tb, ('SP_' + rid).encode(), strings, edit)
        else:
            k = setting_key(rid, len('Setting_VisualMode'))
            strings = {'Setting_VisualMode': k,
                       'SETTINGS_TOOLTIP_DISPLAY_VISUAL_MODE': pad('SP_T_' + rid, 36),
                       'SETTINGS_ENTRY_VISUAL_MODE': pad('SP_E_' + rid, 26)}
            labels = [f'SP_O_{rid}_{i}' for i in range(nopt)]
            dflt = int(defaults.get(rid, 0))
            def edit(i, sub, body, k=k, labels=labels, dflt=dflt):
                if sub != f1('IntegerDataSource'): return None
                locb = struct.pack('<I', 0x29e0cfbe)
                return int_datasource(body, k, dflt, labels, locb)
            node = cl.clone(ti, ('SP_' + rid).encode(), strings, edit)
        keys[rid] = k
        menu.kids.append(node)
    return c.write(), keys

if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    out, keys = apply(open(src, 'rb').read())
    open(dst, 'wb').write(out)
    for r, k in keys.items(): print(r, k, hex(f1(k)))
