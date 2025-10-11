#include "header/cpu/interrupt.h"
#include "header/cpu/portio.h"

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
