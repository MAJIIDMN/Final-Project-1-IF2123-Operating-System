#ifndef _GDT_H
#define _GDT_H

#include <stdint.h>

/* ---- Konstanta GDT ---- */
#define GDT_MAX_ENTRY_COUNT 32
/* Index 1 => selector 0x08, Index 2 => selector 0x10 */
#define GDT_KERNEL_CODE_SEGMENT_SELECTOR 0x08
#define GDT_KERNEL_DATA_SEGMENT_SELECTOR 0x10
#define GDT_USER_CODE_SEGMENT_SELECTOR 0x18
#define GDT_USER_DATA_SEGMENT_SELECTOR 0x20
#define GDT_TSS_SELECTOR               0x28

extern struct GDTR _gdt_gdtr;

/*
 * Segment Descriptor (persis Intel Vol.3A Fig-3-8)
 *
 *  63                         56 55                     48 47            40 39  38 37  36 35  32
 * +-----------------------------+-------------------------+----------------+----+----+----+----+
 * |        Base 31:24           | G | D/B |   L  |  AVL  | Limit 19:16    |  P | DPL|  S |Type|
 * +-----------------------------+-------------------------+----------------+----+----+----+----+
 * |            Base 23:16       |             Base 15:0                      |        Limit 15:0 |
 * +-----------------------------+--------------------------------------------+-------------------+
 */
struct SegmentDescriptor {
    /* Byte 0..1  : Limit 15:0  */
    uint16_t segment_low;      /* alias: limit_low  */

    /* Byte 2..3  : Base 15:0   */
    uint16_t base_low;

    /* Byte 4     : Base 23:16  */
    uint8_t  base_mid;

    /* Byte 5     : Access byte: Type(4), S(1), DPL(2), P(1) */
    uint8_t  type_bit     : 4; /* TYPE */
    uint8_t  non_system   : 1; /* S: 0=system, 1=code/data */
    uint8_t  dpl          : 2; /* Descriptor Privilege Level */
    uint8_t  present      : 1; /* P */

    /* Byte 6     : Flags+LimitHigh: Limit 19:16 (4), AVL(1), L(1), D/B(1), G(1) */
    uint8_t  segment_high : 4; /* LIMIT 19:16 */
    uint8_t  available    : 1; /* AVL */
    uint8_t  long_mode    : 1; /* L: 64-bit code seg (IA-32e only); 0 di 32-bit */
    uint8_t  big          : 1; /* D/B: 0=16-bit, 1=32-bit */
    uint8_t  granularity  : 1; /* G: 0=byte, 1=4KiB */

    /* Byte 7     : Base 31:24  */
    uint8_t  base_high;
} __attribute__((packed));

/* Tabel GDT: array descriptor dengan ukuran tetap */
struct GlobalDescriptorTable {
    struct SegmentDescriptor table[GDT_MAX_ENTRY_COUNT];
} __attribute__((packed));

/*
 * GDTR: limit (size-1) + base address dari GDT
 * Catatan: pointer berukuran 32-bit di -m32, total ukuran GDTR = 6 byte.
 */
struct GDTR {
    uint16_t                      size;
    struct GlobalDescriptorTable *address;
} __attribute__((packed));

void gdt_install_tss(void);

#endif /* _GDT_H */
