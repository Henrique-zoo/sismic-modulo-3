#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>
#include <i2c_lib.h>
#include <lcd_lib.h>

/*
 * Faz parte da lib que eu fiz
 * Testa a escrita de uma string no LCD, incluindo quebra de linha.
*/
int main(void) {
    uint8_t addr;
    WDTCTL = WDTPW | WDTHOLD;

    I2cHandle handle;

    I2cConfig config = I2C_DEFAULT_MASTER_CONFIG();
    config.use_internal_resistor = true;

    I2cResult result = i2c_init(&handle, &config);
    if (result != I2C_OK) return -1;

    LCDResult lcd_result = get_lcd_address(&handle, &addr);
    if (lcd_result != LCD_OK) return -1;

    lcd_result = lcd_init(&handle, addr);
    if (lcd_result != LCD_OK) return -1;

    lcd_result = lcd_clear_display(&handle, addr);
    if (lcd_result != LCD_OK) return -1;
    __delay_cycles(2000);

    lcd_result = lcd_addr_ddram(&handle, addr, 0x00);
    if (lcd_result != LCD_OK) return -1;

    lcd_result = lcd_write(&handle, addr, "Linha 1\nLinha 2");
    if (lcd_result != LCD_OK) return -1;

    while (true) {
        __no_operation();
    }
}
