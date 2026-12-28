# notes.py <id, like optic-1.26.0> <file> : what the GitHub page of a version says, from patch-notes.json
import json, pathlib, sys
SITE = "https://visstick-communaute.visstickcb.workers.dev/visxeur/"
who, out = sys.argv[1:]
exe = "VXOptic.exe" if who.startswith("optic") else "VisxeurAudio.exe"
notes = json.loads(pathlib.Path(__file__).with_name("patch-notes.json").read_text("utf-8"))
texts = next((n["textes"] for n in notes if n["id"] == who), [])
news = "\n".join(l for t in texts for l in t.splitlines() if not l.startswith("## ")).replace("\n**", "\n\n**")  # a title right under a list would join its last line
head = f"""**Télécharge `{exe}` juste en dessous**, dans « Assets » (Windows 10 et 11, gratuit). Ensuite l'appli te prévient de chaque mise à jour et l'installe en un clic.
[Installer pas à pas]({SITE}telecharger) · [Tous les outils sans rien installer]({SITE}telecharger#outils)

**English:** get `{exe}` below, under “Assets” (Windows 10 and 11, free). [Step by step]({SITE}download)
"""
pathlib.Path(out).write_text(head + (f"\n---\n\n{news}\n" if news else ""), "utf-8")
