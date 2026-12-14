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
  - Cada hilo usa una ranura de 64 posibles, fija para toda su vida.

## T: seguro desde hilos de traducción, sin cerrojos

| Función | Qué hace |
|---|---|
| `BcMh::ReadSection` (RAII, anidable) | Abrirla antes de la primera búsqueda de un trozo y cerrarla cuando se haya materializado ese trozo. Mientras está abierta, los `Buffer*` devueltos siguen siendo válidos. |
| `BufferCache::LookupBufferMh(vaddr, size, MhHit&)` | Devuelve true con `{id, buffer, offset, epoch}`, o false si es un miss. Solo lee: no crea, no registra, no drena, no toca la LRU ni hace `mprotect`. Con una lectura de vuelta pendiente sobre el rango devuelve miss. |
| `Buffer::Handle()`, `CpuAddress()`, `Size()`, `Offset()` del acierto | Son campos inmutables y se pueden leer dentro de la sección. |

No hay que leer desde T `is_deleted`, la LRU, `m_buffers`, `m_page_table` ni nada de `FindBuffer`, `ObtainBuffer` u otras funciones que puedan crear.

## M: diferido a la materialización serial (hilo de render, en orden del juego)

- **`BufferCache::MaterializeBufferMh(vaddr, size, const MhHit*)`**: devuelve exactamente lo que `FindBuffer(vaddr, size)` daría en ese punto.
  - Primero drena las lecturas de vuelta del rango.
  - Si no hubo cambios de registro sobre esos bytes desde `hit->epoch` (`RegisteredOverlapSince`), devuelve `hit->id`.
  - Si los hubo, o si fue un miss, llama a `FindBuffer`, que crea y registra.
- Quedan en M:
  - la creación y el registro o baja de búferes, junto con sus uniones y saltos;
  - `ObtainBuffer`, con sus subidas y protecciones;
  - `MarkGpuWritten`;
  - las lecturas de vuelta;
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
