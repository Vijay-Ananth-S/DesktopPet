@echo off
rem ===========================================================================
rem  build_code.bat  -  one click: build Desktop Pet and make a fresh .whl
rem
rem  Usage (from this folder, or double-click it in Explorer):
rem     build_code.bat                 check tools, build, test, make the wheel
rem     build_code.bat --setup         first download the free MinGW compiler and
rem                                    Qt 6.8.3 for MinGW into C:\Qt (once, ~1.5 GB)
rem     build_code.bat --skip-tests    same, without running the unit tests
rem     build_code.bat --install       also pip-install the new wheel at the end
rem     build_code.bat --mingw         force the MinGW (GCC) compiler
rem     build_code.bat --msvc          force the Visual Studio (MSVC) compiler
rem     build_code.bat --no-pause      never wait for a key (VS Code uses this)
rem
rem  Compiler: it uses Visual Studio's MSVC when Qt for MSVC and Visual Studio
rem  are installed, otherwise MinGW with Qt for MinGW. QT_DIR picks a Qt kit.
rem
rem  Result:  output\desktoppet-<version>-py3-none-win_amd64.whl
rem
rem  It only builds files inside this folder (and --setup writes to C:\Qt).
rem  It never changes Windows settings and never restarts or shuts down the PC.
rem ===========================================================================
setlocal EnableExtensions
cd /d "%~dp0"

set "QT_VERSION_WANTED=6.8.3"
if not defined QT_INSTALL_ROOT set "QT_INSTALL_ROOT=C:\Qt"
set "RUN_TESTS=1"
set "DO_INSTALL=0"
set "DO_SETUP=0"
set "NO_PAUSE=0"
set "TOOLCHAIN="
set "OUT_DIR=%~dp0output"

:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="--skip-tests" (set "RUN_TESTS=0" & shift & goto :parse_args)
if /i "%~1"=="--install"    (set "DO_INSTALL=1" & shift & goto :parse_args)
if /i "%~1"=="--setup"      (set "DO_SETUP=1" & shift & goto :parse_args)
if /i "%~1"=="--mingw"      (set "TOOLCHAIN=mingw" & shift & goto :parse_args)
if /i "%~1"=="--msvc"       (set "TOOLCHAIN=msvc" & shift & goto :parse_args)
if /i "%~1"=="--no-pause"   (set "NO_PAUSE=1" & shift & goto :parse_args)
if /i "%~1"=="--help"       goto :usage
if /i "%~1"=="-h"           goto :usage
if /i "%~1"=="/?"           goto :usage
echo [ERROR] Unknown option: %~1
goto :usage

:args_done
if "%DO_SETUP%"=="1" if not defined TOOLCHAIN set "TOOLCHAIN=mingw"
for /f "usebackq tokens=*" %%v in (`powershell -NoProfile -Command "(Select-String -Path CMakeLists.txt -Pattern 'project\(DesktopPet VERSION ([0-9.]+)').Matches[0].Groups[1].Value"`) do set "VERSION=%%v"
echo.
echo ==========================================================
echo   Desktop Pet %VERSION%  -  build_code.bat
echo   Folder: %CD%
echo ==========================================================

rem ===========================================================================
echo.
echo [1/5] Checking the tools you need...
rem ===========================================================================

rem --- Python (needed for the wheel, and by --setup) --------------------------
set "PY="
py -3 -c "import sys" >nul 2>nul && set "PY=py -3"
if not defined PY python -c "import sys" >nul 2>nul && set "PY=python"
if not defined PY (
    set "FAILMSG=Python 3.9+ is missing. Install it with:  winget install Python.Python.3.12   then open a new window."
    goto :fail
)
%PY% -c "import sys; sys.exit(0 if sys.version_info >= (3, 9) else 1)"
if errorlevel 1 (
    set "FAILMSG=Python is older than 3.9. Install a newer one:  winget install Python.Python.3.12"
    goto :fail
)
for /f "tokens=2" %%v in ('%PY% --version') do echo       OK  Python      %%v
rem Tools installed with pip (cmake, ninja) live in Python's Scripts folders.
for /f "usebackq delims=" %%s in (`%PY% -c "import sysconfig as s, os; print(s.get_path('scripts') + ';' + s.get_path('scripts', os.name + '_user'))"`) do set "PATH=%PATH%;%%s"

rem --- Optional one-time setup: MinGW + Qt for MinGW + CMake + Ninja ----------
if "%DO_SETUP%"=="0" goto :find_qt
echo.
echo       --setup: downloading what is missing into %QT_INSTALL_ROOT% ...
%PY% -m pip install --quiet --disable-pip-version-check --upgrade aqtinstall
if errorlevel 1 (
    set "FAILMSG=Could not install aqtinstall with pip - check your internet connection."
    goto :fail
)
where cmake >nul 2>nul || %PY% -m pip install --quiet --disable-pip-version-check cmake
where ninja >nul 2>nul || %PY% -m pip install --quiet --disable-pip-version-check ninja
if exist "%QT_INSTALL_ROOT%\%QT_VERSION_WANTED%\mingw_64\bin\qmake.exe" goto :setup_have_qt
echo       Downloading Qt %QT_VERSION_WANTED% for MinGW (about 1 GB, several minutes)...
%PY% -m aqt install-qt windows desktop %QT_VERSION_WANTED% win64_mingw --outputdir "%QT_INSTALL_ROOT%"
if errorlevel 1 (
    set "FAILMSG=Downloading Qt failed - check your internet connection and run build_code.bat --setup again."
    goto :fail
)
:setup_have_qt
if exist "%QT_INSTALL_ROOT%\Tools\mingw1310_64\bin\g++.exe" goto :setup_have_gcc
echo       Downloading the MinGW 13.1 compiler that matches this Qt...
%PY% -m aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 --outputdir "%QT_INSTALL_ROOT%"
if errorlevel 1 (
    set "FAILMSG=Downloading the MinGW compiler failed - check your internet connection and run build_code.bat --setup again."
    goto :fail
)
:setup_have_gcc
if not defined QT_DIR set "QT_DIR=%QT_INSTALL_ROOT%\%QT_VERSION_WANTED%\mingw_64"
echo       Setup done.
echo.

rem --- Find a Qt kit and choose the compiler ---------------------------------
:find_qt
set "QT_MINGW="
set "QT_MSVC="
for /d %%v in ("%QT_INSTALL_ROOT%\6.*") do (
    for /d %%k in ("%%~fv\mingw*_64") do if exist "%%~fk\bin\qmake.exe" set "QT_MINGW=%%~fk"
    for /d %%k in ("%%~fv\msvc20*_64") do if exist "%%~fk\bin\qmake.exe" set "QT_MSVC=%%~fk"
)
set "HAVE_VS=0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "HAVE_VS=1"

if defined QT_DIR goto :qt_from_env
if "%TOOLCHAIN%"=="mingw" goto :pick_mingw
if "%TOOLCHAIN%"=="msvc"  goto :pick_msvc
if defined QT_MSVC if "%HAVE_VS%"=="1" goto :pick_msvc
if defined QT_MINGW goto :pick_mingw
if defined QT_MSVC goto :pick_msvc
goto :no_qt

:pick_mingw
if not defined QT_MINGW goto :no_qt
set "QT_DIR=%QT_MINGW%"
set "TOOLCHAIN=mingw"
goto :qt_found
:pick_msvc
if not defined QT_MSVC goto :no_qt
set "QT_DIR=%QT_MSVC%"
set "TOOLCHAIN=msvc"
goto :qt_found

:qt_from_env
if not exist "%QT_DIR%\bin\qmake.exe" (
    set "FAILMSG=QT_DIR points to %QT_DIR% but there is no Qt there. Fix QT_DIR, or clear it with:  set QT_DIR=   and run again."
    goto :fail
)
if not defined TOOLCHAIN (
    echo %QT_DIR% | findstr /i "mingw" >nul && (set "TOOLCHAIN=mingw") || (set "TOOLCHAIN=msvc")
)
goto :qt_found

:no_qt
echo       MISSING  Qt 6 for Windows. No kit was found in %QT_INSTALL_ROOT%.
echo.
echo       Easiest fix, using the free MinGW compiler: run this once. It downloads
echo       Qt %QT_VERSION_WANTED% for MinGW and the matching compiler into %QT_INSTALL_ROOT%:
echo.
echo           build_code.bat --setup
echo.
echo       Or, if Qt is somewhere else:   set QT_DIR=D:\path\to\Qt\6.x.y\mingw_64
set "FAILMSG=Qt was not found - see the fix above."
goto :fail

:qt_found
echo       OK  Qt          %QT_DIR%
if "%TOOLCHAIN%"=="msvc" goto :setup_msvc

rem --- MinGW (GCC) -------------------------------------------------------------
rem Prefer the MinGW that Qt's own installer puts in <Qt>\Tools: it is the exact
rem compiler Qt was built with. Otherwise use the g++ already on PATH.
set "MINGW_BIN="
for /d %%t in ("%QT_DIR%\..\..\Tools\mingw*_64") do if exist "%%~ft\bin\g++.exe" set "MINGW_BIN=%%~ft\bin"
if defined MINGW_BIN set "PATH=%MINGW_BIN%;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 (
    set "FAILMSG=MinGW g++ was not found. Run  build_code.bat --setup  to download the one that matches Qt."
    goto :fail
)
for /f "tokens=*" %%v in ('g++ -dumpfullversion') do set "GCC_VER=%%v"
for /f "tokens=*" %%p in ('where g++') do (set "GXX_PATH=%%p" & goto :gxx_done)
:gxx_done
echo       OK  Compiler    MinGW g++ %GCC_VER%  (%GXX_PATH%)
if not defined MINGW_BIN (
    echo       Note: this g++ is not the MinGW 13.1 that Qt %QT_VERSION_WANTED% was built with.
    echo             If linking fails, run  build_code.bat --setup  to get the matching one.
)
set "PRESET=windows-mingw-release"
set "CC=gcc"
set "CXX=g++"
set "CMAKE_GENERATOR=Ninja"
set "SKBUILD_BUILD_DIR=build/wheel-mingw"
goto :check_build_tools

rem --- Visual Studio (MSVC) ----------------------------------------------------
:setup_msvc
call scripts\env.bat
if errorlevel 1 (
    set "FAILMSG=The Visual Studio C++ compiler is missing. Install it, or use MinGW:  build_code.bat --setup"
    goto :fail
)
echo       OK  Compiler    Visual Studio MSVC
set "PRESET=windows-release"

rem --- CMake + Ninja -----------------------------------------------------------
:check_build_tools
set "MISSING=0"
where cmake >nul 2>nul
if errorlevel 1 (
    echo       MISSING  CMake   -  install:  winget install Kitware.CMake   or run  build_code.bat --setup
    set "MISSING=1"
) else (
    for /f "tokens=3" %%v in ('cmake --version ^| findstr /b "cmake"') do echo       OK  CMake       %%v
)
where ninja >nul 2>nul
if errorlevel 1 (
    echo       MISSING  Ninja   -  install:  winget install Ninja-build.Ninja   or run  build_code.bat --setup
    set "MISSING=1"
) else (
    for /f "tokens=*" %%v in ('ninja --version') do echo       OK  Ninja       %%v
)
if "%MISSING%"=="1" (
    set "FAILMSG=Install the MISSING tools above, close this window, open a new one and run build_code.bat again."
    goto :fail
)

rem ===========================================================================
echo.
echo [2/5] Building the app  (CMake preset %PRESET%)...
rem ===========================================================================
cmake --preset %PRESET%
if errorlevel 1 (
    set "FAILMSG=CMake configure failed - read the first error above."
    goto :fail
)
cmake --build --preset %PRESET%
if errorlevel 1 (
    set "FAILMSG=Compiling failed - scroll up to the first line that says error."
    goto :fail
)

rem ===========================================================================
echo.
if "%RUN_TESTS%"=="0" (
    echo [3/5] Unit tests skipped  ^(--skip-tests^)
    goto :wheel
)
echo [3/5] Running the unit tests...
rem ===========================================================================
ctest --preset %PRESET%
if errorlevel 1 (
    set "FAILMSG=Some unit tests failed - no wheel was made. Fix them or use --skip-tests."
    goto :fail
)

:wheel
rem ===========================================================================
echo.
echo [4/5] Making the Python wheel  (this copies Qt into it, takes a minute)...
rem ===========================================================================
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

rem ===========================================================================
echo.
echo [5/5] Checking the result...
rem ===========================================================================
set "WHEEL="
for %%f in ("%OUT_DIR%\desktoppet-*.whl") do set "WHEEL=%%~ff" & set "WHEEL_SIZE=%%~zf"
if not defined WHEEL (
    set "FAILMSG=The build finished but no .whl file was found in %OUT_DIR%."
    goto :fail
)
set /a WHEEL_MB=WHEEL_SIZE/1048576

echo.
echo ==========================================================
echo   SUCCESS  -  your new wheel is ready  (%WHEEL_MB% MB, %TOOLCHAIN%)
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
echo Usage: build_code.bat [--setup] [--skip-tests] [--install] [--mingw ^| --msvc] [--no-pause]
echo   --setup        download MinGW + Qt %QT_VERSION_WANTED% for MinGW into %QT_INSTALL_ROOT% (first time)
echo   --skip-tests   do not run the unit tests
echo   --install      pip-install the new wheel after building it
echo   --mingw        use the MinGW (GCC) compiler
echo   --msvc         use the Visual Studio compiler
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
