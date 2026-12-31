#pragma once
/* What Asterwake asks of a module written for Banana Native. Include it after the upstream reader,
   whose two entry points must have been renamed to upstream_get_module and upstream_get_extensions. */
#include "kept.h"
#include "gamefont.h"
#include "i18n.h"
#include "pages.h"
#include "maptap.h"
#include "pane_feed.h"

static const duo_module *aw_base;
static const duo_extensions *aw_base_ext;

static void *aw_create(const duo_host *h,const char *config) {
    kept_reset();
    pane_feed_reset();
    i18n_start(h);
    return aw_base->create(i18n_host(h),config);
}
static void aw_sample(void *instance,const duo_host *h) {
    const duo_host *translating=i18n_host(h);
    maptap_read(h);
    pages_step();
    duo_host fed=pane_feed_host(translating);
    publish_kept(instance,&fed,aw_base->sample);
    i18n_labels(translating);
    pages_publish(translating);
    maptap_publish(translating);
}
/* Asterwake calls sample and then tick on each frame, and tick alone while the second screen is hidden */
static void aw_tick(void *instance,const duo_host *h) {
    (void)instance;
    const duo_host *translating=i18n_host(h);
    republish(translating);
    i18n_labels(translating);
    pages_publish(translating);
    maptap_publish(translating);
}
static void aw_configure(void *instance,const duo_services *services) {
    pane_feed_configure(services);
    if (aw_base_ext->configure) aw_base_ext->configure(instance,services);
}
static duo_bool aw_action(void *instance,const char *name,int64_t arg) {
    if (!strcmp(name,"aw_target")) {
        if (!maptap_payload(arg,&arg)) return 0;
        name="target";
    }
    duo_bool done=aw_base_ext->action(instance,name,arg);
    if (done) pages_action(name);
    return done;
}
static duo_bool aw_image(void *instance,const duo_host *h,const char *key,void *dst,duo_pixels send) {
    if (!strcmp(key,"module:font-atlas")) return gamefont_atlas(dst,send);
    return aw_base_ext->image(instance,h,key,dst,send);
}

const duo_module *eden_dsmod_get_module(uint32_t version,uint64_t hash) {
    static duo_module m;
    aw_base=upstream_get_module(version,hash);
    if (!aw_base) return NULL;
    m=*aw_base;
    m.create=aw_create;
    m.sample=aw_sample;
    m.tick=aw_tick;
    return &m;
}
const duo_extensions *eden_dsmod_get_extensions(uint32_t version,uint64_t hash) {
    static duo_extensions ext;
    aw_base_ext=upstream_get_extensions(version,hash);
    if (!aw_base_ext) return NULL;
    ext=*aw_base_ext;
    ext.configure=aw_configure;
    ext.action=aw_action;
    ext.image=aw_image;
    return &ext;
}
