@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Continues Lands of Lore: The Throne of Chaos (1993) from the most recent
rem save (the newest file in play\saves, the autosave included).
rem   playlastsave.bat [path\to\game\data]
rem Without any saves it starts the game normally.
setlocal
set "SAVES=%~dp0play\saves"
set "LAST="
for /f "delims=" %%f in ('dir /b /a-d /o-d "%SAVES%\lol.*" 2^>nul') do (
  set "LAST=%%f"
  goto found
)
echo No saved games in %SAVES% - starting normally.
call "%~dp0play.bat" %*
exit /b

:found
rem lol.006 -> slot 6. Leading zeros are removed, because ScummVM would read
rem "008" as an (invalid) octal number.
set "SLOT=%LAST:~4%"
:strip
if "%SLOT:~0,1%"=="0" if not "%SLOT%"=="0" (
  set "SLOT=%SLOT:~1%"
  goto strip
)
set "LOL_EXTRA_ARGS=--save-slot=%SLOT%"
call "%~dp0play.bat" %*
