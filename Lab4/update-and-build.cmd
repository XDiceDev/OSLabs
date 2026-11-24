@echo off
setlocal
cd /d "%~dp0"

git pull --ff-only
if errorlevel 1 goto end

subst L: "%~dp0."
if errorlevel 1 goto end

cd /d L:\

cmake -S simulator -B simulator/build -G "MinGW Makefiles"
if errorlevel 1 goto cleanup

cmake --build simulator/build
if errorlevel 1 goto cleanup

cmake -S logger -B logger/build -G "MinGW Makefiles"
if errorlevel 1 goto cleanup

cmake --build logger/build
if errorlevel 1 goto cleanup

:cleanup
cd /d "%~dp0"
subst L: /d

:end
pause