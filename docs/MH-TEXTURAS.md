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

## Comprobado

- `clang++ -std=c++20 -fsyntax-only` de `textureCache.cpp` limpio; los otros TU que incluyen `textureCache.h` dan los
  mismos errores que la base (cabeceras generadas que faltan en Linux).
- Sin medir en partida: falta que el orquestador lo enganche.
