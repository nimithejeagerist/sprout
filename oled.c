#include "oled.h"
#include <string.h>
#include "pico/stdlib.h"
#include "i2c_bus.h"

#define OLED_ADDR 0x3D

static void oled_cmd(uint8_t c) {
    uint8_t msg[2] = { 0x00, c };
    i2c_write_blocking(I2C_PORT, OLED_ADDR, msg, 2, false);
}

void oled_init(void) {
    sleep_ms(300);                           // let the OLED finish powering up
    oled_cmd(0xAE);
    oled_cmd(0xD5); oled_cmd(0x80);
    oled_cmd(0xA8); oled_cmd(0x3F);
    oled_cmd(0xD3); oled_cmd(0x00);
    oled_cmd(0x40);
    oled_cmd(0x8D); oled_cmd(0x14);
    oled_cmd(0x20); oled_cmd(0x00);
    oled_cmd(0xA1);                          // 0xA0 if mirrored left/right
    oled_cmd(0xC0);                          // 0xC0 if upside down
    oled_cmd(0xDA); oled_cmd(0x12);
    oled_cmd(0x81); oled_cmd(0xCF);
    oled_cmd(0xD9); oled_cmd(0xF1);
    oled_cmd(0xDB); oled_cmd(0x40);
    oled_cmd(0xA4);
    oled_cmd(0xA6);
    oled_cmd(0xAF);
}

void oled_power(bool on) {
    oled_cmd(on ? 0xAF: 0xAE);
}

void oled_flush(const uint8_t *buf) {
    oled_cmd(0x21); oled_cmd(0); oled_cmd(OLED_WIDTH - 1);
    oled_cmd(0x22); oled_cmd(0); oled_cmd(OLED_HEIGHT / 8 - 1);
    static uint8_t out[1 + OLED_BUF_SIZE];
    out[0] = 0x40;
    memcpy(out + 1, buf, OLED_BUF_SIZE);
    i2c_write_blocking(I2C_PORT, OLED_ADDR, out, sizeof out, false);
}
