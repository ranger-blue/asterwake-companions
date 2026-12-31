#!/usr/bin/env python3
"""The version of a game's next release. Each game has its own releases, tagged "<tag>-v<version>"."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FIRST = "1.0.0"
KINDS = ("patch", "minor", "major")
NUMBER = r"(0|[1-9][0-9]*)"


def parse(version):
    match = re.fullmatch(rf"{NUMBER}\.{NUMBER}\.{NUMBER}", version)
    if not match:
        raise ValueError(f"{version!r} is not a version like 1.2.3")
    return tuple(map(int, match.groups()))


def bump(version, kind):
    major, minor, patch = parse(version)
    return {"major": f"{major + 1}.0.0", "minor": f"{major}.{minor + 1}.0",
            "patch": f"{major}.{minor}.{patch + 1}"}[kind]


def released(tag, tags):
    """The versions of one game among the repository's tags."""
    found = (re.fullmatch(rf"{re.escape(tag)}-v(.+)", name) for name in tags)
    return [match[1] for match in found if match]


def next_version(current, kind, done):
    """The version to release, refusing a game.json that is out of step with the releases.

    current is the number in game.json, done the released versions of the game."""
    parse(current)
    if not done:
        if current != FIRST:
            raise ValueError(f"game.json says {current}, the first release is {FIRST}")
        return FIRST
    last = max(done, key=parse)
    new = bump(last, kind)
    # game.json already holds the new number when an earlier run stopped before the tag
    if current not in (last, new):
        raise ValueError(f"game.json says {current} and the last release is {last}: "
                         f"the next {kind} release is {new}")
    return new


def settings(title):
    return json.loads((ROOT / "games" / title / "game.json").read_text())


def title_of(tag):
    titles = {settings(path.parent.name)["tag"]: path.parent.name for path in ROOT.glob("games/*/game.json")}
    if tag not in titles:
        raise ValueError(f"No game has the tag {tag!r}; there are: {', '.join(sorted(titles))}")
    return titles[tag]


def set_version(path, version):
    """Writes the number into game.json and leaves the rest of the file as it was."""
    parse(version)
    text, count = re.subn(r'("version":\s*)"[^"]*"', rf'\g<1>"{version}"', path.read_text())
    if count != 1:
        raise ValueError(f'{path} must have one "version"')
    path.write_text(text)


def plan(tag, kind):
    title = title_of(tag)
    game = settings(title)
    tags = subprocess.run(["git", "tag", "--list", f"{tag}-v*"], cwd=ROOT, capture_output=True, text=True,
                          check=True).stdout.split()
    version = next_version(game["version"], kind, released(tag, tags))
    profile = ROOT / "upstream/companions/packages" / title / "panel.json"
    return dict(title=title, version=version, tag=f"{tag}-v{version}",
                name=json.loads(profile.read_text())["name"])


def notes(title, version, name, archive, checksum):
    game = settings(title)
    update = f', update number {game["update_number"]}' if game["update_number"] else ""
    return f"""{name} companion {version} for [Asterwake](https://github.com/Link-248/asterwake).

Needs the game in version {game["game_version"]}{update} (`{title}`).

1. Download `{archive}` and copy it to the device.
2. In Asterwake, open **Settings → Appearance → Companion → Import companion package…** and choose it.
3. Start the game.

SHA-256: `{checksum}`
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    command = commands.add_parser("plan", help="Print the next release of a game, as name=value lines")
    command.add_argument("tag")
    command.add_argument("kind", choices=KINDS)
    command = commands.add_parser("set", help="Write a version into the game's game.json")
    command.add_argument("title")
    command.add_argument("version")
    command = commands.add_parser("notes", help="Print the text of a release")
    command.add_argument("title")
    command.add_argument("version")
    command.add_argument("name")
    command.add_argument("archive")
    command.add_argument("checksum")
    args = parser.parse_args()
    try:
        if args.command == "plan":
            print("\n".join(f"{key}={value}" for key, value in plan(args.tag, args.kind).items()))
        elif args.command == "set":
            set_version(ROOT / "games" / args.title / "game.json", args.version)
        else:
            print(notes(args.title, args.version, args.name, args.archive, args.checksum), end="")
    except ValueError as error:
        sys.exit(f"::error::{error}")


if __name__ == "__main__":
    main()
