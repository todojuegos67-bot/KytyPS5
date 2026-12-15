# MH-TEXTURAS: la caché de texturas con varios hilos de traducción

Rama `kyty-mh-texturas` (desde `tj/tirones-gpu`). Parte de la caché de imágenes del Kyty base multihilo
(`docs/DISENO-MULTIHILO.md`, rama `kyty-base-multihilo`): N≥1 hilos traducen DCBs ya enviados y el hilo de render
ejecuta después una fase serial corta de **materialización**, en el orden de los DCBs.

Ficheros: `src/graphics/host_gpu/renderer/cache/textureCacheMt.h`, `textureCache.h` (`ImageTicket`,
`ResolveImageMt`, `MaterializeImage`), `textureCache.cpp`.

## Regla central: un traductor nunca tiene una imagen

Un hilo de traducción no recibe un `ImageId` ni un `Image&`. Recibe un `TextureCache::ImageTicket` **opaco**: la
petición (`ImageDesc`, `exact_format`, `may_fail`) más lo que vio sin cerrojo (el acierto de `FindImageMt` con su
época de imágenes, la época del mapeo y la de metadatos). Solo `MaterializeImage` (fase serial) convierte un ticket en
`ImageId`, y entonces:

1. Si la época del mapeo (`GpuResourceManager::MappingEpoch`), la de metadatos (`MetaEpoch`) y el acierto que
   `FindImage` vería **ahora** (`FindImageMt`: mismo id y misma `ImageMtEpoch`) son iguales a lo del ticket, usa el
   atajo `UseImageMt`, que además revalida bajo `m_lock` (registrada, misma generación, sin compartir, sin memoria
   mala).
2. Si cualquiera cambió, el acierto se tira y se llama a `FindImage` de cero, en orden.

Por eso es imposible usar una referencia de imagen vieja: no hay referencia hasta la materialización, y la que se da
se comprueba contra las tres épocas en ese momento. Era la causa de los parpadeos del modo 4 (transparencias, fuego,
niebla, partículas): un trabajador usaba la imagen resuelta antes de un cambio de época de imagen o de mapeo.

Un ticket se materializa una sola vez (`EXIT` si se repite o no viene de `ResolveImageMt`).

## Qué es seguro desde un hilo de traducción

| Llamada | Por qué |
|---|---|
| `ResolveImageMt(desc, exact, may_fail, mapping_epoch)` | Sin cerrojo y sin efectos. Lee el índice de solo inserción (`CacheMt::InsertOnlyIndex`) y el par (id, época) con `SeqPair`. Solo da un ticket. El llamador lee `MappingEpoch()` **antes**. |
| `FindImageMt`, `ImageMtEpoch`, `ResolutionEpoch`, `MetaEpoch`, `ImagesEpoch`, `StartEpoch` | Atómicos o índice de solo inserción. |
| `RegisteredOverlapSince` (anillo, `known`) | Anillo sin cerrojo con época escrita la última. |
| `ImageTicket::Desc()`, `HadHit()` | Solo la petición; `HadHit` es estadística. |

Requisito: `CacheMt::Mode()` != 0 (`KYTY_CACHE_MT=1`) para que haya aciertos sin cerrojo; con 0 el ticket no lleva
acierto y la materialización es `FindImage` tal cual.

El orquestador marca cada hilo de traducción con `TexMt::ScopedTranslator` (thread_local).

## Qué se difiere a la materialización (y está prohibido en un traductor)

Todo lo que crea recursos Vulkan, sube datos, cambia layouts, liga memoria dispersa, registra/quita imágenes o toca el
LRU. Desde un traductor estas entradas **abortan** con `[mh-texturas] FATAL` (`TexMt::ForbidOnTranslator`), en vez de
saltarse el trabajo en silencio:

- `FindImage` / `UseImageMt` (vía `FindImageImpl`): crear, reutilizar, alias, vistas de formato, solapes, limpiezas
  de targets, `TouchImage`, `frame_accessed_last`, vaciado de lecturas de GPU, sucios de CPU.
- `RegisterImage` / `UnregisterImage`: cambian la tabla de páginas y suben `m_resolution_epoch`.
- `MaterializeImage`.

Rutas que antes solo miraban `GuestGpu::IsGpuThread()` y ahora miran `TexMtMaterializer()` (`IsGpuThread() &&
!TexMt::IsTranslator()`); con un traductor nunca hacen el trabajo Vulkan:

- Subida nativa a mip sin ligar (`tried_bind`, `image.SparseUpdate`, ~8588).
- Relleno de huecos de mips (`TexHuecos`, `SparseRellenar`, ~6304).
- `MapMemory`: `SparseUpdate` de la imagen dispersa (~9381).
- `UnmapMemory`: desligado disperso parcial y la imagen nativa dispersa que se queda (~9451, ~9464).

`MapMemory`/`UnmapMemory`, las vistas (`ImageView`), los targets, las limpiezas (`ClearMeta`, `IsMetaCleared`) y
las subidas no tienen guardia propia todavía: un traductor no debe llamarlas; van en la materialización.

## Un solo hilo: comportamiento idéntico

- Sin traductores `t_translator` es siempre falso: `TexMtMaterializer()` == `IsGpuThread()` y los `ForbidOnTranslator`
  no hacen nada.
- `MaterializeImage` solo toma el atajo si el `FindImageMt` de ese momento da el mismo acierto que el ticket; entonces
  llama a `FindImageImpl` con la misma entrada que `FindImage`. Si no, llama a `FindImage`. Mismo resultado.
- Sin código de una marca de GPU: válido para NVIDIA, AMD e Intel.

## Uso desde el orquestador

```cpp
// traductor (TexMt::ScopedTranslator activo)
const uint64_t map_ep = resources.MappingEpoch();
auto ticket = textures.ResolveImageMt(desc, exact, may_fail, map_ep);   // se guarda en el trozo
// materialización (hilo de render, en orden)
TextureCache::ImageDesc d;
ImageId id = textures.MaterializeImage(ticket, resources.MappingEpoch(), d);
```

## Vista de solo lectura para grabar (paso 4, 15/12)

Con el ticket opaco un traductor no podía grabar ninguna draw (DISENO-MULTIHILO §13). Ahora, **solo con acierto**, el
ticket lleva un handle de solo lectura (`ImageTicket::Vista()` → `TexMt::VistaMt`): `VkImageView`, `VkImage`, `serial`,
layout esperado, formato de la vista, ancho, alto, capas y muestras (lo que necesitan un descriptor y un render target).

```cpp
// traductor: la seccion es del TROZO (se guarda en su salida), no del hilo
out.seccion = TexMt::Seccion::Abrir();                                   // antes de la primera busqueda
auto t = textures.ResolveImageMt(desc, exact, may_fail, resources.MappingEpoch(), out.seccion);
const TexMt::VistaMt* v = t.Vista();
if (v == nullptr) return Cortar(t.HadHit() ? Motivo::VistaNueva : Motivo::FalloImagen);
if (!plan.Requerir(v->serial, v->layout, elem)) return Cortar(Motivo::TransicionLayout);
// ... graba con v->vista / v->layout (descriptor, VkRenderingAttachmentInfo)
// materializacion (hilo de render, en orden)
ImageId id = textures.MaterializeImage(t, resources.MappingEpoch(), d);
vk::ImageView view = textures.FindTexture(id, d);   // (o FindRenderTarget / FindDepthTarget): subidas, limpiezas: M
// ... image.Transit(...) del uso, como hoy
if (!TextureCache::MtVistaSigue(t, id, view, image.backing.state.layout)) -> descartar desde esa draw (MaterializarAciertos)
// Unir: transiciones previas del plan, secundario; despues out.seccion.Cerrar()
```

- **Dónde sale la vista.** `TexMt::TablaVistas` (textureCacheMt.h): (id empaquetado, clave de la vista) → `VistaMt`,
  publicada por el hilo de render en `FindTexture`/`FindRenderTarget`/`FindDepthTarget` (la vista que ya creó
  `Image::FindView`) y leída sin cerrojo (secuencia por entrada, todo atómico). Un traductor **no crea vistas**: si la
  vista de esa imagen con ese `view_info` y ese tipo de enlace no está publicada, no hay handle y corta (`VistaNueva`).
  Una colisión de clave solo podría dar otra vista viva; la materialización la compara y la tira.
- **Vida (EBR).** Mismo protocolo que `BcMh::ReadSection`, pero la `TexMt::Seccion` pertenece al trozo (la abre el
  traductor, la cierra el orquestador tras unir; puede cerrarse desde otro hilo). `UnregisterImage` quita las vistas de
  la imagen de la tabla **después** de subir la época y toma una marca (`Retirar`). `EraseRetired` no destruye la imagen
  (ni sus vistas, que solo destruye `~Image`) mientras haya una sección abierta con época menor que la marca
  (`TablaVistas::Destruible`, `MinimoAbierto` leído una vez por pasada; si aún quedaba algo publicado, se quita y se
  aplaza a la pasada siguiente). Una imagen aparcada (`ParkImage`) no se destruye: su vista sigue siendo válida; su
  re-registro sube la época y la materialización lo ve.
- **Materialización.** `MaterializarAciertos` del backend: `MaterializeImage` + el `Find*` en orden + la transición del
  uso; `MtVistaSigue(ticket, id, view, layout)` exige mismo id (y por tanto ninguna época cambiada: si cambió, el atajo no
  se toma y `FindImage` da otro id o el mismo con otra vista), misma vista y mismo layout. Si no, se descarta lo grabado
  desde esa draw y se re-traduce (ya está en el orquestador).
- **Layout esperado.** Es una predicción: `MtLayoutEsperado` (las mismas reglas que descriptors.cpp ~2848-2905 y
  renderDraw.cpp ~973) en el momento de publicar; el backend debe llamar a `MtPublicarLayout(id, desc, view, layout)`
  donde la draw en orden hace `image.Transit` para corregirla. Fallar la predicción solo cuesta una re-traducción.
- **Transiciones que dependen del uso = efecto en orden.** El traductor nunca graba barreras. `TexMt::PlanLayouts`
  (uno por secundario): el primer uso de cada imagen en el trozo apunta el efecto «transición previa» (serial, layout,
  elemento); en la unión, la fase en orden emite esas barreras en el primario, fuera del render pass y antes de
  ejecutar el secundario, desde el estado real de la imagen en ese momento (`Image::Transit` como hoy). Un uso posterior
  de la **misma** imagen en el mismo trozo con **otro** layout necesitaría una barrera dentro del secundario: `Requerir`
  da false y el traductor corta (`TransicionLayout`); tras el corte, lo que sigue va en otro secundario con su propio
  plan. Al descartar desde una draw, `DescartarDesde(elem)` quita también sus efectos.
- **Prohibido en un traductor** (sin cambios): crear vistas, cambiar layouts, subir datos. `MtPublicarLayout` aborta
  desde un traductor (`ForbidOnTranslator`).
- **Apagado.** `m_mt_vistas` solo existe con `KYTY_MT=1` y `KYTY_CACHE_MT` != 0. Con cualquiera de los dos a 0: ni
  tabla (0 bytes), ni publicación, ni marcas; `EraseRetired` igual que antes (mínimo `UINT64_MAX`, sin consulta) y el
  `ResolveImageMt` de 5 argumentos devuelve el ticket sin vista.
- RAM con KYTY_MT=1: tabla de 16384 entradas (~1,3 MiB) + índice por imagen.

Simulación: `tests/TexMtSim.cpp` (ver DISENO-MULTIHILO §14).

## Comprobado

- `clang++ -std=c++20 -fsyntax-only` de `textureCache.cpp` limpio; los otros TU que incluyen `textureCache.h` dan los
  mismos errores que la base (cabeceras generadas que faltan en Linux).
- Sin medir en partida: falta que el orquestador lo enganche.

## Prohibido grabar (modo de prevalidación, `mt/prohibidoGrabar.h`)

Durante la prevalidación de un segmento (`Mt::Prohibido::Ambito` en el hilo de render), todo punto de
`textureCache.cpp` que grabaría en el primario (barrera/`Transit`, `EndRendering`, subida, copia/descarga, `Flush`/espera
del planificador, limpieza) consulta ANTES de tocar estado y, si el modo está activo, avisa (`Necesita(Punto)`) y sale
con un valor neutro. El llamante (MaterializaDraw) lo ve con `Ambito::necesita()` / `primero()` y manda el segmento
entero a serie; la caché queda exactamente como estaba.

Dos capas (todas las líneas añadidas llevan `// [PG]`):
1. **Entradas con consulta pura** (decide sin efectos si la serie grabaría, antes del primer cambio de estado, incluso
   antes de `TouchImage`): `PgFindImage`, `PgTexturaLocked`, `PgDccLimpiaLocked`, `PgSucia`, `PgInicializa`.
   Conservadoras: ante la duda avisan (el segmento va a serie sin necesidad, nunca al revés).
2. **Hojas que graban**: guardia a la entrada, antes de cualquier efecto. Con la capa 1 correcta no saltan; garantizan
   0 comandos aunque una consulta fallase.

Inventario (24 sitios directos de grabación + `Image::Transit` + subidas/copias/descargas + caminos de `src/local`):

| Función | Qué graba | Cobertura (punto, valor neutro) |
|---|---|---|
| `FindImageImpl` (y `FindImage`, `UseImageMt`, `MaterializeImage`) | `DrainGuestReadback` (espera/copia), alta de imagen (+`InitializeImage`), solapes/uniones (`ResolveOverlap`: `CopyImage`, `ExpandImage`, `ResolveBlockTexelOverlap`, `ResolveDepthOverlap`, `ReplaceBlockClassOverlap`, `CopyImageMip`), liberaciones (`FreeImage`, `tex-dedup-cow`, `FreeGuestAliases`), `ReclaimImageMemory` | `PgFindImage` antes de drenar: lectura pendiente → Flush; imagen nula por crear, sin acierto directo `SameBacking`, formato/recursos distintos, `MemAliasBad`, compartida que se separa, alias de invitado → Subida (conservador). Acierto directo limpio o atajo MT válido → no avisa. `{}` |
| `GetNullImage` | alta + inicialización | guardia antes de `InsertImage` (Subida, `{}`); además cubierta por `PgFindImage` |
| `FindTexture` | relleno de huecos dispersos (`SparseRellenar` + subida), limpieza DCC (`PrepareDccClear`), subida (`RefreshImage`, `RefreshTextureLevels`, `SubidaRepartida`), limpieza HTile (`ApplyHtileSampleClear`) | `PgTexturaLocked` antes de `TouchImage`: huecos (conservador) → Subida, DCC pendiente en sus capas → Limpieza, sucia (CPU, «quizá», búfer, stencil) → Subida, HTile pendiente → Limpieza. `vk::ImageView{}` |
| `FindRenderTarget` | limpieza DCC, subida | `PgDccLimpiaLocked` / `PgSucia` antes de `TouchImage` (Limpieza/Subida, `{}`) |
| `FindDepthTarget` | subida (`RefreshDepthLayers` / `RefreshImage`) | `PgSucia` antes de `TouchImage` (Subida, `{}`); metadatos HTile solo cambian estado si no avisa |
| `UpdateImage` | subida | `PgSucia` antes de `TouchImage` (Subida) |
| `ApplyPendingDccClear` | limpieza DCC | `PgDccLimpiaLocked` (Limpieza, `false`) |
| `PrepareDccClear` | `ClearImage` por capas | `PgDccLimpiaLocked` = sus mismas condiciones, antes de tocar metadata/registro (Limpieza) |
| `ApplyHtileSampleClear` | `ClearImage` de profundidad | guardia tras localizar el registro (Limpieza) |
| `RefreshImage` (y `RefreshCopySource`) | subida del stencil, hash «quizá», `InitializeImage` | `PgSucia` antes de `TrackImage` (Subida) |
| `RefreshTextureLevels`, `SubidaRepartida`, `RefreshDepthLayers` | subidas parciales | solo con la imagen sucia: los llamantes ya avisaron por `PgSucia`; hojas de subida con guardia propia |
| `InitializeImage` (sitios 3953 `Flush`, 3978/4025 `EndRendering`+`Transit`+`clearColorImage`+`Transit`, `RefillUpload`, todas las subidas, `NativeGuardDirty`/`NativeApplyPending`, `RestoreOffloaded`) | todo lo anterior | `PgInicializa` antes de `NativeGuardDirty`: offload solapado o restaurando → Flush; sucia → Subida; trozos del anillo nativo pendientes en su rango → Subida |
| `NatLimpiezaTransitar` (785/786) | `EndRendering` + `Transit` (+ subida) | guardia en la imagen elegida, antes de `TrackImage` (Barrera o Subida, `false`) |
| `NatTexturaTransitar` (970/971) | `EndRendering` + `Transit` (+ subida) | guardia antes de `TrackImage` (Barrera o Subida, `false`) |
| `ClearImage` (6734/6745/6765/6773/6776) | `EndRendering`, `Transit`, `clearColor/DepthStencilImage` (+ subida parcial) | guardia tras las comprobaciones (`EXIT_IF`), antes de `TrackImage` (Limpieza o Subida) |
| `ClearImageFromBuffer` | `ClearImage` | guardia antes de `ClearImage` (Limpieza, `false`) |
| `ReclaimImageMemory` (1631) | `Wait` del planificador, descargas | guardia a la entrada (Flush, `0`) |
| `CopiaHostPedir` (7035/7045/7046) | `EndRendering`, copia, barrera | guardia a la entrada (Copia, `false`) |
| `TryDownloadImage` (7122/7123/7143) | `EndRendering`, barrera, `DeferPriorityOperation` | guardia a la entrada (Copia, `false`) |
| `StageOffloadDownloads` (7181/7185/7186) | `Fill`, descarga, `CopyFrom` | solo desde `OffloadScan`/`RestoreOffloaded` (con guardia) |
| `OffloadScan` (7298/8001), `RestoreOffloaded` (8140/8207/8229 y el `SendCommandSync` de 573), `RestoreBeforeUpload` (8120) | `Flush`, `Wait`, descargas, `Defer*` | guardia a la entrada (Copia; `RestoreBeforeUpload`: Flush solo si solapa o restaura) |
| `NativeUploadHostLocked` (8728/8731; `NativeUploadHost`, `NativeApplyPending`) | subida desde el anillo, `Flush` del anillo | guardia a la entrada (Subida, `false`) |
| `DirectUploadRange` | subida parcial | guardia antes del cerrojo (Subida, `kUploadFailed` = «sigue sucio») |
| `RamSpillPass` (8972/8982), `NativeRestoreBeforeDelete` (9062/9063), `RntVerify` (10278) | `EndRendering`, barreras, descargas | guardia a la entrada (Copia) |
| `CopyImage`, `DownloadImageData`, `UploadImage`, `UploadStencil`, `UploadDepthPartial`, `UploadImageSubresources`, `UploadImageChunked`, `UploadImagePartial` | copias, descargas, subidas (`Image::Upload`, detile) | guardia a la entrada (Copia/Subida) |
| Recolector y descargas (`RunGarbageCollector`, `ProcessDownloadImages`, `DeleteImage`, `UnmapMemory`, `HoldLayers`, `NativeRingCollect`, `NativeDownloadWritten`, `GestorPass`, `RetireStaleImages`...) | solo a través de las hojas de arriba | cubiertos por las guardias de las hojas (0 comandos); no se llaman durante la materialización de una draw |
| `MarkGpuWritten`, `CommitGpuWrite`, `TrackImageDownload`, `FinishRefresh`, `TouchImage`, `InvalidateMemory`, metadatos | no graban | sin guardia (estado solo) |

Límites conocidos:
- Conservador: `IsMaybeCpuDirty` avisa aunque el hash diría «limpia»; huecos dispersos con `TexHuecos::On()` avisan
  siempre; cualquier `FindImage` que no sea acierto directo avisa (vista de formato incluida). En la simulación ~6 % de
  las llamadas avisan sin que la serie grabase.
- Los contadores de estadística (`LiveCounters`, `ShadowPoolTrace`, `SlowLog`, `TejLinea`) no cuentan como estado.
- Las guardias de hojas en los caminos del recolector garantizan 0 comandos, no el estado: esos caminos no deben correr
  dentro de un `Ambito` (no lo hacen: no se llaman desde MaterializaDraw).
- `TakeImageCpuWrites` no se mira: `PageManager::TakeCpuWrites` ya no hace nada (ver `FindImageMt`).

Pruebas:
- `tests/ProhibidoGrabarTexCheck.py <raíz> --original HEAD~:src/graphics/host_gpu/renderer/cache/textureCache.cpp`:
  quitando las líneas `// [PG]`, `textureCache.cpp` y `.h` son byte a byte los de antes (**KYTY_MT=0: nada cambia**; con
  el modo apagado `Necesita` solo lee un `thread_local` y devuelve false, y las consultas solo corren con `Activo()`).
  Cobertura transitiva: 29 funciones que graban, 34 guardias, 0 sin cubrir. Controles: `--inyecta <función>` (un
  `EndRendering` sin comprobación en `MarkGpuWritten`, `InvalidateMemory`, `TouchSpeculated`, `FindImageFromRange`,
  `ClearMeta`): detectados; `--control N` (quitar la guardia N): detectado donde ninguna otra guardia la domina
  (Nat*Transitar, ReclaimImageMemory, CopyImage, UploadImageChunked, FindImageImpl, FindTexture, ClearImage,
  CopiaHostPedir, TryDownloadImage, OffloadScan, RestoreOffloaded, NativeUploadHostLocked, RamSpillPass,
  NativeRestoreBeforeDelete, RntVerify); las demás son de estado y las detecta la simulación.
- `tests/ProhibidoGrabarTexSim.cpp` (doble de caché y de Vulkan con la API real; mismas consultas y colocación):
  3 semillas × 3 M llamadas en secuencias aleatorias (+ 20 × 500 000): con el modo activo 0 comandos y 0 cambios de
  estado (instantánea completa) en toda llamada que avisa; sin aviso, igual que la serie; modo apagado idéntico a la
  serie sin guardias. 6 controles detectados (sin guardia en FindTexture, consulta DCC que no ve la limpieza,
  Nat*Transitar sin guardia, sin la lectura pendiente, `PgSucia` sin «quizá», guardia de RefreshImage tras `TrackImage`).
  `g++ -std=c++20 -O2 -I src tests/ProhibidoGrabarTexSim.cpp -o /tmp/pgsim && /tmp/pgsim 3000000 3 [control]`
- Sintaxis (clang, mismas -I): `textureCache.cpp` 0 errores antes y después; los 8 TU que incluyen `textureCache.h` y
  renderDraw/descriptors/renderCompute/grabacionKyty: mismos errores de entorno, mismo texto.
