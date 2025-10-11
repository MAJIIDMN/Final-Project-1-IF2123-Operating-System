#ifndef _IDT_H
#define _IDT_H

#include <stdint.h>

/**
 * Struktur entri IDT (Interrupt Descriptor Table)
 * yang mendeskripsikan lokasi ISR handler.
 */
struct IDTDescriptor {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_high;
} __attribute__((packed));

/**
 * Struktur IDTR (Interrupt Descriptor Table Register)
 * berisi alamat dan ukuran IDT.
 */
struct IDTR {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

/* Inisialisasi IDT dan load ke CPU (lidt) */
void initialize_idt(void);

#endif
