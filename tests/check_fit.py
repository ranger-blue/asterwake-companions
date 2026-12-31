#!/usr/bin/env python3
"""Fails when a fixed button label, in any language, is wider than its button in the game's font."""
import json
from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import translations
import walk


def main(archive, dump):
    advance = {int(line.split()[0]): int(line.split()[7]) for line in open(dump)}
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read("dualscreen/manifest.json"))
        title = json.loads(z.read("package.json")).get("title_id") or Path(archive).name.split("-")[0]
    languages = translations.load(ROOT / "games" / title)
    english = translations.labels(languages)
    wide, checked = [], 0
    for index, shape in enumerate(walk.layouts(manifest)):
        for page in shape.get("pages", []):
            boxes = [w for w in page["widgets"] if "on_tap" in w]
            for text in page["widgets"]:
                x, y, width, _ = text["rect"]
                # A game without a translation keeps its texts in the layout
                fixed = english.get(text.get("bind_text")) or text.get("text")
                if width or not fixed or "on_tap" in text:
                    continue
                for box in boxes:
                    bx, by, bw, _ = box["rect"]
                    if by == y and bx + bw // 2 == x:
                        for code, phrases in [("English", {}), *languages.items()]:
                            label = phrases.get(fixed, fixed)
                            checked += 1
                            # A line is 5 units tall per scale step, and the font's line is 40
                            need = sum(advance[ord(c)] for c in label) * text["text_scale"] * 5 / 40
                            if need > bw:
                                wide.append(f"{code}, layout {index}, {page.get('id')}: {label!r} needs {need:.0f} of {bw}")
    print(f"{checked} button labels measured, {len(wide)} too wide")
    for line in sorted(set(wide))[:30]:
        print("  " + line)
    return 1 if wide or not checked else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
