#include "lcd.h"
#include "i2c.h"

/* PCF8574 -> HD44780 bit mapping */
#define LCD_RS        0x01U
#define LCD_RW        0x02U
#define LCD_EN        0x04U
#define LCD_BACKLIGHT 0x08U

#define LCD_DEFAULT_ADDR 0x27U

static uint8_t s_lcd_addr = (uint8_t)(LCD_DEFAULT_ADDR << 1);

/* Exported for Live Expressions inspection during T3.1/T3.2 verification */
volatile uint8_t lcd_detected_addr_7bit = 0U;

static void lcd_probe_address(void) {
    static const uint8_t priority_addrs[] = { 0x27U, 0x3FU };

    for (uint8_t i = 0U; i < (uint8_t)(sizeof(priority_addrs) / sizeof(priority_addrs[0])); i++) {
        uint8_t addr = priority_addrs[i];
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 2U, 10U) == HAL_OK) {
            s_lcd_addr             = (uint8_t)(addr << 1);
            lcd_detected_addr_7bit = addr;
            return;
        }
    }

    /* Fallback scan across PCF8574 (0x20..0x27) and PCF8574A (0x39..0x3F), skipping DHT20 (0x38) */
    for (uint8_t addr = 0x20U; addr <= 0x3FU; addr++) {
        if (addr == 0x38U) {
            continue;
        }
        if ((addr > 0x27U) && (addr < 0x39U)) {
            continue;
        }
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 1U, 5U) == HAL_OK) {
            s_lcd_addr             = (uint8_t)(addr << 1);
            lcd_detected_addr_7bit = addr;
            return;
        }
    }
}

static void lcd_write_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t base = (uint8_t)((nibble & 0xF0U) | LCD_BACKLIGHT | (rs ? LCD_RS : 0U));
    uint8_t seq[2];
    seq[0] = (uint8_t)(base | LCD_EN);
    seq[1] = (uint8_t)(base & (uint8_t)(~LCD_EN));
    (void)HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, seq, 2U, 10U);
}

static void lcd_send_byte(uint8_t value, uint8_t rs) {
    lcd_write_nibble((uint8_t)(value & 0xF0U), rs);
    lcd_write_nibble((uint8_t)((value << 4) & 0xF0U), rs);
}

static void lcd_send_cmd(uint8_t cmd) {
    lcd_send_byte(cmd, 0U);
}

static void lcd_send_data(uint8_t data) {
    lcd_send_byte(data, 1U);
}

void lcd_init(void) {
    lcd_probe_address();

    /* Power-up wait and 4-bit initialization sequence (runs before scheduler starts) */
    HAL_Delay(50U);
    lcd_write_nibble(0x30U, 0U);
    HAL_Delay(5U);
    lcd_write_nibble(0x30U, 0U);
    HAL_Delay(1U);
    lcd_write_nibble(0x30U, 0U);
    HAL_Delay(1U);
    lcd_write_nibble(0x20U, 0U);
    HAL_Delay(1U);

    lcd_send_cmd(0x28U); /* Function set: 4-bit, 2 lines, 5x8 font */
    lcd_send_cmd(0x08U); /* Display off */
    lcd_send_cmd(0x01U); /* Clear display */
    HAL_Delay(2U);
    lcd_send_cmd(0x06U); /* Entry mode: increment cursor, no shift */
    lcd_send_cmd(0x0CU); /* Display on, cursor off, blink off */
}

void lcd_clear(void) {
    lcd_send_cmd(0x01U);

    /*
     * Pace ~1.6 ms on the 100 kHz I2C bus using idle backlight bytes (EN = 0)
     * so HD44780 finishes clearing without calling HAL_Delay() at runtime.
     */
    uint8_t idle[18];
    for (uint8_t i = 0U; i < 18U; i++) {
        idle[i] = LCD_BACKLIGHT;
    }
    (void)HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, idle, 18U, 10U);
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t clamped_col = (col < 16U) ? col : 15U;
    uint8_t addr        = (row == 0U) ? (uint8_t)(0x80U + clamped_col)
                                      : (uint8_t)(0xC0U + clamped_col);
    lcd_send_cmd(addr);
}

void lcd_print(const char *s) {
    if (s == 0) {
        return;
    }
    while (*s != '\0') {
        lcd_send_data((uint8_t)(*s));
        s++;
    }
}

void lcd_print_num(int32_t n) {
    char buf[12];
    int  idx = 0;

    if (n == 0) {
        lcd_send_data((uint8_t)'0');
        return;
    }

    uint32_t mag;
    if (n < 0) {
        lcd_send_data((uint8_t)'-');
        mag = (uint32_t)(-(n + 1)) + 1U;
    } else {
        mag = (uint32_t)n;
    }

    while (mag > 0U && idx < (int)sizeof(buf)) {
        buf[idx++] = (char)('0' + (mag % 10U));
        mag /= 10U;
    }

    while (idx > 0) {
        lcd_send_data((uint8_t)buf[--idx]);
    }
}
