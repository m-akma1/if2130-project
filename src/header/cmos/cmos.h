#ifndef _CMOS_H
#define _CMOS_H

#include <stdint.h>
#include <stdbool.h>
#define CMOS_ADDRESS 0x70
#define CMOS_DATA    0x71

#define CMOS_REG_SECOND   0x00
#define CMOS_REG_MINUTE   0x02
#define CMOS_REG_HOUR     0x04
#define CMOS_REG_DAY      0x07
#define CMOS_REG_MONTH    0x08
#define CMOS_REG_YEAR     0x09
#define CMOS_REG_STATUS_A 0x0A
#define CMOS_REG_STATUS_B 0x0B

#define CMOS_STATUS_A_UPDATE_IN_PROGRESS 0x80


struct Time {
    uint32_t second;
    uint32_t minute;
    uint32_t hour;
    uint32_t day;
    uint32_t month;
    uint32_t year;
};
//read the register
uint8_t cmos_read(uint8_t reg);

//check if cmos is updating
bool cmos_is_updating(void);

//convert the format into binary number
uint8_t bcd_to_binary(uint8_t bcd);

//call this to read current time.
void read_rtc(struct Time *time);

#endif
