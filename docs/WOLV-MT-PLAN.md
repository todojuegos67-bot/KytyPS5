# Wolverine: emulador multihilo propio (KYTY_MT) — plan

Rama `wolv-mt` (desde `wolv-base-v2` 285853eb). Se reutiliza la traducción PM4 paralela del port de
Demon's Souls (rama `tj/tirones-gpu`, cabeza f7bd7154; diseño en `docs/PARALLEL-TRANSLATION.md` y
`docs/PLAN-NATIVO-MT.md` de esa rama). Las dos ramas NO comparten historia (no hay merge-base): todo se
porta a mano, pieza a pieza, cada una detrás de su interruptor y apagada por defecto. Código GPL, se
conservan los avisos.

## 0. Lo que enseñó Demon's Souls (datos de su doc, no de Wolverine)

- Granularidad buena = un DCB entero (o un bloque de 128 draws), no un draw: el reparto por draw de
  sept. (0,3–1 µs de traspaso por 1–5 µs de trabajo) perdía.
- 1 trabajador nunca gana (misma traducción + coste de entrega): la ganancia sale de N trabajadores.
- El estado de entrada de cada DCB no se puede adivinar (4 % de aciertos): hace falta el "state pass"
  (un hilo que sólo aplica los paquetes que cambian estado y da a cada DCB su estado exacto de entrada).
- Lo que mató el modo 4 en DS: (1) preparación de recursos (subidas, BDA, estado de imagen, LRU) hecha
  en el hilo GPU al entregar; (2) "huecos" (dispatch rechazados, targets borrados, set validation);
  (3) contabilidad por segmento. Resultado DS: -15 % con 8 trabajadores. Wolverine debe empezar por
  arreglar (1) desde el diseño, no al final.
- Errores reales encontrados con 8 hilos (todos a evitar desde el principio): descriptor sets escritos
  vía flujo diferido y ligados antes; transición omitida con estado por subrecurso; reciclaje de
  resultados (R.previous = R); roles de "prueba" compartidos entre trabajadores; marcas GPU de una
  especulación que no llegaban al registro de la otra (crash 0x9a44c8, f7bd7154).

## 1. Mapa de componentes DS → Wolverine

| Componente DS (f7bd7154) | Contraparte en Wolverine (wolv-base-v2) | Diferencia que importa |
|---|---|---|
| `CommandScheduler` (commandScheduler.cpp/.h): un búfer abierto `m_command`, `Recorder` por hilo, `SubmitRecorded`, `PendingTick`, carry corte-lote | `src/graphics/host_gpu/renderer/commandScheduler.cpp/.h`: un búfer abierto, **hilo de grabación propio** (`EnableRecordingThread`, lambdas en chunks de 256 KiB, `Record/Stash/DrainRecording`), hilo de cola (`EnableAsyncSubmit`), temporizador GPU por búfer | En Wolverine el productor no graba Vulkan: encola lambdas. Un grabador de trabajador debe grabar **directo** (no por ese hilo) y su entrega debe ir **por el mismo camino** que `Submit` para que los ticks salgan en orden. Hecho en fase 1. |
| `vulkan-recording.cpp/.h` + `LocalVulkanRecording` (flujos por productor, `own_thread`) | El hilo de grabación de arriba (patrón IDXTRI d9958e28) | No se porta: Wolverine ya tiene su flujo; los grabadores de trabajador lo evitan. |
| `speculation.cpp/.h`, `speculation-state.h` (State, diario de escrituras CP, huecos, EffectsLog, Result, Translator, EBR) | No existe. Lo más cercano: `drawPipe.cpp/.h` (KYTY_DRAW_PIPE: etapa A decodifica, etapa B dibuja en orden con copia de registros) y el hilo async-compute (KYTY_ASYNC_THREAD, `QueueDispatchDirect`, `CommitQueuedDispatches` bajo el mutex) | Fase 2–3. El "Packet" de drawPipe (copia de HW::Context/UserConfig + programas preparados) es la base natural del estado de entrada por DCB. |
| `par-render.h`, `par2.h`, `corte*.h` (KYTY_CORTE / CORTE_PAR / CORTE_ACB / CORTE_LOTE / PAR2) | Nada. Puntos de enganche: `graphicsRun.cpp` (cola por submission, `IsGpuThread`, roles 0/1), `pm4Handlers.cpp` (WAIT_REG_MEM, RELEASE_MEM, DMA_DATA) | Se portan como política encima de la fase 2, no antes. |
| `GuestGpu::ParPush / Enqueue` (empuje de DCB a trabajadores al llegar el Submit del juego) | `graphicsRun.cpp`: cola de submissions del juego, consumida por el hilo GPU (y el async para cómputo) | Fase 2: enganche en el encolado (el juego ya escribió todo lo de CPU antes del Submit, dato DS §7). |
| BufferCache DS (sin cerrojo, SlotVector→bloques estables, épocas atómicas, `NoteSpeculativeWrite`) | `cache/bufferCache.cpp/.h` (9,5 k líneas): ya tiene varios mutex finos (`m_dirty_ranges_mutex` shared, `m_gpu_write_state_mutex`, `m_snapshot_mutex`, `m_srt_early_mutex`), `UnregisterEpoch`, KYTY_UPLOAD_BATCH, KYTY_UPLOAD_WORKER | Mejor punto de partida que DS. Falta: estructura de slots estable (sin realojar) y retiro diferido por "paquete en curso". |
| TextureCache DS (spinlock + slots sin cerrojo, estado por subrecurso con spinlock por imagen) | `cache/textureCache.cpp/.h`: `TrackingSpinLock m_lock` | Mismo problema que DS: LRU, slots y estado de barrera fuera del cerrojo. Se porta el spinlock por imagen de DS. |
| `RenderContext::GetMutex` (recursivo, global) | `renderContext.h` `Common::Mutex m_mutex`, tomado por GPU y async-compute alrededor del renderer | Igual que DS: es un cerrojo global; los trabajadores NO deben tomarlo (DS lo quitó en M2). |
| Etiquetas / esperas (WAIT_REG_MEM, EOP, `label-pages.h`, `etiq-lote.h`) | `graphicsRun.h` "label writes recorded but not yet visible", `sync.cpp` (`TriggerEopEventAtEndOfPipe` → `DeferPriorityOperation`) | Fase 3: las esperas son huecos/límites de segmento; ninguna espera en un trabajador (refusal). |
| Cómputo asíncrono (KYTY_CORTE_ACB, colas de cómputo en trabajadores) | KYTY_ASYNC_THREAD / KYTY_SYNC_TOGGLE_MODE=async (un hilo CP de cómputo, lane del mismo scheduler) | Wolverine ya tiene el hilo; en fase 4 sus ACB pasan a grabadores (lo que DS hizo tarde y le costó el crash 0x9a44c8). |
| `RenderExecutor` por rol (tablas/XPR, `ResolvePendingTicks`) | `render.h` `RenderExecutor` (descriptors.cpp, bindlessTable.cpp, pipelineCache.cpp) | Wolverine no tiene modo tabla XPR; el ejecutor por trabajador tiene que separar el caché de programas (hay ya un caché de programas por hilo para async). |
| `StreamBuffer::ResolvePendingTicks` | `cache/streamBuffer.cpp` | Fase 2: lo que se cerca con un tick pendiente recibe el real al entregar. |
| `device-fault.h` (VK_EXT_device_fault) | No portado | Fase 2 (diagnóstico de device lost con N hilos, todas las marcas). |

## 2. Orden de trabajo y verificación de cada paso

Regla: cada paso se sube sólo cuando apagado es idéntico al código de antes (mismo camino, revisado
línea a línea) y encendido tiene su propia comprobación en el log. Nada se da por bueno sin 0
diferencias. Todos los fabricantes (sólo Vulkan estándar). No se reduce el RT. Cero parpadeos.

| Fase | Qué | Interruptor | Verificación |
|---|---|---|---|
| **0** | Este plan | – | – |
| **1 (hecha)** | Grabadores por hilo + línea de tiempo de entrega en orden (CommandScheduler) | `KYTY_MT=1` | Autoprueba en el propio juego: línea `[mt]` cada 5 s; deben salir `orden MAL=0`, `redirect MAL=0`, `rechazo MAL=0`, y `submitted` subiendo. Imagen idéntica (el búfer grabado está vacío). |
| 2 | Traducir un DCB completo en un grabador, en el MISMO hilo GPU (sin paralelismo aún): ejecutor/caché por grabador, `ResolvePendingTicks` (stream buffers, retiros diferidos), DeferOperation/DeferRelease por grabador, descriptor sets escritos directo | `KYTY_MT=2` | Modo verificación: el DCB se traduce dos veces (grabador y normal) y se compara la secuencia de comandos Vulkan registrada (hash por comando); `[mt] verify diff=0`. Ventanas A/B en la misma partida (alternar cada N s entre 0 y 2, sitio fijo de medida en Rendimiento) con FPS/frametime por ventana. |
| 3 | State pass + N trabajadores por DCB (luego por bloques de 128 draws), esperas como límite de segmento, registro de efectos global (todas las colas) desde el primer día | `KYTY_MT=3`, `KYTY_MT_THREADS=N` | Igual que 2 + contador de huecos por causa + "otro estado de entrada" = 0. |
| 4 | Preparación de recursos en el trabajador (subidas/BDA/estado de imagen thread-safe) y ACB de cómputo en grabadores | `KYTY_MT=4` | A/B + verify; picos de fotograma no peores (si suben, se descarta). |

## 3. Qué da cada fase

- Fase 1 sola: **0 FPS** (es la base). Con `KYTY_MT=1` sólo añade un vkQueueSubmit vacío cada 64
  flushes del hilo GPU (coste despreciable) para probar la línea de tiempo en el juego real.
- Fase 2: tampoco da FPS (mismo hilo) — da la prueba a 0 diferencias de que un DCB grabado fuera del
  búfer principal es idéntico. Es la condición para la fase 3.
- Fase 3: aquí aparece la ganancia del hilo de render (en DS, con preparación aún en el hilo GPU, se
  perdía un 15 %; por eso la fase 4 va pegada).
- Fase 4: la ganancia real. No hay cifra fiable hasta medir el desglose del hilo de render de
  Wolverine (`KYTY_FPS_LOG`/perfil) — no se inventa.

## 4. Fase 1: lo portado (DS f7bd7154 → wolv-mt)

- `commandScheduler.h/.cpp` DS `Recorder`, `CreateRecorder`, `DestroyRecorder`, `SetThreadRecorder`,
  `ThreadRecorder`, `BeginRecording`, `EndRecording`, `SubmitRecorded`, `DiscardRecorded`, `PendingTick`,
  redirección por `t_recorder` en Begin/Current/Active/CurrentTick/EndRendering, rechazo en
  Submit/Flush/FlushAndWait/Finish/Wait(propio)/DeferOperation/DeferPriorityOperation
  → `src/graphics/host_gpu/renderer/commandScheduler.h/.cpp` de Wolverine.
- Diferencias: sin excepciones (Wolverine compila clang/GCC con `-fno-exceptions`): un rechazo marca
  `Recorder::refused` y la llamada no hace nada; `SubmitRecorded` no usa el carry de corte-lote; entrega
  por el camino de Wolverine (hilo de grabación / hilo de cola / directo); `Threaded()` es falso en un
  hilo con grabador; `Record/RecordRaw/Stash` rechazan ahí; `DeferRelease` (sólo Wolverine) también.
- `render.h`/`context.cpp`: `CommandBuffer::m_direct` (el búfer del grabador siempre graba directo).
- Camino rápido: con `KYTY_MT` apagado no se crea ningún grabador; cada redirección es una lectura de
  un atómico estático a 0 (`s_recorders`) y sigue el camino de siempre.

## 5. Idea del usuario (14/12): DCB paralelos del juego y reutilización

- En PS5 el juego (sistema de jobs de Insomniac, ~7 núcleos) construye sus command buffers en paralelo
  (Ghidra: UpdateBindlessJob 0x3d64b80 lanzado en 0x3f11334, SyncBindlessJob 0x3d651a4). Si cada DCB
  lleva su propio estado (o casi), cada uno se traduce en su propio trabajador con su grabador (fase 1)
  y se entrega en orden: **sin especulación**. Esto cambia la fase 3: el "state pass" sólo hace falta
  para los DCB que hereden estado.
- Reutilización ("lo más parecido a mandarlos directos"): muchos DCB se repiten casi iguales cada
  fotograma. Grabar su traducción Vulkan una vez y reenviarla mientras no cambien ni sus bytes (hash de
  paquetes + IB) ni las versiones de lo que referencian (épocas de buffer/imagen/descriptor, etiquetas,
  memoria leída por SRT); a la mínima diferencia, traducción normal. Va como fase 5, después de la 2
  (necesita la misma comparación a 0 diferencias para validarse).
- **Antes de construir nada, medir** (`KYTY_MT_STATS=1`, `src/libs/agc.cpp`, línea `[mt-dcb]` cada
  segundo, DCB y ACB por separado): envíos por segundo, dwords, IB y draws+dispatch por envío,
  % con CLEAR_STATE en sus primeros 256 dwords (estado propio), % con SET_CONTEXT_REG, y % de envíos
  idénticos byte a byte (nivel superior + IB de un nivel) a uno visto en el último ~1-2 s, con su % de
  dwords. Es la cota superior de lo reutilizable (los recursos no se cuentan aún).
- Decisión con esos datos: estado propio alto → fase 3 directa por DCB; repetidos altos → la
  reutilización tiene sentido; bajos → no se construye.

## 6. Fase 2a (hecha en código, KYTY_MT=2)

- Cada trozo de submission gráfica (`graphicsRun.cpp`, caso Graphics) se graba en el grabador en orden
  del scheduler (`MtBeginInOrder` / `MtEndInOrder`), en el hilo GPU. Antes se envía el búfer propio.
- Un grabador en orden no rechaza nada: Submit/Flush/Wait/Finish envían lo grabado ("split") con el
  siguiente tick y siguen en otro búfer suyo; Defer*/stream buffers/descriptores usan ticks REALES (su
  búfer sale exactamente con CurrentTick()), así que no hay que resolver nada después (eso sólo hará
  falta con trabajadores, fase 3); Record se ejecuta en el acto sobre su búfer; hook before_submit igual.
- No arranca (cuenta `saltadas`) si otro hilo comparte el scheduler: hilo async-compute o KYTY_DRAW_PIPE.
- Comprobación: `[mt] fase2a` cada 5 s: `orden MAL=0` (cada envío recibió el tick con el que se cercó
  todo lo grabado), `rechazos=0`, imagen idéntica. `KYTY_MT_AB=1` alterna 10 s ON / 10 s OFF para comparar
  FPS y parpadeos en la misma partida.
- Sobre "hash por comando, diff=0": traducir el mismo DCB dos veces no es posible sin especulación (la
  traducción escribe memoria del juego y cambia cachés), y el camino directo no pasa por un punto común
  donde enganchar cada vkCmd. La verificación real es: invariantes de orden/ticks + A/B visual. El hash por
  comando llega en la fase 3 con la especulación (DS lo hizo así: verificación en el modo 4).
- Coste esperado ON: algo peor (un envío más por DCB y sin las rutas delta del hilo de grabación);
  no es para jugar, es la prueba de que un DCB grabado fuera del búfer principal es correcto.

## 7. Tramo B1 (hecho en código, KYTY_MT=3)

- `src/common/slotVector.h` (lo usan BufferCache y TextureCache): tabla fija de bloques de 256 ranuras
  que nunca se mueven (antes `std::deque`, cuyo mapa interno se realoja al crecer: buscar desde otro hilo
  mientras el dueño inserta era una carrera). Generación y "viva" atómicas: otro hilo puede buscar
  (`is_allocated`, `try_get`, `[]`) mientras el dueño inserta. Mismos índices, generaciones, orden de la
  lista libre y de ForEach que antes (comprobado con 200.000 operaciones aleatorias contra la versión
  vieja, y el test SlotVectorLifetime sigue valiendo).
- Retiro diferido (sólo KYTY_MT>=3): un hilo que guarde punteros a ranuras "fija" la época
  (`SlotRetire::Pin`); lo borrado se destruye cuando ya no queda ningún fijado anterior. Sin trabajadores
  no hay fijados: se destruye en el acto, igual que siempre.
- Cerrojo: en esta tanda el BufferCache sigue protegido por el cerrojo del renderer
  (`RenderContext::LockRenderer`, ya con sus estadísticas `t_lock_stats`); la contención sólo existe con
  trabajadores (B4), y es entonces cuando se mide y se decide qué partes se separan.
- KYTY_MT=3 hace además lo de KYTY_MT=2 (grabador en orden), y la línea `[mt] fase2a` añade
  `B1 slots retirados / recuperados / pins_llenos`.

## 8. Tramo B2 (hecho en código, KYTY_MT=3)

- Estado de barreras por imagen con su cerrojo (`Image::state_lock`, `Image::StateGuard`): `GetBarriers`
  (redimensiona y vacía `subresource_states`) y las lecturas de `descriptors.cpp` (`StateLayout()`,
  `WholeStateIs()`) lo toman. Sólo con KYTY_MT>=3; apagado no se toca (mismo código, lectura directa).
- LRU diferido: `TextureCache::TouchImage` fuera del hilo GPU (con KYTY_MT>=3) apunta el id en una
  lista; el recolector del hilo GPU la aplica antes de decidir desalojos (`ApplyDeferredTouches`). En el
  hilo GPU, igual que siempre.
- PageWatchers: ya eran seguros para varios hilos (los usan los manejadores de fallos de los hilos del
  juego): tabla de regiones atómica con creación bajo `region_mutex` (`GetOrCreateRegion`) y spinlock
  por región en `UpdateRegionWatchers`. No hace falta cambio.
- Lo que B2 NO resuelve (va con los trabajadores, B4): el orden semántico de transiciones de una misma
  imagen entre DCB traducidos a la vez (DS: suposición de entrada + prólogo de corrección al entregar).
- `[mt]` añade `B2 esperas_cerrojo_imagen` (0 sin trabajadores).

## 9. Tramo B3 (hecho en código, KYTY_MT=3 + KYTY_MT_THREADS=N)

- `renderer/mtWorker.h`: `MtWorker::t_index` (−1 en todo hilo que no sea trabajador de traducción) y
  `Count()` (KYTY_MT_THREADS, 0..16, sólo con KYTY_MT>=3).
- Ejecutor por trabajador: `RenderContext::GetRenderExecutor()` devuelve el del trabajador (creados al
  arrancar, uno por trabajador). Con él van su estado por draw, sus tablas de descriptores y sus cachés de
  enlaces, que hoy cada draw reescribe (lo que DS encontró como "estado compartido escrito por el traductor").
- Caché de programas por trabajador (`PipelineCache::ThreadProgramCache()`), con la caché compartida como
  respaldo, igual que la del hilo async-compute ya existente; usada por GetGraphicsPrograms y GetComputeProgram.
- Sin KYTY_MT_THREADS no se crea nada y todo hilo usa lo de siempre. Sin trabajadores (aún no existen)
  nada usa lo nuevo: B3 sólo deja el sitio hecho.
- Pendiente para B4: la tabla bindless (de RenderContext, compartida), el DescriptorHeap y los pipelines
  (PipelineCache ya tiene cerrojo propio en su creación; se medirá contención con trabajadores).

## 10. Tramo B4a (hecho en código, KYTY_MT=3 + KYTY_MT_SERIAL=1)

Modo trabajador en serie: el PM4 de cada trozo de submission gráfica autocontenido (CLEAR_STATE en sus
primeros 256 dwords, nivel superior o primer IB: la regla de `[mt-dcb]`, 44 %) se ejecuta en un hilo
trabajador (`KYTY_MT_SERIAL_THREADS`, 2 por defecto, por turnos) mientras el hilo GPU ESPERA. Nunca hay dos
hilos a la vez: ningún global puede tener carrera; lo que se prueba es todo lo que depende de qué hilo
ejecuta. El trabajador abre su propia sesión de grabador en orden y entrega en orden (lo que harán los
trabajadores de B4c). Línea `[mt-serial]` cada 5 s. Sin la variable: nada.

Auditoría (globales y comprobaciones de hilo del camino de traducción):
- Identidad de hilo GPU (`IsGpuThread`, ~40 usos: memory.cpp, bufferCache, pipelineCache,
  commandScheduler, renderContext, graphicsRun): decide caminos (lecturas de memoria delegadas,
  SendCommand en línea, SRT diferido, fallos). El trabajador TOMA la identidad del hilo GPU mientras éste
  espera: `g_gpu_thread`, `g_gpu_state` (si no, `IsAsyncThread()` daría verdadero), `t_sync_gpu_thread`
  (escrituras del CP suben la generación de sync), `t_merge_thread` (fusión de barreras). Así ninguno de
  los ~40 sitios cambia de camino; en B4c (en paralelo) cada uno tendrá que decidir.
- thread_local por paquete o por trozo (se ponen y quitan dentro de Process): `g_current_processor/
  execution`, `g_run_expected_next`, DrawPrep `t_current`, `t_sh_*_entry`, DispatchRun, MeshArgsRun,
  SRT defer, `t_guest_transit`. Seguros.
- Cachés thread_local con clave del búfer de comandos (`DrawBindKey` = tick + serial + handle;
  barrierSink `t_cached_command`; delta de dispatch sólo con hilo de grabación): el grabador en orden
  sube el serial en cada búfer nuevo, así que nunca aciertan con estado de otro hilo.
- Diagnóstico (CpuCost, Sampler, Timeline, gpuTiming, stats): sólo cuentan en otro hilo.
- Globales sin thread_local (~95 en graphicsRun, bufferCache, descriptors, renderDraw, pm4Handlers,
  renderCompute): en serie no tienen carrera (el traspaso con mutex/condvar ordena memoria). Para B4c:
  los de caché (bufferCache) van con B4b (resolver/grabar), los de estadística a atómicos, los de
  configuración (static const de getenv) ya son seguros.
- Ejecutor y caché de programas: en B4a el trabajador usa los compartidos (no pone `MtWorker::t_index`):
  el estado bindless que el hilo GPU sincroniza al empezar cada submission vive en el ejecutor compartido.
  Los de B3 se activan en B4c, cuando ese estado esté separado.

## 11. Tramo B4b-1 (hecho en código, KYTY_MT=3 + KYTY_MT_JOURNAL=1)

Diario por trozo de submission gráfica (`renderer/cache/mtJournal.h`), sin cambiar nada de lo traducido:
- Registro global de escrituras con número de secuencia: obtain para escribir (cualquier cola) y
  `InvalidateMemory` (escrituras de la CPU, cualquier hilo).
- Cada submission guarda la secuencia al enviarla el juego (`Submission::journal_seq`, en `Enqueue`).
- Cada trozo anota sus rangos leídos (obtain de lectura), escrituras, subidas (`SynchronizeBuffer` con
  copia) y buffers nuevos (`CreateBuffer`). Al terminar, en orden, mira qué se escribió entre el envío y
  el inicio de su traducción y si toca lo que leyó.
- `[mt-journal]` cada 5 s: % de trozos que leen algo escrito entre medias (los que un trabajador que
  empezara al envío tendría que repetir o esperar; aparte los autocontenidos y los escritos por la CPU),
  % con subidas (a diferir en B4b-2), % con buffers nuevos (huecos), y medias por trozo.
- Decide B4b-2/B4c con datos: si el % de conflictos es alto, el trabajador debe empezar más tarde (al
  terminar la cola anterior) o validar por contenido, como hizo DS.

## 12. B4b-2 / B4c: revisión tras mezclar wolv-base-v2 (14/12)

Mezclado `origin/wolv-base-v2` (a91c7c44) sin conflictos. Revisión del código para traducir en paralelo
de verdad; bloqueos que hoy impiden quitar la espera del hilo GPU sin carreras:
1. Ticks: el grabador en orden graba con `CurrentTick()` (todo lo vallado durante la grabación espera
   ese tick, `SubmitInOrder` comprueba `orden ok/MAL`). Dos trozos grabando a la vez tendrían el mismo
   tick: hace falta tick reservado por trozo (reserva en orden al despachar) y que BufferCache/
   TextureCache/stream buffers vallen con el tick del trozo, no con el actual.
2. Procesador de comandos: `GetProcessor(queue_id)` es uno por cola (registros, DE/CE, `g_bound_cp`
   global en graphicsRun.cpp:170). Cada trabajador necesita su CommandProcessor (CLEAR_STATE lo
   permite) y su `HW::Context` enlazado a su grabador.
3. Globales sin cerrojo en el camino de draw: 14 en graphicsRun.cpp, 15 en bufferCache.cpp, 16 en
   descriptors.cpp, 4 en renderDraw.cpp (cachés y estadísticas). Hoy `RendererScope` sólo cierra con
   el hilo async; con trabajadores el BufferCache/TextureCache/PipelineCache/bindless necesitan el
   cerrojo del renderer o separación. Con el cerrojo grueso, lo paralelo sería sólo el PM4 de
   registros (barato): no daría ms.
4. Bindless: `SyncBindlessHeaps()` en el ejecutor compartido al primer trozo; los ejecutores de B3
   necesitan su copia sincronizada antes de activarlos.
5. Escrituras CPU (24-30 % de trozos): el diario de B4b-1 sólo detecta al final; para B4c hay que
   decidir antes de despachar (diario consultado al reservar) y mandar esos trozos al camino serie.
Orden de trabajo propuesto: (1) ticks reservados, (2) CP por trabajador, (3) cerrojo fino de
BufferCache con medida de esperas, (4) bindless por ejecutor; cada paso validado con KYTY_MT_AB/JOURNAL.

## 13. B4b-2 paso 1: ticks reservados por trozo (hecho en código)

- `PendingTicks` (masterSemaphore.h): cada trozo de trabajador reserva un tick pendiente
  (`Reserve`, Base=1<<62 y arriba). Las cachés ya vallan con `scheduler.CurrentTick()`, que en un hilo
  con grabador de trabajador devuelve ese pendiente (BufferCache, TextureCache, stream buffers: todos
  pasan por ahí). Al enviarlo en orden (`SubmitRecorded`) se publica el tick real; `IsFree`, `Wait` y
  `WaitFor` (MasterSemaphore y CommandScheduler) resuelven el pendiente al real. Sin enviar: nunca libre;
  una espera bloqueante espera a que se envíe (y avisa `[mt-tick]` si pasan 2 s: sería un fallo de orden).
- Apagado: no existe ningún tick >= 1<<62; la única diferencia es una comparación `[[unlikely]]`.
- Pendiente (paso 3): las comparaciones `tick >= CurrentTick()` de bufferCache (3136, 3198, 6473, 7561)
  tratan un pendiente ya enviado como "sin enviar" (conservador: puede forzar un flush de más).
- `[mt]` añade `B4b2 ticks_publicados / resueltos / esperas_sin_enviar (debe ser 0)`. Con KYTY_MT=1 la
  autoprueba ya usa `Reserve` y publica.

## 14. B4b-2 paso 2: CommandProcessor y HW::Context por trabajador (hecho en código, KYTY_MT_CP=1)

- Con KYTY_MT=3 + KYTY_MT_SERIAL=1 + KYTY_MT_CP=1 cada trabajador tiene su CommandProcessor (sus
  HW::Context, UserConfig, Shader, RAM de constantes, flip, contadores DE/CE). Antes del trozo copia el
  estado del procesador del hilo GPU (`MtCopyStateFrom`), enlaza sus registros a su grabador
  (`BufferInit`) y, al acabar, lo devuelve; el hilo GPU vuelve a enlazar el suyo.
- `g_bound_cp` pasa por `BoundCp()`: en un trabajador con CP propio es `thread_local`; en el resto,
  el global de siempre (sólo lo usa el hilo async, que excluye MT_SERIAL).
- Sigue en serie (el hilo GPU espera), así que AB/JOURNAL validan que un CP distinto da lo mismo.
  Coste de la prueba: dos copias de estado por trozo autocontenido (~50-100 KB cada una).
- Para el paralelo: un trozo autocontenido sólo necesita el estado no-registro (CE RAM, flip, submit id);
  el siguiente trozo NO autocontenido debe esperar a que el anterior devuelva su estado.
- `[mt-serial]` añade `B4b2 CP propio=N` (trozos con CP propio).

## 15. Paso 3 (parcial): comparaciones de tick con pendientes

- Las 7 comparaciones `tick >= CurrentTick()` / `tick < CurrentTick()` de bufferCache.cpp resuelven
  antes el tick pendiente (`PendingTicks::Resolve`): uno ya enviado se compara con su tick real.
  Apagado: Resolve devuelve el mismo valor (tick < 1<<62); con la marca CopyReadbackMarker (bit 63)
  también (nunca coincide con una entrada del anillo).
- En un trabajador, esperar al pendiente de OTRO trozo se rechaza (Wait de grabador): ese trozo tiene
  dependencia y debe ir por el camino serie.
- Cerrojos finos de BufferCache: sin hacer. Tamaño real: 9634 + 757 líneas, 46 miembros de estado,
  6 cerrojos propios, 7 caminos que dependen de IsGpuThread. Un cerrojo único no da ms (la traducción
  de draws pasa casi toda por la caché); los finos necesitan partir el estado por rango de páginas.

## 16. Medida de contención antes de repartir BufferCache (KYTY_MT_JOURNAL=1)

Con MT en serie, cada trozo autocontenido anota los rangos de páginas que toca en BufferCache (lee y
escribe, a 64 KB y a 2 MB) y se compara con los 3 autocontenidos anteriores (los que irían a la vez con
4 trabajadores). Línea `[mt-contencion]` cada 5 s: rangos por trozo, % que comparte algún rango con
otro (esperaría con cerrojos por rango), % con escritura cruzada (dependencia real: debe ir en orden) y
pares por trozo. Decide el reparto: con poca coincidencia a 2 MB, cerrojo por rango de 2 MB; con mucha,
el reparto no da ganancia y hay que replantear (lecturas sin cerrojo con versión).
