#include "behavior.h"
#include "config.h"

// Where each zone ends, closest zone first. ZONE_NONE has no end.
static const int zone_end_mm[] = {
    ZONE_LOVE_MM,
    ZONE_HAPPY_MM,
    ZONE_CURIOUS_MM,
    ZONE_NOTICE_MM,
    0x7FFFFFFF,
};

static zone_t current = ZONE_NONE;
static int    bad_in_a_row = 0;

static int zone_start_mm(zone_t z) {
    return (z == ZONE_LOVE) ? 0 : zone_end_mm[z - 1];
}

// Which zone a distance falls in, ignoring hysteresis.
static zone_t zone_for(int mm) {
    for (int z = ZONE_LOVE; z < ZONE_NONE; z++) {
        if (mm < zone_end_mm[z]) {
            return (zone_t)z;
        }
    }
    return ZONE_NONE;
}

void behavior_init(void) {
    current = ZONE_NONE;
    bad_in_a_row = 0;
}

zone_t behavior_update(uint16_t mm, uint8_t status) {
    if (status != 0) {
        // No usable target. Only believe "nobody is there" after several in a row,
        // and wait longer if the last thing we saw was right up against the sensor
        // (too close to measure looks the same as nothing there).
        int needed = (current == ZONE_LOVE) ? LOST_READINGS_CLOSE : LOST_READINGS_NEEDED;
        if (++bad_in_a_row >= needed) {
            current = ZONE_NONE;
        }
        return current;
    }    
    bad_in_a_row = 0;

    // Stay in the current zone until we are clearly past its edge.
    int lo = zone_start_mm(current) - ZONE_HYSTERESIS_MM;
    int hi = zone_end_mm[current]   + ZONE_HYSTERESIS_MM;
    if (current != ZONE_NONE && (int)mm >= lo && (int)mm < hi) {
        return current;
    }
    if (current == ZONE_NONE && (int)mm >= zone_end_mm[ZONE_NOTICE] - ZONE_HYSTERESIS_MM) {
        return current;                       // just outside the notice edge, stay quiet
    }

    current = zone_for(mm);
    return current;
}

const char *zone_name(zone_t z) {
    switch (z) {
        case ZONE_LOVE:    return "LOVE";
        case ZONE_HAPPY:   return "HAPPY";
        case ZONE_CURIOUS: return "CURIOUS";
        case ZONE_NOTICE:  return "NOTICE";
        default:           return "NONE";
    }
}
