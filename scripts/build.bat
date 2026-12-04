@echo off
rem Configure and build. Usage: scripts\build.bat [debug|release]   (default: release)
setlocal
cd /d "%~dp0.."
call scripts\env.bat || exit /b 1
set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=release"
cmake --preset windows-%CONFIG% || exit /b 1
cmake --build --preset windows-%CONFIG% || exit /b 1
echo.
echo Built: build\windows-%CONFIG%\desktoppet.exe
