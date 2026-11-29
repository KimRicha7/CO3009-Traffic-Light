#include "fsm_mode.h"
#include "global.h"
#include "button.h"
#include "lcd.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"

static uint8_t s_initialized = 0U;

static void fsm_clear_aux_buttons(void) {
    for (uint8_t i = 1U; i < NUM_BUTTONS; i++) {
        (void)isButtonPressed(i);
        (void)isButtonLongPressed(i);
        (void)isButtonRepeat(i);
        (void)isButtonShortReleased(i);
    }
}

void fsm_mode_run(void) {
    if (s_initialized == 0U) {
        s_initialized = 1U;
        g_mode = MODE_AUTO;
        fsm_automatic_enter();
    }

    if (isButtonPressed(0)) {
        fsm_clear_aux_buttons();
        lcd_clear();

        switch (g_mode) {
        case MODE_AUTO:
            g_mode = MODE_MANUAL;
            fsm_manual_enter();
            break;

        case MODE_MANUAL:
            g_mode = MODE_TUNING;
            fsm_tuning_enter();
            break;

        case MODE_TUNING:
        default:
            g_mode = MODE_AUTO;
            fsm_automatic_enter();
            break;
        }
    }

    switch (g_mode) {
    case MODE_AUTO:
        fsm_automatic_run();
        break;

    case MODE_MANUAL:
        fsm_manual_run();
        break;

    case MODE_TUNING:
        fsm_tuning_run();
        break;

    default:
        g_mode = MODE_AUTO;
        fsm_automatic_enter();
        break;
    }
}
