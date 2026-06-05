#include "lcd_lib.h"
#include "lcd_masks.h"
#include "lcd_common.h"
#include "lcd_internal.h"
#include "lcd_error.h"

LCDResult lcd_read_nibble(const I2cHandle *handle, uint8_t addr, uint8_t *nibble);


/**
 * @brief Lê um byte do LCD em modo de 4 bits.
 *
 * Executa duas leituras de nibble, interpreta a primeira como nibble alto e a
 * segunda como nibble baixo, e escreve o byte resultante em byte.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param byte Ponteiro onde o byte lido será escrito.
 *
 * @return LCD_OK se o byte foi lido com sucesso.
 * @return LCD_ERROR_NULL_POINTER se byte for NULL.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_read_byte(const I2cHandle *handle, uint8_t addr, uint8_t *byte) {
    uint8_t high;
    uint8_t low;

    if (byte == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    LCD_TRY(lcd_read_nibble(handle, addr, &high));
    LCD_TRY(lcd_read_nibble(handle, addr, &low));

    *byte = (uint8_t)((high << 4) | low);

    return LCD_OK;
}

/**
 * @brief Lê um nibble do LCD.
 *
 * Sinaliza leitura no barramento do LCD, eleva EN, lê os bits D4-D7 via
 * expansor I2C e então baixa EN novamente.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param nibble Ponteiro onde serão escritos os 4 bits lidos.
 *
 * @return LCD_OK se o nibble foi lido.
 * @return LCD_ERROR_NULL_POINTER se nibble for NULL.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_read_nibble(const I2cHandle *handle, uint8_t addr, uint8_t *nibble) {
    return lcd_read_nibble_with_flags(handle, addr, RS, nibble);
}
