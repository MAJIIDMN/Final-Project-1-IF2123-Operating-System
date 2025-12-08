#include "header/text/welcome.h"
#include "header/text/framebuffer.h"
#include "header/stdlib/string.h"
#include "header/cpu/portio.h"

static void delay_ticks(uint32_t ticks){
        for(volatile uint32_t i = 0; i < ticks; i++){
                __asm__ volatile("nop");
        }
}

static void show_banner(const char** lines, uint8_t line_count, uint8_t fg, uint8_t bg, uint32_t ticks){
        framebuffer_clear();

        uint32_t max_len = 0;
        for(uint8_t i = 0; i < line_count; i++){
                uint32_t len = strlen((char*)lines[i]);
                if(len > max_len) max_len = len;
        }

        int32_t start_row = (int32_t)(FRAMEBUFFER_HEIGHT / 2) - (int32_t)(line_count / 2);
        if(start_row < 0) start_row = 0;
        int32_t start_col = (int32_t)(FRAMEBUFFER_WIDTH - max_len) / 2;
        if(start_col < 0) start_col = 0;

        for(uint8_t i = 0; i < line_count; i++){
                framebuffer_write_string((uint8_t)(start_row + i), (uint8_t)start_col, (char*)lines[i], fg, bg);
        }

        delay_ticks(ticks);
}

void show_welcome(void){
        static const char *rose_ascii[] = {
                "                   .,,. ",
                "            .,v%;mmmmmmmm;%%vv,. ",
                "         ,vvv%;mmmvv;vvvmmm;%vvvv,    .,,. ",
                "  ,, ,vvvnnv%;mmmvv;%%;vvmmm;%vvvv%;mmmmmmm, ",
                ",mmmmmm;%%vv%;mmmvv;%%;vvmmm;%v%;mmmmmmmmmmm ",
                "mmmmmmmmmmm;%%;mmmvv%;vvmmm;%mmmmmmmmmmmmmm' ",
                "`mmmmmmmmmmmmmm%;mmv;vmmm;mmmmmmm;%vvvvvv' ",
                "    `%%%%%;mmmmmmmm;v%v;mmmmmm;%vvvnnvv' ",
                "     vvvvvv%%%%;mmmm%;mmmmmm;%vvvnnnnvv ",
                "     `vvnnnnvvv%%%;m;mmmmm;%vvnnmmnnvv' ",
                "      vvnmmnnnnvvv%%mmmm;%vvnnmmmnnnvv ",
                "      `vvnmmmnnvvv%mmm;%vvnnmmmmnnnvv' ",
                "       `vvnmmmmvv%mmm;%vvnnmmmmnnnvv' ",
                "        `vvnmmmvv%mm;%vvvnnmmmnnvvv' ",
                "          `vvnmmvv%m;%vvvvnmnvvvv' ",
                "           .;;vvvvvm;%vvvvvvvv' ",
                "        .;;;;;;;;;;;;;;;;;;;;, ",
                "       ;;;;;;';;;;;;;;;;;'`;;;;;, ",
                "      .;;;'    `;;;;;;;;'   `;;;;;. ",
                "     .;;'        `;;;;;'      `;;;; ",
                "     ;'           :`;;'         ;;' ",
                "     ;            : ;'    ,    ,'             . ",
                "      `           :'.:   .;;,.        .,;;;;;;' ",
                "                  ::::   ;;,;;;,     ;;;,;;;;' ",
                "                  ;;;;   `;;;,;;    .,';;;;' ",
                "                  ;;;;      `';; ,;;' ",
                "                ,;;;;;         .;',. ",
                "                  `;;;;       .;'  ';,. ",
                "                   `;;;.     .;'   ,;;,;;,. ",
                "                    ;;;;    .;'    `;;;;,;;; ",
                "                    ;;;;   .;'       `;;,;;' ",
                "                    `;;;,;;'           `;' ",
                "                     ;;;; ",
                "                     ;;;;. ",
                "                     `;;;;;,. ",
                "                      ;;;;' ",
                "                      ;;;; ",
                "                      ;;;;",
        };

        uint8_t count = (uint8_t)(sizeof(rose_ascii) / sizeof(rose_ascii[0]));

        framebuffer_clear();

        uint32_t max_len = 0;
        for(uint8_t i = 0; i < count; i++){
                uint32_t len = strlen((char*)rose_ascii[i]);
                if(len > max_len) max_len = len;
        }

        int32_t start_row = (int32_t)(FRAMEBUFFER_HEIGHT / 2) - (int32_t)(count / 2);
        if(start_row < 0) start_row = 0;
        int32_t start_col = (int32_t)(FRAMEBUFFER_WIDTH - max_len) / 2;
        if(start_col < 0) start_col = 0;

        for(uint8_t i = 0; i < count; i++){
                framebuffer_write_string((uint8_t)(start_row + i), (uint8_t)start_col, (char*)rose_ascii[i], 0xC, 0x0);
                delay_ticks(20000000); // ~0.2s per line (approximate)
        }

        delay_ticks(60000000); // brief pause after full banner
        framebuffer_clear();
        framebuffer_set_cursor(0,0);
}

void show_goodbye(void){
        static const char* bye[] = {
                "See you when i see you"
        };
        show_banner(bye, 1, 0xC, 0x0, 600000000);

        // Attempt to power off QEMU/Bochs if supported, then halt
        out16(0x604, 0x2000);
        out16(0xB004, 0x2000);
        out(0xF4, 0x00);

        __asm__ volatile("cli");
        while(1){
                __asm__ volatile("hlt");
        }
}
