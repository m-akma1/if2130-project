#include "header/cmos/cmos.h"
#include "header/cpu/portio.h"


uint8_t cmos_read(uint8_t reg) {
      out(CMOS_ADDRESS, reg | 0x80);
      return in(CMOS_DATA);
}

//check for cmos update
bool cmos_is_updating(void) {
      return (cmos_read(CMOS_REG_STATUS_A) & CMOS_STATUS_A_UPDATE_IN_PROGRESS) != 0;
}

//turn binary code decimal to normal binary
uint8_t bcd_to_binary(uint8_t bcd) {
      return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

void read_rtc(struct Time *time) {
      uint8_t last_second, last_minute, last_hour;
      uint8_t last_day, last_month, last_year;
      
      // Wait until CMOS is not updating
      while (cmos_is_updating());
      
      // Read time and date values
      // make sure read doesnt happen while update happening
      do {
            last_second = cmos_read(CMOS_REG_SECOND);
            last_minute = cmos_read(CMOS_REG_MINUTE);
            last_hour = cmos_read(CMOS_REG_HOUR);
            last_day = cmos_read(CMOS_REG_DAY);
            last_month = cmos_read(CMOS_REG_MONTH);
            last_year = cmos_read(CMOS_REG_YEAR);
            
            while (cmos_is_updating());
            
            time->second = cmos_read(CMOS_REG_SECOND);
            time->minute = cmos_read(CMOS_REG_MINUTE);
            time->hour = cmos_read(CMOS_REG_HOUR);
            time->day = cmos_read(CMOS_REG_DAY);
            time->month = cmos_read(CMOS_REG_MONTH);
            time->year = cmos_read(CMOS_REG_YEAR);        
      } while ((last_second != time->second) || (last_minute != time->minute) || (last_hour != time->hour) || (last_day != time->day) || (last_month != time->month) || (last_year != time->year));
            
      uint8_t is_pm = 0;
      if ((time->hour & 0x80)) {
            is_pm = 1;
      }
      time->second = bcd_to_binary(time->second);
      time->minute = bcd_to_binary(time->minute);
      time->hour = bcd_to_binary(time->hour & 0x7F);
      time->day = bcd_to_binary(time->day);
      time->month = bcd_to_binary(time->month);
      time->year = bcd_to_binary(time->year);

      // Convert 12-hour to 24-hour 
      if (is_pm) {
            time->hour = (time->hour + 12) % 24;
      }
      //turn to wib (online im fine but irl i am an indonesian T-T)
      time->hour= (time->hour + 7) % 24;
    
      //we live in 21st century
      time->year += 2000;
}
