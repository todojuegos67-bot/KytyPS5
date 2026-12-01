@echo off
rem Sin parametro: "Demon's Souls.exe" junto al script. Con parametro (el lanzador): ese exe.
if "%~1"=="" goto solo
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Anadir-a-Steam.ps1" -Exe "%~1"
goto fin
:solo
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Anadir-a-Steam.ps1"
:fin
pause
