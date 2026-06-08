#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>

volatile uint8_t adc_buffer[100]; //vetor para armazenar os resultados das conversões
volatile uint8_t buffer_index = 0; // indice(ponteiro) do vetor

void config_timer_a(void) {
    TA0CCR0 = 3276;                         // valor de contagem max(ACLK)
    TA0CCTL0 = CCIE;                        // ativa interrupção
    TA0CTL = TASSEL_1 | MC_1 | TACLR;       // ACLK, UP, Clear
}

void config_adc(void) {
    P6SEL |= BIT0;                          // P6.0 canal de entrada analogica

    ADC12CTL0 = ADC12ON | ADC12SHT0_3;      // liga o módulo do periferico ADC12, 32 ciclos de amostragem
    ADC12CTL1 = ADC12CONSEQ_2               // canal unico repetido
              | ADC12SSEL_1                 // ACLK como conversor
              | ADC12SHP;                   // ativa timer interno de amostragem
    ADC12CTL2 = ADC12RES_0;                 // config a resolução ADC para 8 bits
    ADC12MCTL0 = ADC12INCH_0 | ADC12EOS;    // def fim da sequencia de amostragem

    ADC12IE = ADC12IE0;                     // ativa interrupt do ADC
}

int main(void) {
    WDTCTL = WDTPW | WDTHOLD;

    config_timer_a();                       //chama as rotinas
    config_adc();

    __enable_interrupt();                   //ativa a GIE

    while(true) {
        __bis_SR_register(LPM3_bits);      //coloca no modo de baixo consumo
        __no_operation();                  //breaking points
    }
}

#pragma vector = TIMER0_A0_VECTOR
__interrupt void timer_a0_isr(void) {
    ADC12CTL0 |= ADC12ENC | ADC12SC;        //Enable conversor, Inicia o ciclo
}

#pragma vector = ADC12_VECTOR
__interrupt void adc12_isr(void) {
    switch(__even_in_range(ADC12IV, 34)) {
        case ADC12IV_ADC12IFG0: //terminou com sucesso
            adc_buffer[buffer_index] = (uint8_t)ADC12MEM0; //lê o valor digital e converte para 8b
            buffer_index++; //incrementa o ponteiro
            if(buffer_index >= 100) {
                buffer_index = 0;
            }
            ADC12CTL0 &= ~ADC12ENC; //desativa temporariamente a habilitação do conversor ADC
            break;
        default:
            break;
    }
}