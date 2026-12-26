# Build machine, trial builds only: the app over a make-believe full screen game, in pictures (screen-*.png)
param([string]$Exe)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class U {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint vk, uint how);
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
function Key($vk, $down) { [U]::keybd_event($vk, [U]::MapVirtualKey($vk, 0), $(if ($down) { 0 } else { 2 }), $none) }  # with its scan code, as a real keyboard: letters are read from it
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
Shot "compte"  # no Discord account: nothing else can be reached
Key 0x1B $true; Key 0x1B $false
Start-Sleep 1
Click 60 300
Shot "compte-toujours"
Stop-Process -Id $app.Id
'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="build"/></PROPERTIES>' | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"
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

'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="build"/><VALUE name="news" val="1.6"/><VALUE name="vision" val="1"/><VALUE name="auto" val="1"/><VALUE name="clipOn" val="1"/><VALUE name="clipSeconds" val="15"/></PROPERTIES>' | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"
$app = Start-Process $Exe -PassThru
Start-Sleep 5
Shot "0-nouveautes"
Key 0x1B $true; Key 0x1B $false
Start-Sleep 1
Shot "1-appli"

$night = (Resolve-Path "visxeur-vision\native\assets\rust_nuit.jpg").Path
$day = (Resolve-Path "visxeur-vision\native\assets\rust_jour.jpg").Path
# A real program named like the game, so that it is recognised as on a player's PC (Windows PowerShell can build one, PowerShell 7 cannot)
@'
using System; using System.Drawing; using System.Windows.Forms;
class G { [STAThread] static void Main(string[] a) {
  var f = new Form { FormBorderStyle = FormBorderStyle.None, WindowState = FormWindowState.Maximized, BackgroundImageLayout = ImageLayout.Stretch, BackgroundImage = Image.FromFile(a[0]) };
  var t = new Timer { Interval = 6000 };
  t.Tick += delegate { f.BackgroundImage = Image.FromFile(a[1]); t.Stop(); }; t.Start();
  f.Shown += delegate { f.Activate(); };
  Application.Run(f); } }
'@ | Set-Content -Encoding utf8 game.cs
powershell -NoProfile -Command "Add-Type -Path game.cs -OutputAssembly RustClient.exe -OutputType WindowsApplication -ReferencedAssemblies System.Windows.Forms, System.Drawing"
Key 0x12 $true  # Windows only lets a window come in front after a key
$game = Start-Process "$pwd\RustClient.exe" "`"$day`" `"$night`"" -PassThru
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
"cpu seconds of the app: $((Get-Process -Id $app.Id).CPU), memory MB: $([int]((Get-Process -Id $app.Id).WorkingSet64 / 1MB))" | Add-Content screens-test.txt

# Two clips are kept (F8), the game is closed: their best-of comes by itself, with its card in the corner
$clips = "$([Environment]::GetFolderPath('MyVideos'))\VX Optic"
1..2 | ForEach-Object { Key 0x77 $true; Start-Sleep -Milliseconds 120; Key 0x77 $false; Start-Sleep 5 }
Stop-Process -Id $game.Id
$t = Get-Date
while (-not ($best = Get-ChildItem "$clips\Best-of*.mp4" -ErrorAction SilentlyContinue | Where-Object Length -gt 100kb) -and ((Get-Date) - $t).TotalSeconds -lt 60) { Start-Sleep 1 }
"after the game: $(@(Get-ChildItem "$clips\Clip*.mp4" -ErrorAction SilentlyContinue).Count) clips, best-of: $(if ($best) { "$($best.Name) $([int]($best.Length / 1kb)) kB in $([int]((Get-Date) - $t).TotalSeconds) s, ok" } else { "none, FAILED" })" | Add-Content screens-test.txt
Start-Sleep 5
Shot "7-carte"

# Then a copied picture gives its look
[System.Windows.Forms.Clipboard]::SetImage([System.Drawing.Image]::FromFile($night))
"clipboard has a picture: $([System.Windows.Forms.Clipboard]::ContainsImage())" | Add-Content screens-test.txt
Key 0x11 $true; Key 0x56 $true; Start-Sleep -Milliseconds 200; Key 0x56 $false; Key 0x11 $false  # held as a finger does: the app looks at Ctrl when it handles the V
Start-Sleep 3
Shot "8-look"
Start-Sleep 3  # the settings are written a few seconds after the last change
Select-String -Path "$dir\VisxeurVision.settings" -Pattern 'name="(selected|wheel|hotkeys|vision|met)"' | ForEach-Object { $_.Line.Trim() } | Add-Content screens-test.txt
Get-Content screens-test.txt
Stop-Process -Id $app.Id -ErrorAction SilentlyContinue

# "Terminal", with the real Consolas: its start, every page, the explanations and the themes
$area = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$w = [Math]::Min(1320, $area.Width); $h = [Math]::Min(840, $area.Height)
$left = $area.X + ($area.Width - $w) / 2; $top = $area.Y + ($area.Height - $h) / 2
New-Item -ItemType Directory -Force "$env:APPDATA\Visxeur" | Out-Null
"terminal" | Set-Content "$env:APPDATA\Visxeur\theme.txt"
$app = Start-Process $Exe -PassThru
Start-Sleep 1
Shot "t-depart"
Start-Sleep 4
$step = [Math]::Min(74, [Math]::Floor(($h - 154) / 11))
0..10 | ForEach-Object { Click ($left + 48) ($top + 72 + $_ * $step + 20); Shot "t-page$_" }
# "VX Live" open: its picture, live, in the page; gone under a panel
Click ($left + 48) ($top + 72 + 5 * $step + 20)
Click ($left + $w - 130) ($top + 95)
Start-Sleep 3
Shot "t-live"
Click ($left + $w - 598) ($top + 29)
Shot "t-live-aide"
Key 0x1B $true; Key 0x1B $false
Start-Sleep 1
Click ($left + $w - 130) ($top + 95)
Shot "t-live-ferme"
Click ($left + $w - 598) ($top + 29)
Shot "t-aide"
Key 0x1B $true; Key 0x1B $false
Click ($left + $w - 554) ($top + 29)
Shot "t-themes"
Stop-Process -Id $app.Id -ErrorAction SilentlyContinue
Remove-Item "$env:APPDATA\Visxeur\theme.txt"
