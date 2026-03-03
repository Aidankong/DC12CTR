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
