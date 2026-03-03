#include "led.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} led_t;

static led_t leds[LED_COUNT] = {
    {LED1_GPIO_Port, LED1_Pin},   // LED_ID_MOTOR1
    {LED2_GPIO_Port, LED2_Pin},   // LED_ID_MOTOR2
    {LED3_GPIO_Port, LED3_Pin},   // LED_ID_MOTOR3
    {LED4_GPIO_Port, LED4_Pin}    // LED_ID_FAN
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
