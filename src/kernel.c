#include <stdint.h>
#include <stdbool.h>
#include "header/text/framebuffer.h"
#include "header/driver/keyboard.h"
#include "header/cpu/interrupt.h"
#include "header/cpu/idt.h"
#include "header/kernel-entrypoint.h"
#include "header/driver/disk.h"

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
   
    struct BlockBuffer b;
    for (int i = 0; i < 512; i++) b.buf[i] = i % 16;
    write_blocks(&b, 17, 1);
    // while (true);

    int row = 0, col = 0;
    keyboard_state_activate();
    framebuffer_set_cursor(row,col);
    for (uint32_t i = 0; i < BLOCK_SIZE; ++i) b.buf[i] = 0;
    while (true) {
        char c;
        get_keyboard_buffer(&c);
        if(c) {
            if(c == '\n') {  // Enter key - move to next line
                row++;
                col = 0;
                if(row >= FRAMEBUFFER_HEIGHT) {
                    row = FRAMEBUFFER_HEIGHT - 1;
                }
            } else if(c == '\b') {  // Delete previous character
                if(col > 0) {
                    col--;
                    framebuffer_write(row, col, ' ', 0xF, 0);  // Clear char
                } else if(row > 0) {
                    row--;
                    col = FRAMEBUFFER_WIDTH - 1;
                    framebuffer_write(row, col, ' ', 0xF, 0);
                }
            } else {  // Normal character
                framebuffer_write(row, col, c, 0xF, 0);
                col++;
                if(col >= FRAMEBUFFER_WIDTH) {
                    row++;
                    col = 0;
                    if(row >= FRAMEBUFFER_HEIGHT) {
                        row = FRAMEBUFFER_HEIGHT - 1;
                    }
                }
            }
            framebuffer_set_cursor(row, col);
        }
    }

}
