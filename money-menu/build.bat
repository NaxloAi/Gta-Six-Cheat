@echo off
setlocal EnableExtensions

set "PROJECT_DIR=%~dp0"
if not defined VICEHOOK_SDK set "VICEHOOK_SDK=%PROJECT_DIR%SDK"

if not exist "%VICEHOOK_SDK%\inc\natives.h" (
    echo ERROR: SDK\inc\natives.h is missing.
    echo This package includes ViceHook SDK 0.9.0. Check the SDK folder or set VICEHOOK_SDK.
    exit /b 1
)
if not exist "%VICEHOOK_SDK%\lib\ViceHook.lib" (
    echo ERROR: SDK\lib\ViceHook.lib is missing.
    echo This package includes ViceHook SDK 0.9.0. Check the SDK folder or set VICEHOOK_SDK.
    exit /b 1
)

call :setup_compiler
if errorlevel 1 exit /b 1

pushd "%PROJECT_DIR%"
cl /nologo /std:c++17 /permissive- /utf-8 /O2 /EHsc /MT /LD /I"%VICEHOOK_SDK%\inc" src\money_menu.cpp /link /NOLOGO /MACHINE:X64 /LIBPATH:"%VICEHOOK_SDK%\lib" ViceHook.lib /OUT:MoneyMenu.asi
set "BUILD_RESULT=%ERRORLEVEL%"
popd
if not "%BUILD_RESULT%"=="0" (
    echo.
    echo BUILD FAILED. The .asi was not installed.
    exit /b %BUILD_RESULT%
)

echo.
echo BUILD SUCCEEDED: %PROJECT_DIR%MoneyMenu.asi

echo.
choice /C YN /M "Copy MoneyMenu.asi into a VODKA mods folder now"
if errorlevel 2 goto :done

set "VODKA_MODS="
if defined VODKA_MODS_DIR set "VODKA_MODS=%VODKA_MODS_DIR%"
if not defined VODKA_MODS (
    echo.
    echo In VODKA, choose Mods ^> Open folder. Paste that folder path below.
    set /p "VODKA_MODS=VODKA mods folder (without quotes): "
)
if not defined VODKA_MODS (
    echo No destination entered. The built file remains at %PROJECT_DIR%MoneyMenu.asi
    goto :done
)
if not exist "%VODKA_MODS%\" (
    echo ERROR: Folder not found: "%VODKA_MODS%"
    echo The built file remains at %PROJECT_DIR%MoneyMenu.asi
    exit /b 1
)
if not exist "%VODKA_MODS%\ViceHook.dll" (
    echo WARNING: No ViceHook.dll found in the selected folder.
    echo Choose the VODKA mods folder that contains ViceHook.dll.
    echo The built file remains at %PROJECT_DIR%MoneyMenu.asi
    exit /b 1
)
copy /Y "%PROJECT_DIR%MoneyMenu.asi" "%VODKA_MODS%\MoneyMenu.asi" >nul
if errorlevel 1 (
    echo ERROR: Could not copy the plugin. Close the game and try again.
    exit /b 1
)
echo Installed: "%VODKA_MODS%\MoneyMenu.asi"
echo Restart VODKA/game if it is running; then press Page Up in offline Story Mode.

goto :done

:setup_compiler
rem Reuse an already activated x64 Visual Studio / Build Tools command prompt.
if defined VSCMD_VER if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    where cl >nul 2>nul
    if not errorlevel 1 goto :compiler_ready
)

call :find_vs
if defined VSINSTALL if exist "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" (
    call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" -no_logo
    if not errorlevel 1 goto :compiler_ready
)

rem No compiler is available. Ask before changing the machine or downloading anything.
echo.
echo MSVC x64 compiler not found.
echo The script can install Microsoft's C++ Build Tools workload; the full Visual Studio IDE is not required.
echo This needs internet, several GB of downloads, and may request administrator permission or a restart.
choice /C YN /M "Download and install the C++ Build Tools now"
if errorlevel 2 goto :compiler_missing

call :install_build_tools
if errorlevel 1 goto :compiler_missing

call :find_vs
if defined VSINSTALL if exist "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" (
    call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" -no_logo
    if not errorlevel 1 goto :compiler_ready
)
echo Build Tools installation finished, but its x64 compiler could not be located.
echo If the installer requested a restart, restart Windows and run build.bat again.
exit /b 1

:compiler_ready
where cl >nul 2>nul
if errorlevel 1 (
    echo ERROR: cl.exe is still unavailable after configuring the x64 compiler.
    exit /b 1
)
where link >nul 2>nul
if errorlevel 1 (
    echo ERROR: MSVC linker link.exe was not found.
    exit /b 1
)
exit /b 0

:find_vs
set "VSINSTALL="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
)
if not defined VSINSTALL if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VSINSTALL=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
exit /b 0

:install_build_tools
rem If Build Tools are present but the C++ workload is missing, add it in place.
set "BUILD_TOOLS_PATH="
set "BUILD_TOOLS_CHANNEL="
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products Microsoft.VisualStudio.Product.BuildTools -property installationPath`) do set "BUILD_TOOLS_PATH=%%I"
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products Microsoft.VisualStudio.Product.BuildTools -property channelId`) do set "BUILD_TOOLS_CHANNEL=%%I"
)
set "VS_SETUP=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\setup.exe"
if defined BUILD_TOOLS_PATH if defined BUILD_TOOLS_CHANNEL if exist "%VS_SETUP%" (
    echo Adding the C++ workload to the existing Build Tools installation...
    "%VS_SETUP%" modify --installPath "%BUILD_TOOLS_PATH%" --channelId "%BUILD_TOOLS_CHANNEL%" --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --wait --quiet --norestart
    set "INSTALL_RESULT=%ERRORLEVEL%"
    if "%INSTALL_RESULT%"=="0" exit /b 0
    if "%INSTALL_RESULT%"=="3010" exit /b 0
    echo Could not modify the existing Build Tools installation.
    exit /b 1
)

where winget >nul 2>nul
if not errorlevel 1 (
    echo Installing Build Tools through winget...
    winget install --id Microsoft.VisualStudio.2022.BuildTools --exact --source winget --accept-source-agreements --accept-package-agreements --override "--wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    set "INSTALL_RESULT=%ERRORLEVEL%"
    if "%INSTALL_RESULT%"=="0" exit /b 0
    if "%INSTALL_RESULT%"=="3010" exit /b 0

    echo Trying Microsoft's stable Build Tools package ID...
    winget install --id Microsoft.VisualStudio.BuildTools --exact --source winget --accept-source-agreements --accept-package-agreements --override "--wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    set "INSTALL_RESULT=%ERRORLEVEL%"
    if "%INSTALL_RESULT%"=="0" exit /b 0
    if "%INSTALL_RESULT%"=="3010" exit /b 0
    echo winget did not complete the Build Tools installation; trying Microsoft's official bootstrapper.
)

rem Fallback for Windows installations without winget: download the official Microsoft bootstrapper.
where powershell >nul 2>nul
if errorlevel 1 (
    echo PowerShell was not found, so the official installer could not be downloaded automatically.
    exit /b 1
)
set "VSBT=%TEMP%\MoneyMenu-vs_BuildTools.exe"
echo Downloading the official Visual Studio 2022 Build Tools bootstrapper from Microsoft...
powershell -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $ProgressPreference='SilentlyContinue'; try { Invoke-WebRequest -Uri 'https://aka.ms/vs/17/release/vs_BuildTools.exe' -OutFile $env:VSBT } catch { Write-Error $_; exit 1 }"
if errorlevel 1 (
    echo Download failed. Check your internet connection and retry.
    exit /b 1
)
echo Running the C++ Build Tools installer...
"%VSBT%" --wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended
set "INSTALL_RESULT=%ERRORLEVEL%"
del /q "%VSBT%" >nul 2>nul
if "%INSTALL_RESULT%"=="0" exit /b 0
if "%INSTALL_RESULT%"=="3010" exit /b 0
echo Microsoft Build Tools installer returned error code %INSTALL_RESULT%.
exit /b 1

:compiler_missing
echo.
echo Could not configure the x64 C++ compiler.
echo You can install Microsoft's C++ Build Tools with the Desktop development with C++ workload,
echo then run build.bat again. A full Visual Studio IDE is not needed.
echo Official download: https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
exit /b 1

:done
endlocal
