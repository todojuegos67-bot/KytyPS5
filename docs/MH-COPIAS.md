# MH-COPIAS: una sola copia de cada dato (RAM o VRAM, nunca las dos)

Rama `kyty-mh-copias` (desde `tj/tirones-gpu`). Datos: log `E:\Demon's Souls PC\logs\20261214-055251-490.out.log`
(9950X3D, Boletaria, quieto, ~56 fps, 18 ms/fotograma).

## Inventario (por fotograma salvo que se diga)

| Copia | Donde | Tamano medido | Se puede quitar? |
|---|---|---|---|
| Constantes del juego al anillo | trabajadores de copia + revision en la entrega (`[corte-anillo]`) | 2773 copias/fotograma, ~10 MB, 0.82 ms en el hilo de render; recopiadas 0 | NO. Dead end (general.md): el juego reescribe constantes ~100 us despues sin etiqueta; diferir/VRAM/espejo del host = desajustes, -3.3 %, -0.85 %, GPU 0.84 -> 2.56 ms. Recortar al rango estatico: 0.25 % elegible. |
| Anillo de subida de imagenes (staging) | `bufferCache.cpp` `BufferCacheStagingRingSize` | 768 MiB de RAM visible por la GPU (tiron9); uso real 61 MB/30 s (`[tex-nativa-coste]`), anillo lleno 0 (`[sync-pronto]`) | SI con validacion andando: 256 MiB = -512 MiB RAM. Detras de `KYTY_MH_COPIAS=1`. |
| Subida de trozos de textura | tex-nativa N2: memcpy del juego directo a la GPU, sin escribir la RAM emulada | 61 MB/30 s | Ya es copia unica. |
| Texturas RAM+VRAM | `[doble-copia] texturas` | 64 MB duplicadas; 2908 MB ya solo en VRAM | Resto pequeno; offload de texturas apagado desde 11-13 por texturas negras: NO. |
| Mallas RAM+VRAM | `[doble-copia] buferes de malla`, `KYTY_MALLA_NATIVA_RAM` | 129.4 MB en las dos | NO seguro: carrera documentada en `malla-nativa.h` RamOn (escritura de la CPU entre la firma y el MEM_RESET se pierde; las paginas quedan RW sin vigilancia). |
| Bufferes del emulador sobre mallas ya nativas | `BufferCache::NativoDupPass`, `KYTY_NATIVO_SIN_DUP` | 0 MiB en este log (19456 usos "duplicado" durante la carga) | SI: se recrean desde la RAM intacta; contador "vueltos" debe ser 0. Detras de `KYTY_MH_COPIAS=1`. |
| Imagenes con la misma direccion | `[vram-desg]` | 12 imagenes, 135 MiB VRAM | NO: aliasing de formatos/vistas; riesgo de parpadeo. |
| Readbacks | `[fps]` download / `sync_downloads` | 0.01-0.04 ms, 4-12 por 5 s | Ya minimo. Atajos de readback = dead end (-8 %, cuelgues). |
| Caches del driver | `[drv-cache]`, `[drv-pipe]` | cache de modo tabla 169 MiB archivo -> +212 MiB RAM; driver fuera de VMA 4220 MiB VRAM | La tabla ya tiene `KYTY_DRV_SIN_CACHE_TABLA=1` (cuesta compilaciones/tirones al entrar). Pipelines del driver: no controlables. |
| Memoria del juego importada (`VK_EXT_external_memory_host`) | tiron7, FRAME-NATIVO2 | apagados | NVIDIA rechaza importar memoria READONLY (log 20261120-000053); arenas importadas exigen etiquetas al completar la GPU. No es valido para todas las GPUs: NO por defecto. |

## Implementado

`KYTY_MH_COPIAS=1` (apagado por defecto; `src/port/ds-settings.cpp`): pone, sin pisar lo puesto a mano,
`KYTY_NATIVO_SIN_DUP=1` y `KYTY_STAGING_RING_MB=256`. Linea `[mh-copias]` con el ahorro esperado.

Ahorro esperado: RAM -512 MiB (anillo); VRAM la que diga `[nativo-dup]` (0 MiB quieto en 1-1; solo hay
duplicados mientras se preparan mallas). Para todas las GPUs (solo tamanos de memoria; nada de extensiones).

Validar andando 1 min en Boletaria: `[sync-pronto] ... anillo de staging lleno sin esperar` y `[fps] max` iguales que
sin el; `[nativo-dup] vueltos a crear 0`. Si el anillo se llena, descartar el cambio del anillo (tirones).

## Revision para la arquitectura multihilo (kyty-base-multihilo, DISENO-MULTIHILO.md §8)

Lo medido en el Kyty de un hilo no se da por cerrado. Para cada copia: que la obligaba, el PS5 o el diseno viejo.

| Copia | Que la obligaba | En el diseno nuevo |
|---|---|---|
| Constantes al anillo (~10 MB, 2773 copias) | **Diseno viejo**: las etiquetas de fin (EOP/RELEASE_MEM) se escriben AL TRADUCIR, asi el juego da el trozo por leido y lo reescribe antes de que la GPU lo lea. El PS5 no lo obliga: alli la GPU lee en vivo y el juego solo reutiliza tras la etiqueta real. | Lectura en el sitio del arena importado con etiquetas AL ACABAR la GPU (FRAME-NATIVO2 VIVO). Simulado: `tools/mh-copias/sim-etiquetas.cpp` da **0 diferencias** en vivo con etiqueta al acabar (N = 1, 2, 3, 5, 6 bufferes) y diferencias con etiqueta al traducir (91138 con N=1). Coste que si impone el PS5: el juego espera a la GPU real (en la simulacion la espera de la CPU sube con N=1-2); con traduccion multihilo esa latencia baja. Interfaz T implementada: `src/local/mh-copias.h` `CanReadGuestDirect` (solo atomicos), detras de `KYTY_MH_LECTURA_DIRECTA=1`, apagado, a validar con `KYTY_MT_VERIFICA=1`. |
| Instantanea copy-on-write con proteccion | — | **No conviene**: ~2500 paginas/fotograma bajadas a solo-lectura = ~2500 IPIs de TLB por fotograma (Windows: 1000 pares = 3,5-5 %); cuesta mas que la copia de 0,82 ms. Es coste de Windows, no del PS5 ni del Kyty viejo. |
| Texturas: copia en RAM | **Diseno viejo**. Los negros del 13/11 (offload): un hilo que no podia esperar al hilo de render (trabajador de subida, especulacion) tocaba bytes soltados y leia ceros (texture-offload.h, "miss"). | En el diseno nuevo un miss del traductor se apunta como M y corta el trozo: se restaura en la materializacion, nadie lee ceros. Ademas tex-nativa N2 ya sube los trozos sin pasar por la RAM (2908 MB solo en VRAM); quedan 64 MB. Pendiente de la rama kyty-mh-texturas (`Download*` en M). |
| Mallas (RamOn, 129 MB) | **Diseno viejo**: soltar paginas RW sin vigilancia; una escritura de la CPU entre la firma y el MEM_RESET se perdia. Ghidra: tras 0xaa06a0 la CPU solo las lee por 0x909940/0x909970 (enganchados). | Proteger solo-lectura UNA vez al crear la malla (no por fotograma), fault -> M de restauracion. Seguro por diseno; falta implementarlo con el filtro de excepciones del kernel. |
| Importar memoria del host | NVIDIA rechaza importar paginas READONLY (limite del driver). | Los arenas DefaultTagg se importan RW (FRAME-NATIVO2), valido en NVIDIA y AMD; donde no haya `VK_EXT_external_memory_host` (Intel/otros), `CanReadGuestDirect` dice "copia necesaria" y se copia al subanillo ReBAR (`KYTY_ANILLO_REBAR`, ya existe): misma imagen en todas las GPUs. |

Lo que de verdad impone el PS5: el juego no reutiliza un trozo hasta ver la etiqueta de fin de la GPU, asi que leer en
el sitio obliga a escribir esa etiqueta cuando la GPU acaba de verdad, y la CPU del juego espera lo mismo que en el PS5.
