@echo off
rem PRUEBA-PICOS: partida normal con el diagnostico [veto-origen] (encendido por defecto, solo lineas).
rem Dice que uso de la GPU veto cada pagina que luego escriben 0xab4939 y los demas ("VETADA antes").
rem Que mirar en el log: lineas "[veto-origen]" y "[picos]".
setlocal
set "D=E:\Demon's Souls PC"
cd /d "%D%"
set KYTY_VETO_ORIGEN=1
echo Puesto: KYTY_VETO_ORIGEN=%KYTY_VETO_ORIGEN%  (diagnostico de origen de los vetos)
echo PRUEBA: Boletaria, 1 minuto quieto; luego recorre zonas y vuelve.
start "" /wait "%D%\Demon's Souls.exe"
echo Juego cerrado: el interruptor se quita solo al cerrar esta ventana.
pause
