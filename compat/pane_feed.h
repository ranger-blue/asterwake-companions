#pragma once
/* Banana Native answers get_int("__ui2d_next") with the panes the game drew, one a call and then 0.
   Asterwake does not: a game whose package has a load plan (tools/load_plan.py) notes them in a
   mailbox instead, and this hands them out the same way. Without a mailbox the host answers. */
#include <string.h>
#include "duo_abi.h"

/* The ring of the load plan's code, and the most panes a reader takes in one poll */
enum { PANE_RING = 4096, PANE_BATCH = 2048 };
typedef duo_bool (*pane_load32)(void *,uint32_t,uint32_t *);
typedef duo_bool (*pane_load64)(void *,uint32_t,uint64_t *);
static struct {
    duo_services services;
    int64_t (*host)(void *,const char *,int64_t);
    uint32_t seen,next,end;
    int open;
} panes;

static void pane_feed_reset(void) { memset(&panes,0,sizeof panes); }
static void pane_feed_configure(const duo_services *services) {
    if (services && services->mailbox && services->load32 && services->load64) panes.services=*services;
}
static int pane_feed_there(void) { return panes.services.mailbox!=0; }
static int64_t pane_next(void *ctx,const char *name,int64_t fallback) {
    if (strcmp(name,"__ui2d_next")) return panes.host?panes.host(ctx,name,fallback):fallback;
    if (!panes.open) {
        uint32_t noted;
        if (!((pane_load32)panes.services.load32)(panes.services.ctx,0,&noted)) return 0;
        /* The newest ones, when more were drawn than a poll takes */
        panes.next=noted-panes.seen>PANE_BATCH?noted-PANE_BATCH:panes.seen;
        panes.end=panes.seen=noted;
        panes.open=1;
    }
    while (panes.next!=panes.end) {
        uint64_t pane;
        uint32_t at=8+8*(panes.next++%PANE_RING);
        if (((pane_load64)panes.services.load64)(panes.services.ctx,at,&pane) && pane) return (int64_t)pane;
    }
    panes.open=0;
    return 0;
}
/* The host as the reader should see it */
static duo_host pane_feed_host(const duo_host *h) {
    duo_host fed=*h;
    if (pane_feed_there()) {
        panes.host=h->get_int;
        fed.get_int=pane_next;
    }
    return fed;
}
