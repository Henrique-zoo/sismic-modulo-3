#include <msp430.h>
#include "types.h"

void i2cConfig() {
    UCB0CTL1  =  UCSWRST;           // Aplica o reset
    UCB0CTL1 |=  UCSSEL__SMCLK;     // Configura o clock
    UCB0CTL0  =  UCMODE_3 | UCMST;  // Mestre I2C
    P3SEL    |=  BIT0 | BIT1;       // Configura SDA e SCL da USCI-B0
    UCB0BRW   =  10;                // Clock 1M/10 = @100kHz
    UCB0CTL1 &= ~UCSWRST;
}

u8 i2cSend(u8 addr, u8 byte) {
    UCB0I2CSA = addr;
    UCB0CTL1 |= UCTR | UCTXSTT;
    while(!(UCB0IFG & UCTXIFG));
    UCB0TXBUF = byte;
    while(UCB0CTL1 & UCTXSTT);
    UCB0CTL1 |= UCTXSTP;        // Pede o stop
    while(UCB0CTL1 & UCTXSTP);  // Espera enviar o stop

    return (UCB0IFG & UCNACKIFG);
}
