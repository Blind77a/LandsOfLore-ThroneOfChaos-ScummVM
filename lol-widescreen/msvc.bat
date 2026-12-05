@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Runs a command inside the Visual Studio x64 build environment.
rem Set VCVARS64 to the full path of vcvars64.bat to override the automatic lookup.
if defined VCVARS64 goto run
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS64=%%i\VC\Auxiliary\Build\vcvars64.bat"
:run
if not exist "%VCVARS64%" (
  echo Visual Studio C++ build tools not found. Set VCVARS64 to vcvars64.bat.
  exit /b 1
)
call "%VCVARS64%" >nul
%*
