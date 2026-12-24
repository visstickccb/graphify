# Temporary: the capture of another program while Windows' sound is restarted
. $PSScriptRoot\prep.ps1
cl /nologo /O2 /EHsc /std:c++17 essai-son\tap.cpp banana-mixer\native\Platform.cpp /Fe:tap.exe /link ole32.lib user32.lib advapi32.lib bcrypt.lib shell32.lib sapi.lib winmm.lib propsys.lib gdi32.lib | Out-String
Copy-Item mesure.exe note.exe
foreach ($again in 0, 7) {
  $n = Start-Process .\note.exe 'note', '440', '40', 'note.txt' -PassThru -WindowStyle Hidden; Start-Sleep 1
  $t = Start-Process .\tap.exe "$($n.Id)", '14', "$again" -PassThru -NoNewWindow -RedirectStandardOutput tap.txt; Start-Sleep 3
  T "restart, then started again at $again s"; Restart-Service audiosrv -Force
  if (-not $t.WaitForExit(20000)) { $t.Kill(); 'it hung' }; Get-Content tap.txt; '--- the note'; Get-Content note.txt; $n | Stop-Process -ErrorAction SilentlyContinue; Start-Sleep 1
}
exit 0
