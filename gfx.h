#pragma once

#include <stdint.h>
#include <stdbool.h>

// A 1-bit canvas the same size as the OLED. Draw here, then flush with oled_flush().

void gfx_clear(void);
void gfx_pixel(int x, int y, bool on);
void gfx_fill_rrect(int x, int y, int w, int h, int r, bool on);
void gfx_fill_circle(int cx, int cy, int r, bool on);
// Heart centred on (cx, cy); d is its size (about 2.4*d wide, 2.2*d tall).
void gfx_fill_heart(int cx, int cy, int d, bool on);

// The raw canvas bytes, ready to hand to oled_flush().
const uint8_t *gfx_buffer(void);
