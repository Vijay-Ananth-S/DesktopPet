@echo off
rem Start the freshly built pet for manual testing:
rem   * characters rotate every 10 seconds instead of 5 minutes
rem   * uses a separate data folder, so your real notes are never touched
setlocal
cd /d "%~dp0.."
call scripts\env.bat || exit /b 1
set "PATH=%QT_DIR%\bin;%PATH%"
start "" build\windows-release\desktoppet.exe --rotation-seconds 10 --data-dir "%TEMP%\DesktopPetDev"
