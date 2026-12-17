@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Runs setup-gog.ps1 (copies the game files from your GOG install).
rem Use this instead of "Run with PowerShell": that one closes at once when the
rem folder path has an apostrophe or scripts are restricted.
setlocal
set "LOL_SETUP_NOPAUSE=1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup-gog.ps1" %*
set "CODE=%errorlevel%"
echo.
pause
exit /b %CODE%
