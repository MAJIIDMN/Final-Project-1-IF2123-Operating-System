#include "header/driver/keyboard.h"
#include "header/cpu/portio.h"
#include "header/stdlib/string.h"

// Define a keyboard_state
static struct KeyboardDriverState keyboard_state =
    {
	.read_extended_mode = false,
	.keyboard_input_on = false,
	.keyboard_caps = false,
	.keyboard_shift = false,
	.buffer_index = 0,
	.buffer_len = 0,
	.keyboard_buffer = {0},
};
const char keyboard_scancode_1_to_ascii_map[256] = {
		0, 0x1B, '1', '2', '3', '4', '5', '6',  '7', '8', '9',  '0',  '-', '=', '\b', '\t',
    	'q',  'w', 'e', 'r', 't', 'y', 'u', 'i',  'o', 'p', '[',  ']', '\n',   0,  'a',  's',
    	'd',  'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   0, '\\',  'z', 'x',  'c',  'v',
    	'b',  'n', 'm', ',', '.', '/',   0, '*',    0, ' ',   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0, '-',    0,    0,   0,  '+',    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,

      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
      	0,    0,   0,   0,   0,   0,   0,   0,    0,   0,   0,    0,    0,   0,    0,    0,
};

bool is_keyboard_blocking(void)
{
	return keyboard_state.keyboard_input_on;
};

bool is_scancode_printable(uint8_t scancode)
{
	// for more information on scancode
	// visit: https://www.millisecond.com/support/docs/current/html/language/scancodes.htm
	return (
	    (scancode != EXT_SCANCODE_DOWN &&
	    scancode != EXT_SCANCODE_LEFT &&
	    scancode != EXT_SCANCODE_RIGHT &&
	    scancode != EXT_SCANCODE_UP &&
	    scancode != EXTENDED_SCANCODE_BYTE &&
	    keyboard_scancode_1_to_ascii_map[scancode] > 32 &&
	    keyboard_scancode_1_to_ascii_map[scancode] < 127) ||
		scancode == 0x39); // Handle spacebar here, surely nothing bad is going to happen!
}

void keyboard_state_activate()
{
	keyboard_state.keyboard_input_on = true;
}

void keyboard_state_deactivate()
{
	keyboard_state.keyboard_input_on = false;
}

void keyboard_isr(void)
{
	uint8_t scancode = in(KEYBOARD_DATA_PORT);
	// TODO : Implement scancode processing
	if (!keyboard_state.keyboard_input_on)
	{
		keyboard_state.buffer_index = 0;
	}

	// Handle Shift Key Press
	if (scancode == 0x2A || scancode == 0x36)
	{
		keyboard_state.keyboard_shift = true;
		pic_ack(PIC1_OFFSET + IRQ_KEYBOARD);
		return;
	}

	// Handle Shift Key Release
	if (scancode == 0xAA || scancode == 0xB6)
	{
		keyboard_state.keyboard_shift = false;
		pic_ack(PIC1_OFFSET + IRQ_KEYBOARD);
		return;
	}

	// handle arrow key
	if (scancode == 0xE0)
	{
		uint8_t arrow_key_scancode = in(KEYBOARD_DATA_PORT);
		// uint16_t position = framebuffer_get_cursor();
		// uint16_t row = position / 80;
		// uint16_t col = position % 80;
		
		// up arrow
		if (arrow_key_scancode == 0x48)     
		{
			// if (row > 0) {
			// 	if (framebuffer_read(row - 1, col) != 0) {
			// 		row--;
			// 	} else {
			// 		int found = 0;
			// 		for (int c = FRAMEBUFFER_WIDTH - 1; c >= 0; c--) {
			// 			if (framebuffer_read(row - 1, c) != 0) {
			// 				col = c+1;
			// 				found = 1;
			// 				break;
			// 			}
			// 		}
			// 		if (found)
			// 			row--;
			// 	}
			// }
		}
		// down arrow
		else if (arrow_key_scancode == 0x50){
			// if (row < FRAMEBUFFER_HEIGHT - 1) {
			// 	if (framebuffer_read(row + 1, col) != 0) {
			// 	row++;
			// 	} else {
			// 	int found = 0;
			// 	for (int c = FRAMEBUFFER_WIDTH - 1; c >= 0; c--) {
			// 		if (framebuffer_read(row + 1, c) != 0) {
			// 		col = c+1;
			// 		found = 1;
			// 		break;
			// 		}
			// 	}
			// 	if (found)
			// 	row++;
			// 	}
			// }
    		}
		// left arrow
		else if (arrow_key_scancode == 0x4B)  
		{
			// if (col > 0 && framebuffer_read(row, col - 1) != 0){
			// 	col--;
			// 	keyboard_state.buffer_index--;
			// }
			// // Handle row left edge
			// else if (col == 0 && row > 0)
			// {
			// 	row--;
			// 	col = FRAMEBUFFER_WIDTH - 1;
			// 	while (col > 0 && framebuffer_read(row, col) == 0){
			// 		col--;
			// 	}
			// }
			// keyboard_state.buffer_index--;
		}
		// right arrow
		else if (arrow_key_scancode == 0x4D) 
		{
			// if (col < FRAMEBUFFER_WIDTH - 1 && framebuffer_read(row, col) != 0)
			// 	col++;
			// // Handle row right edge
			// else if (col == FRAMEBUFFER_WIDTH - 1 && row < FRAMEBUFFER_HEIGHT - 1)
			// {
			// 	row++;
			// 	col = 0;
			// }
			// keyboard_state.buffer_index++;
		}
		// framebuffer_set_cursor(row, col);
		// pic_ack(PIC1_OFFSET + IRQ_KEYBOARD);
	}

	if (keyboard_state.keyboard_input_on)
	{

		uint16_t position = framebuffer_get_cursor();
		uint16_t row = position / 80;
		uint16_t col = position % 80;
		char mapped_char = keyboard_scancode_1_to_ascii_map[scancode];
		const char shift_special_map[10] = {')', '!', '@', '#', '$', '%', '^', '&', '*', '('};
		const char shift_symbol_map[128] = {
			['-'] = '_', ['='] = '+', ['['] = '{', [']'] = '}', ['\\'] = '|', [';'] = ':', 
			['\''] = '"', [','] = '<', ['.'] = '>', ['/'] = '?',  
		};


		// framebuffer write printable characters
		if (is_scancode_printable(scancode) && framebuffer_read(FRAMEBUFFER_HEIGHT-1,FRAMEBUFFER_WIDTH-1)==0)
		{
			// Shift configuration
			if (keyboard_state.keyboard_shift)
			{
				if (mapped_char > 0x60 && mapped_char < 0x7b)
				{
				mapped_char -= 0x20;
				}
				else if (mapped_char >= 0x30 && mapped_char <= 0x39)
				{
				mapped_char = shift_special_map[mapped_char - '0'];
				} 
						else if (shift_symbol_map[(int)mapped_char])
						{
							mapped_char = shift_symbol_map[(int)mapped_char];
						}
			}

			// Capslock configuration
			if(keyboard_state.keyboard_caps){
				if(mapped_char > 0x60 && mapped_char < 0x7b){
					mapped_char-=0x20;
				}
				else if(mapped_char > 0x40 && mapped_char < 0x5b){
					mapped_char+=0x20;
				}
			}

			// Shift Chars in row
			if (framebuffer_read(row, col) != 0) {
				for (int c = FRAMEBUFFER_WIDTH - 1; c > col; c--)
				{
					char ch = framebuffer_read(row, c - 1);
					framebuffer_write(row, c, ch, 0xF, 0);
					keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = ch;
					keyboard_state.buffer_index++;
					keyboard_state.buffer_len++;
				}
			}
			framebuffer_write(row, col, mapped_char, 0xF, 0);
			keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = mapped_char;
			col++;
			
			// Shift Buffer
      			if (keyboard_state.buffer_index < KEYBOARD_BUFFER_SIZE - 1) {
				memmove(&keyboard_state.keyboard_buffer[keyboard_state.buffer_index + 2],
								&keyboard_state.keyboard_buffer[keyboard_state.buffer_index+1],
								sizeof(char)*(KEYBOARD_BUFFER_SIZE - keyboard_state.buffer_index));
				keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = mapped_char;
			}

			// Handling Framebuffer limit
			if (col >= FRAMEBUFFER_WIDTH)
			{	
				row++;
				if (row > FRAMEBUFFER_HEIGHT)
				{
					row = FRAMEBUFFER_HEIGHT - 1;
				}

				col = 0;
			}

			framebuffer_set_cursor(row, col);
			keyboard_state.buffer_index++;
			keyboard_state.buffer_len++;
		}

		// handle backspace
		else if (scancode == 0x0E)
		{

			if (keyboard_state.buffer_len > 0)
			{
				// Handling Framebuffer limit
				if (col == 0){	
					row--;
					col = FRAMEBUFFER_WIDTH;
					// Handle full row
					if (framebuffer_read(row,col-1)){
						framebuffer_write(row, col-1, 0x0, 0xF, 0);
						framebuffer_set_cursor(row, col-1);
						keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = 0;
					}else{
						// snapping backspace to the last char of col
						for(int i = FRAMEBUFFER_WIDTH; i > 0; i--){
							if(!framebuffer_read(row, col)){
								col--;
							}
							else if(framebuffer_read(row,col)){
								col++;
								break;
							}
						}
					}
					
				}

				else{
					col--;
					framebuffer_write(row, col, 0x0, 0xF, 0);
					keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = 0;
				}
				framebuffer_set_cursor(row, col);
				keyboard_state.buffer_index--;
				keyboard_state.buffer_len--;
			}

			else if(keyboard_state.buffer_len <= 0){
				keyboard_state.buffer_len = 0;
				keyboard_state.buffer_index = 0;
			}
		}
		
		// handling enter
		else if (scancode == 0X1C)
		{
			row += 1;
			col = 0;

			// Handling Framebuffer limit
			if (row > FRAMEBUFFER_HEIGHT)
			{
				row = FRAMEBUFFER_HEIGHT - 1;
			}

			keyboard_state.keyboard_buffer[keyboard_state.buffer_index] = '\n';
			if(row >= 21){
				framebuffer_scrollup();
				row = 20;
			}
			framebuffer_set_cursor(row, col);
			keyboard_state.buffer_index++;
			keyboard_state.buffer_len++;
		}

		// handling capslock
		else if (scancode == 0x3A)
		{
			keyboard_state.keyboard_caps = !keyboard_state.keyboard_caps;
		}

		// handling tab
		else if (scancode == 0x0F) 
		{ 
			// for (int i = 0; i < 4; i++) 
			// {
			// 	framebuffer_write(row, col, ' ', 0xF, 0);
			// 	keyboard_state.keyboard_buffer[keyboard_state.buffer_index++] = ' ';
			// 	col++;

			// 	// Handle new line
			// 	if (col >= FRAMEBUFFER_WIDTH) 
			// 	{
			// 		row++;
			// 		col = 0;
			// 		if (row >= FRAMEBUFFER_HEIGHT) 
			// 		{
			// 			row = FRAMEBUFFER_HEIGHT - 1;
			// 		}
			// 	}
			// }

			// framebuffer_set_cursor(row, col);
			// keyboard_state.buffer_index = row * FRAMEBUFFER_WIDTH + col;
		}

	}

	if(keyboard_state.buffer_index > keyboard_state.buffer_len){
		keyboard_state.buffer_index = keyboard_state.buffer_len-1;
	}

	pic_ack(PIC1_OFFSET + IRQ_KEYBOARD);
	// End of TODO for now
}

void get_keyboard_buffer(char *buf) {
	// TODO: use memcpy lol
	memcpy(buf, keyboard_state.keyboard_buffer, keyboard_state.buffer_len);
};

uint32_t get_kb_buf_idx(){
	return keyboard_state.buffer_index;
}

char get_end_of_buffer(){
	return keyboard_state.keyboard_buffer[keyboard_state.buffer_index-1];
}

void clear_keyboard_buffer(){
	memset(keyboard_state.keyboard_buffer,0x0,KEYBOARD_BUFFER_SIZE);
	keyboard_state.buffer_index = 0;
	keyboard_state.buffer_len = 0;
}

uint32_t get_kb_buf_len(){
	return keyboard_state.buffer_len;
}