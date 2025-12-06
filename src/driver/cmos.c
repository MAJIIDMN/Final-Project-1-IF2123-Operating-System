/* shoutout to "https://wiki.osdev.org/CMOS" for the driver implementation */

#include "../header/driver/cmos.h"

void out_byte(int port, int value){
        asm volatile ("outb %b0, %w1" : : "a" ((char)value), "d" ((unsigned short)port));
};

int in_byte(int port){
        int result;
        asm volatile ("inb %w1, %b0" : "=a" (result) : "d" ((unsigned short)port));
        return result;
};

enum {
        cmos_address = 0x70,
        cmos_data    = 0x71
};

int get_update_in_progress_flag() {
        out_byte(cmos_address, 0x0A);
        return (in_byte(cmos_data) & 0x80);
}

unsigned char get_RTC_register(int reg) {
        out_byte(cmos_address, reg);
        return in_byte(cmos_data);
}

void read_rtc(uint8_t* second_out, uint8_t* minute_out, uint8_t* hour_out, uint8_t* day_out, uint8_t* month_out, uint32_t* year_out) {
        
        unsigned char second = 0;
        unsigned char minute = 0;
        unsigned char hour = 0;
        unsigned char day = 0;
        unsigned char month = 0;
        unsigned int year = 0;
        
        unsigned char last_second;
        unsigned char last_minute;
        unsigned char last_hour;
        unsigned char last_day;
        unsigned char last_month;
        unsigned int last_year;
        unsigned char registerB;

        // Note: This uses the "read registers until you get the same values twice in a row" technique
        //       to avoid getting dodgy/inconsistent values due to RTC updates

        while (get_update_in_progress_flag());                // Make sure an update isn't in progress
        second = get_RTC_register(0x00);
        minute = get_RTC_register(0x02);
        hour = get_RTC_register(0x04);
        day = get_RTC_register(0x07);
        month = get_RTC_register(0x08);
        year = get_RTC_register(0x09);


        do {
                last_second = second;
                last_minute = minute;
                last_hour = hour;
                last_day = day;
                last_month = month;
                last_year = year;

                while (get_update_in_progress_flag());           // Make sure an update isn't in progress
                second = get_RTC_register(0x00);
                minute = get_RTC_register(0x02);
                hour = get_RTC_register(0x04);
                day = get_RTC_register(0x07);
                month = get_RTC_register(0x08);
                year = get_RTC_register(0x09);

        } while( (last_second != second) || (last_minute != minute) || (last_hour != hour) ||
                (last_day != day) || (last_month != month) || (last_year != year));

        registerB = get_RTC_register(0x0B);

        // Convert BCD to binary values if necessary

        if (!(registerB & 0x04)) {
                second = (second & 0x0F) + ((second / 16) * 10);
                minute = (minute & 0x0F) + ((minute / 16) * 10);
                hour = ( (hour & 0x0F) + (((hour & 0x70) / 16) * 10) ) | (hour & 0x80);
                day = (day & 0x0F) + ((day / 16) * 10);
                month = (month & 0x0F) + ((month / 16) * 10);
                year = (year & 0x0F) + ((year / 16) * 10);
        }

        // Convert 12 hour clock to 24 hour clock if necessary

        if (!(registerB & 0x02) && (hour & 0x80)) {
                hour = ((hour & 0x7F) + 12) % 24;
        }

        // Calculate the full (4-digit) year
        year += (CURRENT_YEAR / 100) * 100;
        if(year < CURRENT_YEAR) year += 100;

        *second_out = second;
        *minute_out = minute;
        *hour_out = hour;
        *day_out = day;
        *month_out = month;
        *year_out = year;
}