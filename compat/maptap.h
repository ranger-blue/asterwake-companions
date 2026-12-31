#pragma once
/* A Banana Native map with "map_payload" hands its action the tapped point of the map picture.
   Asterwake does not: tools/actions.py lays a tap area over the map, which gives the point on the
   canvas, and this turns it into the same payload with the view Asterwake publishes.
   The same view tells whether the map was moved, for the buttons that bring it home. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "duo_abi.h"
#include "actions_table.h"

#ifndef MAPTAP_SPAN
#error "the game's reader.c must say how many world units its map picture shows (MAPTAP_SPAN)"
#endif

static struct { double cx,cy,ppw,w,h; int moved; } maptap;

static double maptap_value(const duo_host *h,const char *prefix,const char *field,double fallback) {
    char name[48];
    snprintf(name,sizeof name,"@%s_%s:%s",prefix,field,map_area);
    return h->get_num(h->ctx,name,fallback);
}
static void maptap_read(const duo_host *h) {
    if (!*map_area) return;
    maptap.cx=maptap_value(h,"map_view","cx",0); maptap.cy=maptap_value(h,"map_view","cy",0);
    maptap.ppw=maptap_value(h,"map_view","ppw",0);
    maptap.w=maptap_value(h,"map_view","w",0); maptap.h=maptap_value(h,"map_view","h",0);
    /* Asterwake sets its own "view_custom:<id>" after the module ran, so the view is compared here,
       with the same margins */
    maptap.moved=maptap.w>0 && (fabs(maptap_value(h,"view","zoom",1)-1)>.001 ||
        fabs(maptap_value(h,"view","pan_x",0))>.5 || fabs(maptap_value(h,"view","pan_y",0))>.5);
}
/* Banana Native publishes no map view, so there it stays 0 and the twin buttons stay hidden */
static void maptap_publish(const duo_host *h) {
    if (*map_area) h->integer(h->ctx,"aw_moved",maptap.moved);
}
/* tap: x in the high word and y in the low one, from the top left corner of the map widget */
static int maptap_payload(int64_t tap,int64_t *payload) {
    if (maptap.ppw<=0) return 0;
    double x=(int32_t)((uint64_t)tap>>32),y=(int32_t)tap;
    double wx=maptap.cx+(x-maptap.w/2)/maptap.ppw,wy=maptap.cy-(y-maptap.h/2)/maptap.ppw;
    double u=wx/MAPTAP_SPAN+.5,v=.5-wy/MAPTAP_SPAN;
    if (u<0 || u>1 || v<0 || v>1) return 0;
    *payload=(int64_t)(((uint32_t)lround(u*65535)<<16)|(uint32_t)lround(v*65535));
    return 1;
}
