@echo off
rem Builds ManageMods.asi (a VISE native plugin) and manage_mods_test.exe (a
rem console test of the parts that need no game) beside this script.
rem
rem MODSETTINGS_INCLUDE: folders holding vise.h and modsettings.hpp (default:
rem the include folder beside this script, or else ..\phone_wallpaper\include).
rem Needs Visual Studio 2022 (or its Build Tools) with C++.
setlocal enabledelayedexpansion
cd /d "%~dp0"
if "%MODSETTINGS_INCLUDE%"=="" if exist "include\modsettings.hpp" set "MODSETTINGS_INCLUDE=/I include"
if "%MODSETTINGS_INCLUDE%"=="" set "MODSETTINGS_INCLUDE=/I ..\phone_wallpaper\include"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1

set FLAGS=/nologo /std:c++17 /O2 /EHsc /MT /W4 /permissive- /utf-8 /DUNICODE /D_UNICODE %MODSETTINGS_INCLUDE%
set LIBS=user32.lib version.lib shell32.lib ole32.lib

cl %FLAGS% /DMODSETTINGS_TEST /Fo:manage_mods_test.obj manage_mods.cpp /Fe:manage_mods_test.exe /link %LIBS% gdi32.lib windowscodecs.lib || exit /b 1
cl %FLAGS% /LD /Fo:manage_mods.obj manage_mods.cpp /Fe:ManageMods.asi /link /DLL %LIBS% gdi32.lib || exit /b 1
del /q *.obj *.exp *.lib 2>nul
echo Built ManageMods.asi and manage_mods_test.exe
