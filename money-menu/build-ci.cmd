@echo off
setlocal EnableExtensions

set "PROJECT_DIR=%~dp0"
set "SDK_DIR=%PROJECT_DIR%SDK"

if not exist "%SDK_DIR%\inc\natives.h" (
    echo ERROR: Bundled SDK header is missing: "%SDK_DIR%\inc\natives.h"
    exit /b 1
)
if not exist "%SDK_DIR%\lib\ViceHook.lib" (
    echo ERROR: Bundled SDK library is missing: "%SDK_DIR%\lib\ViceHook.lib"
    exit /b 1
)
if not exist "%PROJECT_DIR%src\money_menu.cpp" (
    echo ERROR: Source file is missing: "%PROJECT_DIR%src\money_menu.cpp"
    exit /b 1
)

rem GitHub's windows-2022 image preinstalls Visual Studio Build Tools.
rem Configure its x64 compiler only; never download or install tools in CI.
set "VSINSTALL="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: Visual Studio vswhere.exe was not found on this Windows runner.
    exit /b 1
)

for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
if not defined VSINSTALL (
    echo ERROR: An installed Visual Studio x64 C++ toolchain was not found.
    exit /b 1
)

set "VCVARS=%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo ERROR: The x64 MSVC environment script is missing: "%VCVARS%"
    exit /b 1
)

call "%VCVARS%" -no_logo
if errorlevel 1 (
    echo ERROR: Could not configure the preinstalled MSVC x64 environment.
    exit /b 1
)
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo ERROR: MSVC did not select the x64 target architecture.
    exit /b 1
)
where cl >nul 2>nul
if errorlevel 1 (
    echo ERROR: MSVC cl.exe is unavailable after environment setup.
    exit /b 1
)
where link >nul 2>nul
if errorlevel 1 (
    echo ERROR: MSVC link.exe is unavailable after environment setup.
    exit /b 1
)

rem Keep compiler intermediates in the runner's temporary directory.
pushd "%TEMP%"
if errorlevel 1 (
    echo ERROR: Could not enter the runner temporary directory.
    exit /b 1
)

cl /nologo /std:c++17 /permissive- /utf-8 /O2 /EHsc /MT /LD /I"%SDK_DIR%\inc" "%PROJECT_DIR%src\money_menu.cpp" /link /NOLOGO /MACHINE:X64 /LIBPATH:"%SDK_DIR%\lib" ViceHook.lib /OUT:"%PROJECT_DIR%MoneyMenu.asi"
set "BUILD_RESULT=%ERRORLEVEL%"
popd
if not "%BUILD_RESULT%"=="0" (
    echo BUILD FAILED: MSVC returned %BUILD_RESULT%.
    exit /b %BUILD_RESULT%
)
if not exist "%PROJECT_DIR%MoneyMenu.asi" (
    echo ERROR: MSVC returned success but MoneyMenu.asi was not created.
    exit /b 1
)

echo BUILD SUCCEEDED: "%PROJECT_DIR%MoneyMenu.asi"
exit /b 0
