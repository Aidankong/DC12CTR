#include "fan.h"
#include "main.h"
#include "tim.h"

static bool fan_running = false;

void fan_init(void) {
    /* Start PWM channel */
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
    /* Start with fan off */
    fan_set_state(false);
}

void fan_set_state(bool on) {
    fan_running = on;

    if (on) {
        /* 4-wire PWM fan: duty cycle controls speed
         * 80% duty = 80% speed
         * Note: Fan PWM is typically Active-High (unlike motor PWM)
         */
        uint32_t ccr = (htim4.Instance->ARR * FAN_DUTY_PERCENT) / 100;
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, ccr);
    } else {
        /* 0% duty = fan off */
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, 0);
    }
}

bool fan_is_running(void) {
    return fan_running;
}
