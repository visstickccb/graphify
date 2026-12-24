"""Every French text of the apps has its English in English.h. Run: python3 lang.py"""
import re, pathlib

root = pathlib.Path(__file__).resolve().parents[3]
files = [f for d in ("banana-mixer", "visxeur-vision", "visxeur-crosshair") for f in (root / d / "native").glob("*.[ch]*") if f.name != "English.h"]
literal = r'"((?:[^"\\]|\\.)*)"'
english = dict(re.findall(r'^\s*\{ ' + literal + ', ' + literal + r' \},$', (root / "banana-mixer/native/English.h").read_text(encoding="utf8"), re.M))
# The same in both languages, or saved and not shown (the quick wheel's list)
same = {"Français", "Premium", "Version ", "Visxeur Audio ", "VX Optic ", "VX Cross ", "Volume", "Windows", "Terminal", "Sakura", "Macros", "Performance", "Forum", "Clips", "Live", "Config", "Soundboard", "Soundboard   ·   ", "   ·   PREMIUM", "  ·  auto",
        "Rust © Facepunch Studios", r"vision\np:Rust nuit\np:Vif\np:Jeu\ntoggle\nlast\nclip\ncross"}

missing = []
for f in files:
    code = re.sub(r"//[^\n\"]*$", "", f.read_text(encoding="utf8"), flags=re.M)
    code = re.sub(r'"[ \t]*\n[ \t]*"', "", code)  # texts cut over several lines
    shown = {t for t in re.findall(r"\btx\(" + literal, code)} | {t for t in re.findall(literal, code) if re.search("[à-ÿÀ-Ý]", t)}
    for table in re.findall(r"Explained all\[\] \{(.*?)\} \};", code, re.S): shown |= set(re.findall(literal, table))
    if f.name == "Explain.h": shown |= set(re.findall(literal, code)) - {"Skins.h", "Filter.h", "\\n"}
    if f.name == "Theme.h": shown |= set(re.findall(r'\{ "[a-z]+",\s*"([^"]+)",\s*0x', code))
    missing += [f"{f.name}: {t}" for t in sorted(shown) if re.search("[A-Za-zà-ÿ]{2}", t) and t not in english and t not in same]
assert len(english) > 800, len(english)
assert not missing, "no English for:\n" + "\n".join(missing)
gaps = [(a, b) for a, b in english.items() if (a[:1] == " ") != (b[:1] == " ") and not b[:1] in ":;”,." or a.count("\\n") != b.count("\\n")]
assert not gaps, gaps
print("lang ok,", len(english), "texts")
