// Runs on your laptop, no Pico needed:
//   gcc -I. tests/test_behavior.c behavior.c -o /tmp/t && /tmp/t
#include <stdio.h>
#include <assert.h>
#include "behavior.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

int main(void) {
    // too close to measure: bad readings while in LOVE are held much longer
    behavior_init();
    behavior_update(50, 0);
    for (int i = 0; i < 19; i++) CHECK(behavior_update(23, 2) == ZONE_LOVE);
    CHECK(behavior_update(23, 2) == ZONE_NONE);         // 20th bad reading
    CHECK(behavior_update(1000, 0) == ZONE_NONE);       // far away
    CHECK(behavior_update(700,  0) == ZONE_NOTICE);
    CHECK(behavior_update(400,  0) == ZONE_CURIOUS);
    CHECK(behavior_update(200,  0) == ZONE_HAPPY);
    CHECK(behavior_update(50,   0) == ZONE_LOVE);

    // hysteresis: hovering around the 120 mm edge must not flicker
    behavior_init();
    CHECK(behavior_update(100, 0) == ZONE_LOVE);
    CHECK(behavior_update(125, 0) == ZONE_LOVE);        // past edge, inside margin
    CHECK(behavior_update(118, 0) == ZONE_LOVE);
    CHECK(behavior_update(155, 0) == ZONE_HAPPY);       // clearly past the margin
    CHECK(behavior_update(125, 0) == ZONE_HAPPY);       // back inside margin, stays
    CHECK(behavior_update(80,  0) == ZONE_LOVE);

    // lost target: needs several bad readings in a row
    behavior_init();
    behavior_update(200, 0);
    for (int i = 0; i < 4; i++) CHECK(behavior_update(0, 2) == ZONE_HAPPY);
    CHECK(behavior_update(0, 2) == ZONE_NONE);          // 5th bad reading
    behavior_update(200, 0);
    behavior_update(0, 2);
    behavior_update(0, 2);
    behavior_update(210, 0);                            // good reading resets the count
    for (int i = 0; i < 4; i++) behavior_update(0, 2);
    CHECK(behavior_update(215, 0) == ZONE_HAPPY);

    printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures != 0;
}
