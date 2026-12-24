# Temporary: the hard cases, asked straight to the part of the app that works with administrator rights
. $PSScriptRoot\prep.ps1
Block ''
$file = "$PWD\apo.exe"; Invoke-WebRequest https://downloads.sourceforge.net/project/equalizerapo/1.4.2/EqualizerAPO-x64-1.4.2.exe -OutFile $file -UserAgent VisxeurAudio
$fx = "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render\$id\FxProperties"
function Work($guid, $setup) {
  $t = [Diagnostics.Stopwatch]::StartNew(); $p = Start-Process out\VisxeurAudio.exe "--apo $guid `"$setup`"" -PassThru
  if (-not $p.WaitForExit(100000)) { $p.Kill(); return 'no answer' }
  "answer $($p.ExitCode) (0 failed, 1 works, 2 restart) in {0:N1} s, audio service $((Get-Service AudioSrv).Status), pipe name left: $([bool](Get-ItemProperty HKLM:\SOFTWARE\EqualizerAPO -Name DeviceTestPipeName -ErrorAction SilentlyContinue))" -f $t.Elapsed.TotalSeconds
}
function Uninstall { $d = (Get-ItemProperty 'HKLM:\SOFTWARE\EqualizerAPO').InstallPath; $p = Start-Process "$d\Uninstall.exe" '/S', "_?=$d" -PassThru; "uninstalled by its own tool: $($p.WaitForExit(60000)) $($p.ExitCode)"; Restart-Service audiosrv -Force; Start-Sleep 1 }
function Same($was) { $now = Registry; $d = Compare-Object @($was | Where-Object { $_ -match 'REG_' }) @($now | Where-Object { $_ -match 'REG_' }); if ($d) { "DIFFERENT from before:"; $d | ForEach-Object { "  $($_.SideIndicator) $($_.InputObject)" } } else { 'back exactly as before' } }

function AsSystem($code) {
  Remove-Item sys.txt -ErrorAction SilentlyContinue; Set-Content sys.ps1 $code
  schtasks /create /tn essai /ru SYSTEM /sc once /st 00:00 /f /tr "powershell -NoProfile -ExecutionPolicy Bypass -File $PWD\sys.ps1" 2>&1 | Out-Null
  schtasks /run /tn essai | Out-Null; for ($i = 0; $i -lt 40 -and -not (Test-Path sys.fini); $i++) { Start-Sleep -Milliseconds 250 }; Remove-Item sys.fini -ErrorAction SilentlyContinue; schtasks /delete /tn essai /f | Out-Null; Get-Content sys.txt -ErrorAction SilentlyContinue
}
function Rights($p) { $k = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey($p); if ($k) { $s = $k.GetAccessControl('Access,Owner'); "  owner $($s.Owner)"; $s.Access | ForEach-Object { "  $($_.IdentityReference) $($_.RegistryRights) $($_.InheritanceFlags) $($_.PropagationFlags) inherited $($_.IsInherited)" } } else { '  no such key' } }
$out = "SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render\$id"
"--- rights as Windows gives them"; Rights $out; Rights "$out\FxProperties"
"--- effects this Windows knows"; Get-ChildItem 'Registry::HKEY_CLASSES_ROOT\AudioEngine\AudioProcessingObjects' -ErrorAction SilentlyContinue | ForEach-Object { "  $($_.PSChildName) $((Get-ItemProperty $_.PSPath).FriendlyName) $((Get-ItemProperty "Registry::HKEY_CLASSES_ROOT\CLSID\$($_.PSChildName)\InprocServer32" -ErrorAction SilentlyContinue).'(default)')" }

T 'the official one'; Work $id $file; .\mesure.exe gain
T 'effects switched off by the player in Windows'
$k = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey("$out\FxProperties", 'ReadWriteSubTree', 'SetValue'); $k.SetValue('{1da5d803-d492-4edd-8c23-e0c0ffee7f0e},5', 1, 'DWord'); $k.Close(); Restart-Service audiosrv -Force; Start-Sleep 1; .\mesure.exe gain
Work $id ''; .\mesure.exe gain; "still off: $([bool](reg.exe query $fx /v '{1da5d803-d492-4edd-8c23-e0c0ffee7f0e},5' 2>$null))"
T 'uninstall'; Uninstall

T 'an output without any list of effects, closed to administrators'
AsSystem @"
Set-Location '$PWD'
& { reg delete '$fx' /f
`$k = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey('$out', 'ReadWriteSubTree', 'ChangePermissions,TakeOwnership,ReadKey')
`$a = `$k.GetAccessControl('Access'); `$a.SetAccessRuleProtection(`$true, `$true); `$k.SetAccessControl(`$a); `$a = `$k.GetAccessControl('Access')
`$who = New-Object Security.Principal.SecurityIdentifier 'S-1-5-32-544'; `$a.PurgeAccessRules(`$who)
`$a.AddAccessRule((New-Object Security.AccessControl.RegistryAccessRule(`$who, 'ReadKey', 'ContainerInherit', 'None', 'Allow'))); `$a.SetOwner((New-Object Security.Principal.SecurityIdentifier 'S-1-5-18')); `$k.SetAccessControl(`$a) } *> sys.txt
Set-Content sys.fini ok
"@
Rights $out; Restart-Service audiosrv -Force; Start-Sleep 1; .\mesure.exe gain
Work $id $file; Registry; Rights $out; .\mesure.exe gain
Uninstall; "list of effects left: $(Test-Path "HKLM:\$out\FxProperties")"; .\mesure.exe gain
T 'end'
exit 0
