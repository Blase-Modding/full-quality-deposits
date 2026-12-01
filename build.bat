@echo off
setlocal
rem Build full_quality_deposits.dll with the same flags TesmioLoader uses for
rem its plugins: cl /O2 /MT /W3 /EHsc /LD and kernel32.lib.
rem
rem Double-click this file, or run it from a Command Prompt in this folder.
rem The DLL is written into this folder, next to the .ini.

set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat
set PF86=%ProgramFiles(x86)%
if not defined PF86 set PF86=C:\Program Files (x86)
set VSWHERE=%PF86%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VCVARS%" if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat
    )
)
if not exist "%VCVARS%" (
    echo [build] vcvars64.bat not found.
    echo [build] Install "Build Tools for Visual Studio 2022" and the C++ workload.
    echo [build] See README_STEPS.md
    exit /b 1
)
call "%VCVARS%" >nul
if errorlevel 1 (
    echo [build] vcvars64 failed
    exit /b 1
)

cd /d "%~dp0"

echo [build] full_quality_deposits.dll
cl /nologo /O2 /MT /W3 /EHsc /LD /I include "/DTSM_RELEASE_VERSION=0.4.6" ^
   /Fo"full_quality_deposits.obj" /Fe"full_quality_deposits.dll" ^
   full_quality_deposits.cpp /link kernel32.lib
if errorlevel 1 (
    echo [build] FAILED
    exit /b 1
)

if exist full_quality_deposits.obj del full_quality_deposits.obj
if exist full_quality_deposits.exp del full_quality_deposits.exp
if exist full_quality_deposits.lib del full_quality_deposits.lib

echo [build] done: %cd%\full_quality_deposits.dll
echo [build] Copy that DLL and full_quality_deposits.ini into tesmioloader\plugins
exit /b 0
