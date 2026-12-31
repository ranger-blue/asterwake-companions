/* Prints each code point given as an argument that the module's font code leaves out of its atlas. */
#define STB_TRUETYPE_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }
#include "gamefont.h"

int main(int argc,char **argv) {
    for (int i=1;i<argc;i++) {
        int c=atoi(argv[i]);
        if (c>GF_LAST || !gf_wanted(c)) printf("U+%04X\n",c);
    }
    /* The functions only the host calls */
    (void)gamefont_atlas;
    return 0;
}
