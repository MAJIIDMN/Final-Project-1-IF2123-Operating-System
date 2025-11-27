#include "header/cpu/idt.h"
#include "header/cpu/gdt.h"

struct InterruptDescriptorTable interrupt_descriptor_table = {
    .table={{0}}
};

struct IDTR _idt_idtr = {
    .size = sizeof(struct InterruptDescriptorTable) - 1,
    .address = &interrupt_descriptor_table
};

void initialize_idt(void) {
    /* 
     * TODO: 
     * Iterate all isr_stub_table,
     * Set all IDT entry with set_interrupt_gate()
     * with following values:
     * Vector: i
     * Handler Address: isr_stub_table[i]
     * Segment: GDT_KERNEL_CODE_SEGMENT_SELECTOR
     * Privilege: 0
     */

    for (uint8_t int_vector = 0; int_vector < ISR_STUB_TABLE_LIMIT; int_vector++){
        uint8_t privilege = 0;
        if(int_vector == 0x30){
            privilege = 0x3; // User privilege
        }
        set_interrupt_gate(int_vector, isr_stub_table[int_vector], GDT_KERNEL_CODE_SEGMENT_SELECTOR, privilege);
    };

    // End of TODO

    __asm__ volatile("lidt %0" : : "m"(_idt_idtr));
    __asm__ volatile("sti");
}

void set_interrupt_gate(
    uint8_t  int_vector, 
    void     *handler_address, 
    uint16_t gdt_seg_selector, 
    uint8_t  privilege
) {
    struct IDTGate *idt_int_gate = &interrupt_descriptor_table.table[int_vector];
    // TODO : Set handler offset, privilege & segment
    // Use &-bitmask, bitshift, and casting for offset 
    idt_int_gate->offset_low = 0xFFFF & (uint32_t)(handler_address);
    idt_int_gate->offset_high = 0xFFFF & ((uint32_t)(handler_address) >> 16);
    idt_int_gate->privilege = 0b11 & privilege;
    idt_int_gate->segment = gdt_seg_selector;
    // End of TODO

    // Target system 32-bit and flag this as valid interrupt gate
    idt_int_gate->_r_bit_1    = INTERRUPT_GATE_R_BIT_1;
    idt_int_gate->_r_bit_2    = INTERRUPT_GATE_R_BIT_2;
    idt_int_gate->_r_bit_3    = INTERRUPT_GATE_R_BIT_3;
    idt_int_gate->gate_32     = 1;
    idt_int_gate->valid_bit   = 1;
}
