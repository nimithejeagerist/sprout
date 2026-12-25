#include <stdio.h>
#include "pico/stdlib.h"
#include "i2c_bus.h"
#include "oled.h"
#include "face.h"
#include "distance.h"
#include "behavior.h"
#include "mood.h"

#define FRAME_MS 33     // about 30 frames per second

// Each smoothed zone maps to an expression (love borrows happy for now).
static expression_t expression_for(zone_t z) {
    switch (z) {
        case ZONE_NOTICE:  return EXPR_NOTICE;
        case ZONE_CURIOUS: return EXPR_CURIOUS;
        case ZONE_HAPPY:
        case ZONE_LOVE:    return EXPR_HAPPY;
        default:           return EXPR_IDLE;
    }
}

int main(void) {
    stdio_init_all();
    i2c_bus_init();
    sleep_ms(500);
    oled_init();

    int sensor_err = distance_init();
    bool sensor_ok = (sensor_err == 0);
    printf("distance_init: %d\n", sensor_err);

    uint32_t now = to_ms_since_boot(get_absolute_time());
    behavior_init();
    mood_init(now);
    face_init(now);
    absolute_time_t next_frame = get_absolute_time();

    zone_t raw = ZONE_NONE;
    zone_t shown = ZONE_NONE;

    while (true) {
        now = to_ms_since_boot(get_absolute_time());

        distance_reading_t d;
        if (sensor_ok && distance_poll(&d)) {
            zone_t z = behavior_update(d.mm, d.status);
            if (z != raw) {
                raw = z;
                printf("zone: %-7s (status=%u, %u mm)\n", zone_name(raw), d.status, d.mm);
            }
        }

        zone_t s = mood_update(raw, now);
        if (s != shown) {
            shown = s;
            printf("   face: %-7s (mood %d)\n", zone_name(shown), mood_level());
        }
        face_set_expression(expression_for(shown), now);

        face_update(now);
        face_render();

        next_frame = delayed_by_ms(next_frame, FRAME_MS);
        sleep_until(next_frame);
    }
}
