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
