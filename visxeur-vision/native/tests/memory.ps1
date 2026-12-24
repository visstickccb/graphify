# Build machine, trial builds only: how much memory the app takes, added to memory-test.txt
param([string]$Exe, [string]$Name)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class M {
  public struct R { public int l, t, r, b; }
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, uint data, UIntPtr extra);
}
"@
[M]::SetProcessDPIAware() | Out-Null
function Say($what) {
  $p = Get-Process -Id $app.Id
  # What the Task Manager shows
  $own = (Get-CimInstance Win32_PerfRawData_PerfProc_Process -Filter "IDProcess=$($app.Id)").WorkingSetPrivate / 1MB
  $d3d = ($p.Modules | Where-Object ModuleName -match "warp|^d3d11|^d2d1" | ForEach-Object ModuleName) -join " "
  "{0,-14} {1,-22} task manager {2,6:N1} MB   working set {3,6:N1} MB   private {4,6:N1} MB   window {5}   threads {6}   {7}" -f $Name, $what, $own, ($p.WorkingSet64 / 1MB), ($p.PrivateMemorySize64 / 1MB), ($p.MainWindowHandle -ne 0), $p.Threads.Count, $d3d | Add-Content memory-test.txt
}
function Shot($file) {
  $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen(0, 0, 0, 0, $bmp.Size)
  $bmp.Save("$pwd\$file.png")
  $g.Dispose(); $bmp.Dispose()
}
$dir = "$env:APPDATA\VisxeurVision"
New-Item -ItemType Directory -Force $dir | Out-Null
'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="build"/><VALUE name="news" val="1.9"/><VALUE name="vision" val="1"/></PROPERTIES>' | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"
$app = Start-Process $Exe -PassThru
Start-Sleep 8
Say "open"
$r = New-Object M+R
[M]::GetWindowRect((Get-Process -Id $app.Id).MainWindowHandle, [ref]$r) | Out-Null
[M]::SetCursorPos($r.r - 23, $r.t + 17) | Out-Null  # the red cross
Start-Sleep -Milliseconds 300
[M]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); [M]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero)
Start-Sleep 2
Say "closed, 2 s"
Start-Sleep 15
Say "closed, 17 s"
Start-Process $Exe | Out-Null  # a second start brings the window back
Start-Sleep 5
Say "open again"
Shot "memory-$Name-open-again"
Stop-Process -Id $app.Id
Start-Sleep 1
$app = Start-Process $Exe "--minimized" -PassThru
Start-Sleep 12
Say "started in the tray"
Start-Process $Exe | Out-Null
Start-Sleep 5
Say "then opened"
Shot "memory-$Name-opened"
Stop-Process -Id $app.Id
