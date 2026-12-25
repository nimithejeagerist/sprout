#include "distance.h"
#include <string.h>
#include <stddef.h>
#include "pico/stdlib.h"
#include "i2c_bus.h"
#include "VL53L4CD_api.h"

#define SENSOR_DEV      0x52        // ST wants the 8-bit form of address 0x29
#define SENSOR_MODEL_ID 0xEBAA

// ---------------------------------------------------------------------------
// Platform glue: ST's driver calls these to talk to the chip. We implement
// them on top of the Pico's I2C. (Do NOT build ST's own platform.c.)
// ---------------------------------------------------------------------------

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

// ---------------------------------------------------------------------------
// The part the rest of the program uses
// ---------------------------------------------------------------------------

int distance_init(void) {
    uint16_t id = 0;
    VL53L4CD_GetSensorId(SENSOR_DEV, &id);
    if (id != SENSOR_MODEL_ID) {
        return -1;
    }
    if (VL53L4CD_SensorInit(SENSOR_DEV) != 0) {
        return -2;
    }
    if (VL53L4CD_StartRanging(SENSOR_DEV) != 0) {
        return -3;
    }
    return 0;
}

bool distance_poll(distance_reading_t *out) {
    uint8_t ready = 0;
    if (VL53L4CD_CheckForDataReady(SENSOR_DEV, &ready) != 0 || !ready) {
        return false;
    }

    VL53L4CD_ResultsData_t r;
    VL53L4CD_ClearInterrupt(SENSOR_DEV);
    if (VL53L4CD_GetResult(SENSOR_DEV, &r) != 0) {
        return false;
    }

    out->mm = r.distance_mm;
    out->status = r.range_status;
    return true;
}
