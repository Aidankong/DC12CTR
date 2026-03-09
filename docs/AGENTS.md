# Agent 开发经验与避坑指南

**项目:** DC12CTR 多电机测试台控制器
**平台:** STM32F103C8T6
**日期:** 2026-03-03

本文档总结了在 DC12CTR 项目开发过程中遇到的问题、踩过的坑和解决方案，供其他 Agent 在类似项目中参考学习。

---

## 1. STM32CubeMX 相关

### 1.1 IOC 文件手动修改

**坑:** 直接修改 `.ioc` 文件时，必须保持配置一致性。

**经验:**
```
1. 添加新外设时，必须同时更新:
   - Mcu.IPx=XXX        (外设列表)
   - Mcu.IPNb=N         (外设数量，要+1)
   - Mcu.Pinx=PAx       (引脚列表)
   - Mcu.PinsNb=N       (引脚数量，要+1)

2. GPIO 引脚配置示例:
   PB3.GPIOParameters=GPIO_Label,GPIO_Mode,GPIO_PuPd
   PB3.GPIO_Label=FWD_TRIG
   PB3.GPIO_Mode=GPIO_MODE_INPUT
   PB3.GPIO_PuPd=GPIO_PULLUP
   PB3.Locked=true
   PB3.Signal=GPIO_Input

3. 生成代码前确保所有依赖项配置完整
```

**教训:** 修改 IOC 后务必运行 CubeMX CLI 生成代码并编译验证。

### 1.2 USER CODE 区域

**坑:** CubeMX 会覆盖生成的代码，用户代码必须在特定区域内。

**正确做法:**
```c
/* USER CODE BEGIN Includes */
#include "motor.h"
#include "uart_cmd.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
static uint32_t last_motor_update = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
motor_init();
/* USER CODE END 2 */
```

**教训:** 永远不要在 USER CODE 区域外写代码，CubeMX 重新生成时会丢失。

---

## 2. Active-Low 逻辑

### 2.1 PWM Active-Low 计算

**坑:** Active-Low PWM 的占空比计算与直觉相反。

**错误理解:**
```c
// 错误: CCR1 = ARR × speed% / 100  (这是 Active-High)
ccr = (TIM3->ARR * percent) / 100;  // 错!
```

**正确计算:**
```c
// Active-Low: CCR1 = ARR × (100 - speed%) / 100
if (percent == 0) {
    ccr = TIM3->ARR;  // 输出 LOW = 电机停止 (Active-Low 逻辑)
} else {
    ccr = (TIM3->ARR * (100 - percent)) / 100;
}
```

**原因:**
- Active-Low 意味着 LOW = 有效
- CCR1 定义了 LOW 的持续时间
- speed=0% 时，CCR1=ARR，整个周期都是 LOW = 电机认为"没有 PWM"= 停止
- speed=100% 时，CCR1=0，整个周期都是 HIGH = 电机全速

### 2.2 GPIO Active-Low 逻辑

**坑:** Active-Low 的引脚状态容易搞反。

**正确理解:**
```c
// Active-Low: LOW = 激活, HIGH = 释放
// FR 引脚: LOW = 正转, HIGH = 反转
// BRK 引脚: LOW = 制动, HIGH = 释放

// 初始化时应设为 HIGH (释放状态)
HAL_GPIO_WritePin(FR_GPIO_Port, FR_Pin, GPIO_PIN_SET);    // HIGH = 释放
HAL_GPIO_WritePin(BRK_GPIO_Port, BRK_Pin, GPIO_PIN_SET);  // HIGH = 释放
```

**教训:** 使用 Open-Drain + Pull-up 配置，初始化为 HIGH (释放) 是安全默认状态。

---

## 3. 安全机制

### 3.1 方向切换保护

**坑:** 定义了阈值常量但忘记使用。

**问题代码:**
```c
#define MOTOR_DIR_THRESHOLD 10  // 定义了

void motor_set_direction(bool forward) {
    current_direction = forward;  // 但没有检查!
    motor_set_fr_pin(forward);
}
```

**修复后:**
```c
void motor_set_direction(bool forward) {
    // 安全检查: 高速时禁止切换方向
    if (current_speed > MOTOR_DIR_THRESHOLD) {
        return;  // 拒绝切换
    }
    current_direction = forward;
    motor_set_fr_pin(forward);
}
```

**教训:** 定义常量后立即使用，或在 code review 时检查。

### 3.2 互锁保护实现

**坑:** 手动触发时，正反转同时激活需要特殊处理。

**正确实现:**
```c
void motor_manual_control(bool forward_trigger, bool reverse_trigger) {
    if (forward_trigger && reverse_trigger) {
        // 互锁: 两个都触发 = 停止
        target_speed = 0;
    } else if (forward_trigger && !reverse_trigger) {
        // 只有在停止状态或同方向时才能设置
        if (current_speed == 0 || current_direction == MOTOR_DIR_FORWARD) {
            target_speed = 50;
            if (current_speed == 0) {
                current_direction = MOTOR_DIR_FORWARD;
                motor_set_fr_pin(MOTOR_DIR_FORWARD);
            }
        } else {
            target_speed = 0;  // 先停止才能换向
        }
    }
    // ... 类似处理 reverse
}
```

**教训:** 方向切换必须经过停止状态，这是电机控制的基本安全原则。

---

## 4. UART 通信

### 4.1 中断接收的竞态条件

**坑:** 主循环和中断共享变量时存在竞态条件。

**问题代码:**
```c
// 中断中设置标志
void HAL_UART_RxCpltCallback(...) {
    rx_index++;
    cmd_ready = 1;  // 可能与主循环读取冲突
}

// 主循环中处理
void uart_cmd_process(void) {
    if (cmd_ready) {
        // 复制缓冲区时，中断可能修改 rx_index
        for (i = 0; i < rx_index; i++) { ... }
    }
}
```

**修复:**
```c
void uart_cmd_process(void) {
    if (cmd_ready) {
        // 禁用中断保护临界区
        HAL_NVIC_DisableIRQ(USART2_IRQn);

        // 安全复制
        uint8_t len = rx_index;
        for (i = 0; i < len; i++) {
            cmd[i] = (char)rx_buffer[i];
        }
        rx_index = 0;
        cmd_ready = 0;

        // 恢复中断
        HAL_NVIC_EnableIRQ(USART2_IRQn);

        // 在临界区外执行命令
        uart_execute_command(cmd);
    }
}
```

**教训:** volatile 变量 + 多线程/中断 = 竞态条件，必须用临界区保护。

### 4.2 整数溢出

**坑:** sscanf 读取用户输入可能导致溢出。

**问题代码:**
```c
int speed;
if (sscanf(cmd + 1, "%d", &speed) == 1) {  // 用户输入 "S999999999"
    if (speed >= 0 && speed <= 100) { ... }  // speed 已溢出
}
```

**修复:**
```c
int speed;
// 先检查输入长度
if (strlen(cmd + 1) <= 3 && sscanf(cmd + 1, "%d", &speed) == 1) {
    if (speed >= MOTOR_SPEED_MIN && speed <= MOTOR_SPEED_MAX) { ... }
}
```

**教训:** 永远不要信任用户输入，先验证长度再解析。

### 4.3 UART 硬件调试技巧

**经验:** UART 问题排查步骤

```
1. 先测试 TX:
   - 在初始化时发送启动消息
   - 如果看到消息 = TX 正常

2. 再测试 RX:
   - 在中断回调中立即回显字符
   - 如果看到回显 = RX 正常
   - 如果没有回显 = RX 硬件问题

3. 添加诊断消息:
   const char *msg = "RX Init OK\r\n";
   HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 100);

4. 确认硬件连接:
   - TX/RX 是否交叉连接
   - 电平是否正确 (3.3V vs 5V)
   - 是否共地
```

**本项目遇到的情况:**
- TX 正常: 看到 "DC12CTR Ready" 和 "RX Init OK"
- RX 异常: 发送字符没有回显
- 结论: PA3 硬件连接问题，非固件问题

**教训:** 软件调试前先确认硬件，添加诊断代码快速定位问题层级。

---

## 5. 构建系统

### 5.1 CMake 配置

**坑:** 添加新源文件后忘记更新 CMakeLists.txt。

**解决方案:**
```cmake
# 在 set(SOURCES 中添加新文件
set(SOURCES
    Core/Src/main.c
    Core/Src/motor.c      # 添加
    Core/Src/uart_cmd.c   # 添加
    ...
)
```

**教训:** 编译错误 "undefined reference" 通常是因为源文件未加入构建。

### 5.2 编译后检查

**经验:** 每次编译后检查二进制大小

```bash
arm-none-eabi-size build/Debug/DC12CTR.elf
#    text    data     bss     dec     hex filename
#   19204      92    2124   21420    53cc DC12CTR.elf

# 计算使用率:
# Flash = text + data = 19296 bytes (29.44% of 64KB)
# RAM = data + bss = 2216 bytes (10.86% of 20KB)
```

---

## 6. 调试方法论

### 6.1 系统化调试流程

**经验:** 遇到问题时遵循以下步骤

```
Phase 1: 根因调查
1. 仔细阅读错误信息
2. 可靠复现问题
3. 检查最近的代码变更
4. 添加诊断代码收集证据
5. 追踪数据流

Phase 2: 模式分析
1. 查找类似的工作代码
2. 对比差异
3. 理解依赖关系

Phase 3: 假设验证
1. 形成单一假设
2. 最小化测试
3. 验证后才继续

Phase 4: 实现修复
1. 创建失败的测试用例
2. 实现单一修复
3. 验证修复有效
```

### 6.2 常见错误模式

| 症状 | 可能原因 | 排查方向 |
|------|----------|----------|
| 编译通过但行为异常 | 逻辑错误 | 检查 Active-Low 逻辑、条件判断 |
| 间歇性崩溃 | 竞态条件 | 检查中断与主循环共享变量 |
| UART TX 正常 RX 异常 | 硬件连接 | 用示波器检查信号 |
| 方向切换异常 | 安全保护触发 | 检查速度阈值逻辑 |
| 电机不转 | PWM 配置 | 检查 TIM 时钟、通道、极性 |

---

## 7. 代码组织

### 7.1 模块化设计

**推荐结构:**
```
Core/
├── Inc/
│   ├── main.h      // 引脚定义 (CubeMX 生成)
│   ├── motor.h     // 电机驱动 API
│   └── uart_cmd.h  // UART 命令 API
└── Src/
    ├── main.c      // 主循环、初始化
    ├── motor.c     // 电机驱动实现
    └── uart_cmd.c  // UART 命令实现
```

**原则:**
- 每个模块有独立的 .h/.c 文件
- 头文件只暴露公共 API
- 私有变量和函数使用 static

### 7.2 命名规范

**推荐:**
```c
// 模块前缀 + 功能描述
void motor_init(void);
void motor_set_speed(uint8_t percent);
void motor_update(void);

// 常量全大写
#define MOTOR_SPEED_MAX 100
#define MOTOR_RAMP_STEP 1

// 私有函数用 static
static void motor_set_pwm(uint8_t percent);
```

---

## 8. 快速参考

### 8.1 Active-Low PWM 速查

| 速度 | CCR1 值 | 输出 | 电机状态 |
|------|---------|------|----------|
| 0% | ARR | 全 LOW | 停止 |
| 50% | ARR/2 | 50% LOW | 半速 |
| 100% | 0 | 全 HIGH | 全速 |

### 8.2 GPIO 状态速查 (Active-Low)

| 引脚 | LOW | HIGH |
|------|-----|------|
| FR | 正转 | 反转 |
| BRK | 制动 | 释放 |
| TRIG | 触发 | 无动作 |

### 8.3 常用命令

```bash
# 编译
cmake --preset Debug && cmake --build build/Debug

# 烧录
st-flash write build/Debug/DC12CTR.bin 0x8000000

# CubeMX 生成代码
/home/luxsan_aard/STM32CubeMX/STM32CubeMX -q cube_headless.txt

# 查看大小
arm-none-eabi-size build/Debug/DC12CTR.elf
```

---

## 9. 总结

### 最重要的经验

1. **Active-Low 逻辑容易搞反** - 写代码前先画真值表
2. **安全常量定义后立即使用** - 否则会忘记
3. **中断共享变量需要临界区保护** - volatile 不够
4. **用户输入永远要验证** - 长度和范围
5. **先确认硬件再调试软件** - 添加诊断代码
6. **USER CODE 区域外代码会被覆盖** - CubeMX 必须遵守

### 推荐的开发流程

```
1. 理解需求 → 2. 设计架构 → 3. 逐步实现 → 4. 单元测试 → 5. 集成测试
     ↑                                                        ↓
     ←←←←←←←←←←←←←←←← 发现问题返回修改 ←←←←←←←←←←←←←←←←←←←←←←←
```

---

**文档版本:** 2.0
**最后更新:** 2026-03-03
**贡献者:** Claude (subagent-driven-development)

---

## 10. 多电机扩展经验

### 10.1 模块化设计

**经验:** 从单电机扩展到多电机时，模块化设计是关键。

**推荐架构:**
```
Core/
├── Inc/
│   ├── motor.h     # 电机控制 API（支持多电机）
│   ├── fan.h       # 风扇控制 API
│   ├── switch.h    # 开关输入 API（带去抖动）
│   └── led.h       # LED 控制 API
└── Src/
    ├── motor.c     # 电机数组实现
    ├── fan.c       # 风扇独立实现
    ├── switch.c    # 开关去抖动实现
    └── led.c       # LED 数组实现
```

**教训:** 每个功能独立模块，便于测试和维护。

### 10.2 定时器资源分配

**坑:** STM32F103C8T6 定时器有限，需要合理分配。

**解决方案:**
```
TIM1 - 保留（高级定时器）
TIM2 - 2号、3号电机 PWM（CH1, CH2）
TIM3 - 1号电机 PWM（CH1）
TIM4 - 风扇 PWM（CH2）
```

**教训:** 规划引脚时先检查定时器通道冲突。

### 10.3 JTAG 引脚复用

**坑:** PB3、PB4 默认是 JTAG 引脚，需要释放用于 GPIO。

**解决方案:**
```c
void MX_GPIO_Init(void) {
    // 禁用 JTAG，保留 SWD
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
    // ... 其余 GPIO 初始化
}
```

**教训:** 使用 PB3/PB4/PA15/PA13/PA14 时注意 JTAG/SWD 复用。

### 10.4 4 线 PWM 风扇

**经验:** 4 线 PWM 风扇需要特定频率。

**规格:**
- PWM 频率: 25kHz（标准）
- 占空比: 直接对应转速（80% = 80% 转速）
- Active-High 逻辑（与电机 Active-Low 相反）

**计算:**
```c
// 25kHz PWM
// ARR = 72MHz / 25kHz - 1 = 2879
// CCR = ARR × duty% / 100 (Active-High)
```

### 10.5 开关去抖动

**经验:** 机械开关需要软件去抖动。

**实现:**
```c
#define DEBOUNCE_THRESHOLD 3  // 30ms (3 × 10ms)

void switch_update_all(void) {
    for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
        // 读取原始状态
        switch_state_t raw_state = read_raw_state(i);

        // 去抖动逻辑
        if (raw_state != sw->last_raw_state) {
            sw->debounce_count = 0;
            sw->last_raw_state = raw_state;
        } else if (sw->debounce_count < DEBOUNCE_THRESHOLD) {
            sw->debounce_count++;
            if (sw->debounce_count >= DEBOUNCE_THRESHOLD) {
                sw->stable_state = raw_state;  // 状态稳定
            }
        }
    }
}
```

**教训:** 连续 3 次采样相同才认为状态稳定。
