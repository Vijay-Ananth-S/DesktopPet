@echo off
rem ===========================================================================
rem  build_code.bat  -  one click: build Desktop Pet and make a fresh .whl
rem
rem  Usage (from this folder, or double-click it in Explorer):
rem     build_code.bat                 check tools, build, test, make the wheel
rem     build_code.bat --skip-tests    same, without running the unit tests
rem     build_code.bat --install       also pip-install the new wheel at the end
rem     build_code.bat --no-pause      never wait for a key (VS Code uses this)
rem
rem  Result:  output\desktoppet-<version>-py3-none-win_amd64.whl
rem
rem  It only builds files inside this folder. It never changes Windows settings
rem  and never restarts or shuts down the PC.
rem ===========================================================================
setlocal EnableExtensions
cd /d "%~dp0"

set "RUN_TESTS=1"
set "DO_INSTALL=0"
set "NO_PAUSE=0"
set "OUT_DIR=%~dp0output"

:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="--skip-tests" (set "RUN_TESTS=0" & shift & goto :parse_args)
if /i "%~1"=="--install"    (set "DO_INSTALL=1" & shift & goto :parse_args)
if /i "%~1"=="--no-pause"   (set "NO_PAUSE=1" & shift & goto :parse_args)
if /i "%~1"=="--help"       goto :usage
if /i "%~1"=="-h"           goto :usage
if /i "%~1"=="/?"           goto :usage
echo [ERROR] Unknown option: %~1
goto :usage

:args_done
for /f "usebackq tokens=*" %%v in (`powershell -NoProfile -Command "(Select-String -Path CMakeLists.txt -Pattern 'project\(DesktopPet VERSION ([0-9.]+)').Matches[0].Groups[1].Value"`) do set "VERSION=%%v"
echo.
echo ==========================================================
echo   Desktop Pet %VERSION%  -  build_code.bat
echo   Folder: %CD%
echo ==========================================================

rem ---------------------------------------------------------------------------
echo.
echo [1/5] Checking the tools you need...
rem ---------------------------------------------------------------------------
rem Qt + the Visual Studio C++ compiler (scripts\env.bat explains what is wrong)
call scripts\env.bat
if errorlevel 1 (
    set "FAILMSG=Qt or the Visual Studio C++ compiler is missing - see the message above."
    goto :fail
)
echo       OK  Qt          %QT_DIR%
echo       OK  C++ compiler (Visual Studio MSVC)

set "MISSING=0"
where cmake >nul 2>nul
if errorlevel 1 (
    echo       MISSING  CMake   -  install:  winget install Kitware.CMake
    set "MISSING=1"
) else (
    for /f "tokens=3" %%v in ('cmake --version ^| findstr /b "cmake"') do echo       OK  CMake       %%v
)
where ninja >nul 2>nul
if errorlevel 1 (
    echo       MISSING  Ninja   -  install:  winget install Ninja-build.Ninja
    set "MISSING=1"
) else (
    for /f "tokens=*" %%v in ('ninja --version') do echo       OK  Ninja       %%v
)

set "PY="
py -3 -c "import sys" >nul 2>nul && set "PY=py -3"
if not defined PY (
    python -c "import sys" >nul 2>nul && set "PY=python"
)
if not defined PY (
    echo       MISSING  Python 3.9+  -  install:  winget install Python.Python.3.12
    set "MISSING=1"
) else (
    %PY% -c "import sys; sys.exit(0 if sys.version_info >= (3, 9) else 1)"
    if errorlevel 1 (
        echo       MISSING  Python 3.9 or newer  -  install:  winget install Python.Python.3.12
        set "MISSING=1"
    ) else (
        for /f "tokens=2" %%v in ('%PY% --version') do echo       OK  Python      %%v
    )
)

if "%MISSING%"=="1" (
    set "FAILMSG=Install the MISSING tools above, close this window, open a new one and run build_code.bat again."
    goto :fail
)

rem ---------------------------------------------------------------------------
echo.
echo [2/5] Building the app  (CMake preset windows-release)...
rem ---------------------------------------------------------------------------
cmake --preset windows-release
if errorlevel 1 (
    set "FAILMSG=CMake configure failed - read the first error above."
    goto :fail
)
cmake --build --preset windows-release
if errorlevel 1 (
    set "FAILMSG=Compiling failed - scroll up to the first line that says error."
    goto :fail
)

rem ---------------------------------------------------------------------------
echo.
if "%RUN_TESTS%"=="0" (
    echo [3/5] Unit tests skipped  ^(--skip-tests^)
    goto :wheel
)
echo [3/5] Running the unit tests...
rem ---------------------------------------------------------------------------
ctest --preset windows-release
if errorlevel 1 (
    set "FAILMSG=Some unit tests failed - no wheel was made. Fix them or use --skip-tests."
    goto :fail
)

:wheel
rem ---------------------------------------------------------------------------
echo.
echo [4/5] Making the Python wheel  (this copies Qt into it, takes a minute)...
rem ---------------------------------------------------------------------------
%PY% -m pip install --quiet --disable-pip-version-check --upgrade build
if errorlevel 1 (
    set "FAILMSG=Could not install the Python 'build' package - check your internet connection."
    goto :fail
)
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
del /q "%OUT_DIR%\desktoppet-*.whl" >nul 2>nul
set "CMAKE_PREFIX_PATH=%QT_DIR%"
%PY% -m build --wheel --outdir "%OUT_DIR%" .
if errorlevel 1 (
    set "FAILMSG=Building the wheel failed - read the error above."
    goto :fail
)

rem ---------------------------------------------------------------------------
echo.
echo [5/5] Checking the result...
rem ---------------------------------------------------------------------------
set "WHEEL="
for %%f in ("%OUT_DIR%\desktoppet-*.whl") do set "WHEEL=%%~ff" & set "WHEEL_SIZE=%%~zf"
if not defined WHEEL (
    set "FAILMSG=The build finished but no .whl file was found in %OUT_DIR%."
    goto :fail
)
set /a WHEEL_MB=WHEEL_SIZE/1048576

echo.
echo ==========================================================
echo   SUCCESS  -  your new wheel is ready  (%WHEEL_MB% MB)
echo.
echo   %WHEEL%
echo.
echo   Install it (or update an older install) with:
echo     %PY% -m pip install --upgrade --force-reinstall "%WHEEL%"
echo.
echo   Then start the pet with:   desktoppet
echo ==========================================================

if "%DO_INSTALL%"=="1" (
    echo.
    echo Installing the wheel...
    %PY% -m pip install --upgrade --force-reinstall --disable-pip-version-check "%WHEEL%"
    if errorlevel 1 (
        set "FAILMSG=pip install failed - is Desktop Pet still running? Quit it with 3 taps and try again."
        goto :fail
    )
    echo Installed. Type  desktoppet  in a new terminal, or press Win+R and run desktoppet.
)
call :maybe_pause
endlocal & exit /b 0

rem ---------------------------------------------------------------------------
:fail
echo.
echo ==========================================================
echo   BUILD FAILED
echo   %FAILMSG%
echo ==========================================================
call :maybe_pause
endlocal & exit /b 1

:usage
echo.
echo Usage: build_code.bat [--skip-tests] [--install] [--no-pause]
echo   --skip-tests   do not run the unit tests
echo   --install      pip-install the new wheel after building it
echo   --no-pause     do not wait for a key at the end
echo The wheel is written to: %OUT_DIR%
endlocal & exit /b 2

rem Wait for a key only when the window would otherwise close by itself
rem (double-clicked in Explorer). Typed in a terminal or run by VS Code: no wait.
:maybe_pause
if "%NO_PAUSE%"=="1" goto :eof
set "CMDLINE=%cmdcmdline:"=%"
if /i "%CMDLINE:/c =%"=="%CMDLINE%" goto :eof
echo.
pause
goto :eof
