#pragma once
/* The reader's driver names are English and its own. The game has them in every language, under the name
   of the driver's model without costume or variant. Include it where words_utf8.h and drivers.h are
   already in. */

/* The longest label that starts the model's name: "Driver_KoopaJrRacing_00" is Driver_KoopaJr */
static void name_drivers(const Glossary *g,Driver *drivers) {
    for (int j=0;j<KARTS;j++) {
        size_t best=0;
        for (int i=0;i<g->count;i++) {
            size_t n=strlen(g->terms[i].label);
            if (n<=best || !g->terms[i].name[0] || strncmp(drivers[j].asset,g->terms[i].label,n)) continue;
            best=n;
            snprintf(drivers[j].label,DRIVER_LEN,"%.*s",DRIVER_LEN-1,g->terms[i].name);
        }
    }
}
static void official_names(const duo_host *h,Driver *drivers) {
    Bytes arc=unpack(h,"Mals/USen/MsgMain.msarc",4<<20);
    Glossary *g=arc.p?malloc(sizeof *g):NULL;
    if (g) {
        glossary(g,entry(arc,"DriverCategoryName.msbt"));
        name_drivers(g,drivers);
        free(g);
    }
    free((void *)arc.p);
}
