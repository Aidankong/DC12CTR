#ifndef __FAN_H
#define __FAN_H

#include <stdint.h>
#include <stdbool.h>

#define FAN_DUTY_PERCENT   80

void fan_init(void);
void fan_set_state(bool on);
bool fan_is_running(void);

#endif /* __FAN_H */
