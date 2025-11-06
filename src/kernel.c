#include <stdint.h>
#include <stdbool.h>
#include "header/text/framebuffer.h"
#include "header/driver/keyboard.h"
#include "header/cpu/interrupt.h"
#include "header/cpu/idt.h"
#include "header/kernel-entrypoint.h"
#include "header/driver/disk.h"
#include "header/filesystem/crud.h"
#include "header/stdlib/string.h"
#include "header/memory/paging.h"

// Helper function to display text on screen
void display_text(const char *text, int *row, int *col) {
    while (*text) {
        if (*text == '\n') {
            (*row)++;
            *col = 0;
            if (*row >= FRAMEBUFFER_HEIGHT) {
                *row = FRAMEBUFFER_HEIGHT - 1;
            }
        } else {
            framebuffer_write(*row, *col, *text, 0xF, 0);
            (*col)++;
            if (*col >= FRAMEBUFFER_WIDTH) {
                (*row)++;
                *col = 0;
                if (*row >= FRAMEBUFFER_HEIGHT) {
                    *row = FRAMEBUFFER_HEIGHT - 1;
                }
            }
        }
        text++;
    }
}

// Simple CRUD demonstration function
void demonstrate_crud() {
    // Old EXT2 demo function removed - now using unified CRUD implementation
}

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
   
    // Clear screen and start CRUD shell immediately
    framebuffer_clear();
    
    int row = 0, col = 0;
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (uint8_t*)0);

    
    // Initialize and start the unified CRUD shell
    init_crud_shell(&row, &col);
    
    // Activate keyboard for input
    keyboard_state_activate();
    
    // Main shell loop with better keyboard handling
    while (true) {
        char c = 0;
        
        // Keep checking for keyboard input
        while (!c) {
            get_keyboard_buffer(&c);
            // Small delay to prevent busy waiting
            for(volatile int i = 0; i < 1000; i++);
        }
        
        // Process the input
        handle_shell_input(c, &row, &col);
    }
}
