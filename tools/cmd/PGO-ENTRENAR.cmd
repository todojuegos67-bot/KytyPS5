@echo off
rem PGO-ENTRENAR: rehace el perfil PGO (el de tools\pgo es del 13/11; cada reentreno dio -2.6 a -5.3 % de render, PGO.md).
rem 1) compila un exe instrumentado (_Build\windows-pgogen), 2) lo pone en la carpeta del juego guardando el bueno,
rem 3) juegas tu (los contadores se escriben cada 20 s), 4) al cerrar vuelve el exe bueno, se junta el perfil en
rem _Build\pgo\windows\kyty.profdata (el anterior queda como kyty-antes.profdata) y se borran los objetos del exe para que
rem la siguiente compilacion normal lo use entero. Los fps del exe instrumentado NO valen (va mas lento): solo entrena.
setlocal
rem REPO: la carpeta del codigo (donde esta build-windows.cmd).
set "REPO=%~dp0..\.."
set "GAME=I:\Demon's Souls PC"
set "EXE=%GAME%\Demon's Souls.exe"
if not exist "%REPO%\build-windows.cmd" (echo No encuentro build-windows.cmd en "%REPO%": pon REPO arriba. & pause & exit /b 1)
set "KYTY_BUILD_DIR=%REPO%\_Build\windows-pgogen"
set "KYTY_CMAKE_ARGS=-DKYTY_DS_PORT=ON -DKYTY_PGO_GENERATE=ON -DKYTY_MARCH=x86-64-v3"
call "%REPO%\build-windows.cmd" || (echo FALLO al compilar el exe instrumentado. & pause & exit /b 1)
set "KYTY_BUILD_DIR="
set "KYTY_CMAKE_ARGS="
set "RAW=%REPO%\_Build\pgo\windows\raw-%RANDOM%%RANDOM%"
mkdir "%RAW%" 2>nul
copy /y "%EXE%" "%GAME%\Demon's Souls-antes-pgo.exe" >nul || (echo No pude guardar el exe bueno. & pause & exit /b 1)
copy /y "%REPO%\_Build\windows-pgogen\kyty_emulator.exe" "%EXE%" >nul || (echo No pude poner el exe instrumentado. & pause & exit /b 1)
echo Puesto: exe instrumentado en "%EXE%" (el bueno guardado como Demon's Souls-antes-pgo.exe); perfil en "%RAW%"
echo.
echo PRUEBA: entra al mundo; 2 minutos QUIETO en el sitio fijo, luego 3 minutos andando y girando la camara por Boletaria
echo (si puedes, viaja a otro mundo 1 minuto). Luego cierra el juego Y el lanzador. No midas nada con este exe.
set "LLVM_PROFILE_FILE=%RAW%\kyty-%%p.profraw"
start "" "%EXE%"
set "LLVM_PROFILE_FILE="
timeout /t 20 /nobreak >nul
:espera
tasklist /fo csv /nh | findstr /i /c:"\"Demon's Souls.exe\"" >nul && (timeout /t 5 /nobreak >nul & goto espera)
copy /y "%GAME%\Demon's Souls-antes-pgo.exe" "%EXE%" >nul && del "%GAME%\Demon's Souls-antes-pgo.exe"
echo Quitado: vuelve el exe bueno.
set "PROFDATA=%ProgramFiles%\LLVM\bin\llvm-profdata.exe"
if not exist "%PROFDATA%" for /f "delims=" %%f in ('dir /b /s "%ProgramFiles%\Microsoft Visual Studio\2022\*llvm-profdata.exe" 2^>nul') do set "PROFDATA=%%f"
if exist "%REPO%\_Build\pgo\windows\kyty.profdata" copy /y "%REPO%\_Build\pgo\windows\kyty.profdata" "%REPO%\_Build\pgo\windows\kyty-antes.profdata" >nul
"%PROFDATA%" merge -o "%REPO%\_Build\pgo\windows\kyty.profdata" "%RAW%\*.profraw" || (echo FALLO al juntar el perfil. & pause & exit /b 1)
for /d %%b in ("%REPO%\_Build\*") do if exist "%%b\build.ninja" if /i not "%%~nxb"=="windows-pgogen" if exist "%%b\CMakeFiles\kyty_emulator.dir" rd /s /q "%%b\CMakeFiles\kyty_emulator.dir"
echo.
echo LISTO: perfil nuevo en _Build\pgo\windows\kyty.profdata. Ahora COMPILA normal (tarda mas: lo recompila todo con el perfil).
pause
