#ifndef LCD_ERROR_H
#define LCD_ERROR_H

#include <i2c_lib.h>
#include "lcd_lib.h"

/**
 * @brief Converte um erro da i2c_lib para a enumeração da lcd_lib.
 *
 * Centraliza a tradução dos erros de baixo nível para os erros expostos pela
 * API do LCD.
 *
 * @param result Resultado retornado por uma função da i2c_lib.
 *
 * @return LCD_OK quando result for I2C_OK.
 * @return LCD_ERROR_INVALID_ADDRESS para endereço I2C inválido.
 * @return LCD_ERROR_CONNECTION_TIMEOUT para timeout da camada I2C.
 * @return LCD_ERROR_NACK para NACK no barramento.
 * @return LCD_ERROR_NULL_POINTER para ponteiros nulos detectados pela i2c_lib.
 * @return LCD_ERROR_UNEXPECTED para qualquer outro erro I2C.
 */
static inline LCDResult convert_to_lcd_result(I2cResult result) {
    switch (result) {
    case I2C_OK:
        return LCD_OK;

    case I2C_ERROR_INVALID_ADDRESS:
        return LCD_ERROR_INVALID_ADDRESS;

    case I2C_ERROR_TIMEOUT:
        return LCD_ERROR_CONNECTION_TIMEOUT;

    case I2C_ERROR_NACK:
        return LCD_ERROR_NACK;

    case I2C_ERROR_NULL_POINTER:
        return LCD_ERROR_NULL_POINTER;

    default:
        return LCD_ERROR_UNEXPECTED;
    }
}

#endif
