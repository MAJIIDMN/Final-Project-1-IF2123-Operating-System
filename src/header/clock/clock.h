#ifndef CLOCK_H_
#define CLOCK_H_

#define BIOS_BLACK          0b0000
#define BIOS_BLUE           0b0001
#define BIOS_GREEN          0b0010
#define BIOS_CYAN           0b0011
#define BIOS_RED            0b0100
#define BIOS_MAGENTA        0b0101
#define BIOS_BROWN          0b0110
#define BIOS_GREY           0b0111 
#define BIOS_DARK_GREY      0b1000
#define BIOS_LIGHT_BLUE     0b1001
#define BIOS_LIGHT_GREEN    0b1010
#define BIOS_LIGHT_CYAN     0b1011
#define BIOS_LIGHT_RED      0b1100
#define BIOS_LIGHT_MAGENTA  0b1101
#define BIOS_YELLOW         0b1110
#define BIOS_WHITE          0b1111

#define READ 0 
#define READ_DIRECTORY 1 
#define WRITE 2 
#define DELETE 3
#define GET_KEYBOARD_BUFFER 4
#define PUT 5 
#define PUTS 6 
#define ACTIVATE_KEYBOARD 7 
#define DEACTIVATE_KEYBOARD 8
#define GET_PROMPT 9
#define CLEAR_FRAMEBUFFER 10
#define EXIT_PROGRAM 11
#define EXEC 12
#define KILL 13
#define PS 14
#define PRINT_TIME 15

#define ITERATIONS_PER_MS 10000

#include "../stdlib/string.h"
#include "header/stdlib/stdtype.h"

void syscall_clock(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx);

struct TimeFrame{
        uint8_t second;
        uint8_t minute;
        uint8_t hour;
        uint8_t day;
        uint8_t month;
        uint32_t year;
};

#endif