#ifndef I2C_LIB_H
#define I2C_LIB_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Maior endereço aceito no modo de endereçamento I2C de 7 bits.
 */
#define I2C_ADDR_7BIT_MAX   0x7F

/**
 * @brief Maior endereço aceito no modo de endereçamento I2C de 10 bits.
 */
#define I2C_ADDR_10BIT_MAX  0x3FF

/**
 * @brief Capacidade máxima da lista preenchida por i2c_scan().
 *
 * Em endereçamento de 7 bits existem 128 valores possíveis, de 0x00 a 0x7F.
 */
#define I2C_SCAN_MAX_ADDRS  128

/**
 * @brief Resultado padronizado das operações da i2c_lib.
 *
 * Todas as funções públicas da biblioteca retornam um valor desta enumeração.
 * O valor I2C_OK indica sucesso; qualquer outro valor indica que a operação
 * foi interrompida antes de concluir a transação solicitada.
 */
typedef enum {
    I2C_OK = 0,                        /**< Operação concluída com sucesso. */
    I2C_ERROR_NULL_POINTER,            /**< Um ponteiro obrigatório foi passado como NULL. */
    I2C_ERROR_INVALID_CONFIG,          /**< A configuração contém uma combinação inválida ou não suportada. */
    I2C_ERROR_INVALID_MODULE,          /**< O módulo USCI informado não é suportado pela biblioteca. */
    I2C_ERROR_INVALID_PINS,            /**< A configuração de pinos é inválida para o módulo escolhido. */
    I2C_ERROR_INVALID_ROLE,            /**< A role master/slave é inválida ou não é suportada pela operação. */
    I2C_ERROR_INVALID_ADDRESS,         /**< O endereço não cabe no modo de endereçamento configurado. */
    I2C_ERROR_INVALID_CLK_DIVISOR,     /**< O divisor de clock é inválido, normalmente por ser zero. */
    I2C_ERROR_TIMEOUT,                 /**< A operação excedeu o timeout configurado. */
    I2C_ERROR_NACK,                    /**< O dispositivo endereçado respondeu com NACK. */
    I2C_ERROR_BUS_BUSY,                /**< O barramento permaneceu ocupado antes do início da transação. */
    I2C_ERROR_NOT_IMPLEMENTED,         /**< O modo solicitado é válido na API, mas ainda não foi implementado. */
    I2C_ERROR_UNEXPECTED,              /**< Falha inesperada que não se encaixa nas categorias acima. */
} I2cResult;

/**
 * @brief Lista de slaves encontrados por i2c_scan().
 *
 * A lista pertence ao caller. i2c_scan() apenas preenche count e os primeiros
 * count elementos de addrs; os demais elementos não devem ser interpretados.
 */
typedef struct {
    uint8_t count;                         /**< Quantidade de endereços válidos em addrs. */
    uint8_t addrs[I2C_SCAN_MAX_ADDRS];     /**< Endereços I2C encontrados durante o scan. */
} I2cSlaveList;

// =================================================
// *************************************************
// ****  CCCCCC     OOOOO    NN     NN   FFFFFF  ****
// **** CCC  CCC  OOOOOOOOO  NNN    NN   FF      ****
// **** CC        OO     OO  NN N   NN   FF      ****
// **** CC        OO     OO  NN  N  NN   FFFF    ****
// **** CC        OO     OO  NN   N NN   FF      ****
// **** CCC  CCC  OOOOOOOOO  NN    NNN   FF      ****
// ****  CCCCCC     OOOOO    NN     NN   FF      ****
// *************************************************
// =================================================

// ======================================
//              Módulo I2C
// ======================================

/**
 * @brief Módulo USCI usado pela biblioteca para operar o barramento I2C.
 *
 * O MSP430F5529 possui USCI_B0 e USCI_B1. O valor I2C_MODULE_DEFAULT é um
 * valor sentinela; a configuração final validada por i2c_init() deve escolher
 * explicitamente B0 ou B1.
 */
typedef enum {
    I2C_MODULE_DEFAULT = 0,    /**< Valor sentinela; não é aceito como módulo final por i2c_init(). */
    I2C_MODULE_B0,             /**< Usa o periférico USCI_B0. */
    I2C_MODULE_B1,             /**< Usa o periférico USCI_B1. */
} I2cModuleKind;

/**
 * @brief Modo de seleção de pinos para o módulo USCI_B1.
 *
 * O B1 pode usar os pinos padrão do chip ou pinos escolhidos através do
 * recurso de port mapping da porta 4.
 */
typedef enum {
    I2C_B1_PINS_DEFAULT = 0,       /**< Usa SDA em P4.1 e SCL em P4.2. */
    I2C_B1_PINS_PORT_MAPPED,       /**< Usa pinos da porta 4 informados em I2cB1MappedPins. */
} I2cB1PinMode;

/**
 * @brief Pinos da porta 4 que podem receber funções via port mapping.
 *
 * Os valores numéricos correspondem ao índice do bit na porta P4, o que permite
 * gerar máscaras com 1u << pin.
 */
typedef enum {
    I2C_P4_0 = 0,      /**< Pino P4.0. */
    I2C_P4_1 = 1,      /**< Pino P4.1. */
    I2C_P4_2 = 2,      /**< Pino P4.2. */
    I2C_P4_3 = 3,      /**< Pino P4.3. */
    I2C_P4_4 = 4,      /**< Pino P4.4. */
    I2C_P4_5 = 5,      /**< Pino P4.5. */
    I2C_P4_6 = 6,      /**< Pino P4.6. */
    I2C_P4_7 = 7,      /**< Pino P4.7. */
} I2cPortMappedPin;

/**
 * @brief Par de pinos usados pelo USCI_B1 em modo port mapped.
 *
 * SDA e SCL precisam ser pinos diferentes. A validação rejeita valores fora do
 * intervalo I2C_P4_0..I2C_P4_7 e também rejeita SDA igual a SCL.
 */
typedef struct {
    I2cPortMappedPin sda;      /**< Pino da porta 4 que receberá a função UCB1SDA. */
    I2cPortMappedPin scl;      /**< Pino da porta 4 que receberá a função UCB1SCL. */
} I2cB1MappedPins;

/**
 * @brief Configuração específica do módulo USCI_B1.
 *
 * Quando pin_mode for I2C_B1_PINS_DEFAULT, a union pins não é usada. Quando
 * pin_mode for I2C_B1_PINS_PORT_MAPPED, pins.mapped deve conter os pinos de
 * SDA e SCL.
 */
typedef struct {
    I2cB1PinMode pin_mode;     /**< Estratégia de seleção dos pinos do USCI_B1. */

    union {
        I2cB1MappedPins mapped;    /**< Pinos usados quando pin_mode é I2C_B1_PINS_PORT_MAPPED. */
    } pins;                        /**< Dados adicionais do modo de pinos escolhido. */
} I2cB1Config;

/**
 * @brief Configuração do módulo USCI usado pela instância I2C.
 *
 * Para I2C_MODULE_B0 não há dados adicionais. Para I2C_MODULE_B1, o campo b1
 * deve descrever se os pinos serão padrão ou mapeados.
 */
typedef struct {
    I2cModuleKind kind;    /**< Módulo USCI selecionado para a operação I2C. */

    union {
        I2cB1Config b1;   /**< Configuração adicional válida quando kind é I2C_MODULE_B1. */
    };
} I2cModuleConfig;

// ======================================
//              Role I2C
// ======================================

/**
 * @brief Papel do periférico I2C no barramento.
 *
 * A biblioteca aceita configuração master e slave, mas as operações públicas
 * atuais de leitura, escrita e scan são implementadas para uso como master.
 */
typedef enum {
    I2C_ROLE_UNSPECIFIED = 0,   /**< Valor sentinela; não é aceito como role final por i2c_init(). */
    I2C_MASTER,                 /**< O MSP430 inicia transações e controla SCL. */
    I2C_SLAVE,                  /**< O MSP430 responde a um endereço próprio no barramento. */
} I2cRoleKind;

/**
 * @brief Fonte de clock usada pelo master para gerar SCL.
 *
 * Esta opção define os bits UCSSEL do módulo USCI. A frequência efetiva de SCL
 * é determinada pela frequência da fonte selecionada dividida por clock_div.
 */
typedef enum {
    I2C_CLK_SMCLK,      /**< Usa SMCLK como fonte do clock I2C. */
    I2C_CLK_ACLK,       /**< Usa ACLK como fonte do clock I2C. */
    I2C_CLK_UCLKI,      /**< Usa UCLKI como fonte externa do clock I2C. */
} I2cClockSource;

/**
 * @brief Modo de endereçamento I2C.
 *
 * Em modo master, define como os endereços de slaves são interpretados. Em modo
 * slave, define o tamanho do endereço próprio gravado no periférico.
 */
typedef enum {
    I2C_ADDRESSING_7BIT,     /**< Usa endereços de 7 bits, de 0x00 a 0x7F. */
    I2C_ADDRESSING_10BIT,    /**< Usa endereços de 10 bits, de 0x000 a 0x3FF. */
} I2cAddressingMode;

/**
 * @brief Dados específicos da role escolhida.
 *
 * Use o membro master quando I2cRole.kind for I2C_MASTER e o membro slave
 * quando I2cRole.kind for I2C_SLAVE. Ler um membro diferente daquele que foi
 * inicializado não faz sentido para a configuração.
 */
typedef union {
    struct {
        I2cClockSource clock;                    /**< Fonte de clock usada para gerar SCL. */
        uint16_t clock_div;                      /**< Divisor gravado em UCBxBRW; deve ser maior que zero. */
        I2cAddressingMode slave_addressing;      /**< Modo de endereçamento usado para acessar slaves. */
    } master;                                    /**< Dados válidos quando a role é I2C_MASTER. */

    struct {
        uint16_t own_addr;                       /**< Endereço próprio respondido quando o módulo opera como slave. */
        I2cAddressingMode own_addressing;        /**< Modo de endereçamento do endereço próprio. */
    } slave;                                     /**< Dados válidos quando a role é I2C_SLAVE. */
} I2cRoleData;

/**
 * @brief Configuração de role master ou slave.
 *
 * O campo kind define qual membro da union data será usado pela inicialização.
 */
typedef struct {
    I2cRoleKind kind;    /**< Role escolhida para o periférico I2C. */
    I2cRoleData data;    /**< Dados específicos da role escolhida. */
} I2cRole;

// ======================================
//             Transfer Mode
// ======================================

/**
 * @brief Estratégia usada para concluir as transferências I2C.
 *
 * O modo polling executa a transação aguardando flags do periférico em laços
 * curtos protegidos por timeout. O modo interrupt prepara as interrupções, mas
 * algumas operações públicas ainda podem retornar I2C_ERROR_NOT_IMPLEMENTED.
 */
typedef enum {
    I2C_TRANSFER_POLLING,      /**< Transferência síncrona por consulta de flags. */
    I2C_TRANSFER_INTERRUPT,    /**< Transferência orientada a interrupções. */
} I2cTransferMode;

// ======================================
//               Timeout
// ======================================

/**
 * @brief Mecanismo usado para limitar a espera por flags do periférico.
 */
typedef enum {
    I2C_TIMEOUT_DISABLED,      /**< Não limita a espera; laços podem bloquear indefinidamente. */
    I2C_TIMEOUT_SOFTWARE,      /**< Usa contador decrementado a cada chamada de verificação. */
    I2C_TIMEOUT_TIMER_A0,      /**< Usa o Timer_A0 como fonte de expiração. */
    I2C_TIMEOUT_TIMER_A1,      /**< Usa o Timer_A1 como fonte de expiração. */
    I2C_TIMEOUT_TIMER_B0,      /**< Usa o Timer_B0 como fonte de expiração. */
} I2cTimeoutMode;

/**
 * @brief Fonte de clock usada pelos timers de timeout.
 *
 * Os valores armazenados representam ticks aproximados por milissegundo para
 * cada clock padrão: ACLK em 32768 Hz e SMCLK em 1048576 Hz. Eles são usados
 * no cálculo de CCR0 dos timers de timeout.
 */
typedef enum {
    I2C_TIMEOUT_CLK_ACLK  = 33UL,      /**< Aproximação de 32768 Hz / 1000. */
    I2C_TIMEOUT_CLK_SMCLK = 1049UL,    /**< Aproximação de 1048576 Hz / 1000. */
} I2cTimeoutClockSource;

/**
 * @brief Divisor aplicado ao clock do timer de timeout.
 *
 * Os valores numéricos foram escolhidos para também representar o deslocamento
 * usado no cálculo interno de ticks: dividir por 1, 2, 4 ou 8 equivale a
 * deslocar por 0, 1, 2 ou 3 bits.
 */
typedef enum {
    I2C_TIMEOUT_DIV_1 = 0,     /**< Timer sem divisão adicional. */
    I2C_TIMEOUT_DIV_2 = 1,     /**< Timer com divisor 2. */
    I2C_TIMEOUT_DIV_4 = 2,     /**< Timer com divisor 4. */
    I2C_TIMEOUT_DIV_8 = 3,     /**< Timer com divisor 8. */
} I2cTimeoutClockDiv;

/**
 * @brief Configuração de timeout das operações bloqueantes.
 *
 * timeout_ms define a duração desejada. Em timeout de software, software deve
 * conter a calibração do contador. Em timeout por timer, timer escolhe a fonte
 * de clock e o divisor usados para calcular o valor de comparação.
 */
typedef struct {
    I2cTimeoutMode mode;       /**< Mecanismo de timeout selecionado. */
    uint16_t timeout_ms;       /**< Duração máxima esperada, em milissegundos. */

    union {
        struct {
            uint32_t iterations_per_ms;     /**< Quantas iterações do laço equivalem a 1 ms. */
        } software;                         /**< Dados válidos quando mode é I2C_TIMEOUT_SOFTWARE. */
        struct {
            I2cTimeoutClockSource clock_source;   /**< Clock usado pelo timer de hardware. */
            I2cTimeoutClockDiv clock_div;          /**< Divisor aplicado ao clock do timer. */
        } timer;                                  /**< Dados válidos quando mode usa Timer_A0, Timer_A1 ou Timer_B0. */
    };
} I2cTimeoutConfig;

/**
 * @brief Configuração completa de uma instância I2C.
 *
 * Esta struct concentra a seleção do módulo, a role, a estratégia de
 * transferência, o timeout e a escolha de resistores internos. Ela é validada
 * por i2c_init() antes de ser copiada para I2cHandle.
 */
typedef struct {
    I2cModuleConfig module_conf;     /**< Módulo USCI e pinos usados pela instância. */
    I2cRole role;                    /**< Role master/slave e seus parâmetros. */
    I2cTransferMode transfer_mode;   /**< Estratégia de transferência usada nas operações. */
    I2cTimeoutConfig timeout;        /**< Configuração de timeout dos laços de espera. */
    bool use_internal_resistor;      /**< true para habilitar pull-ups internos nos pinos SDA/SCL. */
} I2cConfig;

/**
 * @brief Estado de uma instância inicializada da i2c_lib.
 *
 * O handle guarda uma cópia da configuração aplicada ao hardware e a flag que
 * indica se i2c_init() já foi chamada com sucesso. As demais funções públicas
 * esperam receber um handle inicializado.
 */
typedef struct {
    I2cConfig config;     /**< Configuração efetivamente aplicada ao periférico. */
    bool initialized;     /**< true depois que i2c_init() conclui com I2C_OK. */
} I2cHandle;

// ===============================================
//          Construtores de I2cModuleConfig
// ===============================================

/**
 * @brief Cria uma configuração para usar o módulo USCI_B0.
 *
 * @return I2cModuleConfig com kind igual a I2C_MODULE_B0.
 */
#define I2C_MODULE_B0_CONFIG() \
    ((I2cModuleConfig){        \
        .kind = I2C_MODULE_B0, \
    })

/**
 * @brief Cria uma configuração para usar o USCI_B1 nos pinos padrão.
 *
 * Os pinos padrão do B1 são SDA em P4.1 e SCL em P4.2.
 *
 * @return I2cModuleConfig com kind igual a I2C_MODULE_B1 e pinos padrão.
 */
#define I2C_MODULE_B1_DEFAULT_CONFIG()       \
    ((I2cModuleConfig){                      \
        .kind = I2C_MODULE_B1,               \
        .b1 = {                              \
            .pin_mode = I2C_B1_PINS_DEFAULT, \
        },                                   \
    })

/**
 * @brief Cria uma configuração para usar o USCI_B1 com port mapping.
 *
 * @param sda_pin Pino da porta 4 que receberá a função UCB1SDA.
 * @param scl_pin Pino da porta 4 que receberá a função UCB1SCL.
 *
 * @return I2cModuleConfig com kind igual a I2C_MODULE_B1 e pinos mapeados.
 */
#define I2C_MODULE_B1_MAPPED_CONFIG(sda_pin, scl_pin) \
    ((I2cModuleConfig){                               \
        .kind = I2C_MODULE_B1,                        \
        .b1 = {                                       \
            .pin_mode = I2C_B1_PINS_PORT_MAPPED,      \
            .pins.mapped = {                          \
                .sda = (sda_pin),                     \
                .scl = (scl_pin),                     \
            },                                        \
        },                                            \
    })

// ===============================================
//             Construtores de I2cRole
// ===============================================

/**
 * @brief Cria uma configuração de role master.
 *
 * @param clk_src Fonte de clock usada para gerar SCL.
 * @param div Divisor gravado em UCBxBRW; deve ser maior que zero.
 * @param addr_mode Modo de endereçamento usado para acessar slaves.
 *
 * @return I2cRole configurada como I2C_MASTER.
 */
#define I2C_MASTER_CONFIG(clk_src, div, addr_mode) \
    ((I2cRole){                                    \
        .kind = I2C_MASTER,                        \
        .data.master = {                           \
            .clock = (clk_src),                    \
            .clock_div = (div),                    \
            .slave_addressing = (addr_mode),       \
        },                                         \
    })

/**
 * @brief Cria uma configuração de role slave.
 *
 * @param addr Endereço próprio ao qual o módulo responderá.
 * @param addr_mode Modo de endereçamento do endereço próprio.
 *
 * @return I2cRole configurada como I2C_SLAVE.
 */
#define I2C_SLAVE_CONFIG(addr, addr_mode)     \
    ((I2cRole){                              \
        .kind = I2C_SLAVE,                   \
        .data.slave = {                      \
            .own_addr = (addr),              \
            .own_addressing = (addr_mode),   \
        },                                   \
    })

// ===============================================
//           Construtores de I2cTimeoutConfig
// ===============================================

/**
 * @brief Cria uma configuração sem timeout.
 *
 * @return I2cTimeoutConfig com mode igual a I2C_TIMEOUT_DISABLED.
 */
#define I2C_TIMEOUT_DISABLED_CONFIG() \
    ((I2cTimeoutConfig){              \
        .mode = I2C_TIMEOUT_DISABLED, \
        .timeout_ms = 0,              \
    })

/**
 * @brief Cria uma configuração de timeout por contador de software.
 *
 * @param ms Duração nominal do timeout em milissegundos.
 *
 * @return I2cTimeoutConfig com mode igual a I2C_TIMEOUT_SOFTWARE.
 */
#define I2C_TIMEOUT_SOFTWARE_CONFIG(ms) \
    ((I2cTimeoutConfig){                \
        .mode = I2C_TIMEOUT_SOFTWARE,   \
        .timeout_ms = (ms),             \
    })

/**
 * @brief Cria uma configuração de timeout usando Timer_A0.
 *
 * @param ms Duração nominal do timeout em milissegundos.
 *
 * @return I2cTimeoutConfig com mode igual a I2C_TIMEOUT_TIMER_A0.
 */
#define I2C_TIMEOUT_TIMER_A0_CONFIG(ms) \
    ((I2cTimeoutConfig){                \
        .mode = I2C_TIMEOUT_TIMER_A0,   \
        .timeout_ms = (ms),             \
    })

/**
 * @brief Cria uma configuração de timeout usando Timer_A1.
 *
 * @param ms Duração nominal do timeout em milissegundos.
 *
 * @return I2cTimeoutConfig com mode igual a I2C_TIMEOUT_TIMER_A1.
 */
#define I2C_TIMEOUT_TIMER_A1_CONFIG(ms) \
    ((I2cTimeoutConfig){                \
        .mode = I2C_TIMEOUT_TIMER_A1,   \
        .timeout_ms = (ms),             \
    })

/**
 * @brief Cria uma configuração de timeout usando Timer_B0.
 *
 * @param ms Duração nominal do timeout em milissegundos.
 *
 * @return I2cTimeoutConfig com mode igual a I2C_TIMEOUT_TIMER_B0.
 */
#define I2C_TIMEOUT_TIMER_B0_CONFIG(ms) \
    ((I2cTimeoutConfig){                \
        .mode = I2C_TIMEOUT_TIMER_B0,   \
        .timeout_ms = (ms),             \
    })

// ===============================================
//           Construtores de I2cConfig
// ===============================================

/**
 * @brief Cria uma configuração I2C completa.
 *
 * @param module Configuração de módulo e pinos.
 * @param role_config Configuração da role master ou slave.
 * @param transfer Modo de transferência.
 * @param timeout_config Configuração de timeout.
 * @param internal_resistor true para habilitar pull-ups internos em SDA/SCL.
 *
 * @return I2cConfig pronta para ser validada por i2c_init().
 */
#define I2C_CONFIG(module, role_config, transfer, timeout_config, internal_resistor) \
    ((I2cConfig){                                                                  \
        .module_conf = (module),                                                   \
        .role = (role_config),                                                     \
        .transfer_mode = (transfer),                                               \
        .timeout = (timeout_config),                                               \
        .use_internal_resistor = (internal_resistor),                              \
    })

// ===============================================
//              Configurações padrão
// ===============================================

/**
 * @brief Cria a configuração master padrão da biblioteca.
 *
 * Usa USCI_B0, master em endereçamento de 7 bits, transferência por polling,
 * timeout de software de 10 ms e resistores internos desabilitados. O divisor
 * de clock é 10, adequado para SCL de 100 kHz quando SMCLK está em 1 MHz.
 *
 * @return I2cConfig master padrão.
 */
#define I2C_DEFAULT_MASTER_CONFIG()                                 \
    I2C_CONFIG(                                                     \
        I2C_MODULE_B0_CONFIG(),                                     \
        I2C_MASTER_CONFIG(I2C_CLK_SMCLK, 10, I2C_ADDRESSING_7BIT),  \
        I2C_TRANSFER_POLLING,                                       \
        I2C_TIMEOUT_SOFTWARE_CONFIG(10),                            \
        false                                                       \
    )

/**
 * @brief Cria a configuração slave padrão da biblioteca.
 *
 * Usa USCI_B0, slave em endereçamento de 7 bits, transferência por polling,
 * timeout de software de 10 ms e resistores internos desabilitados.
 *
 * @param addr Endereço próprio do slave.
 *
 * @return I2cConfig slave padrão.
 */
#define I2C_DEFAULT_SLAVE_CONFIG(addr)                  \
    I2C_CONFIG(                                         \
        I2C_MODULE_B0_CONFIG(),                         \
        I2C_SLAVE_CONFIG((addr), I2C_ADDRESSING_7BIT),  \
        I2C_TRANSFER_POLLING,                           \
        I2C_TIMEOUT_SOFTWARE_CONFIG(10),                \
        false                                           \
    )

// ===============================================
//              Construtor de I2cHandle
// ===============================================

/**
 * @brief Cria um handle explicitamente não inicializado.
 *
 * O handle resultante deve ser passado para i2c_init() antes de qualquer
 * operação de leitura, escrita ou scan.
 *
 * @return I2cHandle com configuração zerada e initialized igual a false.
 */
#define I2C_HANDLE_UNINIT()        \
    ((I2cHandle){                  \
        .config = { 0 },           \
        .initialized = false,      \
    })

/**
 * @brief Inicializa o periférico I2C com a configuração informada.
 *
 * A função valida a configuração, coloca o módulo USCI escolhido em reset,
 * configura pinos, modo master/slave, clock, endereçamento e modo de
 * transferência, e então libera o módulo para operação. Ao final, copia
 * config para handle e marca o handle como inicializado.
 *
 * @param handle Ponteiro para o handle que receberá a configuração ativa.
 * @param config Ponteiro para a configuração I2C que será aplicada.
 *
 * @return I2C_OK se a inicialização foi concluída.
 * @return I2C_ERROR_NULL_POINTER se handle ou config forem NULL.
 * @return Outro I2cResult caso algum campo de config seja inválido.
 */
I2cResult i2c_init(I2cHandle *handle, const I2cConfig *config);

/**
 * @brief Envia um byte para um dispositivo I2C.
 *
 * Usa o módulo, a role e o modo de transferência armazenados em handle.
 * Atualmente a operação de envio é suportada apenas quando o handle está
 * configurado como master.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço do dispositivo de destino, em 7 ou 10 bits conforme a configuração.
 * @param byte Byte que será transmitido.
 *
 * @return I2C_OK se o byte foi enviado e o STOP foi concluído.
 * @return I2C_ERROR_NACK se o slave não reconheceu a transação.
 * @return I2C_ERROR_NOT_IMPLEMENTED se o modo/role solicitado ainda não existe.
 * @return Outro I2cResult em caso de handle, endereço, módulo ou configuração inválida.
 */
I2cResult i2c_send(const I2cHandle *handle, uint16_t addr, uint8_t byte);

/**
 * @brief Lê bytes de um dispositivo I2C para um buffer fornecido pelo caller.
 *
 * A função não aloca memória e não retorna arrays por valor. O caller mantém
 * a posse de buffer e deve garantir que ele tenha pelo menos len bytes válidos.
 * Se len for zero, a função retorna I2C_OK sem acessar buffer.
 *
 * @param handle Ponteiro para um handle I2C inicializado.
 * @param addr Endereço do dispositivo de origem, em 7 ou 10 bits conforme a configuração.
 * @param buffer Buffer onde os bytes recebidos serão escritos.
 * @param len Quantidade de bytes a ler.
 *
 * @return I2C_OK se todos os bytes foram lidos.
 * @return I2C_ERROR_NULL_POINTER se buffer for NULL e len for maior que zero.
 * @return I2C_ERROR_NACK se o slave não reconheceu a transação.
 * @return I2C_ERROR_NOT_IMPLEMENTED se o modo/role solicitado ainda não existe.
 * @return Outro I2cResult em caso de handle, endereço, módulo ou configuração inválida.
 */
I2cResult i2c_read(const I2cHandle *handle, uint16_t addr, uint8_t *buffer, size_t len);

/**
 * @brief Faz scan do barramento I2C e lista os endereços encontrados.
 *
 * A lista é preenchida no objeto fornecido pelo caller. NACK durante o probe
 * de um endereço é tratado como "nenhum dispositivo nesse endereço", não como
 * erro fatal da varredura. Atualmente o scan suporta endereçamento de 7 bits.
 *
 * @param handle Ponteiro para um handle I2C inicializado e configurado como master.
 * @param list Ponteiro para a lista que receberá count e os endereços encontrados.
 *
 * @return I2C_OK se a varredura terminou sem erro fatal.
 * @return I2C_ERROR_NULL_POINTER se list for NULL.
 * @return I2C_ERROR_INVALID_ROLE se handle não estiver configurado como master.
 * @return I2C_ERROR_INVALID_CONFIG se o scan solicitado não for suportado.
 * @return Outro I2cResult em caso de erro de barramento, módulo ou handle.
 */
I2cResult i2c_scan(const I2cHandle *handle, I2cSlaveList *list);

#endif
