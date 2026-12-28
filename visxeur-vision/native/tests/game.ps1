# Build machine, trial builds only: a whole game with VX Optic. The screen is really recorded (with Windows' own encoder: no graphics card
# here), a clip is kept twice, the replay is laid over the game, then the game is closed and its best-of comes by itself
param([string]$Exe)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms, UIAutomationClient, UIAutomationTypes
Add-Type -ReferencedAssemblies System.Drawing.Primitives @"
using System; using System.Text; using System.Drawing; using System.Runtime.InteropServices;
public static class V {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint vk, uint how);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  delegate bool Each(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr p);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [StructLayout(LayoutKind.Sequential)] struct R { public int l, t, r, b; }
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  public static Rectangle Replay() {  // the bubbles are small: the replay is the large one
    var found = Rectangle.Empty;
    EnumWindows((h, p) => { var s = new StringBuilder(99); GetClassName(h, s, 99); R r;
      if (s.ToString() == "VisxeurOverlay" && IsWindowVisible(h) && GetWindowRect(h, out r) && r.r - r.l > 300 && r.b - r.t > 150) found = Rectangle.FromLTRB(r.l, r.t, r.r, r.b);
      return true; }, IntPtr.Zero);
    return found; }
}
"@
[V]::SetProcessDPIAware() | Out-Null
trap { $app, $game | Where-Object { $_ } | Stop-Process -ErrorAction SilentlyContinue; break }  # an app left open makes every later step fail
$none = [UIntPtr]::Zero
function Look($r) {  # what the screen shows there: how many colours, and a number for the picture
  $b = New-Object System.Drawing.Bitmap $r.Width, $r.Height; $g = [System.Drawing.Graphics]::FromImage($b)
  $g.CopyFromScreen($r.Location, [System.Drawing.Point]::Empty, $r.Size); $g.Dispose()
  $c = for ($y = 8; $y -lt $b.Height; $y += 24) { for ($x = 8; $x -lt $b.Width; $x += 24) { $b.GetPixel($x, $y).ToArgb() } }; $b.Dispose()
  @($c | Select-Object -Unique).Count; ($c -join ',').GetHashCode() }
function Key($vk) { [V]::keybd_event($vk, [V]::MapVirtualKey($vk, 0), 0, $none); Start-Sleep -Milliseconds 120; [V]::keybd_event($vk, [V]::MapVirtualKey($vk, 0), 2, $none) }
function Until($seconds, $what) { $w = [Diagnostics.Stopwatch]::StartNew(); while (-not (& $what)) { if ($w.Elapsed.TotalSeconds -gt $seconds) { return -1 }; Start-Sleep -Milliseconds 15 }; [int]$w.ElapsedMilliseconds }
$dir = "$env:APPDATA\VisxeurVision"; $clips = "$([Environment]::GetFolderPath('MyVideos'))\VX Optic"; $left = { @(Get-ChildItem "$env:TEMP\temp_*.mp4" -ErrorAction SilentlyContinue).Count }
Remove-Item "$clips\*.mp4" -ErrorAction SilentlyContinue
$version = (Select-String -Path visxeur-vision\native\MainComponent.h -Pattern 'kNews = "([^"]+)"').Matches[0].Groups[1].Value
"<?xml version=`"1.0`" encoding=`"UTF-8`"?><PROPERTIES><VALUE name=`"vxToken`" val=`"build`"/><VALUE name=`"news`" val=`"$version`"/><VALUE name=`"selected`" val=`"Vif`"/><VALUE name=`"clipOn`" val=`"1`"/><VALUE name=`"clipSeconds`" val=`"15`"/><VALUE name=`"clipHeight`" val=`"720`"/><VALUE name=`"clipFps`" val=`"30`"/></PROPERTIES>" | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"

# The game: colours that change and a bar that crosses, thirty times a second
# It paints 13 colours (the background and 12 bars): a replay that shows at least as many shows the game
New-Item -ItemType Directory -Force partie | Out-Null
@'
using System; using System.Drawing; using System.Windows.Forms;
class G : Form { [STAThread] static void Main() { Application.Run(new G()); }
  int n; G() { FormBorderStyle = FormBorderStyle.None; WindowState = FormWindowState.Maximized; DoubleBuffered = true;
    var t = new Timer { Interval = 33 }; t.Tick += delegate { ++n; Invalidate(); }; t.Start(); Shown += delegate { Activate(); }; }
  protected override void OnPaint(PaintEventArgs e) { var g = e.Graphics; g.Clear(Color.FromArgb(40 + n * 3 % 160, 90, 200 - n * 2 % 150));
    for (int i = 0; i < 12; ++i) using (var b = new SolidBrush(Color.FromArgb(i * 20, 255 - i * 20, 60 + i * 9))) g.FillRectangle(b, (i * Width / 12 + n * 9) % Width, 0, Width / 24, Height); } }
'@ | Set-Content -Encoding utf8 partie.cs
powershell -NoProfile -Command "Add-Type -Path partie.cs -OutputAssembly partie\RustClient.exe -OutputType WindowsApplication -ReferencedAssemblies System.Windows.Forms, System.Drawing"

$env:VXOPTIC_SOFT_VIDEO = "1"
$app = Start-Process $Exe -PassThru; Start-Sleep 6; $app.Refresh()
$area = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$w = [Math]::Min(1320, $area.Width); $h = [Math]::Min(840, $area.Height); $step = [Math]::Min(74, [Math]::Floor(($h - 154) / 11))
[V]::SetCursorPos($area.X + ($area.Width - $w) / 2 + 48, $area.Y + ($area.Height - $h) / 2 + 72 + 4 * $step + 20) | Out-Null; Start-Sleep -Milliseconds 300
[V]::mouse_event(2, 0, 0, 0, $none); [V]::mouse_event(4, 0, 0, 0, $none); Start-Sleep 1
[V]::keybd_event(0x12, 0, 0, $none)  # Windows only lets a window come in front after a key
$game = Start-Process "$pwd\partie\RustClient.exe" -PassThru; Start-Sleep 2; [V]::keybd_event(0x12, 0, 2, $none); Start-Sleep 14
$said = @([Windows.Automation.AutomationElement]::FromHandle($app.MainWindowHandle).FindAll([Windows.Automation.TreeScope]::Descendants, [Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current.Name } | Where-Object { $_ -match ' Mo | MB|puce|chip|cran|screen|ncod' -and $_.Length -gt 24 }) -join ' | '
"clips page: $($said -replace '\s+', ' ')" | Tee-Object game-test.txt
$bad = 0

1..2 | ForEach-Object {
  $app.Refresh(); $cpu = $app.TotalProcessorTime.TotalMilliseconds; Start-Sleep 3; $app.Refresh(); $before = ($app.TotalProcessorTime.TotalMilliseconds - $cpu) / 30
  Key 0x7A
  $came = Until 12 { -not [V]::Replay().IsEmpty }
  $r = [V]::Replay(); $app.Refresh(); $cpu = $app.TotalProcessorTime.TotalMilliseconds; $since = [Diagnostics.Stopwatch]::StartNew()
  $looks = @(); $each = @(); $colours = 0; $x = 0
  if ($came -ge 0) { 1..4 | ForEach-Object { Start-Sleep -Milliseconds 400; $c, $x = Look $r; $looks += $x; $each += $c; $colours = [Math]::Max($colours, $c) } }
  $app.Refresh(); $during = ($app.TotalProcessorTime.TotalMilliseconds - $cpu) / [Math]::Max(1, $since.ElapsedMilliseconds) * 100
  if ($_ -eq 2) { Key 0x7A }
  $gone = Until 20 { [V]::Replay().IsEmpty }; Start-Sleep 1
  $ok = $came -ge 0 -and $gone -ge 0 -and @($looks | Select-Object -Unique).Count -ge 3 -and $colours -ge 13 -and (& $left) -eq 0 -and ($_ -eq 1 -or $gone -lt 1500)
  if (-not $ok) { $bad++ }
  "killcam $_`: there after $came ms, $($r.Width) x $($r.Height), $(@($looks | Select-Object -Unique).Count) pictures out of 4, $($each -join '/') colours, cpu $([int]$before) % then $([int]$during) % of a core, gone $gone ms later$(if ($_ -eq 2) { ' (closed with the key)' }), files left: $(& $left), $(if ($ok) { 'ok' } else { 'FAILED' })" | Tee-Object -Append game-test.txt
}
1..2 | ForEach-Object { Key 0x77; Start-Sleep 6 }
Stop-Process -Id $game.Id
$t = Get-Date
$took = Until 90 { Get-ChildItem "$clips\Best-of*.mp4" -ErrorAction SilentlyContinue | Where-Object Length -gt 100kb }
Start-Sleep 3
$best = Get-ChildItem "$clips\Best-of*.mp4" -ErrorAction SilentlyContinue | Select-Object -First 1
if ($took -lt 0) { $bad++ }
"after the game: $(@(Get-ChildItem "$clips\Clip*.mp4" -ErrorAction SilentlyContinue).Count) clips, best-of: $(if ($took -ge 0) { "$($best.Name) $([int]($best.Length / 1kb)) kB in $([int]($took / 1000)) s, ok" } else { "none, FAILED" })" | Tee-Object -Append game-test.txt
Stop-Process -Id $app.Id -ErrorAction SilentlyContinue
Remove-Item Env:VXOPTIC_SOFT_VIDEO
Remove-Item "$clips\*.mp4" -ErrorAction SilentlyContinue
if ($bad) { exit 1 }
