@echo off
rem MODESTO-AB: PC modesto simulado (8 hilos, 16 GB de RAM, grafica de 8 GB) + A/B cada 10 s de lo que quita CPU a los hilos
rem del juego y del render: base | OCIO (job workers ociosos duermen 300 us) | base | NUCLEO (nucleo del render solo para el,
rem tambien con 8 hilos) | base | ESPERA_LOTE + RESERVA_BARATA | base | todo junto. Hilo de render + hilo de CPU del juego +
rem memoria en la misma partida ([convar-ab] da fotograma medio/p99 y CPU del render por ventana; [perfil-juego], [cadena],
rem [cpu-hilos], [ram], [vram-drv]). Al cerrar el juego lo deja todo como estaba (extra vacio, 12 hilos, RAM real, 8 GB off).
setlocal
set "INI=I:\Demon's Souls PC\settings.ini"
set "EXE=I:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_RAM_DIAG=1;KYTY_CADENA=1;KYTY_PERFIL_JUEGO=1;KYTY_MEDIR_FASES=1;KYTY_CONVAR_AB_SEG=10;KYTY_CONVAR_AB=base|KYTY_OCIO_AB=1|base|KYTY_NUCLEO_AB=1|base|KYTY_ESPERA_LOTE_AB=1,KYTY_RESERVA_BARATA_AB=1|base|KYTY_OCIO_AB=1,KYTY_NUCLEO_AB=1,KYTY_ESPERA_LOTE_AB=1,KYTY_RESERVA_BARATA_AB=1' -replace '^sim_cpu=.*','sim_cpu=8' -replace '^sim_ram=.*','sim_ram=16' -replace '^simular_vram_8gb=.*','simular_vram_8gb=1' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" /c:"simular_vram_8gb=" "%INI%"
echo.
echo PRUEBA: cierra Chrome y lo que no uses. Entra al mundo, ve al sitio fijo y quedate QUIETO sin mover la camara 6 minutos.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' -replace '^sim_cpu=.*','sim_cpu=12' -replace '^sim_ram=.*','sim_ram=real' -replace '^simular_vram_8gb=.*','simular_vram_8gb=0' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" /c:"sim_cpu=" /c:"sim_ram=" /c:"simular_vram_8gb=" "%INI%"
pause
