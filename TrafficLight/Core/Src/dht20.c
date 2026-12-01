#include "dht20.h"
#include "i2c.h"
#include "scheduler.h"

#define DHT20_I2C_ADDR (0x38U << 1)

static int16_t  s_temp_x10 = 0;
static uint16_t s_hum_x10  = 0U;
static uint8_t  s_ok       = 0U;

static uint8_t dht20_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void dht20_reset_reg(uint8_t reg) {
    uint8_t cmd[3] = { reg, 0x00U, 0x00U };
    uint8_t rx[3]  = { 0U, 0U, 0U };

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3U, 10U) != HAL_OK) {
        return;
    }
    HAL_Delay(5U);
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, rx, 3U, 10U) != HAL_OK) {
        return;
    }
    HAL_Delay(10U);
    cmd[0] = (uint8_t)(0xB0U | reg);
    cmd[1] = rx[1];
    cmd[2] = rx[2];
    (void)HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3U, 10U);
}

void dht20_init(void) {
    uint8_t status_cmd = 0x71U;
    uint8_t status     = 0U;

    s_ok = 0U;

    /* Datasheet: wait 100 ms after power-on before querying status */
    HAL_Delay(100U);

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, &status_cmd, 1U, 10U) != HAL_OK) {
        return;
    }
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status, 1U, 10U) != HAL_OK) {
        return;
    }

    if ((status & 0x18U) != 0x18U) {
        dht20_reset_reg(0x1BU);
        dht20_reset_reg(0x1CU);
        dht20_reset_reg(0x1EU);
        HAL_Delay(10U);
    }
}

void dht20_trigger(void) {
    uint8_t cmd[3] = { 0xACU, 0x33U, 0x00U };

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3U, 10U) != HAL_OK) {
        s_ok = 0U;
        return;
    }

    /* Schedule one-shot read 80 ms (8 ticks) after measurement trigger */
    (void)SCH_Add_Task(dht20_read, 8U, 0U);
}

void dht20_read(void) {
    uint8_t buf[7] = {0};

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, buf, 7U, 10U) != HAL_OK) {
        s_ok = 0U;
        return;
    }

    /* Bit 7 == 1 indicates sensor is still busy */
    if ((buf[0] & 0x80U) != 0U) {
        s_ok = 0U;
        return;
    }

    if (dht20_crc8(buf, 6U) != buf[6]) {
        s_ok = 0U;
        return;
    }

    uint32_t raw_hum = ((uint32_t)buf[1] << 12)
                     | ((uint32_t)buf[2] << 4)
                     | ((uint32_t)buf[3] >> 4);

    uint32_t raw_temp = (((uint32_t)buf[3] & 0x0FU) << 16)
                      | ((uint32_t)buf[4] << 8)
                      | (uint32_t)buf[5];

    s_hum_x10  = (uint16_t)(((uint64_t)raw_hum * 1000ULL) >> 20);
    s_temp_x10 = (int16_t)(((int64_t)raw_temp * 2000LL >> 20) - 500LL);
    s_ok       = 1U;
}

int16_t dht20_get_temp_x10(void) {
    return s_temp_x10;
}

uint16_t dht20_get_hum_x10(void) {
    return s_hum_x10;
}

uint8_t dht20_ok(void) {
    return s_ok;
}
