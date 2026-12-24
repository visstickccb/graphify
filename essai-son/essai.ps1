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
Start-Sleep 4
cl /nologo /O2 /EHsc essai-son\mesure.cpp /Fe:mesure.exe | Select-String 'error' ; .\mesure.exe names
"--- before any install"; .\mesure.exe gain

"--- install"
choco install equalizerapo -y --no-progress 2>&1 | Select-Object -Last 25
$key = 'HKLM:\SOFTWARE\EqualizerAPO'
if (-not (Test-Path $key)) {
  "choco did not do it, trying the official page"
  curl.exe -sSL -o apo.exe -w 'http %{http_code} %{size_download} %{url_effective}\n' https://sourceforge.net/projects/equalizerapo/files/latest/download
  Get-Item apo.exe | Select-Object Name, Length; (Get-Item apo.exe).VersionInfo | Format-List FileDescription, FileVersion, ProductName
}
Get-ItemProperty $key -ErrorAction SilentlyContinue | Out-String
Get-ChildItem $key -Recurse -ErrorAction SilentlyContinue | Out-String
$dir = (Get-ItemProperty $key -ErrorAction SilentlyContinue).InstallPath; $cfg = (Get-ItemProperty $key -ErrorAction SilentlyContinue).ConfigPath
"install: $dir"; "config: $cfg"
if ($dir) {
  Get-ChildItem $dir | Select-Object Name, Length | Format-Table -AutoSize | Out-String -Width 200
  Get-ChildItem $dir -Filter *.exe | ForEach-Object { "$($_.Name) $($_.VersionInfo.FileVersion)" }
  Get-ChildItem $cfg | Select-Object Name, Length | Format-Table -AutoSize | Out-String
  "--- config.txt"; Get-Content "$cfg\config.txt"; "--- example.txt"; Get-Content "$cfg\example.txt" -ErrorAction SilentlyContinue
  "--- rights"; icacls $cfg; icacls "$cfg\config.txt"
}
Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Audio' -ErrorAction SilentlyContinue | Out-String

"--- the device window"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
function Photo($name) {
  $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $img = New-Object Drawing.Bitmap $b.Width, $b.Height
  [Drawing.Graphics]::FromImage($img).CopyFromScreen(0, 0, 0, 0, $img.Size); $m = New-Object IO.MemoryStream
  $enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $p = New-Object Drawing.Imaging.EncoderParameters 1
  $p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 45L; $img.Save($m, $enc, $p)
  $t = [Convert]::ToBase64String($m.ToArray()); "PHOTO $name $($t.Length)"; for ($i = 0; $i -lt $t.Length; $i += 3000) { "P64:" + $t.Substring($i, [Math]::Min(3000, $t.Length - $i)) }; "PHOTO END"
}
$tool = Get-ChildItem $dir -Filter *.exe | Where-Object Name -match '^(DeviceSelector|Configurator)\.exe$' | Select-Object -First 1
if ($tool) {
  $t = Start-Process $tool.FullName -PassThru; Start-Sleep 5; Photo 'devices'
  $root = [Windows.Automation.AutomationElement]::RootElement
  $cond = New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::ProcessIdProperty), $t.Id
  foreach ($w in $root.FindAll('Children', $cond)) {
    "window: $($w.Current.Name) $($w.Current.ClassName)"
    foreach ($x in $w.FindAll('Descendants', [Windows.Automation.Condition]::TrueCondition)) {
      $r = $x.Current.BoundingRectangle; "  $($x.Current.ControlType.ProgrammaticName) '$($x.Current.Name)' [$($r.X),$($r.Y) $($r.Width)x$($r.Height)] $(($x.GetSupportedPatterns() | ForEach-Object { $_.ProgrammaticName -replace 'PatternIdentifiers.Pattern','' }) -join ',')"
    }
  }
  $t | Stop-Process -Force
}
exit 0
