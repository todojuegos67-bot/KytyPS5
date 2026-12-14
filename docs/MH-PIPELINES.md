# MH-PIPELINES: pipelines, catálogos de tabla y secundarios para el render multihilo

Rama `kyty-mh-pipelines` (desde `tj/tirones-gpu`). Pieza para el orquestador (`kyty-base-multihilo`,
`docs/DISENO-MULTIHILO.md`): N≥1 hilos de traducción por el mismo camino, sin especulación, y una materialización
serial corta en orden. **El SPIR-V emitido no cambia** (ninguna clave de caché cambia). **Con un solo hilo el
comportamiento es idéntico** (todo lo nuevo solo actúa con `Role() != 0` o con Lanes creados).

## 1. Caché de pipelines (`pipeline/pipelineCache.{h,cpp}`)

Estado tras esta rama:

| Operación | Concurrencia |
|---|---|
| Acierto de pipeline de compute / gráficos | sin cerrojo con `KYTY_CACHE_MT=1` (`FindComputeFast`, `FindGraphicsFast`, índice de solo inserción `local/cache-mt.h`); si no, bajo `m_mutex` |
| Fallo, creación síncrona o asíncrona (`TryCreate*Async`, `m_pending_*`) | bajo `m_mutex`; la compilación va a los trabajadores (inserción diferida: se publica en la siguiente búsqueda que la encuentra terminada) |
| Programas (`GetGraphicsPrograms`, `GetComputeProgram` → `ProgramCache::Get`) | bajo `m_mutex` (serializado, correcto) |
| **Resultados por llamada** `PipelineWaiting()`, `TablePending()`, `TableWaiting()`, `normal_async` | **ahora `thread_local`** (antes un miembro compartido: el hilo B podía leer la espera del hilo A y dejar un par esperando a otra compilación) |

Uso desde un hilo de traducción: llamar `TryCreate*` y, si devuelve null, leer `PipelineWaiting()` **en el mismo hilo**
(es estático y por hilo). Igual con `GetGraphicsPrograms` → `TablePending()` / `TableWaiting()`.

## 2. Catálogos del modo tabla (`local/table-xpr.inc`, `render.h`)

Modelo (ya existente, ahora apto para varios lectores):

- **Dueño** (`Role() == 0`, el ejecutor del hilo de render o el traductor 0): el único que crea pares/dispatches,
  planes, variantes, conjuntos de imágenes y estados; los cambios estructurales bajo `CatalogWrite()` (exclusivo).
- **Lectores** (traductores 1..8): `ReadCatalogOf(dueño, rol)` una vez al crear su ejecutor (`Roles = 9`). Leen bajo
  `CatalogRead()` (compartido, `TejLinea::BrLock`, contador por hilo). Solo escriben sus propias ranuras por rol
  (`generation[rol]`, `last_set[rol]`, `validated_frame[rol]`...) y su propia `TableXpr` (TableBlocks, anillo, memos).
- **Fallo en un lector** (par no aprendido, variante pendiente o rechazada, sombreadores cambiados): devuelve `Native`
  y el draw va por el camino normal. El aprendizaje es del dueño: es la inserción diferida (el dueño lo aprende al
  pasar por ese par; nunca se inserta desde un lector).
- **Barrido** (`TableSweepPairs`): no corre mientras haya lectores (`m_catalog_readers`), así un `Pair*` de un lector
  nunca queda colgando; los reinicios (`TableReset`) conservan el nodo y suben `epoch`.

Cambios de esta rama:

- **Memo del último par / dispatch por lector**: antes solo el dueño tenía `found_pair` / `found_dispatch`; ahora cada
  lector guarda el suyo en su propia tabla (sin hash ni `find` en draws seguidos del mismo par). `DropStaleCatalog`
  lo borra cuando el `epoch` del dueño se movió.
- **`variant_hint`**: solo lo lee y escribe el dueño (antes lo escribían todos los lectores a la vez: carrera).

## 3. Secundarios por hilo (`renderer/mhSecondaries.{h,cpp}`)

```cpp
MhSecondaries::Pools pools(device, queue_family);              // uno, del orquestador
// hilo de traducción i:
auto& lane = pools.ForThread(i);                               // su VkCommandPool (solo lo usa ese hilo)
vk::CommandBuffer cb = lane.Begin(inheritance, completed_tick); // recicla si la GPU ya terminó con uno
/* grabar */
MhSecondaries::Recorded r = lane.End(orden_del_trozo);          // o lane.Discard()
// orquestador, en la materialización serial:
pools.Execute(primario, lote_de_Recorded, tick_de_la_entrega);  // ordena por `order`, un vkCmdExecuteCommands
cmd.InvalidateGraphicsState();                                  // el estado ligado del primario ya no vale
```

- Un pool por hilo; `vkCmdExecuteCommands` solo sincroniza el pool del primario.
- Reciclado: cada secundario lleva el tick de su entrega; su hilo lo reutiliza cuando `completed_tick >= tick`
  (nunca espera a la GPU). `submit_tick` no puede ser 0 ni `UINT64_MAX`.
- `Inheritance.inside_rendering = false` (recomendado): el orquestador cierra el pase (`EndRendering`) y cada
  secundario abre el suyo, como `rn-envio`. Con `true` se usa `VkCommandBufferInheritanceRenderingInfo` y el primario
  debe haber empezado el pase con `VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT`.
- Solo Vulkan 1.0 + dynamic rendering (1.3, ya obligatorio): vale para NVIDIA, AMD e Intel.

## 4. Lo que queda para el orquestador

- Crear los ejecutores lectores con `ReadCatalogOf` y el traductor 0 como dueño (o el hilo de render).
- `CommandScheduler` aún graba en un primario por hilo (`Recorder`); para grabar en un secundario hay que poner
  `cb` como el `CommandBuffer` actual del hilo (`SetThreadRecorder` o equivalente).
- Comprobado: `clang -fsyntax-only` sin errores nuevos (los mismos errores del entorno antes y después:
  cabeceras generadas de shaders que faltan aquí). Sin probar en el PC.
