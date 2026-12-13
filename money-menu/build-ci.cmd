@echo off
setlocal EnableExtensions

set "PROJECT_DIR=%~dp0"
set "SDK_DIR=%PROJECT_DIR%SDK"

if not exist "%SDK_DIR%\inc\natives.h" (
    echo ::error::ERROR: Bundled SDK header is missing: "%SDK_DIR%\inc\natives.h"
    exit /b 1
)
if not exist "%SDK_DIR%\lib\ViceHook.lib" (
    echo ::error::ERROR: Bundled SDK library is missing: "%SDK_DIR%\lib\ViceHook.lib"
    exit /b 1
)
if not exist "%PROJECT_DIR%src\money_menu.cpp" (
    echo ::error::ERROR: Source file is missing: "%PROJECT_DIR%src\money_menu.cpp"
    exit /b 1
)

rem GitHub's windows-2022 image preinstalls Visual Studio Build Tools.
rem Configure its x64 compiler only; never download or install tools in CI.
set "VSINSTALL="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ::error::ERROR: Visual Studio vswhere.exe was not found on this Windows runner.
    exit /b 1
)

for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
if not defined VSINSTALL (
    echo ::error::ERROR: An installed Visual Studio x64 C++ toolchain was not found.
    exit /b 1
)

set "VSDEVCMD=%VSINSTALL%\Common7\Tools\VsDevCmd.bat"
if not exist "%VSDEVCMD%" (
    echo ::error::ERROR: The Visual Studio developer environment script is missing: "%VSDEVCMD%"
    exit /b 1
)

call "%VSDEVCMD%" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 (
    echo ::error::ERROR: Could not configure the preinstalled MSVC x64 environment.
    exit /b 1
)
rem vcvars64.bat selects the x64 toolchain; verify the generated PE below.
where cl >nul 2>nul
if errorlevel 1 (
    echo ::error::ERROR: MSVC cl.exe is unavailable after environment setup.
    echo ::error::VSINSTALL=%VSINSTALL%
    echo ::error::VSDEVCMD=%VSDEVCMD%
    echo ::error::VSCMD_VER=%VSCMD_VER%
    echo ::error::VSCMD_ARG_TGT_ARCH=%VSCMD_ARG_TGT_ARCH%
    echo ::error::VCINSTALLDIR=%VCINSTALLDIR%
    echo ::error::VCToolsInstallDir=%VCToolsInstallDir%
    where cl
    exit /b 1
)
where link >nul 2>nul
if errorlevel 1 (
    echo ::error::ERROR: MSVC link.exe is unavailable after environment setup.
    exit /b 1
)
where dumpbin >nul 2>nul
if errorlevel 1 (
    echo ::error::ERROR: MSVC dumpbin.exe is unavailable after environment setup.
    exit /b 1
)

rem Keep compiler intermediates in the runner's temporary directory.
pushd "%TEMP%"
if errorlevel 1 (
    echo ::error::ERROR: Could not enter the runner temporary directory.
    exit /b 1
)

set "BUILD_LOG=%TEMP%\MoneyMenu-build.log"
cl /nologo /std:c++17 /permissive- /utf-8 /O2 /EHsc /MT /LD /I"%SDK_DIR%\inc" "%PROJECT_DIR%src\money_menu.cpp" /link /NOLOGO /MACHINE:X64 /LIBPATH:"%SDK_DIR%\lib" ViceHook.lib /OUT:"%PROJECT_DIR%MoneyMenu.asi" > "%BUILD_LOG%" 2>&1
set "BUILD_RESULT=%ERRORLEVEL%"
type "%BUILD_LOG%"
popd
if not "%BUILD_RESULT%"=="0" (
    echo ::error::BUILD FAILED: MSVC returned %BUILD_RESULT%.
    for /f "usebackq delims=" %%L in ("%BUILD_LOG%") do echo ::error::%%L
    echo ::error::MSVC returned exit code %BUILD_RESULT%.
    exit /b %BUILD_RESULT%
)
if not exist "%PROJECT_DIR%MoneyMenu.asi" (
    echo ::error::ERROR: MSVC returned success but MoneyMenu.asi was not created.
    exit /b 1
)
dumpbin /headers "%PROJECT_DIR%MoneyMenu.asi" | findstr /I /C:"8664 machine (x64)" >nul
if errorlevel 1 (
    echo ::error::ERROR: MoneyMenu.asi is not an x64 PE binary.
    exit /b 1
)

echo BUILD SUCCEEDED (x64): "%PROJECT_DIR%MoneyMenu.asi"
exit /b 0
