// #define KERNEL_STACK_SIZE 2097152

// #include "header/cpu/interrupt.h"
// #include "header/cpu/portio.h"
// #include "header/cpu/gdt.h"
// #include "header/text/framebuffer.h"
// #include "header/filesystem/ext2.h"
// #include "header/driver/keyboard.h"

// extern uint8_t kernel_stack[];

// struct TSSEntry _interrupt_tss_entry = {
//     .ss0  = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
// };

// void set_tss_kernel_current_stack(void) {
//     // esp0 HARUS menunjuk ke AKHIR dari stack kernel permanen
//     _interrupt_tss_entry.esp0 = (uint32_t)kernel_stack + KERNEL_STACK_SIZE;
// }


// void io_wait(void) {
//     out(0x80, 0);
// }

// void pic_ack(uint8_t irq) {
//     if (irq >= 8) {
//         out(PIC2_COMMAND, PIC_ACK);
//     }
//     out(PIC1_COMMAND, PIC_ACK);
// }

// void pic_remap(void) {
//     out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();
//     out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();

//     out(PIC1_DATA, PIC1_OFFSET); io_wait();
//     out(PIC2_DATA, PIC2_OFFSET); io_wait();

//     out(PIC1_DATA, 0x04); io_wait();
//     out(PIC2_DATA, 0x02); io_wait();

//     out(PIC1_DATA, ICW4_8086); io_wait();
//     out(PIC2_DATA, ICW4_8086); io_wait();

//     out(PIC1_DATA, PIC_DISABLE_ALL_MASK);
//     out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
// }


// void activate_keyboard_interrupt(void) {
//     uint8_t master_mask = (uint8_t)~(1u << IRQ_KEYBOARD);
//     out(PIC1_DATA, master_mask);
//     out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
// }

// void main_interrupt_handler(struct InterruptFrame frame) {
//     uint32_t int_no = frame.int_number;

//     // Lakuin syscall 
//     if (int_no == 0x30) {
//         syscall(frame); 
//         return;         
//     }

//     if (int_no == (PIC1_OFFSET + IRQ_KEYBOARD)) {
//         extern void keyboard_isr(void);
//         keyboard_isr();
//         pic_ack(IRQ_KEYBOARD);
//         return;
//     }

//     if (int_no >= PIC1_OFFSET && int_no < (PIC1_OFFSET + 16)) {
//         uint8_t irq = (uint8_t)(int_no - PIC1_OFFSET);
//         pic_ack(irq);
//         return;
//     }

//     (void)frame;
// }


// // Variabel statis untuk melacak posisi kursor
// static int g_cursor_row = 0;
// static int g_cursor_col = 0;

// /**
//  * @brief Menulis satu karakter ke layar di posisi kursor saat ini
//  * dan memajukan kursor.
//  */
// void kernel_putchar(char c, uint8_t color) {
//     if (c == '\n') {
//         // Jika newline, pindah ke baris berikutnya
//         g_cursor_col = 0;
//         g_cursor_row++;
//     } else {
//         // Tulis karakter ke framebuffer
//         framebuffer_write(g_cursor_row, g_cursor_col, c, color, 0); // Asumsi background hitam (0)
//         g_cursor_col++;
//     }

//     // Jika kolom mencapai akhir, pindah ke baris berikutnya
//     if (g_cursor_col >= FRAMEBUFFER_WIDTH) {
//         g_cursor_col = 0;
//         g_cursor_row++;
//     }

//     // TODO: Implementasikan scrolling jika g_cursor_row >= FRAMEBUFFER_HEIGHT
//     if (g_cursor_row >= FRAMEBUFFER_HEIGHT) {
//         g_cursor_row = 0; // Untuk saat ini, kembali ke atas
//         g_cursor_col = 0;
//     }

//     // Perbarui kursor hardware
//     framebuffer_set_cursor(g_cursor_row, g_cursor_col);
// }


// /**
//  * @brief Implementasi 'puts' sisi KERNEL.
//  * Fungsi inilah yang dicari oleh 'case 6:'.
//  */
// void puts(char* str, uint32_t len, uint8_t color) {
//     for (uint32_t i = 0; i < len; i++) {
//         // Panggil kernel_putchar (yang sudah Anda buat)
//         kernel_putchar(str[i], (uint8_t)color); 
//     }
// }

// // 3.3.1 Syscall
// void syscall(struct InterruptFrame frame) {
//     switch (frame.cpu.general.eax) {
//         case 0:
//             *((int8_t*) frame.cpu.general.ecx) = read(
//                 *(struct EXT2DriverRequest*) frame.cpu.general.ebx
//             );
//             break;
//         case 1:
//             *((int8_t*) frame.cpu.general.ecx) = read_directory(
//                 (struct EXT2DriverRequest*) frame.cpu.general.ebx
//             );
//             break;
//         case 2:
//             *((int8_t*) frame.cpu.general.ecx) = write(
//                 (struct EXT2DriverRequest*) frame.cpu.general.ebx
//             );
//             break;
//         case 3:
//             *((int8_t*) frame.cpu.general.ecx) = delete(
//                 *(struct EXT2DriverRequest*) frame.cpu.general.ebx
//             );
//             break;
//         case 4:
//             get_keyboard_buffer((char*) frame.cpu.general.ebx);
//             break;
//         case 5: 
//             kernel_putchar(
//                 (char)frame.cpu.general.ebx,   
//                 (uint8_t)frame.cpu.general.ecx  
//             );
//             break;
//         case 6:
//             puts(
//                 (char*) frame.cpu.general.ebx, 
//                 frame.cpu.general.ecx, 
//                 frame.cpu.general.edx
//             ); // Assuming puts() exist in kernel
//             break;
//         case 7: 
//             keyboard_state_activate();
//             break;
//         case 8:
//             framebuffer_clear();
//             break;
//         case 9:
//             framebuffer_set_cursor(
//                 (uint8_t) frame.cpu.general.ebx,
//                 (uint8_t) frame.cpu.general.ecx
//             );
//         default:
//             break;
//     }
// }


#define KERNEL_STACK_SIZE 2097152

#include "header/cpu/interrupt.h"
#include "header/cpu/portio.h"
#include "header/cpu/gdt.h"
#include "header/text/framebuffer.h"
#include "header/filesystem/ext2.h"
#include "header/driver/keyboard.h"

extern uint8_t kernel_stack[];

struct TSSEntry _interrupt_tss_entry = {
    .ss0  = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
};

/**
 * PERBAIKAN DI SINI:
 * Fungsi ini SEHARUSNYA mengatur esp0 ke stack kernel PERMANEN,
 * bukan stack 'kernel_setup' yang sementara.
 */
void set_tss_kernel_current_stack(void) {
    // esp0 HARUS menunjuk ke AKHIR dari stack kernel permanen
    _interrupt_tss_entry.esp0 = (uint32_t)kernel_stack + KERNEL_STACK_SIZE;
}


void io_wait(void) {
    out(0x80, 0);
}

void pic_ack(uint8_t irq) {
    if (irq >= 8) {
        out(PIC2_COMMAND, PIC_ACK);
    }
    out(PIC1_COMMAND, PIC_ACK);
}

void pic_remap(void) {
    out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();
    out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();

    out(PIC1_DATA, PIC1_OFFSET); io_wait();
    out(PIC2_DATA, PIC2_OFFSET); io_wait();

    out(PIC1_DATA, 0x04); io_wait();
    out(PIC2_DATA, 0x02); io_wait();

    out(PIC1_DATA, ICW4_8086); io_wait();
    out(PIC2_DATA, ICW4_8086); io_wait();

    out(PIC1_DATA, PIC_DISABLE_ALL_MASK);
    out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
}


void activate_keyboard_interrupt(void) {
    uint8_t master_mask = (uint8_t)~(1u << IRQ_KEYBOARD);
    out(PIC1_DATA, master_mask);
    out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
}

void main_interrupt_handler(struct InterruptFrame frame) {
    uint32_t int_no = frame.int_number;

    // Lakuin syscall 
    if (int_no == 0x30) {
        syscall(frame); 
        return;         
    }

    if (int_no == (PIC1_OFFSET + IRQ_KEYBOARD)) {
        extern void keyboard_isr(void);
        keyboard_isr();
        pic_ack(IRQ_KEYBOARD);
        return;
    }

    if (int_no >= PIC1_OFFSET && int_no < (PIC1_OFFSET + 16)) {
        uint8_t irq = (uint8_t)(int_no - PIC1_OFFSET);
        pic_ack(irq);
        return;
    }

    (void)frame;
}


// Variabel statis untuk melacak posisi kursor
static int g_cursor_row = 0;
static int g_cursor_col = 0;

/**
 * @brief Menulis satu karakter ke layar di posisi kursor saat ini
 * dan memajukan kursor.
 */
void kernel_putchar(char c, uint8_t color) {
    if (c == '\n') {
        // Jika newline, pindah ke baris berikutnya
        g_cursor_col = 0;
        g_cursor_row++;
    } else {
        // Tulis karakter ke framebuffer
        framebuffer_write(g_cursor_row, g_cursor_col, c, color, 0); // Asumsi background hitam (0)
        g_cursor_col++;
    }

    // Jika kolom mencapai akhir, pindah ke baris berikutnya
    if (g_cursor_col >= FRAMEBUFFER_WIDTH) {
        g_cursor_col = 0;
        g_cursor_row++;
    }

    // TODO: Implementasikan scrolling jika g_cursor_row >= FRAMEBUFFER_HEIGHT
    if (g_cursor_row >= FRAMEBUFFER_HEIGHT) {
        g_cursor_row = 0; // Untuk saat ini, kembali ke atas
        g_cursor_col = 0;
    }

    // Perbarui kursor hardware
    framebuffer_set_cursor(g_cursor_row, g_cursor_col);
}


/**
 * @brief Implementasi 'puts' sisi KERNEL.
 * Fungsi inilah yang dicari oleh 'case 6:'.
 */
void puts(char* str, uint32_t len, uint8_t color) {
    for (uint32_t i = 0; i < len; i++) {
        // Panggil kernel_putchar (yang sudah Anda buat)
        kernel_putchar(str[i], (uint8_t)color); 
    }
}

// 3.3.1 Syscall
void syscall(struct InterruptFrame frame) {
    switch (frame.cpu.general.eax) {
        case 0:
            *((int8_t*) frame.cpu.general.ecx) = read(
                *(struct EXT2DriverRequest*) frame.cpu.general.ebx
            );
            break;
        case 1:
            *((int8_t*) frame.cpu.general.ecx) = read_directory(
                (struct EXT2DriverRequest*) frame.cpu.general.ebx
            );
            break;
        case 2:
            *((int8_t*) frame.cpu.general.ecx) = write(
                (struct EXT2DriverRequest*) frame.cpu.general.ebx
            );
            break;
        case 3:
            *((int8_t*) frame.cpu.general.ecx) = delete(
                *(struct EXT2DriverRequest*) frame.cpu.general.ebx
            );
            break;
        case 4:
            get_keyboard_buffer((char*) frame.cpu.general.ebx);
            break;
        case 5: 
            kernel_putchar(
                (char)frame.cpu.general.ebx,   
                (uint8_t)frame.cpu.general.ecx  
            );
            break;
        case 6:
            puts(
                (char*) frame.cpu.general.ebx, 
                frame.cpu.general.ecx, 
                frame.cpu.general.edx
            ); // Assuming puts() exist in kernel
            break;
        case 7: 
            keyboard_state_activate();
            break;
        case 8:
            framebuffer_clear();
            // Perbarui juga kursor internal dan hardware
            g_cursor_row = 0;
            g_cursor_col = 0;
            framebuffer_set_cursor(0, 0);
            break;
        case 9:
            framebuffer_set_cursor(
                (uint8_t) frame.cpu.general.ebx,
                (uint8_t) frame.cpu.general.ecx
            );
            // Perbarui juga kursor internal
            g_cursor_row = (uint8_t) frame.cpu.general.ebx;
            g_cursor_col = (uint8_t) frame.cpu.general.ecx;
            break;
        default:
            break;
    }
}