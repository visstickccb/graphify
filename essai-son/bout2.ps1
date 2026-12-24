# Temporary: Equalizer APO put in place by the app itself
. $PSScriptRoot\prep.ps1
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
# Like a player's: an administrator's account whose programs have everyday rights, until Windows is asked
$pw = -join (1..10 | ForEach-Object { [char](Get-Random -Minimum 97 -Maximum 123) }) + 'A7!'; net user joueur $pw /add /y | Out-Null; net localgroup Administrators joueur /add | Out-Null
$cred = New-Object PSCredential 'joueur', (ConvertTo-SecureString $pw -AsPlainText -Force)
New-Item -ItemType Directory -Force C:\Visxeur | Out-Null; icacls C:\Visxeur /grant 'joueur:(OI)(CI)F' | Out-Null; Copy-Item out\VisxeurAudio.exe C:\Visxeur; $exe = 'C:\Visxeur\VisxeurAudio.exe'
Start-Process cmd.exe '/c exit' -Credential $cred -LoadUserProfile -WorkingDirectory C:\Visxeur -Wait; $home2 = (Get-CimInstance Win32_UserProfile | Where-Object LocalPath -like '*joueur*').LocalPath; "its folder: $home2"
$env:USERPROFILE = $home2; $env:APPDATA = "$home2\AppData\Roaming"; $env:LOCALAPPDATA = "$home2\AppData\Local"; $env:TEMP = $env:TMP = "$home2\AppData\Local\Temp"; $env:USERNAME = 'joueur'  # its programs get these
foreach ($k in 'microphone', 'microphone\NonPackaged') { Start-Process reg.exe "add HKCU\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\$k /v Value /d Allow /f" -Credential $cred -LoadUserProfile -WorkingDirectory C:\Visxeur -WindowStyle Hidden -Wait }
$dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null; New-Item -ItemType Directory -Force "$env:APPDATA\Visxeur" | Out-Null; Set-Content "$env:APPDATA\Visxeur\langue.txt" 'fr' 
Set-Content "$dir\VisxeurAudio.settings" ('<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="6"/><VALUE name="masterDb" val="-60"/><VALUE name="gain" val="-60"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="note.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="gameEq" val="' + $eq + '"/></PROPERTIES>')
"this script: $(.\mesure.exe rights $PID)"
Start-Process $exe -Credential $cred -LoadUserProfile -WorkingDirectory C:\Visxeur; Start-Sleep 9; $v = Get-Process VisxeurAudio -ErrorAction SilentlyContinue | Select-Object -First 1
T "the app runs: $($null -ne $v), $(if ($v) { .\mesure.exe rights $v.Id })"; if (-not $v) { exit 0 }
"users: $((Get-ChildItem C:\Users).Name -join ', ')"; if (-not ((Names) -match 'FFFF')) { "another page: $((Names | Select-Object -Unique -First 12) -join ' | ')"; exit 0 }
"sound: $(.\mesure.exe sessions $v.Id)"; .\mesure.exe outputs; .\mesure.exe names; $id = [regex]::Match((.\mesure.exe names)[0], '\}\.(\{[^}]+\})').Groups[1].Value

Copy-Item mesure.exe C:\Visxeur\note.exe; Start-Process C:\Visxeur\note.exe 'note', '440', '150', 'C:\Visxeur\note.txt' -Credential $cred -WorkingDirectory C:\Visxeur -WindowStyle Hidden; Start-Sleep 5
function Catch($what) { $v.Refresh(); [K]::SetForegroundWindow($v.MainWindowHandle) | Out-Null; Start-Sleep -Milliseconds 300; [K]::Tap(0x77); Start-Sleep 2; "$what $(Clips)"; .\mesure.exe pitch (Get-ChildItem "$dir\clips" | Sort-Object LastWriteTime | Select-Object -Last 1).FullName; "  $((Names | Where-Object { $_ -match 'ttrap|ntend' } | Select-Object -Unique) -join ' | ')"; "  $(.\mesure.exe hear)" }
function Clips { (Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | ForEach-Object { "$($_.Name) $($_.Length)" }) -join ', ' }
Catch 'caught before:'
T 'no network'; netsh advfirewall set allprofiles state on | Out-Null; New-NetFirewallRule -DisplayName essai -Direction Outbound -Program $exe -Action Block | Out-Null
Press 'Désactivé'; Start-Sleep -Milliseconds 700; Press 'Installer'; Follow "L'installation n'a pas" 40; Photo 'reseau'
Remove-NetFirewallRule -DisplayName essai; T 'network back'
$w = Start-Process .\mesure.exe 'watch', '45' -PassThru -NoNewWindow -RedirectStandardOutput watch.txt; Start-Sleep -Milliseconds 600
Press 'Réessayer'; Follow 'Prêt sur|n.a pas marché|Redémarre' 60; T 'done'; Photo 'fini'
"sound: $(.\mesure.exe sessions $v.Id)"; .\mesure.exe gain; "sound: $(.\mesure.exe sessions $v.Id)"
Start-Sleep 5; Catch 'caught once installed:'
"page: $((Names | Select-Object -Unique) -join ' | ')"
$w | Wait-Process -Timeout 50; "--- what started and what showed"; Get-Content watch.txt | Where-Object { $_ -notmatch 'mesure|conhost|WmiPrv|cl\.exe|svchost|backgroundTask' }
'--- its own words'; Get-Content C:\Visxeur\trace.txt -ErrorAction SilentlyContinue; T 'registry'; Registry; "still here: $((Get-Process DeviceSelector, UpdateChecker -ErrorAction SilentlyContinue).Name)"; "left in temp: $(Get-ChildItem "$home2\AppData\Local\Temp" -Filter 'VisxeurEq*' | ForEach-Object Name)"

T 'the sound service restarted by someone else'; Restart-Service audiosrv -Force; $v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds
foreach ($i in 1..7) { Start-Sleep 2; $v.Refresh(); $c = $v.TotalProcessorTime.TotalSeconds; "$($i * 2) s: $(.\mesure.exe sessions $v.Id) $([int](($c - $cpu) * 50)) % of one core"; $cpu = $c }
Start-Sleep 4; Catch 'caught after it:'; Get-Process note -ErrorAction SilentlyContinue | Stop-Process; '--- the note'; Get-Content C:\Visxeur\note.txt; Start-Sleep 1; .\mesure.exe gain
'--- its own words'; Get-Content C:\Visxeur\trace.txt -ErrorAction SilentlyContinue | Select-Object -Last 14
exit 0
