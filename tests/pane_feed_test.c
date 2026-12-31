/* The panes of a made-up mailbox, handed out as Banana Native hands them out */
#include <assert.h>
#include "pane_feed.h"

static uint32_t noted;
static uint64_t ring[PANE_RING];
static duo_bool load32(void *ctx,uint32_t offset,uint32_t *value) { assert(!offset); *value=noted; return 1; }
static duo_bool load64(void *ctx,uint32_t offset,uint64_t *value) {
    assert(offset>=8 && !(offset%8) && (offset-8)/8<PANE_RING);
    *value=ring[(offset-8)/8];
    return 1;
}
static int64_t host_value(void *ctx,const char *name,int64_t fallback) { return 7; }
static void draw(uint64_t pane) { ring[noted%PANE_RING]=pane; noted++; }

int main(void) {
    pane_feed_reset();
    duo_host real={.get_int=host_value};
    /* Without a mailbox the host answers */
    assert(pane_feed_host(&real).get_int(NULL,"__ui2d_next",0)==7);
    duo_services services={.mailbox=1,.load32=(void *)load32,.load64=(void *)load64};
    pane_feed_configure(&services);
    duo_host fed=pane_feed_host(&real);
    assert(fed.get_int(NULL,"other",0)==7);
    assert(!fed.get_int(NULL,"__ui2d_next",0));
    draw(100); draw(200);
    assert(fed.get_int(NULL,"__ui2d_next",0)==100);
    draw(300);
    assert(fed.get_int(NULL,"__ui2d_next",0)==200);
    assert(!fed.get_int(NULL,"__ui2d_next",0));
    assert(fed.get_int(NULL,"__ui2d_next",0)==300);
    assert(!fed.get_int(NULL,"__ui2d_next",0));
    /* More than a poll takes: the newest ones, across the ring's end */
    for (int i=0;i<3*PANE_RING;i++) draw(1000+i);
    for (int i=0;i<PANE_BATCH;i++) assert(fed.get_int(NULL,"__ui2d_next",0)==1000+3*PANE_RING-PANE_BATCH+i);
    assert(!fed.get_int(NULL,"__ui2d_next",0));
    return 0;
}
