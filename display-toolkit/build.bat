@echo off
setlocal
cd /d "%~dp0"

if "%W64DEVKIT_HOME%"=="" set "W64DEVKIT_HOME=C:\w64devkit"
set "PATH=%W64DEVKIT_HOME%\bin;%PATH%"
mingw32-make
pause
