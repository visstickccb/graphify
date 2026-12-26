# Build machine, trial builds only: Counter-Strike 2 tells a round to VX Optic, the way the real game does (Game State Integration).
# The screen is really recorded (Windows' own encoder: no graphics card here): three kills keep a clip, the death opens the replay, the next round closes it
param([string]$Exe)
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public static class O {
  delegate bool Each(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr p);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [StructLayout(LayoutKind.Sequential)] struct R { public int l, t, r, b; }
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  public static bool Replay() {  // the bubbles are small: the replay is the large one
    bool found = false;
    EnumWindows((h, p) => { var s = new StringBuilder(99); GetClassName(h, s, 99); R r;
      if (s.ToString() == "VisxeurOverlay" && IsWindowVisible(h) && GetWindowRect(h, out r) && r.r - r.l > 300 && r.b - r.t > 150) found = true;
      return true; }, IntPtr.Zero);
    return found; }
}
"@
function Until($seconds, $what) { $w = [Diagnostics.Stopwatch]::StartNew(); while (-not (& $what)) { if ($w.Elapsed.TotalSeconds -gt $seconds) { return -1 }; Start-Sleep -Milliseconds 25 }; [int]$w.ElapsedMilliseconds }
$dir = "$env:APPDATA\VisxeurVision"; $clips = "$([Environment]::GetFolderPath('MyVideos'))\VX Optic"
Remove-Item "$clips\CS2*.mp4" -ErrorAction SilentlyContinue
$version = (Select-String -Path visxeur-vision\native\MainComponent.h -Pattern 'kNews = "([^"]+)"').Matches[0].Groups[1].Value
"<?xml version=`"1.0`" encoding=`"UTF-8`"?><PROPERTIES><VALUE name=`"vxToken`" val=`"build`"/><VALUE name=`"news`" val=`"$version`"/><VALUE name=`"clipOn`" val=`"1`"/><VALUE name=`"clipGameOnly`" val=`"0`"/><VALUE name=`"clipSeconds`" val=`"15`"/><VALUE name=`"clipHeight`" val=`"720`"/><VALUE name=`"clipFps`" val=`"30`"/><VALUE name=`"cs2Clip`" val=`"1`"/><VALUE name=`"cs2Killcam`" val=`"1`"/></PROPERTIES>" | Set-Content -Encoding utf8 "$dir\VisxeurVision.settings"
$cfg = "$pwd\steam\steamapps\common\Counter-Strike Global Offensive\game\csgo\cfg"
New-Item -ItemType Directory -Force $cfg | Out-Null
New-Item 'HKCU:\Software\Valve\Steam' -Force | Out-Null; Set-ItemProperty 'HKCU:\Software\Valve\Steam' SteamPath ("$pwd\steam" -replace '\\', '/')

$env:VXOPTIC_SOFT_VIDEO = "1"
$app = Start-Process $Exe -PassThru
$file = "$cfg\gamestate_integration_vxoptic.cfg"
$wrote = Until 30 { Test-Path $file }; Start-Sleep 14
# What the Clips page says of the recording
$app.Refresh(); $ui = [Windows.Automation.AutomationElement]; $all = { @($ui::FromHandle($app.MainWindowHandle).FindAll([Windows.Automation.TreeScope]::Descendants, [Windows.Automation.Condition]::TrueCondition)) }
$tab = & $all | Where-Object { $_.Current.Name -eq 'Clips' } | Select-Object -First 1
foreach ($way in [Windows.Automation.InvokePattern], [Windows.Automation.SelectionItemPattern], [Windows.Automation.TogglePattern]) { $p = $null; if ($tab -and $tab.TryGetCurrentPattern($way::Pattern, [ref]$p)) { if ($way -eq [Windows.Automation.InvokePattern]) { $p.Invoke() } elseif ($way -eq [Windows.Automation.TogglePattern]) { $p.Toggle() } else { $p.Select() }; break } }
Start-Sleep 2; "cs2, clips page: $((& $all | ForEach-Object { $_.Current.Name } | Where-Object { $_.Length -gt 18 }) -join ' | ')"
$text = "$(Get-Content -Raw $file -ErrorAction SilentlyContinue)"
$uri = [regex]::Match($text, '"uri"\s+"([^"]+)"').Groups[1].Value; $key = [regex]::Match($text, '"token"\s+"([^"]+)"').Groups[1].Value
function Say($health, $kills, $who = '1', $token = $key) {
  $body = @{ provider = @{ name = 'Counter-Strike: Global Offensive'; appid = 730; steamid = '1' }; map = @{ mode = 'competitive'; name = 'de_dust2'; phase = 'live' }
             player = @{ steamid = $who; activity = 'playing'; state = @{ health = $health; round_kills = $kills } }; auth = @{ token = $token } } | ConvertTo-Json -Depth 5
  try { (Invoke-WebRequest $uri -Method Post -Body $body -ContentType 'application/json' -TimeoutSec 3 -UseBasicParsing).StatusCode } catch { "none ($($_.Exception.Message))" } }
$answer = Say 100 0
Say 100 9 '1' 'wrong' | Out-Null
try { Invoke-WebRequest $uri -Method Post -Body ('[' * 60000) -TimeoutSec 3 -UseBasicParsing | Out-Null } catch {}  # what any web page could send: it closed the app once
$app.Refresh(); $cpu = $app.TotalProcessorTime.TotalMilliseconds; $w = [Diagnostics.Stopwatch]::StartNew(); 1..60 | ForEach-Object { Say (100 - $_ % 5) 0 | Out-Null }
$each = [Math]::Round($w.ElapsedMilliseconds / 60, 1); $app.Refresh(); $cost = [Math]::Round(($app.TotalProcessorTime.TotalMilliseconds - $cpu) / 60, 1)
1..3 | ForEach-Object { Say 100 $_ | Out-Null; Start-Sleep -Milliseconds 400 }
$kept = Until 25 { Get-ChildItem "$clips\CS2 3 kills*.mp4" -ErrorAction SilentlyContinue | Where-Object Length -gt 50kb }
Say 0 3 | Out-Null
$came = Until 15 { [O]::Replay() }; Start-Sleep 1
Say 100 0 '2' | Out-Null; $stays = [O]::Replay()   # watching a friend: it goes on
Say 100 0 | Out-Null; $gone = Until 4 { -not [O]::Replay() }
Stop-Process -Id $app.Id -ErrorAction SilentlyContinue
$names = @(Get-ChildItem "$clips\CS2*.mp4" -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Name) $([int]($_.Length / 1kb)) kB" }) -join ', '
$ok = $wrote -ge 0 -and $answer -eq 200 -and $kept -ge 0 -and $came -ge 0 -and $stays -and $gone -ge 0 -and $names -notmatch 'Ace|9 kills'
"cs2: file after $wrote ms, $uri answers $answer in $each ms ($cost ms of processor each), 3 kills kept after $kept ms ($names), death: replay after $came ms, stays while dead $stays, next round: gone after $gone ms, $(if ($ok) { 'ok' } else { 'FAILED' })" | Tee-Object cs2-test.txt
Remove-Item Env:VXOPTIC_SOFT_VIDEO; Remove-Item 'HKCU:\Software\Valve\Steam' -Recurse; Remove-Item "$clips\CS2*.mp4" -ErrorAction SilentlyContinue
if (-not $ok) { exit 1 }
