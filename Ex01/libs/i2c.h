#ifndef __I2C_H
#define __I2C_H

#include "types.h"

void i2cConfig();
u8 i2cSend(u8 addr, u8 byte);

#endif
