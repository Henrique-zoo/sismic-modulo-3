#ifndef LCD_COMMON_H
#define LCD_COMMON_H

#include <stdint.h>

#include "lcd_lib.h"

LCDResult lcd_pulse_enable(const I2cHandle *handle, uint8_t addr, uint8_t msg);
LCDResult lcd_read_nibble_with_flags(const I2cHandle *handle, uint8_t addr, uint8_t flags, uint8_t *nibble);
void lcd_delay_us(uint16_t us);

#endif
