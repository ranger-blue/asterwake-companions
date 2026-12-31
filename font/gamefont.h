#pragma once
/* Draws the running game's own font for Asterwake. The package names the game's font archive as its
   "font"; the host hands those bytes to the module, which answers with glyph metrics and an atlas.
   Nothing of the font is stored in the package.
   Needs ZSTD_decompress, and GAMEFONT_MEMBER when the game packs its fonts in an archive: the font
   inside it. Without it the file the package names is the font itself. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "duo_abi.h"
#include "stb_truetype.h"

/* The host draws a text of scale s on a line of 5*s units, and Banana Native draws it with an em of 9*s.
   The glyphs are made at 72 px, so the line height that gives the same size is 72*5/9. */
enum { GF_WIDTH = 80, GF_EM = 72, GF_LINE = 40, GF_FIRST = 0x20, GF_LAST = 0x203a, GF_ATLAS = 1024, GF_PAD = 2, GF_STEM = 12, GF_FAINT = 128 };
#define GF_HASH UINT64_C(0x2f8a1c6d94b7e053)

typedef struct { uint16_t x,y,w,h; int16_t bearing_x,bearing_y; uint16_t advance; } gf_glyph;
typedef void (*gf_sink)(void *,uint32_t,uint32_t,const gf_glyph *,uint32_t);
typedef struct {
    uint32_t version,size;
    uint64_t hash;
    duo_bool (*decode_font)(void *,const uint8_t *,size_t,void *,gf_sink);
} gf_extensions;

static gf_glyph gf_glyphs[GF_LAST-GF_FIRST+1];
static uint8_t *gf_pixels;

static uint32_t gf_be32(const uint8_t *p) { return (uint32_t)p[0]<<24|p[1]<<16|p[2]<<8|p[3]; }
#ifdef GAMEFONT_MEMBER
static uint32_t gf_le32(const uint8_t *p) { return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24; }
static uint16_t gf_le16(const uint8_t *p) { return (uint16_t)(p[0]|p[1]<<8); }

/* A member of a little-endian SARC */
static const uint8_t *gf_member(const uint8_t *a,size_t n,const char *want,size_t *len) {
    if (n<0x20 || memcmp(a,"SARC",4)) return NULL;
    size_t sfat=gf_le16(a+4), data=gf_le32(a+12);
    if (sfat+12>n || memcmp(a+sfat,"SFAT",4)) return NULL;
    size_t count=gf_le16(a+sfat+6), names=sfat+12+count*16+8;
    if (names>n) return NULL;
    for (size_t i=0;i<count;i++) {
        const uint8_t *e=a+sfat+12+i*16;
        size_t at=names+(gf_le32(e+4)&0xffffff)*4, begin=data+gf_le32(e+8), end=data+gf_le32(e+12);
        if (at+strlen(want)+1>n || strcmp((const char *)a+at,want)) continue;
        if (begin>end || end>n) return NULL;
        *len=end-begin;
        return a+begin;
    }
    return NULL;
}
#endif
/* The game stores its outline fonts XORed word by word after an 8-byte header. The key follows from
   the first word of every OpenType font with CFF outlines, "OTTO", so none is stored here. */
static uint8_t *gf_open(const uint8_t *src,size_t n,size_t *len) {
    if (n<16 || n%4) return NULL;
    uint32_t key=gf_be32(src+8)^0x4f54544f, size=gf_be32(src+4)^key;
    if (size>n-8 || size+4<n-8) return NULL;
    uint8_t *font=malloc(n-8);
    if (!font) return NULL;
    for (size_t i=8;i<n;i+=4) {
        uint32_t w=gf_be32(src+i)^key;
        font[i-8]=w>>24; font[i-7]=w>>16; font[i-6]=w>>8; font[i-5]=w;
    }
    *len=size;
    return font;
}
static bool gf_wanted(int c) {
    static const int extra[]={0x2013,0x2014,0x2018,0x2019,0x201c,0x201d,0x2022,0x2026,0x2039,0x203a};
    if ((c>=0x20 && c<0x7f) || (c>=0xa0 && c<=0xff)) return true;
    for (size_t i=0;i<sizeof extra/sizeof *extra;i++) if (extra[i]==c) return true;
    return false;
}
/* The host shrinks a glyph by taking single texels, the first of them on its left edge. A glyph that
   is one thin stem comes out grey when that edge is mostly empty, so it is drawn again with the edge
   on a whole texel. It keeps its place in the atlas and on the line. */
static void gf_sharpen(const stbtt_fontinfo *info,int c,float sx,float sy,uint8_t *out,int w,int h) {
    int left=0;
    for (int row=0;row<h;row++) if (out[(size_t)row*GF_ATLAS]>left) left=out[(size_t)row*GF_ATLAS];
    if (w>GF_STEM || left>=GF_FAINT) return;
    int fx0;
    if (!stbtt_GetCodepointBox(info,c,&fx0,NULL,NULL,NULL)) return;
    float shift=ceilf(fx0*sx)-fx0*sx;
    int x0,y0,x1,y1;
    stbtt_GetCodepointBitmapBoxSubpixel(info,c,sx,sy,shift,0,&x0,&y0,&x1,&y1);
    for (int row=0;row<h;row++) memset(out+(size_t)row*GF_ATLAS,0,w);
    stbtt_MakeCodepointBitmapSubpixel(info,out,x1-x0<w?x1-x0:w,h,GF_ATLAS,sx,sy,shift,0,c);
}
static bool gf_build(const uint8_t *font) {
    stbtt_fontinfo info;
    if (!stbtt_InitFont(&info,font,stbtt_GetFontOffsetForIndex(font,0))) return false;
    if (!gf_pixels && !(gf_pixels=malloc((size_t)GF_ATLAS*GF_ATLAS*4))) return false;
    uint8_t *cover=calloc(GF_ATLAS,GF_ATLAS);
    if (!cover) return false;
    float scale=stbtt_ScaleForMappingEmToPixels(&info,GF_EM);
    /* The layouts were drawn for Android's font, and this game's is wider */
    float narrow=scale*GF_WIDTH/100;
    int x0,y0,x1,y1;
    stbtt_GetCodepointBitmapBox(&info,'H',scale,scale,&x0,&y0,&x1,&y1);
    /* Lowers the glyphs so that capitals sit in the middle of the host's line */
    int drop=(-y0-GF_LINE)/2;
    int x=GF_PAD,y=GF_PAD,row=0;
    bool ok=true;
    memset(gf_glyphs,0,sizeof gf_glyphs);
    for (int c=GF_FIRST;c<=GF_LAST && ok;c++) {
        if (!gf_wanted(c)) continue;
        int advance,left;
        stbtt_GetCodepointHMetrics(&info,c,&advance,&left);
        stbtt_GetCodepointBitmapBox(&info,c,narrow,scale,&x0,&y0,&x1,&y1);
        int w=x1-x0,h=y1-y0;
        if (x+w+GF_PAD>GF_ATLAS) { x=GF_PAD; y+=row+GF_PAD; row=0; }
        if (y+h+GF_PAD>GF_ATLAS) { ok=false; break; }
        if (w>0 && h>0) {
            uint8_t *out=cover+(size_t)y*GF_ATLAS+x;
            stbtt_MakeCodepointBitmap(&info,out,w,h,GF_ATLAS,narrow,scale,c);
            gf_sharpen(&info,c,narrow,scale,out,w,h);
        }
        gf_glyphs[c-GF_FIRST]=(gf_glyph){x,y,w>0?w:0,h>0?h:0,x0,-y0-drop,(uint16_t)(advance*narrow+.5f)};
        x+=w+GF_PAD;
        if (h>row) row=h;
    }
    for (size_t i=0;i<(size_t)GF_ATLAS*GF_ATLAS;i++) {
        memset(gf_pixels+i*4,255,3);
        gf_pixels[i*4+3]=cover[i];
    }
    free(cover);
    return ok;
}
static duo_bool gamefont_decode(void *instance,const uint8_t *bytes,size_t size,void *receiver,gf_sink sink) {
    (void)instance;
    enum { ARCHIVE = 32<<20 };
    uint8_t *archive=malloc(ARCHIVE);
    if (!archive) return 0;
    size_t n=ZSTD_decompress(archive,ARCHIVE,bytes,size), len=0, font_len=0;
#ifdef GAMEFONT_MEMBER
    const uint8_t *member=n<=ARCHIVE?gf_member(archive,n,GAMEFONT_MEMBER,&len):NULL;
#else
    const uint8_t *member=n<=ARCHIVE?archive:NULL;
    len=n;
#endif
    uint8_t *font=member?gf_open(member,len,&font_len):NULL;
    bool ok=font && gf_build(font);
    free(font);
    free(archive);
    if (ok) sink(receiver,GF_LINE,GF_FIRST,gf_glyphs,GF_LAST-GF_FIRST+1);
    return ok;
}
static duo_bool gamefont_atlas(void *dst,duo_pixels send) {
    if (!gf_pixels) return 0;
    send(dst,GF_ATLAS,GF_ATLAS,gf_pixels,(size_t)GF_ATLAS*GF_ATLAS*4);
    return 1;
}
const gf_extensions *eden_dsmod_get_font_extensions(uint32_t version,uint64_t hash) {
    static const gf_extensions ext={1,sizeof ext,GF_HASH,gamefont_decode};
    return version==1 && hash==GF_HASH?&ext:NULL;
}
