/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_cmd.h
  * @brief   UART command interface header
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __UART_CMD_H
#define __UART_CMD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Buffer sizes */
#define UART_RX_BUF_SIZE  64
#define UART_TX_BUF_SIZE  128

/* Function prototypes */
void uart_cmd_init(void);
void uart_cmd_process(void);

#ifdef __cplusplus
}
#endif

#endif /* __UART_CMD_H */
