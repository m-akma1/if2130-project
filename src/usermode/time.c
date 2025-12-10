#include <stdint.h>
#include <stdbool.h>
#include "syscall.h"
#include "../header/stdlib/string.h"
#include "stdio.h"
/**
 * @brief Calendar timestamp mirrored from the kernel's CMOS structure.
 */
struct Time {
    uint32_t second;
    uint32_t minute;
    uint32_t hour;
    uint32_t day;
    uint32_t month;
    uint32_t year;
};

/**
 * @brief Continuously render the RTC reading at a fixed screen location.
 */
int main(void){
    uint32_t row=24;
    uint32_t col=60;
    struct FBAttribute p={
        .color=0x7b,
        .len=19,
        .Atcursor=0
    };

    struct Time current_time = {

    };

    while(true){
        // reset time
        memset(&current_time, 0x0, sizeof(struct Time));
        syscall(14, (uint32_t) &current_time, 0, 0);

        char buf[19];
        buf[0] = '0' + (current_time.day / 10);
        buf[1] = '0' + (current_time.day % 10);
        buf[2] = '/';        
        buf[3] = '0' + (current_time.month / 10);
        buf[4] = '0' + (current_time.month % 10);
        buf[5] = '/';        
        buf[6] = '0' + (current_time.year / 1000);
        buf[7] = '0' + ((current_time.year / 100) % 10);
        buf[8] = '0' + ((current_time.year / 10) % 10);
        buf[9] = '0' + (current_time.year % 10);
        buf[10] = ' ';        
        buf[11] = '0' + (current_time.hour / 10);
        buf[12] = '0' + (current_time.hour % 10);
        buf[13] = ':';
        buf[14] = '0' + (current_time.minute / 10);
        buf[15] = '0' + (current_time.minute % 10);
        buf[16] = ':';        
        buf[17] = '0' + (current_time.second / 10);
        buf[18] = '0' + (current_time.second % 10);
        
        uint16_t pos = row*80+col;
        syscall(6, (uint32_t) buf, (uint32_t) &p, (uint32_t) pos);

        col = 24;
        row = 60;
    }
    return 0;
}