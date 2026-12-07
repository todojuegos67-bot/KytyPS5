@echo off
rem PRUEBA-CBUF-GPU (1 minuto en Boletaria, quieto): los CBuffer que escribe la GPU (flag 4, sin datos) salen del cpuheap
rem a GPUMemory en paginas de 4 KiB propias, para que no compartan pagina con objetos de CPU.
rem Lineas a mirar en el log: "[cbuf-gpu]" (redirigidos, MB, protecciones/s de cpuheap: antes 12387).
setlocal
set "D=E:\Demon's Souls PC"
set KYTY_CBUF_GPU=1
echo Puesto: KYTY_CBUF_GPU=%KYTY_CBUF_GPU%
echo PRUEBA: entra a Boletaria, 1 minuto quieto. Mira si hay graficos rotos (particulas, pelo, geometria).
start "" /wait "%D%\Demon's Souls.exe"
echo Juego cerrado: KYTY_CBUF_GPU se quita solo al cerrar esta ventana.
pause
