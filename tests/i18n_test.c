/* Prints the translation of each line of standard input, for tests/test_translations.py */
#include <stdio.h>
#include <string.h>
#include "i18n.h"

int main(int argc,char **argv) {
    const Language *language=i18n_find(argc>1?argv[1]:NULL);
    char line[256],out[I18N_TEXT];
    while (fgets(line,sizeof line,stdin)) {
        line[strcspn(line,"\n")]=0;
        i18n_translate(language,line,out,sizeof out,0);
        puts(out);
    }
    return 0;
}
