@echo off
rem ---------------------------------------------------------------------------
rem Shared setup for the other scripts:
rem   * QT_DIR  - your Qt kit (change the default below if you installed elsewhere)
rem   * MSVC    - loads the Visual Studio 2022 C++ compiler if not loaded yet
rem ---------------------------------------------------------------------------
if "%QT_DIR%"=="" set "QT_DIR=C:\Qt\6.8.3\msvc2022_64"
if not exist "%QT_DIR%\bin\qmake.exe" (
    echo [ERROR] Qt not found at "%QT_DIR%".
    echo         Install Qt 6.8.3 MSVC 2022 64-bit, or run:  set QT_DIR=C:\path\to\Qt\6.x.y\msvc2022_64
    exit /b 1
)

where cl >nul 2>nul
if %errorlevel%==0 goto :eof

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] Visual Studio 2022 Build Tools not found. See docs\DEVELOPMENT.md
    exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
    echo [ERROR] The "Desktop development with C++" workload is not installed.
    exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
