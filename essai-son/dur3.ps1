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

function Rights($p) { $k = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey($p); if ($k) { $s = $k.GetAccessControl('Access,Owner'); "  owner $($s.Owner)"; $s.Access | ForEach-Object { "  $($_.IdentityReference) $($_.RegistryRights) $($_.InheritanceFlags) $($_.PropagationFlags) inherited $($_.IsInherited)" } } else { '  no such key' } }
$out = "SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render\$id"
$dx = '{d04e05a6-594b-4fb6-a80d-01af5eed7d1d}'; $lfx = '{C9453E73-8C5C-4463-9984-AF8BAB2F5447}'; $gfx = '{13AB3EBD-137E-4903-9D89-60BE8277FD17}'
function Set-Fx($slots) { $k = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey("$out\FxProperties", 'ReadWriteSubTree', 'SetValue,QueryValues'); foreach ($x in $k.GetValueNames()) { $k.DeleteValue($x) }; foreach ($x in $slots.Keys) { $k.SetValue("$dx,$x", $slots[$x], 'String'); if ($x -ge 5) { $k.SetValue("{d3993a3f-99c2-4402-b5ec-a92a0367664b},$x", [string[]] @('{C18E2F7E-933D-4965-B7D1-1EEF228D2AF3}'), 'MultiString') } }; $k.Close(); Restart-Service audiosrv -Force; Start-Sleep 1 }
foreach ($case in @(@{ 1 = $lfx; 2 = $gfx }, @{ 5 = $lfx; 6 = $gfx }, @{ 1 = $lfx; 2 = $gfx; 5 = $lfx; 7 = $gfx })) {
  T "a driver with its own effects in $(($case.Keys | Sort-Object) -join ', ')"; Set-Fx $case; $was = Registry; .\mesure.exe gain
  Work $id $file; Registry | Where-Object { $_ -match "$dx|Child " }; .\mesure.exe gain; Uninstall; Same $was
}
T 'an output without any list of effects, closed to administrators'
.\mesure.exe strip $id; Rights $out | Select-String 'owner|Admin'; "no list: $(-not (Test-Path "HKLM:\$out\FxProperties"))"; Restart-Service audiosrv -Force; Start-Sleep 1; .\mesure.exe gain
Work $id $file; Registry; Rights $out | Select-String 'owner|Admin'; .\mesure.exe gain
Uninstall; "list of effects left: $(Test-Path "HKLM:\$out\FxProperties")"; .\mesure.exe gain
T 'end'
exit 0
