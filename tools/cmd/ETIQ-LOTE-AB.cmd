@echo off
rem ETIQ-LOTE-AB v2 (12 hilos, RAM real, 6 min QUIETO en el sitio fijo): el hilo de render deja de esperar al hilo de
rem protecciones en cada etiqueta WRITE_DATA (~1000 esperas/s, ~23 ms/s = ~0,39 ms/fot en el log 023426). La v1 no hacia
rem nada: la memoria nativa (siempre puesta) la rechazaba; ahora se aplaza tambien con memoria nativa en modo protect.
rem Base sin diagnosticos que inflan + RAM (KYTY_RAM_DIAG, KYTY_CADENA). Pone sim_ram=real y sim_cpu=12 explicitamente.
rem  - A/B cada 10 s en la misma partida: KYTY_ETIQ_LOTE_AB=1 (B: la etiqueta la escribe el hilo de protecciones) | base (A: como ahora).
rem  - Resultado en el log: [convar-ab] RESUMEN (ms del render, p99, max: ningun tiron nuevo) y [etiq-lote] (esperas por lado).
rem  - Sin [bloques-sub]: necesita KYTY_TECHO=1, que enciende relojes por paquete y censos y infla la medida.
rem Al cerrar el juego lo quita solo (extra vacio, 12 hilos).
setlocal
set "A=I:\Demon's Souls PC"
set "INI=%A%\settings.ini"
set "EXE=%A%\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
findstr /b /c:"sim_cpu=" "%INI%" >nul || echo sim_cpu=12>>"%INI%"
findstr /b /c:"sim_ram=" "%INI%" >nul || echo sim_ram=real>>"%INI%"
call :limpio
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=KYTY_ETIQ_LOTE_AB=1|base' -replace '^sim_cpu=.*','sim_cpu=12' -replace '^sim_ram=.*','sim_ram=real' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" "%INI%"
findstr /b /l /c:"sim_cpu=12" "%INI%" >nul || (echo NO SE PUDO PONER sim_cpu=12 & pause & exit /b 1)
findstr /b /l /c:"sim_ram=real" "%INI%" >nul || (echo NO SE PUDO PONER sim_ram=real & pause & exit /b 1)
findstr /b /l /c:"extra=KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=KYTY_ETIQ_LOTE_AB=1|base" "%INI%" >nul && (echo ACTIVO: prueba ETIQ-LOTE A/B v2 (12 hilos, RAM real)) || (echo NO SE PUDO PONER & pause & exit /b 1)
echo.
echo PRUEBA: cierra Chrome y lo que no uses. Entra al mundo, ve al sitio fijo y quedate QUIETO sin mover la camara 6 minutos.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
call :espera
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' -replace '^sim_cpu=.*','sim_cpu=12' -replace '^sim_ram=.*','sim_ram=real' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" "%INI%"
pause
exit /b 0

:abierto
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul
exit /b %errorlevel%

:limpio
call :abierto || exit /b 0
echo El juego sigue abierto en segundo plano. Pulsa una tecla para cerrarlo y seguir.
pause
taskkill /f /im "Demon's Souls.exe" >nul 2>&1
timeout /t 3 /nobreak >nul
exit /b 0

:espera
timeout /t 20 /nobreak >nul
:bucle
call :abierto && (timeout /t 5 /nobreak >nul & goto bucle)
timeout /t 3 /nobreak >nul
call :abierto && goto bucle
exit /b 0
