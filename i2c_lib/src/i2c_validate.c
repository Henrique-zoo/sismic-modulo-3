#include "i2c_validate.h"

#include <stdint.h>
#include <stdbool.h>
#include "i2c_internal.h"

/**
 * @brief Valida uma configuração completa de I2C.
 *
 * Executa as validações de módulo, role, modo de transferência e timeout.
 *
 * @param config Ponteiro para a configuração que será validada.
 *
 * @return I2C_OK se a configuração completa for válida.
 * @return I2C_ERROR_NULL_POINTER se config for NULL.
 * @return Outro I2cResult retornado pelo primeiro validador que falhar.
 */
I2cResult i2c_validate_config(const I2cConfig *config) {
    if (config == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    I2C_TRY(i2c_validate_module_config(&config->module_conf));
    I2C_TRY(i2c_validate_role_config(&config->role));
    I2C_TRY(i2c_validate_transfer_mode(config->transfer_mode));
    I2C_TRY(i2c_validate_timeout_config(&config->timeout));

    return I2C_OK;
}

/**
 * @brief Valida um handle antes de acessar o barramento.
 *
 * Confirma que o ponteiro existe, que o handle já passou por i2c_init() e que
 * a configuração armazenada nele continua coerente.
 *
 * @param handle Ponteiro para o handle a ser validado.
 *
 * @return I2C_OK se o handle puder ser usado.
 * @return I2C_ERROR_NULL_POINTER se handle for NULL.
 * @return I2C_ERROR_INVALID_CONFIG se handle ainda não foi inicializado.
 * @return Outro I2cResult caso a configuração interna seja inválida.
 */
I2cResult i2c_validate_handle(const I2cHandle *handle) {
    if (handle == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    if (!handle->initialized) {
        return I2C_ERROR_INVALID_CONFIG;
    }

    return i2c_validate_config(&handle->config);
}

/**
 * @brief Valida a configuração do módulo USCI escolhido.
 *
 * Para o USCI_B1 em modo port mapped, também valida se SDA e SCL são pinos
 * distintos e se ambos pertencem ao conjunto mapeável suportado.
 *
 * @param module_conf Ponteiro para a configuração do módulo.
 *
 * @return I2C_OK se o módulo e seus pinos forem válidos.
 * @return I2C_ERROR_NULL_POINTER se module_conf for NULL.
 * @return I2C_ERROR_INVALID_MODULE se o módulo não for reconhecido.
 * @return I2C_ERROR_INVALID_PINS se a configuração de pinos for inválida.
 */
I2cResult i2c_validate_module_config(const I2cModuleConfig *module_conf) {
    if (module_conf == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    switch (module_conf->kind) {
    case I2C_MODULE_B0:
        return I2C_OK;

    case I2C_MODULE_B1:
        switch (module_conf->b1.pin_mode) {
        case I2C_B1_PINS_DEFAULT:
            return I2C_OK;

        case I2C_B1_PINS_PORT_MAPPED:
            if (module_conf->b1.pins.mapped.sda == module_conf->b1.pins.mapped.scl) {
                return I2C_ERROR_INVALID_PINS;
            }

            if (module_conf->b1.pins.mapped.sda > I2C_P4_7 ||
                module_conf->b1.pins.mapped.scl > I2C_P4_7) {
                return I2C_ERROR_INVALID_PINS;
            }

            return I2C_OK;

        default:
            return I2C_ERROR_INVALID_PINS;
        }

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Valida os parâmetros da role master ou slave.
 *
 * Em master, valida divisor, fonte de clock e modo de endereçamento dos slaves.
 * Em slave, valida o endereço próprio.
 *
 * @param role Ponteiro para a role a validar.
 *
 * @return I2C_OK se a role for válida.
 * @return I2C_ERROR_NULL_POINTER se role for NULL.
 * @return I2C_ERROR_INVALID_ROLE se role->kind não for reconhecido.
 * @return Outro I2cResult caso clock, divisor ou endereço sejam inválidos.
 */
I2cResult i2c_validate_role_config(const I2cRole *role) {
    if (role == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    switch (role->kind) {
    case I2C_MASTER:
        I2C_TRY(i2c_validate_clock_div(role->data.master.clock_div));

        switch (role->data.master.clock) {
        case I2C_CLK_SMCLK:
        case I2C_CLK_ACLK:
        case I2C_CLK_UCLKI:
            break;

        default:
            return I2C_ERROR_INVALID_CONFIG;
        }

        switch (role->data.master.slave_addressing) {
        case I2C_ADDRESSING_7BIT:
        case I2C_ADDRESSING_10BIT:
            return I2C_OK;

        default:
            return I2C_ERROR_INVALID_ADDRESS;
        }

    case I2C_SLAVE:
        return i2c_validate_address(
            role->data.slave.own_addr,
            role->data.slave.own_addressing
        );

    default:
        return I2C_ERROR_INVALID_ROLE;
    }
}

/**
 * @brief Valida se o modo de transferência é reconhecido.
 *
 * @param mode Modo de transferência a validar.
 *
 * @return I2C_OK para polling ou interrupção.
 * @return I2C_ERROR_INVALID_CONFIG para qualquer outro valor.
 */
I2cResult i2c_validate_transfer_mode(I2cTransferMode mode) {
    switch (mode) {
    case I2C_TRANSFER_POLLING:
    case I2C_TRANSFER_INTERRUPT:
        return I2C_OK;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Valida uma configuração de timeout.
 *
 * Timeouts desabilitados são aceitos sem verificar duração. Timeouts ativos
 * precisam ter timeout_ms maior que zero.
 *
 * @param timeout Ponteiro para a configuração de timeout.
 *
 * @return I2C_OK se a configuração for válida.
 * @return I2C_ERROR_NULL_POINTER se timeout for NULL.
 * @return I2C_ERROR_TIMEOUT se um timeout ativo tiver duração zero.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de timeout não for reconhecido.
 */
I2cResult i2c_validate_timeout_config(const I2cTimeoutConfig *timeout) {
    if (timeout == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    switch (timeout->mode) {
    case I2C_TIMEOUT_DISABLED:
        return I2C_OK;

    case I2C_TIMEOUT_SOFTWARE:
    case I2C_TIMEOUT_TIMER_A0:
    case I2C_TIMEOUT_TIMER_A1:
    case I2C_TIMEOUT_TIMER_B0:
        if (timeout->timeout_ms == 0) {
            return I2C_ERROR_TIMEOUT;
        }

        return I2C_OK;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Valida um endereço I2C.
 *
 * Compara addr com o limite permitido pelo modo de 7 ou 10 bits.
 *
 * @param addr Endereço a validar.
 * @param mode Modo de endereçamento usado para interpretar addr.
 *
 * @return I2C_OK se addr for válido no modo informado.
 * @return I2C_ERROR_INVALID_ADDRESS se addr exceder o limite ou mode for inválido.
 */
I2cResult i2c_validate_address(uint16_t addr, I2cAddressingMode mode) {
    switch (mode) {
    case I2C_ADDRESSING_7BIT:
        return (addr <= I2C_ADDR_7BIT_MAX)
            ? I2C_OK
            : I2C_ERROR_INVALID_ADDRESS;

    case I2C_ADDRESSING_10BIT:
        return (addr <= I2C_ADDR_10BIT_MAX)
            ? I2C_OK
            : I2C_ERROR_INVALID_ADDRESS;

    default:
        return I2C_ERROR_INVALID_ADDRESS;
    }
}

/**
 * @brief Valida o divisor usado para gerar SCL.
 *
 * @param clock_div Divisor que será gravado no registrador BRW.
 *
 * @return I2C_OK se clock_div for maior que zero.
 * @return I2C_ERROR_INVALID_CLK_DIVISOR se clock_div for zero.
 */
I2cResult i2c_validate_clock_div(uint16_t clock_div) {
    if (clock_div == 0) {
        return I2C_ERROR_INVALID_CLK_DIVISOR;
    }

    return I2C_OK;
}
