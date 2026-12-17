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
if exist "%DATA%\GENERAL.PAK" goto data_ok
rem No game data yet: run the GOG setup from here. This avoids Explorer's
rem "Run with PowerShell", which closes at once on a path with an apostrophe
rem or under a strict script policy, before any error can be read.
if not "%~1"=="" goto no_data
if not exist "%~dp0setup-gog.ps1" goto no_data
echo The game files are not set up yet: running setup-gog.ps1 to copy them
echo from your GOG install. This is needed only once.
echo.
set "LOL_SETUP_NOPAUSE=1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup-gog.ps1"
set "LOL_SETUP_NOPAUSE="
echo.
if exist "%DATA%\GENERAL.PAK" goto data_ok
:no_data
echo The game files were not found in:
echo   %DATA%
if exist "%DATA%\GAME.DAT" goto gog_folder
echo.
echo For the GOG version: run setup-gog.bat next to this file. It needs 7-Zip
echo and copies the game files into the gamedata folder.
echo Or start play.bat with a folder that has the game's files, for example:
echo   play.bat "C:\path\to\your\game\data"
goto fail
:gog_folder
echo That is a GOG folder: it has the disc image GAME.DAT, not the game files.
echo Run setup-gog.bat next to play.bat (it needs 7-Zip), then run play.bat
echo without a folder.
goto fail
:data_ok
if not exist "%~dp0play\saves" mkdir "%~dp0play\saves" 2>nul
if exist "%~dp0play\saves" goto saves_ok
echo Windows did not allow creating the folder:
echo   %~dp0play\saves
echo Move the widescreen folder somewhere you can write to, for example Documents.
goto fail
:saves_ok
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
