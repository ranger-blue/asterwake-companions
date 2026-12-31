#pragma once
/* Puts the texts the reader publishes in the game's language, and asks for the game's messages in
   that language. A language without a translation stays in English.
   The phrases come from i18n_table.h, which tools/translations.py writes from games/<id>/lang/. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "duo_abi.h"

/* "{}" stands for any run of characters, which is translated by itself */
typedef struct { const char *english,*translated; } Phrase;
typedef struct { const char *code,*messages; const Phrase *phrases; size_t count; } Language;
/* A text the layout would otherwise carry, published so that it can be translated */
typedef struct { const char *key,*english; } Label;
#include "i18n_table.h"

enum { I18N_HOLES = 4, I18N_TEXT = 200 };

/* The game is given DM_LANG, so the companion follows it */
static const Language *i18n_find(const char *code) {
    if (code) for (size_t i=0;i<sizeof i18n_languages/sizeof *i18n_languages;i++)
        if (!strcmp(i18n_languages[i].code,code)) return i18n_languages+i;
    return NULL;
}
/* The number of holes filled, or -1 when the text does not match */
static int i18n_match(const char *pattern,const char *text,const char **from,size_t *size) {
    const char *hole=strstr(pattern,"{}");
    if (!hole) return strcmp(pattern,text)?-1:0;
    if (strncmp(text,pattern,(size_t)(hole-pattern))) return -1;
    text+=hole-pattern;
    int holes=0;
    while (hole) {
        const char *fixed=hole+2,*next=strstr(fixed,"{}"),*at=NULL;
        size_t n=next?(size_t)(next-fixed):strlen(fixed);
        if (!next) {
            size_t left=strlen(text);
            if (left>=n && !strcmp(text+left-n,fixed)) at=text+left-n;
        } else for (const char *c=text;*c && !at;c++) if (!strncmp(c,fixed,n)) at=c;
        if (!at || holes==I18N_HOLES) return -1;
        from[holes]=text;
        size[holes++]=(size_t)(at-text);
        text=at+n;
        hole=next;
    }
    return holes;
}
static void i18n_translate(const Language *language,const char *text,char *out,size_t cap,int depth) {
    for (size_t i=0;language && depth<3 && i<language->count;i++) {
        const char *from[I18N_HOLES];
        size_t size[I18N_HOLES];
        int holes=i18n_match(language->phrases[i].english,text,from,size);
        if (holes<0) continue;
        size_t o=0;
        int used=0;
        for (const char *p=language->phrases[i].translated;*p && o+1<cap;) {
            if (p[0]=='{' && p[1]=='}' && used<holes) {
                char part[I18N_TEXT],done[I18N_TEXT];
                snprintf(part,sizeof part,"%.*s",(int)size[used],from[used]);
                used++;
                i18n_translate(language,part,done,sizeof done,depth+1);
                int n=snprintf(out+o,cap-o,"%s",done);
                o+=(size_t)n<cap-o?(size_t)n:cap-o-1;
                p+=2;
            } else out[o++]=*p++;
        }
        out[o]=0;
        return;
    }
    snprintf(out,cap,"%s",text);
}

static const Language *i18n_language;
static duo_host i18n_real,i18n_wrapped;

static void i18n_string(void *ctx,const char *key,const char *value) {
    char out[I18N_TEXT];
    i18n_translate(i18n_language,value,out,sizeof out,0);
    i18n_real.string(ctx,key,out);
}
/* The reader names the English messages. The game's own language is tried first. */
static size_t i18n_rom(void *ctx,const char *path,uint64_t offset,void *dst,size_t n) {
    /* One archive per language, "Mals/USen.*", or one folder, "Mals/USen/" */
    const char *english=strstr(path,"Mals/USen");
    if (i18n_language && english) {
        char local[256];
        snprintf(local,sizeof local,"%.*sMals/%s%s",(int)(english-path),path,i18n_language->messages,
                 english+strlen("Mals/USen"));
        size_t got=i18n_real.rom(ctx,local,offset,dst,n);
        if (got) return got;
    }
    return i18n_real.rom(ctx,path,offset,dst,n);
}
static void i18n_start(const duo_host *h) {
    const char *code=getenv("DM_LANG");
    i18n_language=i18n_find(code);
    if (h->log) {
        char line[96];
        snprintf(line,sizeof line,"companion language: %s (game: %s)",i18n_language?i18n_language->code:"English",code?code:"not set");
        h->log(h->ctx,1,line);
    }
}
/* The host as the reader should see it */
static const duo_host *i18n_host(const duo_host *h) {
    i18n_real=*h;
    i18n_wrapped=*h;
    i18n_wrapped.string=i18n_string;
    if (h->rom) i18n_wrapped.rom=i18n_rom;
    return &i18n_wrapped;
}
static void i18n_labels(const duo_host *h) {
    for (size_t i=0;i<sizeof i18n_texts/sizeof *i18n_texts;i++) h->string(h->ctx,i18n_texts[i].key,i18n_texts[i].english);
}
