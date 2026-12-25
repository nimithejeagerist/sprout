#include "gfx.h"
#include <string.h>
#include "oled.h"

static uint8_t fb[OLED_BUF_SIZE];

void gfx_clear(void) {
    memset(fb, 0, sizeof fb);
}

void gfx_pixel(int x, int y, bool on) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) {
        return;
    }

    uint8_t mask = (uint8_t)(1u << (y & 7));
    if (on) {
        fb[x + (y >> 3) * OLED_WIDTH] |= mask;
    } else {
        fb[x + (y >> 3) * OLED_WIDTH] &= (uint8_t)~mask;
    }
}

void gfx_fill_rrect(int x, int y, int w, int h, int r, bool on) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (r * 2 > w) {
        r = w / 2;
    }
    if (r * 2 > h) {
        r = h / 2;
    }
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            int dx = 2 * px + 1, dy = 2 * py + 1;
            int cx = dx < 2 * r ? 2 * r : (dx > 2 * w - 2 * r ? 2 * w - 2 * r : dx);
            int cy = dy < 2 * r ? 2 * r : (dy > 2 * h - 2 * r ? 2 * h - 2 * r : dy);
            int ddx = dx - cx, ddy = dy - cy;
            if (ddx * ddx + ddy * ddy <= 4 * r * r) {
                gfx_pixel(x + px, y + py, on);
            }
        }
    }
}

const uint8_t *gfx_buffer(void) {
    return fb;
}

void gfx_fill_circle(int cx, int cy, int r, bool on) {
    for (int py = -r; py <= r; py++) {
        for (int px = -r; px <= r; px++) {
            if (px * px + py * py <= r * r) {
                gfx_pixel(cx + px, cy + py, on);
            }
        }
    }
}
