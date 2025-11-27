/* shoutout to "https://wiki.osdev.org/CMOS" for the driver implementation */

#ifndef CMOS_H_
#define CMOS_H_

#include "../stdlib/stdtype.h"

extern struct TimeCRT time;

#define CURRENT_YEAR        2025                            // Change this each year!

void out_byte(int port, int value);
int in_byte(int port);
int get_update_in_progress_flag();
unsigned char get_RTC_register(int reg);

// UTC + 0 time
void read_rtc(uint8_t* second_out, uint8_t* minute_out, uint8_t* hour_out, uint8_t* day_out, uint8_t* month_out, uint32_t* year_out);

#endif