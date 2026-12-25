#pragma once

#include <stdint.h>

// Ordered from closest to farthest.
typedef enum {
    ZONE_LOVE = 0,
    ZONE_HAPPY,
    ZONE_CURIOUS,
    ZONE_NOTICE,
    ZONE_NONE,
} zone_t;

void behavior_init(void);

// Feed every new sensor reading in. Returns the zone we are in now.
// status 0 = good reading; anything else = no usable target.
zone_t behavior_update(uint16_t mm, uint8_t status);

const char *zone_name(zone_t z);
