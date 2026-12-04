@echo off
rem Build (if needed) and run all unit tests. Usage: scripts\test.bat [debug|release]
setlocal
cd /d "%~dp0.."
set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=release"
call scripts\build.bat %CONFIG% || exit /b 1
ctest --preset windows-%CONFIG% || exit /b 1
