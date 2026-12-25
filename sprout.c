//  sprout.c -- single-file version. Pick ONE mode below, build, flash.
//
//  MODE_EYES    : OLED shows cute eyes that blink and glance (no extra files needed)
//  MODE_SENSOR  : prints VL53L4CD distance over USB (needs ST's VL53L4CD.api.c/h + platform.h)
//
// Wiring: SDA = GP4, SCL = GP5 (i2c0), Sensor at 0x29, OLED at 0x3D

#define MODE_EYES 1
#define MODE_SENSOR 2

# define MODE MODE_EYES

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pico/stdlib.h>
#include "hardware/i2c.h"
#include <hardware/gpio.h>
#include <hardware/structs/io_bank0.h>

#define I2C_PORT i2c0
#define I2C_SDA_PIN 4
#define I2C_SCL_PIN 5

static void bus_init(void) {
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);
}

#if MODE == MODE_EYES
// ============================ OLED + EYES ============================

#define OLED_ADDR 0x3D
#define FB_W 128
#define FB_HEIGHT 64

static uint8_t fb[FB_W * FB_HEIGHT / 8];

static void oled_cmd(uint8_t c) {
    uint8_t msg[2] = { 0x00, c };
    i2c_write_blocking(I2C_PORT, OLED_ADDR, msg, 2, false);
}

static void oled_init(void) {
    sleep_ms(300);
    oled_cmd(0xAE);
    oled_cmd(0xD5); oled_cmd(0x80);
    oled_cmd(0xA8); oled_cmd(0x3F);
    oled_cmd(0xD3); oled_cmd(0x00);
    oled_cmd(0x40);
    oled_cmd(0x8D); oled_cmd(0x14);
    oled_cmd(0x20); oled_cmd(0x00);
    oled_cmd(0xA1);                          // 0xA0 if mirrored left/right
    oled_cmd(0xC8);                          // 0xC0 if upside down
    oled_cmd(0xDA); oled_cmd(0x12);
    oled_cmd(0x81); oled_cmd(0xCF);
    oled_cmd(0xD9); oled_cmd(0xF1);
    oled_cmd(0xDB); oled_cmd(0x40);
    oled_cmd(0xA4);
    oled_cmd(0xA6);
    oled_cmd(0xAF);
}

static void oled_show(void) {
    oled_cmd(0x21); oled_cmd(0); oled_cmd(127);
    oled_cmd(0x22); oled_cmd(0); oled_cmd(7);
    static uint8_t buf[1 + sizeof fb];
    buf[0] = 0x40;
    memcpy(buf + 1, fb, sizeof fb);
    i2c_write_blocking(I2C_PORT, OLED_ADDR, buf, sizeof buf, false);
}

static void fb_set_pixel(int x, int y, bool on) {
    if (x < 0 || x >= FB_W || y < 0 || y >= FB_HEIGHT)  {
        return;
    }

    uint8_t mask = (uint8_t)(1u << (y & 7));
    if (on) {
        fb[x + (y >> 3) * FB_W] |= mask;
    } else {
        fb[x + (y >> 3) * FB_W] &= (uint8_t)~mask;
    }
}

static void fb_fill_rrect(int x, int y, int w, int h, int r, bool on) {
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
            if (ddx * ddx + ddy * ddy <= 4 * r * r) fb_set_pixel(x + px, y + py, on);
        }
    }
}

#define EYE_W 34
#define EYE_H 40
#define EYE_RADIUS 12
#define EYE_CENTER_Y 32
#define LEFT_EYE_X 22
#define RIGHT_EYE_X 72

// open_pct: 100 = open, ~10 = blink. look_x: -8 (left) .. +8 (right)
static void eyes_draw(int open_pct, int look_x) {
    if (open_pct < 0)   open_pct = 0;
    if (open_pct > 100) open_pct = 100;
    int h = EYE_H * open_pct / 100;
    if (h < 4) h = 4;
    int y = EYE_CENTER_Y - h / 2;
    int r = EYE_RADIUS;
    if (r > h / 2) r = h / 2;
    memset(fb, 0, sizeof fb);
    fb_fill_rrect(LEFT_EYE_X  + look_x, y, EYE_W, h, r, true);
    fb_fill_rrect(RIGHT_EYE_X + look_x, y, EYE_W, h, r, true);
}

static void show(int open_pct, int look_x) {
    eyes_draw(open_pct, look_x);
    oled_show();
}

static void blink(int look_x) {
    static const int frames[] = { 70, 35, 10, 35, 70, 100 };
    for (unsigned i = 0; i < sizeof frames / sizeof frames[0]; i++) {
        show(frames[i], look_x);
        sleep_ms(30);
    }
}

static void glance(int from_x, int to_x) {
    int step = (to_x > from_x) ? 2 : -2;
    for (int x = from_x; x != to_x; x += step) { show(100, x); sleep_ms(15); }
    show(100, to_x);
}

int main(void) {
    stdio_init_all();
    bus_init();
    sleep_ms(500);
    oled_init();
    while (true) {
        show(100, 0);   sleep_ms(1500);
        blink(0);       sleep_ms(1000);
        glance(0, -8);  sleep_ms(600);
        glance(-8, 8);  sleep_ms(600);
        glance(8, 0);   sleep_ms(800);
        blink(0);       sleep_ms(1500);
    }
}

#elif MODE == MODE_SENSOR
// ============================ VL53L4CD SENSOR ============================
// Needs from ST's STSW-IMG026 package: VL53L4CD_api.c, VL53L4CD_api.h, platform.h
// Do NOT build ST's platform.c -- the functions below replace it.

#include "VL53L4CD_api.h"

#define SENSOR_DEV 0x52                      // ST wants the 8-bit form of 0x29

static uint8_t addr7(Dev_t dev) { return (uint8_t)(dev >> 1); }

static uint8_t read_regs(Dev_t dev, uint16_t reg, uint8_t *buf, size_t len) {
    uint8_t idx[2] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF) };
    if (i2c_write_blocking(I2C_PORT, addr7(dev), idx, 2, true) != 2) return 255;
    if (i2c_read_blocking(I2C_PORT, addr7(dev), buf, len, false) != (int)len) return 255;
    return 0;
}

static uint8_t write_regs(Dev_t dev, uint16_t reg, const uint8_t *data, size_t len) {
    uint8_t msg[2 + 4];
    if (len > 4) return 255;
    msg[0] = (uint8_t)(reg >> 8);
    msg[1] = (uint8_t)(reg & 0xFF);
    memcpy(msg + 2, data, len);
    int n = (int)(2 + len);
    return (i2c_write_blocking(I2C_PORT, addr7(dev), msg, n, false) == n) ? 0 : 255;
}

uint8_t VL53L4CD_RdByte(Dev_t dev, uint16_t reg, uint8_t *value) {
    return read_regs(dev, reg, value, 1);
}
uint8_t VL53L4CD_RdWord(Dev_t dev, uint16_t reg, uint16_t *value) {
    uint8_t b[2] = {0, 0};
    uint8_t s = read_regs(dev, reg, b, 2);
    *value = (uint16_t)((b[0] << 8) | b[1]);
    return s;
}
uint8_t VL53L4CD_RdDWord(Dev_t dev, uint16_t reg, uint32_t *value) {
    uint8_t b[4] = {0, 0, 0, 0};
    uint8_t s = read_regs(dev, reg, b, 4);
    *value = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
    return s;
}
uint8_t VL53L4CD_WrByte(Dev_t dev, uint16_t reg, uint8_t value) {
    return write_regs(dev, reg, &value, 1);
}
uint8_t VL53L4CD_WrWord(Dev_t dev, uint16_t reg, uint16_t value) {
    uint8_t b[2] = { (uint8_t)(value >> 8), (uint8_t)value };
    return write_regs(dev, reg, b, 2);
}
uint8_t VL53L4CD_WrDWord(Dev_t dev, uint16_t reg, uint32_t value) {
    uint8_t b[4] = { (uint8_t)(value >> 24), (uint8_t)(value >> 16), (uint8_t)(value >> 8), (uint8_t)value };
    return write_regs(dev, reg, b, 4);
}
uint8_t VL53L4CD_WaitMs(Dev_t dev, uint32_t ms) {
    (void)dev;
    sleep_ms(ms);
    return 0;
}

int main(void) {
    stdio_init_all();
    while (!stdio_usb_connected()) sleep_ms(100);
    sleep_ms(500);

    bus_init();

    uint16_t id = 0;
    VL53L4CD_GetSensorId(SENSOR_DEV, &id);
    printf("Sensor ID: 0x%04X (ST's examples expect 0xEBAA)\n", id);

    uint8_t status = VL53L4CD_SensorInit(SENSOR_DEV);
    if (status) {
        printf("SensorInit failed, status %u\n", status);
        while (true) sleep_ms(1000);
    }
    status = VL53L4CD_StartRanging(SENSOR_DEV);
    printf("StartRanging status: %u\n", status);

    VL53L4CD_ResultsData_t results;
    uint8_t ready = 0;
    while (true) {
        VL53L4CD_CheckForDataReady(SENSOR_DEV, &ready);
        if (ready) {
            VL53L4CD_ClearInterrupt(SENSOR_DEV);
            VL53L4CD_GetResult(SENSOR_DEV, &results);
            printf("Status = %u, Distance = %u mm\n", results.range_status, results.distance_mm);
        }
        sleep_ms(5);
    }
}

#else
#error "Set MODE to MODE_EYES or MODE_SENSOR"
#endif
