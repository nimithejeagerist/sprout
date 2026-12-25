#pragma once

#include <stdint.h>
#include "behavior.h"

// Call once at startup.
void mood_init(uint32_t now_ms);

// Call every frame with the raw zone from behavior_update().
// Returns the smoothed zone the face should show. It moves one step at a
// time, rises fast, and falls slowly.
zone_t mood_update(zone_t raw, uint32_t now_ms);

// Current mood, 0..1000 (handy for printing and tuning).
int mood_level(void);
