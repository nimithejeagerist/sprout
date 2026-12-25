#pragma once

#include <stdint.h>

typedef enum {
    EXPR_IDLE = 0,
    EXPR_NOTICE,
    EXPR_CURIOUS,
    EXPR_HAPPY,
    EXPR_LOVE,
    EXPR_SLEEPY,
    EXPR_ASLEEP,
    EXPR_COUNT,
} expression_t;

// Call once, with the current time in ms, after oled_init().
void face_init(uint32_t now_ms);

// Ask for a new expression. The face blends into it smoothly.
void face_set_expression(expression_t e, uint32_t now_ms);

// Advances blinking, glancing and blending to the given time. Never blocks.
void face_update(uint32_t now_ms);

// Draws the current look and sends it to the display, only if it changed.
void face_render(void);
