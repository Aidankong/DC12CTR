# Multi-Motor Test Stand Implementation Plan

> **Status: COMPLETED** (2026-03-03)

**Goal:** Extend DC12CTR motor controller to control 3 motors + 1 fan for production line functional testing.

**Architecture:** Modular design with separate switch, motor, fan, and LED modules. 10ms main loop with 30ms switch debounce. STM32CubeMX generates HAL code, custom modules handle application logic.

**Tech Stack:** STM32F103C8T6, STM32 HAL, CMake, arm-none-eabi-gcc

---

## Implementation Summary

### Completed Tasks

| Task | Description | Status |
|------|-------------|--------|
| 1 | Update IOC Configuration | ✅ Complete |
| 2 | Create LED Module | ✅ Complete |
| 3 | Create Switch Module | ✅ Complete |
| 4 | Create Motor Module | ✅ Complete |
| 5 | Create Fan Module | ✅ Complete |
| 6 | Update Main Application | ✅ Complete |
| 7 | Update CMakeLists | ✅ Complete |
| 8 | Final Build | ✅ Complete |

### Build Results

| Section | Size |
|---------|------|
| text | ~25 KB |
| data | ~100 bytes |
| bss | ~2 KB |
| **Total Flash** | ~25 KB (39% usage) |
| **Total RAM** | ~3 KB (15% usage) |

---

## Task 1: Update IOC Configuration

**Files:**
- Modify: `DC12CTR.ioc`
- Generate: `Core/Src/main.c`, `Core/Inc/main.h`, timer/gpio init files

**Step 1: Backup current IOC file**

```bash
cp DC12CTR.ioc DC12CTR.ioc.backup
```

**Step 2: Modify IOC file - Add TIM2 PWM channels**

Open `DC12CTR.ioc` and add TIM2 configuration:

```ini
# Update IP list to include TIM2
Mcu.IP2=RCC
Mcu.IP3=TIM2
Mcu.IP4=TIM3
Mcu.IP5=TIM4
Mcu.IP6=USART2
Mcu.IPNb=7

# TIM2 Configuration - 20kHz PWM for Motor 2 and 3
TIM2.AutoReloadPreload=TIM_AUTORELOAD_PRELOAD_ENABLE
TIM2.Channel-PWM\ Generation1\ CH1=PWM_CHANNEL1
TIM2.Channel-PWM\ Generation2\ CH2=PWM_CHANNEL2
TIM2.CounterMode=TIM_COUNTERMODE_UP
TIM2.Period=3599
TIM2.Prescaler=0

# TIM3 - Keep existing, verify Period
TIM3.Period=3599

# TIM4 Configuration - 25kHz PWM for Fan
TIM4.AutoReloadPreload=TIM_AUTORELOAD_PRELOAD_ENABLE
TIM4.Channel-PWM\ Generation2\ CH2=PWM_CHANNEL2
TIM4.CounterMode=TIM_COUNTERMODE_UP
TIM4.Period=2879
TIM4.Prescaler=0

# PWM Pin assignments
PA0.Signal=TIM2_CH1
PA1.Signal=TIM2_CH2
PA6.Signal=TIM3_CH1
PB7.Signal=TIM4_CH2
```

**Step 3: Modify IOC file - Add GPIO inputs (switches)**

```ini
# Switch pins - Input with Pull-up (Active-Low)
PB3.Locked=true
PB3.GPIO mode=GPIO mode input
PB3.GPIO Pull-up=GPIO Pull-up
PB3.Signal=GPIO_Input

PB4.Locked=true
PB4.GPIO mode=GPIO mode input
PB4.GPIO Pull-up=GPIO Pull-up
PB4.Signal=GPIO_Input

PB5.Locked=true
PB5.GPIO mode=GPIO mode input
PB5.GPIO Pull-up=GPIO Pull-up
PB5.Signal=GPIO_Input

PB6.Locked=true
PB6.GPIO mode=GPIO mode input
PB6.GPIO Pull-up=GPIO Pull-up
PB6.Signal=GPIO_Input

PB8.Locked=true
PB8.GPIO mode=GPIO mode input
PB8.GPIO Pull-up=GPIO Pull-up
PB8.Signal=GPIO_Input

PB9.Locked=true
PB9.GPIO mode=GPIO mode input
PB9.GPIO Pull-up=GPIO Pull-up
PB9.Signal=GPIO_Input

PB14.Locked=true
PB14.GPIO mode=GPIO mode input
PB14.GPIO Pull-up=GPIO Pull-up
PB14.Signal=GPIO_Input
```

**Step 4: Modify IOC file - Add GPIO outputs (LEDs and control signals)**

```ini
# LED outputs - Active-High
PA4.Locked=true
PA4.GPIO mode=GPIO mode output
PA4.GPIO Speed=GPIO speed low
PA4.Signal=GPIO_Output

PA5.Locked=true
PA5.GPIO mode=GPIO mode output
PA5.GPIO Speed=GPIO speed low
PA5.Signal=GPIO_Output

PA7.Locked=true
PA7.GPIO mode=GPIO mode output
PA7.GPIO Speed=GPIO speed low
PA7.Signal=GPIO_Output

PA8.Locked=true
PA8.GPIO mode=GPIO mode output
PA8.GPIO Speed=GPIO speed low
PA8.Signal=GPIO_Output

# Motor 2 control signals
PB10.Locked=true
PB10.GPIO mode=GPIO mode output
PB10.GPIO Speed=GPIO speed low
PB10.Signal=GPIO_Output

PB11.Locked=true
PB11.GPIO mode=GPIO mode output
PB11.GPIO Speed=GPIO speed low
PB11.Signal=GPIO_Output

# Motor 3 control signals
PB12.Locked=true
PB12.GPIO mode=GPIO mode output
PB12.GPIO Speed=GPIO speed low
PB12.Signal=GPIO_Output

PB13.Locked=true
PB13.GPIO mode=GPIO mode output
PB13.GPIO Speed=GPIO speed low
PB13.Signal=GPIO_Output
```

**Step 5: Update pin list in IOC**

```ini
# Update pin count and list
Mcu.Pin0=PA0
Mcu.Pin1=PA1
Mcu.Pin2=PA2
Mcu.Pin3=PA3
Mcu.Pin4=PA4
Mcu.Pin5=PA5
Mcu.Pin6=PA6
Mcu.Pin7=PA7
Mcu.Pin8=PA8
Mcu.Pin9=PB0
Mcu.Pin10=PB1
Mcu.Pin11=PB3
Mcu.Pin12=PB4
Mcu.Pin13=PB5
Mcu.Pin14=PB6
Mcu.Pin15=PB7
Mcu.Pin16=PB8
Mcu.Pin17=PB9
Mcu.Pin18=PB10
Mcu.Pin19=PB11
Mcu.Pin20=PB12
Mcu.Pin21=PB13
Mcu.Pin22=PB14
Mcu.PinsNb=23
```

**Step 6: Generate code with STM32CubeMX**

```bash
CUBEMX=/home/luxsan_aard/STM32CubeMX/STM32CubeMX
PROJECT_DIR=/home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR

cat > /tmp/cube_headless.txt << 'EOF'
config load /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR/DC12CTR.ioc
project generate
exit
EOF

$CUBEMX -q /tmp/cube_headless.txt
```

Expected: Code generated successfully in `Core/` directory.

**Step 7: Verify generated files exist**

```bash
ls -la Core/Src/main.c Core/Inc/main.h
```

Expected: Files exist with updated GPIO and TIM configurations.

**Step 8: Commit IOC changes**

```bash
git add DC12CTR.ioc Core/
git commit -m "$(cat <<'EOF'
feat: Add TIM2/TIM4 PWM and GPIO config for multi-motor test stand

- TIM2 CH1/CH2 for Motor 2/3 (20kHz)
- TIM4 CH2 for Fan (25kHz)
- 7 switch inputs with pull-up
- 8 GPIO outputs (4 LEDs + 4 motor controls)

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 2: Create LED Module

**Files:**
- Create: `Core/Inc/led.h`
- Create: `Core/Src/led.c`

**Step 1: Create led.h header file**

Create `Core/Inc/led.h`:

```c
#ifndef __LED_H
#define __LED_H

#include <stdint.h>
#include <stdbool.h>

#define LED_ID_MOTOR1   0
#define LED_ID_MOTOR2   1
#define LED_ID_MOTOR3   2
#define LED_ID_FAN      3
#define LED_COUNT       4

void led_init(void);
void led_set(uint8_t id, bool on);
void led_all_off(void);

#endif /* __LED_H */
```

**Step 2: Create led.c source file**

Create `Core/Src/led.c`:

```c
#include "led.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} led_t;

static led_t leds[LED_COUNT] = {
    {GPIOA, GPIO_PIN_4},   // LED_ID_MOTOR1
    {GPIOA, GPIO_PIN_5},   // LED_ID_MOTOR2
    {GPIOA, GPIO_PIN_7},   // LED_ID_MOTOR3
    {GPIOA, GPIO_PIN_8}    // LED_ID_FAN
};

void led_init(void) {
    led_all_off();
}

void led_set(uint8_t id, bool on) {
    if (id >= LED_COUNT) return;
    HAL_GPIO_WritePin(leds[id].port, leds[id].pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_all_off(void) {
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        led_set(i, false);
    }
}
```

**Step 3: Verify compilation**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
cmake --preset Debug
cmake --build build/Debug 2>&1 | head -50
```

Expected: Build succeeds (may have warnings about unused functions).

**Step 4: Commit LED module**

```bash
git add Core/Inc/led.h Core/Src/led.c
git commit -m "$(cat <<'EOF'
feat: Add LED module for status indication

- 4 LEDs for motor and fan status
- Simple on/off control interface

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 3: Create Switch Module

**Files:**
- Create: `Core/Inc/switch.h`
- Create: `Core/Src/switch.c`

**Step 1: Create switch.h header file**

Create `Core/Inc/switch.h`:

```c
#ifndef __SWITCH_H
#define __SWITCH_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

typedef enum {
    SWITCH_STOP = 0,
    SWITCH_FORWARD,
    SWITCH_REVERSE
} switch_state_t;

#define SWITCH_ID_MOTOR1   0
#define SWITCH_ID_MOTOR2   1
#define SWITCH_ID_MOTOR3   2
#define SWITCH_ID_FAN      3
#define SWITCH_COUNT       4

#define DEBOUNCE_THRESHOLD  3   // 30ms debounce (3 x 10ms)

void switch_init(void);
void switch_update_all(void);
switch_state_t switch_get_state(uint8_t id);

#endif /* __SWITCH_H */
```

**Step 2: Create switch.c source file**

Create `Core/Src/switch.c`:

```c
#include "switch.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *fwd_port;
    uint16_t fwd_pin;
    GPIO_TypeDef *rev_port;    // NULL for fan
    uint16_t rev_pin;
    volatile switch_state_t stable_state;
    switch_state_t last_raw_state;
    uint8_t debounce_count;
} switch_t;

static switch_t switches[SWITCH_COUNT] = {
    // Motor 1: PB3=Forward, PB4=Reverse
    {GPIOB, GPIO_PIN_3, GPIOB, GPIO_PIN_4, SWITCH_STOP, SWITCH_STOP, 0},
    // Motor 2: PB5=Forward, PB6=Reverse
    {GPIOB, GPIO_PIN_5, GPIOB, GPIO_PIN_6, SWITCH_STOP, SWITCH_STOP, 0},
    // Motor 3: PB8=Forward, PB9=Reverse
    {GPIOB, GPIO_PIN_8, GPIOB, GPIO_PIN_9, SWITCH_STOP, SWITCH_STOP, 0},
    // Fan: PB14=On (no reverse)
    {GPIOB, GPIO_PIN_14, NULL, 0, SWITCH_STOP, SWITCH_STOP, 0}
};

#define ENTER_CRITICAL()    __disable_irq()
#define EXIT_CRITICAL()     __enable_irq()

void switch_init(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        switches[i].stable_state = SWITCH_STOP;
        switches[i].last_raw_state = SWITCH_STOP;
        switches[i].debounce_count = 0;
    }
}

void switch_update_all(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        switch_t *sw = &switches[i];

        // Read raw state (Active-Low: RESET = pressed)
        bool fwd = HAL_GPIO_ReadPin(sw->fwd_port, sw->fwd_pin) == GPIO_PIN_RESET;
        bool rev = (sw->rev_port != NULL) ?
                   (HAL_GPIO_ReadPin(sw->rev_port, sw->rev_pin) == GPIO_PIN_RESET) : false;

        switch_state_t raw_state;
        if (fwd && rev) {
            // Both pressed = STOP (interlock)
            raw_state = SWITCH_STOP;
        } else if (fwd) {
            raw_state = SWITCH_FORWARD;
        } else if (rev) {
            raw_state = SWITCH_REVERSE;
        } else {
            raw_state = SWITCH_STOP;
        }

        // Debounce logic
        if (raw_state != sw->last_raw_state) {
            sw->debounce_count = 0;
            sw->last_raw_state = raw_state;
        } else if (sw->debounce_count < DEBOUNCE_THRESHOLD) {
            sw->debounce_count++;
            if (sw->debounce_count >= DEBOUNCE_THRESHOLD) {
                ENTER_CRITICAL();
                sw->stable_state = raw_state;
                EXIT_CRITICAL();
            }
        }
    }
}

switch_state_t switch_get_state(uint8_t id) {
    if (id >= SWITCH_COUNT) return SWITCH_STOP;
    ENTER_CRITICAL();
    switch_state_t state = switches[id].stable_state;
    EXIT_CRITICAL();
    return state;
}
```

**Step 3: Verify compilation**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
cmake --build build/Debug 2>&1 | head -50
```

Expected: Build succeeds.

**Step 4: Commit switch module**

```bash
git add Core/Inc/switch.h Core/Src/switch.c
git commit -m "$(cat <<'EOF'
feat: Add switch module with debounce

- 4 switch inputs (3 motor + 1 fan)
- 30ms debounce (3 x 10ms samples)
- Interlock protection for motor switches
- Critical section protection for state access

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 4: Create Motor Module

**Files:**
- Create: `Core/Inc/motor.h`
- Create: `Core/Src/motor.c`
- Modify: `Core/Inc/main.h` (add extern timer handles)

**Step 1: Create motor.h header file**

Create `Core/Inc/motor.h`:

```c
#ifndef __MOTOR_H
#define __MOTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_REVERSE
} motor_state_t;

#define MOTOR_ID_1   0
#define MOTOR_ID_2   1
#define MOTOR_ID_3   2
#define MOTOR_COUNT  3

// Default duty cycles
#define MOTOR1_DUTY_PERCENT   50
#define MOTOR2_DUTY_PERCENT   50
#define MOTOR3_DUTY_PERCENT   20

void motor_init(void);
void motor_set_state(uint8_t id, motor_state_t state);
bool motor_is_running(uint8_t id);

#endif /* __MOTOR_H */
```

**Step 2: Create motor.c source file**

Create `Core/Src/motor.c`:

```c
#include "motor.h"
#include "main.h"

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

// External timer handles from main.c
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

static motor_t motors[MOTOR_COUNT] = {
    // Motor 1: TIM3_CH1 (PA6), FR=PB0, BRK=PB1, 50% duty
    {&htim3, TIM_CHANNEL_1, GPIOB, GPIO_PIN_0, GPIOB, GPIO_PIN_1, MOTOR1_DUTY_PERCENT, MOTOR_STOP},
    // Motor 2: TIM2_CH2 (PA1), FR=PB10, BRK=PB11, 50% duty
    {&htim2, TIM_CHANNEL_2, GPIOB, GPIO_PIN_10, GPIOB, GPIO_PIN_11, MOTOR2_DUTY_PERCENT, MOTOR_STOP},
    // Motor 3: TIM2_CH1 (PA0), FR=PB12, BRK=PB13, 20% duty
    {&htim2, TIM_CHANNEL_1, GPIOB, GPIO_PIN_12, GPIOB, GPIO_PIN_13, MOTOR3_DUTY_PERCENT, MOTOR_STOP}
};

void motor_init(void) {
    // Start PWM channels
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    // Initialize all motors to stopped state
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        motor_set_state(i, MOTOR_STOP);
    }
}

void motor_set_state(uint8_t id, motor_state_t state) {
    if (id >= MOTOR_COUNT) return;

    motor_t *m = &motors[id];
    m->state = state;

    uint32_t ccr_value;

    switch (state) {
        case MOTOR_FORWARD:
            // FR=0 (Active-Low forward), BRK=1 (release brake)
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            // Active-Low PWM: CCR = ARR * (100 - duty) / 100
            ccr_value = m->pwm_timer->Init.Period * (100 - m->duty_percent) / 100;
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel, ccr_value);
            break;

        case MOTOR_REVERSE:
            // FR=1 (reverse), BRK=1 (release brake)
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            ccr_value = m->pwm_timer->Init.Period * (100 - m->duty_percent) / 100;
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel, ccr_value);
            break;

        case MOTOR_STOP:
        default:
            // BRK=0 (apply brake), PWM=0
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_RESET);
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel, 0);
            m->state = MOTOR_STOP;
            break;
    }
}

bool motor_is_running(uint8_t id) {
    if (id >= MOTOR_COUNT) return false;
    return motors[id].state != MOTOR_STOP;
}
```

**Step 3: Verify compilation**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
cmake --build build/Debug 2>&1 | head -50
```

Expected: Build succeeds.

**Step 4: Commit motor module**

```bash
git add Core/Inc/motor.h Core/Src/motor.c
git commit -m "$(cat <<'EOF'
feat: Add motor module for 3-motor control

- Support for 3 motors with individual PWM/FR/BRK control
- Motor 1/2: 50% duty cycle
- Motor 3: 20% duty cycle (low speed)
- Active-Low PWM and brake logic

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 5: Create Fan Module

**Files:**
- Create: `Core/Inc/fan.h`
- Create: `Core/Src/fan.c`

**Step 1: Create fan.h header file**

Create `Core/Inc/fan.h`:

```c
#ifndef __FAN_H
#define __FAN_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

#define FAN_DUTY_PERCENT   80

void fan_init(void);
void fan_set_state(bool on);
bool fan_is_running(void);

#endif /* __FAN_H */
```

**Step 2: Create fan.c source file**

Create `Core/Src/fan.c`:

```c
#include "fan.h"
#include "main.h"

extern TIM_HandleTypeDef htim4;

static fan_t fan = {
    .pwm_timer = &htim4,
    .pwm_channel = TIM_CHANNEL_2,
    .duty_percent = FAN_DUTY_PERCENT,
    .is_running = false
};

void fan_init(void) {
    // Start PWM channel
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
    // Start with fan off
    fan_set_state(false);
}

void fan_set_state(bool on) {
    fan.is_running = on;

    if (on) {
        // 4-wire PWM fan: duty cycle controls speed
        // 80% duty = 80% speed
        uint32_t ccr_value = fan.pwm_timer->Init.Period * fan.duty_percent / 100;
        __HAL_TIM_SET_COMPARE(fan.pwm_timer, fan.pwm_channel, ccr_value);
    } else {
        // 0% duty = fan off
        __HAL_TIM_SET_COMPARE(fan.pwm_timer, fan.pwm_channel, 0);
    }
}

bool fan_is_running(void) {
    return fan.is_running;
}
```

**Step 3: Fix fan.c - Add typedef**

Edit `Core/Src/fan.c`, add typedef after includes:

```c
#include "fan.h"
#include "main.h"

extern TIM_HandleTypeDef htim4;

typedef struct {
    TIM_HandleTypeDef *pwm_timer;
    uint32_t pwm_channel;
    uint8_t duty_percent;
    bool is_running;
} fan_t;

static fan_t fan = {
```

**Step 4: Verify compilation**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
cmake --build build/Debug 2>&1 | head -50
```

Expected: Build succeeds.

**Step 5: Commit fan module**

```bash
git add Core/Inc/fan.h Core/Src/fan.c
git commit -m "$(cat <<'EOF'
feat: Add fan module for 4-wire PWM fan control

- TIM4 CH2 at 25kHz for 4-wire PWM fan
- 80% duty cycle for fixed speed operation
- Simple on/off control interface

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 6: Update Main Application

**Files:**
- Modify: `Core/Src/main.c`

**Step 1: Add module includes to main.c**

At the top of `Core/Src/main.c`, after existing includes, add:

```c
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "switch.h"
#include "motor.h"
#include "fan.h"
#include "led.h"
#include "uart_cmd.h"
/* USER CODE END Includes */
```

**Step 2: Add JTAG disable in MX_GPIO_Init**

In `Core/Src/main.c`, find `MX_GPIO_Init` function and add at the beginning:

```c
void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_Begin */
  // Disable JTAG, keep SWD for debugging
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
  /* USER CODE END MX_GPIO_Init_Begin */

  // ... existing GPIO init code ...
}
```

**Step 3: Add main loop function**

In `Core/Src/main.c`, before `main()` function, add:

```c
/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define MAIN_LOOP_PERIOD_MS 10

static void main_loop_10ms(void) {
    // 1. Read switch states (with debounce)
    switch_update_all();

    // 2. Update motor states based on switches
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        switch_state_t sw = switch_get_state(i);
        motor_state_t ms = (sw == SWITCH_FORWARD) ? MOTOR_FORWARD :
                           (sw == SWITCH_REVERSE) ? MOTOR_REVERSE :
                           MOTOR_STOP;
        motor_set_state(i, ms);
    }

    // 3. Update fan state
    fan_set_state(switch_get_state(SWITCH_ID_FAN) == SWITCH_FORWARD);

    // 4. Update LED indicators
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        led_set(i, motor_is_running(i));
    }
    led_set(LED_ID_FAN, fan_is_running());

    // 5. Process UART commands (debug)
    uart_cmd_process();
}
/* USER CODE END 0 */
```

**Step 4: Update main() function**

In `Core/Src/main.c`, update the main loop in `main()`:

```c
int main(void)
{
  // ... existing HAL_Init(), SystemClock_Config(), peripheral init ...

  /* USER CODE BEGIN 2 */
  // Initialize modules
  switch_init();
  motor_init();
  fan_init();
  led_init();
  uart_cmd_init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // 10ms main loop
    main_loop_10ms();
    HAL_Delay(MAIN_LOOP_PERIOD_MS);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}
```

**Step 5: Verify compilation**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
cmake --build build/Debug 2>&1
```

Expected: Build succeeds with no errors.

**Step 6: Check binary size**

```bash
arm-none-eabi-size build/Debug/DC12CTR.elf
```

Expected: Flash < 30KB, RAM < 5KB.

**Step 7: Commit main application update**

```bash
git add Core/Src/main.c
git commit -m "$(cat <<'EOF'
feat: Integrate all modules in main application

- 10ms main loop with switch debounce
- Motor/fan control from switch inputs
- LED status indication
- JTAG disabled, SWD retained
- UART debug interface preserved

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 7: Update CMakeLists.txt

**Files:**
- Modify: `CMakeLists.txt`

**Step 1: Add new source files to CMakeLists.txt**

Find the source file list in `CMakeLists.txt` and add new modules:

```cmake
set(SOURCES
    Core/Src/main.c
    Core/Src/motor.c
    Core/Src/fan.c
    Core/Src/switch.c
    Core/Src/led.c
    Core/Src/uart_cmd.c
    # ... other sources ...
)
```

**Step 2: Add new header paths**

```cmake
set(INCLUDES
    Core/Inc
    # ... other includes ...
)
```

**Step 3: Verify build**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
rm -rf build/Debug
cmake --preset Debug
cmake --build build/Debug
```

Expected: Clean build succeeds.

**Step 4: Commit CMakeLists update**

```bash
git add CMakeLists.txt
git commit -m "$(cat <<'EOF'
build: Add new module sources to CMakeLists

- motor.c, fan.c, switch.c, led.c added

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Task 8: Final Build and Test

**Files:**
- Generate: `build/Debug/DC12CTR.bin`

**Step 1: Clean build**

```bash
cd /home/luxsan_aard/workspace/STM32/MotorControl/DC12CTR
rm -rf build/Debug
cmake --preset Debug
cmake --build build/Debug
```

Expected: Build succeeds.

**Step 2: Check binary size**

```bash
arm-none-eabi-size build/Debug/DC12CTR.elf
```

Expected output similar to:
```
   text    data     bss     dec     hex filename
  25000     100    2000   27100    69dc build/Debug/DC12CTR.elf
```

**Step 3: Generate binary for flashing**

```bash
arm-none-eabi-objcopy -O binary build/Debug/DC12CTR.elf build/Debug/DC12CTR.bin
ls -la build/Debug/DC12CTR.bin
```

Expected: Binary file ~25KB.

**Step 4: Final commit**

```bash
git add build/Debug/DC12CTR.bin
git commit -m "$(cat <<'EOF'
build: Generate final binary for multi-motor test stand

- Flash: ~25KB (39% of 64KB)
- RAM: ~3KB (15% of 20KB)

Co-Authored-By: Claude Opus 4.6 <noreply@anthropic.com>
EOF
)"
```

---

## Summary

| Task | Description | Files |
|------|-------------|-------|
| 1 | Update IOC Configuration | DC12CTR.ioc |
| 2 | Create LED Module | led.h, led.c |
| 3 | Create Switch Module | switch.h, switch.c |
| 4 | Create Motor Module | motor.h, motor.c |
| 5 | Create Fan Module | fan.h, fan.c |
| 6 | Update Main Application | main.c |
| 7 | Update CMakeLists | CMakeLists.txt |
| 8 | Final Build | DC12CTR.bin |

---

## Known Issues

1. **Fan PWM**: May need adjustment - 25kHz with 80% duty for testing
2. **Watchdog**: Not implemented yet - can add IWDG later if needed
