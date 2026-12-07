@echo off
rem TECHO-DISPATCH (12 hilos, quieto 1 min en el sitio fijo): solo MEDIDA (KYTY_TECHO=1, muestreo 1/8) del coste por
rem    dispatch de la tabla: [bloques-sub] (V# escritos: memo / trad1 / ObtainBuffer y por que), [render-desglose]
rem    (TableEvaluate, lecturas, y cuantas evaluaciones repiten contenido del fotograma anterior). No cambia nada del juego.
rem Al cerrar el juego deja extra vacio.
setlocal
set "INI=E:\Demon's Souls PC\settings.ini"
set "EXE=E:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_TECHO=1;KYTY_RAM_DIAG=1;KYTY_PERFIL_JUEGO=1;KYTY_MEDIR_FASES=1' -replace '^sim_cpu=.*','sim_cpu=12' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" /c:"sim_cpu=" "%INI%"
echo.
echo PRUEBA: entra al mundo, ve al sitio fijo y quedate QUIETO sin mover la camara 1 minuto. Mira si hay fallos graficos.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" "%INI%"
pause
