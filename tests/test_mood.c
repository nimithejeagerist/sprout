#include <stdio.h>
#include <stdlib.h>
#include "mood.h"
#include "config.h"

#define FRAME 33

static uint32_t now;
static zone_t shown;
static int changes;
static zone_t seq[64];
static int seq_n;

static void reset(void) {
    now = 100000; mood_init(now); shown = ZONE_NONE; changes = 0; seq_n = 0;
}
static void run(zone_t raw, int ms) {
    for (int t = 0; t < ms; t += FRAME) {
        now += FRAME;
        zone_t s = mood_update(raw, now);
        if (s != shown) { shown = s; changes++; if (seq_n < 64) seq[seq_n++] = s; }
    }
}
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

int main(void) {
    // 1. walking in: passes through each expression in order, ends on HAPPY
    reset(); run(ZONE_HAPPY, 3000);
    CHECK(shown == ZONE_HAPPY);
    CHECK(seq_n == 3 && seq[0] == ZONE_NOTICE && seq[1] == ZONE_CURIOUS && seq[2] == ZONE_HAPPY);

    // 2. leaving: still HAPPY for a moment, then steps down in order to NONE
    run(ZONE_NONE, 500);
    CHECK(shown == ZONE_HAPPY);
    seq_n = 0; run(ZONE_NONE, 6000);
    CHECK(shown == ZONE_NONE);
    CHECK(seq_n == 3 && seq[0] == ZONE_CURIOUS && seq[1] == ZONE_NOTICE && seq[2] == ZONE_NONE);

    // 3. fidgeting across the HAPPY/CURIOUS edge: at most one change after settling
    reset(); run(ZONE_CURIOUS, 3000); changes = 0;
    for (int i = 0; i < 40; i++) run(i % 2 ? ZONE_CURIOUS : ZONE_HAPPY, 400);
    CHECK(changes <= 1);

    // 4. fidgeting across CURIOUS/NOTICE: no flicker
    reset(); run(ZONE_CURIOUS, 3000); changes = 0;
    for (int i = 0; i < 40; i++) run(i % 2 ? ZONE_NOTICE : ZONE_CURIOUS, 300);
    CHECK(changes <= 1);

    // 5. a quick pass by (0.5 s of NOTICE, then gone) never gets past NOTICE
    reset(); run(ZONE_NOTICE, 500); run(ZONE_NONE, 6000);
    CHECK(shown == ZONE_NONE);
    for (int i = 0; i < seq_n; i++) CHECK(seq[i] >= ZONE_NOTICE);

    // 6. a long stall doesn't teleport the mood
    reset(); now += 60000; zone_t s = mood_update(ZONE_LOVE, now);
    CHECK(s == ZONE_NONE || s == ZONE_NOTICE);

    // 7. staying close long enough reaches LOVE
    reset(); run(ZONE_LOVE, 4000);
    CHECK(shown == ZONE_LOVE);

    printf("all passed\n");
    return 0;
}
