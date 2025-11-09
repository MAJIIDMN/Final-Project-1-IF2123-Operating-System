#include <stdint.h>
#include "header/cpu/idt.h"
#include "header/cpu/interrupt.h"
#include "header/cpu/portio.h"

// IDT dengan 256 entri (interrupt 0x00 - 0xFF)
#define IDT_MAX_ENTIRES 256

static struct IDTDescriptor idt[IDT_MAX_ENTIRES];
static struct IDTR idtr;

// External function untuk main interrupt handler
extern void main_interrupt_handler(struct InterruptFrame frame);

// Assembly wrapper functions yang akan didefinisikan
extern void isr_stub_0(void);
extern void isr_stub_1(void);
extern void isr_stub_2(void);
extern void isr_stub_3(void);
extern void isr_stub_4(void);
extern void isr_stub_5(void);
extern void isr_stub_6(void);
extern void isr_stub_7(void);
extern void isr_stub_8(void);
extern void isr_stub_9(void);
extern void isr_stub_10(void);
extern void isr_stub_11(void);
extern void isr_stub_12(void);
extern void isr_stub_13(void);
extern void isr_stub_14(void);
extern void isr_stub_15(void);
extern void isr_stub_16(void);
extern void isr_stub_17(void);
extern void isr_stub_18(void);
extern void isr_stub_19(void);
extern void isr_stub_20(void);
extern void isr_stub_21(void);
extern void isr_stub_22(void);
extern void isr_stub_23(void);
extern void isr_stub_24(void);
extern void isr_stub_25(void);
extern void isr_stub_26(void);
extern void isr_stub_27(void);
extern void isr_stub_28(void);
extern void isr_stub_29(void);
extern void isr_stub_30(void);
extern void isr_stub_31(void);
extern void isr_stub_32(void);
extern void isr_stub_33(void);
extern void isr_stub_34(void);
extern void isr_stub_35(void);
extern void isr_stub_36(void);
extern void isr_stub_37(void);
extern void isr_stub_38(void);
extern void isr_stub_39(void);
extern void isr_stub_40(void);
extern void isr_stub_41(void);
extern void isr_stub_42(void);
extern void isr_stub_43(void);
extern void isr_stub_44(void);
extern void isr_stub_45(void);
extern void isr_stub_46(void);
extern void isr_stub_47(void);
extern void isr_stub_48(void);

static void set_idt_entry(uint8_t vector, uint32_t isr, uint16_t selector, uint8_t flags) {
    idt[vector].offset_low = isr & 0xFFFF;
    idt[vector].selector = selector;
    idt[vector].zero = 0;
    idt[vector].type_attr = flags;
    idt[vector].offset_high = (isr >> 16) & 0xFFFF;
}

void initialize_idt(void) {
    // Array of ISR function pointers untuk setiap interrupt
    uint32_t isr_table[48] = {
        (uint32_t)isr_stub_0, (uint32_t)isr_stub_1, (uint32_t)isr_stub_2, (uint32_t)isr_stub_3,
        (uint32_t)isr_stub_4, (uint32_t)isr_stub_5, (uint32_t)isr_stub_6, (uint32_t)isr_stub_7,
        (uint32_t)isr_stub_8, (uint32_t)isr_stub_9, (uint32_t)isr_stub_10, (uint32_t)isr_stub_11,
        (uint32_t)isr_stub_12, (uint32_t)isr_stub_13, (uint32_t)isr_stub_14, (uint32_t)isr_stub_15,
        (uint32_t)isr_stub_16, (uint32_t)isr_stub_17, (uint32_t)isr_stub_18, (uint32_t)isr_stub_19,
        (uint32_t)isr_stub_20, (uint32_t)isr_stub_21, (uint32_t)isr_stub_22, (uint32_t)isr_stub_23,
        (uint32_t)isr_stub_24, (uint32_t)isr_stub_25, (uint32_t)isr_stub_26, (uint32_t)isr_stub_27,
        (uint32_t)isr_stub_28, (uint32_t)isr_stub_29, (uint32_t)isr_stub_30, (uint32_t)isr_stub_31,
        (uint32_t)isr_stub_32, (uint32_t)isr_stub_33, (uint32_t)isr_stub_34, (uint32_t)isr_stub_35,
        (uint32_t)isr_stub_36, (uint32_t)isr_stub_37, (uint32_t)isr_stub_38, (uint32_t)isr_stub_39,
        (uint32_t)isr_stub_40, (uint32_t)isr_stub_41, (uint32_t)isr_stub_42, (uint32_t)isr_stub_43,
        (uint32_t)isr_stub_44, (uint32_t)isr_stub_45, (uint32_t)isr_stub_46, (uint32_t)isr_stub_47
    };

    // Inisialisasi IDTR
    idtr.limit = (sizeof(struct IDTDescriptor) * IDT_MAX_ENTIRES) - 1;
    idtr.base = (uint32_t)&idt;
    
    // Clear IDT
    for (int i = 0; i < IDT_MAX_ENTIRES; i++) {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].zero = 0;
        idt[i].type_attr = 0;
        idt[i].offset_high = 0;
    }
    
    // Set up interrupt service routines
    // Flags: 0x8E = Present, DPL=0, 32-bit interrupt gate
    uint8_t flags = 0x8E;
    uint16_t code_segment = 0x08; // Code segment selector dari GDT
    
    // Set up all exception and hardware interrupt handlers
    for (int i = 0; i < 48; i++) {
        set_idt_entry(i, isr_table[i], code_segment, flags);
    }

    // 3.3: set up syscall interrupt
    set_idt_entry(0x30, (uint32_t)isr_stub_48, code_segment, 0xEE); // <-- BENAR
    
    // Load IDT menggunakan assembly instruction
    __asm__ volatile ("lidt %0" : : "m"(idtr));
    
    // Enable interrupts
    __asm__ volatile ("sti");
}