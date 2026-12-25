#pragma once

// Where each zone ENDS, in millimeters (the zone starts where the closer one ends).
#define ZONE_LOVE_MM      120     // closer than this  -> love
#define ZONE_HAPPY_MM     300     // up to this        -> happy
#define ZONE_CURIOUS_MM   500     // up to this        -> curious
#define ZONE_NOTICE_MM    800     // up to this        -> notice, farther -> none

// A zone is only left once the distance is this far past its edge (stops flicker).
#define ZONE_HYSTERESIS_MM  30

// Bad readings (status != 0) in a row before we decide nobody is there.
#define LOST_READINGS_NEEDED  5
#define LOST_READINGS_CLOSE 20

// ---- Mood: smooths the raw zone so the face doesn't twitch ----
// Mood runs 0 (nobody around) to 1000 (love). It rises quickly when someone
// is close and drains slowly when they step away.
#define MOOD_RISE_PER_S   800    // how fast mood climbs toward the zone's level
#define MOOD_FALL_PER_S   250    // how fast mood drains (slower = lingers longer)
#define MOOD_HOLD_MS      400    // after the face changes, wait this long before changing again
#define MOOD_HYSTERESIS    60    // mood must drop this far below a band's edge to leave it

// ---- Rest: how long with nobody around before Sprout dozes off ----
// Short while testing. For the desk, something like 120000 and 600000 (2 and 10 minutes).
#define REST_DROWSY_MS   20000    // nobody for this long -> sleepy eyes
#define REST_ASLEEP_MS   40000    // nobody for this long -> eyes close, then the screen turns off
