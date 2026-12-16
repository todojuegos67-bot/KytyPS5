# Kyty base multihilo: diseño (modelo PS5 → PC)

Rama `kyty-base-multihilo`, sale de `tj/tirones-gpu`. Principio rector: **actuar como un juego de PC**. El render se
graba en varios hilos (command buffers por hilo) y se envía en orden; hay una copia por recurso; se sube solo lo que
cambia; nada se revalida.

Las decisiones se basan en la semántica de PM4/Agc, no en medidas de un juego sobre el Kyty viejo de un hilo. Esas
medidas van en el anexo A, como histórico no aplicable.

## 1. Arquitectura (nativa de base)

- El hilo de render es el **orquestador**.
- Hay N hilos de traducción, con N≥1. N=1 es el mismo camino: no existe un modo aparte de un solo hilo, y este diseño
  sustituye al hilo único.
- Cada hilo graba su propio command buffer secundario. El orquestador une en orden.
- **Sin especulación:** solo se traduce lo ya enviado.

## 2. Qué garantiza la semántica PS5 (PM4/Agc) y qué no

| Cosa | Garantía | Decisión de diseño |
|---|---|---|
| Paquetes de una DCB/ACB enviada | Son inmutables hasta que el CP la consume (contrato de envío) | Se traducen en paralelo sin vigilancia |
| Estado de registros (SET_*) | Lo define el flujo de paquetes; es determinista | Partición con un pase de estado ligero (§3) |
| Datos apuntados (V#, constantes, índices) sin etiqueta ni espera previa | **Ninguna**: el CP los lee cuando ejecuta, y la CPU puede reescribirlos después | **Opción segura:** congelar en el momento de traducir en un búfer dinámico por fotograma con N en vuelo (§5). Se mide en el emulador nuevo, con varios juegos |
| Etiquetas (RELEASE_MEM, WRITE_DATA, EOP) | Visibles para la CPU y otras colas en el orden de la cola | Es un efecto: va a la unión serial, en orden |
| WAIT_REG_MEM | Lo de detrás no empieza hasta que se cumple la condición | El elemento va en orden: corta el trozo |
| Memoria escrita por la GPU (compute→draw, CP DMA) | La propiedad pasa a la GPU hasta la siguiente sincronización | Un draw que la lee usa el recurso de la GPU (BDA o caché), no la RAM; si necesita RAM, va en orden |

## 3. Partición

1. Por DCB o pase.
2. Por rango de draws, con instantáneas del pase de estado (`CommandProcessor::SetStateOnly`, `StatePassRuns`).
3. Esperas, etiquetas que lee el propio flujo y lecturas de memoria propiedad de la GPU: son elementos «en orden».

## 4. Orden de efectos en la unión

Por cada trozo, en orden del juego:
1. materializar los fallos;
2. uploads y transiciones;
3. barreras;
4. secundario;
5. readbacks;
6. etiquetas y escrituras de memoria.

## 5. Copias: una por recurso, como en PC

| Recurso | Dónde vive | Copia del emulador |
|---|---|---|
| Texturas y búferes estáticos | VRAM, una copia; staging liberado | Ninguna extra (kyty-mh-copias / texturas) |
| Búferes dinámicos del juego | Memoria del juego importada (`VK_EXT_external_memory_host`) si el driver lo permite | Ninguna |
| Datos sin garantía (§2, fila 3) | Búfer dinámico por fotograma host-visible / ReBAR, N en vuelo, un subanillo por hilo | Una, por diseño: es el búfer dinámico de un juego de PC |

Lo que queda **medible** en el emulador nuevo (`KYTY_MT_CONGELA=0/1`, a definir con kyty-mh-copias) es leer
directamente la memoria del juego frente a congelar. Se compara con el verificador a 0 diferencias en Demon's Souls,
Wolverine y GT7. Solo se quita el congelado si da 0 diferencias en los tres.

## 6. Fases

- **F1:** orquestador genérico más simulación. **Hecha** (§9).
- **F2:** backend Kyty contra las ramas kyty-mh-*.
- **F3:** `KYTY_MT_VERIFICA=1` en el emulador, en los tres juegos.
- **F4:** retirar los modos 1, 3 y 4 de `speculation.cpp`.
- **Criterio de cada fase:** 0 diferencias y sin subir el p99 del fotograma. La ganancia se mide en el emulador nuevo,
  no se estima con el viejo.

## 8. Interfaces que necesita el orquestador (contrato con las ramas kyty-mh-*)

Reglas comunes:
- **T** = método seguro desde un hilo de traducción: sin cerrojos globales, sin `mprotect` y sin llamadas que creen
  objetos Vulkan.
- **M** = método que se difiere a la materialización serial del orquestador, en orden del juego.
- Todo lo que hace un traductor se apunta en su `EfectosTrozo`: una lista append-only y privada del hilo.
- Ningún T puede cambiar lo que ve otro traductor del mismo fotograma.

| Rama | T (traductor) | M (materialización) |
|---|---|---|
| kyty-mh-buffers (`BufferCache`) | `LookupBuffer(vaddr,size)` → hit (Buffer*, offset, época) o miss, solo lectura, con época de registro estable durante el fotograma | crear o registrar búfer, protección de páginas, `MarkGpuWritten`, readbacks (`BeginGuestReadback`), recolección de basura |
| kyty-mh-texturas (`TextureCache`) | `LookupImageView(T#)` → vista existente + época, o miss | crear imagen o vista, `Upload*`/`Download*`, transiciones de layout, sincronización de páginas |
| kyty-mh-pipelines | `FindPipeline(key)` sin cerrojo (hit) o miss con clave; catálogo de tabla congelado por fotograma; `VkCommandBuffer` secundario y subanillo de subida por hilo | compilar o crear el pipeline del miss (o pipeline de espera ya existente), publicar el catálogo nuevo |
| kyty-mh-copias | `CanReadGuestDirect(vaddr,size)` → puntero BDA importado o «copia necesaria»; `RingCopy` en el subanillo del hilo | importar arenas (`FrameNativo2Import`), cambios de propiedad RAM/VRAM |

Cuando un traductor recibe un miss:
- apunta la petición M;
- corta su trozo en ese draw;
- el resto del trozo se traduce tras la materialización.

No hay especulación: nada se traduce con un dato supuesto.

Verificador `KYTY_MT_VERIFICA=1`: traduce cada trozo también en serie y compara, a 0 diferencias, los bytes de
push/bloques, las claves de pipeline y la lista de efectos.

## 9. Fase 1: estado del código

- `src/graphics/guest_gpu/mt/orquestador.h`: el orquestador genérico, basado en un Backend con las llamadas T y M de la
  §8. Hace:
  - la partición de lo ya enviado;
  - el reparto entre N hilos (N=1 es el mismo camino);
  - el corte del trozo ante un fallo de caché;
  - la unión en orden: materializa, re-traduce el resto y aplica la salida y los efectos.
- `tests/MtOrquestadorSim.cpp`: la simulación en Linux.
  - Resultado: 5000 casos aleatorios (1-8 hilos, trozos de 8-407 elementos, etiquetas, esperas, draws que leen memoria,
    caché medio caliente) con **0 diferencias** frente al orden serial (1.212.708 trozos, 597.301 cortes).
  - ThreadSanitizer: limpio.
  - Control: un traductor que no corta ante el fallo da 143 diferencias de 200 casos, así que el verificador detecta
    los errores.
- **Pendiente:** el Backend real de Kyty, que conecta las llamadas T y M a `BufferCache`, `TextureCache`,
  `PipelineCache` y al anillo. Espera a las ramas kyty-mh-*. Hasta entonces el hilo de render del emulador sigue igual.


## Anexo A. Histórico, no aplicable al diseño

Son medidas tomadas con Demon's Souls sobre el Kyty viejo de un hilo. **No** se usan como argumento de diseño:
- 25-30 % de trabajo privado del hilo;
- estimación de −1 a +1 ms;
- anillo en VRAM peor (−3,3 %);
- constantes reescritas a los ~100 µs;
- coste de 2,5 veces del modo 4.

Fuentes: `general.md`, `docs/PLAN-NATIVO-MT.md`, `docs/RENDER-SPLIT-NOTES.md`.

## 11. Integración (14/12)

- Fusionadas `kyty-mh-copias`, `kyty-mh-buffers` y `kyty-mh-texturas` sin conflictos.
- Interfaces disponibles para el backend Kyty:
  - T: `LookupBufferMh`, `ResolveImageMt` (ticket con épocas), `CanReadGuestDirect`.
  - M: `MaterializeBufferMh`, `MaterializeImage`.
  - Regla: si el id materializado difiere del acierto, el trozo se corta.
- **Sin conectar aún al hilo de render.** Falta un traductor por hilo que grabe un rango de draws en un secundario
  desde una instantánea de estado, llamando solo a T. Los traductores del modo 4 (`Speculation::Translator`) hoy
  escriben etiquetas y tocan las cachés directamente; hay que pasar esas llamadas a M, una por una, con el verificador.
- Fusionada `kyty-mh-pipelines` (a1a8e46a1) sin conflictos. `mhSecondaries.cpp` pasa `clang -fsyntax-only`.
  `pipelineCache.cpp` no se ha podido comprobar aquí porque faltan las cabeceras de spirv-tools.
- Falta conectar:
  - ejecutores lectores con `ReadCatalogOf`;
  - el `CommandBuffer` del `CommandScheduler` sobre el secundario del `Lane`;
  - `EndRendering` antes de `Pools::Execute` e `InvalidateGraphicsState` después;
  - el traductor por hilo de §11.

## 12. Paso 2 (15/12): núcleo del orquestador listo; backend Kyty pendiente

Hecho en `orquestador.h` (sin incluir aún en el emulador: la build de Windows no cambia):
- `Config::activo` = `KYTY_MT` (0 por defecto). Único interruptor nuevo.
- Unión por trozo: `MaterializarAciertos` (Materialize* de cada acierto en orden; si el id difiere, descarta lo grabado
  desde ese draw y lo re-traduce), corte por fallo (M de la petición y re-traducción), `Verificar` (KYTY_MT_VERIFICA=1)
  antes de `Unir` (efectos en orden; EndRendering → Pools::Execute → InvalidateGraphicsState en el backend).
- `tests/MtOrquestadorSim.cpp`: dobles con el índice real `BcMh::Index`/`ReadSection` de mh-buffers, épocas por página,
  tickets de imagen con época de mapeo, uniones y alias que invalidan aciertos. 3 semillas × 5000 casos, N=1 y N=1-8:
  0 diferencias, 0 del verificador (≈3,6 M trozos, ≈63 k descartes por id cambiado). TSan limpio. Controles detectados:
  no cortar ante fallo, no comparar el id, efectos fuera de orden.

Falta (no conectado al hilo de render): el traductor Kyty que grabe un trozo en el secundario del Lane solo con T.
Hoy el camino de draw llama a M directamente: `renderDraw.cpp` 949, 1273, 1497, 1794, 1940, 2028; `renderCompute.cpp`
810, 1795, 1822, 1834, 1853, 2069; `depthRenderTarget.cpp` 338, 368, 370, 447; `colorRenderTarget.cpp` 361; además los
anillos/descriptores por hilo y `Spec::State` (rechazos) del modo 4. Cada sitio tiene que pasar a T + acierto apuntado.

## 13. Paso 3 (15/12): enganche y contexto del traductor; el traductor Kyty NO graba draws todavia

Hecho:
- `mt/mtTrad.h`: contexto por hilo del traductor (`Ctx`, `Ambito`, `Cortar(motivo)`, `ApuntaBufer`, `ApuntaImagen`),
  generico. La simulacion lo usa tal cual (los aciertos de `MaterializarAciertos` salen de el).
- `mt/enganche.h` + `GuestGpu::Process` (graphicsRun.cpp): con `KYTY_MT=1` cada envio se clasifica una vez y se cuenta
  con su motivo; log `[mt]` cada 5 s. **Ningun envio entra al orquestador** en este paso. Con `KYTY_MT=0`, `Activo()` es
  un `static const bool` falso: no se llama a nada mas.
- Simulacion: 3 semillas x 5000 casos, N=1 y N=1-8, 0 diferencias; TSan limpio; 4 controles detectados (nuevo:
  contexto sin limpiar entre trozos).

Bloqueo encontrado (por eso 0 % de draws):
- `TextureCache::ImageTicket` es opaco: el traductor no tiene `ImageId`, `Image&` ni vista hasta `MaterializeImage`.
  Toda draw liga al menos un render target (colorRenderTarget.cpp 361, depthRenderTarget.cpp 338/368/370/447,
  renderDraw.cpp 949/952) y casi todas muestrean texturas (descriptors.cpp 1638, 1674, 1792, 1997, 2545). Sin
  `VkImageView` no se puede grabar el secundario. Cortar ahi = cortar en el primer elemento de cada draw.
- `ObtainBuffer` (renderDraw.cpp 1273, 1497, 2028; descriptors.cpp 171, 1248; renderCompute.cpp 810;
  renderSuperResolution.cpp 500; graphicsRun.cpp 4555) sube datos y protege paginas: es M. `LookupBufferMh` no dice si
  el rango tiene escrituras de la CPU pendientes de subir, asi que un acierto no basta para grabar.
- Pipelines (renderDraw.cpp 1940; renderCompute.cpp 1795, 1822, 1834, 1853): crean o esperan; los aciertos sin cerrojo
  (`FindGraphicsFast` / `FindComputeFast`) existen, pero sin imagen la draw corta antes.
- `MarkGpuWritten` (depthRenderTarget.cpp 374, 472; renderDraw.cpp 3139) y `FindBuffer` de registro (renderDraw.cpp
  1794, renderCompute.cpp 2069, descriptors.cpp 2401) son M.
- Los sitios no se han tocado: sin un traductor que los recorra, una rama T seria codigo sin ejercitar.

Para desbloquear (decision de diseno, no de este paso):
1. mh-texturas: que el ticket con acierto de una imagen ya registrada y sin cambios de epoca de un handle de vista
   (solo lectura, valido mientras dure una seccion EBR como la de mh-buffers); `MaterializeImage` compara y, si cambio,
   descarta desde ese draw (lo que ya hace `MaterializarAciertos`).
2. mh-buffers: `LookupBufferMh` debe dar miss si el rango tiene escrituras de la CPU sin subir (o devolver la subida
   como peticion M que va antes del secundario en la union, §4 paso 2).
3. Con 1 y 2: traductor = ejecutor lector (`ReadCatalogOf`) + `CommandProcessor` propio desde la instantanea de
   `SetStateOnly`, grabando en `Lane::Begin` con el `Ctx` instalado; los sitios de arriba pasan a T + `Apunta*`.

## 14. Paso 4 (15/12): el ticket de imagen da vista de solo lectura (desbloquea el punto 1 de §13)

Hecho (detalle en `docs/MH-TEXTURAS.md`, «Vista de solo lectura para grabar»):
- `ResolveImageMt(..., const TexMt::Seccion&)`: con acierto y vista publicada, el ticket lleva `TexMt::VistaMt`
  (VkImageView, VkImage, serial, layout esperado, formato, ancho, alto, capas, muestras). Sin vista publicada: corte
  `VistaNueva`. Nada se crea ni se transita desde un traductor.
- Vida: `TexMt::Seccion` (EBR como `BcMh::ReadSection`, pero del trozo: se abre al traducir y se cierra tras unir).
  `UnregisterImage` quita las vistas y marca; `EraseRetired` no destruye hasta que ninguna sección anterior siga abierta.
- Materialización: `TextureCache::MtVistaSigue(ticket, id, view, layout)`; si falla, `MaterializarAciertos` descarta
  desde esa draw (ya existente).
- Transiciones de layout: efecto «transición previa» por secundario (`TexMt::PlanLayouts`), aplicado en la unión antes
  de ejecutar el secundario; otro layout de la misma imagen en el trozo: corte `TransicionLayout`.
- Nuevos motivos en `mtTrad.h`: `VistaNueva`, `TransicionLayout` (salen en el log `[mt]`).
- Con `KYTY_MT=0` o `KYTY_CACHE_MT=0` no cambia nada (ni tabla, ni publicación, ni espera de borrado).

Simulación `tests/TexMtSim.cpp` (código real: TablaVistas, Seccion/Retirar/MinimoAbierto, PlanLayouts, Orquestador,
mtTrad): traductores concurrentes, registros y bajas, alias, remapeos, cambio de modo de imagen (layout) y destrucción
con veneno. Cada caso: pasada en frío y pasada en caliente contra el camino serial.
- 3 semillas × 5000 casos, N=1 y N=1-8: 0 diferencias, 0 usos de vista liberada, 0 layouts mezclados en un
  secundario, 0 secciones abiertas y 0 imágenes retiradas sin destruir al final (≈3,6 M draws con vista por semilla y
  N; ≈187 k descartes; ≈260 k imágenes destruidas).
- TSan (3 × 600, N=1-8, y los 4 controles): sin avisos.
- Controles detectados: sin EBR (≈13 k usos de vista liberada), sección cerrada antes de materializar (≈13 k), no
  comparar vista ni layout (2444 diferencias), sin plan de layouts (22 671 layouts mezclados).
  `g++ -std=c++20 -O2 -pthread -I src tests/TexMtSim.cpp -o /tmp/texmtsim && /tmp/texmtsim 5000 3`

Pendiente: punto 2 de §13 (mh-buffers) y el traductor Kyty (punto 3), que usará esto en colorRenderTarget.cpp,
depthRenderTarget.cpp, renderDraw.cpp y descriptors.cpp (y llamará a `MtPublicarLayout` tras cada `Transit`).

## 15. Paso 4b (15/12): LookupBufferMh no acierta con escrituras de la CPU sin subir (desbloquea el punto 2 de §13)

Hecho:
- Contrato nuevo (docs/MH-BUFFERS.md): `LookupBufferMh` da miss si alguna página de 16 KiB del rango no tiene el sello
  del hilo de render igual a la época de CPU actual de su región + 1 (sucia, sin proteger, protección en cola) o si hay
  una lectura de vuelta en curso. Solo cargas atómicas; nada se sube ni se protege desde un traductor.
- `MaterializeBufferMh` lo vuelve a comprobar con el estado real (cerrojo de la región). Si se ensució entre T y M:
  `BufferId {}`, el orquestador descarta y re-traduce.
- Orquestador: si tras la M de un corte se vuelve a cortar en el mismo elemento, o hay dos descartes seguidos en el
  mismo elemento, ese elemento va por el camino serial (`Backend::TraducirUnoEnSerie`): progreso garantizado aunque la
  CPU no pare de escribir.
- Ranuras EBR: se devuelven al terminar el hilo.
- Con `KYTY_MH_BUFFERS=0` / `KYTY_MT=0`: sin espejo ni sellos; `SynchronizeBuffer` solo añade una comprobación de nulo.

Simulación (escrituras de la CPU en orden como efecto + un hilo del juego escribiendo sin orden), 3 semillas × 5000
casos, N=1 y N=1-8, más 1251 casos por semilla con la CPU concurrente: 0 diferencias, 0 datos distintos de la
referencia, 0 datos viejos grabados, 0 aciertos sobre páginas sucias, 0 del verificador. TSan limpio. Controles
detectados: no mirar los sellos, M sin revisar lo sucio (con y sin CPU concurrente), más los 4 anteriores.

## 16. Paso 5a (15/12): dos fases por draw; sondeo T y simulacion

Bloqueo del paso 5 (por eso dos fases): el draw de hoy graba comandos (`image.Transit(..., buffer.Handle())` en
`AcquireRenderTargets`, BeginRendering...) intercalados con M (`FindImage`, `FindRenderTarget`, `ObtainBuffer`); un corte
a mitad de draw dejaria medio draw en el secundario, y Vulkan no lo deja quitar. Ademas `RenderColorInfo`,
`RenderDepthInfo` y `TextureBinding` llevan `ImageId`.

Hecho:
- `mt/sondeo.h` (generico, sin Vulkan): `Sondear` hace TODAS las busquedas T de una draw/dispatch (imagenes con
  `Seccion` -> `VistaMt`, buferes, pipeline sin cerrojo, lecturas directas o copia al anillo) y devuelve el plan
  (`PlanDraw`) o un corte antes del primer comando. Transaccional: nada va al `Ctx` ni al `PlanLayouts` hasta que todo
  acierta. Choque de layout dentro de la draw o contra el plan del segmento: corte `TransicionLayout`.
- `mt/sondeoKyty.h`: la cache T real (`LookupBufferMh`, `ResolveImageMt(..., Seccion)`, `FindComputeMt`,
  `CanReadGuestDirect`). Pasa `clang -fsyntax-only` instanciado con los tipos reales. No lo incluye nadie todavia.
- `PipelineCache::FindComputeMt` (publico, = `FindComputeFast`). Motivos nuevos: `PaseEspecial`, `MemoriaGpu`,
  `FalloPipeline`.
- Con KYTY_MT=0 nada cambia: ningun archivo del emulador llama a lo nuevo; mtTrad.h solo gana valores del enum.

Reglas de materializacion que la simulacion demuestra necesarias (para 5b):
1. Por segmento, en orden: validar los aciertos de cada draw y EJECUTAR el segmento (transiciones previas + secundario)
   antes de cualquier M posterior (la M de un corte no puede ir antes que lo ya grabado).
2. Si la M de un acierto ESCRIBE la imagen (limpieza pendiente, subida) y la draw no es la primera de su segmento:
   descarte desde esa draw. Hay que preguntarlo antes de llamar a `Find*` (falta un predicado serial en TextureCache).
3. Una union de buferes durante la draw re-registra una vecina ya resuelta: la referencia es el id final (como el bucle
   "resolved again" de ExecutePreparedDraw).
4. Pipeline de graficos: la clave (`CreateGraphicsPipelineImpl`) exige `image_id`; hay que sacar su construccion a una
   funcion que solo use formatos y muestras (5b). Hasta entonces: corte `FalloPipeline`.

Simulacion `tests/MtSondeoSim.cpp` (orquestador, mtTrad, sondeo, TablaVistas, Seccion y PlanLayouts reales; dobles
de cache con los contratos de mh-buffers/mh-texturas/pipelines; limpiezas pendientes, modo GENERAL, reciclado de
imagenes con EBR, uniones de buferes): 3 semillas x 5000 casos, N=1 y N=1-8, mas 1250 por semilla con la CPU
escribiendo a la vez: 0 diferencias, 0 del verificador, 0 datos viejos, 0 vistas liberadas usadas (~2,27 M draws).
TSan (3 x 300): sin avisos. Controles detectados: grabar sin cortar ante una transicion (nuevo), M del corte antes que
lo ya grabado (nuevo), M de un acierto que escribe antes de draws del mismo secundario (nuevo), no comparar
id/vista/layout, no revisar sellos, sondeo que no corta ante fallo de pipeline.
  `g++ -std=c++20 -O2 -pthread -I src tests/MtSondeoSim.cpp -o /tmp/sondeosim && /tmp/sondeosim 5000 3`

## 17. Paso 5b.1 (15/12): programas de shader para traductores (decisiones 1 y B)

- `pipeline/programasMt.h`: indice sin cerrojo (un escritor, bajo `m_mutex`), nodos inmutables, EBR de `TexMt::Seccion`.
- `ProgramCache` (pipelineCache.cpp): `resource_plan` pasa a `shared_ptr` (B). `NuevoPlan` solo al crear/restaurar;
  una entrada descargada apunta a un plan vacio compartido (sin reservar en cada barrida); en la barrida, el
  `linear_srt` se copia (no se mueve: el objeto del plan no cambia). Deleter `BorraPlanMt`: en un traductor encola y el
  hilo de render destruye (`DrenaPlanesMt` al empezar `Get`). Con KYTY_MT=1 y KYTY_CACHE_MT != 0: `Get` publica al
  final (`MtPublica`), retira al borrar una entrada (la entrada y sus modulos se destruyen con EBR, `mt_borrados`),
  `ReleaseRetired` pasa por la EBR. Con KYTY_MT=0 `mt_indice` es nulo: ni publica, ni retira, ni aplaza nada.
- T: `PipelineCache::FindProgramMt` (vertex/pixel/compute): clave, `weak_ptr::lock` (caducado: `PlanDescargado`),
  `MaterializeResources` con lectores T y `shape_guard = nullptr` (pagina que falla o sincronizar: `MemoriaGpu`),
  permutacion con la regla de `Get`. Sin modo tabla. La M (5c) tiene que comparar id Y recursos con `Get`.
- Sim `tests/ProgramasMtSim.cpp`: 3 x 3000, N=1 y N=1-8, descargas/recargas de planes y borrados: 0 grabados distintos,
  0 lecturas de memoria GPU, 0 usos de liberado, 0 planes destruidos en un traductor (~2,5 k soltados y destruidos en el
  render), ~94 k cortes por plan descargado por semilla. TSan: limpio fuera del control sin EBR. 4 controles detectados.
- Coste con KYTY_MT=0: una indireccion por acceso al plan (~0,1 ns medidos, 3 accesos por `Get`, frente a los us de
  `MaterializeResources`). Sintaxis (clang): mismos errores de entorno antes y despues en los 7 TU.

## 18. Paso 5b.3 y 5b.2a (15/12)

- 5b.3: `TextureCache::MtEscribeAlMaterializar` (subida pendiente, limpieza DCC/HTile pendiente, huecos dispersos;
  conservador) y `mt/segmentos.h` (cada segmento se ejecuta antes de cualquier M posterior; la M que escribe la imagen
  solo en la primera draw del segmento). `ResourceSnapshot::operator==` para que la M compare recursos.
- 5b.2a: la clave del pipeline de graficos en su unidad (`pipeline/claveGraficos.{h,cpp}`, `ClaveGraficos` =
  `PipelineCache::GraphicsPipelineKey`). Sin `image_id`: quien llama comprueba las de color (antes de construir: con
  datos malos cambia solo cual de las salidas fatales sale primero) y dice si hay imagen de profundidad.
  `tests/ClaveGraficosTest.cpp`: frente a la copia literal del bloque anterior, 3 semillas x 300 000 entradas sinteticas
  (formatos, muestras, export_mapping, slots, mezcla, recorte, clip, poligonos, atributos, sin adjuntos): 0 diferencias;
  controles: campo cambiado (~267 k) y profundidad sin imagen dada por buena (~50 k), detectados.

## 19. Paso 5-1b punto 3 (15/12): extractor T de una draw (`mt/extractor.h`, `mt/extractorKyty.{h,cpp}`)

- `Extractor::Extraer` (generico) compone, en el orden de DrawIndex/DrawAuto, las piezas T: caminos especiales solo con
  registros y modos -> topologia y reinicio -> destinos de color y profundidad, PS activo -> programas
  (PrepareProgramIntoMt + FindProgramMt, pixel antes que vertex) -> especiales que dependen del programa -> texturas
  (ResolveTextureDescT) y V# (DecodificaBufer + FullyCommittedMt) por etapa, rangos de vertices, indices -> clave
  (ConstruyeClaveGraficos) -> emision -> ganchos. Devuelve `Sondeo::Necesidades` + `Plan` o un corte (transaccional: nada
  va al Ctx). `ExtractorKyty::Extraer` lo hace con las piezas reales y sondea despues. Nadie lo llama: `graphics/guest_gpu/
  mt/*.cpp` no esta en el glob de CMake; con KYTY_MT=0 (y con 1) el emulador no cambia.
- Cortes (motivos nuevos en mtTrad.h): SaltoShader, DrawVacia, CopiaEspecial (metadatos 2/5/6, prof->color,
  prof-stencil, resolve modo 3), IndicesNoCubiertos (8 bits/otro), Indirecta, Malla, Captura (FrameCapture, XprCapture,
  niebla2), PaseNativo (FrameGen::Capturing, RtParticles, ParticleNative, escena RN), EfectoDraw (direct_run,
  record_draw/paquetes, escrituras de shader, TableStore/NativeXpr), LecturaIndices (reinicio con indice propio),
  FormatoSinPublicar, MemoriaSinMapa (rango no comprometido entero), Bda (uses_dma); GDS -> MemoriaGpu. Lo que no se ve
  desde un traductor (thread_local del render, estado del ejecutor) va en `Modos`, tomado en el hilo de render por trozo
  (`CapturaModos`); la M debe volver a tomarlo y descartar si cambio.
- Hallado en DrawIndex/ExecutePreparedDraw/AcquireRenderTargets y dejado a la M (en orden, comparando con el acierto):
  PopPendingOperations, TexAnticipadaDrain, uc_check/hw_check, FindImage+BindRenderTarget (m_ds_last_depth_*),
  FrameNativo2Pump, BindImage, samplers (NativeSampler/LodBias/AF), re-FindImage de un destino no registrado, metadatos
  HTile (ClearMeta/IsMetaCleared/TouchMeta: solo valores de limpieza de la RenderState, no la clave), realimentacion de
  profundidad y layout GENERAL (los compara MtVistaSigue), NoteTarget, SombraCaida, ShadowPoolTrace, bucle de
  UnregisterEpoch. La M de destinos va EN SITIO sobre el plan (FindImage ajusta la desc): si cambia la clave, el pipeline
  de la M no es el del acierto -> descarte.
- PipelineCache::FindGraphicsMt (T, = FindGraphicsFast con su hash); SondeoKyty::PetPipeline lleva la clave de graficos.
  RenderExecutor::MtModosXpr (hilo de render). Plan de Kyty: ~16,5 KiB.
- 3b (con reescalador/frame generation): FrameGen::Capturing por si solo NO corta. Los ganchos (ObservaDraw, NoteDraw,
  AfterDraw) van diferidos en orden en la materializacion. Solo corta el grupo 2 por draw:
  - pase de flip (FlipSlot -> UpscaleComposite/BeforeFlipDraw, AfterDraw): destino de color que solapa una imagen de flip
    publicada en `mt/flips.h` (seqlock; el render publica junto a FrameGen::PrepareInputs en swapchain.cpp, solo con
    KYTY_MT=1; las 8 ultimas direcciones registradas, superconjunto de g_flips). El plan lleva `epoca_flips`; la M
    descarta si cambio (flip registrado entre traducir y materializar). FrameGen no cambia;
  - particulas RT (BeforeSceneDraw): la condicion de particula de frame-gen.cpp con registros (mezcla del destino 0, sin
    escritura de profundidad, con prueba o ANYDEPTH, no pantalla completa), sin `taken`; con KYTY_RT_PARTICLES_VS, por VS;
    con el censo de depuracion, toda draw de color;
  - ParticleNativeCapture: por VS (ParticleNativeVs, lista fija); escena RN (Modo >= 2): todo.
- Modo tabla: TableStore tras cada draw. Analisis: la parte M (store de una pareja pendiente, `table.store`) solo existe
  si TableTry pidio store para ESA draw; el orquestador no hace TableTry, asi que llega nulo. Lo que queda
  (StoreSinDraw::Note: mapa de semillas bajo su mutex; NativeXprCaptureState: copia del estado, lee binding/serial de
  los destinos, que pone la M de esa draw) es un efecto en orden: la M lo llama tras la draw con los registros de la
  draw (la instantanea del traductor). Ya no corta (Modos::tabla informa). NativeXprStore/Verify (peticiones de un uso)
  siguen cortando. Texturas: exact=false, may_fail=true (la M compara id y desc).
- CMake: `graphics/guest_gpu/mt/*.cpp|h` en el glob (extractorKyty.cpp se compila; nadie lo llama). Con KYTY_MT=0 lo
  unico nuevo que corre es la lectura de `Enganche::Activo()` (static) en cada flip con reescalador.
- Sim 3b (reescalador activo: flips registrados durante la prueba, particulas RT en semillas impares, ParticleNative),
  3 x 1 M draws, N=1 y N=1-8: 0 diferencias, secuencia de ganchos y composicion igual, 0 especiales sin cortar, 0 de mas,
  0 M en T; ~22-29 % compuestas. Control nuevo detectado: draw de flip que no corta. TSan (3 x 60 000): limpio.
- Sim `tests/ExtractorKytySim.cpp` (primera version: extractor real, dobles de caches con sus contratos, la CPU escribiendo, traductores
  a la vez que la materializacion en orden): 3 semillas x 1 M draws, N=1 y N=1-8: 0 diferencias frente a la composicion
  serial (destinos, programas, topologia, texturas, V#, vertices, indices, pipeline, emision, ganchos), 0 especiales sin
  cortar, 0 cortes especiales de mas, 0 M desde T (contadas); ~27-37 % compuestas, ~1 % descartes. TSan (3 x 60 000): sin
  avisos. Controles detectados: especial que no corta, M en T, dato de gancho perdido.
  `g++ -std=c++20 -O2 -pthread -I src tests/ExtractorKytySim.cpp -o /tmp/extsim && /tmp/extsim 1000000 3`

## 20. Paso 5-2 (15/12): grabacion T de una draw en el secundario del Lane (`mt/grabacion.h`, `mt/grabacionKyty.{h,cpp}`)

Que graba (`Grabacion::Grabador`, generico: el emulador con `vk::CommandBuffer`, la prueba con un doble), en el orden
de ExecutePreparedDraw: CommitVertexBuffers -> CommitBindings (push constants, push descriptors o set) ->
CommitIndexBuffer -> CommitGraphicsState (estado dinamico entero, feedback loop, pipeline) -> BeginRendering (solo si
cambia el pase, misma regla que SameRendering) -> la draw (EmitDrawPrimitives). Nada de Transit, barreras, M ni cerrojos
globales; ningun objeto Vulkan creado desde un traductor.
- Descriptores: `Grabacion::DescHilo` = pools por hilo CREADOS POR LA M al crear el hilo; T solo asigna, escribe
  (vkUpdateDescriptorSets sobre sets de sus pools) y reinicia los pools cuyas vallas terminaron. Escrituras:
  `DescriptorSetBuilderMt::BuildWrites` (nuevo: Build sin asignar; Build = BuildWrites + asignar, mismo comportamiento),
  la misma disposicion que CommitBindings.
- Anillo: `Grabacion::Anillo` sobre la memoria mapeada del StreamBuffer del traductor; regiones con la valla de su
  segmento; nunca espera (sin sitio: corte `AnilloLleno`). Valla = tick como el Slot de MhSecondaries (Ocupada /
  tick de la entrega / Libre si se descarta).
- Pipeline: el handle de FindGraphicsMt (lectura atomica de `Pipeline::pipeline`; desalojado: corte). El
  BindPipelineHandle (notas de escena, last_flip, rehacer) es un efecto `UsoPipeline` de la union: si el handle cambio,
  descarte.
- Estado dinamico: `ResuelveDinamicoMt` (renderDraw.cpp) = ResolveGraphicsDynamicParams con `Publica = false` (no publica
  el estado de las cascadas nativas; si alguna esta activa, corte; la union lo vuelve a mirar).
- Transiciones: el PlanLayouts del sondeo; Graba comprueba que cada uso esta en el plan con su layout (si no, corte).

Decision de Vulkan (punto 6): **el pase se abre y se cierra dentro del secundario.** vkCmdBeginRendering es valido en
secundarios (Vulkan 1.3 / VK_KHR_dynamic_rendering); el secundario empieza sin RENDER_PASS_CONTINUE
(`Inheritance{inside_rendering=false}`) y el primario lo ejecuta FUERA de un pase (EndRendering antes de Pools::Execute).
Descartada la herencia (`VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT` + VkCommandBufferInheritanceRenderingInfo):
obliga a que el primario conozca el pase de cada secundario antes de ejecutarlo, un secundario por pase, y en ese pase el
primario no puede grabar nada en linea (sin VK_EXT_nested_command_buffer / maintenance7); los secundarios con pase propio
son Vulkan 1.3 basico, igual en NVIDIA, AMD e Intel. Coste: un fin/inicio de pase (LOAD/STORE) en cada frontera de
segmento.

Reglas que encontro la prueba (sin ellas hay diferencias; todas cortan ANTES del primer comando de la draw):
1. `BarreraEnSegmento`: la misma imagen como adjunto y como textura en el segmento (en cualquier orden o en la misma
   draw), o adjunto en dos pases distintos del segmento. El sondeo solo mira layouts; en GENERAL o con feedback el layout
   no cambia pero la serie pone una barrera (y corta el pase).
2. `PaseConLimpieza`: una draw que SIGUE un pase abierto que limpia (loadOp CLEAR). En serie, si esa draw necesita una
   transicion, EndRendering + barrera + BeginRendering con la MISMA RenderState vuelve a limpiar; sin barrera no.
3. Union (`ReabreConLimpieza`): si el primario tiene abierto el mismo pase que el primero del secundario y limpia, la
   serie no lo reabriria: descarte (las draws en serie). `DejaPaseConLimpieza`: tras el secundario, si su ultimo pase
   limpia, el primario lo reanuda (ResumeRendering: LOAD) para que la siguiente draw serial no limpie otra vez.
4. Efectos en orden para la union: `InicioPase` (FrameGen::OnBeginRendering de cada pase del secundario) y `UsoPipeline`.
   `GrabacionKyty::Ejecuta` hace la union de un segmento (descartes, EndRendering, efectos, Execute, valla,
   InvalidateGraphicsState, reanudacion). Las transiciones previas las hace quien llama, antes.

Con KYTY_MT=0 no se ejecuta nada nuevo: nadie llama a grabacionKyty.cpp (se compila por el glob); renderDraw.cpp solo
gana un parametro de plantilla con valor por defecto (`if constexpr (true)`, mismo codigo) y dos funciones que nadie
llama; Build de DescriptorSetBuilderMt = BuildWrites + lo de antes (mismo resultado, solo lo usa la escena nativa).

Simulacion `tests/GrabacionMtSim.cpp`: doble de Vulkan que anota cada llamada con sus argumentos; referencia = copia
literal de la ruta serial (EmitGraphicsDynamicParams, CommitVertexBuffers, CommitIndexBuffer, CommitBindings,
CommitGraphicsState, EmitDrawPrimitives, CommandBuffer::Begin/End/ResumeRendering, Image::Transit) sobre el mismo doble.
Por segmento: R = serie desde el estado tras los efectos, con el pase cerrado al empezar y al acabar; se exige R sin
barreras y S == R (sets por contenido, anillos por bytes). De punta a punta: modelo de GPU (contenido de cada imagen con
limpiezas, cargas y lo muestreado) igual que la serie entera, mismos layouts finales y ganchos de pase; al completar
cada entrega, el anillo y los sets en vuelo no cambiaron. Traductores en N hilos a la vez que la union en orden.
- 3 semillas x 3 M draws, N=1 y N=1-8 (18 M draws): 0 diferencias en todo; ~51-54 % de draws en secundarios (el resto
  corta: layouts, anillo/pools pequenos a proposito, peligros, limpiezas). 250 ejecuciones x 3 semillas x 2 x 20 000:
  0 fallos. TSan (3 x 60 000, N=1 y 1-8): 0 avisos.
- Controles, todos detectados (30 repeticiones cada uno): barrera en el secundario, set de otra draw, memoria del anillo
  compartida entre hilos (estos dos tambien con TSan), sin la regla 1, sin la regla 3, sin la regla 2.
  `g++ -std=c++20 -O2 -pthread -DFMT_HEADER_ONLY -I src -I <gen> -I <3rd>/fmt/include -I <3rd>/Vulkan-Headers/include
   tests/GrabacionMtSim.cpp -o /tmp/grabsim && /tmp/grabsim 3000000 3`
- Sintaxis (clang): mismos errores antes y despues (renderDraw 1/1, descriptors 161/161, extractorKyty 0, mhSecondaries
  0); grabacionKyty.cpp 0 (clang y gcc).

Pendiente (no hecho aqui): los PreparedBindings en T (PrepareBindingsInto con ResolveTextureMt / ResolveSamplerMt /
ResolveStorageBufferMt y el SRT/shader data al anillo con `Hilo::Sube`), el traductor que llame a todo esto por trozo, y
la M que compare la RenderState real (HTile: limpiezas de metadatos) con la prevista. (La escritura sin atomico de
`Pipeline::pipeline` quedo resuelta en §21, B1.)

## 21. Revision independiente del paso 5-2 (15/12): B1, I1, I2, I3, M1, M2, M3

**B1 (bloqueante): ciclo de vida del handle del pipeline** (`pipeline/pipelineMt.h`, generico).
- `Pipeline::mt_generacion`: seqlock (par estable, impar escribiendo); cada cambio del handle la sube en 2.
  `EscribePipelineMt` (atomic_ref, release) en las tres escrituras: rehacer (BindPipelineHandle), desalojo
  (EvictIdlePipelines, `nullptr` antes de retirarlo) y promocion (PromoteOptimized). T: `LeePipelineMt` (par coherente
  o corte) en ConstruyeDrawT; `DrawT::pipeline_gen` -> `Efecto::generacion`.
- Toda destruccion de un VkPipeline que T pudo ver (desalojo y RamDiet) va por `PipelineMt::Retirados` con la EBR de
  `TexMt::Seccion`: marca `TexMt::Retirar` al retirarlo, destroyPipeline solo cuando `Liberable`
  (`RecogePipelinesMt` al empezar cada EvictIdlePipelines; lo que quede, en el destructor de la cache).
- Union (`Ejecuta`): primero `Union::promueve` (= `PipelineCache::PromueveMt`: m_mutex + PromoteOptimized, lo que haria
  la busqueda con cerrojo de la serie; cubre la carrera de FindGraphicsFast entre su comprobacion y el uso), luego compara
  GENERACIONES (no handles: ABA). La promocion no invalida nada ya ejecutado: si cambio antes de la union, la generacion
  difiere y se descarta; el reemplazado vive en m_replaced hasta RamDiet, que tambien pasa por la EBR.

**I1: sincronizacion entre segmentos.** `TexMt::PlanLayouts::Efecto` lleva rol y acceso (VkAccessFlags2) del uso en el
segmento (`Grabacion::Rol`: Adjunto, AdjuntoProf, Muestreo, Almacenamiento; `UsoImagen::acceso`). El grabador fija el
primero (`FijaAcceso`) y corta (`BarreraEnSegmento`) si otro uso pide otro rol u otro acceso (`ChocaAcceso`). La union
llama a `Union::transita` (el `Image::Transit` de la serie con layout + acceso) para CADA uso antes del Execute, aunque
el layout coincida: Transit pone la barrera por el cambio de acceso, como en serie (vkCmdExecuteCommands no sincroniza).

**I2: prueba de enlace** `tests/GrabacionKytyEnlace.cpp`: enlaza grabacionKyty.cpp (ConstruyeDrawT, Hilo, Sube,
Escrituras, Graba, Cierra, Ejecuta), mhSecondaries.cpp, context.cpp (CommandBuffer real: los pases de la union Y de la
referencia serial) e imageView.cpp, con un doble de Vulkan detras del cargador dinamico de vulkan.hpp. Un hilo de
rotacion desaloja, rehace, promueve, retira (RamDiet) y hace crecer la tabla BDA a la vez que los traductores (con el
cerrojo de la union: un solo escritor, como el hilo de render). Los sitios mantenidos a mano estan listados en la
cabecera del test ([M1]-[M8]: BindPipelineHandle, PromoteOptimized, desalojo/RamDiet, BuildWrites/AppendNativeWrites,
ResolveGraphicsDynamicParams, la grabacion serial de ExecutePreparedDraw, Image::Transit, FindGraphicsFast).
Comprueba S == R por segmento (objeto de pipeline, sets por contenido, anillos por bytes), R sin barreras, ningun
pipeline destruido grabado ni ejecutado, firmas de punta a punta iguales a la serie entera.
  `tests/GrabacionKytyEnlace.cpp` (compilacion: ver la cabecera; objetos con las mismas -I que el emulador y
  -DFMT_HEADER_ONLY; enlazar con src/common/threads.cpp).

**I3:** `mt/especialDestinos.h` (`Extractor::EspecialDestinos`, plantilla): la usan extractorKyty.cpp y
ExtractorKytySim.cpp.

**M1:** renderDraw.cpp, aviso del ancho de linea: `std::atomic<bool>::exchange`.

**M2:** `DescriptorSetBuilderMt::Output::globales` = {BdaTableGeneration leida ANTES, GetBdaPageTableBuffer,
GetFaultBuffer, GetLodStatsBuffer}; `DrawT::globales` -> `Segmento::globales` (otra en el mismo segmento: corte
`GlobalesCambio`); la union compara con `GlobalesActuales(BufferCache&)` y descarta si difieren.

**M3:** TexMtSim: la union apunta el layout EFECTIVO de cada draw en el secundario (el de la transicion previa); el
control "sin plan de layouts" se detecta por diferencias de salida.

**Con KYTY_MT=0 no cambia nada** (por hallazgo): B1: las escrituras son stores (release = mov en x64) mas dos stores de
`mt_generacion`, que nadie lee; `Retirados(false)` destruye en el acto con las mismas llamadas y en el mismo orden
(ForgetPipeline + destroyPipeline; comprobado en la prueba de enlace), `RecogePipelinesMt` vuelve al instante, nadie llama
a `PromueveMt`; +8 bytes por Pipeline. I1/I2: solo codigo MT (nadie llama a Ejecuta ni construye un Hilo) y pruebas.
I3: la misma logica movida (extractorKyty.cpp no lo llama nadie con KYTY_MT=0). M1: el aviso sale una vez, como antes.
M2: BuildWrites solo LEE cuatro valores mas (Build y la escena nativa dan las mismas escrituras). M3: prueba.

Resultados (15/12, Linux, clang 18 / gcc 13):
- `GrabacionKytyEnlace` (codigo real enlazado + rotacion concurrente): 3 semillas x 1 M draws, N=1 y N=1-8 (6 M draws):
  S!=R 0, barreras en R 0, pipeline destruido grabado 0 / ejecutado 0, firmas de punta a punta distintas 0, retirados
  sin destruir al final 0 (~25 % de draws en secundario con N=1 y ~8 % con N=1-8: la rotacion desaloja, rehace y
  promueve sin parar). 150 repeticiones (2 x 20 000): 0 fallos. Controles (600 000 draws cada uno), todos detectados y
  20 de 20 repeticiones: sin EBR (130 pipelines destruidos grabados), ABA comparando el handle (3667 S!=R, 4337
  ejecutados destruidos), sin promover (603 S!=R), sin globales (1116 S!=R), transitar solo si cambia el layout (13 908
  S!=R, 16 937 barreras en R). KYTY_MT=0: Retirados destruye en el acto, en orden, sin marcas.
- TSan (3 x 60 000, N=1 y 1-8, y los 5 controles): 0 avisos. Control TSan (escritura del handle sin atomic_ref, el B1
  original): 6 avisos (detectado).
- `GrabacionMtSim`: 3 x 1 M draws, N=1 y N=1-8: 0 diferencias en todo, sincronizacion (riesgos) igual a la serie en
  todos los casos; 150 repeticiones (2 x 20 000): 0 fallos; 7 controles detectados (el nuevo I1: sincronizacion distinta
  46, 12 003 barreras en R). TSan (3 x 60 000): 0 avisos fuera de los controles (los 4 avisos salen en los controles de
  set de otra draw y de anillo compartido, como antes).
- `TexMtSim` 3 x 5000, N=1 y N=1-8: 0 diferencias; control "sin plan de layouts": 2428 diferencias de salida (M3). TSan
  limpio. `ExtractorKytySim` 3 x 1 M, `MtSondeoSim` 3 x 5000, `MtOrquestadorSim`, `ProgramasMtSim` 3 x 3000: OK, sus
  controles detectados.
- Sintaxis (clang, mismas -I que el emulador, cabeceras generadas de relleno): los 17 TU que incluyen lo cambiado, los
  mismos errores de entorno antes y despues (mismo texto); con -fms-compatibility tambien iguales; gcc: grabacionKyty.cpp
  y extractorKyty.cpp 0 errores. (MSVC real no disponible aqui.)

## 22. Paso 5c (15/12): backend del orquestador sobre las piezas reales (`mt/backendMt.h`); el emulador AUN no le da envios

Hecho:
- `mt/backendMt.h` (`BackendMt::Backend<P>`): el Backend del contrato de `orquestador.h` sobre `GrabacionKyty::Hilo` (uno
  por hilo traductor, creados UNA vez con el backend; cada hilo del orquestador toma el suyo la primera vez) y la union
  real `GrabacionKyty::Ejecuta`. Trozo: el traductor abre la `TexMt::Seccion` del trozo (queda en la Salida), graba cada
  draw con la cadena T de la politica en el segmento abierto; un corte cierra el segmento, apunta el elemento con su
  motivo y el trozo sigue (nunca devuelve Peticion: la M de un corte es el camino de siempre de ese elemento, en orden).
  Fase en orden (`MaterializarAciertos`, hilo de render): corte -> serie; segmento -> `CompruebaUnion` -> `Ejecuta`
  (descartado: sus draws en serie). `Unir` cierra la Seccion despues de unir y ejecutar TODOS los segmentos del trozo.
- Condiciones del revisor, en el codigo real (`grabacionKyty.cpp`, `CompruebaUnion`, llamada al entrar en `Ejecuta` y por
  el verificador; `EXIT`, activo tambien con KYTY_FINAL):
  - **I-a**: `PipelineMt::CerrojosEnEsteHilo() == 0`. Contador por hilo (`pipelineMt.h`, `CuentaCerrojo`) puesto justo
    despues de CADA toma de `m_mutex` en pipelineCache.cpp (40 sitios: PipelineCache y ProgramCache, cola de
    CompileWorkers, cache de SPIR-V en disco). `PromueveMt` tambien sale con EXIT si se llama dentro de uno.
  - **I-b**: `Union::transita` obligatorio; se llama para CADA uso del segmento en el primario antes del Execute.
    `GrabacionKyty::TransitaKyty(Image&, rango, uso, primario)` = `Image::Transit` real con layout y acceso del plan.
  - **I-c**: `Union::seccion` (la del trozo) no nula y abierta.
- `KYTY_MT_VERIFICA=1`: el juego usa SIEMPRE la salida serial. Cada segmento que la union no descartaria
  (`SeDescartaria`, sin efectos salvo la promocion) se compara con la serie de sus draws en un command buffer descartado,
  desde el estado de ahora con las transiciones de la union aplicadas en una copia: lista normalizada de llamadas Vulkan
  y secuencia de efectos/ganchos (inicio de pase, uso de pipeline). Cada diferencia: linea `[mt-verifica]` con el trozo,
  los elementos y la causa (primera llamada distinta). Luego el secundario se suelta (`Suelta`: nunca llega a la GPU).
- Log `[mt]` (enganche.h): % de draws por el orquestador (n de total), cortes por motivo, descartes, draws en serie,
  segmentos, en orden, verificados y diferencias, y ms/s del hilo de render (espera de T, union, serie) y de T en los
  traductores.

**Bloqueo (por eso el emulador no enruta todavia ninguna DCB al orquestador; con KYTY_MT=1 sigue el log del paso 3):**
la politica Kyty necesita la MATERIALIZACION SIN GRABAR de DrawIndex: todo lo que la serie hace por draw ademas de grabar
(FindImage/BindRenderTarget, AcquireRenderTargets: `binding.attachment_layout/access`, metadatos HTile, MarkGpuWritten,
NoteTarget, SombraCaida...; ObtainBuffer; PrepareBindingsInto con BindImage y samplers; ganchos y TableStore) separado de
la grabacion, para ejecutar el secundario EN LUGAR de grabar en serie. Tambien: la instantanea de estado por trozo
(pasada de estado), la `Entrada` desde el paquete PM4, los PreparedBindings T y, para `TransitaKyty`, la imagen y el rango
de cada uso (los da esa materializacion). Ejecutar el secundario sin esa M romperia la imagen (estado de imagenes y
buferes sin actualizar); ejecutarlo ademas de la serie grabaria dos veces. Es el siguiente paso.

Con KYTY_MT=0 cambia: +1/-1 de un entero `thread_local` en cada toma de los cerrojos de pipelineCache.cpp (nadie lo lee);
`Ejecuta`/`CompruebaUnion` y backendMt.h no los llama nadie; el log solo cambia de texto con KYTY_MT=1.

Prueba de enlace ampliada (`tests/GrabacionKytyEnlace.cpp`): el camino entero de un trozo con codigo real enlazado:
`Orquestador` + `BackendMt` + `Hilo`/`ConstruyeDrawT`/`Sube`/`Escrituras`/`Graba`/`Ejecuta`/`CompruebaUnion` +
mhSecondaries + CommandBuffer real, con la rotacion de pipelines concurrente y elementos "en orden" entre las draws. El
extractor/sondeo de la prueba da sus salidas directamente (el extractor real se prueba en ExtractorKytySim).
- 3 semillas x 1 M draws, N=1 y N=1-8: S!=R 0, barreras en R 0, pipeline destruido grabado/ejecutado 0, firmas de punta
  a punta distintas 0, violaciones 0, recuento de draws 0 distinto; 17,6-25,6 % de draws en secundario.
- Verificador, 3 x 250 000, N=1 y 1-8: ~6 000 segmentos comparados por serie, 0 diferencias.
- 10 controles detectados (los 5 de §21 y 5 nuevos: union en cerrojo, transita vacio, Seccion cerrada, el verificador
  con otro dato grabado y con un gancho distinto). TSan 3 x 60 000 (N=1, 1-8, verificador): 0 avisos; control TSan: 8.
  Compilacion: ver la cabecera del test (los mismos objetos; backendMt.h y orquestador.h son cabeceras).

## 23. Paso 6a (15/12): corte de ExecutePreparedDraw en MaterializaDraw + GrabaDraw (solo el corte; el emulador AUN no enruta)

Hecho (renderDraw.cpp, render.h):
- `ExecutePreparedDraw` = `MaterializaDraw` y, si no termino, `GrabaDraw`, en ese orden. Los locales que cruzan el corte
  viven en `DrawMaterializada` (mesh, scratch de bindings, pipeline, VB/IB/argumentos, RenderState, flip_slot,
  record_draw); los `return` de la primera mitad pasan a `m.Termina(resultado)`. El scratch se construye en el mismo
  punto (emplace) y se destruye al salir de ExecutePreparedDraw, como antes.
- `MaterializaDraw` = PrepareGraphicsBindingsInto (BindImage, samplers, ObtainBuffer de SRT), FrameCapture/ObservaDraw/
  Xpr, comprobacion de direct_run, pipeline asincrono (espera y salto), VB/IB/argumentos (ObtainBuffer), 
  AcquireRenderTargets (FindImage/BindRenderTarget, attachment_layout/access, HTile, NoteTarget, SombraCaida...), el
  bucle de UnregisterEpoch, CreateGraphicsPipeline, FrameGen::NoteDraw/FlipSlot y record_draw.
- `GrabaDraw` = todo lo demas: Upscale, Commit*, BeginRendering, la draw, ganchos de FrameGen, barrera de escrituras de
  shader, NativeXprVerify/TableStore/NativeXprStore.
- `AcquireRenderTargets(..., MtUsosDraw* usos = nullptr)`: si se pide, apunta cada uso (imagen, rango, layout, acceso,
  profundidad) justo antes de su `Transit`, en su orden: es lo que I-b necesita para `TransitaKyty`.

Con KYTY_MT=0 es el mismo codigo: `tests/MaterializaSplitCheck.py` reconstruye el cuerpo de antes desde los dos de ahora
deshaciendo solo las sustituciones de almacenamiento y lo compara byte a byte (True). Controles: una sentencia anadida,
un efecto movido de materializa a graba y una sustitucion no listada: los tres detectados. `usos` es nullptr en todos los
llamadores. Sintaxis (clang, 29 TU que incluyen render.h): mismos errores antes y despues.

Lo que la "materializacion" NO es todavia (por que no basta para enrutar):
- No esta libre de comandos: los `Transit` de AcquireRenderTargets y las subidas/copias de las caches (texturas, buferes,
  SRT) se graban en el primario. En el orden de la serie van ANTES de la draw, asi que en MT pueden quedarse en el
  primario antes del Execute; pero entonces `Union::transita` repite el Transit (mismo layout y acceso: sin barrera si
  Image::Transit no la pone en ese caso; NO comprobado) y una subida o un `EndRendering` del planificador en medio de un
  segmento rompe el pase del secundario. Hace falta medirlo con el verificador antes de enrutar.
- La espera del pipeline asincrono y su salto (`Termina(true)`) estan en materializa: una draw saltada no debe grabarse
  en el secundario (el traductor debe saberlo antes: corte).

Siempre en serie (graba con ganchos que graban o cambian el pase; motivo para el corte): flip_slot >= 0 (Upscale,
BeforeFlipDraw), FrameGen::Capturing (AfterDraw), RT particulas, ParticleNative, record_draw (paquetes locales), escrituras
de shader en buferes (EndRendering + barrera dentro de la draw), m_table_xpr / m_native_xpr_store / verify (guardan tras la
draw y pueden reiniciar el planificador), RnEscena con paquete abierto, mesh, indirectas (gpu_args) y direct_run (la
grabacion T no los cubre). El % no se puede estimar sin un log del juego con el contador por motivo.

Pendiente (no hecho): el enganche en GuestGpu::Process (Entrada desde PM4, instantanea por trozo, PreparedBindings en T),
la fase en orden que llama a MaterializaDraw por draw y despues Transita+Ejecuta, y KYTY_MT_VERIFICA en el emulador real.

## 24. Modo PROHIBIDO GRABAR (15/12, PG-1): API, decision de barrera pura, image.cpp y planificador

La fase en orden prevalida un segmento sin efectos: con `Mt::Prohibido::Ambito` en el hilo, todo punto que grabaria en el
primario llama a `Necesita(Punto)` ANTES de tocar estado y, si devuelve true, sale sin efectos; el segmento entero va a
serie antes de materializar nada. Con KYTY_MT=0 nadie crea un Ambito: `Necesita()` lee un thread_local y devuelve false.

- **API** `src/graphics/guest_gpu/mt/prohibidoGrabar.h` (rama `pg-api`): `Punto {Barrera, EndRendering, Subida, Copia, Flush,
  Limpieza, Otro, Count}`, `t_activo/t_necesita/t_primero`, `Activo()`, `Necesita(p)`, `Ambito` (activa y restaura el
  anterior, anidable), contadores atomicos por Punto (`Contador`, `LeeContador`, `Nombre`). Espacio
  `Kyty::Libs::Graphics::Mt::Prohibido` con alias `Libs::Graphics::Mt::Prohibido` (el del emulador).
- **Decision de barrera pura** `renderer/image/barrierDecision.h`: `EvalInPlace` (el in_place de GetBarriers, sin contar),
  `PartialReadInPlace` (via rapida parcial de solo lectura) y `NeedsBarrier` (conservadora). GetBarriers usa las dos
  primeras y cuenta P7 con lo que devuelven. `Image::ConsultaBarrera` (const): true con especulacion
  (`Spec::Current()`), `mem_alias`, o si no sale por una de las dos vias rapidas de GetBarriers (todo lo demas toma el
  cerrojo, mueve el epoch o cambia estado). `Image::ConsultaLimpieza` (const): la condicion P7 C7 de Transit.
- **Pruebas**: `tests/BarreraPuraCheck.py` (image.cpp y commandScheduler.cpp de ahora, deshechas solo las sustituciones
  listadas, == 81b9911b3 archivo entero; ConsultaBarrera repite literal las 6 expresiones de GetBarriers; escribe
  BarreraGen.inc con el texto literal de antes y de ahora). `tests/BarreraPuraSim.cpp` (3 x 3 M estados, g++ y clang):
  antes == ahora (via, respuesta final, contadores P7, llamadas a RecordedWritesNow); consulta "no barrera" <=> via
  rapida sin efectos (exacta sin especulacion; con especulacion siempre barrera); la consulta no cambia estado ni
  contadores. Controles detectados: K1 consulta que escribe estado, K2 decision sin `precise`, K3 consulta que ignora
  subrecursos.

**Puntos cubiertos (Necesita y salida sin efectos):**

| Sitio | Punto | Nota |
|---|---|---|
| `Image::Transit` | Limpieza / Barrera | con `Activo()`: `TransitProhibida` (consultas puras) antes de Envio1, LiveTrace, P7, SpeculativeEntry, GetBarriers, LaneSync |
| `Image::ClearUndefined` | Limpieza | devuelve false sin tocar nada |
| `Image::RestoreState` | Barrera | |
| `Image::Upload` | Subida | |
| `Image::Download`, `CopyImage`, `Resolve`, `CopyImageWithBuffer`, `CopyMip` | Copia | |
| `Image::NegrasMagentaFill` | Limpieza | |
| `CommandScheduler::EndRendering` | EndRendering | solo si hay rendering abierto (si no, no graba) |
| `CommandScheduler::Flush()`, `Flush(SubmitInfo&)`, `FlushAndWait`, `Finish`, `DeferrableFlush`, `FlushedDeferred` | Flush | FlushedDeferred: tras `!m_flush_deferred` y antes de tocar `m_deferred_checks` |
| `CommandScheduler::FlushDeferred` | Flush | via `Flush()` |
| `CommandScheduler::BeginNext` (reinicio) | Otro | |

**Revisados, no graban en el primario:**
- Transit con consulta "no barrera": sigue normal; GetBarriers sale por via rapida (sin barrera, cerrojo, epoch ni cambio
  de estado de la imagen). Efectos que quedan, ninguno en el primario: contadores P7 de la via rapida y `UndefinedReads`,
  `PushSharedState` (M7, copia el mismo estado al grupo), `LaneSync::Note`, LiveTrace, Envio1.
- `GetBarriers` llamado directo: solo desde Transit, ClearUndefined, Upload, Download (todos guardados antes).
- `SetDrawReadAfterWrite`, `CurrentState`, `SpeculativeEntry` (no se llama con el modo activo y barrera necesaria).
- `CommandScheduler::Submit`/`SubmitBuffers`: solo via Flush*/Finish (guardados) y del presentador (otro hilo).

**Pendiente para otros (no es de PG-1):** `CommandBuffer::EndRendering` directo (renderCompute.cpp:1082/1883, frame-gen,
pathtrace, swapchain: fuera del camino de draws o de computo) no pasa por el planificador; `Sparse*` de Image (Otro, no
guardados). Las guardias de Upload/Copy son de respaldo: el llamante (textureCache, PG-2) debe llamar a `Necesita` antes de
marcar la imagen como subida/limpia, o la pasada en serie no la subiria.

## 25. PROHIBIDO GRABAR, integracion (15/12, PG-4): fase en orden, pg1+pg2+pg3 fusionadas, sitios extra

Fase en orden (`mt/backendMt.h`, `MaterializarAciertos`), por segmento:
1. **Prevalidacion**: cada draw con `P::Prevalida` (MaterializaDraw en modo prohibido) dentro de un `Mt::Prohibido::Ambito`,
   contra el estado actual y sin efectos. El segmento ENTERO va a serie, sin materializar nada, si: algun punto pide grabar
   (`Ambito::necesita()`; contador por `Punto`), alguna draw termina (`m.termina`), o el mismo recurso (imagen o bufer, id
   unico) aparece en dos draws con algun uso que la consulta no asegura (`UsoRecurso::asegurado = false`: lo que
   materializar una cambia lo que la otra consulto).
2. `SeDescartaria` ANTES de materializar (descartado: serie entera).
3. `CompruebaUnion` (I-b nuevo: `Union::prevalidado`; para ejecutar, ademas `Union::materializado`) -> `P::Materializa` de
   cada draw en orden (transiciones de AcquireRenderTargets) -> `Ejecuta`. **Ejecuta ya no transita** (`Union::transita` y
   `TransitaKyty` quitados). Si la materializacion real termina una draw tras prevalidar (incoherente: `Viola`,
   `FalloUnion::PrevalidaIncoherente`; el emulador sale) las ya materializadas se graban con `P::GrabaMaterializada` y el
   resto va por Serie: nunca se materializa dos veces.
Log `[mt] prohibido grabar: ...` (segmentos a serie por punto, por repetido, por termina; incoherentes).

Sitios que grababan y no cubrian PG-1/2/3 (cubiertos aqui):
- `Image::Transit` con el modo activo sale SIEMPRE sin efectos (tambien sin barrera: P7, LaneSync::Note, LiveTrace,
  Envio1, PushSharedState/M7 de GetBarriers los hace la materializacion real). BarreraPuraCheck.py ajustado: OK.
- `CommandBuffer::EndRendering` (context.cpp): con pase abierto, `Necesita(EndRendering)`. Cubre renderCompute.cpp:1082
  (`DsShadowCopyLayer`: nadie la llama) y 1883 (dispatch de compute, no esta en MaterializaDraw), y cualquier otro llamante.
- `Image::SparseUpdate` / `SparseRellenar`: `Necesita(Otro)` (ligados de memoria; los llama textureCache).
- Copy neutro: `renderDraw.cpp` (IB con host_data) y `NativeUpload` (descriptors.cpp) salen si el modo esta activo (no usan
  el 0). `BeginGuestReadback` nulo por el modo: sus dos llamantes de bufferCache.cpp salen (no leen por GPU ni dicen
  "rechazado" por otra causa). ProhibidoGrabarBuffersCheck.py ajustado: OK.
- Las transiciones de TEXTURAS de CommitBindings estan en GrabaDraw, no en MaterializaDraw: la prevalidacion del backend
  Kyty tiene que consultarlas tambien (la prueba de enlace lo hace: `TransitsTexturas`). Pendiente en el backend Kyty real.

KYTY_MT=0: nadie crea un Ambito; las guardias nuevas leen un thread_local falso. Coste en la prueba: ~25 % -> ~3 % de draws
en secundario (los segmentos que antes transitaba la union ahora van a serie).

Prueba de enlace ampliada (`tests/GrabacionKytyEnlace.cpp`): la serie se parte en MaterializaD (eventos forzados a mitad de
segmento: subida, Flush, EndRendering del planificador con el `CommandBuffer::EndRendering` REAL, Transit forzado; buferes
invalidados que la siguiente draw sube; draws que terminan; transiciones de adjuntos) y GrabaD; la politica implementa
Prevalida (consulta pura con Necesita), Materializa y GrabaMaterializada. Comprueba, ademas de lo de §21-§22: ORDEN de punta
a punta (barreras, subidas, Flush, EndRendering forzados y draws, EXEC por dentro) igual a la serie entera; 0 cambios de
estado durante cada prevalidacion (imagenes, buferes sucios, primario, anillo, pase abierto); cada draw materializada
exactamente una vez; 0 comandos al materializar una draw prevalidada.
Resultados (15/12, clang 18): 3 semillas x 1 M draws, N=1 y N=1-8 (6 M) y verificador 3 x 250 000 x 2: fuera de orden 0,
cambios al prevalidar 0, materializadas 0/2+ veces 0, comandos al materializar 0, S!=R 0, barreras en R 0, firmas 0,
violaciones 0, diferencias del verificador 0 (~6 000 segmentos comparados por caso); 1,2-2,5 % de draws en secundario.
150 repeticiones: 0 fallos. 14 controles, 20 de 20 repeticiones cada uno detectados, entre ellos los nuevos: punto sin
comprobacion (Flush), consulta que cambia estado, particion mal hecha (media materializada y luego serie), sin la regla de
repetidos, consulta de barrera solo por layout (I1), union sin prevalidar (I-b). TSan: 3 x 60 000 0 avisos; controles 0
avisos y 14/14 detectados; control TSan (modo a) 10 avisos (detectado).
Resto de tests/ que compilan aqui (16: GrabacionMtSim 3x1M, TexMtSim, MtSondeoSim, MtOrquestadorSim, ExtractorKytySim
3x1M, ProgramasMtSim, ProhibidoGrabarBuffersSim, ProhibidoGrabarTexSim, DescMtEbrSim, EspejoMtSim, BufferCacheMhTests,
AudioLatency, BitArray, DemonsSoulsCopy/Idle, SaveDataCapacity): todos OK. Scripts: BarreraPuraCheck (ajustado a la guardia
nueva de Transit y Sparse*) OK + BarreraPuraSim 3 M OK; ProhibidoGrabarBuffersCheck (ajustado a los dos llamantes de
BeginGuestReadback) OK; ProhibidoGrabarTexCheck OK (29 funciones, 34 guardias, 0 sin cubrir); MaterializaSplitCheck True.
Los otros 32 tests/*.cpp necesitan el emulador entero (no compilan solos aqui; no cambian con esto).
Sintaxis (clang, 18 TU tocados o que incluyen lo tocado): mismos errores de entorno que 81b9911b3 (texto igual salvo numero
de linea).

## 26. Revision de PG-4 (15/12, pg5): B1, B2, I1, I2, M1

- **B1**: la prevalidacion NO pasa por MaterializaDraw (ObservaDraw/ganchos de FrameGen, CaptureFrameDraw/CaptureXprTargets,
  espera del pipeline asincrono, RnEscenaIniciar pasarian dos veces o antes de tiempo). Consulta propia:
  `mt/prevalidaKyty.h` (`PrevalidaKyty::Prevalida`): `termina_previsto` (sin esperar), ObtainBuffer con el modo activo (la
  consulta pura de PG-3: LookupBufferMh/sellos), `Image::TransitProhibida` de cada adjunto con el layout y el acceso del
  plan, y los Transit de texturas con el modo activo (`TransitaTexturasCommit(..., apunta = false)`; sin LRU: TryGetImage).
  Conservador: textura que es adjunto de la draw o con `binding.is_target` -> Necesita(Otro) (depende de lo que deje
  AcquireRenderTargets de esa draw). Exige estar dentro de un Ambito (EXIT si no). El backend Kyty aun no existe: nadie lo
  llama todavia.
- **B2**: `RenderExecutor::TransitaTexturasCommit` (descriptors.cpp) = los Transit de texturas de CommitBindings, COPIA
  LITERAL con una sustitucion (GetImage -> ImagenCommitMt: TryGetImage con el modo activo); `tests/TexturasCommitCheck.py`
  la compara con CommitBindings (OK; 2 controles detectados). P::Materializa = MaterializaDraw + esto (apunta = true, modo
  apagado): los efectos sin comando de cada Transit (P7, LaneSync::Note, M7, transit_writes) pasan UNA vez, como en serie.
- **I1**: ObtainBuffer da nulo con el modo activo si pide grabar: renderDraw.cpp (rango de vertices: `continue`, IB:
  `return prepared`, argumentos indirectos: `EXIT_IF(!Activo() && ...)`) y descriptors.cpp (bufer de almacenamiento:
  `return {}`). Map/Copy/WaitPendingOperations: sus llamantes de bufferCache.cpp tienen la guardia de PG-3 como primera
  sentencia (no llegan con el modo activo); Copy en renderDraw/NativeUpload ya salian (§25). MaterializaSplitCheck ajustado
  (una sustitucion listada): True.
- **I2**: CompruebaUnion(u, true) va antes de SeDescartaria y de materializar (backendMt.h) y Ejecuta la repite al entrar.
- **M1**: el control "sin regla de repetidos" genera mas invalidaciones (1 de cada 2 draws): detectado siempre, tambien con
  TSan.
- Prueba de enlace: modelo de los efectos de MaterializaDraw (ObservaDraw/capturas/RnEscena por draw y espera del
  asincrono) y de los efectos sin comando de Transit (llamadas, huella de lo pedido, P7) por imagen. Se exige: ObservaDraw
  exactamente 1 vez por draw, 0 efectos durante la prevalidacion, mismas esperas que la serie, y el estado de imagen FINAL
  (layout, acceso, efectos de Transit) igual al de la serie entera. Controles nuevos: prevalidar pasando por MaterializaDraw
  (B1) y materializar sin los Transit de texturas (B2): detectados.

## 27. Revision de pg5 (15/12, pg6): I-1, I-2, M-2; estado del backend Kyty real

- **Nucleo comun** `mt/prevalida.h` (`PrevalidaNucleo::Prevalida<F>`, sin tipos de Kyty; `UsoRecurso`/`Prevalidacion` se
  mueven aqui): lo usan `mt/prevalidaKyty.h` (fuente real: ObtainBuffer en modo activo, `TextureCache::PgAdjuntoMt` y
  `PgTexturaMt` (nuevas, lineas [PG]: PgSucia/PgDccLimpiaLocked/PgTexturaLocked bajo m_lock), `Image::TransitProhibida`,
  `TransitaTexturasCommit(apunta = false)`) y la prueba de enlace (fuente sobre su modelo): **M-2**, la prueba ejecuta el
  mismo codigo de reglas que el emulador.
- **I-1**: los adjuntos NUNCA asegurados, marcados `adjunto`. Regla (`BackendMt::ReglaRepetidos`, libre y publica): un
  recurso en dos draws del segmento solo si todos sus usos estan asegurados o todos son adjuntos (el pase seguido);
  adjunto en j y textura en k, o cualquier escritura -> serie, sin depender del Peligro de T. (Marcar los adjuntos solo
  como "no asegurado" dejaba cada segmento en 1 draw: 0,5 % en secundario.)
- **I-2**: textura Storage o shader_write: no asegurada. El modelo de la prueba tiene texturas escritas (General, lectura
  tras escritura: KYTY_DRAW_READ_AFTER_WRITE) e `image.binding.is_target` por imagen.
- Prueba: comprobacion directa de la regla sobre el nucleo (adjunto-j/textura-k y escrita-j/leida-k a serie;
  adjunto-adjunto y lecturas se materializan; controles I-1 y I-2: detectados) y una pasada con el Peligro de T apagado que
  tiene que dar 0 fallos. En el modelo, esos dos casos los caza tambien la consulta de barrera (acceso de adjunto distinto
  del de muestreo, lectura tras escritura): por eso los controles I-1/I-2 se comprueban sobre la regla, no por diferencias
  de salida. El log imprime todos los puntos (barrera, EndRendering, subida, copia, Flush, limpieza, otro).
- **Backend Kyty real y enganche en GuestGpu::Process (punto 4): NO hecho.** Falta, en el codigo: (a) la "pasada de estado"
  (foto de los registros HW::Context/UserConfig por draw a lo largo de la DCB: hoy el procesador PM4 los muta al
  interpretar), (b) la Entrada/Elemento desde los paquetes PM4 y el camino `Serie(e)` de un elemento suelto, (c) los
  PreparedBindings T (PrepareBindingsInto con ResolveTextureMt/ResolveSamplerMt/ResolveStorageBufferMt y el SRT al anillo:
  pendiente desde §20), (d) la politica `backendKyty` (Traduce = sondeo -> extractor -> ConstruyeDrawT -> Sube ->
  Escrituras -> Graba; Prevalida con las Adjunto/Lectura reales; Materializa = MaterializaDraw + TransitaTexturasCommit;
  GrabaMaterializada = GrabaDraw sin los Transit de texturas), (e) SerieDescartada/NormalizaSecundario reales para
  KYTY_MT_VERIFICA. Sin (a)-(c) el traductor no tiene con que traducir.

## 28. Paso 6b-1 (15/12): foto de estado por draw desde la DCB (KYTY_MT=1), verificada en la serie (KYTY_MT_VERIFICA=1)

- **Como** (no se reescribe ProcessPm4): al empezar cada DCB de la cola 0 sin CCB, en el hilo de render, una PASADA DE
  ESTADO (`CommandProcessor::SetStateOnly`, la misma de KYTY_SPECULATE=4 y prep-mt: los MISMOS manejadores y `StatePassRuns`;
  escrituras a memoria a un `Spec::State` propio; sin predecir dispatches; con `g_gpu_state`/`g_gpu_thread` apagados como
  en el trabajador de prep-mt: ni preambulo ni comandos del juego) recorre la DCB entera con IB, desde el estado real
  (`CopyStateFrom`). En el punto de corte de trozos de ProcessPm4 (antes de cada draw/dispatch) apunta la foto:
  `Mt::Foto::Estado` = lo que compara `SameState` (contexto, contexto guardado, uconfig, shader, indices, instancias,
  contadores, predicacion, push, marcador de user data, draw_run_skip).
- **KYTY_MT_VERIFICA=1**: en la serie, en ese mismo punto, el estado real se compara con la foto de ese paquete
  (`mt/fotoBusca.h`: la siguiente con su direccion en una ventana de 256; IB repetidos y tramos que la serie hace por otro
  camino, p. ej. listas nativas, quedan sin usar). Log `[mt-foto]` cada 5 s: DCB con foto (y sin foto por CCB), fotos por
  frame, pasadas incompletas, bytes por foto (incluye contextos de shader) y maximo por DCB, ms/frame de la pasada y de la
  comparacion, comparadas/iguales/DIFERENCIAS/sin foto, y la primera diferencia: foto n de N, direccion y opcode del paquete,
  opcode anterior en la pasada, parte (contexto/guardado/uconfig/shader/estado de draw), nombres de campo (DiffNames),
  palabra +offset y valor foto/real.
- Con KYTY_MT=1 el juego sigue por la serie (la foto solo se calcula y, con VERIFICA, se compara). KYTY_MT=0: nadie crea
  la pasada; en ProcessPm4 solo corre `m_foto_mt != nullptr` (nulo). `tests/FotoMt0Check.py`: graphicsRun.cpp,
  commandProcessor.h y enganche.h sin las lineas [MT-FOTO] == 1932a3a11 byte a byte (control detectado).
- **Diferencia prevista** (`tests/FotoPasadaCheck.py`, analisis estatico de los manejadores que la pasada NO ejecuta):
  DRAW_INDIRECT, DRAW_INDEX_INDIRECT y sus MULTI escriben `m_num_instances` desde los argumentos en memoria de la GPU; la
  pasada no los corre. Si en el juego sale ahi, la foto tendra que aplicar ese efecto (y leer los argumentos tras su
  escritura): lo dira el verificador. Riesgo general: memoria que la GPU escribe durante la DCB y que lee un SET_*_INDIRECT
  o un COND_EXEC posterior (la pasada lee antes).
- `tests/FotoEstadoSim.cpp`: el METODO con un interprete modelo (SET, SET indirecto, base de indices, instancias, WRITE_DATA,
  IB repetidos, push/pop/clear, COND_EXEC, draws directos/indirectos, tramos que la serie salta) y el emparejado REAL
  (fotoBusca.h): 3 x 3 M paquetes, 0 diferencias, 0 sin foto; controles detectados: paquete omitido, IB no seguido, orden
  cambiado, memoria escrita por la GPU. No ejecuta los manejadores reales (no se pueden enlazar aqui): la prueba del
  emulador real es el verificador en el juego. Un solo hilo: sin TSan.
- (revision de ddb814323) La pasada va DESPUES de `Reset` (reset_processor) y de `ResetDeCe`/`SetFlip` de la primera
  parte de la DCB, como prep-mt (antes copiaba el estado sin resetear: diferencias falsas en de_count/ce_count y en la
  primera DCB tras un reseteo); al principio de la parte se suelta la foto anterior (`FotoMtSuelta`: una DCB que no llega
  a la pasada no compara con la de antes). Tope de 65 536 fotos por DCB (por encima: sin foto, contado) y el vector se
  recorta a 4096 tras una DCB grande. `Busca` resincroniza fuera de la ventana de 256 si la serie se salta mas (contado:
  "resincronizados"). Simulacion: controles nuevos "pasada antes del reseteo" y "ventana sin resincronizar", detectados;
  tramos de 300-600 draws saltados resincronizan con 0 diferencias; tope pequeno: 0 diferencias, draws sobre el tope sin
  foto.
- (log 20261215-202444-694, Boletaria, VERIFICA) ~24 % de draws/dispatches distintos, todas las primeras diferencias en
  `m_cs.cs_user_sgpr` (palabras +0x3b8 / +0x3d0 de HW::Shader = value[2] / value[8]; offsetof medido) en DISPATCH_DIRECT
  (0x15) y DRAW_INDEX_AUTO (0x2d), foto con valor y real 0 o distinto.
  - Encontrado en el codigo (seguro): los NOP R_ZERO de marcador de user data (CpOpMarker 0x6875xxxx, ids 0x4 Vsharp y 0xd
    Region) cambian `m_user_data_marker` (el TIPO de las user SGPR que se escriben despues) y StatePassRuns no los corre:
    la foto tenia tipo Unknown. Arreglado SOLO en la pasada de la foto (`FotoMtMarcador`, antes de StatePassRuns; la de
    KYTY_SPECULATE=4/prep-mt no cambia). FotoPasadaCheck comprueba que los ids son los mismos que CpOpMarker.
  - NO explicado aun: el VALOR distinto en value[2]/value[8]. Revisado sin encontrar escritor distinto: SET_SH_REG por la
    via normal, sh-rapido (ShRapidoApply), el carril de registros, compute-puro (aplica los SET_SH_REG con el manejador
    normal), Port2 (flujos sellados), G1/regfile (bloques indirectos), Reset/R_DISPATCH_RESET. Para cerrarlo, el log
    nuevo da: desglose de TODAS las diferencias por parte/campo/opcode y, en user data de CS, el hueco y si el shader lo
    usa (`cs_regs.user_sgpr`); y en la primera, los ultimos 16 paquetes que recorrieron la pasada y la serie antes de ese
    draw (desplazamiento en palabras:opcode): un paquete que la serie no recorre por el bucle (otro camino) no sale en su
    rastro. Si los huecos distintos resultan "no usado", la comparacion (y la foto) solo debe mirar las SGPR que el
    shader lee.
- Coste medido (mismo log): ~4800 fotos/frame x 6720 B (HW::Shader 1208 B, dos HW::Context), max 10,9 MB/DCB, pasada
  1,46 ms/frame + comparar 0,85 ms/frame (solo con VERIFICA). Propuesta (no hecha): (1) la pasada en un hilo aparte como
  prep-mt (fuera del hilo de render: 0 ms ahi, la foto lista antes de que la serie llegue); (2) foto incremental: una
  base por DCB y, por draw, solo los registros escritos desde la foto anterior (los manejadores escriben por las tablas
  g_hw_*_func: registrar offset+valor en la pasada; ~decenas de palabras por draw en vez de 6720 B); (3) o solo lo que lee
  el traductor (extractorKyty: registros del draw, user SGPR usadas por etapa, programa), comparado igual.
- (log 20261215-203731-145, rapidos encendidos) Diferencias dominantes en `m_cs.cs_regs` (+0x380 = data_addr del shader de
  CS) y user data de CS hueco 0 USADO, en draws/dispatches tras un SET_SH_REG_INDIRECT (0x63) o SET_CONTEXT_REG_INDIRECT
  (0x9f) precedido de un WRITE_DATA (0x37) en la misma DCB (rastros de pasada y serie). **Causa (codigo)**: la pasada de
  estado guarda las escrituras de la DCB en su `Spec::State` (WriteData/DmaData: `record->Journal`), pero los manejadores
  de los bloques indirectos (CpOpIndirect*Regs) leen la tabla DIRECTAMENTE de la memoria del juego: la pasada leia la tabla
  sin la escritura que la serie ya habia hecho. Arreglo (solo la pasada de la foto, `FotoMtIndirecto`): si la tabla cruza
  lo escrito en el registro, se lee palabra a palabra por `State::ReadWord` y el manejador corre sobre esa copia; si una
  palabra es de valor desconocido (NoteWritten) o la tabla la escribio la GPU y no esta descargada (IsRegionGpuModified /
  HasGpuDirtyBytes: la serie la descarga antes), la pasada PARA (lo de despues, sin foto; contado). Riesgo que queda: una
  tabla que escribe un dispatch de la MISMA DCB (la pasada no lo sabe) y memoria que la CPU reescribe durante la DCB.
- Huecos no usados: la foto y la comparacion miran solo las user SGPR que la etapa lee (CS `cs_regs.user_sgpr`; PS/HS/GS
  `rsrc2.user_sgpr`), con su tipo, y `count` igual (lo lee hud-anchor). El desglose dice "user data CS hueco k de n usados".
- **Opcion 1 hecha: la pasada en su propio hilo (Kyty.Foto)**. El render copia el estado y le da la DCB (`pedido`); el
  hilo publica las fotos en orden (`publicadas`, release; vector de punteros fijo de TopeFotos: no se mueve) y marca
  `lista`. Sin VERIFICA el hilo de render solo lanza (y espera si la DCB anterior aun esta en la pasada). Con VERIFICA la
  serie busca entre las publicadas y espera a la que falte. Log: "pasada X ms/frame EN SU HILO, hilo de render Y" y
  "esperando fotos". Los contadores del hilo se suman en el render tras `lista` (acquire). El hilo lee la memoria del
  juego y las caches (IsRegionGpuModified/HasGpuDirtyBytes) a la vez que la serie, como los hilos de prep-mt y tej.
- FotoEstadoSim: control "la pasada lee el bloque indirecto sin su registro" (el rastro del log: WRITE_DATA y luego SET
  indirecto) detectado; tablas de la GPU sin descargar: la pasada para y 0 diferencias; la pasada en su hilo con el mismo
  protocolo: mismas comparaciones que sin hilo y 0 diferencias; TSan 0 avisos, control TSan (publicar antes de escribir) 23.
- (revision de bd82e0f5f) 1: al salir de CADA parte de una DCB con foto (RAII en GuestGpu::Process, antes de que el
  llamante la de por completa: EOP) el render espera a que la pasada acabe (`FotoMtTermina`): la pasada nunca lee una DCB
  ya completa (memoria reescrita/liberada). Sin KYTY_MT_VERIFICA=1 no se lanza la pasada (nadie usa las fotos todavia).
  2: la pasada no se destruye nunca (puntero sin liberar); un `atexit` (registrado tras crear el hilo: corre antes de los
  destructores estaticos de antes) espera la DCB en curso, pide parar y espera a que el hilo salga del bucle.
  3: determinista: las tablas de los bloques indirectos de la DCB y de sus IB (hasta 4 niveles; una rama de IB no se
  sigue) se miran en el hilo de render AL EMPEZAR la DCB (`FotoMtEscanea`: sucias = escritas por la GPU sin descargar); la
  pasada decide solo con eso: tabla sucia o no escaneada -> para. 4: log con el hilo de render desglosado: lanzar y
  escanear, esperar a la pasada al empezar y al acabar la DCB, comparar y esperar fotos.
  Simulacion con TSan: 0 avisos; controles FOTO_CONTROL=liberada (reescribir la DCB sin esperar a la pasada) 13 avisos,
  FOTO_CONTROL=cierre (liberar las fotos a mitad de pasada) 6 avisos, FOTO_CONTROL_TSAN=1 (publicar antes de escribir) 23.
- (re-revision de 0e1c8f583) La serie espera a que la pasada acabe (`FotoMtTermina`) tambien al principio de cada
  escritura que la CPU puede ver o interrupcion: WriteAtEndOfPipe (EOP/RELEASE_MEM), TriggerEopEventAtEndOfPipe, WriteData,
  DmaData y los Flip (el juego puede despertar y reescribir la DCB antes del final); la pasada misma no espera (es su cp).
  Con VERIFICA la serie queda atada a la pasada desde la primera etiqueta de la DCB (la pasada va por delante: coste en
  "esperar a la pasada"). Sin KYTY_MT=1 + VERIFICA nada de esto corre. Tras `parar` (cierre) no se lanza otra pasada.
  FotoMtEscanea no lee un IB sin mapear (GpuResourceManager::IsMapped): lo de despues queda sin escanear (la pasada para).
  Simulacion: etiquetas a mitad de DCB que reutilizan lo ya ejecutado; con la pasada retrasada (FOTO_PASADA_LENTA=1) y la
  espera: TSan 0; control sin esperar en la etiqueta (FOTO_CONTROL=etiqueta): 11 avisos.
- (log 20261215-211504-173) El arreglo de los bloques indirectos no era la causa (tablas leidas por el registro 0). Sin
  adivinar mas: RASTRO EXACTO de escrituras (solo con VERIFICA). En pasada y serie, en cada paquete que decodifica el bucle
  y antes de cada draw, se comparan los campos vigilados (cs_regs.data_addr, cs_user_sgpr[0..15] y count, draw_run_skip,
  num_instances) con lo anterior y cada cambio se apunta con su tramo [paquete decodificado antes .. este] y el valor (un
  tramo de varios paquetes es un camino fuera del bucle: carril de registros, compute-puro, Port2, regfile/G1; un tramo
  "..draw" es algo que la serie hace entre decodificar el draw y comparar). En la primera diferencia de cada DCB (20 por
  partida) se vuelcan en lineas [mt-foto-escrituras] TODAS las escrituras del campo distinto desde el inicio de la DCB, de
  la pasada (hasta la foto) y de la serie (hasta el draw), en palabras desde el draw.

### 28.x Log 20261215-220559: comparacion por clase y estado efectivo del dispatch
- La serie consume SET_SH_REG(0x76)/SET_SH_REG_INDIRECT/DISPATCH fuera del bucle principal (lane, Port2, compute-puro, tramos RnEnvio); su m_cs no refleja los cs_user_sgpr con que el dispatch se ejecuta. m_cs no es la fuente de verdad.
- VERIFICA compara ahora por clase (draw = estado grafico; dispatch = estado compute), como SameGraphicsState/SameComputeState. `dif_todo` mantiene la comparacion antigua para medir.
- Estado efectivo: FotoMtEfectivo() en DispatchDirect compara el estado compute con que el dispatch se ejecuta de verdad contra la foto pendiente (efectivo_comparadas/efectivo_dif).
- Sim: la serie ejecuta con los valores de sus SET (efectivo); control `comparar todo` contra el m_cs desfasado -> DETECTADO.
- Log 20261216-004900: las 734 diferencias por clase eran todas `cs_user_sgpr.count` (foto 12, real 2/8) con las SGPR usadas iguales. `count` es una marca maxima (id+1) de HardwareContext; el dispatch lee solo `value[0..cs_regs.user_sgpr)` (shader.cpp ~1085). En compute se comparan solo las SGPR usadas, sin count. Control en la sim: `con_count` -> DETECTADO.

## 29. Paso 2 del enganche (16/12): PreparedBindings en T

- `mt/bindingsT.h::Compone<F,P>`: lo que la serie deja en un PreparedBindings (PrepareBindingsInto + FindBuffers +
  RebindBuffers) SOLO con aciertos sin hilo de render: ResolveTextureMt, ResolveSamplerMt, DecodificaBufer +
  FullyCommittedMt + FindBufferMt, ResolveStorageBufferMt, y lo puro de shader_data (user data, LodStats, desplazamientos,
  palabras de V#) y gds. No crea, no sube, no toca la serie (ni BindImage, FrameNativo2Pump, LRU). Fuera (M): subidas de
  flattened_srt / shader_data_buffer (al anillo) y RebindImages. Motivo del primer fallo: textura, sampler, V# fuente, V#.
- `RenderExecutor::PrepareBindingsT` (descriptors.cpp, adaptador FuenteBindT) y `HashBindings`.
- KYTY_MT_BINDT=1 (con KYTY_CACHE_MT >= 1): antes de cada etapa de la serie (graficos v/p y compute) se compone en T con el
  mismo runtime; al acabar la serie (con RebindBuffers y sus reintentos) se compara campo a campo. Log `[mt-bindt]` cada
  5 s (etapas, compuestas, iguales, DIFERENCIAS por campo, sin componer por motivo) y rastro de las 16 primeras.
- KYTY_MT_BINDT=2 (con KYTY_MT=1 KYTY_MT_VERIFICA=1): ademas, en el hilo Kyty.Foto, para cada draw de la pasada,
  `ExtractorKyty::BindingsDeFoto` (destinos con slice 0, PsActivo, BuscaProgramas = PrepareProgramIntoMt + FindProgramMt
  dentro de una TexMt::Seccion, y PrepareBindingsT de VS/PS) con los registros de la FOTO; la serie, al emparejar la foto
  (FotoMtPaso), la deja pendiente y PrepareGraphicsBindingsInto compara su resumen (HashBindings) con el de la serie. Log
  `[mt-bindt] desde la foto`: draws, compuestas, iguales, DIFERENCIAS, fotos sin draw, sin componer por motivo
  (bindingsT o Trad::Motivo del extractor). Compute desde la foto: no (solo en la serie, modo 1).
- KYTY_MT=0 / KYTY_MT_BINDT sin poner: identico (FotoMt0Check cubre ahora descriptors.cpp, render.h, renderCompute.cpp,
  extractorKyty.cpp/.h con las marcas [MT-BINDT]); lo que corre apagado: un bool estatico por etapa.
- Modelo `tests/BindingsTSim.cpp` (prueba el MISMO Compone): 3 x 1M etapas 0 diferencias; T en su hilo por delante (como
  la foto) 0 diferencias sin cambios por medio; controles detectados: textura sin epoca, sampler sin imagenes en la
  clave, desplazamiento mal, bufer borrado aceptado, palabras sin escribir; TSan 0 avisos y control tabla plana detectado.
- Logs 20261216-011931 y -012324 (KYTY_MT_BINDT=1): DIFERENCIAS "vista/mips" (167 987 / 221 292) = comparacion mal
  planteada: image_view/mip_views los pone AcquireImages (RebindImages -> FindTexture, crea vistas: M) despues de
  resolver; desc-mt publica lo de ResolveTexture, sin vistas. Ahora se comparan id, desc.view_info y tipo (la vista es de
  la M). "V# (VkBuffer/desp)" (31 038 / 33 861): ObtainBuffer de un V# de solo lectura sin formato prueba antes
  MallaNativa::Lookup y FrameNativo2Obtain (VkBuffer propio del bloque de malla / arena importado; preparan/importan = M),
  encendidos por defecto en Demon's Souls; T (FindStorageBufferMt) da el de la pagina. Ahora T no compone esos V#
  (motivo BuferNativo). Detalle por motivo en el log (textura: why de ResolveTextureMt; V#: escrito/atomico/sin registro).
  Rastro de diferencias con el primer elemento distinto y los dos valores. Sim: controles con_vista y sin_nativo.
- Log 20261216-015835: vistas 0. Las 20 500 V# restantes: V# con formato de 0x3000 bytes; la serie da el MISMO VkBuffer con
  desplazamiento creciente = el bufer de subida de shaders: ObtainBuffer copia ahi un rango de lectura <= 16 KiB que la
  CPU ensucio (y la GPU no). La suciedad se decide en el hilo de render (IsRegionCpuModified toca el rastreador, HotLazy):
  T no compone V# de lectura <= 16 KiB (detalle 5). Texturas d4 (epoca): ResolveTextureMt con `paginas` (la entrada de otra
  epoca vale si nada se registro/quito sobre sus paginas). d3 (sin entrada u otro T# en el hueco de 4096): sin cambiar
  aqui (la primera resolucion ya publica; falta saber cuanto es colision). V# nativos: MallaNativa::LeerListo FIJA el
  VkBuffer (lo suelta RnEnvio al reciclar su lista: en T quedaria fijado para siempre) y Lookup comprueba la firma del
  contenido y prepara; FrameNativo2Obtain importa y anota el uso (NoteLiveUse) y solo corre en el hilo de la GPU: ninguno
  es una consulta pura entre hilos. Siguen en la serie.

## 30. Paso 3a (16/12): medida de lo grabable en T (solo mide)

- KYTY_MT=1 KYTY_MT_3A=1 (sin KYTY_MT_VERIFICA): la pasada de la foto corre en Kyty.Foto aunque no haya VERIFICA (la serie
  no compara: FotoMtPaso/FotoMtAnota de la serie vuelven; las esperas de FotoMtTermina siguen). Por cada draw de la pasada:
  `mt/entradaPm4.h::Decodifica` (la Extractor::Entrada desde el paquete PM4 y el estado de la foto, como pm4Handlers.cpp +
  DrawIndex/DrawIndexOffset/DrawIndexAuto; indirectas marcadas) y `ExtractorKyty::MideDeFoto` = Extractor::Extraer (pasos
  1-5, sin sondeo) dentro de una TexMt::Seccion, con los registros de la foto y los Modos del trozo (CapturaModos en el
  hilo de render al lanzar la pasada). Log `[mt-3a]` cada 5 s: draws, GRABABLES EN T (%), coste del extractor en Kyty.Foto,
  cortes por Trad::Motivo con su %. El reparto del hilo de render por bloque sigue en `[render-mt]`.
- No cubre: run_directo (TryDrawIndexRun lo decide la serie), slice 0, el sondeo (aciertos de imagen/bufer/pipeline: 3b).
- Modelo `tests/Medida3aSim.cpp` (el MISMO Decodifica contra una referencia de pm4Handlers): 3 x 1M y 10 x 3M, 0
  diferencias; controles detectados (instancias de 0x3a, tamano de indice de 0x35, direccion al reves, base indirecta);
  contadores con dos hilos y TSan 0 avisos, control contador plano detectado.
- Log 20261216-031724 (3a): 0 % grabable. "Efecto de draw" 33,1 % = record_draw de TODAS las draws
  (LocalVulkanRecording::PacketsEnabled(): la serie manda cada draw como paquete al grabador Kyty.Record): no es un efecto
  del juego sino otra forma de grabar; T graba en su secundario y la M lo mete en ese flujo en orden. Ahora no corta
  (Modos::paquetes, contado aparte). "Indirecta" 66,9 %: la serie ya las dibuja con los argumentos en la GPU
  (TryGpuIndirectDraw: vkCmdDraw*Indirect sobre todo el bufer de indices) si se cumplen sus condiciones de registros
  (lista de triangulos, indices de 16/32 bits, base y tamano, paso) y de memoria (mapeado, bytes escritos por la GPU: lo
  decide la M). Las que cumplen lo de registros se miden como draw (Entrada sobre todo el bufer de indices). Medida 1 de
  cada 8 draws (el extractor en cada draw alargaba la pasada y el render la esperaba en FotoMtTermina).
- 3b-1 (KYTY_MT_3B=1): la medida incluye el sondeo (Extraer completo). 3b-2 (KYTY_MT_3B=2): ademas, en el hilo de la foto,
  cada draw medida que no corta se GRABA de verdad en un secundario (Hilo creado en el hilo de render la primera vez: Pools,
  StreamBuffer de 32 MiB, Lane 0): ConstruyeDrawT, PrepareBindingsT de VS/PS (con V# pendientes de d5: no se graba en este
  paso), subidas de flattened_srt / shader_data al anillo del Hilo (256 de alineacion, como NativeUpload), Escrituras,
  Hilo::Graba; dentro de la Seccion del sondeo (vistas/pipelines vivos). El segmento se descarta al acabar la DCB: nunca
  llega a la GPU. Indirectas: aun no (la emision indirecta del secundario es el siguiente paso). Log: GRABADAS DE VERDAD EN
  T y lo no grabado por motivo.

## 31. Revision 3b-2 (16/12): arreglos del hilo Kyty.Foto con KYTY_MT_3B=2
1. Pools y anillo del Hilo de grabacion con `new`, sin liberar (antes `static` local: se destruian antes del atexit que
   para el hilo -> uso tras liberar / vkDestroyCommandPool tras el device).
2. `BcMh::ReadSection` en el hilo de la foto durante toda la DCB (MideDeFoto, GrabaUltimaDeFoto, segmentos): VB/IB, V# y
   args indirectos ya no pueden destruirse por EraseRetired mientras se usan. El render no espera: EraseRetired solo
   difiere (g_deferred_erase), como con los traductores.
3. `Lane::TryBegin`: un fallo de Vulkan al abrir el segmento de la foto no aborta; el segmento queda sin abrir y sus draws
   cortan (GrabacionNoCubierta). `Lane::Begin` (resto) igual que antes.
4. `Abre` recibe el tick completado real (MasterSemaphore::KnownGpuTick), no 0.
5. `[mt-modos]` avisa si falta KYTY_CACHE_MT=1: sin el `mt_indice` es nulo (pipelineCache.cpp) y FindProgramMt falla
   siempre (99,8 % "programa de shader sin publicar" en el log de 04:02).
Pruebas: `tests/Foto3b2RevisionSim.cpp` (3 x 1 M draws: 0 usos tras destruir; controles sin seccion / seccion solo en la
busqueda: detectados; cierre x200: 0 con new, 200/200 detectados con el static local). TSan (3 x 100 000): solo los 200
avisos de uso tras liberar del control de cierre. FotoMt0Check OK. Sintaxis clang y -fms: mismos errores que 4d10e6e0a.

## 32. Paso 3c-a (16/12): paquete ExecuteCommands en el flujo de Kyty.Record (nadie lo llama aun)

- Causa: con el grabador (KYTY_VULKAN_RECORDING + paquetes) el primario NO se graba en el hilo de render: record_draw manda
  cada draw como paquete y las llamadas crudas van a la misma cola, en orden. Un secundario de T tiene que entrar en esa
  cola en su posicion exacta, no por una llamada directa fuera de ella.
- `mt/ejecutaFlujo.h` (generico, el mismo en el emulador y en la prueba): la union de GrabacionKyty::Ejecuta por segmento
  sobre una LISTA (vacio -> valla Libre; descarte -> Suelta y para: ese y los siguientes en serie; barreras previas de quien
  llama; EndRendering si hay pase abierto; efectos; secundario al paquete; InvalidateGraphicsState; ResumeRendering si su
  ultimo pase limpia). Secundarios seguidos sin nada grabado entre ellos -> UN paquete; antes de grabar algo en el primario
  (barrera, End, Resume) se emite el pendiente. Vallas y Slots con el tick de la entrega DESPUES de emitir (como
  Pools::Execute).
- `GrabacionKyty::EjecutaEnFlujo(primario, segs, tick, Union, previas)`: CompruebaUnion (I-a/I-b/I-c), tick valido, orden
  creciente; paquete `ReplayEjecuta` (cabecera primario+n, handles) por EnqueuePacket (cola llena: ReplayInline; sin
  paquetes: vkCmdExecuteCommands directo). En Kyty.Record: vkCmdExecuteCommands con su dispatcher e
  InvalidateReplayState (corta la reutilizacion de pipeline/estado dinamico de los paquetes de draw). Detras de
  KYTY_MT_EJECUTA=1 (sin el: Suelta todos y devuelve 0). Nadie lo llama: `tests/Ejecuta3cCheck.py` (grabacionKyty.{h,cpp}
  sin las marcas [MT-EJECUTA] == base byte a byte, ningun otro archivo cambiado ni uso en src/, control detectado).
- `tests/EjecutaFlujoSim.cpp`: hilos T (Slots de un Lane, reutiliza con tick completado), render, Kyty.Record (cola acotada,
  en linea si se llena) y GPU (expande los secundarios con el contenido del Slot al ejecutar, valida Vulkan, compara con la
  serie y comprueba la valla). 3 x 1 M segmentos con draws en serie intercaladas (~900 k ejecutados, ~50 k descartes,
  ~209 k paquetes con varios secundarios): 0 diferencias, 0 invalidos, 0 vallas mal. Controles detectados: orden, pase sin
  cerrar, valla liberada antes (tambien TSan: 2 avisos), barrera omitida, sin reanudar. TSan 3 x 60 000: 0 avisos.

## 33. Paso 3c-b (16/12): la serie no graba las draws de los segmentos de T (KYTY_MT_EJECUTA=1, nadie lo activa)

- `mt/ejecuta.h` (generico, lo usa la simulacion tal cual): `Anota` (FotoMtAnota y FotoMtEmpieza: la marca vale solo para su
  paquete), `Paso` (FotoMtPaso de la serie, con la foto emparejada por direccion: marca = Foto::grabada; true en la primera
  draw de cada segmento de T -> `EjecutaSegmento(paquete)`, vacio; Foto::seg = orden del Hilo::Cierra; nunca dos veces el
  mismo segmento), `Salta` (ExecutePreparedDraw tras MaterializaDraw: sin GrabaDraw; `MtEjecutaGanchos` hace AfterDraw y
  TableStore en su sitio). ObservaDraw/NoteDraw/FlipSlot (MaterializaDraw) y ShaderAlphaToMaskNoteDraw (RefreshShaders) no
  cambian. FrameGen sin tocar.
- Rutas por las que sale una draw de la serie, y como quedan con el modo activo:
  1. handler paquete a paquete: DRAW_INDEX_2 / OFFSET_2 / AUTO (con HUD partido: k DrawAuto) / DRAW_INDIRECT / INDEX_INDIRECT /
     MULTI -> CommandProcessor::DrawIndex / DrawIndexAuto / TryGpuIndirectDraw -> RenderExecutor::DrawIndex / DrawAuto ->
     ExecutePreparedDraw: CUBIERTA (Salta).
  2. TryDrawIndirectRun (TryDrawIndexRun run_directo, runs de Port2): guardia `!g_activo` (paquete a paquete).
  3. tablas / XPR nativas (TryNativeXprDraws con Render1Draw/TableDraw/NativeXprDraw, Multi, Auto, IndirectTabla, Direct):
     guardia `!g_activo` en el bloque.
  4. rutas que saltan draws antes de FotoMtPaso (RnEnvio, escena nativa >= 2, tej-cose, techo-escena, f5p1-techo,
     NativeRender walk, DsNativoSombras, DsNativoPase, DsLinearCopyHook, Render1, Port1, RenderNativo): con cualquiera de esos
     modos EJECUTA no se activa (log `[mt-3c] ... NO se activa`).
  5. dentro de DrawIndex/DrawAuto sin ExecutePreparedDraw (copias de metadatos/profundidad, vacias) y MaterializaDraw que
     termina: no graban la draw; contadas `sin llegar a grabar` (T las corta).
  6. EPD con flip, direct_run, NativeXpr verify/store o escrituras de shader: la serie graba igual y cuenta VIOLACION.
  7. lane de registros y marcadores Port2: solo estado (igual que hoy). Predicacion / resync / fin de DCB: fotos grabadas no
     recorridas contadas `otra ruta` (pendiente para el paso c, igual que `dispatch en segmento`).
- Apagado identico: `tests/EjecutaMt0Check.py 4d10e6e0a` (quitando lineas [MT-EJECUTA] y trozos /*<MT-EJ*/: byte a byte la
  base; 2 controles detectados). MaterializaSplitCheck True. Sintaxis clang y -fms-compatibility: mismos errores que la base.
- `tests/EjecutaSegmentoSim.cpp`: 3 x 1 M y 10 x 3 M draws, 0 fallos (estado, ganchos, marcadas 0 grabadas, no marcadas = 1
  por EPD, 1 EjecutaSegmento por segmento en su sitio); 7 controles 20/20.

## 34. Hitos 1 y 2 de 3c (16/12): datos propios por draw grabada y cortes de T (`mt/datosDraw.h`, `mt/corteT.h`)

- **Causa**: lo que la prevalidacion del hilo de render (EjecutaSegmento, hito 3) necesita de cada draw del segmento solo
  existia en thread_local de extractorKyty.cpp (t_ultima, plan, sondeo, d, v/px de GrabaUltimaDeFoto): la draw siguiente
  lo pisaba. Y T no cortaba el tramo en dispatches entre draws (3c-b los contaba como `dispatch en segmento`).
- **Hito 1**: `DatosDraw::Datos<PreparedBindings>` por draw grabada (`ExtractorKyty::DatosKyty`): paquete, segmento, epoca
  de flips, rangos (V# VS/PS, vertices, indices, args de la indirecta), usos de imagen de la DrawT (serial, layout, rol,
  acceso: lo que FijaAcceso deja en el PlanLayouts) y los PreparedBindings VS/PS. Se llenan en GrabaUltimaDeFoto solo si
  Hilo::Graba graba (si no, Deshace). `Foto::datos` = su indice. Almacen por DCB del hilo de la foto (unico escritor):
  tabla FIJA de 8192 punteros (el lector no toca nada que se mueva; la publicacion de la foto, release/acquire, cubre los
  datos), por encima del tope la draw no se graba; al empezar cada pasada (DatosNuevaDcb) se liberan las entradas por
  encima de 1024. La serie (Ejecuta::Paso, nuevo `datos_ok`) solo marca una draw si sus datos son de ese paquete y ese
  segmento y la epoca de flips no cambio (si no: `datos no validos`, la graba la serie).
- **Hito 2** (`CorteT::Decide`, antes de grabar: un secundario no se deshace por draw): dispatch entre draws -> cierra el
  segmento abierto (FotoMtPaso de la pasada). Flip: MaterializaDraw da flip_slot >= 0 con FrameGen::Capturing +
  HudlessWanted + copia sin tomar + destino que FlipOf reconoce (g_flips[4], PrepareInputs); T lee mt/flips.h (8
  direcciones publicadas junto a PrepareInputs: superconjunto) y corta si un destino de color solapa; un flip publicado
  entre la extraccion y el corte tambien corta. AfterDraw: solo actua en el pase del flip (g_flip_pass) con Capturing: el
  mismo corte, razon AfterDraw si Modos::fg_captura (FrameGen solo se lee). direct_run (0xc0032500) y XPR/tabla (cabeceras
  del bloque nativo: 0xc0032500, 0xc0083800, 0xc0012d00, 0xc0032400, 0xc0042700, 0xc0033500): cortan si la serie puede
  tomarlas (Modos::run_serie / xpr_serie). Con KYTY_MT_EJECUTA=1 las guardias `!g_activo` de graphicsRun.cpp siguen
  (XPR nativa y runs no corren con EJECUTA): el punto queda preparado; quitar una guardia pone su `*_serie` a true y T
  corta esas draws (XPR las sigue tratando). Log `[mt-3a] ... CORTES T` por razon, datos no validos y memoria del almacen.
- Apagado: FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK (lineas [MT-EJECUTA]); sintaxis clang y
  -fms-compatibility (con y sin KYTY_LOCAL_VULKAN_RECORDING): mismos errores que la base en extractorKyty.cpp,
  graphicsRun.cpp y renderDraw.cpp.
- `tests/CorteDatosSim.cpp` (datosDraw.h, corteT.h y ejecuta.h tal cual): 3 x 1 M y 10 x 3 M draws, 0 fallos (datos de cada
  draw = los de su paquete, ninguna grabada con flip/AfterDraw/run/XPR, ningun dispatch dentro de un segmento, ninguna
  marcada con epoca cambiada, memoria <= tope y recorte); con hilos 3 x 300 000: 0 fallos. Controles 20/20: dato pisado,
  corte omitido en dispatch / flip / AfterDraw / direct_run / XPR, epoca sin comprobar. TSan (g++, 3 x 20 000): 0 avisos;
  control publicar antes de escribir los datos: avisos. EjecutaSegmentoSim 3 x 1 M: OK.
- Pendiente (hito 3): EjecutaSegmento prevalida TODAS las draws del segmento con sus datos antes de ejecutarlo (una draw
  invalida despues de la primera hoy solo se cuenta); los punteros de PreparedBindings (runtime/programa) valen mientras
  la epoca de programas/vistas no cambie: la M lo comprueba.

## 35. Hitos 3 y 4 de 3c (16/12): la pasada no bloquea al render; varios hilos T (`mt/reparto.h`)

- **Causa**: con la pasada el hilo de render esperaba ~6 ms/frame en FotoMtTermina (fin de DCB: un solo hilo hacia foto +
  grabacion de ~12 300 draws/frame y acababa despues que la serie) y, con VERIFICA, en cada draw cuya foto aun no estaba.
- **Hito 3** (solo con KYTY_MT_EJECUTA=1 activo): (a) la serie NUNCA espera a la pasada: sin foto publicada, la draw la graba
  ella; si la pasada va por detras (publicadas <= paquetes ya vistos por la serie) el cursor salta sin buscar. (b) Al lanzar
  la pasada se COPIA la DCB (`Reparto::Copia`) si es copiable: sin INDIRECT_BUFFER (0x3f), registros indirectos
  (0x63/0x64/0x9f), SET_PREDICATION (0x20) ni COND_EXEC (0x22), que leerian memoria del juego fuera de la DCB. La pasada y
  los T leen solo la copia (Foto::pkt); las fotos guardan la direccion ORIGINAL (Foto::paquete, la que busca la serie y la
  que comprueban los datos por draw); CorteT lee la cabecera de la copia. Con la DCB copiada FotoMtTermina no espera: pone
  `abortar` (la pasada sigue el estado sin fotos ni tramos; los T dejan de grabar en la draw siguiente). DCB no copiable: se
  espera como antes (contada). (c) Si al empezar una DCB la pasada o un T siguen con la anterior, esa DCB va sin fotos
  (sin esperar, contada). (d) Regla de a tiempo (`Cola::Reclama`, CAS unico): un tramo se usa solo si estaba Hecho cuando
  la serie llego a su PRIMERA draw; si no (Libre / EnCurso / primera draw sin foto) queda Tarde: la serie graba sus draws y
  el T no lo empieza o lo acaba sin uso (sus segmentos se sueltan al lanzar la siguiente pasada). Las fotos de un tramo
  (grabada/seg/datos) solo se leen si esta Tomado (release del T en Termina, acquire de la serie).
- **Hito 4**: la pasada solo hace fotos y agrupa las draws en tramos (corta en dispatch, a 48 draws y al acabar la DCB);
  KYTY_MT_HILOS hilos `Kyty.T<i>` (por defecto 2 con <= 12 hilos logicos, 3 con <= 16, 4 con mas; maximo 8), cada uno con
  sus Pools, su StreamBuffer (16 MiB; 32 con uno) y su GrabacionKyty::Hilo, toman tramos en orden (`Toma`) y los graban
  (Decodifica + MideDeFoto + Graba; una draw que no se graba parte el segmento; segmento = tramo<<16 | n). Datos por draw:
  un almacen por hilo (`ExtractorKyty::DatosHilo`, indice con el almacen en los bits altos). `lista` = pasada Y todos los T
  acabaron la DCB (`Fin` + `EsperaHilos`). La ejecucion sigue el orden de la serie (EjecutaSegmento en la primera draw de
  cada segmento de un tramo Tomado; sigue siendo el punto vacio del paso c: con EJECUTA las draws marcadas aun no se
  ejecutan, como en 3c-b; nadie activa EJECUTA).
- Log `[mt-3a]`: `HILOS T n: Ti x ms/frame (tramos, draws, grabadas)`, `TRAMOS a tiempo / tarde`, draws de la serie y en
  tramos a tiempo (%), DCB copiadas / con espera / sin fotos.
- `tests/RepartoSim.cpp` (reparto.h tal cual): paso a paso 3 x 1 M (W 2/3/4) y 10 x 3 M: 0 fallos (salida = draws de la DCB
  en orden, cada una una vez), 0 lecturas de la DCB reescrita, 0 anillos pisados, la serie nunca espera; ~85-90 % de tramos
  a tiempo con velocidades al azar. Controles detectados: 1 ejecutar tramo no cerrado (2 645 fallos), 2 leer DCB reescrita
  (213 507), 3 Hecho publicado antes de escribir las fotos (2 642 fallos; con hilos TSan 32 avisos), 4 anillo compartido
  entre T (102 489). Hilos de verdad (W 1-4, 300 000): 0 fallos; TSan (g++, 20 000, W 2): 0 avisos.
- Apagado: FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK. Sintaxis clang normal y -fms-compatibility de
  graphicsRun.cpp y extractorKyty.cpp: mismos errores que 6dd9349ac.
- Riesgo que queda: un T de un tramo que llega tarde puede leer (sondeo, SRT) memoria del juego en la draw en curso tras el
  fin de la DCB; nunca se usa, pero si el juego desmapea esa memoria en ese instante seria un fallo de lectura.

## 36. Hitos 5 y 6 de 3c (16/12): XPR sigue con EJECUTA; EjecutaSegmento real (`mt/ejecutaSeg.h`, `mt/firmaKyty.h`)

- Hito 5: quitadas las guardias `!Ejecuta::g_activo` de XPR nativa y runs directos (graphicsRun.cpp). `run_serie`/`xpr_serie`
  ciertos con EJECUTA: CorteT corta toda draw candidata y EjecutaSeg::Datos lo vuelve a comprobar en la serie (motivo XPR/run).
- Hito 6: en la primera draw de cada segmento de un tramo Tomado, `FotoMtEjecutaSegmento`: (1) datos propios de TODAS las
  draws (paquete, segmento, epoca de flips, cabecera, epoca de retiro TexMt::g_epoca y de imagenes leidas por T ANTES del
  sondeo, ImageId + serial de cada uso); (2) PrevalidaKyty dentro de Prohibido::Ambito (buferes y args indirectos con
  ObtainBuffer puro, adjuntos con PgAdjuntoMt + TransitProhibida, texturas de los PreparedBindings guardados) + regla de
  repetidos; (3) CompruebaUnion + SeDescartaria; (4) EjecutaEnFlujo con barrera de lectura indirecta si alguna draw la lee.
  Fallo antes de 4: el segmento entero a la serie (Ejecuta::Devuelve). La materializacion de cada draw sigue en SU sitio
  (registros reales; Transit de texturas con apunta; ganchos en orden; nunca GrabaDraw: SaltaEjecutada).
- Para que eso sea correcto la pasada corta el tramo en todo paquete que no sea de estado (CorteT::PaqueteCorta; marcas NOP
  del port incluidas). Una draw de un segmento ya ejecutado va marcada aunque su epoca de flips cambie a mitad (si no, se
  dibujaba dos veces: lo encontro EjecutaSegSim).
- EJECUTA ya no exige KYTY_MT_VERIFICA; con ella, verificador: firma por draw (pipeline, vertices, indices, pase) de T contra
  la de MaterializaDraw en la serie; log `[mt-ejecuta]` cada 5 s. Riesgo 3-4: FotoMtTermina espera a que ningun T este dentro
  de una draw (contador seq_cst); T deja el tramo si ya es Tarde.
- tests/EjecutaSegSim.cpp: 3 x 200 000 DCB (~75 M draws): 0 fallos; 8 controles detectados; TSan 0 avisos.

## 37. (16/12) KYTY_MT=1 publica todo lo que leen los T; la pasada no bloquea al render sin consumidor

- Log 054316 (VERIFICA): GRABABLES 0 %: cortes textura sin publicar 49 %, fallo de bufer 39 %, memoria escrita por la GPU 12 %.
  - Buferes: `LookupBufferMh` necesita `m_mh_index`/`m_mh_limpia`, que solo existian con KYTY_MH_BUFFERS. Ahora tambien con
    KYTY_MT=1 (`BcMh::IndexOn`); `BcMh::Mode()` no cambia (la serie busca igual). Con MT=1 la serie ademas: guarda el id en el
    indice al registrar, marca de retiro EBR al borrar (puede diferir una destruccion), sella paginas limpias (MhPublishClean).
  - Texturas: desc-mt tenia los mismos 4096 huecos que la cache de resolucion de la serie: miles de T# por fotograma se
    pisaban. Ahora 65536 huecos con dueno por indice (sin la busqueda lineal en cada publicacion) y la serie vuelve a publicar
    en un acierto si su hueco tiene otra entrada. KYTY_MT=1 pone CacheMt modo 1 si KYTY_CACHE_MT no esta puesto.
  - "memoria escrita por la GPU (en orden)": la SRT/user data del shader esta en paginas vigiladas (ReadFaults) o usa GDS: lo
    lee la serie en orden. No es un conmutador.
- Log 054531 (sin VERIFICA): EJECUTA no se activo (KYTY_DS_LINEAR_COPY_HOOK), asi que corria la pasada de un solo hilo y
  FotoMtTermina la esperaba ~35 ms/fot. Ahora, sin VERIFICA ni EJECUTA (nadie en la serie lee las fotos), la pasada lee una
  copia de la DCB y el render no la espera (abortar + espera de que nadie este dentro de una draw, Dekker como el hito 6, ahora
  tambien en la pasada); DCB no copiable u ocupada: sin pasada. [mt-foto] da el desglose de esperas del render.
- Apagado: FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK (listas con textureCache.h, bufferCache.h, cache-mt.h,
  buffercache-mh.h; fotoStats.h solo en la segunda). Sintaxis clang y -fms-compatibility: mismos errores que 0425a1ca0.

## 38. (16/12) EJECUTA convive con KYTY_DS_LINEAR_COPY_HOOK=1; la copia de la DCB salta los anuncios sellados

- Causa 1: EjecutaActivo rechazaba LINEAR_COPY_HOOK (encendido por Raiz en Demon's Souls). Causa 2 (log 060204-618: "sin
  fotos por no copiables" 4129/5 s, 100 %): los paquetes del juego tras cada anuncio (~650/fot) llevan 0x63
  (SET_SH_REG_INDIRECT del cs_memset32) y Reparto::Copia::Toma rechaza toda DCB con 0x63.
- Ahora: solo =2 (verificacion) bloquea. La pasada corta el tramo en el anuncio (CorteT::Razon::Gancho) y, si esta
  sellado, salta sus paquetes como la serie (solo registros de compute: las draws no los leen). Toma recibe `opaco`
  (FotoMtGanchoOpaco) y no mira dentro de un anuncio sellado. La serie llama Ejecuta::Gancho en cada anuncio; una draw del
  mismo segmento despues cuenta `VIOLACION draw tras gancho` en [mt-ejecuta]. [mt-foto] da las DCB no copiables por opcode.
- tests/GanchoCopiaSim.cpp: 3 x 1 M DCB (~188 M draws): 0 violaciones, 0 lecturas de 0x63, copiable <=> todos los 0x63 en
  anuncios sellados; 4 controles detectados; TSan 3 x 20 000: OK. EjecutaSegSim/RepartoSim/CorteDatosSim OK.
  FotoMt0Check / EjecutaMt0Check OK; sintaxis clang y -fms: mismos errores que c20ef3ac6.

## 39. (16/12, rama int-weave) Sin espera nunca al acabar la DCB; tablas indirectas fotografiadas; empalme por prefijo (solo en reparto.h)

- Causa (log 061043-280, 58e407c5c): todas las DCB con foto eran no copiables (0x9f 1678, 0x63 840 por 5 s): la pasada
  leia la original y FotoMtTermina la esperaba 10,8 ms/fot (render 29,2 ms/fot).
- Ahora con EJECUTA: DCB no copiable = SIN pasada (m_foto_mt nulo, ni fotos ni espera; contada `sin pasada`).
- 0x63/0x64/0x9f (5 palabras): `Reparto::Copia::Toma(..., tabla)` hace una INSTANTANEA de la tabla (si esta mapeada y sin
  bytes de la GPU) y apunta el paquete de la copia a ella (anadida a tablas_limpias de la pasada). La serie, en el paquete
  real, `Copia::Igual` (direccion, tamano y bytes); si difiere, el resto de la DCB va a la serie (`g_rep_tabla_mal`; la
  pasada ya corta el tramo en ese paquete). Log `[mt-ejecuta] ... (int-weave)`.
- reparto.h (sin enganchar aun en graphicsRun): subsegmentos (`SubsegDraws` 12), `Listas`/`Nsegs` del T, estado
  `Empalme`, `Reclama(..., espera)` con espera <= 20 us, `Llega`/`Sigue`. Idea del weave de DSW (GPL-2: no se copia codigo).
- tests/TablaCopiaSim.cpp 3 x 1 M DCB: 0 fallos; controles 1 (sin comparar) y 2 (sin reapuntar) detectados.
  tests/EmpalmeSim.cpp (hilos reales) 9 x ~5,2 M draws (W 2/3/4): 0 fallos; 4 controles detectados; TSan 0 avisos.
  Misma velocidad: 8,4 % de draws desde T (regla vieja) -> 13,2 % (K 12 + espera + empalme).
- Apagado: EjecutaMt0Check 01956ca22 y FotoMt0Check 1932a3a11 OK; sintaxis clang y -fms: mismos errores que 58e407c5c.

## 40. (16/12, rama int-weave-t) Puntos seguros + EBR para que T cree en las caches; empalme enganchado; modelo con el log

- Datos (logs 055948-978 MT=0 y 061043-280 MT=1): ~9 900 draws/fot van por la RUTA DE TABLA (table_draws, SLOW Frame); la ruta
  normal (MaterializaDraw + GrabaDraw) cuesta solo ~0,6 ms/fot (draw_us): saltarla en la serie (tarea 3) tiene ese techo.
  Los tramos de T miden 3,26 draws de media: ~1,1 cortes "paquete con efectos" por draw (14,4 M de 12,8 M).
- `mt/safepoint.h` (nuevo): `Ebr` (secciones por draw, Retira con epoca, Recoge sin esperar) + Safepoint (`Para`: la serie para
  a los T, espera como mucho TopeNs = 40 us de espera propia, LimiteNs 50 us; si no salen, false y la escritura se difiere;
  un T que ve la parada deja la draw como hueco).
- `mt/cacheT.h` (nuevo): cache con UNA ruta `Resuelve<Politica>` para serie y T (misma funcion `crea`). T crea el objeto fuera
  del cerrojo e inserta con try_lock (si no: hueco); la serie borra (lapida + EBR), rehace en su sitio solo con Safepoint (si
  no: nodo nuevo + EBR), crece/rehace la tabla con Safepoint (si no: EBR de la tabla vieja). La serie nunca espera mas de
  TopeNs: sin cerrojo a tiempo usa un nodo privado y deja la clave pendiente (los T que la tengan no pasan `Prevalida`).
  `Prevalida` compara serial unico (ABA) y version del contenido.
- graphicsRun.cpp: K=12 (`SubsegDraws`), espera <= 20 us y empalme enganchados: el T cierra subsegmento cada 12 draws
  grabadas y publica `Listas`; antes de cada draw `Sigue`; la serie `Reclama(..., espera)`, y en Empalme
  `Reparto::AceptaEmpalme` (nuevo en reparto.h; solo lo definitivo bajo `listas` y solo segmentos enteros). EjecutaSegmento
  acepta Empalme leyendo solo [0, Nsegs) (vector reservado, sin realojar). Paso ya no lee `seg` de una foto no definitiva.
  Log nuevo: EMPALME (tramos, draws, espera) y cortes "paquete con efectos" POR OPCODE (para saber que paquetes parten los tramos).
- NO enganchado aun en el emulador: cacheT.h en TextureCache/BufferCache/desc-mt, la ruta de tabla en T y el salto de
  MaterializaDraw (ver modelo: sin tramos mas largos no compensa).
- Pruebas: CacheTSim (hilos reales) 10 x 3 M (W1) + 6 x 1 M (W2/W3): 0 fallos, espera max 47,9 us; controles 1 liberar sin
  diferir (7 fallos), 2 rehacer sin Safepoint (671), 3 crecer sin Safepoint (cuelgue/UAF; TSan 5 avisos), 4 usar sin
  prevalidar (947 560), 5 saltarse una draw no ejecutada (1). SafepointSim 10 x 1 M (W1) + 3 x 1 M (W2): 0 fallos, espera
  max 48,4 us; controles 1 (12) y 2 (9 854). TSan: 0 avisos (CacheTSim 3 x 20 000, SafepointSim, EmpalmeSim); controles
  con avisos. EmpalmeSim (ahora con AceptaEmpalme) 3 x 5 000 DCB (W 2/3/4, ~15,9 M draws): 0 fallos; controles 1-4
  detectados. TablaCopiaSim 1 M, RepartoSim, GanchoCopiaSim, EjecutaSegSim, CorteDatosSim 1 M: OK. EjecutaMt0Check
  01956ca22 y FotoMt0Check 1932a3a11 OK; sintaxis clang y -fms de graphicsRun.cpp: mismos errores que 8f14e1447.
- `tests/ModeloWeaveT.py`: con T creando texturas y buferes, hasta 89,7 % de draws podrian ir a T, pero con 3,26 draws por
  segmento la ganancia neta va de -10,6 a +1,2 ms; para +2 ms hacen falta >= 4,1 draws/segmento (caso mejor) o ~27 (medio).
  El siguiente paso con datos: el log por opcode de los cortes y medir C_SEG (EjecutaSegmento real).
## 40. (16/12, rama int-weave-c) Coste de KYTY_MT=1 sin ejecutar ([mt-coste]) y foto por delta (`mt/mtCoste.h`, `mt/fotoDelta.h`)

- **El "+1 ms" de MT=1** (log 060204 frente a 055948) compara una ventana suelta (15,36 frente a 14,32). Con las ventanas
  estables de 250-300 fot (sin picos >17 ms): MT=0 15,43 ms/fot (grafica 12,33 + ACB 3,10, 9 ventanas), MT=1 15,90
  (12,68 + 3,22, 14 ventanas): **+0,47 ms** (+0,35 grafica, +0,12 ACB), con fps distintos (57 frente a 55) y ruido de
  ventana a ventana de +-0,5 ms. Lo que MT=1 anade a la serie sin T: CacheMt=1 (aciertos sin cerrojo: en general AHORRAN:
  saltan el cerrojo y el mapa), desc-mt (comprobar el hueco en cada acierto de ResolveTexture y publicar en cada fallo),
  sellos §13 (MhPublishClean en CADA SynchronizeBuffer: cerrojo de region por pagina), tabla de vistas (MtPublicarVista
  en cada Find*: reescribia la entrada aunque fuera la misma), indice mh + EBR (solo al registrar/borrar), FindImageMt
  (~120 FindImage/fot en el log: despreciable), Copia::Toma por DCB (0,001 ms/fot en [mt-foto]).
- Microbenchmark (`tests/MtCosteBench.cpp`, ns por llamada, un hilo, cerrojo sin contencion): mh-sellos 24,8 -> 11,6
  (x2,1), vistas misma vista 9,2 -> 9,3 (sin la escritura: sin invalidar la linea a los lectores), desc-comprueba 9,5,
  desc-publica 39,7, medidor 6,5. El cerrojo de region es el mismo que toman VirtualProtect y los fallos de los hilos del
  juego ([prot-lote]: ~1800 rangos/5 s en el hilo aparte): con contencion el sello por pagina puede esperar microsegundos;
  ahora, en el caso estable (pagina ya sellada con la epoca actual), no se toma.
- **Arreglos**: `BcMh::YaSellada` (MhPublishClean salta la pagina si su sello == epoca sin cerrojo + 1: el cerrojo daria el
  mismo sello o ninguno; si la epoca cambia a la vez queda el viejo y T falla = conservador). `TablaVistas::Publicar` no
  reescribe una entrada igual (ni sube la secuencia).
- **[mt-coste]** (cada 5 s, tras [mt-foto], solo KYTY_MT=1): ms/fot, llamadas/fot y ns/llamada de desc-comprueba,
  desc-publica, mh-sellos, mh-indice+EBR, vistas, imagen-mt; 1 de cada 8 llamadas cronometrada con rdtsc (calibrado con
  steady_clock), escalado x8. Con su numero de llamadas sale el reparto real del +0,47 ms.
- **Foto por delta** (`mt/fotoDelta.h`, DeltaDe<Estado, TopeFotos>): solo con EJECUTA (g_rep; `Pasada::por_delta` por
  DCB). La foto 0 y cada 64 son CLAVE (estado entero); las demas guardan (palabra, valor) de lo que cambio desde la
  anterior. `FotoMtTomaDelta` (pasada): escalares a Actual(), los bloques m_ctx/m_ucfg/m_sh_ctx comparados EN SU SITIO
  (sin copiar) por bloques de 64 B (mascara, luego SSE2 palabra a palabra) y m_saved_ctx solo si cambio
  (`m_foto_saved_gen`, sube en Reset, CopyStateFrom y ApplyContextStateOperation: los unicos escritores). `f.e` ya no
  se escribe: T lee con un `Lector` por hilo (en orden: solo los deltas; salto: desde la clave, <= 63 deltas); la serie
  con VERIFICA reconstruye f.e antes de comparar (las lineas [MT-FOTO] de la base no cambian). Publicacion igual que
  antes: todo lo de la foto antes de publicarla; bloques y claves de capacidad fija, nunca se mueven.
- `tests/FotoDeltaSim.cpp` (estado del mismo tamano que MSVC, 6928 B, con relleno; cambios realistas; mitad de las DCB
  por tramos como el emulador): 3 x 1,1 M draws, 0 diferencias byte a byte en ~6,9 M comparaciones (en orden, a saltos,
  lector de una DCB a otra). Controles DETECTADOS: 1 delta sin un campo, 2 base de otra DCB, 3 lector sin mirar la
  generacion, 4 contexto guardado cambiado sin subir el contador. Hilos (escritor + 3 lectores, release/acquire): TSan
  0 avisos; control publicar antes de apuntar: el lector cae (lee un bloque aun sin crear).
  Bytes: 307 B/foto de media (4,4 % de 6928; claves incluidas). Velocidad de la parte de la foto (11 913 fotos/fot):
  entera en memoria fria 14,6-15,2 ms/fot en esta maquina -> delta por tramos 4,0-4,7 (x3,2-x3,7).
- Pendiente de medir en el juego: bytes reales por foto ([mt-foto] "FOTO POR DELTA") y la pasada en su hilo.
- Apagado: FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK. Corre con MT=0 solo `++m_foto_saved_gen` (un entero sin
  lectores). Sintaxis clang y -fms-compatibility: mismos errores que 8f14e1447 en graphicsRun.cpp, bufferCache.cpp,
  descriptors.cpp y textureCache.cpp.

## 41. (16/12, rama int-tramos) Tramos largos: solo cortan los paquetes de clase (d); purga del estado dinamico tras el secundario

- Causa (log 20261216-071328-674, 17311ad65): cortes 'paquete con efectos' 0x63 1 022 766, 0x9f 932 227, 0x64 775 863,
  0x46 92 277, 0x3c 56 387, 0x37 39 166, 0x7a 21 368, 0x8e 242 (+ gancho de copia lineal 0,06/draw).
- Clases (`mt/corteT.h`, `Clasifica`): (a) neutro: NOP simple, PUSH/POP_MARKER, 0x42. (b) estado: 0x11 0x12 0x13 0x26 0x28
  0x2a 0x2f 0x69 0x76 0x79 0x7a, NOP "hu" 0/4/0xd, R_CONTEXT_STATE, R_DISPATCH_RESET, marcador Port2, y 0x63/0x64/0x9f con
  instantanea (la pasada aplica la instantanea; EjecutaSegmento compara antes TODAS las tablas del tramo del segmento con
  `Copia::IgualEntre`; si una cambio, el segmento vuelve entero a la serie). (c) orden: 0x37 0x40 0x50 0x46 0x47 0x48 0x49
  0x58 0x3c 0x8e, NOP R_ACQUIRE_MEM/R_WRITE_DATA/R_RELEASE_MEM/R_DMA_DATA/R_WAIT_FLIP_DONE y el gancho de copia lineal: la
  serie lo hace en su punto y T parte el segmento antes de la draw siguiente (`Foto::parte`): el subsegmento se prevalida y
  ejecuta en su primera draw, despues del paquete (igual que un tramo nuevo empezando ahi). (d) corte: flips ("hu" 0x777/
  0x778/0x781, R_FLIP, R_SUPER_RESOLUTION), marcas SOMB de los pases nativos, 0x20/0x22/0x3f/0x33 (no copiables) y lo
  desconocido.
- Tras cada vkCmdExecuteCommands (`grabacionKyty.cpp`, `mt/purgaDinamico.h`): cada estado dinamico se fija dos veces con
  dos valores distintos; con un driver que se salta los vkCmdSet* iguales a su sombra del primario (AMD en Windows), sombra
  y hardware acaban iguales y la draw siguiente de la serie fija el suyo de verdad. Mas InvalidateReplayState en la ruta
  directa (en la de paquetes ya estaba) e InvalidateGraphicsState (ya estaba).
- Log: CORTES REALES (d) y CORTES EVITADOS por paquete (opcode; 0x100+R NOP de Kyty; 0x140 marca; 0x141 gancho), segmentos
  partidos; linea [mt-serie] con el coste de KYTY_MT=1 en el hilo de render por punto (muestreado 1/64).
- Prueba: tests/TramoLargoSim.cpp (Cola con hilos, Copia, Paso, Purga reales): 12 M draws, 0 diferencias de orden/estado,
  0 de estado dinamico; controles 1-5 detectados; TSan 0 avisos.
- (int-tramos 2) Etiquetas a mitad de la DCB (WRITE_DATA, DMA_DATA, EOP/EOS/RELEASE_MEM, interrupcion de fin de pipe) ya
  no acaban la pasada con la DCB copiada (`FotoMtEtiqueta`): la pasada lee la copia y las tablas fotografiadas; la serie
  publica su posicion (`Cola::Pasa`, `Sigue` la mira para todo tramo) y espera solo a los T que estan DENTRO de una draw
  que ella ya paso (`en_k`, Dekker seq_cst). Flip sigue acabandola. KYTY_MT_ETIQUETA_FIN=1: como antes. Prueba:
  tests/EtiquetaSim.cpp (memoria de lo pasado reutilizada tras la etiqueta: 0 lecturas; controles sin espera / sin volver
  a mirar Sigue / sin Pasa detectados; TSan 0).
- RAM-GPU con MT=1 (comprobado en el codigo, no arreglado): los anillos de T son MemoryUsage::Upload
  (VMA_MEMORY_USAGE_AUTO_PREFER_HOST): no ocupan VRAM. BUF-MEM saca a RAM bufferes "frios" (sin TouchBuffer en la LRU en
  ColdFrames) SIN presion de VRAM y solo los devuelve si la LRU los toca despues; los aciertos de LookupBufferMh (T y
  la consulta pura de PGrab) no tocan la LRU. Falta el log para ver quien deja de tocarla con 0 draws ejecutadas.
## 41. (16/12, rama int-cachet) Por que T corta: los recursos EXISTEN, la serie no los publica (ruta de tabla). Desglose en [mt-3a]

- Datos (log 071328-674, 17311ad65): table_draws 10 930/fot (casi todas las draws van por la ruta de tabla, local/table-xpr.inc),
  pero [mt-coste] da desc-publica ~120/fot, mh-indice ~1-10/fot y mh-sellos ~3 650/fot. La ruta de tabla liga conjuntos
  probados (ids de imagen/bufer guardados) SIN ResolveTexture/FindBuffer: nunca publica en desc-mt ni en el indice mh.
  "fallo de imagen" 5,5 % (la imagen no esta) es lo unico que crear en T arreglaria en texturas.
- La desc final de una textura depende del estado de la cache (HoldFromBaseLevel/HoldLayerRange: HoldsImage, VRAM, reduccion
  en vivo; IsRegionGpuModified en arrays): T no puede calcularla solo sin reimplementar ese estado; crear en T daria
  OBJETOS DUPLICADOS de recursos que la serie ya tiene. Por eso cacheT.h NO se engancha a TextureCache/BufferCache aun.
- Memoria escrita por la GPU (FindMt motivo 2, GDS): T leeria en la CPU bytes que una escritura ANTERIOR de la GPU aun no
  ha producido; ejecutar el secundario en orden ordena la GPU, no lo que T decodifico en la CPU. No demostrable: sigue hueco.
- Nuevo (solo KYTY_MT=1, lineas [MT-EJECUTA]): mt/cortesDetalle.h; BufferCache::DiagnosticaFalloMh y
  RenderExecutor::DiagnosticaTexturaT (repiten las comprobaciones tras un fallo); [mt-3a] "DESGLOSE textura sin publicar"
  (desc-mt sin crear / T# nunca resuelto por la serie / hueco con otro T# / publicado entre medias) y "fallo de bufer"
  (indice sin crear / rango / ranura EBR / lectura de vuelta / pagina sin bufer / no cubre / sucias sello 13 / carrera),
  "creados por T" (0).
- Siguiente paso con ese desglose: si domina "pagina sin bufer" o "T# nunca resuelto", publicar desde la ruta de tabla
  (al ligar un conjunto: ids ya probados, sin crear); si domina "sucias", la subida en orden (no la creacion).
- Validacion: FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK; clang y -fms de graphicsRun/descriptors/bufferCache/
  extractorKyty: mismos errores que 17311ad65.

### 42.1 Que paga el hilo GPU por draw empalmado (respuesta al log 080339: nuestra maquinaria 2,85-3,0 ms/fot)
En su `weave-turn.inc` (final del turno de tramo y `RenderExecutor::WeaveSkip`): por PARTE empalmada, no por draw:
- el cursor del procesador de comandos salta directamente a `made[end-1].packet_end` (un salto por rango);
- registros: se aplica solo la ULTIMA escritura de cada bloque de 64 B del registro de registros (`RegisterLog`,
  cadena `block_next`), O(bloques distintos), no O(paquetes);
- cuentas de paquetes y draws: sumas prefijas `packets_sum`/`draws_sum`, O(1) por parte (bit 8 de TURN_CUTS);
- olvidar el estado ligado (last_pair/variant/state/set) una vez por parte;
- la copia de la DCB y el recorrido previo los hace el hilo lector, NUNCA el hilo GPU.
Coste por draw en el hilo GPU: 0. Coste por parte: test por listas + acciones + splice.
Consecuencia para nosotros: hay que eliminar del hilo de render "lanzar pasada + copiar DCB" (1,37 ms), "Paso por
draw" (1,15-1,28 ms) y "Anota por paquete" (0,33 ms): ~2,9 ms que hoy pagamos y ellos no. Solo esto devuelve el render
de 19,0-19,8 a ~16,5 ms; la ganancia sobre MT=0 llega cuando el worker ejecuta la ruta de tabla real (sin extractor
que corta) y los draws empalmados pasan de 0 % a >60 %.

## 43. (16/12, rama int-weave2-c) Parte C del weave: parcelas, tramos, prueba con prefijo y empalme tardio (`mt/weaveParcela.h`)

Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): `src/local/weave-parcel.h` (Parcel, Strand, RegisterLog),
`weave.cpp` (NoteFreed/FreedClock/FreedHits), `weave-turn.inc` (WeaveTest con prefix_end, parte tardia con registros
comparados, ultima escritura por bloque de 64 B), `weave-reader.inc` (128 llamadas por parcela, stretch de 1024 draws).
- INTERFAZ A/B/C en el header: `Clase` (Llamada, Estado, Accion, Espera, Hueco, SoloRender; solo SoloRender corta la
  parcela), `Parcela` (Libre/Llenando/Cortada/Tomada/Hecha, refs 2, `pasada`), `Resultado` (Pila de direcciones estables:
  hechos, lecturas, objetos, escrituras, esperas, log de bloques, imagenes, tramos; `listos` release), `Constructor` (B),
  `Anillo` (escrituras de la GPU, 16 384) y `Liberados` (65 536): solo el render escribe; B lee el reloj ANTES de leer.
- C: `PruebaTramo` (primer hecho >= desde que lee una pagina escrita o usa un objeto liberado tras el reloj; desborde =
  corta), `ImagenEn` + comparacion entera de registros en cada parte, `AplicaLog` (ultima escritura por bloque), espera
  <= 20 us una vez por tramo, empalme tardio desde cualquier hecho con prueba NUEVA. Las esperas 0x3c (Clase::Espera) las
  evalua el render al empalmar, en orden: sin cumplir, el prefijo acaba ahi. `Contadores::Linea` = linea [mt-weave].
- tests/WeaveParcelaSim.cpp (lector, W workers y render con hilos reales; flujo con las frecuencias de los logs 071328 y
  080339). Correccion: 24 x 1,09 M draws (W 2-4, con y sin limite de espera) + 20 x 1,09 M con coste real por llamada
  (300-2000 ns, W 1-3): 0 fallos (salidas, memoria, objetos, registros). Controles DETECTADOS: 1 prefijo con el draw
  fallido, 2 tardio sin volver a probar, 3 sin registro de liberados (2-3 fallos por 330 000 draws, pocos liberados),
  4 sin comparar registros. TSan: 0 avisos. clang -fms: los mismos errores de libstdc++ que EmpalmeSim, 0 en lo nuestro.
- MODELO (modelo=1, sin lecturas de memoria escrita por la GPU, 436 000 draws): con el gancho de copia lineal (0x141,
  ~605/fot) grabado por el worker como Accion: 99,3 % empalmadas y 57,0 draws/parte (cumple >= 80 % y >= 30). Si el
  gancho queda como Hueco: 99,3 % pero 13,8 draws/parte (NO cumple). La parte B debe grabar el gancho en orden.
- NO enganchado aun al emulador (graphicsRun.cpp sin tocar): FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK.

### 42.2 (int-weave2-a) Lector, ruta rapida y salto (adaptado de DevList1454/KytyPS5 weave-base, GPL-2)
- Lector: el hilo Kyty.Foto copia la DCB (Copia::Toma), escanea tablas e IB y ordena, ANTES de la pasada; el render solo
  copia el estado inicial y encola el puntero (`Pasada::leer`). Termina/Etiqueta/tablas indirectas esperan `g_rep_copiada`.
- Ruta rapida (KYTY_MT=1 sin verificador; KYTY_MT_SALTO=0 la quita): por paquete solo la marca y, en tablas indirectas, la
  comparacion con la instantanea; por draw el indice compacto `Salto::Ind` (16 B): sin foto, sin tramo o tramo perdido ->
  exactamente MT=0 (Reclama una vez por tramo).
- Salto (`mt/salto.h`, su RegisterLog/WeaveSkip): en la primera draw de un segmento EJECUTADO la serie salta al paquete de
  la ULTIMA draw, con la ultima escritura de cada bloque de 64 B de las fotos (i, L] y las cuentas por sumas prefijas;
  las draws i..L-1 no se traducen ni se anotan. La ultima se recorre marcada (sin grabar) para que su AcquireRenderTargets
  deje los adjuntos; solo se salta si los usos de las de en medio son solo lectura o adjuntos que la ultima tambien usa, sin
  FrameGen capturando y dentro de la misma IB. (Su weave salta tambien la ultima: requiere sus "acciones" de cache.)
- Pruebas: tests/SaltoSim.cpp 3 M draws, 0 diferencias de estado y de cuentas (modo DSW y modo emulador), controles 1-3
  detectados; TSan 0 avisos. tests/SerieRapidaBench.cpp con las llamadas del log 080339 (15 DCB, 15 500 paquetes,
  6 700 draws, 0 ejecutadas): 0,06-0,08 ms/fot (antes 2,7-3,0). FotoMt0Check/EjecutaMt0Check OK; clang y -fms igual.
- Pendiente: enganchar Hecho::fin / AplicaLog de mt/weaveParcela.h cuando exista el worker de la parte B (hoy el salto
  usa los segmentos de T existentes; misma semantica: ultima escritura por bloque y salto del cursor).
## 43. (16/12, rama int-weave2-b) Parte B: la ruta de buferes de la tabla con politica Serie/Worker

- `mt/tablaPolitica.h`: `Resuelve<Politica::Serie|Worker>` (decisiones de TableBlocks: memo held, memoria GPU, RingCopy,
  bufer limpio, escritos con marca). El Worker no escribe en caches: Obtener/GPU/anillo lleno/punto seguro = hueco con
  motivo; copia de constantes a SU anillo (16 x 1 MiB, protocolo copiaT: epocas antes y despues); marca de escritura como
  efecto diferido aplicado por la serie al reproducir. `Valida` (serie, en orden): misma salida sin nada estructural.
  Memo compartida: solo la serie, con Safepoint::Para. Nombres/constantes de anillo adaptados de DevList1454/KytyPS5
  (weave.h, GPL-2). Grabacion aparte (`Grabacion<Orden>`) reproducida dentro del primario; hueco POR V#.
- `mt/tablaParcela.h`: puente con la parte C (Weave::Constructor); 0x141 (copia lineal) = Clase::Accion.
- NO enganchado aun en local/table-xpr.inc: TableBlocks sigue con su codigo; el paso siguiente es sustituir su bucle de
  V# por Resuelve<Serie> con un Entorno sobre BufferCache (y comprobar que el codigo generado no cambia).
- tests/TablaWorkerSim.cpp (hilos reales, ruido del juego concurrente, GPU con retraso): 0 diferencias en 11 x 2,4 M
  draws (W 1/2/3). Con memoria GPU calibrada al log 071328-674 (12,6 % de draws, SIM_LEE_GPU=70): 91,8-92,1 % de los
  buferes los resuelve el worker (84,5-85,1 % de draws enteras). Controles: 1 constante antes de la observacion (2),
  2 anillo reutilizado antes (9 333), 4 sin validar (44) detectados; 3 memo sin punto seguro: TSan. TSan sin control: 0.

## 44. (16/12, rama int-weave2-b2) Parte B2: workers, bucle de parcelas y trad1 diferido

Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): `src/local/weave.cpp` (Start, WorkerMain, AutoWorkers),
`weave-worker.inc` (TableBlocks<Weave::Worker> por llamada).
- `mt/weaveWorker.h`: `NumWorkers` (2-4: 1 por cada 4 nucleos logicos, sin reservar ninguno; KYTY_MT_WEAVE_WORKERS),
  `Reparto` (ranuras en orden de serie: el lector A publica parcelas Cortada con refs 2), `Workers` (ticket por parcela,
  CAS Cortada -> Tomada, Ej::Hace con Weave::Constructor, Hecha + acabado + refs--), `Medidas::Linea` = linea
  [mt-weave] B2: parcelas, draws resueltas por worker %, huecos por motivo (TablaPol::g_huecos), ns por llamada.
- `mt/trad1Diferido.h` + table-xpr.inc: trad1 YA NO es hueco en el worker. `TableXpr::Trad1Peek` (sin escribir; tabla
  publicada en `weave_trad1`), `RenderExecutor::WeaveTrad1Worker` usa el device de la entrada de la SERIE y anota la
  prueba (Nota); `WeaveAplicaTrad1` (serie, en orden): Trad1EnableCoverage, misma entrada, registro, bufer vivo,
  cobertura, Trad1RenoteWritten; false = la draw la hace la serie. `WeaveTablaDraw`: par del catalogo (como PrepEvaluate)
  + TableBlocksT<Worker>.
- `mt/weaveKyty.{h,cpp}`: KYTY_MT_WEAVE=1 (apagado por defecto) crea N executors worker (ReadCatalogOf papel 1+i, anillo
  StreamBuffer 16 MiB con direccion de dispositivo = m_weave_ring, MhSecondaries::Pools propio) y arranca los hilos
  (Kyty.WeaveN). Enganche: FotoMtCreaHilo (hilo de render) y la linea cada 5 s en FotoMt3aLog.
- Lector (A) enganchado (2.a tanda): en FotoMtPaso (Kyty.Foto, p.leer) cada draw va a la parcela abierta con una COPIA
  de su HW::Shader (`p.delta.Vigente().sh`, el estado antes de la draw) en `Lado::e`; un dispatch, 128 llamadas o el fin
  de la DCB la cortan y la publican en `WeaveKyty::Cola()`. Si la ranura (16) no esta libre la draw va sin worker
  ("sin ranura"; nunca se espera). Sin render consumidor las parcelas tienen refs 1 (las suelta el worker).
- Hecho anota las paginas: TableBlocksT<Worker> apunta cada rango de V# (`m_weave_usos`); el worker hace Lee de todas sus
  paginas y Escribe de las escritas antes de Hecho. (Solo buferes de la tabla: IB/VB e imagenes aun no.)
- Excluyentes: con KYTY_MT_WEAVE=1 el modo 4 se apaga al arrancar la GPU ("[mt-weave] ... modo 4 ... APAGADO"); si aun
  asi hay modo 4 o KYTY_CORTE_ACB, el weave no arranca y el log lo dice.
- Log: `[mt-weave] B2 ...` cada 5 s en el limite de fotograma (LogCada5s), con lector: draws a parcelas / sin ranura.
- PARA EL RENDER (int-weave2-b3): `WeaveKyty::RenderConsume(true)` una vez; por parcela en orden
  `RenderParcela(k)` -> tramos/hechos -> por cada llamada reproducida `AplicaTrad1Llamada(serie, k, llamada)` (false =
  la hace la serie) -> `RenderSuelta(k)`.
- Riesgo conocido: TableBlocksT<Worker> lee la cache de texturas (HasImageStartingAt, StartEpoch) y de buferes sin cerrojo
  mientras el render la cambia (diseno de la parte B); no esta auditado con TSan en el emulador.
- tests/WeaveWorkerSim.cpp (hilos reales; puente tablaParcela.h; V# de solo lectura por Resuelve<Worker> y escritos por
  trad1 diferido; eventos del juego antes de cada envio): W 2/3/4 x semillas 11-13 x 1 M draws: 0 diferencias con la
  serie sola, 81,8-82,8 % de draws validadas del worker, 93 % resueltas por el worker. Control 1 (el worker reutiliza la
  prueba del envio anterior): 28 984-31 990 diferencias, DETECTADO. Control 2 (sin validar): DETECTADO. TSan 0 avisos.
- Sintaxis (con -DKYTY_LOCAL_VULKAN_RECORDING: sin el, table-xpr.inc NO se compila y la comprobacion no ve nada):
  renderDraw.cpp y graphicsRun.cpp igual que 5dc83534e, clang y -fms; weaveKyty.cpp 0 errores propios.
  WeaveMt0Check 902489501, FotoMt0Check 1932a3a11, EjecutaMt0Check 01956ca22 OK.

## 45. (16/12, rama int-weave2-b3) Parte B3: TableDrawT<Pol>, grabacion aparte y salto de la parte entera

Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): weave-draw.inc, weave-recording.inc, weave-recording-api.inc
(SpliceApartPart, ResyncAfterSecondary), weave-turn.inc (WeaveSkip).
- `mt/grabacionAparte.h`: lista de ordenes NUESTRA (no secundario): bind pipeline/set/indices, push, draws y ACCIONES
  (Transita = NativeXprEmitTargets + TableTransit, Comienza = BeginRendering, Dinamico = NativeXprEmitDynamic con el
  same_command del worker, Barrera = EndRendering + ShaderWriteBarrier). Reproduce en orden dentro del primario; `antes`
  por llamada (notas trad1); tras la parte: purga de estado dinamico (mt/purgaDinamico.h) + caches de emision invalidadas.
- `TableDraw` -> `TableDrawT<Pol>` (local/table-xpr.inc). Serie: el cuerpo de antes (if constexpr; WeaveMt0Check OK con
  la firma como sustituida). Unica diferencia en la serie: TableSet mira `m_weave_grab` (nulo) al empezar.
  Worker: huecos por motivo (Mt::Aparte::g_huecos): modos de medida/verificacion/captura y frame generation, set no creado
  o sin la prueba de la serie de este fotograma (TableSetWeave), TableBlocksT<Worker>, ObtainBuffer de indices/argumentos
  (el `held` del worker es suyo y vacio: HOY toda draw indexada o indirecta es hueco), PrepareBda (memoria global).
  TableDrawWeave numera la llamada (notas trad1 de B2) y deshace ordenes y notas en un hueco.
- Salto (graphicsRun.cpp, FotoMtWeaveSalta): ParteHecha publicada por foto de inicio (FotoMtWeavePublica); la serie la
  valida en orden (`valida`, del bucle de parcelas), la reproduce (WeaveReproduce, con AplicaTrad1Llamada como `antes`) y
  salta [i, L] ENTERA: registros de la foto L, SGPR de instancia y fin de run de la draw L (como tej-cose), cuentas, cursor
  tras L. Las marcas de adjuntos de la ultima son sus acciones. Parte cortada: la serie sigue en esa draw por MT=0.
  Linea [mt-weave-b3].
- tests/GrabacionAparteSim.cpp (misma funcion de draw para Serie/Worker, W hilos reales, huecos 0,5 %, cortes por nota 1/10
  partes): 6 x 3 M draws, 0 diferencias orden a orden y 0 en GPU por draw. Controles 1 orden reordenada, 2 sin purgar,
  3 accion de adjuntos de la ultima perdida: DETECTADOS. TSan 0. La simulacion encontro que diferir los adjuntos a la
  ultima draw rompe las partes cortadas: por eso Comienza va en CADA draw.
- PENDIENTE (no hecho aqui): el bucle de parcelas de B2 llama a WeaveTablaDraw (solo bloques); para que haya partes que
  saltar tiene que llamar a TableDrawWeave (con pair/variant/draw_state y una vista de CommandBuffer del worker) y publicar
  ParteHecha. Sin eso el enganche no se activa (0 partes; MT=0 y KYTY_MT=1 iguales que antes).

- (3.a tanda) Lecturas concurrentes del worker, una por una:
  * Cada draw del worker va dentro de su seccion Safepoint::Ebr (WeaveKyty, lector 1+i; parada pedida -> hueco Parada)
    y de una BcMh::ReadSection: la serie no destruye ningun Buffer que el worker pueda ver (EraseRetired lo difiere).
    Sin KYTY_MT=1 (sin esa EBR) el weave no arranca y el log lo dice.
  * Cache de texturas (HasImageStartingAt, InvalidateMemoryFromGPU): el worker no la lee; V# con formato = hueco "Imagen".
  * KYTY_ASYNC_COMPUTE (GetBufferIfLive escribe lane_marks) y policy1 split (PolicyBeforeUse escribe): hueco "Concurrente".
  * Catalogo: CatalogRead compartido del worker contra el CatalogWrite exclusivo de la serie (ya existia).
  * Epocas de regiones/registro, RegistrationEpoch, StartEpoch: atomicas. Tabla trad1 de la serie: lectura relajada de
    campos de 8 B; una lectura rota no puede pasar la validacion en orden (compara todos los campos), pero formalmente
    es una carrera con las escrituras normales de la serie (no se cambiaron para no tocar MT=0).
  * WeaveKyty::ParaWorkers / SigueWorkers (<= 40 us) para la escritura estructural que lo necesite; hoy ninguna de la
    serie lo necesita por lo anterior.
- Hecho anota tambien las paginas del IB (Decodifica del paquete: indice directo = cuenta x tamano; indirecto = el IB
  entero) y de los argumentos indirectos (20 B). Los VB de las draws de tabla son V# (ya en m_weave_usos).
- tests/WeaveEbrSim.cpp: cache modelada (tabla de nodos reescritos y retirados; rehecha EN SU SITIO bajo Para), W 2/4,
  3 M operaciones: 0 lecturas de liberados, 0 incoherentes, espera de la serie <= 49,6 us (< 50). Control 1 (worker sin
  seccion EBR): 35 528 lecturas de liberados, DETECTADO. Control 2 (serie sin Para): 33 888, DETECTADO. TSan 0 avisos.

## 46. (16/12, int-weave2-b3) Circuito cerrado: lector -> worker (TableDrawWeave) -> salto de la serie

- Lector (graphicsRun.cpp FotoMtWeaveDrawW + WeaveKyty::LectorDraw): por draw copia el estado ENTERO (HW::Context,
  UserConfig, Shader) y la draw decodificada con las condiciones de TryNativeDirectDraw (DRAW_INDEX_2 / OFFSET_2),
  TryNativeXprDraws (DRAW_INDEX_INDIRECT) y TryNativeMultiDraw (MULTI con cuenta en el paquete); decal u otra forma: hueco.
- Worker (weaveKyty.cpp Hace): dentro de Ebr::Entra/Sale y BcMh::ReadSection, su vista CommandBuffer::WeaveVista (handle
  marcador) con los registros de la foto; WeaveDrawTry calcula la clave de estado entera y llama a TableTry (Role != 0,
  catalogo compartido) que lleva a TableDrawWeave. Tramos = llamadas seguidas sin hueco (RenderTramo).
- Indices y argumentos (WeaveObtiene): GPU -> hueco; limpios -> LookupBufferMh (sellos por pagina, indice MH con KYTY_MT=1);
  CPU (<= 64 KiB) -> copia al anillo del worker con epoca de CPU y de observacion antes y despues (copiaT).
- Prueba en orden (WeaveAplica): por llamada Accion::Prueba = epoca de registro de buferes + epoca de observacion + tick
  del envio iguales; por rango leido Accion::Rango = epoca de CPU igual y sin escritura de la GPU. Rangos de V# sucios solo
  si el worker los copio con esa epoca ANTES de la copia (TableBlocksT anota m_weave_copias); las palabras de la evaluacion
  de la tabla (runs de TrustedDepth::t_capture) se vuelven a leer DESPUES de leer su epoca y se comparan con el bloque.
- Serie: RenderConsume(true); en cada draw suelta las parcelas ya pasadas y, si un tramo empieza ahi, lo valida,
  reproduce (AplicaTrad1Llamada como `antes`) y salta entero. Linea [mt-weave] B3: % de draws reproducidas desde worker
  y huecos por motivo (forma, store, adjuntos, set, bloques, indices/argumentos, memoria GPU, sucio sin copia, epoca...).
- Riesgos que quedan sin prueba en el juego: TableEvaluate se ejecuta por primera vez con Role != 0 sin Spec; si una
  parte se reproduce en otro tick que el del worker se corta (Prueba), lo que puede bajar la cobertura.
- (4.a tanda) Carrera trad1 cerrada: las escrituras de la serie a TableXpr::Trad1Range van por atomic_ref relajado
  (TableXpr::T1St / Trad1Store, campo a campo, la direccion la ultima; lineas [MT-WEAVE]) y las lecturas del worker
  tambien (Trad1Peek / Trad1Dif::LeeEntrada). En x86 es el mismo mov: MT=0 igual. WeaveMt0Check acepta exactamente
  esas lineas sustituidas (lista `sustituidas`); su control sigue detectando una linea sin marca.
- (int-tramos 3) Coste por segmento: [mt-serie] "POR SEGMENTO" (prevalidar, IgualEntre, EjecutaEnFlujo, purga, en us).
  IgualEntre sin volver a buscar cada tabla: 445 -> 64 ns por segmento de 4 draws; Copia::Igual de la serie con pista
  (las tablas van en orden: sin busqueda binaria por paquete). Purga con centinelas: 17 vkCmdSet* (antes 26); booleanos
  y comparacion siguen con dos sets. tests/CosteSegmentoBench.cpp; TramoLargoSim controles 6 (un solo set en booleanos)
  y 7 (sin centinelas) detectados. EmpalmeSim "desde T" 0-6 % igual con 17311ad65 y 75efa6ac3 (ruido de tiempos; sin
  Pasa, m_etiqueta = 0 y Sigue es el de antes).
- (segunda tanda) Mas datos del codigo: los conjuntos de la ruta de tabla SI publican texturas al crearse (TableResolveSet ->
  PrepareBindingsInto -> ResolveTexture), por eso "textura sin publicar" bajo a 6,4 %. Los buferes que la CPU escribe cada
  fotograma NO se suben al bufer del juego: la ruta de tabla los copia a su anillo (RingCopy). Sus paginas siguen sucias y
  LookupBufferMh las rechaza CON RAZON: publicar o sellar esos ids daria bytes viejos. Dos arreglos:
- **Arreglo 2 (enganchado, solo KYTY_MT=1; KYTY_MT_SELLO_PAGINA=0 lo quita): sello §13 por pagina.** `local/mh-gen-pagina.h`:
  generacion por pagina de 4 KiB que se mueve JUSTO ANTES de cada `m_cpu_epoch.fetch_add` de RegionManager, solo en las
  paginas del cambio (13 sitios con rango o bits; NoteHostWrite con su rango desde MemoryTracker). MhRegionEpoch/MhCertify
  devuelven el valor de las 4 paginas de 16 KiB (todo<<40 + suma: monotono). Antes, una escritura de la CPU en cualquier
  sitio de la region (4 MiB) anulaba el sello de sus 256 paginas. La seguridad no depende del sello: M valida bajo el cerrojo
  (MhCleanProtected + sello igual), como antes; el sello solo decide cuantas aciertan en T.
  `tests/GenPaginaSim.cpp` (2 CPU + 2 T + render, subidas a bufer y a imagen): 4 x 1 M iteraciones, 0 fallos (hasta 39 M
  validaciones M); aciertos T por pagina 12-20 % frente a 0,1-3 % por region con la misma carga. Controles (M solo con el
  sello): 1 sin recalcular el valor -> 5,3 M fallos; 2 una falta sin mover su pagina -> 1,8 M fallos; 3 todo bien -> 0.
  TSan (g++): 0 avisos.
- **Arreglo 1 (nucleo + simulacion; SIN enganchar): copia propia de T** (`mt/copiaT.h`). T copia el rango escrito por la CPU a
  su anillo con la prueba (epoca de observacion == la del ENVIO + epocas/generaciones de las paginas, leidas antes y
  despues); la serie valida en orden (mismas epocas y mismo envio); el anillo solo reutiliza memoria de envios terminados.
  `tests/CopiaTSim.cpp`: juego adversario (reescribe tras mover la observacion, faltas que mueven la region) 3 x 1,28 M
  draws y fiel 3,2 M + 3,2 M (anillo pequeno): 0 fallos serie y GPU; fiel: 100 % / 64 % copiadas sin corte (anillo de
  40 KB). Controles: 1 sin la observacion -> 17 011 fallos; 2 reusar el anillo antes de acabar el envio -> 5 864 (TSan:
  aviso); 3 copia corta -> 911. TSan base: 0 avisos. Sin la comprobacion de la observacion DEL ENVIO la copia salia del
  envio siguiente (58 178 fallos en la primera version: lo cazo la simulacion).
  Falta engancharlo (fuera de la zona de este agente): el acierto-copia en Sondeo/GrabacionKyty (VB/IB/V# desde el
  anillo del hilo: Hilo::Sube ya existe con valla) y la validacion en Prevalida/EjecutaSegmento (zona de int-tramos), mas
  IsRegionGpuModified del rango bajo el cerrojo en la serie.
- Validacion: CachetMt0Check (nuevo: regionManager.h, memoryTracker.*, bufferCache.*, descriptors.cpp, render.h,
  graphicsRun.cpp, extractorKyty.cpp), FotoMt0Check 1932a3a11 y EjecutaMt0Check 01956ca22 OK; clang y -fms de
  memoryTracker.cpp y bufferCache.cpp: mismos errores que 17311ad65. CacheTSim y SafepointSim OK.
- (tercera tanda, sobre 75efa6ac3) **Arreglo 1 ENGANCHADO** (solo KYTY_MT=1): `mt/copiaKyty.h` (envoltura Kyty de
  CopiaT::HazConPrueba / ValidaCopias, que es el codigo que corre). Sondeo (sondeoKyty.h): un bufer que falla por pagina sin
  bufer / no cubre / paginas sucias, <= 32 KiB y sin falta de lectura (Memory::ReadFaults) es acierto-COPIA (MhHit::copia).
  GrabaUltimaDeFoto: VB/IB copia al anillo del Hilo (Hilo::Sube: valla del envio) y grabacionKyty.cpp los liga desde ahi;
  los V# pequenos (BindingsT::Pendiente, antes corte "d5 pendiente") se copian igual y el V# apunta a la copia; un V# sucio
  que no va por el anillo corta. Lo copiado sale de DatosDraw::rangos y va a ExtraKyty::copias con su prueba.
  Serie: UNA linea en FotoMtSegKyty::Prevalida -> CopiaKyty::Valida (observacion del hilo de render == la de la pasada,
  FijaObservacion al lanzarla; generaciones de las paginas de 16 KiB iguales; IsRegionGpuModified falso); si no, motivo Bufer
  (segmento a la serie). La serie sigue haciendo MaterializaDraw en su sitio (sube al bufer del juego como siempre).
  Log [mt-3a]: "COPIAS DE T (arreglo 1)": aciertos-copia, copiadas (MB), fallidas, validadas, invalidas (epoca), escritas por
  la GPU. Con el verificador de EJECUTA encendido, las draws con VB/IB copiados dan diferencia de firma (otro VkBuffer): esperado.
  `tests/CopiaKytySim.cpp` (el codigo real HazConPrueba/ValidaCopias; oraculo = lo que la serie leeria en su sitio; puntos de
  observacion a mitad de DCB, escrituras de la GPU, juego que reescribe tras observar con y sin falta): 4 x 1,2 M draws,
  0 fallos serie y GPU. Controles: 1 sin observacion -> 1 890; 2 anillo reutilizado -> 4 731/4 970; 3 copia corta ->
  23 274; 4 sin mirar la GPU -> 7 923. TSan (g++): 0 avisos. Checks: CachetMt0Check 75efa6ac3 (ahora tambien
  grabacionKyty.cpp y extractorKyty.h), FotoMt0Check, EjecutaMt0Check OK; clang y -fms de graphicsRun, extractorKyty,
  grabacionKyty, bufferCache: mismos errores que 75efa6ac3.

## 47. (16/12, rama int-compila1-fix) El weave cerraba el juego en la carga (902789ec9) y manejador SEH del weave

- Causa: `WeaveKyty::Arranca` crea el `RenderExecutor` de cada worker y solo le da su anillo (`WeaveHazWorker`). Su cache de
  emision (`m_native_xpr`) la crea solo `NativeXprState()`, que llama el camino normal de la serie y nunca el worker. En la
  primera parcela (la primera draw de la pantalla de carga), `Ejecutor::Hace` llama `WeaveEmpiezaTramo` ->
  `m_native_xpr->emit = {}` (local/table-xpr.inc) con el puntero NULO; `WeaveDrawTry` (`*m_native_xpr`) y `TableTry`
  (`auto& cache = *m_native_xpr`) igual. Acceso nulo en un hilo Kyty.Weave<i>: el manejador del emulador
  (KytyExceptionHandler) lo trata como fallo del anfitrion y cierra. Los tests del weave usan executores modelo: no lo veian.
- Arreglo: `WeaveHazWorker` crea tambien la cache de emision y la tabla (`NativeXprState()`, `OwnTable()`), en el hilo de
  render; `Arranca` comprueba `WeaveListo()`. `WeaveEmpiezaTramo` y `WeaveDrawTry` no desreferencian si fuera nulo (hueco).
- Manejador: `mt/weaveSeh.{h,cpp}` (Windows: `__try/__except`; sin Windows, llamada normal). La draw del worker (seccion EBR,
  ReadSection, catalogo, TableTry...) y la lectura de la draw del lector (FotoMtWeaveDrawW + LectorDraw) van protegidas. Los
  fallos de la memoria del juego los siguen resolviendo antes los manejadores de siempre; lo que KytyExceptionHandler iba a
  informar y cerrar lo deja pasar si el hilo esta dentro (`Common::HostException::t_seh_propio`). Tras la excepcion: linea
  `[mt-weave] EXCEPCION en Kyty.Weave<i> (worker i): <tipo>, codigo 0x..., en 0x... = <modulo>+0x... (base 0x..., para el
  .map)[, escritura en 0x...]; parcela s, draw k -> la hace la serie; weave APAGADO (el juego sigue)`; las secciones del hilo
  que sus destructores no soltaron se sueltan (`BcMh::SueltaSeccionesDeEsteHilo`, `BrLock::SueltaLecturaDeEsteHilo` del
  catalogo, `Ebr::Sale`); la parcela sin tramos (la serie hace todas sus draws); `Reparto::Termina` (los workers salen).
- Prueba: `tests/WeaveArranqueSim.cpp`: 4 workers reales sobre Reparto<1024,16>, lector y render en hilos, DCBs de la carga
  (vacias, solo compute, flips sin draws) y de juego; executor modelo con el contrato de RenderExecutor (cache de emision solo
  por NativeXprState); BcMh::ReadSection, BrLock y Ebr reales; excepcion = SIGSEGV real recogido sin deshacer la pila.

## 48. (16/12, rama int-weave-fix2) El weave bloqueaba el juego (103716-510); 0 % del worker; coste en la serie

- **Causa del bloqueo** (blackbox STALL #1): Kyty.Weave1/2 dentro de una falta (KiUserExceptionDispatcher -> manejador ->
  WaitOnAddress), Kyty.Weave3/4 y Kyty.Gpu girando (NtDelayExecution/yield, 1 s de CPU por segundo). El worker no es hilo
  "traductor": `TryReadGpuCleanBackingOnWatchedPage` da false y `NativeXprReadGuestWord` (local/native-xpr.inc) hace memcpy de
  una palabra de la tabla en una pagina VIGILADA (escrita por la GPU, protegida). La falta -> `HandleGpuFault` -> lectura de
  vuelta que espera a la GPU/al render. El worker tenia el catalogo en lectura (TableTry: `CatalogRead`, BrLock); el render
  esperaba ese catalogo para escribir (`CatalogWrite` -> `BrLock::lock`, sin tope) y los otros workers al escritor
  (`lock_shared`). Ciclo: worker -> render -> worker. 0 flips/s sin excepcion.
- Arreglos (todo tras KYTY_MT_WEAVE=1; apagado = igual): `mt/weaveHilo.h` (t_worker, t_vigiladas): un worker no lee una pagina
  vigilada (`Memory::ReadFaults`): la palabra se rechaza y TableDrawWeave deja la draw como hueco (HGpu). runtimeLinker.cpp:
  un hilo del weave dentro de su __try (t_seh_propio) NO resuelve faltas de memoria (la recoge su __except: weave apagado, el
  juego sigue). `TejLinea::g_aviso_espera`: el render esperando el catalogo >= 50 us se cuenta; >= 1 ms (worker atascado o
  expropiado) apaga el weave. El lector: la copia de la DCB sin paginas vigiladas, con SEH y abortable
  (`Copia::Toma(..., abortar)`); la serie ya no espera sin tope a la copia: tablas indirectas antes de la copia se guardan
  (`FotoMtTablaPendiente`) y se comparan despues con `Copia::IgualCon` (antes de usar nada de los workers; sin copia aun, no
  usa nada); etiqueta/fin de DCB: <= 50 us y despues aborta. El weave ahora respeta `g_rep_tabla_mal` (antes no lo miraba).
- **0 % del worker**: (1) "obtener (estructural)" 194 265: la tabla del worker es SUYA y empieza vacia; su `held` por V# solo
  se llenaba con ObtainBuffer: todo V# de solo lectura no sucio era hueco. Ahora `mt/tablaLimpio.h` `Resuelve` (LookupBufferMh:
  indice MH + sellos §13, epocas antes) y la serie valida en orden `Accion::Bufer` (FindBuffer de ahora = misma direccion:
  `ValidaBufer`) y `Accion::Rango` (`ValidaRango`). La simulacion encontro que el registro igual (`Accion::Prueba`) NO basta:
  ChangeRegister sube la epoca antes de escribir el indice (control sin-bufer: 17 errores); por eso `Bufer` tambien para el IB
  de `WeaveObtiene`. (2) "adjuntos" 89 953: el worker exigia `targets_checked` de la epoca de ahora, que la serie pone al
  dibujar (el worker va por delante): ahora `Accion::Adjuntos` hace `NativeXprTargetsCurrent` en orden. (3) "formateado"
  52 049 (V# con formato: cache de texturas) y "store" 14 430 / "set" 4 696 (los crea la serie): siguen huecos.
- **Coste en la serie** sin ejecutar nada: espera a la copia del lector 0,848 ms/fot (ahora sin espera salvo etiquetas, <= 50 us),
  EMPALME de los hilos T 0,251 ms/fot (con el weave los T no graban: su trabajo no se usaba), recorrido de la DCB original en
  el lector (redundante con la copia: todas las tablas son instantaneas). Linea nueva `[mt-weave] fix2 COSTE DEL WEAVE EN LA
  SERIE` (consulta de parcelas y reproducir, muestreado) y en la linea B2: V# limpios por el indice MH, adjuntos diferidos,
  draws con pagina vigilada, esperas de la serie al catalogo >= 50 us y atascos.
- Pruebas: tests/TablaLimpioSim.cpp (el codigo real de tablaLimpio.h; indice MH, EBR y sellos reales; juego, render y W workers
  en hilos): 3 x 1 M ops, 0 errores; controles sin-rango (1541), sin-bufer (17), sin-sellos-ni-pendientes (4511) detectados;
  TSan 0. tests/WeaveBloqueoSim.cpp: bloqueo (SIGSEGV real + siglongjmp como SEH; BrLock, ReadSection, Ebr reales): con el
  arreglo 0 bloqueos (faltas de carrera recogidas 217-323, weave apagado y vuelto a encender), control sin-arreglo: BLOQUEO;
  atasco (aviso >= 1 ms apaga el weave; control sin-aviso: 10 876 esperas largas); copia (Toma abortable: espera p50 51 us;
  control sin-abortar p50 714 us; IgualCon == Igual en 2 400 tablas, control detectado). TSan 0 (bloqueo sin mprotect).
  WeaveMt0Check 902489501, FotoMt0Check 1932a3a11, EjecutaMt0Check 01956ca22 OK; clang y -fms (con
  KYTY_LOCAL_VULKAN_RECORDING) de renderDraw/graphicsRun/weaveKyty/runtimeLinker: mismos errores que d3e5e08fb.
