@echo off
rem PRUEBA-TEX-BUF-NATIVO (1 minuto en Boletaria, quieto): quitar la COPIA DOBLE de texturas y buferes de malla.
rem  - KYTY_TEX_NATIVA=1 (ya ON por defecto) + KYTY_TEX_NATIVA_LIBERAR=1: trozos de textura (memcpy 0x901459) directos a la
rem    VRAM y la RAM real de esas paginas devuelta a Windows.
rem  - KYTY_MALLA_NATIVA_RAM=1: mallas ya en VkBuffer propio (0xaa06a0) sueltan su copia en la RAM emulada.
rem  - NO se pone KYTY_BUF_NATIVO (camino viejo por almacen RAM18: colgaba el 11-24).
rem Lineas a mirar en el log: "[doble-copia]", "[tex-nativa] RAM real soltada", "[malla-nativa] RAM fase 2b" (reescritos debe ser 0).
rem Al cerrar el juego deja extra vacio.
setlocal
set "INI=E:\Demon's Souls PC\settings.ini"
set "EXE=E:\Demon's Souls PC\Demon's Souls.exe"
findstr /b /c:"extra=" "%INI%" >nul || echo extra=>>"%INI%"
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=KYTY_TEX_NATIVA=1;KYTY_TEX_NATIVA_LIBERAR=1;KYTY_MALLA_NATIVA_RAM=1;KYTY_RAM_DIAG=1' | Set-Content -LiteralPath $p"
echo Puesto:
findstr /b /c:"extra=" "%INI%"
echo.
echo PRUEBA: entra a Boletaria, 1 minuto quieto y luego anda un poco. Mira si hay texturas o mallas rotas.
echo Luego cierra el juego Y el lanzador.
start "" explorer "%EXE%"
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
powershell -NoProfile -Command "$p=$env:INI; (Get-Content -LiteralPath $p) -replace '^extra=.*','extra=' | Set-Content -LiteralPath $p"
echo Quitado:
findstr /b /c:"extra=" "%INI%"
pause
