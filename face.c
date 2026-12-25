#include "face.h"
#include <stddef.h>
#include "gfx.h"
#include "oled.h"

#define EYE_W        34
#define EYE_H        40
#define EYE_RADIUS   12
#define EYE_CENTER_Y 32
#define LEFT_EYE_X   22
#define RIGHT_EYE_X  72

// A keyframe means: move to this pose over duration_ms.
// If the pose is the same as the one before, it is simply a hold.
// open_pct: 100 = open, ~10 = blink.  look_x: -8 (left) .. +8 (right).
// duration_ms must be greater than 0.
typedef struct {
    uint16_t duration_ms;
    int8_t   open_pct;
    int8_t   look_x;
} keyframe_t;

static const keyframe_t idle_script[] = {
    { 1500, 100,  0 },   // look ahead
    {   90,  10,  0 },   // blink: close
    {   90, 100,  0 },   //        open
    { 1000, 100,  0 },
    {   60, 100, -8 },   // glance left
    {  600, 100, -8 },
    {  120, 100,  8 },   // glance right
    {  600, 100,  8 },
    {   60, 100,  0 },   // back to center
    {  800, 100,  0 },
    {   90,  10,  0 },   // blink
    {   90, 100,  0 },
    { 1500, 100,  0 },
};
#define SCRIPT_LEN (sizeof idle_script / sizeof idle_script[0])

static size_t   index_now;          // which keyframe we are moving toward
static uint32_t keyframe_start_ms;  // when that keyframe began
static int      start_open = 100;   // pose at the start of that keyframe
static int      start_look = 0;
static int      cur_open   = 100;   // pose right now
static int      cur_look   = 0;
static int      drawn_open = -1;    // pose last sent to the display (-1 = nothing yet)
static int      drawn_look = 0;

static void eyes_draw(int open_pct, int look_x) {
    if (open_pct < 0)   open_pct = 0;
    if (open_pct > 100) open_pct = 100;
    int h = EYE_H * open_pct / 100;
    if (h < 4) h = 4;
    int y = EYE_CENTER_Y - h / 2;
    int r = EYE_RADIUS;
    if (r > h / 2) r = h / 2;
    gfx_clear();
    gfx_fill_rrect(LEFT_EYE_X  + look_x, y, EYE_W, h, r, true);
    gfx_fill_rrect(RIGHT_EYE_X + look_x, y, EYE_W, h, r, true);
}

void face_init(uint32_t now_ms) {
    index_now = 0;
    keyframe_start_ms = now_ms;
    start_open = cur_open = 100;
    start_look = cur_look = 0;
    drawn_open = -1;
}

void face_update(uint32_t now_ms) {
    const keyframe_t *k = &idle_script[index_now];
    uint32_t elapsed = now_ms - keyframe_start_ms;

    // Move on to the next keyframe(s) once the current one has finished.
    while (elapsed >= k->duration_ms) {
        start_open = k->open_pct;
        start_look = k->look_x;
        keyframe_start_ms += k->duration_ms;
        elapsed -= k->duration_ms;
        index_now = (index_now + 1) % SCRIPT_LEN;
        k = &idle_script[index_now];
    }

    // Linear blend between the start pose and the keyframe's pose.
    cur_open = start_open + (k->open_pct - start_open) * (int)elapsed / k->duration_ms;
    cur_look = start_look + (k->look_x   - start_look) * (int)elapsed / k->duration_ms;
}

void face_render(void) {
    if (cur_open == drawn_open && cur_look == drawn_look) {
        return;                      // nothing changed, keep the bus free
    }
    eyes_draw(cur_open, cur_look);
    oled_flush(gfx_buffer());
    drawn_open = cur_open;
    drawn_look = cur_look;
}
