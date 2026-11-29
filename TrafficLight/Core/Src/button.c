#include "button.h"
#include "main.h"

/*
 * Logic level read when a button is pressed.
 * Default: GPIO_PIN_RESET (active-low). Change to GPIO_PIN_SET if hardware test T2.1 shows active-high.
 */
#define BTN_ACTIVE_STATE     GPIO_PIN_RESET
#define BTN_LONG_PRESS_TICKS 100U /* 100 * 10 ms = 1000 ms */
#define BTN_REPEAT_TICKS     20U  /* 20 * 10 ms = 200 ms */

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} ButtonPin;

static const ButtonPin s_btn_pins[NUM_BUTTONS] = {
    { BTN_1_GPIO_Port, BTN_1_Pin },
    { BTN_2_GPIO_Port, BTN_2_Pin },
    { BTN_3_GPIO_Port, BTN_3_Pin },
    { BTN_4_GPIO_Port, BTN_4_Pin }
};

static uint8_t  s_reg0[NUM_BUTTONS]           = {0};
static uint8_t  s_reg1[NUM_BUTTONS]           = {0};
static uint8_t  s_reg2[NUM_BUTTONS]           = {0};
static uint8_t  s_stable_pressed[NUM_BUTTONS] = {0};
static uint16_t s_hold_ticks[NUM_BUTTONS]     = {0};
static uint16_t s_repeat_ticks[NUM_BUTTONS]   = {0};

static uint8_t  s_pressed_flag[NUM_BUTTONS]   = {0};
static uint8_t  s_long_flag[NUM_BUTTONS]      = {0};
static uint8_t  s_repeat_flag[NUM_BUTTONS]    = {0};
static uint8_t  s_short_flag[NUM_BUTTONS]     = {0};

static uint8_t button_consume_flag(uint8_t *flag_arr, uint8_t i) {
    if (i >= NUM_BUTTONS) {
        return 0U;
    }
    if (flag_arr[i] != 0U) {
        flag_arr[i] = 0U;
        return 1U;
    }
    return 0U;
}

void button_reading(void) {
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        uint8_t raw = (HAL_GPIO_ReadPin(s_btn_pins[i].port, s_btn_pins[i].pin) == BTN_ACTIVE_STATE) ? 1U : 0U;

        s_reg0[i] = s_reg1[i];
        s_reg1[i] = s_reg2[i];
        s_reg2[i] = raw;

        /* Update debounced state only after 3 consecutive equal readings (30 ms) */
        if ((s_reg0[i] == s_reg1[i]) && (s_reg1[i] == s_reg2[i])) {
            uint8_t is_pressed = s_reg2[i];

            if ((is_pressed != 0U) && (s_stable_pressed[i] == 0U)) {
                s_stable_pressed[i] = 1U;
                s_pressed_flag[i]   = 1U;
                s_hold_ticks[i]     = 0U;
                s_repeat_ticks[i]   = 0U;
            } else if ((is_pressed != 0U) && (s_stable_pressed[i] != 0U)) {
                if (s_hold_ticks[i] < BTN_LONG_PRESS_TICKS) {
                    s_hold_ticks[i]++;
                    if (s_hold_ticks[i] == BTN_LONG_PRESS_TICKS) {
                        s_long_flag[i]    = 1U;
                        s_repeat_ticks[i] = 0U;
                    }
                } else {
                    s_repeat_ticks[i]++;
                    if (s_repeat_ticks[i] >= BTN_REPEAT_TICKS) {
                        s_repeat_ticks[i] = 0U;
                        s_repeat_flag[i]  = 1U;
                    }
                }
            } else if ((is_pressed == 0U) && (s_stable_pressed[i] != 0U)) {
                if (s_hold_ticks[i] < BTN_LONG_PRESS_TICKS) {
                    s_short_flag[i] = 1U;
                }
                s_stable_pressed[i] = 0U;
                s_hold_ticks[i]     = 0U;
                s_repeat_ticks[i]   = 0U;
                s_repeat_flag[i]    = 0U;
            }
        }
    }
}

uint8_t isButtonPressed(uint8_t i) {
    return button_consume_flag(s_pressed_flag, i);
}

uint8_t isButtonLongPressed(uint8_t i) {
    return button_consume_flag(s_long_flag, i);
}

uint8_t isButtonRepeat(uint8_t i) {
    return button_consume_flag(s_repeat_flag, i);
}
uint8_t isButtonShortReleased(uint8_t i) {
    return button_consume_flag(s_short_flag, i);
}
