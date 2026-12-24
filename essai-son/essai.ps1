$ErrorActionPreference = 'Continue'
# a desktop program may record here
foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone\NonPackaged') {
  New-Item $k -Force -ErrorAction SilentlyContinue | Out-Null; Set-ItemProperty $k Value Allow
}
Start-Service Audiosrv
New-Item -ItemType Directory -Force cable | Out-Null
Invoke-WebRequest https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack45.zip -OutFile cable\pack.zip
Expand-Archive cable\pack.zip cable -Force
Get-ChildItem cable -Filter *.cat | ForEach-Object {
  $c = (Get-AuthenticodeSignature $_.FullName).SignerCertificate
  if ($c) { $s = New-Object Security.Cryptography.X509Certificates.X509Store('TrustedPublisher', 'LocalMachine'); $s.Open('ReadWrite'); $s.Add($c); $s.Close() }
}
Start-Process cable\VBCABLE_Setup_x64.exe '-i', '-h' -Wait
Start-Sleep 3
cl /nologo /O2 /EHsc /std:c++17 essai-son\mesure.cpp /Fe:mesure.exe | Out-String; .\mesure.exe names; reg query 'HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render' /s /f 'FxProperties' /k | Select-Object -First 6
"--- before"; .\mesure.exe gain
choco install equalizerapo -y --no-progress 2>&1 | Select-String 'successful|error'
$dir = (Get-ItemProperty 'HKLM:\SOFTWARE\EqualizerAPO').InstallPath; $cfg = (Get-ItemProperty 'HKLM:\SOFTWARE\EqualizerAPO').ConfigPath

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
$t = Start-Process "$dir\DeviceSelector.exe" -WorkingDirectory $dir -PassThru; Start-Sleep 4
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
$crlf = "`r`n"
function Conf($first, $mine) { [IO.File]::WriteAllText("$cfg\visxeur.txt", $mine); [IO.File]::WriteAllText("$cfg\config.txt", $first); Start-Sleep -Milliseconds 400 }
$bands = @(10, 25.4), @(21, 17.4), @(42, 13.7), @(83, 4.5), @(166, -0.6), @(333, -2.1), @(577, -3.6), @(1000, -3.6), @(2000, -0.6), @(4000, 4.9), @(8000, 12.2), @(16000, 17.8), @(20000, 26.7)
$in = [Globalization.CultureInfo]::InvariantCulture
$eq = ($bands | ForEach-Object { 'Filter: ON PK Fc {0} Hz Gain {1} dB Q 1' -f $_[0].ToString($in), $_[1].ToString($in) }) -join $crlf
$ffff = "Preamp: 12.8 dB$crlf$eq$crlf"
$inc = "Include: visxeur.txt$crlf"
"--- 1 nothing"; Conf '' ''; .\mesure.exe gain
"--- 2 FFFF"; Conf $inc $ffff; .\mesure.exe gain
"--- 3 FFFF, only what is heard"; Conf $inc "Stage: post-mix$crlf$ffff"; .\mesure.exe gain
"--- 4 the cable left out"; Conf $inc "Stage: post-mix$crlf`If: sizeof(regexSearch(`"CABLE`", connectionName)) == 0$crlf$ffff`EndIf:$crlf"; .\mesure.exe gain
"--- 5 another name left out"; Conf $inc "Stage: post-mix$crlf`If: sizeof(regexSearch(`"XYZ`", connectionName)) == 0$crlf$ffff`EndIf:$crlf"; .\mesure.exe gain
"--- 6 the lines after ours still count everywhere (-6 dB twice: output and input)"; Conf "$inc`Preamp: -6 dB$crlf" "Stage: post-mix$crlf`If: sizeof(regexSearch(`"CABLE`", connectionName)) == 0$crlf$ffff`EndIf:$crlf"; .\mesure.exe gain
"--- 7 renamed"; Conf $inc "Stage: post-mix$crlf`If: sizeof(regexSearch(`"CABLE`", connectionName)) == 0$crlf$ffff`EndIf:$crlf"; .\mesure.exe rename Casque; Restart-Service audiosrv -Force; Start-Sleep 2; .\mesure.exe gain
"--- 8 switched off, how fast"; [IO.File]::WriteAllText("$PWD\off.txt", "# off$crlf"); .\mesure.exe reload 0.001 off.txt "$cfg\visxeur.txt"; .\mesure.exe gain
"--- 9 loud: how much passes over full scale"; Conf $inc "Stage: post-mix$crlf$ffff"; .\mesure.exe gain 0.05
exit 0
