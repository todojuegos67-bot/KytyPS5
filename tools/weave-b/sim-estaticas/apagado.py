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
# (2g-2j) Ademas:
#   bloques "// ---- wolv-weave-b (2h) solo weave" ... "// ---- fin (2h)" -> fuera (y (17-12): la subida pequena)
#   if (cond) con una parte (&&) Weave::Active() o Weave::Enabled() (falsas sin el weave), submission.weave_seq != 0
#       (solo lo pone Enqueue con Weave::Enabled()) o found_id != nullptr (solo lo pasa un worker) -> fuera entera
#   el parametro nuevo ", BufferId* found_id [= nullptr]" de ObtainBufferNoCreate (solo lo llama el weave) -> fuera
#   (18/12 e) bloques "(18-12e) solo weave" y `const bool spliced = Weave::Active() && ...` / `if (!spliced) X` -> X
#   (18/12 c) y ", bool* modified [= nullptr]" (lo mismo); bloques "(18-12c) solo weave" ... "fin (18-12c)" -> fuera
#   #include de weaveTurn.h
#   Las puertas se quitan en los dos lados (la base de 2g, 61d1fe554, ya las tiene; 419e12b5d solo tiene las de (d)).
#   Siempre: public:/private: nuevos (no cambian el codigo).
#   (18/12 b) const auto walk_lock = WeaveProgram::GpuWalkLock(m) -> std::lock_guard walk_lock(m)
#   (wolv-weave-c, censo de dispatches) fuera: el #include de weave-dispatch-census.h, la linea
#       "const Weave::DispatchCensus::Scope census_(Weave::Active(), ...);" (con Active() falso no hace nada y la
#       profundidad del hilo sigue en 0), Weave::DispatchCensus::NoteDeferred(); y los bloques
#       if (Weave::DispatchCensus::Probing()) / if (Weave::DispatchCensus::t_state.depth != 0) (falsos con profundidad 0)
# Uso: apagado.py <arbol> <base> fichero...
import difflib, re, subprocess, sys
G2 = True  # (2g: siempre; --2g se acepta por compatibilidad)
argv = [a for a in sys.argv if a != '--2g']
W, BASE, files = argv[1], argv[2], argv[3:]
def strip_weave_blocks(s):
    s = re.sub(r'// ---- wolv-weave-b \((2f-b|2h|17-12|18-12c|18-12e|18-12f|18-12g)\) solo weave\n.*?// ---- fin \((2f-b|2h|17-12|18-12c|18-12e|18-12f|18-12g)\)\n', '', s, flags=re.S)
    # (wolv-weave-d) bloques solo del weave
    s = re.sub(r'// ---- wolv-weave-d solo weave\n.*?// ---- fin \(wolv-weave-d\)\n', '', s, flags=re.S)
    s = s.replace('if (!t_weave_recheck) WeaveNoteAbsent(desc);', 'WeaveNoteAbsent(desc);')
    # (wolv-weave-c, paso 3: escrituras de bufer como deuda) bloques solo del weave
    s = re.sub(r'// ---- wolv-weave-c \(paso 3\) solo weave\n.*?// ---- fin \(paso 3\)\n', '', s, flags=re.S)
    # (wolv-weave-c, pasos 4-5: dispatches en las parcelas) bloques solo del weave: WeaveDispatchDirect (solo tras
    # `if (Weave::OffGpuThread())`), sus #include, su declaracion y la rama de CommandProcessor::DispatchDirect (dentro de
    # `if (Weave::Active())`: sin el weave no se entra).
    s = re.sub(r'// ---- wolv-weave-c \((paso 5|pasos 4-5)\) solo weave\n.*?// ---- fin \((paso 5|pasos 4-5)\)\n', '', s, flags=re.S)
    # Solo weave en los dos lados: el puente de enlace de WeaveProgramReadsStill (f375f9dd5; solo lo llama el empalme)
    # y su nombre interno; y el candado de rangos que el arreglo de la pantalla negra quita (en la base estaba detras de
    # Weave::Active(): con el weave apagado, un unique_lock diferido sin coger = nada; la resta queda igual).
    s = re.sub(r'namespace Libs::Graphics \{\nbool WeaveProgramReadsStill\(const WeaveProgram::ReadLog& reads\) \{\n'
               r'\treturn WeaveProgramReadsStillImpl\(reads\);\n\}\n\} // namespace Libs::Graphics\n', '', s)
    s = s.replace('WeaveProgramReadsStillImpl', 'WeaveProgramReadsStill')
    # (18/12 e) CpOpReleaseMem: `const bool spliced = Weave::Active() && ...;` es false sin el weave: `if (!spliced) X` = X.
    s = re.sub(r'\tconst bool spliced = Weave::Active\(\) && WeaveTurn::SplicedFlush\(\);\n', '', s)
    s = s.replace('if (!spliced) cp.EmitGuestBarrier();', 'cp.EmitGuestBarrier();')
    # (18/12 b) El walk_mutex del hilo GPU con la espera medida: GpuWalkLock(m) sin Weave::Active() es
    # std::unique_lock(m) (lock() al construir, unlock() al salir), lo mismo que el std::lock_guard de la base.
    s = re.sub(r'const auto walk_lock = WeaveProgram::GpuWalkLock\(([^;]*?walk_mutex)\);', r'std::lock_guard walk_lock(\1);', s)
    s = re.sub(r'\{\s*(//[^\n]*\n\s*)*std::unique_lock weave_lock\(m_dirty_ranges_mutex, std::defer_lock\);\s*'
               r'if \(Weave::Active\(\)\) \[\[unlikely\]\] \{\s*weave_lock\.lock\(\);\s*\}\s*'
               r'(for \(const auto \[from, to\]: unwritten\) \{\s*m_gpu_modified_ranges\.Subtract\(from, to - from\);\s*\})\s*\}',
               r'\2', s)
    s = re.sub(r'#include "local/weave-dispatch-census\.h"[^\n]*\n', '', s)
    s = re.sub(r'\tconst Weave::DispatchCensus::Scope census_\(Weave::Active\(\), (true|false), IsAsyncComputeQueue\(\)\);[^\n]*\n', '', s)
    s = re.sub(r'\t*Weave::DispatchCensus::NoteDeferred\(\);[^\n]*\n', '', s)
    s = re.sub(r'\tif \((Weave::DispatchCensus::Probing\(\)|Weave::DispatchCensus::t_state\.depth != 0)\) \[\[unlikely\]\] \{[^\n]*\n(\t\t[^\n]*\n)*?\t\}\n', '', s)
    # (wolv-weave-c, 18-12g: computo sin crear) el emplace de pipelines de computo dentro de WeaveCompute::Publish (el
    # emplace de la base dentro de un Weave::Hold, no-op sin el weave), el Hold del borrado de NoteRtDispatch y el caso
    # de computo de GetNoCreate (solo la llama el weave: apagado-identico.sh comprueba sus llamadores).
    s = s.replace('WeaveCompute::Publish(m_compute_pipelines, compute_program.id, std::move(cached));',
                  'm_compute_pipelines.emplace(compute_program.id, std::move(cached));')
    s = re.sub(r'\t*const Weave::Hold weave_hold_; // wolv-weave-c \(18-12g\)[^\n]*\n', '', s)
    s = re.sub(r'\t*ShaderType stage = ShaderType::Pixel;\n(\t*)if constexpr \(std::is_same_v<InputInfo, ShaderVertexInputInfo>\) \{\n'
               r'\t*stage = input_info\.logical_stage;\n\t*\} else if constexpr \(std::is_same_v<InputInfo, ShaderComputeInputInfo>\) \{\n'
               r'(\t*//[^\n]*\n)?\t*stage = ShaderType::Compute;\n\t*\}\n',
               '\\1static_assert(!std::is_same_v<InputInfo, ShaderComputeInputInfo>, "(2d): solo draws");\n'
               '\\1ShaderType stage = ShaderType::Pixel;\n\\1if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {\n'
               '\\1\\tstage = input_info.logical_stage;\n\\1}\n', s)
    return s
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
        if G2 and p in (['Weave', '::', 'Active', '(', ')'], ['Weave', '::', 'Enabled', '(', ')'],
                 ['submission', '.', 'weave_seq', '!', '=', '0'], ['found_id', '!', '=', 'nullptr']): return True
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
        if G2 and t[i:i+4] == [',', 'BufferId', '*', 'found_id']:
            i += 4
            if t[i:i+2] == ['=', 'nullptr']: i += 2
            continue
        # (18/12 c) el parametro nuevo ", bool* modified [= nullptr]" de ObtainBufferNoCreate (solo lo pasa el weave)
        if G2 and t[i:i+4] == [',', 'bool', '*', 'modified']:
            i += 4
            if t[i:i+2] == ['=', 'nullptr']: i += 2
            continue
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
            ['#', 'include', '"graphics/host_gpu/renderer/weaveImageDebts.h"'],
            ['#', 'include', '"graphics/guest_gpu/weaveTurn.h"'],
            ['#', 'include', '"graphics/host_gpu/renderer/pipeline/weaveComputeLookup.h"']]
fail = 0
for f in files:
    old_text = subprocess.run(['git', '-C', W, 'show', f'{BASE}:{f}'], capture_output=True, text=True, check=True).stdout
    old = ungate(tokens(strip_comments(strip_weave_blocks(old_text)))) if G2 else tokens(strip_comments(old_text))
    new = ungate(tokens(strip_comments(strip_weave_blocks(open(f'{W}/{f}').read()))))
    bad = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag == 'equal': continue
        if tag == 'insert' and set(new[j1:j2]) <= {'{', '}'}: continue
        if tag == 'insert' and set(new[j1:j2]) <= {'public', 'private', ':'}: continue
        if tag == 'insert' and any(new[j1:j2] == x for x in INCLUDES): continue
        if tag == 'insert' and len(new[j1:j2]) % 3 == 0 and all(new[j1+k:j1+k+3] in INCLUDES for k in range(0, j2 - j1, 3)): continue
        bad.append((tag, ' '.join(old[i1:i2])[:120], ' '.join(new[j1:j2])[:120]))
    gates = sum(1 for x in tokens(open(f'{W}/{f}').read()) if x in ('OffGpuThread', 'KeepsOut'))
    if bad:
        fail = 1; print(f'{f}: {len(bad)} cambios que no son puertas'); [print('   ', b) for b in bad[:8]]
    else:
        print(f'ok  {f}: {gates} puertas; sin ellas, el texto de {BASE}')
sys.exit(fail)
