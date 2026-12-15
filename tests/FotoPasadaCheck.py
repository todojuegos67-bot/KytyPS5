#!/usr/bin/env python3
# (kyty-base-multihilo, paso 6b, docs §28) Que paquetes cambian el estado del procesador que compara la foto
# (CommandProcessor::SameState: m_ctx, m_ucfg, m_sh_ctx, indices, instancias, contadores, predicacion, push de contexto)
# y la PASADA DE ESTADO NO ejecuta (StatePassRuns). Busqueda estatica a un nivel: el manejador (pm4Handlers.cpp) y los
# metodos de CommandProcessor que llama (graphicsRun.cpp). Lo que salga es una diferencia PREVISTA entre la foto y la serie
# que KYTY_MT_VERIFICA=1 medira en el juego. Control: quitar NUM_INSTANCES de StatePassRuns lo hace aparecer. Los SET_*_REG
# van por tablas de funciones (g_hw_*_func): no se siguen aqui (la pasada SI los ejecuta); los NOP con tipo R tampoco.
# uso: python3 -I tests/FotoPasadaCheck.py [raiz]
import re
import sys

raiz = sys.argv[1] if len(sys.argv) > 1 else '.'
gr = open(raiz + '/src/graphics/guest_gpu/graphicsRun.cpp').read()
hd = open(raiz + '/src/graphics/guest_gpu/command_processor/pm4Handlers.cpp').read()
ds = open(raiz + '/src/graphics/guest_gpu/command_processor/pm4Dispatch.cpp').read()

mapa = re.findall(r'g_cp_op_func\[Pm4::(IT_\w+)\]\s*=\s*(\w+);', ds)


def corre_pasada(texto):
    i = texto.index('static bool StatePassRuns(')
    cuerpo = texto[i:texto.index('\n}\n', i)]
    return set(re.findall(r'case Pm4::(IT_\w+):', cuerpo)), cuerpo


def cuerpo_de(texto, cabecera):
    i = texto.find(cabecera)
    if i < 0:
        return ''
    j = texto.index('{', i)
    n = 0
    for k in range(j, len(texto)):
        n += texto[k] == '{'
        n -= texto[k] == '}'
        if n == 0:
            return texto[j:k + 1]
    return ''


ESTADO = re.compile(r'\bm_(num_instances|index_type_and_size|index_buffer_size|index_base_addr|draw_indirect_args_base_addr|'
                    r'dispatch_indirect_args_base_addr|de_count|ce_count|predicate_skip|synthetic_occlusion_counter|'
                    r'context_state_pushed|user_data_marker|draw_run_skip)\s*(=(?!=)|\+\+|\+=)|\bm_(ctx|ucfg|sh_ctx|saved_ctx)\.Set|'
                    r'\+\+m_(de_count|ce_count|synthetic_occlusion_counter)')
CP_ESTADO = re.compile(r'cp\.Get(Ctx|Ucfg|ShCtx)\(\)\.Set|cp\.(SetIndexType|ApplyContextStateOperation)\(')


def escribe(handler):
    b = cuerpo_de(hd, 'KYTY_CP_OP_PARSER(' + handler + ')')
    if not b:
        b = cuerpo_de(hd, 'uint32_t ' + handler + '(')
    pruebas = []
    if CP_ESTADO.search(b):
        pruebas.append(handler + ': ' + CP_ESTADO.search(b).group(0))
    for m in sorted(set(re.findall(r'cp\.(\w+)\(', b))):
        mb = cuerpo_de(gr, 'CommandProcessor::' + m + '(')
        x = ESTADO.search(mb)
        if x:
            pruebas.append('CommandProcessor::' + m + ': ' + x.group(0))
    return pruebas


def informe(pasa):
    riesgos = []
    for op, h in mapa:
        if op in pasa:
            continue
        p = escribe(h)
        if p:
            riesgos.append((op, h, p))
    return riesgos


pasa, _ = corre_pasada(gr)
r = informe(pasa)
print(f'opcodes con manejador: {len(mapa)}, que corre la pasada: {len(pasa)}')
print(f'cambian estado de la foto y la pasada NO los ejecuta (diferencia prevista; la mide KYTY_MT_VERIFICA=1): {len(r)}')
for op, h, p in r:
    print(f'  {op} ({h}): ' + '; '.join(p[:3]))
# (pg6, revision del log 20261215-202444) NOP R_ZERO con marcador 0x6875xxxx (CpOpMarker): los ids que cambian el estado
# (SetUserDataMarker) tienen que ser los que aplica la pasada de la foto (FotoMtMarcador).
mk = cuerpo_de(hd, 'KYTY_CP_OP_PARSER(CpOpMarker)')
ids_serie = set(int(x, 16) for x in re.findall(r'case (0x[0-9a-f]+): cp\.SetUserDataMarker', mk))
fm = cuerpo_de(gr, 'bool CommandProcessor::FotoMtMarcador(')
ids_foto = set(int(x, 16) for x in re.findall(r'if \(id == (0x[0-9a-f]+)\) return SetUserDataMarker', fm))
marcadores_ok = ids_serie == ids_foto and len(ids_serie) != 0
print(f'marcadores de user data que cambian estado en la serie {sorted(ids_serie)}, que aplica la pasada de la foto {sorted(ids_foto)}:',
      'IGUALES' if marcadores_ok else 'DISTINTOS')
# control: quitar NUM_INSTANCES de la pasada tiene que aparecer
control = informe(pasa - {'IT_NUM_INSTANCES'})
det = any(op == 'IT_NUM_INSTANCES' for op, _, _ in control)
print('control (NUM_INSTANCES fuera de la pasada):', 'detectado' if det else 'NO detectado')
print('OK' if det and marcadores_ok else 'FALLO')
sys.exit(0 if det and marcadores_ok else 1)
