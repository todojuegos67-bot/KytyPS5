# Plan: generación de comandos NATIVA y multihilo (Demon's Souls, PPSA01341 01.007.000)

Objetivo: quitar el cuello de un solo hilo de render (PM4 → Vulkan) usando parches en el código del juego (autorizados),
con dependencias tomadas de la sincronización del propio juego (etiquetas/contadores), no de la especulación del modo 4.

Fuentes: `docs/RENDER-NATIVO-MAPA.md` (G = Ghidra), `docs/PARALLEL-TRANSLATION.md`, log `20261213-212306-610.out.log`
(L), perfil `perfil-20261211-092041-904.txt`. "Inferido" = no comprobado.

## 0. Datos de partida (L)

| Medida (por fotograma, zona pesada) | Valor | Fuente |
|---|---|---|
| Hilo de render, DCB gráficas traducidas en serie (modo 0) | 11,8 ms media, ~16,6 ms zona pesada | `[fuera-region] DCB no empujadas` |
| **Colas de cómputo / ACB en el hilo de render (NO paralelizadas ni en modo 4)** | **3,9–5,4 ms** (61–66 envíos) | `[fuera-region] colas de computo/ACB` |
| Modo 4 ventana B: traducción conservada en trabajadores | 39–43 ms de CPU repartidos en 6 hilos (≈2,5× el coste serie) | `[par-render]` |
| Modo 4: perdida / commit / cola en el render | 3,0–3,5 / 4,8–5,0 / 13 ms | `[par-render]` |
| Huecos del modo 4 (por qué falla la especulación) | `table: set validation` 1020, `cleared target` 740, `pair refused` 548, `image clear` 278 | `[par-render] holes` |
| Desglose serie (modo 0, 1-1, 21,7 ms) | draws de tabla 0,9 µs × ~9.200 = 8,4 ms; dispatch de tabla 2,7; dispatch normal 2,6; copia lineal 1,6; PM4/registros 2,7; VirtualProtect 1,3 | `PARALLEL-TRANSLATION.md` final |
| GPU | ~60 % ocupada (≈9–11 ms de 15–19 ms) | encargo |
| CPU del juego (zona ligera) | `cpu 10.7 ms` por fotograma | `[fps]` |

Conclusión de los datos: (1) hay ~4–5 ms de ACB en serie que nadie ha paralelizado; (2) el modo 4 pierde porque tiene que
ADIVINAR el estado de entrada de cada DCB (huecos por validación de conjuntos / targets borrados); (3) el coste por draw
de tabla (XPR) domina el serie: mientras la CPU prepare cada draw, nativo = emulador (lo que ya pasó con sombras/piel).

**No existe aún ms/draws por pase** (`RENDER-NATIVO-MAPA.md` §2.3 "pendiente"). La primera medición del plan es esa.

## 1. Idea central

Cada trabajo gráfico del juego (`RunFunctionAsRenderJob 0xa04ed0`, flags 2/0x302) es **su propio DCB con su propio
`CRenderContext` nuevo** (`RequestNewRenderContext 0x9035e0`), y se envía en el orden de ranura (`+0x9c`) por
`KickoffSubmitJob 0xa08ae0` → `SubmitJob 0xa18840` → `0x911c90`. Cada ACB (flags 4) usa `0x9038d0` y `0x915540`.
Si el contexto nuevo arranca de un estado conocido (ResetQueue/estado por defecto), **el estado de entrada de cada DCB es
determinista y no hace falta especular**: se puede traducir cada DCB en su hilo en cuanto el juego llama a Submit, y el
hilo de render sólo encadena los VkCommandBuffer en orden de ranura. Las dependencias entre colas ya están escritas por
el juego: firma `0x912890`/`0x9151d0`, espera `0x912a00..0x912d80`/`0x9153c0`, etiquetas L0/L1/L2 (§2.4 del mapa) →
semáforos de línea de tiempo de Vulkan.

Lo DESCONOCIDO que decide todo (Ghidra pendiente, punto 1 de la tabla de §4): si `0x9035e0`/`0x911100`/`0x913f10`
emiten un estado completo al inicio del DCB o heredan registros del DCB anterior de la cola (la GPU de PS5 hereda el
estado de contexto entre DCB de la misma cola salvo CLEAR_STATE). Si heredan, hay que parchear el juego para que cada
trabajo empiece con `0x913f10` (reset) + re-emitir RT/viewport, o el traductor tiene que inyectar un estado base.

## 2. Candidatos, ordenados

Ganancias = hilo de render (estimación mín–máx); la del fotograma está limitada por la GPU (~9–11 ms) y la CPU del juego.

| # | Candidato | Draws/disp por fotograma | ms render hoy | Dependencias | Qué parchear (G) | Ganancia render | Riesgo |
|---|---|---|---|---|---|---|---|
| **1** | **ACB en hilos propios** (GPULightCulling 2, CreateClusters 13, Fur 14/27, VirtualGeo 7, ResolveSunShadows 21, AsyncPreparePostFX 45, GIPostFrame 44, skinning 0x504) | 61–66 envíos, cientos de dispatches (cifra exacta pendiente) | **3,9–5,4** (L) | sólo etiquetas explícitas (L2+0xe0/0x100/0x400/0x440/0x640…) | gancho en `0x915540` (Submit ACB) o `AgcDriverSubmitAcb`: encolar el ACB a un trabajador; esperas `0x9153c0`/`0x912a00..` → semáforos | **2,5–4,5** | medio-bajo: el compute no tiene estado de RT; el riesgo es una etiqueta no vista (device-lost si se espera algo que nunca se firma) |
| **2** | **DCB por trabajo, deterministas** (sustituye la especulación: RenderDepth 16/17, GBuffer 22, Decal 23, SpotShadows 10, Cascadas 12, blockers 4/5, XPRPreRender 6, IndexCull 8) | ~12.700 draws+disp en 10 DCB grandes (L `[par-ligero]`) | 13 (lo que va hoy a trabajadores) | orden de ranura + etiquetas; estado de entrada = estado base del ctx nuevo | `0xa18840`/`0x911c90`: etiquetar DCB con nombre de trabajo y ranura; si hereda estado: inyectar `0x913f10` al inicio del trabajo dentro de `0xa04ed0` (tras `0x9035e0`) | **3–6** (conserva los ~4,8 del modo 4 y quita perdida 3,5 + parte del commit 5 y de los huecos) | medio: arregla destellos/zonas ligeras SÓLO si el estado de entrada se demuestra completo |
| **3** | **XPR GPU-driven** (pases 17, 22, 10, 12: `0xab6080` → `0xad8bc0`/`0xad92f0`) | 5.300–6.000 draws XPR (~1.340 cabezas de cadena) | ~8,4 ms de draws de tabla en serie (parte XPR, reparto exacto pendiente) | etiqueta del cull `0x8351b0` (GPU→CPU→GPU), bits `0xa1f290` | sustituir el bucle `0xa1f290`/`0xad8bc0` por: un `vkCmdDrawIndexedIndirectCount` por (pase, PSO) con tabla R en un búfer sin enlaces; el juego ya deja los argumentos de 0x14 B en memoria | **3–6** | alto: PSO por material, tabla R como descriptores sin enlaces; riesgo de parpadeos (regla del usuario) → verificación a 0 diferencias por pase |
| 4 | Copias lineales `0x912e60` (~650/fotograma) agrupadas en una copia del host por trabajo | ~650 dispatches | 1,6 | mismas que el DCB que las contiene | `0x912e60`/`0x914e10`: registrar (dst, src, n) y emitir una sola `vkCmdCopyBuffer` con regiones | 0,8–1,4 | bajo (ya hay gancho `KYTY_DS_LINEAR_COPY_HOOK`) |
| 5 | Listas `0xab57d0` grabadas en el hilo de trabajo del juego (secundarios) | ~20 % de DepthPrePass, GBuffer, Standard, Water, Transparent | parte de los 13 | las del pase | `0xab57d0` (ya enganchado, port-r) | 0,5–1,5 | medio; ya empató antes (CPU por draw) → sólo vale DESPUÉS de 2 |
| 6 | Postproceso / pantalla completa (46, 47, 31, 32) | pocos draws, 12K dword | ~2 | L2+0x420..0x480, exposición, PSSR→DLSS | nada; dejar en serie | 0 | – (cadena de exposición, ya dio destellos) |

No se tocan: Debug 36, GpuPicking 41, colisiones 3/43, Bink, HUD.

## 3. Total estimado

- Hilo de render: 1 + 2 + 4 → **−6 a −11 ms** (de ~15–19 a ~8–11); con 3 encima, −9 a −15 ms.
- Fotograma (zona pesada): **−3 a −6 ms**. Más no: la GPU (~9–11 ms) y la CPU del juego (~10–11 ms) pasan a mandar.
- Zona ligera: debería dejar de perder (1 no tiene coste fijo; 2 no especula). Sin datos aún.
- Lo que NO se sabe: ms por pase (no hay medición), si el ctx nuevo es estado completo, el reparto de los 8,4 ms de tabla
  entre XPR y listas, y si el device-lost del modo 4 viene de una etiqueta o de un búfer destruido (ver `device-fault.h`).

## 4. Orden de trabajo y Ghidra pendiente (direcciones exactas)

| Paso | Qué | Ghidra que falta |
|---|---|---|
| 0 | Medir ms/draws por pase y por cola: `KYTY_NATIVE_RENDER=map` + `f5/mapa/mapa-logs.py` en `CMD\MEDIR.cmd` | – |
| 1 | ¿Estado de entrada completo por DCB? | `0x9035e0`, `0x903690`, `0x911100` (constructor ctx 0x208), `0x913f10` (reset), `0x1d0b270` (ResetQueue/CLEAR_STATE), `0x1d09fb0` |
| 2 | Orden y momento de envío | `0xa04ed0` (rama flags 2/4), `0xa08ae0`, `0xa18840`, `0x911c90`, `0x915540`, `0x1d0a090` |
| 3 | Sincronía entre colas | `0x912890`, `0x912960`, `0x9129b0`, `0x912a00`, `0x912bc0`, `0x912ca0`, `0x912d80`, `0x9151d0`, `0x9152f0`, `0x9153c0`, `0x914d30`, `0x9150f0`, `0x8351b0` |
| 4 (cand. 3) | XPR GPU-driven | `0xab6080`, `0xa1f290`, `0xad8bc0`, `0xad92f0`, `0xab6540`, `0xa0a980`, `0x9819d0`, `0xa84de0`, `0xa84ee0` |
| 5 (cand. 4) | Copias | `0x912e60`, `0x914e10`, `0xa00eb0` |

Implementación en orden: 1 (ACB) → 2 (DCB deterministas, sólo si el paso 1 de Ghidra confirma estado completo o se
inyecta) → 4 → 3. Cada uno con su interruptor y verificación a 0 diferencias por pase (`KYTY_NATIVE_PASSES=<pase>:2`).
Criterio de descarte: picos de fotograma más altos, cualquier parpadeo, o más RAM/VRAM.
