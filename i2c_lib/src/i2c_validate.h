#ifndef I2C_VALIDATE_H
#define I2C_VALIDATE_H

#include "i2c_lib.h"

/**
 * @brief Valida uma configuração I2C completa.
 *
 * @param config Ponteiro para a configuração a validar.
 *
 * @return I2C_OK se todos os campos forem válidos.
 * @return I2C_ERROR_NULL_POINTER se config for NULL.
 * @return Outro I2cResult indicando o primeiro campo inválido encontrado.
 */
I2cResult i2c_validate_config(const I2cConfig *config);

/**
 * @brief Valida um handle antes de usar uma operação I2C.
 *
 * @param handle Ponteiro para o handle a validar.
 *
 * @return I2C_OK se o handle existe, está inicializado e tem configuração válida.
 * @return I2C_ERROR_NULL_POINTER se handle for NULL.
 * @return I2C_ERROR_INVALID_CONFIG se o handle não estiver inicializado.
 * @return Outro I2cResult caso a configuração interna seja inválida.
 */
I2cResult i2c_validate_handle(const I2cHandle *handle);

/**
 * @brief Valida a configuração do módulo USCI.
 *
 * @param module_conf Ponteiro para a configuração de módulo.
 *
 * @return I2C_OK se o módulo e seus pinos forem válidos.
 * @return I2C_ERROR_NULL_POINTER se module_conf for NULL.
 * @return I2C_ERROR_INVALID_MODULE se o módulo não for suportado.
 * @return I2C_ERROR_INVALID_PINS se a configuração de pinos for inválida.
 */
I2cResult i2c_validate_module_config(const I2cModuleConfig *module_conf);

/**
 * @brief Valida a role I2C e seus parâmetros.
 *
 * @param role Ponteiro para a role master ou slave.
 *
 * @return I2C_OK se a role for válida.
 * @return I2C_ERROR_NULL_POINTER se role for NULL.
 * @return I2C_ERROR_INVALID_ROLE se a role não for reconhecida.
 * @return Outro I2cResult caso clock, divisor ou endereço sejam inválidos.
 */
I2cResult i2c_validate_role_config(const I2cRole *role);

/**
 * @brief Valida o modo de transferência.
 *
 * @param mode Modo de transferência solicitado.
 *
 * @return I2C_OK se mode for reconhecido.
 * @return I2C_ERROR_INVALID_CONFIG se mode não for suportado.
 */
I2cResult i2c_validate_transfer_mode(I2cTransferMode mode);

/**
 * @brief Valida a configuração de timeout.
 *
 * @param timeout Ponteiro para a configuração de timeout.
 *
 * @return I2C_OK se a configuração for válida.
 * @return I2C_ERROR_NULL_POINTER se timeout for NULL.
 * @return I2C_ERROR_TIMEOUT se um timeout habilitado tiver duração zero.
 * @return I2C_ERROR_INVALID_CONFIG se o modo de timeout não for reconhecido.
 */
I2cResult i2c_validate_timeout_config(const I2cTimeoutConfig *timeout);

/**
 * @brief Valida um endereço I2C conforme o modo de endereçamento.
 *
 * @param addr Endereço a validar.
 * @param mode Modo de endereçamento, 7 ou 10 bits.
 *
 * @return I2C_OK se addr couber no modo informado.
 * @return I2C_ERROR_INVALID_ADDRESS se addr ou mode forem inválidos.
 */
I2cResult i2c_validate_address(uint16_t addr, I2cAddressingMode mode);

/**
 * @brief Valida o divisor de clock do barramento I2C.
 *
 * @param clock_div Divisor usado pelo registrador BRW.
 *
 * @return I2C_OK se clock_div for maior que zero.
 * @return I2C_ERROR_INVALID_CLK_DIVISOR se clock_div for zero.
 */
I2cResult i2c_validate_clock_div(uint16_t clock_div);

#endif
