REPLACEMENTS = [(
    "stage.h",
    'static const char *prop(Bytes b,unsigned obj,const char *key) {\n'
    '    unsigned v=field(b,obj,key,0xa0);\n'
    '    return v?by_string(b,word(b,8),v):"";\n'
    '}\n',
    '#include "byml_text.h"\n',
)]
