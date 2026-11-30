#include "user.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: echo arg1 ...\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        printf("%s", argv[i]);
        if (i < argc - 1) printf(" ");
        else printf("\n");
    }
    return 0;
}