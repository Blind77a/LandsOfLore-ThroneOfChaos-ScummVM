@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Starts Lands of Lore with the widescreen build.
rem   play.bat [path\to\game\data]
rem Game data defaults to lol-widescreen\gamedata (see setup-gog.ps1). Settings and saves go to lol-widescreen\play.
setlocal
set "DATA=%~1"
if "%DATA%"=="" set "DATA=%~dp0gamedata"
set "EXE=%~dp0..\build-lol\svm\out\scummvm.exe"
if not exist "%EXE%" (
  echo scummvm.exe not found - run lol-widescreen/build.sh first.
  exit /b 1
)
if not exist "%~dp0play\saves" mkdir "%~dp0play\saves"
"%EXE%" --config="%~dp0play\scummvm.ini" --savepath="%~dp0play\saves" --path="%DATA%" --aspect-ratio --gfx-mode=opengl --stretch-mode=fit --fullscreen kyra:lol
