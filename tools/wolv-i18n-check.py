#!/usr/bin/env python3
# Wolverine PC port: checks the menus' translation table (src/port-wolv/wv-i18n.cpp).
#  1) every row has all 11 languages (0 missing), 2) every T("...") of the menus is in the table,
#  3) the printf specifiers (%d %s %u %.0f) match the Spanish key, 4) texts too long for their room:
#     a translation wider than 1.25x the widest of es/en even after the menu's 72 % shrink (1.74x) (labels and values <= 40 chars, where the room is fixed).
# Exit code 1 if 1-3 find anything; 4 is a list to look at (the menu shrinks long names to 72 % before clipping).
import re, sys, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'port-wolv')
LANGS = ['es', 'en', 'pt', 'fr', 'it', 'de', 'ja', 'zh', 'ko', 'ru', 'pl']
LIT = r'"((?:[^"\\]|\\.)*)"'
def dec(x): return bytes(x, 'utf-8').decode('unicode_escape').encode('latin1').decode('utf-8')
src = open(os.path.join(root, 'wv-i18n.cpp'), encoding='utf-8').read()
tab = src[src.index('const Row kRows[]'):src.index('// clang-format on')]
rows = [[dec(x) for x in re.findall(LIT, l)] for l in tab.split('\n') if l.startswith('\t{{')]
keys = {r[0] for r in rows}
def width(t):  # in em: CJK full width 1.0, Cyrillic 0.58, Latin 0.52, space / punctuation 0.3
    w = 0.0
    for c in t:
        o = ord(c)
        w += 1.0 if o >= 0x2E80 else 0.58 if 0x400 <= o < 0x500 else 0.3 if c in ' .,:;()/|\'' else 0.52
    return w
spec = lambda t: re.findall(r'%[-+0#]*\d*(?:\.\d+)?(?:ll|l|z)?[diuxXsfgcp]', t)
bad = 0
for r in rows:
    if len(r) != len(LANGS) or any(not x for x in r):
        bad += 1; print('MISSING', r[0], 'has', len(r), 'columns')
        continue
    for i, t in enumerate(r[1:], 1):
        if spec(t) != spec(r[0]): bad += 1; print('FORMAT', LANGS[i], r[0], '->', t)
missing_keys = 0
for f in ['wv-menu.cpp', 'wv-precompile.cpp']:
    s = open(os.path.join(root, f), encoding='utf-8').read()
    for m in re.finditer(r'\bT_?\(\s*((?:' + LIT + r'\s*)+)\)', s):
        k = ''.join(dec(x) for x in re.findall(LIT, m.group(1)))
        if k not in keys: missing_keys += 1; print('NOT IN TABLE', f, k)
    for m in re.finditer(r'Choice\s+\w+\[\]\s*=\s*\{(.*?)\};', s, re.S):  # option values shown through Items()
        for k in re.findall(r'\{\s*' + LIT + r'\s*,\s*' + LIT, m.group(1)):
            k = dec(k[1])
            if re.search(r'[a-záéíóúñ]{3}', k) and k not in keys: missing_keys += 1; print('NOT IN TABLE', f, k)
long = []
for r in rows:
    if len(r) != len(LANGS) or len(r[0]) > 40: continue
    room = max(3.0, max(width(r[0]), width(r[1])) * 1.25 + 0.6)
    for i, t in enumerate(r[2:], 2):
        if width(t) > room / 0.72: long.append((LANGS[i], r[0], t, round(width(t) / room, 2)))  # past the 72 % shrink: clipped
print(f'{len(rows)} strings x {len(LANGS)} languages; missing: {bad}; T() keys not in the table: {missing_keys}')
for lang in LANGS[1:]:
    print(f'  {lang}: {sum(1 for r in rows if len(r) == len(LANGS) and r[LANGS.index(lang)])}/{len(rows)}')
print(f'too long even shrunk to 72 % (> 1.74x es/en): {len(long)}')
for l in long: print('  LONG', *l)
sys.exit(1 if bad or missing_keys else 0)
