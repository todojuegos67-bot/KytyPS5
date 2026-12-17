#!/usr/bin/env python3
# wolv-weave-b (2e): apagado = identico de las puertas de las estaticas. En cada fichero del draw se quitan las
# puertas (que sin Weave::Active() valen: OffGpuThread() false, KeepsOut() false) y los comentarios; lo que queda,
# sin espacios, tiene que ser el texto de antes de 2e salvo llaves (un bloque nuevo cuya condicion es la puerta).
# Uso: apagado.py <arbol> <base> fichero...
import difflib, re, subprocess, sys
W, BASE, files = sys.argv[1], sys.argv[2], sys.argv[3:]
def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    return '\n'.join(re.sub(r'//[^"\n]*$', '', l) for l in s.split('\n'))
def tokens(s):
    return re.findall(r'"(?:\\.|[^"\\])*"|[A-Za-z_0-9]+|::|&&|\|\||\S', s)
G_OFF, G_KEEP = ['!', 'Weave', '::', 'OffGpuThread', '(', ')'], ['!', 'Weave', '::', 'KeepsOut', '(']
def ungate(t):
    out, i = [], 0
    while i < len(t):
        # if ( Weave::KeepsOut("r") ) [[unlikely]] { return [x] ; }   -> nada (con la puerta false no hace nada)
        if t[i:i+5] == ['if', '(', 'Weave', '::', 'KeepsOut']:
            j = t.index('}', i); body = t[i:j+1]
            if 'return' in body and body.count('{') == 1: i = j + 1; continue
        # if ( ! Weave::OffGpuThread ( ) ) {  -> {   (bloque nuevo: sus llaves se toleran abajo)
        if t[i:i+2] == ['if', '('] and t[i+2:i+8] == G_OFF and t[i+8:i+10] == [')', '{']:
            out.append('{'); i += 10; continue
        # cond && !Weave::OffGpuThread() / !Weave::OffGpuThread() && cond / Weave::OffGpuThread() || cond
        if t[i:i+6] == G_OFF and i + 6 < len(t) and t[i+6] == '&&': i += 7; continue
        if t[i] == '&&' and t[i+1:i+7] == G_OFF: i += 7; continue
        if t[i] == '||' and t[i+1:i+6] == G_OFF[1:]: i += 6; continue
        if t[i:i+5] == G_OFF[1:] and t[i+5] == '||': i += 6; continue
        if t[i] == '&&' and t[i+1:i+6] == G_KEEP:
            j = i + 6
            while t[j] != ')': j += 1
            i = j + 1; continue
        out.append(t[i]); i += 1
    return out
fail = 0
for f in files:
    old = tokens(strip_comments(subprocess.run(['git', '-C', W, 'show', f'{BASE}:{f}'], capture_output=True, text=True, check=True).stdout))
    new = ungate(tokens(strip_comments(open(f'{W}/{f}').read())))
    bad = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag == 'equal': continue
        if tag == 'insert' and set(new[j1:j2]) <= {'{', '}'}: continue
        bad.append((tag, ' '.join(old[i1:i2])[:120], ' '.join(new[j1:j2])[:120]))
    gates = sum(1 for x in tokens(open(f'{W}/{f}').read()) if x in ('OffGpuThread', 'KeepsOut'))
    if bad:
        fail = 1; print(f'{f}: {len(bad)} cambios que no son puertas'); [print('   ', b) for b in bad[:8]]
    else:
        print(f'ok  {f}: {gates} puertas; sin ellas, el texto de {BASE}')
sys.exit(fail)
