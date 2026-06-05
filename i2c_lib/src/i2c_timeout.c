#include "i2c_lib.h"
#include "i2c_timeout.h"

#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define I2C_TIMEOUT_SMCLK_HZ (1UL << 20)
#define I2C_TIMEOUT_ACLK_HZ  32768UL

static uint16_t timeout_div_bits(I2cTimeoutClockDiv div);
static uint16_t timeout_ticks(const I2cTimeoutConfig *config);

static void start_timer_a0(const I2cTimeoutConfig *config);
static void start_timer_a1(const I2cTimeoutConfig *config);
static void start_timer_b0(const I2cTimeoutConfig *config);

static bool timer_a0_expired(void);
static bool timer_a1_expired(void);
static bool timer_b0_expired(void);

static void stop_timer_a0(void);
static void stop_timer_a1(void);
static void stop_timer_b0(void);

/**
 * @brief Inicializa um estado de timeout.
 *
 * Se o modo estiver desabilitado ou config for NULL, retorna um estado inativo.
 * Para timeout de software, inicializa o contador restante. Para timeout por
 * timer, configura e inicia o timer indicado.
 *
 * @param config Ponteiro para a configuração de timeout.
 *
 * @return Estado de timeout pronto para ser passado a i2c_timeout_tick().
 */
I2cTimeoutState i2c_timeout_start(const I2cTimeoutConfig *config) {
    if (config == NULL) {
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_DISABLED,
            .remaining = 0,
            .enabled = false,
        };
    }

    switch (config->mode) {
    case I2C_TIMEOUT_DISABLED:
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_DISABLED,
            .remaining = 0,
            .enabled = false,
        };

    case I2C_TIMEOUT_SOFTWARE:
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_SOFTWARE,
            .remaining =
                (uint32_t)config->timeout_ms *
                config->software.iterations_per_ms,
            .enabled = true,
        };

    case I2C_TIMEOUT_TIMER_A0:
        start_timer_a0(config);
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_TIMER_A0,
            .remaining = 0,
            .enabled = true,
        };

    case I2C_TIMEOUT_TIMER_A1:
        start_timer_a1(config);
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_TIMER_A1,
            .remaining = 0,
            .enabled = true,
        };

    case I2C_TIMEOUT_TIMER_B0:
        start_timer_b0(config);
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_TIMER_B0,
            .remaining = 0,
            .enabled = true,
        };

    default:
        return (I2cTimeoutState) {
            .mode = I2C_TIMEOUT_DISABLED,
            .remaining = 0,
            .enabled = false,
        };
    }
}

/**
 * @brief Atualiza e verifica um estado de timeout.
 *
 * Em modo software, decrementa state->remaining a cada chamada. Em modo timer,
 * consulta o flag de expiração do timer de hardware configurado.
 *
 * @param state Ponteiro para o estado de timeout.
 *
 * @return I2C_OK se o timeout não expirou ou se está desabilitado.
 * @return I2C_ERROR_NULL_POINTER se state for NULL.
 * @return I2C_ERROR_TIMEOUT se o contador ou timer expirou.
 */
I2cResult i2c_timeout_tick(I2cTimeoutState *state) {
    if (state == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    if (!state->enabled) {
        return I2C_OK;
    }

    switch (state->mode) {
    case I2C_TIMEOUT_DISABLED:
        return I2C_OK;

    case I2C_TIMEOUT_SOFTWARE:
        if (state->remaining == 0) {
            return I2C_ERROR_TIMEOUT;
        }

        state->remaining--;
        return I2C_OK;

    case I2C_TIMEOUT_TIMER_A0:
        return timer_a0_expired() ? I2C_ERROR_TIMEOUT : I2C_OK;

    case I2C_TIMEOUT_TIMER_A1:
        return timer_a1_expired() ? I2C_ERROR_TIMEOUT : I2C_OK;

    case I2C_TIMEOUT_TIMER_B0:
        return timer_b0_expired() ? I2C_ERROR_TIMEOUT : I2C_OK;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Para um timeout ativo.
 *
 * Desliga o timer de hardware associado ao modo do estado, quando houver, e
 * marca o estado como inativo.
 *
 * @param state Ponteiro para o estado que será parado. NULL é aceito e ignorado.
 */
void i2c_timeout_stop(I2cTimeoutState *state) {
    if (state == NULL || !state->enabled) {
        return;
    }

    switch (state->mode) {
    case I2C_TIMEOUT_TIMER_A0:
        stop_timer_a0();
        break;

    case I2C_TIMEOUT_TIMER_A1:
        stop_timer_a1();
        break;

    case I2C_TIMEOUT_TIMER_B0:
        stop_timer_b0();
        break;

    default:
        break;
    }

    state->enabled = false;
}

/**
 * @brief Converte divisor abstrato para bits de controle do timer.
 *
 * @param div Divisor configurado na API de timeout.
 *
 * @return Máscara de bits ID_x correspondente ao divisor.
 */
static uint16_t timeout_div_bits(I2cTimeoutClockDiv div) {
    switch (div) {
    case I2C_TIMEOUT_DIV_1:
        return ID__1;

    case I2C_TIMEOUT_DIV_2:
        return ID__2;

    case I2C_TIMEOUT_DIV_4:
        return ID__4;

    case I2C_TIMEOUT_DIV_8:
        return ID__8;

    default:
        return ID__1;
    }
}

/**
 * @brief Calcula quantos ticks representam o timeout configurado.
 *
 * Usa clock_hz, timeout_ms e o divisor configurado. O resultado é limitado a
 * 16 bits para uso em CCR0.
 *
 * @param config Ponteiro para a configuração de timeout.
 *
 * @return Quantidade de ticks a programar no timer.
 */
static uint16_t timeout_ticks(const I2cTimeoutConfig *config) {
    uint32_t clock_hz = config->timer.clock_source;
    uint32_t div = config->timer.clock_div;

    if (!(clock_hz && div && config->timeout_ms)) {
        return 1;
    }

    uint32_t ticks = ((uint32_t)config->timeout_ms * clock_hz) >> div;

    if (!ticks) {
        ticks = 1;
    }

    if (ticks > 0xFFFFUL) {
        ticks = 0xFFFFUL;
    }

    return (uint16_t)ticks;
}

/**
 * @brief Configura e inicia o Timer_A0 para timeout.
 *
 * @param config Ponteiro para a configuração usada para calcular CCR0 e divisor.
 */
static void start_timer_a0(const I2cTimeoutConfig *config) {
    uint16_t ticks = timeout_ticks(config);
    uint16_t clock_bits =
        config->timer.clock_source == I2C_TIMEOUT_CLK_ACLK
            ? TASSEL__ACLK
            : TASSEL__SMCLK;

    TA0CTL = MC__STOP | TACLR;
    TA0CCTL0 = 0;
    TA0CCR0 = (uint16_t)(ticks - 1u);
    TA0CCTL0 &= ~CCIFG;

    TA0CTL = clock_bits |
        timeout_div_bits(config->timer.clock_div) |
        MC__UP |
        TACLR;
}

/**
 * @brief Configura e inicia o Timer_A1 para timeout.
 *
 * @param config Ponteiro para a configuração usada para calcular CCR0 e divisor.
 */
static void start_timer_a1(const I2cTimeoutConfig *config) {
    uint16_t ticks = timeout_ticks(config);
    uint16_t clock_bits =
        config->timer.clock_source == I2C_TIMEOUT_CLK_ACLK
            ? TASSEL__ACLK
            : TASSEL__SMCLK;

    TA1CTL = MC__STOP | TACLR;
    TA1CCTL0 = 0;
    TA1CCR0 = (uint16_t)(ticks - 1u);
    TA1CCTL0 &= ~CCIFG;

    TA1CTL =
        clock_bits |
        timeout_div_bits(config->timer.clock_div) |
        MC__UP |
        TACLR;
}

/**
 * @brief Configura e inicia o Timer_B0 para timeout.
 *
 * @param config Ponteiro para a configuração usada para calcular CCR0 e divisor.
 */
static void start_timer_b0(const I2cTimeoutConfig *config) {
    uint16_t ticks = timeout_ticks(config);
    uint16_t clock_bits = config->timer.clock_source == I2C_TIMEOUT_CLK_ACLK
            ? TBSSEL__ACLK
            : TBSSEL__SMCLK;

    TB0CTL = MC__STOP | TBCLR;
    TB0CCTL0 = 0;
    TB0CCR0 = (uint16_t)(ticks - 1u);
    TB0CCTL0 &= ~CCIFG;

    TB0CTL =
        clock_bits |
        timeout_div_bits(config->timer.clock_div) |
        MC__UP |
        TBCLR;
}

/**
 * @brief Verifica o flag de comparação do Timer_A0.
 *
 * @return true se TA0CCTL0 indica expiração; false caso contrário.
 */
static bool timer_a0_expired(void) {
    return (TA0CCTL0 & CCIFG) != 0;
}

/**
 * @brief Verifica o flag de comparação do Timer_A1.
 *
 * @return true se TA1CCTL0 indica expiração; false caso contrário.
 */
static bool timer_a1_expired(void) {
    return (TA1CCTL0 & CCIFG) != 0;
}

/**
 * @brief Verifica o flag de comparação do Timer_B0.
 *
 * @return true se TB0CCTL0 indica expiração; false caso contrário.
 */
static bool timer_b0_expired(void) {
    return (TB0CCTL0 & CCIFG) != 0;
}

/**
 * @brief Para o Timer_A0 e limpa seu flag de comparação.
 */
static void stop_timer_a0(void) {
    TA0CTL = MC__STOP | TACLR;
    TA0CCTL0 = 0;
}

/**
 * @brief Para o Timer_A1 e limpa seu flag de comparação.
 */
static void stop_timer_a1(void) {
    TA1CTL = MC__STOP | TACLR;
    TA1CCTL0 = 0;
}

/**
 * @brief Para o Timer_B0 e limpa seu flag de comparação.
 */
static void stop_timer_b0(void) {
    TB0CTL = MC__STOP | TBCLR;
    TB0CCTL0 = 0;
}
