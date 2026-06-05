#include "i2c_lib.h"
#include "i2c_validate.h"
#include "i2c_internal.h"

#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>

#define I2C_P4_PIN_MASK(pin) ((uint8_t)(1u << (uint8_t)(pin)))

static I2cResult config_module_pins(const I2cModuleConfig *module_conf, bool use_internal_resistor);
static I2cResult config_b0_pins(bool use_internal_resistor);
static I2cResult config_b1_pins(const I2cB1Config *config, bool use_internal_resistor);
static I2cResult config_b1_default_pins(bool use_internal_resistor);
static I2cResult config_b1_mapped_pins(const I2cB1MappedPins *pins, bool use_internal_resistor);

static I2cResult config_role(I2cModuleKind module, const I2cRole *role);
static I2cResult config_as_master(I2cModuleKind module, const I2cRoleData *data);
static I2cResult config_as_slave(I2cModuleKind module, const I2cRoleData *data);

static I2cResult config_transfer_mode(I2cModuleKind module, I2cTransferMode mode);

static inline void hold_module_in_reset(I2cModuleKind module);
static inline void release_module_from_reset(I2cModuleKind module);
static inline void set_i2c_mode(I2cModuleKind module);

static inline void set_master_mode(I2cModuleKind module);
static inline void set_slave_mode(I2cModuleKind module);

static I2cResult set_clock_source(I2cModuleKind module, I2cClockSource clock);
static inline void set_clock_div(I2cModuleKind module, uint16_t clock_div);

static inline void set_slave_addressing_mode(I2cModuleKind module, I2cAddressingMode mode);
static inline void set_own_addressing_mode(I2cModuleKind module, I2cAddressingMode mode);
static inline void set_own_address(I2cModuleKind module, uint16_t addr);

static inline void clear_i2c_interrupts(I2cModuleKind module);
static inline void enable_i2c_interrupts(I2cModuleKind module);

static void set_p4_map_function(I2cPortMappedPin pin, uint8_t function);

/**
 * @brief Aplica a configuração I2C no hardware e inicializa o handle.
 *
 * Mantém o módulo em reset, configura modo I2C, pinos, role, clock e modo de
 * transferência, libera o módulo e copia a configuração para o handle.
 *
 * @param handle Ponteiro para o handle que será inicializado.
 * @param config Ponteiro para a configuração que será aplicada.
 *
 * @return I2C_OK se a inicialização terminar com sucesso.
 * @return I2C_ERROR_NULL_POINTER se handle ou config forem NULL.
 * @return Outro I2cResult se a validação ou alguma etapa de configuração falhar.
 */
I2cResult i2c_init(I2cHandle *handle, const I2cConfig *config) {
    I2cModuleKind module;

    if (handle == NULL || config == NULL) {
        return I2C_ERROR_NULL_POINTER;
    }

    I2C_TRY(i2c_validate_config(config));

    module = config->module_conf.kind;

    hold_module_in_reset(module);
    set_i2c_mode(module);

    I2C_TRY(config_module_pins(
        &config->module_conf,
        config->use_internal_resistor
    ));

    I2C_TRY(config_role(module, &config->role));

    I2C_TRY(config_transfer_mode(
        module,
        config->transfer_mode
    ));

    release_module_from_reset(module);

    handle->config = *config;
    handle->initialized = true;

    return I2C_OK;
}

/**
 * @brief Configura os pinos físicos do módulo I2C selecionado.
 *
 * Despacha a configuração de pinos para o USCI_B0 ou USCI_B1.
 *
 * @param module_conf Ponteiro para a configuração do módulo.
 * @param use_internal_resistor Indica se os resistores internos de pull-up serão habilitados.
 *
 * @return I2C_OK se os pinos foram configurados.
 * @return I2C_ERROR_INVALID_MODULE se o módulo não for suportado.
 * @return I2C_ERROR_INVALID_PINS se a configuração de pinos do B1 for inválida.
 */
static I2cResult config_module_pins(const I2cModuleConfig *module_conf, bool use_internal_resistor) {
    switch (module_conf->kind) {
    case I2C_MODULE_B0:
        return config_b0_pins(use_internal_resistor);

    case I2C_MODULE_B1:
        return config_b1_pins(&module_conf->b1, use_internal_resistor);

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Configura os pinos padrão do USCI_B0 para SDA e SCL.
 *
 * Ajusta P3SEL para a função periférica e opcionalmente habilita resistores
 * internos de pull-up.
 *
 * @param use_internal_resistor true para habilitar pull-ups internos em SDA/SCL.
 *
 * @return I2C_OK sempre.
 */
static I2cResult config_b0_pins(bool use_internal_resistor) {
    P3SEL |= BIT0 | BIT1;

    if (use_internal_resistor) {
        P3REN |= BIT0 | BIT1;
        P3OUT |= BIT0 | BIT1;
    } else {
        P3REN &= ~(BIT0 | BIT1);
    }

    return I2C_OK;
}

/**
 * @brief Configura os pinos do USCI_B1.
 *
 * Escolhe entre os pinos padrão do B1 e a configuração por port mapping.
 *
 * @param config Ponteiro para a configuração específica do B1.
 * @param use_internal_resistor true para habilitar pull-ups internos em SDA/SCL.
 *
 * @return I2C_OK se os pinos foram configurados.
 * @return I2C_ERROR_INVALID_PINS se o modo de pinos não for reconhecido.
 */
static I2cResult config_b1_pins(const I2cB1Config *config, bool use_internal_resistor) {
    switch (config->pin_mode) {
    case I2C_B1_PINS_DEFAULT:
        return config_b1_default_pins(use_internal_resistor);

    case I2C_B1_PINS_PORT_MAPPED:
        return config_b1_mapped_pins(&config->pins.mapped, use_internal_resistor);

    default:
        return I2C_ERROR_INVALID_PINS;
    }
}

/**
 * @brief Configura os pinos padrão do USCI_B1 para SDA e SCL.
 *
 * Ajusta P4SEL para a função periférica e opcionalmente habilita resistores
 * internos de pull-up.
 *
 * @param use_internal_resistor true para habilitar pull-ups internos em SDA/SCL.
 *
 * @return I2C_OK sempre.
 */
static I2cResult config_b1_default_pins(bool use_internal_resistor) {
    P4SEL |= BIT1 | BIT2;

    if (use_internal_resistor) {
        P4REN |= BIT1 | BIT2;
        P4OUT |= BIT1 | BIT2;
    } else {
        P4REN &= ~(BIT1 | BIT2);
    }

    return I2C_OK;
}

/**
 * @brief Configura port mapping do USCI_B1 para SDA e SCL.
 *
 * Libera os registradores de mapeamento, associa as funções UCB1SDA/UCB1SCL
 * aos pinos selecionados e então restaura o bloqueio do port mapping.
 *
 * @param pins Ponteiro para os pinos mapeáveis escolhidos.
 * @param use_internal_resistor true para habilitar pull-ups internos nos pinos mapeados.
 *
 * @return I2C_OK se o mapeamento foi aplicado.
 * @return I2C_ERROR_INVALID_PINS se algum pino estiver fora do intervalo suportado.
 */
static I2cResult config_b1_mapped_pins(const I2cB1MappedPins *pins, bool use_internal_resistor) {
    uint8_t sda_mask = I2C_P4_PIN_MASK(pins->sda);
    uint8_t scl_mask = I2C_P4_PIN_MASK(pins->scl);

    // habilita escrita nos registradores de mapeamento
    PMAPPWD = PMAPKEYID;

    set_p4_map_function(pins->sda, PM_UCB1SDA);
    set_p4_map_function(pins->scl, PM_UCB1SCL);

    // desabilita escrita nos registradores de mapeamento
    PMAPPWD = 0;

    P4SEL |= sda_mask | scl_mask;

    if (use_internal_resistor) {
        P4REN |= sda_mask | scl_mask;
        P4OUT |= sda_mask | scl_mask;
    } else {
        P4REN &= ~(sda_mask | scl_mask);
    }

    return I2C_OK;
}

/**
 * @brief Configura a role do módulo I2C.
 *
 * Despacha para a configuração de master ou slave conforme role->kind.
 *
 * @param module Módulo USCI que será configurado.
 * @param role Ponteiro para a role desejada.
 *
 * @return I2C_OK se a role foi configurada.
 * @return I2C_ERROR_INVALID_ROLE se role->kind não for reconhecido.
 * @return Outro I2cResult retornado pela configuração específica da role.
 */
static I2cResult config_role(I2cModuleKind module, const I2cRole *role) {
    switch (role->kind) {
    case I2C_MASTER:
        return config_as_master(module, &role->data);

    case I2C_SLAVE:
        return config_as_slave(module, &role->data);

    default:
        return I2C_ERROR_INVALID_ROLE;
    }
}

/**
 * @brief Configura o módulo para operação como master.
 *
 * Seleciona modo master, fonte de clock, divisor de clock e modo de
 * endereçamento usado para acessar slaves.
 *
 * @param module Módulo USCI que será configurado.
 * @param data Dados de configuração da role master.
 *
 * @return I2C_OK se a configuração master foi aplicada.
 * @return Outro I2cResult se a fonte de clock for inválida.
 */
static I2cResult config_as_master(I2cModuleKind module, const I2cRoleData *data) {
    set_master_mode(module);

    I2C_TRY(set_clock_source(module, data->master.clock));

    set_clock_div(module, data->master.clock_div);
    set_slave_addressing_mode(module, data->master.slave_addressing);

    return I2C_OK;
}

/**
 * @brief Configura o módulo para operação como slave.
 *
 * Seleciona modo slave, define o modo de endereçamento próprio e grava o
 * endereço local do dispositivo.
 *
 * @param module Módulo USCI que será configurado.
 * @param data Dados de configuração da role slave.
 *
 * @return I2C_OK sempre.
 */
static I2cResult config_as_slave(I2cModuleKind module, const I2cRoleData *data) {
    set_slave_mode(module);
    set_own_addressing_mode(module, data->slave.own_addressing);
    set_own_address(module, data->slave.own_addr);

    return I2C_OK;
}

/**
 * @brief Configura interrupções conforme o modo de transferência.
 *
 * No modo polling, desabilita as interrupções I2C usadas pela biblioteca. No
 * modo interrupt, habilita as interrupções básicas de TX, RX e NACK.
 *
 * @param module Módulo USCI que será configurado.
 * @param mode Modo de transferência desejado.
 *
 * @return I2C_OK se o modo foi aplicado.
 * @return I2C_ERROR_INVALID_CONFIG se mode não for reconhecido.
 */
static I2cResult config_transfer_mode(I2cModuleKind module, I2cTransferMode mode) {
    switch (mode) {
    case I2C_TRANSFER_POLLING:
        clear_i2c_interrupts(module);
        return I2C_OK;

    case I2C_TRANSFER_INTERRUPT:
        enable_i2c_interrupts(module);
        return I2C_OK;

    default:
        return I2C_ERROR_INVALID_CONFIG;
    }
}

/**
 * @brief Coloca o módulo USCI em reset.
 *
 * Mantém o periférico parado enquanto seus registradores de configuração são
 * alterados.
 *
 * @param module Módulo USCI que será colocado em reset.
 */
static inline void hold_module_in_reset(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL1 |= UCSWRST;
        break;

    case I2C_MODULE_B1:
        UCB1CTL1 |= UCSWRST;
        break;

    default:
        break;
    }
}

/**
 * @brief Libera o módulo USCI do reset.
 *
 * Permite que o periférico volte a operar depois que a configuração foi
 * gravada.
 *
 * @param module Módulo USCI que será liberado.
 */
static inline void release_module_from_reset(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL1 &= ~UCSWRST;
        break;

    case I2C_MODULE_B1:
        UCB1CTL1 &= ~UCSWRST;
        break;

    default:
        break;
    }
}

/**
 * @brief Seleciona o modo I2C sincronizado no módulo USCI.
 *
 * Ajusta os bits de modo necessários para que o USCI opere como periférico I2C.
 *
 * @param module Módulo USCI que receberá o modo I2C.
 */
static inline void set_i2c_mode(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL0 = UCMODE_3 | UCSYNC;
        break;

    case I2C_MODULE_B1:
        UCB1CTL0 = UCMODE_3 | UCSYNC;
        break;

    default:
        break;
    }
}

/**
 * @brief Configura o módulo USCI como master.
 *
 * @param module Módulo USCI que será configurado.
 */
static inline void set_master_mode(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL0 |= UCMST;
        break;

    case I2C_MODULE_B1:
        UCB1CTL0 |= UCMST;
        break;

    default:
        break;
    }
}

/**
 * @brief Configura o módulo USCI como slave.
 *
 * @param module Módulo USCI que será configurado.
 */
static inline void set_slave_mode(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL0 &= ~UCMST;
        break;

    case I2C_MODULE_B1:
        UCB1CTL0 &= ~UCMST;
        break;

    default:
        break;
    }
}

/**
 * @brief Seleciona a fonte de clock do módulo I2C.
 *
 * Grava os bits UCSSEL correspondentes a SMCLK, ACLK ou UCLKI no módulo
 * selecionado.
 *
 * @param module Módulo USCI que receberá a fonte de clock.
 * @param clock Fonte de clock desejada.
 *
 * @return I2C_OK se a fonte foi aplicada.
 * @return I2C_ERROR_INVALID_CONFIG se clock não for reconhecido.
 */
static I2cResult set_clock_source(I2cModuleKind module, I2cClockSource clock) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0CTL1 &= ~UCSSEL_3;

        switch (clock) {
        case I2C_CLK_SMCLK:
            UCB0CTL1 |= UCSSEL__SMCLK;
            return I2C_OK;

        case I2C_CLK_ACLK:
            UCB0CTL1 |= UCSSEL__ACLK;
            return I2C_OK;

        case I2C_CLK_UCLKI:
            UCB0CTL1 |= UCSSEL__UCLK;
            return I2C_OK;

        default:
            return I2C_ERROR_INVALID_CONFIG;
        }

    case I2C_MODULE_B1:
        UCB1CTL1 &= ~UCSSEL_3;

        switch (clock) {
        case I2C_CLK_SMCLK:
            UCB1CTL1 |= UCSSEL__SMCLK;
            return I2C_OK;

        case I2C_CLK_ACLK:
            UCB1CTL1 |= UCSSEL__ACLK;
            return I2C_OK;

        case I2C_CLK_UCLKI:
            UCB1CTL1 |= UCSSEL__UCLK;
            return I2C_OK;

        default:
            return I2C_ERROR_INVALID_CONFIG;
        }

    default:
        return I2C_ERROR_INVALID_MODULE;
    }
}

/**
 * @brief Programa o divisor de clock BRW.
 *
 * @param module Módulo USCI que receberá o divisor.
 * @param clock_div Valor gravado em UCBxBRW.
 */
static inline void set_clock_div(I2cModuleKind module, uint16_t clock_div) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0BRW = clock_div;
        break;

    case I2C_MODULE_B1:
        UCB1BRW = clock_div;
        break;

    default:
        break;
    }
}

/**
 * @brief Define o modo de endereçamento usado pelo master para acessar slaves.
 *
 * @param module Módulo USCI que será configurado.
 * @param mode Modo de endereçamento de 7 ou 10 bits.
 */
static inline void set_slave_addressing_mode(I2cModuleKind module, I2cAddressingMode mode) {
    switch (module) {
    case I2C_MODULE_B0:
        if (mode == I2C_ADDRESSING_10BIT) {
            UCB0CTL0 |= UCSLA10;
        } else {
            UCB0CTL0 &= ~UCSLA10;
        }
        break;

    case I2C_MODULE_B1:
        if (mode == I2C_ADDRESSING_10BIT) {
            UCB1CTL0 |= UCSLA10;
        } else {
            UCB1CTL0 &= ~UCSLA10;
        }
        break;

    default:
        break;
    }
}

/**
 * @brief Define o modo de endereçamento do endereço próprio do slave.
 *
 * @param module Módulo USCI que será configurado.
 * @param mode Modo de endereçamento de 7 ou 10 bits.
 */
static inline void set_own_addressing_mode(I2cModuleKind module, I2cAddressingMode mode) {
    switch (module) {
    case I2C_MODULE_B0:
        if (mode == I2C_ADDRESSING_10BIT) {
            UCB0CTL0 |= UCA10;
        } else {
            UCB0CTL0 &= ~UCA10;
        }
        break;

    case I2C_MODULE_B1:
        if (mode == I2C_ADDRESSING_10BIT) {
            UCB1CTL0 |= UCA10;
        } else {
            UCB1CTL0 &= ~UCA10;
        }
        break;

    default:
        break;
    }
}

/**
 * @brief Grava o endereço próprio do slave.
 *
 * @param module Módulo USCI que receberá o endereço.
 * @param addr Endereço próprio a gravar no registrador UCBxI2COA.
 */
static inline void set_own_address(I2cModuleKind module, uint16_t addr) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0I2COA = addr;
        break;

    case I2C_MODULE_B1:
        UCB1I2COA = addr;
        break;

    default:
        break;
    }
}

/**
 * @brief Desabilita interrupções I2C do módulo selecionado.
 *
 * Limpa as máscaras de interrupção de TX, RX e NACK usadas pela biblioteca.
 *
 * @param module Módulo USCI que terá interrupções desabilitadas.
 */
static inline void clear_i2c_interrupts(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0IE = 0;
        UCB0IFG = 0;
        break;

    case I2C_MODULE_B1:
        UCB1IE = 0;
        UCB1IFG = 0;
        break;

    default:
        break;
    }
}

/**
 * @brief Habilita interrupções básicas de I2C do módulo selecionado.
 *
 * Liga as interrupções de TX, RX e NACK necessárias para futuras operações por
 * interrupção.
 *
 * @param module Módulo USCI que terá interrupções habilitadas.
 */
static inline void enable_i2c_interrupts(I2cModuleKind module) {
    switch (module) {
    case I2C_MODULE_B0:
        UCB0IFG = 0;
        UCB0IE = UCTXIE | UCRXIE | UCNACKIE;
        break;

    case I2C_MODULE_B1:
        UCB1IFG = 0;
        UCB1IE = UCTXIE | UCRXIE | UCNACKIE;
        break;

    default:
        break;
    }
}

/**
 * @brief Associa uma função de periférico a um pino mapeável da porta 4.
 *
 * Escreve no registrador PxMAP correspondente ao pino informado.
 *
 * @param pin Pino mapeável da porta 4.
 * @param function Código da função periférica que será associada ao pino.
 */
static void set_p4_map_function(I2cPortMappedPin pin, uint8_t function) {
    switch (pin) {
    case I2C_P4_0:
        P4MAP0 = function;
        break;

    case I2C_P4_1:
        P4MAP1 = function;
        break;

    case I2C_P4_2:
        P4MAP2 = function;
        break;

    case I2C_P4_3:
        P4MAP3 = function;
        break;

    case I2C_P4_4:
        P4MAP4 = function;
        break;

    case I2C_P4_5:
        P4MAP5 = function;
        break;

    case I2C_P4_6:
        P4MAP6 = function;
        break;

    case I2C_P4_7:
        P4MAP7 = function;
        break;

    default:
        break;
    }
}
