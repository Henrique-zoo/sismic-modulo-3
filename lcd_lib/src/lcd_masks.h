#ifndef LCD_MASKS_H
#define LCD_MASKS_H

#include <stdint.h>

/**
 * @brief Bit RS do expansor I2C do LCD.
 *
 * RS em 0 seleciona registrador de instruções; RS em 1 seleciona registrador
 * de dados do controlador HD44780.
 */
#define RS          0x01

/**
 * @brief Bit RW do expansor I2C do LCD.
 *
 * RW em 0 indica escrita no LCD; RW em 1 indica leitura do LCD.
 */
#define RW          0x02

/**
 * @brief Bit EN do expansor I2C do LCD.
 *
 * A transição de EN é usada como pulso de enable para amostrar ou disponibilizar
 * os bits de dados.
 */
#define EN          0x04

/**
 * @brief Bit que mantém a iluminação de fundo ligada.
 */
#define BACKLIGHT   0x08

/**
 * @brief Linha de dados D4 do LCD no modo de 4 bits.
 */
#define D4          0x10

/**
 * @brief Linha de dados D5 do LCD no modo de 4 bits.
 */
#define D5          0x20

/**
 * @brief Linha de dados D6 do LCD no modo de 4 bits.
 */
#define D6          0x40

/**
 * @brief Linha de dados D7 do LCD no modo de 4 bits.
 */
#define D7          0x80

#endif
