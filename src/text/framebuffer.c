#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/text/framebuffer.h"
#include "header/stdlib/string.h"
#include "header/cpu/portio.h"

#define FRAMEBUFFER_MEMORY (0xB8000)
#define FRAMEBUFFER_WIDTH  80
#define FRAMEBUFFER_HEIGHT 25

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT    0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

void framebuffer_write(uint8_t row, uint8_t col, char c, uint8_t fg, uint8_t bg) {
    uint16_t *fb = (uint16_t*) FRAMEBUFFER_MEMORY;
    uint8_t attribute = (bg << 4) | (fg & 0x0F);
    uint16_t cell = ((uint16_t)attribute << 8) | c;

    if (row < FRAMEBUFFER_HEIGHT && col < FRAMEBUFFER_WIDTH) {
        fb[row * FRAMEBUFFER_WIDTH + col] = cell;
    }
}

void framebuffer_set_cursor(uint8_t r, uint8_t c) {
    uint16_t pos = r * FRAMEBUFFER_WIDTH + c;

    out(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    out(FB_DATA_PORT, (pos >> 8) & 0xFF);
    out(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    out(FB_DATA_PORT, pos & 0xFF);
}

void framebuffer_clear(void) {
    uint16_t *fb = (uint16_t*) FRAMEBUFFER_MEMORY;
    uint8_t attribute = (0 << 4) | (15 & 0x0F);  // Background hitam, text putih
    uint16_t empty = ((uint16_t)attribute << 8) | ' ';

    for (uint32_t i = 0; i < FRAMEBUFFER_WIDTH * FRAMEBUFFER_HEIGHT; i++) {
        fb[i] = empty;
    }

    framebuffer_set_cursor(0, 0);
}
