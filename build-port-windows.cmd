@echo off
rem Traido de todojuegos67-bot/kytyps5 (GPL-2): compila el port "Demon's Souls.exe" (-DKYTY_DS_PORT=ON) sobre este fork
rem y lo deja listo para jugar en una carpeta.
rem   build-port-windows.cmd "<carpeta destino>"
rem Usa build-windows.cmd (clang-cl + Ninja, Visual Studio 2022, LLVM, Vulkan SDK, Python 3) en _Build\port.
rem Antes de compilar baja (una vez) las cabeceras de Streamline 2.14.1 (DLSS y su frame generation) y del SDK de
rem FSR 2.4 (FSR del fork), como hace la compilacion de GitHub del fork: sin ellas el exe no tiene esos caminos.
rem En el destino: "Demon's Souls.exe" (el anterior se guarda como "Demon's Souls-<commit>.exe"), libwinpthread-1.dll,
rem el runtime de VC++, settings.ini por defecto (solo si no hay uno), fondos, imagenes de mando y licencias.
setlocal EnableExtensions
set "ROOT=%~dp0"
set "DEST=%~1"
if "%DEST%"=="" (
	echo Uso: build-port-windows.cmd "carpeta destino"
	exit /b 1
)
set "KYTY_BUILD_DIR=%ROOT%_Build\port"
set "KYTY_CMAKE_ARGS=-DKYTY_DS_PORT=ON -DKYTY_MARCH=x86-64-v3 %KYTY_CMAKE_ARGS%"

if not exist "%ROOT%_Build\deps\streamline\sdk\include" (
	echo Bajando las cabeceras de Streamline 2.14.1...
	git clone --quiet --depth 1 --branch v2.14.1 --filter=blob:none --sparse https://github.com/NVIDIA-RTX/Streamline.git "%ROOT%_Build\streamline-src" && ^
	git -C "%ROOT%_Build\streamline-src" sparse-checkout set include && ^
	xcopy /e /i /q /y "%ROOT%_Build\streamline-src\include" "%ROOT%_Build\deps\streamline\sdk\include" >nul || echo AVISO: sin cabeceras de Streamline: el exe no tendra DLSS.
)
if not exist "%ROOT%_Build\deps\fsr-sdk\Kits\FidelityFX\api\include" (
	echo Bajando las cabeceras del SDK de FSR 2.4...
	git clone --quiet --depth 1 --branch v2.4.0 --filter=blob:none --sparse https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK.git "%ROOT%_Build\fsr-sdk-src" && ^
	git -C "%ROOT%_Build\fsr-sdk-src" sparse-checkout set Kits/FidelityFX/api/include Kits/FidelityFX/framegeneration/include Kits/FidelityFX/upscalers/include || echo AVISO: sin cabeceras de FSR.
	for %%f in (api framegeneration upscalers) do if exist "%ROOT%_Build\fsr-sdk-src\Kits\FidelityFX\%%f\include" xcopy /e /i /q /y "%ROOT%_Build\fsr-sdk-src\Kits\FidelityFX\%%f\include" "%ROOT%_Build\deps\fsr-sdk\Kits\FidelityFX\%%f\include" >nul
)

call "%ROOT%build-windows.cmd" kyty_emulator || exit /b 1

if not exist "%DEST%" mkdir "%DEST%" || exit /b 1
for /f %%h in ('git -C "%ROOT%." rev-parse --short HEAD') do set "HASH=%%h"
if exist "%DEST%\Demon's Souls.exe" (
	for /f %%o in ('type "%DEST%\version-commit.txt" 2^>nul') do set "OLD=%%o"
	if not defined OLD set "OLD=anterior"
	call copy /y "%DEST%\Demon's Souls.exe" "%DEST%\Demon's Souls-%%OLD%%.exe" >nul
)
copy /y "%KYTY_BUILD_DIR%\kyty_emulator.exe" "%DEST%\Demon's Souls.exe" >nul || exit /b 1
> "%DEST%\version-commit.txt" echo %HASH%
if exist "%KYTY_BUILD_DIR%\libwinpthread-1.dll" copy /y "%KYTY_BUILD_DIR%\libwinpthread-1.dll" "%DEST%\" >nul
for %%f in (fondo-souls.jpg fondo-launcher.jpg mando-ps5.png mando-ps5-foto.png mando-8bitdo.png mando-8bitdo-foto.png caballero.png caballero-espada.png raton.png LEEME-souls.txt LICENSE) do copy /y "%ROOT%%%f" "%DEST%\" >nul
if not exist "%DEST%\settings.ini" copy /y "%ROOT%resources\settings.ini" "%DEST%\settings.ini" >nul
xcopy /e /i /q /y "%ROOT%LICENSES" "%DEST%\LICENSES" >nul
rem El runtime de VC++ junto al exe (nada que instalar).
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
for /d %%d in ("%VSDIR%\VC\Redist\MSVC\*") do if exist "%%d\x64\Microsoft.VC143.CRT\msvcp140.dll" set "CRT=%%d\x64\Microsoft.VC143.CRT"
if defined CRT copy /y "%CRT%\*.dll" "%DEST%\" >nul
echo Listo: "%DEST%\Demon's Souls.exe" (commit %HASH%)
exit /b 0
