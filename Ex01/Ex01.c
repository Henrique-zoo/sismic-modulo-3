#include <msp430.h>
#include <stdbool.h>
#include "libs/types.h"
#include "libs/i2c.h"

#define LCD_ADDR 0x27
#define LCD_BL   BIT3

void main() {
    WDTCTL = WDTPW | WDTHOLD;
    i2cConfig();

    while(true) {
        i2cSend(LCD_ADDR, 0x00);
        __delay_cycles(1000000);
        i2cSend(LCD_ADDR, LCD_BL);
        __delay_cycles(1000000);
    }
}
