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

T 'another file than the official one'; Copy-Item $env:WINDIR\System32\where.exe faux.exe; Work $id "$PWD\faux.exe"
T 'an output that does not exist'; Work '{00000000-1111-2222-3333-444444444444}' $file; Work 'nimporte' $file
"nothing installed: $(-not (Test-Path HKLM:\SOFTWARE\EqualizerAPO))"
T 'the official one'; Work $id $file; Registry; .\mesure.exe gain
T 'once more, already there'; Work $id ''; .\mesure.exe gain
T 'uninstall'; Uninstall; Same $before; .\mesure.exe gain

T 'an output with the effects of Windows, like most headsets'
foreach ($c in '{62dc1a93-ae24-464c-a43e-452f824c4250}', '{637c490d-eee3-4c0a-973f-371958802da2}') { "  $c $((Get-ItemProperty "Registry::HKEY_CLASSES_ROOT\CLSID\$c\InprocServer32" -ErrorAction SilentlyContinue).'(default)')" }
foreach ($x in @(1, '{62dc1a93-ae24-464c-a43e-452f824c4250}'), @(2, '{637c490d-eee3-4c0a-973f-371958802da2}'), @(5, '{62dc1a93-ae24-464c-a43e-452f824c4250}'), @(6, '{637c490d-eee3-4c0a-973f-371958802da2}')) { reg.exe add $fx /v "{d04e05a6-594b-4fb6-a80d-01af5eed7d1d},$($x[0])" /t REG_SZ /d $x[1] /f 2>&1 | Out-Null }
foreach ($x in 5, 6) { reg.exe add $fx /v "{d3993a3f-99c2-4402-b5ec-a92a0367664b},$x" /t REG_MULTI_SZ /d '{C18E2F7E-933D-4965-B7D1-1EEF228D2AF3}' /f 2>&1 | Out-Null }
Restart-Service audiosrv -Force; Start-Sleep 1; $with = Registry; $with; .\mesure.exe gain
Work $id $file; Registry; .\mesure.exe gain
T 'effects switched off by the player in Windows'
reg.exe add $fx /v '{1da5d803-d492-4edd-8c23-e0c0ffee7f0e},5' /t REG_DWORD /d 1 /f | Out-Null; Restart-Service audiosrv -Force; Start-Sleep 1; .\mesure.exe gain
Work $id ''; .\mesure.exe gain
T 'uninstall'; Uninstall; Same $with

T 'an output without any list of effects'
reg.exe delete $fx /f 2>&1; Restart-Service audiosrv -Force; Start-Sleep 1; $none = Registry; $none
Work $id $file; Registry; .\mesure.exe gain
Uninstall; Same $none; reg.exe query $fx 2>&1 | Select-Object -First 3
T 'end'
exit 0
