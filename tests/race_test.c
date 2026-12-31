/* Runs the whole Mario Kart World module on this computer, in the host of fake_host.h.
   The race is made up in a small guest memory; no game file is read. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include "duo_abi.h"
/* The reader keeps its pictures and its actions to Android builds. The system headers above are in by now. */
#define __ANDROID__ 1
#include "race.c"
#include "fake_host.h"

static unsigned char heap[0x4000];

static double get_num(void *ctx,const char *name,double fallback) { return fallback; }
/* Asterwake has no list of drawn panes to hand out */
static int64_t get_int(void *ctx,const char *name,int64_t fallback) { return fallback; }
static uint64_t start(void *ctx) { return 1; }
static uint64_t end(void *ctx) { return sizeof heap; }
static duo_bool read_guest(void *ctx,uint64_t a,void *out,size_t n) {
    if (a==0x37e24d0+1) a=0;
    if (a==0x37e4f70+1) a=8;
    if (a>=sizeof heap || n>sizeof heap-a) return 0;
    memcpy(out,heap+a,n);
    return 1;
}
static void link_at(int offset,uint64_t value) { memcpy(heap+offset,&value,sizeof value); }

/* 24 karts in order, on their second lap; yours is the last */
static void race(void) {
    link_at(0,0x100); link_at(8,0xb00); link_at(0xbf8,0xc00);
    link_at(0x1c0,0x300); link_at(0x308,0x400); link_at(0x400,0x500); link_at(0x508,0x600);
    link_at(0x600,0x700); link_at(0x2d8,0x800); link_at(0x808,0x900);
    heap[0x7c0]=24;
    for (int i=0;i<KARTS;i++) {
        link_at(0x900+8*i,0x1000+i*256);
        heap[0x10dc+i*256]=23-i;
        float progress=1+i*.01f;
        memcpy(heap+0x1000+i*256+0xc8,&progress,4);
    }
}

static const duo_host host={.base=1,.read=read_guest,.start=start,.end=end,.rom=no_files,.log=quiet,
    .integer=put_integer,.number=put_number,.string=put_string,.get_num=get_num,.get_int=get_int};

/* The coin counter of the game's interface, showing 17 */
static void coin_pane(void) {
    float width=100;
    strcpy((char*)heap+0x30b0,"P_Base_00"); link_at(0x3018,0x3200);
    strcpy((char*)heap+0x32b0,"N_All_00"); link_at(0x3228,0x3408);
    link_at(0x3418,0x3200); strcpy((char*)heap+0x34b0,"T_Num_00");
    memcpy(heap+0x3450,&width,4); heap[0x3458]=1;
    link_at(0x35d8,4); link_at(0x35e0,0x3800); heap[0x360c]=2;
    link_at(0x3808,'1'<<11); link_at(0x3818,'7'<<11);
}
/* A load plan's mailbox in which the game drew that pane again before each poll */
static uint32_t drawn;
static duo_bool mail32(void *ctx,uint32_t at,uint32_t *value) { *value=++drawn; return 1; }
static duo_bool mail64(void *ctx,uint32_t at,uint64_t *value) { *value=0x3000; return 1; }

int main(void) {
    launch(&host);

    /* Outside a race the layout's texts are there, in the game's language */
    visible();
    SHOWS("tr_standings","Classificação");
    SHOWS("tr_start_a_grand_prix_race","Inicie um Grande Prêmio");
    SHOWS("aw_show_map","0");

    race();
    next_publication(5);
    SHOWS("live","1");
    SHOWS("position","24");
    SHOWS("watch","LÍDER");
    SHOWS("lap","Volta 2");
    SHOWS("title","Mapa");
    SHOWS("row23","Você");
    SHOWS("cardName0","23  Kart");
    SHOWS("coinVisible","0");
    SHOWS("hasItem","0");
    /* A frame in which the reader publishes nothing, and one with the screen hidden, keep them */
    visible(); SHOWS("lap","Volta 2");
    hidden(); SHOWS("lap","Volta 2");

    /* A row follows its driver and raises the page switch for two frames */
    assert(extensions->action(instance,"follow",22));
    visible(); SHOWS("aw_show_map","1");
    visible(); SHOWS("aw_show_map","1");
    visible(); SHOWS("aw_show_map","0");
    next_publication(5);
    SHOWS("watch","SEGUINDO");

    /* A driver takes the game's name, without costume, and the longest one that fits */
    static const Glossary names={.count=2,.terms={{0,"Driver_Koopa","Bowser"},{0,"Driver_KoopaJr","Bowser Jr."}}};
    Driver drivers[KARTS]={{.asset="Driver_KoopaJrRacing_00"},{.asset="Driver_Koopa_00"},{.asset="Driver_Peach_00",.label="Peach"}};
    name_drivers(&names,drivers);
    assert(!strcmp(drivers[0].label,"Bowser Jr.") && !strcmp(drivers[1].label,"Bowser") && !strcmp(drivers[2].label,"Peach"));

    /* With a load plan, the reader gets the panes from its mailbox */
    coin_pane();
    duo_services services={.mailbox=1,.load32=mail32,.load64=mail64};
    extensions->configure(instance,&services);
    next_publication(5);
    SHOWS("coinVisible","1");
    SHOWS("coins","17");

    module->destroy(instance);
    return 0;
}
