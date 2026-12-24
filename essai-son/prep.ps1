# Temporary: a Windows with a virtual sound card that never had Equalizer APO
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

