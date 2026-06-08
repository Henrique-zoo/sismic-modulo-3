#include "i2c_lib.h"
#include "i2c_internal.h"
#include "i2c_validate.h"

#include <msp430.h>
#include <stdint.h>

static I2cResult send_b0(const I2cConfig *, uint16_t, uint8_t);
static I2cResult send_b1(const I2cConfig *, uint16_t, uint8_t);
static I2cResult send_b0_polling(uint16_t, uint8_t);
static I2cResult send_b0_interrupt(const I2cConfig *, uint16_t, uint8_t);

/**
 * @brief Envia um byte para um slave I2C.
 *
 * Valida o handle, exige role master, valida o endereço e despacha a operação
 * para o módulo USCI configurado.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço do slave de destino.
 * @param byte Ponteiro para o byte que será transmitido.
 *
 * @return I2C_OK se o byte foi enviado com STOP concluído.
 * @return I2C_ERROR_NACK se o slave não reconhecer a transação.
 * @return I2C_ERROR_NOT_IMPLEMENTED se a operação em slave for solicitada.
 * @return Outro I2cResult em caso de handle, endereço, módulo ou configuração inválida.
 */
I2cResult i2c_send(const I2cHandle *handle, uint16_t addr, uint8_t byte) {
    I2C_TRY(i2c_validate_handle(handle));

    switch (handle->config.role.kind) {
    case I2C_MASTER:
        break;

    case I2C_SLAVE:
        return I2C_ERROR_NOT_IMPLEMENTED;

    default:
        return I2C_ERROR_INVALID_ROLE;
    }

    I2C_TRY(i2c_validate_address(
        addr,
        handle->config.role.data.master.slave_addressing
    ));

    switch (handle->config.module_conf.kind) {
    case I2C_MODULE_B0:
        return send_b0(&handle->config, addr, byte);

    case I2C_MODULE_B1:
        return send_b1(&handle->config, addr, byte);

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Envia um byte pelo USCI_B0 conforme o modo de transferência.
 *
 * @param config Ponteiro para a configuração ativa.
 * @param addr Endereço do slave de destino.
 * @param byte Ponteiro para o byte que será transmitido.
 *
 * @return I2C_OK se o envio foi concluído.
 * @return I2C_ERROR_NOT_IMPLEMENTED se o modo por interrupção ainda não existir.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de transferência for inválido.
 * @return Outro I2cResult retornado pela implementação concreta.
 */
static I2cResult send_b0(const I2cConfig *config, uint16_t addr, uint8_t byte) {
    switch (config->transfer_mode) {
    case I2C_TRANSFER_POLLING:
        return send_b0_polling(addr, byte);

    case I2C_TRANSFER_INTERRUPT:
        return send_b0_interrupt(config, addr, byte);
        
    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
    
}

/**
 * @brief Envia um byte pelo USCI_B0 usando polling bloqueante.
 *
 * Espera o barramento ficar livre, emite START em modo transmissor, escreve o
 * byte em UCB0TXBUF e finaliza com STOP.
 *
 * @param addr Endereço do slave de destino.
 * @param byte Ponteiro para o byte que será transmitido.
 *
 * @return I2C_OK se o envio terminou sem NACK.
 * @return I2C_ERROR_NACK se o slave não reconhecer endereço ou dado.
 */
static I2cResult send_b0_polling(uint16_t addr, uint8_t byte) {
    while (UCB0STAT & UCBBUSY);

    UCB0I2CSA = addr;               // CSA[7..1] = addr e CSA[0] = RW
    UCB0IFG &= ~UCNACKIFG;

    UCB0CTL1 |= UCTR | UCTXSTT;     // Vira transmissor e pede transmissão do START
    
    UCB0TXBUF = byte;               // Escreve o byte no buffer de tranmissão

    while (
        !(UCB0IFG & UCTXIFG)    &&  // Espera o buffer esvaziar
        !(UCB0IFG & UCNACKIFG)      // ou a flag do NACK
    );

    if (UCB0IFG & UCNACKIFG) {      // Se a resposta foi NACK
        UCB0CTL1 |= UCTXSTP;        // Envia o STOP
        while (UCB0CTL1 & UCTXSTP); // Espera chegar no receptor

        UCB0IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;      // Retorna erro de NACK
    }

    while (
        !(UCB0IFG & UCTXIFG)    &&  // Espera o buffer esvaziar (recebeu ACK e enviou o byte)
        !(UCB0IFG & UCNACKIFG)      // ou a flag do NACK
    );

    if (UCB0IFG & UCNACKIFG) {      // Se a resposta foi NACK
        UCB0CTL1 |= UCTXSTP;        // Envia o STOP
        while (UCB0CTL1 & UCTXSTP); // Espera chegar no receptor

        UCB0IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;      // Retorna erro de NACK
    }
    // Se a reposta foi ACK
    UCB0CTL1 |= UCTXSTP;            // Envia o STOP
    while (UCB0CTL1 & UCTXSTP);     // Espera ele chegar

    return I2C_OK;
}

/**
 * @brief Ponto de extensão para envio por interrupção no USCI_B0.
 *
 * A função existe para manter o despacho por modo de transferência centralizado,
 * mas a implementação por interrupção ainda não foi feita.
 *
 * @param config Configuração ativa do módulo.
 * @param addr Endereço do slave de destino.
 * @param byte Ponteiro para o byte que seria transmitido.
 *
 * @return I2C_ERROR_NOT_IMPLEMENTED sempre.
 */
static I2cResult send_b0_interrupt(const I2cConfig *config, uint16_t addr, uint8_t byte) {
    (void)config;
    (void)addr;
    (void)byte;

    return I2C_ERROR_NOT_IMPLEMENTED;
}

/**
 * @brief Envia um byte pelo USCI_B1 conforme o modo de transferência.
 *
 * Atualmente implementa apenas o caminho por polling. O fluxo é equivalente ao
 * envio em B0, usando os registradores UCB1.
 *
 * @param config Ponteiro para a configuração ativa.
 * @param addr Endereço do slave de destino.
 * @param byte Ponteiro para o byte que será transmitido.
 *
 * @return I2C_OK se o envio terminou sem NACK.
 * @return I2C_ERROR_NACK se o slave não reconhecer endereço ou dado.
 * @return I2C_ERROR_NOT_IMPLEMENTED se o modo por interrupção for solicitado.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de transferência for inválido.
 */
static I2cResult send_b1(const I2cConfig *config, uint16_t addr, uint8_t byte) {
    switch (config->transfer_mode) {
    case I2C_TRANSFER_POLLING:
        break;

    case I2C_TRANSFER_INTERRUPT:
        return I2C_ERROR_NOT_IMPLEMENTED;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }

    while (UCB1STAT & UCBBUSY);

    UCB1I2CSA = addr;
    UCB1IFG &= ~UCNACKIFG;

    UCB1CTL1 |= UCTR | UCTXSTT;

    while (
        !(UCB1IFG & UCTXIFG)    &&  // Espera o buffer esvaziar
        !(UCB1IFG & UCNACKIFG)      // ou a flag do NACK
    );

    if (UCB1IFG & UCNACKIFG) {      // Se a resposta foi NACK
        UCB1CTL1 |= UCTXSTP;        // Envia o STOP
        while (UCB1CTL1 & UCTXSTP); // Espera chegar no receptor

        UCB1IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;      // Retorna erro de NACK
    }

    UCB1TXBUF = byte;               // Escreve o byte no buffer de tranmissão

    while (
        !(UCB1IFG & UCTXIFG)    &&  // Espera o buffer esvaziar (recebeu ACK e enviou o byte)
        !(UCB1IFG & UCNACKIFG)      // ou a flag do NACK
    );

    if (UCB1IFG & UCNACKIFG) {      // Se a resposta foi NACK
        UCB1CTL1 |= UCTXSTP;        // Envia o STOP
        while (UCB1CTL1 & UCTXSTP); // Espera chegar no receptor

        UCB1IFG &= ~UCNACKIFG;
        return I2C_ERROR_NACK;      // Retorna erro de NACK
    }
    // Se a reposta foi ACK
    UCB1CTL1 |= UCTXSTP;            // Envia o STOP
    while (UCB1CTL1 & UCTXSTP);     // Espera ele chegar

    return I2C_OK;
}
