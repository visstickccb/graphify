"""VST3 hosting through pedalboard. Each channel strip owns a list of slots, run in order after its EQ."""
import pathlib

import numpy as np
import pedalboard

# shortcut: scans only the system VST3 folder on Windows, add a user-picked folder when someone needs it
VST_DIR = pathlib.Path(r"C:\Program Files\Common Files\VST3")
MAX_PARAMS = 16


def _load(path):
    return pedalboard.VST3Plugin(path)


loader = _load  # tests swap this for a built-in effect, since no VST3 exists in the sandbox


def scan():
    return sorted(str(p) for p in VST_DIR.glob("*.vst3")) if VST_DIR.is_dir() else []


def add(slots, path):
    """Returns a new slot list (swapped in whole, so the audio thread never sees a half-built list)."""
    p = pathlib.Path(path)
    if p.suffix.lower() != ".vst3" or not p.exists():
        raise ValueError("plugin VST3 introuvable")
    try:
        plug = loader(str(p))
    except Exception as e:
        raise ValueError(f"chargement impossible : {e}") from e
    return slots + [{"path": str(p), "name": p.stem, "on": True, "plugin": plug, "error": None}]


def run(slots, x, fs):
    """Mono block through every enabled slot. A plugin that raises is switched off, the audio keeps going."""
    for s in slots:
        if not s["on"]:
            continue
        try:
            y = s["plugin"](np.stack([x, x]).astype(np.float32), fs, reset=False)
            x = y.mean(axis=0).astype(np.float64)
        except Exception as e:
            s["on"], s["error"] = False, str(e)
    return x


def set_param(slot, name, value):
    p = slot["plugin"].parameters[name]  # KeyError -> 400 in the server
    p.raw_value = min(max(float(value), float(p.min_value)), float(p.max_value))


def restore(items):
    """Rebuilds slots from a preset. A plugin missing on this PC is skipped, so the rest of the preset still loads."""
    slots = []
    for it in items:
        try:
            slots = add(slots, it["path"])
        except ValueError:
            continue
        slot = slots[-1]
        slot["on"] = bool(it.get("on", True))
        for p in it.get("params", []):
            if p["name"] in getattr(slot["plugin"], "parameters", {}):
                set_param(slot, p["name"], p["value"])
    return slots


def describe(slots):
    out = []
    for s in slots:
        params = list(getattr(s["plugin"], "parameters", {}).items())[:MAX_PARAMS]
        out.append({"name": s["name"], "path": s["path"], "on": s["on"], "error": s["error"],
                    "params": [{"name": k, "value": float(p.raw_value), "min": float(p.min_value),
                                "max": float(p.max_value)} for k, p in params]})
    return out
