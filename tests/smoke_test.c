/* What holds for every game, with no game file and nothing made up: the module starts, the layout's texts
   are on screen in the game's language (when it has a translation: TRANSLATED) on every frame, also with the screen hidden, and no page switch is
   raised. What a reader publishes needs the game's state, so it is each game's own test that covers it.
   READER is the name of the staged reader. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include "duo_abi.h"
/* A reader keeps its pictures and its actions to Android builds. The system headers above are in by now. */
#define __ANDROID__ 1
/* The name the fake host gives a frame, which a reader may also use */
#define visible reader_visible
#include READER
#undef visible
#include "fake_host.h"

static uint64_t nowhere(void *ctx) { return 0; }
static duo_bool unreadable(void *ctx,uint64_t address,void *to,size_t n) { return 0; }
static double get_num(void *ctx,const char *name,double fallback) { return fallback; }
static int64_t get_int(void *ctx,const char *name,int64_t fallback) { return fallback; }
static const duo_host host={.tick=frame_tick,.start=nowhere,.end=nowhere,.read=unreadable,.rom=no_files,
    .log=quiet,.integer=put_integer,.number=put_number,.string=put_string,.get_num=get_num,.get_int=get_int};

static int labels_are_there(void) {
    for (size_t i=0;i<sizeof i18n_texts/sizeof *i18n_texts;i++) {
        char expected[I18N_TEXT];
        i18n_translate(i18n_language,i18n_texts[i].english,expected,sizeof expected,0);
        SHOWS(i18n_texts[i].key,expected);
    }
    for (size_t i=0;i<PAGES;i++) SHOWS(page_keys[i],"0");
    return 0;
}
int main(void) {
    launch(&host);
#ifdef TRANSLATED
    assert(i18n_language);
#else
    assert(!i18n_language);
#endif
    for (int i=0;i<16;i++) {
        visible();
        if (labels_are_there()) return 1;
    }
    hidden();
    if (labels_are_there()) return 1;
    module->destroy(instance);
    return 0;
}
