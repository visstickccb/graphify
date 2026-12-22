# Build machine, trial builds only: the app over a make-believe full screen game, in pictures (screen-*.png)
param([string]$Exe)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class U {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr h);
  [DllImport("gdi32.dll")] public static extern bool BitBlt(IntPtr to, int x, int y, int w, int h, IntPtr from, int sx, int sy, uint how);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, System.Text.StringBuilder s, int n);
}
"@
[U]::SetProcessDPIAware() | Out-Null
$none = [UIntPtr]::Zero
function Key($vk, $down) { [U]::keybd_event($vk, 0, $(if ($down) { 0 } else { 2 }), $none) }
function Shot($name) {
  $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $dc = $g.GetHdc()
  [U]::BitBlt($dc, 0, 0, $b.Width, $b.Height, [U]::GetDC([IntPtr]::Zero), 0, 0, 0x40CC0020) | Out-Null  # SRCCOPY | CAPTUREBLT: layered windows too
  $g.ReleaseHdc($dc)
  $bmp.Save("$pwd\screen-$name.png")
  $g.Dispose(); $bmp.Dispose()
}
$dir = "$env:APPDATA\VisxeurVision"
New-Item -ItemType Directory -Force $dir | Out-Null

# The very first start: the questions, answered with the mouse (one screen here: game, then day or night)
function Click($x, $y) { [U]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -Milliseconds 400; [U]::mouse_event(2, 0, 0, 0, $none); [U]::mouse_event(4, 0, 0, 0, $none); Start-Sleep -Milliseconds 1200 }
Remove-Item "$dir\VisxeurVision.settings" -ErrorAction SilentlyContinue
$app = Start-Process $Exe -PassThru
Start-Sleep 5
Shot "guide-1"
Click 140 300
Shot "guide-2"
Click 850 350
Start-Sleep 2
Shot "guide-3"
Key 0x1B $true; Key 0x1B $false  # Escape keeps the answers once they are all given
Start-Sleep 2
Shot "guide-4"
Start-Sleep 4  # the settings are written a few seconds after the last change
Stop-Process -Id $app.Id
Select-String -Path "$dir\VisxeurVision.settings" -Pattern 'name="(selected|vision|news)"' | ForEach-Object { "first start: " + $_.Line.Trim() } | Set-Content first-start-test.txt

'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vision" val="1"/><VALUE name="auto" val="1"/></PROPERTIES>' | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"
$app = Start-Process $Exe -PassThru
Start-Sleep 5
Shot "0-nouveautes"
Key 0x1B $true; Key 0x1B $false
Start-Sleep 1
Shot "1-appli"

$night = (Resolve-Path "visxeur-vision\native\assets\rust_nuit.jpg").Path
$day = (Resolve-Path "visxeur-vision\native\assets\rust_jour.jpg").Path
@"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
`$f = New-Object System.Windows.Forms.Form
`$f.FormBorderStyle = 'None'; `$f.WindowState = 'Maximized'; `$f.BackgroundImageLayout = 'Stretch'
`$f.BackgroundImage = [System.Drawing.Image]::FromFile('$day')
`$t = New-Object System.Windows.Forms.Timer; `$t.Interval = 6000
`$t.Add_Tick({ `$f.BackgroundImage = [System.Drawing.Image]::FromFile('$night'); `$t.Stop() }); `$t.Start()
`$f.Add_Shown({ `$f.Activate() })
[System.Windows.Forms.Application]::Run(`$f)
"@ | Set-Content -Encoding utf8 game.ps1
Key 0x12 $true  # Windows only lets a window come in front after a key
$game = Start-Process pwsh "-NoProfile -File game.ps1" -PassThru
Start-Sleep 3
Key 0x12 $false
Start-Sleep 2
$s = New-Object System.Text.StringBuilder 100
[U]::GetClassName([U]::GetForegroundWindow(), $s, 100) | Out-Null
"in front: $s" | Tee-Object -FilePath screens-test.txt
Shot "2-jeu-jour"
Start-Sleep 5
Shot "3-jeu-nuit"
Key 0x78 $true
Start-Sleep -Milliseconds 350
1..6 | ForEach-Object { [U]::mouse_event(1, 14, 0, 0, $none); Start-Sleep -Milliseconds 12 }  # to the right: "Vif"
Start-Sleep -Milliseconds 350
Shot "4-roue"
Key 0x78 $false
Start-Sleep -Milliseconds 700
Shot "5-bulle"
Start-Sleep 3
Shot "6-apres"
Get-Content "$dir\ecrans.txt" -ErrorAction SilentlyContinue | Add-Content screens-test.txt
Select-String -Path "$dir\VisxeurVision.settings" -Pattern 'name="(selected|wheel|hotkeys|vision)"' | ForEach-Object { $_.Line.Trim() } | Add-Content screens-test.txt
"cpu seconds of the app: $((Get-Process -Id $app.Id).CPU), memory MB: $([int]((Get-Process -Id $app.Id).WorkingSet64 / 1MB))" | Add-Content screens-test.txt
Get-Content screens-test.txt
Stop-Process -Id $game.Id, $app.Id -ErrorAction SilentlyContinue
