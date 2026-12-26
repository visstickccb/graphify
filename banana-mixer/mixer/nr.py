"""Real-time noise suppression for one mono channel (RNNoise, 48 kHz). Calls the C library directly:
the pyrnnoise wrapper allocated and converted every 10 ms frame, about 20 % of the CPU for nothing."""
import ctypes

import numpy as np
from pyrnnoise import rnnoise as rn

FRAME = rn.FRAME_SIZE  # 480 samples = 10 ms at 48 kHz
PREFILL = FRAME + 256  # covers a 256-sample callback block without running dry (about 15 ms latency)
SCALE = 32768.0        # RNNoise works in int16 units


class NoiseReducer:
    def __init__(self, fs=48000):
        if fs != 48000:
            raise ValueError("RNNoise needs a 48 kHz stream")
        self._state = rn.create()
        self._frame = np.zeros(FRAME, np.float32)  # one buffer reused for every frame
        self._ptr = self._frame.ctypes.data_as(ctypes.POINTER(ctypes.c_float))
        self._in = np.zeros(0, np.float32)
        self._out = np.zeros(PREFILL, np.float32)

    def process(self, x):
        """Mono block in, mono block out, same length. Output lags by PREFILL samples."""
        n = len(x)
        self._in = np.concatenate([self._in, np.asarray(x, np.float32)])
        usable = len(self._in) // FRAME * FRAME
        if usable:
            chunk, self._in = self._in[:usable], self._in[usable:]
            done = np.empty(usable, np.float32)
            for k in range(usable // FRAME):
                self._frame[:] = chunk[k * FRAME:(k + 1) * FRAME] * SCALE
                rn.lib.rnnoise_process_frame(self._state, self._ptr, self._ptr)
                done[k * FRAME:(k + 1) * FRAME] = self._frame / SCALE
            self._out = np.concatenate([self._out, done])
        out, self._out = self._out[:n], self._out[n:]
        return out

    def __del__(self):
        if getattr(self, "_state", None):
            rn.destroy(self._state)
