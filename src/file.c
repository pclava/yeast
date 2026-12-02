#include "file.h"

#include "log.h"
#include "pipe.h"
#include "printk.h"
#include "string.h"

typedef struct file * fileptr;

struct device devs[NDEVS] = {0};
struct file ftable[NFILE];

void fileinit(void) {
    memset(ftable, 0, sizeof(ftable));
}

fileptr filealloc(void) {
    acquire();
    for (fileptr fp = ftable; fp < &ftable[NFILE]; fp++) {
        if (fp->references == 0) {
            fp->references++;
            return fp;
        }
    }
    release();
    return NULL;
}

fileptr filedup(fileptr fp) {
    acquire();
    if (fp->references <= 0) panic("filedup");
    fp->references++;
    release();
    return fp;
}

void fileclose(fileptr fp) {
    acquire();

    if (fp->references <= 0) panic("fileclose");

    fp->references--;
    if (fp->references > 0) {
        release();
        return;
    }

    struct file f = *fp;
    fp->type = FD_NONE;
    fp->references = 0;

    release();

    if (f.type == FD_INODE || f.type == FD_DEVICE) {
        begin_op();
        iput(f.ip);
        end_op();
    } else if (f.type == FD_PIPE) {
        // If this is the write end (file is writable), we close the pipe's write end, else the pipe's read end
        pipeclose(fp->pipe, fp->writable);
    }
    else {
        panic("fileclose: not implemented");
    }
}

int fileread(fileptr fp, void *addr, size_t size) {
    if (!fp->readable) return -1;

    if (fp->type == FD_DEVICE) {
        if (fp->major >= NDEVS || !devs[fp->major].read) return -1;
        return devs[fp->major].read(addr, size);
    }

    if (fp->type == FD_INODE) {
        ilock(fp->ip);
        uint32_t ret = readi(fp->ip, addr, fp->offset,size);
        if (ret > 0) fp->offset += ret;
        iunlock(fp->ip);
        return (int) ret;
    }

    if (fp->type == FD_PIPE) {
        return piperead(fp->pipe, addr, size);
    }

    panic("fileread: not implemented");
}

int filewrite(fileptr fp, void *addr, size_t size) {
    if (!fp->writable) return -1;

    if (fp->type == FD_DEVICE) {
        if (fp->major >= NDEVS || !devs[fp->major].write) return -1;
        return devs[fp->major].write(addr, size);
    }

    if (fp->type == FD_INODE) {
        ilock(fp->ip);
        if (fp->append) {
            fp->offset = fp->ip->d.size;
        }
        uint32_t ret = writei(fp->ip, addr, fp->offset,size);
        if (ret > 0) fp->offset += ret;
        iunlock(fp->ip);
        return (int) ret;
    }

    if (fp->type == FD_PIPE) {
        return pipewrite(fp->pipe, addr, size);
    }

    panic("filewrite: not implemented");
}

int filestat(struct file *fp, struct stat *st) {
    if (fp->type == FD_INODE || fp->type == FD_DEVICE) {
        memset(st, 0, sizeof(*st));
        ilock(fp->ip);
        st->size = fp->ip->d.size;
        st->ino = fp->ip->inum;
        st->type = fp->ip->d.type;
        st->nlink = fp->ip->d.nlink;
        iunlock(fp->ip);
        return 0;
    }
    return -1;
}