"""Tous les sons de la page « Soundboard » dans un seul fichier : python3 sons-bande.py  (numpy + ffmpeg)
Écrit sons.mp3 et affiche, pour chaque son, [clé, début, durée, dessin] à recopier dans sons.js. Les bruitages viennent de l'appli, les répliques de sons/."""
import json, subprocess
from pathlib import Path
import numpy as np

ICI, F, VIDE = Path(__file__).parent, 44100, 0.15  # le blanc entre deux sons absorbe le retard du MP3, qui change d'un navigateur à l'autre
fichiers = sorted((ICI.parent / "native/assets/sons").glob("*.ogg")) + sorted((ICI / "sons").glob("*.ogg"))
bande, table = [np.zeros(int(F * VIDE))], []
for f in fichiers:
    x = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-f", "f32le", "-ac", "1", "-ar", str(F), "-"], capture_output=True, check=True).stdout, np.float32)
    bruit = np.flatnonzero(np.abs(x) > 0.004); x = x[max(0, bruit[0] - 60):bruit[-1] + 200]
    n = 22; h = [float(np.sqrt(np.mean(p ** 2))) for p in np.array_split(x, n)]
    table.append([f.stem, round(sum(map(len, bande)) / F, 3), round(len(x) / F, 3), "".join("0123456789"[min(9, round(9 * (v / max(h)) ** 0.7))] for v in h)])
    bande += [x, np.zeros(int(F * VIDE))]
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(F), "-ac", "1", "-i", "-", "-c:a", "libmp3lame", "-b:a", "64k", ICI / "sons.mp3"], input=np.concatenate(bande).astype(np.float32).tobytes(), check=True)
print("\n".join(json.dumps(t) for t in table))
