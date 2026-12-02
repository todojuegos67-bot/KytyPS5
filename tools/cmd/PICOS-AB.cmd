@echo off
rem PICOS-AB (12 hilos, quieto 6 min en el sitio fijo): de donde salen los picos de 34-39 ms del sitio fijo.
rem Log 20261202-214457-229: en las 3 ventanas con picos un hilo del juego espera 19-25 ms la lectura de vuelta de los
rem bits del culling ([parpadeo6] max; en las otras 180 ventanas nunca pasa de 9 ms), el render esta ocioso y flip->present
rem sube ~17 ms (un fotograma) durante 8-15 fotogramas: la GPU va un fotograma tarde. Esta partida lo decide:
rem  - KYTY_GPU_TIEMPO=1: GPU ocupada por fotograma (media/p95/max cada 5 s) y una linea [gpu-pico] por fotograma >= 20 ms.
rem  - KYTY_ESPERAS=25: en cada fotograma del juego de 25 ms o mas, en que espera su hilo de envio y desde donde.
rem  - A/B cada 10 s: nucleo del render solo para el (KYTY_NUCLEO_AB=1) | apagado (base): la otra causa posible (CPU).
rem  - Hilo de render, hilo de CPU del juego y memoria en la misma partida (KYTY_MEDIR_FASES, KYTY_PERFIL_JUEGO, KYTY_CADENA, KYTY_RAM_DIAG).
rem Al cerrar el juego deja extra vacio y 12 hilos.
setlocal
set "INI=I:\Demon's Souls PC\settings.ini"
set "EXE=I:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_GPU_TIEMPO=1;KYTY_ESPERAS=25;KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_PERFIL_JUEGO=1;KYTY_MEDIR_FASES=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=KYTY_NUCLEO_AB=1|base' -replace '^sim_cpu=.*','sim_cpu=12' | Set-Content -LiteralPath $p"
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
