# Asterwake companions

Second-screen companions for Switch 2 games in [Asterwake](https://github.com/Link-248/asterwake).

This is a fork of [Banana Native Companions](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions),
by Wick3dPhant0m, made for Banana Native. The original sources are a submodule and are not edited; what
Asterwake needs is added around them. The submodule downloads from a
[copy on GitHub](https://github.com/ranger-blue/BananaNative-Companions).

## Converting a companion

The games marked ☐ in the table below are waiting. People and agents are welcome to convert one.

**Read these first:**

| Document | What it tells you |
|---|---|
| [Adding a game](docs/style-guide.md#adding-a-game) | the steps, and the visual rules every companion follows |
| [Host differences](docs/host-differences.md) | what behaves differently from Banana Native, and how to handle it |
| [Game files](docs/game-files.md) | the game's font, messages, languages and lists |
| [To do](docs/todo.md) | what a conversion leaves out, and why |
| [Testing](docs/testing.md) | how to try a companion on a device and read the log |
| [Releasing](docs/releasing.md) | how a game gets a release and its version number |
| [Requirements](docs/requirements.md) | what a companion has to do, and the known limitations |

**Then:**

1. Pick a game you own, in the version its row names.
2. Use [the Bananza folder](games/040074A01BF12000/) as the model: `game.json` and `lang/`. The build writes
   the module's wrapper from them ([Adding a game](docs/style-guide.md#adding-a-game)).
3. Put what every game needs in `compat/`, `font/` or `tools/`, with a test in `tests/`. Keep `upstream/`
   unchanged.
4. Run the [tests](#tests), then try every page and button on a device.
5. Open a pull request, one game in each. Say which device, Asterwake version and game version you tried.
   Bring sources only: no archives, game files, fonts, saves or keys.

## Games

The conversion to Asterwake is in progress.

| Package | Runs on Asterwake | Game version | Update number | Features |
| --- | :---: | --- | --- | --- |
| [Donkey Kong Bananza](games/040074A01BF12000/) · [releases](https://github.com/ranger-blue/asterwake-companions/releases?q=donkey-kong-bananza) | ☑ | 3.2.0 | v458752 | Terrain and tunnel map, directions to missing bananas and fossils, banana list and layer progress. In English and Brazilian Portuguese |
| [Mario Kart World](games/0400C3F00006E000/) · [releases](https://github.com/ranger-blue/asterwake-companions/releases?q=mario-kart-world) | ☑ | 1.9.0 | v983040 | Course map with live rivals, position, lap times, gaps, coins, held items and the incoming item warning. In English and Brazilian Portuguese |
| [Splatoon Raiders](games/0400380020056000/) · [releases](https://github.com/ranger-blue/asterwake-companions/releases?q=splatoon-raiders) | ☑ | 1.1.0 | v65536 | Raid guide with enemy tactics, a suggested next raid, workshop plans ranked by what you own and a material shelf. In English, the language of the game here |
| [Super Mario Bros. Wonder](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions/src/branch/main/packages/040015100B514001/) | ☐ | 1.2.1 | — | Course cards, saved clears, a map to every 10-flower coin, Wonder Seed targets and the badges you have |
| [Pokémon Pokopia](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions/src/branch/main/packages/0400A3A01EE4C000/) | ☐ | 3.0.0 | — | Resident map, bag and box search, recipes, habitats you can build now, plans and the daily list |
| [Mario Kart 8 Deluxe](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions/src/branch/main/packages/0400152000022000/) | ☐ | 4.0.1 | — | Course map with live rivals, lap times, gaps, items and cup points, plus your trophies, Time Trials and kart parts |
| [Super Mario Odyssey](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions/src/branch/main/packages/0400000000010000/) | ☐ | 1.4.1 | — | Every Moon on the kingdom maps, Moons and regional coins you have, and what Crazy Cap still sells |

Each companion reads the running game and its own files, so it works with the listed game version only.

## Use

1. [Build](#build) the archive of a game marked above.
2. Copy the `.dsmod.zip` to the device.
3. In Asterwake, open **Settings → Appearance → Companion → Import companion package…** and choose it.
4. Start the game. The companion shows on the second screen, in the game's language when it has a
   translation for it and in English otherwise.

Use only native modules you trust. They run with the app's permissions.

## Build

Use Python 3 and the Android NDK.

```sh
git submodule update --init
python3 tools/build.py 040074A01BF12000 --ndk "$ANDROID_NDK_HOME"
```

The archive is written to `dist/`. Asterwake ignores an archive with the installed version, so give each
test build its own number with `--version`. `version` in `game.json` belongs to the
[releases](docs/releasing.md). The packages contain no game assets or saves.

## Tests

```sh
python3 -m unittest discover -s tests
```

The tests need a C compiler. They run the whole module on the computer, with made-up stage data and a host
that behaves like Asterwake, and check every folder in `games/`. Every pull request runs them and builds
every game.

`tests/font_dump.c` runs the font code on a font file taken from your own copy of the game; for a font
packed in an archive, build it with the reader's `-DGAMEFONT_MEMBER`. `tests/check_fit.py` then measures every fixed button label against its button:

```sh
python3 tests/check_fit.py dist/<archive>.dsmod.zip <glyphs written by font_dump>
```

## Layout

| Path | What it holds |
|---|---|
| `games/<title ID>/` | `game.json`, and only when the game needs them: `fixes.py` with its headers, and a [load plan](docs/host-differences.md#load-plans) |
| `games/<title ID>/lang/` | the translations |
| `games/<title ID>/upstream_texts.txt` | the strings of the original reader, so that a change in them is seen |
| `compat/` | what Asterwake needs from a module written for Banana Native |
| `font/` | the running game's own font, drawn on the device |
| `tools/` | the build, and what it changes in the layout for Asterwake |
| `tools/fixes.py` | applies each game's `fixes.py` to the staged copy; the build stops if the original code changed |
| `upstream/` | the original companions |
| `third_party/` | `stb_truetype`, and the [Banana Native files](third_party/banana-native/) the module builds against |
| `.github/workflows/` | the checks of a pull request, and the [releases](docs/releasing.md) |

## Updating from the original

The original server refuses downloads from GitHub's machines now and then, so the builds take nothing from
it. To take in what the author published, copy it to GitHub first, then move the submodule:

```sh
git clone --bare https://git.eden-emu.dev/Wick3dPhant0m/BananaNative-Companions.git /tmp/companions.git
git -C /tmp/companions.git push https://github.com/ranger-blue/BananaNative-Companions.git main
git submodule update --remote upstream/companions
```

The [Banana Native files](third_party/banana-native/) are copied by hand from a clone of
[Banana Native](https://git.eden-emu.dev/Wick3dPhant0m/BananaNative), with the commit they come from written
in their README.

Build and test again. When a test says that a reader's strings changed, translate the new ones and run
`python3 tools/texts.py <title ID>`. The wrapper depends on the two entry points `eden_dsmod_get_module` and
`eden_dsmod_get_extensions`, and on the reader publishing through `integer`, `number` and `string`.

## Credits

The companions are the work of Wick3dPhant0m. They and this repository are under the [MIT licence](LICENSE).
`third_party/stb_truetype.h` is Sean Barrett's, public domain. No game data belongs in this repository.
