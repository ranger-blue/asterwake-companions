/* The two fixes to the way the reader reads the game's files, on made-up files */
#include <assert.h>
#include "trail.c"

size_t ZSTD_decompress(void *out,size_t cap,const void *src,size_t len) { return 0; }

static uint8_t file[512];
static void put32(size_t at,uint32_t value) { memcpy(file+at,&value,4); }
/* A BYML string table: its header, one offset for each string and one for the end, then the strings */
static size_t table(size_t at,const char *first,const char *second) {
    size_t a=16,b=a+strlen(first)+1,end=b+strlen(second)+1;
    put32(at,0xc2|2<<8);
    put32(at+4,(uint32_t)a);
    put32(at+8,(uint32_t)b);
    put32(at+12,(uint32_t)end);
    strcpy((char *)file+at+a,first);
    strcpy((char *)file+at+b,second);
    return at+((end+3)&~(size_t)3);
}
static void test_first_string(void) {
    memcpy(file,"YB",2);
    size_t strings=table(16,"Guid","ObjId");
    size_t root=table(strings,"first","second");
    put32(4,16);
    put32(8,(uint32_t)strings);
    put32(12,(uint32_t)root);
    put32(root,0xc1|2<<8);
    put32(root+4,0|0xa0u<<24);   /* "Guid" is string 0, the one the upstream reader lost */
    put32(root+8,0);
    put32(root+12,1|0xa0u<<24);
    put32(root+16,1);
    Bytes b={file,sizeof file,false};
    assert(!strcmp(prop(b,(unsigned)root,"Guid"),"first"));
    assert(!strcmp(prop(b,(unsigned)root,"ObjId"),"second"));
    assert(!strcmp(prop(b,(unsigned)root,"Missing"),""));
}
static void test_accents(void) {
    memset(file,0,sizeof file);
    memcpy(file,"MsgStdBn",8);
    size_t labels=32;
    memcpy(file+labels,"LBL1",4);
    put32(labels+4,20);
    put32(labels+16,1);          /* one group */
    put32(labels+20,1);          /* of one label */
    put32(labels+24,12);
    file[labels+28]=3;
    memcpy(file+labels+29,"abc",3);
    put32(labels+32,0);          /* the first text */
    size_t texts=labels+16+32;
    memcpy(file+texts,"TXT2",4);
    static const uint16_t name[]=u"São João";
    put32(texts+4,8+sizeof name);
    put32(texts+16,1);
    put32(texts+20,8);
    memcpy(file+texts+24,name,sizeof name);
    static Glossary g;
    glossary(&g,(Bytes){file,sizeof file,false});
    assert(!strcmp(lookup(&g,tag("abc")),"São João"));
}
int main(void) {
    test_first_string();
    test_accents();
    return 0;
}
