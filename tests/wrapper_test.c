/* What compat/asterwake.h does around a reader, on a made-up one that also has a tick of its own */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "duo_abi.h"

size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }

static int ticked;
static void reader_sample(void *i,const duo_host *h) { h->integer(h->ctx,"sampled",1); }
static void reader_tick(void *i,const duo_host *h) { h->integer(h->ctx,"ticked",++ticked); }
static void *reader_create(const duo_host *h,const char *config) { return &ticked; }
static duo_bool reader_action(void *i,const char *name,int64_t arg) { return 1; }
static const duo_module *upstream_get_module(uint32_t version,uint64_t hash) {
    static const duo_module module={.create=reader_create,.sample=reader_sample,.tick=reader_tick};
    return &module;
}
static const duo_extensions *upstream_get_extensions(uint32_t version,uint64_t hash) {
    static const duo_extensions extensions={.action=reader_action};
    return &extensions;
}

#define STB_TRUETYPE_IMPLEMENTATION
#define MAPTAP_SPAN 1
#include "asterwake.h"

static int sampled_writes,ticked_writes;
static int64_t ticked_value;
static void integer(void *c,const char *k,int64_t v) {
    if (!strcmp(k,"sampled")) sampled_writes++;
    if (!strcmp(k,"ticked")) { ticked_writes++; ticked_value=v; }
}
static void number(void *c,const char *k,double v) {}
static void string(void *c,const char *k,const char *v) {}
static double get_num(void *c,const char *name,double fallback) { return fallback; }

#define WRITES(a,b,value) do { if (sampled_writes!=(a) || ticked_writes!=(b) || ticked_value!=(value)) { \
    fprintf(stderr,"line %d: sampled %d, ticked %d times, value %lld\n",__LINE__,sampled_writes,ticked_writes, \
        (long long)ticked_value); return 1; } sampled_writes=ticked_writes=0; } while (0)

int main(void) {
    duo_host h={.integer=integer,.number=number,.string=string,.get_num=get_num};
    const duo_module *m=eden_dsmod_get_module(1,DUO_ABI);
    void *instance=m->create(&h,"");
    /* A visible frame: what sample published is written once, and the reader's tick runs after it */
    m->sample(instance,&h);
    WRITES(1,0,0);
    m->tick(instance,&h);
    /* Its tick publishes something, so what is kept is written again with it */
    WRITES(1,1,1);
    /* The screen hidden: tick alone keeps everything on screen */
    m->tick(instance,&h);
    WRITES(1,1,2);
    return 0;
}
