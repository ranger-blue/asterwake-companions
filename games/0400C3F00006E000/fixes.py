# The reader's driver names are its own, in English; the game's are in its messages
REPLACEMENTS = [(
    "race.c",
    "static void load_course(Race *r,const duo_host *h,Point start,uint64_t config) {\n",
    '#include "driver_names.h"\n'
    "static void load_course(Race *r,const duo_host *h,Point start,uint64_t config) {\n",
), (
    "race.c",
    "    r->named=true;\n",
    "    official_names(h,r->drivers);\n    r->named=true;\n",
)]
