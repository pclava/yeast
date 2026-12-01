
#include "user.h"
#include "file.h"

void cat(int fd) {
    char buf[512];
    int n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        if (write(1, buf, n) != n) {
            fprintf(stderr, "cat: could not write\n");
            exit(1);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc == 1) {
        cat(stdin);
        printf("\n");
        return 0;
    }

    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "cat: file %s could not be opened\n\r", argv[1]);
            return 1;
        }
        struct stat st;
        if (fstat(fd, &st) == -1 || st.type != F_FILE) {
            fprintf(stderr, "cat: could not read file %s\n\r", argv[1]);
            return 1;
        }
        cat(fd);
        close(fd);
    }
    printf("\n");

    return 0;
}
