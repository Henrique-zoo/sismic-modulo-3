#include "i2c_lib.h"
#include "i2c_internal.h"
#include "i2c_validate.h"

#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

static I2cResult scan_by_polling(const I2cHandle *handle, I2cSlaveList *list);
static I2cResult probe_address_polling(const I2cHandle *handle, uint16_t addr);

static I2cResult probe_address_b0(uint16_t addr);
static I2cResult probe_address_b1(uint16_t addr);

/**
 * @brief Varre o barramento I2C procurando slaves.
 *
 * Preenche list com os endereços que responderem ao probe. A função zera
 * list->count antes de iniciar a varredura. Atualmente só há suporte para
 * master com endereçamento de 7 bits.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param list Ponteiro para a lista que receberá os endereços encontrados.
 *
 * @return I2C_OK se a varredura terminar sem erro fatal.
 * @return I2C_ERROR_NULL_POINTER se list for NULL.
 * @return I2C_ERROR_INVALID_ROLE se handle não estiver em modo master.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de endereçamento ou transferência não for suportado.
 * @return Outro I2cResult retornado por falha de barramento ou módulo.
 */
I2cResult i2c_scan(const I2cHandle *handle, I2cSlaveList *list) {
    I2C_TRY(i2c_validate_handle(handle));

    if (list == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    if (handle->config.role.kind != I2C_MASTER) {
        return I2C_ERROR_INVALID_ROLE;
    }

    /*
     * Por enquanto, o scan só suporta endereçamento de 7 bits.
     * A lista I2cSlaveList usa uint8_t e I2C_SCAN_MAX_ADDRS = 128.
     */
    if (handle->config.role.data.master.slave_addressing != I2C_ADDRESSING_7BIT) {
        return I2C_ERROR_INVALID_CONFIG;
    }

    list->count = 0;

    switch (handle->config.transfer_mode) {
    case I2C_TRANSFER_POLLING:
        return scan_by_polling(handle, list);

    case I2C_TRANSFER_INTERRUPT:
        /*
         * Ainda não implementado.
         * Scan por interrupção exige máquina de estados/ISR.
         */
        return I2C_ERROR_NOT_IMPLEMENTED;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Executa a varredura de endereços em modo polling.
 *
 * Tenta os endereços válidos de 7 bits a partir de 0x08. Um NACK significa
 * apenas que não há slave naquele endereço; outros erros interrompem o scan.
 *
 * @param handle Ponteiro para um handle I2C validado.
 * @param list Ponteiro para a lista que será preenchida.
 *
 * @return I2C_OK se todos os endereços foram testados.
 * @return I2C_ERROR_NULL_POINTER se handle ou list forem NULL.
 * @return I2C_ERROR_UNEXPECTED se a lista ficar cheia além do limite esperado.
 * @return Outro I2cResult se um probe falhar por motivo diferente de NACK.
 */
static I2cResult scan_by_polling(const I2cHandle *handle, I2cSlaveList *list) {
    if (handle == NULL || list == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    /*
     * Em I2C 7 bits, os endereços 0x00–0x07 são reservados.
     * Por isso o scan normalmente começa em 0x08.
     */
    for (uint16_t addr = 0x08; addr <= I2C_ADDR_7BIT_MAX; addr++) {
        I2cResult result = probe_address_polling(handle, addr);

        if (result == I2C_OK) {
            if (list->count >= I2C_SCAN_MAX_ADDRS) {
                return I2C_ERROR_UNEXPECTED;
            }

            list->addrs[list->count++] = (uint8_t)addr;
        } else if (result == I2C_ERROR_NACK) {
            /*
             * NACK durante scan significa apenas:
             * "não há dispositivo nesse endereço".
             * Portanto, continua.
             */
            continue;
        } else {
            /*
             * Timeout, barramento ocupado, config inválida etc.
             */
            return result;
        }
    }

    return I2C_OK;
}

/**
 * @brief Testa um endereço usando o módulo USCI configurado.
 *
 * Valida addr conforme o modo de endereçamento do master e escolhe a função de
 * probe concreta para B0 ou B1.
 *
 * @param handle Ponteiro para um handle I2C validado.
 * @param addr Endereço que será testado.
 *
 * @return I2C_OK se o endereço respondeu.
 * @return I2C_ERROR_NACK se não houve resposta nesse endereço.
 * @return I2C_ERROR_INVALID_MODULE se o módulo configurado não for suportado.
 * @return Outro I2cResult se addr for inválido ou se o hardware reportar erro.
 */
static I2cResult probe_address_polling(const I2cHandle *handle, uint16_t addr) {
    I2C_TRY(i2c_validate_address(
        addr,
        handle->config.role.data.master.slave_addressing
    ));

    switch (handle->config.module_conf.kind) {
    case I2C_MODULE_B0:
        return probe_address_b0(addr);

    case I2C_MODULE_B1:
        return probe_address_b1(addr);

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Testa um endereço pelo USCI_B0.
 *
 * Emite START em modo transmissor e observa se o hardware sinaliza NACK.
 * A função sempre encerra a tentativa emitindo STOP.
 *
 * @param addr Endereço de 7 bits que será testado.
 *
 * @return I2C_OK se o slave reconheceu o endereço.
 * @return I2C_ERROR_NACK se nenhum slave respondeu.
 */
static I2cResult probe_address_b0(uint16_t addr) {
    while (UCB0STAT & UCBBUSY) {
        /*
         * Aqui entraria timeout se você quiser usar handle->config.timeout.
         */
    }

    UCB0I2CSA = (uint16_t)addr;

    UCB0IFG &= ~UCNACKIFG;

    UCB0CTL1 |= UCTR;
    UCB0CTL1 |= UCTXSTT | UCTXSTP;

    /*
     * Espera START ser enviado ou NACK ocorrer.
     */
    while (UCB0CTL1 & UCTXSTP) {
        /*
         * Aqui entraria timeout.
         */
    }

    if (UCB0IFG & UCNACKIFG) {
        UCB0IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;
    }

    return I2C_OK;
}

/**
 * @brief Testa um endereço pelo USCI_B1.
 *
 * Emite START em modo transmissor e observa se o hardware sinaliza NACK.
 * A função sempre encerra a tentativa emitindo STOP.
 *
 * @param addr Endereço de 7 bits que será testado.
 *
 * @return I2C_OK se o slave reconheceu o endereço.
 * @return I2C_ERROR_NACK se nenhum slave respondeu.
 */
static I2cResult probe_address_b1(uint16_t addr) {
    while (UCB1STAT & UCBBUSY) {
        /*
         * Aqui entraria timeout.
         */
    }

    UCB1I2CSA = (uint16_t)addr;

    UCB1IFG &= ~UCNACKIFG;

    UCB1CTL1 |= UCTR;
    UCB1CTL1 |= UCTXSTT;

    while ((UCB1CTL1 & UCTXSTT) && !(UCB1IFG & UCNACKIFG)) {
        /*
         * Aqui entraria timeout.
         */
    }

    UCB1CTL1 |= UCTXSTP;

    while (UCB1CTL1 & UCTXSTP) {
        /*
         * Aqui entraria timeout.
         */
    }

    if (UCB1IFG & UCNACKIFG) {
        UCB1IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;
    }

    return I2C_OK;
}
