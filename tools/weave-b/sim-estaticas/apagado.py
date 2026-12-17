#!/usr/bin/env python3
# wolv-weave-b (2e, 2f): apagado = identico de las puertas del weave. En cada fichero se quitan las puertas (que sin
# Weave::Active() valen: OffGpuThread() false, KeepsOut() false) y los comentarios; lo que queda, sin espacios, tiene
# que ser el texto de la base salvo llaves (un bloque nuevo cuya condicion es la puerta) y el #include de weave.h.
# Puertas que entiende:
#   if (<puerta verdadera solo en un hilo del weave>) [[unlikely]] { ... }  / ... ;   -> fuera entera
#       (Weave::OffGpuThread(), x == nullptr && Weave::OffGpuThread(), y cualquier condicion con && Weave::KeepsOut(..))
#   if (!Weave::OffGpuThread()) [[likely]] stmt;  -> stmt      if (!Weave::OffGpuThread()) {  -> {
#   cond && !Weave::OffGpuThread()  /  cond || Weave::OffGpuThread()  -> cond      (y al reves)
#   x.load(std::memory_order_acquire) / x.store(v, std::memory_order_release)  -> x / x = v   (x en ATOMIC)
# (2f-b) Ademas:
#   bloques entre "// ---- wolv-weave-b (2f-b) solo weave" y "// ---- fin (2f-b)" (funciones y miembros nuevos que solo
#       llama el weave: apagado-identico.sh comprueba sus llamadores) -> fuera
#   Weave::OffGpuThread() ? A : B  -> B
#   x.Binding() / x->Binding()  -> x.binding / x->binding   (Image::Binding: sin el weave devuelve `binding`)
#   WeaveTryGetImage -> m_slot_images.try_get      (sin el weave, la misma llamada)
#   WeaveRendererMutex(m_context) -> m_context.GetMutex()   (sin el weave, el mismo mutex)
#   #include de weave.h, weave-draw.h y weaveImageDebts.h
# Uso: apagado.py <arbol> <base> fichero...
import difflib, re, subprocess, sys
W, BASE, files = sys.argv[1], sys.argv[2], sys.argv[3:]
def strip_weave_blocks(s):
    return re.sub(r'// ---- wolv-weave-b \(2f-b\) solo weave\n.*?// ---- fin \(2f-b\)\n', '', s, flags=re.S)
def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    return '\n'.join(re.sub(r'//[^"\n]*$', '', l) for l in s.split('\n'))
def tokens(s):
    return re.findall(r'"(?:\\.|[^"\\])*"|[A-Za-z_0-9]+|::|&&|\|\||\S', s)
G_OFF, G_KEEP = ['!', 'Weave', '::', 'OffGpuThread', '(', ')'], ['!', 'Weave', '::', 'KeepsOut', '(']
POS_OFF = G_OFF[1:]
ATOMIC = {'m_initialized'}  # (2f) FaultManager::m_initialized: bool -> std::atomic<bool> (un worker lo lee)
def match(t, i, open_, close):
    d = 0
    for j in range(i, len(t)):
        if t[j] == open_: d += 1
        elif t[j] == close:
            d -= 1
            if d == 0: return j
    raise ValueError('sin cierre')
def top_and(cond):
    parts, d, cur = [], 0, []
    for x in cond:
        if x in '([': d += 1
        elif x in ')]': d -= 1
        if x == '&&' and d == 0: parts.append(cur); cur = []
        else: cur.append(x)
    parts.append(cur)
    return parts
def weave_only(cond):  # verdadera solo en un hilo del weave (con el weave apagado, falsa)
    for p in top_and(cond):
        if p == POS_OFF: return True
        if p[:4] == ['Weave', '::', 'KeepsOut', '(']: return True
    return False
def skip_attr(t, j):
    while t[j:j+2] == ['[', '['] and t[j+3:j+5] == [']', ']'] and t[j+2] in ('likely', 'unlikely'): j += 5
    return j
def skip_stmt(t, j):
    if t[j] == '{': return match(t, j, '{', '}') + 1
    d = 0
    while not (t[j] == ';' and d == 0):
        if t[j] in '({[': d += 1
        elif t[j] in ')}]': d -= 1
        j += 1
    return j + 1
def ungate(t):
    out, i = [], 0
    while i < len(t):
        if t[i:i+2] == ['if', '(']:
            k = match(t, i + 1, '(', ')')
            cond = t[i+2:k]
            if weave_only(cond):
                i = skip_stmt(t, skip_attr(t, k + 1)); continue
            if cond == G_OFF:
                j = skip_attr(t, k + 1)
                if t[j] == '{': out.append('{'); i = j + 1; continue
                i = j; continue  # if (!Weave::OffGpuThread()) stmt;  -> stmt
        # (2f-b) Weave::OffGpuThread() ? A : B -> B
        if t[i:i+5] == POS_OFF and i + 5 < len(t) and t[i+5] == '?':
            j, d, q = i + 6, 0, 0
            while True:
                if t[j] in '([{': d += 1
                elif t[j] in ')]}': d -= 1
                elif t[j] == '?' and d == 0: q += 1
                elif t[j] == ':' and d == 0:
                    if q == 0: break
                    q -= 1
                j += 1
            i = j + 1; continue
        if t[i:i+3] == ['Binding', '(', ')'] and out and out[-1] in ('.', '>'): out.append('binding'); i += 3; continue
        if t[i] == 'WeaveTryGetImage': out += ['m_slot_images', '.', 'try_get']; i += 1; continue
        if t[i:i+4] == ['WeaveRendererMutex', '(', 'm_context', ')']: out += ['m_context', '.', 'GetMutex', '(', ')']; i += 4; continue
        # cond && !Weave::OffGpuThread() / !Weave::OffGpuThread() && cond / Weave::OffGpuThread() || cond
        if t[i:i+6] == G_OFF and i + 6 < len(t) and t[i+6] == '&&': i += 7; continue
        if t[i] == '&&' and t[i+1:i+7] == G_OFF: i += 7; continue
        if t[i] == '||' and t[i+1:i+6] == POS_OFF: i += 6; continue
        if t[i:i+5] == POS_OFF and t[i+5] == '||': i += 6; continue
        if t[i] == '&&' and t[i+1:i+6] == G_KEEP:
            j = i + 6
            while t[j] != ')': j += 1
            i = j + 1; continue
        # un bool hecho atomico (solo los de ATOMIC): .load(acquire) -> nada; .store(v, release) -> = v
        if out and out[-1] in ATOMIC and t[i:i+7] == ['.', 'load', '(', 'std', '::', 'memory_order_acquire', ')']: i += 7; continue
        if out and out[-1] in ATOMIC and t[i:i+3] == ['.', 'store', '('] and t[i+4:i+9] == [',', 'std', '::', 'memory_order_release', ')']:
            out += ['=', t[i+3]]; i += 9; continue
        out.append(t[i]); i += 1
    return out
INCLUDES = [['#', 'include', '"local/weave.h"'], ['#', 'include', '"local/weave-draw.h"'],
            ['#', 'include', '"graphics/host_gpu/renderer/weaveImageDebts.h"']]
fail = 0
for f in files:
    old = tokens(strip_comments(subprocess.run(['git', '-C', W, 'show', f'{BASE}:{f}'], capture_output=True, text=True, check=True).stdout))
    new = ungate(tokens(strip_comments(strip_weave_blocks(open(f'{W}/{f}').read()))))
    bad = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag == 'equal': continue
        if tag == 'insert' and set(new[j1:j2]) <= {'{', '}'}: continue
        if tag == 'insert' and any(new[j1:j2] == x for x in INCLUDES): continue
        if tag == 'insert' and len(new[j1:j2]) % 3 == 0 and all(new[j1+k:j1+k+3] in INCLUDES for k in range(0, j2 - j1, 3)): continue
        bad.append((tag, ' '.join(old[i1:i2])[:120], ' '.join(new[j1:j2])[:120]))
    gates = sum(1 for x in tokens(open(f'{W}/{f}').read()) if x in ('OffGpuThread', 'KeepsOut'))
    if bad:
        fail = 1; print(f'{f}: {len(bad)} cambios que no son puertas'); [print('   ', b) for b in bad[:8]]
    else:
        print(f'ok  {f}: {gates} puertas; sin ellas, el texto de {BASE}')
sys.exit(fail)
