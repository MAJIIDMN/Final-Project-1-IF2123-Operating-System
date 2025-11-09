#include <stdint.h>
#include <stdbool.h>
#include "header/text/framebuffer.h"
#include "header/driver/keyboard.h"
#include "header/cpu/interrupt.h"
#include "header/cpu/idt.h"
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/driver/disk.h"
#include "header/filesystem/crud.h"
#include "header/stdlib/string.h"
#include "header/filesystem/ext2.h"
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
    initialize_filesystem_ext2();
    gdt_install_tss();
    set_tss_register();

    // Allocate first 4 MiB virtual memory
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (uint8_t*) 0);

    // Write shell into memory
    struct EXT2DriverRequest request = {
        .buf                   = (uint8_t*) 0,
        .name                  = "shell",
        .parent_inode          = 1,
        .buffer_size           = 0x100000,
        .name_len              = 5,
    };
    read(request);

    // Set TSS $esp pointer and jump into shell 
    set_tss_kernel_current_stack();
    kernel_execute_user_program((uint8_t*) 0);

    while (true);
}