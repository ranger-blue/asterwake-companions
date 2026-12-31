/* Runs the whole Bananza module on this computer, in the host of fake_host.h.
   The stage is made up; no game file is read. */
#include "trail.c"
#include "fake_host.h"

/* What Asterwake knows of the map; with no width it is Banana Native, which publishes no view */
static double map_w,zoom=1,pan_x;

static double get_num(void *ctx,const char *name,double fallback) {
    if (!strcmp(name,"@view_zoom:mine")) return zoom;
    if (!strcmp(name,"@view_pan_x:mine")) return pan_x;
    if (!map_w) return fallback;
    if (!strcmp(name,"@map_view_w:mine")) return map_w;
    if (!strcmp(name,"@map_view_h:mine")) return 600;
    if (!strcmp(name,"@map_view_cx:mine") || !strcmp(name,"@map_view_cy:mine")) return 0;
    if (!strcmp(name,"@map_view_ppw:mine")) return 2;
    return fallback;
}
static uint64_t nowhere(void *ctx) { return 0; }
static duo_bool unreadable(void *ctx,uint64_t address,void *to,size_t n) { return 0; }
static const duo_host host={.tick=frame_tick,.start=nowhere,.end=nowhere,.read=unreadable,.rom=no_files,
    .integer=put_integer,.number=put_number,.string=put_string,.get_num=get_num};

static duo_bool act(const char *name,int64_t arg) { return extensions->action(instance,name,arg); }
static int64_t tap(int x,int y) { return (int64_t)((uint64_t)x<<32|(uint32_t)y); }

int main(void) {
    launch(&host);
    Trail *t=instance;
    Stage *s=&t->stage;
    strcpy(s->name,"Test");
    s->loaded=0;
    s->floors=2;
    s->count=2;
    s->sites[0]=(Site){.kind=BANANA,.p={100,0,0},.id=1,.name="Ouro"};
    s->sites[1]=(Site){.kind=BANANA,.p={0,-200,0},.floor=1,.id=2,.name="Prata"};
    s->rows=2;
    s->list[0]=(Banana){.site=1,.name="Prata"};
    s->list[1]=(Banana){.site=0,.name="Ouro"};
    t->refresh_at=UINT64_MAX;
    t->cut=INT32_MAX;

    /* The first frame has the reader's texts, in the game's language, and the layout's */
    visible();
    SHOWS("status","Área 1 de 2   Do último salvamento");
    SHOWS("show","Ver: Bananas");
    SHOWS("pageno","Faltam 2   1 / 1");
    SHOWS("tr_map","Mapa");
    SHOWS("aw_show_map","0");
    /* A frame in which the reader publishes nothing, and one with the screen hidden, keep them */
    visible();
    SHOWS("show","Ver: Bananas");
    SHOWS("tr_map","Mapa");
    hidden();
    SHOWS("show","Ver: Bananas");
    SHOWS("tr_map","Mapa");

    assert(act("show",0));
    next_publication(8);
    SHOWS("show","Ver: Fósseis");

    /* A row selects its own banana and raises the page switch for two frames */
    assert(act("row",0));
    assert(t->view==1 && t->target==1);
    visible(); SHOWS("aw_show_map","1");
    visible(); SHOWS("aw_show_map","1");
    visible(); SHOWS("aw_show_map","0");
    assert(act("row",1) && t->view==0 && t->target==0);
    assert(act("center",0) && !t->browsing);

    /* Banana Native: no map view, so no tap area and no twin button */
    pan_x=30;
    next_publication(8);
    SHOWS("aw_moved","0");
    assert(!act("aw_target",tap(400,300)));

    /* Asterwake: the twin is there while the map is away from home */
    map_w=800;
    visible(); SHOWS("aw_moved","1");
    hidden(); SHOWS("aw_moved","1");
    pan_x=0;
    visible(); SHOWS("aw_moved","0");
    zoom=2;
    visible(); SHOWS("aw_moved","1");
    zoom=1;

    /* A tap on a marker picks it, and a tap on empty ground puts a pin there */
    t->show=SHOW_BANANAS;
    s->sites[0].p=(Point){0,0,0};
    assert(act("aw_target",tap(400,300)) && t->target==0);
    assert(act("aw_target",tap(600,400)) && t->target==LIMIT);
    assert(fabsf(t->pin.p.x-100)<1 && fabsf(t->pin.p.z-50)<1);
    next_publication(8);
    SHOWS("pinned","1");

    module->destroy(instance);
    return 0;
}
