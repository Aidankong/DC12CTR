#include "switch.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *fwd_port;
    uint16_t fwd_pin;
    GPIO_TypeDef *rev_port;    // NULL for fan
    uint16_t rev_pin;
    volatile switch_state_t stable_state;
    switch_state_t last_raw_state;
    uint8_t debounce_count;
} switch_t;

static switch_t switches[SWITCH_COUNT] = {
    // Motor 1: FWD_TRIG_M1=PB3, REV_TRIG_M1=PB4
    {FWD_TRIG_M1_GPIO_Port, FWD_TRIG_M1_Pin, REV_TRIG_M1_GPIO_Port, REV_TRIG_M1_Pin, SWITCH_STOP, SWITCH_STOP, 0},
    // Motor 2: FWD_TRIG_M2=PB5, REV_TRIG_M2=PB6
    {FWD_TRIG_M2_GPIO_Port, FWD_TRIG_M2_Pin, REV_TRIG_M2_GPIO_Port, REV_TRIG_M2_Pin, SWITCH_STOP, SWITCH_STOP, 0},
    // Motor 3: FWD_TRIG_M3=PB8, REV_TRIG_M3=PB9
    {FWD_TRIG_M3_GPIO_Port, FWD_TRIG_M3_Pin, REV_TRIG_M3_GPIO_Port, REV_TRIG_M3_Pin, SWITCH_STOP, SWITCH_STOP, 0},
    // Fan: FAN_TRIG=PB14 (no reverse)
    {FAN_TRIG_GPIO_Port, FAN_TRIG_Pin, NULL, 0, SWITCH_STOP, SWITCH_STOP, 0}
};

#define ENTER_CRITICAL()    __disable_irq()
#define EXIT_CRITICAL()     __enable_irq()

void switch_init(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        switches[i].stable_state = SWITCH_STOP;
        switches[i].last_raw_state = SWITCH_STOP;
        switches[i].debounce_count = 0;
    }
}

void switch_update_all(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        switch_t *sw = &switches[i];

        // Read raw state (Active-Low: RESET = pressed)
        bool fwd = HAL_GPIO_ReadPin(sw->fwd_port, sw->fwd_pin) == GPIO_PIN_RESET;
        bool rev = (sw->rev_port != NULL) ?
                   (HAL_GPIO_ReadPin(sw->rev_port, sw->rev_pin) == GPIO_PIN_RESET) : false;

        switch_state_t raw_state;
        if (fwd && rev) {
            // Both pressed = STOP (interlock)
            raw_state = SWITCH_STOP;
        } else if (fwd) {
            raw_state = SWITCH_FORWARD;
        } else if (rev) {
            raw_state = SWITCH_REVERSE;
        } else {
            raw_state = SWITCH_STOP;
        }

        // Debounce logic
        if (raw_state != sw->last_raw_state) {
            sw->debounce_count = 0;
            sw->last_raw_state = raw_state;
        } else if (sw->debounce_count < DEBOUNCE_THRESHOLD) {
            sw->debounce_count++;
            if (sw->debounce_count >= DEBOUNCE_THRESHOLD) {
                ENTER_CRITICAL();
                sw->stable_state = raw_state;
                EXIT_CRITICAL();
            }
        }
    }
}

switch_state_t switch_get_state(uint8_t id) {
    if (id >= SWITCH_COUNT) return SWITCH_STOP;
    ENTER_CRITICAL();
    switch_state_t state = switches[id].stable_state;
    EXIT_CRITICAL();
    return state;
}
