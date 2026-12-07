@echo off
rem PRUEBA-PICOS: los vetos de no-vigilancia caducan cada 5 s (KYTY_VETO_CADUCA=1), para que al volver a una zona no se
rem acumulen paginas vigiladas para siempre (fps que caen y picos al volver a Boletaria).
rem Que mirar en el log: "[veto-caduca]", "[veto-preciso]" (VETADA/s), "[picos]".
setlocal
set "D=E:\Demon's Souls PC"
cd /d "%D%"
set KYTY_VETO_CADUCA=1
echo Puesto: KYTY_VETO_CADUCA=%KYTY_VETO_CADUCA%  (vetos caducan cada 5 s)
echo PRUEBA: Boletaria 1 minuto quieto, otra zona, y VUELVE a Boletaria otro minuto quieto. Mira sombras y graficos.
start "" /wait "%D%\Demon's Souls.exe"
echo Juego cerrado: el interruptor se quita solo al cerrar esta ventana.
pause
