#ifndef I2C_INTERNAL_H
#define I2C_INTERNAL_H

#include "i2c_lib.h"

/**
 * @brief Executa uma expressão que retorna I2cResult e propaga erro.
 *
 * Use em funções que também retornam I2cResult. Se expr retornar algo diferente
 * de I2C_OK, a função atual retorna esse mesmo erro imediatamente.
 *
 * @param expr Expressão ou chamada de função que retorna I2cResult.
 */
#define I2C_TRY(expr)               \
    do {                            \
        I2cResult _result = (expr); \
        if (_result != I2C_OK) {    \
            return _result;         \
        }                           \
    } while (0)

#endif
