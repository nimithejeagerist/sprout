#include <stdio.h>
#include <stdlib.h>
#include "rest.h"
#include "config.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

int main(void) {
    uint32_t now = 5000;

    // starts awake, dozes off in two stages
    rest_init(now);
    CHECK(rest_update(false, now) == REST_AWAKE);
    now += REST_DROWSY_MS - 1;
    CHECK(rest_update(false, now) == REST_AWAKE);
    now += 1;
    CHECK(rest_update(false, now) == REST_DROWSY);
    now += REST_ASLEEP_MS - REST_DROWSY_MS;
    CHECK(rest_update(false, now) == REST_ASLEEP);

    // anyone showing up wakes it immediately, and the timer starts over
    now += 100;
    CHECK(rest_update(true, now) == REST_AWAKE);
    now += REST_DROWSY_MS - 1;
    CHECK(rest_update(false, now) == REST_AWAKE);

    // someone hovering at the edge (flickering in and out) never lets it sleep
    rest_init(now);
    for (int i = 0; i < 1000; i++) {
        now += 500;
        CHECK(rest_update(i % 10 == 0, now) == REST_AWAKE);
    }

    // timer wrap-around is fine
    now = 0xFFFFFFFFu - 1000;
    rest_init(now);
    now += REST_DROWSY_MS;
    CHECK(rest_update(false, now) == REST_DROWSY);

    printf("all passed\n");
    return 0;
}
