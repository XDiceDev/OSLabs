@echo off
setlocal
cd /d "%~dp0"

git pull --ff-only
if errorlevel 1 goto end

subst L: "%~dp0."
if errorlevel 1 goto end

cd /d L:\
cmake -S . -B build -G "MinGW Makefiles" && cmake --build build

cd /d "%~dp0"
subst L: /d

:end
pause