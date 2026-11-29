#include "fsm_manual.h"
#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "traffic_light.h"

enum ManualState {
    MAN_INIT = 0,
    MAN_R1G2,
    MAN_R1A2,
    MAN_G1R2,
    MAN_A1R2
};

static uint8_t s_man_state = MAN_INIT;

static void manual_enter_held_green(uint8_t state, uint8_t phase) {
    s_man_state   = state;
    g_phase       = phase;
    g_countdown_s = 0U;
    setTimer(0U, 0U);
    setTimer(2U, 0U);
    traffic_set_phase(phase);
}

static void manual_enter_timed_amber(uint8_t state, uint8_t phase) {
    uint16_t amber_s = (g_amber_s > 0U) ? g_amber_s : 1U;
    s_man_state   = state;
    g_phase       = phase;
    g_countdown_s = amber_s;
    traffic_set_phase(phase);
    setTimer(0U, (uint32_t)amber_s * 1000U);
    setTimer(2U, 1000U);
}

void fsm_manual_enter(void) {
    setTimer(0U, 0U);
    setTimer(1U, 0U);
    setTimer(2U, 0U);
    (void)isButtonPressed(1U);

    s_man_state   = MAN_INIT;
    g_phase       = ALL_RED;
    g_countdown_s = 1U;
    traffic_set_phase(ALL_RED);
    setTimer(0U, 1000U);
}

void fsm_manual_run(void) {
    switch (s_man_state) {
    case MAN_INIT:
        /* Ignore BTN_2 during 1 s ALL_RED safety clearance */
        (void)isButtonPressed(1U);
        if (isTimerExpired(0U)) {
            manual_enter_held_green(MAN_R1G2, R1G2);
        }
        break;

    case MAN_R1G2:
        if (isButtonPressed(1U)) {
            manual_enter_timed_amber(MAN_R1A2, R1A2);
        }
        break;

    case MAN_R1A2:
        /* Consume & discard rapid BTN_2 presses so amber is never skipped */
        (void)isButtonPressed(1U);
        if (isTimerExpired(2U)) {
            if (g_countdown_s > 1U) {
                g_countdown_s--;
            }
            setTimer(2U, 1000U);
        }
        if (isTimerExpired(0U)) {
            manual_enter_held_green(MAN_G1R2, G1R2);
        }
        break;

    case MAN_G1R2:
        if (isButtonPressed(1U)) {
            manual_enter_timed_amber(MAN_A1R2, A1R2);
        }
        break;

    case MAN_A1R2:
        /* Consume & discard rapid BTN_2 presses so amber is never skipped */
        (void)isButtonPressed(1U);
        if (isTimerExpired(2U)) {
            if (g_countdown_s > 1U) {
                g_countdown_s--;
            }
            setTimer(2U, 1000U);
        }
        if (isTimerExpired(0U)) {
            manual_enter_held_green(MAN_R1G2, R1G2);
        }
        break;

    default:
        fsm_manual_enter();
        break;
    }
}
