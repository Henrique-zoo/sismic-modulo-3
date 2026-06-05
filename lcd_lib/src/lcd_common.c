#include "lcd_lib.h"
#include "lcd_masks.h"
#include "lcd_common.h"
#include "lcd_error.h"
#include "lcd_internal.h"

#include <i2c_lib.h>

#define LCD_POST_ENABLE_DELAY_US 50

static inline LCDResult write_nibble_with_enable_low(const I2cHandle *handle, uint8_t addr, uint8_t msg);
static inline LCDResult write_nibble_with_enable_high(const I2cHandle *handle, uint8_t addr, uint8_t msg);
static inline LCDResult read_nibble(const I2cHandle *handle, uint8_t addr, uint8_t *nibble);


/**
 * @brief Gera o pulso de enable para capturar um nibble.
 *
 * Escreve a mesma palavra no expansor com EN baixo, depois alto, depois baixo
 * novamente. Esse ciclo faz o controlador do LCD capturar D4-D7.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param msg Valor já posicionado nas linhas do expansor.
 *
 * @return LCD_OK se as três escritas I2C foram concluídas.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_pulse_enable(const I2cHandle *handle, uint8_t addr, uint8_t msg) {
    LCD_TRY(write_nibble_with_enable_low(handle, addr, msg));
    LCD_TRY(write_nibble_with_enable_high(handle, addr, msg));
    LCD_TRY(write_nibble_with_enable_low(handle, addr, msg));
    lcd_delay_us(LCD_POST_ENABLE_DELAY_US);

    return LCD_OK_VOID();
}

/**
 * @brief Lê um nibble usando os flags de controle informados.
 *
 * Prepara o expansor para leitura mantendo RW em 1 e D4-D7 em 1. No PCF8574,
 * escrever 1 nos pinos de dados deixa as linhas livres para o LCD dirigir o
 * valor durante EN alto.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param flags Flags de controle adicionais, como RS para leitura de dados.
 * @param nibble Ponteiro onde serão escritos os 4 bits lidos.
 *
 * @return LCD_OK se o nibble foi lido.
 * @return LCD_ERROR_NULL_POINTER se nibble for NULL.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_read_nibble_with_flags(const I2cHandle *handle, uint8_t addr, uint8_t flags, uint8_t *nibble) {
    if (addr != LCD_ADDR_0 && addr != LCD_ADDR_1) {
        return LCD_ERROR_INVALID_ADDRESS;
    }

    if (nibble == NULL) {
        return LCD_ERROR_NULL_POINTER;
    }

    const uint8_t msg = (flags & RS) | RW | BACKLIGHT | D4 | D5 | D6 | D7;

    LCD_TRY(write_nibble_with_enable_low(handle, addr, msg));
    LCD_TRY(write_nibble_with_enable_high(handle, addr, msg));

    LCDResult result = read_nibble(handle, addr, nibble);

    LCD_TRY(write_nibble_with_enable_low(handle, addr, msg));

    return result;
}

/**
 * @brief Aguarda aproximadamente a quantidade informada de microssegundos.
 *
 * A biblioteca I2C assume SMCLK/MCLK em torno de 1 MHz no MSP430F5529 padrão,
 * então um ciclo por microssegundo é uma aproximação suficiente para os tempos
 * mínimos do HD44780. Se o clock principal for aumentado, ajuste este helper.
 *
 * @param us Tempo aproximado de espera em microssegundos.
 */
void lcd_delay_us(uint16_t us) {
    while (us-- > 0) {
        __delay_cycles(1);
    }
}

/**
 * @brief Escreve um valor no expansor I2C com EN em nível baixo.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param msg Valor que será escrito no expansor.
 *
 * @return LCD_OK se o envio I2C foi concluído.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
static inline LCDResult write_nibble_with_enable_low(const I2cHandle *handle, uint8_t addr, uint8_t msg) {
    msg &= ~EN;

    I2cResult result = i2c_send(handle, addr, msg);
    return convert_to_lcd_result(result);
}

/**
 * @brief Escreve um valor no expansor I2C com EN em nível alto.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param msg Valor que será escrito no expansor.
 *
 * @return LCD_OK se o envio I2C foi concluído.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
static inline LCDResult write_nibble_with_enable_high(const I2cHandle *handle, uint8_t addr, uint8_t msg) {
    msg |= EN;

    I2cResult result = i2c_send(handle, addr, msg);
    return convert_to_lcd_result(result);
}

/**
 * @brief Lê o expansor I2C e extrai os bits de dados do LCD.
 *
 * A função lê um byte do expansor e desloca os bits D4-D7 para os 4 bits menos
 * significativos de nibble.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param nibble Ponteiro onde o nibble extraído será escrito.
 *
 * @return LCD_OK se a leitura I2C foi concluída e nibble foi preenchido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
static inline LCDResult read_nibble(const I2cHandle *handle, uint8_t addr, uint8_t *nibble) {
    uint8_t byte;
    I2cResult result = i2c_read(handle, addr, &byte, sizeof(byte));

    if (result != I2C_OK) {
        return convert_to_lcd_result(result);
    }

    *nibble = (byte >> 4) & 0x0F;

    return LCD_OK;
}
