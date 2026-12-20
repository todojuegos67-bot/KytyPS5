# NOTAS wolv-weave-b (para el siguiente agente)

Rama `wolv-weave-b`, creada desde `origin/wolv-weave` (a64ec6d5d). Referencia: `origin/clon-weave-dsw` (7bc1a47b2,
DevList1454/KytyPS5 weave-base, GPL-2). NO push a wolv-base-v2. NO tocar RT/BVH.
Herramientas: `tools/weave-b/apagado-identico.sh` (apagado = identico) y `tools/weave-b/sim-paso1/run.sh`
(simulacion + errores metidos + TSan con g++; clang 18 de la maquina no trae libclang_rt.tsan).
Compilar: los submodulos de 3rdparty del worktree estan vacios; enlazarlos (sin commitear) desde /home/claude/kytyps5/3rdparty
y tracy desde /home/claude/tracy-src/public. Linux tiene errores previos de la base (memoryAddressSpace.inc
m_commit_mutex/m_lazy_commit; profiler.h sin TRACY_ENABLE): comparar SIEMPRE contra la base (errores nuevos = 0).

## HECHO: paso 1 (vista de respaldo)
- `memory.h/.cpp`: TryGetBackingPointer, TryWriteCpuBacking, BackingView, BackingMappingEnd **sobre el GuestBackingStore
  de Wolverine** (FindBacking/TryWriteBacking): la MISMA memoria que el hilo GPU. Lo soltado por tex-offload/buf-single
  -> nullptr/false (el weave desconfia). Las 19 funciones propias de Wolverine siguen intactas.
- `memoryAddressSpace.inc`: GuestBackingStore::MappingEndOf + GuestAddressSpace::BackingMappingEnd.
- `virtualMemory.h` + sysWindows/sysLinuxVirtual: `Protect(addr, size, mode, Mode* old_mode)` (la usa write-guard.h).
  Wolverine no tiene la capa sysVirtual.h del fork: se anadio solo esta sobrecarga (sysVirtual.h entero cambiaria
  todo el gestor de memoria virtual de Wolverine; no hace falta para el weave).
- Traidos del fork con atribucion: local/write-guard.h, fresh-memory.h (puerta Weave::Enabled()), hoist-watch.h,
  live-switch.h, mode-toggle.h; common/guardedCopy.{h,cpp} + ResumeGuardedCopy en hostException.cpp (solo compara RIP).
- `local/weave-switches.cpp`: define kyty_local_speculate_mode, scout_mode, write_guard_mode, table_target_read (todos 0).
  **wolv-weave (a64ec6d5d) NO enlazaba**: weave.cpp usa speculate/scout_mode sin definicion. Cuando el paso 2 traiga
  scout.cpp/speculation.cpp, BORRAR de aqui la definicion que pase a esos ficheros (si no: simbolo duplicado).
- Ya estaban en wolv-weave: FreedClock/NoteFreed, EBR/safepoints (weave.cpp).
- Falta del paso 1 (no bloquea): ResumeGuardedCopyAtGuard (pagina guard de pila) no esta enganchado en el
  manejador de guard-page de Wolverine; TryWriteCpuBacking usa el mutex de mapas de Wolverine (el fork tiene un
  mutex+valla aparte para no esperar detras de escrituras de datos: optimizacion, no correccion).

## HECHO: pieza (a) del orden real (estado copiable del CommandProcessor)
- `commandProcessor.h`: `CommandProcessorState` + SaveStateTo / CopyStateFrom / SameState / SameDrawState (del fork,
  7bc1a47b2) sobre los miembros de Wolverine. Lista unica `KYTY_CP_STATE_MEMBERS` (estructura, copia y comparacion
  salen de ella). Clases: R registros (m_ctx, m_saved_ctx, m_ucfg, m_sh_ctx), D estado de draw (index type/size/base,
  bases indirectas, num_instances, **m_num_instances_args, m_start_instance_register, m_multi_draw_defer/deferred**
  (de Wolverine, el fork no los tiene), contadores DE/CE, oclusion sintetica, predicacion, push de contexto),
  C **RAM de constantes completa** (el fork la deja fuera; aqui entra, 48 KiB por guardado), N copiado sin comparar
  (m_ce_complete, m_flip, m_submit_id, como el fork). Fuera: m_renderer y m_interrupt_event_id (la cola).
  Sin m_draw_run_skip ni SameButStartInstance del fork (Wolverine no los tiene).
- `commandProcessorState.inc` (incluido al final de graphicsRun.cpp): las definiciones.
- `hardwareContext.h`: `operator== = default` en los 62 tipos (como el fork). Sin cambio de disposicion.
- Simulacion `tools/weave-b/sim-estado/run.sh`: reflexion con `__builtin_dump_struct` (un miembro nuevo de
  CommandProcessor que no este en el modelo sale por su nombre), lista == modelo, 2 M de casos al azar (cada byte
  significativo se copia y cualquier cambio lo ve SameState/SameDrawState segun su clase): 0 diferencias.
  9 errores metidos, todos cazados. TSan (g++, 8 hilos copiando/comparando un estado comun): 0 avisos.
  Necesita EXTRA_INC con las cabeceras generadas del arnes (/tmp/wb/gen, /tmp/wb/xx, /tmp/wb/ov).
- Nadie lo llama aun (lo llamara speculation/weave): apagado = identico (apagado-identico.sh lo comprueba).
- Falta del fork en esta pieza, para (f): SetStopAt/SamePosition/SetChunking/SetStateOnly/SuspendedPacket*/AtWait
  (posicion en el Pm4Execution: van con scout/speculation porque dependen de Process).

## HECHO: pieza (b) del orden real (grabacion por hilo: Recorder + vulkan-recording)
- `src/local/vulkan-recording.{h,cpp}`, `weave-recording.inc`, `weave-recording-api.inc`, `generate-vulkan-recording.py`
  del fork (7bc1a47b2, incluido 55f67f93d), GPL-2. Cambios: sin live-census/live-trace-gpu/time-census (Wolverine no
  los tiene; el generador no los emite salvo con --fork, y con --fork su salida es la del fork), modos a 0, y para el
  hilo GPU de Wolverine (sin productor): `ReplayList` y `TakeApartPart`/`ReplayTakenApartPart`.
- `src/local/local-vulkan-recording.inc`: el generado, VERSIONADO (218 comandos copiados, 775 entradas). No hace falta
  python al compilar; regenerar con el comando del docstring del generador (sim-grabacion/run.sh comprueba que es igual).
- `commandScheduler.{h,cpp}`: `CommandScheduler::Recorder` (modo paquetes del fork) sobre el de Wolverine:
  CreateRecorder/DestroyRecorder, SetThreadRecorder/ThreadRecorder, BeginRecording/EndRecording (productor pasivo del
  hilo, placeholder como command buffer), SubmitRecorded (ReplayList en el GPU, o dentro de RecordRaw en el hilo de
  grabacion propio de Wolverine), FlushRecorded, DiscardRecorded, DiscardFirst, SpliceApart (partes aparte de un worker),
  RecorderRefusal (lanzada en Flush, Submit, Wait de tick propio, Defer*, Record/RecordRaw/Stash, DrainRecording,
  BeginCommand...). Con un Recorder en el hilo: Current/Active/CurrentTick/CommandSerial/ComputeStateSerial/Threaded
  son los suyos (seriales en un espacio propio, 2^63+). Sin Recorder en ningun hilo: una carga relajada de un contador
  a 0 y el camino de la base.
- `vulkanWindow.cpp`: `if (Weave::Enabled()) LocalVulkanRecording::Install();` tras InstallStaleHooks (capa mas
  externa: los ganchos de barreras ven lo grabado al reproducirse, en el command buffer real).
- CMake: los ficheros nuevos en kyty_emulator; commandScheduler.cpp con -fexceptions fuera de clang-cl (en clang-cl
  /EHsc ya las tiene).
- Simulacion `tools/weave-b/sim-grabacion/run.sh` (con el vulkan-recording.cpp y el generado reales): 400 000 segmentos,
  27,4 M llamadas, 8 hilos grabando a la vez (pasivo y aparte, argumentos borrados nada mas llamar), camino de Wolverine:
  secuencia final identica a un hilo, 0 diferencias; camino del fork (productor + Kyty.Record) 6,8 M: 0 diferencias.
  9 errores metidos (copias, resolucion del placeholder, partes, listas fallidas, el generado) cazados. TSan 0 avisos.
- No simulado (no se puede sin Vulkan): el pegamento del CommandScheduler (SubmitRecorded/SpliceApart/BeginRecording);
  revisado 3 veces y syntax-only. RecorderRefusal se lanza: en Linux, los .cpp sin -fexceptions que haya entre el
  throw y el catch del weave terminarian el proceso (Windows/clang-cl: /EHsc, sin problema).

## HECHO: pieza (c) del orden real (lecturas vigiladas del PageManager)
- `src/graphics/host_gpu/readWatchMirror.h` (nuevo, GPL-2, adaptado de read_hint/read_granules/HasReadWatchers/WatchedRuns
  del fork 7bc1a47b2): espejo del estado de paginas de Wolverine para lectores sin candado. Un byte por pagina
  (Access = access_watchers, Write = write_watchers, Stale, Offload = bit de buf-single), un bit por granulo de 64 KiB
  (superconjunto de las paginas "adueñadas" = Access|Offload: sus bytes de invitado no valen) y una secuencia por region
  (impar mientras cambia). Lectura vigilada = seqlock: BeginRead (nada adueñado, sin cambio en curso) + copia + EndRead
  (ninguna region del tramo cambio).
- `pageManager.{h,cpp}`: HasReadWatchers, READ_GRANULE_BITS, ReadGranules, BeginWatchedRead/EndWatchedRead (nuevo, lo que
  hace segura la lectura del lector), WatchedRun + WatchedRuns (sin candado, desde el espejo; devuelve false sin espejo),
  WatchedSpan (bajo candado, HostPerms), ReapplyProtection (= ResyncHostProtection de Wolverine), SyncProtection,
  SettleProtection. El espejo solo nace con Weave::Enabled() al construir el PageManager (el interruptor se lee antes de
  la GPU y solo vuelve a 0). Ganchos (4, cada uno tras `if (region.mirror)`): fin de UpdateRegionWatchers, ResolveStale,
  ForgetStale, UpdateOffloadWatchers (buf-single). Sin espejo: HasReadWatchers = true, ReadGranules = todo a 1
  (conservador: el weave desconfia). tex-offload usa access_watchers y buf-single el bit offload: ambos cuentan como
  adueñadas -> el lector no las lee (parcela desconfiada), no se improvisa.
- Simulacion `tools/weave-b/sim-vigiladas/run.sh` (con la cabecera real): hilo GPU (adueña/suelta, ensucia y devuelve
  bytes), 2 hilos juego escribiendo, 4 lectores con lecturas vigiladas; 4 M operaciones, ~8,6 M lecturas aceptadas,
  0 lecturas viejas aceptadas; 50 fases quietas contra modelo (bytes, granulos, AnyOwned, tramos de WatchedRuns con
  native): 0 diferencias. 10 errores metidos cazados. TSan (g++): 0 avisos.
- Sin probar en la maquina: MirrorBits (la derivacion del byte desde Region) esta replicada en el modelo; revisada 3 veces.

## HECHO: pieza (d) del orden real (epocas y registro de buferes, texturas e imagenes)
- `src/graphics/host_gpu/renderer/cache/weaveEpochs.h` (nuevo, GPL-2, adaptado de BufferCache m_registration_epoch /
  m_region_registrations / m_reg_granule_epochs y TextureCache m_resolution_epoch / m_registration_log /
  m_registration_pages / StampOverlaps / m_erase_epoch del fork 7bc1a47b2), sin dependencias de las caches.
- BufferCache (Wolverine): RegistrationEpoch, RegionRegistrationEpoch, RegisteredSince (regiones de 4 MiB, cualquier
  hilo), RegisteredSinceExact (granulos de 16 KiB, hilo GPU), RegisteredBuffer (entrada leida una vez, acquire),
  GetBufferIfLive, TouchSpeculated. Con KYTY_WEAVE, ChangeRegister guarda las entradas de la tabla de paginas con store
  release de 8 bytes y luego publica las epocas (regiones, luego la global: el orden del fork). Sin weave: el bucle de la
  base, epocas 0 y "since" = true (nada se prueba).
- TextureCache (Wolverine): ResolutionEpoch, EraseEpoch, LiveImageId, StillResolved (paginas de 1 MiB),
  StillResolvedExact (log de 8192 entradas), RegistrationLogReaches, OverlapStampsCover + StillResolvedStamped (sellos
  por imagen en un mapa aparte: Image no cambia de disposicion), RefreshAtCommit (RefreshImage bajo m_lock),
  RefreshPending, TouchSpeculated. ADAPTACION: Wolverine no tiene Image::serial; el serial de una imagen es su ImageId
  (indice + generacion: el reuso del hueco lo cambia; WeaveSerial) y las pruebas reciben el id, no Image& (el hueco se
  mira primero: nunca se lee una imagen borrada). Imagen con tex-offload (offload_state != 0): no prueba nada
  (desconfiada). Ganchos: RegisterImage (tras registrar), UnregisterImage (aun en la tabla), ReleaseImage (EraseEpoch).
- Simulacion `tools/weave-b/sim-epocas/run.sh` (cabecera real, contra la historia completa): buferes con 4 workers
  leyendo epoca + entrada + epoca de region mientras el hilo GPU registra/quita (~57 M comprobaciones, ~41 M aceptadas);
  imagenes con registro, baja, borrado, reuso de hueco y tex-offload (~1,5 M comprobaciones), mas caso dirigido de log
  recortado. 0 lecturas viejas aceptadas, 0 diferencias. 11 errores metidos cazados (incluido publicar la epoca global
  antes que las de region). TSan (g++): 0 avisos.
- No simulado (necesita Vulkan): RefreshAtCommit/TouchSpeculated (RefreshImage/TouchImage de la base bajo m_lock).
- Pendiente para (f): speculation del fork llama StillResolved(Image&, ...) y RefreshAtCommit(Image&, ...): adaptar
  esas llamadas a (ImageId, WeaveSerial(id), epoca).

## HECHO: riesgo de la pieza (b) (contadores de serie tras empalmar)
- Tras SubmitRecorded/SpliceApart se suben CommandSerial y ComputeStateSerial. Caches de Wolverine que SI los usan:
  m_draw_push (descriptors.cpp), DispatchDelta (renderCompute.cpp), DrawBindKey (renderDraw.cpp). La que NO: la base de
  repeticion de RenderExecutor (m_replay: ReplayDraw, ReplayIndirect, CensusMultiDraw*), guardada por tick + command
  buffer + render state + generacion de commit: tras un empalme en el mismo tick, con un BeginRendering del mismo render
  state, una repeticion habria dado por ligado el pipeline/descriptores de la base cuando lo grabado ligo otros.
- Arreglo: `CommandScheduler::SpliceSerial()` (m_splice_serial, solo se mueve en los 2 empalmes) guardado en la base
  (splice_serial, census_splice_serial) y comparado en las 4 pruebas. Sin weave siempre 0: apagado = identico.
  m_draw_census (descriptors.cpp) es solo estadistica (KYTY_RENDER_STATS): sin tocar. rtSnap (RT): sin tocar.
- Simulacion `tools/weave-b/sim-empalme/run.sh`: 20 M eventos (draws, empalmes, render on/off, flushes), 2,5 M
  repeticiones aceptadas, 0 con el pipeline equivocado; sin SpliceSerial (el fallo de antes): DIFERENCIAS (cazado).

## HECHO: pieza (e) del orden real (executors por hilo de los workers)
- `renderContext.h/.cpp`: `RenderContext::Executors {draw, compute}`, `SetThreadExecutors`/`ThreadExecutors` (thread-local),
  `GetRenderExecutor`/`GetComputeRenderExecutor` (los del hilo SOLO con Weave::Enabled(): se lee primero el global, sin
  weave no se lee el thread-local), `DefaultRenderExecutor`/`DefaultComputeRenderExecutor` (Wolverine tiene UN executor
  para draws y dispatches: los dos devuelven m_render_executor), `FrameNumber`. Del fork 7bc1a47b2 (GPL-2).
- `render.h`: `RenderExecutor::WeaveForgetCarried()`: al empezar cada parcela el executor del worker olvida lo que lleva de
  un draw al siguiente (base de repeticion y su censo, push delta, dispatch/draw deltas, m_delta_reuse) y sube la
  generacion del ultimo commit: la grabacion de la parcela empieza sin nada ligado.
- `src/local/weave-executors.h` (nuevo): `Weave::WorkerExecutors` (draw + compute propios del worker) y `Bind(executors,
  fresh, on_gpu_thread)` (EXIT_IF en el hilo GPU; restaura los anteriores al salir).
- Simulacion `tools/weave-b/sim-executors/run.sh` (weave-executors.h real; el enrutado y WeaveForgetCarried se extraen del
  texto real de renderContext.h/render.h): 2 M parcelas, 129 M comandos, 8 workers + hilo GPU traduciendo lo suyo a la vez
  + hilo del juego escribiendo y LIBERANDO paginas mientras los workers van por delante (version por pagina; desconfiada =
  la traduce el hilo GPU en orden): 253 700 aceptadas, 1 746 300 desconfiadas, 0 diferencias con la traduccion de un hilo,
  0 en el hilo GPU, apagado (KYTY_WEAVE=0 con executors puestos -> los de la base) 0 fallos. Errores metidos cazados (6/6):
  sin olvidar al empezar parcela, sin comprobar versiones al empalmar, workers en el executor comun, WeaveForgetCarried sin
  base de repeticion, sin la puerta Enabled(), sin push delta. TSan (g++, 200 000 parcelas): 0 avisos; con el executor
  comun: 30 avisos (cazado).
- apagado-identico.sh ampliado: SetThreadExecutors/ThreadExecutors/WorkerExecutors/WeaveForgetCarried/Default*/FrameNumber
  solo en el weave; t_executors solo tras Weave::Enabled().
- Syntax-only Linux y mingw (renderContext.cpp, renderDraw.cpp, graphicsRun.cpp y una TU con weave-executors.h): 0 errores
  nuevos (los de file.h:75 y pthread.h:236 son de la base: salen con esas cabeceras solas).
- Riesgo: si el interruptor del weave bajara a 0 con workers dentro de un draw, GetRenderExecutor les daria el executor
  comun. Hoy solo baja en ApplyStartGates (antes de arrancar workers); Pause/StopAll sacan a los workers antes. Quien
  traiga (f) debe mantenerlo asi.
- LO QUE (e) NO TIENE AUN (hallado al medir, exacto): los workers del fork (weave-worker.inc 1094 l., weave-draw.inc 846 l.)
  NO traducen con el camino de draw normal: usan el traductor de catalogo del fork (table-xpr.inc 6688 l. y
  native-xpr.inc 4268 l.: RenderExecutor::TableXpr/TableTry/TableEmit/TableContinue/TableOf/TableTargetsCurrent/
  TableResult, WeaveScratch, WeaveSlabTake, WeaveCopy/WeaveCopiesBegin/End, WeavePageChains, WeaveParcel*/WeaveStrandStart/
  WeaveStretch/WeaveSpoil/WeaveSecondary/WeavePass/WeaveNoteRead/WeaveTurnNotes, NativeXprTargetsProve/Placed,
  ReadCatalogOf/ForgetStaleCatalog/SettleOrQueue/SettleDrain/ResolvePendingTicks) y Spec::WorkerReadable/WorkerCopy de
  speculation. Wolverine no tiene catalogo. Ademas el draw de Wolverine (renderDraw.cpp, descriptors.cpp) y sus caches
  (BufferCache/TextureCache/PipelineCache) solo son seguros bajo el mutex del renderizador: un worker NO puede llamar hoy
  a RenderExecutor::Draw* de Wolverine en paralelo. Los dos caminos posibles: (1) traer table-xpr/native-xpr (catalogo)
  adaptado a las caches de Wolverine; (2) hacer el draw de Wolverine seguro por hilo (caches con lectura sin candado sobre
  las epocas de (d) y las lecturas vigiladas de (c), estadisticas estaticas de renderDraw.cpp con mutex: 2111 `pending`,
  2190 `timed`, 1043 `logged`, 1375 `last`). Los executors de (e) sirven para los dos.

## MEDIDO 17/12 (camino 1 decidido: traer table-xpr/native-xpr del fork). NO SUBIDO CODIGO: no compila sin falsear
Reproducible: `tools/weave-b/medida-camino1/run.sh /tmp/wt-weave-b /tmp/wb/syn.sh` (copia temporal de renderDraw.cpp
con los .inc del fork 7bc1a47b2 incluidos donde los incluye el fork, dentro del namespace; no toca el arbol).
- native-xpr.inc solo: 390 errores. native-xpr + table-xpr (+ weave-draw.inc): 1709 errores, **221 APIs distintas**
  que Wolverine no tiene (cota inferior: clang corta en plantillas). Lista: `tools/weave-b/medida-camino1/faltan-en-wolverine.txt`.
- Por clase: PipelineCache 32 (TryCreateGraphicsPipelineWorker, Park*/ResolveParked, Adopted*/CommitAdopted,
  TableWaiting/TablePending, RematerializeStage, TraceStage, UserDataUse...), TextureCache 37 (IsTargetCurrent,
  IsSampledImageCurrent, ReadOnlyScope, TargetView, RegistrationsSince/OverlapSince, MetaEpoch, Dcc*, AcquireVirtualTargetAtCommit...),
  BufferCache 12 (GetTableUploadBuffer, BdaTableGeneration, FindLiveBuffer, EnsureArgsContents, CpuModificationEpoch...),
  CommandBuffer 6 (RenderingHookScope, ChainHandle, ComputeChain*), Image 5 (serial, StateLock, registrations,
  SpeculativeEntry, CpuDirtyEpoch), RenderExecutor 15 (m_native_xpr*, m_table_xpr, catalogo, WeaveScratch...),
  y 9 del RECOMPILADOR DE SHADERS: CompiledShaderInfo::table_mode/table_plan/bda_read_plan, BindingLayout::
  table_block_dwords/buffer_word_count/lod_stats_count/LodStatsDword, DescriptorBindingKind::LodStats,
  ImageMipMode::DynamicStorage, VertexShaderInfo::start_instance_user_sgpr.
- **Motivo de fondo (no es cuestion de rellenar)**: el traductor de catalogo se apoya en dos cosas que Wolverine no tiene
  y que cambian lo que se dibuja:
  1. El "modo tabla" del recompilador (IR::TablePlan, EnterTableMode; BindingLayout, ResourceMaterialization,
     spirvEmitterMemory/Image del fork): los shaders leen sus ranuras de un bloque por direccion de dispositivo en vez
     de descriptores. Son SHADERS NUEVOS: cualquier error = fallo grafico. El fork lo trajo en 54e68a69d + 119 commits.
  2. El SRT lineal compilado del fork (LinearSrtPlan + TraceLinearSrtReads: de el salen los registros de native-xpr).
     Wolverine evalua el SRT con OTRO motor (SrtWalker propio, 2039 l., con trazas de repeticion SrtTrace): no hay
     LinearSrtPlan. native-xpr hay que reescribirlo sobre SrtTrace de Wolverine, no copiarlo.
- **Orden obligatorio hallado**: table-xpr usa `Spec::` 135 veces y native-xpr 25: depende de speculation (paso 2/(f)).
  Sin (f) no compila ni con todo lo demas. Orden real para el camino 1:
  (f) scout+speculation (APIs medidas arriba en "MEDIDO 17/12 (intento de paso 2)", ya hechas las de (a)-(e));
  (g1) native-xpr sobre SrtTrace de Wolverine: registro = lecturas estructurales + direcciones de datos de una traza;
       simulacion: registro repetido vs SrtWalker completo en millones de evaluaciones (mismo plano SRT, 0 diferencias);
  (g2) modo tabla del recompilador (9 APIs de shaders) con prueba SPIR-V: mismo resultado que el camino de descriptores;
  (g3) las ~90 APIs de caches/pipeline listadas, cada una con su simulacion como (a)-(e);
  (g4) table-xpr.inc, luego weave-draw.inc y weave-worker.inc.
  table-xpr menciona DemonsSouls 1 vez (quitar). FrameGen 13 veces: Wolverine tiene su frame gen y no se toca:
  sustituir por "sin frame gen del fork" (parcela desconfiada si hay que generar).
- Comparacion con el camino 2 (draw de Wolverine seguro por hilo): no necesita shaders nuevos ni LinearSrtPlan; las
  piezas (c)(d)(e) ya hechas son justo su base. Medido aqui solo el 1; el 2 sigue sin medir en lineas.

## PENDIENTE (exacto, en orden)
2. Scout + speculation: `src/graphics/guest_gpu/scout.{h,cpp}` (1062 l.) y `speculation.{h,cpp}` (3210 l.),
   `local/speculation-state.h`, `speculation-ram-gate.h`. Includes de scout.cpp: graphicsRun.h, pm4.h, pageManager.h,
   regionDefinitions.h, gpuResourceManager.h, shaderBindings.h. Quitar `weave-wolv-shim.h` (Scout::Running()=false)
   cuando scout.cpp exista. Lo que piden del lado grafico (IsTranslatingThread, FaultSite, NoteFault,
   IsRegionGpuModified, IsRegionImageBacked, SpecTargetOver, WatchedRun, RangeSet::AssignFrom, memoria extendida)
   implementarlo sobre pageManager/gpuResourceManager de Wolverine. Sin texture-offload del fork ni demonsSouls.h.
3. Grabacion por partes: commit 55f67f93d (6 ficheros, +398): weave-recording.inc, weave-recording-api.inc,
   vulkan-recording.{h,cpp} + generate-vulkan-recording.py (Wolverine NO tiene vulkan-recording: hay que traerlo entero).
4. Caches: 66436f8ba (11 ficheros, +378): bufferCache, textureCache, gpuResourceManager, pipelineCache, regionManager.h,
   shader.{h,cpp}: registro/map/unmap y logs de shaders, readbacks publicados, borrado diferido -> sobre las caches de
   Wolverine.
5. 4f461236f (14 ficheros, +4688) y los 40 commits siguientes hasta 7bc1a47b2 en src/local + scout/speculation:
   weave-reader.inc (856), weave-order.inc (696), weave-worker.inc (1094), weave-draw.inc (846), weave-turn.inc (1325),
   weave-copies.inc (217); pm4Handlers.cpp, commandProcessor.h, graphicsRun.cpp, renderDraw.cpp, context.cpp, render.h;
   table-xpr.inc/native-xpr.inc (Wolverine no los tiene: usar sus NoteFreed solo donde Wolverine libere pares/sets).
6. Atajos de Wolverine con KYTY_WEAVE=1: desactivar barrier-skip/sink, bindless, bufSingle, tex-offload, submit kick,
   srt-early si rompen la confianza; dispatch (incluidos builds RT) = puntos de corte en orden en el hilo GPU.
Logs: [weave] (cortadas, abiertas, desconfiadas por motivo) y [fps-juego]. Metodo en cada paso: syntax-only Linux +
mingw (windows.h + vulkanCommon.h primero), simulacion con millones de casos y 0 diferencias, errores metidos, TSan,
3 repasos del diff, apagado-identico.sh, commit en espanol y push.

## MEDIDO 17/12 (intento de paso 2, NO subido: no se sube codigo con funciones falsas)
Se copiaron scout.{h,cpp}, speculation.{h,cpp}, speculation-state.h, speculation-ram-gate.h de clon-weave-dsw y se
compilaron (clang -fsyntax-only, TRACY_ENABLE) con las cabeceras que faltan tomadas del fork. Resultado:
- Cabeceras del fork que Wolverine no tiene (cada una arrastra su codigo): gpuResourceManager.{h,cpp} (203+953),
  frame-gen.{h,cpp} (290+3519), async-upload.h (1184), vulkan-recording.{h,cpp} (164+698), draw-state-observer.h (195),
  live-census.h (143), parallel-pages.h (102), label-pages.h (92), bdaDirtyRegions.h (61).
- scout.cpp: 15 errores; speculation.cpp: 244 errores, 116 distintos (cota inferior: clang corta en plantillas).
- El fork lleva 2326 commits desde la base comun con Wolverine; el weave depende de su semantica de caches.
- APIs que faltan en Wolverine (clase: miembros), lo minimo para que scout+speculation compilen:
BufferCache: CopyGuestMemory EnsureBufferContents EnsureTexelContents FreedReadbackReady FreedReadbackSubmitted 
GetBufferIfLive IsRegionCpuDirtyNoCreate NoteGuardedCopyWrite NoteSpeculativeWrite RegisteredBuffer RegisteredSince 
RegisteredSinceExact RegistrationEpoch RelocUpload ScheduleCopyFeedback ServeAhead SyncRegionRequest TouchSpeculated 
UploadRelocated WriteBackCompletedFeedback WriteGuestKnownWriter
CommandBuffer: OpenRendering
CommandProcessor: AtWait CopyStateFrom SameDrawState SamePosition SameState SaveStateTo SetChunking SetStateOnly 
SetStopAt SkipSuspendedPacket SuspendedPacket SuspendedPacketFits TakeBoundary TakeStopReached TakeWatchedStop
CommandScheduler: CreateRecorder DestroyRecorder DiscardFirst DiscardRecorded EndRecording FlushRecorded PendingTick 
Recorder RecorderRefusal SetThreadRecorder SubmitRecorded
GuestGpu: CommandsPending ReadyFrontElsewhere ServeInWaits ServePendingCommands SetSpeculationThread
Image: IsStencilModified MaybeCpuHashMoved RestoreState StateLock serial transit_group validity
LocalPlatform: KeepThreadAloneOnCpu
Memory: IsFullyMapped IsUniqueGuestBackingRangeAcrossMappings TryReadBackingToHost
PageManager: HasReadWatchers READ_GRANULE_BITS ReadGranules ReapplyProtection SettleProtection SyncProtection 
WatchedRun WatchedRuns WatchedSpan
RangeSet: AssignFrom ForEachIntersection Range
RenderContext: DefaultComputeRenderExecutor DefaultRenderExecutor Executors FrameNumber GetGpuResources 
SetThreadExecutors
RenderExecutor: ForgetStaleCatalog NativeXprForgetState ReadCatalogOf ResolvePendingTicks SettleDrain SettleOrQueue 
s_settle_pending_n
StreamBuffer: ResolvePendingTicks
TextureCache: AcquireDepthDrawAtCommit AcquireTargetAtCommit DepthDrawState DepthLayers DepthLayersClean EraseEpoch 
HasTrackedDataOverlap LiveImageId OverlapStampsCover ReadPath RefreshAtCommit RefreshPending RegistrationLogReaches 
ResolutionEpoch StillResolved StillResolvedExact StillResolvedStamped TouchSpeculated
Weave: UploadCpuFallback
- Ademas tipos/funciones libres: CommandProcessorState, RenderLockGuard, MoveImageStateEpoch, ReadSrtWordInOrder,
  ReadSpecializationWordInOrder, GpuResourceManager, CommandScheduler::Recorder<>.
- Por que no se "rellenan": SaveStateTo/CopyStateFrom/SameState (instantanea completa del CommandProcessor), Recorder
  (grabacion por hilo), StillResolved*/RefreshAtCommit/AcquireTargetAtCommit (confirmacion de texturas al empalmar),
  RegisteredSince*/RegistrationEpoch (log de registro de buferes) y WatchedRun/ReadGranules (vigilancia de lectura del
  PageManager) SON la comprobacion de confianza del weave. Con versiones vacias las parcelas se empalmarian sin
  comprobar = fallos graficos (leccion 1 y 2 del LEEME). Hay que implementarlas de verdad sobre Wolverine, una por una,
  con su simulacion. Orden real: (a) HECHO; (b) HECHO; (c) HECHO (PageManager: granulos de lectura y
  WatchedRun); (d) HECHO (BufferCache/TextureCache/Image: epocas y log de registro); (e) RenderContext
  executors por hilo; (f) scout+speculation; (g) pasos 5 y 6. frame-gen/async-upload/draw-state-observer: ver que usa
  speculation de cada uno y traer solo eso (frame-gen.cpp entero no; Wolverine tiene su frame gen y no se toca).
Arnes de compilacion usado: /tmp/wb/syn.sh (no versionado): -I src -I src/local + 3rdparty + tracy + xxhash.h de /tmp/srt6inc.

## CAMINO 2 DECIDIDO (17/12). Paso 1: medida del estado compartido de la traduccion de un draw
Reproducible: `python3 -I tools/weave-b/inventario-draw/inventario.py /tmp/wt-weave-b` (salida versionada en
`tools/weave-b/inventario-draw/salida.txt`, con fichero:linea de cada estatica, miembro escrito, candado y llamada a cache).
Cierre transitivo desde ExecutePreparedDraw, PrepareDrawRenderState, AcquireRenderTargets, PrepareGraphicsBindings,
PrepareDrawPrograms, DrawIndex, DrawAuto, ResolveTexture, RunPipeDraw (funciones Clase::Metodo de renderDraw, descriptors,
drawPrep, shaders, pipelineCache, bufferCache, textureCache):
| clase | funciones | estaticas locales | miembros escritos | candados |
| RenderExecutor | 41 | 86 | 26 (m_bindless_* 10, m_delta_* 6, m_descriptor_* 3, m_mesh_* 3, m_bound_images, m_rebind_epoch, m_verify_srt, m_draw_bindless_regions) | 16 |
| BufferCache | 88 | 50 | 54 (m_pending_writes, m_write_ticks, m_slot_buffers, m_srt_early*, m_vertex_verify_*, m_predict*, m_bs_* ...) | 56 |
| TextureCache | 70 | 8 | 18 (m_slot_images, m_image_page_table, m_surface_metas, m_null_images, m_download_images, m_total_used_memory ...) | 22 |
| PipelineCache | 3 | 4 | 1 (m_graphics_pipelines: 3 emplace en TryGetGraphicsPipeline l.8697, 8829, 8862) | 1 |
- 76 estaticas locales NO atomicas y sin candado propio (carreras seguras si un worker entra): renderDraw 3478-3479 (tess),
  3657, 3762-3763, 3880-3881 (census), 4408; descriptors 2813/2814/2876/2911 (sondeo bindless), 4143-4147, 4669, 4818,
  4886-4887, 4959-4960, 5017, 5362, 5983; bufferCache 820, 1877-1878, 2417-2420, 2507-2508, 3878, 3913-3955, 4265-4276,
  5411-5416 (memo de sync), 5554-5556, 7095, 7837, 8011, 8511, 10042, 10271; pipelineCache 8611.
- Lo que ESCRIBE la traduccion de un draw en las caches (creaciones; un worker no puede hacerlas): BufferCache::ObtainBuffer
  (crea/registra buferes, l.5987), FindImage (crea imagenes, textureCache l.1989), FindDepthTarget (m_surface_metas),
  TryGetGraphicsPipeline (crea pipelines), VertexVerifyArm/Range, WaitSharedWrites (m_predict_seen).
- Conclusion medida: 202 funciones alcanzables. El camino 2 se hace por piezas, cada una con su busqueda sin crear,
  Hold (weave.h) alrededor de la escritura estructural en el hilo GPU, DrawScope alrededor de la lectura del worker,
  y su simulacion. Orden: (2a) PipelineCache, (2b) TextureCache (FindImage/FindRenderTarget/FindDepthTarget sin crear),
  (2c) BufferCache (ObtainBuffer sin crear: RegisteredBuffer/GetBufferIfLive de (d)), (2d) ProgramCache, (2e) estaticas de
  RenderExecutor a thread_local o desactivadas con KYTY_WEAVE, (2f) weave-draw/weave-worker, (2g) Scout minimo, (2h) empalme,
  (2i) atajos, (2j) logs y cmd.

## HECHO: pieza (2a) del camino 2 (PipelineCache: busqueda sin crear para los workers)
- `pipeline/weavePipelineLookup.h` (nuevo): `WeavePipeline::Lookup/Miss` (ninguno, pipeline-no-creado, pipeline-compilando),
  `FindNoCreate` (worker, dentro de Weave::DrawScope: solo find; pipeline terminado o nullptr + motivo), `Publish` (emplace
  del hilo GPU dentro de Weave::Hold) y `Finish` (FinishPending: pipeline puesto + pending soltado dentro de Hold).
- `pipelineCache.{h,cpp}`: TryGetGraphicsPipeline(..., `WeavePipeline::Lookup* weave_lookup = nullptr`): con weave_lookup,
  tras construir la clave (camino puro: lee registros del CommandBuffer del worker, estaticas atomicas, CpuCost::Phase solo
  activo en el hilo GPU) devuelve FindNoCreate; nunca crea, ni espera, ni cuenta (m_deferred_draws). Los 3 emplace ->
  Publish; FinishPending -> Finish; destructor con Hold. Sin Weave::Active(), Hold no hace nada: apagado = identico
  (apagado-identico.sh ampliado: nadie de la base pasa weave_lookup; los 3 emplace solo via Publish).
- Simulacion `tools/weave-b/sim-pipelines/run.sh [parcelas]` con weave.cpp REAL (Hold/DrawScope) y la cabecera real:
  8 workers + hilo GPU (crea, deja pendientes, termina, empalma en orden con la referencia de un hilo) + hilo del juego
  escribiendo/liberando paginas de invitado de donde salen las claves (lectura vigilada por seq). 4 M parcelas, 64 M draws:
  3 461 774 aceptadas, 538 226 desconfiadas (no-creado, compilando, memoria cambiada), 0 diferencias, 0 estado malo.
  Errores metidos: BUGX=1 (no mira si compila) 277 diferencias; BUGX=3 (Finish sin Hold y orden roto) diferencias;
  BUGX=2 (worker sin DrawScope) y BUGX=4 (Publish sin Hold): TSan avisa (rehash/delete del mapa). TSan normal: 0 avisos.
  (Quitar la comprobacion `!found.pipeline` no da diferencias: con Finish bajo Hold es redundante; se deja como defensa.)
- Syntax-only pipelineCache.cpp Linux y mingw: 0 errores nuevos (arnes /tmp/wb/syn3.sh = syn.sh + -idirafter spirv-tools).

## HECHO: pieza (2b) del camino 2 (TextureCache: FindImage sin crear para los workers)
- `textureCache.{h,cpp}`: `FindImageNoCreate(desc, exact_format, WeaveImageMiss&)` (bajo m_lock, solo lectura) y
  `WeaveImageMissName`. Devuelve solo la imagen que FindImage encontraria por emparejamiento exacto y devolveria tal cual;
  si FindImage crearia/liberaria/ampliaria/escribiria, fallo con motivo: imagen-nula (GetNullImage crea), imagen-no-creada
  (ResolveOverlap/InsertImage), alias-viejo (solo con KYTY_ALIAS_REFRESH=1, como FindImage), formato, recursos (FreeImage),
  metadatos-dcc (MaterializeColorClear escribe), video-out, tex-offload. No toca la imagen: tick y LRU al empalmar
  (TouchSpeculated de (d), que ahora pone tambien tick_accessed_last como FindImage).
- FindImage: su emparejamiento exacto (stencil por la imagen de profundidad + ultima candidata con SameBacking) se saco tal
  cual a `MatchExistingImage` (const, caller holds m_lock), compartido por los dos. `StencilReadFormat` estatica.
- Simulacion `tools/weave-b/sim-imagenes/run.sh [casos]`: texto REAL de FindImage de la base (origin/wolv-weave), del
  FindImage actual, de MatchExistingImage y de FindImageNoCreate sobre un modelo de las caches. 2 M casos: 871 441
  encontradas, 0 DIFERENCIAS (lo que da el worker = lo que da la base sin mutar nada), 0 perdidas (lo que la base da limpio
  y no esta en los motivos, el worker tambien lo da), FindImage actual = base en los 2 M (apagado = identico); igual con
  KYTY_ALIAS_REFRESH=1. 8 workers buscando con el hilo GPU borrando/reusando huecos y el juego liberando memoria.
  Errores metidos: BUGX=1 (sin recursos/offload) 9 778 dif., 2 (sin alias, con REFRESH) 3 004, 3 (stencil como color)
  16 038, 5 (refactor roto) 18 355 dif. con la base, 4 (sin m_lock) TSan 7 avisos. TSan normal: 0.
- Syntax-only textureCache.cpp Linux y mingw: 0 errores (base 0).
- Riesgo anotado: el worker lee campos de Image bajo m_lock; si algun camino del hilo GPU cambia banderas de una imagen
  (gpu-modified) sin m_lock, la lectura del worker puede ser vieja: por eso el empalme (2h) DEBE revalidar con
  StillResolved/RefreshAtCommit de (d) (ya hechas) antes de aceptar, nunca fiarse del id solo.

## HECHO: pieza (2c) del camino 2 (BufferCache: ObtainBuffer sin crear para los workers)
- `bufferCache.{h,cpp}`: `ObtainBufferNoCreate(vaddr, size, is_written, is_texel, id, WeaveBufferMiss&)`: sigue el orden de
  ObtainBuffer; el bufer y desplazamiento que daria para una lectura que no sube, copia ni cambia nada; si no, motivo:
  escrito, texel, tex-offload, rango, nulo, zona (ZoneCrossSnapshot), bufer-no-creado (RegisteredBuffer de (d) = la
  entrada de FindBuffer sin CreateBuffer), sin-seguimiento, subida (region CPU o GPU modificada: stream buffer o
  SynchronizeBuffer), residencia (lazy_resident), disperso, compartido. Uso (TouchBuffer, last_use_tick, BufCensus) al
  empalmar, en el hilo GPU.
- `memoryTracker.h`: `IsRegionModifiedNoCreate(vaddr, size, tracked)` (Iterate<false>: no crea regiones; candado de cada
  region; sin la pista de bitmap).
- m_slot_buffers es un std::deque (su mapa cambia al crecer): las 6 altas y 4 bajas pasan por `WeaveSlotInsert`/
  `WeaveSlotErase` (el insert/erase de la base dentro de Weave::Hold) y ChangeRegister abre un Hold (cubos nuevos de la
  tabla de paginas). Sin Weave::Active(): no-op (apagado-identico.sh ampliado).
- Simulacion `tools/weave-b/sim-buferes/run.sh [ops]` con SlotVector, MultiLevelPageTable y weave.cpp REALES y el texto
  real de ObtainBufferNoCreate/RegisteredBuffer/FindBuffer/WeaveSlotInsert/Erase/IsRegionModifiedNoCreate. Fase A 2 M
  consultas frente a la seleccion de la base (pista o FindBuffer): 0 diferencias, 0 perdidas. Fase B: 8 workers en
  DrawScope, hilo GPU con 200 000 altas/bajas/registros, juego ensuciando regiones y liberando memoria: 0 buferes muertos
  o fuera de rango. Errores metidos: BUGX=1 (no mira subida) 5 097 dif., 4 (no mira residencia) 745 dif., 2 (alta sin
  Hold) TSan 8 avisos, 3 (baja y registro sin Hold) TSan 4 avisos. TSan normal: 0.
- Syntax-only bufferCache.cpp y memoryTracker.cpp: Linux 0 errores, mingw 1 (pthread.h:236, el mismo de la base).
- Riesgo: campos de Buffer que el hilo GPU cambia sin Hold (lazy_resident al hacerse residente, is_deleted): el worker
  los lee en DrawScope; el empalme (2h) debe revalidar con GetBufferIfLive + RegisteredSince(epoca) de (d).

## HECHO: pieza (2d) del camino 2 (ProgramCache: programas sin crear para los workers)
- `pipeline/weaveProgramLookup.h` (nuevo): `WeaveProgram::Miss` (cache-async, lista-salto, shader-no-soportado,
  shader-no-traducido, programa-ocupado, srt-verify, srt-no-legible, srt-escrito-gpu, notas-plan, permutacion-no-creada,
  lecturas-llenas), `ReadLog` (lecturas de memoria de la parcela con sus bytes exactos; `Still(read)` las repite),
  `Worker` (ReadLog + recursos del worker por programa; `BeginParcel()` al empezar cada parcela), `Find` (worker, en
  DrawScope: unsupported -> mapa -> walk_mutex con try_lock -> recorrido del plan hacia LOS RECURSOS DEL WORKER ->
  notas -> permutacion), `MaybeHold` (Weave::Hold solo en la cache principal).
- `pipelineCache.{h,cpp}`: `ProgramCache::GetNoCreate` (solo etapas graficas; misma clave que Get para draws: sin codigo
  expandido), `PipelineCache::GetGraphicsProgramsNoCreate` (= GetGraphicsPrograms: etapas, cursores, ancla, reintento
  sin push data; sin preparacion paralela, sin traduccion diferida, sin DrawPrep::NoteGoodPair), `WeaveProgramReadsStill`
  (empalme 2h). Escrituras de lo que lee el worker dentro de MaybeHold: 2 try_emplace del mapa, 6 unsupported.insert
  (NoteUnsupported), permutations.push_back (AddPermutation), 2 plan_reads_noted.
- POR QUE el worker no usa `entry.resources`: Get escribe ahi el SRT de CADA draw (es estado compartido por programa).
  El plan (ResourcePlan) no se puede copiar (copia borrada; IR con punteros; Inst::evaluation_index se asigna en el
  primer recorrido con el contador del plan): se recorre el plan de la entrada con su walk_mutex (como el ayudante de
  draw-prep) pero hacia el snapshot/especializacion del worker (el recorrido no depende del snapshot previo: es lo que
  hace VerifyTracedRefresh con uno nuevo).
- `memory.{h,cpp}`: `TryReadGpuCleanBackingWeave` (lector de un worker: TryReadGpuCleanBacking da false fuera del hilo
  GPU/delegado). Lo que pregunta el delegado (PendingWriteOverlaps, HasGpuDirtyBytesShared, HasPendingDownload: con sus
  candados) sin BufSingle::NoteCpu; con tex-offload o buf-single encendidos, false (2i). bufferCache.cpp:
  RefineWithWriteBitmap restaba de m_gpu_modified_ranges SIN m_dirty_ranges_mutex (unica escritura sin candado): con
  Weave::Active() ahora lo coge (sin weave, igual que antes).
- Simulacion `tools/weave-b/sim-programas/run.sh [parcelas]` (weaveProgramLookup.h y weave.cpp REALES; camino completo
  scout -> 8 workers -> empalme en orden con ReadLog::Still; juego escribiendo/liberando/remapeando; GPU marcando y
  descargando paginas; referencia = Get de un hilo en el turno de cada draw): 1 M parcelas, 16 M draws: 329 500 aceptadas
  (5 272 000 draws comprobados), 90 060 desconfiadas por lecturas cambiadas, 0 DIFERENCIAS. Errores metidos: BUGX=1 (no
  apunta lecturas) 6 515 dif.; 2 (empalme sin revalidar) 6 145; 3 (recorre hacia la entrada compartida) 3 229; 4
  (permutacion sin Hold) TSan; 5 (sin walk_mutex) 121 dif.; 6 (cualquier modulo vale) 156 531. TSan normal: 0 avisos.
- Syntax-only (arnes NUEVO /tmp/wb/syn4.sh = syn3 + xxhash completo + KYTY_BUILD + KYTY_FORMAT_PRINTF: con syn3 clang
  tenia errores previos y NO instanciaba plantillas; comprobado metiendo un error dentro de Find): pipelineCache.cpp y
  bufferCache.cpp Linux 0 errores, mingw solo pthread.h:236 (base); memory.cpp igual que la base.
- AVISO para quien siga: lo validado con syn3 en (2a)-(2c) no instanciaba plantillas: repetir con syn4.
- Lo que el hilo GPU deja de hacer en un draw aceptado (no cambia la imagen): CpuCost::NoteProgram, DrawPrep::NoteGoodPair
  y la entrada `resources` del programa sin el SRT de ese draw. KYTY_MULTI_DRAW_REPLAY: la clave de repeticion es
  &entry.resources; con el weave, apagarlo en (2i).

## HECHO: pieza (2e) del camino 2 (estaticas y miembros compartidos del draw)
- `weave.h/.cpp`: `Weave::t_distrust` (thread_local), `Distrust(motivo)` (se queda el primero del draw), `TakeDistrust()`
  (el worker, tras cada draw: motivo o null, y lo limpia) y `KeepsOut(motivo)` (false en el hilo GPU y siempre sin
  Weave::Active(); en un hilo del weave anota el motivo y da true: el llamador se salta el sitio).
- Los 71 sitios de la lista (lineas de 419e12b5d), con la regla de las notas:
  ESTADO -> `KeepsOut` (parcela desconfiada con motivo): bindless (UNA puerta en PrepareBindlessHeaps antes de
  PrepareBindlessSamplers: cubre ResolveBindlessRequests y UpdateBindlessUsageProbe, que solo se llaman desde ahi = los
  13 sitios de sondeo/presupuestos de descriptors 2813-3487; los m_bindless_* del executor apuntan a los heaps del
  GraphicContext, compartidos), srt-verify (RebindBuffers), decal-chk (pendientes comparados en orden), captura-buferes
  (CaptureBuffers: g_buf_captures + done_frame), draw-targets (renderDraw last_key), flip-alias (FindImage
  last_flip/in_flip), y guardas de ENTRADA en funciones de BufferCache que un worker nunca debe ejecutar:
  SynchronizeBuffer (memo de sync 5412/5417 y stats 5555; da false), MarkGpuWritten, HasGpuDirtyBytes (lee
  m_gpu_modified_ranges sin candado; da true = sucio, lo conservador), VertexVerifyArm, BufSingleHostAligned (align sin
  candado; da false = sin buf-single).
  DIAGNOSTICO -> `!Weave::OffGpuThread()` en la condicion del bloque (el resto de sitios: tess, rt-sizes, censo x-ray
  (solo el censo: el x-ray que cambia el estado dinamico sigue), gpu-args, writers/readers/shader-data, bindless patch
  log, watch counts, scalar-overlap, share-write, readback stats, shared-memory probe, lifted, write-bitmap, snapshots,
  overlaps, iconos, dump de texturas, pipeline-compilando). bufferCache 1878 ya estaba tras `GuestGpu::IsGpuThread()`.
  ReadMemory/ReadMemoryStep (fallos del juego) NO llevan guarda de entrada: un fallo en un worker debe resolverse.
- Miembros escritos del RenderExecutor (26): son del executor del worker (e); el unico que apunta a algo compartido es
  m_bindless_value_created (Heap* del GraphicContext): solo en draws bindless, que el worker no hace (puerta bindless).
- Comprobaciones: `tools/weave-b/sim-estaticas/cobertura.py <arbol>`: los 71 sitios con puerta (bloque, salida
  temprana, guarda de entrada, entre declaracion y uso, o llamador unico); en 419e12b5d FALTAN (cazado); quitando la
  puerta bindless o la de sync: FALTAN (cazado). `sim-estaticas/apagado.py` (desde apagado-identico.sh): quitadas las
  puertas, cada fichero es el texto de 419e12b5d salvo llaves; un cambio metido en una condicion: cazado.
- Simulacion `tools/weave-b/sim-estaticas/run.sh [parcelas]` (weave.h/weave.cpp REALES): sitios de estado y de
  diagnostico con estaticas no atomicas, 8 workers traducen parcelas de 16 draws con TakeDistrust tras cada draw,
  hilo GPU empalma en orden (revalida versiones de lo leido) o traduce el; juego escribiendo, liberando y remapeando
  paginas. 1 M parcelas, 16 M draws: 325 195 aceptadas, 674 805 desconfiadas, 0 DIFERENCIAS de grabacion, estaticas de
  estado == referencia de un hilo; apagado (sin weave): 0 diferencias y todos los diagnosticos vistos. Errores metidos:
  BUGX=1 (el worker entra) 6 406 dif.; 2 (sale sin desconfiar) 34 943; 3 (solo mira el primer draw) 22 329; 5 (empalme
  sin revalidar) 2 041; 4 (diagnostico sin puerta) TSan 5 avisos; 1 con TSan 6 avisos. TSan normal: 0.
- Syntax-only (tools/weave-b/syn4.sh, el arnes que instancia plantillas, ahora versionado; necesita /tmp/wb/gen, xx,
  ov, spv): renderDraw, descriptors, bufferCache, textureCache, pipelineCache, weave.cpp: Linux 0 errores; mingw solo
  pthread.h:236 (base). Comprobado que el arnes caza un static_assert metido.

## HECHO: pieza (2f) del camino 2 (los workers traducen sus parcelas y graban con el Recorder)
1. Rechazo por excepcion. `weave.h`: `Weave::Refused{what}` y `Weave::Refuse(what)` (weave.cpp; EXIT si no es un hilo del
   weave). Puerta en la ENTRADA de cada busqueda que crearia (con `Weave::OffGpuThread()`, false sin weave):
   ObtainBuffer -> ObtainBufferNoCreate (o Refuse con su motivo), FindBuffer -> RegisteredBuffer, ObtainBufferWritten /
   ObtainBufferTracked ("escrito"), ObtainBufferForImage, FindImage -> FindImageNoCreate, FindRenderTarget /
   FindDepthTarget ("draw-targets"), FindTexture ("textura"), TextureCache::MarkGpuWritten / InvalidateMemoryFromGPU,
   MarkRegionCpuModified, GetGraphicsPrograms -> GetGraphicsProgramsNoCreate con `WeaveProgram::ThreadWorker()` (nuevo:
   el Worker del hilo), TryGetGraphicsPipeline -> su propio camino weave_lookup, StreamBuffer::Map ("subida-stream"),
   DescriptorHeap::Commit ("conjunto-descriptores"). GetImage: sin TouchImage en un worker (deuda del empalme).
   Asi los 31 llamadores que desreferencian siguen sin cambios: el throw corta el draw.
   -fexceptions (Linux/mingw): la lista sale del grafo de llamadas REAL: `tools/weave-b/grafo-2f/grafo.py <ir> eh`
   sobre el IR de clang -O0 de todo src/graphics, local, common y kernel (`/tmp/w2f/ir.sh`; cabeceras SPIR-V de
   mentira con `grafo-2f/stubs.sh`): 706 funciones entre throw y catch en 30 .cpp -> 31 .cpp en CMakeLists.txt (foreach
   kyty_weave_eh_source). Windows: build-release.bat y build-portable.bat pasan /EHsc (comprobado).
   Llamadas del camino cuyo unwind va a std::terminate: 7; FaultManager::GetFaultBuffer (noexcept, iniciaba y grababa
   en la primera llamada) -> ahora KeepsOut("bufer-de-fallos") y m_initialized atomico; las otras 6 estan detras de
   puertas de 2e/2f (SynchronizeBuffer, InvalidateMemory, bindless, dispatch).
2. Inventario de los manejadores PM4 (`grafo.py <ir> frontera`, capa pm4Handlers/graphicsRun/pm4Dispatch): los de
   registros solo escriben HW::Context/Shader/UserConfig del procesador del worker y estaticas `static const` (init
   con guarda); lo que sale de la capa y su puerta (regla de 2e): LogIndexedDraw (lee g_current_execution, del hilo
   GPU), ImgRef, LogDrawPacket (lee 49 dwords antes del paquete) -> diagnostico `!OffGpuThread`; CpuCost::Scope ->
   inactivo en un worker; NumInstances con args indirectos -> KeepsOut("instancias-indirectas"); Occlusion::NoteGuestDraw
   y CompleteDraw -> el worker no los hace (DEUDA del empalme por draw aceptado); DrawPipe: t_draw_packet es
   thread_local (false en el worker). Bajo el executor, lo que 2e no inventario (otros modulos): oclusion real
   (encendida por defecto: estado global) -> KeepsOut("oclusion") si los registros cuentan, y Prepare/Begin/End no tocan
   el estado; DrawStats, GpuTiming, PickShader, BlackBox, RtSnap, contadores del profiler -> `!OffGpuThread`.
   Puerta del recorrido (`src/local/weave-walk.h`): el worker solo toma SET_CONTEXT/SH/UCONFIG_REG, INDEX_TYPE/BASE/
   BUFFER_SIZE, NUM_INSTANCES, NOP simple, marcadores 0/0x4/0xd y DRAW_INDEX_2 / 0x3A / DRAW_INDEX_OFFSET_2 /
   DRAW_INDEX_AUTO; cualquier otro paquete o un predicado -> parcela desconfiada ("paquete").
3. `src/local/weave-draw.{h,cpp}` (Bodies::make/release, `DrawBodies::Prepare/Destroy/Make/Release/Fill`): por worker
   (hecho en el hilo GPU) executors propios (e), Recorder (b) y CommandProcessor propio; por parcela: CopyStateFrom de
   `Parcel::cp_state` (nuevo), executors frescos, ThreadWorker().BeginParcel, Recorder del hilo con segmento abierto
   en su productor pasivo, Walk::Run; cada draw en DrawScope con try/catch de Refused y RecorderRefusal y
   TakeDistrust. Hecha entera: `Result::chunks` (lo grabado), `Result::reads` (ReadLog de los programas), `Result::made`;
   si no, `Result::spoiled` + `Result::reason`. Nadie llama a Prepare/Fill todavia (2g arranca el weave).
- Simulacion `tools/weave-b/sim-worker/run.sh [parcelas]` (weave.h, weave.cpp y weave-walk.h REALES): lector con
  cabeceras PM4 reales, 8 workers, hilo GPU empalmando en orden (revalida paginas y generacion de cada entrada usada;
  paga las deudas), juego escribiendo/liberando/remapeando, expulsiones bajo Hold, referencia de un hilo. 1 M parcelas,
  16 M draws: 541 830 aceptadas, 458 170 desconfiadas, 0 DIFERENCIAS de grabacion, 0 en contadores (CompleteDraw,
  oclusion, diag) y caches, 0 candados/destructores perdidos en los throws. Apagado: 0 diferencias. Errores metidos
  (50 000 parcelas): 1 el worker crea 799 994 dif. y TSan 24 avisos; 2 coge el rechazo y sigue 798 034; 3 oclusion sin
  KeepsOut: contadores; 4 el worker paga CompleteDraw: deudas 1 371 928/800 000; 5 no corta en paquetes del hilo GPU
  151 914; 6 empalme sin revalidar 650 638. TSan normal: 0 avisos.
- Syntax-only (syn4.sh, ahora con /tmp/wb/stub y /tmp/gen): 16 .cpp, Linux 0 errores; mingw solo pthread.h:236 (base).
- Apagado = identico: apagado-identico.sh ampliado (apagado.py entiende las puertas de 2f; 14 ficheros: sin las
  puertas, el texto de 419e12b5d; DrawBodies/Walk/Refused solo en el weave).
- RIESGOS para 2g/2h: (a) hoy un worker se corta SIEMPRE en AcquireRenderTargets ("draw-targets"), y despues le
  esperan FindTexture, DescriptorHeap::Commit y StreamBuffer: para que acepte draws reales hace falta lo del fork:
  objetivos como deuda del hilo GPU (Need Targets), un monton de conjuntos y un anillo de subida por worker. (b) El
  cierre estatico bajo RenderExecutor::DrawIndex llega a ~21 000 funciones con 349 escrituras a globales no atomicas
  (incluye caminos que ya cortan las puertas: el grafo no las ve); revisar al quitar los cortes de (a). (c) Funciones
  inline en cabeceras emitidas tambien por .cpp sin -fexceptions: el enlazador puede quedarse con esa copia (sin
  limpieza en ese marco). (d) Un fallo de pagina en un worker (ReadMemory) puede llegar al scheduler y lanzar dentro del
  manejador de fallos: el worker debe leer solo por la vista de respaldo (2g). (e) 101 llamadas indirectas del camino
  sin seguir; kernel/memory.cpp sin IR (error de la base en memoryAddressSpace.inc con este arnes).

## HECHO: pieza (2f-b) (los draws reales del worker pasan los objetivos, las texturas, los conjuntos y la subida)
- Objetivos = deuda del hilo GPU: AcquireRenderTargetsWeave (busqueda sin crear WeavePeekView/FindViewNoCreate);
  Image::Transit en un worker se apunta (src/local/weave-debts.h, Ledger). Regla: una imagen, una disposicion y un
  acceso por parcela, sin escrituras de shader/copia (si no: "imagen-dos-estados"/"imagen-escrita"). Asi pagar todas
  las deudas antes de reproducir = un solo hilo (GetBarriers: tras la primera transicion las demas no ponen barrera;
  backing.state.layout queda siempre en la de destino). WeavePayImageDebts (weaveImageDebts.cpp): fase 1 comprueba sin
  tocar (vivo, generacion, vista, HTile, dispersa); fase 2 paga en orden con las llamadas reales.
- Enlace del draw por worker: Image::Binding() (overlay del worker; sin weave, `binding`). FindTexture sin crear como
  FindImage (dispersa permitida si EnsureSparseLevels no haria nada). Losas por worker: 32 x (DescriptorHeap propio +
  StreamBuffer de 256 KiB); vuelven con Result::used_tick.
- Riesgo b) revisado: el worker NO coge el mutex del renderizador (abrazo mortal con Hold + fila); GetImage/try_get bajo
  m_lock; diagnosticos sin candado fuera del worker; KYTY_GENERAL_GUEST -> KeepsOut. Bug cazado por la simulacion:
  ResetBindings del worker daba dos notas de bindless a una imagen repetida en la lista (corregido).
- Simulacion tools/weave-b/sim-deudas/run.sh (weave-debts.h, weave.h/.cpp REALES; 8 workers, GPU con ticks y
  comprobacion de bytes de losas): 1 M parcelas, 16 M draws: 694 960 aceptadas (69,5 %), 305 040 desconfiadas,
  0 diferencias (draws, barreras por subrecurso, estado final, notas, HTile), 0 losas pisadas. TSan 0 avisos. Apagado: 0.
- Syntax-only Linux 0 errores, mingw solo pthread.h:236 (base). apagado-identico.sh OK (+ sim-deudas/llamadores.py).
- PENDIENTE para 2h: llamar WeavePayImageDebts antes de reproducir y poner Result::used_tick. Riesgos: si RefreshImage
  recrea la vista entre fase 1 y 2, el pago falla a medias y el hilo GPU repite FindTexture (idempotente); Destroy espera
  CurrentTick()-1 (no el maximo tick de las losas).

## HECHO: piezas (2g)-(2j): EL WEAVE ARRANCA (KYTY_WEAVE=1)
- Interruptor: `Weave::ReadSwitches()` en main (antes de los defaults de Frank): KYTY_WEAVE=1, KYTY_WEAVE_WORKERS (1-8;
  si no, 8 con >=24 CPUs logicas, 6 con 16, 4 con 10; menos de 10: se queda apagado), KYTY_WEAVE_CALLS (16-1024, 128).
  ApplyStartGates de Wolverine (sin scout/table-xpr/native-xpr del fork). Sin KYTY_WEAVE=1 no lee ni escribe nada mas.
- (2i) Con el weave, en el entorno a "0": KYTY_BARRIER_SKIP, KYTY_EMU_BARRIER_SKIP, KYTY_BARRIER_SINK, KYTY_BUF_SINGLE,
  KYTY_TEX_OFFLOAD, KYTY_SUBMIT_KICK, KYTY_SRT_EARLY_READBACK, KYTY_MULTI_DRAW_REPLAY, KYTY_DRAW_PIPE, KYTY_ASYNC_THREAD
  (una linea "Weave: ... off with it"). Bindless y oclusion: el worker desconfia (puertas de 2e/2f). Con
  KYTY_SYNC_TOGGLE_MODE=async el weave no arranca (linea). Texture-offload del fork: NO traido.
- (2g) Lector `src/graphics/guest_gpu/weaveTurn.cpp` + `src/local/weave-cut.h` (Cut::Run, texto compartido con la
  simulacion): GuestGpu::Enqueue numera los envios graficos de la cola 0 (Submission::weave_seq) y los da al lector
  (Weave::PushFeed; Feed::owned con KYTY_COPY_SUBMISSIONS; reset tras un punto de suspension). El lector copia el envio
  por la vista de respaldo dentro de una lectura vigilada (PageManager::BeginWatchedRead/EndWatchedRead; TryReadBacking si
  hay varios mapeos), lleva su CommandProcessor con los manejadores reales de registros (y CLEAR_STATE / NOP de estado
  de contexto, como CpOpClearState/CpOpContextState) y corta parcelas de ShortestParcel(16)-128 draws directos; corta en
  todo lo que el worker no toma (dispatch, barreras, saltos, predicados, tipo 0, relleno). Se pone en paso (protocolo
  want/done: el hilo GPU publica su estado al empezar el envio que el lector pide) al arrancar, tras hueco, reinicio, un
  salto a otro bufer / CONTEXT_CONTROL / registros indirectos, o cuando el hilo GPU vio registros distintos.
  Start en el primer envio (DrawBodies::Prepare, el procesador del lector, Weave::Start); Shutdown al parar el hilo GPU.
- (2h) Empalme (hilo GPU, ProcessPm4 antes del manejador, solo cola 0): Cut::Match abre la parcela cuyo primer draw es
  este paquete (las de envios anteriores o ya pasadas: "tarde"). Espera al worker mientras avanza (max 4 ms) y comprueba
  EN ESTE ORDEN: resultado entero; comandos iguales (memcmp de la copia del lector con el bufer vivo); registros y estado
  de draw (CommandProcessor::WeaveDrawDifference = SameDrawState + registros R, sin contadores CE/DE, aplazamiento de
  CompleteDraw ni oclusion sintetica; da el nombre del miembro); WeaveProgramReadsStill; cada bufer (GetBufferIfLive,
  RegisteredSince(epoca del worker) y la misma ObtainBufferNoCreate: mismo bufer y desplazamiento, nada que subir;
  FindBuffer: mismo RegisteredBuffer); cada imagen (StillResolved con ResolutionEpoch del worker, RefreshAtCommit);
  WeavePayImageDebts. Acepta: CommandScheduler::SpliceChunks (como SubmitRecorded: EndRendering, ReplayList en el hilo de
  grabacion, mueve CommandSerial/ComputeStateSerial/SpliceSerial), used_tick = CurrentTick (la losa vuelve con el),
  BufferCache::WeaveCommitUse (last_use_tick + TouchBuffer) y TextureCache::TouchSpeculated. Cut::Spliced marca el tramo
  [first, end): sus draws (DrawIndex, DrawIndexAuto) solo pagan Occlusion::NoteGuestDraw y CompleteDraw; los registros
  del tramo los aplica el hilo GPU como siempre. Si algo no coincide: PassParcel y el hilo GPU hace sus draws como antes.
  El worker apunta sus buferes (WeaveTurn::NoteBufferUse en las ramas de worker de ObtainBuffer/FindBuffer) y las
  epocas al empezar (Result::buffer_uses, buffer_epoch, image_epoch).
- (2j) Cada 5 s (en el primer trozo de un envio): `[weave] 5.0 s: parcelas cortadas N, abiertas, aceptadas, desconfiadas
  (% aceptadas); draws aceptados por fotograma; motivos: los 5 primeros (p. ej. registros:m_ctx, bufer-al-empalmar:subida,
  pipeline-no-creado, sin-worker, worker-tarde, tarde...); lector: envios, draws vistos, en parcelas, tramos cortos, en
  paso, sin paso, sin leer; descuadres` y `[fps-juego] X (flips del juego en 5 s)` (sceVideoOutSubmitFlip y flips de GPU).
  "descuadres" tiene que ser 0 siempre (draws del tramo != draws del worker = error).
- Simulacion `tools/weave-b/sim-camino/run.sh [envios]` (weave.h/.cpp, weave-walk.h y weave-cut.h REALES; hilos reales del
  weave; juego enviando con cabeceras PM4 reales y reescribiendo envios, escritor de memoria, cache cambiando bajo Hold,
  registros que solo cambia el hilo GPU, saltos, suspensiones): 20 000 envios, 2,13 M draws, 13 035 parcelas aceptadas
  (88 484 draws empalmados), 0 DIFERENCIAS, 0 descuadres. Errores metidos (3 000 envios): 1 sin comparar comandos 4 dif.;
  2 sin comparar registros 1 536; 3 sin revalidar lecturas 21; 4 sin revalidar la cache 18; 5 tramo mal contado 791
  descuadres. TSan (g++): 0 avisos.
- Syntax-only (syn4.sh): 18 .cpp, Linux 0 errores nuevos (main.cpp KYTY_VERSION: base); mingw solo pthread.h:236 y
  pageManager.cpp sysconf (base).
- Apagado = identico: apagado-identico.sh ampliado (weaveTurn/weave-cut solo tras Enabled/Active o ramas de worker;
  apagado.py quita las puertas Active/Enabled/weave_seq/found_id en los dos lados y compara con 61d1fe554 y 419e12b5d;
  ReadSwitches sale sin KYTY_WEAVE=1; m_splice_serial solo en los 3 empalmes).
- RIESGOS (lo que solo dira la partida): (1) el % aceptado: si los motivos dominantes son "registros:<miembro>" el lector
  no sigue algun paquete (anadirlo a StateOnly o a LosesStep); "tarde"/"sin-worker"/"worker-tarde" = el lector o los
  workers no van por delante (los envios de Wolverine pueden venir en saltos INDIRECT_BUFFER: el lector no los sigue,
  solo corta el bufer del envio). (2) estado del executor del hilo GPU no ligado a CommandSerial/SpliceSerial que un
  empalme deje viejo (la imagen lo diria: parpadeo o draw que falta justo tras un tramo empalmado). (3) RefreshAtCommit y
  WeavePayImageDebts pagan antes de saber si el resto pasa (idempotente: el hilo GPU lo repetiria igual). (4) sin la
  maquina: nada de esto se ha ejecutado con Vulkan; si sale cualquier error grafico, KYTY_WEAVE=0 vuelve a la base.

## ARREGLO: pantalla negra de la primera prueba real (17/12, exe f375f9dd5, KYTY_WEAVE=1)
- CAUSA: `BufferCache::RefineWithWriteBitmap` coge `m_dirty_ranges_mutex` (std::shared_mutex, NO recursivo) al principio
  (`std::unique_lock lock`) y, con Weave::Active(), lo volvia a coger antes de restar `m_gpu_modified_ranges` (anadido en
  2d, bb8f0481a, creyendo que la resta iba sin candado). En Windows (SRWLOCK) el hilo se bloquea a si mismo para siempre
  y deja el candado cogido: el hilo GPU se para en la primera lectura de lo que escribe un dispatch (el log: CS 1..5 y
  ningun [weave] mas; sin "Weave: the GPU thread has waited", que habria salido si fuera un Hold). En Linux glibc lanza
  "Resource deadlock avoided". Arreglo: la resta ya va bajo `lock`; se quita el segundo candado.
- Red de seguridad: Hold::Open que espera a un worker dentro de un draw mas de 50 ms -> `Weave::CutShort`: linea
  "[weave] espera-cortada", el lector y los workers paran (Stopping) y el hilo GPU lo hace todo. El empalme (Open) ya deja
  de esperar a los 4 ms y hace los draws el: cuenta en "esperas cortadas" de la linea [weave].
- Log de arranque: "[weave] arranque: primer envio de la cola 0 en el hilo GPU", "lector vivo", "el lector ve su primer
  envio", "N/N workers vivos".
- sim-camino: ESCENARIO=computo (3/4 de los envios solo dispatches), m_dirty_ranges_mutex modelado (hilo GPU en
  exclusiva en cada dispatch, workers en compartido), Holds en dispatches, vigia (COLGADO si el hilo GPU no avanza 20 s),
  BUGX=6 repite el doble candado (cazado), LENTO=1 (draws de 80 ms: espera-cortada y termina igual).

## HECHO 17/12: recorte de parcelas, indirectos en el worker, imagen nula, programa ocupado (log 3bda40417: 0 aceptadas)
Log real (presentacion, exe 3bda40417): ~440 parcelas abiertas/5 s, 0 aceptadas; motivos textura-escritura ~290,
imagen-nula ~130, programa-ocupado ~15; tramos cortos ~25 000 (mas de la mitad de los draws fuera de parcelas).
- CAUSAS: textura-escritura = TextureCache::WeavePeekView kind 0 con desc.type != Texture (FindTexture de una imagen
  de escritura de shader, regla de 2f-b); imagen-nula = FindImageNoCreate con direccion 0 (el hilo GPU usa
  GetNullImage, que crea); programa-ocupado = try_lock del walk_mutex del programa cogido por otro hilo; tramos cortos
  = cada 0x9F/0x63/0x64 cerraba la parcela (el worker no los tomaba). Y la causa comun: UN draw rechazado tiraba la
  parcela ENTERA.
- RECORTE (Walk::RunCut, weave-walk.h; weave-draw.cpp Make): si un draw (o registro) se rechaza con draws hechos, el
  worker vuelve a traducir desde cero solo [first, final del ultimo draw hecho) (grabacion, deudas, buferes, lecturas,
  losa y executors limpios; como mucho 4 vueltas, `stop` siempre baja). Result::splice_end / cut_reason; el empalme
  (weaveTurn.cpp Open) compara comandos y cubre solo [first, splice_end) (Cut::Spliced.end); lo de despues lo hace el
  hilo GPU como siempre. "soltada" no se recorta. Asi textura-escritura (y cualquier otro motivo) ya no pierde los draws
  de antes. (La transicion como deuda del fork queda para despues: la regla de un estado por imagen se mantiene.)
- INDIRECTOS EN EL WORKER: Walk::Kind::Indirect (0x9F/0x63/0x64, 5 dwords, sin predicado). El lector los aplica y la
  parcela SIGUE (Cut::Run); el worker los aplica con WeaveTurn::WorkerRegisterIndirect (misma ApplyRegisterIndirect,
  lista leida con TryReadGpuCleanBackingWeave y apuntada con sus bytes en el ReadLog de la parcela: el empalme la
  vuelve a leer con WeaveProgramReadsStill; si cambio: "programa-cambiado"). Si no puede: recorte.
- IMAGEN NULA: FindImageNoCreate devuelve la de m_null_images (bajo m_lock, solo lectura) si el hilo GPU ya la creo;
  si no existe, imagen-nula como antes (y recorte).
- PROGRAMA OCUPADO: hasta 64 try_lock con yield (nunca espera en el mutex: sin abrazo mortal con Hold).
- LOG: linea [weave] con "draws aceptados N (por fotograma X)" y "motivos de desconfianza" con % (8 primeros + otros);
  linea nueva "[weave] recortadas N de M aceptadas (draws dejados al hilo GPU K); motivos del recorte: ...".
- SIMULACION sim-camino (weave-walk.h/weave-cut.h/weave.cpp REALES; workers con recorte real y 0x9F/0x63 propios):
  20 000 envios: 18 426 aceptadas / 124 202 draws empalmados (antes 13 035 / 88 484), 0 DIFERENCIAS, 0 DESCUADRES;
  200 000 envios 0/0; ESCRIBE_TABLAS=1 y =2 (=2: el juego reescribe una lista de la parcela justo antes de abrir: 183
  rechazos, 0 dif.). Errores metidos: 1-5, 7, 8 cazados como antes; 9 (empalme con la parcela entera tras recortar)
  105 dif./22 descuadres; 10 (worker sin apuntar la lista, ESCRIBE_TABLAS=2) 30 dif.; 11 (sin recorte) control OK.
  TSan 0 avisos. sim-worker: no enlaza en la base (LocalPlatform), solo se anadio Indirect a sus Ops.
- syn4: Linux 0 errores; mingw solo pthread.h:236 (base). Simbolos: WorkerRegisterIndirect definido en weaveTurn.cpp
  (nm). apagado-identico.sh OK (el bloque de la imagen nula va entre marcas "(2f-b) solo weave").

## HECHO 17/12 (2): textura-escritura y subida como deuda, contadores (log 7f11c1768: 485 parcelas/5 s, 0 aceptadas)
- CAUSA textura-escritura (comprobada dos veces): NO es la historia de la imagen. `desc.type == Storage` sale de
  `ResolveTexture` (descriptors.cpp ~998: `storage = resource.written`) y `resource.written` lo pone
  `ResourceTracking.cpp` Merge (~3883) solo si el shader de ESTE draw tiene un store/atomico sobre ese recurso. Es
  escritura real en el draw; la regla de 2f-b (WeavePeekView kind 0) la rechazaba siempre, y weave-debts.h tambien
  ("imagen-escrita"). Como casi cada parcela tiene un draw con UAV al principio, fallaba en el draw 0 (0 recortadas).
- ARREGLO (la solucion del fork, deuda en orden): WeavePeekView deja pasar Storage (el pago hace la FindTexture real:
  OffloadGuard, MarkGpuModified, CommitGpuWrite, TrackImageDownload). Ledger::NoteTransit deja una escritura de shader
  solo en GENERAL con lectura/escritura de shader y con todas las transiciones de esa imagen en el MISMO draw
  ("imagen-escrita-dos-draws" si no): pagada al principio, su barrera solo adelanta draws que no tocan la imagen.
  Empalme: CheckWrites rechaza si la imagen escrita solapa otra imagen o un bufer de la parcela ("escritura-solapada",
  "escritura-solapa-bufer": el hilo GPU refrescaria/sincronizaria lo solapado despues de la escritura). RebindImages:
  el worker ya no escribe image.usage (si el uso aun no esta puesto: KeepsOut "uso-nuevo").
- CAUSA subida: WeaveBufferMiss::Modified (ObtainBufferNoCreate: region CPU- o GPU-modificada), no el anillo lleno (eso
  seria "anillo-lleno"/"subida-stream"). En el hilo GPU, ObtainBuffer toma para una lectura de <=16 KiB CPU-modificada y
  sin GPU-modificada el ATAJO del stream buffer (memcpy de la memoria del juego, sin tocar la cache).
- ARREGLO: BufferCache::WeaveStreamCopy (weaveTurn.cpp) hace el mismo atajo en el anillo de la losa: bytes leidos con
  TryReadGpuCleanBackingWeave y apuntados en el ReadLog (el empalme los relee: "programa-cambiado"); uso `streamed`; al
  empalmar WeaveStreamStill (no compartido, no tex-offload, no GPU-modificada) o "subida-al-empalmar". Lo demas sigue
  siendo "subida" y se cuenta por que.
- LOG nuevo: "[weave] fallo en el draw (primera vuelta del worker): 0, 1-3, 4-15, 16+"; "[weave] escritura:" (busquedas,
  imagenes distintas, nulas, objetivo de color, profundidad, tamanos, 4 formatos); "[weave] subida:" (copiadas a la losa
  y rechazadas por motivo); "[weave] tramos cortos: draws N; cerrados por: <opcode> ...".
- TRAMOS CORTOS: el log da ~40 000 draws en ~32 000 tramos (1,25 draws por tramo) y dispatches/f 2340 frente a draws/f
  2200: casi cada draw va entre dispatches. No se amplia nada a ciegas: la linea nueva dice que paquete los cierra.
- COSTE: con 0 aceptadas el worker ya deja la parcela en el primer rechazo (RunCut no repite si no hay draws hechos).
  No se toca nada sin medida: la siguiente partida dira cuanto se acepta.
- SIMULACION: sim-deudas (Ledger REAL) con SIM_STORAGE=8: 200 000 parcelas, 33 299 aceptadas (15 321 con escritura de
  shader), 0 diferencias de draws/barreras/final, 0 barreras movidas sobre un uso (comprobacion nueva de posicion);
  BUGX=6 (sin la regla de un draw) 120 movidas, cazado; BUGX 1-4, 7 cazados como antes; TSan 0 avisos. sim-subida
  (nueva, ReadLog REAL, juego escribiendo a la vez, escrituras/sincronizaciones/descargas de la GPU): 200 000 parcelas,
  59 577 aceptadas, 36 250 lecturas copiadas a la losa, 0 diferencias; BUGX=1 (sin GPU-modificada al empalmar) 227 y
  BUGX=2 (sin releer bytes) 181, cazados; TSan 0 avisos. sim-camino 20 000 envios 0/0.
- syn4 Linux 0 errores, mingw solo pthread.h:236 (base). Simbolos (nm): todo definido. apagado-identico.sh OK (bloques
  "(17-12) solo weave" anadidos a apagado.py; la subida pequena vive en weaveTurn.cpp).

## HECHO 18/12: subida grande, vaciados parciales, marcadores, SET_BASE y ola del CS (log c29db6c9f: 556 parcelas, 0 aceptadas)
Log (presentacion): subida 90 % (mas de 16 KiB 445, GPU-modificada 79), registros:m_sh_ctx 40, programa-ocupado 9,
registros:m_draw_indirect_args_base_addr 4; tramos cortos cerrados por 0x10 14 168, 0x46 8 822, 0x11 299, 0x50 147.
- OPCODES (pm4.h): 0x10 NOP (con codigo propio R: marcadores 0x0B/0x0C, ACQUIRE/RELEASE_MEM 0x14/0x18, flip 0x17...),
  0x46 EVENT_WRITE (log [mesh-args-scan]: 0x407 = CS_PARTIAL_FLUSH y 0x410 = PS_PARTIAL_FLUSH, indice 4; TriggerEvent ->
  EmitPartialFlushBarrier: una barrera y nada mas), 0x11 SET_BASE (CpOpSetBase: base de argumentos indirectos), 0x50
  DMA_DATA (copia/relleno de memoria: sigue cortando).
- SUBIDA: WeaveStreamCopy copia a la losa hasta SlabRingBytes (256 KiB) en vez de 16 KiB (alineacion max(uniforme,
  almacenamiento)). El hilo GPU, por encima de 16 KiB, sincroniza el bufer de la cache con los mismos bytes (region solo
  CPU-modificada); el worker no toca la cache, los bytes van enteros al ReadLog (relectura en el empalme) y
  WeaveStreamStill. Lo que no cabe: anillo-lleno -> recorte. Memoria: losas sin cambio (0 MiB); ReadLog con su tope de
  siempre (4 MiB por worker). Linea [weave] subida: "de mas de 16 KiB N".
- REGISTROS m_draw_indirect_args_base_addr: el lector cortaba en SET_BASE (0x11) sin aplicarlo y seguia en paso.
  Ahora Walk::Classify lo da como Register (solo con 4 dwords, indice 1, tipo <=1: lo demas seria EXIT): lo aplican el
  lector y el worker con CpOpSetBase y la parcela ya no se corta ahi.
- REGISTROS m_sh_ctx: DispatchDirect/DispatchIndirect hacen m_sh_ctx.SetCsWaveSize (graphicsRun.cpp ~4547/4646); el
  lector cortaba en el dispatch sin aplicarlo. Ahora StateOnly lo aplica (como DrawPrepScanner); dispatch o SET_BASE con
  predicado: pierde el paso (Cut::LosesStepPredicated).
- 0x46: Walk::Kind::Flush (EVENT_WRITE de 2 dwords, tipos 7/0xF/0x10). El lector no cambia nada; el worker graba la
  misma barrera (CommandProcessor::WeaveFlushBarrier: EndRendering + barrera completa, sin el mutex del renderizador)
  en su sitio; si hay KYTY_PRECISE_FLUSHES, ventanas de SyncToggle o capas skip/sink: recorte ("evento-toggle"/"evento-
  capa"). Hilo GPU: TriggerEvent dentro del tramo empalmado (WeaveTurn::SplicedFlush) no graba la barrera (si el
  DrainProtectionHelper). Otros eventos siguen cortando.
- 0x10: NOP de marcadores (R 0x0B/0x0C) -> Skip (el hilo GPU los sigue haciendo: solo registro, PassCost, BlackBox y el
  nombre que mira la imagen sin HUD antes de cada dispatch). Los demas NOP con codigo siguen cortando; linea nueva
  "NOP por codigo" en [weave] tramos cortos para ver cuales quedan.
- programa-ocupado: tras los 64 try_lock, sigue con try_lock + ceder hasta 300 us (nunca espera en el mutex).
- SIMULACION sim-camino (weave-walk.h/weave-cut.h/weave.cpp REALES) con EVENT_WRITE, marcadores, SET_BASE y dispatch de
  ola; comprueba el FLUJO GRABADO entero de cada envio (draws y barreras, cada uno una vez y en su orden): 200 000 envios,
  1 017 752 eventos (20 750 grabados por workers), 0 DIFERENCIAS, 0 DESCUADRES, 0 flujos distintos. ESCRIBE_TABLAS=2 y
  ESCENARIO=computo OK. Errores metidos: 12 (barrera doble) 1 532 flujos distintos; 13 (worker sin barrera) 647; 14
  (barrera al final del tramo) 635; 16 (worker sin SET_BASE) 553 dif.; 15 (lector sin ola) solo mas rechazos
  "registros" (control); 1-5, 9 cazados como antes. TSan 0 avisos. sim-subida con lecturas grandes: 200 000 parcelas,
  0 diferencias; BUGX 1 (241), 2 (140), 3 (ReadLog con media copia: 3) cazados; TSan 0 avisos. sim-estado 0/0.
- syn4 Linux 0 errores; mingw solo pthread.h:236 (base). apagado-identico.sh OK (SplicedFlush/WorkerFlush/WeaveFlushBarrier
  anadidos). Macros de Windows revisadas en lo nuevo (sin min/max/small/near/far/interface como nombres).

## PENDIENTE EXACTO del camino 2
(2d)-(2j) HECHO. Siguiente, segun el log de la partida: los motivos [weave] principales. Pedido para despues de 2h:
relajar ObtainBufferNoCreate para una region modificada por la GPU que no cambia hasta el empalme (motivo "subida"),
solo con una simulacion con el empalme real que de 0 lecturas viejas.


## (18/12 b) COSTE del weave (f36594bc3: 21 FPS frente a 28 de c29db6c9f)
- Causa por el codigo: el hilo GPU ESPERA al worker en WeaveTurn::Open (hasta 4 ms por parcela mientras avanza) y
  el worker de f36594bc3 tarda mas: insiste 300 us en el walk_mutex de un programa (try_lock + ceder) y, al cogerlo,
  el hilo GPU (lock_guard en pipelineCache.cpp, 6 sitios) se queda esperando a que el worker recorra el plan (con
  lecturas de hasta 256 KiB). Las copias grandes NO son el coste: los rechazos (>256 KiB, GPU-modificada) salen antes
  de leer nada, y lo copiado son 306 KiB en 5 s.
- Arreglo: (1) el hilo GPU no espera nunca al worker: parcela no terminada al llegar -> "worker-sin-terminar" y la hace
  el; (2) fuera la espera extra de 300 us (BusyMicros): vuelve a 64 try_lock; (3) linea nueva "[weave] coste por
  fotograma": ms del hilo GPU en Open (abrir/comprobar/empalmar/rechazar), ms esperando walk_mutex (GpuWalkLock, solo
  con Weave::Active()) y ms de los workers (suma); (4) "[weave] tramos cortos: EVENT_WRITE por tipo" (que eventos
  quedan cortando tras los vaciados parciales).
- Sin hacer (pendiente, una cosa cada vez): subida como deuda (2) y ACQUIRE_MEM/RELEASE_MEM (3). RELEASE_MEM (R 0x18,
  CpOpReleaseMem) NO es solo barrera: escribe la etiqueta/valor en memoria, interrupciones y BufferFlush -> sigue
  cortando. ACQUIRE_MEM (R 0x14, CpOpAcquireMem): no-op con DispatchSync, si no EmitGlobalBarrier -> se puede tratar
  como el vaciado parcial. 0x15 DISPATCH_DIRECT (computo), 0x24 DRAW_INDIRECT (argumentos en memoria de la GPU).
- Simulacion: sim-camino 3x200k normal, 3x200k ESCRIBE_TABLAS=2, 3x200k ESCRIBE_TABLAS=2 ESPERA_GPU=1 (la espera
  antigua): 0 diferencias, 0 descuadres, 0 flujos distintos. TSan (3 variantes) 0 avisos. sim-subida 100k 0 dif.
  El fallo intermitente de ESCRIBE_TABLAS=2 no salio en 6 tandas. sim-worker no enlaza ya antes (ProcessCpusIdleTime).
  syn4 Linux 0; mingw solo pthread.h:236 (base). apagado-identico OK (apagado.py: GpuWalkLock == lock_guard).

## (18/12 c) SUBIDA COMO DEUDA, IMAGEN ESCRITA EN VARIOS DRAWS, ACQUIRE_MEM Y EVENTOS DE CACHE
Dato (exe 06f3f93a5, presentacion): 28-29 FPS, coste resuelto (hilo GPU 0,09 ms/f, workers 0,38 ms/f); 512 parcelas
abiertas en 5 s, 39 aceptadas y las 39 recortadas en el draw 0-1 por "imagen-escrita-dos-draws"; desconfianza "subida"
95 % (mas de 256 KiB 388, GPU-modificada 75); tramos cortos cerrados por NOP R0x14 4089, R0x18 6095, EVENT_WRITE 0x39
8141 y 0x2C 1093, DISPATCH_DIRECT 1002, DRAW_INDIRECT 751.
- QUE BUFERES SON (codigo): un draw del worker toma buferes de lectura por ObtainBuffer en dos sitios:
  descriptors.cpp:388 (los V# de los shaders: buferes de almacenamiento/uniformes de solo lectura, no "formatted") y
  renderDraw.cpp:1863 (los rangos de vertices fusionados de un draw, recortados con ClampRangeSize). Los de mas de
  256 KiB CPU-modificados son estos rangos de vertices fusionados y los V# grandes que el juego reescribe por la CPU
  cada fotograma ([sync-stats]: binds de 1-16 MiB ~6.800 y de 16-256 MiB ~40.000 por 200.000); en el hilo GPU van por
  SynchronizeBuffer del bufer de la cache (el atajo del stream buffer es solo hasta 16 KiB). Los GPU-modificados son
  buferes que escribio un dispatch de computo antes (ObtainBuffer escrito -> MarkGpuWritten) y que el draw lee como V#
  o vertices; en el hilo GPU la lectura llama igual a SynchronizeBuffer (puede copiar desde imagenes o esperar: el hilo
  GPU lo sigue haciendo el, en orden). El texel (formatted) y los escritos siguen cortando (no cambian).
- ARREGLO 1, subida como deuda (bufferCache.cpp ObtainBuffer en un worker, weaveTurn.cpp CheckBuffers/PayBufferDebts):
  region modificada -> si es lo que el hilo GPU copiaria al stream buffer (<= 16 KiB, solo CPU) sigue la copia a la
  losa; si no, el worker NO copia: ObtainBufferNoCreate(..., &modified) da el bufer y desplazamiento de la cache y se
  apunta {id, vaddr, size, debt}. Al empalmar, el hilo GPU (en orden, antes de reproducir y antes de las deudas de
  imagen) comprueba bufer vivo (GetBufferIfLive), RegisteredSince y la misma busqueda (mismo bufer, desplazamiento e
  id; si no: rechazo) y paga con WeavePayBufferDebt = SynchronizeBuffer(bufer, vaddr, size, lectura), lo mismo que
  ObtainBuffer en el draw. Tambien paga una region que se modifico despues de la lectura del worker (antes era rechazo
  "bufer-al-empalmar:subida"). Por que da lo mismo: ningun draw de la parcela escribe buferes (ObtainBufferWritten
  corta) y una imagen escrita no puede solapar un bufer de la parcela (CheckWrites): sincronizar antes del primer draw
  deja los mismos bytes que en su draw. Linea nueva: "[weave] subida como deuda: apuntadas N (GPU-modificadas M),
  pagadas por el hilo GPU P".
- ARREGLO 2, "imagen-escrita-dos-draws" (las 4 R32Uint: weave-debts.h NoteTransit/InPlaceReads, image.cpp Transit en un
  worker, weaveImageDebts.cpp): una imagen escrita (general, lectura/escritura de shader) en varios draws se deja si
  todas sus transiciones tienen la misma disposicion, acceso, rango, guest y VkImage. La primera (y las de su draw) se
  paga al principio; las de los draws siguientes son "en su sitio": el worker graba la barrera de Image::GetBarriers en
  un solo hilo (origen = destino = etapa y acceso de la parcela, general->general; una por subrecurso si el rango es
  parcial, si no una entera; ninguna si KYTY_GUEST_STORAGE_REPEAT la quita), tras EndRendering de su grabacion, y el
  pago no las repite. Al empalmar: InPlaceReads (ni textura muestreada, ni objetivo, ni bindless de esa imagen en la
  parcela: "imagen-escrita-y-leida") y la misma VkImage ("imagen-otra-memoria").
- ARREGLO 3, tramos (weave-walk.h Classify, weaveTurn.cpp WorkerFlush, pm4Handlers.cpp CpOpAcquireMem, graphicsRun.cpp
  TriggerEvent): ACQUIRE_MEM (NOP R 0x14 cabecera 0xC0061050 y 0x58 cabecera 0xC0055800) -> el worker graba la misma
  barrera global (WeaveFlushBarrier = EmitGlobalBarrier) salvo con DispatchSync (sigue cortando:
  "acquire-dispatch-sync"); el hilo GPU, dentro del tramo empalmado, no la graba.
  EVENT_WRITE 0x2C = DB_META_WB_INV (DbMetadataWritebackInvalidate): en TriggerEvent es EmitGuestBarrier (barrera global
  salvo KYTY_NO_GUEST_BARRIERS) y nada mas -> como el vaciado parcial, igual que sus hermanos del mismo case (0x16,
  0x31, 0x2A, 0x2E), con indice 0 o 7 (otro: EXIT en el hilo GPU, aqui corta). EVENT_WRITE 0x39 = ZPASS_DONE (volcado
  del contador de oclusion, 4 dwords): escribe el resultado en memoria del juego (Occlusion::Dump o el resultado
  sintetico) -> NO es solo barrera, sigue cortando. RELEASE_MEM (R 0x18) sigue cortando.
- SIMULACION: sim-camino (ACQUIRE_MEM 0x14/0x58, eventos de cache con indice valido e invalido, 0x39 que corta, y
  contenido de buferes en memoria/subido con deudas) y sim-deudas (escrituras de una imagen en varios draws con
  barreras en su sitio, por subrecurso y por draw, y prueba directa de InPlaceReads y de rango distinto). Errores
  metidos: sim-camino 17 (el hilo GPU graba tambien el ACQUIRE en el tramo), 18 (el worker no graba el 0x2C), 19 (el
  hilo GPU no paga las deudas), 20 (paga solo las apuntadas, no la region modificada despues); sim-deudas 10 (el worker
  no graba la barrera en su sitio), 11 (el pago la repite), 12 (la graba al final), 13 (cree que no hay barrera), 14
  (sin InPlaceReads): todos dan FALLO. apagado.py: el parametro `bool* modified` y los bloques "(18-12c) solo weave".
  Resultados: sim-camino 3x100k normal, 3x100k ESCRIBE_TABLAS=2, 3x100k ESPERA_GPU=1, 3x100k las dos: 0 diferencias,
  0 descuadres, 0 flujos distintos, contenido de buferes distinto 0 (deudas pagadas en todas). sim-deudas 3x100k y
  SIM_RUN=1 100k: 0 diferencias de draws, barreras, final, movidas, fuera de su sitio; ~17.000 barreras en su sitio por
  tanda. TSan: sim-camino ESPERA_GPU=1 (OK), ESCRIBE_TABLAS=1 y =2 (0 avisos; dan FALLO solo por cobertura: con TSan
  casi no se aceptan parcelas y no se paga ninguna deuda, 0 diferencias), sim-deudas 0 avisos. syn4 Linux 0; mingw solo
  pthread.h:236 (base). apagado-identico.sh: APAGADO = IDENTICO.

## CMD (texto de WEAVE.cmd para I:\WOLVERINE\CMD; el log en I:\WOLVERINE\Wolverine PC\logs-partidas). En el lanzador:
## reescalador NINGUNO y frame generation APAGADA; medir en la presentacion del juego; en el log buscar [weave] y [fps-juego].
```
@echo off
rem WEAVE.cmd - Wolverine con el render multihilo (weave). Medida en la presentacion, sin DLSS ni FG.
setlocal
set KYTY_WEAVE=1
echo ==== Puesto: KYTY_WEAVE=%KYTY_WEAVE% ====
if not "%KYTY_WEAVE%"=="1" (echo ERROR: KYTY_WEAVE no quedo puesto & pause & exit /b 1)
echo En el lanzador: reescalador NINGUNO y frame generation APAGADA. Medir en la presentacion del juego.
cd /d "I:\WOLVERINE\Wolverine PC"
start "" /wait "Wolverine.exe"
if not exist "I:\WOLVERINE\Wolverine PC\logs-partidas" mkdir "I:\WOLVERINE\Wolverine PC\logs-partidas"
set "H=%time:~0,2%"
set "H=%H: =0%"
copy /y "I:\WOLVERINE\Wolverine PC\wolverine.log" "I:\WOLVERINE\Wolverine PC\logs-partidas\weave-%date:~-4%%date:~3,2%%date:~0,2%-%H%%time:~3,2%.log" >nul
echo Log copiado a logs-partidas.
set KYTY_WEAVE=
set H=
echo KYTY_WEAVE borrada: "%KYTY_WEAVE%"
endlocal
pause
```

## (18/12 d) registros:m_sh_ctx = draws indirectos que el lector no seguia
Dato (b66afca22): 40/455 aceptadas, 1219 draws/5 s; registros:m_sh_ctx 55 %, worker-sin-terminar 38 %.
- CAUSA (codigo): DRAW_INDIRECT 0x24/0x25 y DRAW_INDIRECT_MULTI 0x2C / DRAW_INDEX_INDIRECT_MULTI 0x38 (el "0x2C" de los
  tramos es este draw, no un EVENT_WRITE) cambian el estado en el hilo GPU: m_start_instance_register, m_num_instances(_args)
  y SGPR de usuario (indice de draw y WriteIndirectStartInstance, con argumentos de memoria). El lector los cortaba sin
  aplicarlos -> la siguiente parcela abria con m_sh_ctx distinto. Ademas DrawIndex/DrawIndexAuto toman las instancias
  pendientes (NumInstances).
- ARREGLO: CommandProcessor::WeaveFollowDraw (weaveTurn.cpp) en el lector: mismo efecto en el estado, leyendo los
  argumentos con lectura vigilada; predicado o ilegible -> pierde el paso (LosesStep incluye los draws indirectos). En
  Draw, despues de guardar el estado de la parcela. El empalme sigue comparando todo: un argumento cambiado = rechazo.
- Lineas nuevas: "registros:m_sh_ctx que difieren" (top 5 con registro PM4), "worker-sin-terminar: hecho por cuartos,
  us desde que se tomo, draws/parcela", draws indirectos seguidos.
- Simulacion sim-camino (draws indirectos y pendientes modelados): 3x100k, ESCRIBE_TABLAS=2 3x100k, ESPERA_GPU=1 3x100k:
  0 diferencias, 0 descuadres, 0 flujos distintos (una tanda normal FALLO solo por cobertura: 0 deudas pagadas).
  Errores 21 (no seguir: 225 aceptadas frente a ~5100), 22 (no comparar: 298 dif.), 23 (orden: 3x rechazos), 24 (worker
  sin rechazo: 41 dif.) cazados; 1,2,5,12,16,19 siguen cazados. TSan 0. syn4 0 / mingw base. apagado = identico.
- Picos: los 21 [long-frame] son de carga (t<21 s, buf-create) y el de t=65,8 es el ultimo del log (cierre); los logs
  sin weave tienen los mismos. 0x37 = WRITE_DATA: escribe memoria (y a veces registros de contexto): sigue cortando.

## (18/12 e) RELEASE_MEM, ZPASS_DONE y WRITE_DATA como deuda en orden (ya no cortan)
- CODIGO: CpOpReleaseMem, TriggerEvent 0x39 (Occlusion::Dump / sintetico) y CpOpWriteData no graban nada en el bufer de
  comandos salvo la barrera de RELEASE_MEM (EmitGuestBarrier); lo demas es CPU (memcpy/WriteClean de la etiqueta o los
  datos, volcado de oclusion, CompleteReleaseMemWrite) hecho al recorrer el paquete.
- ARREGLO: Walk::Classify los da como Kind::Flush (el lector no cierra). El worker graba la barrera de RELEASE_MEM en su
  sitio (WorkerFlush; ZPASS/WRITE_DATA no graban nada); el hilo GPU, dentro del tramo, no graba la barrera y hace todo lo
  demas en el MISMO punto del recorrido que sin weave. Empalme: CheckDebtWrites rechaza la parcela si lo que escribe una
  deuda lo toca algun draw del tramo (bufer, imagen, ReadLog de SRT/listas, indices, usos retenidos/anillo, comandos).
- SIGUEN CORTANDO (con motivo en el log): RELEASE_MEM con interrupcion (sel 1/2/4: BufferFlush y senal a la cola),
  data_sel 5 (GDS con SynchronizeGpu), destino/data_sel invalidos, predicado, KYTY_LABELS_AT_COMPLETION=1 (recorte del
  worker); ZPASS con indice/direccion invalidos; WRITE_DATA con destino invalido o direccion nula.
- DISPATCH_DIRECT (0x15) NO: el worker no traduce computo (pipeline de computo, PrepareBda/G6, sincronizacion de recursos
  y barreras de computo del hilo GPU); dejarlo como deuda obliga a grabarlo DESPUES de los draws siguientes del tramo ya
  reproducidos (orden de GPU distinto). Sigue cortando.
- Nota: CompleteReleaseMemWrite (envio cada 32 escrituras) puede caer dentro del tramo: el envio lleva los draws ya
  empalmados (igual que CompleteDraw en los tramos de antes); la etiqueta es memcpy inmediata, no cambia su momento.
- Linea nueva: [weave] deuda en orden: como deuda dentro de parcelas / pagadas en tramos empalmados (solape) / siguen cortando.
- Simulacion sim-camino (etiquetas que el juego espera, escrituras en paginas que leen los draws, interrupciones):
  traduccion EN ORDEN de cada draw empalmado, registro de escrituras (posicion, draws antes, direccion, valor) y envios
  por interrupcion frente al envio sin weave. ESPERA_GPU=1 3x100k, normal 100k, ESCRIBE_TABLAS=2 100k: 0 diferencias.
  Errores 25 (barrera doble), 26 (worker sin barrera), 27 (sin solape: draws distintos), 28 (deudas al abrir: escrituras
  distintas) cazados; 1,12,13,19,22,24 siguen cazados. TSan 0 avisos. syn4 Linux 0 / mingw solo base. apagado = identico.

## (18/12 f) La GPU sube (50 -> 70-85 %) y a veces caen los FPS: render passes partidos en cada empalme
- CAUSA (codigo): SpliceChunks cerraba SIEMPRE el render pass abierto del hilo GPU antes de reproducir, y EndRecording del
  worker cerraba siempre el suyo al terminar. Sin weave esos draws siguen en el mismo pase (BeginRendering vuelve sin hacer
  nada si el estado es el mismo). Cada parcela empalmada = hasta 2 cortes de pase de mas (store + load de los adjuntos en la
  GPU) y la barrera de escrituras pendientes de los draws (FlushDrawWriteBarrier) adelantada. sim-pase con el comportamiento
  anterior (SIM_ERR=5): la mitad de los casos con flujo distinto al de sin weave. No hay vkCmdExecuteCommands (se reproduce
  en el mismo bufer) ni draws repetidos (SplicedDraw) ni barreras dobles (SplicedFlush).
- ARREGLO (src/local/weave-pass.h, context.cpp, commandScheduler.cpp, weave-draw.cpp): el primer BeginRendering del worker,
  sin trabajo grabado antes, no se graba (cabeza diferida); al terminar no cierra un pase abierto: su estado y escrituras
  pendientes pasan al hilo GPU (cola abierta). Al empalmar: mismo pase abierto -> se continua; otro -> End + Begin (lo que
  haria BeginRendering); escrituras pendientes del hilo GPU y el worker cierra el pase dentro -> se corta (cuenta como
  extra: su barrera seria otra). Tras reproducir, el pase del hilo GPU es el que dejo el worker.
- ACQUIRE_MEM con DispatchSync: CpOpAcquireMem no graba nada; el worker cortaba ("acquire-dispatch-sync", 182 de 185
  aceptadas recortadas). Ahora no graba nada y sigue. Esa era la causa de "pagadas en tramos empalmados 0": las deudas en
  orden van despues del ACQUIRE y quedaban fuera del tramo (el contador estaba bien).
- imagen-registrada: StillResolvedExact (rangos exactos del registro) en vez de paginas de 1 MiB (SameBacking pide el mismo
  rango: una imagen en la misma pagina sin tocar sus bytes no cambia la busqueda). Con KYTY_ALIAS_REFRESH=1, paginas.
- imagen-no-creada: no se puede grabar con sustituto (la vista y el descriptor van dentro de lo grabado, y crear la imagen
  es del hilo GPU: subida/limpieza/disposicion inicial antes del draw). Linea nueva con uso, tamano y formato.
- Lineas nuevas: [weave] gpu: render passes extra / barreras extra / draws duplicados por fotograma + flujo con weave;
  [weave] imagen-no-creada por uso.
- Simulacion sim-pase (weave-pass.h real): 3x200k + 3x100k: 0 diferencias sin extra, extras contados exactos, 0 draws con
  otro pase; errores 1-5 cazados; TSan (g++) OK. sim-camino ESPERA_GPU=1 100k OK, TSan 0 avisos. syn4 Linux 0 / mingw
  base. apagado = identico (bloques 18-12f).
## (18/12 g) Aceptados 562/5 s tras 3e99f1d78: "subida" 50 % e "imagen-registrada" 47 %. SOLO MEDIDA (sin arreglo aun)
- Codigo (comprobado dos veces): el recorte (Walk::RunCut) solo actua en el worker y solo si hay draws hechos antes del
  fallo. "subida" sale en el worker; en el log (c7feed22a) "fallo en el draw" da 0: 221, 1-3: 77 -> el 74 % falla en el
  PRIMER draw: no hay nada que conservar. "imagen-registrada" sale en el empalme (CheckImages, hilo GPU): ahi no hay
  recorte (los chunks grabados no tienen puntos de corte por draw; RunCut regraba desde cero en el worker) -> la parcela
  entera al hilo GPU. Con 3e99f1d78 el ACQUIRE_MEM (DispatchSync) ya no corta: las parcelas son mas largas (72,5 draws)
  y meten los draws que leen lo que escriben los dispatches de antes: mas imagenes por parcela -> mas probabilidad de un
  alta/baja encima; antes 182/185 aceptadas se recortaban en el ACQUIRE y empalmaban solo lo de antes.
- "subida" (WeaveStreamCopy rechaza GPU-modificada 276): la region esta modificada y la segunda busqueda (como deuda)
  tambien falla; motivo de esa segunda busqueda: sin medir (hipotesis: bufer-no-creado sobre memoria escrita como imagen).
- Lineas nuevas (solo con el weave): `[weave] subida: busqueda como deuda fallida: <motivo> N; GPU-modificada/solo CPU;
  tamano`, `[weave] imagen-registrada: ya no registrada / log corto / mismo rango / la cubre / dentro / parcial (su rango
  sigue con imagen o ya no) / altas-bajas encima 1, 2-7, 8+ / tamano`, `[weave] ZPASS en desconfiadas: por motivo`.
- ZPASS 11.186 dentro de parcelas y 0 pagados: las 45 aceptadas son pequenas (12 draws) y no llevan ZPASS; la linea nueva
  dice en que desconfiadas caen.
- Verificado: syn4 Linux 0 / mingw base; sim OverlapsSince 3 x 200k 0 diferencias con NoneSinceExact (TSan), error metido
  cazado; apagado = identico (bloque 18-12g; apagado.py y la lista de bufferCache ampliados).

## wolv-weave-c (18/12 e): OPCION B (weave de dispatches). PARTE 1 HECHA: censo de dispatches
Rama `wolv-weave-c` desde 8b7b943a2 (wolv-weave-b sigue aparte en /tmp/wt-weave-b). Pedido: lo primero, medir que fraccion
de dispatches necesita SRT de GPU. No se ha tocado nada de lo que hace el hilo GPU: solo cuenta, y solo con el weave.
- `src/local/weave-dispatch-census.h` (nuevo, sin dependencias del emulador): `Weave::DispatchCensus::Scope` alrededor de
  CommandProcessor::DispatchDirect/DispatchIndirect (graphicsRun.cpp; `Scope(Weave::Active(), indirecto, cola de
  computo)`; el indirecto que llama al directo cuenta una vez). Una clase por dispatch, por prioridad: `rt` (pipeline de
  trazado o compute con BVH: RtCost::UsesBvh, tras la busqueda del pipeline en DispatchDirectRecord/DispatchIndirectRecord),
  `srt-espera` (BeginDispatchDefer/EndDispatchDefer lo suspenden: lo que hoy lleva a WaitSrtDownload), `saltado` (no llego a
  grabar), `srt-gpu` (sonda 1 de cada 8 dispatches: en ReadShaderGuestMemory(Raw)Impl, antes de la cache de paginas,
  IsGpuBufferPending de cada lectura = bytes escritos por la GPU o bajando: un worker no los puede leer limpios),
  `indirecto`, `limpio`. ms del hilo GPU por clase y la espera al SRT (el bloque de WaitSrtDownload, solo con el weave).
- Linea nueva cada 5 s (con el informe [weave]):
  `[weave] dispatches cola grafica: N/f: rt ..., srt-espera ..., srt-gpu ..., indirecto ..., limpio ..., saltado ... (cada
  uno /f, % y ms/f) | necesita SRT de GPU X % (espera + leidos de la GPU, muestra M), sin SRT de GPU Y %` y
  `[weave] dispatches colas de computo: ... | lecturas SRT (muestra) ..., de la GPU % | espera SRT ms/f (esperas, ms cada una)`.
  Y = la fraccion que un worker podria preparar sin esperar (de lo que no es rt ni saltado).
- Coste: sin el weave, nada (Scope con Active() falso no toca nada; apagado = identico). Con el weave: dos lecturas de
  reloj por dispatch y, en 1 de cada 8, IsGpuBufferPending por lectura del SRT (busquedas de intervalos).
- Limite de la sonda: un dispatch cuyo programa se reutiliza sin releer el SRT (delta de dispatch) no hace lecturas y
  cuenta como limpio/indirecto; la clase srt-espera es exacta.
- Simulacion `tools/weave-c/sim-censo/run.sh` (cabecera REAL; cola grafica y de computo a la vez, informe sacando
  contadores a la vez, tramos con el weave apagado, indirecto->directo, draws leyendo SRT fuera del censo): 3 x 1,71 M
  dispatches, 0 DIFERENCIAS con el modelo. Errores metidos 1 (lecturas fuera de la muestra), 2 (sin rt), 3 (sin
  suspension), 4 (profundidad colgada): cazados. TSan: 0 avisos.
- syn4 (graphicsRun, weaveTurn, pipelineCache, renderCompute): Linux 0 errores; mingw (windows.h) solo pthread.h:236
  (base). nm: ningun simbolo DispatchCensus sin definir. apagado-identico.sh: APAGADO = IDENTICO (apagado.py entiende las
  puertas del censo; comprobado que quitar Weave::Active() del Scope o la puerta de renderCompute da FALLO).

### PENDIENTE de la opcion B (en orden; cada paso con su simulacion, como (2a)-(2j))
Lo que hace falta para que un worker prepare un dispatch (medido en el codigo, renderCompute.cpp DispatchDirect 1676 y
DispatchDirectRecord 1982):
1. Con la linea de arriba: si "sin SRT de GPU" es pequeño, el weave de dispatches no puede dar FPS y se para aqui.
2. Programa de computo sin crear (GetComputeProgram -> como GetGraphicsProgramsNoCreate de 2d) y pipeline de computo sin
   crear (GetComputePipeline -> como 2a). La sonda del SRT ya marca donde cortar: lectura no limpia = "necesita SRT de GPU".
3. Buferes ESCRITOS: hoy ObtainBufferWritten corta siempre y la deuda de subida (18/12 c) se apoya en "ningun draw de la
   parcela escribe buferes". Un dispatch escribe casi siempre: hace falta la escritura como deuda en orden (MarkGpuWritten
   al empalmar) y rehacer CheckWrites/PayBufferDebts para lecturas despues de una escritura de la misma parcela.
4. Barreras entre dispatches (NoteBarrierReasonDispatch, DispatchRunPost, PrepareDispatchRun/RunScan que mira paquetes
   por delante): el worker graba la barrera en su sitio, como WeaveFlushBarrier. Barrier-skip ya va apagado con el weave.
5. Lector: hoy corta en 0x15/0x16 (DISPATCH_DIRECT/INDIRECT) y aplica la ola (SetCsWaveSize); pasarlos a Walk::Kind
   Dispatch solo para los no-rt, y en el empalme comparar m_sh_ctx.GetCs() entero.
6. Dispatch con SRT de GPU dentro de la parcela: deuda en su sitio (el hilo GPU espera y lo hace, el resto sigue).
7. RT/BVH (MIMG 0xE5, pipeline de trazado): siguen cortando siempre (no se tocan).

### wolv-weave-c (18/12 g): PASO 2 HECHO: programa y pipeline de computo sin crear
Rama `wolv-weave-c` desde c7feed22a (censo: cola grafica 360,8 dispatches/f, limpio 307/f 2,48 ms/f; computo 1.549/f,
limpio 398/f 4,01 ms/f; espera SRT 6,60 ms/f). Decision: opcion B (los limpios ~6,5 ms/f del hilo GPU sin SRT de GPU).
- `pipeline/weaveComputeLookup.h` (nuevo): `WeaveCompute::Ready` (claves listas: Mark/Clear con Hold, Contains del
  worker), `FindPipelineNoCreate` (pipeline hecho y terminado; trazado -> computo-rt; build_ready sin poner o sin
  pipeline -> compilando; lee `pipeline` solo tras el acquire de build_ready), `Publish` (emplace con Hold).
- La clave de un programa de computo lleva el codigo expandido de sus llamadas (ExpandShaderFunctions escribe las caches
  del expansor y lee la memoria): el worker NO expande. Solo toma shaders SIN LLAMADAS (no_call_shaders) cuya clave
  exacta (hash, direccion, tamano, ola, cuenta de datos de usuario, estado estatico = la shader_key de gave_up_shaders)
  el hilo GPU ya encontro con programa (`NoteComputeReady` en GetComputeProgram, solo cache principal, sin trazado ni
  variante, solo con Weave::Enabled()). Toda escritura de gave_up_shaders vacia las claves listas (Clear con Hold).
- `ProgramCache::GetComputeNoCreate` (GetNoCreate admite ya computo, cursor 0), `PipelineCache::GetComputeProgramNoCreate`
  (la misma entrada que GetComputeProgram: ola del host, PrepareProgram, variante, LDS; SIN GpuTiming::NoteComputeLanes
  ni DrawPrep::NoteGoodPair: los hara el hilo GPU al empalmar, paso 5) y `GetComputePipelineNoCreate`. Cache del hilo
  async-compute: cache-async (las colas de computo quedan para despues de la grafica).
- Los 3 emplace de m_compute_pipelines por WeaveCompute::Publish y el borrado de NoteRtDispatch dentro de un Hold.
- Sin llamadores aun (los pone el paso 5). sim-computo (`tools/weave-c/sim-computo/run.sh`, cabecera REAL + weave.cpp;
  8 workers, hilo GPU publicando/retirando/marcando/vaciando, hilo constructor): 3 x 300k pasos, 0 DIFERENCIAS
  (pipeline aceptado = el terminado de su clave, nunca trazado ni compilando; clave lista coherente con su epoca).
  Errores: 7 (trazado aceptado) cazado por diferencias; 1 (sin build_ready), 2 (sin DrawScope), 3 (Publish sin Hold),
  4 (borrado sin Hold), 5 (build_ready sin release), 6 (Clear sin Hold) cazados por TSan. TSan sin errores: 0 avisos.
- syn4 (pipelineCache, renderCompute, weaveTurn, graphicsRun): Linux 0; mingw solo pthread.h:236 (base).
  apagado-identico.sh: APAGADO = IDENTICO (apagado.py: bloques 18-12g, Publish = emplace, Hold del borrado, caso de
  computo de GetNoCreate; probado que quitar la puerta Enabled() o cambiar un emplace da FALLO).

### PENDIENTE (pasos 3-5, por hacer en wolv-weave-c; lo medido en el codigo para empezar)
3. Escrituras de bufer de un dispatch como deuda en orden: hoy ObtainBufferWritten corta y PayBufferDebts/CheckWrites
   (weave-debts.h) asumen "ningun draw de la parcela escribe buferes". Falta: anotar (bufer, rango) escrito por el
   dispatch del worker; el hilo GPU al empalmar hace MarkGpuWritten/modificado en orden; rechazar el empalme si un draw
   o dispatch posterior de la parcela lee ese rango sin la barrera que el worker graba en su sitio (como WeaveFlushBarrier).
4. Barreras entre dispatches: NoteBarrierReasonDispatch/DispatchRunPost/PrepareDispatchRun; RunScan lee paquetes por
   delante desde el hilo GPU: con el weave, sacarlo del lector (el lector ya recorre los paquetes) o hacerlo en el worker
   sobre su copia. DispatchRendererLock: el worker no lo coge; lo que protege (cache de descriptores/pipelines/estado
   del renderizador) por instantanea/epoca o deuda.
5. Lector (weaveTurn.cpp, weave-walk.h): 0x15 DISPATCH_DIRECT como Walk::Kind Dispatch solo para no-RT, no indirecto y
   sin SRT de GPU (el GpuRead del recorrido ya corta); 0x16 indirecto sigue cortando. Empalme: comparar m_sh_ctx.GetCs()
   entero; NoteComputeLanes/NoteGoodPair como deuda. Linea [weave] dispatches aceptados/f y ms ahorrados; [weave] gpu en 0 extras.

### wolv-weave-c (18/12 h): PASO 3 HECHO: escrituras de bufer como deuda en orden (sin llamadores que la activen aun)
- `src/local/weave-buffer-writes.h` (nuevo, puro): `Weave::BufferWrites::Ledger` (accesos por op y barrera, escrituras en
  orden, DropOp del recorte, Check, WriteOverlaps, Pay) y `Allow`/`Allowed()` (thread_local). Reglas de Check: ninguna
  deuda de subida solapa una escritura (`escritura-solapa-subida`); dos ops con bytes solapados y una escribiendo llevan
  una barrera del worker entre medias (`escritura-sin-barrera`); dos escrituras solapadas en ops distintas
  (`bufer-escrito-dos-veces`). El empalme ademas rechaza lo escrito que solape lecturas de programa (ReadLog, o ReadLog
  lleno), imagenes de la parcela o los comandos del tramo (`CheckBufferWrites`, paso 5d del empalme).
- `WeaveBufferUses::writes`; NoteBufferUse apunta la lectura; `WeaveTurn::NoteBufferWrite/NoteNextOp/NoteWorkerBarrier`
  (NextOp en cada Draw del worker junto a WeaveNextDraw; Barrier en cada cp.WeaveFlushBarrier de WorkerFlush; DropOp si el
  draw se corta; Clear donde se vacia la lista).
- `BufferCache::ObtainBufferWritten` en un worker: SOLO con `Weave::BufferWrites::Allowed()` hace la busqueda sin crear
  (deuda de subida si modificado) y apunta la escritura; sin Allow corta como siempre. Nadie pone Allow todavia: lo hara
  el paso 5 SOLO alrededor de dispatches limpios. Hoy el comportamiento con el weave no cambia.
- `BufferCache::WeavePayBufferWrite` (cola de ObtainBufferWritten: sync escrita + MarkGpuWritten + NoteShaderBufferWrite),
  pagada en orden tras las deudas de imagen y antes de SpliceChunks. Linea nueva `[weave] escrituras de bufer: pagadas N`.
- sim-escrituras (`tools/weave-c/sim-escrituras/run.sh`, cabecera REAL, un solo hilo contra weave, recortes, 4 hilos):
  SEED 0..3 x 1M: 0 DIFERENCIAS, 0 riesgos aceptados (~27,5 % aceptadas). Errores 1 (sin barrera exigida: riesgos 2381),
  2 (sin mirar subidas: 267558 dif), 3 (sin DropOp: 14234 dif) cazados. TSan 0 avisos.
- syn4 (weaveTurn, bufferCache, weave-draw): Linux 0; mingw solo pthread.h:236 (base). nm: todo definido.
  apagado-identico.sh: APAGADO = IDENTICO (quitar la puerta OffGpuThread de ObtainBufferWritten da FALLO).

### PENDIENTE (pasos 4-5), sin empezar en codigo
4. Barreras entre dispatches (NoteBarrierReasonDispatch/DispatchRunPost/PrepareDispatchRun/RunScan) grabadas por el
   worker en su sitio, llamando a WeaveTurn::NoteWorkerBarrier() en cada una (el Ledger del paso 3 depende de ello);
   DispatchRendererLock sin cogerlo en el worker.
5. Lector: 0x15 no-RT/no-indirecto/sin SRT de GPU como Walk::Kind Dispatch; en el worker, DispatchDirect con
   `Weave::BufferWrites::Allow on(true)` + GetComputeNoCreate (paso 2) + NoteNextOp; empalme comparando m_sh_ctx.GetCs()
   y NoteComputeLanes/NoteGoodPair en el hilo GPU; linea de dispatches aceptados/f y ms ahorrados.

### wolv-weave-c (18/12 i): PASOS 4-5 HECHOS: los workers preparan los dispatches limpios de la cola grafica
Rama `wolv-weave-c` desde 41a9567fb. Con KYTY_WEAVE=1 los DISPATCH_DIRECT (0x15) limpios entran en las parcelas y los
traduce un worker; RT/BVH, indirectos (0x16) y SRT de GPU siguen cortando. Las colas de computo asincronas: no (despues).
- Lector (weave-walk.h, weave-cut.h, weaveTurn.cpp): `Walk::Kind::Dispatch` (0x15 de 5 dwords sin predicado). Cut::Run lo
  mete en la parcela como un draw si los Ops tienen `Dispatches()` (WeaveTurn::DispatchesOn: KYTY_WEAVE_DISPATCH distinto
  de 0, sin KYTY_DISPATCH_RUNS y con las barreras de dispatch); Draw ANTES de StateOnly (el estado guardado es el de antes
  del primer paquete; luego la ola). WeaveFollowDraw acepta el 0x15 (no toca estado de draw). Ops sin Dispatch/Dispatches
  (simulaciones antiguas): como antes (Cut).
- Worker (weave-draw.cpp WorkerOps::Dispatch): WeaveNextDraw + NoteNextOp, DrawScope y `BufferWrites::Allow(true)` SOLO
  aqui, el manejador; si no apunto su nota (WeaveTurn::NoteDispatch) -> "dispatch-sin-grabar"; corte: DropOp y nota fuera.
- CommandProcessor::DispatchDirect (graphicsRun.cpp, bloque "(paso 5) solo weave" dentro de `if (Weave::Active())`):
  worker -> ola + RenderExecutor::DispatchDirect (nada del hilo GPU: censo, notas de cola, SRT_DEFER, RunScan,
  SrtEarlyComplete); hilo GPU en un tramo empalmado (cola 0) -> ola, `WeaveTurn::SplicedDispatch()` (paga en su paquete
  NoteComputeLanes, NoteGoodPair, caja negra, PickShader; cuenta seen) y SrtEarlyComplete.
- PASO 4 + 5 en `RenderExecutor::WeaveDispatchDirect` (renderCompute.cpp, bloque "(pasos 4-5) solo weave"; DispatchDirect
  lo llama tras `if (Weave::OffGpuThread())`): el mismo orden de grabacion que DispatchDirect+DispatchDirectRecord.
  Barrera de antes (escrituras de shader) apuntada con NoteWorkerBarrier ANTES de buscar buferes (separa la op en el
  Ledger) y grabada en su sitio; la de despues (ShaderAccessBarrier) grabada y apuntada tras el dispatch. Sin
  DispatchRendererLock (como WeaveRendererMutex de los draws). Sin RunScan/DispatchRunPost (runs apagados: si no, corta).
  Sin DispatchDelta (SpliceChunks mueve CommandSerial/ComputeStateSerial: el delta del hilo GPU no se apoya en lo
  empalmado). Programa/pipeline: GetComputeProgramNoCreate/GetComputePipelineNoCreate (paso 2). Cortan: grupos 0, CS nulo,
  modo desconocido o dimensiones de hilos, RT/trazado/BVH, DMA, LDS en bufer, pista dispersa (2ea3957af2daf690), TAA del
  reescalador, borrados que el hilo GPU consumiria (uniform_fill Image; un bufer escrito que IsMeta), sin HUD (FG),
  barrier-skip, diagnosticos (volcado, PassCost, RtSnap, ReuseProbe, perfilador GPU, KYTY_LOG_CS_IMAGES).
- Empalme (OpenBody 5e): `CheckDispatches` rechaza si cambio MetaGeneration ("dispatch-metadatos-cambiados") o
  WolverineHudless::Wanted() ("dispatch-sin-hud") desde el worker. Las escrituras: Ledger/CheckBufferWrites del paso 3.
- Linea nueva: `[weave] dispatches aceptados: N/f (... en P parcelas, pagados en su paquete K), ms ahorrados al hilo GPU
  X ms/f (lo que tardaron los workers en traducirlos)`. Los motivos de corte salen en las lineas de recorte de siempre.
  El censo ([weave] dispatches cola grafica) ya no cuenta los dispatches hechos por workers.
- Fallo encontrado por la simulacion antes de subir: el case Kind::Dispatch de Walk::Run no se habia escrito (el worker
  se saltaba el dispatch sin grabarlo); arreglado y cazado por sim-dispatch (todo DIFERENCIAS).
- sim-dispatch (`tools/weave-c/sim-dispatch/run.sh`, cabeceras REALES walk/cut/buffer-writes; 3 workers en hilos a la vez
  que el hilo GPU; GPU que ejecuta AL REVES entre barreras): semillas 1-3 x 200k envios (~2,1 M parcelas, ~3,7 M
  dispatches empalmados cada una): 0 DIFERENCIAS, 0 descuadres, 0 registros. Errores: 1 (barrera de antes apuntada sin
  grabar) 16640 dif, 2 (RT sin cortar) 16257 dif, 3 (notas al empalmar) 14926 dif, 6 (sin barrera de despues) 3977 dif,
  4 (lector sin ola) 88349 rechazos "registros", 7 (dispatch sin Made) 136792 descuadres: cazados. TSan: 0 avisos.
  sim-camino (2g) sigue OK; sim-worker no enlaza ni en la base (weave.cpp pide LocalPlatform::ProcessCpusIdleTime).
- syn4 (renderCompute, weaveTurn, graphicsRun, weave-draw): Linux 0; mingw solo pthread.h:236 (base). nm sobre .o
  compilados: todo lo nuevo definido (ObtainBufferNoCreate en bufferCache.cpp, de antes).
- apagado-identico.sh: APAGADO = IDENTICO (apagado.py quita los bloques "(paso 5)/(pasos 4-5) solo weave" y compara
  renderCompute.cpp, render.h y graphicsRun.cpp con 41a9567fb; lo nuevo de renderCompute solo en su bloque; comprobado que
  quitar la puerta OffGpuThread de RenderExecutor::DispatchDirect da FALLO).

### PENDIENTE tras 4-5
- Probar en el juego (KYTY_WEAVE=1): mirar `[weave] dispatches aceptados` y `[weave] gpu` (0 extras) y los motivos de corte.
- Si muchos cortan por "bufer-escrito-dos-veces"/"escritura-sin-barrera" (conservador), afinar el Ledger.
- Colas de computo asincronas; dispatches con dimensiones de hilos; 0x16 indirectos (siguen cortando).

## wolv-weave-d (20/12): POR QUE EL WEAVE NO DABA FPS, Y PARTE 1 (atajos seguidos + [weave] balance)
Rama `wolv-weave-d` desde wolv-weave-c 9e322ba12 (+ la medida 86cc44ef6 de wolv-weave-b, commit 02243cfc9).
- CAUSA (codigo + logs): `Weave::ReadSwitches` (2i) apagaba con KYTY_WEAVE=1 diez atajos; solo DOS estan encendidos por
  defecto y los dos ahorran mucho mas de lo que el weave ahorraba:
  - KYTY_SRT_EARLY_READBACK (encendido si no vale 0): la copia adelantada de los 4-64 B del SRT que escribe la GPU, en vez
    de esperar a toda la cola. Log sin weave (wolverine.log 20/12): "[srt-early] ... ahorro estimado 46 ms/s". Con el
    weave apagado: las 532 esperas de 1,7 ms ("espera SRT ~6,6 ms/f") son justo las de la descarga normal.
  - KYTY_MULTI_DRAW_REPLAY=1 (defecto de Frank, main.cpp): ~100 ms/s del hilo GPU en la medida de noviembre.
  - El weave ahorraba ~0,3 ms/f (39 draws aceptados/f x ~7 us). Neto: con el weave el hilo GPU iba IGUAL o PEOR.
  - Ademas: con KYTY_DISPATCH_RUNS=1 (defecto de Frank, -1,2/-3 ms/f) `DispatchesOn()` es false: el weave de dispatches
    (04823cd1d) NO actua en el juego por defecto (la linea [weave] dispatches aceptados ya lo dice: "[apagado: ...]").
    No se toca: quitar los runs costaria mas que lo que el weave de dispatches puede dar hoy.
- ARREGLO: srt-early y multi-draw se quedan encendidos con el weave (`ShortcutsKept`, weave.cpp); KYTY_WEAVE_KEEP=0 =
  como antes. Por que es correcto (detalle en el comentario de ShortcutsKept):
  - srt-early es todo del hilo GPU: las marcas (MarkGpuWritten/NoteGpuWriteTick, armed_by = el hilo que marca), el
    SrtEarlyComplete tras grabar, la copia al enviar y la lectura del SRT. Un worker nunca marca (KeepsOut "marca-gpu") ni
    lee por ahi (solo bytes limpios). Las escrituras de una parcela las marca el hilo GPU al empalmar ANTES de reproducir
    y el SrtEarlyComplete llega en los paquetes del tramo DESPUES: el mismo orden marca -> graba -> completa. Y srt-early
    se verifica solo (3 primeros usos y 1 de cada 32; si difiere desactiva la direccion: "[srt-early] ... distintas N").
  - multi-draw: la base vive dentro de UN paquete 0x2C (BeginMultiDraw la olvida), que nunca entra en una parcela (el
    empalme abre solo en el primer draw de una parcela, entre paquetes) y se compara con SpliceSerial/tick/commit/pase.
- [weave] balance (nueva, cada 5 s; texto en src/local/weave-balance.h): hilo GPU ocupado con weave (ventana menos
  esperas sin trabajo / bloqueado / SRT), sin weave estimado, ahorrado (draws aceptados x (us de un draw entero - us de
  uno empalmado), muestras de 1 de cada 4 del manejador del paquete en la cola 0, AtPacket -> AfterPacket), coste
  (abrir/comprobar/empalmar y pagar deudas, Holds que esperan a un worker, walk_mutex, el primer draw entero tras un
  empalme que vuelve a ligar todo), NETO y que atajos van. Holds: contador nuevo en Hold::Open (solo con Active()).
- Simulaciones: tools/weave-d/sim-atajos (modelo del protocolo srt-early de bufferCache.cpp y de la base de
  ReplayMultiDraw con empalmes entre medias; verdad = orden de programa): 3 x 2 M pasos, ~580.000 aciertos de la copia
  adelantada cada una, ~2,6 M escrituras de workers empalmadas, ~1,7 M draws repetidos: 0 DIFERENCIAS. Errores metidos:
  1 (pagar sin marcar) 105.289 dif., 2 (marcar tras el tramo) 23.265, 3 (copiar armada) 1.057, 4 (base sin olvidar ni
  SpliceSerial) 35.886, 5 (marca de un worker sin puerta) TSan 47 avisos; TSan normal 0. tools/weave-d/sim-balance
  (weave-balance.h real, 3 M entradas al azar y extremos): 0 diferencias tras arreglar un desbordamiento de la suma de
  esperas que la propia simulacion cazo; errores 1-3 cazados; TSan 0. sim-camino (weave.cpp real con el contador de
  Holds) 20.000 envios 0/0 y TSan 0.
- syn (copia de syn4 con W=/tmp/wt-weave-d y 3rdparty en /tmp/3p: /tmp/syn5.sh, no versionado): weaveTurn, graphicsRun,
  weave.cpp Linux 0 / mingw solo pthread.h:236 (base). nm: TakeHoldStats, AfterPacket, NoteGpuWait definidos; nuevos
  indefinidos de weaveTurn.o/graphicsRun.o solo esos y SrtEarlyEnabled/MultiDrawReplayActive (ya existian).
  apagado-identico.sh ampliado: APAGADO = IDENTICO.

## wolv-weave-d (20/12) PARTE 2: "imagen-registrada" con re-busqueda (en vez de tirar la parcela)
- CAUSA (c7feed22a: 47 % de los rechazos al empalmar): CheckImages rechazaba en cuanto una imagen de la parcela tenia
  CUALQUIER alta/baja encima desde que empezo el worker (StillResolvedExact), aunque FindImage siguiera dando la misma.
- ARREGLO (src/local/weave-reresolve.h, Decide, el mismo texto en la simulacion): el worker apunta cada FindImage
  (desc, exact, imagen; WeaveNoteImageLookup en la rama de worker de TextureCache::FindImage; si la busqueda iba a otro
  rango que su imagen, off_range) y la imagen a la que llega sin FindImage (depth_id de un stencil en FindResolvedTexture:
  WeaveNoteImageLink). Al empalmar, si alguna imagen tuvo altas encima: cada una debe salir de una busqueda apuntada y no
  de un enlace, y el hilo GPU repite TODAS las busquedas sin crear (TextureCache::WeaveStillFinds = FindImageNoCreate,
  como CheckBuffers con los buferes); si todas dan la misma imagen, la parcela sigue (luego RefreshAtCommit de todas, y
  el pago de deudas compara las vistas, como antes). Sin altas encima solo se repiten las busquedas off_range.
- Ademas cierra un agujero de la regla de antes: las imagenes de busquedas que no acaban en deuda (no estaban en el
  conjunto comprobado) ahora tambien pasan StillResolvedExact, y las busquedas a otro rango (stencil) se repiten siempre.
  En el modelo, la regla de antes aceptaba ~23.400 de 965.000 parcelas que ya no valian; la nueva, 0.
- Linea: "[weave] imagen-registrada: ...; re-busqueda (wolv-weave-d): parcelas salvadas N, sin busqueda apuntada,
  otra imagen, otro rango cambiado, busquedas repetidas".
- Coste en el hilo GPU: solo cuando una imagen tuvo altas encima (una FindImageNoCreate por busqueda distinta, bajo
  m_lock) y en las busquedas de stencil. Con KYTY_ALIAS_REFRESH=1, como antes (rechazo).
- Simulacion tools/weave-d/sim-reresolve (Decide REAL; modelo de la cache: rangos, generaciones, formatos, stencil por
  su profundidad; altas/bajas entre worker y empalme; 3 workers buscando con el candado): 3 x 1 M parcelas, aceptadas =
  validas de verdad exactamente (749.153, 748.230, 748.601), ~199.000 salvadas por tanda, 0 DIFERENCIAS. Errores metidos:
  1 (sin repetir las de otro rango) 112, 2 (sin cobertura) 598, 3 (solo el indice, sin generacion) 78, 5 (sin las
  imagenes de busquedas que no son deuda) 4.621, 6 (sin enlaces) 681; 4 (workers sin candado) TSan avisa; TSan normal 0.
- syn Linux 0 / mingw base (descriptors, weaveTurn, textureCache, weaveImageDebts); nm: WeaveStillFinds,
  WeaveLookupOffRange, WeaveNoteImageLookup, WeaveNoteImageLink definidos; apagado-identico.sh ampliado (y comprobado que
  caza la nota de enlace sin su puerta): APAGADO = IDENTICO.

## wolv-weave-d (20/12) PARTE 3: linea [weave] workers (por que el worker llega tarde)
- "worker-sin-terminar" era el 53-75 % de los rechazos en los logs del 18/12 (weave-20261218-0635/0708): el hilo GPU llega
  175-416 us despues de que el worker tomara la parcela y la encuentra hecha <25 %. Con ~7 us por draw del hilo GPU, eso
  dice que el worker va 3-4 veces mas lento por draw o esta parado. No se cambia nada sin saber cual: linea nueva
  "[weave] workers: tomar la parcela tras publicarla X us (tomas); Y us por draw hecho (todo el tiempo del worker / draws
  que dejo hechos) frente a los us de un draw entero del hilo GPU; esperando Holds fuera de un draw Z ms/f (veces)".
  Con [weave] balance (Holds del hilo GPU) dice si el freno es el Hold (DrawScope parado mientras el hilo GPU cambia una
  cache), el arranque o el draw del worker.
- Cambios: Parcel::published_ns (PublishParcel), contadores en WorkerMain y DrawScope (solo hilos del weave),
  Weave::TakeWorkerStats. sim-camino (weave.cpp real) 20.000 envios 0/0; TSan 0 avisos (FALLO solo de cobertura, como
  antes: con TSan no se paga ninguna deuda). sim-buferes y sim-pipelines no compilan/enlazan ya en la base (texto de
  ObtainBuffer cambiado; LocalPlatform::ProcessCpusIdleTime): sin tocar.

## wolv-weave-d: PENDIENTE (en orden, segun lo que diga la prueba de 2e5e961cb)
1. Leer [weave] balance (NETO), [weave] workers, [weave] imagen-registrada (parcelas salvadas), [weave] subida: busqueda
   como deuda fallida (motivo: es el 50 % "subida" de c7feed22a, falla en el draw 0 del worker) y [srt-early] (ya sale
   con el weave).
2. Si [weave] workers dice que el worker va 3-4 veces mas lento por draw o espera Holds: atacar eso (Holds frecuentes =
   altas en las caches del hilo GPU; arranque de parcela) antes que nada: es el 53-75 % de los rechazos.
3. "subida": segun el motivo de la segunda busqueda fallida.
4. Recorte en el empalme (empalmar [first, op k) cuando falla una comprobacion de la op k): necesita puntos de control
   en la grabacion del worker (ChunkList truncable, estado del pase por op) y op en cada uso de bufer/lectura/deuda.
   No empezado.
5. Dispatches: con KYTY_DISPATCH_RUNS=1 (defecto de Frank) el weave de dispatches no actua; colas de computo
   asincronas (398/f, 4 ms/f) sin empezar. "bufer-escrito-dos-veces" solo importa con dispatches en parcelas.
