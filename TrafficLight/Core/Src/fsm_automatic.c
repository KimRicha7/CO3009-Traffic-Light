#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"

enum AutoState {
    AUTO_INIT = 0,
    AUTO_R1G2,
    AUTO_R1A2,
    AUTO_G1R2,
    AUTO_A1R2
};

static uint8_t s_auto_state = AUTO_INIT;

static void auto_enter_state(uint8_t state, uint8_t phase, uint16_t duration_s) {
    uint16_t safe_s = (duration_s > 0U) ? duration_s : 1U;
    s_auto_state  = state;
    g_phase       = phase;
    g_countdown_s = safe_s;
    traffic_set_phase(phase);
    setTimer(0U, (uint32_t)safe_s * 1000U);
    setTimer(2U, 1000U);
}

void fsm_automatic_enter(void) {
    setTimer(0U, 0U);
    setTimer(1U, 0U);
    setTimer(2U, 0U);
    auto_enter_state(AUTO_INIT, ALL_RED, 1U);
}

void fsm_automatic_run(void) {
    if (isTimerExpired(2U)) {
        if (g_countdown_s > 1U) {
            g_countdown_s--;
        }
        setTimer(2U, 1000U);
    }

    if (!isTimerExpired(0U)) {
        return;
    }

    switch (s_auto_state) {
    case AUTO_INIT:
        auto_enter_state(AUTO_R1G2, R1G2, g_green_s);
        break;

    case AUTO_R1G2:
        auto_enter_state(AUTO_R1A2, R1A2, g_amber_s);
        break;

    case AUTO_R1A2:
        auto_enter_state(AUTO_G1R2, G1R2, g_green_s);
        break;

    case AUTO_G1R2:
        auto_enter_state(AUTO_A1R2, A1R2, g_amber_s);
        break;

    case AUTO_A1R2:
    default:
        auto_enter_state(AUTO_R1G2, R1G2, g_green_s);
        break;
    }
}
