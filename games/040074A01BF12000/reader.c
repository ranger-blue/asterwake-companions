/* The upstream Bananza reader, unchanged, behind Asterwake's compatibility layer */
#define GAMEFONT_MEMBER "scft/VDL-GigaG-ExtraBold.bfotf"
#define STB_TRUETYPE_IMPLEMENTATION
#include "words_utf8.h"
#define eden_dsmod_get_module upstream_get_module
#define eden_dsmod_get_extensions upstream_get_extensions
#include "upstream_reader.c"
#undef eden_dsmod_get_module
#undef eden_dsmod_get_extensions
/* The reader's own width of one map picture, for taps on the map */
#define MAPTAP_SPAN SPAN
#include "asterwake.h"
