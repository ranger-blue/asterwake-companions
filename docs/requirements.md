# Requirements

Asterwake companions makes the packages of
[Banana Native Companions](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions) work in
[Asterwake](https://github.com/Link-248/asterwake). The visual rules are in the [style guide](style-guide.md). See also how the two
[hosts differ](host-differences.md), what is read from [a game's files](game-files.md) and how to
[test on a device](testing.md).

## Functional requirements

| ID | Requirement |
|---|---|
| FR1 | A build takes a title ID and writes a `.dsmod.zip` that Asterwake imports. |
| FR2 | The module offers the entry points Asterwake requires, including `tick` and `configure`. |
| FR3 | A published value stays on screen until the reader publishes another one: the second screen does not flicker. |
| FR4 | Texts use the running game's own font, read on the device from the game's files. |
| FR5 | Centred and right-aligned texts sit in their boxes, horizontally and vertically. |
| FR6 | Fixed button labels keep the size the layout asks for and fit their buttons. |
| FR7 | Texts that change, and texts outside buttons, shrink when they would not fit their box. |
| FR8 | A build takes the version of `game.json`, or another one for a test build, because Asterwake ignores an archive with the installed version. |
| FR9 | The companion uses the language the game runs in (`DM_LANG`), and English when it has no translation for it. |
| FR10 | In a translated language, every text is translated, and the names come from the game's own messages in that language. Brazilian Portuguese is translated. |
| FR11 | Names keep every letter of the language, accents included. |
| FR12 | Choosing a banana or a layer selects that one, and it and going back to DK open the map page. |
| FR13 | "Center on DK" brings a dragged or zoomed map back; with the map in place, it returns to DK's floor. |
| FR14 | The map shows the terrain, and boxes and list rows have their backgrounds. |
| FR15 | A layer's list holds every banana the game's files give it. |
| FR16 | A tap on the map picks the marker under it, or puts a pin there. |
| FR17 | Each game has its own releases. The version follows the last release by one step, starting at 1.0.0. |
| FR18 | A release is published only after the owner approves it, with a checksum and a build attestation, and is never overwritten. |
| FR19 | The package carries the licences of its code: this repository's, Banana Native's and zstd's. |
| FR20 | In Mario Kart World, the board shows the course map with the racers, the position, the lap times and the gaps. |
| FR21 | In Mario Kart World, the board shows the coins, the held and reserve items and the incoming item warning. |
| FR22 | In Splatoon Raiders, the report shows the raid with its enemies and tactics, a suggested next raid, the workshop plans and the materials owned. |

## Non-functional requirements

| ID | Requirement |
|---|---|
| NFR1 | The original companions are a submodule, the Banana Native files are copies, and neither is edited; a fix that cannot be made from outside goes to the staged copy (a game's `fixes.py`). |
| NFR2 | What every game needs is shared code (`compat/`, `font/`, `tools/`). A game folder holds its settings, translations and what that game alone needs; the build writes its wrapper and reads from the upstream layout what it says. |
| NFR3 | The layouts stay usable by Banana Native: a placed text has the same position in both hosts, and each button runs its own action. |
| NFR4 | No game data, key or font is stored in the repository or in a package. |
| NFR5 | A build never overwrites an existing archive. |
| NFR6 | For a translated game, a build fails when a fixed text of the layout has no translation, and the tests fail when a text of the reader has none. |

## Verified configuration

| Item | Value |
|---|---|
| Device | Ayaneo Pocket DS, lower screen |
| App | Asterwake 2.0.5 |
| Game | Donkey Kong Bananza (`040074A01BF12000`), version 458752 |
| Game | Mario Kart World (`0400C3F00006E000`), version 983040 |
| Game | Splatoon Raiders (`0400380020056000`), version 65536 |

NFR3 is a design goal: the packages have not been run in Banana Native.

## Known limitations

- Asterwake runs one action per tap. With the map moved and another floor on screen, "Center on DK" takes
  two taps. Choosing a banana or a layer keeps the map's pan and zoom.
- What "Mark here" notes is lost when the game closes.
- "After the story" is what the game's list says about a banana; it stays once the story is finished.
- Mario Kart World's coins, items and warning need the 1.9.0 build named in its `load_plan.json`.
- Splatoon Raiders has no Brazilian Portuguese: its companion is in English.
- Asterwake ignores the layouts for other screen shapes, so the lower screen has black side bars.

## Threat model

A package carries native code that runs inside Asterwake, with the app's permissions. The module reads
the game's memory and the game's font archive. A package with a [load plan](host-differences.md#load-plans)
also patches the running game's code.

| STRIDE | Abuse case | Control |
|---|---|---|
| Spoofing | A package from someone else uses the same name. | Build from source, or take packages only from a source you trust. |
| Tampering | The module inside an archive is replaced. | Asterwake checks the module against the `sha256` in `package.json`. This does not protect against an archive whose hash was rewritten too. |
| Tampering | An upstream update brings unwanted code. | Review the submodule diff, and the diff of the copied files, before building. |
| Tampering | A load plan patches the game with code that does harm. | The plan is built from `pane_feed.s`, short enough to review. Asterwake applies it only to the build it names, with the expected instruction in place, and refuses system instructions and supervisor calls. |
| Denial of service | A load plan breaks the running game. | The code keeps the registers, flags and stack it uses, and writes only inside the mailbox. It has no automated test on the computer. |
| Repudiation | A build cannot be traced to its sources. | The submodule pins the companions' commit; `third_party/banana-native/README.md` names the other one. |
| Information disclosure | Game files end up in the repository or in a package. | NFR4; `build/` and `dist/` are ignored by Git. |
| Denial of service | A malformed font archive crashes the module. | The archive offsets and sizes are bounds-checked in `font/gamefont.h`. `stb_truetype` does not check offsets inside the font, so the font must come from the user's own game. Neither has an automated test. |
| Elevation of privilege | The module does more than read the game. | The added code is small and reviewable; upstream code is reviewed on update. |

## Personal data

The packages collect, store and send no personal data.
