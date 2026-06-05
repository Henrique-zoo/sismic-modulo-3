#ifndef I2C_TIMEOUT_H
#define I2C_TIMEOUT_H

#include "i2c_lib.h"

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Estado em execução de um timeout iniciado pela i2c_lib.
 *
 * Este tipo é interno à biblioteca. As operações bloqueantes criam uma
 * instância com i2c_timeout_start(), consultam a expiração com
 * i2c_timeout_tick() enquanto aguardam flags do periférico e finalizam com
 * i2c_timeout_stop() quando a transação termina.
 */
typedef struct {
    I2cTimeoutMode mode;       /**< Mecanismo de timeout usado por este estado. */
    uint32_t remaining;        /**< Contador restante para timeout de software; não é usado por timers. */
    bool enabled;              /**< true enquanto o timeout está ativo e deve ser verificado. */
} I2cTimeoutState;

/**
 * @brief Cria e inicia um estado de timeout.
 *
 * Para timeouts de software, inicializa o contador interno. Para timeouts por
 * timer, configura e inicia o timer selecionado. Se config for NULL ou se o
 * modo for desabilitado, retorna um estado inativo.
 *
 * @param config Ponteiro para a configuração de timeout.
 *
 * @return Estado de timeout inicializado, ativo apenas quando o modo exige contagem.
 */
I2cTimeoutState i2c_timeout_start(const I2cTimeoutConfig *config);

/**
 * @brief Verifica se um timeout ativo expirou.
 *
 * Em modo software, decrementa o contador restante. Em modo timer, consulta o
 * flag do timer de hardware associado.
 *
 * @param state Ponteiro para o estado de timeout em execução.
 *
 * @return I2C_OK se ainda há tempo restante ou se o timeout está desabilitado.
 * @return I2C_ERROR_NULL_POINTER se state for NULL.
 * @return I2C_ERROR_TIMEOUT se o timeout expirou.
 */
I2cResult i2c_timeout_tick(I2cTimeoutState *state);

/**
 * @brief Para um timeout ativo.
 *
 * Desliga o timer de hardware correspondente, quando aplicável, e marca o
 * estado como inativo. Se state for NULL, a função não faz nada.
 *
 * @param state Ponteiro para o estado que será parado.
 */
void i2c_timeout_stop(I2cTimeoutState *state);

#endif
