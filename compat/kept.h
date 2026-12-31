#pragma once
/* Asterwake clears every value before each frame, while the reader publishes on one frame in eight
   and relies on the host keeping the last value, as Banana Native does. This keeps them here. */
#include <stdio.h>
#include <string.h>
#include "duo_abi.h"

enum { KEPT = 2048 };
typedef struct { char key[48], text[140]; char type; int64_t whole; double real; } Kept;
static Kept kept[KEPT];
static int kept_count, kept_full;

static Kept *kept_slot(const char *key) {
    for (int i=0;i<kept_count;i++) if (!strcmp(kept[i].key,key)) return kept+i;
    if (kept_count==KEPT) { kept_full=1; return NULL; }
    Kept *k=kept+kept_count++;
    snprintf(k->key,sizeof k->key,"%s",key);
    return k;
}
static void keep_integer(void *ctx,const char *key,int64_t value) {
    Kept *k=kept_slot(key);
    if (k) { k->type='i'; k->whole=value; }
}
static void keep_number(void *ctx,const char *key,double value) {
    Kept *k=kept_slot(key);
    if (k) { k->type='n'; k->real=value; }
}
static void keep_string(void *ctx,const char *key,const char *value) {
    Kept *k=kept_slot(key);
    if (k) { k->type='s'; snprintf(k->text,sizeof k->text,"%s",value); }
}
static void kept_reset(void) { kept_count=kept_full=0; }
static void republish(const duo_host *h) {
    for (int i=0;i<kept_count;i++) {
        const Kept *k=kept+i;
        if (k->type=='i') h->integer(h->ctx,k->key,k->whole);
        else if (k->type=='n') h->number(h->ctx,k->key,k->real);
        else h->string(h->ctx,k->key,k->text);
    }
}
/* Runs one of the reader's calls with a host that remembers what it publishes */
static void keep_from(void *instance,const duo_host *h,void (*read)(void *,const duo_host *)) {
    duo_host keeper=*h;
    keeper.integer=keep_integer;
    keeper.number=keep_number;
    keeper.string=keep_string;
    int was_full=kept_full;
    read(instance,&keeper);
    if (kept_full && !was_full && h->log) h->log(h->ctx,1,"companion: too many values to keep");
}
static void publish_kept(void *instance,const duo_host *h,void (*read)(void *,const duo_host *)) {
    keep_from(instance,h,read);
    republish(h);
}
