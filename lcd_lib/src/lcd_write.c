#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>
#include <i2c_lib.h>

#include "lcd_masks.h"
#include "lcd_lib.h"
#include "lcd_internal.h"
#include "lcd_error.h"
#include "lcd_common.h"

#define LCD_SECOND_LINE_ADDR 0x40

/**
 * @brief Escreve uma string terminada em '\0' no LCD.
 *
 * Envia os caracteres da string sequencialmente, propagando imediatamente
 * qualquer erro retornado pela escrita de caractere. Quando encontra '\n',
 * move o cursor para o início da segunda linha.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param str String terminada em '\0' que será escrita no LCD.
 *
 * @return LCD_OK se todos os caracteres foram enviados.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @pre str deve apontar para uma string válida terminada em '\0'.
 */
LCDResult lcd_write(const I2cHandle *handle, uint8_t addr, char *str) {
    const char *pointer = str;
    while(*pointer != '\0') {
        if (*pointer == '\n') {
            LCD_TRY(lcd_addr_ddram(handle, addr, LCD_SECOND_LINE_ADDR));
            pointer++;
            continue;
        }

        LCD_TRY(lcd_write_char(handle, addr, *pointer++));
    }
    return LCD_OK;
}

/**
 * @brief Escreve um caractere no LCD em modo de 4 bits.
 *
 * Divide byte em nibble alto e nibble baixo. Cada nibble é enviado ao expansor
 * I2C e confirmado com um pulso no pino EN.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param character Caractere que será enviado ao controlador do LCD.
 *
 * @return LCD_OK se os dois nibbles foram enviados.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_write_char(const I2cHandle *handle, uint8_t addr, char character) {
    LCD_TRY(lcd_write_nibble(handle, addr, character >> 4));
    LCD_TRY(lcd_write_nibble(handle, addr, character & 0x0F));

    return LCD_OK_VOID();
}

/**
 * @brief Envia um nibble ao LCD.
 *
 * Coloca os 4 bits do nibble nas linhas D4-D7 do expansor I2C e chama a rotina
 * que gera o pulso de enable.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param nibble Valor de 4 bits que será enviado.
 *
 * @return LCD_OK se o nibble foi enviado.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_write_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble) {
    uint8_t msg;
    if (addr != LCD_ADDR_0 && addr != LCD_ADDR_1) {
        return LCD_ERROR(LCD_ERROR_INVALID_ADDRESS);
    }

    msg = ((nibble & 0x0F) << 4) | RS | BACKLIGHT;

    return lcd_pulse_enable(handle, addr, msg);
}
