# Temporary: a microphone, then a headset, then the cable, unplugged and plugged back while the app is open (no Equalizer APO here)
$casque = $true; . $PSScriptRoot\prep.ps1
New-Item -ItemType Directory -Force C:\Visxeur | Out-Null; $dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null
Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="2"/><VALUE name="masterDb" val="-60"/><VALUE name="gain" val="-60"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="note.exe"/></PROPERTIES>'
Get-PnpDevice -Class AudioEndpoint, MEDIA -ErrorAction SilentlyContinue | Where-Object Status -eq 'OK' | ForEach-Object { "  $($_.Class) $($_.FriendlyName) $($_.InstanceId)" }
$v = Start-Process out\VisxeurAudio.exe -PassThru; Copy-Item mesure.exe note.exe; $n = Start-Process .\note.exe 'note', '440', '200', 'note.txt' -PassThru -WindowStyle Hidden; Start-Sleep 12
$cpu = 0; function Look($s) { foreach ($i in 1..$s) { Start-Sleep 2; $v.Refresh(); $c = $v.TotalProcessorTime.TotalSeconds; "    $(.\mesure.exe sessions $v.Id) $([int](($c - $cpu) * 50)) %"; $script:cpu = $c } }
function Out-In($what, $device) {
  T "$what unplugged"; $device | Disable-PnpDevice -Confirm:$false -ErrorAction Continue; Look 5
  T "$what plugged back"; $device | Enable-PnpDevice -Confirm:$false -ErrorAction Continue; Look 6
}
$v.Refresh(); $cpu = $v.TotalProcessorTime.TotalSeconds; T 'all is there'; .\mesure.exe outputs; Look 1
Out-In 'the microphone' (Get-PnpDevice -Class AudioEndpoint | Where-Object FriendlyName -like 'CABLE Output*')
Out-In 'the headset' (Get-PnpDevice -Class MEDIA | Where-Object FriendlyName -like '*Scream*')
Out-In 'the cable' (Get-PnpDevice -Class MEDIA | Where-Object FriendlyName -like '*VB-Audio*')
T 'end'; "the app still runs: $(-not $v.HasExited)"; Get-Content C:\Visxeur\trace.txt; '--- the note'; Get-Content note.txt; $n | Stop-Process -ErrorAction SilentlyContinue
exit 0
