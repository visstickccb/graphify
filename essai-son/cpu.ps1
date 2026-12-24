# Temporary: 2.2.0 and the new exe on the same machine, one after the other, twice
. $PSScriptRoot\prep.ps1
New-Item -ItemType Directory -Force apo | Out-Null; Set-Content apo\config.txt 'Include: peace.txt'
New-Item HKLM:\SOFTWARE\EqualizerAPO -Force | Out-Null; Set-ItemProperty HKLM:\SOFTWARE\EqualizerAPO ConfigPath "$PWD\apo"
Invoke-WebRequest https://github.com/visstickccb/graphify/releases/download/v2.2.0/VisxeurAudio.exe -OutFile old.exe
(Get-CimInstance Win32_Processor).Name
$dir = "$env:APPDATA\VisxeurAudio"; New-Item -ItemType Directory -Force $dir | Out-Null
Add-Type 'using System;using System.Runtime.InteropServices;public class E{[DllImport("user32.dll")]static extern IntPtr SendMessageTimeoutW(IntPtr h,uint m,IntPtr w,IntPtr l,uint f,uint t,out IntPtr r);public static void End(IntPtr h){IntPtr r;SendMessageTimeoutW(h,0x11,IntPtr.Zero,IntPtr.Zero,0,5000,out r);}}'
$n = Start-Process .\mesure.exe 'note', '440', '200' -PassThru -NoNewWindow
foreach ($exe in 'old.exe', 'out\VisxeurAudio.exe', 'old.exe', 'out\VisxeurAudio.exe') {
  Set-Content "$dir\VisxeurAudio.settings" '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="essai"/><VALUE name="vxName" val="Essai"/><VALUE name="vxPremium" val="1"/><VALUE name="tab" val="3"/><VALUE name="grabOn" val="1"/><VALUE name="grabFrom" val="NoteA.exe"/><VALUE name="grabKey" val="65655"/><VALUE name="voiceKey/grave" val="65654"/><VALUE name="boostKey" val="65653"/><VALUE name="gameKey" val="65652"/><VALUE name="boostPre" val="12.8"/><VALUE name="boostDb3" val="18"/><VALUE name="boostDb4" val="12"/></PROPERTIES>'
  $v = Start-Process $exe -PassThru; Start-Sleep 9; $out = "$exe $((Get-Item $exe).VersionInfo.FileVersion):"
  foreach ($i in 1..4) { $v.Refresh(); $c = $v.TotalProcessorTime.TotalSeconds; Start-Sleep 5; $v.Refresh(); $out += ' {0:N2}' -f (($v.TotalProcessorTime.TotalSeconds - $c) * 20) }
  "$out % of one core each 5 s, $(.\mesure.exe sessions $v.Id)"
  [E]::End($v.MainWindowHandle); if (-not $v.WaitForExit(8000)) { $v.Kill(); 'had to be stopped' }; Start-Sleep 1
}
$n | Stop-Process -ErrorAction SilentlyContinue
exit 0
