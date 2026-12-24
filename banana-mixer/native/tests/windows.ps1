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
Start-Process cable\VBCABLE_Setup_x64.exe '-i', '-h' -Wait
Start-Sleep 5
Get-CimInstance Win32_SoundDevice | ForEach-Object { "sound card: $($_.Name) $($_.Status)" }

$src = 'using System;using System.IO;using System.Media;class N{static void Main(string[] a){int hz=int.Parse(a[0]),n=48000*2;var m=new MemoryStream();var w=new BinaryWriter(m);
w.Write(0x46464952);w.Write(36+n*2);w.Write(0x45564157);w.Write(0x20746d66);w.Write(16);w.Write((short)1);w.Write((short)1);w.Write(48000);w.Write(96000);w.Write((short)2);w.Write((short)16);w.Write(0x61746164);w.Write(n*2);
for(int i=0;i<n;i++)w.Write((short)(8000*Math.Sin(2*Math.PI*hz*i/48000.0)));m.Position=0;var p=new SoundPlayer(m);p.PlayLooping();System.Threading.Thread.Sleep(90000);}}'
Set-Content note.cs $src
$csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $csc /nologo /out:NoteA.exe note.cs; & $csc /nologo /out:NoteB.exe note.cs
$a = Start-Process .\NoteA.exe 440 -PassThru -WindowStyle Hidden; $b = Start-Process .\NoteB.exe 1000 -PassThru -WindowStyle Hidden
Start-Sleep 2
$p = Start-Process out\VisxeurAudio.exe '--sound-test' -PassThru
if (-not $p.WaitForExit(40000)) { $p.Kill(); 'sound test: no answer' } else { "sound test: exit $($p.ExitCode)" }
Get-Content sound-test.txt

# The app itself: F8 catches what NoteA plays, F7 puts the free voice. The site can't be reached, or it would refuse this made-up account
Add-Content "$env:WINDIR\System32\drivers\etc\hosts" "`n127.0.0.1 visstick-communaute.visstickcb.workers.dev"; ipconfig /flushdns | Out-Null
$dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="3"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="NoteA.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="voiceKey/grave" val="65654"/></PROPERTIES>'
Add-Type 'using System;using System.Runtime.InteropServices;public class K{[DllImport("user32.dll")]public static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);public static void Tap(byte k){keybd_event(k,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(80);keybd_event(k,0,2,UIntPtr.Zero);}}'
$v = Start-Process out\VisxeurAudio.exe -PassThru
Start-Sleep 9
[K]::Tap(0x77); Start-Sleep 3
"caught: " + ((Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Name) $($_.Length)" }) -join ', ')
[K]::Tap(0x76); Start-Sleep 1
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; Start-Sleep 10; $v.Refresh()
'cpu {0:N2} % of one core, memory {1:N0} MB private, {2:N0} MB in use' -f (($v.TotalProcessorTime.TotalSeconds - $cpu) * 10), ($v.PrivateMemorySize64 / 1MB), ($v.WorkingSet64 / 1MB)
Start-Sleep 12
Select-String "$dir\VisxeurAudio.settings" -Pattern 'voiceKind|voiceOn|"voice"|cut/' | ForEach-Object { $_.Line.Trim() }
if ($v.HasExited) { "the app has stopped: $($v.ExitCode)" }
if (-not $v.HasExited) { $v.Kill(); $v.WaitForExit() }

# The same keys without an account: the app is locked, F8 catches nothing and F7 leaves the voice alone
Remove-Item "$dir\clips" -Recurse -Force -ErrorAction SilentlyContinue
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="tab" val="3"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="NoteA.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="voiceKey/grave" val="65654"/></PROPERTIES>'
$v = Start-Process out\VisxeurAudio.exe -PassThru
Start-Sleep 9
[K]::Tap(0x77); Start-Sleep 3; [K]::Tap(0x76); Start-Sleep 1
$n = @(Get-ChildItem "$dir\clips" -ErrorAction SilentlyContinue).Count
$v.CloseMainWindow() | Out-Null; Start-Sleep 3
$on = [bool](Select-String "$dir\VisxeurAudio.settings" -Pattern 'name="voice" val="1"' -Quiet)
"locked: caught $n, voice on $on, " + $(if ($n -eq 0 -and -not $on) { 'ok' } else { 'WRONG' })
$v, $a, $b | Where-Object { -not $_.HasExited } | Stop-Process -Force
exit 0
