/* Runs the module's font code on the file a game.json names: font_dump <file> <glyphs> <atlas>
   For a font packed in an archive, build it with the reader's -DGAMEFONT_MEMBER. */
#define STB_TRUETYPE_IMPLEMENTATION
#include <assert.h>
#include <stdio.h>
extern size_t ZSTD_decompress(void *,size_t,const void *,size_t);
#include "gamefont.h"
static FILE *out;
static void glyphs(void *r,uint32_t line,uint32_t first,const gf_glyph *g,uint32_t n) {
    for (uint32_t i=0;i<n;i++) if (g[i].advance)
        fprintf(out,"%u %u %u %u %u %d %d %u\n",first+i,g[i].x,g[i].y,g[i].w,g[i].h,g[i].bearing_x,g[i].bearing_y,g[i].advance);
}
static void atlas(void *dst,uint32_t w,uint32_t h,const uint8_t *px,size_t n) { fwrite(px,1,n,dst); }
int main(int argc,char **argv) {
    assert(argc==4);
    static uint8_t in[8<<20];
    FILE *f=fopen(argv[1],"rb"); size_t n=fread(in,1,sizeof in,f); fclose(f);
    out=fopen(argv[2],"w");
    assert(gamefont_decode(NULL,in,n,NULL,glyphs));
    fclose(out);
    out=fopen(argv[3],"wb"); assert(gamefont_atlas(out,atlas)); fclose(out);
    return 0;
}
