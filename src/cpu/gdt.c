#include "header/cpu/gdt.h"
#include "header/cpu/interrupt.h"

/**
 * global_descriptor_table, predefined GDT.
 * Initial SegmentDescriptor already set properly according to Intel Manual & OSDev.
 * Table entry : [{Null Descriptor}, {Kernel Code}, {Kernel Data (variable, etc)}, ...].
 */
struct GlobalDescriptorTable global_descriptor_table = {
    .table = {
        {
            // TODO : Implement
            // Null Descriptor
            .segment_low = 0x0000,
            .base_low = 0x0000,
            .base_mid = 0x00,
            .type_bit = 0x0, // Not used
            .non_system = 0x0, // System segment
            .dpl = 0x0,
            .present = 0x0,
            .segment_high = 0x0,
            .avl = 0x0,
            .long_mode = 0x0,
            .db = 0x0,
            .granularity = 0x0,
            .base_high = 0x00
            // end of TODO
        },
        {
            // TODO : Implement
            // Kernel Mode Code Segment
            .segment_low = 0xFFFF,
            .base_low = 0x0000,
            .base_mid = 0x00,
            // Access Byte = 0x9A
            .type_bit = 0x9a & 0xF, // 0xa or 1010
            .non_system = (0x9a >> 4) & 0x1, // 1
            .dpl = (0x9a >> 5) & 0x3, // 0
            .present = (0x9a >> 7) & 0x1, // 1
            .segment_high = 0xF,
            // Flags = 0xC
            .avl = 0xC & 0x1, // 0
            .long_mode = (0xC >> 1) & 0x1, // 0
            .db = (0xC >> 2) & 0x1, // 1
            .granularity = (0xC >> 3) & 0x1, // 1
            .base_high = 0x00
            // End of TODO
        },
        {
            // TODO : Implement
            // Kernel Mode Data Segment
            .segment_low = 0xFFFF,
            .base_low = 0x0000,
            .base_mid = 0x00,
            // Access Byte = 0x92
            .type_bit = 0x92 & 0xF, // 0x2 or 0010
            .non_system = (0x92 >> 4) & 0x1, // 1
            .dpl = (0x92 >> 5) & 0x3, // 00
            .present = (0x92 >> 7) & 0x1, // 1
            .segment_high = 0xF,
            // Flags = 0xC
            .avl = 0xC & 0x1, // 0
            .long_mode = (0xC >> 1) & 0x1, // 0
            .db = (0xC >> 2) & 0x1, // 1
            .granularity = (0xC >> 3) & 0x1, // 1
            .base_high = 0x00
            // End of TODO
        },
        {
            // User Mode Code Segment
            .segment_low = 0xFFFF,
            .base_low = 0x0000,
            .base_mid = 0x00,
            // Access Byte = 0xFA
            .type_bit = 0xFA & 0xF, // 0xA or 1010
            .non_system = (0xFA >> 4) & 0x1, // 1
            .dpl = (0xFA >> 5) & 0x3, // 0b11
            .present = (0xFA >> 7) & 0x1, // 1
            .segment_high = 0xF,
            // Flags = 0xC
            .avl = 0xC & 0x1, // 0
            .long_mode = (0xC >> 1) & 0x1, // 0
            .db = (0xC >> 2) & 0x1, // 1
            .granularity = (0xC >> 3) & 0x1, // 1
            .base_high = 0x00

        },
        {
            // User Mode Data Segment
            .segment_low = 0xFFFF,
            .base_low = 0x0000,
            .base_mid = 0x00,
            // Access Byte = 0xF2
            .type_bit = 0xF2 & 0xF, // 0x2 or 0010
            .non_system = (0xF2 >> 4) & 0x1, // 1
            .dpl = (0xF2 >> 5) & 0x3, // 0b11
            .present = (0xF2 >> 7) & 0x1, // 1
            .segment_high = 0xF,
            // Flags = 0xC
            .avl = 0xC & 0x1, // 0
            .long_mode = (0xC >> 1) & 0x1, // 0
            .db = (0xC >> 2) & 0x1, // 1
            .granularity = (0xC >> 3) & 0x1, // 1
            .base_high = 0x00
        },
        {
            // Task State Segment
            .segment_high = (sizeof(struct TSSEntry) & (0xF << 16)) >> 16,
            .segment_low = sizeof(struct TSSEntry) & 0xFFFF,
            .base_low = 0,
            .base_mid = 0,
            .base_high = 0,
            .non_system = 0,
            .type_bit = 0x9,
            .dpl = 0,
            .present = 1,
            .db = 1,
            .long_mode = 0,
            .granularity = 0,
            .avl = 0,
        }
    }
};

/**
 * _gdt_gdtr, predefined system GDTR. 
 * GDT pointed by this variable is already set to point global_descriptor_table above.
 * From: https://wiki.osdev.org/Global_Descriptor_Table, GDTR.size is GDT size minus 1.
 */
struct GDTR _gdt_gdtr = {
    // TODO : Implement, this GDTR will point to global_descriptor_table. 
    //        Use sizeof operator
    .size = sizeof(struct GlobalDescriptorTable) - 1,
    .address = &global_descriptor_table
    // End of TODO
};

void gdt_install_tss(void) {
    uint32_t base = (uint32_t) &_interrupt_tss_entry;
    global_descriptor_table.table[5].base_high = (base & (0xFF << 24)) >> 24;
    global_descriptor_table.table[5].base_mid  = (base & (0xFF << 16)) >> 16;
    global_descriptor_table.table[5].base_low  = base & 0xFFFF;
}