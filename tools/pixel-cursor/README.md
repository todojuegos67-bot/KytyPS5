# Prueba de la precarga de variantes de píxel

Usar tres directorios independientes con la misma lista y sin _ShaderCache inicial. En cada uno ejecutar el port con --precompilar. El primero es la referencia anterior al cambio, el segundo tiene KYTY_PRESERVE_PIXEL_CURSOR=0 y el tercero KYTY_PRESERVE_PIXEL_CURSOR=1. Se puede desactivar KYTY_GPL_WARM y KYTY_PIPELINE_RECIPES en los tres para aislar la generación de módulos. Hace falta spirv-val en PATH.

Ejecutar python comparar.py referencia apagado encendido partida. El último directorio contiene la caché real de la escena del agua con las variantes creadas al jugar. Se comprueba cada clave y SHA-256 de los módulos del arranque. La lista local de diciembre da 1617, 1617 y 1620. Los tres nuevos se comparan byte a byte con la caché de partida. Los hashes concretos solo son expectativas del test para esta lista. La prueba introduce una diferencia en cada inventario en memoria y comprueba su detección.

No altera la ISA, el emisor ni los módulos cacheados. No cubre entradas históricas sin receta, no prueba la imagen y no mide tiempos de juego.
