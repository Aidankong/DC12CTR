# DC12CTR Motor Control Design Document

> **Note:** This is the original single-motor design. For the current multi-motor test stand design, see [Multi-Motor Test Stand Design](2026-03-03-multi-motor-test-stand-design.md).

**Date:** 2026-02-26
**Target MCU:** STM32F103C8T6
**Motor Module:** CDM MOTOR BL290-011 12VDC

## 1. System Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                         MAIN APPLICATION                         │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────────────┐   │
│  │   main.c     │  │   motor.c    │  │     uart_cmd.c       │   │
│  │              │  │              │  │                      │   │
│  │ - Init       │──│ - motor_init │──│ - uart_cmd_init      │   │
│  │ - Main Loop  │  │ - motor_set  │  │ - uart_cmd_process   │   │
│  │ - Trigger    │  │ - motor_     │  │ - Command Parser     │   │
│  │   Polling    │  │   manual_    │  │ - Protocol Handler   │   │
│  │              │  │   control    │  │                      │   │
│  └──────────────┘  └──────────────┘  └──────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
          │                  │                    │
          ▼                  ▼                    ▼
┌─────────────────────────────────────────────────────────────────┐
│                      HAL DRIVER LAYER                            │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────────┐     │
│  │   GPIO   │  │   TIM    │  │  USART   │  │    NVIC      │     │
│  │ (OD Out) │  │ (20kHz)  │  │ (115200) │  │ (Interrupts) │     │
│  └──────────┘  └──────────┘  └──────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────────┘
          │                  │                    │
          ▼                  ▼                    ▼
┌─────────────────────────────────────────────────────────────────┐
│                      HARDWARE LAYER                              │
│  PB0 (FR)     PA6 (PWM/TIM3_CH1)    PB1 (BRK)    PA2/PA3 (UART) │
│  Open-Drain   Active-Low PWM        Open-Drain   115200 8N1     │
│                                                                  │
│  PB3 (FWD_TRIG)    PB4 (REV_TRIG)                                │
│  Input + Pull-up   Input + Pull-up                               │
│  Low = Forward     Low = Reverse                                 │
└─────────────────────────────────────────────────────────────────┘
```

## 2. Hardware Configuration

### Pin Mapping

| Signal | Pin | Mode | Configuration |
|--------|-----|------|---------------|
| PWM | PA6 | TIM3_CH1 | 20kHz PWM, Active-Low, PSC=0, ARR=3599 |
| FR (Direction) | PB0 | GPIO Output Open-Drain | Active-Low, Pull-up, Initial High |
| BRK (Brake) | PB1 | GPIO Output Open-Drain | Active-Low, Pull-up, Initial High |
| FWD_TRIG | PB3 | GPIO Input | Pull-up, Low = Forward trigger |
| REV_TRIG | PB4 | GPIO Input | Pull-up, Low = Reverse trigger |
| UART_TX | PA2 | USART2_TX | 115200 baud, 8N1 |
| UART_RX | PA3 | USART2_RX | 115200 baud, 8N1, Interrupt |

### Clock Configuration

```
HSE (8MHz) → PLL (x9) → SYSCLK (72MHz)
                     → APB1 (36MHz) → TIM2/3/4 (72MHz)
                     → APB2 (72MHz) → TIM1 (72MHz)
```

### PWM Timer Calculation

```
Target Frequency: 20kHz
TIM3 Clock: 72MHz (APB1 timer clock)

PWM Frequency = TIM_CLK / ((PSC + 1) × (ARR + 1))
20000 = 72000000 / ((0 + 1) × (ARR + 1))
ARR = 3599

Duty Resolution: 0-3599 (3600 steps, ~0.028% per step)
```

### Active-Low PWM Implementation

```
For speed_percent = X%:
  CCR1 = ARR × (100 - X) / 100

Example: speed = 50%
  CCR1 = 3599 × 50 / 100 = 1799

Result:
  - Output LOW for counts 0-1799 (50% of period)
  - Output HIGH for counts 1800-3599 (50% of period)
  → Effective: 50% duty cycle in Active-Low logic
```

## 3. Module Design

### 3.1 Motor Driver (motor.c/h)

**Responsibilities:**
- PWM control via TIM3
- Direction control via PB0 (FR)
- Brake control via PB1 (BRK)
- Soft ramp implementation
- Manual trigger control logic
- Safe startup sequence

**API:**
```c
// Initialization
void motor_init(void);

// Control
void motor_set_speed(uint8_t percent);    // 0-100%
void motor_set_direction(bool forward);   // true=forward, false=reverse
void motor_set_brake(bool enable);        // true=brake, false=release
void motor_update(void);                  // Call every 10ms

// Manual Trigger Control
void motor_manual_control(bool forward_trigger, bool reverse_trigger);

// State Query
uint8_t motor_get_speed(void);
uint8_t motor_get_target_speed(void);
bool motor_get_direction(void);
bool motor_get_brake(void);
```

### 3.2 Manual Trigger Control Logic

| FWD_TRIG | REV_TRIG | Motor Action |
|----------|----------|--------------|
| HIGH | HIGH | 停止 |
| LOW | HIGH | 正转 50% |
| HIGH | LOW | 反转 50% |
| LOW | LOW | 停止 (互锁保护) |

**Safety Features:**
- Interlock: Both triggers active = stop
- Direction change only when speed = 0
- Fixed 50% duty cycle
- Soft ramp (1%/10ms)

### 3.3 UART Command (uart_cmd.c/h)

**Command Protocol:**

| Command | Format | Example | Response |
|---------|--------|---------|----------|
| Set Speed | `Sxxx` | `S060` | `OK SPEED 60` |
| Forward | `F1` | `F1` | `OK DIR FWD` |
| Reverse | `F0` | `F0` | `OK DIR REV` |
| Brake On | `B1` | `B1` | `OK BRAKE ON` |
| Brake Off | `B0` | `B0` | `OK BRAKE OFF` |
| Stop | `STOP` | `STOP` | `OK STOP` |
| Status | `STATUS` | `STATUS` | `SPD:60 DIR:FWD BRK:OFF` |

## 4. Safety Constraints

### Startup Safety Sequence
```
1. PWM output = 0% (motor stopped)
2. FR pin = HIGH (released, forward default)
3. BRK pin = HIGH (released, no brake)
4. Ramp target = 0%
```

### Runtime Safety Rules

| Rule | Constraint | Implementation |
|------|------------|----------------|
| Ramp Rate | Max 1% per 10ms | `motor_update()` limits step change |
| Direction Change | Only when speed = 0 | Checked in `motor_manual_control()` |
| Brake Priority | Brake overrides PWM | When brake active, force PWM=0% |
| Speed Clamp | Input range 0-100% | Reject values outside range |
| Interlock | Both triggers = stop | `motor_manual_control()` logic |

## 5. File Structure

```
Core/
├── Inc/
│   ├── main.h          // Pin definitions
│   ├── motor.h         // Motor driver API
│   └── uart_cmd.h      // UART command API
└── Src/
    ├── main.c          // Main loop, trigger polling
    ├── motor.c         // Motor driver implementation
    ├── uart_cmd.c      // UART command implementation
    ├── tim.c           // TIM3 PWM (generated)
    ├── usart.c         // USART2 (generated)
    └── gpio.c          // GPIO init (generated)
```

## 6. Main Loop Design

```c
int main(void) {
    // HAL Init, Clock Config (generated by CubeMX)

    // USER CODE BEGIN 2
    motor_init();
    uart_cmd_init();
    last_motor_update = HAL_GetTick();
    // USER CODE END 2

    while (1) {
        // USER CODE BEGIN 3
        uart_cmd_process();

        // Update motor state every 10ms
        if (HAL_GetTick() - last_motor_update >= 10) {
            // Read trigger inputs (LOW = active)
            bool fwd_trig = (HAL_GPIO_ReadPin(FWD_TRIG_GPIO_Port, FWD_TRIG_Pin) == GPIO_PIN_RESET);
            bool rev_trig = (HAL_GPIO_ReadPin(REV_TRIG_GPIO_Port, REV_TRIG_Pin) == GPIO_PIN_RESET);

            // Apply manual control logic
            motor_manual_control(fwd_trig, rev_trig);

            // Update motor state (soft ramp)
            motor_update();

            last_motor_update = HAL_GetTick();
        }
        // USER CODE END 3
    }
}
```

## 7. Build Results

| Section | Size |
|---------|------|
| text | 19,204 bytes (18.75 KB) |
| data | 92 bytes |
| bss | 2,124 bytes |
| **Total RAM** | 2,216 bytes (2.16 KB) |
| **Total Flash** | 19,296 bytes (18.84 KB) |
| **Flash Usage** | 29.44% |

## 8. Usage

### Flash Firmware
```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

### Manual Trigger Test
1. 无跳线 → 电机停止
2. PB3 接 GND → 正转 50%
3. PB4 接 GND → 反转 50%
4. 两个都接 GND → 停止 (互锁保护)
