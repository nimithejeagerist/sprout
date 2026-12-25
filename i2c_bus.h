#pragma once

#include "hardware/i2c.h"

#define I2C_PORT    i2c0
#define I2C_SDA_PIN 4
#define I2C_SCL_PIN 5

// Sets up the shared I2C bus. The OLED and the distance sensor both live on it.
void i2c_bus_init(void);
