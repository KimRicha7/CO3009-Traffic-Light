#include "traffic_light.h"
#include "main.h"

/*
 * 2-bit signal encoding (A, B) for each 2-pin traffic light module.
 * Adjust these macros if hardware verification (T2.1) observes a different bit-to-color mapping.
 */
/* Measured on the real modules (A, B): 1,1 = RED; 1,0 = GREEN; 0,1 = AMBER; 0,0 = OFF */
#define TL_OFF_A    GPIO_PIN_RESET
#define TL_OFF_B    GPIO_PIN_RESET
#define TL_RED_A    GPIO_PIN_SET
#define TL_RED_B    GPIO_PIN_SET
#define TL_GREEN_A  GPIO_PIN_SET
#define TL_GREEN_B  GPIO_PIN_RESET
#define TL_AMBER_A  GPIO_PIN_RESET
#define TL_AMBER_B  GPIO_PIN_SET

static uint8_t s_road_color[2] = { OFF, OFF };

static void traffic_write_pins(uint8_t road, uint8_t color) {
    GPIO_PinState pin_a = TL_OFF_A;
    GPIO_PinState pin_b = TL_OFF_B;

    switch (color) {
    case RED:
        pin_a = TL_RED_A;
        pin_b = TL_RED_B;
        break;
    case AMBER:
        pin_a = TL_AMBER_A;
        pin_b = TL_AMBER_B;
        break;
    case GREEN:
        pin_a = TL_GREEN_A;
        pin_b = TL_GREEN_B;
        break;
    case OFF:
    default:
        pin_a = TL_OFF_A;
        pin_b = TL_OFF_B;
        break;
    }

    if (road == 1U) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, pin_a);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, pin_b);
    } else if (road == 2U) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, pin_a);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, pin_b);
    }
}

void traffic_set(uint8_t road, uint8_t color) {
    if ((road != 1U) && (road != 2U)) {
        return;
    }

    uint8_t idx       = (uint8_t)(road - 1U);
    uint8_t other_idx = (uint8_t)(1U - idx);

    /* Safety guard: reject any call that would make both roads GREEN simultaneously */
    if ((color == GREEN) && (s_road_color[other_idx] == GREEN)) {
        s_road_color[0] = RED;
        s_road_color[1] = RED;
        traffic_write_pins(1U, RED);
        traffic_write_pins(2U, RED);
        return;
    }

    s_road_color[idx] = color;
    traffic_write_pins(road, color);
}

void traffic_set_phase(uint8_t phase) {
    /*
     * Always update the non-GREEN road first before setting a road to GREEN,
     * ensuring the two roads can never be GREEN at the same instant.
     */
    switch (phase) {
    case R1G2:
        traffic_set(1U, RED);
        traffic_set(2U, GREEN);
        break;

    case R1A2:
        traffic_set(1U, RED);
        traffic_set(2U, AMBER);
        break;

    case G1R2:
        traffic_set(2U, RED);
        traffic_set(1U, GREEN);
        break;

    case A1R2:
        traffic_set(2U, RED);
        traffic_set(1U, AMBER);
        break;

    case ALL_AMBER:
        traffic_set(1U, AMBER);
        traffic_set(2U, AMBER);
        break;

    case ALL_OFF:
        traffic_set(1U, OFF);
        traffic_set(2U, OFF);
        break;

    case ALL_RED:
    default:
        traffic_set(1U, RED);
        traffic_set(2U, RED);
        break;
    }
}
