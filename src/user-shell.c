#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    __asm__ volatile("mov %0, %%ebx" : /* <Empty> */ : "r"(ebx));
    __asm__ volatile("mov %0, %%ecx" : /* <Empty> */ : "r"(ecx));
    __asm__ volatile("mov %0, %%edx" : /* <Empty> */ : "r"(edx));
    __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(eax));
    __asm__ volatile("int $0x30");
}

void clear_screen(void){
    syscall(8, 0, 0, 0);
}

void move_cursor(uint8_t row, uint8_t col){
    syscall(9, (uint32_t) row, (uint32_t) col, 0);
}

void puts(char* str, uint32_t len, uint8_t color) {
    syscall(6, (uint32_t)str, len, (uint32_t)color);
}

int main(void) {
    __asm__ volatile ("int $0x30");
    clear_screen();
    move_cursor(5,5);
    puts("Hello, User Mode!", 16, 0xF);
    syscall(5, (uint32_t) 'A', (uint32_t)0xF, 0);
    char c;
    syscall(4, (uint32_t)&c, 0, 0);
    __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(0xDEADBEEF));
    while(true){

    }
    return 0;
}
