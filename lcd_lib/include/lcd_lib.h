#ifndef LCD_LIB_H
#define LCD_LIB_H

#include <stdint.h>
#include <stdbool.h>
#include <i2c_lib.h>

/**
 * @brief Resultado padronizado das operações da lcd_lib.
 *
 * A biblioteca de LCD traduz erros da camada I2C para um conjunto menor de
 * estados relevantes para o caller. Dados lidos, como endereço, byte ou nibble,
 * são escritos em ponteiros fornecidos pelo caller; esta enumeração comunica
 * apenas o sucesso ou a causa da falha.
 */
typedef enum {
    LCD_OK = 0,                        /**< Operação concluída com sucesso. */
    LCD_NOT_FOUND,                     /**< Nenhum LCD foi encontrado nos endereços conhecidos. */
    LCD_ERROR_INVALID_ADDRESS,         /**< O endereço informado não corresponde a um LCD conhecido ou é inválido. */
    LCD_ERROR_NACK,                    /**< O módulo LCD ou expansor I2C respondeu com NACK. */
    LCD_ERROR_CONNECTION_TIMEOUT,      /**< A camada I2C excedeu o timeout durante a comunicação. */
    LCD_ERROR_UNEXPECTED,              /**< Falha não mapeada ou inesperada na camada inferior. */
    LCD_ERROR_NULL_POINTER,            /**< Um ponteiro obrigatório foi passado como NULL. */
    LCD_BUSY,
} LCDResult;

#define CLEAR               0x01

#define RETURN_HOME         0x02

#define CONFIGURE_DISPLAY   0x08

#define ADDR_CGRAM          0x40

#define ADDR_DDRAM          0x80

#define BUSY_FLAG           0x08

typedef enum {
    DISPLAY_OFF = 0x00,
    DISPLAY_ON = 0x04,
} Display;

typedef enum {
    CURSOR_OFF = 0x00,
    CURSOR_ON = 0x02,
} Cursor;

typedef enum {
    BLINKING_OFF = 0x00,
    BLINKING_ON = 0x01,
} Blinking;

typedef struct {
    Display display;
    Cursor cursor;
    Blinking blinking;
} DisplayConfig;

#define CONFIGURE_INTERFACE 0x20

typedef enum {
    MODE_4_BITS = 0x00,
    MODE_8_BITS = 0x10,
} Mode;

typedef enum {
    ONE_LINE = 0x00,
    TWO_LINES = 0x08,
} LineMode;

typedef enum {
    FONT_5x8 = 0x00,
    FONT_5x11 = 0x04
} Font;

typedef struct {
    Mode mode;
    LineMode line_mode;
    Font font;
} InterfaceConfig;

/**
 * @brief Procura um LCD nos endereços conhecidos do módulo I2C.
 *
 * Executa um scan no barramento e procura os endereços típicos de módulos LCD
 * com expansor I2C. O endereço encontrado é escrito em addr.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Ponteiro onde será escrito o endereço encontrado.
 *
 * @return LCD_OK se um endereço conhecido foi encontrado.
 * @return LCD_NOT_FOUND se nenhum endereço conhecido respondeu.
 * @return LCD_ERROR_NULL_POINTER se addr for NULL ou se a camada I2C reportar ponteiro nulo.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_get_address(const I2cHandle *handle, uint8_t *addr);

/**
 * @brief Lê um byte do LCD em modo de 4 bits.
 *
 * Realiza duas leituras de nibble, combina o nibble alto e o baixo, e escreve
 * o byte final no ponteiro fornecido pelo caller.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param byte Ponteiro onde será escrito o byte lido.
 *
 * @return LCD_OK se o byte foi lido.
 * @return LCD_ERROR_NULL_POINTER se byte for NULL.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_read_byte(const I2cHandle *handle, uint8_t addr, uint8_t *byte);

/**
 * @brief Limpa o display e retorna o cursor para a posição inicial.
 *
 * Envia a instrução CLEAR ao controlador do LCD. Após esta operação, o
 * conteúdo visível do display é apagado e o endereço DDRAM volta para zero.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @note A instrução CLEAR exige um tempo de execução maior no controlador
 * HD44780. A aplicação deve aguardar antes de enviar a próxima instrução ou
 * dado, caso a implementação não faça essa espera internamente.
 */
LCDResult lcd_clear_display(const I2cHandle *handle, uint8_t addr);

/**
 * @brief Retorna o cursor para a posição inicial sem apagar o display.
 *
 * Envia a instrução RETURN_HOME ao controlador do LCD. O endereço DDRAM volta
 * para zero e qualquer deslocamento do display é desfeito.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @note A instrução RETURN_HOME exige um tempo de execução maior no controlador
 * HD44780. A aplicação deve aguardar antes de enviar a próxima instrução ou
 * dado, caso a implementação não faça essa espera internamente.
 */
LCDResult lcd_return_home(const I2cHandle *handle, uint8_t addr);

/**
 * @brief Configura display, cursor e piscagem do cursor.
 *
 * Monta e envia a instrução DISPLAY CONTROL usando os campos de display_config.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param display_config Ponteiro para a configuração de display, cursor e blinking.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return LCD_ERROR_NULL_POINTER se display_config for NULL.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_configure_display(
    const I2cHandle *handle,
    uint8_t addr,
    DisplayConfig *display_config
);

/**
 * @brief Configura interface, número de linhas e fonte do LCD.
 *
 * Monta e envia a instrução FUNCTION SET usando os campos de interface_config.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param interface_config Ponteiro para a configuração de modo, linhas e fonte.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return LCD_ERROR_NULL_POINTER se interface_config for NULL.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_configure_interface(
    const I2cHandle *handle,
    uint8_t addr,
    InterfaceConfig *interface_config
);

/**
 * @brief Define o endereço da CGRAM.
 *
 * Envia a instrução SET CGRAM ADDRESS. Apenas os 6 bits menos significativos
 * de cgram_addr são usados pelo controlador.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param cgram_addr Endereço de CGRAM desejado, limitado internamente a 6 bits.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_addr_cgram(const I2cHandle *handle, uint8_t addr, uint8_t cgram_addr);

/**
 * @brief Define o endereço da DDRAM.
 *
 * Envia a instrução SET DDRAM ADDRESS. Apenas os 7 bits menos significativos
 * de ddram_addr são usados pelo controlador.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param ddram_addr Endereço de DDRAM desejado, limitado internamente a 7 bits.
 *
 * @return LCD_OK se a instrução foi enviada.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_addr_ddram(const I2cHandle *handle, uint8_t addr, uint8_t ddram_addr);

/**
 * @brief Escreve um caractere no LCD em modo de 4 bits.
 *
 * Divide o caractere em nibble alto e nibble baixo, enviando cada parte com o pulso
 * de enable necessário para o controlador do LCD.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param character Caractere que será enviado ao LCD.
 *
 * @return LCD_OK se os dois nibbles foram enviados.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 */
LCDResult lcd_write_char(const I2cHandle *handle, uint8_t addr, char character);

/**
 * @brief Escreve uma string terminada em '\0' no LCD.
 *
 * Percorre a string caractere por caractere e envia cada um deles ao LCD em
 * modo de dados. A escrita termina quando o caractere nulo da string é
 * encontrado. Quando encontra '\n', move o cursor para o início da segunda
 * linha do LCD.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 * @param str String terminada em '\0' que será escrita no LCD.
 *
 * @return LCD_OK se todos os caracteres foram enviados.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @pre str deve apontar para uma string válida terminada em '\0'.
 */
LCDResult lcd_write(const I2cHandle *handle, uint8_t addr, char *str);

LCDResult lcd_write_nibble(const I2cHandle *handle, uint8_t addr, uint8_t nibble);

/**
 * @brief Inicializa o LCD em modo de 4 bits.
 *
 * Executa a sequência de inicialização do controlador HD44780 para comunicação
 * em 4 bits, configura interface de duas linhas com fonte 5x8, limpa o display
 * e liga a exibição sem cursor e sem piscagem.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço I2C do módulo LCD.
 *
 * @return LCD_OK se a inicialização foi concluída.
 * @return LCD_ERROR_INVALID_ADDRESS se addr não for um endereço de LCD conhecido.
 * @return Outro LCDResult convertido a partir de erro da i2c_lib.
 *
 * @pre handle deve apontar para uma instância I2C já inicializada.
 * @note Controladores compatíveis com HD44780 exigem tempos mínimos após
 * energização e após instruções como CLEAR. Se necessário, aguarde antes de
 * chamar esta função ou antes da próxima escrita.
 */
LCDResult lcd_init(const I2cHandle *handle, uint8_t addr);

LCDResult lcd_read_busy_flag(const I2cHandle *handle, uint8_t addr, uint8_t *lcd_addr);

#endif
