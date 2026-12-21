@echo off
rem Builds StartMenu.dll (a VODKA mod) and start_menu_test.exe (a console test
rem of the parts that need no game) beside this script, the tests' stand-in
rem Manage Mods (test\standin\ManageMods.asi), and Start Menu Progress
rem (progress\StartMenuProgress.asi, a VISE plugin: the story % for the
rem playthroughs) with its test, progress\progress_tests.exe.
rem Needs Visual Studio 2022 (or its Build Tools) with C++.
setlocal enabledelayedexpansion
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1

rem /Brepro (compiler and linker): no build time inside the files, so the same
rem sources give the same files and a build can be matched to a game test's.
set FLAGS=/nologo /std:c++17 /O2 /EHsc /MT /W4 /permissive- /utf-8 /DUNICODE /D_UNICODE /Brepro
set LINK=/Brepro
set LIBS=user32.lib gdi32.lib ole32.lib windowscodecs.lib

rc /nologo /fo start_menu.res start_menu.rc || exit /b 1
cl %FLAGS% /DSTARTMENU_TEST /Fo:start_menu_test.obj start_menu.cpp /Fe:start_menu_test.exe /link %LIBS% xinput.lib dwmapi.lib || exit /b 1
cl %FLAGS% /LD /Fo:start_menu.obj start_menu.cpp start_menu.res /Fe:StartMenu.dll /link /DLL %LIBS% || exit /b 1
if not exist test\standin mkdir test\standin
cl %FLAGS% /LD /Fo:mm_standin.obj test\mm_standin.cpp /Fe:test\standin\ManageMods.asi /link /DLL || exit /b 1
cl %FLAGS% /LD /I progress\include /Fo:progress.obj progress\start_menu_progress.cpp /Fe:progress\StartMenuProgress.asi /link /DLL || exit /b 1
cl %FLAGS% /I progress\include /Fo:progress_tests.obj progress\progress_tests.cpp /Fe:progress\progress_tests.exe || exit /b 1
del /q *.obj *.exp *.lib test\standin\*.exp test\standin\*.lib progress\*.exp progress\*.lib 2>nul
echo Built StartMenu.dll, start_menu_test.exe, the tests' stand-in Manage Mods, StartMenuProgress.asi and progress_tests.exe
