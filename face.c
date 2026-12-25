#include "face.h"
#include <stddef.h>
#include <string.h>
#include "gfx.h"
#include "oled.h"

#define LEFT_EYE_CX   39
#define RIGHT_EYE_CX  89
#define EYE_CENTER_Y  32
#define BLEND_MS      250

// ---------------------------------------------------------------------------
// Expressions: each one is just a handful of numbers.
// ---------------------------------------------------------------------------
typedef struct {
    int w;          // eye width
    int h_left;     // left eye height  (different from the right = a raised-eyebrow look)
    int h_right;    // right eye height
    int r;          // corner radius
    int y_off;      // shift the eyes up (-) or down (+)
    int cheek;      // 0..100: carves the bottom into an arch, like a smile (^ ^)
    int look_gain;  // 0..100: how much the idle glancing is allowed to move the eyes
    int heart;      // 0..100: 0 = normal eyes, 100 = hearts (eyes shrink away, then hearts grow in)
    int lid;        // 0..100: how much of the eye's top is covered by a flat eyelid
    int blink;      // 0..100: how much of the blinking is allowed to show (0 = none)
} pose_t;

static const pose_t poses[EXPR_COUNT] = {
    //                  w  h_l  h_r   r  y_off cheek look heart lid blink
    [EXPR_IDLE]    = { 34,  40,  40, 12,   0,    0,  100,   0,   0, 100 },
    [EXPR_NOTICE]  = { 36,  46,  46, 13,  -2,    0,    0,   0,   0, 100 },
    [EXPR_CURIOUS] = { 34,  46,  36, 12,  -3,    0,    0,   0,   0, 100 },
    [EXPR_HAPPY]   = { 38,  30,  30, 15,   4,   78,    0,   0,   0, 100 },
    [EXPR_LOVE]    = { 38,  30,  30, 15,   4,   78,    0, 100,   0, 100 },  // eye numbers match happy so they shrink from the arches
    [EXPR_SLEEPY]  = { 34,  34,  34, 12,   6,    0,    0,   0,  55, 100 },  // half-closed: the lid covers the top
    [EXPR_ASLEEP]  = { 34,  34,  34, 12,   6,    0,    0,   0,  90,   0 },  // just a sliver, no blinking
};

// Heart size (see gfx_fill_heart) at the smallest and biggest point of the beat.
#define HEART_D_MIN  15
#define HEART_D_MAX  18

// A "lub-dub" heartbeat: 0..100 over one cycle, played on repeat.
static const uint8_t beat[] = { 0, 45, 100, 60, 20, 50, 85, 45, 10, 0, 0, 0, 0, 0, 0, 0 };
#define BEAT_N          (sizeof beat / sizeof beat[0])
#define BEAT_PERIOD_MS  1100

// ---------------------------------------------------------------------------
// Idle script: blinks and glances over time (same timeline as before).
// open_pct: 100 = open, ~10 = blink.  look_x: -8 (left) .. +8 (right).
// ---------------------------------------------------------------------------
typedef struct {
    uint16_t duration_ms;       // must be greater than 0
    int8_t   open_pct;
    int8_t   look_x;
} keyframe_t;

static const keyframe_t idle_script[] = {
    { 1500, 100,  0 },
    {   90,  10,  0 },   // blink
    {   90, 100,  0 },
    { 1000, 100,  0 },
    {   60, 100, -8 },   // glance left
    {  600, 100, -8 },
    {  120, 100,  8 },   // glance right
    {  600, 100,  8 },
    {   60, 100,  0 },
    {  800, 100,  0 },
    {   90,  10,  0 },   // blink
    {   90, 100,  0 },
    { 1500, 100,  0 },
};
#define SCRIPT_LEN (sizeof idle_script / sizeof idle_script[0])

// What actually gets drawn: an expression plus where the script has the eyes.
typedef struct {
    pose_t pose;
    int    open_pct;
    int    look_x;
    int    pulse;       // 0..100, only non-zero while hearts are showing
} frame_t;

static size_t   index_now;
static uint32_t keyframe_start_ms;
static int      start_open = 100, start_look = 0;
static int      cur_open   = 100, cur_look   = 0, cur_pulse = 0;

static pose_t   from_pose, to_pose, shown_pose;
static uint32_t blend_start_ms;
static expression_t target_expr = EXPR_IDLE;

static frame_t  drawn;
static bool     drawn_valid = false;

static int lerp(int a, int b, int s) {          // s: 0..1000
    return a + (b - a) * s / 1000;
}

static pose_t pose_lerp(const pose_t *a, const pose_t *b, int s) {
    pose_t p;
    p.w         = lerp(a->w,         b->w,         s);
    p.h_left    = lerp(a->h_left,    b->h_left,    s);
    p.h_right   = lerp(a->h_right,   b->h_right,   s);
    p.r         = lerp(a->r,         b->r,         s);
    p.y_off     = lerp(a->y_off,     b->y_off,     s);
    p.cheek     = lerp(a->cheek,     b->cheek,     s);
    p.look_gain = lerp(a->look_gain, b->look_gain, s);
    p.heart     = lerp(a->heart,     b->heart,     s);
    p.lid       = lerp(a->lid,       b->lid,       s);
    p.blink     = lerp(a->blink,     b->blink,     s);
    return p;
}

static void draw_eye(int cx, int cy, int w, int h, int r, int cheek, int lid) {
    int x = cx - w / 2;
    int y = cy - h / 2;
    gfx_fill_rrect(x, y, w, h, r, true);
    if (lid > 0) {
        // A flat eyelid: wipe out the top part of the eye.
        gfx_fill_rrect(x - 1, y - 1, w + 2, h * lid / 100 + 1, 0, false);
    }
    if (cheek > 0) {
        // Cut the bottom away with a big circle so the eye turns into an arch.
        int cut = h * cheek / 100;
        int R = w * 4 / 5;
        gfx_fill_circle(cx, y + h - cut + R, R, false);
    }
}

static int pulse_at(uint32_t now_ms) {
    uint32_t pos = (now_ms % BEAT_PERIOD_MS) * BEAT_N;
    int i = (int)(pos / BEAT_PERIOD_MS);
    int frac = (int)(pos % BEAT_PERIOD_MS) * 1000 / BEAT_PERIOD_MS;
    int a = beat[i];
    int b = beat[(i + 1) % BEAT_N];
    return a + (b - a) * frac / 1000;
}

void face_init(uint32_t now_ms) {
    index_now = 0;
    keyframe_start_ms = now_ms;
    start_open = cur_open = 100;
    start_look = cur_look = 0;
    cur_pulse = 0;
    target_expr = EXPR_IDLE;
    from_pose = to_pose = shown_pose = poses[EXPR_IDLE];
    blend_start_ms = now_ms;
    drawn_valid = false;
}

void face_set_expression(expression_t e, uint32_t now_ms) {
    if (e == target_expr || e >= EXPR_COUNT) {
        return;
    }
    target_expr = e;
    from_pose = shown_pose;          // blend from wherever we are right now
    to_pose = poses[e];
    blend_start_ms = now_ms;
}

void face_update(uint32_t now_ms) {
    // 1. blinking and glancing timeline
    const keyframe_t *k = &idle_script[index_now];
    uint32_t elapsed = now_ms - keyframe_start_ms;
    while (elapsed >= k->duration_ms) {
        start_open = k->open_pct;
        start_look = k->look_x;
        keyframe_start_ms += k->duration_ms;
        elapsed -= k->duration_ms;
        index_now = (index_now + 1) % SCRIPT_LEN;
        k = &idle_script[index_now];
    }
    cur_open = start_open + (k->open_pct - start_open) * (int)elapsed / k->duration_ms;
    cur_look = start_look + (k->look_x   - start_look) * (int)elapsed / k->duration_ms;

    // 2. blend toward the target expression (smooth start and finish)
    uint32_t t = now_ms - blend_start_ms;
    if (t >= BLEND_MS) {
        shown_pose = to_pose;
    } else {
        int p = (int)(t * 1000 / BLEND_MS);                        // 0..1000
        int s = p * p / 1000 * (3000 - 2 * p) / 1000;               // smoothstep
        shown_pose = pose_lerp(&from_pose, &to_pose, s);
    }

    // 3. heartbeat (only matters while hearts are on screen)
    cur_pulse = shown_pose.heart > 0 ? pulse_at(now_ms) : 0;
}

void face_render(void) {
    frame_t f = { shown_pose, cur_open, cur_look * shown_pose.look_gain / 100, cur_pulse };
    if (drawn_valid && memcmp(&f, &drawn, sizeof f) == 0) {
        return;                                  // nothing changed, keep the bus free
    }

    gfx_clear();
    if (f.pose.heart >= 50) {
        // Second half of the change into love: hearts grow in and beat.
        int grow = f.pose.heart * 2 - 100;       // 0..100
        int d = HEART_D_MIN + (HEART_D_MAX - HEART_D_MIN) * f.pulse / 100;
        d = d * grow / 100;
        int cy = EYE_CENTER_Y + d / 10;          // the heart's middle sits a touch high
        gfx_fill_heart(LEFT_EYE_CX,  cy, d, true);
        gfx_fill_heart(RIGHT_EYE_CX, cy, d, true);
    } else {
        // Normal eyes; during the change into love they shrink away first.
        int shrink = 100 - f.pose.heart * 2;     // 100..0
        int cy = EYE_CENTER_Y + f.pose.y_off;
        int open = 100 - (100 - f.open_pct) * f.pose.blink / 100;   // blink = 0 keeps the eyes steady
        int w  = f.pose.w * shrink / 100;
        int hl = f.pose.h_left  * open / 100 * shrink / 100;
        int hr = f.pose.h_right * open / 100 * shrink / 100;
        if (w >= 2 && hl >= 2 && hr >= 2) {
            if (hl < 4 && shrink == 100) hl = 4;
            if (hr < 4 && shrink == 100) hr = 4;
            int rl = f.pose.r < hl / 2 ? f.pose.r : hl / 2;
            int rr = f.pose.r < hr / 2 ? f.pose.r : hr / 2;
            draw_eye(LEFT_EYE_CX  + f.look_x, cy, w, hl, rl, f.pose.cheek, f.pose.lid);
            draw_eye(RIGHT_EYE_CX + f.look_x, cy, w, hr, rr, f.pose.cheek, f.pose.lid);
        }
    }

    oled_flush(gfx_buffer());
    drawn = f;
    drawn_valid = true;
}
