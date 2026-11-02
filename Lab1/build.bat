@echo off
setlocal
cd /d "%~dp0"

subst L: "%~dp0."
if errorlevel 1 goto end

cd /d L:\ && cmake -S . -B build -G "MinGW Makefiles" && cmake --build build && ".\build\hello.exe"

cd /d "%~dp0"
subst L: /d

:end
pause