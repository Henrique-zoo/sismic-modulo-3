#include "i2c_lib.h"
#include "i2c_internal.h"
#include "i2c_validate.h"

#include <msp430.h>
#include <stddef.h>
#include <stdint.h>

static I2cResult read_master(const I2cConfig *config, uint16_t addr, uint8_t *buffer, size_t len);
static I2cResult read_master_polling(const I2cConfig *config, uint16_t addr, uint8_t *buffer, size_t len);
static I2cResult read_b0_polling(uint16_t addr, uint8_t *buffer, size_t len);
static I2cResult read_b1_polling(uint16_t addr, uint8_t *buffer, size_t len);
static I2cResult validate_read_request(const I2cHandle *handle, uint16_t addr, const uint8_t *buffer, size_t len);

static I2cResult handle_b0_nack(void);
static I2cResult handle_b1_nack(void);

/**
 * @brief Lê bytes de um dispositivo I2C para um buffer externo.
 *
 * Valida a requisição, respeita a role configurada no handle e despacha a
 * leitura para o módulo USCI selecionado. A função não aloca memória; todos os
 * bytes recebidos são escritos diretamente em buffer.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço do dispositivo que será lido.
 * @param buffer Buffer do caller que receberá os bytes.
 * @param len Quantidade de bytes a ler.
 *
 * @return I2C_OK se len bytes foram lidos ou se len for zero.
 * @return I2C_ERROR_NULL_POINTER se buffer for NULL e len for maior que zero.
 * @return I2C_ERROR_NACK se o slave não reconhecer a transação.
 * @return Outro I2cResult em caso de handle, endereço, role, módulo ou modo inválido.
 */
I2cResult i2c_read(const I2cHandle *handle, uint16_t addr, uint8_t *buffer, size_t len) {
    I2C_TRY(validate_read_request(handle, addr, buffer, len));

    if (len == 0) {
        return I2C_OK;
    }

    return read_master(&handle->config, addr, buffer, len);
}

/**
 * @brief Valida os parâmetros de uma leitura I2C.
 *
 * Faz as validações que podem ser feitas antes de iniciar a transação no
 * hardware. Se len for zero, buffer pode ser NULL e o endereço não é acessado.
 *
 * @param handle Ponteiro para o handle usado na leitura.
 * @param addr Endereço do dispositivo a ler.
 * @param buffer Buffer onde os dados seriam escritos.
 * @param len Quantidade de bytes solicitada.
 *
 * @return I2C_OK se a requisição é válida.
 * @return I2C_ERROR_NULL_POINTER se handle for NULL ou buffer for NULL com len maior que zero.
 * @return I2C_ERROR_NOT_IMPLEMENTED se a leitura em slave for solicitada.
 * @return Outro I2cResult em caso de handle, endereço ou role inválida.
 */
static I2cResult validate_read_request(const I2cHandle *handle, uint16_t addr, const uint8_t *buffer, size_t len) {
    I2C_TRY(i2c_validate_handle(handle));

    if (len == 0) {
        return I2C_OK;
    }

    if (buffer == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    switch (handle->config.role.kind) {
    case I2C_MASTER:
        return i2c_validate_address(
            addr,
            handle->config.role.data.master.slave_addressing
        );

    case I2C_SLAVE:
        return I2C_ERROR_NOT_IMPLEMENTED;

    default:
        return I2C_ERROR_INVALID_ROLE;
    }
}

/**
 * @brief Despacha uma leitura master conforme o modo de transferência.
 *
 * @param config Ponteiro para a configuração ativa do handle.
 * @param addr Endereço do dispositivo a ler.
 * @param buffer Buffer que receberá os bytes.
 * @param len Quantidade de bytes a ler.
 *
 * @return I2C_OK se a leitura master foi concluída.
 * @return I2C_ERROR_NOT_IMPLEMENTED se o modo por interrupção for solicitado.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de transferência for inválido.
 * @return Outro I2cResult retornado pela implementação concreta.
 */
static I2cResult read_master(const I2cConfig *config, uint16_t addr, uint8_t *buffer, size_t len) {
    switch (config->transfer_mode) {
    case I2C_TRANSFER_POLLING:
        return read_master_polling(config, addr, buffer, len);

    case I2C_TRANSFER_INTERRUPT:
        return I2C_ERROR_NOT_IMPLEMENTED;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Despacha uma leitura master por polling para o módulo USCI configurado.
 *
 * @param config Ponteiro para a configuração ativa do handle.
 * @param addr Endereço do dispositivo a ler.
 * @param buffer Buffer que receberá os bytes.
 * @param len Quantidade de bytes a ler.
 *
 * @return I2C_OK se a leitura terminou com sucesso.
 * @return I2C_ERROR_INVALID_MODULE se o módulo configurado não for suportado.
 * @return Outro I2cResult retornado pela leitura do módulo selecionado.
 */
static I2cResult read_master_polling(const I2cConfig *config, uint16_t addr, uint8_t *buffer, size_t len) {
    switch (config->module_conf.kind) {
    case I2C_MODULE_B0:
        return read_b0_polling(addr, buffer, len);

    case I2C_MODULE_B1:
        return read_b1_polling(addr, buffer, len);

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Lê bytes pelo USCI_B0 usando polling bloqueante.
 *
 * Inicia uma recepção I2C, lê len bytes de UCB0RXBUF e emite STOP no momento
 * correto para leituras de um ou múltiplos bytes.
 *
 * @param addr Endereço do slave que será lido.
 * @param buffer Buffer que receberá os bytes lidos.
 * @param len Quantidade de bytes a ler. Deve ser maior que zero.
 *
 * @return I2C_OK se todos os bytes foram recebidos.
 * @return I2C_ERROR_NACK se o slave não reconhecer a transação.
 */
static I2cResult read_b0_polling(uint16_t addr, uint8_t *buffer, size_t len) {
    while (UCB0STAT & UCBBUSY);

    UCB0I2CSA = addr;

    if (UCB0IFG & UCRXIFG) {
        (void)UCB0RXBUF;
    }

    UCB0IFG &= ~UCNACKIFG;
    UCB0CTL1 &= ~UCTR;
    UCB0CTL1 |= UCTXSTT;

    while (UCB0CTL1 & UCTXSTT) {
        if (UCB0IFG & UCNACKIFG) {
            return handle_b0_nack();
        }
    }

    if (UCB0IFG & UCNACKIFG) {
        return handle_b0_nack();
    }

    if (len == 1) {
        UCB0CTL1 |= UCTXSTP;

        while (!(UCB0IFG & UCRXIFG)) {
            if (UCB0IFG & UCNACKIFG) {
                return handle_b0_nack();
            }
        }

        buffer[0] = UCB0RXBUF;

        while (UCB0CTL1 & UCTXSTP);

        return I2C_OK;
    }

    for (size_t i = 0; i < len; i++) {
        while (!(UCB0IFG & UCRXIFG)) {
            if (UCB0IFG & UCNACKIFG) {
                return handle_b0_nack();
            }
        }

        if (i == len - 2) {
            UCB0CTL1 |= UCTXSTP;
        }

        buffer[i] = UCB0RXBUF;
    }

    while (UCB0CTL1 & UCTXSTP);

    return I2C_OK;
}

/**
 * @brief Lê bytes pelo USCI_B1 usando polling bloqueante.
 *
 * Inicia uma recepção I2C, lê len bytes de UCB1RXBUF e emite STOP no momento
 * correto para leituras de um ou múltiplos bytes.
 *
 * @param addr Endereço do slave que será lido.
 * @param buffer Buffer que receberá os bytes lidos.
 * @param len Quantidade de bytes a ler. Deve ser maior que zero.
 *
 * @return I2C_OK se todos os bytes foram recebidos.
 * @return I2C_ERROR_NACK se o slave não reconhecer a transação.
 */
static I2cResult read_b1_polling(uint16_t addr, uint8_t *buffer, size_t len) {
    while (UCB1STAT & UCBBUSY);

    UCB1I2CSA = addr;

    if (UCB1IFG & UCRXIFG) {
        (void)UCB1RXBUF;
    }

    UCB1IFG &= ~UCNACKIFG;
    UCB1CTL1 &= ~UCTR;
    UCB1CTL1 |= UCTXSTT;

    while (UCB1CTL1 & UCTXSTT) {
        if (UCB1IFG & UCNACKIFG) {
            return handle_b1_nack();
        }
    }

    if (UCB1IFG & UCNACKIFG) {
        return handle_b1_nack();
    }

    if (len == 1) {
        UCB1CTL1 |= UCTXSTP;

        while (!(UCB1IFG & UCRXIFG)) {
            if (UCB1IFG & UCNACKIFG) {
                return handle_b1_nack();
            }
        }

        buffer[0] = UCB1RXBUF;

        while (UCB1CTL1 & UCTXSTP);

        return I2C_OK;
    }

    for (size_t i = 0; i < len; i++) {
        while (!(UCB1IFG & UCRXIFG)) {
            if (UCB1IFG & UCNACKIFG) {
                return handle_b1_nack();
            }
        }

        if (i == len - 2) {
            UCB1CTL1 |= UCTXSTP;
        }

        buffer[i] = UCB1RXBUF;
    }

    while (UCB1CTL1 & UCTXSTP);

    return I2C_OK;
}

/**
 * @brief Trata NACK durante uma transação de leitura no USCI_B0.
 *
 * Emite STOP, espera o fim da condição de STOP, limpa UCNACKIFG e retorna o
 * erro correspondente.
 *
 * @return I2C_ERROR_NACK sempre.
 */
static I2cResult handle_b0_nack(void) {
    UCB0CTL1 |= UCTXSTP;

    while (UCB0CTL1 & UCTXSTP);

    UCB0IFG &= ~UCNACKIFG;

    return I2C_ERROR_NACK;
}

/**
 * @brief Trata NACK durante uma transação de leitura no USCI_B1.
 *
 * Emite STOP, espera o fim da condição de STOP, limpa UCNACKIFG e retorna o
 * erro correspondente.
 *
 * @return I2C_ERROR_NACK sempre.
 */
static I2cResult handle_b1_nack(void) {
    UCB1CTL1 |= UCTXSTP;

    while (UCB1CTL1 & UCTXSTP);

    UCB1IFG &= ~UCNACKIFG;

    return I2C_ERROR_NACK;
}
