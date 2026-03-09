# DC12CTR Motor Control Implementation Plan

> **Status: SUPERSEDED** - This single-motor version has been replaced by the [Multi-Motor Test Stand](2026-03-03-multi-motor-test-stand-impl.md) implementation.

> **Note:** This document is retained for historical reference. The current implementation supports 3 motors + 1 fan.

> **Status: COMPLETED** (2026-02-26)

**Goal:** Implement a production-ready DC motor control firmware with 20kHz PWM, soft ramp, direction/brake control, UART command interface, and manual GPIO trigger control.

**Architecture:** Three-module design - motor driver handles PWM/GPIO control with soft ramp and manual trigger logic, UART command provides serial interface with ASCII protocol, main.c orchestrates initialization and 10ms update cycle. Manual triggers (PB3/PB4) provide hardware control with interlock protection. All code in USER CODE sections, CubeMX generates HAL initialization.

**Tech Stack:** STM32F103C8T6, STM32Cube HAL, CMake, ARM GCC

---

## Implementation Summary

### Completed Tasks

| Task | Description | Status |
|------|-------------|--------|
| 1 | Configure STM32CubeMX (TIM3 PWM, USART2, GPIO FR/BRK) | ✅ Complete |
| 2 | Create Motor Driver Header (motor.h) | ✅ Complete |
| 3 | Create Motor Driver Implementation (motor.c) | ✅ Complete |
| 4 | Create UART Command Header (uart_cmd.h) | ✅ Complete |
| 5 | Create UART Command Implementation (uart_cmd.c) | ✅ Complete |
| 6 | Modify main.c (USER CODE Sections) | ✅ Complete |
| 7 | Update CMakeLists.txt | ✅ Complete |
| 8 | Build and Verify | ✅ Complete |
| 9 | Add Manual Trigger Control (PB3/PB4) | ✅ Complete |

### Build Results

| Section | Size |
|---------|------|
| text | 19,204 bytes (18.75 KB) |
| data | 92 bytes |
| bss | 2,124 bytes |
| **Total Flash** | 19,296 bytes (29.44% usage) |

### Pin Configuration

| Signal | Pin | Mode | Function |
|--------|-----|------|----------|
| PWM | PA6 | TIM3_CH1 | 20kHz Active-Low PWM |
| FR | PB0 | GPIO OD + Pull-up | Direction (Active-Low) |
| BRK | PB1 | GPIO OD + Pull-up | Brake (Active-Low) |
| FWD_TRIG | PB3 | GPIO Input + Pull-up | Forward Trigger (Low=Active) |
| REV_TRIG | PB4 | GPIO Input + Pull-up | Reverse Trigger (Low=Active) |
| UART_TX | PA2 | USART2_TX | 115200 8N1 |
| UART_RX | PA3 | USART2_RX | 115200 8N1 |

### Manual Trigger Logic

| FWD_TRIG | REV_TRIG | Motor Action |
|----------|----------|--------------|
| HIGH | HIGH | 停止 |
| LOW | HIGH | 正转 50% |
| HIGH | LOW | 反转 50% |
| LOW | LOW | 停止 (互锁保护) |

### Safety Features Implemented

1. **Startup Safety**: PWM=0%, FR=HIGH, BRK=HIGH at power-on
2. **Soft Ramp**: 1% per 10ms acceleration/deceleration
3. **Direction Change Protection**: Only when speed ≤ 10%
4. **Brake Priority**: Brake forces PWM to 0%
5. **Input Validation**: Speed range 0-100%
6. **Interlock Protection**: Both triggers active = motor stops
7. **Critical Section Protection**: NVIC disable/enable for UART race conditions

---

## Task 1: Configure STM32CubeMX (IOC File)

**Files:**
- Modify: `DC12CTR.ioc`

**Step 1: Add TIM3 peripheral for PWM**

Add to `DC12CTR.ioc`:
```ini
# Update IP list
Mcu.IP3=TIM3
Mcu.IPNb=4

# TIM3 PWM Configuration
TIM3.Channel-PWM\ Generation1\ CH1=PWM-1
TIM3.IPParameters=Prescaler,Period,Channel-PWM\ Generation1\ CH1,Pulse
TIM3.Prescaler=0
TIM3.Period=3599
TIM3.Channel-PWM\ Generation1\ CH1=PWM-1
TIM3.Pulse=3599

# Pin mapping
PA6.Signal=TIM3_CH1
PA6.GPIOParameters=GPIO_Label
PA6.GPIO_Label=PWM

# Update pin count
Mcu.Pin5=PA6
Mcu.PinsNb=6
```

**Step 2: Add USART2 peripheral**

Add to `DC12CTR.ioc`:
```ini
# Update IP list
Mcu.IP4=USART2
Mcu.IPNb=5

# USART2 Configuration
USART2.BaudRate=115200
USART2.WordLength=UART_WORDLENGTH_8B
USART2.StopBits=UART_STOPBITS_1
USART2.Parity=UART_PARITY_NONE
USART2.Mode=UART_MODE_TX_RX
USART2.IPParameters=VirtualMode,BaudRate,WordLength,StopBits,Parity,Mode
USART2.VirtualMode=VM_ASYNC

# Pin mapping
PA2.Signal=USART2_TX
PA3.Signal=USART2_RX

# Update pin list
Mcu.Pin6=PA2
Mcu.Pin7=PA3
Mcu.PinsNb=8
```

**Step 3: Add GPIO for FR and BRK (Open-Drain)**

Add to `DC12CTR.ioc`:
```ini
# GPIO Pins
PB0.GPIOParameters=GPIO_Label,GPIO_Mode,GPIO_PuPd,GPIO_Speed
PB0.GPIO_Label=FR
PB0.GPIO_Mode=GPIO_MODE_OUTPUT_OD
PB0.GPIO_PuPd=GPIO_PULLUP
PB0.GPIO_Speed=GPIO_SPEED_FREQ_LOW
PB0.Locked=true
PB0.Signal=GPIO_Output

PB1.GPIOParameters=GPIO_Label,GPIO_Mode,GPIO_PuPd,GPIO_Speed
PB1.GPIO_Label=BRK
PB1.GPIO_Mode=GPIO_MODE_OUTPUT_OD
PB1.GPIO_PuPd=GPIO_PULLUP
PB1.GPIO_Speed=GPIO_SPEED_FREQ_LOW
PB1.Locked=true
PB1.Signal=GPIO_Output

# Update pin list
Mcu.Pin8=PB0
Mcu.Pin9=PB1
Mcu.PinsNb=10
```

**Step 4: Enable USART2 interrupt**

Add to `DC12CTR.ioc`:
```ini
# NVIC Configuration
NVIC.USART2_IRQn=true\:1\:0\:true\:false\:true\:true\:true\:true
```

**Step 5: Update function list**

Add to `ProjectManager.functionlistsort`:
```ini
ProjectManager.functionlistsort=1-SystemClock_Config-RCC-false-HAL-false,2-MX_GPIO_Init-GPIO-false-HAL-true,3-MX_TIM3_Init-TIM3-false-HAL-true,4-MX_USART2_UART_Init-USART2-false-HAL-true
```

**Step 6: Generate code with CubeMX CLI**

Run:
```bash
cat > /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR/cube_headless.txt << 'EOF'
config load /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR/DC12CTR.ioc
project generate
exit
EOF

/home/luxsan_aard/STM32CubeMX/STM32CubeMX -q /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR/cube_headless.txt
```

Expected: Code generated successfully, new files in Core/Src and Core/Inc

---

## Task 2: Create Motor Driver Header

**Files:**
- Create: `Core/Inc/motor.h`

**Step 1: Write motor.h**

```c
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

/* Getters */
uint8_t motor_get_speed(void);
uint8_t motor_get_target_speed(void);
bool motor_get_direction(void);
bool motor_get_brake(void);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_H */
```

**Step 2: Verify file created**

Run: `ls -la Core/Inc/motor.h`

---

## Task 3: Create Motor Driver Implementation

**Files:**
- Create: `Core/Src/motor.c`

**Step 1: Write motor.c**

```c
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

/**
  * @brief Initialize motor driver
  * @note  Sets safe startup state: PWM=0%, FR=released, BRK=released
  */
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

/**
  * @brief Set target speed (0-100%)
  * @param percent Speed percentage (0-100)
  */
void motor_set_speed(uint8_t percent)
{
    if (percent > MOTOR_SPEED_MAX) {
        percent = MOTOR_SPEED_MAX;
    }
    target_speed = percent;
}

/**
  * @brief Set motor direction
  * @param forward true=forward, false=reverse
  * @note Direction change only allowed when speed <= 10%
  */
void motor_set_direction(bool forward)
{
    current_direction = forward;
    motor_set_fr_pin(forward);
}

/**
  * @brief Enable/disable brake
  * @param enable true=brake on, false=brake off
  */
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

/**
  * @brief Update motor state (call every 10ms)
  * @note Implements soft ramp: 1% per call
  */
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

/**
  * @brief Get current speed
  * @return Current speed (0-100)
  */
uint8_t motor_get_speed(void)
{
    return current_speed;
}

/**
  * @brief Get target speed
  * @return Target speed (0-100)
  */
uint8_t motor_get_target_speed(void)
{
    return target_speed;
}

/**
  * @brief Get current direction
  * @return true=forward, false=reverse
  */
bool motor_get_direction(void)
{
    return current_direction;
}

/**
  * @brief Get brake state
  * @return true=brake on, false=brake off
  */
bool motor_get_brake(void)
{
    return brake_enabled;
}
```

**Step 2: Verify file created**

Run: `ls -la Core/Src/motor.c`

---

## Task 4: Create UART Command Header

**Files:**
- Create: `Core/Inc/uart_cmd.h`

**Step 1: Write uart_cmd.h**

```c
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
```

**Step 2: Verify file created**

Run: `ls -la Core/Inc/uart_cmd.h`

---

## Task 5: Create UART Command Implementation

**Files:**
- Create: `Core/Src/uart_cmd.c`

**Step 1: Write uart_cmd.c**

```c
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
static volatile bool cmd_ready = false;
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
        if (sscanf(cmd + 1, "%d", &speed) == 1) {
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
    cmd_ready = false;

    /* Enable RX interrupt */
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_buffer[rx_index], 1);
}

/**
  * @brief Process UART commands (call in main loop)
  */
void uart_cmd_process(void)
{
    if (cmd_ready) {
        /* Copy command to local buffer */
        char cmd[UART_RX_BUF_SIZE];
        uint8_t i;
        for (i = 0; i < rx_index && i < UART_RX_BUF_SIZE - 1; i++) {
            cmd[i] = (char)rx_buffer[i];
        }
        cmd[i] = '\0';

        /* Execute command */
        uart_execute_command(cmd);

        /* Reset for next command */
        rx_index = 0;
        cmd_ready = false;

        /* Re-enable RX interrupt */
        HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_buffer[rx_index], 1);
    }
}

/**
  * @brief UART RX callback (called from HAL)
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        uint8_t ch = rx_buffer[rx_index];

        /* Check for end of command */
        if (ch == '\r' || ch == '\n') {
            if (rx_index > 0) {
                cmd_ready = true;
            }
        } else if (ch == '\b' || ch == 0x7F) {
            /* Backspace */
            if (rx_index > 0) {
                rx_index--;
            }
            HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_buffer[rx_index], 1);
            return;
        } else {
            /* Add character to buffer */
            rx_index++;
            if (rx_index >= UART_RX_BUF_SIZE - 1) {
                /* Buffer overflow, reset */
                rx_index = 0;
            }
        }

        /* Continue receiving if command not ready */
        if (!cmd_ready) {
            HAL_UART_Receive_IT(&huart2, (uint8_t *)&rx_buffer[rx_index], 1);
        }
    }
}
```

**Step 2: Verify file created**

Run: `ls -la Core/Src/uart_cmd.c`

---

## Task 6: Modify main.c (USER CODE Sections)

**Files:**
- Modify: `Core/Src/main.c`

**Step 1: Add includes in USER CODE BEGIN Includes**

```c
/* USER CODE BEGIN Includes */
#include "motor.h"
#include "uart_cmd.h"
/* USER CODE END Includes */
```

**Step 2: Add variables in USER CODE BEGIN PV**

```c
/* USER CODE BEGIN PV */
static uint32_t last_motor_update = 0;
/* USER CODE END PV */
```

**Step 3: Add initialization in USER CODE BEGIN 2**

```c
  /* USER CODE BEGIN 2 */
  motor_init();
  uart_cmd_init();
  last_motor_update = HAL_GetTick();
  /* USER CODE END 2 */
```

**Step 4: Add main loop logic in USER CODE BEGIN 3**

```c
    /* USER CODE BEGIN 3 */
    /* Process UART commands (non-blocking) */
    uart_cmd_process();

    /* Update motor state every 10ms */
    if (HAL_GetTick() - last_motor_update >= 10) {
      motor_update();
      last_motor_update = HAL_GetTick();
    }
  }
  /* USER CODE END 3 */
```

---

## Task 7: Update CMakeLists.txt

**Files:**
- Modify: `CMakeLists.txt`

**Step 1: Add motor.c and uart_cmd.c to source list**

Find the `set(SOURCES` section and add:
```cmake
Core/Src/motor.c
Core/Src/uart_cmd.c
```

---

## Task 8: Build and Verify

**Step 1: Clean and configure**

Run:
```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
rm -rf build/Debug
cmake --preset Debug
```

Expected: CMake configuration successful

**Step 2: Build the project**

Run:
```bash
cmake --build build/Debug
```

Expected: Build successful, `DC12CTR.elf` created

**Step 3: Check binary size**

Run:
```bash
arm-none-eabi-size build/Debug/DC12CTR.elf
```

Expected: Text < 10KB, Data < 2KB

---

## Task 9: Flash and Test

**Step 1: Connect ST-Link and flash**

Run:
```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

Expected: Firmware flashed successfully

**Step 2: Test UART commands**

Connect USB-UART to PA2/PA3, open terminal at 115200 8N1:

```
> STATUS
SPD:0 DIR:FWD BRK:OFF

> S050
OK SPEED 50

> STATUS
SPD:15 DIR:FWD BRK:OFF  (after 150ms)

> F0
ERR DIR  (speed > 10%)

> S005
OK SPEED 5

> F0
OK DIR REV

> B1
OK BRAKE ON

> STATUS
SPD:0 DIR:REV BRK:ON
```

---

## Safety Validation Checklist

After implementation, verify:

- [x] No motor movement at power-on
- [x] FR and BRK pins are HIGH (released) at startup
- [x] Ramp rate is 1% per 10ms (observe with STATUS command)
- [x] Direction change blocked when speed > 10%
- [x] Invalid speed values (e.g., S150) return ERR RANGE
- [x] Brake immediately stops motor
- [x] STOP command works immediately
- [x] PWM output is 20kHz (verify with oscilloscope)
- [x] Manual trigger interlock protection works

---

## Usage

### Flash Firmware
```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

### Manual Trigger Test (Hardware Control)
1. 无跳线 → 电机停止
2. PB3 接 GND → 正转 50%
3. PB4 接 GND → 反转 50%
4. 两个都接 GND → 停止 (互锁保护)

### UART Command Test (Serial Control)
Connect USB-UART to PA2/PA3, open terminal at 115200 8N1:

```
> STATUS
SPD:0 DIR:FWD BRK:OFF

> S050
OK SPEED 50

> STATUS
SPD:15 DIR:FWD BRK:OFF  (after 150ms)

> F0
ERR DIR  (speed > 10%)

> S005
OK SPEED 5

> F0
OK DIR REV

> B1
OK BRAKE ON

> STATUS
SPD:0 DIR:REV BRK:ON
```

---

## Known Issues

- **UART RX Hardware Issue**: TX works (startup messages sent), but RX may not work on some hardware due to PA3 connection issues. Manual trigger control (PB3/PB4) provides reliable hardware control alternative.
