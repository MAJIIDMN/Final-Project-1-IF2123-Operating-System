#include "../header/driver/cmos.h"
#include "../header/stdlib/string.h"
#include "../header/clock/clock.h"

void syscall_clock(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx)
{
        __asm__ volatile("mov %0, %%ebx" : /* <Empty> */ : "r"(ebx));
        __asm__ volatile("mov %0, %%ecx" : /* <Empty> */ : "r"(ecx));
        __asm__ volatile("mov %0, %%edx" : /* <Empty> */ : "r"(edx));
        __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(eax));
        // Note : gcc usually use %eax as intermediate register,
        //        so it need to be the last one to mov
        __asm__ volatile("int $0x30");
}

// easy implement, 
void delay(int ms){
        for(volatile int i = 0; i < (ms * ITERATIONS_PER_MS); i++){
                // do nothing
        }
}

int main(void){
        
        uint32_t year;
        uint8_t month;
        uint8_t day;
        uint8_t hour;
        uint8_t minute;
        uint8_t second;

        while(1){
                read_rtc(&second,&minute,&hour,&day,&month,&year);

                // Convert to UTC + 7
                int hour_tens = (hour + 7) / 10;
                int hour_ones = (hour + 7) % 10;
                
                char hour_tens_char = hour_tens + '0';
                char hour_ones_char = hour_ones + '0';

                int minute_tens = minute / 10;
                int minute_ones = minute % 10;

                char minute_tens_char = minute_tens + '0';
                char minute_ones_char = minute_ones + '0';

                int second_tens = second / 10;
                int second_ones = second % 10;

                char second_tens_char = second_tens + '0';
                char second_ones_char = second_ones + '0';
                
                int day_tens = day / 10;
                int day_ones = day % 10;

                char day_tens_char = day_tens + '0';
                char day_ones_cahr = day_ones + '0';

                int month_tens = month / 10;
                int month_ones = month % 10;

                char month_tens_char = month_tens + '0';
                char month_ones_char = month_ones + '0';

                int year_thousands = year / 1000;
                int year_hundreds = (year % 1000) / 100;
                int year_tens = (year % 100) / 10;
                int year_ones = year % 10;

                char year_thousands_char = year_thousands + '0';
                char year_hundreds_char = year_hundreds + '0';
                char year_tens_char = year_tens + '0';
                char year_ones_char = year_ones + '0';
                
                // HH:MM:SS DD-MM-YYYY
                char time[20];

                time[0] = hour_tens_char;
                time[1] = hour_ones_char;
                time[2] = ':';
                time[3] = minute_tens_char;
                time[4] = minute_ones_char;
                time[5] = ':';
                time[6] = second_tens_char;
                time[7] = second_ones_char;
                time[8] = ' ';
                time[9] = day_tens_char;
                time[10] = day_ones_cahr;
                time[11] = '-';
                time[12] = month_tens_char;
                time[13] = month_ones_char;
                time[14] = '-';
                time[15] = year_thousands_char;
                time[16] = year_hundreds_char;
                time[17] = year_tens_char;
                time[18] = year_ones_char;
                time[19] = '\0';

                syscall_clock(PRINT_TIME,(uint32_t)time,0x0,0x0);
                
                // hopefully this delays for 1 second
                delay(1000);
        }

        return 0;

}


