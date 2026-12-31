"""Writes the reader.c of a staged package: the upstream reader between Asterwake's settings and layer."""


def source(game, translated):
    """"game" is its game.json. A translated game keeps the letters outside ASCII of its messages."""
    member = game.get("font_member")
    return "\n".join([
        "/* Written by tools/wrapper.py: the upstream reader behind Asterwake's compatibility layer */",
        *([f'#define GAMEFONT_MEMBER "{member}"'] if member else []),
        "#define STB_TRUETYPE_IMPLEMENTATION",
        *(['#include "words_utf8.h"'] if translated else []),
        "#define eden_dsmod_get_module upstream_get_module",
        "#define eden_dsmod_get_extensions upstream_get_extensions",
        '#include "upstream_reader.c"',
        "#undef eden_dsmod_get_module",
        "#undef eden_dsmod_get_extensions",
        "/* World units across one map picture, for taps on a map; unused without one */",
        f'#define MAPTAP_SPAN {game.get("map_span", 1)}',
        '#include "asterwake.h"', ""])
