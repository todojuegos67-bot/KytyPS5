#!/bin/bash
# wolv-weave-b: demuestra que con KYTY_WEAVE apagado no se ejecuta ningun camino nuevo frente a wolv-base-v2.
# Regla: cada funcion/cabecera nueva solo puede tener llamadores dentro del weave (src/local/weave*, scout, speculation)
# o detras de Weave::Enabled()/Active(). Uso: tools/weave-b/apagado-identico.sh  (sale 1 si algo nuevo se alcanza)
set -u
cd "$(git rev-parse --show-toplevel)"
fail=0
check() { # $1 simbolo  $2 regex de ficheros permitidos (definicion o caminos del weave)
  local hits
  hits=$(git grep --untracked -n -E "$1" -- 'src/*.cpp' 'src/*.h' 'src/*.inc' | grep -v -E "$2")
  if [ -n "$hits" ]; then echo "ALCANZABLE SIN WEAVE: $1"; echo "$hits"; fail=1; else echo "ok  $1: solo en el weave"; fi
}
WEAVE='^src/local/(weave|vulkan-recording|local-vulkan-recording|scout|speculation|write-guard|fresh-memory|live-switch|mode-toggle|hoist-watch)|^src/graphics/guest_gpu/(scout|speculation|weaveTurn)'
check 'TryGetBackingPointer\(' "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'TryWriteCpuBacking\('  "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'BackingView\('         "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'BackingMappingEnd\('   "$WEAVE|^src/kernel/memory\.(h|cpp):|^src/kernel/memoryAddressSpace\.inc:"
check 'MappingEndOf\('        "^src/kernel/memoryAddressSpace\.inc:"
check 'GuardedCopy\('         "$WEAVE|^src/common/guardedCopy\.(h|cpp):|^src/common/hostException\.cpp:.*ResumeGuardedCopy"
check 'WriteGuard::'          "$WEAVE"
check 'FreshMemory::'         "$WEAVE|^src/kernel/memory\.cpp:.*FreshMemory::MarkBacking"
check '#include.*(write-guard\.h|fresh-memory\.h|mode-toggle\.h|live-switch\.h|hoist-watch\.h)' "$WEAVE|^src/kernel/memory\.cpp:2:#include \"local/fresh-memory\.h\""
# Pieza (a): el estado copiable del procesador solo lo llama el weave (definido en commandProcessorState.inc,
# declarado en commandProcessor.h; graphicsRun.cpp solo incluye el .inc). Los operator== nuevos de hardwareContext.h
# solo los usa SameState (antes no existian: ningun codigo de la base puede compararlos).
check '(SaveStateTo|CopyStateFrom|SameState|SameDrawState|CopyStateParts)\(' "$WEAVE|^src/graphics/guest_gpu/command_processor/(commandProcessor\.h|commandProcessorState\.inc):"
check 'commandProcessorState\.inc' "^src/graphics/guest_gpu/graphicsRun\.cpp:[0-9]+:(//|#include)|^src/graphics/guest_gpu/command_processor/commandProcessor\.h:[0-9]+:\s*//|^src/graphics/guest_gpu/command_processor/commandProcessorState\.inc:"
hits=$(git diff --unified=0 origin/wolv-weave -- src/graphics/guest_gpu/hardwareContext.h | grep -E '^\+[^+]' | grep -v -E 'operator==\(const [A-Za-z0-9]+&\) const = default;|^\+\s*// wolv-weave-b')
[ -n "$hits" ] && { echo "hardwareContext.h: cambio que no es un operator== por defecto"; echo "$hits"; fail=1; } || echo "ok  hardwareContext.h: solo operator== por defecto (sin cambio de disposicion)"
# Pieza (b): grabacion por hilo. El dispatcher solo se envuelve con el weave; los Recorder solo los crea/activa el
# weave; sin ningun hilo con Recorder, ThreadRecorder() es null (una carga relajada de un contador a 0) y cada camino del
# CommandScheduler es el de la base; los modos de grabacion nacen a 0.
SCHED='^src/graphics/host_gpu/renderer/commandScheduler\.(h|cpp):'
check 'LocalVulkanRecording::' "$WEAVE|^src/local/(vulkan-recording|weave-recording|local-vulkan-recording)|$SCHED|^src/graphics/host_gpu/renderer/context\.cpp:[0-9]+:\s+if \(Weave::Pass::DeferFirst\(m_rendering, LocalVulkanRecording::WorkCalls\(\)|^src/graphics/presentation/window/vulkanWindow\.cpp:[0-9]+:\s*(//|if \(Weave::Enabled\(\)\) LocalVulkanRecording::Install\(\);)"
check '(CreateRecorder|DestroyRecorder|SetThreadRecorder|BeginRecording|EndRecording|SubmitRecorded|FlushRecorded|DiscardRecorded|DiscardFirst|SpliceApart)\(' "$WEAVE|$SCHED"
check 'LocalVulkanRecording::Install\(' "$WEAVE|^src/graphics/presentation/window/vulkanWindow\.cpp:[0-9]+:\s*if \(Weave::Enabled\(\)\) LocalVulkanRecording::Install\(\);"
check 't_thread_recorder = ' "$SCHED.*(t_thread_recorder = recorder;|Recorder\* t_thread_recorder = nullptr;)"
grep -q 'static inline std::atomic<uint32_t>   s_thread_recorders {0};' src/graphics/host_gpu/renderer/commandScheduler.h && echo "ok  s_thread_recorders nace a 0" || { echo "FALTA s_thread_recorders {0}"; fail=1; }
for v in kyty_local_vulkan_recording_mode kyty_local_deferred_submit_mode; do
  grep -q "volatile std::atomic<uint32_t> $v {0};" src/local/vulkan-recording.cpp && echo "ok  $v nace a 0" || { echo "$v no nace a 0"; fail=1; }
done
# Pieza (c): lecturas vigiladas del PageManager. Las funciones nuevas solo las llama el weave; el espejo (Granules y
# RegionMirror) solo nace con Weave::Enabled() al crear el PageManager; sin el, cada gancho es un test de un puntero nulo.
PM='^src/graphics/host_gpu/(pageManager\.(h|cpp)|readWatchMirror\.h):'
check '\b(HasReadWatchers|ReadGranules|BeginWatchedRead|EndWatchedRead|WatchedRuns|WatchedSpan|ReapplyProtection|SyncProtection|SettleProtection|MirrorOn)\(' "$WEAVE|$PM"
check 'WeaveWatch::|readWatchMirror\.h' "$PM"
grep -q 'std::unique_ptr<WeaveWatch::Granules> watch = Weave::Enabled() ? std::make_unique<WeaveWatch::Granules>() : nullptr;' src/graphics/host_gpu/pageManager.cpp && echo "ok  espejo solo con Weave::Enabled()" || { echo "FALTA puerta Weave del espejo"; fail=1; }
hits=$(grep -n -E 'region->mirror = |MirrorPages\(' src/graphics/host_gpu/pageManager.cpp | grep -v -E 'void MirrorPages\(' )
n_hooks=$(grep -c -E 'if \(region(\.|->)mirror\) \[\[unlikely\]\] \{ // wolv-weave-b \(c\)' src/graphics/host_gpu/pageManager.cpp)
n_calls=$(grep -c -E '^\s+MirrorPages\(' src/graphics/host_gpu/pageManager.cpp)
[ "$n_hooks" = "$n_calls" ] && grep -q 'if (watch) \[\[unlikely\]\] { // wolv-weave-b (c): KYTY_WEAVE only' src/graphics/host_gpu/pageManager.cpp && echo "ok  $n_calls ganchos MirrorPages, todos tras if (region.mirror)" || { echo "gancho MirrorPages sin puerta: $hits"; fail=1; }
# Pieza (d): epocas y registro de buferes e imagenes. Las funciones nuevas solo las llama el weave (en las caches solo
# dentro del bloque "pieza (d)" de cada .cpp); m_weave_regs solo nace con Weave::Enabled() en el constructor; sin el,
# cada gancho de Register/Unregister/ReleaseImage es un test de un puntero nulo y el bucle de la tabla de paginas es el
# de la base.
CACHES='^src/graphics/host_gpu/renderer/cache/(bufferCache|textureCache)\.(h|cpp):|^src/graphics/host_gpu/renderer/cache/weaveEpochs\.h:'
API='\b(RegistrationEpoch|RegionRegistrationEpoch|RegisteredSince|RegisteredSinceExact|RegisteredBuffer|GetBufferIfLive|TouchSpeculated|ResolutionEpoch|EraseEpoch|LiveImageId|StillResolved|StillResolvedExact|StillResolvedStamped|RegistrationLogReaches|OverlapStampsCover|RefreshAtCommit|RefreshPending|WeaveSerial|WeaveEpochsOn|WeaveLiveImage|WeaveNoteRegistration)\('
check "$API" "$WEAVE|$CACHES"
check 'WeaveEpochs::|weaveEpochs\.h' "$CACHES"
for f in bufferCache textureCache; do
  out=$(awk '/^\/\/ ---- wolv-weave-b pieza \(d\)/{inblk=1} inblk && /^(void|bool|BufferId|const Image\*) [A-Za-z]+::(Register|RegisterImage)\(/{inblk=0} !inblk' src/graphics/host_gpu/renderer/cache/$f.cpp | grep -n -E "$API" | grep -v -E 'WeaveNoteRegistration\((id, insert|image, (true|false))\);|id = RegisteredBuffer\(vaddr, size\); +// la entrada de FindBuffer, sin CreateBuffer|const auto id = RegisteredBuffer\(vaddr, size\);$')  # (2f): FindBuffer de un worker, tras OffGpuThread  # (2c): ObtainBufferNoCreate, solo weave
  [ -z "$out" ] && echo "ok  $f.cpp: la API de (d) solo dentro de su bloque y en los ganchos" || { echo "$f.cpp: API de (d) fuera de su bloque"; echo "$out"; fail=1; }
  grep -q -E 'if \(Weave::Enabled\(\)\) \[\[unlikely\]\] \{ // wolv-weave-b \(d\): before any registration' src/graphics/host_gpu/renderer/cache/$f.cpp && [ "$(grep -c 'm_weave_regs = ' src/graphics/host_gpu/renderer/cache/$f.cpp)" = 1 ] && echo "ok  $f: m_weave_regs solo con Weave::Enabled()" || { echo "FALTA puerta Weave de m_weave_regs en $f"; fail=1; }
done
n=$(grep -c -E 'WeaveNoteRegistration\((id, insert|image, (true|false))\);|m_weave_regs->NoteErase\(\);' src/graphics/host_gpu/renderer/cache/bufferCache.cpp src/graphics/host_gpu/renderer/cache/textureCache.cpp | awk -F: '{s+=$2} END {print s}')
g=$(grep -c -E 'if \(m_weave_regs\) \[\[unlikely\]\] \{ // wolv-weave-b \(d\)' src/graphics/host_gpu/renderer/cache/bufferCache.cpp src/graphics/host_gpu/renderer/cache/textureCache.cpp | awk -F: '{s+=$2} END {print s}')
[ "$n" = 4 ] && [ "$g" = 4 ] && echo "ok  4 ganchos de (d), todos tras if (m_weave_regs)" || { echo "ganchos de (d): $n llamadas, $g puertas"; fail=1; }
# Riesgo de (b): SpliceSerial solo se mueve al empalmar (SubmitRecorded, SpliceApart: solo el weave); sin weave es 0 y
# las comparaciones nuevas de la base de repeticion son siempre iguales.
[ "$(grep -c 'm_splice_serial++;' src/graphics/host_gpu/renderer/commandScheduler.cpp)" = 3 ] && \
  [ "$(git grep -n 'm_splice_serial' -- src | grep -v -E 'commandScheduler\.cpp:[0-9]+:\s+m_splice_serial\+\+;|commandScheduler\.h:[0-9]+:.*(m_splice_serial  = 0;|return m_splice_serial;)' | wc -l)" = 0 ] && \
  echo "ok  m_splice_serial solo se mueve en los 3 empalmes (SubmitRecorded, SpliceApart, SpliceChunks)" || { echo "m_splice_serial se mueve fuera de los empalmes"; fail=1; }
# Pieza (e): executors por hilo. Solo el weave los crea y los pone (weave-executors.h); GetRenderExecutor y
# GetComputeRenderExecutor leen primero Weave::Enabled() (una carga relajada de un global a 0): sin weave no leen el
# thread-local y devuelven el executor de la base. WeaveForgetCarried solo lo llama weave-executors.h.
RCX='^src/graphics/host_gpu/renderer/renderContext\.h:'
check '\b(SetThreadExecutors|ThreadExecutors|WorkerExecutors)\b' "$WEAVE|$RCX"
check 'WeaveForgetCarried\(' "$WEAVE|^src/graphics/host_gpu/renderer/render\.h:[0-9]+:\s*void WeaveForgetCarried"
check '#include.*weave-executors\.h' "$WEAVE"
check '\b(DefaultRenderExecutor|DefaultComputeRenderExecutor|GetComputeRenderExecutor)\(' "$WEAVE|$RCX"
check 'FrameNumber\(\)' "$WEAVE|$RCX|^src/graphics/host_gpu/renderer/renderContext\.cpp:"
[ "$(grep -c 'return Weave::Enabled() && t_executors != nullptr ?' src/graphics/host_gpu/renderer/renderContext.h)" = 2 ] && \
  [ "$(grep -c 't_executors' src/graphics/host_gpu/renderer/renderContext.h)" = 5 ] && \
  echo "ok  t_executors solo se lee tras Weave::Enabled()" || { echo "t_executors leido sin la puerta del weave"; fail=1; }
# Pieza (2a) del camino 2: pipelines sin crear. FindNoCreate solo con weave_lookup (que solo pasa un worker del weave:
# ningun llamador de la base lo pasa); Publish/Finish son el emplace y el FinishPending de la base dentro de un
# Weave::Hold, que sin Weave::Active() no hace nada (un test de un global a 0).
PCX='^src/graphics/host_gpu/renderer/pipeline/(pipelineCache\.(h|cpp)|weavePipelineLookup\.h):'
check 'WeavePipeline::FindNoCreate\(' "$WEAVE|$PCX"
check 'weavePipelineLookup\.h' "$WEAVE|$PCX"
hits=$(git grep -n -E 'TryGetGraphicsPipeline\(' -- 'src/*.cpp' | grep -v -E "$PCX|$WEAVE")
nargs=$(git grep -n -A3 -E 'TryGetGraphicsPipeline\(' -- src/graphics/host_gpu/renderer/renderDraw.cpp | grep -c 'weave_lookup\|Lookup')
[ "$nargs" = 0 ] && echo "ok  TryGetGraphicsPipeline: los llamadores de la base no pasan weave_lookup (nullptr)" || { echo "weave_lookup fuera del weave: $hits"; fail=1; }
grep -q 'if (weave_lookup != nullptr) \[\[unlikely\]\] {' src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp && echo "ok  FindNoCreate solo tras weave_lookup != nullptr" || { echo "FALTA puerta weave_lookup"; fail=1; }
[ "$(grep -c 'WeavePipeline::Publish(m_graphics_pipelines, std::move(key), std::move(cached));' src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp)" = 3 ] && \
  [ "$(grep -c 'm_graphics_pipelines.emplace' src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp)" = 0 ] && \
  [ "$(grep -c -E '^[[:space:]]+const Weave::Hold hold;$' src/graphics/host_gpu/renderer/pipeline/weavePipelineLookup.h)" = 2 ] && \
  echo "ok  los 3 emplace y FinishPending: los de la base dentro de Weave::Hold (no-op sin weave)" || { echo "emplace de pipelines fuera de Publish"; fail=1; }
# Pieza (2b): FindImageNoCreate solo la llama el weave; FindImage solo cambia en que su emparejamiento exacto se saco a
# MatchExistingImage (sim-imagenes/run.sh compara el FindImage actual con el de la base: 0 diferencias); TouchSpeculated
# (solo weave) pone ademas el tick de acceso, como FindImage.
TCX='^src/graphics/host_gpu/renderer/cache/textureCache\.(h|cpp):'
check '\bFindImageNoCreate\(' "$WEAVE|$TCX"
check '\bMatchExistingImage\(' "$TCX"
# Pieza (2c): ObtainBufferNoCreate e IsRegionModifiedNoCreate solo las llama el weave; toda alta/baja de m_slot_buffers
# pasa por WeaveSlotInsert/WeaveSlotErase (el insert/erase de la base dentro de Weave::Hold, no-op sin weave) y
# ChangeRegister abre un Hold (no-op sin weave).
BCX='^src/graphics/host_gpu/renderer/cache/bufferCache\.(h|cpp):'
check '\bObtainBufferNoCreate\(' "$WEAVE|$BCX"
check '\bIsRegionModifiedNoCreate\(' "$WEAVE|$BCX|^src/graphics/host_gpu/memoryTracker\.h:"
[ "$(grep -c -E 'm_slot_buffers\.(insert|erase)\(' src/graphics/host_gpu/renderer/cache/bufferCache.cpp)" = 2 ] && \
  [ "$(grep -c -E '^\s+const Weave::Hold hold;$' src/graphics/host_gpu/renderer/cache/bufferCache.cpp)" = 2 ] && \
  grep -q 'const Weave::Hold weave_hold_; // wolv-weave-b (2c)' src/graphics/host_gpu/renderer/cache/bufferCache.cpp && \
  echo "ok  altas/bajas de buferes y ChangeRegister: las de la base dentro de Weave::Hold (no-op sin weave)" || { echo "alta/baja de buferes fuera de WeaveSlotInsert/Erase"; fail=1; }
# Pieza (2d): GetNoCreate/GetGraphicsProgramsNoCreate/WeaveProgramReadsStill solo las llama el weave; las escrituras de
# lo que el worker lee (try_emplace de programas, unsupported, permutations, plan_reads_noted) son las de la base dentro
# de un WeaveProgram::MaybeHold (Weave::Hold solo en la cache principal; Hold sin Weave::Active() no hace nada).
PRX='^src/graphics/host_gpu/renderer/pipeline/(pipelineCache\.(h|cpp)|weaveProgramLookup\.h):'
check '\bGetGraphicsProgramsNoCreate\(' "$WEAVE|$PRX"
check '\bWeaveProgramReadsStill\(' "$WEAVE|$PRX"
check '\bGetNoCreate\(' "$WEAVE|$PRX"
PC=src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp
[ "$(grep -c 'unsupported.insert(' $PC)" = 1 ] && [ "$(grep -c 'NoteUnsupported(lookup_key);' $PC)" = 6 ] && \
  [ "$(grep -B1 'std::unique_lock programs_lock(programs_mutex);' $PC | grep -c 'MaybeHold weave_hold(weave_shared)')" = 2 ] && \
  [ "$(grep -B1 'source.permutations.push_back({' $PC | grep -c 'MaybeHold weave_hold(weave_shared)')" = 1 ] && \
  [ "$(grep -B1 'plan_reads_noted = true;' $PC | grep -c 'MaybeHold weave_hold(weave_shared)')" = 2 ] && \
  grep -q 'weave_shared = shared == nullptr;' $PC && \
  echo "ok  programas: altas, no soportados, permutaciones y notas de la base dentro de MaybeHold (no-op sin weave)" || { echo "escritura de programas fuera de MaybeHold"; fail=1; }
check '\bTryReadGpuCleanBackingWeave\(' "$WEAVE|$PRX|^src/kernel/memory\.(h|cpp):"
# Pantalla negra del 17/12: RefineWithWriteBitmap ya tiene m_dirty_ranges_mutex (lock, al principio); no se vuelve a coger.
grep -q 'weave_lock' src/graphics/host_gpu/renderer/cache/bufferCache.cpp && { echo "RefineWithWriteBitmap vuelve a coger m_dirty_ranges_mutex (bloqueo)"; fail=1; } || \
  echo "ok  RefineWithWriteBitmap: m_dirty_ranges_mutex una sola vez"
# Pieza (2e): las puertas de las estaticas del draw. Weave::OffGpuThread() y Weave::KeepsOut() son false sin
# Weave::Active() (un test de un global a 0): cada linea anadida en los 5 ficheros del draw desde 419e12b5d (antes de
# 2e), quitadas esas puertas y los comentarios, es el texto de antes salvo llaves (sim-estaticas/apagado.py): con las
# puertas en false el codigo de cada sitio es el de la base. Distrust/TakeDistrust/t_distrust solo en el weave.
check '\b(TakeDistrust|Distrust)\(|\bt_distrust\b' "$WEAVE|^src/graphics/host_gpu/renderer/weaveImageDebts\.cpp:"
D2E='src/graphics/host_gpu/renderer/renderDraw.cpp src/graphics/host_gpu/renderer/pipeline/descriptors.cpp src/graphics/host_gpu/renderer/cache/bufferCache.cpp src/graphics/host_gpu/renderer/cache/textureCache.cpp src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp'
# (2f): las puertas de 2f (Refuse en la entrada de las busquedas, deudas del empalme, diagnosticos, oclusion, bufer de
# fallos, anillo y conjuntos) en los mismos y en los demas ficheros que toca 2f, con el mismo apagado.py.
D2F="$D2E src/graphics/guest_gpu/graphicsRun.cpp src/graphics/guest_gpu/command_processor/pm4Handlers.cpp src/graphics/host_gpu/renderer/occlusionQueries.cpp src/graphics/host_gpu/renderer/cache/faultManager.cpp src/graphics/host_gpu/renderer/cache/streamBuffer.cpp src/graphics/host_gpu/renderer/pipeline/descriptorHeap.cpp src/graphics/host_gpu/timeline.h src/graphics/host_gpu/renderer/cache/bufferCache.h src/graphics/host_gpu/renderer/cache/textureCache.h"
# (2f-b): deudas de imagen, enlace del draw del worker, losas (monton y anillo) y mutex del renderizador; mismo
# apagado.py (con las equivalencias de 2f-b) y los ficheros nuevos que toca 2f-b.
D2FB="src/graphics/host_gpu/renderer/cache/streamBuffer.h src/graphics/host_gpu/renderer/pipeline/descriptorHeap.h src/graphics/host_gpu/renderer/image/image.h src/graphics/host_gpu/renderer/image/image.cpp src/graphics/host_gpu/renderer/image/imageView.cpp src/graphics/host_gpu/renderer/render.h src/graphics/host_gpu/renderer/renderContext.h"
python3 -I tools/weave-b/sim-estaticas/apagado.py . 419e12b5d $D2F $D2FB || fail=1
python3 -I tools/weave-b/sim-deudas/llamadores.py . || fail=1
# (2f): el cuerpo del worker solo en el weave; Refused/Refuse solo dentro de las puertas (apagado.py) o en el weave.
# (18/12 e) pm4Handlers.cpp: solo un static_assert de compilacion (bits GCR) con Weave::Walk.
check 'DrawBodies::|weave-draw\.h|weave-walk\.h|Weave::Walk::' "$WEAVE|^src/graphics/host_gpu/renderer/(cache/bufferCache|renderContext)\.h:[0-9]+:(#include \"local/weave-draw\.h\" // wolv-weave-b \(2f-b\)|\s+return Weave::DrawBodies::Slab(Heap|Ring)\(\);)|^src/graphics/guest_gpu/command_processor/pm4Handlers\.cpp:[0-9]+:(#include \"local/weave-walk\.h\" // wolv-weave-b \(18/12 e\)|// wolv-weave-b \(18/12 e\): los mismos bits|static_assert\(GcrGl|\s+GcrGl)"
check '^[^/]*Weave::Refused\b' "$WEAVE"
check '\bThreadWorker\(' "$WEAVE|^src/graphics/host_gpu/renderer/renderCompute\.cpp:|^src/graphics/host_gpu/renderer/pipeline/(weaveProgramLookup\.h|pipelineCache\.cpp:[0-9]+:.*WeaveProgram::ThreadWorker\(\), lookup\);)"
grep -q 'EXIT_IF(t_thread == Thread::None);' src/local/weave.cpp && echo "ok  Weave::Refuse sale si lo llama un hilo que no es del weave" || { echo "FALTA guarda en Refuse"; fail=1; }
grep -q 'return Active() && t_thread != Thread::None;' src/local/weave.h && grep -q 'if (!OffGpuThread()) \[\[likely\]\]' src/local/weave.h && \
  echo "ok  OffGpuThread/KeepsOut: false sin Weave::Active()" || { echo "FALTA puerta Active en OffGpuThread/KeepsOut"; fail=1; }
# Protect con 4 argumentos (proteccion anterior): solo write-guard.h
hits=$(git grep --untracked -n -E 'VirtualMemory::Protect\([^;]*,[^;]*,[^;]*,' -- 'src/*.cpp' 'src/*.h' 'src/*.inc' | grep -v -E "$WEAVE")
[ -n "$hits" ] && { echo "ALCANZABLE SIN WEAVE: Protect(old)"; echo "$hits"; fail=1; } || echo "ok  Protect(..., old_mode): solo en el weave"
# FreshMemory::Enabled exige Weave::Enabled(): MarkBacking no crea nada con el weave apagado
grep -q 'if (!Weave::Enabled()) return false;' src/local/fresh-memory.h && echo "ok  FreshMemory exige Weave::Enabled()" || { echo "FALTA puerta Weave en fresh-memory.h"; fail=1; }
# Los interruptores nuevos nacen a 0
grep -E '\{[1-9]' src/local/weave-switches.cpp && { echo "interruptor encendido por defecto"; fail=1; } || echo "ok  interruptores nuevos a 0"
# (2g-2j): el lector, el empalme y el log (weaveTurn.cpp, weave-cut.h) solo detras de Weave::Enabled()/Active() o en
# las ramas de un worker; ReadSwitches no toca nada sin KYTY_WEAVE=1; NoteGameFlip cuenta solo con Enabled(); el resto
# de ganchos nuevos (Enqueue, Process, ProcessPm4, DrawIndex/DrawIndexAuto, parada) los quita apagado.py arriba.
check 'WeaveTurn::|weaveTurn\.h|weave-cut\.h|Weave::Cut::' "$WEAVE|^src/graphics/host_gpu/renderer/(renderCompute\.cpp|render\.h):|^src/graphics/guest_gpu/graphicsRun\.cpp:[0-9]+:(\s*//|\s+if \(!IsAsyncComputeQueue\(\) && WeaveTurn::SplicedDispatch\(\)\) \{)|^src/graphics/guest_gpu/graphicsRun\.cpp:[0-9]+:(#include|.*if \(Weave::(Enabled|Active)\(\)|\s+submission\.weave_seq = WeaveTurn::Feed|\s+WeaveTurn::(AtSubmission|AtPacket)\(|\s+if \(first_slice && submission\.weave_seq != 0\))|^src/graphics/host_gpu/renderer/cache/bufferCache\.cpp:[0-9]+:(#include|\s+(Libs::Graphics::)?WeaveTurn::(NoteBufferUse|NoteDebt|NoteBufferWrite|NoteSecondMiss))|^src/local/weave-draw\.cpp:|^src/graphics/guest_gpu/command_processor/pm4Handlers\.cpp:[0-9]+:(#include \"graphics/guest_gpu/weaveTurn\.h\" // wolv-weave-b \(18/12 c\)|\s+if \(Weave::Active\(\) && WeaveTurn::SplicedFlush\(\)\) \[\[unlikely\]\] \{|\s+const bool spliced = Weave::Active\(\) && WeaveTurn::SplicedFlush\(\);)"
check '\b(SpliceChunks|WeaveDrawDifference|WeaveFlushBarrier)\(' "$WEAVE|$SCHED|^src/graphics/guest_gpu/command_processor/(commandProcessor\.h|commandProcessorState\.inc):"
check 'Weave::(ReadSwitches|NoteGameFlip|TakeGameFlips)\(' "$WEAVE|^src/main\.cpp:[0-9]+:\s+Weave::ReadSwitches\(\);|^src/graphics/presentation/videoOut\.cpp:[0-9]+:\s+if \(Weave::Enabled\(\)\) \[\[unlikely\]\] Weave::NoteGameFlip\(\); // wolv-weave-b \(2j\)"
awk '/^void ReadSwitches\(\) \{/{f=1;n=0} f{n++; if(n==3){print; exit}}' src/local/weave.cpp | grep -q "if (on == nullptr || on\[0\] != '1') return;" && echo "ok  ReadSwitches: sin KYTY_WEAVE=1 vuelve sin leer ni escribir nada" || { echo "FALTA la salida de ReadSwitches sin KYTY_WEAVE"; fail=1; }
grep -A2 '^void NoteGameFlip() noexcept {' src/local/weave.cpp | grep -q 'if (Enabled()) \[\[unlikely\]\]' && echo "ok  NoteGameFlip: solo con Weave::Enabled()" || { echo "FALTA puerta en NoteGameFlip"; fail=1; }
python3 -I tools/weave-b/sim-estaticas/apagado.py --2g . 61d1fe554 src/graphics/guest_gpu/graphicsRun.cpp src/graphics/host_gpu/renderer/cache/bufferCache.cpp src/graphics/host_gpu/renderer/cache/bufferCache.h src/graphics/host_gpu/renderer/cache/textureCache.h src/graphics/host_gpu/renderer/renderContext.h src/graphics/host_gpu/renderer/commandScheduler.h src/graphics/guest_gpu/graphicsRun.h src/graphics/guest_gpu/command_processor/commandProcessor.h src/graphics/presentation/videoOut.cpp || fail=1
check '\bGetPageManager\(' "$WEAVE|^src/graphics/host_gpu/renderer/renderContext\.h:"
check '\bweave_seq\b' "$WEAVE|^src/graphics/guest_gpu/graphicsRun\.(h|cpp):"
# (18/12) SplicedFlush (TriggerEvent y, 18/12 c, CpOpAcquireMem; 18/12 e, CpOpReleaseMem: tras Weave::Active()) y WorkerFlush (solo un worker).
check '\b(SplicedFlush|WorkerFlush)\(' "$WEAVE|^src/graphics/guest_gpu/graphicsRun\.cpp:[0-9]+:\s+if \(Weave::Active\(\) && WeaveTurn::SplicedFlush\(\)\) break;|^src/graphics/guest_gpu/command_processor/pm4Handlers\.cpp:[0-9]+:\s+(if \(Weave::Active\(\) && WeaveTurn::SplicedFlush\(\)\) \[\[unlikely\]\] \{|const bool spliced = Weave::Active\(\) && WeaveTurn::SplicedFlush\(\);)"
check 'WeaveCommitUse\(' "$WEAVE|^src/graphics/host_gpu/renderer/cache/bufferCache\.(h|cpp):"
# (18/12 f) El render pass a traves del empalme: m_weave_lazy solo se pone con Recorder::weave_pass, que solo pone el weave
# (sin el, BeginRendering no entra en la rama nueva); t_vk_flow solo cuenta (lo lee el informe del weave).
check 'weave_pass = true' "^src/local/weave-draw\.cpp:"
check 'm_weave_lazy *= ' "^src/graphics/host_gpu/renderer/(render\.h|context\.cpp|commandScheduler\.cpp):"
check 'WeaveAbsentReport\(' "$WEAVE|^src/graphics/host_gpu/renderer/cache/textureCache\.(h|cpp):"
# wolv-weave-c: el censo de dispatches. Scope solo con Weave::Active() (sin el weave la profundidad del hilo queda en
# 0 y Probing/NoteDeferred/NoteRan/NoteRt no hacen nada); renderCompute.cpp comparado con la base sin las puertas.
check 'DispatchCensus::Scope ' "^src/local/weave-dispatch-census\.h:|^src/graphics/guest_gpu/graphicsRun\.cpp:.*Scope census_\(Weave::Active\(\), "
check 'DispatchCensus::(Report|NoteSrtWait)\(' "^src/local/weave-dispatch-census\.h:|^src/graphics/guest_gpu/weaveTurn\.cpp:|^src/graphics/guest_gpu/graphicsRun\.cpp:"
python3 -I tools/weave-b/sim-estaticas/apagado.py . 8b7b943a2 src/graphics/host_gpu/renderer/renderCompute.cpp src/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp src/graphics/guest_gpu/graphicsRun.cpp || fail=1
# wolv-weave-c (18-12g, paso 2 de la opcion B): computo sin crear. Las busquedas nuevas solo en su fichero (aun sin
# llamadores fuera del weave); Mark/Clear de claves listas solo tras Weave::Enabled(); los 3 emplace de computo dentro de
# WeaveCompute::Publish y el borrado de NoteRtDispatch dentro de un Hold (no-op sin el weave); apagado.py arriba.
CCX='^src/graphics/host_gpu/renderer/pipeline/(pipelineCache\.(h|cpp)|weaveComputeLookup\.h):'
check '\b(GetComputeProgramNoCreate|GetComputePipelineNoCreate|GetComputeNoCreate|FindPipelineNoCreate|NoteComputeReady)\(' "$WEAVE|$CCX|^src/graphics/host_gpu/renderer/renderCompute\.cpp:"
check 'weaveComputeLookup\.h' "$WEAVE|$CCX|^tools/|^src/graphics/host_gpu/renderer/renderCompute\.cpp:"
[ "$(grep -c 'm_compute_pipelines.emplace' $PC)" = 0 ] && [ "$(grep -c 'WeaveCompute::Publish(m_compute_pipelines' $PC)" = 3 ] && \
  grep -q 'if (Weave::Enabled() && program && &cache == m_program_cache.get()' $PC && \
  [ "$(grep -c 'if (Weave::Enabled()) compute_ready.Clear(weave_shared);' $PC)" = 2 ] && \
  echo "ok  computo: altas con Publish (Hold), claves listas solo con el weave" || { echo "computo fuera de Publish/puertas"; fail=1; }
# Unico cambio en un camino existente: hostException compara RIP con la etiqueta de GuardedCopy (sin llamadores fuera del weave)
# wolv-weave-c (pasos 4-5): los dispatches en las parcelas. Lo nuevo de renderCompute.cpp (WeaveDispatchDirect y sus
# #include) y de render.h esta entre las marcas "(pasos 4-5) solo weave" (apagado.py lo quita y compara con la base);
# WeaveDispatchDirect solo se llama tras `if (Weave::OffGpuThread())`; la rama de CommandProcessor::DispatchDirect
# entre las marcas "(paso 5) solo weave", dentro de `if (Weave::Active())`.
python3 -I tools/weave-b/sim-estaticas/apagado.py . 41a9567fb src/graphics/host_gpu/renderer/renderCompute.cpp src/graphics/host_gpu/renderer/render.h src/graphics/guest_gpu/graphicsRun.cpp || fail=1
outside=$(awk '/\/\/ ---- wolv-weave-c \(pasos 4-5\) solo weave/{b=1} /\/\/ ---- fin \(pasos 4-5\)/{b=0} !b && /WeaveTurn::|ThreadWorker\(|NoCreate\(|weaveComputeLookup\.h|weaveTurn\.h/ && !/^\s*\/\//{print FILENAME":"FNR": "$0}' src/graphics/host_gpu/renderer/renderCompute.cpp)
[ -z "$outside" ] && echo "ok  renderCompute.cpp: lo del weave de dispatches solo en su bloque" || { echo "renderCompute.cpp fuera del bloque:"; echo "$outside"; fail=1; }
[ "$(grep -c 'WeaveDispatchDirect(buffer, ' src/graphics/host_gpu/renderer/renderCompute.cpp)" = 1 ] && \
  grep -B1 'WeaveDispatchDirect(buffer, ' src/graphics/host_gpu/renderer/renderCompute.cpp | grep -q 'if (Weave::OffGpuThread()) \[\[unlikely\]\]' && \
  awk '/\/\/ ---- wolv-weave-c \(paso 5\) solo weave/{b=1;n++} b&&/if \(Weave::Active\(\)\) \[\[unlikely\]\] \{/{a++} /\/\/ ---- fin \(paso 5\)/{b=0} END{exit !(n==1&&a==1)}' src/graphics/guest_gpu/graphicsRun.cpp && \
  echo "ok  dispatches del weave: WeaveDispatchDirect solo tras OffGpuThread, rama de DispatchDirect tras Weave::Active()" || { echo "dispatches del weave: puertas"; fail=1; }
# wolv-weave-d: el balance (weave-balance.h, TakeHoldStats, AfterPacket/NoteGpuWait) solo en el weave o tras
# Weave::Active() (una linea `if (Weave::Active()...) [[unlikely]] WeaveTurn::...;` que apagado.py quita); el contador de
# Holds esta dentro de Hold::Open, que solo se llama con Weave::Active(); los atajos que se quedan (ShortcutsKept) solo
# se tocan en ReadSwitches tras KYTY_WEAVE=1.
check 'Weave::Balance::|weave-balance\.h' "$WEAVE"
check '\b(TakeHoldStats|TakeWorkerStats)\(' "$WEAVE"
check 'WeaveTurn::(AfterPacket|NoteGpuWait)\(' "$WEAVE|^src/graphics/guest_gpu/graphicsRun\.cpp:[0-9]+:\s+if \(Weave::Active\(\)( && m_interrupt_event_id == 0)?\) \[\[unlikely\]\] WeaveTurn::(AfterPacket|NoteGpuWait)\("
grep -A2 'Hold() noexcept {' src/local/weave.h | tr -d '\n\t' | grep -q 'if (Active()) \[\[unlikely\]\]Open();' && echo "ok  Hold::Open (y su contador nuevo) solo con Weave::Active()" || { echo "FALTA puerta Active en Hold"; fail=1; }
check 'ShortcutsKept' "^src/local/weave\.cpp:"
# wolv-weave-d (re-busqueda de imagenes): solo el empalme (weaveTurn.cpp) y la rama de worker de FindImage las llaman;
# lo nuevo de textureCache.cpp va entre las marcas "wolv-weave-d solo weave" (apagado.py lo quita).
check '\b(WeaveStillFinds|WeaveLookupOffRange)\(' "$WEAVE|^src/graphics/host_gpu/renderer/cache/textureCache\.(h|cpp):"
check '\bWeaveNoteImageLookup\(' "$WEAVE|^src/graphics/host_gpu/renderer/weaveImageDebts\.(h|cpp):|^src/graphics/host_gpu/renderer/cache/textureCache\.cpp:[0-9]+:\s+WeaveNoteImageLookup\(desc, exact_format, id, WeaveLookupOffRange\(desc, id\)\);"
awk '/ImageId TextureCache::FindImage\(ImageDesc& desc, bool exact_format\) \{/{f=1} f&&/WeaveNoteImageLookup/{print; exit}' src/graphics/host_gpu/renderer/cache/textureCache.cpp | grep -q . && \
  awk '/ImageId TextureCache::FindImage\(ImageDesc& desc, bool exact_format\) \{/{f=1;n=0} f{n++; if (n==3) {print; exit}}' src/graphics/host_gpu/renderer/cache/textureCache.cpp | grep -q 'if (Weave::OffGpuThread()) \[\[unlikely\]\] {' && \
  echo "ok  FindImage: la busqueda apuntada solo en la rama de worker (tras OffGpuThread)" || { echo "FindImage: nota fuera de la rama de worker"; fail=1; }
check 'weave-reresolve\.h|Weave::ReResolve::' "$WEAVE"
check '\bWeaveNoteImageLink\(' "$WEAVE|^src/graphics/host_gpu/renderer/weaveImageDebts\.(h|cpp):|^src/graphics/host_gpu/renderer/pipeline/descriptors\.cpp:[0-9]+:\s+if \(Weave::OffGpuThread\(\)\) \[\[unlikely\]\] WeaveNoteImageLink\(id\);"
python3 -I tools/weave-b/sim-estaticas/apagado.py . 9e322ba12 src/graphics/host_gpu/renderer/pipeline/descriptors.cpp src/graphics/host_gpu/renderer/cache/textureCache.cpp src/graphics/host_gpu/renderer/cache/textureCache.h src/graphics/guest_gpu/graphicsRun.cpp || fail=1
[ $fail = 0 ] && echo "APAGADO = IDENTICO: ningun camino nuevo alcanzable sin KYTY_WEAVE" || echo "FALLO"
exit $fail
