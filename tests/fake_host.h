/* A host that behaves like Asterwake, for the tests that run a whole module: every value is cleared before
   a frame, sample runs before tick, and tick runs alone while the screen is hidden.
   Include it after the staged reader. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }

typedef struct { char key[48],value[200]; } Shown;
static Shown screen[4096];
static int values;
static uint64_t frames;
static const duo_host *fake;
static const duo_module *module;
static const duo_extensions *extensions;
static void *instance;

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
static __attribute__((unused)) void put_number(void *ctx,const char *key,double value) {
    char text[32];
    snprintf(text,sizeof text,"%g",value);
    put_string(ctx,key,text);
}
static __attribute__((unused)) uint64_t frame_tick(void *ctx) { return frames; }
static size_t no_files(void *ctx,const char *path,uint64_t offset,void *to,size_t n) { return 0; }
static __attribute__((unused)) void quiet(void *ctx,uint32_t level,const char *line) {}

static void launch(const duo_host *h) {
    fake=h;
    module=eden_dsmod_get_module(1,DUO_ABI);
    extensions=eden_dsmod_get_extensions(1,DUO_EXT);
    assert(module && extensions && module->tick && extensions->configure);
    instance=module->create(fake,"");
    assert(instance);
}
static void visible(void) {
    values=0;
    module->sample(instance,fake);
    module->tick(instance,fake);
    frames++;
}
static void hidden(void) {
    values=0;
    module->tick(instance,fake);
}
/* A reader publishes on one frame in "period" */
static __attribute__((unused)) void next_publication(unsigned period) { do visible(); while ((frames-1)%period); }
#define SHOWS(key,value) do { if (strcmp(shown(key),value)) { \
    fprintf(stderr,"line %d: %s is \"%s\", not \"%s\"\n",__LINE__,key,shown(key),value); return 1; } } while (0)
