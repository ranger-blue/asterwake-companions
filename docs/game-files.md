# A game's files

The companion reads the font, the messages and the lists from the running game. Analysis may read them from your
own copy of the game, in a folder outside the repository. Nothing extracted from a game goes into the repository
or a package.

The details below are Donkey Kong Bananza's. Check each of them on another game.

## Font

- `romfs:/Font/Font.Nin_Ounce_NVN2.bfarc.zs` is a zstd-compressed SARC archive.
- Its `scft/*.bfotf` and `*.bfttf` members are XORed word by word after an 8-byte header:
  `key = word2 ^ 'OTTO'` (`0x00010000` for TrueType), `size = word1 ^ key`.
- The interface font, `VDL-GigaG-ExtraBold.bfotf`, holds Latin, Russian, kana and kanji. It has no Hangul or
  Thai, and only part of the Chinese and Polish letters. `tt1154c_.bfttf` holds Latin, Polish and Russian.
  Korean and Chinese have archives of their own.

## Messages

- `Mals/<region and language>.Product.<version>.sarc.zs`, for example `USen` for English and `USpt` for
  Brazilian Portuguese. The update's file has the higher number.
- The game's language reaches the module as `DM_LANG`: `ja en-US en-GB fr fr-CA de it es es-419 nl pt pt-BR ru
  ko zh-Hans zh-Hant pl th`. Unset means `en-US`.
- To find the game's own term, look up the label of the English text and read the same label in the other
  language.

## Lists

- `BananamondInfoList` names every banana of a layer. `IsOpenAfterClear` marks those that only appear after the
  story, which in Ingot Isle's cave is all of them.
- The save names each flag by a hash of its path, such as `BananamondList.<guid>.IsBroken`.

To check a total the companion shows, build the upstream loader on the computer against the game's files and
count the entries.

## One file from a `.nup` on the device

`dm/tools/nup.py` in Asterwake gives a file's offset and size from the index (`record()`). Only that range needs
to be read:

```sh
adb exec-out "dd if='<game>.nup' iflag=skip_bytes,count_bytes skip=<offset> count=<size> 2>/dev/null" > file.zs
```
