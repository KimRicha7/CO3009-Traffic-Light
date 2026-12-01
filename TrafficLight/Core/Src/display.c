#include "display.h"
#include "global.h"
#include "lcd.h"
#include "dht20.h"
#include "scheduler.h"
#include <stdio.h>
#include <string.h>

static char     s_prev[2][17];
static uint8_t  s_prev_mode   = 0xFFU;
static uint8_t  s_msg_active  = 0U;
static char     s_msg_buf[17] = {0};
static uint32_t s_msg_task_id = NO_TASK_ID;

static const char *phase_to_str(uint8_t phase) {
    switch (phase) {
    case R1G2:      return "R1-G2";
    case R1A2:      return "R1-A2";
    case G1R2:      return "G1-R2";
    case A1R2:      return "A1-R2";
    case ALL_RED:   return "ALL-R";
    case ALL_AMBER: return "ALL-A";
    case ALL_OFF:   return "OFF  ";
    default:        return "-----";
    }
}

static const char *tune_field_to_str(uint8_t field) {
    switch (field) {
    case TUNE_RED:   return "RED  ";
    case TUNE_GREEN: return "GREEN";
    case TUNE_AMBER: return "AMBER";
    default:         return "RED  ";
    }
}

static uint16_t tune_field_value(uint8_t field) {
    switch (field) {
    case TUNE_RED:   return g_tune_red_s;
    case TUNE_GREEN: return g_tune_green_s;
    case TUNE_AMBER: return g_tune_amber_s;
    default:         return g_tune_red_s;
    }
}

static void display_clear_msg_task(void) {
    s_msg_active  = 0U;
    s_msg_task_id = NO_TASK_ID;
    display_refresh();
}

static void display_format_lines(char line1[17], char line2[17]) {
    char raw1[17];
    char raw2[17];

    switch (g_mode) {
    case MODE_AUTO:
        switch (g_phase) {
        case R1G2: {
            uint16_t r1_s = (uint16_t)((g_countdown_s + g_amber_s) % 100U);
            uint16_t g2_s = (uint16_t)(g_countdown_s % 100U);
            snprintf(raw1, sizeof(raw1), "R1:%2us GRN2:%2us",
                     (unsigned int)r1_s, (unsigned int)g2_s);
            break;
        }
        case R1A2: {
            uint16_t rem_s = (uint16_t)(g_countdown_s % 100U);
            snprintf(raw1, sizeof(raw1), "R1:%2us  A2:%2us",
                     (unsigned int)rem_s, (unsigned int)rem_s);
            break;
        }
        case G1R2: {
            uint16_t g1_s = (uint16_t)(g_countdown_s % 100U);
            uint16_t r2_s = (uint16_t)((g_countdown_s + g_amber_s) % 100U);
            snprintf(raw1, sizeof(raw1), "GRN1:%2us R2:%2us",
                     (unsigned int)g1_s, (unsigned int)r2_s);
            break;
        }
        case A1R2: {
            uint16_t rem_s = (uint16_t)(g_countdown_s % 100U);
            snprintf(raw1, sizeof(raw1), "A1:%2us  R2:%2us",
                     (unsigned int)rem_s, (unsigned int)rem_s);
            break;
        }
        case ALL_RED:
        default:
            snprintf(raw1, sizeof(raw1), "AUTO %s %02us",
                     phase_to_str(g_phase), (unsigned int)(g_countdown_s % 100U));
            break;
        }
        break;

    case MODE_MANUAL:
        if ((g_phase == R1A2) || (g_phase == A1R2) || (g_phase == ALL_RED)) {
            snprintf(raw1, sizeof(raw1), "MANUAL %s %02us",
                     phase_to_str(g_phase), (unsigned int)(g_countdown_s % 100U));
        } else {
            snprintf(raw1, sizeof(raw1), "MANUAL %s", phase_to_str(g_phase));
        }
        break;

    case MODE_TUNING:
        snprintf(raw1, sizeof(raw1), "TUNE %s [%02u]",
                 tune_field_to_str(g_tune_field),
                 (unsigned int)(tune_field_value(g_tune_field) % 100U));
        break;

    default:
        snprintf(raw1, sizeof(raw1), "MODE ERR");
        break;
    }

    if (s_msg_active != 0U) {
        snprintf(raw2, sizeof(raw2), "%s", s_msg_buf);
    } else if (g_mode == MODE_TUNING) {
        snprintf(raw2, sizeof(raw2), "R%02u G%02u A%02u OK?",
                 (unsigned int)(g_tune_red_s % 100U),
                 (unsigned int)(g_tune_green_s % 100U),
                 (unsigned int)(g_tune_amber_s % 100U));
    } else if (dht20_ok() != 0U) {
        int16_t  t_x10 = dht20_get_temp_x10();
        uint16_t h_x10 = dht20_get_hum_x10();
        if (t_x10 < 0) {
            int16_t abs_t = (int16_t)(-t_x10);
            snprintf(raw2, sizeof(raw2), "T:-%1d.%1dC H:%2u.%1u%%",
                     (int)(abs_t / 10), (int)(abs_t % 10),
                     (unsigned int)(h_x10 / 10U), (unsigned int)(h_x10 % 10U));
        } else {
            snprintf(raw2, sizeof(raw2), "T:%2d.%1dC H:%2u.%1u%%",
                     (int)(t_x10 / 10), (int)(t_x10 % 10),
                     (unsigned int)(h_x10 / 10U), (unsigned int)(h_x10 % 10U));
        }
    } else {
        snprintf(raw2, sizeof(raw2), "T:--.-C H:--.-%%");
    }

    snprintf(line1, 17U, "%-16s", raw1);
    snprintf(line2, 17U, "%-16s", raw2);
}

static void display_write_diff_row(uint8_t row, const char new_line[17]) {
    uint8_t col = 0U;
    while (col < 16U) {
        if (new_line[col] == s_prev[row][col]) {
            col++;
            continue;
        }

        uint8_t start = col;
        char    chunk[17];
        uint8_t len = 0U;
        while ((col < 16U) && (new_line[col] != s_prev[row][col])) {
            chunk[len++]        = new_line[col];
            s_prev[row][col]    = new_line[col];
            col++;
        }
        chunk[len] = '\0';

        lcd_set_cursor(row, start);
        lcd_print(chunk);
    }
    s_prev[row][16] = '\0';
}

void display_refresh(void) {
    char line1[17];
    char line2[17];

    if (g_mode != s_prev_mode) {
        s_prev_mode = g_mode;
        memset(s_prev, 0, sizeof(s_prev));

        /* Drop any leftover error banner from the previous mode */
        if (s_msg_task_id != NO_TASK_ID) {
            (void)SCH_Delete_Task(s_msg_task_id);
            s_msg_task_id = NO_TASK_ID;
        }
        s_msg_active = 0U;
    }

    display_format_lines(line1, line2);
    display_write_diff_row(0U, line1);
    display_write_diff_row(1U, line2);
}

void display_message(const char *line2, uint16_t ms) {
    if (line2 == 0) {
        return;
    }

    if (s_msg_task_id != NO_TASK_ID) {
        (void)SCH_Delete_Task(s_msg_task_id);
        s_msg_task_id = NO_TASK_ID;
    }

    snprintf(s_msg_buf, sizeof(s_msg_buf), "%-16s", line2);
    s_msg_active = 1U;

    uint32_t ticks = (ms >= 10U) ? ((uint32_t)ms / 10U) : 1U;
    s_msg_task_id  = SCH_Add_Task(display_clear_msg_task, ticks, 0U);

    display_refresh();
}
