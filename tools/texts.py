#!/usr/bin/env python3
"""Lists the strings of a game's upstream reader in games/<id>/upstream_texts.txt, so that a change in
the original shows up: a new one may be a text that has to be translated."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
# A comment or a character literal is matched so that a quote inside it opens no string
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\\n])*\'|"((?:\\.|[^"\\\n])*)"', re.S)


def literals(title, root=ROOT):
    """Every string with a letter in it, in the reader's sources but not in its tests."""
    found = set()
    for source in (root / "upstream/companions/packages" / title).glob("*.[ch]"):
        if source.name.startswith("test_"):
            continue
        code = re.sub(r"^\s*#\s*include.*$", "", source.read_text(encoding="utf-8"), flags=re.M)
        found.update(match[1] for match in TOKEN.finditer(code)
                     if match[1] and re.search("[A-Za-z]", match[1]))
    return sorted(found)


def listing(title, root=ROOT):
    return root / "games" / title / "upstream_texts.txt"


if __name__ == "__main__":
    for name in sys.argv[1:]:
        listing(name).write_text("".join(line + "\n" for line in literals(name)), encoding="utf-8")
