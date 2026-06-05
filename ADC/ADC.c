#include <msp430.h>
#include <stdint.h>
#include <stdbool.h>

void main(void) {
    volatile uint8_t x;
    
    WDTCTL = WDTPW | WDTHOLD;

    ADC12CTL0 = 0;              // garante que ENC = 0
    ADC12CTL0 |= ADC12SHT0_1;   // Pulso de 8 batidas
    ADC12CTL1 = ADC12SHS_0  |   // Trigger => SC
                ADC12SHP    |   // Usa timer interno
                ADC12SSEL_3 |   // Usa o SMCLK
                ADC12CONSEQ_0;  // single channel
    ADC12CTL2 =  ADC12RES_1;    // 10 bits

    P6SEL |= BIT0 | BIT4;       // Configura P6.0 no ADC
    ADC12MCTL0 = 0;             // INCH = P6.0

    while (true) {
        ADC12CTL0 |= ADC12ENC;
        ADC12CTL0 |= ADC12SC;   // Gera um pulso no
        ADC12CTL0 &= ~ADC12SC;  // start conversion

        while(!(ADC12IFG & BIT0));
        x = ADC12MEM0;
    }
}
