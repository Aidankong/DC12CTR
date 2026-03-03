#ifndef __SWITCH_H
#define __SWITCH_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

typedef enum {
    SWITCH_STOP = 0,
    SWITCH_FORWARD,
    SWITCH_REVERSE
} switch_state_t;

#define SWITCH_ID_MOTOR1   0
#define SWITCH_ID_MOTOR2   1
#define SWITCH_ID_MOTOR3   2
#define SWITCH_ID_FAN      3
#define SWITCH_COUNT       4

#define DEBOUNCE_THRESHOLD  3   // 30ms debounce (3 x 10ms)

void switch_init(void);
void switch_update_all(void);
switch_state_t switch_get_state(uint8_t id);

#endif /* __SWITCH_H */
