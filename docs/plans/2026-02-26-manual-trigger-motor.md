# Manual Trigger Motor Control Implementation Plan

> **Note:** This single-motor implementation has been superseded by the [Multi-Motor Test Stand](2026-03-03-multi-motor-test-stand-impl.md) which uses toggle switches with debounce for 3 motors + 1 fan.

> **Status: COMPLETED** (2026-02-26) - SUPERSEDED

**Goal:** Add manual GPIO trigger inputs (PB3/PB4) to control motor forward/reverse at 50% duty cycle with low-level active triggers.

**Architecture:** Two GPIO inputs with pull-up resistors read motor direction commands. Main loop polls inputs every 10ms, applies interlock protection (both active = stop), and controls motor through existing motor.c driver with soft-ramp for safe direction changes.

**Tech Stack:** STM32F103C8T6, STM32Cube HAL, CMake, ARM GCC

---

## Implementation Summary

### Completed Tasks

| Task | Description | Status |
|------|-------------|--------|
| 1 | Update CubeMX Configuration (Add PB3, PB4 GPIO Inputs) | ✅ Complete |
| 2 | Verify main.h Pin Definitions | ✅ Complete |
| 3 | Update motor.h with New Function | ✅ Complete |
| 4 | Update motor.c with Manual Control Logic | ✅ Complete |
| 5 | Update main.c to Read Triggers and Control Motor | ✅ Complete |
| 6 | Build and Verify | ✅ Complete |

### Build Results

| Section | Size |
|---------|------|
| text | 19,204 bytes (18.75 KB) |
| data | 92 bytes |
| bss | 2,124 bytes |
| **Total Flash** | 19,296 bytes (29.44% usage) |

### Pin Configuration

| Signal | Pin | Mode | Trigger |
|--------|-----|------|---------|
| FWD_TRIG | PB3 | GPIO Input + Pull-up | LOW = Forward |
| REV_TRIG | PB4 | GPIO Input + Pull-up | LOW = Reverse |
| PWM | PA6 | TIM3_CH1 | 20kHz Active-Low |
| FR | PB0 | GPIO OD + Pull-up | Direction |
| BRK | PB1 | GPIO OD + Pull-up | Brake |

### Behavior Logic

| FWD_TRIG | REV_TRIG | Motor Action |
|----------|----------|--------------|
| HIGH | HIGH | 停止 |
| LOW | HIGH | 正转 50% |
| HIGH | LOW | 反转 50% |
| LOW | LOW | 停止 (互锁保护) |

### Safety Features Implemented

1. **Interlock Protection**: Both triggers active = motor stops
2. **Direction Change Protection**: Motor must be at 0% speed before changing direction
3. **Soft Ramp**: 1% per 10ms acceleration/deceleration
4. **Fixed Duty Cycle**: 50% when triggered
5. **Active-Low Inputs**: Safe default (disconnected = HIGH = no trigger)

---

## Original Task Details

### Task 1: Update CubeMX Configuration (Add PB3, PB4 GPIO Inputs)

**Files:**
- Modify: `DC12CTR.ioc`

Added to IOC file:
```ini
Mcu.Pin10=PB3
Mcu.Pin11=PB4
Mcu.PinsNb=12

PB3.GPIOParameters=GPIO_Label,GPIO_Mode,GPIO_PuPd
PB3.GPIO_Label=FWD_TRIG
PB3.GPIO_Mode=GPIO_MODE_INPUT
PB3.GPIO_PuPd=GPIO_PULLUP
PB3.Locked=true
PB3.Signal=GPIO_Input

PB4.GPIOParameters=GPIO_Label,GPIO_Mode,GPIO_PuPd
PB4.GPIO_Label=REV_TRIG
PB4.GPIO_Mode=GPIO_MODE_INPUT
PB4.GPIO_PuPd=GPIO_PULLUP
PB4.Locked=true
PB4.Signal=GPIO_Input
```

### Task 3: Update motor.h with New Function

**Files:**
- Modify: `Core/Inc/motor.h`

Added function prototype:
```c
/* Manual trigger control */
void motor_manual_control(bool forward_trigger, bool reverse_trigger);
```

### Task 4: Update motor.c with Manual Control Logic

**Files:**
- Modify: `Core/Src/motor.c`

Added state variables and `motor_manual_control()` function with interlock protection and direction change safety.

### Task 5: Update main.c to Read Triggers and Control Motor

**Files:**
- Modify: `Core/Src/main.c`

Main loop polls triggers every 10ms:
```c
bool fwd_trig = (HAL_GPIO_ReadPin(FWD_TRIG_GPIO_Port, FWD_TRIG_Pin) == GPIO_PIN_RESET);
bool rev_trig = (HAL_GPIO_ReadPin(REV_TRIG_GPIO_Port, REV_TRIG_Pin) == GPIO_PIN_RESET);
motor_manual_control(fwd_trig, rev_trig);
motor_update();
```

---

## Usage

### Flash Firmware
```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

### Test with Jumpers
1. 无跳线 → 电机停止
2. PB3 接 GND → 正转 50%
3. PB4 接 GND → 反转 50%
4. 两个都接 GND → 停止 (互锁保护)
