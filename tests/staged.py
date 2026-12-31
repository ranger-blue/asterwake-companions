"""Compiles a C test beside a game's staged sources, the way the build compiles the module."""
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build
import translations


def game(title):
    return json.loads((ROOT / "games" / title / "game.json").read_text())


def compile_test(folder, title, source, stubs=None, defines=()):
    """Returns the program made from tests/<source> and the staged package of the game.
    "stubs" maps a staged upstream file to the file of tests/ that stands in for it on a computer."""
    work = build.stage(title, Path(folder) / "build")
    package = work / "packages" / title
    for path, stub in (stubs or {}).items():
        (work / path).write_text((ROOT / "tests" / stub).read_text())
    build.write_tables(package, translations.load(ROOT / "games" / title))
    program = Path(folder) / Path(source).stem
    native = Path(folder) / "build/BananaNative/dm"
    subprocess.run(["cc", "-Wall", "-Werror", *(f"-D{define}" for define in defines), "-I", package, "-I", ROOT / "tests", "-I", native / "host/android", "-I", native / "gfx/tex",
                    ROOT / "tests" / source, "-lm", "-o", program], check=True)
    return program
