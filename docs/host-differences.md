# Banana Native modules in Asterwake

Asterwake embeds the Eden Duo companion runtime and runs the module inside the game process
(`dm/host/companion.c`), so the module reads `DM_LANG` and `DM_SAVE` from the environment. Each row was found
in the code of the two hosts; check it against the current code before relying on it.

| Symptom in Asterwake | Cause | Where it is handled |
|---|---|---|
| Black screen with a few dots | The module entry `tick` and the extension `configure` are required | `compat/asterwake.h` |
| The screen flickers | Values are cleared every frame. Each visible frame calls `sample` and then `tick`; a hidden screen calls `tick` alone. The reader publishes on one frame in eight | `compat/kept.h`; `tick` writes again only on a hidden screen or for a reader with a `tick` of its own |
| Text off centre | Alignment defaults to left; `center` centres on `rect.x`; vertical centring is `text_center_h`; `text_scale` is a whole number | `tools/layout.py` |
| A 5 px pixel font | There is no font unless the manifest sets `font` and the module offers the font extensions (`font_atlas: module:font-atlas`) | `font/gamefont.h` |
| Accented letters vanish | The upstream `message()` in `companions/common/words.h` replaces every character above 126 with a space | `compat/words_utf8.h` |
| A reset button does not reset the view | `view_reset` on a module action is ignored | `tools/actions.py` |
| A button does not change page | `show_page` on a module action is ignored; pages change through `page_binds`, on the rising edge | `compat/pages.h`, one pulse per page |
| Every list row picks the first item | The tapped row reaches the module only with `"argument": "$payload"` | `tools/actions.py` |
| A tap on the map does nothing | `map_payload` is not read | `tools/actions.py`, `compat/maptap.h` |
| The map has no terrain (log: `map geometry '' missing`) | `image_bind` is read from the map widget, not from the map area | `tools/drawing.py` |
| No box behind a status, no row background | The `bg` of a label with no text is not painted; a `rect` is | `tools/drawing.py` |
| White border around every box | A `rect` with no `color` is framed in white | `tools/drawing.py` |
| Square where a circle or a capsule was | `pill` rounds a button or a label's own box, not a `rect` | `tools/drawing.py` makes it a `button` |
| No coins, held items or incoming warning (Mario Kart World) | There is no list of the panes the game draws (`__ui2d_next`) | [A load plan](#load-plans) and `compat/pane_feed.h` |
| `l` and `i` grey in small text | A glyph is shrunk by taking single texels, the first on its left edge | `font/gamefont.h` draws a thin glyph with that edge on a whole texel |
| Black side bars | The `layouts` of other screen shapes are ignored | Not handled |

Both hosts read colours as `#AARRGGBB`, draw the map with +y up and run one action per tap.
`view_reset_bind` works only for `pan_zoom` widgets that are not maps. A widget hidden by `need_bind` or
`hide_bind` is neither drawn nor tappable.

## Keeping Banana Native behaviour

The packages change nothing that Banana Native reads, or add what only Asterwake shows:

- A value only Asterwake publishes, such as `@map_view_w:<area>`, is unknown to Banana Native, so a widget that
  has it as `need_bind` stays hidden there. The tap area of the map works this way.
- Banana Native ignores `hide_bind` without `hide_eq` or `keep_min` / `keep_max`: such a widget is always shown.
- Banana Native runs `view_reset` actions.
- The twin of a button that resets the view waits for `aw_moved`, which stays 0 in Banana Native. Asterwake
  sets its own `view_custom:<map id>` after the module ran, so `compat/maptap.h` compares `@view_zoom`,
  `@view_pan_x` and `@view_pan_y` of the map that takes taps and publishes `aw_moved` from them.

## Fixing upstream code

In order of preference:

1. Wrap an entry point: the `reader.c` that `tools/wrapper.py` writes renames `eden_dsmod_get_module` and `eden_dsmod_get_extensions`.
2. Replace a header function at compile time: include the system headers first, rename the function with a
   macro while including its header, then define it (`compat/words_utf8.h`).
3. Replace the exact upstream text in the staged copy (the game's `fixes.py`), when the function is used inside the
   header that defines it. The build stops if the text changed.

## Upstream reader: the first string of a file reads as missing

`field()` (`companions/common/archive.h`) returns 0 both for a missing entry and for string index 0, and the
Bananza reader's `prop()` tests the value. The entry that holds the file's first string is dropped, which in the
banana lists is one banana of every layer. `games/040074A01BF12000/byml_text.h` replaces `prop()`. Look for
`v?by_string(...)` on a `field()` result in the reader of a new game.

## Load plans

A package can carry a patch of the running game's code, which Asterwake applies when the game starts. A game
asks for one with `load_plan.json` (the build it is for, the instruction it replaces and the size of the
mailbox) and `pane_feed.s` (the code) in its folder; `tools/load_plan.py` puts both together.

- The patch holds for one build of the game. On any other one Asterwake leaves the game untouched, and what
  depends on the patch stays hidden.
- The package's code may hold no system instruction or supervisor call: `dmb` is refused, `stlr` is not. The
  build stops on one.
- Asterwake refuses a patch of an instruction its own widescreen code already changed, so the patch goes next
  to it.
- The code writes to the mailbox, memory that the game and the module both reach, and branches back.
