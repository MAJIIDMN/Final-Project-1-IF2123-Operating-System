#include "header/text/shelltext.h"

void put_char(char c, uint8_t color)
{
    framebuffer_put(c, color);
}

void puts_len(char* str, uint32_t strlen, uint8_t color){
        for(uint32_t i = 0; i < strlen; i++){
            put_char(str[i], color);
        }
}

// void puts(char* str, uint8_t color)
// {
//     uint8_t i = 0;
//     while (str[i] != '\0')
//     {
//         putchar(str[i], color);
//         i++;
//     }
// }