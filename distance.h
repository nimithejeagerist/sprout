#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t mm;       // measured distance in millimeters
    uint8_t  status;   // 0 = good reading, anything else = unreliable (see ST's docs)
} distance_reading_t;

// Starts the sensor. Returns 0 on success, or a negative number:
//   -1 sensor not found (wrong or no ID answered on the bus)
//   -2 sensor found but its init failed
//   -3 sensor init ok but ranging would not start
// Blocks for up to about a second while the sensor boots. Call after i2c_bus_init().
int distance_init(void);

// Never blocks. Returns true and fills *out if a NEW reading has arrived since
// the last call, otherwise returns false and leaves *out alone.
bool distance_poll(distance_reading_t *out);
