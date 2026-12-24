# Temporary: the real app with the real Equalizer APO, called at the end of tests\windows.ps1
"=== with the real engine"
foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone\NonPackaged') {
  New-Item $k -Force -ErrorAction SilentlyContinue | Out-Null; Set-ItemProperty $k Value Allow
}
Remove-Item HKLM:\SOFTWARE\EqualizerAPO -Recurse -Force -ErrorAction SilentlyContinue
cl /nologo /O2 /EHsc /std:c++17 essai-son\mesure.cpp /Fe:mesure.exe | Out-String; .\mesure.exe names; reg query 'HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render' /s /f 'FxProperties' /k | Select-Object -First 6
"--- before"; .\mesure.exe gain
choco install equalizerapo -y --no-progress 2>&1 | Select-String 'successful|error'
$dirApo = (Get-ItemProperty 'HKLM:\SOFTWARE\EqualizerAPO').InstallPath; $cfg = (Get-ItemProperty 'HKLM:\SOFTWARE\EqualizerAPO').ConfigPath

Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
function Photo($name) {
  $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $img = New-Object Drawing.Bitmap $b.Width, $b.Height
  [Drawing.Graphics]::FromImage($img).CopyFromScreen(0, 0, 0, 0, $img.Size); $m = New-Object IO.MemoryStream
  $enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $p = New-Object Drawing.Imaging.EncoderParameters 1
  $p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 40L; $img.Save($m, $enc, $p)
  $t = [Convert]::ToBase64String($m.ToArray()); "PHOTO $name $($t.Length)"; for ($i = 0; $i -lt $t.Length; $i += 3000) { "P64:" + $t.Substring($i, [Math]::Min(3000, $t.Length - $i)) }; "PHOTO END"
}
$all = [Windows.Automation.Condition]::TrueCondition; $root = [Windows.Automation.AutomationElement]::RootElement
function Windows($id) { $root.FindAll('Children', (New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::ProcessIdProperty), $id)) }
function Tree($id) {
  foreach ($w in (Windows $id)) { "window: $($w.Current.Name) $($w.Current.ClassName)"
    foreach ($x in $w.FindAll('Descendants', $all)) { $r = $x.Current.BoundingRectangle; "  $($x.Current.ControlType.ProgrammaticName -replace 'ControlType.','') '$($x.Current.Name)' [$($r.X),$($r.Y) $($r.Width)x$($r.Height)] $(($x.GetSupportedPatterns() | ForEach-Object { $_.ProgrammaticName -replace 'PatternIdentifiers.Pattern','' }) -join ',')" } }
}
Add-Type 'using System;using System.Runtime.InteropServices;public class M{[DllImport("user32.dll")]static extern bool SetCursorPos(int x,int y);[DllImport("user32.dll")]static extern void mouse_event(uint f,int x,int y,uint d,UIntPtr e);public static void Click(double x,double y){SetCursorPos((int)x,(int)y);System.Threading.Thread.Sleep(150);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(300);}}'
$t = Start-Process "$dirApo\DeviceSelector.exe" -WorkingDirectory $dirApo -PassThru; Start-Sleep 4
"--- tree"; Tree $t.Id; Photo 'devices'
Add-Type 'using System;using System.Runtime.InteropServices;public class F{[DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr h);[DllImport("user32.dll")]static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);public static void Tap(byte k){keybd_event(k,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(60);keybd_event(k,0,2,UIntPtr.Zero);System.Threading.Thread.Sleep(300);}}'
function Find($pattern, $kind) { foreach ($w in (Windows $t.Id)) { foreach ($x in $w.FindAll('Descendants', $all)) { if ($x.Current.Name -match $pattern -and $x.Current.ControlType.ProgrammaticName -match $kind) { return $x } } } }
function Ticked($x) { $x.GetCurrentPattern([Windows.Automation.TogglePattern]::Pattern).Current.ToggleState }
[F]::SetForegroundWindow($t.MainWindowHandle) | Out-Null; Start-Sleep -Milliseconds 500
function Here { $e = [Windows.Automation.AutomationElement]::FocusedElement; "$($e.Current.ControlType.ProgrammaticName -replace 'ControlType.','') '$($e.Current.Name)'" }
for ($i = 0; $i -lt 8 -and (Here) -notmatch '^Tree'; $i++) { [F]::Tap(0x09); "tab: $(Here)" }
[F]::Tap(0x24); "home: $(Here)"
for ($i = 0; $i -lt 8; $i++) {
  [F]::Tap(0x28); $h = Here
  if ($h -match 'CABLE (Input|Output)') { [F]::Tap(0x20) }
  "down: $h, input $(Ticked (Find '^CABLE Input$' 'TreeItem')), output $(Ticked (Find '^CABLE Output$' 'TreeItem'))"
}
Photo 'ticked'
for ($i = 0; $i -lt 8 -and (Here) -notmatch "'OK'"; $i++) { [F]::Tap(0x09); "tab: $(Here)" }
[F]::Tap(0x20); Start-Sleep 2
if (-not $t.HasExited) { "still there"; Tree $t.Id; Photo 'after'; [F]::Tap(0x0D); Start-Sleep 1; "gone now: $($t.HasExited)" }
$sub = Get-Process | Where-Object { $_.MainWindowTitle } | ForEach-Object { "$($_.ProcessName): $($_.MainWindowTitle)" }; $sub
if (-not $t.HasExited) { $t | Stop-Process -Force }
Get-ChildItem 'HKLM:\SOFTWARE\EqualizerAPO\Child APOs' -ErrorAction SilentlyContinue | Out-String -Width 220
"--- effects of each output"; Get-ChildItem 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render' | ForEach-Object { $_.PSChildName; reg query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render\$($_.PSChildName)\FxProperties" 2>&1 | Out-String }

"--- the sound service again"; Restart-Service audiosrv -Force; Start-Sleep 2
.\mesure.exe rename Casque; Restart-Service audiosrv -Force; Start-Sleep 2
"--- a user without administrator rights writes there"
runas.exe /trustlevel:0x20000 "cmd /c echo a > \`"$cfg\essai.txt\`"" | Out-Null; Start-Sleep 2; "file made: $(Test-Path "$cfg\essai.txt")"; Remove-Item "$cfg\essai.txt" -ErrorAction SilentlyContinue
"--- config.txt left by the installer"; Get-Content "$cfg\config.txt"
$eq = '{&quot;n&quot;:&quot;&quot;,&quot;p&quot;:12.8,&quot;s&quot;:false,&quot;g&quot;:[25.4,17.4,13.7,4.5,-0.6,-2.1,-3.6,-3.6,-0.6,4.9,12.2,17.8,26.7],&quot;h&quot;:[10,21,42,83,166,333,577,1000,2000,4000,8000,16000,20000],&quot;q&quot;:[1,1,1,1,1,1,1,1,1,1,1,1,1]}'
Set-Content "$dir\VisxeurAudio.settings" ('<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="6"/><VALUE name="masterDb" val="-60"/><VALUE name="gain" val="-60"/><VALUE name="gameKey" val="65652"/><VALUE name="gameEq" val="' + $eq + '"/></PROPERTIES>')
function Texts($id) { foreach ($w in (Windows $id)) { "window: $($w.Current.Name)"; (($w.FindAll('Descendants', $all) | ForEach-Object { $_.Current.Name } | Where-Object { $_ -and $_ -notmatch '^[-+0-9,. ]+$' } | Select-Object -Unique) -join ' | ') } }
function Files { "visxeur.txt: $(@(Select-String "$cfg\visxeur.txt" -Pattern '^Filter' -ErrorAction SilentlyContinue).Count) filters; config.txt: $((Get-Content "$cfg\config.txt") -join ' / ')" }
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 9
"--- open, off"; .\mesure.exe gain; Files; Texts $v.Id
[K]::Tap(0x74); Start-Sleep 1; "--- key: on"; .\mesure.exe gain; Files; Texts $v.Id; Photo 'page'
[K]::Tap(0x74); Start-Sleep 1; "--- key: off"; .\mesure.exe gain; Files
[K]::Tap(0x74); Start-Sleep 1; "--- on again"; .\mesure.exe gain
"Preamp: 6 dB`r`nInclude: visxeur.txt`r`nInclude: peace.txt" | Set-Content "$cfg\config.txt"; "Device: all`r`nPreamp: 0 dB`r`nFilter 1: ON PK Fc 1000 Hz Gain 12 dB Q 1" | Set-Content "$cfg\peace.txt"; Start-Sleep 3; "--- Peace too"; .\mesure.exe gain; Texts $v.Id
[E]::End($v.MainWindowHandle); "closed with Windows: $($v.WaitForExit(20000))"; "Preamp: 0 dB`r`nInclude: visxeur.txt" | Set-Content "$cfg\config.txt"; Start-Sleep 1; "--- closed"; .\mesure.exe gain; Files
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 9; "--- opened again: as it was left"; .\mesure.exe gain; Files
if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
