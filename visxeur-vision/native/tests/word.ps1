# On the build machine, for the [essai] commits: a virtual cable is the sound card and the microphone of this Windows. VX Optic plays real voices into it,
# hears them back through its own microphone, learns a word and recognises it (WordTest.h)
param([string] $Exe)
$ErrorActionPreference = 'Continue'
Start-Service Audiosrv
New-Item -ItemType Directory -Force cable | Out-Null
Invoke-WebRequest https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack45.zip -OutFile cable\pack.zip
Expand-Archive cable\pack.zip cable -Force
Get-ChildItem cable -Filter *.cat | ForEach-Object {
  $c = (Get-AuthenticodeSignature $_.FullName).SignerCertificate
  if ($c) { $s = New-Object Security.Cryptography.X509Certificates.X509Store('TrustedPublisher', 'LocalMachine'); $s.Open('ReadWrite'); $s.Add($c); $s.Close() }
}
$p = Start-Process cable\VBCABLE_Setup_x64.exe '-i', '-h' -PassThru
if (-not $p.WaitForExit(60000)) { $p.Kill(); 'the cable did not install' }
Start-Sleep 5; Start-Service Audiosrv; Start-Sleep 2
Get-PnpDevice -Class AudioEndpoint -ErrorAction Ignore | ForEach-Object { "  $($_.FriendlyName) $($_.Status)" }
$voices = Resolve-Path "$PSScriptRoot\..\..\..\banana-mixer\native\tests\words.ul"
Copy-Item $voices words.ul
# This Windows starts with the microphone kept from desktop programs, like on some players' PCs: the app has to notice. Then it is allowed, and it hears
foreach ($allowed in $false, $true) {
  if ($allowed) { foreach ($h in 'HKLM', 'HKCU') { foreach ($k in 'microphone', 'microphone\NonPackaged') { $q = "${h}:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\$k"; New-Item $q -Force | Out-Null; Set-ItemProperty $q Value Allow } } }
  $p = Start-Process $Exe '--word-test', 'words.ul' -PassThru
  if (-not $p.WaitForExit(90000)) { $p.Kill(); throw 'word test: no answer' }
  Get-Content word-test.txt
}
if ($p.ExitCode -ne 0) { throw 'word test failed' }
