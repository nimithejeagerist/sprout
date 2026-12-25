#pragma once

#include <stdint.h>
#include <stdbool.h>

#define OLED_WIDTH    128
#define OLED_HEIGHT   64
#define OLED_BUF_SIZE (OLED_WIDTH * OLED_HEIGHT / 8)

// Powers up and configures the display. Call after i2c_bus_init().
void oled_init(void);

// Sends a full frame to the display. buf must be OLED_BUF_SIZE bytes.
void oled_flush(const uint8_t *buf);

// Turns the panel off or on. The picture is kept while it is off
void oled_power(bool on);
