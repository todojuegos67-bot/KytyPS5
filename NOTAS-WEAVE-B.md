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
