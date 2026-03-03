/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    motor.h
  * @brief   Multi-motor driver header - controls 3 DC motors
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MOTOR_H
#define __MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* Motor IDs */
#define MOTOR_ID_1   0
#define MOTOR_ID_2   1
#define MOTOR_ID_3   2
#define MOTOR_COUNT  3

/* Default duty cycles */
#define MOTOR1_DUTY_PERCENT   50
#define MOTOR2_DUTY_PERCENT   50
#define MOTOR3_DUTY_PERCENT   20

/* Motor state enum */
typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_REVERSE
} motor_state_t;

/* Function prototypes */
void motor_init(void);
void motor_set_state(uint8_t id, motor_state_t state);
motor_state_t motor_get_state(uint8_t id);
bool motor_is_running(uint8_t id);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_H */
