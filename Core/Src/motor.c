/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    motor.c
  * @brief   DC Motor driver implementation
  *          - 20kHz PWM on TIM3_CH1 (PA6)
  *          - Active-Low logic for PWM, FR, BRK
  *          - Soft ramp: 1% per 10ms
  ******************************************************************************
  */
/* USER CODE END Header */

#include "motor.h"
#include "main.h"
#include "tim.h"

/* Private variables */
static uint8_t current_speed = 0;      /* Current actual speed (0-100) */
static uint8_t target_speed = 0;       /* Target speed (0-100) */
static bool current_direction = MOTOR_DIR_FORWARD;
static bool brake_enabled = false;

/* Manual control state */
static uint8_t manual_target_speed = 0;
static bool manual_target_direction = MOTOR_DIR_FORWARD;

/* Private helper: Set PWM duty cycle (Active-Low) */
static void motor_set_pwm(uint8_t percent)
{
    /* Active-Low PWM:
     * CCR1 = ARR when speed = 0% (output always LOW = motor off)
     * CCR1 = 0 when speed = 100% (output always HIGH = full speed)
     */
    uint32_t ccr;

    if (percent == 0) {
        ccr = TIM3->ARR;  /* Output LOW (motor off in active-low) */
    } else {
        /* CCR1 = ARR * (100 - percent) / 100 */
        ccr = (TIM3->ARR * (100 - percent)) / 100;
    }

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
}

/* Private helper: Set FR pin (Active-Low) */
static void motor_set_fr_pin(bool forward)
{
    /* Active-Low: LOW = Forward, HIGH = Reverse (released) */
    if (forward) {
        HAL_GPIO_WritePin(FR_GPIO_Port, FR_Pin, GPIO_PIN_RESET);  /* LOW = Forward */
    } else {
        HAL_GPIO_WritePin(FR_GPIO_Port, FR_Pin, GPIO_PIN_SET);    /* HIGH = Reverse */
    }
}

/* Private helper: Set BRK pin (Active-Low) */
static void motor_set_brk_pin(bool brake)
{
    /* Active-Low: LOW = Brake ON, HIGH = Brake OFF (released) */
    if (brake) {
        HAL_GPIO_WritePin(BRK_GPIO_Port, BRK_Pin, GPIO_PIN_RESET);  /* LOW = Brake */
    } else {
        HAL_GPIO_WritePin(BRK_GPIO_Port, BRK_Pin, GPIO_PIN_SET);    /* HIGH = Release */
    }
}

void motor_init(void)
{
    /* Set initial safe state */
    current_speed = 0;
    target_speed = 0;
    current_direction = MOTOR_DIR_FORWARD;
    brake_enabled = false;

    /* Set pins to safe state (HIGH = released for active-low) */
    motor_set_fr_pin(MOTOR_DIR_FORWARD);
    motor_set_brk_pin(false);

    /* Set PWM to 0% (motor stopped) */
    motor_set_pwm(0);

    /* Start PWM timer */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

void motor_set_speed(uint8_t percent)
{
    if (percent > MOTOR_SPEED_MAX) {
        percent = MOTOR_SPEED_MAX;
    }
    target_speed = percent;
}

void motor_set_direction(bool forward)
{
    /* Only allow direction change at low speed for safety */
    if (current_speed > MOTOR_DIR_THRESHOLD) {
        return;
    }
    current_direction = forward;
    motor_set_fr_pin(forward);
}

void motor_set_brake(bool enable)
{
    brake_enabled = enable;
    motor_set_brk_pin(enable);

    if (enable) {
        /* Brake ON: force PWM to 0% */
        motor_set_pwm(0);
        current_speed = 0;
        target_speed = 0;
    }
}

void motor_update(void)
{
    /* If brake is enabled, don't update speed */
    if (brake_enabled) {
        return;
    }

    /* Soft ramp towards target */
    if (current_speed < target_speed) {
        /* Ramp up */
        if (target_speed - current_speed > MOTOR_RAMP_STEP) {
            current_speed += MOTOR_RAMP_STEP;
        } else {
            current_speed = target_speed;
        }
    } else if (current_speed > target_speed) {
        /* Ramp down */
        if (current_speed - target_speed > MOTOR_RAMP_STEP) {
            current_speed -= MOTOR_RAMP_STEP;
        } else {
            current_speed = target_speed;
        }
    }

    /* Update PWM */
    motor_set_pwm(current_speed);
}

uint8_t motor_get_speed(void)
{
    return current_speed;
}

uint8_t motor_get_target_speed(void)
{
    return target_speed;
}

bool motor_get_direction(void)
{
    return current_direction;
}

/**
  * @brief Manual trigger control for forward/reverse
  * @param forward_trigger true if forward trigger is active (LOW = active)
  * @param reverse_trigger true if reverse trigger is active (LOW = active)
  * @note Implements interlock: both active = stop
  */
void motor_manual_control(bool forward_trigger, bool reverse_trigger)
{
    /* Interlock: both triggers active = stop */
    if (forward_trigger && reverse_trigger) {
        target_speed = 0;
    }
    /* Forward only */
    else if (forward_trigger && !reverse_trigger) {
        /* Must stop before changing direction */
        if (current_speed == 0 || current_direction == MOTOR_DIR_FORWARD) {
            if (current_direction != MOTOR_DIR_FORWARD && current_speed > 0) {
                /* Wrong direction and moving - stop first */
                target_speed = 0;
            } else {
                target_speed = 50;  /* 50% duty cycle */
                if (current_speed == 0) {
                    current_direction = MOTOR_DIR_FORWARD;
                    motor_set_fr_pin(MOTOR_DIR_FORWARD);
                }
            }
        } else {
            /* Need to change direction - stop first */
            target_speed = 0;
        }
    }
    /* Reverse only */
    else if (!forward_trigger && reverse_trigger) {
        /* Must stop before changing direction */
        if (current_speed == 0 || current_direction == MOTOR_DIR_REVERSE) {
            if (current_direction != MOTOR_DIR_REVERSE && current_speed > 0) {
                /* Wrong direction and moving - stop first */
                target_speed = 0;
            } else {
                target_speed = 50;  /* 50% duty cycle */
                if (current_speed == 0) {
                    current_direction = MOTOR_DIR_REVERSE;
                    motor_set_fr_pin(MOTOR_DIR_REVERSE);
                }
            }
        } else {
            /* Need to change direction - stop first */
            target_speed = 0;
        }
    }
    /* Neither trigger = stop */
    else {
        target_speed = 0;
    }
}

bool motor_get_brake(void)
{
    return brake_enabled;
}
