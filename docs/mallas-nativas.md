# Mallas nativas puras (KYTY_MALLAS_PURAS)

Demon's Souls 01.007.000 (VA del juego). Apagado por defecto; `KYTY_MALLAS_PURAS=1` + `KYTY_MALLA_NATIVA=1`.

## Ghidra: como crea, guarda y destruye el juego sus mallas (INVESTIGADO)

- `0xac0410` MeshFactory (unico llamador `0xac1860`): lee la cabecera del flujo (`0x813a40`/`0x813130`), crea el modelo
  (`0x80a330(0x148)` + `0xac36f0`), lee el bloque de vertices con `0xaa1f70` (reserva `0x7f9cf0` + lectura `0x813130`;
  tabla de secciones al principio) y los indices con `0xac26c0`, reserva la CMesh `0x80a330(0x2a8)` y llama a
  `0xaa06a0(malla, &bloque, &indices, ...)` (`0xac08bc`). La malla queda en modelo+0x70; la anterior se destruye con
  `0xaa1d10` (`0xac08d8`) y se libera (0x2a8 bytes). Despues libera los origenes ya puestos a 0 (`0x7fa380`,
  `0xaa1e50`/`0xaa1ea0`). Con el bit 0x10 crea ademas un objeto de 0x78 con un CBuffer copiado (flags 0, `0x909460` en
  `0xac0eba..0xac12af`; el viejo con `0x9093c0`) y con 0x40 la textura "BakedShadow" (`0xac1460`): fuera de esta fase.
- `0xaa06a0`: busca las secciones por FourCC con `0xaa1f50` (POS0, COL0-2, TEX0-3, QUT0, BONI, BONW, SAT_), rellena 14
  CBuffer en malla+8+i*0x28 (kIndices, kPos0, kCol0..2, kTex0..3, kBasis0, kBlendIndices, kBlendWeight,
  kSummedAreaTable) con flags 0x800 (datos externos: el V# apunta DENTRO de los bloques, sin copia; p. ej. `0xaa118a`
  -> `0x909460(.., 0x800, ...)`), y se queda los bloques: malla+0x298 = vertices, malla+0x2a0 = indices.
- `0x909460` CBuffer::Create(slot, fmt, stride, n, flags, datos): bytes = stride*n en +0x20, flags en +0x18; sin 0x800
  reserva con `0x7f9cf0` y copia (`0x90954b`); V# escrito con `0x1d10480` en `0x909819`. Flags por fotograma
  0x1|0x2|0x4|0x400|0x1000 (arenas 0x2f643f0/0x2f64408).
- `0x9093c0` / `0x909410` CBuffer::Release: si +0x10 != 0 y no (byte +0x19 & 4) libera en diferido (`0x903460`) y pone
  +0x10/+0x18/+0x20 a 0.
- `0xaa1d10` destructor de la CMesh (llamado por `0xac0410`, `0xabf940`, `0xac00f0`; `0xabfba0`/`0xabfde0` sin
  referencias): libera +0x298 y +0x2a0 con `0x903460`, `0xac33b0(+0x238)` y `0x9093c0` de los 14 CBuffer.
- Lectores de CPU del contenido: `0x909940` (devuelve el puntero, 8 llamadores) y `0x909970` (copia, 18). Ninguno
  escribe en los CBuffer de una CMesh (fase 2b de malla-nativa.h): una malla no tiene escritor de CPU tras `0xaa06a0`.
- Skinning: `0xabeb80` (llamado desde `0xa16a00`) elige por paridad (+0x104/+0x108, +0x10c/+0x110) una de dos ranuras
  CBuffer de salida en obj+0x58+i*0x28 / obj+0xa8+i*0x28 de OTRO objeto (no la CMesh) y despacha el computo
  (`0x909890` arena por fotograma; `0x913190`, `0x9f8b30`). La GPU escribe esas salidas cada fotograma: NO son mallas
  puras y quedan fuera (BONI/BONW de la CMesh, las entradas, si son estaticas y entran).

## Modos (12-09b)

- `KYTY_MALLAS_PURAS=1` (por defecto del modo): cada bloque a su VkBuffer en su PRIMER uso por la GPU, preparado en el
  sitio (lectura + VRAM visible + memcpy, tope 1 ms de cada 16 ms); ese uso ya sale por el VkBuffer y la cache del
  emulador no copia nada. Pasado el tope, al Preparer (ese uso por la cache, contado como duplicado).
- `KYTY_MALLAS_PURAS=2`: subida anticipada al crear (abajo). Log 20261209-053505-528: 1087 MiB en VkBuffer frente a
  ~70 MB que se dibujan (log sin PURAS 045741): >90 % no se dibuja; y 119429 usos llegaron antes de estar listos.

## Diseno (=2, anticipado)

- Registro: el de `MallaNativa` (src/local/malla-nativa.h): un bloque por malla+0x298 y malla+0x2a0, [bloque, fin del
  ultimo V# propio). Alta al volver de `0xaa06a0` (OnBuild), baja en `0xaa1d10` antes del destructor (OnFree).
- Con PURAS: el alta encola el bloque al hilo Preparer YA (no en el primer draw). El Preparer (prioridad baja, fuera del
  fotograma) lee los bytes con ReadProcessMemory, reserva VRAM visible y copia (o VRAM + staging) y lo deja `pending`.
  El hilo de render, una vez por fotograma traducido (`MallaNativa::Adoptar`, <= 64 bloques y <= 1 ms), solo lo envuelve
  (vkCreateBuffer + bind; con staging, una copia de GPU en el prologo). Una sola copia: el VkBuffer de la malla.
- Los draws del emulador (`BufferCache::ObtainBuffer`, solo lectura) resuelven esos rangos al mismo VkBuffer: nada se
  registra ni se vigila en la cache del emulador. Si un draw llega antes de que este listo, va por la cache (contado como
  "duplicado").
- Sin vigilancia: ni firma ni proteccion. Alta en `0xaa06a0`, baja en `0xaa1d10`; Ghidra: ningun escritor de CPU entre
  medias (lectores 0x909940/0x909970 no escriben en la CMesh). Flag 0x10 (CBuffer copiado) y skinning siguen fuera.
- Liberacion: `0xaa1d10` -> fosa; se destruye cuando ninguna lista nativa lo tiene fijado y la GPU acabo.

## API (src/local/mallas-puras.h)

```cpp
MallasPuras::Vista v = MallasPuras::Buscar(vaddr, bytes);          // por V# base, cualquier hilo
MallasPuras::Vista v = MallasPuras::BuscarRanura(cmesh, slot, &n); // por identidad: CMesh + ranura 0..13
if (v) { VkBuffer vb = static_cast<Libs::Graphics::Buffer*>(v.buffer)->Handle(); /* + v.offset */
         RnEnvio::AlReciclar(lista, &MallasPuras::SoltarCb, v.buffer); } // soltar SIEMPRE la fijacion
```

Vacia = no hay VkBuffer puro (skinning, aun subiendose, fallida, liberada): la via nativa usa su camino propio.

## Linea de log

`[mallas-puras]` cada 5 s: mallas vivas, bloques, en VkBuffer (MiB), por subir/cola, encoladas al crear, subidas,
envueltas (ms en el render), invalidadas, liberadas, fallidas, busquedas nativas ok/falladas, usos de draw que aun
fueron a la cache del emulador (duplicado), VRAM / RAM de sistema / RAM del juego devuelta.

## RAM / VRAM

- VRAM: un VkBuffer por bloque (paginas enteras). Con PURAS tambien las mallas que se crean y no se dibujan nunca
  (malla-nativa fase 1c: ~la mitad de ~46000 en una partida), hasta su `0xaa1d10`. Lo dira la linea.
- Cache del emulador: 0 bytes por malla servida (no se registra). RAM del juego: el bloque sigue en la RAM emulada (es
  memoria del juego); `KYTY_MALLA_NATIVA_RAM=1` la devuelve (MEM_RESET) como antes.

## 12-09c: historial de mallas dibujadas + tope del sitio por bloque (KYTY_MALLAS_PURAS=1)
- DATOS (log 20261209-054711-926, 2.a carga = primera llegada al Nexo): 21 tirones >25 ms (max 91 ms) frente a ~10 sin PURAS
  (log 031211); 324 preparadas en el sitio y 333 por encima del tope, 8577 usos de draw a la cache del emulador esperando.
- El tope de 1 ms/16 ms se miraba ANTES de preparar: un bloque grande lo pasaba entero en ese fotograma. Ahora en el sitio
  solo bloques <= 256 KiB y 0.5 ms de cada 16 ms; el resto al Preparer. La linea nueva da la mayor preparacion en el sitio.
- Historial (KYTY_MALLAS_HISTORIAL=0 lo apaga): en su primer uso cada malla deja su clave de contenido (tamano + 3 ventanas
  de 64 B leidas de la memoria del juego, una vez; sin vigilancia). Al crearla el juego de nuevo (vuelta de 0xaa06a0) con
  esa clave va ya al Preparer (pantalla de carga) y el render solo la envuelve (Adoptar). Se guarda en
  _PipelineCache/local/mallas-historial.bin: la 1.a visita de un mapa en una sesion nueva tambien lo usa si ya se vio antes.
  Solo lo dibujado: VRAM ~ la de =1 (43 MiB), no el gigabyte de =2.
- HIPOTESIS a validar en el log: tirones de la llegada al Nexo <= 10; "encoladas al crear por historial" vs "dibujadas luego".

## 12-09d (log 20261209-061111-262, Boletaria -> Nexo -> Boletaria)
- "dibujadas luego 0" era un fallo de la MEDIDA: las encoladas por historial ya tienen VkBuffer (Adoptar) en su primer
  draw y Lookup las devuelve por el camino compartido, antes de donde se contaban. Ahora se cuentan ahi. El historial si
  actua: 1659 encoladas al crear y 2005 envueltas en 4.9 ms en total.
- "en el sitio la mayor 2.05 ms" con tope 0.5 ms: PrepareOne reserva con VMA (vkAllocateMemory en el render hasta 1.89 ms
  en ese log) y toma el candado exclusivo; no se puede acotar antes. En el sitio queda APAGADO (KYTY_MALLAS_SITIO=1).
- Picos: 196.9 ms = fotograma de llegada (545 MB de subidas, gpu_wait 92.9 ms; sin PURAS el mismo fotograma 147 ms con
  540 MB); 114.9 ms = pantalla de carga (idle 43 ms, cpu 15 ms). Ninguno es de mallas (MiB de mallas: 51 en total).
