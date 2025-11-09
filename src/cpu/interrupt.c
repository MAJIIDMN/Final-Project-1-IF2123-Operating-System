#include "header/cpu/interrupt.h"
#include "header/cpu/portio.h"
#include "header/cpu/gdt.h"

struct TSSEntry _interrupt_tss_entry = {
    .ss0  = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
};

void set_tss_kernel_current_stack(void) {
    uint32_t stack_ptr;
    // Reading base stack frame instead esp
    __asm__ volatile ("mov %%ebp, %0": "=r"(stack_ptr) : /* <Empty> */);
    // Add 8 because 4 for ret address and other 4 is for stack_ptr variable
    _interrupt_tss_entry.esp0 = stack_ptr + 8; 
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

    if (int_no == (PIC1_OFFSET + IRQ_KEYBOARD)) {
        extern void keyboard_isr(void);
        keyboard_isr();
        return;
    }

    if (int_no >= PIC1_OFFSET && int_no < (PIC1_OFFSET + 16)) {
        uint8_t irq = (uint8_t)(int_no - PIC1_OFFSET);
        pic_ack(irq);
        return;
    }

    (void)frame;
}
