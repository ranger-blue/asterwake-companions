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
- Test what runs, not only what the build writes. A module can be loaded on the computer with every host
  callback stubbed, to call `create`, `sample`, `tick` and `action` and print what it publishes.
- `tests/check_fit.py` measures the buttons only. A longer translation of any other text shrinks on screen, so
  look at it on the device.

## What the Bananza card shows

- "Here" is within 4 units of the target; the distance is in three dimensions and the height is the target's
  minus DK's.
- The arrow has 16 directions on a map with north up. It does not turn with the camera, while the game's
  controls do.
- A target that only appears after the story is shown with its place although nothing is there yet.
