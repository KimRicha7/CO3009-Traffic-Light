#include "software_timer.h"

static uint32_t s_timer_counter[NUM_TIMERS] = {0};
static uint8_t  s_timer_flag[NUM_TIMERS]    = {0};

void setTimer(uint8_t i, uint32_t ms) {
    if (i >= NUM_TIMERS) {
        return;
    }
    if (ms == 0U) {
        s_timer_counter[i] = 0U;
        s_timer_flag[i]    = 0U;
        return;
    }

    /* Convert ms to 10 ms scheduler ticks, clamping small positive values to 1 tick */
    uint32_t ticks = ms / 10U;
    if (ticks == 0U) {
        ticks = 1U;
    }
    s_timer_counter[i] = ticks;
    s_timer_flag[i]    = 0U;
}

uint8_t isTimerExpired(uint8_t i) {
    if (i >= NUM_TIMERS) {
        return 0U;
    }
    if (s_timer_flag[i] != 0U) {
        s_timer_flag[i] = 0U;
        return 1U;
    }
    return 0U;
}

void timerRun(void) {
    for (uint8_t i = 0; i < NUM_TIMERS; i++) {
        if (s_timer_counter[i] > 0U) {
            s_timer_counter[i]--;
            if (s_timer_counter[i] == 0U) {
                s_timer_flag[i] = 1U;
            }
        }
    }
}
