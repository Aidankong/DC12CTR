/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    motor.c
  * @brief   Multi-motor driver - controls 3 DC motors with PWM/FR/BRK
  *          - Motor 1: TIM3_CH1 (PA6), FR=PB0, BRK=PB1, 50% duty
  *          - Motor 2: TIM2_CH2 (PA1), FR=PB10, BRK=PB11, 50% duty
  *          - Motor 3: TIM2_CH1 (PA0), FR=PB12, BRK=PB13, 20% duty
  *          - Active-Low logic for PWM, FR, BRK
  ******************************************************************************
  */
/* USER CODE END Header */

#include "motor.h"
#include "main.h"
#include "tim.h"

/* Motor configuration structure */
typedef struct {
    TIM_HandleTypeDef *pwm_timer;
    uint32_t pwm_channel;
    GPIO_TypeDef *fr_port;
    uint16_t fr_pin;
    GPIO_TypeDef *brk_port;
    uint16_t brk_pin;
    uint8_t duty_percent;
    motor_state_t state;
} motor_t;

/* Motor instances */
static motor_t motors[MOTOR_COUNT] = {
    // Motor 1: TIM3_CH1 (PA6), FR=PB0, BRK=PB1, 50% duty
    {&htim3, TIM_CHANNEL_1, FR_M1_GPIO_Port, FR_M1_Pin, BRK_M1_GPIO_Port, BRK_M1_Pin, MOTOR1_DUTY_PERCENT, MOTOR_STOP},
    // Motor 2: TIM2_CH2 (PA1), FR=PB10, BRK=PB11, 50% duty
    {&htim2, TIM_CHANNEL_2, FR_M2_GPIO_Port, FR_M2_Pin, BRK_M2_GPIO_Port, BRK_M2_Pin, MOTOR2_DUTY_PERCENT, MOTOR_STOP},
    // Motor 3: TIM2_CH1 (PA0), FR=PB12, BRK=PB13, 20% duty
    {&htim2, TIM_CHANNEL_1, FR_M3_GPIO_Port, FR_M3_Pin, BRK_M3_GPIO_Port, BRK_M3_Pin, MOTOR3_DUTY_PERCENT, MOTOR_STOP}
};

/* Private helper: Set PWM duty cycle (Active-Low) */
static void motor_set_pwm(motor_t *m, uint8_t percent)
{
    uint32_t ccr;

    if (percent == 0) {
        ccr = m->pwm_timer->Instance->ARR;  /* Output LOW (motor off in active-low) */
    } else {
        /* Active-Low PWM: CCR = ARR * (100 - percent) / 100 */
        ccr = (m->pwm_timer->Instance->ARR * (100 - percent)) / 100;
    }

    __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel, ccr);
}

void motor_init(void)
{
    /* Start PWM channels */
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    /* Initialize all motors to stopped state */
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        motor_set_state(i, MOTOR_STOP);
    }
}

void motor_set_state(uint8_t id, motor_state_t state)
{
    if (id >= MOTOR_COUNT) return;

    motor_t *m = &motors[id];
    m->state = state;

    switch (state) {
        case MOTOR_FORWARD:
            /* FR=0 (Active-Low forward), BRK=1 (release brake) */
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            motor_set_pwm(m, m->duty_percent);
            break;

        case MOTOR_REVERSE:
            /* FR=1 (reverse), BRK=1 (release brake) */
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            motor_set_pwm(m, m->duty_percent);
            break;

        case MOTOR_STOP:
        default:
            /* BRK=0 (apply brake), PWM=0 */
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_RESET);
            motor_set_pwm(m, 0);
            m->state = MOTOR_STOP;
            break;
    }
}

motor_state_t motor_get_state(uint8_t id)
{
    if (id >= MOTOR_COUNT) return MOTOR_STOP;
    return motors[id].state;
}

bool motor_is_running(uint8_t id)
{
    if (id >= MOTOR_COUNT) return false;
    return motors[id].state != MOTOR_STOP;
}
