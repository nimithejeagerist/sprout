#pragma once

#include <stdint.h>

// Call once, with the current time in ms, after oled_init().
void face_init(uint32_t now_ms);

// Advances the animation to the given time. Never blocks.
void face_update(uint32_t now_ms);

// Draws the current pose and sends it to the display, only if it changed.
void face_render(void);
