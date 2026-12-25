#include <stdio.h>
#include "pico/stdlib.h"
#include "i2c_bus.h"
#include "oled.h"
#include "face.h"
#include "distance.h"
#include "behavior.h"

#define FRAME_MS 33     // about 30 frames per second

// For now each zone maps straight to an expression (love borrows happy).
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

    behavior_init();
    face_init(to_ms_since_boot(get_absolute_time()));
    absolute_time_t next_frame = get_absolute_time();
    zone_t zone = ZONE_NONE;

    while (true) {
        distance_reading_t d;
        if (sensor_ok && distance_poll(&d)) {
            zone_t z = behavior_update(d.mm, d.status);
            if (z != zone) {
                zone = z;
                face_set_expression(expression_for(zone), to_ms_since_boot(get_absolute_time()));
                printf("zone: %s   (status=%u, %u mm)\n", zone_name(zone), d.status, d.mm);
            }
        }

        face_update(to_ms_since_boot(get_absolute_time()));
        face_render();

        next_frame = delayed_by_ms(next_frame, FRAME_MS);
        sleep_until(next_frame);
    }
}
