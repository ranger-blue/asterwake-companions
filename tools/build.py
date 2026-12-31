#!/usr/bin/env python3
"""Builds a game's companion for Asterwake from the unchanged upstream sources."""
import argparse
import json
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import zipfile

import actions
import drawing
import fixes
import layout
import load_plan
import translations
import wrapper

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"


def stage(title, build=BUILD):
    """A copy of the upstream companions with our files beside the game's reader."""
    shutil.rmtree(build, ignore_errors=True)
    work = build / "companions"
    shutil.copytree(ROOT / "upstream/companions", work, ignore=shutil.ignore_patterns(".git"))
    (build / "BananaNative").symlink_to(ROOT / "third_party/banana-native")
    package = work / "packages" / title
    game = ROOT / "games" / title
    fixes.apply(package, game)
    for header in game.glob("*.h"):
        shutil.copy(header, package)
    reader = reader_name(package)
    (package / reader).rename(package / "upstream_reader.c")
    settings = json.loads((game / "game.json").read_text())
    (package / reader).write_text(wrapper.source(settings, bool(translations.load(game))))
    for folder in ("compat", "font", "third_party"):
        for header in (ROOT / folder).glob("*.h"):
            shutil.copy(header, package)
    return work


def reader_name(package):
    """The file name of a package's reader, as its profile names it."""
    profile = (package / "companion.py").read_text()
    return next(line.split('"')[1] for line in profile.splitlines() if line.startswith("SOURCE"))


def upstream_layout(package):
    """The layout of a staged package, as its profile builds it."""
    scripts = str(package.parents[1] / "scripts")
    sys.path.insert(0, scripts)
    try:
        return runpy.run_path(str(package / "companion.py"))["panel"]()
    finally:
        sys.path.remove(scripts)


def write_tables(package, languages):
    """The headers the module includes, made from the translations and the upstream layout."""
    (package / "i18n_table.h").write_text(translations.table(languages), encoding="utf-8")
    layout = upstream_layout(package)
    (package / "actions_table.h").write_text(actions.table(actions.show_page(layout), actions.tap_map(layout)))


def adapt(manifest, game, languages):
    """The upstream manifest as Asterwake gets it."""
    value = translations.bind(layout.apply(manifest), languages)
    value = drawing.apply(actions.apply(value))
    value.update(font=game["font"], font_atlas="module:font-atlas")
    return value


def rewrite(source, target, game, languages, plan=None):
    """The upstream archive with our version, the game's font and the texts placed and bound."""
    with zipfile.ZipFile(source) as old, zipfile.ZipFile(target, "x", zipfile.ZIP_DEFLATED) as new:
        for name in old.namelist():
            data = old.read(name)
            if name.endswith(("package.json", "manifest.json")):
                value = json.loads(data)
                value["version"] = game["version"]
                if name.endswith("manifest.json"):
                    value = adapt(value, game, languages)
                    if plan:
                        value["load_plan"] = load_plan.NAME
                        value["min_runtime"] = max(load_plan.MIN_RUNTIME, value.get("min_runtime", 0))
                data = json.dumps(value)
            new.writestr(name, data)
        if plan:
            new.writestr("dualscreen/" + load_plan.NAME, json.dumps(plan))
        new.write(ROOT / "LICENSE", "LICENSE.txt")
        new.write(ROOT / "third_party/banana-native/LICENSE", "LICENSE-banana-native.txt")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("title", help="Title ID")
    parser.add_argument("--ndk", required=True, help="Android NDK directory")
    parser.add_argument("--version", help="Version to build instead of the one in game.json")
    args = parser.parse_args()
    game = json.loads((ROOT / "games" / args.title / "game.json").read_text())
    game["version"] = args.version or game["version"]
    out = ROOT / "dist" / f"{args.title}-{game['name']}-{game['version']}.dsmod.zip"
    if out.exists():
        sys.exit(f"Already built: {out}. Raise the version in game.json.")
    languages = translations.load(ROOT / "games" / args.title)
    work = stage(args.title)
    write_tables(work / "packages" / args.title, languages)
    plain = BUILD / "upstream.dsmod.zip"
    subprocess.run([sys.executable, "-B", work / "scripts/make_companion.py", args.title,
                    "--ndk", args.ndk, "--out", plain], check=True)
    out.parent.mkdir(exist_ok=True)
    plan = load_plan.make(ROOT / "games" / args.title, args.title, args.ndk)
    rewrite(plain, out, game, languages, plan)
    print(out)


if __name__ == "__main__":
    main()
