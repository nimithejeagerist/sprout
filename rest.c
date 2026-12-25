#include "rest.h"
#include "config.h"

static uint32_t last_seen_ms;

void rest_init(uint32_t now_ms) {
    last_seen_ms = now_ms;
}

rest_state_t rest_update(bool someone_there, uint32_t now_ms) {
    if (someone_there) {
        last_seen_ms = now_ms;
    }
    uint32_t quiet = now_ms - last_seen_ms;
    if (quiet >= REST_ASLEEP_MS) return REST_ASLEEP;
    if (quiet >= REST_DROWSY_MS) return REST_DROWSY;
    return REST_AWAKE;
}
