#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

#define MOTOR_STOPPED 0
#define MOTOR_FORWARD 1
#define MOTOR_REVERSE 2

void motor_init(void);
void motor_stop(void);
void motor_forward(void);
void motor_reverse(void);
uint8_t motor_get_direction(void);

#endif
