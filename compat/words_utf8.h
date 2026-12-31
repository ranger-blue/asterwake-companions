#pragma once
/* The upstream glossary drops every letter outside ASCII. This takes its place, decoding each name
   with the upstream's own UTF-8 reader. Include it before the upstream reader, whose include of
   words.h then does nothing. */
/* First, because the system headers use "message" themselves */
#include "../../common/archive.h"
#define glossary upstream_glossary
#define message upstream_message
#include "../../common/words.h"
#undef glossary
#undef message
#include "../../common/byml.h"

static void glossary(Glossary *g,Bytes file) {
    upstream_glossary(g,file);
    for (int i=0;i<g->count;i++) message(file,g->terms[i].label,g->terms[i].name,sizeof g->terms[i].name);
}
