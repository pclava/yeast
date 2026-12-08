#include "vga.h"
#include "memlayout.h"
#include "proc.h"
#include "string.h"

int display_held = 0;

void set_displaymode(int graphics) {
    acquire();
    *(unsigned char *)DISPL_CTL = (unsigned char) graphics;
    if (graphics) {
        display_held = getproc()->PID;
        memset((pixel *)VGA_MEMORY, '\0', VGA_GRA_BUFFER_SIZE);
    }
    else {
        display_held = 0;
        memset((text_ent *)VGA_MEMORY, '\0', VGA_TEXT_BUFFER_SIZE);
    }
    release();
}

int get_displaymode(void) {
    return *(unsigned char *)DISPL_CTL == 1;
}
