# The FRG Hub window's title bar as Windows draws it (its icon and title), and the icon Windows reads from the exe
# (the one the taskbar and the Start menu show). PrintWindow asks the window to draw itself into a bitmap, so only the
# window's own pixels are captured, never another window that lies over it; then only the title bar strip is kept.
#   powershell -File window-shot.ps1 -ProcessId <frg-hub pid> -Out <png> -Exe <frg-hub.exe> -IconOut <png>
# With -Full the whole window is kept (a screen copy, not a repaint forced by the debugging port), and -Probe "x,y;x,y"
# prints the colour at those points of the window as #rrggbb.
param([int]$ProcessId, [string]$Out, [string]$Exe, [string]$IconOut, [switch]$Full, [string]$Probe)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class W {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
}
"@
[W]::SetProcessDPIAware() | Out-Null
$p = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
if (-not $p -or $p.MainWindowHandle -eq 0) { Write-Output "no window for process $ProcessId"; exit 1 }
$h = $p.MainWindowHandle
$r = New-Object W+RECT
[W]::GetWindowRect($h, [ref]$r) | Out-Null
$ww = $r.R - $r.L; $wh = $r.B - $r.T
$whole = New-Object System.Drawing.Bitmap $ww, $wh
$g = [System.Drawing.Graphics]::FromImage($whole)
$dc = $g.GetHdc()
$ok = [W]::PrintWindow($h, $dc, 2)          # 2: PW_RENDERFULLCONTENT, the whole window with its frame
$g.ReleaseHdc($dc); $g.Dispose()
if ($Full) {
  $whole.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
  Write-Output "window: PrintWindow $ok, ${ww}x$wh"
  if ($Probe) {
    foreach ($pt in $Probe.Split(';')) {
      $xy = $pt.Split(','); $c = $whole.GetPixel([int]$xy[0], [int]$xy[1])
      Write-Output ("probe {0},{1} #{2:x2}{3:x2}{4:x2}" -f $xy[0], $xy[1], $c.R, $c.G, $c.B)
    }
  }
  exit 0
}
$w = [Math]::Min(520, $ww); $strip = 56
$bmp = $whole.Clone((New-Object System.Drawing.Rectangle 0, 0, $w, $strip), $whole.PixelFormat)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
Write-Output "title bar: PrintWindow $ok, window ${ww}x$wh, kept ${w}x$strip"
$ico = [System.Drawing.Icon]::ExtractAssociatedIcon($Exe)
$ico.ToBitmap().Save($IconOut, [System.Drawing.Imaging.ImageFormat]::Png)
Write-Output "exe icon: $($ico.Width)x$($ico.Height)"
