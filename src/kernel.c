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
    set_tss_kernel_current_stack();
    set_tss_register();

    // Allocate first 4 MiB virtual memory
    paging_allocate_user_page_frame(&paging_kernel_page_directory, (uint8_t*) 0);

    paging_allocate_user_page_frame(&paging_kernel_page_directory, (void*)0x400000);

    // Aktifkan Paging
    extern struct PageDirectory paging_kernel_page_directory;
    paging_activate(&paging_kernel_page_directory);

    // TESTING BAGIAN 3.1
    /*
    // Test write-read pada alamat virtual ter-map
    uint32_t *test_addr = (uint32_t*)0x00000000;
    *test_addr = 0xCAFEBABE;
    if (*test_addr == 0xCAFEBABE)
        framebuffer_write(0, 0, 'P', 0xF, 0);   // P = Paging OK

    bool ok = paging_allocate_user_page_frame(&paging_kernel_page_directory, (void*)0x400000);
    if (ok)
        framebuffer_write(0, 1, 'A', 0xF, 0);
    bool freed = paging_free_user_page_frame(&paging_kernel_page_directory, (void*)0x400000);
    if (freed)
        framebuffer_write(0, 2, 'F', 0xF, 0);
    */
    //end - test paging

    // ==================================== PERBAIKAN ========================
    // Problem: sebelumnya request.buf = 0 which causes read() to write into address 0 (kernel area)
    // and crash/overwrite kernel state. Fix: allocate (or reuse) a safe user-space buffer, read into it,
    // then execute user program from that safe buffer. Also enable interrupts before switching to user.
    //
    // Approach:
    // 1. Try to allocate a user page at virtual 0x400000 (4 MiB). If allocation fails, show error.
    // 2. Use that address as the target buffer for EXT2 read().
    // 3. Verify read() return code before jumping to user program.
    // 4. Call sti to enable interrupts (so keyboard IRQs can be delivered) before user iret.
    // ======================================================================

    // Try to allocate a page for the shell (4 MiB). If already allocated, paging_allocate_user_page_frame will fail;
    // in that case assume mapping exists or handle accordingly.
    void *shell_load_addr = (void*)0x0;
    bool allocated_for_shell = false;
    if (!paging_is_page_allocated(&paging_kernel_page_directory, shell_load_addr)) {
        allocated_for_shell = paging_allocate_user_page_frame(&paging_kernel_page_directory, shell_load_addr);
    } else {
        allocated_for_shell = true; // already present
    }

    if (!allocated_for_shell) {
        // cannot allocate page for shell — show error and stop to avoid unsafe read to 0
        framebuffer_clear();
        framebuffer_write(0, 0, 'E', 0xF, 0);
        framebuffer_write(0, 1, 'A', 0xF, 0); // EA = Error Allocate
        while (true) { /* halt here to prevent unsafe behavior */ }
    }

    // Prepare EXT2 read request into the safe buffer (shell_load_addr)
    struct EXT2DriverRequest request = {
        .buf                    = (uint8_t*) shell_load_addr,
        .name                   = "shell",
        .parent_inode           = 1,
        .buffer_size            = 0x100000,
        .name_len               = 5,
    };

    int read_ret = read(request);
    if (read_ret != 0) {
        // read failed: show error code on screen and stop so we don't execute garbage
        framebuffer_clear();
        framebuffer_write(0, 0, 'E', 0xF, 0);
        // display a digit for the error code (0..9)
        framebuffer_write(0, 1, '0' + (read_ret % 10), 0xF, 0);
        while (true) { /* halt */ }
    }

    // indicate that shell was loaded (U)
    framebuffer_write(0, 3, 'U', 0xF, 0);

    struct PageDirectoryEntryFlag flags = paging_kernel_page_directory.table[0].flag;
    if (flags.user_bit) {
        framebuffer_write(0, 5, 'U', 0xA, 0); // "U" = User bit OK
    } else {
        framebuffer_write(0, 5, 'K', 0x4, 0); // "K" = Kernel bit (INI BUG-NYA)
    }

    // Ensure interrupts are enabled before switching to user (so keyboard IRQs can be delivered).
    // Note: kernel_execute_user_program must still setup user EFLAGS with IF=1 for user-mode interrupts.
    __asm__ volatile ("sti");

    kernel_execute_user_program((uint8_t*) shell_load_addr);

    while (true);
}