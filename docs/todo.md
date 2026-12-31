# To do

What the conversions leave out, and why.

## Mario Kart World

- [x] **Coins, held item, reserve item and incoming item warning.** The reader takes them from the panes the
  game draws, which Asterwake does not list; a [load plan](host-differences.md#load-plans) makes the list.

## Every game

- [ ] **Screen shapes other than the layout's own.** Asterwake ignores a manifest's `layouts`, so a lower
  screen of another shape has black side bars. The packages carry a 4:3 layout that a build could put in the
  base one's place, for the screens of that shape. That layout relies on `clip`, which Asterwake ignores, so
  the zoomed map would need care.
- [ ] **Other languages.** The companions are in English and Brazilian Portuguese. The font code draws the
  letters of Western European languages only, so Japanese, Korean, Chinese, Thai, Russian and Polish need
  more glyphs first.
