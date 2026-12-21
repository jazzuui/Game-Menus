@echo off
rem Builds wheel_hook_test.exe (a check of how ManageMods.asi counts the
rem mouse's wheel). Needs Visual Studio 2022 with C++.
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /W4 /permissive- /utf-8 /DUNICODE /D_UNICODE wheel_hook_test.cpp /Fe:wheel_hook_test.exe /link user32.lib || exit /b 1
del /q *.obj 2>nul
echo Built wheel_hook_test.exe
