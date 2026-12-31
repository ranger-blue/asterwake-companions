/* Taps the action given as argument and prints what three frames publish, for tests/test_actions.py */
#include <stdio.h>
#include "pages.h"

static void print(void *ctx,const char *key,int64_t value) { printf("%s=%d\n",key,(int)value); }

int main(int argc,char **argv) {
    duo_host h={0};
    h.integer=print;
    pages_action(argc>1?argv[1]:"");
    for (int frame=0;frame<3;frame++) {
        pages_step();
        pages_publish(&h);
    }
    return 0;
}
