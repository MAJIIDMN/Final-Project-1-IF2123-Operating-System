#include "header/cpu/gdt.h"
#include "header/cpu/interrupt.h"

/* GDT: [0]=Null, [1]=Kernel Code, [2]=Kernel Data */
struct GlobalDescriptorTable global_descriptor_table = {
    .table = {
        /* 0) Null descriptor */
        {
            .segment_low   = 0x0000,
            .base_low      = 0x0000,
            .base_mid      = 0x00,
            .type_bit      = 0x0,
            .non_system    = 0,
            .dpl           = 0,
            .present       = 0,
            .segment_high  = 0x0,
            .avl           = 0,
            .long_mode     = 0,
            .db            = 0,
            .granularity   = 0,
            .base_high     = 0x00,
        },

        /* 1) Kernel code segment */
        {
            .segment_low   = 0xFFFF,  // Limit[15:0]
            .base_low      = 0x0000,  // Base[15:0]
            .base_mid      = 0x00,    // Base[23:16]
            .type_bit      = 0xA,     // 1010b: Code, exec+read, non-conforming, not accessed
            .non_system    = 1,       // S=1 (code/data)
            .dpl           = 0,       // ring 0
            .present       = 1,       // P=1
            .segment_high  = 0xF,     // Limit[19:16]
            .avl           = 0,
            .long_mode     = 0,       // L=0 (32-bit)
            .db            = 1,       // D/B=1 (32-bit operand)
            .granularity   = 1,       // G=1 (4KiB)
            .base_high     = 0x00,    // Base[31:24]
        },

        /* 2) Kernel data segment */
        {
            .segment_low   = 0xFFFF,
            .base_low      = 0x0000,
            .base_mid      = 0x00,
            .type_bit      = 0x2,     // 0010b: Data, writable, expand-up, not accessed
            .non_system    = 1,
            .dpl           = 0,
            .present       = 1,
            .segment_high  = 0xF,
            .avl           = 0,
            .long_mode     = 0,
            .db            = 1,
            .granularity   = 1,
            .base_high     = 0x00,
        },

        /* 3) User code segment */
        {
            .segment_low   = 0xFFFF,  // Limit[15:0]
            .base_low      = 0x0000,  // Base[15:0]
            .base_mid      = 0x00,    // Base[23:16]
            .type_bit      = 0xA,     // 1010b: Code, exec+read, non-conforming, not accessed
            .non_system    = 1,       // S=1 (code/data)
            .dpl           = 3,       // ring 3
            .present       = 1,       // P=1
            .segment_high  = 0xF,     // Limit[19:16]
            .avl           = 0,
            .long_mode     = 0,       // L=0 (32-bit)
            .db            = 1,       // D/B=1 (32-bit operand)
            .granularity   = 1,       // G=1 (4KiB)
            .base_high     = 0x00,    // Base[31:24]
        },

        /* 4) User data segment */
        {
            .segment_low   = 0xFFFF,
            .base_low      = 0x0000,
            .base_mid      = 0x00,
            .type_bit      = 0x2,     // 0010b: Data, writable, expand-up, not accessed
            .non_system    = 1,
            .dpl           = 3,
            .present       = 1,
            .segment_high  = 0xF,
            .avl           = 0,
            .long_mode     = 0,
            .db            = 1,
            .granularity   = 1,
            .base_high     = 0x00,
        },

        // TSS entry
        {
            .segment_high      = (sizeof(struct TSSEntry) & (0xF << 16)) >> 16,
            .segment_low       = sizeof(struct TSSEntry),
            .base_high         = 0,
            .base_mid          = 0,
            .base_low          = 0,
            .non_system        = 0,    // S bit
            .type_bit          = 0x9,
            .dpl               = 0,    // DPL
            .present           = 1,    // P bit
            .db                = 0,    // D/B bit
            .long_mode         = 0,    // L bit
            .granularity       = 0,    // G bit
        },

    }
};

/* GDTR: size = sizeof(GDT) - 1, address = &GDT */
struct GDTR _gdt_gdtr = {
    .size    = sizeof(global_descriptor_table) - 1,
    .address = &global_descriptor_table,
};

void gdt_install_tss(void) {
    uint32_t base = (uint32_t) &_interrupt_tss_entry;
    global_descriptor_table.table[5].base_high = (base & (0xFF << 24)) >> 24;
    global_descriptor_table.table[5].base_mid  = (base & (0xFF << 16)) >> 16;
    global_descriptor_table.table[5].base_low  = base & 0xFFFF;
}

