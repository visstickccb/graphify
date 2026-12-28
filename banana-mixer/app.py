"""Entry point: python app.py --input "CABLE Output" --output "Speakers" --strips 2"""
import argparse
import pathlib
import sys
import threading
import webbrowser
from http.server import ThreadingHTTPServer

from mixer.dsp import Mixer
from mixer.server import make_handler


def main():
    p = argparse.ArgumentParser(description="Visxeur Audio: desktop mixer")
    p.add_argument("--input", default=None, help="input device index or name fragment (default: Windows default microphone)")
    p.add_argument("--output", default="CABLE Input", help="output device index or name fragment (default: VB-Audio CABLE)")
    p.add_argument("--monitor", default=None, help="headphones device for listening (optional)")
    p.add_argument("--strips", type=int, default=None, help="input channels to mix (default: the mic's channels, max 2)")
    p.add_argument("--buses", type=int, default=0, help="number of extra stereo buses; each needs 2 output channels")
    p.add_argument("--port", type=int, default=8765)
    p.add_argument("--rate", type=int, default=48000)
    p.add_argument("--list-devices", action="store_true", help="print audio devices and exit")
    p.add_argument("--no-browser", action="store_true", help="do not open the dashboard (used by 'start with Windows')")
    a = p.parse_args()

    from mixer.engine import Engine, input_channels, list_devices  # imported here: needs PortAudio

    if a.list_devices:
        for d in list_devices():
            print(f"{d['index']:>3}  in={d['in']:<2} out={d['out']:<2}  {d['name']}")
        return
    if a.strips is None:
        a.strips = min(2, max(1, input_channels(a.input)))  # mono mic -> 1 strip, stereo -> 2

    # Packaged build: the exe's folder holds clips/ (the bundle folder is temporary for PyInstaller)
    home = pathlib.Path(sys.executable).resolve().parent if getattr(sys, "frozen", False) else pathlib.Path(__file__).resolve().parent
    clips = home / "clips"
    mixer = Mixer(a.rate, a.strips, store=clips, n_buses=a.buses)
    engine = Engine(mixer, a.input, a.output, a.monitor)
    server = ThreadingHTTPServer(("127.0.0.1", a.port), make_handler(mixer))
    engine.start()
    url = f"http://127.0.0.1:{a.port}/"
    print("Visxeur Audio running at", url, "(Ctrl+C to quit)")
    if not a.no_browser:
        threading.Timer(0.5, webbrowser.open, args=(url,)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        engine.stop()
        server.server_close()


if __name__ == "__main__":
    main()
