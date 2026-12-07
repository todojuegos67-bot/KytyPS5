@echo off
rem PRUEBA-PICOS: todos los CBuffer que usa la GPU salen del cpuheap a paginas propias (KYTY_CBUF_GPU=2), para que las
rem paginas de los objetos de dibujo que el juego escribe cada fotograma (0xab4939 y vecinos) dejen de vigilarse.
rem Que mirar en el log: lineas "[picos]" (protecciones/s, re-proteccion tras subir, fotogramas de mas de 25 ms, peor) y "[cbuf-gpu]".
setlocal
set "D=E:\Demon's Souls PC"
cd /d "%D%"
set KYTY_CBUF_GPU=2
echo Puesto: KYTY_CBUF_GPU=%KYTY_CBUF_GPU%  (2 = todos los CBuffer de la GPU en paginas propias)
echo PRUEBA: Boletaria, 1 minuto quieto; luego recorre zonas y vuelve. Mira si hay graficos rotos.
start "" /wait "%D%\Demon's Souls.exe"
echo Juego cerrado: el interruptor se quita solo al cerrar esta ventana.
pause
