/* Runs the whole Bananza module on this computer, with a host that behaves like Asterwake: every value is
   cleared before a frame, sample runs before tick, and tick runs alone while the screen is hidden.
   The stage is made up; no game file is read. */
#include <assert.h>
#include "trail.c"

size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }

typedef struct { char key[48],value[200]; } Shown;
static Shown screen[4096];
static int values;
static uint64_t now;
/* What Asterwake knows of the map; with no width it is Banana Native, which publishes no view */
static double map_w,zoom=1,pan_x;

static const char *shown(const char *key) {
    for (int i=0;i<values;i++) if (!strcmp(screen[i].key,key)) return screen[i].value;
    return "(nothing)";
}
static void put_string(void *ctx,const char *key,const char *value) {
    int i=0;
    while (i<values && strcmp(screen[i].key,key)) i++;
    if (i==values) values++;
    snprintf(screen[i].key,sizeof screen[i].key,"%s",key);
    snprintf(screen[i].value,sizeof screen[i].value,"%s",value);
}
static void put_integer(void *ctx,const char *key,int64_t value) {
    char text[32];
    snprintf(text,sizeof text,"%lld",(long long)value);
    put_string(ctx,key,text);
}
static void put_number(void *ctx,const char *key,double value) {
    char text[32];
    snprintf(text,sizeof text,"%g",value);
    put_string(ctx,key,text);
}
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
static uint64_t tick(void *ctx) { return now; }
static uint64_t nowhere(void *ctx) { return 0; }
static duo_bool unreadable(void *ctx,uint64_t address,void *to,size_t n) { return 0; }
static size_t no_files(void *ctx,const char *path,uint64_t offset,void *to,size_t n) { return 0; }

static const duo_host host={.tick=tick,.start=nowhere,.end=nowhere,.read=unreadable,.rom=no_files,
    .integer=put_integer,.number=put_number,.string=put_string,.get_num=get_num};
static const duo_module *module;
static const duo_extensions *extensions;
static void *instance;

static void visible(void) {
    values=0;
    module->sample(instance,&host);
    module->tick(instance,&host);
    now++;
}
static void hidden(void) {
    values=0;
    module->tick(instance,&host);
}
/* The reader publishes on one frame in eight */
static void next_publication(void) { do visible(); while ((now-1)%8); }
static duo_bool act(const char *name,int64_t arg) { return extensions->action(instance,name,arg); }
static int64_t tap(int x,int y) { return (int64_t)((uint64_t)x<<32|(uint32_t)y); }
#define SHOWS(key,value) do { if (strcmp(shown(key),value)) { \
    fprintf(stderr,"line %d: %s is \"%s\", not \"%s\"\n",__LINE__,key,shown(key),value); return 1; } } while (0)

int main(void) {
    module=eden_dsmod_get_module(1,DUO_ABI);
    extensions=eden_dsmod_get_extensions(1,DUO_EXT);
    assert(module && extensions && module->tick && extensions->configure);
    instance=module->create(&host,"");
    assert(instance);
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
    next_publication();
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
    next_publication();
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
    next_publication();
    SHOWS("pinned","1");

    module->destroy(instance);
    return 0;
}
