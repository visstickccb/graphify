# On the build machine, for the [essai] commits: a real Windows with a virtual sound card. Two small programs play one note each
$ErrorActionPreference = 'Continue'
Start-Service Audiosrv
New-Item -ItemType Directory -Force cable | Out-Null
Invoke-WebRequest https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack45.zip -OutFile cable\pack.zip
Expand-Archive cable\pack.zip cable -Force
Get-ChildItem cable -Filter *.cat | ForEach-Object {
  $c = (Get-AuthenticodeSignature $_.FullName).SignerCertificate
  if ($c) { $s = New-Object Security.Cryptography.X509Certificates.X509Store('TrustedPublisher', 'LocalMachine'); $s.Open('ReadWrite'); $s.Add($c); $s.Close() }
}
# The site can't be reached, or it would refuse these made-up accounts
Add-Content "$env:WINDIR\System32\drivers\etc\hosts" "`n127.0.0.1 visstick-communaute.visstickcb.workers.dev"; ipconfig /flushdns | Out-Null
$dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null
Add-Type 'using System;using System.Runtime.InteropServices;public class E{[DllImport("user32.dll")]static extern IntPtr SendMessageTimeoutW(IntPtr h,uint m,IntPtr w,IntPtr l,uint f,uint t,out IntPtr r);public static void End(IntPtr h){IntPtr r;SendMessageTimeoutW(h,0x11,IntPtr.Zero,IntPtr.Zero,0,5000,out r);}}'

# A new player, no virtual cable: the first steps open by themselves, their button installs it, the app takes it with no restart. Then they never come back
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
$ui = [Windows.Automation.AutomationElement]
function Button($app, [string[]]$names) {
  for ($i = 0; $i -lt 40; $i++) {
    $app.Refresh(); if ($app.MainWindowHandle -ne [IntPtr]::Zero) { foreach ($n in $names) {
      $b = $ui::FromHandle($app.MainWindowHandle).FindFirst([Windows.Automation.TreeScope]::Descendants, ([Windows.Automation.PropertyCondition]::new($ui::NameProperty, $n)))
      if ($b) { return $b } } }
    Start-Sleep -Milliseconds 250
  }
}
function Press($b) { if ($b) { $b.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke(); $true } else { $false } }
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxDiscord" val="essai"/></PROPERTIES>'
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 5
$pressed = Press (Button $v 'Installer', 'Install'); $t = Get-Date; $took = -1
$voice = 'deviceType="Windows Audio" audioOutputDeviceName="(?!CABLE In 16)([^"]*VB-Audio Virtual Cable[^"]*)"'  # "CABLE Input", or "Speakers"
$said = ''; "  Windows' sound: $((Get-Service Audiosrv).Status)"
while (((Get-Date) - $t).TotalSeconds -lt 90) {
  $now = ($ui::FromHandle($v.MainWindowHandle).FindAll([Windows.Automation.TreeScope]::Descendants, [Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current.Name, $_.Current.HelpText } | Where-Object { $_ }) -join ' | '
  if ($now -ne $said) { $said = $now; "  $('{0:N1}' -f ((Get-Date) - $t).TotalSeconds) s: $now" }
  if (Select-String "$dir\VisxeurAudio.settings" -Pattern $voice -Quiet) { $took = ((Get-Date) - $t).TotalSeconds; break }; Start-Sleep -Milliseconds 500 }
if ($took -lt 0) { "  Windows' sound: $((Get-Service Audiosrv).Status), installer still there: $([bool](Get-Process VBCABLE_Setup_x64 -ErrorAction Ignore))"; Get-PnpDevice -Class AudioEndpoint -ErrorAction Ignore | ForEach-Object { "  endpoint: $($_.FriendlyName) $($_.Status)" }; Get-CimInstance Win32_SoundDevice | ForEach-Object { "  card: $($_.Name) $($_.Status)" }; Select-String "$dir\VisxeurAudio.settings" -Pattern 'DEVICESETUP|audioDevices|monitorDevice' | ForEach-Object { "  $($_.Line.Trim())" } }
Start-Sleep 2; Add-Type -AssemblyName System.Drawing, System.Windows.Forms
$screen = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $img = New-Object Drawing.Bitmap $screen.Width, $screen.Height; [Drawing.Graphics]::FromImage($img).CopyFromScreen(0, 0, 0, 0, $img.Size); $img.Save("$PWD\out\guide.png")
$later = Press (Button $v 'Plus tard', 'Later'); Start-Sleep 1; $met = Select-String "$dir\VisxeurAudio.settings" -Pattern 'name="metSetup" val="1"' -Quiet
[E]::End($v.MainWindowHandle); $v.WaitForExit(20000) | Out-Null; if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
"first steps: pressed $pressed, '$((Select-String "$dir\VisxeurAudio.settings" -Pattern $voice).Matches.Groups[1].Value)' taken after $('{0:N1}' -f $took) s, closed $later, remembered $met, " + $(if ($pressed -and $took -ge 0 -and $later -and $met) { 'ok' } else { 'WRONG' })
if ($took -lt 0) { exit 0 }  # nothing below works without it
# The cable has another name than last time: it is found again
$s = Get-Content "$dir\VisxeurAudio.settings" -Raw; Set-Content "$dir\VisxeurAudio.settings" ($s -replace 'audioOutputDeviceName="[^"]*"', 'audioOutputDeviceName="CABLE, before (VB-Audio Virtual Cable)"')
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 6; [E]::End($v.MainWindowHandle); $v.WaitForExit(20000) | Out-Null; if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
"cable renamed: $(if (Select-String "$dir\VisxeurAudio.settings" -Pattern $voice -Quiet) { 'found again, ok' } else { 'WRONG' })"
Get-CimInstance Win32_SoundDevice | ForEach-Object { "sound card: $($_.Name) $($_.Status)" }

# The sound of a video and of a 5.1 file, read by Windows alone (this Windows is a server: its media part is not always there)
if ((Get-WindowsFeature Server-Media-Foundation).InstallState -ne 'Installed') { Install-WindowsFeature Server-Media-Foundation | Out-Null }
$p = Start-Process out\VisxeurAudio.exe '--media-test', "$PSScriptRoot\note.mp4", "$PSScriptRoot\note51.m4a" -PassThru
$done = $p.WaitForExit(40000); if (-not $done) { $p.Kill() }
Get-Content media-test.txt; "media test: " + $(if ($done -and $p.ExitCode -eq 0) { 'ok' } else { 'WRONG' })

$src = 'using System;using System.IO;using System.Media;class N{static void Main(string[] a){int hz=int.Parse(a[0]),n=48000*2;var m=new MemoryStream();var w=new BinaryWriter(m);
w.Write(0x46464952);w.Write(36+n*2);w.Write(0x45564157);w.Write(0x20746d66);w.Write(16);w.Write((short)1);w.Write((short)1);w.Write(48000);w.Write(96000);w.Write((short)2);w.Write((short)16);w.Write(0x61746164);w.Write(n*2);
for(int i=0;i<n;i++)w.Write((short)(8000*Math.Sin(2*Math.PI*hz*i/48000.0)));m.Position=0;var p=new SoundPlayer(m);p.PlayLooping();System.Threading.Thread.Sleep(150000);}}'
Set-Content note.cs $src
$csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $csc /nologo /out:NoteA.exe note.cs; & $csc /nologo /out:NoteB.exe note.cs
$a = Start-Process .\NoteA.exe 440 -PassThru -WindowStyle Hidden; $b = Start-Process .\NoteB.exe 1000 -PassThru -WindowStyle Hidden
Start-Sleep 2
$p = Start-Process out\VisxeurAudio.exe '--sound-test' -PassThru
if (-not $p.WaitForExit(40000)) { $p.Kill(); 'sound test: no answer' } else { "sound test: exit $($p.ExitCode)" }
Get-Content sound-test.txt
$p = Start-Process out\VisxeurAudio.exe '--net-test' -PassThru
$done = $p.WaitForExit(40000); if (-not $done) { $p.Kill() }
Get-Content net-test.txt; "net test: " + $(if ($done -and $p.ExitCode -eq 0) { 'ok' } else { 'WRONG' })

# The app itself: F8 catches what NoteA plays, F7 puts the free voice, F6 the big equalizer, F5 the one of the game
# This folder stands for Equalizer APO's: the app writes there, and only there, what the game's equalizer does
New-Item -ItemType Directory -Force apo | Out-Null; Set-Content apo\config.txt 'Include: peace.txt'
New-Item HKLM:\SOFTWARE\EqualizerAPO -Force | Out-Null; Set-ItemProperty HKLM:\SOFTWARE\EqualizerAPO ConfigPath "$PWD\apo"
function Game($n) { $f = @(Select-String apo\visxeur.txt -Pattern '^Filter').Count; $c = (Get-Content apo\config.txt) -join ' / '; "$f filters, $c, " + $(if ($f -eq $n -and $c -eq 'Include: visxeur.txt / Include: peace.txt') { 'ok' } else { 'WRONG' }) }
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="metSetup" val="1"/><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="3"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="NoteA.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="voiceKey/grave" val="65654"/><VALUE name="boostKey" val="65653"/><VALUE name="gameKey" val="65652"/><VALUE name="muteKey" val="65651"/><VALUE name="muteMode" val="1"/><VALUE name="boostPre" val="12.8"/><VALUE name="boostDb3" val="18"/><VALUE name="boostDb4" val="12"/></PROPERTIES>'
Add-Type 'using System;using System.Runtime.InteropServices;public class K{[DllImport("user32.dll")]public static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);public static void Tap(byte k){keybd_event(k,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(80);keybd_event(k,0,2,UIntPtr.Zero);}}'
Add-Type 'using System;using System.Runtime.InteropServices;public class W{[StructLayout(LayoutKind.Sequential)]public struct R{public int l,t,r,b;}[DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern IntPtr FindWindowW(string c,string n);[DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr h,out R r);[DllImport("user32.dll")]public static extern bool IsWindowVisible(IntPtr h);[DllImport("user32.dll")]public static extern int GetWindowLongW(IntPtr h,int i);}'
$v = Start-Process out\VisxeurAudio.exe -PassThru
Start-Sleep 9
[K]::Tap(0x77); Start-Sleep 3
$got = Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue
"caught: " + (($got | ForEach-Object { "$($_.Name) $($_.Length)" }) -join ', ') + $(if ($got) { ', ok' } else { ', WRONG' })
[K]::Tap(0x76); Start-Sleep 1; [K]::Tap(0x75); Start-Sleep 1; [K]::Tap(0x74); Start-Sleep 1; "game on: $(Game 10)"
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; Start-Sleep 10; $v.Refresh()
'cpu {0:N2} % of one core, memory {1:N0} MB private, {2:N0} MB in use' -f (($v.TotalProcessorTime.TotalSeconds - $cpu) * 10), ($v.PrivateMemorySize64 / 1MB), ($v.WorkingSet64 / 1MB)
Start-Sleep 12
Select-String "$dir\VisxeurAudio.settings" -Pattern 'voiceKind|voiceOn|"voice"|"boost"|cut/' | ForEach-Object { $_.Line.Trim() }
if ($v.HasExited) { "the app has stopped: $($v.ExitCode)" }
[K]::Tap(0x74); Start-Sleep 1; "game off: $(Game 0)"; [K]::Tap(0x74); Start-Sleep 1; "game on again: $(Game 10)"
# F4 closes the microphone, then opens it: a bubble says so each time, and goes by itself
function Bubble { $h = [W]::FindWindowW('VisxeurOverlay', [NullString]::Value); $h -ne [IntPtr]::Zero -and [W]::IsWindowVisible($h) }
$none = Bubble; [K]::Tap(0x73); Start-Sleep -Milliseconds 700; $shut = Bubble; Start-Sleep 5; $gone = Bubble; [K]::Tap(0x73); Start-Sleep -Milliseconds 700; $open = Bubble
"mic key: before $none, closed $shut, later $gone, open again $open, " + $(if ($shut -and $open -and -not $none -and -not $gone) { 'ok' } else { 'WRONG' }); Start-Sleep 4
[E]::End($v.MainWindowHandle); "Windows shuts down: closed $($v.WaitForExit(20000)), $(Game 0)"
if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }

# The same keys without an account: the app is locked, F8 catches nothing, F7 and F6 leave the voice alone, and what a crash left on in the game goes
Remove-Item "$dir\clips" -Recurse -Force -ErrorAction SilentlyContinue; Set-Content apo\visxeur.txt 'Filter: ON PK Fc 60 Hz Gain 20 dB Q 1'
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="tab" val="3"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="NoteA.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="voiceKey/grave" val="65654"/><VALUE name="boostKey" val="65653"/><VALUE name="gameKey" val="65652"/><VALUE name="gameOn" val="1"/><VALUE name="boostPre" val="12.8"/><VALUE name="boostDb3" val="18"/><VALUE name="boostDb4" val="12"/></PROPERTIES>'
$v = Start-Process out\VisxeurAudio.exe -PassThru
Start-Sleep 9
[K]::Tap(0x77); Start-Sleep 3; [K]::Tap(0x76); Start-Sleep 1; [K]::Tap(0x75); Start-Sleep 1; [K]::Tap(0x74); Start-Sleep 1; "game while locked: $(Game 0)"
$n = @(Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue).Count
$v.CloseMainWindow() | Out-Null; Start-Sleep 3
$on = [bool](Select-String "$dir\VisxeurAudio.settings" -Pattern 'name="(voice|boost)" val="1"' -Quiet)
"locked: caught $n, voice on $on, " + $(if ($n -eq 0 -and -not $on) { 'ok' } else { 'WRONG' })
if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }

# "Jeu ou potes": a stand-in for Discord plays, and the other program goes down in Windows' own mixer; then everything comes back, even after a crash
$mix = 'using System;using System.Diagnostics;using System.Runtime.InteropServices;
[ComImport,Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")]class En{}
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"),InterfaceType(1),ComImport]interface IEn{[PreserveSig]int No();[PreserveSig]int Default(int flow,int role,out IDev d);}
[Guid("D666063F-1587-4E43-81F1-B948E807363F"),InterfaceType(1),ComImport]interface IDev{[PreserveSig]int Activate(ref Guid id,int c,IntPtr p,out IMan m);}
[Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"),InterfaceType(1),ComImport]interface IMan{[PreserveSig]int No();[PreserveSig]int No2();[PreserveSig]int List(out IList l);}
[Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"),InterfaceType(1),ComImport]interface IList{[PreserveSig]int Count(out int n);[PreserveSig]int Get(int i,out ICtl c);}
[Guid("BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D"),InterfaceType(1),ComImport]interface ICtl{[PreserveSig]int State(out int s);void a();void b();void c();void d();void e();void f();void g();void h();void i();void j();[PreserveSig]int Pid(out int p);}
[Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8"),InterfaceType(1),ComImport]interface IVol{[PreserveSig]int Set(float v,ref Guid g);[PreserveSig]int Get(out float v);}
class Mix{static void Main(string[] a){IDev d;IMan m;IList l;int n;Guid id=new Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"),none=Guid.Empty;((IEn)new En()).Default(0,0,out d);d.Activate(ref id,23,IntPtr.Zero,out m);m.List(out l);l.Count(out n);
for(int i=0;i<n;i++){ICtl c;int p,s;float v;l.Get(i,out c);c.State(out s);c.Pid(out p);if(s==2||p==0)continue;string name;try{name=Process.GetProcessById(p).ProcessName;}catch{continue;}if(name!=a[0])continue;
if(a.Length>1)((IVol)c).Set(float.Parse(a[1],System.Globalization.CultureInfo.InvariantCulture),ref none);((IVol)c).Get(out v);Console.WriteLine((int)Math.Round(v*100));return;}Console.WriteLine(-1);}}'
Set-Content mix.cs $mix; & $csc /nologo /out:Mix.exe mix.cs; & $csc /nologo /out:Discord.exe note.cs
function Mixer { "$(.\Mix.exe NoteA) $(.\Mix.exe NoteB) $(.\Mix.exe Discord)" }
$a, $b | Where-Object { -not $_.HasExited } | Stop-Process -Force
$a = Start-Process .\NoteA.exe 440 -PassThru -WindowStyle Hidden; $b = Start-Process .\NoteB.exe 1000 -PassThru -WindowStyle Hidden; Start-Sleep 2
.\Mix.exe NoteB 0.6 | Out-Null; $start = Mixer
$set = '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="metSetup" val="1"/><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="vxDiscord" val="essai"/><VALUE name="tab" val="2"/>{0}</PROPERTIES>'
Set-Content "$dir\VisxeurAudio.settings" ($set -f '<VALUE name="sideDuck" val="1"/>')
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 7; $idle = Mixer
$c = Start-Process .\Discord.exe 300 -PassThru -WindowStyle Hidden; Start-Sleep 5; $talk = Mixer
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; Start-Sleep 10; $v.Refresh(); $cost = ($v.TotalProcessorTime.TotalSeconds - $cpu) * 10
Stop-Process $c -Force; Start-Sleep 4; $after = Mixer
$c = Start-Process .\Discord.exe 300 -PassThru -WindowStyle Hidden; Start-Sleep 5; Stop-Process $v -Force; Start-Sleep 1; $crash = Mixer; $left = Test-Path "$dir\volumes.txt"
Set-Content "$dir\VisxeurAudio.settings" ($set -f ''); $v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 7; $healed = Mixer; $gone = -not (Test-Path "$dir\volumes.txt")
$v.CloseMainWindow() | Out-Null; Start-Sleep 1; if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
Set-Content "$dir\VisxeurAudio.settings" ($set -f '<VALUE name="side" val="-1.0"/>'); $v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 7; $game = Mixer
[E]::End($v.MainWindowHandle); $v.WaitForExit(20000) | Out-Null; $end = Mixer; if (-not $v.HasExited) { $v.Kill() }
"game or friends (NoteA NoteB Discord): $start, app open $idle, a friend talks $talk, silent $after, crash $crash (kept $left), next start $healed (file gone $gone), game first $game, closed $end, cpu $('{0:N2}' -f $cost) %, " +
  $(if ($start -eq '100 60 -1' -and $idle -eq $start -and $talk -eq '30 18 100' -and $after -eq $start -and $crash -eq $talk -and $left -and $healed -eq '100 60 100' -and $gone -and $game -eq '100 60 10' -and $end -eq $healed) { 'ok' } else { 'WRONG' })
Stop-Process $c -Force -ErrorAction SilentlyContinue

# "Qui t'ecoute": a stand-in for Discord records the default microphone, and the page says that it hears Visxeur; nobody once it is gone
$rec = 'using System;using System.Runtime.InteropServices;class R{[DllImport("winmm.dll",CharSet=CharSet.Unicode)]static extern int mciSendStringW(string c,IntPtr r,int n,IntPtr w);
static void Main(){int a=mciSendStringW("open new type waveaudio alias r",IntPtr.Zero,0,IntPtr.Zero),b=mciSendStringW("record r",IntPtr.Zero,0,IntPtr.Zero);System.IO.File.WriteAllText("ecoute.txt",a+" "+b);System.Threading.Thread.Sleep(90000);}}'
New-Item -ItemType Directory -Force oreille | Out-Null; Set-Content rec.cs $rec; & $csc /nologo /out:oreille\Discord.exe rec.cs
# Windows keeps the microphone from desktop programs, like on some players' PCs: the app says so, and finds it again once it is allowed
function MicRule($way) { foreach ($h in 'HKLM', 'HKCU') { foreach ($k in 'microphone', 'microphone\NonPackaged') { $q = "${h}:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\$k"; New-Item $q -Force | Out-Null; Set-ItemProperty $q Value $way } } }
function Words($like) { @($ui::FromHandle($v.MainWindowHandle).FindAll([Windows.Automation.TreeScope]::Descendants, [Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current.Name } | Where-Object { $_ -match $like }) }
MicRule Deny; Set-Content "$dir\VisxeurAudio.settings" ($set -f ''); $v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 12; $v.Refresh()
$told = (Words 'Windows bloque|Windows blocks') -join ' | '
# Does Windows itself give it back to a program that was refused, or only to one that starts after?
Add-Type 'using System;using System.Text;using System.Runtime.InteropServices;public static class Rec{[DllImport("winmm.dll",CharSet=CharSet.Unicode)]static extern int mciSendStringW(string c,StringBuilder r,int n,IntPtr w);static int S(string c){return mciSendStringW(c,null,0,IntPtr.Zero);}
public static string Try(){int a=S("open new type waveaudio alias essai"),b=S("record essai");System.Threading.Thread.Sleep(300);S("stop essai");S("close essai");return a+" "+b;}}'
$old = [Rec]::Try()
MicRule Allow; $back = 0; for ($i = 1; $i -le 30 -and $back -eq 0; $i++) { Start-Sleep 1; if (-not (Words 'Windows bloque|Windows blocks')) { $back = $i } }
if ($back -eq 0) {
  $same = [Rec]::Try(); $c = Start-Process .\oreille\Discord.exe -PassThru -WindowStyle Hidden; Start-Sleep 2; $new = Get-Content ecoute.txt; Stop-Process $c -Force
  "  this program: refused '$old', allowed '$same'; a new one: '$new'; the app says: $((Words 'icro|bloqu') -join ' | ')"
  Restart-Service camsvc -Force -ErrorAction Continue; for ($i = 1; $i -le 15 -and $back -eq 0; $i++) { Start-Sleep 1; if (-not (Words 'Windows bloque|Windows blocks')) { $back = 100 + $i } }
  "  once Windows' permission service has started again: $back, this program '$([Rec]::Try())'"
}
"microphone kept by Windows: '$told', allowed: the message leaves after $back s, " + $(if ($told -and $back -gt 0 -and $back -lt 100) { 'ok' } else { 'WRONG' })
[E]::End($v.MainWindowHandle); $v.WaitForExit(20000) | Out-Null; if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
function Said { ($ui::FromHandle($v.MainWindowHandle).FindAll([Windows.Automation.TreeScope]::Descendants, [Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current.Name } | Where-Object { $_ -match 'Discord entend|Discord hears|pas Visxeur$|not Visxeur$|^Personne|^Nobody' }) -join ' | ' }
Set-Content "$dir\VisxeurAudio.settings" ($set -f ''); $v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 8; $v.Refresh(); $alone = Said
$c = Start-Process .\oreille\Discord.exe -PassThru -WindowStyle Hidden; Start-Sleep 6; $with = Said
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; Start-Sleep 10; $v.Refresh(); $cost = ($v.TotalProcessorTime.TotalSeconds - $cpu) * 10
Stop-Process $c -Force; Start-Sleep 5; $then = Said; [E]::End($v.MainWindowHandle); $v.WaitForExit(20000) | Out-Null; if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }
"who listens: alone '$alone', Discord records ($(Get-Content ecoute.txt)) '$with', gone '$then', cpu $('{0:N2}' -f $cost) %, " +
  $(if ($alone -match 'Personne|Nobody' -and $with -match 'Discord (entend|hears) Visxeur' -and $then -match 'Personne|Nobody') { 'ok' } else { 'WRONG' })

# The phone as a remote, asked for through the network's own address: a sound plays, the microphone closes, a wrong key gets nothing, off means nobody listens
New-Item -ItemType Directory -Force "$dir\clips" | Out-Null; Copy-Item "$PSScriptRoot\..\assets\sons\gong.ogg" "$dir\clips\gong.ogg"
$key = 'EssaiEssaiEssaiEssai22'; $h = @{ 'X-Cle' = $key }
$ip = (Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -match '^(10|192\.168|172\.(1[6-9]|2\d|3[01]))\.' } | Select-Object -First 1).IPAddress; $url = "http://$($ip):47800"
Set-Content "$dir\VisxeurAudio.settings" ($set -f "<VALUE name=`"remoteOn`" val=`"1`"/><VALUE name=`"remoteKey`" val=`"$key`"/>")
$v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 7
function Phone($path, $what, $with = $h) { try { $r = Invoke-WebRequest "$url$path" -Headers $with -UseBasicParsing -TimeoutSec 14 -Method $(if ($what) { 'Post' } else { 'Get' }) -Body $what; if ($path -like '/etat*') { $r.Content | ConvertFrom-Json } else { $r.StatusCode } } catch { if ($_.Exception.Response) { [int]$_.Exception.Response.StatusCode } else { 'nobody' } } }
$page = Phone '/'; $wrong = Phone '/etat?v=-1' $null @{ 'X-Cle' = 'non' }; Phone '/etat?v=-1' | Out-Null; Start-Sleep 1; $e = (Phone '/etat?v=-1').e; $n = @($e.sons.nom).IndexOf('gong')
Phone '/faire' "{`"quoi`":`"son`",`"n`":$n,`"nom`":`"gong`"}" | Out-Null; Phone '/faire' '{"quoi":"micro"}' | Out-Null; Phone '/faire' '{"quoi":"voix","n":2}' | Out-Null; Start-Sleep 1
$then = (Phone '/etat?v=-1').e; $plays = @($then.sons)[$n].la; $voice = @($then.voix)[2].la
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; $s = 0; while ($s -lt 10) { Start-Sleep 1; $s++; if ($s % 5 -eq 0) { Phone '/etat?v=-1' | Out-Null } }; $v.Refresh(); $cost = ($v.TotalProcessorTime.TotalSeconds - $cpu) * 10
$waiting = Start-Job { param($u, $k) try { Invoke-WebRequest "$u/etat?v=999" -Headers @{ 'X-Cle' = $k } -UseBasicParsing -TimeoutSec 20 | Out-Null } catch {} } -ArgumentList $url, $key; Start-Sleep 2
$t = Get-Date; [E]::End($v.MainWindowHandle); $shut = $v.WaitForExit(20000); $took = ((Get-Date) - $t).TotalSeconds; if (-not $shut) { $v.Kill(); $v.WaitForExit() }; Stop-Job $waiting; Remove-Job $waiting -Force
Set-Content "$dir\VisxeurAudio.settings" ($set -f ''); $v = Start-Process out\VisxeurAudio.exe -PassThru; Start-Sleep 6; $off = Phone '/'; $v.Kill(); $v.WaitForExit()
"phone on $($url): page $page, wrong key $wrong, sounds $(@($e.sons).Count), gong plays $plays, mic closed $($then.coupe), voice $voice, cpu $('{0:N2}' -f $cost) %, closed $shut in $('{0:N1}' -f $took) s, then off: $off, " +
  $(if ($page -eq 200 -and $wrong -eq 403 -and $plays -and $then.coupe -and -not $e.coupe -and $voice -and $shut -and $took -lt 5 -and $off -eq 'nobody') { 'ok' } else { 'WRONG' })

# A newer version while the app is only near the clock: the line at the top of the screen. This copy asks a stand-in for GitHub
$new = '{"tag_name":"v9.9.9","assets":[{"name":"VisxeurAudio.exe","browser_download_url":"https://github.com/visstickccb/graphify/releases/download/v9.9.9/VisxeurAudio.exe"}]}'
New-Item -ItemType Directory -Force web, maj | Out-Null; [IO.File]::WriteAllText("$PWD\web\latest", $new)
$latin = [Text.Encoding]::GetEncoding(28591); $exe = $latin.GetString([IO.File]::ReadAllBytes("$PWD\out\VisxeurAudio.exe"))
$from = 'https://api.github.com/repos/visstickccb/graphify/releases/latest'; $to = 'http://127.0.0.1:8798/latest?'.PadRight($from.Length, 'x')
"address found: $($exe.Contains($from))"
[IO.File]::WriteAllBytes("$PWD\maj\VisxeurAudio.exe", $latin.GetBytes($exe.Replace($from, $to)))
Add-Type -AssemblyName System.Drawing
# The connection comes after the app, as when Windows starts: it asks again by itself
$v = Start-Process maj\VisxeurAudio.exe '--minimized' -PassThru; Start-Sleep 6
$web = Start-Process python '-m', 'http.server', '8798', '--bind', '127.0.0.1', '--directory', 'web' -PassThru -WindowStyle Hidden
$h = [IntPtr]::Zero; for ($i = 0; $i -lt 300 -and $h -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 200; $h = [W]::FindWindowW('VisxeurOverlay', [NullString]::Value) }
Start-Sleep 1; $r = New-Object W+R; [W]::GetWindowRect($h, [ref]$r) | Out-Null
$pink = 0
if ($r.r -gt $r.l) {
  $img = New-Object Drawing.Bitmap ($r.r - $r.l), ($r.b - $r.t)
  [Drawing.Graphics]::FromImage($img).CopyFromScreen($r.l, $r.t, 0, 0, $img.Size)
  for ($x = 0; $x -lt $img.Width; $x += 2) { for ($y = 0; $y -lt $img.Height; $y += 2) { $c = $img.GetPixel($x, $y); if ($c.R -gt 230 -and $c.G -lt 150 -and $c.B -gt 150) { $pink++ } } }
}
$i = (Get-Item out\VisxeurAudio.exe).VersionInfo; "file: $($i.CompanyName) / $($i.FileDescription) / $($i.FileVersion)"
$style = [W]::GetWindowLongW($h, -20); $seen = [W]::IsWindowVisible($h)
Start-Sleep 9; $gone = [W]::FindWindowW('VisxeurOverlay', [NullString]::Value) -eq [IntPtr]::Zero
"update notice: visible $seen, at $($r.l),$($r.t) to $($r.r),$($r.b), above all $([bool]($style -band 8)), lets the mouse through $([bool]($style -band 32)), pink $pink, gone after $gone, " + $(if ($seen -and $pink -gt 50 -and $gone) { 'ok' } else { 'WRONG' })
$v, $a, $b, $web | Where-Object { -not $_.HasExited } | Stop-Process -Force

# Equalizer APO for real, put on this output by the app without a window of its own, then taken away by its own uninstaller: the effects are as they were
Remove-Item HKLM:\SOFTWARE\EqualizerAPO -Recurse -Force
Invoke-WebRequest https://downloads.sourceforge.net/project/equalizerapo/1.4.2/EqualizerAPO-x64-1.4.2.exe -OutFile apo.exe -UserAgent VisxeurAudio
$render = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render'; $id = (Get-ChildItem $render | Where-Object { (Get-ItemProperty $_.PSPath).DeviceState -eq 1 } | Select-Object -First 1).PSChildName
function Effects { (5..7 | ForEach-Object { (Get-ItemProperty "$render\$id\FxProperties" -ErrorAction SilentlyContinue)."{d04e05a6-594b-4fb6-a80d-01af5eed7d1d},$_" }) -join ' ' }
function Work($file) { $p = Start-Process out\VisxeurAudio.exe "--apo $id `"$file`"" -PassThru; if ($p.WaitForExit(90000)) { $p.ExitCode } else { $p.Kill(); 'no answer' } }
$was = Effects; $bad = Work "$env:WINDIR\System32\where.exe"; $good = Work "$PWD\apo.exe"; $is = Effects
$apo = (Get-ItemProperty HKLM:\SOFTWARE\EqualizerAPO -ErrorAction SilentlyContinue).InstallPath
if ($apo) { Start-Process "$apo\Uninstall.exe" '/S', "_?=$apo" -Wait }
"Equalizer APO: another file $bad, the official one $good, '$was' then '$is' then '$(Effects)', " + $(if ($bad -eq 0 -and $good -eq 1 -and $is -match 'EACD2258.*EC1CC9CE' -and (Effects) -eq $was) { 'ok' } else { 'WRONG' })
exit 0
