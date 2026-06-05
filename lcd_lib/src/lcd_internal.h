#ifndef LCD_INTERNAL_H
#define LCD_INTERNAL_H

/**
 * @brief Endereço I2C típico de módulos LCD com expansor PCF8574.
 */
#define LCD_ADDR_0 0x27

/**
 * @brief Endereço I2C alternativo típico de módulos LCD com expansor PCF8574A.
 */
#define LCD_ADDR_1 0x3F

/**
 * @brief Macro auxiliar para retornar sucesso em funções que retornam LCDResult.
 *
 * Mantém simetria com macros de erro e deixa explícito que a operação terminou
 * com LCD_OK.
 *
 * @return LCD_OK.
 */
#define LCD_OK_VOID() LCD_OK

/**
 * @brief Macro auxiliar para devolver um resultado LCD já calculado.
 *
 * @param e Valor do tipo LCDResult que deve ser propagado.
 *
 * @return O próprio valor e.
 */
#define LCD_ERROR(e)  (e)

/**
 * @brief Executa uma expressão que retorna LCDResult e propaga erro.
 *
 * Use em funções que também retornam LCDResult. Se expr retornar algo diferente
 * de LCD_OK, a função atual retorna esse mesmo erro imediatamente.
 *
 * @param expr Expressão ou chamada de função que retorna LCDResult.
 */
#define LCD_TRY(expr)                  \
    do {                               \
        LCDResult _result = (expr);    \
        if (_result != LCD_OK) {       \
            return _result;            \
        }                              \
    } while (0)

#endif
