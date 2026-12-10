# SPDX-License-Identifier: GPL-3.0-or-later
# Prepares the game data from your own GOG copy of Lands of Lore: The Throne of Chaos (1993).
# GOG ships the CD as a disc image (GAME.DAT); ScummVM needs the plain files.
#   powershell -ExecutionPolicy Bypass -File setup-gog.ps1 [-GogDir <install dir>] [-Out <data dir>]
# Without -GogDir it looks in this script's folder, the folder above it, the
# GOG install recorded in the registry and the usual GOG folders, and asks if
# none of them has the game. Requires 7-Zip. No game files are part of this repository.
param(
    [string]$GogDir = "",
    [string]$Out = (Join-Path $PSScriptRoot "gamedata")
)
$ErrorActionPreference = 'Stop'
$DiscNames = "GAME.DAT", "GAME.GOG", "*.ISO"

# "Run with PowerShell" closes the window when the script ends: keep it open
# so the result or the error can be read.
function Wait-Close {
    if ([Environment]::UserInteractive -and -not $env:LOL_SETUP_NOPAUSE) {
        Write-Host ""
        Read-Host "Press Enter to close" | Out-Null
    }
}

function Find-Disc([string]$dir) {
    if (-not $dir -or -not (Test-Path -LiteralPath $dir -PathType Container)) { return $null }
    foreach ($n in $DiscNames) {
        $f = Get-ChildItem -LiteralPath $dir -Filter $n -File -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($f) { return $f.FullName }
    }
    return $null
}

function Get-GogDirs {
    $dirs = @($PSScriptRoot, (Split-Path $PSScriptRoot -Parent))
    foreach ($key in "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games", "HKLM:\SOFTWARE\GOG.com\Games") {
        Get-ChildItem $key -ErrorAction SilentlyContinue | ForEach-Object {
            $p = Get-ItemProperty $_.PSPath -ErrorAction SilentlyContinue
            if ($p.GAMENAME -like "*Lands of Lore*" -and $p.PATH) { $dirs += $p.PATH }
        }
    }
    foreach ($root in "${env:ProgramFiles(x86)}\GOG Galaxy\Games", "$env:ProgramFiles\GOG Galaxy\Games", "C:\GOG Games", "D:\GOG Games", "C:\Games", "D:\Games") {
        if (-not (Test-Path -LiteralPath $root -PathType Container)) { continue }
        Get-ChildItem -LiteralPath $root -Directory -Filter "Lands of Lore*" -ErrorAction SilentlyContinue |
            ForEach-Object { $dirs += $_.FullName }
    }
    return $dirs
}

function Select-Folder {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
        $dlg.Description = "Select your Lands of Lore install folder (the one with GAME.DAT)"
        if ($dlg.ShowDialog() -eq [System.Windows.Forms.DialogResult]::OK) { return $dlg.SelectedPath }
    } catch { }
    return $null
}

function Find-SevenZip {
    $c = @("$env:ProgramFiles\7-Zip\7z.exe", "${env:ProgramFiles(x86)}\7-Zip\7z.exe")
    foreach ($key in "HKLM:\SOFTWARE\7-Zip", "HKCU:\SOFTWARE\7-Zip", "HKLM:\SOFTWARE\WOW6432Node\7-Zip") {
        $p = (Get-ItemProperty $key -ErrorAction SilentlyContinue).Path
        if ($p) { $c += Join-Path $p "7z.exe" }
    }
    $cmd = Get-Command 7z.exe -ErrorAction SilentlyContinue
    if ($cmd) { $c += $cmd.Source }
    return $c | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
}

$tmp = $null
try {
    Write-Host "Lands of Lore widescreen: preparing the game data"
    Write-Host ""

    # Find the disc image.
    $disc = $null
    if ($GogDir) {
        $disc = Find-Disc $GogDir
        if (-not $disc) { throw "No GAME.DAT in '$GogDir'." }
    } else {
        foreach ($d in Get-GogDirs) {
            $disc = Find-Disc $d
            if ($disc) { break }
        }
        if (-not $disc) {
            Write-Host "Could not find your GOG install of Lands of Lore. Please select its folder."
            $picked = Select-Folder
            if ($picked) { $disc = Find-Disc $picked }
            if (-not $disc) {
                throw "No GAME.DAT found. Run this script again and select the folder of your GOG install " +
                      "(the one with GAME.DAT), or start play.bat with a folder that has the game's files."
            }
        }
    }
    $GogDir = Split-Path $disc -Parent
    Write-Host "Game found:  $GogDir"
    Write-Host "Disc image:  $(Split-Path $disc -Leaf)"

    $sevenZip = Find-SevenZip
    if (-not $sevenZip) {
        throw "7-Zip is needed to read GOG's disc image. Install it from https://www.7-zip.org and run this script again."
    }

    # Extract the disc image.
    $tmp = Join-Path $env:TEMP "lol-disc-$(Get-Random)"
    Write-Host "Extracting the disc image with 7-Zip..."
    # Windows PowerShell turns a native program's stderr into errors: collect it as text instead.
    $ErrorActionPreference = 'Continue'
    $log = & $sevenZip x -y "$disc" "-o$tmp" 2>&1 | ForEach-Object {
        if ($_ -is [System.Management.Automation.ErrorRecord]) { $_.Exception.Message } else { "$_" }
    } | Where-Object { $_ -and $_ -notmatch 'RemoteException' }
    $sevenZipExit = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($sevenZipExit -ne 0) {
        $log | Select-Object -Last 15 | ForEach-Object { Write-Host "  $_" }
        throw "7-Zip could not extract '$disc' (exit code $sevenZipExit). If you have an old 7-Zip, update it from https://www.7-zip.org."
    }
    $data = Get-ChildItem -LiteralPath $tmp -Recurse -Filter GENERAL.PAK -File | Select-Object -First 1
    if (-not $data) { throw "The disc image has no GENERAL.PAK: it does not look like the Lands of Lore CD." }

    # Copy the files ScummVM needs.
    try {
        New-Item -ItemType Directory -Force $Out | Out-Null
        Copy-Item (Join-Path $data.DirectoryName "*") $Out -Recurse -Force
        foreach ($pattern in "*.ADL", "VOC.PAK", "*.LM", "MAIN.EXE", "LANDS.CFG") {
            Get-ChildItem -LiteralPath $GogDir -Filter $pattern -File -ErrorAction SilentlyContinue |
                Copy-Item -Destination $Out -Force
        }
    } catch [System.UnauthorizedAccessException] {
        throw "Windows did not allow writing to '$Out'. Move the widescreen folder somewhere you can write to " +
              "(for example Documents) and run this script again."
    }
    if (-not (Test-Path (Join-Path $Out "GENERAL.PAK"))) { throw "Copying the game files to '$Out' failed." }

    Write-Host ""
    Write-Host "Game data ready in $Out"
    Write-Host "Now run play.bat."
    $code = 0
} catch {
    Write-Host ""
    Write-Host "SETUP FAILED: $($_.Exception.Message)" -ForegroundColor Red
    $code = 1
} finally {
    if ($tmp -and (Test-Path -LiteralPath $tmp)) { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
}
Wait-Close
exit $code
