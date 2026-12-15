# MH-BUFFERS: caché de búferes para el render multihilo

Rama `kyty-mh-buffers`, base `tj/tirones-gpu`. Contrato con el orquestador (`kyty-base-multihilo`,
`docs/DISENO-MULTIHILO.md` §8). Interruptor: `KYTY_MH_BUFFERS`.

| Valor | Efecto |
|---|---|
| 0 (por defecto) | Apagado. Es idéntico a antes: no hay espejo ni RAM extra, y `LookupBufferMh` siempre da miss. |
| 1 | Encendido. |
| 2 | Encendido y con verificación: cada `FindBuffer` del hilo de render compara la tabla con el espejo. El informe `[mh-buffers]` de `[techo]` muestra «diferencias», que debe ser 0. |

## Piezas (`src/local/buffercache-mh.h`)

- **`BcMh::Index`**: copia sin cerrojo de `m_page_table` (página de 16 KiB → `BufferId` empaquetado en un `atomic<uint64_t>`).
  - La escribe solo el hilo de render en `ChangeRegister`, en el mismo bucle que `m_page_table`.
  - Los cubos se publican con release y no se liberan hasta el destructor.
  - Nunca hay lectura partida de índice y generación.
- **Épocas de lector (EBR)**: `BcMh::ReadSection`.
  - Mientras haya una sección abierta, ningún `Buffer` que el hilo haya podido ver se destruye.
  - `DeleteBuffer` toma la marca `BcMh::Retire()` después de `Unregister`.
  - `EraseRetired` deja el borrado para otra pasada hasta que `BcMh::Reclaimable(marca)` lo permita. Esto solo retrasa la liberación y nunca hace esperar a nadie.
  - Cada hilo usa una ranura de 64 posibles; la toma en su primera sección y la devuelve al terminar (destructor
    `thread_local`), así los hilos que nacen y mueren no las agotan (test: 300 hilos de vida corta, 0 sin ranura).
- **Sellos de página limpia (§13)**: `BcMh::StampsClean` y un segundo `Index` (`m_mh_limpia`).
  - El hilo de render (al salir de `SynchronizeBuffer`, `MhPublishClean`) sella cada página de 16 KiB cuyas páginas del
    tracker están, bajo el cerrojo de su región, limpias de CPU y protegidas contra escritura, sin protecciones en cola y
    con la región no volátil: sello = época de CPU de la región + 1 (`MemoryTracker::MhCertify`).
  - La época de la región sube antes de que una página pase a sucia o se deje escribir (`RegionManager::ChangeState`).
    Por eso una escritura de la CPU sin subir (o una página sin vigilar, no-watch, nativa o con protección en cola)
    nunca tiene sello == época + 1.

## T: seguro desde hilos de traducción, sin cerrojos

| Función | Qué hace |
|---|---|
| `BcMh::ReadSection` (RAII, anidable) | Abrirla antes de la primera búsqueda de un trozo y cerrarla cuando se haya materializado ese trozo. Mientras está abierta, los `Buffer*` devueltos siguen siendo válidos. |
| `BufferCache::LookupBufferMh(vaddr, size, MhHit&)` | Devuelve true con `{id, buffer, offset, epoch, sello}`, o false si es un miss. Solo lee: no crea, no registra, no drena, no toca la LRU ni hace `mprotect`. Da miss (corta el trozo) con una lectura de vuelta pendiente sobre el rango o si alguna página no tiene sello == época actual de su región + 1 (escrituras de la CPU sin subir, protección abierta o en cola; rango de más de 4 MiB). |
| `Buffer::Handle()`, `CpuAddress()`, `Size()`, `Offset()` del acierto | Son campos inmutables y se pueden leer dentro de la sección. |

No hay que leer desde T `is_deleted`, la LRU, `m_buffers`, `m_page_table` ni nada de `FindBuffer`, `ObtainBuffer` u otras funciones que puedan crear.

## M: diferido a la materialización serial (hilo de render, en orden del juego)

- **`BufferCache::MaterializeBufferMh(vaddr, size, const MhHit*)`**: devuelve exactamente lo que `FindBuffer(vaddr, size)` daría en ese punto.
  - Primero drena las lecturas de vuelta del rango.
  - Si no hubo cambios de registro sobre esos bytes desde `hit->epoch` (`RegisteredOverlapSince`), el id es `hit->id`.
  - Si los hubo, o si fue un miss, llama a `FindBuffer`, que crea y registra.
  - (§13) Si el id es el del acierto, vuelve a mirar los sellos con el estado real (bajo el cerrojo de cada región). Si
    alguna página se ensució entre el acierto y aquí (la suma de sellos cambia, las épocas solo crecen), devuelve
    `BufferId {}`: id distinto, el orquestador descarta y re-traduce; la re-traducción da miss y su petición M pasa por
    `ObtainBuffer` (subir y proteger solo en el hilo de render).
- Quedan en M:
  - la creación y el registro o baja de búferes, junto con sus uniones y saltos;
  - `ObtainBuffer`, con sus subidas y protecciones;
  - `MarkGpuWritten`;
  - las lecturas de vuelta;
  - el sellado de páginas limpias (`MhPublishClean`);
  - el recolector y la desfragmentación.

Si un acierto se revalida y el id cambia, los comandos que el traductor grabó con el `VkBuffer` antiguo no valen. En ese caso el orquestador tiene que cortar el trozo en ese draw y volver a traducir el resto, igual que en un miss.

## Por qué con un solo hilo el comportamiento es idéntico

Con `KYTY_MH_BUFFERS=0` el resultado es el mismo que antes:
- no hay espejo;
- la marca vale 0, así que `Reclaimable` siempre devuelve true;
- `PublishReadbackMt` se comporta igual;
- `m_retired` solo pasa de `pair` a un struct con los mismos `.first` y `.second`.

Con N=1 y `MaterializeBufferMh`, el resultado es el de `FindBuffer`, porque se drena lo mismo y la comprobación de época cubre a nivel de byte cualquier cambio sobre el rango.

## Época de un acierto

`epoch` es la época de registro leída antes del índice, menos 1. El motivo es que `ChangeRegister` sube la época antes de escribir las páginas. Así, un cambio que aún esté a medias entra en la comprobación de M.

## Test

`tests/BufferCacheMhTests.cpp` (objetivo `buffercache_mh_tests`) usa 1 escritor y 8 lectores durante 3 s, con canarios que detectan el uso después de liberar.

Compilación con ThreadSanitizer:

```
g++ -std=c++20 -O1 -g -fsanitize=thread -Isrc tests/BufferCacheMhTests.cpp
```

Resultado: 0 errores y TSan sin avisos. Con -O2 hizo 347 M lecturas con 0 errores.

§13 (sellos): 2 hilos del juego escribiendo, el render subiendo y sellando, 6 lectores; 3 semillas × 2 s: 0 aciertos
sobre páginas sucias (≈4,8 M aciertos de ≈21 M búsquedas, ≈15 M escrituras). Control que no mira la época: 3,4 M
aciertos sobre páginas sucias (detectado). TSan limpio.

## Prohibido grabar (rama `pg3`, API `mt/prohibidoGrabar.h`, docs/DISENO-MULTIHILO.md §24)

Durante la prevalidación de un segmento (un `Mt::Prohibido::Ambito` abierto en el hilo), todo punto de
`bufferCache.cpp` y `streamBuffer.cpp` que grabaría en el primario (subida, copia, barrera, Flush, limpieza, espera o
cambio del planificador) comprueba lo PRIMERO del cuerpo, antes de cualquier efecto (censos, LRU, protecciones, sellos,
épocas, cursores del anillo, registro): `if (PGrab::Necesita(Punto)) return <neutro>;`. El llamante mira
`Ambito::necesita()` y manda el segmento entero a serie.

Consultas puras (con el modo activo no cambian nada; si hace falta grabar, `Necesita` y salida neutra):
- `ObtainBuffer`: solo un acierto de lectura limpio de `LookupBufferMh` (sin escritura ni texel ni id dado) devuelve
  `{buffer, offset}`; lo demás `Necesita(Subida)` → `{nullptr, 0}` (sin MarkGpuWritten, sin LRU, sin subidas).
- `FindBuffer`: acierto de `LookupBufferMh` → su id; si crearía, registraría o uniría: `Necesita(Copia)` → `BufferId {}`.
- `SynchronizeBuffer`: lectura sin texel y limpia (`known_cpu_clean` o sellos §13 con cargas atómicas; no
  `IsRegionCpuModified`, cuyo HotLazy cambia estado) → `false` sin sellar; lo demás `Necesita(Subida)` → `false`.
  (Única huella de una consulta pura: la ranura EBR de `ReadSection` y los contadores de estadística de BcMh.)

Inventario (49 sitios; `tests/ProhibidoGrabarBuffersCheck.py` comprueba que la comprobación es la primera sentencia):

| Archivo | Sitio | Punto | Salida |
|---|---|---|---|
| bufferCache | ObtainBuffer, FindBuffer, SynchronizeBuffer | Subida / Copia / Subida | consulta pura (arriba) |
| bufferCache | CreateBuffer, JoinOverlap (uniones), SplitUnmappedBuffers | Copia | `BufferId {}` / nada |
| bufferCache | UploadDirtyRanges, UploadCopies, WriteDataBuffer, ObtainMallaNativa, ObtainBufferForImage, StageImagePieces, EnsureBdaReadable, EnsureBufferContents, SynchronizeRegionRequest, SynchronizeBuffersInRange | Subida | nada / `{nullptr, 0}` / `vk::Buffer {}` |
| bufferCache | BeginGuestReadback, DownloadBufferMemory, ReadMemory (lecturas de vuelta) | Copia | `nullptr` / nada |
| bufferCache | FinishGuestReadback, PrefetchMarca (Flush del planificador, bufferCache.cpp:527/579/1104) | Flush | nada |
| bufferCache | TryReportLodStatsOnGpu, ReportLodStats (EndRendering + barreras + Finish) | Barrera | `false` / nada |
| bufferCache | GrowBdaTable, FillBuffer (Limpieza), CopyBuffer, CopyLinear, CopyGuestMemory, ScheduleCopyFeedback | Copia | nada |
| bufferCache | Defragment, BufRamPass, MoveSpilledBufferBack (desfragmentación) | Copia | nada / `false` |
| bufferCache | Trad1RenoteWritten (MarkGpuWritten), InvalidateMemoryForWrite, RunGarbageCollector | Otro | `false` / nada |
| bufferCache | FlushFeedbackBatch, FlushPrologueCopies (ganchos del envío) | Copia | nada |
| streamBuffer | StreamBuffer::Map, Commit, Copy (cursores del anillo, vigilancias) | Subida | `{nullptr, 0}` / nada / `0` |
| streamBuffer | WaitPendingOperations, ResolvePendingTicks | Otro | `false` / nada |
| streamBuffer | Buffer::Write, Flush, FlushBufferReclaimer | Subida / Flush | nada |
| streamBuffer | Buffer::CopyFrom, CopyInRun, Fill, MakeResident | Copia / Limpieza / Otro | nada |

Cubiertas sin comprobación propia (motivo en el script): constructor de BufferCache, WriteBufferReport (diagnóstico),
PrefetchHelperRun (su hilo, sin Ambito), `Buffer::~Buffer`, `BufferReclaimer::Flush` (la llama FlushBufferReclaimer).

Con KYTY_MT=0 nadie abre un Ambito: `Necesita`/`Activo` leen un `thread_local` falso y devuelven false; el resto del
código es byte a byte el de antes (el script lo reconstruye quitando solo lo añadido: igual a `origin/pg-api`).

Pruebas (15/12, gcc 13):
- `tests/ProhibidoGrabarBuffersCheck.py . origin/pg-api`: 49 sitios con la comprobación como primera sentencia, 0
  funciones que graben sin comprobación ni motivo; reconstrucción == base; 4 controles detectados (sin comprobación,
  comprobación tras un efecto, grabación nueva sin comprobación, reconstrucción con un cambio de más).
- `tests/ProhibidoGrabarBuffersSim.cpp` (doble con la API real; páginas, sellos, épocas, registro, LRU, anillo y
  comandos): 9 M pasos (3 semillas × 8 hilos a la vez), 2,8 M avisos y 121 000 consultas puras con el modo activo:
  0 cambios de estado, 0 comandos; modo apagado == referencia sin comprobaciones en los 9 M pasos; contadores de la
  API >= avisos. Control: cada uno de los 39 sitios del doble sin su comprobación, 39 de 39 detectados. TSan
  (2 × 8 hilos): 0 avisos.
  `g++ -std=c++20 -O2 -pthread -I src tests/ProhibidoGrabarBuffersSim.cpp -o /tmp/pgsim && /tmp/pgsim 3000000 3 8`
