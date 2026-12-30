"""Audit localized catalogues and the PCM game assets without loading SDL."""
import json
from pathlib import Path
import wave

base = Path(__file__).resolve().parents[1]
count = 0


def audit(node):
    global count
    if isinstance(node, dict):
        for value in node.values():
            audit(value)
    elif isinstance(node, list):
        if isinstance(node[0], str):
            assert len(node) == 3 and all(isinstance(s, str) and s.strip() for s in node)
            count += 1
        else:
            for item in node:
                audit(item)


entries = json.loads((base / "data/legends.json").read_text(encoding="utf-8"))
responses = json.loads((base / "data/replies.json").read_text(encoding="utf-8"))
audit(entries)
audit(responses)
assert len(responses) == 5
assert all(len(chapters) == 2 and all(len(options) == 3 for options in chapters)
           for chapters in responses)
assert len({p["name"] for p in entries["people"]}) == 24
assert all(p["job"] == i % 12 for i, p in enumerate(entries["people"]))
for name in ("contracts", "relics", "foes", "skills"):
    rows = entries[name]
    if name == "contracts":
        assert all(q["type"] == i // 10 for i, q in enumerate(rows))
        rows = [q["name"] for q in rows]
    for lang in range(3):
        assert len({row[lang] for row in rows}) == len(rows), (name, lang)
print(count, "localized triples. All names unique per catalogue and locale.")
for track in ("quill", "vault", "leaf"):
    with wave.open(str(base / "assets/sound" / (track + ".wav")), "rb") as wav:
        assert wav.getframerate() == 22050 and wav.getsampwidth() == 2 and wav.getnchannels() == 1
        assert wav.getnframes() > 20000 and any(wav.readframes(wav.getnframes()))
        print(track, round(wav.getnframes() / wav.getframerate(), 2), "s")
