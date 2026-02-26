/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    motor.h
  * @brief   DC Motor driver header - controls PWM, direction, and brake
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

/* Motor speed limits */
#define MOTOR_SPEED_MIN    0
#define MOTOR_SPEED_MAX    100
#define MOTOR_RAMP_STEP    1       /* 1% per update */
#define MOTOR_DIR_THRESHOLD 10     /* Max speed for direction change */

/* Direction definitions */
#define MOTOR_DIR_FORWARD  true
#define MOTOR_DIR_REVERSE  false

/* Function prototypes */
void motor_init(void);
void motor_set_speed(uint8_t percent);
void motor_set_direction(bool forward);
void motor_set_brake(bool enable);
void motor_update(void);

/* Manual trigger control */
void motor_manual_control(bool forward_trigger, bool reverse_trigger);

/* Getters */
uint8_t motor_get_speed(void);
uint8_t motor_get_target_speed(void);
bool motor_get_direction(void);
bool motor_get_brake(void);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_H */
