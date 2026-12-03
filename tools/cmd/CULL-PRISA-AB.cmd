@echo off
rem CULL-PRISA-AB (12 hilos, quieto 6 min en el sitio fijo): por que el juego espera ~2.6 ms por cull a los bits de la GPU
rem y si mandar el cull a la GPU nada mas traducirlo (sin aplazar el envio) acorta el hueco del render (1.3 ms por etiqueta).
rem  - A/B cada 10 s: KYTY_CULL_PRISA_AB=1 (B: el cull se envia al traducirlo) | base (A: como ahora).
rem  - Linea [prisa1]: etiqueta -> envio -> la GPU acaba el cull -> bits dentro, en A y en B; [convar-ab] RESUMEN da el veredicto
rem    (ms del render y p99: ninguna subida de picos).
rem  - Hilo de render, hilo de CPU del juego y memoria en la misma partida (KYTY_MEDIR_FASES, KYTY_PERFIL_JUEGO, KYTY_CADENA,
rem    KYTY_RAM_DIAG, KYTY_GPU_TIEMPO).
rem Al cerrar el juego deja extra vacio y 12 hilos.
setlocal
set "INI=I:\Demon's Souls PC\settings.ini"
set "EXE=I:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_GPU_TIEMPO=1;KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_PERFIL_JUEGO=1;KYTY_MEDIR_FASES=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=KYTY_CULL_PRISA_AB=1|base' -replace '^sim_cpu=.*','sim_cpu=12' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" /c:"sim_cpu=" "%INI%"
echo.
echo PRUEBA: cierra Chrome y lo que no uses. Entra al mundo, ve al sitio fijo y quedate QUIETO sin mover la camara 6 minutos.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' -replace '^sim_cpu=.*','sim_cpu=12' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" /c:"sim_cpu=" "%INI%"
pause
