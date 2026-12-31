# Style guide

The rules every companion in this repository follows, and how to give them to a new game.
The measurements come from Donkey Kong Bananza on the Ayaneo Pocket DS; check them again on each new game.

## Font

- Use the running game's own font. The package only names its file or archive (`font` in `game.json`);
  nothing of the font is copied.
- Glyphs are rasterized at an em of 72 px on a line of 40 units, which gives the size Banana Native
  draws for the same `text_scale`.
- Glyphs are drawn at 80% of their width (`GF_WIDTH` in `font/gamefont.h`), because the Bananza font is
  much wider than Android's, for which the layouts were made. This value is shared by all games: a game
  with a narrower or wider font may need it to become a per-game setting.
- Capitals sit in the vertical middle of the line.
- Atlas characters: ASCII, Latin-1, curly quotes, dashes, bullet, ellipsis and `›`. Text in another script
  needs its range added to `gf_wanted`.

## Sizes

- `text_scale` is a whole number. A fraction is rounded to the nearest one.
- A fixed button label is never shrunk on its own, so buttons with the same `text_scale` look the same.
- A label that does not fit is solved for all of them (font width or layout), not by shrinking one.
- A button whose text changes, and any text outside a button, may shrink down to `text_scale` 2.
- Different sizes that the original layout asks for are kept.

## Alignment

- A text with a box width is centred unless the layout says otherwise.
- A centred or right-aligned text becomes a widget of zero width anchored in its box. The box keeps its
  background and tap action.
- A text with a box height is centred vertically in it.

`tools/layout.py` applies the size and alignment rules to every page; no game needs to repeat them.

## Actions

Asterwake does not read `view_reset` or `show_page` from a module action, and passes it the tapped row only
when the action has `"argument": "$payload"`, which the build adds. `tools/actions.py` and
`compat/pages.h` stand in for them:

- A button that resets the view has a twin over it, shown only while the map was moved
  (`aw_moved`), which runs a `view_reset` action. That map is the one named under `tap_map`.
- A map whose action expects the tapped point (`map_payload`) is named in `game.json` under `tap_map`. It
  gets a tap area that only Asterwake shows, and `compat/maptap.h` turns the tapped point into the payload
  Banana Native sends. The reader says how many world units the map picture shows (`MAPTAP_SPAN`).
- An action that leads to a page is listed in `game.json` under `show_page`. The build fails when that list
  differs from the upstream layout.

## Drawing

`tools/drawing.py` rewrites what Asterwake draws differently:

- A map's bound picture (`image_bind`) goes on the map widget; Asterwake does not read it from the area.
- A label with a background and no text becomes a `rect`; Asterwake paints no background behind an empty
  label.
- A `rect` with no colour gets a clear one; Asterwake frames it in white otherwise.
- A `pill` `rect` becomes a `button`; Asterwake rounds a button but not a `rect`.

## Languages

- The companion follows the game's language. Without a translation for it, everything is in English, names included.
- Names of places and collectibles come from the game's messages in that language, never from our files.
- Our own texts are in `games/<title ID>/lang/<code>.tsv`: English, a tab, the translation. `{}` stands for a
  value. Lines are tried from top to bottom, so a longer pattern comes before a shorter one it contains.
- Use the game's official terms; look them up in its messages.
- Keep button labels short enough for the shared size: `check_fit.py` measures every language. Keep other texts
  about as long as the English ones, or they shrink.
- A new language is one more `.tsv` file and its entry in `game.json` under `languages`, which maps each
  `DM_LANG` code to the game's message files. Its letters must be in the font atlas (see Font).

The upstream glossary drops every letter outside ASCII. `compat/words_utf8.h` replaces it at compile time
with the upstream's own UTF-8 reader, without changing any upstream file.

## Adding a game

1. Check that the upstream package has a native reader for the game and note the exact game version it
   needs.
2. Create `games/<title ID>/reader.c`, using
   [the Bananza one](../games/040074A01BF12000/reader.c) as the model. When the game packs its fonts in an
   archive, set `GAMEFONT_MEMBER` to the font inside it; leave it out when the font is a file of its own.
   The reader must use zstd (`ZSTD_decompress`). A layout with no map that takes taps still defines
   `MAPTAP_SPAN`, with any value.
3. Create `games/<title ID>/game.json` with `name`, `version` (`1.0.0`), `tag` (the name its releases are
   tagged with), `game_version` (the version the game shows, such as `3.2.0`), `update_number` (the number of the update
   file, such as `v458752`), `font` (the `romfs:` path of the font or its archive), `languages`, `show_page` and
   `tap_map`, and a `lang/<code>.tsv` for each language. The reader must include `words_utf8.h` before the
   upstream reader, as the Bananza one does. Add the `tag` to the `game` options of
   [the release workflow](../.github/workflows/release.yml), and a `releases` link to the game's row in the
   [games table](../README.md#games).
4. Check that the upstream reader has the entry points `eden_dsmod_get_module` and
   `eden_dsmod_get_extensions` and publishes through `integer`, `number` and `string`. Anything published
   another way is not kept between frames.
5. Write the game's [test on the computer](testing.md#on-the-computer), then build and run the
   [tests](../README.md#tests), including `check_fit.py` with the game's own font.
6. On the device, import the package, open every page and take a screenshot of each. Compare with the
   upstream screenshots: no flicker, texts inside their boxes, buttons of one size.
7. Give each test build its own number: `tools/build.py <title ID> --ndk <dir> --version 1.0.1`.

The font code expects a zstd-compressed OpenType CFF font, obfuscated as in Bananza, by itself or inside a
SARC archive. Another game may store its font differently; then `font/gamefont.h` has to learn that format.
