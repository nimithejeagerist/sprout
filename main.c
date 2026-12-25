#include <stdio.h>
#include "pico/stdlib.h"
#include "i2c_bus.h"
#include "oled.h"
#include "face.h"
#include "distance.h"
#include "behavior.h"
#include "mood.h"
#include "rest.h"

#define FRAME_MS 33          // about 30 frames per second
#define WAKE_MS  1000        // after waking, show at least NOTICE this long (mood needs a moment to catch up)
#define SCREEN_OFF_DELAY_MS 1000   // let the eyes finish closing before the screen turns off

// Each smoothed zone maps to an expression.
static expression_t expression_for(zone_t z) {
    switch (z) {
        case ZONE_NOTICE:  return EXPR_NOTICE;
        case ZONE_CURIOUS: return EXPR_CURIOUS;
        case ZONE_HAPPY:   return EXPR_HAPPY;
        case ZONE_LOVE:    return EXPR_LOVE;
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
    rest_init(now);
    face_init(now);
    absolute_time_t next_frame = get_absolute_time();

    zone_t raw = ZONE_NONE;
    zone_t shown = ZONE_NONE;

    rest_state_t rest = REST_AWAKE;
    bool display_on = true;
    uint32_t asleep_since = 0;
    uint32_t wake_until = 0;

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

        // Dozing off and waking up. With no working sensor we never doze off.
        rest_state_t r = rest_update(raw != ZONE_NONE || !sensor_ok, now);
        if (r != rest) {
            if (r == REST_ASLEEP) {
                asleep_since = now;
            }
            if (r == REST_AWAKE) {
                wake_until = now + WAKE_MS;
                if (!display_on) {
                    oled_power(true);
                    display_on = true;
                }
            }
            printf("   rest: %s\n", r == REST_AWAKE ? "AWAKE" : r == REST_DROWSY ? "DROWSY" : "ASLEEP");
            rest = r;
        }
        if (rest == REST_ASLEEP && display_on && now - asleep_since >= SCREEN_OFF_DELAY_MS) {
            oled_power(false);
            display_on = false;
        }

        expression_t e;
        if (rest == REST_ASLEEP) {
            e = EXPR_ASLEEP;
        } else if (rest == REST_DROWSY) {
            e = EXPR_SLEEPY;
        } else {
            zone_t z = shown;
            if (now < wake_until && z > ZONE_NOTICE) {
                z = ZONE_NOTICE;
            }
            e = expression_for(z);
        }
        face_set_expression(e, now);

        face_update(now);
        face_render();

        next_frame = delayed_by_ms(next_frame, FRAME_MS);
        sleep_until(next_frame);
    }
}
