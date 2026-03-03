/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_cmd.c
  * @brief   UART command interface for multi-motor test stand
  *          - Non-blocking RX via interrupt
  *          - Status query commands
  ******************************************************************************
  */
/* USER CODE END Header */

#include "uart_cmd.h"
#include "motor.h"
#include "fan.h"
#include "switch.h"
#include "led.h"
#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

/* Private variables */
static volatile uint8_t rx_buffer[UART_RX_BUF_SIZE];
static volatile uint8_t rx_index = 0;
static volatile uint8_t cmd_ready = 0;

/* Private function: Send response */
static void uart_send_response(const char *response)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)response, strlen(response), 100);
    HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 10);
}

/* Private function: Parse and execute command */
static void uart_execute_command(const char *cmd)
{
    char response[UART_TX_BUF_SIZE];

    /* STATUS command - query all device states */
    if (strncmp(cmd, "STATUS", 6) == 0 || strncmp(cmd, "status", 6) == 0) {
        int len = 0;
        len += snprintf(response + len, sizeof(response) - len, "MOTORS:");
        for (int i = 0; i < MOTOR_COUNT; i++) {
            motor_state_t s = motor_get_state(i);
            const char *state_str = (s == MOTOR_FORWARD) ? "F" :
                                    (s == MOTOR_REVERSE) ? "R" : "S";
            len += snprintf(response + len, sizeof(response) - len, "%d=%s ", i + 1, state_str);
        }
        len += snprintf(response + len, sizeof(response) - len, "FAN:%s",
                        fan_is_running() ? "ON" : "OFF");
    }
    /* HELP command */
    else if (strncmp(cmd, "HELP", 4) == 0 || strncmp(cmd, "help", 4) == 0) {
        strcpy(response, "Commands: STATUS, HELP, VERSION");
    }
    /* VERSION command */
    else if (strncmp(cmd, "VERSION", 7) == 0 || strncmp(cmd, "version", 7) == 0) {
        strcpy(response, "DC12CTR Multi-Motor Test Stand v2.0");
    }
    else {
        strcpy(response, "ERR Unknown. Send HELP for commands.");
    }

    uart_send_response(response);
}

/**
  * @brief Initialize UART command interface
  */
void uart_cmd_init(void)
{
    rx_index = 0;
    cmd_ready = 0;

    /* Send startup message */
    const char *startup_msg = "DC12CTR Multi-Motor Test Stand v2.0\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)startup_msg, strlen(startup_msg), 100);

    /* Enable RX interrupt */
    HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
}

/**
  * @brief Process UART commands (call in main loop)
  */
void uart_cmd_process(void)
{
    if (cmd_ready) {
        /* Disable UART interrupt during critical section */
        HAL_NVIC_DisableIRQ(USART2_IRQn);

        /* Copy command to local buffer */
        char cmd[UART_RX_BUF_SIZE];
        uint8_t len = rx_index;
        uint8_t i;
        for (i = 0; i < len && i < UART_RX_BUF_SIZE - 1; i++) {
            cmd[i] = (char)rx_buffer[i];
        }
        cmd[i] = '\0';

        /* Reset for next command */
        rx_index = 0;
        cmd_ready = 0;

        /* Re-enable UART interrupt */
        HAL_NVIC_EnableIRQ(USART2_IRQn);

        /* Execute command */
        uart_execute_command(cmd);

        /* Re-enable RX interrupt */
        HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
    }
}

/**
  * @brief UART RX callback (called from HAL)
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        uint8_t ch = rx_buffer[0];

        /* Echo character back */
        HAL_UART_Transmit(&huart2, &ch, 1, 10);

        if (ch == '\r' || ch == '\n') {
            if (rx_index > 0) {
                cmd_ready = 1;
                HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 10);
            }
        } else if (ch == '\b' || ch == 0x7F) {
            if (rx_index > 0) {
                rx_index--;
            }
            HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
        } else {
            rx_index++;
            if (rx_index >= UART_RX_BUF_SIZE - 1) {
                rx_index = 0;
            }
            HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
        }
    }
}

/**
  * @brief UART Error callback
  */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        if (huart->ErrorCode & HAL_UART_ERROR_ORE) {
            __HAL_UART_CLEAR_OREFLAG(huart);
        }
        if (huart->ErrorCode & HAL_UART_ERROR_FE) {
            __HAL_UART_CLEAR_FEFLAG(huart);
        }
        rx_index = 0;
        cmd_ready = 0;
        HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
    }
}
