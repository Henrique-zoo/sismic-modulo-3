#include <msp430.h>
#include <stdint.h>
#include <i2c_lib.h>
#include <lcd_lib.h>
#include <stdbool.h>

void main(void) {
    WDTCTL = WDTPW | WDTHOLD;
    
    I2cHandle handle;
    I2cConfig config;
    uint8_t addr, lcd_addr;
    I2cResult i2c_result;
    LCDResult lcd_result;

    config = (I2cConfig) {
        .module_conf = (I2cModuleConfig) {
            .kind = I2C_MODULE_B0
        },
        .role = (I2cRole) {
            .kind = I2C_MASTER,
            .data = (I2cRoleData) {
                .master = {
                    .clock = I2C_CLK_SMCLK,
                    .clock_div = 10,
                    .slave_addressing = I2C_ADDRESSING_7BIT,
                }
            }
        },
        .transfer_mode = I2C_TRANSFER_POLLING,
        .timeout = I2C_TIMEOUT_SOFTWARE_CONFIG(20),
        .use_internal_resistor = false,
    };

    i2c_result = i2c_init(&handle, &config);
    if (i2c_result != I2C_OK) return;

    lcd_result = lcd_get_address(&handle, &addr);
    if (lcd_result != LCD_OK) return;
    
    lcd_result = lcd_init(&handle, addr);
    if (lcd_result != LCD_OK) return;

    while (lcd_read_busy_flag(&handle, addr, &lcd_addr) != LCD_OK);

    lcd_result = lcd_configure_display(
        &handle,
        addr,
        &(DisplayConfig) {
            .display = DISPLAY_ON,
            .cursor = CURSOR_ON,
            .blinking = BLINKING_ON,
        }
    );
    if (lcd_result != LCD_OK) return;

    lcd_write_char(&handle, addr, 'A');

    while (true) {
        __no_operation();
    }
}
