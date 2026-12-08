@echo off
rem ---------------------------------------------------------------------------
rem Build release packages into dist\:
rem   desktoppet-X.Y.Z-py3-none-win_amd64.whl     (pip install)
rem   DesktopPet-X.Y.Z-windows-portable.zip       (no Python needed)
rem ---------------------------------------------------------------------------
setlocal
cd /d "%~dp0.."
call scripts\test.bat release || (echo [ERROR] Tests failed - not packaging. & exit /b 1)
rem test.bat ran in its own scope, so load Qt + the compiler again for the wheel build.
call scripts\env.bat || exit /b 1

for /f "usebackq tokens=*" %%v in (`powershell -NoProfile -Command "(Select-String -Path CMakeLists.txt -Pattern 'project\(DesktopPet VERSION ([0-9.]+)').Matches[0].Groups[1].Value"`) do set "VERSION=%%v"
echo Packaging Desktop Pet %VERSION%

if exist dist rmdir /s /q dist
mkdir dist

rem --- 1. Wheel (scikit-build-core runs CMake + windeployqt for us) ---------
set "CMAKE_PREFIX_PATH=%QT_DIR%"
py -m pip install --quiet --upgrade build || exit /b 1
py -m build --wheel --outdir dist . || exit /b 1

rem --- 2. Portable zip ------------------------------------------------------
cmake --install build\windows-release --prefix dist\portable || exit /b 1
powershell -NoProfile -Command "Compress-Archive -Path 'dist\portable\bin\*' -DestinationPath 'dist\DesktopPet-%VERSION%-windows-portable.zip' -Force" || exit /b 1
rmdir /s /q dist\portable

echo.
echo Done:
dir /b dist
