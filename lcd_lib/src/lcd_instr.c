#include "lcd_masks.h"
#include "lcd_common.h"
#include "lcd_lib.h"
#include "lcd_error.h"
#include "lcd_internal.h"

#define LCD_CLEAR_HOME_DELAY_US 2000

static LCDResult lcd_send_instr(const I2cHandle *handle, uint8_t addr, uint8_t instr);
static inline LCDResult lcd_send_instr_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble);


LCDResult lcd_clear_display(const I2cHandle *handle, uint8_t addr) {
    const uint8_t instr = CLEAR;

    LCD_TRY(lcd_send_instr(handle, addr, instr));
    lcd_delay_us(LCD_CLEAR_HOME_DELAY_US);

    return LCD_OK;
}

LCDResult lcd_return_home(const I2cHandle *handle, uint8_t addr) {
    const uint8_t instr = RETURN_HOME;

    LCD_TRY(lcd_send_instr(handle, addr, instr));
    lcd_delay_us(LCD_CLEAR_HOME_DELAY_US);

    return LCD_OK;
}

LCDResult lcd_configure_display(
    const I2cHandle *handle,
    uint8_t addr,
    DisplayConfig *display_config
) {
    if (display_config == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    const uint8_t instr = CONFIGURE_DISPLAY | display_config->display | display_config->cursor | display_config->blinking;

    LCD_TRY(lcd_send_instr(handle, addr, instr));

    return LCD_OK;
}

LCDResult lcd_configure_interface(
    const I2cHandle *handle,
    uint8_t addr,
    InterfaceConfig *interface_config
) {
    if (interface_config == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    const uint8_t instr = CONFIGURE_INTERFACE | interface_config->mode | interface_config->line_mode | interface_config->font;

    LCD_TRY(lcd_send_instr(handle, addr, instr));

    return LCD_OK;
}

LCDResult lcd_addr_cgram(const I2cHandle *handle, uint8_t addr, uint8_t cgram_addr) {
    const uint8_t instr = ADDR_CGRAM | (cgram_addr & 0x3F);

    LCD_TRY(lcd_send_instr(handle, addr, instr));

    return LCD_OK;
}

LCDResult lcd_addr_ddram(const I2cHandle *handle, uint8_t addr, uint8_t ddram_addr) {
    const uint8_t instr = ADDR_DDRAM | (ddram_addr & 0x7F);
    
    LCD_TRY(lcd_send_instr(handle, addr, instr));

    return LCD_OK;
}

LCDResult lcd_read_busy_flag(const I2cHandle *handle, uint8_t addr, uint8_t *lcd_addr) {
    uint8_t high;
    uint8_t low;

    if (lcd_addr == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    LCD_TRY(lcd_read_nibble_with_flags(handle, addr, ~RS, &high));
    LCD_TRY(lcd_read_nibble_with_flags(handle, addr, ~RS, &low));

    if (high & BUSY_FLAG) {
        *lcd_addr = (uint8_t)(((high & ~BUSY_FLAG) << 4) | low);
        return LCD_BUSY;
    }
    *lcd_addr = (uint8_t)((high << 4) | low);
    return LCD_OK;
}

static LCDResult lcd_send_instr(const I2cHandle *handle, uint8_t addr, const uint8_t instr) {
    if (addr != LCD_ADDR_0 && addr != LCD_ADDR_1) {
        return LCD_ERROR(LCD_ERROR_INVALID_ADDRESS);
    }

    LCD_TRY(lcd_send_instr_nibble(handle, addr, (instr >> 4)));
    LCD_TRY(lcd_send_instr_nibble(handle, addr, (instr & 0x0F)));

    return LCD_OK;
}

static inline LCDResult lcd_send_instr_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble) {
    uint8_t msg = ((nibble & 0x0F) << 4) | BACKLIGHT;
    return lcd_pulse_enable(handle, addr, msg);
}
