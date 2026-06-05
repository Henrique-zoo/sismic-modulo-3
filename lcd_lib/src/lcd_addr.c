#include <i2c_lib.h>

#include "lcd_lib.h"
#include "lcd_internal.h"
#include "lcd_error.h"

/**
 * @brief Procura um módulo LCD em endereços I2C conhecidos.
 *
 * Faz scan do barramento usando i2c_scan() e procura os endereços LCD
 * suportados pela biblioteca. O primeiro endereço encontrado é escrito em addr.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Ponteiro onde o endereço encontrado será escrito.
 *
 * @return LCD_OK se um LCD foi encontrado e addr foi preenchido.
 * @return LCD_ERROR_NULL_POINTER se addr for NULL.
 * @return LCD_NOT_FOUND se nenhum endereço conhecido respondeu.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_get_address(const I2cHandle *handle, uint8_t *addr) {
    I2cSlaveList list = {
        .count = 0,
    };

    if (addr == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    I2cResult result = i2c_scan(handle, &list);

    if (result != I2C_OK) {
        return convert_to_lcd_result(result);
    }

    const uint8_t *addrs = list.addrs;
    uint8_t count = list.count;

    for (uint8_t i = count; i > 0; i--) {
        uint8_t candidate = addrs[i - 1u];

        if (candidate == LCD_ADDR_0 || candidate == LCD_ADDR_1) {
            *addr = candidate;
            return LCD_OK;
        }
    }

    return LCD_NOT_FOUND;
}
