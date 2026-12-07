"""Start with Windows: a .bat in the user's Startup folder. No admin rights needed; Windows only."""
import os
import pathlib
import sys

NAME = "VisxeurAudio.bat"


def folder():
    return pathlib.Path(os.environ["APPDATA"]) / "Microsoft" / "Windows" / "Start Menu" / "Programs" / "Startup"


def enabled():
    return "APPDATA" in os.environ and (folder() / NAME).exists()


def set_enabled(on):
    if "APPDATA" not in os.environ:
        raise ValueError("démarrage automatique : Windows seulement")
    path = folder() / NAME
    if not on:
        path.unlink(missing_ok=True)
        return
    if getattr(sys, "frozen", False):  # packaged exe
        cmd = f'"{sys.executable}" --no-browser'
    else:  # run from source
        app = pathlib.Path(__file__).resolve().parents[1] / "app.py"
        cmd = f'"{sys.executable}" "{app}" --no-browser'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f'@echo off\r\nstart "" /min {cmd}\r\n', encoding="utf-8")
