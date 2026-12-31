/* Prints the payload for one tap: maptap_test <x> <y>, or "none" */
#include <stdlib.h>
#include <string.h>
#define MAPTAP_SPAN 1000.0
#include "maptap.h"

static double number(void *ctx,const char *name,double fallback) {
    if (!strcmp(name,"@map_view_cx:mine")) return 100;
    if (!strcmp(name,"@map_view_cy:mine")) return 50;
    if (!strcmp(name,"@map_view_ppw:mine")) return 2;
    if (!strcmp(name,"@map_view_w:mine")) return 800;
    if (!strcmp(name,"@map_view_h:mine")) return 600;
    return fallback;
}
int main(int argc,char **argv) {
    duo_host h={.get_num=number};
    maptap_read(&h);
    int64_t tap=(int64_t)(((uint64_t)atoi(argv[1])<<32)|(uint32_t)atoi(argv[2])),payload;
    if (maptap_payload(tap,&payload)) printf("%lld %lld\n",(long long)(payload>>16),(long long)(payload&65535));
    else puts("none");
    return 0;
}
