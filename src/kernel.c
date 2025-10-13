#include <stdint.h>
#include <stdbool.h>
#include "header/text/framebuffer.h"
#include "header/driver/keyboard.h"
#include "header/cpu/interrupt.h"
#include "header/cpu/idt.h"
#include "header/kernel-entrypoint.h"

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
   
    int row = 0, col = 0;
    keyboard_state_activate();
    while (true) {
        char c;
        get_keyboard_buffer(&c);
        if (c) {
            if (c == '\n') {  // Enter key - move to next line
                row++;
                col = 0;
                if (row >= FRAMEBUFFER_HEIGHT) {
                    // Simple scroll - move everything up and clear last line
                    row = FRAMEBUFFER_HEIGHT - 1;
                    // Note: This is a simple implementation - ideally we'd scroll the content
                }
            } else if (c == '\b') {  // Backspace key - delete previous character
                if (col > 0) {
                    col--;
                    framebuffer_write(row, col, ' ', 0xF, 0);  // Clear the character
                } else if (row > 0) {
                    // Move to end of previous line
                    row--;
                    col = FRAMEBUFFER_WIDTH - 1;
                    // Find the actual end of text on previous line (optional enhancement)
                    framebuffer_write(row, col, ' ', 0xF, 0);
                }
            } else {  // Normal character
                framebuffer_write(row, col, c, 0xF, 0);
                col++;
                if (col >= FRAMEBUFFER_WIDTH) {
                    row++;
                    col = 0;
                    if (row >= FRAMEBUFFER_HEIGHT) {
                        // Simple scroll - move everything up and clear last line
                        row = FRAMEBUFFER_HEIGHT - 1;
                        // Note: This is a simple implementation - ideally we'd scroll the content
                    }
                }
            }
            framebuffer_set_cursor(row, col);
        }
    }
}
