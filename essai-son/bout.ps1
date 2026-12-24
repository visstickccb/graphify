# Temporary: Equalizer APO put in place by the app itself, on a Windows that never had it
$ErrorActionPreference = 'Continue'
$clock = [Diagnostics.Stopwatch]::StartNew(); function T($what) { "=== {0,5:N1} s  $what" -f $clock.Elapsed.TotalSeconds }
Start-Service Audiosrv
New-Item -ItemType Directory -Force cable | Out-Null
Invoke-WebRequest https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack45.zip -OutFile cable\pack.zip
Expand-Archive cable\pack.zip cable -Force
Get-ChildItem cable -Filter *.cat | ForEach-Object {
  $c = (Get-AuthenticodeSignature $_.FullName).SignerCertificate
  if ($c) { $s = New-Object Security.Cryptography.X509Certificates.X509Store('TrustedPublisher', 'LocalMachine'); $s.Open('ReadWrite'); $s.Add($c); $s.Close() }
}
Start-Process cable\VBCABLE_Setup_x64.exe '-i', '-h' -Wait
$hosts = "$env:WINDIR\System32\drivers\etc\hosts"; $free = Get-Content $hosts -Raw
function Block($more) { Set-Content $hosts "$free`n127.0.0.1 visstick-communaute.visstickcb.workers.dev`n$more"; ipconfig /flushdns | Out-Null }
Block '127.0.0.1 downloads.sourceforge.net'
foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone\NonPackaged') {
  New-Item $k -Force -ErrorAction SilentlyContinue | Out-Null; Set-ItemProperty $k Value Allow
}
cl /nologo /O2 /EHsc /std:c++17 essai-son\mesure.cpp /Fe:mesure.exe | Out-String
.\mesure.exe rename Casque; Restart-Service audiosrv -Force; Start-Sleep 1
$names = .\mesure.exe names; $names; $id = [regex]::Match($names[0], '\}\.(\{[^}]+\})').Groups[1].Value; "output $id"
"UAC: $((Get-ItemProperty HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System | Select-Object EnableLUA, ConsentPromptBehaviorAdmin | Out-String).Trim())"
function Registry {
  "  [effects]"; reg.exe query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render\$id\FxProperties" 2>&1 | Where-Object { "$_".Trim() } | ForEach-Object { "  $("$_".Trim())" }
  "  [notes]"; reg.exe query "HKLM\SOFTWARE\EqualizerAPO\Child APOs\$id" 2>&1 | Where-Object { "$_".Trim() } | ForEach-Object { "  $("$_".Trim())" }
  "  [engine]"; reg.exe query 'HKLM\SOFTWARE\EqualizerAPO' 2>&1 | Where-Object { "$_".Trim() } | ForEach-Object { "  $("$_".Trim())" }
}
T 'before'; .\mesure.exe gain; $before = Registry; $before

Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
function Photo($name) {
  $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $img = New-Object Drawing.Bitmap $b.Width, $b.Height
  [Drawing.Graphics]::FromImage($img).CopyFromScreen(0, 0, 0, 0, $img.Size); $m = New-Object IO.MemoryStream
  $enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $p = New-Object Drawing.Imaging.EncoderParameters 1
  $p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 40L; $img.Save($m, $enc, $p)
  $t = [Convert]::ToBase64String($m.ToArray()); "PHOTO $name $($t.Length)"; for ($i = 0; $i -lt $t.Length; $i += 3000) { "P64:" + $t.Substring($i, [Math]::Min(3000, $t.Length - $i)) }; "PHOTO END"
}
Add-Type 'using System;using System.Runtime.InteropServices;public class E{[DllImport("user32.dll")]static extern IntPtr SendMessageTimeoutW(IntPtr h,uint m,IntPtr w,IntPtr l,uint f,uint t,out IntPtr r);public static void End(IntPtr h){IntPtr r;SendMessageTimeoutW(h,0x11,IntPtr.Zero,IntPtr.Zero,0,5000,out r);}}'
Add-Type 'using System;using System.Runtime.InteropServices;public class K{[DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr h);[DllImport("user32.dll")]public static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);public static void Tap(byte k){keybd_event(k,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(80);keybd_event(k,0,2,UIntPtr.Zero);}}'
$all = [Windows.Automation.Condition]::TrueCondition; $root = [Windows.Automation.AutomationElement]::RootElement
function Windows($id) { $root.FindAll('Children', (New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::ProcessIdProperty), $id)) }
function Names { foreach ($w in (Windows $v.Id)) { $w.FindAll('Descendants', $all) | ForEach-Object { $_.Current.Name } | Where-Object { $_ -and $_ -notmatch '^[-+0-9,. ]+$' } } }
function Press($name) {
  foreach ($w in (Windows $v.Id)) {
    $x = $w.FindAll('Descendants', (New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::NameProperty), $name)) | Where-Object { $_.Current.ControlType.ProgrammaticName -ne 'ControlType.Text' } | Sort-Object { $_.Current.BoundingRectangle.X } | Select-Object -First 1
    if ($x) {
      $how = $x.GetSupportedPatterns() | ForEach-Object { $_.ProgrammaticName }
      if ($how -contains 'InvokePatternIdentifiers.Pattern') { $x.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() } elseif ($how -contains 'TogglePatternIdentifiers.Pattern') { $x.GetCurrentPattern([Windows.Automation.TogglePattern]::Pattern).Toggle() } else { "no way to press $name ($how)" }
      return "pressed $name"
    }
  }
  "no $name here: $((Names | Select-Object -Unique) -join ' | ')"
}
# What the page says, each time it changes, until it says $until
function Follow($until, $seconds) {
  $t = [Diagnostics.Stopwatch]::StartNew(); $last = ''
  while ($t.Elapsed.TotalSeconds -lt $seconds) {
    $now = (Names | Where-Object { $_ -match "^(Télécharg|Accepte|Installation|Prêt|Il manque|Redémarre|L'installation|Equalizer APO|Windows refuse|Peace)" -and $_ -notmatch 'chaque|moteur gratuit qui' } | Select-Object -Unique) -join ' | '
    if ($now -ne $last) { "  {0,5:N1} s  $now" -f $t.Elapsed.TotalSeconds; $last = $now }
    if ($now -match $until) { return }
    Start-Sleep -Milliseconds 150
  }
  "  still not '$until' after $seconds s"
}
$eq = '{&quot;n&quot;:&quot;&quot;,&quot;p&quot;:12.8,&quot;s&quot;:false,&quot;g&quot;:[25.4,17.4,13.7,4.5,-0.6,-2.1,-3.6,-3.6,-0.6,4.9,12.2,17.8,26.7],&quot;h&quot;:[10,21,42,83,166,333,577,1000,2000,4000,8000,16000,20000],&quot;q&quot;:[1,1,1,1,1,1,1,1,1,1,1,1,1]}'
$dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null; Set-Content "$env:APPDATA\Visxeur\langue.txt" 'fr' -ErrorAction SilentlyContinue
Set-Content "$dir\VisxeurAudio.settings" ('<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="6"/><VALUE name="masterDb" val="-60"/><VALUE name="gain" val="-60"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="note.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="gameEq" val="' + $eq + '"/></PROPERTIES>')
runas.exe /trustlevel:0x20000 "$PWD\out\VisxeurAudio.exe"; Start-Sleep 7; $v = Get-Process VisxeurAudio -ErrorAction SilentlyContinue | Select-Object -First 1
T "the app runs without administrator rights: $($null -ne $v)"; if (-not $v) { exit 0 }
"sound: $(.\mesure.exe sessions $v.Id)"

Copy-Item mesure.exe note.exe; $n = Start-Process .\note.exe 'note', '440', '150' -PassThru -NoNewWindow; Start-Sleep 5
function Clips { (Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | ForEach-Object { "$($_.Name) $($_.Length)" }) -join ', ' }
$v.Refresh(); [K]::SetForegroundWindow($v.MainWindowHandle) | Out-Null; Start-Sleep -Milliseconds 300; [K]::Tap(0x77); Start-Sleep 2; "caught before: $(Clips)"
T 'no network'; Press 'Désactivé'; Start-Sleep -Milliseconds 700; Press 'Installer'; Follow "L'installation n'a pas" 40; Photo 'reseau'
Block ''; T 'network back'
$w = Start-Process .\mesure.exe 'watch', '45' -PassThru -NoNewWindow -RedirectStandardOutput watch.txt; Start-Sleep -Milliseconds 600
Press 'Réessayer'; Follow 'Prêt sur|n.a pas marché|Redémarre' 60; T 'done'; Photo 'fini'
"sound: $(.\mesure.exe sessions $v.Id)"; .\mesure.exe gain; "sound: $(.\mesure.exe sessions $v.Id)"
"page: $((Names | Select-Object -Unique) -join ' | ')"
$w | Wait-Process -Timeout 50; "--- what started and what showed"; Get-Content watch.txt | Where-Object { $_ -notmatch 'mesure|conhost|WmiPrv|cl\.exe|svchost|backgroundTask' }
T 'registry'; Registry; "still here: $((Get-Process DeviceSelector, UpdateChecker -ErrorAction SilentlyContinue).Name)"; "left in temp: $(Get-ChildItem $env:TEMP -Filter 'VisxeurEq*' | ForEach-Object Name)"

T 'the sound service restarted by someone else'; Restart-Service audiosrv -Force
foreach ($i in 1..6) { Start-Sleep 2; "$($i * 2) s: $(.\mesure.exe sessions $v.Id)" }
Start-Sleep 4; $v.Refresh(); [K]::SetForegroundWindow($v.MainWindowHandle) | Out-Null; Start-Sleep -Milliseconds 300; [K]::Tap(0x77); Start-Sleep 2; "caught after it: $(Clips)"; $n | Stop-Process -ErrorAction SilentlyContinue; Start-Sleep 1; .\mesure.exe gain
exit 0
