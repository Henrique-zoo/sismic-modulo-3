#include <msp430.h>
#include <i2c_lib.h>

#include "lcd_lib.h"
#include "lcd_masks.h"
#include "lcd_common.h"
#include "lcd_internal.h"

#define LCD_POWER_ON_DELAY_US 50000
#define LCD_INIT_FIRST_STEP_DELAY_US 5000
#define LCD_INIT_NEXT_STEP_DELAY_US 150

static LCDResult lcd_init_raw_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble);
static LCDResult lcd_init_instr(const I2cHandle *handle, uint8_t addr, uint8_t instr);

/**
 * @brief Inicializa o LCD em modo de 4 bits.
 *
 * Envia a sequência especial de nibbles necessária para colocar o controlador
 * em modo de 4 bits. Em seguida, configura a interface, desliga o display
 * durante a limpeza, limpa o conteúdo, define o modo de entrada e liga o
 * display sem cursor e sem piscagem.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 *
 * @return LCD_OK se a inicialização foi concluída.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for suportado.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @pre handle deve apontar para uma instância I2C já inicializada.
 * @note Controladores compatíveis com HD44780 exigem tempos mínimos após
 * energização e após instruções como CLEAR. Se necessário, aguarde antes de
 * chamar esta função ou antes da próxima escrita.
 */
LCDResult lcd_init(const I2cHandle *handle, uint8_t addr) {
    if (addr != LCD_ADDR_0 && addr != LCD_ADDR_1) {
        return LCD_ERROR_INVALID_ADDRESS;
    }

    lcd_delay_us(LCD_POWER_ON_DELAY_US);

    LCD_TRY(lcd_init_raw_nibble(handle, addr, 0x03));
    lcd_delay_us(LCD_INIT_FIRST_STEP_DELAY_US);

    LCD_TRY(lcd_init_raw_nibble(handle, addr, 0x03));
    lcd_delay_us(LCD_INIT_NEXT_STEP_DELAY_US);

    LCD_TRY(lcd_init_raw_nibble(handle, addr, 0x03));
    lcd_delay_us(LCD_INIT_NEXT_STEP_DELAY_US);

    LCD_TRY(lcd_init_raw_nibble(handle, addr, 0x02));
    lcd_delay_us(LCD_INIT_NEXT_STEP_DELAY_US);

    LCD_TRY(lcd_configure_interface(handle, addr, &(InterfaceConfig) {
        .mode = MODE_4_BITS,
        .line_mode = TWO_LINES,
        .font = FONT_5x8,
    }));

    LCD_TRY(lcd_configure_display(handle, addr, &(DisplayConfig) {
        .display = DISPLAY_OFF,
        .cursor = CURSOR_OFF,
        .blinking = BLINKING_OFF,
    }));

    LCD_TRY(lcd_clear_display(handle, addr));

    LCD_TRY(lcd_init_instr(handle, addr, 0x06));
    
    LCD_TRY(lcd_configure_display(handle, addr, &(DisplayConfig) {
        .display = DISPLAY_ON,
        .cursor = CURSOR_OFF,
        .blinking = BLINKING_OFF,
    }));

    return LCD_OK;
}

static LCDResult lcd_init_raw_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble) {
    uint8_t msg = ((nibble & 0x0F) << 4) | BACKLIGHT;
    return lcd_pulse_enable(handle, addr, msg);
}

static LCDResult lcd_init_instr(const I2cHandle *handle, uint8_t addr, uint8_t instr) {
    LCD_TRY(lcd_init_raw_nibble(handle, addr, instr >> 4));
    LCD_TRY(lcd_init_raw_nibble(handle, addr, instr & 0x0F));
    return LCD_OK;
}
