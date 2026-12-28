@echo off
rem Builds dist\VisxeurAudio\ and a zip ready to share. Run on Windows, from this folder.
python -m pip install -r requirements.txt pyinstaller || goto :fail
python -m PyInstaller --noconfirm --name VisxeurAudio ^
  --add-data "web;web" ^
  --collect-all pyrnnoise --collect-all audiolab --collect-all imageio_ffmpeg --collect-all pedalboard --collect-all sounddevice ^
  app.py || goto :fail
powershell -NoProfile -Command "Compress-Archive -Force -Path dist\VisxeurAudio -DestinationPath dist\VisxeurAudio-windows.zip" || goto :fail
echo.
echo OK : dist\VisxeurAudio-windows.zip
exit /b 0
:fail
echo Echec du build.
exit /b 1
