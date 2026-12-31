"""Fixes to upstream code that cannot be made from outside it, applied to the staged copy only."""

# File of the game's package, the exact upstream text and what stands in its place.
REPLACEMENTS = {
    "040074A01BF12000": [(
        "stage.h",
        'static const char *prop(Bytes b,unsigned obj,const char *key) {\n'
        '    unsigned v=field(b,obj,key,0xa0);\n'
        '    return v?by_string(b,word(b,8),v):"";\n'
        '}\n',
        '#include "byml_text.h"\n',
    )],
    # The reader's driver names are its own, in English; the game's are in its messages
    "0400C3F00006E000": [(
        "race.c",
        "static void load_course(Race *r,const duo_host *h,Point start,uint64_t config) {\n",
        '#include "driver_names.h"\n'
        "static void load_course(Race *r,const duo_host *h,Point start,uint64_t config) {\n",
    ), (
        "race.c",
        "    r->named=true;\n",
        "    official_names(h,r->drivers);\n    r->named=true;\n",
    )],
}


def apply(package, title):
    for name, old, new in REPLACEMENTS.get(title, []):
        path = package / name
        text = path.read_text()
        if text.count(old) != 1:
            raise SystemExit(f"{name}: the upstream text to replace changed; check tools/fixes.py")
        path.write_text(text.replace(old, new))
