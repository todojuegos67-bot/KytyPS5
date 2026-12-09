# Sombras 100 % nativas — mapa de Ghidra (eboot PPSA01341 01.007.000)

Fuente: Ghidra 12.2 headless sobre el proyecto `ds` (copia `/tmp/pjs25`, solo lectura), scripts
Dec/Refs/Dis/Find/Str. Direcciones = offset dentro del eboot (como en el resto de `docs/` y `ds-settings.cpp`).
**INVESTIGADO** = leído en la descompilación o el desensamblado en la dirección citada.
**HIPÓTESIS** = deducción que falta confirmar en ejecución.

## 0. Contexto de pase (`rc`, el `param_3`/`param_4` de todos los jobs de render)

| campo | qué es | prueba |
|---|---|---|
| `rc[0]` | envoltorio del command buffer (contexto Agc; `+0x1f8` = DCB, `+0x1d8/+0x1e8/+0x1f8` 3 estados de raster) | 0x912080, 0x911900, 0xa13e60 |
| `rc[5]` | datos del fotograma de la vista (`frame`) | 0xa11220 (`lVar2 = param_4[5]`), 0xa0bc70 (`[RSI+0x28]`) |
| `rc[7]` | juego de render targets del renderer | 0xa11220 (`param_4[7]+0x1658/+0x328..0x340`), 0xa13650 |
| `rc[8]` | conjunto de cámaras de la vista (cámara principal `+0xc`/`+0xc4`, cascadas desde `+0x100`) | 0xa0bc70 (`[RSI+0x40]`), 0x9e15c0 (`param_2+0x40`) |
| `rc[0xa]` | puntero al bloque de cámara del pase actual (0x1d70 bytes) | 0xa11220 bucle, 0xab6540 (`param_3[10]`) |
| `rc[0xb]` | datos de index-culling (XPR) | 0xa11220 (`+0x2d59c`), 0xab6540 (`+0x2d460+c*0x50`) |
| `rc[0xd]` | config del renderer (convars: `+0xcd` r_enableCascadeShadows, `+0xa00` r_virtualGeometryNumShadowCascades, `+0x828`, `+0xd86`) | 0xa11220, 0xa13e60 |
| `rc[0x10]` | contenedor de listas de draw del pase | 0xa11220, 0xa13e60 (`lVar4`) |
| `rc[0x12]` | nombre del pase ("Sun Cascade N", tabla 0x25101a0/0x25101ac) | 0xa11220 |
| `rc[0x14]` | sesgo de profundidad de la cascada {pendiente f32, constante f32} | 0xa11220, 0xa13e60 |
| `rc[0x15]` | índice de cascada (0..3) | 0xa11220, 0xa13e60 |
| `rc[0x16..0x1f]` | ranuras de la tabla R (punteros GPU); el material elige cuáles con la máscara `mat+0x3f4` | 0xab57d0 |
| `rc[0x27]` | índice de pase del material (0 = profundidad; 0xc = otra variante) | 0xa13e60, 0xa84de0 |

## 1. Quién construye el pase de sombras y el bloque de sesgo/modo (INVESTIGADO)

Cadena: `0x1044e90` → **RenderView 0xa12d00** → `0xa0dc60`, **0xa0de50** (culling), `0xa0eb80` (pases) →
**CascadedShadows 0xa11220** (`FUN_00999220(...,"CascadedShadows")`).

- **0xa11220** (`param_2` = objeto luz del sol; exige `cfg+0xcd==1` y `luz+0x2a4 & 1`). Bucle c = 3,2,1,0:
  - `rc[10] = *(frame+0xdd8+c*8)` (cámara de la cascada), `rc[0x14] = *(luz+0x250+c*8)` (sesgo),
    `rc[0x15] = c`, `rc[0x10] = frame+0xc818+c*0xae0` (listas), `rc[0x12]` = nombre.
  - si `*(rc[0xb]+0x2d59c - (3-c)*0x50) == 1`: job **IndexBufferCullShadowCascade** (callback **0xa135b0** →
    **0xab6540** "XPR Index Cull": compute de GPU que recorta los índices; espera con `0x8351b0`).
  - job **RenderShadowCascade** (callback **0xa13650**), ambos por `0xa04ed0` (flags 0x302, contador
    `frame+0xea0+c*8`).
  - Tras las 4: para `rc[7]+0x328/0x330/0x338/0x340`: `0x912080` (fija ese depth target) + **0xa13e80**-alias
    **0x913e80** (si `+0x1e3 & 0x20`: descompresión HTILE `0x1d22230`/`0x1d10e00`; si no, `0x1d18830` espera/flush).
- **0xa13650** RenderShadowCascade: `0x912080(rc[0], rc[7]+0x758+(c+0x29)*0x50)` = SetRenderTargets con el juego
  de targets de la cascada (`rc[7]+0x1428+c*0x50`; depth en `+0x40` → `+0x1468+c*0x50`), luego **0xa13e60**.
- **0xa13e60** (dibujo de la cascada):
  - `0xa00eb0(rc,0)` (constantes de vista; Ghidra no la descompila, *HIPÓTESIS*: sube el bloque de cámara a la ranura R).
  - **Bloque de sesgo/modo**: `0x902350(pendiente, constante, cfg global 0x2f65f58, 0x40, cull=0/1/2, 0)` tres veces
    → escribe `ctx+0x1d8` (cull 0), `+0x1e8` (1), `+0x1f8` (2). **0x902350** compone `PA_SU_SC_MODE_CNTL`
    (`0x1000008`, o `0x1001808` = poly-offset activo si pendiente o constante ≠ 0, | cull) y los dos floats.
    **0x911900** (llamada por **0xa84de0** por material según `mat+0x3e0`: 2→`+0x1f8`, 1→`+0x1e8`, otro→`+0x1d8`)
    emite el registro con `0x1d182f0` y `PA_SU_POLY_OFFSET_FRONT/BACK_{SCALE,OFFSET}` multiplicando la pendiente
    por `DAT_0237e4e4`. Por eso el log ve `c2f00000`(-120 = -7.5·16) en c0-c2 y `c2000000`(-32 = -2·16) en c3,
    modo `01001a4a`/`01001a48`: es este bloque, que vive en la memoria del command buffer (0x262eff800, 0x278c00700… son
    direcciones del DCB, no del juego). Si `cfg+0xd86` se usa el estado fijo `DAT_02f0a5f8+0x168`.
  - `0x911ab0(ctx, DAT_02f0a5f8+0x218, 0xff)` (estado de profundidad del pase).
  - `rc[0x27]=0`: **0xab57d0** lista 0 y lista 1; si `c < cfg+0xa00`: **0xa57af0** (VirtualGeometry, sombra);
    si `rc[3]+0x88`: `0xa9c9a0`; `rc[0x27]=0xc`: 0xab57d0 lista 3; `rc[0x27]=0`: **0xab6080**(XPR, pase c);
    `rc[0x27]=0xc`: 0xab6080 (pase c+4 = "ShadowFadeOut", tabla de 0xa0d740: `XPR_kSMLT_Shadow` 0..3,
    `XPR_kSMLT_ShadowFadeOut` 0..3 tipo 6).

## 2. Matrices de cada cascada (INVESTIGADO)

- **0x9e15c0** (llamada desde la preparación de vista `0xab1acb` en `0xab1c80`): calcula cada fotograma los 4
  cortes a partir de `cfg+0xd4..0xe8` (sunShadowMaxDistance, sunShadowCascadeDistance0..3) y el FOV
  (`"Cascade[%d]: Center: %.3f Radius: %.3f MaxDist"`). Escribe en `cams = rc[8]+0x100`:
  - `cams + c*0x18`: {.., centro f32 (+8), radio f32 (+0xc), banderas u32 (+0x14, se le hace `|= 0xc22`)}.
  - Llama **0x9e21d0** ×4: `(vista, .., &esfera[c], cams+0x60+c*0xf0, cams+0x420+c*0x130)`.
- **0x9e21d0**: cámara de la cascada (luz a `cfg+0xec` sunShadowLightDistance). Bloque de **0xf0 bytes en
  `rc[8]+0x160+c*0xf0`**: `+0x00..0x40` proyección ortográfica 4x4 (`0x8e7290(2r, 2r, …)`) con el ajuste a texel
  según el ancho del mapa (`0x900e10(rc[7]+0x320)`), `+0x88..0xe0` base y posición de la luz (`0x86f560`),
  `+0xe8 = 10.0` (cerca), `+0xec = r + …` (lejos). Luego **0x9e2750** construye el frustum (0x130 bytes,
  `rc[8]+0x520+c*0x130`, `0x99b170`) alargado hacia la luz.
- **0xa0bc70** (culling de cascadas, llamado por 0xa0de50): por c=0..3 reserva el **bloque de cámara 0x1d70**
  (`0xa19520`), `[0]=ancho`, `[1]=alto` del mapa (`rc[7]+0x320` `+0x264/+0x268`), `[2]=c+2` (índice de vista),
  copia el bloque 0xf0 de la cascada desde `+0xc`, y lo guarda en **`frame+0xdd8+c*8`** (lo que lee 0xa11220).
  **0xab6540** combina ese bloque en la matriz vista-proyección que sube a la GPU (`pfVar39[0..15]`).

## 3. Lista de objetos que proyectan sombra (INVESTIGADO salvo indicación)

- **0xa0bc70** lanza por cascada un **"CRenderer::FrustumCullObjectsJob"** (`0xa04ed0`, callback **0xab3310**) con
  parámetros (0x48 bytes): `[2] = frame+0xc818+c*0xae0` (contenedor; vaciado antes con `0x9fdfc0`),
  `[3] = frustum rc[8]+0x520+c*0x130`, `[5]` nombre, `+0x34/+0x3c = 1<<c` (máscara de cascada), `+0x38 = 1`
  (tipo "sombra"), `+0x40 = *(cams+0x14+c*0x18)`, `+0x44 = c+2`. Contador `frame+0xe88+c*8`.
- **0xab3310** → `0xaae980` (cull por frustum) → **0xab2e50** (ordena las entradas por clave, malla `+0x70`,
  LOD `mesh+0x198`) → **0xab3360** (reparte en listas): entrada de 0x20 bytes
  `{u64 clave, inst*, ?, i32 submalla (+0x14), u32 banderas (+0x18)}`; `inst[0]` = objeto (`obj+0x20` = material),
  `inst[2]` = malla, `inst[5]` = puntero GPU de constantes de instancia (transformada).
  En vista de sombra (`+0x38 == 1`) solo pasa si `mat+0x3f0 & 4` (proyecta sombra) y `(mascara<<14) & mat+0x3f0`
  (bits 14..17 = cascadas permitidas) y `mascara & 0x1f & ...`; lista 1 si `mat+0x3d0 & 1`, lista 0 para mallas
  tipo 1 (`mesh+0x19c & 0x3f`), lista 3 si la submalla tiene `banderas & 7` y `mat+0x3d0 & 0x1000` con `cfg+0xcf`.
  Las listas son vectores en `contenedor+0x178+k*0x28` (`begin,end,cap`).
- Por draw (**0xab57d0**, igual que el GBuffer): `0xa84ee0`→**0xa84de0** material (programa del pase en
  `mat+0x78+rc[0x27]*0x38`, `0x914200`; estados `0x9113a0` / `mat+0x4b8`; raster `0x911900` como arriba; el alfa-test
  va en el PS del pase y sus texturas en el material), `0xabc4b0`→**0xabc100** malla (`rc[0x19] = inst[5]`
  transformada; `0x9f80a0`: `rc[0x16]` = flujo de vértices `submalla+0x30+(doble búfer)*0x60+0x58`, o
  `geom+0x70+0x238`; `0xaa1e20` índices), tabla R por `mat+0x3f4` → **0x9819d0**, y `0xaba900`→**0xac3580**→
  **0x914360** (DRAW_INDEX: cuenta `submalla+0x38`, inicio `+0x3c`).
- XPR (**0xab6080**, pases c y c+4): draws `DRAW_INDEX_INDIRECT` cuyos índices y argumentos los escribe el compute
  de 0xab6540 (`0x909460` 0x1c00000 índices máx.). *HIPÓTESIS*: las entradas son las mismas mallas estáticas con
  índices recortados por triángulo; para dibujar en nativo basta el índice completo (sin el recorte).
- VirtualGeometry **0xa57af0** (solo c < `cfg+0xa00`): otra fuente de casters (terreno/geom. virtual) sin mapear aún.

## 4. Destino y envío

- Mapa: `rc[7]+0x320` (textura; ancho/alto en `+0x264/+0x268`). Cada cascada tiene su depth target
  (`rc[7]+0x1468+c*0x50`, y `+0x328..+0x340` para la descompresión final) (INVESTIGADO en 0xa13650/0xa11220).
  Tamaño y formato en ejecución (log `[rn-sombras] listo`): **1024x1024, formato 126, 4 cascadas**.
- Orden: cascada 3, 2, 1, 0; dentro: lista 0, lista 1, VG, lista 3, XPR c, XPR c+4; después HTILE ×4.
- Envío: todos son jobs de `0xa04ed0` encolados en el contexto de la vista; el command buffer se cierra y se envía en
  **SubmitJob 0xa18840**, que espera los jobs con **0x8351b0** (también usado en 0xab6540 para esperar al cull).

## 5. Diseño del renderer nativo (Fase 2)

Objetivo: el emulador no traduce ningún paquete del pase de sombras; se dibuja desde las estructuras de arriba.

1. **Punto de lectura** (hilo del juego): al terminar los 4 FrustumCullObjectsJob (contadores `frame+0xe88+c*8`,
   o sea antes de que 0xa11220 cree sus jobs) leer: matrices `rc[8]+0x160+c*0xf0` (o el bloque `frame+0xdd8+c*8`),
   sesgo `luz+0x250+c*8`, y las listas `frame+0xc818+c*0xae0` (+0x178+k*0x28, k=0,1,3).
2. **Por entrada**: `inst[2]` malla → submalla `mesh+0x130+0x20+idx*0x48` → flujo de vértices (`+0x30`/`+0x58`) e
   índices (`+0x38/+0x3c`) → **caché de mallas nativa existente** (`rn-sombras.cpp`, clave = dirección del búfer);
   `inst[5]` → transformada (leer 3x4 de esa dirección GPU, que es memoria compartida); material `obj+0x20` →
   alfa-test (`mat+0x3d0` y textura del PS) → elegir shader nativo VS2 opaco o con descarte.
3. **XPR**: dibujar las mallas de 0xab6080 con su índice completo (sin el compute de 0xab6540).
4. **Dibujo**: los 4 mapas 1024² D32 en Vulkan con los shaders de `tools/rn/vs2`, sesgo = (pendiente·16, constante)
   como `vkCmdSetDepthBias`, cull según `mat+0x3e0`.
5. **Quitar al emulador el pase**: hace falta que el juego NO grabe 0xa13e60 (o que el emulador descarte su tramo).
   Opciones: (a) dejar `cfg+0xcd` como está y saltar el tramo entre el SetRenderTargets de la cascada y el HTILE
   (ya identificable por los depth targets `rc[7]+0x1468+c*0x50`), (b) gancho en 0xa13650. (b) es un parche al código
   del juego: **está prohibido por la regla del usuario** salvo que él lo autorice.
6. Sincronización: el job nativo se encola antes de 0xa18840 y el pase de luz (ResolveSunShadowJob 0xa0a800 /
   `0x9dffe0` "ResolveSunShadows") espera un semáforo del nativo.

Pendiente antes de implementar (no hay datos aún): layout exacto de `inst[5]` (constantes de instancia), mallas
con piel (doble búfer `submalla+0x30`), contenido de VirtualGeometry 0xa57af0 y si el juego lee el mapa con la
textura `rc[7]+0x320` como array o atlas.

## 6. El híbrido como guía y como referencia (log 20261209-045741-651, build 5e58796dd)

Correspondencia entre lo que el híbrido ve por draw y su origen en el juego:

| dato del híbrido | origen en el juego | estado |
|---|---|---|
| bloque INDIRECT de sesgo/modo (`escD`, `modo 01001a4a`) | `ctx+0x1d8/0x1e8/0x1f8` escrito por 0xa13e60 con 0x902350; valores de `luz+0x250+c*8` | INVESTIGADO |
| destino (depth 1024², formato 126) | `rc[7]+0x1468+c*0x50` vía 0x912080 en 0xa13650 | INVESTIGADO (tamaño/formato: log) |
| flujo `[0] … camara` (0x2e1600000, stride 12) | ranura R de la vista (bloque `frame+0xdd8+c*8` subido por 0xa00eb0) | HIPÓTESIS (0xa00eb0 no descompila) |
| flujos de vértices `[2..4]` (pos stride 12, 2×stride 4) | `rc[0x16]` = `submalla+0x30+k*0x60+0x58` (0x9f80a0) | INVESTIGADO el puntero; HIPÓTESIS que sean esos V# |
| IB + inicio/cuenta (p. ej. 1092) | `submalla+0x38/+0x3c` en 0xac3580/0x914360; XPR: índices de 0xab6540 | INVESTIGADO |
| PGM ES/VS2 | programa del pase `mat+0x78+rc[0x27]*0x38` (0x914200) | INVESTIGADO el puntero |
| transformada (UBO/R de instancia) | `rc[0x19] = inst[5]` (0xabc100) | INVESTIGADO el puntero; layout pendiente |

Plan de validación draw a draw (detrás de `KYTY_SOMBRAS_PURAS`, apagado): el lector nativo recorre las listas
`frame+0xc818+c*0xae0` y, para cada entrada, calcula {IB, inicio, cuenta, bases V#, sesgo, destino}; el híbrido sigue
dibujando y, por draw, compara con lo que él descodificó del PM4 (mismo orden: lista 0, 1, 3, XPR c, c+4). Solo
cuando una cascada dé 100 % de coincidencias en N fotogramas se le quita al emulador. El dibujo Vulkan, los
shaders VS2 y la caché de mallas del híbrido (`rn-sombras.cpp`, `rn-envio.h`) se reutilizan tal cual: cambia solo
la fuente de los draws (estructuras del juego en vez del PM4).

## 7. Transformada de instancia y tabla R (INVESTIGADO 12-09)

- 0xab57d0 en 0xab5943: `R8 = [inst+0x28]` (= inst[5]) → 0xabc4b0 → 0xabc100(malla, rc, submalla `[e+0x14]`,
  banderas `[e+0x18]`, inst[5]) → **0xa2c160**: `rc[0x1f] (rc+0xf8) = 48 bits de [inst[5]+8]` = dirección GPU de las
  constantes de la instancia (transformada). Llega al shader por la ranura R bit 0x200 de `mat+0x3f4`.
- Tabla R por draw (0xab57d0): array de punteros GPU `rc[0x16..0x1f]` filtrado por `mat+0x3f4`
  (bit0 rc[0x16] vértices 0x9f80a0, bit1 rc[0x17] vista, …, bit9 rc[0x1f] instancia), y **0x9819d0** la escribe como
  user-data de 2 dwords (`0x1d0edf0`/`0x1d0cfd0`) en cada etapa activa (bits 0-3 → etapa 2, bit4 → 1, bit5 → 0).
  Consecuencia para el modo 2: el VS2 traducido que ya usa el híbrido lee lo mismo a través de esa tabla, así que el
  grabador nativo solo tiene que construir la tabla R (los mismos punteros) y usar el pipeline del programa
  `mat+0x78+pase*0x38`; el contenido de la transformada no hace falta descodificarlo en la CPU.
- Teselado: 0xaba900 → 0xa2a150(inst[5]) si `banderas & 8` y no `[ctx+8] & 4`: queda al camino original.

## 8. Modo 2 (KYTY_SOMBRAS_PURAS=2): listas 0/1/3 que el juego NO emite

Ghidra (12-09): **0xab57d0**`(p1, cont, rc, lista, cascada)` recorre el vector `cont+0x178+lista*0x28` {begin, end}
(entradas de 0x20) y solo lee begin/end; por entrada: si el objeto no está residente (`obj+0x6c != 0xb`,
`0x8b13f0(obj) == 0`, `obj+0x68 == 0`) pide su carga por vtable; `obj+0x6d = 1`, `obj+0xa3 &= ~2`; material
0xa84ee0 (solo si cambia), malla 0xabc4b0(inst[2], rc, sub, flags, inst[5]), tabla R por `mat+0x3f4` (0x9819d0),
draw 0xaba900. Prólogo 0xab57d0..0xab57e3 (20 bytes, sin relativas). La DCB es `**rc[0]` (CommandBuffer del Agc).

Diseño (rn-sombras-puras.cpp + rn-sombras.cpp `Puras*`):
1. Gancho en 0xab57d0, solo dentro de 0xa13e60 (mismo `rc`) y listas 0/1/3. Por entrada lee inst, malla, submalla,
   banderas, material, `r1f = [inst[5]+8] & 2^48-1`, `r17 = rc[0x17]`.
2. `RnSombras::PurasInyectar`: si la captura de la cascada (render-nativo) es de una instancia que el híbrido SUSTITUYE
   por tramos, cada entrada con plantilla estable y malla ya lista (MALLA-NATIVA o caché de rn-sombras) es nativa:
   se escribe una marca NOP R_ZERO de 6 palabras ("SPUR") en la DCB y esos draws entran en la captura con
   `paquete = marca`; OnClose los graba con el código/pipelines del híbrido como un tramo que sustituye la marca.
3. El juego emite las demás en su sitio, detrás de la marca (con su lado: +0x6d/+0xa3 en las nativas). VG, piel
   (no residente o sin plantilla), XPR, teselado: el juego, mismo orden.
4. Plantilla (aprendida del PM4 de las que emite el juego, 1 pase de cada 8 entrada a entrada con su rango de DCB):
   V#/IB/inicio/cuenta/VS/rasterizado del draw + `filas = r1f + obj_off`, `t3 = r1f + t3_off`, `cámara = r17 + cam_off`.
   Usable tras 3 emisiones iguales. No aprendibles (siempre el juego): VS2, PS que descarta, indirectos, cuaternión.
5. Desarrollo: `KYTY_SOMBRAS_PURAS_COMPARA=1` vuelca 64 emparejamientos juego/PM4 (`[sombras-puras-cmp]`).
   Contadores: `[sombras-puras] cascada N (modo 2)` y `[sombras-puras-2]` (nativas, al juego por motivo, HUECOS).
