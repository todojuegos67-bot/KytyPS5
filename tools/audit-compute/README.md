# Solicitudes de cómputo en partida

KYTY_AUDIT_COMPUTE=1 registra el resultado de obtener programas de cómputo fuera de la reproducción de recetas. KYTY_CAJA_NEGRA=1 aporta el marcador de pase, que puede estar ausente o corresponder a trabajo encolado. La prueba no cambia el recorte, los descriptores ni el código de los shaders.

Ejecutar python comparar.py logs/precompilar.log wolverine.log con un registro de precarga desde caché vacía y el de partida. Se cruzan las fuentes rechazadas con los hashes pedidos en la sesión. Cada hilo registra una vez cada programa disponible y las potencias de dos de los demás resultados. No sumar estas muestras para deducir invocaciones. Un programa disponible no demuestra que su trabajo llegue a ejecutarse en la GPU. Un aplazamiento del SRT tampoco demuestra que se pierda el trabajo. Las exclusiones explícitas aparecen por separado.
