# DC12CTR - Multi-Motor Test Stand Controller

STM32F103C8T6 based motor control firmware for production line functional testing. Controls 3 DC motors + 1 fan via toggle switches with LED status indication.

## Features

- **3-Motor Control**: Independent forward/stop/reverse control via toggle switches
- **4-Wire PWM Fan**: 25kHz PWM control with 80% fixed duty cycle
- **LED Status Indication**: Individual LED for each motor and fan
- **Switch Debounce**: 30ms debounce for reliable toggle switch input
- **UART Debug Interface**: Serial command interface for debugging (optional)
- **Safety Mechanisms**:
  - Interlock protection (both directions = stop)
  - JTAG disabled, SWD retained for debugging
  - Active-Low brake on motor stop

## Hardware

### MCU
- **MCU**: STM32F103C8T6 (Blue Pill)
- **Clock**: 72MHz
- **Flash**: 64KB
- **RAM**: 20KB

### Pin Configuration

#### PWM Outputs

| Device | Timer | Channel | Pin | Frequency |
|--------|-------|---------|-----|-----------|
| Motor 1 | TIM3 | CH1 | PA6 | 20kHz |
| Motor 2 | TIM2 | CH2 | PA1 | 20kHz |
| Motor 3 | TIM2 | CH1 | PA0 | 20kHz |
| Fan | TIM4 | CH2 | PB7 | 25kHz |

#### Motor Control Signals

| Device | Direction (FR) | Brake (BRK) |
|--------|----------------|-------------|
| Motor 1 | PB0 | PB1 |
| Motor 2 | PB10 | PB11 |
| Motor 3 | PB12 | PB13 |

#### Switch Inputs (Active-Low, Internal Pull-up)

| Device | Forward | Reverse/Off |
|--------|---------|-------------|
| Motor 1 | PB3 | PB4 |
| Motor 2 | PB5 | PB6 |
| Motor 3 | PB8 | PB9 |
| Fan | PB14 | - |

#### LED Outputs (Active-High)

| Device | LED Pin |
|--------|---------|
| Motor 1 | PA4 |
| Motor 2 | PA5 |
| Motor 3 | PA7 |
| Fan | PA8 |

#### Reserved Interface

| Function | Pin |
|----------|-----|
| UART2_TX | PA2 |
| UART2_RX | PA3 |

### Default Duty Cycles

| Device | Duty Cycle |
|--------|------------|
| Motor 1 | 50% |
| Motor 2 | 50% |
| Motor 3 | 20% (low speed) |
| Fan | 80% |

## Building

```bash
cmake --preset Debug
cmake --build build/Debug
```

## Flashing

```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

## Operation

### Toggle Switch Control

| Switch Position | Motor Action |
|-----------------|--------------|
| Forward (FWD to GND) | Run forward at fixed duty |
| Center (both released) | Stop with brake |
| Reverse (REV to GND) | Run reverse at fixed duty |

### Interlock Protection

If both forward and reverse are active (both to GND), the motor stops safely.

## Project Structure

```
DC12CTR/
├── Core/
│   ├── Inc/
│   │   ├── main.h          # Pin definitions (CubeMX)
│   │   ├── motor.h         # Motor control API
│   │   ├── fan.h           # Fan control API
│   │   ├── switch.h        # Switch input API
│   │   ├── led.h           # LED control API
│   │   └── uart_cmd.h      # UART command API
│   └── Src/
│       ├── main.c          # Main loop
│       ├── motor.c         # Motor control
│       ├── fan.c           # Fan control
│       ├── switch.c        # Switch debounce
│       ├── led.c           # LED control
│       └── uart_cmd.c      # UART commands
├── docs/
│   ├── AGENTS.md           # Development experience
│   ├── PRD.md              # Product requirements
│   └── plans/              # Design and implementation plans
├── Drivers/                # STM32 HAL drivers
├── CMakeLists.txt
└── DC12CTR.ioc             # STM32CubeMX config
```

## Documentation

- [PRD.md](docs/PRD.md) - Product requirements and design
- [AGENTS.md](docs/AGENTS.md) - Development experience and pitfalls
- [Multi-Motor Design](docs/plans/2026-03-03-multi-motor-test-stand-design.md) - Test stand design
- [Multi-Motor Implementation](docs/plans/2026-03-03-multi-motor-test-stand-impl.md) - Implementation plan

## Resource Usage

| Resource | Usage | Available | Utilization |
|----------|-------|-----------|-------------|
| Flash | ~25KB | 64KB | 39% |
| RAM | ~3KB | 20KB | 15% |
| GPIO | 23 | 37 | 62% |
| Timers | 3 | 4 | 75% |

## License

MIT
