"""Audio I/O: a duplex stream (inputs in, mix out to the virtual cable) and an optional monitor output (headphones).
Needs PortAudio (bundled in the Windows wheel)."""
import collections

import numpy as np
import sounddevice as sd


def list_devices():
    return [{"index": i, "name": d["name"], "in": d["max_input_channels"], "out": d["max_output_channels"]}
            for i, d in enumerate(sd.query_devices())]


def resolve_device(value):
    """Accepts a device index or a name fragment, like sounddevice does."""
    return int(value) if str(value).isdigit() else value


class Engine:
    def __init__(self, mixer, in_device, out_device, monitor_device=None, blocksize=256):
        self.mixer = mixer
        self._mon = collections.deque(maxlen=16)  # blocks waiting for the monitor device
        self.stream = sd.Stream(
            device=(resolve_device(in_device), resolve_device(out_device)),
            samplerate=mixer.fs, blocksize=blocksize, channels=(len(mixer.strips), mixer.out_channels),
            dtype="float32", callback=self._callback,
        )
        self.monitor = None
        if monitor_device is not None:
            self.monitor = sd.OutputStream(
                device=resolve_device(monitor_device), samplerate=mixer.fs, blocksize=blocksize,
                channels=2, dtype="float32", callback=self._monitor_callback,
            )

    def _callback(self, indata, outdata, frames, time, status):
        if status:  # over- or underflow reported by PortAudio
            self.mixer.xruns += 1
        out = self.mixer.process(indata).astype(np.float32)
        outdata[:] = out
        if self.mixer.monitor_on:
            self._mon.append(out[:, :2])  # monitor listens to the master only
        else:
            self._mon.clear()

    def _monitor_callback(self, outdata, frames, time, status):
        try:
            outdata[:] = self._mon.popleft()
        except IndexError:
            outdata.fill(0)  # underrun: silence, not a stale block

    def start(self):
        self.stream.start()
        self.mixer.latency_ms = round(self.stream.latency * 1000, 1) if isinstance(self.stream.latency, float) else round(max(self.stream.latency) * 1000, 1)
        if self.monitor:
            self.monitor.start()

    def stop(self):
        self.stream.stop()
        self.stream.close()
        if self.monitor:
            self.monitor.stop()
            self.monitor.close()
