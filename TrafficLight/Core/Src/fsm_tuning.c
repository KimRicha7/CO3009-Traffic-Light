#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "display.h"

#define TUNE_GREEN_MIN  1U
#define TUNE_GREEN_MAX  60U
#define TUNE_AMBER_MIN  1U
#define TUNE_AMBER_MAX  9U
#define TUNE_RED_MIN    2U
#define TUNE_RED_MAX    69U

static uint8_t s_amber_on = 1U;

static void tuning_load_pending(void) {
    g_tune_red_s   = g_red_s;
    g_tune_green_s = g_green_s;
    g_tune_amber_s = g_amber_s;
}

static void tuning_adjust_selected(int8_t delta) {
    switch (g_tune_field) {
    case TUNE_RED:
        if ((delta > 0) && (g_tune_red_s < TUNE_RED_MAX)) {
            g_tune_red_s++;
        } else if ((delta < 0) && (g_tune_red_s > TUNE_RED_MIN)) {
            g_tune_red_s--;
        }
        break;

    case TUNE_GREEN:
        if ((delta > 0) && (g_tune_green_s < TUNE_GREEN_MAX)) {
            g_tune_green_s++;
        } else if ((delta < 0) && (g_tune_green_s > TUNE_GREEN_MIN)) {
            g_tune_green_s--;
        }
        break;

    case TUNE_AMBER:
        if ((delta > 0) && (g_tune_amber_s < TUNE_AMBER_MAX)) {
            g_tune_amber_s++;
        } else if ((delta < 0) && (g_tune_amber_s > TUNE_AMBER_MIN)) {
            g_tune_amber_s--;
        }
        break;

    default:
        break;
    }
}

static void tuning_validate_and_commit(void) {
    uint8_t range_ok = (g_tune_green_s >= TUNE_GREEN_MIN) && (g_tune_green_s <= TUNE_GREEN_MAX)
                    && (g_tune_amber_s >= TUNE_AMBER_MIN) && (g_tune_amber_s <= TUNE_AMBER_MAX)
                    && (g_tune_red_s   >= TUNE_RED_MIN)   && (g_tune_red_s   <= TUNE_RED_MAX);

    if (!range_ok) {
        tuning_load_pending();
        display_message("ERR: RANGE", 2000U);
        return;
    }

    if (g_tune_red_s != (uint16_t)(g_tune_green_s + g_tune_amber_s)) {
        tuning_load_pending();
        display_message("ERR: R != G + A", 2000U);
        return;
    }

    g_red_s   = g_tune_red_s;
    g_green_s = g_tune_green_s;
    g_amber_s = g_tune_amber_s;
    display_message("SAVED! OK", 1000U);
}

void fsm_tuning_enter(void) {
    setTimer(0U, 0U);
    setTimer(2U, 0U);

    tuning_load_pending();
    g_tune_field  = TUNE_RED;
    g_phase       = ALL_AMBER;
    g_countdown_s = 0U;

    s_amber_on = 1U;
    (void)isButtonShortReleased(1U);
    traffic_set_phase(ALL_AMBER);
    setTimer(1U, 500U); /* 1 Hz amber blink (500 ms ON / 500 ms OFF) */
}

void fsm_tuning_run(void) {
    if (isTimerExpired(1U)) {
        s_amber_on = (s_amber_on == 0U) ? 1U : 0U;
        traffic_set_phase((s_amber_on != 0U) ? ALL_AMBER : ALL_OFF);
        setTimer(1U, 500U);
    }

    if (isButtonLongPressed(1U)) {
        tuning_validate_and_commit();
        return;
    }

    /* Short tap (released before 1 s) selects the next light; a hold only confirms */
    (void)isButtonPressed(1U);
    if (isButtonShortReleased(1U)) {
        switch (g_tune_field) {
        case TUNE_RED:
            g_tune_field = TUNE_GREEN;
            break;
        case TUNE_GREEN:
            g_tune_field = TUNE_AMBER;
            break;
        case TUNE_AMBER:
        default:
            g_tune_field = TUNE_RED;
            break;
        }
    }

    if (isButtonPressed(2U) || isButtonRepeat(2U)) {
        tuning_adjust_selected(1);
    }

    if (isButtonPressed(3U) || isButtonRepeat(3U)) {
        tuning_adjust_selected(-1);
    }
}
