# 多电机风扇测试台设计文档

## 概述

将现有单电机控制器扩展为**3电机+1风扇**的功能测试台，通过拨动开关控制，用于生产线功能检测。

## 需求总结

| 设备 | 控制方式 | 占空比 | LED指示 |
|------|----------|--------|---------|
| 1号电机 | 三档开关（正/停/反） | 50% | 1个 |
| 2号电机 | 三档开关（正/停/反） | 50% | 1个 |
| 3号电机 | 三档开关（正/停/反） | 20%（低速） | 1个 |
| 12V风扇 | 单开关（开/关） | 80%（固定） | 1个 |

**用途**：生产线功能测试台，人工观察设备转动判断正常与否。

---

## 硬件设计

### MCU规格

- **型号**：STM32F103C8T6 (Blue Pill)
- **主频**：72MHz
- **Flash**：64KB
- **RAM**：20KB

### 引脚分配

#### PWM输出

| 设备 | 定时器 | 通道 | 引脚 | 频率 |
|------|--------|------|------|------|
| 1号电机 | TIM3 | CH1 | PA6 | 20kHz |
| 2号电机 | TIM2 | CH2 | PA1 | 20kHz |
| 3号电机 | TIM2 | CH1 | PA0 | 20kHz |
| 风扇 | TIM4 | CH2 | PB7 | 25kHz |

#### 电机控制信号

| 设备 | 方向(FR) | 刹车(BRK) |
|------|----------|-----------|
| 1号电机 | PB0 | PB1 |
| 2号电机 | PB10 | PB11 |
| 3号电机 | PB12 | PB13 |

#### 开关输入（Active-Low，内部上拉）

| 设备 | 正转信号 | 反转/开关信号 |
|------|----------|---------------|
| 1号电机 | PB3 | PB4 |
| 2号电机 | PB5 | PB6 |
| 3号电机 | PB8 | PB9 |
| 风扇 | PB14 | - |

#### LED输出（Active-High）

| 设备 | LED引脚 |
|------|---------|
| 1号电机 | PA4 |
| 2号电机 | PA5 |
| 3号电机 | PA7 |
| 风扇 | PA8 |

#### 保留接口

| 功能 | 引脚 |
|------|------|
| UART2_TX | PA2 |
| UART2_RX | PA3 |

### 定时器配置参数

| 定时器 | 频率 | Prescaler | Period | 用途 |
|--------|------|-----------|--------|------|
| TIM2 | 20kHz | 0 | 3599 | 2号、3号电机 |
| TIM3 | 20kHz | 0 | 3599 | 1号电机 |
| TIM4 | 25kHz | 0 | 2879 | 风扇 |

---

## 软件设计

### 模块架构

```
Core/
├── Inc/
│   ├── main.h
│   ├── motor.h          # 电机控制API
│   ├── fan.h            # 风扇控制API
│   ├── switch.h         # 开关输入处理
│   ├── led.h            # LED控制
│   └── uart_cmd.h       # UART命令（保留）
└── Src/
    ├── main.c           # 主循环
    ├── motor.c          # 电机控制实现
    ├── fan.c            # 风扇控制实现
    ├── switch.c         # 开关读取实现
    ├── led.c            # LED控制实现
    └── uart_cmd.c       # UART命令实现
```

### 模块接口定义

#### switch模块

```c
typedef enum {
    SWITCH_STOP = 0,
    SWITCH_FORWARD,
    SWITCH_REVERSE
} switch_state_t;

typedef struct {
    GPIO_TypeDef *fwd_port;
    uint16_t fwd_pin;
    GPIO_TypeDef *rev_port;    // 风扇时为NULL
    uint16_t rev_pin;
    volatile switch_state_t stable_state;
    switch_state_t last_raw_state;
    uint8_t debounce_count;
} switch_t;

#define SWITCH_ID_MOTOR1   0
#define SWITCH_ID_MOTOR2   1
#define SWITCH_ID_MOTOR3   2
#define SWITCH_ID_FAN      3
#define SWITCH_COUNT       4

void switch_init(void);
void switch_update_all(void);
switch_state_t switch_get_state(uint8_t id);
```

#### motor模块

```c
typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_REVERSE
} motor_state_t;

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

#define MOTOR_ID_1   0
#define MOTOR_ID_2   1
#define MOTOR_ID_3   2
#define MOTOR_COUNT  3

void motor_init(void);
void motor_set_state(uint8_t id, motor_state_t state);
bool motor_is_running(uint8_t id);
```

#### fan模块

```c
typedef struct {
    TIM_HandleTypeDef *pwm_timer;
    uint32_t pwm_channel;
    uint8_t duty_percent;
    bool is_running;
} fan_t;

void fan_init(void);
void fan_set_state(bool on);
bool fan_is_running(void);
```

#### led模块

```c
#define LED_ID_MOTOR1   0
#define LED_ID_MOTOR2   1
#define LED_ID_MOTOR3   2
#define LED_ID_FAN      3
#define LED_COUNT       4

void led_init(void);
void led_set(uint8_t id, bool on);
void led_all_off(void);
```

### 主循环逻辑

```c
#define DEBOUNCE_THRESHOLD  3   // 30ms去抖动
#define MAIN_LOOP_PERIOD_MS 10

void main_loop_10ms(void) {
    // 1. 读取开关状态（内置去抖动）
    switch_update_all();

    // 2. 更新电机状态
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        switch_state_t sw = switch_get_state(i);
        motor_state_t ms = (sw == SWITCH_FORWARD) ? MOTOR_FORWARD :
                           (sw == SWITCH_REVERSE) ? MOTOR_REVERSE :
                           MOTOR_STOP;
        motor_set_state(i, ms);
    }

    // 3. 更新风扇状态
    fan_set_state(switch_get_state(SWITCH_ID_FAN) == SWITCH_FORWARD);

    // 4. 更新LED指示
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        led_set(i, motor_is_running(i));
    }
    led_set(LED_ID_FAN, fan_is_running());

    // 5. 处理UART命令（调试用）
    uart_cmd_process();

    // 6. 喂狗
    HAL_IWDG_Refresh(&hiwdg);
}
```

### 关键实现细节

#### 1. JTAG禁用

```c
void MX_GPIO_Init(void) {
    // 禁用JTAG，保留SWD调试
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
    // ... 其余GPIO初始化
}
```

#### 2. 临界区保护

```c
#define ENTER_CRITICAL()    __disable_irq()
#define EXIT_CRITICAL()     __enable_irq()

// 使用示例
switch_state_t switch_get_state(uint8_t id) {
    ENTER_CRITICAL();
    switch_state_t state = switches[id].stable_state;
    EXIT_CRITICAL();
    return state;
}
```

#### 3. 开关去抖动

```c
void switch_update_all(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        switch_t *sw = &switches[i];

        // 读取原始状态
        bool fwd = HAL_GPIO_ReadPin(sw->fwd_port, sw->fwd_pin) == GPIO_PIN_RESET;
        bool rev = (sw->rev_port) ?
                   (HAL_GPIO_ReadPin(sw->rev_port, sw->rev_pin) == GPIO_PIN_RESET) : false;

        switch_state_t raw_state = fwd ? SWITCH_FORWARD :
                                   rev ? SWITCH_REVERSE : SWITCH_STOP;

        // 去抖动逻辑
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
```

#### 4. 电机控制（Active-Low逻辑）

```c
void motor_set_state(uint8_t id, motor_state_t state) {
    if (id >= MOTOR_COUNT) return;

    motor_t *m = &motors[id];
    m->state = state;

    switch (state) {
        case MOTOR_FORWARD:
            // FR=0(Active-Low), BRK=1(释放)
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel,
                                   m->pwm_timer->Init.Period * (100 - m->duty_percent) / 100);
            break;
        case MOTOR_REVERSE:
            // FR=1, BRK=1
            HAL_GPIO_WritePin(m->fr_port, m->fr_pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_SET);
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel,
                                   m->pwm_timer->Init.Period * (100 - m->duty_percent) / 100);
            break;
        case MOTOR_STOP:
        default:
            // BRK=0(刹车), PWM=0
            HAL_GPIO_WritePin(m->brk_port, m->brk_pin, GPIO_PIN_RESET);
            __HAL_TIM_SET_COMPARE(m->pwm_timer, m->pwm_channel, 0);
            break;
    }
}
```

---

## 资源估算

| 资源 | 使用量 | 可用量 | 占用率 |
|------|--------|--------|--------|
| Flash | ~25KB | 64KB | 39% |
| RAM | ~3KB | 20KB | 15% |
| GPIO | 23 | 37 | 62% |
| 定时器 | 3 | 4 | 75% |
| CPU占用 | <10% | 100% | <10% |

---

## 遗留问题

1. **风扇PWM驱动**：当前20kHz无法驱动，需调整为25kHz，后续单独调试
2. **看门狗**：建议添加独立看门狗(IWDG)提升可靠性

---

## 变更历史

| 日期 | 版本 | 说明 |
|------|------|------|
| 2026-03-03 | 1.0 | 初始设计文档 |
| 2026-03-03 | 1.1 | 实现完成，更新状态 |

---

## 实现状态

**状态: 已完成** (2026-03-03)

所有模块已实现并通过编译测试：
- ✅ LED 模块 (led.c/h)
- ✅ 开关模块 (switch.c/h) - 30ms 去抖动
- ✅ 电机模块 (motor.c/h) - 3 电机独立控制
- ✅ 风扇模块 (fan.c/h) - 4 线 PWM 风扇
- ✅ 主程序集成 (main.c)
- ✅ CMakeLists 更新
