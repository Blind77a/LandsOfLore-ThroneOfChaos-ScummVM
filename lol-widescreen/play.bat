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
  echo scummvm.exe was not found next to play.bat.
  echo Unzip the whole widescreen zip into a folder first, then run play.bat from there.
  goto fail
)
if not exist "%DATA%\GENERAL.PAK" (
  echo The game files were not found in:
  echo   %DATA%
  echo.
  echo For the GOG version: right-click setup-gog.ps1 next to this file and choose
  echo "Run with PowerShell". It needs 7-Zip and creates the gamedata folder.
  echo Or start play.bat with a folder that has the game's files, for example:
  echo   play.bat "C:\path\to\your\game\data"
  goto fail
)
if not exist "%~dp0play\saves" mkdir "%~dp0play\saves" 2>nul
if not exist "%~dp0play\saves" (
  echo Windows did not allow creating the folder:
  echo   %~dp0play\saves
  echo Move the widescreen folder somewhere you can write to, for example Documents.
  goto fail
)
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
"%EXE%" --config="%INI%" --savepath="%~dp0play\saves" --logfile="%~dp0play\scummvm.log" --path="%DATA%" --aspect-ratio --gfx-mode=opengl --stretch-mode=fit --fullscreen %LOL_EXTRA_ARGS% lol
if errorlevel 1 (
  echo.
  echo ScummVM stopped with an error. Details: %~dp0play\scummvm.log
  goto fail
)
exit /b 0

:fail
echo.
pause
exit /b 1
