# Kyty base multihilo: diseño mínimo (arquitectura + fases)

Rama `kyty-base-multihilo`, sale de `tj/tirones-gpu` (87c23c4df). Estado: **solo diseño**. Ninguna fase de código está
hecha todavía. El motivo está en §5.

## 1. Arquitectura (nativa de base, sin un camino aparte de un solo hilo)

- El **hilo de render pasa a ser un orquestador**: recibe los envíos (DCB/ACB) **ya enviados**, los parte, reparte el
  trabajo a N traductores (N≥1; N=1 es el mismo camino, no un modo) y ejecuta la **unión en orden**.
- Cada traductor graba en su propio `VkCommandBuffer` **secundario** (pool por hilo). El orquestador los ejecuta en el
  orden del juego dentro del primario (`vkCmdExecuteCommands`).
- **Sin especulación ni revalidación**: solo se traduce lo enviado. Un trozo empieza cuando su estado de entrada es
  conocido (§2) y sus dependencias de memoria están resueltas (§1.1).

### 1.1 Qué garantiza el PS5 y qué no

- **Lo garantizado:** la DCB enviada es inmutable hasta que la GPU la consume (el juego la reconstruye con memoria nueva
  en cada fotograma, según Ghidra de Demon's Souls). Los paquetes y el estado de registros de la DCB son, por tanto,
  datos estables.
- **No garantizado: los datos a los que apuntan**, sobre todo:
  - **Constantes del anillo.** El juego las reescribe ~100 µs después, sin etiqueta. En PS5 son correctas porque la GPU
    ya las ha leído. Aquí la copia (`TableXpr::RingCopy`, `src/local/table-xpr.inc`) tiene que hacerse lo antes posible
    tras el envío. Un traductor paralelo copia **antes** que el serie, lo que es más seguro, pero no hay garantía formal:
    hay una ventana de carrera con el juego, igual que hoy.
  - **Etiquetas y WAIT_REG_MEM.** El emulador escribe las etiquetas al traducir (`CommandProcessor::WriteData`,
    `CommandProcessor::WaitRegMem`, `graphicsRun.cpp:2040/1895`; `PageManager::DeferLabelBehindProtection`). La
    escritura de una etiqueta es un efecto y va a la unión serial. Un WAIT_REG_MEM sobre memoria que escribe la CPU corta
    el trozo: lo de detrás no se traduce hasta que se cumpla.
  - **Compute→draw en el mismo fotograma.** Si el draw lee lo que escribe un dispatch anterior, el dato no existe en RAM
    al traducir (es de la GPU). La partición debe cortar ahí, o el draw debe leerlo por la GPU (BDA) y no por una copia.

## 2. Partición

1. **Por DCB o pase** (Fase 1): unidades sin dependencias de memoria entre sí.
2. **Por rango de draws** (Fase 2): instantáneas de registros en las fronteras. Se obtienen con el **pase de estado**
   que ya existe (`CommandProcessor::SetStateOnly` y `StatePassRuns`, `graphicsRun.cpp:801`): un escaneo ligero de
   SET_* sin traducir los draws. Su coste está dentro del 9 % de "PM4 + observadores" de `general.md`.
3. **Secundarios por hilo** y ejecución en orden (ver §1).

## 3. Estado compartido hoy y cómo tratarlo

| Estado | Dónde | Propuesta |
|---|---|---|
| Buffer cache | `BufferCache::ObtainBuffer` (`bufferCache.cpp:6407`) | lectura concurrente; altas y bajas en la materialización serial |
| Texture cache | `TextureCache::Upload*/Download*` (`textureCache.cpp`) | igual; uploads como efecto ordenado |
| Pipeline cache | `PipelineCache::GetGraphicsPrograms` (`pipelineCache.cpp:5991`) | lectura sin cerrojo; un fallo se encola a la unión |
| Anillo de subida | `StreamBuffer` (`cache/streamBuffer.h`) | un subanillo por hilo, reservado por el orquestador |
| Catálogos de tabla | `RenderExecutor::ReadCatalogOf` (`render.h:566`) | copia de solo lectura por fotograma |
| Protección de páginas | `pageManager.cpp`, `FaultManager` | solo en la unión; los traductores no hacen `mprotect` |
| Etiquetas | `WriteData` y `ReleaseMem` | efecto diferido a la unión |

**Medido** (`RENDER-SPLIT-NOTES.md`): el mutex de la caché de programas costaba ~1,5 ms por fotograma en contención, y
con un spinlock la cifra de fps no cambió. Solo el 25-30 % del trabajo es privado del hilo (`general.md`).

## 4. Orden de efectos en la unión

Por cada trozo, en orden del juego:
1. uploads y transiciones previas;
2. barreras;
3. secundario;
4. readbacks;
5. etiquetas y escrituras de memoria;
6. señales.

Es el mismo orden que ya usa el commit del modo 4 (`Speculation::CommitReady`, en `speculation.h`).

## 5. Riesgos y veredicto con los datos que ya hay

- **Medido** en `docs/PLAN-NATIVO-MT.md`: los trabajadores del modo 4 gastaban **39-43 ms de CPU** para traducir lo que
  el hilo serie hace en ~15-17 ms, unas **2,5 veces el coste serie**. El commit costaba 4,8-5,0 ms en el render y las
  pérdidas 3,0-3,5 ms.
- **Medido** en `RENDER-SPLIT-NOTES.md`: separar el render ahorraba 1-1,8 ms de CPU, pero el tiempo de pared de la
  ventana no cambiaba (27,56 frente a 27,57 ms). Sensibilidad del fotograma al render: ~0,7.
- **Medido** en `general.md`: la traducción espera sobre todo a la memoria. Varios núcleos sí dan más fallos de caché
  en paralelo (MLP), pero el prefetch desde otro núcleo no llena la L2 de este.
- **Conclusión:** sin especulación, la parte paralelizable es como mucho el 25-30 % privado. Ley de Amdahl con 15 ms de
  render y el 30 % repartido en 4 hilos: **−3,4 ms** de techo teórico de CPU, antes de pagar unión y contención. Con el
  coste de unión medido en el modo 4 (≥3-5 ms), **la ganancia neta esperada va de −1 a +1 ms**. No se puede justificar
  una ganancia positiva con los datos actuales.

### Medida de Fase 0 que lo decide

Con `KYTY_TECHO=1` (render-desglose, `src/local/render-desglose.h`): la fracción del tiempo por draw que es
`YEval + YRead + YGather` (lectura pura de memoria del juego y cálculo) frente a `YBegin + YDynamic + YBinds + YDraw` y
las búsquedas en cachés.

- **Criterio de corte:** si la parte pura es menos del 50 % del render, el diseño no compensa y se abandona. Los datos
  actuales (25-30 %) apuntan a ese caso.
- **Si pasa:** se hace la Fase 1.

## 6. Fases (cada una con verificador a 0 diferencias, `KYTY_MT_VERIFICA=1`)

- **F0:** medir (§5).
- **F1:** núcleo con N hilos solo para ACB y pases sin dependencias. Los 3,9-5,4 ms de ACB en serie son el candidato
  más claro (`PLAN-NATIVO-MT.md`). Corte: el render baja ≥1 ms sin subir el p99.
- **F2:** rangos de draws con instantáneas del pase de estado.
- **F3:** sustituir el hilo único: borrar los modos 1, 3 y 4 de `speculation.cpp` y quedarse en N≥1.
- **Pruebas:** Demon's Souls (Boletaria 1-1, quieto), Wolverine (modo Rendimiento, escena fija) y GT7.

### Migración

- **Se reaprovecha:** el pase de estado, la secuencia de commit en orden y el verificador del modo 4.
- **Se reescribe:** la propiedad de las cachés (§3) y el anillo por hilo.
- **Los ports no se rompen:** sus ganchos se ejecutan en la unión serial.

## 7. Copias únicas (RAM/VRAM)

| Copia hoy | ¿Eliminable? | Por qué |
|---|---|---|
| Anillo de constantes (~2,4K copias, ~10 MB, ~1 ms por fotograma) | **No** | El juego reescribe sin etiqueta a los ~100 µs, así que hay que congelar el dato. Leer del anillo en VRAM o de espejos del host está **medido** en `general.md`: −3,3 %, −0,85 %, GPU de 0,84 a 2,56 ms y fallos |
| Búferes del juego con `VK_EXT_external_memory_host` | **Sí, ya en parte** (`FrameNativo2Import`, `bufferCache.cpp:2394`) | Ojo: NVIDIA rechaza las páginas READONLY. Hace falta la alineación `minImportedHostPointerAlignment`. Vale en las tres marcas si la extensión existe; si no, se mantiene la copia |
| Texturas (detile a VRAM) | **No** | El formato en mosaico del PS5 exige una conversión. Ya se suben solo los mips de la vista |
| Readbacks | **No** de base | Los datos son de la GPU y la CPU del juego los lee. Ya van en una cola de transferencia |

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

## 10. Modelo «como un juego de PC»

| Principio de PC | En este emulador | Estado |
|---|---|---|
| Grabación en varios hilos, envío en orden | Orquestador §9: secundarios por hilo y unión en orden | F1 hecha en genérico; falta conectar el backend |
| Una sola copia por recurso (estáticos en VRAM) | Texturas y búferes estáticos: una copia en VRAM; se libera la de staging | kyty-mh-copias / texturas |
| Recursos dinámicos en host-visible / ReBAR | Búferes del juego importados (`VK_EXT_external_memory_host`, `FrameNativo2Import`) cuando la GPU no los necesita congelados | parcial; depende del driver |
| Subidas solo si cambia algo | Ya es así: protección de página como señal de escritura y subida solo de los rangos sucios | hecho |
| No revalidar el fotograma | El orquestador no revalida: corta ante un fallo y materializa | hecho (F1) |

**Constantes reescritas sin etiqueta.** Un juego de PC escribe cada fotograma en un búfer dinámico con N copias en
vuelo. Aquí no podemos hacer que el juego escriba ahí: escribe en su propia memoria y la reescribe a los ~100 µs,
antes de que la GPU del PC llegue a ejecutar ese draw. Por eso el anillo de constantes (`RingCopy`, ~10 MB y ~1 ms por
fotograma) **es** ese búfer dinámico de N copias en vuelo: una por fotograma en vuelo, en memoria host-visible, que
es lo mismo que hace un motor de PC.

No es una copia evitable:
- Leer directamente de la memoria del juego daría datos ya reescritos, es decir, parpadeos.
- Ponerlo en VRAM o ReBAR está medido peor en `general.md`: −3,3 % y GPU de 0,84 a 2,56 ms.

Lo que sí cumple el modelo:
- un subanillo por hilo de traducción;
- sin espejos ni dobles copias;
- liberación por fence de fotograma.
