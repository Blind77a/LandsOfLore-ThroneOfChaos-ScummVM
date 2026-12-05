# SPDX-License-Identifier: GPL-3.0-or-later
# Test driver for the modded ScummVM build.
# Usage: drive.ps1 -Steps "wait 8; key ESC; wait 2; shot title; click 100 150; ..."
#   wait <sec> | key <SendKeys code> | combo <hex VK...> (e.g. combo 12 31 = Alt+1) | click <gameX> <gameY> | shot <name> | quit
# Coordinates are in game pixels (428x200 surface); they are mapped to the window's client area.
param(
    [string]$Steps,
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build-lol\svm\out\scummvm.exe"),
    [string]$Data = (Join-Path $PSScriptRoot "..\gamedata"),
    [string]$Target = "lol",
    [string]$Extra = "",
    [int]$GameW = 428,
    [int]$GameH = 200
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot "..\test"
New-Item -ItemType Directory -Force "$root\saves", "$root\shots" | Out-Null

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class W {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct PT { public int X, Y; }
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref PT p);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(int f, int x, int y, int d, int e);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, int flags, int extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  public static void Combo(byte[] vks) {
    foreach (var v in vks) { keybd_event(v, (byte)MapVirtualKey(v, 0), 0, 0); System.Threading.Thread.Sleep(40); }
    System.Threading.Thread.Sleep(80);
    for (int i = vks.Length - 1; i >= 0; i--) { keybd_event(vks[i], (byte)MapVirtualKey(vks[i], 0), 2, 0); System.Threading.Thread.Sleep(40); }
  }
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, System.Text.StringBuilder sb, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  public static IntPtr FindSdl(uint pid) {
    IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p != pid || !IsWindowVisible(h)) return true;
      var sb = new System.Text.StringBuilder(256); GetClassName(h, sb, 256);
      if (sb.ToString() == "SDL_app") { found = h; return false; }
      return true; }, IntPtr.Zero);
    return found;
  }
}
"@

[W]::SetProcessDPIAware() | Out-Null
$cfg = "$root\scummvm-test.ini"
$args = "--config=`"$cfg`" --path=`"$Data`" --savepath=`"$root\saves`" " +
        "--no-fullscreen --music-volume=0 --sfx-volume=0 --speech-volume=0 --gfx-mode=opengl --stretch-mode=fit " +
        "--aspect-ratio --language=en $Extra kyra:$Target"
$p = Start-Process -FilePath $Exe -ArgumentList $args -PassThru -RedirectStandardOutput "$root\stdout.txt" -RedirectStandardError "$root\stderr.txt"

function Get-Hwnd { return [W]::FindSdl([uint32]$p.Id) }
function Get-Client {
    $h = Get-Hwnd
    $r = New-Object W+RECT; [W]::GetClientRect($h, [ref]$r) | Out-Null
    $pt = New-Object W+PT; [W]::ClientToScreen($h, [ref]$pt) | Out-Null
    return @{ X = $pt.X; Y = $pt.Y; W = $r.R; H = $r.B }
}
# Map game pixel -> screen pixel, assuming the image is letterboxed with aspect kept (game pixels 1.2 tall).
function Map-Point($gx, $gy) {
    $c = Get-Client
    $imgW = $GameW; $imgH = $GameH * 1.2
    $s = [Math]::Min($c.W / $imgW, $c.H / $imgH)
    $ox = ($c.W - $imgW * $s) / 2; $oy = ($c.H - $imgH * $s) / 2
    return @{ X = [int]($c.X + $ox + ($gx + 0.5) * $s); Y = [int]($c.Y + $oy + ($gy + 0.5) * 1.2 * $s) }
}

foreach ($raw in ($Steps -split ';')) {
    $s = $raw.Trim(); if (-not $s) { continue }
    $a = $s -split '\s+'
    if ($p.HasExited) { Write-Output "process exited (code $($p.ExitCode))"; break }
    switch ($a[0]) {
        'wait'  { Start-Sleep -Milliseconds ([int]([double]$a[1] * 1000)) }
        'key'   { [W]::SetForegroundWindow((Get-Hwnd)) | Out-Null; Start-Sleep -Milliseconds 150
                  [System.Windows.Forms.SendKeys]::SendWait(($a[1..($a.Count-1)] -join ' ')) }
        'click' { [W]::SetForegroundWindow((Get-Hwnd)) | Out-Null
                  $m = Map-Point ([int]$a[1]) ([int]$a[2]); [W]::SetCursorPos($m.X, $m.Y) | Out-Null
                  Start-Sleep -Milliseconds 200; [W]::mouse_event(2,0,0,0,0); Start-Sleep -Milliseconds 120; [W]::mouse_event(4,0,0,0,0) }
        'rclick'{ [W]::SetForegroundWindow((Get-Hwnd)) | Out-Null
                  $m = Map-Point ([int]$a[1]) ([int]$a[2]); [W]::SetCursorPos($m.X, $m.Y) | Out-Null
                  Start-Sleep -Milliseconds 200; [W]::mouse_event(8,0,0,0,0); Start-Sleep -Milliseconds 120; [W]::mouse_event(16,0,0,0,0) }
        'shot'  { [W]::SetForegroundWindow((Get-Hwnd)) | Out-Null; Start-Sleep -Milliseconds 200
                  $c = Get-Client
                  $bmp = New-Object System.Drawing.Bitmap $c.W, $c.H
                  $g = [System.Drawing.Graphics]::FromImage($bmp)
                  $g.CopyFromScreen($c.X, $c.Y, 0, 0, $bmp.Size)
                  $bmp.Save("$root\shots\$($a[1]).png", [System.Drawing.Imaging.ImageFormat]::Png)
                  $g.Dispose(); $bmp.Dispose(); Write-Output "shot $($a[1]) ($($c.W)x$($c.H))" }
        'combo' { [W]::SetForegroundWindow((Get-Hwnd)) | Out-Null; Start-Sleep -Milliseconds 150
                  [W]::Combo([byte[]]($a[1..($a.Count-1)] | ForEach-Object { [Convert]::ToByte($_, 16) })) }
        'quit'  { if (-not $p.HasExited) { $p.Kill() } }
    }
}
if (-not $p.HasExited -and $Steps -notmatch 'keep') { $p.Kill() }
Write-Output "done"
