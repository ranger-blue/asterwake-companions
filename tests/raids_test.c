/* Runs the whole Splatoon Raiders module on this computer, in the host of fake_host.h.
   The guide is made up and the game's memory cannot be read; no game file is used. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include "duo_abi.h"
/* The reader keeps its pictures to Android builds. The system headers above are in by now. */
#define __ANDROID__ 1
/* The name the fake host gives a frame, which the reader also uses */
#define visible reader_visible
#include "raids.c"
#undef visible
#include "fake_host.h"

static uint64_t nowhere(void *ctx) { return 0; }
static duo_bool unreadable(void *ctx,uint64_t address,void *to,size_t n) { return 0; }
static double get_num(void *ctx,const char *name,double fallback) { return fallback; }
static int64_t get_int(void *ctx,const char *name,int64_t fallback) { return fallback; }
static const duo_host host={.tick=frame_tick,.start=nowhere,.end=nowhere,.read=unreadable,.rom=no_files,
    .log=quiet,.integer=put_integer,.number=put_number,.string=put_string,.get_num=get_num,.get_int=get_int};

static duo_bool act(const char *name,int64_t arg) { return extensions->action(instance,name,arg); }

int main(void) {
    launch(&host);
    Report *r=instance;
    r->loaded=true;
    r->dirty=true;
    Guide *g=&r->guide;
    g->count=2;
    g->raids[0]=(Raid){.id="ph0_01",.name="Beach",.hash=1,.level=5,.foes={100},.n=1};
    g->raids[1]=(Raid){.id="ph0_02",.name="Cove",.hash=2,.level=8};
    g->enemies=1;
    g->foes[0]=(Foe){.hash=100,.drop=42,.id="Foe",.name="Smallfry",.tip="Splat it."};
    g->materials=1;
    g->items[0]=(Material){42,"Tire_00",{"Tire",""}};

    /* The reader publishes only when something changed, so its values have to stay on screen */
    visible();
    SHOWS("title","Beach");
    SHOWS("foename0","Smallfry");
    SHOWS("stat0","No progress yet");
    SHOWS("aw_show_raids","0");
    visible();
    SHOWS("title","Beach");
    hidden();
    SHOWS("title","Beach");

    assert(act("next",0));
    next_publication(1);
    SHOWS("title","Cove");

    /* "Show this raid" leaves the shelf for the raid page */
    assert(act("hunt",0));
    visible(); SHOWS("aw_show_raids","1"); SHOWS("title","Beach");
    visible(); SHOWS("aw_show_raids","1");
    visible(); SHOWS("aw_show_raids","0");
    module->destroy(instance);
    return 0;
}
