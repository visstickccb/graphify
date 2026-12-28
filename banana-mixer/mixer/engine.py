"""Audio I/O: a duplex stream (inputs in, mix out to the virtual cable) and an optional monitor output (headphones).
Needs PortAudio (bundled in the Windows wheel)."""
import collections

import numpy as np
import sounddevice as sd


def list_devices():
    return [{"index": i, "name": d["name"], "in": d["max_input_channels"], "out": d["max_output_channels"]}
            for i, d in enumerate(sd.query_devices())]


def resolve_device(value, kind):
    """Device index, or a name fragment. A name shows once per driver (MME, DirectSound, WASAPI...):
    take WASAPI, the one that opens input and output together with low latency."""
    if value is None:  # None = the Windows default device
        return None
    if str(value).isdigit():
        return int(value)
    hits = [i for i, d in enumerate(sd.query_devices())
            if value.lower() in d["name"].lower() and d[f"max_{kind}_channels"] > 0]
    if not hits:
        raise ValueError(f"aucun périphérique {kind} ne contient « {value} »")
    wasapi = [i for i in hits if "WASAPI" in sd.query_hostapis(sd.query_devices(i)["hostapi"])["name"]]
    return (wasapi or hits)[0]


def input_channels(value):
    """How many channels the input offers, so the mixer opens one strip per channel (mono mic = 1)."""
    return sd.query_devices(resolve_device(value, "input"), "input")["max_input_channels"]


class Engine:
    def __init__(self, mixer, in_device, out_device, monitor_device=None, blocksize=256):
        self.mixer = mixer
        self._mon = collections.deque(maxlen=16)  # blocks waiting for the monitor device
        self.stream = sd.Stream(
            device=(resolve_device(in_device, "input"), resolve_device(out_device, "output")),
            samplerate=mixer.fs, blocksize=blocksize, channels=(len(mixer.strips), mixer.out_channels),
            dtype="float32", callback=self._callback,
        )
        self.monitor = None
        if monitor_device is not None:
            self.monitor = sd.OutputStream(
                device=resolve_device(monitor_device, "output"), samplerate=mixer.fs, blocksize=blocksize,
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
