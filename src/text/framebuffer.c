#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/text/framebuffer.h"
#include "header/stdlib/string.h"
#include "header/cpu/portio.h"

static struct FramebufferState framebuffer_state = {
        .row = 0, 
        .col = 0, 
        .fg = 0xF, 
        .bg = 0
    };

void framebuffer_set_cursor(uint8_t r, uint8_t c)
{
        // TODO : Implement
        uint16_t offset = r * FRAMEBUFFER_WIDTH + c;

        // Lower Byte of Cursor Position
        out(CURSOR_PORT_CMD, 0x0F);
        out(CURSOR_PORT_DATA, (uint8_t)(offset & 0xFF));

        // High Byte of Cursor Position
        out(CURSOR_PORT_CMD, 0x0E);
        out(CURSOR_PORT_DATA, (uint8_t)((offset >> 8) & 0xFF));

        framebuffer_state.row = r;
        framebuffer_state.col = c;
        // End of TODO
}

void framebuffer_write(uint8_t row, uint8_t col, char c, uint8_t fg, uint8_t bg)
{
        // TODO : Implement
        uint16_t attrib = (bg << 4) | (fg & 0x0f);
        volatile uint16_t *where;
        where = (volatile uint16_t *)FRAMEBUFFER_MEMORY_OFFSET + (row * FRAMEBUFFER_WIDTH + col);
        *where = c | (attrib << 8);
        // End of TODO
}

void framebuffer_write_string(uint8_t row, uint8_t col, char* str, uint8_t fg, uint8_t bg)
{       
        int32_t str_len = strlen(str);
        char to_write = str[0];
        for(int i = 0; i < str_len; i++) {
                to_write = str[i];
                framebuffer_write(row, col, to_write, fg, bg);
                col++;
                if (col >= FRAMEBUFFER_WIDTH) {
                        col = 0;
                        row++;
                }
        }
}

void framebuffer_clear(void)
{
        // TODO : Implement
        uint16_t clear_value = (0x07 << 8) | 0x00; // Clear character with grey fg and black bg
        volatile uint16_t *where;
        where = (volatile uint16_t *)FRAMEBUFFER_MEMORY_OFFSET;

        for (int i = 0; i < FRAMEBUFFER_WIDTH * FRAMEBUFFER_HEIGHT; i++)
        {
                *where = clear_value;
                where++;
        }

        framebuffer_set_cursor(0, 0);
        // End of TODO
}

uint16_t framebuffer_get_cursor()
{
        uint16_t high_loc;
        uint8_t low_loc;
        uint16_t location;

        out(CURSOR_PORT_CMD, 0x0F);
        low_loc = in(CURSOR_PORT_DATA);
        out(CURSOR_PORT_CMD, 0x0E);
        high_loc = in(CURSOR_PORT_DATA);

        location = (high_loc << 8) | low_loc;
        return location;
}

uint8_t framebuffer_read(uint8_t row, uint8_t col)
{
        volatile uint16_t *where = (volatile uint16_t *)FRAMEBUFFER_MEMORY_OFFSET;
        where += (row * FRAMEBUFFER_WIDTH + col);
        return (uint8_t)(*where & 0xFF); // Extract and return only the character
}

void framebuffer_scrollup(){

        int row = 0;
        
        for(row = 0; row < 21; row++){
                uint16_t* upper_row = (uint16_t*)(FRAMEBUFFER_MEMORY_OFFSET + row * FRAMEBUFFER_WIDTH * 2);
                uint16_t* lower_row = (uint16_t*)(FRAMEBUFFER_MEMORY_OFFSET + (row + 1) * FRAMEBUFFER_WIDTH * 2);

                memcpy(upper_row, lower_row, FRAMEBUFFER_WIDTH * sizeof(uint16_t));
        }

        uint16_t* last_row = (uint16_t*)(FRAMEBUFFER_MEMORY_OFFSET) + (21 * FRAMEBUFFER_WIDTH);
        memset(last_row, 0, FRAMEBUFFER_WIDTH * sizeof(uint16_t)); // Clear last row

}

void framebuffer_newline()
{       
        uint8_t col = framebuffer_state.col;
        uint8_t row = framebuffer_state.row;

        if(row >= 20){
                framebuffer_scrollup();
                row--;
        }
        
        row++;
        col = 0;

        // Handling Framebuffer limit
        if (row >= FRAMEBUFFER_HEIGHT)
        {
                row = 0;
        }

        framebuffer_set_cursor(row, col);
}

void framebuffer_put(char c, uint8_t fg_color){

        uint8_t col = framebuffer_state.col;
        uint8_t row = framebuffer_state.row;

        if (c == '\n')
        {
                framebuffer_newline();
                return;
        }

        framebuffer_write(row, col, c, fg_color, framebuffer_state.bg);
        col++;

        if (col >= FRAMEBUFFER_WIDTH)
        {
                framebuffer_newline();
        }
        else
        {
                framebuffer_set_cursor(row, col);
        }
}

