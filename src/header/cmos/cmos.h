#ifndef _CMOS_H
#define _CMOS_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief CMOS register selector (0x70) and data (0x71) ports.
 */
#define CMOS_ADDRESS 0x70
#define CMOS_DATA    0x71

/**
 * @brief CMOS RTC register indices used by the driver.
 */
#define CMOS_REG_SECOND   0x00
#define CMOS_REG_MINUTE   0x02
#define CMOS_REG_HOUR     0x04
#define CMOS_REG_DAY      0x07
#define CMOS_REG_MONTH    0x08
#define CMOS_REG_YEAR     0x09
#define CMOS_REG_STATUS_A 0x0A
#define CMOS_REG_STATUS_B 0x0B

/**
 * @brief Bit flag indicating that an RTC update is in progress (status A).
 */
#define CMOS_STATUS_A_UPDATE_IN_PROGRESS 0x80


/**
 * @brief Calendar timestamp returned by the CMOS RTC.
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
 * @brief Read a raw CMOS register via ports 0x70/0x71.
 *
 * @param reg RTC register index (CMOS_REG_*).
 * @return 8-bit value currently stored in the register.
 */
uint8_t cmos_read(uint8_t reg);

/**
 * @brief Check whether the CMOS update-in-progress flag is set.
 *
 * @return true while the RTC is mutating its registers.
 */
bool cmos_is_updating(void);

/**
 * @brief Convert a BCD-encoded value into a binary integer.
 *
 * @param bcd Binary-coded decimal value from the RTC.
 * @return Converted binary representation.
 */
uint8_t bcd_to_binary(uint8_t bcd);

/**
 * @brief Sample the RTC registers and fill a `struct Time` with the result.
 *
 * @param time Destination structure that receives the timestamp (binary).
 */
void read_rtc(struct Time *time);

#endif
