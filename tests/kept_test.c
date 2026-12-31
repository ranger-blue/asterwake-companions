#include <assert.h>
#include <stdio.h>
#include "kept.h"

static int frame_no, seen;
static int64_t shown_count;
static void integer(void *c,const char *k,int64_t v) { seen++; if (!strcmp(k,"count")) shown_count=v; }
static void number(void *c,const char *k,double v) { seen++; }
static void string(void *c,const char *k,const char *v) { seen++; }
/* Publishes on one frame in eight, as the reader does */
static void reader(void *i,const duo_host *h) {
    if (frame_no%8) return;
    h->integer(h->ctx,"count",frame_no);
    h->number(h->ctx,"mx",1.5);
    h->string(h->ctx,"status","Surface view");
}
int main(void) {
    duo_host h={.integer=integer,.number=number,.string=string};
    int empty=0;
    for (frame_no=0;frame_no<32;frame_no++) { seen=0; reader(NULL,&h); empty+=!seen; }
    printf("without keeping: %d of 32 frames empty\n",empty);
    assert(empty==28);
    kept_reset();
    for (frame_no=0;frame_no<32;frame_no++) {
        seen=0; publish_kept(NULL,&h,reader);
        assert(seen==3 && shown_count==frame_no/8*8);
    }
    puts("with keeping: 32 of 32 frames full, newest value each time");
    return 0;
}
