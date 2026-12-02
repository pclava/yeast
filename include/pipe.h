#pragma once
#include <stddef.h>
#include "file.h"

#define PIPESIZE 512

struct pipe {
    char data[PIPESIZE];
    int r; // Read pointer
    int w; // Write pointer
    int readopen; // Read-end open
    int writeopen; // Write-end open
};

int pipealloc(struct file **rf, struct file **wf);
void pipeclose(struct pipe *pipe, int writeend);
int pipewrite(struct pipe *pipe, void *addr, size_t size);
int piperead(struct pipe *pipe, void *addr, size_t size);