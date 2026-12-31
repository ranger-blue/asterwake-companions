#pragma once
/* Stands in for the reader's prop(), which takes the file's first string for a missing one: field()
   returns that string's index, 0, both for it and for no entry at all. */
static const char *prop(Bytes b,unsigned obj,const char *key) {
    if (!obj || !slice(b,obj,4).p || b.p[obj]!=0xc1) return "";
    unsigned n=word(b,obj)>>8;
    if (n>256 || !slice(b,obj+4,8*n).p) return "";
    for (unsigned i=0;i<n;i++) {
        unsigned at=obj+4+8*i;
        if (b.p[at+3]==0xa0 && !strcmp(key,by_string(b,word(b,4),word(b,at)&0xffffff)))
            return by_string(b,word(b,8),word(b,at+4));
    }
    return "";
}
