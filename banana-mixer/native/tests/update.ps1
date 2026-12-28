# Build machine, trial builds only: this exe, told it is an old version, updates itself with nobody touching it (VX Optic or Visxeur Audio)
# update.ps1 -Exe <path> -App <settings folder> -Version <its version>
param([string]$Exe, [string]$App, [string]$Version)
$ErrorActionPreference = 'Stop'
$left = (Invoke-RestMethod https://api.github.com/rate_limit).resources.core.remaining  # what the app itself will be allowed to ask from this address
if ($left -lt 5) { "::warning::NOT CHECKED: GitHub no longer answers this machine's address"; exit 0 }
$dir = "$env:APPDATA\$App"; New-Item -ItemType Directory -Force $dir, update | Out-Null
$old = "$PWD\update\App.exe"; $bytes = [IO.File]::ReadAllBytes($Exe); $text = [Text.Encoding]::Latin1.GetString($bytes); $n = 0
for ($i = $text.IndexOf("$Version`0", [StringComparison]::Ordinal); $i -ge 0; $i = $text.IndexOf("$Version`0", $i + 1, [StringComparison]::Ordinal)) { $bytes[$i] = [byte][char]'0'; $n++ }
if ($n -eq 0) { throw "version $Version not found in the exe" }
[IO.File]::WriteAllBytes($old, $bytes); $before = (Get-FileHash $old).Hash
function Running { @(Get-Process | Where-Object { $_.Path -eq $old }) }
function Go([string]$alone, [int]$seconds) {
  Set-Content "$dir\$App.settings" "<?xml version=`"1.0`" encoding=`"UTF-8`"?><PROPERTIES><VALUE name=`"vxToken`" val=`"essai`"/><VALUE name=`"updateAlone`" val=`"$alone`"/></PROPERTIES>"
  Start-Process $old '--minimized'; $t = Get-Date
  while (((Get-Date) - $t).TotalSeconds -lt $seconds -and (Get-FileHash $old -ErrorAction Ignore).Hash -eq $before) { Start-Sleep 1 }
  "  $('{0:N0}' -f ((Get-Date) - $t).TotalSeconds) s"; Start-Sleep 6
}
Go 0 80
"never agreed: " + $(if ((Get-FileHash $old).Hash -eq $before -and (Running).Count -eq 1) { 'not touched, ok' } else { 'WRONG' })
Running | Stop-Process -Force; Start-Sleep 1
Go 1 150
$now = (Get-Item $old).VersionInfo.FileVersion; $all = Running; $shown = @($all | Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero }).Count
"agreed: version $now, $($all.Count) running, $shown window, " + $(if ((Get-FileHash $old).Hash -ne $before -and $all.Count -eq 1 -and $shown -eq 0) { 'updated by itself, ok' } else { 'WRONG' })
if ((Get-FileHash $old).Hash -eq $before) {  # why: GitHub refused to answer, nobody tried, or the try did not end
  "  GitHub still answers $((Invoke-RestMethod https://api.github.com/rate_limit).resources.core.remaining) questions, tried: $((Select-String "$dir\$App.settings" -Pattern 'updateTried" val="([^"]*)').Matches | ForEach-Object { $_.Groups[1].Value }), files: $((Get-ChildItem update).Name -join ' ')"
}
$all | Stop-Process -Force; Start-Sleep 1; Remove-Item "$dir\$App.settings" -Force
