@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Starts Lands of Lore: The Throne of Chaos (1993) with the widescreen build.
rem   play.bat [path\to\game\data]
rem Game data defaults to the gamedata folder next to this file (see setup-gog.ps1).
rem Settings and saves go to the play folder next to this file.
setlocal
set "DATA=%~1"
if "%DATA%"=="" set "DATA=%~dp0gamedata"
rem Release zip: scummvm.exe is next to this file. Source tree: the local build.
set "EXE=%~dp0scummvm.exe"
if not exist "%EXE%" set "EXE=%~dp0..\build-lol\svm\out\scummvm.exe"
if not exist "%EXE%" (
  echo scummvm.exe not found - run lol-widescreen/build.sh first.
  exit /b 1
)
if not exist "%~dp0play\saves" mkdir "%~dp0play\saves"
set "INI=%~dp0play\scummvm.ini"
rem Register the game under a fixed target name. A game started as kyra:lol is
rem only temporary, and ScummVM then never saves its in-game options.
findstr /b /c:"[lol]" "%INI%" >nul 2>&1 && goto run
>>"%INI%" echo.
>>"%INI%" echo [lol]
>>"%INI%" echo engineid=kyra
>>"%INI%" echo gameid=lol
>>"%INI%" echo path=%DATA%
:run
"%EXE%" --config="%INI%" --savepath="%~dp0play\saves" --path="%DATA%" --aspect-ratio --gfx-mode=opengl --stretch-mode=fit --fullscreen %LOL_EXTRA_ARGS% lol
