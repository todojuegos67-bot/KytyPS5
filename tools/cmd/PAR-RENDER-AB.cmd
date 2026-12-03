@echo off
rem PAR-RENDER-AB: render traducido en 3 hilos (una DCB por hilo, envio en orden) frente al render de siempre, en la
rem MISMA partida: ventanas de 10 s alternando  base | KYTY_PAR_RENDER_AB=1 (3 hilos) | base | KYTY_CULL_BITS_AB=1 | KYTY_UNIFICADA_ETIQ_AB=1.
rem KYTY_CULL_BITS_AB: la lectura de los bits del cull espera solo a la GPU que los escribio (linea [cull-bits]).
rem KYTY_UNIFICADA_ETIQ_AB (E1): etiquetas escritas cuando la GPU termina, como la PS5 (linea [unificada-etiq]);
rem   salvaguarda: una etiqueta pendiente mas de 50 ms se escribe como hoy y se cuenta.
rem 12 hilos simulados, RAM real, con diagnostico de RAM, cadena del fotograma y fases del render.
rem Etapa 2 (misma prueba, sin cambiar nada): la linea [par-prep] dice cuanto cuesta cada paso de la preparacion
rem que el hilo de render hace antes de enviar lo de los hilos (para decidir que se puede sacar de el).
rem Pone lo suyo en settings.ini, lo ensena, abre el juego y lo QUITA SOLO al cerrar juego y lanzador.
setlocal
set "A=I:\Demon's Souls PC"
set "INI=%A%\settings.ini"
set "EXE=%A%\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (echo Cierra el juego primero. & pause & exit /b 1)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_PAR_RENDER=3;KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_MEDIR_FASES=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=base|KYTY_PAR_RENDER_AB=1|base|KYTY_CULL_BITS_AB=1|KYTY_UNIFICADA_ETIQ_AB=1' -replace '^sim_cpu=.*','sim_cpu=12' -replace '^sim_ram=.*','sim_ram=real' | Set-Content -LiteralPath $p"
echo ===== PUESTO (debe salir KYTY_PAR_RENDER=3, KYTY_PAR_RENDER_AB=1, KYTY_CULL_BITS_AB=1 y KYTY_UNIFICADA_ETIQ_AB=1, sim_cpu=12, sim_ram=real) =====
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" "%INI%"
findstr /c:"KYTY_PAR_RENDER=3" "%INI%" >nul || (echo ERROR: no se pudo poner. & pause & exit /b 1)
findstr /c:"KYTY_CULL_BITS_AB=1" "%INI%" >nul || (echo ERROR: no se pudo poner KYTY_CULL_BITS_AB. & pause & exit /b 1)
findstr /c:"KYTY_UNIFICADA_ETIQ_AB=1" "%INI%" >nul || (echo ERROR: no se pudo poner KYTY_UNIFICADA_ETIQ_AB. & pause & exit /b 1)
echo OK: E1 etiquetas como la PS5 puesto en la 5a ventana ^(KYTY_UNIFICADA_ETIQ_AB=1^)
echo.
echo PRUEBA:
echo   1) Ve al sitio fijo y quedate QUIETO 6 MINUTOS sin mover la camara.
echo   2) Luego 3 MINUTOS andando por Boletaria.
echo   3) Cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:bucle
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto bucle)
timeout /t 3 /nobreak >nul
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && goto bucle
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' | Set-Content -LiteralPath $p"
echo ===== HECHO: quitado (extra vacio) =====
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" "%INI%"
pause
