# SPDX-License-Identifier: GPL-3.0-or-later
# Prepares the game data from your own GOG copy of Lands of Lore: The Throne of Chaos (1993).
# GOG ships the CD as a disc image (GAME.DAT); ScummVM needs the plain files.
#   powershell -ExecutionPolicy Bypass -File setup-gog.ps1 [-GogDir <install dir>] [-Out <data dir>]
# Requires 7-Zip. No game files are part of this repository.
param(
    [string]$GogDir = "C:\Program Files (x86)\GOG Galaxy\Games\Lands Of Lore",
    [string]$Out = (Join-Path $PSScriptRoot "gamedata")
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path "$GogDir\GAME.DAT")) {
    $alt = "C:\Program Files\GOG Galaxy\Games\Lands Of Lore"
    if (Test-Path "$alt\GAME.DAT") { $GogDir = $alt } else { throw "GAME.DAT not found in '$GogDir'. Pass -GogDir." }
}
$sevenZip = @("$env:ProgramFiles\7-Zip\7z.exe", "${env:ProgramFiles(x86)}\7-Zip\7z.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $sevenZip) { throw "7-Zip not found." }

$tmp = Join-Path $env:TEMP "lol-disc-$(Get-Random)"
& $sevenZip x -y "$GogDir\GAME.DAT" "-o$tmp" | Out-Null
New-Item -ItemType Directory -Force $Out | Out-Null
Copy-Item "$tmp\DATA\*" $Out -Recurse -Force
Remove-Item $tmp -Recurse -Force
foreach ($pattern in "*.ADL", "VOC.PAK", "*.LM", "MAIN.EXE", "LANDS.CFG") {
    Copy-Item (Join-Path $GogDir $pattern) $Out -Force
}
Write-Output "Game data ready in $Out"
