# 0001. A game is data

## Context

Each conversion wraps the upstream reader in Asterwake's layer. The wrapper, the pages each action opens, the
map that takes taps and the languages follow from the upstream sources and from the translation files.

## Decision

A game folder holds `game.json`, `lang/` when it is translated, plus `fixes.py`, headers and a load plan only when that game needs
them. `tools/wrapper.py` writes `reader.c`; the build reads pages and tapped map from the upstream layout.

The layer stays an adapter of plain C headers around the module and its host, and the changes to a layout stay a
sequence of functions over it. There is no plugin registry and no class hierarchy: with this many features they
would be more code than the calls they replace.

## Consequences

- A game cannot list pages or a tapped map other than the upstream ones.
- A layout with taps on two maps stops the build until the module can read both.
