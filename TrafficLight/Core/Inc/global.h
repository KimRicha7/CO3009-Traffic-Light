#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

enum Mode {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
};

enum Color {
    RED = 0,
    AMBER,
    GREEN,
    OFF
};

enum Phase {
    R1G2 = 0,
    R1A2,
    G1R2,
    A1R2,
    ALL_RED,
    ALL_AMBER,
    ALL_OFF
};

enum TuneField {
    TUNE_RED = 0,
    TUNE_GREEN,
    TUNE_AMBER
};

extern uint8_t  g_mode;
extern uint16_t g_red_s;
extern uint16_t g_green_s;
extern uint16_t g_amber_s;
extern uint8_t  g_phase;
extern uint16_t g_countdown_s;

extern uint8_t  g_tune_field;
extern uint16_t g_tune_red_s;
extern uint16_t g_tune_green_s;
extern uint16_t g_tune_amber_s;

#endif /* INC_GLOBAL_H_ */
