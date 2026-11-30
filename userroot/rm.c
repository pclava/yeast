#include "user.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: rm <file> ...\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        char *path = argv[i];
        if (unlink(path) < 0) {
            fprintf(stderr, "rm: could not remove %s\n", path);
        }
    }

    return 1;
}