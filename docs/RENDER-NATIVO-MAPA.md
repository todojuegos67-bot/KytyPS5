# Mapa completo para el render nativo de Demon's Souls (PPSA01341 01.007.000)

Objetivo del mapa: que el render nativo (grabar Vulkan directamente desde las funciones del motor que construyen los
draws, al estilo Unleashed Recompiled) se pueda repartir por pases entre varios agentes. Todo lo que dice "G" está leído
con Ghidra en este eboot (proyecto `projelf_par1`, direcciones = las del juego, sin desplazamiento); "E" = código del
emulador en este repo; "L" = medido en logs (documento citado); "inferido" = deducido del código pero no comprobado en
ejecución. Las cifras por pase que faltan se sacan con `KYTY_NATIVE_RENDER=map` + `f5/mapa/mapa-logs.py` (ya existe).

Scripts Ghidra nuevos (en `/home/claude/gh/scripts`, reutilizables): `AgcMap.java` (todas las importaciones Agc y las
funciones de la copia estática de Agc con llamadores/llamados), `RenderJobs.java` (cada llamada a
`RunFunctionAsRenderJob` con nombre, función y flags), `Callees.java`, `Cont.java`, `Imm.java`, `PtrSearch.java`.
Datos previos reutilizados: `f5out/mapa/frame-map.json` (117 ámbitos de perfilador, 70 nombres; = `src/native/pass-table.inc`).

---

## 0. Las cuatro capas (de abajo arriba)

| Capa | Rango | Qué es | Gancho natural para el render nativo |
|---|---|---|---|
| A. Importaciones Agc | PLT `0x1e76xxx`/`0x1e77xxx`, punteros `0x26d3xxx`, externos `0x3771xxx` | `sce::Agc::*` de la librería: escriben el PM4 (aquí: `src/libs/agc.cpp`, E) | Ya enganchadas: son el HLE del emulador |
| B. Copia estática de Agc en el eboot | `0x1d064b0`–`0x1d31850` (217 funciones, G) | Envoltorios de draw/dispatch (comprueban el modificador y saltan a la importación), el *binder* de user data, los bloques de registros indirectos, barreras/etiquetas, limpiezas por compute | port2 ya compara bytes de 18 de ellas (`src/local/port2.h`) |
| C. Contexto del motor (`CRenderContext` / `CComputeContext`) | `0x900e00`–`0x91ff00` (G) | Estado cacheado del motor: SetShaders, SetRenderTargets, viewport, blend/depth, draw, dispatch, etiquetas, esperas, submit | Aquí se engancha cada draw con TODO su estado en objetos del motor (sin PM4) |
| D. Pases del motor | `0x994000`–`0xab7000` (G) | Funciones de pase lanzadas por `RunFunctionAsRenderJob 0xa04ed0`, listas de geometría `0xab57d0`, XPR `0xab6080` | Sustituir el pase entero (el marco `src/native/frame-graph.h`) |

Objeto central (G): el `CRenderContext` (`ctx`, 0x208 bytes, construido por `0x911100`, pedido por
`RequestNewRenderContext` `0x903690`/`0x9035e0`). `*ctx` = el `sce::Agc::DrawCommandBuffer` + binder (B):
`+0x38` = 4 etapas de 0x70 bytes (`0x1d0edf0(binder+0x38, etapa)`), `+0x1f8` = constructor del bloque de registros
indirectos (CX). Campos del ctx que usa el motor: `+0x8` bits "sucio", `+0xc` máscara sucia por estado, `+0x60..+0x98`
caché de blend por MRT (8), `+0xa8..+0xbc` viewport, `+0xd8..+0xe0` depth-stencil, `+0x198` (`[0x33]`) búfer de índices,
`+0x1a0` (`[0x34]`) tamaño de índice, `+0x1a4` tipo de primitiva, `+0x1b0`/`+0x1b8` (`[0x36]`/`[0x37]`) PS/VS actuales.

---

## 1. Funciones que escriben comandos (capas A, B y C)

### 1.1 Draws y dispatches (capa B: envoltorios → importación)

Todos comprueban un bit del modificador y, si está, saltan a la importación (G, decompilado). "Gancho" = qué tiene ya
el emulador en ese punto (E).

| Dirección | Función | Comprueba | Importación → PM4 que escribe (E, agc.cpp) | Argumentos (SysV) | Llamadores (G) | Gancho existente |
|---|---|---|---|---|---|---|
| `0x1d0b110` | DrawIndexIndirect | `r8d & 0xe0000000` | `AgcDcbDrawIndexIndirect` → `DRAW_INDEX_INDIRECT` (5 dw) | dcb, data_offset, modifier | 5 sitios en 5 fns (XPR `0xad8bc0`, …) | port2 (marcador tras el draw), render1 (`0xad8bc0`), native-xpr/table-xpr |
| `0x1d0b070` | DrawIndexOffset | `ecx & 0xe0000000` | `AgcDcbDrawIndexOffset` → `DRAW_INDEX_OFFSET_2` | dcb, offset, count, modifier | 4 / 3 fns (`0x914360`, `0x914430`) | port2, port-r (verificación) |
| `0x1d0b050` | DrawIndexAuto | `edx & 0xe0000000` | `AgcDcbDrawIndexAuto` → `DRAW_INDEX_AUTO` | dcb, count, modifier | 2 (+1 interno) (`0x913bb0`, `0x914510`) | port2 |
| `0x1d0b080` | DrawIndirect | `edx & 0xe0000000` | `AgcDcbDrawIndirect` → `DRAW_INDIRECT` | dcb, data_offset, modifier | 2 | port2 |
| `0x1d0b0d0` | DrawIndexIndirectMulti | arg6 `& 0xe0000000` | `AgcDcbDrawIndexIndirectMulti` → `DRAW_INDEX_INDIRECT_MULTI` (10 dw) | dcb, off, count_addr?, …, modifier | 1 (`0xa2a150`, vía `0xab57d0`) | port2 |
| `0x1d0a900` | Dispatch (DCB o ACB) | `r8b & 1` | `AgcCbDispatch` → `DISPATCH_DIRECT` | cb, x, y, z, modifier | **238 sitios / 201 fns** | port2 |
| `0x1d0b040` | DispatchIndirect DCB | `dl & 1` | `AgcDcbDispatchIndirect` → `DISPATCH_INDIRECT` | dcb, off, modifier | 40 / 34 | port2 |
| `0x1d0ab80` | DispatchIndirect ACB | `dl & 1` | `AgcAcbDispatchIndirect` → `DISPATCH_INDIRECT` | acb, off, modifier | 36 / 31 | port2 |
| `0x1d0b1b0` / `0x1d0b1c0` | SetBaseIndirectArgs (draw=1 / dispatch=0) | – | `AgcDcbSetBaseIndirectArgs` → `SET_BASE` | dcb, dirección | 40/34 y 9/9 | no |
| `0x1d0b1f0` | SetIndexBuffer (thunk) | – | `AgcDcbSetIndexBuffer` → `INDEX_BASE` | dcb, addr | 3 | no |
| `0x1d0b200` | SetIndexCount (thunk) | – | `AgcDcbSetIndexCount` → `INDEX_BUFFER_SIZE` | dcb, n | 3 | no |
| `0x1d0b210` | SetNumInstances (thunk) | – | `AgcDcbSetNumInstances` → `NUM_INSTANCES` | dcb, n | 9 / 9 | no |
| `0x1d0b1e0` | `AgcUnknownKRzWekV120` = tamaño de índice | – | `SET_UCONFIG_REG_INDEX` de `VGT_INDEX_TYPE` (0x243) (E) | dcb, 16/32 bits, 0, 0 | 7 / 7 | no |

### 1.2 User data, constantes y recursos (binder, capa B) — cómo llegan V#/T#/S# a cada draw

El binder no escribe paquetes completos: reserva un "hueco" de user data y lo rellena hasta el draw (G; ya descrito en
`src/local/port2.h`). Por etapa (`stage = 0x1d0edf0(binder+0x38, i)`, 0x70 bytes): `[0]` shader, `[1]` layout de user
data, `[2]` hueco directo (slots < 0x20), `[3]` hueco extendido (slots ≥ 0x20, `-0x80`), `+0x68` flags (bit0 reservado,
bit1 extendido reservado).

| Dirección | Qué hace (G) | Datos | Llamadores (G) | Gancho |
|---|---|---|---|---|
| `0x1d0c450` | Reserva el hueco directo: `AgcCbSetShRegisterRangeDirect` (`0x1d0a6e0`/`0x1d0a770` → `SET_SH_REG`) | – | 27 internos | port2 (bytes) |
| `0x1d0c340` | Reserva el hueco extendido (memcpy) | – | 12 internos | port2 |
| `0x1d0cfd0` | Copia un bloque entero de user data (`layout`, ítem 1) al hueco: `memcpy(hueco + slot*4, datos, (shader→+8)→+0x2a * 4)` | el bloque de constantes/SRT del draw | **267 sitios / 207 fns** | port2 (bytes); punto clave para el nativo |
| `0x1d0dbc0` | Un dword de user data en el slot `(shader→+0x28)→+0x18` | p. ej. offset de instancia/draw | 10 / 7 | port2 |
| `0x1d0d740` | Recursos de 16 bytes clase 0 (`0x1d17c70(layout,0,slot)`) | V# (búfer) | 60 / 44 | no |
| `0x1d0d840` | Recursos de 16 bytes clase 1 | 16 B (inferido: S# o V#) | 61 / 45 | no |
| `0x1d0d940` | Recursos de 16 bytes clase 3 | 16 B (inferido: S#) | 52 / 36 | no |
| `0x1d0d440` | Recursos de 16 bytes clase 2 | 16 B | 5 / 4 | no |
| `0x1d0d540` | Recursos de 32 bytes clase 0 | T# (8 dw) | 3 / 3 | no |
| `0x1d0d640` | Recursos de 32 bytes clase 1 | T# (8 dw) | 7 / 6 | no |
| `0x1d108a0` | SetShaders del binder (VS/PS + prim): `0x1d18200` (interpolantes), `0x1d182f0` CX, `0x1d185d0` UC, `0x1d10960` (SH) | shaders | 6 / 6 (`0x914200`, `0x914280`, draws) | no |
| `0x1d10a90` | SetShader de compute en ctx gráfico | CS | 3 | no |
| `0x1d134a0` | SetShader de compute en ctx de compute | CS | 3 | no |
| `0x1d10840` / `0x1d10870` | Tras el draw/dispatch: borra los flags "emitido" (`0x1d0edb0`/`0x1d0ede0` + `0x1d18770`/`0x1d18790`) | – | 14/13 y **188/153** | port2 |
| `0x1d10b70` / `0x1d10bb0` / `0x1d13530` | Lectores del shader actual (`→+0x28→+0x18` / `+0x10`) | – | 14, 189, 119 | no |
| `0x1d0fc90` | `AgcGetDataPacketPayloadAddress` | – | 1 | port2 |

### 1.3 Registros de estado (contexto, SH, UC) — bloques indirectos

| Dirección | Qué hace (G) | Importación → PM4 (E) | Llamadores (G) | Gancho |
|---|---|---|---|---|
| `0x1d182f0` | Añade N pares {reg, valor} (8 B) al bloque CX del binder (`binder+0x1f8`) y lo parchea | `AgcDcbSetCxRegistersIndirect` + `AgcSetCxRegIndirectPatch*` (paquete indirecto propio del emulador, `reg_indirect_write_packet`) | 22 internos + **42 externos / 25 fns** | g1-probe (retorno `0x1d18434`), `native/state-cache.inc` |
| `0x1d18460` | Igual para SH | `AgcDcbSetShRegistersIndirect` | 8 internos | g1-probe (`0x1d185a4`) |
| `0x1d185d0` | Igual para UC | `AgcDcbSetUcRegistersIndirect` (→ `SET_UCONFIG_REG_INDEX`) | 4 internos | g1-probe (`0x1d18714`) |
| `0x1d187a0` | Emite los tres bloques | las tres | 2 | – |
| `0x1d0a9d0` | `AgcCbSetShRegistersDirect` (thunk) → `SET_SH_REG` | | 9 internos + 5 | – |
| `0x1d0af40` | `AgcDcbContextStateOp` (thunk) → NOP R_CONTEXT_STATE | | 10 internos + 2 | – |
| `0x1d1f480` | Construye los registros de viewport/escala (desde `0x911e70`) | – | 6 | – |
| `0x1d21410`, `0x1d21bd0`, `0x1d22310`, `0x1d230c0` | Estados de render target / depth (CB/DB) + ContextStateOp + EventWrite (inferido: preparar RT/descompresión) | varias | 4–5 | – |

### 1.4 Capa C: el contexto del motor (lo que llaman los pases)

Todas G; nombres inferidos por lo que hacen (sin cadenas en el eboot).

| Dirección | Nombre (inferido) | Qué escribe | Llamadores (G) |
|---|---|---|---|
| `0x914200` | **SetShaders(ctx, vs, ps)** | `0x1d108a0` si cambian (caché `[0x36]/[0x37]`) | muchos (vía `0xa84de0` bind de material) |
| `0x914280` | SetVertexShaderOnly | `0x1d108a0(.., ps=0)` | – |
| `0x914360` | **DrawIndexOffset(ctx, prim, offset, count)** | (re)SetShaders si cambia la prim, `0x1d0b070`, `0x1d10840` | lista de geometría `0xac3580` |
| `0x914430` | DrawIndexOffset instanciado | + `SetNumInstances` | – |
| `0x914510` | **DrawIndexAuto(ctx, prim, count)** | `0x1d0b050`, `KRzWekV120` | pases a pantalla completa, luces |
| `0x913bb0` | DrawAuto RectList (prim 7) | `0x1d0b050` | postproceso |
| `0x9142c0` | SetIndexBuffer | `SetIndexBuffer`, `SetIndexCount`, tamaño de índice | `0xaa1e20` |
| `0x914600` | Constantes por draw (pide memoria de fotograma `0x7f9cf0`, `0x1d0cfd0`, `0x1d0dbc0`, `0x1d0d740`) | user data | varios |
| `0x912080` | **SetRenderTargets(ctx, desc)** (7 RT de 0xdc B + depth; G: `+0x62` flags por RT) | `0x1d182f0` (CB_*/DB_*), `0x1d1dc80` | **muy usado** |
| `0x9126d0` | Set de un RT por slot (9 pares) | `0x1d182f0` | – |
| `0x911e70` | **SetViewport/Scissor(x, y, w, h)** | `0x1d1f480` + `0x1d182f0` (16 pares) | – |
| `0x9113a0` | **SetBlendState** (8 MRT, caché por RT) | `0x1d182f0` ×8 | 47 |
| `0x9116d0` | Estado CX cacheado (6 regs; inferido: color/raster) | `0x1d182f0` | – |
| `0x911900` | Depth/raster (G vía port-r: "911900 depth/raster") | `0x1d182f0` | – |
| `0x911ab0` | **SetDepthStencil(ctx, estado, máscara stencil)** | `0x1d182f0` | 81 |
| `0x913f10` | Reset/limpieza de estado (ContextStateOp, regs por defecto) | varias | – |
| `0x913cb0` | **Preparar/transicionar textura o RT** (flush CB/DB, descompresión `0x1d21bd0`, `0x1d10e00`) | barreras + compute | **103** |
| `0x913e80` | Preparar depth para lectura (si `tex+0x1e3 & 0x20 == 0`: barrera `0x1d18830(2,0x1011)`; `0x1d10e00`) | barreras | 18 |
| `0x911e60` | (corta; tras pases de depth) | – | 30 |
| `0x9133f0` | **Limpiar RTs** (color/valor, n) → `0x1d25310` (limpieza por compute) | dispatch | 23 |
| `0x913ab0` | Limpiar depth/stencil → `0x1d237c0` | dispatch | 16 |
| `0x912e60` | **Copia lineal por compute** (cs_memset32, (dst+63)/64 grupos; ~650/fotograma: huesos, blend shapes, 4 MiB de parámetros de material) | `0x1d0a900` | gancho `KYTY_DS_LINEAR_COPY_HOOK` (E) |
| `0x914e10` | Igual en ctx de compute | `0x1d0a900` | – |
| `0x912860` | AcquireMem (flush 0x280) | `AgcDcbAcquireMem` | – |
| `0x912890` | **Firmar etiqueta DCB** (EOP: `0x1d18830(3, 0x13, 2, etiqueta, 1)`) | RELEASE_MEM | muchos |
| `0x912960` / `0x9129b0` | Barrera + etiqueta | `0x1d18830` ×2 | – |
| `0x912a00`…`0x912d80` (5) | **Esperar etiqueta** (variantes; `0x912bc0` 59 llamadores, `0x912ca0`) | `AgcDcbWaitRegMem` | – |
| `0x9151d0` / `0x9152f0` / `0x9153c0` / `0x914d30` / `0x9150f0` | Firmar / barrera de cola / esperar en ACB | `0x1d18e30`, `AgcAcbWaitRegMem` | – |
| `0x904030` | Barrera genérica | `0x1d18830` | – |
| `0x903bb0` / `0x903f70` | Push/Pop marker (perfilador RGP) | `AgcDcbPushMarker/PopMarker` | – |
| `0x9035e0` | RequestNewRenderContext (+ espera de cola `WaitRegMem`, `0x912860`) | – | `0xa04ed0` |
| `0x9038d0` | RequestNewComputeContext | `AgcAcbWaitRegMem` | `0xa04ed0` |
| `0x911c90` | **CRenderContext::Submit** → `0x1d09fb0` → `AgcDriverSubmitDcb` | – | `0xa18840` |
| `0x911d60` | **CRenderContext::SubmitAndFlip** → `AgcSuspendPoint`, `AgcDcbSetFlip` (`0x1d0b420`), `0x1d09fb0` | FLIP | flip (port1/port2 en SetFlip) |
| `0x915540` | Submit del ctx de compute → `0x1d0a090` → `AgcDriverSubmitAcb` | – | `0xa18840` |

### 1.5 Barreras, etiquetas y memoria (capa B)

| Dirección | Qué hace (G) | Importaciones → PM4 (E) | Llamadores (G) | Gancho |
|---|---|---|---|---|
| `0x1d18830` | **Barrera/etiqueta DCB universal** `(dcb, tipo, flags, modo, dirección, valor)`: según flags emite EventWrite (0x2c/0x2e/7/0x10), AcquireMem, ReleaseMem (vía `0x1d0a920`) y WriteData | `AgcDcbEventWrite`→`EVENT_WRITE`, `AgcDcbAcquireMem`→`ACQUIRE_MEM` (NOP R_ACQUIRE_MEM en E), `AgcCbReleaseMem`→`RELEASE_MEM` (NOP R_RELEASE_MEM), `AgcDcbWriteData`→`WRITE_DATA` | 2 + 21 / 16 | no (sí ReleaseMem: NativeRender) |
| `0x1d18c80` | Esperas/escrituras parcheables (WaitRegMem + WriteData + parches) | `AgcDcbWaitRegMem`, `AgcWriteDataPatch*`, `AgcWaitRegMemPatchAddress` | 2 | – |
| `0x1d18e30` | Igual para ACB | `AgcAcbAcquireMem`, `AgcAcbWriteData`, `AgcAcbEventWrite`, ReleaseMem | 1 + 7 | – |
| `0x1d0a920` | ReleaseMem (comprueba data_sel/interrupción) | `AgcCbReleaseMem` | 3 + 2 | **NativeRender** (`NoteReleaseMem`: marcas de tiempo de los ámbitos = cortes de pase) |
| `0x1d0b230` | `AgcDcbWaitRegMem` (thunk) → `WAIT_REG_MEM` | | **132 / 71** | no |
| `0x1d0ac50` | `AgcAcbWaitRegMem` (thunk) | | 78 / 39 | no |
| `0x1d195e0` / `0x1d19610` | DmaData DCB / ACB | `DMA_DATA` | 4 / 1 | – |
| `0x1d0b3f0` / `0x1d0b410` | Push/PopMarker | NOP | 2 / 2 | – |
| `0x1d0b420` | SetFlip | `FLIP` (NOP propio) | 1 | port1, port2 |
| `0x1d0a220` | SuspendPoint | – | 1 | juego3 |
| `0x1d09fb0` / `0x1d0a090` | Submit DCB / ACB | `AgcDriverSubmitDcb` / `SubmitAcb` | 3 / 1 | ds-censo-dcb |
| `0x1d0b270` / `0x1d0ac80` | ResetQueue DCB / ACB | `CLEAR_STATE` | 1 / 1 | – |

Recuento total (G): 217 funciones en la copia estática de Agc; 89 funciones del rango del contexto del motor
(`0x900000`–`0x920000`, capa C) llaman a B o A (y otras 236 en los pases y subsistemas, `0x8f0000`–`0xdd0000`); 52 PLT de Agc enlazadas. Importaciones con 0 llamadores (no hace falta implementarlas en nativo): DrawIndex,
DrawIndexMultiInstanced, DrawIndirectMulti, CopyData, CondExec, Jump, Rewind, SetPredication, SetMarker,
WaitUntilSafeForRendering, GetLodStats, SetWorkloads*, StallCommandBufferParser.

---

## 2. Los pases del fotograma

### 2.1 Cómo se lanza un pase: `RunFunctionAsRenderJob 0xa04ed0` (G)

`static void RenderThread::RunFunctionAsRenderJob(JobDeclEntryPoint, SRenderJobParams&, Counter**, uint32 flags, Counter* dep)`
(cadena del propio eboot, `RenderThread.cpp` línea 0x58a).

- arg1: `JobDeclEntryPoint` en la pila: `[0]` nombre del trabajo (cadena), función en `+0x48/+0x50` (puntero a miembro).
- arg2: `SRenderJobParams` (0x145 bytes; se copia en uno nuevo de 0x148 del montón `0x80a510`), `[0]` = ctx.
- arg3: ranura del contador del trabajo en `params[2]->+0xa8` (índice `+0x9c` creciente = **orden de envío**).
- flags: bit0 = sólo CPU (sin contexto de GPU); bit1 (`2`) = **contexto gráfico nuevo (DCB)** con `0x9035e0`;
  bit2 (`4`) = **contexto de compute (ACB)** con `0x9038d0` (cola asíncrona); bits 4–10 `>>4 & 0x70` = clase de tamaño
  del búfer de comandos (tabla `0x2510080`; `0x302` = gráfico clase 3, `0x104`/`0x504` = compute clase 1/5); `0x100`
  añadido en GI PostFrame. Si `params->ctx->+0xc9e == 0` (render no multihilo) la función se ejecuta en línea en el ctx
  del llamador.
- Envío: `KickoffSubmitJob 0xa08ae0` → `SubmitJob 0xa18840` → `0x911c90` Submit / `0x915540` (ACB) / `0x911d60` flip.
  Cada trabajo gráfico es **su propio DCB**, enviados en el orden de las ranuras (cola 0). Las dependencias entre colas
  son etiquetas (`0x912890` firma, `0x912a00..` espera) y contadores de CPU (`0x8351b0`).

### 2.2 Orden del fotograma (G: `0xa14886` → `0xa15b50` → `0xa0de50`/`0xa0eb80` → `0xa090e0`)

Raíz del fotograma `0xa14886` (orden de llamadas): `0xa16a20` UpdateTextureStreamingGPUData / `UpdateAnimationStateGPUData`
→ `0xa158f0` AllScenesUpdateJobQueue → `0xa15380` → `0xa16610` AllViewsUpdateSkinningRenderObjects → `0xa15610`
AllViewsRenderViewPre (`0xa0de50` por vista: culling) → `0xa16c60` AllScenesUpdate (Wind, GI PreFrameAsync, Water reset,
Fur update, Tessellator, partículas) → **`0xa15b50` AllViewsRender** → `0xa17850` → SetRenderTargets → Bink → `0xaad840`
R::Hud → `0xa08ae0` Kickoff → `0xa12b90` → `0x904090` (flip/present).

Vistas (vtable, G): `0xa12d00` = vista principal (`0xa0dc60`, `0xa0de50`, `0xab4c40`, `0xa0eb80`, `0xa12b90`);
`0xa121f0` = vista sólo culling + copia (`0xa0de50`, `0x912e60`); `0xa12350` = vista depth+GBuffer+decal (RenderDepth con
`0xa12860` que incluye VirtualGeo; sin referencias directas: se llama por puntero, inferido sonda/captura GI).

Tabla de pases en orden de vista principal. "Cola" = flags de `0xa04ed0` (D = DCB propio, A = ACB, C = CPU, en línea =
mismo DCB que el llamador). "XPR" = usa el cull XPR (`0xab6080` espera la etiqueta del cull `0x8351b0` y lee los bits con
`0xa1f290` → `0xad8bc0` / `0xad92f0`). "Ámbito" = nombre del perfilador (`0x999220`), = id de `pass-table.inc`.

| # | Pase (trabajo / ámbito) | Función de pase | Lanzado por | Cola | Qué dibuja / despacha (G) | XPR | Etiquetas (G, frame-map: firma → espera) |
|---|---|---|---|---|---|---|---|
| 1 | PreCulling / `CRenderer::FrustumCullObjectsJob` ("Main View", "CullSunShadowCascade N", "CullSpotShadow N", "Rain Blocker View", "Particle Blocker View") | `0xab3310` | `0xa0de50` → `0xa0b900`, `0xa0bd02`, `0xa0c120`, `0xa0c610`, `0xa0c9c0` | C (flags 1) | culling de CPU, sin GPU | – | – |
| 2 | `LightRendering::GPULightCullingJob` / GPULightCulling | `0x9e3240` | `0xa0de50` | A (4) | dispatches (luces en clusters) | – | firma L2+0x100, espera L2+0xe0 |
| 3 | `GpuCollision::BroadphaseJob` | `0xa2e160` | `0xa0e690` | A/D | dispatch | – | – |
| 4 | `RenderRainBlockers` / RenderRainBlockerView | `0xa13320` | `0xa0e7f0` | D (2) | lista `0xab57d0` (depth) | no | – |
| 5 | `RenderParticleBlockers` / DepthPrePass | `0xa13110` | `0xa0e9c0` | D (2) | lista `0xab57d0` | no | firma L2+0x380 |
| 6 | **`XPRPreRender`** | `0xa0a980` (espera 20 contadores `0x8351b0`, luego `0xa0ac90`/`0xa0b020`) | `0xa0de50` | D (2) | **cull XPR**: dispatches del índice/visibilidad, firma la etiqueta de la vista (`*(view+0x120)+0x120/+0x1c0`, puestas a 0 en `0xa0e2ad`) | origen | – |
| 7 | `VirtualGeometryRendering::PreRenderJob` / VirtualGeo | `0xa55560` (→ `0xa557d0`, `0xa5d4f0`, `0xa55980`, `0xa5c770`) | `0xa0eb80`, `0xa058b0` | A (4) | Dispatch + DispatchIndirect | – | firma L2+0x640, espera L2+0xe0 |
| 8 | XPR_IndexCullObjectsNormal / XPR Index Cull | `0xa08690` → `0xab6540` | `0xa086b0` (desde `0xa0eb80`, `0xa090e0`, `0xa12350`) | D (2) | dispatch de cull de índices | origen | – |
| 9 | `XPR_ProjectedDecalCull` | `0xa08830` | `0xa08930` | D (2) | dispatch | origen | – |
| 10 | SpotShadows / `RenderSingleSpotShadow` ("RenderShadowSpot N") | `0xa12de0` (por luz, `0xa10ec2`) | `0xa10e20` | D (0x302) | clear `0x9133f0`, `0xab57d0` ×3, partículas `0xa9c9c0`, **XPR `0xab6080` ×2**, `0x913e80` | **sí** | firma L2+0x3a0 |
| 11 | `LightRendering::CombineBakedAndDynamicSpotShadowsJob` | `0x9e09f0` | `0xa10ec2` | A (4) | dispatch | – | – |
| 12 | **CascadedShadows** (`0xa11220`): `IndexBufferCullShadowCascade` (`0xa135b0` → `0xab6540`), `RenderShadowCascade` ("RenderShadowCascade 0–3") | `0xa135b0`, `0xa13650` (→ `0xa13e60`: `0xab57d0` ×3, VirtualGeo `0xa57af0`, partículas `0xa9c9a0`, **XPR `0xab6080` ×2**) | `0xa0eb80` | D (0x302) ×2 | 4 cascadas, depth | **sí** | – |
| 13 | `ForwardRendering::CreateClustersJob` / CreateClusters | `0x9a15b0` | `0xa0eb80`, `0xa05780` | A (4) | dispatch | – | firma L2+0xa0, espera L2+0x100, L2+0x80 |
| 14 | `FurRendering::PreRenderJob` / Fur | `0xa38a20` | `0xa0eb80`, `0xa05b10` | A (4) | Dispatch(+Indirect) | – | firma L2+0x5a0…, espera L1+0x100… |
| 15 | `UpdateLightmapsJob` / ParticleLighting | `0xa98040` | `0xa0eb80` | A/D (`0xa984b0`) | dispatch | – | firma L2+0x500, espera L1+0x80 |
| 16 | **RenderDepth** / DepthPrePass (1) | `0xa0a370`: `0xab57d0` ×5, VirtualGeo `0xa57af0` ×2, `0xa9c7d0` | `0xa090e0` | D (0x302) | listas de geometría (depth) | no (listas) | espera L2+0x640 |
| 17 | **RenderDepth** / DepthPrePass (2) | `0xa0a630`: **XPR `0xab6080` ×3** | `0xa090e0` | D (0x302) | XPR depth | **sí** | – |
| 18 | IBLOcclusion | `0x9d5eb0` | `0xa090e0` (en línea) | en línea | – | – | firma L2+0x40 |
| 19 | ParticleGroup_Fog | `0x9949d0` | `0xa090e0` | en línea | DrawIndirect | – | firma L2+0x240 |
| 20 | Fur (depth) | `0xa393d0` | `0xa090e0` | en línea | DrawIndirect | – | espera L2+0x5c0, L2+0x5e0 |
| 21 | `LightRendering::ResolveSunShadowJob` / ResolveSunShadows | `0x9dffe0` | `0xa0a800` (desde `0xa090e0`) | A (4) | dispatch | – | firma L2+0x400, espera L2+0x0 |
| 22 | **RenderGBuffer** / GBuffer | `0xa05430`: `0xab57d0` ×2, VirtualGeo ×2, `0xa9c7d0`, **XPR `0xab6080`**, `0x913e80`, firma `0x912890` | `0xa090e0` | D (0x302) | GBuffer (MRT) | **sí** | firma L2+0x2c0, espera L2+0x640 |
| 23 | **RenderDecal** / Decal (+ BRDFModifyGBuffer `0xa25840`) | `0xa05d30`: `0x913cb0` ×n, `0xab5d30` ×5 (decals), `0xa26100`, `0xa26d30` | `0xa090e0` (×2), `0xa12350` | D (2) | decals sobre GBuffer + dispatch | no | firma L2+0x2e0 |
| 24 | CreateDepthTextureSet | `0x9ecdc0` | `0xa090e0` en línea | en línea | DrawIndexAuto + dispatch (HiZ/mips de depth) | – | firma L2+0x280, L2+0x2a0 |
| 25 | SSAO | `0xa28a30` | `0xa090e0` | en línea | dispatch | – | firma L2+0x300, espera L2+0x2a0, L2+0x2c0 |
| 26 | `PostDepthAsync` (→ AmbientShadowing `0x9d1060`/`0x9d1fc0`) | `0xa05770` | `0xa090e0` | A/D (`0xa29740`) | dispatch | – | firma L2+0x0, espera L2+0x2a0, L2+0x2c0 |
| 27 | `FurRendering::PostRenderJob` | `0xa39060` | `0xa090e0`, `0xa05c30` | A (4) | DispatchIndirect | – | firma L2+0x600, espera L2+0x2a0 |
| 28 | RenderLights | `0x9dec40` (dispatch por tipo de luz, esperas `WaitRegMem` ×3) | `0xa090e0` en línea | en línea | Dispatch + DispatchIndirect | – | espera L2+0x0, L2+0x2e0 |
| 29 | SSRPreRender / SSRClear / SSRGetActiveTiles / SSRCreateRays / SSRRaymarch / RenderSSR | `0x9d6030`, `0x9d6110`, `0x9d54c0`, `0x9d5880`, `0x9d5120` | `0xa090e0` | en línea / ACB | dispatches | – | – |
| 30 | GIRender | `0x9a45e0` | `0xa090e0` | en línea | dispatch | – | firma L2+0x6a0, espera L1+0x60, L2+0x0, L2+0x2e0 |
| 31 | ResolveLighting | `0x9e0a00` (fullscreen: SetRT, blend, depth, shaders, `0x914510`) | `0xa090e0` | en línea | DrawIndexAuto | – | espera L2+0x2a0 |
| 32 | CreateCompositeAlphaChannel | `0x9ee470` | `0xa090e0` | en línea | DrawIndexAuto | – | – |
| 33 | SkyboxOpaque / SkyboxAlpha | `0xa090e0` (en línea, `0xab57d0` lista 0xd, `0xa51d40`, `0xa06520`) | – | en línea | lista + DrawIndexAuto | no | firma L2+0x6c0 |
| 34 | `FogRendering::UpdateJob` / Fog | `0x994310` | `0xa0eb80` | A/D | dispatch | – | firma L2+0x260, espera L1+0x80, L2+0x100 |
| 35 | Standard (forward opaco) | `0xa0eb80` en línea (`0xab57d0` lista 0xc) | – | en línea | lista | no | firma L2+0x220, espera L2+0x260, L2+0x340 |
| 36 | Debug / `RenderDebugShaderMode` / `RenderDebugCollision` | `0xa07e80`, `0xa08180`, `0xab5380` | `0xa0eb80` | D (2) | sólo depuración (no en juego normal) | `0xa07e80` sí | – |
| 37 | RenderSpecularIBL / RenderIBL | `0xa079f0`, `0x9d66d0` | `0xa0eb80` en línea | en línea | dispatch | – | firma L2+0x60 |
| 38 | Water | `0xa06880` (`0xab57d0`) | `0xa0eb80` | en línea | lista | no | – |
| 39 | ForwardDecal | `0xa26fe0` | `0xa0eb80` | en línea | – | – | – |
| 40 | Transparent (×5 ámbitos: listas 0x1a, 0x17, 0x1e…) + AlphaForceNoMotion + partículas (`0xa9ba40`, `0xa9c010`, `0xa9c1a0`, `0xa9c340`, `0xa9adb0`, `0xa9d020`) | `0xa06ba0`, `0xa07580`, `0xa0eb80` | – | en línea | listas `0xab57d0` + partículas DrawIndirect | no | – |
| 41 | `GpuPicking::DoGpuPickingFill` | `0xa24c50` | `0xa0eb80` | D (2) | dispatch (+XPR `0xab6080`) | sí | – |
| 42 | `WaterRendering::UpdateJob` | `0xa6a3d0` | `0xa15b50` | D/A | – | – | – |
| 43 | `GpuCollision::ProcessBroadphaseResultsJob` / Collision Narrowphase | `0xa2e610` | `0xa15b50`, `0xa16370` | A/D | Dispatch(+Indirect) | – | espera L0+0x40 |
| 44 | `GIScene::PostFrameAsyncUpdateJob` / GIPostFrame | `0x9a2ee0` | `0xa15b50` | A+0x100 | dispatch | – | firma L1+0xa0, espera L1+0x60 |
| 45 | `PostProcessing::AsyncPreparePostFX` (PrepareMotionBlur `0x9e71c0`/`0x9e7b80`, PrepareBloom `0x9eefa0`/`0x9ef900`) | `0x9e7160` | `0xa16490` | A (0x104) | dispatch | – | firma L2+0x440/0x480, espera L2+0x420/0x460 |
| 46 | PostProcessing: ComputeExposure, **TemporalAA** (aquí entra PSSR→DLSS/FSR del port), ApplyDOF, ApplyMotionBlur, ApplyPostFX, FullscreenBlur, PreparePostBuffer | `0x9eb6a0` (→ `0x9e8630`, `0x9eb750`), `0x9e5570`, `0x9e8800`, `0x9e8cd0`, `0x9eb1d0`, `0x9e6520`, `0x9eea20`/`0x9eecc0` | `0xa16490` en línea | en línea | DrawIndexAuto + dispatch | – | firma L2+0x420, L2+0x460; espera L2+0x440, L2+0x480 |
| 47 | Final de la vista: `0x9edb80`, `0x9cf2e0`, SetRT + Blend, `0xab57d0` lista 0x19, `0xa4fbd0`, `0x9ee680` (composición a pantalla completa) | – | `0xa15b50` | en línea | lista + DrawIndexAuto | no | – |
| 48 | R::Hud | `0xaad840` | `0xa14886` | en línea | UI | – | – |
| 49 | Flip | `0x911d60` | `0x904090` | – | `SetFlip` | – | – |

Trabajos fuera de la vista (lanzados en `0xa16c60`/`0xa16fc4`/`0xa1731e`/`0xa16a20`/`0xa16610`): `WindRendering::UpdateJob`
`0xa6f000`, `GIScene::PreFrameAsyncUpdateJob` `0x9a2c20` (GIPreFrameAsync), `WaterRendering::ResetJob` `0xa69a50`,
`FurRendering::UpdateJob` `0xa38200`, `MeshTessellator::PreRenderJob` `0xa2b0f0` (Tessellation), `UpdateSimulationJob`
`0xa92690` (ParticleUpdate `0xa92710`/`0xa954d0`, ParticleRenderPrep), `UpdateTextureStreamingGPUData` `0xa18660`,
`AllViewsUpdateSkinningRenderObjects` `0xa16a00` (UpdateSkinningGPUData, flags 0x504), `BinkManager::UpdateJob`.

Total: **55 llamadas a `0xa04ed0` en 30 funciones** (G), **~40 trabajos distintos**, **70 nombres de ámbito estáticos +
dinámicos** (por vista/cascada/foco/grupo de partículas), **117 ámbitos** en 96 funciones (frame-map).

### 2.3 Cifras medidas por fotograma (L; las que hay)

| Qué | Valor | Fuente |
|---|---|---|
| Draws XPR (depth+GBuffer+sombras) | ~5.300–6.000 / fotograma; ~1.340 "cabezas de cadena" | `docs/NATIVE-XPR-GOAL.md`, `NATIVE-XPR-FEASIBILITY.md` |
| Draws de depth (XPR) | ~3.470 / fotograma | `NATIVE-XPR-FEASIBILITY.md` §1 |
| BeginRendering / EndRendering | 716 / fotograma | `RENDER-SPLIT-NOTES.md` |
| BindPipeline | 6.292 / fotograma | ídem |
| Barreras de pipeline Vulkan | ~3.760 / fotograma | ídem |
| Compute más pesado | `0x208ac7300` ×128 dispatches, 1,7–2,5 ms GPU por lote | ídem |
| Copias lineales por compute (`0x912e60`) | ~650 / fotograma | `loader/demonsSoulsCopy.cpp` |
| Draws/dispatches y ms por pase | **pendiente**: `KYTY_NATIVE_RENDER=map` + `python3 -I f5/mapa/mapa-logs.py frame-map.json <logs>` | `src/native/native-render.h` |

### 2.4 Dependencias entre pases (lo que lee cada uno)

Etiquetas: L0/L1/L2 = bloques de etiquetas del fotograma (offsets del frame-map). Cadena principal (G):

1. Culling CPU (1) → `XPRPreRender` (6) y XPR Index Cull (8/12a): escriben bits/índices de visibilidad en memoria del
   juego. Los pases XPR (10, 12, 17, 22, 41) **esperan en CPU** la etiqueta del cull (`0x8351b0`) y leen los bits
   (`0xa1f290`): dependencia GPU→CPU→GPU (ver `src/local/serie1.h`, `parpadeo8.h`).
2. VirtualGeo PreRender (7, ACB) firma L2+0x640 → RenderDepth (16) y GBuffer (22) esperan L2+0x640.
3. GBuffer (22) firma L2+0x2c0; CreateDepthTextureSet (24) firma L2+0x280/0x2a0 → SSAO (25), AmbientShadowing (26),
   Fur Post (27), ResolveLighting (31) esperan L2+0x2a0/0x2c0.
4. Decal (23) firma L2+0x2e0 → RenderLights (28) y GIRender (30) esperan L2+0x2e0.
5. AmbientShadowing (26) firma L2+0x0 → ResolveSunShadows (21), RenderLights (28), GIRender (30) esperan L2+0x0.
6. GPULightCulling (2, ACB) firma L2+0x100 ← espera L2+0xe0 (VirtualGeo); CreateClusters (13) espera L2+0x100.
7. PostProcessing (46) firma L2+0x420/0x460 → AsyncPreparePostFX (45, ACB) espera y firma L2+0x440/0x480 → ApplyMotionBlur/ApplyDOF esperan.
8. Fog (34) firma L2+0x260 → Standard/Transparent (35, 40) esperan L2+0x260, L2+0x340.
9. Sombras (10, 12) → ResolveSunShadows (21) / ResolveLighting (31) leen los mapas de sombra (sin etiqueta: mismo DCB en orden).

Render targets: cada pase los fija con `SetRenderTargets 0x912080` desde la tabla de la vista (`params[7] + 0x168..0x378`,
p. ej. `+0x188`, `+0x1a0`, `+0x1f8`, `+0x248`; `0x913cb0`/`0x913e80` los transicionan antes de leerlos). Los RT exactos
por pase: **pendiente**, se leen en ejecución con `KYTY_NATIVE_PASSES=<pase>:2` (`NoteTarget`, `pass-verify.cpp`).

### 2.5 Escalado del port (no es un pase del juego)

El juego llama a PSSR (`SuperResolution::Apply`, libPsml, sólo en modo PS5 Pro, que el port fuerza) **en lugar de TAA**
dentro de TemporalAA (46): escribe un paquete `R_SUPER_RESOLUTION` en su DCB y el emulador lo sustituye por
DLSS/FSR4/XeSS (`CommandProcessor::SuperResolution` → `RenderExecutor::RunSuperResolution`, E: `libPsml.cpp`,
`superResolution.cpp`, `renderSuperResolution.cpp`). Frame generation, DOF, godrays del port: lado host, en el flip.

---

## 3. Cómo llegan los datos de cada draw

### 3.1 Lista de geometría común `0xab57d0` (G; detalle completo en `src/local/port-r.h`)

`ab57d0(owner, view, ctx, lista, sombra)`: `view+0x178 + lista*0x28` = [ini, fin) de elementos de 0x20 B. Por elemento:
`inst = e[+8]`, `obj = inst[0]`, `mesh = inst[2]`, material `obj[+0x20]`.
- Material cambiado → `0xa84ee0` → `0xa84de0` (SetShaders `0x914200` → `0x1d108a0`; blend `0x9113a0`; depth/raster
  `0x911900`); `ctx[0x1a] = material+0x4e8` (constantes/texturas del material).
- `0xabc4b0` → `ctx[0x19] = mesh+0xa8` (constantes de instancia), `ctx[0x16]` = registro de LOD `+0x58` (`0x9f80a0`),
  `ctx[0x1f] = inst[5]+8` (huesos/skinning), `0xaa1e20` → `0x9142c0` (índices).
- **Tabla R**: `0x7f9cf0(popcount(mascara)*8, frame 0x2f643f0)` = 8 B por puntero `ctx[0x16+j]` según la máscara
  `material+0x3f4`; `0x9819d0(W, tabla)` pone la dirección de la tabla como user data de cada etapa activa (`W+0x18` bits
  0–3 VS, bit 4 PS). **Los V#/T#/S# viven en esos bloques** (material, malla, LOD), el shader los lee por R.
- Draw: `0xaba900` → `0xac3580` → `0x914360` DrawIndexOffset (args `inst[4]+0x38/+0x3c`) o `0xa2a150` DrawIndexIndirectMulti.

### 3.2 XPR (`0xab6080` → `0xa1f290` → `0xad8bc0` / `0xad92f0`) (G, `src/local/render1.h`)

`0xab6080`: espera la etiqueta del cull (`0x8351b0`), CBuffer temporal (`0x9093a0`/`0x909460`), SetIndexBuffer/Count,
SetShaders `0x914200`, NumInstances, luego `0xa1f290` por objeto lee los bits visibles y llama al bucle `0xad8bc0`
(depth) / `0xad92f0` (color): por submesh visible con su bit de pase, `R = obj+0x38 + (stream[+0x18] & 0xffffff)*4`
(`0x9819d0`) si cambia stream/material (`0xa84de0`), y `DRAW_INDEX_INDIRECT(offset i*0x14)` (`0x1d0b110`). Ya hay
camino nativo parcial (`src/local/native-xpr.inc`, `table-xpr.inc`, render1 F3 para depth p0/p1).

### 3.3 Constantes, user data y recursos (capa B)

- Bloque de constantes/SRT aplanado del draw: `0x1d0cfd0(etapa, datos)` (267 sitios): memcpy de
  `(shader→+8)→+0x2a` dwords al hueco del slot del ítem 1 del layout. Un dword suelto: `0x1d0dbc0`.
- Recursos por slot del layout (`0x1d17c70(layout, clase, slot)`): 16 B (`0x1d0d740/840/940/440`: V#/S#), 32 B
  (`0x1d0d540/640`: T#). En las listas de geometría casi todo va por la tabla R (3.1), no por estos.
- V# del motor: `CBuffer::Create 0x909460(slot, fmt, stride, n, flags, datos)` (flags 0x800 = datos en pila,
  0x804 = objeto; tipo 0x1d); destruir `0x909410`; lectores de CPU `0x909940`/`0x909970`.

### 3.4 Dónde viven (asignadores)

| Asignador | Dirección (G) | Para qué | Notas para el nativo |
|---|---|---|---|
| Montón general | `0x7f9cf0(tamaño, &heapDesc, alin, flags)` → vtable `+0xa8` del montón elegido (por hilo `fs:-0xf0`, índice `heapDesc+0x10`) | mallas (`0xaa1f70`, `0xac26c0`), shaders (`0xb8ec80`, alin 0x100), tablas R (`heapDesc 0x2f643f0` = montón de fotograma), constantes por draw (`0x914600`) | Ya enganchado: malla-nativa, buf-nativo, subida-carga |
| TaggedFrameAllocator | `0x811f60` (Alloc) / `0x811d50` (reserva) | memoria por fotograma: 20 cursores por hilo `this+0xb8 + hilo*0x30`, ranura compartida `+0x478` | frame-nativo (política de escritura por fotograma) |
| Montón de objetos | `0x80a510(tamaño, heap 0x2f64408, alin)` / `0x80a330` | `SRenderJobParams`, ctx | – |
| Liberación diferida | `0x903460` | libera tras la GPU | – |

### 3.5 Identificación de shaders

`Shader::Factory 0xb8f0d0` → `0xb8ec80(recurso)`: reserva con `0x7f9cf0(tam, 0x2ea0d18, 0x100)`, por cada programa (16 B:
tipo `+8`, `+0xc`) copia código y datos (`memcpy`) y lo registra con **`0x1d0a530`** (= `AgcCreateShader`, 62 llamadas
internas + 23 externas). `ShaderList::Factory 0x97d780`/`0x97d860` resuelve las listas por paquete. El mismo binario se
carga en muchas direcciones (por material y por mundo): identificar por **hash del código**, no por dirección (ya lo
hace `tabla-gemela.h`). En el draw el shader es el puntero que guarda la etapa del binder (`etapa[0]`) y el ctx
(`[0x36]` PS, `[0x37]` VS).

---

## 4. Ganchos que ya existen (para no duplicar)

| Dónde | Qué | Archivo |
|---|---|---|
| `0x999220` / `0x999420` (+ `0x99a080`, `0x99a0d0`, `0x1d0a920`) | ámbitos del perfilador = cortes de pase (comprobación de bytes) | `src/native/native-render.h` |
| 18 funciones de la copia de Agc (binder + envoltorios de draw/dispatch) | Agc nativa (flujo de user data) | `src/local/port2.h` |
| `0xab57d0` | lista de geometría en el host | `loader/demonsSoulsPortR.cpp`, `local/port-r.h` |
| `0xad8bc0` (desde `0xa1f290`) | bucle XPR (sonda y depth nativo p0/p1) | `local/render1.h` |
| `0xab6080` / `0xa1f290` | lecturas de bits XPR | `parpadeo6/7/8.h`, `serie1.h` |
| `0x912e60` | copia lineal | `loader/demonsSoulsCopy.cpp` |
| `0xaa06a0` / `0xaa1d10` / `0x909460` | mallas y CBuffer | malla-nativa, buf-nativo |
| `0x7f9cf0`, `0x811f60` | asignadores | heap/frame-nativo, ram-guard |
| `0x1d182f0` / `0x1d18460` / `0x1d185d0` | bloques de registros indirectos | `native/g1-probe.h`, `state-cache.inc` |
| `0xb8ec80` / `0x1d0a530` | shaders | `local/tabla-gemela.h` |
| `AgcDcbSetFlip`, `AgcSuspendPoint` | flip | port1, port2, juego3 |

---

## 5. Propuesta de reparto (3–4 agentes en paralelo, por pases)

Base común (la pone el JEFE): el marco `frame-graph.h` (cortes por ámbito, ExitState, Verify) + un **registrador de
draw nativo único** enganchado en la capa C (`0x914360`, `0x914510`, `0x913bb0`, `0x1d0b110`, `0x1d0a900`) que lea el
estado del ctx (`[0x36]/[0x37]`, RT de `0x912080`, blend/depth cacheados, tabla R) en vez del PM4.

| Agente | Pases | Por qué juntos | Piezas del mapa |
|---|---|---|---|
| **1. Geometría opaca** | RenderDepth (16, 17), GBuffer (22), Water (38), Standard (35), Skybox (33), Rain/Particle blockers (4, 5) | todos son `0xab57d0` + XPR + VirtualGeo con el mismo registrador; ~80 % de los draws | 3.1, 3.2, 1.4 (SetShaders/RT/blend/depth), `0xa57af0` |
| **2. Sombras + culling** | XPRPreRender (6), XPR Index Cull (8, 12a), SpotShadows (10), CascadedShadows (12), ProjectedDecalCull (9) | el cull XPR y sus consumidores de sombra; quitar la espera GPU→CPU del cull es la mayor ganancia de estabilidad | 2.4 punto 1, `0xa0a980`, `0xab6540`, `0xa1f290` |
| **3. Iluminación/compute (DCB+ACB)** | Decal (23), CreateDepthTextureSet (24), SSAO (25), AmbientShadowing (26), ResolveSunShadows (21), GPULightCulling (2), CreateClusters (13), RenderLights (28), SSR (29), GI (30, 44), ResolveLighting (31), IBL (37), Fog (34) | casi todo dispatches a pantalla completa con etiquetas L2: se traducen a pipelines de compute fijos | 1.1 Dispatch, 1.5 barreras/etiquetas, 2.4 puntos 3–6, 8 |
| **4. Transparencias + post + UI** | Transparent/AlphaForceNoMotion/partículas (40), ForwardDecal (39), Fur (14, 20, 27), PostProcessing + AsyncPreparePostFX (45, 46, con el punto de PSSR→DLSS/FSR), composición final (47), R::Hud (48), flip (49) | final del fotograma, pocos draws, muchos fullscreen; incluye el enlace con el escalador del port | 1.4 DrawIndexAuto/DrawAuto, 2.5 |

Pases que se dejan emulados al principio (poco peso o sólo depuración): Debug (36), GpuPicking (41), colisiones (3, 43),
Wind/Tessellator/Water reset, Bink.

Primer paso de cada agente: medir su bloque con `KYTY_NATIVE_RENDER=map` (ms y draws por pase), y validar con
`KYTY_NATIVE_PASSES=<pase>:2` (DISCREPANCIA = 0) antes de poner `:1`.

---

## 6. F3a/F3b: DepthPrePass grabado en el hilo del juego (12-03, `src/native/rn-prepaso.cpp`, `rnPrepaso.inc`)

- G: `0xa0a370` (listas 0..4, stencil `params[0x27]` = 1/9/0xb), `0xa0a630` (XPR 0x28/0x29/0x2a), `0xa13110`/`0xa13320`
  (bloqueadores) abren el mismo ámbito "DepthPrePass". La cámara del VS (lista[1], 0x720 B) NO se copia en su DCB: la copia
  0x912e60 la hace `0xa00eb0` en la DCB de la vista (`0xa0eb80` en `0xa0eee4`, antes de `0xa090e0` en `0xa0f25f` que lanza los
  jobs) → registro global destino→origen en el gancho del emulador de la copia lineal (`RnPrepaso::NotaCopia`).
- L (log 20261203-194612-894): DepthPrePass 0,7–2,5 ms/fot (400–1.900 draws), GBuffer 0,9–3,2 ms/fot (380–1.800 draws);
  por tipo DepthPrePass: DrawIndexOffset 20 %, XPR DrawIndexIndirect 80 % (argumentos e índices de la GPU: fase F3c).
- `KYTY_RN_PREPASO=1` / `KYTY_RN_PREPASO_AB=1`: descripción completa de los DrawIndexOffset con VS de profundidad conocido
  (los 4 de las sombras), lista de Vulkan en el hilo del juego, VERIFICAR de imagen (A propia vs B del emulador) por ranura
  de profundidad; inventario por contenido de VS/PS de DepthPrePass y GBuffer. Prueba local: `tools/rn/f3b-test.cpp`.
