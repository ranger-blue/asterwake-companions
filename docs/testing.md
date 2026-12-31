# Testing on a device

## Importing

Copy the archive to the device and import it in Asterwake under **Settings → Appearance → Companion → Import
companion package…**. A new build needs a new version, given with `--version`; a lower one can be imported over a higher one.

## Looking at it

- Screenshot each screen: `adb shell dumpsys SurfaceFlinger --display-id` lists the displays, and
  `adb exec-out screencap -p -d <id>` captures one.
- The log is `/sdcard/Android/data/dev.asterwake.android/files/logs/<title ID>-*.log`. The companion's lines
  hold `DSMod`, `page_bind` or `companion language`. A tap shows as `aux tap`, followed by the action it ran; an
  `aux tap` with no action after it reached nothing.
- Tap every button and compare the actions in the log with the taps made.

## Before the device

- Find the behaviour in the code of both hosts before changing anything: a symptom can have another cause than
  it suggests.
- Test what runs, not only what the build writes: see [On the computer](#on-the-computer).
- `tests/check_fit.py` measures the buttons only. A longer translation of any other text shrinks on screen, so
  look at it on the device.

## On the computer

Every folder in `games/` is run by `tests/smoke_test.c` with no code of its own: the module starts and the
layout's texts are on screen in each language, or in English for a game without a translation. It cannot see what the reader publishes, which needs the game's
state; the game's own test covers that.

`tests/test_module.py` compiles a game's staged module with the computer's C compiler and runs it, with no game
file and no device. For a new game:

1. Write `tests/<game>_test.c`, with [the Bananza one](../tests/module_test.c) as the model. It includes the
   staged reader by its upstream file name and [the fake host](../tests/fake_host.h), and gives a `duo_host` with
   the game's state.
2. Fill the reader's own state with made-up data instead of game files and memory. A host test shipped with the
   upstream package shows which fields matter.
3. Run frames with `visible()` and `hidden()`, which clear and call as Asterwake does.
4. Check that every button's action changes what it should, that values stay between the reader's publications
   and that the texts are in the language of `DM_LANG`.
5. Add the game to `tests/test_module.py`, which calls `staged.compile_test(folder, "<title ID>", source)`.

Linux links the maths library only when asked (`-lm`), which `tests/staged.py` does.

## What the Bananza card shows

- "Here" is within 4 units of the target; the distance is in three dimensions and the height is the target's
  minus DK's.
- The arrow has 16 directions on a map with north up. It does not turn with the camera, while the game's
  controls do.
- A target that only appears after the story is shown with its place although nothing is there yet.
