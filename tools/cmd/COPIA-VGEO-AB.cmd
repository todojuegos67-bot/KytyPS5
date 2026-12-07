@echo off
rem COPIA-VGEO-AB (12 hilos, quieto 5 min en el sitio fijo): dos piezas del hilo de render, APAGADAS por defecto.
rem  - KYTY_COPIA_LIBERA (A/B cada 10 s con base): la copia lineal del juego (eboot+0x912e60) que el render hace en la
rem    CPU libera sus paginas para escritura al momento, sin falta en su memcpy. Linea "[copia-libera] AHORRO".
rem  - KYTY_NATIVO_VGEO=2: los dispatches de compute van primero por la tabla (sin el prologo del camino normal); 1 de
rem    cada 8 fotogramas por el camino normal para comparar. Linea "[nativo-vgeo] AHORRO ... ms/fot".
rem  - Render, CPU del juego y memoria en la misma partida (KYTY_MEDIR_FASES, KYTY_PERFIL_JUEGO, KYTY_RAM_DIAG).
rem Al cerrar el juego deja extra vacio.
setlocal
set "INI=E:\Demon's Souls PC\settings.ini"
set "EXE=E:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_NATIVO_VGEO=2;KYTY_RAM_DIAG=1;KYTY_PERFIL_JUEGO=1;KYTY_MEDIR_FASES=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=KYTY_COPIA_LIBERA_AB=1|base' -replace '^sim_cpu=.*','sim_cpu=12' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" /c:"sim_cpu=" "%INI%"
echo.
echo PRUEBA: entra al mundo, ve al sitio fijo y quedate QUIETO sin mover la camara 5 minutos. Mira si hay fallos graficos.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" "%INI%"
pause
