/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_cmd.c
  * @brief   UART command interface implementation
  *          - Non-blocking RX via interrupt
  *          - ASCII command protocol
  ******************************************************************************
  */
/* USER CODE END Header */

#include "uart_cmd.h"
#include "motor.h"
#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

/* Private variables */
static volatile uint8_t rx_buffer[UART_RX_BUF_SIZE];
static volatile uint8_t rx_index = 0;
static volatile uint8_t cmd_ready = 0;
static char tx_buffer[UART_TX_BUF_SIZE];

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

    /* Check command type */
    if (cmd[0] == 'S' || cmd[0] == 's') {
        /* Set speed: Sxxx (000-100) */
        int speed = 0;
        /* Limit input to 3 digits to prevent overflow */
        if (strlen(cmd + 1) <= 3 && sscanf(cmd + 1, "%d", &speed) == 1) {
            if (speed >= MOTOR_SPEED_MIN && speed <= MOTOR_SPEED_MAX) {
                motor_set_speed((uint8_t)speed);
                snprintf(response, sizeof(response), "OK SPEED %d", speed);
            } else {
                strcpy(response, "ERR RANGE");
            }
        } else {
            strcpy(response, "ERR SYNTAX");
        }
    }
    else if (cmd[0] == 'F' || cmd[0] == 'f') {
        /* Direction: F1=forward, F0=reverse */
        if (cmd[1] == '1') {
            if (motor_get_speed() <= MOTOR_DIR_THRESHOLD) {
                motor_set_direction(MOTOR_DIR_FORWARD);
                strcpy(response, "OK DIR FWD");
            } else {
                strcpy(response, "ERR DIR");
            }
        } else if (cmd[1] == '0') {
            if (motor_get_speed() <= MOTOR_DIR_THRESHOLD) {
                motor_set_direction(MOTOR_DIR_REVERSE);
                strcpy(response, "OK DIR REV");
            } else {
                strcpy(response, "ERR DIR");
            }
        } else {
            strcpy(response, "ERR SYNTAX");
        }
    }
    else if (cmd[0] == 'B' || cmd[0] == 'b') {
        /* Brake: B1=on, B0=off */
        if (cmd[1] == '1') {
            motor_set_brake(true);
            strcpy(response, "OK BRAKE ON");
        } else if (cmd[1] == '0') {
            motor_set_brake(false);
            strcpy(response, "OK BRAKE OFF");
        } else {
            strcpy(response, "ERR SYNTAX");
        }
    }
    else if (strncmp(cmd, "STOP", 4) == 0 || strncmp(cmd, "stop", 4) == 0) {
        /* Immediate stop */
        motor_set_speed(0);
        motor_set_brake(false);
        strcpy(response, "OK STOP");
    }
    else if (strncmp(cmd, "STATUS", 6) == 0 || strncmp(cmd, "status", 6) == 0) {
        /* Status query */
        snprintf(response, sizeof(response), "SPD:%d DIR:%s BRK:%s",
                 motor_get_speed(),
                 motor_get_direction() ? "FWD" : "REV",
                 motor_get_brake() ? "ON" : "OFF");
    }
    else {
        strcpy(response, "ERR SYNTAX");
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

    /* Send startup message to verify TX works */
    const char *startup_msg = "DC12CTR Ready\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)startup_msg, strlen(startup_msg), 100);

    /* Enable RX interrupt - check return value */
    HAL_StatusTypeDef status = HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
    if (status == HAL_OK) {
        const char *ok_msg = "RX Init OK\r\n";
        HAL_UART_Transmit(&huart2, (uint8_t *)ok_msg, strlen(ok_msg), 100);
    } else {
        const char *err_msg = "RX Init FAILED\r\n";
        HAL_UART_Transmit(&huart2, (uint8_t *)err_msg, strlen(err_msg), 100);
    }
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

        /* Execute command (outside critical section) */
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
        /* Read the character that was just received */
        uint8_t ch = rx_buffer[0];  /* HAL stored at buffer start */

        /* Echo character back immediately */
        HAL_UART_Transmit(&huart2, &ch, 1, 10);

        /* Check for end of command */
        if (ch == '\r' || ch == '\n') {
            if (rx_index > 0) {
                cmd_ready = 1;
                /* Send marker to show command received */
                HAL_UART_Transmit(&huart2, (uint8_t *)"[CMD]\r\n", 7, 10);
            }
            /* Don't re-arm here - let uart_cmd_process handle it */
        } else if (ch == '\b' || ch == 0x7F) {
            /* Backspace */
            if (rx_index > 0) {
                rx_index--;
            }
            HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
        } else {
            /* Store character and advance */
            rx_index++;
            if (rx_index >= UART_RX_BUF_SIZE - 1) {
                rx_index = 0;
            }
            /* Re-arm for next character */
            HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buffer, 1);
        }
    }
}

/**
  * @brief UART Error callback - re-arm receive on any error
  */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        /* Clear error flags and re-arm receive */
        if (huart->ErrorCode & HAL_UART_ERROR_ORE) {
            __HAL_UART_CLEAR_OREFLAG(huart);
        }
        if (huart->ErrorCode & HAL_UART_ERROR_FE) {
            __HAL_UART_CLEAR_FEFLAG(huart);
        }
        if (huart->ErrorCode & HAL_UART_ERROR_NE) {
            __HAL_UART_CLEAR_NEFLAG(huart);
        }
        rx_index = 0;
        cmd_ready = 0;
        HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_buffer[rx_index], 1);
    }
}
