# DC12CTR - DC Motor Controller

STM32F103C8T6 based DC motor control firmware with PWM speed control, direction control, and UART command interface.

## Features

- **PWM Speed Control**: 0-100% speed with configurable ramp
- **Direction Control**: Forward/Reverse with safety interlock
- **UART Command Interface**: Text-based control via serial
- **Safety Mechanisms**: 
  - Direction change protection (must stop first)
  - Speed ramping (smooth acceleration/deceleration)
  - Manual control with interlock

## Hardware

- **MCU**: STM32F103C8T6 (Blue Pill)
- **Motor Driver**: DC motor driver with PWM input
- **Control Pins**:
  - PB4: PWM output (TIM3 CH1)
  - PB3: FR (Forward/Reverse) - Active Low
  - PB5: BRK (Brake) - Active Low
  - PA0, PA1: Manual trigger inputs (Active Low)

## Building

```bash
cmake --preset Debug
cmake --build build/Debug
```

## Flashing

```bash
st-flash write build/Debug/DC12CTR.bin 0x8000000
```

## UART Commands

| Command | Description |
|---------|-------------|
| `Sxx` | Set speed to xx% (0-100) |
| `F` | Forward direction |
| `R` | Reverse direction |
| `X` | Stop motor |
| `?` | Show help |

## Project Structure

```
DC12CTR/
├── Core/
│   ├── Inc/          # Headers
│   └── Src/          # Source files
├── docs/
│   ├── AGENTS.md     # Development experience & pitfalls
│   └── PRD.md        # Product requirements
├── Drivers/          # STM32 HAL drivers
├── CMakeLists.txt
└── DC12CTR.ioc       # STM32CubeMX config
```

## Documentation

- [AGENTS.md](docs/AGENTS.md) - Development experience, pitfalls and solutions
- [PRD.md](docs/PRD.md) - Product requirements and design

## License

MIT
