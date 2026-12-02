#include "pipe.h"
#include "file.h"
#include "kalloc.h"
#include "string.h"
#include "lock.h"
#include "proc.h"

int pipealloc(struct file **rf, struct file **wf) {
    struct pipe *pipe = NULL;
    *rf = NULL;
    *wf = NULL;

    *rf = filealloc();
    *wf = filealloc();
    if (*rf == NULL || *wf == NULL) goto fail;

    pipe = (struct pipe *)KMALLOC();
    if (pipe == NULL) goto fail;

    // Initialize pipe
    memset(pipe, 0, sizeof(struct pipe));
    pipe->readopen = 1;
    pipe->writeopen = 1;

    // Initialize read file
    struct file *rfile = *rf;
    rfile->type = FD_PIPE;
    rfile->references = 1;
    rfile->readable = 1;
    rfile->writable = 0;
    rfile->append = 0;
    rfile->offset = 0;
    rfile->major = 0;
    rfile->ip = NULL;
    rfile->pipe = pipe;

    // Initialize write file
    struct file *wfile = *wf;
    wfile->type = FD_PIPE;
    wfile->references = 1;
    wfile->readable = 0;
    wfile->writable = 1;
    wfile->append = 0;
    wfile->offset = 0;
    wfile->major = 0;
    wfile->ip = NULL;
    wfile->pipe = pipe;

    return 0;

    fail:
    if (*rf) fileclose(*rf);
    if (*wf) fileclose(*wf);
    // if (pipe) KFREE(pipe);
    return -1;
}

void pipeclose(struct pipe *pipe, int writeend) {
    // if writeend, close writeopen, wakeup readend
    // if readend, close readopen, wakeup writend
    // if both closed, free pipe
    acquire();
    if (writeend) {
        pipe->writeopen = 0;
        wakeup(&pipe->r); // break reader out of its wait loop
    } else {
        pipe->readopen = 0;
        wakeup(&pipe->w);
    }
    release();
    if (!pipe->writeopen && !pipe->readopen) {
        KFREE(pipe);
    }
}

// The writer waits on &pipe->w for the buffer to have room
int pipewrite(struct pipe *pipe, void *addr, size_t size) {
    int count = 0;
    char *dst = (char *)addr;
    acquire();
    while (count < size) {
        if (!pipe->writeopen) {
            // TODO: check if process was killed
            release();
            return -1;
        }

        // Pipe is full (w is one buffer ahead of r)
        if (pipe->w == pipe->r + PIPESIZE) {
            wakeup(&pipe->r);
            sleep_prepare(&pipe->w); // writers wait until the buffer has room
            release();
            sleep();
            acquire();
        } else {
            char c = *dst++;
            pipe->data[pipe->w % PIPESIZE] = c;
            pipe->w++;
            count++;
        }
    }
    wakeup(&pipe->r); // Readers wait until data has been written
    release();
    return count;
}

// The reader waits on &pipe->r for the buffer to have data
int piperead(struct pipe *pipe, void *addr, size_t size) {
    char *src = (char *)addr;

    acquire();
    // Wait while buffer is empty and writer open (ie. new data can come in)
    while (pipe->r == pipe->w && pipe->writeopen) {
        // TODO: check if process was killed
        sleep_prepare(&pipe->r);
        release();
        sleep();
        acquire();
    }

    // Read some data
    int count;
    for (count = 0; count < size; count++) {
        // If buffer is empty, break
        if (pipe->r == pipe->w) break;
        *src++ = pipe->data[pipe->r % PIPESIZE];
        pipe->r++;
    }

    // Inform writer that there's room in the buffer
    wakeup(&pipe->w);
    release();
    return count;
}