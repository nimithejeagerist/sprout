#include "mood.h"
#include "config.h"

#define MAX_DT_MS 200      // after a long stall, don't jump the mood in one go

// The mood each raw zone pulls toward (0..1000).
static const int level_for_zone[] = {
    [ZONE_LOVE]   = 1000,
    [ZONE_HAPPY]  = 750,
    [ZONE_CURIOUS] = 500,
    [ZONE_NOTICE] = 250,
    [ZONE_NONE]   = 0,
};

// The mood at which a band starts. Targets above sit in the middle of each band.
static const int band_edge[] = {
    [ZONE_LOVE]   = 875,
    [ZONE_HAPPY]  = 625,
    [ZONE_CURIOUS] = 375,
    [ZONE_NOTICE] = 125,
    [ZONE_NONE]   = 0,
};

static int32_t  mood_milli;        // mood * 1000, so slow rates don't round to zero
static zone_t   shown;
static uint32_t last_ms;
static uint32_t last_change_ms;

void mood_init(uint32_t now_ms) {
    mood_milli = 0;
    shown = ZONE_NONE;
    last_ms = now_ms;
    last_change_ms = now_ms - MOOD_HOLD_MS;     // allow a change straight away
}

zone_t mood_update(zone_t raw, uint32_t now_ms) {
    uint32_t dt = now_ms - last_ms;
    last_ms = now_ms;
    if (dt > MAX_DT_MS) {
        dt = MAX_DT_MS;
    }

    // 1. move the mood toward the raw zone's level: fast up, slow down
    int32_t target = level_for_zone[raw] * 1000;
    if (mood_milli < target) {
        mood_milli += (int32_t)(MOOD_RISE_PER_S * dt);
        if (mood_milli > target) mood_milli = target;
    } else if (mood_milli > target) {
        mood_milli -= (int32_t)(MOOD_FALL_PER_S * dt);
        if (mood_milli < target) mood_milli = target;
    }

    // 2. change the shown zone one step at a time, never faster than the hold time
    if (now_ms - last_change_ms >= MOOD_HOLD_MS) {
        int level = mood_milli / 1000;
        if (shown > ZONE_LOVE && level >= band_edge[shown - 1]) {
            shown = (zone_t)(shown - 1);
            last_change_ms = now_ms;
        } else if (shown < ZONE_NONE && level < band_edge[shown] - MOOD_HYSTERESIS) {
            shown = (zone_t)(shown + 1);
            last_change_ms = now_ms;
        }
    }
    return shown;
}

int mood_level(void) {
    return (int)(mood_milli / 1000);
}
