/* A visible frame of a reader without a tick, as the upstream ones are: each value is written once */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "duo_abi.h"

size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }

static void reader_sample(void *i,const duo_host *h) { h->integer(h->ctx,"sampled",1); }
static void *reader_create(const duo_host *h,const char *config) { static int instance; return &instance; }
static duo_bool reader_action(void *i,const char *name,int64_t arg) { return 1; }
static const duo_module *upstream_get_module(uint32_t version,uint64_t hash) {
    static const duo_module module={.create=reader_create,.sample=reader_sample};
    return &module;
}
static const duo_extensions *upstream_get_extensions(uint32_t version,uint64_t hash) {
    static const duo_extensions extensions={.action=reader_action};
    return &extensions;
}

#define STB_TRUETYPE_IMPLEMENTATION
#define MAPTAP_SPAN 1
#include "asterwake.h"

static int writes;
static void integer(void *c,const char *k,int64_t v) { writes+=!strcmp(k,"sampled"); }
static void number(void *c,const char *k,double v) {}
static void string(void *c,const char *k,const char *v) {}
static double get_num(void *c,const char *name,double fallback) { return fallback; }

int main(void) {
    duo_host h={.integer=integer,.number=number,.string=string,.get_num=get_num};
    const duo_module *m=eden_dsmod_get_module(1,DUO_ABI);
    void *instance=m->create(&h,"");
    for (int frame=0;frame<4;frame++) {
        writes=0;
        m->sample(instance,&h);
        m->tick(instance,&h);
        if (writes!=1) { fprintf(stderr,"frame %d: written %d times\n",frame,writes); return 1; }
    }
    writes=0;
    m->tick(instance,&h);
    if (writes!=1) { fprintf(stderr,"hidden screen: written %d times\n",writes); return 1; }
    return 0;
}
