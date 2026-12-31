#pragma once
/* Asterwake does not read "show_page" from an action. The module publishes a short pulse instead,
   which a page bind written by tools/actions.py turns into the page switch.
   The names come from actions_table.h, which tools/actions.py writes. */
#include <string.h>
#include "duo_abi.h"
#include "actions_table.h"

/* Frames the pulse stays up, so that the host sees it rise */
enum { PULSE_FRAMES = 2, PAGES = sizeof page_keys/sizeof *page_keys };
/* One pulse for each page, however many actions lead to it */
static int pages_pending[PAGES],pages_shown[PAGES];

static void pages_action(const char *name) {
    for (size_t i=0;i<sizeof show_pages/sizeof *show_pages;i++)
        if (!strcmp(show_pages[i].action,name)) pages_pending[show_pages[i].page]=PULSE_FRAMES;
}
/* Once per visible frame */
static void pages_step(void) {
    for (int i=0;i<PAGES;i++) {
        pages_shown[i]=pages_pending[i]>0;
        if (pages_pending[i]) pages_pending[i]--;
    }
}
static void pages_publish(const duo_host *h) {
    for (int i=0;i<PAGES;i++) h->integer(h->ctx,page_keys[i],pages_shown[i]);
}
