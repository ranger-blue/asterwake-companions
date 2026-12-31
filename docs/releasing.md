# Releasing

Each game has its own releases, tagged `<tag>-v<version>`, with the `tag` of its `game.json`, such as
`donkey-kong-bananza-v1.0.0`. A release holds the `.dsmod.zip` and its `SHA256SUMS`. The `releases` link of a
game in the [games table](../README.md#games) lists its releases, newest first.
The release GitHub marks as **Latest** is the last one published, of whichever game.

## Making a release

1. Try the companion of `main` on a device.
2. On GitHub, open **Actions → Release → Run workflow**, on `main`. Choose the game and the step:

   | Step | From 1.4.3 | For |
   |---|---|---|
   | patch | 1.4.4 | fixes |
   | minor | 1.5.0 | new features |
   | major | 2.0.0 | a change that breaks what people had |

3. When the build is done, open the run, **Review deployments**, mark `release` and approve.
4. Pull `main`: a release after the first one commits the new number to `game.json`.

The first release of a game is 1.0.0, whatever the step.

## What the workflow checks

- The number in `game.json` is the last released one, or already the new one. Anything else stops the run
  before the build, so do not edit `version` by hand.
- The tests pass on the sources of the run.
- A release that exists is not overwritten.
- When `main` moved while the run waited for approval and the number has to be committed, nothing is
  published: run it again.

A published tag cannot be moved or deleted, and the history it points to has to stay: `main` is no longer
rewritten after the first release.

## Checking a download

```sh
shasum -a 256 -c SHA256SUMS
gh attestation verify <file>.dsmod.zip --repo ranger-blue/asterwake-companions
```

## Repository settings

- Environment `release`: `ranger-blue` as required reviewer, `main` as the only branch that can use it.
- A tag ruleset on `*-v*` that blocks updates and deletions. Creating stays open, because the workflow
  creates the tags.
