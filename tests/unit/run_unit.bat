@echo off
rem Builds and runs the unit tests with MSVC (no game needed).
setlocal EnableDelayedExpansion
cd /d "%~dp0..\.."
where cl >nul 2>&1 && goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do call "%%I\VC\Auxiliary\Build\vcvars64.bat" >nul
:build
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /utf-8 /W3 /Isrc tests\unit\unit.cpp /Fobuild\unit.obj /Fe:build\unit.exe >nul || exit /b 1
build\unit.exe
