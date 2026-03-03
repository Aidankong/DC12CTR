/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define PWM_M3_Pin GPIO_PIN_0
#define PWM_M3_GPIO_Port GPIOA
#define PWM_M2_Pin GPIO_PIN_1
#define PWM_M2_GPIO_Port GPIOA
#define LED1_Pin GPIO_PIN_4
#define LED1_GPIO_Port GPIOA
#define LED2_Pin GPIO_PIN_5
#define LED2_GPIO_Port GPIOA
#define LED3_Pin GPIO_PIN_7
#define LED3_GPIO_Port GPIOA
#define LED4_Pin GPIO_PIN_8
#define LED4_GPIO_Port GPIOA
#define PWM_M1_Pin GPIO_PIN_6
#define PWM_M1_GPIO_Port GPIOA
#define BRK_M1_Pin GPIO_PIN_1
#define BRK_M1_GPIO_Port GPIOB
#define FR_M1_Pin GPIO_PIN_0
#define FR_M1_GPIO_Port GPIOB
#define FR_M2_Pin GPIO_PIN_10
#define FR_M2_GPIO_Port GPIOB
#define BRK_M2_Pin GPIO_PIN_11
#define BRK_M2_GPIO_Port GPIOB
#define FR_M3_Pin GPIO_PIN_12
#define FR_M3_GPIO_Port GPIOB
#define BRK_M3_Pin GPIO_PIN_13
#define BRK_M3_GPIO_Port GPIOB
#define FAN_TRIG_Pin GPIO_PIN_14
#define FAN_TRIG_GPIO_Port GPIOB
#define FWD_TRIG_M1_Pin GPIO_PIN_3
#define FWD_TRIG_M1_GPIO_Port GPIOB
#define REV_TRIG_M1_Pin GPIO_PIN_4
#define REV_TRIG_M1_GPIO_Port GPIOB
#define FWD_TRIG_M2_Pin GPIO_PIN_5
#define FWD_TRIG_M2_GPIO_Port GPIOB
#define REV_TRIG_M2_Pin GPIO_PIN_6
#define REV_TRIG_M2_GPIO_Port GPIOB
#define PWM_FAN_Pin GPIO_PIN_7
#define PWM_FAN_GPIO_Port GPIOB
#define FWD_TRIG_M3_Pin GPIO_PIN_8
#define FWD_TRIG_M3_GPIO_Port GPIOB
#define REV_TRIG_M3_Pin GPIO_PIN_9
#define REV_TRIG_M3_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
