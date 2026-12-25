#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    REST_AWAKE = 0,
    REST_DROWSY,
    REST_ASLEEP,
} rest_state_t;

// Call once at startup. The "nobody around" timer starts now.
void rest_init(uint32_t now_ms);

// Call every frame. Pass true while something is in front of the sensor.
// Anyone showing up wakes it straight away; it only dozes off after a long quiet.
rest_state_t rest_update(bool someone_there, uint32_t now_ms);
