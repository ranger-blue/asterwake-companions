/* The upstream Mario Kart World reader, unchanged but for tools/fixes.py, behind Asterwake's compatibility
   layer. The game's font is a file of its own, so there is no GAMEFONT_MEMBER. */
#define STB_TRUETYPE_IMPLEMENTATION
#include "words_utf8.h"
#define eden_dsmod_get_module upstream_get_module
#define eden_dsmod_get_extensions upstream_get_extensions
#include "upstream_reader.c"
#undef eden_dsmod_get_module
#undef eden_dsmod_get_extensions
/* No map takes taps here, so this span is never used */
#define MAPTAP_SPAN 1
#include "asterwake.h"
